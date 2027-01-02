#pragma once

constexpr int kSmNowhere = 0x5123, kSmRoom = 64;
static BYTE g_sm_system[0x60], g_sm_facility[2 * 0x70], g_sm_record[5 * 0x70], g_sm_map[kSmRoom * 0x18], g_sm_info[256][0x180];
static BYTE* g_sm_infos[256];
static BYTE* g_sm_other = nullptr;
static bool g_sm_ask = false;
static BYTE* SmInfo(int number) { return reinterpret_cast<BYTE* (*)(void*, int)>(g_img + kBuildInfo)(nullptr, number); }
static bool SmKnow() {
    BdWorld& w = g_sg_world;
    memset(g_sm_map, 0, sizeof(g_sm_map)), memset(g_sm_info, 0, sizeof(g_sm_info));
    bool alone = true;
    for (int i = 0; i < w.count; ++i) {
        const int number = Rd<int>(w.all[i], 0x70);
        const uint32_t hash = _mm_crc32_u32(0, static_cast<uint32_t>(number)) | 0x80000000u;
        BYTE* const e = g_sm_map + static_cast<size_t>(hash & (kSmRoom - 1)) * 0x18;
        alone = alone && !Rd<int>(e, 0x10);
        Put(e, 0, reinterpret_cast<uint64_t>(w.all[i])), memcpy(e + 8, &number, 4), memcpy(e + 0x10, &hash, 4);
        g_sm_infos[i] = g_sm_info[i], g_sm_info[i][0x16C] = w.all[i][0x30];
    }
    const int room = kSmRoom;
    Put(w.m, 0xF0, reinterpret_cast<uint64_t>(g_sm_map)), memcpy(w.m + 0xF8, &w.count, 4), memcpy(w.m + 0xFC, &room, 4), Put(w.m, 0x58, reinterpret_cast<uint64_t>(g_sm_infos));
    return alone;
}
static void SmRecords(std::initializer_list<int> numbers) {
    const int one = 1, n = static_cast<int>(numbers.size());
    int i = 0;
    for (int number : numbers) memset(g_sm_record + i * 0x70, 0x40 + (number & 0xF), 0x70), memcpy(g_sm_record + i++ * 0x70 + 0x60, &number, 4);
    memset(g_sm_facility, 0x11, sizeof(g_sm_facility));
    memcpy(g_sm_system + 0x28, &one, 4), Put(g_sm_system, 0x30, reinterpret_cast<uint64_t>(g_sm_facility)), memcpy(g_sm_system + 0x38, &n, 4), Put(g_sm_system, 0x40, reinterpret_cast<uint64_t>(g_sm_record));
}
static BYTE g_sm_scratch[0x20000];
static bool SmSave() {
    g_sg_n = 0, g_sg_calls = 0;
    const int room = sizeof(g_sm_scratch);
    memset(g_sm_scratch, 0xCD, sizeof(g_sm_scratch));
    memcpy(g_sg_thread.block + 0x19F4, &room, 4), Put(g_sg_thread.block, 0x19F8, reinterpret_cast<uint64_t>(g_sm_scratch)), Put(g_sg_thread.block, 0x1A00, reinterpret_cast<uint64_t>(g_sm_scratch));
    __try {
        reinterpret_cast<void (*)(void*, BYTE*)>(g_img + kMaterialsOut)(nullptr, g_sg_stream);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
    return true;
}
static int SmNamed(int number) {
    int n = 0;
    for (size_t i = 0; i + 4 <= g_sg_n; ++i) n += Rd<int>(g_sg_file, i) == number;
    return n;
}
static void MaterialsRehearsal(BYTE* img) {
    SaveMaterials& s = g_materials;
    const bool installed = MaterialsReady() && s.writer.written && s.info.written;
    CloseMaterials();
    bool off = img[kMaterialsOut] == 0x48 && img[kBuildInfo] == 0x89;
    NearPage page;
    off = off && page.Allocate(img, 0x10000000);
    for (uint32_t at : {kMaterialsOut, kBuildInfo + 4, 0xB624D8u, 0xB624DDu, 0xB62574u, 0xB6261Au, 0x127D1BAu, 0x1292BD9u, 0x11847CDu, 0x1F29661u, 0x1F29670u, 0x1F6858Fu}) {
        DWORD old;
        VirtualProtect(img + at, 1, PAGE_EXECUTE_READWRITE, &old), img[at] ^= 1;
        PrepareMaterials(page), off = off && !MaterialsReady();
        img[at] ^= 1, VirtualProtect(img + at, 1, old, &old);
    }
    page.used = NearPage::kSize - 64, PrepareMaterials(page), off = off && !s.on;
    page.used = 0, PrepareMaterials(page), page.Seal();
    Check(installed && off && s.on, "raw materials: the two hooks go in and out; one byte that differs or no room, and there are none");

    SgIn();
    BYTE scratch_was[0x14];
    memcpy(scratch_was, g_sg_thread.block + 0x19F4, sizeof(scratch_was));
    void* const system_was = Rd<void*>(img, 0x623E528);
    SetGlobal(0x623E528, g_sm_system);
    static BYTE plain[0x10000];
    SgMake(false);
    const bool places = SmKnow();
    SmRecords({kSgMine, kSmNowhere, kSgMine2});
    const bool ran = SmSave() && g_sg_n > 0x8000 && g_sg_n < sizeof(plain) && SmNamed(kSgMine) == 1 && SmNamed(kSgMine2) == 1 && !SmNamed(kSmNowhere);
    const size_t length = g_sg_n;
    if (length < sizeof(plain)) memcpy(plain, g_sg_file, length);
    SgMake(true);
    const bool places2 = SmKnow();
    SmRecords({kSgHis, kSgMine, kSmNowhere, kSgHis2, kSgMine2});
    const bool hole = SmSave() && SmNamed(kSgHis) == 1 && SmNamed(kSgHis2) == 1;
    Check(places && places2 && ran && hole, "raw materials: the game's own writer runs here, and without the mod it keeps the materials of his buildings under their numbers");
    OpenMaterials();
    g_sm_ask = true, g_sm_other = nullptr;
    g_sg_at = [](int) {
        if (!g_sm_ask) return;
        g_sm_ask = false;
        const HANDLE t = CreateThread(nullptr, 0, [](void*) -> DWORD { return g_sm_other = SmInfo(kSgHis), 0; }, nullptr, 0, nullptr);
        if (t) WaitForSingleObject(t, INFINITE), CloseHandle(t);
    };
    const bool clean = SmSave() && g_sg_n == length && !memcmp(plain, g_sg_file, length) && s.left_out == 2 && !s.leaks && !s.thread;
    g_sg_at = nullptr;
    if (!clean) printf("  raw materials: %zu and %zu bytes, his named %d %d, left out %ld, leaks %ld\n", length, g_sg_n, SmNamed(kSgHis), SmNamed(kSgHis2), s.left_out, s.leaks);
    Check(clean, "raw materials: with it the game writes, byte for byte, what it writes in a world without his buildings");
    Check(g_sm_other == g_sm_info[2] && SmInfo(kSgHis) == g_sm_info[2] && Rd<int>(g_sm_system, 0x38) == 5, "raw materials: any other thread, and this one afterwards, still gets his building; the game's list is untouched");
    GuardToo(kSgMine);
    const bool own = SmSave() && SmNamed(kSgMine) == 1 && !SmNamed(kSgHis);
    const LONG calls = s.calls;
    SgMake(false), SmKnow(), SmRecords({kSgMine, kSmNowhere, kSgMine2});
    const bool untouched = SmSave() && s.calls == calls && g_sg_n == length && !memcmp(plain, g_sg_file, length);
    Check(own && untouched, "raw materials: a building of my own is kept whatever number was told; with none of his it does nothing at all");
    SgMake(true), SmKnow(), SmRecords({kSgHis, kSgMine});
    g_sg_at = [](int n) { if (n == 1) RaiseException(0xE0000001, 0, 0, nullptr); };
    const bool broke = !SmSave() && !s.thread;
    g_sg_at = nullptr;
    const bool again = SmSave() && !SmNamed(kSgHis) && !s.leaks;
    g_guard.no_room = 1;
    const bool roomless = SmSave() && s.leaks == 1;
    g_guard.no_room = 0, g_sg_breaks = kSgHis;
    const bool went_on = SmSave() && s.dead && !MaterialsReady() && s.leaks == 1 && SmNamed(kSgMine) == 1;
    g_sg_breaks = 0, s.leaks = 0;
    const bool said = SmSave() && s.leaks == 1 && !g_guard.leaks;
    Check(broke && again && roomless && went_on && said, "raw materials: the writer breaks off and the next one goes well; no room, or a fault of its own, counts as not left out");
    s.dead = 0, s.leaks = 0, g_guard.numbers = 0, g_guard.manager = nullptr;
    SgMake(false), CloseGuard();
    static BYTE* const file = static_cast<BYTE*>(malloc(0x1000000));
    const bool bare = SgSave();
    const size_t bytes = g_sg_n;
    memcpy(file, g_sg_file, bytes);
    g_guard.on = true, OpenGuard(), SgMake(false);
    const bool same = bare && SgSave() && g_sg_n == bytes && !memcmp(file, g_sg_file, bytes) && bytes > 0x100000;
    CloseGuard(), g_guard.on = true;
    Check(same, "saves: with nothing of his in the world the guard changes no byte of what the game writes");
    SetGlobal(0x623E528, system_was), memcpy(g_sg_thread.block + 0x19F4, scratch_was, sizeof(scratch_was)), SgOut();
    g_guard.numbers = 0, g_guard.manager = nullptr, g_guard.leaks = g_guard.calls = 0, s.calls = 0, s.left_out = 0;
}

static uint64_t g_gt_args[10];
static int g_gt_queued, g_gt_started, g_gt_told;
static uint64_t GtQueue(void* a, uint8_t b, uint8_t c, int d, uint64_t e, uint64_t f, uint64_t g, uint64_t h, uint64_t i, uint64_t j) {
    const uint64_t all[10] = {reinterpret_cast<uint64_t>(a), b, c, static_cast<uint64_t>(d), e, f, g, h, i, j};
    memcpy(g_gt_args, all, sizeof(all)), ++g_gt_queued;
    if (a != g_ls_holder + 0x298) return 0x1234567890;
    const int state = 1, count = 1;
    memcpy(g_ls_job + 0x10, &state, 4), g_ls_job[0x154] = 0, memcpy(g_ls_holder + 0x340, &count, 4);
    return 0x1234567890;
}
static void GtStart(BYTE*, BYTE*) { ++g_gt_started; }
static void GtTold(BYTE*, int) { ++g_gt_told; }
static void* GtNone(BYTE*, const BYTE*) { return nullptr; }
static void* GtPart(BYTE*, const BYTE* type) { return type == g_img + kTypePlaceKept ? g_ls_menu : nullptr; }
static bool GtAsks(int type, int mode = 0, int kind = 1) {
    alignas(16) SaveRequest r = {};
    Put(g_ls_m, 0x230, 0), Put(g_ls_m, 0x238, 0);
    r.kind = static_cast<BYTE>(kind), r.who = 5, r.type = static_cast<BYTE>(type), r.slot = type == 0x10 ? 0 : 0xFF, r.one = 1, r.three = 3 | static_cast<uint32_t>(mode) << 8;
    reinterpret_cast<void (*)(BYTE*, SaveRequest*)>(g_img + kSaveAsk)(g_ls_m, &r);
    return SaveWaits();
}
static bool GtLast() {
    alignas(8) static BYTE worker[0x80];
    memset(worker, 0, sizeof(worker)), worker[0x48] = 2;
    const int two = 2, was = g_gt_started;
    Put(g_ls_holder, 0x298 + 0xB8, reinterpret_cast<uint64_t>(worker)), memcpy(g_ls_holder + 0x298 + 0xC0, &two, 4);
    reinterpret_cast<void (*)(BYTE*)>(g_img + 0x6BD150)(g_ls_holder + 0x298);
    return g_gt_started == was + 1 && !g_ls_job[0x154];
}
static void GtJobEnds(int how) {
    const int none = 0;
    memcpy(g_ls_holder + 0x340, &none, 4), g_ls_holder[0x42B] = static_cast<BYTE>(how);
}
static void GtJobAt(int state) { memcpy(g_ls_job + 0x10, &state, 4); }
static void GtFresh() {
    LsFresh();
    Put(g_ls_gs, 0x160, 0), Put(g_ls_gs, 0x168, 0);
    g_builds.his[0] = {}, g_ls_numbers[0] = 0, g_ls_job[0x154] = 0, g_guard.still_marked = 0;
    g_gate = {}, g_lan = {}, g_pair.open = false, g_pair.file = PairFile::Menu, g_pair.seen = LineState::Calling, g_two_pcs = true, g_echo.off = 0, g_save_hold = 0;
    g_seats.on = false, g_seats.truck = nullptr, g_his_rides.stand[0].state = static_cast<decltype(g_his_rides.stand[0].state)>(0);
    g_rope.phase = g_rope.again = 0, g_lead.many = 0, g_left_behind = 0, g_lift.phase = LiftPhase::Done;
    g_gt_queued = g_gt_started = g_gt_told = 0, g_event_count = g_event_left_out = 0;
}
static BYTE* g_gt_sam = nullptr;
alignas(16) static BYTE g_gt_buildings[0x900];
static void* g_gt_rides = nullptr;
static void* g_gt_cargo = nullptr;
static void GtSteps(double seconds) {
    SetGlobal(kCargo, g_gt_cargo), SetGlobal(0x623FA20, g_gt_rides);
    GateStep(true, g_gt_sam), LsSeconds(seconds), GateStep(true, g_gt_sam);
    SetGlobal(kCargo, nullptr), SetGlobal(0x623FA20, nullptr);
}
static void GtTogether() {
    GtFresh();
    g_lan.wants = PairRole::Host, g_lan.made = g_lan.ours = true, g_pair.open = true, g_pair.file = PairFile::Good, g_pair.seen = LineState::Open;
    GtSteps(kJoinCalm + 1), g_gate.copied = true;
}
static bool GtPasses(int type, int mode = 0) {
    const int queued = g_gt_queued;
    if (!GtAsks(type, mode)) return false;
    LsGame();
    const bool all = g_gt_queued == queued + 1 && static_cast<int>(g_gt_args[1]) == type && GtLast();
    GtJobEnds(all ? 1 : 0);
    return all && !SaveWaits();
}

static void SavingRehearsal();
static void SaveGateRehearsal(BYTE* img) {
    MaterialsRehearsal(img);
    struct Kept { uint32_t at; BYTE was[14]; } kept[] = {{0xB63DB0, {}}, {0xB68410, {}}, {0xCE430, {}}, {0x6C04C0, {}}, {kBuildFind, {}}, {kFindComponent, {}}};
    for (Kept& k : kept) memcpy(k.was, img + k.at, 14);
    static BYTE *clock = static_cast<BYTE*>(calloc(1, 0x84B000)), list[0x20], chain[0x100], chain2[0x100], chain3[0x100], times[0x100];
    const float dt = 0.02f;
    memcpy(times + 0x78, &dt, 4);
    Put(chain, 0x38, reinterpret_cast<uint64_t>(chain2)), Put(chain2, 0, reinterpret_cast<uint64_t>(chain3));
    const struct { uint32_t at; const void* mine; } globals[] = {{kGameState, g_ls_gs}, {kSaveHolder, g_ls_holder}, {kSaveManager, g_ls_m}, {kBuildings, g_gt_buildings}, {0x623FBC8, clock}, {0x623EB80, list}, {0x623EB50, chain},
                                                                 {0x623E6A0, times}, {0x2C16B68, reinterpret_cast<const void*>(&memset)}, {0x2C16B50, reinterpret_cast<const void*>(&memcpy)}, {kCargo, nullptr}};
    void* global_was[11];
    for (int i = 0; i < 11; ++i) global_was[i] = Rd<void*>(img, globals[i].at), SetGlobal(globals[i].at, globals[i].mine);
    StandIn(0xB63DB0, reinterpret_cast<const void*>(&LsNothing)), StandIn(0xB68410, reinterpret_cast<const void*>(&LsNothing)), StandIn(0xCE430, reinterpret_cast<const void*>(&GtStart));
    StandIn(0x6C04C0, reinterpret_cast<const void*>(&GtTold)), StandIn(kBuildFind, reinterpret_cast<const void*>(&LsFind)), StandIn(kFindComponent, reinterpret_cast<const void*>(&GtNone));
    void* const queue_was = g_echo.save_queue.call_original;
    g_echo.save_queue.call_original = reinterpret_cast<decltype(g_echo.save_queue.call_original)>(&GtQueue);
    void* const writer_was = g_guard.writer.call_original;
    g_guard.writer.call_original = reinterpret_cast<void*>(&LsWriter);
    static PairGlue pair_was;
    static Builds builds_was;
    static LanPick lan_was;
    pair_was = g_pair, builds_was = g_builds, lan_was = g_lan;
    const bool seats_on = g_seats.on, rides_kept = g_rides.saved.written;
    static BYTE sg_truck[0x500];
    const auto ride_state = g_his_rides.stand[0].state;
    BYTE* const entity_was = g_body.entity;
    const bool body_leaving = g_body.leaving, two_was = g_two_pcs, title_was = g_echo.on_title, on_was = g_guard.on, owners_was = g_owners.on;
    const LONG off_was = g_echo.off, owners_dead = g_owners.dead, owners_hook = g_owners.hook_dead, many_was = g_lead.many;
    const LONG64 ahead_was = g_time_ahead;
    const int left_was = g_left_behind, rope_was[2] = {g_rope.phase, g_rope.again};
    const LiftPhase lift_was = g_lift.phase;
    const bool lift_on = g_lift_on;
    volatile LONG* const broken[] = {&g_builds.dead, &g_standing_dead, &g_wears.dead, &g_wears.hook_dead, &g_roads.dead, &g_same.dead, &g_same.late_dead, &g_happens.dead, &g_harm.dead, &g_puppets.dead, &g_lead.dead, &g_rope.dead, &g_lift_dead};
    LONG broken_was[13];
    for (int i = 0; i < 13; ++i) broken_was[i] = *broken[i], *broken[i] = 0;
    g_guard.on = true, g_guard.dead = 0, g_materials.dead = 0, g_owners.on = true, g_owners.dead = g_owners.hook_dead = 0, g_lift_on = true;
    alignas(8) static BYTE sam[0x200];
    g_gt_sam = sam;
    static BYTE config[0x400], kind[0x40], settings[0x600];
    const float low[3] = {-2, -2, 0}, high[3] = {2, 2, 5}, straight[9] = {1, 0, 0, 0, 1, 0, 0, 0, 1};
    memcpy(settings + 0x550, low, 12), memcpy(settings + 0x560, high, 12), Put(kind, 0x30, reinterpret_cast<uint64_t>(settings));
    for (int i = 0x20; i < 0x400; i += 8) Put(config, i, reinterpret_cast<uint64_t>(kind));
    Put(g_gt_buildings, 0x28, reinterpret_cast<uint64_t>(config));
    BYTE* const o = g_ls_build[0];
    PutD(o, 0x130, 100), PutD(o, 0x138, 200), PutD(o, 0x140, 30), memcpy(o + 0x148, straight, 36);

    g_saves_alone = g_saves_together = false;
    const int types[] = {1, 2, 4, 8, 0x10, 0x40};
    Check(kSavesAlone && kSavesTogether, "saves: both openings are on in this build");
    int refused = 0;
    for (int way = 0; way < 2; ++way) {
        way ? GtTogether() : GtFresh();
        for (int type : types) refused += !GtPasses(type, type == 0x10 ? 4 : 0) && !g_gt_queued && !SaveWaits();
    }
    GtFresh();
    uint64_t mask = 0;
    alignas(8) const uint64_t options[5] = {0, 0, 0, 0, 0};
    reinterpret_cast<uint64_t* (*)(void*, uint64_t*, const void*)>(img + kUnsaveMask)(g_ls_m, &mask, options);
    const LONG64 blocked = g_echo.s.saves_blocked;
    reinterpret_cast<uint64_t (*)(void*, uint8_t, uint8_t, int)>(img + kSaveQueue)(nullptr, 4, 0, 0);
    Check(refused == 12 && (mask & kCancelSavingBySystem) && g_echo.s.saves_blocked == blocked + 1 && !g_gt_queued, "saves: with both off no save of any kind passes, alone or together, as in every build before");

    g_saves_alone = true;
    GtFresh();
    int passed = 0;
    for (int type : types) GtSteps(30), passed += GtPasses(type, type == 0x10 ? 4 : 0);
    if (passed != 6) printf("  saves: alone %d of 6 kinds passed\n", passed);
    Check(passed == 6 && g_gate.alone == 6 && !g_gate.together, "saves: alone every kind of save passes: his own Save, quick save, autosave, checkpoint, before a fight");
    const uint64_t given[10] = {reinterpret_cast<uint64_t>(sam), 0x40, 7, 0x7FFFFFFF, 0x1111222233334444, 0x2222333344445555, 0x3333444455556666, 0x4444555566667777, 0x5555666677778888, 0x6666777788889999};
    const uint64_t back = reinterpret_cast<uint64_t (*)(void*, uint8_t, uint8_t, int, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t)>(img + kSaveQueue)(sam, 0x40, 7, 0x7FFFFFFF, given[4], given[5], given[6], given[7], given[8], given[9]);
    bool answers = back == 0x1234567890 && !memcmp(given, g_gt_args, sizeof(given));
    int reasons = 0;
    for (int bit = 0; bit < 64; ++bit) {
        Put(g_ls_gs, 0x160, 1ull << bit);
        uint64_t with = 0, without = 0;
        reinterpret_cast<uint64_t* (*)(void*, uint64_t*, const void*)>(img + kUnsaveMask)(g_ls_m, &with, options);
        reinterpret_cast<uint64_t* (*)(void*, uint64_t*, const void*)>(g_echo.unsave_mask.call_original)(g_ls_m, &without, options);
        answers = answers && with == without, reasons += with != 0;
    }
    if (!answers || reasons <= 20) printf("  saves: alone: ten numbers %d, answer %llX, own answers %d, with a reason %d\n", !memcmp(given, g_gt_args, sizeof(given)), static_cast<unsigned long long>(back), answers, reasons);
    Check(answers && reasons > 20, "saves: alone the queue gets all ten numbers of the game and gives its answer back, and the reasons against a save are the game's own in every state");
    GtFresh(), Put(g_ls_gs, 0x160, 1ull << 10);
    const bool rules = !GtPasses(4) && !g_gt_queued;
    Check(rules, "saves: alone, where the game itself does not save, it still does not");

    struct Case { const char* name; void (*set)(); };
    static BYTE body[0x400];
    const Case shut[] = {
        {"Host was chosen", [] { g_lan.wants = PairRole::Host; }}, {"Join was chosen", [] { g_lan.wants = PairRole::Join; }}, {"coop.txt names another PC", [] { g_pair.file = PairFile::Good; }}, {"the line is up", [] { g_pair.open = true; }},
        {"the other Sam is there", [] { g_body.entity = body; }}, {"he is on his way out", [] { g_body.leaving = true; }}, {"a building of his", [] { GuardToo(900); }}, {"more buildings than known", [] { g_guard.no_room = 1; }},
        {"his rope", [] { g_rope.phase = 2; }}, {"his rope, after it", [] { g_rope.again = 3; }}, {"people are led", [] { g_lead.many = 1; }}, {"a place of his is kept", [] { g_gate.kept = true; }}, {"something was left behind", [] { g_left_behind = 1; }},
        {"he has been in this world", [] { g_gate.shared = true; }}};
    int closed = 0;
    for (const Case& c : shut) {
        GtFresh(), c.set();
        const bool no = !GtPasses(4) && !g_gt_queued && WhyNotAlone();
        GtFresh();
        const bool yes = GtPasses(4);
        closed += no && yes;
        if (!no || !yes) printf("  saves, alone: %s: closed %d, open without it %d\n", c.name, no, yes);
        g_body.entity = nullptr, g_body.leaving = false;
    }
    Check(closed == static_cast<int>(sizeof(shut) / sizeof(shut[0])), "saves: alone, whatever is of another player closes it, each by itself");

    GtFresh(), GateStep(true, sam);
    const bool first = GtPasses(4);
    g_lan.wants = PairRole::Host, GateStep(true, sam), g_lan.wants = PairRole::Alone;
    const bool same_world = !GtPasses(4) && !GtPasses(1);
    GateStep(false, nullptr);
    const bool loading = !GtPasses(4);
    g_echo.on_title = true, g_body.leaving = true, GateStep(false, nullptr), g_body.leaving = false;
    const bool going = !GtPasses(4);
    GateStep(false, nullptr), g_echo.on_title = false, GateStep(true, sam);
    const bool own_again = GtPasses(4) && GtPasses(1);
    Check(first && same_world && loading && going && own_again, "saves: after a session it stays closed in that world, and until the title is there and everything of his is gone; then the game saves as before");
    GtFresh(), g_two_pcs = false, g_pair.file = PairFile::Alone, GateStep(true, sam);
    const bool before_him = GtPasses(4);
    g_body.entity = body, GateStep(true, sam), g_body.entity = nullptr, GateStep(true, sam);
    Check(before_him && !GtPasses(4), "saves: with the copy of the one-PC test in the world nothing passes, also when it is gone again");

    int stopped = 0;
    for (int type : types) {
        GtFresh(), GtAsks(type, type == 0x10 ? 4 : 0), LsGame();
        const bool on_its_way = g_gt_queued == 1;
        g_lan.wants = PairRole::Host;
        const bool written = GtLast();
        stopped += on_its_way && !written && g_ls_job[0x154] == 1 && !g_gt_started && !SaveWaits() && g_gt_told == 1;
    }
    Check(stopped == 6, "saves: Host is chosen while a save is on its way: the game asks once more before it writes, and drops it, of every kind");

    static char said[256];
    const auto hear = +[](const char* fmt, ...) { va_list a; va_start(a, fmt), _vsnprintf_s(said, _TRUNCATE, fmt, a), va_end(a); };
    GtFresh(), GateStep(true, sam), InterlockedExchange(&g_echo.off, 1);
    TellSwitchedOff(hear);
    const bool goes_on = GtPasses(4) && GtPasses(1) && strstr(said, "the game goes on saving");
    GtTogether(), g_saves_together = true, InterlockedExchange(&g_echo.off, 1);
    TellSwitchedOff(hear);
    const bool stays = !GtPasses(4) && strstr(said, "saving stays blocked");
    g_lan = {}, g_pair.open = false, g_pair.file = PairFile::Menu;
    const bool stays_shut = !GtPasses(4);
    g_echo.off = 0, g_saves_together = false;
    Check(goes_on && stays && stays_shut, "saves: the mod switches itself off after a fault: alone the game goes on saving, in a session it does not, and the log says which");

    g_saves_alone = false, g_saves_together = true;
    GtFresh();
    const bool not_alone = !GtPasses(4);
    g_saves_alone = true, g_saves_together = false, GtTogether();
    Check(not_alone && !GtPasses(4), "saves: each of the two opens only its own");

    g_saves_together = true;
    int good = 0;
    for (int type : types) {
        GtTogether();
        const bool wanted = type == 4 || type == 8 || type == 0x10, got = GtPasses(type, type == 0x10 ? 4 : 0);
        good += got == wanted && !SaveWaits() && (g_gt_queued == 1) == wanted && (g_gate.together == 1) == wanted && !g_gate.alone;
        if (got != wanted || SaveWaits() || (g_gt_queued == 1) != wanted) printf("  saves, together: type %X passed %d, queued %d, a request waits %d\n", type, got, g_gt_queued, SaveWaits());
    }
    Check(good == 6, "saves: together the game's autosave, checkpoint and the one before a fight pass; his own Save and a quick save do not, and no request of theirs stays behind");
    GtTogether();
    reinterpret_cast<uint64_t (*)(void*, uint8_t, uint8_t, int, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t)>(img + kSaveQueue)(g_ls_holder + 0x298, 8, 0xFF, 1, 0, 0, 0, 0, 0, 0);
    const bool past = !g_gt_queued && g_gate.not_asked == 1;
    GtTogether(), GtAsks(4), LsGame(), ++g_save_hold;
    const bool dropped = g_gt_queued == 1 && !GtLast() && g_ls_job[0x154] == 1 && !SaveWaits();
    g_save_hold = 0;
    Check(past && dropped, "saves: together one that comes past the game's save manager does not pass, and one that is on its way is dropped when something closes the gate");
    GtTogether(), g_pair.seen = LineState::Closed, GateStep(true, sam);
    const bool lost = GtPasses(4);
    g_pair.seen = LineState::Open, GateStep(true, sam);
    const bool joins = !GtPasses(4);
    GtSteps(kJoinCalm + 1);
    Check(lost && joins && GtPasses(4), "saves: together it saves also after the line was lost; for a while after it opened it does not");

    const Case wait[] = {
        {"switched off", [] { g_echo.off = 1; }}, {"the gate broke", [] { g_gate.dead = 1; }}, {"never met", [] { g_gate.met = false; }}, {"nobody chosen", [] { g_lan = {}, g_pair.open = false, g_pair.file = PairFile::Menu; }},
        {"an earlier one held him", [] { g_gate.stopped = true; }}, {"a place of his is kept", [] { g_gate.kept = true; }}, {"no save guard", [] { g_guard.on = false; }}, {"the save guard broke", [] { g_guard.dead = 1; }},
        {"no room to know his", [] { g_guard.no_room = 1; }}, {"a mark was left on", [] { g_guard.still_marked = 1; }}, {"no hook at the materials", [] { g_materials.on = false; }}, {"the materials broke", [] { g_materials.dead = 1; }},
        {"no hook at the names", [] { g_owners.on = false; }}, {"the names broke", [] { g_owners.hook_dead = 1; }}, {"the owners broke", [] { g_owners.dead = 1; }}, {"not copied", [] { g_gate.copied = false; }}, {"a part asks to wait", [] { g_save_hold = 1; }},
        {"Disconnect", [] { g_leave.phase = LeavePhase::Clear; }}, {"the guest arrives", [] { g_lift.phase = LiftPhase::Travels; }}, {"the guest is asked", [] { g_lift.phase = LiftPhase::Asked; }}, {"his rope", [] { g_rope.phase = 1; }},
        {"his rope, after it", [] { g_rope.again = 1; }}, {"not looked", [] { g_gate.looked = 0; }}, {"my cargo on his shelf", [] { g_gate.shelf = 1; }}, {"on his building", [] { g_gate.stands = true; }},
        {"cargo of his is here, and nothing keeps it out", [] { g_cargo_gate.count = 1, g_cargo_gate.on = false; }}, {"he has cargo of mine, and the same", [] { g_cargo_gate.parks = 1, g_cargo_gate.on = false; }}, {"cargo of his was in the last one", [] { g_gate.again = Now() + g_echo.freq; }},
        {"my Sam in his truck", [] { g_seats.on = true, g_seats.truck = sg_truck, g_seats.truck_weak.target = sg_truck + 0x20; }}, {"his vehicle stands here and nothing keeps it out", [] { g_his_rides.stand[0].state = static_cast<decltype(g_his_rides.stand[0].state)>(1), g_rides.saved.written = false; }}};
    const bool gate_was = g_cargo_gate.on;
    const auto whole = [&] { g_cargo_gate.count = 0, g_cargo_gate.parks = 0, g_cargo_gate.on = gate_was, g_gate.again = 0, g_echo.off = 0, g_guard.on = g_materials.on = g_owners.on = true, g_guard.dead = g_materials.dead = 0, g_owners.dead = g_owners.hook_dead = 0; };
    closed = 0;
    for (const Case& c : wait) {
        GtTogether();
        const bool yes = GtPasses(4);
        GtTogether(), c.set();
        g_saves_alone = false;
        const bool no = !GtPasses(4) && !g_gt_queued && WhyNotTogether();
        g_saves_alone = true, whole();
        closed += no && yes;
        if (!no || !yes) printf("  saves, together: %s: closed %d, open without it %d\n", c.name, no, yes);
    }
    int broke = 0;
    for (volatile LONG* b : broken) {
        GtTogether(), *b = 1;
        broke += !GtPasses(4);
        *b = 0;
    }
    Check(closed == static_cast<int>(sizeof(wait) / sizeof(wait[0])) && broke == 13, "saves: together everything that must work, and everything that must be quiet, closes it by itself");

    GtTogether();
    StandIn(kFindComponent, reinterpret_cast<const void*>(&GtPart)), g_body.entity = body, GtSteps(3), g_body.entity = nullptr;
    StandIn(kFindComponent, reinterpret_cast<const void*>(&GtNone));
    const bool place = g_gate.kept && !GtPasses(4);
    g_echo.on_title = true, GateStep(false, nullptr), g_echo.on_title = false;
    Check(place && g_gate.kept, "saves: the other Sam has the part that puts his place into a save: none passes any more, also in the next world");
    GtTogether();
    static BYTE pieces[3 * 0x160], cargo[0x40], held[2][0x10], by[2][0x40];
    const int three = 3, his_number = 501;
    const auto named = [](int number) {
        char name[32];
        uint32_t hash = 0;
        sprintf_s(name, "construction_%x", number);
        for (const char* c = name; *c; ++c) hash = _mm_crc32_u8(hash, static_cast<BYTE>(*c));
        return static_cast<int>(hash & 0x7FFFFFFF);
    };
    const int his_name = named(his_number), my_name = named(777);
    memset(pieces, 0, sizeof(pieces)), memcpy(cargo + 0x30, &three, 4), Put(cargo, 0x38, reinterpret_cast<uint64_t>(pieces));
    for (int i = 0; i < 2; ++i) Put(pieces + (i + 1) * 0x160, 0x98, reinterpret_cast<uint64_t>(held[i])), Put(held[i], 8, reinterpret_cast<uint64_t>(by[0])), pieces[(i + 1) * 0x160 + 0x83] = 2;
    memcpy(by[0] + 0x20, &my_name, 4), memcpy(by[1] + 0x20, &his_name, 4), by[1][0x10] = 6;
    int shelves = 0;
    for (int at : {0x258, 0x260}) {
        GtTogether(), Put(o, at, reinterpret_cast<uint64_t>(by[1]));
        g_gt_cargo = cargo, g_ls_numbers[0] = his_number, GuardToo(his_number), GtSteps(3);
        const bool mine_only = !g_gate.shelf && !g_gate.stands && GtPasses(4);
        Put(held[1], 8, reinterpret_cast<uint64_t>(by[1])), GtSteps(3);
        const bool shelf = g_gate.shelf == 1 && g_gate.sort == 6 && !GtPasses(4);
        Put(pieces + 2 * 0x160, 0x98, 0), Put(o, at, 0), GtSteps(3);
        const bool let_go = !g_gate.shelf && GtPasses(4);
        Put(pieces + 2 * 0x160, 0x98, reinterpret_cast<uint64_t>(held[1])), Put(held[1], 8, reinterpret_cast<uint64_t>(by[0]));
        shelves += mine_only && shelf && let_go;
        if (!mine_only || !shelf || !let_go) printf("  saves: shelf at %X: mine %d, his %d, let go %d\n", at, mine_only, shelf, let_go);
    }
    Check(shelves == 2, "saves: together it waits while a building of his carries cargo of mine; my own may carry it");
    static BYTE rides[0x7A00], truck[2][0x500];
    const int two_rides = 2;
    memcpy(rides + 0x7950, &two_rides, 4), Put(rides, 0xD0, reinterpret_cast<uint64_t>(truck[0])), Put(rides, 0x1E0, reinterpret_cast<uint64_t>(truck[1]));
    const auto ride_to = [&](double x, int whose) { PutD(truck[1], 0xE8, x), PutD(truck[1], 0xF0, 199), PutD(truck[1], 0xF8, 35.1), memcpy(truck[1] + 0x498, &whose, 4); };
    GtTogether(), g_gt_cargo = nullptr, g_gt_rides = rides, g_ls_numbers[0] = his_number, GuardToo(his_number), ride_to(110, 0), GtSteps(3);
    const bool parked_beside = GtPasses(4);
    ride_to(101, 0), GtSteps(3);
    const bool parked_on = !GtPasses(4);
    ride_to(101, 4), GtSteps(3);
    const bool not_saved_anyway = GtPasses(4);
    g_gt_rides = nullptr;
    GtTogether(), g_gt_cargo = cargo, g_ls_numbers[0] = his_number, GuardToo(his_number), Put(pieces, 0x98, 0), PutD(pieces, 0x40, 101), PutD(pieces, 0x48, 199), PutD(pieces, 0x50, 35.1), pieces[0x83] = 1, GtSteps(3);
    const bool lies_on = !GtPasses(4);
    pieces[0x83] = 3, GtSteps(3);
    const bool not_there = GtPasses(4);
    pieces[0x83] = 1, PutD(pieces, 0x40, 110), GtSteps(3);
    const bool lies_beside = GtPasses(4);
    pieces[0x83] = 0;
    if (!parked_beside || !parked_on || !not_saved_anyway || !lies_on || !not_there || !lies_beside) printf("  saves: truck %d %d %d, cargo %d %d %d\n", parked_beside, parked_on, not_saved_anyway, lies_on, not_there, lies_beside);
    Check(parked_beside && parked_on && not_saved_anyway, "saves: together it waits while a vehicle of mine stands on a building of his");
    Check(lies_on && not_there && lies_beside, "saves: together it waits while cargo of mine lies on a building of his");
    GtTogether(), g_gt_cargo = cargo, g_ls_numbers[0] = his_number, GuardToo(his_number);
    PutD(sam, 0xE8, 101), PutD(sam, 0xF0, 199), PutD(sam, 0xF8, 35.1), GtSteps(3);
    const bool on_it = g_gate.stands && !GtPasses(4);
    PutD(sam, 0xE8, 110), GtSteps(3);
    const bool beside = !g_gate.stands && GtPasses(4);
    PutD(sam, 0xE8, 101), o[0x30] = 1, GtSteps(3);
    const bool on_mine = !g_gate.stands;
    o[0x30] = 2;
    memset(sam, 0, sizeof(sam)), g_gt_cargo = nullptr;
    Check(on_it && beside && on_mine, "saves: together it waits while my Sam stands on a building of his, not on one of mine");
    GtTogether(), g_ls_numbers[0] = his_number, GuardToo(his_number), PutD(sam, 0xE8, 110), PutD(sam, 0xF0, 199), PutD(sam, 0xF8, 35.1), GtSteps(3);
    GtAsks(4), PutD(sam, 0xE8, 101), GateStep(true, sam), LsGame();
    const bool not_queued = !g_gt_queued && !SaveWaits();
    GtTogether(), g_ls_numbers[0] = his_number, GuardToo(his_number), PutD(sam, 0xE8, 110), GtSteps(3);
    GtAsks(4), LsGame(), PutD(sam, 0xE8, 101), GateStep(true, sam);
    const bool in_time = not_queued && g_gt_queued == 1 && !GtLast() && !SaveWaits();
    GtTogether(), g_ls_numbers[0] = his_number, GuardToo(his_number), PutD(sam, 0xE8, 110), GtSteps(3);
    GtAsks(4), PutD(sam, 0xE8, 101), LsGame();
    const bool too_fast = GtLast();
    BuildWriterHook(nullptr, nullptr), GtJobAt(3), GateStep(true, sam);
    const bool thrown_away = too_fast && Rd<int>(g_ls_job, 0x10) == 2 && g_ls_job[0x154] == 1 && g_gate.thrown == 1 && !g_gate.stopped;
    GtJobAt(4), GateStep(true, sam), GtJobEnds(1), GateStep(true, sam);
    const bool not_one = !g_gate.written && g_gate.failed == 1;
    PutD(sam, 0xE8, 110), GtSteps(30);
    const bool then_passes = GtPasses(4);
    memset(sam, 0, sizeof(sam));
    if (!in_time || !thrown_away || !not_one || !then_passes) printf("  saves: the look: in time %d, too fast %d, thrown away %d, not a save %d, then %d\n", in_time, too_fast, thrown_away, not_one, then_passes);
    Check(in_time, "saves: together he steps onto a building of his while a save is on its way: the game's next question says no");
    Check(thrown_away && then_passes, "saves: together he does so within the one frame in which it is put together: it is thrown away, and the next one passes");
    Check(not_one, "saves: together one that was thrown away never counts as a save");
    GtTogether(), g_ls_numbers[0] = his_number, GuardToo(his_number), g_gt_cargo = reinterpret_cast<void*>(0x10), GtSteps(3), g_gt_cargo = nullptr;
    Check(g_gate.dead && !GtPasses(4), "saves: a fault while it looks closes it together");

    GtTogether(), g_builds.his[0].number_here = 501, g_ls_numbers[0] = 501, GuardToo(501), GtSteps(3);
    GtAsks(4), LsGame(), GateStep(true, sam);
    BuildWriterHook(nullptr, nullptr);
    const bool marked = g_ls_marks_at_write[0] == 1 && !g_ls_build[0][0x3CC];
    GtJobAt(3), GateStep(true, sam), GtJobAt(6), GateStep(true, sam), GtJobEnds(1), GateStep(true, sam);
    const bool wrote = marked && g_gate.written == 1 && !g_gate.failed && !g_gate.stopped && g_gate.runs == SaveWay::Shut;
    GtSteps(30), GtAsks(4), LsGame(), GateStep(true, sam), g_guard.no_room = 1, BuildWriterHook(nullptr, nullptr), g_guard.no_room = 0;
    GtJobAt(3), GateStep(true, sam);
    const bool thrown = Rd<int>(g_ls_job, 0x10) == 2 && g_ls_job[0x154] == 1 && g_gate.stopped && g_gate.thrown == 1;
    GtJobEnds(1), GateStep(true, sam);
    const bool not_said = g_gate.written == 1 && g_gate.failed == 1;
    GtSteps(30);
    Check(wrote, "saves: together a save goes through with his buildings marked only while they are written, and the log knows that it was written");
    Check(thrown && not_said && !GtPasses(4), "saves: together something of his that could not be left out: the save is thrown away before the disk, and none passes any more");
    GtTogether(), GtAsks(4), LsGame(), GtJobAt(6), GateStep(true, sam), GtJobEnds(1), GateStep(true, sam);
    const bool passed_by = g_gate.stopped;
    GtFresh(), GtAsks(4), LsGame(), GtJobAt(6), GateStep(true, sam), GtJobEnds(2), GateStep(true, sam);
    const bool full_disk = g_gate.failed == 1 && !g_gate.written && !g_gate.stopped;
    LsSeconds(30), GtAsks(4), LsGame(), GtJobAt(6), GateStep(true, sam), GtJobEnds(1), GateStep(true, sam);
    Check(passed_by && full_disk && g_gate.written == 1, "saves: written past the guard closes it; a disk that is full is not taken for a save, and the next one is");
    PutD(g_ls_build[1], 0x130, 500);
    GtTogether(), g_builds.his[1].number_here = 502, GuardToo(502), GtSteps(3);
    const bool arriving = !GtPasses(4);
    g_ls_numbers[1] = 502, GtSteps(3);
    const bool arrived = GtPasses(4);
    Check(arriving && arrived, "saves: together it waits while a building of his is on its way into my world");
    void* const writes = g_guard.writer.call_original;
    const auto comes_in = [&] {
        g_ls_numbers[1] = 0, g_guard.writer.call_original = reinterpret_cast<void*>(+[](void*, BYTE*) { GuardToo(502), g_ls_numbers[1] = 502; });
        const bool on_its_way = GtAsks(4);
        if (on_its_way) LsGame(), GateStep(true, sam), BuildWriterHook(nullptr, nullptr), GtJobAt(3), GateStep(true, sam);
        const bool dropped_it = on_its_way && Rd<int>(g_ls_job, 0x10) == 2 && g_ls_job[0x154] == 1;
        GtJobEnds(1), GateStep(true, sam), g_guard.writer.call_original = writes;
        if (SaveWaits()) reinterpret_cast<void (*)(BYTE*)>(g_img + kSaveForget)(g_ls_m + 0x100);
        GtSteps(30);
        return dropped_it;
    };
    GtTogether();
    const bool once = comes_in() && !g_gate.stopped && GtPasses(4);
    GtTogether();
    const bool three_times = comes_in() && comes_in() && comes_in() && g_gate.stopped && !GtPasses(4);
    if (!once || !three_times) printf("  saves: a building that comes in: once %d, three times %d\n", once, three_times);
    Check(once && three_times, "saves: together a building of his comes in while the game writes: that save is thrown away and the next one passes; three in a row, and none does");
    GtTogether(), GtAsks(4), LsGame(), GateStep(true, sam), BuildWriterHook(nullptr, nullptr), g_materials.leaks = 1, GtJobAt(3), GateStep(true, sam);
    const bool named_him = Rd<int>(g_ls_job, 0x10) == 2 && g_ls_job[0x154] == 1 && g_gate.stopped && g_gate.thrown == 1;
    GtJobEnds(1), GateStep(true, sam), g_materials.leaks = 0;
    Check(named_him && !g_gate.written, "saves: together a record of raw materials of his that could not be left out: the save is thrown away before the disk");
    GtTogether(), g_saves_together = false, g_saves_alone = false, g_leave.open = true;
    const bool leaves = GtPasses(4);
    g_leave = {};
    Check(leaves && !g_gate.together && !g_gate.alone, "saves: the save on Disconnect does not need the gate");

    SavingRehearsal();
    g_saves_alone = kSavesAlone, g_saves_together = kSavesTogether;
    g_seats.on = seats_on, g_seats.truck = nullptr, g_his_rides.stand[0].state = ride_state, g_rides.saved.written = rides_kept;
    for (int i = 0; i < 13; ++i) *broken[i] = broken_was[i];
    for (const Kept& k : kept) PutBack(img + k.at, k.was, 14);
    for (int i = 0; i < 11; ++i) SetGlobal(globals[i].at, global_was[i]);
    g_echo.save_queue.call_original = queue_was, g_guard.writer.call_original = writer_was;
    g_pair = pair_was, g_builds = builds_was, g_lan = lan_was, g_leave = {}, g_gate = {}, g_save_hold = 0;
    g_body.entity = entity_was, g_body.leaving = body_leaving, g_two_pcs = two_was, g_echo.on_title = title_was, g_guard.on = on_was, g_owners.on = owners_was;
    g_owners.dead = owners_dead, g_owners.hook_dead = owners_hook, g_lead.many = many_was, g_echo.off = off_was, g_time_ahead = ahead_was, g_left_behind = left_was;
    g_rope.phase = rope_was[0], g_rope.again = rope_was[1], g_lift.phase = lift_was, g_lift_on = lift_on;
    g_guard.numbers = 0, g_guard.manager = nullptr, g_guard.dead = g_guard.leaks = g_guard.calls = g_guard.no_room = 0, g_guard.still_marked = 0, g_materials.dead = 0;
    g_event_count = 0, InterlockedExchange(&g_event_left_out, 0), free(clock);
}
