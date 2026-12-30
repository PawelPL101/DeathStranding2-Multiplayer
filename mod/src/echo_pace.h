#pragma once

namespace ds2coop {

constexpr uint32_t kSoundPace = 0xA1AE860;
constexpr uint32_t kGraphPace = 0x4219D74;
constexpr uint32_t kRunGraph = 0x26952F0;
constexpr uint32_t kGraphStep = 0x26AF397;
constexpr float kSlowest = 0.002f, kFastest = 8;

struct Pace {
    volatile float his = 1;
    Detour run;
    bool ready = false, on = false;
    volatile LONG set = 0, graphs = 0, dead = 0;
};
inline Pace g_pace;

struct Guitar {
    volatile LONG mine = 0, his = 0;
    volatile LONG64 his_at = 0;
    volatile LONG asked = 0, for_him = 0;
    void* original = nullptr;
    BYTE* dll = nullptr;
    Patch8 slot;
    bool on = false;
};
inline Guitar g_guitar;

inline bool SanePace(float p) { return p >= kSlowest && p <= kFastest; }
inline float MyPace() { return Rd<float>(g_echo.base, kSoundPace); }
inline uint16_t PaceNow() {
    const float p = MyPace();
    const int n = SanePace(p) ? static_cast<int>(p * 1000 + 0.5f) : 1000;
    return static_cast<uint16_t>(n == 1000 ? 0 : n);
}
inline float PaceOf(uint16_t sent) {
    const float p = static_cast<float>(sent) / 1000;
    return SanePace(p) ? p : 1.0f;
}
inline float PaceBeside() {
    const float mine = MyPace();
    return !SanePace(mine) ? 0 : fabsf(mine - g_pace.his) < 0.0005f ? 1 : g_pace.his / mine;
}
inline void PaceHis(BYTE* inst, float* speed, float* wrote) {
    const float is = Rd<float>(inst, 0x198), beside = PaceBeside();
    if (*wrote == 0 || is != *wrote) *speed = is, *wrote = 0;
    if (beside == 0 || (beside == 1 && *wrote == 0) || !(*speed > 0 && *speed <= 100)) return;
    const float now = *speed * beside;
    if (now == is) return;
    memcpy(inst + 0x198, &now, 4), *wrote = beside == 1 ? 0 : now;
    InterlockedIncrement(&g_pace.set);
}
inline bool HisGoesWithTime(const BYTE* inst);
inline void PaceGraph(BYTE* inst) {
    BYTE* const clock = g_echo.base + kGraphPace;
    if (inst && !g_pace.dead) __try {
            const float pace = g_pace.his;
            if (HisGoesWithTime(inst) && Rd<float>(clock, 0) != pace) memcpy(clock, &pace, 4), InterlockedIncrement(&g_pace.graphs);
        } __except (FeatureFault(GetExceptionInformation(), &g_pace.dead, "his sounds in slow motion")) {
        }
}
inline void RunGraphHook(BYTE* inst, void* how) {
    if (CameFrom(g_pace.run, _ReturnAddress()) == g_echo.base + kGraphStep) PaceGraph(inst);
    reinterpret_cast<void (*)(BYTE*, void*)>(g_pace.run.call_original)(inst, how);
}
constexpr BYTE kRunGraphBytes[] = {0x48, 0x89, 0x5C, 0x24, 0x10, 0x48, 0x89, 0x74, 0x24, 0x18, 0x57, 0x48, 0x81, 0xEC, 0xB0, 0x00, 0x00, 0x00, 0xF6, 0x81};
constexpr BYTE kGraphClockBytes[] = {0xC5, 0xFA, 0x11, 0x0D, 0x2A, 0xAA, 0xB6, 0x01};
constexpr BYTE kGraphCallBytes[] = {0xE8, 0x59, 0x5F, 0xFE, 0xFF}, kGraphReadBytes[] = {0xC5, 0xFA, 0x10, 0x05, 0xBA, 0xA8, 0xB6, 0x01};
constexpr BYTE kGraphPaceBytes[] = {0xC5, 0xFA, 0x10, 0x05, 0x34, 0xF5, 0xAF, 0x07};
inline void PreparePace(NearPage& page) {
    g_pace.ready = SameBytes(kRunGraph, kRunGraphBytes, sizeof(kRunGraphBytes)) && SameBytes(0x26AF342, kGraphClockBytes, 8) && SameBytes(0x26AF324, kGraphPaceBytes, 8) &&
                   SameBytes(kGraphStep - 5, kGraphCallBytes, 5) && SameBytes(0x26AF4B2, kGraphReadBytes, 8) &&
                   g_pace.run.Prepare(page, g_echo.base + kRunGraph, reinterpret_cast<const void*>(&RunGraphHook), 5);
}
inline void OpenPace() { g_pace.on = g_pace.ready && g_pace.run.Enable(); }
inline void ClosePace() {
    if (g_pace.on) g_pace.run.Disable(), g_pace.on = false;
}

}
