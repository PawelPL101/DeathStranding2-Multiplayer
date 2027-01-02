#pragma once

template <class T> static void SpPut(BYTE* p, size_t at, T v) { memcpy(p + at, &v, sizeof(v)); }
static uint64_t SpU(const void* p) { return reinterpret_cast<uint64_t>(p); }

constexpr int kSpPoints = 6;
enum { kSpA, kSpB, kSpC, kSpStory, kSpE, kSpF };
struct SpGame {
    BYTE m[0x700], root[0x80], scenes[0x40], rules[0x80], sail[0x60], point[kSpPoints][0x100], entry[kSpPoints][0x30], fact[0x30], up[0x30], reach[0x30], open_fact[0x30], part[0x200], part_rules[0x60], ship[0x10];
    BYTE spots[5 * 0x40], buildings[0x900], building[2][0x240], things[0x400], states[0x40], room[0x90], room_in[0x40], configs[0x40], vehicles[0x7A00], area[0xB0], module[0x10], ground[2][0x100], rack[0x20], rack_in[0x20], who[0x30];
    BYTE known[0x220], *building_list[4];
    BYTE* list[kSpPoints];
    BYTE *state[8], *ground_list[2], *up_list[1], *ship_fact[9];
    BYTE value[16];
    float stay_up;
    uint64_t queued;
    BYTE queued_place[0x40];
    uint16_t queued_region, region_now;
    double sam[3];
    int sets, clears, begins, begun_wrong, scripts;
    bool in_room, inside, loading, travels, deaf;
    BYTE* travels_to;
};
static SpGame g_sp;
static BYTE g_sp_cargo[0x36800], g_sp_table[0x200], g_sp_players[0x400];
static BYTE g_sp_out[4096];
static int g_sp_bytes = 0, g_sp_guids = 0;
static BYTE g_sp_guid[64][16];

static void SpWrite(void*, const void* p, uint64_t n) { if (g_sp_bytes + n <= sizeof(g_sp_out)) memcpy(g_sp_out + g_sp_bytes, p, n), g_sp_bytes += static_cast<int>(n); }
static uint32_t SpTell(void*) { return static_cast<uint32_t>(g_sp_bytes); }
static void SpSeek(void*, uint32_t at) { g_sp_bytes = static_cast<int>(at); }
static void SpGuidWritten(void*, const BYTE* guid) { if (g_sp_guids < 64) memcpy(g_sp_guid[g_sp_guids++], guid, 16); }
static void SpGuidOut(void* stream, const BYTE* guid) { GuidOutHook(stream, guid); }
static void SpNumber(void* stream, uint32_t v) { SpWrite(stream, &v, 4); }
static void SpNothing() {}
static BYTE* SpGetFact(void*, BYTE* out, const BYTE* whose, const BYTE* fact) {
    if (whose != g_img + kEverybody || fact != g_sp.fact) ++g_sp.begun_wrong;
    return memcpy(out, g_sp.value, 16), out;
}
static void SpSetFact(void*, const BYTE* whose, const BYTE* fact, const BYTE* guid) {
    if (whose != g_img + kEverybody || fact != g_sp.fact) ++g_sp.begun_wrong;
    ++g_sp.sets;
    if (!g_sp.deaf) memcpy(g_sp.value, guid, 16);
}
static void SpQueue(const BYTE*, const BYTE* who, const BYTE* place, uint16_t region) { g_sp.queued = Rd<uint64_t>(who, 0), memcpy(g_sp.queued_place, place, 0x40), g_sp.queued_region = region; }
static void SpManagerStep() {
    if (!g_sp.queued) return;
    memcpy(g_sp.building[0] + 0x130, g_sp.queued_place, 0x40), SpPut(g_sp.building[0], 0x32, g_sp.queued_region), g_sp.queued = 0;
}
static float SpFloat(void*, const void*, const BYTE* fact) { return fact == g_sp.up ? g_sp.stay_up : 0; }
static void SpClear() { ++g_sp.clears; }
static BYTE SpFact(void*, const void*, const BYTE* fact) { return fact == g_sp.reach || fact == g_sp.open_fact; }
static uint16_t SpRegion(void*) { return g_sp.region_now; }
static BYTE SpLoads(void*) { return g_sp.loading; }
static BYTE SpTravels(void*, BYTE) { return g_sp.travels; }
static BYTE* SpPlayer() { return memcpy(g_sp_players + 0x3C0, g_sp.sam, 24), g_sp_players; }
static BYTE SpRoomRuns(void*) { return g_sp.in_room; }
static void SpAsk(void*, void*, BYTE* message, void*) { if (g_sp.inside || g_sp.in_room) SpPut(message, 0x14, Rd<uint32_t>(message, 0x14) | 0x80); }
static void SpBegins(BYTE* m, BYTE script, BYTE along) {
    if (script) return void(++g_sp.scripts);
    ++g_sp.begins, g_sp.begun_wrong += along || !Rd<uint64_t>(m, 0xC8) || (Rd<uint32_t>(m, 0xC0) & 0x80);
    g_sp.vehicles[0x30 + 0x10] ^= 1;
}
static void SpShipStep() {
    BYTE* const m = g_sp.m;
    uint32_t c0 = Rd<uint32_t>(m, 0xC0);
    BYTE* const to = Rd<BYTE*>(m, 0xC8);
    if (!(c0 & 0xA0) || !to) return;
    const bool script = (c0 & 0x20) != 0, goes = g_sp.in_room || (!script && m[0xD0]);
    c0 = (c0 & ~0xA0u) | 0x40 | (goes ? g_sp.in_room ? 0x2000 : 0x6000 : script ? 0 : 0x8000);
    if (goes) g_sp.travels_to = to;
    else Call<void>(kShipSet, m, Rd<BYTE*>(to, 0x40));
    SpPut(m, 0xC0, c0), SpPut(m, 0xC8, uint64_t{0});
}
static void SpArrives() {
    if (g_sp.travels_to) Call<void>(kShipSet, static_cast<BYTE*>(g_sp.m), Rd<BYTE*>(g_sp.travels_to, 0x40));
    g_sp.travels_to = nullptr, SpPut(g_sp.m, 0xC0, 0u);
}
static uint64_t SpRecord(BYTE* o, BYTE* r, uint64_t a, uint64_t b) {
    r[0] = o[0x28], memcpy(r + 6, o + 0x32, 2), memcpy(r + 0x10, o + 0x130, 0x40);
    return a * 10 + b;
}
static void SpPlace(BYTE* at, double x, double y, double z, float yaw) {
    const double p[3] = {x, y, z};
    const float c = cosf(yaw), s = sinf(yaw), r[9] = {c, s, 0, -s, c, 0, 0, 0, 1};
    memcpy(at, p, 24), memcpy(at + 0x18, r, 36);
}
static void SpVehicle(int i, double x, double y, double z, uint16_t region) {
    BYTE* const r = g_sp.vehicles + 0x30 + static_cast<size_t>(i) * 0x110;
    SpPlace(r + 0x10, x, y, z, 0), SpPut(r, 0x80, region);
    if (Rd<int>(g_sp.vehicles, 0x7950) <= i) SpPut(g_sp.vehicles, 0x7950, i + 1);
}
static void SpShipIn(int p) {
    SpGame& g = g_sp;
    SpPut(g.m, 0x18, SpU(g.ship)), SpPut(g.m, 0x30, SpU(g.part)), memcpy(g.m + 0x68, g.point[p] + 0x50, 0x40), memcpy(g.part + 0x150, g.point[p] + 0x50, 0x40);
}
static const BYTE* SpGuid(int p) { return g_sp.entry[p] + 0x10; }
static bool SpAt(int p) { return !memcmp(g_sp.value, SpGuid(p), 16); }
static void SpFresh() {
    SpGame& g = g_sp;
    memset(static_cast<void*>(&g), 0, sizeof(g)), memset(g_sp_cargo, 0, sizeof(g_sp_cargo));
    static const struct { double x, y, z; float yaw; uint16_t region; } where[kSpPoints] = {{1000, 1000, 50, 0, 100}, {5000, 1000, 60, 1.2f, 100}, {3000, 3000, 20, 0.5f, 200}, {8000, 8000, 10, 0, 100}, {1600, 1000, 55, 0, 100}, {1000, 9000, 70, 0, 100}};
    for (int i = 0; i < kSpPoints; ++i) {
        BYTE *const p = g.point[i], *const e = g.entry[i];
        for (int k = 0; k < 16; ++k) e[k] = static_cast<BYTE>(0x10 + i), e[0x10 + k] = static_cast<BYTE>(0xA0 + i * 16 + k), p[0x10 + k] = static_cast<BYTE>(0x30 + i);
        if (i == kSpStory) memcpy(e + 0x10, g_img + kStoryPlace[0], 16);
        SpPut(e, 0x20, SpU(g_img + 0x3B34CA0));
        SpPut(p, 0x40, SpU(e)), SpPut(p, 0x48, where[i].region), SpPlace(p + 0x50, where[i].x, where[i].y, where[i].z, where[i].yaw), SpPlace(p + 0x90, 2, 3, 4, 0.25f), p[0xD8] = 1;
        SpPut(p, 0xD0, i % 2 ? SpU(g.open_fact) : 0), g.list[i] = p;
    }
    for (int k = 0; k < 16; ++k) g.fact[0x10 + k] = static_cast<BYTE>(0x55 + k);
    SpPut(g.scenes, 0x20, kSpPoints), SpPut(g.scenes, 0x28, SpU(g.list)), SpPut(g.scenes, 0x30, SpU(g.fact));
    SpPut(g.root, 0x30, SpU(g.scenes)), SpPut(g.root, 0x28, SpU(g.rules)), SpPut(g.root, 0x38, SpU(g.sail));
    SpPut(g.sail, 0x20, SpU(g.reach)), SpPut(g.sail, 0x48, 50.0f);
    SpPut(g.rules, 0x20, 5), SpPut(g.rules, 0x28, SpU(g.spots)), SpPut(g.rules, 0x58, 1), g.up_list[0] = g.up, SpPut(g.rules, 0x60, SpU(g.up_list));
    const float spot[16] = {0, 1, 0, 0, -1, 0, 0, 0, 0, 0, 1, 0, 6, -7, 3.5f, 1};
    memcpy(g.spots + 4 * 0x40, spot, 64);
    SpPut(g.m, 0x10, SpU(g.root)), memset(g.m + 0xE8, 0x11, 0x20), g.m[0xF4] = 0x33;
    const float snow = 0.75f;
    memcpy(g.m + 0xEC, &snow, 4), g.m[0x630] = 0, g.m[0x631] = 1, g.m[0x634] = 9;
    for (int i = 0; i < 9; ++i) g.ship_fact[i] = i == 7 ? g.open_fact : i ? g.things : nullptr;
    SpPut(g.part, 0x30, SpU(g.part_rules)), SpPut(g.part_rules, 0x38, 9), SpPut(g.part_rules, 0x40, SpU(g.ship_fact)), SpPut(g.part, 0x194, 0x91DB0003u);
    const auto name = [](uint64_t place) { return 0x1Full << 56 | place << 41 | 5; };
    SpPut(g.buildings, 0x810, SpU(g.known)), SpPut(g.known, 8, name(2)), SpPut(g.known, 0x188, uint64_t{0x4270000042C80000});
    SpPut(g.buildings, 0x48, SpU(g.building_list)), g.building_list[2] = g.building[0], g.building_list[1] = g.building[1];
    SpPut(g.building[0], 0x68, name(2)), SpPut(g.building[1], 0x68, name(1));
    for (int i = 0; i < 2; ++i) g.building[i][0x28] = 0x18, SpPut(g.building[i], 0x32, uint16_t{100}), SpPlace(g.building[i] + 0x130, 1002, 1003, 54, 0.25f);
    SpPut(g.building[0], 0x88, SpU(g.things)), SpPut(g.known, 0x88, SpU(g.things)), SpPut(g.known, 0x128, SpU(g.who)), SpPut(g.who, 0x10, uint64_t{0x77});
    Put(g_sp_table, 0x10, SpU(reinterpret_cast<const void*>(&SpRoomRuns)));
    g.state[4] = g.room, SpPut(g.room, 0, SpU(g_sp_table)), SpPut(g.room, 0x78, SpU(g.room_in)), SpPut(g.room_in, 0x38, SpU(g.known));
    SpPut(g.states, 0x30, 8), SpPut(g.states, 0x38, SpU(g.state));
    SpPut(g.area, 0x50, uint16_t{100}), g.area[0xA8] = 1, g.region_now = 100;
    for (int i = 0; i < 2; ++i) g.ground_list[i] = g.ground[i], SpPlace(g.ground[i] + 0x40, 7000, 7000, 0, 0), SpPut(g.ground[i], 0x80, uint16_t{100});
    SpPut(g.rack, 8, SpU(g.rack_in)), SpPut(g.rack_in, 0x10, uint64_t{1});
    SpPut(g_sp_cargo, 0x60, 2), SpPut(g_sp_cargo, 0x68, SpU(g.ground_list));
    memcpy(g.value, SpGuid(kSpA), 16);
    SpVehicle(0, 7000, 7000, 0, 100);
    g.sam[0] = 3000, g.sam[1] = 5000, g.sam[2] = 0;
}

static void ShipOneRehearsal() {
    static ShipOnes a, b;
    static Tables out, in;
    static Courier way, back;
    static BYTE empty[8];
    a = {}, b = {};
    for (Tables* t : {&out, &in}) {
        for (int k = 0; k < 19; ++k) t->table[k].first = empty, t->table[k].stride = 8, t->table[k].slots = 1, t->table[k].live = [](const Table&, const BYTE*, int, uint64_t* key) { return *key = 0, false; };
        t->tables = 19;
    }
    SetShipOneTableAt(&out, a.mine, &a), SetShipOneTableAt(&in, b.his, &b);
    const bool wired = out.tables == 23 && in.tables == 23 && OpenTables(&out) && OpenTables(&in) && OpenCourier(&way) && OpenCourier(&back);
    LONG64 now = 9000 * g_echo.freq;
    bool sound = true;
    const auto run = [&](int steps) {
        for (int s = 0; s < steps; ++s) {
            now += g_echo.freq / 60;
            SendTables(&out, &way);
            static BYTE packet[4096];
            const int n = PutParcels(&way, now, g_echo.freq / 10, packet, sizeof(packet));
            if (PkAny() % 4) sound = GetParcels(&back, packet, n, false, true) >= 0 && sound;
            while (const Parcel* p = NextParcel(&back)) sound = TakeParcel(&in, p->data, p->bytes, 0) && sound, Opened(&back);
            GetParcels(&way, packet, PutParcels(&back, now, g_echo.freq / 10, packet, sizeof(packet)), true, false);
        }
    };
    ShipOne one = {2, {1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16}, 200, 1, 5, 7, 9, 300, {16, 15, 14, 13, 12, 11, 10, 9, 8, 7, 6, 5, 4, 3, 2, 1}, 400, 3, 8};
    run(30);
    const bool none = b.his[0].state != 2;
    a.mine[0] = one, run(240);
    const bool all = !memcmp(&a.mine[0], &b.his[0], sizeof(one));
    a.mine[0].aboard = 0, a.mine[0].go = 9, run(240);
    const bool changed = !memcmp(&a.mine[0], &b.his[0], sizeof(one));
    a.mine[0].state = 0, run(240);
    Check(wired && sound && none && all && changed && b.his[0].state == 0, "one ship: list 22 brings every number of it over a line that loses one packet in four, each change too, and is empty again when nothing is known");
    const auto with = [&](auto change) { ShipOne o = one; change(o); return GoodShipOne(o); };
    Check(with([](ShipOne&) {}) && !with([](ShipOne& o) { memset(o.point, 0, 16); }) && !with([](ShipOne& o) { o.moving = 2; }) && !with([](ShipOne& o) { o.down = 6; }) && !with([](ShipOne& o) { o.aboard = 8; }) &&
              with([](ShipOne& o) { o.says = 4; }) && !with([](ShipOne& o) { o.says = 5; }) && !with([](ShipOne& o) { memset(o.to, 0, 16); }) && !with([](ShipOne& o) { o.answer = 0; }) && with([](ShipOne& o) { o.ask = 0, memset(o.to, 0, 16), o.says = 0, o.answer = 0; }),
          "one ship: what makes no sense is refused, each number by itself");
    a.mine[0] = one, a.mine[0].down = 77, run(240);
    Check(b.his[0].state != 2 && b.refused > 0, "one ship: nonsense from the line is not taken, and counted");
}

static void ShipPlaceRehearsal(BYTE* img) {
    ShipOneRehearsal();
    ShipPlace& s = g_place;
    const Detour hooks[4] = {s.guid, s.manager, s.record, s.story};
    Check(s.on && s.save_on && s.guid.written && s.manager.written && s.record.written && s.story.written, "ship's place: the game's code is as it was read; the three writers of a save are hooked, and what a script calls");
    s.guid.Disable(), s.manager.Disable(), s.record.Disable(), s.story.Disable();
    static NearPage page;
    page.Allocate(img, g_echo.size);
    const auto flipped = [&](uint32_t at) {
        DWORD old;
        VirtualProtect(img + at, 1, PAGE_EXECUTE_READWRITE, &old), img[at] ^= 1, page.used = 0, PrepareShipPlace(page), img[at] ^= 1, VirtualProtect(img + at, 1, old, &old);
    };
    bool off = true, stays = true;
    for (uint32_t at : {0xBBDF31u, 0xBBDFA5u, 0xBBD804u, 0xBBD96Du, 0xBBE214u, 0xBBDD75u, 0x32020E9u, 0x320282Bu, 0x1F2815Bu}) flipped(at), off = off && !s.on;
    for (uint32_t at : {0x2295470u, 0x127FF28u, 0x12803EBu, 0x6BB2E3u, 0x6BD820u, 0xBC47B3u, 0xBC482Du, 0x125BF75u}) flipped(at), stays = stays && s.on && !s.save_on;
    Check(off && stays, "ship's place: one byte that differs, and nothing is told; one of a save's, and the ship is told of but never moved");

    const auto fn = [](auto f) { return reinterpret_cast<const void*>(f); };
    const struct { uint32_t at; const void* f; } stand[] = {
        {0x1BD860, fn(&SpGetFact)}, {0x2EA660, fn(&SpSetFact)}, {0x126C9C0, fn(&SpQueue)}, {kFloatFact, fn(&SpFloat)}, {0x1DB520, fn(&SpClear)}, {0x148D40, fn(&SpClear)}, {kGetFact, fn(&SpFact)}, {0xA4100, fn(&SpNothing)},
        {0xA38A0, fn(&SpNothing)}, {0x6A5B30, fn(&SpRegion)}, {kIsLoading, fn(&SpLoads)}, {0x13CD470, fn(&SpTravels)}, {0xDA1260, fn(&SpPlayer)}, {0x1618C0, fn(&SpAsk)}, {kShipBegins, fn(&SpBegins)},
        {kGuidOut, fn(&SpGuidOut)}, {0x2652B10, fn(&SpNumber)}, {0x2653420, fn(&SpNothing)}};
    const struct { uint32_t at; const void* p; } global[] = {{kShipManager, g_sp.m}, {kFacts, g_sp.things}, {kBuildings, g_sp.buildings}, {kStates, g_sp.states}, {0x623E5F8, g_sp.configs}, {kVehicles, g_sp.vehicles}, {kBaggage, g_sp_cargo},
        {kAreaCoordinator, g_sp.area}, {kGameModule, g_sp.module}, {kSaveManager, g_sp.things}, {0x2C173C0, fn(&TryAcquireSRWLockExclusive)}, {0x2C173E8, fn(&AcquireSRWLockExclusive)}, {0x2C173F0, fn(&ReleaseSRWLockExclusive)},
        {0x2C17418, fn(&TryAcquireSRWLockShared)}, {0x2C173D8, fn(&AcquireSRWLockShared)}, {0x2C173E0, fn(&ReleaseSRWLockShared)}};
    BYTE code[ARRAYSIZE(stand)][14], kept[ARRAYSIZE(global)][8];
    for (size_t i = 0; i < ARRAYSIZE(stand); ++i) memcpy(code[i], img + stand[i].at, 14), StandIn(stand[i].at, stand[i].f);
    for (size_t i = 0; i < ARRAYSIZE(global); ++i) memcpy(kept[i], img + global[i].at, 8), SetGlobal(global[i].at, global[i].p);
    const auto mask_was = g_echo.unsave_mask.call_original;
    if (!mask_was) g_echo.unsave_mask.call_original = reinterpret_cast<BYTE*>(&SpNothing);
    const bool guard_was = g_guard.on, two_was = g_two_pcs;
    const ShipOnes one_was = g_ship_one;
    g_guard.on = true, g_two_pcs = true;

    LONG64 now = 100000 * g_echo.freq;
    ShipPlaceIn in = {};
    ShipOne &me = g_ship_one.mine[0], &his = g_ship_one.his[0];
    const auto host_at = [&](int p) { his = {}, his.state = 2, memcpy(his.point, SpGuid(p), 16), his.region = Rd<uint16_t>(g_sp.point[p], 0x48); };
    const auto fresh = [&] {
        SpFresh(), s.~ShipPlace(), new (&s) ShipPlace, s.on = s.save_on = true, g_ship_one = {};
        s.guid.call_original = reinterpret_cast<BYTE*>(&SpGuidWritten), s.record.call_original = reinterpret_cast<BYTE*>(&SpRecord), s.manager.call_original = img + kShipOut, s.story.call_original = img + kStoryAsks;
        in = {}, in.world = in.guest = true, in.region = 100, in.sam = reinterpret_cast<const BYTE*>(g_sp.sam);
        host_at(kSpB);
    };
    const auto run = [&](double seconds) {
        for (int i = 0; i < static_cast<int>(seconds * 10); ++i) now += g_echo.freq / 10, in.now = now, g_sp.region_now = in.region, ShipPlaceStep(s, in), SpShipStep(), SpManagerStep();
    };
    const auto story = [&](int p) { StoryAsksHook(SpGuid(p)); };
    const auto menu = [&](int p) {
        SpPut(g_sp.m, 0xC8, SpU(g_sp.point[p])), SpPut(g_sp.m, 0xC0, Rd<uint32_t>(g_sp.m, 0xC0) | 0x80), SpShipStep();
    };

    fresh(), run(1);
    BYTE id[16];
    uint16_t region = 0;
    Check(ShipPointNow() == g_sp.point[kSpA] && ShipPoint(id, &region) && !memcmp(id, SpGuid(kSpA), 16) && region == 100 && ShipPointOf(SpGuid(kSpC)) == g_sp.point[kSpC] && !ShipPointOf(g_sp.fact + 0x10) &&
              me.state == 2 && !memcmp(me.point, SpGuid(kSpA), 16) && me.region == 100 && !me.moving && !me.aboard && SpAt(kSpA) && !g_sp.sets,
          "ship's place: the game's own code says where it is, that is told, and in the first second nothing is touched");

    static BYTE vehicles[sizeof(g_sp.vehicles)];
    memcpy(vehicles, g_sp.vehicles, sizeof(vehicles));
    static BYTE cargo[sizeof(g_sp_cargo)];
    memcpy(cargo, g_sp_cargo, sizeof(cargo));
    run(5);
    alignas(16) BYTE there[0x40];
    Call<void>(kCombine, g_sp.point[kSpB] + 0x50, static_cast<BYTE*>(there), g_sp.point[kSpB] + 0x90);
    const bool went = SpAt(kSpB) && g_sp.sets == 1 && s.moved == 1 && s.away && !memcmp(g_sp.building[0] + 0x130, there, 0x3C) && Rd<float>(g_sp.m, 0xEC) == 0 && !g_sp.m[0x631] && !memcmp(g_sp.configs + 0x20, g_sp.point[kSpB] + 0x10, 16);
    run(600);
    Check(went && g_sp.sets == 1 && ShipSame() && !g_sp.begins && !g_sp.begun_wrong, "ship's place: once, by the game's own setter, his ship goes to the host's point with its building; then it stays there");
    Check(!memcmp(vehicles, g_sp.vehicles, sizeof(vehicles)) && !memcmp(cargo, g_sp_cargo, sizeof(cargo)), "ship's place: no byte of the vehicles or of the cargo has changed");

    static BYTE file[0x20], file_table[0x40], stream[0x1800], facts[0x30], rows[3 * 0x28];
    Put(file, 0, SpU(file_table)), Put(file_table, 8, SpU(fn(&SpWrite))), Put(file_table, 0x28, SpU(fn(&SpSeek))), Put(file_table, 0x30, SpU(fn(&SpTell))), Put(stream, 0x1188, SpU(file));
    Put(facts, 8, SpU(rows)), SpPut(facts, 0x14, 3);
    const auto save_facts = [&] {
        for (int i = 0; i < 3; ++i) {
            BYTE* const r = rows + i * 0x28;
            memset(r, 0x71 + i, 0x20), SpPut(r, 0x20, uint32_t{1}), SpPut(r, 0x24, uint32_t{1});
        }
        memcpy(rows + 0x28, g_sp.fact + 0x10, 16), memcpy(rows + 0x38, g_sp.value, 16);
        g_sp_guids = g_sp_bytes = 0;
        Call<void>(0x2295390, static_cast<BYTE*>(facts), static_cast<BYTE*>(stream));
    };
    const auto fact_saved = [&](int p) {
        return g_sp_guids == 6 && !memcmp(g_sp_guid[0], rows, 16) && !memcmp(g_sp_guid[1], rows + 0x10, 16) && !memcmp(g_sp_guid[2], g_sp.fact + 0x10, 16) && !memcmp(g_sp_guid[3], SpGuid(p), 16) &&
               !memcmp(g_sp_guid[4], rows + 0x50, 16) && !memcmp(g_sp_guid[5], rows + 0x60, 16);
    };
    const auto save_manager = [&](float* snow, BYTE* first) {
        static BYTE before[sizeof(g_sp.m)], one[sizeof(g_sp_out)];
        memcpy(before, g_sp.m, sizeof(before)), g_sp_guids = g_sp_bytes = 0;
        ShipOutHook(nullptr, stream);
        const bool same = !memcmp(before, g_sp.m, sizeof(before));
        const int n = g_sp_bytes;
        memcpy(one, g_sp_out, sizeof(one));
        *snow = -1, *first = 0xFF;
        for (int probe = 0; probe < 2; ++probe) {
            float f = 123.5f;
            if (probe) g_sp.m[0x631] = 0x5A; else memcpy(g_sp.m + 0xEC, &f, 4);
            g_sp_guids = g_sp_bytes = 0;
            Call<void>(kShipOut, static_cast<BYTE*>(nullptr), static_cast<BYTE*>(stream));
            for (int i = 0; i < g_sp_bytes; ++i) {
                if (!probe && i + 4 <= g_sp_bytes && !memcmp(g_sp_out + i, &f, 4)) memcpy(snow, one + i, 4);
                if (probe && g_sp_out[i] == 0x5A) *first = one[i];
            }
            memcpy(g_sp.m, before, sizeof(before));
        }
        return same && n == g_sp_bytes;
    };
    BYTE record[2][0x100] = {};
    const auto save_records = [&](bool inside) {
        if (inside) ShipWriter(true);
        const uint64_t r = RecordOutHook(g_sp.building[0], record[0], 4, 2) + RecordOutHook(g_sp.building[1], record[1], 4, 2);
        ShipWriter(false);
        return r == 84;
    };
    const auto record_at = [&](int i, int p) {
        Call<void>(kCombine, g_sp.point[p] + 0x50, static_cast<BYTE*>(there), g_sp.point[p] + 0x90);
        return record[i][0] == 0x18 && Rd<uint16_t>(record[i], 6) == Rd<uint16_t>(g_sp.point[p], 0x48) && !memcmp(record[i] + 0x10, there, 0x3C);
    };
    float snow = 0;
    BYTE first = 0;
    ShipSaveBegins(), save_facts();
    Check(fact_saved(kSpA) && SpAt(kSpB) && s.facts == 1, "ship's place: the save gets his OWN place in the fact, the other facts as they are, and the game still has the host's");
    const bool manager = save_manager(&snow, &first);
    Check(manager && snow == 0.75f && first == 1 && s.managers == 1, "ship's place: the ship's manager is saved with his own snow and arrival mark, and has the present ones again afterwards");
    SpPlace(g_sp.building[1] + 0x130, 1, 2, 3, 0);
    const bool forwards = save_records(true);
    Check(forwards && record_at(0, kSpA) && Rd<double>(record[1], 0x10) == 1 && s.records == 1 && !ShipSaveBad(), "ship's place: the ship's record among the buildings has his own place, another building its own");
    save_records(false);
    Check(record_at(0, kSpB), "ship's place: the same record made for something else than a save is left alone");

    static BYTE system[0x60];
    memset(system, 0x44, sizeof(system));
    uint64_t how = 0xAB01;
    ShipSavesAt(system, &how);
    const bool far_off = how == 0xAB01 && system[0x18] == 0x44 && !ShipRefusesSave();
    SpShipIn(kSpB), memcpy(g_sp.sam, g_sp.point[kSpB] + 0x50, 24), g_sp.sam[0] += 5, g_sp.sam[2] += 3, run(1);
    const bool aboard = me.aboard == 1 && s.fits == 1 && !ShipRefusesSave();
    ShipSavesAt(system, &how);
    const double* const spot = reinterpret_cast<const double*>(system + 0x18);
    if (!(fabs(spot[0] - 1006) < 0.001 && fabs(spot[1] - 993) < 0.001)) printf("  ship: the spot is %.3f %.3f %.3f\n", spot[0], spot[1], spot[2]);
    Check(far_off && aboard && how == 0xAB02 && fabs(spot[0] - 1006) < 0.001 && fabs(spot[1] - 993) < 0.001 && fabs(spot[2] - 53.5) < 0.001 && !Rd<uint64_t>(system, 0x30) && !Rd<uint64_t>(system, 0x38) && system[0x17] == 0x44 && system[0x40] == 0x44,
          "ship's place: who disconnects aboard is saved in his own ship, where the game puts who boards it; who is far from it where he is");
    const auto saved_at = [&](double x, double z) {
        g_sp.sam[0] = Rd<double>(g_sp.point[kSpB], 0x50) + x, g_sp.sam[1] = Rd<double>(g_sp.point[kSpB], 0x58), g_sp.sam[2] = Rd<double>(g_sp.point[kSpB], 0x60) + z, run(0.2);
        how = 1, memset(system, 0x44, sizeof(system)), ShipSavesAt(system, &how);
        return how == 2 && fabs(spot[0] - 1006) < 0.001;
    };
    const bool bow = saved_at(30, 45) && !me.aboard, top = saved_at(10, 90) && !me.aboard, edge = saved_at(110, 0) && !me.aboard, beside = !saved_at(150, 0) && how == 1 && system[0x18] == 0x44;
    Check(bow && top && edge && beside, "ship's place: somewhere on the ship, but outside the small space that counts as aboard: he is saved in his own ship too; 150 m away where he is");
    saved_at(5, 3);
    SpPut(g_sp.part, 0x150, 5001.0), run(0.5);
    const bool crooked = ShipRefusesSave();
    how = 1, ShipSavesAt(system, &how);
    Check(crooked && how == 1 && ShipSaveBad(), "ship's place: a ship that does not stand on its point says nothing sure of a spot in it: that save is refused, and thrown away if it was made");
    fresh(), host_at(kSpC), memcpy(s.allowed, SpGuid(kSpC), 16), run(5);
    const bool crossed = SpAt(kSpC) && s.own.region == 100;
    in.region = 200, memcpy(g_sp.sam, g_sp.point[kSpC] + 0x50, 24), SpShipIn(kSpC), run(1);
    Check(crossed && me.aboard == 1 && ShipRefusesSave() && WhatRefuses() == 1ull << 63, "ship's place: aboard in another region than his own ship: the question says that it cannot be saved");

    const auto made = [&](bool fact, bool number, bool building, bool away) {
        fresh(), run(10);
        if (!away) ShipIsOwn(s);
        ShipSaveBegins(), how = 1, ShipSavesAt(system, &how);
        const bool early = !ShipSaveJudge(1) && !ShipSaveJudge(2) && !ShipSaveBad();
        if (fact) save_facts();
        if (number) save_manager(&snow, &first);
        if (building) save_records(true);
        ShipSaveJudge(3);
        return early && !ShipSaveBad();
    };
    const bool all_three = made(true, true, true, true), no_fact = !made(false, true, true, true), no_number = !made(true, false, true, true), no_record = !made(true, true, false, true), at_home = made(false, false, false, false);
    Check(all_three && no_fact && no_number && no_record && at_home, "ship's place: a save in which one of the three was not used is thrown away; at his own place nothing is asked for");
    fresh(), run(10), ShipSaveBegins(), ShipSavesAt(system, &how), save_facts(), save_manager(&snow, &first);
    static BYTE owner[0xB0];
    SpPut(owner, 0xA8, uint64_t{1}), SpPut(g_sp.building[0], 0x188, SpU(owner));
    ShipSaveJudge(3);
    const bool left_out = !ShipSaveBad();
    ShipSaveBegins(), ShipSavesAt(system, &how), save_facts(), save_manager(&snow, &first), save_records(true), StoryAsksHook(SpGuid(kSpF)), ShipSaveJudge(3);
    Check(left_out && ShipSaveBad(), "ship's place: a record the game itself leaves out of the save is not missed; a word of his story that came in between throws the save away");
    fresh(), run(10), ShipSaveBegins(), ShipSavesAt(system, &how), save_facts(), save_manager(&snow, &first), save_records(true);
    ShipSavesAt(system, &how), ShipSaveJudge(3);
    Check(ShipSaveBad() && !s.facts, "ship's place: the game puts the save together a second time: what was counted for the first does not count for it");

    fresh(), run(10), ShipSaveBegins(), ShipSavesAt(system, &how), save_facts(), save_manager(&snow, &first), ShipSaveJudge(3);
    const bool one_goes = ShipSaveBad() && !s.save_dead;
    ShipSaveBegins(), ShipSavesAt(system, &how), save_facts(), save_manager(&snow, &first), save_records(true), ShipSaveJudge(3);
    const bool next_good = !ShipSaveBad() && !s.save_dead;
    SpPut(g_sp.building[0], 0x68, uint64_t{7});
    const bool other_name = !ShipBuilding();
    Check(one_goes && next_good && other_name, "ship's place: the entry of what is known about the ship is never taken for its building; a save that goes does not take the next one with it");

    struct Case { const char* what; void (*set)(); };
    static ShipPlaceIn* t_in;
    t_in = &in;
    const Case cases[] = {
        {"I am the host, or alone", [] { t_in->guest = false; }},
        {"he loads", [] { t_in->world = false; }},
        {"he leaves", [] { t_in->leaves = true; }},
        {"a cutscene", [] { t_in->bits = 1ll << 6; }},
        {"a room", [] { t_in->bits = 1ll << 3; }},
        {"fast travel", [] { t_in->bits = 1ll << 13; }},
        {"a change of region", [] { t_in->bits = 1ll << 31; }},
        {"a flight", [] { SpPut(g_sp.m, 0xC0, 0x40u); }},
        {"a flight that waits for its scenes", [] { SpPut(g_sp.m, 0xC0, 0x8000u); }},
        {"a place is chosen", [] { SpPut(g_sp.m, 0xC8, SpU(g_sp.point[kSpE])); }},
        {"a fight at the ship", [] { SpPut(g_sp.m, 0x208, 2); }},
        {"the story holds something there", [] { SpPut(g_sp.m, 0x48, uint64_t{1}); }},
        {"the story keeps it up", [] { g_sp.stay_up = 5; }},
        {"the game loads", [] { g_sp.loading = true; }},
        {"no building of the ship", [] { SpPut(g_sp.buildings, 0x810, uint64_t{0}); }},
        {"he is in its room", [] { g_sp.in_room = true; }},
        {"he is boarded", [] { SpPut(g_sp.m, 0xC0, 0x100u); }},
        {"he is 150 m from it", [] { SpShipIn(kSpA), g_sp.sam[0] = 1150, g_sp.sam[1] = 1000; }},
        {"he stands where it would come", [] { g_sp.sam[0] = 5000, g_sp.sam[1] = 1050, g_sp.sam[2] = 60; }},
        {"nobody knows where he is", [] { t_in->sam = nullptr; }},
        {"the host has told nothing", [] { g_ship_one.his[0].state = 1; }},
        {"the host's is on its way", [] { g_ship_one.his[0].moving = 1; }},
        {"a place this game does not have", [] { g_ship_one.his[0].point[3] ^= 1; }},
        {"a place of the story", [] { memcpy(g_ship_one.his[0].point, SpGuid(kSpStory), 16); }},
        {"his own is at a place of the story", [] { memcpy(g_sp.value, SpGuid(kSpStory), 16); }},
        {"a vehicle stands there", [] { SpVehicle(1, 5010, 1000, 60, 100); }},
        {"his vehicle is in it, and he is 500 m away", [] { SpVehicle(1, 1005, 1000, 53, 100), g_sp.sam[0] = 1500, g_sp.sam[1] = 1000; }},
        {"his cargo lies in it, and he is 500 m away", [] { SpPlace(g_sp.ground[1] + 0x40, 1005, 1000, 53, 0), g_sp.sam[0] = 1500, g_sp.sam[1] = 1000; }},
        {"a part of the save is off", [] { g_place.save_on = false; }},
        {"a fault in a save", [] { g_place.save_dead = 1; }},
        {"the save guard is off", [] { g_guard.on = false; }},
    };
    bool none_moves = true;
    for (const Case& c : cases) {
        fresh(), c.set();
        BYTE was[16];
        memcpy(was, g_sp.value, 16), run(30);
        const bool right = !g_sp.sets && !memcmp(was, g_sp.value, 16) && !g_sp.begins;
        if (!right) none_moves = false, printf("      (it moved although: %s)\n", c.what);
        g_guard.on = true;
    }
    Check(none_moves, "ship's place: it stays where it is for each of the reasons");
    struct Fine { const char* what; void (*set)(); };
    const Fine fine[] = {
        {"his vehicle is in it, and he is 2 km away", [] { SpVehicle(1, 1005, 1000, 53, 100); }},
        {"cargo in a rack, 500 m away", [] { SpPlace(g_sp.ground[1] + 0x40, 1005, 1000, 53, 0), SpPut(g_sp.ground[1], 0x98, SpU(g_sp.rack)), g_sp.sam[0] = 1500, g_sp.sam[1] = 1000; }},
        {"a vehicle at the same numbers in the other region", [] { SpVehicle(1, 5010, 1000, 60, 200); }},
        {"100 m from a ship that is not in the world", [] { g_sp.sam[0] = 1100, g_sp.sam[1] = 1000; }},
        {"the fight is over (4)", [] { SpPut(g_sp.m, 0x208, 4); }},
        {"he is in another region: one ship all the same", [] { t_in->region = 200; }},
        {"night and the path are noted", [] { t_in->bits = 1ll << 33 | 1ll << 35; }},
    };
    bool each = true;
    for (const Fine& f : fine)
        if (fresh(), f.set(), run(10); !SpAt(kSpB) || g_sp.sets != 1) each = false, printf("      (it did not move although: %s: %s)\n", f.what, s.why);
    Check(each, "ship's place: and it goes when nothing real speaks against it");

    fresh(), host_at(kSpC), run(10);
    const bool abroad = SpAt(kSpC) && s.away && s.own.region == 100;
    fresh(), memcpy(g_sp.value, SpGuid(kSpC), 16), run(10), save_facts();
    Check(abroad && SpAt(kSpB) && s.own.region == 200 && fact_saved(kSpC), "ship's place: the host's ship is in another region than his: it goes there and comes back from there all the same, and his save has his own");

    fresh(), g_sp.deaf = true, run(9);
    const int early = g_sp.sets;
    run(300);
    Check(early == 1 && g_sp.sets >= 4 && g_sp.sets <= 6 && s.failed == g_sp.sets && SpAt(kSpA) && !s.away, "ship's place: a place the game does not take is tried again after 10, 20, 40 s and so on, and his save is his own");

    fresh(), run(10), story(kSpF);
    const bool took = g_sp.scripts == 1 && (Rd<uint32_t>(g_sp.m, 0xC0) & 0x20);
    SpShipStep(), run(0.1), save_facts();
    const bool at_once = me.moving && fact_saved(kSpF);
    SpArrives(), run(1);
    const bool new_own = SpAt(kSpF) && !s.away && s.storied == 1 && !s.flown;
    save_facts();
    const bool saved_new = fact_saved(kSpF);
    run(60), save_facts();
    Check(took && at_once && new_own && saved_new && SpAt(kSpB) && s.away && !memcmp(s.own.point, SpGuid(kSpF), 16) && fact_saved(kSpF), "ship's place: his own story moves it: that is his own place from now on, in the save too, and the host's is shown again later");
    fresh(), run(10), story(kSpB);
    const bool silent = SpAt(kSpB) && !g_sp.scripts && !Rd<uint32_t>(g_sp.m, 0xC0) && !Rd<uint64_t>(g_sp.m, 0xC8) && s.away;
    run(1), save_facts();
    const bool keeps = SpAt(kSpB) && !s.away && s.storied == 1 && fact_saved(kSpB);
    in.guest = false, run(120);
    Check(silent && keeps && SpAt(kSpB) && !s.back, "ship's place: his own story sends it to the very place the host's has: then that is his own, in the save and when the line is gone");
    fresh(), run(10), in.guest = false, run(5), story(kSpA), SpShipStep(), run(1), SpArrives(), run(1);
    Check(SpAt(kSpA) && !s.away && s.storied == 1 && Rd<float>(g_sp.m, 0xEC) == 0.75f, "ship's place: his own story sends it to where his own is: it is his own again, with its snow");
    fresh(), his.state = 1, run(3), story(kSpF), SpShipStep(), run(1);
    const bool own_way = !s.away && me.moving;
    SpArrives(), run(1), save_facts();
    Check(own_way && !s.away && !s.flown && SpAt(kSpF) && fact_saved(kSpF), "ship's place: his own story moves it from his own place while the line is open: no course, his save goes with it");
    fresh(), his.state = 1, run(3), SpPut(g_sp.m, 0xC0, 0x40u), run(0.2);
    const bool guessed = s.away != 0;
    memcpy(g_sp.value, SpGuid(kSpF), 16), StoryAsksHook(SpGuid(kSpF)), run(0.1), save_facts();
    const bool mended = fact_saved(kSpF);
    SpPut(g_sp.m, 0xC0, 0u), run(1);
    Check(guessed && mended && !s.away, "ship's place: the word of his story counts also when it comes after the flight was seen");
    fresh(), run(10), StoryAsksHook(g_sp.fact + 0x10), run(1), save_facts();
    Check(s.away && !s.storied && fact_saved(kSpA), "ship's place: a place the game does not have, asked for by a script: nothing changes, as in the game");

    fresh(), run(10), in.guest = false, run(50);
    const bool waits = SpAt(kSpB) && s.away;
    run(20);
    Check(waits && SpAt(kSpA) && !s.away && s.back == 1 && g_sp.sets == 2 && Rd<float>(g_sp.m, 0xEC) == 0.75f && g_sp.m[0xF4] == 0x33 && g_sp.m[0x631] == 1 && !memcmp(g_sp.building[0] + 0x130, (Call<void>(kCombine, g_sp.point[kSpA] + 0x50, static_cast<BYTE*>(there), g_sp.point[kSpA] + 0x90), there), 0x3C),
          "ship's place: the line is gone for a minute: his ship is back at his own place, with its snow and its mark");
    fresh(), run(10), in.guest = false, run(40), in.guest = true, run(40);
    Check(SpAt(kSpB) && g_sp.sets == 1, "ship's place: a line that comes back within the minute changes nothing");
    fresh(), run(10), SpShipIn(kSpB), memcpy(g_sp.sam, g_sp.point[kSpB] + 0x50, 24), in.guest = false, run(300);
    Check(SpAt(kSpB) && s.away, "ship's place: the ship does not go away under him when the line is gone; his save has his own place all the same");
    fresh(), run(10), in.title = true, run(1);
    Check(!s.away && me.state == 0, "ship's place: at the title everything is forgotten: the next save brings its own");

    fresh(), SpVehicle(1, 1005, 1000, 53, 100), run(10);
    const bool gone = SpAt(kSpB);
    g_sp.sam[0] = 1500, g_sp.sam[1] = 1000, run(20);
    const bool home = SpAt(kSpA) && !s.away;
    g_sp.sam[0] = 3000, g_sp.sam[1] = 5000, run(60);
    Check(gone && home && SpAt(kSpB), "ship's place: his vehicle stands in his own ship: the ship is back before he can see the place, and goes again when he is far");

    const char* why = nullptr;
    const auto commit = [&](int p) { return ShipCommit(SpGuid(p), &why); };
    fresh(), run(10);
    const bool may = ShipMayMove(&why) && !*why;
    const LiftPhase lift_was = g_lift.phase;
    g_lift.phase = LiftPhase::Asked;
    const bool lifted = !ShipMayMove(&why) && !commit(kSpC);
    g_lift.phase = lift_was;
    Check(lifted && lift_was != LiftPhase::Asked && ShipMayMove(&why), "ship's place: no course while the lift is asked for: the game keeps one travel and drops the other");
    const bool there_already = !commit(kSpB) && !commit(kSpStory) && !ShipCommit(g_sp.fact + 0x10, &why);
    const bool agreed = commit(kSpC);
    host_at(kSpC), run(30);
    Check(may && there_already && agreed && SpAt(kSpC) && !g_sp.begins && s.own.region == 100 && in.region == 100, "ship's place: a course to the other region, he is not aboard: only his ship's place changes, he stays");
    in.guest = false, run(80);
    const bool home_again = SpAt(kSpA) && !s.away;
    in.guest = true, SpShipIn(kSpA), g_sp.sam[0] = 1150, g_sp.sam[1] = 1000, run(30);
    Check(home_again && SpAt(kSpA), "ship's place: home again after a course, he stands 150 m from it and they meet anew: that old yes does not take the ship away so near to him");
    fresh(), run(10), SpShipIn(kSpB), memcpy(g_sp.sam, g_sp.point[kSpB] + 0x50, 24), g_sp.inside = true, run(1);
    const bool goes = commit(kSpF) && g_sp.begins == 1 && !g_sp.begun_wrong && Rd<uint64_t>(g_sp.m, 0xC8) == SpU(g_sp.point[kSpF]) && (Rd<uint32_t>(g_sp.m, 0xC0) & 0x80) && g_sp.m[0xD0];
    const bool twice = !commit(kSpE);
    SpShipStep();
    const bool eaten = !(Rd<uint32_t>(g_sp.m, 0xC0) & 0x80);
    run(1), save_facts();
    const bool in_flight = eaten && fact_saved(kSpA) && me.moving;
    host_at(kSpF), SpArrives(), SpShipIn(kSpF), memcpy(g_sp.sam, g_sp.point[kSpF] + 0x50, 24), run(1);
    Check(goes && twice && in_flight && s.flown == 1 && s.away && !memcmp(s.own.point, SpGuid(kSpA), 16) && ShipSame(), "ship's place: a course while he is aboard: by the menu's own way, he goes along, and every save on the way has his own place");
    fresh(), host_at(kSpA), run(5), SpShipIn(kSpA), memcpy(g_sp.sam, g_sp.point[kSpA] + 0x50, 24), g_sp.inside = true, run(1);
    const bool from_own = !s.away && commit(kSpF) && s.away && !memcmp(s.own.point, SpGuid(kSpA), 16);
    SpShipStep(), run(2), host_at(kSpF), SpArrives(), SpShipIn(kSpF), memcpy(g_sp.sam, g_sp.point[kSpF] + 0x50, 24), run(5), save_facts();
    Check(from_own && SpAt(kSpF) && s.flown == 1 && !s.storied && s.away && fact_saved(kSpA), "ship's place: a course from his own place while he is aboard: afterwards every save still has his own place");
    g_sp.inside = true, host_at(kSpF);
    const bool homewards = commit(kSpA);
    SpShipStep(), run(1), host_at(kSpA), SpArrives(), SpShipIn(kSpA), memcpy(g_sp.sam, g_sp.point[kSpA] + 0x50, 24), run(5);
    Check(homewards && SpAt(kSpA) && !s.away && s.flown == 2 && Rd<float>(g_sp.m, 0xEC) == 0.75f, "ship's place: a course that leads to his own place: it is his own again, with its snow");
    fresh(), run(10), SpShipIn(kSpB), memcpy(g_sp.sam, g_sp.point[kSpB] + 0x50, 24), g_sp.inside = true, run(1);
    const bool begun = commit(kSpF);
    SpShipStep(), run(0.5), story(kSpE), run(0.1), save_facts();
    Check(begun && fact_saved(kSpE), "ship's place: his story asks for another place during a course: the save has what his story wants");
    fresh(), host_at(kSpA), run(5), SpShipIn(kSpA), memcpy(g_sp.sam, g_sp.point[kSpA] + 0x50, 24), g_sp.inside = true, SpVehicle(1, 1005, 1000, 53, 100), run(1);
    const bool his_things = !ShipMayMove(&why, true) && !commit(kSpE) && !g_sp.begins && !Rd<uint64_t>(g_sp.m, 0xC8);
    SpVehicle(1, 7000, 7000, 0, 100), run(1);
    const bool asker = ShipMayMove(&why);
    menu(kSpF), run(1);
    in.guest = false, SpArrives(), run(1), save_facts();
    Check(his_things && asker && s.away && s.flown == 1 && fact_saved(kSpA), "ship's place: from his own place with a vehicle of his in the ship no course of his own, and none to a place near by; without one he keeps his own place, also when the line ends on the way");
    fresh(), host_at(kSpA), run(5), SpShipIn(kSpA), memcpy(g_sp.sam, g_sp.point[kSpA] + 0x50, 24), g_sp.inside = true, SpVehicle(1, 1005, 1000, 53, 100), run(1);
    memcpy(vehicles, g_sp.vehicles, sizeof(vehicles));
    const bool stays_there = commit(kSpF) && !g_sp.begins && Rd<uint64_t>(g_sp.m, 0xC8) == SpU(g_sp.point[kSpF]) && (Rd<uint32_t>(g_sp.m, 0xC0) & 0x80);
    SpShipStep(), run(1), host_at(kSpF), SpArrives(), SpShipIn(kSpF), memcpy(g_sp.sam, g_sp.point[kSpF] + 0x50, 24), run(10), save_facts();
    Check(stays_there && SpAt(kSpF) && !memcmp(vehicles, g_sp.vehicles, sizeof(vehicles)) && s.away && fact_saved(kSpA), "ship's place: he is aboard with his vehicle in the ship at his own place, and the course goes far away: he goes, and no order is given for the vehicle");
    fresh(), run(10), SpShipIn(kSpB), memcpy(g_sp.sam, g_sp.point[kSpB] + 0x50, 24), run(1);
    const bool deck = !commit(kSpF) && !g_sp.begins;
    g_sp.inside = true, in.bits = 1ll << 6, run(0.1);
    const bool scene = !commit(kSpF);
    in.bits = 0;
    Check(deck && scene && !g_sp.begins, "ship's place: no course while the game would leave him behind, or in a scene");
    fresh(), in.guest = false, run(2);
    const bool hosts = commit(kSpF) && g_sp.begins == 1;
    SpShipStep(), run(1), SpArrives(), run(1), save_facts();
    Check(hosts && !s.away && fact_saved(kSpF), "ship's place: the host's own flight, asked for by the guest, is the menu's own; it is in his save");

    fresh(), run(1), his.aboard = 1;
    const bool hidden = ShipHidesHim() && !ShipSame();
    run(9);
    const bool shown = !ShipHidesHim() && ShipSame();
    his.moving = 1;
    const bool flies = ShipHidesHim();
    his.aboard = 0;
    Presence p = {};
    p.open = true, p.mine = p.his = kWordHere | 100, p.now = 100 * kSecond, p.word_at = p.moment_at = p.now, p.moments = 3, p.look = p.other_ship = true, p.apart = 40;
    MapIn mi = {};
    mi.world = mi.open = mi.other_ship = true, mi.mine = mi.his = kWordHere | 100, mi.now = mi.word_at = mi.moment_at = 100 * kSecond;
    const bool gone_both = WhyGone(p) == Gone::OtherShip && WhyOffMap(mi, false) == OffMap::OtherShip && strstr(GoneText(Gone::OtherShip), "ship") && strstr(OffMapText(OffMap::OtherShip), "ship");
    p.other_ship = mi.other_ship = false;
    Check(hidden && shown && flies && !ShipHidesHim() && gone_both && WhyGone(p) == Gone::No && WhyOffMap(mi, false) == OffMap::No, "ship's place: a partner aboard HIS ship is shown only where mine stands too; the body and the map have a reason for it");

    fresh(), run(10), SpPut(g_sp.root, 0x30, uint64_t{0x10});
    in.now = now += g_echo.freq;
    Guarded(&s.dead, "the place of the ship", [&] { ShipPlaceStep(s, in); });
    SpPut(g_sp.root, 0x30, SpU(g_sp.scenes));
    const bool only_this = s.dead && !s.save_dead && s.away;
    save_facts();
    Check(only_this && fact_saved(kSpA), "ship's place: a fault in it: it stops, and his own place still goes into the save");
    ShipSaveBegins(), SetGlobal(kShipManager, reinterpret_cast<const void*>(0x10));
    void* const original = s.manager.call_original;
    s.manager.call_original = reinterpret_cast<BYTE*>(&SpNothing), ShipOutHook(nullptr, stream), s.manager.call_original = original, SetGlobal(kShipManager, g_sp.m);
    Check(s.save_dead && ShipSaveBad(), "ship's place: a fault while a save is written: that save is not kept");

    fresh(), SpShipIn(0), run(10);
    Check(g_ship_one.mine[0].down == 3, "ship's place: what the other PC is told of its state is the one byte of it, whatever stands behind it");
    fresh(), run(10);
    static char text[1024];
    auto* const log_was = g_log_now;
    g_log_now = [](const char* f, ...) { va_list a; va_start(a, f), _vsnprintf_s(text, _TRUNCATE, f, a), va_end(a); };
    LogShipPlace(), g_log_now = log_was;
    const bool logged = strstr(text, "the ship: on; mine B3B2B1B0 region 100 aboard 0 (not his own place), his B3B2B1B0 region 100 aboard 0, the same place yes | moved 1, back 0") != nullptr && s.listed;
    if (!logged) printf("  %s\n", text);
    Check(logged, "ship's place: the log says where both are and what was done");

    {
        fresh();
        static BYTE truck[0x500];
        static BYTE ship_at[0x100];
        const double xyz[3] = {1000, 1000, 50};
        SpPut(ship_at, 0x48, uint16_t{100}), memcpy(ship_at + 0x50, xyz, 24);
        const int nobody = ShipThings(ship_at, kInShip, true);
        SpVehicle(1, xyz[0] + 5, xyz[1], xyz[2], Rd<uint16_t>(ship_at, 0x48));
        BYTE* const its_row = g_sp.vehicles + 0x30 + 0x110;
        SpPut(its_row, 0xA0, SpU(truck)), SpPut(truck, 0x498, 0);
        const int my_own = ShipThings(ship_at, kInShip, true);
        SpPut(truck, 0x498, kRideKind);
        const int stand_in = ShipThings(ship_at, kInShip, true);
        SpPut(g_sp.vehicles, 0x7950, 1);
        SpPlace(g_sp.ground[1] + 0x40, xyz[0], xyz[1] + 5, xyz[2], 0), SpPut(g_sp.ground[1], 0x80, Rd<uint16_t>(ship_at, 0x48)), SpPut(g_sp.ground[1], 0x18, uint64_t{7} << 41 | 5);
        const int case_mine = ShipThings(ship_at, kInShip, true);
        GateHeld* const held = g_cargo_gate.held;
        if (!held) g_cargo_gate.held = static_cast<GateHeld*>(VirtualAlloc(nullptr, sizeof(GateHeld) * kPlacesMost, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
        const LONG64 id_was = g_cargo_gate.held[7].id;
        g_cargo_gate.held[7].id = 7ll << 41 | 5;
        const int case_his = ShipThings(ship_at, kInShip, true);
        g_cargo_gate.held[7].id = id_was;
        if (!held) VirtualFree(g_cargo_gate.held, 0, MEM_RELEASE), g_cargo_gate.held = nullptr;
        if (nobody || my_own != 1 || stand_in || case_mine != 1 || case_his) printf("  ship's place: none %d, truck %d %d, case %d %d\n", nobody, my_own, stand_in, case_mine, case_his);
        Check(!nobody && my_own == 1 && !stand_in, "ship's place: a truck of mine in the ship counts, the one that stands here for his does not");
        Check(case_mine == 1 && !case_his, "ship's place: a case of mine in the ship counts, the one that lies here for his does not");
    }

    fresh(), g_two_pcs = false;
    const LONG64 ahead = g_time_ahead;
    for (int i = 0; i < 300; ++i) g_time_ahead += g_echo.freq / 10, ShipPlaceStep(true, g_sp.ground[0]);
    Check(!g_sp.sets && !g_sp.begins && SpAt(kSpA) && !s.dead, "ship's place: one PC alone: nothing of the game changes");
    g_time_ahead = ahead;

    for (size_t i = 0; i < ARRAYSIZE(stand); ++i) PutBack(img + stand[i].at, code[i], 14);
    for (size_t i = 0; i < ARRAYSIZE(global); ++i) SetGlobal(global[i].at, Rd<void*>(kept[i], 0));
    s.~ShipPlace(), new (&s) ShipPlace;
    s.on = s.save_on = true, s.guid = hooks[0], s.manager = hooks[1], s.record = hooks[2], s.story = hooks[3], s.save_on = s.guid.Enable() && s.manager.Enable() && s.record.Enable() && s.story.Enable();
    g_echo.unsave_mask.call_original = mask_was, g_guard.on = guard_was, g_two_pcs = two_was, g_ship_one = one_was;
}
