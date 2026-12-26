#pragma once

static BYTE* MlrThing(uint32_t table, size_t n, uint64_t id = 0) {
    static uint64_t next = 0x900000;
    BYTE* const o = static_cast<BYTE*>(calloc(1, n));
    const int users = 1;
    return Put(o, 0, reinterpret_cast<uint64_t>(g_img + table)), Put(o, 0x10, id ? id : ++next), memcpy(o + 8, &users, 4), o;
}
static void MlrList(BYTE* o, int at, std::initializer_list<BYTE*> what) {
    BYTE** const l = static_cast<BYTE**>(calloc(what.size() + 1, 8));
    int n = 0;
    for (BYTE* w : what) l[n++] = w;
    memcpy(o + at, &n, 4), memcpy(o + at + 4, &n, 4), Put(o, static_cast<size_t>(at) + 8, reinterpret_cast<uint64_t>(l));
}
static BYTE* g_mlr_control = nullptr;
static BYTE* MlrPress(int function, uint32_t calls, int kind, BYTE tag) {
    BYTE *const press = MlrThing(kPressTable, 0xD0), *const does = MlrThing(kDoesTable, 0x40), *const record = MlrThing(0x3400268, 0x60);
    memcpy(press + 0x60, &function, 4), Put(record, 0x30, reinterpret_cast<uint64_t>(g_img + calls)), memcpy(record + 0x50, &kind, 4);
    Put(does, 0x20, reinterpret_cast<uint64_t>(g_mlr_control)), Put(does, 0x30, reinterpret_cast<uint64_t>(record)), does[0x38] = tag, MlrList(press, 0x38, {does});
    return press;
}
static BYTE* MlrKind(int broken = 0) {
    BYTE* const d = MlrThing(kLineTable, 0x250);
    if (broken == 1) MlrList(d, 0x188, {MlrPress(46, 0x160E830, 2, 0)});
    else if (broken == 2) MlrList(d, 0x188, {MlrPress(46, 0x160E830, 2, 0), MlrPress(19, kMlnOverLine, 0, 1), MlrPress(16, 0x160E830, 2, 0)});
    else MlrList(d, 0x188, {MlrPress(46, 0x160E830, 2, 0), MlrPress(19, kMlnOverLine, 0, 1)});
    return d;
}
static void* g_mlr_table[0x80];
static void MlrWears(int i, BYTE* kind) {
    BYTE* const e = g_msr_lines[i];
    const int none = 0, room = 64;
    Put(e, 0, reinterpret_cast<uint64_t>(g_mlr_table)), Put(e, 0x58, reinterpret_cast<uint64_t>(kind)), Put(e, 0xD0, reinterpret_cast<uint64_t>(calloc(64, 0x18))), memcpy(e + 0xD8, &none, 4), memcpy(e + 0xDC, &room, 4);
    for (int k = 0; k < CountAt(kind, 0x188); ++k) Call<void>(0x2303B90, e + 0xD0, &ListAt(kind, 0x188)[k], e);
}
static void MlrDress(BYTE* box) {
    static void* plain[1] = {reinterpret_cast<void*>(+[]() -> const void* { return g_img + 0x4513A50; })};
    for (int i = 0; i < Rd<int>(box, 0x20); ++i) Put(Rd<BYTE**>(box, 0x28)[i], 0, reinterpret_cast<uint64_t>(plain));
    memcpy(g_mlr_table, g_img + 0x3404C00, sizeof(g_mlr_table)), g_mlr_table[0x48 / 8] = reinterpret_cast<void*>(+[](BYTE* e) { return e; });
    g_mlr_control = MlrThing(0x32E3FA0, 0xD8, 0x7272);
    BYTE* const kind = MlrKind();
    for (int i = 0; i < 40; ++i) MlrWears(i, kind);
}
static int MlrClicks(int i) {
    const BYTE* const map = Rd<const BYTE*>(g_msr_lines[i], 0xD0);
    int n = 0;
    for (int k = 0; k < Rd<int>(g_msr_lines[i], 0xDC); ++k) n += Rd<int>(map, static_cast<size_t>(k) * 0x18 + 0x10) && map[k * 0x18 + 8] && Rd<int>(Rd<BYTE*>(map, static_cast<size_t>(k) * 0x18), 0x60) == 16;
    return n;
}
static bool MlrAllOne(int from, int to) {
    for (int i = from; i < to; ++i)
        if (MlrClicks(i) != 1) return false;
    return true;
}
static int g_mlr_refuses = -1, g_mlr_overs = 0;
static void MlrOver(BYTE* page, BYTE* line) {
    const int i = static_cast<int>((line - g_msr_lines[0]) / 0x100);
    ++g_mlr_overs;
    if (page == g_msr_page && !Rd<uint64_t>(g_msr_layers, 0x48) && i != g_mlr_refuses && MsrListNow(page) && i < MsrLineCount(nullptr) && i != g_msr_light) MsrMove(i);
    Put(g_mn_sounds, 0x40, 0), g_mn_sounds[0x48] = 1;
}
enum : int { kMlrNotTaken = -1, kMlrSilent = 0, kMlrAccept = 0xACC, kMlrRefused = 0x2E0 };
static int g_mlr_heard = 0;
static void MlrClick(int i, int function = 16) {
    void *const owner = Rd<void*>(g_mn_owner, 0x40), *const is = Rd<void*>(g_msr_page, 0x58);
    Put(g_mn_owner, 0x40, reinterpret_cast<uint64_t>(g_msr_page)), Put(g_msr_page, 0x58, reinterpret_cast<uint64_t>(g_mlr_control));
    Put(g_mn_sounds, 0x40, 0), g_mn_sounds[0x48] = 0;
    bool taken = false;
    const BYTE* const map = Rd<const BYTE*>(g_msr_lines[i], 0xD0);
    for (int k = 0; k < Rd<int>(g_msr_lines[i], 0xDC); ++k) {
        const BYTE* const press = Rd<int>(map, static_cast<size_t>(k) * 0x18 + 0x10) ? Rd<const BYTE*>(map, static_cast<size_t>(k) * 0x18) : nullptr;
        if (press && Rd<int>(press, 0x60) == function) taken = true, reinterpret_cast<void (*)(const BYTE*, BYTE*, void*, void*)>(g_img + 0x23262D0)(ListAt(press, 0x38)[0], g_mn_event, g_msr_lines[i], nullptr);
    }
    Put(g_mn_owner, 0x40, reinterpret_cast<uint64_t>(owner)), Put(g_msr_page, 0x58, reinterpret_cast<uint64_t>(is));
    g_mlr_heard = g_mn_sounds[0x48] ? static_cast<int>(Rd<uint64_t>(g_mn_sounds, 0x40)) : taken ? kMlrAccept : kMlrNotTaken;
    Put(g_mn_sounds, 0x40, 0), g_mn_sounds[0x48] = 0;
}
static int MlrIcon(int i) { return MsrYes(MsrLine(g_msr_control[0x38], i), 0x6112FB04); }

struct MlrEl { BYTE b[0x200]; };
static MlrEl g_mlr_el[160];
static int g_mlr_els = 0;
static BYTE* MlrEl_(std::initializer_list<BYTE*> in, void* table = nullptr, BYTE* from = nullptr) {
    BYTE* const e = g_mlr_el[g_mlr_els++].b;
    memset(e, 0, 0x200), MlrList(e, 0x20, in), e[0xC0] = 1, Put(e, 0, reinterpret_cast<uint64_t>(table)), Put(e, 0x58, reinterpret_cast<uint64_t>(from));
    for (BYTE* c : in) Put(c, 0x30, reinterpret_cast<uint64_t>(e));
    return e;
}
static BYTE *g_mlr_part[8][5], *g_mlr_other[8][5];
static BYTE* MlrTabs(int many, int odd = -1) {
    static void* head[1] = {reinterpret_cast<void*>(+[]() -> const void* { return g_img + 0x45141E0; })};
    static void* tab[1] = {reinterpret_cast<void*>(+[]() -> const void* { return g_img + 0x4513A50; })};
    static BYTE* const words = MlrThing(kTextTable, 0x250);
    BYTE* const h = MlrEl_({}, head);
    BYTE** const l = static_cast<BYTE**>(calloc(8, 8));
    for (int t = 0; t < many; ++t) {
        for (int k = 0; k < 5; ++k) g_mlr_other[t][k] = MlrEl_({}), g_mlr_part[t][k] = k == 4 ? MlrEl_({MlrEl_({}, nullptr, words)}) : MlrEl_({});
        BYTE **const p = g_mlr_part[t], **const o = g_mlr_other[t];
        BYTE* const named = t == odd ? MlrEl_({p[0], p[1], p[2], p[3], p[4], MlrEl_({})}) : MlrEl_({p[0], p[1], p[2], p[3], p[4]});
        l[t] = MlrEl_({named, MlrEl_({o[0], o[1], o[2], o[3], o[4]})}, tab), Put(l[t], 0x30, reinterpret_cast<uint64_t>(h));
    }
    return memcpy(h + 0x20, &many, 4), Put(h, 0x28, reinterpret_cast<uint64_t>(l)), MlrEl_({MlrEl_({}, tab), h});
}
static bool MlrBlue(int many, std::initializer_list<int> blue) {
    for (int t = 0; t < many; ++t) {
        bool want = false;
        for (int b : blue) want = want || b == t;
        for (int k = 0; k < 5; ++k)
            if (g_mlr_part[t][k][0xC0] != (k == 0 || k == 3 ? want : 1) || !g_mlr_other[t][k][0xC0]) return false;
    }
    return true;
}
static const void* MlrIconOf(int t) {
    const MsrNode* const n = MsrFind(MsrFind(g_msr_config, 0x39927D90, t), 0x294C5442);
    return n && n->kind == 5 ? Rd<const void*>(n->value, 0) : nullptr;
}
static constexpr MscSource kMlrSource = {&MsrRows, &MsrPressed, 2, {"LAN", "Online"}, {kIconDisplay, kIconGlobe}};
static constexpr MscSource kMlrBubble = {&MsrRows, &MsrPressed, 2, {"LAN", "Online"}, {kIconDisplay, kIconLanguage}};
static bool MlrBreaks(int, uint32_t) { return *reinterpret_cast<volatile int*>(8) = 1, false; }
static constexpr MscSource kMlrBad = {&MsrRows, &MlrBreaks, 2, {"LAN", "Online"}, {kIconDisplay, kIconLanguage}};
static constexpr MscSource kMlrOne = {&MsrRows, &MsrPressed, 1, {"Players"}, {kIconGame}};

static void PageLooksRehearsal(BYTE* img) {
    BYTE over_was[14];
    memcpy(over_was, img + 0x160FC60, 14), StandIn(0x160FC60, MsrFn(&MlrOver));
    const uint32_t hash = _mm_crc32_u8(0, 0x21) | 0x80000000u;
    memcpy(g_msr_entry + 0x10, &hash, 4);
    BYTE* const tabs_was = Rd<BYTE*>(g_msr_page, 0xD8);
    const MscSource *const title_was = g_msc.source, *const game_was = g_msc.in_game;
    const auto open = [&](const MscSource* from) { g_msc.dead = 0, g_msc.missed = 0, MscFrom(from, nullptr), MnRun(g_mp.line[kMpOpen], 46), MsrFrame(), MsrFrame(), MsrFrame(); return g_msc.ours && g_msc.seen; };
    const auto shut = [&] { MsrDo(0x160EBA0); };
    const auto frames = [](int n) { while (n--) MsrFrame(); };
    const auto box = [&](BYTE* b) { Put(b, 0x30, reinterpret_cast<uint64_t>(Rd<BYTE*>(tabs_was, 0x30))), Put(g_msr_page, 0xD8, reinterpret_cast<uint64_t>(b)); };
    const auto pressed = [&](int i) { g_msr_pressed = g_msr_nothing = 0, MlrClick(i); return g_msr_pressed == 1 ? g_msr_pressed_id : 0u; };
    BYTE* const usual = MlrKind();
    for (int i = 0; i < 40; ++i) MlrWears(i, usual);
    g_mln = {}, MlnPrepare();
    g_mln.can[kMlnClick] = true;
    MsrGames({{61, "A"}, {62, "B"}, {63, "C"}});

    open(&kMlrSource);
    const bool no_icon = MsrSays(0, {"=Bar", "A", "B", "C"}) && !MlrIcon(0) && !MlrIcon(1) && !MlrIcon(2) && !MlrIcon(3);
    const bool hangs = MlrAllOne(0, 4) && !MlrClicks(4);
    frames(100);
    const bool one = MlrAllOne(0, 4);
    MsrGames({{61, "A"}, {62, "B"}, {63, "C"}, {64, "D"}}), frames(3);
    Check(no_icon && hangs && one && MlrAllOne(0, 5) && !MlrIcon(4) && g_mln.mades == 1, "page: the arrow icon is gone from every line, and each line has one click of the mouse of its own, also a line that comes later and after a hundred steps");
    MsrMove(1), g_mlr_overs = 0;
    const bool takes = pressed(3) == 63 && g_msr_light == 3 && g_mlr_overs == 1, sounds = g_mlr_heard == kMlrAccept;
    Check(takes && sounds && pressed(3) == 63 && pressed(1) == 61, "page: a click anywhere on a line moves the light there and presses that line once, with the sound of a press");
    MsrGames({{61, "A"}, {63, "C"}, {64, "D"}}), frames(2), MsrMove(1), g_mlr_refuses = 0;
    const bool bar = !pressed(0) && g_msr_light == 1 && g_mlr_heard == kMlrSilent, grey = MsrSays(0, {"=Bar", "A", "-B", "C", "D"}) && !pressed(2) && g_msr_nothing == 1 && g_mlr_heard == kMlrRefused;
    g_mlr_refuses = -1, MsrMove(1), Put(g_msr_layers, 0x48, 1);
    const bool asked = !pressed(3) && g_mlr_heard == kMlrSilent;
    Put(g_msr_layers, 0x48, 0);
    Check(bar && grey && asked && g_msr_light == 1, "page: a click on a bar, on a grey line, or while a question is open presses nothing, never the line that has the light, and does not sound like a press");
    g_msr_control[0x9F] = 1;
    const bool closing = !pressed(3) && !g_msr_nothing && g_mlr_heard != kMlrAccept;
    g_msr_control[0x9F] = 0, shut(), MsrRealOpens(1);
    const bool at_once_not = !pressed(1) && g_mlr_heard == kMlrNotTaken;
    frames(2), MsrMove(1), g_mlr_overs = g_msr_real_presses = 0;
    const bool his = at_once_not && !pressed(3) && !g_msr_nothing && !g_mlr_overs && !g_msr_real_presses && g_msr_light == 1 && g_mlr_heard == kMlrNotTaken;
    MlrClick(3, 19);
    const bool over = g_mlr_overs == 1 && g_msr_light == 3 && !g_msr_real_presses && g_mlr_heard == kMlrSilent;
    MsrLeave(g_msr_control);
    Check(closing && his && over, "page: our click does nothing and has no sound while the page closes; in his own Options a click on a line is not even taken, as without the mod");

    MsrGames({{61, "A"}, {62, "B"}, {63, "C"}}), open(&kMlrSource), MsrMove(1);
    const auto later = [](int i) { g_msc.list[0].since[i] -= g_echo.freq; };
    MsrGames({{61, "A"}, {62, "B"}, {70, "New"}}), MsrFrame();
    const bool taken_over = MsrSays(0, {"=Bar", "A", "B", "New"}) && !pressed(3) && g_msr_nothing == 1 && g_mlr_heard == kMlrRefused;
    later(3);
    const bool then_yes = pressed(3) == 70;
    MsrMove(1), MsrGames({{61, "A"}, {62, "B"}}), frames(3), MsrGames({{61, "A"}, {62, "B"}, {71, "Newer"}}), MsrFrame();
    const bool after_a_gap = !pressed(3) && g_msr_nothing == 1;
    MsrGames({{61, "A"}, {62, "B"}, {71, "Newer"}, {72, "More"}}), frames(2);
    const bool never_used = pressed(4) == 72;
    MsrTab(1), MsrFrame(), MsrTab(0), MsrFrame();
    const bool anew = pressed(1) == 61;
    Check(taken_over && then_yes && after_a_gap && never_used && anew, "page: a game that has just come to the last place, where another one stood, is not joined by a click meant for that one; a moment later it is");

    MsrDraw(), g_msr_breaks = true, MsrDraw();
    const bool at_once_his = g_msc.dead && !g_msc.ours && !pressed(1) && !g_msr_nothing && g_mlr_heard != kMlrAccept;
    MsrStep();
    const bool his_again = !pressed(1) && g_mlr_heard == kMlrNotTaken && !pressed(2) && g_mlr_heard == kMlrNotTaken;
    g_msr_breaks = false, MsrLeave(g_msr_control), open(&kMlrBad);
    MlrClick(1);
    const bool press_breaks = g_msc.dead && g_mlr_heard == kMlrSilent;
    MsrStep(), MsrLeave(g_msr_control);
    Check(at_once_his && his_again && press_breaks, "page: after an error the page is his Options, and a click on a line there is not taken, as without the mod; a press that breaks has no sound");

    BYTE *const other = MlrKind(), *const without = MlrKind(1), *const has_one = MlrKind(2);
    MsrGames({{61, "A"}, {62, "B"}, {63, "C"}, {64, "D"}, {65, "E"}}), MlrWears(2, other), MlrWears(3, without), MlrWears(4, has_one), open(&kMlrSource), frames(50);
    const bool two_kinds = g_mln.mades == 4 && MlrAllOne(0, 3) && MlrAllOne(4, 6) && !MlrClicks(3) && Rd<int>(other, 8) == 2 && Rd<int>(Rd<BYTE*>(g_msr_lines[1], 0x58), 8) == 2;
    Check(two_kinds && !MlrIcon(1) && !MlrIcon(2) && MlrIcon(3) == 1 && MlrIcon(4) == 1 && !MlrIcon(5) && pressed(2) == 62 && pressed(5) == 65, "page: lines of two kinds each have one click; a line for which none can be made keeps the icon and the game's click, and none ever has two");
    shut();
    BYTE* const first = Rd<BYTE*>(g_msr_lines[1], 0x58);
    for (int i = 0; i < 40; ++i) MlrWears(i, MlrKind());
    MlrWears(1, first), g_msr_many = 0;
    for (int i = 0; i < 20; ++i) g_msr_games[g_msr_many++] = {200u + static_cast<uint32_t>(i), "Many"};
    open(&kMlrSource), frames(5);
    int icons = 0, own = 0, neither = 0;
    for (int i = 1; i <= 20; ++i) icons += MlrIcon(i) == 1, own += MlrClicks(i) == 1, neither += MlrIcon(i) != 1 && !MlrClicks(i);
    Check(g_mln.full && g_mln.mades == kMlnMade && icons && own && icons + own == 20 && !neither && !MlrIcon(1), "page: when there is no room for another kind of line, that line keeps the icon and the game's click");
    shut();
    for (int i = 0; i < 40; ++i) MlrWears(i, first);
    MsrGames({{61, "A"}, {62, "B"}});

    open(&kMlrSource), Put(g_msr_lines[2], 0x58, 0), frames(3);
    const bool waits = !MlrIcon(2);
    frames(40);
    const bool then = MlrIcon(2) == 1 && !MlrIcon(1);
    MlrWears(2, first), frames(2);
    const bool again = !MlrIcon(2) && MlrClicks(2) == 1;
    const uint64_t map = Rd<uint64_t>(g_msr_lines[2], 0xD0);
    Put(g_msr_lines[2], 0xD0, 8), MsrFrame(), Put(g_msr_lines[2], 0xD0, map), MsrFrame();
    Check(waits && then && again && g_mln.click_dead && !g_msc.dead && g_msc.ours && MlrIcon(1) == 1 && MlrIcon(2) == 1 && !pressed(1) && !g_msr_nothing && g_mlr_heard == kMlrNotTaken, "page: a line that cannot be reached has its icon again after a moment; after a fault all have it, our click is not taken any more and the page stays");
    shut(), g_mln.click_dead = 0;

    BYTE* const resource = MlrThing(kMscIcons, 0x520);
    static BYTE pictures[8][0x20];
    for (int i = 0; i < 8; ++i) Put(resource, 0x30 + static_cast<size_t>(i) * 0x10, reinterpret_cast<uint64_t>(pictures[i]));
    const auto focus = [](int t) { return MsrYes(MsrFind(g_msr_config, 0x39927D90, t), 0x7580A44C); };
    const auto says = [](int t, const char* w) { return !strcmp(MsrText(MsrFind(g_msr_config, 0x39927D90, t), 0x41E2ECB0), w); };
    const auto line_of = [](int four, int eight) { return MsrYes(g_msr_config, 0x1FBAED3F) == four && MsrYes(g_msr_config, 0x52F922EF) == eight && !MsrYes(g_msr_config, 0x7E819DC8); };
    Put(g_msr_data, 0xB8, reinterpret_cast<uint64_t>(resource)), g_mlr_els = 0, box(MlrTabs(8));
    open(&kMlrBubble);
    const bool names = focus(0) == 1 && focus(1) == 1 && says(0, "LAN") && says(1, "Online") && MlrBlue(2, {0}) && line_of(0, 1);
    MsrTab(1), frames(2);
    const bool moved = focus(0) == 1 && focus(1) == 1 && MlrBlue(2, {1}) && MlrBlue(1, {});
    if (!names || !moved) printf("      (%d %d: %d %d %d, shown %d %d %d %d, %s)\n", names, moved, focus(0), focus(1), line_of(0, 1), g_mlr_part[0][0][0xC0], g_mlr_part[0][3][0xC0], g_mlr_part[1][0][0xC0], g_mlr_part[1][3][0xC0], MsrText(MsrFind(g_msr_config, 0x39927D90, 1), 0x41E2ECB0));
    Check(names && moved, "page: both tabs say their names, only the chosen one is blue, and the thin line under them is the short one");
    Check(MlrIconOf(0) == pictures[3] && MlrIconOf(1) == pictures[5], "page: LAN has the monitor and Online the speech bubble, from the page's own resource");
    g_msr_stuck = true, shut(), frames(3);
    const bool fades = MlrBlue(2, {1}) && g_mln.bare;
    g_msr_stuck = false, reinterpret_cast<uint64_t (*)(BYTE*)>(Rd<void*>(img, kMscControl + 0x30))(g_msr_control), MsrStep();
    const bool still = MlrBlue(2, {1});
    MsrRealOpens(1);
    const bool at_once = MlrBlue(8, {0, 1, 2, 3, 4, 5, 6, 7}) && !g_mln.bare;
    frames(3);
    Check(fades && still && at_once && MlrBlue(8, {0, 1, 2, 3, 4, 5, 6, 7}), "page: the tabs stay as ours while it fades out, and are the game's own again the moment his Options opens, and stay so");
    MsrLeave(g_msr_control);
    open(&kMlrOne);
    Check(focus(0) == 1 && MlrBlue(8, {0, 1, 2, 3, 4, 5, 6, 7}) && line_of(1, 0) && MlrIconOf(0) == pictures[0], "page: the one tab of the players has the smiley, is blue, and has the line of the game's smallest number");
    shut(), open(&kMlrBubble), g_msr_breaks = true, frames(2);
    const bool broken = g_msc.dead && MlrBlue(8, {0, 1, 2, 3, 4, 5, 6, 7});
    g_msr_breaks = false, MsrLeave(g_msr_control);
    open(&kMlrBubble), MsrTab(1), frames(2);
    BYTE** const heads = Rd<BYTE**>(Rd<BYTE**>(Rd<BYTE*>(g_msr_page, 0xD8), 0x28)[1], 0x28);
    BYTE* const second = Rd<BYTE**>(heads[1], 0x28)[0];
    BYTE* const parts = Rd<BYTE*>(second, 0x28);
    Put(second, 0x28, 8), MsrStep(), Put(second, 0x28, reinterpret_cast<uint64_t>(parts));
    frames(3);
    Check(broken && g_mln.tabs_dead && !g_msc.dead && MlrBlue(8, {0, 1, 2, 3, 4, 5, 6, 7}) && focus(0) == 0 && focus(1) == 1 && line_of(1, 0), "page: after an error of the page or of the tabs the blue is given back and the tabs are as they were before");
    shut(), g_mln.tabs_dead = 0;
    BYTE* const first_half = Rd<BYTE**>(heads[0], 0x28)[0];
    const uint64_t first_parts = Rd<uint64_t>(first_half, 0x28);
    open(&kMlrBubble), frames(2);
    const bool hidden = MlrBlue(2, {0});
    Put(first_half, 0x28, 8), frames(3);
    const bool other_one = hidden && MlrBlue(2, {0, 1}) && g_mln.tabs_dead;
    g_fault_code = 0, frames(20);
    const bool tries_again = g_fault_code != 0;
    frames(80), g_fault_code = 0, frames(1500);
    const bool gives_up = tries_again && !g_fault_code;
    shut(), MsrRealOpens(1), frames(3), Put(first_half, 0x28, first_parts), frames(20);
    Check(other_one && gives_up && !g_mln.bare && MlrBlue(8, {0, 1, 2, 3, 4, 5, 6, 7}), "page: one broken tab does not keep the blue from the others; it is tried again a few times, and anew when a page opens");
    MsrLeave(g_msr_control), g_mln.tabs_dead = 0;
    const auto count = [&](int t, int n) { memcpy(Rd<BYTE**>(heads[t], 0x28)[0] + 0x20, &n, 4); };
    open(&kMlrBubble), frames(2), count(1, 4), shut(), MsrRealOpens(1);
    const bool not_yet = g_mln.bare && MlrBlue(1, {0}) && !g_mlr_part[1][0][0xC0];
    count(1, 5), frames(20);
    const bool whole = !g_mln.bare && MlrBlue(8, {0, 1, 2, 3, 4, 5, 6, 7});
    MsrLeave(g_msr_control), open(&kMlrBubble), frames(2), count(0, 4), frames(2);
    const bool shown = MlrBlue(2, {0, 1}) && focus(0) == 1 && focus(1) == 0;
    count(0, 5), frames(2);
    const bool hides_again = MlrBlue(2, {0}) && focus(1) == 1;
    count(1, 4), frames(2), count(1, 5), count(0, 4), frames(10);
    const bool in_ours = MlrBlue(2, {0, 1}) && focus(1) == 0;
    count(0, 5), frames(2);
    Check(not_yet && whole && shown && hides_again && in_ours && MlrBlue(2, {0}) && focus(1) == 1 && !g_mln.tabs_dead, "page: a tab that is not whole yet when the blue is given back gets it as soon as it is");
    shut();
    g_mlr_els = 0, box(MlrTabs(2, 1)), open(&kMlrBubble), frames(40);
    Check(MlrBlue(2, {0, 1}) && focus(0) == 1 && focus(1) == 0 && line_of(1, 0) && g_mln.tabs_told, "page: tabs that are built in another way are left alone");
    shut();

    MsrNode* const n0 = MsrFind(MsrFind(g_msr_config, 0x39927D90, 0), 0x294C5442);
    const auto forget = [&] { for (int t = 0; t < 2; ++t) if (MsrNode* const n = MsrFind(MsrFind(g_msr_config, 0x39927D90, t), 0x294C5442)) memset(n->value, 0, 8); };
    g_mlr_els = 0, box(MlrTabs(2)), forget(), Put(resource, 0, reinterpret_cast<uint64_t>(img + kMscIcons + 8)), open(&kMlrBubble);
    const bool strange = !MlrIconOf(0) && !MlrIconOf(1) && says(0, "LAN");
    shut(), Put(g_msr_data, 0xB8, 0), open(&kMlrBubble);
    const bool none = !MlrIconOf(0) && !g_mln.icon_dead && !g_msc.dead;
    shut(), Put(g_msr_data, 0xB8, reinterpret_cast<uint64_t>(resource)), Put(resource, 0, reinterpret_cast<uint64_t>(img + kMscIcons));
    Check(n0 && strange && none, "page: without the page's own resource no icon is written, and nothing breaks");
    BYTE *const globe = MlrThing(0x3400110, 0x40, 0x6D42ADD67536BDCF), *const values = MlrThing(0x33010A8, 0x440), *const data = MlrThing(0x340BAD0, 0x60, 0x7F48DED8B3E8D316), *const layer = MlrThing(0x3402E88, 0x60, 0x4746A836C3FC0A4A);
    BYTE *const panel = MlrThing(0x317F2D8, 0x230), *const page_of = MlrThing(0x3400308, 0x60), *const root = MlrThing(0x317F2D8, 0x230, 0x774AF68EB73AA82C), *const empty = MlrThing(0x3400308, 0x60);
    Put(values, 0xC0, reinterpret_cast<uint64_t>(globe)), Put(data, 0x38, reinterpret_cast<uint64_t>(values)), MlrList(layer, 0x38, {panel, data}), MlrList(panel, 0x210, {layer}), MlrList(page_of, 0x48, {panel}), MlrList(root, 0x210, {empty, page_of});
    BYTE* const all_pages = MlrEl_({}, nullptr, root);
    const auto up_was = Rd<uint64_t>(tabs_was, 0x30);
    BYTE* const steps = MlrEl_({});
    Put(steps, 0x30, reinterpret_cast<uint64_t>(all_pages));
    const auto now = [&](const void* want) { forget(), g_msc.word[0] = 0, open(&kMlrSource), Put(Rd<BYTE*>(g_msr_page, 0xD8), 0x30, up_was); const bool is = MlrIconOf(1) == want && MlrIconOf(0) == pictures[3] && !g_mln.globe_dead; shut(); return is; };
    const auto under = [&] { Put(Rd<BYTE*>(g_msr_page, 0xD8), 0x30, reinterpret_cast<uint64_t>(steps)); };
    const bool not_there = now(pictures[5]);
    under();
    const bool found = now(globe);
    int bubbles = 0;
    BYTE* const link[] = {root, page_of, panel, layer, data, values, globe};
    for (BYTE* o : link) {
        const int at = o == root || o == layer || o == data || o == globe ? 0x10 : 0;
        o[at] ^= 1, under(), bubbles += now(pictures[5]), o[at] ^= 1;
    }
    Put(data, 0x38, 8), under();
    forget(), open(&kMlrSource), Put(Rd<BYTE*>(g_msr_page, 0xD8), 0x30, up_was);
    const bool faulted = g_mln.globe_dead && MlrIconOf(1) == pictures[5] && !g_msc.dead && !g_mln.icon_dead;
    shut(), g_mln.globe_dead = 0;
    Check(not_there && found && bubbles == 7 && faulted, "page: Online has the globe when every step of the way to it is the known one, and else the speech bubble");

    g_mln = {}, PutBack(img + 0x160FC60, over_was, 14), MlnPrepare();
    bool alone = g_mln.can[0] && g_mln.can[1] && g_mln.can[2];
    for (const MlnKnown& k : kMlnKnown) {
        BYTE was[8];
        memcpy(was, img + k.at, k.n), was[k.n - 1] ^= 1, PutBack(img + k.at, was, k.n), MlnPrepare(), was[k.n - 1] ^= 1, PutBack(img + k.at, was, k.n);
        for (int p = 0; p < kMlnParts; ++p) alone = alone && g_mln.can[p] == (p != k.part);
    }
    MlnPrepare(), StandIn(0x160FC60, MsrFn(&MlrOver)), g_mln.can[0] = g_mln.can[1] = g_mln.can[2] = false;
    for (int i = 0; i < 40; ++i) MlrWears(i, first);
    forget(), open(&kMlrBubble), MsrTab(0), frames(3);
    Check(alone && MlrIcon(1) == 1 && MlrIcon(2) == 1 && !MlrClicks(1) && focus(1) == 0 && line_of(1, 0) && !MlrIconOf(0) && MsrSays(0, {"=Bar", "A", "B"}), "page: a byte of the game that differs keeps only that part out; with all three out the page is as it was before");
    shut();

    Put(g_msr_page, 0xD8, reinterpret_cast<uint64_t>(tabs_was)), Put(g_msr_data, 0xB8, 0), PutBack(img + 0x160FC60, over_was, 14);
    g_mln = {}, MlnPrepare(), g_msc.dead = 0, g_msc.missed = 0, MscFrom(title_was, game_was), MsrGames({}), memset(g_msr_entry + 0x10, 0, 4);
}
