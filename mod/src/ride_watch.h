#pragma once

namespace ds2coop {

constexpr int kWatchRoom = 48, kWatchTold = 24;
constexpr double kWatchEvery = 0.1, kWatchBefore = 2, kWatchAfter = 2.5;
struct RideSample {
    LONG64 at;
    double place[3];
    int state;
};
struct RideWatch {
    RideSample ring[kWatchRoom] = {};
    int count = 0, told = 0;
    LONG64 on = 0;
    bool rode = false;
    BYTE vehicle[0x40] = {};
    int type = 0;
    volatile LONG dead = 0;
};
inline RideWatch g_ride_watch;

inline void TellRide(RideWatch& w) {
    ++w.told;
    const int have = w.count < kWatchRoom ? w.count : kWatchRoom;
    char line[380] = "";
    int in_line = 0, part = 0, last_state = -1;
    double was[3] = {};
    LONG64 was_at = 0;
    for (int i = w.count - have; i < w.count; ++i) {
        const RideSample& s = w.ring[i % kWatchRoom];
        const double t = SeatSeconds(w.on, s.at);
        if (t < -kWatchBefore) continue;
        alignas(16) BYTE him[0x40] = {};
        double at[3];
        float turn[9];
        memcpy(him, w.vehicle, 0x40), memcpy(him, s.place, 24);
        Relative(w.vehicle, him, at, turn);
        const double dt = was_at ? SeatSeconds(was_at, s.at) : 0, speed = dt > 0 ? Metres(at, was) / dt : 0;
        memcpy(was, at, 24), was_at = s.at;
        const size_t used = strlen(line);
        if (s.state != last_state) _snprintf_s(line + used, sizeof(line) - used, _TRUNCATE, " | %+.1fs state %d: %.1f %.1f %.1f, %.1f m/s", t, s.state, at[0], at[1], at[2], speed);
        else _snprintf_s(line + used, sizeof(line) - used, _TRUNCATE, " | %+.1fs %.1f %.1f %.1f, %.1f", t, at[0], at[1], at[2], speed);
        last_state = s.state;
        if (++in_line == 7) Event("getting on %d (type %d) %d%s", w.told, w.type, ++part, line), line[0] = 0, in_line = 0;
    }
    if (in_line) Event("getting on %d (type %d) %d%s", w.told, w.type, ++part, line);
}
inline void RideWatchStep(RideWatch& w, const double* me, int state, const BYTE* vehicle, int type, LONG64 now) {
    if (!me) return void((w.count = 0, w.on = 0, w.rode = false));
    const LONG64 last = w.count ? w.ring[(w.count - 1) % kWatchRoom].at : 0;
    const bool gets_on = vehicle && !w.rode;
    if (gets_on && w.count && w.told < kWatchTold) w.on = now, w.type = type, memcpy(w.vehicle, vehicle, 0x40);
    w.rode = vehicle != nullptr;
    if (!w.count || SeatSeconds(last, now) >= kWatchEvery || (w.on && state != w.ring[(w.count - 1) % kWatchRoom].state)) {
        RideSample& s = w.ring[w.count++ % kWatchRoom];
        s.at = now, s.state = state, memcpy(s.place, me, 24);
    }
    if (w.on && (!vehicle || SeatSeconds(w.on, now) > kWatchAfter)) TellRide(w), w.on = 0;
    if (w.count >= kWatchRoom * 1000) w.count -= kWatchRoom * 900;
}
inline void RideWatchStep(bool world, const BYTE* sam) {
    RideWatch& w = g_ride_watch;
    if (w.dead) return;
    Guarded(&w.dead, "how he gets on a vehicle", [&] {
        const bool here = world && sam && g_echo.sam_model && g_two_pcs;
        double me[3] = {};
        alignas(16) BYTE at[0x40] = {};
        const BYTE* const v = here && IsRide(Rd<BYTE*>(sam, 0x80)) ? Rd<const BYTE*>(sam, 0x80) : nullptr;
        if (here) memcpy(me, sam + 0xE8, 24);
        if (v) memcpy(at, v + 0xE8, 0x3C);
        RideWatchStep(w, here ? me : nullptr, g_ears.state, v ? at : nullptr, v ? Rd<int>(v, 0x490) : 0, Clock());
    });
}

}
