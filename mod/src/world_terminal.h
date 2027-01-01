#pragma once

namespace ds2coop {

constexpr uint32_t kOffersMeet = 0xEE01A0;
constexpr size_t kOfferAction = 0x25148, kOfferBytes = 0xD8;
constexpr int kOffers = 0x16B;
constexpr double kSameTerminal = 3.5;
constexpr double kAtThing = 3.6;
constexpr LONG64 kUseEndsAfter = 1;

struct TerminalUse {
    Detour meet;
    bool on = false;
    volatile LONG dead = 0;
    LONG asked = 0, taken = 0, told = 0;
    bool said = false;
};
inline TerminalUse g_terminals;

inline bool IsTerminalAction(int action) { return action == 0x8 || action == 0x118 || action == 0x85; }

inline bool AtThing(const double* thing, const double* p) { return (thing[0] - p[0]) * (thing[0] - p[0]) + (thing[1] - p[1]) * (thing[1] - p[1]) < kAtThing * kAtThing && fabs(thing[2] - p[2]) < 6; }
inline bool ThingHeIsAt(const double* p, double* out) {
    BYTE* const m = Global(kBuildings);
    if (!m) return false;
    double best = 1e9;
    auto* const lock = reinterpret_cast<SRWLOCK*>(m + 0x60);
    AcquireSRWLockShared(lock);
    __try {
        const int count = Rd<int>(m, 0x30);
        const BYTE *names = Rd<const BYTE*>(m, 0x38), *all = Rd<const BYTE*>(m, 0x48);
        for (int i = 0; names && all && i < count && i < kBuildLimit; ++i) {
            const uint64_t name = Rd<uint64_t>(names, static_cast<size_t>(i) * 8);
            const BYTE* const o = Rd<const BYTE*>(all, static_cast<size_t>(name >> 41 & 0x7FFF) * 8);
            if (!o || Rd<uint64_t>(o, 0x68) != name || o[0x28] == kLadder || o[0x28] == kAnchor) continue;
            const double* const at = reinterpret_cast<const double*>(StandingPlace(m, o));
            const double far2 = Apart2(at, p);
            if (AtThing(at, p) && far2 < best) best = far2, memcpy(out, at, 24);
        }
    } __finally {
        ReleaseSRWLockShared(lock);
    }
    return best < 1e9;
}
inline void OffersMeetHook(BYTE* sam) {
    TerminalUse& t = g_terminals;
    const BYTE* const body = static_cast<const BYTE*>(g_echo.sam_model ? g_echo.sam_entity : nullptr);
    if (!g_echo.off && !t.dead && sam && body) {
        __try {
            const double* const me = reinterpret_cast<const double*>(body + 0xE8);
            ++t.asked;
            const LONG64 now = Clock();
            for (ds2more::TerminalUser& u : ds2more::g_terminal_users) {
                if (!u.at || now - u.at > kUseEndsAfter * g_echo.freq || !(Apart2(u.place, me) < kSameTerminal * kSameTerminal || (u.has && AtThing(u.thing, me)))) continue;
                for (int i = 0; i < kOffers; ++i) {
                    int* const action = reinterpret_cast<int*>(sam + kOfferAction + static_cast<size_t>(i) * kOfferBytes);
                    if (IsTerminalAction(*action)) *action = 0, u.asked = now, ++t.taken;
                }
            }
        } __except (FeatureFault(GetExceptionInformation(), &t.dead, "one at a terminal")) {
        }
    }
    reinterpret_cast<void (*)(BYTE*)>(t.meet.call_original)(sam);
}
inline void TerminalStep(bool world, bool open, uint32_t his) {
    TerminalUse& t = g_terminals;
    ds2more::TerminalUser& u = ds2more::g_terminal_users[kSeat - 1];
    g_he_uses = open && UsesTerminal(his);
    const LONG64 now = Clock();
    HimThere him;
    if (!open || !UsesTerminal(his)) {
        u.at = 0, u.has = false, t.said = false;
        return;
    }
    if (u.at) u.at = now;
    else if (WhereIsHe(him)) memcpy(u.place, him.at, 24), u.has = !t.dead && ThingHeIsAt(him.at, u.thing), u.at = now;
    if (world && !t.said && u.asked && now - u.asked < g_echo.freq / 2) {
        char line[96];
        const char* const who = g_names.his[0].state == 2 && g_names.his[0].text[0] ? g_names.his[0].text : "The other player";
        _snprintf_s(line, _TRUNCATE, "%s is using this terminal.", who);
        t.said = ShowInFeed(line), t.told += t.said;
    }
}
inline void PrepareTerminals(NearPage& page) {
    static const BYTE start[] = {0x48, 0x89, 0x5C, 0x24, 0x10, 0x48, 0x89, 0x4C, 0x24, 0x08, 0x55, 0x56, 0x57};
    TerminalUse& t = g_terminals;
    t.on = kSeat == 1 && !memcmp(g_echo.base + kOffersMeet, start, sizeof(start)) && t.meet.Prepare(page, g_echo.base + kOffersMeet, reinterpret_cast<const void*>(&OffersMeetHook), 5);
}
inline void OpenTerminals() {
    if (g_terminals.on) g_terminals.on = g_terminals.meet.Enable();
}
inline void LogTerminals() {
    if (kSeat == 1 && g_log_now) g_log_now("terminals: %s | offers taken away because he is at it %ld, looked %ld times | others at one now: %d %d %d", g_terminals.dead ? "OFF (FAULT)" : g_terminals.on ? "one player at a time" : "OFF (the game's code differs)", g_terminals.taken, g_terminals.asked, ds2more::g_terminal_users[0].at != 0,
                                          ds2more::g_terminal_users[1].at != 0, ds2more::g_terminal_users[2].at != 0);
}

}
