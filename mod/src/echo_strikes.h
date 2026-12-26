#pragma once

namespace ds2coop {

constexpr uint32_t kThrownTouches[3] = {0x202F4E0, 0x1FD3C10, 0x1FCE040}, kTouchStarted[3] = {0x202F83B, 0x1FD3F99, 0x1FCE2BC};
constexpr uint32_t kWeaponHits[2] = {0x2027370, 0x201C5C0}, kHitStarted[2] = {0x202747B, 0x201C6E1};
constexpr uint32_t kBlastDust = 0x97A1C0, kDustStarted[3] = {0x97A79F, 0x97A9B3, 0x97AD23};
constexpr uint32_t kThrownRing = 0xAC6F55;
constexpr float kStrikeReach = 6;
constexpr char kStrikesName[] = "what my thrown things and my weapon hit";
struct Strikes {
    Detour touch[3], weapon[2], blast;
    bool on = false;
    volatile LONG dead = 0;
    volatile LONG ran[6] = {};
};
inline Strikes g_strikes;

inline bool StrikesOn() { return g_strikes.on && !g_strikes.dead && !g_echo.off && !g_steps.rec_dead && g_echo.sam_entity; }
inline bool IThrew(const BYTE* thing) {
    if (!thing) return false;
    if (IsMyThrown(thing)) return true;
    if (Rd<const BYTE*>(thing, 0) != g_echo.base + kThrownVtable) return false;
    const BYTE* const held = Rd<const BYTE*>(thing, 0x358);
    const BYTE* const who = held ? held - 0x20 : nullptr;
    return who && (who == g_echo.sam_entity || who == MyRide());
}
inline void PlaceOf(const BYTE* e, float* at) {
    for (int i = 0; i < 3; ++i) at[i] = static_cast<float>(Rd<double>(e, 0xE8 + i * 8));
}
inline BYTE Strike(BYTE kind, bool mine) { return mine ? kind : static_cast<BYTE>(kind | kStrikeNotMine); }
inline BYTE WhoseTouch(const BYTE* part) {
    BYTE whose = 0;
    if (StrikesOn())
        Guarded(&g_strikes.dead, kStrikesName, [&] {
            const BYTE* const thing = part ? Rd<const BYTE*>(part, 0x50) : nullptr;
            const bool mine = IThrew(thing);
            float at[3];
            if (mine) PlaceOf(thing, at), NoteSpot(at);
            whose = Strike(kStrikeThrown, mine);
        });
    return whose;
}
inline BYTE WhoseHit(const BYTE* x, bool two) {
    BYTE whose = 0;
    if (StrikesOn())
        Guarded(&g_strikes.dead, kStrikesName, [&] {
            const BYTE* const part = two ? (x ? Rd<const BYTE*>(x, 0x60) : nullptr) : x;
            BYTE* const weapon = part ? Rd<BYTE*>(part, 0x50) : nullptr;
            const int who = weapon ? WhoseSound(weapon) : -1;
            whose = Strike(kStrikeWeapon, who == 0 || who == 1);
        });
    return whose;
}
inline BYTE WhoseBlast(const BYTE* blast) {
    BYTE whose = 0;
    if (StrikesOn())
        Guarded(&g_strikes.dead, kStrikesName, [&] {
            float at[3];
            if (blast) PlaceOf(blast, at);
            whose = Strike(kStrikeBlast, blast && AtMyThrown(at, kStrikeReach));
        });
    return whose;
}
template <int N>
inline uint64_t ThrownTouchesHook(BYTE* part, void* b, void* c, void* d) {
    InterlockedIncrement(&g_strikes.ran[N]);
    const BYTE was = t_strike, now = WhoseTouch(part);
    if (now) t_strike = now;
    const uint64_t r = reinterpret_cast<uint64_t (*)(BYTE*, void*, void*, void*)>(g_strikes.touch[N].call_original)(part, b, c, d);
    t_strike = was;
    return r;
}
template <int N>
inline uint64_t WeaponHitsHook(BYTE* x, void* b, void* c, void* d) {
    InterlockedIncrement(&g_strikes.ran[3 + N]);
    const BYTE was = t_strike, now = WhoseHit(x, N == 1);
    if (now) t_strike = now;
    const uint64_t r = reinterpret_cast<uint64_t (*)(BYTE*, void*, void*, void*)>(g_strikes.weapon[N].call_original)(x, b, c, d);
    t_strike = was;
    return r;
}
inline uint64_t BlastDustHook(BYTE* blast, void* b, void* c, void* d) {
    InterlockedIncrement(&g_strikes.ran[5]);
    const BYTE was = t_strike, now = WhoseBlast(blast);
    if (now) t_strike = now;
    const uint64_t r = reinterpret_cast<uint64_t (*)(BYTE*, void*, void*, void*)>(g_strikes.blast.call_original)(blast, b, c, d);
    t_strike = was;
    return r;
}
inline bool RingOfMyThrown(const void* from, const double* at) {
    if (!StrikesOn() || from != g_echo.base + kThrownRing || !at) return false;
    const float here[3] = {static_cast<float>(at[0]), static_cast<float>(at[1]), static_cast<float>(at[2])};
    if (!AtMyThrown(here, kStrikeReach)) return false;
    InterlockedIncrement(&g_steps.thrown_rings);
    return true;
}
inline void LogStrikes() {
    const Steps& s = g_steps;
    if (g_log_now)
        g_log_now("strikes%s: told for him: %ld touches of my thrown things, %ld hits of my weapon, %ld puffs of my blasts (%ld of all these shown by nothing in my own game), %ld rings on water | "
                  "left alone as not mine: %ld touches, %ld hits, %ld puffs | of my thrown things %ld times one more than the %d that are followed",
                  !g_strikes.on ? " OFF (BYTES DIFFER)" : g_strikes.dead ? " OFF AFTER A FAULT" : "", s.strikes[kStrikeThrown], s.strikes[kStrikeWeapon], s.strikes[kStrikeBlast], s.far_strikes,
                  s.thrown_rings, s.not_my_strikes[kStrikeThrown], s.not_my_strikes[kStrikeWeapon], s.not_my_strikes[kStrikeBlast], g_thrown.unflown, kThrown);
    const Strikes& k = g_strikes;
    if (g_log_now)
        g_log_now("strikes 2: ran by the game: touch of a thrown thing %ld, of a boomerang or thrown Dollman %ld, of a catapult shell %ld, kept hits of a melee weapon %ld, of a double weapon %ld, "
                  "dust of a blast of the engine's own kind %ld (the blast of a thrown thing is none of these: its picture is a part added to the thing)",
                  k.ran[0], k.ran[1], k.ran[2], k.ran[3], k.ran[4], k.ran[5]);
}
inline bool PrepareStrikes(NearPage& page) {
    BYTE* b = g_echo.base;
    const BYTE touch[] = {0x48, 0x8B, 0xC4, 0x48, 0x89, 0x58, 0x08, 0x48, 0x89, 0x70, 0x18, 0x57, 0x48, 0x81, 0xEC, 0x90};
    const BYTE shell[] = {0x48, 0x81, 0xEC, 0x38, 0x02, 0x00, 0x00, 0x4C, 0x8B, 0x49, 0x50, 0x4D, 0x8B, 0xD0, 0x45, 0x33};
    const BYTE hits[] = {0x48, 0x89, 0x5C, 0x24, 0x18, 0x48, 0x89, 0x6C, 0x24, 0x20, 0x56, 0x57, 0x41, 0x54, 0x48, 0x83};
    const BYTE dust[] = {0x4C, 0x8B, 0xDC, 0x53, 0x48, 0x81, 0xEC, 0xB0, 0x00, 0x00, 0x00, 0x80, 0xB9, 0x21, 0x07, 0x00};
    const BYTE thing[] = {0x48, 0x8B, 0x4B, 0x50};
    const BYTE thrower[] = {0x48, 0x8D, 0x9F, 0x58, 0x03, 0x00, 0x00};
    const BYTE kept[] = {0x48, 0x89, 0x2B};
    const BYTE weapon[] = {0x48, 0x8B, 0x41, 0x50};
    const BYTE two[] = {0x48, 0x8B, 0x41, 0x60}, of_two[] = {0x48, 0x8B, 0x50, 0x50};
    const BYTE place[] = {0x48, 0x8D, 0x91, 0xE8, 0x00, 0x00, 0x00};
    auto starts = [&](uint32_t back, uint32_t what) { return b[back - 5] == 0xE8 && static_cast<uint32_t>(back + Rd<int32_t>(b, back - 4)) == what; };
    for (uint32_t back : kTouchStarted)
        if (!starts(back, kStartImpact)) return true;
    for (uint32_t back : kHitStarted)
        if (!starts(back, kStartImpact)) return true;
    for (uint32_t back : kDustStarted)
        if (!starts(back, kStartImpact)) return true;
    if (!starts(kThrownRing, kRipple)) return true;
    if (memcmp(b + kThrownTouches[0], touch, sizeof(touch)) || memcmp(b + kThrownTouches[1], touch, sizeof(touch)) || memcmp(b + kThrownTouches[2], shell, sizeof(shell))) return true;
    if (memcmp(b + 0x202F6E7, thing, sizeof(thing)) || memcmp(b + 0x1FD3E45, thing, sizeof(thing)) || memcmp(b + 0x1FF18F6, thrower, sizeof(thrower)) || memcmp(b + 0x1FF1944, kept, sizeof(kept))) return true;
    if (memcmp(b + kWeaponHits[0], hits, sizeof(hits)) || memcmp(b + kWeaponHits[1], hits, sizeof(hits)) || memcmp(b + 0x202738C, weapon, sizeof(weapon))) return true;
    if (memcmp(b + 0x201C5D2, two, sizeof(two)) || memcmp(b + 0x201C5E9, of_two, sizeof(of_two))) return true;
    if (memcmp(b + kBlastDust, dust, sizeof(dust)) || memcmp(b + 0x97A378, place, sizeof(place))) return true;
    g_strikes.on = g_strikes.touch[0].Prepare(page, b + kThrownTouches[0], reinterpret_cast<const void*>(&ThrownTouchesHook<0>), 11) &&
                    g_strikes.touch[1].Prepare(page, b + kThrownTouches[1], reinterpret_cast<const void*>(&ThrownTouchesHook<1>), 11) &&
                    g_strikes.touch[2].Prepare(page, b + kThrownTouches[2], reinterpret_cast<const void*>(&ThrownTouchesHook<2>), 7) &&
                    g_strikes.weapon[0].Prepare(page, b + kWeaponHits[0], reinterpret_cast<const void*>(&WeaponHitsHook<0>), 5) &&
                    g_strikes.weapon[1].Prepare(page, b + kWeaponHits[1], reinterpret_cast<const void*>(&WeaponHitsHook<1>), 5) &&
                    g_strikes.blast.Prepare(page, b + kBlastDust, reinterpret_cast<const void*>(&BlastDustHook), 11);
    return g_strikes.on;
}
inline bool OpenStrikes() {
    if (!g_strikes.on) return true;
    for (Detour& d : g_strikes.touch)
        if (!d.Enable()) return false;
    return g_strikes.weapon[0].Enable() && g_strikes.weapon[1].Enable() && g_strikes.blast.Enable();
}
inline void CloseStrikes() {
    if (!g_strikes.on) return;
    g_strikes.blast.Disable(), g_strikes.weapon[1].Disable(), g_strikes.weapon[0].Disable();
    for (Detour& d : g_strikes.touch) d.Disable();
}

}
