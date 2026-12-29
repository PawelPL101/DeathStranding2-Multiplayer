#pragma once

struct GateKind {
    Id model;
    int joints;
    float most, fast;
    bool turns;
    double lamp[3];
    float colour[3], strength, reach;
    bool blinks;
};
constexpr GateKind kGateKinds[] = {
    {{0xEA4CD6CF6F2ED45Full, 0x87A220F0B4B69AB5ull}, 4, 2.5f, 3.5f, false, {-2.45, -0.35, 2.85}, {1.f, 0.3f, 0.04f}, 500, 7, true},
    {{0x164915AE4A0CBB92ull, 0x4D6F5FBF2F5844A5ull}, 6, 0.5f, 0.6f, true, {0, 0, 2}, {0.62f, 1.f, 0.72f}, 400, 2.2f, false},
};
constexpr int kGates = 2, kGateFirst = 2;
constexpr float kGateRests = 0.002f;
constexpr double kGateNear = 40, kGateTells = 0.6, kGateWaits = 0.4;
struct Gate {
    Id who = {};
    double mine[3] = {};
    LONG64 moved = 0, then = 0;
    PlateTime told[kPlateTimes] = {};
    int tells = 0;
    float shown[3] = {};
    Id shows = {};
    int rests = 0, place = -1;
    volatile LONG on = 0;
};
struct Gates {
    Gate gate[kGates];
    SRWLOCK lock = SRWLOCK_INIT;
    volatile LONG busy = 0, dead = 0, put = 0, refused = 0;
    int told = 0, opened = 0, lamps = 0, no_lamp = 0;
    bool scene = false;
};
inline Gates g_gates;
inline bool ShipSame();
inline double Metres(const double* a, const double* b);

inline void GateRead(const float* joint, bool turns, double* v) {
    for (int i = 0; i < 3; ++i) v[i] = turns ? joint[(kGateFirst + i) * 12 + 2] : i < 2 ? joint[(kGateFirst + i) * 12 + 4] : 0;
}
inline void GateWrite(float* joint, bool turns, const float* v) {
    if (!turns) return void((joint[kGateFirst * 12 + 4] = v[0], joint[(kGateFirst + 1) * 12 + 4] = v[1]));
    const float leaf[4] = {v[0], v[1], v[2], -v[1]};
    for (int i = 0; i < 4; ++i) {
        float* const q = joint + (kGateFirst + i) * 12;
        q[0] = q[1] = 0, q[2] = leaf[i], q[3] = sqrtf(1 - leaf[i] * leaf[i]);
    }
}
inline bool GateAnimated(BYTE* m) {
    Gates& g = g_gates;
    if (!g.busy || g.dead) return false;
    const BYTE* const res = Rd<const BYTE*>(m, 0x30);
    const uint64_t lo = res ? Rd<uint64_t>(res, 0x10) : 0;
    int k = 0;
    while (k < kGates && kGateKinds[k].model.lo != lo) ++k;
    if (k == kGates || !(IdOf(res) == kGateKinds[k].model)) return false;
    Guarded(&g.dead, "the ship's doors", [&] {
        const GateKind& is = kGateKinds[k];
        BYTE* const e = Rd<BYTE*>(m, 0x48);
        const BYTE *const pose = PoseOf(m), *const sam = static_cast<const BYTE*>(g_echo.sam_entity);
        if (!e || !sam || Rd<BYTE*>(e, 0xC8) != m || JointCount(pose) != is.joints) return;
        if (Metres(reinterpret_cast<const double*>(e + 0xE8), reinterpret_cast<const double*>(sam + 0xE8)) > kGateNear) return;
        const Id who = IdOf(e);
        alignas(16) float joint[8 * 12];
        memcpy(joint, Rd<const BYTE*>(pose, 0x30), static_cast<size_t>(is.joints) * kJointBytes);
        bool puts = false;
        AcquireSRWLockExclusive(&g.lock);
        Gate& d = g.gate[k];
        if (g.scene) {
            double v[3];
            GateRead(joint, is.turns, v);
            const bool open = fabs(v[0]) + fabs(v[1]) + fabs(v[2]) > kGateRests;
            if (open || d.who == who) d.who = who, memcpy(d.mine, v, 24);
            if (open) d.moved = Clock();
        } else if (d.on && d.shows == who) {
            GateWrite(joint, is.turns, d.shown), puts = true;
        }
        ReleaseSRWLockExclusive(&g.lock);
        if (puts && SetJoints(m, joint, is.joints)) InterlockedIncrement(&g.put);
    });
    return true;
}
inline bool GoodGate(const float* off) {
    for (int i = 0; i < 3; ++i)
        if (!(fabsf(off[i]) <= 2.5f)) return false;
    return true;
}
constexpr uint32_t kAsksPass = 0x10;
constexpr int kGateRestSteps = 10;
inline BYTE* GateEntity(Gate& d) {
    const BYTE* const all = Global(kEntityManager);
    const BYTE* const list = all ? Rd<const BYTE*>(all, 0x398) : nullptr;
    const int n = list ? Rd<int>(all, 0x3A4) : 0;
    const auto is = [&](int i) { return i >= 0 && i < n && Rd<uint64_t>(list, i * 0x20ull) == d.shows.lo && Rd<uint64_t>(list, i * 0x20ull + 8) == d.shows.hi; };
    if (!is(d.place)) {
        d.place = -1;
        for (int i = 0; i < n && d.place < 0; ++i)
            if (is(i)) d.place = i;
    }
    return d.place < 0 ? nullptr : Rd<BYTE*>(list, d.place * 0x20ull + 0x10);
}
constexpr uint32_t kOmniLightVtable = 0x341BBF0;
constexpr int kLampEntry = 0xB0, kLampLight = 0x1E0;
struct GateLamp {
    alignas(16) BYTE recipe[0x40], entry[kLampEntry], light[kLampLight];
    bool made;
};
inline GateLamp g_gate_lamps[kGates];
inline Id GateLampId(int k) { return {0x4453324C414D5040ull + static_cast<uint64_t>(k), 1}; }
inline bool MakeGateLamp(int k) {
    GateLamp& l = g_gate_lamps[k];
    if (l.made) return true;
    const BYTE* const sam = static_cast<const BYTE*>(g_echo.sam_entity);
    const int n = sam ? Rd<int>(sam, 0xA0) : 0;
    BYTE** const c = sam ? Rd<BYTE**>(sam, 0xA8) : nullptr;
    for (int i = 0; c && i < n && i < 256; ++i) {
        BYTE* const recipe = c[i] && Rd<BYTE*>(c[i], 0) == g_echo.base + kLampVtable ? Rd<BYTE*>(c[i], 0x30) : nullptr;
        BYTE* const entry = recipe && Rd<int>(recipe, 0x20) == 1 ? Rd<BYTE*>(recipe, 0x28) : nullptr;
        BYTE* const light = entry ? Rd<BYTE*>(entry, 0x60) : nullptr;
        if (!light || Rd<BYTE*>(light, 0) != g_echo.base + kOmniLightVtable) continue;
        InterlockedIncrement(reinterpret_cast<volatile LONG*>(recipe + 8)), InterlockedIncrement(reinterpret_cast<volatile LONG*>(light + 8));
        memcpy(l.recipe, recipe, sizeof(l.recipe)), memcpy(l.entry, entry, sizeof(l.entry)), memcpy(l.light, light, sizeof(l.light));
        const auto put = [](BYTE* at, const auto& v) { memcpy(at, &v, sizeof(v)); };
        const GateKind& is = kGateKinds[k];
        const Id id = GateLampId(k), own = {id.lo + 0x100, 1};
        put(l.recipe + 8, 0x100000), put(l.recipe + 0x10, id), put(l.recipe + 0x20, 1), put(l.recipe + 0x24, 1), put(l.recipe + 0x28, &l.entry[0]);
        put(l.entry + 0x60, &l.light[0]), put(l.entry + 0x68, is.lamp), l.entry[0xA8] = 1;
        put(l.light + 8, 0x100000), put(l.light + 0x10, own), put(l.light + 0x40, is.colour), put(l.light + 0x4C, is.strength), put(l.light + 0x1B4, is.reach);
        l.light[0x6B] = l.light[0x6C] = 1, l.light[0xF8] = 1;
        return l.made = true;
    }
    return false;
}
inline void GateShines(int k, BYTE* e, bool open, LONG64 now) {
    Gates& g = g_gates;
    BYTE* part = LampWith(e, GateLampId(k));
    if (!part && open && g.no_lamp < 5) {
        if (!MakeGateLamp(k)) return void(++g.no_lamp);
        Call<void>(kAddPart, e, &g_gate_lamps[k].recipe[0]);
        part = LampWith(e, GateLampId(k));
        ++(part ? g.lamps : g.no_lamp);
        Event("the ship's doors: a lamp for door %d%s", k, part ? "" : " did not appear");
    }
    if (!part) return;
    const GateKind& is = kGateKinds[k];
    const double turn = static_cast<double>(now) / static_cast<double>(g_echo.freq) * 2 * 3.14159265 * 0.9;
    const float s = !open ? 0 : is.blinks ? static_cast<float>(0.1 + 0.9 * pow(0.5 + 0.5 * cos(turn), 2)) : 1;
    const float rgba[4] = {is.colour[0] * s, is.colour[1] * s, is.colour[2] * s, 1};
    const int on = open;
    part[0x54] = part[0x55] = 1;
    memcpy(part + 0x60, rgba, 16), memcpy(part + 0x50, &on, 4);
}
template <class Tell> inline void GatesStep(const DoorRow* rows, int count, const DoorsIn& in, bool tells, Tell tell) {
    Gates& g = g_gates;
    bool busy = in.scene, shines[kGates] = {};
    BYTE* door[kGates] = {};
    AcquireSRWLockExclusive(&g.lock);
    g.scene = in.scene;
    for (int k = 0; k < kGates; ++k) {
        Gate& d = g.gate[k];
        if (d.moved && in.now - d.moved > static_cast<LONG64>(kGateTells * g_echo.freq)) d.moved = 0, d.who = Id{};
        if (d.moved && !in.scene) memset(d.mine, 0, sizeof(d.mine));
        if (d.moved && tells) tell(d.who, d.mine);
        const DoorRow* h = nullptr;
        for (int i = 0; in.plays && !in.scene && i < count; ++i)
            if (rows[i].state == 2 && rows[i].kind == kDoorGate && rows[i].want == k && ShipSame()) h = &rows[i];
        const double dt = d.then ? static_cast<double>(in.now - d.then) / static_cast<double>(g_echo.freq) : 0;
        d.then = in.now;
        if (h && !d.on) d.shows = h->who, d.tells = d.rests = 0, d.place = -1, memset(d.shown, 0, sizeof(d.shown)), ++g.opened, InterlockedExchange(&d.on, 1);
        if (!d.on) continue;
        double goal[3] = {};
        if (h && h->who == d.shows) {
            if (!d.tells || d.told[(d.tells - 1) % kPlateTimes].at < h->at) {
                PlateTime& t = d.told[d.tells++ % kPlateTimes];
                t.at = h->at, memcpy(t.off, h->off, 12);
                if (d.tells >= kPlateTimes * 1000) d.tells -= kPlateTimes * 900;
            }
            const LONG64 shown = in.shown && h->at - in.shown < static_cast<LONG64>(kGateWaits * g_echo.freq) ? in.shown : 0;
            for (int i = d.tells - 1, seen = 0; i >= 0 && seen < kPlateTimes; --i, ++seen) {
                const PlateTime& t = d.told[i % kPlateTimes];
                const PlateTime* const after = seen ? &d.told[(i + 1) % kPlateTimes] : nullptr;
                if (shown && t.at > shown && i && seen + 1 < kPlateTimes) continue;
                const double w = shown && after && after->at > t.at && t.at <= shown ? static_cast<double>(shown - t.at) / static_cast<double>(after->at - t.at) : 0;
                for (int j = 0; j < 3; ++j) goal[j] = t.off[j] + (after ? (after->off[j] - t.off[j]) * (w > 1 ? 1 : w) : 0);
                break;
            }
        }
        const double most = kGateKinds[k].fast * (dt < 0 ? 0 : dt > 0.1 ? 0.1 : dt);
        bool open = false;
        for (int i = 0; i < 3; ++i) {
            const double to = fmax(-kGateKinds[k].most, fmin(kGateKinds[k].most, goal[i])), left = to - d.shown[i];
            d.shown[i] += static_cast<float>(fmax(-most, fmin(most, left)));
            open = open || fabsf(d.shown[i]) > 0.0005f;
        }
        d.rests = h || open ? 0 : d.rests + 1;
        BYTE* const e = in.scene || d.rests > kGateRestSteps ? nullptr : GateEntity(d);
        door[k] = e, shines[k] = h || open;
        if (e) busy = true, InterlockedOr(reinterpret_cast<volatile LONG*>(e + 0x98), kAsksPass);
        else memset(d.shown, 0, sizeof(d.shown)), InterlockedExchange(&d.on, 0);
    }
    ReleaseSRWLockExclusive(&g.lock);
    for (int k = 0; k < kGates; ++k)
        if (door[k]) GateShines(k, door[k], shines[k], in.now);
    InterlockedExchange(&g.busy, busy ? 1 : 0);
}
