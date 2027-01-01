#pragma once

namespace ds2coop {

constexpr uint32_t kMineShows = 0x1302980;
constexpr uint32_t kMineSaved = 0x1301EF0;
constexpr uint32_t kLevelOf = 0x128DBD0;
constexpr int kMineRows = 24, kMineTop = 5;
struct Mines {
    bool on = false, open = false;
    volatile LONG dead = 0;
    Detour saved;
    LONG64 looked = 0;
    struct { uint64_t name; int level; } up[kMineRows] = {};
    volatile LONG ups = 0;
    int known = 0;
    LONG raised = 0, back = 0, kept_out = 0, odd = 0;
    SRWLOCK lock = SRWLOCK_INIT;
};
inline Mines g_mines;

inline int MineRaisedTo(uint64_t name) {
    int to = 0;
    AcquireSRWLockShared(&g_mines.lock);
    for (int i = 0; i < g_mines.ups; ++i)
        if (g_mines.up[i].name == name) to = g_mines.up[i].level;
    ReleaseSRWLockShared(&g_mines.lock);
    return to;
}
inline void MineRaise(uint64_t name, int level) {
    AcquireSRWLockExclusive(&g_mines.lock);
    int at = 0;
    while (at < g_mines.ups && g_mines.up[at].name != name) ++at;
    if (level && at < kMineRows) {
        g_mines.up[at] = {name, level};
        if (at == g_mines.ups) InterlockedIncrement(&g_mines.ups);
    } else if (!level && at < g_mines.ups) {
        g_mines.up[at] = g_mines.up[g_mines.ups - 1], InterlockedDecrement(&g_mines.ups);
    }
    ReleaseSRWLockExclusive(&g_mines.lock);
}
inline int MineOwnLevel(BYTE* o) {
    if (!g_mines.ups || !MineRaisedTo(Rd<uint64_t>(o, 0x68))) return o[0x3F5];
    const int own = Call<int>(kLevelOf, o);
    return own >= 1 && own <= o[0x3F5] ? own : 1;
}
inline void MineSavedHook(BYTE* o, BYTE* record) {
    reinterpret_cast<void (*)(BYTE*, BYTE*)>(g_mines.saved.call_original)(o, record);
    if (!g_mines.ups || !o || !record) return;
    __try {
        if (const int to = MineRaisedTo(Rd<uint64_t>(o, 0x68)); to && record[1] == to) record[1] = static_cast<BYTE>(MineOwnLevel(o)), InterlockedIncrement(&g_mines.kept_out);
    } __except (FeatureFault(GetExceptionInformation(), &g_mines.dead, "a mine for the save")) {
    }
}
inline void MineShow(BYTE* o, int level) {
    o[0x3F5] = o[0x3F6] = static_cast<BYTE>(level);
    Call<void>(kMineShows, o, static_cast<BYTE>(0));
}
inline void MinesLook(Mines& s, BYTE* b, bool his, bool waits) {
    BYTE* found[kMineRows];
    int n = 0;
    SameEach(b, [&](BYTE* o) {
        const uint32_t number = Rd<uint32_t>(o, 0x70);
        if (MineKind(o[0x28]) && number && number < kFirstNumber && o[0x34] >= 2 && !o[0x3CC] && !o[0x3B7] && n < kMineRows) found[n++] = o;
    });
    s.known = n;
    for (int i = 0; i < n; ++i) {
        BYTE* const o = found[i];
        const uint64_t name = Rd<uint64_t>(o, 0x68);
        const int raised = MineRaisedTo(name), own = raised && raised == o[0x3F5] ? MineOwnLevel(o) : o[0x3F5];
        int there = his ? ds2more::RoadLevelOf(Rd<uint32_t>(o, 0x70)) : 0;
        if (there > kMineTop) there = 0, ++s.odd;
        const int want = there > own ? there : own;
        if (want > own && !raised && waits) continue;
        if (want == o[0x3F5] && (want > own) == (raised != 0)) continue;
        if (want > own) MineRaise(name, want), ++s.raised;
        if (want != o[0x3F5]) MineShow(o, want);
        if (want == own) MineRaise(name, 0), ++s.back;
        if (s.raised + s.back < 40) Event("mines: number %X shows level %d here, its own is %d", Rd<uint32_t>(o, 0x70), want, own);
    }
}
inline void MinesStep(bool world) {
    Mines& s = g_mines;
    if (!s.open || s.dead) return;
    const OldIn in = OldInOf(SkyInNow(world && g_echo.sam_model), world, g_two_pcs);
    BYTE* const b = Global(kBuildings);
    if (!in.world || !b) return;
    if ((!in.his && !s.ups) || (in.his && in.now - s.looked < g_echo.freq / 2)) return;
    s.looked = in.now;
    Guarded(&s.dead, "the mines", [&] { MinesLook(s, b, in.his, in.waits); });
}
inline void PrepareMines(NearPage& page) {
    struct Known { uint32_t at; BYTE n, bytes[11]; };
    static const Known known[] = {
        {0x127FF11, 10, {0x0F, 0xB6, 0x81, 0xF5, 0x03, 0x00, 0x00, 0x88, 0x42, 0x01}},
        {0x1301F00, 5, {0xE8, 0xEB, 0xDF, 0xF7, 0xFF}},
        {0x128DFD5, 5, {0xE8, 0xF6, 0xFB, 0xFF, 0xFF}},
        {0x1302B93, 7, {0x0F, 0xB6, 0x83, 0xF5, 0x03, 0x00, 0x00}},
        {0x13021DE, 5, {0xE8, 0x6D, 0xE7, 0xF7, 0xFF}},
    };
    Mines& s = g_mines;
    bool same = true;
    for (const Known& k : known) same = same && !memcmp(g_echo.base + k.at, k.bytes, k.n);
    s.saved = {}, s.open = false;
    s.on = same && s.saved.Prepare(page, g_echo.base + kMineSaved, reinterpret_cast<const void*>(&MineSavedHook), 5);
    if (!s.on) Event("mines: the game's code differs, or there is no room for the hook: they stay as they are here");
}
inline void OpenMines(bool two) { g_mines.open = two && g_mines.on && g_mines.saved.Enable(); }
inline void LogMines() {
    const Mines& s = g_mines;
    if (g_log_now) g_log_now("mines%s: here %d, shown with the other's level now %ld | raised %ld, back %ld, true level into a save %ld, odd %ld", s.dead ? " (OFF AFTER A FAULT)" : s.open ? "" : " (OFF)", s.known, s.ups, s.raised, s.back, s.kept_out, s.odd);
}

}
