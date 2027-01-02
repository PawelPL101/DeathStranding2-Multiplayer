#pragma once

struct SmMarker { void** table; bool on; };
struct SmWorld { BdWorld w; SmMarker marker[256]; BYTE body[256][0x60]; int wait[256]; bool on_map[256]; };
static SmWorld g_sm;
static BYTE g_sm_state[0x200];
static int g_sm_again = 0, g_sm_bodies = 0, g_sm_poison = 0;
static uint64_t g_sm_reasons = 0;
static uint64_t SmReasons() { return g_sm_reasons; }
static void SmMarks(SmMarker* k, BYTE* o) { k->on = !o[0x3C8] && !o[0x3CC]; }
static BYTE g_sm_like[8][0xC0];
static BYTE* g_sm_likes[8];
static int g_sm_written[8];
static void SmLikes(void*, int entry, bool may) {
    for (BYTE* const e : g_sm_like)
        if (entry && Rd<int>(e, 0) == entry && !(e[0xB8] & 4)) e[0xB8] = static_cast<BYTE>((e[0xB8] & ~1) | static_cast<int>(may));
}
static void SmLikesOut(BYTE* list, BYTE*) {
    for (int i = 0; i < Rd<int>(list, 0); ++i) g_sm_written[i] = Rd<BYTE* const*>(list, 8)[i][0xB8];
}
static void* SmNoPart(void*, void*) { return nullptr; }
static void SmAgain(BYTE* m, BYTE* o, bool, float) {
    if (g_sm_poison && Rd<int>(o, 0x70) == g_sm_poison) RaiseException(0xE0000003, 0, 0, nullptr);
    g_sm_again += m == g_sm.w.m;
}
static void SmBody(void*) { ++g_sm_bodies; }
static BYTE* SmPut(int kind, int owner, double x, BYTE state = 3) {
    static void* table[2] = {nullptr, reinterpret_cast<void*>(&SmMarks)};
    const int i = g_sm.w.count;
    BYTE* const o = BdAdd(g_sm.w, kind, owner, BdNumber(g_sm.w), x);
    g_sm.marker[i] = {table, true}, g_sm.on_map[i] = true, g_sm.wait[i] = 0;
    Put(o, 0x38, 0x1234560), Put(o, 0x190, reinterpret_cast<uint64_t>(&g_sm.marker[i])), Put(o, 0x2C8, reinterpret_cast<uint64_t>(g_sm.body[i])), o[0x34] = state;
    return o;
}
static int SmAt(const BYTE* o) { return static_cast<int>((o - g_sm.w.object[0]) / static_cast<ptrdiff_t>(sizeof(g_sm.w.object[0]))); }
static void SmGame() {
    for (int i = 0; i < g_sm.w.count; ++i) {
        BYTE* const o = g_sm.w.all[i];
        if (!o || o[0x3CC]) continue;
        if (o[0x3B5]) o[0x3B5] = 0, g_sm.on_map[i] = !o[0x3C8];
        const bool wants = !o[0x3C8];
        if (wants == (o[0x34] == 3)) { g_sm.wait[i] = 0; continue; }
        if (++g_sm.wait[i] > 3) o[0x34] = wants ? 3 : 2, g_sm.wait[i] = 0;
    }
}
static bool SmThere(const BYTE* o) { return o[0x34] == 3 && !o[0x3C8] && g_sm.marker[SmAt(o)].on && g_sm.on_map[SmAt(o)]; }
static bool SmGone(const BYTE* o) { return o[0x34] == 2 && o[0x3C8] == 1 && !g_sm.marker[SmAt(o)].on && !g_sm.on_map[SmAt(o)] && !Rd<void*>(o, 0x2C8); }

static BYTE g_sm_shell[0x340];
static int g_sm_entered = 0;
static BYTE* SmShellOf(BYTE kind) { return memset(g_sm_shell, 0, sizeof(g_sm_shell)), g_sm_shell[0x10] = kind, g_sm_shell; }
static BYTE* SmShellIs(BYTE* d, void*, BYTE owner, int) {
    const int number = 0x3333;
    return d[0x68] = owner, memcpy(d + 0x6C, &number, 4), d;
}
static void SmShellIn(BYTE*, BYTE* d) { g_sm_entered += d == g_sm_shell && d[0x68] == 1; }
static void SmCatapult(BYTE* o, bool loads) {
    int shell = Rd<int>(o, 0x420);
    if (loads ? shell == -1 && Rd<int>(o, 0x424) == -1 : shell != -1 && shell != 0x3333) shell = reinterpret_cast<int (*)(BYTE*)>(g_img + kSameShell)(o), memcpy(o + 0x420, &shell, 4);
}

static void SameRehearsal(BYTE* img) {
    Same& s = g_same;
    NearPage page;
    const bool room = page.Allocate(img, 0x10000000);
    const bool installed = s.on && s.shell_on && s.shell.written;
    CloseSame();
    bool off = room && img[kSameShell] == 0x48, no_shell = true;
    for (uint32_t at : {kSameTell + 1, kSameNoBody + 3, 0x128C50Bu, 0x128C545u, 0x1268096u, 0x12680EEu, 0x128326Bu, 0x1280075u, 0x127B848u}) {
        DWORD old;
        VirtualProtect(img + at, 1, PAGE_EXECUTE_READWRITE, &old), img[at] ^= 1;
        PrepareSame(page), off = off && !s.on;
        img[at] ^= 1, VirtualProtect(img + at, 1, old, &old);
    }
    for (uint32_t at : {kSameShell + 6, 0x1312BF5u, 0x1312E44u, 0x1312748u, 0x125ECACu}) {
        DWORD old;
        VirtualProtect(img + at, 1, PAGE_EXECUTE_READWRITE, &old), img[at] ^= 1;
        PrepareSame(page), no_shell = no_shell && s.on && !s.shell_on && !CatapultReady() && KindOff(kCatapult) && !KindOff(kZipline);
        img[at] ^= 1, VirtualProtect(img + at, 1, old, &old);
    }
    page.used = 0, PrepareSame(page), PrepareGuard(page), page.Seal();
    const bool closed = !CatapultReady();
    OpenSame();
    Check(installed && off && no_shell && closed && CatapultReady() && !KindOff(kCatapult), "same: its places in the game are as they were read; one byte that differs, and nothing is put aside, or no catapult is sent");

    const uint32_t stands[] = {0x1E137E0, 0x11FFA0, 0x1268C30, 0x109D80, kBuildFind, 0xA19D0, 0xA2E20, kBuildDrop, 0x2206B30, 0x125B570, 0x12D8F50};
    const void* const with[] = {reinterpret_cast<const void*>(&SmLikes), reinterpret_cast<const void*>(&SmNoPart), reinterpret_cast<const void*>(&SmAgain), reinterpret_cast<const void*>(&SmBody), reinterpret_cast<const void*>(&BdFind),
                                reinterpret_cast<const void*>(&BdRoom), reinterpret_cast<const void*>(&BdGrow), reinterpret_cast<const void*>(&BdDrop), reinterpret_cast<const void*>(&BdListOf),
                                reinterpret_cast<const void*>(&SmShellOf), reinterpret_cast<const void*>(&SmShellIs)};
    BYTE keep[11][14];
    for (int i = 0; i < 11; ++i) memcpy(keep[i], img + stands[i], 14), StandIn(stands[i], with[i]);
    static const struct { uint32_t at; const void* fn; } globals[] = {{kBuildings, g_sm.w.m}, {0x623E4C0, g_sm_state}, {0x6F366B8, nullptr}, {0x2C173C0, reinterpret_cast<const void*>(&TryAcquireSRWLockExclusive)},
                                                                     {0x2C173E8, reinterpret_cast<const void*>(&AcquireSRWLockExclusive)}, {0x2C173F0, reinterpret_cast<const void*>(&ReleaseSRWLockExclusive)}};
    void* kept[6];
    for (int i = 0; i < 6; ++i) kept[i] = Rd<void*>(img, globals[i].at), SetGlobal(globals[i].at, globals[i].fn);
    const Standing keep_standing = g_standing;
    static Builds b;
    LONG64 now = 9000 * g_echo.freq;
    SameIn in = {};
    const auto fresh = [&] {
        BdFresh(g_sm.w, 900), g_bd = &g_sm.w, g_bd_used = 0, SdBox(2, 2, 4), b = g_bd_none, g_standing = {}, g_guard.numbers = 0, g_guard.no_room = 0;
        s.dead = s.late_dead = 0, s.looked = s.left = 0, s.put_aside = s.put_back = 0, s.more = false;
        in = {}, in.world = in.his = in.me = true, in.my_at[0] = 5000, in.my_at[1] = 200, in.my_at[2] = 30, in.reasons = &SmReasons, g_sm_reasons = 0, g_sm_poison = 0;
    };
    const auto run = [&](int steps) {
        for (int i = 0; i < steps; ++i) now += g_echo.freq / 60, in.now = now, SameRun(s, b, g_sm.w.m, in), SmGame();
    };

    {
        fresh();
        BYTE *const away = SmPut(3, 2, 1000), *const locked = SmPut(3, 2, 1100), *const my_own = SmPut(3, 1, 1200), *const shut = SmPut(3, 1, 1300);
        memset(g_sm_like, 0, sizeof(g_sm_like));
        BYTE* const with_likes[4] = {away, locked, my_own, shut};
        for (int i = 0; i < 4; ++i) {
            const int entry = 70 + i;
            memcpy(with_likes[i] + 0x244, &entry, 4), memcpy(g_sm_like[i], &entry, 4), g_sm_like[i][0xB8] = i == 1 ? 5 : i == 3 ? 0 : 1, g_sm_likes[i] = g_sm_like[i];
        }
        run(60);
        const bool closed_now = !(g_sm_like[0][0xB8] & 1) && SmGone(away);
        static BYTE list[kLikeList];
        const int four = 4;
        BYTE** const at = g_sm_likes;
        memcpy(list, &four, 4), memcpy(list + 8, &at, 8);
        void* const writer = g_owners.likes.call_original;
        g_owners.likes.call_original = reinterpret_cast<void*>(&SmLikesOut);
        LikesOutHook(list, nullptr);
        g_owners.likes.call_original = writer;
        Check(closed_now && g_sm_written[0] == 1 && g_sm_written[1] == 5 && g_sm_written[2] == 1 && g_sm_written[3] == 0, "same: in the save another player's building may still be liked although it is put aside now");
        Check(!(g_sm_like[0][0xB8] & 1) && g_sm_like[1][0xB8] == 5 && g_sm_like[2][0xB8] == 1 && !g_sm_like[3][0xB8], "same: and after the save the likes are as they were");
    }

    fresh();
    BYTE *const online = SmPut(3, 2, 1000), *const online2 = SmPut(kZipline, 2, 1100), *const nameless = SmPut(4, 2, 1200), *const far_off = SmPut(2, 2, 1300);
    memset(nameless + 0x58, 0, 16), far_off[0x32] = 100;
    BYTE* others[8] = {SmPut(3, 1, 1400), SmPut(3, 2, 1500), SmPut(3, 2, 1600), SmPut(3, 2, 1700), SmPut(3, 2, 1800), SmPut(3, 0, 1900), SmPut(3, 2, 2000), SmPut(3, 2, 2100)};
    b.his[7].number_here = Rd<int>(others[1], 0x70), b.gone[3].number = Rd<int>(others[2], 0x70), g_standing.left[0] = Rd<int>(others[3], 0x70), g_standing.lefts = 1, GuardToo(Rd<int>(others[4], 0x70));
    const int early = 500;
    memcpy(others[5] + 0x70, &early, 4), memcpy(others[6] + 0x70, &early, 4), others[7][0x3CC] = 1;
    static BYTE was[12][0x420];
    for (int i = 0; i < 12; ++i) memcpy(was[i], g_sm.w.object[i], 0x420);
    run(60);
    Check(SmGone(online) && SmGone(online2) && SmGone(nameless) && SmGone(far_off), "same: other players' buildings that the guest's own game brought are not there in the host's world: not loaded, no icon, not on the map, nothing in their place");
    bool rest = true;
    for (int i = 4; i < 12; ++i) rest = rest && !memcmp(was[i], g_sm.w.object[i], 0x420);
    Check(rest && s.put_aside == 4 && s.own == 1, "same: his own building, the host's copies (also those on their way out), what the game placed and what is gone anyway are not touched");
    bool values = true;
    for (int i = 0; i < 4; ++i)
        for (int k = 0; k < 0x420; ++k) values = values && (k == 0x34 || k == 0x3B5 || k == 0x3C8 || (k >= 0x2C8 && k < 0x2D0) || was[i][k] == g_sm.w.object[i][k]);
    Check(values && g_sm.w.count == 12 && !g_sm.w.removed && !g_sm.w.wrong, "same: they keep their number, place, level and all their values, and none is removed");

    BYTE* const late = SmPut(3, 2, 2500, 2);
    int steps = 0;
    while (steps < 200 && !late[0x3C8]) run(1), ++steps;
    run(10);
    Check(steps <= 31 && SmGone(late), "same: one that his game brings meanwhile is put aside within half a second");

    Build e = {};
    e.state = 2, e.number = 20000, e.record[0] = 3, e.record[6] = 200;
    const float straight[9] = {1, 0, 0, 0, 1, 0, 0, 0, 1};
    PutD(e.record, 0x10, 1000), PutD(e.record, 0x18, 200), PutD(e.record, 0x20, 30), memcpy(e.record + 0x28, straight, 36);
    BuildIn place = {};
    place.world = place.plays = true;
    const auto why = [&](double x) { return PutD(e.record, 0x10, x), g_standing.near_looked = 0, place.now = now, StandingWhy(b, g_sm.w.m, e, place); };
    const int free_spot = why(1000), mine_there = why(1400);
    online[0x34] = 3;
    const int still_loaded = why(1000);
    online[0x34] = 2;
    BYTE* const blocks = SmPut(3, 2, 2700);
    b.his[9] = e, PutD(b.his[9].record, 0x10, 2700);
    place.now = now, g_standing.near_looked = 0;
    const bool held_back = !StandingMay(b, g_sm.w.m, b.his[9], place);
    int waited = 0;
    for (; waited < 200; ++waited) {
        run(1), place.now = now;
        if (StandingMay(b, g_sm.w.m, b.his[9], place)) break;
    }
    printf("  same: the host's building may stand %d steps after the guest's online one was in its way\n", waited);
    Check(held_back && SmGone(blocks) && waited <= 75, "same: the host's building comes as soon as the one in its place is away, not ten seconds later");
    b.his[9] = {};
    Check(!free_spot && mine_there == 1 && still_loaded == 1, "same: where one was put aside the host's building can stand, once it is really away; the guest's own still holds its place");

    fresh();
    BYTE *const under = SmPut(0xC, 2, 1000), *const near_him = SmPut(3, 2, 1006), *const next = SmPut(3, 2, 1012), *const line_a = SmPut(kZipline, 2, 3000), *const rope = SmPut(0xB, 2, 3100);
    in.my_at[0] = 1001.5, in.my_at[2] = 32, g_sm_reasons = kSameOnLine;
    run(60);
    const bool stands_on = SmThere(under) && SmThere(near_him) && SmGone(next) && s.held == 3, rides = SmThere(line_a) && SmGone(rope);
    g_sm_reasons = 0, in.my_at[0] = 5000, run(60);
    Check(stands_on && SmGone(under) && SmGone(near_him), "same: what he stands on, or is within 3 m of, stays until he has moved on");
    fresh();
    BYTE *const line_b = SmPut(kZipline, 2, 3000), *const rope_b = SmPut(0xB, 2, 3100);
    g_sm_reasons = kSameOnRope, run(60);
    const bool hangs = SmGone(line_b) && SmThere(rope_b);
    g_sm_reasons = ~0ull, run(60);
    Check(rides && hangs && SmGone(rope_b), "same: no zipline goes while he rides one, no anchor while he hangs on a rope; when the game cannot say it, they go");

    fresh();
    BYTE *const with_shell = SmPut(kCatapult, 2, 1000), *const without = SmPut(kCatapult, 2, 1100);
    const int a_shell = 0x3000, no_shell_yet = -1;
    memcpy(with_shell + 0x420, &a_shell, 4), memcpy(without + 0x420, &no_shell_yet, 4);
    run(60);
    Check(SmThere(with_shell) && SmGone(without), "same: a catapult of the internet that has made its shell here stays, or the shell, which is the player's, would be left standing alone");

    fresh();
    BYTE* back[30];
    for (int i = 0; i < 30; ++i) back[i] = SmPut(3, 2, 1000 + i * 20);
    static BYTE before[30][0x420];
    for (int i = 0; i < 30; ++i) memcpy(before[i], back[i], 0x420);
    run(120);
    int gone = 0, there = 0;
    for (BYTE* o : back) gone += SmGone(o);
    g_sm_again = 0;
    g_guard.on = true, in.his = false, in.my_at[0] = 1020, b.gone[0].number = 77, run(120);
    const bool waits = s.aside == 30;
    b.gone[0].number = 0, run(120);
    for (BYTE* o : back) there += SmThere(o);
    const bool not_in_him = SmGone(back[1]) && there == 29;
    in.my_at[0] = 5000, run(60);
    bool same = SmThere(back[1]) && g_sm_again == 30;
    for (int i = 0; i < 30; ++i) {
        memcpy(before[i] + 0x2C8, back[i] + 0x2C8, 8);
        same = same && !memcmp(before[i], back[i], 0x420);
    }
    Check(gone == 30 && waits && not_in_him, "same: when he leaves the host's world they come back, after the host's copies have gone and not into himself");
    Check(same && s.put_back == 30 && !s.aside, "same: and every one of them is exactly as it was");
    g_guard.on = true, in.his = true, run(120), in.his = false, b.gone[0].number = 77, run(60 * (kSameWait + 2));
    Check(!s.aside && s.put_back == 60, "same: a copy that will not go does not keep them away for ever");

    in.his = true, run(120), in.his = in.world = false, b.gone[0].number = 0, run(300);
    int stay = 0;
    for (BYTE* o : back) stay += o[0x3C8];
    in.world = in.his = true, run(60), in.his = false, run(120);
    Check(stay == 30 && !s.aside, "same: in a private room or while travelling nothing is changed");

    fresh();
    BYTE *const left_over = SmPut(3, 2, 1000), *const plain = SmPut(3, 2, 1100);
    left_over[0x3C8] = 1, left_over[0x34] = 2, in.his = false, run(700);
    Check(SmThere(left_over) && SmThere(plain) && !s.put_aside, "same: without a host none is put aside, and one that a save had left aside comes back");
    const bool two = g_two_pcs, builds_on = g_builds.on;
    const LONG builds_dead = g_builds.dead;
    const LeavePhase phase = g_leave.phase;
    const LONG64 bits = g_echo.s.bits0;
    const bool guard_on = g_guard.on;
    g_guard.on = true;
    g_leave.phase = LeavePhase::Idle, g_echo.s.bits0 = 0, g_builds.on = true, g_builds.dead = 0;
    SkyIn line = {};
    line.guest = line.open = line.world = true;
    const auto his = [&] { return SameInOf(line, true, true).his; };
    bool who = his() && SameInOf(line, true, true).world && !SameInOf(line, false, true).his && SameInOf(line, true, false).world && !SameInOf(line, true, false).his;
    line.guest = false, who = who && !his(), line.guest = true, line.open = false, who = who && !his() && SameInOf(line, true, true).world, line.open = true;
    g_leave.phase = LeavePhase::Clear, who = who && !his() && !SameInOf(line, true, true).world, g_leave.phase = LeavePhase::Idle;
    g_echo.s.bits0 = kLeaveBits, who = who && !SameInOf(line, true, true).world, g_echo.s.bits0 = 0;
    g_builds.dead = 1, who = who && !his() && SameInOf(line, true, true).world, g_builds.dead = 0, g_builds.on = false, who = who && !his(), g_builds.on = true;
    void* const likes_was = g_owners.likes.call_original;
    const bool owners_on = g_owners.on;
    g_owners.on = true, g_owners.likes.call_original = nullptr, who = who && !his();
    g_owners.likes.call_original = reinterpret_cast<void*>(&SmLikesOut), who = who && his(), g_owners.on = false, who = who && !his(), g_owners.on = true;
    g_guard.on = false, who = who && !his() && SameInOf(line, true, true).world, g_guard.on = guard_on;
    g_owners.on = owners_on, g_owners.likes.call_original = likes_was;
    g_builds.on = builds_on, g_builds.dead = builds_dead, g_leave.phase = phase, g_echo.s.bits0 = bits, g_two_pcs = two;
    Check(who, "same: only for a guest with the line open, in the world, while the shared buildings and the save guard work and he is not leaving");

    fresh();
    BYTE* const last_time = SmPut(3, 2, 1000);
    static BYTE someone[0x200];
    const auto model_was = g_echo.sam_model;
    const auto entity_was = g_echo.sam_entity;
    last_time[0x3C8] = 1, last_time[0x34] = 2;
    g_echo.sam_model = decltype(g_echo.sam_model)(someone), g_echo.sam_entity = decltype(g_echo.sam_entity)(someone), g_leave.phase = LeavePhase::Idle, g_echo.s.bits0 = 0, g_two_pcs = false;
    SameStep(false);
    const bool not_yet = last_time[0x3C8] == 1;
    s.looked = 0, SameStep(true);
    g_echo.sam_model = model_was, g_echo.sam_entity = entity_was, g_leave.phase = phase, g_echo.s.bits0 = bits, g_two_pcs = two;
    Check(not_yet && !last_time[0x3C8] && s.put_back == 1, "same: the mod's own step finds the game's buildings and where he stands, and does nothing outside the world");

    fresh();
    for (int i = 0; i < 6; ++i) back[i] = SmPut(3, 2, 1000 + i * 20);
    run(60), in.his = false, g_sm_poison = Rd<int>(back[3], 0x70), run(200);
    int shown = 0;
    for (int i = 0; i < 6; ++i) shown += !back[i][0x3C8] && back[i][0x34] == 3;
    Check(s.dead && shown == 6, "same: a fault switches only this part off, and nothing stays away because of it");
    s.dead = s.late_dead = 0;

    fresh();
    for (int kind : {2, 2, 0xE, 0x1A, 3, int{kCatapult}}) SmPut(kind, 1, 1000);
    for (int i = 0; i < 4; ++i) {
        const int number = 2600 + i;
        BYTE* const o = SmPut(i < 3 ? 0xD : 0x19, 0, 1000);
        memcpy(o + 0x70, &number, 4);
    }
    const uint32_t peer = g_roads.peer, counting = g_roads.run;
    static Road roads_were[6];
    memcpy(roads_were, g_roads.his, sizeof(roads_were));
    g_roads.peer = 7, g_roads.run = 8;
    for (int i = 0; i < 5; ++i) g_roads.his[i + 1] = {}, g_roads.his[i + 1].state = 2, g_roads.his[i + 1].number = 2600 + i, g_roads.his[i + 1].run = 7, g_roads.his[i + 1].to = 8, g_roads.his[i + 1].level = i == 1 ? 1 : 2;
    run(5);
    Check(!s.kinds[2] && s.kinds[0xE] == 1 && s.kinds[0x1A] == 1 && !s.kinds[3] && !s.kinds[kCatapult], "same: the log says which of his own kinds are not sent; the safe houses are, since each player's stand for the other too");
    Check(s.roads == 2 && s.rails == 1 && s.roads_his == 2 && s.rails_his == 1, "same: the log says how many roads and how many monorails the host has finished and the guest has not");
    LogSame();
    memcpy(g_roads.his, roads_were, sizeof(roads_were)), g_roads.peer = peer, g_roads.run = counting;

    fresh();
    BYTE enter[14];
    const double at[3] = {1000, 200, 30};
    e.record[1] = e.record[2] = 1, e.record[5] = 4, memcpy(e.record + 0x10, at, 24), memcpy(e.record + 0xC, &e.number, 4);
    MakeBuild(e, g_sm.w.m, place);
    const bool one_came = Rd<int>(g_sm.w.m, 0x370) == 1 && !g_sm.w.queue[0][0xA2];
    Check(one_came, "same: a copy is never made hidden, whatever the record says");

    fresh();
    Build c = {};
    const float life = 500, aim[4] = {3, -4, 5, 77};
    const int shell = 12345, area = 200;
    c.state = 2, c.number = 20001;
    BYTE* const r = c.record;
    r[0] = kCatapult, r[1] = r[2] = 1, memcpy(r + 6, &area, 2), memcpy(r + 0xC, &c.number, 4), memcpy(r + 0x10, at, 24), memcpy(r + 0x28, straight, 36), memcpy(r + 0x68, &life, 4), memcpy(r + 0x130, &shell, 4), memcpy(r + 0x140, aim, 16);
    const bool raw = GoodBuild(c);
    KindTell(b, r);
    const bool good = GoodBuild(c) && Rd<int>(r, 0x130) == -1 && Rd<float>(r, 0x144) == -4;
    memset(r + 0x148, 0xFF, 4);
    const bool odd = GoodBuild(c);
    memcpy(r + 0x148, aim + 2, 4);
    MakeBuild(c, g_sm.w.m, place);
    const BYTE* const d = g_sm.w.queue[0];
    const bool made = Rd<int>(g_sm.w.m, 0x370) == 1 && d[0x10] == kCatapult && d[0x68] == 2 && Rd<int>(d, 0x328) == -1 && Rd<float>(d, 0x330) == 3 && Rd<float>(d, 0x338) == 5;
    Check(!raw && good && !odd && made, "same: a catapult is sent without the number of its shell, and the game's own reader makes a copy without one");
    memcpy(enter, img + kBuildEnter, 14), StandIn(kBuildEnter, reinterpret_cast<const void*>(&SmShellIn));
    static BYTE cat[3][0x700];
    const int none = -1, numbers[3] = {c.number_here, 0x7000, 0x7001};
    for (int i = 0; i < 3; ++i) memset(cat[i], 0, 0x700), cat[i][0x28] = kCatapult, cat[i][0x30] = i < 2 ? 2 : 1, memcpy(cat[i] + 0x70, &numbers[i], 4), memcpy(cat[i] + 0x420, &none, 4), memcpy(cat[i] + 0x424, &none, 4);
    g_sm_entered = 0, s.no_shell = 0;
    for (int k = 0; k < 3; ++k) SmCatapult(cat[0], !k);
    const bool his_none = !g_sm_entered && Rd<int>(cat[0], 0x420) == -1 && s.no_shell == 1;
    SmCatapult(cat[1], true), SmCatapult(cat[2], true);
    const bool mine_too = g_sm_entered == 2 && Rd<int>(cat[1], 0x420) == 0x3333 && Rd<int>(cat[2], 0x420) == 0x3333;
    Check(his_none && mine_too, "same: the copy of a catapult makes no shell, which would be a building of the player here; every other catapult makes its own");
    PutBack(img + kBuildEnter, enter, 14);

    for (int i = 0; i < 11; ++i) PutBack(img + stands[i], keep[i], 14);
    for (int i = 0; i < 6; ++i) SetGlobal(globals[i].at, kept[i]);
    SgIn();
    const auto world = [&](bool aside) {
        SgMake(false);
        for (int i = 0; i < 3; ++i) {
            BYTE* const o = g_sg_his[i] = BdAdd(g_sg_world, 3, 2, 0x2B10 + i, 200.0 + i * 10);
            if (aside && i != 1) o[0x3C8] = 1;
        }
    };
    const auto flags = [] { return g_sg_his[0][0x3C8] + g_sg_his[1][0x3C8] * 10 + g_sg_his[2][0x3C8] * 100; };
    static BYTE* const plainly = static_cast<BYTE*>(malloc(0x1000000));
    world(false);
    const bool ran = SgSave();
    const size_t length = g_sg_n;
    memcpy(plainly, g_sg_file, length);
    world(true);
    const bool ran_bare = SgSave();
    const bool told_bare = g_sg_n == length && memcmp(plainly, g_sg_file, length);
    OpenGuard();
    world(true), s.saves = s.leaks = 0;
    const bool ran_well = SgSave() && g_sg_n == length && !memcmp(plainly, g_sg_file, length);
    Check(ran && ran_bare && told_bare, "same: the game's own writer runs here, and by itself it would save that a building is put aside");
    Check(ran_well && !g_guard.leaks && g_guard.calls, "same: with the save guard the save is, byte for byte, the one in which none was put aside");
    Check(flags() == 101 && !s.saving && s.in_save == 2, "same: and when the game has written they are put aside as before");
    world(true);
    g_sg_at = [](int n) { if (n == 30) RaiseException(0xE0000001, 0, 0, nullptr); };
    const bool broke = !SgSave() && flags() == 101 && !s.saving;
    world(true);
    g_sg_at = [](int n) { if (n == 30) g_sg_his[1][0x3C8] = 1; };
    const bool leaks = SgSave() && g_guard.leaks == 1 && flags() == 111;
    world(true);
    g_sg_at = [](int n) { if (n == 30) g_sg_world.count = 4; };
    const bool went = SgSave() && g_sg_his[0][0x3C8] && !g_sg_his[2][0x3C8] && !g_guard.leaks;
    g_sg_at = [](int n) {
        SameIn x = {};
        x.world = x.his = true, x.now = Now() + n * g_echo.freq;
        if (n < 3) SameRun(g_same, g_builds, g_sg_world.m, x);
    };
    world(true);
    BYTE tell[14], likes[14];
    memcpy(tell, img + kSameTell, 14), memcpy(likes, img + kSameNoBody, 14), StandIn(kSameTell, reinterpret_cast<const void*>(&SmBody)), StandIn(kSameNoBody, reinterpret_cast<const void*>(&SmBody));
    const int count = s.put_aside;
    s.looked = 0;
    const bool quiet = SgSave() && s.put_aside == count && flags() == 101 && !g_guard.leaks && !s.dead;
    g_sg_at = nullptr;
    Check(broke && went, "same: also when the writer breaks off; one that goes meanwhile is not touched any more");
    Check(leaks && quiet, "same: one put aside while the game writes makes the save count as not clean, and the mod itself puts none aside then");
    world(true), SameLeaves();
    const bool guarded = flags() == 101;
    g_guard.on = false;
    SameLeaves();
    PutBack(img + kSameTell, tell, 14), PutBack(img + kSameNoBody, likes, 14);
    Check(guarded && !flags(), "same: without the save guard they all come back before the game is asked for a save");
    SgOut();
    CloseGuard(), g_guard.on = true, g_guard.numbers = 0, g_guard.manager = nullptr, g_guard.calls = g_guard.leaks = g_guard.dead = 0;
    g_standing = keep_standing;
}
