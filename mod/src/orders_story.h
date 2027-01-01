// Includes code from Stranded Together 2 by TrollTaylor, https://github.com/TrollTaylor/stranded-together-2 (changed)
// Copyright (C) 2026 TrollTaylor and contributors, GPL-3.0.
#pragma once

namespace ds2coop {

constexpr uint32_t kOrdersDone = 0x13EEDD0;
constexpr uint64_t kMainOrder = 1;
constexpr LONG64 kAfterTerminal = 15;
constexpr char kOnlyHost[] = "Only the host can do main orders.";

struct StoryOrders {
    Detour done;
    bool on = false;
    volatile LONG dead = 0, guest = 0, begun = 0, handed = 0, say = 0;
    volatile LONG64 desk = 0;
};
inline StoryOrders g_story_orders;

inline bool MainOrder(uint64_t order) { return order && (order >> 32 & 0x3F) == kMainOrder; }
inline int StrikeOut(BYTE* list, int count) {
    int out = 0;
    for (int i = 0; list && i < count && i < 4096; ++i, list += 0x18) {
        const uint16_t what = Rd<uint16_t>(list, 8);
        if (!MainOrder(Rd<uint64_t>(list, 0)) || (what != 1 && what != 5)) continue;
        InterlockedIncrement(what == 1 ? &g_story_orders.begun : &g_story_orders.handed);
        memset(list, 0, 0x10), As<int>(list + 0x10) = -1, ++out;
    }
    return out;
}
inline void OrdersDoneHook(BYTE* queue) {
    StoryOrders& s = g_story_orders;
    if (!g_echo.off && !s.dead && s.guest && queue && Rd<int>(queue, 0x10) > 0 && s.desk && Now() - s.desk < kAfterTerminal * g_echo.freq) {
        auto* const lock = reinterpret_cast<SRWLOCK*>(queue + 0x70);
        AcquireSRWLockExclusive(lock);
        __try {
            if (StrikeOut(Rd<BYTE*>(queue, 0x18), Rd<int>(queue, 0x10))) InterlockedExchange(&s.say, 1);
        } __except (FeatureFault(GetExceptionInformation(), &s.dead, "main orders are the host's")) {
        }
        ReleaseSRWLockExclusive(lock);
    }
    reinterpret_cast<void (*)(BYTE*)>(s.done.call_original)(queue);
}
inline void StoryOrdersStep(bool world, const SkyIn& line) {
    StoryOrders& s = g_story_orders;
    if (kSeat != 1) return;
    InterlockedExchange(&s.guest, line.two && line.open && line.guest);
    if (world && g_at_terminal) InterlockedExchange64(&s.desk, Now());
    if (s.say && world && ShowInFeed(kOnlyHost)) InterlockedExchange(&s.say, 0), Event("orders: a main order was not carried out here: only the host can");
}
inline void PrepareStoryOrders(NearPage& page) {
    static const BYTE start[] = {0x48, 0x89, 0x5C, 0x24, 0x10, 0x48, 0x89, 0x74, 0x24, 0x18, 0x48, 0x89, 0x7C, 0x24, 0x20, 0x55};
    StoryOrders& s = g_story_orders;
    s.on = kSeat == 1 && !memcmp(g_echo.base + kOrdersDone, start, sizeof(start)) && s.done.Prepare(page, g_echo.base + kOrdersDone, reinterpret_cast<const void*>(&OrdersDoneHook), 5);
}
inline void OpenStoryOrders() {
    if (g_story_orders.on) g_story_orders.on = g_story_orders.done.Enable();
}
inline void LogStoryOrders() {
    const StoryOrders& s = g_story_orders;
    if (kSeat == 1 && g_log_now) g_log_now("orders: main ones are the host's: %s | not begun here %ld, not handed in here %ld", s.dead ? "OFF (FAULT)" : s.on ? "on" : "OFF (the game's code differs)", s.begun, s.handed);
}

}
