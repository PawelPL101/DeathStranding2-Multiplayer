#pragma once

namespace ds2coop {

constexpr uint32_t kRopeBuilding = 0x32860A0;
constexpr uint32_t kRopePart = 0x328B3E8;
constexpr uint32_t kRopeHands = 0x12C6520;
constexpr uint32_t kRopeClean = 0x12C6F20;
constexpr int kRopeKind = 0xB, kRopeBends = 30, kRopeFlips = 32, kRopeNodes = 0x140, kRopeNode = 0xD0, kRopeIn = 0x120;
constexpr uint32_t kRopeSent = 0x23C;
constexpr int kRopeQuiet = 8;
constexpr uint32_t kRopePartOf = 0x12ECC60;
constexpr uint32_t kRopeSearch = 0x12ED1B8;
constexpr double kRopeBlink = 0.1, kRopeBlinkOn = 0.5;
constexpr double kRopeSame = 1.5, kRopeAnew = 0.25;

struct RopeFlip { LONG64 at; uint32_t flags, unused; };
struct RopeHeld {
    BYTE state;
    BYTE whose;
    BYTE joint[2];
    int number, bends;
    LONG64 since, bent;
    double place[3];
    float bend[kRopeBends][3];
    RopeFlip flip[kRopeFlips];
    int flips;
};
struct RopeField { uint16_t at, bytes; };
constexpr RopeField kRopeFields[] = {{0xAC, 8}, {0xD0, 4}, {0xE0, 0x18}, {0x190, 0x1C}, {0x1B8, 4}, {0x1C0, 0x3C4}, {0x5A0, 0x50}, {0x600, 0x10}, {0x63C, 0x1C}, {0x668, 8}};
constexpr int kRopeKept = 0x600, kRopeShape = 0x460, kRopeShapeBytes = 0x43C;

struct Rope {
    RopeHeld mine[1] = {}, his[1] = {};
    volatile LONG dead = 0, late_dead = 0, refused = 0;
    bool on = false;
    Detour hands, part_of;
    BYTE* volatile taken_by_him = nullptr;
    volatile LONG not_offered = 0;
    LONG64 blink = 0;
    int blinks = 0;
    int holds = 0;
    LONG64 looked = 0, said = 0;
    int phase = 0, ticks = 0, number = 0, again = 0;
    BYTE* building = nullptr;
    BYTE* volatile part = nullptr;
    LONG64 thrown = 0;
    int throws = 0;
    LONG64 key = 0, tried = 0, tried_for = 0, bends_of = 0, logged = 0;
    BYTE fields[kRopeKept] = {}, bit2 = 0, woke = 0;
    BYTE shape[kRopeShapeBytes] = {};
    const BYTE* list = nullptr;
    int nodes = 0;
    BYTE node[kRopeNodes * kRopeNode] = {};
    int bends = 0;
    float bend[kRopeBends][3] = {};
    int told = 0, taken = 0, let_go = 0, no_anchor = 0, not_ready = 0, too_far = 0, my_sam = 0, gone = 0, unsafe = 0, by_place = 0, lines = 0;
    volatile LONG skipped = 0;
    int shifts = 0;
    double most_shift = 0;
};
inline Rope g_rope;

struct RopeIn {
    bool world, two, open, shown, leaving, hands;
    BYTE* sam;
    int state;
    LONG64 now, shown_at;
    double hand[2][3];
};

inline bool GoodRope(const RopeHeld& h) {
    if (h.whose > 2 || h.joint[0] >= kJoints || h.joint[1] >= kJoints || h.number <= 0 || h.bends < 0 || h.bends > kRopeBends || h.since <= 0 || h.bent < 0 || !SanePlace(h.place) || h.flips < 1) return false;
    for (int i = 0; i < h.bends; ++i)
        for (int k = 0; k < 3; ++k)
            if (!(fabs(h.bend[i][k] - h.place[k]) < 300)) return false;
    for (const RopeFlip& f : h.flip)
        if (f.at && (f.flags & ~kRopeSent)) return false;
    return true;
}
constexpr Field kRopeFieldsSent[] = {{offsetof(RopeHeld, whose), 3, false}, {offsetof(RopeHeld, number), 8, false}, {offsetof(RopeHeld, since), 8, true}, {offsetof(RopeHeld, bent), 8, true},
                                     {offsetof(RopeHeld, place), 24, false}, {offsetof(RopeHeld, bend), kRopeBends * 12, false}};
inline void SetRopeTableAt(Tables* all, RopeHeld* held, Rope* with) {
    if (!held || all->tables < 19 || all->tables > 31) return;
    static BYTE nothing[8];
    for (; all->tables < 31; ++all->tables) {
        Table& e = all->table[all->tables];
        e.first = nothing, e.stride = sizeof(nothing), e.slots = 1;
        e.live = [](const Table&, const BYTE*, int, uint64_t* key) { return *key = 0, false; };
        e.begin = e.end = NothingToDo;
        e.good = [](const Table&, const BYTE*) { return false; };
        e.ready = [](const Table&, BYTE*, uint64_t) {};
    }
    Table& t = all->table[31];
    all->tables = 32;
    t.first = reinterpret_cast<BYTE*>(held), t.stride = sizeof(RopeHeld), t.slots = 1, t.field = kRopeFieldsSent, t.fields = static_cast<int>(ARRAYSIZE(kRopeFieldsSent)), t.with = with;
    t.path_at = offsetof(RopeHeld, flip), t.path_each = sizeof(RopeFlip), t.path_room = kRopeFlips, t.count_at = offsetof(RopeHeld, flips);
    t.live = [](const Table&, const BYTE* e, int, uint64_t* key) { return *key = static_cast<uint64_t>(As<RopeHeld>(e).since), As<RopeHeld>(e).state == 2; };
    t.begin = [](const Table&, BYTE* e) { As<RopeHeld>(e) = {}, As<RopeHeld>(e).state = 1; };
    t.good = [](const Table& tb, const BYTE* e) {
        const bool good = GoodRope(As<RopeHeld>(e));
        if (!good && tb.with) InterlockedIncrement(&static_cast<Rope*>(tb.with)->refused);
        return good;
    };
    t.ready = [](const Table&, BYTE* e, uint64_t) { As<RopeHeld>(e).state = 2; };
    t.end = [](const Table&, BYTE* e) { As<RopeHeld>(e) = {}; };
}
inline void SetRopeTable(Tables* all, const TableSet& in) {
    SetRopeTableAt(all, in.shells == g_shots.his ? g_rope.his : g_net.mine.shells && in.shells == g_net.mine.shells ? g_rope.mine : nullptr, &g_rope);
}

inline BYTE* RopeOf(BYTE* m, int number) {
    BYTE* const b = number > 0 ? Call<BYTE*>(kBuildFind, m, number) : nullptr;
    return b && b[0x28] == kRopeKind && Rd<BYTE*>(b, 0) == g_echo.base + kRopeBuilding ? b : nullptr;
}
inline BYTE* RopePart(BYTE* b) {
    BYTE* const thing = Rd<BYTE*>(b, 0x430);
    BYTE* const in = thing ? Rd<BYTE*>(thing, 0x310) : nullptr;
    BYTE* const p = in ? in - 0x20 : nullptr;
    return p && Rd<BYTE*>(p, 0) == g_echo.base + kRopePart && Rd<BYTE*>(p, 0x48) == thing - 0x20 && Rd<BYTE*>(thing, 0x330) == b && Rd<BYTE*>(p, 0x110) == b + 0x420 && (p[0x710] & 8) ? p : nullptr;
}
inline bool RopeReady(const BYTE* b, const BYTE* p) {
    const int nodes = Rd<int>(b, 0x420), used = Rd<int>(p, 0x198);
    return Rd<BYTE*>(p, 0x38) && Rd<BYTE*>(p, 0x40) && Rd<BYTE*>(p, 0x128) && (p[0x710] & 0x48) == 0x48 && Rd<BYTE*>(b, 0x428) && nodes > 2 && nodes <= kRopeNodes && used > 2 && used <= nodes && Rd<uint32_t>(p, 0x580) <= kRopeBends;
}
inline BYTE* RopeNode(const BYTE* b, int i) { return Rd<BYTE*>(b, 0x428) + static_cast<size_t>(i) * kRopeNode; }
template <class T> inline void Put4(BYTE* p, size_t at, T v) { static_assert(sizeof(T) == 4, "four bytes"); memcpy(p + at, &v, 4); }
inline void PutHand(BYTE* p, size_t at, const double* v) {
    const float f[4] = {static_cast<float>(v[0]), static_cast<float>(v[1]), static_cast<float>(v[2]), static_cast<float>(v[2])};
    memcpy(p + at, f, 16);
}
inline double RopeAway(const BYTE* place, const double* v) {
    const double at[3] = {Rd<float>(place, 0), Rd<float>(place, 4), Rd<float>(place, 8)};
    return Metres(at, v);
}
template <class F> inline BYTE* FindRope(BYTE* m, F wanted) {
    static BYTE* found[256];
    int n = 0;
    auto* const lock = reinterpret_cast<SRWLOCK*>(m + 0x60);
    AcquireSRWLockShared(lock);
    __try {
        const int count = Rd<int>(m, 0x30);
        const BYTE *const names = Rd<const BYTE*>(m, 0x38), *const all = Rd<const BYTE*>(m, 0x48);
        for (int i = 0; names && all && i < count && i < kBuildLimit && n < 256; ++i) {
            const uint64_t name = Rd<uint64_t>(names, static_cast<size_t>(i) * 8);
            BYTE* const o = Rd<BYTE*>(all, static_cast<size_t>(name >> 41 & 0x7FFF) * 8);
            if (o && Rd<uint64_t>(o, 0x68) == name && o[0x28] == kRopeKind && Rd<BYTE*>(o, 0) == g_echo.base + kRopeBuilding) found[n++] = o;
        }
    } __finally {
        ReleaseSRWLockShared(lock);
    }
    BYTE* best = nullptr;
    double least = 1e9;
    for (int i = 0; i < n; ++i)
        if (const double d = wanted(found[i]); d < least) least = d, best = found[i];
    return best;
}
inline void RopeLine(Rope& r, const char* what, const BYTE* m, const BYTE* b, const BYTE* p) {
    if (r.lines >= 300) return;
    const BYTE* const at = StandingPlace(m, b);
    const int a = Rd<int>(p, 0x604), h = Rd<int>(p, 0x608), nodes = Rd<int>(b, 0x420);
    const auto off = [&](int i, size_t hand) {
        const double v[3] = {Rd<float>(p, hand), Rd<float>(p, hand + 4), Rd<float>(p, hand + 8)};
        return i >= 0 && i < nodes && Rd<BYTE*>(b, 0x428) ? RopeAway(RopeNode(b, i) + 0x10, v) : -1.0;
    };
    r.lines += 2;
    Event("rope: %s: anchor %d of owner %d at %.2f %.2f %.2f | flags %X, sim %X, part %X, first free %d of %d, bends %d", what, Rd<int>(b, 0x70), b[0x30], Rd<double>(at, 0), Rd<double>(at, 8), Rd<double>(at, 16),
          Rd<uint32_t>(p, 0x1B8), Rd<uint32_t>(p, 0x1A4), p[0x710], Rd<int>(p, 0x194), Rd<int>(p, 0x198), Rd<int>(p, 0x580));
    Event("rope: hand A %.2f %.2f %.2f, %.2f m from node %d; hand B %.2f %.2f %.2f, %.2f m from node %d", Rd<float>(p, 0x5B0), Rd<float>(p, 0x5B4), Rd<float>(p, 0x5B8), off(a, 0x5B0), a, Rd<float>(p, 0x5C0),
          Rd<float>(p, 0x5C4), Rd<float>(p, 0x5C8), off(h, 0x5C0), h);
}

inline void TellRope(Rope& r, const RopeIn& in, BYTE* m) {
    RopeHeld& h = r.mine[0];
    BYTE *b = nullptr, *p = nullptr;
    const auto held = [&](BYTE* o) {
        BYTE* const part = RopePart(o);
        return part && (part[0x710] & 1) && Rd<BYTE*>(part, 0x80) == in.sam && (Rd<uint32_t>(part, 0x1B8) & 2) && RopeReady(o, part) ? part : nullptr;
    };
    if (in.world && in.two && in.sam && m) {
        if (r.holds) b = RopeOf(m, r.holds);
        else if (in.state == kOnRope && in.now - r.looked > g_echo.freq / 4) r.looked = in.now, b = FindRope(m, [&](BYTE* o) { return held(o) ? 0.0 : 1e9; });
        if (b) p = held(b);
    }
    if (p) r.blink = 0;
    else if (b && h.state == 2) {
        const BYTE* const part = RopePart(b);
        if (!r.blink) {
            r.blink = in.now, ++r.blinks;
            if (r.lines < 300) ++r.lines, Event("rope: my Sam's hold blinks: part %X, flags %X, his %d, state %d", part ? part[0x710] : 0, part ? Rd<uint32_t>(part, 0x1B8) : 0, part && Rd<BYTE*>(part, 0x80) == in.sam, in.state);
        }
        if (static_cast<double>(in.now - r.blink) < (in.state == kOnRope ? kRopeBlinkOn : kRopeBlink) * static_cast<double>(g_echo.freq)) return;
    }
    if (!p) {
        r.blink = 0;
        if (h.state && r.lines < 300) ++r.lines, Event("rope: my Sam has let go of anchor %d", r.holds);
        r.holds = 0;
        if (h.state) h = {};
        return;
    }
    const uint32_t flags = Rd<uint32_t>(p, 0x1B8) & kRopeSent;
    if (!h.state) {
        const int number = Rd<int>(b, 0x70), a = Rd<int>(in.sam, 0x774 + 6 * 4), c = Rd<int>(in.sam, 0x774 + 3 * 4);
        if (a < 0 || a >= kJoints || c < 0 || c >= kJoints) return void(++r.unsafe);
        h.whose = number < static_cast<int>(kFirstNumber) ? 0 : 1, h.number = number;
        for (const Build& e : g_builds.his)
            if (e.state == 2 && e.number_here == number && number) h.whose = 2, h.number = static_cast<int>(e.number);
        h.joint[0] = static_cast<BYTE>(a), h.joint[1] = static_cast<BYTE>(c), h.since = in.now;
        memcpy(h.place, StandingPlace(m, b), 24);
    }
    const int bends = Rd<int>(p, 0x580);
    bool same = bends == h.bends;
    for (int i = 0; i < bends && same; ++i)
        for (int k = 0; k < 3; ++k) same = same && fabsf(Rd<float>(p, 0x1C0 + static_cast<size_t>(i) * 0x20 + static_cast<size_t>(k) * 4) - h.bend[i][k]) < 0.005f;
    if (!same) {
        memset(h.bend, 0, sizeof(h.bend)), h.bends = bends, h.bent = in.now;
        for (int i = 0; i < bends; ++i) memcpy(h.bend[i], p + 0x1C0 + static_cast<size_t>(i) * 0x20, 12);
    }
    if (!h.flips || h.flip[(h.flips - 1) % kRopeFlips].flags != flags) h.flip[h.flips % kRopeFlips] = {in.now, flags, 0}, ++h.flips;
    if (h.state != 2) {
        if (!GoodRope(h)) return ++r.unsafe, void(h = {});
        h.state = 2, r.holds = Rd<int>(b, 0x70), ++r.told, r.said = in.now;
        RopeLine(r, "my Sam took hold", m, b, p);
    } else if (in.now - r.said > 5 * g_echo.freq) r.said = in.now, RopeLine(r, "my Sam holds", m, b, p);
}

inline BYTE* RopeOfHis(Rope& r, BYTE* m, const RopeHeld& h) {
    int number = h.whose == 1 ? 0 : h.number;
    for (const Build& e : g_builds.his)
        if (h.whose == 1 && e.state == 2 && e.number_here && static_cast<int>(e.number) == h.number) number = e.number_here;
    const auto away = [&](BYTE* o) { return Metres(reinterpret_cast<const double*>(StandingPlace(m, o)), h.place); };
    BYTE* b = RopeOf(m, number);
    if (b && away(b) < 2 * kRopeSame) return b;
    b = FindRope(m, [&](BYTE* o) { const double d = away(o); return d < kRopeSame ? d : 1e9; });
    r.by_place += b != nullptr;
    return b;
}
inline void RopeKeep(Rope& r, BYTE* b, BYTE* p) {
    size_t to = 0;
    for (const RopeField& f : kRopeFields) memcpy(r.fields + to, p + f.at, f.bytes), to += f.bytes;
    r.bit2 = p[0x710] & 2, r.woke = b[0x8A1];
    memcpy(r.shape, b + kRopeShape, kRopeShapeBytes);
    r.list = Rd<BYTE*>(b, 0x428), r.nodes = Rd<int>(b, 0x420);
    memcpy(r.node, r.list, static_cast<size_t>(r.nodes) * kRopeNode);
}
inline void RopeBack(Rope& r, BYTE* b, BYTE* p) {
    if (p) {
        size_t from = 0;
        for (const RopeField& f : kRopeFields) memcpy(p + f.at, r.fields + from, f.bytes), from += f.bytes;
        p[0x710] = static_cast<BYTE>((p[0x710] & ~2) | r.bit2);
        if (BYTE* const card = Rd<BYTE*>(p, 0x40)) card[0x455E] = 0;
    }
    memcpy(b + kRopeShape, r.shape, kRopeShapeBytes);
    if (Rd<BYTE*>(b, 0x428) == r.list && Rd<int>(b, 0x420) == r.nodes) memcpy(Rd<BYTE*>(b, 0x428), r.node, static_cast<size_t>(r.nodes) * kRopeNode);
    b[0x8A1] = r.again > 1 ? 0 : r.again ? 1 : r.woke;
}
inline void RopeLetGo(Rope& r, BYTE* m, const char* why) {
    if (!r.phase) return;
    r.phase = 0, r.part = nullptr, ++r.let_go;
    BYTE* const b = m ? RopeOf(m, r.number) : nullptr;
    if (!b || b != r.building) return ++r.gone, Event("rope: he lets go (%s); the anchor is gone too", why);
    BYTE* const p = RopePart(b);
    if (p && (p[0x710] & 1)) return ++r.my_sam, Event("rope: my own Sam took it, so it is his now");
    if (p) RopeLine(r, why, m, b, p), Call<void>(kRopeClean, p + kRopeIn, 0);
    r.again = kRopeQuiet, RopeBack(r, b, p);
}
constexpr double kRopeFlies = 5;
inline bool RopeThrow(Rope& r, BYTE* m, LONG64 now) {
    BYTE* const b = m ? RopeOf(m, r.number) : nullptr;
    BYTE* const p = b && b == r.building ? RopePart(b) : nullptr;
    if (r.phase != 2 || !p || p != r.part || (p[0x710] & 1) || !RopeReady(b, p)) return false;
    const auto* const pole = reinterpret_cast<const double*>(StandingPlace(m, b));
    const double x = static_cast<double>(Rd<float>(p, 0x5B0)) - pole[0], y = static_cast<double>(Rd<float>(p, 0x5B4)) - pole[1], away = sqrt(x * x + y * y);
    if (!(away > 0.02 && away < 500)) return false;
    const float to[5] = {static_cast<float>(x / away), static_cast<float>(y / away), 0, 0, static_cast<float>(away)}, all = 1;
    memcpy(p + 0xE0, to, 20), Put4(p, 0xF4, -1), memcpy(p + 0x70C, &all, 4);
    p[0x711] |= 1, p[0x708] = 1, b[0x8A1] = 1;
    return r.phase = 3, r.thrown = now, ++r.throws, RopeLine(r, "he throws it away", m, b, p), true;
}
inline bool RopeFlying(Rope& r, BYTE* m, LONG64 now, bool again) {
    BYTE* const b = m ? RopeOf(m, r.number) : nullptr;
    BYTE* const p = b && b == r.building ? RopePart(b) : nullptr;
    const bool mine = p && (p[0x710] & 1);
    if (p && p == r.part && !mine && !again && now - r.thrown < static_cast<LONG64>(kRopeFlies * static_cast<double>(g_echo.freq))) return b[0x8A1] = 1, true;
    return r.phase = 0, r.part = nullptr, ++r.let_go, false;
}
inline uint32_t RopeFlags(const RopeHeld& h, LONG64 at) {
    uint32_t flags = kRopeSent;
    LONG64 newest = 0, oldest = INT64_MAX;
    for (const RopeFlip& f : h.flip) {
        if (f.at && f.at <= at && f.at >= newest) newest = f.at, flags = f.flags;
        else if (f.at && !newest && f.at < oldest) oldest = f.at, flags = f.flags;
    }
    return flags;
}
inline void RopeFirstHand(BYTE* b, BYTE* p, const RopeIn& in) {
    int node = 1;
    double least = 1e9;
    const int used = Rd<int>(p, 0x198);
    for (int i = 1; i < used - 1; ++i)
        if (const double d = RopeAway(RopeNode(b, i) + 0x10, in.hand[1]); d < least) least = d, node = i;
    PutHand(p, 0x5C0, in.hand[1]), PutHand(p, 0x5A0, in.hand[1]), PutHand(p, 0x5B0, in.hand[0]);
    Put4(p, 0x1B8, Rd<uint32_t>(p, 0x1B8) | 0x20B), Put4(p, 0x1A4, (Rd<uint32_t>(p, 0x1A4) & ~0x10u) | 0x24);
    Put4(p, 0x600, node), Put4(p, 0x608, node), Put4(p, 0x194, used - 1), Put4(p, 0x658, 0), p[0x668] = 1;
}
inline void RopeBothHands(BYTE* b, BYTE* p) {
    Put4(p, 0x1B8, (Rd<uint32_t>(p, 0x1B8) & ~0x200u) | 0x1F);
    for (int i = Rd<int>(p, 0x608) + 1; i > 0 && i < Rd<int>(p, 0x198); ++i) Put4(RopeNode(b, i), 0, 0);
    Put4(p, 0x1A4, Rd<uint32_t>(p, 0x1A4) & ~2u), p[0x668] = 0, Put4(p, 0x654, 0), p[0x66C] = 0, p[0x66D] = 1;
}
inline void RopeBend(const Rope& r, BYTE* p) {
    bool same = Rd<int>(p, 0x580) == r.bends;
    for (int i = 0; i < r.bends && same; ++i)
        for (int k = 0; k < 3; ++k) same = same && fabsf(Rd<float>(p, 0x1C0 + static_cast<size_t>(i) * 0x20 + static_cast<size_t>(k) * 4) - r.bend[i][k]) < 0.01f;
    if (same) return;
    const float each = Rd<float>(Rd<BYTE*>(p, 0x128), 0x4C);
    double last[3] = {Rd<float>(p, 0x5F0), Rd<float>(p, 0x5F4), Rd<float>(p, 0x5F8)};
    int node = Rd<int>(p, 0x644);
    for (int i = 0; i < r.bends; ++i) {
        BYTE* const e = p + 0x1C0 + static_cast<size_t>(i) * 0x20;
        const double at[3] = {r.bend[i][0], r.bend[i][1], r.bend[i][2]}, steps = each > 0.01f ? ceil(Metres(last, at) / each) : 1;
        node += steps < 1 ? 1 : steps > kRopeNodes ? kRopeNodes : static_cast<int>(steps);
        if (node > Rd<int>(p, 0x198) - 1) node = Rd<int>(p, 0x198) - 1;
        PutHand(e, 0, at), Put4(e, 0x10, node), e[0x14] = 6, memcpy(last, at, 24);
    }
    Put4(p, 0x580, r.bends);
}
inline bool RopeReaches(const BYTE* m, const BYTE* b, const BYTE* p, const RopeIn& in) {
    const auto* const pole = reinterpret_cast<const double*>(StandingPlace(m, b));
    const BYTE* const data = Rd<BYTE*>(p, 0x128);
    const double length = static_cast<double>(Rd<float>(data, 0x4C)) * Rd<int>(p, 0x198) + 5;
    return length < 500 && Metres(pole, in.hand[0]) < length && Metres(pole, in.hand[1]) < length;
}
inline bool RopeAgain(Rope& r, BYTE* m) {
    if (!r.again) return false;
    BYTE* const b = m ? RopeOf(m, r.number) : nullptr;
    BYTE* const p = b && b == r.building ? RopePart(b) : nullptr;
    if (!b || b != r.building || (p && (p[0x710] & 1))) return r.again = 0, false;
    return --r.again, RopeBack(r, b, p), true;
}
inline bool RopeSameHold(Rope& r, const RopeHeld& h) {
    if (h.since == r.key) return true;
    const double by = fabs(static_cast<double>(h.since - r.key)) / static_cast<double>(g_echo.freq);
    if (!(by < kRopeAnew)) return false;
    ++r.shifts, r.most_shift = by > r.most_shift ? by : r.most_shift, r.key = r.tried_for = h.since;
    return true;
}
inline void ShowRope(Rope& r, const RopeIn& in, BYTE* m) {
    const RopeHeld& h = r.his[0];
    if (RopeAgain(r, m)) return;
    const char* const why = !in.world || !m ? "this PC leaves the world" : in.leaving ? "this player leaves the game" : !in.two || !in.open ? "the line is closed" : !in.shown ? "he is not shown" :
                            h.state != 2 || (r.phase && !RopeSameHold(r, h)) ? "he let go" : !in.hands ? "his hands are not known" : nullptr;
    const bool stays = in.world && m && !in.leaving && in.two && in.open;
    if (r.phase == 3) {
        if (!stays) return RopeLetGo(r, m, why ? why : "he is gone");
        if (RopeFlying(r, m, in.now, h.state == 2 && !RopeSameHold(r, h))) return;
        if (why) return;
    }
    if (why && stays && r.phase == 2 && h.state != 2 && RopeThrow(r, m, in.now)) return;
    if (why) return RopeLetGo(r, m, why);
    if (!r.phase) {
        if (h.since > in.shown_at || (r.tried_for == h.since && in.now - r.tried < g_echo.freq / 2)) return;
        const bool first = r.tried_for != h.since;
        r.tried_for = h.since, r.tried = in.now;
        BYTE* const b = RopeOfHis(r, m, h);
        if (!b) {
            r.no_anchor += first;
            if (first) Event("rope: his anchor (number %d, whose %d) at %.1f %.1f %.1f is not on this PC", h.number, h.whose, h.place[0], h.place[1], h.place[2]);
            return;
        }
        BYTE* const p = RopePart(b);
        if (!p || !RopeReady(b, p)) return void(r.not_ready += first);
        if (p[0x710] & 1) return void(r.my_sam += first);
        if (!RopeReaches(m, b, p, in)) return void(r.too_far += first);
        RopeKeep(r, b, p), r.building = b, r.number = Rd<int>(b, 0x70), r.key = h.since, r.bends_of = -1, r.bends = 0, r.part = p, r.phase = 1, r.ticks = 0, ++r.taken, r.logged = in.now;
        RopeLine(r, "he takes hold; before", m, b, p);
        return RopeFirstHand(b, p, in), void(b[0x8A1] = 1);
    }
    BYTE* const b = RopeOf(m, r.number);
    BYTE* const p = b && b == r.building ? RopePart(b) : nullptr;
    if (!p || p != r.part || (p[0x710] & 1) || !RopeReady(b, p)) return RopeLetGo(r, m, "the rope is not there any more");
    if (!RopeReaches(m, b, p, in)) return ++r.too_far, RopeLetGo(r, m, "he is too far from it");
    const uint32_t flags = RopeFlags(h, in.shown_at);
    if (r.phase == 1 && (!b[0x8A1] || ++r.ticks > 3) && !(flags & 0x200)) RopeBothHands(b, p), r.phase = 2;
    if (r.phase == 2) {
        if (r.bends_of != h.bent && (h.bent <= in.shown_at || r.bends_of < 0)) r.bends_of = h.bent, r.bends = h.bends, memcpy(r.bend, h.bend, sizeof(r.bend));
        RopeBend(r, p);
        Put4(p, 0x1B8, (Rd<uint32_t>(p, 0x1B8) & ~0x23Eu) | 3 | (flags & 0x1C));
    }
    PutHand(p, 0x5B0, in.hand[0]), PutHand(p, 0x5C0, in.hand[1]);
    b[0x8A1] = 1;
    if (in.now - r.logged > 5 * g_echo.freq) r.logged = in.now, RopeLine(r, "he holds", m, b, p);
}
inline BYTE* RopeTaken(Rope& r, const RopeIn& in, BYTE* m) {
    const RopeHeld& h = r.his[0];
    if (!in.world || !m || in.leaving || !in.two || !in.open || h.state != 2) return nullptr;
    if (r.phase) return r.building;
    const int by_place = r.by_place;
    BYTE* const b = RopeOfHis(r, m, h);
    return r.by_place = by_place, b;
}
inline void RopeStep(Rope& r, const RopeIn& in) {
    BYTE* const m = Global(kBuildings);
    TellRope(r, in, m);
    ShowRope(r, in, m);
    r.taken_by_him = RopeTaken(r, in, m);
}
inline bool RopeLed(const BYTE* b) { return g_rope.phase && g_rope.building == b; }
inline bool RopeBusy(const BYTE* b) {
    if (!g_rope.on || !b || b[0x28] != kRopeKind || Rd<BYTE*>(b, 0) != g_echo.base + kRopeBuilding) return false;
    const BYTE* const p = RopePart(const_cast<BYTE*>(b));
    return RopeLed(b) || (p && (p[0x710] & 1));
}
inline void RopeGoes(const char* why) {
    Guarded(&g_rope.late_dead, "the other player's rope, put back", [&] { if (!RopeAgain(g_rope, Global(kBuildings))) RopeLetGo(g_rope, Global(kBuildings), why); });
}

inline void RopeHandsHook(BYTE* s) {
    const BYTE* const p = g_rope.part;
    if (p && s == p + kRopeIn && !Rd<BYTE*>(p, 0x80)) {
        const uint16_t none = 0;
        memcpy(s + 0x549, &none, 2), InterlockedIncrement(&g_rope.skipped);
        return;
    }
    reinterpret_cast<void (*)(BYTE*)>(g_rope.hands.call_original)(s);
}

inline bool RopeHidden(const BYTE* building, uint32_t back) { return building && back == kRopeSearch && building == g_rope.taken_by_him; }
inline BYTE* RopePartOfHook(BYTE* building) {
    if (RopeHidden(building, static_cast<uint32_t>(CameFrom(g_rope.part_of, _ReturnAddress()) - g_echo.base))) return InterlockedIncrement(&g_rope.not_offered), nullptr;
    return reinterpret_cast<BYTE* (*)(BYTE*)>(g_rope.part_of.call_original)(building);
}

inline void RopeStep(bool world, BYTE* sam, bool seen) {
    if (!g_rope.on) return;
    if (g_rope.dead) g_rope.taken_by_him = nullptr;
    if (g_rope.dead) return RopeGoes("a fault");
    Guarded(&g_rope.dead, "the other player's rope", [&] {
        RopeIn in = {};
        in.world = world && sam, in.two = g_two_pcs, in.shown = seen, in.leaving = g_leave.phase != LeavePhase::Idle, in.sam = sam, in.state = g_ears.state;
        in.open = g_two_pcs && g_pair.seen == LineState::Open;
        in.now = Clock(), in.shown_at = g_body.mix < 0.5f ? g_show.live : g_show.track;
        const RopeHeld& h = g_rope.his[0];
        const BYTE* const skeleton = in.shown && h.state == 2 ? SkeletonOf(ModelFile(g_body.entity)) : nullptr;
        if (const BYTE* const bone = skeleton ? Rd<const BYTE*>(skeleton, 0x38) : nullptr) {
            for (int i = 0; i < 2; ++i) {
                float at[3], turn[4];
                Whole(g_body.pose, bone, h.joint[i], at, turn), ToWorld(g_body.spot, at, in.hand[i]);
            }
            in.hands = SanePlace(in.hand[0]) && SanePlace(in.hand[1]);
        }
        const int was = g_rope.taken;
        RopeStep(g_rope, in);
        if (g_rope.taken != was) {
            const float* const t = reinterpret_cast<const float*>(g_body.spot + 24);
            Event("rope: he is shown at %.2f %.2f %.2f, turned %.3f %.3f %.3f / %.3f %.3f %.3f / %.3f %.3f %.3f", Rd<double>(g_body.spot, 0), Rd<double>(g_body.spot, 8), Rd<double>(g_body.spot, 16), t[0], t[1], t[2], t[3],
                  t[4], t[5], t[6], t[7], t[8]);
        }
        if (g_rope.mine[0].state == 2 && g_rope.said == in.now && g_rope.lines < 300) {
            const float* const t = reinterpret_cast<const float*>(sam + 0x100);
            Event("rope: my Sam is at %.2f %.2f %.2f, turned %.3f %.3f %.3f / %.3f %.3f %.3f / %.3f %.3f %.3f", Rd<double>(sam, 0xE8), Rd<double>(sam, 0xF0), Rd<double>(sam, 0xF8), t[0], t[1], t[2], t[3], t[4], t[5], t[6], t[7], t[8]);
        }
    });
}
inline void PrepareRope(NearPage& page) {
    static const struct { uint32_t at; BYTE n, bytes[16]; } known[] = {
        {0x12B9900, 16, {0x40, 0x53, 0x41, 0x56, 0x48, 0x83, 0xEC, 0x58, 0x48, 0x8B, 0x05, 0xB1, 0x4B, 0xF8, 0x04, 0x48}},
        {0x12B992E, 14, {0x0F, 0xB6, 0x8B, 0x10, 0x07, 0x00, 0x00, 0x0F, 0xB6, 0xC1, 0x24, 0x48, 0x3C, 0x48}},
        {0x12B994B, 14, {0x4C, 0x8B, 0xB8, 0x50, 0x03, 0x00, 0x00, 0x41, 0x80, 0xBF, 0xA1, 0x08, 0x00, 0x00}},
        {0x12B9DFA, 7, {0x41, 0xC6, 0x87, 0xA1, 0x08, 0x00, 0x00}},
        {0x12B9E94, 16, {0x0F, 0xB6, 0x81, 0x10, 0x07, 0x00, 0x00, 0xA8, 0x01, 0x75, 0x45, 0x0C, 0x01, 0x48, 0x89, 0x91}},
        {0x12B9AF0, 16, {0x48, 0x8B, 0x83, 0x10, 0x01, 0x00, 0x00, 0x4D, 0x8D, 0x52, 0x10, 0x48, 0x8B, 0x96, 0x30, 0x45}},
        {0x1164068, 5, {0xBA, 0x03, 0x00, 0x00, 0x00}},
        {0x1164084, 7, {0x83, 0x8B, 0xB8, 0x01, 0x00, 0x00, 0x08}},
        {0x11640A9, 8, {0xC5, 0xF8, 0x11, 0x93, 0xC0, 0x05, 0x00, 0x00}},
        {0x116442E, 5, {0xBA, 0x06, 0x00, 0x00, 0x00}},
        {0xDBF530, 8, {0x4A, 0x63, 0x94, 0xBF, 0x74, 0x07, 0x00, 0x00}},
        {0x1164518, 16, {0x81, 0x8B, 0xB8, 0x01, 0x00, 0x00, 0x0B, 0x02, 0x00, 0x00, 0x83, 0xE1, 0xEF, 0x83, 0xC9, 0x04}},
        {0x1164304, 16, {0x81, 0xA3, 0xB8, 0x01, 0x00, 0x00, 0xFF, 0xFD, 0xFF, 0xFF, 0x83, 0x8B, 0xB8, 0x01, 0x00, 0x00}},
        {0x11643F4, 14, {0x83, 0xA3, 0xA4, 0x01, 0x00, 0x00, 0xFD, 0xC6, 0x83, 0x68, 0x06, 0x00, 0x00, 0x00}},
        {0x12C404B, 7, {0x4C, 0x63, 0x8B, 0x60, 0x04, 0x00, 0x00}},
        {0x12C0E62, 5, {0xE8, 0xB9, 0x56, 0x00, 0x00}},
        {0x12C6520, 16, {0x4C, 0x8B, 0xDC, 0x49, 0x89, 0x5B, 0x10, 0x55, 0x48, 0x8D, 0x6C, 0x24, 0x80, 0x48, 0x81, 0xEC}},
        {0x12C658C, 9, {0x66, 0xC7, 0x83, 0x49, 0x05, 0x00, 0x00, 0x00, 0x00}},
        {0x12C6F20, 16, {0x40, 0x56, 0x8B, 0x81, 0x98, 0x00, 0x00, 0x00, 0x33, 0xF6, 0x83, 0x89, 0x84, 0x00, 0x00, 0x00}},
        {0x12ECC60, 16, {0x48, 0x89, 0x5C, 0x24, 0x08, 0x57, 0x48, 0x83, 0xEC, 0x20, 0x48, 0x8B, 0x99, 0x30, 0x04, 0x00}},
        {0x12ED1B3, 16, {0xE8, 0xA8, 0xFA, 0xFF, 0xFF, 0x48, 0x85, 0xC0, 0x0F, 0x84, 0xA9, 0x01, 0x00, 0x00, 0xF6, 0x80}},
        {0x12ED1C1, 13, {0xF6, 0x80, 0x10, 0x07, 0x00, 0x00, 0x01, 0x0F, 0x85, 0x9C, 0x01, 0x00, 0x00}},
        {0x12C6FA1, 7, {0x45, 0x89, 0x5A, 0x74, 0x83, 0xE1, 0xFD}},
    };
    bool same = true;
    for (const auto& k : known) same = same && !memcmp(g_echo.base + k.at, k.bytes, k.n);
    g_rope.on = same && g_rope.hands.Prepare(page, g_echo.base + kRopeHands, reinterpret_cast<const void*>(&RopeHandsHook), 8) &&
                g_rope.part_of.Prepare(page, g_echo.base + kRopePartOf, reinterpret_cast<const void*>(&RopePartOfHook), 10);
}
inline void OpenRope() {
    if (g_rope.on) g_rope.on = g_rope.hands.Enable() && g_rope.part_of.Enable();
}
inline void LogRope() {
    const Rope& r = g_rope;
    if (!g_log_now || !g_two_pcs) return;
    g_log_now("the rope of an anchor: %s | mine told %d times, holds %d now | his: %s; taken %d, let go %d (thrown %d), by its place %d; no such anchor %d, not ready %d, my Sam on it %d, too far %d, anchor gone %d | no arms asked %ld times | "
              "refused %ld, not told %d | not offered to my Sam while he hangs on it %ld, my hold blinked %d | the start of his hold shifted %d times by %.2f ms at the most",
              !r.on ? "OFF (the game's code differs)" : r.dead ? "OFF AFTER A FAULT" : "on", r.told, r.holds, r.phase == 2 ? "runs through his hands" : r.phase ? "just taken" : "nobody", r.taken, r.let_go, r.throws, r.by_place, r.no_anchor,
              r.not_ready, r.my_sam, r.too_far, r.gone, r.skipped, r.refused, r.unsafe, r.not_offered, r.blinks, r.shifts, r.most_shift * 1000);
}

}
