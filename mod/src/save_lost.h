#pragma once

namespace ds2coop {

constexpr int kLostLimit = 20, kLostApart = 120;
constexpr int kLeftLoads = 40, kLeftStays = 12;
constexpr int kLeftPatience = 30, kLeftAgain = 5;
constexpr char kLeftWaits[] = "The session has ended. You'll return to the title screen once your progress is saved.";
enum class LeftWhy { Host, Kicked, Lost, Mine, Hosts };
constexpr const wchar_t* kLeftBig[] = {L"THE HOST HAS LEFT", L"YOU WERE KICKED", L"CONNECTION LOST", L"YOUR CONNECTION IS UNSTABLE", L"THE HOST'S CONNECTION IS UNSTABLE"};
constexpr wchar_t kLeftSmall[] = L"Your progress has been saved.";
inline bool KickedOut();
inline uint32_t KickedWhy();
inline int LineWasBad();
inline void ShowLeft(LeftWhy why, int seconds) {
    JoinScreen& s = g_left_screen;
    s.big = kLeftBig[static_cast<int>(why)], s.small_ = kLeftSmall;
    InterlockedExchange64(&s.until, Now() + seconds * g_echo.freq), RunScreen(s);
}
enum class LostPhase { Idle, Wanted, Asked };
struct SaveLost {
    LostPhase phase = LostPhase::Idle;
    bool was_open = false;
    LONG64 since = 0;
    LONG64 asked = 0;
    LONG passed = 0;
    int written = 0;
    const char* line = "";
    const char* held = nullptr;
    uint64_t reasons = 0;
    bool guest = false;
    bool goes = false, told = false, on_way = false;
    LONG64 go_at = 0, bad_since = 0;
    LeftWhy why = LeftWhy::Host;
    void (*message)(LeftWhy, int) = &ShowLeft;
    int lost = 0, saved = 0, not_saved = 0, went = 0;
};
inline SaveLost g_lost;

inline void LostEnds(SaveLost& s, const char* why) {
    s.phase = LostPhase::Idle;
    ++(why ? s.not_saved : s.saved);
    if (why) g_clock.due = true, Event("save: the line was over (%s), NOT SAVED: %s%s%s (reasons %llX). The game is asked again every %d s", s.line, why, s.held ? ", " : "", s.held ? s.held : "", s.reasons, kClockAgain);
    else Event("save: the line was over (%s), SAVED in %.1f s", s.line, static_cast<double>(Now() - s.since) / static_cast<double>(g_echo.freq));
}
inline void LostStep(SaveLost& s, bool world) {
    const bool open = g_two_pcs && g_pair.open && g_pair.seen == LineState::Open, over = s.was_open && !open;
    s.was_open = open;
    const bool leaves = s.on_way || (s.goes && g_leave.by_itself && g_leave.phase != LeavePhase::Idle && g_leave.phase != LeavePhase::Tidy);
    if (open && !leaves) s.guest = g_pair.wire.pair.role == PairRole::Join, s.goes = false;
    if (s.on_way && g_echo.on_title) s.on_way = false, s.message(s.why, kLeftStays);
    if (g_echo.on_title) s.goes = false;
    if (s.goes && g_leave.by_itself && g_leave.phase == LeavePhase::Gone) {
        s.goes = false, s.on_way = true, ++s.went, s.message(s.why, kLeftLoads);
        Event("title: his progress is saved, he goes back to the title screen (%s)", s.line);
    }
    if (!g_gate.met || g_echo.on_title || g_leave.phase == LeavePhase::Gone) return void(s.phase = LostPhase::Idle);
    if (over && (!g_pair.wire.left || KickedOut())) {
        const Line* const l = g_net.play;
        const LineEnd end = l && l->state == LineState::Closed ? l->end : LineEnd::Left;
        s.line = WhyClosed(end), ++s.lost;
        s.why = KickedOut() ? KickedWhy() == kSayYours ? LeftWhy::Mine : KickedWhy() == kSayMine ? LeftWhy::Hosts : LeftWhy::Kicked : end == LineEnd::Left ? LeftWhy::Host : LeftWhy::Lost;
        if (!KickedOut() && LineWasBad() >= kBadToo) s.why = ds2more::g_router_says < 0 || end == LineEnd::Left ? LeftWhy::Mine : LeftWhy::Lost;
        s.goes = s.guest, s.told = false, s.go_at = Now() + (s.why == LeftWhy::Lost ? kLeftPatience * g_echo.freq : 0);
        const bool asks = g_saves_together && (!s.goes || s.why == LeftWhy::Lost);
        if (asks && s.phase == LostPhase::Idle) s.phase = LostPhase::Wanted, s.since = s.asked = 0;
        Event("save: the line is over (%s)%s%s", s.line, asks ? ": the game is asked to save" : "", s.goes ? ": this guest is saved and goes back to the title" : "");
    }
    if (ds2more::g_host_is_bad && !s.goes && !s.on_way) {
        if (!s.bad_since) s.bad_since = Now();
        bool any = open;
        for (const ds2more::LineIs& is : ds2more::g_line_is) any |= is.open != 0;
        if (!any || Now() - s.bad_since > 9 * g_echo.freq) InterlockedExchange(&ds2more::g_host_is_bad, 0), s.bad_since = 0, s.why = LeftWhy::Mine, s.line = "my connection is unstable", s.goes = true, s.told = false, s.go_at = Now(), PairGoes();
    }
    if (s.goes && Now() >= s.go_at && world && s.phase == LostPhase::Idle && g_leave.phase == LeavePhase::Idle && !(g_echo.s.bits0 & kLeaveBits) && !SaveWaits() && !SaveJobRuns()) {
        s.go_at = Now() + kLeftAgain * g_echo.freq;
        if (g_leave_dead || !CanGoTitle()) return void((s.goes = false, Event("title: the game's code differs, or the save on Disconnect is off: he stays in his world")));
        if (WhatRefuses()) {
            if (!s.told && ShowInFeedAs(kLeftWaits, kFeedGone)) s.told = true;
        } else LeaveBegins(g_leave);
        return;
    }
    if (s.phase == LostPhase::Idle || !world || g_leave.phase != LeavePhase::Idle) return;
    if (s.phase == LostPhase::Asked) {
        if (g_gate.together != s.passed && g_gate.runs == SaveWay::Shut) {
            if (g_gate.written != s.written) return LostEnds(s, nullptr);
            s.phase = LostPhase::Wanted;
        } else if (g_gate.together == s.passed && !SaveWaits()) {
            s.phase = LostPhase::Wanted;
        }
    }
    if (s.phase == LostPhase::Wanted && g_clock.wrote && Now() - g_clock.wrote < g_echo.freq * kLostApart) return void(s.since = 0);
    if (!s.since) s.since = Now();
    if (Now() - s.since > g_echo.freq * kLostLimit) return LostEnds(s, s.phase == LostPhase::Asked ? "it took too long" : "it could not be done now");
    if (s.phase == LostPhase::Asked || (s.asked && Now() - s.asked < g_echo.freq) || SaveWaits() || SaveJobRuns()) return;
    s.asked = Now(), s.held = WhyNotTogether(), s.reasons = 0;
    if (s.held) return;
    s.reasons = SaveReasons(kLeaveOptions);
    if (s.reasons) return;
    s.passed = g_gate.together, s.written = g_gate.written;
    if (AskAutosave(kLeaveOptions)) s.phase = LostPhase::Asked;
}

inline void SavingStep(bool world) {
    Guarded(&g_gate.dead, "the copy of the saves", [] { CopyStep(g_copy); });
    Guarded(&g_gate.dead, "the save when the line is over", [&] { ClockCounts(g_clock, world), LostStep(g_lost, world); });
    Guarded(&g_gate.dead, "the save every 30 minutes", [&] { ClockStep(g_clock, world, g_lost.phase != LostPhase::Idle); });
}
inline void LogSaving() {
    const SaveLost& s = g_lost;
    LogCopy(), LogClock();
    if (g_log_now && s.lost) g_log_now("saves, when the line is over: %d times (the last: %s), saved %d, not saved %d, gone to the title after it %d%s%s", s.lost, s.line, s.saved, s.not_saved, s.went, s.goes ? ", STILL TO GO" : "", s.phase == LostPhase::Idle ? "" : ", UNDER WAY");
}

}
