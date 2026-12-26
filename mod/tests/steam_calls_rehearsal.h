#pragma once

struct ScFile {
    BYTE* b = nullptr;
    DWORD n = 0;
    uint32_t At(uint32_t rva) const {
        const uint32_t pe = Rd<uint32_t>(b, 0x3C), first = pe + 24 + Rd<uint16_t>(b, pe + 20);
        for (int i = 0; i < Rd<uint16_t>(b, pe + 6); ++i) {
            const uint32_t s = first + static_cast<uint32_t>(i) * 40, va = Rd<uint32_t>(b, s + 12), size = Rd<uint32_t>(b, s + 16), at = Rd<uint32_t>(b, s + 20);
            if (rva >= va && rva - va < size) return rva - va + at;
        }
        return 0;
    }
    uint32_t Export(const char* name) const {
        const uint32_t pe = Rd<uint32_t>(b, 0x3C), dir = At(Rd<uint32_t>(b, pe + 24 + 112));
        const uint32_t names = Rd<uint32_t>(b, dir + 24), f = At(Rd<uint32_t>(b, dir + 28)), list = At(Rd<uint32_t>(b, dir + 32)), places = At(Rd<uint32_t>(b, dir + 36));
        for (uint32_t i = 0; i < names; ++i)
            if (!strcmp(reinterpret_cast<const char*>(b + At(Rd<uint32_t>(b, list + i * 4))), name)) return Rd<uint32_t>(b, f + Rd<uint16_t>(b, places + i * 2) * 4u);
        return 0;
    }
};
static int ScSlot(const BYTE* c) {
    int i = 0;
    while (i < 32 && !(c[i] == 0x48 && c[i + 1] == 0x8B && c[i + 2] == 0x01)) ++i;
    if (i == 32) return -9;
    for (i += 3; i < 64; ++i) {
        const BYTE* p = c + i;
        if (p[0] == 0xC3 || p[0] == 0xCC) return -9;
        const bool jump = p[0] == 0xFF, load = p[0] == 0x4C && p[1] == 0x8B;
        if (!jump && !load) continue;
        const BYTE how = load ? p[2] : p[1];
        const BYTE* const place = p + (load ? 3 : 2);
        if (how == 0x10 || (jump && how == 0x20)) return 0;
        if (how == 0x50 || (jump && how == 0x60)) return place[0] / 8;
        if (how == 0x90 || (jump && how == 0xA0)) return static_cast<int>(Rd<uint32_t>(place, 0) / 8);
    }
    return -9;
}
static void SteamCallsRehearsal(BYTE* img, const wchar_t* exe) {
    wchar_t path[MAX_PATH * 2];
    wcscpy_s(path, exe);
    wchar_t* const slash = wcsrchr(path, L'\\') ? wcsrchr(path, L'\\') : wcsrchr(path, L'/');
    ScFile dll;
    if (slash && static_cast<size_t>(path + ARRAYSIZE(path) - slash) > 20) {
        wcscpy_s(slash + 1, 19, L"steam_api64.dll");
        const HANDLE file = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING, 0, nullptr);
        if (file != INVALID_HANDLE_VALUE) {
            const DWORD size = GetFileSize(file, nullptr);
            dll.b = static_cast<BYTE*>(VirtualAlloc(nullptr, size + 256, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
            if (!dll.b || !ReadFile(file, dll.b, size, &dll.n, nullptr) || dll.n != size) dll.n = 0;
            CloseHandle(file);
        }
    }
    int found = 0, right = 0;
    for (const SteamNamed& n : kSteamNames) {
        const uint32_t rva = dll.n ? dll.Export(n.name) : 0, at = rva ? dll.At(rva) : 0;
        if (!at) { printf("      (not there: %s)\n", n.name); continue; }
        ++found;
        const BYTE* const c = dll.b + at;
        static const BYTE release[] = {0x48, 0xFF, 0xA1, 0xB8, 0x00, 0x00, 0x00};
        static const BYTE notes[] = {0x80, 0x4F, 0x08, 0x01, 0x89, 0x5F, 0x0C};
        const bool same = n.slot == kSteamReleases ? !memcmp(c, release, sizeof(release))
                          : n.slot == kSteamListens ? c[0] == 0x83 && c[7] == 0x7E && c[33] == 0xE9 && !memcmp(dll.b + dll.At(rva + 38 + Rd<uint32_t>(c, 34)) + 0x1C, notes, sizeof(notes))
                          : n.slot == kSteamGives  ? c[0] == 0x48 && c[1] == 0x83 && c[4] == 0x48 && c[5] == 0x8D && c[6] == 0x0D && c[11] == 0xE8 && dll.At(rva + 16 + Rd<uint32_t>(c, 12)) == dll.At(0x8B90) && c[16] == 0x48 && c[17] == 0x8B && c[18] == 0x00
                                                   : ScSlot(c) == n.slot;
        if (!same) printf("      (%s: place %d, wanted %d)\n", n.name, ScSlot(c), n.slot);
        right += same;
    }
    Check(dll.n && found == kSteamCount && kSteamCount == 41, "steam: every function the mod needs is in the game's steam_api64.dll by its name (the file on disk, never loaded)");
    Check(right == kSteamCount, "steam: and each goes to the place in the interface's table that belongs to it; the interfaces are asked for anew each time; a message is released through its own +B8");
    if (dll.n) {
        static const BYTE names_him[] = {0xC7, 0x01, 0x10, 0x00, 0x00, 0x00, 0xC7, 0x41, 0x04, 0x08, 0x00, 0x00, 0x00, 0x48, 0x89, 0x51, 0x08, 0xC3};
        const BYTE *const clear = dll.b + dll.At(dll.Export("SteamAPI_SteamNetworkingIdentity_Clear")), *const fill = dll.b + dll.At(dll.Export("SteamAPI_SteamNetworkingIdentity_SetSteamID64"));
        const SteamIdentity who = SteamWho(0x1122334455667788);
        const BYTE* const w = reinterpret_cast<const BYTE*>(&who);
        Check(!memcmp(fill, names_him, sizeof(names_him)) && Rd<uint32_t>(clear, 0x24) == 0x80818948 && Rd<uint32_t>(w, 0) == 16 && Rd<uint32_t>(w, 4) == 8 && Rd<uint64_t>(w, 8) == 0x1122334455667788 && !Rd<uint64_t>(w, 0x80),
              "steam: somebody is named to Steam exactly as its own file does it");
        VirtualFree(dll.b, 0, MEM_RELEASE);
    } else Check(false, "steam: somebody is named to Steam exactly as its own file does it");

    PsBegin(0, 0, 5, 10);
    int off = 0;
    for (const SteamNamed& n : kSteamNames) {
        PsAsk ask = {1, n.name};
        SteamCalls calls;
        memset(&calls, 0x11, sizeof(calls));
        const char* const missing = LoadSteamCalls(&calls, &PsFind, &ask);
        bool empty = true;
        for (size_t i = 0; i < sizeof(calls); ++i) empty = empty && !reinterpret_cast<const BYTE*>(&calls)[i];
        off += missing && !strcmp(missing, n.name) && empty;
    }
    Check(off == kSteamCount, "steam: with any one function missing none is taken, and it is said which one");

    const BYTE* const base_was = g_echo.base;
    const BYTE* const object_was = (g_echo.base = img, Global(kGameSteam));
    auto set = [&](const BYTE* p) {
        DWORD old;
        VirtualProtect(img + kGameSteam, 8, PAGE_READWRITE, &old);
        Put(img + kGameSteam, 0, reinterpret_cast<uint64_t>(p));
    };
    alignas(8) static BYTE object[0x348];
    memset(object, 0, sizeof(object));
    set(nullptr);
    const SteamUp none = GameSteamUp();
    set(object);
    object[0x14C] = 1;
    const SteamUp stranger = GameSteamUp();
    Put(object, 0, reinterpret_cast<uint64_t>(img + kGameSteamTable));
    const SteamUp up = GameSteamUp();
    object[0x14C] = 0, Put32(object, 0x148, 2);
    const SteamUp not_running = GameSteamUp();
    Check(SteamBytesFit(img) && !none.up && !stranger.up && up.up && !not_running.up && not_running.why == 2, "steam: whether it is up is the game's own word, read at the place its start writes it (the real file)");
    set(object_was), g_echo.base = const_cast<BYTE*>(base_was);

    void (*const log_was)(const char*, ...) = g_log_now;
    g_pr_lines = 0, g_log_now = PrHear;
    Steam s;
    PsAsk whole = {1, nullptr};
    const int64_t t = 1000 * kSecond;
    LookForSteam(s, t, &PsFind, &whole, {false, 2});
    const bool waits = !s.up && !s.ready && s.why == 2 && !g_pr_lines;
    g_ps.pc[1].here = false;
    LookForSteam(s, t + kSecond, &PsFind, &whole, {true, 0});
    const bool empty = s.ready && !s.up && !g_pr_lines && !s.dead;
    g_ps.pc[1].here = true;
    LookForSteam(s, t + kSecond + 1000, &PsFind, &whole, {true, 0});
    const bool not_yet = !s.up;
    LookForSteam(s, t + 2 * kSecond, &PsFind, &whole, {true, 0});
    LookForSteam(s, t + 3 * kSecond, &PsFind, &whole, {true, 0});
    Check(waits && empty && not_yet && s.up && s.logged_on && s.own_number && !s.overlay && g_pr_lines == 1 && PrSaid("steam: up, 41 functions found, overlay off, logged on") == 1,
          "steam: not up, or up without its interfaces: asked again a second later; then the log says once what is there");
    Steam lacks;
    PsAsk without = {1, "SteamAPI_ISteamMatchmaking_JoinLobby"};
    for (int i = 0; i < 3; ++i) LookForSteam(lacks, t + i * kSecond, &PsFind, &without, {true, 0});
    Check(!lacks.up && !lacks.ready && lacks.missing && PrSaid("steam: OFF") == 1 && PrSaid("JoinLobby") == 1 && g_pr_lines == 2, "steam: a function that is missing switches it off, told once by its name");
    g_log_now = log_was;
    Check(!PsBad() && !g_ps.sent, "steam: looking sends nothing, makes no lobby and sets nothing");
}
