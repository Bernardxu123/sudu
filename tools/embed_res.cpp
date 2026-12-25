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
    if (imgCount > 16) imgCount = 16;
    // Build GRPICONDIR (6-byte header + 14-byte entries)
    unsigned char grp[6 + 14 * 16];
    memset(grp, 0, sizeof(grp));
    *(unsigned short*)(grp + 0) = 0;
    *(unsigned short*)(grp + 2) = 1;
    *(unsigned short*)(grp + 4) = imgCount;
    HANDLE hr = BeginUpdateResourceA(argv[1], FALSE);
    if (!hr) { printf("BeginUpdateResource failed err=%lu\n", GetLastError()); delete[] ico; return 1; }
    int pos = 6;
    for (int i = 0; i < imgCount; i++) {
        int entry = 6 + i * 16;
        unsigned int len = *(unsigned int*)(ico + entry + 8);
        unsigned int offset = *(unsigned int*)(ico + entry + 12);
        if ((unsigned long long)offset + len > icoSz) {
            printf("ico entry %d out of bounds\n", i);
            EndUpdateResourceA(hr, TRUE);
            delete[] ico;
            return 1;
        }
        grp[pos + 0] = ico[entry + 0];
        grp[pos + 1] = ico[entry + 1];
        grp[pos + 2] = ico[entry + 2];
        grp[pos + 3] = ico[entry + 3];
        *(unsigned short*)(grp + pos + 4) = *(unsigned short*)(ico + entry + 4);
        *(unsigned short*)(grp + pos + 6) = *(unsigned short*)(ico + entry + 6);
        *(unsigned int*)(grp + pos + 8) = len;
        *(unsigned short*)(grp + pos + 12) = (unsigned short)(i + 1);
        if (!UpdateResourceA(hr, MAKEINTRESOURCEA(3), MAKEINTRESOURCEA(i + 1), MAKELANGID(LANG_NEUTRAL, SUBLANG_NEUTRAL), ico + offset, len)) {
            printf("UpdateResource RT_ICON %d failed err=%lu\n", i + 1, GetLastError());
            EndUpdateResourceA(hr, TRUE);
            delete[] ico;
            return 1;
        }
        pos += 14;
    }
    if (!UpdateResourceA(hr, MAKEINTRESOURCEA(14), MAKEINTRESOURCEA(1), MAKELANGID(LANG_NEUTRAL, SUBLANG_NEUTRAL), grp, pos)) {
        printf("UpdateResource RT_GROUP_ICON failed err=%lu\n", GetLastError());
        EndUpdateResourceA(hr, TRUE);
        delete[] ico;
        return 1;
    }
    hf = CreateFileA(argv[3], GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
    if (hf != INVALID_HANDLE_VALUE) {
        DWORD msz = GetFileSize(hf, nullptr);
        unsigned char *m = new unsigned char[msz + 1];
        ReadFile(hf, m, msz, &rd, nullptr);
        CloseHandle(hf);
        if (!UpdateResourceA(hr, MAKEINTRESOURCEA(24), MAKEINTRESOURCEA(1), MAKELANGID(LANG_NEUTRAL, SUBLANG_NEUTRAL), m, msz)) {
            printf("UpdateResource manifest failed err=%lu\n", GetLastError());
        }
        delete[] m;
    }
    if (!EndUpdateResourceA(hr, FALSE)) {
        printf("EndUpdateResource failed err=%lu\n", GetLastError());
        delete[] ico;
        return 1;
    }
    delete[] ico;
        // Set PE subsystem to GUI (2) so no console window pops up
    HANDLE hExe = CreateFileA(argv[1], GENERIC_READ | GENERIC_WRITE, 0, nullptr, OPEN_EXISTING, 0, nullptr);
    if (hExe != INVALID_HANDLE_VALUE) {
        DWORD fsz = GetFileSize(hExe, nullptr);
        unsigned char *fb = new unsigned char[fsz];
        DWORD rdn = 0, wrn = 0;
        ReadFile(hExe, fb, fsz, &rdn, nullptr);
        SetFilePointer(hExe, 0, nullptr, FILE_BEGIN);
        IMAGE_DOS_HEADER *dos = (IMAGE_DOS_HEADER*)fb;
        if (dos->e_magic == IMAGE_DOS_SIGNATURE) {
            IMAGE_NT_HEADERS64 *nt = (IMAGE_NT_HEADERS64*)(fb + dos->e_lfanew);
            nt->OptionalHeader.Subsystem = IMAGE_SUBSYSTEM_WINDOWS_GUI;
            nt->OptionalHeader.CheckSum = 0;
            WriteFile(hExe, fb, fsz, &wrn, nullptr);
            SetEndOfFile(hExe);
        }
        delete[] fb;
        CloseHandle(hExe);
    }
    printf("embedded icon (%d images) + manifest into %s\n", (int)imgCount, argv[1]);
    return 0;
}
