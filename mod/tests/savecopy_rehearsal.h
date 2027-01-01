#pragma once

static wchar_t g_sc_root[kCopyPath], g_sc_docs[kCopyPath], g_sc_saves[kCopyPath], g_sc_home[kCopyPath], g_sc_sessions[kCopyPath];
static int g_sc_asked_for = 0;
static bool ScNoFolder(wchar_t*) { return ++g_sc_asked_for, false; }
static const bool g_sc_never_the_real_one = (g_copy_pc.documents = &ScNoFolder, true);
static bool ScFolder(wchar_t* out) { return ++g_sc_asked_for, wcscpy_s(out, kCopyPath, g_sc_docs), true; }
static constexpr wchar_t kScWho[] = L"76500000000000001";

struct ScPath {
    wchar_t at[kCopyPath];
    ScPath(const wchar_t* a, const wchar_t* b, const wchar_t* c = nullptr) { c ? swprintf_s(at, L"%s\\%s\\%s", a, b, c) : swprintf_s(at, L"%s\\%s", a, b); }
    operator const wchar_t*() const { return at; }
};
static void ScPut(const wchar_t* path, int seed, size_t size) {
    static BYTE some[1 << 21];
    for (size_t i = 0; i < size; ++i) some[i] = static_cast<BYTE>((i * 131 + i / 977) * 7 + static_cast<size_t>(seed) * 37);
    const HANDLE h = CreateFileW(path, GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    DWORD n = 0;
    if (h != INVALID_HANDLE_VALUE) WriteFile(h, some, static_cast<DWORD>(size), &n, nullptr), CloseHandle(h);
}
static bool ScEqual(const wchar_t* a, const wchar_t* b) {
    static BYTE one[1 << 21], two[1 << 21];
    DWORD n = 0, m = 1;
    uint64_t s1 = 0, t1 = 0, s2 = 1, t2 = 1;
    const HANDLE f = CreateFileW(a, GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr), g = CreateFileW(b, GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
    if (f != INVALID_HANDLE_VALUE) CopyStat(f, &s1, &t1), ReadFile(f, one, sizeof(one), &n, nullptr), CloseHandle(f);
    if (g != INVALID_HANDLE_VALUE) CopyStat(g, &s2, &t2), ReadFile(g, two, sizeof(two), &m, nullptr), CloseHandle(g);
    return n == m && s1 == s2 && t1 == t2 && !memcmp(one, two, n);
}
static bool ScThere(const wchar_t* path) { return GetFileAttributesW(path) != INVALID_FILE_ATTRIBUTES; }
static int ScCount(const wchar_t* folder) {
    int n = 0;
    CopyEach(folder, [&](const WIN32_FIND_DATAW&) { return ++n, true; });
    return n;
}
static void ScWipe(const wchar_t* folder) {
    if (!g_sc_root[0] || wcsncmp(folder, g_sc_root, wcslen(g_sc_root))) return;
    CopyEach(folder, [&](const WIN32_FIND_DATAW& d) {
        const ScPath path(folder, d.cFileName);
        if (d.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) ScWipe(path);
        else DeleteFileW(path);
        return true;
    });
    RemoveDirectoryW(folder);
}
static const wchar_t* const g_sc_wanted[] = {L"autosave0.dat", L"autosave1.dat", L"autosave9.dat", L"checkpointsave0.dat", L"manualsave0.dat", L"manualsave12.dat", L"quicksave0.dat", L"preencountersave0.dat", L"profile.dat"};
static const wchar_t* const g_sc_other[] = {L"game_settings.cfg", L"photo0.dat", L"autosave.dat", L"autosave1.dat.tmp", L"autosave1x.dat", L"autosave1234567890123456.dat"};
constexpr int kScWanted = 9;
static void ScWorld() {
    ScWipe(g_sc_root);
    for (const wchar_t* f : {g_sc_root, g_sc_docs, g_sc_saves}) CreateDirectoryW(f, nullptr);
    CreateDirectoryW(ScPath(g_sc_saves, kScWho), nullptr), CreateDirectoryW(ScPath(g_sc_saves, L"crashes"), nullptr), CreateDirectoryW(ScPath(g_sc_saves, kScWho, L"scdat"), nullptr);
    int seed = 1;
    for (const wchar_t* f : g_sc_wanted) ScPut(ScPath(g_sc_saves, kScWho, f), seed, seed == 3 ? 1500000 : 20000u + static_cast<size_t>(seed) * 333), ++seed;
    for (const wchar_t* f : g_sc_other) ScPut(ScPath(g_sc_saves, kScWho, f), ++seed, 100);
    ScPut(ScPath(g_sc_saves, L"crashes", L"autosave0.dat"), 50, 100);
}
static SYSTEMTIME g_sc_time;
static void WINAPI ScTime(LPSYSTEMTIME t) { *t = g_sc_time; }
static uint64_t g_sc_space;
static uint64_t ScSpace(const wchar_t*) { return g_sc_space; }
static int g_sc_writes, g_sc_priority, g_sc_open;
static DWORD g_sc_thread;
static void (*g_sc_at)(int write);
static int g_sc_fails, g_sc_bends;
static BOOL WINAPI ScWrite(HANDLE h, LPCVOID from, DWORD n, LPDWORD put, LPOVERLAPPED o) {
    ++g_sc_writes, g_sc_priority = GetThreadPriority(GetCurrentThread()), g_sc_thread = GetCurrentThreadId();
    if (g_copy.holds) ++g_sc_open;
    for (const wchar_t* f : g_sc_wanted) {
        const HANDLE own = CreateFileW(ScPath(g_sc_saves, kScWho, f), GENERIC_READ, 0, nullptr, OPEN_EXISTING, 0, nullptr);
        if (own != INVALID_HANDLE_VALUE) CloseHandle(own);
        else g_sc_open += GetLastError() == ERROR_SHARING_VIOLATION;
    }
    if (g_sc_at) g_sc_at(g_sc_writes);
    if (g_sc_fails && g_sc_writes >= g_sc_fails) return SetLastError(ERROR_DISK_FULL), FALSE;
    if (g_sc_bends == g_sc_writes && n) {
        BYTE first = static_cast<const BYTE*>(from)[0] ^ 1;
        DWORD one = 0;
        const BOOL ok = WriteFile(h, &first, 1, &one, nullptr) && (n == 1 || WriteFile(h, static_cast<const BYTE*>(from) + 1, n - 1, put, nullptr));
        return *put = n, ok;
    }
    return WriteFile(h, from, n, put, o);
}
static void ScEmpty() {
    memset(static_cast<void*>(&g_copy), 0, sizeof(g_copy)), g_copy.open = INVALID_HANDLE_VALUE;
}
static void ScFresh() {
    if (g_copy.thread) WaitForSingleObject(g_copy.thread, 20000), CloseHandle(g_copy.thread);
    ScEmpty();
    GtTogether(), g_gate.copied = false;
    g_sc_at = nullptr, g_sc_fails = g_sc_bends = g_sc_writes = g_sc_open = g_sc_asked_for = 0, g_sc_space = 1ull << 40, g_copy_pc.patience = 20;
}
static bool ScRuns() {
    for (int i = 0; i < 4000; ++i) {
        CopyStep(g_copy);
        if (g_copy.phase != CopyPhase::Runs) break;
        Sleep(5);
    }
    return g_gate.copied && g_copy.phase == CopyPhase::Done;
}
static void ScDay(int day) { g_sc_time = {}, g_sc_time.wYear = 2026, g_sc_time.wMonth = 12, g_sc_time.wDay = static_cast<WORD>(day), g_sc_time.wHour = 20, g_sc_time.wMinute = 15, g_sc_time.wSecond = 30; }
static bool ScWhole(const wchar_t* stamp, int but = -1) {
    const ScPath folder(g_sc_sessions, stamp), inside(folder, kScWho);
    bool ok = ScThere(ScPath(folder, L"copy complete.txt")) && ScCount(folder) == 2 && ScCount(inside) == kScWanted;
    for (int i = 0; i < kScWanted; ++i) ok = ok && (i == but || ScEqual(ScPath(inside, g_sc_wanted[i]), ScPath(g_sc_saves, kScWho, g_sc_wanted[i])));
    return ok;
}

static void CopyRehearsal() {
    const CopyPc pc_was = g_copy_pc;
    wchar_t temp[MAX_PATH] = {};
    GetTempPathW(MAX_PATH, temp);
    swprintf_s(g_sc_root, L"%sds2coop_test_%lu_saves", temp, GetCurrentProcessId());
    swprintf_s(g_sc_docs, L"%s\\Documents", g_sc_root), swprintf_s(g_sc_saves, L"%s\\DEATH STRANDING 2 - ON THE BEACH", g_sc_docs);
    swprintf_s(g_sc_home, L"%s\\DS2 Co-op - save backups", g_sc_docs), swprintf_s(g_sc_sessions, L"%s\\sessions", g_sc_home);
    g_copy_pc.documents = &ScFolder, g_copy_pc.space = &ScSpace, g_copy_pc.write = &ScWrite, g_copy_pc.time = &ScTime;
    static char said[16][400];
    static int lines;
    lines = 0;
    void (*const log_was)(const char*, ...) = g_log_now;
    const auto hear = +[](const char* fmt, ...) { va_list a; va_start(a, fmt), _vsnprintf_s(said[lines++ % 16], _TRUNCATE, fmt, a), va_end(a); };
    const auto heard = [](const char* what) { for (const auto& s : said) if (strstr(s, what)) return true; return false; };

    ScDay(1), ScWorld(), ScFresh(), g_saves_together = false;
    const bool off = !ScRuns() && !g_sc_asked_for && !ScThere(g_sc_home);
    g_saves_together = true, ScFresh(), g_gate.met = false;
    Check(off && !ScRuns() && !g_sc_asked_for && !ScThere(g_sc_home), "copies: with the constant off, and before the other PC has been there, nothing is copied");

    ScFresh(), g_log_now = hear;
    const bool shut = !GtPasses(4);
    CopyStep(g_copy);
    const bool runs = g_copy.phase == CopyPhase::Runs && !g_gate.copied && !GtPasses(4);
    const bool done = ScRuns();
    LogCopy(), g_log_now = log_was;
    Check(shut && runs && done && GtPasses(4), "copies: no save passes together before the copy is complete, and then it does");
    Check(done && ScWhole(L"2026-12-01_201530"), "copies: every save and the profile are there, byte for byte and with their time; settings, photos and unfinished files are not");
    Check(g_sc_thread && g_sc_thread != GetCurrentThreadId() && g_sc_priority < THREAD_PRIORITY_NORMAL && !g_sc_open && !g_copy.holds, "copies: made on a thread of its own, below normal, and no save of the game is open while a copy is written");
    static char list[4096];
    DWORD n = 0;
    const HANDLE note = CreateFileW(ScPath(g_sc_sessions, L"2026-12-01_201530", L"copy complete.txt"), GENERIC_READ, 0, nullptr, OPEN_EXISTING, 0, nullptr);
    if (note != INVALID_HANDLE_VALUE) ReadFile(note, list, sizeof(list) - 1, &n, nullptr), CloseHandle(note);
    Check(heard("copied, 9 files") && !heard("765000") && !heard("Documents") && !strstr(list, "765000") && strstr(list, "A complete copy of the saves: 9 files, each compared with its original byte for byte.\r\n") == list && strstr(list, "\nprofile.dat "),
          "copies: the log and the list say what was copied, and neither names the profile's folder");

    ScDay(2), ScFresh(), g_sc_at = [](int w) { if (w == 2) ScPut(ScPath(g_sc_saves, kScWho, L"autosave0.dat"), 90, 30000), ScPut(ScPath(g_sc_saves, kScWho, L"autosave9.dat"), 91, 40000); };
    Check(ScRuns() && ScWhole(L"2026-12-02_201530") && g_copy.again >= 1, "copies: a save that changes while they are made is copied again");
    ScDay(3), ScFresh(), g_sc_at = [](int w) { ScPut(ScPath(g_sc_saves, kScWho, L"autosave0.dat"), w, 3000u + static_cast<size_t>(w)); };
    const bool restless = !ScRuns() && g_copy.phase == CopyPhase::Failed && !GtPasses(4) && !ScThere(ScPath(g_sc_sessions, L"2026-12-03_201530"));
    Check(restless, "copies: saves that go on changing are never called copied, and nothing half-done stays");
    ScFresh(), g_sc_fails = 4;
    const bool full = !ScRuns() && g_copy.error == ERROR_DISK_FULL && !ScThere(ScPath(g_sc_sessions, L"2026-12-03_201530"));
    ScFresh(), g_sc_fails = kScWanted + 1;
    const bool full_list = !ScRuns() && g_copy.error == ERROR_DISK_FULL && !ScThere(ScPath(g_sc_sessions, L"2026-12-03_201530"));
    ScFresh(), g_sc_space = 60ull << 20;
    const bool little = !ScRuns() && !g_sc_writes && !ScThere(ScPath(g_sc_sessions, L"2026-12-03_201530"));
    if (!full || !full_list || !little) printf("  copies: full %d, the list %d, little room %d\n", full, full_list, little);
    Check(full && full_list && little && !GtPasses(4) && ScWhole(L"2026-12-02_201530", 0), "copies: a full disk: nothing half-done stays, the older copies stay as they are, and no save passes; with little room it does not begin");
    ScFresh(), g_sc_bends = 5;
    const bool bent = ScRuns();
    if (bent || !g_copy.why || !strstr(g_copy.why, "not the same")) printf("  copies: bent %d, %s, Windows %lu, writes %d\n", bent, g_copy.why ? g_copy.why : "", g_copy.error, g_sc_writes);
    Check(!bent && g_copy.why && strstr(g_copy.why, "not the same") && !ScThere(ScPath(g_sc_sessions, L"2026-12-03_201530")), "copies: one that does not arrive as it was read is noticed");
    const auto lock = [] { return CreateFileW(ScPath(g_sc_saves, kScWho, L"quicksave0.dat"), GENERIC_READ, 0, nullptr, OPEN_EXISTING, 0, nullptr); };
    static HANDLE locked;
    ScFresh(), locked = lock(), CopyStep(g_copy), Sleep(600), CloseHandle(locked);
    const bool waited = ScRuns() && ScWhole(L"2026-12-03_201530");
    ScDay(4), ScFresh(), g_copy_pc.patience = 2, locked = lock();
    const bool forever = !ScRuns() && g_copy.error == ERROR_SHARING_VIOLATION && !ScThere(ScPath(g_sc_sessions, L"2026-12-04_201530"));
    CloseHandle(locked);
    Check(waited && forever, "copies: a save another program holds is waited for; held for good, there is no copy");

    ScWorld(), ScFresh();
    for (const wchar_t* f : g_sc_wanted) DeleteFileW(ScPath(g_sc_saves, kScWho, f));
    const bool none = !ScRuns() && !GtPasses(4) && !ScThere(g_sc_home);
    ScFresh(), ScWipe(g_sc_saves);
    const bool no_folder = !ScRuns() && !GtPasses(4) && !ScThere(g_sc_home);
    ScFresh(), g_copy_pc.documents = &ScNoFolder;
    const bool no_documents = !ScRuns() && g_sc_asked_for == 1 && !GtPasses(4);
    g_copy_pc.documents = &ScFolder;
    Check(none && no_folder && no_documents, "copies: no saves, no save folder or no Documents folder counts as not copied");

    ScWorld(), ScFresh(), g_sc_fails = 1;
    const bool first = !ScRuns() && g_copy.tries == 1;
    CopyStep(g_copy), LsSeconds(59), CopyStep(g_copy);
    const bool not_yet = g_copy.tries == 1;
    LsSeconds(2);
    const bool second = !ScRuns() && g_copy.tries == 2;
    LsSeconds(61);
    const bool third = !ScRuns() && g_copy.tries == 3;
    LsSeconds(1000), g_sc_fails = 0;
    const bool given_up = !ScRuns() && g_copy.tries == 3;
    ScFresh(), g_sc_fails = 1;
    const bool fails = !ScRuns();
    LsSeconds(61), g_sc_fails = 0;
    Check(first && not_yet && second && third && given_up && fails && ScRuns(), "copies: what failed is tried again after a minute, three times in all; one that goes well then counts");

    ScWorld(), ScFresh();
    CopyStep(g_copy);
    GtAsks(4), g_leave.phase = LeavePhase::Clear;
    Sleep(300);
    const int written = g_sc_writes;
    Sleep(300);
    const bool still = g_sc_writes == written && !g_copy.finished;
    int open = 0;
    for (int i = 0; i < 200; ++i) open += g_copy.holds && !CopyMay() ? 1 : 0, Sleep(1);
    g_leave.phase = LeavePhase::Idle, reinterpret_cast<void (*)(BYTE*)>(g_img + kSaveForget)(g_ls_m + 0x100);
    const bool on = ScRuns();
    ScFresh(), g_leave.phase = LeavePhase::Clear, CopyStep(g_copy);
    const bool not_begun = g_copy.phase == CopyPhase::Idle;
    g_leave.phase = LeavePhase::Idle;
    Check(still && open < 20 && on && not_begun, "copies: while the game or Disconnect saves, no save is opened; then it goes on");
    static int kept_old, gone_old;
    static wchar_t old[kCopyPath];
    kept_old = gone_old = 0, wcscpy_s(old, ScPath(g_sc_saves, kScWho, L"autosave0.dat"));
    ScDay(4), ScFresh(), g_copy_pc.read = [](HANDLE h, LPVOID to, DWORD n, LPDWORD got, LPOVERLAPPED o) -> BOOL {
        wchar_t name[kCopyPath] = {};
        if (GetFinalPathNameByHandleW(h, name, kCopyPath, 0) && wcsstr(name, L"\\autosave0.dat")) ++(DeleteFileW(old) || !CopyHolds() ? gone_old : kept_old);
        return ReadFile(h, to, n, got, o);
    };
    const bool reads = ScRuns();
    g_copy_pc.read = &::ReadFile;
    Check(reads && kept_old == 1 && !gone_old && ScWhole(L"2026-12-04_201530"), "copies: while one is read it cannot be deleted, so the game's save would fail and the old one stay; and Disconnect is told to wait");

    static volatile LONG profiles;
    const LONG64 bits_was = g_echo.s.bits0;
    profiles = 0, g_echo.s.bits0 = 0, ScWorld(), ScDay(6), ScFresh(), g_copy_pc.read = [](HANDLE h, LPVOID to, DWORD n, LPDWORD got, LPOVERLAPPED o) -> BOOL {
        wchar_t name[kCopyPath] = {};
        if (GetFinalPathNameByHandleW(h, name, kCopyPath, 0) && wcsstr(name, L"\\profile.dat")) InterlockedIncrement(&profiles);
        return ReadFile(h, to, n, got, o);
    };
    g_echo.s.bits0 = kStandBits, CopyStep(g_copy);
    const bool noted = g_copy.menu_at && Now() - g_copy.menu_at < g_echo.freq * 60;
    g_copy.menu_at = Now() + g_echo.freq * 600;
    for (int i = 0; i < 600 && (i < 7 || g_sc_writes < 5); ++i) Sleep(100);
    bool lets_go = false;
    for (int i = 0; i < 2000 && !lets_go; ++i) lets_go = !g_copy.holds, Sleep(1);
    const bool left_alone = noted && !profiles && !g_copy.finished && lets_go && g_sc_writes >= 5;
    g_copy.menu_at = Now(), LsSeconds(2.1);
    const bool in_menu = ScRuns() && profiles == 1 && ScWhole(L"2026-12-06_201530");
    g_copy_pc.read = &::ReadFile, g_echo.s.bits0 = bits_was;
    if (!left_alone || !in_menu) printf("  copies: the profile: left alone %d, in the menu %d, read %ld times, writes %d\n", left_alone, in_menu, profiles, g_sc_writes);
    Check(left_alone && in_menu, "copies: the profile is not opened in the two seconds after the pause menu opened, and is copied then");

    ScWorld(), ScDay(5), ScFresh(), g_sc_at = [](int w) { if (w == 3) RaiseException(0xE0000001, 0, 0, nullptr); };
    const bool cut = !ScRuns() && g_copy.phase == CopyPhase::Failed && !g_copy.holds && ScThere(ScPath(g_sc_sessions, L"2026-12-05_201530")) && !ScThere(ScPath(g_sc_sessions, L"2026-12-05_201530", L"copy complete.txt"));
    const int left = ScCount(ScPath(g_sc_sessions, L"2026-12-05_201530", kScWho));
    ScFresh();
    const bool beside = ScRuns() && ScWhole(L"2026-12-05_201530-2") && g_copy.unfinished == 1 && g_copy.kept == 1 && ScCount(ScPath(g_sc_sessions, L"2026-12-05_201530", kScWho)) == left;
    ScFresh(), g_copy_pc.read = [](HANDLE, LPVOID, DWORD, LPDWORD, LPOVERLAPPED) -> BOOL { return RaiseException(0xE0000002, 0, 0, nullptr), FALSE; };
    const bool fault = !ScRuns() && !g_copy.holds;
    g_copy_pc.read = &::ReadFile;
    int free_again = 0;
    for (const wchar_t* f : g_sc_wanted) {
        const HANDLE h = CreateFileW(ScPath(g_sc_saves, kScWho, f), GENERIC_READ | DELETE, 0, nullptr, OPEN_EXISTING, 0, nullptr);
        if (h != INVALID_HANDLE_VALUE) ++free_again, CloseHandle(h);
    }
    Check(fault && free_again == kScWanted, "copies: a fault while a save is read does not leave it open");
    Check(cut && left && beside, "copies: one that was cut off has no list; the next one is made beside it and leaves it alone");

    ScWorld();
    CreateDirectoryW(g_sc_home, nullptr), CreateDirectoryW(g_sc_sessions, nullptr);
    const ScPath installers(g_sc_home, L"2026-01-01_120000"), foreign(g_sc_sessions, L"my own folder"), alike(g_sc_sessions, L"2026-01-02_120000");
    for (const wchar_t* f : {static_cast<const wchar_t*>(installers), static_cast<const wchar_t*>(foreign), static_cast<const wchar_t*>(alike)}) CreateDirectoryW(f, nullptr), ScPut(ScPath(f, L"copy complete.txt"), 3, 50), ScPut(ScPath(f, L"autosave0.dat"), 3, 50);
    bool all = true;
    for (int day = 1; day <= 12; ++day) {
        ScDay(day), ScPut(ScPath(g_sc_saves, kScWho, L"autosave0.dat"), day, 5000), ScFresh(), all = all && ScRuns();
        if (day == 1) ScPut(ScPath(g_sc_sessions, L"2026-12-01_201530", L"notes.txt"), 1, 10);
        if (day == 2) ScPut(ScPath(ScPath(g_sc_sessions, L"2026-12-02_201530"), kScWho, L"autosave0.dat"), 77, 5000);
        if (day == 3) ScPut(ScPath(ScPath(g_sc_sessions, L"2026-12-03_201530"), kScWho, L"manualsave1.dat"), 5, 60);
    }
    const bool twelve = all && g_copy.kept == 9 && !g_copy.deleted && g_copy.not_ours == 4;
    ScDay(13), ScFresh();
    const bool ten = ScRuns() && g_copy.kept == 10 && !g_copy.deleted && ScThere(ScPath(g_sc_sessions, L"2026-12-04_201530"));
    ScDay(14), ScFresh();
    const bool eleventh = ScRuns() && g_copy.kept == 10 && g_copy.deleted == 1 && !ScThere(ScPath(g_sc_sessions, L"2026-12-04_201530")) && ScThere(ScPath(g_sc_sessions, L"2026-12-05_201530", L"copy complete.txt")) && ScWhole(L"2026-12-14_201530");
    if (!twelve || !ten || !eleventh) printf("  copies: %d %d %d, all made %d, kept %d, deleted %d, not ours %d, cut %d\n", twelve, ten, eleventh, all, g_copy.kept, g_copy.deleted, g_copy.not_ours, g_copy.unfinished);
    Check(twelve && ten && eleventh, "copies: the newest ten stay, and the eleventh takes the oldest away");
    Check(ScCount(installers) == 2 && ScCount(foreign) == 2 && ScCount(alike) == 2 && ScCount(ScPath(g_sc_sessions, L"2026-12-01_201530")) == 3 && ScCount(ScPath(g_sc_sessions, L"2026-12-02_201530", kScWho)) == kScWanted &&
              ScCount(ScPath(g_sc_sessions, L"2026-12-03_201530", kScWho)) == kScWanted + 1,
          "copies: the installer's copies, a folder of somebody else, and a copy somebody has put something into or changed are never touched");
    g_sc_time.wYear = 2020, ScFresh();
    Check(ScRuns() && g_copy.deleted == 1 && ScWhole(L"2020-12-14_201530") && !ScThere(ScPath(g_sc_sessions, L"2026-12-05_201530")), "copies: the one just made never goes, whatever the PC's clock says");

    ScDay(20), ScFresh(), CopyStep(g_copy), g_gate.met = false, CopyStep(g_copy);
    for (int i = 0; i < 4000 && !g_copy.finished; ++i) Sleep(5);
    g_gate.met = true, ScDay(21), CopyStep(g_copy);
    const bool own = g_copy.phase == CopyPhase::Runs && !g_gate.copied;
    const bool its_own = ScRuns() && ScWhole(L"2026-12-21_201530");
    g_gate.met = g_gate.copied = false, CopyStep(g_copy);
    Check(own && its_own && !g_gate.copied && g_copy.phase == CopyPhase::Idle, "copies: each session has its own; one that was made for the last does not count");

    ScFresh(), ScWipe(g_sc_root);
    if (ScThere(g_sc_root)) printf("  copies: left behind: %d in it, %d in the copies\n", ScCount(g_sc_root), ScCount(g_sc_sessions));
    Check(!ScThere(g_sc_root), "copies: the test's own folder is gone again");
    g_log_now = log_was, g_copy_pc = pc_was, ScEmpty();
}

static Line g_sc_line;
static void ScGame() {
    GtTogether(), g_clock = {}, g_lost = {}, g_sc_line.state = LineState::Open, g_pair.wire.left = 0, g_echo.stood_still = 0;
    ScEmpty(), g_copy.phase = CopyPhase::Done;
    GateStep(true, g_gt_sam), SavingStep(true);
}
static void ScStep(double seconds = 0.02, bool world = true) {
    const float quiet = Rd<float>(g_ls_m, 0x230) - static_cast<float>(seconds), rest = quiet > 0 ? quiet : 0;
    memcpy(g_ls_m + 0x230, &rest, 4), LsSeconds(seconds), GateStep(world, g_gt_sam), SavingStep(world);
}
static int ScWaitsFor() { return SaveWaits() ? Rd<WORD>(g_ls_m, 0x102) : -1; }
static bool ScWrites(int how = 1) {
    const int queued = g_gt_queued;
    Put(g_ls_m, 0x230, 0), LsGame();
    if (g_gt_queued != queued + 1 || !GtLast()) return false;
    ScStep(), BuildWriterHook(nullptr, nullptr), GtJobAt(4), ScStep(), GtJobAt(6), ScStep(), GtJobEnds(how), ScStep();
    return true;
}

static void ClockRehearsal() {
    ScGame(), ScStep(29 * 60 + 58);
    const bool before = !SaveWaits() && !g_gt_queued;
    ScStep(2);
    const bool now = ScWaitsFor() == 0 && g_ls_m[0x130] == 4 && g_ls_m[0x131] == 0xFF && g_ls_m[0x100] == 1;
    const bool wrote = ScWrites() && g_gate.written == 1 && !g_gate.stopped;
    ScStep(29 * 60 + 50);
    const bool counts_anew = !SaveWaits();
    ScStep(12);
    if (!(before && now && wrote && counts_anew)) printf("  clock: %d %d %d %d\n", before, now, wrote, counts_anew);
    Check(before && now && wrote && counts_anew && SaveWaits(), "clock: after 30 minutes the game is asked for one autosave, without any option, and then the 30 minutes begin anew");
    ScGame(), ScStep(20 * 60), GtAsks(8);
    const bool own = ScWrites() && g_gate.written == 1;
    ScStep(29 * 60);
    const bool later = !SaveWaits();
    ScStep(62);
    Check(own && later && SaveWaits(), "clock: a save of the game's own counts too");
    const LONG64 bits_was = g_echo.s.bits0;
    g_echo.s.bits0 = 0, ScGame(), ScStep(29 * 60), g_echo.s.bits0 = kStandBits, ScStep(1800);
    const bool paused = !SaveWaits();
    g_echo.s.bits0 = 0, ScStep(50);
    const bool not_yet = !SaveWaits();
    ScStep(12);
    const bool then = SaveWaits();
    ScGame(), g_his_stands = true, ScStep(1801), g_his_stands = false;
    if (!paused || !not_yet || !then || !SaveWaits()) printf("  clock: pause %d, not yet %d, then %d, his %d\n", paused, not_yet, then, SaveWaits());
    Check(paused && not_yet && then && SaveWaits(), "clock: the time of a pause of mine does not count, that of his does");
    ScGame(), ScStep(29 * 60), ScStep(300, false), ScStep(30);
    Check(!SaveWaits(), "clock: the time in which the game loads does not count");
    g_echo.s.bits0 = bits_was;
    ScGame(), Put(g_ls_gs, 0x160, 1ull << 10), g_ls_m[0x2F1] = 1, ScStep(1801);
    for (int i = 0; i < 60; ++i) ScStep(10);
    const bool refused = !SaveWaits() && !g_gt_told && g_ls_m[0x2F1] == 1 && g_clock.refused >= 25 && g_clock.refused <= 31;
    Put(g_ls_gs, 0x160, 0), ScStep(1);
    ScStep(20);
    Check(refused && SaveWaits(), "clock: where the game would not save it is not asked; as soon as it would, it is");
    ScGame(), Put(g_ls_gs, 0x160, 1ull << 57), ScStep(1801);
    const bool strict = !SaveWaits() && SaveReasons(0) && !SaveReasons(kLeaveOptions);
    ScGame(), ScStep(1795), Put(g_ls_m, 0x230, 0x41A00000), ScStep(6);
    const bool quiet = !SaveWaits() && g_clock.reasons == kReasonQuiet;
    Check(strict && quiet, "clock: not near enemies, and not in the game's own 20 seconds after an autosave");
    ScGame(), g_ls_m[0x2F1] = 1, Put(g_ls_gs, 0x160, 1ull << 55);
    const bool no = !AskAutosave(0) && g_ls_m[0x2F1] == 1;
    Put(g_ls_gs, 0x160, 0), GtAsks(8);
    const bool other = !AskAutosave(0) && g_ls_m[0x130] == 8;
    Check(no && other, "clock: a request the game refuses does not take back its own wish for a regular save, and one that waits is not pushed aside");
    ScGame(), ScStep(1801), Put(g_ls_gs, 0x160, 1ull << 10), LsGame();
    const bool dropped = !SaveWaits() && !g_gt_queued;
    Put(g_ls_gs, 0x160, 0), ScStep(5);
    const bool patient = !SaveWaits();
    ScStep(16);
    Check(dropped && patient && SaveWaits(), "clock: a request the game drops again is made anew after 20 seconds");
    int still = 0;
    ScGame(), g_saves_together = false, ScStep(1801), still |= SaveWaits() ? 0 : 1, g_saves_together = true;
    ScGame(), ++g_save_hold, ScStep(1801), still |= SaveWaits() ? 0 : 2, g_save_hold = 0;
    ScGame(), ScStep(1801, false), still |= SaveWaits() ? 0 : 4;
    GtFresh(), g_clock = {}, g_lost = {}, ScStep(1801), ScStep(1801), still |= SaveWaits() ? 0 : 8;
    ScGame(), ScStep(1200), g_echo.on_title = true, ScStep(0.02, false), g_echo.on_title = false, ScStep(), GtSteps(kJoinCalm + 1), ScStep(1200), still |= SaveWaits() ? 0 : 16;
    if (still != 31) printf("  clock: which kept still: %X\n", still);
    Check(still == 31, "clock: nothing with the constant off, with the gate shut, while it loads, or alone; the title begins anew");
}

static void LostRehearsal() {
    static char said[32][400];
    static int lines;
    void (*const log_was)(const char*, ...) = g_log_now;
    const auto hear = +[](const char* fmt, ...) { va_list a; va_start(a, fmt), _vsnprintf_s(said[lines++ % 32], _TRUNCATE, fmt, a), va_end(a); };
    const auto heard = [](const char* what) { for (const auto& s : said) if (strstr(s, what)) return true; return false; };
    const auto quiet = [] { memset(said, 0, sizeof(said)), lines = 0; };
    const auto lose = [](LineEnd end) { g_pair.seen = LineState::Closed, g_sc_line.state = LineState::Closed, g_sc_line.end = end; };
    g_log_now = hear;
    ScGame(), quiet(), lose(LineEnd::Silent), ScStep();
    const bool at_once = ScWaitsFor() == kLeaveOptions && g_ls_m[0x130] == 4;
    const int yes = g_ls_yes, no = g_ls_no;
    const bool saved = ScWrites() && g_gate.written == 1 && g_lost.saved == 1 && g_lost.phase == LostPhase::Idle && heard("the other PC stopped answering), SAVED in");
    ScStep(60);
    Check(at_once && saved && !SaveWaits() && g_ls_yes == yes && g_ls_no == no && g_leave.phase == LeavePhase::Idle, "line lost: the game is asked at once, once, the log says SAVED when it is written, and he stays in his world");
    ScGame(), quiet(), g_pair.seen = LineState::Calling, g_sc_line.state = LineState::Calling, ScStep();
    const bool he_left = SaveWaits() && heard("the other PC left");
    ScGame(), g_pair.wire.left = 1, lose(LineEnd::Left), ScStep();
    const bool i_left = !SaveWaits() && !g_lost.lost;
    ScGame(), g_saves_together = false, lose(LineEnd::Silent), ScStep(), ScStep(5);
    const bool off = !SaveWaits() && g_lost.phase == LostPhase::Idle;
    g_saves_together = true;
    ScGame(), ScStep(5), ScStep(5);
    Check(he_left && i_left && off && !SaveWaits(), "line lost: also when the other one leaves; not when I leave, not with the constant off, not while the line stands");
    ScGame(), Put(g_ls_gs, 0x160, 0x40000004), Put(g_ls_gs, 0x168, 0x4010), lose(LineEnd::Silent), ScStep();
    const bool in_menu = SaveWaits() && ScWrites() && g_lost.saved == 1;
    ScGame(), lose(LineEnd::Silent);
    for (int i = 0; i < 40; ++i) ScStep(2, false);
    const bool loads = !SaveWaits() && g_lost.phase == LostPhase::Wanted;
    ScStep();
    const bool then = SaveWaits() && !g_lost.not_saved;
    ScGame(), lose(LineEnd::Silent), ScStep(0.02, false), g_echo.on_title = true, ScStep(0.02, false);
    const bool title = g_lost.phase == LostPhase::Idle && !g_lost.not_saved;
    g_echo.on_title = false;
    Check(in_menu && loads && then && title, "line lost: with the pause menu open it saves; while the game loads it waits for the world; the title ends it");
    ScGame(), g_leave.phase = LeavePhase::Save, lose(LineEnd::Silent), ScStep(), ScStep(30);
    const bool waits = !SaveWaits() && g_lost.phase == LostPhase::Wanted && !g_lost.not_saved;
    g_leave.phase = LeavePhase::Idle, ScStep();
    const bool then_asks = SaveWaits();
    ScGame(), g_leave.phase = LeavePhase::Save, lose(LineEnd::Silent), ScStep(), g_leave.phase = LeavePhase::Gone, ScStep(), g_leave.phase = LeavePhase::Idle, ScStep();
    const bool gone = !SaveWaits() && g_lost.phase == LostPhase::Idle;
    g_leave = {};
    Check(waits && then_asks && gone, "line lost: while Disconnect saves it keeps still; it saves only when he stays after all");
    ScGame(), quiet(), Put(g_ls_gs, 0x160, 1ull << 10), lose(LineEnd::Silent);
    for (int i = 0; i < 18; ++i) ScStep(1);
    const bool tries = g_lost.phase == LostPhase::Wanted && !g_gt_told;
    for (int i = 0; i < 5; ++i) ScStep(1);
    const bool said_so = g_lost.phase == LostPhase::Idle && g_lost.not_saved == 1 && heard("NOT SAVED") && !heard("), SAVED in") && g_clock.due;
    for (int i = 0; i < 100; ++i) ScStep(1);
    const bool not_there = !SaveWaits();
    Put(g_ls_gs, 0x160, 0);
    for (int i = 0; i < 22; ++i) ScStep(1);
    const bool owed = ScWaitsFor() == 0 && ScWrites() && g_gate.written == 1 && !g_clock.due;
    ScStep(100);
    Check(tries && said_so && not_there && owed && !SaveWaits(), "line lost: where the game does not save it is tried for 20 seconds and then said; as soon as the game would, it saves, once");
    ScGame(), quiet(), lose(LineEnd::Silent), ScStep(), ScWrites(2);
    const bool failed = !g_lost.saved && !heard("), SAVED in") && !g_gate.written && g_gate.failed == 1;
    int more = 0;
    for (int i = 0; i < 50; ++i) {
        ScStep(1);
        if (SaveWaits()) more += ScWrites();
    }
    const bool again = more == 1 && g_gate.written == 1;
    ScGame(), quiet(), g_gate.copied = false, g_copy.phase = CopyPhase::Failed, g_copy.tries = kCopyTries, lose(LineEnd::Silent);
    for (int i = 0; i < 25; ++i) ScStep(1);
    Check(failed && again && !g_gt_queued && g_lost.not_saved == 1 && heard("the saves have not been copied yet"), "line lost: a save the disk refused is not called one, and is tried again; without a copy nothing passes, and the log says why");
    ScGame();
    int asked = 0;
    for (int i = 0; i < 12; ++i) {
        lose(LineEnd::Silent), ScStep(1);
        if (SaveWaits()) asked += ScWrites();
        ScStep(10);
        if (SaveWaits()) asked += ScWrites();
        g_pair.seen = LineState::Open, g_sc_line.state = LineState::Open, ScStep(9);
        if (SaveWaits()) asked += ScWrites();
    }
    if (asked < 2 || asked > 3) printf("  line lost: %d saves, lost %d times\n", asked, g_lost.lost);
    Check(asked >= 2 && asked <= 3 && g_lost.lost == 12, "line lost: a line that breaks again and again brings one save in two minutes, not one each time");
    ScGame(), GtAsks(8), LsGame(), GtLast(), ScStep(), GtJobAt(6), lose(LineEnd::Silent), ScStep();
    const bool one_runs = !SaveWaits() && g_gt_queued == 1;
    BuildWriterHook(nullptr, nullptr), GtJobEnds(1), ScStep(), ScStep(30);
    const bool rests = !SaveWaits() && g_lost.phase == LostPhase::Wanted && !g_lost.not_saved;
    ScStep(95);
    Check(one_runs && rests && SaveWaits(), "line lost: a save that is being written right then is let finish, and the one for the lost line follows");
    ScGame(), Put(g_ls_m, 0x230, 0x41A00000), lose(LineEnd::Silent), ScStep(), ScStep(5);
    const bool tried = !SaveWaits() && g_lost.phase == LostPhase::Wanted;
    GtAsks(8);
    const bool its_own = ScWrites() && g_gate.written == 1;
    ScStep(60);
    const bool still_rests = !SaveWaits();
    ScStep(62);
    Check(tried && its_own && still_rests && SaveWaits() && !g_lost.not_saved, "line lost: a save of the game's own that comes first puts it off, and the 20 seconds begin anew after that");
    static int went, shown, why, stays;
    const auto go = [&](double seconds = 0.02, bool world = true) { ScStep(seconds, world), LeaveStep(g_leave); };
    const auto guest = [&] {
        g_leave = {}, g_pair.wire.pair.role = PairRole::Join, ScGame(), quiet(), g_saves_together = false, went = shown = 0, why = stays = -1;
        g_leave.title = [] { ++went; }, g_lost.message = [](LeftWhy w, int seconds) { ++shown, why = static_cast<int>(w), stays = seconds; };
    };
    const auto ends = [] { g_pair.seen = LineState::Calling, g_sc_line.state = LineState::Calling; };
    const auto asks = [&](int steps) { for (int i = 0; i < steps && !SaveWaits(); ++i) go(); return SaveWaits() && !went; };
    const auto writes = [&](int how = 1) {
        const int queued = g_gt_queued;
        Put(g_ls_m, 0x230, 0), LsGame();
        const bool once = g_gt_queued == queued + 1 && GtLast();
        go(), BuildWriterHook(nullptr, nullptr), GtJobAt(4), go(), GtJobAt(6), go();
        const bool before = !went;
        return GtJobEnds(how), go(), go(), once && before;
    };
    guest(), go(), ends(), go();
    const bool first_saves = asks(10) && !shown, written = writes();
    const bool goes = went == 1 && shown == 1 && why == static_cast<int>(LeftWhy::Host) && stays == kLeftLoads && g_leave.phase == LeavePhase::Gone;
    go(3, false), g_echo.on_title = true, go(1, false), go(1, false);
    const bool there = went == 1 && shown == 2 && stays == kLeftStays && g_leave.phase == LeavePhase::Idle;
    g_echo.on_title = false;
    if (!first_saves || !written || !goes || !there) printf("  host left: %d %d %d %d (went %d, shown %d, why %d, stays %d, phase %d)\n", first_saves, written, goes, there, went, shown, why, stays, static_cast<int>(g_leave.phase));
    Check(first_saves && written && goes && there, "host left: the guest is saved as by Disconnect, then goes to the title, and the reason stands there too");
    guest(), go(), g_kicks.out = true, g_pair.wire.left = 1, lose(LineEnd::Left), go(), g_kicks.out = false;
    const bool kicked = asks(10) && writes();
    Check(kicked && went == 1 && why == static_cast<int>(LeftWhy::Kicked), "host left: who was kicked is saved and goes as well, and reads that");
    guest(), go(), g_pair.wire.left = 1, lose(LineEnd::Left), go(), go(40);
    Check(!SaveWaits() && !went && !g_lost.goes, "host left: a guest who leaves by himself has his own Disconnect, and nothing of this");
    guest(), go(), Put(g_ls_gs, 0x160, 1ull << 10), ends();
    for (int i = 0; i < 60; ++i) go(1);
    const bool never_unsaved = !went && !shown && !SaveWaits() && g_lost.goes;
    Put(g_ls_gs, 0x160, 0), go(6);
    const bool failed_once = asks(10) && writes(2) && !went && !g_leave.failed;
    go(), Put(g_ls_m, 0x230, 0), go(6);
    const bool asked_late = asks(10), late = asked_late && writes();
    if (!asked_late) printf("  host left: not asked again: %s | reasons %llX, waits %d, runs %d, failed %d, phase %d, kind %d\n", WhyNotTogether() ? WhyNotTogether() : "nothing in the way", SaveReasons(kLeaveOptions), SaveWaits(), SaveJobRuns(), g_leave.failed, static_cast<int>(g_leave.phase), Rd<BYTE>(g_ls_m, 0x130));
    if (!never_unsaved || !failed_once || !late || went != 1) printf("  host left, late: %d %d %d went %d\n", never_unsaved, failed_once, late, went);
    Check(never_unsaved && failed_once && late && went == 1, "host left: while the game cannot save, or the disk fails, he stays; he goes as soon as it is written");
    guest(), go(), lose(LineEnd::Silent), go(), go(20);
    const bool waits_for_it = !went && !SaveWaits() && g_lost.goes;
    g_pair.seen = LineState::Open, g_sc_line.state = LineState::Open, go(1), go(60);
    const bool came_back = !went && !SaveWaits() && !g_lost.goes;
    guest(), go(), lose(LineEnd::Silent), go(), go(29);
    const bool not_yet = !went && !SaveWaits();
    go(2);
    const bool then_goes = asks(10) && writes();
    Check(waits_for_it && came_back && not_yet && then_goes && went == 1 && why == static_cast<int>(LeftWhy::Lost), "line broke: the guest has half a minute to get it back; only then he is saved and goes");
    guest(), g_pair.wire.pair.role = PairRole::Host, go(), lose(LineEnd::Left), go(), go(60);
    const bool host_stays = !went && !SaveWaits() && !g_lost.goes;
    guest(), go(), ends();
    DWORD guard;
    BYTE* const way_out = g_img + kGoTitle;
    VirtualProtect(way_out, 16, PAGE_EXECUTE_READWRITE, &guard);
    const bool as_read = CanGoTitle();
    const BYTE first_byte = way_out[0];
    way_out[0] = 0xC3, go(), go(6), way_out[0] = first_byte, VirtualProtect(way_out, 16, guard, &guard);
    Check(as_read && host_stays && !went && !SaveWaits() && g_leave.phase == LeavePhase::Idle && heard("the game's code differs"), "host left: the host himself stays in his world; with another game nothing is called");
    g_leave = {}, g_saves_together = true, g_pair.wire.pair.role = PairRole::Host;
    ScGame(), g_net.play = reinterpret_cast<Line*>(0x10), g_pair.seen = LineState::Closed, ScStep(), g_net.play = &g_sc_line;
    Check(g_gate.dead && !GtPasses(4), "line lost: a fault of its own closes the gate");
    g_log_now = log_was;
}

static void SavingRehearsal() {
    Line* const line_was = g_net.play;
    const LONG64 stood_was = g_echo.stood_still;
    const bool alone_was = g_saves_alone, together_was = g_saves_together;
    g_saves_alone = false, g_saves_together = true, g_net.play = &g_sc_line;
    memset(g_gt_sam, 0, 0x200), StandIn(kFindComponent, reinterpret_cast<const void*>(&GtNone));
    printf("  -- the copies before a session\n"), CopyRehearsal();
    printf("  -- a save every 30 minutes\n"), ClockRehearsal();
    printf("  -- the line is lost\n"), LostRehearsal();
    GtFresh();
    g_net.play = line_was, g_echo.stood_still = stood_was, g_saves_alone = alone_was, g_saves_together = together_was;
    g_clock = {}, g_lost = {}, ScEmpty();
}
