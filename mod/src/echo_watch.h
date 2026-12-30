#pragma once

namespace ds2coop {

constexpr int kAtTerminal = 6;
constexpr double kWatchNear = 7, kWatchZone = 40;
constexpr int kWatchTimes = 3, kWatchLines = 48, kWatchLine = 220, kWatchThings = 40000;
constexpr uint32_t kTriggerType = 0x41F81C0;
constexpr uint32_t kThings = 0x398;

struct Watch {
    int state = 0, times = 0, lines = 0, told = 0;
    double at[kWatchTimes][3] = {};
    char line[kWatchLines][kWatchLine] = {};
    const BYTE* graphs = nullptr;
    volatile LONG dead = 0;
};
inline Watch g_watch;

inline bool InGraphs(const BYTE* p) { return g_watch.graphs && p > g_watch.graphs && p < g_watch.graphs + kGraphSize; }
inline bool Plain(const BYTE* p) { return reinterpret_cast<uintptr_t>(p) > 0x10000 && reinterpret_cast<uintptr_t>(p) < 0x7FFFFFFFFFFFull && reinterpret_cast<uintptr_t>(p) % 8 == 0; }
inline const BYTE* Peek(const BYTE* p, uint32_t at) {
    __try {
        return Rd<const BYTE*>(p, at);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return nullptr;
    }
}
inline bool MayLook(const BYTE* p) {
    MEMORY_BASIC_INFORMATION m;
    return VirtualQuery(p, &m, sizeof(m)) && m.State == MEM_COMMIT && !(m.Protect & (PAGE_GUARD | PAGE_NOACCESS));
}
inline uint32_t GraphOf(const BYTE* part) {
    for (uint32_t i = 0; i < 0x100; i += 8)
        if (const BYTE* p = Peek(part, i); InGraphs(p)) return static_cast<uint32_t>(p - g_watch.graphs);
    for (uint32_t i = 0x30; i < 0x100; i += 8) {
        const BYTE* p = Peek(part, i);
        if (i == 0x48 || !Plain(p) || (p > g_echo.base && p < g_echo.base + g_echo.size) || !MayLook(p)) continue;
        for (uint32_t k = 0; k < 0x60; k += 8)
            if (const BYTE* q = Peek(p, k); InGraphs(q)) return static_cast<uint32_t>(q - g_watch.graphs);
    }
    return 0;
}
inline void WatchThing(BYTE* e, const double* sam) {
    Watch& w = g_watch;
    double at[3];
    memcpy(at, e + 0xE8, 24);
    const double apart2 = Apart2(at, sam);
    if (!(apart2 < kWatchZone * kWatchZone)) return;
    const BYTE* zone = static_cast<const BYTE*>(FindComponent(e, kTriggerType));
    const BYTE* shape = zone ? Rd<const BYTE*>(zone, 0x50) : nullptr;
    const double chest[3] = {sam[0], sam[1], sam[2] + 1};
    const bool inside = shape && Call<uint8_t>(kInsideZone, chest, shape, static_cast<uint8_t>(1));
    if (!inside && !(apart2 < kWatchNear * kWatchNear)) return;
    if (w.lines >= kWatchLines) return;
    char* to = w.line[w.lines++];
    const BYTE *handle = Rd<const BYTE*>(e, 0x68), *recipe = Plain(handle) ? Loaded(handle) : nullptr;
    int n = snprintf(to, kWatchLine, "%.1f %.1f %.1f from Sam, class %llX, recipe %08X%s, parts", at[0] - sam[0], at[1] - sam[1], at[2] - sam[2],
                     static_cast<unsigned long long>(Rd<const BYTE*>(e, 0) - g_echo.base), Plain(recipe) ? Short(IdOf(recipe)) : 0, inside ? ", SAM IN ITS ZONE" : "");
    BYTE* const* parts = Rd<BYTE* const*>(e, 0xA8);
    const int count = Rd<int>(e, 0xB0);
    for (int i = 0; parts && i < count && i < 40 && n > 0 && n < kWatchLine - 24; ++i) {
        if (!Plain(parts[i])) continue;
        n += snprintf(to + n, static_cast<size_t>(kWatchLine - n), " %llX", static_cast<unsigned long long>(Rd<const BYTE*>(parts[i], 0) - g_echo.base));
        if (const uint32_t g = GraphOf(parts[i])) n += snprintf(to + n, static_cast<size_t>(kWatchLine - n), "(g %X)", g);
    }
}
inline void WatchTerminal(const BYTE* sam, int state) {
    Watch& w = g_watch;
    if (w.dead) return;
    for (int i = 0; i < 4 && w.told < w.lines; ++i) Event("terminal %d: %s", w.times, w.line[w.told++]);
    const bool begins = state == kAtTerminal && w.state != kAtTerminal;
    w.state = state;
    if (!begins || w.told < w.lines || w.times >= kWatchTimes) return;
    __try {
        double at[3];
        memcpy(at, sam + 0xE8, 24);
        for (int i = 0; i < w.times; ++i)
            if (Apart2(at, w.at[i]) < 9) return;
        BYTE* em = Global(kEntityManager);
        BYTE* list = em ? Rd<BYTE*>(em, kThings) : nullptr;
        const int size = em ? Rd<int>(em, kThings + 0xC) : 0;
        if (!list || size <= 0 || size > kWatchThings) return;
        if (!w.graphs) w.graphs = reinterpret_cast<const BYTE*>(GetModuleHandleW(L"fullgame.dll"));
        memcpy(w.at[w.times++], at, 24);
        w.lines = w.told = 0;
        for (int i = 0; i < size; ++i) {
            BYTE* e = Rd<BYTE*>(list, static_cast<uint32_t>(i) * 0x20 + 0x10);
            if (!Plain(e) || e == sam || e == g_body.entity || ds2more::BodyOfAnother(e)) continue;
            __try {
                WatchThing(e, at);
            } __except (EXCEPTION_EXECUTE_HANDLER) {
            }
        }
        Event("terminal %d: Sam steps up to one at %.1f %.1f %.1f; %d things around him", w.times, at[0], at[1], at[2], w.lines);
    } __except (FeatureFault(GetExceptionInformation(), &w.dead, "looking at a terminal")) {
    }
}

}
