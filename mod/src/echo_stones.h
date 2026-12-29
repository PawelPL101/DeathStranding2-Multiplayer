#pragma once

namespace ds2coop {

constexpr uint32_t kSphereSearch = 0x2450A30;
constexpr uint32_t kStoneWake = 0x1E98780;
constexpr uint32_t kStoneBody = 0x1E9C1F0;
constexpr uint32_t kAddSpeed = 0x27BE200;
constexpr uint32_t kStoneDust = 0x1E99A50;
constexpr uint32_t kStoneKick = 0x1E99870, kStoneTouch = 0x1E9BAC6;
constexpr uint32_t kStoneVt = 0x33A3758, kStoneLitVt = 0x33A3F40;
constexpr uint32_t kNoise = 0x4F09F0;
constexpr uint32_t kStimuli = 0x623E010;
constexpr int kMostStones = 16;
constexpr int kPhysLayers = 128;
constexpr uint32_t kWalkerVt = 0x34185F8, kWalkerBodyVt = 0x34189F8;
constexpr double kStill = 0.05, kMoves = 0.15;
constexpr uint32_t kVehicleLayer = 0x53;
constexpr double kVehicleHit = 8;
constexpr double kStoneReach = 0.3;
constexpr double kShinRound = 0.06, kFootRound = 0.05, kToeTip = 0.07;
constexpr int kLegLayer25 = 0x25;
constexpr double kLegMost = 10;

struct StoneSeen {
    BYTE* comp;
    uint32_t id;
    uint8_t motion;
    uint8_t layer;
    bool wide;
    float speed[3], light;
    float lo[3], hi[3];
};
struct StoneFilter {
    const void* const* calls;
    uint32_t layer, group, zero, unused;
    const BYTE* base;
    const BYTE* system;
    int count, more;
    StoneSeen seen[kMostStones];
    int looses;
    StoneSeen loose[kMostStones];
    bool wide;
    int handed, moving, wide_more;
    int unread;
};
struct Stones {
    bool ready = false;
    volatile LONG dead = 0;
    const BYTE* measured = nullptr;
    bool measured_ok = false;
    int measure_wait = 0;
    uint32_t layer = 8;
    float radius = 0.3f, height = 1.8f, strength = 0;
    bool moving = false;
    double prev[3] = {}, speed[3] = {};
    LONG caught_up = 0;
    BYTE* touching[kMostStones] = {};
    int touchings = 0, kicks_shown = 0, sam_every = 0, children_shown = 0;
    const BYTE* child_named = nullptr;
    volatile LONG searches = 0, seen = 0, more = 0, touched = 0, fixed = 0, heavy = 0, busy = 0;
    volatile LONG woken = 0, kicks = 0, no_body = 0, noises = 0, cooling = 0, dust = 0, shoves = 0;
    volatile LONG sam_searches = 0, sam_seen = 0, sam_fresh = 0;
    LONG64 sam_last = 0;
    double sam_prev[2] = {};
    const BYTE* sam_was[kMostStones] = {};
    float sam_wait[kMostStones] = {};
    int sam_had = 0;
    volatile LONG loose_seen = 0, loose_pushed = 0, ride_searches = 0, ride_seen = 0, ride_pushed = 0, ride_kicks = 0;
    int loose_shown = 0;
    bool rolling = false;
    double ride_prev[3] = {}, ride_speed[3] = {};
    float k = 0, s = 0;
    LONG64 cost = 0, frames = 0;
    bool leg_moving = false;
    double leg_prev[2][3][3] = {};
    const BYTE* leg_touching[kMostStones] = {};
    int leg_touchings = 0;
    volatile LONG leg_pushes = 0;
    volatile float leg_fastest = 0, sam_fastest = 0;
    volatile LONG handed = 0, ride_handed = 0, wide_handed = 0, wide_moving = 0, wide_only = 0;
    volatile LONG unread = 0;
    volatile LONG his_at[kPhysLayers] = {}, his_wide[kPhysLayers] = {}, sam_at[kPhysLayers] = {}, sam_wide[kPhysLayers] = {}, sam_kicked[kPhysLayers] = {}, sam_moved[kPhysLayers] = {}, sam_marked[kPhysLayers] = {}, sam_pushed[kPhysLayers] = {};
    volatile LONG unproven = 0, proven = 0, pushed_on = 0;
    uint8_t layer_said[kPhysLayers] = {};
    int layers_said = 0;
    const BYTE* his_was[kMostStones] = {};
    int his_had = 0;
    bool sam_still[kMostStones] = {};
    const BYTE* ours[32] = {};
    LONG64 ours_at[32] = {};
    int ours_next = 0;
    uint8_t walker_kind = 0;
    uint32_t walker_word = 0, walker_given = 0;
    int walker_wait = 0, walker_tries = 0;
};
inline Stones g_stones;

template <class... A>
inline void InGame(uint32_t rva, A... a) {
    t_in_search = true;
    Call<void>(rva, a...);
    t_in_search = false;
}
template <class R, class... A>
inline R InGameGet(uint32_t rva, A... a) {
    t_in_search = true;
    const R r = Call<R>(rva, a...);
    t_in_search = false;
    return r;
}

inline void* StoneFilterEnd(StoneFilter* f, uint32_t) { return f; }
inline void StoneFilterClear(StoneFilter*) {}
inline uint8_t StoneFilterOn(const StoneFilter*) { return 1; }
inline const BYTE* BodyOf(const StoneFilter* f, uint32_t id) {
    const BYTE* table = Rd<const BYTE*>(Rd<const BYTE*>(f->system, 0x1A0), 0);
    const BYTE* b = table ? Rd<const BYTE*>(table, (id & 0x7FFFFF) * 8) : nullptr;
    return !b || (reinterpret_cast<uintptr_t>(b) & 1) || Rd<uint32_t>(b, 0x70) != id ? nullptr : b;
}
inline void ReadBody(const BYTE* b, StoneSeen* s) {
    s->motion = b[0x77];
    if (const BYTE* m = Rd<const BYTE*>(b, 0x48)) memcpy(s->speed, m, 12), s->light = Rd<float>(m, 0x58);
    memcpy(s->lo, b + 0x20, 12), memcpy(s->hi, b + 0x30, 12);
}
inline void LooseTaken(StoneFilter* f, const BYTE* inst, uint32_t id) {
    const BYTE* b = BodyOf(f, id);
    if (!b || b[0x77] != 2) return;
    BYTE* const owner = Rd<BYTE*>(inst, 0x48);
    if (!owner || IsRide(owner) || IsMyThrown(owner)) return;
    const BYTE* up = owner;
    for (int i = 0; up && i < 8; ++i, up = Rd<const BYTE*>(up, 0x80))
        if (up == g_echo.sam_entity || up == g_body.entity || ds2more::BodyOfAnother(up) || up == g_items.my_ride) return;
    for (int i = 0; i < f->looses; ++i)
        if (f->loose[i].id == id) return;
    if (f->looses >= kMostStones) return void(++f->more);
    StoneSeen& s = f->loose[f->looses++];
    memset(&s, 0, sizeof(s));
    s.comp = owner, s.id = id;
    ReadBody(b, &s);
}
inline const BYTE* ListenerKind(const BYTE* ear, bool* unread) {
    __try {
        return Rd<const BYTE*>(ear, 0);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        *unread = true;
    }
    return nullptr;
}
inline uint8_t StoneFilterTakes(const StoneFilter* fc, BYTE* const* hit) {
    StoneFilter* f = const_cast<StoneFilter*>(fc);
    const BYTE* inst = hit[0];
    const uint32_t id = reinterpret_cast<const uint32_t*>(hit)[2];
    ++f->handed;
    const BYTE* ear = inst ? Rd<const BYTE*>(inst, 0x40) : nullptr;
    if (!inst || (reinterpret_cast<uintptr_t>(ear) & 7)) return 0;
    if (ear && (reinterpret_cast<uintptr_t>(ear) < 0x10000 || reinterpret_cast<uintptr_t>(ear) >= 0x7FFFFFFF0000ull)) ear = nullptr;
    if (f->wide) {
        const BYTE* b = BodyOf(f, id);
        if (b && b[0x77] == 2) ++f->moving;
    }
    bool unread = false;
    const BYTE* kind = ear ? ListenerKind(ear, &unread) : nullptr;
    if (unread) return ++f->unread, 0;
    if (kind != f->base + kStoneVt && kind != f->base + kStoneLitVt) {
        if (!f->wide) LooseTaken(f, inst, id);
        return 0;
    }
    BYTE* comp = const_cast<BYTE*>(ear) - 0x120;
    for (int i = 0; i < f->count; ++i)
        if (f->seen[i].comp == comp) return 0;
    if (f->count >= kMostStones) return ++(f->wide ? f->wide_more : f->more), 0;
    StoneSeen& s = f->seen[f->count++];
    memset(&s, 0, sizeof(s));
    s.comp = comp, s.id = id, s.motion = 0xFF, s.layer = static_cast<uint8_t>(Rd<uint32_t>(inst, 0x50) & 0x7F), s.wide = f->wide;
    if (const BYTE* b = BodyOf(f, id)) ReadBody(b, &s);
    return 0;
}
inline void LayerNamed(const StoneSeen& s, uint32_t first_layer) {
    Stones& st = g_stones;
    if ((st.layer_said[s.layer] & 1) || st.layers_said >= 12) return;
    st.layer_said[s.layer] |= 1, ++st.layers_said;
    Event("stones: one lies in the physics' layer %02X, %s; the search on layer %02X (8 is the companion body of Sam's walker, 53 a vehicle) %s", static_cast<unsigned>(s.layer),
          s.motion == 0 ? "fixed" : s.motion == 1 ? "moved by the game" : s.motion == 2 ? "moving freely" : "its body not found", first_layer,
          s.wide ? "was NOT handed it, only the search on every layer was" : "was handed it too");
}
inline bool FindStones(const double* middle, double radius, StoneFilter& f, const double** origin, uint32_t layer = 0) {
    static const void* const calls[4] = {reinterpret_cast<const void*>(&StoneFilterEnd), reinterpret_cast<const void*>(&StoneFilterClear),
                                         reinterpret_cast<const void*>(&StoneFilterOn), reinterpret_cast<const void*>(&StoneFilterTakes)};
    BYTE* world = Global(kPhysics);
    const BYTE* system = world ? Rd<const BYTE*>(world, 0x2B0) : nullptr;
    for (int i = 0; i < 3; ++i)
        if (!(fabs(middle[i]) < 1e6)) return false;
    if (!system) return false;
    Stones& st = g_stones;
    const uint32_t first_layer = layer ? layer : st.layer;
    f.calls = calls, f.layer = first_layer, f.looses = 0, f.group = 0xFF, f.zero = 0, f.unused = 0, f.base = g_echo.base, f.system = system, f.count = 0, f.more = 0;
    f.wide = false, f.handed = 0, f.moving = 0, f.wide_more = 0, f.unread = 0;
    struct {
        uint32_t count, room;
        void* items;
    } out = {};
    InGame(kSphereSearch, world, middle, static_cast<float>(radius), static_cast<void*>(&f), static_cast<void*>(&out));
    const int first_handed = f.handed;
    f.layer = 0, f.wide = true, f.handed = 0;
    InGame(kSphereSearch, world, middle, static_cast<float>(radius), static_cast<void*>(&f), static_cast<void*>(&out));
    *origin = reinterpret_cast<const double*>(world + 0xF0);
    int only = 0;
    for (int i = 0; i < f.count; ++i) only += f.seen[i].wide, LayerNamed(f.seen[i], first_layer);
    InterlockedExchangeAdd(&st.more, f.wide_more > f.more ? f.wide_more : f.more);
    InterlockedExchangeAdd(layer ? &st.ride_handed : &st.handed, first_handed), InterlockedExchangeAdd(&st.wide_handed, f.handed), InterlockedExchangeAdd(&st.wide_moving, f.moving);
    InterlockedExchangeAdd(&st.wide_only, only), InterlockedExchangeAdd(&st.unread, f.unread);
    return true;
}
inline void CountByLayer(const StoneFilter& f, const BYTE** was, int* had, volatile LONG* at, volatile LONG* wide) {
    for (int i = 0; i < f.count; ++i) {
        const StoneSeen& s = f.seen[i];
        bool known = false;
        for (int j = 0; j < *had; ++j) known = known || was[j] == s.comp;
        if (known) continue;
        InterlockedIncrement(&at[s.layer]);
        if (s.wide) InterlockedIncrement(&wide[s.layer]);
    }
}
inline void NoteOurKick(const BYTE* comp) {
    Stones& st = g_stones;
    st.ours[st.ours_next] = comp, st.ours_at[st.ours_next] = Clock(), st.ours_next = (st.ours_next + 1) % 32;
}
inline bool OurKick(const BYTE* comp, LONG64 now) {
    const Stones& st = g_stones;
    for (int i = 0; i < 32; ++i)
        if (st.ours[i] == comp && now - st.ours_at[i] < g_echo.freq * 9 / 4) return true;
    return false;
}
inline bool Heavy(const BYTE* comp) {
    const BYTE* g = Rd<const BYTE*>(comp, 0x60);
    return g && g[0x60] >= 2 && g[0x60] <= 5;
}
inline void Noise(BYTE* comp) {
    const BYTE* g = Rd<const BYTE*>(comp, 0x60);
    const BYTE* a = g ? Rd<const BYTE*>(g, 0x58) : nullptr;
    const BYTE* b = a ? Rd<const BYTE*>(a, 0x20) : nullptr;
    const BYTE* c = b ? Rd<const BYTE*>(b, 0x78) : nullptr;
    const BYTE* d = c ? Rd<const BYTE*>(c, 0x28) : nullptr;
    const BYTE* place = d ? Rd<const BYTE*>(d, 0x70) : nullptr;
    const BYTE* noise = Rd<const BYTE*>(Rd<const BYTE*>(comp, 0x30), 0x30);
    BYTE* stimuli = Global(kStimuli);
    if (!noise || !place || !place[0x38] || !stimuli) return;
    const double* at = reinterpret_cast<const double*>(Rd<BYTE*>(comp, 0x48) + 0xE8);
    BYTE* made = InGameGet<BYTE*>(kNoise, stimuli + 0xB8, static_cast<void*>(nullptr), noise, at, static_cast<void*>(nullptr));
    if (made) memset(made + 0x98, 0, 8);
    InterlockedIncrement(&g_stones.noises);
}
inline void Kick(BYTE* comp, const double* his) {
    Stones& st = g_stones;
    const BYTE* inst = InGameGet<BYTE*>(kStoneBody, comp) ? Rd<const BYTE*>(comp, 0x128) : nullptr;
    if (inst && !inst[0x7B]) {
        const float t = Rd<float>(Rd<const BYTE*>(comp, 0x48), 0x228), k = Rd<float>(Rd<const BYTE*>(comp, 0x30), 0x38);
        const float s = !(t > 0) ? 0 : t < 1 ? t : 1;
        alignas(16) float v[4];
        for (int i = 0; i < 3; ++i) v[i] = s * static_cast<float>(his[i]) * k;
        const float hop = 0.2f * sqrtf(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
        v[2] += s * hop, v[3] = v[2];
        uint32_t id = Rd<uint32_t>(inst, 0x88);
        InGame(kAddSpeed, Rd<BYTE*>(Rd<const BYTE*>(inst, 0x58), 0x2B0) + 0x1C0, static_cast<const uint32_t*>(&id), static_cast<const float*>(v));
        st.k = k, st.s = s;
        InterlockedIncrement(&st.kicks);
        if (st.kicks_shown < 10)
            ++st.kicks_shown, Event("stones: he kicked one at %.1f m/s, it got %.2f %.2f %.2f m/s (scale %.2f, frame %.3f s)", sqrt(his[0] * his[0] + his[1] * his[1]), v[0], v[1], v[2], k, s);
    } else InterlockedIncrement(&st.no_body);
    const float wait = 2.0f;
    memcpy(comp + 0x224, &wait, 4);
    NoteOurKick(comp);
    Noise(comp);
}
inline void Dust(BYTE* comp) {
    const float was = Rd<float>(comp, 0x228);
    InGame(kStoneDust, comp);
    if (was == 0 && Rd<float>(comp, 0x228) == 1.0f) InterlockedIncrement(&g_stones.dust);
}
inline bool Shove(const StoneSeen& s, BYTE* speeds, const double* his, const double* to_him, double apart, double dt, bool vehicle = false) {
    Stones& st = g_stones;
    const double most = vehicle ? (s.light > 0 ? kVehicleHit : 0) : static_cast<double>(st.strength) * dt * s.light;
    if (!(most > 0)) return false;
    const double into = (his[0] - s.speed[0]) * to_him[0] + (his[1] - s.speed[1]) * to_him[1];
    if (vehicle && apart < -0.1) apart = -0.1;
    double dv = -into * 0.9 - (apart < 0 ? apart : 0) * 0.4 / dt;
    if (!(dv > 0)) return false;
    if (dv > most) dv = most;
    if (!vehicle && dv > 3) dv = 3;
    const float hop = vehicle ? static_cast<float>(dv * 0.15) : 0;
    alignas(16) float v[4] = {static_cast<float>(-to_him[0] * dv), static_cast<float>(-to_him[1] * dv), hop, hop};
    uint32_t id = s.id;
    InGame(kAddSpeed, speeds, static_cast<const uint32_t*>(&id), static_cast<const float*>(v));
    InterlockedIncrement(&st.shoves);
    return true;
}
inline bool MayPush(const StoneSeen& s) {
    Stones& st = g_stones;
    if (FindComponent(s.comp, kTypeCapsule)) return false;
    if (st.loose_shown < 12)
        ++st.loose_shown, Event("loose things: he meets a %llX, %.1f kg, %.2f m wide", static_cast<long long>(Rd<const BYTE*>(s.comp, 0) - g_echo.base),
                                s.light > 0 ? 1 / s.light : 0.0f, static_cast<double>(s.hi[0] - s.lo[0]));
    return true;
}

inline void LeftAlone(const StoneSeen& s) {
    Stones& st = g_stones;
    InterlockedIncrement(&st.unproven);
    if (st.layer_said[s.layer] & 2) return;
    st.layer_said[s.layer] |= 2;
    Event("stones: one at his feet in layer %02X gets no kick: only the search on every layer was handed it, and the game has not kicked a stone of that layer under Sam "
          "in this session. His legs push it where they meet it",
          static_cast<unsigned>(s.layer));
}
constexpr double kFootFastest = 20, kRideFastest = 60;
inline void StonesAt(const double* at, double dt, bool walks) {
    Stones& st = g_stones;
    const bool can = walks && dt > 0 && dt < 0.1;
    if (!can) return void((st.moving = false, st.touchings = 0));
    const double step[3] = {at[0] - st.prev[0], at[1] - st.prev[1], at[2] - st.prev[2]};
    const double far2 = step[0] * step[0] + step[1] * step[1] + step[2] * step[2];
    const bool caught_up = st.moving && far2 <= 1 && !(far2 <= kFootFastest * kFootFastest * dt * dt);
    if (caught_up) InterlockedIncrement(&st.caught_up);
    const bool jumped = !st.moving || !(far2 <= 1) || caught_up;
    memcpy(st.prev, at, 24);
    st.moving = true;
    const double k = dt / (dt + 0.05);
    for (int i = 0; i < 3; ++i) st.speed[i] = jumped ? 0 : st.speed[i] + (step[i] / dt - st.speed[i]) * k;
    const double* v = st.speed;
    if (!(v[0] * v[0] + v[1] * v[1] > 0.05 * 0.05)) return void(st.touchings = 0);
    const double r = st.radius, low = at[2] + r, high = at[2] + (st.height > 2 * r ? st.height - r : r), middle[3] = {at[0], at[1], at[2] + r};
    StoneFilter f;
    const double* origin = nullptr;
    if (!FindStones(middle, r + kStoneReach, f, &origin)) return void(st.touchings = 0);
    InterlockedIncrement(&st.searches);
    CountByLayer(f, st.his_was, &st.his_had, st.his_at, st.his_wide);
    for (int i = 0; i < f.count; ++i) st.his_was[i] = f.seen[i].comp;
    st.his_had = f.count;
    BYTE* const speeds = const_cast<BYTE*>(f.system) + 0x1C0;
    BYTE* now[kMostStones];
    int nows = 0;
    for (int i = 0; i < f.count; ++i) {
        StoneSeen& s = f.seen[i];
        InterlockedIncrement(&st.seen);
        if (s.motion == 0xFF || !Rd<BYTE*>(s.comp, 0x48)) continue;
        double lo[3], hi[3], c[3];
        for (int j = 0; j < 3; ++j) lo[j] = origin[j] + s.lo[j], hi[j] = origin[j] + s.hi[j], c[j] = (lo[j] + hi[j]) / 2;
        const double dx = lo[0] > at[0] ? lo[0] - at[0] : at[0] > hi[0] ? at[0] - hi[0] : 0, dy = lo[1] > at[1] ? lo[1] - at[1] : at[1] > hi[1] ? at[1] - hi[1] : 0,
                     dz = lo[2] > high ? lo[2] - high : low > hi[2] ? low - hi[2] : 0, apart = sqrt(dx * dx + dy * dy + dz * dz) - r;
        double to_him[2] = {at[0] - c[0], at[1] - c[1]};
        const double flat = sqrt(to_him[0] * to_him[0] + to_him[1] * to_him[1]);
        if (!(apart < 0.02) || !(flat > 1e-4) || !(v[0] * -to_him[0] + v[1] * -to_him[1] > 0)) continue;
        to_him[0] /= flat, to_him[1] /= flat;
        bool before = false;
        for (int j = 0; j < st.touchings; ++j) before = before || st.touching[j] == s.comp;
        if (nows < kMostStones) now[nows++] = s.comp;
        if (!before) InterlockedIncrement(&st.touched);
        if (s.motion == 0) {
            if (!before) InterlockedIncrement(&st.fixed);
            continue;
        }
        if (Rd<void*>(s.comp, 0x158)) {
            if (!before) InterlockedIncrement(&st.busy);
        } else if (Heavy(s.comp)) {
            if (!before) InterlockedIncrement(&st.heavy);
        } else if (s.wide && !st.sam_kicked[s.layer]) {
            if (!before) LeftAlone(s);
        } else {
            if (s.wide && !before) InterlockedIncrement(&st.proven);
            InGame(kStoneWake, s.comp), InterlockedIncrement(&st.woken);
            if (Rd<float>(s.comp, 0x224) == 0) Kick(s.comp, v);
            else if (!before) InterlockedIncrement(&st.cooling);
            Dust(s.comp);
        }
        if (s.motion == 2 && !s.wide) Shove(s, speeds, v, to_him, apart, dt);
    }
    memcpy(st.touching, now, nows * sizeof(BYTE*)), st.touchings = nows;
    for (int i = 0; i < f.looses; ++i) {
        const StoneSeen& s = f.loose[i];
        InterlockedIncrement(&st.loose_seen);
        double lo[3], hi[3];
        for (int j = 0; j < 3; ++j) lo[j] = origin[j] + s.lo[j], hi[j] = origin[j] + s.hi[j];
        const double dx = lo[0] > at[0] ? lo[0] - at[0] : at[0] > hi[0] ? at[0] - hi[0] : 0, dy = lo[1] > at[1] ? lo[1] - at[1] : at[1] > hi[1] ? at[1] - hi[1] : 0,
                     dz = lo[2] > high ? lo[2] - high : low > hi[2] ? low - hi[2] : 0, apart = sqrt(dx * dx + dy * dy + dz * dz) - r;
        double to_him[2] = {at[0] - (lo[0] + hi[0]) / 2, at[1] - (lo[1] + hi[1]) / 2};
        const double flat = sqrt(to_him[0] * to_him[0] + to_him[1] * to_him[1]);
        if (!(apart < 0.02) || !(flat > 1e-4) || !(v[0] * -to_him[0] + v[1] * -to_him[1] > 0)) continue;
        if (hi[2] < at[2] + 0.05 || !MayPush(s)) continue;
        to_him[0] /= flat, to_him[1] /= flat;
        if (Shove(s, speeds, v, to_him, apart, dt)) InterlockedIncrement(&st.loose_pushed);
    }
}
inline void LegsAt(double dt) {
    Stones& st = g_stones;
    const Feet& f = g_feet;
    if (!f.leg_known || !(dt > 0 && dt < 0.1) || StateShown() == kFloating) return void((st.leg_moving = false, st.leg_touchings = 0));
    double p[2][3][3], v[2][3][3], middle[3] = {}, fastest = 0;
    for (int s = 0; s < 2; ++s) {
        memcpy(p[s], f.leg_at[s][1], sizeof(p[s]));
        const double x = p[s][2][0] - p[s][1][0], y = p[s][2][1] - p[s][1][1], z = p[s][2][2] - p[s][1][2], len = sqrt(x * x + y * y + z * z);
        if (len > 1e-3) p[s][2][0] += x / len * kToeTip, p[s][2][1] += y / len * kToeTip;
    }
    const bool had = st.leg_moving;
    for (int s = 0; s < 2; ++s)
        for (int j = 0; j < 3; ++j) {
            double far2 = 0;
            for (int i = 0; i < 3; ++i) v[s][j][i] = (p[s][j][i] - st.leg_prev[s][j][i]) / dt, far2 += v[s][j][i] * v[s][j][i], middle[i] += p[s][j][i] / 6;
            if (!(far2 <= fastest * fastest)) fastest = sqrt(far2);
        }
    memcpy(st.leg_prev, p, sizeof(p)), st.leg_moving = true;
    if (!had || !(fastest > 0.05 && fastest <= kFootFastest)) return void(st.leg_touchings = 0);
    double reach = 0;
    for (int s = 0; s < 2; ++s)
        for (int j = 0; j < 3; ++j) {
            const double x = p[s][j][0] - middle[0], y = p[s][j][1] - middle[1], z = p[s][j][2] - middle[2], far1 = sqrt(x * x + y * y + z * z);
            if (far1 > reach) reach = far1;
        }
    StoneFilter q;
    const double* origin = nullptr;
    if (!(reach < 2) || !FindStones(middle, reach + kStoneReach, q, &origin)) return void(st.leg_touchings = 0);
    const BYTE* const table = Global(kLayerTable);
    const BYTE* now[kMostStones];
    int nows = 0;
    for (int n = 0; n < q.count; ++n) {
        const StoneSeen& s = q.seen[n];
        if (s.motion != 2 || !table || !Call<bool>(kLayersMeet, table, static_cast<int>(s.layer), kLegLayer25)) continue;
        double lo[3], hi[3], c[3], best = 0, way[3] = {};
        for (int i = 0; i < 3; ++i) lo[i] = origin[i] + s.lo[i], hi[i] = origin[i] + s.hi[i], c[i] = (lo[i] + hi[i]) / 2;
        for (int part = 0; part < 4; ++part) {
            const double *a = p[part & 1][part >> 1], *b = p[part & 1][(part >> 1) + 1], *va = v[part & 1][part >> 1], *vb = v[part & 1][(part >> 1) + 1];
            double along = 0, len2 = 0, d[3], far2 = 0;
            for (int i = 0; i < 3; ++i) along += (c[i] - a[i]) * (b[i] - a[i]), len2 += (b[i] - a[i]) * (b[i] - a[i]);
            const double t = !(len2 > 1e-8) || along < 0 ? 0 : along > len2 ? 1 : along / len2;
            for (int i = 0; i < 3; ++i) {
                const double at = a[i] + t * (b[i] - a[i]), on = at < lo[i] ? lo[i] : at > hi[i] ? hi[i] : at;
                d[i] = on - at, far2 += d[i] * d[i];
            }
            const double apart = sqrt(far2) - (part >> 1 ? kFootRound : kShinRound);
            if (!(far2 > 1e-8)) {
                far2 = 0;
                for (int i = 0; i < 3; ++i) d[i] = c[i] - (a[i] + t * (b[i] - a[i])), far2 += d[i] * d[i];
                if (!(far2 > 1e-8)) continue;
            }
            double out = sqrt(far2), into = 0;
            for (int i = 0; i < 3; ++i) d[i] /= out;
            if (d[2] < 0) {
                out = sqrt(d[0] * d[0] + d[1] * d[1]);
                if (out < 0.3) continue;
                d[0] /= out, d[1] /= out, d[2] = 0;
            }
            for (int i = 0; i < 3; ++i) into += (va[i] + t * (vb[i] - va[i]) - s.speed[i]) * d[i];
            if (into > 0.05 && apart < 0.02 + into * dt && into > best) best = into, memcpy(way, d, sizeof(way));
        }
        if (!(best > 0)) continue;
        if (best > kLegMost) best = kLegMost;
        bool before = false;
        for (int j = 0; j < st.leg_touchings; ++j) before = before || st.leg_touching[j] == s.comp;
        if (nows < kMostStones) now[nows++] = s.comp;
        if (!before) InterlockedIncrement(&st.pushed_on);
        alignas(16) float speed[4] = {static_cast<float>(way[0] * best), static_cast<float>(way[1] * best), static_cast<float>(way[2] * best), static_cast<float>(way[2] * best)};
        uint32_t id = s.id;
        InGame(kAddSpeed, const_cast<BYTE*>(q.system) + 0x1C0, static_cast<const uint32_t*>(&id), static_cast<const float*>(speed));
        InterlockedIncrement(&st.leg_pushes);
        if (best > st.leg_fastest) st.leg_fastest = static_cast<float>(best);
    }
    memcpy(st.leg_touching, now, nows * sizeof(now[0])), st.leg_touchings = nows;
}
inline void StonesAtRide(const Hull& h, double ground, double dt) {
    Stones& st = g_stones;
    const double at[3] = {(h.ends[0] + h.ends[2]) / 2, (h.ends[1] + h.ends[3]) / 2, ground};
    const double step[3] = {at[0] - st.ride_prev[0], at[1] - st.ride_prev[1], at[2] - st.ride_prev[2]};
    const double far2 = step[0] * step[0] + step[1] * step[1] + step[2] * step[2];
    const bool jumped = !st.rolling || !(far2 <= 9) || !(far2 <= kRideFastest * kRideFastest * dt * dt);
    memcpy(st.ride_prev, at, 24);
    st.rolling = dt > 0 && dt < 0.1;
    if (!st.rolling) return;
    const double k = dt / (dt + 0.05);
    for (int i = 0; i < 3; ++i) st.ride_speed[i] = jumped ? 0 : st.ride_speed[i] + (step[i] / dt - st.ride_speed[i]) * k;
    const double* v = st.ride_speed;
    if (!(v[0] * v[0] + v[1] * v[1] > 0.2 * 0.2)) return;
    const double x = h.ends[2] - h.ends[0], y = h.ends[3] - h.ends[1], reach = sqrt(x * x + y * y) / 2 + h.half, middle[3] = {at[0], at[1], ground + 0.5};
    StoneFilter f;
    const double* origin = nullptr;
    if (!FindStones(middle, reach + kStoneReach, f, &origin, kVehicleLayer)) return;
    InterlockedIncrement(&st.ride_searches);
    BYTE* const speeds = const_cast<BYTE*>(f.system) + 0x1C0;
    for (int i = 0; i < f.count + f.looses; ++i) {
        const bool stone = i < f.count;
        const StoneSeen& s = stone ? f.seen[i] : f.loose[i - f.count];
        InterlockedIncrement(&st.ride_seen);
        if (stone && s.wide) continue;
        if (s.motion == 0xFF || !s.motion || (stone && !Rd<BYTE*>(s.comp, 0x48))) continue;
        double lo[3], hi[3];
        for (int j = 0; j < 3; ++j) lo[j] = origin[j] + s.lo[j], hi[j] = origin[j] + s.hi[j];
        if (hi[2] < ground + 0.02 || lo[2] > ground + 1.2) continue;
        const double c[2] = {(lo[0] + hi[0]) / 2, (lo[1] + hi[1]) / 2}, wide = hi[0] - lo[0] < hi[1] - lo[1] ? hi[0] - lo[0] : hi[1] - lo[1];
        double on[2];
        NearestOn(h.ends, c, on);
        double to_him[2] = {on[0] - c[0], on[1] - c[1]};
        const double flat = sqrt(to_him[0] * to_him[0] + to_him[1] * to_him[1]), apart = flat - h.half - wide / 2;
        if (!(apart < 0.02) || !(flat > 1e-4) || !(v[0] * -to_him[0] + v[1] * -to_him[1] > 0)) continue;
        if (!stone && !MayPush(s)) continue;
        to_him[0] /= flat, to_him[1] /= flat;
        if (stone && !Rd<void*>(s.comp, 0x158) && !Heavy(s.comp)) {
            InGame(kStoneWake, s.comp);
            if (Rd<float>(s.comp, 0x224) == 0) Kick(s.comp, v), InterlockedIncrement(&st.ride_kicks);
            Dust(s.comp);
        }
        if (s.motion == 2 && Shove(s, speeds, v, to_him, apart, dt, true)) InterlockedIncrement(&st.ride_pushed);
    }
}
inline void NameChild(const BYTE* comp) {
    Stones& st = g_stones;
    ++st.children_shown;
    char parts[160] = {};
    int used = 0;
    long long kind = -1;
    __try {
        const BYTE* child = Rd<const BYTE*>(comp, 0x158) - 0x20;
        const BYTE* base = g_echo.base;
        kind = Rd<const BYTE*>(child, 0) - base;
        const int n = Rd<int32_t>(child, 0xB0);
        const BYTE* const* list = Rd<const BYTE* const*>(child, 0xA8);
        for (int i = 0; list && i < n && i < 8 && used < 140; ++i) {
            const int w = sprintf_s(parts + used, sizeof(parts) - used, " %llX", static_cast<long long>(Rd<const BYTE*>(list[i], 0) - base));
            if (w > 0) used += w;
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        Event("stones: what a hard touch of Sam made at a stone could not be read");
        return;
    }
    Event("stones: a hard touch of Sam made at a stone: vtable %llX, parts%s", kind, parts);
}
inline void LookAtWalker(const BYTE* capsule) {
    Stones& st = g_stones;
    if (!capsule) return;
    __try {
        st.walker_given = Rd<uint32_t>(capsule, 0x84);
        const BYTE* walker = Rd<const BYTE*>(capsule, 0x60);
        const BYTE* kind = walker ? Rd<const BYTE*>(walker, 0) : nullptr;
        st.walker_kind = !walker ? 5 : kind == g_echo.base + kWalkerVt ? 1 : kind == g_echo.base + kWalkerBodyVt ? 2 : 3;
        st.walker_word = st.walker_kind == 1 ? Rd<uint32_t>(walker, 0x50) : kind ? static_cast<uint32_t>(kind - g_echo.base) : 0;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        st.walker_kind = 4;
    }
}
inline void WalkerSays(char* to, size_t room) {
    const Stones& st = g_stones;
    const unsigned word = st.walker_word, given = st.walker_given;
    switch (st.walker_kind) {
        case 1: _snprintf_s(to, room, _TRUNCATE, "a PhysicsCharacterMoverProxy that asks on layer %02X (its word %08X; its capsule gave it %02X)", word & 0x7F, word, given); break;
        case 2: _snprintf_s(to, room, _TRUNCATE, "a PhysicsCharacterMoverRigidBody, which no stone takes for a walker (its capsule gave it layer %02X)", given); break;
        case 3: _snprintf_s(to, room, _TRUNCATE, "of a kind not known here (vtable %X; its capsule gave it layer %02X)", word, given); break;
        case 4: _snprintf_s(to, room, _TRUNCATE, "could not be read"); break;
        case 5: _snprintf_s(to, room, _TRUNCATE, "none at the moment (its capsule would give it layer %02X)", given); break;
        default: _snprintf_s(to, room, _TRUNCATE, "not looked at yet");
    }
}
inline bool WalkerMeets(BYTE* sam_entity, uint8_t layer) {
    Stones& st = g_stones;
    if (sam_entity) LookAtWalker(static_cast<const BYTE*>(FindComponent(sam_entity, kTypeCapsule)));
    const BYTE* const table = Global(kLayerTable);
    return st.walker_kind == 1 && table && Call<bool>(kLayersMeet, table, static_cast<int>(st.walker_word & 0x7F), static_cast<int>(layer));
}
inline void GameKicked(const StoneSeen& s, BYTE* sam_entity) {
    Stones& st = g_stones;
    const bool his = WalkerMeets(sam_entity, s.layer);
    if (his) InterlockedIncrement(&st.sam_fresh), InterlockedIncrement(&st.sam_kicked[s.layer]);
    else InterlockedIncrement(&st.sam_marked[s.layer]);
    const uint8_t said = his ? 4 : 16;
    if (st.layer_said[s.layer] & said) return;
    st.layer_said[s.layer] |= said;
    char walker[160], then[120];
    WalkerSays(walker, sizeof(walker));
    if (!his) {
        Event("stones: a stone in layer %02X at Sam's feet got the game's own kick mark, but his walker does not meet that layer: something else touched it (an object without an id does "
              "the same), and nothing follows from it | Sam's walker: %s",
              static_cast<unsigned>(s.layer), walker);
        return;
    }
    if (s.wide) _snprintf_s(then, _TRUNCATE, "From now on he wakes and kicks the stones of that layer at his own feet too");
    else _snprintf_s(then, _TRUNCATE, "He kicks those already: the search on layer %02X is handed them", st.layer);
    Event("stones: under Sam the game itself kicked one in layer %02X (its own 2 s mark, new on a stone at Sam's feet). %s | Sam's walker: %s", static_cast<unsigned>(s.layer), then,
          walker);
}
inline void StonesAtSam(const double* sam, const double* him, BYTE* sam_entity) {
    Stones& st = g_stones;
    if (g_items.my_ride) return void((st.sam_had = 0, st.sam_last = 0));
    if (!sam || ++st.sam_every < 8) return;
    st.sam_every = 0;
    const LONG64 now = Clock();
    const double since = st.sam_last ? static_cast<double>(now - st.sam_last) / static_cast<double>(g_echo.freq) : 0;
    st.sam_last = now;
    const double went[2] = {since > 0 ? sam[0] - st.sam_prev[0] : 0, since > 0 ? sam[1] - st.sam_prev[1] : 0};
    const bool walked = since > 0 && since < 0.5 && went[0] * went[0] + went[1] * went[1] > 0.09 * since * since;
    memcpy(st.sam_prev, sam, sizeof(st.sam_prev));
    const double x = sam[0] - him[0], y = sam[1] - him[1];
    if (!(x * x + y * y > 9)) return;
    const double middle[3] = {sam[0], sam[1], sam[2] + st.radius};
    StoneFilter f;
    const double* origin = nullptr;
    if (!FindStones(middle, st.radius + kStoneReach, f, &origin)) return;
    InterlockedIncrement(&st.sam_searches);
    const float fresh = 2.0f - static_cast<float>(since < 0.5 ? since : 0.5);
    const BYTE* was[kMostStones];
    float waits[kMostStones];
    bool stills[kMostStones];
    int had = 0;
    for (int i = 0; i < f.count; ++i) {
        InterlockedIncrement(&st.sam_seen);
        const StoneSeen& s = f.seen[i];
        const BYTE* const comp = s.comp;
        const float wait = Rd<float>(comp, 0x224);
        bool known = false, was_still = false;
        float waited = 0;
        for (int j = 0; j < st.sam_had; ++j)
            if (st.sam_was[j] == comp) known = true, waited = st.sam_wait[j] > waited ? st.sam_wait[j] : waited, was_still = was_still || st.sam_still[j];
        if (!known) {
            InterlockedIncrement(&st.sam_at[s.layer]);
            if (s.wide) InterlockedIncrement(&st.sam_wide[s.layer]);
        }
        const double speed = sqrt(static_cast<double>(s.speed[0]) * s.speed[0] + static_cast<double>(s.speed[1]) * s.speed[1] + static_cast<double>(s.speed[2]) * s.speed[2]);
        const bool his_own = OurKick(comp, now);
        const bool kicked = known ? wait > waited || (wait > fresh && wait != waited && static_cast<double>(waited) < since) : wait > fresh;
        if (kicked && wait <= 2.0f && !his_own) {
            GameKicked(s, sam_entity);
        } else if (known && was_still && s.motion == 2 && speed > kMoves && wait == 0 && !his_own) {
            InterlockedIncrement(&st.sam_moved[s.layer]);
            if (speed > st.sam_fastest) st.sam_fastest = static_cast<float>(speed);
            if (!(st.layer_said[s.layer] & 8))
                st.layer_said[s.layer] |= 8, Event("stones: under Sam one in layer %02X began to move (%.2f m/s) though the game set no kick mark on it: one alone is no "
                                                   "proof of anything",
                                                   static_cast<unsigned>(s.layer), speed);
            if (walked && s.speed[0] * went[0] + s.speed[1] * went[1] > 0) InterlockedIncrement(&st.sam_pushed[s.layer]);
            if (st.sam_pushed[s.layer] >= 2 && !(st.layer_said[s.layer] & 32))
                st.layer_said[s.layer] |= 32, Event("stones: under Sam two in layer %02X began to move the way he walked, with no kick mark: a body of his pushed them, as his own legs do it",
                                                    static_cast<unsigned>(s.layer));
        }
        if (had < kMostStones) was[had] = comp, waits[had] = wait, stills[had++] = s.motion == 2 && speed < kStill;
        const BYTE* child = Rd<const BYTE*>(comp, 0x158);
        if (st.children_shown < 2 && child && child != st.child_named) st.child_named = child, NameChild(s.comp);
    }
    memcpy(st.sam_was, was, sizeof(was[0]) * had), memcpy(st.sam_wait, waits, sizeof(waits[0]) * had), memcpy(st.sam_still, stills, sizeof(stills[0]) * had), st.sam_had = had;
}
inline void WalkerAgain(BYTE* sam) {
    Stones& st = g_stones;
    if (st.walker_tries >= 30 || ++st.walker_wait < 120) return;
    const uint8_t kind = st.walker_kind;
    const uint32_t word = st.walker_word;
    st.walker_wait = 0;
    LookAtWalker(static_cast<const BYTE*>(FindComponent(sam, kTypeCapsule)));
    if (st.walker_kind == 4) ++st.walker_tries;
    if (st.walker_kind == 0 || st.walker_kind == 5 || (st.walker_kind == kind && st.walker_word == word)) return;
    char walker[160];
    WalkerSays(walker, sizeof(walker));
    Event("stones: Sam's walker, looked at again: %s", walker);
}
inline void MeasureStones(BYTE* sam) {
    Stones& st = g_stones;
    if (!sam) return;
    if (sam == st.measured && st.measured_ok) return WalkerAgain(sam);
    if (sam == st.measured && ++st.measure_wait < 60) return;
    const bool first = sam != st.measured;
    st.measured = sam, st.measure_wait = 0;
    if (first) st.walker_kind = 0, st.walker_wait = 0, st.walker_tries = 0;
    const BYTE *capsule = static_cast<const BYTE*>(FindComponent(sam, kTypeCapsule)), *recipe = capsule ? Rd<const BYTE*>(capsule, 0x30) : nullptr;
    const BYTE *body = recipe ? Rd<const BYTE*>(recipe, 0x50) : nullptr, *mover = recipe ? Rd<const BYTE*>(recipe, 0x20) : nullptr;
    const float radius = body ? Rd<float>(body, 0x44) : 0, height = body ? Rd<float>(body, 0x40) : 0, strength = mover ? Rd<float>(mover, 0x3C) : 0;
    const uint32_t layer = recipe ? Rd<uint32_t>(recipe, 0x28) & 0x7F : 0;
    if (radius >= 0.2f && radius <= 0.5f) st.radius = radius;
    if (height >= 1 && height <= 2.5f) st.height = height;
    st.strength = strength > 0 && strength < 1e5f ? strength : 0;
    if (layer) st.layer = layer;
    const bool ok = radius >= 0.2f && radius <= 0.5f && height >= 1 && height <= 2.5f && st.strength > 0 && layer;
    LookAtWalker(capsule);
    if (first || ok != st.measured_ok) {
        char walker[160];
        WalkerSays(walker, sizeof(walker));
        Event("stones: Sam's body in the physics%s: layer %02X (that of the companion body of his walker), %.2f m round, %.2f m high, strength %.0f | his walker itself: %s",
              ok ? "" : " NOT KNOWN YET (no push until it is)", st.layer, st.radius, st.height, st.strength, walker);
    }
    st.measured_ok = ok;
}
inline bool PairNear();
inline bool HisGroundAsked() { return !g_two_pcs || PairNear(); }
inline void StonesStep(BYTE* sam, bool seen) {
    Stones& st = g_stones;
    if (!st.ready || g_echo.off || g_feet.dead || !sam || !seen || g_body.mode != 1 || !HisGroundAsked()) return void((st.moving = st.rolling = st.leg_moving = false, st.touchings = 0));
    static LONG64 last = 0;
    const LONG64 t0 = Now(), now = Clock();
    const double dt = last && !g_echo.frozen ? static_cast<double>(now - last) / static_cast<double>(g_echo.freq) : 0;
    last = now;
    MeasureStones(sam);
    Hull hull;
    double ground = 0;
    if (HisRide(&hull, &ground)) {
        StonesAtRide(hull, ground, dt);
        st.moving = st.leg_moving = false, st.touchings = 0, st.cost += Now() - t0, ++st.frames;
        return;
    }
    st.rolling = false;
    StonesAt(g_show.at, dt, g_feet.standing && StateShown() != kFloating);
    LegsAt(dt);
    if (st.moving) {
        const double* sam_at = Call<const double*>(kSamPlace);
        StonesAtSam(reinterpret_cast<uintptr_t>(sam_at) > 0x10000 ? sam_at : nullptr, g_show.at, sam);
    }
    st.cost += Now() - t0, ++st.frames;
}

inline bool PrepareStones() {
    const BYTE* b = g_echo.base;
    struct Bytes {
        uint32_t at;
        std::initializer_list<BYTE> is;
    };
    const Bytes all[] = {
        {kStoneWake, {0x48, 0x89, 0x5C, 0x24, 0x08, 0x57, 0x48, 0x83, 0xEC, 0x30, 0x48, 0x8B, 0x41, 0x48, 0x48, 0x8B}},
        {kStoneBody, {0x40, 0x57, 0x48, 0x83, 0xEC, 0x20, 0x48, 0x83, 0xB9, 0x28, 0x01, 0x00, 0x00, 0x00, 0x48, 0x8B}},
        {kAddSpeed, {0x48, 0x89, 0x74, 0x24, 0x18, 0x57, 0x41, 0x56, 0x41, 0x57, 0x48, 0x83, 0xEC, 0x20, 0x83, 0x3A}},
        {kStoneDust, {0x40, 0x53, 0x48, 0x81, 0xEC, 0x20, 0x02, 0x00, 0x00, 0x48, 0x8B, 0xD9, 0xE8, 0x8F, 0x27, 0x00}},
        {kSphereSearch, {0x4C, 0x8B, 0xDC, 0x49, 0x89, 0x5B, 0x08, 0x49, 0x89, 0x6B, 0x10, 0x49, 0x89, 0x73, 0x18, 0x57}},
        {kStoneKick, {0x40, 0x53, 0x48, 0x83, 0xEC, 0x60, 0xC5, 0xFA, 0x10, 0x81, 0x24, 0x02, 0x00, 0x00, 0xC5, 0xF8}},
        {kStoneTouch, {0x48, 0x8B, 0xCF, 0xE8, 0xB2, 0xCC, 0xFF, 0xFF, 0xC5, 0xF0, 0x57, 0xC9, 0x48, 0x8B, 0xCF, 0xE8, 0x96, 0xDD, 0xFF, 0xFF, 0x48, 0x8B, 0xCF, 0xE8, 0x6E, 0xDF, 0xFF, 0xFF}},
        {0x1E998D0, {0x48, 0x8B, 0x4B, 0x48, 0xC5, 0xFA, 0x10, 0xB9, 0x28, 0x02, 0x00, 0x00}},
        {0x1E998F3, {0xC5, 0xC8, 0x59, 0x88, 0x90, 0x01, 0x00, 0x00, 0x48, 0x8B, 0x43, 0x30, 0xC4, 0xE2, 0x79, 0x18, 0x40, 0x38}},
        {0x1E9993D, {0xC5, 0xFA, 0x59, 0x05, 0x5B, 0x76, 0x5C, 0x01}},
        {0x1E99960, {0xE8, 0x8B, 0x28, 0x00, 0x00, 0x48, 0x85, 0xC0, 0x74, 0x44, 0x48, 0x8B, 0x93, 0x28, 0x01, 0x00, 0x00, 0x80, 0x7A, 0x7B, 0x00, 0x75, 0x37, 0x48, 0x8B,
                     0x42, 0x58, 0x4C, 0x8D, 0x44, 0x24, 0x30, 0xC4, 0xE3, 0x79, 0x04, 0xC6, 0xA4, 0xC5, 0xF9, 0x7F, 0x44, 0x24, 0x30}},
        {0x1E9998C, {0x48, 0x8B, 0x88, 0xB0, 0x02, 0x00, 0x00, 0x8B, 0x82, 0x88, 0x00, 0x00, 0x00, 0x48, 0x81, 0xC1, 0xC0, 0x01, 0x00, 0x00}},
        {0x1E999B2, {0xC7, 0x83, 0x24, 0x02, 0x00, 0x00, 0x00, 0x00, 0x00, 0x40}},
        {0x2440AD7, {0x48, 0x8B, 0x8F, 0xA0, 0x01, 0x00, 0x00, 0x48, 0x8B, 0xF0, 0x41, 0x8B, 0x06, 0x44, 0x8B, 0xC0, 0x41, 0x81, 0xE0, 0xFF, 0xFF, 0x7F, 0x00, 0x48, 0x8B,
                     0x11, 0x4A, 0x8B, 0x1C, 0xC2}},
        {0x1E9C23C, {0x48, 0x89, 0x48, 0x40}},
        {0x4F09F0, {0x48, 0x89, 0x5C, 0x24, 0x08, 0x48, 0x89, 0x6C, 0x24, 0x10, 0x48, 0x89, 0x74, 0x24, 0x18, 0x57, 0x41, 0x56, 0x41, 0x57, 0x48, 0x83, 0xEC, 0x30}},
        {0x1E999AE, {0x48, 0x8B, 0x43, 0x60, 0xC7, 0x83, 0x24, 0x02, 0x00, 0x00, 0x00, 0x00, 0x00, 0x40, 0x48, 0x85, 0xC0, 0x74, 0x20, 0x48, 0x8B, 0x40, 0x58, 0x48, 0x85,
                     0xC0, 0x74, 0x17, 0x48, 0x8B, 0x40, 0x20, 0x48, 0x8B, 0x48, 0x78, 0x48, 0x8B, 0x49, 0x28, 0x48, 0x85, 0xC9, 0x74, 0x06, 0x48, 0x8B, 0x49, 0x70, 0xEB,
                     0x02, 0x33, 0xC9, 0x48, 0x8B, 0x43, 0x30, 0x4C, 0x8B, 0x40, 0x30, 0x4D, 0x85, 0xC0, 0x74, 0x44, 0x48, 0x85, 0xC9, 0x74, 0x3F, 0x80, 0x79, 0x38, 0x00,
                     0x74, 0x39, 0x48, 0x8B, 0x0D, 0x0E, 0x46, 0x3A, 0x04, 0x33, 0xD2, 0x4C, 0x8B, 0x4B, 0x48, 0x48, 0x81, 0xC1, 0xB8, 0x00, 0x00, 0x00, 0x49, 0x81, 0xC1,
                     0xE8, 0x00, 0x00, 0x00, 0x48, 0xC7, 0x44, 0x24, 0x20, 0x00, 0x00, 0x00, 0x00, 0xE8, 0xCC, 0x6F, 0x65, 0xFE, 0x48, 0x85, 0xC0, 0x74, 0x0B, 0x48, 0xC7,
                     0x80, 0x98, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}},
        {0x1E99876, {0xC5, 0xFA, 0x10, 0x81, 0x24, 0x02, 0x00, 0x00, 0xC5, 0xF8, 0x29, 0x74, 0x24, 0x50, 0xC5, 0xC8, 0x57, 0xF6, 0xC5, 0xF8, 0x2E, 0xC6, 0xC5, 0xF8, 0x29,
                     0x7C, 0x24, 0x40, 0xC5, 0xF8, 0x28, 0xF9, 0x48, 0x8B, 0xD9, 0x0F, 0x8A, 0x95, 0x01, 0x00, 0x00, 0x0F, 0x85, 0x8F, 0x01, 0x00, 0x00}},
        {0x1E99A5C, {0xE8, 0x8F, 0x27, 0x00, 0x00, 0x48, 0x85, 0xC0, 0x0F, 0x84, 0x47, 0x03, 0x00, 0x00, 0xC5, 0xFA, 0x10, 0x83, 0x28, 0x02, 0x00, 0x00, 0xC5, 0xF8, 0x29,
                     0xB4, 0x24, 0x10, 0x02, 0x00, 0x00, 0xC5, 0xC8, 0x57, 0xF6, 0xC5, 0xF8, 0x2E, 0xC6, 0x0F, 0x8A, 0x31, 0x03, 0x00, 0x00, 0x0F, 0x85, 0x2B, 0x03, 0x00,
                     0x00}},
        {0x1E99D96, {0xC7, 0x83, 0x28, 0x02, 0x00, 0x00, 0x00, 0x00, 0x80, 0x3F}},
        {0x1E99DBA, {0xC5, 0xFA, 0x58, 0x05, 0x06, 0x71, 0x5C, 0x01, 0xC5, 0xFA, 0x5D, 0x05, 0xE2, 0x75, 0x5C, 0x01, 0xC5, 0xF8, 0x28, 0xB4, 0x24, 0x10, 0x02, 0x00, 0x00,
                     0xC5, 0xFA, 0x11, 0x83, 0x28, 0x02, 0x00, 0x00}},
        {0x1E9B603, {0xC5, 0xFA, 0x10, 0xB2, 0xE0, 0x00, 0x00, 0x00, 0xC5, 0xC8, 0x54, 0x35, 0xFD, 0xB5, 0x5C, 0x01, 0x48, 0x8D, 0xB1, 0x58, 0x01, 0x00, 0x00, 0x4C, 0x8B,
                     0xF2, 0x48, 0x83, 0x3E, 0x00, 0x48, 0x8B, 0xF9, 0x0F, 0x85, 0x74, 0x05, 0x00, 0x00}},
        {0x1E9B63C, {0x48, 0x8B, 0x41, 0x60, 0x48, 0x85, 0xC0, 0x0F, 0x84, 0x27, 0x03, 0x00, 0x00, 0x80, 0x78, 0x60, 0x02, 0x74, 0x16, 0x80, 0x78, 0x60, 0x03, 0x74, 0x10,
                     0x80, 0x78, 0x60, 0x04, 0x74, 0x0A, 0x80, 0x78, 0x60, 0x05, 0x0F, 0x85, 0x0B, 0x03, 0x00, 0x00}},
        {0x247E783, {0x80, 0x7F, 0x4C, 0x03, 0x0F, 0x84, 0xF5, 0x01, 0x00, 0x00}},
        {0x2482EB8, {0x0F, 0xB6, 0x4A, 0x77, 0x85, 0xC9, 0x74, 0x13, 0x83, 0xE9, 0x01, 0x74, 0x0A, 0x83, 0xF9, 0x01, 0x75, 0x09, 0x0F, 0xB6, 0xC1, 0xEB, 0x06, 0xB0, 0x02,
                     0xEB, 0x02, 0xB0, 0x03, 0x88, 0x43, 0x4C}},
        {0x247EB3F, {0xC5, 0xFA, 0x59, 0x15, 0xB9, 0x27, 0xFE, 0x00, 0xC5, 0x7A, 0x10, 0x8D, 0x80, 0x01, 0x00, 0x00, 0xC5, 0xC0, 0x57, 0xFF, 0xC5, 0xF2, 0x5D, 0xC7, 0xC5,
                     0xFA, 0x59, 0x0D, 0x85, 0x25, 0xFE, 0x00, 0xC4, 0xC1, 0x72, 0x5E, 0xC1, 0xC5, 0x6A, 0x5C, 0xC0, 0xC4, 0xC1, 0x78, 0x2F, 0xF8}},
        {0x247EBFE, {0xC5, 0xB2, 0x59, 0x48, 0x3C, 0xC5, 0xBA, 0x5E, 0xD0, 0xC5, 0xEA, 0x5D, 0xC1}},
        {0x2440820, {0x44, 0x8B, 0x41, 0x08, 0x0F, 0xB7, 0xC2, 0x83, 0xF8, 0x7F, 0x74, 0x55, 0x41, 0x83, 0xF8, 0x7F, 0x74, 0x4F, 0x85, 0xC0, 0x74, 0x48, 0x45, 0x85, 0xC0,
                     0x74, 0x43, 0x44, 0x3B, 0xC0, 0x8B, 0xC8, 0x41, 0x0F, 0x4E, 0xC8, 0x44, 0x0F, 0x4E, 0xC0, 0x8D, 0x41, 0xFF, 0x0F, 0xAF, 0xC1, 0x99, 0x2B, 0xC2, 0xBA,
                     0x01, 0x00, 0x00, 0x00, 0xD1, 0xF8, 0x44, 0x2B, 0xC0, 0x6B, 0xC1, 0x7F, 0x44, 0x03, 0xC0, 0x48, 0x8B, 0x05, 0x30, 0x6F, 0xE0, 0x03, 0x41, 0x8B, 0xC8,
                     0x83, 0xE1, 0x07, 0xD3, 0xE2, 0x49, 0x63, 0xC8, 0x48, 0xC1, 0xF9, 0x03, 0x84, 0x14, 0x01, 0x0F, 0x95, 0xC0, 0xC3, 0xB0, 0x01}},
        {0x2436940, {0x4C, 0x8B, 0xC9, 0x83, 0xFA, 0x7F, 0x74, 0x4F, 0x41, 0x83, 0xF8, 0x7F, 0x74, 0x49, 0x85, 0xD2, 0x74, 0x42, 0x45, 0x85, 0xC0, 0x74, 0x3D, 0x44, 0x3B,
                     0xC2, 0x8B, 0xCA, 0x41, 0x0F, 0x4E, 0xC8, 0x44, 0x0F, 0x4E, 0xC2, 0x8D, 0x41, 0xFF, 0x0F, 0xAF, 0xC1, 0x99, 0x2B, 0xC2, 0xBA, 0x01, 0x00, 0x00, 0x00,
                     0xD1, 0xF8, 0x44, 0x2B, 0xC0, 0x6B, 0xC1, 0x7F, 0x44, 0x03, 0xC0, 0x49, 0x63, 0xC0, 0x41, 0x8B, 0xC8, 0x48, 0xC1, 0xF8, 0x03, 0x83, 0xE1, 0x07, 0xD3,
                     0xE2, 0x42, 0x84, 0x14, 0x08, 0x0F, 0x95, 0xC0, 0xC3, 0xB0, 0x01, 0xC3, 0x32, 0xC0, 0xC3}},
        {0x2440B09, {0x0F, 0xB6, 0x43, 0x78, 0xA8, 0x02, 0x74, 0x51, 0x48, 0x8B, 0x5B, 0x50, 0x48, 0x85, 0xDB, 0x74, 0x48, 0x44, 0x8B, 0x45, 0x30, 0x8B, 0x53, 0x50, 0xE8,
                     0x2A, 0x64, 0xFF, 0xFF}},
        {0x24407E0, {0x48, 0x8B, 0x05, 0xD1, 0x5E, 0xAF, 0x04, 0x44, 0x0F, 0xB7, 0x41, 0x08, 0x44, 0x0F, 0xB6, 0xCA, 0x4D, 0x03, 0xC0, 0x45, 0x8B, 0xD1, 0x41, 0x83, 0xE1,
                     0x07, 0x48, 0x8B, 0x50, 0x70, 0x41, 0x0F, 0xB6, 0xC9, 0x49, 0xC1, 0xEA, 0x03, 0x48, 0x8B, 0x42, 0x10, 0x4A, 0x8B, 0x54, 0xC0, 0x08, 0xB8, 0x80, 0x00,
                     0x00, 0x00, 0xD3, 0xF8, 0x41, 0x84, 0x04, 0x12, 0x0F, 0x95, 0xC0, 0xC3}},
        {0x2456520, {0x44, 0x0F, 0xB7, 0xC9, 0x44, 0x0F, 0xB7, 0xC2, 0x41, 0x8B, 0xC1, 0x41, 0x83, 0xF9, 0x7F, 0x74, 0x59, 0x41, 0x83, 0xF8, 0x7F, 0x74, 0x53, 0x85, 0xC0,
                     0x74, 0x4C, 0x45, 0x85, 0xC0, 0x74, 0x47, 0x44, 0x3B, 0xC0, 0x8B, 0xC8, 0x41, 0x0F, 0x46, 0xC8, 0x66, 0x41, 0x3B, 0xD1, 0x44, 0x0F, 0x46, 0xC0, 0x8D,
                     0x41, 0xFF, 0x0F, 0xAF, 0xC1, 0x99, 0x2B, 0xC2, 0xBA, 0x01, 0x00, 0x00, 0x00, 0xD1, 0xF8, 0x44, 0x2B, 0xC0, 0x6B, 0xC1, 0x7F, 0x44, 0x03, 0xC0, 0x48,
                     0x8B, 0x05, 0x27, 0x12, 0xDF, 0x03, 0x41, 0x8B, 0xC8, 0x83, 0xE1, 0x07, 0xD3, 0xE2, 0x49, 0x63, 0xC8, 0x48, 0xC1, 0xF9, 0x03, 0x84, 0x14, 0x01, 0x0F,
                     0x95, 0xC0, 0xC3, 0xB0, 0x01, 0xC3, 0x32, 0xC0, 0xC3}},
        {0x244B841, {0xBB, 0x80, 0x00, 0x00, 0x00}},
        {0x244B92B, {0x0F, 0x1F, 0x44, 0x00, 0x00, 0x0F, 0xB7, 0x13, 0x0F, 0xB7, 0xCD, 0xE8, 0xE5, 0xAB, 0x00, 0x00, 0x84, 0xC0, 0x75, 0x0B, 0x48, 0x83, 0xC3, 0x04, 0x48,
                     0x3B, 0xDF, 0x75}},
        {0x244B95F, {0xB8, 0x80, 0x00, 0x00, 0x00, 0x48, 0x03, 0xD1, 0x8B, 0xCE, 0x83, 0xE1, 0x07, 0xD3, 0xF8, 0x08, 0x02}},
        {0x244B97E, {0xFF, 0xC5, 0x49, 0x83, 0xC4, 0x10, 0x81, 0xFD, 0x80, 0x00, 0x00, 0x00, 0x0F, 0x8C, 0x70, 0xFF, 0xFF, 0xFF}},
        {0x2456820, {0x8B, 0xD4, 0x48, 0x8B, 0xCB, 0xE8, 0xE6, 0x4E, 0xFF, 0xFF}},
        {0x1E978B4, {0x49, 0x83, 0xBE, 0x20, 0x03, 0x00, 0x00, 0x00, 0x0F, 0x85, 0xAA, 0xFE, 0xFF, 0xFF, 0xC6, 0x83, 0x21, 0x02, 0x00, 0x00, 0x01}},
        {0x1E98B88, {0x80, 0xBB, 0x21, 0x02, 0x00, 0x00, 0x00, 0x74, 0x14, 0xC5, 0xF8, 0x28, 0xCE, 0x48, 0x8B, 0xCB, 0xE8, 0xD3, 0x0C, 0x00, 0x00}},
        {0x2FCF2F, {0xC7, 0x83, 0x84, 0x00, 0x00, 0x00, 0x1F, 0x00, 0x00, 0x00}},
        {0x2FD191, {0x8B, 0x83, 0x84, 0x00, 0x00, 0x00, 0x89, 0x45, 0xEF}},
        {0x2FD1E5, {0xE8, 0x66, 0xE9, 0x17, 0x02, 0x48, 0x8B, 0xF8, 0x48, 0x85, 0xC0, 0x74, 0x04, 0xF0, 0xFF, 0x40, 0x08, 0x48, 0x8B, 0x4B, 0x60, 0x48, 0x85, 0xC9, 0x74,
                     0x05, 0xE8, 0x7C, 0xCB, 0xE0, 0xFF, 0x48, 0x89, 0x7B, 0x60, 0x45}},
        {0x247BBC1, {0x44, 0x8B, 0x76, 0x08}},
        {0x247BBDB, {0x44, 0x89, 0x73, 0x50}},
        {0x247D74F, {0x8B, 0x4E, 0x50, 0x48, 0x8B, 0x98, 0xB0, 0x02, 0x00, 0x00, 0x8B, 0xC1, 0x83, 0xE0, 0x7F}},
        {0x2483052, {0x48, 0x8D, 0x05, 0x9F, 0x55, 0xF9, 0x00}},
        {0x24810F2, {0x48, 0x8D, 0x05, 0xFF, 0x78, 0xF9, 0x00}},
    };
    for (const Bytes& x : all) {
        size_t i = 0;
        for (BYTE v : x.is)
            if (b[x.at + i++] != v) return g_stones.ready = false, true;
    }
    const float fifth = Rd<float>(b, 0x3460FA0), one = Rd<float>(b, 0x34613AC), tenth = Rd<float>(b, 0x3460EC8), into = Rd<float>(b, 0x3461300), back = Rd<float>(b, 0x34610E4);
    g_stones.ready = fifth == 0.2f && one == 1.0f && tenth == 0.1f && into == 0.9f && back == 0.4f && Rd<const BYTE*>(b, kStoneVt) == b + 0x1EA19C4 &&
                     Rd<const BYTE*>(b, kStoneLitVt) == b + 0x1EA1988 && Rd<const BYTE*>(b, kWalkerVt) == b + 0x247BDC0 && Rd<const BYTE*>(b, kWalkerBodyVt) == b + 0x2480ED0;
    return true;
}
inline int RidesThatBend();
inline void LogStoneLayers(bool sam) {
    const Stones& st = g_stones;
    char line[900];
    int used = _snprintf_s(line, _TRUNCATE, "stones at %s feet, by the layer they lie in (each counted once, when it comes within reach):", sam ? "Sam's" : "his");
    int told = 0, left_out = 0;
    for (int pass = 0; pass < 2; ++pass)
        for (int l = 0; l < kPhysLayers; ++l) {
            const LONG at = sam ? st.sam_at[l] : st.his_at[l], wide = sam ? st.sam_wide[l] : st.his_wide[l], kicked = st.sam_kicked[l], moved = st.sam_moved[l], marked = st.sam_marked[l], pushed = st.sam_pushed[l];
            if (!at || (wide != 0) == (pass != 0)) continue;
            char one[300], found[64];
            if (wide == at) _snprintf_s(found, _TRUNCATE, "found only by the search on every layer");
            else _snprintf_s(found, _TRUNCATE, "%sfound by the search on layer %02X too", wide ? "some " : "", st.layer);
            const int w = sam ? _snprintf_s(one, _TRUNCATE, " | %02X: %ld, %s; the game kicked %ld, marked by something else %ld, began to move without a kick %ld (%ld of them the way he walked)", static_cast<unsigned>(l), at, found, kicked, marked, moved, pushed)
                              : _snprintf_s(one, _TRUNCATE, " | %02X: %ld, %s, he may kick them: %s", static_cast<unsigned>(l), at, found,
                                            !wide ? "yes, as before (heavy ones only get the push)" : kicked ? "YES, the game kicked one of this layer under Sam" : "no, his legs push them");
            if (left_out || w < 0 || used + w > 840) {
                ++left_out;
                continue;
            }
            memcpy(line + used, one, static_cast<size_t>(w) + 1), used += w, ++told;
        }
    if (left_out) _snprintf_s(line + used, sizeof(line) - used, _TRUNCATE, " | and %d more layers that do not fit this line", left_out);
    else if (!told) _snprintf_s(line + used, sizeof(line) - used, _TRUNCATE, " none seen yet");
    g_log_now("%s", line);
}
inline void LogStones() {
    const Stones& st = g_stones;
    if (!g_log_now) return;
    const char* off = !st.ready ? " OFF (BYTES DIFFER)" : st.dead ? " OFF AFTER A FAULT" : g_feet.dead ? " OFF (FEET OFF AFTER A FAULT)" : "";
    g_log_now("loose things%s: at his feet seen %ld, pushed %ld | what he rides: searches %ld, seen %ld, pushed %ld, stones kicked %ld | plants bend for %d of his vehicles",
              !st.ready || st.dead ? " OFF" : "", st.loose_seen, st.loose_pushed, st.ride_searches, st.ride_seen, st.ride_pushed, st.ride_kicks, RidesThatBend());
    g_log_now("stones%s: searches %ld, seen %ld (more than %d %ld), touched %ld (fixed %ld, heavy %ld, busy %ld) | woken %ld, kicked %ld (no body %ld, noise %ld), "
              "still waiting %ld, dust shown %ld, shoved %ld | last kick: scale %.2f, frame %.3f s | at Sam's feet: searches %ld, seen %ld, kicks by Sam %ld | "
              "%.1f us a frame",
              off, st.searches, st.seen, kMostStones, st.more, st.touched, st.fixed, st.heavy, st.busy, st.woken, st.kicks, st.no_body, st.noises, st.cooling, st.dust, st.shoves, st.k,
              st.s, st.sam_searches, st.sam_seen, st.sam_fresh,
              static_cast<double>(st.cost) * 1e6 / static_cast<double>(g_echo.freq ? g_echo.freq : 1) / static_cast<double>(st.frames ? st.frames : 1));
    char walker[160];
    WalkerSays(walker, sizeof(walker));
    g_log_now("stones%s, the two searches: on layer %02X (that of the companion body of Sam's walker) the physics handed over %ld bodies, on a vehicle's layer 53 %ld, on every "
              "layer %ld (%ld of them move freely); bodies passed over because their +40 points where nothing can be read: %ld | stones only the search on every layer was handed, "
              "counted at every look: %ld | of those he walked into: given no kick, because the game has not kicked a stone of their layer under Sam, %ld; woken and kicked, "
              "because it has, %ld | pushed by his legs: %ld (%ld times, at most %.1f m/s; at Sam's feet stones began to move at up to %.1f m/s) | Sam's walker: %s",
              off, st.layer, st.handed, st.ride_handed, st.wide_handed, st.wide_moving, st.unread, st.wide_only, st.unproven, st.proven, st.pushed_on, st.leg_pushes, static_cast<double>(st.leg_fastest), static_cast<double>(st.sam_fastest), walker);
    LogStoneLayers(false), LogStoneLayers(true);
}

}
