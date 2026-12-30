#pragma once

namespace ds2coop {

constexpr uint32_t kGamePauses = 0x70BDC0, kGameGoesOn = 0x70BEE0;
constexpr int kPauseGroups = 6;
constexpr uint32_t kWordWishes = 1;

struct PauseHooks {
    Detour stops, goes;
    volatile LONG on = 0, dead = 0, wish = 0;
    volatile LONG held[kPauseGroups] = {}, real[kPauseGroups] = {};
    LONG kept = 0, together = 0, back = 0;
    int seen = 0;
    uint32_t from[16] = {};
};
inline PauseHooks g_pauses;

constexpr uint32_t kWordUses = 2;
constexpr uint32_t kSaysOwn = 0x80;
inline bool g_at_terminal = false;

inline uint32_t PauseWord(uint32_t ears) {
    const LONG64 bits = g_echo.s.bits0;
    g_at_terminal = (bits & 1) || ds2more::g_alights || (g_at_terminal && (bits & (1ll << 6 | 1ll << 7)));
    const uint32_t says = kSeat ? (ds2more::g_pause_wish ? kWordWishes : 0) | (g_at_terminal ? kWordUses : 0) : 0;
    return says ? ((says | kSaysOwn) << 3) << kWordEarsShift : ears;
}
inline bool UsesTerminal(uint32_t word) { return (word >> kWordEarsShift & 7) == 0 && (word >> (kWordEarsShift + 3) & kWordUses); }
inline bool WishesPause(uint32_t word) { return (word & kWordStands) || (word >> kWordEarsShift & 0xF) == kWordWishes << 3; }
inline void PauseSeat(bool open, uint32_t his) { ds2more::g_pause_seat[kSeat - 1] = !open ? 0 : WishesPause(his) ? 2 : 1; }

inline bool SomebodyGoesOn() {
    for (const LONG s : ds2more::g_pause_seat)
        if (s == 1) return true;
    return false;
}
inline bool PauseOfPages(uint32_t from) {
    for (const uint32_t at : {0x70F91Du, 0x70F935u, 0x163A244u, 0x163A417u, 0x163AAD5u, 0xB79692u, 0xB79923u})
        if (from == at) return true;
    return false;
}
inline bool PauseIsLoads(void* gm, BYTE group, uint32_t from) {
    return group >= kPauseGroups || group == 0 || reinterpret_cast<bool (*)(void*)>(g_echo.base + kIsLoading)(gm) || (group == 1 && !PauseOfPages(from));
}
inline void PauseSeen(const char* what, BYTE group, uint32_t from, bool held) {
    PauseHooks& p = g_pauses;
    for (int i = 0; i < p.seen; ++i)
        if (p.from[i] == from) return;
    if (p.seen < 16) p.from[p.seen++] = from, Event("pause: the game %s, group %d, from %X%s", what, group, from, held ? ": held back" : "");
}
inline void PauseWish() {
    LONG n = 0;
    for (int g = 0; g < kPauseGroups; ++g) n += g_pauses.held[g] + g_pauses.real[g];
    ds2more::g_pause_wish = n > 0;
}
inline bool PauseHook(void* gm, BYTE group) {
    PauseHooks& p = g_pauses;
    const uint32_t from = static_cast<uint32_t>(CameFrom(p.stops, _ReturnAddress()) - g_echo.base);
    const auto game = reinterpret_cast<bool (*)(void*, BYTE)>(p.stops.call_original);
    if (g_echo.off || p.dead || PauseIsLoads(gm, group, from)) {
        PauseSeen("pauses", group, from, false);
        return game(gm, group);
    }
    const bool hold = !g_echo.on_title && SomebodyGoesOn();
    PauseSeen("pauses", group, from, hold);
    if (hold) {
        InterlockedIncrement(&p.held[group]), ++p.kept, PauseWish();
        return true;
    }
    InterlockedIncrement(&p.real[group]), PauseWish();
    return game(gm, group);
}
inline bool GoesOnHook(void* gm, BYTE group) {
    PauseHooks& p = g_pauses;
    const uint32_t from = static_cast<uint32_t>(CameFrom(p.goes, _ReturnAddress()) - g_echo.base);
    PauseSeen("goes on", group, from, false);
    if (group < kPauseGroups && !(group == 1 && PauseIsLoads(gm, group, from))) {
        if (p.held[group] > 0) {
            InterlockedDecrement(&p.held[group]), PauseWish();
            return true;
        }
        if (p.real[group] > 0) InterlockedDecrement(&p.real[group]), PauseWish();
    }
    return reinterpret_cast<bool (*)(void*, BYTE)>(p.goes.call_original)(gm, group);
}
inline void PauseStep() {
    PauseHooks& p = g_pauses;
    if (kSeat != 1 || !p.on) return;
    BYTE* const gm = Global(kGameModule);
    if (!gm || reinterpret_cast<bool (*)(void*)>(g_echo.base + kIsLoading)(gm)) return;
    const bool goes = !g_echo.off && !p.dead && !g_echo.on_title && SomebodyGoesOn();
    for (BYTE g = 0; g < kPauseGroups; ++g) {
        while (goes && p.real[g] > 0) reinterpret_cast<bool (*)(void*, BYTE)>(p.goes.call_original)(gm, g), InterlockedDecrement(&p.real[g]), InterlockedIncrement(&p.held[g]), ++p.back;
        while (!goes && p.held[g] > 0) reinterpret_cast<bool (*)(void*, BYTE)>(p.stops.call_original)(gm, g), InterlockedDecrement(&p.held[g]), InterlockedIncrement(&p.real[g]), ++p.together;
    }
    PauseWish();
}
inline void PreparePause(NearPage& page) {
    static const BYTE stops[] = {0x40, 0x56, 0x48, 0x83, 0xEC, 0x20, 0xFF, 0x41, 0x20}, goes[] = {0x48, 0x89, 0x6C, 0x24, 0x18, 0x56, 0x48, 0x83, 0xEC, 0x20};
    PauseHooks& p = g_pauses;
    p.on = kSeat == 1 && !memcmp(g_echo.base + kGamePauses, stops, sizeof(stops)) && !memcmp(g_echo.base + kGameGoesOn, goes, sizeof(goes)) &&
           p.stops.Prepare(page, g_echo.base + kGamePauses, reinterpret_cast<const void*>(&PauseHook), 6) && p.goes.Prepare(page, g_echo.base + kGameGoesOn, reinterpret_cast<const void*>(&GoesOnHook), 5);
}
inline void OpenPause() {
    PauseHooks& p = g_pauses;
    if (p.on) p.on = p.goes.Enable() && p.stops.Enable();
}
inline void LogPause() {
    const PauseHooks& p = g_pauses;
    if (kSeat != 1 || !g_log_now) return;
    LONG held = 0, real = 0;
    for (int g = 0; g < kPauseGroups; ++g) held += p.held[g], real += p.real[g];
    g_log_now("pause: %s | held back %ld times, stood still together %ld, went on for somebody %ld | now held %ld, standing %ld, the others %ld %ld %ld", p.on ? "only when all do" : "OFF (the game's code differs)", p.kept, p.together, p.back,
              held, real, ds2more::g_pause_seat[0], ds2more::g_pause_seat[1], ds2more::g_pause_seat[2]);
}

}
