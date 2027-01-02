#pragma once

struct LfPlace { int number, kind, region; double x; bool room, connected, there; int level; };
static BYTE g_lf_m[0x900], g_lf_info[16][0x280], g_lf_thing[16][0x420], g_lf_offers[16][2][0x58], g_lf_menu[16][0x100], g_lf_sam[0x200], g_lf_gs[0x200], g_lf_save[0x40];
static BYTE *g_lf_infos[0x100], *g_lf_things[0x100], *g_lf_levels[16][2];
static uint64_t g_lf_names[16];
static LfPlace g_lf_place[16];
static BYTE g_lf_config[0x400], g_lf_kind[0x40], g_lf_kind_more[0x500];
static BYTE g_lf_states[0x80], g_lf_state[0x90], g_lf_more[0xC0], g_lf_asked[8 * 0x90], g_lf_story[0x1D0], g_lf_resident[0x200], g_lf_ui[0x100], g_lf_facts[8], g_lf_fact[2][8];
static BYTE* g_lf_state_list[10];
static void* g_lf_table[0x60];
static uint64_t g_lf_why;
static int g_lf_wrong;
static BYTE g_lf_co[0x100], g_lf_gm[0x1000], g_lf_bag[0x36800], g_lf_rules[0x400], g_lf_rule[2][0x60], g_lf_links[2][0x68], g_lf_job[0x20], g_lf_room_state[0x90];
static BYTE *g_lf_rule_list[2], *g_lf_jobs[1];
static uint64_t g_lf_no_text[2];
static char g_lf_log[0x4000];

static uint64_t* LfReasons(void* m, uint64_t* out, const void* options) {
    for (int i = 0; i < 5; ++i) g_lf_wrong += Rd<uint64_t>(options, static_cast<size_t>(i) * 8) != 0;
    g_lf_wrong += m != g_lf_save;
    return *out = g_lf_why, out;
}
static uint8_t LfConnected(int number) {
    for (const LfPlace& p : g_lf_place)
        if (p.number == number) return p.connected;
    return ++g_lf_wrong, 0;
}
static uint8_t LfFact(void* facts, const void* who, const BYTE* fact) {
    g_lf_wrong += facts != g_lf_facts || who != g_img + kEverybody || (fact != g_lf_fact[0] && fact != g_lf_fact[1]);
    return fact[0];
}
static void LfLog(const char* fmt, ...) {
    char line[1200];
    va_list ap;
    va_start(ap, fmt);
    _vsnprintf_s(line, _TRUNCATE, fmt, ap);
    va_end(ap);
    strncat_s(g_lf_log, line, _TRUNCATE), strncat_s(g_lf_log, "\n", _TRUNCATE);
}
static bool LfSaid(const char* text) { return strstr(g_lf_log, text) != nullptr; }
static void LfPut32(BYTE* p, size_t at, uint32_t v) { memcpy(p + at, &v, 4); }

static void LfAdd(int i, const LfPlace& p) {
    const uint64_t name = 0x1Full << 56 | static_cast<uint64_t>(i + 20) << 41 | 77;
    BYTE *const info = g_lf_info[i], *const thing = g_lf_thing[i];
    g_lf_place[i] = p, g_lf_names[i] = name, g_lf_infos[i + 20] = info, g_lf_things[i + 20] = p.there ? thing : nullptr;
    const float straight[9] = {1, 0, 0, 0, 1, 0, 0, 0, 1};
    Put(info, 8, name), PutD(info, 0x10, p.x), PutD(info, 0x18, 200), PutD(info, 0x20, 30), memcpy(info + 0x28, straight, 36);
    info[0x80] = static_cast<BYTE>(p.region), info[0x81] = static_cast<BYTE>(p.region >> 8);
    LfPut32(info, 0x160, static_cast<uint32_t>(p.number)), info[0x164] = static_cast<BYTE>(p.kind), info[0x165] = 1, info[0x184] = info[0x187] = 1;
    LfPut32(info, 0x1E0, static_cast<uint32_t>(p.level)), Put(info, 0x210, reinterpret_cast<uint64_t>(g_lf_menu[i]));
    LfPut32(g_lf_menu[i], 0xC0, 2), Put(g_lf_menu[i], 0xC8, reinterpret_cast<uint64_t>(g_lf_levels[i]));
    for (int k = 0; k < 2; ++k) g_lf_levels[i][k] = g_lf_offers[i][k], g_lf_offers[i][k][0x47] = p.room == ((p.level >= 2 ? 1 : 0) == k);
    Put(thing, 0, reinterpret_cast<uint64_t>(g_lf_table)), Put(thing, 0x68, name), LfPut32(thing, 0x70, static_cast<uint32_t>(p.number));
    PutD(thing, 0xF0, p.x + 20), PutD(thing, 0xF8, 200), PutD(thing, 0x100, 31), memcpy(thing + 0x108, straight, 36);
    const int count = i + 1;
    LfPut32(g_lf_m, 0x30, static_cast<uint32_t>(count));
}
static void LfFresh() {
    for (void* p : {static_cast<void*>(g_lf_m), static_cast<void*>(g_lf_info), static_cast<void*>(g_lf_thing), static_cast<void*>(g_lf_offers), static_cast<void*>(g_lf_menu)})
        memset(p, 0, p == g_lf_m ? sizeof(g_lf_m) : p == g_lf_info ? sizeof(g_lf_info) : p == g_lf_thing ? sizeof(g_lf_thing) : p == g_lf_offers ? sizeof(g_lf_offers) : sizeof(g_lf_menu));
    memset(g_lf_infos, 0, sizeof(g_lf_infos)), memset(g_lf_things, 0, sizeof(g_lf_things)), memset(g_lf_config, 0, sizeof(g_lf_config)), memset(g_lf_gs, 0, sizeof(g_lf_gs));
    memset(g_lf_states, 0, sizeof(g_lf_states)), memset(g_lf_state, 0, sizeof(g_lf_state)), memset(g_lf_more, 0, sizeof(g_lf_more)), memset(g_lf_asked, 0, sizeof(g_lf_asked));
    for (LfPlace& p : g_lf_place) p = {};
    Put(g_lf_m, 0x28, reinterpret_cast<uint64_t>(g_lf_config)), Put(g_lf_m, 0x38, reinterpret_cast<uint64_t>(g_lf_names)), Put(g_lf_m, 0x48, reinterpret_cast<uint64_t>(g_lf_things));
    Put(g_lf_m, 0x58, reinterpret_cast<uint64_t>(g_lf_infos));
    Put(g_lf_config, 0x138 + 8, reinterpret_cast<uint64_t>(g_lf_kind)), Put(g_lf_kind, 0x30, reinterpret_cast<uint64_t>(g_lf_kind_more)), LfPut32(g_lf_kind_more, 0x4E8, 1);
    LfPut32(g_lf_states, 0x14, 8), Put(g_lf_states, 0x18, reinterpret_cast<uint64_t>(g_lf_asked)), LfPut32(g_lf_states, 0x30, 10), Put(g_lf_states, 0x38, reinterpret_cast<uint64_t>(g_lf_state_list));
    g_lf_state_list[9] = g_lf_state;
    Put(g_lf_state, 0, reinterpret_cast<uint64_t>(g_img + kTravelTable)), LfPut32(g_lf_state, 0x60, 0xFFFF), LfPut32(g_lf_state, 0x68, 0xFFFF), Put(g_lf_state, 0x80, reinterpret_cast<uint64_t>(g_lf_more));
    Put(g_lf_ui, 0xD0, reinterpret_cast<uint64_t>(g_lf_resident)), Put(g_lf_resident, 0x58, reinterpret_cast<uint64_t>(g_lf_story));
    Put(g_lf_story, 0xA0, reinterpret_cast<uint64_t>(g_lf_fact[0])), Put(g_lf_story, 0xA8, reinterpret_cast<uint64_t>(g_lf_fact[1])), g_lf_fact[0][0] = g_lf_fact[1][0] = 1;
    Put(g_lf_save, 0x20, ~0ull), Put(g_lf_gs, 0x160, 0xA00000000);
    PutD(g_lf_sam, 0xE8, 3000), PutD(g_lf_sam, 0xF0, 200), PutD(g_lf_sam, 0xF8, 30);
    g_lf_why = 0, g_lf_log[0] = 0, g_event_count = 0;
    LfAdd(0, {301, 0, 200, 9000, true, true, true, 1});
    LfAdd(1, {302, 1, 200, 1010, true, true, true, 1});
    LfAdd(2, {303, 0, 200, 1020, false, true, true, 1});
    LfAdd(3, {304, 0, 200, 1030, true, true, true, 1}), Put(g_lf_m, 0x810, reinterpret_cast<uint64_t>(g_lf_info[3]));
    LfAdd(4, {305, 0, 100, 1040, true, true, true, 1});
    LfAdd(5, {306, 0, 200, 1050, true, false, true, 1});
    LfAdd(6, {307, 0, 200, 1250, true, true, true, 2});
    LfAdd(7, {308, 0, 200, 1290, true, true, true, 1});
    memset(g_lf_co, 0, sizeof(g_lf_co)), memset(g_lf_gm, 0, sizeof(g_lf_gm)), memset(g_lf_bag, 0, sizeof(g_lf_bag)), memset(g_lf_rules, 0, sizeof(g_lf_rules)), memset(g_lf_rule, 0, sizeof(g_lf_rule));
    memset(g_lf_links, 0, sizeof(g_lf_links)), memset(g_lf_job, 0, sizeof(g_lf_job)), memset(g_lf_room_state, 0, sizeof(g_lf_room_state));
    g_lf_co[0x50] = 200, g_lf_co[0xA8] = 1, Put(g_lf_co, 0x28, reinterpret_cast<uint64_t>(&g_lf_no_text[1]));
    g_lf_jobs[0] = g_lf_job, Put(g_lf_gm, 0x348, reinterpret_cast<uint64_t>(g_lf_jobs)), LfPut32(g_lf_job, 0x10, 5);
    Put(g_lf_bag, 0x10, reinterpret_cast<uint64_t>(g_lf_rules)), Put(g_lf_bag, 0x24468, reinterpret_cast<uint64_t>(g_lf_links)), LfPut32(g_lf_rules, 0x370, 2), Put(g_lf_rules, 0x378, reinterpret_cast<uint64_t>(g_lf_rule_list));
    for (int i = 0; i < 2; ++i) g_lf_rule_list[i] = g_lf_rule[i], g_lf_rule[i][0x20] = static_cast<BYTE>(i ? 1 : 4), g_lf_rule[i][0x22] = g_lf_rule[i][0x23] = 0xFF;
    g_lf_state_list[4] = g_lf_room_state, Put(g_lf_room_state, 0, reinterpret_cast<uint64_t>(g_img + kRoomTable)), LfPut32(g_lf_room_state, 0x60, 0xFFFF), LfPut32(g_lf_room_state, 0x68, 0xFFFF);
    g_lift = Lift{}, g_lift_dead = 0;
}
static int LfAsked() { return Rd<int>(g_lf_states, 0x10); }
static LiftIn LfIn() {
    LiftIn in = {};
    in.guest = in.line = in.his_known = true, in.sam = g_lf_sam, in.now = Now(), in.mine = in.his = 200 | kWordHere, in.host[0] = 1000, in.host[1] = 200, in.host[2] = 30;
    return in;
}
static void LfRun(double seconds, const LiftIn& how) {
    LiftIn in = how;
    for (int i = 0; i < static_cast<int>(seconds * 10); ++i) g_time_ahead += g_echo.freq / 10, in.now = Now(), LiftStep(g_lift, in);
}
static bool LfTook(int number) {
    const BYTE* const a = g_lf_asked;
    return LfAsked() == 1 && a[8] == 9 && a[9] == 1 && a[0xA] == 9 && Rd<int>(a, 0x12) == number && Rd<int>(a, 0x16) == number && !Rd<uint64_t>(a, 0x1A) && !a[0x62] && !a[0x63] && !a[0x64];
}

static void LiftRehearsal(BYTE* img) {
    g_img = img;
    static NearPage page;
    if (!page.Allocate(img, g_echo.size)) return Check(false, "lift: no room for its hook near the game: nothing of it was tested");
    const LiftHook hook_was = g_lift_hook;
    const bool lift_was = g_lift_on;
    Check(lift_was && hook_was.on && hook_was.move.written, "lift: its hook is in the game's travel");
    g_lift_hook.move.Disable(), PrepareLift(page);
    if (!g_lift_on) printf("      (%s)\n", g_events[(g_events_written - 1) % kEvents]);
    Check(g_lift_on, "lift: the game's code is as it was read");
    bool off = true;
    for (uint32_t at : {kFastTravel, 0x13CD5A2u, 0x13C1BA3u, 0x13C1753u, 0x13C1805u, 0x13C19BCu, kMayTravel + 6, kFacilityThing + 13, 0xC07776u, kMenuResource + 7, kTravelMove + 3, 0x13C0676u, 0x13C181Cu, 0x13C04F6u}) {
        DWORD old;
        VirtualProtect(img + at, 1, PAGE_EXECUTE_READWRITE, &old), img[at] ^= 1;
        page.used = 0, PrepareLift(page), off = off && !g_lift_on;
        img[at] ^= 1, VirtualProtect(img + at, 1, old, &old);
    }
    Check(off, "lift: one byte of the game that differs, and only this part stays off");
    page.used = 0, PrepareLift(page), OpenLift();
    const bool table = Rd<BYTE*>(img, kTravelTable + 0x10) == img + 0x13C1BA0;
    Check(table, "lift: the travel state's table is where it was read");

    const uint32_t stands[] = {0x147D7A0, kGetFact};
    BYTE keep[2][14];
    for (int i = 0; i < 2; ++i) memcpy(keep[i], img + stands[i], 14);
    const BYTE busy_bytes[14] = {0x48, 0x83, 0xEC, 0x28, 0x48, 0x8B, 0x81, 0x48, 0x03, 0x00, 0x00, 0x48, 0x63, 0x89};
    BYTE busy_was[14];
    memcpy(busy_was, img + kIsLoading, 14), PutBack(img + kIsLoading, busy_bytes, 14);
    StandIn(0x147D7A0, reinterpret_cast<const void*>(&LfConnected)), StandIn(kGetFact, reinterpret_cast<const void*>(&LfFact));
    const struct { uint32_t at; const void* p; } globals[] = {
        {kBuildings, g_lf_m}, {kGameState, g_lf_gs}, {kSaveManager, g_lf_save}, {kStates, g_lf_states}, {kUiHolder, g_lf_ui}, {kFacts, g_lf_facts},
        {kAreaCoordinator, g_lf_co}, {kGameModule, g_lf_gm}, {kBaggage, g_lf_bag},
        {0x2C173C0, reinterpret_cast<const void*>(&TryAcquireSRWLockExclusive)}, {0x2C173E8, reinterpret_cast<const void*>(&AcquireSRWLockExclusive)}, {0x2C173F0, reinterpret_cast<const void*>(&ReleaseSRWLockExclusive)},
        {0x2C17418, reinterpret_cast<const void*>(&TryAcquireSRWLockShared)}, {0x2C173D8, reinterpret_cast<const void*>(&AcquireSRWLockShared)}, {0x2C173E0, reinterpret_cast<const void*>(&ReleaseSRWLockShared)}};
    constexpr int kGlobals = sizeof(globals) / sizeof(globals[0]);
    void* was[kGlobals];
    for (int i = 0; i < kGlobals; ++i) was[i] = Rd<void*>(img, globals[i].at), SetGlobal(globals[i].at, globals[i].p);
    const auto unsave_was = g_echo.unsave_mask.call_original;
    g_echo.unsave_mask.call_original = reinterpret_cast<decltype(g_echo.unsave_mask.call_original)>(&LfReasons);
    const auto log_was = g_log_now;
    g_log_now = &LfLog;
    const LONG64 ahead_was = g_time_ahead;
    g_lf_table[0x290 / 8] = img + 0x1289180;
    g_lf_wrong = 0;

    LfFresh();
    LfRun(0.9, LfIn());
    const bool calm = !LfAsked() && g_lift.phase == LiftPhase::Waits;
    LfRun(0.5, LfIn());
    const bool took = LfTook(303) && g_lift.phase == LiftPhase::Asked;
    Check(calm && took, "lift: after one quiet second (kLiftCalm) the game is asked once to take him to the big facility nearest the host");
    Check(LfSaid("the guest goes to facility 303 in region 200, 20 m from the host") && !LfSaid("he has not reached it yet") && g_lift.centres == 6 && g_lift.lists == 4 && g_lift.other_region == 1 && !g_lift.closed,
          "lift: no shelter, not the ship, none of another region");
    LfRun(2, LfIn());
    Put(g_lf_gs, 0x170, 1ull << 13), LfRun(1, LfIn());
    const bool way = g_lift.phase == LiftPhase::Travels;
    LiftIn loads = LfIn();
    loads.sam = nullptr, loads.mine = 200 | kWordScene, LfRun(20, loads);
    PutD(g_lf_sam, 0xE8, 1041), LfRun(1, LfIn());
    const bool still = g_lift.phase == LiftPhase::Travels;
    Put(g_lf_gs, 0x170, 0), LfRun(1, LfIn());
    Check(way && still && g_lift.phase == LiftPhase::Done && LfSaid("lift: arrived after") && LfSaid("the guest has arrived"), "lift: it is followed to its end, and the log says where he stands then");
    PutD(g_lf_sam, 0xE8, 3000), LfRun(200, LfIn());
    LiftIn gone = LfIn();
    gone.line = false, LfRun(5, gone), LfRun(20, LfIn());
    const bool once = LfAsked() == 1;
    LiftIn title = LfIn();
    title.title = true, title.sam = nullptr, LfRun(1, title), LfRun(5, LfIn());
    Check(once && LfAsked() == 1 && g_lift.phase == LiftPhase::Asked, "lift: once, also when the line breaks and comes back; after the title it is a new arrival");

    bool none = true;
    const auto never = [&](const char*, auto change) {
        LfFresh();
        LiftIn in = LfIn();
        change(in), LfRun(10, in);
        none = none && !LfAsked() && g_lift.phase != LiftPhase::Asked;
    };
    never("host", [](LiftIn& in) { in.guest = false; }), never("line", [](LiftIn& in) { in.line = false; }), never("me", [](LiftIn& in) { in.sam = nullptr; });
    never("his news", [](LiftIn& in) { in.his_known = false; }), never("his scene", [](LiftIn& in) { in.his |= kWordScene; }), never("he loads", [](LiftIn& in) { in.his |= kWordNoSteps; });
    never("he moves", [](LiftIn& in) { in.his |= kWordMoving; }), never("he is nowhere", [](LiftIn& in) { in.his = 200; }), never("no number", [](LiftIn& in) { in.host[1] = NAN; });
    Check(none, "lift: nothing for the host, without the other PC, or while one of the two is not in the world");
    LfFresh(), PutD(g_lf_sam, 0xE8, 1100), LfRun(10, LfIn());
    const bool near_him = !LfAsked() && g_lift.phase == LiftPhase::Done && LfSaid("already near the host");
    LfFresh(), PutD(g_lf_sam, 0xE8, 840), LfRun(10, LfIn());
    const bool not_near = LfTook(303);
    LfFresh(), PutD(g_lf_sam, 0xE8, 1170), LfRun(10, LfIn());
    const bool there = !LfAsked() && g_lift.phase == LiftPhase::Done && LfSaid("already at the facility");
    Check(near_him && not_near && there, "lift: not when he is within 150 m of the host or stands at that facility already");

    int held = 0, states = 0;
    for (int bit = 0; bit < 128; ++bit) {
        const bool of_first = bit < 64, fine = bit == 33 || bit == 35 || bit == 43 || bit == 44 || (bit >= 46 && bit <= 48) || bit == 52 || bit == 53 || bit == 60;
        const bool of_next = bit == 64 || bit == 67 || (bit >= 69 && bit <= 71) || bit == 74 || bit == 79 || bit == 84;
        if (of_first ? fine : !of_next) continue;
        for (size_t at : {0x160 + (of_first ? 0 : 8), 0x170 + (of_first ? 0 : 8)}) {
            LfFresh(), Put(g_lf_gs, at, 1ull << bit % 64), LfRun(5, LfIn());
            const bool waits = !LfAsked();
            Put(g_lf_gs, at, 0), LfRun(0.9, LfIn());
            const bool waits_on = !LfAsked();
            LfRun(0.5, LfIn()), ++states, held += waits && waits_on && LfAsked() == 1;
        }
    }
    LfFresh(), LfRun(0.8, LfIn()), Put(g_lf_gs, 0x160, 1ull << 29), LfRun(0.5, LfIn()), Put(g_lf_gs, 0x160, 0), LfRun(0.8, LfIn());
    const bool anew = !LfAsked();
    LfRun(0.5, LfIn());
    Check(anew && LfAsked() == 1, "lift: the quiet second begins again after every disturbance");
    Check(states == 124 && held == states, "lift: never out of a menu, a scene, a room, a boss fight, a loading or a death, and one quiet second after it");
    LfFresh(), Put(g_lf_gs, 0x160, 1ull << 60), LfRun(4, LfIn());
    Check(LfTook(303), "lift: near a camp of the enemies, with no fight going on, he is taken all the same");
    held = 0;
    for (int reason = 1; reason < 44; ++reason) LfFresh(), g_lf_why = 1ull << reason, LfRun(5, LfIn()), held += !LfAsked() && g_lift.reasons == g_lf_why, g_lf_why = 0, LfRun(4, LfIn()), held += LfAsked() == 1;
    Check(held == 86 && !g_lf_wrong, "lift: never in a vehicle, falling, in water, near enemies or BTs: every reason the game has against a save counts");
    bool waits = true;
    const auto wait = [&](auto set, auto clear) {
        LfFresh(), set(), LfRun(6, LfIn());
        const bool stood = !LfAsked() && g_lift.phase == LiftPhase::Waits;
        clear(), LfRun(4, LfIn()), waits = waits && stood && LfAsked() == 1;
    };
    wait([] { g_lf_states[0x40] = 1; }, [] { g_lf_states[0x40] = 0; }), wait([] { LfPut32(g_lf_state, 0x60, 0); }, [] { LfPut32(g_lf_state, 0x60, 0xFFFF); });
    wait([] { g_lf_more[0x55] = 1; }, [] { g_lf_more[0x55] = 0; }), wait([] { g_lf_state_list[9] = nullptr; }, [] { g_lf_state_list[9] = g_lf_state; });
    static BYTE ship[0x100];
    void* const ship_was = Rd<void*>(g_img, 0x623E5C0);
    memset(ship, 0, sizeof(ship)), SetGlobal(0x623E5C0, ship);
    wait([] { LfPut32(ship, 0xC0, 0x80); }, [] { LfPut32(ship, 0xC0, 0); }), wait([] { LfPut32(ship, 0xC0, 0x2000); }, [] { LfPut32(ship, 0xC0, 0); }), wait([] { ship[0xC8] = 1; }, [] { ship[0xC8] = 0; });
    SetGlobal(0x623E5C0, ship_was);
    Check(waits, "lift: not while the game would drop the travel without a word, and not while the DHV Magellan is on its way");
    bool early = true;
    for (int i = 0; i < 2; ++i) LfFresh(), g_lf_fact[i][0] = 0, LfRun(4, LfIn()), early = early && LfTook(303), g_lf_fact[i][0] = 1;
    Check(early, "lift: however early he is in his own story, also before it has given him fast travel, he is taken to the host");
    LfFresh();
    LiftIn leaves = LfIn();
    leaves.leaves = true;
    LfRun(6, leaves);
    const bool saves = !LfAsked();
    Check(saves, "lift: not while Disconnect is saving");

    LiftIn elsewhere = LfIn();
    elsewhere.his = 100 | kWordHere;
    LfFresh(), LfRun(4, elsewhere);
    const bool over_there = LfTook(305) && LfSaid("the guest goes to facility 305 in region 100, 40 m from the host; he is in region 200 now");
    LfFresh(), PutD(g_lf_sam, 0xE8, 1050), LfRun(4, elsewhere);
    const bool same_numbers = LfTook(305);
    Check(over_there && same_numbers, "lift: a host in another region: the guest goes to the facility nearest him there; the numbers of two regions are never compared");
    LfFresh(), LfRun(4, elsewhere);
    LiftIn trip = elsewhere;
    Put(g_lf_gs, 0x160, 0x20000C0002200ull), LfRun(1, trip);
    trip.sam = nullptr, trip.mine = 200 | kWordScene | kWordMoving, LfRun(4, trip);
    Put(g_lf_gs, 0x160, 0x1002000), trip.sam = g_lf_sam, trip.mine = 100 | kWordHere | kWordScene, PutD(g_lf_sam, 0xE8, 1060), LfRun(4, trip);
    const bool on_way = g_lift.phase == LiftPhase::Travels;
    Put(g_lf_gs, 0x160, 0x1000000), LfRun(1, trip);
    const bool on_way2 = g_lift.phase == LiftPhase::Travels;
    Put(g_lf_gs, 0x160, 0x40), LfRun(1, trip);
    Check(on_way && on_way2 && g_lift.phase == LiftPhase::Done && LfSaid("the guest has arrived") && LfSaid("of facility 305") && !LfSaid("NOT WHERE") && LfAsked() == 1,
          "lift: the way to another region is followed through its loading, step by step as in the guest's own log, to the travel spot there");
    LfFresh(), LfRun(4, elsewhere), Put(g_lf_gs, 0x160, 0x2000), LfRun(1, elsewhere), PutD(g_lf_sam, 0xE8, 1060), Put(g_lf_gs, 0x160, 0), LfRun(8, elsewhere);
    Check(LfAsked() == 1 && LfSaid("THE GUEST IS NOT WHERE THE GAME SHOULD HAVE PUT HIM"), "lift: a travel that ends in the region he came from is told, whatever its numbers");
    const auto away = [&](const char* why, auto set, auto clear) {
        LfFresh(), set(), LfRun(6, elsewhere);
        const bool stood = !LfAsked() && g_lift.phase == LiftPhase::Waits && LfSaid(why);
        clear(), LfRun(4, elsewhere);
        const bool good = stood && LfAsked() == 1 && LfTook(305);
        if (!good) printf("      (%s: stood %d, asked %d)\n%s", why, stood, LfAsked(), g_lf_log);
        return good;
    };
    const bool busy = away("changing a region", [] { LfPut32(g_lf_gm, 0x340, 1); }, [] { LfPut32(g_lf_gm, 0x340, 0); }) && away("changing a region", [] { LfPut32(g_lf_co, 0x30, 2); }, [] { LfPut32(g_lf_co, 0x30, 0); }) &&
                      away("changing a region", [] { g_lf_co[0xA8] = 0; }, [] { g_lf_co[0xA8] = 1; });
    const bool rule = away("no rule for his cargo", [] { g_lf_rule[1][0x20] = 5; }, [] { g_lf_rule[1][0x20] = 1; }) && away("no rule for his cargo", [] { g_lf_rule[1][0x22] = 200, g_lf_rule[1][0x23] = 0; }, [] { g_lf_rule[1][0x22] = 100; }) &&
                      away("no rule for his cargo", [] { SetGlobal(kBaggage, nullptr); }, [] { SetGlobal(kBaggage, g_lf_bag); }) && away("would delete his cargo", [] { g_lf_rule[1][0x50] = 1; }, [] { g_lf_rule[1][0x50] = 0; });
    const bool cart = away("a carrier", [] { LfPut32(g_lf_bag, 0x24460, 2), Put(g_lf_links[1], 8, reinterpret_cast<uint64_t>(g_lf_sam)); }, [] { Put(g_lf_links[1], 8, 0); }) &&
                      away("a carrier", [] { LfPut32(g_lf_bag, 0x24460, 2), Put(g_lf_links[1], 8, reinterpret_cast<uint64_t>(g_lf_sam)); }, [] { g_lf_rule[1][0x49] = 1; });
    Check(busy, "lift: another region: not while the game changes a region already, or would refuse the change");
    Check(rule, "lift: another region: not where the game has no rule for the cargo on that way (it would crash), or one that deletes it");
    Check(cart, "lift: another region: a carrier that hangs on him holds him back, unless the game takes it along");
    LfFresh(), LfPut32(g_lf_bag, 0x24460, 1), Put(g_lf_links[0], 8, reinterpret_cast<uint64_t>(g_lf_sam)), LfRun(6, LfIn());
    const bool near_cart = !LfAsked() && LfSaid("a carrier");
    Put(g_lf_links[0], 8, reinterpret_cast<uint64_t>(g_lf_job)), LfRun(4, LfIn());
    Check(near_cart && LfTook(303), "lift: in one region too: with a carrier on him he stays, and a carrier somewhere else is nobody's business");
    LfFresh(), g_lf_place[4].connected = false, LfRun(4, elsewhere);
    const bool unreached = LfTook(305) && LfSaid("in his own story he has not reached it yet");
    LfFresh(), g_lf_things[24] = nullptr, LfRun(10, elsewhere);
    const bool none_there = !LfAsked() && g_lift.phase == LiftPhase::Done && LfSaid("no facility is open to him in the host's region");
    Check(unreached && none_there, "lift: a facility of the host's region that his own story has not opened is good enough; where none stands he stays where he is, and the log says why");
    {
        const bool open_was = g_region200;
        LiftIn behind = LfIn();
        behind.mine = 100 | kWordHere;
        g_region200 = false, LfFresh(), g_lf_co[0x50] = 100, g_lf_rule[1][0x22] = g_lf_rule[1][0x23] = 0xFF, LfRun(6, behind);
        const bool closed_region = !LfAsked() && g_lift.phase == LiftPhase::Waits && LfSaid(kLiftClosed);
        g_region200 = true, LfRun(4, behind);
        Check(closed_region && LfTook(303), "lift: not into a region that this player has not reached yet; once it is open to him he is taken");
        g_region200 = open_was;
    }
    LiftIn beach = LfIn();
    beach.his = 500 | kWordHere;
    LfFresh(), LfRun(200, beach);
    const bool not_there = !LfAsked() && g_lift.phase == LiftPhase::Waits && LfSaid("no facilities");
    LfRun(4, LfIn());
    Check(not_there && LfTook(303), "lift: the host is where no facility is (a region of the story): the guest waits for him, and comes when he is back");
    LfFresh(), Put(g_lf_gs, 0x160, 1ull << 2), LfRun(300, LfIn());
    const bool in_menu = !LfAsked() && g_lift.phase == LiftPhase::Waits;
    Put(g_lf_gs, 0x160, 0), LfRun(4, LfIn());
    const bool after_menu = LfTook(303);
    LiftIn his_scene = LfIn();
    his_scene.his |= kWordScene;
    LfFresh(), LfRun(1, LfIn()), LfRun(300, his_scene), LfRun(4, LfIn());
    const bool after_scene = LfTook(303);
    LfFresh(), LfRun(1, LfIn()), LfRun(950, his_scene), LfRun(10, LfIn());
    const bool forgotten = !LfAsked() && g_lift.phase == LiftPhase::Done && LfSaid("too late now");
    Check(in_menu && after_menu && after_scene, "lift: a menu of his and a scene of the host do not use up the two minutes");
    Check(forgotten, "lift: a quarter of an hour after he joined he is left alone for good");
    LfFresh();
    for (auto& menu : g_lf_offers) menu[0][0x47] = menu[1][0x47] = 0;
    LfRun(4, LfIn());
    Check(LfTook(303) && !g_lift.lists, "lift: no facility has the mark of a Private Room: the nearest big one all the same");
    LfFresh(), g_lf_fact[1][0] = 0, g_lf_states[0x40] = 1, LfRun(4, LfIn());
    const bool facts = !LfAsked() && LfSaid("fast travel unlocked 1, allowed 0");
    g_lf_fact[1][0] = 1, g_lf_states[0x40] = 0;
    Check(facts, "lift: when something holds him back the log says too what the story's two facts about fast travel are");

    LfFresh(), g_lf_why = 8, LfRun(119, LfIn());
    const bool patient = g_lift.phase == LiftPhase::Waits;
    LfRun(3, LfIn()), g_lf_why = 0, LfRun(10, LfIn());
    const bool late = patient && !LfAsked() && g_lift.phase == LiftPhase::Done && LfSaid("no good moment in two free minutes");
    LfFresh();
    memset(g_lf_things, 0, sizeof(g_lf_things)), LfRun(10, LfIn());
    const bool closed = !LfAsked() && LfSaid("no facility is open to him in the host's region");
    LfFresh(), g_lf_kind_more[0x4E8] = 2, LfRun(10, LfIn());
    const bool built = LfTook(303) && LfSaid("in his own story he has not reached it yet");
    LfFresh(), g_lf_things[22] = nullptr, LfRun(10, LfIn());
    const bool next = LfTook(306) && g_lift.closed == 1 && LfSaid("in his own story he has not reached it yet");
    LfFresh(), g_lf_things[22] = g_lf_things[25] = nullptr, LfRun(10, LfIn());
    const bool after_next = LfTook(307) && g_lift.closed == 2 && !LfSaid("he has not reached it yet");
    LfFresh(), PutD(g_lf_thing[2], 0xF0, 1e9), LfRun(10, LfIn());
    const bool odd = LfTook(306);
    Check(late && closed && built && next && after_next && odd, "lift: after two minutes he is left alone; a facility that does not stand here gives way to the next; none at all: he stays and the log says why");
    LfFresh(), LfRun(4, LfIn()), LfRun(20, LfIn());
    const bool untaken = LfAsked() == 1 && LfSaid("THE GAME DID NOT TAKE THE TRAVEL");
    LfFresh(), LfRun(4, LfIn()), Put(g_lf_gs, 0x160, 1ull << 13), LfRun(125, LfIn());
    const bool endless = LfAsked() == 1 && LfSaid("THE TRAVEL HAS NOT ENDED");
    LfFresh(), LfRun(4, LfIn()), Put(g_lf_gs, 0x160, 1ull << 13), LfRun(1, LfIn()), Put(g_lf_gs, 0x160, 0), LfRun(1, LfIn());
    const bool lost = LfSaid("THE GUEST IS NOT WHERE THE GAME SHOULD HAVE PUT HIM");
    Check(untaken && endless && lost && !g_lf_wrong && !g_lift_dead, "lift: a travel that is not taken, does not end or ends elsewhere is told");

    {
        const bool two_was = g_two_pcs, open_was = g_pair.open, title_was = g_echo.on_title;
        const PairRole role_was = g_pair.wire.pair.role;
        const LineState seen_was = g_pair.seen;
        void *const sam_was = g_echo.sam_entity, *const model_was = g_echo.sam_model;
        Line* const play_was = g_net.play;
        static Line line;
        static BYTE region_of[0x100];
        const LONG64 count_was = g_echo.ring_count;
        void* const area_was = Rd<void*>(img, kAreaCoordinator);
        const PoseRecord pose_was = g_echo.ring[0];
        const LONG64 bits_was = g_echo.s.bits0;
        SetGlobal(kAreaCoordinator, region_of), region_of[0x50] = 200, region_of[0xA8] = 1;
        g_echo.sam_entity = g_lf_sam, g_echo.sam_model = g_lf_sam, g_echo.on_title = false, g_echo.s.bits0 = 0, g_net.play = &line, g_pair.open = true, g_echo.ring_count = 1;
        const auto run = [&](double seconds) {
            for (int i = 0; i < static_cast<int>(seconds * 10); ++i) {
                g_time_ahead += g_echo.freq / 10;
                line.state = LineState::Open, line.ready = true, line.his_word = 200 | kWordHere, line.his_word_at = ToMicro(Now()), g_echo.ring[0].qpc = Now();
                PutD(g_echo.ring[0].transform, 0, 1000), PutD(g_echo.ring[0].transform, 8, 200), PutD(g_echo.ring[0].transform, 16, 30);
                LiftStep(true);
            }
        };
        const auto as = [&](bool two, PairRole role, LineState seen) { return LfFresh(), g_two_pcs = two, g_pair.wire.pair.role = role, g_pair.seen = seen, run(6), LfAsked(); };
        const bool alone = !as(false, PairRole::Join, LineState::Open) && !as(true, PairRole::Host, LineState::Open) && !as(true, PairRole::Join, LineState::Calling);
        const bool joined = as(true, PairRole::Join, LineState::Open) == 1 && LfTook(303) && LfSaid("20 m from the host");
        LogLift();
        const bool logged = LfSaid("lift: asked | travels 1, facility 303, 20 m from the host");
        Check(alone && joined && logged, "lift: as the mod runs it: only on the PC that joined, with the other one really there, to the host's newest place");
        g_two_pcs = two_was, g_pair.open = open_was, g_echo.on_title = title_was, g_pair.wire.pair.role = role_was, g_pair.seen = seen_was, g_echo.sam_entity = sam_was, g_echo.sam_model = model_was;
        g_net.play = play_was, g_echo.ring_count = count_was, g_echo.ring[0] = pose_was, g_echo.s.bits0 = bits_was, SetGlobal(kAreaCoordinator, area_was);
    }
    Check(!g_lf_wrong && !g_lift_dead, "lift: the game's functions got what they expect, and nothing of it broke");

    for (int i = 0; i < kGlobals; ++i) SetGlobal(globals[i].at, was[i]);
    for (int i = 0; i < 2; ++i) PutBack(img + stands[i], keep[i], 14);
    PutBack(img + kIsLoading, busy_was, 14);
    g_lift_hook.move.Disable(), g_lift_hook = hook_was, g_lift_on = lift_was, OpenLift();
    g_echo.unsave_mask.call_original = unsave_was, g_log_now = log_was, g_time_ahead = ahead_was, g_lift = Lift{};
    g_event_count = g_event_left_out = 0;
}

static void ArriveRehearsal(BYTE* img) {
    const LONG64 f = g_echo.freq;
    LONG64 now = 1000 * f;
    Arriving a;
    const auto shown = [&](LONG64 bits, int step, double seconds) {
        int yes = 0, n = 0;
        for (; n < static_cast<int>(seconds * 10); ++n) now += f / 10, yes += Arrives(a, bits, step, now);
        return yes == n ? 1 : yes ? -1 : 0;
    };
    constexpr LONG64 kRoomBit = 1ll << 3, kSceneBit = 1ll << 6, kUnseenBit = 1ll << 7, kDeadBit = 1ll << 10, kLoadsBit = 1ll << 24, kAreasBit = 1ll << 31;
    constexpr int kNo = 0xFFFF;
    const bool way = !shown(0, kNo, 1) && !shown(kTravels | kAreasBit, kNo, 5) && !shown(kTravels | kLoadsBit, kNo, 5) && shown(kSceneBit, kNo, 14) == 1 && !shown(0, kNo, 1);
    Check(way, "arrival: hidden while he travels and loads; the scene in which he comes up is shown to the other PC");
    const bool gap = !shown(kTravels, kNo, 1) && !shown(0, kNo, 1) && shown(kSceneBit, kNo, 5) == 1 && !shown(0, kNo, 1);
    const bool long_one = !shown(kTravels, kNo, 1) && shown(kSceneBit, kNo, 14) == 1 && shown(kSceneBit, kNo, 2) == -1 && !shown(kSceneBit, kNo, 60);
    Check(gap && long_one, "arrival: also when the scene starts a moment later; for fifteen seconds at the most");
    const bool other = !shown(0, kNo, 5) && !shown(kSceneBit, kNo, 5) && !shown(kLoadsBit, kNo, 5) && !shown(kSceneBit, kNo, 5) && !shown(kTravels, kNo, 1) && !shown(0, kNo, 5) && !shown(kSceneBit, kNo, 5) && !shown(kTravels, kNo, 1) && !shown(kSceneBit | kDeadBit, kNo, 5) && !shown(kSceneBit, kNo, 5);
    Check(other, "arrival: no other scene is shown: not one of the story, not the one after a loading, not one later on, not one in which he dies");
    const bool bit7 = !shown(kTravels, kNo, 1) && shown(kSceneBit | kUnseenBit, kNo, 5) == 1 && !shown(0, kNo, 1) && !shown(kRoomBit, 3, 5) && shown(kRoomBit | kSceneBit | kUnseenBit, 5, 3) == 1 && shown(kSceneBit | kUnseenBit, kNo, 5) == 1 && !shown(0, kNo, 5);
    Check(bit7, "arrival: the scene is shown with bit 7 of the game's state as well, after a travel and out of a room");
    const bool room = !shown(kRoomBit | kSceneBit, 0, 2) && !shown(kRoomBit | kSceneBit, 1, 5) && !shown(kRoomBit, 3, 60) && shown(kRoomBit | kSceneBit, 5, 3) == 1 && shown(kSceneBit, kNo, 6) == 1 && !shown(0, kNo, 1) && !shown(kRoomBit, 3, 5);
    Check(room, "arrival: out of his Private Room: nothing of the room is shown, but the way out of it is, until its scene ends");
    const bool room_loads = !shown(kRoomBit, 3, 5) && shown(kRoomBit, 5, 1) == 1 && !shown(kLoadsBit, kNo, 5) && shown(kSceneBit, kNo, 5) == 1 && !shown(0, kNo, 5) && !shown(kSceneBit, kNo, 2);
    Check(room_loads, "arrival: also when the game loads the facility in between");

    {
        Staying st;
        double at[3] = {1000, 2000, 30};
        const auto seen_for = [&](LONG64 bits, int step, double seconds) {
            int yes = 0, n = 0;
            for (; n < static_cast<int>(seconds * 10); ++n) now += f / 10, yes += StaysHere(st, bits, step, at, now);
            return yes == n ? 1 : yes ? -1 : 0;
        };
        const bool fresh = !seen_for(kSceneBit, kNo, 2) && !seen_for(0, kNo, 1);
        const bool garage = seen_for(kSceneBit | kUnseenBit, kNo, 4) == 1 && seen_for(kSceneBit, kNo, 6) == 1 && !seen_for(0, kNo, 1);
        const bool backpack = seen_for(kSceneBit | kUnseenBit, kNo, 3.7) == 1 && !seen_for(0, kNo, 1);
        Check(fresh && garage && backpack, "short scenes: a vehicle out of the garage, a backpack put on: the other player sees him all the time, and never before he was free once");
        const bool too_long = seen_for(kSceneBit, kNo, 19) == 1 && seen_for(kSceneBit, kNo, 3) == -1 && !seen_for(kSceneBit, kNo, 60) && !seen_for(0, kNo, 1);
        const bool begins = seen_for(kSceneBit, kNo, 1) == 1;
        at[0] += 40;
        const bool away = begins && !seen_for(kSceneBit, kNo, 2);
        at[0] -= 40;
        const bool not_back = !seen_for(kSceneBit, kNo, 2) && !seen_for(0, kNo, 1);
        Check(too_long && away && not_back, "short scenes: a long one hides him after twenty seconds, one that takes him away at once, and he does not blink");
        const bool dies = !seen_for(1ll << 10, kNo, 1) && !seen_for(1ll << 10 | kSceneBit | kUnseenBit, kNo, 6) && !seen_for(kSceneBit, kNo, 6) && !seen_for(0, kNo, 1);
        const bool travels = !seen_for(kTravels, kNo, 1) && !seen_for(kSceneBit, kNo, 1) && !seen_for(0, kNo, 1) && !seen_for(kLoadsBit, kNo, 1) && !seen_for(0, kNo, 1);
        const bool goes_in = seen_for(kSceneBit, kNo, 2) == 1 && seen_for(kRoomBit | kSceneBit, 1, 3) == 1 && !seen_for(kRoomBit, 3, 30) && !seen_for(kRoomBit | kSceneBit, 5, 3) && !seen_for(0, kNo, 1);
        const bool unknown_room = !seen_for(kRoomBit, kNo, 5) && !seen_for(0, kNo, 1);
        Check(dies && travels && goes_in && unknown_room, "short scenes: not when he dies, travels or loads; on his way into a room he is seen until he is in it");
        const bool gone = seen_for(kSceneBit, kNo, 1) == 1 && !StaysHere(st, kSceneBit, kNo, nullptr, now) && !seen_for(kSceneBit, kNo, 1);
        Check(gone, "short scenes: no Sam in the world, nothing to be seen");
        seen_for(0, kNo, 1);
        const bool enters = seen_for(kRoomBit | kSceneBit, 1, 3) == 1;
        at[2] += 1;
        const bool sinks = seen_for(kRoomBit | kSceneBit, 1, 1) == 1;
        at[2] += 4;
        const bool pops = !seen_for(kRoomBit | kSceneBit, 1, 1);
        at[2] -= 5;
        Check(enters && sinks && pops && !seen_for(0, kNo, 1), "short scenes: the ride down is over and the game puts him back up for a moment: he is not seen popping up");
    }

    void *const states_was = Rd<void*>(img, kStates), *const co_was = Rd<void*>(img, kAreaCoordinator), *const gm_was = Rd<void*>(img, kGameModule), *const gs_was = Rd<void*>(img, kGameState), *const list_was = Rd<void*>(img, kPlayerList);
    const auto bits_was = g_echo.s.bits0, bits1_was = g_echo.s.bits1;
    const bool two_was = g_two_pcs, items_was = g_items.on;
    const LONG64 ahead_was = g_time_ahead;
    const auto log_was = g_log_now;
    void *const sam_was = g_echo.sam_entity, *const model_was = g_echo.sam_model;
    LfFresh(), g_log_now = &LfLog, SetGlobal(kStates, g_lf_states), SetGlobal(kAreaCoordinator, g_lf_co);
    DWORD old;
    VirtualProtect(img + 0x13CE9E8, 7, PAGE_EXECUTE_READWRITE, &old), img[0x13CE9EB] ^= 1;
    PrepareArrive();
    const bool off = !g_arrive_on;
    img[0x13CE9EB] ^= 1, VirtualProtect(img + 0x13CE9E8, 7, old, &old);
    PrepareArrive();
    Check(off && g_arrive_on, "arrival: the game's code is as it was read; one byte that differs, and only this part stays off");
    g_arrive = Arriving{}, g_room_watch = RoomWatch{}, g_arrive_dead = 0;
    const auto step = [&](LONG64 bits, int room_step, double seconds) {
        int yes = 0, n = 0;
        g_echo.s.bits0 = bits, LfPut32(g_lf_room_state, 0x60, static_cast<uint32_t>(room_step)), LfPut32(g_lf_room_state, 0x68, 0xFFFF);
        for (; n < static_cast<int>(seconds * 10); ++n) g_time_ahead += f / 10, g_event_count = 0, ArriveStep(g_lf_sam), yes += g_arriving;
        return yes == n ? 1 : yes ? -1 : 0;
    };
    g_two_pcs = true;
    const auto up = [&](double z) { PutD(g_lf_sam, 0xF8, z); };
    g_room_behind = RoomBehind{}, g_stay = Staying{};
    const bool inside = !step(kRoomBit, 3, 2) && !step(kRoomBit | kSceneBit, 5, 3) && !step(kSceneBit, kNo, 1);
    up(60);
    const bool glue = g_arrive_on && inside && step(kSceneBit, kNo, 2) == 1 && !step(0, kNo, 5);
    up(30);
    const bool told = LfSaid("room: step 3") && LfSaid("room: step 5") && LfSaid("room: step none") && LfSaid("Sam 3000.0 200.0 30.0");
    if (!(glue && told)) printf("      (glue %d, told %d)\n%s", glue, told, g_lf_log);
    Check(glue && told, "arrival: as the mod runs it, from the game's own Private Room state; the log tells each step of the room and where Sam is");
    g_lf_log[0] = 0;
    const int lines_from = g_events_written;
    step(kRoomBit, 3, 600);
    Check(g_events_written - lines_from < 5, "arrival: a long stay in the room does not fill the log");
    Put(g_lf_room_state, 0, 0);
    bool foreign = !step(kRoomBit | kSceneBit, 5, 3);
    up(60), foreign = foreign && !step(kSceneBit, kNo, 2), up(30);
    Put(g_lf_room_state, 0, reinterpret_cast<uint64_t>(img + kRoomTable)), step(0, kNo, 5);
    g_two_pcs = false;
    bool one = !step(kRoomBit, 3, 2) && !step(kRoomBit | kSceneBit, 5, 3);
    up(60), one = one && !step(kSceneBit, kNo, 2) && !g_arrive_dead, up(30);
    Check(foreign && one, "arrival: nothing on one PC, nor when the state is not the one that was read");
    step(0, kNo, 5), g_arrive_on = true;

    static BYTE state[0x10], sam[0x400], model[0x400], player[0x80], list[0x60];
    static BYTE* players[1];
    memset(sam, 0, sizeof(sam)), memset(model, 0, sizeof(model));
    players[0] = player, Put(player, 0x48, reinterpret_cast<uint64_t>(sam)), LfPut32(list, 0x38, 1), Put(list, 0x40, reinterpret_cast<uint64_t>(players));
    Put(sam, 0, reinterpret_cast<uint64_t>(img + kPlayerEntityVtable)), Put(sam, 0xC8, reinterpret_cast<uint64_t>(model)), Put(model, 0, reinterpret_cast<uint64_t>(img + kSkinnedModelVtable));
    Put(state, 0, reinterpret_cast<uint64_t>(img + kInGameVtable)), Put(g_lf_gm, 0x490, reinterpret_cast<uint64_t>(state));
    SetGlobal(kGameModule, g_lf_gm), SetGlobal(kGameState, g_lf_gs), SetGlobal(kPlayerList, list), StandIn(kIsLoading, reinterpret_cast<const void*>(&ClockNotLoading));
    g_items.on = false, g_echo.sam_entity = g_echo.sam_model = nullptr, g_echo.world_since = 0;
    const auto there_after = [&](LONG64 before, LONG64 then) {
        g_echo.sam_model = nullptr, g_echo.world_since = 0, LfPut32(list, 0x38, 0), Put(g_lf_gs, 0x160, static_cast<uint64_t>(before));
        for (int i = 0; i < 10; ++i) g_time_ahead += f / 10, Tick(state);
        LfPut32(list, 0x38, 1);
        for (int i = 0; i < 30; ++i) {
            g_time_ahead += f / 10, Tick(state);
            if (g_echo.sam_model) return -1.0;
        }
        Put(g_lf_gs, 0x160, static_cast<uint64_t>(then));
        for (int i = 1; i < 200; ++i) {
            g_time_ahead += f / 10, Tick(state);
            if (g_echo.sam_model == model) return i / 10.0;
        }
        return 99.0;
    };
    const double loaded = there_after(kLoadsBit, 0);
    g_arrive = Arriving{}, g_two_pcs = true;
    const double travelled = there_after(kTravels | kLoadsBit, kSceneBit);
    const bool seen = g_arriving;
    Put(g_lf_gs, 0x160, 0), Tick(state);
    const bool over = !g_arriving;
    g_two_pcs = false;
    const double again = there_after(kLoadsBit, 0);
    if (!(loaded > 6.5 && travelled > 0.4 && travelled < 1 && again > 6.5)) printf("      (after a loading %.1f s, after a travel %.1f s, after a loading again %.1f s)\n", loaded, travelled, again);
    Check(loaded > 6.5 && again > 6.5, "arrival: after a loading my Sam counts as in the world after ten seconds, as before");
    Check(seen && over, "arrival: the mod's own step finds out, each time, whether the other PC is to see the scene");
    Check(travelled > 0.4 && travelled < 1, "arrival: after the game's own travel he counts half a second after the game has let go of him, so the other PC can see him arrive");
    g_items.on = items_was, g_echo.sam_entity = sam_was, g_echo.sam_model = model_was, g_echo.world_since = 0;
    SetGlobal(kStates, states_was), SetGlobal(kAreaCoordinator, co_was), SetGlobal(kGameModule, gm_was), SetGlobal(kGameState, gs_was), SetGlobal(kPlayerList, list_was);
    g_two_pcs = two_was, g_time_ahead = ahead_was, g_echo.s.bits0 = bits_was, g_echo.s.bits1 = bits1_was, g_log_now = log_was, g_arriving = false;
    g_echo.last_tick = g_echo.tick_poses = 0, g_echo.stood_still = 0, g_echo.frozen = false, g_event_count = g_event_left_out = 0;
}
