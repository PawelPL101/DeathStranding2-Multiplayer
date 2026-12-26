#pragma once

extern "C" ULONG _tls_index;
struct SgSink { void** table; };
static BYTE* g_sg_file = nullptr;
static size_t g_sg_n = 0;
static int g_sg_calls = 0;
static void (*g_sg_at)(int) = nullptr;
static void SgWrite(SgSink*, const void* p, size_t n) {
    if (g_sg_at) g_sg_at(g_sg_calls);
    ++g_sg_calls;
    if (g_sg_n + n <= 0x1000000) memcpy(g_sg_file + g_sg_n, p, n), g_sg_n += n;
}
static int SgTell(SgSink*) { return static_cast<int>(g_sg_n); }
alignas(16) static BYTE g_sg_heap[0x40000];
static size_t g_sg_used = 0;
static void* SgAlloc(void*, size_t n, size_t) { BYTE* p = g_sg_heap + g_sg_used; g_sg_used = (g_sg_used + n + 31) & ~size_t{15}; return memset(p, 0xCD, n), p; }
static void SgFree(void*, void*) {}
static void* SgGrow(void* p, size_t n) { void* const q = SgAlloc(nullptr, n, 16); return memcpy(q, p, n), q; }
static void SgNoMusic(BYTE*) {}
static int SgNothing(BYTE*, BYTE*) { return 0; }
static BYTE* SgTls() { return static_cast<BYTE*>(reinterpret_cast<void**>(__readgsqword(0x58))[0]); }

struct SgThread {
    BYTE block[0x20000] = {};
    BYTE* was = nullptr;
    size_t ours = 0;
    void In() {
        static void *table[0x18], *allocator[1] = {table};
        table[0xA0 / 8] = reinterpret_cast<void*>(&SgAlloc), table[0x90 / 8] = reinterpret_cast<void*>(&SgFree);
        was = SgTls(), ours = 0;
        if (!_tls_index) {
            const auto* const self = reinterpret_cast<const BYTE*>(GetModuleHandleW(nullptr));
            const auto* const nt = reinterpret_cast<const IMAGE_NT_HEADERS64*>(self + reinterpret_cast<const IMAGE_DOS_HEADER*>(self)->e_lfanew);
            const auto* const dir = reinterpret_cast<const IMAGE_TLS_DIRECTORY64*>(self + nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_TLS].VirtualAddress);
            ours = static_cast<size_t>(dir->EndAddressOfRawData - dir->StartAddressOfRawData) + dir->SizeOfZeroFill;
        }
        if (ours > sizeof(block)) printf("  thread memory: %zu bytes, too many\n", ours), ours = sizeof(block);
        if (was) memcpy(block, was, ours);
        block[0x18A8] = 1, Put(block, 0x1A68, reinterpret_cast<uint64_t>(allocator));
        reinterpret_cast<void**>(__readgsqword(0x58))[0] = block;
    }
    void Out() {
        if (ours > 0x18A8) block[0x18A8] = was[0x18A8];
        if (ours >= 0x1A70) memcpy(block + 0x1A68, was + 0x1A68, 8);
        if (was) memcpy(was, block, ours);
        reinterpret_cast<void**>(__readgsqword(0x58))[0] = was;
    }
};

constexpr int kSgMine = 0x2AFD, kSgMine2 = 0x2AFE, kSgHis = 0x13570A01, kSgHis2 = 0x13570A02, kSgHis3 = 0x13570A03, kSgLate = 0x13570A04;
struct SgSet { BYTE head[0x18]; BYTE key[8 * 0x30]; int inner[8][16]; };
static BdWorld g_sg_world;
static BYTE g_sg_stream[0x1660], g_sg_stage[0x40], g_sg_disaster[0xC0], g_sg_tower[0x40], g_sg_player[0x50], g_sg_repair[0x20], g_sg_counts[0x60], g_sg_list[16 * 0x38], g_sg_part[5][0x60];
static SgSet g_sg_set[2];
static SgThread g_sg_thread;
static BYTE *g_sg_mine, *g_sg_mine2, *g_sg_his[3];

static void SgSetIs(int which, std::initializer_list<std::initializer_list<int>> keys) {
    SgSet& s = g_sg_set[which];
    memset(&s, 0, sizeof(s));
    int at = 1, used = 0;
    for (const auto& k : keys) {
        if (!k.size()) { at += 2; continue; }
        BYTE* const e = s.key + static_cast<size_t>(at) * 0x30;
        const int count = static_cast<int>(k.size()), room = 8, hash = 0x1000 + at, story = at * 3;
        e[0] = static_cast<BYTE>(at), memcpy(e + 0x14, &story, 4), memcpy(e + 0x20, &count, 4), memcpy(e + 0x24, &room, 4), memcpy(e + 0x28, &hash, 4);
        Put(e, 0x18, reinterpret_cast<uint64_t>(s.inner[at]));
        int i = 1;
        for (int n : k) s.inner[at][i * 2] = 0x77 + i, s.inner[at][i * 2 + 1] = n, i += 2;
        at += 2, ++used;
    }
    const int room = 8;
    Put(s.head, 8, reinterpret_cast<uint64_t>(s.key)), memcpy(s.head + 0x10, &used, 4), memcpy(s.head + 0x14, &room, 4);
    memcpy(g_sg_disaster + (which ? 0x20 : 8), s.head, 0x18);
}
static void SgListed(int story, int number, int age) {
    alignas(8) BYTE key[0x18] = {2};
    memcpy(key + 0x14, &story, 4);
    reinterpret_cast<void (*)(void*, BYTE*, int*)>(g_img + kListIn)(nullptr, key, &number);
    for (int i = 0; i < 16; ++i)
        if (Rd<uint32_t>(g_sg_list + i * 0x38, 0x30) && Rd<int>(g_sg_list + i * 0x38, 0x14) == story) memcpy(g_sg_list + i * 0x38 + 0x18, &age, 4);
}
static int SgCountListed(int number, int age) {
    int n = 0;
    for (int i = 0; i < 16; ++i) {
        const BYTE* const e = g_sg_list + i * 0x38;
        for (int k = 0; Rd<uint32_t>(e, 0x30) && k < Rd<int>(e, 0x20); ++k) n += Rd<int>(Rd<const BYTE*>(e, 0x28), k * 4) == number && Rd<int>(e, 0x18) == age;
    }
    return n;
}
static void SgPart(int i, BYTE* building, size_t slot, uint32_t table) {
    memset(g_sg_part[i], 0, 0x60);
    Put(g_sg_part[i], 0, reinterpret_cast<uint64_t>(g_img + table));
    for (int k = 0; k < 0x18; ++k) g_sg_part[i][0x28 + k] = static_cast<BYTE>(0x31 + k);
    Put(building, slot, reinterpret_cast<uint64_t>(g_sg_part[i]));
}
constexpr uint32_t kSgOnline = 0x328A888, kSgRecycle = 0x328A508, kSgFuel = 0x328A230;
static uint64_t SgName(const BYTE* o) { return Rd<uint64_t>(o, 0x68); }
static void SgMake(bool his) {
    BdFresh(g_sg_world, 40), g_bd = &g_sg_world, g_sg_used = 0;
    Put(g_sg_world.m, 0x508, reinterpret_cast<uint64_t>(g_sg_counts));
    g_sg_mine = BdAdd(g_sg_world, 3, 1, kSgMine, 10), g_sg_mine2 = BdAdd(g_sg_world, 7, 1, kSgMine2, 20);
    SgPart(0, g_sg_mine, 0x1F8, kSgOnline);
    for (BYTE* t : {g_sg_disaster, g_sg_tower}) memset(t, 0, 0x40);
    memset(g_sg_disaster, 0, sizeof(g_sg_disaster)), memset(g_sg_list, 0, sizeof(g_sg_list));
    const int room = 16;
    Put(g_sg_disaster, 0xA0, reinterpret_cast<uint64_t>(g_sg_list)), memcpy(g_sg_disaster + 0xAC, &room, 4);
    const uint64_t none = ~0ull;
    memcpy(g_sg_tower + 0x10, &none, 8);
    g_guard.manager = g_sg_world.m, g_guard.given = 40, g_guard.numbers = 0, g_guard.no_room = 0, g_guard.leaks = 0, g_guard.dead = 0;
    if (his) {
        for (int i = 0; i < 3; ++i) g_sg_his[i] = BdAdd(g_sg_world, i ? 3 : 4, 2, kSgHis + i, 100.0 + i), GuardToo(kSgHis + i);
        SgPart(1, g_sg_his[0], 0x1F8, kSgOnline);
        memcpy(g_sg_tower + 0x10, g_sg_his[0] + 0x68, 8);
        SgSetIs(0, {{kSgMine, kSgHis2}, {kSgHis}, {kSgMine2}}), SgSetIs(1, {{kSgHis3, kSgMine2}});
        SgListed(5, kSgMine, 70), SgListed(5, kSgHis, 70), SgListed(9, kSgHis2, 90), SgListed(12, kSgHis3, 120), SgListed(12, kSgMine2, 120);
    } else {
        SgSetIs(0, {{kSgMine}, {}, {kSgMine2}}), SgSetIs(1, {{kSgMine2}});
        SgListed(5, kSgMine, 70), SgListed(12, kSgMine2, 120);
    }
}
static EXCEPTION_RECORD g_sg_broke;
static bool SgSave() {
    g_sg_n = 0, g_sg_calls = 0;
    __try {
        reinterpret_cast<void (*)(void*, BYTE*)>(g_img + kBuildWriter)(nullptr, g_sg_stream);
    } __except (g_sg_broke = *GetExceptionInformation()->ExceptionRecord, EXCEPTION_EXECUTE_HANDLER) {
        if (g_sg_broke.ExceptionCode != 0xE0000001) printf("  save guard: the writer broke off: %08lX at DS2.exe+%llX, address %llX\n", g_sg_broke.ExceptionCode, static_cast<unsigned long long>(static_cast<BYTE*>(g_sg_broke.ExceptionAddress) - g_img), g_sg_broke.ExceptionInformation[1]);
        return false;
    }
    memset(g_sg_file + 10, 0, 0x36);
    return true;
}
static int SgTraces() {
    int n = 0;
    uint64_t names[3] = {};
    for (int i = 0; i < 3; ++i) names[i] = g_sg_his[i] ? SgName(g_sg_his[i]) : 1;
    for (size_t i = 0; i + 8 <= g_sg_n; ++i) {
        const int v = Rd<int>(g_sg_file, i);
        n += v >= kSgHis && v <= kSgLate;
        const uint64_t w = Rd<uint64_t>(g_sg_file, i);
        n += w == names[0] || w == names[1] || w == names[2];
    }
    return n;
}
static int SgMarks() { return g_sg_his[0][0x3CC] + g_sg_his[1][0x3CC] * 10 + g_sg_his[2][0x3CC] * 100 + g_sg_mine[0x3CC] * 1000 + g_sg_mine2[0x3CC] * 10000; }
static bool SgSetHas(int which, int number) {
    for (const auto& inner : g_sg_set[which].inner)
        for (int i = 0; i < 8; ++i)
            if (inner[i * 2] && inner[i * 2 + 1] == number) return true;
    return false;
}
static bool SgAsBefore() {
    return Rd<uint64_t>(g_sg_tower, 0x10) == SgName(g_sg_his[0]) && SgSetHas(0, kSgHis) && SgSetHas(0, kSgHis2) && SgSetHas(1, kSgHis3) && SgCountListed(kSgHis, 70) == 1 && SgCountListed(kSgHis2, 90) == 1 &&
           SgCountListed(kSgHis3, 120) == 1 && SgCountListed(kSgMine, 70) == 1 && SgCountListed(kSgMine2, 120) == 1 && Rd<int>(g_sg_disaster, 0xA8) == 3;
}

static int g_sg_breaks = 0;
static BYTE* SgFind(BYTE* m, int number) {
    if (g_sg_breaks && number == g_sg_breaks) RaiseException(0xE0000002, 0, 0, nullptr);
    return BdFind(m, number);
}
struct SgKept { uint32_t at; const void* mine; void* was; };
static BYTE g_sg_code[4][14];
static const uint32_t g_sg_stands[4] = {kBuildFind, 0x129AD40, 0xE1D70, kBuildDrop};
static SgKept g_sg_globals[] = {{kBuildings, g_sg_world.m, nullptr}, {0x623EAC8, g_sg_stage, nullptr}, {kDisasters, g_sg_disaster, nullptr}, {kTowers, g_sg_tower, nullptr}, {0x623EAF0, g_sg_player, nullptr},
                                {0x623EA90, g_sg_repair, nullptr}, {0x2C16B68, reinterpret_cast<const void*>(&memset), nullptr}, {0x2C16B50, reinterpret_cast<const void*>(&memcpy), nullptr},
                                {0x2C16B48, reinterpret_cast<const void*>(&memmove), nullptr}, {0x2C173C0, reinterpret_cast<const void*>(&TryAcquireSRWLockExclusive), nullptr},
                                {0x2C173E8, reinterpret_cast<const void*>(&AcquireSRWLockExclusive), nullptr}, {0x2C173F0, reinterpret_cast<const void*>(&ReleaseSRWLockExclusive), nullptr},
                                {0x2C17418, reinterpret_cast<const void*>(&TryAcquireSRWLockShared), nullptr}, {0x2C173D8, reinterpret_cast<const void*>(&AcquireSRWLockShared), nullptr},
                                {0x2C173E0, reinterpret_cast<const void*>(&ReleaseSRWLockShared), nullptr}};
static void SgIn() {
    static void *file_table[8] = {nullptr, reinterpret_cast<void*>(&SgWrite), nullptr, nullptr, nullptr, nullptr, reinterpret_cast<void*>(&SgTell), nullptr};
    static SgSink sink = {file_table};
    if (!g_sg_file) g_sg_file = static_cast<BYTE*>(malloc(0x1000000));
    for (int i = 0; i < 4; ++i) memcpy(g_sg_code[i], g_img + g_sg_stands[i], 14);
    StandIn(kBuildFind, reinterpret_cast<const void*>(&SgFind)), StandIn(0x129AD40, reinterpret_cast<const void*>(&SgNoMusic)), StandIn(0xE1D70, reinterpret_cast<const void*>(&SgGrow));
    StandIn(kBuildDrop, reinterpret_cast<const void*>(&BdDrop));
    for (SgKept& k : g_sg_globals) k.was = Rd<void*>(g_img, k.at), SetGlobal(k.at, k.mine);
    Put(g_sg_stream, 0x1188, reinterpret_cast<uint64_t>(&sink)), g_sg_stream[0x1194] = 1;
    const int full = 0x96;
    memcpy(g_sg_stream + 0x1648, &full, 4);
    g_bd_table[0x118 / 8] = reinterpret_cast<void*>(&BdRecord);
    g_bd_table[0x120 / 8] = reinterpret_cast<void*>(&SgNothing), g_bd_table[0x138 / 8] = reinterpret_cast<void*>(&SgNothing);
    g_sg_thread.In();
}
static void SgOut() {
    g_sg_thread.Out();
    for (int i = 0; i < 4; ++i) PutBack(g_img + g_sg_stands[i], g_sg_code[i], 14);
    for (const SgKept& k : g_sg_globals) SetGlobal(k.at, k.was);
}

static int g_sg_seen = 0, g_sg_first = 0, g_sg_known_at_enter = 0;
static BYTE g_sg_text[0x400];
static BYTE* SgRead(void*, BYTE*, void*, int*) { return g_sg_text; }
static void SgEnter(BYTE*, BYTE*) { g_sg_known_at_enter = g_guard.numbers == 1 ? g_guard.number[0].number : -1; }
static void SaveGuardRehearsal(BYTE* img) {
    SaveGuard& g = g_guard;
    const bool installed = g.on && g.writer.written && g.sets.written && g.part.written;
    CloseGuard();
    NearPage page;
    bool off = page.Allocate(img, 0x10000000) && !g.on && img[kBuildWriter] == 0x4C && img[kWriteSets] == 0x40 && img[kFillPart] == 0x48;
    for (uint32_t at : {kBuildWriter + 1, 0x125BFA4u, kWriteSets + 5, kFillPart + 6, kListIn, kListOut, 0x125C0D7u, 0x125C217u, 0x1290E7Eu, 0x127FF1Bu}) {
        DWORD old;
        VirtualProtect(img + at, 1, PAGE_EXECUTE_READWRITE, &old), img[at] ^= 1;
        PrepareGuard(page), off = off && !g.on && !GuardReady();
        img[at] ^= 1, VirtualProtect(img + at, 1, old, &old);
    }
    page.used = NearPage::kSize - 64, PrepareGuard(page);
    const bool full = !g.on;
    page.used = 0, PrepareGuard(page), page.Seal(), OpenGuard();
    Check(installed && off && full && GuardReady() && img[kBuildWriter] == 0xE9, "save guard: its three hooks go in and out; one byte that differs or no room, and there are none (the old way stays)");

    const auto keep_his = g_builds.his[0];
    const auto keep_gone = g_builds.gone[0];
    const BYTE* const keep_manager = g_builds.manager;
    const int keep_given = g_builds.given;
    SgIn();
    const auto known = [&](int n) { const int at = GuardPlace(n); return at < g.numbers && g.number[at].number == n; };
    SgMake(false);
    g_builds.manager = g_sg_world.m, g_builds.given = 40, g_builds.his[0].number_here = kSgHis, g_builds.gone[0].number = kSgHis2;
    GuardNumbers(), GuardNumbers();
    const bool both = g.numbers == 2 && known(kSgHis) && known(kSgHis2);
    const bool own = GuardToo(kSgHis3) && GuardToo(7) && GuardToo(kSgHis3) && !GuardToo(0) && g.numbers == 4 && known(7) && known(kSgHis3);
    g_builds.gone[0].number = 0, g_builds.his[0].number_here = 0, GuardNumbers();
    const bool stays = g.numbers == 4;
    g_builds.his[0].number_here = kSgHis;
    const int fewer = 39;
    memcpy(g_sg_world.m + 0xB0, &fewer, 4), GuardNumbers();
    const bool cleared = g.numbers == 0;
    g_builds.given = 39, GuardNumbers();
    const bool anew = g.numbers == 1 && known(kSgHis);
    bool order = true;
    for (int i = 0; i < kGuardRoom + 5; ++i) order = GuardToo(1 + (i * 7919) % 100003) == (i < kGuardRoom - 1) && order;
    for (int i = 1; i < g.numbers; ++i) order = order && g.number[i - 1].number < g.number[i].number;
    const bool refused = g.no_room > 0 && g.numbers == kGuardRoom;
    const LONG64 ahead = g_time_ahead;
    g_time_ahead += g_echo.freq * 61, GuardNumbers(), g_time_ahead = ahead;
    const bool made_room = !g.no_room && g.numbers == 1 && known(kSgHis);
    Check(both && own && stays, "save guard: it knows the buildings of world_build.h, also those being taken down, and what another file told it");
    g.numbers = 0;
    BYTE keep_ways[2][14];
    memcpy(keep_ways[0], img + kBuildRead, 14), memcpy(keep_ways[1], img + kBuildEnter, 14);
    StandIn(kBuildRead, reinterpret_cast<const void*>(&SgRead)), StandIn(kBuildEnter, reinterpret_cast<const void*>(&SgEnter));
    static Build one;
    MakeBuild(one, g_sg_world.m, BuildIn{});
    PutBack(img + kBuildRead, keep_ways[0], 14), PutBack(img + kBuildEnter, keep_ways[1], 14);
    Check(one.number_here && g_sg_known_at_enter == one.number_here, "save guard: a building of his is known to it before the game gets it");
    Check(cleared && anew && order && refused && made_room, "save guard: another world, and the old numbers are gone; no room is said, and those that stand nowhere make room");
    g_builds.his[0].number_here = 0;

    SgMake(false);
    for (BYTE*& h : g_sg_his) h = nullptr;
    CloseGuard();
    const bool ran = SgSave();
    const size_t length = g_sg_n;
    static BYTE* const alone = static_cast<BYTE*>(malloc(0x1000000));
    memcpy(alone, g_sg_file, length);
    SgMake(true);
    const bool ran_bare = SgSave();
    const int bare = SgTraces();
    g.on = true, OpenGuard();
    SgMake(true);
    g_sg_seen = g_sg_first = 0;
    g_sg_at = [](int) {
        const auto out = [](BYTE* o) { return reinterpret_cast<bool (*)(BYTE*)>(g_img + 0x1289000)(o); };
        if (!g_sg_seen++) g_sg_first = SgMarks();
        if (g_sg_seen % 5000 == 1 && (!out(g_sg_his[0]) || !out(g_sg_his[2]) || out(g_sg_mine))) g_sg_first = -1;
    };
    const bool ran_guarded = SgSave();
    g_sg_at = nullptr;
    const int traces = SgTraces();
    size_t differs = 0;
    while (differs < length && alone[differs] == g_sg_file[differs]) ++differs;
    if (!ran || !ran_bare || !ran_guarded || differs != length || g_sg_n != length || traces || g.leaks)
        printf("  save guard: ran %d %d %d, %zu and %zu bytes, the same up to %zu, traces %d (without it %d), leaks %ld, left out %d, %d, %d\n", ran, ran_bare, ran_guarded, length, g_sg_n, differs, traces, bare, g.leaks, g.left_out, g.parts, g.named);
    Check(ran && ran_bare && length > 0x100000 && bare >= 14, "save guard: the game's own writer runs here, and without the guard it writes his buildings and names them in its lists");
    Check(ran_guarded && !traces && g_sg_n == length && differs == length, "save guard: with it the game writes, byte for byte, what it writes in a world without his buildings");
    Check(g_sg_first == 111 && !SgMarks() && g.left_out == 3 && !g.still_marked && !g.leaks && g.calls, "save guard: his buildings are marked while the game writes (its own 1289000 says so) and no longer afterwards; mine never");
    Check(SgAsBefore() && !g_sg_world.wrong, "save guard: the sets, the list with its ages and the watch tower are as before when the writer is done");

    SgMake(true), SgPart(2, g_sg_his[1], 0x200, kSgRecycle), SgPart(3, g_sg_his[1], 0x208, kSgFuel), SgPart(4, g_sg_mine2, 0x208, kSgFuel);
    const bool hang = SgSave() && !SgTraces() && g.parts == 3;
    int mine_hang = 0;
    for (size_t i = 0; i + 0x1D0 <= g_sg_n; ++i) mine_hang += (Rd<int>(g_sg_file, i + 0x1C) == kSgMine || Rd<int>(g_sg_file, i + 0x1C) == kSgMine2) && g_sg_file[i + 4] == 0x31 && g_sg_file[i + 0x1B] == 0x31 + 0x17;
    if (!hang || mine_hang != 2) printf("  save guard: traces %d, parts %d, of mine %d\n", SgTraces(), g.parts, mine_hang);
    Check(hang && mine_hang == 2, "save guard: what hangs on his buildings is not named, of all three kinds; what hangs on mine is written");

    SgMake(true), g_sg_his[1][0x3CC] = 1, GuardToo(kSgMine), GuardToo(kSgLate);
    const bool theirs = SgSave() && SgMarks() == 10 && g.left_out == 2 && !SgTraces() && !g.leaks;
    int mine_there = 0;
    for (size_t i = 0; i + 4 <= g_sg_n; ++i) mine_there += Rd<int>(g_sg_file, i) == kSgMine;
    if (!theirs || mine_there != 3) printf("  save guard: marks %d, left out %d, traces %d, leaks %ld, mine named %d\n", SgMarks(), g.left_out, SgTraces(), g.leaks, mine_there);
    Check(theirs && mine_there == 3, "save guard: the game's own mark stays on; one of my own buildings is saved whatever number was told; a number that stands nowhere does nothing");

    bool safe = true;
    static int break_at;
    for (int at : {0, 9, 30, 5000, 60000}) {
        SgMake(true), break_at = at;
        g_sg_at = [](int n) { if (n == break_at) RaiseException(0xE0000001, 0, 0, nullptr); };
        const bool broke = !SgSave();
        g_sg_at = nullptr;
        const bool fine = broke && !SgMarks() && SgAsBefore() && !g.thread;
        if (!fine) printf("  save guard: broken off at %d: %d, marks %d, lists %d\n", at, broke, SgMarks(), SgAsBefore());
        safe = safe && fine && SgSave() && g_sg_n == length && !SgTraces() && !SgMarks();
    }
    Check(safe && !g.dead, "save guard: the writer breaks off, wherever, and every mark is off, every list whole, and the next save goes well");

    SgMake(true);
    g_sg_at = [](int n) { if (n == 100) g_sg_world.count = 4; };
    const bool gone = SgSave() && g_sg_his[2][0x3CC] == 1 && !g_sg_his[0][0x3CC] && !g_sg_his[1][0x3CC] && !g.leaks && !g.dead && SgCountListed(kSgHis3, 120) == 0;
    SgMake(true);
    g_sg_at = [](int n) { if (n == 2) GuardToo(kSgLate), BdAdd(g_sg_world, 3, 2, kSgLate, 300); };
    const bool late = SgSave() && g.leaks == 1 && !SgMarks();
    SgMake(true);
    g_sg_at = [](int n) { if (n == 2) SgListed(9, kSgHis2, 1); };
    const bool again = SgSave() && g.leaks == 1;
    g_sg_at = nullptr;
    SgMake(true), g.no_room = 1;
    const bool roomless = SgSave() && g.leaks == 1;
    Check(gone, "save guard: one of his that goes while the game writes is not touched any more");
    Check(late && again && roomless, "save guard: what could not be left out is counted: one that came in, one named again, one there was no room to know");

    SgMake(true);
    static int many[2 * 6000];
    for (int i = 0; i < 6000; ++i) many[i * 2] = i + 1, many[i * 2 + 1] = 0x40000000 + i;
    BYTE* const key = g_sg_set[0].key + 0x30;
    const int six = 6000;
    Put(key, 0x18, reinterpret_cast<uint64_t>(many)), memcpy(key + 0x20, &six, 4), memcpy(key + 0x24, &six, 4);
    const bool too_long = SgSave() && g.leaks == 1;
    g.leaks = 0, SgSetIs(0, {{kSgMine}}), Put(g_sg_set[0].key + 0x30, 0x18, reinterpret_cast<uint64_t>(many)), memcpy(g_sg_set[0].key + 0x54, &six, 4);
    const bool not_him = SgSave() && !g.leaks && !SgTraces();
    SgMake(true), g_sg_n = 0;
    reinterpret_cast<void (*)(BYTE*, BYTE*)>(img + kWriteSets)(g_sg_disaster + 8, g_sg_stream);
    BYTE record[0x210] = {};
    reinterpret_cast<void (*)(BYTE*, int, BYTE*)>(img + kFillPart)(g_sg_part[1], kSgHis, record);
    Check(too_long && not_him && SgTraces() == 2 && Rd<int>(record, 0x1C) == kSgHis, "save guard: a list too long to copy is said, if he is in it; outside the writer nothing is left out of anything");

    SgMake(true), g_sg_breaks = kSgHis2;
    const bool went_on = SgSave() && g_sg_n > 0x100000;
    g_sg_breaks = 0;
    Check(went_on && g.dead && g.leaks && !SgMarks() && !GuardReady() && SgAsBefore(), "save guard: a fault of its own switches it off, takes the marks off and counts as not left out; the game writes on");
    g.dead = 0;

    SgMake(true);
    const bool named = SideListsNameHim();
    int one_by_one = 0;
    for (int which = 0; which < 5; ++which) {
        SgMake(false);
        GuardToo(kSgHis), BdAdd(g_sg_world, 4, 2, kSgHis, 50);
        if (which == 1) SgSetIs(0, {{kSgMine}, {kSgHis}});
        if (which == 2) SgSetIs(1, {{kSgHis, kSgMine}});
        if (which == 3) SgListed(5, kSgHis, 3);
        if (which == 4) memcpy(g_sg_tower + 0x10, g_sg_world.object[2] + 0x68, 8);
        one_by_one += SideListsNameHim() == (which > 0);
    }
    Check(named && one_by_one == 5 && !g.leaks, "save guard: whether a list of the game names him is known also without the hooks, for each of the four");

    SgOut();
    CloseGuard(), g.on = true, g.numbers = 0, g.manager = nullptr, g.calls = g.leaks = g.dead = 0;
    g_builds.his[0] = keep_his, g_builds.gone[0] = keep_gone, g_builds.manager = keep_manager, g_builds.given = keep_given;
}
