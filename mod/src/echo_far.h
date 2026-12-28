#pragma once

namespace ds2coop {

constexpr uint32_t kTypeSeenFrom = 0x41FE0B0;
constexpr uint32_t kSetSeen = 0x44ED10, kSeenNow = 0x2ED9B0;
constexpr uint32_t kSeenVtable = 0x31376E0, kSeenRecipeVtable = 0x3138120;
constexpr int kSeenBytes = 0x28;
constexpr float kSeenScale = 0.1f;

#pragma warning(push)
#pragma warning(disable : 4324)
struct FarSight {
    alignas(16) BYTE recipe[kSeenBytes + 8] = {};
    bool ready = false;
    float sams = 0;
    LONG64 looked = 0;
    int given = 0, lacking = 0, bare = 0;
    volatile LONG dead = 0;
};
#pragma warning(pop)
inline FarSight g_far_sight;

inline void SeenFromFar(BYTE* e) {
    if (!e || FindComponent(e, kTypeSeenFrom)) return;
    Call<void>(kAddPart, e, static_cast<BYTE*>(g_far_sight.recipe));
    BYTE* const part = static_cast<BYTE*>(FindComponent(e, kTypeSeenFrom));
    if (!part) return void(++g_far_sight.lacking);
    ++g_far_sight.given;
    if (!Rd<void*>(part, 0x40)) return void(++g_far_sight.bare);
    const struct { const BYTE* what; uint64_t of; } order = {g_echo.base + kSeenNow, 0};
    Call<void>(kSetSeen, part, &order, &kSeenScale);
}
inline void PlayFarSight(BYTE* sam) {
    FarSight& f = g_far_sight;
    const LONG64 now = Clock();
    if (f.lacking > 20 || (f.looked && now - f.looked < g_echo.freq / 2)) return;
    f.looked = now;
    if (!f.ready) {
        const BYTE* const part = static_cast<const BYTE*>(FindComponent(sam, kTypeSeenFrom));
        const BYTE* const from = part && Rd<const BYTE*>(part, 0) == g_echo.base + kSeenVtable ? Rd<const BYTE*>(part, 0x30) : nullptr;
        if (!from || Rd<const BYTE*>(from, 0) != g_echo.base + kSeenRecipeVtable) return;
        f.sams = Rd<float>(from, 0x20);
        if (!(f.sams > 0 && f.sams < 1000)) return;
        memcpy(f.recipe, from, kSeenBytes);
        const int many = (Rd<int>(from, 8) & ~kUserBits) | kManyUsers;
        memcpy(f.recipe + 8, &many, 4), memcpy(f.recipe + 0x20, &kSeenScale, 4), f.ready = true;
        Event("far sight: Sam's own scale is %g, he gets %g", f.sams, kSeenScale);
    }
    SeenFromFar(static_cast<BYTE*>(g_body.entity));
    if (GearAlive(g_body.boots)) SeenFromFar(static_cast<BYTE*>(g_body.boots.entity));
    for (const Piece& q : g_items.piece)
        if (q.used && !q.failed && q.entity && q.weak.target == q.entity + 0x20) SeenFromFar(q.entity);
}
inline void LogFarSight() {
    const FarSight& f = g_far_sight;
    if (g_log_now && g_two_pcs) g_log_now("far sight: %s | Sam's own scale %g, his %g | given to %d of his models, did not take %d, without a place for drawing then %d", f.dead ? "OFF AFTER A FAULT" : f.ready ? "on" : "Sam's own part not seen yet", f.sams, kSeenScale, f.given, f.lacking, f.bare);
}

}
