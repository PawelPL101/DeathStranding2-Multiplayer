#pragma once

namespace ds2coop {

constexpr uint32_t kFindPoint = 0x283B10;
constexpr uint32_t kFindArtPoint = 0x3475C0;
constexpr uint32_t kFindJoint = 0x157460;
constexpr uint32_t kTell = 0x1618C0;
constexpr uint32_t kPointQuestion = 0x311C680;
constexpr uint32_t kTypeArtParts = 0x4205EC0;

struct Points {
    Detour find;
    BYTE* volatile his = nullptr;
    BYTE *mine = nullptr, *suit = nullptr;
    int quiet = 0, changes = 0;
    volatile LONG lent = 0, unknown = 0;
    volatile LONG dead = 0;
};
inline Points g_points;

inline uint8_t FindPointHook(BYTE* file, const void* name, BYTE* skeleton, int* joint, float* offset) {
    auto find = reinterpret_cast<uint8_t (*)(BYTE*, const void*, BYTE*, int*, float*)>(g_points.find.call_original);
    uint8_t found = find(file, name, skeleton, joint, offset);
    if (found || !file || file != g_points.his || g_points.dead || g_echo.off) return found;
    if (BYTE* mine = g_points.mine) found = find(mine, name, skeleton, joint, offset);
    if (!found)
        if (BYTE* suit = g_points.suit) found = Call<uint8_t>(kFindArtPoint, suit, skeleton, name, joint, offset);
    InterlockedIncrement(found ? &g_points.lent : &g_points.unknown);
    return found;
}
inline BYTE* ModelFile(BYTE* e) {
    BYTE* m = e ? Rd<BYTE*>(e, 0xC8) : nullptr;
    return m && Rd<BYTE*>(m, 0) == g_echo.base + kSkinnedModelVtable ? Rd<BYTE*>(m, 0x30) : nullptr;
}
inline BYTE* SkeletonOf(BYTE* file) { return file ? reinterpret_cast<BYTE* (*)(BYTE*)>(Rd<void*>(Rd<BYTE*>(file, 0), 0x38))(file) : nullptr; }
inline void LendPoints(BYTE* sam, BYTE* him) {
    Points& p = g_points;
    BYTE *his = nullptr, *mine = nullptr, *suit = nullptr;
    if (sam && him) {
        his = ModelFile(him), mine = ModelFile(sam);
        if (!his || !mine || his == mine || SkeletonOf(his) != SkeletonOf(mine)) his = mine = nullptr;
        if (mine) {
            BYTE *art = static_cast<BYTE*>(FindComponent(sam, kTypeArtParts)), *data = art ? Rd<BYTE*>(art, 0x30) : nullptr;
            suit = data ? Rd<BYTE*>(data, 0x20) : nullptr;
            if (g_apart) suit = g_body.suit ? Rd<BYTE*>(g_body.suit, 0x20) : nullptr;
        }
    }
    if (mine == p.mine && suit == p.suit) return void((p.his = his, p.quiet = 0));
    p.his = nullptr;
    if (++p.quiet < 4 && (p.mine || p.suit)) return;
    if (mine) Hold(mine);
    if (suit) Hold(suit);
    if (p.mine) Call<void>(kRelease, p.mine);
    if (p.suit) Call<void>(kRelease, p.suit);
    p.mine = mine, p.suit = suit, p.quiet = 0;
    MemoryBarrier();
    p.his = his;
    if (his) ++p.changes, Event("points: he may use the named points of my body (lists: his %d, mine %d, suit %s)", Rd<int>(his, 0x50), Rd<int>(mine, 0x50), suit && Rd<void*>(suit, 0x30) ? "yes" : "no");
}

inline int JointNumber(BYTE* skeleton, const uint64_t* name) {
    const int at = Call<int>(kFindJoint, skeleton + 0x40, name);
    const BYTE* table = Rd<BYTE*>(skeleton, 0x40);
    return table && at >= 0 && at < Rd<int>(skeleton, 0x4C) && Rd<int>(table, at * 0x18 + 0x14) ? Rd<int>(table, at * 0x18 + 0x10) : -1;
}
inline bool JointName(const BYTE* skeleton, int joint, uint64_t* name) {
    const BYTE* table = Rd<BYTE*>(skeleton, 0x40);
    for (int i = 0, n = Rd<int>(skeleton, 0x4C); table && i < n; ++i)
        if (Rd<int>(table, i * 0x18 + 0x14) && Rd<int>(table, i * 0x18 + 0x10) == joint) return memcpy(name, table + i * 0x18, 16), true;
    return false;
}
inline bool AskPoint(BYTE* e, const uint64_t* name, int* joint, float* offset) {
    alignas(32) BYTE q[0x100] = {};
    BYTE* const kind = g_echo.base + kPointQuestion;
    const int none = -1;
    memcpy(q, &kind, 8), memcpy(q + 0x10, name, 16), memcpy(q + 0x74, &none, 4);
    for (int i = 0; i < 4; ++i) reinterpret_cast<float*>(q + 0x20)[i * 5] = reinterpret_cast<float*>(q + 0x80)[i * 5] = 1.0f;
    Call<void>(kTell, e + 0x2D0, e + 0x2A8, static_cast<BYTE*>(q), 0);
    if (!q[0x70]) return false;
    *joint = Rd<int>(q, 0x74);
    memcpy(offset, q + 0x80, 0x40);
    return true;
}
inline void Times(const float* a, const float* b, float* out) {
    for (int r = 0; r < 4; ++r)
        for (int c = 0; c < 4; ++c) out[r * 4 + c] = a[r * 4] * b[c] + a[r * 4 + 1] * b[4 + c] + a[r * 4 + 2] * b[8 + c] + a[r * 4 + 3] * b[12 + c];
}

inline bool PreparePoints(NearPage& page) {
    const BYTE find[] = {0x40, 0x53, 0x56, 0x41, 0x56, 0x41, 0x57, 0x48, 0x81, 0xEC, 0x38, 0x01, 0x00, 0x00, 0x48, 0x8B};
    const BYTE suit[] = {0x40, 0x55, 0x56, 0x57, 0x41, 0x54, 0x41, 0x56}, joint[] = {0x48, 0x89, 0x5C, 0x24, 0x08, 0x48, 0x89, 0x74}, tell[] = {0x48, 0x89, 0x54, 0x24, 0x10, 0x57, 0x48, 0x83};
    BYTE* base = g_echo.base;
    if (memcmp(base + kFindPoint, find, 16) || memcmp(base + kFindArtPoint, suit, 8) || memcmp(base + kFindJoint, joint, 8) || memcmp(base + kTell, tell, 8)) return false;
    return g_points.find.Prepare(page, base + kFindPoint, reinterpret_cast<const void*>(&FindPointHook), 5);
}
inline bool OpenPoints() { return g_points.find.Enable(); }
inline void ClosePoints() { g_points.find.Disable(); }

}
