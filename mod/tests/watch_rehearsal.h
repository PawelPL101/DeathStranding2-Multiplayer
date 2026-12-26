#pragma once

static BYTE g_wt_sam[0x7600], g_wt_near[0x200], g_wt_zoned[0x200], g_wt_far[0x200], g_wt_trigger[0x100], g_wt_part[0x100], g_wt_held[0x80], g_wt_shape[0x10];
static BYTE* g_wt_parts[2][2] = {{g_wt_part, g_wt_part}, {g_wt_trigger, nullptr}};
static void* WFind(BYTE* parts, const BYTE*) { return parts == g_wt_zoned + 0xA0 || parts == g_wt_far + 0xA0 ? g_wt_trigger : nullptr; }
static uint8_t WInside(const double* at, const BYTE*, uint8_t) { return at[0] < 5000; }
static void WatchRehearsal(BYTE* img) {
    Watch& w = g_watch;
    w = Watch{};
    BYTE keep[2][14];
    memcpy(keep[0], img + kFindComponent, 14), memcpy(keep[1], img + kInsideZone, 14);
    StandIn(kFindComponent, reinterpret_cast<const void*>(&WFind)), StandIn(kInsideZone, reinterpret_cast<const void*>(&WInside));
    static BYTE* const graphs = static_cast<BYTE*>(VirtualAlloc(nullptr, kGraphSize, MEM_RESERVE, PAGE_NOACCESS));
    VirtualAlloc(graphs, 0x1000, MEM_COMMIT, PAGE_READWRITE);
    static BYTE em[0x400], list[5 * 0x20];
    BYTE* const keep_em = Global(kEntityManager);
    SetGlobal(kEntityManager, em);
    w.graphs = graphs;
    const auto stand = [](BYTE* e, double x) { PutD(e, 0xE8, 1000 + x), PutD(e, 0xF0, 2000), PutD(e, 0xF8, 50), Put(e, 0, reinterpret_cast<uint64_t>(g_echo.base + 0x3119BC8)); };
    stand(g_wt_sam, 0), stand(g_wt_near, 2), stand(g_wt_zoned, 20), stand(g_wt_far, 300);
    Put(g_wt_near, 0xA8, reinterpret_cast<uint64_t>(g_wt_parts[0])), Put(g_wt_near, 0xB0, 1), Put(g_wt_zoned, 0xA8, reinterpret_cast<uint64_t>(g_wt_parts[1])), Put(g_wt_zoned, 0xB0, 2);
    Put(g_wt_part, 0, reinterpret_cast<uint64_t>(g_echo.base + 0x1234)), Put(g_wt_part, 0x60, reinterpret_cast<uint64_t>(g_wt_held)), Put(g_wt_held, 0x18, reinterpret_cast<uint64_t>(graphs + 0x540));
    static BYTE recipe[0x40], box[0x30], handle[0x10];
    Put(handle, 0, reinterpret_cast<uint64_t>(box)), Put(handle, 8, 1ull << 59), Put(box, 0x20, reinterpret_cast<uint64_t>(recipe)), Put(recipe, 0x10, 0x44332211), Put(g_wt_near, 0x68, reinterpret_cast<uint64_t>(handle));
    Put(g_wt_part, 0x68, 0x12345678), Put(g_wt_part, 0x70, 0x6000DEAD0000);
    Put(g_wt_trigger, 0, reinterpret_cast<uint64_t>(g_echo.base + 0x5678)), Put(g_wt_trigger, 0x50, reinterpret_cast<uint64_t>(g_wt_shape));
    BYTE* const things[5] = {g_wt_sam, g_wt_near, nullptr, g_wt_zoned, g_wt_far};
    for (int i = 0; i < 5; ++i) Put(list, static_cast<uint32_t>(i) * 0x20 + 0x10, reinterpret_cast<uint64_t>(things[i]));
    const int places = 5;
    Put(em, 0x398, reinterpret_cast<uint64_t>(list)), memcpy(em + 0x3A4, &places, 4);
    static BYTE before[sizeof(g_wt_near) + sizeof(g_wt_zoned) + sizeof(g_wt_part)];
    const auto same = [](bool take) {
        BYTE now[sizeof(before)];
        memcpy(now, g_wt_near, sizeof(g_wt_near)), memcpy(now + sizeof(g_wt_near), g_wt_zoned, sizeof(g_wt_zoned)), memcpy(now + sizeof(g_wt_near) + sizeof(g_wt_zoned), g_wt_part, sizeof(g_wt_part));
        if (take) memcpy(before, now, sizeof(before));
        return !memcmp(before, now, sizeof(before));
    };
    same(true);
    const auto said = [](LONG from, const char* a, const char* b) {
        int n = 0;
        for (LONG i = from; i < g_events_written; ++i) n += strstr(g_events[i % kEvents], a) && strstr(g_events[i % kEvents], b);
        return n;
    };
    g_event_count = 0;
    LONG from = g_events_written;
    WatchTerminal(g_wt_sam, 1), WatchTerminal(g_wt_sam, 6), WatchTerminal(g_wt_sam, 6), WatchTerminal(g_wt_sam, 35);
    Check(said(from, "Sam steps up to one", "; 2 things") == 1 && said(from, "2.0 0.0 0.0 from Sam, class 3119BC8, recipe 11223344", "parts 1234(g 540)") == 1,
          "terminal watch: what stands near Sam is told once when he steps up to a terminal, with its parts and the graph a part holds");
    BYTE* const base_was = g_echo.base;
    const size_t size_was = g_echo.size;
    g_echo.size = 0xB292000, g_echo.base = g_wt_held - 0xC000000;
    const uint32_t behind = GraphOf(g_wt_part);
    g_echo.base = g_wt_held - 0xB000000;
    const uint32_t within = GraphOf(g_wt_part);
    g_echo.base = base_was, g_echo.size = size_was;
    Check(behind == 0x540 && !within, "terminal watch: what lies right behind the game's own image is looked into, the image itself is not");
    Check(said(from, "20.0 0.0 0.0 from Sam", "SAM IN ITS ZONE") == 1 && !said(from, "300.0", ""), "terminal watch: a thing farther away counts only when Sam stands in its zone; one far away never");
    Check(same(false) && !w.dead, "terminal watch: it only looks, and what cannot be read is left out");
    from = g_events_written;
    WatchTerminal(g_wt_sam, 1), WatchTerminal(g_wt_sam, 6), WatchTerminal(g_wt_sam, 1);
    Check(!said(from, "terminal", ""), "terminal watch: the same terminal is not told again");
    for (int i = 1; i < 5; ++i) stand(g_wt_sam, i * 100), WatchTerminal(g_wt_sam, 6), WatchTerminal(g_wt_sam, 1);
    Check(said(from, "Sam steps up to one", "") == kWatchTimes - 1, "terminal watch: no more than three places in one session");
    SetGlobal(kEntityManager, nullptr), w = Watch{};
    WatchTerminal(g_wt_sam, 6);
    Check(!w.dead && !w.times, "terminal watch: without the game's list nothing happens");
    SetGlobal(kEntityManager, keep_em), w = Watch{};
    DWORD was;
    for (int i = 0; i < 2; ++i) {
        BYTE* at = img + (i ? kInsideZone : kFindComponent);
        VirtualProtect(at, 14, PAGE_EXECUTE_READWRITE, &was), memcpy(at, keep[i], 14), VirtualProtect(at, 14, was, &was);
    }
}
