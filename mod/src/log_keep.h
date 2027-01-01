#pragma once
#include <windows.h>
#include <winioctl.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <wchar.h>

namespace ds2coop {

constexpr LONG64 kLogRoom = 8ll << 20, kLogsRoom = 20ll << 20;
constexpr int kLogsKept = 3, kLogsDays = 14;

inline void PackLog(HANDLE file) {
    USHORT how = COMPRESSION_FORMAT_DEFAULT;
    DWORD got = 0;
    DeviceIoControl(file, FSCTL_SET_COMPRESSION, &how, sizeof(how), nullptr, 0, &got, nullptr);
}
inline bool PrevLog(wchar_t* out, size_t room, const wchar_t* dir, int i) {
    return i > 1 ? _snwprintf_s(out, room, _TRUNCATE, L"%s\\ds2coop.prev%d.log", dir, i) >= 0 : _snwprintf_s(out, room, _TRUNCATE, L"%s\\ds2coop.prev.log", dir) >= 0;
}
inline void KeepLogs(const wchar_t* dir, const wchar_t* log, uint64_t now) {
    wchar_t a[MAX_PATH * 2], b[MAX_PATH * 2];
    for (int i = kLogsKept; i >= 1; --i)
        if (PrevLog(a, ARRAYSIZE(a), dir, i) && (i > 1 ? PrevLog(b, ARRAYSIZE(b), dir, i - 1) : wcscpy_s(b, log) == 0)) MoveFileExW(b, a, MOVEFILE_REPLACE_EXISTING);
    LONG64 sum = 0;
    for (int i = 1; i <= 9; ++i) {
        WIN32_FILE_ATTRIBUTE_DATA d = {};
        if (!PrevLog(a, ARRAYSIZE(a), dir, i) || !GetFileAttributesExW(a, GetFileExInfoStandard, &d)) continue;
        const uint64_t at = static_cast<uint64_t>(d.ftLastWriteTime.dwHighDateTime) << 32 | d.ftLastWriteTime.dwLowDateTime;
        sum += static_cast<LONG64>(static_cast<uint64_t>(d.nFileSizeHigh) << 32 | d.nFileSizeLow);
        const bool old = now > at && now - at > kLogsDays * 86400ull * 10000000ull;
        if (i > kLogsKept || old || (i > 1 && sum > kLogsRoom)) DeleteFileW(a);
    }
}

}
