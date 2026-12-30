#pragma once
#include <algorithm>
#include <intrin.h>

namespace ds2coop {

constexpr uint32_t kRoadManager = 0x623F9F8, kRailManager = 0x623F9C8;
constexpr uint32_t kOldStep = 0x1ED5D90;
constexpr uint32_t kOldFind = 0x1ED5970;
constexpr uint32_t kOldPower = 0x1EB1570;
constexpr uint32_t kOldPiece = 0x1E632B0;
constexpr uint32_t kOldPieceSaved = 0x1E6D695;
constexpr uint32_t kOldLine = 0x1E76210;
constexpr int kOlds = 512, kOldRails = 1024, kOldLines = 32, kOldSeats = 16, kOldEvents = 40;
constexpr int kOldBuilt = 2;
constexpr int kOldStay = 20;
constexpr int kOldAlive = 10;
constexpr uint32_t kOldBefore = 1, kOldAfter = 2, kOldOff = 4, kOldNew = 0x20, kOldPowered = 0x80;

struct OldRoad {
    uint32_t id;
    int level;
    uint32_t flags;
    LONG64 until;
};
struct OldRailLine { BYTE* line; int n; BYTE place[kOldSeats]; LONG64 until; };
struct OldRoads {
    bool on = false, rails_on = false, open = false;
    volatile LONG dead = 0;
    Detour step, find, power, piece, line;
    LONG64 looked = 0;
    volatile LONG64 ticked = 0;
    bool was_his = false;
    SRWLOCK lock = SRWLOCK_INIT;
    OldRoad road[kOlds] = {};
    const void* rail[kOldRails] = {};
    OldRailLine line_of[kOldLines] = {};
    volatile LONG roads = 0, rails = 0, lines = 0;
    volatile LONG thread = 0;
    alignas(8) BYTE entry[0x20] = {}, near_by[2][0x20] = {};
    OldRoad now = {};
    bool his = false, stands = false, raised = false;
    int asks = 0, instead = 0;
    uint32_t before = 0;
    int known = 0, records = 0, built_there = 0, linked = 0, stays = 0, busy = 0, events = 0, no_room = 0, rail_numbers = 0;
    volatile LONG shown = 0, powered = 0, kept_out = 0, true_ones = 0;
};
inline OldRoads g_old;

inline bool OldRuns() { return g_old.open && !g_old.dead && !g_echo.off && Clock() - g_old.ticked < g_echo.freq * kOldAlive; }
inline int OldAt(uint32_t id) {
    const OldRoad *const first = g_old.road, *const end = first + g_old.roads;
    const OldRoad* const r = std::lower_bound(first, end, id, [](const OldRoad& a, uint32_t b) { return a.id < b; });
    return r != end && r->id == id ? static_cast<int>(r - first) : -1;
}
inline bool OldGet(uint32_t id, OldRoad* out) {
    AcquireSRWLockShared(&g_old.lock);
    __try {
        const int at = OldAt(id);
        return at >= 0 && (*out = g_old.road[at], true);
    } __finally {
        ReleaseSRWLockShared(&g_old.lock);
    }
}
inline bool OldFree(const BYTE* e) { return !e[0x15] && !e[0x14] && !e[0x17] && !(Rd<uint32_t>(e, 0x18) & kOldOff); }
inline void OldBuilt(BYTE* to, const BYTE* own, uint32_t flags) {
    const float whole = 100, none = 0;
    memcpy(to, own, 0x1C);
    flags = (Rd<uint32_t>(own, 0x18) & 0x18) | (flags & (kOldBefore | kOldAfter | kOldPowered));
    memcpy(to + 0xC, &whole, 4), memcpy(to + 0x10, &none, 4), to[0x14] = 0, to[0x15] = 1, memcpy(to + 0x18, &flags, 4);
}

inline bool OldTurns(const BYTE* e) { return e[0x14] ? Rd<float>(e, 0x10) >= 1 : e[0x15] && Rd<float>(e, 0xC) <= 0; }
inline void OldBegin(BYTE* e) {
    OldRoads& s = g_old;
    s.his = OldGet(Rd<uint32_t>(e, 8), &s.now), s.raised = false, s.asks = s.instead = 0, s.before = Rd<uint32_t>(e, 0x18);
    s.stands = s.his && OldFree(e);
    if (s.stands) OldBuilt(s.entry, e, s.now.flags), InterlockedIncrement(&s.shown);
    else memcpy(s.entry, e, 0x1C);
}
inline void OldRemember(uint32_t flags) {
    if (flags == g_old.now.flags) return;
    AcquireSRWLockExclusive(&g_old.lock);
    __try {
        if (const int at = OldAt(g_old.now.id); at >= 0) g_old.road[at].flags = flags;
    } __finally {
        ReleaseSRWLockExclusive(&g_old.lock);
    }
}
inline void OldEnd(BYTE* e) {
    OldRoads& s = g_old;
    uint32_t flags = Rd<uint32_t>(s.entry, 0x18);
    if (s.stands) {
        const uint32_t own = s.before & ~kOldNew;
        if (own != s.before) memcpy(e + 0x18, &own, 4);
        return OldRemember(flags);
    }
    if (s.instead & 1) flags = (flags & ~kOldBefore) | (s.before & kOldBefore);
    if (s.instead & 2) flags = (flags & ~kOldAfter) | (s.before & kOldAfter);
    if (s.raised) flags &= ~kOldPowered;
    if (s.his) OldRemember(s.raised ? kOldPowered : 0);
    if (flags != s.before) memcpy(e + 0x18, &flags, 4);
}
inline void OldStep(BYTE* m, float dt, BYTE* e, BYTE* live, BYTE turns) {
    const auto original = reinterpret_cast<void (*)(BYTE*, float, BYTE*, BYTE*, BYTE)>(g_old.step.call_original);
    if (!g_old.roads || !e || !live || !OldRuns()) return original(m, dt, e, live, turns);
    if (turns && OldTurns(e)) original(m, dt, e, nullptr, turns);
    if (turns) turns = 0;
    if (InterlockedCompareExchange(&g_old.thread, static_cast<LONG>(GetCurrentThreadId()), 0)) return original(m, dt, e, live, turns);
    BYTE* with = g_old.entry;
    __try {
        __try {
            OldBegin(e);
        } __except (FeatureFault(GetExceptionInformation(), &g_old.dead, "the host's roads, an entry")) {
            with = e, InterlockedExchange(&g_old.thread, 0);
        }
        original(m, dt, with, live, turns);
        if (with != e) {
            __try {
                OldEnd(e);
            } __except (FeatureFault(GetExceptionInformation(), &g_old.dead, "the host's roads, after an entry")) {
            }
        }
    } __finally {
        InterlockedExchange(&g_old.thread, 0);
    }
}
inline void OldStepHook(BYTE* m, float dt, BYTE* e, BYTE* live, BYTE turns) {
    OldStep(m, dt, e, live, turns);
    if (!g_old.shown || !e || !live || !e[0x15] || !(Rd<uint32_t>(e, 0x18) & kOldNew)) return;
    const BYTE* const x = Rd<const BYTE*>(live, 0);
    if (!x || !x[0x51D] || x[0x518]) return;
    const uint32_t flags = Rd<uint32_t>(e, 0x18) & ~kOldNew;
    memcpy(e + 0x18, &flags, 4);
}
inline BYTE* OldNear(BYTE* e) {
    OldRoads& s = g_old;
    const int which = s.asks++;
    OldRoad r;
    if (which > 1 || !e || !OldGet(Rd<uint32_t>(e, 8), &r)) return e;
    BYTE* const to = s.near_by[which];
    if (OldFree(e)) return OldBuilt(to, e, r.flags), s.instead |= 1 << which, to;
    if (!e[0x15] || !(r.flags & kOldPowered)) return e;
    const uint32_t flags = Rd<uint32_t>(e, 0x18) | kOldPowered;
    return memcpy(to, e, 0x1C), memcpy(to + 0x18, &flags, 4), to;
}
inline BYTE* OldFindHook(BYTE* m, uint32_t id, uint32_t region) {
    BYTE* const e = reinterpret_cast<BYTE* (*)(BYTE*, uint32_t, uint32_t)>(g_old.find.call_original)(m, id, region);
    if (!g_old.thread || g_old.thread != static_cast<LONG>(GetCurrentThreadId()) || g_old.dead) return e;
    __try {
        return OldNear(e);
    } __except (FeatureFault(GetExceptionInformation(), &g_old.dead, "the host's roads, a neighbour")) {
    }
    return e;
}
inline bool OldPowers(const BYTE* o) {
    const BYTE* const all = Rd<const BYTE*>(Global(kBuildings), 0x28);
    const BYTE* const kind = all ? Rd<const BYTE*>(all, o[0x29] == 0xE ? 0x20 + o[0x28] * 8 : 0x138 + o[0x29] * 8) : nullptr;
    const BYTE* const set = kind ? Rd<const BYTE*>(kind, 0x30) : nullptr;
    return set && static_cast<uint32_t>(g_old.now.level) >= Rd<uint32_t>(set, 0x4EC);
}
inline BYTE OldPowerHook(BYTE* o) {
    const BYTE own = reinterpret_cast<BYTE (*)(BYTE*)>(g_old.power.call_original)(o);
    if (own || !g_old.his || g_old.thread != static_cast<LONG>(GetCurrentThreadId()) || g_old.dead) return own;
    __try {
        if (OldPowers(o)) return g_old.raised = true, InterlockedIncrement(&g_old.powered), static_cast<BYTE>(1);
    } __except (FeatureFault(GetExceptionInformation(), &g_old.dead, "the host's roads, charging")) {
    }
    return own;
}
inline BYTE OldPieceHook(void* x, const void* fact) {
    const BYTE* const back = CameFrom(g_old.piece, _ReturnAddress());
    const BYTE own = reinterpret_cast<BYTE (*)(void*, const void*)>(g_old.piece.call_original)(x, fact);
    if (own || !g_old.rails || !OldRuns()) return own;
    AcquireSRWLockShared(&g_old.lock);
    const bool his = std::binary_search(g_old.rail, g_old.rail + g_old.rails, fact);
    ReleaseSRWLockShared(&g_old.lock);
    if (!his) return own;
    if (back == g_echo.base + kOldPieceSaved) return InterlockedIncrement(&g_old.true_ones), own;
    return 1;
}
inline BYTE* OldRoom(BYTE* had, size_t n) {
    if (had) return Call<BYTE*>(0xE1D70, had, n);
    BYTE* const t = static_cast<BYTE*>(reinterpret_cast<void**>(__readgsqword(0x58))[0]);
    if (!t[0x18A8]) Call<void>(0x2AC7E78);
    if (!Rd<BYTE*>(t, 0x1A68)) { BYTE* const one = Global(0xA1B8970); memcpy(t + 0x1A68, &one, 8); }
    BYTE* const from = Rd<BYTE*>(t, 0x1A68);
    return reinterpret_cast<BYTE* (*)(BYTE*, size_t, size_t)>(Rd<void*>(Rd<BYTE*>(from, 0), 0xA0))(from, n, 16);
}
inline void OldLineHook(BYTE* line, BYTE* out) {
    OldRailLine was = {};
    if (g_old.lines) {
        AcquireSRWLockShared(&g_old.lock);
        for (int i = 0; i < g_old.lines && i < kOldLines; ++i)
            if (g_old.line_of[i].line == line) was = g_old.line_of[i];
        ReleaseSRWLockShared(&g_old.lock);
    }
    if (!was.line) return reinterpret_cast<void (*)(BYTE*, BYTE*)>(g_old.line.call_original)(line, out);
    InterlockedIncrement(&g_old.kept_out);
    const int first = Rd<int>(out, 0), n = first + was.n, room = n + 16;
    if (n > Rd<int>(out, 4)) {
        BYTE* const to = OldRoom(Rd<BYTE*>(out, 8), static_cast<size_t>(room));
        if (!to) return;
        memcpy(out + 4, &room, 4), memcpy(out + 8, &to, 8);
    }
    if (was.n) memcpy(Rd<BYTE*>(out, 8) + first, was.place, static_cast<size_t>(was.n));
    memcpy(out, &n, 4);
}

struct OldIn {
    bool world, his;
    bool waits;
    bool me;
    double my_at[3];
    LONG64 now;
};
struct OldWant { uint64_t name; uint32_t id; int level; };
inline int OldHisLevel(const Roads& s, uint32_t number) {
    for (int i = 1; i < kRoads; ++i) {
        const Road& h = s.his[i];
        if (h.state == 2 && h.number == number && h.run == s.peer && h.to == s.run) return h.level;
    }
    return 0;
}
inline void OldAdd(OldRoad* list, int& n, uint32_t id, int level) {
    if (!id || id == ~0u) return;
    for (int i = 0; i < n; ++i)
        if (list[i].id == id) return;
    n < kOlds ? (void)(list[n++] = {id, level, 0, 0}) : (void)++g_old.no_room;
}
inline int OldRoadsWanted(OldRoads& s, BYTE* b, OldWant* want, int wants, OldRoad* list) {
    int n = 0;
    std::sort(want, want + wants, [](const OldWant& x, const OldWant& y) { return x.name < y.name; });
    auto* const lock = reinterpret_cast<SRWLOCK*>(b + 0x60);
    AcquireSRWLockShared(lock);
    __try {
        const int count = Rd<int>(b, 0x1D0);
        BYTE* const* const all = Rd<BYTE* const*>(b, 0x1D8);
        s.records = count;
        for (int i = 0; all && wants && i < count && i < kBuildLimit; ++i) {
            if (!all[i]) continue;
            const uint64_t name = Rd<uint64_t>(all[i], 8);
            const OldWant* const x = std::lower_bound(want, want + wants, name, [](const OldWant& a, uint64_t y) { return a.name < y; });
            if (x != want + wants && x->name == name) OldAdd(list, n, Rd<uint32_t>(all[i], 0x230), x->level);
        }
    } __finally {
        ReleaseSRWLockShared(lock);
    }
    for (int k = 0; k < wants; ++k) OldAdd(list, n, want[k].id, want[k].level);
    return n;
}
inline bool OldUnder(const BYTE* r, uint32_t id, const double* at) {
    const BYTE* live = Rd<const BYTE*>(r, 0x70);
    for (int i = 0, n = Rd<int>(r, 0x68); live && i < n && i < 4096; ++i, live += 0x40) {
        const BYTE* const x = Rd<const BYTE*>(live, 0);
        if (!x || Rd<uint32_t>(live, 0x10) != id) continue;
        bool in = x[0x51D] != 0;
        for (size_t k = 0; k < 3; ++k) in = in && at[k] > Rd<float>(x, 0x160 + k * 4) - 3 && at[k] < Rd<float>(x, 0x170 + k * 4) + (k == 2 ? 6 : 3);
        return in;
    }
    return false;
}
inline void OldRailsWanted(OldRoads& s, const uint32_t* number, int n, const OldIn& in) {
    static const void* fact[kOldRails];
    int facts = 0;
    BYTE* const r = Global(kRailManager);
    BYTE* const lines = r ? Rd<BYTE*>(r, 0x20) : nullptr;
    for (int i = 0, count = r ? Rd<int>(r, 0x18) : 0; lines && s.rails_on && n && i < count && i < 256; ++i) {
        BYTE* const line = lines + static_cast<size_t>(i) * 0x3B8;
        const BYTE *const parts = Rd<const BYTE*>(line, 0x18), *part = Rd<const BYTE*>(line, 0x328);
        const int before = facts;
        for (int k = 0, m = Rd<int>(line, 0x320); part && parts && k < m; ++k, part += 0x40) {
            const uint32_t is = Rd<uint32_t>(part, 0x38);
            if (std::find(number, number + n, is) == number + n) continue;
            const int* const at = Rd<const int*>(part, 0x18);
            for (int j = 0, of = Rd<int>(part, 0x10); at && j < of; ++j) {
                if (at[j] < 0 || at[j] >= Rd<int>(line, 0x10)) continue;
                const BYTE* const piece = Rd<const BYTE*>(parts + static_cast<size_t>(at[j]) * 0xF8, 0x88);
                const void* const f = piece ? Rd<const void*>(piece, 0x98) : nullptr;
                if (f) facts < kOldRails ? (void)(fact[facts++] = f) : (void)++s.no_room;
            }
        }
        if (facts == before) continue;
        int at = 0;
        while (at < s.lines && s.line_of[at].line != line) ++at;
        if (at == s.lines) {
            if (at == kOldLines) { facts = before, ++s.no_room; continue; }
            OldRailLine x = {};
            struct { int n, room; BYTE* to; } out = {0, kOldSeats, x.place};
            if (Rd<int>(line, 0x1D8) + Rd<int>(line, 0x1E8) > kOldSeats) { facts = before, ++s.no_room; continue; }
            reinterpret_cast<void (*)(BYTE*, BYTE*)>(s.line.call_original)(line, reinterpret_cast<BYTE*>(&out));
            x.line = line, x.n = out.n;
            AcquireSRWLockExclusive(&s.lock);
            s.line_of[at] = x, ++s.lines;
            ReleaseSRWLockExclusive(&s.lock);
        }
        s.line_of[at].until = in.now + 2 * g_echo.freq;
    }
    std::sort(fact, fact + facts), facts = static_cast<int>(std::unique(fact, fact + facts) - fact);
    const bool other = facts != s.rails || memcmp(fact, s.rail, static_cast<size_t>(facts) * 8);
    AcquireSRWLockExclusive(&s.lock);
    if (other) memcpy(s.rail, fact, static_cast<size_t>(facts) * 8), InterlockedExchange(&s.rails, facts);
    for (int i = s.lines; i-- > 0;)
        if (s.line_of[i].until <= in.now) s.line_of[i] = s.line_of[s.lines - 1], --s.lines;
    ReleaseSRWLockExclusive(&s.lock);
    if (other && s.events < kOldEvents && ++s.events) Event("host's monorails: %d pieces are shown as at the host's, of %d buildings, on %ld lines", facts, n, s.lines);
}
inline void OldLook(OldRoads& s, const Roads& told, const OldIn& in) {
    static OldWant want[kRoads];
    static uint32_t rail[kRoads];
    static OldRoad list[kOlds];
    BYTE *const b = Global(kBuildings), *const r = Global(kRoadManager);
    if (!b || !r) return;
    int wants = 0, rails = 0, n = 0;
    s.known = 0;
    if (in.his) SameEach(b, [&](BYTE* o) {
        const uint32_t number = Rd<uint32_t>(o, 0x70);
        if (!RoadKind(o[0x28]) || !number || number >= kFirstNumber || wants == kRoads || rails == kRoads) return;
        ++s.known;
        const int his = OldHisLevel(told, number);
        if (his < kOldBuilt || his <= o[0x3F5]) return;
        if (o[0x28] == 0x19) return void(o[0x3F5] < kOldBuilt ? rail[rails++] = number : 0);
        const BYTE* const c = Rd<const BYTE*>(o, 0x428);
        const BYTE* const state = c ? Rd<const BYTE*>(c, 0x58) : nullptr;
        want[wants++] = {Rd<uint64_t>(o, 0x68), state ? Rd<uint32_t>(state, 0x60) : 0, his};
    });
    if (in.his) n = OldRoadsWanted(s, b, want, wants, list);
    auto* const lock = reinterpret_cast<SRWLOCK*>(r + 0x28);
    if (!TryAcquireSRWLockShared(lock)) return void(++s.busy);
    __try {
        const int with_building = n;
        if (const BYTE* const res = Rd<const BYTE*>(r, 0x40)) {
            const BYTE* const* const part = Rd<const BYTE* const*>(res, 0x28);
            for (int i = 0, m = Rd<int>(res, 0x20); part && i < m; ++i) {
                if (!part[i] || Rd<uint16_t>(part[i], 0x26) != Rd<uint32_t>(r, 0x30)) continue;
                for (int k = 0; k < with_building; ++k) {
                    if (list[k].id != Rd<uint32_t>(part[i], 0x38)) continue;
                    const uint32_t* const ids = Rd<const uint32_t*>(part[i], 0x48);
                    for (int j = 0, of = Rd<int>(part[i], 0x40); ids && j < of; ++j) OldAdd(list, n, ids[j], list[k].level);
                }
            }
        }
        s.built_there = wants, s.linked = n - with_building, s.stays = 0;
        for (int i = 0; i < s.roads; ++i) {
            OldRoad x = s.road[i];
            if (std::find_if(list, list + n, [&](const OldRoad& y) { return y.id == x.id; }) != list + n) continue;
            if (!x.until) x.until = in.now + kOldStay * g_echo.freq;
            if (in.me && in.now < x.until && n < kOlds && OldUnder(r, x.id, in.my_at)) list[n++] = x, ++s.stays;
        }
    } __finally {
        ReleaseSRWLockShared(lock);
    }
    std::sort(list, list + n, [](const OldRoad& x, const OldRoad& y) { return x.id < y.id; });
    AcquireSRWLockExclusive(&s.lock);
    bool other = n != s.roads;
    for (int i = 0; i < n; ++i) {
        const int at = OldAt(list[i].id);
        other = other || at < 0 || s.road[at].level != list[i].level;
        if (at >= 0 && s.road[at].level == list[i].level) list[i].flags = s.road[at].flags;
    }
    memcpy(s.road, list, static_cast<size_t>(n) * sizeof(OldRoad)), InterlockedExchange(&s.roads, n);
    ReleaseSRWLockExclusive(&s.lock);
    if (other) {
        r[0xE0] = 1;
        if (s.events < kOldEvents && ++s.events)
            Event("host's roads: %d pieces are shown as at the host's (%d of them without a terminal, %d only because I am on them); terminals here %d, finished only there %d", n, s.linked, s.stays, s.known, wants);
    }
    OldRailsWanted(s, rail, rails, in), s.rail_numbers = rails;
}
inline void OldForget(OldRoads& s) {
    if (!s.roads && !s.rails && !s.lines) return;
    AcquireSRWLockExclusive(&s.lock);
    InterlockedExchange(&s.roads, 0), InterlockedExchange(&s.rails, 0), InterlockedExchange(&s.lines, 0);
    ReleaseSRWLockExclusive(&s.lock);
}
inline void OldRun(OldRoads& s, const Roads& told, const OldIn& in) {
    InterlockedExchange64(&s.ticked, Clock());
    if (!in.world) return OldForget(s);
    if (in.his && in.waits) return;
    if (!in.his && !s.was_his && !s.roads && !s.rails && !s.lines) return;
    if (in.his == s.was_his && in.now - s.looked < g_echo.freq / 2) return;
    s.looked = in.now, s.was_his = in.his;
    Guarded(&s.dead, "the host's roads", [&] { OldLook(s, told, in); });
}
inline OldIn OldInOf(const SkyIn& line, bool world, bool two) {
    OldIn in = {};
    in.world = world && !g_echo.on_title, in.now = Clock();
    in.waits = !line.world || (g_echo.s.bits0 & kLeaveBits);
    in.his = in.world && two && line.guest && line.open && g_leave.phase == LeavePhase::Idle && g_roads.on && !g_roads.dead;
    return in;
}
inline void OldRoadsStep(bool world) {
    if (!g_old.open) return;
    OldIn in = OldInOf(SkyInNow(world && g_echo.sam_model), world, g_two_pcs);
    if (const BYTE* const sam = in.world ? static_cast<const BYTE*>(g_echo.sam_model ? g_echo.sam_entity : nullptr) : nullptr) in.me = true, memcpy(in.my_at, sam + 0xE8, 24);
    OldRun(g_old, g_roads, in);
}

inline void PrepareOldRoads(NearPage& page) {
    struct Known { uint32_t at; BYTE n, bytes[14]; };
    static const Known known[] = {
        {0x1ED5DDE, 6, {0xC4, 0xC1, 0x7A, 0x10, 0x40, 0x10}},
        {0x1ED5DEA, 7, {0x66, 0x41, 0xC7, 0x40, 0x14, 0x00, 0x01}},
        {0x1ED5E11, 6, {0xC4, 0xC1, 0x78, 0x2F, 0x70, 0x0C}},
        {0x1ED5E1D, 5, {0x41, 0xC6, 0x40, 0x15, 0x00}},
        {0x1ED5E6A, 4, {0x80, 0x7B, 0x15, 0x00}},
        {0x1ED5ED1, 5, {0xE8, 0x9A, 0xFA, 0xFF, 0xFF}},
        {0x1ED5EF2, 5, {0xE8, 0x79, 0xFA, 0xFF, 0xFF}},
        {0x1ED6128, 6, {0x83, 0xC9, 0x01, 0x41, 0x89, 0x0B}},
        {0x1ED613B, 6, {0x83, 0xC9, 0x02, 0x41, 0x89, 0x0B}},
        {0x1ED619C, 7, {0xE8, 0xCF, 0xB3, 0xFD, 0xFF, 0x84, 0xC0}},
        {0x1ED6329, 3, {0x8B, 0x4B, 0x18}}, {0x1ED6332, 4, {0x0F, 0xBA, 0xE9, 0x07}},
        {0x1ED63A1, 7, {0x80, 0xB9, 0x1D, 0x05, 0x00, 0x00, 0x00}},
        {0x1ED5870, 5, {0xE8, 0x1B, 0x05, 0x00, 0x00}}, {0x1ED587D, 4, {0x48, 0x83, 0xC3, 0x1C}},
        {0x1ED1085, 3, {0x6B, 0xD0, 0x1C}}, {0x1ED1092, 7, {0x48, 0x8B, 0x96, 0xC8, 0x00, 0x00, 0x00}},
        {0x1ED55C4, 7, {0x80, 0xBF, 0xE0, 0x00, 0x00, 0x00, 0x00}},
        {0x1EB159F, 7, {0x0F, 0xB6, 0xB7, 0xF5, 0x03, 0x00, 0x00}},
        {0x1EB15D0, 8, {0x48, 0x8B, 0x84, 0xC1, 0x38, 0x01, 0x00, 0x00}}, {0x1EB15DE, 5, {0x48, 0x8B, 0x44, 0xC1, 0x20}},
        {0x1EB15E8, 4, {0x48, 0x8B, 0x40, 0x30}}, {0x1EB15EC, 6, {0x3B, 0xB0, 0xEC, 0x04, 0x00, 0x00}},
        {0x1269740, 7, {0x49, 0x8B, 0xBD, 0xD8, 0x01, 0x00, 0x00}}, {0x1269749, 7, {0x49, 0x63, 0x85, 0xD0, 0x01, 0x00, 0x00}},
        {0x1269781, 7, {0x44, 0x39, 0xBB, 0x30, 0x02, 0x00, 0x00}}, {0x1ED5022, 4, {0x48, 0x8B, 0x58, 0x08}},
        {0x1ED1E18, 8, {0x48, 0x8B, 0x4F, 0x28, 0x48, 0x63, 0x47, 0x20}}, {0x1ED1E33, 4, {0x66, 0x39, 0x50, 0x26}},
        {0x1ED1E49, 3, {0x3B, 0x70, 0x38}}, {0x1ED1E4E, 8, {0x48, 0x8B, 0x78, 0x48, 0x48, 0x63, 0x40, 0x40}}, {0x1ED1FDD, 3, {0x89, 0x46, 0x30}},
        {0x1ED29C4, 8, {0xC5, 0xFC, 0x10, 0x89, 0x60, 0x01, 0x00, 0x00}}, {0x1ED5840, 9, {0x48, 0x83, 0x38, 0x00, 0x74, 0x05, 0x39, 0x70, 0x10}},
    };
    static const Known rails[] = {
        {0x1E6D690, 7, {0xE8, 0x1B, 0x5C, 0xFF, 0xFF, 0x84, 0xC0}},
        {0x1E6A043, 7, {0x48, 0x8B, 0x91, 0x98, 0x00, 0x00, 0x00}}, {0x1E77AFF, 10, {0x48, 0x8B, 0x07, 0x48, 0x8B, 0x90, 0x98, 0x00, 0x00, 0x00}},
        {0x1E732F0, 14, {0x49, 0x8B, 0x86, 0x88, 0x00, 0x00, 0x00, 0x48, 0x8B, 0x90, 0x98, 0x00, 0x00, 0x00}},
        {0x1E7600C, 7, {0x4C, 0x8B, 0xB9, 0x28, 0x03, 0x00, 0x00}}, {0x1E7601D, 7, {0x48, 0xC1, 0xE6, 0x06, 0x49, 0x03, 0xF7}},
        {0x1E7609C, 4, {0x45, 0x8B, 0x47, 0x38}}, {0x1E760E5, 8, {0x4D, 0x8B, 0x77, 0x18, 0x49, 0x63, 0x47, 0x10}}, {0x1E76109, 7, {0x48, 0x69, 0xD8, 0xF8, 0x00, 0x00, 0x00}},
        {0x1E6D98C, 4, {0x49, 0x8B, 0x5F, 0x20}}, {0x1E6D992, 4, {0x49, 0x63, 0x47, 0x18}}, {0x1E6D998, 7, {0x4C, 0x69, 0xF0, 0xB8, 0x03, 0x00, 0x00}},
        {0x1E763AC, 5, {0x88, 0x1C, 0x38, 0xFF, 0x06}}, {0x1E762D2, 3, {0x3B, 0x6E, 0x04}},
        {0x1E7631F, 5, {0xB8, 0x68, 0x1A, 0x00, 0x00}}, {0x1E76344, 6, {0xFF, 0x90, 0xA0, 0x00, 0x00, 0x00}}, {0x1E7636D, 5, {0xE8, 0xFE, 0xB9, 0x26, 0xFE}},
    };
    OldRoads& s = g_old;
    const auto same = [](const auto& list) { bool yes = true; for (const Known& k : list) yes = yes && !memcmp(g_echo.base + k.at, k.bytes, k.n); return yes; };
    const auto hook = [&](Detour& d, uint32_t at, const void* fn, size_t n) { return d.Prepare(page, g_echo.base + at, fn, n); };
    s.step = s.find = s.power = s.piece = s.line = {}, s.open = false;
    s.on = same(known) && hook(s.step, kOldStep, reinterpret_cast<const void*>(&OldStepHook), 11) && hook(s.find, kOldFind, reinterpret_cast<const void*>(&OldFindHook), 5) && hook(s.power, kOldPower, reinterpret_cast<const void*>(&OldPowerHook), 5);
    s.rails_on = s.on && same(rails) && hook(s.piece, kOldPiece, reinterpret_cast<const void*>(&OldPieceHook), 5) && hook(s.line, kOldLine, reinterpret_cast<const void*>(&OldLineHook), 5);
    if (!s.on || !s.rails_on) Event("host's roads: the game's code differs, or there is no room for the hooks: %s", s.on ? "only the monorails stay as they are here" : "roads and monorails stay as they are here");
}
inline void CloseOldRoads() { g_old.open = false, g_old.step.Disable(), g_old.find.Disable(), g_old.power.Disable(), g_old.piece.Disable(), g_old.line.Disable(); }
inline void OpenOldRoads(bool two) {
    OldRoads& s = g_old;
    if (!two || !s.on) return;
    if (s.rails_on) s.rails_on = s.line.Enable() && s.piece.Enable();
    s.open = s.power.Enable() && s.find.Enable() && s.step.Enable();
    if (!s.open) CloseOldRoads();
}
inline void OldCount(const BYTE* r, int* his, int* wrong) {
    auto* const lock = reinterpret_cast<SRWLOCK*>(const_cast<BYTE*>(r) + 0x28);
    if (!TryAcquireSRWLockShared(lock)) return void(*his = *wrong = -1);
    __try {
        const BYTE *live = Rd<const BYTE*>(r, 0x70), *const list = Rd<const BYTE*>(r, 0xC8);
        const int entries = Rd<int>(r, 0xC0);
        for (int i = 0, n = Rd<int>(r, 0x68); live && list && i < n && i < 4096; ++i, live += 0x40) {
            const BYTE* const x = Rd<const BYTE*>(live, 0);
            if (!x || !x[0x51D] || x[0x518]) continue;
            for (int k = 0; k < entries; ++k) {
                const BYTE* const e = list + static_cast<size_t>(k) * 0x1C;
                if (Rd<uint32_t>(e, 8) != Rd<uint32_t>(live, 0x10) || Rd<uint32_t>(e, 4) != Rd<uint32_t>(r, 0x30) || e[0x15] || e[0x17]) continue;
                ++*(OldAt(Rd<uint32_t>(e, 8)) >= 0 ? his : wrong);
            }
        }
    } __finally {
        ReleaseSRWLockShared(lock);
    }
}
inline void LogOldRoads() {
    OldRoads& s = g_old;
    if (!g_log_now || !(s.open || !s.on)) return;
    int his = 0, wrong = 0;
    if (const BYTE* const r = s.open && !s.dead ? Global(kRoadManager) : nullptr) Guarded(&s.dead, "the host's roads, counting", [&] { OldCount(r, &his, &wrong); });
    g_log_now("host's roads%s%s: terminals here %d, finished only at the host's %d, in the game's list of terminals %d | pieces: as at the host's %ld, standing now %d, standing without a reason %d, without a terminal %d, only because I am on them %d | looked at %ld times, charging as at the host's %ld times, the game was busy %d, no room %d",
              s.on ? "" : " (OFF, DIFFERENT CODE)", s.dead ? " (OFF AFTER A FAULT)" : "", s.known, s.built_there, s.records, s.roads, his, wrong, s.linked, s.stays, s.shown, s.powered, s.busy, s.no_room);
    if (s.rails || s.lines || s.kept_out || !s.rails_on)
        g_log_now("host's monorails%s: buildings finished only at the host's %d, pieces %ld, lines %ld | a line's carriages saved as they were before %ld times, true answers for the save %ld", s.rails_on ? "" : " (OFF)", s.rail_numbers, s.rails, s.lines, s.kept_out, s.true_ones);
}

}
