#pragma once

constexpr int kRdMost = 16;
struct RdWorld {
    alignas(16) BYTE m[0x900];
    BYTE* all[kRdMost];
    BYTE* info_of[kRdMost];
    uint64_t names[kRdMost];
    alignas(16) BYTE object[kRdMost][0x480];
    alignas(16) BYTE info[kRdMost][0x400], part[kRdMost][0x200], state[kRdMost][0x80], others[kRdMost][0x80], list[kRdMost][0x28 * 8];
    alignas(16) BYTE thing[0x400];
    int count, milestones, finished, loud, odd;
    bool asleep, refuses;
};
static RdWorld* g_rd = nullptr;
static void* g_rd_table[0x60];
static void* g_rd_way[8];
static BYTE g_rd_terminal[0x20], g_rd_config[0x400], g_rd_kind[0x100], g_rd_kind_more[0x900];
static bool g_rd_open = false;
static BYTE* RdNeeds(void*, int level, BYTE, BYTE) {
    static BYTE list[3][32], need[3][0x20];
    const int much[3][2] = {{0, 0}, {200, 125}, {300, 0}}, count[3] = {0, 2, 1};
    const uint16_t which[3][2] = {{0, 0}, {1, 2}, {3, 0}};
    for (int i = 0; i < 3; ++i) {
        for (int k = 0; k < 2; ++k) memcpy(list[i] + k * 16 + 8, &which[i][k], 2), memcpy(list[i] + k * 16 + 12, &much[i][k], 4);
        memcpy(need[i] + 0x10, &count[i], 4), Put(need[i], 0x18, reinterpret_cast<uint64_t>(list[i]));
    }
    return need[level < 0 || level > 2 ? 0 : level];
}
static void RdTell(BYTE*, BYTE*, BYTE* message, uint64_t) {
    const uint32_t what = Rd<uint32_t>(message, 0x10);
    g_rd->milestones += what == 0x1D11460B;
    if (what != 0x6EDB3951) return;
    for (int i = 0; i < g_rd->count; ++i) reinterpret_cast<void (*)(BYTE*, BYTE)>(g_img + 0x128DFA0)(g_rd->object[i], 1);
}
static void RdNames(BYTE*, uint64_t, BYTE, int) {}
static BYTE* RdOpen() { return g_rd_open ? g_rd_terminal : nullptr; }
static void* RdSome(void*, BYTE) { return g_rd_terminal; }
static bool RdYes(void*) { return true; }
static void RdFinish(BYTE* o, BYTE, BYTE, BYTE) { ++g_rd->finished, g_rd->odd += o[0x3F5] < 1; }
static void RdLoad(RdWorld& w, int i) {
    BYTE *const o = w.object[i], *const c = w.part[i];
    memset(c, 0, 0x200);
    const int room = 8;
    Put(c, 0x48, reinterpret_cast<uint64_t>(w.thing)), Put(c, 0x50, reinterpret_cast<uint64_t>(o)), Put(c, 0x58, reinterpret_cast<uint64_t>(w.state[i]));
    memcpy(c + 0x104, &room, 4), Put(c, 0x108, reinterpret_cast<uint64_t>(w.list[i]));
    Put(o, o[0x28] == 0xD ? 0x428 : 0x430, reinterpret_cast<uint64_t>(c)), Put(o, 0x38, reinterpret_cast<uint64_t>(w.thing));
}
static BYTE* RdAdd(RdWorld& w, int kind, int number, int level) {
    const int i = w.count++;
    BYTE *const o = w.object[i], *const f = w.info[i];
    memset(o, 0, sizeof(w.object[0]));
    const uint64_t name = 0x1Full << 56 | static_cast<uint64_t>(i) << 41 | 77;
    Put(o, 0, reinterpret_cast<uint64_t>(g_rd_table)), Put(o, 0x68, name), memcpy(o + 0x70, &number, 4), Put(o, 0xA0, reinterpret_cast<uint64_t>(f));
    o[0x28] = static_cast<BYTE>(kind), o[0x29] = 0xE, o[0x34] = 3, o[0x3F5] = static_cast<BYTE>(level);
    Put(f, 0, reinterpret_cast<uint64_t>(g_rd_table)), f[0x164] = static_cast<BYTE>(kind), f[0x165] = 0xE, Put(o, 0x258, i == 2 || i == 10 ? 0 : reinterpret_cast<uint64_t>(g_rd_terminal)), Put(o, 0x1F8, reinterpret_cast<uint64_t>(w.others[i]));
    Put(o, kind == 0xD ? 0x420 : 0x428, reinterpret_cast<uint64_t>(g_rd_way));
    InitializeCriticalSection(reinterpret_cast<CRITICAL_SECTION*>(o + 0x388));
    w.names[i] = name, w.all[i] = o, w.info_of[i] = f;
    memcpy(w.m + 0x30, &w.count, 4);
    RdLoad(w, i);
    memcpy(f + 0x1E0, &level, 4);
    return o;
}
static void RdFresh(RdWorld& w) {
    memset(static_cast<void*>(&w), 0, sizeof(w));
    Put(w.m, 0x28, reinterpret_cast<uint64_t>(g_rd_config)), Put(w.m, 0x38, reinterpret_cast<uint64_t>(w.names)), Put(w.m, 0x48, reinterpret_cast<uint64_t>(w.all)), Put(w.m, 0x58, reinterpret_cast<uint64_t>(w.info_of));
}
static void RdUse(RdWorld& w) { g_rd = &w, SetGlobal(kBuildings, w.m); }
static void RdGame(RdWorld& w) {
    for (int i = 0; i < w.count; ++i) {
        BYTE *const o = w.object[i], *const c = Rd<BYTE*>(o, o[0x28] == 0xD ? 0x428 : 0x430);
        const int level = o[0x3F5];
        memcpy(w.info[i] + 0x1E0, &level, 4), w.info[i][0x183] = o[0x3B7];
        if (!c || w.asleep) continue;
        for (int n = 0; n < Rd<int>(c, 0x100); ++n) {
            const BYTE* const e = w.list[i] + n * 0x28;
            w.odd += Rd<int>(e, 0x20) != 0 || Rd<int64_t>(e, 0) < 0xB36168B6A58000;
            for (int k = 0; k < 6; ++k) *reinterpret_cast<int*>(c + 0xC4 + k * 4) += w.refuses ? 0 : Rd<int>(e, 8 + static_cast<size_t>(k) * 4);
        }
        memset(c + 0x100, 0, 4);
        reinterpret_cast<BYTE (*)(BYTE*)>(g_img + 0x1355960)(c);
    }
}

static void RoadsRehearsal(BYTE* img) {
    Check(g_roads.on, "roads: the game's code is as it was read");
    {
        bool off = true;
        for (uint32_t at : {0x1305637u, 0x13055D9u, 0x1305603u, 0x1353C80u, 0x1353CC2u, 0x1353E16u, 0x13559B0u, 0x1355549u, 0x1355557u, 0x1290E87u, 0x135516Fu, 0x13551D6u, 0x128DE0Bu, 0x1291FBFu, 0x12920BBu, 0x12920F4u, 0x12DF8DFu, 0x12DF914u, 0xDA4593u, 0x1354F1Cu, 0x1355106u}) {
            DWORD old;
            VirtualProtect(img + at, 1, PAGE_EXECUTE_READWRITE, &old), img[at] ^= 1;
            PrepareRoads(), off = off && !g_roads.on;
            img[at] ^= 1, VirtualProtect(img + at, 1, old, &old);
        }
        PrepareRoads();
        Check(off && g_roads.on, "roads: one byte that differs, and only this part stays off");
    }
    const uint32_t stands[] = {0x1291D00, kTell, 0x1354050, kRoadTerminal, 0x1198FD0};
    const void* const with[] = {reinterpret_cast<const void*>(&RdNeeds), reinterpret_cast<const void*>(&RdTell), reinterpret_cast<const void*>(&RdNames), reinterpret_cast<const void*>(&RdOpen), reinterpret_cast<const void*>(&RdSome)};
    BYTE keep[5][14];
    for (int i = 0; i < 5; ++i) memcpy(keep[i], img + stands[i], 14), StandIn(stands[i], with[i]);
    const struct { uint32_t at; const void* fn; } locks[] = {
        {0x2C173C0, reinterpret_cast<const void*>(&TryAcquireSRWLockExclusive)}, {0x2C173E8, reinterpret_cast<const void*>(&AcquireSRWLockExclusive)}, {0x2C173F0, reinterpret_cast<const void*>(&ReleaseSRWLockExclusive)},
        {0x2C17418, reinterpret_cast<const void*>(&TryAcquireSRWLockShared)},    {0x2C173D8, reinterpret_cast<const void*>(&AcquireSRWLockShared)},    {0x2C173E0, reinterpret_cast<const void*>(&ReleaseSRWLockShared)},
        {0x2C17410, reinterpret_cast<const void*>(&TryEnterCriticalSection)},    {0x2C173F8, reinterpret_cast<const void*>(&EnterCriticalSection)},    {0x2C173A8, reinterpret_cast<const void*>(&LeaveCriticalSection)}};
    BYTE kept_locks[9][8], kept_manager[8];
    memcpy(kept_manager, img + kBuildings, 8);
    for (int i = 0; i < 9; ++i) memcpy(kept_locks[i], img + locks[i].at, 8), SetGlobal(locks[i].at, locks[i].fn);
    const int levels = 3;
    for (int i = 0x20; i < 0x400; i += 8) Put(g_rd_config, i, reinterpret_cast<uint64_t>(g_rd_kind));
    Put(g_rd_kind, 0x30, reinterpret_cast<uint64_t>(g_rd_kind_more)), memcpy(g_rd_kind_more + 0x2C, &levels, 4);
    for (auto& f : g_rd_table) f = reinterpret_cast<void*>(&RdYes);
    g_rd_table[0x240 / 8] = reinterpret_cast<void*>(&RdFinish);
    g_rd_way[4] = img + kRoadNow, g_rd_way[5] = img + kRoadGive;

    static RdWorld host, guest;
    static Roads hr, gr;
    static Tables out[2], in[2];
    static Courier way[2], back[2];
    RdFresh(host), RdFresh(guest);
    const auto wire = [&](Tables& t, Road* list, Roads* r) {
        static BYTE empty[8];
        for (int k = 0; k < 16; ++k) t.table[k].first = empty, t.table[k].stride = 8, t.table[k].slots = 1, t.table[k].live = [](const Table&, const BYTE*, int, uint64_t* key) { return *key = 0, false; };
        t.tables = 16, SetRoadTableAt(&t, list, r);
        return OpenTables(&t);
    };
    bool lists = wire(out[0], hr.mine, &hr);
    lists = wire(in[0], gr.his, &gr) && lists, lists = wire(out[1], gr.mine, &gr) && lists, lists = wire(in[1], hr.his, &hr) && lists;
    Check(lists && in[0].tables == 26, "roads: the list has its number, and the numbers before it that nobody uses do not stop the others");
    for (int i = 0; i < 2; ++i) OpenCourier(&way[i]), OpenCourier(&back[i]);

    LONG64 now = 9000 * g_echo.freq;
    bool open = true, sound = true, plays = true, guest_there = true;
    const auto one = [&](RdWorld& w, Roads& r, bool there) {
        RdUse(w);
        BuildIn n = {};
        n.world = there, n.plays = open && plays && there, n.now = now;
        RoadsStep(r, n);
        if (there) RdGame(w);
    };
    const auto run = [&](int steps) {
        for (int s = 0; s < steps; ++s) {
            now += g_echo.freq / 60;
            one(host, hr, true), one(guest, gr, guest_there);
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
    const auto put_in = [&](RdWorld& w, int i, int which, int much) {
        RdUse(w);
        int amount[6] = {};
        amount[which] = much;
        const int before = w.milestones;
        reinterpret_cast<void (*)(BYTE*, const int*, BYTE)>(img + kWearGive)(w.object[i], amount, 1);
        w.loud += w.milestones - before, w.milestones = before;
        reinterpret_cast<void (*)(BYTE*, BYTE)>(img + 0x128DFA0)(w.object[i], 1);
    };
    const auto own = [](RdWorld& w, int i, int k) { return Rd<int>(w.object[i], 0x280 + static_cast<size_t>(k) * 4); };
    const auto his = [](RdWorld& w, int i, int k) { return Rd<int>(w.others[i], 0x28 + static_cast<size_t>(k) * 4); };
    const auto sum = [&](RdWorld& w, int i, int k) { return own(w, i, k) + his(w, i, k); };
    const auto alike = [&](int i) {
        bool same = host.object[i][0x3F5] == guest.object[i][0x3F5];
        for (int k = 0; k < 6; ++k) same = same && sum(host, i, k) == sum(guest, i, k);
        return same;
    };
    const auto old = [](RdWorld& w, int i, int which, int much) { memcpy(w.object[i] + 0x280 + which * 4, &much, 4); };
    const auto wait = [](const Roads& r, RoadWaits why) { return r.waits[static_cast<int>(why)]; };
    const auto step_ends = [&] { run(400); };

    for (RdWorld* w : {&host, &guest})
        for (int i = 0; i < 12; ++i) RdAdd(*w, i == 2 ? 0x19 : 0xD, 500 + i, w == &host && i == 3 ? 2 : 1);
    old(host, 3, 1, 200), old(host, 3, 2, 125), old(host, 4, 1, 60);
    RdAdd(host, 0xD, 900, 1), RdAdd(guest, 3, 901, 1);
    run(400);
    int seen = 0;
    for (int i = 0; i < 12; ++i)
        for (int k = 0; k < 6; ++k) seen += own(guest, i, k) + his(guest, i, k) + his(host, i, k);
    Check(sound && hr.meetings == 1 && gr.meetings == 1 && gr.known == 12 && hr.known == 13 && !seen && !gr.put_in && guest.object[3][0x3F5] == 1, "roads: they meet: what the host had before is not put into the guest's world");
    Check(gr.differ == 1 && gr.differ_number == 503 && gr.differ_mine == 1 && gr.differ_his == 2 && hr.differ == 1, "roads: a segment with another level there is counted and named");
    put_in(host, 0, 1, 50), step_ends();
    if (his(guest, 0, 1) != 50) printf("  roads: waits %d %d %d %d %d %d %d, told %d, put in %d, arrived %d, not taken %d, his %d, there %d, dead %ld, meetings %d %d\n", gr.waits[0], gr.waits[1], gr.waits[2], gr.waits[3], gr.waits[4], gr.waits[5], gr.waits[6], hr.told, gr.put_in, gr.arrived, gr.not_taken, gr.his[1].given[1], his(guest, 0, 1), gr.dead, hr.meetings, gr.meetings);
    Check(his(guest, 0, 1) == 50 && !own(guest, 0, 1) && !his(host, 0, 1) && own(host, 0, 1) == 50 && gr.arrived == 1 && guest.object[0][0x3F5] == 1, "roads: the host puts 50 in: the guest's segment has 50 more, once, and not as the guest's own");
    put_in(guest, 2, 1, 70), step_ends();
    Check(his(host, 2, 1) == 70 && alike(2) && hr.arrived == 1 && hr.unmarked, "roads: the guest puts 70 into a monorail: the host's has them, once, also without a sign on the map");
    put_in(host, 0, 1, 40), put_in(guest, 0, 1, 110), put_in(guest, 0, 2, 100), put_in(host, 0, 2, 25), step_ends();
    Check(alike(0) && sum(guest, 0, 1) == 200 && sum(host, 0, 2) == 125 && host.object[0][0x3F5] == 2 && guest.object[0][0x3F5] == 2, "roads: both put in at the same moment: both count, and it is finished in both worlds");
    put_in(host, 1, 1, 150), put_in(guest, 1, 1, 150), step_ends();
    const bool cut = his(guest, 1, 1) == 50 && his(host, 1, 1) == 50 && wait(gr, RoadWaits::NoRoom) == 1;
    put_in(host, 1, 2, 125), step_ends();
    Check(cut && his(guest, 1, 2) == 125 && host.object[1][0x3F5] == 2 && guest.object[1][0x3F5] == 2, "roads: more than is needed waits, and an odd need is filled to the last piece");
    put_in(host, 5, 1, 7), step_ends();
    const bool under = !his(guest, 5, 1) && wait(gr, RoadWaits::NoRoom) == 2;
    put_in(host, 5, 1, 6), step_ends();
    const bool ten = his(guest, 5, 1) == 10;
    put_in(host, 5, 1, 7), step_ends();
    Check(under && ten && his(guest, 5, 1) == 20, "roads: less than ten waits for more, and nothing of it is lost");
    Check(!guest.milestones && !host.milestones && guest.loud && host.loud, "roads: who did not act gets no likes: the message that gives them is never sent for the other's materials");
    put_in(guest, 3, 1, 90), step_ends();
    Check(!his(host, 3, 1) && host.object[3][0x3F5] == 2 && own(guest, 3, 1) == 90, "roads: finished to a level there, not here: the guest builds his own, the host's stays as it is");
    put_in(host, 4, 1, 140), put_in(host, 4, 2, 125), step_ends();
    Check(host.object[4][0x3F5] == 2 && guest.object[4][0x3F5] == 1 && his(guest, 4, 1) == 140 && his(guest, 4, 2) == 125, "roads: the host had 60 before: the guest gets what was put in now, not the 60");
    const auto held = [&](RoadWaits why, auto set, auto clear) {
        const int had = his(guest, 6, 1), waited = wait(gr, why);
        set(), put_in(host, 6, 1, 10), step_ends();
        const bool nothing = his(guest, 6, 1) == had && wait(gr, why) == waited + 1;
        clear(), step_ends();
        return nothing && his(guest, 6, 1) == had + 10;
    };
    BYTE* const o6 = guest.object[6];
    Put(g_rd_terminal, 8, Rd<uint64_t>(o6, 0x68));
    Check(held(RoadWaits::Closed, [&] { o6[0x34] = 2; }, [&] { o6[0x34] = 3; }), "roads: not open in the guest's story: skipped and counted; once it is open it goes in");
    Check(held(RoadWaits::Closed, [&] { o6[0x3B7] = 1; }, [&] { o6[0x3B7] = 0; }), "roads: broken there: it waits");
    Check(held(RoadWaits::NotLoaded, [&] { Put(o6, 0x428, 0); }, [&] { RdLoad(guest, 6); }), "roads: not loaded there: it waits");
    Check(held(RoadWaits::Damaged, [&] { guest.state[6][0x15] = 2; }, [&] { guest.state[6][0x15] = 1; }), "roads: damaged there: it is not used up as a repair");
    Check(held(RoadWaits::Terminal, [&] { g_rd_open = true; }, [&] { g_rd_open = false; }), "roads: the guest has the terminal open: it waits");
    Check(held(RoadWaits::NotLoaded, [&] { guest.asleep = true; }, [&] { guest.asleep = false; }), "roads: the segment sleeps: it stays in the game's list, once, and is worked off when it wakes");
    Check(held(RoadWaits::Unknown, [&] { guest.all[6] = nullptr; }, [&] { guest.all[6] = o6; }), "roads: unknown there: skipped and counted");
    put_in(host, 12, 1, 30), step_ends();
    Check(wait(gr, RoadWaits::Unknown) == 1 && !gr.dead, "roads: a segment that the guest's world does not have at all is skipped and counted");
    for (int i = 0; i < 2; ++i) old(i ? guest : host, 7, 1, 200), old(i ? guest : host, 7, 2, 125), old(i ? guest : host, 7, 3, 300), (i ? guest : host).object[7][0x3F5] = 3;
    hr.away = gr.away = false, step_ends();
    const int fin = wait(gr, RoadWaits::Finished);
    Check(fin == 1 && !his(guest, 7, 1) && !his(guest, 7, 3), "roads: finished there: skipped and counted");
    guest.refuses = true, put_in(host, 8, 1, 20), run(900);
    guest.refuses = false;
    const int put = gr.put_in;
    step_ends();
    Check(gr.not_taken == 1 && gr.put_in == put && !his(guest, 8, 1), "roads: what the game does not take is tried three times and then left");
    put_in(host, 8, 1, 30);
    for (int i = 0; i < 3; ++i) guest.asleep = true, step_ends(), Put(guest.object[8], 0x428, 0), step_ends(), RdLoad(guest, 8);
    guest.asleep = false, step_ends();
    Check(gr.not_taken == 1 && his(guest, 8, 1) == 30, "roads: it unloads three times with the materials on their way: they are not given up, and go in once");
    put_in(host, 9, 1, 30), step_ends();
    for (int i = 0; i < 2; ++i) ForgetTables(&in[i], true), ForgetTables(&out[i], false), ForgetCourier(&way[i]), ForgetCourier(&back[i]);
    open = false, run(300), put_in(host, 9, 1, 40), put_in(guest, 9, 1, 20), run(300);
    const bool apart = his(guest, 9, 1) == 30 && !his(host, 9, 1);
    open = true, run(400);
    Check(apart && his(guest, 9, 1) == 70 && his(host, 9, 1) == 20 && alike(9) && hr.meetings == 1, "roads: the line breaks and comes back: nothing twice, and what came in between is there");
    plays = false, put_in(host, 9, 1, 10), step_ends();
    const bool still = his(guest, 9, 1) == 70;
    plays = true, step_ends();
    Check(still && his(guest, 9, 1) == 80, "roads: while the two do not play together nothing goes in; afterwards it does");
    put_in(guest, 9, 2, 40), step_ends();
    const int hers = his(host, 9, 2);
    guest_there = false, run(60);
    memset(guest.object[9] + 0x280, 0, 24), memset(guest.others[9] + 0x28, 0, 24), RdLoad(guest, 9);
    guest_there = true, step_ends();
    const bool in_again = his(guest, 9, 1) == 80 && !own(guest, 9, 2) && gr.again == 1;
    put_in(guest, 9, 2, 40), step_ends();
    const bool not_twice = his(host, 9, 2) == hers;
    put_in(guest, 9, 2, 10), step_ends();
    Check(hers == 40 && in_again && not_twice && his(host, 9, 2) == 50, "roads: the guest's world is loaded again: the host's part goes in again, and the guest's own is not told twice");
    guest_there = false, run(60), put_in(guest, 9, 2, 10), run(60), guest_there = true, step_ends();
    const bool in_scene = his(host, 9, 2) == 60;
    const int worlds = g_builds.worlds;
    guest_there = false, run(60), old(guest, 9, 2, 100), ++g_builds.worlds, guest_there = true, step_ends();
    const bool not_told = his(host, 9, 2) == 60;
    put_in(guest, 9, 2, 10), step_ends();
    Check(in_scene && not_told && his(host, 9, 2) == 70, "roads: another save with more in it is loaded: that is not put into the other world, and what comes afterwards is");
    static int before[2][12][6];
    for (int i = 0; i < 12; ++i)
        for (int k = 0; k < 6; ++k) before[0][i][k] = sum(host, i, k), before[1][i][k] = sum(guest, i, k);
    for (int i = 0; i < 2; ++i) ForgetTables(&in[i], true), ForgetTables(&out[i], false), ForgetCourier(&way[i]), ForgetCourier(&back[i]);
    open = false, run(60), put_in(host, 10, 1, 30), run(60);
    gr = {}, gr.runs = 5, open = true, hr.looked = now + 3 * g_echo.freq, run(600);
    bool same = hr.meetings == 2 && gr.meetings == 1 && !gr.put_in;
    for (int i = 0; i < 12; ++i)
        for (int k = 0; k < 6; ++k) same = same && sum(guest, i, k) == before[1][i][k] && sum(host, i, k) == before[0][i][k] + (i == 10 && k == 1 ? 30 : 0);
    put_in(host, 10, 1, 40), put_in(guest, 10, 1, 60), step_ends();
    Check(same && his(guest, 10, 1) == 40 && his(host, 10, 1) == 60, "roads: he saved, started again and joined again: nothing of before is put in twice, and it goes on from there");
    const LeavePhase phase = g_leave.phase;
    const bool title = g_echo.on_title;
    const auto goes_on = [&](LeavePhase to, bool at_title) { return g_roads.run = 77, g_leave.phase = to, g_echo.on_title = at_title, RoadsStep(false), g_roads.run == 77; };
    const bool stays = goes_on(LeavePhase::Save, false) && goes_on(LeavePhase::Tidy, false) && goes_on(LeavePhase::Clear, false) && goes_on(LeavePhase::Idle, false);
    Check(stays, "roads: a save on Disconnect that fails, or is taken back, does not end the counting: what still waits is not lost");
    Check(!goes_on(LeavePhase::Gone, false) && !goes_on(LeavePhase::Idle, true), "roads: leaving ends the counting, and so does the title screen however he got there");
    g_leave.phase = phase, g_echo.on_title = title, g_roads.run = 0;
    const int calls = gr.put_in + hr.put_in;
    guest_there = false, put_in(host, 11, 1, 50), run(200);
    Check(gr.put_in + hr.put_in == calls && !his(guest, 11, 1), "roads: outside the world nothing is touched");
    Road e = {};
    e.number = 500, e.run = 7, e.level = 1, e.given[0] = 5;
    Road hello = {};
    hello.run = 7;
    int through = 0;
    const auto bad = [&](auto change) { Road x = e; change(x), through += GoodRoad(x, false); };
    bad([](Road& x) { x.number = 0; }), bad([](Road& x) { x.number = kFirstNumber; }), bad([](Road& x) { x.run = 0; }), bad([](Road& x) { x.level = -1; }), bad([](Road& x) { x.level = 10; });
    bad([](Road& x) { x.given[5] = -1; }), bad([](Road& x) { x.given[3] = kMostMaterial + 1; });
    Check(GoodRoad(e, false) && GoodRoad(hello, true) && !GoodRoad(e, true) && !through, "roads: a number, level or amount that makes no sense is refused");
    if (host.odd || guest.odd || hr.refused || gr.refused || hr.odd || gr.odd) printf("  roads: odd %d %d, refused %ld %ld, less %d %d\n", host.odd, guest.odd, hr.refused, gr.refused, hr.odd, gr.odd);
    Check(!host.odd && !guest.odd && !hr.refused && !gr.refused && !hr.odd && !gr.odd && !host.milestones && !guest.milestones && sound, "roads: no name was given with it, nothing was refused, and no likes in all this");

    g_builds.worlds = worlds;
    for (int i = 0; i < 5; ++i) PutBack(img + stands[i], keep[i], 14);
    for (int i = 0; i < 9; ++i) SetGlobal(locks[i].at, Rd<void*>(kept_locks[i], 0));
    SetGlobal(kBuildings, Rd<void*>(kept_manager, 0));
}
