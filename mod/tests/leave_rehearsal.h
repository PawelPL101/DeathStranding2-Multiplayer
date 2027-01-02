#pragma once
#include <nmmintrin.h>

static BYTE g_ls_gs[0x400], g_ls_holder[0x500], g_ls_m[0x900], g_ls_q[0x40], g_ls_job[0x170], g_ls_ui[0x1A00], g_ls_build[3][0x420];
static BYTE* g_ls_jobs[1] = {g_ls_job};
static int g_ls_yes, g_ls_no, g_ls_asks, g_ls_texts, g_ls_queued, g_ls_wrong, g_ls_numbers[3];
static BYTE g_ls_marks_at_queue[3], g_ls_marks_at_write[3];
static int g_ls_written = 0, g_ls_promises = 0;
static bool g_ls_real = false;
static void LsWriter(void*, BYTE*) {
    for (int k = 0; k < 3; ++k) g_ls_marks_at_write[k] = g_ls_build[k][0x3CC];
}
static char g_ls_text[128];
static BYTE g_ls_menu[0x100];

static void LsYes(BYTE* menu) { g_ls_wrong += menu != g_ls_menu, ++g_ls_yes, g_ls_q[0x28] = 0; }
static void LsNo(BYTE* menu) { g_ls_wrong += menu != g_ls_menu, ++g_ls_no, g_ls_q[0x28] = 0; }
static void LsAsk(BYTE* menu) { g_ls_wrong += menu != g_ls_menu, ++g_ls_asks, g_ls_q[0x28] = 3; }
static void LsText(BYTE* ui, const char** text) {
    g_ls_wrong += ui != g_ls_ui || g_ls_q[0x28] != 3;
    strcpy_s(g_ls_text, *text);
    const bool promise = !strcmp(g_ls_text, "Your progress will be saved, and you will return to the title screen.");
    ++(promise ? g_ls_promises : g_ls_texts);
}
static BYTE* LsFind(BYTE*, int number) {
    for (int i = 0; i < 3; ++i)
        if (number && g_ls_numbers[i] == number) return g_ls_build[i];
    return nullptr;
}
static void LsNothing() {}
static uint64_t LsQueue(BYTE* system, uint8_t type, uint8_t slot, int one, uint64_t e, uint64_t f, BYTE* g, uint64_t, uint64_t i, BYTE* j) {
    const auto* r = reinterpret_cast<const SaveRequest*>(j);
    g_ls_wrong += system != g_ls_holder + 0x298 || type != 4 || slot != 0xFF || one != 1 || (e & 0xFF) || !f || g != g_ls_m + 0x139 || (i & 0xFF) != 3 || j != g_ls_m + 0x100;
    g_ls_wrong += r->kind != 1 || r->options != 0x43 || r->who != 0x1D0D8B5 || r->type != 4 || r->slot != 0xFF || (r->three & 0xFF) != 3 || Rd<int>(j, 0xFC);
    for (int k = 0; k < 3; ++k) g_ls_marks_at_queue[k] = g_ls_build[k][0x3CC];
    ++g_ls_queued;
    const int state = 1, count = 1;
    memcpy(g_ls_job + 0x10, &state, 4), memcpy(g_ls_holder + 0x340, &count, 4);
    return 0;
}
static void LsJob(int state, int ended = 0) {
    if (state >= 3 && !g_ls_written++) {
        if (g_ls_real) SgSave();
        else GuardReady() ? BuildWriterHook(nullptr, nullptr) : LsWriter(nullptr, nullptr);
    }
    memcpy(g_ls_job + 0x10, &state, 4);
    if (state >= 3 && !ended) reinterpret_cast<void (*)(BYTE*)>(g_img + kSaveForget)(g_ls_m + 0x100), g_ls_m[0x2F3] = 3;
    const int none = 0;
    if (ended) memcpy(g_ls_holder + 0x340, &none, 4);
    if (ended == 1 || ended == 2) g_ls_holder[0x42B] = static_cast<BYTE>(ended);
}
static void LsGame() { reinterpret_cast<void (*)(BYTE*, float)>(g_img + 0xB64EA0)(g_ls_m, 0.02f); }
static void LsPress() {
    alignas(8) static BYTE listener[0x18];
    Put(listener, 0x10, reinterpret_cast<uint64_t>(g_ls_menu)), reinterpret_cast<void (*)(BYTE*)>(g_img + 0x14D8120)(listener);
}
static void LsPressWord() { reinterpret_cast<void (*)(BYTE*)>(g_img + 0x14E7090)(g_ls_menu); }
static void LsOpens() { reinterpret_cast<void (*)(BYTE*)>(g_img + kPauseTitle)(g_ls_menu); }
static void LsFresh() {
    g_leave = {}, g_ls_yes = g_ls_no = g_ls_asks = g_ls_texts = g_ls_queued = 0, g_ls_text[0] = 0, g_ls_promises = 0, g_ls_q[0x28] = 0;
    memset(g_ls_m, 0, sizeof(g_ls_m)), memset(g_ls_holder, 0, sizeof(g_ls_holder)), memset(g_ls_gs, 0, sizeof(g_ls_gs));
    reinterpret_cast<void (*)(BYTE*)>(g_img + 0xB68770)(g_ls_m + 0x20);
    reinterpret_cast<void (*)(BYTE*)>(g_img + kSaveForget)(g_ls_m + 0x100);
    Put(g_ls_holder, 0x348, reinterpret_cast<uint64_t>(g_ls_jobs)), Put(g_ls_gs, 0x160, 0x40000004), Put(g_ls_gs, 0x168, 0x4010);
    g_ls_holder[0x42B] = 1;
    for (auto& b : g_ls_build) b[0x3CC] = 0, b[0x30] = 2;
    g_ls_build[2][0x30] = 1, g_ls_written = 0, g_hidden_now = 0, memset(g_ls_marks_at_write, 0, 3), memset(g_ls_marks_at_queue, 0, 3);
    g_guard.numbers = 0, g_guard.no_room = 0, g_guard.dead = 0, g_guard.leaks = 0, g_builds.manager = g_guard.manager = g_ls_m, g_builds.given = g_guard.given = 0;
    g_builds.his[0] = {}, g_builds.his[1] = {}, g_builds.gone[0] = {};
    g_builds.his[0].number_here = 501, g_builds.his[0].stood = true, g_ls_numbers[0] = 501, g_ls_numbers[1] = 0, g_ls_numbers[2] = 777;
    g_body.entity = nullptr, g_body.leaving = false, g_echo.on_title = false;
}
static void LsSeconds(double s) { g_time_ahead += static_cast<LONG64>(s * static_cast<double>(g_echo.freq)); }

static void LeaveRehearsal(BYTE* img) {
    struct Kept { uint32_t at; BYTE was[14]; } kept[] = {{kSayYes, {}}, {kSayNo, {}}, {kAskTitle, {}}, {kQuestionText, {}}, {kBuildFind, {}}, {0xB63DB0, {}}, {0xB68410, {}}, {kSetText, {}}};
    for (Kept& k : kept) memcpy(k.was, img + k.at, 14);
    const uint32_t globals[] = {kGameState, kSaveHolder, kSaveManager, kUiHolder, kBuildings, 0x623FBC8, 0x623EB80, 0x623EB50, 0x623E6A0, 0x2C16B68, 0x2C16B50};
    void* global_was[11];
    for (int i = 0; i < 11; ++i) global_was[i] = Rd<void*>(img, globals[i]);
    void* const queue_was = g_echo.save_queue.call_original;
    BYTE* const entity_was = g_body.entity;
    const bool leaving_was = g_body.leaving, two_was = g_two_pcs, open_was = g_pair.open, title_was = g_echo.on_title;
    const LONG64 ahead_was = g_time_ahead;
    const LONG off_was = g_echo.off;
    const Build his_was[2] = {g_builds.his[0], g_builds.his[1]};
    const BuildGone gone_was = g_builds.gone[0];
    const BYTE* const manager_was = g_builds.manager;
    const int given_was = g_builds.given;
    void* const writer_was = g_guard.writer.call_original;
    g_echo.off = 0;

    const uint64_t yes_was = Rd<uint64_t>(img, kYesJump), ask_was = Rd<uint64_t>(img, kPauseTitle), box_was = Rd<uint64_t>(img, 0x14D8120), step_was = Rd<uint64_t>(img, kPauseTable + 160);
    const bool ready = g_leave_hooks.on || g_leave_hooks.yes.at;
    OpenLeave();
    const bool in = g_leave_hooks.on && Rd<uint64_t>(img, kYesJump) != yes_was && Rd<uint64_t>(img, 0x14D8120) != box_was && Rd<uint64_t>(img, kPauseTitle) != ask_was && Rd<void*>(img, kPauseTable + 160) == reinterpret_cast<void*>(&PauseStepHook);
    CloseLeave();
    const bool out = Rd<uint64_t>(img, kYesJump) == yes_was && Rd<uint64_t>(img, 0x14D8120) == box_was && Rd<uint64_t>(img, kPauseTitle) == ask_was && Rd<uint64_t>(img, kPauseTable + 160) == step_was;
    NearPage page;
    bool none = page.Allocate(img, 0x10000000);
    for (uint32_t at : {kSaveAsk, kFindPart, 0x14D7B93u, 0xB644E2u, 0x6BBC6Au, 0x6BBDDBu, 0x125BFA4u}) {
        DWORD old;
        VirtualProtect(img + at, 1, PAGE_EXECUTE_READWRITE, &old), img[at] ^= 1;
        g_leave_hooks = {}, PrepareLeave(page), none = none && !g_leave_hooks.on;
        img[at] ^= 1, VirtualProtect(img + at, 1, old, &old);
    }
    page.used = 0, g_leave_hooks = {}, PrepareLeave(page), page.Seal();
    Check(ready && in && out && none && g_leave_hooks.on, "disconnect: its hooks go in and out again; one byte of the game that differs, and there are none");
    OpenLeave();

    static BYTE clock_store[8], *clock = static_cast<BYTE*>(calloc(1, 0x84B000)), list[0x20], chain[0x100], chain2[0x100], chain3[0x100], times[0x100], ui_holder[8], map[0x18];
    (void)clock_store;
    const float dt = 0.02f;
    memcpy(times + 0x78, &dt, 4);
    Put(chain, 0x38, reinterpret_cast<uint64_t>(chain2)), Put(chain2, 0, reinterpret_cast<uint64_t>(chain3));
    Put(ui_holder, 0, reinterpret_cast<uint64_t>(g_ls_ui)), Put(g_ls_ui, 0x19C0, reinterpret_cast<uint64_t>(map));
    const int one = 1;
    memcpy(g_ls_ui + 0x19C8, &one, 4), memcpy(g_ls_ui + 0x19CC, &one, 4);
    const uint32_t hash = _mm_crc32_u8(0, 0x13) | 0x80000000u;
    Put(map, 0, reinterpret_cast<uint64_t>(g_ls_q)), map[8] = 0x13, memcpy(map + 0x10, &hash, 4);
    const void* const mine[] = {g_ls_gs, g_ls_holder, g_ls_m, ui_holder, g_ls_m, clock, list, chain, times, reinterpret_cast<const void*>(&memset), reinterpret_cast<const void*>(&memcpy)};
    for (int i = 0; i < 11; ++i) SetGlobal(globals[i], mine[i]);
    StandIn(kSayYes, reinterpret_cast<const void*>(&LsYes)), StandIn(kSayNo, reinterpret_cast<const void*>(&LsNo)), StandIn(kAskTitle, reinterpret_cast<const void*>(&LsAsk));
    StandIn(kQuestionText, reinterpret_cast<const void*>(&LsText)), StandIn(kBuildFind, reinterpret_cast<const void*>(&LsFind)), StandIn(kSetText, reinterpret_cast<const void*>(&MnText));
    StandIn(0xB63DB0, reinterpret_cast<const void*>(&LsNothing)), StandIn(0xB68410, reinterpret_cast<const void*>(&LsNothing));
    g_echo.save_queue.call_original = reinterpret_cast<decltype(g_echo.save_queue.call_original)>(&LsQueue);
    g_guard.writer.call_original = reinterpret_cast<void*>(&LsWriter);
    static BYTE body[8];
    const auto step = [](int n = 1) { for (int i = 0; i < n; ++i) LsGame(), LeaveStep(); };

    const bool alone_was = g_saves_alone, together_was = g_saves_together;
    g_saves_alone = g_saves_together = false;
    for (const bool guard : {true, false}) {
    g_guard.on = guard;
    printf(guard ? "  -- with the save guard\n" : "  -- in the old way, without its hooks\n");
    LsFresh(), g_two_pcs = true, g_pair.open = false;
    LsOpens(), LsPress(), step(3);
    const auto autosave = [&] {
        alignas(16) SaveRequest r = {};
        r.kind = 1, r.who = 5, r.type = 4, r.slot = 0xFF, r.one = 1, r.three = 3;
        reinterpret_cast<void (*)(BYTE*, SaveRequest*)>(img + kSaveAsk)(g_ls_m, &r);
        return SaveWaits();
    };
    const bool alone = g_ls_asks == 1 && g_ls_yes == 1 && !g_ls_texts && !g_ls_promises && !g_ls_queued && g_leave.phase == LeavePhase::Idle && !autosave();
    Check(alone, "disconnect: alone, return to title goes through at once and nothing is saved");
    LsFresh(), g_pair.open = false, g_lan.online_world = true, LsOpens();
    const bool promises = g_ls_promises == 1 && !g_ls_texts;
    LsPress(), step(4);
    const bool holds = !g_ls_yes && g_ls_queued == 1;
    LsJob(4), step(2), LsJob(6, 1), step();
    Check(promises && holds && g_ls_yes == 1 && !g_ls_no && g_leave.phase == LeavePhase::Gone, "disconnect: a world with Online chosen and no line saves too before it leaves");
    g_lan.online_world = false;

    LsFresh(), g_pair.open = true, LsOpens(), LsPressWord();
    const bool word = !g_ls_yes && g_leave.phase == LeavePhase::Clear;
    LsFresh(), LsOpens(), LsPress();
    Check(word && !g_ls_yes && g_leave.phase == LeavePhase::Clear, "disconnect: the yes is held back whichever way it comes, by the question's box or by the menu's own word");
    LsFresh(), g_pair.open = true, g_body.entity = body;
    LsOpens();
    const bool plain = g_ls_asks == 1 && !g_ls_texts && g_ls_promises == 1;
    LsPress(), step(4), LsPress();
    const bool held = !g_ls_yes && !g_ls_queued && !SaveWaits() && g_leave.phase == LeavePhase::Clear;
    g_body.entity = nullptr, g_body.leaving = true, step(2);
    const bool still = !g_ls_queued && !SaveWaits();
    g_body.leaving = false, LeaveStep();
    const bool asked = SaveWaits() && g_ls_m[0x130] == 4 && g_ls_m[0x2F3] == 1;
    LsGame();
    const bool queued = g_ls_queued == 1 && g_ls_marks_at_queue[0] == !guard && !g_ls_marks_at_queue[2] && !g_ls_wrong;
    LsJob(2), step(2), LsJob(4);
    const bool at_write = g_ls_marks_at_write[0] == 1 && !g_ls_marks_at_write[2] && g_ls_build[0][0x3CC] == !guard;
    step(2), LsJob(6), step(2), LsPress();
    const bool waits = !g_ls_yes && g_leave.phase == LeavePhase::Save;
    LsJob(6, 1), step();
    const bool left = g_ls_yes == 1 && !g_ls_no && g_leave.phase == LeavePhase::Gone;
    const LONG64 blocked = g_echo.s.saves_blocked;
    const bool shut = !g_leave.open && !autosave();
    reinterpret_cast<uint64_t (*)(void*, uint8_t, uint8_t, int, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t)>(img + kSaveQueue)(nullptr, 4, 0, 0, 0, 0, 0, 0, 0, 0);
    const bool shut2 = g_echo.s.saves_blocked == blocked + 1 && g_ls_queued == 1;
    g_pair.wire.left = 0, g_echo.on_title = false, LeaveStep();
    const bool goodbye = g_pair.wire.left == 1;
    g_pair.wire.left = 0;
    Check(goodbye, "disconnect: the other PC is told as soon as the yes goes on, not when the title is there");
    const bool button = g_lan.button;
    g_lan.button = false, g_pair.wire.left = 1, g_echo.on_title = true, LeaveStep();
    const bool opens = !g_pair.wire.left;
    g_lan.button = button, g_pair.wire.left = 0;
    Check(opens, "disconnect: also with coop.txt the next world gets its line again");
    Check(plain && held && still, "disconnect: with another PC the yes is held, and nothing is asked before the other Sam is gone");
    Check(asked && queued, "disconnect: the game's own rules take the request with the pause menu open, once");
    Check(at_write, guard ? "disconnect: his buildings are marked while the game writes them and at no other time, mine never" : "disconnect: his buildings are marked from before the request on, mine never");
    Check(waits && left && g_leave.phase == LeavePhase::Idle, "disconnect: it leaves only when the save is written, and once; the title ends it");
    Check(shut && shut2, "disconnect: before and after it every other save stays blocked");

    LsFresh(), LsOpens(), LsPress(), LeaveStep();
    const auto queue = [&](uint8_t type) {
        reinterpret_cast<uint64_t (*)(void*, uint8_t, uint8_t, int, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t)>(img + kSaveQueue)(nullptr, type, 0, 0, 0, 0, 0, 0, 0, 0);
    };
    const LONG64 other = g_echo.s.saves_blocked;
    queue(8), queue(1), queue(64);
    const bool others = g_leave.open && g_echo.s.saves_blocked == other + 3 && !g_ls_queued;
    step(2), LsJob(4), step(), queue(4);
    Check(others && g_ls_queued == 1 && g_echo.s.saves_blocked == other + 4, "disconnect: a save of another kind does not pass with it, nor another autosave once it is being written");

    const bool ride_hook = g_rides.saved.written;
    LsFresh(), LsOpens(), LsPress(), g_his_rides.stand[0].state = kRideGoes, step(3);
    const bool ride_first = !g_ls_queued && !SaveWaits() && g_leave.phase == LeavePhase::Clear;
    g_his_rides.stand[0].state = kNoRide, step(2);
    const bool ride_then = g_ls_queued == 1;
    LsFresh(), LsOpens(), LsPress(), g_his_rides.stand[0].state = kRideGoes, g_rides.saved.written = true, step(2), LsSeconds(kClearLimit + 1), step(2);
    const bool ride_kept_out = g_ls_queued == 1;
    LsFresh(), LsOpens(), LsPress(), g_his_rides.stand[0].state = kRideGoes, g_rides.saved.written = false, step(2), LsSeconds(kClearLimit + 1), step(2);
    const bool ride_no_save = !g_ls_queued && !g_ls_yes && g_ls_no == 1;
    g_his_rides.stand[0].state = kNoRide, g_rides.saved.written = ride_hook;
    Check(ride_first && ride_then && ride_kept_out && ride_no_save, "disconnect: his vehicles go before the save is asked for, and where one could get into it nothing is saved");
    const bool seat_on = g_seats.on;
    static BYTE seat_truck[0x500];
    const WeakPtr seat_weak = g_seats.truck_weak;
    LsFresh(), LsOpens(), LsPress(), g_seats.on = true, g_seats.truck = seat_truck, g_seats.truck_weak.target = seat_truck + 0x20, step(6);
    const bool out_first = !g_ls_queued && !SaveWaits() && g_leave.phase == LeavePhase::Clear;
    g_seats.truck = nullptr, step(2);
    const bool out_then = g_ls_queued == 1;
    LsFresh(), LsOpens(), LsPress(), g_seats.truck = seat_truck, step(2), LsSeconds(kClearLimit + 1), step(2);
    const bool out_no_save = !g_ls_queued && !g_ls_yes && g_ls_no == 1;
    LsFresh(), LsOpens(), LsPress(), g_seats.truck = seat_truck, g_seats.truck_weak.target = nullptr, step(4);
    const bool truck_gone = g_ls_queued == 1;
    Check(truck_gone, "disconnect: a truck that is gone from under him holds nothing up");
    g_seats.on = seat_on, g_seats.truck = nullptr, g_seats.truck_weak = seat_weak;
    Check(out_first && out_then && out_no_save, "disconnect: my Sam gets out of his truck before the save is asked for, and nothing is saved while he sits in it");

    LsFresh(), Put(g_ls_gs, 0x160, 0x40000004ull | 1ull << 57 | 1ull << 58 | 1ull << 60 | 8), LsOpens(), LsPress(), step(2);
    const bool near_enemies = !g_ls_texts && g_ls_queued == 1;
    LsFresh(), Put(g_ls_gs, 0x160, 0x40000004ull | 1ull << 10), LsOpens();
    const bool says = g_ls_texts == 1 && !g_ls_promises && !strcmp(g_ls_text, kNotSavedNow);
    LsPress(), step(3);
    const bool leaves = g_ls_yes == 1 && !g_ls_queued && !SaveWaits();
    Check(near_enemies, "disconnect: near enemies, BTs and in a private room it still saves");
    Check(says && leaves, "disconnect: where the game never saves, the question says so and its yes leaves without a save");

    LsFresh(), LsOpens(), Put(g_ls_gs, 0x160, 0x40000004ull | 1ull << 10), LsPress(), step(2);
    const bool refused = !g_ls_yes && g_ls_no == 1 && !SaveWaits() && g_leave.failed && g_leave.phase == LeavePhase::Idle && !g_ls_build[0][0x3CC];
    LsFresh(), LsOpens(), LsPress(), step(2), LsJob(4), step(), LsJob(6, 2), step(2);
    const bool failed = !g_ls_yes && g_ls_no == 1 && g_ls_queued == 1 && !g_leave.open && !g_ls_build[0][0x3CC];
    LsOpens();
    const bool then_says = g_ls_texts == 1;
    LsPress(), step(2);
    const bool then_leaves = g_ls_yes == 1 && g_ls_queued == 1;
    LsFresh(), LsOpens(), LsPress(), step(2), LsJob(2), step(), LsJob(2, 3), step(2);
    const bool again = g_ls_queued == 2 && !g_ls_no && !g_ls_yes;
    LsJob(3), step(), LsJob(3, 3), step(2);
    const bool dropped = again && !g_ls_yes && g_ls_no == 1;
    Check(refused && failed && dropped, "disconnect: refused, failed or dropped, he stays in the game and his buildings are as before; an earlier good save is not taken for this one");
    Check(then_says && then_leaves, "disconnect: after a failed save the next question says it, and its yes leaves");
    LsFresh(), LsOpens(), LsPress(), step(2), LsJob(4), step(), LsJob(6, 2), step(2);
    LsOpens(), LsOpens();
    const bool says_once = g_ls_texts == 1;
    LsPress(), step(3);
    Check(says_once && !g_ls_yes && g_ls_queued == 2, "disconnect: a failed save is said once; the question after that one saves again");

    LsFresh(), LsOpens(), LsPress(), step(2), LsJob(3), step(), g_ls_q[0x28] = 0, step(2);
    const bool marked = g_ls_marks_at_write[0] == 1 && g_ls_build[0][0x3CC] == !guard && !g_ls_yes && !g_leave.open;
    LsJob(6, 1), step(2);
    Check(marked && !g_ls_build[0][0x3CC] && !g_ls_yes && !g_ls_no && g_leave.phase == LeavePhase::Idle && !g_leave.failed, "disconnect: taken back while it saves, he stays; his buildings stay out of what is written, and unmarked after it");

    LsFresh(), LsOpens(), LsPress(), step(2), LsJob(4), step(), LsSeconds(19), step();
    const bool patient = !g_ls_no && g_leave.phase == LeavePhase::Save;
    LsSeconds(2), step();
    const bool slow = patient && g_ls_no == 1 && !g_ls_yes && g_ls_build[0][0x3CC] == !guard;
    LsFresh(), g_builds.his[1].number_here = 502, LsOpens(), LsPress(), step(3);
    const bool coming = !SaveWaits() && !g_ls_queued && !g_ls_no;
    g_ls_numbers[1] = 502, step(2);
    const bool came_in = g_ls_queued == 1 && g_ls_marks_at_queue[1] == !guard;
    LsJob(3);
    const bool came = came_in && g_ls_marks_at_write[1] == 1;
    LsFresh(), g_builds.his[1].number_here = 502, LsOpens(), LsPress(), LsSeconds(4), step(2);
    const bool never = !g_ls_queued && g_ls_no == 1 && g_leave.failed;
    Check(slow, "disconnect: after 20 s without an end he stays in the game");
    Check(coming && came && never, "disconnect: a building of his still on its way is waited for; if it never comes, nothing is saved");
    LsFresh(), LsOpens(), LsPress(), g_copy.holds = 1, step(3);
    const bool kept_waiting = !SaveWaits() && !g_ls_queued && !g_ls_no;
    g_copy.holds = 0, step(2);
    const bool goes_then = g_ls_queued == 1;
    LsFresh(), LsOpens(), LsPress(), g_copy.holds = 1, LsSeconds(4), step(2), g_copy.holds = 0;
    Check(kept_waiting && goes_then && g_ls_queued == 1, "disconnect: it waits while a copy has a save of the game open, three seconds at most");
    LsFresh(), g_ls_build[0][0x3CC] = 1, g_builds.his[1].number_here = 777, g_builds.his[1].stood = true, LsOpens(), LsPress(), step(2), LsJob(4);
    const bool not_mine = g_ls_queued == 1 && !g_ls_marks_at_write[2];
    LsJob(6, 2), step(2);
    Check(not_mine && g_ls_build[0][0x3CC] == 1 && !g_ls_build[2][0x3CC] && g_leave.phase == LeavePhase::Idle, "disconnect: the game's own mark stays on, and a building of mine is never marked");

    if (guard) {
        void* const materials_was = g_materials.writer.call_original;
        g_materials.writer.call_original = reinterpret_cast<void*>(+[](void*, BYTE*) {});
        int saved = 0;
        for (int way = 0; way < 2; ++way) {
            LsFresh(), GuardToo(501), (way ? (void)(g_materials.on = false) : (void)(g_materials.dead = 1)), LsOpens(), LsPress(), step(2), LsJob(3);
            if (!way) MaterialsOutHook(nullptr, nullptr);
            const LONG before = g_events_written;
            g_event_count = 0;
            LeaveStep(), LsJob(4), step(), LsJob(6, 1), step(2);
            bool tells = false;
            for (LONG i = before; i < g_events_written; ++i) tells = tells || strstr(g_events[i % kEvents], "raw materials");
            saved += g_ls_yes == 1 && !g_ls_no && !g_leave.failed && tells;
            g_materials.on = true, g_materials.dead = 0;
        }
        g_materials.writer.call_original = materials_was;
        Check(saved == 2, "disconnect: the guard of the raw materials is broken or not in: it saves all the same, and the log says what may be in it");
        LsFresh(), LsOpens(), LsPress(), step(2), g_guard.no_room = 1, LsJob(3), LeaveStep();
        const bool stopped = Rd<int>(g_ls_job, 0x10) == 2 && g_ls_job[0x154] == 1 && !g_ls_yes && g_ls_no == 1 && g_leave.failed && g_leave.phase == LeavePhase::Tidy;
        const int two = 2, buffer = 1;
        memcpy(g_ls_job + 8, &two, 4), memcpy(g_ls_job + 0x34, &buffer, 4);
        void* const move_was = Rd<void*>(img, 0x2C16B48);
        SetGlobal(0x2C16B48, reinterpret_cast<const void*>(&memmove)), g_sg_thread.In();
        reinterpret_cast<void (*)(BYTE*)>(img + 0x6BB890)(g_ls_holder + 0x298);
        g_sg_thread.Out(), SetGlobal(0x2C16B48, move_was);
        const bool thrown = Rd<int>(g_ls_holder, 0x340) == 0 && Rd<int>(g_ls_holder, 0x378) == 1 && Rd<int>(g_ls_job, 8) == 1;
        g_ls_job[0x154] = 0, g_guard.no_room = 0, step(2), LsOpens();
        const bool says_so = g_leave.phase == LeavePhase::Idle && g_ls_texts == 1 && !strcmp(g_ls_text, "Your progress could not be saved. Your last save is kept.");
        if (!stopped || !thrown || !says_so) printf("  disconnect: stopped %d, thrown %d (jobs %d, buffer %d), says %d\n", stopped, thrown, Rd<int>(g_ls_holder, 0x340), Rd<int>(g_ls_holder, 0x378), says_so);
        Check(stopped && thrown && says_so, "disconnect: something of his that could not be left out, and the save is thrown away before it reaches the disk; he stays and is told");
        LsFresh(), LsOpens(), LsPress(), step(2), g_guard.no_room = 1, LsJob(4), LeaveStep();
        const bool too_late = Rd<int>(g_ls_job, 0x10) == 4 && !g_ls_job[0x154] && g_ls_no == 1 && !g_ls_yes && g_leave.failed;
        LsFresh(), LsOpens(), LsPress(), step(2), g_ls_written = 1, LsJob(4), step(), LsJob(6, 1), step(2);
        const bool passed_by = !g_ls_yes && g_ls_no == 1 && g_leave.failed && !GuardReady();
        Check(too_late && passed_by, "disconnect: too late to stop it, or the game wrote past the guard: it does not say that all went well");
        {
            const LONG away_was = g_place.away;
            const auto ship = [&](int parts, int state) {
                LsFresh(), g_place.away = 1, LsOpens(), LsPress(), step(2);
                g_place.facts = parts > 0, g_place.managers = parts > 1, g_place.records = parts > 2;
                LsJob(state), LeaveStep();
                const bool drops = Rd<int>(g_ls_job, 0x10) == 2 && g_ls_job[0x154] == 1 && g_ls_no == 1 && !g_ls_yes && g_leave.failed;
                g_ls_job[0x154] = 0;
                if (!drops && g_leave.phase == LeavePhase::Save) LsJob(4), step(), LsJob(6, 1), step(2);
                return drops ? 1 : g_ls_yes == 1 ? 2 : 3;
            };
            const int whole_ship = ship(3, 3), two_of_three = ship(2, 3), none_used = ship(0, 3), late = ship(0, 4);
            g_place.away = away_was, ShipSaveBegins(), LsFresh();
            if (whole_ship != 2 || two_of_three != 1 || none_used != 1 || late != 3) printf("  disconnect: with the ship away %d %d %d %d\n", whole_ship, two_of_three, none_used, late);
            Check(whole_ship == 2 && two_of_three == 1 && none_used == 1 && late == 3, "disconnect: his ship is at the host's place: a save that did not get his own place in all three parts never reaches the disk");
        }
        LsFresh();
        g_guard.writer.call_original = writer_was, OpenGuard();
        SgIn(), SgMake(true), g_ls_real = true;
        g_builds.manager = g_sg_world.m, g_builds.given = 40, g_guard.numbers = 0;
        for (int i = 0; i < 2; ++i) g_builds.his[i].number_here = kSgHis + i, g_builds.his[i].stood = true;
        g_builds.gone[0] = {kSgHis3, 0, 0};
        LsOpens(), LsPress(), step(2);
        const bool before = !SgMarks() && g_ls_queued == 1;
        LsJob(4), step(2), LsJob(6, 1), step(2);
        const bool whole = before && g_ls_yes == 1 && g_sg_n > 0x100000 && !SgTraces() && !SgMarks() && SgAsBefore() && g_guard.left_out == 3;
        g_ls_real = false, SgOut(), CloseGuard(), g_guard.on = true, g_guard.writer.call_original = reinterpret_cast<void*>(&LsWriter);
        Check(whole, "disconnect: with the game's own writer, from the press to the title: nothing of his in the save, and no mark on him afterwards");
    } else {
        LsFresh(), g_ls_numbers[1] = 503, LsOpens(), GuardToo(503), LsPress(), step(2);
        const bool told_one = g_ls_queued == 1 && g_ls_marks_at_queue[1] == 1 && g_ls_marks_at_queue[0] == 1;
        LsJob(4), step(), LsJob(6, 2), step(2);
        Check(told_one && !g_ls_build[1][0x3CC] && !g_ls_build[0][0x3CC], "disconnect: a building that another file told the save guard is marked too, and unmarked again");
        alignas(8) static BYTE aside[0x420], game[0x400];
        static uint64_t aside_name = 2ull << 56 | 0x2B00;
        static BYTE* aside_at = aside;
        const int aside_number = 0x2B00;
        memset(aside, 0, sizeof(aside)), aside[0x30] = 2, aside[0x3C8] = 1, memcpy(aside + 0x70, &aside_number, 4), Put(aside, 0x68, aside_name);
        memcpy(game + 0x30, &one, 4), Put(game, 0x38, reinterpret_cast<uint64_t>(&aside_name)), Put(game, 0x48, reinterpret_cast<uint64_t>(&aside_at));
        BYTE tell_was[14];
        memcpy(tell_was, img + kSameTell, 14), StandIn(kSameTell, reinterpret_cast<const void*>(&LsNothing));
        LsFresh(), SetGlobal(kBuildings, game), LsOpens(), LsPress(), LeaveStep();
        const bool is_back = !aside[0x3C8] && !g_ls_queued;
        PutBack(img + kSameTell, tell_was, 14), step();
        Check(is_back && g_ls_queued == 1, "disconnect: without the save guard's hooks, what was put aside in the other's world is back before the game is asked to save");
        SetGlobal(kBuildings, g_ls_m);
        static BYTE tower[0x40];
        const uint64_t name = 0x1Full << 56 | 5ull << 41 | 77, no_tower = ~0ull;
        void* const tower_was = Rd<void*>(img, kTowers);
        SetGlobal(kTowers, tower);
        LsFresh(), Put(g_ls_build[0], 0x68, name), memcpy(tower + 0x10, &name, 8), LsOpens(), LsPress(), step(2);
        const bool not_saved = !g_ls_queued && !SaveWaits() && g_ls_no == 1 && !g_ls_yes && g_leave.failed && !g_ls_build[0][0x3CC];
        LsOpens();
        const bool told = g_ls_texts == 1;
        LsFresh(), memcpy(tower + 0x10, &no_tower, 8), LsOpens(), LsPress(), step(2);
        const bool else_saved = g_ls_queued == 1;
        SetGlobal(kTowers, tower_was), Put(g_ls_build[0], 0x68, 0);
        Check(not_saved && told && else_saved, "disconnect: a list of the game names a building of his: nothing is saved, he stays and is told; without that it saves");
    }
    if (guard) {
        LsFresh(), LsOpens(), LsPress(), step(2), g_guard.no_room = 1, LsJob(2), ++g_ls_written, BuildWriterHook(nullptr, nullptr), LeaveStep();
        const bool holds_on = g_leave.phase == LeavePhase::Save && Rd<int>(g_ls_job, 0x10) == 2 && !g_ls_job[0x154] && !g_ls_no;
        LsJob(3), LeaveStep();
        const bool then_stops = Rd<int>(g_ls_job, 0x10) == 2 && g_ls_job[0x154] == 1 && g_ls_no == 1 && !g_ls_yes;
        g_ls_job[0x154] = 0, g_guard.no_room = 0;
        Check(holds_on && then_stops, "disconnect: something of his could not be left out, seen while the save is still being put together: it waits, and then throws it away");
    }
    {
        static BYTE trash[0xF0];
        static BYTE* carriers[1] = {trash};
        BYTE* const cargo_was = Global(kCargoManager);
        void* const cargo_writer = g_cargo_gate.writer.call_original;
        const auto no = +[](BYTE*) -> int { return 0; };
        const auto writes = +[](void*, BYTE*) {};
        BYTE busy_was[14], count_was[14];
        memcpy(busy_was, img + 0x11CA860, 14), memcpy(count_was, img + 0x11994B0, 14), StandIn(0x11CA860, reinterpret_cast<const void*>(no)), StandIn(0x11994B0, reinterpret_cast<const void*>(no));
        SetGlobal(kCargoManager, g_ck_mgr), g_cargo_gate.writer.call_original = reinterpret_cast<void*>(writes);
        const auto cargo = [&] {
            LsFresh(), GateEmpties(g_cargo_gate), g_cargo_gate.dead = 0, CsWorld();
            trash[0x10] = 18, memcpy(g_ck_mgr + 0x24268, &one, 4), Put(g_ck_mgr, 0x24270, reinterpret_cast<uint64_t>(carriers));
            const bool ok = CargoGateToo(CsId(12), CsHash(12));
            CargoGateStep(g_cargo_gate, false), LsOpens(), LsPress();
            return ok;
        };
        const auto thrown = [&] { const bool is = Rd<int>(g_ls_job, 0x10) == 2 && g_ls_job[0x154] == 1 && g_ls_no == 1 && !g_ls_yes && g_leave.failed; return g_ls_job[0x154] = 0, is; };
        const bool there = cargo();
        step(3);
        const bool stays = there && !SaveWaits() && !g_ls_queued && !g_ls_no && g_leave.phase == LeavePhase::Clear;
        CsEmpty(12), CargoGateStep(g_cargo_gate, false), step(2);
        const bool went = g_ls_queued == 1;
        LsJob(4), step(), LsJob(6, 1), step(2);
        Check(stays && went && g_ls_yes == 1, "disconnect: cargo of his that is still here is waited for; when it has gone he saves and leaves");
        cargo(), step(2), LsSeconds(4), step(2);
        const bool asks = g_ls_queued == 1 && !g_ls_no;
        LsJob(3), CargoWriterHook(nullptr, nullptr), step(), LsJob(4), step(), LsJob(6, 1), step(2);
        Check(asks && g_ls_yes == 1 && g_cargo_gate.calls == 1 && !g_cargo_gate.leaks, "disconnect: if it does not go, he saves all the same, and the gate keeps it out");
        cargo(), step(2), LsSeconds(4), step(2), Put(g_cs_off, 0, CsId(12));
        LsJob(2), CargoWriterHook(nullptr, nullptr), LeaveStep();
        const bool holds_on = g_leave.phase == LeavePhase::Save && Rd<int>(g_ls_job, 0x10) == 2 && !g_ls_no;
        LsJob(3), LeaveStep();
        const bool dropped_it = thrown();
        const int no_job = 0;
        memcpy(g_ls_holder + 0x340, &no_job, 4), step(2), LsOpens();
        if (!holds_on || !dropped_it || g_ls_texts != 1) printf("  disconnect: cargo: holds on %d, dropped %d, says %d, leaks %ld (%s)\n", holds_on, dropped_it, g_ls_texts, g_cargo_gate.leaks, g_cargo_gate.leak);
        Check(holds_on && dropped_it && g_ls_texts == 1, "disconnect: cargo of his that could not be left out, and the whole save is thrown away before it reaches the disk; he stays and is told");
        cargo(), step(2), LsSeconds(4), step(2), Put(g_cs_off, 0, CsId(12)), CargoWriterHook(nullptr, nullptr), LsJob(4), LeaveStep();
        const bool late_one = Rd<int>(g_ls_job, 0x10) == 4 && g_ls_no == 1 && !g_ls_yes && g_leave.failed;
        cargo(), step(2), LsSeconds(4), step(2), LsJob(4), step(), LsJob(6, 1), step(2);
        const bool past = !g_ls_yes && g_ls_no == 1 && g_leave.failed;
        Check(late_one && past, "disconnect: too late to stop it, or the game wrote past the cargo gate: it does not say that all went well");
        cargo(), g_cargo_gate.dead = 1, step(2), LsSeconds(4), step(2);
        Check(!g_ls_queued && !SaveWaits() && g_ls_no == 1 && g_leave.failed, "disconnect: the cargo gate is off and cargo of his is there: nothing is saved, he stays");
        const auto parked = [&] {
            LsFresh(), GateEmpties(g_cargo_gate), g_cargo_gate.dead = 0, CsWorld();
            trash[0x10] = 18, memcpy(g_ck_mgr + 0x24268, &one, 4), Put(g_ck_mgr, 0x24270, reinterpret_cast<uint64_t>(carriers));
            const double lay[3] = {1, 2, 3};
            const float turned[9] = {1, 0, 0, 0, 1, 0, 0, 0, 1};
            ParkNote(0, CsId(6), lay, turned), LsOpens(), LsPress();
        };
        parked(), step(3);
        const bool waits_for_mine = !SaveWaits() && !g_ls_queued && g_leave.phase == LeavePhase::Clear;
        ParkNote(0, 0, nullptr, nullptr), step(2);
        Check(waits_for_mine && g_ls_queued == 1, "disconnect: what he carries of mine lies in my world again before the save is asked for");
        parked(), step(2), LsSeconds(4), step(2);
        const bool asks_too = g_ls_queued == 1 && !g_ls_no;
        parked(), g_cargo_gate.dead = 1, step(2), LsSeconds(4), step(2);
        Check(asks_too && !g_ls_queued && !SaveWaits() && g_ls_no == 1 && g_leave.failed, "disconnect: if it does not come back he saves all the same, through the gate; without the gate nothing is saved");
        ParkNote(0, 0, nullptr, nullptr);
        GateEmpties(g_cargo_gate), g_cargo_gate.dead = 0, g_cargo_gate.gone = 0, CargoMayBeSaved(), g_cargo_gate.ever_calls = g_cargo_gate.ever_leaks = g_cargo_gate.ever_held = 0;
        g_cargo_gate.writer.call_original = cargo_writer, SetGlobal(kCargoManager, cargo_was), PutBack(img + 0x11CA860, busy_was, 14), PutBack(img + 0x11994B0, count_was, 14);
    }
    {
        LsFresh(), LsOpens();
        void* const ui = Rd<void*>(img, kUiHolder);
        SetGlobal(kUiHolder, reinterpret_cast<const void*>(0x10)), LsPress(), SetGlobal(kUiHolder, ui);
        const bool stays = g_leave_dead && !g_ls_yes && g_ls_no == 1 && !g_leave.open;
        LsOpens();
        const bool says_it = g_ls_texts == 1 && !strcmp(g_ls_text, "Your progress could not be saved. Your last save is kept.");
        LsPress();
        const bool goes = g_ls_yes == 1 && !g_ls_queued;
        g_leave_dead = 0;
        Check(stays && says_it && goes, "disconnect: a fault in it keeps him in the game; the next question says that nothing is saved, and its yes leaves");
    }
    Check(!g_ls_wrong && !g_leave_dead, "disconnect: the game's functions got what they expect, and nothing of it broke");
    }

    g_saves_alone = alone_was, g_saves_together = together_was;
    CloseLeave();
    for (const Kept& k : kept) PutBack(img + k.at, k.was, 14);
    for (int i = 0; i < 11; ++i) SetGlobal(globals[i], global_was[i]);
    g_echo.save_queue.call_original = queue_was;
    g_body.entity = entity_was, g_body.leaving = leaving_was, g_two_pcs = two_was, g_pair.open = open_was, g_echo.on_title = title_was, g_time_ahead = ahead_was, g_echo.off = off_was;
    g_guard.writer.call_original = writer_was, g_guard.on = true, g_guard.dead = g_guard.leaks = 0, g_guard.numbers = 0, g_guard.manager = nullptr;
    g_builds.manager = manager_was, g_builds.given = given_was;
    g_builds.his[0] = his_was[0], g_builds.his[1] = his_was[1], g_builds.gone[0] = gone_was;
    g_leave = {}, free(clock);
    g_event_left_out = g_event_count = 0;
}
