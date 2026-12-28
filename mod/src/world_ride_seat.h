#pragma once

namespace ds2coop {

constexpr int kSeatTable = 40;
constexpr uint32_t kSamMover = 0xEC81E0;
constexpr uint32_t kSamFalls = 0xFD0160;
constexpr uint32_t kBodyTall = 0x2FD610;
constexpr uint32_t kTypeSamButtons = 0x435EAD0;
constexpr int kGetOn = 0xA8;
constexpr double kSeatReach = 2.2, kSeatSlow = 1.5, kSeatOutSlow = 3, kSeatLeast = 0.25, kSeatMost = 1.5, kSeatEase = 0.4, kSeatAsk = 2, kSeatOdd = 1, kSeatLand = 0.5, kSeatOwnReach = 2.5, kSeatRefused = 5;
constexpr double kSeatBlink = 1, kSeatAstray = 2, kSeatSits = 0.6;

enum SeatWhy { kSeatFine, kSeatButton, kSeatDriver, kSeatPicture, kSeatLine, kSeatLeaves, kSeatWorld, kSeatState, kSeatScene, kSeatTurned, kSeatJump, kSeatLost, kSeatFault, kSeatOwn, kSeatWhys };
inline const char* const kSeatWords[kSeatWhys] = {"nothing", "the button", "the driver got off or took it back", "his truck is not to be seen", "the line", "I leave the game", "a scene, a loading or another area",
                                                  "my Sam did something else", "a scene or a death: let go", "it lies on its side", "it was suddenly somewhere else", "the game did not carry him", "a fault", "he got on a vehicle of his own: let go"};

struct SeatRow {
    int live, to;
    int wants, ask;
    int sits;
    int gives, heard;
    int why;
};
static_assert(sizeof(SeatRow) == 32, "sent as it lies here");
constexpr Field kSeatSent[] = {{0, static_cast<int>(sizeof(SeatRow)), false}};
struct HisSeat {
    SeatRow row = {};
    volatile LONG refused = 0;
    int why = 0;
};
struct SeatIn {
    bool tells, open, calm, leaves;
    LONG64 now;
    int state;
    bool button;
    bool rides, own_near;
    BYTE sam[0x40];
    int mine;
    BYTE my_truck[0x40];
    float my_hips[3];
    bool my_hips_known;
    int his;
    BYTE his_truck[0x40], him[0x40];
    float his_size[4], his_hips[3];
    bool his_hips_known;
};
struct SeatMeasure {
    int of;
    double at[3], hip;
    float turn[9];
    LONG64 since;
    bool good;
};
enum SeatStage { kSeatOutside, kSeatAsks, kSeatInside, kSeatLands };
struct Seats {
    bool on = false;
    volatile LONG dead = 0, down_dead = 0;
    LONG refused = 0;
    Detour mover, falls;
    SeatRow mine = {};
    SeatStage stage = kSeatOutside;
    SeatMeasure drive = {}, ride = {};
    LONG64 asked = 0, sat = 0, lands = 0, pressed = 0, odd = 0, gone = 0, untold = 0, astray = 0, seen_at = 0, taken = 0;
    double was[3] = {}, speed = 0;
    BYTE from[0x40] = {}, land[0x40] = {};
    LONG ran = 0, before = 0;
    LONG64 out_since = 0;
    LONG64 refused_at = 0;
    bool snap = false;
    volatile LONG put = 0, weight = 0, no_fall = 0;
    alignas(16) BYTE place[0x40] = {};
    bool carries = false;
    BYTE beside[0x40] = {};
    LONG64 carried_since = 0, beside_now = 0;
    double my_was[3] = {};
    LONG64 my_was_at = 0;
    int my_was_of = 0;
    int asks = 0, times = 0, given = 0, turned_away = 0, no_answer = 0, no_seat = 0, too_fast = 0, too_far = 0, buttons = 0, held_in = 0, own_near = 0, spot[4] = {}, outs[kSeatWhys] = {}, odd_state = 0;
    double hip = 0, worst = 0, longest = 0;
    volatile LONG carried = 0, asleep = 0, no_body = 0, not_now = 0, no_falls = 0, posed = 0, no_pose = 0, arms = 0;
    LONG hangs = 0;
};
inline HisSeat g_his_seat;
inline Seats g_seats;

inline bool GoodSeat(const SeatRow& r) {
    return r.live == 1 && !r.to && r.why >= 0 && r.why % 32 < kSeatWhys && r.wants >= 0 && r.ask >= 0 && r.gives >= 0 && r.heard >= 0 && (r.sits == 0 || (r.sits == 1 && r.wants));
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
inline void MeasureSeat(SeatMeasure& m, int number, const BYTE* truck, const BYTE* driver, const float* hips, LONG64 now) {
    if (!number || !hips || !SanePlace(reinterpret_cast<const double*>(driver)) || !SanePlace(reinterpret_cast<const double*>(truck))) return void(m = {});
    double at[3];
    float turn[9];
    Relative(truck, driver, at, turn);
    const double hip = at[0] + hips[0] * turn[0] + hips[1] * turn[3] + hips[2] * turn[6];
    if (m.of != number || Metres(at, m.at) > 0.15 || fabs(hip - m.hip) > 0.1) m = {number, {at[0], at[1], at[2]}, hip, {}, now, false};
    memcpy(m.turn, turn, 36);
    m.good = SeatSeconds(m.since, now) >= 0.5 && fabs(hip) >= kSeatLeast && fabs(hip) <= kSeatMost && fabs(at[1]) < 6 && fabs(at[2]) < 4;
}
inline void SeatPlace(const SeatMeasure& m, const BYTE* truck, BYTE* out) {
    const double at[3] = {m.at[0] - 2 * m.hip, m.at[1], m.at[2]};
    Attach(truck, at, m.turn, out);
}
inline void PutInTruck(const BYTE* truck, double x, double y, double z, double* out) {
    const float at[3] = {static_cast<float>(x), static_cast<float>(y), static_cast<float>(z)};
    ToWorld(truck, at, out);
}
inline void MixSpot(const BYTE* from, const BYTE* to, float w, BYTE* out) {
    double at[3];
    float turn[9];
    memcpy(at, from, 24), memcpy(turn, from + 24, 36);
    MixPlace(at, turn, reinterpret_cast<const double*>(to), reinterpret_cast<const float*>(to + 24), w);
    memset(out, 0, 0x40), memcpy(out, at, 24), memcpy(out + 24, turn, 36);
}
inline void StandUp(const BYTE* like, const double* at, BYTE* out) {
    const float* const t = reinterpret_cast<const float*>(like + 24);
    const float flat = sqrtf(t[3] * t[3] + t[4] * t[4]), x = flat > 0.1f ? t[3] / flat : 0, y = flat > 0.1f ? t[4] / flat : 1;
    const float turn[9] = {y, -x, 0, x, y, 0, 0, 0, 1};
    memset(out, 0, 0x40), memcpy(out, at, 24), memcpy(out + 24, turn, 36);
}
inline int WhereToStand(const BYTE* truck, const float* size, const SeatMeasure& m, const BYTE* seat, BYTE* out) {
    const bool left = m.hip > 0;
    const double side = left ? static_cast<double>(size[0]) - 0.6 : static_cast<double>(size[2]) + 0.6, other = left ? static_cast<double>(size[2]) + 0.6 : static_cast<double>(size[0]) - 0.6;
    const double way[4][2] = {{side, m.at[1]}, {0, static_cast<double>(size[1]) - 0.7}, {other, m.at[1]}, {m.at[0] - 2 * m.hip, m.at[1]}};
    double chest[3], hit[3];
    float n[3];
    memcpy(chest, seat, 24), chest[2] += 0.9;
    const auto ray = g_feet.dead ? nullptr : g_feet.body_ray;
    for (int i = 0; ray && i < 4; ++i) {
        double to[3];
        PutInTruck(truck, way[i][0], way[i][1], m.at[2], to), to[2] += 0.9;
        if (i < 3 && ray(chest, to, hit, n)) continue;
        const double down[3] = {to[0], to[1], to[2] - (i < 3 ? 4.0 : 60.0)};
        if (!ray(to, down, hit, n) || !(n[2] > (i < 3 ? 0.6f : 0.1f)) || !SanePlace(hit)) continue;
        const double stand[3] = {hit[0], hit[1], hit[2] + 0.02};
        return StandUp(truck, stand, out), i;
    }
    double at[3];
    memcpy(at, seat, 24);
    return StandUp(truck, at, out), -1;
}

inline bool SeatOnGround(const double* at) {
    const auto ray = g_feet.dead ? nullptr : g_feet.body_ray;
    const double from[3] = {at[0], at[1], at[2] + 0.5}, to[3] = {at[0], at[1], at[2] - 0.4};
    double hit[3];
    float n[3];
    return ray && ray(from, to, hit, n) && n[2] > 0.5f;
}
inline void SeatIsDown(Seats& s, const double* me, bool rides) {
    const double x = me[0] - Rd<double>(s.place, 0), y = me[1] - Rd<double>(s.place, 8);
    if (rides || x * x + y * y > 9 || SeatOnGround(me)) s.hangs = 0;
}
inline void SeatLetGo(Seats& s) {
    s.stage = kSeatOutside, s.mine.wants = s.mine.sits = 0, s.snap = false;
    InterlockedExchange(&s.put, 0), InterlockedExchange(&s.weight, 0), InterlockedExchange(&s.no_fall, 0);
}
struct SeatKeeps {
    BYTE truck[0x40];
    float size[4];
};
inline SeatKeeps g_seat_keeps;
inline void SeatOut(Seats& s, const SeatKeeps& keep, SeatWhy why, const BYTE* seat, LONG64 now) {
    ++s.outs[why], s.mine.why = (s.mine.why / 32 + 1) % 0x1000000 * 32 + why;
    Event("second seat: out after %.1f s: %s | state %d for %.1f s, %.2f m off the seat at worst, truck %.1f m/s | carried %ld times, no body %ld, refused %ld, slept %ld", SeatSeconds(s.sat, now), kSeatWords[why], s.odd_state,
          s.odd ? SeatSeconds(s.odd, now) : 0.0, s.worst, s.speed, s.carried, s.no_body, s.not_now, s.asleep);
    if (SeatSeconds(s.sat, now) > s.longest) s.longest = SeatSeconds(s.sat, now);
    if (why == kSeatScene || why == kSeatWorld || why == kSeatOwn) return SeatLetGo(s);
    const int spot = WhereToStand(keep.truck, keep.size, s.ride, seat, s.land);
    ++s.spot[spot < 0 ? 3 : spot];
    s.stage = kSeatLands, s.lands = s.out_since = now, s.refused_at = 0, s.mine.wants = s.mine.sits = 0;
}
inline SeatWhy WhyOut(Seats& s, const HisSeat& his, const SeatIn& in, const SeatKeeps& keep) {
    if (in.state >= 34 && in.state <= 37) return kSeatScene;
    if (in.rides) return kSeatOwn;
    if (in.leaves) return kSeatLeaves;
    if (!in.open) return kSeatLine;
    if (!in.calm) return kSeatWorld;
    if (!his.row.live || his.row.gives != s.mine.wants) {
        if (!s.untold) s.untold = in.now;
        if (SeatSeconds(s.untold, in.now) > kSeatBlink) return kSeatDriver;
    } else s.untold = 0;
    if (in.his != s.mine.wants) {
        if (!s.gone) s.gone = in.now;
        if (SeatSeconds(s.gone, in.now) > kSeatBlink) return kSeatPicture;
    } else {
        s.gone = 0;
        if (Metres(reinterpret_cast<const double*>(in.his_truck), reinterpret_cast<const double*>(keep.truck)) > 60) return kSeatJump;
        if (Rd<float>(in.his_truck, 24 + 32) < 0.35f) return kSeatTurned;
    }
    if (in.state != 1) {
        if (!s.odd) s.odd = in.now;
        s.odd_state = in.state;
        const bool elsewhere = in.state == 11 || in.state == kOnLadder || in.state == 14 || in.state == 15;
        if (elsewhere && SeatSeconds(s.odd, in.now) > kSeatOdd) return kSeatState;
    } else s.odd = 0;
    const LONG ran = s.carried + s.not_now + s.no_body;
    const bool moves = ran != s.ran;
    s.ran = ran;
    if (!moves) s.astray = 0;
    else if (SeatSeconds(s.sat, in.now) > 1) {
        const double off = Metres(reinterpret_cast<const double*>(in.sam), reinterpret_cast<const double*>(s.place));
        if (off > s.worst) s.worst = off;
        if (off < 1.5) s.astray = 0;
        else if (!s.astray) s.astray = in.now;
        else if (SeatSeconds(s.astray, in.now) > kSeatAstray) return kSeatLost;
    }
    if (in.button && SeatSeconds(s.sat, in.now) > kSeatSits) {
        if (s.speed <= kSeatOutSlow) return kSeatButton;
        ++s.held_in;
    }
    return kSeatFine;
}
enum SeatCan { kCanSit, kCanNotNow, kCanNoSeat, kCanTooFar, kCanTooFast, kCanOwnNear };
inline SeatCan CanSit(const Seats& s, const HisSeat& his, const SeatIn& in) {
    const BYTE* const truck = in.his_truck;
    if (!in.calm || !in.open || in.leaves || in.state != 1 || in.mine || in.rides || !in.his || !his.row.live) return kCanNotNow;
    const double* const me = reinterpret_cast<const double*>(in.sam);
    Hull hull;
    if (!HullOf(truck, in.his_size, &hull)) return kCanNoSeat;
    double on[2];
    NearestOn(hull.ends, me, on);
    const double dx = me[0] - on[0], dy = me[1] - on[1], away = sqrt(dx * dx + dy * dy) - hull.half;
    if (away > 6) return kCanNotNow;
    if (!s.ride.good) return kCanNoSeat;
    if (away > kSeatReach || fabs(me[2] - Rd<double>(truck, 16)) > 2.5) return kCanTooFar;
    if (s.speed > kSeatSlow) return kCanTooFast;
    return in.own_near ? kCanOwnNear : kCanSit;
}
inline void SeatAsksIn(Seats& s, const HisSeat& his, const SeatIn& in) {
    const SeatCan can = CanSit(s, his, in);
    s.no_seat += can == kCanNoSeat, s.too_far += can == kCanTooFar, s.too_fast += can == kCanTooFast, s.own_near += can == kCanOwnNear;
    if (can != kCanSit) return;
    s.stage = kSeatAsks, s.asked = in.now, s.mine.wants = in.his, s.mine.sits = 0, s.mine.ask = s.mine.ask % 0x3FFFFFFF + 1, ++s.asks;
}
inline void SeatRides(Seats& s, SeatKeeps& keep, const HisSeat& his, const SeatIn& in) {
    alignas(16) BYTE seat[0x40];
    const auto gives_up = [&] { s.stage = kSeatOutside, s.mine.wants = 0; };
    if (in.his) {
        const double* const at = reinterpret_cast<const double*>(in.his_truck);
        const double dt = s.seen_at ? SeatSeconds(s.seen_at, in.now) : 0;
        if (dt > 0 && dt < 0.5) s.speed += (Metres(at, s.was) / dt - s.speed) * (dt / (dt + 0.1));
        else if (!(dt > 0)) s.speed = 0;
        memcpy(s.was, at, 24), s.seen_at = in.now;
    } else if (s.stage != kSeatInside) s.seen_at = 0, s.speed = 0;
    if (s.stage != kSeatInside && s.stage != kSeatLands) MeasureSeat(s.ride, in.his, in.his_truck, in.him, in.his_hips_known ? in.his_hips : nullptr, in.now);
    if (s.stage == kSeatOutside) {
        if (in.button) SeatAsksIn(s, his, in);
        return;
    }
    if (s.stage == kSeatAsks) {
        if (!in.calm || !in.open || in.leaves || in.state != 1 || in.rides || in.his != s.mine.wants || !s.ride.good) return gives_up();
        if (his.row.heard == s.mine.ask && his.row.gives == s.mine.wants) {
            s.stage = kSeatInside, s.sat = in.now, s.mine.sits = 1, s.odd = s.gone = s.untold = s.astray = 0, s.odd_state = 0, s.snap = true, s.hangs = 1, ++s.times, s.hip = s.ride.hip;
            memcpy(s.from, in.sam, 0x40);
        } else if (his.row.heard == s.mine.ask) return ++s.turned_away, gives_up();
        else if (SeatSeconds(s.asked, in.now) > kSeatAsk) return ++s.no_answer, gives_up();
        else return;
        memcpy(keep.truck, in.his_truck, 0x40), memcpy(keep.size, in.his_size, 16);
    }
    if (s.stage == kSeatInside) {
        const SeatWhy why = WhyOut(s, his, in, keep);
        if (in.his == s.mine.wants && why != kSeatJump) memcpy(keep.truck, in.his_truck, 0x40), memcpy(keep.size, in.his_size, 16);
        SeatPlace(s.ride, keep.truck, seat);
        if (why == kSeatFine) {
            const double in_for = SeatSeconds(s.sat, in.now), w = in_for >= kSeatEase ? 1 : in_for / kSeatEase;
            MixSpot(s.from, seat, static_cast<float>(w), s.place);
            InterlockedExchange(&s.weight, static_cast<LONG>(w * 1000)), InterlockedExchange(&s.no_fall, 1);
            if (!s.dead) InterlockedExchange(&s.put, 1);
            return;
        }
        SeatOut(s, keep, why, seat, in.now);
        if (s.stage == kSeatOutside) return;
        memcpy(s.from, s.place, 0x40), memcpy(s.place, s.land, 0x40);
        s.before = s.carried, s.refused = s.not_now + s.no_body + s.asleep;
    }
    if (s.stage == kSeatLands) {
        const bool put_down = s.carried != s.before;
        const LONG refused = s.not_now + s.no_body + s.asleep;
        if (refused != s.refused) s.refused = refused, s.refused_at = in.now;
        if (!s.refused_at || SeatSeconds(s.refused_at, in.now) > 0.5) s.out_since = in.now;
        if (!put_down) s.lands = in.now;
        if (!put_down && SeatSeconds(s.out_since, in.now) > kSeatRefused) return SeatLetGo(s);
        const double for_now = SeatSeconds(s.lands, in.now);
        if ((in.state >= 34 && in.state <= 37) || !in.calm || in.rides || for_now > kSeatLand) return SeatLetGo(s);
        const double w = for_now >= 0.2 ? 1 : for_now / 0.2;
        InterlockedExchange(&s.weight, static_cast<LONG>((1 - w) * 1000));
        if (for_now > kSeatLand - 0.2) return void(InterlockedExchange(&s.put, 0));
        InterlockedExchange(&s.put, 1);
    }
}

inline void SeatGives(Seats& s, const HisSeat& his, const SeatIn& in) {
    if (!s.carries || s.drive.of != in.mine) MeasureSeat(s.drive, in.mine, in.my_truck, in.sam, in.my_hips_known ? in.my_hips : nullptr, in.now);
    const double dt = s.my_was_at ? SeatSeconds(s.my_was_at, in.now) : 0;
    double ahead[3] = {}, speed = 0;
    if (in.mine) {
        double at[3];
        memcpy(at, in.my_truck, 24);
        const double far_off = s.my_was_of == in.mine ? Metres(at, s.my_was) : 0;
        if (dt > 0 && dt < 0.5 && far_off < 5)
            for (int i = 0; i < 3 && s.my_was_of == in.mine; ++i) ahead[i] = at[i] - s.my_was[i];
        speed = dt > 0 ? far_off / dt : 0;
        memcpy(s.my_was, at, 24);
    }
    s.my_was_at = in.now, s.my_was_of = in.mine;
    const SeatRow& r = his.row;
    const bool may = in.open && in.calm && !in.leaves && in.mine && r.live && r.wants == in.mine;
    if (!r.live) s.mine.heard = 0;
    if (r.live && r.ask != s.mine.heard && r.wants) {
        const bool yes = may && s.drive.good && speed < kSeatSlow * 2;
        if (yes || !may || s.drive.good || SeatSeconds(s.drive.since, in.now) > 1) s.mine.heard = r.ask, s.mine.gives = yes ? in.mine : 0, s.given += yes;
    } else if (may) s.taken = 0;
    else {
        if (!s.taken) s.taken = in.now;
        if (!in.open || in.leaves || SeatSeconds(s.taken, in.now) > kSeatBlink) s.mine.gives = 0;
    }
    const bool did = s.carries;
    s.carries = may && r.sits && s.mine.gives == in.mine && s.drive.of == in.mine && s.drive.good;
    if (!s.carries) return;
    if (!did) s.carried_since = in.now;
    s.beside_now = in.now;
    alignas(16) BYTE truck[0x40];
    memcpy(truck, in.my_truck, 0x40);
    for (int i = 0; i < 3; ++i) PutAt<double>(truck, static_cast<size_t>(i) * 8, Rd<double>(truck, static_cast<size_t>(i) * 8) + ahead[i]);
    SeatPlace(s.drive, truck, s.beside);
}
inline void SeatTick(Seats& s, SeatKeeps& keep, HisSeat& his, const SeatIn& in) {
    s.mine.live = in.tells;
    if (!in.tells) s.mine.gives = 0;
    SeatIn once = in;
    if (in.button) ++s.buttons;
    if (in.button && s.pressed && SeatSeconds(s.pressed, in.now) < 0.3) once.button = false;
    if (once.button) s.pressed = in.now;
    SeatGives(s, his, once);
    if (his.row.live && his.row.why != his.why) Event("second seat: his ride with me ended: %s", kSeatWords[his.row.why % 32]), his.why = his.row.why;
    SeatRides(s, keep, his, once);
    if (s.stage == kSeatOutside) InterlockedExchange(&s.put, 0), InterlockedExchange(&s.no_fall, 0);
    if (s.stage == kSeatOutside && s.hangs) SeatIsDown(s, reinterpret_cast<const double*>(once.sam), once.rides);
}
inline SeatSays SeatLine(const Seats& s, const HisSeat& his, const SeatIn& in) {
    if (s.stage == kSeatInside) return s.speed <= kSeatOutSlow ? kSaysGetOut : kSaysNothing;
    if (s.stage == kSeatAsks) return kSaysRideAlong;
    return s.stage == kSeatOutside && CanSit(s, his, in) == kCanSit ? kSaysRideAlong : kSaysNothing;
}
inline bool SeatHolds(const Seats& s) { return s.on && (s.stage >= kSeatInside || s.hangs); }
inline bool SeatHolds() { return SeatHolds(g_seats); }
inline bool SeatShowsHim(const BYTE* own) {
    if (!g_seats.on || g_seats.dead || !g_two_pcs || !g_seats.carries) return false;
    const double since = SeatSeconds(g_seats.carried_since, g_seats.beside_now);
    alignas(16) BYTE at[0x40];
    MixSpot(own, g_seats.beside, since >= 0.3 ? 1 : static_cast<float>(since / 0.3), at);
    memcpy(g_show.at, at, 24), memcpy(g_body.spot, at, 0x40);
    for (int i = 0; i < 3; ++i) g_show.push[i] = g_show.at[i] - Rd<double>(own, static_cast<size_t>(i) * 8);
    g_feet.standing = g_feet.leg_known = false;
    return true;
}

struct SeatBones {
    const BYTE* skeleton;
    int hips, arms;
    bool arm[kJoints];
};
inline SeatBones g_seat_bones;
inline bool NamedArm(const char* n) { return n && !strncmp(n, "JNT_", 4) && (n[4] == 'L' || n[4] == 'R') && !strncmp(n + 5, "_B_0", 4); }
inline bool FindSeatBones(SeatBones& b, const BYTE* skeleton) {
    if (!skeleton) return false;
    if (b.skeleton == skeleton) return b.hips >= 0;
    const BYTE* const bone = Rd<const BYTE*>(skeleton, 0x38);
    b = {}, b.skeleton = skeleton, b.hips = -1;
    for (int j = 0; bone && j < kJoints; ++j) {
        const char* const name = Rd<const char*>(bone, static_cast<size_t>(j) * 0x20 + 0x10);
        const int up = ParentOf(bone, j);
        if (name && !strcmp(name, "JNT_C_B_001_Hips")) b.hips = j;
        b.arm[j] = NamedArm(name) || (up >= 0 && up < j && b.arm[up]);
        b.arms += b.arm[j];
    }
    return b.hips >= 0;
}
inline bool HipsOf(const float* joints, const BYTE* skeleton, float* at) {
    float turn[4];
    if (!FindSeatBones(g_seat_bones, skeleton)) return false;
    Whole(joints, Rd<const BYTE*>(skeleton, 0x38), g_seat_bones.hips, at, turn);
    return Finite(at[0]) && Finite(at[1]) && Finite(at[2]) && fabsf(at[0]) < 5 && fabsf(at[1]) < 5 && fabsf(at[2]) < 5;
}
struct SeatPose {
    alignas(16) float arms[kJoints * 12], out[kJoints * 12];
    bool have;
};
inline SeatPose g_seat_pose;
inline void SeatSits(void* model) {
    Seats& s = g_seats;
    if (!s.on || s.dead || !s.weight) return;
    __try {
        BYTE* const pose = PoseOf(static_cast<BYTE*>(model));
        const float w = static_cast<float>(s.weight) / 1000;
        if (!pose || JointCount(pose) != kJoints) return void(InterlockedIncrement(&s.no_pose));
        const float* const now = Rd<const float*>(pose, 0x30);
        SeatPose& p = g_seat_pose;
        if (s.snap || !p.have) memcpy(p.arms, now, sizeof(p.arms)), p.have = true, s.snap = false;
        memcpy(p.out, g_body.pose, sizeof(p.out));
        for (int j = 0; j < kJoints; ++j)
            if (g_seat_bones.arm[j]) memcpy(p.out + j * 12, p.arms + j * 12, 48);
        MixJoints(now, p.out, w > 1 ? 1 : w, p.out, kJoints);
        if (SetJoints(static_cast<BYTE*>(model), p.out, kJoints)) InterlockedIncrement(&s.posed);
        else InterlockedIncrement(&s.no_pose);
    } __except (FeatureFault(GetExceptionInformation(), &s.dead, "the second seat")) {
    }
}

inline bool SeatMoves(BYTE* mover) {
    Seats& s = g_seats;
    if (!s.put || !g_echo.sam_entity || Rd<void*>(mover, 0x48) != g_echo.sam_entity) return false;
    if (mover[0x5C0]) return InterlockedIncrement(&s.not_now), false;
    const BYTE* a = Rd<const BYTE*>(mover, 0x330);
    a = a ? Rd<const BYTE*>(a, 0x330) : nullptr, a = a ? Rd<const BYTE*>(a, 0x1E0) : nullptr;
    const float tall = a ? Call<float>(kBodyTall, a - 0x20) : 0;
    if (!Finite(tall) || tall < 0.3f || tall > 4) return InterlockedIncrement(&s.no_body), false;
    alignas(16) BYTE at[0x40];
    memcpy(at, s.place, 0x40);
    PutAt<double>(at, 16, Rd<double>(at, 16) + static_cast<double>(tall) / 2);
    memcpy(mover + 0x618, at, 0x40), PutAt<uint16_t>(mover, 0x5C1, 0x0101);
    return true;
}
inline void SeatMoved(BYTE* mover) {
    if (!mover[0x5C1]) return void(InterlockedIncrement(&g_seats.carried));
    PutAt<uint16_t>(mover, 0x5C1, 0), InterlockedIncrement(&g_seats.asleep);
}
inline void SamMoverHook(BYTE* mover, float dt, void* more, void* rest) {
    bool asked = false;
    if (g_seats.put && !g_seats.dead && !g_echo.off && mover) __try {
            asked = SeatMoves(mover);
        } __except (FeatureFault(GetExceptionInformation(), &g_seats.dead, "the second seat")) {
        }
    reinterpret_cast<void (*)(BYTE*, float, void*, void*)>(g_seats.mover.call_original)(mover, dt, more, rest);
    if (asked) __try {
            SeatMoved(mover);
        } __except (FeatureFault(GetExceptionInformation(), &g_seats.dead, "the second seat")) {
        }
}
inline bool SamFallsHook(BYTE* plugin, void* a, void* b, void* c) {
    if (g_seats.no_fall && !g_seats.dead && !g_echo.off) return InterlockedIncrement(&g_seats.no_falls), false;
    return reinterpret_cast<bool (*)(BYTE*, void*, void*, void*)>(g_seats.falls.call_original)(plugin, a, b, c);
}

inline bool GetOnPressed(BYTE* sam) {
    const BYTE* const b = sam ? static_cast<const BYTE*>(FindComponent(sam, kTypeSamButtons)) : nullptr;
    return b && (Rd<uint32_t>(b, 0x2A4 + (kGetOn >> 5) * 4) >> (kGetOn & 31) & 1);
}
inline void SeatTidy() {
    Seats& s = g_seats;
    InterlockedExchange(&s.put, 0), InterlockedExchange(&s.weight, 0), InterlockedExchange(&s.no_fall, 0);
    if (s.stage >= kSeatInside) ++s.outs[kSeatFault];
    s.stage = kSeatOutside, s.mine = {}, s.carries = false;
}
inline void SeatStep(bool world, BYTE* sam, bool seen) {
    Seats& s = g_seats;
    if (!s.on) return;
    if (!s.dead) Guarded(&s.dead, "the second seat", [&] {
        const SkyIn line = SkyInNow(world && g_echo.sam_model);
        SeatIn in = {};
        in.now = Clock(), in.open = g_two_pcs && line.open, in.leaves = g_leave.phase != LeavePhase::Idle;
        in.calm = g_two_pcs && line.world && sam && !(g_echo.s.bits0 & kLeaveBits), in.tells = in.calm, in.state = g_ears.state;
        if (sam) memcpy(in.sam, sam + 0xE8, 0x3C);
        in.button = in.calm && GetOnPressed(sam);
        in.rides = sam && IsRide(Rd<BYTE*>(sam, 0x80));
        const BYTE* const riding = in.calm && IsRide(Rd<BYTE*>(sam, 0x80)) ? Rd<const BYTE*>(sam, 0x80) : nullptr;
        for (const RideMine& m : g_my_rides.ride)
            if (riding && m.v == riding && m.row.number && m.row.type == 1 && m.row.how == kRideDriven) in.mine = m.row.number, memcpy(in.my_truck, riding + 0xE8, 0x3C);
        const BYTE* const bones = seen ? SkeletonOf(ModelFile(g_body.entity)) : nullptr;
        if (in.mine && bones && *g_my_poses) in.my_hips_known = HipsOf(reinterpret_cast<const float*>(g_my_ring[(*g_my_poses - 1) % kRing].joints), bones, in.my_hips);
        for (const Piece& q : g_items.piece)
            if (seen && q.used && q.ride && q.shown && StateShown() == kRides && !in.his)
                for (const RideRow& r : g_his_rides.row)
                    if (r.number && r.how == kRideDriven && r.type == 1 && r.piece == q.id) {
                        in.his = r.number, memcpy(in.his_truck, q.place, 0x40), memcpy(in.his_size, q.size, 16);
                        memcpy(in.him, g_body.spot, 0x40), in.his_hips_known = HipsOf(g_body.pose, bones, in.his_hips);
                    }
        in.own_near = in.his && OwnRideNear(reinterpret_cast<const double*>(in.sam), kSeatOwnReach);
        SeatTick(s, g_seat_keeps, g_his_seat, in);
        SeatButtonTell(SeatLine(s, g_his_seat, in), s.asks + s.outs[kSeatButton], in.now);
    });
    if (s.dead) SeatTidy(), SeatButtonTell(kSaysNothing, 0, Clock());
    if (!world || !sam) s.hangs = 0;
    else if (s.dead && s.hangs) Guarded(&s.down_dead, "is he on the ground again", [&] {
        double me[3];
        memcpy(me, sam + 0xE8, 24), SeatIsDown(s, me, IsRide(Rd<BYTE*>(sam, 0x80)));
    });
}
inline void PrepareSeats(NearPage& page) {
    static const struct { uint32_t at; BYTE n, bytes[24]; } known[] = {
        {kSamMover, 16, {0x40, 0x53, 0x56, 0x41, 0x56, 0x48, 0x81, 0xEC, 0x90, 0x00, 0x00, 0x00, 0x4C, 0x8B, 0x71, 0x48}},
        {kSamFalls, 16, {0x40, 0x57, 0x48, 0x81, 0xEC, 0x30, 0x01, 0x00, 0x00, 0xC5, 0xFA, 0x10, 0x81, 0x6C, 0x02, 0x00}},
        {kBodyTall, 12, {0x48, 0x89, 0x5C, 0x24, 0x08, 0x57, 0x48, 0x83, 0xEC, 0x20, 0x48, 0x8B}},
        {0xDBACE0, 14, {0x48, 0x8B, 0x41, 0x08, 0x48, 0x85, 0xC0, 0x74, 0x31, 0x80, 0xB8, 0xC0, 0x05, 0x00}},
        {0xED0098, 16, {0xC5, 0xFC, 0x10, 0x91, 0x18, 0x06, 0x00, 0x00, 0xC5, 0xFC, 0x10, 0x81, 0x38, 0x06, 0x00, 0x00}},
        {0xED0100, 4, {0xC5, 0xF3, 0x5C, 0xDA}},
        {0xEC8200, 21, {0x49, 0x8B, 0x86, 0x98, 0x00, 0x00, 0x00, 0x48, 0xC1, 0xE8, 0x09, 0xA8, 0x01, 0x0F, 0x85, 0x12, 0x09, 0x00, 0x00, 0x48, 0x8B}},
        {0xEC88D8, 8, {0x66, 0x44, 0x89, 0xA3, 0xC0, 0x05, 0x00, 0x00}},
        {0xF68AA6, 8, {0x43, 0x09, 0x94, 0x88, 0xA4, 0x02, 0x00, 0x00}},
        {0x10079D0, 12, {0x40, 0x53, 0x56, 0x41, 0x56, 0x48, 0x81, 0xEC, 0xF0, 0x01, 0x00, 0x00}},
    };
    bool same = g_rides.on;
    for (const auto& k : known) same = same && !memcmp(g_echo.base + k.at, k.bytes, k.n);
    g_seats.on = same && g_seats.mover.Prepare(page, g_echo.base + kSamMover, reinterpret_cast<const void*>(&SamMoverHook), 5) &&
                 g_seats.falls.Prepare(page, g_echo.base + kSamFalls, reinterpret_cast<const void*>(&SamFallsHook), 9);
}
inline void OpenSeats() {
    if (g_seats.on) g_seats.on = g_rides.on && g_seats.mover.Enable() && g_seats.falls.Enable();
}
inline void LogSeats() {
    const Seats& s = g_seats;
    if (!g_log_now || !g_two_pcs) return;
    g_log_now("second seat: %s | now %s%s | button %d, asked %d, sat %d times (longest %.0f s), turned away %d, no answer %d, too far %d, too fast %d, no seat known %d, a vehicle of this PC beside him %d, could not get out while it drove %d | he sat with me: let in %d, refused rows %ld",
              !s.on ? "OFF (the game's code differs)" : s.dead ? "OFF AFTER A FAULT" : "on", s.stage == kSeatInside ? "my Sam sits in his" : "my Sam is on foot or drives", s.carries ? ", he sits in mine" : "", s.buttons, s.asks, s.times,
              s.longest, s.turned_away, s.no_answer, s.too_far, s.too_fast, s.no_seat, s.own_near, s.held_in, s.given, g_his_seat.refused);
    g_log_now("  the driver's hips beside the middle: %.2f m (mine as driver %.2f); my Sam at worst %.2f m off the seat; put there %ld times, no body %ld, the game refused %ld, his body slept %ld%s; pose %ld times, not %ld; arms known %d; falls refused %ld; got out: beside %d, behind %d, other side %d, below %d",
              s.hip, s.drive.hip, s.worst, s.carried, s.no_body, s.not_now, s.asleep, s.hangs ? ", NOT ON THE GROUND YET" : "", s.posed, s.no_pose, g_seat_bones.arms, s.no_falls, s.spot[0], s.spot[1], s.spot[2], s.spot[3]);
    for (int i = 1; i < kSeatWhys; ++i)
        if (s.outs[i]) g_log_now("  got out %d times: %s%s%.0d", s.outs[i], kSeatWords[i], i == kSeatState ? ", state " : "", i == kSeatState ? s.odd_state : 0);
}

}
