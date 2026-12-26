#pragma once

struct SePc {
    Lift lift;
    Line line;
    PoseRecord his;
    BYTE sam[0x400], gs[0x200];
    LONG64 bits;
    double at[3];
    uint16_t region;
    bool world, moving, runs;
#ifndef MEET_52
    BesidePlaces spots;
#endif
};
struct SeWay { const char* what; bool drawn, window, impatient; int does; };
static SePc g_se[2];
static BYTE g_se_player[0x400], g_se_players[0x60], g_se_more[0xC0], g_se_screen[0x200], g_se_feed[0x1000], g_se_clock[0x1000];
static BYTE* g_se_player_list[1];
static int g_se_puts, g_se_odd;
static double g_se_put[3];
static uint16_t g_se_put_region;
static void SePut(BYTE* player, const BYTE* place) { g_se_odd += player != g_se_player, memcpy(g_se_put, place, 24), g_se_put_region = g_se[1].region, ++g_se_puts; }
static void SeOver(BYTE*, uint16_t region, BYTE why, const BYTE* place, int none, BYTE zero) { g_se_odd += why != 1 || none != -1 || zero, memcpy(g_se_put, place, 24), g_se_put_region = region, ++g_se_puts; }
static uint16_t SeRegion(uint16_t r) { return r; }
constexpr double SeAt(int minute, double second) { return (minute - 49) * 60 + second - 24; }

struct SeEnd { double metres; int asked, yes, seen; bool flew, waits_told, alone, clean; };
static SeEnd SePlay(BYTE* img, const SeWay& w) {
    static ScPc pc[2];
    static Tables out[2], in[2];
    static Courier way[2], back[2];
    static BYTE empty[8], lists[2][72];
    LfFresh();
    g_lf_place[6] = g_lf_place[7] = {};
    LfPut32(g_lf_m, 0x30, 0);
    LfAdd(0, {305, 0, 100, 3443, true, true, true, 1});
    LfAdd(1, {303, 0, 200, 5200, true, true, true, 1});
    g_lf_co[0xA8] = 1, g_se_puts = g_se_odd = 0;
    uint32_t thrown = 7;
    const auto dice = [&] { return thrown = thrown * 1664525 + 1013904223, thrown >> 16; };
    for (int i = 0; i < 2; ++i) {
        ScPc& p = pc[i];
        memset(static_cast<void*>(&p), 0, sizeof(p)), new (&p.course) Course, new (&p.ones) ShipOnes;
        p.course.ways.same = &ScSame, p.course.ways.point = &ScPoint, p.course.ways.point_of = &ScPointOf, p.course.ways.may = p.course.ways.may_ask = &ScMay, p.course.ways.commit = &ScCommit;
        p.course.ways.may_follow = [](const BYTE*, const char** why) { return *why = "", true; };
        ScWindowReady(p), p.going = -1, p.world = p.may = true, p.host = !i, p.m[0xD0] = 0x55, p.no_window = !w.window;
        Put(p.m, 0x10, reinterpret_cast<uint64_t>(p.res)), Put(p.res, 0x40, reinterpret_cast<uint64_t>(p.rooms));
        Put(p.listener, 0, reinterpret_cast<uint64_t>(img + 0x32C1D40)), Put(p.listener, 0x10, reinterpret_cast<uint64_t>(p.page)), Put(p.button, 0x130, reinterpret_cast<uint64_t>(p.listener)), Put(p.button, 0x58, reinterpret_cast<uint64_t>(p.page_res));
        Put(p.page, 0xB0, reinterpret_cast<uint64_t>(p.menu)), Put(p.page, 0x58, reinterpret_cast<uint64_t>(p.page_res)), Put(p.input, 0xA0, reinterpret_cast<uint64_t>(p.box)), Put(p.input, 0xD0, reinterpret_cast<uint64_t>(p.keys));
        Put(p.holder, 0, reinterpret_cast<uint64_t>(p.ui)), Put(p.holder, 0x90, reinterpret_cast<uint64_t>(p.fader)), Put(p.holder, 0xD8, reinterpret_cast<uint64_t>(p.pressed)), Put(p.holder, 0xD0, reinterpret_cast<uint64_t>(g_lf_resident)), p.fader[0x10] = 7;
        Put(lists[i], 48, reinterpret_cast<uint64_t>(p.menu)), Put(p.ui, 0x19C0, reinterpret_cast<uint64_t>(lists[i])), Put(p.ui, 0x19B8, reinterpret_cast<uint64_t>(p.root)), p.root[0x18] = 1, Put(p.root, 0x10, reinterpret_cast<uint64_t>(p.look));
        SePc& s = g_se[i];
        s.lift = Lift{}, s.line.~Line(), new (&s.line) Line, s.his = {}, s.bits = 0, s.world = !i, s.moving = false, s.region = static_cast<uint16_t>(i ? 200 : 100);
        s.at[0] = i ? 5000 : 1000, s.at[1] = 200, s.at[2] = 30;
#ifndef MEET_52
        s.spots = BesidePlaces{};
#endif
    }
    pc[1].at = 2;
    const LONG64 begins = Now();
    bool line = true;
    for (int i = 0; i < 2; ++i) {
        const int j = 1 - i;
        out[i] = {}, in[i] = {}, way[i] = {}, back[i] = {};
        for (Tables* t : {&out[i], &in[i]}) {
            for (int k = 0; k < 17; ++k) t->table[k].first = empty, t->table[k].stride = 8, t->table[k].slots = 1, t->table[k].live = [](const Table&, const BYTE*, int, uint64_t* key) { return *key = 0, false; };
            t->tables = 17;
        }
        SetShipOneTableAt(&out[i], pc[i].ones.mine, &pc[i].ones), SetShipOneTableAt(&in[i], pc[j].ones.his, &pc[j].ones);
#ifndef MEET_52
        SetSpotTableAt(&out[i], g_se[i].spots.mine, &g_se[i].spots), SetSpotTableAt(&in[i], g_se[j].spots.his, &g_se[j].spots);
#endif
        g_se_odd += !OpenTables(&out[i]) || !OpenTables(&in[i]) || !OpenCourier(&way[i]) || !OpenCourier(&back[i]);
    }
    const auto play = [&](int i, auto f) {
        ScPc& p = pc[i];
        SePc& s = g_se[i];
        g_sc = &p, g_course = p.course, g_ship_one = p.ones, g_lift = s.lift;
        SetGlobal(kShipManager, p.m), SetGlobal(kMenuInput, p.input), SetGlobal(kUiHolder, p.holder), SetGlobal(kButtons, p.pressed), SetGlobal(kGameState, s.gs);
        const LONG64 bits = s.bits | (p.open ? 0x40000220ll : 0) | (p.in_map ? 0x40000220ll : p.in_menu ? 0x40000004ll : 0);
        memset(s.gs, 0, sizeof(s.gs)), Put(s.gs, 0x160, static_cast<uint64_t>(bits));
        memcpy(s.sam + 0xE8, s.at, 24);
        const float straight[9] = {1, 0, 0, 0, 1, 0, 0, 0, 1};
        memcpy(s.sam + 0x100, straight, 36);
        g_echo.s.bits0 = bits, g_echo.sam_entity = s.sam, g_echo.sam_model = s.world ? s.sam : nullptr, g_lf_co[0x50] = static_cast<BYTE>(s.region);
        g_pair.wire.pair.role = i ? PairRole::Join : PairRole::Host, g_pair.seen = line ? LineState::Open : LineState::Calling, s.line.state = g_pair.seen, s.line.ready = line, g_net.play = &s.line;
        g_echo.ring_count = 1, g_echo.ring[0] = s.his;
#ifndef MEET_52
        g_spots = s.spots, g_course_window = p.obj, g_course_pressed = p.answer;
#endif
        f(p, s);
#ifndef MEET_52
        s.spots = g_spots, p.obj = g_course_window, p.answer = g_course_pressed;
#endif
        p.course = g_course, p.ones = g_ship_one, s.lift = g_lift;
    };
    const auto question = [&](int i) { return Rd<uint64_t>(pc[i].box, 0x48) != 0; };
    const auto press = [&](int i, bool yes) { play(i, [&](ScPc& p, SePc&) { if (Rd<uint64_t>(p.box, 0x48)) reinterpret_cast<void (*)(BYTE*)>(img + (yes ? 0x1516CA0 : 0x1516C40))(p.button); }); };
    constexpr double kAsks[3][2] = {{SeAt(51, 23.367), SeAt(51, 25.611)}, {SeAt(52, 22.835), SeAt(52, 29.561)}, {SeAt(52, 31.264), SeAt(52, 32.862)}};
    constexpr double kHisPauses[4][2] = {{SeAt(51, 25), SeAt(51, 30)}, {SeAt(52, 5), SeAt(52, 8)}, {SeAt(52, 20), SeAt(52, 24)}, {SeAt(52, 30), SeAt(52, 34)}};
    constexpr double kMyPauses[2][2] = {{SeAt(50, 50), SeAt(50, 53)}, {SeAt(51, 50), SeAt(51, 53)}}, kMyMaps[2][2] = {{SeAt(50, 55), SeAt(50, 58)}, {SeAt(51, 34), SeAt(51, 38)}};
    const auto within = [](double t, const double (&a)[2]) { return t >= a[0] && t < a[1]; };
    SeEnd end = {};
    end.metres = -1;
    int travel = 0, commits = 0, before = 0, by_mod = 0;
    double travel_at = 0, seen_at = -1, down_at = -1, map_until = -1, pause_until = -1, alone_at = 0;
    int lines_seen = 0, windows_seen = 0, reacts = 0;
    bool asked[4] = {}, over[3] = {}, gone = false, tip_down = false, was_down = false;
    for (int s = 0; s < 272 * 60; ++s) {
        const double t = s / 60.0;
        g_time_ahead += (begins + static_cast<LONG64>(t * static_cast<double>(g_echo.freq)) - Now());
        ScPc &host = pc[0], &guest = pc[1];
        SePc &h = g_se[0], &g = g_se[1];
        host.aboard = within(t, {SeAt(51, 12.9), SeAt(51, 45.9)}) || t >= SeAt(52, 3.8);
        host.in_menu = within(t, kMyPauses[0]) || within(t, kMyPauses[1]) || within(t, kMyMaps[0]) || within(t, kMyMaps[1]), host.in_map = within(t, kMyMaps[0]) || within(t, kMyMaps[1]);
        if (!host.in_menu && !host.open && !host.aboard) h.at[0] = 1000 + 20 * sin(t / 12), h.at[1] = 200 + 20 * cos(t / 12);
        h.at[2] = host.aboard ? 34 : 30;
        if (!travel) {
            g.world = t >= SeAt(49, 45), g.bits = g.world ? 0 : 1ll << 6 | 1ll << 24;
            guest.aboard = within(t, {SeAt(49, 45), SeAt(49, 50)});
            pause_until = t < SeAt(50, 10.5) && t >= SeAt(49, 45) ? t + 1 : pause_until;
            if (LfAsked()) travel = 1, travel_at = t, guest.aboard = false;
        } else {
            const double since = t - travel_at;
            if (travel == 1 && since > 0.3) travel = 2, g.bits = kTravels;
            if (travel == 2 && since > 1.5) {
                travel = 3;
                memset(g_se_more, 0, sizeof(g_se_more));
                for (int k = 0; k < 2; ++k)
                    if (g_lf_place[k].number == Rd<int>(g_lf_asked, 0x12)) memcpy(g_se_more + 0x58, g_lf_thing[k] + 0xF0, 0x3C), g_se_more[0x98] = static_cast<BYTE>(g_lf_place[k].region);
                play(1, [&](ScPc&, SePc&) { reinterpret_cast<void (*)(BYTE*)>(img + 0x13C0390)(g_se_more); });
                g.bits = kTravels | 1ll << 24 | (g_se_put_region != g.region ? 1ll << 31 : 0), g.moving = g_se_put_region != g.region, g.world = false;
            }
            if (travel == 3 && since > 6.5) travel = 4, memcpy(g.at, g_se_put, 24), g.region = g_se_put_region, g.moving = false, g.world = true, g.bits = 1ll << 6;
            if (travel == 4 && since > 12) {
                travel = 5, g.bits = 0, guest.at = guest.going < 0 ? 0 : guest.at;
                if (end.metres < 0) end.metres = Metres(g.at, h.at);
                LfPut32(g_lf_states, 0x10, 0);
            }
            if (travel == 5 && LfAsked()) travel = 1, travel_at = t;
        }
        guest.in_menu = guest.in_map = false;
        for (const auto& a : kHisPauses) if (!commits && within(t, a)) guest.in_menu = true, guest.in_map = w.does == 3 || w.does == 4;
        if (w.does == 4 && !commits && within(t, {SeAt(51, 19), SeAt(51, 31)})) guest.in_menu = guest.in_map = true;
        if (t < pause_until || t < map_until) guest.in_menu = true, guest.in_map = guest.in_map || t < map_until;
        if (guest.window) guest.in_menu = guest.in_map = false;
        const int words = guest.lines - lines_seen;
        if (seen_at < 0 && ((w.drawn && words && !guest.in_menu) || guest.windows > windows_seen)) seen_at = t, ++end.seen;
        lines_seen = guest.lines, windows_seen = guest.windows;
        bool down = false;
        if (seen_at >= 0 && t > seen_at + 1.5) {
            if (guest.window) play(1, [](ScPc& p, SePc&) { ScAnswer(p, true); }), seen_at = -1, ++reacts;
            else if (w.does == 1 || w.does == 2) down = true, down_at = down_at < 0 ? t : down_at;
            else seen_at = -1;
            if (down && t - down_at > (w.does == 1 ? 0.2 : 1.6)) down = false, seen_at = down_at = -1, ++reacts;
        }
        if (guest.in_menu || guest.window) down = false;
        if (down && !was_down) tip_down = guest.course.tip, map_until = tip_down ? map_until : t + 3;
        if (!down && was_down && tip_down && w.does == 1) map_until = t + 3;
        if (down && was_down && w.does == 2 && down_at >= 0 && t - down_at > 0.99 && !(pause_until > t)) pause_until = t + 3;
        was_down = down, Put32(guest.pressed, 0x1990, down ? 0x40000000 : 0);
        for (int k = 0; k < 3; ++k) {
            if (!asked[k] && t >= kAsks[k][0] - 0.1 && !gone) {
                asked[k] = true;
                if (host.commits) { over[k] = true; continue; }
                ScPick(host, 1), ++end.asked, host.box_says[0] = 0;
            } else if (asked[k] && !over[k] && t >= kAsks[k][0] && t < kAsks[k][0] + 1 / 59.0 && question(0) && !strstr(host.box_says, "Waiting")) press(0, true), end.waits_told = end.waits_told || strstr(host.box_says, "Waiting for");
            const bool reads = strstr(host.box_says, "Waiting for") != nullptr;
            if (asked[k] && !over[k] && t >= kAsks[k][1]) {
                if (!question(0)) over[k] = true, host.open = host.open && host.commits + (host.going >= 0) + (host.menu[0x20] & 1);
                else if (w.impatient || !reads) press(0, false), over[k] = true, host.open = false;
            }
        }
        const bool silent = t >= SeAt(52, 39);
        if (!gone && t >= SeAt(52, 43.832)) {
            gone = true, line = false, pc[0].ones.his[0] = {}, pc[1].ones.his[0] = {};
#ifndef MEET_52
            g_se[0].spots.his[0] = {}, g_se[1].spots.his[0] = {};
#endif
            end.yes = pc[1].course.said_yes, end.flew = pc[0].commits == 1 && pc[1].commits == 1 && pc[0].at == pc[1].at && pc[0].at == 1, commits = pc[0].commits;
            if (question(0)) press(0, false);
            pc[0].open = false;
        }
        commits = pc[0].commits;
        if (gone && !asked[3] && t >= SeAt(53, 20)) asked[3] = true, alone_at = t, pc[0].box_says[0] = 0, end.clean = pc[0].course.way == 0, pc[0].wrong += pc[0].going >= 0, before = pc[0].commits, by_mod = pc[0].by_mod, ScPick(pc[0], 2);
        if (asked[3] && alone_at > 0 && t > alone_at + 1) alone_at = -1, press(0, true), end.clean = end.clean && !question(0) && !pc[0].box_says[0];
        for (int i = 0; i < 2; ++i) {
            if (i && gone) continue;
            play(i, [&](ScPc& p, SePc& me) {
                if (p.open) reinterpret_cast<void (*)(BYTE*)>(img + kCoursePage)(p.page);
                ScPage(p);
                CourseStep(me.world);
#ifndef MEET_52
                SpotStep(me.world);
#endif
                LiftStep(me.world);
                ScGame(p);
            });
        }
        for (int i = 0; i < 2 && line && !silent; ++i) {
            SendTables(&out[i], &way[i]);
            static BYTE packet[4096];
            const LONG64 now = Now();
            const int n = PutParcels(&way[i], now, g_echo.freq / 10, packet, sizeof(packet));
            if (dice() % 4) {
                g_se_odd += GetParcels(&back[i], packet, n, false, true) < 0;
                const SePc& a = g_se[i];
                SePc& b = g_se[1 - i];
                const bool scene = (a.bits & 1ll << 6) != 0, menu = pc[i].in_menu || pc[i].open;
                b.line.his_word = a.region | (a.world ? kWordHere : 0) | (scene ? kWordScene : 0) | (a.moving ? kWordMoving : 0) | (menu ? kWordStands : 0) | (a.bits & 1ll << 24 ? kWordNoSteps : 0), b.line.his_word_at = ToMicro(now);
                b.his.qpc = now, memcpy(b.his.transform, a.at, 24);
            }
            while (const Parcel* q = NextParcel(&back[i])) g_se_odd += !TakeParcel(&in[i], q->data, q->bytes, 0), Opened(&back[i]);
            const int a = PutParcels(&back[i], now, g_echo.freq / 10, packet, sizeof(packet));
            GetParcels(&way[i], packet, a, true, false);
        }
    }
    end.alone = pc[0].at == 2 && pc[0].commits == before + 1 && pc[0].by_mod == by_mod && !pc[0].open && !question(0) && !pc[0].ones.mine[0].ask;
    end.clean = end.clean && !pc[0].wrong && !pc[1].wrong && !g_se_odd && !g_lf_wrong && !pc[0].course.dead && !pc[1].course.dead;
    if (!end.clean) printf("      (host wrong %d, guest wrong %d: %s; odd %d, lift %d)\n", pc[0].wrong, pc[1].wrong, g_sc_wrong, g_se_odd, g_lf_wrong);
    return end;
}

static void SessionRehearsal(BYTE* img) {
    g_img = img;
    const auto fn = [](auto f) { return reinterpret_cast<const void*>(f); };
    const struct { uint32_t at; const void* f; } stand[] = {
        {0x147D7A0, fn(&LfConnected)}, {kGetFact, fn(&LfFact)}, {0x120070, fn(&SePut)}, {0x709CC0, fn(&SeOver)}, {0xBE5470, fn(&SeRegion)}, {0x1618C0, fn(&ScNothing)},
        {0x22E23F0, fn(&ScClose)}, {0x14C1770, fn(&ScForget)}, {0x843BF0, fn(&ScFind)}, {0x16A21D0, fn(&ScNothing)}, {0x1501720, fn(&ScDarken)}, {0x149FF80, fn(&ScNothing)}, {0x149FEA0, fn(&ScNothing)}, {0x14A67C0, fn(&ScCloseMenu)},
        {0xBBE3F0, fn(&ScNothing)}, {0xBBE490, fn(&ScNothing)}, {0xBBD320, fn(&ScPre)}, {kGoDark, fn(&ScGoDark)}, {kGoLight, fn(&ScGoLight)}, {kDarkening, fn(&ScDarkening)}, {kDarkOrOnTheWay, fn(&ScDark)}, {kShowInfo, fn(&ScFeed)},
        {kFeedQueue, fn(&ScFeedAs)}, {0xA3940, fn(&ScGiven)}, {0x14A0840, fn(&ScBoxSays)}, {kSetText, fn(&NmText)}, {kFreeText, fn(&ScNothing)}, {kSameButton, fn(&ScSameButton)}, {kMenuIsOpen, fn(&ScMenuOpen)},
        {kCourseCan, fn(&ScCan)}, {kCourseCanDone, fn(&ScCanDone)}};
    const struct { uint32_t at; const void* p; } global[] = {
        {kBuildings, g_lf_m}, {kGameState, g_lf_gs}, {kSaveManager, g_lf_save}, {kStates, g_lf_states}, {kFacts, g_lf_facts}, {kAreaCoordinator, g_lf_co}, {kGameModule, g_lf_gm}, {kBaggage, g_lf_bag}, {kPlayerList, g_se_players},
        {kFeedHolder, g_se_screen}, {0x623E5C0, nullptr}, {kMenuInput, nullptr}, {kUiHolder, nullptr}, {kButtons, nullptr},
        {0x2C173C0, fn(&TryAcquireSRWLockExclusive)}, {0x2C173E8, fn(&AcquireSRWLockExclusive)}, {0x2C173F0, fn(&ReleaseSRWLockExclusive)}, {0x2C17418, fn(&TryAcquireSRWLockShared)}, {0x2C173D8, fn(&AcquireSRWLockShared)}, {0x2C173E0, fn(&ReleaseSRWLockShared)}};
    static BYTE code[ARRAYSIZE(stand)][14], kept[ARRAYSIZE(global)][8];
    const BYTE busy_bytes[14] = {0x48, 0x83, 0xEC, 0x28, 0x48, 0x8B, 0x81, 0x48, 0x03, 0x00, 0x00, 0x48, 0x63, 0x89};
    BYTE busy_was[14];
    memcpy(busy_was, img + kIsLoading, 14), PutBack(img + kIsLoading, busy_bytes, 14);
    for (size_t i = 0; i < ARRAYSIZE(stand); ++i) memcpy(code[i], img + stand[i].at, 14), StandIn(stand[i].at, stand[i].f);
    for (size_t i = 0; i < ARRAYSIZE(global); ++i) memcpy(kept[i], img + global[i].at, 8), SetGlobal(global[i].at, global[i].p);
    memset(g_se_player, 0, sizeof(g_se_player)), memset(g_se_players, 0, sizeof(g_se_players)), g_se_player_list[0] = g_se_players + 0x50;
    static BYTE entry[0x80];
    g_se_player_list[0] = entry, Put(entry, 0x48, reinterpret_cast<uint64_t>(g_se_player)), LfPut32(g_se_players, 0x38, 1), Put(g_se_players, 0x40, reinterpret_cast<uint64_t>(g_se_player_list));
    Put(g_se_screen, 0x10, reinterpret_cast<uint64_t>(g_se_feed)), g_lf_table[0x290 / 8] = img + 0x1289180;
    for (int i = 0; i < 4; ++i) {
        for (int k = 0; k < 16; ++k) g_sc_entry[i][0x10 + k] = static_cast<BYTE>(i * 16 + k + 1);
        Put(g_sc_point[i], 0x40, reinterpret_cast<uint64_t>(g_sc_entry[i]));
    }
    const Course course_was = g_course;
    const ShipOnes ones_was = g_ship_one;
    const PlayerName name_was = g_names.his[0];
    const bool two_was = g_two_pcs, open_was = g_pair.open, title_was = g_echo.on_title;
    const PairRole role_was = g_pair.wire.pair.role;
    const LineState seen_was = g_pair.seen;
    Line* const play_was = g_net.play;
    const LONG64 bits_was = g_echo.s.bits0, ahead_was = g_time_ahead, count_was = g_echo.ring_count;
    static PoseRecord pose_was;
    pose_was = g_echo.ring[0];
    void *const model_was = g_echo.sam_model, *const sam_was = g_echo.sam_entity;
    BYTE* const ride_was = g_items.my_ride;
    const auto mask_was = g_echo.unsave_mask.call_original;
    const auto log_was = g_log_now;
    g_echo.unsave_mask.call_original = reinterpret_cast<decltype(g_echo.unsave_mask.call_original)>(&LfReasons), g_log_now = &LfLog;
    g_two_pcs = g_pair.open = true, g_echo.on_title = false, g_items.my_ride = nullptr, g_names.his[0] = {}, g_names.his[0].state = 2, strcpy_s(g_names.his[0].text, "Partner");

    static const SeWay ways[] = {{"he saw the line and touched the map key", true, false, false, 1},
                                 {"he saw the line and held the key, the pause menu has the same button", true, false, false, 2},
                                 {"he saw no line; the window comes, and he presses Yes", false, true, false, 0},
                                 {"he saw no line and no window comes; he happens to open his map", false, false, false, 3},
                                 {"he was in his map when he was asked; the window comes when he is out", false, true, false, 4},
                                 {"the host takes each course back when he did; the window", false, true, true, 0},
                                 {"the host takes each course back when he did; the line and a touch of the key", true, false, true, 1}};
    for (const SeWay& w : ways) {
        const SeEnd e = SePlay(img, w);
        char text[400];
        printf("      (today's session, %s: he comes out %.0f m from the host; courses asked %d, seen by him %d, yes %d, both ships flew %d, the host reads that he waits %d; alone afterwards %d, clean %d)\n", w.what, e.metres, e.asked, e.seen, e.yes, e.flew, e.waits_told, e.alone, e.clean);
        _snprintf_s(text, _TRUNCATE, "session: %s: he comes out beside the host", w.what);
        Check(e.metres >= 0 && e.metres < 60, text);
        _snprintf_s(text, _TRUNCATE, "session: %s: the host reads that he is waited for, his yes arrives, and both ships fly", w.what);
        Check(e.waits_told && e.yes == 1 && e.flew, text);
        _snprintf_s(text, _TRUNCATE, "session: %s: after he left, the host's ship flies as without the mod", w.what);
        Check(e.alone && e.clean, text);
    }

    g_course = course_was, g_ship_one = ones_was, g_names.his[0] = name_was, g_two_pcs = two_was, g_pair.open = open_was, g_echo.on_title = title_was, g_pair.wire.pair.role = role_was, g_pair.seen = seen_was, g_net.play = play_was;
    g_echo.s.bits0 = bits_was, g_time_ahead = ahead_was, g_echo.ring_count = count_was, g_echo.ring[0] = pose_was, g_echo.sam_model = model_was, g_echo.sam_entity = sam_was, g_items.my_ride = ride_was;
    g_echo.unsave_mask.call_original = mask_was, g_log_now = log_was, g_lift = Lift{}, g_course_tip = 0, g_sc = nullptr, g_event_count = g_event_left_out = 0;
#ifndef MEET_52
    g_spots = BesidePlaces{};
#endif
    for (size_t i = 0; i < ARRAYSIZE(stand); ++i) PutBack(img + stand[i].at, code[i], 14);
    PutBack(img + kIsLoading, busy_was, 14);
    for (size_t i = 0; i < ARRAYSIZE(global); ++i) SetGlobal(global[i].at, Rd<void*>(kept[i], 0));
}
