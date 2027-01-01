#pragma once

namespace ds2coop {

constexpr wchar_t kCopySessions[] = L"sessions";

constexpr wchar_t kCopyGame[] = L"DEATH STRANDING 2 - ON THE BEACH", kCopyHome[] = L"DS2 Co-op - save backups", kCopyNote[] = L"copy complete.txt";
constexpr char kCopySays[] = "A complete copy of the saves: ";
constexpr int kCopyKeep = 10, kCopyPath = 520, kCopyFiles = 512, kCopyRounds = 5, kCopyTries = 3, kCopyAgain = 60;
constexpr int kCopyMenu = 2;
constexpr uint64_t kCopySpare = 64ull << 20, kCopyMost = 256ull << 20, kCopyRoomLeast = 128ull << 10, kCopyPiece = 1ull << 20;

inline bool CopyDocuments(wchar_t* out) {
#ifdef DS2COOP_HIDDEN
    return HiddenDocuments(out);
#else
    const HMODULE lib = LoadLibraryExW(L"shell32.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
    const auto get = lib ? reinterpret_cast<HRESULT(WINAPI*)(HWND, int, HANDLE, DWORD, LPWSTR)>(GetProcAddress(lib, "SHGetFolderPathW")) : nullptr;
    return get && get(nullptr, 5, nullptr, 0, out) == S_OK && out[0];
#endif
}
inline uint64_t CopySpace(const wchar_t* folder) {
    ULARGE_INTEGER room = {};
    return GetDiskFreeSpaceExW(folder, &room, nullptr, nullptr) ? room.QuadPart : ~0ull;
}
struct CopyPc {
    bool (*documents)(wchar_t* out) = &CopyDocuments;
    uint64_t (*space)(const wchar_t* folder) = &CopySpace;
    BOOL(WINAPI* read)(HANDLE, LPVOID, DWORD, LPDWORD, LPOVERLAPPED) = &::ReadFile;
    BOOL(WINAPI* write)(HANDLE, LPCVOID, DWORD, LPDWORD, LPOVERLAPPED) = &::WriteFile;
    void(WINAPI* time)(LPSYSTEMTIME) = &::GetLocalTime;
    int patience = 20;
};
inline CopyPc g_copy_pc;

enum class CopyPhase { Idle, Runs, Done, Failed };
struct CopyFile {
    wchar_t folder[24], name[32];
    uint64_t size, time;
    bool copied;
};
struct SaveCopy {
    CopyPhase phase = CopyPhase::Idle;
    bool stale = false;
    int tries = 0;
    LONG64 since = 0;
    HANDLE thread = nullptr;
    volatile LONG holds = 0, finished = 0;
    volatile LONG menu = 0;
    volatile LONG64 menu_at = 0;
    wchar_t saves[kCopyPath] = {}, sessions[kCopyPath] = {}, to[kCopyPath] = {};
    CopyFile file[kCopyFiles] = {};
    int files = 0;
    BYTE* room = nullptr;
    uint64_t room_size = 0;
    HANDLE open = INVALID_HANDLE_VALUE;
    const char* why = nullptr;
    DWORD error = 0;
    int copied = 0, again = 0;
    uint64_t bytes = 0;
    int kept = 0, deleted = 0, unfinished = 0, not_ours = 0, made = 0, failed = 0;
    double seconds = 0;
    int shared = 0;
    uint64_t saved = 0;
};
inline SaveCopy g_copy;

inline bool CopyDigits(const wchar_t* s, size_t most) {
    size_t n = 0;
    while (s[n] >= L'0' && s[n] <= L'9') ++n;
    return n && n <= most && !s[n];
}
inline bool CopyWants(const wchar_t* name) {
    static const wchar_t* const kinds[] = {L"autosave", L"checkpointsave", L"manualsave", L"quicksave", L"preencountersave"};
    if (!_wcsicmp(name, L"profile.dat")) return true;
    for (const wchar_t* kind : kinds) {
        const size_t n = wcslen(kind);
        if (_wcsnicmp(name, kind, n)) continue;
        const wchar_t* p = name + n;
        while (*p >= L'0' && *p <= L'9') ++p;
        return p != name + n && p - name < 24 && !_wcsicmp(p, L".dat");
    }
    return false;
}
inline bool CopyStamp(const wchar_t* s) {
    static const wchar_t like[] = L"dddd-dd-dd_dddddd";
    for (int i = 0; like[i]; ++i)
        if (like[i] == L'd' ? s[i] < L'0' || s[i] > L'9' : s[i] != like[i]) return false;
    return !s[17] || (s[17] == L'-' && CopyDigits(s + 18, 2));
}
inline bool CopyJoin(wchar_t (&out)[kCopyPath], const wchar_t* a, const wchar_t* b) { return _snwprintf_s(out, _TRUNCATE, L"%s\\%s", a, b) > 0; }
inline bool CopyStat(const wchar_t* path, uint64_t* size, uint64_t* time) {
    WIN32_FILE_ATTRIBUTE_DATA d;
    if (!GetFileAttributesExW(path, GetFileExInfoStandard, &d) || (d.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) return false;
    *size = static_cast<uint64_t>(d.nFileSizeHigh) << 32 | d.nFileSizeLow, *time = static_cast<uint64_t>(d.ftLastWriteTime.dwHighDateTime) << 32 | d.ftLastWriteTime.dwLowDateTime;
    return true;
}
inline bool CopyStat(HANDLE h, uint64_t* size, uint64_t* time) {
    BY_HANDLE_FILE_INFORMATION d;
    if (!GetFileInformationByHandle(h, &d)) return false;
    *size = static_cast<uint64_t>(d.nFileSizeHigh) << 32 | d.nFileSizeLow, *time = static_cast<uint64_t>(d.ftLastWriteTime.dwHighDateTime) << 32 | d.ftLastWriteTime.dwLowDateTime;
    return true;
}
inline bool CopyIsLink(const WIN32_FIND_DATAW& d) { return (d.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) && IsReparseTagNameSurrogate(d.dwReserved0); }
template <class F>
inline bool CopyEach(const wchar_t* folder, F f) {
    wchar_t all[kCopyPath];
    WIN32_FIND_DATAW d;
    if (!CopyJoin(all, folder, L"*")) return SetLastError(ERROR_FILENAME_EXCED_RANGE), false;
    const HANDLE h = FindFirstFileW(all, &d);
    if (h == INVALID_HANDLE_VALUE) return false;
    bool on = true;
    do {
        if (wcscmp(d.cFileName, L".") && wcscmp(d.cFileName, L"..")) on = f(d);
    } while (on && FindNextFileW(h, &d));
    const DWORD error = GetLastError();
    FindClose(h);
    SetLastError(error);
    return on && error == ERROR_NO_MORE_FILES;
}
inline bool CopyRoom(SaveCopy& s, uint64_t size) {
    if (size <= s.room_size) return true;
    if (size > kCopyMost) return SetLastError(ERROR_FILE_TOO_LARGE), false;
    if (s.room) VirtualFree(s.room, 0, MEM_RELEASE);
    s.room = static_cast<BYTE*>(VirtualAlloc(nullptr, static_cast<size_t>(size), MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
    s.room_size = s.room ? size : 0;
    return s.room != nullptr;
}
inline bool CopyRead(HANDLE h, BYTE* at, uint64_t n) {
    for (uint64_t i = 0; i < n;) {
        DWORD got = 0;
        if (!g_copy_pc.read(h, at + i, static_cast<DWORD>(n - i < kCopyPiece ? n - i : kCopyPiece), &got, nullptr) || !got) return false;
        i += got;
    }
    return true;
}
inline BYTE g_copy_piece[1 << 16];
inline bool CopySame(HANDLE h, const BYTE* with, uint64_t n) {
    BYTE(&piece)[1 << 16] = g_copy_piece;
    DWORD got = 0;
    for (uint64_t i = 0; i < n; i += got) {
        if (!ReadFile(h, piece, sizeof(piece), &got, nullptr) || !got || got > n - i || memcmp(piece, with + i, got)) return false;
        if (!((i + got) % kCopyPiece)) Sleep(1);
    }
    return ReadFile(h, piece, sizeof(piece), &got, nullptr) && !got;
}
inline void CopyGently(HANDLE h) {
    FILE_IO_PRIORITY_HINT_INFO low = {IoPriorityHintLow};
    SetFileInformationByHandle(h, FileIoPriorityHintInfo, &low, sizeof(low));
}

inline bool CopyHolds() {
    MemoryBarrier();
    return g_copy.holds != 0;
}
inline bool CopyMay() { return !SaveJobRuns() && !SaveWaits() && g_leave.phase == LeavePhase::Idle; }
inline bool CopyMenuMoves(const SaveCopy& s) { return ((g_echo.s.bits0 & kStandBits) != 0) != (s.menu != 0) || (s.menu_at && Now() - s.menu_at < g_echo.freq * kCopyMenu); }
inline bool CopyTake(SaveCopy& s, bool profile) {
    for (int i = 0; i < 2400; ++i) {
        InterlockedExchange(&s.holds, 1);
        if (CopyMay() && !(profile && CopyMenuMoves(s))) return true;
        InterlockedExchange(&s.holds, 0);
        Sleep(50);
    }
    return false;
}

inline void CopyClose(SaveCopy& s) {
    if (s.open != INVALID_HANDLE_VALUE) CloseHandle(s.open);
    s.open = INVALID_HANDLE_VALUE;
}

inline const char* CopyOne(SaveCopy& s, CopyFile& e, const wchar_t* from) {
    wchar_t folder[kCopyPath], path[kCopyPath];
    e.copied = false;
    if (!CopyJoin(folder, s.to, e.folder) || !CopyJoin(path, folder, e.name)) return "the path is too long";
    uint64_t size = 0, time = 0, size2 = 0, time2 = 0;
    for (int tries = 0;; ++tries) {
        if (!CopyTake(s, !_wcsicmp(e.name, L"profile.dat"))) return "the game went on saving";
        const HANDLE h = s.open = CreateFileW(from, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, FILE_FLAG_SEQUENTIAL_SCAN, nullptr);
        if (h != INVALID_HANDLE_VALUE) {
            const bool read = CopyStat(h, &size, &time) && CopyRoom(s, size) && CopyRead(h, s.room, size) && CopyStat(h, &size2, &time2);
            s.error = read ? 0 : GetLastError();
            CopyClose(s);
            InterlockedExchange(&s.holds, 0);
            if (!read) return "a save could not be read";
            break;
        }
        const DWORD error = GetLastError();
        InterlockedExchange(&s.holds, 0);
        if (error == ERROR_FILE_NOT_FOUND) return nullptr;
        if ((error != ERROR_SHARING_VIOLATION && error != ERROR_LOCK_VIOLATION && error != ERROR_ACCESS_DENIED) || tries >= g_copy_pc.patience) return s.error = error, "a save could not be opened";
        Sleep(250);
    }
    if (size != size2 || time != time2) return nullptr;
    if (!CreateDirectoryW(folder, nullptr) && GetLastError() != ERROR_ALREADY_EXISTS) return s.error = GetLastError(), "a folder could not be made";
    const HANDLE out = s.open = CreateFileW(path, GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (out == INVALID_HANDLE_VALUE) return s.error = GetLastError(), "a copy could not be made";
    CopyGently(out);
    bool ok = true;
    for (uint64_t i = 0; ok && i < size;) {
        DWORD put = 0;
        ok = g_copy_pc.write(out, s.room + i, static_cast<DWORD>(size - i < kCopyPiece ? size - i : kCopyPiece), &put, nullptr) && put;
        i += put;
        Sleep(1);
    }
    const FILETIME when = {static_cast<DWORD>(time), static_cast<DWORD>(time >> 32)};
    ok = ok && FlushFileBuffers(out) && SetFileTime(out, nullptr, nullptr, &when);
    s.error = ok ? 0 : GetLastError();
    CopyClose(s);
    if (!ok) return "a copy could not be written";
    const HANDLE back = s.open = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_FLAG_SEQUENTIAL_SCAN, nullptr);
    if (back == INVALID_HANDLE_VALUE) return s.error = GetLastError(), "a copy could not be read back";
    CopyGently(back);
    ok = CopySame(back, s.room, size);
    CopyClose(s);
    if (!ok) return "a copy is not the same as the original";
    e.size = size, e.time = time, e.copied = true;
    return nullptr;
}
template <class F>
inline const char* CopyEachSave(SaveCopy& s, F f) {
    const char* why = nullptr;
    const bool all = CopyEach(s.saves, [&](const WIN32_FIND_DATAW& p) {
        wchar_t folder[kCopyPath];
        if (!(p.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) || !CopyDigits(p.cFileName, 20)) return true;
        if (!CopyJoin(folder, s.saves, p.cFileName)) return why = "the path is too long", false;
        const bool read = CopyEach(folder, [&](const WIN32_FIND_DATAW& d) {
            wchar_t path[kCopyPath];
            if ((d.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) || !CopyWants(d.cFileName)) return true;
            why = CopyJoin(path, folder, d.cFileName) ? f(p.cFileName, d.cFileName, path) : "the path is too long";
            return !why;
        });
        if (!read && !why) s.error = GetLastError(), why = "the save folder could not be read";
        return !why;
    });
    if (!all && !why) s.error = GetLastError(), why = "the save folder could not be read";
    return why;
}
inline CopyFile* CopyEntry(SaveCopy& s, const wchar_t* folder, const wchar_t* name) {
    for (int i = 0; i < s.files; ++i)
        if (!_wcsicmp(s.file[i].folder, folder) && !_wcsicmp(s.file[i].name, name)) return &s.file[i];
    if (s.files >= kCopyFiles) return nullptr;
    CopyFile& e = s.file[s.files++];
    e = {};
    wcscpy_s(e.folder, folder), wcscpy_s(e.name, name);
    return &e;
}

inline int CopyLine(char (&out)[96], const wchar_t* name, uint64_t size, uint64_t time) { return _snprintf_s(out, _TRUNCATE, "\n%ls %llu %llu\r", name, size, time); }
inline const char* CopyWriteNote(SaveCopy& s) {
    wchar_t path[kCopyPath], fresh[kCopyPath];
    if (!CopyRoom(s, kCopyRoomLeast) || !CopyJoin(path, s.to, kCopyNote) || _snwprintf_s(fresh, _TRUNCATE, L"%s.new", path) < 0) return "the list could not be written";
    char* const text = reinterpret_cast<char*>(s.room);
    int n = sprintf_s(text, kCopyRoomLeast, "%s%d files, each compared with its original byte for byte.\r", kCopySays, s.copied);
    for (int i = 0; i < s.files; ++i) {
        const CopyFile& e = s.file[i];
        wchar_t folder[kCopyPath], copy[kCopyPath];
        uint64_t size = 0, time = 0;
        char line[96];
        if (!e.copied) continue;
        if (!CopyJoin(folder, s.to, e.folder) || !CopyJoin(copy, folder, e.name) || !CopyStat(copy, &size, &time) || size != e.size || CopyLine(line, e.name, size, time) < 0) return "a copy is not there any more";
        n += sprintf_s(text + n, kCopyRoomLeast - static_cast<size_t>(n), "%s", line);
    }
    text[n++] = '\n';
    const HANDLE h = CreateFileW(fresh, GENERIC_WRITE, 0, nullptr, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) return s.error = GetLastError(), "the list could not be written";
    DWORD put = 0;
    bool ok = g_copy_pc.write(h, text, static_cast<DWORD>(n), &put, nullptr) && put == static_cast<DWORD>(n) && FlushFileBuffers(h);
    s.error = ok ? 0 : GetLastError();
    CloseHandle(h);
    ok = ok && MoveFileExW(fresh, path, MOVEFILE_WRITE_THROUGH);
    if (!ok) DeleteFileW(fresh);
    return ok ? nullptr : "the list could not be written";
}
enum class CopyKind { Ours, Unfinished, NotOurs };
inline CopyKind CopyJudge(SaveCopy& s, const wchar_t* folder) {
    wchar_t note[kCopyPath];
    if (!CopyRoom(s, kCopyRoomLeast) || !CopyJoin(note, folder, kCopyNote)) return CopyKind::NotOurs;
    const HANDLE h = CreateFileW(note, GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
    if (h == INVALID_HANDLE_VALUE) return GetLastError() == ERROR_FILE_NOT_FOUND ? CopyKind::Unfinished : CopyKind::NotOurs;
    char* const text = reinterpret_cast<char*>(s.room);
    DWORD n = 0;
    const bool read = ReadFile(h, text, static_cast<DWORD>(kCopyRoomLeast) - 1, &n, nullptr) != 0;
    CloseHandle(h);
    text[read ? n : 0] = 0;
    constexpr size_t says = sizeof(kCopySays) - 1;
    if (strncmp(text, kCopySays, says)) return CopyKind::NotOurs;
    int there = 0;
    const bool pure = CopyEach(folder, [&](const WIN32_FIND_DATAW& p) {
        wchar_t inside[kCopyPath];
        if (!(p.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) return !_wcsicmp(p.cFileName, kCopyNote);
        if (CopyIsLink(p) || !CopyDigits(p.cFileName, 20) || !CopyJoin(inside, folder, p.cFileName)) return false;
        return CopyEach(inside, [&](const WIN32_FIND_DATAW& d) {
            wchar_t path[kCopyPath];
            uint64_t size = 0, time = 0;
            char line[96];
            if ((d.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) || CopyIsLink(d) || !CopyWants(d.cFileName) || !CopyJoin(path, inside, d.cFileName) || !CopyStat(path, &size, &time)) return false;
            return CopyLine(line, d.cFileName, size, time) > 0 && strstr(text, line) && ++there;
        });
    });
    return pure && there && there == atoi(text + says) ? CopyKind::Ours : CopyKind::NotOurs;
}
inline bool CopyDelete(const wchar_t* folder) {
    wchar_t path[kCopyPath];
    if (!CopyJoin(path, folder, kCopyNote) || !DeleteFileW(path)) return false;
    CopyEach(folder, [&](const WIN32_FIND_DATAW& p) {
        wchar_t inside[kCopyPath];
        if (!(p.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) || CopyIsLink(p) || !CopyDigits(p.cFileName, 20) || !CopyJoin(inside, folder, p.cFileName)) return true;
        CopyEach(inside, [&](const WIN32_FIND_DATAW& d) {
            wchar_t file[kCopyPath];
            if (!(d.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) && CopyWants(d.cFileName) && CopyJoin(file, inside, d.cFileName)) DeleteFileW(file);
            return true;
        });
        RemoveDirectoryW(inside);
        return true;
    });
    return RemoveDirectoryW(folder) != 0;
}
inline void CopyTidy(SaveCopy& s) {
    for (int round = 0; round < 100; ++round) {
        wchar_t oldest[kCopyPath] = {}, name[32] = {};
        s.kept = s.unfinished = s.not_ours = 0;
        CopyEach(s.sessions, [&](const WIN32_FIND_DATAW& d) {
            wchar_t folder[kCopyPath];
            if (!(d.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) || CopyIsLink(d) || !CopyStamp(d.cFileName) || !CopyJoin(folder, s.sessions, d.cFileName)) return true;
            const CopyKind kind = CopyJudge(s, folder);
            ++(kind == CopyKind::Ours ? s.kept : kind == CopyKind::Unfinished ? s.unfinished : s.not_ours);
            if (kind == CopyKind::Ours && _wcsicmp(folder, s.to) && (!name[0] || wcscmp(d.cFileName, name) < 0)) wcscpy_s(name, d.cFileName), wcscpy_s(oldest, folder);
            return true;
        });
        if (s.kept <= kCopyKeep || !name[0] || !CopyDelete(oldest)) return;
        ++s.deleted;
    }
}
inline void CopyUnmake(SaveCopy& s) {
    for (int i = 0; i < s.files; ++i) {
        wchar_t folder[kCopyPath], path[kCopyPath];
        if (CopyJoin(folder, s.to, s.file[i].folder) && CopyJoin(path, folder, s.file[i].name)) DeleteFileW(path);
    }
    for (int i = 0; i < s.files; ++i) {
        wchar_t folder[kCopyPath];
        if (CopyJoin(folder, s.to, s.file[i].folder)) RemoveDirectoryW(folder);
    }
    RemoveDirectoryW(s.to);
}

inline const char* CopyRun(SaveCopy& s) {
    wchar_t documents[kCopyPath] = {}, home[kCopyPath];
    s.files = s.copied = s.again = 0, s.bytes = 0, s.error = 0;
    if (!g_copy_pc.documents(documents)) return "the Documents folder was not found";
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL);
    if (!CopyJoin(s.saves, documents, kCopyGame) || !CopyJoin(home, documents, kCopyHome) || !CopyJoin(s.sessions, home, kCopySessions)) return "the path is too long";
    uint64_t all = 0;
    int count = 0;
    if (const char* why = CopyEachSave(s, [&](const wchar_t*, const wchar_t*, const wchar_t* path) -> const char* {
            uint64_t size = 0, time = 0;
            return CopyStat(path, &size, &time) ? all += size, ++count, nullptr : nullptr;
        }))
        return why;
    if (!count) return "no saves were found";
    if (count > kCopyFiles) return "there are too many saves";
    if (g_copy_pc.space(documents) < all + kCopySpare) return "there is not enough room on the disk";
    for (const wchar_t* folder : {home, s.sessions})
        if (!CreateDirectoryW(folder, nullptr) && GetLastError() != ERROR_ALREADY_EXISTS) return s.error = GetLastError(), "the folder for the copies could not be made";
    SYSTEMTIME t = {};
    g_copy_pc.time(&t);
    for (int n = 1;; ++n) {
        wchar_t stamp[40], more[8] = {};
        if (n > 1) swprintf_s(more, L"-%d", n);
        swprintf_s(stamp, L"%04u-%02u-%02u_%02u%02u%02u%s", t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond, more);
        if (!CopyJoin(s.to, s.sessions, stamp)) return "the path is too long";
        if (CreateDirectoryW(s.to, nullptr)) break;
        if (GetLastError() != ERROR_ALREADY_EXISTS || n >= 99) return s.error = GetLastError(), "the folder for the copies could not be made";
    }
    const char* why = nullptr;
    for (int round = 0;; ++round) {
        int changed = 0;
        why = CopyEachSave(s, [&](const wchar_t* folder, const wchar_t* name, const wchar_t* path) -> const char* {
            CopyFile* const e = CopyEntry(s, folder, name);
            uint64_t size = 0, time = 0;
            if (!e) return "there are too many saves";
            if (e->copied && CopyStat(path, &size, &time) && size == e->size && time == e->time) return nullptr;
            ++changed, s.again += round > 0;
            return CopyOne(s, *e, path);
        });
        if (why || !changed) break;
        if (round >= kCopyRounds) why = "the saves went on changing";
        else if (round) Sleep(200);
        if (why) break;
    }
    for (int i = 0; i < s.files; ++i)
        if (s.file[i].copied) ++s.copied, s.bytes += s.file[i].size;
    if (!why && !s.copied) why = "no saves were found";
    if (!why) why = CopyWriteNote(s);
    if (why) return CopyUnmake(s), why;
    const SameSum same = ShareWithBefore(s.sessions, s.to);
    s.shared = same.files, s.saved = same.bytes;
    CopyTidy(s);
    return nullptr;
}
inline DWORD WINAPI CopyThread(void* with) {
    SaveCopy& s = *static_cast<SaveCopy*>(with);
    __try {
        s.why = CopyRun(s);
    } __except (NoteFault(GetExceptionInformation())) {
        s.why = "a fault of its own";
    }
    CopyClose(s), InterlockedExchange(&s.holds, 0);
    if (s.room) VirtualFree(s.room, 0, MEM_RELEASE);
    s.room = nullptr, s.room_size = 0;
    InterlockedExchange(&s.finished, 1);
    return 0;
}

inline void CopyStep(SaveCopy& s) {
    if (const LONG menu = (g_echo.s.bits0 & kStandBits) != 0; menu != s.menu) s.menu_at = Now(), s.menu = menu;
    if (s.phase == CopyPhase::Runs) {
        s.stale = s.stale || !g_gate.met;
        if (!s.finished) return;
        if (s.thread) WaitForSingleObject(s.thread, 1000), CloseHandle(s.thread), s.thread = nullptr;
        s.seconds = static_cast<double>(Now() - s.since) / static_cast<double>(g_echo.freq), s.since = Now();
        ++(s.why ? s.failed : s.made);
        if (s.why) Event("saves: NOT COPIED: %s (Windows said %lu). Until they are, no save passes together", s.why, s.error);
        else Event("saves: copied, %d files, %.1f MB, in %.1f s, each compared with its original (%d taken again); %d copies kept, %d old ones deleted", s.copied, static_cast<double>(s.bytes) / 1048576, s.seconds, s.again, s.kept, s.deleted);
        s.phase = s.stale ? CopyPhase::Idle : s.why ? CopyPhase::Failed : CopyPhase::Done, s.stale = false;
    }
    if (!g_gate.met) return void((s.phase = CopyPhase::Idle, s.tries = 0));
    if (s.phase == CopyPhase::Done) g_gate.copied = true;
    if (s.phase == CopyPhase::Done || !g_saves_together) return;
    if (s.phase == CopyPhase::Failed && (s.tries >= kCopyTries || Now() - s.since < g_echo.freq * kCopyAgain)) return;
    if (!CopyMay()) return;
    ++s.tries, s.since = Now(), s.finished = 0, s.why = nullptr, s.phase = CopyPhase::Runs;
    s.thread = CreateThread(nullptr, 0, &CopyThread, &s, 0, nullptr);
    if (!s.thread) s.why = "its thread could not be started", s.error = GetLastError(), s.finished = 1;
}
inline void LogCopy() {
    const SaveCopy& s = g_copy;
    if (!g_log_now || (!g_saves_together && s.phase == CopyPhase::Idle)) return;
    const bool runs = s.phase == CopyPhase::Runs;
    g_log_now("saves, the copy before a session: %s%s%s | made %d, not made %d | the last one: %d files, %.1f MB, %.1f s | complete copies kept %d, old ones deleted %d, cut-off ones left alone %d, changed by somebody and left alone %d",
              s.phase == CopyPhase::Idle ? "not needed yet" : runs ? "RUNS" : s.phase == CopyPhase::Done ? "done" : "FAILED: ", s.phase == CopyPhase::Failed && s.why ? s.why : "", s.phase == CopyPhase::Failed && s.tries >= kCopyTries ? " (given up)" : "",
              s.made, s.failed, runs ? 0 : s.copied, runs ? 0.0 : static_cast<double>(s.bytes) / 1048576, s.seconds, s.kept, s.deleted, s.unfinished, s.not_ours);
}

}
