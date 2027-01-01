#pragma once

namespace ds2coop {

constexpr uint32_t kMakeObject = 0x103E80;
constexpr uint32_t kBuildTables = 0x169930;
constexpr uint32_t kAddPart = 0x148A70;
constexpr uint32_t kAddVariation = 0xB468E0;
constexpr uint32_t kSetShaderValue = 0x33BD40;
constexpr uint32_t kSetPart = 0x3478E0;
constexpr uint32_t kPlaceEntity = 0x120070;
constexpr uint32_t kWantUpdate = 0x1201A0;
constexpr uint32_t kMarkDrawn = 0x24BD5A0;
constexpr uint32_t kRttiEntityResource = 0x41D4460;
constexpr uint32_t kEntityResourceVtable = 0x311B4F0;
constexpr uint32_t kWeaponEntity = 0x33B1500;
constexpr uint32_t kItemVtables[] = {0x3119BC8, 0x33B1500, 0x3398CA0, kCatcherVtable, 0x33808D8, 0x33B1658, kThrownVtable, kBolaVtable};
constexpr int kFirstLoose = 4;
constexpr uint32_t kRideVtables[] = {0x33AE468, 0x33AB6B8, 0x33AF800, 0x33ADBC8};
inline bool IsRide(const BYTE* e) {
    for (uint32_t vt : kRideVtables)
        if (e && Rd<const BYTE*>(e, 0) == g_echo.base + vt) return true;
    return false;
}
constexpr uint32_t kModelResourceVtable = 0x312EEC0;
constexpr uint32_t kVehicleGameVtable = 0x33AB4B8;
constexpr uint32_t kGuideModel = 0xEBB59DAA;
constexpr uint32_t kVariationVtable = 0x313D7E8;
constexpr uint32_t kTypeShaderValues = 0x4206A00;
constexpr uint32_t kTypeFade = 0x44876A0;
constexpr uint32_t kFaceVtable = 0x313FA50;

constexpr uint32_t kCoverVtable = 0x313D508;

constexpr double kPieceFar = 200;
constexpr int kPieces = 128, kPieceJoints = 256, kPieceParts = 128, kFrameJoints = 2400, kFrames = 1024, kFaces = 3, kFaceValues = 256;
constexpr int kLayers = 24, kLayerJoints = 64, kRecordBytes = 0x30, kMaxRecords = 256;
constexpr double kNextNear = 1.5, kNextWait = 0.3;
constexpr int kSam = -1, kNobody = -2;

struct PartList {
    int count;
    uint64_t on[kMaxRecords / 64];
};

struct ItemNow {
    int slot, id, joint_at;
    uint64_t lights;
    PartList parts;
    double at[3];
    float turn[9];
};
struct LayerNow {
    int slot, order, joints, joint_at;
    Id model_res;
};
struct LayerPlay {
    BYTE *entity, *model;
    int joints;
    float joint[kLayerJoints * 12];
};
struct FaceNow {
    int slot, count;
    BYTE rest;
    float value[kFaceValues];
};
struct Frame {
    LONG64 qpc;
    int items, joints, faces;
    int layers;
    uint64_t lights;
    PartList parts;
    float glow[4];
    float strips[8];
    Id charger;
    uint32_t wet_seq;
    float wet_age;
    BYTE wet_kind, wet_first;
    uint16_t pace;
    BYTE guitar;
    LayerNow layer[kLayers];
    ItemNow item[kPieces];
    FaceNow face[kFaces];
    float joint[kFrameJoints * 12];
};
#pragma warning(push)
#pragma warning(disable : 4324)
constexpr int kHoloMark = 16;
struct Piece {
    Id model_res, art_res, fade_res, variation[4];
    int variations, id, parts, joints;
    int mark;
    LONG64 loose;
    int ride;
    float size[4];
    BYTE* source;
    LONG64 named;
    bool told;
    LONG64 next_try;
    Id made_model;
    int made_parts, made_joints;
    BYTE* held[7];
    int helds;
    uint64_t look;
    LONG64 seen;
    bool used, failed, shown;
    bool drawn;
    BYTE *entity, *model;
    WeakPtr weak;
    volatile LONG runs;
    volatile LONG set;
    bool landed;
    double beside[3];
    LONG64 stood_of, over;
    alignas(16) BYTE place[0x40];
    float joint[kPieceJoints * 12];
};
#pragma warning(pop)
struct FaceSwitch {
    alignas(16) BYTE pose[0x140];
    float list[3][1024];
    int next;
};
struct Items {
    Frame* ring = nullptr;
    LONG64 frames = 0;
    Piece piece[kPieces] = {};
    const BYTE* prop = nullptr;
    BYTE* volatile my_ride = nullptr;
    BYTE* volatile left_ride = nullptr;
    volatile LONG64 left_at = 0;
    BYTE* volatile model[kPieces] = {};
    volatile LONG live = 0;
    BYTE* blank = nullptr;
    int next_id = 1, made = 0, failed = 0, dropped = 0, foreign_face = 0, face_count = 0, look_sets = 0;
    int remade = 0, outside = 0;
    LONG64 kept = 0;
    bool on = true;
    bool fresh = false;
    volatile LONG layers_dead = 0, lights_dead = 0, effects_dead = 0, marks_dead = 0;
    LONG layer_nameless = 0;
    LONG charger_nameless = 0;
    LONG piece_nameless = 0, unknown = 0;
    int marks = 0;
    FaceSwitch face[kFaces] = {};
    int skeleton_tries = 0;
    LayerPlay layer[kLayers] = {};
    volatile LONG layers = 0;
    int lent = 0;
    int ahead = 0, bridged = 0, part_changes = 0, other_parts = 0, layers_seen = 0, fades = 0;
    uint64_t left_out[48] = {};
    int left_outs = 0;
    LONG in_world = 0, not_in_world = 0, flew = 0, jumps_told = 0;
    float flew_fastest = 0;
    LONG64 flew_at[kPieces] = {};
};
inline Items g_items;
inline Frame** g_my_frames = &g_items.ring;
inline LONG64* g_my_framed = &g_items.frames;
inline Piece* g_my_piece = g_items.piece;
uint64_t RecordLights(BYTE* wearer);
bool PlayLights(BYTE* e, uint64_t bits, const BYTE* from, int slot, int id);
void ForgetLights();
void RecordEffects(BYTE* sam, const Frame* f);
void PlayEffects(LONG64 t, const bool* in, const BYTE* was);
void EffectsAgain(int slot);
void ForgetEffects();
void ForgetMyEffects();

inline bool Finite(float v) {
    uint32_t bits;
    memcpy(&bits, &v, 4);
    return (bits & 0x7F800000) != 0x7F800000;
}
inline bool Straighten(float* r) {
    float a = 0, d = 0, c = 0;
    for (int i = 0; i < 3; ++i) a += r[i] * r[i];
    if (!(a > 0.5f)) return false;
    a = 1.0f / sqrtf(a);
    for (int i = 0; i < 3; ++i) r[i] *= a, d += r[i] * r[3 + i];
    for (int i = 0; i < 3; ++i) r[3 + i] -= d * r[i], c += r[3 + i] * r[3 + i];
    if (!(c > 0.5f)) return false;
    c = 1.0f / sqrtf(c);
    for (int i = 0; i < 3; ++i) r[3 + i] *= c;
    const float x[3] = {r[1] * r[5] - r[2] * r[4], r[2] * r[3] - r[0] * r[5], r[0] * r[4] - r[1] * r[3]};
    const float side = x[0] * r[6] + x[1] * r[7] + x[2] * r[8] < 0 ? -1.0f : 1.0f;
    for (int i = 0; i < 3; ++i) r[6 + i] = x[i] * side;
    return true;
}
inline void Relative(const BYTE* sam, const BYTE* item, double* at, float* turn) {
    const float *s = reinterpret_cast<const float*>(sam + 24), *m = reinterpret_cast<const float*>(item + 24);
    double d[3];
    for (int i = 0; i < 3; ++i) d[i] = Rd<double>(item, i * 8) - Rd<double>(sam, i * 8);
    for (int i = 0; i < 3; ++i) {
        at[i] = d[0] * s[i * 3] + d[1] * s[i * 3 + 1] + d[2] * s[i * 3 + 2];
        for (int j = 0; j < 3; ++j) turn[i * 3 + j] = m[i * 3] * s[j * 3] + m[i * 3 + 1] * s[j * 3 + 1] + m[i * 3 + 2] * s[j * 3 + 2];
    }
}
inline void Attach(const BYTE* body, const double* at, const float* turn, BYTE* out) {
    const float* s = reinterpret_cast<const float*>(body + 24);
    float* o = reinterpret_cast<float*>(out + 24);
    memcpy(out, body, 0x40);
    for (int j = 0; j < 3; ++j) {
        const double v = Rd<double>(body, j * 8) + at[0] * s[j] + at[1] * s[3 + j] + at[2] * s[6 + j];
        memcpy(out + j * 8, &v, 8);
        for (int i = 0; i < 3; ++i) o[i * 3 + j] = turn[i * 3] * s[j] + turn[i * 3 + 1] * s[3 + j] + turn[i * 3 + 2] * s[6 + j];
    }
}
inline void MixJoints(const float* p, const float* q, float w, float* o, int count) {
    for (int j = 0; j < count; ++j, p += 12, q += 12, o += 12) {
        const float s = p[0] * q[0] + p[1] * q[1] + p[2] * q[2] + p[3] * q[3] < 0 ? -w : w;
        float len = 0;
        for (int k = 0; k < 4; ++k) o[k] = p[k] * (1 - w) + q[k] * s, len += o[k] * o[k];
        len = len > 1e-12f ? 1.0f / sqrtf(len) : 0.0f;
        for (int k = 0; k < 4; ++k) o[k] = len > 0 ? o[k] * len : p[k];
        for (int k = 4; k < 12; ++k) o[k] = p[k] * (1 - w) + q[k] * w;
    }
}

inline void TurnToQuat(const float* turn, float* q) {
    const float m00 = turn[0], m01 = turn[3], m02 = turn[6], m10 = turn[1], m11 = turn[4], m12 = turn[7], m20 = turn[2], m21 = turn[5], m22 = turn[8];
    const float t = m00 + m11 + m22;
    if (t > 0) {
        const float s = sqrtf(t + 1) * 2;
        q[3] = s / 4, q[0] = (m21 - m12) / s, q[1] = (m02 - m20) / s, q[2] = (m10 - m01) / s;
    } else if (m00 > m11 && m00 > m22) {
        const float s = sqrtf(1 + m00 - m11 - m22) * 2;
        q[3] = (m21 - m12) / s, q[0] = s / 4, q[1] = (m01 + m10) / s, q[2] = (m02 + m20) / s;
    } else if (m11 > m22) {
        const float s = sqrtf(1 + m11 - m00 - m22) * 2;
        q[3] = (m02 - m20) / s, q[0] = (m01 + m10) / s, q[1] = s / 4, q[2] = (m12 + m21) / s;
    } else {
        const float s = sqrtf(1 + m22 - m00 - m11) * 2;
        q[3] = (m10 - m01) / s, q[0] = (m02 + m20) / s, q[1] = (m12 + m21) / s, q[2] = s / 4;
    }
}
inline void MoveJoint(float* j, const double* at, const float* turn) {
    float a[4], b[4], t[3];
    TurnToQuat(turn, a);
    memcpy(b, j, 16);
    for (int k = 0; k < 3; ++k) t[k] = static_cast<float>(at[k]) + j[4] * turn[k] + j[5] * turn[3 + k] + j[6] * turn[6 + k];
    j[0] = a[3] * b[0] + a[0] * b[3] + a[1] * b[2] - a[2] * b[1];
    j[1] = a[3] * b[1] - a[0] * b[2] + a[1] * b[3] + a[2] * b[0];
    j[2] = a[3] * b[2] + a[0] * b[1] - a[1] * b[0] + a[2] * b[3];
    j[3] = a[3] * b[3] - a[0] * b[0] - a[1] * b[1] - a[2] * b[2];
    memcpy(j + 4, t, 12);
}
inline void JointBack(float* j, const double* at, const float* turn) {
    float a[4], b[4], t[3];
    TurnToQuat(turn, a);
    memcpy(b, j, 16);
    for (int k = 0; k < 3; ++k) t[k] = j[4 + k] - static_cast<float>(at[k]);
    for (int k = 0; k < 3; ++k) j[4 + k] = t[0] * turn[k * 3] + t[1] * turn[k * 3 + 1] + t[2] * turn[k * 3 + 2];
    j[0] = a[3] * b[0] - a[0] * b[3] - a[1] * b[2] + a[2] * b[1];
    j[1] = a[3] * b[1] + a[0] * b[2] - a[1] * b[3] - a[2] * b[0];
    j[2] = a[3] * b[2] - a[0] * b[1] + a[1] * b[0] - a[2] * b[3];
    j[3] = a[3] * b[3] + a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
}

inline BYTE* ModelOf(BYTE* e) {
    BYTE* m = Rd<BYTE*>(e, 0xC8);
    return m && Rd<BYTE*>(m, 0) == g_echo.base + kSkinnedModelVtable ? m : nullptr;
}
inline bool IsPlain(const BYTE* model) { return model && Rd<const BYTE*>(model, 0) == g_echo.base + kPlainModelVtable; }
inline BYTE* PoseOf(BYTE* model) {
    const int index = Rd<int>(model, 0x230);
    return index == 0 || index == 1 ? model + 0xD0 + static_cast<ptrdiff_t>(index) * 0xB0 : nullptr;
}
inline int JointCount(const BYTE* pose) {
    const BYTE *b = pose ? Rd<const BYTE*>(pose, 0x30) : nullptr, *e = pose ? Rd<const BYTE*>(pose, 0x38) : nullptr;
    return b && e > b ? static_cast<int>((e - b) / kJointBytes) : 0;
}
inline BYTE* ArtOf(BYTE* e) {
    BYTE* a = Rd<BYTE*>(e, 0xD8);
    return a && Rd<BYTE*>(a, 0) == g_echo.base + kArtPartsComponentVtable ? a : nullptr;
}
inline int PartRecords(BYTE* e, BYTE** list) {
    BYTE* art = ArtOf(e);
    const int n = art ? Rd<int>(art, 0x50) : 0;
    *list = n > 0 && n <= kMaxRecords ? Rd<BYTE*>(art, 0x58) : nullptr;
    return *list ? n : 0;
}
inline void ReadParts(BYTE* e, PartList* p) {
    BYTE* list;
    memset(p, 0, sizeof(*p));
    p->count = PartRecords(e, &list);
    for (int i = 0; i < p->count; ++i)
        if (list[i * kRecordBytes + 0x2C]) p->on[i >> 6] |= 1ull << (i & 63);
}
inline void WearParts(BYTE* e, const PartList& p) {
    BYTE* list;
    const int n = PartRecords(e, &list);
    if (!n || n != p.count) return void(g_items.other_parts += n != p.count);
    for (int i = 0; i < n; ++i) {
        BYTE* r = list + i * kRecordBytes;
        const uint8_t want = (p.on[i >> 6] >> (i & 63)) & 1;
        if (r[0x2C] != want && Rd<BYTE*>(r, 8)) Call<void>(kSetPart, r, want), ++g_items.part_changes;
    }
}
inline void NoteRing(const Piece& q, const PartList& p) {
    static bool lit[2] = {};
    const uint32_t id = static_cast<uint32_t>(q.model_res.lo);
    if (id != 0x3C8E57AF && _byteswap_ulong(id) != 0x3C8E57AF) return;
    for (int i = 0; i < 2; ++i) {
        const bool on = p.on[0] >> i & 1;
        if (on == lit[i]) continue;
        lit[i] = on;
        Event("wrist ring: %s goes %s on him, %.2f m from its own place%s", i ? "the healing ring" : "NO WEAPON", on ? "on" : "off", sqrtf(q.joint[4] * q.joint[4] + q.joint[5] * q.joint[5] + q.joint[6] * q.joint[6]),
              q.shown ? "" : " (HE DOES NOT SHOW THE PIECE)");
    }
}
inline BYTE* LayerModel(BYTE* c) {
    BYTE* m = Rd<BYTE*>(c, 0) == g_echo.base + kCoverVtable ? ModelOf(c) : nullptr;
    const int n = m ? JointCount(PoseOf(m)) : 0;
    return n > 0 && n <= kLayerJoints && Rd<BYTE*>(m, 0x30) ? m : nullptr;
}
inline BYTE* FaceOf(BYTE* e) {
    BYTE *art = ArtOf(e), *f = art ? Rd<BYTE*>(art, 0x98) : nullptr;
    if (!f || Rd<BYTE*>(f, 0) != g_echo.base + kFaceVtable) return nullptr;
    BYTE* own = Rd<BYTE*>(f, 0x48);
    return own && Rd<BYTE*>(own, 0x80) == e ? f : nullptr;
}
inline int FaceList(BYTE* face, const float** list) {
    BYTE* pose = Rd<BYTE*>(face, 0x238);
    if (!pose) pose = face + 0xE0;
    *list = Rd<const float*>(pose, 0x98);
    const ptrdiff_t n = *list ? Rd<const float*>(pose, 0xA0) - *list : 0;
    return n > 0 && n <= kFaceValues ? static_cast<int>(n) : 0;
}
inline int Variations(BYTE* e, BYTE** out, int most) {
    const int n = Rd<int>(e, 0xA0);
    BYTE** c = Rd<BYTE**>(e, 0xA8);
    int k = 0;
    for (int i = 0; c && i < n && i < 128 && k < most; ++i)
        if (c[i] && Rd<BYTE*>(c[i], 0) == g_echo.base + kVariationVtable && Rd<BYTE*>(c[i], 0x30)) out[k++] = Rd<BYTE*>(c[i], 0x30);
    return k;
}

inline uint64_t LookOf(BYTE* e, const BYTE** list, int* count) {
    BYTE* store = static_cast<BYTE*>(FindComponent(e, kTypeShaderValues));
    *list = store ? Rd<const BYTE*>(store, 0x58) : nullptr;
    *count = *list ? Rd<int>(store, 0x50) : 0;
    if (*count < 0 || *count > 400) *count = 0;
    uint64_t h = 1469598103934665603ull;
    for (int i = 0; i < *count * 5; ++i) h = (h ^ Rd<uint64_t>(*list, static_cast<size_t>(i) * 8)) * 1099511628211ull, h ^= h >> 29;
    return h;
}
inline void WearLook(BYTE* piece, const BYTE* list, int count) {
    BYTE* art = ArtOf(piece);
    for (int i = 0; art && i < count; ++i) {
        const BYTE* v = list + i * 0x28;
        const uint32_t part = Rd<uint32_t>(v, 0), name = Rd<uint32_t>(v, 8);
        const int n = v[0x1C];
        alignas(16) float value[4];
        memcpy(value, v + 0xC, 16);
        if (n < 1 || n > 4 || !Finite(value[0]) || !Finite(value[1]) || !Finite(value[2]) || !Finite(value[3])) continue;
        Call<bool>(kSetShaderValue, art, &name, static_cast<const float*>(value), n, &part);
    }
    ++g_items.look_sets;
}

inline BYTE* DrawList(BYTE* e) {
    BYTE* drawn = Rd<BYTE*>(e, 0x70);
    return drawn && Rd<BYTE*>(drawn, 0x40) ? drawn + 0x40 : nullptr;
}
inline const BYTE* DrawnPart(BYTE* e) {
    BYTE *list = DrawList(e), *l = list ? Rd<BYTE*>(list, 0) + 0x20 : nullptr;
    for (int step = 0; l && step < 12; ++step) {
        const int kind = l[0xA];
        if (kind == 8) {
            BYTE *box = Rd<BYTE*>(l, 0), *inner = box ? Rd<BYTE*>(box, 0) : nullptr;
            l = inner ? inner + 0x20 : nullptr;
            continue;
        }
        const bool group = kind == 2 || kind == 3;
        if (!group && kind != 1 && kind != 4 && kind != 6 && kind != 7) return nullptr;
        if (const BYTE* part = !group && Rd<uint16_t>(l, 8) ? Rd<const BYTE*>(l, 0x48) : nullptr) return part;
        const int at = group ? 0x14 : 0x10, next = Rd<int>(l, at);
        l = next ? l + at + next : nullptr;
    }
    return nullptr;
}
inline int DrawnMark(BYTE* e) {
    const BYTE* const part = DrawnPart(e);
    if (!part) return -1;
    return static_cast<int>(Rd<uint32_t>(part, 0) >> 17 & 7);
}
inline void CopyMark(BYTE* mine, BYTE* his) {
    const int want = DrawnMark(mine), has = DrawnMark(his);
    if (want < 0 || has < 0 || want == has) return;
    Call<void>(kMarkDrawn, DrawList(his), want), ++g_items.marks;
}

inline bool PieceAlive(const Piece& q) { return q.entity && q.weak.target == q.entity + 0x20 && !((Rd<uint64_t>(q.entity, 0x98) >> 29) & 1); }

inline bool Blank() {
    if (g_items.blank) return true;
    BYTE* r = Call<BYTE*>(kMakeObject, g_echo.base + kRttiEntityResource);
    if (!r || Rd<BYTE*>(r, 0) != g_echo.base + kEntityResourceVtable) return Event("items: no empty recipe, items stay off"), g_items.on = false;
    Hold(r);
    alignas(16) BYTE id[16];
    Call<void*>(kNewGuid, static_cast<void*>(id));
    memcpy(r + 0x10, id, 16);
    r[0x20] = g_body.entity[0x22C];
    r[0x37] = 0;
    if (Rd<int>(r, 0x48) || Rd<void*>(r, 0x50)) return Event("items: the empty recipe is not empty, items stay off"), g_items.on = false;
    Call<void>(kBuildTables, r);
    g_items.blank = r;
    Event("items: empty recipe ready (rate %u)", r[0x20]);
    return true;
}
inline void RemovePiece(Piece* q) {
    BYTE* em = Global(kEntityManager);
    g_items.model[q - g_items.piece] = nullptr;
    if (em && PieceAlive(*q)) Call<void>(kRemoveEntity, static_cast<void*>(em), static_cast<void*>(q->entity), 0u, 1u);
    q->entity = q->model = nullptr;
    EffectsAgain(static_cast<int>(q - g_items.piece));
    q->set = q->runs = 0;
    q->shown = q->drawn = false, q->over = 0;
}
inline void PieceSent(const Piece& q) { CheckSent(&q, offsetof(Piece, loose), "items"); }
inline void LetGo(BYTE** held, int* n) {
    for (int i = 0; i < *n; ++i) Call<void>(kRelease, held[i]);
    *n = 0;
}
struct Grave {
    WeakPtr weak;
    BYTE* held[7];
    int helds;
};
inline Grave g_graves[kPieces] = {};
inline BYTE* MyRide() { return g_items.my_ride; }
inline bool RideHeld(const Piece& q);
inline bool RideCovered(int piece);
inline BYTE* BoardInstead(int piece);
inline bool BoardStillThere(const BYTE* v);
inline bool RidesAlong(const BYTE* v);
inline bool JustLeft(const BYTE* e) { return e && e == g_items.left_ride && Clock() - g_items.left_at < 2 * g_echo.freq; }
inline void CleanGraves() {
    for (Grave& g : g_graves)
        if (g.helds && !g.weak.target) LetGo(g.held, &g.helds);
}
inline void Bury(Piece* q) {
    if (q->entity) RemovePiece(q);
    if (q->weak.target && q->helds) {
        Grave* free = nullptr;
        for (Grave& g : g_graves)
            if (!g.helds && !g.weak.target) free = &g;
        if (free) {
            SetWeak(&free->weak, q->weak.target - 0x20);
            memcpy(free->held, q->held, sizeof(q->held)), free->helds = q->helds, q->helds = 0;
        } else q->helds = 0;
    }
    if (q->weak.target) SetWeak(&q->weak, nullptr);
    LetGo(q->held, &q->helds);
}
inline void CleanMyItems(bool world) {
    const Frame* newest = *g_my_framed ? &(*g_my_frames)[(*g_my_framed - 1) % kFrames] : nullptr;
    for (int i = 0; i < kPieces; ++i) {
        Piece& q = g_my_piece[i];
        if (q.used && (!world || !newest || newest->qpc - q.seen > 5 * g_echo.freq)) PieceSent(q), memset(static_cast<void*>(&q), 0, sizeof(q));
    }
    if (!world) *g_my_framed = 0, ForgetMyEffects();
}
inline void FreeSlot(Piece* q) {
    PieceSent(*q);
    LetGo(q->held, &q->helds);
    const int at = static_cast<int>(q - g_items.piece);
    memset(static_cast<void*>(q), 0, sizeof(*q));
    g_items.model[at] = nullptr;
}
inline bool MakePiece(Piece* q) {
    BYTE* base = g_echo.base;
    BYTE *model_res = Find(q->model_res, Kind::Model), *art_res = None(q->art_res) ? nullptr : Find(q->art_res, Kind::Art), *fade_res = None(q->fade_res) || q->ride ? nullptr : Find(q->fade_res, Kind::Fade), *variation[4] = {};
    bool have = model_res && (art_res || None(q->art_res));
    for (int i = 0; i < q->variations; ++i) have = (variation[i] = Find(q->variation[i], Kind::Variation)) && have;
    if (!have) return q->told ? false : (q->told = true, ++g_items.unknown, false);
    if (!q->helds) {
        for (BYTE* r : {model_res, art_res, fade_res})
            if (r) Hold(r), q->held[q->helds++] = r;
        for (int i = 0; i < q->variations; ++i) Hold(variation[i]), q->held[q->helds++] = variation[i];
    }
    const bool tell = g_items.made < 3;
    alignas(16) BYTE id[16];
    Call<void*>(kNewGuid, static_cast<void*>(id));
    if (tell) Event("items: making piece %d (parts %d, joints %d)", q->id, q->parts, q->joints);
    BYTE* e = Call<BYTE*>(kCreateEntity, g_items.blank, static_cast<const void*>(g_body.spot), static_cast<const void*>(id));
    if (!e) return q->failed = true, Event("items: piece %d: the game made nothing", q->id), true;
    q->made_model = q->model_res, q->made_parts = q->parts, q->made_joints = q->joints;
    SetWeak(&q->weak, e);
    q->entity = e;
    e[0x22E] = 1;
    reinterpret_cast<void (*)(void*, void*, uint8_t, uint8_t, uint8_t)>(base + kInitEntity)(e, nullptr, 0, 2, 0xFF);
    if (tell) Event("items: piece %d: adding the model", q->id);
    Call<void>(kAddPart, e, model_res);
    if (tell) Event("items: piece %d: adding the look", q->id);
    if (art_res) Call<void>(kSwapModel, e, art_res);
    for (int i = 0; i < q->variations; ++i) Call<void*>(kAddVariation, e, variation[i]);
    if (tell) Event("items: piece %d: adding to the world", q->id);
    reinterpret_cast<uint8_t (*)(void*, void*, uint32_t)>(base + kAddEntity)(nullptr, e, 1);
    reinterpret_cast<void (*)(void*, uint8_t)>(base + kShowEntity)(e, 0);
    BYTE* m = q->joints ? ModelOf(e) : IsPlain(Rd<BYTE*>(e, 0xC8)) ? Rd<BYTE*>(e, 0xC8) : nullptr;
    const int parts = m ? Rd<int>(m, 0x58) : 0, joints = m && q->joints ? JointCount(PoseOf(m)) : 0;
    if (parts != q->parts || (joints && joints != q->joints)) {
        Event("items: piece %d came out different (parts %d of %d, joints %d of %d), not used", q->id, parts, q->parts, joints, q->joints);
        q->failed = true, ++g_items.failed;
        return RemovePiece(q), true;
    }
    if (tell) Event("items: piece %d: hanging it on him", q->id);
    reinterpret_cast<void (*)(void*, void*, int)>(base + kSetParent)(e, g_body.entity, 1);
    reinterpret_cast<void (*)(void*, uint8_t)>(base + kGearFlag)(e, 1);
    if (fade_res) Call<void>(kAddPart, e, fade_res), ++g_items.fades;
    Call<void>(kCloseShadow, static_cast<void*>(e), static_cast<uint8_t>(1), static_cast<uint8_t>(1));
    q->model = m;
    q->look = 0;
    g_items.model[q - g_items.piece] = m;
    ++g_items.made;
    if (tell) Event("items: piece %d ready", q->id);
    return true;
}
inline void StillPiece(const Piece& q) {
    StillUsed(q.model_res);
    if (!None(q.art_res)) StillUsed(q.art_res);
    if (!None(q.fade_res)) StillUsed(q.fade_res);
    for (int i = 0; i < q.variations && i < 4; ++i) StillUsed(q.variation[i]);
}
inline bool ItemsLeaving() {
    for (const Piece& q : g_items.piece)
        if (q.weak.target) return true;
    for (const Grave& g : g_graves)
        if (g.weak.target) return true;
    return false;
}
inline void UncoverProps();
inline void RemoveItems() {
    int n = 0;
    for (Piece& q : g_items.piece)
        if (q.entity) RemovePiece(&q), ++n;
    UncoverProps();
    g_items.live = g_items.layers = 0;
    memset(static_cast<void*>(g_items.layer), 0, sizeof(g_items.layer));
    if (n) Event("items: %d pieces removed", n);
}
inline void ForgetItems() { g_items.frames = 0; }

inline bool SetJoints(BYTE* m, const float* joint, int count) {
    BYTE* pose = PoseOf(m);
    if (!pose || JointCount(pose) != count) return false;
    const float zero[3] = {0, 0, 0}, identity[4] = {0, 0, 0, 1};
    const int done = 3;
    memcpy(Rd<BYTE*>(pose, 0x30), joint, static_cast<size_t>(count) * kJointBytes);
    memcpy(pose, zero, sizeof(zero));
    memcpy(pose + 0x10, identity, sizeof(identity));
    Call<void>(kBuildModelSpace, pose, 0, count);
    memcpy(pose + 0x28, &done, 4);
    if (Rd<int>(m, 0x358)) Call<void>(kPoseBounds, pose, m + 0x328, m + 0x300);
    return true;
}
inline bool PieceAnimated(BYTE* m) {
    const int layers = g_items.layers;
    for (int i = 0; i < layers; ++i)
        if (g_items.layer[i].model == m) return Rd<BYTE*>(m, 0x48) == g_items.layer[i].entity && SetJoints(m, g_items.layer[i].joint, g_items.layer[i].joints), true;
    if (!g_items.live) return false;
    int i = 0;
    while (i < kPieces && g_items.model[i] != m) ++i;
    if (i == kPieces) return false;
    Piece& q = g_items.piece[i];
    if (!q.set || !q.entity || Rd<BYTE*>(m, 0x48) != q.entity) return true;
    Call<void>(kPlaceEntity, q.entity, static_cast<const void*>(q.place));
    SetJoints(m, q.joint, q.joints);
    InterlockedIncrement(&q.runs);
    return true;
}

struct PieceIds {
    Id model, art, fade, var[4];
};
inline bool ReadPieceIds(BYTE* item, BYTE* model_res, BYTE* art_res, BYTE* const* var, int vars, bool name, PieceIds* out) {
    auto get = [&](BYTE* r) { return name ? Name(r) : IdOf(r); };
    BYTE* fade = static_cast<BYTE*>(FindComponent(item, kTypeFade));
    BYTE* fade_res = fade ? Rd<BYTE*>(fade, 0x30) : nullptr;
    *out = {get(model_res), art_res ? get(art_res) : Id{}, fade_res ? get(fade_res) : Id{}, {}};
    bool all = !None(out->model) && (!art_res || !None(out->art));
    for (int i = 0; i < vars; ++i) out->var[i] = get(var[i]), all = all && !None(out->var[i]);
    return all;
}
inline Piece* SlotFor(BYTE* item, BYTE* model, BYTE* art, LONG64 loose) {
    BYTE *model_res = Rd<BYTE*>(model, 0x30), *art_res = art ? Rd<BYTE*>(art, 0x30) : nullptr, *var[4] = {};
    const bool plain = IsPlain(model);
    if (!model_res || (art && !art_res) || Rd<BYTE*>(model_res, 0) != g_echo.base + (plain ? kPlainModelResource : kModelResourceVtable) || (art_res && Rd<BYTE*>(art_res, 0) != g_echo.base + kArtPartsResourceVtable)) return nullptr;
    const int vars = Variations(item, var, 4), parts = Rd<int>(model, 0x58), joints = plain ? 0 : JointCount(PoseOf(model));
    if (parts < 1 || parts > kPieceParts || (joints < 1 && !plain) || joints > kPieceJoints) return nullptr;
    const Id model_id = IdOf(model_res), art_id = IdOf(art_res);
    Id var_id[4] = {};
    for (int i = 0; i < vars; ++i) var_id[i] = IdOf(var[i]);
    const LONG64 now = Clock();
    Piece* open = nullptr;
    for (int i = 0; i < kPieces; ++i) {
        Piece& q = g_my_piece[i];
        if (!q.used) {
            if (!open && !q.weak.target) open = &q;
        } else if (q.source == item && q.model_res == model_id && q.art_res == art_id && q.parts == parts && q.joints == joints && q.variations == vars &&
                   (!q.loose || !loose || q.loose == loose) && !memcmp(q.variation, var_id, sizeof(var_id))) {
            PieceIds again;
            if (now - q.named > g_echo.freq) ReadPieceIds(item, model_res, art_res, var, vars, true, &again), q.named = now;
            return &q;
        }
    }
    if (!open) return ++g_items.dropped, nullptr;
    PieceIds ids;
    if (!ReadPieceIds(item, model_res, art_res, var, vars, true, &ids)) return ++g_items.piece_nameless, nullptr;
    open->used = true, open->told = false;
    open->source = item, open->named = now;
    open->model_res = ids.model, open->art_res = ids.art, open->fade_res = ids.fade;
    open->variations = vars;
    memcpy(open->variation, ids.var, sizeof(ids.var));
    open->parts = parts, open->joints = joints, open->mark = -1;
    open->id = g_items.next_id++;
    return open;
}
inline void RecordFace(Frame* f, BYTE* owner, int slot) {
    BYTE* face = f->faces < kFaces ? FaceOf(owner) : nullptr;
    const float* list = nullptr;
    const int n = face ? FaceList(face, &list) : 0;
    if (!n) return;
    FaceNow& w = f->face[f->faces++];
    w.slot = slot, w.count = n, w.rest = face[0x2BE];
    memcpy(w.value, list, n * sizeof(float));
}
inline void LeaveOut(BYTE* item, const char* why) {
    const BYTE *vt = Rd<BYTE*>(item, 0), *model = Rd<BYTE*>(item, 0xC8), *res = model ? Rd<BYTE*>(model, 0x30) : nullptr;
    const uint64_t key = reinterpret_cast<uint64_t>(vt) * 31 + reinterpret_cast<uint64_t>(res) * 7 + reinterpret_cast<uint64_t>(why);
    for (int i = 0; i < g_items.left_outs; ++i)
        if (g_items.left_out[i] == key) return;
    if (g_items.left_outs == 48) return;
    g_items.left_out[g_items.left_outs++] = key;
    const uint32_t kind = static_cast<uint32_t>(vt - g_echo.base), model_kind = model ? static_cast<uint32_t>(Rd<BYTE*>(model, 0) - g_echo.base) : 0;
    Event("items: LEFT OUT (%s): object %X, model %X %08X, parts %d, joints %d", why, kind, model_kind, res ? Rd<uint32_t>(res, 0x10) : 0,
          model_kind == kSkinnedModelVtable ? Rd<int>(model, 0x58) : 0, model_kind == kSkinnedModelVtable ? JointCount(PoseOf(const_cast<BYTE*>(model))) : 0);
}
constexpr int kFollow = 48;
constexpr double kFollowFar = 40;
inline bool InWorld(const BYTE* e) { return Rd<uint64_t>(e, 0x98) >> 27 & 1; }
struct Follow {
    WeakPtr weak;
    LONG64 seen, loose;
    BYTE told;
};
inline Follow g_follow[kFollow] = {};
inline int g_followed = 0, g_fell = 0, g_follow_full = 0;
#include "echo_mounted.h"
#include "echo_ladder.h"
#include "cargo_look.h"
#include "cargo_flight.h"

inline void ForgetFollowed() {
    for (Follow& w : g_follow)
        if (w.weak.target) SetWeak(&w.weak, nullptr);
    ForgetThrown();
    ForgetMounted();
}
inline void FollowPiece(BYTE* item, LONG64 now, LONG64 loose) {
    Follow* open = nullptr;
    for (Follow& w : g_follow) {
        if (w.weak.target == item + 0x20) return void((w.seen = now, w.loose = loose));
        if (!w.weak.target && !open) open = &w;
    }
    if (!open) return void(++g_follow_full);
    SetWeak(&open->weak, item), open->seen = now, open->loose = loose, open->told = 0, ++g_followed;
}
inline bool OnMyRide(const BYTE* item) {
    const BYTE* const ride = g_items.my_ride;
    for (int i = 0; ride && i < 6 && (item = Rd<const BYTE*>(item, 0x80)) != nullptr; ++i) {
        if (item == ride) return true;
        if (item == g_echo.sam_entity) return false;
    }
    return false;
}
inline const BYTE* RecipeOf(const BYTE* e) {
    const BYTE *const link = Rd<const BYTE*>(e, 0x68), *const held = link ? Rd<const BYTE*>(link, 0) : nullptr;
    return held && (Rd<uint64_t>(link, 8) >> 52 & 0x80) ? Rd<const BYTE*>(held, 0x20) : nullptr;
}
inline bool IsGuide(const BYTE* item) {
    const BYTE *const model = Rd<const BYTE*>(item, 0xC8), *const look = model ? Rd<const BYTE*>(model, 0x30) : nullptr;
    if (look && Rd<uint32_t>(look, 0x10) == kGuideModel) return true;
    const BYTE* const kind = Rd<const BYTE*>(g_items.my_ride, 0);
    if (kind != g_echo.base + kRideVtables[1] && kind != g_echo.base + kRideVtables[2]) return false;
    const BYTE *const own = RecipeOf(item), *const ride = RecipeOf(g_items.my_ride), *const game = ride ? Rd<const BYTE*>(ride, 0xC0) : nullptr;
    return own && game && Rd<const BYTE*>(game, 0) == g_echo.base + kVehicleGameVtable && Rd<const BYTE*>(game, 0x168) == own;
}
inline int RecordItem(Frame* f, BYTE* sam, BYTE* item, BYTE* shoes, LONG64 loose = 0) {
    BYTE* vt = Rd<BYTE*>(item, 0);
    const bool visible = (Rd<uint64_t>(item, 0x98) & 6) == 2, thrown = IsThrown(item);
    if (IsOutline(sam, item, f->qpc)) return kNobody;
    if (item == shoes || (!visible && !thrown)) return kNobody;
    BYTE *m = ModelOf(item), *art = ArtOf(item);
    const bool mounted = OnMyRide(item);
    if (!m && (thrown || mounted) && IsPlain(Rd<BYTE*>(item, 0xC8))) m = Rd<BYTE*>(item, 0xC8);
    if (!m && item == g_cargo_look.now && IsPlain(Rd<BYTE*>(item, 0xC8))) m = Rd<BYTE*>(item, 0xC8);
    if (!m && !art && !Rd<BYTE*>(item, 0xC8)) return kNobody;
    int kind = 0;
    while (kind < static_cast<int>(ARRAYSIZE(kItemVtables)) && vt != g_echo.base + kItemVtables[kind]) ++kind;
    const bool ride = IsRide(item);
    if (kind == static_cast<int>(ARRAYSIZE(kItemVtables)) && !ride) return LeaveOut(item, "unknown kind"), kNobody;
    if (!loose && !ride && !mounted && IsLadderHeClimbs(item, *g_my_framed)) return kNobody;
    if (mounted && IsGuide(item)) return LeaveOut(item, "the driver's own guide"), kNobody;
    if (!m || (!art && !mounted && !thrown && item != g_items.prop && item != g_cargo_look.now && vt != g_echo.base + kCatcherVtable)) return LeaveOut(item, "other kind of model"), kNobody;
    if (!(Far2(reinterpret_cast<const double*>(item + 0xE8), reinterpret_cast<const double*>(sam + 0xE8)) < (thrown ? kThrownFar * kThrownFar : kPieceFar * kPieceFar))) return LeaveOut(item, "too far from me"), kNobody;
    if (f->items >= kPieces) return LeaveOut(item, "too many items"), kNobody;
    Piece* q = SlotFor(item, m, art, loose);
    if (!q) return LeaveOut(item, "too big or no slot"), kNobody;
    for (int i = 0; i < f->items; ++i)
        if (f->item[i].slot == static_cast<int>(q - g_my_piece)) return LeaveOut(item, "there already"), kNobody;
    if (f->joints + q->joints > kFrameJoints) return LeaveOut(item, "too many joints"), kNobody;
    q->seen = f->qpc, q->loose = loose;
    q->ride = ride;
    for (int i = 0; i < 4; ++i) {
        const float edge = ride ? Rd<float>(item, (i < 2 ? 0x170 : 0x180) + i % 2 * 4) : 0;
        q->size[i] = fabsf(edge) < 20 ? floorf(edge * 20 + 0.5f) / 20 : 0;
    }
    if (kind >= kFirstLoose && !ride) FollowPiece(item, f->qpc, loose);
    ItemNow& n = f->item[f->items++];
    n.slot = static_cast<int>(q - g_my_piece), n.id = q->id, n.joint_at = f->joints;
    Relative(sam + 0xE8, item + 0xE8, n.at, n.turn);
    if (q->joints) memcpy(f->joint + f->joints * 12, Rd<BYTE*>(PoseOf(m), 0x30), static_cast<size_t>(q->joints) * kJointBytes);
    f->joints += q->joints;
    ReadParts(item, &n.parts);
    if (!visible) memset(n.parts.on, 0, sizeof(n.parts.on));
    n.lights = RecordLights(item);
    if (q->entity && q->runs > 0 && (!q->look || (*g_my_framed + n.slot) % 8 == 0)) {
        const BYTE* list;
        int count;
        const uint64_t look = LookOf(item, &list, &count);
        if (look != q->look) WearLook(q->entity, list, count), q->look = look;
        Guarded(&g_items.marks_dead, "drawing marks", [&] { CopyMark(item, q->entity); });
    }
    if (FaceOf(item)) RecordFace(f, item, n.slot);
    return n.slot;
}
inline void RecordLayer(Frame* f, BYTE* c, int slot) {
    BYTE* m = slot != kNobody && f->layers < kLayers ? LayerModel(c) : nullptr;
    const int n = m ? JointCount(PoseOf(m)) : 0;
    if (!n || f->joints + n > kFrameJoints) return;
    const Id model = IdOf(Rd<BYTE*>(m, 0x30));
    if (None(model)) return void(++g_items.layer_nameless);
    LayerNow& w = f->layer[f->layers];
    w = {slot, 0, n, f->joints, model};
    for (int i = 0; i < f->layers; ++i) w.order += f->layer[i].slot == slot && f->layer[i].model_res == w.model_res;
    memcpy(f->joint + f->joints * 12, Rd<BYTE*>(PoseOf(m), 0x30), static_cast<size_t>(n) * kJointBytes);
    f->joints += n;
    ++f->layers;
}
inline void WalkLoose(Frame* f, BYTE* sam, BYTE* parent, int slot, BYTE* shoes, int depth, int* left, LONG64 loose) {
    for (BYTE* c = Rd<BYTE*>(parent, 0x88); c && *left > 0; c = Rd<BYTE*>(c, 0x90)) {
        --*left;
        if (c == sam) continue;
        if (Rd<BYTE*>(c, 0) == g_echo.base + kCoverVtable) {
            RecordLayer(f, c, slot);
            continue;
        }
        if (!loose && NoteCargo(sam, c)) {
            if (depth < 6) WalkLoose(f, sam, c, kNobody, shoes, depth + 1, &g_cargo_look.left, loose);
            continue;
        }
        const int own = RecordItem(f, sam, c, shoes, loose);
        if (depth < 6) WalkLoose(f, sam, c, own, shoes, depth + 1, left, loose);
    }
}
inline void Walk(Frame* f, BYTE* sam, BYTE* parent, int slot, BYTE* shoes, int depth, int* left) { WalkLoose(f, sam, parent, slot, shoes, depth, left, 0); }
#include "echo_unheld.h"
#include "echo_props.h"
inline void TakeThrown(LONG64 now) {
    for (ThrownNote& n : g_thrown.note) {
        if (n.state != 2) continue;
        if (BYTE* const e = n.weak.target ? n.weak.target - 0x20 : nullptr; e && IsThrown(e)) FollowPiece(e, 0, now), Fly(e, now);
        SetWeak(&n.weak, nullptr);
        InterlockedExchange(&n.state, 0);
    }
}
inline void NoteThrownParts(BYTE* thing);
inline void CountThrown(BYTE* thing, bool shown, BYTE* told);
inline void RecordFallen(Frame* f, BYTE* sam, int* left) {
    TakeThrown(f->qpc);
    for (Follow& w : g_follow) {
        if (!w.weak.target || w.seen == f->qpc) continue;
        BYTE* const e = w.weak.target - 0x20;
        const uint64_t flags = Rd<uint64_t>(e, 0x98);
        double far2 = 0;
        for (int i = 0; i < 3; ++i) far2 += (Rd<double>(e, 0xE8 + i * 8) - Rd<double>(sam, 0xE8 + i * 8)) * (Rd<double>(e, 0xE8 + i * 8) - Rd<double>(sam, 0xE8 + i * 8));
        const LONG64 loose = w.loose ? w.loose : f->qpc;
        const bool thrown = IsThrown(e), young = thrown && f->qpc - loose < g_echo.freq / 2;
        const double reach = thrown ? kThrownFar : kFollowFar;
        if ((!InWorld(e) && !young) || ((flags >> 29) & 1) || (Rd<BYTE*>(e, 0x80) && !thrown) || !(far2 < reach * reach) || LainTooLong(e, f->qpc - loose)) {
            SetWeak(&w.weak, nullptr);
            continue;
        }
        if (!w.loose && ++g_fell <= 12) Event("items: a piece %X came off him and is followed where it falls, %.1f m from him", static_cast<uint32_t>(Rd<BYTE*>(e, 0) - g_echo.base), sqrt(far2));
        w.loose = loose;
        if (thrown) Fly(e, f->qpc);
        if (thrown) NoteThrownParts(e);
        const int own = RecordItem(f, sam, e, nullptr, loose);
        if (thrown) WalkLoose(f, sam, e, own, nullptr, 1, left, loose), CountThrown(e, own != kNobody, &w.told);
    }
    EndFlights(f->qpc);
}
inline Id ChargerOfRide();
inline BYTE* ChargerSamUses(BYTE* sam);
inline void LineFor(const Id& building);
inline void NoteWetPrint(BYTE* sam, Frame* f);
inline void WetPrintFor(const Frame* now);
inline bool FrameRoom(Frame** ring) {
    if (!*ring) *ring = static_cast<Frame*>(VirtualAlloc(nullptr, sizeof(Frame) * kFrames, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
    return *ring != nullptr;
}
inline const Frame* NewestFrame() { return *g_my_framed ? &(*g_my_frames)[(*g_my_framed - 1) % kFrames] : nullptr; }
inline void KeepLent(Frame* f, const Frame* was) {
    if (!was) return;
    int now[kPieces];
    for (int i = 0; i < was->items; ++i) {
        now[i] = kNobody;
        for (int k = 0; k < f->items; ++k)
            if (f->item[k].slot == was->item[i].slot && f->item[k].id == was->item[i].id) now[i] = k;
    }
    for (int i = 0; i < was->items && f->items < kPieces; ++i) {
        const ItemNow& p = was->item[i];
        Piece& q = g_my_piece[p.slot];
        if (now[i] != kNobody || !q.used || q.id != p.id || q.loose || q.ride || f->joints + q.joints > kFrameJoints) continue;
        const auto far2 = [&](const double* a) { return (a[0] - p.at[0]) * (a[0] - p.at[0]) + (a[1] - p.at[1]) * (a[1] - p.at[1]) + (a[2] - p.at[2]) * (a[2] - p.at[2]); };
        const double none[3] = {};
        int by = kNobody;
        for (int k = 0; k < was->items; ++k) {
            const ItemNow& a = was->item[k];
            const Piece& o = g_my_piece[a.slot];
            if (now[k] == kNobody || o.loose || o.ride || a.at[0] * a.at[0] + a.at[1] * a.at[1] + a.at[2] * a.at[2] < 0.01) continue;
            if (by == kNobody || far2(a.at) < far2(was->item[by].at)) by = k;
        }
        ItemNow& n = f->item[f->items++];
        n = p, n.joint_at = f->joints, q.seen = f->qpc;
        if (by != kNobody && far2(none) >= 0.01) {
            const ItemNow &a = was->item[by], &b = f->item[now[by]];
            double d[3], own[3], side[9];
            for (int k = 0; k < 3; ++k) d[k] = p.at[k] - a.at[k];
            for (int k = 0; k < 3; ++k) {
                own[k] = d[0] * a.turn[k * 3] + d[1] * a.turn[k * 3 + 1] + d[2] * a.turn[k * 3 + 2];
                for (int j = 0; j < 3; ++j) side[k * 3 + j] = 1.0 * p.turn[k * 3] * a.turn[j * 3] + 1.0 * p.turn[k * 3 + 1] * a.turn[j * 3 + 1] + 1.0 * p.turn[k * 3 + 2] * a.turn[j * 3 + 2];
            }
            for (int k = 0; k < 3; ++k) {
                n.at[k] = b.at[k] + own[0] * b.turn[k] + own[1] * b.turn[3 + k] + own[2] * b.turn[6 + k];
                for (int j = 0; j < 3; ++j) n.turn[k * 3 + j] = static_cast<float>(side[k * 3] * b.turn[j] + side[k * 3 + 1] * b.turn[3 + j] + side[k * 3 + 2] * b.turn[6 + j]);
            }
        }
        memcpy(f->joint + f->joints * 12, was->joint + p.joint_at * 12, static_cast<size_t>(q.joints) * kJointBytes);
        f->joints += q.joints;
        for (int k = 0; k < was->faces && f->faces < kFaces; ++k)
            if (was->face[k].slot == p.slot) f->face[f->faces++] = was->face[k];
        for (int k = 0; k < was->layers && f->layers < kLayers; ++k) {
            const LayerNow& w = was->layer[k];
            if (w.slot != p.slot || f->joints + w.joints > kFrameJoints) continue;
            memcpy(f->joint + f->joints * 12, was->joint + w.joint_at * 12, static_cast<size_t>(w.joints) * kJointBytes);
            f->layer[f->layers] = w, f->layer[f->layers++].joint_at = f->joints, f->joints += w.joints;
        }
        ++g_items.lent;
    }
}
inline void RecordItems(BYTE* sam, BYTE* shoes, LONG64 stamp, bool lends = false) {
    if (!FrameRoom(g_my_frames)) return;
    if (*g_my_framed && stamp - NewestFrame()->qpc < g_echo.freq / 400) return;
    Frame* f = &(*g_my_frames)[*g_my_framed % kFrames];
    f->qpc = stamp;
    f->items = f->joints = f->faces = f->layers = 0;
    RecordFace(f, sam, -1);
    f->lights = RecordLights(sam);
    f->pace = PaceNow(), f->guitar = static_cast<BYTE>(g_guitar.mine & 7);
    ReadParts(sam, &f->parts);
    BYTE* mc = Rd<BYTE*>(sam, 0x5720);
    memset(f->glow, 0, sizeof(f->glow));
    memset(f->strips, 0, sizeof(f->strips));
    if (mc && Rd<BYTE*>(mc, 0) == g_echo.base + kModelControlVtable) {
        memcpy(f->glow, mc + 0x2BC0, 16);
        if (Rd<void*>(mc, 0x2C00)) f->glow[3] *= Rd<float>(mc, 0x2C60);
        memcpy(f->strips, mc + 0x2B40, 20);
        memcpy(f->strips + 5, mc + 0x2BA0, 12);
    }
    BYTE* const charger = ChargerSamUses(sam);
    f->charger = charger ? IdOf(charger) : ChargerOfRide();
    if (charger && None(f->charger)) ++g_items.charger_nameless;
    NoteWetPrint(sam, f);
    int left = 400;
    CargoBegins();
    Walk(f, sam, sam, kSam, shoes, 0, &left);
    BYTE* const ride = Rd<BYTE*>(sam, 0x80);
    if (g_items.my_ride && ride != g_items.my_ride) g_items.left_ride = g_items.my_ride, g_items.left_at = Clock();
    g_items.my_ride = IsRide(ride) && !RidesAlong(ride) ? ride : nullptr;
    if (g_items.my_ride) {
        const int own = RecordItem(f, sam, ride, nullptr);
        if (own != kNobody) Walk(f, sam, ride, own, nullptr, 1, &left);
    }
    RecordMounted(f, sam, ride, &left);
    RecordFlights(f, sam);
    RecordCarriers(f, sam);
    RecordUnheld(f, sam, &left);
    RecordProps(f, sam, &left);
    RecordFallen(f, sam, &left);
    if (lends) KeepLent(f, NewestFrame());
    RecordCargo(f, sam);
    Guarded(&g_items.effects_dead, "effects", [&] { RecordEffects(sam, f); });
    CheckSent(f, offsetof(Frame, joint), "frames");
    ++*g_my_framed;
    g_items.fresh = true;
}

struct Moment {
    const Frame *a = nullptr, *b = nullptr;
    float w = 0;
    const Frame *before = nullptr, *after = nullptr;
};
inline bool FindFrames(LONG64 target, Moment* m) {
    const LONG64 n = g_items.frames, oldest = n > kFrames - 2 ? n - (kFrames - 2) : 0;
    for (LONG64 i = n - 1; i > oldest; --i) {
        const Frame *p = &g_items.ring[(i - 1) % kFrames], *q = &g_items.ring[i % kFrames];
        if (p->qpc > target) continue;
        double w = q->qpc > p->qpc ? static_cast<double>(target - p->qpc) / static_cast<double>(q->qpc - p->qpc) : 0.0;
        if (w > 1) w = 1;
        if (q->qpc - p->qpc > g_echo.freq / 2) w = w < 0.5 ? 0 : 1;
        *m = {p, q, static_cast<float>(w)};
        if (i - 2 >= oldest) m->before = &g_items.ring[(i - 2) % kFrames];
        if (i + 1 < n) m->after = &g_items.ring[(i + 1) % kFrames];
        return true;
    }
    return false;
}
struct Seat {
    double above, half;
};
inline bool SeatAt(LONG64 time, const BYTE* sam, Seat* out) {
    Moment m;
    if (g_items.frames < 2 || !FindFrames(time, &m)) return false;
    const Frame* f = m.w >= 1 ? m.b : m.a;
    const float* s = reinterpret_cast<const float*>(sam + 24);
    for (int k = 0; k < f->items; ++k) {
        const ItemNow& n = f->item[k];
        const Piece& q = g_items.piece[n.slot];
        if (!q.used || q.id != n.id || !q.ride) continue;
        out->above = -(n.at[0] * s[2] + n.at[1] * s[5] + n.at[2] * s[8]);
        auto reach = [&](int axis) {
            const float* t = n.turn + axis * 3;
            const double side = t[0] * s[0] + t[1] * s[3] + t[2] * s[6], least = fabs(q.size[axis]), most = fabs(q.size[axis + 2]);
            return fabs(side) * (least > most ? least : most);
        };
        out->half = reach(0) + reach(1) + fabs(n.at[0] * s[0] + n.at[1] * s[3] + n.at[2] * s[6]);
        return fabs(out->above) < 5 && out->half > 0.1 && out->half < 8;
    }
    return false;
}
inline const ItemNow* ItemIn(const Frame* f, int slot, int id) {
    for (int j = 0; j < f->items; ++j)
        if (f->item[j].slot == slot && f->item[j].id == id) return &f->item[j];
    return nullptr;
}
inline double Far2(const double* a, const double* b) {
    double d = 0;
    for (int i = 0; i < 3; ++i) d += (a[i] - b[i]) * (a[i] - b[i]);
    return d;
}
inline void MixPlace(double* at, float* turn, const double* to, const float* to_turn, float w) {
    float r[9];
    for (int i = 0; i < 3; ++i) at[i] = at[i] * (1 - w) + to[i] * w;
    for (int i = 0; i < 9; ++i) r[i] = turn[i] * (1 - w) + to_turn[i] * w;
    if (Straighten(r)) memcpy(turn, r, sizeof(r));
}
inline bool JointsInside(const Frame* f, const ItemNow* n, int joints) {
    return joints >= 0 && joints <= kPieceJoints && f->joints >= 0 && f->joints <= kFrameJoints && n->joint_at >= 0 && n->joint_at <= f->joints - joints;
}
struct Stood {
    const BYTE* at[4] = {};
    bool asked = false;
};
inline void StoodAt(const Moment& m, Stood* s) {
    const Frame* const f[4] = {m.before, m.a, m.b, m.after};
    const LONG64 n = g_echo.ring_count, oldest = n > kRing - 64 ? n - (kRing - 64) : 0;
    LONG64 least = m.a->qpc;
    for (const Frame* one : f)
        if (one && one->qpc < least) least = one->qpc;
    for (LONG64 i = n - 1; i >= oldest; --i) {
        const PoseRecord& r = g_echo.ring[i % kRing];
        if (r.qpc < least) break;
        for (int k = 0; k < 4; ++k)
            if (f[k] && !s->at[k] && r.qpc == f[k]->qpc) s->at[k] = r.transform;
    }
    s->asked = true;
}
inline const ItemNow* WholeItem(const Frame* f, int slot, int id, int joints) {
    const ItemNow* const n = f ? ItemIn(f, slot, id) : nullptr;
    return n && JointsInside(f, n, joints) ? n : nullptr;
}
inline bool AsItFlew(const double* move, LONG64 ticks, const double* from, const double* to, LONG64 beside_ticks) {
    if (ticks <= 0 || beside_ticks <= 0 || beside_ticks > g_echo.freq / 2) return false;
    const double scale = static_cast<double>(ticks) / static_cast<double>(beside_ticks);
    double off2 = 0, told2 = 0;
    for (int i = 0; i < 3; ++i) {
        const double told = (to[i] - from[i]) * scale;
        off2 += (move[i] - told) * (move[i] - told), told2 += told * told;
    }
    const double most = 3 + 0.5 * sqrt(told2);
    return off2 < most * most;
}
inline bool LooseAt(const Moment& m, Stood* s, int slot, int id, int joints, BYTE* place) {
    const ItemNow *p = WholeItem(m.a, slot, id, joints), *q = WholeItem(m.b, slot, id, joints);
    if (slot < 0 || slot >= kPieces || (!p && !(q && m.w >= 1))) return false;
    if (!s->asked) StoodAt(m, s);
    const BYTE *const sam_a = s->at[1], *const sam_b = s->at[2];
    if (!p || (q && m.w >= 1)) return sam_b ? (Attach(sam_b, q->at, q->turn, place), true) : false;
    if (!sam_a || (q && !sam_b)) return false;
    Attach(sam_a, p->at, p->turn, place);
    if (!q) return true;
    alignas(16) BYTE next[0x40];
    Attach(sam_b, q->at, q->turn, next);
    double from[3], to[3], move[3];
    float turn[9], to_turn[9];
    memcpy(from, place, 24), memcpy(to, next, 24), memcpy(turn, place + 24, 36), memcpy(to_turn, next + 24, 36);
    for (int i = 0; i < 3; ++i) move[i] = to[i] - from[i];
    const double far2 = Far2(from, to);
    const LONG64 ticks = m.b->qpc - m.a->qpc;
    bool slides = far2 < 9;
    if (!slides) {
        auto there = [&](const Frame* f, const BYTE* sam, double* at) {
            const ItemNow* const n = sam ? WholeItem(f, slot, id, joints) : nullptr;
            if (!n) return false;
            alignas(16) BYTE then[0x40];
            Attach(sam, n->at, n->turn, then);
            memcpy(at, then, 24);
            return true;
        };
        double beside[3];
        slides = (there(m.before, s->at[0], beside) && AsItFlew(move, ticks, beside, from, m.a->qpc - m.before->qpc)) ||
                 (there(m.after, s->at[3], beside) && AsItFlew(move, ticks, to, beside, m.after->qpc - m.b->qpc));
        if (slides && g_items.flew_at[slot] != m.b->qpc) {
            const float speed = static_cast<float>(sqrt(far2) * static_cast<double>(g_echo.freq) / static_cast<double>(ticks));
            g_items.flew_at[slot] = m.b->qpc, InterlockedIncrement(&g_items.flew);
            if (speed > g_items.flew_fastest) g_items.flew_fastest = speed;
        }
    }
    if (slides) {
        MixPlace(from, turn, to, to_turn, m.w);
        memcpy(place, from, 24), memcpy(place + 24, turn, 36);
        return true;
    }
    if (g_mounted.held_at[slot] != m.b->qpc && far2 < 1e12 && InterlockedIncrement(&g_items.jumps_told) <= 12)
        Event("items: a loose piece of his (place %d in the table) was put %.1f m away between two moments %lld ms apart; it was %.1f m from him. It stands where it was until the newer moment",
              slot, sqrt(far2), static_cast<long long>(ticks * 1000 / g_echo.freq), sqrt(p->at[0] * p->at[0] + p->at[1] * p->at[1] + p->at[2] * p->at[2]));
    PlaceHeld(slot, far2, m.a->qpc, m.b->qpc);
    return true;
}
inline bool ItemAt(const Moment& m, int slot, int id, int joints, double* at, float* turn, float* joint, bool placed = false) {
    const ItemNow *p = ItemIn(m.a, slot, id), *q = ItemIn(m.b, slot, id);
    if (p && !JointsInside(m.a, p, joints)) p = nullptr, ++g_items.outside;
    if (q && !JointsInside(m.b, q, joints)) q = nullptr, ++g_items.outside;
    if (!p && !(q && m.w >= 1)) return false;
    if (!p) p = q;
    const Frame* from = p == q ? m.b : m.a;
    memcpy(at, p->at, sizeof(p->at)), memcpy(turn, p->turn, sizeof(p->turn));
    if (!q || p == q) return memcpy(joint, from->joint + p->joint_at * 12, static_cast<size_t>(joints) * kJointBytes), true;
    MixJoints(from->joint + p->joint_at * 12, m.b->joint + q->joint_at * 12, m.w, joint, joints);
    if (placed) return true;
    if (Far2(p->at, q->at) < (g_items.piece[slot].loose ? 9 : 0.04)) MixPlace(at, turn, q->at, q->turn, m.w);
    else if (m.w >= 1) memcpy(at, q->at, sizeof(q->at)), memcpy(turn, q->turn, sizeof(q->turn));
    else PlaceHeld(slot, Far2(p->at, q->at), m.a->qpc, m.b->qpc);
    return true;
}
inline void PlayFace(BYTE* owner, int at, const float* value, int count, BYTE rest) {
    BYTE* face = FaceOf(owner);
    if (!face) return;
    FaceSwitch& s = g_items.face[at];
    const ptrdiff_t own = Rd<const float*>(face, 0x180) - Rd<const float*>(face, 0x178);
    BYTE* now = Rd<BYTE*>(face, 0x238);
    if (own != count) return;
    if (now && now != s.pose) return void(++g_items.foreign_face);
    float* list = s.list[s.next = (s.next + 1) % 3];
    for (int i = 0; i < count; ++i) list[i] = Finite(value[i]) ? (value[i] < -1.5f ? -1.5f : value[i] > 1.5f ? 1.5f : value[i]) : 0.0f;
    const float* end = list + count;
    memcpy(s.pose + 0xA0, &end, 8);
    MemoryBarrier();
    memcpy(s.pose + 0x98, &list, 8);
    if (face[0x2BD] != 1) {
        const int zero = 0;
        memcpy(face + 0x2B8, &zero, 4);
        face[0x2BD] = 1;
    }
    face[0x2BE] = rest;
    const BYTE* pose = s.pose;
    if (!now) memcpy(face + 0x238, &pose, 8);
    if (at == 0) g_items.face_count = count;
}
inline int FaceAt(const Moment& m, int slot, float* value, BYTE* rest) {
    const FaceNow *p = nullptr, *q = nullptr;
    for (int i = 0; i < m.a->faces; ++i)
        if (m.a->face[i].slot == slot) p = &m.a->face[i];
    for (int i = 0; i < m.b->faces; ++i)
        if (m.b->face[i].slot == slot) q = &m.b->face[i];
    if (!p) return 0;
    *rest = p->rest;
    const bool both = q && q->count == p->count;
    for (int i = 0; i < p->count; ++i) value[i] = both ? p->value[i] * (1 - m.w) + q->value[i] * m.w : p->value[i];
    return p->count;
}
inline void DropFace(BYTE* owner) {
    BYTE* face = FaceOf(owner);
    const uint64_t none = 0;
    for (FaceSwitch& s : g_items.face)
        if (face && Rd<BYTE*>(face, 0x238) == s.pose) memcpy(face + 0x238, &none, 8);
}
bool LegsBend(int joints);
bool FollowLegs(float* joint, const BYTE* bone, int count);
inline int StateShown();
struct GearCheck {
    int step = 0, slot = -1, last = -1, checked = 0, stretched = 0, jumped = 0, joints = 0;
    float most = 0, jump = 0, moved[256][3];
    int state_most = 0, state_jump = 0;
    Id model_most, model_jump;
};
inline GearCheck g_gear;
inline void CheckGear(const Piece& q, const BYTE* bone, const float* was, const float* now) {
    GearCheck& g = g_gear;
    const int slot = static_cast<int>(&q - g_items.piece), turn_of = g.step % 16;
    if (turn_of > 1 || (turn_of == 1 && (slot != g.slot || q.joints != g.joints)) || q.joints > 256) return;
    if (!turn_of) {
        if (g.slot >= 0 || slot <= g.last) return;
        g.slot = g.last = slot, g.joints = q.joints;
    }
    static float a[256][3], b[256][3], ta[256][4], tb[256][4];
    auto whole = [&](const float* joint, float (*at)[3], float (*turn)[4], int j, int p) {
        float m[9];
        memcpy(at[j], joint + j * 12 + 4, 12), memcpy(turn[j], joint + j * 12, 16);
        if (p < 0) return;
        const float *r = turn[p], x = r[0], y = r[1], z = r[2], w = r[3], *l = joint + j * 12, *t = l + 4;
        m[0] = 1 - 2 * (y * y + z * z), m[1] = 2 * (x * y - z * w), m[2] = 2 * (x * z + y * w), m[3] = 2 * (x * y + z * w), m[4] = 1 - 2 * (x * x + z * z);
        m[5] = 2 * (y * z - x * w), m[6] = 2 * (x * z - y * w), m[7] = 2 * (y * z + x * w), m[8] = 1 - 2 * (x * x + y * y);
        for (int i = 0; i < 3; ++i) at[j][i] = at[p][i] + m[i * 3] * t[0] + m[i * 3 + 1] * t[1] + m[i * 3 + 2] * t[2];
        const float out[4] = {w * l[0] + x * l[3] + y * l[2] - z * l[1], w * l[1] - x * l[2] + y * l[3] + z * l[0], w * l[2] + x * l[1] - y * l[0] + z * l[3], w * l[3] - x * l[0] - y * l[1] - z * l[2]};
        memcpy(turn[j], out, 16);
    };
    const int state = StateShown();
    bool longer = false, jumps = false;
    for (int j = 0; j < q.joints; ++j) {
        const int p = Rd<int16_t>(bone, static_cast<size_t>(j) * 0x20 + 0x1C);
        if (p >= j) return;
        whole(was, a, ta, j, p), whole(now, b, tb, j, p);
        float la = 0, lb = 0, d = 0;
        for (int i = 0; i < 3; ++i) {
            const float v = b[j][i] - a[j][i];
            if (p >= 0) la += (a[j][i] - a[p][i]) * (a[j][i] - a[p][i]), lb += (b[j][i] - b[p][i]) * (b[j][i] - b[p][i]);
            d += (v - g.moved[j][i]) * (v - g.moved[j][i]), g.moved[j][i] = v;
        }
        const float more = la > 1e-4f && la < 0.35f * 0.35f ? fabsf(sqrtf(lb) - sqrtf(la)) : 0;
        longer |= more > 0.03f, jumps |= turn_of == 1 && d > 0.03f * 0.03f;
        if (more > g.most) g.most = more, g.state_most = state, g.model_most = q.model_res;
        if (turn_of == 1 && d > g.jump * g.jump) g.jump = sqrtf(d), g.state_jump = state, g.model_jump = q.model_res;
    }
    if (turn_of == 1) ++g.checked, g.stretched += longer, g.jumped += jumps;
}
inline void LogGear() {
    const GearCheck& g = g_gear;
    if (g_log_now && g.checked)
        g_log_now("gear on bent legs: looked %d times, a part longer than on me %d (most %.3f m, %08lX, state %d), jumped %d (most %.3f m in a step, %08lX, state %d)", g.checked, g.stretched, g.most,
                  _byteswap_ulong(static_cast<uint32_t>(g.model_most.lo)), g.state_most, g.jumped, g.jump, _byteswap_ulong(static_cast<uint32_t>(g.model_jump.lo)), g.state_jump);
}
inline void BendWithLegs(Piece* q, const BYTE* bone, const double* at, const float* turn) {
    static float seen[kPieceJoints * 12], straight[kPieceJoints * 12];
    if (!bone || !LegsBend(q->joints)) return;
    memcpy(seen, q->joint, static_cast<size_t>(q->joints) * kJointBytes);
    auto root = [&](int i) { return Rd<int16_t>(bone, static_cast<size_t>(i) * 0x20 + 0x1C) < 0; };
    for (int i = 0; i < q->joints; ++i)
        if (root(i)) MoveJoint(seen + i * 12, at, turn);
    if (g_gear.step % 16 < 2) memcpy(straight, seen, static_cast<size_t>(q->joints) * kJointBytes);
    if (!FollowLegs(seen, bone, q->joints)) return;
    if (g_gear.step % 16 < 2) CheckGear(*q, bone, straight, seen);
    for (int i = 0; i < q->joints; ++i)
        if (root(i)) JointBack(seen + i * 12, at, turn);
    memcpy(q->joint, seen, static_cast<size_t>(q->joints) * kJointBytes);
}
inline void PlayLayers(const Moment& main, const Moment* other, float w) {
    int n = 0;
    g_items.layers = 0;
    for (int k = 0; k < main.a->layers && n < kLayers; ++k) {
        const LayerNow& r = main.a->layer[k];
        const Piece* owner = r.slot >= 0 ? &g_items.piece[r.slot] : nullptr;
        BYTE* e = !owner ? g_body.entity : PieceAlive(*owner) ? owner->entity : nullptr;
        BYTE *c = e ? Rd<BYTE*>(e, 0x88) : nullptr, *m = nullptr;
        for (int order = r.order, left = 60; c && left > 0; c = Rd<BYTE*>(c, 0x90), --left) {
            m = LayerModel(c);
            if (m && Rd<BYTE*>(m, 0x30) && IdOf(Rd<BYTE*>(m, 0x30)) == r.model_res && JointCount(PoseOf(m)) == r.joints && order-- == 0) break;
            m = nullptr;
        }
        if (!m) continue;
        auto mixed = [&](const Moment& t, float* out) {
            auto in = [&](const Frame* f) -> const float* {
                for (int i = 0; i < f->layers; ++i)
                    if (f->layer[i].slot == r.slot && f->layer[i].order == r.order && f->layer[i].model_res == r.model_res && f->layer[i].joints == r.joints) return f->joint + f->layer[i].joint_at * 12;
                return nullptr;
            };
            const float *p = in(t.a), *q = in(t.b);
            if (!p) return false;
            if (q) MixJoints(p, q, t.w, out, r.joints);
            else memcpy(out, p, static_cast<size_t>(r.joints) * kJointBytes);
            return true;
        };
        LayerPlay& play = g_items.layer[n];
        float second[kLayerJoints * 12];
        if (!mixed(main, play.joint)) continue;
        if (other && mixed(*other, second)) MixJoints(play.joint, second, w, play.joint, r.joints);
        play.entity = c, play.model = m, play.joints = r.joints;
        ++n;
    }
    g_items.layers = g_items.layers_seen = n;
}
inline void KeepLights();
inline void PlayAllLights(const Frame* now, const bool* in) {
    const LONG64 newest = g_items.ring[(g_items.frames - 1) % kFrames].qpc;
    KeepLights();
    bool added = PlayLights(g_body.entity, now->lights, g_apart ? nullptr : g_body.made_for, kSam, 0);
    for (int k = 0; k < now->items && !added; ++k) {
        const int q_slot = now->item[k].slot;
        const Piece& q = g_items.piece[q_slot];
        if (in[now->item[k].slot]) added = PlayLights(q.entity, now->item[k].lights, !g_apart && g_items.fresh && q.seen == newest ? q.source : nullptr, q_slot, q.id);
    }
}
inline bool StaysForNext(Piece* q, const bool* in, LONG64 clock) {
    if (!q->drawn || !q->joints || q->ride) return false;
    for (int i = 0; i < kPieces; ++i) {
        const Piece& n = g_items.piece[i];
        if (!in[i] || &n == q || !n.entity || n.runs >= 2 || n.ride || n.joints != q->joints || n.parts != q->parts) continue;
        if (Far2(reinterpret_cast<const double*>(n.place), reinterpret_cast<const double*>(q->place)) > kNextNear * kNextNear) continue;
        if (!q->over) q->over = clock, ++g_items.bridged;
        return clock >= q->over && clock - q->over < static_cast<LONG64>(kNextWait * g_echo.freq);
    }
    return false;
}
inline void PiecesAhead(const bool* in, const BYTE* body_place, int* made, LONG64 clock) {
    const Frame* const next = &g_items.ring[(g_items.frames - 1) % kFrames];
    const Moment only{next, next, 0};
    for (int k = 0; k < next->items; ++k) {
        const ItemNow& n = next->item[k];
        Piece& q = g_items.piece[n.slot];
        if (in[n.slot] || !q.used || q.id != n.id || q.failed || q.ride) continue;
        if (!q.entity) {
            if (q.weak.target || *made >= 2 || clock < q.next_try) continue;
            if (!MakePiece(&q)) { q.next_try = clock + g_echo.freq / 4; continue; }
            ++*made, ++g_items.ahead;
        }
        double at[3];
        float turn[9];
        if (!PieceAlive(q) || !q.model || q.drawn || q.runs >= 2 || !ItemAt(only, n.slot, n.id, q.joints, at, turn, q.joint, false)) continue;
        Attach(body_place, at, turn, q.place);
        q.set = 1;
        if (!q.joints) Call<void>(kPlaceEntity, q.entity, static_cast<const void*>(q.place)), InterlockedIncrement(&q.runs);
        WearParts(q.entity, n.parts);
    }
}
inline bool CarrierStandsHere(const BYTE* place, int joints);
inline void PlayItems(LONG64 main_time, LONG64 other_time, float w, const BYTE* body_place, const BYTE* was = nullptr) {
    Moment main, second;
    const bool have = g_items.frames > 1 && FindFrames(main_time, &main);
    const Moment* other = have && w > 0 && FindFrames(other_time, &second) ? &second : nullptr;
    bool in[kPieces] = {};
    int made = 0;
    Stood stood;
    const LONG64 clock = Clock();
    const bool still = clock - g_items.kept >= g_echo.freq || clock < g_items.kept;
    if (still) g_items.kept = clock;
    if (++g_gear.step % 16 == 0 && g_gear.slot < 0) g_gear.last = -1;
    if (g_gear.step % 16 == 2 || g_gear.step % 16 == 0) g_gear.slot = -1;
    const Frame* now = have ? (main.w >= 1 ? main.b : main.a) : nullptr;
    LineFor(now ? now->charger : Id{});
    WetPrintFor(now);
    for (int k = 0; have && k < now->items; ++k) {
        const ItemNow& n = now->item[k];
        Piece& q = g_items.piece[n.slot];
        if (!q.used || q.id != n.id || q.failed) continue;
        if (q.entity && (q.parts != q.made_parts || q.joints != q.made_joints || !(q.model_res == q.made_model))) Bury(&q), ++g_items.remade;
        if (!q.entity && !q.weak.target && made < 2 && clock >= q.next_try) {
            if (MakePiece(&q)) ++made;
            else q.next_try = clock + g_echo.freq / 4;
        }
        if (!PieceAlive(q) || !q.model) continue;
        double at[3], at2[3];
        float turn[9], turn2[9];
        static float joint2[kPieceJoints * 12];
        const bool lies = was && q.loose && main_time >= q.loose;
        alignas(16) BYTE world[0x40];
        const bool in_world = lies && LooseAt(main, &stood, n.slot, n.id, q.joints, world);
        if (!ItemAt(main, n.slot, n.id, q.joints, at, turn, q.joint, in_world)) continue;
        in[n.slot] = true;
        if (lies) InterlockedIncrement(in_world ? &g_items.in_world : &g_items.not_in_world);
        if (!lies && other && ItemAt(*other, n.slot, n.id, q.joints, at2, turn2, joint2)) {
            MixJoints(q.joint, joint2, w, q.joint, q.joints);
            if (Far2(at, at2) < 0.25) MixPlace(at, turn, at2, turn2, w);
        }
        const BYTE *pose = PoseOf(q.model), *skeleton = pose ? Rd<const BYTE*>(pose, 0x20) : nullptr, *bone = skeleton ? Rd<const BYTE*>(skeleton, 0x38) : nullptr;
        if (lies) {
            if (!q.landed)
                for (int i = 0; i < 3; ++i) q.beside[i] = Rd<double>(body_place, i * 8) - Rd<double>(was, i * 8);
            const bool alone = main.w >= 1, stays = !in_world && q.landed && alone && q.stood_of && q.stood_of == main.b->qpc;
            q.landed = true;
            if (in_world) memcpy(q.place, world, 0x40);
            else if (!stays) Attach(was, at, turn, q.place);
            for (int i = 0; i < 3 && !stays; ++i) {
                const double v = Rd<double>(q.place, i * 8) + q.beside[i];
                memcpy(q.place + i * 8, &v, 8);
            }
            q.stood_of = alone && (in_world || stays) ? main.b->qpc : 0;
        } else {
            q.landed = false, q.stood_of = 0;
            BendWithLegs(&q, bone, at, turn);
            Attach(body_place, at, turn, q.place);
        }
        q.set = 1;
        if (!q.joints) Call<void>(kPlaceEntity, q.entity, static_cast<const void*>(q.place)), InterlockedIncrement(&q.runs);
        WearParts(q.entity, n.parts), NoteRing(q, n.parts);
        if (!q.entity[0x22F]) Call<void>(kCloseShadow, static_cast<void*>(q.entity), static_cast<uint8_t>(1), static_cast<uint8_t>(1));
    }
    if (have) PiecesAhead(in, body_place, &made, clock);
    g_items.live = 0;
    for (int i = 0; i < kPieces; ++i) {
        Piece& q = g_items.piece[i];
        if (!q.entity) continue;
        if (!PieceAlive(q)) {
            RemovePiece(&q);
            in[i] = false;
            continue;
        }
        g_items.live = g_items.live + 1;
        if (still) StillPiece(q);
        if (in[i]) q.over = 0;
        const bool show = (in[i] && q.runs >= 2) || RideHeld(q) || (!in[i] && StaysForNext(&q, in, clock));
        const bool covered = q.ride && RideCovered(q.id), draw = show && !covered && !(q.joints && !q.ride && CarrierStandsHere(q.place, q.joints));
        if (draw != q.drawn) reinterpret_cast<void (*)(void*, uint8_t)>(g_echo.base + kShowEntity)(q.entity, draw), q.drawn = draw;
        q.shown = show;
        if (covered && !BoardInstead(q.id)) in[i] = false;
        Call<void>(kWantUpdate, q.entity);
    }
    CoverProps();
    if (!have) return;
    WearParts(g_body.entity, now->parts);
    if (BYTE* his = Rd<BYTE*>(g_body.entity, 0x7D0); his && Rd<BYTE*>(his, 0) == g_echo.base + kModelControlVtable) {
        const float at_once = 0;
        memcpy(his + 0x2BB0, now->glow, 16);
        memcpy(his + 0x2BE4, &at_once, 4);
        memcpy(his + 0x2B30, now->strips, 16);
        memcpy(his + 0x2B74, &at_once, 4);
        memcpy(his + 0x2B50, now->strips + 4, 4);
        memcpy(his + 0x2BA0, now->strips + 5, 12);
    }
    Guarded(&g_items.layers_dead, "loose layers", [&] { PlayLayers(main, other, w); });
    if (g_items.layers_dead) g_items.layers = 0;
    Guarded(&g_items.lights_dead, "lamps", [&] { PlayAllLights(now, in); });
    Guarded(&g_items.effects_dead, "effects", [&] { PlayEffects(main_time, in, was); });
    for (int k = 0; k < now->faces; ++k) {
        const int slot = now->face[k].slot;
        float value[kFaceValues], value2[kFaceValues];
        BYTE rest = 0, rest2 = 0;
        BYTE* owner = slot < 0 ? g_body.entity : PieceAlive(g_items.piece[slot]) ? g_items.piece[slot].entity : nullptr;
        const int count = owner ? FaceAt(main, slot, value, &rest) : 0;
        if (!count) continue;
        if (other && FaceAt(*other, slot, value2, &rest2) == count)
            for (int i = 0; i < count; ++i) value[i] = value[i] * (1 - w) + value2[i] * w;
        PlayFace(owner, k, value, count, rest);
    }
}
inline void ItemsClean(bool world, bool shown) {
    for (Piece& q : g_items.piece) {
        if (!q.used) continue;
        const LONG64 last = g_items.frames ? g_items.ring[(g_items.frames - 1) % kFrames].qpc : Clock();
        const bool old = !world || last - q.seen > 5 * g_echo.freq;
        if (old && q.entity) RemovePiece(&q);
        if (!old || q.entity || q.weak.target) continue;
        if (!g_apart) FreeSlot(&q);
        else LetGo(q.held, &q.helds), q.failed = false;
    }
    CleanGraves();
    if (g_apart) CleanMyItems(shown);
    if (!world) ForgetItems(), ForgetFollowed();
    if (!world) ForgetFlights(), ForgetUnheld(), ForgetProps();
    if (!world && !g_body.entity && !g_body.weak.target) ForgetLights(), ForgetEffects();
}
inline void ItemsClean(bool world) { ItemsClean(world, world); }

}
