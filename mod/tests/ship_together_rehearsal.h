#pragma once

enum { kTgFree, kTgDeck, kTgRoom };
struct TgPc {
    SpGame w;
    SlPc l;
    ScPc c;
    ShipPlace place;
    ShipLand land;
    Course course;
    ShipOnes ones;
    Line line;
    LONG64 bits;
    bool guest, world, title, leaving, scene, land_key;
    int where, travel, scenes, part_at, coming;
    uint16_t region;
    double at[3], his_at[3];
    int own;
    int not_own, fell, crushed;
};
static TgPc g_tg[2];
static BYTE g_tg_rule[0x40], g_tg_rules[0x400];
static BYTE* g_tg_rule_list[1] = {g_tg_rule};

static int TgPoint() {
    for (int i = 0; i < kSpPoints; ++i) if (SpAt(i)) return i;
    return -1;
}
static bool TgIsShips(const BYTE* fact) { return fact >= g_sl->facts && fact < g_sl->facts + 16; }
static BYTE TgGet(void* a, const BYTE* who, const BYTE* fact) { return TgIsShips(fact) ? *fact : SpFact(a, who, fact); }
static void TgSet(void*, const BYTE*, BYTE* fact, BYTE on) { if (TgIsShips(fact)) *fact = on; }
static float TgFloat(void* a, const BYTE* who, const BYTE* fact) { return fact == g_sp.up ? SpFloat(a, who, fact) : *reinterpret_cast<const float*>(fact); }
static void TgSetFloat(void*, const BYTE*, BYTE* fact, float to) { if (g_sl && fact == reinterpret_cast<BYTE*>(&g_sl->height)) g_sl->height = to; }
static void TgBegins(BYTE* m, BYTE script, BYTE) {
    if (script) return void(++g_sp.scripts);
    BYTE *const to = Rd<BYTE*>(m, 0xC8), *const from = g_sp.point[TgPoint()];
    ++g_sp.begins, g_sp.begun_wrong += !to || (Rd<uint32_t>(m, 0xC0) & 0x80);
    for (int i = 0; to && i < Rd<int>(g_sp.vehicles, 0x7950); ++i) {
        BYTE* const r = g_sp.vehicles + 0x30 + static_cast<size_t>(i) * 0x110;
        double p[3], a[3], b[3];
        memcpy(p, r + 0x10, 24), memcpy(a, from + 0x50, 24), memcpy(b, to + 0x50, 24);
        if (Rd<uint16_t>(r, 0x80) != Rd<uint16_t>(from, 0x48) || Metres(p, a) > 60) continue;
        for (int k = 0; k < 3; ++k) p[k] += b[k] - a[k];
        memcpy(r + 0x10, p, 24), SpPut(r, 0x80, Rd<uint16_t>(to, 0x48));
    }
}
static void TgPutSam(TgPc& p) {
    if (p.where != kTgFree && p.l.loaded) memcpy(p.at, p.l.c + 0x150, 24), p.at[0] += 5, p.at[2] += p.l.height + 3.5;
    memcpy(p.l.sam + 0x650, p.at, 24), memcpy(p.l.sam + 0xE8, p.at, 24), memcpy(g_sp.sam, p.at, 24);
    g_sp.inside = p.where == kTgDeck, g_sp.in_room = p.where == kTgRoom, g_sp.region_now = p.region, SpPut(g_sp.area, 0x50, p.region);
}
static void TgShipOut(TgPc& p) { p.l.loaded = false, p.coming = 0, SpPut(g_sp.m, 0x18, uint64_t{0}), SpPut(g_sp.m, 0x30, uint64_t{0}); }
static void TgShipIn(TgPc& p, int at) {
    SlPart(p.l), memcpy(p.l.c + 0x150, g_sp.point[at] + 0x50, 0x40), SlState(p.l, 0);
    SpPut(g_sp.m, 0x18, SpU(g_sp.ship)), SpPut(g_sp.m, 0x30, SpU(p.l.c));
}
static void TgWorld(TgPc& p) {
    BYTE* const m = g_sp.m;
    ScPc& c = p.c;
    const uint32_t bits = Rd<uint32_t>(c.menu, 0x20);
    if (c.open && (bits & 1)) {
        const BYTE step = c.menu[0x24];
        Put32(c.menu, 0x20, step == 1 ? bits | 4 : step == 2 ? bits & ~4u : step == 3 ? bits | 0x20 : step == 4 ? bits & ~0x20u : bits), c.menu[0x24] = step;
    }
    if (c.black == 1 && ++c.black_for > 30) c.black = 2;
    SpShipStep();
    if (g_sp.travels_to && !p.travel) p.travel = 1, p.bits |= 1ll << 13;
    if (p.travel) {
        if (++p.travel == 30) p.world = false, p.bits |= 1ll << 24, TgShipOut(p);
        if (p.travel == 90) SpArrives(), p.part_at = TgPoint(), p.region = Rd<uint16_t>(g_sp.point[p.part_at], 0x48), TgShipIn(p, p.part_at);
        if (p.travel == 150) p.world = true, p.bits = 0, p.travel = 0, c.black = p.where == kTgDeck ? 0 : c.black;
    } else if (const uint32_t c0 = Rd<uint32_t>(m, 0xC0); (c0 & 0x8000) && ++p.scenes > 60) SpPut(m, 0xC0, c0 & ~0xE0E0u), p.scenes = 0;
    p.bits = (p.bits & ~(1ll << 3 | 1ll << 6)) | (p.where == kTgRoom && p.world ? 1ll << 3 : 0) | (p.scene ? 1ll << 6 : 0);
    SpManagerStep();
    const int at = TgPoint();
    if (!p.travel) {
        const double* const there = reinterpret_cast<const double*>(g_sp.point[at] + 0x50);
        const bool want = p.world && p.region == Rd<uint16_t>(g_sp.point[at], 0x48) && ShipLevel(p.at, there) < 500;
        if (p.l.loaded && (at != p.part_at || !want)) TgShipOut(p);
        p.part_at = at;
        if (want && !p.l.loaded && ++p.coming > 20) TgShipIn(p, at);
    }
    TgPutSam(p);
    if (p.l.loaded) {
        Call<void>(kShipStep, static_cast<BYTE*>(p.l.c)), SlGraph(p.l), m[0xA8] = p.l.m[0xA8];
        double mid[3];
        memcpy(mid, p.l.c + 0x150, 24), mid[2] += p.l.height, memcpy(m + 0x68, mid, 24);
    }
    TgPutSam(p);
}
static void TgWatch(TgPc& p) {
    const ShipPlace& s = g_place;
    if (p.guest && !p.title && s.known && memcmp(s.away ? s.own.point : g_sp.value, SpGuid(p.own), 16)) ++p.not_own;
    if (p.where != kTgFree && p.world && !p.travel && !p.l.loaded) ++p.fell;
    if (p.where == kTgFree && p.world && p.l.loaded && p.l.c[0x194] == 4 && p.l.height < 10 && p.region == Rd<uint16_t>(g_sp.point[p.part_at], 0x48) && SlFlat(p.l) < 25 && p.at[2] < Rd<double>(p.l.c, 0x160) + p.l.height + 2) ++p.crushed;
}

static void ShipTogetherRehearsal(BYTE* img) {
    ShipPlace& place = g_place;
    const Detour save_hooks[4] = {place.guid, place.manager, place.record, place.story};
    const ShipLand land_was = g_land;
    const bool hooked = g_course_hooks.on && land_was.on && save_hooks[0].written && save_hooks[1].written && save_hooks[2].written && save_hooks[3].written;
    Check(hooked, "together: the hooks of all three parts are in");
    if (!hooked) return;
    place.guid.Disable(), place.manager.Disable(), place.record.Disable(), place.story.Disable();
    const auto fn = [](auto f) { return reinterpret_cast<const void*>(f); };
    const struct { uint32_t at; const void* f; } stand[] = {
        {0x1BD860, fn(&SpGetFact)}, {0x2EA660, fn(&SpSetFact)}, {0x126C9C0, fn(&SpQueue)}, {0xA4100, fn(&SpNothing)}, {0xA38A0, fn(&SpNothing)}, {0x6A5B30, fn(&SpRegion)}, {kIsLoading, fn(&SpLoads)}, {0x13CD470, fn(&SpTravels)},
        {0xDA1260, fn(&SpPlayer)}, {0x1618C0, fn(&SpAsk)}, {kGuidOut, fn(&SpGuidOut)}, {0x2652B10, fn(&SpNumber)}, {0x2653420, fn(&SpNothing)},
        {kGetFact, fn(&TgGet)}, {kSetFact, fn(&TgSet)}, {kGetFloatFact, fn(&TgFloat)}, {0x1DB520, fn(&TgSetFloat)}, {0xBB6970, fn(&SlNothing)}, {0xBB6320, fn(&SlNothing)}, {0xBB5A00, fn(&SlNothing)}, {0xBB5B70, fn(&SlNothing)},
        {kShipBegins, fn(&TgBegins)}, {0x22E23F0, fn(&ScClose)}, {0x14C1770, fn(&ScForget)}, {0x843BF0, fn(&ScFind)}, {0x16A21D0, fn(&ScNothing)}, {0x1501720, fn(&ScDarken)}, {0x149FF80, fn(&ScNothing)}, {0x149FEA0, fn(&ScNothing)},
        {0x14A67C0, fn(&ScCloseMenu)}, {0xBBE3F0, fn(&ScNothing)}, {0xBBE490, fn(&ScNothing)}, {kGoDark, fn(&ScGoDark)}, {kGoLight, fn(&ScGoLight)}, {kDarkening, fn(&ScDarkening)}, {kDarkOrOnTheWay, fn(&ScDark)},
        {kShowInfo, fn(&ScFeed)}, {kFeedQueue, fn(&ScFeedAs)}, {0xA3940, fn(&ScGiven)}, {0x14A0840, fn(&ScBoxSays)}, {kSetText, fn(&NmText)}, {kFreeText, fn(&ScNothing)}, {kSameButton, fn(&ScSameButton)}, {kMenuIsOpen, fn(&ScMenuOpen)}, {kCourseCanDone, fn(&ScCanDone)}};
    static BYTE screen[0x200], feed[0x1000], holder[0x400];
    memset(screen, 0, sizeof(screen)), Put(screen, 0x10, SpU(feed));
    const struct { uint32_t at; const void* p; } global[] = {{kShipManager, g_sp.m}, {kFacts, g_sp.things}, {kBuildings, g_sp.buildings}, {kStates, g_sp.states}, {0x623E5F8, g_sp.configs}, {kVehicles, g_sp.vehicles}, {kBaggage, g_sp_cargo},
        {kAreaCoordinator, g_sp.area}, {kGameModule, g_sp.module}, {kSaveManager, g_sp.things}, {0x2C173C0, fn(&TryAcquireSRWLockExclusive)}, {0x2C173E8, fn(&AcquireSRWLockExclusive)}, {0x2C173F0, fn(&ReleaseSRWLockExclusive)},
        {0x2C17418, fn(&TryAcquireSRWLockShared)}, {0x2C173D8, fn(&AcquireSRWLockShared)}, {0x2C173E0, fn(&ReleaseSRWLockShared)}, {kFeedHolder, screen}, {kSaveHolder, holder},
        {kFeedClock, screen}, {kMenuInput, nullptr}, {kUiHolder, nullptr}, {kButtons, nullptr}, {kPlayerList, nullptr}};
    static BYTE code[ARRAYSIZE(stand)][14], kept[ARRAYSIZE(global)][8];
    for (size_t i = 0; i < ARRAYSIZE(stand); ++i) memcpy(code[i], img + stand[i].at, 14), StandIn(stand[i].at, stand[i].f);
    for (size_t i = 0; i < ARRAYSIZE(global); ++i) memcpy(kept[i], img + global[i].at, 8), SetGlobal(global[i].at, global[i].p);

    const Course course_was = g_course;
    const ShipOnes ones_was = g_ship_one;
    const PlayerName name_was = g_names.his[0];
    const LeavePhase leave_was = g_leave.phase;
    const bool guard_was = g_guard.on, two_was = g_two_pcs, open_was = g_pair.open, title_was = g_echo.on_title;
    const PairRole role_was = g_pair.wire.pair.role;
    const LineState seen_was = g_pair.seen;
    Line* const play_was = g_net.play;
    const LONG64 bits_was = g_echo.s.bits0, ahead_was = g_time_ahead, count_was = g_echo.ring_count, stood_was = g_echo.stood_still;
    static PoseRecord pose_was;
    pose_was = g_echo.ring[0];
    void *const model_was = g_echo.sam_model, *const sam_was = g_echo.sam_entity;
    BYTE* const ride_was = g_items.my_ride;
    const auto mask_was = g_echo.unsave_mask.call_original;
    g_echo.unsave_mask.call_original = reinterpret_cast<BYTE*>(+[](void*, uint64_t* out, const void*) { return *out = 0, out; });
    g_guard.on = g_two_pcs = g_pair.open = true, g_items.my_ride = nullptr;
    g_names.his[0] = {}, g_names.his[0].state = 2, strcpy_s(g_names.his[0].text, "Player");

    static Tables out[2], in[2];
    static Courier way[2], back[2];
    static BYTE empty[8];
    bool line = false, silent = false, sound = true;
    int target = -1;
    const auto swap_world = [](BYTE* to, const BYTE* from) {
        constexpr size_t a = offsetof(SpGame, vehicles) + 0x400, b = offsetof(SpGame, vehicles) + 0x7900;
        memcpy(to, from, a), memcpy(to + b, from + b, sizeof(SpGame) - b);
    };
    const auto turn = [&](int i, auto f) {
        TgPc& p = g_tg[i];
        g_sl = &p.l, g_sc = &p.c;
        swap_world(reinterpret_cast<BYTE*>(&g_sp), reinterpret_cast<const BYTE*>(&p.w));
        memcpy(static_cast<void*>(&g_place), &p.place, sizeof(g_place)), g_land = p.land, g_course = p.course, g_ship_one = p.ones, g_course_window = p.c.obj, g_course_pressed = p.c.answer;
        Put(img, kMenuInput, SpU(p.c.input)), Put(img, kUiHolder, SpU(p.c.holder)), Put(img, kButtons, SpU(p.c.pressed)), Put(img, kPlayerList, SpU(p.l.list));
        g_echo.s.bits0 = p.bits, g_echo.sam_model = g_echo.sam_entity = p.l.sam, g_echo.on_title = p.title, g_leave.phase = p.leaving ? LeavePhase::Clear : LeavePhase::Idle;
        g_pair.wire.pair.role = p.guest ? PairRole::Join : PairRole::Host, g_pair.seen = line ? LineState::Open : LineState::Calling;
        p.line.state = g_pair.seen, p.line.ready = line, g_net.play = &p.line;
        g_echo.ring_count = 1, g_echo.ring[0].qpc = FromMicro(p.line.his_word_at), memcpy(g_echo.ring[0].transform, p.his_at, 24);
        p.c.in_menu = p.c.open;
        f(p);
        swap_world(reinterpret_cast<BYTE*>(&p.w), reinterpret_cast<const BYTE*>(&g_sp));
        memcpy(static_cast<void*>(&p.place), &g_place, sizeof(g_place)), p.land = g_land, p.course = g_course, p.ones = g_ship_one, p.c.obj = g_course_window, p.c.answer = g_course_pressed;
    };
    const auto step_pc = [&](int i) {
        turn(i, [&](TgPc& p) {
            if (p.c.open) reinterpret_cast<void (*)(BYTE*)>(img + kCoursePage)(p.c.page);
            ScPage(p.c);
            ShipPlaceStep(p.world, p.l.sam);
            Guarded(&g_land.dead, "the ship's landing", [&] {
                LandIn l = LandInNow(p.world);
                l.key = l.free && p.land_key;
                LandStep(g_land, l, g_ship_one.mine[0], g_ship_one.his[0]);
            });
            CourseStep(p.world);
            TgWorld(p), TgWatch(p);
        });
    };
    const auto wire = [&](int i) {
        const int j = 1 - i;
        out[i] = {}, in[i] = {}, way[i] = {}, back[i] = {};
        for (Tables* t : {&out[i], &in[i]}) {
            for (int k = 0; k < 17; ++k) t->table[k].first = empty, t->table[k].stride = 8, t->table[k].slots = 1, t->table[k].live = [](const Table&, const BYTE*, int, uint64_t* key) { return *key = 0, false; };
            t->tables = 17;
        }
        g_tg[j].ones.his[0] = {};
        SetShipOneTableAt(&out[i], g_tg[i].ones.mine, &g_tg[i].ones), SetShipOneTableAt(&in[i], g_tg[j].ones.his, &g_tg[j].ones);
        return OpenTables(&out[i]) && OpenTables(&in[i]) && OpenCourier(&way[i]) && OpenCourier(&back[i]);
    };
    const auto run = [&](int steps) {
        for (int s = 0; s < steps; ++s) {
            g_time_ahead += g_echo.freq / 60;
            for (int i = 0; i < 2; ++i) if (!g_tg[i].title) step_pc(i);
            const LONG64 now = Now();
            for (int i = 0; i < 2 && line && !silent; ++i) {
                SendTables(&out[i], &way[i]);
                static BYTE packet[4096];
                const int n = PutParcels(&way[i], now, g_echo.freq / 10, packet, sizeof(packet));
                if (PkAny() % 4) {
                    sound = GetParcels(&back[i], packet, n, false, true) >= 0 && sound;
                    TgPc &from = g_tg[i], &to = g_tg[1 - i];
                    to.line.his_word = from.region | (from.world ? kWordHere : 0) | (from.bits & kLeaveBits ? kWordScene : 0), to.line.his_word_at = ToMicro(now);
                    memcpy(to.his_at, from.at, 24);
                }
                while (const Parcel* q = NextParcel(&back[i])) sound = TakeParcel(&in[i], q->data, q->bytes, 0) && sound, Opened(&back[i]);
                const int a = PutParcels(&back[i], now, g_echo.freq / 10, packet, sizeof(packet));
                GetParcels(&way[i], packet, a, true, false);
            }
        }
    };
    const auto until = [&](int most, auto ready) {
        for (int s = 0; s < most && !ready(); ++s) run(1);
        return ready();
    };
    TgPc &host = g_tg[0], &guest = g_tg[1];
    const auto at = [&](int i) {
        for (int k = 0; k < kSpPoints; ++k) if (!memcmp(g_tg[i].w.value, SpGuid(k), 16)) return k;
        return -1;
    };
    const auto both = [&](int where) { return at(0) == where && at(1) == where; };
    const auto stands = [&](int i, double x, double y, double z, uint16_t region) { TgPc& p = g_tg[i]; p.where = kTgFree, p.at[0] = x, p.at[1] = y, p.at[2] = z, p.region = region; };
    const auto beside = [&](int i, int point, double metres) {
        const double* const a = reinterpret_cast<const double*>(g_sp.point[point] + 0x50);
        stands(i, a[0], a[1] + metres, a[2], Rd<uint16_t>(g_sp.point[point], 0x48));
    };
    const auto far_off = [&](int i) { stands(i, 3000, 5000 + i * 200.0, 0, 100); };
    const auto abroad = [&](int i) { stands(i, 8000, 1000, 0, 200); };
    const auto fresh = [&](int hosts, int guests) {
        line = silent = false;
        for (int i = 0; i < 2; ++i) {
            TgPc& p = g_tg[i];
            p.place.~ShipPlace(), p.land.~ShipLand(), p.course.~Course(), p.ones.~ShipOnes(), p.line.~Line();
            memset(static_cast<void*>(&p), 0, sizeof(p));
            new (&p.place) ShipPlace, new (&p.land) ShipLand, new (&p.course) Course, new (&p.ones) ShipOnes, new (&p.line) Line;
            p.guest = i == 1, p.world = true, p.own = guests, p.part_at = -1;
            p.place.on = p.place.save_on = true, p.place.guid.call_original = reinterpret_cast<BYTE*>(&SpGuidWritten), p.place.record.call_original = reinterpret_cast<BYTE*>(&SpRecord);
            p.place.manager.call_original = reinterpret_cast<BYTE*>(&SpNothing), p.place.story.call_original = img + kStoryAsks;
            p.land.step = land_was.step, p.land.near_ = land_was.near_, p.land.far_ = land_was.far_, p.land.on = true, p.land.ask = 120, p.land.key = 0, p.land.ready = &SlReady, p.land.drop = nullptr;
            SlFresh(p.l, 3), p.l.loaded = false;
            ScPc& c = p.c;
            c.going = -1, c.host = !i, ScWindowReady(c);
            Put(c.listener, 0, SpU(img + 0x32C1D40)), Put(c.listener, 0x10, SpU(c.page)), Put(c.button, 0x130, SpU(c.listener)), Put(c.button, 0x58, SpU(c.page_res));
            Put(c.page, 0xB0, SpU(c.menu)), Put(c.page, 0x58, SpU(c.page_res)), Put(c.input, 0xA0, SpU(c.box)), Put(c.input, 0xD0, SpU(c.keys));
            Put(c.holder, 0, SpU(c.ui)), Put(c.holder, 0x90, SpU(c.fader)), Put(c.holder, 0xD8, SpU(c.pressed)), c.fader[0x10] = 7;
            static BYTE lists[2][72];
            Put(lists[i], 48, SpU(c.menu)), Put(c.ui, 0x19C0, SpU(lists[i])), Put(c.ui, 0x19B8, SpU(c.root)), c.root[0x18] = 1, Put(c.root, 0x10, SpU(c.look));
            SpFresh();
            const int stood = i ? guests : hosts;
            memcpy(g_sp.value, SpGuid(stood), 16), SpPut(g_sp.building[0], 0x32, Rd<uint16_t>(g_sp.point[stood], 0x48));
            Call<void>(kCombine, g_sp.point[stood] + 0x50, static_cast<BYTE*>(g_sp.building[0] + 0x130), g_sp.point[stood] + 0x90);
            SpPut(g_sp.root, 0x20, SpU(p.l.common)), SpPut(g_sp.root, 0x40, SpU(c.rooms));
            SpPut(g_sp_cargo, 0x10, SpU(g_tg_rules)), SpPut(g_tg_rules, 0x370, 1), SpPut(g_tg_rules, 0x378, SpU(g_tg_rule_list)), g_tg_rule[0x20] = 1, SpPut(g_tg_rule, 0x22, uint16_t{0xFFFF});
            swap_world(reinterpret_cast<BYTE*>(&p.w), reinterpret_cast<const BYTE*>(&g_sp));
        }
        far_off(0), far_off(1);
        for (int i = 0; i < 2; ++i) turn(i, [](TgPc& p) { TgPutSam(p); });
        const bool ok = wire(0) && wire(1);
        return line = true, ok;
    };
    const auto meet = [&] { fresh(kSpB, kSpA), run(600); };

    const auto press = [&](int i, bool yes) { turn(i, [&](TgPc& p) { if (Rd<uint64_t>(p.c.box, 0x48)) reinterpret_cast<void (*)(BYTE*)>(img + (yes ? 0x1516CA0 : 0x1516C40))(p.c.button); }); };
    const auto asks = [&](int i, int where) {
        bool may = false;
        target = where;
        turn(i, [&](TgPc& p) {
            alignas(16) BYTE ask[0x80] = {};
            Put(ask, 0, SpU(img + kShipCanVtable));
            Call<uint8_t>(kShipCan, static_cast<BYTE*>(g_sp.m), static_cast<BYTE*>(ask), static_cast<BYTE*>(g_sp.point[where]));
            may = !Rd<uint32_t>(ask, 0x10);
            if (!may) return;
            p.c.open = true, memset(p.c.menu + 0x20, 0, 16), Put(p.c.menu, 0x28, SpU(g_sp.point[where])), Put(p.c.box, 0x48, 1), p.c.look[0x14C] = 0;
        });
        if (may) run(3), press(i, true);
        return may;
    };
    const auto question = [&](int i) { return Rd<uint64_t>(g_tg[i].c.box, 0x48) != 0; };
    const auto hold = [&](int i) {
        if (!until(600, [&] { return g_tg[i].course.his == CourseHis::Shown; })) return false;
        run(5), Put32(g_tg[i].c.pressed, 0x1990, 0x40000000), run(75), Put32(g_tg[i].c.pressed, 0x1990, 0);
        return true;
    };
    const auto lands = [&](int i) { g_tg[i].land_key = false, run(5), g_tg[i].land_key = true, run(60), g_tg[i].land_key = false, run(2); };
    const auto boards = [&](int i) {
        beside(i, at(i), 60), run(60);
        if (!g_tg[i].l.loaded) return false;
        turn(i, [](TgPc& p) { SpPut(g_sp.m, 0xC0, Rd<uint32_t>(g_sp.m, 0xC0) | 0x100), SlState(p.l, 0); }), run(10);
        turn(i, [](TgPc& p) { SpPut(g_sp.m, 0xC0, Rd<uint32_t>(g_sp.m, 0xC0) & ~0x100u), p.where = kTgDeck, TgPutSam(p); }), run(60);
        return true;
    };
    const auto states = [&](int a, int b) { return host.l.loaded && guest.l.loaded && host.l.c[0x194] == a && guest.l.c[0x194] == b; };
    const auto idle = [&](int i) { const TgPc& p = g_tg[i]; return p.course.mine == CourseMine::None && p.course.his == CourseHis::None && !p.ones.mine[0].ask && !p.c.black && !question(i); };

    static BYTE file[0x20], file_table[0x40], stream[0x1800], facts[0x30], rows[0x28];
    Put(file, 0, SpU(file_table)), Put(file_table, 8, SpU(fn(&SpWrite))), Put(file_table, 0x28, SpU(fn(&SpSeek))), Put(file_table, 0x30, SpU(fn(&SpTell))), Put(stream, 0x1188, SpU(file));
    Put(facts, 8, SpU(rows)), SpPut(facts, 0x14, 1);
    const auto saves = [&](int i, int own, bool may_refuse = false) {
        bool good = false;
        turn(i, [&](TgPc& p) {
            if (ShipRefusesSave()) return void(good = may_refuse);
            static BYTE system[0x60], record[0x100];
            uint64_t how = 1;
            const bool near_ship = ShipUnderHim(g_place);
            ShipSaveBegins(), ShipSavesAt(system, &how);
            memset(rows, 0, sizeof(rows)), memcpy(rows, g_sp.fact + 0x10, 16), memcpy(rows + 0x10, g_sp.value, 16), SpPut(rows, 0x20, uint32_t{1}), SpPut(rows, 0x24, uint32_t{1});
            g_sp_guids = g_sp_bytes = 0;
            Call<void>(0x2295390, static_cast<BYTE*>(facts), static_cast<BYTE*>(stream));
            ShipOutHook(nullptr, stream), ShipWriter(true), RecordOutHook(g_sp.building[0], record, 4, 2), ShipWriter(false), ShipSaveJudge(3);
            alignas(16) BYTE there[0x40];
            Call<void>(kCombine, g_sp.point[own] + 0x50, static_cast<BYTE*>(there), g_sp.point[own] + 0x90);
            good = !ShipSaveBad() && g_sp_guids == 2 && !memcmp(g_sp_guid[1], SpGuid(own), 16) && Rd<uint16_t>(record, 6) == Rd<uint16_t>(g_sp.point[own], 0x48) && !memcmp(record + 0x10, there, 0x3C) &&
                   (near_ship ? how == 2 && Metres(reinterpret_cast<const double*>(system + 0x18), reinterpret_cast<const double*>(g_sp.point[own] + 0x50)) < 20 : how == 1);
            if (!good) printf("  together: a save of PC %d: the fact is %02X, bad %ld, facts %ld managers %ld records %ld, how %llu, he is at %.0f %.0f\n", p.guest, g_sp_guid[1][0], g_place.bad, g_place.facts, g_place.managers, g_place.records, how, p.at[0], p.at[1]);
        });
        return good;
    };
    const auto whole = [&] {
        bool ok = sound;
        for (const TgPc& p : g_tg) ok = ok && !p.not_own && !p.fell && !p.crushed && !p.c.wrong && !p.w.begun_wrong && !p.place.dead && !p.land.dead && !p.course.dead && !p.place.save_dead;
        return ok;
    };
    const auto shown = [&](const char* what, bool ok) {
        if (ok) return true;
        for (int i = 0; i < 2; ++i) {
            const TgPc& p = g_tg[i];
            printf("  together: %s: %s: ship at %d (%d away, own %d), loaded %d state %d told %d aboard %d; he is %d at %.0f %.0f region %u world %d; mine %d his %d way %ld question %d black %d begins %d sets %d; order %d kept state %d; not own %d fell %d crushed %d wrong %d %d dead %ld %ld %ld; course: %s | place: %s\n", what, i ? "guest" : "host", at(i), p.place.away,
                   p.own, p.l.loaded, p.l.c[0x194], p.ones.mine[0].down, p.ones.mine[0].aboard, p.where, p.at[0], p.at[1], p.region, p.world, static_cast<int>(p.course.mine), static_cast<int>(p.course.his), p.course.way, question(i), p.c.black, p.w.begins, p.w.sets, p.land.order, p.land.away_state, p.not_own, p.fell, p.crushed,
                   p.c.wrong, p.w.begun_wrong, p.place.dead, p.land.dead, p.course.dead, p.course.why, p.place.why);
        }
        return false;
    };

    const bool wired = fresh(kSpB, kSpA);
    run(60);
    const bool waits = both(kSpB) == false && at(1) == kSpA && saves(1, kSpA);
    run(540);
    Check(shown("meeting", wired && waits && both(kSpB) && guest.w.sets == 1 && !host.w.sets && !host.w.begins && !guest.w.begins && host.ones.mine[0].state == 2 && guest.place.away && saves(1, kSpA) && saves(0, kSpB) && whole()),
          "together: they meet: the guest's ship goes to the host's place once, the host's is not touched, and each save has its own place");
    fresh(kSpB, kSpA), beside(1, kSpB, 150), run(1800);
    Check(shown("meeting near", both(kSpB) && guest.l.loaded && guest.l.c[0x194] == 3 && saves(1, kSpA) && whole()), "together: the guest stands near the host's place when they meet, the host is far off: the ship that comes there floats, nobody has let it land");

    for (int by = 0; by < 2; ++by) {
        meet(), beside(0, kSpB, 100), beside(1, kSpB, 90), run(600);
        const bool floats = states(3, 3) && !host.l.downs && !guest.l.downs;
        lands(by);
        const bool down = until(1500, [&] { return states(0, 0); }) && host.l.downs == 1 && guest.l.downs == 1 && saves(1, kSpA);
        far_off(0), far_off(1), beside(0, kSpB, 300), beside(1, kSpB, 300);
        Check(shown("landing", floats && down && until(1500, [&] { return states(3, 3); }) && both(kSpB) && saves(1, kSpA) && whole()), by ? "together: the guest lets it land at the host's place: on both PCs, and it rises on both when both are away" : "together: the host lets it land: on both PCs, and it rises on both when both are away");
    }
    meet(), abroad(0), beside(1, kSpB, 100), run(900);
    const bool alone_up = guest.l.c[0x194] == 3;
    lands(1), until(1500, [&] { return guest.l.c[0x194] == 0; });
    Check(shown("landing alone", alone_up && guest.l.c[0x194] == 0 && host.ones.mine[0].down == 0 && saves(1, kSpA) && whole()), "together: the guest is alone at it, the host in another region: it lands for him");

    const auto settle = [&](int from) { run(10), until(1500, [&] { return idle(from) && idle(1 - from); }), run(60); };

    enum { kAboard, kBeside, kAbroad };
    static const char* const others[] = {"aboard", "beside the ship", "in another region"};
    for (int from = 0; from < 2; ++from) for (int other = 0; other < 3; ++other) {
        const int to = 1 - from;
        const auto ready = [&] {
            meet();
            bool ok = both(kSpB);
            if (other == kAboard) ok = boards(to) && ok;
            else if (other == kBeside) beside(to, kSpB, 45);
            else abroad(to);
            run(300);
            return ok && g_tg[from].course.way == 1;
        };
        char what[200];
        const auto say = [&](const char* how) { _snprintf_s(what, _TRUNCATE, "together: the %s asks for a course, the other one is %s: %s", from ? "guest" : "host", others[other], how); return what; };
        const auto nothing = [&] { return both(kSpB) && !host.w.begins && !guest.w.begins && idle(0) && idle(1) && saves(1, kSpA) && whole(); };
        const bool begun = ready() && asks(from, kSpE);
        if (other == kBeside) {
            settle(from);
            Check(shown("beside", begun && nothing() && !g_tg[to].course.said_yes), say("he stands too near for his own game, so not now, and no ship flies"));
            continue;
        }
        const bool agreed = hold(to) && until(600, [&] { return at(from) == kSpE; }) && saves(1, kSpA, other == kAboard && to == 1);
        run(900);
        bool there = both(kSpE);
        const TgPc& o = g_tg[to];
        there = there && (other == kAboard ? o.where == kTgDeck && o.world && o.l.loaded && fabs(o.at[0] - 1605) < 1 : !o.travel && o.region == (other == kAbroad ? 200 : 100));
        Check(shown("agreed", begun && agreed && there && idle(0) && idle(1) && host.course.way == 1 && guest.course.way == 1 && saves(1, kSpA) && whole()), say("he agrees: both ships are there, whoever is aboard with them"));

        ready();
        g_tg[to].scene = true, run(10);
        const bool in_scene = asks(from, kSpE);
        settle(from), g_tg[to].scene = false, run(60);
        Check(shown("not now", in_scene && nothing()), say("he is in a scene: not now, and no ship flies"));
        ready();
        const bool unanswered = asks(from, kSpE);
        run(29 * 60);
        const bool open = question(from) && both(kSpB) && saves(1, kSpA);
        run(240);
        Check(shown("no answer", unanswered && open && nothing()), say("no answer: no ship flies"));
        ready();
        const bool taken = asks(from, kSpE);
        run(60), press(from, false), settle(from);
        Check(shown("taken back", taken && nothing()), say("he takes it back: no ship flies"));
    }
    for (int from = 0; from < 2; ++from) {
        meet();
        const bool on = boards(from), asked = asks(from, kSpC), yes = hold(1 - from);
        run(1500);
        const TgPc& p = g_tg[from];
        Check(shown("aboard himself", on && asked && yes && both(kSpC) && p.region == 200 && p.where == kTgDeck && g_tg[1 - from].region == 100 && idle(0) && idle(1) && saves(1, kSpA, true) && whole()),
              from ? "together: the guest is aboard and flies to another region: he goes along, the host stays where he is, both ships are there" : "together: the host is aboard and flies to another region: he goes along, the guest stays where he is, both ships are there");
    }

    for (int down = 0; down < 2; ++down) for (int from = 0; from < 2; ++from) {
        meet(), beside(0, kSpB, 100), beside(1, kSpB, 90), run(600), lands(from);
        const bool state = down ? until(900, [&] { return states(0, 0); }) : until(600, [&] { return host.l.c[0x194] == 4; });
        if (from) stands(1, 3000, 1000, 0, 100);
        else stands(0, 3000, 1000, 0, 100);
        const bool asked = asks(from, kSpE), yes = hold(1 - from);
        run(600), far_off(1 - from), run(600);
        Check(shown("on the ground", state && asked && yes && both(kSpE) && idle(0) && idle(1) && saves(1, kSpA) && whole()), down ? from ? "together: a course of the guest while the ship is on the ground" : "together: a course of the host while the ship is on the ground"
                                                                                                                                           : from ? "together: a course of the guest while the ship is on its way down" : "together: a course of the host while the ship is on its way down");
    }
    for (int from = 0; from < 2; ++from) {
        const int to = 1 - from;
        meet(), beside(to, kSpB, 100), run(900);
        const bool asked = asks(from, kSpE);
        run(60), lands(to);
        const bool comes = until(600, [&] { return g_tg[to].l.c[0x194] == 4; }) && question(from);
        const bool yes = hold(to);
        run(600), far_off(to), run(600);
        Check(shown("landing under a course", asked && comes && yes && both(kSpE) && idle(0) && idle(1) && saves(1, kSpA) && whole()), from ? "together: the host lets it land while the guest's course is open: it lands, he agrees, and both ships fly" : "together: the guest lets it land while the host's course is open: it lands, he agrees, and both ships fly");
    }
    meet(), beside(1, kSpB, 100), run(900);
    const bool blocked_asked = asks(0, kSpE), blocked_yes = until(600, [&] { return guest.course.his == CourseHis::Shown; });
    run(5), Put32(guest.c.pressed, 0x1990, 0x40000000), until(600, [&] { return guest.course.his == CourseHis::Agreed; }), Put32(guest.c.pressed, 0x1990, 0);
    beside(1, kSpB, 10), until(12, [&] { return host.his_at[1] < 1020; }), turn(0, [](TgPc&) { g_land.order = true; }), run(1);
    const bool blocked = host.land.order && at(0) == kSpB;
    until(900, [&] { return at(0) == kSpE; }), run(140 * 60);
    const bool forgotten = at(0) == kSpE && !host.land.order && host.ones.mine[0].down == 3, owed = at(1) == kSpB && guest.l.loaded && guest.ones.mine[0].answer && guest.ones.mine[0].says == 1 && saves(1, kSpA);
    beside(1, kSpB, 100), run(600);
    const bool follows = both(kSpE);
    beside(1, kSpE, 150), run(1500);
    if (!blocked || !forgotten || !follows) printf("  together: waiting landing: blocked %d asked %d yes %d forgotten %d follows %d\n", blocked, blocked_asked, blocked_yes, forgotten, follows);
    Check(shown("waiting landing", blocked && blocked_asked && blocked_yes && forgotten && follows && both(kSpE) && guest.l.c[0x194] == 3 && idle(0) && idle(1) && whole()), "together: a landing that waits is over when the ship flies: it does not land at the next place, where nobody has asked for it");
    Check(shown("under it after the yes", owed && follows), "together: he said yes and then stands under the ship for over two minutes: his stays over him, and follows when he goes away");

    meet(), beside(1, kSpB, 100), run(300);
    const bool close_asked = asks(0, kSpE), close_yes = hold(1);
    until(600, [&] { return at(0) == kSpE; }), run(480);
    Check(shown("100 m away", close_asked && close_yes && both(kSpE) && idle(0) && idle(1) && saves(1, kSpA) && whole()), "together: the guest agrees 100 m from the ship: his goes with the host's at once");
    struct Holds { const char* what; int hosts, guests; void (*set)(); double x, y; };
    static const Holds holds[] = {
        {"his vehicle stands in his own ship, he is 500 m off", kSpA, kSpA, [] { SpVehicle(1, 1005, 1000, 53, 100); }, 1000, 1500},
        {"his cargo lies there, he is 500 m off", kSpA, kSpA, [] { SpPlace(g_sp.ground[1] + 0x40, 1005, 1000, 53, 0); }, 1000, 1500},
        {"his vehicle stands where the ship would come", kSpB, kSpA, [] { SpVehicle(1, 1610, 1000, 55, 100); }, 3000, 5000},
        {"he stands where the ship would come", kSpB, kSpA, [] {}, 1600, 1055},
        {"the story holds the ship", kSpB, kSpA, [] { g_sp.stay_up = 5; }, 3000, 5000},
    };
    for (const Holds& h : holds) {
        fresh(h.hosts, h.guests), run(600), turn(1, [&](TgPc&) { h.set(); }), stands(1, h.x, h.y, 50, 100), run(120);
        const bool asked = both(h.hosts) && asks(0, kSpE);
        settle(0);
        char what[200];
        _snprintf_s(what, _TRUNCATE, "together: the host asks, and the guest's ship could not follow (%s): not now, before anybody has flown", h.what);
        Check(shown(h.what, asked && both(h.hosts) && !host.w.begins && !guest.w.begins && !guest.course.said_yes && idle(0) && idle(1) && saves(1, h.guests) && whole()), what);
    }
    for (int how = 0; how < 3; ++how) {
        fresh(kSpA, kSpA), turn(1, [](TgPc&) { SpVehicle(1, 1005, 1000, 53, 100); }), run(300);
        const bool on = boards(1);
        static BYTE stood[0x400];
        memcpy(stood, guest.w.vehicles, sizeof(stood));
        if (how == 2) g_items.my_ride = guest.w.vehicles;
        const int to = how == 1 ? kSpE : kSpF;
        const bool asked = asks(0, to);
        if (how) settle(0);
        else hold(1), run(1500);
        g_items.my_ride = nullptr;
        const bool flown = how ? both(kSpA) && !host.w.begins && idle(0) && idle(1) : both(kSpF) && guest.where == kTgDeck && guest.world && guest.l.loaded && idle(0) && idle(1);
        Check(shown("his vehicle, aboard", on && asked && flown && !guest.w.begins && !memcmp(stood, guest.w.vehicles, sizeof(stood)) && saves(1, kSpA, true) && whole()),
              how == 0 ? "together: the guest is aboard and his vehicle stands in the ship: he goes along, the vehicle stays at his own place, where his save has the ship" :
              how == 1 ? "together: the same, but the new place is so near that the vehicle would fall: not now, before anybody has flown" : "together: the same, but he sits in a vehicle: not now");
    }
    for (int where = 0; where < 2; ++where) {
        fresh(kSpB, kSpC);
        if (where) abroad(1);
        run(600);
        const bool one = both(kSpB) && saves(1, kSpC);
        const bool asked = asks(where, kSpE), yes = hold(1 - where);
        run(900);
        Check(shown("two regions", one && asked && yes && both(kSpE) && guest.region == (where ? 200 : 100) && idle(0) && idle(1) && saves(1, kSpC) && whole()),
              where ? "together: his ship was in another region, and he is there too: it goes to the host's, he stays, and he can set a course" : "together: his ship was in another region, and he is in the host's: the ships come together, and the host can set a course");
    }
    const auto busy_list = [](bool on) { auto* const l = reinterpret_cast<SRWLOCK*>(g_sp_cargo + 0x36738); on ? AcquireSRWLockExclusive(l) : ReleaseSRWLockExclusive(l); };
    fresh(kSpA, kSpA), run(300);
    const bool list_on = boards(1);
    bool list_asked = false;
    busy_list(true), list_asked = asks(0, kSpE), run(120), busy_list(false);
    const bool list_shown = until(600, [&] { return guest.course.his == CourseHis::Shown; });
    run(5), Put32(guest.c.pressed, 0x1990, 0x40000000), busy_list(true), run(90);
    const bool list_waits = !guest.course.said_not_now && !guest.course.said_yes;
    busy_list(false), until(120, [&] { return guest.course.his == CourseHis::Agreed; }), Put32(guest.c.pressed, 0x1990, 0);
    run(1500);
    Check(shown("busy list", list_on && list_asked && list_shown && list_waits && both(kSpE) && guest.where == kTgDeck && guest.world && idle(0) && idle(1) && saves(1, kSpA) && whole()), "together: the game is busy with its list of cargo when he is asked and when he agrees: that is waited for, and he goes along");
    fresh(kSpA, kSpA), run(300);
    busy_list(true), list_asked = asks(1, kSpE), run(30), busy_list(false);
    const bool list_held = hold(0);
    run(900);
    Check(shown("busy list, he asks", list_asked && list_held && both(kSpE) && idle(0) && idle(1) && saves(1, kSpA) && whole()), "together: the same when the guest sets a course: he is not turned away for it");

    meet();
    const bool long_asked = asks(1, kSpE);
    until(600, [&] { return host.course.his == CourseHis::Shown; }), run(5), Put32(host.c.pressed, 0x1990, 0x40000000);
    const bool long_yes = until(600, [&] { return host.course.his == CourseHis::Agreed; });
    Put32(host.c.pressed, 0x1990, 0), host.scene = true, run(250 * 60);
    const bool long_owes = at(1) == kSpE && at(0) == kSpB && guest.w.sets == 2 && saves(1, kSpA);
    host.scene = false, run(900);
    Check(shown("busy for long", long_asked && long_yes && long_owes && both(kSpE) && idle(0) && idle(1) && !guest.place.agreed && saves(1, kSpA) && whole()), "together: the host agrees and is in a scene for four minutes: the guest's ship still waits for his, and the course is not lost");
    meet();
    asks(1, kSpE), until(600, [&] { return host.course.his == CourseHis::Shown; }), run(5), Put32(host.c.pressed, 0x1990, 0x40000000);
    until(600, [&] { return host.course.his == CourseHis::Agreed; }), Put32(host.c.pressed, 0x1990, 0), host.scene = true, run(150 * 60);
    line = false, host.ones.his[0] = {}, guest.ones.his[0] = {}, run(85 * 60);
    Check(shown("busy, and the line goes", at(1) == kSpA && !guest.place.away && !guest.place.agreed && at(0) == kSpB && whole()), "together: the line goes while his ship still waits like that: it goes home after a minute, as ever");

    for (int from = 0; from < 2; ++from) {
        meet(), g_tg[from].place.dead = 1, run(60);
        const bool unknown = g_tg[from].ones.mine[0].state != 2;
        asks(from, kSpE), run(600);
        const bool none = both(kSpB) && !host.w.begins && !guest.w.begins && !question(from);
        line = false, host.ones.his[0] = {}, guest.ones.his[0] = {}, run(30);
        Check(shown("not known", unknown && none && !g_tg[from].course.way), from ? "together: the guest's ship is not known any more, the line is open: a course of his is the game's own no; alone it is the game's again" : "together: the host's ship is not known any more, the line is open: a course of his is the game's own no; alone it is the game's again");
    }

    fresh(kSpB, kSpA), turn(1, [](TgPc&) { SpVehicle(1, 1005, 1000, 53, 100); }), beside(1, kSpA, 400), run(1200);
    const bool own_floats = at(1) == kSpA && guest.l.loaded && guest.l.c[0x194] == 3;
    beside(1, kSpA, 100), run(600);
    const bool own_waits = guest.l.c[0x194] == 3 && guest.land.shown;
    beside(1, kSpA, 10), lands(1), run(120);
    const bool own_under = guest.l.c[0x194] == 3;
    beside(1, kSpA, 100);
    const bool own_down = until(1500, [&] { return guest.l.c[0x194] == 0; });
    run(600);
    const bool own_stays = guest.l.c[0x194] == 0 && !host.land.refused && !host.land.orders && !host.l.downs;
    beside(1, kSpA, 400);
    Check(shown("two ships", own_floats && own_waits && own_under && own_down && own_stays && until(1500, [&] { return guest.l.c[0x194] == 3; }) && saves(1, kSpA) && whole()), "together: his own ship stands somewhere else than the host's: he can let it land for himself, not on his head, and it rises when he goes");

    for (int off = 0; off < 2; ++off) {
        meet(), beside(1, kSpB, 400), run(900), beside(1, kSpB, 100), run(300);
        const bool floats = guest.l.loaded && guest.l.c[0x194] == 3;
        turn(0, [&](TgPc&) { off ? void(g_land.on = false) : void(g_land.gave_up = true); }), run(1200);
        Check(shown("no landing part", floats && guest.l.c[0x194] == 3 && !guest.l.downs && whole()), off ? "together: the host's landing part is off, and his ship is far from him: the guest's does not come down by itself" : "together: the host's landing part has given up, and his ship is far from him: the guest's does not come down by itself");
    }

    fresh(kSpA, kSpA);
    turn(1, [](TgPc&) { SpVehicle(1, 1005, 1000, 53, 100); });
    run(300);
    static BYTE vehicles[0x400];
    memcpy(vehicles, guest.w.vehicles, sizeof(vehicles));
    const bool things_asked = asks(1, kSpE);
    if (things_asked) hold(0);
    run(900);
    Check(shown("his vehicle", things_asked && !memcmp(vehicles, guest.w.vehicles, sizeof(vehicles)) && both(kSpA) && idle(0) && idle(1) && saves(1, kSpA) && whole()), "together: the guest's own vehicle stands in the ship at his own place: no course of his takes it along");

    for (int from = 0; from < 2; ++from) {
        const int to = 1 - from;
        meet();
        const bool asked = asks(from, kSpE);
        until(600, [&] { return g_tg[to].course.his == CourseHis::Shown; }), run(5), Put32(g_tg[to].c.pressed, 0x1990, 0x40000000);
        const bool yes = until(600, [&] { return g_tg[to].course.his == CourseHis::Agreed; });
        Put32(g_tg[to].c.pressed, 0x1990, 0), g_tg[to].scene = true, run(1800);
        const bool owes = at(from) == kSpE && at(to) == kSpB && saves(1, kSpA);
        g_tg[to].scene = false, run(900);
        Check(shown("busy", asked && yes && owes && both(kSpE) && idle(0) && idle(1) && saves(1, kSpA) && whole()), from ? "together: the host agrees and is in a scene for half a minute: the guest's ship waits for his at the new place" : "together: the guest agrees and is in a scene for half a minute: his ship follows after it");
    }

    meet();
    const bool again_asked = asks(0, kSpE), again_shown = until(600, [&] { return guest.course.his == CourseHis::Shown; });
    run(5), Put32(guest.c.pressed, 0x1990, 0x40000000);
    const bool again_yes = until(600, [&] { return guest.course.his == CourseHis::Agreed; });
    Put32(guest.c.pressed, 0x1990, 0), until(600, [&] { return host.course.mine == CourseMine::Agreed; });
    guest.leaving = true, run(1), guest.leaving = false;
    const bool asked_twice = until(60, [&] { return guest.course.his == CourseHis::Shown; }) && !host.w.begins;
    run(1200);
    Check(shown("asked again", again_asked && again_shown && again_yes && asked_twice && both(kSpE) && idle(0) && idle(1) && !guest.course.tip && guest.course.way == 1 && saves(1, kSpA) && whole()), "together: he is asked again after a Disconnect that he took back, and the ship flies meanwhile: the question ends with the flight, and courses are possible again");

    enum { kBefore, kAfter, kComesDown, kDown, kQuestion, kLandsToo, kYes, kGiven, kOneFlies, kBothFly, kThere, kMoments };
    static const char* const moments[] = {"before his ship has gone to the host's", "just after it", "while it lands", "when it has landed", "while a course is asked for", "while it lands under an open course", "just after the yes", "when the game has the yes", "when the first ship flies", "when both fly", "when both are there"};
    static const char* const ends[] = {"the line goes", "the host leaves", "the guest leaves", "the line is closed at once", "the host presses Disconnect and stays after all", "the guest presses Disconnect and stays after all"};
    for (int moment = 0; moment < kMoments; ++moment) {
        bool all = true;
        for (int variant = 0; variant < 2; ++variant) for (int aboard = 0; aboard < (moment >= kQuestion ? 2 : 1); ++aboard) for (int end = 0; end < 6; ++end) {
            const int from = variant, to = 1 - from;
            char what[200];
            _snprintf_s(what, _TRUNCATE, "%s, asked by the %s, the other one %s, %s", moments[moment], from ? "guest" : "host", aboard ? "aboard" : "far off", ends[end]);
            bool ok = true;
            if (moment == kBefore) fresh(kSpB, kSpA), run(100), ok = at(1) == kSpA;
            else if (moment == kAfter) fresh(kSpB, kSpA), ok = until(600, [&] { return at(1) == kSpB; });
            else meet();
            if (moment == kComesDown || moment == kDown) beside(0, kSpB, 100), beside(1, kSpB, 90), run(600), lands(from), ok = until(900, [&] { return moment == kDown ? states(0, 0) : host.l.c[0x194] == 4; });
            if (moment >= kQuestion) {
                if (aboard) ok = boards(to);
                ok = asks(from, kSpE) && ok && until(600, [&] { return g_tg[to].course.his == CourseHis::Shown; });
            }
            if (moment == kLandsToo) {
                if (!aboard) beside(to, kSpB, 100), run(900), lands(to), ok = until(600, [&] { return g_tg[to].l.c[0x194] == 4; }) && ok;
                ok = ok && question(from);
            }
            if (moment >= kYes) {
                run(5), Put32(g_tg[to].c.pressed, 0x1990, 0x40000000);
                ok = until(600, [&] { return g_tg[to].course.his == CourseHis::Agreed; }) && ok;
                Put32(g_tg[to].c.pressed, 0x1990, 0);
            }
            if (moment >= kGiven) ok = until(600, [&] { return g_tg[from].course.let == g_tg[from].course.held; }) && ok;
            if (moment >= kOneFlies) ok = until(600, [&] { return g_tg[from].course.flew == g_tg[from].course.held; }) && ok;
            if (moment >= kBothFly) ok = until(600, [&] { return g_tg[to].course.his == CourseHis::Flies; }) && ok;
            if (moment >= kThere) ok = until(900, [&] { return both(kSpE) && idle(0) && idle(1); }) && ok;
            const bool reached = ok;
            if (end == 0) silent = true, run(360), silent = false;
            else if (end != 3) {
                const int who = end == 1 || end == 4 ? 0 : 1;
                TgPc& p = g_tg[who];
                if (p.travel) continue;
                p.leaving = true, run(20);
                ok = saves(who, who ? static_cast<int>(kSpA) : at(0)) && ok;
                if (end >= 4) p.leaving = false;
                else p.title = true, p.world = false;
            }
            const bool stays = end >= 4;
            if (!stays) line = false, host.ones.his[0] = {}, guest.ones.his[0] = {};
            run(end == 2 ? 600 : stays ? 150 * 60 : 85 * 60);
            if (end != 2 && !stays) {
                ok = saves(1, kSpA) && ok;
                if (guest.where == kTgFree && (moment == kComesDown || moment == kDown || (moment == kLandsToo && from == 0 && !aboard))) ok = ok && at(1) == kSpB && guest.l.loaded, far_off(1), run(900);
                ok = ok && (guest.where != kTgFree ? guest.l.loaded : at(1) == kSpA && !guest.place.away);
            }
            for (int i = 0; i < 2; ++i) if (end != i + 1) ok = ok && idle(i) && g_tg[i].course.way == (stays ? 1 : 0) && g_tg[i].world;
            ok = ok && whole();
            if (ok && (!end || end >= 3)) {
                if (!stays) ok = wire(0) && wire(1), line = true;
                far_off(1), run(1200), ok = ok && at(0) == at(1) && idle(0) && idle(1) && saves(1, kSpA) && whole();
            }
            if (!shown(what, ok)) all = false, printf("  together: the moment itself was %s\n", reached ? "reached" : "NOT REACHED");
        }
        char text[200];
        _snprintf_s(text, _TRUNCATE, "together: the line goes, or one of them disconnects, %s: no ship and no player is left hanging, his save has his own place", moments[moment]);
        Check(all, text);
    }

    for (size_t i = 0; i < ARRAYSIZE(stand); ++i) PutBack(img + stand[i].at, code[i], 14);
    for (size_t i = 0; i < ARRAYSIZE(global); ++i) SetGlobal(global[i].at, Rd<void*>(kept[i], 0));
    place.~ShipPlace(), new (&place) ShipPlace;
    place.on = place.save_on = true, place.guid = save_hooks[0], place.manager = save_hooks[1], place.record = save_hooks[2], place.story = save_hooks[3];
    place.save_on = place.guid.Enable() && place.manager.Enable() && place.record.Enable() && place.story.Enable();
    g_land = land_was, g_course = course_was, g_ship_one = ones_was, g_names.his[0] = name_was, g_leave.phase = leave_was, g_guard.on = guard_was, g_two_pcs = two_was, g_pair.open = open_was, g_echo.on_title = title_was;
    g_pair.wire.pair.role = role_was, g_pair.seen = seen_was, g_net.play = play_was, g_echo.s.bits0 = bits_was, g_time_ahead = ahead_was, g_echo.ring_count = count_was, g_echo.ring[0] = pose_was, g_echo.sam_model = model_was;
    g_echo.sam_entity = sam_was, g_echo.stood_still = stood_was, g_items.my_ride = ride_was, g_echo.unsave_mask.call_original = mask_was, g_course_tip = 0, g_sl = nullptr, g_sc = nullptr;
}
