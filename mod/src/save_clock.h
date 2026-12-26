#pragma once

namespace ds2coop {

constexpr int kClockMinutes = 30, kClockAgain = 20;

struct SaveClock {
    LONG64 played = 0;
    LONG64 last = 0;
    LONG64 wrote = 0;
    LONG64 looked = 0;
    int written = 0;
    bool due = false;
    int asked = 0, taken = 0, refused = 0;
    uint64_t reasons = 0;
};
inline SaveClock g_clock;

constexpr uint64_t kReasonQuiet = 1ull << 63;
inline uint64_t SaveReasons(WORD options) {
    BYTE* const m = Global(kSaveManager);
    if (!m || !g_echo.unsave_mask.call_original) return ~0ull;
    uint64_t why = 0;
    if (options) {
        why = WhatRefuses();
    } else {
        alignas(16) const uint64_t none[5] = {};
        reinterpret_cast<uint64_t* (*)(void*, uint64_t*, const void*)>(g_echo.unsave_mask.call_original)(m, &why, none);
        why &= Rd<uint64_t>(m, 0x20);
    }
    return Rd<float>(m, 0x230) > 0 ? why | kReasonQuiet : why;
}
inline bool AskAutosave(WORD options) {
    BYTE* const m = Global(kSaveManager);
    if (!m || SaveWaits() || SaveJobRuns()) return false;
    const BYTE regular = m[0x2F1];
    alignas(16) SaveRequest r = {};
    r.kind = 1, r.options = options, r.who = 0x1D0D8B5, r.type = 4, r.slot = 0xFF, r.one = 1, r.three = 3;
    Call<void>(kSaveAsk, m, &r);
    if (SaveWaits()) return true;
    m[0x2F1] = regular;
    return false;
}
inline void ClockCounts(SaveClock& c, bool world) {
    if (!g_gate.met) return void((c.played = c.last = c.wrote = c.looked = 0, c.due = false, c.written = g_gate.written));
    const LONG64 now = Now();
    if (c.last && world && !(g_echo.s.bits0 & kStandBits)) c.played += now - c.last;
    c.last = now;
    if (g_gate.written != c.written) c.written = g_gate.written, c.played = 0, c.wrote = now, c.due = false;
}
inline void ClockStep(SaveClock& c, bool world, bool other) {
    if (!g_gate.met) return;
    if (!g_saves_together || !world || other || (!c.due && c.played < g_echo.freq * 60 * kClockMinutes)) return;
    if ((c.looked && Now() - c.looked < g_echo.freq * kClockAgain) || SaveWaits() || SaveJobRuns() || WhyNotTogether()) return;
    c.looked = Now(), c.reasons = SaveReasons(0);
    if (c.reasons) return void(++c.refused);
    ++c.asked;
    const bool took = AskAutosave(0);
    ++(took ? c.taken : c.refused);
    if (took) Event("save: %.0f minutes without one: the game is asked for an autosave", static_cast<double>(c.played) / static_cast<double>(g_echo.freq) / 60);
}
inline void LogClock() {
    const SaveClock& c = g_clock;
    if (!g_log_now || !g_saves_together || !c.last) return;
    g_log_now("saves, every %d minutes: %.1f minutes played since the last one%s%s | asked %d, taken %d, the game's rules said no %d times (reasons %llX)", kClockMinutes, static_cast<double>(c.played) / static_cast<double>(g_echo.freq) / 60,
              c.wrote ? "" : " (none in this session yet)", c.due ? ", ONE IS OWED" : "", c.asked, c.taken, c.refused, c.reasons);
}

}
