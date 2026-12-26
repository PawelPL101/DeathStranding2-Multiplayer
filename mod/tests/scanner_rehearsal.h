#pragma once

static int g_sc_entered = 0, g_sc_made = 0, g_sc_moved = 0;
static BYTE *g_sc_on = nullptr, *g_sc_recipe = nullptr;
alignas(16) static BYTE g_sc_his[0x200], g_sc_effect[0x100];
static BYTE* (*g_sc_starts)() = nullptr;
static BYTE g_sc_sheet[0x200];
static uint32_t g_sc_asks = 0, g_sc_played[8];
static int g_sc_plays = 0;
static void ScEnter(BYTE*, BYTE*) { ++g_sc_entered, memcpy(g_sc_sheet + 0x184, &g_sc_asks, 4); }
static void ScPlays(BYTE* part, const uint32_t* state, uint8_t again, uint8_t at_once) {
    if (part != g_sc_sheet || !again || !at_once) ++g_t_wrong;
    g_sc_played[g_sc_plays++ & 7] = *state, memcpy(part + 0xF8, state, 4);
}
static BYTE* ScMake(BYTE* e, BYTE* recipe) {
    ++g_sc_made, g_sc_on = e, g_sc_recipe = recipe;
    memset(g_sc_his, 0, sizeof(g_sc_his));
    Put(g_sc_his, 0, U(g_img + kEffectVtable)), Put(g_sc_his, 0x30, U(recipe)), Put(g_sc_his, 0x48, U(e));
    Put(g_sc_effect, 0x20, U(g_sc_his)), g_sc_starts();
    return g_sc_his;
}
static void ScMove(BYTE* c, const float* place, uint8_t moving) { g_sc_moved += moving == 0, memcpy(c + 0x70, place, 0x40); }
static void ScannerRehearsal(BYTE* img) {
    BYTE keep[14], keep_made[16];
    memcpy(keep, img + kScannerEnter, 14), memcpy(keep_made, img + 0x304820, 16);
    Check(g_fx.enter.written && Rd<BYTE*>(img, kScannerEnterSlot) == reinterpret_cast<BYTE*>(&ScannerEnterHook), "scanner: its walk-in call comes to us");
    StandIn(kScannerEnter, reinterpret_cast<const void*>(&ScEnter));
    StandIn(kMakeEffect, reinterpret_cast<const void*>(&ScMake)), StandIn(kMoveEffect, reinterpret_cast<const void*>(&ScMove));
    static BYTE gimmick[0x200], trigger[0x200], sam[0x200], other[0x200], twin[0x200], scanner_part[0x50], part[0x200], recipe[0x160], rep[8];
    static BYTE* parts[1] = {scanner_part};
    const int one = 1;
    Put(trigger, 0x150, U(gimmick + 0x20)), PutD(gimmick, 0xE8, 805.8), PutD(gimmick, 0xF0, -93.3), PutD(gimmick, 0xF8, 150.5);
    memcpy(twin + 0xE8, gimmick + 0xE8, 24), memcpy(sam + 0xE8, gimmick + 0xE8, 24), memcpy(twin + 8, &one, 4);
    Put(scanner_part, 0x48, U(twin)), Put(twin, 0x10, 0x7717), Put(twin, 0x18, 0x7718);
    Put(scanner_part, 0, U(img + kScannerVtable)), Put(twin, 0xA8, U(parts)), memcpy(twin + 0xA0, &one, 4), Put(twin, 0x70, U(rep));
    Put(recipe, 0, U(img + kEffectType)), memcpy(recipe + 8, &one, 4), Put(recipe, 0x10, 0x5CA77E1), Put(recipe, 0x18, 0x5CA77E2), Put(recipe, 0x80, U(rep)), recipe[0x7C] = 1;
    BYTE* const place = g_sc_effect + 0x40;
    Put(g_sc_effect, 0x20, U(part)), PutD(place, 0, 805.0), PutD(place, 8, -93.0), PutD(place, 16, 150.5);
    auto sams = [&](BYTE* on) {
        Put(part, 0, U(img + kEffectVtable)), Put(part, 0x30, U(recipe)), Put(part, 0x48, U(on)), Put(g_sc_effect, 0x20, U(part));
        for (int i = 0; i < 16; ++i) part[0x52 + i] = static_cast<BYTE>(i + 1);
        for (int i = 0; i < 0x40; ++i) part[0x70 + i] = static_cast<BYTE>(i + 33), part[0xF0 + i] = static_cast<BYTE>(i + 99);
        part[0x194] = 1;
    };
    sams(twin);
    auto* const kept_sam = g_echo.sam_entity;
    const LONG64 kept_count = g_echo.ring_count;
    g_echo.sam_entity = sam, g_show = Show{};
    auto enter = [&](BYTE* who) { reinterpret_cast<void (*)(BYTE*, BYTE*)>(Rd<void*>(img, kScannerEnterSlot))(trigger, who); };
    const void *make = reinterpret_cast<const void*>(+[](BYTE*, const BYTE*) -> BYTE* { return nullptr; }), *keep_make = g_fx.make.call_original;
    memcpy(&g_fx.make.call_original, &make, 8);
    const void* hook = reinterpret_cast<const void*>(&MakeParticlesHook);
    BYTE call[] = {0xFF, 0xD0, 0x48, 0x83, 0xC4, 0x28, 0xC3};
    static BYTE* enter_code = static_cast<BYTE*>(VirtualAlloc(nullptr, 0x100, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE));
    BYTE in[] = {0x48, 0x83, 0xEC, 0x28, 0x48, 0xB8, 0, 0, 0, 0, 0, 0, 0, 0, 0xFF, 0x25, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
    BYTE* spot = img + kPartFx - 2;
    memcpy(in + 6, &hook, 8), memcpy(in + 20, &spot, 8), memcpy(enter_code, in, sizeof(in)), PutBack(spot, call, sizeof(call));
    g_sc_starts = +[]() -> BYTE* { return reinterpret_cast<BYTE* (*)(BYTE*, const BYTE*)>(enter_code)(Res(7), g_sc_effect + 0x40); };
    const LONG noted = g_fx.curtains;
    auto starts = [&] { g_sc_starts(); return g_fx.curtains - noted; };
    const bool not_yet = starts() == 0;
    enter(other);
    const bool not_other = starts() == 0 && g_sc_entered == 1;
    enter(sam);
    PutD(twin, 0xE8, 805.0);
    bool only_there = starts() == 0;
    PutD(twin, 0xE8, 805.8), sams(sam), only_there = only_there && starts() == 0;
    sams(nullptr), only_there = only_there && starts() == 0;
    sams(twin), recipe[0x7C] = 0, only_there = only_there && starts() == 0, recipe[0x7C] = 1;
    reinterpret_cast<BYTE* (*)(BYTE*, const BYTE*)>(&MakeParticlesHook)(Res(7), place);
    only_there = only_there && g_fx.curtains == noted;
    Check(not_yet && not_other && only_there && starts() == 1, "scanner: only the effect that starts there, just after Sam walked in, is noted");

    Curtain& c = g_fx.curtain[0];
    const LONG64 f = g_echo.freq, met = c.start;
    for (int i = 0; i < 200; ++i) {
        auto& r = g_echo.ring[i];
        r.qpc = met + (i - 100) * f / 50;
        memset(r.transform, 0, 0x40), PutD(r.transform, 0, 805.8 + (i - 100) * 0.04), PutD(r.transform, 8, -93.3), PutD(r.transform, 16, 150.5);
    }
    g_echo.ring_count = 200;
    auto step = [&](double since, double ahead, bool play = true) {
        g_show.event = met + static_cast<LONG64>(since * static_cast<double>(f));
        g_show.at[0] = 805.8 + since * 2 + ahead, g_show.at[1] = -95, g_show.at[2] = 150.5;
        RunCurtains(play, false);
        return g_sc_made;
    };
    const bool waits = step(-2, 5) == 0 && step(-0.9, 1.5) == 0 && step(-0.7, 1.5, false) == 0 && step(-0.1, 0) == 0;
    const bool early = step(-0.7, 1.5) == 1;
    Check(waits && early, "scanner: it starts when he himself comes to Sam's line");
    Check(g_sc_on == twin && g_sc_recipe == recipe && !memcmp(g_sc_his + 0x52, part + 0x52, 16) && !memcmp(g_sc_his + 0x70, part + 0x70, 0x40) && !memcmp(g_sc_his + 0xF0, part + 0xF0, 0x40) &&
              g_sc_his[0x194] == 1 && g_sc_moved == 1,
          "scanner: the game's whole effect, sound and all, on the same scanner and at the same place");
    Put(g_sc_effect, 0x20, U(g_sc_his));
    Check(g_fx.curtains == noted + 1 && starts() == 1 && step(0.5, 0) == 1 && g_fx.curtains_his == 1, "scanner: his own is not taken for another one, and it is made once");
    auto again = [&] {
        RunCurtains(false, true);
        sams(twin), enter(sam), starts();
        c.start = met;
        return c.state == 2;
    };
    const bool late = again() && step(0.3, -1.5) == 1 && step(0.76, -1.5) == 2, at_last = again() && step(0.4, -9) == 2 && step(0.51, -9) == 3;
    for (int i = 0; i < 200; ++i) PutD(g_echo.ring[i].transform, 0, 805.8);
    const bool still = again() && step(-0.1, 3) == 3 && step(0.01, -3) == 4;
    Check(late && at_last && still, "scanner: he comes later, or never over that line, or Sam stood still: half a second after Sam's moment at the latest");
    Put(recipe, 0xC8, U(rep));
    const bool shakes = again() && step(0.6, 0) == 5 && g_sc_recipe != recipe && !Rd<void*>(g_sc_recipe, 0xC8) && !Rd<void*>(g_sc_recipe, 0x80);
    Put(recipe, 0xC8, 0);
    const LONG not_made = g_fx.curtains_not;
    Put(scanner_part, 0, 0);
    const bool gone = again() && step(0.6, 0) == 5 && g_fx.curtains_not == not_made + 1;
    Put(scanner_part, 0, U(img + kScannerVtable));
    const bool other_one = again() && (Put(twin, 0x10, 0x7719), step(0.6, 0) == 5) && g_fx.curtains_not == not_made + 2;
    Put(twin, 0x10, 0x7717);
    Check(shakes && gone && other_one, "scanner: what shakes the screen stays Sam's, and a scanner that is gone gets nothing");
    RunCurtains(false, true);
    Check(c.state == 0 && !c.scanner && Rd<int>(twin, 8) == 1, "scanner: the game's count of the scanner is never touched (an entity given back is deleted: the crash of launch 23)");

    static BYTE* sheet_parts[1] = {g_sc_sheet};
    StandIn(kSheetPlays, reinterpret_cast<const void*>(&ScPlays));
    Put(g_sc_sheet, 0, U(img + kScannerVtable)), Put(g_sc_sheet, 0x48, U(gimmick)), Put(gimmick, 0xA8, U(sheet_parts)), Put(gimmick, 0x70, U(rep)), memcpy(gimmick + 0xA0, &one, 4);
    memcpy(gimmick + 8, &one, 4);
    const uint32_t wall = 0x0FA59A03, rests = kScannerRests;
    auto sheet = [&](uint32_t asked) {
        RunCurtains(false, true), g_sc_plays = 0, g_sc_asks = asked;
        enter(sam);
        c.start = met;
        return c.state == 2 && c.sheet == asked;
    };
    const bool out = !sheet(rests) && !sheet(0);
    g_sc_asks = wall, enter(other);
    Check(g_fx.sheets && out && c.state == 0, "scanner: no wall when Sam walks out, when nothing changes, or for somebody else");
    memcpy(g_sc_sheet + 0x180, &wall, 4);
    const bool noted_wall = sheet(wall) && (step(-0.5, 0), g_sc_plays == 0) && (step(0.6, 0), g_sc_plays == 1) && g_sc_played[0] == wall && g_fx.sheets_his == 1;
    c.back = Clock(), step(0.7, 0);
    Check(noted_wall && g_sc_plays == 1 && !c.back, "scanner: the sheet's own animation from the start again when he walks in, once");
    const bool second = sheet(wall) && (step(0.6, 0), g_sc_plays == 1) && c.back > Clock() + 2 * f && c.back <= Clock() + 3 * f;
    memcpy(g_sc_sheet + 0x180, &rests, 4), step(0.7, 0);
    const bool not_at_once = g_sc_plays == 1;
    c.back = Clock(), step(0.8, 0), step(0.9, 0);
    Check(second && not_at_once && g_sc_plays == 2 && g_sc_played[1] == rests, "scanner: Sam has walked out since: the sheet gets its own look back afterwards");
    Put(gimmick, 0x70, 0);
    const bool sheet_gone = sheet(wall) == false;
    Put(gimmick, 0x70, U(rep));
    Check(sheet_gone && Rd<int>(gimmick, 8) == 1, "scanner: a sheet that is going away gets nothing, and its count is never touched");
    RunCurtains(false, true), g_sc_asks = 0;
    Sleep(1050);
    const LONG before = g_fx.curtains;
    sams(twin), starts();
    Check(g_fx.curtains == before, "scanner: a second later nothing more is taken for it");
    ForgetFx(), TidyIds(true);
    memcpy(&g_fx.make.call_original, &keep_make, 8);
    PutBack(img + kScannerEnter, keep, 14), PutBack(img + 0x304820, keep_made, 16);
    g_echo.sam_entity = kept_sam, g_echo.ring_count = kept_count, g_show = Show{};
    Check(!g_fx.dead && !g_t_wrong, "scanner: no fault");
}
