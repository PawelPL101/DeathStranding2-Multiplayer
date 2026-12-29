#pragma once

#include <math.h>

namespace ds2coop {

constexpr uint32_t kWalkStep = 0xECBF70;
constexpr uint32_t kTypeCapsule = 0x4201FF0;
constexpr double kFreeInside = 0.15;
constexpr double kTall = 1.7;
constexpr double kStale = 0.25;
constexpr double kAround = 2.2, kBackToPath = 2.5;
constexpr double kGiveUp = 3.0;

struct Solid {
    Detour walk;
    volatile LONG turn = 0;
    volatile bool there = false;
    double at[3] = {};
    LONG64 when = 0;
    double wide = 0.7;
    double ends[4] = {}, apart = 0.7;
    bool measured = false, touching = false;
    volatile LONG dead = 0, steps = 0, held = 0, inside = 0, torn = 0;
    LONG touches = 0;
    volatile double began = 0;
    double nearest = 99, held_at = 99;
    LONG held_before = 0, leaks = 0;
    double off[2] = {}, path[3] = {};
    bool through = false, around = false;
    LONG arounds = 0, throughs = 0;
};
inline Solid g_solid;

struct Hull {
    double ends[4], half;
};
inline void SolidAt(const double* at, const Hull* ride = nullptr) {
    Solid& s = g_solid;
    if (!at) return void(s.there = false);
    InterlockedIncrement(&s.turn);
    memcpy(s.at, at, 24), s.when = Clock();
    for (int i = 0; i < 4; ++i) s.ends[i] = ride ? ride->ends[i] : at[i % 2];
    s.apart = ride ? ride->half + s.wide / 2 : s.wide;
    InterlockedIncrement(&s.turn);
    s.there = true;
}
inline void NearestOn(const double* ends, const double* me, double* out) {
    const double x = ends[2] - ends[0], y = ends[3] - ends[1], long2 = x * x + y * y;
    double t = long2 > 1e-6 ? ((me[0] - ends[0]) * x + (me[1] - ends[1]) * y) / long2 : 0;
    t = t < 0 ? 0 : t > 1 ? 1 : t;
    out[0] = ends[0] + t * x, out[1] = ends[1] + t * y;
}
inline bool HullOf(const BYTE* place, const float* sent, Hull* out) {
    const float *low = sent, *high = sent + 2, *turn = reinterpret_cast<const float*>(place + 24);
    double size[2], mid[2];
    for (int i = 0; i < 2; ++i) {
        if (!Finite(low[i]) || !Finite(high[i])) return false;
        size[i] = static_cast<double>(high[i]) - low[i], mid[i] = (static_cast<double>(high[i]) + low[i]) / 2;
        if (!(size[i] > 0.2 && size[i] < 12)) return false;
    }
    const int along = size[1] >= size[0] ? 1 : 0;
    const double half = size[1 - along] / 2, reach = size[along] / 2 - half;
    for (int k = 0; k < 2; ++k) {
        double p[2] = {mid[0], mid[1]};
        p[along] += k ? reach : -reach;
        for (int j = 0; j < 2; ++j) {
            out->ends[k * 2 + j] = Rd<double>(place, j * 8) + p[0] * turn[j] + p[1] * turn[3 + j];
            if (!(fabs(out->ends[k * 2 + j]) < 1e6)) return false;
        }
    }
    out->half = half;
    return true;
}
inline const Hull* HisRide(Hull* out, double* ground = nullptr) {
    for (int i = 0; i < kPieces; ++i)
        if (const Piece& q = g_items.piece[i]; q.used && q.ride && q.drawn && PieceAlive(q)) {
            if (ground) *ground = Rd<double>(q.place, 16);
            return HullOf(q.place, q.size, out) ? out : nullptr;
        }
    return nullptr;
}
inline bool KeepOut(const double* me, const double* other, double wide, float* way) {
    const double x = me[0] - other[0], y = me[1] - other[1], far2 = x * x + y * y, dx = way[0], dy = way[1];
    if (!(fabs(me[2] - other[2]) < kTall) || !(far2 < 100) || far2 < kFreeInside * kFreeInside) return false;
    const double a = dx * dx + dy * dy, b = x * dx + y * dy;
    if (!(a > 1e-12) || b >= 0) return false;
    const double edge = far2 < wide * wide ? far2 : wide * wide, disc = b * b - a * (far2 - edge);
    if (!(disc > 0)) return false;
    double t = (-b - sqrt(disc)) / a;
    if (t >= 1) return false;
    if (t < 0) t = 0;
    const double hx = x + t * dx, hy = y + t * dy, h = sqrt(hx * hx + hy * hy);
    if (!(h > 1e-6)) return false;
    double rx = (1 - t) * dx, ry = (1 - t) * dy;
    const double in = (rx * hx + ry * hy) / h;
    if (in < 0) rx -= in * hx / h, ry -= in * hy / h;
    way[0] = static_cast<float>(t * dx + rx), way[1] = static_cast<float>(t * dy + ry);
    return true;
}
inline bool Walks(int state) { return state != 11 && state != kOnLadder && state != 14 && state != 15 && state != 35 && state != 36; }
inline void StepAround(double* at, const double* me, bool on, double dt) {
    Solid& s = g_solid;
    const double wide = s.wide * 0.96;
    double jump = 0, far_off = sqrt(s.off[0] * s.off[0] + s.off[1] * s.off[1]);
    for (int i = 0; i < 3; ++i) jump += (at[i] - s.path[i]) * (at[i] - s.path[i]), s.path[i] = at[i];
    if (!(jump < 4) || !(dt > 0) || dt > 0.5) return void(s.off[0] = s.off[1] = 0);
    const double was[2] = {at[0] + s.off[0], at[1] + s.off[1]};
    if (far_off > 0) {
        double back = far_off * dt / (dt + 0.25);
        if (back > kBackToPath * dt) back = kBackToPath * dt;
        const double left = far_off - back < 0.001 ? 0 : (far_off - back) / far_off;
        s.off[0] *= left, s.off[1] *= left;
    }
    double x = at[0] + s.off[0] - me[0], y = at[1] + s.off[1] - me[1], near_me = sqrt(x * x + y * y);
    const bool meets = near_me < wide && fabs(at[2] - me[2]) < kTall;
    if (!meets) s.through = s.around = false;
    if (on && meets && !s.through) {
        if (!s.around) s.around = true, ++s.arounds;
        if (near_me < 0.05) x = was[0] - me[0], y = was[1] - me[1], near_me = sqrt(x * x + y * y);
        if (near_me < 0.05) x = 1, y = 0, near_me = 1;
        double angle = atan2(y, x);
        const double gx = at[0] - me[0], gy = at[1] - me[1];
        if (gx * gx + gy * gy > 0.05 * 0.05) {
            double turn = atan2(gy, gx) - angle, most = kAround / wide * dt;
            while (turn > 3.14159265) turn -= 6.2831853;
            while (turn < -3.14159265) turn += 6.2831853;
            turn = turn > most ? most : turn < -most ? -most : turn;
            const double to[3] = {me[0] + cos(angle + turn) * wide, me[1] + sin(angle + turn) * wide, at[2] + 1.0}, from[3] = {me[0] + cos(angle) * wide, me[1] + sin(angle) * wide, at[2] + 1.0};
            const double more = fabs(turn) > 1e-6 ? 0.35 / (fabs(turn) * wide) : 0, wall[3] = {to[0] + (to[0] - from[0]) * more, to[1] + (to[1] - from[1]) * more, to[2]};
            double hit[3];
            float n[3];
            if (more && !(g_feet.body_ray && !g_feet.dead && g_feet.body_ray(from, wall, hit, n))) angle += turn;
        }
        s.off[0] = me[0] + cos(angle) * wide - at[0], s.off[1] = me[1] + sin(angle) * wide - at[1];
        if (s.off[0] * s.off[0] + s.off[1] * s.off[1] > kGiveUp * kGiveUp) s.through = true, ++s.throughs;
    }
    at[0] += s.off[0], at[1] += s.off[1];
}
inline void AroundMe(double* at, double dt) {
    const BYTE* sam = static_cast<const BYTE*>(g_echo.sam_entity);
    double me[3];
    if (!sam) return;
    memcpy(me, sam + 0xE8, 24);
    if (!(fabs(me[0]) < 1e6) || !(fabs(me[1]) < 1e6) || !(fabs(me[2]) < 1e6)) return;
    StepAround(at, me, g_body.suit && g_show.mode != kFootsteps && Walks(g_ears.state) && Walks(StateShown()), dt);
}
struct Stride {
    const double* start;
    float* way;
    const float *wish, *forward, *up;
};
inline void Lessen(const Stride& in, const float* way, float dt, float* wish) {
    float right[3];
    const float dx = (way[0] - in.way[0]) / dt, dy = (way[1] - in.way[1]) / dt;
    for (int i = 0; i < 3; ++i) right[i] = in.forward[(i + 1) % 3] * in.up[(i + 2) % 3] - in.forward[(i + 2) % 3] * in.up[(i + 1) % 3];
    wish[0] += dx * right[0] + dy * right[1], wish[1] += dx * in.forward[0] + dy * in.forward[1];
    in.way[0] = way[0], in.way[1] = way[1];
}
inline bool SoftStop(const BYTE* mover, float dt, const Stride& in, float* wish) {
    Solid& s = g_solid;
    if (!mover || !in.start || !in.way || !in.wish || !in.forward || !in.up || !(dt > 0.0001f) || !g_echo.sam_entity || Rd<void*>(mover, 0x48) != g_echo.sam_entity) return false;
    InterlockedIncrement(&s.steps);
    double other[3], me[3], ends[4];
    const LONG turn = s.turn;
    MemoryBarrier();
    memcpy(other, s.at, 24), memcpy(ends, s.ends, 32);
    const double wide = s.apart;
    const LONG64 when = s.when;
    MemoryBarrier();
    if (turn & 1 || turn != s.turn) return InterlockedIncrement(&s.torn), false;
    if (static_cast<double>(Clock() - when) > kStale * static_cast<double>(g_echo.freq)) return false;
    float way[4];
    memcpy(way, in.way, 16), memcpy(wish, in.wish, 16);
    for (int i = 0; i < 3; ++i) {
        me[i] = in.start[i];
        if (!(fabs(me[i]) < 1e6) || !(fabs(other[i]) < 1e6) || !(fabsf(way[i]) < 100) || !(fabsf(wish[i]) < 1000) || !(fabsf(in.forward[i]) < 1.1f) || !(fabsf(in.up[i]) < 1.1f)) return false;
    }
    NearestOn(ends, me, other);
    if (!(fabs(other[0]) < 1e6) || !(fabs(other[1]) < 1e6)) return false;
    const double x = me[0] - other[0], y = me[1] - other[1];
    if (x * x + y * y < wide * wide * 0.98 && fabs(me[2] - other[2]) < kTall) InterlockedIncrement(&s.inside);
    if (!KeepOut(me, other, wide, way)) return false;
    s.began = sqrt(x * x + y * y);
    Lessen(in, way, dt, wish);
    InterlockedIncrement(&s.held);
    return true;
}
inline bool ShaftWalls(const Stride& in, float* way);
inline bool InShaft(const BYTE* mover, float dt, const Stride& in, float* wish) {
    if (!mover || !in.start || !in.way || !in.wish || !in.forward || !in.up || !(dt > 0.0001f) || !g_echo.sam_entity || Rd<void*>(mover, 0x48) != g_echo.sam_entity) return false;
    float way[4];
    memcpy(way, in.way, 16), memcpy(wish, in.wish, 16);
    if (!ShaftWalls(in, way)) return false;
    Lessen(in, way, dt, wish), in.way[2] = way[2];
    return true;
}
inline bool ShaftStep(const BYTE* mover, float dt, const Stride& in, float* wish);
inline void WalkStepHook(BYTE* mover, float dt, const double* start, float* way, const float* wish, const float* forward, const float* up, float d) {
    alignas(16) float less[4], held[4];
    const float* use = wish;
    if (ShaftStep(mover, dt, {start, way, wish, forward, up}, held)) use = wish = held;
    if (g_solid.there && !g_solid.dead && !g_echo.off) __try {
            if (SoftStop(mover, dt, {start, way, wish, forward, up}, less)) use = less;
        } __except (FeatureFault(GetExceptionInformation(), &g_solid.dead, "soft collision")) {
        }
    reinterpret_cast<void (*)(BYTE*, float, const double*, float*, const float*, const float*, const float*, float)>(g_solid.walk.call_original)(mover, dt, start, way, use, forward, up, d);
}
inline void WatchSolid(BYTE* sam) {
    Solid& s = g_solid;
    if (!sam) return void(s.touching = false);
    if (!s.measured) {
        const BYTE *capsule = static_cast<const BYTE*>(FindComponent(sam, kTypeCapsule)), *recipe = capsule ? Rd<const BYTE*>(capsule, 0x30) : nullptr, *body = recipe ? Rd<const BYTE*>(recipe, 0x50) : nullptr;
        const float radius = body ? Rd<float>(body, 0x44) : 0, height = body ? Rd<float>(body, 0x40) : 0;
        s.measured = true;
        if (radius >= 0.2f && radius <= 0.5f) s.wide = 2.0 * radius;
        Event("soft collision: Sam's body in the game is %.2f m round and %.2f m high, so we stay %.2f m apart", radius, height, s.wide);
    }
    if (!s.there) return void(s.touching = false);
    double close[2];
    const double here[2] = {Rd<double>(sam, 0xE8), Rd<double>(sam, 0xF0)};
    NearestOn(s.ends, here, close);
    const double x = here[0] - close[0], y = here[1] - close[1], z = Rd<double>(sam, 0xF8) - s.at[2], far_off = sqrt(x * x + y * y);
    if (!(fabs(z) < kTall)) return;
    if (far_off < s.nearest) s.nearest = far_off;
    if (const LONG held = s.held; held != s.held_before) {
        const double began = s.began, edge = began < s.apart ? began : s.apart;
        if (began > s.apart * 0.98 && far_off < s.held_at) s.held_at = far_off;
        if (far_off < edge - 0.05 && ++s.leaks <= 10) Event("soft collision: stopped, but I still got closer, %.2f -> %.2f m", began, far_off);
        s.held_before = held;
    }
    const bool touching = far_off < s.apart + 0.03;
    if (touching && !s.touching && ++s.touches <= 20) Event("soft collision: I stand against him, %.2f m apart, %ld steps held so far", far_off, s.held);
    s.touching = touching || (s.touching && far_off < s.apart + 0.2);
}
inline bool PrepareSolid(NearPage& page) {
    const BYTE walk[] = {0x48, 0x8B, 0xC4, 0x55, 0x53, 0x48, 0x8D, 0xA8, 0x48, 0xFF, 0xFF, 0xFF, 0x48, 0x81, 0xEC, 0xA8};
    return !memcmp(g_echo.base + kWalkStep, walk, 16) && g_solid.walk.Prepare(page, g_echo.base + kWalkStep, reinterpret_cast<const void*>(&WalkStepHook), 5);
}
inline bool OpenSolid() { return g_solid.walk.Enable(); }
inline void CloseSolid() { g_solid.walk.Disable(); }

}
