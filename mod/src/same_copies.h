#pragma once
#include <windows.h>
#include <stdint.h>
#include <string>
#include <vector>

namespace ds2coop {

struct SameSum { int files = 0; uint64_t bytes = 0; };

inline bool SameBytes(const std::wstring& a, const std::wstring& b) {
    HANDLE f[2] = {};
    f[0] = CreateFileW(a.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_FLAG_SEQUENTIAL_SCAN, nullptr);
    f[1] = CreateFileW(b.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_FLAG_SEQUENTIAL_SCAN, nullptr);
    bool same = f[0] != INVALID_HANDLE_VALUE && f[1] != INVALID_HANDLE_VALUE;
    BY_HANDLE_FILE_INFORMATION i[2] = {};
    same = same && GetFileInformationByHandle(f[0], &i[0]) && GetFileInformationByHandle(f[1], &i[1]);
    if (same && i[0].nFileIndexLow == i[1].nFileIndexLow && i[0].nFileIndexHigh == i[1].nFileIndexHigh) same = false;
    same = same && i[0].dwVolumeSerialNumber == i[1].dwVolumeSerialNumber && i[1].nNumberOfLinks < 1000;
    std::vector<BYTE> x(same ? 1 << 20 : 0), y(x.size());
    while (same) {
        DWORD n = 0, m = 0;
        same = ReadFile(f[0], x.data(), static_cast<DWORD>(x.size()), &n, nullptr) && ReadFile(f[1], y.data(), static_cast<DWORD>(y.size()), &m, nullptr) && n == m && !memcmp(x.data(), y.data(), n);
        if (!n) break;
    }
    for (HANDLE h : f)
        if (h != INVALID_HANDLE_VALUE) CloseHandle(h);
    return same;
}
inline void ShareSame(const std::wstring& now, const std::wstring& before, SameSum* sum, int deep = 0) {
    WIN32_FIND_DATAW d;
    const HANDLE h = FindFirstFileW((now + L"\\*").c_str(), &d);
    if (h == INVALID_HANDLE_VALUE) return;
    std::vector<WIN32_FIND_DATAW> all;
    do all.push_back(d);
    while (FindNextFileW(h, &d));
    FindClose(h);
    for (const WIN32_FIND_DATAW& e : all) {
        const std::wstring name = e.cFileName, a = now + L"\\" + name, b = before + L"\\" + name;
        if (name == L"." || name == L".." || (e.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT)) continue;
        if (e.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
            if (deep < 4) ShareSame(a, b, sum, deep + 1);
            continue;
        }
        WIN32_FILE_ATTRIBUTE_DATA w = {};
        if (!GetFileAttributesExW(b.c_str(), GetFileExInfoStandard, &w) || (w.dwFileAttributes & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT))) continue;
        if (w.nFileSizeLow != e.nFileSizeLow || w.nFileSizeHigh != e.nFileSizeHigh || CompareFileTime(&w.ftLastWriteTime, &e.ftLastWriteTime) || !SameBytes(a, b)) continue;
        const std::wstring link = a + L".same";
        if (!CreateHardLinkW(link.c_str(), b.c_str(), nullptr)) continue;
        if (!MoveFileExW(link.c_str(), a.c_str(), MOVEFILE_REPLACE_EXISTING)) { DeleteFileW(link.c_str()); continue; }
        ++sum->files, sum->bytes += static_cast<uint64_t>(e.nFileSizeHigh) << 32 | e.nFileSizeLow;
    }
}
inline std::wstring CopyBefore(const std::wstring& home, const std::wstring& now) {
    const std::wstring mine = now.substr(now.find_last_of(L'\\') + 1);
    std::wstring best;
    WIN32_FIND_DATAW d;
    const HANDLE h = FindFirstFileW((home + L"\\2*").c_str(), &d);
    if (h == INVALID_HANDLE_VALUE) return best;
    do {
        const std::wstring name = d.cFileName;
        if ((d.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) && !(d.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) && name < mine && name > best &&
            GetFileAttributesW((home + L"\\" + name + L"\\copy complete.txt").c_str()) != INVALID_FILE_ATTRIBUTES) best = name;
    } while (FindNextFileW(h, &d));
    FindClose(h);
    return best.empty() ? best : home + L"\\" + best;
}
inline SameSum ShareWithBefore(const std::wstring& home, const std::wstring& now) {
    SameSum sum;
    const std::wstring before = CopyBefore(home, now);
    if (!before.empty()) ShareSame(now, before, &sum);
    return sum;
}

}
