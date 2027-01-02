#pragma once

namespace ds2coop {

constexpr uint32_t kRideInput = 0x1F66E10;
constexpr uint32_t kBodyPlace = 0x243BF40;
constexpr uint32_t kBodySpeed = 0x243CDE0;
constexpr uint32_t kSpinOf = 0x27BE450;
constexpr uint32_t kRideShows = 0x1F70540;
constexpr uint32_t kGameFrame = 0x6774D0;
constexpr uint32_t kRideLamps = 0xCF0;
constexpr int kLampsLit = 1 << 16;
constexpr float kLeadPull = 6;
constexpr double kLeadLost = 6, kLeadShows = 2.5, kLeadGentle = 1.5;

struct RideControls {
    float accel, lean, steer, scale, throttle;
    int flags;
};
struct RideWheel {
    void** ways;
    BYTE rest[0x178];
    SRWLOCK lock;
    RideControls says;
};
#pragma warning(push)
#pragma warning(disable : 4324)
struct RideLead {
    bool on = false;
    volatile LONG dead = 0, after_dead = 0;
    Detour input, frame, shows;
    BYTE* v = nullptr;
    WeakPtr weak = {};
    int number = 0, piece = -1;
    bool mine = false, shown = false, hidden = false, wheel_open = false;
    BYTE at[0x40] = {};
    double was[3] = {};
    float speed[3] = {}, spin[3] = {}, was_turn[9] = {};
    LONG64 then = 0, put = 0, given = 0;
    int cover = -1;
    SRWLOCK lock = SRWLOCK_INIT;
    BYTE* want = nullptr;
    alignas(32) BYTE to[0x40] = {};
    float pace[3] = {}, whirl[3] = {};
    const BYTE* set_v = nullptr;
    LONG64 set = 0;
    double rest[3] = {};
    float share = 0;
    volatile LONG sets = 0;
    int began = 0, puts = 0, engines = 0, moved = 0;
    double off = 0, worst = 0;
    volatile LONG steps = 0, hard = 0, sleeps = 0, busy = 0;
};
#pragma warning(pop)
inline RideLead g_lead_ride;
inline RideWheel g_ride_wheel = {nullptr, {}, SRWLOCK_INIT, {}};

inline bool RideLeadOn() { return g_lead_ride.on && !g_lead_ride.dead; }
constexpr double kTwinNear = 0.75;
struct RideTwin { BYTE* volatile e; WeakPtr weak; };
inline RideTwin g_ride_twins[12] = {};
inline int g_twins_hidden = 0;
inline bool RideTwinHidden(const BYTE* e) {
    for (int i = 0; e && i < 4; ++i, e = Rd<const BYTE*>(e, 0x80))
        for (const RideTwin& t : g_ride_twins)
            if (t.e == e) return true;
    return false;
}
inline bool RideCovered(int piece) { return g_lead_ride.cover == piece && RideLeadOn(); }
inline BYTE* BoardInstead(int piece) {
    const RideLead& l = g_lead_ride;
    return RideCovered(piece) && RideAlive(l.v, l.weak) && Rd<int>(l.v, 0x490) == kBoardRide ? l.v : nullptr;
}
inline bool BoardStillThere(const BYTE* v) {
    if (v && g_lead_ride.v == v && RideAlive(v, g_lead_ride.weak)) return true;
    for (const RideStand& s : g_his_rides.stand)
        if (v && s.v == v && RideAlive(v, s.weak)) return true;
    return false;
}
inline bool RideAwake(const BYTE* v) {
    if (Rd<uint64_t>(v, 0x98) >> 9 & 1 || !Rd<void*>(v, 0x340)) return false;
    const BYTE* const body = Rd<const BYTE*>(v, 0x348);
    return body && Rd<void*>(body, 0x58);
}

inline void WheelSays(BYTE* c, const RideControls& r) {
    PutAt<float>(c, 0x08, r.accel), PutAt<float>(c, 0x0C, r.lean), PutAt<float>(c, 0x10, r.steer), PutAt<float>(c, 0x14, r.scale), PutAt<float>(c, 0x38, r.throttle);
    PutAt<uint64_t>(c, 0x18, 0), PutAt<uint16_t>(c, 0x24, static_cast<uint16_t>(r.flags));
}
inline RideControls WheelHeard(const BYTE* c) { return {Rd<float>(c, 0x08), Rd<float>(c, 0x0C), Rd<float>(c, 0x10), Rd<float>(c, 0x14), Rd<float>(c, 0x38), Rd<uint16_t>(c, 0x24)}; }
constexpr RideControls kHandsOff = {0, 0, 0, 1, 0, 0};
inline void* WheelGone(BYTE* c, int) { return c; }
inline void WheelStep(BYTE* c, float) {
    RideWheel& w = *reinterpret_cast<RideWheel*>(c);
    AcquireSRWLockShared(&w.lock);
    const RideControls r = w.says;
    ReleaseSRWLockShared(&w.lock);
    WheelSays(c, r);
}
inline void WheelClear(BYTE* c) { WheelSays(c, kHandsOff); }
inline bool WheelBack(const BYTE* c) {
    const BYTE* const v = Rd<const BYTE*>(c, 0x30);
    return Rd<float>(c, 0x08) < 0 && Rd<float>(c, 0x38) < 0.5f && v && Rd<float>(v, 0x518) < 0;
}
inline float WheelBrakes(const BYTE* c) {
    const BYTE* const v = Rd<const BYTE*>(c, 0x30);
    return Rd<float>(c, 0x08) < 0 && Rd<float>(c, 0x38) < 0.5f && v && Rd<float>(v, 0x518) > 0 ? -Rd<float>(c, 0x08) : 0;
}
inline void WheelTold() {}
inline void* g_wheel_ways[] = {reinterpret_cast<void*>(&WheelGone), reinterpret_cast<void*>(&WheelStep), reinterpret_cast<void*>(&WheelClear),
                               reinterpret_cast<void*>(&WheelBack), reinterpret_cast<void*>(&WheelBrakes), reinterpret_cast<void*>(&WheelTold)};
inline bool IsCrewWheel(const void* c);
inline RideLead* CrewLead(int i);
inline void CrewAfterFrame();
inline void CrewStops();
inline void LogCrew();
inline bool HasOurWheel(const BYTE* v) { return Rd<const void*>(v, 0x5C0) == &g_ride_wheel || IsCrewWheel(Rd<const void*>(v, 0x5C0)); }
inline bool TakeWheel(BYTE* v, bool stop) {
    if (!HasOurWheel(v)) return true;
    const RideLock lock(v);
    if (!lock.held) return false;
    if (!HasOurWheel(v)) return true;
    PutAt<void*>(v, 0x5C0, nullptr), PutAt<int>(v, 0x4FC, 0), v[0x505] = 0, PutAt<uint16_t>(v, 0x9E0, static_cast<uint16_t>(Rd<uint16_t>(v, 0x9E0) & ~2));
    SetBits(v, 0x4E8, 0, 0x100);
    if (stop) SetBits(v, 0x4F4, 2, 0x21);
    if (BYTE* const body = Rd<BYTE*>(v, 0x340)) PutAt<uint64_t>(body, 0x438, 0);
    return true;
}
inline bool GiveWheel(BYTE* v, RideWheel& with = g_ride_wheel) {
    const RideLock lock(v);
    const int engine = Rd<int>(v, 0x4E4);
    if (!lock.held || !RideAwake(v) || Rd<int>(v, 0x4FC) || Rd<void*>(v, 0x5C0) || engine == 5 || engine == 6) return false;
    BYTE* const c = reinterpret_cast<BYTE*>(&with);
    with.ways = g_wheel_ways;
    WheelClear(c), PutAt<BYTE*>(c, 0x30, v);
    PutAt<int>(v, 0x4FC, 1), v[0x505] = 2, PutAt<void*>(v, 0x5C0, c), PutAt<uint16_t>(v, 0x9E0, static_cast<uint16_t>(Rd<uint16_t>(v, 0x9E0) | 2));
    SetBits(v, 0x4F0, 0, 0x200), SetBits(v, 0x4F4, 1, 2);
    return true;
}

inline void SquareUp(float* t) {
    const auto unit = [](float* a) {
        const float l = sqrtf(a[0] * a[0] + a[1] * a[1] + a[2] * a[2]);
        for (int i = 0; i < 3 && l > 1e-4f; ++i) a[i] /= l;
    };
    unit(t);
    const float d = t[0] * t[3] + t[1] * t[4] + t[2] * t[5];
    for (int i = 0; i < 3; ++i) t[3 + i] -= d * t[i];
    unit(t + 3);
    t[6] = t[1] * t[5] - t[2] * t[4], t[7] = t[2] * t[3] - t[0] * t[5], t[8] = t[0] * t[4] - t[1] * t[3];
}
inline void TurnBetween(const float* from, const float* to, float* by) {
    by[0] = by[1] = by[2] = 0;
    for (int i = 0; i < 3; ++i) {
        const float *a = from + i * 3, *b = to + i * 3;
        by[0] += (a[1] * b[2] - a[2] * b[1]) / 2, by[1] += (a[2] * b[0] - a[0] * b[2]) / 2, by[2] += (a[0] * b[1] - a[1] * b[0]) / 2;
    }
}
struct LeadOrder {
    alignas(32) BYTE to[0x40];
    float pace[3], whirl[3];
};
inline bool LeadWants(RideLead& l, const BYTE* v, LeadOrder* o) {
    if (l.want != v || g_lead_ride.dead) return false;
    AcquireSRWLockShared(&l.lock);
    const bool is = l.want == v;
    if (is) memcpy(o->to, l.to, 0x40), memcpy(o->pace, l.pace, 12), memcpy(o->whirl, l.whirl, 12);
    ReleaseSRWLockShared(&l.lock);
    return is;
}
inline RideLead* LeadFor(const BYTE* v, LeadOrder* o) {
    if (LeadWants(g_lead_ride, v, o)) return &g_lead_ride;
    for (int i = 0; RideLead* const l = CrewLead(i); ++i)
        if (LeadWants(*l, v, o)) return l;
    return nullptr;
}
inline void LeadThere(RideLead& l, BYTE* v, float dt, const LeadOrder& o) {
    if (!RideAwake(v)) return void(InterlockedIncrement(&l.sleeps));
    alignas(32) BYTE at[0x40] = {};
    memcpy(at, v + 0xE8, 0x3C);
    double me[3], his[3];
    memcpy(me, at, 24), memcpy(his, o.to, 24);
    const double off = Metres(me, his);
    if (!(off < kLeadLost) || !(dt > 0)) return;
    float* const turn = reinterpret_cast<float*>(at + 24);
    const float* const wants = reinterpret_cast<const float*>(o.to + 24);
    alignas(16) float speed[4] = {}, spin[4] = {};
    float by[3];
    TurnBetween(turn, wants, by);
    const bool near_it = off < kLeadGentle && turn[0] * wants[0] + turn[1] * wants[1] + turn[2] * wants[2] > 0.9f && turn[6] * wants[6] + turn[7] * wants[7] + turn[8] * wants[8] > 0.9f;
    const RideLock lock(v);
    BYTE* const body = lock.held ? Rd<BYTE*>(v, 0x348) : nullptr;
    BYTE* const world = body ? Rd<BYTE*>(body, 0x58) : nullptr;
    if (!world) return void(InterlockedIncrement(&l.busy));
    if (near_it) {
        for (int i = 0; i < 3; ++i) speed[i] = o.pace[i] + static_cast<float>(his[i] - me[i]) * kLeadPull, spin[i] = o.whirl[i] + by[i] * kLeadPull;
        Call<void>(kBodySpeed, body, static_cast<float*>(speed));
        uint32_t number = Rd<uint32_t>(body, 0x88);
        if (!body[0x7B]) Call<void>(kSpinOf, Rd<BYTE*>(world, 0x2B0) + 0x1C0, &number, static_cast<float*>(spin));
    } else {
        const float k = dt * 12 < 1 ? dt * 12 : 1;
        for (int i = 0; i < 3; ++i) speed[i] = o.pace[i], me[i] += (his[i] - me[i] - static_cast<double>(o.pace[i] * dt)) * k;
        memcpy(at, me, 24);
        for (int i = 0; i < 6; ++i) turn[i] += (wants[i] - turn[i]) * k;
        SquareUp(turn);
        Call<void>(kBodyPlace, body, static_cast<BYTE*>(at), static_cast<float*>(speed), static_cast<float*>(spin)), InterlockedIncrement(&l.hard);
    }
    InterlockedIncrement(&l.steps);
}
inline void RideInputHook(BYTE* v, float dt) {
    LeadOrder o;
    RideLead* const l = v && !g_echo.off ? LeadFor(v, &o) : nullptr;
    const bool led = l != nullptr;
    if (led) SetBits(v, 0x4F4, 4);
    reinterpret_cast<void (*)(BYTE*, float)>(g_lead_ride.input.call_original)(v, dt);
    if (led) __try {
            LeadThere(*l, v, dt, o);
        } __except (FeatureFault(GetExceptionInformation(), &g_lead_ride.dead, "leading his vehicle")) {
        }
}

inline void BoardRests(BYTE* v, const RideRow& r) {
    double me[3];
    memcpy(me, v + 0xE8, 24);
    if (!RideLeadOn() || !RideAwake(v) || Metres(me, r.place) > kRideAstray) return;
    const RideLock lock(v);
    BYTE* const body = lock.held ? Rd<BYTE*>(v, 0x348) : nullptr;
    if (!body || !Rd<BYTE*>(body, 0x58)) return;
    alignas(32) BYTE at[0x40] = {};
    alignas(16) float speed[4] = {}, spin[4] = {};
    memcpy(at, r.place, 24), memcpy(at + 24, r.turn, 36);
    Call<void>(kBodyPlace, body, static_cast<BYTE*>(at), static_cast<float*>(speed), static_cast<float*>(spin));
}
constexpr size_t kRideOut = 0xB34;
inline void LeadSet(RideLead& l, BYTE* v, const LeadOrder& o) {
    if (!RideAwake(v)) return;
    LARGE_INTEGER now;
    QueryPerformanceCounter(&now);
    double me[3], his[3];
    memcpy(me, v + 0xE8, 24), memcpy(his, o.to, 24);
    const float dt = static_cast<float>(static_cast<double>(now.QuadPart - l.set) / static_cast<double>(g_echo.freq));
    if (l.set_v != v || dt > 0.25f) {
        if (!(Metres(me, his) < kLeadShows)) return;
        for (int i = 0; i < 3; ++i) l.rest[i] = me[i] - his[i];
        l.share = 1;
    } else {
        const float k = dt * 8 < 1 ? 1 - dt * 8 : 0;
        for (double& x : l.rest) x *= k;
        l.share *= k;
    }
    l.set_v = v, l.set = now.QuadPart;
    alignas(32) BYTE at[0x40] = {};
    memcpy(at, o.to, 0x3C);
    for (int i = 0; i < 3; ++i) his[i] += l.rest[i];
    memcpy(at, his, 24);
    if (l.share > 0.01f) {
        float* const turn = reinterpret_cast<float*>(at + 24);
        const float* const was = reinterpret_cast<const float*>(v + 0x100);
        for (int i = 0; i < 6; ++i) turn[i] += (was[i] - turn[i]) * l.share;
        SquareUp(turn);
    }
    alignas(16) float speed[4] = {o.pace[0], o.pace[1], o.pace[2], 0}, spin[4] = {o.whirl[0], o.whirl[1], o.whirl[2], 0};
    BYTE* const body = Rd<BYTE*>(v, 0x348);
    if (!body || !Rd<BYTE*>(body, 0x58)) return;
    Call<void>(kBodyPlace, body, static_cast<BYTE*>(at), static_cast<float*>(speed), static_cast<float*>(spin)), InterlockedIncrement(&l.sets);
}
inline void HeGoesAlong(const BYTE* v);
inline void RideShowsHook(BYTE* mover) {
    BYTE* const v = mover ? Rd<BYTE*>(mover, 0x48) : nullptr;
    LeadOrder o;
    if (RideLead* const l = v && !g_echo.off ? LeadFor(v, &o) : nullptr) __try {
            LeadSet(*l, v, o);
        } __except (FeatureFault(GetExceptionInformation(), &g_lead_ride.dead, "showing his vehicle")) {
        }
    reinterpret_cast<void (*)(BYTE*)>(g_lead_ride.shows.call_original)(mover);
    static volatile LONG along_dead = 0;
    if (kSeat == 1 && v && !g_echo.off && !along_dead) __try {
            HeGoesAlong(v);
        } __except (FeatureFault(GetExceptionInformation(), &along_dead, "what he wears, with his vehicle")) {
        }
}

inline void LeadShow(RideLead& l, bool real) {
    l.shown = real, l.cover = real ? l.piece : -1;
    if (l.hidden == !real) return;
    l.hidden = !real;
    SetBits(l.v, 0x4E8, real ? 0 : 0x20, real ? 0x20 : 0);
    Call<void>(kShowEntity, l.v, static_cast<uint8_t>(real));
}
inline void TwinBack(RideTwin& t) {
    if (!t.e) return;
    if (RideAlive(t.e, t.weak)) Call<void>(kKeepHidden, static_cast<BYTE*>(t.e), static_cast<uint8_t>(0));
    t.e = nullptr, SetWeak(&t.weak, nullptr);
}
inline void TwinsOf(RideLead& l, BYTE* parent, int depth, bool (&kept)[ARRAYSIZE(g_ride_twins)]) {
    BYTE* c = Rd<BYTE*>(parent, 0x88);
    for (int i = 0; c && i < 64; ++i, c = Rd<BYTE*>(c, 0x90)) {
        if (c == g_echo.sam_entity || c == g_body.entity) continue;
        if (depth < 3) TwinsOf(l, c, depth + 1, kept);
        BYTE *const m = ModelOf(c), *const res = m ? Rd<BYTE*>(m, 0x30) : nullptr;
        if (!res) continue;
        int has = -1, room = -1;
        for (int k = 0; k < static_cast<int>(ARRAYSIZE(g_ride_twins)); ++k)
            if (g_ride_twins[k].e == c) has = k;
            else if (!g_ride_twins[k].e && room < 0) room = k;
        const bool visible = (Rd<uint64_t>(c, 0x98) & 6) == 2;
        if (has < 0 && (!visible || room < 0)) continue;
        const Id id = IdOf(res);
        double at[3], his[3];
        float turn[9];
        Relative(l.v + 0xE8, c + 0xE8, at, turn);
        for (const Piece& q : g_items.piece) {
            if (!q.used || !q.entity || q.ride || q.loose || !q.drawn || !q.set || !(q.model_res == id) || !PieceAlive(q)) continue;
            Relative(l.at, q.place, his, turn);
            if (!(Metres(at, his) < kTwinNear)) continue;
            if (has < 0) has = room, SetWeak(&g_ride_twins[has].weak, c), g_ride_twins[has].e = c, ++g_twins_hidden;
            if (visible) Call<void>(kKeepHidden, c, static_cast<uint8_t>(1));
            kept[has] = true;
            break;
        }
    }
}
inline void RideTwinsStep(RideLead& l) {
    bool kept[ARRAYSIZE(g_ride_twins)] = {};
    if (l.v && l.shown && !BrokenOnPurpose(kBreakTwins)) TwinsOf(l, l.v, 0, kept);
    for (int k = 0; k < static_cast<int>(ARRAYSIZE(g_ride_twins)); ++k)
        if (!kept[k]) TwinBack(g_ride_twins[k]);
}
inline void RideLeadEnds(RideLead& l) {
    for (RideTwin& t : g_ride_twins) TwinBack(t);
    if (!l.v) return;
    AcquireSRWLockExclusive(&l.lock);
    l.want = nullptr;
    ReleaseSRWLockExclusive(&l.lock);
    if (RideAlive(l.v, l.weak)) {
        for (int i = 0; i < 1000 && !TakeWheel(l.v, true); ++i) Sleep(0);
        if (l.hidden) LeadShow(l, true);
    }
    SetWeak(&l.weak, nullptr), l.v = nullptr, l.number = 0, l.shown = l.hidden = l.mine = false, l.cover = l.piece = -1;
}
inline RideControls RideControlsOfHis();
inline void RideLeadStops() { RideLeadEnds(g_lead_ride), CrewStops(); }
inline bool RideIsLed(const BYTE* v) { return v && g_lead_ride.v == v && RideLeadOn(); }
inline bool RideCanLead(const RideRow& r) { return RideLeadOn() && RideWeKnow(r.type); }

inline void LeadPace(RideLead& l, const double* at, const float* turn, LONG64 now) {
    const double dt = l.then ? static_cast<double>(now - l.then) / static_cast<double>(g_echo.freq) : 0;
    if (dt > 0 && dt < 0.5 && Metres(at, l.was) < 20) {
        const float k = static_cast<float>(dt / (dt + 0.04));
        float by[3];
        TurnBetween(l.was_turn, turn, by);
        for (int i = 0; i < 3; ++i) l.speed[i] += (static_cast<float>((at[i] - l.was[i]) / dt) - l.speed[i]) * k, l.spin[i] += (by[i] / static_cast<float>(dt) - l.spin[i]) * k;
    } else memset(l.speed, 0, sizeof(l.speed)), memset(l.spin, 0, sizeof(l.spin));
    memcpy(l.was, at, 24), memcpy(l.was_turn, turn, 36), l.then = now;
    memset(l.at, 0, sizeof(l.at)), memcpy(l.at, at, 24), memcpy(l.at + 24, turn, 36);
    AcquireSRWLockExclusive(&l.lock);
    l.want = l.v, memcpy(l.to, l.at, 0x40), memcpy(l.pace, l.speed, 12), memcpy(l.whirl, l.spin, 12);
    ReleaseSRWLockExclusive(&l.lock);
}
inline BYTE* CrewOfHisSam(const RidesIn& in, int* copy);
inline int CrewNumber(const BYTE* v);
inline BYTE* CrewNumbered(int number);
inline void RideLeadStep(const RidesIn& in) {
    RideLead& l = g_lead_ride;
    if (!RideLeadOn()) return;
    const auto since = [&](LONG64 t) { return static_cast<double>(in.now - t) / static_cast<double>(g_echo.freq); };
    BYTE* v = nullptr;
    int copy = -1;
    const RideRow* r = nullptr;
    bool mine = false;
    for (int i = 0; i < kRideRows && !v; ++i) {
        const RideRow& a = g_his_rides.row[i];
        if (!a.number || a.how != kRideDriven || !in.plays || !RideCanLead(a)) continue;
        copy = -1;
        for (int k = 0; k < in.copies; ++k)
            if (in.copy[k] == a.piece) copy = k;
        if (copy < 0) continue;
        const RideStand& s = g_his_rides.stand[i];
        if (a.of >> ds2more::kRideOwner) v = static_cast<BYTE*>(ds2more::NamedRide(a.of));
        else if (RideIsMine(g_his_rides, i)) {
            for (const RideMine& m : g_my_rides.ride)
                if (RideIsThis(g_his_rides, i, m) && m.lent && RideAlive(m.v, m.weak)) v = m.v, mine = true;
        } else if (s.state == kRideStands && s.number == a.number && RideAlive(s.v, s.weak)) v = s.v;
        if (v && (v == in.my_ride || (SomebodyRides(v) && !RidesAlong(v)))) v = nullptr;
        if (v) r = &a;
    }
    if (!v) r = nullptr, copy = -1, v = CrewOfHisSam(in, &copy), mine = v != nullptr;
    if (l.v && (l.v != v || !RideAlive(l.v, l.weak))) RideLeadEnds(l);
    if (!v) return;
    double at[3];
    memcpy(at, in.copy_at[copy], 24);
    if (!l.v) {
        l.v = v, SetWeak(&l.weak, v), l.mine = mine, l.number = r ? r->number : CrewNumber(v), l.then = 0, l.put = 0, l.given = 0, l.worst = 0, ++l.began;
        l.hidden = (Rd<uint32_t>(v, 0x4E8) & 0x20) != 0, memset(l.speed, 0, sizeof(l.speed));
    }
    l.piece = r ? r->piece : in.copy[copy];
    LeadPace(l, at, in.copy_turn[copy], in.now);
    double here[3];
    memcpy(here, v + 0xE8, 24);
    l.off = Metres(here, at);
    const bool awake = RideAwake(v);
    if (l.off > kLeadLost && since(l.put) > 1) {
        alignas(32) BYTE to[0x40];
        memcpy(to, l.at, 0x40), l.put = in.now, ++l.puts;
        Call<void>(kRideMove, v, static_cast<BYTE*>(to), 0, static_cast<uint16_t>(0xFFFF));
    }
    LeadShow(l, awake && l.off < kLeadShows);
    RideTwinsStep(l);
    if (l.shown && l.off > l.worst) l.worst = l.off;
    AcquireSRWLockExclusive(&g_ride_wheel.lock);
    g_ride_wheel.says = RideControlsOfHis();
    ReleaseSRWLockExclusive(&g_ride_wheel.lock);
    if (RidesAlong(v)) return;
    if (!HasOurWheel(v) && since(l.given) > 1) l.given = in.now, l.engines += GiveWheel(v), l.wheel_open = false;
    if (!HasOurWheel(v)) return;
    const bool open = RideSeatFree(v);
    if (open != l.wheel_open)
        if (const RideLock lock(v); lock.held && HasOurWheel(v)) PutAt<int>(v, 0x4FC, open ? 0 : 1), l.wheel_open = open;
}

inline void HeGoes(const BYTE* from, const BYTE* to) {
    alignas(32) BYTE out[0x40];
    double at[3];
    float turn[9];
    const auto go = [&](BYTE* e, const BYTE* was) {
        Relative(from, was, at, turn);
        memset(out, 0, sizeof(out)), Attach(to, at, turn, out);
        if (SanePlace(reinterpret_cast<const double*>(out))) Call<void>(kPlaceEntity, e, static_cast<const void*>(out));
    };
    if (g_body.entity && !g_body.leaving) go(static_cast<BYTE*>(g_body.entity), g_body.spot);
    for (Piece& q : g_items.piece)
        if (q.used && q.entity && q.shown && q.set && !q.ride && !q.loose && PieceAlive(q)) go(q.entity, q.place);
}
inline bool SeatAfter();
inline bool SeatCarries(const BYTE* v);
inline void HeGoesAlong(const BYTE* v) {
    RideLead& l = g_lead_ride;
    if (!g_two_pcs || !g_echo.sam_entity || SeatCarries(v) || v != l.v || !RideLeadOn() || !l.shown || !RideAlive(l.v, l.weak)) return;
    alignas(16) BYTE now[0x40] = {};
    memcpy(now, v + 0xE8, 0x3C), HeGoes(l.at, now);
}
inline void AfterFrame() {
    RideLead& l = g_lead_ride;
    if (!g_two_pcs || g_echo.off || !g_echo.sam_entity || SeatAfter()) return;
    if (!RideLeadOn() || !l.shown || !RideAlive(l.v, l.weak)) return;
    alignas(16) BYTE now[0x40] = {};
    memcpy(now, l.v + 0xE8, 0x3C), HeGoes(l.at, now), ++l.moved;
}
#ifdef DS2COOP_HIDDEN
inline void FrameTrace() {
    static FILE* out = nullptr;
    static wchar_t path[MAX_PATH] = {};
    if (!path[0]) {
        HiddenFileName(nullptr, path, MAX_PATH);
        wchar_t* const slash = wcsrchr(path, L'\\');
        if (!slash) return;
        wcscpy_s(slash + 1, 40, L"ds2coop\\frames.csv");
    }
    const RideLead& l = g_lead_ride;
    const BYTE* const sam = static_cast<const BYTE*>(g_echo.sam_entity);
    if (!sam || g_echo.off || !(l.v || g_items.my_ride)) return;
    const BYTE* const in = Rd<const BYTE*>(sam, 0x80);
    const BYTE* v = l.v ? l.v : in && IsRide(in) ? in : nullptr;
    for (const Piece& q : g_items.piece)
        if (!v && q.used && q.ride && q.shown && PieceAlive(q)) v = q.entity;
    if (!v) return;
    if (!out && (out = _wfsopen(path, L"w", 0x40)) == nullptr) return;
    static int n = 0;
    LARGE_INTEGER now;
    QueryPerformanceCounter(&now);
    const double *a = reinterpret_cast<const double*>(v + 0xE8), *b = reinterpret_cast<const double*>(sam + 0xE8), *c = g_body.entity ? reinterpret_cast<const double*>(static_cast<BYTE*>(g_body.entity) + 0xE8) : b,
                 *w = reinterpret_cast<const double*>(l.at);
    const float* const t = reinterpret_cast<const float*>(v + 0x100);
    const float* const u = reinterpret_cast<const float*>(l.at + 24);
    fprintf(out, "%.3f,%d,%d,%d,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f\n", 1000.0 * static_cast<double>(now.QuadPart) / static_cast<double>(g_echo.freq), l.v != nullptr, l.shown, in == v, a[0], a[1], a[2],
            l.v ? w[0] : 0, l.v ? w[1] : 0, l.v ? w[2] : 0, b[0], b[1], b[2], c[0], c[1], c[2], t[3], t[4], t[5], t[2], l.v ? u[3] : 0, l.v ? u[4] : 0, l.v ? u[5] : 0, l.v ? u[2] : 0);
    if (++n % 60 == 0) fflush(out);
}
#endif
inline void FrameHook(void* app) {
    reinterpret_cast<void (*)(void*)>(g_lead_ride.frame.call_original)(app);
    Guarded(&g_lead_ride.after_dead, "he goes with his vehicle", [] { AfterFrame(), CrewAfterFrame(); });
#ifdef DS2COOP_HIDDEN
    static volatile LONG trace_dead = 0;
    if (kSeat == 1 && !g_echo.on_title) Guarded(&trace_dead, "the frames of a test", [] { FrameTrace(); });
#endif
}

inline void PrepareRideLead(NearPage& page) {
    static const struct { uint32_t at; BYTE n, bytes[20]; } known[] = {
        {kRideInput, 16, {0x40, 0x57, 0x48, 0x81, 0xEC, 0xB0, 0x00, 0x00, 0x00, 0xC5, 0xF8, 0x29, 0x74, 0x24, 0x70, 0x48}},
        {kBodyPlace, 12, {0x40, 0x53, 0x48, 0x81, 0xEC, 0xC0, 0x01, 0x00, 0x00, 0x48, 0x8B, 0x05}},
        {kBodySpeed, 12, {0x48, 0x83, 0xEC, 0x38, 0x80, 0x79, 0x7B, 0x00, 0x75, 0x3C, 0x4C, 0x8B}},
        {kRideShows, 16, {0x48, 0x89, 0x5C, 0x24, 0x08, 0x48, 0x89, 0x6C, 0x24, 0x10, 0x48, 0x89, 0x74, 0x24, 0x18, 0x57}},
        {kGameFrame, 15, {0x48, 0x89, 0x4C, 0x24, 0x08, 0x53, 0x55, 0x56, 0x57, 0x41, 0x56, 0x48, 0x83, 0xEC, 0x50}},
    };
    bool same = g_rides.on;
    for (const auto& k : known) same = same && !memcmp(g_echo.base + k.at, k.bytes, k.n);
    g_lead_ride.on = same && g_lead_ride.input.Prepare(page, g_echo.base + kRideInput, reinterpret_cast<const void*>(&RideInputHook), 9) &&
                     g_lead_ride.shows.Prepare(page, g_echo.base + kRideShows, reinterpret_cast<const void*>(&RideShowsHook), 5) &&
                     g_lead_ride.frame.Prepare(page, g_echo.base + kGameFrame, reinterpret_cast<const void*>(&FrameHook), 5);
}
inline void OpenRideLead() {
    if (g_lead_ride.on) g_lead_ride.on = g_rides.on && g_lead_ride.input.Enable() && g_lead_ride.shows.Enable() && g_lead_ride.frame.Enable();
}
inline void LogRideLead() {
    const RideLead& l = g_lead_ride;
    if (!g_log_now || !g_two_pcs) return;
    LogCrew();
    g_log_now("his vehicle, a real one here: %s | now %s%s, %.2f m from the picture (worst %.2f) | parts of it hidden for his %d, silent %ld | begun %d, put there anew %d, engines %d, steps %ld (put %ld), set %ld, asleep %ld, busy %ld | he went with it %d frames%s",
              !l.on ? "OFF (the game's code differs)" : l.dead ? "OFF AFTER A FAULT" : "on", !l.v ? "none" : l.shown ? "led and seen" : "led, the picture is seen", l.mine ? ", one of mine" : "", l.off, l.worst, g_twins_hidden, g_twins_silent, l.began,
              l.puts, l.engines, l.steps, l.hard, l.sets, l.sleeps, l.busy, l.moved, l.after_dead ? ", OFF AFTER A FAULT" : "");
}

}
