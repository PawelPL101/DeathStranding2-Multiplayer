#pragma once

namespace ds2coop {

constexpr int kLostLimit = 20, kLostApart = 120;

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
    int lost = 0, saved = 0, not_saved = 0;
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
    if (!g_gate.met || g_echo.on_title || g_leave.phase == LeavePhase::Gone) return void(s.phase = LostPhase::Idle);
    if (over && !g_pair.wire.left && g_saves_together) {
        const Line* const l = g_net.play;
        s.line = WhyClosed(l && l->state == LineState::Closed ? l->end : LineEnd::Left), ++s.lost;
        if (s.phase == LostPhase::Idle) s.phase = LostPhase::Wanted, s.since = s.asked = 0;
        Event("save: the line is over (%s): the game is asked to save", s.line);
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
    if (g_log_now && s.lost) g_log_now("saves, when the line is over: %d times (the last: %s), saved %d, not saved %d%s", s.lost, s.line, s.saved, s.not_saved, s.phase == LostPhase::Idle ? "" : ", UNDER WAY");
}

}
