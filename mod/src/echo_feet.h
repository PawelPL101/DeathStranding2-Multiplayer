#pragma once

namespace ds2coop {

constexpr uint32_t kCastRay = 0x2451100;
constexpr uint32_t kLayersMeet = 0x2436940;
constexpr uint32_t kPhysics = 0x6F366B8, kPhysicsWorld = 0x6247788, kLayerTable = 0x6247798;
constexpr uint32_t kLegLayer = 0x4A;
constexpr uint32_t kBodyLayer = 8;
constexpr uint64_t kFootTakes[2] = {0xFFDFFEEFFFFFFFFFull, 0xFFFFFDFFEFFFFFFFull}, kBodyTakes[2] = {0x29680C02ull, 0x8C818000070220ull};
constexpr float kMostLift = 0.55f;
constexpr float kFeetTime = 0.07f;
constexpr float kLegReach = 0.22f;
constexpr int kRides = 14;
constexpr int kOnRope = 11;
constexpr int kFloating = 12;
constexpr float kAnkle = 0.10f;
constexpr float kNear = 0.04f;

struct GroundNote {
    LONG64 qpc;
    float height[2], normal[2][3];
    bool known[2];
    uint8_t kind[2];
    int state;
};
struct Segment {
    float from[3], end[3], to[3], turn[4];
};
struct Feet {
    const BYTE* skeleton = nullptr;
    const BYTE* told = nullptr;
    bool told_good = false;
    int joint[2][4] = {};
    int hand[2] = {};
    GroundNote note[kRing] = {};
    float lift[2] = {};
    float tilt[2][4] = {{0, 0, 0, 1}, {0, 0, 0, 1}};
    float down = 0;
    Segment leg[2][3] = {};
    bool bent = false;
    bool standing = false;
    bool leg_known = false;
    double leg_at[2][4][3] = {};
    bool on = true;
    volatile LONG dead = 0;
    LONG rays = 0, no_ground = 0, fitted = 0, too_far = 0;
    float most = 0;
    uint8_t stand_on[2] = {};
    int8_t trust[128] = {};
    LONG soles[3] = {};
    float body_most = 0, sunk_most = 0;
    LONG differ = 0, layer_known = 0, by_trust = 0;
    LONG64 cost = 0;
    bool (*ray)(const double* from, const double* to, double* hit, float* normal) = nullptr;
    bool (*body_ray)(const double* from, const double* to, double* hit, float* normal) = nullptr;
};
inline Feet g_feet;
inline GroundNote* g_my_ground = g_feet.note;

struct RayHit {
    BYTE* thing;
    uint64_t body, part;
    double at[3];
    float normal[4], share;
    BYTE* material;
};
struct RayFilter {
    const void* const* calls;
    uint32_t layer, group, zero, unused;
    int ignored, room;
    BYTE** list;
    const uint64_t* takes;
    const BYTE* taken[8];
    uint8_t taken_layer[8];
    int takens;
};
static_assert(sizeof(RayHit) == 0x50 && offsetof(RayFilter, takes) == 0x28);
inline int g_ray_layer = -1;
inline void* RayFilterEnd(RayFilter* f, uint32_t) { return f; }
inline void RayFilterClear(RayFilter*) {}
inline uint8_t RayFilterOn(const RayFilter*) { return 1; }
inline uint8_t RayFilterTakes(const RayFilter* f, BYTE* const* hit) {
    const BYTE* thing = *hit;
    const uint32_t layer = thing ? Rd<uint32_t>(thing, 0x50) & 0x7F : 0;
    const uint8_t yes = f->takes[layer >> 6] >> (layer & 63) & 1;
    RayFilter* const mine = const_cast<RayFilter*>(f);
    if (yes && mine->takens < 8) mine->taken[mine->takens] = thing, mine->taken_layer[mine->takens++] = static_cast<uint8_t>(layer);
    return yes;
}
inline bool WorldCanAnswer() {
    const BYTE* world = Global(kPhysicsWorld);
    return Global(kPhysics) && world && Rd<void*>(world, 0x2B0);
}
inline bool LayersAsKnown() {
    static int known = 0;
    BYTE* table = Global(kLayerTable);
    if (known || !table) return known == 1;
    auto meet = [&](int other) { return Call<bool>(kLayersMeet, static_cast<const BYTE*>(table), static_cast<int>(kLegLayer), other); };
    known = meet(1) && meet(0x18) && meet(0x45) && !meet(8) && !meet(9) && !meet(0x53) && !meet(0x37) ? 1 : 2;
    Event("feet: the game's ground search is %s", known == 1 ? "as expected" : "not as expected, it is not used");
    return known == 1;
}
template <uint32_t Layer>
inline bool GameRay(const double* from, const double* to, double* hit, float* normal) {
    static const void* const calls[4] = {reinterpret_cast<const void*>(&RayFilterEnd), reinterpret_cast<const void*>(&RayFilterClear), reinterpret_cast<const void*>(&RayFilterOn), reinterpret_cast<const void*>(&RayFilterTakes)};
    if (!WorldCanAnswer() || !LayersAsKnown()) return false;
    const double ray[6] = {from[0], from[1], from[2], to[0], to[1], to[2]};
    for (double v : ray)
        if (!(fabs(v) < 1e6)) return false;
    alignas(16) RayHit h = {};
    h.body = ~0ull;
    RayFilter f = {calls, Layer, 0xFF, 0, 0, 0, 0, nullptr, Layer == kLegLayer ? kFootTakes : kBodyTakes, {}, {}, 0};
    g_ray_layer = -1;
    t_in_search = true;
    const int n = Call<int>(kCastRay, static_cast<void*>(nullptr), static_cast<const double*>(ray), &h, 1, &f, static_cast<void*>(nullptr), static_cast<uint8_t>(1));
    t_in_search = false;
    if (n != 1 || !(h.share > 0.001f)) return false;
    memcpy(hit, h.at, 24), memcpy(normal, h.normal, 12);
    for (int i = 0; i < f.takens && i < 8; ++i)
        if (f.taken[i] == h.thing) g_ray_layer = f.taken_layer[i];
    return true;
}
inline bool PrepareFeet() {
    const BYTE ray[] = {0x40, 0x55, 0x57, 0x41, 0x56, 0x48, 0x81, 0xEC, 0xE0, 0x00, 0x00, 0x00, 0x48, 0x8D, 0x6C, 0x24};
    const BYTE meet[] = {0x4C, 0x8B, 0xC9, 0x83, 0xFA, 0x7F, 0x74, 0x4F, 0x41, 0x83, 0xF8, 0x7F, 0x74, 0x49, 0x85, 0xD2};
    if (memcmp(g_echo.base + kCastRay, ray, 16) || memcmp(g_echo.base + kLayersMeet, meet, 16)) return false;
    g_feet.ray = &GameRay<kLegLayer>, g_feet.body_ray = &GameRay<kBodyLayer>;
    return true;
}

inline float Dot3(const float* a, const float* b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }
inline void Cross3(const float* a, const float* b, float* o) { o[0] = a[1] * b[2] - a[2] * b[1], o[1] = a[2] * b[0] - a[0] * b[2], o[2] = a[0] * b[1] - a[1] * b[0]; }
inline float Unit3(float* a) {
    const float n = sqrtf(Dot3(a, a));
    if (n > 1e-6f)
        for (int i = 0; i < 3; ++i) a[i] /= n;
    return n;
}
inline void TurnMul(const float* a, const float* b, float* o) {
    const float r[4] = {a[3] * b[0] + a[0] * b[3] + a[1] * b[2] - a[2] * b[1], a[3] * b[1] - a[0] * b[2] + a[1] * b[3] + a[2] * b[0],
                        a[3] * b[2] + a[0] * b[1] - a[1] * b[0] + a[2] * b[3], a[3] * b[3] - a[0] * b[0] - a[1] * b[1] - a[2] * b[2]};
    memcpy(o, r, 16);
}
inline void TurnBack(const float* a, float* o) { o[0] = -a[0], o[1] = -a[1], o[2] = -a[2], o[3] = a[3]; }
inline void TurnPoint(const float* q, const float* v, float* o) {
    float t[3], u[3];
    Cross3(q, v, t);
    for (int i = 0; i < 3; ++i) t[i] *= 2;
    Cross3(q, t, u);
    const float r[3] = {v[0] + q[3] * t[0] + u[0], v[1] + q[3] * t[1] + u[1], v[2] + q[3] * t[2] + u[2]};
    memcpy(o, r, 12);
}
inline void TurnFromTo(const float* a, const float* b, float* q) {
    Cross3(a, b, q);
    q[3] = 1 + Dot3(a, b);
    const float n = sqrtf(q[0] * q[0] + q[1] * q[1] + q[2] * q[2] + q[3] * q[3]);
    if (n < 1e-3f) return void((q[0] = q[1] = q[2] = 0, q[3] = 1));
    for (int i = 0; i < 4; ++i) q[i] /= n;
}
inline int ParentOf(const BYTE* bone, int j) { return Rd<int16_t>(bone, j * 0x20 + 0x1C); }
inline void Whole(const float* joint, const BYTE* bone, int j, float* at, float* turn) {
    memcpy(turn, joint + j * 12, 16), memcpy(at, joint + j * 12 + 4, 12);
    for (int p = ParentOf(bone, j), left = 64; p >= 0 && left > 0; p = ParentOf(bone, p), --left) {
        TurnPoint(joint + p * 12, at, at);
        for (int i = 0; i < 3; ++i) at[i] += joint[p * 12 + 4 + i];
        TurnMul(joint + p * 12, turn, turn);
    }
}
inline void ToWorld(const BYTE* place, const float* at, double* out) {
    const float* t = reinterpret_cast<const float*>(place + 24);
    for (int i = 0; i < 3; ++i) out[i] = Rd<double>(place, i * 8) + at[0] * t[i] + at[1] * t[3 + i] + at[2] * t[6 + i];
}

inline bool FindLegs(const BYTE* skeleton) {
    Feet& f = g_feet;
    if (!skeleton) return false;
    if (skeleton == f.skeleton) return f.joint[0][0] > 0;
    static const char* const names[2][4] = {{"JNT_L_B_100_Leg", "JNT_L_B_101_Leg", "JNT_L_B_102_Foot", "JNT_L_B_103_Toe"}, {"JNT_R_B_100_Leg", "JNT_R_B_101_Leg", "JNT_R_B_102_Foot", "JNT_R_B_103_Toe"}};
    static const char* const hands[2] = {"JNT_L_B_003_Hand", "JNT_R_B_003_Hand"};
    const BYTE* bone = Rd<const BYTE*>(skeleton, 0x38);
    f.skeleton = skeleton;
    memset(f.joint, 0, sizeof(f.joint)), memset(f.hand, 0, sizeof(f.hand));
    for (int j = 0; bone && j < kJoints; ++j) {
        const char* name = Rd<const char*>(bone, j * 0x20 + 0x10);
        for (int s = 0; name && s < 2; ++s) {
            for (int k = 0; k < 4; ++k)
                if (!strcmp(name, names[s][k])) f.joint[s][k] = j;
            if (!strcmp(name, hands[s])) f.hand[s] = j;
        }
    }
    bool good = true;
    for (int s = 0; s < 2; ++s) good = good && f.joint[s][0] > 0 && ParentOf(bone, f.joint[s][1]) == f.joint[s][0] && ParentOf(bone, f.joint[s][2]) == f.joint[s][1] && ParentOf(bone, f.joint[s][3]) == f.joint[s][2];
    if (!good) f.joint[0][0] = 0;
    if (f.told != skeleton || f.told_good != good) Event("feet: his legs are %s", good ? "known" : "not known on this body, the ground is not used");
    f.told = skeleton, f.told_good = good;
    return good;
}

inline bool GroundUnder(const BYTE* place, const float* foot, int kind, float* height, float* normal, int* layer) {
    Feet& f = g_feet;
    double from[3], hit[3];
    float n[3];
    ToWorld(place, foot, from);
    const double base = Rd<double>(place, 16), to[3] = {from[0], from[1], base - 0.75};
    from[2] = base + 0.6;
    ++f.rays;
    auto* const ray = kind ? f.body_ray : f.ray;
    g_ray_layer = -1;
    if (!ray || !ray(from, to, hit, n) || !(n[2] > 0.5f)) return false;
    if (layer) *layer = g_ray_layer >= 0 && g_ray_layer < 128 ? g_ray_layer : -1;
    const float* t = reinterpret_cast<const float*>(place + 24);
    *height = static_cast<float>(hit[2] - base);
    for (int i = 0; i < 3; ++i) normal[i] = n[0] * t[i * 3] + n[1] * t[i * 3 + 1] + n[2] * t[i * 3 + 2];
    return Finite(*height) && Finite(normal[0]) && Finite(normal[1]) && Finite(normal[2]);
}
inline int StandsOn(float ankle, bool legs, float h_legs, bool body, float h_body) {
    const float sole = ankle - kAnkle;
    if (legs && fabsf(h_legs - sole) < kNear) return 0;
    if (body && fabsf(h_body - sole) < kNear && (!legs || h_body - h_legs > 2 * kNear)) return 1;
    return -1;
}
inline void NoteGround(const BYTE* bone) {
    Feet& f = g_feet;
    const LONG64 n = *g_my_poses - 1;
    const PoseRecord& r = g_my_ring[n % kRing];
    GroundNote& g = g_my_ground[n % kRing];
    if (n < 0 || g.qpc == r.qpc) return;
    for (int s = 0; s < 2; ++s) {
        float at[3], turn[4], h[2], normal[2][3];
        int layer = -1;
        Whole(reinterpret_cast<const float*>(r.joints), bone, f.joint[s][2], at, turn);
        const bool legs = GroundUnder(r.transform, at, 0, &h[0], normal[0], nullptr), body = GroundUnder(r.transform, at, 1, &h[1], normal[1], &layer);
        g.known[s] = legs || body;
        if (!g.known[s]) {
            ++f.no_ground;
            continue;
        }
        const int clear = StandsOn(at[2], legs, h[0], body, h[1]);
        int k = clear >= 0 ? clear : f.stand_on[s];
        if (k ? !body : !legs) k = !k;
        f.stand_on[s] = static_cast<uint8_t>(k), g.kind[s] = static_cast<uint8_t>(k);
        g.height[s] = h[k], memcpy(g.normal[s], normal[k], 12);
        const float sole = at[2] - kAnkle, top = legs && body ? (h[0] > h[1] ? h[0] : h[1]) : h[k];
        if (clear >= 0) ++f.soles[clear];
        else if (sole < top - kNear) {
            ++f.soles[2];
            if (top - sole > f.sunk_most) f.sunk_most = top - sole;
        }
        if (clear == 1 && legs && h[1] - h[0] > f.body_most) f.body_most = h[1] - h[0];
        if (clear >= 0 && legs && body && h[1] - h[0] > 2 * kNear && layer >= 0) {
            int8_t& t = f.trust[layer];
            t = static_cast<int8_t>(clear ? (t < 8 ? t + 1 : 8) : (t > -8 ? t - 1 : -8));
        }
    }
    g.qpc = r.qpc, g.state = g_ears.state;
}
inline bool HisGround(const float* foot, int kind, float* height, float* normal) {
    Feet& f = g_feet;
    float h[2], n[2][3];
    int layer = -1;
    const bool legs = GroundUnder(g_body.spot, foot, 0, &h[0], n[0], nullptr), body = GroundUnder(g_body.spot, foot, 1, &h[1], n[1], &layer);
    if (!legs && !body) return false;
    int k = kind;
    if (legs && body && h[0] - h[1] > 2 * kNear) k = 0;
    else if (legs && body && h[1] - h[0] > 0.01f) {
        ++f.differ;
        if (layer >= 0) ++f.layer_known;
        if (layer >= 0 && f.trust[layer]) k = f.trust[layer] > 0, ++f.by_trust;
    }
    if (k ? !body : !legs) k = !k;
    *height = h[k], memcpy(normal, n[k], 12);
    return true;
}
inline int StateThen(const Blend& b) {
    const int at = b.w < 0.5f ? b.older : b.newer;
    return g_feet.note[at].qpc == g_echo.ring[at].qpc ? g_feet.note[at].state : 0;
}
inline int StateShown() { return StateThen(g_body.mix < 0.5f ? g_body.live : g_body.track); }
inline bool NotedGround(const Blend& b, int s, float* height, float* normal, int* kind) {
    const GroundNote &p = g_feet.note[b.older], &q = g_feet.note[b.newer];
    const bool a = p.known[s] && p.qpc == g_echo.ring[b.older].qpc, c = q.known[s] && q.qpc == g_echo.ring[b.newer].qpc;
    if (!a && !c) return false;
    const float w = !a ? 1 : !c ? 0 : b.w;
    *height = p.height[s] * (1 - w) + q.height[s] * w;
    for (int i = 0; i < 3; ++i) normal[i] = p.normal[s][i] * (1 - w) + q.normal[s][i] * w;
    *kind = (w < 0.5f ? p : q).kind[s];
    return true;
}

inline void BendLeg(float* joint, const BYTE* bone, const int* leg, float lift, const float* tilt, Segment* moved) {
    float at[4][3], turn[4][4], up[4], up_at[3], toes[3];
    for (int k = 0; k < 4; ++k) Whole(joint, bone, leg[k], at[k], turn[k]);
    for (int i = 0; i < 3; ++i) toes[i] = at[3][i] - at[2][i];
    Whole(joint, bone, ParentOf(bone, leg[0]), up_at, up);
    float a[3], b[3], to[3] = {at[2][0], at[2][1], at[2][2] + lift}, way[3], side[3];
    for (int i = 0; i < 3; ++i) a[i] = at[1][i] - at[0][i], b[i] = at[2][i] - at[1][i], way[i] = to[i] - at[0][i];
    const float la = sqrtf(Dot3(a, a)), lb = sqrtf(Dot3(b, b));
    float d = Unit3(way);
    const float most = (la + lb) * 0.999f, least = fabsf(la - lb) + 0.05f;
    d = d > most ? most : d < least ? least : d;
    const float along = Dot3(a, way);
    for (int i = 0; i < 3; ++i) side[i] = a[i] - way[i] * along;
    const bool back_knee = Dot3(side, toes) < 0;
    if (Unit3(side) < (back_knee ? 0.12f : 0.01f)) {
        const float ahead = Dot3(toes, way);
        for (int i = 0; i < 3; ++i) side[i] = toes[i] - way[i] * ahead;
        Unit3(side);
    }
    float c = (la * la + d * d - lb * lb) / (2 * la * d);
    c = c > 1 ? 1 : c < -1 ? -1 : c;
    const float s = sqrtf(1 - c * c);
    float a2[3], b2[3], knee[3], foot[3], r1[4], r2[4], bt[3], whole[4];
    for (int i = 0; i < 3; ++i) a2[i] = way[i] * c + side[i] * s, knee[i] = at[0][i] + a2[i] * la, foot[i] = at[0][i] + way[i] * d, b2[i] = foot[i] - knee[i];
    Unit3(a), Unit3(b), Unit3(b2);
    TurnFromTo(a, a2, r1);
    TurnPoint(r1, b, bt);
    TurnFromTo(bt, b2, r2);
    TurnMul(r2, r1, r2);
    const float* turns[3] = {r1, r2, tilt};
    const float* place[3] = {at[0], knee, foot};
    for (int k = 0; k < 3; ++k) {
        memcpy(moved[k].from, at[k], 12), memcpy(moved[k].to, place[k], 12), memcpy(moved[k].turn, turns[k], 16);
        if (k < 2) memcpy(moved[k].end, at[k + 1], 12);
        TurnMul(turns[k], turn[k], whole);
        float back[4];
        TurnBack(up, back);
        TurnMul(back, whole, joint + leg[k] * 12);
        memcpy(up, whole, 16);
    }
    memcpy(moved[2].end, at[3], 12);
}
inline float FromSegment(const float* p, const float* a, const float* b) {
    float ab[3], ap[3], d = 0;
    for (int i = 0; i < 3; ++i) ab[i] = b[i] - a[i], ap[i] = p[i] - a[i];
    const float len = Dot3(ab, ab);
    float t = len > 1e-6f ? Dot3(ap, ab) / len : 0;
    t = t < 0 ? 0 : t > 1 ? 1 : t;
    for (int i = 0; i < 3; ++i) d += (ap[i] - ab[i] * t) * (ap[i] - ab[i] * t);
    return sqrtf(d);
}

constexpr int kMostLegJoints = 160;
inline bool LegsBend(int joints) { return g_feet.bent && joints <= kMostLegJoints; }
inline bool FollowLegs(float* joint, const BYTE* bone, int count) {
    const Feet& f = g_feet;
    if (!f.bent || !bone || count < 1 || count > kMostLegJoints) return false;
    static float at[kMostLegJoints][3], turn[kMostLegJoints][4], hand[2][3];
    static BYTE moves[kMostLegJoints];
    bool any = false;
    for (int s = 0; s < 2; ++s) {
        float unused[4];
        Whole(g_body.pose, Rd<const BYTE*>(f.skeleton, 0x38), f.hand[s], hand[s], unused);
    }
    for (int j = 0; j < count; ++j) {
        const int p = ParentOf(bone, j);
        if (p >= j || fabsf(joint[j * 12 + 8] - 1) > 0.02f) return false;
        memcpy(turn[j], joint + j * 12, 16), memcpy(at[j], joint + j * 12 + 4, 12);
        if (p >= 0) {
            TurnPoint(turn[p], at[j], at[j]);
            for (int i = 0; i < 3; ++i) at[j][i] += at[p][i];
            TurnMul(turn[p], turn[j], turn[j]);
        }
    }
    for (int j = 0; j < count; ++j) {
        float best = kLegReach;
        moves[j] = 0;
        for (int s = 0; s < 2; ++s)
            for (int k = 0; k < 3; ++k) {
                const Segment& g = f.leg[s][k];
                const float d = at[j][2] < f.leg[s][0].from[2] - 0.05f ? FromSegment(at[j], g.from, g.end) : 9;
                if (d < best) best = d, moves[j] = static_cast<BYTE>(1 + s * 3 + k);
            }
        for (int s = 0; s < 2 && moves[j]; ++s)
            if (f.hand[s] && FromSegment(at[j], hand[s], hand[s]) < best) moves[j] = 0;
        any = any || moves[j];
    }
    if (!any) return false;
    for (int j = 0; j < count; ++j) {
        if (!moves[j]) continue;
        const Segment& g = f.leg[(moves[j] - 1) / 3][(moves[j] - 1) % 3];
        float v[3];
        for (int i = 0; i < 3; ++i) v[i] = at[j][i] - g.from[i];
        TurnPoint(g.turn, v, v);
        for (int i = 0; i < 3; ++i) at[j][i] = g.to[i] + v[i];
        TurnMul(g.turn, turn[j], turn[j]);
    }
    for (int j = 0; j < count; ++j) {
        const int p = ParentOf(bone, j);
        if (!moves[j] && (p < 0 || !moves[p])) continue;
        float v[3], back[4] = {0, 0, 0, 1}, q[4];
        memcpy(v, at[j], 12);
        if (p >= 0) {
            for (int i = 0; i < 3; ++i) v[i] -= at[p][i];
            TurnBack(turn[p], back), TurnPoint(back, v, v);
        }
        TurnMul(back, turn[j], q);
        memcpy(joint + j * 12, q, 16), memcpy(joint + j * 12 + 4, v, 12);
    }
    return true;
}

inline void BesideRide(double* at, double dt, const Seat& seat, double* side, double* lift, double* air) {
    const double x = at[0], floor_z = at[2] - seat.above, clear = seat.half + 0.35;
    double want = 2 * seat.half + 0.6, up = 0, hit[3], mine = 0, his = 0;
    float n[3];
    const double from[3] = {x + clear, at[1], floor_z + 1.0}, to[3] = {x + want + clear, at[1], floor_z + 1.0};
    if (g_feet.body_ray(from, to, hit, n)) want = hit[0] - x - clear > 0 ? hit[0] - x - clear : 0;
    auto ground = [&](double px, double* z) {
        const double top[3] = {px, at[1], floor_z + 1.2}, bottom[3] = {px, at[1], floor_z - 1.2};
        const bool found = g_feet.body_ray(top, bottom, hit, n) && n[2] > 0.5f;
        *z = hit[2];
        return found;
    };
    const bool near_me = ground(x - clear, &mine), near_him = want > clear && ground(x + want, &his);
    const double under = near_me && near_him ? mine + (his - mine) * clear / (want + clear) : mine;
    const bool stood = near_me && under - floor_z > -0.6;
    *air = stood ? 0 : *air + dt;
    const double keep = *air > 1.2 ? 0 : *lift;
    if (near_him) up = stood ? his - under : his - floor_z > keep ? his - floor_z : keep;
    else if (stood) want = 0;
    else up = keep;
    g_feet.rays += 3;
    const double k = dt > 0 && dt < 0.5 ? dt / (dt + 0.15) : 1;
    *side += (want - *side) * k, *lift += (up - *lift) * k;
    at[0] += *side, at[2] += *lift;
}
inline void BesideSpot(double* at, double dt, bool floating, const Seat* seat = nullptr) {
    static double side = kSide, lift = 0, air = 0;
    if (seat) return BesideRide(at, dt, *seat, &side, &lift, &air);
    double want = kSide, up = 0, hit[3];
    float n[3];
    const double x = at[0], z = at[2];
    const double from[3] = {x, at[1], z + 1.0}, to[3] = {x + kSide + 0.35, at[1], z + 1.0};
    if (g_feet.body_ray(from, to, hit, n)) want = hit[0] - x - 0.35 > 0 ? hit[0] - x - 0.35 : 0;
    const double mine[3] = {x, at[1], z + 1.2}, under[3] = {x, at[1], z - 1.2};
    const bool stood = !floating && g_feet.body_ray(mine, under, hit, n) && hit[2] - z > -0.35;
    const double ground = stood ? hit[2] : z;
    air = stood ? 0 : air + dt;
    const double keep = floating || air > 1.2 ? 0 : lift, top[3] = {x + want, at[1], z + 1.2}, bottom[3] = {x + want, at[1], z - 1.2};
    if (g_feet.body_ray(top, bottom, hit, n) && n[2] > 0.5f) up = stood ? hit[2] - ground : hit[2] - z > keep ? hit[2] - z : keep;
    else if (stood) want = 0;
    else up = keep;
    g_feet.rays += 3;
    const double k = dt > 0 && dt < 0.5 ? dt / (dt + 0.15) : 1;
    side += (want - side) * k, lift += (up - lift) * k;
    at[0] += side, at[2] += lift;
}

inline void FitFeet(const BYTE* skeleton, double dt) {
    Feet& f = g_feet;
    f.bent = false, f.standing = false, f.leg_known = false;
    if (!FindLegs(skeleton)) return;
    const LONG64 t0 = Now();
    const BYTE* bone = Rd<const BYTE*>(skeleton, 0x38);
    if (!g_apart) NoteGround(bone);
    float want[2] = {}, tilt[2][4] = {{0, 0, 0, 1}, {0, 0, 0, 1}};
    const float mix = g_body.mix, k = dt > 0 && dt < 0.5 ? static_cast<float>(dt / (dt + kFeetTime)) : 1;
    for (int s = 0; s < 2 && f.on && StateShown() != kFloating && StateShown() != kRides && StateShown() != kOnRope; ++s) {
        float at[3], turn[4], mine[2], under, normal[2][3], his[3], same[4];
        int kinds[2] = {};
        const bool live = mix < 1 && NotedGround(g_body.live, s, &mine[0], normal[0], &kinds[0]),
                   track = mix > 0 && NotedGround(g_body.track, s, &mine[1], normal[1], &kinds[1]);
        if (!live && !track) continue;
        Whole(g_body.pose, bone, f.joint[s][2], at, turn);
        const float w = !live ? 1 : !track ? 0 : mix, ref = (live ? mine[0] * (1 - w) : 0) + (track ? mine[1] * w : 0);
        float air = (at[2] - ref - 0.35f) / 0.45f;
        const float deep = (-ref - 0.35f) / 0.15f;
        if (deep > air) air = deep;
        air = air < 0 ? 0 : air > 1 ? 1 : air;
        if (air >= 1) continue;
        f.standing = true;
        if (!HisGround(at, w < 0.5f ? kinds[0] : kinds[1], &under, his)) {
            ++f.no_ground;
            continue;
        }
        if (fabsf(under - ref) > kMostLift) {
            ++f.too_far;
            continue;
        }
        float n[3];
        for (int i = 0; i < 3; ++i) n[i] = (live ? normal[0][i] * (1 - w) : 0) + (track ? normal[1][i] * w : 0);
        want[s] = (under - ref) * (1 - air);
        if (Unit3(n) > 0.5f && Unit3(his) > 0.5f) {
            TurnFromTo(n, his, same);
            float part = 1 - air;
            if (same[3] < 0.94f) part *= 0.3f;
            for (int i = 0; i < 4; ++i) tilt[s][i] = (i == 3 ? 1 - part : 0) + same[i] * part;
        }
    }
    float biggest = 0;
    for (int s = 0; s < 2; ++s) {
        f.lift[s] += (want[s] - f.lift[s]) * k;
        float len = 0;
        for (int i = 0; i < 4; ++i) f.tilt[s][i] += (tilt[s][i] - f.tilt[s][i]) * k, len += f.tilt[s][i] * f.tilt[s][i];
        for (int i = 0; i < 4; ++i) f.tilt[s][i] /= sqrtf(len);
        const float turned = fabsf(f.tilt[s][0]) + fabsf(f.tilt[s][1]);
        if (fabsf(f.lift[s]) < 0.002f && !want[s]) f.lift[s] = 0;
        biggest = biggest > fabsf(f.lift[s]) ? biggest : fabsf(f.lift[s]);
        biggest = biggest > turned * 0.1f ? biggest : turned * 0.1f;
    }
    f.down = f.lift[0] < f.lift[1] ? f.lift[0] : f.lift[1];
    if (biggest > 0.004f) {
        for (int s = 0; s < 2; ++s) BendLeg(g_body.pose, bone, f.joint[s], f.lift[s] - f.down, f.tilt[s], f.leg[s]);
        g_show.at[2] += f.down;
        memcpy(g_body.spot + 16, &g_show.at[2], 8);
        f.bent = true, ++f.fitted;
        if (biggest > f.most) f.most = biggest;
    }
    for (int s = 0; s < 2; ++s)
        for (int j = 0; j < 4; ++j) {
            float at[3], turn[4];
            Whole(g_body.pose, bone, f.joint[s][j], at, turn);
            ToWorld(g_body.spot, at, f.leg_at[s][j]);
        }
    f.leg_known = true;
    f.cost += Now() - t0;
}
inline void ForgetFeet() {
    Feet& f = g_feet;
    f.skeleton = nullptr, f.bent = false, f.standing = false, f.leg_known = false, f.lift[0] = f.lift[1] = f.down = 0;
    for (auto& t : f.tilt) t[0] = t[1] = t[2] = 0, t[3] = 1;
    for (GroundNote& n : f.note) n.known[0] = n.known[1] = false;
    f.stand_on[0] = f.stand_on[1] = 0;
}

}
