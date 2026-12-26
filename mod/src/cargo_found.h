#pragma once

namespace ds2coop {

constexpr int kFoundTable = 34;
constexpr uint32_t kFoundManager = 0x623F960, kFoundTake = 0x1D08B50, kFoundAway = 0x1D11230, kFoundDraw = 0x1D20930, kFoundReach = 0x4493C40;
constexpr int kFoundEntries = 2048, kFoundEach = 0xA8, kFoundSlice = 128, kFoundSlots = 2048, kFoundKeeps = 4096, kFoundWaits = 2048;
constexpr int kFoundLasts = 900;
enum : BYTE { kFoundNothing, kFoundTaken, kFoundLost, kFoundWon, kFoundPiece };

struct Found {
    BYTE state;
    uint32_t id;
    BYTE kind, what, to, spare;
};
struct FoundKeep {
    uint32_t id;
    BYTE kind, what;
    bool mine, tell;
    LONG64 at;
};
struct FoundWait { uint32_t id; BYTE kind, what; };
struct FoundIn {
    bool on, decides, title;
    LONG64 now;
    bool world;
    bool line;
    uint32_t round;
    LONG waits;
};
struct Finds {
    Found mine[kFoundSlots] = {}, his[kFoundSlots] = {};
    volatile LONG count = 0, written = 0, taken = 0;
    FoundKeep keep[kFoundKeeps] = {};
    int keeps = 0;
    SRWLOCK lock = SRWLOCK_INIT;
    FoundWait wait[kFoundWaits] = {};
    int waits = 0;
    SRWLOCK door = SRWLOCK_INIT;
    volatile LONG together = 0;
    bool was_on = false, has_mine = false;
    int at = 0, tell_at = 0;
    uint32_t round = 0;
    volatile LONG hidden = 0, same = 0, turned = 0, drawn = 0, lost_waits = 0, odd = 0;
    FoundKeep old[kFoundKeeps] = {};
    FoundWait work[kFoundWaits] = {};
    LONG taken_here = 0, taken_there = 0, away = 0, marked = 0, told = 0, ties = 0, full = 0, late = 0;
};
struct FoundHooks {
    Detour take, draw;
    bool on = false, no_room = false;
    volatile LONG dead = 0;
};
inline Finds g_finds;
inline FoundHooks g_found_hooks;

inline bool FoundShared(BYTE kind) { return kind <= 0x14 || (kind >= 0x19 && kind <= 0x39); }
inline bool FoundWild(BYTE kind) { return kind <= 2; }
inline bool GoodFound(const Found& e) {
    if (!e.id || e.id == ~0u || e.to || e.spare) return false;
    return e.what == kFoundTaken ? FoundShared(e.kind) : e.what == kFoundLost || e.what == kFoundWon ? FoundWild(e.kind) : e.what == kFoundPiece && !e.kind;
}
constexpr Field kFoundSent[] = {{offsetof(Found, id), 8, false}};
inline void SetFoundTableAt(Tables* all, Found* list, Finds* with) {
    if (!list || all->tables < 19 || all->tables > kFoundTable) return;
    FillTables(all, kFoundTable);
    Table& t = all->table[kFoundTable];
    all->tables = kFoundTable + 1;
    t.first = reinterpret_cast<BYTE*>(list), t.stride = sizeof(Found), t.slots = kFoundSlots, t.field = kFoundSent, t.fields = 1, t.with = with, t.log = true;
    t.newest = [](const Table& tb) { return static_cast<LONG>(static_cast<Finds*>(tb.with)->count); };
    t.begin = [](const Table&, BYTE* e) { As<Found>(e).state = 1; };
    t.good = [](const Table& tb, const BYTE* e) {
        const bool good = GoodFound(As<Found>(e));
        if (!good) InterlockedIncrement(&static_cast<Finds*>(tb.with)->odd);
        return good;
    };
    t.end = [](const Table&, BYTE* e) { As<Found>(e).state = 3; };
    t.ready = [](const Table& tb, BYTE* e, uint64_t key) {
        if (As<Found>(e).state == 1) As<Found>(e).state = 2;
        static_cast<Finds*>(tb.with)->written = static_cast<LONG>(key) + 1;
    };
    t.empty = [](const Table& tb) {
        Finds& f = *static_cast<Finds*>(tb.with);
        for (Found& e : f.his) e = {};
        f.written = f.taken = 0;
    };
}
inline void SetFoundTable(Tables* all, const TableSet& in) {
    SetFoundTableAt(all, in.shells == g_shots.his ? g_finds.his : g_net.mine.shells && in.shells == g_net.mine.shells ? g_finds.mine : nullptr, &g_finds);
}

inline FoundKeep* KeepSpot(Finds& f, uint32_t id) {
    for (uint32_t i = id * 2654435761u >> 20;; ++i)
        if (FoundKeep& k = f.keep[i % kFoundKeeps]; !k.id || k.id == id) return &k;
}
inline void KeepLess(Finds& f, LONG64 now) {
    memcpy(f.old, f.keep, sizeof(f.old));
    for (int all = 0; all < 2 && f.keeps > kFoundKeeps / 2; ++all) {
        memset(static_cast<void*>(f.keep), 0, sizeof(f.keep)), f.keeps = 0;
        for (const FoundKeep& k : f.old)
            if (k.id && (k.what == kFoundTaken || (!all && now - k.at < kFoundLasts * g_echo.freq))) *KeepSpot(f, k.id) = k, ++f.keeps;
    }
    ++f.full;
}
inline FoundKeep* Keep(Finds& f, uint32_t id, BYTE kind, BYTE what, bool mine, LONG64 now) {
    AcquireSRWLockExclusive(&f.lock);
    if (f.keeps >= kFoundKeeps * 3 / 4) KeepLess(f, now);
    FoundKeep* const k = f.keeps < kFoundKeeps * 3 / 4 ? KeepSpot(f, id) : nullptr;
    if (k) f.keeps += !k->id, *k = {id, kind, what, mine, false, now};
    ReleaseSRWLockExclusive(&f.lock);
    return k;
}
inline BYTE Holds(Finds& f, uint32_t id, LONG64 now) {
    AcquireSRWLockShared(&f.lock);
    const FoundKeep k = *KeepSpot(f, id);
    ReleaseSRWLockShared(&f.lock);
    if (!k.id) return kFoundNothing;
    if (k.what == kFoundTaken) return k.mine ? kFoundNothing : kFoundTaken;
    return now - k.at < kFoundLasts * g_echo.freq ? k.what : BYTE{kFoundNothing};
}
inline void Waits(Finds& f, uint32_t id, BYTE kind, BYTE what) {
    AcquireSRWLockExclusive(&f.door);
    if (f.waits < kFoundWaits) f.wait[f.waits++] = {id, kind, what};
    else InterlockedIncrement(&f.lost_waits);
    ReleaseSRWLockExclusive(&f.door);
}

inline void TakeSeen(Finds& f, const BYTE* e) {
    if (e && e[3] == 1 && FoundShared(e[2])) Waits(f, Rd<uint32_t>(e, 0x58), e[2], kFoundTaken);
}
inline int DrawKnown(Finds& f, BYTE* e, uint8_t sure, float far2, LONG64 now) {
    if (sure || !FoundWild(e[2]) || (Rd<uint32_t>(e, 4) & 0x20)) return -2;
    const uint32_t id = Rd<uint32_t>(e, 0x58);
    const BYTE bits = e[0x98], what = f.together ? Holds(f, id, now) : BYTE{kFoundNothing};
    if (what == kFoundTaken) return InterlockedIncrement(&f.hidden), 1;
    const BYTE won = what == kFoundWon ? 8 : 0;
    const bool other = (bits & 4) && (bits & 8) != won;
    if (what && (other || ((bits & 2) && ((bits & 4) || far2 < Rd<float>(g_echo.base, kFoundReach + e[2] * 0x18u))))) {
        if (!(bits & 4)) e[0x98] = static_cast<BYTE>((bits & 0xF5) | 4 | won), InterlockedIncrement(&f.same);
        else if (other) e[0x98] = static_cast<BYTE>((bits & ~8) | won), InterlockedIncrement(&f.turned);
        return won ? 0 : 1;
    }
    return bits & 4 ? -2 : -1;
}
inline void DrawSeen(Finds& f, const BYTE* e) {
    if (e[0x98] & 4) InterlockedIncrement(&f.drawn), Waits(f, Rd<uint32_t>(e, 0x58), e[2], e[0x98] & 8 ? kFoundWon : kFoundLost);
}
inline void FoundTakeHook(BYTE* e) {
    if (!g_found_hooks.dead) {
        __try {
            TakeSeen(g_finds, e);
        } __except (FeatureFault(GetExceptionInformation(), &g_found_hooks.dead, "crystals and plants")) {
        }
    }
    reinterpret_cast<void (*)(BYTE*)>(g_found_hooks.take.call_original)(e);
}
inline uint8_t FoundDrawHook(BYTE* m, BYTE* e, uint8_t sure, float far2) {
    int known = -2;
    if (!g_found_hooks.dead) {
        __try {
            known = DrawKnown(g_finds, e, sure, far2, Clock());
        } __except (FeatureFault(GetExceptionInformation(), &g_found_hooks.dead, "crystals and plants")) {
        }
    }
    if (known >= 0) return static_cast<uint8_t>(known);
    const uint8_t r = reinterpret_cast<uint8_t (*)(BYTE*, BYTE*, uint8_t, float)>(g_found_hooks.draw.call_original)(m, e, sure, far2);
    if (known == -1 && !g_found_hooks.dead) {
        __try {
            DrawSeen(g_finds, e);
        } __except (FeatureFault(GetExceptionInformation(), &g_found_hooks.dead, "crystals and plants")) {
        }
    }
    return r;
}

inline void TellFound(Finds& f, uint32_t id, BYTE kind, BYTE what) {
    f.mine[static_cast<uint32_t>(f.count) % kFoundSlots] = {2, id, kind, what, 0, 0};
    MemoryBarrier();
    InterlockedIncrement(&f.count), ++f.told;
}
inline void FromMe(Finds& f, const FoundIn& in) {
    const FoundWait* const w = f.work;
    AcquireSRWLockExclusive(&f.door);
    const int n = f.waits;
    memcpy(f.work, f.wait, sizeof(FoundWait) * static_cast<size_t>(n)), f.waits = 0;
    ReleaseSRWLockExclusive(&f.door);
    for (int i = 0; i < n; ++i) {
        if (!w[i].id || w[i].id == ~0u) continue;
        f.taken_here += w[i].what == kFoundTaken;
        if (FoundKeep* const k = Keep(f, w[i].id, w[i].kind, w[i].what, true, in.now)) k->tell = f.has_mine = true;
    }
}
inline void FromHim(Finds& f, Lost& lost, const FoundIn& in) {
    if (f.written - f.taken > kFoundSlots) f.late += f.written - f.taken - kFoundSlots, f.taken = f.written - kFoundSlots;
    for (; f.taken < f.written; ++f.taken) {
        const Found& e = f.his[static_cast<uint32_t>(f.taken) % kFoundSlots];
        if (e.state != 2) continue;
        if (e.what == kFoundPiece) { ++f.taken_there, LostIsTaken(lost, e.id, false); continue; }
        if (e.what == kFoundTaken) { ++f.taken_there, Keep(f, e.id, e.kind, e.what, false, in.now); continue; }
        const FoundKeep k = *KeepSpot(f, e.id);
        if (k.id && k.mine && (k.what == kFoundTaken || (in.decides && k.what != e.what && in.now - k.at < kFoundLasts * g_echo.freq))) { ++f.ties; continue; }
        Keep(f, e.id, e.kind, e.what, false, in.now);
    }
}
inline void KeepsGo(Finds& f, bool mine) {
    memcpy(f.old, f.keep, sizeof(f.old));
    AcquireSRWLockExclusive(&f.lock);
    memset(static_cast<void*>(f.keep), 0, sizeof(f.keep)), f.keeps = 0;
    for (const FoundKeep& k : f.old)
        if (k.id && k.mine != mine) *KeepSpot(f, k.id) = k, ++f.keeps;
    ReleaseSRWLockExclusive(&f.lock);
}
inline void FoundStep(Finds& f, Lost& lost, const FoundIn& in) {
    InterlockedExchange(&f.together, in.on && !in.title);
    if (in.title) {
        AcquireSRWLockExclusive(&f.door);
        f.waits = 0;
        ReleaseSRWLockExclusive(&f.door);
        if (f.has_mine) KeepsGo(f, true), f.has_mine = false;
    } else {
        FromMe(f, in);
    }
    if (!in.line) {
        if (!f.was_on) return;
        f.was_on = false, f.taken = f.written;
        return KeepsGo(f, false), LostHisGone(lost);
    }
    const bool again = f.was_on && in.round != f.round;
    if (!f.was_on || again)
        for (FoundKeep& k : f.keep) k.tell = k.id && k.mine;
    if (again) LostMeets(lost);
    f.was_on = true, f.round = in.round;
    FromHim(f, lost, in);
    if (in.title) return;
    int room = in.waits < kFoundSlots / 4 ? 16 : 0;
    while (lost.tells && room) --room, TellFound(f, lost.tell[--lost.tells], 0, kFoundPiece);
    for (int i = 0; i < 1024 && room; ++i) {
        FoundKeep& k = f.keep[f.tell_at = (f.tell_at + 1) % kFoundKeeps];
        if (!k.tell) continue;
        k.tell = false;
        if (k.what == kFoundTaken || in.now - k.at < kFoundLasts * g_echo.freq) --room, TellFound(f, k.id, k.kind, k.what);
    }
    BYTE* const m = in.world && in.on ? Global(kFoundManager) : nullptr;
    if (!m) return;
    for (int i = 0; i < kFoundSlice; ++i) {
        const BYTE* const e = m + 0xCA0 + static_cast<size_t>(f.at = (f.at + 1) % kFoundEntries) * kFoundEach;
        if (e[3] != 1 || !FoundShared(e[2])) continue;
        const uint32_t id = Rd<uint32_t>(e, 0x58), flags = Rd<uint32_t>(e, 4);
        const FoundKeep k = *KeepSpot(f, id);
        if (!k.id || k.mine || !(k.what == kFoundTaken || (k.what == kFoundLost && (flags & 6) && in.now - k.at < kFoundLasts * g_echo.freq))) continue;
        if (flags & 0x20) { ++f.marked; continue; }
        Call<void>(kFoundAway, 0, id), ++f.away;
    }
}
inline LONG FoundWaits(const Finds& f, const Tables& out) { return f.count - static_cast<LONG>(out.here[kFoundTable]); }
inline void FoundStep(bool world) {
    if (!g_found_hooks.on) return;
    const SkyIn line = SkyInNow(world && g_echo.sam_model);
    FoundIn in = {};
    in.title = g_echo.on_title, in.line = g_two_pcs && line.open, in.on = in.line && g_leave.phase == LeavePhase::Idle, in.world = line.world, in.decides = OwnsPeople(), in.now = Clock();
    if (g_net.play) in.waits = FoundWaits(g_finds, g_net.play->mine), in.round = g_net.play->round;
    Guarded(&g_found_hooks.dead, "crystals and plants", [&] { FoundStep(g_finds, g_ground.lost, in); });
    if (g_found_hooks.dead) InterlockedExchange(&g_finds.together, 0);
}
inline void PrepareFound(NearPage& page) {
    static const struct { uint32_t at; BYTE n, bytes[21]; } known[] = {
        {kFoundTake, 13, {0x48, 0x89, 0x74, 0x24, 0x20, 0x57, 0x48, 0x83, 0xEC, 0x20, 0x48, 0x8B, 0x35}},
        {0x1D08B6D, 4, {0x80, 0x79, 0x03, 0x01}},
        {0x1D08C7A, 3, {0x8B, 0x47, 0x58}},
        {kFoundAway, 16, {0x48, 0x89, 0x5C, 0x24, 0x08, 0x48, 0x89, 0x74, 0x24, 0x10, 0x57, 0x48, 0x83, 0xEC, 0x20, 0x48}},
        {0x1D11246, 2, {0x8B, 0xF2}},
        {kFoundDraw, 9, {0x4C, 0x8B, 0xCA, 0x4C, 0x8B, 0xD1, 0x45, 0x84, 0xC0}},
        {0x1D20954, 8, {0x8B, 0x42, 0x04, 0xC1, 0xE8, 0x05, 0xA8, 0x01}},
        {0x1D209F9, 7, {0x0F, 0xB6, 0x92, 0x98, 0x00, 0x00, 0x00}},
        {0x1D20A28, 10, {0xC4, 0xC1, 0x7A, 0x10, 0x04, 0xC0, 0xC5, 0xF8, 0x2F, 0xC3}},
        {0x1D20AE6, 17, {0x41, 0x80, 0xA1, 0x98, 0x00, 0x00, 0x00, 0xF5, 0x0C, 0x04, 0x41, 0x08, 0x81, 0x98, 0x00, 0x00, 0x00}},
        {0x1D20AFF, 14, {0x4C, 0x8D, 0x05, 0x3A, 0x31, 0x77, 0x02, 0xC4, 0xC1, 0x78, 0x2F, 0x5C, 0xC8, 0x04}},
        {0x1D19ED6, 21, {0xC4, 0xC1, 0x7A, 0x10, 0x1E, 0x45, 0x0F, 0xB6, 0x46, 0x04, 0x48, 0x8B, 0xD3, 0x48, 0x8B, 0xCE, 0xE8, 0x45, 0x6A, 0x00, 0x00}},
        {0x1D16F6A, 5, {0xBF, 0x00, 0x08, 0x00, 0x00}}, {0x1D16F93, 7, {0x48, 0x8D, 0x8D, 0xA0, 0x0C, 0x00, 0x00}}, {0x1D16FA8, 7, {0x48, 0x81, 0xC1, 0xA8, 0x00, 0x00, 0x00}},
    };
    FoundHooks& h = g_found_hooks;
    bool same = true;
    for (const auto& k : known) same = same && !memcmp(g_echo.base + k.at, k.bytes, k.n);
    h.on = same && h.take.Prepare(page, g_echo.base + kFoundTake, reinterpret_cast<const void*>(&FoundTakeHook), 5) &&
           h.draw.Prepare(page, g_echo.base + kFoundDraw, reinterpret_cast<const void*>(&FoundDrawHook), 9);
}
inline void CloseFound() { g_found_hooks.on = false, g_found_hooks.draw.Disable(), g_found_hooks.take.Disable(); }
inline void OpenFound() {
    if (!g_found_hooks.on || (g_found_hooks.take.Enable() && g_found_hooks.draw.Enable())) return;
    CloseFound(), g_found_hooks.no_room = true;
}
inline void LogFound() {
    const Finds& f = g_finds;
    g_log_now("crystals and plants%s%s: taken by me %ld, by him %ld, taken away here %ld (marked here and left %ld) | wild ones: drawn here %ld, drawn as he did %ld, changed to his %ld, his hidden %ld, drawn by both %ld | told %ld, known %d (too many %ld), late %ld, "
              "lost on the way in here %ld, made no sense %ld",
              g_found_hooks.on ? "" : g_found_hooks.no_room ? " (OFF, NO ROOM)" : " (OFF, DIFFERENT CODE)", g_found_hooks.dead ? " (OFF AFTER A FAULT)" : "", f.taken_here, f.taken_there, f.away, f.marked, f.drawn, f.same, f.turned, f.hidden, f.ties, f.told, f.keeps,
              f.full, f.late, f.lost_waits, f.odd);
    LogLost();
    LogFlights();
}

}
