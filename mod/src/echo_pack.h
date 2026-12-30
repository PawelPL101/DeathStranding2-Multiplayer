#pragma once

namespace ds2coop {

constexpr int kMoments = 64;
constexpr float kTurnStep = 46340.0f;
constexpr double kPlaceStep = 8192;
constexpr int32_t kTurnMost = 47000, kJointFar = 1 << 22;
constexpr int64_t kWorldFar = 1ll << 34;
constexpr double kFaceStep = 2048, kNormalStep = 4096;
constexpr int kAllJoints = kJoints + kFrameJoints;
constexpr int kPackedMost = 40000;

struct PackedSpot {
    int32_t at[3];
    int32_t turn[3];
    int32_t top;
};
struct PackedMoment {
    uint32_t number;
    int64_t time;
    int64_t at[3];
    PackedSpot stand;
    int items, joints, faces, layers;
    uint32_t word[30];
    LayerNow layer[kLayers];
    struct Item { int slot, id, joint_at; uint32_t word[12]; PackedSpot spot; } item[kPieces];
    struct Face { int slot, count; int32_t rest, value[kFaceValues]; } face[kFaces];
    PackedSpot joint[kAllJoints];
    int16_t from[kAllJoints];
    bool odd;
    float stretch[kAllJoints][5];
    int32_t ground[2][4];
    int32_t doing;
};

struct BitsOut {
    static constexpr bool writes = true;
    BYTE* p;
    int room, at = 0;
    bool bad = false;
    BitsOut(BYTE* to, int bytes) : p(to), room(bytes * 8) { memset(to, 0, static_cast<size_t>(bytes)); }
    void Bits(uint32_t& v, int n) {
        if (bad || at + n > room || (n < 32 && v >> n)) return void(bad = true);
        uint64_t put = static_cast<uint64_t>(v) << (at & 7);
        for (BYTE* to = p + (at >> 3); put; put >>= 8) *to++ |= static_cast<BYTE>(put);
        at += n;
    }
};
struct BitsIn {
    static constexpr bool writes = false;
    const BYTE* p;
    int room, at = 0;
    bool bad = false;
    BitsIn(const BYTE* from, int bytes) : p(from), room(bytes * 8) {}
    void Bits(uint32_t& v, int n) {
        v = 0;
        if (bad || at + n > room) return void(bad = true);
        uint64_t got = 0;
        const int first = at >> 3, last = (at + n + 7) >> 3;
        for (int i = first; i < last; ++i) got |= static_cast<uint64_t>(p[i]) << ((i - first) * 8);
        v = static_cast<uint32_t>(got >> (at & 7)) & (n < 32 ? (1u << n) - 1 : ~0u);
        at += n;
    }
};

template <class S> bool Flag(S& s, bool yes) {
    uint32_t v = yes;
    s.Bits(v, 1);
    return v != 0;
}
template <class S> void Small(S& s, int& v, int n, int less = 0) {
    uint32_t u = static_cast<uint32_t>(v - less);
    s.Bits(u, n);
    if (!S::writes) v = static_cast<int>(u) + less;
}
template <class S> void Close(S& s, int32_t* now, const int32_t* was, int n, int wide) {
    uint32_t off[8], most = 0;
    if (S::writes)
        for (int i = 0; i < n; ++i) {
            const uint32_t d = static_cast<uint32_t>(now[i]) - static_cast<uint32_t>(was[i]);
            off[i] = (d << 1) ^ (d >> 31 ? ~0u : 0u), most |= off[i];
        }
    const uint32_t all = (1u << wide) - 1;
    uint32_t w = 0;
    while (w < 32 && most >> w) ++w;
    if (w >= all) w = all;
    s.Bits(w, wide);
    const int bits = w == all ? 32 : static_cast<int>(w);
    for (int i = 0; i < n && bits; ++i) s.Bits(off[i], bits);
    if (!S::writes)
        for (int i = 0; i < n; ++i) {
            const uint32_t o = bits ? off[i] : 0;
            now[i] = static_cast<int32_t>(static_cast<uint32_t>(was[i]) + ((o >> 1) ^ (o & 1 ? ~0u : 0u)));
        }
}
template <class S> void Words(S& s, uint32_t* now, const uint32_t* was, int n) {
    if (Flag(s, S::writes && !memcmp(now, was, n * 4u))) {
        if (!S::writes) memcpy(now, was, n * 4u);
        return;
    }
    for (int i = 0; i < n; ++i) {
        if (Flag(s, S::writes && now[i] == was[i])) {
            if (!S::writes) now[i] = was[i];
        } else {
            s.Bits(now[i], 32);
        }
    }
}
inline bool SameTurn(const PackedSpot& a, const PackedSpot& b) { return a.top == b.top && !memcmp(a.turn, b.turn, 12); }
inline bool SameSpot(const PackedSpot& a, const PackedSpot& b) { return !memcmp(&a, &b, sizeof(PackedSpot)); }
template <class S> void Turned(S& s, PackedSpot& now, const PackedSpot& was) {
    static const int32_t none[3] = {};
    if (Flag(s, S::writes && now.top == was.top)) {
        if (!S::writes) now.top = was.top;
        Close(s, now.turn, was.turn, 3, 4);
    } else {
        Small(s, now.top, 2);
        Close(s, now.turn, none, 3, 5);
    }
    for (int i = 0; i < 3; ++i) s.bad |= now.turn[i] > kTurnMost || now.turn[i] < -kTurnMost;
}
template <class S> void Spotted(S& s, PackedSpot& now, const PackedSpot& was) {
    if (Flag(s, S::writes && SameTurn(now, was))) {
        if (!S::writes) now.top = was.top, memcpy(now.turn, was.turn, 12);
    } else {
        Turned(s, now, was);
    }
    if (Flag(s, S::writes && !memcmp(now.at, was.at, 12))) {
        if (!S::writes) memcpy(now.at, was.at, 12);
    } else {
        Close(s, now.at, was.at, 3, 5);
    }
    for (int i = 0; i < 3; ++i) s.bad |= now.at[i] > kJointFar || now.at[i] < -kJointFar;
}

struct PackedMatches {
    int item[kPieces], face[kFaces];
    int16_t joint[kAllJoints], back[kAllJoints];
};
inline void Match(const PackedMoment& now, const PackedMoment& was, PackedMatches* m) {
    for (int i = 0; i < kAllJoints; ++i) m->joint[i] = m->back[i] = i < kJoints && was.number ? static_cast<int16_t>(i) : static_cast<int16_t>(-1);
    static thread_local int16_t ends[2][kFrameJoints + 1];
    for (int side = 0; side < 2; ++side) {
        const PackedMoment& x = side ? was : now;
        memset(ends[side], 0, sizeof(ends[side]));
        for (int i = 0; i < x.items; ++i) ends[side][x.item[i].joint_at] = 1;
        for (int i = 0; i < x.layers; ++i) ends[side][x.layer[i].joint_at] = 1;
        int end = x.joints;
        for (int i = x.joints; i >= 0; --i) {
            const bool starts = ends[side][i] != 0;
            ends[side][i] = static_cast<int16_t>(end);
            if (starts) end = i;
        }
    }
    auto run = [&](int a, int b) {
        const int n = ends[0][a] - a;
        if (n != ends[1][b] - b) return;
        for (int k = 0; k < n; ++k) m->joint[kJoints + a + k] = static_cast<int16_t>(kJoints + b + k), m->back[kJoints + b + k] = static_cast<int16_t>(kJoints + a + k);
    };
    for (int i = 0; i < now.items; ++i) {
        m->item[i] = -1;
        for (int k = 0; k < was.items && m->item[i] < 0; ++k)
            if (was.item[k].slot == now.item[i].slot && was.item[k].id == now.item[i].id) m->item[i] = k;
        if (m->item[i] >= 0) run(now.item[i].joint_at, was.item[m->item[i]].joint_at);
    }
    for (int i = 0; i < now.layers; ++i)
        for (int k = 0; k < was.layers; ++k)
            if (was.layer[k].slot == now.layer[i].slot && was.layer[k].order == now.layer[i].order && was.layer[k].model_res == now.layer[i].model_res) {
                run(now.layer[i].joint_at, was.layer[k].joint_at);
                break;
            }
    for (int i = 0; i < now.faces; ++i) {
        m->face[i] = -1;
        for (int k = 0; k < was.faces; ++k)
            if (was.face[k].slot == now.face[i].slot && was.face[k].count == now.face[i].count) m->face[i] = k;
    }
}

inline bool SameShape(const PackedMoment& a, const PackedMoment& b) {
    if (a.items != b.items || a.joints != b.joints || a.faces != b.faces || a.layers != b.layers) return false;
    for (int i = 0; i < a.items; ++i)
        if (memcmp(&a.item[i], &b.item[i], 12)) return false;
    for (int i = 0; i < a.faces; ++i)
        if (a.face[i].slot != b.face[i].slot || a.face[i].count != b.face[i].count) return false;
    return !memcmp(a.layer, b.layer, sizeof(LayerNow) * a.layers);
}
template <class S> void Shape(S& s, PackedMoment& now, const PackedMoment& was) {
    if (Flag(s, S::writes && SameShape(now, was))) {
        if (S::writes) return;
        now.items = was.items, now.joints = was.joints, now.faces = was.faces, now.layers = was.layers;
        for (int i = 0; i < now.items; ++i) memcpy(&now.item[i], &was.item[i], 12);
        for (int i = 0; i < now.faces; ++i) now.face[i].slot = was.face[i].slot, now.face[i].count = was.face[i].count;
        memcpy(now.layer, was.layer, sizeof(LayerNow) * now.layers);
        return;
    }
    Small(s, now.items, 8), Small(s, now.joints, 12), Small(s, now.faces, 2), Small(s, now.layers, 5);
    if (s.bad || now.items > kPieces || now.joints > kFrameJoints || now.faces > kFaces || now.layers > kLayers) return void(s.bad = true);
    for (int i = 0; i < now.items; ++i) {
        PackedMoment::Item& t = now.item[i];
        Small(s, t.slot, 7), Small(s, t.id, 31), Small(s, t.joint_at, 12);
        s.bad |= t.joint_at > now.joints;
        for (int k = 0; k < i; ++k) s.bad |= now.item[k].slot == t.slot;
    }
    for (int i = 0; i < now.faces; ++i) {
        Small(s, now.face[i].slot, 8, -1), Small(s, now.face[i].count, 9);
        s.bad |= now.face[i].slot >= kPieces || now.face[i].count > kFaceValues;
    }
    for (int i = 0; i < now.layers; ++i) {
        LayerNow& t = now.layer[i];
        Small(s, t.slot, 8, -1), Small(s, t.order, 5), Small(s, t.joints, 7), Small(s, t.joint_at, 12);
        uint32_t id[4];
        memcpy(id, &t.model_res, 16);
        for (uint32_t& v : id) s.Bits(v, 32);
        memcpy(&t.model_res, id, 16);
        s.bad |= t.slot >= kPieces || t.joints > kLayerJoints || t.joint_at + t.joints > now.joints;
    }
}

inline bool SaneWords(const PackedMoment& m) {
    for (int i = 12; i < 25; ++i) {
        float v;
        memcpy(&v, &m.word[i], 4);
        if (!(fabsf(v) <= 1e9f)) return false;
    }
    return m.word[2] <= kMaxRecords;
}

template <class S> bool Pass(S& s, PackedMoment& now, const PackedMoment& was) {
    static const PackedMoment::Item no_item = {};
    static const PackedMoment::Face no_face = {};
    static const PackedSpot no_spot = {};
    static thread_local PackedMatches m;
    {
        int32_t part[8], old[8];
        const int64_t now4[4] = {now.time, now.at[0], now.at[1], now.at[2]}, was4[4] = {was.time, was.at[0], was.at[1], was.at[2]};
        int64_t got[4];
        for (int i = 0; i < 4; ++i) {
            const int64_t d = S::writes ? now4[i] - was4[i] : 0;
            part[0] = static_cast<int32_t>(d), old[0] = 0;
            const bool near_it = Flag(s, S::writes && d == part[0]);
            part[1] = static_cast<int32_t>(d >> 32), old[1] = 0;
            Close(s, part, old, near_it ? 1 : 2, 5);
            got[i] = was4[i] + (near_it ? static_cast<int64_t>(part[0]) : static_cast<int64_t>(static_cast<uint64_t>(static_cast<uint32_t>(part[1])) << 32 | static_cast<uint32_t>(part[0])));
        }
        if (!S::writes) now.time = got[0], memcpy(now.at, got + 1, 24);
        s.bad |= now.time < 0 || now.time > 1ll << 50;
        for (int64_t v : now.at) s.bad |= v > kWorldFar || v < -kWorldFar;
    }
    if (!Flag(s, S::writes && SameTurn(now.stand, was.stand))) Turned(s, now.stand, was.stand);
    else if (!S::writes) now.stand = was.stand;
    Words(s, now.word, was.word, 30);
    s.bad |= !SaneWords(now);
    if (Flag(s, S::writes && !memcmp(now.ground, was.ground, sizeof(now.ground)) && now.doing == was.doing)) {
        if (!S::writes) memcpy(now.ground, was.ground, sizeof(now.ground)), now.doing = was.doing;
    } else {
        for (int i = 0; i < 2; ++i) Close(s, now.ground[i], was.ground[i], 1, 5), Close(s, now.ground[i] + 1, was.ground[i] + 1, 3, 4);
        Close(s, &now.doing, &was.doing, 1, 5);
        for (int i = 0; i < 8; ++i) s.bad |= now.ground[i / 4][i % 4] > kJointFar || now.ground[i / 4][i % 4] < -kJointFar;
    }
    Shape(s, now, was);
    if (s.bad) return false;
    Match(now, was, &m);
    for (int i = 0; i < now.items; ++i) {
        const PackedMoment::Item& old = m.item[i] >= 0 ? was.item[m.item[i]] : no_item;
        Words(s, now.item[i].word, old.word, 12);
        s.bad |= now.item[i].word[2] > kMaxRecords;
        Spotted(s, now.item[i].spot, old.spot);
    }
    for (int i = 0; i < now.faces; ++i) {
        PackedMoment::Face& t = now.face[i];
        const PackedMoment::Face& old = m.face[i] >= 0 ? was.face[m.face[i]] : no_face;
        Small(s, t.rest, 8);
        for (int k = 0; k < t.count; k += 4) Close(s, t.value + k, old.value + k, t.count - k < 4 ? t.count - k : 4, 4);
    }
    const int all = kJoints + now.joints;
    auto before = [&](int j) {
        const int b = m.joint[j];
        return b < 0 || was.from[b] < 0 ? -1 : static_cast<int>(m.back[was.from[b]]);
    };
    auto spot = [&](int j) -> const PackedSpot& { return m.joint[j] < 0 ? no_spot : was.joint[m.joint[j]]; };
    auto still = [&](int j) { return now.from[j] == before(j) && (now.from[j] >= 0 || SameSpot(now.joint[j], spot(j))); };
    for (int at = 0; at < all; at += 8) {
        const int end = at + 8 < all ? at + 8 : all;
        bool none = S::writes;
        for (int j = at; j < end && none; ++j) none = still(j);
        none = Flag(s, none);
        for (int j = at; j < end && !s.bad; ++j) {
            const int src = before(j);
            if (none || Flag(s, S::writes && still(j))) {
                if (S::writes) continue;
                now.from[j] = static_cast<int16_t>(src);
                now.joint[j] = src < 0 ? spot(j) : now.joint[src];
                s.bad |= src >= j;
            } else if (Flag(s, S::writes && now.from[j] >= 0)) {
                int f = now.from[j];
                Small(s, f, 12);
                if (f >= j) s.bad = true;
                else if (!S::writes) now.from[j] = static_cast<int16_t>(f), now.joint[j] = now.joint[f];
            } else {
                if (!S::writes) now.from[j] = -1;
                Spotted(s, now.joint[j], spot(j));
            }
        }
    }
    now.odd = Flag(s, S::writes && now.odd);
    for (int j = 0; now.odd && j < all && !s.bad; ++j) {
        static const float usual[5] = {0, 1, 1, 1, 1};
        if (Flag(s, S::writes && !memcmp(now.stretch[j], usual, 20))) {
            if (!S::writes) memcpy(now.stretch[j], usual, 20);
            continue;
        }
        for (float& v : now.stretch[j]) {
            uint32_t u;
            memcpy(&u, &v, 4), s.Bits(u, 32), memcpy(&v, &u, 4);
            s.bad |= !(fabsf(v) <= 1e4f);
        }
    }
    return !s.bad;
}

inline bool ToTurn(const float* q, int like, PackedSpot* o) {
    const double len2 = static_cast<double>(q[0]) * q[0] + static_cast<double>(q[1]) * q[1] + static_cast<double>(q[2]) * q[2] + static_cast<double>(q[3]) * q[3];
    if (!(len2 > 0.25 && len2 < 4)) return false;
    int top = 0;
    for (int i = 1; i < 4; ++i)
        if (fabsf(q[i]) > fabsf(q[top])) top = i;
    if (like >= 0 && q[like] * static_cast<double>(q[like]) > 0.4 * len2) top = like;
    const double k = (q[top] < 0 ? -kTurnStep : kTurnStep) / sqrt(len2);
    for (int i = 0, n = 0; i < 4; ++i)
        if (i != top) o->turn[n++] = static_cast<int32_t>(lround(q[i] * k));
    o->top = top;
    return true;
}
inline void FromTurn(const PackedSpot& s, float* q) {
    float left = 1, part[3];
    for (int i = 0; i < 3; ++i) part[i] = static_cast<float>(s.turn[i]) / kTurnStep, left -= part[i] * part[i];
    for (int i = 0, n = 0; i < 4; ++i) q[i] = i == s.top ? sqrtf(left > 0 ? left : 0) : part[n++];
    const float len = 1 / sqrtf(q[0] * q[0] + q[1] * q[1] + q[2] * q[2] + q[3] * q[3]);
    for (int i = 0; i < 4; ++i) q[i] *= len;
}
inline void QuatToRows(const float* q, float* turn) {
    const float x = q[0], y = q[1], z = q[2], w = q[3];
    turn[0] = 1 - 2 * (y * y + z * z), turn[3] = 2 * (x * y - z * w), turn[6] = 2 * (x * z + y * w);
    turn[1] = 2 * (x * y + z * w), turn[4] = 1 - 2 * (x * x + z * z), turn[7] = 2 * (y * z - x * w);
    turn[2] = 2 * (x * z - y * w), turn[5] = 2 * (y * z + x * w), turn[8] = 1 - 2 * (x * x + y * y);
}
template <class T> bool ToPlace(const T* at, int32_t* o) {
    for (int i = 0; i < 3; ++i) {
        const double v = static_cast<double>(at[i]) * kPlaceStep;
        if (!(v > -kJointFar && v < kJointFar)) return false;
        o[i] = static_cast<int32_t>(lround(v));
    }
    return true;
}
inline thread_local int g_refused_why = 0, g_refused_at = 0;
inline bool Refused(int why, int at = 0) { return g_refused_why = why, g_refused_at = at, false; }
inline bool ToMoment(const PoseRecord& r, const Frame& f, const GroundNote& g, int64_t time, const PackedMoment& was, PackedMoment* m) {
    if (f.items < 0 || f.items > kPieces || f.joints < 0 || f.joints > kFrameJoints || f.faces < 0 || f.faces > kFaces || f.layers < 0 || f.layers > kLayers) return Refused(1);
    m->time = time, m->items = f.items, m->joints = f.joints, m->faces = f.faces, m->layers = f.layers;
    double at[3];
    float rows[9], q[4];
    memcpy(at, r.transform, 24), memcpy(rows, r.transform + 24, 36);
    for (int i = 0; i < 3; ++i) {
        if (!(fabs(at[i]) < 1e6)) return Refused(2);
        m->at[i] = llround(at[i] * kPlaceStep);
    }
    TurnToQuat(rows, q);
    m->stand = {};
    if (!ToTurn(q, was.number ? was.stand.top : -1, &m->stand)) return Refused(3);
    memset(m->word, 0, sizeof(m->word));
    static_assert(sizeof(PartList) == 40, "the list of parts changed");
    memcpy(m->word, &f.lights, 8), memcpy(m->word + 2, &f.parts.count, 4), memcpy(m->word + 3, f.parts.on, 32);
    memcpy(m->word + 11, &f.wet_seq, 4), memcpy(m->word + 12, f.glow, 16), memcpy(m->word + 16, f.strips, 32);
    memcpy(m->word + 24, &f.wet_age, 4), m->word[25] = f.wet_kind | f.wet_first << 8 | static_cast<uint32_t>(f.pace & 0x1FFF) << 16 | static_cast<uint32_t>(f.guitar & 7) << 29, memcpy(m->word + 26, &f.charger, 16);
    if (!SaneWords(*m)) return Refused(4);
    memset(m->ground, 0, sizeof(m->ground));
    m->doing = g.state << 4 | (g.known[0] ? 1 : 0) | (g.known[1] ? 2 : 0) | (g.kind[0] & 1) << 2 | (g.kind[1] & 1) << 3;
    if (g.state < 0 || g.state > 255) return Refused(5);
    for (int i = 0; i < 2; ++i) {
        if (!g.known[i]) continue;
        const float v[4] = {g.height[i], g.normal[i][0], g.normal[i][1], g.normal[i][2]};
        for (int k = 0; k < 4; ++k) {
            if (!(fabsf(v[k]) < 500)) return Refused(6);
            m->ground[i][k] = static_cast<int32_t>(lround(v[k] * (k ? kNormalStep : kPlaceStep)));
        }
    }
    memcpy(m->layer, f.layer, sizeof(LayerNow) * f.layers);
    for (int i = 0; i < f.items; ++i) {
        const ItemNow& t = f.item[i];
        PackedMoment::Item& o = m->item[i];
        o.slot = t.slot, o.id = t.id, o.joint_at = t.joint_at, o.spot = {};
        memset(o.word, 0, sizeof(o.word));
        memcpy(o.word, &t.lights, 8), memcpy(o.word + 2, &t.parts.count, 4), memcpy(o.word + 3, t.parts.on, 32);
        int like = -1;
        for (int k = 0; k < was.items && like < 0; ++k)
            if (was.item[k].slot == t.slot) like = was.item[k].spot.top;
        TurnToQuat(t.turn, q);
        if (t.joint_at < 0 || t.joint_at > f.joints || !ToPlace(t.at, o.spot.at) || !ToTurn(q, like, &o.spot)) return Refused(100 + i, 7);
    }
    for (int i = 0; i < f.faces; ++i) {
        const FaceNow& t = f.face[i];
        if (t.count < 0 || t.count > kFaceValues) return Refused(8);
        m->face[i].slot = t.slot, m->face[i].count = t.count, m->face[i].rest = t.rest;
        for (int k = 0; k < t.count; ++k) {
            if (!(fabsf(t.value[k]) < 1000)) return Refused(9);
            m->face[i].value[k] = static_cast<int32_t>(lround(t.value[k] * kFaceStep));
        }
    }
    return true;
}
struct JointFinder {
    int16_t first[2048];
    static uint32_t Key(const float* j) {
        uint32_t u[7], h = 2166136261u;
        memcpy(u, j, 28);
        for (uint32_t v : u) h = (h ^ v) * 16777619u, h ^= h >> 15;
        return h & 2047;
    }
};
inline bool ToJoints(const PoseRecord& r, const Frame& f, const PackedMoment& was, const PackedMatches& m, PackedMoment* o) {
    static thread_local JointFinder find;
    memset(find.first, 0xFF, sizeof(find.first));
    auto raw = [&](int j) { return j < kJoints ? reinterpret_cast<const float*>(r.joints) + j * 12 : f.joint + (j - kJoints) * 12; };
    const int all = kJoints + f.joints;
    o->odd = false;
    for (int j = 0; j < all; ++j) {
        const float* p = raw(j);
        static const float usual[5] = {0, 1, 1, 1, 1};
        memcpy(o->stretch[j], p + 7, 20);
        if (memcmp(p + 7, usual, 20)) {
            o->odd = true;
            for (int k = 7; k < 12; ++k)
                if (!Finite(p[k])) return Refused(21, j);
        }
        const int b = m.joint[j];
        const uint32_t key = JointFinder::Key(p);
        int same = -1;
        if (b >= 0 && was.from[b] >= 0) {
            const int s = m.back[was.from[b]];
            if (s >= 0 && s < j && !memcmp(raw(s), p, 28)) same = s;
        }
        if (same < 0 && j >= kJoints && find.first[key] >= 0 && !memcmp(raw(find.first[key]), p, 28)) same = find.first[key];
        if (find.first[key] < 0) find.first[key] = static_cast<int16_t>(j);
        o->from[j] = static_cast<int16_t>(same);
        if (same >= 0) {
            o->joint[j] = o->joint[same];
            continue;
        }
        if (!ToTurn(p, b >= 0 ? was.joint[b].top : -1, &o->joint[j]) || !ToPlace(p + 4, o->joint[j].at)) return Refused(22, j);
    }
    return true;
}
inline void FromMoment(const PackedMoment& m, PoseRecord* r, Frame* f, GroundNote* g, LONG64 qpc) {
    r->qpc = f->qpc = qpc, r->dt = 0, r->channels = 0;
    memset(r->transform, 0, sizeof(r->transform));
    double at[3];
    float q[4], rows[9];
    for (int i = 0; i < 3; ++i) at[i] = static_cast<double>(m.at[i]) / kPlaceStep;
    FromTurn(m.stand, q), QuatToRows(q, rows);
    memcpy(r->transform, at, 24), memcpy(r->transform + 24, rows, 36);
    g->qpc = qpc, g->state = m.doing >> 4 & 255;
    for (int i = 0; i < 2; ++i) {
        g->known[i] = (m.doing >> i & 1) != 0, g->kind[i] = static_cast<uint8_t>(m.doing >> (2 + i) & 1);
        g->height[i] = static_cast<float>(m.ground[i][0] / kPlaceStep);
        for (int k = 0; k < 3; ++k) g->normal[i][k] = static_cast<float>(m.ground[i][1 + k] / kNormalStep);
    }
    f->items = m.items, f->joints = m.joints, f->faces = m.faces, f->layers = m.layers;
    memcpy(&f->lights, m.word, 8), memcpy(&f->parts.count, m.word + 2, 4), memcpy(f->parts.on, m.word + 3, 32);
    memcpy(&f->wet_seq, m.word + 11, 4), memcpy(f->glow, m.word + 12, 16), memcpy(f->strips, m.word + 16, 32);
    memcpy(&f->wet_age, m.word + 24, 4), f->wet_kind = static_cast<BYTE>(m.word[25]), f->wet_first = static_cast<BYTE>(m.word[25] >> 8), f->pace = static_cast<uint16_t>(m.word[25] >> 16 & 0x1FFF), f->guitar = static_cast<BYTE>(m.word[25] >> 29), memcpy(&f->charger, m.word + 26, 16);
    memcpy(f->layer, m.layer, sizeof(LayerNow) * m.layers);
    for (int i = 0; i < m.items; ++i) {
        const PackedMoment::Item& t = m.item[i];
        ItemNow& o = f->item[i];
        o.slot = t.slot, o.id = t.id, o.joint_at = t.joint_at;
        memcpy(&o.lights, t.word, 8), memcpy(&o.parts.count, t.word + 2, 4), memcpy(o.parts.on, t.word + 3, 32);
        for (int k = 0; k < 3; ++k) o.at[k] = t.spot.at[k] / kPlaceStep;
        FromTurn(t.spot, q), QuatToRows(q, o.turn);
    }
    for (int i = 0; i < m.faces; ++i) {
        const PackedMoment::Face& t = m.face[i];
        f->face[i].slot = t.slot, f->face[i].count = t.count, f->face[i].rest = static_cast<BYTE>(t.rest);
        for (int k = 0; k < t.count; ++k) f->face[i].value[k] = static_cast<float>(t.value[k] / kFaceStep);
    }
    for (int j = 0; j < kJoints + m.joints; ++j) {
        float* o = j < kJoints ? reinterpret_cast<float*>(r->joints) + j * 12 : f->joint + (j - kJoints) * 12;
        FromTurn(m.joint[j], o);
        for (int k = 0; k < 3; ++k) o[4 + k] = static_cast<float>(m.joint[j].at[k] / kPlaceStep);
        o[7] = 0, o[8] = o[9] = o[10] = o[11] = 1;
        if (m.odd) memcpy(o + 7, m.stretch[j], 20);
    }
}

struct Packer {
    PackedMoment* kept = nullptr;
    uint32_t next = 1, known = 0;
    int refused = 0;
};
inline bool OpenMoments(PackedMoment** m) {
    if (!*m) *m = static_cast<PackedMoment*>(VirtualAlloc(nullptr, sizeof(PackedMoment) * kMoments, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
    return *m != nullptr;
}
inline const PackedMoment& NoMoment() {
    static const PackedMoment none = {};
    return none;
}
inline int Pack(Packer* p, const PoseRecord& r, const Frame& f, const GroundNote& g, int64_t time, BYTE* out, int room) {
    if (room < 16 || !OpenMoments(&p->kept)) return 0;
    const PackedMoment* was = &NoMoment();
    if (p->known && p->next - p->known < kMoments && p->kept[p->known % kMoments].number == p->known) was = &p->kept[p->known % kMoments];
    PackedMoment* now = &p->kept[p->next % kMoments];
    static thread_local PackedMatches m;
    now->number = 0;
    if (!ToMoment(r, f, g, time, *was, now)) return ++p->refused, 0;
    Match(*now, *was, &m);
    if (!ToJoints(r, f, *was, m, now)) return ++p->refused, 0;
    BitsOut s(out + 5, room - 5);
    if (!Pass(s, *now, *was)) return Refused(50), ++p->refused, 0;
    memcpy(out, &p->next, 4), out[4] = static_cast<BYTE>(was->number ? p->next - was->number : 0);
    now->number = p->next++;
    return 5 + (s.at + 7) / 8;
}
inline void Arrived(Packer* p, uint32_t number) {
    if (number && number < p->next && number > p->known) p->known = number;
}
struct Unpacker {
    PackedMoment* kept = nullptr;
    uint32_t newest = 0;
    int bad = 0, old = 0, no_base = 0;
};
constexpr uint32_t kNumberAhead = 4096;
inline const PackedMoment* Unpack(Unpacker* u, const BYTE* in, int bytes) {
    if (bytes < 6 || bytes > kPackedMost || !OpenMoments(&u->kept)) return ++u->bad, nullptr;
    uint32_t number;
    memcpy(&number, in, 4);
    const uint32_t back = in[4];
    if (!number || back >= kMoments || back >= number) return ++u->bad, nullptr;
    if (u->newest && number > u->newest && number - u->newest > kNumberAhead) return ++u->bad, nullptr;
    PackedMoment* now = &u->kept[number % kMoments];
    if (now->number == number || (u->newest >= kMoments && number <= u->newest - kMoments) || now->number > number) return ++u->old, nullptr;
    const PackedMoment* was = &NoMoment();
    if (back) {
        was = &u->kept[(number - back) % kMoments];
        if (was->number != number - back) return ++u->no_base, nullptr;
    }
    now->number = 0;
    BitsIn s(in + 5, bytes - 5);
    if (!Pass(s, *now, *was) || s.room - s.at >= 8) return ++u->bad, nullptr;
    now->number = number;
    if (number > u->newest) u->newest = number;
    return now;
}
}
