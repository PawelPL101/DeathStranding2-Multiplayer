#pragma once

namespace ds2coop {

constexpr uint32_t kShipNow = 0xBBDF30;
constexpr uint32_t kShipSet = 0xBBD800;
constexpr uint32_t kShipRoom = 0xBBE210;
constexpr uint32_t kShipCan = 0xBBDC60;
constexpr uint32_t kShipCanVtable = 0x3202BD8;
constexpr uint32_t kShipBegins = 0xBBD320;
constexpr uint32_t kShipQuiet = 0xBBE130;
constexpr uint32_t kCombine = 0x11E1F0;
constexpr uint32_t kFloatFact = 0x1DB3E0;
constexpr uint32_t kGuidOut = 0x2653190;
constexpr uint32_t kShipOut = 0xBBB4D0;
constexpr uint32_t kRecordOut = 0x127FEF0;
constexpr uint32_t kStoryAsks = 0xBC47B0;
constexpr uint32_t kStoryPlace[2] = {0x32020E8, 0x3202828};
constexpr uint32_t kVehicles = 0x623FA20;
constexpr int kVehicleRoom = 114;
constexpr uint32_t kShipBusy = 0xE0E0;
constexpr LONG64 kShipScene = 1ll << 13 | 1ll << 24 | 1ll << 31;

constexpr double kFromFar = 200;
constexpr double kToFar = 60;
constexpr double kInShip = 60, kParked = 40;
constexpr double kAwake = 700;
constexpr double kHull = 32, kHullHigh = 15;
constexpr double kOnShip = 40;
constexpr double kMaybeShip = 120;
inline constexpr char kShipBeside[] = "he stands beside the ship, and not in it";
inline constexpr char kShipListBusy[] = "the game is busy with its list of cargo";
constexpr int kShipCalm = 3, kShipBack = 60, kShipSettles = 2, kShipPause = 10, kShipHolds = 300;

struct ShipOwn {
    BYTE point[16];
    uint16_t region;
    BYTE snow[9], first;
    BYTE place[0x40];
    BYTE spot[0x40];
    bool spot_known, fresh;
};
struct ShipPlaceIn {
    bool world, guest, title, leaves;
    LONG64 now, bits;
    uint16_t region;
    const BYTE* sam;
};
struct ShipPlace {
    ShipOnes* one = &g_ship_one;
    bool on = false, save_on = false;
    volatile LONG dead = 0, save_dead = 0;
    ShipPlaceIn in = {};
    bool known = false, script = false, course = false;
    bool agreed = false;
    BYTE at[16] = {}, kept_snow[9] = {}, kept_first = 0;
    LONG64 put = 0, lost = 0, looked = 0, calm = 0, pause = 0;
    BYTE to[16] = {}, allowed[16] = {};
    int tries = 0, moved = 0, back = 0, failed = 0, storied = 0, flown = 0, commits = 0, lines = 0;
    const char *why = "", *told = nullptr;
    int fits = -1;
    bool listed = false, near_ship = false, scene_waits = false;
    double off[3] = {};
    double from_ship = 1e9;
    bool loaded = false;
    BYTE seen[24] = {};
    SRWLOCK lock = SRWLOCK_INIT;
    ShipOwn own = {};
    volatile LONG away = 0;
    BYTE fact[16] = {};
    volatile DWORD writer = 0;
    volatile LONG bad = 0, facts = 0, records = 0, managers = 0, spots = 0;
    bool must = false, judged = false;
    SRWLOCK asked_lock = SRWLOCK_INIT;
    volatile LONG asked = 0;
    BYTE asked_for[16] = {};
    Detour guid, manager, record, story;
};
inline ShipPlace g_place;

inline double ShipLevel(const double* a, const double* b) { return sqrt((a[0] - b[0]) * (a[0] - b[0]) + (a[1] - b[1]) * (a[1] - b[1])); }

inline BYTE* ShipScenes(const BYTE* m) {
    const BYTE* const root = m ? Rd<const BYTE*>(m, 0x10) : nullptr;
    return root ? Rd<BYTE*>(root, 0x30) : nullptr;
}
inline BYTE* ShipPointOf(const BYTE guid[16]) {
    const BYTE* const scenes = ShipScenes(Global(kShipManager));
    BYTE* const* const list = scenes ? Rd<BYTE* const*>(scenes, 0x28) : nullptr;
    for (int i = 0, n = list ? Rd<int>(scenes, 0x20) : 0; i < n && i < 1024; ++i)
        if (const BYTE* const entry = Rd<const BYTE*>(list[i], 0x40); entry && !memcmp(entry + 0x10, guid, 16)) return list[i];
    return nullptr;
}
inline BYTE* ShipPointNow() {
    const BYTE* const scenes = ShipScenes(Global(kShipManager));
    BYTE* const p = scenes && Global(kFacts) ? Call<BYTE*>(kShipNow) : nullptr;
    return p && Rd<const BYTE*>(p, 0x40) ? p : nullptr;
}
inline bool ShipMiddle(double out[3], uint32_t region) {
    const BYTE* const p = ShipPointNow();
    if (!p || Rd<uint16_t>(p, 0x48) != region) return false;
    const BYTE* const part = Rd<const BYTE*>(Global(kShipManager), 0x30);
    return memcpy(out, part ? part + 0x150 : p + 0x50, 24), true;
}
inline const BYTE* ShipGuid(const BYTE* point) { return Rd<const BYTE*>(point, 0x40) + 0x10; }
inline bool StoryPlace(const BYTE* guid) { return !memcmp(guid, g_echo.base + kStoryPlace[0], 16) || !memcmp(guid, g_echo.base + kStoryPlace[1], 16); }
inline bool ShipPoint(BYTE out[16], uint16_t* region) {
    const BYTE* const p = ShipPointNow();
    if (!p) return false;
    memcpy(out, ShipGuid(p), 16), *region = Rd<uint16_t>(p, 0x48);
    return true;
}
inline bool ShipSame(const ShipOnes& o) {
    const ShipOne &a = o.mine[0], &b = o.his[0];
    return a.state == 2 && b.state == 2 && !a.moving && !b.moving && !memcmp(a.point, b.point, 16);
}
inline bool ShipSame() { return ShipSame(g_ship_one); }
inline bool ShipHidesHim() { return g_place.on && g_ship_one.mine[0].state == 2 && g_ship_one.his[0].state == 2 && g_ship_one.his[0].aboard && !ShipSame(); }

constexpr int kHisRideKind = 4;
inline int ShipThings(const BYTE* point, double near_by, bool cargo) {
    const auto here = [&](const BYTE* at, uint16_t region) {
        double p[3];
        memcpy(p, at, 24);
        return region == Rd<uint16_t>(point, 0x48) && Metres(p, reinterpret_cast<const double*>(point + 0x50)) < near_by;
    };
    int n = 0;
    if (const BYTE* const v = Global(kVehicles))
        for (int i = 0; i < Rd<int>(v, 0x7950) && i < kVehicleRoom; ++i) {
            const BYTE* const r = v + 0x30 + static_cast<size_t>(i) * 0x110;
            if (const BYTE* const o = Rd<const BYTE*>(r, 0xA0); o && Rd<int>(o, 0x498) == kHisRideKind) continue;
            n += here(r + 0x10, Rd<uint16_t>(r, 0x80));
        }
    BYTE* const b = cargo ? Global(kBaggage) : nullptr;
    if (!b) return n;
    auto* const lock = reinterpret_cast<SRWLOCK*>(b + 0x36738);
    if (!TryAcquireSRWLockShared(lock)) return -1;
    __try {
        const BYTE* const* const list = Rd<const BYTE* const*>(b, 0x68);
        for (int i = 0; list && i < Rd<int>(b, 0x60) && i < 65536; ++i) {
            const BYTE* const c = list[i];
            if (!c) continue;
            const BYTE *const holder = Rd<const BYTE*>(c, 0x98), *const what = holder ? Rd<const BYTE*>(holder, 8) : nullptr;
            if (what && Rd<uint64_t>(what, 0x10)) continue;
            if (GateHolds(Rd<uint64_t>(c, 0x18))) continue;
            n += here(c + 0x40, Rd<uint16_t>(c, 0x80));
        }
    } __finally {
        ReleaseSRWLockShared(lock);
    }
    return n;
}

inline void ShipLeavesOwn(ShipPlace& s, const BYTE* m, const BYTE* point, bool fresh = false) {
    ShipOwn o = {};
    memcpy(o.point, ShipGuid(point), 16), o.region = Rd<uint16_t>(point, 0x48), o.fresh = fresh;
    if (!fresh) memcpy(o.snow, s.kept_snow, 9), o.first = s.kept_first;
    Call<void>(kCombine, point + 0x50, static_cast<BYTE*>(o.place), point + 0x90);
    const BYTE* const rules = Rd<const BYTE*>(Rd<const BYTE*>(m, 0x10), 0x28);
    if (const BYTE* const spots = rules && Rd<int>(rules, 0x20) > 4 ? Rd<const BYTE*>(rules, 0x28) + 4 * 0x40 : nullptr) {
        alignas(16) BYTE in_it[0x40] = {};
        for (size_t i = 0; i < 3; ++i) {
            const double v = Rd<float>(spots, 0x30 + i * 4);
            memcpy(in_it + i * 8, &v, 8), memcpy(in_it + 0x18 + i * 12, spots + i * 0x10, 12);
        }
        Call<void>(kCombine, point + 0x50, static_cast<BYTE*>(o.spot), static_cast<BYTE*>(in_it));
        o.spot_known = SanePlace(reinterpret_cast<const double*>(o.spot));
    }
    AcquireSRWLockExclusive(&s.lock);
    s.own = o, memcpy(s.fact, Rd<const BYTE*>(ShipScenes(m), 0x30) + 0x10, 16);
    ReleaseSRWLockExclusive(&s.lock);
    InterlockedExchange(&s.away, 1);
}
inline void ShipIsOwn(ShipPlace& s) { InterlockedExchange(&s.away, 0); }
inline ShipOwn ShipOwnNow(ShipPlace& s) {
    AcquireSRWLockShared(&s.lock);
    const ShipOwn o = s.own;
    ReleaseSRWLockShared(&s.lock);
    return o;
}
inline const BYTE* ShipBuilding() {
    const BYTE* const all = Global(kBuildings);
    const BYTE* const known = all ? Rd<const BYTE*>(all, 0x810) : nullptr;
    const uint64_t name = known ? Rd<uint64_t>(known, 8) : 0;
    const BYTE* const list = name >> 56 == 0x1F ? Rd<const BYTE*>(all, 0x48) : nullptr;
    const BYTE* const b = list ? Rd<const BYTE*>(list, static_cast<size_t>(name >> 41 & 0x7FFF) * 8) : nullptr;
    return b && Rd<uint64_t>(b, 0x68) == name ? b : nullptr;
}
template <class F>
inline void ShipSaves(ShipPlace& s, F f) {
    if (!s.away) return;
    if (!s.save_dead) Guarded(&s.save_dead, "his own ship's place in the save", f);
    if (s.save_dead) InterlockedExchange(&s.bad, 1);
}
inline thread_local const BYTE* t_ship_value = nullptr;
inline void GuidOutHook(void* stream, const BYTE* guid) {
    ShipPlace& s = g_place;
    ShipOwn o;
    const BYTE* give = guid;
    ShipSaves(s, [&] {
        const bool value = t_ship_value && guid == t_ship_value;
        t_ship_value = !value && !memcmp(guid, s.fact, 16) ? guid + 0x10 : nullptr;
        if (value) o = ShipOwnNow(s), give = o.point, InterlockedIncrement(&s.facts);
    });
    reinterpret_cast<void (*)(void*, const BYTE*)>(s.guid.call_original)(stream, give);
}
inline void ShipOutHook(void* self, void* stream) {
    ShipPlace& s = g_place;
    const auto write = reinterpret_cast<void (*)(void*, void*)>(s.manager.call_original);
    BYTE* const m = Global(kShipManager);
    BYTE snow[4] = {}, first = 0;
    bool swapped = false;
    ShipSaves(s, [&] {
        const ShipOwn o = ShipOwnNow(s);
        memcpy(snow, m + 0xEC, 4), first = m[0x631];
        memcpy(m + 0xEC, o.snow, 4), m[0x631] = o.first, swapped = true;
    });
    write(self, stream);
    if (swapped) memcpy(m + 0xEC, snow, 4), m[0x631] = first, InterlockedIncrement(&s.managers);
}
inline uint64_t RecordOutHook(BYTE* building, BYTE* record, uint64_t a, uint64_t b) {
    ShipPlace& s = g_place;
    const uint64_t r = reinterpret_cast<uint64_t (*)(BYTE*, BYTE*, uint64_t, uint64_t)>(s.record.call_original)(building, record, a, b);
    if (s.away && s.writer == GetCurrentThreadId())
        ShipSaves(s, [&] {
            if (ShipBuilding() != building) return;
            const ShipOwn o = ShipOwnNow(s);
            memcpy(record + 6, &o.region, 2), memcpy(record + 0x10, o.place, 0x40);
            InterlockedIncrement(&s.records);
        });
    return r;
}
inline void ShipWriter(bool begins) { InterlockedExchange(reinterpret_cast<volatile LONG*>(&g_place.writer), begins ? static_cast<LONG>(GetCurrentThreadId()) : 0); }
inline void ShipSaveCounts(ShipPlace& s, bool must) { s.facts = s.records = s.managers = s.spots = 0, s.must = must, s.judged = false; }
inline void ShipSaveBegins() { g_place.bad = 0, ShipSaveCounts(g_place, false); }
inline bool ShipSaveBad() { return g_place.bad != 0; }
inline bool ShipSaveWaited() { return g_place.must && !g_place.judged; }
inline bool ShipSaveJudge(int state) {
    ShipPlace& s = g_place;
    if (!ShipSaveWaited() || state < 3) return false;
    s.judged = true;
    bool left_out = false;
    if (!s.records)
        Guarded(&s.save_dead, "his own ship's place in the save", [&] {
            const BYTE* const b = ShipBuilding();
            const BYTE* const owner = b ? Rd<const BYTE*>(b, 0x188) : nullptr;
            left_out = b && ((owner && Rd<uint64_t>(owner, 0xA8)) || b[0x3CC]);
        });
    if (s.facts && s.managers && (s.records || left_out) && !s.asked) return true;
    InterlockedExchange(&s.bad, 1);
    Event("ship: this save does not have his own place everywhere (facts %ld, managers %ld, records %ld%s%s)", s.facts, s.managers, s.records, left_out ? ", left out by the game" : "", s.asked ? "; his story asked for another place meanwhile" : "");
    return true;
}
inline bool ShipUnderHim(const ShipPlace& s) { return s.away && s.near_ship; }
inline bool ShipRefusesSave() {
    const ShipPlace& s = g_place;
    return ShipUnderHim(s) && (s.own.region != s.in.region || !s.own.spot_known || s.fits != 1);
}
inline void ShipSavesAt(void* system, uint64_t* how) {
    ShipPlace& s = g_place;
    ShipSaveCounts(s, s.away != 0);
    if (!ShipUnderHim(s)) return;
    if (ShipRefusesSave()) return void(InterlockedExchange(&s.bad, 1));
    ShipSaves(s, [&] {
        const ShipOwn o = ShipOwnNow(s);
        memcpy(static_cast<BYTE*>(system) + 0x18, o.spot, 24), memset(static_cast<BYTE*>(system) + 0x30, 0, 16);
        *how = (*how & ~0xFFull) | 2;
        InterlockedIncrement(&s.spots);
    });
}

inline void StoryAsksHook(const BYTE* guid) {
    ShipPlace& s = g_place;
    BYTE to[16] = {};
    bool read = false;
    if (!s.save_dead) Guarded(&s.save_dead, "what his story wants of the ship", [&] { memcpy(to, guid, 16), read = true; });
    reinterpret_cast<void (*)(const BYTE*)>(s.story.call_original)(guid);
    if (!read) return;
    AcquireSRWLockExclusive(&s.asked_lock);
    memcpy(s.asked_for, to, 16), InterlockedExchange(&s.asked, 1);
    ReleaseSRWLockExclusive(&s.asked_lock);
}
inline void ShipStory(ShipPlace& s, const BYTE* m, const BYTE* point, bool busy) {
    if (!s.asked) return;
    BYTE id[16];
    AcquireSRWLockExclusive(&s.asked_lock);
    memcpy(id, s.asked_for, 16), InterlockedExchange(&s.asked, 0);
    ReleaseSRWLockExclusive(&s.asked_lock);
    const BYTE* const to = ShipPointOf(id);
    if (!to) return;
    s.script = busy;
    if (!s.away) return;
    if (ShipSaveWaited()) InterlockedExchange(&s.bad, 1);
    ++s.storied;
    if (!busy && to == point) ShipIsOwn(s);
    else if (memcmp(s.own.point, id, 16)) ShipLeavesOwn(s, m, to, true);
    Event("ship: his own story sends it to %08X: that is his own place now%s", Rd<uint32_t>(id, 0), to == point ? " (it is there already)" : "");
}

inline bool ShipReady(const ShipPlace& s) { return s.on && !s.dead && s.save_on && !s.save_dead && g_guard.on; }
inline const char* ShipHeld(ShipPlace& s, const BYTE* m) {
    const ShipPlaceIn& in = s.in;
    if (!ShipReady(s)) return "a part that keeps his own place in the save is off";
    if (in.leaves) return "he is leaving";
    if (in.bits & kLeaveBits) return "a scene, a room, a travel or loading";
    if ((Rd<uint32_t>(m, 0xC0) & kShipBusy) || Rd<uint64_t>(m, 0xC8)) return "the ship is on its way";
    if (const int fight = Rd<int>(m, 0x208); (fight && fight != 4) || Rd<uint64_t>(m, 0x48)) return "something of the story goes on around the ship";
    if (AreaBusy()) return "the game is changing a region";
    const BYTE *const all = Global(kBuildings), *const rules = Rd<const BYTE*>(Rd<const BYTE*>(m, 0x10), 0x28);
    if (!all || !Rd<const BYTE*>(all, 0x810)) return "the ship's building is not there";
    BYTE* const up = rules && Rd<int>(rules, 0x58) > 0 ? Rd<BYTE*>(Rd<const BYTE*>(rules, 0x60), 0) : nullptr;
    if (up && !(Call<float>(kFloatFact, Global(kFacts), g_echo.base + kEverybody, up) <= 0)) return "the story holds the ship where it is";
    return nullptr;
}
inline double ShipTooNear(const BYTE* m) {
    const BYTE* const sailing = Rd<const BYTE*>(Rd<const BYTE*>(m, 0x10), 0x38);
    const float f = sailing ? Rd<float>(sailing, 0x48) : 0.0f;
    return f > 1.0f && f < 5000.0f ? f : kFromFar;
}
inline int ShipThingsAwake(const ShipPlace& s, const BYTE* own) {
    if (!own || !s.in.sam || s.in.region != Rd<uint16_t>(own, 0x48) || Metres(reinterpret_cast<const double*>(s.in.sam), reinterpret_cast<const double*>(own + 0x50)) >= kAwake) return 0;
    return ShipThings(own, kInShip, true);
}
inline const char* ShipHeldByHim(ShipPlace& s, const BYTE* m, const BYTE* target, bool agreed) {
    if (const char* const held = ShipHeld(s, m)) return held;
    if (!s.in.sam) return "his place is not known";
    const double limit = agreed ? ShipTooNear(m) : 0;
    if (s.one->mine[0].aboard || s.from_ship < kOnShip || (agreed ? s.from_ship <= limit : s.loaded && s.from_ship < kFromFar)) return agreed ? kShipBeside : "he is aboard or near the ship";
    if (s.in.region == Rd<uint16_t>(target, 0x48) && Metres(reinterpret_cast<const double*>(s.in.sam), reinterpret_cast<const double*>(target + 0x50)) < (limit > kToFar ? limit : kToFar)) return "he stands where it would come";
    return nullptr;
}
inline void ShipPutTo(ShipPlace& s, BYTE* m, BYTE* target, bool home) {
    const ShipPlaceIn& in = s.in;
    if (memcmp(s.to, ShipGuid(target), 16)) s.tries = 0;
    memcpy(s.to, ShipGuid(target), 16);
    s.pause = in.now + ((static_cast<LONG64>(kShipPause) << (s.tries < 6 ? s.tries : 6)) * g_echo.freq), ++s.tries, s.put = in.now, s.calm = 0;
    if (!s.away) ShipLeavesOwn(s, m, ShipPointOf(s.at));
    Call<void>(kShipSet, m, Rd<BYTE*>(target, 0x40));
    if (ShipPointNow() != target) return ++s.failed, Event("ship: the game did not take the place (try %d)", s.tries);
    memcpy(s.at, ShipGuid(target), 16);
    ++(home ? s.back : s.moved);
    if (home) memset(s.allowed, 0, 16);
    Event(home ? "ship: back at his own place" : "ship: moved to the host's place");
}
inline void ShipLog(ShipPlace& s, const BYTE* m, const BYTE* point, const ShipOne& me);

inline void ShipPlaceStep(ShipPlace& s, const ShipPlaceIn& in) {
    s.in = in;
    ShipOne &me = s.one->mine[0], &his = s.one->his[0];
    if (in.title) {
        s.known = s.near_ship = false, me.state = 0, s.script = s.course = false, s.asked = 0, s.lost = s.calm = s.pause = s.put = 0, s.tries = 0, s.fits = -1, memset(s.allowed, 0, 16);
        return ShipIsOwn(s);
    }
    BYTE* const m = Global(kShipManager);
    BYTE* point = in.world ? ShipPointNow() : nullptr;
    if (!point) return void(me.moving = me.state == 2);
    const uint32_t c0 = Rd<uint32_t>(m, 0xC0);
    const bool busy = (c0 & kShipBusy) || Rd<uint64_t>(m, 0xC8);
    const BYTE* const id = ShipGuid(point);

    ShipStory(s, m, point, busy);
    if (busy) {
        s.script = s.script || (c0 & 0x20);
        s.course = s.course || ((in.guest || s.agreed) && !s.script);
        if (s.course && s.known && !s.away) ShipLeavesOwn(s, m, ShipPointOf(s.at));
    } else {
        const bool other = s.known && memcmp(s.at, id, 16);
        if (other && s.course) {
            ++s.flown, Event("ship: a course of the two is over; his own place stays what it was");
        } else if (s.away && other && memcmp(s.own.point, id, 16)) {
            ++s.storied, ShipIsOwn(s), Event("ship: something of his own game moved it: that is his own place now");
        }
        memcpy(s.at, id, 16), s.known = true, s.script = s.course = false;
        if (s.away && !memcmp(s.own.point, id, 16) && (s.own.fresh || in.now - s.put > kShipSettles * g_echo.freq)) {
            if (!s.own.fresh) memcpy(m + 0xEC, s.own.snow, 9), m[0x631] = s.own.first;
            ShipIsOwn(s);
        }
        if (!s.away) memcpy(s.kept_snow, m + 0xEC, 9), s.kept_first = m[0x631];
        if (s.tries && in.now - s.put > kShipHolds * g_echo.freq) s.tries = 0;
    }

    const double* const sam = reinterpret_cast<const double*>(in.sam);
    const BYTE *const part = Rd<const BYTE*>(m, 0x30), *const ship = Rd<const BYTE*>(m, 0x18);
    const bool room = Global(kStates) && Global(kBuildings) && Call<uint8_t>(kShipRoom);
    bool in_hull = false;
    double from_ship = 1e9;
    if (sam && in.region == Rd<uint16_t>(point, 0x48)) from_ship = Metres(sam, reinterpret_cast<const double*>(point + 0x50));
    if (ship && sam) {
        double mid[3];
        memcpy(mid, m + 0x68, 24);
        for (int i = 0; i < 3; ++i) s.off[i] = sam[i] - mid[i];
        in_hull = ShipLevel(sam, mid) < kHull && fabs(s.off[2]) < kHullHigh;
        if (part) {
            float a[9], b[9];
            memcpy(a, part + 0x168, 36), memcpy(b, point + 0x68, 36);
            bool same = Metres(reinterpret_cast<const double*>(part + 0x150), reinterpret_cast<const double*>(point + 0x50)) < 0.5;
            for (int i = 0; i < 9; ++i) same = same && fabsf(a[i] - b[i]) < 0.01f;
            if (!busy) s.fits = same;
        }
    }
    s.from_ship = from_ship, s.loaded = ship != nullptr;
    const int state = part ? part[0x194] : 3;
    memcpy(me.point, id, 16), me.region = Rd<uint16_t>(point, 0x48), me.moving = busy || (in.bits & kShipScene);
    me.down = static_cast<BYTE>(state >= 0 && state < 6 ? state : 0);
    me.aboard = static_cast<BYTE>((in_hull && !room ? 1 : 0) | (room ? 2 : 0) | (c0 & 0x100 ? 4 : 0));
    me.state = 2;
    s.near_ship = me.aboard || (from_ship < 1e9 && ShipLevel(sam, reinterpret_cast<const double*>(point + 0x50)) < kMaybeShip) ||
                  (ship && sam && ShipLevel(sam, reinterpret_cast<const double*>(m + 0x68)) < kMaybeShip);
    ShipLog(s, m, point, me);

    if (in.guest) s.lost = 0;
    else if (!s.lost) s.lost = in.now;
    if (in.now - s.looked < g_echo.freq / 2) return;
    s.looked = in.now, s.scene_waits = Call<uint8_t>(kShipQuiet) != 0;
    BYTE *const own = s.away ? ShipPointOf(s.own.point) : point, *target = nullptr;
    bool home = false;
    s.why = "";
    if (busy) s.why = "the ship is on its way";
    else if (in.guest) {
        if (his.state != 2) s.why = "the host has not told yet where his is";
        else if (his.moving) s.why = "the host's is on its way";
        else if (s.agreed) s.why = "my course flies, and the host's ship is to follow";
        else if (ShipThingsAwake(s, own)) {
            s.why = "vehicles or cargo of his own stand at his own place, and he is near", home = s.away && own != point, target = home ? own : nullptr;
        } else if (target = ShipPointOf(his.point); !target) s.why = "this game does not have the host's place";
        else if (target == point) target = nullptr;
        else if (StoryPlace(his.point) || StoryPlace(id)) s.why = "one of the two is a place of the story", target = nullptr;
        else if (ShipThings(target, kParked, false)) s.why = "a vehicle stands where the ship would come", target = nullptr;
    } else if (s.away && own && own != point) {
        if (in.now - s.lost > kShipBack * g_echo.freq) target = own, home = true;
        s.why = "the line is gone: back to his own place after a minute";
    }
    if (target) {
        const char* held = ShipHeldByHim(s, m, target, !home && !memcmp(s.allowed, ShipGuid(target), 16));
        if (!held && in.now < s.pause) held = "it was tried just now";
        if (held) s.why = held;
        if (held || !s.calm) s.calm = held ? 0 : in.now;
        else if (in.now - s.calm >= kShipCalm * g_echo.freq) ShipPutTo(s, m, target, home);
    } else {
        s.calm = 0;
    }
    if (s.told != s.why) {
        s.told = s.why;
        if (*s.why && s.lines++ < 2000) Event("ship: stays where it is: %s", s.why);
    }
}
inline void ShipPlaceStep(bool world, const BYTE* sam) {
    ShipPlace& s = g_place;
    if (!s.on) return;
    const SkyIn line = SkyInNow(world && g_echo.sam_model);
    ShipPlaceIn in = {};
    in.world = line.world && sam, in.guest = line.guest && line.open, in.title = g_echo.on_title, in.leaves = g_leave.phase != LeavePhase::Idle;
    in.now = Now(), in.bits = g_echo.s.bits0, in.region = static_cast<uint16_t>(line.mine & 0xFFFF), in.sam = sam ? sam + 0xE8 : nullptr;
    Guarded(&s.dead, "the place of the ship", [&] { ShipPlaceStep(s, in); });
    if (s.dead) g_ship_one.mine[0].state = 0;
}

inline bool ShipMayMove(const char** why, bool by_menu = false) {
    ShipPlace& s = g_place;
    const BYTE* const m = Global(kShipManager);
    const ShipOne& me = s.one->mine[0];
    *why = "his ship is not known yet";
    if (!s.on || s.dead || !s.in.world || !s.known || me.state != 2 || !m) return false;
    *why = "he is leaving";
    if (s.in.leaves) return false;
    *why = "a scene, a travel or loading";
    if (s.in.bits & kLeaveBits & ~(me.aboard & 2 ? 1ll << 3 : 0)) return false;
    *why = "the ship is on its way";
    if ((Rd<uint32_t>(m, 0xC0) & kShipBusy) || Rd<uint64_t>(m, 0xC8)) return false;
    *why = "the game is changing a region";
    if (AreaBusy()) return false;
    *why = "the lift takes him to the host";
    if (g_lift.phase == LiftPhase::Asked) return false;
    *why = "a place of the story";
    if (StoryPlace(s.at)) return false;
    if (g_two_pcs && s.in.guest) {
        *why = "a part that keeps his own place in the save is off";
        if (!ShipReady(s)) return false;
        const int things = by_menu && !s.away ? ShipThings(ShipPointOf(s.at), kInShip, true) : 0;
        *why = things < 0 ? kShipListBusy : "vehicles or cargo of his own stand in his ship at his own place";
        if (things) return false;
    }
    return *why = "", true;
}
inline bool ShipMayFollow(const BYTE guid[16], const char** why) {
    ShipPlace& s = g_place;
    const BYTE *const m = Global(kShipManager), *const target = ShipPointOf(guid);
    *why = "this game does not have that place";
    if (!m || !target) return false;
    if ((s.one->mine[0].aboard & 7) == 1 && !BrokenOnPurpose(kBreakBeside)) {
        alignas(16) BYTE ask[0x80] = {};
        const BYTE* const kind = g_echo.base + kShipCanVtable;
        memcpy(ask, &kind, 8);
        Call<uint8_t>(kShipCan, Global(kShipManager), static_cast<BYTE*>(ask), const_cast<BYTE*>(target));
        *why = kShipBeside;
        if (!m[0xD0]) return false;
    }
    if (s.one->mine[0].aboard) {
        const BYTE* const own = s.away ? nullptr : ShipPointOf(s.at);
        const int in_it = own ? ShipThings(own, kInShip, true) : 0;
        *why = kShipListBusy;
        if (in_it < 0) return false;
        *why = "he sits in a vehicle, and his own things stand in the ship at his own place";
        if (in_it && MyRide()) return false;
        *why = "vehicles or cargo of his own stand in the ship at his own place, and the new place is too near to leave them there";
        if (in_it && Rd<uint16_t>(target, 0x48) == Rd<uint16_t>(own, 0x48) && Metres(reinterpret_cast<const double*>(target + 0x50), reinterpret_cast<const double*>(own + 0x50)) < kAwake + kInShip) return false;
        return *why = "", true;
    }
    const int things = ShipThingsAwake(s, ShipPointOf(s.away ? s.own.point : s.at));
    *why = things < 0 ? kShipListBusy : "vehicles or cargo of his own stand at his own place, and he is near";
    if (things) return false;
    *why = "a vehicle stands where the ship would come";
    if (ShipThings(target, kParked, false)) return false;
    const char* const held = ShipHeldByHim(s, m, target, true);
    return *why = held ? held : "", !held;
}
inline bool ShipCommit(const BYTE guid[16], const char** why) {
    ShipPlace& s = g_place;
    if (!ShipMayMove(why)) return false;
    BYTE *const m = Global(kShipManager), *const target = ShipPointOf(guid);
    const bool guest = g_two_pcs && s.in.guest;
    const ShipOne& me = s.one->mine[0];
    *why = "this game does not have that place";
    if (!target) return false;
    *why = "a place of the story";
    if (StoryPlace(guid)) return false;
    *why = "it is there already";
    if (!memcmp(guid, s.at, 16)) return false;
    if (guest && !me.aboard) return memcpy(s.allowed, guid, 16), s.pause = 0, ++s.commits, *why = "", true;
    const uint16_t region = Rd<uint16_t>(target, 0x48);
    *why = "the game has no rule for his cargo on the way to that region";
    if (me.aboard && region != s.in.region && !CargoRule(region)) return false;
    alignas(16) BYTE ask[0x80] = {};
    const BYTE* const kind = g_echo.base + kShipCanVtable;
    memcpy(ask, &kind, 8);
    Call<uint8_t>(kShipCan, m, static_cast<BYTE*>(ask), target);
    const uint32_t no = Rd<uint32_t>(ask, 0x10);
    *why = no & 1 ? "he stands too near to the ship, and not in it" : "the game says no";
    if (no) return false;
    *why = "he is in the ship, and the game would leave him behind";
    if (me.aboard && !m[0xD0] && !(me.aboard & 2)) return false;
    if (guest && !ShipMayFollow(guid, why)) return false;
    const int stay = guest && !s.away ? ShipThings(ShipPointOf(s.at), kInShip, true) : 0;
    memcpy(s.allowed, guid, 16);
    if (guest) {
        if (!s.away) ShipLeavesOwn(s, m, ShipPointOf(s.at));
        s.course = true;
    }
    memcpy(m + 0xC8, &target, 8);
    if (stay) Event("ship: he goes along, and his own things (%d) stay at his own place: the game's order for them is left out", stay);
    else Call<void>(kShipBegins, m, BYTE{0}, BYTE{0});
    const uint32_t bits = Rd<uint32_t>(m, 0xC0) | 0x80;
    memcpy(m + 0xC0, &bits, 4);
    return ++s.commits, *why = "", true;
}

inline void ShipListPlaces(const BYTE* m) {
    const BYTE* const scenes = ShipScenes(m);
    BYTE* const* const list = Rd<BYTE* const*>(scenes, 0x28);
    const int n = Rd<int>(scenes, 0x20);
    Event("ship: the game has %d places for it; its menu lets none go while he stands within %.0f m", n, ShipTooNear(m));
    for (int i = 0; i < n && i < 256; ++i) {
        const BYTE *const p = list[i], *const entry = Rd<const BYTE*>(p, 0x40);
        if (!entry) continue;
        const double* const at = reinterpret_cast<const double*>(p + 0x50);
        BYTE* const fact = Rd<BYTE*>(p, 0xD0);
        const int open = fact ? Call<uint8_t>(kGetFact, Global(kFacts), g_echo.base + kEverybody, fact) : -1;
        Event("ship: place %d is %08X, region %u, %.0f %.0f %.0f, unlocked %d, in use %d%s", i, Rd<uint32_t>(entry, 0x10), Rd<uint16_t>(p, 0x48), at[0], at[1], at[2], open, p[0xD8], StoryPlace(entry + 0x10) ? ", the story's" : "");
    }
}
inline void ShipLog(ShipPlace& s, const BYTE* m, const BYTE* point, const ShipOne& me) {
    if (!s.listed) s.listed = true, ShipListPlaces(m);
    const BYTE *const part = Rd<const BYTE*>(m, 0x30), *const rules = part ? Rd<const BYTE*>(part, 0x30) : nullptr;
    int fact[2] = {-1, -1};
    for (size_t i = 0; rules && i < 2; ++i)
        if (Rd<int>(rules, 0x38) > static_cast<int>(7 + i))
            if (BYTE* const f = Rd<BYTE*>(Rd<const BYTE*>(rules, 0x40), (7 + i) * 8)) fact[i] = Call<uint8_t>(kGetFact, Global(kFacts), m + 0x20, f);
    BYTE now[24] = {};
    memcpy(now, ShipGuid(point), 8), memcpy(now + 8, m + 0xC0, 4), memcpy(now + 12, m + 0xA8, 4);
    now[16] = me.moving, now[17] = me.down, now[18] = me.aboard, now[19] = static_cast<BYTE>(fact[0]), now[20] = static_cast<BYTE>(fact[1]), now[21] = part != nullptr, now[22] = static_cast<BYTE>(s.away);
    if (!memcmp(now, s.seen, sizeof(now)) || s.lines > 2000) return;
    memcpy(s.seen, now, sizeof(now)), ++s.lines;
    Event("ship: at %08X in region %u%s%s | state %d, +A8 %u, +C0 %X, facts %d/%d, in the world %s | aboard %d (from its middle %.1f %.1f %.1f)", Rd<uint32_t>(now, 0), Rd<uint16_t>(point, 0x48),
          me.moving ? ", moving" : "", s.away ? ", not his own place" : "", part ? part[0x194] : -1, Rd<uint32_t>(now, 12), Rd<uint32_t>(now, 8), fact[0], fact[1], part ? "yes" : "no", me.aboard, s.off[0], s.off[1], s.off[2]);
}

inline void PrepareShipPlace(NearPage& page) {
    static const struct { uint32_t at; BYTE n, bytes[16]; bool save; } known[] = {
        {kShipNow, 16, {0x40, 0x53, 0x48, 0x83, 0xEC, 0x40, 0x48, 0x8B, 0x05, 0xC3, 0xB8, 0xDF, 0x02, 0x48, 0x33, 0xC4}, false},
        {0xBBDF50, 4, {0x48, 0x8B, 0x59, 0x30}, false},
        {0xBBDFA3, 8, {0x49, 0x8B, 0x48, 0x40, 0x4C, 0x3B, 0x51, 0x18}, false},
        {kShipSet, 16, {0x48, 0x85, 0xD2, 0x0F, 0x84, 0xA9, 0x02, 0x00, 0x00, 0x4C, 0x8B, 0xDC, 0x55, 0x56, 0x57, 0x41}, false},
        {0xBBD966, 5, {0x44, 0x0F, 0xB7, 0x7B, 0x48}, false},
        {0xBBD96B, 11, {0x4C, 0x8D, 0x83, 0x90, 0x00, 0x00, 0x00, 0x48, 0x8D, 0x4B, 0x50}, false},
        {kShipRoom, 16, {0x48, 0x83, 0xEC, 0x28, 0x48, 0x8B, 0x05, 0x35, 0x09, 0x68, 0x05, 0x83, 0x78, 0x30, 0x04, 0x7E}, false},
        {kShipCan, 16, {0x48, 0x89, 0x5C, 0x24, 0x08, 0x48, 0x89, 0x74, 0x24, 0x10, 0x48, 0x89, 0x7C, 0x24, 0x18, 0x55}, false},
        {0xBBDD72, 6, {0x88, 0x86, 0xD0, 0x00, 0x00, 0x00}, false},
        {kShipBegins, 16, {0x48, 0x89, 0x5C, 0x24, 0x10, 0x48, 0x89, 0x74, 0x24, 0x18, 0x55, 0x57, 0x41, 0x55, 0x41, 0x56}, false},
        {0x14C2770, 7, {0x49, 0x89, 0x86, 0xC8, 0x00, 0x00, 0x00}, false},
        {0x14C2824, 11, {0x41, 0x81, 0x8E, 0xC0, 0x00, 0x00, 0x00, 0x80, 0x00, 0x00, 0x00}, false},
        {0xBBDC36, 4, {0x48, 0x8B, 0x4A, 0x38}, false},
        {0xBBDC3D, 5, {0xC5, 0xFA, 0x10, 0x41, 0x48}, false},
        {kShipQuiet, 5, {0x48, 0x83, 0xEC, 0x38, 0xE8}, false},
        {kCombine, 16, {0x48, 0x8B, 0xC4, 0x48, 0x89, 0x58, 0x18, 0x48, 0x89, 0x78, 0x20, 0x55, 0x48, 0x8D, 0xA8, 0x58}, false},
        {kFloatFact, 16, {0x48, 0x89, 0x5C, 0x24, 0x08, 0x48, 0x89, 0x6C, 0x24, 0x10, 0x48, 0x89, 0x74, 0x24, 0x18, 0x57}, false},
        {kStoryPlace[0], 16, {0xB6, 0x70, 0x4D, 0x89, 0x89, 0xC3, 0x47, 0xC0, 0x9F, 0x23, 0xA9, 0xC3, 0x90, 0x66, 0xE2, 0x27}, false},
        {kStoryPlace[1], 16, {0x4A, 0xA0, 0xCF, 0x24, 0x95, 0x7E, 0x48, 0x13, 0x9A, 0x44, 0x6E, 0x79, 0x4E, 0x3C, 0xD7, 0xE0}, false},
        {0xBBCB31, 8, {0xC5, 0xF8, 0x10, 0x90, 0x30, 0x01, 0x00, 0x00}, false},
        {0x1F2815A, 7, {0x48, 0x63, 0xAB, 0x50, 0x79, 0x00, 0x00}, false},
        {kStoryAsks, 16, {0x40, 0x57, 0x48, 0x83, 0xEC, 0x20, 0x48, 0x8B, 0x3D, 0x03, 0x9E, 0x67, 0x05, 0x48, 0x8B, 0x47}, true},
        {0xBC4827, 14, {0xE8, 0x04, 0x97, 0xFF, 0xFF, 0x48, 0x3B, 0xD8, 0x0F, 0x84, 0xE4, 0x00, 0x00, 0x00}, true},
        {0x1262EFB, 12, {0x48, 0x8B, 0x44, 0x24, 0x48, 0x49, 0x89, 0x86, 0x10, 0x08, 0x00, 0x00}, true},
        {0x1269998, 13, {0x48, 0x8B, 0x56, 0x48, 0x48, 0xC1, 0xF8, 0x29, 0x25, 0xFF, 0x7F, 0x00, 0x00}, true},
        {0x125BF72, 16, {0x48, 0x8B, 0x80, 0x88, 0x01, 0x00, 0x00, 0x48, 0x85, 0xC0, 0x74, 0x09, 0x4C, 0x39, 0xB0, 0xA8}, true},
        {0x229546F, 4, {0xF6, 0x42, 0x20, 0x01}, true},
        {0x2295473, 4, {0x48, 0x8D, 0x72, 0x10}, true},
        {0x127FF06, 2, {0x88, 0x02}, true},
        {0x127FF26, 4, {0x66, 0x89, 0x42, 0x06}, true},
        {0x12803E9, 5, {0xC5, 0xFC, 0x11, 0x43, 0x10}, true},
        {0x6BB2E0, 4, {0x80, 0x7D, 0x50, 0x02}, true},
        {0x6BD816, 4, {0x44, 0x38, 0x78, 0x21}, true},
        {0x6BD81C, 6, {0xC4, 0xC1, 0x78, 0x10, 0x46, 0x18}, true},
        {0x6BD828, 6, {0xC4, 0xC1, 0x78, 0x10, 0x76, 0x30}, true},
    };
    ShipPlace& s = g_place;
    s.on = s.save_on = true;
    for (const auto& k : known)
        if (memcmp(g_echo.base + k.at, k.bytes, k.n)) {
            (k.save ? s.save_on : s.on) = false;
            Event("ship: the game's code differs at %X: %s", k.at, k.save ? "it stays where it is" : "nothing is told of it");
        }
    if (s.on && s.save_on)
        s.save_on = s.guid.Prepare(page, g_echo.base + kGuidOut, reinterpret_cast<const void*>(&GuidOutHook), 8) && s.manager.Prepare(page, g_echo.base + kShipOut, reinterpret_cast<const void*>(&ShipOutHook), 5) &&
                    s.record.Prepare(page, g_echo.base + kRecordOut, reinterpret_cast<const void*>(&RecordOutHook), 5) &&
                    s.story.Prepare(page, g_echo.base + kStoryAsks, reinterpret_cast<const void*>(&StoryAsksHook), 6);
}
inline void OpenShipPlace() {
    ShipPlace& s = g_place;
    if (s.on && s.save_on) s.save_on = s.guid.Enable() && s.manager.Enable() && s.record.Enable() && s.story.Enable();
}
inline void LogShipPlace() {
    const ShipPlace& s = g_place;
    if (!g_log_now || !(g_two_pcs || g_apart)) return;
    const ShipOne &me = g_ship_one.mine[0], &his = g_ship_one.his[0];
    g_log_now("the ship: %s; mine %08X region %u%s aboard %d%s, his %08X region %u%s aboard %d, the same place %s | moved %d, back %d, not taken %d, by the story %d, courses %d (asked %d), refused %ld | %s | "
              "last save: own place in %ld facts, %ld records, %ld managers, him at his own ship %ld%s | scene waits %d, stands on its point %d",
              !s.on ? "OFF (the game's code differs)" : s.dead ? "OFF AFTER A FAULT" : !s.save_on ? "STAYS (its part in the save is off)" : s.save_dead ? "STAYS (a fault in a save)" : "on", me.state == 2 ? Rd<uint32_t>(me.point, 0) : 0, me.region,
              me.moving ? " moving" : "", me.aboard, s.away ? " (not his own place)" : "", his.state == 2 ? Rd<uint32_t>(his.point, 0) : 0, his.region, his.moving ? " moving" : "", his.aboard, ShipSame() ? "yes" : "no", s.moved, s.back, s.failed,
              s.storied, s.flown, s.commits, g_ship_one.refused, *s.why ? s.why : "nothing to do", s.facts, s.records, s.managers, s.spots, s.bad ? ", THROWN AWAY" : "", s.scene_waits, s.fits);
}

}
