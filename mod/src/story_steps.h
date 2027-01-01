#pragma once

namespace ds2coop {

constexpr uint32_t kStepSwitch = 0x13BDAD0, kStepManager = 0x623EB40, kOrderSystem = 0x623EB30;
constexpr int kStepsMost = 12;
constexpr double kStepAfter = 0.3, kStepInScene = 0.03;

struct StepsOn {
    LONG n;
    uint32_t step[kStepsMost];
};
struct StorySteps {
    Detour step;
    bool on = false, mine = false;
    volatile LONG dead = 0, guest = 0, kept_out = 0;
    LONG switched = 0, unlike = 0;
    LONG64 since = 0, did = 0;
    StepsOn last = {};
};
inline StorySteps g_order_steps;

template <class F> inline void EachRunningMain(F&& f) {
    const BYTE *const system = Global(kOrderSystem), *const s = system ? Rd<const BYTE*>(system, 0x10) : nullptr, *const list = s ? Rd<const BYTE*>(s, 0x40) : nullptr;
    const int n = s ? Rd<int>(s, 0x38) : 0;
    for (int i = 0; list && i < n && i < 8192; ++i) {
        const BYTE* const o = Rd<const BYTE*>(list, 8 * i);
        if (!o || (Rd<uint64_t>(o, 0x28) >> 32 & 0x3F) != 1 || o[0x22] != 0x14) continue;
        if (const BYTE* const r = Rd<const BYTE*>(o, 0x18)) f(o, r);
    }
}
inline const BYTE* StepAt(const BYTE* list, int i) { const BYTE* const e = Rd<const BYTE*>(list, 8 * i); return e ? Rd<const BYTE*>(e, 0x10) : nullptr; }
inline bool StepRuns(const BYTE* steps, const BYTE* step) {
    const BYTE* const on = Rd<const BYTE*>(steps, 0x30);
    for (int i = 0; on && i < Rd<int>(steps, 0x28) && i < 64; ++i)
        if (StepAt(on, i) == step) return true;
    return false;
}
inline uint32_t StepName(const BYTE* order, const BYTE* step) { return static_cast<uint32_t>(Rd<uint64_t>(order, 0x28) & 0xFFFF) << 16 | (Rd<uint32_t>(step, 0x28) & 0xFFFF); }
inline StepsOn StepsNow() {
    StepsOn s = {};
    EachRunningMain([&](const BYTE* o, const BYTE* r) {
        const BYTE* const on = Rd<const BYTE*>(r, 0x30);
        for (int i = 0; on && i < Rd<int>(r, 0x28) && i < 64 && s.n < kStepsMost; ++i)
            if (const BYTE* const step = StepAt(on, i)) s.step[s.n++] = StepName(o, step);
    });
    return s;
}
inline void* StepHook(BYTE* manager, BYTE* step, BYTE on) {
    StorySteps& s = g_order_steps;
    if (!step) return nullptr;
    if (s.guest && !s.mine && !s.dead && !g_echo.off) return InterlockedIncrement(&s.kept_out), nullptr;
    return reinterpret_cast<void* (*)(BYTE*, BYTE*, BYTE)>(s.step.call_original)(manager, step, on);
}
inline void StepsAsHis(const StepsOn& his, bool scene) {
    StorySteps& s = g_order_steps;
    BYTE* const manager = Global(kStepManager);
    if (!manager || his.n <= 0 || his.n > kStepsMost) return;
    struct Turn { BYTE* step; BYTE on; uint32_t name; } turn[32];
    int n = 0;
    const auto wanted = [&](uint32_t name) { for (int i = 0; i < his.n; ++i) if (his.step[i] == name) return true; return false; };
    EachRunningMain([&](const BYTE* o, const BYTE* r) {
        const uint32_t order = static_cast<uint32_t>(Rd<uint64_t>(o, 0x28) & 0xFFFF);
        bool his_too = false;
        for (int i = 0; i < his.n; ++i) his_too = his_too || his.step[i] >> 16 == order;
        const BYTE* const all = Rd<const BYTE*>(r, 0x20);
        for (int i = 0; his_too && all && i < Rd<int>(r, 0x18) && i < 256 && n < 32; ++i) {
            const BYTE* const step = StepAt(all, i);
            if (!step) continue;
            const uint32_t name = StepName(o, step);
            const bool here = StepRuns(r, step), there = wanted(name);
            if (here != there) turn[n++] = {const_cast<BYTE*>(step), static_cast<BYTE>(there), name};
        }
    });
    if (!n) return void(s.since = 0);
    if (!s.since) return void(s.since = Now());
    if (Now() - s.since < (scene ? kStepInScene : kStepAfter) * g_echo.freq) return;
    s.since = 0, s.did = Now(), s.mine = true;
    for (int on = 0; on < 2; ++on)
        for (int i = 0; i < n; ++i)
            if (turn[i].on == on) Call<void*>(kStepSwitch, manager, turn[i].step, turn[i].on), ++s.switched, Event("story: step %u of order %X is %s here too", turn[i].name & 0xFFFF, turn[i].name >> 16, on ? "on" : "over");
    s.mine = false;
}
inline void PrepareStorySteps(NearPage& page) {
    static const BYTE start[] = {0x48, 0x85, 0xD2, 0x0F, 0x84, 0x2A, 0x03, 0x00, 0x00, 0x48, 0x8B, 0xC4, 0x48, 0x89, 0x48, 0x08};
    StorySteps& s = g_order_steps;
    s.on = kSeat == 1 && !memcmp(g_echo.base + kStepSwitch, start, sizeof(start)) && s.step.Prepare(page, g_echo.base + kStepSwitch, reinterpret_cast<const void*>(&StepHook), 9);
}
inline void OpenStorySteps() {
    if (g_order_steps.on) g_order_steps.on = g_order_steps.step.Enable();
}

}
