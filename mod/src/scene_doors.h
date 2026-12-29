#pragma once

namespace ds2coop {

constexpr uint32_t kStationHides = 0x1E8AA50, kPlateUpdate = 0xBF2D60, kQueryMeets = 0x2440890, kEntityBody = 0x1354A0, kBodyLayerSet = 0x243D090, kBodyBox = 0x243D260, kPlayerTo = 0x752560;
constexpr int kDoorTable = 61, kDoors = 12, kStations = 64, kPlates = 16;
constexpr BYTE kNoRequest = 9, kRestRequest = 1;
constexpr LONG64 kDoorScene = 1ll << 3 | 1ll << 6 | 1ll << 7;
constexpr double kDoorCloses = 3, kPlateWide = 6.5, kPlateTall = 3, kPlateUp = 2, kPlateDown = 8, kPlateMost = 60, kPlateStill = 0.01, kPlateRests = 0.5, kPlateTells = 0.1, kPlateFeet = 1;
constexpr int kPlateTimes = 16, kFloors = 8;
constexpr double kHoleLost = 60, kHoleOpens = 0.03, kHoleDeep = 1.5, kHoleEdge = 0.4, kHoleBelow = 0.2, kHoleWaits = 0.3;

enum : uint32_t { kDoorStation = 1, kDoorPlate, kDoorGate };
struct DoorRow {
    uint32_t state, kind;
    Id who;
    BYTE want, once, spare[2];
    float off[3];
    LONG64 at;
};
static_assert(sizeof(DoorRow) == 48 && offsetof(DoorRow, off) == 28 && offsetof(DoorRow, at) == 40);
struct PlateTime {
    LONG64 at;
    float off[3];
};
struct Station {
    Id who = {};
    LONG64 seen = 0, until = 0;
    BYTE mine = kNoRequest, mine_once = 0, put = kNoRequest;
    bool ours = false;
};
struct Plate {
    Id who = {};
    LONG64 seen = 0, then = 0, rests = 0;
    BYTE home[0x40] = {};
    double last[3] = {}, off[3] = {}, mine[3] = {};
    PlateTime told[kPlateTimes] = {};
    int tells = 0;
    bool moved = false, known = false, rides = false, solid = false;
    double wide = 0;
    uint32_t layer = 0;
};
struct Hole {
    volatile LONG open = 0;
    Id who = {};
    double mid[3] = {}, wide = 0;
    volatile double low = 0;
    const BYTE* floor[kFloors] = {};
    int floors = 0;
    bool fell = false;
    LONG64 shut = 0;
};
struct DoorsIn {
    bool plays, scene;
    LONG64 now, shown;
    const double *me, *him;
};
struct Doors {
    DoorRow mine[kDoors] = {}, his[kDoors] = {}, now[kDoors] = {};
    Station station[kStations] = {};
    Plate plate[kPlates] = {};
    SRWLOCK lock = SRWLOCK_INIT;
    Detour hides, moves, meets;
    Hole hole;
    bool on = false, no_room = false, plays = false;
    volatile LONG dead = 0, refused = 0;
    int told = 0, full = 0, opened = 0, shown = 0, kept_open = 0, lowered = 0, holes = 0, falls = 0, rescued = 0;
    double lowest = 0, him[3] = {};
    bool here = false;
};
inline Doors g_doors;

#include "ship_gates.h"
inline bool GoodDoor(const DoorRow& r) {
    for (const float v : r.off)
        if (!(fabsf(v) <= static_cast<float>(kPlateMost))) return false;
    if (None(r.who) || r.once > 1 || r.at < 0) return false;
    if (r.kind == kDoorGate) return r.want < kGates && !r.once && r.at > 0 && GoodGate(r.off);
    return r.kind == kDoorStation ? r.want < kNoRequest && r.want != 4 : r.kind == kDoorPlate && r.want == kNoRequest && r.at > 0;
}
constexpr Field kDoorSent[] = {{offsetof(DoorRow, kind), offsetof(DoorRow, at) - offsetof(DoorRow, kind), false}, {offsetof(DoorRow, at), 8, true}};
inline void SetDoorTableAt(Tables* all, DoorRow* rows, Doors* with) {
    if (!rows || all->tables < 17 || all->tables > kDoorTable) return;
    FillTables(all, kDoorTable);
    Table& t = all->table[kDoorTable];
    all->tables = kDoorTable + 1;
    t.first = reinterpret_cast<BYTE*>(rows), t.stride = sizeof(DoorRow), t.slots = kDoors, t.field = kDoorSent, t.fields = ARRAYSIZE(kDoorSent), t.with = with;
    t.live = [](const Table&, const BYTE* e, int, uint64_t* key) { return *key = As<DoorRow>(e).who.lo ^ As<DoorRow>(e).kind, As<DoorRow>(e).state == 2; };
    t.begin = [](const Table&, BYTE* e) { As<DoorRow>(e).state = 1; };
    t.good = [](const Table& tb, const BYTE* e) {
        const bool good = GoodDoor(As<DoorRow>(e));
        if (!good && tb.with) InterlockedIncrement(&static_cast<Doors*>(tb.with)->refused);
        return good;
    };
    t.ready = [](const Table&, BYTE* e, uint64_t) { As<DoorRow>(e).state = 2; };
    t.end = [](const Table&, BYTE* e) { As<DoorRow>(e) = {}; };
}
inline void SetDoorTable(Tables* all, const TableSet& in) {
    SetDoorTableAt(all, in.shells == g_shots.his ? g_doors.his : g_net.mine.shells && in.shells == g_net.mine.shells ? g_doors.mine : nullptr, &g_doors);
}

inline const DoorRow* DoorAsked(const Doors& d, uint32_t kind, const Id& who) {
    for (const DoorRow& r : d.now)
        if (r.state == 2 && r.kind == kind && r.who == who) return &r;
    return nullptr;
}
template <class T, int N> T* DoorPlace(T (&list)[N], const Id& who, LONG64 now) {
    T* room = nullptr;
    for (T& e : list) {
        if (e.who == who) return e.seen = now, &e;
        if (!room || e.seen < room->seen) room = &e;
    }
    if (!None(room->who) && now - room->seen < 5 * g_echo.freq) return nullptr;
    *room = {}, room->who = who, room->seen = now;
    return room;
}
inline bool ShutsOnMe(const BYTE* s, const BYTE* e, BYTE want, const double* me) {
    const BYTE* const recipe = Rd<const BYTE*>(s, 0x50);
    if (!me || !recipe || (want && want != 2 && want != 3) || Rd<int>(recipe, 0x80) <= 0) return false;
    const double reach = Rd<float>(recipe, 0x20), *const at = reinterpret_cast<const double*>(e + 0xE8);
    return fabs(at[0] - me[0]) <= reach && fabs(at[1] - me[1]) <= reach;
}
inline void DoorRequest(BYTE* s, BYTE want, BYTE once) { s[0x9C] = s[0xA8] = want, s[0x9D] = s[0xA9] = once; }
inline bool StationStep(Doors& d, BYTE* s, bool hide, const DoorsIn& in) {
    const BYTE* const e = Rd<const BYTE*>(s, 0x48);
    const Id who = e ? Rd<Id>(e, 0x10) : Id{};
    Station* const x = None(who) ? nullptr : DoorPlace(d.station, who, in.now);
    if (!x) return hide;
    if (x->ours && (s[0x9C] != x->put || s[0xA8] != x->put)) x->ours = false, x->until = 0;
    const DoorRow* const h = in.plays ? DoorAsked(d, kDoorStation, who) : nullptr;
    x->mine = kNoRequest;
    if (!x->ours && in.scene && s[0x9C] != kNoRequest && s[0x9C] < kNoRequest && s[0x9C] != 4) return x->mine = s[0x9C], x->mine_once = s[0x9D] != 0, hide;
    const bool free_now = x->ours || (s[0x9C] == kNoRequest && s[0xA8] == kNoRequest);
    if (h && free_now && ShutsOnMe(s, e, h->want, in.me)) ++d.kept_open;
    else if (h && free_now) {
        d.opened += !x->ours || x->put != h->want, d.shown += hide && !x->ours && x->until <= in.now;
        DoorRequest(s, h->want, h->once), x->ours = true, x->put = h->want, x->until = in.now + static_cast<LONG64>(kDoorCloses * g_echo.freq);
        return false;
    }
    const bool ends = hide && x->until > in.now;
    if (x->ours) DoorRequest(s, x->put = ends ? kRestRequest : kNoRequest, 0), x->ours = ends;
    return hide && !ends;
}

inline bool OnPlate(const double* plate, const double* me) {
    return me && (plate[0] - me[0]) * (plate[0] - me[0]) + (plate[1] - me[1]) * (plate[1] - me[1]) < kPlateWide * kPlateWide && fabs(plate[2] - me[2]) < kPlateTall;
}
inline void PlateWas(Plate& p, const DoorRow& r) {
    if (p.tells && p.told[(p.tells - 1) % kPlateTimes].at >= r.at) return;
    PlateTime& t = p.told[p.tells++ % kPlateTimes];
    t.at = r.at, memcpy(t.off, r.off, 12);
    if (p.tells >= kPlateTimes * 1000) p.tells -= kPlateTimes * 900;
}
inline void PlateAt(const Plate& p, LONG64 shown, double* off) {
    const PlateTime* after = nullptr;
    for (int i = p.tells - 1; i >= 0 && i >= p.tells - kPlateTimes; --i) {
        const PlateTime& t = p.told[i % kPlateTimes];
        if (shown && t.at > shown && i) { after = &t; continue; }
        const double w = after && after->at > t.at && t.at <= shown ? static_cast<double>(shown - t.at) / static_cast<double>(after->at - t.at) : 0;
        for (int k = 0; k < 3; ++k) off[k] = t.off[k] + (after ? (after->off[k] - t.off[k]) * w : 0);
        return;
    }
    for (int k = 0; after && k < 3; ++k) off[k] = after->off[k];
}
inline bool PlateStep(Doors& d, const BYTE* e, const DoorsIn& in, BYTE* place) {
    const Id who = Rd<Id>(e, 0x10);
    Plate* const p = None(who) ? nullptr : DoorPlace(d.plate, who, in.now);
    if (!p) return false;
    double at[3], left[3], goal[3] = {};
    memcpy(at, e + 0xE8, 24);
    const double dt = p->then ? static_cast<double>(in.now - p->then) / static_cast<double>(g_echo.freq) : 0, t = dt < 0 ? 0 : dt > 0.25 ? 0.25 : dt;
    p->then = in.now;
    memset(p->mine, 0, 24);
    const double* const home = reinterpret_cast<const double*>(p->home);
    const DoorRow* const h = in.plays && !in.scene ? DoorAsked(d, kDoorPlate, who) : nullptr;
    if (!p->moved) {
        if (!p->rests || memcmp(at, p->last, 24)) p->rests = in.now;
        memcpy(p->last, at, 24);
        if (!in.scene && in.now - p->rests >= static_cast<LONG64>(kPlateRests * g_echo.freq)) memcpy(p->home, e + 0xE8, 0x40), p->known = true;
        if (!p->known) return false;
        if (in.scene) for (int i = 0; i < 3; ++i) p->mine[i] = at[i] - home[i];
        p->rides = in.scene && OnPlate(at, in.me);
        if (!h) return false;
        p->moved = true, p->tells = 0, ++d.lowered;
    }
    if (h) PlateWas(*p, *h), PlateAt(*p, in.shown, goal);
    if (h && h->once && in.him && (in.him[0] - home[0]) * (in.him[0] - home[0]) + (in.him[1] - home[1]) * (in.him[1] - home[1]) < kPlateWide * kPlateWide && fabs(in.him[2] - home[2] - goal[2]) < kPlateFeet) goal[2] = in.him[2] - home[2];
    double gone = 0;
    for (int i = 0; i < 3; ++i) left[i] = goal[i] - p->off[i], gone += left[i] * left[i];
    gone = sqrt(gone);
    const double most = (left[2] > 0 ? kPlateUp : kPlateDown) * t, part = gone > most ? most / gone : 1;
    memcpy(place, p->home, 0x40);
    for (int i = 0; i < 3; ++i) p->off[i] += left[i] * part, at[i] = home[i] + p->off[i];
    if (!h && (part >= 1 || in.scene)) p->moved = false, p->rests = 0, memset(p->off, 0, 24), memcpy(at, home, 24);
    d.lowest = p->off[2] < d.lowest ? p->off[2] : d.lowest;
    memcpy(place, at, 24);
    return true;
}

inline bool InHole(const Hole& h, const double* at, double more) {
    const double x = at[0] - h.mid[0], y = at[1] - h.mid[1];
    return x * x + y * y < (h.wide + more) * (h.wide + more);
}
inline bool HoleTakes(const Plate& p, const double* me) {
    const double* const home = reinterpret_cast<const double*>(p.home);
    const double x = me ? me[0] - home[0] : 1e9, y = me ? me[1] - home[1] : 1e9;
    return p.solid && x * x + y * y < p.wide * p.wide && me[2] < home[2] + kPlateTall && me[2] > home[2] + p.off[2] - kHoleDeep;
}
inline bool HoleStep(Hole& h, const Plate& p, const double* me, LONG64 now) {
    const bool open = h.floors > 0 && HoleTakes(p, me);
    if (open) h.low = p.off[2];
    if (open && !h.open) h.who = p.who, h.wide = p.wide, memcpy(h.mid, p.home, 24), h.fell = false, MemoryBarrier(), h.open = 1;
    if (!open && h.open && h.who == p.who) h.open = 0, h.shut = now;
    if (h.open && h.who == p.who && me && me[2] < h.mid[2] - kHoleBelow) h.fell = true;
    return open;
}
inline bool HoleRescues(Hole& h, const double* me, LONG64 now) {
    if (!h.fell || h.open || !me || now - h.shut < static_cast<LONG64>(kHoleWaits * g_echo.freq)) return false;
    h.fell = false;
    return me[2] < h.mid[2] - kHoleBelow && InHole(h, me, kHoleLost);
}
inline bool StaysInHole(const Hole& h, const double* start, float* way) {
    if (!h.open || !(start[2] < h.mid[2])) return false;
    const double up = h.mid[2] + h.low - start[2];
    const bool lifts = up > way[2] && up < kHoleDeep;
    if (lifts) way[2] = static_cast<float>(up);
    if (!(start[2] < h.mid[2] - kHoleBelow)) return lifts;
    const double most = h.wide - kHoleEdge, x = start[0] + way[0] - h.mid[0], y = start[1] + way[1] - h.mid[1], far_off = sqrt(x * x + y * y);
    if (!(far_off > most) || !(far_off < h.wide + 2)) return lifts;
    way[0] = static_cast<float>(h.mid[0] + x * most / far_off - start[0]), way[1] = static_cast<float>(h.mid[1] + y * most / far_off - start[1]);
    return true;
}
inline bool ShaftWalls(const Stride& in, float* way) { return StaysInHole(g_doors.hole, in.start, way); }
inline bool ShaftStep(const BYTE* mover, float dt, const Stride& in, float* wish) {
    if (!g_doors.hole.open || g_doors.dead) return false;
    __try {
        return InShaft(mover, dt, in, wish);
    } __except (FeatureFault(GetExceptionInformation(), &g_doors.dead, "the lift and doors of his scene")) {
    }
    return false;
}
inline uint8_t QueryMeetsHook(void* filter, const BYTE* body) {
    const Doors& d = g_doors;
    if (d.hole.open && !d.dead && body)
        if (const BYTE* const thing = Rd<const BYTE*>(body, 0x50))
            for (int i = 0; i < d.hole.floors; ++i)
                if (d.hole.floor[i] == thing) return 0;
    return reinterpret_cast<uint8_t (*)(void*, const BYTE*)>(d.meets.call_original)(filter, body);
}
struct FloorFilter {
    RayFilter f;
    Hole* hole;
    const BYTE* plate;
};
inline uint8_t FloorTakes(const RayFilter* f, BYTE* const* hit) {
    const FloorFilter& w = *reinterpret_cast<const FloorFilter*>(f);
    const BYTE* const thing = *hit;
    if (!thing || thing == w.plate || Rd<int>(thing, 0x78) != 3) return 0;
    for (int i = 0; i < w.hole->floors; ++i)
        if (w.hole->floor[i] == thing) return 0;
    return 1;
}
inline void FindFloors(Hole& h, const BYTE* plate, const double* at) {
    static const void* const calls[4] = {reinterpret_cast<const void*>(&RayFilterEnd), reinterpret_cast<const void*>(&RayFilterClear), reinterpret_cast<const void*>(&RayFilterOn), reinterpret_cast<const void*>(&FloorTakes)};
    if (h.open || !WorldCanAnswer() || !LayersAsKnown()) return;
    const double ray[6] = {at[0], at[1], at[2] + 0.3, at[0], at[1], at[2] - 1.5};
    for (const uint32_t layer : {static_cast<uint32_t>(kLegLayer), static_cast<uint32_t>(kBodyLayer)})
        while (h.floors < kFloors) {
            alignas(16) RayHit hit = {};
            hit.body = ~0ull;
            FloorFilter f = {{calls, layer, 0xFF, 0, 0, 0, 0, nullptr, kFootTakes, {}, {}, 0}, &h, plate};
            if (Call<int>(kCastRay, static_cast<void*>(nullptr), static_cast<const double*>(ray), &hit, 1, &f.f, static_cast<void*>(nullptr), static_cast<uint8_t>(1)) != 1 || !hit.thing) break;
            h.floor[h.floors++] = hit.thing;
        }
}
inline void PlateIsFloor(Doors& d, BYTE* e, const double* me, LONG64 now) {
    Plate* const p = DoorPlace(d.plate, Rd<Id>(e, 0x10), now);
    if (!p || !p->known) return;
    const bool low = p->moved && p->off[2] < -kHoleOpens;
    BYTE* const body = low || p->solid ? Call<BYTE*>(kEntityBody, e) : nullptr;
    if (low && !p->solid && body && !d.hole.open) {
        double box[6] = {};
        Call<void>(kBodyBox, body, static_cast<double*>(box), 0, 0);
        const double x = (box[3] - box[0]) / 2, y = (box[4] - box[1]) / 2;
        p->wide = x < y ? x : y, d.hole.floors = 0;
        if (p->wide > 1 && p->wide < 10) FindFloors(d.hole, body, reinterpret_cast<const double*>(p->home));
        if (d.hole.floors) p->layer = Rd<uint32_t>(body, 0x50), p->solid = true, ++d.holes, Call<uint8_t>(kBodyLayerSet, body, Rd<uint32_t>(d.hole.floor[0], 0x50));
    }
    const bool was = d.hole.fell;
    if (p->solid || (d.hole.open && d.hole.who == p->who)) {
        if (!low) p->solid = false;
        HoleStep(d.hole, *p, me, now);
        if (!low && body) Call<uint8_t>(kBodyLayerSet, body, p->layer);
    }
    d.falls += d.hole.fell && !was;
}
inline void PutOnFloor(const Hole& h) {
    BYTE* const sam = static_cast<BYTE*>(g_echo.sam_entity);
    const BYTE *const game = Global(kPlayerList), *const list = game ? Rd<const BYTE*>(game, 0x40) : nullptr;
    BYTE* const player = list ? Rd<BYTE*>(list, 0) : nullptr;
    if (!player || !sam || Rd<BYTE*>(player, 0x48) != sam) return;
    alignas(16) BYTE place[0x40];
    memcpy(place, sam + 0xE8, 0x40);
    const double to[3] = {h.mid[0], h.mid[1], h.mid[2] + 0.02};
    memcpy(place, to, 24);
    Call<void>(kPlayerTo, player, static_cast<const void*>(place), 0, static_cast<uint8_t>(0), static_cast<uint8_t>(0));
}

inline DoorsIn DoorsNow() {
    const BYTE* const sam = static_cast<const BYTE*>(g_echo.sam_entity);
    return {g_doors.plays, (g_echo.s.bits0 & kDoorScene) != 0, Clock(), g_body.entity && g_body.blend_ok ? g_body.mix < 0.5f ? g_show.live : g_show.track : 0, sam ? reinterpret_cast<const double*>(sam + 0xE8) : nullptr, g_doors.here ? g_doors.him : nullptr};
}
inline void StationHidesHook(BYTE* s, uint8_t hide) {
    Doors& d = g_doors;
    if (s && Rd<void*>(s, 0x50)) Guarded(&d.dead, "the lift and doors of his scene", [&] {
        AcquireSRWLockExclusive(&d.lock);
        __try {
            hide = StationStep(d, s, hide != 0, DoorsNow());
        } __finally {
            ReleaseSRWLockExclusive(&d.lock);
        }
    });
    reinterpret_cast<void (*)(BYTE*, uint8_t)>(d.hides.call_original)(s, hide);
}
inline void PlateMovesHook(BYTE* c, void* a, void* b, void* f) {
    Doors& d = g_doors;
    BYTE* const e = c ? Rd<BYTE*>(c, 0x48) : nullptr;
    if (e) Guarded(&d.dead, "the lift and doors of his scene", [&] {
        alignas(16) BYTE place[0x40];
        bool put = false;
        AcquireSRWLockExclusive(&d.lock);
        __try {
            put = PlateStep(d, e, DoorsNow(), place);
        } __finally {
            ReleaseSRWLockExclusive(&d.lock);
        }
        if (put) Call<void>(kPlaceEntity, e, static_cast<const void*>(place));
        PlateIsFloor(d, e, DoorsNow().me, Clock());
    });
    reinterpret_cast<void (*)(BYTE*, void*, void*, void*)>(d.moves.call_original)(c, a, b, f);
}

inline void TellDoors(Doors& d, bool tells, LONG64 now) {
    const auto tell = [&](uint32_t kind, const Id& who, BYTE want, BYTE once, const double* off) {
        DoorRow *row = nullptr, *room = nullptr;
        for (DoorRow& r : d.mine) {
            if (r.state && r.kind == kind && r.who == who) row = &r;
            if (!r.state && !room) room = &r;
        }
        if (!row && !room) return void(++d.full);
        if (!row) *(row = room) = {}, row->kind = kind, row->who = who, ++d.told;
        row->want = want, row->once = once, row->state = 2, row->spare[0] = 1;
        bool moves = false;
        const bool soon = row->at && now - row->at < static_cast<LONG64>(kPlateTells * g_echo.freq);
        for (int i = 0; off && i < 3; ++i) moves = moves || !row->at || fabs(row->off[i] - off[i]) > 0.0005;
        if (moves && !soon)
            for (int i = 0; i < 3; ++i) row->off[i] = static_cast<float>(off[i]), row->at = now;
        if (!GoodDoor(*row)) *row = {};
    };
    const LONG64 stale = now - g_echo.freq;
    for (DoorRow& r : d.mine) r.spare[0] = 0;
    if (tells) {
        for (const Station& s : d.station)
            if (!None(s.who) && s.seen > stale && s.mine != kNoRequest) tell(kDoorStation, s.who, s.mine, s.mine_once, nullptr);
        for (const Plate& p : d.plate)
            if (!None(p.who) && p.seen > stale && !p.moved && fabs(p.mine[0]) + fabs(p.mine[1]) + fabs(p.mine[2]) > kPlateStill) tell(kDoorPlate, p.who, kNoRequest, p.rides, p.mine);
    }
    GatesStep(d.now, kDoors, DoorsNow(), tells, [&](const Id& who, const double* off) {
        BYTE k = 0;
        while (k < kGates - 1 && !(g_gates.gate[k].who == who)) ++k;
        tell(kDoorGate, who, k, 0, off), g_gates.told += 1;
    });
    for (DoorRow& r : d.mine)
        r.spare[0] ? (void)(r.spare[0] = 0) : (void)(r = {});
}
inline void DoorsStep(bool world) {
    Doors& d = g_doors;
    if (!d.on) return;
    const SkyIn line = SkyInNow(world && g_echo.sam_model);
    Guarded(&d.dead, "the lift and doors of his scene", [&] {
        AcquireSRWLockExclusive(&d.lock);
        __try {
            TellDoors(d, world && g_two_pcs, Clock());
            d.plays = world && g_two_pcs && line.open;
            d.here = g_body.entity && g_body.blend_ok && !g_body.leaving;
            memcpy(d.him, g_body.spot, 24), memcpy(d.now, d.his, sizeof(d.now));
        } __finally {
            ReleaseSRWLockExclusive(&d.lock);
        }
        if (HoleRescues(d.hole, world ? DoorsNow().me : nullptr, Clock())) ++d.rescued, PutOnFloor(d.hole);
    });
}
inline void PrepareDoors(NearPage& page) {
    static const struct { uint32_t at; BYTE n, bytes[16]; } known[] = {
        {kStationHides, 16, {0x40, 0x53, 0x48, 0x83, 0xEC, 0x40, 0x48, 0x83, 0x79, 0x50, 0x00, 0x48, 0x8B, 0xD9, 0x0F, 0x84}},
        {0x1E8AA64, 3, {0x38, 0x51, 0x59}},
        {0x1E8AA77, 3, {0x88, 0x51, 0x59}},
        {0x1E8A561, 8, {0x48, 0x8B, 0xCF, 0xE8, 0xE7, 0x04, 0x00, 0x00}},
        {0x1E8A90B, 14, {0x88, 0x86, 0xA8, 0x00, 0x00, 0x00, 0x88, 0x8E, 0xA9, 0x00, 0x00, 0x00, 0x88, 0x86}},
        {0x1E8A917, 12, {0x88, 0x86, 0x9C, 0x00, 0x00, 0x00, 0x88, 0x8E, 0x9D, 0x00, 0x00, 0x00}},
        {0x1E8B2B8, 12, {0x0F, 0xB6, 0x8E, 0x9C, 0x00, 0x00, 0x00, 0x80, 0xF9, 0x09, 0x74, 0x13}},
        {kPlateUpdate, 16, {0x4C, 0x8B, 0xDC, 0x55, 0x53, 0x41, 0x56, 0x49, 0x8D, 0xAB, 0xC8, 0xFC, 0xFF, 0xFF, 0x48, 0x81}},
        {0xBF2DA2, 14, {0x48, 0x8B, 0x43, 0x48, 0x4C, 0x8D, 0xBB, 0xD0, 0x00, 0x00, 0x00, 0x49, 0x8B, 0xCF}},
        {0xBF2DB0, 16, {0xC5, 0xF8, 0x10, 0x80, 0xE8, 0x00, 0x00, 0x00, 0xC5, 0xF8, 0x11, 0x83, 0xD8, 0x00, 0x00, 0x00}},
        {kPlaceEntity, 16, {0x48, 0x89, 0x5C, 0x24, 0x08, 0x48, 0x89, 0x74, 0x24, 0x10, 0x57, 0x48, 0x83, 0xEC, 0x20, 0x48}},
        {kQueryMeets, 16, {0x48, 0x89, 0x5C, 0x24, 0x08, 0x48, 0x89, 0x74, 0x24, 0x10, 0x57, 0x48, 0x83, 0xEC, 0x40, 0xC5}},
        {0x2440955, 13, {0x48, 0x8B, 0x5A, 0x50, 0x48, 0x85, 0xDB, 0x74, 0x7A, 0x44, 0x8B, 0x43, 0x50}},
        {kEntityBody, 12, {0x48, 0x8B, 0x81, 0xD0, 0x00, 0x00, 0x00, 0x48, 0x85, 0xC0, 0x74, 0x3A}},
        {kBodyLayerSet, 16, {0x48, 0x89, 0x5C, 0x24, 0x18, 0x48, 0x89, 0x74, 0x24, 0x20, 0x57, 0x48, 0x83, 0xEC, 0x20, 0x48}},
        {kBodyBox, 16, {0x48, 0x89, 0x5C, 0x24, 0x18, 0x56, 0x48, 0x81, 0xEC, 0xA0, 0x00, 0x00, 0x00, 0x48, 0x8B, 0x71}},
        {kPlayerTo, 16, {0x48, 0x89, 0x5C, 0x24, 0x08, 0x48, 0x89, 0x6C, 0x24, 0x10, 0x48, 0x89, 0x74, 0x24, 0x18, 0x57}},
    };
    Doors& d = g_doors;
    d.on = d.no_room = false;
    for (const auto& k : known)
        if (memcmp(g_echo.base + k.at, k.bytes, k.n)) return;
    const size_t used = page.used;
    d.on = d.hides.Prepare(page, g_echo.base + kStationHides, reinterpret_cast<const void*>(&StationHidesHook), 6) && d.moves.Prepare(page, g_echo.base + kPlateUpdate, reinterpret_cast<const void*>(&PlateMovesHook), 14) && d.meets.Prepare(page, g_echo.base + kQueryMeets, reinterpret_cast<const void*>(&QueryMeetsHook), 5);
    if (!d.on) page.used = used, d.no_room = true, d.hides = {}, d.moves = {}, d.meets = {};
}
inline void OpenDoors() {
    Doors& d = g_doors;
    if (!d.on || (d.hides.Enable() && d.moves.Enable() && d.meets.Enable())) return;
    d.hides.Disable(), d.moves.Disable(), d.meets.Disable(), d.on = false, d.no_room = true;
}
inline void LogDoors() {
    const Doors& d = g_doors;
    if (!g_log_now || !g_two_pcs) return;
    g_log_now("the lift and doors of his scene: %s | mine told %d, no room %d | his: asked %d times, switched on for it %d, lowered %d (%.2f m), holes in the floor %d, I fell in %d, put back up %d, kept open for me %d | refused %ld",
              !d.on ? d.no_room ? "OFF (no room)" : "OFF (the game's code differs)" : d.dead ? "OFF AFTER A FAULT" : "on", d.told, d.full, d.opened, d.shown, d.lowered, d.lowest, d.holes, d.falls, d.rescued, d.kept_open, d.refused);
    g_log_now("the ship's doors: %s | mine told in %d steps | his: opened %d, put %ld times | locks freed after a fault %ld", !d.on ? "OFF" : g_gates.dead ? "OFF AFTER A FAULT" : "on", g_gates.told, g_gates.opened, g_gates.put, g_locks_freed);
}

}
