#pragma once

static char g_jt_text[128];
static int g_jt_shown = 0, g_jt_hidden = 0, g_jt_corner = 0;
static float g_jt_x = 0, g_jt_y = 0, g_jt_seconds = 0;
static BYTE g_jt_texts[0x80], g_jt_entry[0x110], g_jt_holder[0x60];
static void JtShow(int corner, float x, float y, const char** text, const char** second, float seconds) {
    strcpy_s(g_jt_text, *text), ++g_jt_shown, g_jt_corner = corner, g_jt_x = x, g_jt_y = y, g_jt_seconds = second && *second ? seconds : -1;
}

static void JoinRehearsal(BYTE* img) {
    PrepareJoinText();
    bool on = g_join_on, off = true;
    for (uint32_t at : {0x14CC590u, 0x14CC5CAu, 0x14CC625u, 0x14CC635u, 0x14CC639u, 0x14CC7B3u, 0x14CC7C4u}) {
        DWORD old;
        VirtualProtect(img + at, 1, PAGE_EXECUTE_READWRITE, &old), img[at] ^= 1;
        PrepareJoinText(), off = off && !g_join_on;
        img[at] ^= 1, VirtualProtect(img + at, 1, old, &old);
    }
    PrepareJoinText();
    Check(on && off && g_join_on, "join text: the game's code is as it was read; one byte that differs, and only this part stays off");

    BYTE kept[4][14], holder[8];
    const uint32_t fns[] = {kSetText, kFreeText, kShowBig, kHideBig};
    for (int i = 0; i < 4; ++i) memcpy(kept[i], img + fns[i], 14);
    memcpy(holder, img + kFeedHolder, 8);
    g_nm_made = g_nm_freed = 0;
    StandIn(kSetText, reinterpret_cast<const void*>(&NmText)), StandIn(kFreeText, reinterpret_cast<const void*>(+[](const BYTE**) { ++g_nm_freed; }));
    StandIn(kShowBig, reinterpret_cast<const void*>(&JtShow)), StandIn(kHideBig, reinterpret_cast<const void*>(+[](BYTE) { ++g_jt_hidden; }));
    SetGlobal(kFeedHolder, nullptr);
    Put(g_jt_holder, 0x50, reinterpret_cast<uint64_t>(g_jt_texts)), Put(g_jt_texts, 0x50, reinterpret_cast<uint64_t>(g_jt_entry)), Put(g_jt_entry, 0, reinterpret_cast<uint64_t>(g_jt_text));
    const int one = 1;
    memcpy(g_jt_texts + 0x48, &one, 4);

    LONG64 now = 5000 * g_echo.freq;
    JoinText j;
    JoinIn in = {};
    static bool held;
    static int holds;
    held = false, holds = 0;
    static bool dark;
    dark = false;
    in.hold = [](bool on) { holds += on && !held, held = on; };
    in.screen = [](bool on) { dark = on; };
    const auto run = [&](double s) { for (int k = 0; k < static_cast<int>(s * 60 + 0.5); ++k) in.now = now += g_echo.freq / 60, JoinStep(j, in); };
    const auto fresh = [&] { in.title = true, run(0.1), in.title = false, j.shown = 0, g_jt_shown = g_jt_hidden = holds = 0; };
    const auto told = [&](int n) { return g_jt_shown == n && !strcmp(g_jt_text, "You're still connecting. This can take up to a minute."); };

    in.guest = in.calling = true, run(5);
    const bool loads = !held && !g_jt_shown;
    in.world = true, run(1);
    const bool no_screen = held && !g_jt_shown;
    SetGlobal(kFeedHolder, g_jt_holder), run(5);
    Check(loads && no_screen && held && holds == 1 && told(1) && g_jt_corner == 5 && g_jt_x == 960 && g_jt_y == 200 && g_jt_seconds == kBigStays, "join: the guest is held as soon as he is in the world, and reads that he is still connecting, once");
    in.calling = false, in.open = in.his_known = in.his_here = true, run(5);
    const bool waits = held && !j.done;
    in.world = false, in.mine_away = true, run(10);
    const bool travel = !held && !j.done;
    in.arrived = true, in.world = true, run(3);
    const bool scene = held && dark && !j.done;
    in.mine_away = false, run(0.5);
    const bool settles = held && !j.done;
    run(1);
    Check(waits && travel && scene && settles && !held && !dark && j.done && told(1) && g_jt_hidden == 1, "join: he is held until the lift has brought him and all of it has been so for a second; then the text goes and he is free");
    in.mine_away = true, run(20), in.mine_away = false, run(5), in.open = false, in.calling = true, run(20), in.calling = false, run(5), in.open = true, run(70);
    Check(!held && holds == 2 && told(1), "join: later scenes, and a line that breaks off and comes back, hold nobody");
    fresh(), in.arrived = false, run(59);
    const bool still = held && told(1);
    run(2);
    Check(still && !held && j.done && g_jt_hidden == 1, "join: never longer than a minute");
    fresh(), run(5);
    const bool was = held;
    in.fights = true, run(1);
    const bool fight = !held && !dark && !j.done;
    in.fights = false, run(1);
    Check(was && fight && held && dark, "join: somebody attacks him: his hands are free");
    in.open = in.calling = false, run(0.1);
    Check(!held && j.done && g_jt_hidden == 1, "join: the line is gone for good: he is let go");
    fresh(), in.open = true, run(3), strcpy_s(g_jt_text, "ACT 1"), in.arrived = true, run(3);
    Check(j.done && !held && !g_jt_hidden, "join: a big text of the game itself is never closed");
    fresh(), in.arrived = true, run(0.5), in.title = true, run(0.1);
    Check(!held && !j.done && !j.since, "join: back on the title screen: nothing is held, and the next visit begins anew");
    fresh(), in.guest = false, run(100);
    Check(!held && !holds && !g_jt_shown && g_nm_made == g_nm_freed, "join: the host is never held and reads no big text");

    for (int i = 0; i < 4; ++i) PutBack(img + fns[i], kept[i], 14);
    SetGlobal(kFeedHolder, Rd<void*>(holder, 0));
}
