#pragma once

#include <intrin.h>

namespace ds2coop {

constexpr uint32_t kCountPeople = 0x1E8CB80;
constexpr uint32_t kZonesOf = 0x1E0F190;
constexpr uint32_t kInsideZone = 0x246CCA0;
constexpr uint32_t kZonePlace = 0x24394F0;
constexpr uint32_t kTurnRound = 0xE0D60;
constexpr uint32_t kSomebodyHere = 0x12CE250;
constexpr uint32_t kAskedByUpdate = 0x12CEEF1;
constexpr uint32_t kBoxOfPlace = 0x12CDF20;
constexpr uint32_t kWorldBox = 0x20850E0;
constexpr uint32_t kBoxesMeet = 0x2085C60;
constexpr uint32_t kTerminal = 0x12E16F0;
constexpr uint32_t kSetFact = 0x148D40;
constexpr uint32_t kGetFact = 0x182510;
constexpr uint32_t kFacts = 0x62473C8;
constexpr uint32_t kEverybody = 0x33FC0A8;
constexpr uint32_t kZoneUpdate = 0x2D9830;
constexpr uint32_t kChargeNow = 0x1343360;
constexpr uint32_t kChargerUpdate = 0x1342C90;
constexpr uint32_t kChiralUpdate = 0x131E0B0;
constexpr uint32_t kSendLater = 0x130C60;
constexpr uint32_t kLinkRef = 0x2071F80;
constexpr uint32_t kUnlinkRef = 0x2072000;
constexpr uint32_t kSprayType = 0x4389140;
constexpr uint32_t kDetectorType = 0x437C370;
constexpr uint32_t kNotifyVtable = 0x31EC500;
constexpr uint32_t kLineVtable = 0x328A138;
constexpr uint32_t kInventoryVtable = 0x324AEA8, kParamVtable = 0x3245590, kChargerVtable = 0x3295030;
constexpr uint32_t kSprayOn = 0x1C705F2D, kSprayOff = 0x0A5CCAE8;
constexpr uint32_t kOdradekUpdate = 0x134FA60;
constexpr uint32_t kStartScan = 0x1E8BDF0;
constexpr uint32_t kWallPlayed = 0x201;
constexpr uint32_t kLetGo = 0x109D80;
constexpr uint32_t kSoundStop = 0x2696B40;
constexpr uint32_t kSoundPlay = 0x2696990;
constexpr uint32_t kAudio = 0xA1AE7A0, kListener = 0x623DEB0;
constexpr uint32_t kHearScan = 0x34620E8;
constexpr int kGateSize = 0x248;
constexpr int kWalls = 8;
constexpr int kMostZones = 64;
constexpr int kHeld = 8;
constexpr int kOdradekPart = 0x60, kOdradekRecipe = 0x40;
constexpr double kPlaceReach = 120;
constexpr double kSprayLook = 25, kLineReach = 40, kChest = 0.9;

#pragma warning(push)
#pragma warning(disable : 4324)
struct Box { alignas(32) BYTE b[0x60]; };
struct HimThere {
    double at[3];
    Box box;
    float turn[9];
};
struct Held { BYTE* what; BYTE* whose; LONG64 seen; };
struct HeldSet {
    volatile LONG lock = 0, count = 0;
    Held h[kHeld] = {};
};
struct Shadow {
    alignas(16) BYTE part[kOdradekPart];
    alignas(16) BYTE recipe[kOdradekRecipe];
    BYTE* of;
    LONG64 seen;
};
struct Wall {
    BYTE* gate;
    BYTE *curtain, *hum, *sound;
    LONG64 seen, made;
    bool in_near;
};
struct Places {
    Detour gate, detector, terminal, zone, charger, chiral, odradek, charge;
    SRWLOCK ride_lock = SRWLOCK_INIT;
    Id ride_from = {};
    LONG64 ride_charged = 0;
    volatile LONG ride_charges = 0;
    Wall walls[kWalls] = {};
    volatile LONG wall_lock = 0;
    bool walls_ok = false;
    Shadow shadow[kHeld] = {};
    volatile LONG shadow_lock = 0, odradek_dead = 0, odradek_on = 0, odradek_frames = 0;
    volatile LONG turn = 0;
    volatile bool there = false;
    HimThere him = {};
    LONG64 when = 0;
    BYTE* volatile body = nullptr;
    Id line_from = {};
    HeldSet sprays, bridges;
    volatile LONG gate_dead = 0, building_dead = 0, terminal_dead = 0, spray_dead = 0, line_dead = 0, chiral_dead = 0;
    volatile LONG step_dead = 0, back_dead = 0;
    volatile LONG counted = 0, scans = 0, inside = 0, refused = 0, noticed = 0, opened = 0, kept = 0;
    volatile LONG terminals = 0, terminals_alone = 0;
    volatile LONG wall_dead = 0, walls_player_only = 0, walls_out = 0, walls_middle = 0, walls_quiet = 0, walls_lift = 0, walls_full = 0, walls_failed = 0, walls_heard = 0, walls_let_go = 0;
    volatile LONG player_gates = 0, player_gates_in = 0, zones_unread = 0, blinks = 0;
    volatile LONG sprayed = 0, sprays_off = 0, lines = 0, bridged = 0, bridge_kept = 0;
};
inline Places g_places;
#pragma warning(pop)

inline bool HeldHas(HeldSet& s, const BYTE* what) {
    bool has = false;
    Grab(&s.lock);
    for (Held& h : s.h)
        if (h.what == what) h.seen = Clock(), has = true;
    Release(&s.lock);
    return has;
}
inline int HeldSame(const HeldSet& s, const BYTE* whose) {
    int n = 0;
    for (const Held& h : s.h) n += h.what && h.whose == whose;
    return n;
}
inline int HeldPut(HeldSet& s, BYTE* what, BYTE* whose) {
    int n = 0;
    Grab(&s.lock);
    Held* room = nullptr;
    for (Held& h : s.h)
        if (h.what == what || (!h.what && !room)) room = &h;
    if (room) {
        if (!room->what) InterlockedIncrement(&s.count);
        *room = {what, whose, Clock()}, n = HeldSame(s, whose);
    }
    Release(&s.lock);
    return n;
}
inline int HeldTake(HeldSet& s, const BYTE* what, const BYTE* whose) {
    Grab(&s.lock);
    for (Held& h : s.h)
        if (h.what == what) h = {}, InterlockedDecrement(&s.count);
    const int n = HeldSame(s, whose);
    Release(&s.lock);
    return n;
}
inline void HeldTidy(HeldSet& s, LONG64 before) {
    Grab(&s.lock);
    for (Held& h : s.h)
        if (h.what && h.seen < before) h = {}, InterlockedDecrement(&s.count);
    Release(&s.lock);
}

inline void TidyWalls(bool all) {
    Places& p = g_places;
    const LONG64 now = Clock(), stale = now - 2 * g_echo.freq;
    for (Wall& s : p.walls) {
        if (!s.gate) continue;
        Wall gone = {};
        Grab(&p.wall_lock);
        if (all || s.seen < stale) gone = s, s = {};
        else if (s.curtain && (s.curtain[kWallPlayed] || now - s.made > 20 * g_echo.freq)) gone.curtain = s.curtain, s.curtain = nullptr;
        Release(&p.wall_lock);
        BYTE* audio = Global(kAudio);
        if (gone.curtain) Call<void>(kLetGo, gone.curtain), InterlockedIncrement(&p.walls_let_go);
        if (audio && gone.hum) Call<void>(kSoundStop, audio, gone.hum);
        if (audio && gone.sound) Call<void>(kSoundStop, audio, gone.sound);
    }
}

inline void TidyShadows() {
    Places& p = g_places;
    for (Shadow& s : p.shadow) {
        if (!s.of) continue;
        BYTE* effect = nullptr;
        Grab(&p.shadow_lock);
        if (s.of && s.seen < Clock() - 2 * g_echo.freq) effect = Rd<BYTE*>(s.part, 0x50), memset(s.part + 0x50, 0, 8), s.of = nullptr;
        Release(&p.shadow_lock);
        if (effect) Call<void>(kLetGo, effect);
    }
}
inline void HeIsAt(const BYTE* place, const BYTE* body) {
    Places& p = g_places;
    const LONG64 old = Clock() - 30 * g_echo.freq;
    if (p.sprays.count) HeldTidy(p.sprays, old);
    if (p.bridges.count) HeldTidy(p.bridges, old);
    TidyShadows();
    TidyWalls(!place || !body);
    if (!place || !body) {
        p.there = false, p.body = nullptr, p.line_from = {};
        return;
    }
    p.body = const_cast<BYTE*>(body);
    HimThere now = {};
    alignas(32) BYTE at[0x40], local[0x20];
    memcpy(at, place, 0x40), memcpy(local, body + 0x170, 0x20), memcpy(now.at, place, 24), memcpy(now.turn, place + 0x18, 36);
    Call<void>(kWorldBox, static_cast<BYTE*>(now.box.b), static_cast<BYTE*>(at), static_cast<BYTE*>(local));
    InterlockedIncrement(&p.turn);
    p.him = now, p.when = Clock();
    InterlockedIncrement(&p.turn);
    p.there = true;
}
inline bool PairAtPlaces();
inline void PlacesGiveBack() {
    Places& p = g_places;
    p.there = false, p.body = nullptr, p.line_from = {};
    TidyWalls(true);
    TidyShadows();
    const LONG64 old = Clock() - 30 * g_echo.freq;
    if (p.sprays.count) HeldTidy(p.sprays, old);
    if (p.bridges.count) HeldTidy(p.bridges, old);
}
inline void PlacesStep(bool seen, const BYTE* spot, const BYTE* body) {
    Places& p = g_places;
    const bool near_enough = seen && (!g_two_pcs || PairAtPlaces());
    Guarded(&p.step_dead, "places notice him", [&] { HeIsAt(near_enough ? spot : nullptr, body); });
    if (p.step_dead) Guarded(&p.back_dead, "places, giving back", [&] { PlacesGiveBack(); });
}
inline bool WhereIsHe(HimThere& out) {
    const Places& p = g_places;
    if (!p.there || g_echo.off) return false;
    for (int i = 0; i < 10000; ++i) {
        const LONG turn = p.turn;
        MemoryBarrier();
        out = p.him;
        const LONG64 when = p.when;
        MemoryBarrier();
        if (!(turn & 1) && turn == p.turn) return static_cast<double>(Clock() - when) < 2.0 * static_cast<double>(g_echo.freq);
        YieldProcessor();
    }
    return false;
}
inline double Apart2(const double* a, const double* b) { return (a[0] - b[0]) * (a[0] - b[0]) + (a[1] - b[1]) * (a[1] - b[1]) + (a[2] - b[2]) * (a[2] - b[2]); }

inline Wall* WallAt(BYTE* gate, bool* was_in) {
    Places& p = g_places;
    const LONG64 now = Clock(), stale = now - 2 * g_echo.freq;
    Wall *w = nullptr, *room = nullptr, gone = {};
    Grab(&p.wall_lock);
    for (Wall& s : p.walls) {
        if (s.gate == gate) w = &s;
        else if (!s.gate) { if (!room || room->gate) room = &s; }
        else if (s.seen < stale && (!room || (room->gate && s.seen < room->seen))) room = &s;
    }
    if (w) *was_in = w->in_near && w->seen >= stale, w->seen = now;
    else if (room) gone = *room, *room = {gate, nullptr, nullptr, nullptr, now, now, false}, w = room, *was_in = false;
    Release(&p.wall_lock);
    BYTE* audio = Global(kAudio);
    if (gone.curtain) Call<void>(kLetGo, gone.curtain);
    if (audio && gone.hum) Call<void>(kSoundStop, audio, gone.hum);
    if (audio && gone.sound) Call<void>(kSoundStop, audio, gone.sound);
    return w;
}

inline void WallForHim(BYTE* gate, const BYTE* recipe, const HimThere& him, const double* middle, bool in_near, bool center) {
    Places& p = g_places;
    bool was_in = false;
    Wall* w = WallAt(gate, &was_in);
    if (!w) return void(InterlockedIncrement(&p.walls_full));
    w->in_near = in_near;
    if (!in_near || was_in) return;
    const BYTE* res = Rd<BYTE*>(gate, 0x30);
    BYTE* sensor = res ? Rd<BYTE*>(res, 0x38) : nullptr;
    if (Rd<BYTE>(recipe, 0x68)) return void(InterlockedIncrement(&p.walls_lift));
    if (!sensor || Rd<BYTE>(recipe, 0xC0) || Rd<BYTE>(gate, 0xA7) != 9) return void(InterlockedIncrement(&p.walls_quiet));
    if (center) return void(InterlockedIncrement(&p.walls_middle));
    double scan[3];
    memcpy(scan, gate + 0x220, 24);
    if (Apart2(him.at, middle) <= Apart2(scan, middle)) return void(InterlockedIncrement(&p.walls_out));
    alignas(16) BYTE copy[kGateSize];
    memcpy(copy, gate, kGateSize);
    const int none = 0, one = 1;
    copy[0x210] = 1;
    memcpy(copy + 0x180, &none, 4), memcpy(copy + 0x184, &none, 4), memcpy(copy + 0x160, &one, 4), memcpy(copy + 0x164, &none, 4);
    memcpy(copy + 0x168, him.at, 24);
    Wall last = {};
    Grab(&p.wall_lock);
    if (w->gate == gate) last = *w, w->curtain = w->hum = w->sound = nullptr;
    Release(&p.wall_lock);
    memcpy(copy + 0x218, &last.curtain, 8), memcpy(copy + 0x240, &last.hum, 8);
    const uint8_t made = Call<uint8_t>(kStartScan, static_cast<BYTE*>(copy), sensor);
    Grab(&p.wall_lock);
    const bool kept = w->gate == gate;
    if (kept) w->curtain = Rd<BYTE*>(copy, 0x218), w->hum = Rd<BYTE*>(copy, 0x240), w->made = Clock();
    Release(&p.wall_lock);
    BYTE* audio = Global(kAudio);
    if (!kept && Rd<BYTE*>(copy, 0x218)) Call<void>(kLetGo, Rd<BYTE*>(copy, 0x218));
    if (!kept && audio && Rd<BYTE*>(copy, 0x240)) Call<void>(kSoundStop, audio, Rd<BYTE*>(copy, 0x240));
    if (audio && last.sound) Call<void>(kSoundStop, audio, last.sound);
    if (!kept) return;
    if (!made) return void(InterlockedIncrement(&p.walls_failed));
    InterlockedIncrement(&p.scans);
    if (Rd<BYTE>(recipe, 0x6B)) InterlockedIncrement(&p.walls_player_only);
    BYTE* sound = Rd<BYTE*>(res, 0x48);
    const BYTE* camera = Global(kListener);
    if (!audio || !sound || !camera) return;
    const float dx = static_cast<float>(Rd<double>(camera, 0xA0) - scan[0]), dy = static_cast<float>(Rd<double>(camera, 0xA8) - scan[1]),
                dz = static_cast<float>(Rd<double>(camera, 0xB0) - scan[2]);
    const float carries = Rd<float>(g_echo.base, kHearScan);
    if (sqrtf(dy * dy + dx * dx + dz * dz) > (carries < kHearing ? carries : kHearing)) return;
    BYTE* s = w->sound = Call<BYTE*>(kSoundPlay, audio, static_cast<void*>(nullptr), sound, 0);
    if (!s) return;
    InterlockedIncrement(&p.walls_heard);
    auto start = [](BYTE* x) { reinterpret_cast<void (*)(BYTE*)>(Rd<void*>(Rd<BYTE*>(x, 0), 0x90))(x); };
    if (!audio[0x20]) start(s);
    start(s);
}
inline void TryWallForHim(BYTE* gate, const BYTE* recipe, const HimThere& him, const double* middle, bool in_near, bool center) {
    __try {
        WallForHim(gate, recipe, him, middle, in_near, center);
    } __except (FeatureFault(GetExceptionInformation(), &g_places.wall_dead, "his own scan wall")) {
    }
}

inline void CountHim(BYTE* gate) {
    const BYTE *recipe = Rd<BYTE*>(gate, 0x50), *e = Rd<BYTE*>(gate, 0x48), *state = Global(kGameState);
    HimThere him;
    if (!recipe || !e || !state || Rd<BYTE>(gate, 0x59) || (Rd<uint64_t>(state, 0x160) >> 10 & 1) || !WhereIsHe(him)) return;
    const bool only_player = Rd<BYTE>(recipe, 0x6B) != 0, walls = g_places.walls_ok && !g_places.wall_dead;
    if (only_player && !walls) return;
    if (only_player) InterlockedIncrement(&g_places.player_gates);
    double middle[3];
    memcpy(middle, e + 0xE8, 24);
    const double reach = Rd<float>(recipe, 0x20);
    if (!only_player && (!(fabs(him.at[0] - middle[0]) <= reach) || !(fabs(him.at[1] - middle[1]) <= reach))) return;
    if (void* fact = Rd<void*>(recipe, 0x60))
        if (Call<uint8_t>(kGetFact, Global(kFacts), g_echo.base + kEverybody, fact)) return void(InterlockedIncrement(&g_places.refused));
    struct { int count, room; BYTE** zone; } list;
    BYTE* zones[kMostZones];
    const int ids = Rd<int>(gate, 0x88);
    if (ids <= 0 || ids > kMostZones) return void(InterlockedIncrement(&g_places.zones_unread));
    list = {0, kMostZones, zones};
    if (!Call<int>(kZonesOf, gate, gate + 0x88, &list) || list.zone != zones || list.count > kMostZones) return void(InterlockedIncrement(&g_places.zones_unread));
    bool in_near = false, center = false;
    for (int i = 0; i < list.count; ++i) {
        BYTE* zone = zones[i];
        if (!zone || !Call<uint8_t>(kInsideZone, static_cast<const double*>(him.at), zone, static_cast<uint8_t>(1))) continue;
        const BYTE kind = Rd<BYTE>(zone, 0x148);
        in_near = in_near || kind == 1, center = center || (kind != 1 && kind != 2);
        if (only_player) continue;
        BYTE* z = gate + (kind == 1 ? 0x140 : kind == 2 ? 0x1A8 : 0xD8);
        if (z[0x62]) continue;
        const int before = Rd<int>(z, 0x20), last = Rd<int>(z, 0x24);
        const int porters = before + 1;
        memcpy(z + 0x20, &porters, 4);
        InterlockedIncrement(&g_places.counted);
        if (porters == 1 && !last && kind != 1 && kind != 2) InterlockedIncrement(&g_places.inside);
        if (kind == 1 && walls && before <= last && porters > last) memcpy(z + 0x24, &porters, 4);
        double nearest[3];
        memcpy(nearest, z + 0x28, 24);
        if (porters > 1 && Apart2(nearest, middle) <= Apart2(him.at, middle)) continue;
        memcpy(z + 0x28, him.at, 24);
        if (!zone[0x149]) continue;
        alignas(32) BYTE a[0x80], b[0x80];
        const BYTE* back = Call<BYTE*>(kTurnRound, Call<BYTE*>(kZonePlace, zone, static_cast<BYTE*>(a), 0), static_cast<BYTE*>(b));
        z[0x61] = Rd<float>(back, 0x1C) * him.at[0] + Rd<float>(back, 0x28) * him.at[1] + Rd<float>(back, 0x34) * him.at[2] + Rd<double>(back, 8) < 0;
    }
    if (only_player && (in_near || center)) InterlockedIncrement(&g_places.player_gates_in);
    if (walls) TryWallForHim(gate, recipe, him, middle, in_near, center);
}
inline void CountPeopleHook(BYTE* gate) {
    reinterpret_cast<void (*)(BYTE*)>(g_places.gate.call_original)(gate);
    if (!g_places.there || g_places.gate_dead || !gate) return;
    __try {
        CountHim(gate);
    } __except (FeatureFault(GetExceptionInformation(), &g_places.gate_dead, "gates count him")) {
    }
}

inline bool HeIsHere(BYTE* detector) {
    const BYTE *recipe = Rd<BYTE*>(detector, 0x30), *e = Rd<BYTE*>(detector, 0x48);
    HimThere him;
    if (!recipe || !e || !Rd<BYTE>(recipe, 0xC0) || !WhereIsHe(him)) return false;
    double middle[3];
    memcpy(middle, e + 0xE8, 24);
    if (!(Apart2(him.at, middle) < kPlaceReach * kPlaceReach)) return false;
    Box box = {}, cars = {};
    Call<void>(kBoxOfPlace, detector, static_cast<BYTE*>(box.b), static_cast<BYTE*>(cars.b));
    return Call<uint8_t>(kBoxesMeet, static_cast<BYTE*>(him.box.b), static_cast<BYTE*>(box.b)) != 0;
}
inline uint8_t SomebodyHereHook(BYTE* detector, float radius) {
    const bool moves = CameFrom(g_places.detector, _ReturnAddress()) == g_echo.base + kAskedByUpdate;
    uint8_t here = reinterpret_cast<uint8_t (*)(BYTE*, float)>(g_places.detector.call_original)(detector, radius);
    if (here || !moves || !g_places.there || g_places.building_dead || !detector) return here;
    __try {
        if (HeIsHere(detector)) {
            here = 1;
            InterlockedIncrement(Rd<BYTE>(detector, 0x111) ? &g_places.kept : &g_places.noticed);
        }
    } __except (FeatureFault(GetExceptionInformation(), &g_places.building_dead, "buildings notice him")) {
    }
    return here;
}

inline bool TerminalForHim(BYTE* t) {
    const BYTE *recipe = Rd<BYTE*>(t, 0x30);
    BYTE* e = Rd<BYTE*>(t, 0x48);
    HimThere him;
    InterlockedIncrement(Rd<void*>(t, 0x58) ? &g_places.terminals : &g_places.terminals_alone);
    if (!recipe || !e || !Rd<void*>(t, 0x58) || !WhereIsHe(him)) return false;
    double middle[3];
    memcpy(middle, e + 0xE8, 24);
    const double reach = Rd<float>(recipe, 0x38);
    if (!(Apart2(him.at, middle) < reach * reach)) return false;
    if (!t[0x78]) {
        Call<void>(kSetFact, Global(kFacts), e + 0x10, Rd<void*>(recipe, 0x20), static_cast<uint8_t>(1));
        t[0x78] = 1;
        InterlockedIncrement(&g_places.opened);
    }
    if (void* hidden = Rd<void*>(recipe, 0x30)) Call<void>(kShowEntity, e, static_cast<uint8_t>(Call<uint8_t>(kGetFact, Global(kFacts), g_echo.base + kEverybody, hidden) ^ 1));
    return true;
}
inline void TerminalHook(BYTE* t) {
    bool done = false;
    if (g_places.there && !g_places.terminal_dead && t) __try {
            done = TerminalForHim(t);
        } __except (FeatureFault(GetExceptionInformation(), &g_places.terminal_dead, "terminals notice him")) {
        }
    if (!done) reinterpret_cast<void (*)(BYTE*)>(g_places.terminal.call_original)(t);
}

inline void Notify(BYTE* e, uint32_t id, const BYTE* recipe) {
    alignas(16) BYTE m[0x40] = {};
    BYTE* const kind = g_echo.base + kNotifyVtable;
    memcpy(m, &kind, 8), memcpy(m + 0x10, &id, 4);
    if (recipe) memcpy(m + 0x18, recipe + 0x20, 4), memcpy(m + 0x20, recipe + 0x28, 4);
    Call<void>(kTell, e + 0x2D0, e + 0x2A8, static_cast<BYTE*>(m), 0);
}
inline void SprayForHim(BYTE* zone) {
    Places& p = g_places;
    BYTE* e = Rd<BYTE*>(zone, 0x48);
    if (!e) return;
    HimThere him;
    const bool here = WhereIsHe(him), held = p.sprays.count && HeldHas(p.sprays, zone);
    if (!held) {
        if (!here) return;
        double middle[3];
        memcpy(middle, e + 0xE8, 24);
        if (!(Apart2(him.at, middle) < kSprayLook * kSprayLook)) return;
    }
    BYTE *spray = static_cast<BYTE*>(FindComponent(e, kSprayType)), *shape = Rd<BYTE*>(zone, 0x50);
    BYTE* building = spray ? Rd<BYTE*>(spray, 0x48) : nullptr;
    if (!spray || !shape || !building) return void(held && HeldTake(p.sprays, zone, e));
    if (spray[0x70]) return void(held && HeldTake(p.sprays, zone, e));
    const double chest[3] = {him.at[0], him.at[1], him.at[2] + kChest};
    const bool in = here && Call<uint8_t>(kInsideZone, chest, shape, static_cast<uint8_t>(1));
    if (in && !held) {
        if (HeldPut(p.sprays, zone, e) == 1) Notify(building, kSprayOn, Rd<BYTE*>(spray, 0x30)), InterlockedIncrement(&p.sprayed);
    } else if (!in && held && !HeldTake(p.sprays, zone, e)) {
        Notify(building, kSprayOff, nullptr), InterlockedIncrement(&p.sprays_off);
    }
}
inline void ZoneHook(BYTE* zone, void* msg) {
    reinterpret_cast<void (*)(BYTE*, void*)>(g_places.zone.call_original)(zone, msg);
    if (!zone || g_places.spray_dead || (!g_places.there && !g_places.sprays.count)) return;
    __try {
        SprayForHim(zone);
    } __except (FeatureFault(GetExceptionInformation(), &g_places.spray_dead, "zones notice him")) {
    }
}

inline BYTE* ChargerSamUses(BYTE* sam) {
    BYTE* const b = g_echo.base;
    BYTE *bag = Rd<BYTE*>(sam, 0x56D0), *param = Rd<BYTE*>(sam, 0x56C8);
    if (!bag || !param || Rd<BYTE*>(bag, 0) != b + kInventoryVtable || Rd<BYTE*>(param, 0) != b + kParamVtable || !bag[0x16C51]) return nullptr;
    BYTE* c = Rd<BYTE*>(param, 0x13D8);
    const BYTE* recipe = c && Rd<BYTE*>(c, 0) == b + kChargerVtable ? Rd<BYTE*>(c, 0x30) : nullptr;
    const float charge = Rd<float>(bag, 0x16C58 + 8), most = Rd<float>(bag, 0x16C58 + 0xC);
    return recipe && most > 0 && charge / most < Rd<float>(recipe, 0x24) ? Rd<BYTE*>(c, 0x48) : nullptr;
}
inline void ChargeHook(BYTE* c, BYTE* battery, float seconds, BYTE* whose) {
    reinterpret_cast<void (*)(BYTE*, BYTE*, float, BYTE*)>(g_places.charge.call_original)(c, battery, seconds, whose);
    if (!whose || whose != g_items.my_ride || g_places.line_dead || !c || !battery) return;
    __try {
        const BYTE* recipe = Rd<BYTE*>(c, 0) == g_echo.base + kChargerVtable ? Rd<BYTE*>(c, 0x30) : nullptr;
        BYTE* const building = recipe ? Rd<BYTE*>(c, 0x48) : nullptr;
        const float charge = Rd<float>(battery, 8), most = Rd<float>(battery, 0xC);
        if (!building || !(most > 0) || !(charge / most < Rd<float>(recipe, 0x24))) return;
        const Id from = IdOf(building);
        AcquireSRWLockExclusive(&g_places.ride_lock);
        g_places.ride_from = from, g_places.ride_charged = Clock();
        ReleaseSRWLockExclusive(&g_places.ride_lock);
        InterlockedIncrement(&g_places.ride_charges);
    } __except (FeatureFault(GetExceptionInformation(), &g_places.line_dead, "charging lines to him")) {
    }
}
inline Id ChargerOfRide() {
    Id from = {};
    AcquireSRWLockExclusive(&g_places.ride_lock);
    if (g_items.my_ride && g_places.ride_charged && Clock() - g_places.ride_charged < g_echo.freq / 10) from = g_places.ride_from;
    ReleaseSRWLockExclusive(&g_places.ride_lock);
    return from;
}
inline BYTE* HisRideEntity() {
    for (Piece& q : g_items.piece)
        if (q.used && q.ride && q.shown && PieceAlive(q)) return q.entity;
    return nullptr;
}
inline void LineFor(const Id& building) { g_places.line_from = building; }
inline bool LineToHim(BYTE* e) {
    HimThere him;
    BYTE *const on = HisRideEntity(), *const to = on ? on : g_places.body;
    if (!to || !WhereIsHe(him)) return false;
    double middle[3];
    memcpy(middle, e + 0xE8, 24);
    if (!(Apart2(him.at, middle) < kLineReach * kLineReach)) return false;
    alignas(16) BYTE m[0x60] = {};
    BYTE *const kind = g_echo.base + kLineVtable, *from_ref = m + 0x18, *to_ref = m + 0x38, *a = e + 0x20, *z = to + 0x20;
    memcpy(m, &kind, 8), memcpy(from_ref, &a, 8), memcpy(from_ref + 0x18, &from_ref, 8), memcpy(to_ref, &z, 8), memcpy(to_ref + 0x18, &to_ref, 8);
    Call<void>(kLinkRef, from_ref), Call<void>(kLinkRef, to_ref);
    Call<void>(kSendLater, e, static_cast<BYTE*>(m), 1);
    Call<void>(kUnlinkRef, to_ref), Call<void>(kUnlinkRef, from_ref);
    InterlockedIncrement(&g_places.lines);
    return true;
}
inline void ChargerHook(BYTE* c, void* msg) {
    reinterpret_cast<void (*)(BYTE*, void*)>(g_places.charger.call_original)(c, msg);
    const Id from = g_places.line_from;
    if (None(from) || !c || g_places.line_dead) return;
    __try {
        BYTE* const building = Rd<BYTE*>(c, 0x48);
        if (building && IdOf(building) == from && LineToHim(building) && Rd<BYTE*>(c, 0) == g_echo.base + kChargerVtable)
            c[0x90] = 1, InterlockedIncrement(&g_places.blinks);
    } __except (FeatureFault(GetExceptionInformation(), &g_places.line_dead, "charging lines to him")) {
    }
}

inline bool OnBridge(BYTE* c) {
    BYTE* e = Rd<BYTE*>(c, 0x48);
    BYTE* box = e ? static_cast<BYTE*>(FindComponent(e, kDetectorType)) : nullptr;
    return box && HeIsHere(box);
}
inline void BridgeFact(BYTE* c, uint8_t on) {
    BYTE* e = Rd<BYTE*>(c, 0x48);
    while (e && (Rd<int64_t>(e, 0x320) >> 56) != 0x1F) e = Rd<BYTE*>(e, 0x80);
    const BYTE* recipe = Rd<BYTE*>(c, 0x30);
    void* fact = recipe ? Rd<void*>(recipe, 0x28) : nullptr;
    if (e && fact) Call<void>(kSetFact, Global(kFacts), e + 0x10, fact, on);
}
inline void AfterBridge(BYTE* c, bool he) {
    Places& p = g_places;
    const bool held = p.bridges.count && HeldHas(p.bridges, c);
    if (c[0x5C]) return void(held && HeldTake(p.bridges, c, c));
    if (he && !held) {
        if (HeldPut(p.bridges, c, c)) BridgeFact(c, 1), InterlockedIncrement(&p.bridged);
    } else if (!he && held) {
        HeldTake(p.bridges, c, c), BridgeFact(c, 0);
    }
}
inline void ChiralHook(BYTE* c, void* msg) {
    Places& p = g_places;
    bool he = false;
    if (c && !p.chiral_dead && p.there) __try {
            he = OnBridge(c);
            if (he && c[0x5C] && HeldPut(p.bridges, c, c)) c[0x5C] = 0, InterlockedIncrement(&p.bridge_kept);
        } __except (FeatureFault(GetExceptionInformation(), &p.chiral_dead, "chiral bridges notice him")) {
        }
    reinterpret_cast<void (*)(BYTE*, void*)>(p.chiral.call_original)(c, msg);
    if (!c || p.chiral_dead || (!he && !p.bridges.count)) return;
    __try {
        AfterBridge(c, he);
    } __except (FeatureFault(GetExceptionInformation(), &p.chiral_dead, "chiral bridges notice him")) {
    }
}

inline const BYTE* SamsPlayer() {
    BYTE* list = Global(kPlayerList);
    if (!list) return nullptr;
    const int n = Rd<int>(list, 0x38);
    BYTE** players = Rd<BYTE**>(list, 0x40);
    for (int i = 0; players && i < n && i < 8; ++i)
        if (players[i] && Rd<int>(players[i], 0x70) == 0) return players[i];
    return nullptr;
}
inline float Apart2f(const double* a, const BYTE* e) {
    const float x = static_cast<float>(a[0] - Rd<double>(e, 0xE8)), y = static_cast<float>(a[1] - Rd<double>(e, 0xF0)), z = static_cast<float>(a[2] - Rd<double>(e, 0xF8));
    return x * x + y * y + z * z;
}
inline Shadow* ShadowOf(const BYTE* c, bool make) {
    Places& p = g_places;
    bool mine = false;
    for (const Shadow& s : p.shadow) mine = mine || s.of == c;
    if (!mine && !make) return nullptr;
    Shadow* found = nullptr;
    Grab(&p.shadow_lock);
    for (Shadow& s : p.shadow)
        if (s.of == c) found = &s;
    for (Shadow& s : p.shadow)
        if (!found && make && !s.of) memset(static_cast<void*>(&s), 0, sizeof(s)), s.of = const_cast<BYTE*>(c), found = &s;
    if (found) found->seen = Clock();
    Release(&p.shadow_lock);
    return found;
}
inline void OdradekForHim(BYTE* c, void* msg) {
    Places& p = g_places;
    const BYTE *recipe = Rd<BYTE*>(c, 0x30), *e = Rd<BYTE*>(c, 0x48), *sam = SamsPlayer();
    if (!recipe || !e || !sam) return;
    HimThere him;
    const BYTE* sams = Rd<BYTE*>(c, 0x50);
    const float reach = Rd<float>(recipe, 0x30);
    const bool want = !c[0x58] && !(sams && sams[0x2AC]) && WhereIsHe(him) && reach * reach > Apart2f(him.at, e);
    Shadow* s = ShadowOf(c, want);
    if (!s) return;
    BYTE* const his = Rd<BYTE*>(s->part, 0x50);
    memcpy(s->part, c, kOdradekPart), memcpy(s->recipe, recipe, kOdradekRecipe);
    const BYTE* own = s->recipe;
    memcpy(s->part + 0x30, &own, 8), memcpy(s->part + 0x50, &his, 8);
    double at[3];
    memcpy(at, sam + 0x650, 24);
    const float stretch = want ? sqrtf(Apart2f(at, e)) * 1.01f + 1.0f : 0.0f;
    memcpy(s->recipe + 0x30, &stretch, 4);
    reinterpret_cast<void (*)(BYTE*, void*)>(p.odradek.call_original)(s->part, msg);
    const BYTE* now = Rd<BYTE*>(s->part, 0x50);
    if (now && !his) InterlockedIncrement(&p.odradek_on);
    if (now && now[0x2AC]) InterlockedIncrement(&p.odradek_frames);
    if (!want && !now) {
        Grab(&p.shadow_lock);
        s->of = nullptr;
        Release(&p.shadow_lock);
    }
}
inline void OdradekHook(BYTE* c, void* msg) {
    Places& p = g_places;
    reinterpret_cast<void (*)(BYTE*, void*)>(p.odradek.call_original)(c, msg);
    if (!c || p.odradek_dead) return;
    __try {
        OdradekForHim(c, msg);
    } __except (FeatureFault(GetExceptionInformation(), &p.odradek_dead, "building odradek effects notice him")) {
    }
}

inline void CheckWalls() {
    BYTE* b = g_echo.base;
    g_places.walls_ok = false;
    struct Known { uint32_t at; BYTE n, bytes[11]; };
    const Known known[] = {
        {kStartScan, 8, {0x48, 0x8B, 0xC4, 0x53, 0x56, 0x57, 0x48, 0x81}},
        {kLetGo, 8, {0x40, 0x53, 0x48, 0x83, 0xEC, 0x20, 0x48, 0x8B}},
        {kSoundStop, 8, {0x48, 0x89, 0x54, 0x24, 0x10, 0x56, 0x57, 0x48}},
        {kSoundPlay, 8, {0x48, 0x89, 0x5C, 0x24, 0x08, 0x48, 0x89, 0x6C}},
        {0x1E8BFBB, 7, {0x80, 0xBF, 0x10, 0x02, 0x00, 0x00, 0x00}},
        {0x1E8BFFE, 6, {0x8B, 0x87, 0x84, 0x01, 0x00, 0x00}},
        {0x1E8C015, 6, {0x39, 0x87, 0x80, 0x01, 0x00, 0x00}},
        {0x1E8C038, 6, {0x8B, 0x87, 0x64, 0x01, 0x00, 0x00}},
        {0x1E8C03E, 6, {0x39, 0x87, 0x60, 0x01, 0x00, 0x00}},
        {0x1E8C04E, 8, {0xC5, 0x78, 0x10, 0x9F, 0x68, 0x01, 0x00, 0x00}},
        {0x1E8C06A, 7, {0x48, 0x8B, 0x8F, 0x18, 0x02, 0x00, 0x00}},
        {0x1E8C784, 7, {0x48, 0x8B, 0x97, 0x40, 0x02, 0x00, 0x00}},
        {0x1E8B87B, 7, {0xC6, 0x86, 0xA7, 0x00, 0x00, 0x00, 0x09}},
        {0x1E8B97D, 8, {0x48, 0x8B, 0x46, 0x30, 0x48, 0x8B, 0x50, 0x38}},
        {0x1E8B995, 11, {0x48, 0x8B, 0x46, 0x50, 0x40, 0x38, 0xB8, 0xC0, 0x00, 0x00, 0x00}},
        {0x1E8BA7A, 4, {0x4C, 0x8B, 0x43, 0x48}},
        {0x1E8BAAC, 4, {0x40, 0x38, 0x79, 0x20}},
        {0x1E8BAB8, 6, {0xFF, 0x92, 0x90, 0x00, 0x00, 0x00}},
    };
    for (const Known& k : known)
        if (memcmp(b + k.at, k.bytes, k.n)) return;
    auto calls = [&](uint32_t at, uint32_t want) { return b[at] == 0xE8 && at + 5 + Rd<int32_t>(b, at + 1) == want; };
    auto loads = [&](uint32_t at, uint32_t want) { return b[at] == 0x48 && b[at + 1] == 0x8B && (b[at + 2] & 0xC7) == 0x05 && at + 7 + Rd<int32_t>(b, at + 3) == want; };
    const BYTE played[] = {0x40, 0x38, 0xB8, 0x01, 0x02, 0x00, 0x00};
    g_places.walls_ok = !memcmp(b + 0x1E8B5B7, played, sizeof(played)) && calls(0x1E8B9A9, kStartScan) && calls(0x1E8C078, kLetGo) && calls(0x1E8BA6A, kSoundStop) && calls(0x1E8BA8D, kSoundPlay) &&
                        loads(0x1E8BA60, kAudio) && loads(0x1E8BA81, kAudio) && loads(0x1E8BAA5, kAudio) && loads(0x1E8B9C0, kListener) &&
                        b[0x1E8BA46] == 0xC5 && 0x1E8BA4E + Rd<int32_t>(b, 0x1E8BA4A) == kHearScan;
}

inline bool PreparePlaces(NearPage& page) {
    const BYTE gate[] = {0x48, 0x8B, 0xC4, 0x55, 0x41, 0x55, 0x48, 0x8D, 0xA8, 0xB8, 0xFE, 0xFF, 0xFF, 0x48, 0x81, 0xEC};
    const BYTE detector[] = {0x4C, 0x8B, 0xDC, 0x53, 0x56, 0x41, 0x56, 0x48, 0x81, 0xEC, 0xC0, 0x01, 0x00, 0x00, 0xC4, 0xC1};
    const BYTE terminal[] = {0x40, 0x53, 0x48, 0x83, 0xEC, 0x20, 0x48, 0x8B, 0x51, 0x58, 0x48, 0x8B, 0xD9, 0x48, 0x85, 0xD2};
    BYTE* b = g_echo.base;
    if (memcmp(b + kCountPeople, gate, 16) || memcmp(b + kSomebodyHere, detector, 16) || memcmp(b + kTerminal, terminal, 16)) return false;
    if (b[kAskedByUpdate - 5] != 0xE8 || kAskedByUpdate + Rd<int32_t>(b, kAskedByUpdate - 4) != kSomebodyHere) return false;
    const BYTE zone[] = {0x48, 0x89, 0x5C, 0x24, 0x10, 0x57, 0x48, 0x81, 0xEC, 0xA0, 0x00, 0x00, 0x00, 0x48, 0x83, 0x79};
    const BYTE charger[] = {0x48, 0x8B, 0xC4, 0x53, 0x55, 0x56, 0x57, 0x41, 0x56, 0x41, 0x57, 0x48, 0x81, 0xEC, 0xB8, 0x00};
    const BYTE chiral[] = {0x48, 0x89, 0x5C, 0x24, 0x20, 0x55, 0x56, 0x41, 0x56, 0x48, 0x8D, 0x6C, 0x24, 0xB9, 0x48, 0x81};
    const BYTE send[] = {0x48, 0x89, 0x5C, 0x24, 0x10, 0x48, 0x89, 0x6C}, link[] = {0x40, 0x57, 0x48, 0x83, 0xEC, 0x20, 0x48, 0x8B};
    const BYTE odradek[] = {0x40, 0x53, 0x56, 0x57, 0x48, 0x83, 0xEC, 0x40, 0x48, 0x8B, 0x59, 0x48, 0x48, 0x8B, 0xF9, 0x4C};
    const BYTE charge[] = {0x48, 0x8B, 0xC4, 0x48, 0x89, 0x58, 0x10, 0x48, 0x89, 0x70, 0x18, 0x57, 0x48, 0x81, 0xEC, 0xD0};
    if (memcmp(b + kChargeNow, charge, 16) || b[0x1F74F25] != 0xE8 || 0x1F74F2A + Rd<int32_t>(b, 0x1F74F26) != kChargeNow) return false;
    if (memcmp(b + kZoneUpdate, zone, 16) || memcmp(b + kChargerUpdate, charger, 16) || memcmp(b + kChiralUpdate, chiral, 16) || memcmp(b + kSendLater, send, 8) ||
        memcmp(b + kLinkRef, link, 8) || memcmp(b + kUnlinkRef, link, 8) || memcmp(b + kOdradekUpdate, odradek, 16))
        return false;
    struct Known { uint32_t at; BYTE n, bytes[8]; };
    const Known known[] = {
        {0x131E452, 4, {0x41, 0x3A, 0x76, 0x5C}},
        {0x131E4A7, 4, {0x4D, 0x8B, 0x40, 0x28}},
        {0x13434E9, 6, {0x41, 0xB8, 0x01, 0x00, 0x00, 0x00}},
        {0x1343394, 5, {0xC5, 0x7A, 0x10, 0x40, 0x24}},
        {0x1343373, 5, {0xC5, 0xFA, 0x10, 0x62, 0x08}},
        {0x134337D, 5, {0xC5, 0xFA, 0x10, 0x7A, 0x0C}},
        {0xEA7ADD, 7, {0x48, 0x8D, 0x97, 0x58, 0x6C, 0x01, 0x00}},
        {0xEA7AC9, 7, {0x49, 0x8B, 0x8D, 0xD8, 0x13, 0x00, 0x00}},
        {0xEA7B23, 7, {0x44, 0x88, 0xBF, 0x51, 0x6C, 0x01, 0x00}},
        {0x1357300, 8, {0xC7, 0x44, 0x24, 0x30, 0x2D, 0x5F, 0x70, 0x1C}},
        {0x1357436, 8, {0xC7, 0x44, 0x24, 0x30, 0xE8, 0xCA, 0x5C, 0x0A}},
        {0x1306406, 5, {0x3D, 0x2D, 0x5F, 0x70, 0x1C}},
        {0x1306426, 5, {0x3D, 0xE8, 0xCA, 0x5C, 0x0A}},
        {0x134FB43, 4, {0x44, 0x39, 0x70, 0x70}},
        {0x134FBE4, 6, {0x48, 0x05, 0x50, 0x06, 0x00, 0x00}},
        {0x134FBB9, 5, {0xC5, 0xFA, 0x10, 0x40, 0x30}},
        {0x134FC7D, 4, {0x44, 0x38, 0x77, 0x58}},
        {0x134FCCE, 4, {0x48, 0x89, 0x5F, 0x50}},
        {0x134FD13, 7, {0x0F, 0xB6, 0x81, 0xAD, 0x02, 0x00, 0x00}},
        {0x134FD22, 7, {0xC6, 0x81, 0xAC, 0x02, 0x00, 0x00, 0x01}},
    };
    for (const Known& k : known)
        if (memcmp(b + k.at, k.bytes, k.n)) return false;
    auto points_to = [&](uint32_t at, uint32_t want) { return b[at + 1] == 0x8D && (b[at + 2] & 0xC7) == 0x05 && at + 7 + Rd<int32_t>(b, at + 3) == want; };
    if (!points_to(0x1343465, kLineVtable) || !points_to(0x13572E5, kNotifyVtable) || !points_to(0x1357442, kNotifyVtable)) return false;
    CheckWalls();
    return g_places.gate.Prepare(page, b + kCountPeople, reinterpret_cast<const void*>(&CountPeopleHook), 6) &&
           g_places.detector.Prepare(page, b + kSomebodyHere, reinterpret_cast<const void*>(&SomebodyHereHook), 5) &&
           g_places.terminal.Prepare(page, b + kTerminal, reinterpret_cast<const void*>(&TerminalHook), 6) &&
           g_places.zone.Prepare(page, b + kZoneUpdate, reinterpret_cast<const void*>(&ZoneHook), 5) &&
           g_places.charger.Prepare(page, b + kChargerUpdate, reinterpret_cast<const void*>(&ChargerHook), 5) &&
           g_places.charge.Prepare(page, b + kChargeNow, reinterpret_cast<const void*>(&ChargeHook), 7) &&
           g_places.chiral.Prepare(page, b + kChiralUpdate, reinterpret_cast<const void*>(&ChiralHook), 5) &&
           g_places.odradek.Prepare(page, b + kOdradekUpdate, reinterpret_cast<const void*>(&OdradekHook), 8);
}
inline bool OpenPlaces() {
    Places& p = g_places;
    return p.gate.Enable() && p.detector.Enable() && p.terminal.Enable() && p.zone.Enable() && p.charger.Enable() && p.chiral.Enable() && p.odradek.Enable() && p.charge.Enable();
}
inline void ClosePlaces() {
    Places& p = g_places;
    p.gate.Disable(), p.detector.Disable(), p.terminal.Disable(), p.zone.Disable(), p.charger.Disable(), p.chiral.Disable(), p.odradek.Disable(), p.charge.Disable();
}

}
