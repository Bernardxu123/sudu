#include <windows.h>
#include <stdio.h>
#include <string.h>
// Parse .res file: records of (DataSize DWORD, HeaderSize DWORD, TYPE, NAME, DWORD fields, flags, lang, ver, chars)
// Simpler: use rc-style parsing of .res binary records per PE format specification
int main(int argc, char **argv) {
    if (argc < 4) { printf("usage: embed_res.exe target.exe icon.ico manifest.xml\n"); return 2; }
    // Update icon group + manifest via UpdateResource from raw files
    // Build icon resource manually from .ico file:
    HANDLE hf = CreateFileA(argv[2], GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
    if (hf == INVALID_HANDLE_VALUE) { printf("cannot open ico\n"); return 1; }
    DWORD icoSz = GetFileSize(hf, nullptr);
    unsigned char *ico = new unsigned char[icoSz];
    DWORD rd = 0; ReadFile(hf, ico, icoSz, &rd, nullptr); CloseHandle(hf);
    unsigned short imgCount = *(unsigned short*)(ico + 4);
    // Build GRPICONDIR (type resource)
    unsigned char grp[6 + 14 * 16];
    memset(grp, 0, sizeof(grp));
    *(unsigned short*)(grp + 0) = 0; *(unsigned short*)(grp + 2) = 1; *(unsigned short*)(grp + 4) = imgCount;
    int pos = 6 + 8;
    for (int i = 0; i < imgCount && i < 16; i++) {
        int entry = 6 + i * 16;
        int len = *(unsigned int*)(ico + entry + 8);
        int offset = *(unsigned int*)(ico + entry + 12);
        grp[pos + 0] = ico[entry + 0]; grp[pos + 1] = ico[entry + 1];
        grp[pos + 2] = ico[entry + 2]; grp[pos + 3] = ico[entry + 3];
        *(unsigned short*)(grp + pos + 4) = *(unsigned short*)(ico + entry + 4);
        *(unsigned short*)(grp + pos + 6) = *(unsigned short*)(ico + entry + 6);
        *(unsigned int*)(grp + pos + 8) = (unsigned int)len;
        *(unsigned short*)(grp + pos + 12) = (unsigned short)(i + 1);
        // Write RT_ICON i+1
        HANDLE hr = BeginUpdateResourceA(argv[1], FALSE);
        if (!hr) { printf("BeginUpdateResource failed err=%lu\n", GetLastError()); return 1; }
        if (!UpdateResourceA(hr, (LPCSTR)3 /*RT_ICON*/, MAKEINTRESOURCEA(i + 1), MAKELANGID(LANG_NEUTRAL, SUBLANG_NEUTRAL), ico + offset, len)) {
            printf("UpdateResource RT_ICON %d failed err=%lu\n", i+1, GetLastError());
        }
        EndUpdateResourceA(hr, FALSE);
        pos += 14;
    }
    HANDLE hr2 = BeginUpdateResourceA(argv[1], FALSE);
    if (hr2) {
        UpdateResourceA(hr2, MAKEINTRESOURCEA(14) /*RT_GROUP_ICON*/, MAKEINTRESOURCEA(1), MAKELANGID(LANG_NEUTRAL, SUBLANG_NEUTRAL), grp, pos);
        EndUpdateResourceA(hr2, FALSE);
    }
    // Manifest RT_MANIFEST (24) id 1
    hf = CreateFileA(argv[3], GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
    if (hf != INVALID_HANDLE_VALUE) {
        DWORD msz = GetFileSize(hf, nullptr);
        unsigned char *m = new unsigned char[msz + 1];
        ReadFile(hf, m, msz, &rd, nullptr); CloseHandle(hf);
        HANDLE hr3 = BeginUpdateResourceA(argv[1], FALSE);
        if (hr3) {
            BOOL ok = UpdateResourceA(hr3, MAKEINTRESOURCEA(24), MAKEINTRESOURCEA(1), MAKELANGID(LANG_NEUTRAL, SUBLANG_NEUTRAL), m, msz);
            if (!ok) printf("UpdateResource manifest failed err=%lu\n", GetLastError());
            EndUpdateResourceA(hr3, FALSE);
        }
        delete[] m;
    }
    delete[] ico;
    printf("embedded icon (%d images) + manifest into %s\n", (int)imgCount, argv[1]);
    return 0;
}
