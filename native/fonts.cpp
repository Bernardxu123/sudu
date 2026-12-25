// Font enumeration and external font file loading via DirectWrite font sets.
#include "internal.h"
#include <shlobj.h>
#include <cwctype>

namespace {
static std::vector<std::wstring> g_font_names;
static std::vector<uint8_t> g_font_mono;
static std::vector<std::wstring> g_loaded_font_files;

static void scan_dir_fonts(const std::wstring &dir) {
    std::wstring search = dir + L"\\*";
    WIN32_FIND_DATAW fd;
    HANDLE h = FindFirstFileW(search.c_str(), &fd);
    if (h == INVALID_HANDLE_VALUE) return;
    do {
        if (wcscmp(fd.cFileName, L".") == 0 || wcscmp(fd.cFileName, L"..") == 0) continue;
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
            std::wstring sub = dir + L"\\" + fd.cFileName;
            scan_dir_fonts(sub);
        } else {
            std::wstring nm = fd.cFileName;
            for (auto &c : nm) c = (wchar_t)towlower(c);
            if (nm.size() >= 4 && (nm.substr(nm.size() - 4) == L".ttf" || nm.substr(nm.size() - 4) == L".otf")) {
                g_loaded_font_files.push_back(dir + L"\\" + fd.cFileName);
            }
        }
    } while (FindNextFileW(h, &fd));
    FindClose(h);
}
} // namespace

extern "C" {

uint32_t sudu_load_font_file(const uint8_t *path, size_t n) {
    WindowCtx *c = ctx_from_u64(0); // find first active window context
    std::lock_guard<std::mutex> lk(g_ctx_mu);
    for (auto *ctx : g_ctxs) if (ctx) { c = ctx; break; }
    if (!c || !c->dw_fac3) return 0;
    std::string p((const char*)path, n);
    std::wstring wp = utf8_to_wide(path, n);
    // Use wide path directly (allows Chinese dirs)
    IDWriteFontFile *ff = nullptr;
    if (c->dw_fac3->CreateFontFileReference(wp.c_str(), nullptr, &ff) != S_OK || !ff) return 0;
    BOOL supported = FALSE;
    DWRITE_FONT_FILE_TYPE type;
    DWRITE_FONT_FACE_TYPE faceType;
    UINT32 count = 0;
    HRESULT hr = ff->Analyze(&supported, &type, &faceType, &count);
    if (hr != S_OK || !supported || count == 0) { ff->Release(); return 0; }
    // FR_PRIVATE registers the font file process-locally for DirectWrite's system font fallback.
    AddFontResourceExW(wp.c_str(), FR_PRIVATE, 0);
    ff->Release();
    // Refresh font fallback cache by recreating format cache (lazy) and system font fallback
    for (auto &kv : c->format_cache) if (kv.second) kv.second->Release();
    c->format_cache.clear();
    if (c->font_fallback) { c->font_fallback->Release(); c->font_fallback = nullptr; }
    IDWriteFactory2 *f2 = nullptr;
    if (c->dw_fac->QueryInterface(__uuidof(IDWriteFactory2), (void**)&f2) == S_OK) {
        f2->GetSystemFontFallback(&c->font_fallback);
        f2->Release();
    }
    return 1;
}

uint64_t sudu_enum_fonts(const uint8_t *body_candidates, size_t n) {
    (void)body_candidates; (void)n;
    g_font_names.clear();
    g_font_mono.clear();
    std::lock_guard<std::mutex> lk(g_ctx_mu);
    WindowCtx *c = g_ctxs.empty() ? nullptr : g_ctxs[0];
    if (!c) return 0;
    IDWriteFontCollection *coll = nullptr;
    if (c->dw_fac->GetSystemFontCollection(&coll, FALSE) != S_OK || !coll) return 0;
    UINT32 count = coll->GetFontFamilyCount();
    for (UINT32 i = 0; i < count; i++) {
        IDWriteFontFamily *fam = nullptr;
        if (coll->GetFontFamily(i, &fam) == S_OK && fam) {
            IDWriteLocalizedStrings *names = nullptr;
            if (fam->GetFamilyNames(&names) == S_OK && names) {
                // Find zh-cn or en-us name
                UINT32 idx = 0; BOOL exists = FALSE;
                names->FindLocaleName(L"zh-cn", &idx, &exists);
                if (!exists) {
                    names->FindLocaleName(L"en-us", &idx, &exists);
                    if (!exists) idx = 0;
                }
                UINT32 len = 0;
                if (names->GetStringLength(idx, &len) == S_OK && len > 0 && len < 256) {
                    std::vector<wchar_t> buf(len + 1);
                    if (names->GetString(idx, buf.data(), len + 1) == S_OK) {
                        std::wstring name(buf.data());
                        // Monospace detection: inspect font is monospace
                        bool mono = false;
                        std::wstring low = name;
                        for (auto &ch : low) ch = (wchar_t)towlower(ch);
                        if (low.find(L"mono") != std::wstring::npos || low.find(L"code") != std::wstring::npos ||
                            low.find(L"consolas") != std::wstring::npos || low.find(L"courier") != std::wstring::npos ||
                            low.find(L"jetbrains") != std::wstring::npos || low.find(L"sarasa") != std::wstring::npos ||
                            low.find(L"cascadia") != std::wstring::npos || low.find(L"fixedsys") != std::wstring::npos ||
                            low.find(L"terminal") != std::wstring::npos) mono = true;
                        bool dup = false;
                        for (auto &ex : g_font_names) if (ex == name) { dup = true; break; }
                        if (!dup) { g_font_names.push_back(name); g_font_mono.push_back(mono ? 1 : 0); }
                    }
                }
                names->Release();
            }
            fam->Release();
        }
    }
    coll->Release();

    // Also scan <exe_dir>/fonts for private fonts
    wchar_t exep[MAX_PATH];
    if (GetModuleFileNameW(nullptr, exep, MAX_PATH)) {
        std::wstring dir = exep;
        size_t sl = dir.find_last_of(L"\\/");
        if (sl != std::wstring::npos) {
            dir = dir.substr(0, sl) + L"\\fonts";
            g_loaded_font_files.clear();
            scan_dir_fonts(dir);
            for (auto &fp : g_loaded_font_files) {
                AddFontResourceExW(fp.c_str(), FR_PRIVATE, 0);
            }
            if (!g_loaded_font_files.empty()) {
                for (auto &kv : c->format_cache) if (kv.second) kv.second->Release();
                c->format_cache.clear();
            }
        }
    }
    return (uint64_t)g_font_names.size();
}

uint64_t sudu_get_font_name(uint64_t idx, uint8_t *out, size_t cap) {
    if (idx >= g_font_names.size()) return 0;
    std::string u8 = wide_to_utf8(g_font_names[idx].data(), (int)g_font_names[idx].size());
    if (out && cap > 0) {
        size_t n = std::min(cap - 1, u8.size());
        memcpy(out, u8.data(), n);
        out[n] = 0;
    }
    return u8.size();
}

uint32_t sudu_is_mono_font(uint64_t idx) {
    if (idx >= g_font_mono.size()) return 0;
    return g_font_mono[idx];
}

// Use custom font family name on RichLayout creation: extend interface via a global "preferred family" setter
static std::wstring g_preferred_body_font;
static std::wstring g_preferred_mono_font;

extern "C" void sudu_set_preferred_fonts(const uint8_t *body, size_t bn, const uint8_t *mono, size_t mn) {
    g_preferred_body_font = (body && bn) ? utf8_to_wide(body, bn) : L"";
    g_preferred_mono_font = (mono && mn) ? utf8_to_wide(mono, mn) : L"";
}

extern "C" const wchar_t* get_preferred_family_for_kind(uint32_t font_kind) {
    if (font_kind == 2) return L"MiSans"; // Tone UI UI-font: MiSans (falls back cleanly via DWrite system fallback)
    if (font_kind == 1) return g_preferred_mono_font.empty() ? L"Consolas" : g_preferred_mono_font.c_str();
    if (font_kind == 0) return g_preferred_body_font.empty() ? L"Segoe UI" : g_preferred_body_font.c_str();
    return nullptr;
}

} // extern "C"
