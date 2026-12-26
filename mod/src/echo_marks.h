#pragma once

namespace ds2coop {

constexpr uint32_t kMarkVtable = 0x33927F0;
constexpr uint32_t kFeedMarks = 0x1F7EAC0;
constexpr uint32_t kWorldUp = 0x6F366B8;
constexpr uint32_t kMarkAt = 0x2580, kMarkUp = 0x25A4, kMarkWidth = 0x41D4, kMarkOwner = 0x41F0, kMarkOn = 0x4208, kMarkFresh = 0x4220, kMarkBoost = 0x4236;
constexpr int kMarks = 8;
struct MarkNote {
    BYTE* part;
    volatile LONG64 at;
    float place[3], width;
    BYTE boost;
};
struct Marks {
    Detour feed;
    MarkNote note[kMarks] = {};
    volatile LONG noted = 0, dead = 0;
    int drawn = 0;
};
inline Marks g_marks;

inline void NoteMarks(BYTE* ride) {
    const int n = Rd<int>(ride, 0xA0);
    BYTE** c = Rd<BYTE**>(ride, 0xA8);
    for (int i = 0, k = 0; c && i < n && i < 256 && k < kMarks; ++i) {
        if (!c[i] || Rd<BYTE*>(c[i], 0) != g_echo.base + kMarkVtable) continue;
        MarkNote& m = g_marks.note[k++];
        const BYTE* line = Rd<BYTE*>(c[i], 0x50);
        if (m.part != c[i]) m.at = 0, m.part = c[i];
        if (!line || !line[kMarkOn]) continue;
        alignas(8) BYTE spot[0x40] = {};
        double at[3];
        float turn[9];
        for (int x = 0; x < 3; ++x) at[x] = Rd<float>(line, kMarkAt + x * 4), memcpy(spot + x * 8, &at[x], 8), memcpy(spot + 24 + x * 16, "\0\0\x80\x3F", 4);
        Relative(ride + 0xE8, spot, at, turn);
        for (int x = 0; x < 3; ++x) m.place[x] = floorf(static_cast<float>(at[x]) * 100 + 0.5f) / 100;
        m.width = Rd<float>(line, kMarkWidth), m.boost = line[kMarkBoost] != 0;
        m.at = Clock();
        InterlockedIncrement(&g_marks.noted);
    }
}
inline void FeedMarksHook(void* wheels, void* b, BYTE* vehicle, void* d) {
    reinterpret_cast<void (*)(void*, void*, BYTE*, void*)>(g_marks.feed.call_original)(wheels, b, vehicle, d);
    if (!vehicle || vehicle != g_items.my_ride || g_marks.dead || g_echo.off) return;
    __try {
        NoteMarks(vehicle);
    } __except (FeatureFault(GetExceptionInformation(), &g_marks.dead, "tire marks")) {
    }
}
inline const MarkNote* MarkOf(const BYTE* part) {
    for (const MarkNote& m : g_marks.note)
        if (m.part == part) return &m;
    return nullptr;
}
inline bool MarkIsOn(const BYTE* part) {
    const MarkNote* m = MarkOf(part);
    return m && m->at && Clock() - m->at < g_echo.freq / 10;
}
constexpr size_t kMarkNumbers = 2, kMarkBoosts = 18;
inline void MarkBytes(const BYTE* part, BYTE* out) {
    memset(out, 0, 20);
    if (const MarkNote* m = MarkOf(part)) memcpy(out + kMarkNumbers, m->place, 12), memcpy(out + kMarkNumbers + 12, &m->width, 4), out[kMarkBoosts] = m->boost;
}
inline void DrawMark(const BYTE* ride, BYTE* his, const BYTE* tint) {
    BYTE* line = Rd<BYTE*>(his, 0x50);
    if (!line || g_marks.dead) return;
    for (int x = 0; x < 3; ++x) {
        const float at = static_cast<float>(Rd<double>(ride, 0xE8 + x * 8));
        memcpy(line + kMarkOwner + x * 4, &at, 4);
    }
    if (!tint) return;
    float v[4];
    memcpy(v, tint + kMarkNumbers, 16);
    for (const float f : v)
        if (!Finite(f) || fabsf(f) > 10) return;
    const BYTE* world = Global(kWorldUp);
    if (!world || v[3] <= 0 || v[3] > 3) return;
    const double at[3] = {v[0], v[1], v[2]};
    const float turn[9] = {1, 0, 0, 0, 1, 0, 0, 0, 1};
    alignas(8) BYTE spot[0x40];
    Attach(ride + 0xE8, at, turn, spot);
    float up[3], size = 0;
    for (int x = 0; x < 3; ++x) up[x] = Rd<float>(world, 0xE0 + x * 4), size += up[x] * up[x];
    if (!(size > 1e-6f)) return;
    size = sqrtf(size);
    for (int x = 0; x < 3; ++x) {
        const float p = static_cast<float>(Rd<double>(spot, x * 8)), u = up[x] / size;
        memcpy(line + kMarkAt + x * 4, &p, 4), memcpy(line + kMarkUp + x * 4, &u, 4);
    }
    if (tint[kMarkBoosts]) line[kMarkBoost] = 1, memcpy(line + kMarkFresh, "\xCD\xCC\xCC\x3D", 4);
    memcpy(line + kMarkWidth, v + 3, 4);
    line[kMarkOn] = 1;
    ++g_marks.drawn;
}

}
