// Auto-detect text encoding and convert to UTF-8 (UTF-8 BOM, UTF-16LE/BE, GBK/GB18030 fallback)
#include "internal.h"
#include <vector>
#include <string>

extern "C" uint64_t sudu_decode_file_utf8(const uint8_t *path, size_t path_len, uint8_t *out, size_t out_cap) {
    if (!path || !out) return 0;
    std::string p((const char*)path, path_len);
    for (char &c : p) if (c == '/') c = '\\';
    std::wstring wp = (p.size() >= 3 && ((p[0] >= 'A' && p[0] <= 'Z') || (p[0] >= 'a' && p[0] <= 'z')) && p[1] == ':' && p[2] == '\\')
        ? utf8_path_to_wide(p)
        : utf8_to_wide((const uint8_t*)p.data(), p.size());
    HANDLE hf = CreateFileW(wp.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (hf == INVALID_HANDLE_VALUE) return 0;
    LARGE_INTEGER sz{};
    if (!GetFileSizeEx(hf, &sz) || sz.QuadPart <= 0 || sz.QuadPart > 512ull * 1024 * 1024) {
        CloseHandle(hf); return 0;
    }
    std::vector<uint8_t> raw((size_t)sz.QuadPart);
    DWORD rd = 0;
    BOOL ok = ReadFile(hf, raw.data(), (DWORD)raw.size(), &rd, nullptr);
    CloseHandle(hf);
    if (!ok || rd == 0) { return 0; }
    raw.resize(rd);

    const char *src = (const char*)raw.data();
    size_t len = raw.size();
    UINT codepage = CP_UTF8;
    int u16_offset = 0;
    BOOL u16_le = TRUE;

    if (len >= 3 && (uint8_t)src[0] == 0xEF && (uint8_t)src[1] == 0xBB && (uint8_t)src[2] == 0xBF) {
        src += 3; len -= 3; codepage = CP_UTF8;
    } else if (len >= 2 && (uint8_t)src[0] == 0xFF && (uint8_t)src[1] == 0xFE) {
        u16_offset = 2; codepage = 1200; u16_le = TRUE;
    } else if (len >= 2 && (uint8_t)src[0] == 0xFE && (uint8_t)src[1] == 0xFF) {
        u16_offset = 2; codepage = 1201; u16_le = FALSE;
    } else {
        // Check strict UTF-8 validity via MultiByteToWideChar MB_ERR_INVALID_CHARS
        int cnt = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, src, (int)len, nullptr, 0);
        if (cnt <= 0) {
            codepage = 54936; // GB18030 (superset of GBK)
        }
    }

    std::wstring w;
    if (codepage == 1200 || codepage == 1201) {
        size_t bytes = (len > (size_t)u16_offset) ? (len - (size_t)u16_offset) : 0;
        size_t chars = bytes / 2;
        std::vector<wchar_t> tmp(chars + 1, L'\0');
        const uint8_t *p = raw.data() + u16_offset;
        for (size_t i = 0; i < chars; i++) {
            uint16_t v = u16_le ? (uint16_t)(p[i*2] | (p[i*2+1] << 8)) : (uint16_t)((p[i*2] << 8) | p[i*2+1]);
            tmp[i] = (wchar_t)v;
        }
        w.assign(tmp.data(), chars);
    } else {
        int cnt = MultiByteToWideChar((UINT)codepage, (codepage == CP_UTF8 ? MB_ERR_INVALID_CHARS : 0), src, (int)len, nullptr, 0);
        if (cnt <= 0 && codepage != CP_UTF8) {
            codepage = CP_UTF8;
            cnt = MultiByteToWideChar(CP_UTF8, 0, src, (int)len, nullptr, 0);
        }
        if (cnt > 0) {
            w.resize((size_t)cnt, L'\0');
            MultiByteToWideChar((UINT)codepage, (codepage == CP_UTF8 ? MB_ERR_INVALID_CHARS : 0), src, (int)len, &w[0], cnt);
        }
    }
    std::string utf8 = wide_to_utf8(w.c_str(), (int)w.size());
    if (utf8.size() > out_cap) return 0;
    if (!utf8.empty()) memcpy(out, utf8.data(), utf8.size());
    return (uint64_t)utf8.size();
}
