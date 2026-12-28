#pragma once

struct PpWorld {
    BYTE holder[0x100], feed[0x1000], lines[0x40], line[0x80], queue[0x1240], likes[0x400], rule[0x40];
    BYTE* all_lines[1];
};
static PpWorld g_pp, g_pp_game;
static uint32_t g_pp_sound[64];
static int g_pp_sounds, g_pp_moves, g_pp_opened, g_pp_closed;
static int64_t g_pp_more, g_pp_total;
static const void* g_pp_picture;
static BYTE g_pp_hud[0x300];
static void PpSound(BYTE* hud, const BYTE* which, int, BYTE) { if (g_pp_sounds < 64) g_pp_sound[g_pp_sounds++] = static_cast<uint32_t>(which - hud); }
static void PpMove(BYTE*) { ++g_pp_moves; }
static void PpPlay(BYTE*, float) {}
static bool PpDone(BYTE*) { return true; }
static void PpOpen(BYTE*) { ++g_pp_opened; }
static void PpClose(BYTE*) {}
static void PpFade(BYTE* w, bool, float) { g_pp_closed += w == Rd<BYTE*>(g_pp_hud, 0x120); }
static int PpDigits(char*, const char*, int64_t v) { return g_pp_more = v, 0; }
static void PpTotal(void*, void*, const char*, int64_t v) { g_pp_total = v; }
static void PpText(void*, void*, int) {}
static void PpSet(void** to, const char*, int) { *to = g_img + kNoText; }
static void PpFree(void*) {}
static void PpJoin(void*, const void*, int, const void*, int) {}
static void PpFirst(int* list, const BYTE*) { *list = 1; }
static void PpPicture(BYTE*, const void* p) { g_pp_picture = p; }

static void PpFresh(PpWorld& w, uint32_t line, int wait, int64_t gone, int64_t now) {
    memset(static_cast<void*>(&w), 0, sizeof(w));
    const int one = 1;
    Put(w.holder, 0x10, reinterpret_cast<uint64_t>(w.feed)), Put(w.holder, 0xA8, reinterpret_cast<uint64_t>(w.queue)), Put(w.feed, 0x28, reinterpret_cast<uint64_t>(w.lines));
    Put(w.lines, 0x28, reinterpret_cast<uint64_t>(w.all_lines)), memcpy(w.lines + 0x20, &one, 4), w.all_lines[0] = w.line, memcpy(w.line + 0x20, &line, 4), w.line[0x45] = 1;
    Put(w.likes, 0x18, reinterpret_cast<uint64_t>(w.rule)), memcpy(w.rule + 0x38, &wait, 4), Put(w.likes, 0x20, static_cast<uint64_t>(gone)), Put(w.likes, 0x28, static_cast<uint64_t>(now));
}
static void PpUse(PpWorld& w) { SetGlobal(kFeedHolder, w.holder), SetGlobal(kLikes, w.likes); }
static void PpGame(uint32_t line, int64_t amount, bool use) {
    Call<void>(0x1E141B0, static_cast<void*>(nullptr), amount, static_cast<BYTE>(1), static_cast<short>(use ? 8 : 10), static_cast<BYTE>(use ? 0xB : 3), static_cast<BYTE>(0), 0, static_cast<const uint32_t*>(&line), 0);
}

static void PopupRehearsal(BYTE* img) {
    Check(PopupKnown() && g_popup.on, "pop-up: the game's code is as it was read, and it is on");
    const Popups was = g_popup;
    BYTE kept[6][8];
    const uint32_t globals[] = {kFeedHolder, kLikes, kLikesLeast, kLikesMost, 0x623DF40, 0x623EBF8};
    for (int i = 0; i < 6; ++i) memcpy(kept[i], img + globals[i], 8);
    SetGlobal(kLikesLeast, nullptr), SetGlobal(kLikesMost, reinterpret_cast<const void*>(uint64_t{999999999})), SetGlobal(0x623DF40, nullptr);
    {
        bool off = true;
        for (uint32_t at : {0x16364B8u, 0x16364C2u, 0x163671Du, 0x1E141D8u, 0x1E142BBu, 0x1E142C3u, 0x1E14300u, 0x1E1431Eu, 0x1E14340u, 0x1E14354u, 0x1E14374u, 0x1E1437Fu, 0x1E1438Bu, 0x1E14393u, 0x1E192C3u, 0x1637558u}) {
            DWORD old;
            VirtualProtect(img + at, 1, PAGE_EXECUTE_READWRITE, &old), img[at] ^= 1;
            off = off && !PopupKnown();
            img[at] ^= 1, VirtualProtect(img + at, 1, old, &old);
        }
        Check(off && PopupKnown(), "pop-up: one byte that differs, and it stays off");
        g_popup = {}, PpFresh(g_pp, 0x3D7D1EE8, 0, 1, 1), PpUse(g_pp), ShowPopup(0x3D7D1EE8, 5);
        Check(!g_popup.shown && !Rd<int>(g_pp.queue, 0x1228), "pop-up: and then nothing is put there");
    }
    {
        bool same = true, untouched = true, counts = true;
        for (int wait : {0, 3, 60}) {
            static BYTE before[sizeof(g_pp.likes)];
            g_popup = {}, g_popup.on = true;
            PpFresh(g_pp, 0x3D7D1EE8, wait, 1200, 34), PpFresh(g_pp_game, 0x3D7D1EE8, wait, 1200, 34), memcpy(before, g_pp.likes, sizeof(before));
            const struct { uint32_t line; int amount; bool use; } given[] = {{0x3D7D1EE8, 5, false}, {0x2DE44310, 2, true}, {0x60D53A04, 700, false}, {0x3D7D1EE8, 1, false}};
            int64_t sum = 0;
            for (const auto& g : given) {
                PpUse(g_pp_game), PpGame(g.line, g.amount, g.use), PpUse(g_pp), ShowPopup(g.line, g.amount), sum += g.amount;
                same = same && !memcmp(g_pp.queue, g_pp_game.queue, sizeof(g_pp.queue));
            }
            untouched = untouched && !memcmp(before, g_pp.likes, sizeof(before));
            counts = counts && Rd<int64_t>(g_pp_game.likes, 0x28) == 34 + sum && Rd<int>(g_pp.queue, 0x1228) == (wait ? 1 : 4) && g_popup.shown == 4;
        }
        Check(same && Rd<int>(g_pp.queue, 0x1230), "pop-up: the game's own function for a like from an online player leaves the same in the pop-up, byte for byte, each time and when several come at once");
        Check(untouched && counts, "pop-up: that function adds to the player's real likes; ours leaves them, and all the rest there, as they are");
    }
    {
        g_popup = {}, g_popup.on = true;
        PpFresh(g_pp, 1, 0, 999999990, 4), PpFresh(g_pp_game, 1, 0, 999999990, 4);
        PpUse(g_pp_game), PpGame(1, 50, false), PpUse(g_pp), ShowPopup(1, 50);
        Check(!memcmp(g_pp.queue, g_pp_game.queue, sizeof(g_pp.queue)) && Rd<int64_t>(g_pp.queue, 0x30) == 5, "pop-up: at the most likes the game counts it stops where the game stops");
        g_popup = {}, g_popup.on = true, PpFresh(g_pp, 1, 0, 0, 0);
        for (int i = 0; i < 40; ++i) ShowPopup(1, 1);
        Check(Rd<int>(g_pp.queue, 0x1228) == 32 && g_popup.shown == 32 && g_popup.full == 8 && g_popup.given == 32 && !Rd<uint64_t>(g_pp.queue, 0x1238), "pop-up: when its 32 places are taken nothing is written past them");
        ShowPopup(1, 0), ShowPopup(1, -4);
        Check(g_popup.full == 8 && g_popup.shown == 32, "pop-up: no likes, no pop-up");
        g_popup = {}, g_popup.on = true;
        bool quiet = true;
        for (int i = 0; i < 5; ++i) {
            PpFresh(g_pp, 1, 0, 0, 0), PpUse(g_pp);
            if (i == 0) SetGlobal(kFeedHolder, nullptr);
            if (i == 1) SetGlobal(kLikes, nullptr);
            if (i == 2) Put(g_pp.holder, 0x10, 0);
            if (i == 3) Put(g_pp.holder, 0xA8, 0);
            if (i == 4) Put(g_pp.feed, 0x28, 0);
            ShowPopup(1, 3), quiet = quiet && g_popup.no_place == i + 1 && !Rd<int>(g_pp.queue, 0x1228);
        }
        Check(quiet && !g_popup.dead && !g_popup.given, "pop-up: while the game has not made its display yet nothing is done");
        PpFresh(g_pp, 1, 0, 0, 0), PpUse(g_pp), Put(g_pp.likes, 0x18, 0), ShowPopup(1, 3);
        Check(g_popup.shown == 1 && Rd<int>(g_pp.queue, 0x3C) == 0, "pop-up: without the game's waiting time it comes at once, as in the game");
    }
    {
        const uint32_t stands[] = {0x17A5130, 0x14FC1F0, 0x14FC050, 0x14FBEC0, 0x14FC190, 0x14FBFF0, 0x159ED10, 0x159ED70, 0x78C270, 0xEC930, 0xA42C0, 0xA4100, 0x787E80, 0xA38A0, 0xA3660, 0x267E20, 0x783E30};
        const void* const with[] = {reinterpret_cast<const void*>(&PpSound), reinterpret_cast<const void*>(&PpMove), reinterpret_cast<const void*>(&PpMove), reinterpret_cast<const void*>(&PpPlay), reinterpret_cast<const void*>(&PpDone), reinterpret_cast<const void*>(&PpMove),
                                    reinterpret_cast<const void*>(&PpOpen), reinterpret_cast<const void*>(&PpClose), reinterpret_cast<const void*>(&PpFade), reinterpret_cast<const void*>(&PpDigits), reinterpret_cast<const void*>(&PpTotal), reinterpret_cast<const void*>(&PpSet),
                                    reinterpret_cast<const void*>(&PpText), reinterpret_cast<const void*>(&PpFree), reinterpret_cast<const void*>(&PpJoin), reinterpret_cast<const void*>(&PpFirst), reinterpret_cast<const void*>(&PpPicture)};
        BYTE code[17][14];
        for (int i = 0; i < 17; ++i) memcpy(code[i], img + stands[i], 14), StandIn(stands[i], with[i]);
        static BYTE widget[64][0x200], settings[0x300], kinds[16 * 16], pictures[0x100], table[0x100], one_picture[0x40];
        SetGlobal(0x623EBF8, pictures), Put(pictures, 0xD0, reinterpret_cast<uint64_t>(pictures)), Put(pictures, 0x68, reinterpret_cast<uint64_t>(table)), Put(table, 0x20, reinterpret_cast<uint64_t>(one_picture)), Put(one_picture, 0x28, 0x7777);
        const auto play = [&](int amount, int frames) {
            memset(g_pp_hud, 0, sizeof(g_pp_hud)), memset(widget, 0, sizeof(widget)), g_pp_sounds = g_pp_moves = g_pp_opened = g_pp_closed = 0, g_pp_more = g_pp_total = -1, g_pp_picture = nullptr;
            for (int i = 0; i < 64; ++i)
                if (0x100 + i * 8 < 0x218) Put(g_pp_hud, 0x100 + static_cast<size_t>(i) * 8, reinterpret_cast<uint64_t>(widget[i]));
            Put(g_pp_hud, 0x168, 0), Put(g_pp_hud, 0x100, 0), Put(widget[5], 0x120, reinterpret_cast<uint64_t>(settings));
            const int mid = 10, big = 100, room = 13;
            memcpy(settings + 0x1E0, &mid, 4), memcpy(settings + 0x1E4, &big, 4), Put(g_pp_hud, 8, reinterpret_cast<uint64_t>(settings)), Put(g_pp_hud, 0xB8, reinterpret_cast<uint64_t>(g_pp.queue)), Put(g_pp_hud, 0xC0, reinterpret_cast<uint64_t>(settings));
            memcpy(g_pp_hud + 0x254, &room, 4), Put(g_pp_hud, 0x258, reinterpret_cast<uint64_t>(kinds));
            const float each = 1 / 30.f, moment = 0.2f;
            memcpy(g_pp_hud + 0xEC, &each, 4);
            for (int at : {0x244, 0x248, 0x24C}) memcpy(g_pp_hud + at, &moment, 4);
            g_popup = {}, g_popup.on = true, PpFresh(g_pp, 0x3D7D1EE8, 6, 1000, 0), PpUse(g_pp);
            if (amount) ShowPopup(0x3D7D1EE8, amount);
            BYTE frame[0x20] = {};
            const float step = 1 / 60.f;
            memcpy(frame + 0x10, &step, 4);
            int first = -1;
            for (int i = 0; i < frames; ++i) {
                Call<void>(0x1637510, static_cast<BYTE*>(g_pp_hud), static_cast<BYTE*>(frame));
                if (g_pp_sounds && first < 0) first = i;
            }
            return first;
        };
        const auto heard = [](uint32_t which) { int n = 0; for (int i = 0; i < g_pp_sounds; ++i) n += g_pp_sound[i] == which; return n; };
        const int first = play(5, 300);
        const bool once = heard(0x220) == 1, ticks = heard(0x218) + heard(0x21C) >= 1;
        if (!once || !ticks || first <= 0 || g_pp_total != 1005) printf("  pop-up: first sound at %d, %d sounds (first %X), moves %d, opened %d, closed %d, more %lld, total %lld, state %d, left %d\n", first, g_pp_sounds, g_pp_sound[0], g_pp_moves, g_pp_opened, g_pp_closed, g_pp_more, g_pp_total, Rd<int>(g_pp_hud, 0xD4), Rd<int>(g_pp.queue, 0x1228));
        Check(once && ticks && first > 0 && first < 60, "pop-up: the game's own pop-up opens for it and plays its sound for a few likes, once, and the sound while it counts");
        Check(g_pp_opened == 1 && g_pp_moves > 10 && g_pp_picture == reinterpret_cast<const void*>(uint64_t{0x7777}), "pop-up: with its icon and its movement");
        Check(g_pp_more == 5 && g_pp_total == 1005, "pop-up: it shows how many came, and counts up to the real likes and those");
        Check(g_pp_closed >= 1 && !Rd<int>(g_pp.queue, 0x1228) && !Rd<int>(g_pp_hud, 0xD4) && Rd<int64_t>(g_pp.likes, 0x20) == 1000 && !Rd<int64_t>(g_pp.likes, 0x28), "pop-up: then it closes, its place is free again, and the real likes are still what they were");
        play(50, 300);
        const bool middle = heard(0x224) == 1 && !heard(0x220);
        play(500, 300);
        Check(middle && heard(0x228) == 1, "pop-up: many likes and very many have their own sounds, as in the game");
        play(0, 120);
        Check(!g_pp_sounds && !g_pp_opened, "pop-up: without a like it stays closed and silent");
        for (int i = 0; i < 17; ++i) PutBack(img + stands[i], code[i], 14);
    }
    {
        static char said[1000];
        const auto log_was = g_log_now;
        const auto say = [] { said[0] = 0, LogPopup(); };
        g_log_now = [](const char* f, ...) { va_list v; va_start(v, f), _vsnprintf_s(said, _TRUNCATE, f, v), va_end(v); };
        g_popup = {}, g_popup.on = true, g_popup.shown = 3, say();
        bool good = strstr(said, "shown 3") && !strstr(said, "OFF");
        PpFresh(g_pp, 1, 0, 0, 0), PpUse(g_pp), Put(g_pp.holder, 0xA8, 0x10), ShowPopup(1, 2), say();
        good = good && g_popup.dead && g_popup.shown == 3 && strstr(said, "OFF AFTER A FAULT");
        PpFresh(g_pp, 1, 0, 0, 0), ShowPopup(1, 2);
        good = good && g_popup.shown == 3 && !Rd<int>(g_pp.queue, 0x1228);
        g_popup = {}, say(), good = good && strstr(said, "DIFFERENT CODE");
        g_log_now = log_was;
        Check(good, "pop-up: after a fault only this is off, and the log says so");
        const bool title_was = g_echo.on_title;
        g_popup.given = 9, g_echo.on_title = true, OwnerStep(false), g_echo.on_title = title_was;
        Check(!g_popup.given, "pop-up: on the title screen it starts counting anew, so another save's number is not mixed in");
    }
    for (int i = 0; i < 6; ++i) SetGlobal(globals[i], Rd<void*>(kept[i], 0));
    g_popup = was;
}
