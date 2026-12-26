#pragma once
#include <nmmintrin.h>

static uint32_t PHash(const uint64_t* name) {
    const uint32_t a = static_cast<uint32_t>(_mm_crc32_u64(0, name[0]));
    return static_cast<uint32_t>(_mm_crc32_u64(a, name[1]));
}
struct PList {
    alignas(32) BYTE list[0x60], point[4][0x70];
    uint32_t hash[4];
};
alignas(16) static BYTE g_p_skeleton[0x80], g_p_table[16 * 0x18], g_p_file[2][0x80], g_p_suit[0x80], g_p_model[2][0x100], g_p_body[2][0x300], g_p_art[0x80], g_p_art_res[0x40];
static PList g_p_list, g_p_suit_list;
static const void* g_p_vtable[8];
static void* g_p_lists[1];
static const uint64_t kHand[2] = {0x1111, 0x2222}, kToe[2] = {0x3333, 0x4444}, kFist[2] = {0x5555, 0x6666}, kKnuckle[2] = {0x7777, 0x8888}, kSole[2] = {0x9999, 0xAAAA}, kUnknownPoint[2] = {0xBBBB, 0xCCCC};

static BYTE* PSkeleton(BYTE*) { return g_p_skeleton; }
static void PJoint(const uint64_t* name, int joint) {
    uint32_t at = PHash(name) | 0x80000000;
    const uint32_t hash = at;
    while (Rd<int>(g_p_table, (at & 15) * 0x18 + 0x14)) ++at;
    BYTE* slot = g_p_table + (at & 15) * 0x18;
    memcpy(slot, name, 16), memcpy(slot + 0x10, &joint, 4), memcpy(slot + 0x14, &hash, 4);
}
static void PPoint(PList* l, const uint64_t* name, const uint64_t* on, float x) {
    int n = Rd<int>(l->list, 0x30), i = n;
    const uint32_t hash = PHash(name);
    for (; i > 0 && l->hash[i - 1] > hash; --i) l->hash[i] = l->hash[i - 1], memcpy(l->point[i], l->point[i - 1], 0x70);
    BYTE* p = l->point[i];
    const float m[16] = {0, 1, 0, 0, -1, 0, 0, 0, 0, 0, 1, 0, x, 0, 0, 1};
    l->hash[i] = hash;
    memcpy(p, name, 16), memcpy(p + 0x10, on, 16), memcpy(p + 0x20, m, 64), Put(p, 0x60, U(g_img + kNoText));
    ++n;
    memcpy(l->list + 0x30, &n, 4), memcpy(l->list + 0x40, &n, 4), Put(l->list, 0x38, U(l->point)), Put(l->list, 0x48, U(l->hash));
}
static uint8_t PAsk(BYTE* file, const uint64_t* name, int* joint, float* at, const float* start = nullptr) {
    alignas(32) BYTE q[0x60] = {};
    alignas(32) float out[16];
    memcpy(q, name, 16);
    for (int i = 0; i < 4; ++i) reinterpret_cast<float*>(q + 0x10)[i * 5] = 1;
    if (start) memcpy(q + 0x10, start, 64);
    const uint8_t found = reinterpret_cast<uint8_t (*)(BYTE*, const void*, BYTE*, int*, float*)>(g_img + kFindPoint)(file, q, g_p_skeleton, joint, out);
    memcpy(at, out, 64);
    return found;
}
static BYTE* PArt(BYTE* list, const BYTE* type) { return list == g_p_body[0] + 0xA0 && type == g_img + kTypeArtParts ? g_p_art : nullptr; }
static void PTell(BYTE* e, BYTE*, BYTE* q, uint64_t) {
    e -= 0x2D0;
    alignas(32) BYTE name[0x60];
    memcpy(name, q + 0x10, 16), memcpy(name + 0x10, q + 0x20, 0x40);
    q[0x70] = reinterpret_cast<uint8_t (*)(BYTE*, const void*, BYTE*, int*, float*)>(g_img + kFindPoint)(Rd<BYTE*>(Rd<BYTE*>(e, 0xC8), 0x30), name, g_p_skeleton, reinterpret_cast<int*>(q + 0x74), reinterpret_cast<float*>(q + 0x80));
}

static void PointsRehearsal(BYTE* img) {
    g_img = img;
    StandIn(kFindComponent, reinterpret_cast<const void*>(&PArt)), StandIn(kTell, reinterpret_cast<const void*>(&PTell));
    const int one = 1, places = 16;
    Put(g_p_skeleton, 0x40, U(g_p_table)), memcpy(g_p_skeleton + 0x4C, &places, 4);
    PJoint(kHand, 5), PJoint(kToe, 9);
    g_p_vtable[7] = reinterpret_cast<const void*>(&PSkeleton);
    for (int i = 0; i < 2; ++i) {
        Put(g_p_file[i], 0, U(g_p_vtable)), memcpy(g_p_file[i] + 8, &one, 4);
        Put(g_p_model[i], 0, U(img + kSkinnedModelVtable)), Put(g_p_model[i], 0x30, U(g_p_file[i])), Put(g_p_body[i], 0xC8, U(g_p_model[i]));
    }
    PPoint(&g_p_list, kFist, kHand, 0.1f), PPoint(&g_p_list, kKnuckle, kFist, 0.25f);
    g_p_lists[0] = g_p_list.list, memcpy(g_p_file[0] + 0x50, &one, 4), Put(g_p_file[0], 0x58, U(g_p_lists));
    PPoint(&g_p_suit_list, kSole, kToe, 0.5f);
    memcpy(g_p_suit + 8, &one, 4), Put(g_p_suit, 0x30, U(g_p_suit_list.list));
    Put(g_p_art, 0x30, U(g_p_art_res)), Put(g_p_art_res, 0x20, U(g_p_suit));
    BYTE *sam = g_p_body[0], *him = g_p_body[1], *mine = g_p_file[0], *his = g_p_file[1];
    int joint = 0;
    float at[16];
    Check(PAsk(mine, kFist, &joint, at) && joint == 5 && at[12] == 0.1f && PAsk(his, kHand, &joint, at) && joint == 5, "points: the game finds my glove's fist, and plain joints on both of us");
    Check(!PAsk(his, kFist, &joint, at) && joint == -1, "points: on him it finds no fist (that was the ball at his ankles)");
    LendPoints(sam, him);
    Check(PAsk(his, kFist, &joint, at) && joint == 5 && at[12] == 0.1f, "points: now he has my fist: same joint, same offset");
    float mine_at[16];
    int mine_joint = 0;
    Check(PAsk(his, kKnuckle, &joint, at) && PAsk(mine, kKnuckle, &mine_joint, mine_at) && joint == mine_joint && !memcmp(at, mine_at, 64), "points: also a point that hangs on another point");
    Check(PAsk(his, kSole, &joint, at) && joint == 9 && at[12] == 0.5f, "points: and the points of the suit");
    Check(!PAsk(his, kUnknownPoint, &joint, at) && joint == -1 && g_points.unknown == 1 && g_points.lent == 3, "points: what nobody knows stays unknown, and is counted");
    Check(Rd<int>(mine, 8) == 2 && Rd<int>(g_p_suit, 8) == 2 && Rd<int>(his, 8) == 1, "points: my lists are held while he uses them");
    const float start[16] = {1, 0, 0, 0, 0, 0, 1, 0, 0, -1, 0, 0, 0.3f, 0.2f, 0.7f, 1};
    float want[16], got[16], offset[16];
    bool close = AskPoint(sam, kKnuckle, &joint, offset) && PAsk(mine, kKnuckle, &mine_joint, want, start);
    Times(start, offset, got);
    for (int i = 0; i < 16; ++i) close = close && fabsf(want[i] - got[i]) < 1e-5f;
    Check(close && joint == 5, "points: a place on a point is the same place on its joint (checked against the game's own sum)");
    uint64_t name[2] = {};
    Check(JointNumber(g_p_skeleton, kToe) == 9 && JointNumber(g_p_skeleton, kFist) == -1 && JointName(g_p_skeleton, 5, name) && !memcmp(name, kHand, 16) && !JointName(g_p_skeleton, 77, name), "points: joints by name and by number");

    static BYTE part[0x200];
    static Effect f;
    float place[16];
    f = Effect{};
    memcpy(part + 0x52, kFist, 16), memcpy(part + 0x70, start, 64);
    HangOn(sam, part, &f, place);
    PAsk(mine, kFist, &joint, want, start);
    close = true;
    for (int i = 0; i < 16; ++i) close = close && fabsf(want[i] - place[i]) < 1e-5f;
    Check(f.named && !f.lost && !memcmp(f.joint, kHand, 16) && close, "points: the glove effect hangs on his hand, at the fist");
    memcpy(part + 0x52, kToe, 16), HangOn(sam, part, &f, place);
    Check(!f.named && !memcmp(f.joint, kToe, 16) && !memcmp(place, start, 64), "points: on a plain joint nothing changes");
    memcpy(part + 0x52, kUnknownPoint, 16), HangOn(sam, part, &f, place);
    Check(f.lost && g_effects.lost == 1 && !memcmp(f.joint, kUnknownPoint, 16), "points: an unknown point is counted");

    static BYTE drawn[0x300], data[0xA0];
    auto* const was_sam = g_echo.sam_entity;
    g_echo.sam_entity = sam;
    memset(part + 0x52, 0, 16), f = Effect{};
    Put(part, 0x40, U(drawn)), Put(drawn, 0x20, U(part)), Put(drawn, 0x1A0, U(data)), Put(data, 0, U(img + kOnNumberState)), Put(data, 0x10, 9);
    HangOn(sam, part, &f, place);
    Check(!f.joint[0] && !f.joint[1] && !g_effects.numbered, "points: an effect that the game placed in another way is left alone");
    Put(drawn, 0x198, U(img + kOnNumber)), HangOn(sam, part, &f, place);
    Check(!memcmp(f.joint, kToe, 16) && !memcmp(place, start, 64) && g_effects.numbered == 1, "points: a punch that only has the number of a joint gets the name of that joint");
    Put(data, 0x10, 5), HangOn(sam, part, &f, place);
    Check(!memcmp(f.joint, kHand, 16) && g_effects.numbered == 1, "points: and follows when the game takes the other hand");
    Put(data, 0x10, 77), HangOn(sam, part, &f, place), Put(data, 0, 0), HangOn(sam, part, &f, place), Put(drawn, 0x20, 0), HangOn(sam, part, &f, place), Put(part, 0x40, 0), HangOn(sam, part, &f, place);
    Check(!memcmp(f.joint, kHand, 16), "points: an unknown number, or a drawing that is gone, changes nothing");
    const BYTE* code = g_echo.base + kOnNumber;
    const BYTE reads[] = {0x48, 0x8B, 0x41, 0x68}, number[] = {0x45, 0x8B, 0x42, 0x10};
    Check(!memcmp(code + 6, reads, 4) && !memcmp(code + 0x53, number, 4), "points: in the game's own code the number is where I read it");
    g_echo.sam_entity = was_sam, g_effects.numbered = 0;

    for (int i = 0; i < 3; ++i) LendPoints(nullptr, nullptr);
    Check(!PAsk(his, kFist, &joint, at) && Rd<int>(mine, 8) == 2, "points: he is gone: nothing is lent at once, my lists are let go a little later");
    LendPoints(nullptr, nullptr);
    Check(Rd<int>(mine, 8) == 1 && Rd<int>(g_p_suit, 8) == 1 && !g_points.mine && !g_points.suit, "points: and given back exactly once");
    LendPoints(nullptr, nullptr), LendPoints(sam, sam);
    Check(!g_points.his && Rd<int>(mine, 8) == 1, "points: the same model file needs no help");
    g_points.lent = g_points.unknown = 0, g_effects.named = g_effects.lost = 0;
}
