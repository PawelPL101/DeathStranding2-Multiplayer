#pragma once

namespace ds2coop {

constexpr uint32_t kSaveManager = 0x623E538;
constexpr uint32_t kSaveHolder = 0x623E338;
constexpr uint32_t kUiHolder = 0x623EBF8;
constexpr uint32_t kSaveAsk = 0xB64410;
constexpr uint32_t kSaveForget = 0xB5CD30;
constexpr uint32_t kFindPart = 0x843BF0;
constexpr uint32_t kAskTitle = 0x14D6A40, kSayYes = 0x14D7B40, kSayNo = 0x14D7CE0;
constexpr uint32_t kYesBox = 0x14D8120;
constexpr uint32_t kYesJump = 0x14E7090;
constexpr uint32_t kQuestionText = 0x14A0840;
constexpr WORD kLeaveOptions = 1 | 2 | 0x40;
constexpr uint32_t kGoTitle = 0x70A100;
constexpr BYTE kGoTitleCode[] = {0x48, 0x89, 0x5C, 0x24, 0x08, 0x48, 0x89, 0x74, 0x24, 0x10, 0x57, 0x48, 0x83, 0xEC, 0x50, 0x48};
inline bool CanGoTitle() { return !memcmp(g_echo.base + kGoTitle, kGoTitleCode, sizeof(kGoTitleCode)); }
inline void GoTitle() { Call<void>(kGoTitle, static_cast<BYTE>(1), static_cast<BYTE>(1), static_cast<BYTE>(0)); }
constexpr char kNotSaved[] = "Your progress could not be saved. Your last save is kept.";
constexpr char kNotSavedNow[] = "Your progress can't be saved right now. Get out of vehicles, water and danger first, or leave now and keep your last save.";
constexpr char kNotSavedRoom[] = "You're in another player's Private Room. Go to the surface to save your progress, or leave now and keep your last save.";
constexpr char kWillSave[] = "Your progress will be saved, and you will return to the title screen.";
constexpr int kSaveLimit = 20, kClearLimit = 3;

struct SaveRequest {
    BYTE kind, spare1;
    WORD options;
    uint32_t who;
    BYTE none[0x28];
    BYTE type, slot, spare2[2];
    int one;
    BYTE rest[0xC8];
    uint32_t three;
    BYTE end[0x1C];
};
static_assert(offsetof(SaveRequest, type) == 0x30 && offsetof(SaveRequest, one) == 0x34 && offsetof(SaveRequest, three) == 0x100 && sizeof(SaveRequest) == 0x120);

inline BYTE* PauseQuestion() {
    BYTE* const holder = Global(kUiHolder);
    BYTE* const ui = holder ? Rd<BYTE*>(holder, 0) : nullptr;
    if (!ui) return nullptr;
    BYTE key = 0x13;
    const int at = Call<int>(kFindPart, ui + 0x19C0, &key);
    return at < 0 ? nullptr : Rd<BYTE*>(Rd<BYTE*>(ui, 0x19C0), static_cast<size_t>(at) * 0x18);
}
inline bool TitleAsked() {
    const BYTE* const q = PauseQuestion();
    return q && q[0x28] == 3;
}
inline void ShipSaveBegins();
inline bool ShipSaveBad();
inline bool ShipSaveWaited();
inline bool ShipSaveJudge(int state);
inline bool ShipRefusesSave();
constexpr uint32_t kSamStands = 0xDA12B0;
inline bool RoomOfHis() {
    if (!(g_echo.s.bits0 & (1ll << 3))) return false;
    const double* const me = Call<const double*>(kSamStands);
    for (const Build& e : g_builds.his)
        if (me && e.state && e.number_here && e.record[0] == 2 && fabs(Rd<double>(e.record, 0x10) - me[0]) < 15 && fabs(Rd<double>(e.record, 0x18) - me[1]) < 15) return true;
    return false;
}
inline uint64_t WhatRefuses() {
    BYTE* const m = Global(kSaveManager);
    if (!m || !g_echo.unsave_mask.call_original) return ~0ull;
    if (RoomOfHis() || ds2more::OthersRoom(kSeat) || ds2more::g_story_visits) return 1ull << 63;
    if (ShipRefusesSave()) return 1ull << 63;
    alignas(16) uint64_t allow[5] = {8ull | 3ull << 57 | 1ull << 60, 0, 8, 0, 0}, why = 0;
    reinterpret_cast<uint64_t* (*)(void*, uint64_t*, const void*)>(g_echo.unsave_mask.call_original)(m, &why, allow);
    return why & Rd<uint64_t>(m, 0x20);
}
inline int g_hidden[kGuardRoom] = {}, g_hidden_now = 0;
inline int HideHisBuilds(Builds& b, bool hide) {
    BYTE* const m = Global(kBuildings);
    int coming = 0;
    if (!m) return 0;
    const auto set = [&](BYTE* o, int number, bool on) {
        auto* const lock = reinterpret_cast<SRWLOCK*>(o + 0x380);
        AcquireSRWLockExclusive(lock);
        const bool was = o[0x3CC] != 0;
        o[0x3CC] = on;
        ReleaseSRWLockExclusive(lock);
        if (on && !was) g_hidden[g_hidden_now++] = number;
    };
    if (!hide) {
        while (g_hidden_now) {
            const int number = g_hidden[--g_hidden_now];
            BYTE* const o = Call<BYTE*>(kBuildFind, m, number);
            if (o && o[0x30] == 2) set(o, number, false);
        }
        return 0;
    }
    const auto mark = [&](int number, bool made) {
        if (!number) return;
        BYTE* const o = Call<BYTE*>(kBuildFind, m, number);
        if (!o) return void(coming += !made);
        if (!GuardReady() && o[0x30] == 2 && g_hidden_now < kGuardRoom) set(o, number, true);
    };
    for (const Build& e : b.his) mark(e.number_here, e.stood);
    for (const BuildGone& g : b.gone) mark(g.number, true);
    for (int i = 0; i < g_standing.lefts; ++i) mark(g_standing.left[i], true);
    for (int i = 0; !GuardReady() && i < g_guard.numbers; ++i) mark(g_guard.number[i].number, true);
    return coming;
}

inline bool SaveJobRuns() {
    const BYTE* const h = Global(kSaveHolder);
    return h && Rd<int>(h, 0x340) > 0;
}
inline bool SaveWaits() {
    const BYTE* const m = Global(kSaveManager);
    return m && Rd<BYTE>(m, 0x130) != 0xFF;
}
inline bool SaveIsMade() {
    BYTE* const h = Global(kSaveHolder);
    const BYTE* const job = SaveJobRuns() ? Rd<BYTE*>(Rd<BYTE*>(h, 0x348), 0) : nullptr;
    return job && Rd<int>(job, 0x10) < 3;
}
inline int SaveJobAt() {
    const BYTE* const job = SaveJobRuns() ? Rd<const BYTE*>(Rd<const BYTE*>(Global(kSaveHolder), 0x348), 0) : nullptr;
    return job ? Rd<int>(job, 0x10) : 0;
}
inline bool DropSave() {
    BYTE* const h = Global(kSaveHolder);
    BYTE* const job = SaveJobRuns() ? Rd<BYTE*>(Rd<BYTE*>(h, 0x348), 0) : nullptr;
    if (!job || Rd<void*>(h, 0x368) || InterlockedCompareExchange(reinterpret_cast<volatile LONG*>(job + 0x10), 2, 3) != 3) return false;
    return job[0x154] = 1, true;
}
inline void LeaveEnds(LeaveSave& s, const char* why, bool failed) {
    s.open = false, s.failed = failed && !s.by_itself, s.phase = LeavePhase::Tidy;
    if (!s.passed && SaveWaits() && s.asked) Call<void>(kSaveForget, Global(kSaveManager) + 0x100);
    Event("disconnect: %s", why);
    if (failed && !s.by_itself && TitleAsked()) Call<void>(kSayNo, s.menu);
}
inline void LeaveNow(LeaveSave& s) {
    s.open = false, s.failed = s.told = false, s.phase = LeavePhase::Gone, s.since = Now();
    if (s.by_itself) return s.title ? s.title() : GoTitle();
    Call<void>(kSayYes, s.menu);
}
inline bool LeaveBegins(LeaveSave& s) {
    if (s.phase != LeavePhase::Idle || !CanGoTitle()) return false;
    s.menu = nullptr, s.thread = 0, s.since = Now(), s.passed = s.saw = s.asked = s.failed = s.told = false, s.top = 0, s.by_itself = true;
    s.phase = LeavePhase::Clear;
    Event("disconnect: the session is over: the game saves, then it goes to the title");
    return true;
}
inline bool LeavePressed(LeaveSave& s, BYTE* menu, bool together) {
    if (!together || !TitleAsked()) return false;
    if (s.phase == LeavePhase::Gone) return false;
    if (ds2more::g_story_visits) {
        if (!InterlockedExchange(&ds2more::g_story_leave, 1)) Event("disconnect: pressed in the host's story: home first, then the game saves");
        Call<void>(kSayNo, menu);
        return true;
    }
    if (s.phase != LeavePhase::Idle) return true;
    if (s.told) return Event("disconnect: leaves without a save, as the question said"), s.told = s.failed = false, s.phase = LeavePhase::Gone, s.since = Now(), false;
    s.by_itself = false, s.menu = menu, s.thread = GetCurrentThreadId(), s.since = Now(), s.passed = s.saw = s.asked = false, s.top = 0;
    s.phase = LeavePhase::Clear;
    Event("disconnect: pressed, the game saves first");
    return true;
}
inline void LeaveStep(LeaveSave& s) {
    if (s.phase == LeavePhase::Idle) return;
    const LONG64 now = Now();
    const double waited = static_cast<double>(now - s.since) / static_cast<double>(g_echo.freq);
    if (g_echo.on_title && s.phase == LeavePhase::Gone && !g_lan.button) PairStays();
    if (g_echo.on_title) return void((s.phase = LeavePhase::Idle, s.open = s.failed = s.told = false));
    if (s.phase == LeavePhase::Gone) {
        if (waited <= 90) PairGoes();
        else s.phase = LeavePhase::Idle, HideHisBuilds(g_builds, false), ds2more::OthersShow(kSeat), PairStays();
        return;
    }
    if (s.phase == LeavePhase::Tidy) {
        if (!SaveJobRuns()) HideHisBuilds(g_builds, false), ds2more::OthersShow(kSeat), s.phase = LeavePhase::Idle;
        return;
    }
    if (!s.by_itself && !TitleAsked()) return LeaveEnds(s, "taken back, he stays", false);
    if (s.phase == LeavePhase::Clear) {
        if (ds2more::g_story_visits) return LeaveEnds(s, "NOT SAVED: the host's story is loaded here", true);
        if (CopyHolds() && waited < kClearLimit) return;
        GuardNumbers();
        const int coming = HideHisBuilds(g_builds, true);
        ShipSaveBegins();
        SameLeaves();
        const char* const others = ds2more::OthersClear(kSeat, waited >= kClearLimit);
        if (others && waited < kClearLimit) return;
        if (others) return LeaveEnds(s, others, true);
        if (SeatHolds() && waited < kClearLimit) return;
        if (SeatHolds()) return LeaveEnds(s, "NOT SAVED: my Sam was still in his truck", true);
        if (RidesStandStill() && waited < kClearLimit) return;
        if (RidesStandStill() && !RidesKeptOut()) return LeaveEnds(s, "NOT SAVED: a vehicle of his was still there", true);
        const bool busy = SaveJobRuns() || SaveWaits(), body = g_body.entity || g_body.leaving;
        if ((coming || busy || body) && waited < kClearLimit) return;
        if (CargoStandIns() && waited < kClearLimit) return;
        if (CargoParked() && waited < kClearLimit) return;
        if (coming || busy) return LeaveEnds(s, coming ? "NOT SAVED: a building of his was still on its way" : "NOT SAVED: another save was still running", true);
        if (!GuardReady() && SideListsNameHim()) return LeaveEnds(s, "NOT SAVED: a list of the game still names a building of his", true);
        if (!CargoMayBeSaved()) return LeaveEnds(s, "NOT SAVED: cargo of his is still here and could not be kept out", true);
        g_guard.leaks = g_guard.calls = 0, s.guarded = GuardReady();
        BYTE* const m = Global(kSaveManager);
        if (!m) return LeaveEnds(s, "NOT SAVED: no save manager", true);
        alignas(16) SaveRequest r = {};
        r.kind = 1, r.options = kLeaveOptions, r.who = 0x1D0D8B5, r.type = 4, r.slot = 0xFF, r.one = 1, r.three = 3;
        s.open = s.asked = true, s.phase = LeavePhase::Save, s.since = now;
        Call<void>(kSaveAsk, m, &r);
        if (!SaveWaits()) return LeaveEnds(s, "NOT SAVED: the game refused", true);
        return Event("disconnect: the game took the request%s", body ? " (the other Sam was not quite gone)" : "");
    }
    const BYTE* const h = Global(kSaveHolder);
    for (int i = 0; ShipSaveWaited() && SaveJobAt() == 2 && i < 3000; ++i) Sleep(1);
    ShipSaveJudge(SaveJobAt());
    if (ShipSaveBad()) InterlockedIncrement(&g_guard.leaks);
    if (ds2more::OthersLeak(kSeat)) InterlockedIncrement(&g_guard.leaks);
    for (int i = 0; g_guard.leaks && SaveIsMade() && i < 300; ++i) Sleep(1);
    if (g_guard.leaks && !SaveIsMade()) return LeaveEnds(s, DropSave() ? "NOT SAVED: something of his could not be left out, the game threw the save away" : "something of his could not be left out, and THE SAVE HOLDS IT: it was too late to stop it", true);
    for (int i = 0; CargoLeaks() && SaveIsMade() && i < 300; ++i) Sleep(1);
    if (CargoLeaks() && !SaveIsMade()) return LeaveEnds(s, DropSave() ? "NOT SAVED: cargo of his could not be left out, the game threw the save away" : "cargo of his could not be left out, and THE SAVE HOLDS IT: it was too late to stop it", true);
    if (SaveJobRuns()) {
        s.saw = true;
        const BYTE* const job = Rd<BYTE*>(Rd<BYTE*>(h, 0x348), 0);
        if (job && Rd<int>(job, 0x10) > s.top) s.top = Rd<int>(job, 0x10);
    } else if (!SaveWaits()) {
        if (s.passed && s.saw && s.top >= 4 && Rd<BYTE>(h, 0x42B) == 1) {
            if (!s.by_itself && GetCurrentThreadId() != s.thread && waited < kSaveLimit) return;
            if (s.guarded && !g_guard.calls && Global(kBuildings)) {
                InterlockedExchange(&g_guard.dead, 1);
                return LeaveEnds(s, "the save guard was passed by: THE SAVE MAY HOLD HIS BUILDINGS", true);
            }
            if (CargoPassedBy()) return LeaveEnds(s, "the cargo gate was passed by: THE SAVE MAY HOLD HIS CARGO", true);
            if (s.guarded) Event("save guard: left out %d buildings of his, %d things on them and %d names in lists, in %.2f ms; marks left on: %d", g_guard.left_out, g_guard.parts, g_guard.named, g_guard.ms, g_guard.still_marked);
            LeaveHolds();
            Event("disconnect: SAVED in %.1f s, now to the title", waited);
            return LeaveNow(s);
        }
        char why[96];
        _snprintf_s(why, _TRUNCATE, "NOT SAVED: %s (job seen %d, as far as %d)", s.passed ? "it was not written" : "the game refused while it waited", s.saw, s.top);
        return LeaveEnds(s, why, true);
    }
    if (waited > kSaveLimit) LeaveEnds(s, "NOT SAVED: it took too long", true);
}

constexpr uint32_t kPauseStep = 0x14D64F0;
struct LeaveHooks { Patch8 yes, box, title; uint64_t step = 0; bool on = false, stepped = false; };
inline LeaveHooks g_leave_hooks;
inline volatile LONG g_leave_dead = 0;
inline void YesHook(BYTE* menu) {
    bool held = false;
    const bool was_dead = g_leave_dead != 0;
    if (!g_echo.off) Guarded(&g_leave_dead, "the save on Disconnect", [&] { held = LeavePressed(g_leave, menu, SavesOnLeaving()); });
    if (g_leave_dead) g_leave.open = held = false;
    if (g_leave_dead && !was_dead) return Call<void>(kSayNo, menu);
    if (!held) Call<void>(kSayYes, menu);
}
inline void YesBoxHook(BYTE* listener) { YesHook(Rd<BYTE*>(listener, 0x10)); }
inline void SayInQuestion(const char* words) {
    BYTE* text = g_echo.base + kNoText;
    Call<void>(kSetText, &text, words, static_cast<int>(strlen(words)));
    Call<void>(kQuestionText, Rd<BYTE*>(Global(kUiHolder), 0), &text);
}
inline void AskTitleHook(BYTE* menu) {
    Call<void>(kAskTitle, menu);
    if (g_echo.off) return;
    if (g_leave_dead) {
        static volatile LONG broke = 0;
        return Guarded(&broke, "the words of Disconnect", [] {
            if (!SavesOnLeaving() || !TitleAsked()) return;
            SayInQuestion(kNotSaved);
        });
    }
    Guarded(&g_leave_dead, "the save on Disconnect", [&] {
        LeaveSave& s = g_leave;
        if (s.phase != LeavePhase::Idle) return;
        s.told = false;
        if (!SavesOnLeaving() || !TitleAsked()) return;
        const uint64_t why = s.failed || ds2more::g_story_visits ? 0 : WhatRefuses();
        if (!s.failed && !why) return SayInQuestion(kWillSave);
        Event("disconnect: the question says that it cannot save (%s, reasons %llX)", s.failed ? "the last try failed" : "the game would refuse", why);
        SayInQuestion(s.failed ? kNotSaved : RoomOfHis() || ds2more::OthersRoom(kSeat) ? kNotSavedRoom : kNotSavedNow);
        s.told = true, s.failed = false;
    });
}
inline void LeavesFromStory() {
    static LONG64 home = 0, next = 0;
    if (!ds2more::g_story_leave || ds2more::g_story_visits) return void(home = next = 0);
    const LONG64 now = Now();
    if (!home) home = now, next = now + g_echo.freq;
    if (g_echo.on_title || now - home > 60 * g_echo.freq) {
        if (!g_echo.on_title) Event("disconnect: NOT SAVED: the game would not, he stays in his own world");
        return void((InterlockedExchange(&ds2more::g_story_leave, 0), home = 0));
    }
    if (now < next || g_leave.phase != LeavePhase::Idle || !g_echo.sam_model || g_echo.s.bits0 & kLeaveBits || SaveWaits() || SaveJobRuns()) return;
    next = now + g_echo.freq;
    if (!WhatRefuses() && LeaveBegins(g_leave)) InterlockedExchange(&ds2more::g_story_leave, 0), home = 0;
}
inline void LeaveStep() {
    if (kSeat == 1 && g_leave_hooks.on) Guarded(&g_leave_dead, "leaving the host's story", [] { LeavesFromStory(); });
    if (g_leave_hooks.on) Guarded(&g_leave_dead, "the save on Disconnect", [] { LeaveStep(g_leave); });
    if (g_leave_dead) g_leave.open = false, g_leave.phase = LeavePhase::Idle;
}
inline uint64_t PauseStepHook(BYTE* menu, uint64_t a, uint64_t b, uint64_t c) {
    const uint64_t r = reinterpret_cast<uint64_t (*)(BYTE*, uint64_t, uint64_t, uint64_t)>(g_leave_hooks.step)(menu, a, b, c);
    if (g_leave.phase == LeavePhase::Save && GetCurrentThreadId() == g_leave.thread) LeaveStep();
    return r;
}
inline void PrepareLeave(NearPage& page) {
    static const struct { uint32_t at; BYTE n, bytes[16]; } known[] = {
        {kSaveAsk, 16, {0x4C, 0x8B, 0xDC, 0x55, 0x57, 0x41, 0x55, 0x48, 0x8D, 0x6C, 0x24, 0x80, 0x48, 0x81, 0xEC, 0x80}},
        {kSaveForget, 12, {0x40, 0x55, 0x48, 0x8D, 0x6C, 0x24, 0xE0, 0x48, 0x81, 0xEC, 0x20, 0x01}},
        {kFindPart, 16, {0x48, 0x89, 0x5C, 0x24, 0x08, 0x48, 0x89, 0x7C, 0x24, 0x10, 0x4C, 0x8B, 0x01, 0x4D, 0x85, 0xC0}},
        {kSayYes, 16, {0x48, 0x89, 0x5C, 0x24, 0x10, 0x48, 0x89, 0x74, 0x24, 0x18, 0x57, 0x48, 0x83, 0xEC, 0x20, 0x48}},
        {0x14D7B93, 4, {0x0F, 0xBE, 0x4A, 0x28}},
        {0x14D7BF5, 3, {0x89, 0x5A, 0x24}},
        {kSayNo, 13, {0x48, 0x89, 0x5C, 0x24, 0x10, 0x57, 0x48, 0x83, 0xEC, 0x20, 0x48, 0x8B, 0x05}},
        {0x14D6AB9, 2, {0xB2, 0x03}},
        {kQuestionText, 16, {0x48, 0x89, 0x5C, 0x24, 0x10, 0x57, 0x48, 0x83, 0xEC, 0x20, 0x48, 0x8B, 0x81, 0xB8, 0x19, 0x00}},
        {0xB644E2, 7, {0x80, 0xBF, 0x30, 0x01, 0x00, 0x00, 0xFF}},
        {0xB64865, 4, {0x48, 0x85, 0x5D, 0x40}},
        {0x6BB1D6, 7, {0x48, 0x8D, 0xB3, 0xA8, 0x00, 0x00, 0x00}},
        {0x6BBC6A, 7, {0xC6, 0x87, 0x93, 0x01, 0x00, 0x00, 0x02}},
        {0x6BBDDB, 7, {0xC6, 0x87, 0x93, 0x01, 0x00, 0x00, 0x01}},
        {0x125BFA4, 8, {0x45, 0x0F, 0xB6, 0xBF, 0xCC, 0x03, 0x00, 0x00}},
        {0x125CA52, 3, {0x49, 0x8B, 0xCF}},
    };
    for (const auto& k : known)
        if (memcmp(g_echo.base + k.at, k.bytes, k.n)) return Event("disconnect: the game's code differs at %X: it leaves without a save", k.at);
    const auto to = [&](Patch8& p, uint32_t jump, uint32_t was, const void* hook) {
        BYTE* const stub = page.Take();
        if (!stub) return false;
        PutAbsJump(stub, hook);
        BYTE now[8] = {0xE9, 0, 0, 0, 0, 0xCC, 0xCC, 0xCC}, then[8] = {0xE9, 0, 0, 0, 0, 0xCC, 0xCC, 0xCC};
        BYTE* const at = g_echo.base + jump;
        const int64_t far1 = stub - (at + 5);
        const int32_t old_way = static_cast<int32_t>(was) - static_cast<int32_t>(jump + 5), way = static_cast<int32_t>(far1);
        if (far1 != way) return false;
        memcpy(now + 1, &old_way, 4), memcpy(then + 1, &way, 4);
        return p.Prepare(at, now, then);
    };
    const auto box = [&] {
        static const BYTE now[8] = {0x48, 0x8B, 0x49, 0x10, 0xE9, 0x17, 0xFA, 0xFF};
        BYTE* const stub = page.Take();
        if (!stub) return false;
        PutAbsJump(stub, reinterpret_cast<const void*>(&YesBoxHook));
        BYTE then[8] = {0xE9, 0, 0, 0, 0, 0xCC, 0xCC, 0xCC}, *const at = g_echo.base + kYesBox;
        const int64_t far1 = stub - (at + 5);
        const int32_t way = static_cast<int32_t>(far1);
        return memcpy(then + 1, &way, 4), far1 == way && g_leave_hooks.box.Prepare(at, now, then);
    };
    g_leave_hooks.on = box() && to(g_leave_hooks.yes, kYesJump, kSayYes, reinterpret_cast<const void*>(&YesHook)) &&
                       to(g_leave_hooks.title, kPauseTitle, kAskTitle, reinterpret_cast<const void*>(&AskTitleHook));
    if (!g_leave_hooks.on) Event("disconnect: no room for its hooks, or the game's code differs: it leaves without a save");
}
inline void OpenLeave() {
    LeaveHooks& h = g_leave_hooks;
    if (h.on) h.on = h.yes.Enable() && h.box.Enable() && h.title.Enable();
    BYTE* const slot = g_echo.base + kPauseTable + 20 * 8;
    if (!h.on || Rd<BYTE*>(slot, 0) != g_echo.base + kPauseStep) return;
    h.step = Rd<uint64_t>(slot, 0), h.stepped = Write8(slot, reinterpret_cast<uint64_t>(&PauseStepHook));
}
inline void CloseLeave() {
    if (g_leave_hooks.stepped && Write8(g_echo.base + kPauseTable + 20 * 8, g_leave_hooks.step)) g_leave_hooks.stepped = false;
    g_leave_hooks.yes.Disable(), g_leave_hooks.box.Disable(), g_leave_hooks.title.Disable(), g_leave_hooks.on = false;
}

}
