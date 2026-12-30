#pragma once
#include <stdlib.h>

namespace ds2coop {

constexpr int kTellAtOnce = 8, kLefts = 1024;
constexpr double kReach = 1000, kReachBack = 1300;
constexpr double kStay = 200;
constexpr int kMostAll = 3400, kMostOnline = 2200;
constexpr double kSameSpot = 1.5;
constexpr float kTouch = 0.3f;
constexpr int kHeldAgain = 10, kNeverCame = 60;

struct StandingSpot { double at[3]; float turn[9], low[3], high[3]; };
struct StandingNear { StandingSpot spot; uint16_t area; bool slim; };
struct StandingHeld { uint32_t number; LONG64 until; int why; };
struct Standing {
    bool tells = false, open = false, known = false, me = false, still = false;
    uint32_t area = 0;
    double at[3] = {}, my_at[3] = {};
    StandingHeld held[kBuilds] = {};
    int left[kLefts] = {}, lefts = 0;
    int worlds = 0;
    LONG64 left_looked = 0, near_looked = 0;
    int neighbours = 0, online = 0;
    int over = 0, never = 0, dropped = 0, lost = 0, late = 0, most = 0;
};
inline Standing g_standing;
inline volatile LONG g_standing_dead = 0;
inline StandingNear g_standing_near[kBuildLimit];
struct StandingRank { double far_off; BYTE* o; int told; };
inline StandingRank g_standing_rank[kBuildLimit];

inline const BYTE* StandingSettings(const BYTE* m, BYTE kind, BYTE variant) {
    const BYTE* const all = Rd<const BYTE*>(m, 0x28);
    const BYTE* const one = !all ? nullptr : variant < 0xE ? Rd<const BYTE*>(all, 0x138 + variant * 8) : kind < 0x23 ? Rd<const BYTE*>(all, 0x20 + kind * 8) : nullptr;
    return one ? Rd<const BYTE*>(one, 0x30) : nullptr;
}
inline const BYTE* StandingPlace(const BYTE* m, const BYTE* o) {
    const BYTE* const s = StandingSettings(m, o[0x28], o[0x29]);
    return o + (s && s[0x4F6] ? 0xF0 : 0x130);
}
inline StandingSpot StandingSpotOf(const BYTE* settings, const BYTE* place) {
    StandingSpot s = {};
    memcpy(s.at, place, 24), memcpy(s.turn, place + 24, 36);
    if (settings) memcpy(s.low, settings + 0x550, 12), memcpy(s.high, settings + 0x560, 12);
    for (int i = 0; i < 3; ++i)
        if (!(s.high[i] >= s.low[i] && s.high[i] - s.low[i] < 1000)) return memset(s.low, 0, 12), memset(s.high, 0, 12), s;
    return s;
}
inline bool SpotsMeet(const StandingSpot& a, const StandingSpot& b) {
    if (Apart2(a.at, b.at) < kSameSpot * kSameSpot) return true;
    double middle[3], half[2][3], axis[2][3][3];
    const StandingSpot* const both[2] = {&a, &b};
    for (int i = 0; i < 3; ++i) middle[i] = b.at[i] - a.at[i];
    double size[2] = {};
    for (int s = 0; s < 2; ++s)
        for (int k = 0; k < 3; ++k) {
            const double to = (static_cast<double>(both[s]->low[k]) + both[s]->high[k]) / 2;
            half[s][k] = (static_cast<double>(both[s]->high[k]) - both[s]->low[k]) / 2, size[s] += half[s][k];
            for (int i = 0; i < 3; ++i) axis[s][k][i] = both[s]->turn[k * 3 + i], middle[i] += (s ? to : -to) * axis[s][k][i];
        }
    if (!(size[0] > 0) || !(size[1] > 0)) return false;
    const auto apart = [&](double x, double y, double z) {
        const double length = sqrt(x * x + y * y + z * z);
        if (length < 1e-3) return false;
        double reach = 0;
        for (int s = 0; s < 2; ++s)
            for (int k = 0; k < 3; ++k) reach += half[s][k] * fabs(axis[s][k][0] * x + axis[s][k][1] * y + axis[s][k][2] * z);
        return fabs(middle[0] * x + middle[1] * y + middle[2] * z) > reach - static_cast<double>(kTouch) * length;
    };
    for (const auto& s : axis)
        for (const auto& k : s)
            if (apart(k[0], k[1], k[2])) return false;
    for (const auto& p : axis[0])
        for (const auto& q : axis[1])
            if (apart(p[1] * q[2] - p[2] * q[1], p[2] * q[0] - p[0] * q[2], p[0] * q[1] - p[1] * q[0])) return false;
    return true;
}
inline bool SpotHolds(const StandingSpot& s, const double* at) {
    double to[3];
    for (int i = 0; i < 3; ++i) to[i] = at[i] - s.at[i];
    for (int k = 0; k < 3; ++k) {
        const double along = to[0] * s.turn[k * 3] + to[1] * s.turn[k * 3 + 1] + to[2] * s.turn[k * 3 + 2];
        if (along < s.low[k] - (k == 2 ? 2.0 : 0.5) || along > s.high[k] + 0.5) return false;
    }
    return true;
}
constexpr double kSlimSpot = 0.35;
inline bool SlimKind(BYTE kind) { return kind == kLadder || kind == kAnchor; }
inline bool MadeHere(const Builds& b, int number) {
    for (const Build& e : b.his)
        if (e.number_here == number) return true;
    for (const BuildGone& g : b.gone)
        if (g.number == number) return true;
    for (int i = 0; i < g_standing.lefts; ++i)
        if (g_standing.left[i] == number) return true;
    return false;
}
inline bool MadeForHim(const Builds& b, int number) { return MadeHere(b, number) || ds2more::BuiltForAnother(kSeat, number); }

inline bool StandingAlso(const BYTE* o) {
    return g_standing.tells && g_standing.open && o[0x30] == 2 && !o[0x3CC] && Rd<uint32_t>(o, 0x70) >= kFirstNumber && BuildKind(o[0x28]);
}
inline int StandingChoose(Builds& b, BYTE* m, int n) {
    Standing& s = g_standing;
    int ranks = 0;
    static uint32_t numbers[kBuilds];
    for (int k = 0; k < kBuilds; ++k) numbers[k] = b.mine[k].state ? b.mine[k].number : 0;
    for (int i = 0; i < n; ++i) {
        BYTE* const o = b.found[i];
        const int number = Rd<int>(o, 0x70);
        int told = -1;
        for (int k = 0; k < kBuilds && told < 0; ++k)
            if (numbers[k] == static_cast<uint32_t>(number)) told = k;
        const bool same_area = s.known && Rd<uint16_t>(o, 0x32) == s.area, own = o[0x30] == 1;
        double at[3];
        memcpy(at, StandingPlace(m, o), 24);
        double far_off = same_area ? sqrt(Apart2(at, s.at)) : 0;
        if (!(far_off < 1e6)) far_off = 1e6;
        if (!own) {
            if (ds2more::BuiltForAnother(kSeat, number)) continue;
            if (!s.known) {
                if (told < 0) continue;
            } else if (!same_area || far_off > (told < 0 ? kReach : kReachBack) || (told < 0 && MadeForHim(b, number))) {
                continue;
            }
        }
        if (told >= 0) far_off -= kStay;
        g_standing_rank[ranks++] = {far_off + (own ? same_area || !s.known ? 0 : 1e8 : 1e7), o, told};
    }
    qsort(g_standing_rank, static_cast<size_t>(ranks), sizeof(StandingRank), [](const void* p, const void* q) {
        const double x = static_cast<const StandingRank*>(p)->far_off, y = static_cast<const StandingRank*>(q)->far_off;
        return x < y ? -1 : x > y ? 1 : 0;
    });
    static bool keeps[kBuilds];
    memset(keeps, 0, sizeof(keeps));
    int out = 0, places = kBuilds, fresh = 0;
    s.over = 0;
    for (int i = 0; i < ranks; ++i) {
        const StandingRank& r = g_standing_rank[i];
        if (!BuildKind(r.o[0x28])) { b.found[out++] = r.o; continue; }
        if (!places) { ++s.over; continue; }
        --places;
        if (r.told >= 0) keeps[r.told] = true, b.found[out++] = r.o;
        else if (s.known && fresh < kTellAtOnce) ++fresh, b.found[out++] = r.o;
    }
    for (int i = 0; i < kBuilds; ++i) {
        if (!b.mine[i].state || keeps[i]) continue;
        BYTE* const o = Call<BYTE*>(kBuildFind, m, static_cast<int>(b.mine[i].number));
        if (o && !o[0x3CC]) b.mine[i] = {}, ++s.dropped;
    }
    if (fresh > s.most) s.most = fresh;
    return out;
}
inline int StandingPick(Builds& b, BYTE* m, int n) {
    Standing& s = g_standing;
    if (!s.tells) return n;
    if (!s.open) {
        for (Build& e : b.mine) e = {};
        return 0;
    }
    int out = -1;
    Guarded(&g_standing_dead, "buildings from before", [&] { out = StandingChoose(b, m, n); });
    if (out >= 0) return out;
    s.tells = false;
    return FindBuilt(b, m);
}
inline bool StandingAlone() { return g_standing.tells && !g_standing.open; }
inline void StandingRecord(BYTE* record) {
    if (record[2] == 2) record[2] = 1;
    memset(record + 0x58, 0, 16);
}

inline void StandingLook(Builds& b, BYTE* m) {
    Standing& s = g_standing;
    static BYTE* seen[kBuildLimit];
    int n = 0;
    auto* const lock = reinterpret_cast<SRWLOCK*>(m + 0x60);
    AcquireSRWLockShared(lock);
    __try {
        const int count = Rd<int>(m, 0x30);
        const BYTE *names = Rd<const BYTE*>(m, 0x38), *all = Rd<const BYTE*>(m, 0x48);
        for (int i = 0; names && all && i < count && i < kBuildLimit; ++i) {
            const uint64_t name = Rd<uint64_t>(names, static_cast<size_t>(i) * 8);
            BYTE* const o = Rd<BYTE*>(all, static_cast<size_t>(name >> 41 & 0x7FFF) * 8);
            if (o && Rd<uint64_t>(o, 0x68) == name && (o[0x30] == 1 || o[0x30] == 2)) seen[n++] = o;
        }
    } __finally {
        ReleaseSRWLockShared(lock);
    }
    s.neighbours = s.online = 0;
    for (int i = 0; i < n; ++i) {
        const BYTE* const o = seen[i];
        s.online += o[0x30] == 2;
        if (SameAside(o)) continue;
        if (o[0x30] == 2 && MadeForHim(b, Rd<int>(o, 0x70))) continue;
        g_standing_near[s.neighbours++] = {StandingSpotOf(StandingSettings(m, o[0x28], o[0x29]), StandingPlace(m, o)), Rd<uint16_t>(o, 0x32), SlimKind(o[0x28])};
    }
}
inline int StandingComing(BYTE* m, int* others) {
    int all = 0;
    auto* const lock = reinterpret_cast<SRWLOCK*>(m + 0x60);
    AcquireSRWLockShared(lock);
    __try {
        all = Rd<int>(m, 0x30) + Rd<int>(m, 0x370) + Rd<int>(m, 0x380);
        for (int list : {0x370, 0x380}) {
            const int count = Rd<int>(m, list);
            const BYTE* const first = Rd<const BYTE*>(m, list + 8);
            for (int i = 0; first && i < count && i < kBuildLimit; ++i)
                if (const BYTE* const x = Rd<const BYTE*>(first, static_cast<size_t>(i) * 8)) *others += x[0x68] == 2;
        }
    } __finally {
        ReleaseSRWLockShared(lock);
    }
    return all;
}
inline int StandingWhy(Builds& b, BYTE* m, const Build& e, const BuildIn& in) {
    Standing& s = g_standing;
    if (!s.near_looked || in.now - s.near_looked >= g_echo.freq) s.near_looked = in.now, StandingLook(b, m);
    int coming = 0;
    const int all = StandingComing(m, &coming);
    if (all >= kMostAll || s.online + coming >= kMostOnline) return 3;
    const StandingSpot spot = StandingSpotOf(StandingSettings(m, e.record[0], 0xE), e.record + 0x10);
    const uint16_t area = Rd<uint16_t>(e.record, 6);
    const bool slim = SlimKind(e.record[0]);
    for (int i = 0; i < s.neighbours; ++i)
        if (g_standing_near[i].area == area && (slim || g_standing_near[i].slim ? slim == g_standing_near[i].slim && Apart2(spot.at, g_standing_near[i].spot.at) < kSlimSpot * kSlimSpot
                                                                               : SpotsMeet(spot, g_standing_near[i].spot))) return 1;
    return !slim && s.me && SpotHolds(spot, s.my_at) ? 2 : 0;
}
inline bool StandingMay(Builds& b, BYTE* m, const Build& e, const BuildIn& in) {
    if (g_standing.still) return false;
    if (in.aside || in.all || g_standing_dead) return true;
    StandingHeld& h = g_standing.held[&e - b.his];
    if (h.number == e.number && h.why && in.now < h.until) return false;
    int why = 0;
    Guarded(&g_standing_dead, "buildings from before", [&] { why = StandingWhy(b, m, e, in); });
    h = {e.number, 0, why};
    h.until = in.now + g_echo.freq * (h.why == 2 ? 1 : kHeldAgain);
    return !h.why;
}

inline void StandingLeft(int number) {
    Standing& s = g_standing;
    for (int i = 0; i < s.lefts; ++i)
        if (s.left[i] == number) return;
    s.lefts < kLefts ? (void)(s.left[s.lefts++] = number) : (void)++s.lost;
}
inline bool StandingGoes(int number) {
    for (int i = 0; i < g_standing.lefts; ++i)
        if (g_standing.left[i] == number) return true;
    return false;
}
inline void StandingWaits(Builds& b, BYTE* m, LONG64 now) {
    Standing& s = g_standing;
    if (s.worlds != b.worlds) s.worlds = b.worlds, s.lefts = 0, s.near_looked = 0;
    if (now - s.left_looked < g_echo.freq * 5) return;
    s.left_looked = now;
    for (Build& e : b.his)
        if (e.state == 2 && e.number_here && !e.stood && now - e.at > g_echo.freq * kNeverCame && !Call<BYTE*>(kBuildFind, m, e.number_here)) e.stood = e.never = true, ++s.never;
    int room = 2;
    for (int i = 0; i < s.lefts && room; ++i) {
        BYTE* const o = Call<BYTE*>(kBuildFind, m, s.left[i]);
        if (!o || o[0x3CC] || !Rd<void*>(o, 0x38)) continue;
        Call<void>(kBuildRemove, s.left[i]), --room, ++s.late;
    }
}
inline void StandingStep(const SkyIn& line, const BuildIn& in) {
    Standing& s = g_standing;
    if (g_echo.on_title) {
        s.lefts = 0;
        for (BuildGone& g : g_builds.gone) g = {};
        for (Build& e : g_builds.his) e.number_here = 0, e.stood = e.never = false, e.tries = e.again = 0, e.wrong = 0, e.still = 0;
        KindWorld(g_builds);
    }
    s.tells = in.all && !g_standing_dead, s.open = line.open, s.still = (g_echo.s.bits0 & kStandBits) != 0;
    const LONG64 n = g_echo.ring_count;
    s.known = s.open && (line.his & kWordHere) && !(line.his & kWordMoving) && (line.his & 0xFFFF) != kNoArea && n > 0;
    if (s.known) s.area = line.his & 0xFFFF, memcpy(s.at, g_echo.ring[(n - 1) % kRing].transform, 24);
    const BYTE* const sam = in.world ? static_cast<const BYTE*>(g_echo.sam_entity) : nullptr;
    s.me = sam != nullptr;
    if (sam) memcpy(s.my_at, sam + 0xE8, 24);
}
inline void LogStanding() {
    const Standing& s = g_standing;
    const Builds& b = g_builds;
    int why[4] = {}, waits = 0;
    for (int i = 0; i < kBuilds; ++i) {
        if (b.his[i].state != 2 || b.his[i].number_here) continue;
        const StandingHeld& h = s.held[i];
        ++waits, ++why[h.number == b.his[i].number ? h.why & 3 : 0];
    }
    if (g_log_now)
        g_log_now("buildings from before%s: more than there are places for %d, let go of (too far) %d, most in one look %d | his not made yet %d: something stands there %d, I stand there %d, my list is full %d | around me %d of others, never came %d, removed late %d, may still stand %d, forgotten %d",
                  g_standing_dead ? " (OFF AFTER A FAULT)" : "", s.over, s.dropped, s.most, waits, why[1], why[2], why[3], s.neighbours, s.never, s.late, s.lefts, s.lost);
}

}
