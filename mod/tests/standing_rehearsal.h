#pragma once

static void SdBox(float w, float l, float h) {
    const float low[3] = {-w, -l, 0}, high[3] = {w, l, h};
    memcpy(g_bd_kind_more + 0x550, low, 12), memcpy(g_bd_kind_more + 0x560, high, 12);
}
static StandingSpot SdSpot(double x, double y, float w, float l, double degrees = 0) {
    StandingSpot s = {};
    const float c = static_cast<float>(cos(degrees / 57.29577951308232)), n = static_cast<float>(sin(degrees / 57.29577951308232));
    const float turn[9] = {c, n, 0, -n, c, 0, 0, 0, 1}, low[3] = {-w, -l, 0}, high[3] = {w, l, 4};
    s.at[0] = x, s.at[1] = y, memcpy(s.turn, turn, 36), memcpy(s.low, low, 12), memcpy(s.high, high, 12);
    return s;
}
static void SdRemove(int number) {
    BYTE* const o = BdFind(g_bd->m, number);
    if (o && !Rd<void*>(o, 0x38)) ++g_bd->wrong;
    for (int i = 0; o && i < g_bd->count; ++i)
        if (g_bd->all[i] == o && g_bd->age[i] >= 0) o[0x3CC] = 1, g_bd->age[i] = -120;
}
struct SdSide { BdWorld w; Builds b; Standing s; };

static void StandingRehearsal(BYTE* img) {
    const uint32_t stands[] = {0xA19D0, 0xA2E20, kBuildFind, kBuildRemove, kBuildDrop, 0x2206B30};
    BYTE keep[6][14];
    for (int i = 0; i < 6; ++i) memcpy(keep[i], img + stands[i], 14);
    StandIn(0xA19D0, reinterpret_cast<const void*>(&BdRoom)), StandIn(0xA2E20, reinterpret_cast<const void*>(&BdGrow)), StandIn(kBuildFind, reinterpret_cast<const void*>(&BdFind));
    StandIn(kBuildRemove, reinterpret_cast<const void*>(&SdRemove)), StandIn(kBuildDrop, reinterpret_cast<const void*>(&BdDrop)), StandIn(0x2206B30, reinterpret_cast<const void*>(&BdListOf));
    const struct { uint32_t at; const void* fn; } locks[] = {{0x2C173C0, reinterpret_cast<const void*>(&TryAcquireSRWLockExclusive)}, {0x2C173E8, reinterpret_cast<const void*>(&AcquireSRWLockExclusive)},
                                                            {0x2C173F0, reinterpret_cast<const void*>(&ReleaseSRWLockExclusive)}};
    BYTE kept_locks[3][8], kept_manager[8];
    memcpy(kept_manager, img + kBuildings, 8);
    for (int i = 0; i < 3; ++i) memcpy(kept_locks[i], img + locks[i].at, 8), SetGlobal(locks[i].at, locks[i].fn);

    static SdSide host, guest;
    static Tables out[2], in[2];
    static Courier way[2], back[2];
    static BYTE empty[8];
    LONG64 now = 5000 * g_echo.freq;
    double his[3] = {1000, 200, 30};
    uint32_t his_area = 200;
    bool open = true, known = true, busy = true, drops = false, poison = false;
    int most_new = 0;
    const auto fresh = [&] {
        g_bd_used = 0;
        BdFresh(host.w, 40), BdFresh(guest.w, 900), host.b = g_bd_none, guest.b = g_bd_none, host.s = {}, guest.s = {}, SdBox(2, 2, 4);
        open = known = true, drops = false, his[0] = 1000, his_area = 200, most_new = 0;
        for (int i = 0; i < 2; ++i) {
            for (Table* t : {&out[i].table[0], &in[i].table[0]})
                for (int k = 0; k < 16; ++k) t[k].first = empty, t[k].stride = 8, t[k].slots = 1, t[k].live = [](const Table&, const BYTE*, int, uint64_t* key) { return *key = 0, false; };
            for (Tables* t : {&out[i], &in[i]})
                if (t->told[16]) memset(static_cast<void*>(t->told[16]), 0, sizeof(Told) * kBuilds);
            ForgetCourier(&way[i]), ForgetCourier(&back[i]);
        }
        const auto wire = [](Tables& t, Build* b, Builds* with) { t.tables = 16, SetBuildTableAt(&t, b, with), OpenTables(&t); };
        wire(out[0], host.b.mine, &host.b), wire(in[0], guest.b.his, &guest.b), wire(out[1], guest.b.mine, &guest.b), wire(in[1], host.b.his, &host.b);
    };
    const auto one = [&](SdSide& x, bool hosts) {
        g_bd = &x.w, SetGlobal(kBuildings, x.w.m), g_standing = x.s;
        if (hosts) g_standing.tells = true, g_standing.open = open, g_standing.known = known, g_standing.area = his_area, memcpy(g_standing.at, his, 24);
        BuildIn n = {};
        n.world = true, n.tells = true, n.all = hosts, n.plays = open, n.now = now;
        if (poison && hosts) Put(g_bd_config, 0x138, 0x10);
        if (poison && hosts && g_standing_dead) g_standing.tells = false;
        BuildStep(x.b, n), x.s = g_standing;
        Put(g_bd_config, 0x138, reinterpret_cast<uint64_t>(g_bd_kind));
        const int none = 0;
        if (drops && !hosts) memcpy(x.w.m + 0x370, &none, 4);
        if (busy) BdGame(x.w);
        for (int i = 0; busy && i < x.w.count; ++i)
            if (x.w.all[i] && !x.w.age[i]) x.w.all[i] = nullptr, ++x.w.removed;
    };
    const auto told = [](const Builds& b) { int n = 0; for (const Build& e : b.mine) n += e.state == 2; return n; };
    const auto run = [&](int steps) {
        for (int s = 0; s < steps; ++s) {
            const int before = told(host.b);
            now += g_echo.freq / 60, one(host, true), one(guest, false);
            if (const int more = told(host.b) - before; more > most_new) most_new = more;
            for (int i = 0; i < 2 && open; ++i) {
                SendTables(&out[i], &way[i]);
                static BYTE packet[4096];
                const int n = PutParcels(&way[i], now, g_echo.freq / 10, packet, 1100);
                GetParcels(&back[i], packet, n, false, true);
                SdSide& to = i ? host : guest;
                g_standing = to.s;
                while (const Parcel* p = NextParcel(&back[i])) TakeParcel(&in[i], p->data, p->bytes, 0), Opened(&back[i]);
                to.s = g_standing;
                const int a = PutParcels(&back[i], now, g_echo.freq / 10, packet, sizeof(packet));
                GetParcels(&way[i], packet, a, true, false);
            }
        }
    };
    const auto he_leaves = [&] { open = false, g_standing = guest.s, ForgetTables(&in[0], true), guest.s = g_standing; };
    const auto at_x = [](BdWorld& w, double x, int owner) -> BYTE* {
        for (int i = 0; i < w.count; ++i) if (w.all[i] && w.all[i][0x30] == owner && fabs(Rd<double>(w.all[i], 0x130) - x) < 0.001) return w.all[i];
        return nullptr;
    };
    const auto theirs = [](BdWorld& w) { int n = 0; for (int i = 0; i < w.count; ++i) n += w.all[i] && w.all[i][0x30] == 2; return n; };
    const auto add = [](BdWorld& w, int kind, int owner, double x) { return BdAdd(w, kind, owner, BdNumber(w), x); };

    fresh();
    for (int i = 0; i < 40; ++i) add(host.w, 3, 1, 1000 + (39 - i) * 100);
    add(host.w, 4, 2, 1505), add(host.w, 4, 2, 1000 + 1150), add(host.w, 4, 2, 9000), add(host.w, 0xE, 2, 1015), BdAdd(host.w, 3, 0, 500, 1025);
    BYTE* const away = add(host.w, 3, 1, 1033);
    away[0x32] = 100;
    run(40);
    bool nearest = told(host.b) == 8;
    for (int i = 0; i < 8; ++i) nearest = nearest && std::any_of(host.b.mine, host.b.mine + kBuilds, [&](const Build& e) { return e.state == 2 && fabs(Rd<double>(e.record, 0x10) - (1000 + i * 100)) < 1; });
    Check(nearest, "standing: the eight of the host's own that are nearest to the guest are told first");
    run(600);
    bool own = true;
    for (int i = 0; i < 40; ++i) own = own && at_x(guest.w, 1000 + i * 100, 2);
    Check(own && at_x(guest.w, 1033, 2) && Rd<uint16_t>(at_x(guest.w, 1033, 2), 0x32) == 100, "standing: all that the host has built stands for the guest, also what is far away or in the other region");
    Check(at_x(guest.w, 1505, 2) && !at_x(guest.w, 2150, 2) && !at_x(guest.w, 9000, 2) && !at_x(guest.w, 1015, 2) && !at_x(guest.w, 1025, 2),
          "standing: of other players' buildings in the host's world those within 1000 m of the guest stand there too; what the game placed and kinds that are not sent never");
    Check(most_new == 8 && !guest.w.wrong && !host.w.wrong, "standing: never more than eight new ones at a time");
    bool names = true;
    for (const Build& e : host.b.mine) names = names && (e.state != 2 || (!Rd<uint64_t>(e.record, 0x58) && !Rd<uint64_t>(e.record, 0x60) && e.record[2] == 1));
    Check(names && told(host.b) == 42, "standing: the online name of a building stays on the host's PC");
    his[0] = 1250, run(400);
    const bool both = at_x(guest.w, 1505, 2) && at_x(guest.w, 2150, 2);
    his[0] = 2700, run(700);
    const bool lingers = at_x(guest.w, 1505, 2);
    his[0] = 2830, run(700);
    Check(both && lingers && !at_x(guest.w, 1505, 2) && at_x(guest.w, 2150, 2) && at_x(guest.w, 1000, 2) && host.s.dropped == 1 && !host.b.ended,
          "standing: when the guest goes on, other players' buildings come within 1000 m and go beyond 1300 m; the host's own stay");
    his_area = 100, his[0] = 1000, run(700);
    Check(!at_x(guest.w, 2150, 2) && at_x(guest.w, 1000, 2) && at_x(guest.w, 1033, 2), "standing: a guest in the other region: no other players' buildings of this one, the host's own stay");

    fresh();
    run(5), add(guest.w, 3, 1, 1040), run(400);
    BYTE* const hers = at_x(host.w, 1040, 2);
    if (hers) memset(hers + 0x58, 0x77, 16);
    run(400);
    Check(hers && !told(host.b) && theirs(guest.w) == 0, "standing: a building of the guest that stands in the host's world is not sent back");

    fresh();
    for (int i = 0; i < 30; ++i) add(host.w, 3, 1, 1000 + i * 20);
    known = false, run(200);
    const bool none_yet = !told(host.b);
    known = true, run(400);
    const bool there = theirs(guest.w) == 30;
    he_leaves(), run(1200);
    const bool gone = theirs(guest.w) == 0 && !told(host.b) && !host.b.ended;
    if (out[0].told[16]) memset(static_cast<void*>(out[0].told[16]), 0, sizeof(Told) * kBuilds);
    most_new = 0, open = true, run(400);
    Check(none_yet && there, "standing: nothing is told while the guest is not in the world, everything once he is");
    Check(gone && theirs(guest.w) == 30 && most_new == 8, "standing: when the line ends they go; when he is back they come again, eight at a time, and none counts as taken down");

    fresh();
    add(host.w, 3, 1, 1000), add(host.w, 3, 1, 1100), add(host.w, 3, 1, 1200), add(host.w, 3, 1, 1300);
    BYTE *const mine = add(guest.w, 7, 1, 1001), *const loaded = add(guest.w, 4, 2, 1100), *const other = add(guest.w, 7, 1, 1201);
    other[0x32] = 100;
    BYTE untouched[2][0x420];
    memcpy(untouched[0], mine, 0x420), memcpy(untouched[1], loaded, 0x420);
    run(5), Put(mine, 0x38, 0x1234560), Put(loaded, 0x38, 0x1234560), run(300);
    Put(untouched[0], 0x38, 0x1234560), Put(untouched[1], 0x38, 0x1234560);
    Check(!at_x(guest.w, 1000, 2) && at_x(guest.w, 1100, 2) == loaded && at_x(guest.w, 1300, 2) && theirs(guest.w) == 3 && guest.b.made == 2,
          "standing: where the guest has a building of his own, or one of another player, the host's is not put inside it");
    Check(at_x(guest.w, 1200, 2), "standing: a building in the other region with the same numbers is not in the way");
    Check(!memcmp(untouched[0], mine, 0x420) && !memcmp(untouched[1], loaded, 0x420), "standing: the guest's own are not touched");
    int waits = 0;
    for (int i = 0; i < kBuilds; ++i) waits += guest.s.held[i].number && guest.s.held[i].why == 1 && !guest.b.his[i].number_here;
    Check(waits == 2, "standing: what is held back is counted, with the reason");
    g_bd = &guest.w, BdRemove(Rd<int>(mine, 0x70)), run(700);
    Check(at_x(guest.w, 1000, 2) && guest.b.made == 3, "standing: once the guest's own is gone, the host's comes");
    BYTE* const up = at_x(host.w, 1300, 1);
    up[0x3F5] = 2, run(570);
    Check(at_x(guest.w, 1300, 2) && at_x(guest.w, 1300, 2)[0x3F5] == 2 && theirs(guest.w) == 4, "standing: a new level is not held back by its own old one");

    fresh();
    add(host.w, 3, 1, 1000), add(host.w, 3, 1, 1050);
    guest.s.me = true, guest.s.my_at[0] = 1001, guest.s.my_at[1] = 200.5, guest.s.my_at[2] = 30.2;
    run(400);
    const bool spared = !at_x(guest.w, 1000, 2) && at_x(guest.w, 1050, 2);
    guest.s.my_at[0] = 1020, run(700);
    Check(spared && at_x(guest.w, 1000, 2), "standing: not on top of the guest himself: it comes when he has moved on");

    Check(SpotsMeet(SdSpot(0, 0, 1, 10), SdSpot(4, 0, 1, 10, 90)) && !SpotsMeet(SdSpot(0, 0, 1, 10), SdSpot(4, 0, 1, 10)) && !SpotsMeet(SdSpot(0, 0, 1, 10), SdSpot(12, 0, 1, 10, 90)),
          "standing: two long ones side by side do not meet, across they do, further away not");
    Check(!SpotsMeet(SdSpot(0, 0, 5, 5), SdSpot(12.5, 0, 5, 5, 0)) && !SpotsMeet(SdSpot(0, 0, 5, 5), SdSpot(9, 9, 5, 5, 45)) && SpotsMeet(SdSpot(0, 0, 5, 5), SdSpot(8, 8, 5, 5, 45)) && !SpotsMeet(SdSpot(0, 0, 5, 5), SdSpot(9.9, 0, 5, 5)),
          "standing: a corner that only comes near, or walls that touch, are no overlap");
    Check(SpotsMeet(SdSpot(0, 0, 0, 0), SdSpot(1, 0, 0, 0)) && !SpotsMeet(SdSpot(0, 0, 0, 0), SdSpot(3, 0, 0, 0)), "standing: without a box, the same spot is within a metre and a half");

    StandingSpot flat = SdSpot(0, 0, 5, 5), aslant = flat;
    const float leaning[9] = {0.8660254f, 0.5f, 0, -0.4095760f, 0.7094065f, 0.5735764f, 0.2867882f, -0.4967317f, 0.8191520f};
    flat.low[2] = aslant.low[2] = -2, flat.high[2] = aslant.high[2] = 2, memcpy(aslant.turn, leaning, 36);
    const auto meets = [&](double x, double y, double z) { return aslant.at[0] = x, aslant.at[1] = y, aslant.at[2] = z, SpotsMeet(flat, aslant); };
    Check(meets(-5, 3, -2) && !meets(-7.4, 5.4, -4.4) && !meets(-10.3, -2.7, -4.8), "standing: one that leans on a slope: apart by its own walls only, and by two edges only, is apart");

    fresh();
    Build e = {};
    e.state = 2, e.number = 20000, e.record[0] = 3, e.record[6] = 200;
    const float straight[9] = {1, 0, 0, 0, 1, 0, 0, 0, 1};
    PutD(e.record, 0x10, 5000), memcpy(e.record + 0x28, straight, 36);
    BuildIn g = {};
    g.world = g.plays = true, g.now = now;
    const auto may = [&](int at, int count) {
        const int was = Rd<int>(guest.w.m, at);
        g_standing = {}, g.now += g_echo.freq * 60;
        memcpy(guest.w.m + at, &count, 4);
        guest.b.his[0] = e;
        const bool yes = StandingMay(guest.b, guest.w.m, guest.b.his[0], g);
        return memcpy(guest.w.m + at, &was, 4), yes;
    };
    g_bd = &guest.w;
    static BYTE* many[kBuildLimit];
    static BYTE cheap[0x120];
    cheap[0x68] = 2;
    for (BYTE*& q : many) q = cheap;
    Put(guest.w.m, 0x378, reinterpret_cast<uint64_t>(many)), Put(guest.w.m, 0x388, reinterpret_cast<uint64_t>(many));
    const bool room_all = may(0x370, 2000), full_online = may(0x370, 2300), full_online2 = may(0x380, 2300);
    cheap[0x68] = 1;
    const bool full_all = may(0x370, 3450), room_own = may(0x370, 3300);
    Check(room_all && room_own && !full_online && !full_online2 && !full_all, "standing: far below the number at which the game takes a building away by itself (3486 in all, 2268 of other players), nothing more is put there");

    static BYTE crowd[1000][0x420];
    static BYTE* crowd_all[1000];
    static uint64_t crowd_names[1000];
    static Builds cb;
    static BYTE cm[0x900];
    memcpy(cm, host.w.m, sizeof(cm)), Put(cm, 0x38, reinterpret_cast<uint64_t>(crowd_names)), Put(cm, 0x48, reinterpret_cast<uint64_t>(crowd_all));
    const auto put = [&](int i, int owner, double x) {
        BYTE* o = crowd[i];
        const uint64_t name = 0x1Full << 56 | static_cast<uint64_t>(i) << 41 | 77;
        const int number = 30000 + i;
        Put(o, 0, reinterpret_cast<uint64_t>(g_bd_table)), Put(o, 0x68, name), Put(o, 0x38, 0x1234560), PutD(o, 0x130, x), memcpy(o + 0x148, straight, 36), memcpy(o + 0x70, &number, 4);
        o[0x28] = 3, o[0x30] = static_cast<BYTE>(owner), o[0x32] = 200, o[0x3F5] = 1, crowd_names[i] = name, crowd_all[i] = o;
        const int count = i + 1;
        memcpy(cm + 0x30, &count, 4);
    };
    for (int i = 0; i < 900; ++i) put(i, 2, 1000 + (i * 37 % 900));
    for (int i = 900; i < 960; ++i) put(i, 1, 1000 + (i - 900) * 150);
    g_bd = &host.w, SetGlobal(kBuildings, cm);
    StandIn(kBuildFind, reinterpret_cast<const void*>(+[](BYTE*, int number) -> BYTE* { return number >= 30000 && number < 31000 ? crowd_all[number - 30000] : nullptr; }));
    BuildIn t = {};
    t.world = t.tells = t.all = true;
    const auto crowded = [&](int looks) {
        g_standing.tells = g_standing.open = g_standing.known = true, g_standing.area = 200, g_standing.at[0] = 1000, g_standing.at[1] = g_standing.at[2] = 0;
        for (int i = 0; i < looks; ++i) now += g_echo.freq, t.now = now, BuildStep(cb, t);
    };
    const auto kept = [&](int owner) { int n = 0; for (const Build& x : cb.mine) n += x.state == 2 && x.number >= 30000 && crowd[x.number - 30000][0x30] == owner; return n; };
    g_standing = {}, crowded(3);
    int begun = 0;
    for (const Build& x : cb.mine) begun += x.state != 0;
    Check(begun == 24, "standing: also with more than there are places for, eight at a time");
    crowded(97);
    const bool filled = kept(1) == 60 && kept(2) == 512 - 60;
    double furthest = 0;
    for (const Build& x : cb.mine) if (x.state == 2 && crowd[x.number - 30000][0x30] == 2) furthest = max(furthest, Rd<double>(x.record, 0x10) - 1000);
    const int read = g_bd_reads;
    crowded(20);
    const bool calm = g_bd_reads == read && !cb.ended;
    put(960, 1, 5000), crowded(4);
    Check(filled && furthest < 460, "standing: of 960 the host's own 60 and the 452 nearest of the others are told");
    Check(calm && kept(1) == 61 && kept(2) == 451, "standing: it stays like that; a new one of the host's own takes the place of the furthest of the others");

    for (int i = 0; i < 900; ++i) crowd[i][0x30] = 1;
    crowded(100);
    const int over = g_standing.over, dropped = g_standing.dropped;
    const bool all_full = kept(1) == 512;
    for (int i = 0; i < 100; ++i) crowded(0), g_standing.at[0] = 1900, now += g_echo.freq, t.now = now, BuildStep(cb, t);
    bool last = false;
    for (const Build& x : cb.mine) last = last || (x.state == 2 && Rd<double>(x.record, 0x10) == 1899);
    Check(all_full && over == 961 - 512 && last && kept(1) == 512 && g_standing.dropped > dropped && !cb.ended, "standing: more of the host's own than 512: the nearest, and they change as the guest goes on; none counts as taken down");

    StandIn(kBuildFind, reinterpret_cast<const void*>(&BdFind));

    fresh();
    add(host.w, 3, 1, 1000), guest.s.still = true, run(300);
    const bool held = !guest.b.made && !guest.w.wrong;
    guest.s.still = false, run(60);
    Check(held && at_x(guest.w, 1000, 2), "standing: while the guest's game is paused none is begun, afterwards it comes");

    const LONG64 kept_count = g_echo.ring_count;
    const PoseRecord kept_pose = g_echo.ring[0];
    g_echo.ring_count = 1, PutD(g_echo.ring[0].transform, 0, 11), PutD(g_echo.ring[0].transform, 8, 22), PutD(g_echo.ring[0].transform, 16, 33);
    const auto step = [&](uint32_t word, bool up, bool hosts) {
        SkyIn line = {};
        BuildIn n = {};
        line.open = up, line.his = word, n.all = hosts, g_standing = {}, StandingStep(line, n);
        return g_standing.tells == hosts && g_standing.open == up && g_standing.known;
    };
    const bool sees = step(200 | kWordHere, true, true) && g_standing.area == 200 && g_standing.at[0] == 11 && g_standing.at[1] == 22 && g_standing.at[2] == 33;
    const bool blind = !step(200, true, true) && !step(200 | kWordHere | kWordMoving, true, true) && !step(kNoArea | kWordHere, true, true) && !step(200 | kWordHere, false, true);
    g_echo.ring_count = 0;
    const bool unseen = !step(200 | kWordHere, true, true);
    g_echo.ring_count = kept_count, g_echo.ring[0] = kept_pose;
    Check(sees && blind && unseen, "standing: the guest's place counts only while he is in the world, not changing region, and has been seen");

    fresh();
    for (int i = 0; i < 20; ++i) add(host.w, 3, 1, 1000 + i * 20);
    add(host.w, 3, 2, 1010), run(1);
    poison = true, run(300), poison = false;
    Check(g_standing_dead && !g_builds.dead && theirs(guest.w) == 20, "standing: a fault turns off only this part; the host's own still stand for the guest");
    g_standing_dead = 0;

    {
        fresh(), add(host.w, 3, 1, 1000), run(100);
        g_bd = &guest.w, SetGlobal(kBuildings, guest.w.m), g_standing = guest.s, g_standing.near_looked = now;
        static struct { BYTE* m; Build e; BuildIn in; volatile LONG done; } ask;
        ask.m = guest.w.m, ask.e = guest.b.his[0], ask.in = {}, ask.in.now = now, ask.done = 0;
        auto* const lock = reinterpret_cast<SRWLOCK*>(guest.w.m + 0x60);
        AcquireSRWLockExclusive(lock);
        const HANDLE looker = CreateThread(nullptr, 0, [](void*) -> DWORD { return StandingWhy(guest.b, ask.m, ask.e, ask.in), InterlockedExchange(&ask.done, 1), 0; }, nullptr, 0, nullptr);
        Sleep(100);
        const bool held_up = !ask.done;
        ReleaseSRWLockExclusive(lock);
        const bool ends = looker && WaitForSingleObject(looker, 5000) == WAIT_OBJECT_0;
        if (looker) CloseHandle(looker);
        Check(held_up && ends && ask.done, "standing: the game's lists are read only while the game does not change them");
    }
    {
        static Builds builds_was;
        const Standing was = g_standing;
        const bool title = g_echo.on_title;
        builds_was = g_builds;
        g_builds.gone[0] = {700, 0, 0}, g_builds.his[0].number_here = 701, g_builds.his[0].stood = true, g_standing.lefts = 3;
        g_echo.on_title = false, StandingStep(SkyIn{}, BuildIn{});
        const bool stays_noted = g_builds.gone[0].number == 700 && g_builds.his[0].number_here == 701 && g_standing.lefts == 3;
        g_echo.on_title = true, StandingStep(SkyIn{}, BuildIn{});
        Check(stays_noted && !g_builds.gone[0].number && !g_builds.his[0].number_here && !g_builds.his[0].stood && !g_standing.lefts, "standing: on the title everything of his is forgotten, so joining again and again never fills a list");
        g_echo.on_title = title, g_builds = builds_was, g_standing = was;
    }

    {
        const bool title = g_echo.on_title;
        g_guard.manager = Global(kBuildings), g_guard.given = 0, g_guard.numbers = 0, GuardToo(700);
        g_echo.on_title = true, GuardStep(false);
        Check(!g_guard.numbers, "standing: on the title the save guard forgets its numbers too");
        g_echo.on_title = title, g_guard.numbers = 0, g_guard.manager = nullptr;
    }

    const bool guard_was = g_guard.on;
    g_guard.on = false;
    fresh();
    add(host.w, 3, 1, 1000), drops = true, run(200);
    g_bd = &guest.w, SetGlobal(kBuildings, guest.w.m), g_standing = guest.s;
    const int first = HideHisBuilds(guest.b, true);
    run(4000);
    g_bd = &guest.w, SetGlobal(kBuildings, guest.w.m), g_standing = guest.s;
    Check(first == 1 && !HideHisBuilds(guest.b, true) && guest.s.never == 1, "standing: one that the game threw away without a word does not hold up the save for ever");
    fresh(), run(1);
    for (BuildGone& x : guest.b.gone) x = {1, now + 1000 * g_echo.freq, 0};
    add(host.w, 3, 1, 1000), run(300);
    BYTE* const stays = at_x(guest.w, 1000, 2);
    he_leaves();
    g_bd = &guest.w, SetGlobal(kBuildings, guest.w.m), g_standing = guest.s;
    HideHisBuilds(guest.b, true);
    const bool marked = stays && stays[0x3CC] == 1;
    HideHisBuilds(guest.b, false);
    const bool cleared = stays && !stays[0x3CC];
    {
        static Builds builds_was;
        builds_was = g_builds, g_builds = guest.b;
        g_guard.numbers = 0, g_guard.manager = guest.w.m, g_guard.given = 0;
        GuardNumbers();
        bool told_guard = false;
        for (int i = 0; stays && i < g_guard.numbers; ++i) told_guard = told_guard || g_guard.number[i].number == Rd<int>(stays, 0x70);
        Check(told_guard, "standing: one that would not go is one the save guard knows");
        g_builds = builds_was, g_guard.numbers = 0, g_guard.manager = nullptr;
    }
    Check(marked && cleared && guest.b.stuck == 1, "standing: one for which there was no room in the list of those to go is still kept out of the save");
    run(1300);
    Check(!at_x(guest.w, 1000, 2), "standing: and it goes in the end");
    fresh();
    add(host.w, 3, 1, 1000), run(58), busy = false;
    for (int i = 0; i < 60 && !guest.b.made; ++i) run(1);
    he_leaves(), run(700), busy = true, run(3);
    BYTE* const late = at_x(guest.w, 1000, 2);
    g_bd = &guest.w, SetGlobal(kBuildings, guest.w.m), g_standing = guest.s;
    HideHisBuilds(guest.b, true);
    const bool late_marked = late && late[0x3CC];
    HideHisBuilds(guest.b, false);
    run(1300);
    g_guard.on = guard_was;
    Check(late_marked && !at_x(guest.w, 1000, 2), "standing: one that comes in long after he has left is kept out of the save and goes");

    g_standing = {};
    for (int i = 0; i < 6; ++i) PutBack(img + stands[i], keep[i], 14);
    for (int i = 0; i < 3; ++i) SetGlobal(locks[i].at, Rd<void*>(kept_locks[i], 0));
    SetGlobal(kBuildings, Rd<void*>(kept_manager, 0));
}
