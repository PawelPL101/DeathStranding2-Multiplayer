#pragma once

static BYTE g_mt_more[0xC0], g_mt_player[0x400], g_mt_entry[0x80], g_mt_players[0x60], g_mt_sam[0x400];
static BYTE* g_mt_list[1] = {g_mt_entry};
static double g_mt_put[3];
static float g_mt_turn[9];
static int g_mt_puts, g_mt_other, g_mt_odd;
static uint16_t g_mt_region;
static void MtPut(BYTE* player, const BYTE* place) { g_mt_odd += player != g_mt_player, memcpy(g_mt_put, place, 24), memcpy(g_mt_turn, place + 24, 36), ++g_mt_puts; }
static void MtOver(BYTE*, uint16_t region, BYTE why, const BYTE* place, int none, BYTE zero) { g_mt_odd += why != 1 || none != -1 || zero, g_mt_region = region, memcpy(g_mt_put, place, 24), memcpy(g_mt_turn, place + 24, 36), ++g_mt_other; }
static uint16_t MtRegion(uint16_t r) { return r; }

static BYTE g_mt_ship_m[0x100], g_mt_ship_root[0x40], g_mt_ship_scenes[0x40], g_mt_ship_entry[0x40], g_mt_ship_point[0x100], g_mt_ship_part[0x200];
static bool g_mt_ship;
static void MtNoShip() { g_mt_ship = false, SetGlobal(kShipManager, nullptr); }
static BYTE* MtShipNow() { return g_mt_ship ? g_mt_ship_point : nullptr; }
static void MtShipAt(double x, double y, double z, uint16_t region) {
    const double place[3] = {x, y, z};
    SetGlobal(kShipManager, g_mt_ship_m), g_mt_ship = true, Put(g_mt_ship_m, 0x10, reinterpret_cast<uint64_t>(g_mt_ship_root)), Put(g_mt_ship_root, 0x30, reinterpret_cast<uint64_t>(g_mt_ship_scenes)), Put(g_mt_ship_m, 0x30, reinterpret_cast<uint64_t>(g_mt_ship_part));
    Put(g_mt_ship_point, 0x40, reinterpret_cast<uint64_t>(g_mt_ship_entry)), memcpy(g_mt_ship_point + 0x48, &region, 2), memcpy(g_mt_ship_point + 0x50, place, 24), memcpy(g_mt_ship_part + 0x150, place, 24);
}

static void MeetRehearsal(BYTE* img) {
    g_img = img;
    const auto fn = [](auto f) { return reinterpret_cast<const void*>(f); };
    const struct { uint32_t at; const void* f; } stand[] = {{0x147D7A0, fn(&LfConnected)}, {kGetFact, fn(&LfFact)}, {0x120070, fn(&MtPut)}, {0x709CC0, fn(&MtOver)}, {0xBE5470, fn(&MtRegion)}, {0x1618C0, fn(&ScNothing)}, {kShipNow, fn(&MtShipNow)}};
    const struct { uint32_t at; const void* p; } global[] = {
        {kBuildings, g_lf_m}, {kGameState, g_lf_gs}, {kSaveManager, g_lf_save}, {kStates, g_lf_states}, {kUiHolder, g_lf_ui}, {kFacts, g_lf_facts}, {kAreaCoordinator, g_lf_co}, {kGameModule, g_lf_gm}, {kBaggage, g_lf_bag},
        {kPlayerList, g_mt_players}, {0x623E5C0, nullptr}, {0x2C173C0, fn(&TryAcquireSRWLockExclusive)}, {0x2C173E8, fn(&AcquireSRWLockExclusive)}, {0x2C173F0, fn(&ReleaseSRWLockExclusive)},
        {0x2C17418, fn(&TryAcquireSRWLockShared)}, {0x2C173D8, fn(&AcquireSRWLockShared)}, {0x2C173E0, fn(&ReleaseSRWLockShared)}};
    static BYTE code[ARRAYSIZE(stand)][14], kept[ARRAYSIZE(global)][8];
    const BYTE busy_bytes[14] = {0x48, 0x83, 0xEC, 0x28, 0x48, 0x8B, 0x81, 0x48, 0x03, 0x00, 0x00, 0x48, 0x63, 0x89};
    BYTE busy_was[14];
    memcpy(busy_was, img + kIsLoading, 14), PutBack(img + kIsLoading, busy_bytes, 14);
    for (size_t i = 0; i < ARRAYSIZE(stand); ++i) memcpy(code[i], img + stand[i].at, 14), StandIn(stand[i].at, stand[i].f);
    for (size_t i = 0; i < ARRAYSIZE(global); ++i) memcpy(kept[i], img + global[i].at, 8), SetGlobal(global[i].at, global[i].p);
    memset(g_mt_player, 0, sizeof(g_mt_player)), Put(g_mt_entry, 0x48, reinterpret_cast<uint64_t>(g_mt_player)), LfPut32(g_mt_players, 0x38, 1), Put(g_mt_players, 0x40, reinterpret_cast<uint64_t>(g_mt_list));
    g_lf_table[0x290 / 8] = img + 0x1289180, g_lf_wrong = 0;
    const auto unsave_was = g_echo.unsave_mask.call_original;
    const auto log_was = g_log_now;
    const LONG64 ahead_was = g_time_ahead, bits_was = g_echo.s.bits0, count_was = g_echo.ring_count;
    const bool two_was = g_two_pcs, open_was = g_pair.open, title_was = g_echo.on_title;
    const PairRole role_was = g_pair.wire.pair.role;
    const LineState seen_was = g_pair.seen;
    void *const sam_was = g_echo.sam_entity, *const model_was = g_echo.sam_model;
    Line* const play_was = g_net.play;
    const ShipOne ship_was = g_ship_one.mine[0];
    static PoseRecord pose_was;
    pose_was = g_echo.ring[0];
    static Line line;
    g_echo.unsave_mask.call_original = reinterpret_cast<decltype(g_echo.unsave_mask.call_original)>(&LfReasons), g_log_now = &LfLog;
    g_net.play = &line, g_pair.open = g_two_pcs = true, g_echo.on_title = false, g_echo.s.bits0 = 0, g_ship_one.mine[0] = {};
    g_echo.sam_entity = g_echo.sam_model = g_mt_sam, g_pair.seen = LineState::Open, line.state = LineState::Open, line.ready = true;

    const float straight[9] = {1, 0, 0, 0, 1, 0, 0, 0, 1};
    double at[3] = {};
    const auto stands = [&](double x, double y, double z) { at[0] = x, at[1] = y, at[2] = z, memcpy(g_mt_sam + 0xE8, at, 24), memcpy(g_mt_sam + 0x100, straight, 36); };
    const auto new_host = [&] { LfFresh(), g_spots = BesidePlaces{}, g_ship_one.mine[0] = {}, g_pair.wire.pair.role = PairRole::Host, g_lf_co[0x50] = 200, stands(1000, 200, 30); };
    const auto walk = [&](double seconds, double dx, double dy = 0, double dz = 0) {
        for (int i = 0; i < static_cast<int>(seconds * 10 + 0.5); ++i) g_time_ahead += g_echo.freq / 10, stands(at[0] + dx / 10, at[1] + dy / 10, at[2] + dz / 10), SpotStep(true);
    };
    const Beside& mine = g_spots.mine[0];
    const auto away = [&] { return mine.state == 2 ? Metres(mine.at, at) : -1.0; };
    new_host(), walk(20, 1.5);
    const bool behind = away() > 1.4 && away() < 12.1 && mine.at[0] < at[0] && mine.region == 200 && fabs(mine.at[2] - 30) < 0.01;
    new_host(), walk(5, 0);
    const bool still = mine.state == 2 && fabs(away() - kSpotApart) < 0.01 && fabs(mine.at[0] - at[0]) < 0.01 && mine.at[1] < at[1];
    Check(behind && still, "meet: the host's PC tells a place on his own trail, a few metres from him; when he has not moved, one close behind him");
    bool never = true;
    int held = 0;
    for (int reason = 1; reason < 44; ++reason) {
        new_host(), walk(12, 1.7);
        const double edge = at[0];
        g_lf_why = 1ull << reason, walk(18, 1.7), g_lf_why = 0;
        const bool bad = (kNotFirm >> reason & 1) != 0, stayed = mine.state == 2 && mine.at[0] <= edge;
        held += bad, never = never && stayed == bad;
        if (stayed != bad) printf("      (reason %d: %d)\n", reason, stayed);
    }
    Check(never && held == 22, "meet: no place where the game says vehicle, fall, water, poison, BTs, fight, rope, ladder, catapult: the last good one stays, as long as it is near");
    const auto lasts = [&](auto set, auto clear) {
        new_host(), walk(12, 1.7);
        const double edge = at[0];
        set(), walk(18, 1.7), clear();
        return mine.state == 2 && mine.at[0] <= edge;
    };
    bool other = lasts([] { g_ship_one.mine[0].state = 2, g_ship_one.mine[0].aboard = 1; }, [] { g_ship_one.mine[0] = {}; });
    for (int bit : {0, 2, 3, 5, 6, 13, 16, 24, 57}) other = other && lasts([&] { Put(g_lf_gs, 0x160, 1ull << bit); }, [] { Put(g_lf_gs, 0x160, 0); });
    Check(other, "meet: none aboard the DHV Magellan, in a menu, his map, the Private Room, a scene or a fight");
    new_host(), walk(12, 1.7), g_lf_why = 1ull << 3, walk(13, 25);
    Check(mine.state != 2, "meet: he has driven more than 280 metres (kSpotNear) from his last good place: he tells none");
    g_lf_why = 0, walk(5, 1.7);
    Check(mine.state == 2 && away() < 13, "meet: he stands on the ground again: a new one, seconds later");
    new_host(), walk(12, 1.7), stands(at[0] + 40, at[1], at[2] + 30), walk(0.5, 0), stands(at[0] + 40, at[1], at[2]), walk(0.5, 0);
    Check(mine.state == 2 && mine.at[2] < 31 && mine.at[0] < 1021, "meet: a jump of the game (a travel, a fall that begins) leaves no place on the way");
    new_host(), walk(12, 1.7), g_lf_co[0x50] = 100, walk(0.5, 0);
    const bool other_region = mine.state != 2;
    walk(5, 1.7);
    Check(other_region && mine.state == 2 && mine.region == 100, "meet: another region: the old places are forgotten");
    const auto flat = [&] { return sqrt((mine.at[0] - 1000) * (mine.at[0] - 1000) + (mine.at[1] - 200) * (mine.at[1] - 200)); };
    new_host(), MtShipAt(1000, 200, 90, 200), walk(12, 1.7), walk(12, -1.7);
    const bool none_under = mine.state != 2;
    walk(60, 1.7);
    const bool beside_it = mine.state == 2 && flat() >= 65 && away() < 13;
    MtNoShip(), new_host(), walk(12, 1.7);
    const bool had = mine.state == 2;
    MtShipAt(1000, 200, 30, 200), walk(0.5, 0);
    const bool taken_back = mine.state != 2;
    MtNoShip(), new_host(), MtShipAt(1000, 200, 30, 200), stands(1000, 200, 45), walk(12, 1.7), MtNoShip(), walk(0.5, 0);
    const bool no_deck = mine.state != 2;
    new_host(), MtShipAt(1000, 200, 30, 100), walk(12, 1.7);
    const bool elsewhere = mine.state == 2;
    MtNoShip();
    if (!(none_under && beside_it && had && taken_back && no_deck && elsewhere)) printf("      (ship: %d %d %d %d %d %d, %.0f m)\n", none_under, beside_it, had, taken_back, no_deck, elsewhere, flat());
    Check(none_under && beside_it, "meet: no place under the DHV Magellan is told, floating or landed; from 65 m beside it there is one again");
    Check(had && taken_back, "meet: the ship comes down where a place was told: that place is taken back at once");
    Check(no_deck && elsewhere, "meet: its deck is never ground, not after it has flown off either; a ship in the other region is in nobody's way");
    new_host(), g_two_pcs = false, walk(12, 1.7);
    const bool alone = mine.state != 2 && !g_spots.kept;
    g_two_pcs = true, g_pair.wire.pair.role = PairRole::Join, walk(12, 1.7);
    Check(alone && mine.state != 2, "meet: nobody on the line, or I am the guest: nothing is noted and nothing is told");
    {
        static Tables out, in;
        out = {}, in = {};
        const TableSet kept_set = g_net.mine;
        static Shell shells[kShells];
        if (!g_net.mine.shells) g_net.mine = Played(), g_net.mine.shells = shells;
        SetTables(&out, g_net.mine), SetTables(&in, Played());
        g_net.mine = kept_set;
        const bool ends = out.tables == kStrangerTable + 1 && in.tables == kStrangerTable + 1 && out.table[kSpotTable].first == reinterpret_cast<BYTE*>(g_spots.mine) && in.table[kSpotTable].first == reinterpret_cast<BYTE*>(g_spots.his);
        Beside odd = {};
        odd.region = 200, odd.at[0] = 5, memcpy(odd.turn, straight, 36);
        const Table& t = out.table[kSpotTable];
        const auto good = [&] { return ends && t.good(t, reinterpret_cast<const BYTE*>(&odd)); };
        bool refuses = good();
        odd.at[1] = NAN, refuses = refuses && !good(), odd.at[1] = 1e6, refuses = refuses && !good(), odd.at[1] = 0, odd.region = 300, refuses = refuses && !good(), odd.region = 100, odd.turn[4] = 0, refuses = refuses && !good();
        Check(ends && refuses, "meet: list 60 is the last one of both sides; a place that is no number, in no region of the game or without a turn is refused");
    }

    const auto far_world = [&](uint16_t guests) {
        LfFresh(), LfPut32(g_lf_m, 0x30, 0);
        for (int i = 0; i < 8; ++i) g_lf_place[i] = {};
        LfAdd(0, {305, 0, 100, 3443, true, true, true, 1});
        PutD(g_lf_sam, 0xE8, 9000), g_lf_co[0x50] = static_cast<BYTE>(guests), g_mt_puts = g_mt_other = g_mt_odd = 0, g_mt_region = 0;
    };
    static Beside place;
    LiftIn in = {};
    const auto news = [&](double host, uint16_t mine_at) {
        in = LfIn(), in.mine = mine_at | kWordHere, in.his = 100 | kWordHere, in.host[0] = host;
        place = {2, 100, 0, {host - 3, 201, 30.5}, {0, 1, 0, -1, 0, 0, 0, 0, 1}, 0}, in.spot = &place;
    };
    const auto moves = [&] {
        Put(g_lf_gs, 0x170, 1ull << 13), LfRun(1, in);
        memset(g_mt_more, 0, sizeof(g_mt_more)), memcpy(g_mt_more + 0x58, g_lf_thing[0] + 0xF0, 0x3C), g_mt_more[0x98] = 100;
        reinterpret_cast<void (*)(BYTE*)>(img + kTravelMove)(g_mt_more);
    };
    const auto arrives = [&](double x) { PutD(g_lf_sam, 0xE8, x), Put(g_lf_gs, 0x170, 0), LfPut32(g_lf_states, 0x10, 0), in.mine = 100 | kWordHere, LfRun(1, in); };
    const auto beside_him = [&](double host) { return g_mt_put[0] == host - 3 && g_mt_put[1] == 201 && g_mt_put[2] == 30.5 && g_mt_turn[1] == 1 && g_mt_turn[3] == -1; };
    for (uint16_t from : {uint16_t{200}, uint16_t{100}}) {
        far_world(from), news(1000, from), LfRun(4, in);
        const bool took = LfTook(305) && LfSaid("beside him");
        moves();
        const bool there = beside_him(1000) && g_mt_puts == (from == 100) && g_mt_other == (from == 200) && !g_mt_odd && (from == 100 || g_mt_region == 100);
        arrives(997);
        Check(took && there && g_lift.phase == LiftPhase::Done && LfSaid("the guest has arrived"), from == 200 ? "meet: the facility is 2463 m from the host, in another region: the game loads for the place beside him, and moves him there" : "meet: the same in one region");
    }
    far_world(200), news(1000, 200), LfRun(4, in), news(1090, 200), LfRun(1, in), moves();
    Check(beside_him(1090), "meet: the host walks on while the screen gets black: the newest place counts");
    far_world(200), news(1000, 200), LfRun(4, in), moves(), news(1700, 200), arrives(997);
    const bool once_more = g_lift.phase == LiftPhase::Waits && LfSaid("one more try");
    LfRun(4, in);
    const bool second = LfTook(305);
    g_lf_co[0x50] = 100, moves();
    const bool nearer = beside_him(1700);
    news(3000, 100), arrives(1697), LfRun(30, in);
    Check(once_more && second && nearer && !LfAsked() && g_lift.phase == LiftPhase::Done, "meet: the host was 700 m farther when he came out: one more try, beside him; and never a third");
    far_world(200), news(1000, 200), LfRun(4, in), moves(), arrives(2900), news(2960, 100), in.spot = nullptr, LfRun(10, in);
    Check(!LfAsked() && g_lift.phase == LiftPhase::Done, "meet: he came out in the wrong place, and the host has come to him: no second travel");
    far_world(200), news(1000, 200), in.spot = nullptr, LfRun(4, in);
    const bool waits = !LfAsked() && g_lift.phase == LiftPhase::Waits && !strncmp(g_lift.why, "the host stands nowhere", 23);
    news(1000, 200), LfRun(4, in);
    Check(waits && LfTook(305) && LfSaid("beside him"), "meet: the host drives, flies or swims: the guest waits, and comes when there is a place");
    far_world(200), news(1000, 200), in.spot = nullptr, LfRun(20, in);
    const bool facility = LfTook(305) && LfSaid("the facility first");
    moves();
    const bool its_own = g_mt_put[0] == 3463;
    news(1000, 200), arrives(3463), LfRun(4, in);
    const bool then = LfTook(305);
    g_lf_co[0x50] = 100, moves();
    Check(facility && its_own && then && beside_him(1000), "meet: after five seconds without a place: the facility, and beside him as soon as there is one");
    far_world(200), news(3300, 200), LfRun(4, in), moves();
    const bool lift = LfTook(305) && !LfSaid("beside him") && g_mt_put[0] == 3463;
    far_world(200), news(1000, 200), LfRun(4, in);
    memset(g_mt_more, 0, sizeof(g_mt_more)), memcpy(g_mt_more + 0x58, g_lf_thing[0] + 0xF0, 0x3C), PutD(g_mt_more, 0x58, 8000), g_mt_more[0x98] = 100;
    reinterpret_cast<void (*)(BYTE*)>(img + kTravelMove)(g_mt_more);
    const bool foreign = g_mt_put[0] == 8000;
    g_lift = Lift{}, PutD(g_mt_more, 0x58, 3463), reinterpret_cast<void (*)(BYTE*)>(img + kTravelMove)(g_mt_more);
    Check(lift && foreign && g_mt_put[0] == 3463, "meet: a facility within 300 m of the host is his way as ever; the game's move of any other travel is not touched");
    far_world(200), g_pair.wire.pair.role = PairRole::Join, g_echo.sam_entity = g_echo.sam_model = g_lf_sam, g_echo.ring_count = 1;
    const auto outer = [&](double seconds) {
        for (int i = 0; i < static_cast<int>(seconds * 10); ++i) {
            g_time_ahead += g_echo.freq / 10, line.his_word = 100 | kWordHere, line.his_word_at = ToMicro(Now()), g_echo.ring[0].qpc = Now();
            PutD(g_echo.ring[0].transform, 0, 1000), PutD(g_echo.ring[0].transform, 8, 200), PutD(g_echo.ring[0].transform, 16, 30), LiftStep(true);
        }
    };
    news(1000, 200), g_spots.his[0] = place, g_spots.his[0].region = 200, outer(2);
    const bool region_differs = !LfAsked();
    g_spots.his[0] = place, g_spots.his[0].at[0] = 1500, outer(1);
    const bool too_far = !LfAsked();
    g_spots.his[0] = place, g_spots.his[0].state = 1, outer(1);
    const bool not_ready = !LfAsked();
    g_spots.his[0] = place, outer(1);
    const bool at_once = LfAsked() == 1;
    moves();
    Check(at_once && region_differs && too_far && not_ready && beside_him(1000), "meet: as the mod runs it: only a place that is told, in the host's region and near him");
    Check(!g_lf_wrong && !g_lift_dead && !g_spots.dead && !g_mt_odd, "meet: the game's functions got what they expect, and nothing of it broke");

    g_spots = BesidePlaces{}, g_lift = Lift{}, g_ship_one.mine[0] = ship_was;
    for (size_t i = 0; i < ARRAYSIZE(stand); ++i) PutBack(img + stand[i].at, code[i], 14);
    PutBack(img + kIsLoading, busy_was, 14);
    for (size_t i = 0; i < ARRAYSIZE(global); ++i) SetGlobal(global[i].at, Rd<void*>(kept[i], 0));
    g_echo.unsave_mask.call_original = unsave_was, g_log_now = log_was, g_time_ahead = ahead_was, g_echo.s.bits0 = bits_was, g_echo.ring_count = count_was, g_echo.ring[0] = pose_was;
    g_two_pcs = two_was, g_pair.open = open_was, g_echo.on_title = title_was, g_pair.wire.pair.role = role_was, g_pair.seen = seen_was, g_net.play = play_was, g_echo.sam_entity = sam_was, g_echo.sam_model = model_was;
    g_event_count = g_event_left_out = 0;
}
