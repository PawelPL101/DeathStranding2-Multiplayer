#pragma once

namespace ds2coop {

constexpr uint32_t kLaunch = 0x1FF17D0;
constexpr uint32_t kThrownVtable = 0x33C8728;
constexpr uint32_t kBolaVtable = 0x33C8C10, kBolaStarts = 0x1FDC780;
constexpr uint32_t kCatcherVtable = 0x33C8920;
constexpr uint32_t kPlainModelVtable = 0x312ED08, kPlainModelResource = 0x312E8D8;
constexpr int kThrown = 24, kSpots = 16;
constexpr int kLainSeconds = 30, kThrownSeconds = 300;
constexpr double kThrownFar = 400;
struct ThrownNote {
    WeakPtr weak;
    volatile LONG state;
};
struct Flying {
    BYTE* volatile entity;
    float at[3];
    LONG64 seen;
};
struct ThrownSpot {
    float at[3];
    volatile LONG64 when;
};
struct Thrown {
    Detour launch, bola;
    ThrownNote note[kThrown] = {};
    Flying flying[kThrown] = {};
    ThrownSpot spot[kSpots] = {};
    bool on = false;
    volatile LONG noted = 0, full = 0, dead = 0, others = 0, enemies = 0, next_spot = 0;
    volatile LONG unflown = 0;
};
inline Thrown g_thrown;

inline bool IsThrown(const BYTE* e) { return e && (Rd<const BYTE*>(e, 0) == g_echo.base + kThrownVtable || Rd<const BYTE*>(e, 0) == g_echo.base + kBolaVtable); }
inline BYTE* MyRide();
inline bool OtherOwns(uint64_t id);
inline bool ThrownForBoth(const BYTE* who) {
    const uint64_t id = who ? Rd<uint64_t>(who, 0x320) : 0;
    return id >> 56 == 1 && !OtherOwns(id);
}
inline void NoteThrown(BYTE* made, bool mine) {
    if (!mine) return void(InterlockedIncrement(&g_thrown.others));
    for (ThrownNote& n : g_thrown.note) {
        if (n.state || InterlockedCompareExchange(&n.state, 1, 0)) continue;
        SetWeak(&n.weak, made);
        InterlockedExchange(&n.state, 2);
        return void(InterlockedIncrement(&g_thrown.noted));
    }
    InterlockedIncrement(&g_thrown.full);
}
inline BYTE* LaunchHook(const BYTE* how) {
    BYTE* const made = reinterpret_cast<BYTE* (*)(const BYTE*)>(g_thrown.launch.call_original)(how);
    if (!made || g_echo.off || g_thrown.dead || !g_echo.sam_entity) return made;
    __try {
        BYTE* const who = Rd<BYTE*>(how, 0x20);
        const bool enemy = who && ThrownForBoth(who);
        if (enemy) InterlockedIncrement(&g_thrown.enemies);
        NoteThrown(made, enemy || (who && (who == g_echo.sam_entity || who == MyRide())));
    } __except (FeatureFault(GetExceptionInformation(), &g_thrown.dead, "thrown things")) {
    }
    return made;
}
inline void BolaHook(BYTE* rope, void* message) {
    reinterpret_cast<void (*)(BYTE*, void*)>(g_thrown.bola.call_original)(rope, message);
    if (!rope || g_echo.off || g_thrown.dead || !g_echo.sam_entity) return;
    __try {
        const uint64_t who = Rd<uint64_t>(rope, 0x3F0);
        const BYTE* const ride = MyRide();
        NoteThrown(rope, who && (who == Rd<uint64_t>(g_echo.sam_entity, 0x320) || (ride && who == Rd<uint64_t>(ride, 0x320))));
    } __except (FeatureFault(GetExceptionInformation(), &g_thrown.dead, "thrown things")) {
    }
}
inline void Fly(BYTE* e, LONG64 now) {
    Flying* open = nullptr;
    for (Flying& f : g_thrown.flying) {
        if (f.entity == e) {
            open = &f;
            break;
        }
        if (!f.entity && !open) open = &f;
    }
    if (!open) return void(InterlockedIncrement(&g_thrown.unflown));
    for (int i = 0; i < 3; ++i) open->at[i] = static_cast<float>(Rd<double>(e, 0xE8 + i * 8));
    open->seen = now, open->entity = e;
}
inline float Apart2(const float* a, const float* b) {
    float d = 0;
    for (int i = 0; i < 3; ++i) d += (a[i] - b[i]) * (a[i] - b[i]);
    return d;
}
inline void NoteSpot(const float* at) {
    ThrownSpot* s = nullptr;
    for (ThrownSpot& old : g_thrown.spot)
        if (old.when && Apart2(old.at, at) < 4) s = &old;
    if (!s) s = &g_thrown.spot[static_cast<ULONG>(InterlockedIncrement(&g_thrown.next_spot)) % kSpots];
    InterlockedExchange64(&s->when, 0);
    memcpy(s->at, at, sizeof(s->at));
    InterlockedExchange64(&s->when, Clock());
}
inline void EndFlights(LONG64 now) {
    for (Flying& f : g_thrown.flying)
        if (f.entity && f.seen != now) NoteSpot(f.at), f.entity = nullptr;
}
inline bool IsMyThrown(const BYTE* e) {
    for (const Flying& f : g_thrown.flying)
        if (e && f.entity == e) return true;
    return false;
}
inline bool AtMyThrown(const float* at, float reach) {
    for (const Flying& f : g_thrown.flying)
        if (f.entity && Apart2(at, f.at) < reach * reach) return true;
    const LONG64 now = Clock();
    for (const ThrownSpot& s : g_thrown.spot) {
        const LONG64 when = s.when;
        float was[3];
        memcpy(was, s.at, sizeof(was));
        if (when && s.when == when && now - when <= 2 * g_echo.freq && Apart2(at, was) < reach * reach) return true;
    }
    return false;
}
inline bool LainTooLong(const BYTE* e, LONG64 age) {
    if (age <= kLainSeconds * g_echo.freq) return false;
    return !(Rd<const BYTE*>(e, 0) == g_echo.base + kThrownVtable && Rd<float>(e, 0x440) > 0 && age <= kThrownSeconds * g_echo.freq);
}
inline void ForgetThrown() {
    for (Flying& f : g_thrown.flying) f.entity = nullptr;
    for (ThrownSpot& s : g_thrown.spot) InterlockedExchange64(&s.when, 0);
    for (ThrownNote& n : g_thrown.note)
        if (n.state == 2) SetWeak(&n.weak, nullptr), InterlockedExchange(&n.state, 0);
}
inline void LogThrown() {
    if (g_log_now) g_log_now("thrown%s: by me and my enemies %ld, by enemies %ld, by others %ld, no room %ld", !g_thrown.on ? " OFF (BYTES DIFFER)" : g_thrown.dead ? " OFF AFTER A FAULT" : "", g_thrown.noted, g_thrown.enemies, g_thrown.others, g_thrown.full);
}
inline bool PrepareThrown(NearPage& page) {
    const BYTE launch[] = {0x40, 0x56, 0x48, 0x83, 0xEC, 0x60, 0x48, 0x8B, 0x15}, keeps[] = {0x48, 0x8B, 0x46, 0x20, 0x48, 0x85, 0xC0};
    const BYTE rope[] = {0x48, 0x8B, 0xC4, 0x48, 0x89, 0x58, 0x10, 0x48, 0x89, 0x70, 0x20, 0x57, 0x41, 0x54, 0x41, 0x55}, shooter[] = {0x48, 0x89, 0x87, 0xF0, 0x03, 0x00, 0x00};
    if (memcmp(g_echo.base + kBolaStarts, rope, sizeof(rope)) || memcmp(g_echo.base + 0x2007681, shooter, sizeof(shooter))) return true;
    if (memcmp(g_echo.base + kLaunch, launch, sizeof(launch)) || memcmp(g_echo.base + 0x1FF1925, keeps, sizeof(keeps))) return true;
    g_thrown.on = g_thrown.launch.Prepare(page, g_echo.base + kLaunch, reinterpret_cast<const void*>(&LaunchHook), 6) &&
                   g_thrown.bola.Prepare(page, g_echo.base + kBolaStarts, reinterpret_cast<const void*>(&BolaHook), 7);
    return g_thrown.on;
}
inline bool OpenThrown() { return !g_thrown.on || (g_thrown.launch.Enable() && g_thrown.bola.Enable()); }
inline void CloseThrown() {
    if (g_thrown.on) g_thrown.bola.Disable(), g_thrown.launch.Disable();
}

}
