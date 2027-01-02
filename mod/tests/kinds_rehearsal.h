#pragma once

struct KdWorld {
    alignas(16) BYTE m[0x900];
    BYTE* queue[64];
    BYTE* all[128];
    uint64_t names[128];
    BYTE object[128][0x500];
    int links[128][40];
    int age[128];
    int count, wrong;
};
static KdWorld* g_kd = nullptr;
static void* g_kd_table[0x23][0x60];
static BYTE* KdFind(BYTE* m, int number) {
    g_kd->wrong += m != g_kd->m;
    for (int i = 0; i < g_kd->count; ++i)
        if (g_kd->all[i] && Rd<int>(g_kd->all[i], 0x70) == number) return g_kd->all[i];
    return nullptr;
}
static void KdInt(BYTE* o, size_t at, int v) { memcpy(o + at, &v, 4); }
static void KdFloat(BYTE* o, size_t at, float v) { memcpy(o + at, &v, 4); }
static void KdCommon(BYTE* o, BYTE* r, void*) {
    r[0] = o[0x28], r[1] = o[0x3F5], r[2] = o[0x30], memcpy(r + 6, o + 0x32, 2), memcpy(r + 0xC, o + 0x70, 4), memcpy(r + 0x10, o + 0x130, 60);
    KdFloat(r, 0x68, 500);
}
static BYTE* KdStrength(BYTE* o, int) { return o + 0x4A0; }
static BYTE* KdRepairs(BYTE* o, int) { return o + 0x4B0; }
static int* KdGrow(BYTE* list, int n) {
    if (!Rd<void*>(list, 8)) Put(list, 8, reinterpret_cast<uint64_t>(BdRoom(64 * 4)));
    g_kd->wrong += n > 64;
    return Rd<int*>(list, 8);
}
static void KdJoin(BYTE* to, int number) {
    const int n = Rd<int>(to, 0x420);
    Rd<int*>(to, 0x428)[n] = number, KdInt(to, 0x420, n + 1);
}
static void KdRemove(int number) {
    BYTE* o = KdFind(g_kd->m, number);
    if (!o) return;
    if (!Rd<void*>(o, 0x38)) return void(++g_kd->wrong);
    if (o[0x28] == 0x15)
        for (int i = 0; i < Rd<int>(o, 0x420); ++i)
            if (BYTE* with = KdFind(g_kd->m, Rd<int*>(o, 0x428)[i])) {
                int* l = Rd<int*>(with, 0x428);
                int n = Rd<int>(with, 0x420), k = 0;
                for (int j = 0; j < n; ++j)
                    if (l[j] != number) l[k++] = l[j];
                KdInt(with, 0x420, k);
            }
    for (int i = 0; i < g_kd->count; ++i)
        if (g_kd->all[i] == o) g_kd->all[i] = nullptr;
}
static BYTE* KdAdd(KdWorld& w, int kind, int owner, int number, double x) {
    const int i = w.count++;
    BYTE* o = w.object[i];
    memset(o, 0, 0x500);
    const uint64_t name = 0x1Full << 56 | static_cast<uint64_t>(i) << 41 | 77;
    const float straight[9] = {1, 0, 0, 0, 1, 0, 0, 0, 1};
    Put(o, 0, reinterpret_cast<uint64_t>(g_kd_table[kind])), Put(o, 0x68, name), PutD(o, 0x130, x), PutD(o, 0x138, 200), PutD(o, 0x140, 30);
    memcpy(o + 0x148, straight, 36), KdFloat(o, 0x4B0, 0);
    o[0x28] = static_cast<BYTE>(kind), o[0x30] = static_cast<BYTE>(owner), o[0x32] = 200, o[0x3F5] = 1, KdInt(o, 0x70, number);
    if (kind == 0x15) Put(o, 0x428, reinterpret_cast<uint64_t>(w.links[i]));
    if (kind == 0x22) KdInt(o, 0x420, -1);
    w.names[i] = name, w.all[i] = o, w.age[i] = 0;
    KdInt(w.m, 0x30, w.count);
    return o;
}
static int KdNumber(KdWorld& w) { const int n = Rd<int>(w.m, 0xB0); return KdInt(w.m, 0xB0, n + 1), n + 0x2AF8; }
static void KdFresh(KdWorld& w, int given) {
    memset(static_cast<void*>(&w), 0, sizeof(w));
    Put(w.m, 0x28, reinterpret_cast<uint64_t>(g_bd_config));
    Put(w.m, 0x38, reinterpret_cast<uint64_t>(w.names)), Put(w.m, 0x48, reinterpret_cast<uint64_t>(w.all)), Put(w.m, 0x378, reinterpret_cast<uint64_t>(w.queue));
    KdInt(w.m, 0xB0, given);
}
static void KdGame(KdWorld& w) {
    const int n = Rd<int>(w.m, 0x370);
    for (int i = 0; i < n; ++i) {
        const BYTE* d = w.queue[i];
        w.wrong += KdFind(w.m, Rd<int>(d, 0x6C)) != nullptr;
        w.wrong += d[0x95] != 0 || Rd<int>(d, 8) != 1;
        BYTE* o = KdAdd(w, d[0x10], d[0x68], Rd<int>(d, 0x6C), Rd<double>(d, 0x18));
        o[0x3F5] = d[0x70];
        switch (d[0x10]) {
            case 9: o[0x428] = d[0x328], KdInt(o, 0x430, Rd<int>(d, 0x32C)); break;
            case 0x15:
                KdInt(o, 0x488, Rd<int>(d, 0x328));
                for (int k = 0; k < Rd<int>(d, 0x330); ++k) KdJoin(o, Rd<int*>(d, 0x338)[k]);
                break;
            case 0x16: case 0x20: case 0x21: KdFloat(o, 0x4B0, Rd<float>(d, 0x33C)); break;
            case 0x17: KdFloat(o, 0x4B0, Rd<float>(d, 0x33C)), KdInt(o, 0x4C0, Rd<int>(d, 0x350)); break;
            case 0x22: KdInt(o, 0x420, Rd<int>(d, 0x328)), KdInt(o, 0x470, Rd<int>(d, 0x32C)), o[0x47D] = d[0x330]; break;
        }
    }
    KdInt(w.m, 0x370, 0);
    for (int i = 0; i < w.count; ++i) {
        if (!w.all[i]) continue;
        if (++w.age[i] == 5) Put(w.all[i], 0x38, 0x1234560);
    }
}

static void KindsRehearsal(BYTE* img) {
    PrepareBuilds();
    Check(g_builds.on && g_kinds.on, "more building kinds: the game's code is as it was read");
    bool off = true;
    for (uint32_t at : {0x125ECBCu, 0x125ED20u, 0x124ABDEu, 0x1323C15u, 0x12448DDu, 0x12EDCFFu, 0x132073Bu, 0x125EC45u}) {
        DWORD old;
        VirtualProtect(img + at, 1, PAGE_EXECUTE_READWRITE, &old), img[at] ^= 1;
        PrepareBuilds(), off = off && !g_kinds.on && g_builds.on;
        img[at] ^= 1, VirtualProtect(img + at, 1, old, &old);
    }
    Check(off, "more building kinds: one byte that differs, and only these kinds stay off");
    PrepareBuilds();

    const struct { uint32_t at; const void* fn; } stands[] = {{0xA19D0, reinterpret_cast<const void*>(&BdRoom)}, {0xA2E20, reinterpret_cast<const void*>(&BdGrow)}, {kBuildFind, reinterpret_cast<const void*>(&KdFind)},
                                                             {kBuildRemove, reinterpret_cast<const void*>(&KdRemove)}, {kBuildDrop, reinterpret_cast<const void*>(&BdDrop)}, {0x2206B30, reinterpret_cast<const void*>(&BdListOf)},
                                                             {0x127FEF0, reinterpret_cast<const void*>(&KdCommon)}, {0x1271150, reinterpret_cast<const void*>(&KdStrength)}, {0x1271290, reinterpret_cast<const void*>(&KdRepairs)},
                                                             {0xAE270, reinterpret_cast<const void*>(&KdGrow)}};
    BYTE keep[10][14];
    for (int i = 0; i < 10; ++i) memcpy(keep[i], img + stands[i].at, 14), StandIn(stands[i].at, stands[i].fn);
    const struct { uint32_t at; const void* fn; } locks[] = {{0x2C173C0, reinterpret_cast<const void*>(&TryAcquireSRWLockExclusive)}, {0x2C173E8, reinterpret_cast<const void*>(&AcquireSRWLockExclusive)},
                                                            {0x2C173F0, reinterpret_cast<const void*>(&ReleaseSRWLockExclusive)}};
    BYTE kept_locks[3][8], kept_manager[8];
    memcpy(kept_manager, img + kBuildings, 8);
    for (int i = 0; i < 3; ++i) memcpy(kept_locks[i], img + locks[i].at, 8), SetGlobal(locks[i].at, locks[i].fn);
    for (auto& t : g_kd_table) t[0x118 / 8] = reinterpret_cast<void*>(&KdCommon);
    for (auto [kind, writes] : {std::pair<int, uint32_t>{9, 0x124ABB0}, {0x15, 0x1323BA0}, {0x16, 0x12448B0}, {0x17, 0x12EDCC0}, {0x20, 0x12448B0}, {0x21, 0x12448B0}, {0x22, 0x1320700}})
        g_kd_table[kind][0x118 / 8] = img + writes;
    g_bd_used = 0;

    static KdWorld host, guest;
    static Builds hb, gb;
    KdFresh(host, 40), KdFresh(guest, 900);
    LONG64 now = 1000 * g_echo.freq;
    bool line = true, backwards = false;
    const auto one = [&](KdWorld& w, Builds& b, bool all) {
        g_kd = &w, SetGlobal(kBuildings, w.m);
        BuildIn n = {};
        n.world = n.tells = true, n.all = all, n.plays = line, n.now = now;
        BuildStep(b, n), KdGame(w);
    };
    const auto carry = [&](Builds& from, Builds& to) {
        for (int k = 0; k < kBuilds; ++k) {
            const int i = backwards ? kBuilds - 1 - k : k;
            const Build &a = from.mine[i];
            Build& z = to.his[i];
            if (z.state && (a.state != 2 || a.number != z.number || a.record[1] != z.record[1])) return BuildEnds(to, z);
            if (a.state == 2 && !z.state && GoodBuild(a)) return void((z = {}, z.number = a.number, memcpy(z.record, a.record, kBuildBytes), z.state = 2));
        }
    };
    const auto run = [&](int steps) {
        for (int s = 0; s < steps; ++s) {
            now += g_echo.freq / 60;
            one(host, hb, true), one(guest, gb, false);
            if (line) carry(hb, gb), carry(gb, hb);
        }
    };
    const auto at_x = [](KdWorld& w, double x, int owner) -> BYTE* {
        for (int i = 0; i < w.count; ++i) if (w.all[i] && w.all[i][0x30] == owner && fabs(Rd<double>(w.all[i], 0x130) - x) < 0.001) return w.all[i];
        return nullptr;
    };
    const auto number_of = [](const BYTE* o) { return o ? Rd<int>(o, 0x70) : -5; };
    const auto joined = [&](const BYTE* o, std::initializer_list<int> to) {
        if (!o || Rd<int>(o, 0x420) != static_cast<int>(to.size())) return false;
        for (int n : to) {
            bool in = false;
            for (int i = 0; i < Rd<int>(o, 0x420); ++i) in = in || Rd<int*>(o, 0x428)[i] == n;
            if (!in) return false;
        }
        return true;
    };
    const auto fence = [&](KdWorld& w, double x, std::initializer_list<BYTE*> to) {
        BYTE* o = KdAdd(w, 0x15, 1, KdNumber(w), x);
        for (BYTE* t : to) KdJoin(o, Rd<int>(t, 0x70)), KdJoin(t, Rd<int>(o, 0x70));
        return o;
    };

    const int kinds[] = {-1, 9, 0x14, 0x16, 0x17, 0x20, 0x21, 0x22};
    BYTE* mine[8] = {};
    for (int i = 1; i < 8; ++i) mine[i] = KdAdd(host, kinds[i], 1, KdNumber(host), 1000 + i * 10);
    mine[1][0x428] = 2, KdInt(mine[1], 0x430, 77);
    BYTE* const second_line = KdAdd(host, 9, 1, KdNumber(host), 1200);
    second_line[0x428] = 3, KdInt(second_line, 0x430, 12);
    for (int i : {3, 5, 6}) KdFloat(mine[i], 0x4B0, 100.0f + static_cast<float>(i));
    KdFloat(mine[4], 0x4B0, 321), KdInt(mine[4], 0x4C0, 4);
    KdInt(mine[7], 0x420, number_of(mine[1])), KdInt(mine[7], 0x470, 6), mine[7][0x47D] = 1;
    for (int k : {2, 5, 0xE, 0x1A, 0xD, 0x19}) KdAdd(host, k, 1, KdNumber(host), 5000 + k);
    run(300);
    BYTE* theirs[8] = {};
    bool stand = true;
    for (int i = 1; i < 8; ++i) theirs[i] = at_x(guest, 1000 + i * 10, 2), stand = stand && theirs[i] && theirs[i][0x28] == kinds[i];
    Check(stand, "more building kinds: zipline, transponder, shield, fixed gun, water gun, shock cannon and light stand for the other player too");
    bool out = true;
    for (int k : {5, 0xE, 0x1A, 0xD, 0x19}) out = out && (k == kCatapult || (!at_x(guest, 5000 + k, 2) && !BuildKind(static_cast<BYTE>(k))));
    const BYTE* const catapult = at_x(guest, 5000 + kCatapult, 2);
    const BYTE* const house = at_x(guest, 5002, 2);
    Check(house && house[0x28] == 2 && catapult && catapult[0x28] == kCatapult && out && hb.other_kind == 4, "more building kinds: a safe house stands for the other player too; the shell of a catapult, boring machine, road and monorail stay out");
    if (stand) {
        const BYTE* far_line = at_x(guest, 1200, 2);
        Check(theirs[1][0x428] == 2 && Rd<int>(theirs[1], 0x430) == 77 && far_line && far_line[0x428] == 3 && Rd<int>(far_line, 0x430) == 12, "more building kinds: ziplines keep their curve and which of them is the newer");
        Check(Rd<float>(theirs[3], 0x4B0) == 103 && Rd<float>(theirs[5], 0x4B0) == 105 && Rd<float>(theirs[6], 0x4B0) == 106 && Rd<float>(theirs[4], 0x4B0) == 321 && Rd<int>(theirs[4], 0x4C0) == 4,
              "more building kinds: shield and guns keep their strength, the fixed gun its repairs");
        Check(Rd<int>(theirs[7], 0x420) == -1 && Rd<int>(theirs[7], 0x470) == 6 && theirs[7][0x47D] == 1, "more building kinds: the light keeps its colour and names no building of the host");
    } else {
        Check(false, "more building kinds: what only one kind has could not be looked at");
    }

    BYTE* const a = fence(host, 2000, {});
    BYTE* const b = fence(host, 2010, {a});
    BYTE* const c = fence(host, 2020, {a, b});
    KdInt(a, 0x488, 9), KdJoin(a, 500);
    run(200);
    const auto three = [&] {
        const BYTE *ga = at_x(guest, 2000, 2), *gb_ = at_x(guest, 2010, 2), *gc = at_x(guest, 2020, 2);
        return joined(ga, {number_of(gb_), number_of(gc), 500}) && joined(gb_, {number_of(ga), number_of(gc)}) && joined(gc, {number_of(ga), number_of(gb_)}) && Rd<int>(ga, 0x488) == 9;
    };
    Check(three(), "more building kinds: three fences are joined to each other there, in that PC's own numbers, and to the one the game placed");
    KdFresh(guest, 100), backwards = true, run(500);
    Check(three() && gb.worlds == 2, "more building kinds: after loading there, the newest first: joined the same");
    {
        const auto was = g_kinds;
        static Build ladder;
        ladder = {}, ladder.state = 2, ladder.number = 900, ladder.record[0] = 3, ladder.number_here = 555;
        g_kinds.kept[0] = {}, g_kinds.kept[0].of = &gb, g_kinds.kept[0].his = 900, g_kinds.kept[0].here = 4000;
        KindEnds(gb, ladder);
        Check(ladder.number_here == 4000 && !g_kinds.kept[0].of && g_kinds.made == was.made, "more building kinds: a number kept for a fence that another kind got is the one the mod remembers");
        g_kinds = was;
    }
    bool kept = false;
    for (const KindKept& k : g_kinds.kept) kept = kept || k.of;
    Check(!kept && !guest.wrong, "more building kinds: every number that was kept for a fence to come was used, and none twice");
    static Builds late;
    static KdWorld third;
    KdFresh(third, 3000), g_kd = &third, SetGlobal(kBuildings, third.m);
    const auto give = [&](const BYTE* o) {
        for (int i = 0; i < kBuilds; ++i)
            if (hb.mine[i].state == 2 && hb.mine[i].number == static_cast<uint32_t>(number_of(o))) late.his[i].number = hb.mine[i].number, memcpy(late.his[i].record, hb.mine[i].record, kBuildBytes), late.his[i].state = 2;
    };
    const auto alone = [&](int steps) { for (int s = 0; s < steps; ++s) { BuildIn n = {}; n.world = n.plays = true, n.now = now += g_echo.freq / 60, BuildStep(late, n), KdGame(third); } };
    give(c), alone(60);
    const bool waits = at_x(third, 2020, 2) && joined(at_x(third, 2020, 2), {number_of(at_x(third, 2020, 2)) - 1, number_of(at_x(third, 2020, 2)) - 2});
    give(a), alone(60), give(b), alone(60);
    const BYTE *ta = at_x(third, 2000, 2), *tb = at_x(third, 2010, 2), *tc = at_x(third, 2020, 2);
    Check(waits && ta && tb && tc && joined(tc, {number_of(ta), number_of(tb)}) && joined(ta, {number_of(tb), number_of(tc), 500}) && joined(tb, {number_of(ta), number_of(tc)}),
          "more building kinds: a fence that comes seconds later has the number the first one already names");
    late = g_bd_none, KdFresh(third, 5000), give(c), alone(60), KdFresh(third, 200), alone(60);
    tc = at_x(third, 2020, 2);
    Check(tc && number_of(tc) < 0x2AF8 + 300 && joined(tc, {number_of(tc) - 1, number_of(tc) - 2}) && !third.wrong, "more building kinds: numbers kept for fences to come are given anew after loading");
    KindWorld(late), g_kd = &guest;
    fence(host, 2100, {}), run(300), fence(host, 2110, {at_x(host, 2100, 1)}), run(300);
    const bool one_way = joined(at_x(guest, 2110, 2), {number_of(at_x(guest, 2100, 2))}) && joined(at_x(guest, 2100, 2), {});
    KdFresh(guest, 50), run(700);
    Check(one_way && joined(at_x(guest, 2110, 2), {number_of(at_x(guest, 2100, 2))}) && joined(at_x(guest, 2100, 2), {number_of(at_x(guest, 2110, 2))}),
          "more building kinds: a newer fence names the older one at once, and after loading there the older one names it too");
    BYTE* const hers = fence(guest, 3000, {});
    run(200);
    BYTE* const hers_there = at_x(host, 3000, 2);
    BYTE* const next = hers_there ? fence(host, 3010, {hers_there}) : nullptr;
    run(200);
    Check(next && joined(at_x(guest, 3010, 2), {number_of(hers)}), "more building kinds: a fence joined to the other player's own fence is joined to that very fence on his PC");
    g_kd = &host, KdRemove(number_of(b)), backwards = false;
    run(900);
    Check(!at_x(guest, 2010, 2) && joined(at_x(guest, 2000, 2), {number_of(at_x(guest, 2020, 2)), 500}) && !guest.wrong && !host.wrong, "more building kinds: a fence that is taken down goes there too, and out of the others' lists");
    const Build* named = nullptr;
    for (const Build& x : hb.mine) if (next && x.state == 2 && x.number == static_cast<uint32_t>(number_of(next))) named = &x;
    if (named) g_kd = &guest, SetGlobal(kBuildings, guest.m), KdRemove(number_of(hers)), KindBegins(gb, guest.m, *named);
    Check(named && g_kinds.fence && !g_kinds.linked, "more building kinds: a named fence that no longer stands is left out");

    mine[1][0x3F5] = 2;
    run(900);
    const BYTE* const higher = at_x(guest, 1010, 2);
    Check(higher && higher[0x3F5] == 2 && Rd<int>(higher, 0x430) == 77, "more building kinds: a zipline of a new level is still the older or newer one it was");

    KdAdd(guest, 9, 1, KdNumber(guest), 4000);
    run(100);
    g_kd = &guest, SetGlobal(kBuildings, guest.m);
    const bool guard_was = g_guard.on;
    g_guard.on = false;
    const int coming = HideHisBuilds(gb, true);
    int his_left = 0, own_hidden = 0, hidden = 0;
    for (int i = 0; i < guest.count; ++i) {
        const BYTE* o = guest.all[i];
        if (!o) continue;
        hidden += o[0x30] == 2 && o[0x3CC];
        o[0x30] == 2 ? his_left += !o[0x3CC] : own_hidden += o[0x3CC] != 0;
    }
    Check(!coming && !his_left && hidden >= 11 && !own_hidden, "more building kinds: on Disconnect all of his are left out of the save; mine are not");
    HideHisBuilds(gb, false);
    g_guard.on = guard_was;
    bool back = true;
    for (int i = 0; i < guest.count; ++i) back = back && (!guest.all[i] || !guest.all[i][0x3CC]);
    Check(back, "more building kinds: he stays after all: nothing is marked any more");

    const auto told = [&](int kind) { for (const Build& x : hb.mine) if (x.state == 2 && x.record[0] == kind) return x; return Build{}; };
    bool good = true;
    int through = 0;
    for (int k : {9, 0x14, 0x15, 0x16, 0x17, 0x20, 0x21, 0x22}) good = good && GoodBuild(told(k));
    const auto bad = [&](int kind, int at, int v, size_t n = 4) { Build x = told(kind); memcpy(x.record + at, &v, n), through += GoodBuild(x); };
    const int nan_bits = 0x7FC00000;
    bad(9, 0x131, 4, 1), bad(9, 0x134, -3), bad(0x15, 0x138, 0), bad(0x15, 0x16C, -7), bad(0x15, 0x170, -1), bad(0x16, 0x130, nan_bits), bad(0x17, 0x138, -1), bad(0x17, 0x130, nan_bits);
    bad(0x20, 0x130, static_cast<int>(0xBF800000)), bad(0x21, 0x130, nan_bits), bad(0x22, 0x130, 11200), bad(0x22, 0x134, 300), bad(0x22, 0x138, 2, 1);
    if (!good || through) printf("  more kinds: good %d, through %d\n", good, through);
    Check(good && !through, "more building kinds: a curve, serial, joint, count, strength or colour that makes no sense is refused");
    g_kinds.on = false;
    Check(!GoodBuild(told(9)) && GoodBuild([&] { Build x = told(0x14); x.record[0] = 3; return x; }()) && KindOff(9) && !KindOff(3), "more building kinds: switched off, a post still crosses and a zipline does not");
    g_kinds.on = true;
    line = false;
    for (Build& x : gb.his) if (x.state) BuildEnds(gb, x);
    run(2500);
    int left = 0;
    for (int i = 0; i < guest.count; ++i) left += guest.all[i] && guest.all[i][0x30] == 2;
    Check(!left && !gb.stuck && !guest.wrong && !host.wrong && !g_builds.dead, "more building kinds: when he leaves, all of them go");

    for (int i = 0; i < 10; ++i) PutBack(img + stands[i].at, keep[i], 14);
    for (int i = 0; i < 3; ++i) SetGlobal(locks[i].at, Rd<void*>(kept_locks[i], 0));
    SetGlobal(kBuildings, Rd<void*>(kept_manager, 0));
}
