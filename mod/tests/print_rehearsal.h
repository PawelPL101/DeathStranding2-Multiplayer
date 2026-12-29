#pragma once

static BYTE g_pr_looks[0x100], g_pr_graph[0x1A0], g_pr_mine[0x20], g_pr_name[2][8], g_pr_entity[0x100], g_pr_graphs[8];
static int g_pr_set = 0, g_pr_called = 0, g_pr_wrong = 0, g_pr_started = 0;
static bool g_pr_prints = false;
static const BYTE* PrLooks(BYTE*) { return g_pr_looks; }
static void PrSet(BYTE* graphs, BYTE* entity, const BYTE* name, const BYTE* value) {
    ++g_pr_set;
    g_pr_wrong += graphs != g_pr_graphs || entity != g_pr_entity || name != g_pr_name[g_pr_set % 2 ? 0 : 1] || memcmp(value, g_pr_mine + 0x10, 16);
}
static void PrSpawned(BYTE* o, BYTE* d) { ++g_pr_called, g_pr_prints = o[0x3D1] == 1 && d[0x95] == 1 && !o[0x3E2]; }
static void PrStarts(BYTE*) { ++g_pr_started; }

static void PrintRehearsal(BYTE* img) {
    Freshs& p = g_fresh;
    static NearPage page;
    bool off = page.Allocate(img, 0x1000);
    p.spawned.Disable(), p.starts.Disable();
    p.spawned = {}, p.starts = {}, PrepareFresh(page);
    const bool read = p.on;
    for (uint32_t at : {0x127EB80u, 0x127EBBCu, 0x127EBDAu, 0x1266E84u, 0x128737Du, 0x12882E8u, 0x12814FDu, 0x1287879u, 0xF57F57u, 0x1284CD0u, 0x1284DABu, 0x1284DAEu, 0x1284DB7u, 0x1284DCFu, 0x1284DDCu, 0x2EA660u, 0x1288D81u}) {
        DWORD old;
        VirtualProtect(img + at, 1, PAGE_EXECUTE_READWRITE, &old), img[at] ^= 1;
        page.used = 0, p.spawned = {}, p.starts = {}, PrepareFresh(page), off = off && !p.on;
        img[at] ^= 1, VirtualProtect(img + at, 1, old, &old);
    }
    page.used = 0, p.spawned = {}, p.starts = {}, PrepareFresh(page);
    Check(read && off && p.on, "print: the game's code is as it was read; one byte that differs, and only this part stays off");
    p.spawned.call_original = reinterpret_cast<void*>(&PrSpawned), p.starts.call_original = reinterpret_cast<void*>(&PrStarts);

    BYTE keep[2][14], keep_graphs[8];
    memcpy(keep[0], img + kBuildLooks, 14), memcpy(keep[1], img + kGraphSet, 14), memcpy(keep_graphs, img + kGraphs, 8);
    StandIn(kBuildLooks, reinterpret_cast<const void*>(&PrLooks)), StandIn(kGraphSet, reinterpret_cast<const void*>(&PrSet)), SetGlobal(kGraphs, g_pr_graphs);
    g_pr_set = g_pr_called = g_pr_wrong = g_pr_started = 0;
    Put(g_pr_looks, kLooksGraph, reinterpret_cast<uint64_t>(g_pr_graph)), Put(g_pr_graph, kGraphMine, reinterpret_cast<uint64_t>(g_pr_mine));
    Put(g_pr_graph, kGraphFirst, reinterpret_cast<uint64_t>(g_pr_name[0])), Put(g_pr_graph, kGraphSecond, reinterpret_cast<uint64_t>(g_pr_name[1]));
    for (int i = 0; i < 16; ++i) g_pr_mine[0x10 + i] = static_cast<BYTE>(i + 1);

    static BYTE o[0x900], d[0x400];
    const auto thing = [&](int number, int owner, bool marked) {
        memset(o, 0, sizeof(o)), memset(d, 0, sizeof(d));
        o[0x28] = 4, o[0x30] = static_cast<BYTE>(owner), o[0x3B7] = marked, o[0x3E2] = 1, memcpy(o + 0x70, &number, 4), Put(o, 0x38, reinterpret_cast<uint64_t>(g_pr_entity + 0x10));
        d[0x94] = marked, g_pr_prints = false, g_pr_set = 0;
    };
    const LONG64 now = Clock();
    for (Fresh& x : p.next) x = {};
    p.shown = p.late = p.again = 0, p.no_room = 0;
    thing(11, 2, true), FreshSoon(p, 11, now), FreshHook(o, d);
    Check(g_pr_prints && g_pr_set == 2 && !g_pr_wrong && p.shown == 1 && !d[0x94] && !d[0x95],
          "print: one he has just built is printed here too, with the long picture the builder sees; afterwards nothing says it is a new one of mine (so nothing is handed to the online service)");
    FreshStartsHook(o);
    Check(g_pr_started == 1 && g_pr_set == 4 && p.again == 1, "print: the picture is set again when the game begins to print, so neither order of the two takes it away");
    thing(12, 2, true), FreshHook(o, d), FreshStartsHook(o);
    Check(g_pr_prints && !g_pr_set && p.late == 1 && p.again == 1, "print: one that comes into the world here much later is printed in the game's own short way");
    thing(13, 2, false), FreshSoon(p, 13, now), FreshHook(o, d);
    const bool plain = !g_pr_prints && !g_pr_set && !o[0x3D1];
    thing(14, 1, true), d[0x95] = 0, FreshSoon(p, 14, now), FreshHook(o, d), FreshStartsHook(o);
    Check(plain && !g_pr_set && !o[0x3D1] && d[0x94] == 1 && !d[0x95] && g_pr_called == 4, "print: his that stood before, and my own, are left exactly as the game has them");
    for (Fresh& x : p.next) x = {};
    int taken = 0;
    for (int i = 0; i < kFreshRoom + 3; ++i) taken += FreshSoon(p, 100 + i, now);
    const bool full = taken == kFreshRoom && p.no_room == 3;
    Check(full && FreshSoon(p, 200, now + 11 * g_echo.freq), "print: eight at once at most, and after ten seconds there is room again");
    p.dead = 1;
    thing(200, 2, true), FreshHook(o, d);
    const bool dead = !g_pr_set && !FreshSoon(p, 201, now + 30 * g_echo.freq);
    p.dead = 0;
    Check(dead, "print: after a fault it is not tried again");
    bool kinds = true;
    for (int kind = 0; kind < 0x20; ++kind) thing(15, 1, true), o[0x28] = static_cast<BYTE>(kind), o[0x3D1] = 1, kinds = kinds && FreshNow(o) == (kind != 0xA && kind != 0xB && kind != 0x15);
    thing(15, 2, true), o[0x3D1] = 1, kinds = kinds && !FreshNow(o);
    thing(15, 1, true), kinds = kinds && !FreshNow(o);
    Check(kinds, "print: only a building of mine that is being printed right now is told as a new one; ladders, climbing anchors and pieces of road never");
    PutBack(img + kBuildLooks, keep[0], 14), PutBack(img + kGraphSet, keep[1], 14), SetGlobal(kGraphs, Rd<void*>(keep_graphs, 0));

    const uint32_t stands[] = {0xA19D0, 0xA2E20, kBuildFind, kBuildRemove, kBuildDrop, 0x2206B30};
    const void* const with[] = {reinterpret_cast<const void*>(&BdRoom), reinterpret_cast<const void*>(&BdGrow), reinterpret_cast<const void*>(&BdFind), reinterpret_cast<const void*>(&BdRemove), reinterpret_cast<const void*>(&BdDrop), reinterpret_cast<const void*>(&BdListOf)};
    const struct { uint32_t at; const void* fn; } locks[] = {{0x2C173C0, reinterpret_cast<const void*>(&TryAcquireSRWLockExclusive)}, {0x2C173E8, reinterpret_cast<const void*>(&AcquireSRWLockExclusive)}, {0x2C173F0, reinterpret_cast<const void*>(&ReleaseSRWLockExclusive)}};
    BYTE kept[6][14], kept_locks[3][8], kept_manager[8];
    memcpy(kept_manager, img + kBuildings, 8);
    for (int i = 0; i < 6; ++i) memcpy(kept[i], img + stands[i], 14), StandIn(stands[i], with[i]);
    for (int i = 0; i < 3; ++i) memcpy(kept_locks[i], img + locks[i].at, 8), SetGlobal(locks[i].at, locks[i].fn);
    g_bd_table[0x118 / 8] = reinterpret_cast<void*>(&BdRecord), g_bd_used = 0;
    static BdWorld host, guest;
    static Builds hb, gb;
    BdFresh(host, 40), BdFresh(guest, 900);
    for (Fresh& x : p.next) x = {};
    LONG64 at = 20000 * g_echo.freq;
    int marked = 0, entered = 0, online = 0, steps = 0;
    const auto run = [&](int many) {
        for (int s = 0; s < many; ++s, ++steps) {
            BuildIn n = {};
            n.world = n.tells = n.plays = true, n.now = at += g_echo.freq / 60;
            g_bd = &host, SetGlobal(kBuildings, host.m), n.all = true, BuildStep(hb, n), BdGame(host);
            for (int i = 0; i < kBuilds; ++i)
                if (hb.mine[i].state != gb.his[i].state || hb.mine[i].number != gb.his[i].number || memcmp(hb.mine[i].record, gb.his[i].record, sizeof(hb.mine[i].record))) {
                    if (hb.mine[i].state != 2) continue;
                    Build& his = gb.his[i];
                    his.number = hb.mine[i].number, his.state = 2, memcpy(his.record, hb.mine[i].record, sizeof(his.record));
                }
            g_bd = &guest, SetGlobal(kBuildings, guest.m), n.all = false, BuildStep(gb, n);
            for (int i = 0; i < Rd<int>(guest.m, 0x370); ++i) ++entered, marked += guest.queue[i][0x94] == 1, online += guest.queue[i][0x95] != 0;
            BdGame(guest);
        }
    };
    BYTE* const old = BdAdd(host, 3, 1, BdNumber(host), 1000);
    run(120);
    const int before = entered;
    const bool stood = old && before == 1 && !marked;
    BYTE* const fresh = BdAdd(host, 4, 1, BdNumber(host), 1100);
    fresh[0x3B7] = fresh[0x3D1] = 1;
    run(20);
    Check(stood && entered == 2 && marked == 1 && !online, "print: one being printed is told within a third of a second and comes in there as new; one that stood before does not, and neither ever as one to be uploaded");
    BdFresh(guest, 100), marked = entered = 0, run(120);
    const bool goes_on = marked == 1 && entered == 2;
    for (Build& x : gb.his)
        if (x.state == 2) x.number_here = 0, x.stood = false, x.tries = 0, x.again = 1;
    for (int i = 0; i < guest.count; ++i) guest.all[i] = nullptr;
    marked = entered = 0, run(60);
    const bool once = !marked && entered == 2;
    fresh[0x3B7] = fresh[0x3D1] = 0, run(120);
    bool clean = true;
    for (const Build& x : hb.mine) clean = clean && (x.state != 2 || !FreshMarked(x.record));
    static Builds third;
    for (int i = 0; i < kBuilds; ++i)
        if (hb.mine[i].state == 2) third.his[i].state = 2, third.his[i].number = hb.mine[i].number, memcpy(third.his[i].record, hb.mine[i].record, sizeof(third.his[i].record));
    BdFresh(guest, 300);
    BuildIn n = {};
    n.world = n.tells = n.plays = true;
    int late_marked = 0, late_entered = 0;
    for (int s = 0; s < 120; ++s) {
        n.now = at += g_echo.freq / 60, BuildStep(third, n);
        for (int i = 0; i < Rd<int>(guest.m, 0x370); ++i) ++late_entered, late_marked += guest.queue[i][0x94] == 1;
        BdGame(guest);
    }
    Check(goes_on && once && clean && late_entered == 2 && !late_marked, "print: who loads again while it is being printed sees it printed, one that has to be put up again is not; once it is done the note is taken back, and who comes later sees it standing");
    BYTE* const slow = BdAdd(host, 6, 1, BdNumber(host), 1200);
    slow[0x3B7] = 1, g_bd = &host;
    marked = 0, run(30);
    bool told = false;
    for (const Build& x : hb.mine) told = told || (x.state == 2 && x.record[0] == 6);
    run(90);
    bool later = false;
    for (const Build& x : hb.mine) later = later || (x.state == 2 && x.record[0] == 6);
    Check(!told && later && !marked && !g_builds.dead, "print: one that is only not finished, without being printed, is told a second later as before and not as new");

    for (int i = 0; i < 6; ++i) PutBack(img + stands[i], kept[i], 14);
    for (int i = 0; i < 3; ++i) SetGlobal(locks[i].at, Rd<void*>(kept_locks[i], 0));
    SetGlobal(kBuildings, Rd<void*>(kept_manager, 0));
    for (Fresh& x : p.next) x = {};
    p.on = false, p.spawned = {}, p.starts = {};
}
