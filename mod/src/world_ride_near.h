#pragma once

#include "world_ride_seat.h"

namespace ds2coop {

constexpr uint32_t kMayTouch = 0x2FD9C0, kTouched = 0x11EA10, kFalls = 0xFD47F0, kMayTakeApart = 0x1003BA0, kSetLamps = 0x1F219E0;
constexpr float kRidePushes = 1.5f, kRideTop = 1.0f;
constexpr double kRideApart = 0.3;

struct RideNear {
    bool on = false;
    volatile LONG dead = 0;
    Detour touch, falls, apart, lamps;
    volatile LONG64 through = 0;
    volatile LONG times = 0, frames = 0, stood = 0, kept = 0;
};
inline RideNear g_ride_near;

inline bool RideGoesThrough(const BYTE* sam, const BYTE* v) {
    RideLead& l = g_lead_ride;
    if (!v || l.want != v || !l.shown) return false;
    float pace[3], over = 0;
    AcquireSRWLockShared(&l.lock);
    memcpy(pace, l.pace, 12);
    ReleaseSRWLockShared(&l.lock);
    for (int i = 0; i < 3; ++i) over += static_cast<float>(Rd<double>(sam, 0xE8 + i * 8) - Rd<double>(v, 0xE8 + i * 8)) * Rd<float>(v, 0x118 + i * 4);
    if (over > kRideTop) return false;
    const LONG64 last = g_ride_near.through, now = Clock();
    if (last && SeatSeconds(last, now) < kRideApart) return true;
    if (pace[0] * pace[0] + pace[1] * pace[1] < kRidePushes * kRidePushes) return false;
    InterlockedIncrement(&g_ride_near.times);
    return true;
}
inline bool MayTouchHook(BYTE* who, const BYTE* contact) {
    const bool may = reinterpret_cast<bool (*)(BYTE*, const BYTE*)>(g_ride_near.touch.call_original)(who, contact);
    RideNear& n = g_ride_near;
    if (!may || n.dead || !g_two_pcs || !g_lead_ride.want) return may;
    __try {
        const BYTE* const sam = Rd<const BYTE*>(who - 8, 0);
        if (!sam || sam != g_echo.sam_entity) return may;
        const BYTE* const hit = Call<const BYTE*>(kTouched, contact + 0x18);
        if (!hit || !RideGoesThrough(sam, Rd<const BYTE*>(hit, 0x48))) return may;
        n.through = Clock(), InterlockedIncrement(&n.frames);
        return false;
    } __except (FeatureFault(GetExceptionInformation(), &n.dead, "his vehicle and my Sam")) {
    }
    return may;
}
inline bool FallsHook(BYTE* fall) {
    RideNear& n = g_ride_near;
    if (!n.dead && n.through && Rd<const BYTE*>(fall, 0x30) == g_echo.sam_entity && SeatSeconds(n.through, Clock()) < kRideApart) return InterlockedIncrement(&n.stood), false;
    return reinterpret_cast<bool (*)(BYTE*)>(n.falls.call_original)(fall);
}
inline bool MayTakeApartHook(BYTE** held, BYTE* why) {
    RideNear& n = g_ride_near;
    const BYTE* const inner = held ? *held : nullptr;
    const bool his = !n.dead && g_two_pcs && inner && (Rd<int>(inner - 0x20, 0x498) == kRideKind || RideIsLed(inner - 0x20));
    const bool may = reinterpret_cast<bool (*)(BYTE**, BYTE*)>(n.apart.call_original)(held, why);
    if (!his) return may;
    return *why = 0, InterlockedIncrement(&n.kept), false;
}
inline void SetLampsHook(BYTE* lamps, float dt) {
    const auto way = reinterpret_cast<void (*)(BYTE*, float)>(g_ride_near.lamps.call_original);
    if (g_ride_near.dead || !g_two_pcs || !g_lead_ride.want || lamps - kRideLamps != g_lead_ride.want) return way(lamps, dt);
    const BYTE blink = lamps[0xAC];
    const float bright = Rd<float>(lamps, 0xA0);
    lamps[0xAC] = 0, PutAt<float>(lamps, 0xA0, g_ride_wheel.says.flags & kLampsLit ? 1.0f : 0.0f);
    way(lamps, dt);
    lamps[0xAC] = blink, PutAt<float>(lamps, 0xA0, bright);
}

inline void PrepareRideNear(NearPage& page) {
    static const struct { uint32_t at; BYTE n, bytes[16]; } known[] = {
        {kMayTouch, 16, {0x48, 0x89, 0x5C, 0x24, 0x08, 0x48, 0x89, 0x74, 0x24, 0x10, 0x57, 0x48, 0x83, 0xEC, 0x20, 0x48}},
        {kFalls, 16, {0x40, 0x53, 0x48, 0x81, 0xEC, 0x80, 0x00, 0x00, 0x00, 0xC5, 0xF8, 0x29, 0x74, 0x24, 0x70, 0x48}},
        {kMayTakeApart, 16, {0x40, 0x53, 0x57, 0x41, 0x57, 0x48, 0x83, 0xEC, 0x30, 0x48, 0x8B, 0x01, 0x4C, 0x8B, 0xF9, 0x48}},
        {kSetLamps, 16, {0xC5, 0xFA, 0x11, 0x4C, 0x24, 0x10, 0x53, 0x48, 0x83, 0xEC, 0x60, 0x0F, 0xB6, 0x91, 0xA8, 0x00}},
    };
    bool same = g_lead_ride.on;
    for (const auto& k : known) same = same && !memcmp(g_echo.base + k.at, k.bytes, k.n);
    RideNear& n = g_ride_near;
    n.on = same && n.touch.Prepare(page, g_echo.base + kMayTouch, reinterpret_cast<const void*>(&MayTouchHook), 5) && n.falls.Prepare(page, g_echo.base + kFalls, reinterpret_cast<const void*>(&FallsHook), 9) &&
           n.apart.Prepare(page, g_echo.base + kMayTakeApart, reinterpret_cast<const void*>(&MayTakeApartHook), 5) && n.lamps.Prepare(page, g_echo.base + kSetLamps, reinterpret_cast<const void*>(&SetLampsHook), 6);
}
inline void OpenRideNear() {
    RideNear& n = g_ride_near;
    if (n.on) n.on = g_lead_ride.on && n.touch.Enable() && n.falls.Enable() && n.apart.Enable() && n.lamps.Enable();
}
inline void LogRideNear() {
    const RideNear& n = g_ride_near;
    if (!g_log_now || !g_two_pcs) return;
    g_log_now("his vehicle and my Sam: %s | went through him %ld times, %ld contacts, kept on his feet %ld times | dismantling refused %ld times | his headlights %s", !n.on ? "OFF (the game's code differs)" : n.dead ? "OFF AFTER A FAULT" : "on",
              n.times, n.frames, n.stood, n.kept, g_ride_wheel.says.flags & kLampsLit ? "on" : "off");
}

}
