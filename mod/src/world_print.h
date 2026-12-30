#pragma once

namespace ds2coop {

constexpr uint32_t kBuildSpawned = 0x127EB80, kBuildStarts = 0x1284CD0, kBuildLooks = 0xF57F50, kGraphs = 0x62473C8, kGraphSet = 0x2EA660;
constexpr int kLooksGraph = 0x88, kGraphFirst = 0x158, kGraphSecond = 0x160, kGraphMine = 0x190;
constexpr uint32_t kFreshMark = 0x544E5250;
constexpr int kFreshAt = 0xA0, kFreshRoom = 8;
constexpr double kFreshSoon = 10;

struct Fresh { volatile LONG number; LONG64 at; };
struct Freshs {
    Fresh next[kFreshRoom] = {};
    Detour spawned, starts;
    bool on = false;
    volatile LONG dead = 0, shown = 0, late = 0, again = 0;
    int told = 0, no_room = 0;
};
inline Freshs g_fresh;

inline bool FreshNow(const BYTE* o) { return o[0x30] == 1 && o[0x3B7] == 1 && o[0x3D1] == 1 && o[0x28] != 0xA && o[0x28] != 0xB && o[0x28] != 0x15; }
inline bool FreshMarked(const BYTE* record) { return Rd<uint32_t>(record, kFreshAt) == kFreshMark; }
inline void FreshTell(BYTE* record, const BYTE* o) {
    if (FreshNow(o)) memcpy(record + kFreshAt, &kFreshMark, 4);
}
inline bool FreshSoon(Freshs& p, int number, LONG64 now) {
    if (!p.on || p.dead) return false;
    for (Fresh& x : p.next) {
        if (x.number && now - x.at < g_echo.freq * kFreshSoon) continue;
        x.number = 0, x.at = now;
        InterlockedExchange(&x.number, number);
        return true;
    }
    return ++p.no_room, false;
}
inline bool FreshStill(const Freshs& p, const BYTE* o, LONG64 now) {
    const LONG number = Rd<LONG>(o, 0x70);
    for (const Fresh& x : p.next)
        if (x.number == number) return now - x.at < g_echo.freq * kFreshSoon;
    return false;
}
inline bool FreshCopy(const BYTE* o, const BYTE* d) { return o && d && o[0x30] == 2 && o[0x3B7] && d[0x94] && !d[0x95]; }
inline void FreshLooks(BYTE* o) {
    BYTE* const entity = Rd<BYTE*>(o, 0x38);
    BYTE* const graphs = Global(kGraphs);
    const BYTE* const looks = Call<const BYTE*>(kBuildLooks, o);
    const BYTE* const g = looks ? Rd<const BYTE*>(looks, kLooksGraph) : nullptr;
    const BYTE* const mine = g ? Rd<const BYTE*>(g, kGraphMine) : nullptr;
    if (!entity || !graphs || !mine) return;
    for (int at : {kGraphFirst, kGraphSecond}) {
        const BYTE* const name = Rd<const BYTE*>(g, at);
        alignas(16) BYTE value[16];
        memcpy(value, mine + 0x10, 16);
        if (name) Call<void>(kGraphSet, graphs, entity - 0x10, name, static_cast<BYTE*>(value));
    }
}
inline void FreshHook(BYTE* o, BYTE* d) {
    bool prints = false;
    __try {
        const bool soon = !g_fresh.dead && FreshStill(g_fresh, o, Clock());
        prints = FreshCopy(o, d) && (soon || kSeat == 1);
        if (prints) {
            o[0x3D1] = d[0x95] = 1, o[0x3E2] = 0;
            InterlockedIncrement(soon ? &g_fresh.shown : &g_fresh.late);
            if (soon) FreshLooks(o);
        }
    } __except (FeatureFault(GetExceptionInformation(), &g_fresh.dead, "a building is printed")) {
    }
    reinterpret_cast<void (*)(BYTE*, BYTE*)>(g_fresh.spawned.call_original)(o, d);
    if (prints) d[0x94] = d[0x95] = 0;
}
inline void FreshStartsHook(BYTE* o) {
    reinterpret_cast<void (*)(BYTE*)>(g_fresh.starts.call_original)(o);
    __try {
        if (!g_fresh.dead && o[0x30] == 2 && o[0x3B7] && o[0x3D1] && FreshStill(g_fresh, o, Clock())) FreshLooks(o), InterlockedIncrement(&g_fresh.again);
    } __except (FeatureFault(GetExceptionInformation(), &g_fresh.dead, "a building begins to be printed")) {
    }
}
inline void PrepareFresh(NearPage& page) {
    static const struct { uint32_t at; BYTE n, bytes[16]; } known[] = {
        {kBuildSpawned, 16, {0x48, 0x89, 0x5C, 0x24, 0x08, 0x57, 0x48, 0x83, 0xEC, 0x20, 0x48, 0x8B, 0x01, 0x48, 0x8B, 0xDA}},
        {0x127EBBA, 9, {0x80, 0xBB, 0x95, 0x00, 0x00, 0x00, 0x00, 0x48, 0x8B}},
        {0x127EBDA, 7, {0x48, 0xFF, 0xA0, 0x38, 0x02, 0x00, 0x00}},
        {0x1266E84, 6, {0xFF, 0x90, 0xF8, 0x00, 0x00, 0x00}},
        {0x128737A, 4, {0x80, 0x79, 0x30, 0x02}},
        {0x12882E5, 4, {0x80, 0x7E, 0x30, 0x02}},
        {0x12814FA, 4, {0x80, 0x7E, 0x30, 0x01}},
        {0x1287879, 8, {0x41, 0xC6, 0x86, 0xB7, 0x03, 0x00, 0x00, 0x01}},
        {kBuildLooks + 7, 4, {0x48, 0x8B, 0x50, 0x28}},
        {kBuildStarts, 12, {0x48, 0x8B, 0xC4, 0x48, 0x89, 0x58, 0x10, 0x48, 0x89, 0x70, 0x18, 0x57}},
        {0x1284DA8, 4, {0x80, 0x7F, 0x30, 0x02}},
        {0x1284DAE, 7, {0x48, 0x8B, 0x99, 0x98, 0x01, 0x00, 0x00}},
        {0x1284DB7, 7, {0x48, 0x8B, 0x99, 0x90, 0x01, 0x00, 0x00}},
        {0x1284DCF, 7, {0x4C, 0x8B, 0x81, 0x58, 0x01, 0x00, 0x00}},
        {0x1284DDC, 7, {0x48, 0x8B, 0xB1, 0x60, 0x01, 0x00, 0x00}},
        {kGraphSet, 12, {0x40, 0x53, 0x55, 0x56, 0x57, 0x48, 0x81, 0xEC, 0x98, 0x00, 0x00, 0x00}},
        {0x1288D81, 7, {0xC6, 0x86, 0xD1, 0x03, 0x00, 0x00, 0x00}},
    };
    Freshs& p = g_fresh;
    p.on = false;
    for (const auto& k : known)
        if (memcmp(g_echo.base + k.at, k.bytes, k.n)) return;
    const size_t used = page.used;
    p.on = p.spawned.Prepare(page, g_echo.base + kBuildSpawned, reinterpret_cast<const void*>(&FreshHook), 10) && p.starts.Prepare(page, g_echo.base + kBuildStarts, reinterpret_cast<const void*>(&FreshStartsHook), 7);
    if (!p.on) page.used = used, p.spawned = {}, p.starts = {};
}
inline void OpenFresh() {
    Freshs& p = g_fresh;
    if (!p.on || (p.starts.Enable() && p.spawned.Enable())) return;
    p.spawned.Disable(), p.starts.Disable(), p.on = false;
}
inline void LogFresh() {
    const Freshs& p = g_fresh;
    if (g_log_now)
        g_log_now("buildings 3%s%s: just built, told %d | his, seen being printed %ld (picture set again %ld), here later than that %ld, no room %d", p.on ? "" : " (OFF, DIFFERENT CODE)", p.dead ? " (OFF AFTER A FAULT)" : "", p.told, p.shown, p.again, p.late, p.no_room);
}

}
