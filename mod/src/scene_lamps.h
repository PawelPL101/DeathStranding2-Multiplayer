#pragma once

#include <intrin.h>

namespace ds2coop {

constexpr uint32_t kMakeLight = 0x255E600;
constexpr uint32_t kPutLight = 0x270FEA0;
constexpr uint32_t kTintLight = 0x2559EE0;
constexpr uint32_t kStartLight = 0x2568800;
constexpr uint32_t kSpotVtable = 0x341DBF0, kSpotRecipe = 0x341DCD8, kRoomCopy = 0x4462D1;
constexpr uint32_t kLightWorld = 0x6F36698, kLightScene = 0x6F366A8;
constexpr int kLampTable = 52, kSceneLamps = 12;
constexpr double kLampLast = 0.5, kLampFar = 120, kLampNear = 12;

struct SceneLamp {
    uint64_t key;
    Id recipe;
    double at[3];
    float turn[9], colour[3], power;
    int group;
};
struct LampShown {
    SceneLamp now;
    BYTE* light;
    LONG64 gone;
};
struct SceneLamps {
    Detour make;
    SceneLamp mine[kSceneLamps] = {}, his[kSceneLamps] = {};
    LampShown shown[kSceneLamps] = {};
    uint64_t number = 0;
    bool on = false;
    volatile LONG dead = 0;
    LONG told = 0, made = 0, taken = 0, no_recipe = 0, refused = 0;
};
inline SceneLamps g_scene_lamps;

inline bool InScene(const BYTE* light) { return Rd<uint32_t>(light, 0x8C) >> 28 & 1; }
inline BYTE* MakeLightHook(BYTE* recipe, BYTE* world, uint8_t into) {
    BYTE* const light = reinterpret_cast<BYTE* (*)(BYTE*, BYTE*, uint8_t)>(g_scene_lamps.make.call_original)(recipe, world, into);
    if (!light || !into || !ds2more::g_lamps_noted || g_echo.off || g_scene_lamps.dead) return light;
    if (static_cast<const BYTE*>(_ReturnAddress()) == g_echo.base + kRoomCopy || Rd<BYTE*>(light, 0) != g_echo.base + kSpotVtable) return light;
    for (ds2more::NotedLamp& n : ds2more::g_noted_lamps)
        if (!InterlockedCompareExchange(&n.state, 1, 0)) {
            InterlockedIncrement(reinterpret_cast<volatile LONG*>(light + 8));
            n.light = light, n.since = Clock();
            InterlockedExchange(&n.state, 2);
            break;
        }
    return light;
}

constexpr Field kLampSent[] = {{offsetof(SceneLamp, recipe), offsetof(SceneLamp, group) + 4 - offsetof(SceneLamp, recipe), false}};
inline void SetSceneLampTable(Tables* all, const TableSet& in) {
    SceneLamp* const list = in.shells == g_shots.his ? g_scene_lamps.his : g_net.mine.shells && in.shells == g_net.mine.shells ? g_scene_lamps.mine : nullptr;
    if (!list || all->tables > kLampTable) return;
    FillTables(all, kLampTable);
    Table& t = all->table[kLampTable];
    all->tables = kLampTable + 1;
    t.first = reinterpret_cast<BYTE*>(list), t.stride = sizeof(SceneLamp), t.slots = kSceneLamps, t.field = kLampSent, t.fields = 1, t.with = &g_scene_lamps;
    t.live = [](const Table&, const BYTE* e, int, uint64_t* key) { return *key = As<SceneLamp>(e).key, As<SceneLamp>(e).key != 0; };
    t.begin = [](const Table&, BYTE* e) { As<SceneLamp>(e).key = 0; };
    t.good = [](const Table&, const BYTE* e) {
        const SceneLamp& m = As<SceneLamp>(e);
        bool good = !None(m.recipe) && m.group >= 1 && m.group <= 7 && m.power >= 0 && m.power <= 20000;
        for (int i = 0; i < 3; ++i) good = good && fabs(m.at[i]) < 1e5 && m.colour[i] >= 0 && m.colour[i] <= 50;
        for (float v : m.turn) good = good && fabsf(v) <= 1.01f;
        if (!good) InterlockedIncrement(&g_scene_lamps.refused);
        return good;
    };
    t.ready = [](const Table&, BYTE* e, uint64_t key) { As<SceneLamp>(e).key = key; };
    t.end = [](const Table&, BYTE* e) { As<SceneLamp>(e).key = 0; };
}

inline void TellLamps(SceneLamps& s, const double* me) {
    const bool uses = g_at_terminal;
    if (kSeat == 1) InterlockedExchange(&ds2more::g_lamps_noted, uses);
    SceneLamp now[kSceneLamps] = {};
    int count = 0;
    const LONG64 clock = Clock();
    for (int i = 0; i < ds2more::kNotedLamps; ++i) {
        ds2more::NotedLamp& n = ds2more::g_noted_lamps[i];
        if (n.state != 2) continue;
        BYTE* const l = n.light;
        const bool stands = InScene(l);
        if (kSeat == 1) {
            if (stands) n.stood = true;
            if (n.stood ? !stands : clock - n.since > 5 * g_echo.freq) {
                n.light = nullptr, n.stood = false;
                Call<void>(kRelease, l);
                InterlockedExchange(&n.state, 0);
                continue;
            }
        }
        SceneLamp e = {};
        e.group = Rd<int>(l, 0x1F8), e.power = l[0x2E8] ? Rd<float>(l, 0x1E0) : 0;
        if (!stands || e.group != 1 || count == kSceneLamps || !(Apart2(reinterpret_cast<const double*>(l + 0x20), me) < kLampNear * kLampNear)) continue;
        BYTE* const recipe = Rd<BYTE*>(l, 0x240);
        if (!recipe || Rd<BYTE*>(recipe, 0) != g_echo.base + kSpotRecipe || None(e.recipe = Name(recipe))) continue;
        memcpy(e.at, l + 0x20, 24), memcpy(e.turn, l + 0x38, 36), memcpy(e.colour, l + 0x1D4, 12);
        e.power = floorf(e.power * 4 + 0.5f) / 4;
        for (int k = 0; k < 3; ++k) e.at[k] = floor(e.at[k] * 500 + 0.5) / 500, e.colour[k] = floorf(e.colour[k] * 200 + 0.5f) / 200;
        for (float& v : e.turn) v = floorf(v * 2000 + 0.5f) / 2000;
        e.key = 1ull << 62 | static_cast<uint64_t>(n.since) << 4 | static_cast<uint64_t>(i);
        now[count++] = e;
    }
    for (SceneLamp& m : s.mine) {
        int at = 0;
        while (at < count && now[at].key != m.key) ++at;
        if (!m.key) continue;
        if (at < count) m = now[at], now[at].key = 0;
        else m = {};
    }
    for (int i = 0; i < count; ++i)
        for (SceneLamp& m : s.mine)
            if (now[i].key && !m.key) {
                m = now[i], now[i].key = 0;
                if (++s.told <= 12) Event("terminal: a light of the scene is told, %.0f strong, colour %.2f %.2f %.2f", m.power, m.colour[0], m.colour[1], m.colour[2]);
            }
}
inline void LampVirtual(BYTE* thing, uint32_t slot, void* what) { reinterpret_cast<void (*)(BYTE*, void*)>(Rd<BYTE*>(Rd<BYTE*>(thing, 0), slot))(thing, what); }
inline void SetLamp(BYTE* l, const SceneLamp& e) {
    alignas(16) BYTE place[0x40] = {};
    memcpy(place, e.at, 24), memcpy(place + 24, e.turn, 36);
    Call<void>(kPutLight, l, static_cast<const void*>(place));
    Call<void>(kTintLight, l, static_cast<const float*>(e.colour));
    if (Rd<float>(l, 0x1E0) != e.power) memcpy(l + 0x1E0, &e.power, 4), LampVirtual(l, 0x68, nullptr);
}
inline void TakeLamp(SceneLamps& s, LampShown& v) {
    BYTE *const l = v.light, *const world = Global(kLightWorld), *const scene = Global(kLightScene);
    v.light = nullptr, v.now = {}, v.gone = 0;
    if (!l) return;
    if (scene && InScene(l)) LampVirtual(scene, 0x58, l + 0x60);
    if (world) {
        EnterCriticalSection(reinterpret_cast<CRITICAL_SECTION*>(world + 8));
        LampVirtual(world, 0x18, l);
        LeaveCriticalSection(reinterpret_cast<CRITICAL_SECTION*>(world + 8));
    }
    Call<void>(kRelease, l), ++s.taken;
}
inline void ShowLamp(SceneLamps& s, LampShown& v, const SceneLamp& e) {
    BYTE *const recipe = Find(e.recipe), *const world = Global(kLightWorld), *const scene = Global(kLightScene);
    if (!recipe || !world || !scene || Rd<BYTE*>(recipe, 0) != g_echo.base + kSpotRecipe) return void(++s.no_recipe);
    BYTE* const l = Call<BYTE*>(kMakeLight, recipe, world, static_cast<uint8_t>(1));
    if (!l) return;
    InterlockedIncrement(reinterpret_cast<volatile LONG*>(l + 8));
    memcpy(l + 0x1F8, &e.group, 4), l[0x2E8] = 1;
    SetLamp(l, e);
    v.now = e, v.light = l, v.gone = 0;
    if (!Rd<BYTE*>(recipe, 0x100)) return ++s.no_recipe, TakeLamp(s, v);
    LampVirtual(scene, 0x50, l + 0x60);
    Call<void>(kStartLight, l);
    if (!Rd<BYTE*>(l, 0x288)) return ++s.no_recipe, TakeLamp(s, v);
    if (++s.made <= 12) Event("terminal: a light of his scene stands here, %.0f strong", e.power);
}
inline void SceneLampStep(bool world) {
    SceneLamps& s = g_scene_lamps;
    const BYTE* const sam = static_cast<const BYTE*>(g_echo.sam_entity);
    if (s.dead) return;
    Guarded(&s.dead, "the lights of a scene", [&] {
        const bool here = world && sam && ds2more::g_lamps_on;
        if (here) TellLamps(s, reinterpret_cast<const double*>(sam + 0xE8));
        const LONG64 now = Clock();
        for (LampShown& v : s.shown) {
            if (!v.light) continue;
            const SceneLamp* e = nullptr;
            for (const SceneLamp& h : s.his)
                if (h.key && h.key == v.now.key) e = &h;
            if (e && here) {
                v.gone = 0;
                if (memcmp(e, &v.now, sizeof(*e))) SetLamp(v.light, *e), v.now = *e;
            } else if (!v.gone) v.gone = now;
            if (!here || (v.gone && now - v.gone > static_cast<LONG64>(kLampLast * static_cast<double>(g_echo.freq)))) TakeLamp(s, v);
        }
        for (const SceneLamp& h : s.his) {
            if (!here || !h.key || !(Apart2(h.at, reinterpret_cast<const double*>(sam + 0xE8)) < kLampFar * kLampFar)) continue;
            LampShown* open = nullptr;
            bool stands = false;
            for (LampShown& v : s.shown)
                if (v.light && v.now.key == h.key) stands = true;
                else if (!v.light) open = &v;
            if (!stands && open) ShowLamp(s, *open, h);
        }
    });
}
inline void PrepareSceneLamps(NearPage& page) {
    static const BYTE start[] = {0x48, 0x89, 0x5C, 0x24, 0x20, 0x41, 0x56, 0x48, 0x83, 0xEC, 0x20};
    SceneLamps& s = g_scene_lamps;
    s.on = kSeat == 1 && !memcmp(g_echo.base + kMakeLight, start, sizeof(start)) && s.make.Prepare(page, g_echo.base + kMakeLight, reinterpret_cast<const void*>(&MakeLightHook), 5);
}
inline void OpenSceneLamps() {
    if (g_scene_lamps.on) g_scene_lamps.on = g_scene_lamps.make.Enable(), ds2more::g_lamps_on = g_scene_lamps.on;
}
inline void LogSceneLamps() {
    const SceneLamps& s = g_scene_lamps;
    if (g_log_now && (s.told || s.made || s.no_recipe || s.dead || (kSeat == 1 && !ds2more::g_lamps_on)))
        g_log_now("lights of a scene: %s | told %ld | his shown here %ld, taken out %ld, recipe not here %ld steps, refused %ld", s.dead ? "OFF (a fault)" : ds2more::g_lamps_on ? "on" : "NOT ON", s.told, s.made, s.taken, s.no_recipe, s.refused);
}

}
