#pragma once

namespace ds2coop {

constexpr uint32_t kGimmicks = 0x623F9B0;
constexpr uint32_t kWaterLevels = 0x623FA18;
constexpr uint32_t kQuakeStart = 0x1EB0300;
constexpr uint32_t kQuakeStartFar = 0x1EA3C10;
constexpr uint32_t kNearStart = 0x1E25DA0, kNearSetup = 0x1E25E40, kFarStart = 0x1E25B70, kFarSetup = 0x1E25BA0, kStormStep = 0x1E79B20, kRiverAsks = 0x1F1C8A0;
constexpr uint32_t kInfoLine = 0x1632B40;
constexpr int kHappens = 48, kFreshQuakes = 16, kLevels = 24, kOldQuakes = 8;
constexpr double kQuakeLate = 3;

struct QuakePair { Id near_one, far_one; };
constexpr QuakePair kQuakes[] = {
    {{0xB94565650198FC54ull, 0xADD804E4EB69278Aull}, {0x174BE343F5C12F5Full, 0x51554AEBD32298B0ull}},
    {{0x424F85152364FF20ull, 0xE354304109C6E7A4ull}, {0x304D376154381F22ull, 0x54C54F472D2B10B9ull}},
    {{0x17469C23FC3112DEull, 0x7F9DBB29913F0DB6ull}, {0x95450506D742046Bull, 0x2633B0F879649787ull}},
    {{0, 0}, {0xFB4129425FF2029Cull, 0x6F8CFDC5C787389Eull}},
    {{0xB440CA57245F0498ull, 0x96956167816103B6ull}, {0xAD46A9838012D7ADull, 0x1A0F7D5B11EC568Full}},
    {{0x10496115714F95F8ull, 0xB48DD6F6F72CC5BBull}, {0xFC40C5864CCB7564ull, 0x8AB945FB98B24AAFull}},
};
inline int QuakeOf(const Id& id, bool far_one) {
    for (int i = 0; !None(id) && i < static_cast<int>(ARRAYSIZE(kQuakes)); ++i)
        if (id == (far_one ? kQuakes[i].far_one : kQuakes[i].near_one)) return i;
    return -1;
}

struct InfoWord {
    uint64_t number;
    BYTE kind;
    BYTE zero[7];
    BYTE* text;
};
static_assert(sizeof(InfoWord) == 0x18);
constexpr uint32_t kWarnings[] = {0x5A714B2D, 0x7D347BC3, 0x28E8A3AD, 0x7C22C746, 0x3B4A3BDA, 0x6F805F31, 0x1DEBDC32, 0x50A813E2, 0x7CD0ACC5, 0x0EBB2FC6, 0x3BB85059, 0x22C390E1, 0x48C56FDF};
inline bool WarningKnown(uint32_t name) {
    for (uint32_t w : kWarnings)
        if (w == name) return true;
    return false;
}
enum : BYTE { kHappensNear = 1, kHappensFar, kHappensRiver, kHappensStorm, kHappensWarn, kHappensOption };
constexpr Id kDrawbridge = {0x4E, 1};
constexpr Id kStormDice = {0x0E433ED2630647ACull, 0x6486EF0154BF20B5ull};
constexpr int kWarnWords = 24;

struct Happening {
    BYTE state;
    bool done;
    BYTE spare[6];
    LONG64 at;
    Id id;
    double middle[3];
    float strength, lasts, radius, value;
    uint32_t area, number;
    BYTE kind, on, zero[6];
};
static_assert(offsetof(Happening, at) == 8 && sizeof(Happening) == 88, "a happening's fields");

struct FreshQuake {
    Id id;
    double middle[3];
    float strength, lasts, radius;
    BYTE far_one, fore, mine_asked, held;
    LONG64 at;
};
struct FreshWarn {
    uint32_t name;
    bool held;
    char words[kWarnWords];
    LONG64 at;
};
struct Level {
    Id id;
    float value, down;
    BYTE own, given, fact, stage;
    LONG64 at;
};
struct Levels {
    Level river[kLevels], storm[kLevels];
};
struct HappenIn {
    bool guest, tells, follow, still, world;
    uint32_t area;
    LONG64 now;
};
struct HappenCount {
    int own_near, own_far, scripted, held, told, heard, started_near, started_far, late, apart, not_loaded, refused_by_game, twice, no_room, other_place, no_manager, forgotten;
    int rivers_told, rivers_turned, storms_told, storms_set, storms_only_mine, storms_only_his, storms_by_fact;
    int options_put, options_back, options_refused;
    int warned, warn_held, warn_told, warn_shown, warn_unknown;
    volatile LONG strength_put, strength_odd, river_other, river_set, lost, refused;
    float storm_apart, latest;
};
struct Happens {
    Detour near_start, near_setup, far_start, far_setup, storm, river, line;
    bool on, no_room;
    volatile LONG dead, dead_rivers, dead_storms, no_table;
    SRWLOCK lock;
    FreshQuake fresh[kFreshQuakes];
    int freshes;
    FreshWarn warn[kFreshQuakes];
    int warns;
    Levels seen;
    Happening plan[kLevels * 2];
    int plans;
    volatile LONG64 follow_until;
    volatile DWORD asking;
    float strength;
    volatile LONG asked_ok;
    Happening mine[kHappens], his[kHappens];
    struct { Id id; LONG64 at; } old[kOldQuakes];
    int olds;
    bool follows;
    HappenIn in;
    HappenCount n;
};
inline Happens g_happens = {};
inline Happens* g_happens_now = &g_happens;

inline bool GoodHappening(const Happening& h) {
    static const BYTE nothing[6] = {};
    if (h.kind < kHappensNear || h.kind > kHappensOption || h.on > 1 || memcmp(h.zero, nothing, 6) || None(h.id) || h.at < 1 || h.area >= kNoArea) return false;
    if (h.kind == kHappensOption) return h.id == kDrawbridge || (h.id == kStormDice && !h.on && h.number < 5);
    if (h.kind == kHappensWarn) {
        const char* const words = reinterpret_cast<const char*>(h.middle);
        for (int i = 0; i < kWarnWords; ++i)
            if (words[i] && static_cast<BYTE>(words[i]) < 32) return false;
        return !words[kWarnWords - 1] && h.id.lo <= UINT32_MAX && WarningKnown(static_cast<uint32_t>(h.id.lo));
    }
    for (double v : h.middle)
        if (!(fabs(v) < 1e5)) return false;
    if (!(h.strength >= 0 && h.strength <= 20) || !(h.lasts >= 0 && h.lasts <= 600) || !(h.radius >= 0 && h.radius <= 20000) || !(fabsf(h.value) < 1e5f)) return false;
    if (h.kind == kHappensRiver) return !None(h.id) && h.on < 2 && h.number < 4 && h.value >= 0 && h.value <= 600;
    if (h.kind == kHappensStorm) return true;
    return QuakeOf(h.id, h.kind == kHappensFar) >= 0 && h.strength > 0 && h.lasts > 0 && h.radius > 0;
}
constexpr Field kHappeningSent[] = {{offsetof(Happening, at), 8, true}, {offsetof(Happening, id), static_cast<int>(sizeof(Happening) - offsetof(Happening, id)), false}};
constexpr int kHappenTable = 24;
inline void SetHappenTableAt(Tables* all, Happening* list, Happens* with) {
    if (!list) return;
    if (all->tables < 1 || all->tables > kHappenTable) {
        if (with && !InterlockedExchange(&with->no_table, 1))
            Event("world events: their list could not be added to the line: there are %d lists where at most %d are expected. So this PC neither tells its quakes nor follows another's.", all->tables, kHappenTable);
        return;
    }
    static BYTE nobody[8];
    while (all->tables < kHappenTable) {
        Table& gap = all->table[all->tables++];
        gap.first = nobody, gap.stride = 8, gap.slots = 1, gap.field = nullptr, gap.fields = 0;
        gap.live = [](const Table&, const BYTE*, int, uint64_t* key) { return *key = 0, false; };
        gap.begin = gap.end = NothingToDo, gap.good = [](const Table&, const BYTE*) { return false; };
        gap.ready = [](const Table&, BYTE*, uint64_t) {};
    }
    Table& t = all->table[kHappenTable];
    all->tables = kHappenTable + 1;
    t.first = reinterpret_cast<BYTE*>(list), t.stride = sizeof(Happening), t.slots = kHappens, t.field = kHappeningSent, t.fields = ARRAYSIZE(kHappeningSent), t.with = with;
    t.live = [](const Table&, const BYTE* e, int, uint64_t* key) {
        const Happening& h = As<Happening>(e);
        *key = h.id.lo ^ h.id.hi * 31 ^ static_cast<uint64_t>(h.kind) << 60 ^ (h.kind <= kHappensFar || h.kind == kHappensWarn ? static_cast<uint64_t>(h.at) : 0) ^ 1;
        return h.state == 2;
    };
    t.begin = [](const Table&, BYTE* e) { As<Happening>(e).state = 1, As<Happening>(e).done = false; };
    t.good = [](const Table& tb, const BYTE* e) {
        const bool good = GoodHappening(As<Happening>(e));
        if (!good && tb.with) InterlockedIncrement(&static_cast<Happens*>(tb.with)->n.refused);
        return good;
    };
    t.ready = [](const Table&, BYTE* e, uint64_t) { As<Happening>(e).state = 2; };
    t.end = [](const Table&, BYTE* e) { As<Happening>(e) = {}; };
}
inline void SetHappenTable(Tables* all, const TableSet& in) {
    SetHappenTableAt(all, in.shells == g_shots.his ? g_happens.his : g_net.mine.shells && in.shells == g_net.mine.shells ? g_happens.mine : nullptr, &g_happens);
}

inline bool HappensFollowed(const Happens& s) { return s.follow_until && Now() < s.follow_until; }
inline void QuakeSeen(Happens& s, const BYTE* q, const Id& id, bool far_one, bool fore, bool mine_asked, bool held) {
    FreshQuake f = {};
    f.id = id, f.far_one = far_one, f.fore = fore, f.mine_asked = mine_asked, f.held = held, f.at = Now();
    if (!held) memcpy(f.middle, q + 8, 24), f.strength = Rd<float>(q, 0x40), f.lasts = Rd<float>(q, 0x38), f.radius = Rd<float>(q, 0x30);
    AcquireSRWLockExclusive(&s.lock);
    if (s.freshes < kFreshQuakes) s.fresh[s.freshes++] = f;
    else InterlockedIncrement(&s.n.lost);
    ReleaseSRWLockExclusive(&s.lock);
}
inline uint8_t QuakeStarts(Happens& s, BYTE* q, const Id* asked, uint8_t fore, bool far_one) {
    const auto original = reinterpret_cast<uint8_t (*)(BYTE*, const Id*, uint8_t)>((far_one ? g_happens.far_start : g_happens.near_start).call_original);
    if (!g_happens.on || g_echo.off || s.dead) return original(q, asked, fore);
    const bool mine_asked = s.asking == GetCurrentThreadId();
    Id id = {};
    bool hold = false;
    Guarded(&s.dead, "world events", [&] {
        id = *asked;
        const BYTE* const loaded = Rd<const BYTE*>(q, far_one ? 0x48 : 0x98);
        hold = !mine_asked && loaded && IdOf(loaded) == id && QuakeOf(id, far_one) >= 0 && HappensFollowed(s);
        if (hold) QuakeSeen(s, q, id, far_one, fore != 0, false, true);
    });
    if (hold) return 0;
    const uint8_t began = original(q, asked, fore);
    if (began) {
        if (mine_asked) InterlockedExchange(&s.asked_ok, 1);
        Guarded(&s.dead, "world events", [&] {
            const BYTE* const what = Rd<const BYTE*>(q, 0x48);
            QuakeSeen(s, q, what ? IdOf(what) : id, far_one, fore != 0, mine_asked, false);
        });
    }
    return began;
}
inline void QuakeSets(Happens& s, BYTE* q, const Id* asked, uint8_t fore, bool far_one) {
    const auto original = reinterpret_cast<void (*)(BYTE*, const Id*, uint8_t)>((far_one ? g_happens.far_setup : g_happens.near_setup).call_original);
    BYTE* range = nullptr;
    float kept[2] = {};
    if (g_happens.on && !g_echo.off && !s.dead && s.asking == GetCurrentThreadId() && s.strength > 0)
        Guarded(&s.dead, "world events", [&] {
            BYTE* const r = Rd<BYTE*>(q, 0x48) + (!far_one && fore ? 0x58 : 0x30);
            const float from = Rd<float>(r, 0), to = Rd<float>(r, 4);
            if (!(s.strength >= from - 0.001f && s.strength <= to + 0.001f)) return void(InterlockedIncrement(&s.n.strength_odd));
            const float both[2] = {s.strength, s.strength};
            kept[0] = from, kept[1] = to;
            memcpy(r, both, 8), range = r;
            InterlockedIncrement(&s.n.strength_put);
        });
    __try {
        original(q, asked, fore);
    } __finally {
        if (range) memcpy(range, kept, 8);
    }
}
inline Level* LevelOf(Level* list, const Id& id) {
    Level* free = nullptr;
    for (int i = 0; i < kLevels; ++i) {
        if (list[i].at && list[i].id == id) return &list[i];
        if (!list[i].at && !free) free = &list[i];
    }
    if (free) *free = {}, free->id = id;
    return free;
}
inline bool PlanOf(Happens& s, BYTE kind, const Id& id, Happening* out) {
    bool found = false;
    AcquireSRWLockShared(&s.lock);
    for (int i = 0; i < s.plans && !found; ++i)
        if (s.plan[i].kind == kind && s.plan[i].id == id) *out = s.plan[i], found = true;
    ReleaseSRWLockShared(&s.lock);
    return found;
}
inline void LevelSeen(Happens& s, Level* list, const Level& now) {
    AcquireSRWLockExclusive(&s.lock);
    if (Level* const l = LevelOf(list, now.id)) *l = now;
    else InterlockedIncrement(&s.n.lost);
    ReleaseSRWLockExclusive(&s.lock);
}
inline double SecondsOf(LONG64 t) { return static_cast<double>(t) / static_cast<double>(g_echo.freq); }
constexpr float kRiverOff = 1.5f;
struct RiverAt { BYTE stage; float up, down; };
inline RiverAt RiverBy(const Happening& h, float length, LONG64 now) {
    RiverAt r = {static_cast<BYTE>(h.number), h.value, h.lasts};
    const float since = static_cast<float>(SecondsOf(now - h.at));
    if (since > 0 && r.stage == 1) r.up += since;
    if (since > 0 && r.stage == 3) r.down += since;
    if (r.stage == 2 || (r.stage == 1 && r.up >= length)) r = {2, length, 0};
    if (r.stage == 0 || (r.stage == 3 && r.down >= length)) r = {0, 0, 0};
    return r;
}
inline float RiverHeight(const RiverAt& r, float length) { return r.stage == 1 ? r.up : r.stage == 2 ? length : r.stage == 3 ? length - r.down : 0; }
inline uint8_t RiverAsked(Happens& s, BYTE* control) {
    const uint8_t own = reinterpret_cast<uint8_t (*)(BYTE*)>(g_happens.river.call_original)(control);
    if (!g_happens.on || g_echo.off || s.dead_rivers) return own;
    uint8_t given = own;
    Guarded(&s.dead_rivers, "rising rivers", [&] {
        const Id id = IdOf(control);
        if (None(id)) return;
        const BYTE *const m = Global(kWaterLevels), *const list = m ? Rd<const BYTE*>(m, 0x20) : nullptr;
        const int count = list ? Rd<int>(m, 0x18) : 0;
        const BYTE* mine = nullptr;
        for (int i = 0; i < count && i < 64 && !mine; ++i) {
            const BYTE *const e = list + static_cast<size_t>(i) * 0x28, *const what = e[0] ? Rd<const BYTE*>(e, 0x20) : nullptr;
            if (what && Rd<const BYTE*>(what, 0x30) == control) mine = e;
        }
        if (!mine) return;
        Happening his;
        const float length = Rd<float>(mine, 8);
        RiverAt here = {mine[1], Rd<float>(mine, 0x14), Rd<float>(mine, 0x18)};
        if (HappensFollowed(s) && PlanOf(s, kHappensRiver, id, &his)) {
            given = his.on;
            const RiverAt there = RiverBy(his, length, Now());
            if (length > 1 && length < 600 && fabsf(RiverHeight(there, length) - RiverHeight(here, length)) > kRiverOff) {
                BYTE* const e = const_cast<BYTE*>(mine);
                e[1] = there.stage, As<float>(e + 0x14) = there.up, As<float>(e + 0x18) = there.down, here = there;
                InterlockedIncrement(&s.n.river_set);
            }
        }
        if ((given != 0) != (own != 0)) InterlockedIncrement(&s.n.river_other);
        Level l = {};
        l.id = id, l.own = own != 0, l.given = given != 0, l.stage = here.stage, l.value = here.up, l.down = here.down, l.at = Now();
        LevelSeen(s, s.seen.river, l);
    });
    return given;
}
inline void StormSteps(Happens& s, BYTE* storm, void* message) {
    const auto original = reinterpret_cast<void (*)(BYTE*, void*)>(g_happens.storm.call_original);
    if (!g_happens.on || g_echo.off || s.dead_storms) return original(storm, message);
    Id id = {};
    bool set = false, fact = false;
    Guarded(&s.dead_storms, "sandstorms", [&] {
        const BYTE* const place = Rd<const BYTE*>(storm, 0x50);
        if (!place) return;
        id = IdOf(place), fact = Rd<const void*>(place, 0xF0) != nullptr;
        Happening his;
        if (fact || !HappensFollowed(s) || !PlanOf(s, kHappensStorm, id, &his) || his.on) return;
        const float fade = Rd<float>(place, 0x98), active = Rd<float>(place, 0x9C), cycle = Rd<float>(place, 0xA0), mine = Rd<float>(storm, 0x58);
        const double want = static_cast<double>(his.value) + static_cast<double>(Now() - his.at) / static_cast<double>(g_echo.freq);
        if (!(want >= -(active + fade) / 2 - 1.0 && want <= cycle - active / 2) || fabs(want - mine) < 0.5) return;
        const float to = static_cast<float>(want);
        memcpy(storm + 0x58, &to, 4), set = true;
    });
    original(storm, message);
    Guarded(&s.dead_storms, "sandstorms", [&] {
        if (None(id)) return;
        ds2more::g_storm_place = Rd<const void*>(storm, 0x50), ds2more::g_storm_at = Now();
        Level l = {};
        l.id = id, l.value = Rd<float>(storm, 0x58), l.fact = fact, l.given = set, l.at = Now();
        if (!(fabsf(l.value) < 1e5f)) return;
        LevelSeen(s, s.seen.storm, l);
        if (set) InterlockedIncrement(reinterpret_cast<volatile LONG*>(&s.n.storms_set));
    });
}
inline void InfoLineHook(BYTE* feed, const BYTE* line, char how, const InfoWord* a0, const InfoWord* a1, const InfoWord* a2, const InfoWord* a3) {
    const auto original = reinterpret_cast<void (*)(BYTE*, const BYTE*, char, const InfoWord*, const InfoWord*, const InfoWord*, const InfoWord*)>(g_happens.line.call_original);
    Happens& s = *g_happens_now;
    bool hold = false;
    if (g_happens.on && !g_echo.off && !s.dead && s.asking != GetCurrentThreadId())
        Guarded(&s.dead, "world events", [&] {
            const uint32_t name = Rd<uint32_t>(line, 0x20);
            if (!WarningKnown(name)) return;
            FreshWarn w = {};
            w.name = name, w.held = hold = HappensFollowed(s), w.at = Now();
            const char* const words = a0 && a0->kind == 6 ? reinterpret_cast<const char*>(a0->text) : nullptr;
            if (a0 && (a0->kind == 1 || a0->kind == 2)) _snprintf_s(w.words, _TRUNCATE, a0->kind == 1 ? "%d" : "%u", static_cast<int>(a0->number));
            for (int i = 0; words && i < kWarnWords - 1 && static_cast<BYTE>(words[i]) >= 32; ++i) w.words[i] = words[i];
            AcquireSRWLockExclusive(&s.lock);
            if (s.warns < kFreshQuakes) s.warn[s.warns++] = w;
            ReleaseSRWLockExclusive(&s.lock);
        });
    if (!hold) original(feed, line, how, a0, a1, a2, a3);
}
inline uint8_t NearStartHook(BYTE* q, const Id* id, uint8_t fore) { return QuakeStarts(*g_happens_now, q, id, fore, false); }
inline uint8_t FarStartHook(BYTE* q, const Id* id, uint8_t fore) { return QuakeStarts(*g_happens_now, q, id, fore, true); }
inline void NearSetupHook(BYTE* q, const Id* id, uint8_t fore) { QuakeSets(*g_happens_now, q, id, fore, false); }
inline void FarSetupHook(BYTE* q, const Id* id, uint8_t fore) { QuakeSets(*g_happens_now, q, id, fore, true); }
inline uint8_t RiverHook(BYTE* control) { return RiverAsked(*g_happens_now, control); }
inline void StormHook(BYTE* storm, void* message) { StormSteps(*g_happens_now, storm, message); }

inline Happening* PlaceFor(Happens& s, BYTE kind, const Id& id) {
    Happening* free = nullptr;
    for (Happening& h : s.mine) {
        if (h.state && kind > kHappensFar && kind != kHappensWarn && h.kind == kind && h.id == id) return &h;
        if (!h.state && !free) free = &h;
    }
    if (!free) ++s.n.no_room;
    return free;
}
inline void TellQuake(Happens& s, const FreshQuake& f, const HappenIn& in, int number) {
    Happening* const h = PlaceFor(s, f.far_one ? kHappensFar : kHappensNear, f.id);
    if (!h) return;
    *h = {};
    h->at = f.at, h->id = f.id, memcpy(h->middle, f.middle, 24), h->strength = f.strength, h->lasts = f.lasts, h->radius = f.radius, h->area = in.area, h->number = static_cast<uint32_t>(number);
    h->kind = f.far_one ? kHappensFar : kHappensNear, h->on = f.fore;
    if (!GoodHappening(*h)) return void(*h = {});
    h->state = 2, ++s.n.told;
}
inline void LookAtFresh(Happens& s, const HappenIn& in) {
    FreshQuake list[kFreshQuakes];
    AcquireSRWLockExclusive(&s.lock);
    const int count = s.freshes;
    memcpy(static_cast<void*>(list), s.fresh, sizeof(list)), s.freshes = 0;
    ReleaseSRWLockExclusive(&s.lock);
    for (int i = 0; i < count; ++i) {
        const FreshQuake& f = list[i];
        const char* const kind = f.far_one ? "far" : "near";
        if (f.mine_asked) continue;
        if (f.held) {
            ++s.n.held;
            Event("world events: this PC's own %s earthquake %08X was held back (the host decides), %d so far", kind, Short(f.id), s.n.held);
        } else if (QuakeOf(f.id, f.far_one) < 0) {
            ++s.n.scripted;
            Event("world events: an earthquake %08X that is not the world's own (a mission, a route, a BT) began here: left alone, %d so far", Short(f.id), s.n.scripted);
        } else {
            const int number = ++(f.far_one ? s.n.own_far : s.n.own_near) + (f.far_one ? s.n.own_near : s.n.own_far);
            Event("world events: earthquake %d began here by itself: %s %08X, strength %.2f, %.0f s, %.0f m around %.0f %.0f", number, kind, Short(f.id), f.strength, f.lasts, f.radius, f.middle[0], f.middle[1]);
            if (in.tells) TellQuake(s, f, in, number);
        }
    }
}
inline void LookAtWarnings(Happens& s, const HappenIn& in) {
    FreshWarn list[kFreshQuakes];
    AcquireSRWLockExclusive(&s.lock);
    const int count = s.warns;
    memcpy(static_cast<void*>(list), s.warn, sizeof(list)), s.warns = 0;
    ReleaseSRWLockExclusive(&s.lock);
    for (int i = 0; i < count; ++i) {
        const FreshWarn& w = list[i];
        ++(w.held ? s.n.warn_held : s.n.warned);
        Event("world events: the warning %08X (%s) %s", w.name, w.words, w.held ? "of this PC's own world was kept back" : "was shown here");
        Happening* const h = w.held || !in.tells ? nullptr : PlaceFor(s, kHappensWarn, {});
        if (!h) continue;
        *h = {};
        h->at = w.at, h->id = {w.name, static_cast<uint64_t>(w.at) | 1}, memcpy(h->middle, w.words, sizeof(w.words)), h->area = in.area, h->kind = kHappensWarn;
        if (!GoodHappening(*h)) *h = {};
        else h->state = 2, ++s.n.warn_told;
    }
}
inline bool ShowWarningLine(Happens& s, uint32_t name, const char* words) {
    BYTE* const holder = Rd<BYTE*>(g_echo.base, kFeedHolder);
    BYTE* const feed = holder ? Rd<BYTE*>(holder, 0x10) : nullptr;
    const BYTE* const table = feed ? Rd<const BYTE*>(feed, 0x28) : nullptr;
    const int count = table ? Rd<int>(table, 0x20) : 0;
    const BYTE* const* const lines = table ? Rd<const BYTE* const*>(table, 0x28) : nullptr;
    for (int i = 0; lines && i < count && i < 4096; ++i) {
        if (!lines[i] || Rd<uint32_t>(lines[i], 0x20) != name) continue;
        InfoWord none = {0, 0, {}, g_echo.base + kNoText}, word = none;
        if (*words) word.kind = 6, Call<void>(kSetText, &word.text, words, static_cast<int>(strlen(words)));
        s.asking = GetCurrentThreadId();
        __try {
            Call<void>(kInfoLine, feed, lines[i], static_cast<char>(0), &word, &none, &none, &none);
        } __finally {
            s.asking = 0;
        }
        if (*words) Call<void>(kFreeText, &word.text);
        return true;
    }
    return false;
}
inline void PlayWarning(Happens& s, Happening& h, const HappenIn& in) {
    const double age = SecondsOf(in.now - h.at);
    if (in.still && age < 20) return;
    h.done = true;
    if (!in.follow || age > 20) return;
    for (const auto& o : s.old)
        if (o.id == h.id) return;
    s.old[s.olds++ % kOldQuakes] = {h.id, h.at};
    const bool shown = ShowWarningLine(s, static_cast<uint32_t>(h.id.lo), reinterpret_cast<const char*>(h.middle));
    ++(shown ? s.n.warn_shown : s.n.warn_unknown);
    Event("world events: the host's warning %08X %s, %.2f s after his", static_cast<uint32_t>(h.id.lo), shown ? "is shown here too" : "IS NOT KNOWN HERE", age);
}
constexpr uint32_t kSetDrawbridge = 0x13A1D70, kAskFact = 0x182510, kMissionFacts = 0x623EB20, kFactBase = 0x62473C8, kFactOwner = 0x33FC0A8;
struct Drawbridge {
    bool on, applied, own, want, refused;
    LONG64 saving, gone;
};
inline Drawbridge g_drawbridge = {};
inline bool ReadDrawbridge(bool* on) {
    const BYTE *const m = Rd<const BYTE*>(g_echo.base, kMissionFacts), *const base = Rd<const BYTE*>(g_echo.base, kFactBase);
    const BYTE* const* const list = m && base ? Rd<const BYTE* const*>(m, 0x98) : nullptr;
    for (int i = 0; list && i < Rd<int>(m, 0x90) && i < 4096; ++i)
        if (list[i] && Rd<int>(list[i], 0x28) == 0x4E) {
            const BYTE* const fact = Rd<const BYTE*>(list[i], 0x20);
            return fact && (*on = Call<uint8_t>(kAskFact, base, static_cast<const void*>(g_echo.base + kFactOwner), fact) != 0, true);
        }
    return false;
}
inline bool PutDrawbridge(bool on) { return Call<uint8_t>(kSetDrawbridge, nullptr, on, 1) != 0; }
inline void DrawbridgeBack(const char* why) {
    Drawbridge& d = g_drawbridge;
    if (d.applied && PutDrawbridge(d.own)) ++g_happens.n.options_back, Event("world events: Drawbridge's chiral network is as this player had it (%s): %s", d.own ? "on" : "off", why);
    d.applied = false;
}
inline void DrawbridgeSaves() {
    if (kSeat != 1 || !g_drawbridge.applied) return;
    GuardTry([&] { DrawbridgeBack("the game saves"); });
    g_drawbridge.saving = Now();
}
inline void DrawbridgeStep(Happens& s, const HappenIn& in) {
    Drawbridge& d = g_drawbridge;
    if (!d.on) return;
    if (g_echo.on_title) return void((d.applied = false, d.saving = d.gone = 0));
    if (!in.world || g_leave.phase != LeavePhase::Idle) {
        if (g_leave.phase != LeavePhase::Idle && g_leave.phase != LeavePhase::Gone) DrawbridgeBack("he leaves");
        return;
    }
    bool now = false;
    if (in.tells && ReadDrawbridge(&now)) {
        Happening* const h = PlaceFor(s, kHappensOption, kDrawbridge);
        if (h && (h->state != 2 || (h->on != 0) != now)) {
            *h = {};
            h->at = in.now, h->id = kDrawbridge, h->area = in.area, h->kind = kHappensOption, h->on = now, h->state = 2;
            Event("world events: Drawbridge's chiral network is %s here, and so for everyone", now ? "on" : "off");
        }
    }
    if (kSeat != 1) return;
    const Happening* his = nullptr;
    if (in.guest)
        for (const Happening& h : s.his)
            if (h.state == 2 && h.kind == kHappensOption && h.id == kDrawbridge) his = &h;
    if (!his) {
        if (!d.applied) return;
        if (!d.gone) d.gone = in.now;
        if (in.now - d.gone > 3 * g_echo.freq && !ds2more::g_story_visits) DrawbridgeBack("the other player is gone"), d.gone = 0;
        return;
    }
    d.gone = 0;
    if (d.saving && (SaveJobRuns() || in.now - d.saving < g_echo.freq)) return;
    d.saving = 0;
    if (!ReadDrawbridge(&now)) return;
    const bool want = his->on != 0;
    if (!d.applied) {
        if (now == want) return void(d.own = now);
        d.own = now;
    } else if (now != d.want) {
        d.own = now;
        ShowWarning("The host decides about Drawbridge's chiral network.");
    }
    if (now == want) return void(d.want = want);
    if (!PutDrawbridge(want)) return void((s.n.options_refused += !d.refused, d.refused = true));
    d.applied = true, d.want = want, ++s.n.options_put;
    Event("world events: Drawbridge's chiral network is %s, as at the host's", want ? "on" : "off");
}
constexpr uint32_t kReadNumber = 0x1D7A20, kPutNumber = 0x64CE40;
constexpr uint32_t kNumberVtable = 0x33FB888, kNumberTells = 0x228EC30;
struct StormDice {
    bool on;
    int put, told;
};
inline StormDice g_storm_dice = {};
inline const void* StormFact() {
    alignas(16) static BYTE fact[0x30];
    As<const BYTE*>(fact) = g_echo.base + kNumberVtable, As<Id>(fact + 0x10) = kStormDice, fact[0x20] = fact[0x22] = 1, As<int>(fact + 0x28) = -1;
    return fact;
}
inline void StormDiceStep(Happens& s, const HappenIn& in) {
    StormDice& d = g_storm_dice;
    BYTE* const facts = Rd<BYTE*>(g_echo.base, kFactBase);
    if (!d.on || g_echo.on_title || !in.world || !facts) return;
    const void* const owner = g_echo.base + kFactOwner;
    const int mine = Call<int>(kReadNumber, facts, owner, StormFact());
    if (mine < -1 || mine > 3) return;
    if (in.tells) {
        Happening* const h = PlaceFor(s, kHappensOption, kStormDice);
        const uint32_t say = static_cast<uint32_t>(mine + 1);
        if (h && (h->state != 2 || h->number != say)) {
            *h = {};
            h->at = in.now, h->id = kStormDice, h->area = in.area, h->kind = kHappensOption, h->number = say, h->state = 2, ++d.told;
            Event("world events: this evening's sandstorm here, and so for everyone: %d (-1 none)", mine);
        }
    }
    if (kSeat != 1 || !in.guest || g_leave.phase != LeavePhase::Idle) return;
    for (const Happening& h : s.his) {
        if (h.state != 2 || h.kind != kHappensOption || !(h.id == kStormDice)) continue;
        const int his = static_cast<int>(h.number) - 1;
        if (his == mine) return;
        Call<void>(kPutNumber, facts, owner, StormFact(), his), ++d.put;
        return Event("world events: this evening's sandstorm is the host's: %d (here it was %d)", his, mine);
    }
}
inline void TellLevels(Happens& s, const HappenIn& in, Levels& seen) {
    bool there[kHappens] = {};
    for (int k = 0; k < kLevels * 2; ++k) {
        const bool river = k < kLevels;
        const Level& l = river ? seen.river[k] : seen.storm[k - kLevels];
        if (!l.at) continue;
        Happening* const h = PlaceFor(s, river ? kHappensRiver : kHappensStorm, l.id);
        if (!h) continue;
        there[h - s.mine] = true;
        const BYTE on = river ? l.own : l.fact;
        const bool fresh = h->state != 2;
        const double since = SecondsOf(l.at - h->at);
        const double off = river ? fmax(fabs(static_cast<double>(h->value) + (h->number == 1 ? since : 0) - static_cast<double>(l.value)), fabs(static_cast<double>(h->lasts) + (h->number == 3 ? since : 0) - static_cast<double>(l.down)))
                                 : static_cast<double>(h->value) + since - static_cast<double>(l.value);
        if (!fresh && h->on == on && h->area == in.area && (river ? h->number == l.stage && off < 0.5 : fabs(off) < 0.5 && in.now - h->at < 10 * g_echo.freq)) continue;
        if (river && !fresh && h->on != on) ++s.n.rivers_turned;
        if (river && (fresh || h->on != on)) Event("world events: river %08X %s here", Short(l.id), on ? "rises" : fresh ? "is low" : "falls");
        if (!river && fresh) Event("world events: sandstorm %08X is there, its time %.0f s, %s", Short(l.id), l.value, on ? "it follows the time of day or a script" : "a plain cycle");
        if (fresh) ++(river ? s.n.rivers_told : s.n.storms_told);
        *h = {};
        h->at = l.at, h->id = l.id, h->value = l.value, h->lasts = river ? l.down : 0, h->number = river ? l.stage : 0u, h->area = in.area, h->kind = river ? kHappensRiver : kHappensStorm, h->on = on;
        h->state = 2;
    }
    for (int i = 0; i < kHappens; ++i) {
        Happening& h = s.mine[i];
        if (!h.state) continue;
        const bool gone = h.kind == kHappensOption ? false : h.kind == kHappensWarn ? in.now - h.at > 25 * g_echo.freq : h.kind > kHappensFar ? !there[i] : in.now - h.at > static_cast<LONG64>((h.lasts + 10) * static_cast<float>(g_echo.freq));
        if (gone) h = {}, ++s.n.forgotten;
    }
}
inline void PlanLevels(Happens& s, const HappenIn& in, const Levels& seen) {
    Happening plan[kLevels * 2];
    int plans = 0;
    s.n.storms_only_his = s.n.storms_only_mine = s.n.storms_by_fact = 0;
    bool his_too[kLevels] = {};
    for (const Happening& h : s.his) {
        if (h.state != 2 || h.kind <= kHappensFar || h.kind >= kHappensWarn || h.area != in.area) continue;
        if (in.follow && (h.kind == kHappensRiver || !in.still) && plans < kLevels * 2) plan[plans++] = h;
        if (h.kind != kHappensStorm) continue;
        bool here = false;
        for (int i = 0; i < kLevels; ++i) {
            const Level& l = seen.storm[i];
            if (!l.at || !(l.id == h.id)) continue;
            here = his_too[i] = true;
            if (!l.fact || !in.follow || in.still) continue;
            ++s.n.storms_by_fact;
            const float apart = fabsf(static_cast<float>(static_cast<double>(h.value) + SecondsOf(l.at - h.at) - static_cast<double>(l.value)));
            if (apart > s.n.storm_apart) s.n.storm_apart = apart;
        }
        s.n.storms_only_his += !here;
    }
    for (int i = 0; i < kLevels; ++i) s.n.storms_only_mine += seen.storm[i].at && !his_too[i];
    AcquireSRWLockExclusive(&s.lock);
    memcpy(static_cast<void*>(s.plan), plan, sizeof(Happening) * static_cast<size_t>(plans)), s.plans = plans;
    ReleaseSRWLockExclusive(&s.lock);
}
inline bool FarIsLoaded(const BYTE* m, const Id& id) {
    const int count = Rd<int>(m, 0x3630);
    const BYTE* const list = Rd<const BYTE*>(m, 0x3638);
    for (int i = 0; list && i < count && i < 256; ++i) {
        const BYTE* const what = Rd<const BYTE*>(list, static_cast<size_t>(i) * 0x50 + 0x48);
        if (what && IdOf(what) == id) return true;
    }
    return false;
}
inline void PlayQuake(Happens& s, Happening& h, const HappenIn& in) {
    HappenCount& n = s.n;
    const bool his_far = h.kind == kHappensFar;
    const double age = SecondsOf(in.now - h.at);
    const auto skip = [&](int& count, const char* why) {
        ++count, h.done = true;
        Event("world events: the host's earthquake %u (%s %08X) was left out: %s", h.number, his_far ? "far" : "near", Short(h.id), why);
    };
    for (const auto& o : s.old)
        if (o.id == h.id && llabs(o.at - h.at) < g_echo.freq / 4) return void((++n.twice, h.done = true));
    if (!in.follow) return skip(n.apart, "this PC does not follow the host now (another area, a scene, a load, or the host is away)");
    if (age > kQuakeLate) return skip(n.late, "it had begun too long ago, and the game cannot start one part way");
    if (in.still) return;
    BYTE* const m = Global(kGimmicks);
    if (!m) return skip(n.no_manager, "the game has nothing to start it with");
    const QuakePair& pair = kQuakes[QuakeOf(h.id, his_far)];
    const BYTE* const loaded = Rd<const BYTE*>(m, 0x3628);
    const bool near_one = !None(pair.near_one) && loaded && IdOf(loaded) == pair.near_one;
    if (!near_one && !FarIsLoaded(m, pair.far_one)) return skip(n.not_loaded, "this PC has it not loaded");
    s.old[s.olds++ % kOldQuakes] = {h.id, h.at}, h.done = true;
    const Id id = near_one ? pair.near_one : pair.far_one;
    s.asked_ok = 0, s.strength = h.strength;
    s.asking = GetCurrentThreadId();
    __try {
        if (near_one) Call<void>(kQuakeStart, &id, h.on != 0 && !his_far);
        else Call<void>(kQuakeStartFar, &id);
    } __finally {
        s.asking = 0, s.strength = 0;
    }
    if (!s.asked_ok) return void((++n.refused_by_game, Event("world events: the host's earthquake %u (%08X) was asked for, and the game did not start it (one runs already)", h.number, Short(id))));
    ++(near_one ? n.started_near : n.started_far);
    if (age > n.latest) n.latest = static_cast<float>(age);
    Event("world events: the host's earthquake %u (his %s %08X) started here as %s %08X, strength %.2f, %.2f s after his", h.number, his_far ? "far" : "near", Short(h.id), near_one ? "near" : "far", Short(id), h.strength,
          age);
}
inline void HappenStep(Happens& s, const HappenIn& in) {
    s.in = in;
    if (in.follow != s.follows) {
        s.follows = in.follow;
        if (in.guest) Event("world events: %s", in.follow ? "this PC follows the host's earthquakes, rivers and sandstorms" : "this PC's world goes on by itself again");
    }
    InterlockedExchange64(&s.follow_until, in.follow ? Now() + g_echo.freq / 2 : 0);
    LookAtFresh(s, in), LookAtWarnings(s, in);
    static Levels seen;
    AcquireSRWLockExclusive(&s.lock);
    for (int k = 0; k < kLevels * 2; ++k) {
        Level& l = k < kLevels ? s.seen.river[k] : s.seen.storm[k - kLevels];
        if (l.at && in.still) l.at = in.now;
        else if (l.at && in.now - l.at > 2 * g_echo.freq) l = {};
    }
    seen = s.seen;
    ReleaseSRWLockExclusive(&s.lock);
    if (in.tells) TellLevels(s, in, seen);
    DrawbridgeStep(s, in);
    StormDiceStep(s, in);
    if (!in.guest) return;
    PlanLevels(s, in, seen);
    for (Happening& h : s.his)
        if (h.state == 2 && !h.done && h.kind <= kHappensFar) PlayQuake(s, h, in), s.n.heard += h.done;
        else if (h.state == 2 && !h.done && h.kind == kHappensWarn) PlayWarning(s, h, in);
}
inline HappenIn HappenInOf(const SkyIn& in, bool leaving) {
    HappenIn h = {};
    const uint32_t away = kWordScene | kWordMoving | kWordNoSteps, area = in.mine & 0xFFFF;
    h.guest = in.guest, h.world = in.world && !leaving, h.area = area, h.now = in.qpc;
    h.tells = in.tells && h.world && (in.mine & kWordHere) && !(in.mine & kWordMoving) && area != kNoArea;
    h.follow = in.two && in.guest && in.open && h.world && in.his_at && in.micro - in.his_at <= kWordFor && (in.his & kWordHere) && !(in.his & away) && (in.mine & kWordHere) && !(in.mine & away) &&
               area != kNoArea && area == (in.his & 0xFFFF) && !SkyOwnTime(area);
    h.still = ((in.mine | in.his) & kWordStands) != 0;
    return h;
}
inline void HappenStep(bool world) {
    if (!g_happens.on) return;
    const SkyIn line = SkyInNow(world && g_echo.sam_model);
    Guarded(&g_happens.dead, "world events", [&] { HappenStep(g_happens, HappenInOf(line, g_leave.phase != LeavePhase::Idle)); });
}

inline void LogHappensOf(const Happens& s, void (*log)(const char*, ...)) {
    const HappenCount& n = s.n;
    int rivers_up = 0, rivers = 0, storms = 0;
    for (const Level& l : s.seen.river) rivers += l.at != 0, rivers_up += l.at && l.given;
    for (const Level& l : s.seen.storm) storms += l.at != 0;
    log("world events%s%s: %s | earthquakes: began here by themselves near %d, far %d; not the world's own %d; own ones held back %d | told %d | from the host: dealt with %d, started near %d, far %d (longest on the way %.2f s), "
        "left out: too late %d, not following %d, not loaded %d, not started by the game %d, no manager %d; told twice %d | strength put %ld, odd %ld | refused %ld, no room %d, lost %ld",
        !s.on ? (s.no_room ? " OFF (ITS HOOKS COULD NOT BE PLACED)" : " OFF (BYTES DIFFER)") : "", s.dead ? " OFF AFTER A FAULT" : "",
        s.in.guest ? s.in.follow ? "this PC follows the host" : "this PC joined, and its world goes on by itself now" : s.in.tells ? "this PC decides by itself and tells" : "nothing is told now", n.own_near, n.own_far, n.scripted, n.held,
        n.told, n.heard, n.started_near, n.started_far, n.latest, n.late, n.apart, n.not_loaded, n.refused_by_game, n.no_manager, n.twice, n.strength_put, n.strength_odd, n.refused, n.no_room, n.lost);
    log("world levels: rivers%s here %d, of them rising or high %d; told %d, turned %d; answers of the host that were not this PC's own %ld | sandstorms%s here %d, told %d; set to the host's time %d; that follow the time of day on both "
        "%d (largest gap %.1f s), only at the host's %d, only here %d | wildfires follow the shared weather (the sky lines)",
        s.dead_rivers ? " OFF AFTER A FAULT" : "", rivers, rivers_up, n.rivers_told, n.rivers_turned, n.river_other, s.dead_storms ? " OFF AFTER A FAULT" : "", storms, n.storms_told, n.storms_set, n.storms_by_fact, n.storm_apart,
        n.storms_only_his, n.storms_only_mine);
    log("world warnings: shown here by themselves %d, told %d, kept back %d; the host's shown here %d, not known here %d", n.warned, n.warn_told, n.warn_held, n.warn_shown, n.warn_unknown);
    log("Drawbridge's network option%s: put to the host's %d, back %d, refused %d", g_drawbridge.on ? "" : " OFF", n.options_put, n.options_back, n.options_refused);
    log("the evening's sandstorm%s: told %d, put to the host's %d", g_storm_dice.on ? "" : " OFF", g_storm_dice.told, g_storm_dice.put);
}
inline void LogHappens() {
    if (g_log_now) LogHappensOf(g_happens, g_log_now);
}

inline void PrepareHappens(NearPage& page) {
    Happens& s = g_happens;
    BYTE* const b = g_echo.base;
    static const struct { uint32_t at; BYTE n, bytes[16]; } known[] = {
        {kNearStart, 16, {0x40, 0x53, 0x48, 0x83, 0xEC, 0x30, 0x45, 0x0F, 0xB6, 0xD0, 0x48, 0x8B, 0xD9, 0x4C, 0x8B, 0x81}},
        {kNearSetup, 16, {0x48, 0x89, 0x54, 0x24, 0x10, 0x53, 0x55, 0x56, 0x57, 0x41, 0x54, 0x41, 0x56, 0x41, 0x57, 0x48}},
        {0x1E25E53, 4, {0x48, 0x8B, 0x51, 0x48}},
        {0x1E25E80, 6, {0x8B, 0x42, 0x28, 0x89, 0x41, 0x38}},
        {0x1E25EBA, 10, {0xC5, 0xFA, 0x10, 0x42, 0x34, 0xC5, 0xFA, 0x5C, 0x52, 0x30}},
        {0x1E25ED1, 5, {0xC5, 0xFA, 0x11, 0x5D, 0x40}},
        {0x1E25F2E, 10, {0xC5, 0xFA, 0x10, 0x42, 0x5C, 0xC5, 0xFA, 0x5C, 0x5A, 0x58}},
        {kFarStart, 16, {0x40, 0x53, 0x48, 0x83, 0xEC, 0x30, 0xC5, 0xF8, 0x10, 0x02, 0x48, 0x8B, 0x01, 0x48, 0x8D, 0x54}},
        {kFarSetup, 14, {0x4C, 0x8B, 0x49, 0x48, 0x4C, 0x8B, 0xD1, 0xC7, 0x41, 0x3C, 0x00, 0x00, 0x00, 0x00}},
        {0x1E25BF3, 12, {0xC4, 0xC1, 0x7A, 0x10, 0x41, 0x34, 0xC4, 0xC1, 0x7A, 0x5C, 0x51, 0x30}},
        {kQuakeStart, 16, {0x48, 0x89, 0x5C, 0x24, 0x08, 0x48, 0x89, 0x6C, 0x24, 0x10, 0x48, 0x89, 0x74, 0x24, 0x18, 0x57}},
        {0x1EB0314, 3, {0x48, 0x8B, 0x3D}},
        {0x1EB035D, 7, {0x48, 0x8D, 0x8F, 0x90, 0x35, 0x00, 0x00}},
        {kQuakeStartFar, 16, {0x40, 0x56, 0x48, 0x83, 0xEC, 0x50, 0xC5, 0xF8, 0x10, 0x01, 0x48, 0x89, 0x6C, 0x24, 0x68, 0x48}},
        {0x1EA3C71, 7, {0x48, 0x63, 0x87, 0x30, 0x36, 0x00, 0x00}},
        {0x1EA3C7D, 7, {0x48, 0x8B, 0x9F, 0x38, 0x36, 0x00, 0x00}},
        {0x1EA3CE2, 4, {0x48, 0x83, 0xC3, 0x50}},
        {0x1E0F936, 7, {0x48, 0x8B, 0x91, 0x28, 0x36, 0x00, 0x00}},
        {kStormStep, 15, {0x48, 0x89, 0x5C, 0x24, 0x08, 0x57, 0x48, 0x83, 0xEC, 0x20, 0x48, 0x83, 0x79, 0x50, 0x00}},
        {0x1E79504, 8, {0xC5, 0x7A, 0x10, 0x8F, 0x9C, 0x00, 0x00, 0x00}},
        {0x1E79515, 8, {0xC5, 0x7A, 0x10, 0x97, 0xA0, 0x00, 0x00, 0x00}},
        {0x1E79522, 8, {0xC5, 0x7A, 0x10, 0x9F, 0x98, 0x00, 0x00, 0x00}},
        {kRiverAsks, 9, {0x40, 0x55, 0x48, 0x8B, 0xEC, 0x48, 0x83, 0xEC, 0x60}},
        {0x1F1CC10, 4, {0x48, 0x8B, 0x58, 0x20}},
        {0x1F1CC14, 4, {0x48, 0x63, 0x40, 0x18}},
        {0x1F1CC4D, 4, {0x48, 0x8B, 0x43, 0x20}},
        {0x1F1CC62, 4, {0x48, 0x8B, 0x48, 0x30}},
        {0x1F1CC6C, 3, {0xFF, 0x50, 0x20}},
        {kInfoLine, 16, {0x44, 0x88, 0x44, 0x24, 0x18, 0x48, 0x89, 0x4C, 0x24, 0x08, 0x55, 0x53, 0x56, 0x57, 0x41, 0x56}},
        {0x1632AD6, 4, {0x4C, 0x8B, 0x51, 0x28}},
        {0x1632ADC, 8, {0x49, 0x8B, 0x42, 0x28, 0x4D, 0x63, 0x52, 0x20}},
        {0x1632AF3, 3, {0x39, 0x5A, 0x20}},
        {0x14791BB, 6, {0x0F, 0xB6, 0x49, 0x08, 0xFF, 0xC9}},
        {0x147924E, 4, {0x48, 0x8B, 0x50, 0x10}},
    };
    const auto named = [&](uint32_t at) { return at + 4 + static_cast<uint32_t>(Rd<int32_t>(b, at)); };
    bool same = named(0x1EB0317) == kGimmicks && named(0x1F1CC02) == kWaterLevels && Rd<BYTE*>(b, 0x339C0D8) == b + kNearStart && Rd<BYTE*>(b, 0x339C0F8) == b + kNearSetup &&
                Rd<BYTE*>(b, 0x339BD90) == b + kFarStart && Rd<BYTE*>(b, 0x339BDB0) == b + kFarSetup;
    for (const auto& k : known) same = same && !memcmp(b + k.at, k.bytes, k.n);
    s.on = s.no_room = false;
    if (!same) return;
    static const BYTE option[] = {0x48, 0x89, 0x5C, 0x24, 0x18, 0x48, 0x89, 0x4C, 0x24, 0x08, 0x56, 0x48, 0x83, 0xEC, 0x20, 0x48, 0x8B, 0x0D}, fact[] = {0x41, 0x83, 0x78, 0x28, 0x4E}, quiet[] = {0x83, 0xFB, 0x01, 0x74, 0xCC};
    g_drawbridge.on = !memcmp(b + kSetDrawbridge, option, sizeof(option)) && named(kSetDrawbridge + 18) == kMissionFacts && !memcmp(b + 0x13A1DC3, fact, sizeof(fact)) && !memcmp(b + 0x13A1E05, quiet, sizeof(quiet)) &&
                      named(0x13A1DF8) == kFactBase && named(0x13A1DF1) == kFactOwner;
    static const BYTE number_in[] = {0x48, 0x89, 0x5C, 0x24, 0x08, 0x48, 0x89, 0x6C, 0x24, 0x10, 0x48, 0x89, 0x74, 0x24, 0x18, 0x57, 0x48, 0x83, 0xEC, 0x20, 0x48, 0x8D, 0x79, 0x08},
                      number_out[] = {0x48, 0x8B, 0xC4, 0x53, 0x55, 0x56, 0x57, 0x48, 0x83, 0xEC, 0x58, 0x48, 0x8D, 0x59, 0x08, 0x44, 0x89, 0x48, 0x08}, its_id[] = {0x8B, 0x4F, 0x28, 0x48, 0x8D, 0x57, 0x10};
    g_storm_dice.on = !memcmp(b + kReadNumber, number_in, sizeof(number_in)) && !memcmp(b + kPutNumber, number_out, sizeof(number_out)) && !memcmp(b + 0x64CE91, its_id, sizeof(its_id)) &&
                      Rd<BYTE*>(b, kNumberVtable + 0x60) == b + kNumberTells;
    const size_t used = page.used;
    s.on = s.near_start.Prepare(page, b + kNearStart, reinterpret_cast<const void*>(&NearStartHook), 10) && s.near_setup.Prepare(page, b + kNearSetup, reinterpret_cast<const void*>(&NearSetupHook), 9) &&
           s.far_start.Prepare(page, b + kFarStart, reinterpret_cast<const void*>(&FarStartHook), 10) && s.far_setup.Prepare(page, b + kFarSetup, reinterpret_cast<const void*>(&FarSetupHook), 7) &&
           s.storm.Prepare(page, b + kStormStep, reinterpret_cast<const void*>(&StormHook), 10) && s.river.Prepare(page, b + kRiverAsks, reinterpret_cast<const void*>(&RiverHook), 9) &&
           s.line.Prepare(page, b + kInfoLine, reinterpret_cast<const void*>(&InfoLineHook), 10);
    if (!s.on) s.no_room = true, page.used = used, s.near_start = s.near_setup = s.far_start = s.far_setup = s.storm = s.river = s.line = {};
}
inline void CloseHappens() {
    for (Detour* d : {&g_happens.line, &g_happens.river, &g_happens.storm, &g_happens.far_setup, &g_happens.far_start, &g_happens.near_setup, &g_happens.near_start})
        if (d->target) d->Disable();
}
inline void OpenHappens() {
    Happens& s = g_happens;
    if (!s.on || (s.near_start.Enable() && s.near_setup.Enable() && s.far_start.Enable() && s.far_setup.Enable() && s.storm.Enable() && s.river.Enable() && s.line.Enable())) return;
    CloseHappens(), s.on = false, s.no_room = true;
}

}
