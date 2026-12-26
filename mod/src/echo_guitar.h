#pragma once

#include <intrin.h>

namespace ds2coop {

constexpr uint32_t kSwitchSlot = 0x84D4720;
struct GuitarAsk { uint32_t name, back; };
constexpr GuitarAsk kGuitarAsks[3] = {{0x8111816, 0x1D41B87}, {0x8111838, 0x1D41BF1}, {0x8111853, 0x1D41C53}};

inline uint8_t GuitarAnswer(const BYTE* back, uint8_t is) {
    Guitar& g = g_guitar;
    for (int i = 0; i < 3; ++i) {
        if (back != g.dll + kGuitarAsks[i].back) continue;
        InterlockedIncrement(&g.asked);
        const LONG bit = 1 << i;
        is ? InterlockedOr(&g.mine, bit) : InterlockedAnd(&g.mine, ~bit);
        const bool his = (g.his & bit) && Clock() - g.his_at < g_echo.freq / 2;
        if (is || !his) return is;
        InterlockedIncrement(&g.for_him);
        return 1;
    }
    return is;
}
inline uint8_t SwitchHook(const char* name, void* b, void* c, void* d) {
    const void* const back = _ReturnAddress();
    return GuitarAnswer(static_cast<const BYTE*>(back), reinterpret_cast<uint8_t (*)(const char*, void*, void*, void*)>(g_guitar.original)(name, b, c, d));
}
inline bool OpenGuitar(BYTE* d) {
    Guitar& g = g_guitar;
    static const char* const names[3] = {"DSSdPlayerWeaponGuitarStanceState", "DSSdPlayerWeaponGuitarFire", "DSSdPlayerWeaponGuitarCharge"};
    for (int i = 0; i < 3; ++i) {
        const GuitarAsk& a = kGuitarAsks[i];
        const BYTE* const call = d + a.back - 6;
        if (memcmp(d + a.name, names[i], strlen(names[i]) + 1) || call[-7] != 0x48 || call[-6] != 0x8D || call[-5] != 0x0D || call + Rd<int32_t>(call - 4, 0) != d + a.name ||
            call[0] != 0xFF || call[1] != 0x15 || d + a.back + Rd<int32_t>(call, 2) != d + kSwitchSlot)
            return false;
    }
    g.original = Rd<void*>(d, kSwitchSlot), g.dll = d;
    const void* const hook = reinterpret_cast<const void*>(&SwitchHook);
    return g.original && g.slot.Prepare(d + kSwitchSlot, reinterpret_cast<const BYTE*>(&g.original), reinterpret_cast<const BYTE*>(&hook)) && (g.on = g.slot.Enable());
}
inline void CloseGuitar() {
    if (g_guitar.on) g_guitar.slot.Disable(), g_guitar.on = false;
}
inline void LogGuitar() {
    const Guitar& g = g_guitar;
    if (g_log_now) g_log_now("guitar%s: its switches asked %ld, on for him alone %ld | mine now %ld, his now %ld (1 stance, 2 fires, 4 charges)", g.on ? "" : " (OFF, DIFFERENT CODE)", g.asked, g.for_him, g.mine, g.his);
}

}
