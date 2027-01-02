#pragma once

static char g_pg_feed[16][160];
static int g_pg_fed = 0;
static void PgShow(const char** text) { _snprintf_s(g_pg_feed[g_pg_fed++ % 16], _TRUNCATE, "%s", *text); }
static void PgFree(const BYTE**) {}
static int PgFed(const char* what) { int n = 0; for (int i = 0; i < g_pg_fed && i < 16; ++i) n += !strcmp(g_pg_feed[i], what); return n; }
static BYTE g_pg_holder[0x20], g_pg_menu[0x100], g_pg_map[4 * 0x18];
static bool PgCoop(const char* text) {
    wchar_t path[MAX_PATH * 2], folder[MAX_PATH * 2];
    if (!PairPath(path, ARRAYSIZE(path))) return false;
    wcscpy_s(folder, path), *wcsrchr(folder, L'\\') = 0;
    if (!text) return DeleteFileW(path), RemoveDirectoryW(folder), true;
    CreateDirectoryW(folder, nullptr);
    FILE* out = nullptr;
    if (_wfopen_s(&out, path, L"wb") || !out) return false;
    fputs(text, out), fclose(out);
    return true;
}

static void PgOpen(std::initializer_list<uint16_t> ports) {
    MnRun(g_mp.line[kMpOpen], 46);
    LfOpen(&g_lan_page.find, g_echo.size, kModBuild, ports), g_lan_page.looks = true;
    MsrFrame();
}
static void PgStep() { LanPageStep(), MsrFrame(); }
static uint64_t PgTitleTick() { return reinterpret_cast<uint64_t (*)(BYTE*, uint64_t, uint64_t, uint64_t)>(Rd<void*>(g_img, kTitleTable + 0xA0))(g_msr_title, 0, 0, 0); }
static int PgPlace(const char* title) {
    for (int i = 0; MsrLine(0, i); ++i)
        if (!strcmp(MsrText(MsrLine(0, i), 0x00E1229D), title)) return i;
    return -1;
}
static bool PgPress(const char* title) {
    for (LONG64& t : g_msc.list[0].since) t = 0;
    MsrMove(PgPlace(title)), MsrDo(0x160E830);
    return !g_msc.ours;
}

static BYTE g_pg_queue[0x1000], g_pg_clock[0x100];
static void PgQueue(BYTE* queue, const char** text, int, BYTE colour, BYTE, BYTE sound) {
    if (queue == g_pg_queue + 0x30 && colour == 2 && sound == 6) PgShow(text);
}

static void PanelInGame(Line& line);
static void PanelRehearsal(BYTE* img);
static void PageRehearsal(BYTE* img) {
    const uint32_t stands[] = {kShowInfo, kFreeText, kFeedQueue};
    BYTE keep[3][14];
    for (int i = 0; i < 3; ++i) memcpy(keep[i], img + stands[i], 14);
    StandIn(kShowInfo, MsrFn(&PgShow)), StandIn(kFreeText, MsrFn(&PgFree)), StandIn(kFeedQueue, MsrFn(&PgQueue));
    void* const holder_was = Rd<void*>(img, kFeedHolder);
    void* const clock_was = Rd<void*>(img, kFeedClock);
    Put(g_pg_holder, 0x10, reinterpret_cast<uint64_t>(g_pg_queue)), SetGlobal(kFeedHolder, g_pg_holder), SetGlobal(kFeedClock, g_pg_clock);
    const bool two_was = g_two_pcs, apart_was = g_apart, title_was = g_echo.on_title;
    const auto model_was = g_echo.sam_model;
    const auto entity_was = g_echo.sam_entity;
    const int mode_was = g_show.mode;
    const int64_t lag_was = g_show.lag;
    const int four = 4;
    memset(g_pg_map, 0, sizeof(g_pg_map)), memcpy(g_msr_manager + 0x19CC, &four, 4), Put(g_msr_manager, 0x19C0, reinterpret_cast<uint64_t>(g_pg_map));
    const auto page_known = [&](BYTE id, BYTE* state) {
        const uint32_t hash = _mm_crc32_u8(0, id) | 0x80000000u;
        BYTE* at = g_pg_map + (hash & 3) * 0x18;
        Put(at, 0, reinterpret_cast<uint64_t>(state)), at[8] = id, memcpy(at + 0x10, &hash, 4);
    };
    page_known(0x21, g_msr_control), page_known(0x13, g_msr_pause_state);
    g_msc.dead = 0, g_msr_never_comes = false, g_lan = {}, g_lan.button = true, g_lan_page.find = {}, g_lan_page.looks = false, g_lan_page.count = 0, g_lan_names = {}, g_kicks = {}, g_players = {};
    g_names = {}, g_net.started = false, g_two_pcs = false, g_pair = PairGlue{}, g_echo.on_title = true;
    const bool set = SetApart();
    MsrLeave(g_msr_control);

    OpenLanPage();
    Check(set && g_msc.source == &kLanSource && g_msc.in_game == &kPlayerSource, "lan page: once the screen is in, the button opens it and no longer the old lines");

    const uint16_t ap = PrFreePort(), bp = PrFreePort(), cp = PrFreePort();
    const int opens = g_msr_opens, wrote = g_msr_real_writes, took_over = g_msr_takes_over;
    PgOpen({ap, bp, cp}), PgStep();
    const bool empty = MsrSays(0, {"=Your Game", "Host Game", "=Open Games", "-Looking for games..."});
    MsrTab(1), MsrFrame();
    const bool online = MsrSays(1, {"=Your Game", "Steam is not connected"}) && !strcmp(MsrText(MsrFind(g_msr_config, 0x39927D90, 0), 0x41E2ECB0), "LAN") && !strcmp(MsrText(MsrFind(g_msr_config, 0x39927D90, 1), 0x41E2ECB0), "Online");
    g_msr_nothing = 0, MsrMove(0), MsrDo(0x160E830);
    const bool grey = g_msr_nothing == 1 && g_msc.ours;
    MsrTab(0), MsrFrame();
    if (!empty || !online || !grey) printf("      (opens %d of %d, empty %d, online %d, grey %d: nothing %d ours %d, tabs %d icons %d)\n", g_msr_opens, opens + 1, empty, online, grey, g_msr_nothing, static_cast<int>(g_msc.ours), MsrMany(g_msr_config, 0x39927D90), MsrMany(g_msr_config, 0x2E6D4D60));
    if (!online) { MsrTab(1), MsrFrame(); printf("      (says %d, tabs '%s' '%s')\n", MsrSays(1, {"=Your Game", "Steam is not connected"}), MsrText(MsrFind(g_msr_config, 0x39927D90, 0), 0x41E2ECB0), MsrText(MsrFind(g_msr_config, 0x39927D90, 1), 0x41E2ECB0)); MsrTab(0), MsrFrame(); }
    if (!online || !grey) { MsrTab(1), MsrFrame(); for (int i = 0; MsrLine(1, i); ++i) printf("      (online %d: %s | %s)\n", i, MsrText(MsrLine(1, i), 0x00E1229D), MsrText(MsrLine(1, i), 0x57EA77E2)); MsrTab(0), MsrFrame(); }
    Check(g_msr_opens == opens + 1 && empty && online && grey && MsrMany(g_msr_config, 0x39927D90) == 2 && MsrMany(g_msr_config, 0x2E6D4D60) == 2, "lan page: two tabs; LAN has Host, Back and the list, which is still looking; Online says that Steam is not connected, and a press there does nothing");

    static PrPc anna, ben, old;
    const auto up = [&](PrPc* p, uint16_t port, uint64_t mod, uint64_t mark) { return PrOpen(p, PrPair(PairRole::Host, 1, port, 0, 0), mod, mark, g_echo.size); };
    const auto look = [&](auto&& done) { for (int i = 0; i < 700 && !done(); ++i) PgStep(), Sleep(4); return done(); };
    const LONG said = g_events_written;
    char at_old[32], at_ben[32], at_anna[32];
    _snprintf_s(at_old, _TRUNCATE, "127.0.0.1:%d", cp), _snprintf_s(at_ben, _TRUNCATE, "127.0.0.1:%d", bp), _snprintf_s(at_anna, _TRUNCATE, "127.0.0.1:%d", ap);
    const auto telling = [&](PrPc* p, const char* name) { AcquireSRWLockExclusive(&p->wire.lock), memset(g_lan_names.mine, 0, kNameRoom), strcpy_s(g_lan_names.mine, name), ReleaseSRWLockExclusive(&p->wire.lock); };
    const LONG loads_was = InterlockedExchange(&g_host_loads, 0);
    bool found = up(&anna, ap, kModBuild, 0x9101);
    found = found && look([&] { return PgPlace(at_anna) == 3; });
    const bool nameless = MsrSays(0, {"=Your Game", "Host Game", "=Open Games", at_anna}) && !strcmp(MsrText(MsrLine(0, 3), 0x57EA77E2), "");
    telling(&anna, "Anna");
    found = found && look([&] { return PgPlace("Anna") == 3; }) && up(&old, cp, kModBuild + 1, 0x9103) && look([&] { return PgPlace(at_old) == 4; });
    telling(&anna, "Ben");
    found = found && up(&ben, bp, kModBuild, 0x9102) && look([&] { return PgPlace("Ben") == 5; });
    char grey_old[40];
    _snprintf_s(grey_old, _TRUNCATE, "-%s", at_old);
    const bool listed = MsrSays(0, {"=Your Game", "Host Game", "=Open Games", "Anna", grey_old, "Ben"}) && !strcmp(MsrText(MsrLine(0, 3), 0x57EA77E2), at_anna) && !strcmp(MsrText(MsrLine(0, 5), 0x57EA77E2), at_ben) && !strcmp(MsrText(MsrLine(0, 4), 0x57EA77E2), "Other mod version");
    if (!found || !listed) for (int i = 0; MsrLine(0, i); ++i) printf("      (line %d: %s | %s)\n", i, MsrText(MsrLine(0, i), 0x00E1229D), MsrText(MsrLine(0, i), 0x57EA77E2));
    (void)loads_was;
    Check(found && nameless && listed, "lan page: every open game is a line: its address until the host has told a name, then the name with the address beside it; another version of the mod is grey and says so");
    const bool no_old = !PgPress(at_old) && g_lan_page.wish == Wish::None;
    Check(no_old, "lan page: a game that does not fit cannot be pressed");

    const bool shut = PgPress("Ben") && g_lan.wants == PairRole::Alone;
    g_lan.home_only = false;
    LanPageStep();
    const bool chosen = g_lan.wants == PairRole::Join && g_lan.picked && g_lan.pick.port == bp && g_lan_page.find.s == INVALID_SOCKET;
    const auto both = [&](PrPc* p) { for (int i = 0; i < 700 && !(PrState(p) == LineState::Open && g_net.play->state == LineState::Open); ++i) LanPageStep(), LineStep(false, nullptr, true), PrRun({p}, 5, [] { return false; }); return PrState(p) == LineState::Open && g_net.play->state == LineState::Open; };
    const bool joined = both(&ben);
    Check(shut && chosen && joined && g_pair.wire.pair.his_port == bp && !anna.wire.peer.sin_family && PrState(&anna) == LineState::Calling, "lan page: Join takes the very game he pressed, the line opens with it, and the first game of the list hears nothing");
    const bool before_tick = !strcmp(MnSays(g_mp.text), "Multiplayer"), ticks = PgTitleTick() == 6;
    Check(before_tick && ticks && !strcmp(MnSays(g_mp.text), "Multiplayer: Join"), "lan page: the title's button says it at the title's own next step, and the title's step runs as before");

    PgOpen({ap, bp}), PgStep();
    const bool leaves = PgPlace("Disconnect") == 1 && PgPlace("Host Game") < 0;
    telling(&anna, "Anna"), look([&] { return PgPlace("Anna") >= 0; });
    const bool full_gone = PgPlace("Ben") < 0 && PgPlace(at_ben) < 0;
    PgPress("Anna");
    const bool other = both(&anna);
    Check(leaves && full_gone && other && g_pair.wire.pair.his_port == ap && g_lan.pick.port == ap, "lan page: another game chosen: the old line ends and the new one opens; a game two are playing is not in the list");
    LineStep(false, nullptr, true);
    const bool kept_there = g_pair.open && g_pair.wire.pair.role == PairRole::Join && g_pair.wire.pair.his_port == ap && g_lan.picked;
    g_lan.played = true, LineStep(false, nullptr, true);
    const bool left_it = !g_pair.open && g_lan.wants == PairRole::Alone && !g_lan.picked && g_lan.nobody;
    PrRun({&anna}, 1000, [&] { return PrState(&anna) == LineState::Closed; });
    const bool she_knows = PrState(&anna) == LineState::Closed && anna.line->end == LineEnd::Left;
    AcquireSRWLockExclusive(&anna.wire.lock);
    FreshLine(anna.line), PairMeets(&anna.wire), OpenLine(anna.line, {g_echo.size, kModBuild, 0x9104}, anna.mine, anna.his, ToMicro(Now()), &PairOut, &anna.wire);
    ReleaseSRWLockExclusive(&anna.wire.lock);
    PgOpen({ap}), look([&] { return PgPlace("Anna") >= 0; });
    PgPress("Anna");
    const bool once_more = both(&anna) && g_pair.wire.pair.his_port == ap && g_lan.picked && !g_lan.nobody;
    if (!kept_there || !left_it || !she_knows || !once_more) printf("      (%d %d %d %d: open %d role %d port %d of %d, picked %d, wants %d, line %d %d)\n", kept_there, left_it, she_knows, once_more, g_pair.open, static_cast<int>(g_pair.wire.pair.role), g_pair.wire.pair.his_port, ap, g_lan.picked, static_cast<int>(g_lan.wants), static_cast<int>(PrState(&anna)), g_net.play ? static_cast<int>(g_net.play->state) : -1);
    Check(kept_there && left_it && she_knows && once_more, "lan page: the chosen game stays chosen on the title screen; after a world nothing does, and the same game can be joined again");
    PgOpen({}), PgStep(), PgPress("Disconnect"), LanPageStep(), LineStep(false, nullptr, true), PgTitleTick();
    Check(!g_pair.open && g_lan.wants == PairRole::Alone && !g_lan.picked && !strcmp(MnSays(g_mp.text), "Multiplayer"), "lan page: Disconnect takes the choice back and the line closes");

    PgOpen({ap}), look([&] { return PgPlace("Anna") >= 0; });
    LanLocked([](LanPage& p) { p.count = 0; });
    const bool late = !PgPress("Anna") && g_msc.ours && g_lan_page.wish == Wish::None;
    MsrFrame();
    MsrDo(0x160EBA0);
    const bool back = !g_msc.ours;
    LanPageStep();
    Check(late && back && g_lan.wants == PairRole::Alone && g_lan_page.find.s == INVALID_SOCKET && !g_lan_page.count, "lan page: a game that is gone when he presses it chooses nothing and the screen stays; Back closes it, and the search ends with it");
    ClosePairWire(&anna.wire), ClosePairWire(&ben.wire), ClosePairWire(&old.wire);

    g_names.steam = [] { return "Me<3"; }, g_lan_names = {};
    PgOpen({}), PgStep(), PgPress("Host Game"), LanPageStep(), LineStep(false, nullptr, true), LanPageStep(), PgTitleTick();
    const bool hosts = g_pair.open && g_pair.wire.pair.role == PairRole::Host && !strcmp(MnSays(g_mp.text), "Multiplayer: Host") && !strcmp(g_lan_names.mine, "Me3");
    PgOpen({});
    BYTE q[kNameBytes];
    sockaddr_in from = {};
    const uint32_t a = PrAddress(1);
    from.sin_family = AF_INET, from.sin_port = NetOrder(1234), memcpy(&from.sin_addr, &a, 4);
    FindPacket(q, kIHost, g_echo.size, kModBuild, g_net.play->me.mark, g_lan_page.find.mark), TakeGame(&g_lan_page.find, q, kHelloBytes, from, ToMicro(Now()));
    PgStep();
    Check(hosts && g_lan_page.find.count == 1 && MsrSays(0, {"=Your Game", "Disconnect", "=Open Games", "-Looking for games..."}), "lan page: Host opens the line and has a name to tell; his own game is not in his list");
    PgPress("Disconnect"), LanPageStep(), LineStep(false, nullptr, true);
    bool secret = true;
    for (LONG e = said; e < g_events_written; ++e) secret = secret && !strstr(g_events[e % kEvents], "127.") && !strstr(g_events[e % kEvents], "Anna") && !strstr(g_events[e % kEvents], "Ben") && !strstr(g_events[e % kEvents], "Me3");
    Check(secret && g_events_written > said + 8 && !g_msc.dead, "lan page: no address and no name in the log");

    Check(g_msr_real_writes == wrote, "lan page: through all of this the game never filled the page with its own settings");

    static PrPc comes;
    const auto takes_host = [&](Wish wish, const LanGame& game) { LanLocked([&](LanPage& s) { s.wish = wish, s.pick = game; }), LanPageStep(), LineStep(false, nullptr, true); };
    takes_host(Wish::Host, {}), g_pair.wire.pair.home_only = false;
    PrOpen(&comes, PrPair(PairRole::Join, 2, PrFreePort(), 1, kHomePort), kModBuild, kMarkJoins | 0x9301, g_echo.size);
    const bool he_is_in = both(&comes);
    const LanGame his_game = {PrAddress(2), kHomePort, 0x9302, 1, 0, 7, {}}, a_third = {PrAddress(3), PrFreePort(), 0x9303, 1, 0, 8, {}};
    takes_host(Wish::Join, his_game);
    PrRun({&comes}, 60, [] { return false; });
    const bool stays_host = g_lan.wants == PairRole::Host && !g_lan.picked && g_pair.open && g_pair.wire.pair.role == PairRole::Host && PrState(&comes) == LineState::Open;
    takes_host(Wish::Join, a_third);
    const bool leaves_him = g_lan.wants == PairRole::Join && g_pair.wire.pair.role == PairRole::Join && g_pair.wire.pair.partner == PrAddress(3);
    PrRun({&comes}, 200, [&] { return comes.wire.byes > 0; });
    Check(he_is_in && stays_host && leaves_him, "lan page: both host and pick each other: the one whose guest is already here stays the host; a third player's game is joined");
    Check(comes.wire.byes == 1, "kick: a PC that says goodbye itself is known from one that only falls silent");
    ClosePairWire(&comes.wire);
    const uint16_t xp = PrFreePort();
    const LanGame crossing = {PrAddress(2), xp, 0x9304, 1, 0, 9, {}};
    g_lan.home_only = false, takes_host(Wish::Join, crossing);
    PrOpen(&comes, PrPair(PairRole::Join, 2, xp, 1, kHomePort), kModBuild, kMarkJoins | 0x9305, g_echo.size);
    const LONG before_both = g_events_written;
    for (int i = 0; i < 160 && !(PrState(&comes) == LineState::Open || g_net.play->state == LineState::Open); ++i) LanPageStep(), LineStep(false, nullptr, true), PrRun({&comes}, 5, [] { return false; });
    int told_both = 0;
    for (LONG e = before_both; e < g_events_written; ++e) told_both += strstr(g_events[e % kEvents], "has chosen Join as well") != nullptr;
    Check(g_pair.open && (g_net.play->me.mark & kMarkJoins) && PrState(&comes) != LineState::Open && g_net.play->state != LineState::Open && g_pair.wire.both_join > 0 && comes.wire.both_join > 0 && told_both == 1, "line: two PCs that both join get no line, and the log says why, once");
    ClosePairWire(&comes.wire), takes_host(Wish::Nobody, {});

    PgOpen({}), PgStep();
    const bool was_open = g_msc.ours && g_msc.now == &kLanSource;
    g_lan_page.find.f.in = [](SOCKET, char*, int, int, sockaddr*, int*) -> int { return *reinterpret_cast<volatile int*>(8); };
    LanPageStep(), MsrFrame();
    const bool given = g_lan_page.dead && !g_msc.ours && !g_msc.dead;
    MsrLeave(g_msr_control);
    const int before_opens = g_msr_opens;
    MnRun(g_mp.line[kMpOpen], 46);
    const bool old_again = g_msr_opens == before_opens && MnShown({"LAN", "Online", "Back"});
    MnRun(g_mp.line[kMpLan], 46), MnRun(g_mp.line[kMpHost], 46), LanPageStep(), LineStep(false, nullptr, true);
    const bool old_works = g_lan.wants == PairRole::Host && g_pair.open && g_mp.page == MpPage::Main;
    Check(was_open && given && old_again && old_works, "lan page: an error in the search gives the page back at once; the button opens the old lines, and Host works there");
    g_lan.wants = PairRole::Alone, LineStep(false, nullptr, true), g_lan_page.dead = 0, OpenLanPage();

    static PrPc host;
    static LanFind find;
    const uint16_t hp = PrFreePort();
    PrOpen(&host, PrPair(PairRole::Host, 1, hp, 0, 0), 31, 0x9201), LfOpen(&find, 0x1108900, 31, {hp});
    sockaddr_in asker = {};
    const uint32_t nobody = PrAddress(9);
    asker.sin_family = AF_INET, asker.sin_port = NetOrder(PrFreePort()), memcpy(&asker.sin_addr, &nobody, 4);
    const auto asks = [&](uint64_t game, uint64_t mod, uint64_t to, int bytes, int64_t now) {
        AcquireSRWLockExclusive(&host.wire.lock);
        const LONG was = g_lan_names.told;
        NamePacket(q, kWhoseGame, game, mod, 0x55, to, nullptr), PairTakes(&host.wire, q, bytes, asker, now);
        const bool yes = g_lan_names.told == was + 1;
        ReleaseSRWLockExclusive(&host.wire.lock);
        return yes;
    };
    const int64_t t = ToMicro(Now()) + kSecond;
    g_lan_names = {};
    const bool no_name = !asks(0x1108900, 31, 0x9201, kNameBytes, t);
    strcpy_s(g_lan_names.mine, "Lou");
    const bool strict = !asks(0x1108900, 30, 0x9201, kNameBytes, t) && !asks(0x1108901, 31, 0x9201, kNameBytes, t) && !asks(0x1108900, 31, 0x9202, kNameBytes, t) && !asks(0x1108900, 31, 0x9201, kNameBytes - 1, t);
    int answers = 0;
    for (int i = 0; i < 100; ++i) answers += asks(0x1108900, 31, 0x9201, kNameBytes, t + i * 1000);
    host.line->state = LineState::Open;
    const bool busy = !asks(0x1108900, 31, 0x9201, kNameBytes, t + kSecond);
    host.line->state = LineState::Calling;
    Check(no_name && strict && answers == 5 && busy, "names at home: only the same game and mod, asking this very host, are told, at most every 20 ms, and nobody once two play");
    from.sin_port = NetOrder(hp), FindPacket(q, kIHost, 0x1108900, 31, 0x9201, find.mark), TakeGame(&find, q, kHelloBytes, from, 1);
    const auto takes = [&](uint64_t mark, uint64_t to, const char* name, uint16_t port, int broken = 0) {
        char n[kNameRoom] = {};
        strcpy_s(n, name), NamePacket(q, kMyName, 0x1108900, 31, mark, to, n), q[50] ^= static_cast<BYTE>(broken), from.sin_port = NetOrder(port);
        find.games[0].name[0] = 0;
        return LanTakesName(&find, q, kNameBytes, from) && find.games[0].name[0];
    };
    const bool refuses = !takes(0x9202, find.mark, "Lou", hp) && !takes(0x9201, find.mark ^ 2, "Lou", hp) && !takes(0x9201, find.mark, "<b>Lou", hp) && !takes(0x9201, find.mark, "Lou", hp + 1) && !takes(0x9201, find.mark, "Lou", hp, 1);
    const uint32_t id = find.games[0].id;
    const bool good = takes(0x9201, find.mark, "Lou", hp) && !strcmp(find.games[0].name, "Lou");
    from.sin_port = NetOrder(hp), FindPacket(q, kIHost, 0x1108900, 31, 0x9201, find.mark), TakeGame(&find, q, kHelloBytes, from, 2);
    const bool keeps = !strcmp(find.games[0].name, "Lou") && find.games[0].id == id;
    FindPacket(q, kIHost, 0x1108900, 31, 0x9299, find.mark), TakeGame(&find, q, kHelloBytes, from, 3);
    Check(refuses && good && keeps && !find.games[0].name[0] && find.games[0].id == id && find.count == 1, "names at home: only a clean name from the host that was asked is taken; it stays with his game, and a game opened anew at the same place is asked again");
    ClosePairWire(&host.wire), CloseFind(&find);
    PanelRehearsal(img);

    g_mn_els = 0, g_mn_used = 0;
    BYTE *const p_list = MnThing(kListTable, 0x2E0, 0x2222), *const box = MnThing(0x317F2D8, 0x230);
    g_mn_title_like = MnThing(0x32C5568, 0xD8, 0x7171);
    MnList(box, 0x210, {MnLine(0, "Save", kPauseSave), MnLine(0, "Load", kPauseLoad), MnLine(0, "Options", kMscPauseOptionsLine), MnLine(0, "Return to Title Screen", kPauseTitle), MnLine(0, "Load Latest Save Data", kPauseLatest)}), MnList(p_list, 0x210, {box});
    BYTE* const small_of[] = {MnThing(kTextTable, 0x250, kMlnSmall), MnThing(kTextTable, 0x250)};
    for (int i = 0; i < 2; ++i) {
        BYTE *const holds = MnThing(kWordTable, 0x28), *const in = MnThing(0x317F2D8, 0x230), *const of = ListAt(box, 0x210)[i ? 3 : 1];
        Put(holds, 0x20, reinterpret_cast<uint64_t>(MnWord(i ? "Exit the game and return to the Title Screen." : "Select and load a saved game."))), Put(small_of[i], 0x210, reinterpret_cast<uint64_t>(holds));
        MnList(in, 0x210, {small_of[i]}), MnList(of, 0x210, {ListAt(of, 0x210)[0], ListAt(of, 0x210)[1], in});
    }
    BYTE* const p = MnMake(p_list, 0, 0, 0);
    BYTE** const line = Rd<BYTE**>(Rd<BYTE**>(p, 0x28)[0], 0x28);
    memset(g_pg_menu, 0, sizeof(g_pg_menu)), Put(g_pg_menu, 0xB0, reinterpret_cast<uint64_t>(p)), Put(g_pg_menu, 0x58, reinterpret_cast<uint64_t>(g_mn_title_like));
    Put(g_mn_owner, 0x40, reinterpret_cast<uint64_t>(g_pg_menu));
    void* const pause_was = Rd<void*>(img, kPauseTable + kTitleOpensAt * 8);
    const PauseState pause_kept = g_pause;
    g_pause = {}, SetGlobal(kPauseTable + kTitleOpensAt * 8, MsrFn(&PauseOpensHook));
    g_pause.original = reinterpret_cast<uint64_t>(+[](BYTE*, uint64_t, uint64_t, uint64_t) -> uint64_t { return 42; });
    const auto pause_opens = [&] { reinterpret_cast<uint64_t (*)(BYTE*, uint64_t, uint64_t, uint64_t)>(Rd<void*>(img, kPauseTable + kTitleOpensAt * 8))(g_pg_menu, 0, 0, 0); };
    const auto load_says = [&](const char* word) { return line[1][0xC0] && !strcmp(MnSays(TextOf(line[1])), word); };
    const auto small_says = [&](int i, const char* word) { return !strcmp(MnSays(Rd<BYTE**>(Rd<BYTE**>(line[i], 0x28)[2], 0x28)[0]), word); };
    const auto press_load = [&] { g_msr_real_presses = g_msr_pause_opens = g_msr_nothing = 0, MnRun(line[1], 46); };
    g_msr_pause_state[0x2A] = 0, g_msr_pause_state[0x2B] = 2;
    g_two_pcs = false, g_echo.on_title = false, pause_opens(), press_load();
    const bool alone = load_says("Load") && g_msr_real_presses == 1 && !g_msr_pause_opens;
    static Line wire_line;
    Line* const play_was = g_net.play;
    FreshLine(&wire_line), wire_line.state = LineState::Open, wire_line.ready = true, g_net.play = &wire_line;
    g_two_pcs = true, g_pair = PairGlue{}, InitializeSRWLock(&g_pair.wire.lock), g_pair.open = true, g_pair.seen = LineState::Open, g_pair.wire.pair.role = PairRole::Host, g_pair.wire.s = INVALID_SOCKET, g_pair.wire.line = &wire_line;
    wire_line.out = [](void*, const BYTE*, int) {}, wire_line.me.mark = 1, wire_line.his_mark = 2;
    const auto him_at = [&](int last) { const uint32_t w = PrAddress(last); g_pair.wire.peer.sin_family = AF_INET, memcpy(&g_pair.wire.peer.sin_addr, &w, 4); };
    him_at(2), g_net.meetings = 5;
    const auto named = [](PlayerName& n, const char* name) { n = {}, n.state = 2, strcpy_s(n.text, name); };
    named(g_names.mine[0], "Sam"), named(g_names.his[0], "Lou"), g_names.on = g_names.said = true;
    pause_opens();
    const bool there = load_says("Multiplayer") && !line[0][0xC0] && !line[4][0xC0];
    const int own_writes = g_msr_real_writes;
    const bool view = small_says(1, "View the players in your game.") && small_says(3, "Exit the game and return to the Title Screen.");
    pause_opens();
    const auto alone_is = [&] { g_pair.open = false, pause_opens(); const bool is = small_says(1, "Select and load a saved game.") && load_says("Load"); return g_pair.open = true, pause_opens(), is; };
    const bool his_small = alone_is(), view_again = small_says(1, "View the players in your game.");
    const BYTE* const games_own = MpText("Select and load a saved game.");
    small_of[0][0x10] ^= 1, g_mln.small_told = false;
    const bool his_now = (g_pair.open = false, Call<void>(kPutText, Rd<BYTE**>(Rd<BYTE**>(line[1], 0x28)[2], 0x28)[0], &games_own), pause_opens(), g_pair.open = true, pause_opens(), small_says(1, "Select and load a saved game.") && load_says("Multiplayer"));
    small_of[0][0x10] ^= 1;
    BYTE* const holds_small = Rd<BYTE**>(line[1], 0x28)[2];
    Rd<BYTE**>(holds_small, 0x28)[1] = Rd<BYTE**>(Rd<BYTE**>(line[3], 0x28)[2], 0x28)[0], holds_small[0x20] = 2, pause_opens();
    const bool three_no = small_says(1, "Select and load a saved game.");
    holds_small[0x20] = 1, pause_opens();
    Check(view && his_small && view_again && his_now && three_no && small_says(1, "View the players in your game.") && !g_mln.small_dead, "players: the small text under Multiplayer is ours while together and the game's own alone; Disconnect keeps the game's, and a line built in another way is left alone");
    PlayersStep(true), press_load(), MsrFrame();
    const bool opened = g_msr_pause_opens == 1 && !g_msr_real_presses && g_msc.ours && g_msc.paused && MsrSays(0, {"Sam", "Lou"}) && MsrMany(g_msr_config, 0x39927D90) == 1 && !strcmp(MsrText(MsrFind(g_msr_config, 0x39927D90, 0), 0x41E2ECB0), "Players") &&
                        !strcmp(MsrText(MsrLine(0, 0), 0x57EA77E2), "Host") && !strcmp(MsrText(MsrLine(0, 1), 0x57EA77E2), "") && g_msr_real_writes == own_writes;
    if (!alone || !there || !opened) printf("      (alone %d there %d; opened %d times, game's Load %d, ours %d, headings %d, first '%s' '%s', writes %d)\n", alone, there, g_msr_pause_opens, g_msr_real_presses, static_cast<int>(g_msc.ours), MsrMany(g_msr_config, 0x39927D90), MsrLine(0, 0) ? MsrText(MsrLine(0, 0), 0x00E1229D) : "none", MsrLine(0, 0) ? MsrText(MsrLine(0, 0), 0x57EA77E2) : "", g_msr_real_writes - own_writes);
    Check(alone && there && opened, "players: with another PC the hidden Load line of the pause menu comes back as Multiplayer and opens the page with both players; alone it is the game's Load");
    PanelInGame(wire_line);
    g_msr_real_writes = 0;

    {
        BYTE* const parts = MnMake(MsrBox({MsrBox({MsrBox({MsrWord("SETTINGS")}), MsrBox({MsrBox({MsrWord("Brightness")})})}), MsrWord("Elsewhere")}), 0, 0, 0);
        MsrParents(parts);
        const auto in_of = [](BYTE* e, int i) { return Rd<BYTE**>(e, 0x28)[i]; };
        BYTE *const big = in_of(in_of(in_of(parts, 0), 0), 0), *const beside = in_of(parts, 1);
        static BYTE above[0x200];
        static BYTE* below[2];
        const int two = 2;
        below[0] = parts, below[1] = p, memset(above, 0, sizeof(above)), memcpy(above + 0x20, &two, 4), Put(above, 0x28, reinterpret_cast<uint64_t>(below)), Put(parts, 0x30, reinterpret_cast<uint64_t>(above));
        void* const tabs_was = Rd<void*>(g_msr_page, 0xD8);
        const auto writes = [&](BYTE* e, const char* word) { const BYTE* const t = MpText(word); Call<void>(kPutText, e, &t); };
        const auto options_says = [&] { return MnSays(TextOf(line[2])); };
        MsrDo(0x160EBA0), g_msc.headed = false, g_msc.head_dead = 0, Put(g_msr_page, 0xD8, reinterpret_cast<uint64_t>(in_of(in_of(in_of(parts, 0), 1), 0)));
        press_load(), MsrFrame();
        const bool alone_left = g_msc.ours && !g_msc.headed && !strcmp(options_says(), "Options") && load_says("Multiplayer") && !strcmp(MnSays(big), "SETTINGS");
        MsrDo(0x160EBA0), writes(big, "OPTIONS"), press_load(), MsrFrame();
        const bool changed = g_msc.headed && !strcmp(MnSays(big), "Multiplayer") && !strcmp(options_says(), "Options");
        MsrDo(0x160EBA0), writes(big, "Made anew"), writes(beside, "Multiplayer"), MsrPauseOptions(g_pg_menu), MsrFrame();
        const bool only_ours = !g_msc.headed && !strcmp(MnSays(beside), "Multiplayer") && load_says("Multiplayer") && !strcmp(MnSays(big), "Made anew");
        Check(alone_left && changed && only_ours, "players: the big word is changed on the page only, never a line of the pause menu, and only what was changed is put back");
        MsrLeave(g_msr_control), Put(g_msr_page, 0xD8, reinterpret_cast<uint64_t>(tabs_was)), g_msr_real_writes = 0, press_load(), MsrFrame();
    }

    const bool me_no = !PgPress("Sam") && !g_players.ask;
    PgPress("Lou"), MsrFrame();
    const bool asked = MsrSays(0, {"=Lou", "Back", "Kick"}) && g_msr_light == 1 && !strcmp(MsrText(MsrLine(0, 1), 0x00E1229D), "Back");
    MsrMove(2), MsrDo(0x160E830);
    const bool not_yet = g_msc.ours && !g_players.kick;
    PgPress("Back"), MsrFrame();
    const bool list_again = MsrSays(0, {"Sam", "Lou"}) && g_msc.ours;
    PgPress("Lou"), MsrFrame();
    wire_line.state = LineState::Calling, PlayersStep(true), MsrFrame();
    const bool gone = MsrSays(0, {"Sam"}) && !g_players.ask;
    wire_line.state = LineState::Open, PlayersStep(true), MsrFrame();
    Check(me_no && asked && not_yet && list_again && gone, "players: a press on a name asks first, with the light on Back; pressed twice by accident kicks nobody; when he leaves the question goes too");
    g_names.his[0] = {}, PlayersStep(true), MsrFrame();
    const bool by_address = MsrSays(0, {"Sam", "127.0.0.2"});
    PgPress("127.0.0.2"), MsrFrame();
    const bool asks_too = MsrSays(0, {"=127.0.0.2", "Back", "Kick"});
    g_names.mine[0] = {}, PgPress("Back"), PlayersStep(true), MsrTab(1), MsrFrame(), MsrTab(0), MsrFrame();
    const bool him_alone = MsrSays(0, {"127.0.0.2"});
    PgPress("127.0.0.2"), MsrFrame();
    g_echo.sam_model = g_echo.sam_model ? g_echo.sam_model : img, g_echo.sam_entity = g_echo.sam_entity ? g_echo.sam_entity : img;
    g_pg_fed = 0;
    const bool out_too = PgPress("Kick");
    PlayersStep(true), NamesStep(true);
    Check(by_address && asks_too && him_alone && out_too && g_kicks.on && g_kicks.mine[0].state == 2 && !g_pg_fed, "players: one without a name stands there with his address, also when my own name is not known, and can be kicked; the feed says nothing then");
    g_kicks = {}, named(g_names.mine[0], "Sam"), named(g_names.his[0], "Lou"), g_names.on = g_names.said = true, PlayersStep(true), press_load(), MsrFrame();
    PgPress("Lou"), MsrFrame();
    const bool closes = PgPress("Kick");
    g_pg_fed = 0, g_echo.sam_model = g_echo.sam_model ? g_echo.sam_model : img, g_echo.sam_entity = g_echo.sam_entity ? g_echo.sam_entity : img;
    PlayersStep(true), NamesStep(true);
    Check(closes && g_kicks.on && g_kicks.mine[0].state == 2 && g_kicks.mine[0].say == 1 && PgFed("Lou was kicked") == 1 && g_pg_fed == 1, "players: Kick closes the page, the other PC is told, and the feed says it once");
    wire_line.state = LineState::Calling, PlayersStep(true), g_names.his[0] = {}, NamesStep(true);
    Check(!g_kicks.mine[0].state && g_pg_fed == 1 && !g_names.said, "players: he is gone: nothing says that he has disconnected as well");
    const bool still_kept = g_kicks.on;
    wire_line.state = LineState::Open, PlayersStep(true);
    const bool told_again = g_kicks.on && g_kicks.mine[0].state == 2;
    wire_line.state = LineState::Calling, ++g_pair.wire.byes, PlayersStep(true);
    const bool let_go = !g_kicks.on;
    wire_line.state = LineState::Open, PlayersStep(true);
    Check(still_kept && told_again && let_go && !g_kicks.mine[0].state && !g_kicks.forced, "players: a kicked PC whose line fell silent is told again when it calls; one that said goodbye may come back at once");
    wire_line.state = LineState::Calling, PlayersStep(true);

    const auto run = [&](Kicks& k, KickIn in, int64_t from_ms, int64_t to_ms) { int n = 0; for (int64_t ms = from_ms; ms < to_ms; ms += 100) in.now = 1000 * kSecond + ms * 1000, n += KickStep(k, in) == KickDo::End; return n; };
    static Kicks k;
    KickIn in = {true, false, true, true, false, 77, true, "Lou", 0};
    k = {}, run(k, in, 0, 100), in.asked = false;
    const int forced = run(k, in, 100, 5000), then = run(k, in, 5000, 5300);
    in.open = false, run(k, in, 5300, 6000);
    const bool quiet = k.on && !k.mine[0].state;
    in.open = true, run(k, in, 6000, 6200);
    const bool again = k.mine[0].state == 2;
    in.open = false, run(k, in, 6200, 100000), in.open = true, run(k, in, 100000, 100200);
    const bool much_later = k.on && k.mine[0].state == 2;
    in.byes = 1, in.open = false, run(k, in, 100200, 100300);
    const bool over = !k.on;
    in.open = true, run(k, in, 100300, 100500);
    Check(!forced && then == 1 && quiet && again && much_later && over && !k.mine[0].state && k.kicked == 1, "kick: one who does not go in 5 s is put out, and is told again whenever he calls until he has gone by himself; after that he may come back");
    k = {}, in.asked = true, run(k, in, 0, 100), in.asked = false, in.open = false, run(k, in, 100, 119000);
    const bool kept = k.on;
    run(k, in, 119000, 121000);
    Check(kept && !k.on, "kick: one who never calls again is forgotten after two minutes");
    in.open = true;
    k = {}, in.asked = true, run(k, in, 0, 100), in.asked = false, in.open = false, run(k, in, 100, 300), in.open = true, in.who = 78, run(k, in, 300, 500);
    const bool another = !k.on && !k.mine[0].state;
    k = {}, in.asked = true, in.host = false, in.guest = true, run(k, in, 0, 200);
    Check(another && !k.on && !k.kicked, "kick: somebody else who comes then is not meant; a guest kicks nobody");

    static Kicks far_k, near_k;
    static Tables out, tin;
    static Courier way, returns;
    static BYTE none[8];
    far_k = {}, near_k = {};
    for (int i = 0; i < 32; ++i)
        for (Table* x : {&out.table[i], &tin.table[i]}) x->first = none, x->stride = 8, x->slots = 1, x->live = [](const Table&, const BYTE*, int, uint64_t* key) { return *key = 0, false; };
    out.tables = tin.tables = 32, SetKickTableAt(&out, far_k.mine, &far_k), SetKickTableAt(&tin, near_k.his, &near_k);
    const bool wired = OpenTables(&out) && OpenTables(&tin) && out.tables == 44 && tin.tables == 44;
    OpenCourier(&way), OpenCourier(&returns);
    LONG64 now = 3000 * g_echo.freq;
    const auto line_steps = [&](int steps) {
        KickDo what = KickDo::Nothing;
        for (int s = 0; s < steps && what == KickDo::Nothing; ++s) {
            now += g_echo.freq / 60, SendTables(&out, &way);
            static BYTE packet[4096];
            const int n = PutParcels(&way, now, g_echo.freq / 10, packet, sizeof(packet));
            if (PkAny() % 4) GetParcels(&returns, packet, n, false, true);
            while (const Parcel* x = NextParcel(&returns)) TakeParcel(&tin, x->data, x->bytes, 0), Opened(&returns);
            const int b = PutParcels(&returns, now, g_echo.freq / 10, packet, sizeof(packet));
            GetParcels(&way, packet, b, true, false);
            what = KickStep(near_k, {false, true, true, false, false, 1, false, "Host", 1000 * kSecond});
        }
        return what;
    };
    const bool nothing_yet = line_steps(30) == KickDo::Nothing;
    far_k.mine[0] = {2, 1};
    const bool heard = line_steps(300) == KickDo::Go && near_k.tell_me;
    g_pg_fed = 0;
    KickIn mine = {false, true, false, true, false, 1, false, nullptr, 1000 * kSecond};
    KickStep(near_k, mine), KickStep(near_k, mine);
    Check(wired && nothing_yet && heard && PgFed("You were kicked") == 1 && g_pg_fed == 1 && near_k.was_kicked == 1, "kick: it arrives over a bad line, once, and the other player reads that he was kicked");
    KickWord odd = {1, 9};
    const bool nonsense = !tin.table[43].good(tin.table[43], reinterpret_cast<const BYTE*>(&odd)) && near_k.refused == 1;
    near_k = {}, near_k.his[0] = {2, 1}, mine.guest = false, mine.host = true;
    Check(nonsense && KickStep(near_k, mine) == KickDo::Nothing && !near_k.tell_me, "kick: a word that makes no sense is refused, and a host is kicked by nobody");
    static Tables his_tb, short_tb;
    SetTables(&his_tb, Played());
    short_tb.tables = 31, SetKickTableAt(&short_tb, near_k.his, &near_k);
    Check(his_tb.tables == kListsBuilt && his_tb.table[43].first == reinterpret_cast<BYTE*>(g_kicks.his) && OpenTables(&his_tb) && short_tb.tables == 31, "kick: its list has number 43");

    g_kicks = {}, g_players.ask = 0, wire_line.state = LineState::Open, g_pair.wire.pair.role = PairRole::Join, g_pair.wire.left = 0, named(g_names.his[0], "Lou"), g_lan.wants = PairRole::Join, g_lan.picked = true;
    pause_opens(), PlayersStep(true), press_load(), MsrFrame();
    const bool sees = MsrSays(0, {"Sam", "Lou"}) && !strcmp(MsrText(MsrLine(0, 1), 0x57EA77E2), "Host");
    const bool no_kick = !PgPress("Lou") && !g_players.ask && g_msr_nothing == 1;
    g_kicks.his[0] = {2, 1}, g_pg_fed = 0, PlayersStep(true), NamesStep(true);
    Check(sees && no_kick && g_pair.wire.left == 1 && wire_line.state == LineState::Closed && g_lan.wants == PairRole::Alone && !g_lan.picked && g_lan.nobody && PgFed("You were kicked") == 1 && g_pg_fed == 1, "players: a guest sees both without Kick; kicked, he reads it, his line ends and he calls nobody any more");
    PairStays(), LanPageStep();
    const bool stays_out = g_pair.wire.left == 1 && g_kicks.out;
    PairStays(), g_lan.wants = PairRole::Join, LanPageStep();
    Check(stays_out && !g_pair.wire.left && !g_kicks.out, "players: a Disconnect that comes to nothing does not let a kicked PC call again; a new choice does");
    MsrDo(0x160EBA0);

    g_pair.wire.left = 0, wire_line.state = LineState::Open, pause_opens();
    g_msr_pause_state[0x2A] = 1, press_load();
    const bool busy_no = !g_msr_real_presses && !g_msr_pause_opens && !g_msc.ours;
    g_msr_pause_state[0x2A] = 0, g_msr_never_comes = true, press_load();
    const bool asked_for = g_msc.ours && !g_msc.seen;
    g_msc.asked -= 6 * g_echo.freq;
    const bool lets_go = !MscOurs() && !g_msc.dead;
    g_msr_never_comes = false, press_load(), MsrFrame();
    const bool comes_after = g_msc.ours && g_msc.seen;
    MsrDo(0x160EBA0), g_msc.dead = 1, press_load();
    const bool dead_no = !g_msr_real_presses && !g_msr_pause_opens;
    pause_opens();
    const bool hidden = !line[1][0xC0] && !g_players.line;
    g_msc.dead = 0;
    Check(busy_no && asked_for && lets_go && comes_after && dead_no && hidden, "players: a busy menu, a page that does not come, an error: the line never loads a save, and after an error it is hidden as before");
    pause_opens(), press_load(), MsrFrame();
    const bool page_there = g_msc.ours && g_msc.now == &kPlayerSource;
    Check(page_there && MsrAllSeen(0) && MsrKey(48) && !MsrKey(54) && !MsrKey(50) && !MsrKey(57), "players: from the pause menu too every line can be seen, and the keys that put settings back are not at the bottom");
    g_kicks.tell_me = true, SetGlobal(kFeedHolder, reinterpret_cast<void*>(8)), PlayersStep(true), SetGlobal(kFeedHolder, g_pg_holder);
    g_kicks.on = true;
    const bool page_gone = g_kicks.dead && !g_msc.ours && !g_msc.dead && !KickHolds();
    MsrLeave(g_msr_control), press_load();
    const bool never_load = !g_msr_real_presses && !g_msr_pause_opens;
    pause_opens();
    Check(page_there && page_gone && never_load && !line[1][0xC0] && !g_players.line, "players: an error in the list of players gives the page back, the line does nothing and is gone when the pause menu opens again, and names are said again");
    g_kicks = {};
    pause_opens();
    const bool back_again = load_says("Multiplayer");
    g_pair.open = false, pause_opens(), press_load();
    Check(back_again && load_says("Load") && line[0][0xC0] && line[4][0xC0] && g_msr_real_presses == 1, "players: alone again the line is the game's Load, with its own word");
    Check(g_msr_takes_over == took_over, "players: nothing on either page ever took the game's settings over");
    g_msr_real_writes = 0, MsrPauseOptions(g_pg_menu), MsrFrame();
    Check(!g_msc.ours && g_msr_real_writes == 1 && MsrDo(0x160E830) == 77, "players: Options in the pause menu stays the game's own");
    MsrLeave(g_msr_control);
    g_pair.open = true, pause_opens(), g_msr_never_comes = true, press_load();
    const bool on_its_way = g_msc.ours && !g_msc.seen;
    g_msr_never_comes = false, g_msr_real_writes = 0, MnRun(line[2], 46), MsrFrame();
    const bool his_options = !g_msc.ours && g_msr_real_writes == 1;
    MsrLeave(g_msr_control), g_msr_menus[0x7C] = 1, g_msr_asks = g_msr_refused = 0, press_load(), g_msr_menus[0x7C] = 0;
    Check(on_its_way && his_options && !g_msr_asks && !g_msr_refused && !g_msc.ours && !g_msr_real_presses, "players: Options pressed while our page has not come is his; while the menus are busy our line asks for nothing and loads nothing");

    wire_line.state = LineState::Open, g_pair.wire.pair.role = PairRole::Join, g_pair.wire.left = 0, g_kicks = {}, g_kicks.his[0] = {2, 1}, g_lan = {}, g_lan.button = true, g_lan.home_only = false, g_lan.wants = PairRole::Join, g_lan.played = true;
    PlayersStep(true);
    const bool was_kicked = g_kicks.out;
    g_net.play = play_was, g_echo.on_title = true;
    const bool file = PgCoop("host\r\n");
    const auto title = [] { LanPageStep(), LineStep(false, nullptr, true); };
    const auto world = [] { LineStep(true, nullptr), LineStep(true, nullptr); return g_pair.file; };
    title();
    const bool kicked_alone = world() == PairFile::Menu && !g_pair.open;
    title(), takes_host(Wish::Host, {});
    const bool host_again = g_pair.open && !g_lan.nobody;
    takes_host(Wish::Nobody, {});
    const bool taken_back = world() == PairFile::Menu && !g_pair.open;
    title(), g_lan.nobody = false;
    const bool never_chosen = world() == (kIsRelease ? PairFile::Menu : PairFile::Good);
    Check(was_kicked && file && kicked_alone && host_again && taken_back && never_chosen, "lan page: after a kick, or after Disconnect on the screen, coop.txt opens no line in the next world; without any choice it decides as before");
    title(), PgCoop(nullptr);

    SetGlobal(kPauseTable + kTitleOpensAt * 8, pause_was), g_pause = pause_kept;
    g_net.play = play_was, g_echo.on_title = true, g_pair = PairGlue{}, LeaveMenuLine(), g_pair = PairGlue{}, g_net.started = false, SetTogether();
    g_two_pcs = two_was, g_apart = apart_was, g_show.mode = mode_was, g_show.lag = lag_was, g_echo.on_title = title_was;
    g_echo.sam_model = model_was, g_echo.sam_entity = entity_was, g_names = {}, PrepareNames(), g_kicks = {}, g_players = {}, g_lan_names = {};
    PutBack(img + stands[0], keep[0], 14), PutBack(img + stands[1], keep[1], 14), PutBack(img + stands[2], keep[2], 14), SetGlobal(kFeedHolder, holder_was), SetGlobal(kFeedClock, clock_was);
}
