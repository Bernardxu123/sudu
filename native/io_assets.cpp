// File I/O with encoding fallback, dialogs, clipboard, IME, images (WIC + libwebp) and WinHTTP downloads.
#include "internal.h"
#include <winhttp.h>
#include <imm.h>
#include <shellapi.h>
#include <shlobj.h>
#include <shlwapi.h>
#include <cstring>
#include <cstdio>
#include <cstdlib>
#include <algorithm>
#include <condition_variable>
#include <functional>
#include <thread>

// libwebp decoder public headers
#include "webp/decode.h"

namespace {

static std::string trim_s(const std::string &s) {
    size_t a = 0, b = s.size();
    while (a < b && (s[a] == ' ' || s[a] == '\t' || s[a] == '\r' || s[a] == '\n')) a++;
    while (b > a && (s[b - 1] == ' ' || s[b - 1] == '\t' || s[b - 1] == '\r' || s[b - 1] == '\n')) b--;
    return s.substr(a, b - a);
}

static uint64_t fnv1a64(const void *data, size_t n) {
    const uint8_t *p = (const uint8_t*)data;
    uint64_t h = 14695981039346656037ull;
    for (size_t i = 0; i < n; i++) { h ^= p[i]; h *= 1099511628211ull; }
    return h;
}

// Convert arbitrary bytes (UTF-8 BOM, UTF-16LE/BE BOM, valid UTF-8, else GB18030/ACP) into valid UTF-8.
static std::string bytes_to_utf8_lossy(const uint8_t *data, size_t n) {
    if (n == 0) return "";
    // UTF-16LE BOM
    if (n >= 2 && data[0] == 0xFF && data[1] == 0xFE) {
        size_t chars = (n - 2) / 2;
        std::wstring w(chars, L'\0');
        memcpy(&w[0], data + 2, chars * 2);
        return wide_to_utf8(w.data(), (int)w.size());
    }
    // UTF-16BE BOM
    if (n >= 2 && data[0] == 0xFE && data[1] == 0xFF) {
        size_t chars = (n - 2) / 2;
        std::vector<uint16_t> u(chars);
        for (size_t i = 0; i < chars; i++) u[i] = (uint16_t)((data[2 + i * 2] << 8) | data[3 + i * 2]);
        std::wstring w(reinterpret_cast<const wchar_t*>(&u[0]), chars);
        return wide_to_utf8(w.data(), (int)w.size());
    }
    size_t start = (n >= 3 && data[0] == 0xEF && data[1] == 0xBB && data[2] == 0xBF) ? 3 : 0;
    const uint8_t *s = data + start;
    size_t len = n - start;
    int ok = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, (const char*)s, (int)len, nullptr, 0);
    if (ok > 0) {
        std::wstring w(ok, L'\0');
        MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, (const char*)s, (int)len, &w[0], ok);
        return wide_to_utf8(&w[0], ok);
    }
    // Try GB18030 (54936) then CP_ACP
    UINT cp = 54936;
    int wlen = MultiByteToWideChar(cp, 0, (const char*)s, (int)len, nullptr, 0);
    if (wlen <= 0) {
        cp = CP_ACP;
        wlen = MultiByteToWideChar(cp, 0, (const char*)s, (int)len, nullptr, 0);
    }
    if (wlen <= 0) return std::string((const char*)s, len);
    std::wstring w(wlen, L'\0');
    MultiByteToWideChar(cp, 0, (const char*)s, (int)len, &w[0], wlen);
    return wide_to_utf8(&w[0], wlen);
}

static std::string url_decode(std::string s) {
    std::string out;
    out.reserve(s.size());
    auto hexv = [](char c) -> int {
        if (c >= '0' && c <= '9') return c - '0';
        if (c >= 'a' && c <= 'f') return c - 'a' + 10;
        if (c >= 'A' && c <= 'F') return c - 'A' + 10;
        return -1;
    };
    for (size_t i = 0; i < s.size(); i++) {
        if (s[i] == '%' && i + 2 < s.size()) {
            int h = hexv(s[i + 1]), l = hexv(s[i + 2]);
            if (h >= 0 && l >= 0) { out.push_back((char)((h << 4) | l)); i += 2; continue; }
        }
        out.push_back(s[i]);
    }
    return out;
}

static std::string resolve_local_image_path(const std::string &src, const std::string &base_dir) {
    std::string s = trim_s(src);
    if (s.size() >= 2 && s.front() == '<' && s.back() == '>') s = s.substr(1, s.size() - 2);
    s = url_decode(s);
    if (s.rfind("file:///", 0) == 0) s = s.substr(8);
    else if (s.rfind("file://", 0) == 0) s = s.substr(7);
    for (char &c : s) if (c == '/') c = '\\';
    // Check drive absolute (C:\) or UNC (\\)
    bool is_abs = (s.size() >= 3 && isalpha((unsigned char)s[0]) && s[1] == ':' && s[2] == '\\') || s.rfind("\\\\", 0) == 0;
    std::string full = s;
    if (!is_abs) {
        if (!base_dir.empty() && base_dir.back() != '\\') full = base_dir + "\\" + s;
        else full = base_dir + s;
    }
    return full;
}

static bool read_entire_local(const std::string &path, std::vector<uint8_t> &out) {
    std::wstring wp = utf8_path_to_wide(path);
    HANDLE hf = CreateFileW(wp.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (hf == INVALID_HANDLE_VALUE) return false;
    LARGE_INTEGER sz;
    if (!GetFileSizeEx(hf, &sz) || sz.QuadPart <= 0 || sz.QuadPart > (1024ll * 1024 * 256)) {
        CloseHandle(hf);
        return false;
    }
    out.resize((size_t)sz.QuadPart);
    DWORD rd = 0;
    BOOL ok = ReadFile(hf, out.data(), (DWORD)out.size(), &rd, nullptr);
    CloseHandle(hf);
    if (!ok || rd == 0) return false;
    out.resize(rd);
    return true;
}

// Premultiply straight BGRA
static void premultiply_bgra(uint8_t *p, size_t pixels) {
    for (size_t i = 0; i < pixels; i++) {
        uint32_t a = p[3];
        if (a == 255) continue;
        if (a == 0) { p[0] = p[1] = p[2] = 0; continue; }
        p[0] = (uint8_t)((p[0] * a + 127) / 255);
        p[1] = (uint8_t)((p[1] * a + 127) / 255);
        p[2] = (uint8_t)((p[2] * a + 127) / 255);
    }
}

static bool is_webp_data(const uint8_t *d, size_t n) {
    return n >= 12 && memcmp(d, "RIFF", 4) == 0 && memcmp(d + 8, "WEBP", 4) == 0;
}

static bool decode_webp(const std::vector<uint8_t> &raw, uint32_t target_w, int &out_w, int &out_h, int &out_ow, int &out_oh, std::vector<uint8_t> &out_bgra) {
    int w = 0, h = 0;
    if (!WebPGetInfo(raw.data(), raw.size(), &w, &h) || w <= 0 || h <= 0) return false;
    out_ow = w; out_oh = h;
    WebPDecoderConfig cfg;
    if (!WebPInitDecoderConfig(&cfg)) return false;
    if (WebPGetFeatures(raw.data(), raw.size(), &cfg.input) != VP8_STATUS_OK) return false;
    cfg.options.use_scaling = 0;
    cfg.options.bypass_filtering = 1;
    int target = (int)target_w;
    if (target >= 64 && w > target) {
        int th = (int)std::lround((double)h * (double)target / (double)w);
        if (th > 0 && th <= 16384) {
            cfg.options.use_scaling = 1;
            cfg.options.scaled_width = target;
            cfg.options.scaled_height = th;
            out_w = target; out_h = th;
        } else { out_w = w; out_h = h; }
    } else {
        out_w = w; out_h = h;
    }
    size_t stride = (size_t)out_w * 4;
    size_t total = stride * (size_t)out_h;
    if (total > 512ull * 1024 * 1024) return false;
    out_bgra.resize(total);
    cfg.output.colorspace = MODE_bgrA;
    cfg.output.u.RGBA.rgba = out_bgra.data();
    cfg.output.u.RGBA.stride = (int)stride;
    cfg.output.u.RGBA.size = total;
    cfg.output.is_external_memory = 1;
    VP8StatusCode st = WebPDecode(raw.data(), raw.size(), &cfg);
    WebPFreeDecBuffer(&cfg.output);
    if (st != VP8_STATUS_OK) return false;
    premultiply_bgra(out_bgra.data(), (size_t)out_w * out_h);
    return true;
}

static bool decode_wic(const std::vector<uint8_t> &raw, uint32_t target_w, int &out_w, int &out_h, int &out_ow, int &out_oh, std::vector<uint8_t> &out_bgra) {
    IWICImagingFactory *wic = nullptr;
    CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    if (CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&wic)) != S_OK) return false;
    IWICStream *stream = nullptr;
    wic->CreateStream(&stream);
    stream->InitializeFromMemory((BYTE*)raw.data(), (DWORD)raw.size());
    IWICBitmapDecoder *dec = nullptr;
    HRESULT hr = wic->CreateDecoderFromStream(stream, nullptr, WICDecodeMetadataCacheOnLoad, &dec);
    bool ok = false;
    if (hr == S_OK) {
        IWICBitmapFrameDecode *frame = nullptr;
        if (dec->GetFrame(0, &frame) == S_OK) {
            UINT fw = 0, fh = 0;
            frame->GetSize(&fw, &fh);
            out_ow = (int)fw; out_oh = (int)fh;
            int tw = (int)fw, th = (int)fh;
            if (target_w >= 64 && fw > target_w) {
                tw = (int)target_w;
                th = std::max(1, (int)std::lround((double)fh * target_w / (double)fw));
            }
            IWICBitmapSource *src = frame;
            IWICBitmapScaler *scaler = nullptr;
            if (tw != (int)fw) {
                if (wic->CreateBitmapScaler(&scaler) == S_OK && scaler->Initialize(frame, (UINT)tw, (UINT)th, WICBitmapInterpolationModeHighQualityCubic) == S_OK) {
                    src = scaler;
                } else if (scaler) { scaler->Release(); scaler = nullptr; }
            }
            IWICFormatConverter *conv = nullptr;
            if (wic->CreateFormatConverter(&conv) == S_OK && conv->Initialize(src, GUID_WICPixelFormat32bppBGRA, WICBitmapDitherTypeNone, nullptr, 0.0, WICBitmapPaletteTypeCustom) == S_OK) {
                out_w = tw; out_h = th;
                size_t total = (size_t)tw * th * 4;
                if (total <= 512ull * 1024 * 1024) {
                    out_bgra.resize(total);
                    if (conv->CopyPixels(nullptr, tw * 4, (UINT)total, out_bgra.data()) == S_OK) {
                        premultiply_bgra(out_bgra.data(), (size_t)tw * th);
                        ok = true;
                    }
                }
                conv->Release();
            }
            if (scaler) scaler->Release();
            frame->Release();
        }
        dec->Release();
    }
    stream->Release();
    wic->Release();
    CoUninitialize();
    return ok;
}

static bool looks_like_svg(const std::string &path, const std::vector<uint8_t> &raw) {
    std::string low = path;
    for (char &c : low) c = (char)tolower((unsigned char)c);
    if (low.size() >= 4 && low.substr(low.size() - 4) == ".svg") return true;
    std::string head((const char*)raw.data(), std::min<size_t>(raw.size(), 1024));
    size_t p = head.find("<svg");
    return p != std::string::npos && p < 512;
}

static bool winhttp_download(const std::string &url, std::vector<uint8_t> &out, int &status_code) {
    CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    std::wstring wurl = utf8_to_wide((const uint8_t*)url.data(), url.size());
    URL_COMPONENTS uc{};
    uc.dwStructSize = sizeof(uc);
    wchar_t host[256], path[2048];
    uc.lpszHostName = host; uc.dwHostNameLength = 256;
    uc.lpszUrlPath = path; uc.dwUrlPathLength = 2048;
    uc.lpszExtraInfo = nullptr; uc.dwExtraInfoLength = 0;
    if (!WinHttpCrackUrl(wurl.c_str(), (DWORD)wurl.size(), 0, &uc)) { CoUninitialize(); return false; }

    HINTERNET hSess = WinHttpOpen(L"Sudu/1.0 (Windows Native)", WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY, WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
    if (!hSess) hSess = WinHttpOpen(L"Sudu/1.0", WINHTTP_ACCESS_TYPE_DEFAULT_PROXY, WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
    if (!hSess) { CoUninitialize(); return false; }
    WinHttpSetTimeouts(hSess, 4000, 4000, 10000, 10000);
    DWORD tls_flags = WINHTTP_FLAG_SECURE_DEFAULTS;
    WinHttpSetOption(hSess, WINHTTP_OPTION_SECURE_PROTOCOLS, &tls_flags, sizeof(tls_flags));

    HINTERNET hConn = WinHttpConnect(hSess, host, uc.nPort, 0);
    if (!hConn) { WinHttpCloseHandle(hSess); CoUninitialize(); return false; }
    DWORD flags = (uc.nScheme == INTERNET_SCHEME_HTTPS) ? WINHTTP_FLAG_SECURE : 0;
    wchar_t extra_info[2048] = {0};
    if (uc.lpszExtraInfo && uc.dwExtraInfoLength > 0) {
        size_t pl = wcslen(path);
        wcsncpy_s(extra_info, 2048, path, _TRUNCATE);
        wcscat_s(extra_info, L"?");
        // extra info includes leading '?' in URL_COMPONENTS
        wcsncpy_s(extra_info + pl + 1, 2048 - pl - 1, uc.lpszExtraInfo + (uc.lpszExtraInfo[0] == L'?' ? 1 : 0), _TRUNCATE);
    } else {
        wcsncpy_s(extra_info, 2048, path, _TRUNCATE);
    }

    HINTERNET hReq = WinHttpOpenRequest(hConn, L"GET", extra_info, nullptr, WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, flags);
    bool ok = false;
    status_code = 0;
    if (hReq) {
        // Enable auto redirects & decompression (gzip)
        DWORD disable = 0xFFFFFFFF; // ignore non-strict for redirect auth not needed
        (void)disable;
        DWORD dec_flags = WINHTTP_DECOMPRESSION_FLAG_GZIP | WINHTTP_DECOMPRESSION_FLAG_DEFLATE;
        WinHttpSetOption(hReq, WINHTTP_OPTION_DECOMPRESSION, &dec_flags, sizeof(dec_flags));
        if (WinHttpSendRequest(hReq, L"User-Agent: Mozilla/5.0 Sudu/1.0\r\nAccept: image/*,*/*;q=0.8\r\n", (DWORD)-1L, WINHTTP_NO_REQUEST_DATA, 0, 0, 0) &&
            WinHttpReceiveResponse(hReq, nullptr)) {
            DWORD st = 0, sz = sizeof(st);
            WinHttpQueryHeaders(hReq, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, WINHTTP_HEADER_NAME_BY_INDEX, &st, &sz, WINHTTP_NO_HEADER_INDEX);
            status_code = (int)st;
            DWORD avail = 0;
            uint64_t total = 0;
            bool too_big = false;
            while (WinHttpQueryDataAvailable(hReq, &avail) && avail > 0) {
                if (total + avail > 32ull * 1024 * 1024) { too_big = true; break; }
                size_t old = out.size();
                out.resize(old + avail);
                DWORD rd = 0;
                if (!WinHttpReadData(hReq, out.data() + old, avail, &rd) || rd == 0) { out.resize(old); break; }
                out.resize(old + rd);
                total += rd;
            }
            ok = !too_big && total > 0 && status_code >= 200 && status_code < 300;
        }
        WinHttpCloseHandle(hReq);
    }
    WinHttpCloseHandle(hConn);
    WinHttpCloseHandle(hSess);
    CoUninitialize();
    return ok;
}

static std::vector<std::thread> g_workers;
static std::mutex g_workers_mu;
static std::atomic<int> g_active_workers{0};

static void spawn_detached_worker(std::function<void()> fn) {
    if (g_active_workers.load() >= 6) {
        // Do it synchronously only as fallback to avoid unbounded thread creation
        fn();
        return;
    }
    g_active_workers.fetch_add(1);
    std::thread([fn = std::move(fn)]() mutable {
        fn();
        g_active_workers.fetch_sub(1);
    }).detach();
}

static void put_completed(WindowCtx *c, uint64_t task_id, const PendingImageResult &res) {
    {
        std::lock_guard<std::mutex> lk(c->img_mu);
        c->completed_images[task_id] = res;
    }
    if (c->hwnd) PostMessageW(c->hwnd, SUDU_WM_IMAGE_READY, (WPARAM)(task_id & 0xFFFFFFFFu), (LPARAM)(res.ok ? 1 : 0));
}

static void process_image_task(WindowCtx *c, uint64_t task_id, std::string src, std::string base_dir, uint32_t target_w, std::string cache_dir) {
    PendingImageResult res{};
    bool is_remote = (src.rfind("http://", 0) == 0 || src.rfind("https://", 0) == 0 ||
                      src.rfind("HTTP://", 0) == 0 || src.rfind("HTTPS://", 0) == 0);
    std::vector<uint8_t> raw;

    if (is_remote) {
        // Check disk cache first
        std::string cdir = cache_dir.empty() ? (std::string(getenv("LOCALAPPDATA") ? getenv("LOCALAPPDATA") : "C:\\Temp") + "\\sudu\\imgcache") : cache_dir;
        for (char &ch : cdir) if (ch == '/') ch = '\\';
        std::wstring wcdir = utf8_to_wide((const uint8_t*)cdir.data(), cdir.size());
        CreateDirectoryW(wcdir.c_str(), nullptr);

        uint64_t h = fnv1a64(src.data(), src.size());
        wchar_t fname[MAX_PATH];
        swprintf_s(fname, MAX_PATH, L"%s\\%016llx.img", wcdir.c_str(), (unsigned long long)h);
        HANDLE hf = CreateFileW(fname, GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
        if (hf != INVALID_HANDLE_VALUE) {
            LARGE_INTEGER sz{};
            GetFileSizeEx(hf, &sz);
            if (sz.QuadPart > 0 && sz.QuadPart < 32 * 1024 * 1024) {
                raw.resize((size_t)sz.QuadPart);
                DWORD rd = 0;
                ReadFile(hf, raw.data(), (DWORD)raw.size(), &rd, nullptr);
                raw.resize(rd);
            }
            CloseHandle(hf);
        }
        if (raw.empty()) {
            int status = 0;
            std::vector<uint8_t> net;
            if (!winhttp_download(src, net, status)) {
                put_completed(c, task_id, res); // fail
                return;
            }
            raw = std::move(net);
            // Write to cache atomically via temp + MoveFileEx
            wchar_t tmpf[MAX_PATH];
            swprintf_s(tmpf, MAX_PATH, L"%s\\%016llx.tmp", wcdir.c_str(), (unsigned long long)(h ^ (uint64_t)GetTickCount64()));
            HANDLE hw = CreateFileW(tmpf, GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
            if (hw != INVALID_HANDLE_VALUE) {
                DWORD wr = 0;
                WriteFile(hw, raw.data(), (DWORD)raw.size(), &wr, nullptr);
                CloseHandle(hw);
                MoveFileExW(tmpf, fname, MOVEFILE_REPLACE_EXISTING);
            }
        }
        // If raw from cache was stale/invalid, decoding fails -> retry once from network bypassing cache
    } else {
        std::string p = resolve_local_image_path(src, base_dir);
        // Normalize path without \\?\ prefix for reading
        std::wstring wp = utf8_to_wide((const uint8_t*)p.data(), p.size());
        HANDLE hf = CreateFileW(wp.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
        if (hf == INVALID_HANDLE_VALUE) {
            std::wstring wp2 = utf8_path_to_wide(p);
            hf = CreateFileW(wp2.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
        }
        if (hf == INVALID_HANDLE_VALUE) { put_completed(c, task_id, res); return; }
        LARGE_INTEGER sz{};
        if (GetFileSizeEx(hf, &sz) && sz.QuadPart > 0 && sz.QuadPart <= 256 * 1024 * 1024) {
            raw.resize((size_t)sz.QuadPart);
            DWORD rd = 0;
            if (ReadFile(hf, raw.data(), (DWORD)raw.size(), &rd, nullptr)) raw.resize(rd);
            else raw.clear();
        }
        CloseHandle(hf);
        if (raw.empty()) { put_completed(c, task_id, res); return; }

        if (looks_like_svg(p, raw)) {
            res.is_svg = true;
            res.svg_bytes = raw;
            // probe SVG dims from viewBox or width/height attributes
            std::string txt(raw.begin(), raw.begin() + std::min<size_t>(raw.size(), 4096));
            auto num_after = [&](const char *k) -> float {
                size_t p1 = txt.find(k);
                if (p1 == std::string::npos) return 0;
                size_t eq = txt.find('=', p1 + strlen(k));
                if (eq == std::string::npos) return 0;
                size_t st = eq + 1;
                while (st < txt.size() && (txt[st] == ' ' || txt[st] == '"' || txt[st] == '\'')) st++;
                return (float)atof(txt.c_str() + st);
            };
            float sw = num_after("width"), sh = num_after("height");
            if (sw <= 0 || sh <= 0) {
                size_t vb = txt.find("viewBox");
                if (vb != std::string::npos) {
                    const char *q = txt.c_str() + vb + 7;
                    while (*q == ' ' || *q == '=' || *q == '"') q++;
                    float a, b, cw, ch;
                    if (sscanf(q, "%f %f %f %f", &a, &b, &cw, &ch) == 4 || sscanf(q, "%f,%f,%f,%f", &a, &b, &cw, &ch) == 4) { sw = cw; sh = ch; }
                }
            }
            if (sw <= 0 || sh <= 0) { sw = 800; sh = 450; }
            float avail_w = (float)(target_w ? target_w : 760);
            float scale = std::min(avail_w / sw, 1.0f);
            if (sh * scale > 560.0f) scale = 560.0f / sh;
            res.aspect_w = sw * scale;
            res.aspect_h = sh * scale;
            res.w = (int)sw; res.h = (int)sh; res.orig_w = res.w; res.orig_h = res.h;
            res.ok = true;
            put_completed(c, task_id, res);
            return;
        }
    }

    int w = 0, h = 0, ow = 0, oh = 0;
    std::vector<uint8_t> bgra;
    bool ok = false;
    if (is_webp_data(raw.data(), raw.size())) {
        ok = decode_webp(raw, target_w, w, h, ow, oh, bgra);
    } else {
        ok = decode_wic(raw, target_w, w, h, ow, oh, bgra);
    }
    if (!ok) {
        // Retry WebP path if WIC failed on webp, or WIC fallback
        ok = decode_webp(raw, target_w, w, h, ow, oh, bgra);
    }
    if (!ok) { put_completed(c, task_id, res); return; }

    float tw = (float)w, th = (float)h;
    // Layout aspect ratio should be original ratio scaled to fit target_w and max height 560
    float avail_w = (float)(target_w ? target_w : 760);
    float orig_aspect_w = (float)ow, orig_aspect_h = (float)oh;
    float scale = std::min(avail_w / orig_aspect_w, 1.0f);
    if (orig_aspect_h * scale > 560.0f) scale = 560.0f / orig_aspect_h;
    res.ok = true;
    res.w = w; res.h = h; res.orig_w = ow; res.orig_h = oh;
    res.aspect_w = orig_aspect_w * scale;
    res.aspect_h = orig_aspect_h * scale;
    res.bgra = std::move(bgra);
    put_completed(c, task_id, res);
}

static void scan_md_recursive(const std::wstring &dir, std::vector<std::string> &out, int &count, const std::wstring &root_w) {
    if (count >= 3000) return;
    std::wstring search = dir + L"\\*";
    WIN32_FIND_DATAW fd;
    HANDLE h = FindFirstFileW(search.c_str(), &fd);
    if (h == INVALID_HANDLE_VALUE) return;
    do {
        std::wstring name = fd.cFileName;
        if (name == L"." || name == L"..") continue;
        if (!name.empty() && name[0] == L'.') continue; // skip dot files/dirs like original
        std::wstring full = dir + L"\\" + name;
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
            std::wstring low = name;
            for (auto &c : low) c = (wchar_t)towlower(c);
            if (low == L"node_modules" || low == L"target" || low == L"dist" || low == L"build" || low == L"vendor") continue;
            scan_md_recursive(full, out, count, root_w);
            if (count >= 3000) break;
        } else {
            std::wstring low = name;
            for (auto &c : low) c = (wchar_t)towlower(c);
            auto ends = [&](const wchar_t *s) { size_t l = wcslen(s); return low.size() >= l && low.compare(low.size() - l, l, s) == 0; };
            if (ends(L".md") || ends(L".markdown") || ends(L".mdown") || ends(L".mkd") || ends(L".txt") || ends(L".yaml") || ends(L".yml")) {
                if (full.rfind(L"\\\\?\\", 0) == 0) full = full.substr(4);
                out.push_back(wide_to_utf8(full.c_str(), (int)full.size()));
                count++;
            }
        }
    } while (FindNextFileW(h, &fd));
    FindClose(h);
}

} // namespace

extern "C" {

uint32_t sudu_probe_image_dims(const uint8_t *path, size_t n, uint32_t *out_w, uint32_t *out_h) {
    if (!path || !out_w || !out_h) return 0;
    std::string p((const char*)path, n);
    std::wstring wp = utf8_to_wide(path, n);
    HANDLE hf = CreateFileW(wp.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (hf == INVALID_HANDLE_VALUE) return 0;
    LARGE_INTEGER sz{};
    GetFileSizeEx(hf, &sz);
    size_t want = (size_t)std::min<int64_t>(sz.QuadPart, 65536);
    std::vector<uint8_t> head(std::max<size_t>(want, 64), 0);
    DWORD rd = 0;
    ReadFile(hf, head.data(), (DWORD)std::min<size_t>(head.size(), sz.QuadPart), &rd, nullptr);
    CloseHandle(hf);
    head.resize(rd);
    if (rd >= 24 && memcmp(head.data(), "\x89PNG\r\n\x1a\n", 8) == 0) {
        *out_w = (head[16] << 24) | (head[17] << 16) | (head[18] << 8) | head[19];
        *out_h = (head[20] << 24) | (head[21] << 16) | (head[22] << 8) | head[23];
        return (*out_w > 0 && *out_h > 0) ? 1u : 0u;
    }
    if (is_webp_data(head.data(), head.size())) {
        int w = 0, h = 0;
        if (WebPGetInfo(head.data(), head.size(), &w, &h)) { *out_w = w; *out_h = h; return 1u; }
    }
    // General fallback via WIC frame header
    IWICImagingFactory *wic = nullptr;
    CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    if (CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&wic)) == S_OK) {
        IWICStream *st = nullptr;
        wic->CreateStream(&st);
        st->InitializeFromMemory(head.data(), (DWORD)head.size());
        IWICBitmapDecoder *dec = nullptr;
        if (wic->CreateDecoderFromStream(st, nullptr, WICDecodeMetadataCacheOnLoad, &dec) == S_OK) {
            IWICBitmapFrameDecode *fr = nullptr;
            if (dec->GetFrame(0, &fr) == S_OK) {
                UINT fw, fh; fr->GetSize(&fw, &fh);
                *out_w = fw; *out_h = fh;
                fr->Release(); dec->Release(); st->Release(); wic->Release(); CoUninitialize();
                return 1u;
            }
            dec->Release();
        }
        st->Release(); wic->Release();
    }
    CoUninitialize();
    return 0;
}

uint64_t sudu_image_request(uint64_t win, uint64_t task_id, const uint8_t *src, size_t src_len, const uint8_t *base_dir, size_t base_len, uint32_t target_w) {
    WindowCtx *c = ctx_from_u64(win);
    if (!c) return 0;
    std::string s((const char*)src, src_len);
    std::string b(base_dir ? (const char*)base_dir : "", base_len);
    std::string cd;
    spawn_detached_worker([c, task_id, s, b, target_w, cd]() mutable {
        process_image_task(c, task_id, s, b, target_w, cd);
    });
    return task_id;
}

uint64_t sudu_take_decoded_image(uint64_t win, uint64_t task_id, float *out_dims2) {
    WindowCtx *c = ctx_from_u64(win);
    if (!c) return 0;
    PendingImageResult pr;
    {
        std::lock_guard<std::mutex> lk(c->img_mu);
        auto it = c->completed_images.find(task_id);
        if (it == c->completed_images.end()) return 0;
        pr = std::move(it->second);
        c->completed_images.erase(it);
    }
    if (!pr.ok) return 0;

    GpuImage gi;
    if (pr.is_svg) {
        // Create SVG document from memory stream via IStream (UTF-8 with BOM or XML declaration)
        std::vector<uint8_t> bom_utf8 = {0xEF, 0xBB, 0xBF};
        bom_utf8.insert(bom_utf8.end(), pr.svg_bytes.begin(), pr.svg_bytes.end());
        HGLOBAL hg = GlobalAlloc(GMEM_MOVEABLE, bom_utf8.size());
        if (!hg) return 0;
        void *ptr = GlobalLock(hg);
        memcpy(ptr, bom_utf8.data(), bom_utf8.size());
        GlobalUnlock(hg);
        IStream *st = nullptr;
        if (CreateStreamOnHGlobal(hg, TRUE, &st) != S_OK) { GlobalFree(hg); return 0; }
        // Use factory5? SVG document creation needs ID2D1DeviceContext5
        ID2D1DeviceContext5 *dc5 = nullptr;
        ID2D1DeviceContext5 *dc5_c = nullptr;
        if (c->dc->QueryInterface(__uuidof(ID2D1DeviceContext5), (void**)&dc5) == S_OK) {
            // Get factory from dc
            ID2D1Factory *fac0 = nullptr;
            c->dc->GetFactory(&fac0);
            ID2D1Factory5 *f5 = nullptr;
            if (fac0) fac0->QueryInterface(__uuidof(ID2D1Factory5), (void**)&f5);
            fac0->Release();
            if (f5) {
                // Create temporary device context to draw SVG into a bitmap (cached raster at target size so DPI/color consistent)
                ID2D1DeviceContext5 *tmpdc = nullptr;
                ID2D1DeviceContext *tmpdc_base = nullptr;
                c->d2d_dev->CreateDeviceContext(D2D1_DEVICE_CONTEXT_OPTIONS_NONE, &tmpdc_base);
                if (tmpdc_base) tmpdc_base->QueryInterface(__uuidof(ID2D1DeviceContext5), (void**)&tmpdc);
                if (tmpdc_base) tmpdc_base->Release();
                if (!tmpdc) {
                    if (f5) f5->Release();
                    dc5->Release();
                    st->Release();
                    return 0;
                }
                ID2D1Bitmap1 *bmp = nullptr;
                int bw = std::max(1, (int)std::lround(pr.aspect_w * c->dpi_scale * 1.5f));
                int bh = std::max(1, (int)std::lround(pr.aspect_h * c->dpi_scale * 1.5f));
                D2D1_BITMAP_PROPERTIES1 bp = D2D1::BitmapProperties1(D2D1_BITMAP_OPTIONS_TARGET, D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED));
                tmpdc->CreateBitmap(D2D1::SizeU((UINT32)bw, (UINT32)bh), nullptr, bw * 4, &bp, &bmp);
                if (bmp) {
                    ID2D1Image *oldT = nullptr;
                    tmpdc->GetTarget(&oldT);
                    tmpdc->SetTarget(bmp);
                    ID2D1SvgDocument *doc = nullptr;
                    dc5->CreateSvgDocument(st, D2D1::SizeF((float)bw, (float)bh), &doc);
                    tmpdc->BeginDraw();
                    tmpdc->Clear(D2D1::ColorF(1,1,1,0));
                    if (doc) tmpdc->DrawSvgDocument(doc);
                    tmpdc->EndDraw();
                    // A fresh device context has no target, so GetTarget() leaves oldT null.
                    // SetTarget(nullptr) is fine, but releasing a null target crashes.
                    tmpdc->SetTarget(oldT);
                    if (oldT) oldT->Release();
                    tmpdc->Release();
                    gi.bmp = bmp;
                    gi.w = pr.aspect_w; gi.h = pr.aspect_h;
                    if (doc) doc->Release();
                }
                if (f5) f5->Release();
            }
            dc5->Release();
        }
        st->Release();
    } else {
        if (pr.bgra.empty()) return 0;
        D2D1_BITMAP_PROPERTIES1 bp = D2D1::BitmapProperties1(D2D1_BITMAP_OPTIONS_NONE, D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED));
        ID2D1Bitmap1 *bmp = nullptr;
        if (c->dc->CreateBitmap(D2D1::SizeU((UINT32)pr.w, (UINT32)pr.h), pr.bgra.data(), (UINT32)(pr.w * 4), &bp, &bmp) != S_OK || !bmp) {
            return 0;
        }
        gi.bmp = bmp;
        gi.w = pr.aspect_w;
        gi.h = pr.aspect_h;
    }
    if (out_dims2) { out_dims2[0] = gi.w; out_dims2[1] = gi.h; }
    uint64_t handle = c->next_image_handle++;
    c->images[handle] = gi;
    return handle;
}

void sudu_draw_image(uint64_t win, uint64_t img, float x, float y, float w, float h, float alpha) {
    WindowCtx *c = ctx_from_u64(win);
    if (!c || !c->dc) return;
    auto it = c->images.find(img);
    if (it == c->images.end()) return;
    c->dc->DrawBitmap(it->second.bmp, D2D1::RectF(x, y, x + w, y + h), alpha, D2D1_BITMAP_INTERPOLATION_MODE_LINEAR, nullptr);
}

void sudu_free_image(uint64_t img) {
    std::lock_guard<std::mutex> lk(g_ctx_mu);
    for (auto *c : g_ctxs) {
        auto it = c->images.find(img);
        if (it != c->images.end()) {
            if (it->second.bmp) it->second.bmp->Release();
            if (it->second.svg_doc) it->second.svg_doc->Release();
            c->images.erase(it);
        }
    }
}

// ---------------- File IO ----------------
uint64_t sudu_read_file(const uint8_t *path, size_t n, uint8_t *out, size_t cap) {
    if (!path || n == 0) return 0;
    std::string p((const char*)path, n);
    std::vector<uint8_t> raw;
    if (!read_entire_local(p, raw)) return 0;
    std::string utf8 = bytes_to_utf8_lossy(raw.data(), raw.size());
    if (out && cap > 0) {
        size_t m = std::min(cap, utf8.size());
        memcpy(out, utf8.data(), m);
    }
    return (uint64_t)utf8.size();
}

uint32_t sudu_write_file_atomic(const uint8_t *path, size_t n, const uint8_t *data, size_t data_n) {
    if (!path || n == 0) return 0;
    std::wstring wp = utf8_path_to_wide(std::string((const char*)path, n));
    std::wstring tmp = wp + L".sudu_tmp";
    HANDLE hf = CreateFileW(tmp.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (hf == INVALID_HANDLE_VALUE) return 0;
    DWORD wr = 0;
    BOOL ok = TRUE;
    if (data_n > 0) ok = WriteFile(hf, data, (DWORD)data_n, &wr, nullptr);
    FlushFileBuffers(hf);
    CloseHandle(hf);
    if (!ok) { DeleteFileW(tmp.c_str()); return 0; }
    if (!MoveFileExW(tmp.c_str(), wp.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
        // Fallback: try non-prefixed path if MoveFile failed
        std::string orig((const char*)path, n);
        for (char &c : orig) if (c == '/') c = '\\';
        std::wstring wp2 = utf8_to_wide((const uint8_t*)orig.data(), orig.size());
        std::wstring tmp2 = wp2 + L".sudu_tmp";
        MoveFileW(tmp.c_str(), tmp2.c_str());
        if (MoveFileExW(tmp2.c_str(), wp2.c_str(), MOVEFILE_REPLACE_EXISTING)) return 1;
        DeleteFileW(tmp.c_str());
        return 0;
    }
    return 1;
}

uint64_t sudu_get_file_mtime(const uint8_t *path, size_t n) {
    if (!path || n == 0) return 0;
    std::wstring wp = utf8_path_to_wide(std::string((const char*)path, n));
    WIN32_FILE_ATTRIBUTE_DATA d{};
    if (!GetFileAttributesExW(wp.c_str(), GetFileExInfoStandard, &d)) {
        // also check directory path
        std::string p2((const char*)path, n);
        for (char &c : p2) if (c == '/') c = '\\';
        std::wstring wp2 = utf8_to_wide((const uint8_t*)p2.data(), p2.size());
        if (!GetFileAttributesExW(wp2.c_str(), GetFileExInfoStandard, &d)) return 0;
    }
    ULARGE_INTEGER t{};
    t.LowPart = d.ftLastWriteTime.dwLowDateTime;
    t.HighPart = d.ftLastWriteTime.dwHighDateTime;
    return t.QuadPart;
}

// ---------------- Dialogs / Clipboard / Shell ----------------
static std::string open_dialog_impl(HWND hwnd, bool folder, const std::string &def_name) {
    IFileDialog *dlg = nullptr;
    HRESULT hr = folder
        ? CoCreateInstance(CLSID_FileOpenDialog, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&dlg))
        : CoCreateInstance(CLSID_FileOpenDialog, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&dlg));
    if (!folder && def_name == "__SAVE__") {
        IFileSaveDialog *sd = nullptr;
        if (CoCreateInstance(CLSID_FileSaveDialog, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&sd)) == S_OK) {
            COMDLG_FILTERSPEC spec[] = {{L"Markdown", L"*.md"}, {L"Text", L"*.txt"}, {L"YAML", L"*.yaml;*.yml"}, {L"All Files", L"*.*"}};
            sd->SetFileTypes(4, spec);
            sd->SetDefaultExtension(L"md");
            std::wstring wdef = utf8_to_wide((const uint8_t*)def_name.c_str(), def_name.size());
            std::string last = def_name;
            size_t sl = last.find_last_of("\\/");
            if (sl != std::string::npos) wdef = utf8_to_wide((const uint8_t*)last.substr(sl + 1).c_str(), last.size() - sl - 1);
            sd->SetFileName(wdef.c_str());
            if (sd->Show(hwnd) == S_OK) {
                IShellItem *item = nullptr;
                if (sd->GetResult(&item) == S_OK) {
                    PWSTR p = nullptr;
                    item->GetDisplayName(SIGDN_FILESYSPATH, &p);
                    std::string r = wide_to_utf8(p, (int)wcslen(p));
                    CoTaskMemFree(p);
                    item->Release(); sd->Release();
                    return r;
                }
            }
            sd->Release();
        }
        return "";
    }

    if (!dlg) return "";
    DWORD opts = 0;
    dlg->GetOptions(&opts);
    if (folder) dlg->SetOptions(opts | FOS_PICKFOLDERS | FOS_FORCEFILESYSTEM);
    else dlg->SetOptions(opts | FOS_FORCEFILESYSTEM);
    COMDLG_FILTERSPEC spec[] = {
        {L"Documents (*.md, *.markdown, *.txt, *.yaml, *.yml)", L"*.md;*.markdown;*.txt;*.yaml;*.yml"},
        {L"Markdown (*.md)", L"*.md;*.markdown"},
        {L"Text (*.txt)", L"*.txt"},
        {L"YAML (*.yaml, *.yml)", L"*.yaml;*.yml"},
        {L"All Files (*.*)", L"*.*"}
    };
    if (!folder) dlg->SetFileTypes(5, spec);
    if (dlg->Show(hwnd) == S_OK) {
        IShellItem *item = nullptr;
        if (dlg->GetResult(&item) == S_OK) {
            PWSTR p = nullptr;
            item->GetDisplayName(SIGDN_FILESYSPATH, &p);
            std::string r = wide_to_utf8(p, (int)wcslen(p));
            CoTaskMemFree(p);
            item->Release(); dlg->Release();
            return r;
        }
    }
    dlg->Release();
    return "";
}

static void write_capped(const std::string &s, uint8_t *out, size_t cap) {
    if (out && cap > 0) {
        size_t n = std::min(cap - 1, s.size());
        memcpy(out, s.data(), n);
        out[n] = 0;
    }
}

uint32_t sudu_open_dialog(uint64_t win, uint8_t *out, size_t cap) {
    WindowCtx *c = ctx_from_u64(win);
    std::string r = open_dialog_impl(c ? c->hwnd : nullptr, false, "");
    write_capped(r, out, cap);
    return (uint32_t)r.size();
}

uint32_t sudu_open_folder_dialog(uint64_t win, uint8_t *out, size_t cap) {
    WindowCtx *c = ctx_from_u64(win);
    std::string r = open_dialog_impl(c ? c->hwnd : nullptr, true, "");
    write_capped(r, out, cap);
    return (uint32_t)r.size();
}

uint32_t sudu_save_dialog(uint64_t win, const uint8_t *def_name, size_t dn, uint8_t *out, size_t cap) {
    WindowCtx *c = ctx_from_u64(win);
    std::string d = def_name ? std::string((const char*)def_name, dn) : "untitled.md";
    IFileSaveDialog *sd = nullptr;
    if (CoCreateInstance(CLSID_FileSaveDialog, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&sd)) == S_OK) {
        COMDLG_FILTERSPEC spec[] = {{L"Markdown (*.md)", L"*.md"}, {L"Text (*.txt)", L"*.txt"}, {L"YAML (*.yaml, *.yml)", L"*.yaml;*.yml"}, {L"All Files (*.*)", L"*.*"}};
        sd->SetFileTypes(4, spec);
        sd->SetDefaultExtension(L"md");
        std::wstring wdef = utf8_to_wide((const uint8_t*)d.data(), d.size());
        sd->SetFileName(wdef.c_str());
        std::string res;
        if (sd->Show(c ? c->hwnd : nullptr) == S_OK) {
            IShellItem *item = nullptr;
            if (sd->GetResult(&item) == S_OK) {
                PWSTR p = nullptr;
                item->GetDisplayName(SIGDN_FILESYSPATH, &p);
                res = wide_to_utf8(p, (int)wcslen(p));
                CoTaskMemFree(p);
                item->Release();
            }
        }
        sd->Release();
        write_capped(res, out, cap);
        return (uint32_t)res.size();
    }
    return 0;
}

uint32_t sudu_clipboard_set(uint64_t win, const uint8_t *s, size_t n) {
    WindowCtx *c = ctx_from_u64(win);
    HWND hwnd = c ? c->hwnd : nullptr;
    if (!OpenClipboard(hwnd)) return 0;
    EmptyClipboard();
    std::wstring w = utf8_to_wide(s, n);
    size_t bytes = (w.size() + 1) * sizeof(wchar_t);
    HGLOBAL h = GlobalAlloc(GMEM_MOVEABLE, bytes);
    if (h) {
        void *p = GlobalLock(h);
        memcpy(p, w.c_str(), bytes);
        GlobalUnlock(h);
        SetClipboardData(CF_UNICODETEXT, h);
    }
    CloseClipboard();
    return 1;
}

uint32_t sudu_clipboard_get(uint64_t win, uint8_t *out, size_t cap) {
    WindowCtx *c = ctx_from_u64(win);
    HWND hwnd = c ? c->hwnd : nullptr;
    if (!OpenClipboard(hwnd)) return 0;
    HANDLE h = GetClipboardData(CF_UNICODETEXT);
    std::string u8;
    if (h) {
        wchar_t *p = (wchar_t*)GlobalLock(h);
        if (p) { u8 = wide_to_utf8(p, (int)wcslen(p)); GlobalUnlock(h); }
    }
    CloseClipboard();
    write_capped(u8, out, cap);
    return (uint32_t)u8.size();
}

uint32_t sudu_shell_open(uint64_t win, const uint8_t *s, size_t n) {
    if (!s || n == 0) return 0;
    WindowCtx *c = ctx_from_u64(win);
    std::wstring w = utf8_to_wide(s, n);
    HINSTANCE r = ShellExecuteW(c ? c->hwnd : nullptr, L"open", w.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
    return reinterpret_cast<intptr_t>(r) > 32 ? 1u : 0u;
}

uint32_t sudu_reveal_in_explorer(const uint8_t *path, size_t n) {
    if (!path || n == 0) return 0;
    std::string p((const char*)path, n);
    for (char &c : p) if (c == '/') c = '\\';
    std::wstring w = utf8_to_wide((const uint8_t*)p.data(), p.size());
    std::wstring cmd = L"/select,\"" + w + L"\"";
    ShellExecuteW(nullptr, L"open", L"explorer.exe", cmd.c_str(), nullptr, SW_SHOWNORMAL);
    return 1;
}

void sudu_enable_dropfiles(uint64_t win) {
    WindowCtx *c = ctx_from_u64(win);
    if (c && c->hwnd) DragAcceptFiles(c->hwnd, TRUE);
}

uint64_t sudu_scan_folder_md(const uint8_t *root, size_t n, uint8_t *out_buf, size_t cap) {
    if (!root || n == 0) return 0;
    std::wstring rw = utf8_to_wide(root, n);
    std::vector<std::string> files;
    int count = 0;
    scan_md_recursive(rw, files, count, rw);
    std::sort(files.begin(), files.end(), [](const std::string &a, const std::string &b) {
        std::string la = a, lb = b;
        for (char &c : la) c = (char)tolower((unsigned char)c);
        for (char &c : lb) c = (char)tolower((unsigned char)c);
        return la < lb;
    });
    std::string joined;
    for (size_t i = 0; i < files.size(); i++) {
        if (i) joined.push_back('\n');
        joined += files[i];
    }
    write_capped(joined, out_buf, cap);
    return (uint64_t)files.size();
}

// ---------------- IME & System ----------------
void sudu_ime_set_cursor(uint64_t win, float x, float y, float h) {
    WindowCtx *c = ctx_from_u64(win);
    if (!c || !c->hwnd) return;
    HIMC himc = ImmGetContext(c->hwnd);
    if (!himc) return;
    COMPOSITIONFORM cf{};
    cf.dwStyle = CFS_POINT;
    cf.ptCurrentPos.x = (LONG)std::lround(x * c->dpi_scale);
    cf.ptCurrentPos.y = (LONG)std::lround((y + h) * c->dpi_scale);
    ImmSetCompositionWindow(himc, &cf);
    CANDIDATEFORM cand{};
    cand.dwIndex = 0;
    cand.dwStyle = CFS_CANDIDATEPOS;
    cand.ptCurrentPos.x = (LONG)std::lround(x * c->dpi_scale);
    cand.ptCurrentPos.y = (LONG)std::lround((y + h + 2) * c->dpi_scale);
    ImmSetCandidateWindow(himc, &cand);
    ImmReleaseContext(c->hwnd, himc);
}

uint64_t sudu_ime_is_composing(uint64_t win) {
    WindowCtx *c = ctx_from_u64(win);
    if (!c || !c->hwnd) return 0;
    HIMC himc = ImmGetContext(c->hwnd);
    if (!himc) return 0;
    LONG s = ImmGetCompositionStringW(himc, GCS_COMPSTR, nullptr, 0);
    ImmReleaseContext(c->hwnd, himc);
    return s > 0 ? 1u : 0u;
}

uint64_t sudu_get_system_locale_lang() {
    LANGID lid = GetUserDefaultUILanguage();
    WORD primary = PRIMARYLANGID(lid);
    return primary == LANG_CHINESE ? 0u : 1u;
}

uint64_t sudu_now_ns() {
    LARGE_INTEGER f, c;
    QueryPerformanceFrequency(&f);
    QueryPerformanceCounter(&c);
    return (uint64_t)((long double)c.QuadPart * 1000000000.0L / (long double)f.QuadPart);
}

} // extern "C"

#include <wincodec.h>

uint32_t encode_staging_png(WindowCtx *c, ID3D11Texture2D *src, const std::wstring &wp) {
    D3D11_TEXTURE2D_DESC desc;
    src->GetDesc(&desc);
    desc.Usage = D3D11_USAGE_STAGING;
    desc.BindFlags = 0;
    desc.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
    desc.MiscFlags = 0;
    ID3D11Texture2D *stg = nullptr;
    HRESULT hr = c->d3d->CreateTexture2D(&desc, nullptr, &stg);
    if (hr != S_OK || !stg) return 0;
    c->d3d_ctx->CopyResource(stg, src);
    c->d3d_ctx->Flush();
    D3D11_MAPPED_SUBRESOURCE ms{};
    hr = c->d3d_ctx->Map(stg, 0, D3D11_MAP_READ, 0, &ms);
    uint32_t ok = 0;
    if (hr == S_OK) {
        IWICImagingFactory *wic = nullptr;
        if (CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&wic)) == S_OK) {
            IWICStream *stream = nullptr;
            wic->CreateStream(&stream);
            if (stream->InitializeFromFilename(wp.c_str(), GENERIC_WRITE) == S_OK) {
                IWICBitmapEncoder *enc = nullptr;
                if (wic->CreateEncoder(GUID_ContainerFormatPng, nullptr, &enc) == S_OK) {
                    if (enc->Initialize(stream, WICBitmapEncoderNoCache) == S_OK) {
                        IWICBitmapFrameEncode *fe = nullptr;
                        if (enc->CreateNewFrame(&fe, nullptr) == S_OK) {
                            fe->Initialize(nullptr);
                            fe->SetSize(desc.Width, desc.Height);
                            WICPixelFormatGUID pfFmt = GUID_WICPixelFormat32bppBGRA; fe->SetPixelFormat(&pfFmt);
                            for (UINT y = 0; y < desc.Height && ok == 0; y++) {
                                const uint8_t *row = (const uint8_t*)ms.pData + y * ms.RowPitch;
                                // WIC SetPixels on slices? Write line-by-line via WritePixels after committing size? WritePixels needs full frame; build vector
                            }
                            std::vector<uint8_t> px((size_t)desc.Width * desc.Height * 4);
                            for (UINT y = 0; y < desc.Height; y++) {
                                memcpy(px.data() + (size_t)y * desc.Width * 4, (const uint8_t*)ms.pData + y * ms.RowPitch, (size_t)desc.Width * 4);
                            }
                            fe->WritePixels(desc.Height, desc.Width * 4, (UINT)px.size(), px.data());
                            fe->Commit();
                            fe->Release();
                            enc->Commit();
                            ok = 1;
                        }
                    }
                    enc->Release();
                }
            }
            stream->Release();
            wic->Release();
        }
        c->d3d_ctx->Unmap(stg, 0);
    }
    stg->Release();
    return ok;
}

uint32_t sudu_capture_backbuffer_now(WindowCtx *c, const std::wstring &wp) {
    if (!c || !c->swapchain || !c->d3d_ctx) return 0;
    IDXGISurface *surf = nullptr;
    if (c->swapchain->GetBuffer(0, __uuidof(IDXGISurface), (void**)&surf) != S_OK || !surf) return 0;
    ID3D11Texture2D *tex = nullptr;
    uint32_t ok = 0;
    if (surf->QueryInterface(__uuidof(ID3D11Texture2D), (void**)&tex) == S_OK && tex) {
        ok = encode_staging_png(c, tex, wp);
        tex->Release();
    }
    surf->Release();
    return ok;
}

extern "C" uint32_t sudu_capture_window_png(uint64_t win, const uint8_t *path, size_t n) {
    WindowCtx *c = ctx_from_u64(win);
    if (!c || !path || n == 0) return 0;
    c->capture_path = utf8_to_wide(path, n);
    c->capture_pending = true;
    c->capture_result = 0;
    return 1;
}

extern "C" uint32_t sudu_capture_flush(uint64_t win) {
    WindowCtx *c = ctx_from_u64(win);
    if (!c) return 0;
    int guard = 0;
    while (c->capture_pending && guard < 20) {
        MSG msg;
        while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) { TranslateMessage(&msg); DispatchMessageW(&msg); }
        Sleep(1);
        guard++;
    }
    return c->capture_result;
}


extern "C" uint64_t sudu_clear_img_cache() {
    const char *la = getenv("LOCALAPPDATA");
    std::string dir = std::string(la ? la : "C:\\Temp") + "\\sudu\\imgcache";
    for (char &c : dir) if (c == '/') c = '\\';
    std::wstring wdir = utf8_to_wide((const uint8_t*)dir.data(), dir.size());
    std::wstring pattern = wdir + L"\\*";
    WIN32_FIND_DATAW fd;
    HANDLE h = FindFirstFileW(pattern.c_str(), &fd);
    uint64_t count = 0;
    if (h != INVALID_HANDLE_VALUE) {
        do {
            if (wcscmp(fd.cFileName, L".") == 0 || wcscmp(fd.cFileName, L"..") == 0) continue;
            std::wstring fp = wdir + L"\\" + fd.cFileName;
            if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) {
                if (DeleteFileW(fp.c_str())) count++;
            }
        } while (FindNextFileW(h, &fd));
        FindClose(h);
    }
    return count;
}

extern "C" uint64_t sudu_file_size_bytes(const uint8_t *path, size_t n) {
    if (!path || n == 0) return 0;
    std::string p((const char*)path, n);
    for (char &c : p) if (c == '/') c = '\\';
    std::wstring wp = utf8_to_wide((const uint8_t*)p.data(), p.size());
    WIN32_FILE_ATTRIBUTE_DATA d{};
    if (!GetFileAttributesExW(wp.c_str(), GetFileExInfoStandard, &d)) return 0;
    LARGE_INTEGER sz;
    sz.LowPart = d.nFileSizeLow;
    sz.HighPart = d.nFileSizeHigh;
    return (uint64_t)sz.QuadPart;
}

