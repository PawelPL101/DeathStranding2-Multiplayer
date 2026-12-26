#pragma once

namespace ds2coop {

enum : int { kBehind, kBeside, kFootsteps, kPartner };
constexpr double kGap = 1.5;
constexpr double kDelay = 3.0;
constexpr double kSide = 1.5;
constexpr int kPath = 1024;
constexpr double kPointEvery = 0.02;
constexpr double kFadeTime = 0.3;
constexpr double kLiveSoundLag = 0.12;

struct Blend {
    int older, newer;
    float w;
};
struct PathPoint {
    double at[3], dist;
    LONG64 arrive, leave;
};
struct Path {
    PathPoint point[kPath];
    LONG64 count = 0;
    double at[3] = {}, dist = 0;
    double back[3] = {};
    double speed = 0;
    LONG64 last = 0;
};
struct Show {
    int mode = kBehind;
    LONG64 track = 0, live = 0;
    double w = 0;
    bool on_track = false;
    LONG64 event = 0;
    double at[3] = {};
    double push[3] = {};
    int switches = 0, starved = 0;
    LONG64 lag = 0;
};
inline Path g_path;
inline Show g_show;

inline void ForgetPath() { g_path.count = 0, g_path.dist = g_path.speed = 0, g_path.last = 0; }
inline const PathPoint& PointAt(LONG64 i) { return g_path.point[i % kPath]; }

inline void WalkPath(const BYTE* transform, LONG64 qpc) {
    Path& p = g_path;
    if (qpc == p.last) return;
    double at[3];
    memcpy(at, transform, 24);
    const double dx = at[0] - p.at[0], dy = at[1] - p.at[1], dz = at[2] - p.at[2], moved = sqrt(dx * dx + dy * dy + dz * dz);
    const double dt = p.last ? static_cast<double>(qpc - p.last) / static_cast<double>(g_echo.freq) : 0;
    if (!p.count || !(moved < 3.0)) {
        p.count = 0, p.dist = p.speed = 0;
        const float* row = reinterpret_cast<const float*>(transform + 24);
        for (int i = 0; i < 3; ++i) p.back[i] = -static_cast<double>(row[3 + i]);
    }
    const double before = p.dist;
    memcpy(p.at, at, 24);
    if (p.count) {
        PathPoint& q = p.point[(p.count - 1) % kPath];
        const double x = at[0] - q.at[0], y = at[1] - q.at[1], z = at[2] - q.at[2], d = sqrt(x * x + y * y + z * z);
        p.dist = q.dist + d;
        if (d < kPointEvery) q.leave = qpc;
    }
    if (!p.count || p.dist - PointAt(p.count - 1).dist >= kPointEvery) {
        PathPoint& q = p.point[p.count++ % kPath];
        memcpy(q.at, at, 24);
        q.dist = p.dist, q.arrive = q.leave = qpc;
    }
    if (dt > 0 && dt < 0.5) {
        const double v = fabs(p.dist - before) / dt, k = dt / (dt + 0.08);
        p.speed += (v - p.speed) * k;
    } else {
        p.speed = 0;
    }
    p.last = qpc;
}

inline bool OnPath(double d, double* at, LONG64* when) {
    const Path& p = g_path;
    if (!p.count) return false;
    const LONG64 oldest = p.count > kPath ? p.count - kPath : 0;
    const PathPoint& first = PointAt(oldest);
    if (d <= first.dist) {
        for (int i = 0; i < 3; ++i) at[i] = first.at[i] + p.back[i] * (first.dist - d);
        *when = 0;
        return true;
    }
    LONG64 lo = oldest, hi = p.count - 1;
    while (lo < hi) {
        const LONG64 mid = (lo + hi + 1) / 2;
        if (PointAt(mid).dist <= d) lo = mid;
        else hi = mid - 1;
    }
    const PathPoint& a = PointAt(lo);
    const bool last = lo == p.count - 1;
    const double* to = last ? p.at : PointAt(lo + 1).at;
    const double end = last ? p.dist : PointAt(lo + 1).dist;
    const LONG64 arrive = last ? p.last : PointAt(lo + 1).arrive;
    double w = end > a.dist ? (d - a.dist) / (end - a.dist) : 0;
    w = w > 1 ? 1 : w;
    for (int i = 0; i < 3; ++i) at[i] = a.at[i] * (1 - w) + to[i] * w;
    *when = a.leave + static_cast<LONG64>(w * static_cast<double>(arrive - a.leave));
    return true;
}

inline void ChooseMoment(LONG64 now, LONG64 newest, LONG64 oldest, double dt) {
    Show& s = g_show;
    const double f = static_cast<double>(g_echo.freq);
    if (s.mode == kBeside || s.mode == kFootsteps) {
        const LONG64 due = now - static_cast<LONG64>(kDelay * f);
        s.track = s.live = s.event = due < oldest ? oldest : due;
        s.w = 1, s.on_track = true;
        return;
    }
    s.live = s.lag && now - s.lag < newest ? (now - s.lag > oldest ? now - s.lag : oldest) : newest;
    if (s.mode == kPartner) {
        if (now - s.lag >= newest) ++s.starved;
        s.track = s.event = s.live, s.w = 0, s.on_track = false;
        return;
    }
    LONG64 here = 0, ahead = 0;
    double unused[3];
    const double d = g_path.dist - kGap, look = 0.25;
    if (!OnPath(d, s.at, &here)) return;
    const double v = g_path.speed;
    OnPath(d + v * look, unused, &ahead);
    const double rate = here && ahead ? static_cast<double>(ahead - here) / f / look : 99;
    const bool known = here > oldest && here <= newest;
    if (s.on_track) s.on_track = known && v > 0.2 && rate < 1.9 && rate > 0.5;
    else s.on_track = known && v > 0.35 && rate < 1.45 && rate > 0.68;
    s.track = here;
    const double w = s.w, step = dt / kFadeTime;
    s.w = s.on_track ? (w + step > 1 ? 1 : w + step) : (w - step < 0 ? 0 : w - step);
    if (!known) s.w = 0;
    if ((w > 0.5) != (s.w > 0.5)) ++s.switches;
    s.event = s.w > 0.5 ? s.track : s.live - static_cast<LONG64>(kLiveSoundLag * f);
}
inline float Mix() {
    const double w = g_show.w;
    return static_cast<float>(w * w * (3 - 2 * w));
}

inline bool Due(LONG64 happened) { return happened <= g_show.event && g_show.event - happened < g_echo.freq / 4; }

inline bool FindBlend(LONG64 target, Blend* out) {
    const LONG64 n = g_echo.ring_count;
    if (n < 2) return false;
    const LONG64 oldest = n > kRing - 64 ? n - (kRing - 64) : 0;
    LONG64 i = n - 1;
    while (i > oldest && g_echo.ring[i % kRing].qpc > target) --i;
    if (i == n - 1) --i;
    const PoseRecord &a = g_echo.ring[i % kRing], &b = g_echo.ring[(i + 1) % kRing];
    double w = b.qpc > a.qpc ? static_cast<double>(target - a.qpc) / static_cast<double>(b.qpc - a.qpc) : 0.0;
    w = w < 0 ? 0 : w > 1 ? 1 : w;
    const double dx = Rd<double>(a.transform, 0) - Rd<double>(b.transform, 0), dy = Rd<double>(a.transform, 8) - Rd<double>(b.transform, 8);
    const double apart = static_cast<double>(b.qpc - a.qpc) / static_cast<double>(g_echo.freq), d2 = dx * dx + dy * dy;
    if ((d2 > 9.0 && d2 > 3600.0 * apart * apart) || apart > 1.0) w = w < 0.5 ? 0 : 1;
    *out = {static_cast<int>(i % kRing), static_cast<int>((i + 1) % kRing), static_cast<float>(w)};
    return true;
}

inline void BlendTransform(const Blend& b, BYTE* out) {
    const PoseRecord &p = g_echo.ring[b.older], &q = g_echo.ring[b.newer];
    memcpy(out, b.w < 0.5f ? p.transform : q.transform, 0x40);
    const float* pr = reinterpret_cast<const float*>(p.transform + 24);
    const float* qr = reinterpret_cast<const float*>(q.transform + 24);
    float r[9], a = 0, d = 0, c = 0;
    for (int i = 0; i < 9; ++i) r[i] = pr[i] * (1 - b.w) + qr[i] * b.w;
    for (int i = 0; i < 3; ++i) a += r[i] * r[i];
    if (a > 0.5f) {
        a = 1.0f / sqrtf(a);
        for (int i = 0; i < 3; ++i) r[i] *= a, d += r[i] * r[3 + i];
        for (int i = 0; i < 3; ++i) r[3 + i] -= d * r[i], c += r[3 + i] * r[3 + i];
        if (c > 0.5f) {
            c = 1.0f / sqrtf(c);
            for (int i = 0; i < 3; ++i) r[3 + i] *= c;
            const float x[3] = {r[1] * r[5] - r[2] * r[4], r[2] * r[3] - r[0] * r[5], r[0] * r[4] - r[1] * r[3]};
            const float side = x[0] * r[6] + x[1] * r[7] + x[2] * r[8] < 0 ? -1.0f : 1.0f;
            for (int i = 0; i < 3; ++i) r[6 + i] = x[i] * side;
            memcpy(out + 24, r, 36);
        }
    }
    for (int i = 0; i < 3; ++i) {
        const double v = Rd<double>(p.transform, i * 8) * (1.0 - b.w) + Rd<double>(q.transform, i * 8) * b.w;
        memcpy(out + i * 8, &v, 8);
    }
}

inline bool ShiftAt(LONG64 happened, double* shift) {
    Blend b;
    alignas(16) BYTE at[0x40];
    if (g_show.mode == kPartner) return memcpy(shift, g_show.push, 24), true;
    if (!FindBlend(happened, &b)) return false;
    BlendTransform(b, at);
    for (int i = 0; i < 3; ++i) shift[i] = g_show.at[i] - Rd<double>(at, i * 8);
    return true;
}

}
