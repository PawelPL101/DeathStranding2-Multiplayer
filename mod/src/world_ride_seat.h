#pragma once

namespace ds2coop {

constexpr int kSeatTable = 40;
constexpr uint32_t kCanRide = 0xEDD4B0;
constexpr uint32_t kSideOn = 0xF9B4C0;
constexpr uint32_t kSideOff = 0x100FF80;
constexpr uint32_t kOffStep = 0xF97BD0;
constexpr float kSeatLeaps = 2;
constexpr float kSeatRolls = 0.4f;
constexpr uint32_t kDrives = 0x1F4E8B0;
constexpr uint32_t kGetOffNow = 0xD9B7C0;
constexpr uint32_t kPlayerSystem = 0x623E9C8;
constexpr double kSeatSlow = 1.5;
constexpr float kSeatBeside = -0.8f;
constexpr double kSeatClimbs = 2.6;
constexpr double kSeatAlone = 0.4;

struct SeatRow {
    int live, to;
    int along;
    int leads;
    int drives;
    RideControls says;
    float at[3], turn[9];
};
static_assert(sizeof(SeatRow) == 92, "sent as it lies here");
constexpr Field kSeatSent[] = {{0, static_cast<int>(sizeof(SeatRow)), false}};
struct HisSeat {
    SeatRow row = {};
    volatile LONG refused = 0;
};
struct Seats {
    bool on = false;
    volatile LONG dead = 0;
    Detour can, side_on, side_off, drives, off_step, view, may_off;
    double view_raw[3] = {}, view_truck[3] = {}, view_by[3] = {};
    LONG64 view_of = 0;
    int view_carried = 0;
    float view_most = 0;
    SeatRow mine = {};
    BYTE* volatile truck = nullptr;
    BYTE *volatile mover = nullptr, *volatile wheel = nullptr;
    volatile LONG64 in_at = 0, out_at = 0;
    LONG64 alone = 0, ordered = 0;
    volatile LONG hands = 0;
    SRWLOCK lock = SRWLOCK_INIT;
    RideControls own = {0, 0, 0, 1, 0, 0};
    volatile LONG company = 0;
    BYTE* carrier = nullptr;
    WeakPtr truck_weak, carrier_weak;
    int gone = 0;
    bool others = false;
    LONG64 seen_at = 0, since = 0;
    float at[3] = {}, turn[9] = {};
    int times = 0, sent_out = 0, carried = 0, given = 0;
    volatile LONG asked = 0, no = 0, posed = 0;
    LONG64 sat_since = 0;
    double longest = 0;
    bool leaps = false;
    volatile float climbed = 0;
    float side = 0;
    int beside = 0, told = 0;
    LONG64 told_at = 0;
    int leapt = 0, freed = 0, tumbled = 0, fronts = 0;
    volatile bool front = false;
    volatile LONG waits = 0, waited = 0;
};
inline HisSeat g_his_seat;
inline Seats g_seats;
inline BYTE* SeatTruck() {
    BYTE* const v = g_seats.truck;
    return v && (BrokenOnPurpose(kBreakSeatGuard) || RideAlive(v, g_seats.truck_weak)) ? v : nullptr;
}
inline BYTE* SeatCarrier() {
    BYTE* const v = g_seats.carrier;
    return v && (BrokenOnPurpose(kBreakSeatGuard) || RideAlive(v, g_seats.carrier_weak)) ? v : nullptr;
}
inline void SeatIs(BYTE* v) { g_seats.truck = nullptr, SetWeak(&g_seats.truck_weak, v), MemoryBarrier(), g_seats.truck = v; }
inline void CarrierIs(BYTE* v) {
    if (v == g_seats.carrier && (!v || SeatCarrier())) return;
    g_seats.carrier = nullptr, SetWeak(&g_seats.carrier_weak, v), MemoryBarrier(), g_seats.carrier = v;
}

inline bool GoodSeat(const SeatRow& r) {
    bool good = r.live == 1 && r.to >= 0 && r.along >= 0 && r.leads >= 0 && r.drives >= 0;
    for (const float f : {r.says.accel, r.says.lean, r.says.steer, r.says.scale, r.says.throttle}) good = good && Finite(f) && fabsf(f) <= 10;
    for (const float f : r.at) good = good && Finite(f) && fabsf(f) < 20;
    for (const float f : r.turn) good = good && Finite(f) && fabsf(f) < 1.1f;
    return good;
}
inline void SetSeatTableAt(Tables* all, SeatRow* row, HisSeat* with) {
    if (!row || all->tables != kSeatTable) return;
    Table& t = all->table[kSeatTable];
    all->tables = kSeatTable + 1;
    t.first = reinterpret_cast<BYTE*>(row), t.stride = sizeof(SeatRow), t.slots = 1, t.field = kSeatSent, t.fields = 1, t.with = with;
    t.live = [](const Table&, const BYTE* e, int, uint64_t* key) { return *key = 1, As<SeatRow>(e).live != 0; };
    t.begin = t.end = [](const Table&, BYTE* e) { As<SeatRow>(e) = {}; };
    t.good = [](const Table& tb, const BYTE* e) {
        const bool good = GoodSeat(As<SeatRow>(e));
        if (!good && tb.with) InterlockedIncrement(&static_cast<HisSeat*>(tb.with)->refused);
        return good;
    };
    t.ready = [](const Table&, BYTE*, uint64_t) {};
}
inline void SetSeatTable(Tables* all, const TableSet& in) {
    if (in.shells == g_shots.his) SetSeatTableAt(all, &g_his_seat.row, &g_his_seat);
    else if (g_net.mine.shells && in.shells == g_net.mine.shells) SetSeatTableAt(all, &g_seats.mine, nullptr);
}

inline double SeatSeconds(LONG64 from, LONG64 to) { return static_cast<double>(to - from) / static_cast<double>(g_echo.freq); }
inline bool SeatOn() { return g_seats.on && !g_seats.dead && !g_echo.off && g_two_pcs; }
inline bool RidesAlong(const BYTE* v) { return v && (SeatTruck() == v || ds2more::RideAsk(&ds2more::Rides::along, kSeat, v)); }
inline bool SeatHolds() { return SeatTruck() != nullptr; }
inline RideControls RideControlsOfHis() { return g_his_seat.row.live && g_his_seat.row.drives == g_lead_ride.number && g_lead_ride.number ? g_his_seat.row.says : kHandsOff; }
inline bool RideSeatFree(const BYTE* v) {
    const RideLead& l = g_lead_ride;
    return SeatOn() && RideIsLed(v) && l.shown && l.number > 0 && Rd<int>(v, 0x490) == 1 && !SomebodyRides(v) && !ds2more::RideAsk(&ds2more::Rides::sits, kSeat, v) &&
           l.speed[0] * l.speed[0] + l.speed[1] * l.speed[1] + l.speed[2] * l.speed[2] < static_cast<float>(kSeatSlow * kSeatSlow);
}
inline bool RideSoundsThere() {
    return SeatOn() && g_his_seat.row.live && g_his_seat.row.leads && g_his_seat.row.leads == g_seats.mine.drives;
}

inline bool CanRideHook(BYTE* player, BYTE* v) {
    if (SeatOn() && RideIsLed(v)) {
        InterlockedIncrement(&g_seats.asked);
        if (!RideSeatFree(v)) return InterlockedIncrement(&g_seats.no), false;
    }
    return reinterpret_cast<bool (*)(BYTE*, BYTE*)>(g_seats.can.call_original)(player, v);
}
inline void SeatBegins(BYTE* state, BYTE* v) {
    Seats& s = g_seats;
    BYTE* const way = Rd<BYTE*>(state, 0xB0);
    s.mover = way ? Rd<BYTE*>(way, 8) : nullptr, s.wheel = Rd<BYTE*>(v, 0x5C0), s.in_at = Clock(), s.out_at = 0, s.alone = s.ordered = 0;
    ++s.times;
    SeatIs(v);
}
inline uint64_t SideOnHook(BYTE* state, BYTE* v) {
    uint64_t side = reinterpret_cast<uint64_t (*)(BYTE*, BYTE*)>(g_seats.side_on.call_original)(state, v);
    if (SeatOn() && RideIsLed(v)) __try {
            SeatBegins(state, v), g_seats.front = (side & 0xFF) == 2;
            if (!g_seats.front) side = 0;
            else ++g_seats.fronts;
        } __except (FeatureFault(GetExceptionInformation(), &g_seats.dead, "the second seat")) {
        }
    return side;
}
constexpr uint32_t kMayGetOff = 0xF93A30;
inline bool MayGetOffHook(BYTE* state) {
    if (SeatOn() && !BrokenOnPurpose(kBreakSeatOff)) __try {
            if (BYTE* const truck = SeatTruck()) PutAt<float>(truck, kRideOut, 0);
        } __except (FeatureFault(GetExceptionInformation(), &g_seats.dead, "getting off beside him")) {
        }
    return reinterpret_cast<bool (*)(BYTE*)>(g_seats.may_off.call_original)(state);
}
inline float LedSpeed() {
    const float* const p = g_lead_ride.speed;
    return sqrtf(p[0] * p[0] + p[1] * p[1] + p[2] * p[2]);
}
inline uint64_t SideOffHook(BYTE* plugin) {
    const auto way = reinterpret_cast<uint64_t (*)(BYTE*)>(g_seats.side_off.call_original);
    const bool along = SeatTruck() != nullptr;
    BYTE* const system = SeatOn() && (along || g_seats.company) ? Global(kPlayerSystem) : nullptr;
    if (along) g_seats.climbed = 0, g_seats.out_at = Clock(), g_seats.leaps = LedSpeed() > kSeatLeaps, g_seats.leapt += g_seats.leaps;
    if (!system) return way(plugin);
    const BYTE ordered = system[0x2264BC];
    const int side = Rd<int>(system, 0x2264C0);
    system[0x2264BC] = 1, PutAt<int>(system, 0x2264C0, along ? 0 : 1);
    const uint64_t is = way(plugin);
    system[0x2264BC] = ordered, PutAt<int>(system, 0x2264C0, side);
    return is;
}
constexpr uint32_t kAskFall = 0xFD5090;
constexpr float kSeatTumbles = 5;
inline void SeatTumble(BYTE* state) {
    static uint64_t nobody = ~0ull;
    static const BYTE begins[] = {0x40, 0x53, 0x48, 0x83, 0xEC, 0x30};
    BYTE* const plugins = Rd<BYTE*>(state, 0x80);
    BYTE* const falls = plugins ? Rd<BYTE*>(plugins, 0x38) : nullptr;
    if (!falls || Rd<const BYTE*>(falls, 0x30) != g_echo.sam_entity || memcmp(g_echo.base + kAskFall, begins, sizeof(begins))) return;
    Call<void>(kAskFall, falls, 2u, static_cast<const void*>(static_cast<const BYTE*>(g_echo.sam_entity) + 0xE8), 0.f, 0.f, &nobody), ++g_seats.tumbled;
}
inline void OffStepHook(BYTE* state, float dt) {
    reinterpret_cast<void (*)(BYTE*, float)>(g_seats.off_step.call_original)(state, dt);
    Seats& s = g_seats;
    if (!SeatOn() || !(LedSpeed() > kSeatRolls)) return;
    __try {
        const BYTE* const truck = SeatTruck();
        if (!truck) return;
        double at[3];
        float turn[9];
        Relative(truck + 0xE8, static_cast<const BYTE*>(g_echo.sam_entity) + 0xE8, at, turn);
        if (!(Rd<float>(state, 0x180) > 1) || !(fabs(at[0]) > 1.7) || !(at[2] < 1.1)) return;
        if (s.leaps && LedSpeed() > kSeatTumbles && !Rd<BYTE*>(state, 0x88)[0x0A]) SeatTumble(state);
        Rd<BYTE*>(state, 0x88)[0x0A] = 1, s.freed += !Rd<BYTE*>(state, 0x190)[0x18C], Rd<BYTE*>(state, 0x190)[0x18C] = 1;
    } __except (FeatureFault(GetExceptionInformation(), &s.dead, "letting go of the vehicle")) {
    }
}
inline void DrivesHook(BYTE* wheel, float dt) {
    Seats& s = g_seats;
    if (BYTE* const truck = wheel == s.wheel && SeatOn() ? SeatTruck() : nullptr) {
        AcquireSRWLockShared(&g_ride_wheel.lock);
        const RideControls his = RideIsLed(truck) ? g_ride_wheel.says : kHandsOff;
        ReleaseSRWLockShared(&g_ride_wheel.lock);
        return WheelSays(wheel, his);
    }
    reinterpret_cast<void (*)(BYTE*, float)>(s.drives.call_original)(wheel, dt);
    AcquireSRWLockExclusive(&s.lock);
    if (s.waits) WheelSays(wheel, kHandsOff), InterlockedIncrement(&s.waited);
    s.own = WheelHeard(wheel);
    ReleaseSRWLockExclusive(&s.lock);
}

struct SeatBones {
    const BYTE* skeleton;
    int upper[2], thigh[2];
};
inline SeatBones g_seat_bones;
inline bool FindSeatBones(SeatBones& b, const BYTE* skeleton) {
    if (!skeleton) return false;
    if (b.skeleton == skeleton) return b.upper[0] >= 0;
    const BYTE* const bone = Rd<const BYTE*>(skeleton, 0x38);
    b = {skeleton, {-1, -1}, {-1, -1}};
    for (int j = 0; bone && j < kJoints; ++j) {
        const char* const name = Rd<const char*>(bone, static_cast<size_t>(j) * 0x20 + 0x10);
        for (int side = 0; name && side < 2; ++side) {
            if (!strncmp(name, side ? "JNT_R_B_001" : "JNT_L_B_001", 11)) b.upper[side] = j;
            if (!strncmp(name, side ? "JNT_R_B_101" : "JNT_L_B_101", 11)) b.thigh[side] = j;
        }
    }
    static int told = 0;
    if (told++ < 2) Event("second seat: joints: arms %d %d, legs %d %d", b.upper[0], b.upper[1], b.thigh[0], b.thigh[1]);
    if (b.upper[0] < 0 || b.upper[1] < 0 || b.thigh[0] < 0 || b.thigh[1] < 0) b.upper[0] = -1;
    return b.upper[0] >= 0;
}
struct SeatSide {
    const BYTE* model = nullptr;
    int joints = 0, n = 0, at[8] = {};
    bool known = false;
    LONG64 still = 0;
    BYTE was[8][kJointBytes] = {}, last[8][kJointBytes] = {};
};
inline SeatSide g_seat_side;
inline int g_seat_side_kept = 0;
inline void SeatHisKept(void* any) {
    BYTE *const model = static_cast<BYTE*>(any), *const v = g_lead_ride.v;
    if (!v || !g_seats.on || g_seats.dead || Rd<BYTE*>(v, 0xC8) != model || Rd<int>(v, 0x490) != 1) return;
    BYTE* const pose = PoseOf(model);
    const int count = JointCount(pose);
    if (count <= 0 || count > kJoints) return;
    SeatSide& s = g_seat_side;
    if (s.model != model || s.joints != count) {
        static constexpr const char* kHis[] = {"JNT_R_B_010_Hood", "JNT_R_B_010_SeatArmRoot", "JNT_R_B_020_SeatArmRotate", "JNT_R_B_030_SeatRotate", "JNT_R_B_041_Thighs", "JNT_R_B_040_Backrest"};
        s.model = model, s.joints = count, s.n = 0, s.known = false;
        const BYTE *const skeleton = Rd<const BYTE*>(pose, 0x20), *const bone = skeleton ? Rd<const BYTE*>(skeleton, 0x38) : nullptr;
        for (int j = 0; bone && j < count; ++j) {
            const char* const name = Rd<const char*>(bone, static_cast<size_t>(j) * 0x20 + 0x10);
            for (const char* his : kHis)
                if (name && s.n < 8 && !strncmp(name, his, strlen(his))) s.at[s.n++] = j;
        }
    }
    if (!s.n) return;
    BYTE* const joint = Rd<BYTE*>(pose, 0x30);
    if (SeatTruck() != v) {
        float moved = 0;
        for (int i = 0; i < s.n; ++i) {
            const float *const now = reinterpret_cast<const float*>(joint + static_cast<size_t>(s.at[i]) * kJointBytes), *const was = reinterpret_cast<const float*>(s.last[i]);
            for (int k = 0; k < 7; ++k) moved = fmaxf(moved, fabsf(now[k] - was[k]));
            memcpy(s.last[i], now, kJointBytes);
        }
        if (!(moved < 0.002f)) s.still = Clock();
        else if (SeatSeconds(s.still, Clock()) > 0.5) memcpy(s.was, s.last, sizeof(s.was)), s.known = true;
    } else if (s.known && RideIsLed(v) && !BrokenOnPurpose(kBreakHisSide)) {
        for (int i = 0; i < s.n; ++i) memcpy(joint + static_cast<size_t>(s.at[i]) * kJointBytes, s.was[i], kJointBytes);
        Call<void>(kBuildModelSpace, pose, 0, count);
        ++g_seat_side_kept;
    }
}
inline void SeatHisStays(void* any) {
    static volatile LONG dead = 0;
    if (dead) return;
    __try {
        SeatHisKept(any);
    } __except (FeatureFault(GetExceptionInformation(), &dead, "his side of the truck")) {
    }
}
inline float SeatHurries(float dt) {
    Seats& s = g_seats;
    if (!s.truck || !s.out_at || !(dt > 0)) return dt;
    const float t = s.climbed, pace = t < 0.2f || t > 4.5f ? 1.f : t < 2.5f ? 2.f : s.leaps ? 1.6f : 1.25f;
    s.climbed = t + dt * pace;
    return dt * pace;
}
inline void SeatSits(void*) {}

inline void SeatTidy() {
    Seats& s = g_seats;
    SeatIs(nullptr), CarrierIs(nullptr), s.mover = s.wheel = nullptr, s.mine = {};
    InterlockedExchange(&s.hands, 0), InterlockedExchange(&s.company, 0), InterlockedExchange(&s.waits, 0);
}
inline float SeatEased(double since, double from, double to) {
    const double u = since <= from ? 0 : since >= to ? 1 : (since - from) / (to - from);
    return static_cast<float>(u * u * (3 - 2 * u));
}
inline bool SeatTruckStays(const BYTE* truck) {
    if (BrokenOnPurpose(kBreakStays)) return false;
    for (int i = 0; i < kRideRows; ++i)
        if (const RideStand& t = g_his_rides.stand[i]; t.v == truck) return t.number && g_his_rides.row[i].number == t.number && g_his_rides.row[i].how != kRideAway;
    return true;
}
inline void SeatAlong(Seats& s, const BYTE* sam, bool stays, LONG64 now) {
    BYTE* const truck = SeatTruck();
    if (!truck) {
        if (s.truck) SeatIs(nullptr), s.mover = s.wheel = nullptr, s.beside = 0, ++s.gone, Event("second seat: the truck is gone from under him: he stands and plays on");
        return void(InterlockedExchange(&s.hands, 0));
    }
    const double in_for = SeatSeconds(s.in_at, now), out_for = s.out_at ? SeatSeconds(s.out_at, now) : 0;
    if (Rd<BYTE*>(sam, 0x80) != truck && (in_for > 1 || s.out_at)) {
        if (in_for > s.longest) s.longest = in_for;
        Event("second seat: my Sam is out again after %.1f s", in_for);
        SeatIs(nullptr), s.mover = s.wheel = nullptr;
        return void(InterlockedExchange(&s.hands, 0));
    }
    if (BYTE* const m = s.mover; m && (m[0x7F0] == 1 || m[0x7F0] == 2)) {
        double at[3];
        float turn[9];
        Relative(truck + 0xE8, sam + 0xE8, at, turn);
        const float now_beside = Rd<float>(m, 0x870), games = static_cast<float>(at[0]) - now_beside;
        if (!s.out_at) s.side = static_cast<float>(at[0]);
        PutAt<float>(m, 0x870, !s.out_at ? kSeatBeside * (s.front ? SeatEased(in_for, 0, 0.8) : SeatEased(in_for, 0.6, 1.8)) : s.side - games < 0 ? s.side - games : 0);
    }
    InterlockedExchange(&s.hands, static_cast<LONG>(1000 * (s.out_at ? 1 - SeatEased(out_for, 0, 0.3) : SeatEased(in_for, 1.5, 2.3))));
    if (stays && (RideIsLed(truck) || SeatTruckStays(truck))) s.alone = 0;
    else if (!s.alone) s.alone = now;
    else if (SeatSeconds(s.alone, now) > kSeatAlone && !s.out_at && in_for > 2.5 && SeatSeconds(s.ordered, now) > 1) s.ordered = now, ++s.sent_out, Call<void>(kGetOffNow);
}
inline BYTE* SeatNamed(int name) { return name >> 30 == 1 ? CrewNumbered(name) : static_cast<BYTE*>(ds2more::NamedRide(name)); }
inline void SeatStep(bool world, BYTE* sam, bool) {
    Seats& s = g_seats;
    if (!s.on) return;
    if (!s.dead) Guarded(&s.dead, "the second seat", [&] {
        const SkyIn line = SkyInNow(world && g_echo.sam_model);
        const LONG64 now = Clock();
        if (!line.world || !sam) return SeatTidy();
        const bool calm = g_two_pcs && !(g_echo.s.bits0 & kLeaveBits);
        SeatAlong(s, sam, line.open && g_leave.phase == LeavePhase::Idle, now);
        s.mine.live = calm, s.mine.leads = g_lead_ride.shown && g_lead_ride.number > 0 ? g_lead_ride.number : 0, s.beside = !s.truck ? 0 : RideIsLed(s.truck) && g_lead_ride.number > 0 ? g_lead_ride.number : s.beside, s.mine.along = s.beside;
        const BYTE* const in = calm && !s.truck && IsRide(Rd<BYTE*>(sam, 0x80)) ? Rd<const BYTE*>(sam, 0x80) : nullptr;
        const BYTE* const riding = RidesAlong(in) ? nullptr : in;
        s.mine.to = in && !riding ? ds2more::NameRide(kSeat, in) : 0;
        if (in && !riding && !s.mine.to) s.mine.to = CrewNumber(in);
        s.mine.drives = 0;
        for (const RideMine& m : g_my_rides.ride)
            if (riding && m.v == riding && m.row.number && m.row.how == kRideDriven) s.mine.drives = m.row.number;
        if (!s.mine.drives && riding && !(Rd<uint64_t>(riding, 0x4B0) >> 56)) s.mine.drives = CrewNumber(riding);
        AcquireSRWLockShared(&s.lock);
        s.mine.says = s.mine.drives ? s.own : kHandsOff;
        ReleaseSRWLockShared(&s.lock);
        s.mine.says.flags &= 0xFFFF;
        if (s.mine.drives && Rd<float>(riding, kRideLamps + 0x58) > 0.5f) s.mine.says.flags |= kLampsLit;
        if (!s.mine.along && !s.mine.to) memset(s.mine.at, 0, sizeof(s.mine.at)), memset(s.mine.turn, 0, sizeof(s.mine.turn));
        if (!calm) s.mine = {};
        const SeatRow& r = g_his_seat.row;
        if (const int says = r.live ? r.along : 0; says != s.told) s.told = says, s.told_at = now;
        const BYTE* const his = r.live && s.mine.drives && r.along == s.mine.drives ? riding : r.live && r.to ? SeatNamed(r.to) : nullptr;
        const bool sits = line.open && his && (r.turn[0] || r.turn[1] || r.turn[2]);
        if (!sits) CarrierIs(nullptr);
        else {
            const bool had = SeatCarrier() != nullptr;
            const double dt = had ? SeatSeconds(s.seen_at, now) : 1;
            const float k = dt >= 0.5 ? 1 : static_cast<float>(dt / (dt + 0.08));
            if (!had) s.since = now, ++s.given;
            for (int i = 0; i < 3; ++i) s.at[i] += (r.at[i] - s.at[i]) * k;
            for (int i = 0; i < 9; ++i) s.turn[i] += (r.turn[i] - s.turn[i]) * k;
            SquareUp(s.turn);
            CarrierIs(const_cast<BYTE*>(his)), s.others = his != riding, s.seen_at = now;
        }
        InterlockedExchange(&s.company, sits && !s.others);
        InterlockedExchange(&s.waits, sits && !s.others && SeatSeconds(s.told_at, now) < kSeatClimbs);
    });
    if (s.dead) SeatTidy();
}
inline void SeatIn(const BYTE* truck, const float* at, const float* turn, BYTE* out) {
    const double d[3] = {at[0], at[1], at[2]};
    memset(out, 0, 0x40), Attach(truck, d, turn, out);
}
inline bool SeatShowsHim(const BYTE* own) {
    const BYTE* const carrier = SeatOn() ? SeatCarrier() : nullptr;
    if (!carrier) return false;
    alignas(16) BYTE truck[0x40] = {}, at[0x40];
    memcpy(truck, carrier + 0xE8, 0x3C), SeatIn(truck, g_seats.at, g_seats.turn, at);
    memcpy(g_show.at, at, 24), memcpy(g_body.spot, at, 0x40);
    for (int i = 0; i < 3; ++i) g_show.push[i] = g_show.at[i] - Rd<double>(own, static_cast<size_t>(i) * 8);
    g_feet.standing = g_feet.leg_known = false;
    return true;
}
inline bool SeatCarries(const BYTE* v) {
    const Seats& s = g_seats;
    if (!SeatOn() || !v || SeatCarrier() != v || (s.others ? SeatNamed(g_his_seat.row.to) : Rd<BYTE*>(static_cast<const BYTE*>(g_echo.sam_entity), 0x80)) != s.carrier) return false;
    alignas(16) BYTE truck[0x40] = {}, to[0x40];
    memcpy(truck, v + 0xE8, 0x3C), SeatIn(truck, s.at, s.turn, to), HeGoes(g_body.spot, to);
    return true;
}
inline bool SeatAfter() {
    Seats& s = g_seats;
    if (!SeatOn()) return false;
    const BYTE* const sam = static_cast<const BYTE*>(g_echo.sam_entity);
    if (const BYTE* const truck = SeatTruck() ? SeatTruck() : s.mine.to ? Rd<const BYTE*>(sam, 0x80) : nullptr; truck && (s.mine.along || s.mine.to) && Rd<const BYTE*>(sam, 0x80) == truck) {
        double at[3];
        Relative(truck + 0xE8, sam + 0xE8, at, s.mine.turn);
        for (int i = 0; i < 3; ++i) s.mine.at[i] = static_cast<float>(at[i]);
    }
    const BYTE* const carrier = SeatCarrier();
    if (!carrier || (s.others ? SeatNamed(g_his_seat.row.to) : Rd<BYTE*>(sam, 0x80)) != carrier) return false;
    alignas(16) BYTE truck[0x40] = {}, to[0x40];
    memcpy(truck, carrier + 0xE8, 0x3C), SeatIn(truck, s.at, s.turn, to);
    HeGoes(g_body.spot, to), ++s.carried;
    return true;
}
constexpr uint32_t kViewNow = 0x25B490;
inline void SeatView(BYTE* out) {
    Seats& s = g_seats;
    const BYTE* const truck = SeatTruck();
    const LONG64 of = s.in_at;
    if (!truck || s.out_at || !of || SeatSeconds(of, Clock()) > 8) return void(s.view_of = 0);
    double raw[3], at[3];
    memcpy(raw, out + 0x20, 24), memcpy(at, truck + 0xE8, 24);
    if (s.view_of == -of) return;
    if (s.view_of != of) {
        s.view_of = of, memset(s.view_by, 0, sizeof(s.view_by));
        memcpy(s.view_raw, raw, 24), memcpy(s.view_truck, at, 24);
        return;
    }
    double jump2 = 0, went2 = 0, by2 = 0;
    for (int i = 0; i < 3; ++i) jump2 += (raw[i] - s.view_raw[i]) * (raw[i] - s.view_raw[i]), went2 += (at[i] - s.view_truck[i]) * (at[i] - s.view_truck[i]);
    if (went2 > 9) return void(s.view_of = -of);
    const double by_now2 = s.view_by[0] * s.view_by[0] + s.view_by[1] * s.view_by[1] + s.view_by[2] * s.view_by[2];
    if (jump2 > 1 && by_now2 > 0.0025) return void(s.view_of = -of);
    for (int i = 0; i < 3; ++i) s.view_by[i] += at[i] - s.view_truck[i], by2 += s.view_by[i] * s.view_by[i], raw[i] += s.view_by[i];
    memcpy(s.view_raw, out + 0x20, 24), memcpy(s.view_truck, at, 24);
    if (!(by2 > 1e-8)) return;
    memcpy(out + 0x20, raw, 24), ++s.view_carried;
    if (by2 > static_cast<double>(s.view_most) * s.view_most) s.view_most = static_cast<float>(sqrt(by2));
}
inline void SeatViewHook(void* player, BYTE* out, void* c, void* d, void* e, void* f) {
    reinterpret_cast<void (*)(void*, BYTE*, void*, void*, void*, void*)>(g_seats.view.call_original)(player, out, c, d, e, f);
    if (!out || g_seats.dead || g_echo.off) return;
    __try {
        SeatView(out);
    } __except (FeatureFault(GetExceptionInformation(), &g_seats.dead, "the second seat's camera")) {
    }
}
inline void PrepareSeats(NearPage& page) {
    static const struct { uint32_t at; BYTE n, bytes[24]; } known[] = {
        {kCanRide, 16, {0x48, 0x89, 0x74, 0x24, 0x10, 0x48, 0x89, 0x7C, 0x24, 0x18, 0x55, 0x41, 0x56, 0x41, 0x57, 0x48}},
        {kSideOn, 16, {0x48, 0x89, 0x5C, 0x24, 0x08, 0x48, 0x89, 0x74, 0x24, 0x10, 0x57, 0x48, 0x83, 0xEC, 0x70, 0x48}},
        {kSideOff, 16, {0x4C, 0x8B, 0xDC, 0x55, 0x41, 0x56, 0x49, 0x8D, 0x6B, 0xA1, 0x48, 0x81, 0xEC, 0x88, 0x00, 0x00}},
        {kDrives, 16, {0x48, 0x8B, 0xC4, 0x48, 0x89, 0x58, 0x10, 0x48, 0x89, 0x68, 0x18, 0x48, 0x89, 0x70, 0x20, 0x57}},
        {kMayGetOff, 10, {0x48, 0x89, 0x5C, 0x24, 0x10, 0x57, 0x48, 0x83, 0xEC, 0x20}},
        {kOffStep, 9, {0x40, 0x53, 0x48, 0x83, 0xEC, 0x60, 0x48, 0x8B, 0x05}},
        {kViewNow, 7, {0x48, 0x8B, 0xC4, 0x4C, 0x89, 0x48, 0x20}},
        {kGetOffNow + 7, 7, {0xC6, 0x80, 0xBB, 0x64, 0x22, 0x00, 0x01}},
    };
    bool same = g_lead_ride.on;
    for (const auto& k : known) same = same && !memcmp(g_echo.base + k.at, k.bytes, k.n);
    Seats& s = g_seats;
    s.on = same && s.can.Prepare(page, g_echo.base + kCanRide, reinterpret_cast<const void*>(&CanRideHook), 5) && s.side_on.Prepare(page, g_echo.base + kSideOn, reinterpret_cast<const void*>(&SideOnHook), 5) &&
           s.side_off.Prepare(page, g_echo.base + kSideOff, reinterpret_cast<const void*>(&SideOffHook), 6) && s.drives.Prepare(page, g_echo.base + kDrives, reinterpret_cast<const void*>(&DrivesHook), 7) &&
           s.off_step.Prepare(page, g_echo.base + kOffStep, reinterpret_cast<const void*>(&OffStepHook), 6) &&
           s.may_off.Prepare(page, g_echo.base + kMayGetOff, reinterpret_cast<const void*>(&MayGetOffHook), 5) &&
           s.view.Prepare(page, g_echo.base + kViewNow, reinterpret_cast<const void*>(&SeatViewHook), 7);
}
inline void OpenSeats() {
    Seats& s = g_seats;
    if (s.on) s.on = g_lead_ride.on && s.can.Enable() && s.side_on.Enable() && s.side_off.Enable() && s.drives.Enable() && s.off_step.Enable() && s.view.Enable() && s.may_off.Enable();
}
inline void LogSeats() {
    const Seats& s = g_seats;
    if (!g_log_now || !g_two_pcs) return;
    g_log_now("second seat: his side of the truck kept still %d frames, parts %d", g_seat_side_kept, g_seat_side.n);
    g_log_now("second seat: %s | now %s%s | the game asked about his %ld times, no %ld | got in %d times (longest %.0f s), sent out %d, jumped %d, let go of %d, tumbled %d, over the front %d | he sat with me: %d times, %d frames, my vehicle waited for him %ld steps; refused rows %ld",
              !s.on ? "OFF (the game's code differs)" : s.dead ? "OFF AFTER A FAULT" : "on", SeatTruck() ? "my Sam sits beside him" : "my Sam does not", s.carrier ? ", he sits beside me" : "", s.asked, s.no, s.times, s.longest,
              s.sent_out, s.leapt, s.freed, s.tumbled, s.fronts, s.given, s.carried, s.waited, g_his_seat.refused);
}

}
