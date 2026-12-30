#pragma once

namespace ds2coop {

inline void LogFarSight();
constexpr uint32_t kBulletHits = 0x1FBAA70;
constexpr uint32_t kBulletTrail = 0x1FB8040;

constexpr uint32_t kBeams[2] = {0x1FF53E0, 0x2006130};
constexpr int kFastAttack = 18;

struct Hits {
    Detour bullet, trail, beam[2];
    volatile LONG trails = 0, dead = 0;
    bool on = false;
};
inline Hits g_hits_of;

inline bool SamFired(const BYTE* bullet) {
    BYTE* who = Rd<BYTE*>(bullet, 8);
    const int whose = who && g_echo.sam_entity ? WhoseSound(who - 0x20) : -1;
    return whose == 0 || whose == 1;
}
inline bool MineSafely(const BYTE* bullet) {
    __try {
        return bullet && Listening() && !g_hits_of.dead && SamFired(bullet);
    } __except (FeatureFault(GetExceptionInformation(), &g_hits_of.dead, "bullets")) {
        return false;
    }
}
constexpr uint32_t kBulletRing = 0x1FB6EF0;
inline bool RingOfMyBullet(const void* from, const double* at) {
    return g_hits_of.on && from == g_echo.base + kBulletRing && at && MineSafely(reinterpret_cast<const BYTE*>(at) - 0x170);
}
inline bool AtMyRide(const float* at) {
    const BYTE* ride = g_items.my_ride;
    if (!ride) return false;
    const float *turn = reinterpret_cast<const float*>(ride + 0xE8 + 24), *least = reinterpret_cast<const float*>(ride + 0x170), *most = reinterpret_cast<const float*>(ride + 0x180);
    double d[3];
    for (int i = 0; i < 3; ++i) d[i] = at[i] - Rd<double>(ride + 0xE8, i * 8);
    for (int i = 0; i < 3; ++i) {
        const double v = d[0] * turn[i * 3] + d[1] * turn[i * 3 + 1] + d[2] * turn[i * 3 + 2];
        if (!(v > least[i] - 1.0 && v < most[i] + 1.0)) return false;
    }
    return true;
}
inline void HurtBullet(BYTE* bullet);
inline void BulletHitsHook(BYTE* bullet) {
    HurtBullet(bullet);
    const bool was = t_bullet;
    t_bullet = MineSafely(bullet);
    reinterpret_cast<void (*)(BYTE*)>(g_hits_of.bullet.call_original)(bullet);
    t_bullet = was;
}
inline BYTE* VolleyLineOf(BYTE* bullet);
inline void VolleyLineMade(BYTE* bullet, const BYTE* had);
inline void BulletTrailHook(BYTE* bullet, uint8_t kind, uint8_t second) {
    const bool mine = MineSafely(bullet);
    void *line = nullptr, *other = nullptr;
    const BYTE* const had = mine ? nullptr : VolleyLineOf(bullet);
    if (mine) line = Rd<void*>(bullet, 0x220), other = Rd<void*>(bullet, 0x228);
    reinterpret_cast<void (*)(BYTE*, uint8_t, uint8_t)>(g_hits_of.trail.call_original)(bullet, kind, second);
    if (!mine) VolleyLineMade(bullet, had);
    if (mine && !g_fx.dead) __try {
            BYTE *now = Rd<BYTE*>(bullet, 0x220), *now2 = Rd<BYTE*>(bullet, 0x228);
            if (now && now != line) KeepFx(now, 240, now + 0x20, true), InterlockedIncrement(&g_hits_of.trails);
            if (now2 && now2 != other) KeepFx(now2, 20, now2 + 0x20), InterlockedIncrement(&g_hits_of.trails);
        } __except (FeatureFault(GetExceptionInformation(), &g_fx.dead, "move effects")) {
        }
}
inline bool SamStrikes() { return g_ears.state == kFastAttack; }
inline bool SamClimbs() {
    const int s = g_ears.state;
    return s == 10 || s == 13 || s == 21 || s == 22;
}
template <int N>
inline void BeamHook(BYTE* part, void* hit) {
    const bool was = t_mine;
    __try {
        BYTE* const weapon = part && Listening() && !g_hits_of.dead ? Rd<BYTE*>(part, 0x48) : nullptr;
        const int who = weapon ? WhoseSound(weapon) : -1;
        t_mine = who == 0 || who == 1;
    } __except (FeatureFault(GetExceptionInformation(), &g_hits_of.dead, "bullets")) {
        t_mine = was;
    }
    reinterpret_cast<void (*)(BYTE*, void*)>(g_hits_of.beam[N].call_original)(part, hit);
    t_mine = was;
}
inline bool PrepareShots(NearPage& page);
inline bool OpenShots();
inline void CloseShots();
inline void LogShots();
inline bool PrepareStrikes(NearPage& page);
inline bool OpenStrikes();
inline void CloseStrikes();
inline void LogStrikes();
inline void LogHits() {
    LogShots();
    LogThrown();
    LogStrikes();
    LogMounted();
    LogLadders();
    LogUnheld();
    LogProps();
    LogFarSight();
    LogGear();
    LogLines();
    if (g_log_now) g_log_now("bullets%s: hits noted %ld (%ld of them shown by nothing in my own game: too far from my camera, or ground that has no effect), trails %ld | wheels: noted %ld | blows: noted %ld | tire marks%s: mine noted %ld, his drawn %d", !g_hits_of.on ? " OFF (BYTES DIFFER)" : g_hits_of.dead ? " OFF AFTER A FAULT" : "", g_steps.shots, g_steps.far_shots, g_hits_of.trails, g_steps.wheels, g_steps.blows,
                              g_marks.dead ? " OFF AFTER A FAULT" : "", g_marks.noted, g_marks.drawn);
}
inline bool PrepareHits(NearPage& page) {
    BYTE* b = g_echo.base;
    if (!PrepareThrown(page) || !PrepareShots(page) || !PrepareStrikes(page)) return false;
    PrepareLadders();
    if (!PrepareMounted(page)) return false;
    const BYTE hits[] = {0x48, 0x8B, 0xC4, 0x57, 0x48, 0x81, 0xEC, 0xD0, 0x00, 0x00, 0x00, 0x80, 0xB9, 0x9C, 0x01, 0x00};
    const BYTE trail[] = {0x40, 0x53, 0x56, 0x57, 0x48, 0x81, 0xEC, 0x80, 0x01, 0x00, 0x00, 0x48, 0x8B, 0x05};
    const BYTE beam[] = {0x48, 0x89, 0x5C, 0x24, 0x08, 0x57, 0x48, 0x81, 0xEC, 0x70, 0x01, 0x00, 0x00, 0x48, 0x8B, 0xFA};
    const BYTE marks[] = {0x40, 0x53, 0x55, 0x56, 0x57, 0x41, 0x54, 0x41, 0x55, 0x41, 0x56, 0x48, 0x81, 0xEC, 0xD0, 0x00};
    const BYTE ring[] = {0x48, 0x81, 0xC2, 0x70, 0x01, 0x00, 0x00};
    if (memcmp(b + 0x1FB6EC3, ring, sizeof(ring)) || b[kBulletRing - 5] != 0xE8 || kBulletRing + Rd<int32_t>(b, kBulletRing - 4) != kRipple) return true;
    if (memcmp(b + kFeedMarks, marks, sizeof(marks))) return true;
    if (memcmp(b + kBeams[0], beam, sizeof(beam)) || memcmp(b + kBeams[1], beam, sizeof(beam))) return true;
    if (memcmp(b + kBulletHits, hits, sizeof(hits)) || memcmp(b + kBulletTrail, trail, sizeof(trail))) return true;
    g_hits_of.on = g_hits_of.bullet.Prepare(page, b + kBulletHits, reinterpret_cast<const void*>(&BulletHitsHook), 11) &&
                   g_hits_of.trail.Prepare(page, b + kBulletTrail, reinterpret_cast<const void*>(&BulletTrailHook), 11) &&
                   g_hits_of.beam[0].Prepare(page, b + kBeams[0], reinterpret_cast<const void*>(&BeamHook<0>), 5) &&
                   g_hits_of.beam[1].Prepare(page, b + kBeams[1], reinterpret_cast<const void*>(&BeamHook<1>), 5) &&
                   g_marks.feed.Prepare(page, b + kFeedMarks, reinterpret_cast<const void*>(&FeedMarksHook), 5);
    return g_hits_of.on;
}
inline bool OpenHits() { return OpenThrown() && OpenMounted() && OpenShots() && OpenStrikes() && (!g_hits_of.on || (g_hits_of.bullet.Enable() && g_hits_of.trail.Enable() && g_hits_of.beam[0].Enable() && g_hits_of.beam[1].Enable() && g_marks.feed.Enable())); }
inline void CloseHits() {
    CloseStrikes();
    CloseShots();
    CloseMounted();
    CloseThrown();
    if (g_hits_of.on) g_marks.feed.Disable(), g_hits_of.beam[1].Disable(), g_hits_of.beam[0].Disable(), g_hits_of.trail.Disable(), g_hits_of.bullet.Disable();
}

}
