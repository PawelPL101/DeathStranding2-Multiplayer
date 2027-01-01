#pragma once

namespace ds2coop {

constexpr uint32_t kDrawSide = 0x70, kDrawScale = 0x28;
constexpr double kLooksLike = 25;

struct FarSeen {
    volatile LONG dead = 0;
    float scale = 1, least = 1;
    LONG odd = 0;
#ifdef DS2COOP_HIDDEN
    volatile float force = 0;
    bool most_told = false;
#endif
};
inline FarSeen g_far;

inline void DrawScale(BYTE* entity, float scale) {
    BYTE* const side = entity ? Rd<BYTE*>(entity, kDrawSide) : nullptr;
    if (!side) return;
    const float now = Rd<float>(side, kDrawScale);
    if (!(now >= 0.01f && now <= 100)) return void(++g_far.odd);
    if (now != scale) memcpy(side + kDrawScale, &scale, 4);
}
inline void FarSeenStep(const BYTE* sam) {
    if (!sam || !g_body.entity || g_body.leaving) return;
    double sum = 0;
    for (int i = 0; i < 3; ++i) {
        const double d = reinterpret_cast<const double*>(g_body.spot)[i] - Rd<double>(sam, 0xE8 + 8 * i);
        sum += d * d;
    }
    if (!(sum < 1e10)) return;
    float scale = static_cast<float>(kLooksLike / max(kLooksLike, min(1500.0, sqrt(sum))));
#ifdef DS2COOP_HIDDEN
    if (!g_far.most_told) g_far.most_told = true, Event("far away: force at %p, body %p", static_cast<void*>(const_cast<float*>(&g_far.force)), static_cast<void*>(g_body.entity));
    if (g_far.force > 0) scale = g_far.force;
#endif
    g_far.scale = scale, g_far.least = min(g_far.least, scale);
    DrawScale(g_body.entity, scale), DrawScale(g_body.boots.weak.target ? g_body.boots.entity : nullptr, scale);
    for (Piece& p : g_items.piece)
        if (p.entity && p.weak.target) DrawScale(p.entity, scale);
}
inline void LogFarSeen() {
    if (g_log_now) g_log_now("far away: counts as %.2f of the way (least %.2f), not understood %ld%s", g_far.scale, g_far.least, g_far.odd, g_far.dead ? " | OFF AFTER A FAULT" : "");
}

}
