#pragma once

static BYTE g_w_sam[0x5800], g_w_him[0x1000], g_w_part[2][8][0x80], g_w_recipe[8][0xC0], g_w_curve[0x40];
static BYTE* g_w_list[2][8];
static int g_w_added = 0, g_w_let_go = 0;
static char g_w_told[200];
static uint32_t WearType(int i) { return i == 0 ? kTypeGrass : i == 1 ? kTypeSoftShadow : i == 2 ? kTypeStencil : 0x4200000u + i; }
static void* WearFind(BYTE* at, const BYTE* type) {
    const int who = at == g_w_him + 0xA0;
    for (int i = 0; i < Rd<int>(at, 0); ++i)
        if (Rd<uint64_t>(g_w_list[who][i], 0x70) == static_cast<uint64_t>(type - g_img)) return g_w_list[who][i];
    return nullptr;
}
static void WearGive(int who, int kind, BYTE* recipe) {
    BYTE* e = who ? g_w_him : g_w_sam;
    const int n = Rd<int>(e, 0xA0), more = n + 1;
    BYTE* part = g_w_part[who][n];
    Put(part, 0, U(g_img + 0x3100000 + kind * 0x100)), Put(part, 0x30, U(recipe)), Put(part, 0x70, WearType(kind));
    g_w_list[who][n] = part, memcpy(e + 0xA0, &more, 4), Put(e, 0xA8, U(g_w_list[who]));
}
static BYTE* g_w_bent = nullptr;
static void WearAdd(BYTE* e, BYTE* recipe) {
    int kind = -1;
    for (int i = 0; i < 8; ++i)
        if (recipe == g_w_recipe[i]) kind = i;
    if (recipe == g_wear.grass) kind = 0;
    if (recipe == g_wear.ride_grass) return void((g_w_bent = e, Put(e, 0xA0, 0)));
    g_w_added += e == g_w_him && kind >= 0 && kind < 3 ? 1 : 1000;
    if (recipe == g_w_recipe[0]) g_w_added += 1000;
    if (kind >= 0) WearGive(1, kind, recipe);
}
static float WearCurve(const BYTE* curve, float speed) { return curve == g_w_curve + 0x20 ? 0.5f + speed * 0.1f : -1; }
static void WearLetGo(BYTE* r) { ++g_w_let_go, InterlockedDecrement(reinterpret_cast<volatile LONG*>(r + 8)); }

static void WearRehearsal() {
    static BYTE mine[0x2EB0], his[0x2EB0], table[8];
    BYTE* const entity = g_body.entity;
    alignas(16) BYTE spot[0x40];
    memcpy(spot, g_body.spot, 0x40);
    g_body.entity = g_w_him;
    Put(g_w_sam, 0x5720, U(mine)), Put(g_w_him, 0x7D0, U(his));
    for (BYTE* mc : {mine, his}) Put(mc, 0, U(g_img + kModelControlVtable)), Put(mc, 0x2E18, U(table)), mc[0x50] = 5;
    for (int i = 0; i < 6; ++i) {
        const float tan = 0.1f * (i + 1);
        memcpy(mine + 0x2E40 + i * 4, &tan, 4);
    }
    const float worn = 0.4f, hot = 37.5f, sweat = 0.8f, broken = NAN;
    memcpy(mine + 0x2E60, &worn, 4), memcpy(mine + 0x2E90, &hot, 4), memcpy(mine + 0x2E94, &sweat, 4);
    mine[0x2E8D] = 1, mine[0x2E8A] = 1;
    mine[0x2E58] = mine[0x2E88] = mine[0x2E8C] = 1, memset(mine + 0x2E74, 0x77, 20);
    Wanted(g_w_sam), KeepWear();
    Check(!memcmp(his + 0x2E40, mine + 0x2E40, 24) && Rd<float>(his, 0x2E60) == worn && Rd<float>(his, 0x2E90) == hot && Rd<float>(his, 0x2E94) == sweat && his[0x2E8D] == 1 && his[0x2E8A] == 1,
          "weather: worn suit, tan and sweat go from Sam to him");
    Check(!his[0x2E58] && !his[0x2E88] && !his[0x2E8C] && !Rd<uint64_t>(his, 0x2E74) && !Rd<uint64_t>(his, 0x2E7C), "weather: what each body sets up for itself stays untouched");
    const int values = g_wear.values;
    Wanted(g_w_sam), KeepWear();
    Check(g_wear.values == values, "weather: nothing is written twice");
    memcpy(mine + 0x2E60, &broken, 4), mine[0x2E8D] = 9, Wanted(g_w_sam), KeepWear();
    Check(Rd<float>(his, 0x2E60) == worn && his[0x2E8D] == 1, "weather: nonsense is not copied");
    memcpy(mine + 0x2E60, &worn, 4), mine[0x2E8D] = 0, his[0x50] = 2, Wanted(g_w_sam), KeepWear();
    Check(his[0x2E8D] == 1, "weather: not while the two wear different things");
    his[0x50] = 5;

    StandIn(kFindComponent, reinterpret_cast<const void*>(&WearFind)), StandIn(kAddPart, reinterpret_cast<const void*>(&WearAdd));
    StandIn(kReadCurve, reinterpret_cast<const void*>(&WearCurve)), StandIn(kRelease, reinterpret_cast<const void*>(&WearLetGo));
    const float wide = 0.3f;
    const int one = 1;
    for (int i = 0; i < 8; ++i) memcpy(g_w_recipe[i] + 8, &one, 4);
    g_w_recipe[0][0x20] = 1, memcpy(g_w_recipe[0] + 0xA0, &wide, 4), Put(g_w_recipe[0], 0xA8, U(g_w_curve));
    for (int i = 0; i < 5; ++i) WearGive(0, i, g_w_recipe[i]);
    WearGive(1, 1, g_w_recipe[1]);
    const LONG written = g_events_written;
    PlayWear(g_w_sam, false);
    Check(!g_w_added, "weather: before he is dressed nothing is added");
    PlayWear(g_w_sam, true);
    Check(g_w_added == 2 && Rd<int>(g_w_him, 0xA0) == 3, "weather: he gets the parts he lacks, and none twice");
    bool named = false;
    for (LONG i = written; i < g_events_written; ++i) named = named || strstr(g_events[i % kEvents], "parts only I have: 3100000 3100200 3100300 3100400");
    Check(named, "weather: the log names every part that only I have");
    Check(Rd<uint64_t>(g_wear.grass, 0xA8) == 0 && (Rd<int>(g_wear.grass, 8) & kUserBits) >= kManyUsers && Rd<int>(g_w_recipe[0], 8) == 2 && Rd<uint64_t>(g_w_recipe[0], 0xA8) != 0,
          "weather: the grass recipe is his own copy, Sam's is held and stays as it is");
    const LONG64 step = g_echo.freq / 60;
    for (int i = 0; i < 120; ++i) {
        const double x = Rd<double>(g_body.spot, 0) + 0.05;
        memcpy(g_body.spot, &x, 8);
        g_wear.last = Clock() - step;
        PlayWear(g_w_sam, true);
    }
    const float walking = Rd<float>(g_wear.grass, 0xA0);
    for (int i = 0; i < 120; ++i) g_wear.last = Clock() - step, PlayWear(g_w_sam, true);
    Check(fabsf(walking - 0.8f) < 0.05f && fabsf(Rd<float>(g_wear.grass, 0xA0) - 0.5f) < 0.02f, "weather: the grass gives way as wide as his own speed asks for");
    Check(g_w_added == 2, "weather: the parts are added once");
    const int none = 0;
    memcpy(g_w_him + 0xA0, &none, 4), PlayWear(g_w_sam, false), PlayWear(g_w_sam, true);
    Check(g_w_added == 5 && Rd<int>(g_w_recipe[0], 8) == 2 && !g_w_let_go, "weather: a new body gets them again, Sam's recipe is held once");

    {
        static BYTE fs_recipe[0x30], fs_part[4][0x50], fs_boots[0x400], fs_ride[0x400];
        static BYTE* fs_has[4];
        static int fs_n;
        static const BYTE* fs_sam;
        const Gear boots_was = g_body.boots;
        const Piece piece_was = g_items.piece[0];
        const float one_scale = 1;
        fs_n = 0, fs_sam = g_w_sam, g_far_sight = {}, memset(fs_has, 0, sizeof(fs_has));
        memcpy(fs_recipe + 0x20, &one_scale, 4), memcpy(fs_recipe + 8, &one, 4), Put(fs_part[3], 0x30, U(fs_recipe)), Put(fs_part[3], 0, U(g_img + kSeenVtable)), Put(fs_recipe, 0, U(g_img + kSeenRecipeVtable));
        StandIn(kFindComponent, reinterpret_cast<const void*>(+[](BYTE* at, const BYTE* type) -> void* {
            if (type != g_img + kTypeSeenFrom) return nullptr;
            if (at == fs_sam + 0xA0) return fs_part[3];
            for (int i = 0; i < fs_n; ++i)
                if (at == fs_has[i] + 0xA0) return fs_part[i];
            return nullptr;
        }));
        StandIn(kAddPart, reinterpret_cast<const void*>(+[](BYTE* e, BYTE* recipe) {
            if (fs_n < 3 && recipe == g_far_sight.recipe) fs_has[fs_n++] = e;
        }));
        static int fs_set;
        fs_set = 0, Put(fs_part[0], 0x40, U(fs_recipe));
        StandIn(kSetSeen, reinterpret_cast<const void*>(+[](BYTE* part, void* const* what, const float* scale) { fs_set += part == fs_part[0] && *what == g_img + kSeenNow && *scale == kSeenScale ? 1 : 100; }));
        g_body.boots = {}, g_body.boots.entity = fs_boots, g_body.boots.weak.target = fs_boots + 0x20;
        Piece& on = g_items.piece[0];
        on = Piece{}, on.used = true, on.entity = fs_ride, on.weak.target = fs_ride + 0x20;
        for (int i = 0; i < 3; ++i) g_far_sight.looked = 0, PlayFarSight(g_w_sam);
        const bool all = fs_n == 3 && fs_has[0] == g_w_him && fs_has[1] == fs_boots && fs_has[2] == fs_ride && g_far_sight.given == 3 && !g_far_sight.lacking && fs_set == 1 && g_far_sight.bare == 2;
        Check(all && Rd<float>(g_far_sight.recipe, 0x20) == kSeenScale && Rd<float>(fs_recipe, 0x20) == 1 && Rd<int>(fs_recipe, 8) == 1 && (Rd<int>(g_far_sight.recipe, 8) & kUserBits) >= kManyUsers,
              "far away: he, his boots and what hangs on him get the part Sam has, once each, and Sam's own stays as it is");
        g_far_sight = {}, fs_n = 0, memset(fs_part[3] + 0x30, 0, 8), PlayFarSight(g_w_sam);
        Check(!fs_n && !g_far_sight.ready, "far away: Sam's own part is not there: nothing is made up");
        g_far_sight = {}, g_body.boots = boots_was, on = piece_was;
        StandIn(kFindComponent, reinterpret_cast<const void*>(&WearFind)), StandIn(kAddPart, reinterpret_cast<const void*>(&WearAdd));
    }
    static BYTE wheels[0x400];
    static Piece keep_piece;
    keep_piece = g_items.piece[0];
    Piece& seat = g_items.piece[0];
    seat = Piece{}, seat.used = seat.shown = true, seat.ride = 1, seat.entity = wheels, seat.weak.target = wheels + 0x20;
    seat.size[0] = -0.6f, seat.size[1] = -1.5f, seat.size[2] = 0.6f, seat.size[3] = 1.5f;
    PlayWear(g_w_sam, true);
    const BYTE* bent = g_wear.ride_grass;
    const bool as_bike = g_w_bent == wheels && fabsf(Rd<float>(bent, 0xA0) - 1.6f) < 1e-4f && fabsf(Rd<float>(bent, 0x84) + 0.5f) < 1e-4f && fabsf(Rd<float>(bent, 0x94) - 0.5f) < 1e-4f &&
                         Rd<float>(bent, 0x88) == 0.8f && bent[0x20] == 1 && (Rd<int>(bent, 8) & kUserBits) >= kManyUsers;
    g_w_bent = nullptr, seat.size[2] = 90, BendForRide();
    Check(as_bike && !g_w_bent, "weather: plants give way to what he rides as to the game's own bike, and a size that cannot be is not believed");
    seat = keep_piece;
    {
        static BYTE sk_res[0x100], sk_table[0x20], sk_item[2][0x30];
        static BYTE* sk_list[2] = {sk_item[0], sk_item[1]};
        const int sk_n = 2, sk_looks = 12;
        const Look look_was = g_want.look;
        sk_item[0][0x20] = 5, sk_item[0][0x22] = 6, sk_item[1][0x20] = 7, sk_item[1][0x22] = 6;
        memcpy(sk_table + 0x10, &sk_n, 4), Put(sk_table, 0x18, U(sk_list)), Put(sk_res, 0xD0, 1), memcpy(sk_res + 0xC8, &sk_looks, 4);
        Put(his, 0x30, U(sk_res)), SetGlobal(kItemTable, sk_table);
        static bool sk_works = true;
        StandIn(kWearSkeleton, reinterpret_cast<const void*>(+[](BYTE* mc, BYTE* item, uint8_t) {
            if (sk_works) mc[0x2DE8] = item ? item[0x20] : 0;
        }));
        g_want.look.known = true, g_items.skeleton_tries = 0;
        int changed = 0;
        for (int i = 0; i < 14; ++i) {
            g_want.look.skeleton = i % 2 ? 5 : 7;
            KeepSkeleton(), KeepSkeleton();
            changed += his[0x2DE8] == g_want.look.skeleton;
        }
        sk_works = false, g_want.look.skeleton = 7;
        for (int i = 0; i < 30; ++i) KeepSkeleton();
        const bool gave_up = g_items.skeleton_tries == 10 && his[0x2DE8] == 5;
        sk_works = true, KeepSkeleton();
        const bool stays = his[0x2DE8] == 5;
        g_want.look.skeleton = 5, KeepSkeleton();
        g_want.look.skeleton = 7, KeepSkeleton();
        if (!(changed == 14 && gave_up && stays && his[0x2DE8] == 7)) printf("      (changed %d of 14, gave up %d, stays %d, now %u)\n", changed, gave_up, stays, his[0x2DE8]);
        Check(changed == 14 && gave_up && stays && his[0x2DE8] == 7, "look: every exoskeleton change of his goes through; only tries that did not help are counted (ten, then it stays)");
        g_want.look = look_was, g_items.skeleton_tries = 0, Put(his, 0x30, 0), SetGlobal(kItemTable, nullptr);
    }
    g_body.entity = entity, memcpy(g_body.spot, spot, 0x40);
    Call<void>(kRelease, g_wear.grass_from), g_wear.grass_from = nullptr;
    g_wear.checked = false, g_wear.values = g_wear.added = 0, g_wear.speed = 0, g_wear.last = 0;
}

static BYTE g_wt_values[0x6700], g_wt_vrecipe[0xA0], g_wt_recipe[0x40], g_wt_print[3][0x3A0], g_wt_not[0x3A0], g_wt_made[0x3A0], g_wt_player[0x80], g_wt_list[0x48],
    g_wt_place[0x40];
static BYTE* g_wt_players[1];
static const void* g_wt_res = nullptr;
static char g_wt_told[200];
static void WtNote(const char* what) { strncat_s(g_wt_told, what, _TRUNCATE); }
static void* WtGuid(BYTE* id) { return memset(id, 7, 16); }
static BYTE* WtCreate(const void* res, const BYTE* place, const BYTE* id) {
    g_wt_res = res, memcpy(g_wt_place, place, 0x40), memset(g_wt_made, 0, sizeof(g_wt_made));
    WtNote(id[0] == 7 && id[15] == 7 ? "made " : "made-WRONG ");
    return g_wt_made;
}
static void WtLink(BYTE* slot) { WtNote(slot == g_wt_made + 0x330 && Rd<BYTE*>(slot, 0) == g_w_him + 0x20 ? "link " : "link-WRONG "); }
static void WtInit(BYTE* e, void*, uint8_t a, uint8_t b, uint8_t c) { WtNote(e == g_wt_made && !a && b == 2 && c == 0xFF ? "init " : "init-WRONG "); }
static uint8_t WtAdd(void*, BYTE* e, uint32_t how) { return WtNote(e == g_wt_made && !how ? "add " : "add-WRONG "), 1; }

static void WetRehearsal() {
    struct Saved { uint32_t at; BYTE b[14]; };
    Saved saved[] = {{kNewGuid, {}}, {kCreateEntity, {}}, {kInitEntity, {}}, {kAddEntity, {}}, {kLinkRef, {}}};
    for (Saved& s : saved) memcpy(s.b, g_img + s.at, 14);
    StandIn(kNewGuid, reinterpret_cast<const void*>(&WtGuid)), StandIn(kCreateEntity, reinterpret_cast<const void*>(&WtCreate));
    StandIn(kInitEntity, reinterpret_cast<const void*>(&WtInit)), StandIn(kAddEntity, reinterpret_cast<const void*>(&WtAdd)), StandIn(kLinkRef, reinterpret_cast<const void*>(&WtLink));
    BYTE* const entity_was = g_body.entity;
    const bool leaving_was = g_body.leaving;
    void* const list_was = Global(kPlayerList);
    g_body.entity = g_w_him, g_body.leaving = false;
    const float turned = 0.6f;
    PutD(g_w_him, 0xE8, 1001), PutD(g_w_him, 0xF0, 2002), PutD(g_w_him, 0xF8, 53), memcpy(g_w_him + 0x100, &turned, 4);
    Put(g_wt_list, 0x38, 1), g_wt_players[0] = g_wt_player, Put(g_wt_list, 0x40, U(g_wt_players)), Put(g_wt_player, 0x48, U(g_w_sam)), SetGlobal(kPlayerList, g_wt_list);
    Put(g_w_sam, 0x56C8, U(g_wt_values)), Put(g_wt_values, 0, U(g_img + kParamVtable)), Put(g_wt_values, 0x30, U(g_wt_vrecipe)), Put(g_wt_vrecipe, 0x98, U(g_wt_recipe));
    for (BYTE* pr : g_wt_print) Put(pr, 0, U(g_img + kWetPrintVtable));
    auto slot = [&](int i) { return g_wt_values + kPrintSlots + i * kPrintSlot; };
    auto lay = [&](int i, BYTE* pr, float age, BYTE kind, BYTE first) {
        Put(slot(i), 0, U(pr + 0x20)), slot(i)[0x68] = 1, memcpy(pr + 0x394, &age, 4), pr[0x392] = kind, pr[0x393] = first;
    };
    WetPrints& w = g_wet;
    static Frame f;
    memset(static_cast<void*>(&w), 0, sizeof(w)), g_wt_told[0] = 0;
    lay(2, g_wt_print[0], 5, 1, 1);
    NoteWetPrint(g_w_sam, &f), WetPrintFor(&f);
    Check(!w.dead && w.primed && f.wet_seq == 0 && !g_wt_told[0], "wet prints: those Sam left before we looked are not copied");
    lay(3, g_wt_print[1], 12.5f, 2, 0);
    NoteWetPrint(g_w_sam, &f);
    const bool noted = f.wet_seq == 1 && f.wet_age == 12.5f && f.wet_kind == 2 && f.wet_first == 0;
    NoteWetPrint(g_w_sam, &f);
    Check(noted && f.wet_seq == 1, "wet prints: a new one of Sam's is noted once, with its age and kind");
    WetPrintFor(&f);
    Check(!strcmp(g_wt_told, "made link init add ") && g_wt_res == g_wt_recipe && !memcmp(g_wt_place, g_w_him + 0xE8, 0x40) && !memcmp(g_wt_made + 0x350, g_w_him + 0xE8, 0x40) &&
              Rd<BYTE*>(g_wt_made, 0x330) == g_w_him + 0x20 && Rd<float>(g_wt_made, 0x394) == 12.5f && g_wt_made[0x392] == 2 && !g_wt_made[0x393] && w.made == 1,
          "wet prints: when he shows that moment he leaves his own where he stands, his and made the game's way");
    g_wt_told[0] = 0, WetPrintFor(&f);
    Check(!g_wt_told[0] && w.made == 1, "wet prints: and only once");
    lay(3, g_wt_print[2], 3, 0, 0);
    Put(slot(5), 0, U(g_wt_print[0] + 0x20)), Put(slot(6), 0, U(g_wt_not + 0x20)), slot(6)[0x68] = 1;
    NoteWetPrint(g_w_sam, &f);
    Check(f.wet_seq == 2, "wet prints: a reused link counts; one not in use, or not a print, does not");
    f.wet_seq = 9, WetPrintFor(&f);
    const bool no_jump = !g_wt_told[0] && w.played == 9;
    f.wet_seq = 4, WetPrintFor(&f);
    Check(no_jump && !g_wt_told[0], "wet prints: none after a jump ahead or back");
    f.wet_seq = 5, g_body.leaving = true, WetPrintFor(&f);
    const bool not_leaving = !g_wt_told[0];
    f.wet_seq = 6, g_body.leaving = false, g_body.entity = nullptr, WetPrintFor(&f);
    Check(not_leaving && !g_wt_told[0], "wet prints: none while he is not there");
    g_body.entity = g_w_him, f.wet_seq = 7, WetPrintFor(&f);
    Check(!strcmp(g_wt_told, "made link init add ") && w.made == 2 && !w.failed, "wet prints: and then they go on");
    {
        const LONG made = w.made;
        f.wet_seq = 8, f.wet_age = -1e30f, WetPrintFor(&f);
        f.wet_seq = 9, f.wet_age = 31, WetPrintFor(&f);
        f.wet_seq = 10, f.wet_age = NAN, WetPrintFor(&f);
        f.wet_seq = 11, f.wet_age = 3, f.wet_first = 2, WetPrintFor(&f);
        const bool refused = w.made == made && w.odd == 4;
        f.wet_first = 0, f.wet_age = 29.5f;
        for (int i = 0; i < 40; ++i) f.wet_seq = 12 + static_cast<uint32_t>(i), WetPrintFor(&f);
        if (!(refused && w.made - made >= 1 && w.made - made <= 6 && w.capped >= 34)) printf("      (made %ld, odd %ld, capped %ld)\n", w.made - made, w.odd, w.capped);
        Check(refused && w.made - made >= 1 && w.made - made <= 6 && w.capped >= 34, "wet prints: an age the game could not have given is refused, and no more prints are made than feet could leave");
    }
    memset(static_cast<void*>(&w), 0, sizeof(w));
    DWORD was;
    VirtualProtect(g_img + 0xE5B1FE, 1, PAGE_EXECUTE_READWRITE, &was), g_img[0xE5B1FE] ^= 1;
    NoteWetPrint(g_w_sam, &f);
    g_img[0xE5B1FE] ^= 1, VirtualProtect(g_img + 0xE5B1FE, 1, was, &was);
    Check(w.dead && !w.primed, "wet prints: when the game's bytes differ they stay off");
    memset(static_cast<void*>(&w), 0, sizeof(w));
    NoteWetPrint(reinterpret_cast<BYTE*>(0x10), &f);
    Check(w.dead == 1, "wet prints: a fault switches off only these");

    for (const Saved& s : saved) VirtualProtect(g_img + s.at, 14, PAGE_EXECUTE_READWRITE, &was), memcpy(g_img + s.at, s.b, 14), VirtualProtect(g_img + s.at, 14, was, &was);
    g_body.entity = entity_was, g_body.leaving = leaving_was, SetGlobal(kPlayerList, list_was), Put(g_w_sam, 0x56C8, 0);
    memset(static_cast<void*>(&w), 0, sizeof(w));
}
