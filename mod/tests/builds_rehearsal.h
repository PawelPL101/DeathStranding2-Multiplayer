#pragma once

static void* g_wr_table[0x60];
static BYTE g_wr_info[0x400], g_wr_thing[0x800];
static void* g_wr_info_table[0x20];
static BdWorld* g_wr_guest = nullptr;
static int g_wr_finished[2], g_wr_loud = 0, g_wr_lost[2], g_wr_odd = 0;
static void WrRecord(BYTE* o, BYTE* r, void* pictures) { BdRecord(o, r, pictures), memcpy(r + 0x68, o + 0x218, 4), memcpy(r + 0x84, o + 0x280, 24); }
static bool WrYes(void*) { return true; }
static void* WrType(void*) { return g_img + 0x449C180; }
static void WrFinish(BYTE*, BYTE first, BYTE second, BYTE silent) { ++g_wr_finished[g_bd == g_wr_guest], g_wr_odd += first != 0 || second != 1 || silent > 1; }
static void WrCelebrate(BYTE*, int) { ++g_wr_loud; }
static void WrLose(BYTE* o, float change, BYTE reason) {
    ++g_wr_lost[g_bd == g_wr_guest];
    const float left = Rd<float>(o, 0x218) + change, now = left > 1 ? left : 1;
    g_wr_odd += reason < 1 || reason > 5;
    memcpy(o + 0x218, &now, 4);
}
static int g_wr_told = 0;
static void WrTell(BYTE*, BYTE*, BYTE* message, uint64_t) { ++g_wr_told, g_wr_odd += Rd<uint32_t>(message, 0x10) != 0x2CEEB92D && Rd<uint32_t>(message, 0x10) != 0x1D11460B; }
static void WrDown(BYTE* o, BYTE, BYTE, BYTE) { BdRemove(Rd<int>(o, 0x70)); }
static int g_wr_goes = 0, g_wr_says = 0, g_wr_how = 0;
static void WrGoes(BYTE*, BYTE reason, BYTE animation, BYTE log) { ++g_wr_goes, g_wr_says += log, g_wr_how = reason * 10 + animation; }
static BYTE* WrNeeds(void*, int level, BYTE, BYTE) {
    static BYTE list[2][16], need[2][0x20];
    const int one = 1;
    for (int i = 0; i < 2; ++i) {
        const uint16_t which = static_cast<uint16_t>(i);
        const int much = i ? 200 : 100;
        memcpy(list[i] + 8, &which, 2), memcpy(list[i] + 12, &much, 4), memcpy(need[i] + 0x10, &one, 4), Put(need[i], 0x18, reinterpret_cast<uint64_t>(list[i]));
    }
    return need[level ? 1 : 0];
}
static float WrLife(const BYTE* o) { return Rd<float>(o, 0x218); }
static void WrDress(BdWorld& w) {
    static BYTE* infos[256];
    for (auto& i : infos) i = g_wr_info;
    Put(w.m, 0x58, reinterpret_cast<uint64_t>(infos));
    for (int i = 0; i < w.count; ++i) {
        BYTE* const o = w.object[i];
        if (Rd<uint64_t>(o, 0x38) == 0x1234560) Put(o, 0x38, reinterpret_cast<uint64_t>(g_wr_thing + 0x100));
        if (Rd<void*>(o, 0xA0)) continue;
        const float life = o[0x30] == 1 ? 1500.f : 700.f;
        const int in[6] = {o[0x30] == 1 ? 100 : 0, 0, 0, 0, 0, 0};
        Put(o, 0, reinterpret_cast<uint64_t>(g_wr_table)), Put(o, 0xA0, reinterpret_cast<uint64_t>(g_wr_info)), memcpy(o + 0x218, &life, 4), memcpy(o + 0x280, in, 24);
        InitializeCriticalSection(reinterpret_cast<CRITICAL_SECTION*>(o + 0x388));
    }
}

static void BuildsRehearsal(BYTE* img) {
    Check(g_wears.on, "wear: the game's code is as it was read");
    {
        static NearPage page;
        Detour keep[3] = {g_wears.wear, g_wears.remove, g_wears.gone};
        bool off = page.Allocate(img, 0x1000);
        g_wears.wear.Disable(), g_wears.remove.Disable(), g_wears.gone.Disable();
        PrepareWear(page), off = off && g_wears.on;
        for (uint32_t at : {0x128A5F5u, 0x127F5F8u, 0x127EE79u, 0x127F0D3u, 0x128D053u, 0x128D0AAu, 0x128DA66u, 0x128DFA7u, 0x128E004u, 0x128A3B4u, 0x127FD18u, 0x127FBC8u}) {
            DWORD old;
            VirtualProtect(img + at, 1, PAGE_EXECUTE_READWRITE, &old), img[at] ^= 1;
            page.used = 0, PrepareWear(page), off = off && !g_wears.on;
            img[at] ^= 1, VirtualProtect(img + at, 1, old, &old);
        }
        g_wears.wear = keep[0], g_wears.remove = keep[1], g_wears.gone = keep[2], g_wears.on = true, OpenWear();
        Check(off && g_wears.on, "wear: one byte that differs, and only this part stays off");
    }

    const uint32_t stands[] = {0xA19D0, 0xA2E20, kBuildFind, kBuildRemove, kBuildDrop, 0x2206B30, 0x1291D00, kTell};
    const void* const with[] = {reinterpret_cast<const void*>(&BdRoom), reinterpret_cast<const void*>(&BdGrow), reinterpret_cast<const void*>(&BdFind), reinterpret_cast<const void*>(&BdRemove),
                                reinterpret_cast<const void*>(&BdDrop), reinterpret_cast<const void*>(&BdListOf), reinterpret_cast<const void*>(&WrNeeds), reinterpret_cast<const void*>(&WrTell)};
    BYTE keep[8][14];
    for (int i = 0; i < 8; ++i) memcpy(keep[i], img + stands[i], 14), StandIn(stands[i], with[i]);
    const struct { uint32_t at; const void* fn; } locks[] = {
        {0x2C173C0, reinterpret_cast<const void*>(&TryAcquireSRWLockExclusive)}, {0x2C173E8, reinterpret_cast<const void*>(&AcquireSRWLockExclusive)}, {0x2C173F0, reinterpret_cast<const void*>(&ReleaseSRWLockExclusive)},
        {0x2C17418, reinterpret_cast<const void*>(&TryAcquireSRWLockShared)},    {0x2C173D8, reinterpret_cast<const void*>(&AcquireSRWLockShared)},    {0x2C173E0, reinterpret_cast<const void*>(&ReleaseSRWLockShared)},
        {0x2C17410, reinterpret_cast<const void*>(&TryEnterCriticalSection)},    {0x2C173F8, reinterpret_cast<const void*>(&EnterCriticalSection)},    {0x2C173A8, reinterpret_cast<const void*>(&LeaveCriticalSection)}};
    BYTE kept_locks[9][8], kept_manager[8];
    memcpy(kept_manager, img + kBuildings, 8);
    for (int i = 0; i < 9; ++i) memcpy(kept_locks[i], img + locks[i].at, 8), SetGlobal(locks[i].at, locks[i].fn);
    void* const kept_original[2] = {g_wears.wear.call_original, g_wears.remove.call_original};
    g_wears.wear.call_original = reinterpret_cast<void*>(&WrLose), g_wears.remove.call_original = reinterpret_cast<void*>(&WrDown);

    static BdWorld host, guest;
    static Builds hb;
    static Wears hw;
    Builds& gb = g_builds;
    Wears& gw = g_wears;
    static Tables out[2], in[2];
    static Courier way[2], back[2];
    g_bd_used = 0, g_wr_guest = &guest;
    BdFresh(host, 40), BdFresh(guest, 900);
    const int two = 2;
    memcpy(g_bd_kind_more + 0x2C, &two, 4);
    static void* settings[1] = {reinterpret_cast<void*>(&WrType)};
    Put(g_bd_kind_more, 0, reinterpret_cast<uint64_t>(settings));
    const float most[3] = {1000, 2000, 3000};
    memcpy(g_wr_info + 0x1F4, most, 12), Put(g_wr_info, 0, reinterpret_cast<uint64_t>(g_wr_info_table)), g_wr_info_table[0x68 / 8] = reinterpret_cast<void*>(&WrYes);
    g_wr_table[0x68 / 8] = img + 0x128A3B0, g_wr_table[0xA0 / 8] = img + 0x127FBC0, g_wr_table[0xD8 / 8] = img + 0x127FD10;
    g_wr_table[0x118 / 8] = reinterpret_cast<void*>(&WrRecord), g_wr_table[0x238 / 8] = reinterpret_cast<void*>(&WrCelebrate), g_wr_table[0x240 / 8] = reinterpret_cast<void*>(&WrFinish);
    LONG64 now = 9000 * g_echo.freq;
    bool open = true, sound = true, server = true;
    float weather = 0;
    static BYTE empty[8];
    const auto wire = [&](Tables& t, Build* b, Builds* bw, BuildWear* w, Wears* ww) {
        for (int k = 0; k < 16; ++k) t.table[k].first = empty, t.table[k].stride = 8, t.table[k].slots = 1, t.table[k].live = [](const Table&, const BYTE*, int, uint64_t* key) { return *key = 0, false; };
        t.tables = 16, SetBuildTableAt(&t, b, bw), SetWearTableAt(&t, w, ww);
        return OpenTables(&t);
    };
    bool lists = wire(out[0], hb.mine, &hb, hw.mine, &hw);
    lists = wire(in[0], gb.his, &gb, gw.his, &gw) && lists, lists = wire(out[1], gb.mine, &gb, gw.mine, &gw) && lists, lists = wire(in[1], hb.his, &hb, hw.his, &hw) && lists;
    Check(lists && in[0].tables == 24, "wear: the list has its number, and the numbers before it that nobody uses do not stop the others");
    for (int i = 0; i < 2; ++i) OpenCourier(&way[i]), OpenCourier(&back[i]);
    const auto lose = [&](BYTE* o, float change, BYTE reason) { reinterpret_cast<void (*)(BYTE*, float, BYTE)>(img + kWearLose)(o, change, reason); };
    const auto at_home = [&](BdWorld& w) { g_bd = &w, SetGlobal(kBuildings, w.m); };
    const auto one = [&](BdWorld& w, Builds& b, Wears& s, bool tells_all) {
        at_home(w);
        BuildIn n = {};
        n.world = true, n.tells = true, n.all = tells_all, n.plays = open, n.now = now;
        BuildStep(b, n);
        WearStep(s, b, n);
        for (int i = 0; i < Rd<int>(w.m, 0x370); ++i) {
            const BYTE* const d = w.queue[i];
            server = server && d[0x68] == 2 && !d[0x95] && d[0xA5] == 1 && !Rd<int>(Rd<const BYTE*>(d, 0xF0) - 8, 0);
        }
        BdGame(w), WrDress(w);
        for (int i = 0; i < w.count && weather != 0; ++i)
            if (w.all[i] && (&w == &guest || w.all[i][0x30] == 1)) lose(w.all[i], weather, 1);
    };
    const auto run = [&](int steps) {
        for (int s = 0; s < steps; ++s) {
            now += g_echo.freq / 60;
            one(host, hb, hw, true), one(guest, gb, gw, false);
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
    const auto at_x = [](BdWorld& w, double x, int owner) -> BYTE* {
        for (int i = 0; i < w.count; ++i) if (w.all[i] && w.all[i][0x30] == owner && fabs(Rd<double>(w.all[i], 0x130) - x) < 0.001) return w.all[i];
        return nullptr;
    };
    const auto alike = [&](const BYTE* a, const BYTE* b, float by) { return a && b && fabsf(WrLife(a) - WrLife(b)) <= by && a[0x3F5] == b[0x3F5] && !memcmp(a + 0x280, b + 0x280, 24); };
    const auto put_in = [&](BYTE* o, int which, int much) {
        int amount[6] = {};
        amount[which] = much;
        reinterpret_cast<void (*)(BYTE*, const int*, BYTE)>(img + kWearGive)(o, amount, 1);
        const int level = reinterpret_cast<int (*)(BYTE*)>(img + 0x128DBD0)(o);
        if (level != o[0x3F5]) o[0x3F5] = static_cast<BYTE>(level), WrCelebrate(o, level);
    };
    const auto repair = [&](BYTE* o, float by) { reinterpret_cast<void (*)(BYTE*, float)>(img + kWearRepair)(o, by); };

    for (int i = 0; i < 3; ++i) BdAdd(host, 3 + i % 2, 1, BdNumber(host), 1000 + i * 10);
    WrDress(host), run(20);
    const int hers = BdNumber(guest);
    BdAdd(guest, 6, 1, hers, 1300), WrDress(guest), run(300);
    BYTE *h = at_x(host, 1000, 1), *g = at_x(guest, 1000, 2);
    bool same = sound && alike(at_x(guest, 1300, 1), at_x(host, 1300, 2), 0.01f);
    for (int i = 0; i < 3; ++i) same = same && alike(at_x(host, 1000 + i * 10, 1), at_x(guest, 1000 + i * 10, 2), 0.01f);
    if (!same) printf("  wear: %d %d made, set %d filled %d refused %ld, %g %g, dead %ld\n", gb.made, hb.made, gw.set, gw.filled, gw.refused, h ? WrLife(h) : -1, g ? WrLife(g) : -1, g_wears.dead);
    Check(same && WrLife(h) == 1500, "wear: a copy has the strength and the materials of the real one, both ways, over a line that loses one packet in four");
    Check(server, "wear: what makes a copy asks for no upload, says it was given to the server already, and has no name there");
    if (!h || !g) return;
    const LONG kept = gw.no_weather;
    const int lost = g_wr_lost[1];
    weather = -0.25f, run(400), weather = 0;
    const float worn = WrLife(h);
    run(400);
    Check(fabsf(worn - 1400) < 0.5f && alike(h, g, 0.01f), "wear: rain wears the building on the PC of who built it, and the copy follows");
    Check(gw.no_weather - kept == 3 * 400 && g_wr_lost[1] - lost == 400 && !gw.asked && !hw.hit, "wear: the rain at the other PC does nothing to the copies, only to what stands there of its own");
    const int sets_before = gw.set;
    const float dry = WrLife(h);
    bool near_enough = true;
    weather = -0.01f;
    for (int i = 0; i < 50; ++i) run(60), near_enough = near_enough && fabsf(WrLife(h) - WrLife(g)) < 22.5f;
    weather = 0;
    const int sets_rain = gw.set - sets_before;
    run(400);
    printf("  wear: %.1f lost in 50 s, strength of the three copies set %d times\n", dry - WrLife(h), sets_rain);
    Check(near_enough && sets_rain >= 3 && sets_rain <= 6 && alike(h, g, 0.01f), "wear: in steady rain a copy is set only when a hundredth is lost, and to the exact strength when the rain is over");
    const int sets_calm = gw.set;
    run(1200);
    Check(gw.set == sets_calm, "wear: nothing changes: no copy is touched");
    const float whole = WrLife(h), few = 5, none = 0;
    memcpy(h + 0x218, &few, 4), run(200), memcpy(h + 0x218, &none, 4);
    int until = 0;
    while (until < 90 && WrLife(g) != 0) run(1), ++until;
    const bool broken = WrLife(g) == 0;
    memcpy(h + 0x218, &whole, 4), run(200);
    Check(broken && alike(h, g, 0.01f), "wear: nothing left of it is told at once, however little it was before");
    {
        at_home(host), repair(h, worn - WrLife(h)), run(200);
        BYTE *const h5 = at_x(host, 1010, 1), *const h6 = at_x(host, 1020, 1);
        at_home(host), repair(h5, worn - WrLife(h5)), repair(h6, worn - WrLife(h6)), run(200);
    }
    at_home(guest), repair(g, 300), run(200);
    Check(fabsf(WrLife(h) - worn - 300) < 0.01f && alike(h, g, 0.01f) && hw.repaired == 1, "wear: he repairs the copy: the real one has as much more, once, and both are the same");
    at_home(guest), lose(g, -200, 5), run(200);
    Check(fabsf(WrLife(h) - worn - 100) < 0.01f && alike(h, g, 0.01f) && hw.hit == 1, "wear: he hits the copy: the real one has as much less, once");
    const float before = WrLife(g);
    at_home(guest), repair(g, 50);
    float least = 1e9f;
    for (int i = 0; i < 90; ++i) run(1), least = WrLife(g) < least ? WrLife(g) : least;
    Check(least >= before + 49.9f, "wear: while it is on its way there the copy does not fall back");
    at_home(guest), repair(g, 5000), at_home(host), lose(h, -100, 5), run(300);
    Check(WrLife(h) <= 2000 && WrLife(h) >= 1900 && alike(h, g, 0.01f), "wear: more than it can have: both stay at what it can have, and the same");
    const int made = gb.made, finished = g_wr_finished[0], loud = g_wr_loud, number = Rd<int>(g, 0x70);
    at_home(guest), put_in(g, 1, 150), run(200);
    Check(Rd<int>(h, 0x284) == 150 && h[0x3F5] == 1 && alike(h, g, 0.01f), "wear: he puts materials into the copy: they are in the real one, once; it is not enough for a level");
    at_home(guest), put_in(g, 1, 50);
    const bool his_way = g[0x3F5] == 2;
    run(200);
    Check(his_way && Rd<int>(h, 0x284) == 200 && h[0x3F5] == 2 && alike(h, g, 0.01f) && g_wr_finished[0] == finished + 1 && g_wr_loud == loud + 1 && !g_wr_odd,
          "wear: the rest: the real one gets its new level, quietly on the PC of who did nothing");
    BYTE *h2 = at_x(host, 1010, 1), *g2 = at_x(guest, 1010, 2);
    at_home(host), put_in(h2, 1, 200), repair(h2, 900), run(600);
    Check(h2[0x3F5] == 2 && WrLife(h2) > 2000 && alike(h2, g2, 0.01f) && at_x(guest, 1000, 2) == g && at_x(guest, 1010, 2) == g2 && Rd<int>(g, 0x70) == number && gb.made == made && !gb.relevelled,
          "wear: who built it raises it: the copy gets the level where it stands, it is not taken away and made anew");
    BYTE *h3 = at_x(host, 1020, 1), *g3 = at_x(guest, 1020, 2);
    at_home(host), put_in(h3, 1, 120), at_home(guest), put_in(g3, 1, 90), repair(g3, 40), run(300);
    Check(Rd<int>(h3, 0x284) == 210 && h3[0x3F5] == 2 && alike(h3, g3, 0.01f), "wear: both put something in at the same moment: both amounts are in, on both PCs");
    BYTE *hh = at_x(host, 1300, 2), *hg = at_x(guest, 1300, 1);
    at_home(host), put_in(hh, 1, 30), repair(hh, 25), run(300);
    Check(Rd<int>(hg, 0x284) == 30 && alike(hh, hg, 0.01f), "wear: the same the other way round, for what the one who joined has built");
    const auto down = [&](BYTE* o, BYTE reason) { reinterpret_cast<void (*)(BYTE*, BYTE, BYTE, BYTE)>(img + kWearRemove)(o, reason, 1, 1); };
    at_home(guest), down(g, 1), run(600);
    Check(at_x(guest, 1000, 2) == g && at_x(host, 1000, 1) == h && gw.not_taken == 1, "wear: the other player cannot take it down: it stands on both PCs");
    at_home(guest), down(g3, 6);
    const bool gone = !at_x(guest, 1020, 2);
    run(300);
    g3 = at_x(guest, 1020, 2);
    Check(gone && g3 && alike(h3, g3, 0.01f) && gb.lost == 1 && at_x(host, 1020, 1), "wear: a copy that is destroyed there although the real one stands is made again, with strength, materials and level");
    at_home(host), down(h2, 1), run(600);
    Check(!at_x(host, 1010, 1) && !at_x(guest, 1010, 2) && gw.not_taken == 1 && !gb.stuck, "wear: who built it takes it down: it goes on both PCs");
    BYTE* const net = BdAdd(guest, 3, 2, BdNumber(guest), 8000);
    WrDress(guest), memset(net + 0x58, 0x5A, 16), Put(net, 0x38, reinterpret_cast<uint64_t>(g_wr_thing + 0x100));
    const int others = g_wr_lost[1];
    at_home(guest), lose(net, -1, 1), down(net, 1);
    Check(g_wr_lost[1] == others + 1 && !at_x(guest, 8000, 2), "wear: a building from the internet wears and is taken down as always");
    const float quiet = WrLife(h);
    at_home(guest), repair(g, -300), run(200);
    const float lower = WrLife(h);
    open = false, run(30), at_home(guest), repair(g, 120), run(90), open = true, run(200);
    Check(fabsf(quiet - 300 - lower) < 0.01f && fabsf(WrLife(h) - lower - 120) < 0.01f && alike(h, g, 0.01f), "wear: what he does to a copy while the line is silent for a moment is done to the real one afterwards, once");
    const float then = WrLife(h);
    const int have = Rd<int>(h, 0x284);
    for (int i = 0; i < 2; ++i) ForgetTables(&in[i], true), ForgetTables(&out[i], false), ForgetCourier(&way[i]), ForgetCourier(&back[i]);
    open = false, run(600);
    const bool alone = !at_x(guest, 1000, 2) && !at_x(host, 1300, 2);
    memset(static_cast<void*>(hw.done), 0, sizeof(hw.done));
    open = true, run(600);
    g = at_x(guest, 1000, 2);
    Check(alone && g && alike(h, g, 0.01f) && WrLife(h) == then && Rd<int>(h, 0x284) == have, "wear: he goes and comes back: his copies are as the real ones, and what he did before is not done again");
    at_home(host), h[0x3F5] = 1, run(900);
    g = at_x(guest, 1000, 2);
    Check(g && g[0x3F5] == 1 && gb.relevelled >= 1 && gb.relevelled <= kBuildAgain, "wear: a level that the materials do not give: the copy is made again with it, and not for ever");
    void* const plain = g_wr_table[0xD8 / 8];
    at_home(host), g_wr_table[0xD8 / 8] = img + 0x1302770;
    const bool other = !BuildAt(host.m, Rd<int>(h, 0x70));
    g_wr_table[0xD8 / 8] = plain, h[0x3CC] = 1;
    const bool leaving = !BuildAt(host.m, Rd<int>(h, 0x70));
    h[0x3CC] = 0, Put(h, 0x38, 0);
    const bool away = !BuildAt(host.m, Rd<int>(h, 0x70));
    Put(h, 0x38, reinterpret_cast<uint64_t>(g_wr_thing + 0x100));
    Check(other && leaving && away && BuildAt(host.m, Rd<int>(h, 0x70)) == h, "wear: a kind with its strength elsewhere, one on its way out and one that is not in the world are left alone");
    {
        void* const original = gw.gone.call_original;
        gw.gone.call_original = reinterpret_cast<void*>(&WrGoes);
        const auto goes = [&](BYTE* o) {
            g_wr_goes = g_wr_says = g_wr_how = 0;
            reinterpret_cast<void (*)(BYTE*, BYTE, BYTE, BYTE)>(img + kWearGone)(o, 1, 1, 1);
            return g_wr_goes == 1 && g_wr_how == 11 ? g_wr_says : -1;
        };
        at_home(guest);
        const int named = Rd<int>(g, 0x70), stands_there = goes(g);
        BuildGone& free = gb.gone[kBuildsGone - 1];
        const BuildGone was = free;
        free = {named, 0, 0};
        const int not_yet = goes(g);
        free.tries = 1;
        const int by_the_mod = goes(g), another = goes(at_x(guest, 1020, 2) ? at_x(guest, 1020, 2) : h);
        free = was;
        const int lefts = g_standing.lefts, first = g_standing.left[0];
        g_standing.lefts = 1, g_standing.left[0] = named;
        const int late = goes(g);
        g_standing.lefts = lefts, g_standing.left[0] = first;
        gw.gone.call_original = original;
        Check(!by_the_mod && !late && gw.unsaid == 2, "wear: a copy that the mod takes away goes without a word on his screen, also one that went late");
        Check(stands_there == 1 && not_yet == 1 && another == 1, "wear: one that a player takes down is still said, and every other building goes as always");
    }
    BuildWear e = {};
    e.number = 20000, e.run = 7, e.life = 500, e.level = 1, e.given[0] = 5;
    const bool good = GoodWear(e, false) && GoodWear(e, true);
    int through = 0;
    const auto bad = [&](bool copy, auto change) { BuildWear x = e; change(x), through += GoodWear(x, copy); };
    bad(false, [](BuildWear& x) { x.number = 5; }), bad(false, [](BuildWear& x) { x.life = NAN; }), bad(false, [](BuildWear& x) { x.life = -1; }), bad(false, [](BuildWear& x) { x.life = 1e8f; });
    bad(false, [](BuildWear& x) { x.done = INFINITY; }), bad(false, [](BuildWear& x) { x.level = 10; }), bad(false, [](BuildWear& x) { x.level = -1; }), bad(true, [](BuildWear& x) { x.run = 0; });
    bad(true, [](BuildWear& x) { x.life = NAN; }), bad(true, [](BuildWear& x) { x.given[5] = -1; }), bad(false, [](BuildWear& x) { x.taken[3] = kMostMaterial + 1; }), bad(true, [](BuildWear& x) { x.given[0] = 0x7FFFFFFF; });
    Check(good && !through, "wear: a number, strength, level or amount that makes no sense is refused");
    BuildIn n = {};
    n.tells = n.plays = true, n.now = now;
    const float is = WrLife(h);
    const int sets = gw.set + hw.set;
    at_home(guest), repair(g, 10);
    for (int i = 0; i < 60; ++i) n.now += g_echo.freq / 60, WearStep(gw, gb, n);
    if (guest.wrong || host.wrong || g_wr_odd || gw.refused || hw.refused || gw.dead || gw.hook_dead) printf("  wear: wrong %d %d, odd %d, refused %ld %ld, dead %ld %ld\n", guest.wrong, host.wrong, g_wr_odd, gw.refused, hw.refused, gw.dead, gw.hook_dead);
    Check(gw.set + hw.set == sets && WrLife(h) == is && !guest.wrong && !host.wrong && !g_wr_odd && !gw.dead && !gw.hook_dead && !gw.refused && !hw.refused, "wear: outside the world nothing is touched, and nothing went wrong on the way");

    for (int i = 0; i < 8; ++i) PutBack(img + stands[i], keep[i], 14);
    for (int i = 0; i < 9; ++i) SetGlobal(locks[i].at, Rd<void*>(kept_locks[i], 0));
    SetGlobal(kBuildings, Rd<void*>(kept_manager, 0));
    g_wears.wear.call_original = kept_original[0], g_wears.remove.call_original = kept_original[1];
    for (Build& b : gb.mine) b = {};
    for (Build& b : gb.his) b = {};
    for (BuildGone& b : gb.gone) b = {};
    for (BuildWear& b : gw.mine) b = {};
    for (BuildWear& b : gw.his) b = {};
    gb.manager = nullptr;
}
