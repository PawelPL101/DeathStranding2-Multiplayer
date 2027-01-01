#pragma once

namespace ds2coop {

inline bool Readable(const void* p);
struct Trophies {
    void* own[48] = {};
    void* table[48] = {};
    volatile LONG held = 0, told = 0;
    bool on = false, looked = false;
};
inline Trophies g_trophies;
template <int Slot>
inline uint64_t StatsCall(void* self, uint64_t a, uint64_t b, uint64_t c, uint64_t d, uint64_t e) {
    if (!ds2more::g_story_visits) return reinterpret_cast<uint64_t (*)(void*, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t)>(g_trophies.own[Slot])(self, a, b, c, d, e);
    InterlockedIncrement(&g_trophies.held);
    return Slot != 31;
}
inline bool StatsFloat(void* self, const char* name, float value) {
    if (!ds2more::g_story_visits) return reinterpret_cast<bool (*)(void*, const char*, float)>(g_trophies.own[3])(self, name, value);
    return InterlockedIncrement(&g_trophies.held), true;
}
inline bool StatsRate(void* self, const char* name, float value, double length) {
    if (!ds2more::g_story_visits) return reinterpret_cast<bool (*)(void*, const char*, float, double)>(g_trophies.own[5])(self, name, value, length);
    return InterlockedIncrement(&g_trophies.held), true;
}
inline bool StatsNumber(void* self, const char* name, int value) {
    if (!ds2more::g_story_visits) return reinterpret_cast<bool (*)(void*, const char*, int)>(g_trophies.own[4])(self, name, value);
    return InterlockedIncrement(&g_trophies.held), true;
}
inline bool KeepTrophies() {
    Trophies& t = g_trophies;
    if (t.on) return true;
    const HMODULE lib = GetModuleHandleW(L"steam_api64.dll");
    if (!lib) return true;
    const auto get = reinterpret_cast<void* (*)()>(GetProcAddress(lib, "SteamAPI_SteamUserStats_v012"));
    if (!get) return false;
    void*** const stats = static_cast<void***>(get());
    if (!stats) return true;
    if (!Readable(stats) || !Readable(*stats)) return false;
    memcpy(t.own, *stats, sizeof(t.own)), memcpy(t.table, t.own, sizeof(t.table));
    t.table[3] = reinterpret_cast<void*>(&StatsFloat), t.table[4] = reinterpret_cast<void*>(&StatsNumber), t.table[5] = reinterpret_cast<void*>(&StatsRate);
    t.table[7] = reinterpret_cast<void*>(&StatsCall<7>), t.table[8] = reinterpret_cast<void*>(&StatsCall<8>), t.table[10] = reinterpret_cast<void*>(&StatsCall<10>);
    t.table[13] = reinterpret_cast<void*>(&StatsCall<13>), t.table[31] = reinterpret_cast<void*>(&StatsCall<31>);
    InterlockedExchangePointer(reinterpret_cast<void* volatile*>(stats), t.table);
    return t.on = true;
}

}
