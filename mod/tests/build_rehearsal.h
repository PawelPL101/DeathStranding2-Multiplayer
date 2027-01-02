#pragma once

struct BdWorld {
    alignas(16) BYTE m[0x900];
    BYTE* queue[64];
    BYTE* all[256];
    uint64_t names[256];
    BYTE object[256][0x8C0];
    int age[256];
    int count, removed, wrong;
};
static const Builds g_bd_none;
static BdWorld* g_bd = nullptr;
static BYTE g_bd_heap[0x80000];
static size_t g_bd_used = 0;
static int g_bd_reads = 0, g_bd_drops = 0;
static void* g_bd_table[0x60];
static void* BdRoom(size_t n) {
    BYTE* p = g_bd_heap + g_bd_used;
    g_bd_used = (g_bd_used + n + 63) & ~size_t{63};
    return memset(p, 0xCD, n), p;
}
static BYTE** BdGrow(BYTE* array, int) { return Rd<BYTE**>(array, 8); }
static void BdRecord(BYTE* o, BYTE* r, void* pictures) {
    ++g_bd_reads;
    for (int i = 0x68; i < 0x190; ++i) g_bd->wrong += r[i] != 0;
    g_bd->wrong += Rd<int>(static_cast<BYTE*>(pictures), 0) != 0;
    r[0] = o[0x28], r[1] = o[0x3F5], r[2] = o[0x30], memcpy(r + 6, o + 0x32, 2), memcpy(r + 0xC, o + 0x70, 4), memcpy(r + 0x10, o + 0x130, 60), memcpy(r + 0x50, o + 0x68, 8), memcpy(r + 0x58, o + 0x58, 16);
    const float life = 500;
    memcpy(r + 0x68, &life, 4);
    for (int i = 0x6C; i < 0x9C; ++i) r[i] = static_cast<BYTE>(i * 7 + o[0x70]);
    const int more = 12;
    memcpy(r + 0xA0, &more, 4);
    for (int i = 0x130; i < 0x150; ++i) r[i] = 0;
    r[5] = static_cast<BYTE>((o[0x3C8] & 1) << 2);
}
static void BdDrop(void*) { ++g_bd_drops; }
static void* BdListOf(void*, void* list, const char*) { return memset(list, 0, 16); }
static BYTE* BdFind(BYTE* m, int number) {
    g_bd->wrong += m != g_bd->m;
    for (int i = 0; i < g_bd->count; ++i)
        if (g_bd->all[i] && Rd<int>(g_bd->all[i], 0x70) == number) return g_bd->all[i];
    return nullptr;
}
static void BdRemove(int number) {
    BYTE* o = BdFind(g_bd->m, number);
    if (o && !Rd<void*>(o, 0x38)) ++g_bd->wrong;
    if (!o) return;
    for (int i = 0; i < g_bd->count; ++i)
        if (g_bd->all[i] == o) g_bd->all[i] = nullptr, ++g_bd->removed;
}
static BYTE* BdAdd(BdWorld& w, int kind, int owner, int number, double x, const float* turn = nullptr) {
    const int i = w.count++;
    BYTE* o = w.object[i];
    memset(o, 0, sizeof(w.object[i]));
    const uint64_t name = 0x1Full << 56 | static_cast<uint64_t>(i) << 41 | 77;
    const float straight[9] = {1, 0, 0, 0, 1, 0, 0, 0, 1};
    Put(o, 0, reinterpret_cast<uint64_t>(g_bd_table)), Put(o, 0x68, name), PutD(o, 0x130, x), PutD(o, 0x138, 200), PutD(o, 0x140, 30);
    memcpy(o + 0x148, turn ? turn : straight, 36);
    o[0x28] = static_cast<BYTE>(kind), o[0x30] = static_cast<BYTE>(owner), o[0x32] = 200, o[0x3F5] = 1;
    memcpy(o + 0x70, &number, 4), memset(o + 0x58, 0x5A, 16);
    w.names[i] = name, w.all[i] = o, w.age[i] = 0;
    const int shown = w.count;
    memcpy(w.m + 0x30, &shown, 4);
    return o;
}
static int BdNumber(BdWorld& w) { int n = Rd<int>(w.m, 0xB0) + 1; return memcpy(w.m + 0xB0, &n, 4), n - 1 + 0x2AF8; }
static BYTE g_bd_config[0x400], g_bd_kind[0x100], g_bd_kind_more[0x900];
static void BdFresh(BdWorld& w, int given) {
    memset(static_cast<void*>(&w), 0, sizeof(w));
    for (int i = 0x20; i < 0x400; i += 8) Put(g_bd_config, i, reinterpret_cast<uint64_t>(g_bd_kind));
    Put(g_bd_kind, 0x30, reinterpret_cast<uint64_t>(g_bd_kind_more)), Put(w.m, 0x28, reinterpret_cast<uint64_t>(g_bd_config));
    Put(w.m, 0x38, reinterpret_cast<uint64_t>(w.names)), Put(w.m, 0x48, reinterpret_cast<uint64_t>(w.all)), Put(w.m, 0x378, reinterpret_cast<uint64_t>(w.queue));
    memcpy(w.m + 0xB0, &given, 4);
}
static void BdGame(BdWorld& w) {
    const int n = Rd<int>(w.m, 0x370), none = 0;
    for (int i = 0; i < n; ++i) {
        const BYTE* d = w.queue[i];
        BYTE* o = BdAdd(w, d[0x10], d[0x68], Rd<int>(d, 0x6C), Rd<double>(d, 0x18), reinterpret_cast<const float*>(d + 0x30));
        memcpy(o + 0x32, d + 0x72, 2), memcpy(o + 0x58, d + 0x74, 16), o[0x3F5] = d[0x70];
        o[0x3C8] = d[0xA2];
        w.wrong += Rd<int>(d, 8) != 1 || Rd<uint64_t>(d, 0x320) != ~0ull || !d[0x9E] || d[0x60] > 0xE;
    }
    memcpy(w.m + 0x370, &none, 4);
    for (int i = 0; i < w.count; ++i)
        if (w.all[i] && ++w.age[i] == 5) Put(w.all[i], 0x38, 0x1234560);
}

static void BuildRehearsal(BYTE* img) {
    PrepareBuilds();
    Check(g_builds.on, "buildings: the game's code is as it was read");
    bool off = true;
    for (uint32_t at : {0x1263280u, 0x125DFE1u, 0x12D8530u, 0x12D8536u, 0x12699D2u, 0x12D9C81u, 0x127FF14u, 0xAFB7E3u}) {
        DWORD old;
        VirtualProtect(img + at, 1, PAGE_EXECUTE_READWRITE, &old), img[at] ^= 1;
        PrepareBuilds(), off = off && !g_builds.on;
        img[at] ^= 1, VirtualProtect(img + at, 1, old, &old);
    }
    Check(off, "buildings: one byte that differs, and only this part stays off");
    PrepareBuilds();

    const uint32_t stands[] = {0xA19D0, 0xA2E20, kBuildFind, kBuildRemove, kBuildDrop, 0x2206B30};
    BYTE keep[6][14];
    for (int i = 0; i < 6; ++i) memcpy(keep[i], img + stands[i], 14);
    StandIn(0xA19D0, reinterpret_cast<const void*>(&BdRoom)), StandIn(0xA2E20, reinterpret_cast<const void*>(&BdGrow)), StandIn(kBuildFind, reinterpret_cast<const void*>(&BdFind));
    StandIn(kBuildRemove, reinterpret_cast<const void*>(&BdRemove)), StandIn(kBuildDrop, reinterpret_cast<const void*>(&BdDrop)), StandIn(0x2206B30, reinterpret_cast<const void*>(&BdListOf));
    g_bd_table[0x118 / 8] = reinterpret_cast<void*>(&BdRecord);
    const struct { uint32_t at; const void* fn; } locks[] = {{0x2C173C0, reinterpret_cast<const void*>(&TryAcquireSRWLockExclusive)}, {0x2C173E8, reinterpret_cast<const void*>(&AcquireSRWLockExclusive)},
                                                            {0x2C173F0, reinterpret_cast<const void*>(&ReleaseSRWLockExclusive)}};
    BYTE kept_locks[3][8], kept_manager[8];
    memcpy(kept_manager, img + kBuildings, 8);
    for (int i = 0; i < 3; ++i) memcpy(kept_locks[i], img + locks[i].at, 8), SetGlobal(locks[i].at, locks[i].fn);

    static BdWorld host, guest;
    static Builds hb, gb;
    static Tables out[2], in[2];
    static Courier way[2], back[2];
    BdFresh(host, 40), BdFresh(guest, 900);
    LONG64 now = 1000 * g_echo.freq;
    bool open = true, all = true;
    const auto wire = [&](Tables& t, Build* b, Builds* with) { t.tables = 16, SetBuildTableAt(&t, b, with), t.table[16].slots == kBuilds && OpenTables(&t); };
    static BYTE empty[8];
    for (int i = 0; i < 2; ++i)
        for (int k = 0; k < 16; ++k)
            for (Table* t : {&out[i].table[k], &in[i].table[k]}) t->first = empty, t->stride = 8, t->slots = 1, t->live = [](const Table&, const BYTE*, int, uint64_t* key) { return *key = 0, false; };
    wire(out[0], hb.mine, &hb), wire(in[0], gb.his, &gb), wire(out[1], gb.mine, &gb), wire(in[1], hb.his, &hb);
    for (int i = 0; i < 2; ++i) OpenCourier(&way[i]), OpenCourier(&back[i]);
    bool sound = true;
    const auto one = [&](BdWorld& w, Builds& b, bool tells_all) {
        g_bd = &w, SetGlobal(kBuildings, w.m);
        BuildIn n = {};
        n.world = true, n.tells = true, n.all = tells_all, n.plays = open, n.now = now;
        BuildStep(b, n), BdGame(w);
    };
    const auto run = [&](int steps) {
        for (int s = 0; s < steps; ++s) {
            now += g_echo.freq / 60;
            one(host, hb, all), one(guest, gb, false);
            for (int i = 0; i < 2 && open; ++i) {
                SendTables(&out[i], &way[i]);
                static BYTE packet[4096];
                const int n = PutParcels(&way[i], now, g_echo.freq / 10, packet, sizeof(packet));
                if (PkAny() % 4) sound = GetParcels(&back[i], packet, n, false, true) >= 0 && sound;
                while (const Parcel* p = NextParcel(&back[i])) sound = TakeParcel(&in[i], p->data, p->bytes, 0) && sound, Opened(&back[i]);
                const int a = PutParcels(&back[i], now, g_echo.freq / 10, packet, sizeof(packet));
                GetParcels(&way[i], packet, a, true, false);
            }
        }
    };
    const auto theirs = [](BdWorld& w) { int n = 0; for (int i = 0; i < w.count; ++i) n += w.all[i] && w.all[i][0x30] == 2; return n; };
    const auto at_x = [](BdWorld& w, double x, int owner) -> BYTE* {
        for (int i = 0; i < w.count; ++i) if (w.all[i] && w.all[i][0x30] == owner && fabs(Rd<double>(w.all[i], 0x130) - x) < 0.001) return w.all[i];
        return nullptr;
    };

    const float aslant[9] = {0.6f, 0.8f, 0, -0.8f, 0.6f, 0, 0, 0, 1};
    const int kinds[] = {3, 4, 6, 7, 0xA, 0xB, 0xC, 0xF, 0x10};
    for (int i = 0; i < 9; ++i) BdAdd(host, kinds[i], 1, BdNumber(host), 1000 + i * 10, aslant);
    BdAdd(host, 3, 0, 500, 5000), BdAdd(host, 3, 2, BdNumber(host), 5010), BdAdd(host, 0xE, 1, BdNumber(host), 5020);
    BdAdd(guest, 3, 1, BdNumber(guest), 7000);
    run(240);
    bool same = theirs(guest) == 9;
    for (int i = 0; i < 9; ++i) {
        const BYTE* o = at_x(guest, 1000 + i * 10, 2);
        same = same && o && o[0x28] == kinds[i] && o[0x3F5] == 1 && !memcmp(o + 0x148, aslant, 36) && Rd<uint16_t>(o, 0x32) == 200;
    }
    if (!same || !sound) printf("  buildings: %d stand, line %d, told %d, made %d, not made %d, refused %ld, dead %ld\n", theirs(guest), sound, hb.told, gb.made, gb.not_made, gb.refused, g_builds.dead);
    Check(same && sound, "buildings: every one of the nine kinds the host has built stands there: the same kind, place, turn and level, over a line that loses one packet in four");
    bool numbers = true;
    for (int i = 0; i < guest.count; ++i)
        for (int k = 0; k < i; ++k) numbers = numbers && Rd<int>(guest.object[i], 0x70) != Rd<int>(guest.object[k], 0x70);
    const BYTE* first = at_x(guest, 1000, 2);
    Check(numbers && first && !Rd<uint64_t>(first, 0x58) && !Rd<uint64_t>(first, 0x60) && theirs(host) == 1,
          "buildings: there it counts as another player's, with a number of that PC and no online name; what the one who joins had before is not told");
    const int late = BdNumber(host), hers = BdNumber(guest);
    BdAdd(host, 0xA, 1, late, 1200), BdAdd(guest, 0xC, 1, hers, 1300);
    run(20);
    const bool waits = !at_x(guest, 1200, 2);
    run(200);
    Check(waits && at_x(guest, 1200, 2) && at_x(host, 1300, 2) && theirs(guest) == 10 && theirs(host) == 2, "buildings: a new one of either player stands for the other, once it is set up");
    run(300);
    Check(theirs(guest) == 10 && theirs(host) == 2 && hb.told == 10 && gb.told == 1, "buildings: nothing is told back or made twice");
    BYTE* const up = at_x(host, 1000, 1);
    up[0x3F5] = 2;
    run(600);
    first = at_x(guest, 1000, 2);
    Check(first && first[0x3F5] == 2 && theirs(guest) == 10, "buildings: a new level: the old one goes, the new one stands");
    g_bd = &host, BdRemove(late);
    run(600);
    Check(!at_x(guest, 1200, 2) && theirs(guest) == 9 && gb.removed == 2, "buildings: taken down by who built it: it goes there too");
    const int brief = BdNumber(host);
    BdAdd(host, 6, 1, brief, 1400), run(68), g_bd = &host, BdRemove(brief);
    run(900);
    Check(!at_x(guest, 1400, 2) && !guest.wrong && !host.wrong, "buildings: one that goes again at once is only taken away after its thing is in the world");
    BdFresh(guest, 100), run(200);
    Check(theirs(guest) == 9 && gb.worlds == 2, "buildings: after loading, his stand there again");
    ForgetTables(&in[0], true), open = false;
    run(1500);
    Check(theirs(guest) == 0 && !gb.stuck && !guest.wrong && g_bd_reads == g_bd_drops, "buildings: when he leaves, his buildings go; nothing is left held");
    static Build b;
    b = hb.mine[1];
    const bool good = GoodBuild(b);
    int through = 0;
    const auto bad = [&](int at, const void* v, size_t n) { Build x = b; memcpy(x.record + at, v, n), through += GoodBuild(x); };
    const double nan_d = NAN, far_d = 2e5;
    const float nan_f = NAN, two = 2;
    const BYTE kind = 0xE, high = 40, owner = 2, level = 200;
    const uint32_t small_number = 5;
    const uint16_t area = 5;
    bad(0, &kind, 1), bad(0, &high, 1), bad(1, &level, 1), bad(2, &owner, 1), bad(6, &area, 2), bad(0xC, &small_number, 4), bad(0x10, &nan_d, 8), bad(0x20, &far_d, 8), bad(0x28, &two, 4), bad(0x44, &nan_f, 4), bad(0x68, &nan_f, 4);
    Check(good && !through, "buildings: a kind, level, owner, area, number, place, turn or strength that makes no sense is refused");
    static Builds alone;
    BdFresh(host, 40), g_bd = &host, SetGlobal(kBuildings, host.m);
    BdAdd(host, 3, 1, BdNumber(host), 1000);
    BuildIn n = {};
    n.world = n.tells = n.plays = n.aside = true;
    for (int s = 0; s < 400; ++s) {
        n.now = now += g_echo.freq / 60;
        BuildStep(alone, n);
        for (int i = 0; i < kBuilds; ++i)
            if (alone.mine[i].state == 2 && !alone.his[i].state) alone.his[i] = alone.mine[i];
        BdGame(host);
        if (s == 30) BdAdd(host, 0xC, 1, BdNumber(host), 2000), BdAdd(host, 0xB, 1, BdNumber(host), 3000);
    }
    Check(at_x(host, 2006, 2) && theirs(host) == 1, "buildings: one-PC test: what is built from then on stands a second time 6 m to the side, the climbing anchor not");
    const int count = host.count;
    n.world = false;
    for (int s = 0; s < 60; ++s) n.now = now += g_echo.freq / 60, BuildStep(alone, n), BdGame(host);
    Check(host.count == count && !g_builds.dead, "buildings: outside the world nothing is touched");

    for (int i = 0; i < 6; ++i) PutBack(img + stands[i], keep[i], 14);
    for (int i = 0; i < 3; ++i) SetGlobal(locks[i].at, Rd<void*>(kept_locks[i], 0));
    SetGlobal(kBuildings, Rd<void*>(kept_manager, 0));
}
