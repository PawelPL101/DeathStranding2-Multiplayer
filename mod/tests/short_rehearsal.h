#pragma once

static ShortLogState g_sl_state;
static char g_sl_text[1 << 16];
static size_t g_sl_used = 0;
static int g_sl_came = 0, g_sl_kept = 0;
static bool SrtQuad(const char* s) {
    for (; *s; ++s) {
        int a, b, c, d;
        if (*s >= '0' && *s <= '9' && sscanf_s(s, "%d.%d.%d.%d", &a, &b, &c, &d) == 4 && strncmp(s, "1.10.89.0", 9) && strncmp(s, "10.89.0", 7)) return true;
    }
    return false;
}
static bool SrtPlace(const char* s) {
    for (; *s; ++s) {
        double a, b;
        char x = 0, y = 0;
        if (*s >= '0' && *s <= '9' && sscanf_s(s, "%lf%c%lf%c", &a, &x, 1, &b, &y, 1) >= 3 && x == ' ' && strchr(s, '.') && strchr(s, '.') < strchr(s, ' ') && strchr(strchr(s, ' '), '.') &&
            strcspn(strchr(s, ' ') + 1, ".") < 8 && strspn(strchr(s, ' ') + 1, "-0123456789") == strcspn(strchr(s, ' ') + 1, "."))
            return true;
    }
    return false;
}
static void SrtWrite(const char* fmt, ...) {
    char line[1024];
    va_list ap;
    va_start(ap, fmt);
    _vsnprintf_s(line, sizeof(line) - 27, _TRUNCATE, fmt, ap);
    va_end(ap);
    PlainLog(line);
    ++g_sl_came;
    const int n = ShortLog(g_sl_state, line, sizeof(line) - 27, 27);
    if (!n) return;
    ++g_sl_kept;
    if (g_sl_used + static_cast<size_t>(n) + 2 < sizeof(g_sl_text)) memcpy(g_sl_text + g_sl_used, line, static_cast<size_t>(n)), g_sl_used += static_cast<size_t>(n), g_sl_text[g_sl_used++] = '\n', g_sl_text[g_sl_used] = 0;
}
static void SrtFresh() { g_sl_state.bytes = 0, g_sl_state.full = false, g_sl_state.offs = 0, g_sl_used = 0, g_sl_text[0] = 0, g_sl_came = g_sl_kept = 0; }
static const char* SrtOne(const char* text) {
    SrtFresh(), SrtWrite("%s", text);
    if (g_sl_used) g_sl_text[g_sl_used - 1] = 0;
    return g_sl_text;
}

static void ShortLogRehearsal() {
    void (*const log_was)(const char*, ...) = g_log_now;
    static const char* const stays[] = {
        "ds2coop phase1-0.1.0 loaded (DS2COOP-PROXY-MARKER-1). pid 77", "Game version 1.10.89.0 (PE stamp 0x6A3DAE46, image size 0x0B292000, entry 0x00CE10A0): known.",
        "FAULT C0000005 at DS2.exe+14CB320 in: his sounds. Only this is switched off.", "SAVE BLOCKED at the save function (type 4), total 3", "disconnect: SAVED in 1.2 s, now to the title",
        "save: autosave (kind 2) SAVED in 0.4 s (as far as 4), alone, as the game made it", "line: open with the other PC (meeting 1)", "line: over (the other PC left)", "pair: he is here", "pair: his outfit has not come yet",
        "pair: no other PC until Host or Join is chosen in the title menu", "multiplayer: a game was found", "title menu: opened without the Multiplayer line", "map: the game's code differs: the other player is not shown on it",
        "log: 12 lines were left out (more than 120 in one second)"};
    int kept = 0;
    for (const char* t : stays) kept += !strcmp(SrtOne(t), t);
    char first[300];
    _snprintf_s(first, _TRUNCATE, "%s (built %s): hooks installed (none). [%s]", kEchoBuild, kBuiltAt, kBuildTag);
    if (kept != ARRAYSIZE(stays)) printf("      kept %d of %d\n", kept, static_cast<int>(ARRAYSIZE(stays)));
    Check(kept == ARRAYSIZE(stays) && !strcmp(SrtOne(first), first), "short log: which build and game, hooks, faults, the line, saves and what is off are written as they are");
    static const char* const goes[] = {
        "fps 71.9 worst 21.0 ms | ticks 500 | Sam 809.9 -1200.4 33.1 | poses/s 60.0", "echo Sam: MADE (added 1, flags 5) at 809.9 -1200.4 33.1", "Sam at a scanner: state 00000001 -> 00000002, at 809.9 -1200.4",
        "pair: he is here | line open, meetings 1 | me: region 200, here | him: region 200, here, 12 m away", "line: 11.0 KB/s, packets in 5, out 6 | moments out 3", "line: entry 1 made no sense: table 4, new, place 1, path 0",
        "line:   entry 1:2A 3:FF", "pair: STILL CALLING, nobody has answered for 20 s", "pair: NO LINE to the other PC (x). The other Sam is not shown.", "lift: the guest goes to facility 12 in region 200, 40 m from the host",
        "a line of a part that is not built yet: at 809.9 -1200.4 33.1", "pair: he is here at 809.9 -1200.4", "recording Sam's pose: start", "terminal 3: button 809.9", "mod dll:  winhttp.dll", ""};
    int gone = 0;
    for (const char* t : goes) gone += !*SrtOne(t);
    if (gone != ARRAYSIZE(goes)) for (const char* t : goes) if (*SrtOne(t)) printf("      still written: %s\n", t);
    Check(gone == ARRAYSIZE(goes), "short log: no place of Sam, no list of every 5 seconds, nothing that made no sense, and no line that no rule knows");

    SrtFresh();
    for (int i = 0; i < 3; ++i) {
        SrtWrite("bullets OFF (BYTES DIFFER): hits noted %d (%d of them), trails 5 | tire marks OFF AFTER A FAULT: mine noted %d", i, i * 7, i);
        SrtWrite("harm (OFF AFTER A FAULT) (not now): my hits on people %d", i);
        SrtWrite("places: at gates counted %d times, where Sam is an enemy at 809.9 -1200.4 OFF AFTER A FAULT", i);
        SrtWrite("guitar (OFF, DIFFERENT CODE): asked %d | mine %d", i, i), SrtWrite("noticed (OFF: the game's code differs): %d", i), SrtWrite("names: OFFER %d, TAKEOFF", i);
    }
    const char* const offs = "off: bullets OFF (BYTES DIFFER); bullets, tire marks OFF AFTER A FAULT\noff: harm (OFF AFTER A FAULT)\noff: places, where Sam is an enemy at OFF AFTER A FAULT\noff: guitar (OFF, DIFFERENT CODE)\noff: noticed (OFF: the game's code differs)\n";
    const bool off = !strcmp(g_sl_text, offs) && g_sl_kept == 5;
    if (!off) printf("      %d lines: %s\n", g_sl_kept, g_sl_text);
    Check(off, "short log: a part that is off is named once for the whole start, with none of the numbers of its list");
    SrtFresh();
    char many[64];
    for (int i = 0; i < 200; ++i) _snprintf_s(many, _TRUNCATE, "part %c%c OFF", 'a' + i / 26, 'a' + i % 26), SrtWrite("%s", many);
    Check(g_sl_kept == kOffNotes && g_sl_state.offs == kOffNotes, "short log: more parts than there is room for are not written over and over");

    Check(!strcmp(SrtOne("line: over (192.168.77.31:27555 and 10.0.0.255, 1.10.89.0.)"), "line: over (x.x.x.x:27555 and x.x.x.x, 1.10.89.0.)") && !strcmp(SrtOne("disconnect: 1.2.3.4"), "disconnect: x.x.x.x") &&
              !strcmp(SrtOne("disconnect: 1.2.3.4.5 6"), "disconnect: x.x.x.x 6") && !strcmp(SrtOne("save: 1.5 MB in 0.25 s, 1...1, 11.10.89.0"), "save: 1.5 MB in 0.25 s, 1...1, x.x.x.x"),
          "short log: whatever looks like an address is written as x.x.x.x; the game's version and plain numbers stay");

    SrtFresh();
    g_sl_state.bytes = kLogMost - 60;
    SrtWrite("multiplayer: a game was found"), SrtWrite("multiplayer: a game was found"), SrtWrite("multiplayer: a game was found"), SrtWrite("line: over (the other PC left)"), SrtWrite("FAULT 1 at DS2.exe+2 in: x. y");
    const bool full = !strcmp(g_sl_text, "multiplayer: a game was found\nlog: it is full (2 MB). From here on only faults and how things end\nline: over (the other PC left)\nFAULT 1 at DS2.exe+2 in: x. y\n");
    if (!full) printf("      %s\n", g_sl_text);
    LONG64 most = 0;
    for (int i = 0; i < 60000; ++i) SrtWrite("FAULT 1 at DS2.exe+2 in: x. a fault that comes again and again and again and again"), most = g_sl_state.bytes;
    Check(full && most <= kLogEnd && most > kLogEnd - 200, "short log: after 2 MB it says so once and writes only faults and endings, and after 3 MB nothing at all");

    SrtFresh();
    g_log_now = SrtWrite;
    MinuteClock c;
    const auto pair_was = g_pair;
    const auto pick_was = g_lan.wants;
    const bool two_was = g_two_pcs, off_was = g_echo.off != 0;
    Line* const line_was = g_net.play;
    static Line line;
    const LONG64 f = g_echo.freq;
    InterlockedExchange(&g_echo.off, 0);
    g_two_pcs = true, g_pair.open = false, g_pair.why = nullptr, g_lan.wants = PairRole::Alone;
    LONG64 t = 1000 * f, ticks = 5000;
    const auto minute = [&] { for (int i = 0; i < 12; ++i) LogMinute(c, SrtWrite, t += 5 * f, ticks += 300, i == 4 ? f / 10 : f / 60); };
    LogMinute(c, SrtWrite, t, ticks, f);
    minute();
    const bool alone = !strcmp(g_sl_text, "minute: 60.0 fps, longest step 1000 ms; no other PC\n");
    minute();
    g_lan.wants = PairRole::Host, g_pair.why = "no socket", minute();
    const bool why = strstr(g_sl_text, "minute: 60.0 fps, longest step 100 ms; no other PC\nminute: 60.0 fps, longest step 100 ms; no line: no socket\n") != nullptr;
    FreshLine(&line);
    line.state = LineState::Open, line.loss = 3, line.his_loss = 1, line.trip = 4200, line.his_word = kWordHere | kWordStands | 200;
    g_net.play = &line, g_pair.open = true, g_pair.wire.pair.role = PairRole::Host, g_pair.wire.pair.partner = 0x1F4DA8C0, g_pair.gone = Gone::Far, g_pair.word = kWordHere | 200, g_pair.apart = 1234.5;
    g_sl_used = 0, minute();
    const bool open = strstr(g_sl_text, "; this PC is the host, line open, he is far away; I am playing, he is paused; loss 3% (his 1%), there and back 4.2 ms, meetings ") && !strstr(g_sl_text, "1234") && !strstr(g_sl_text, "200");
    if (!alone || !why || !open) printf("      alone %d, why %d, open %d: %s\n", alone, why, open, g_sl_text);
    Check(alone && why && open, "short log: one line a minute says the speed, the line, its loss and delay and what both are doing, without region or distance");

    SrtFresh();
    const Names names_was = g_names;
    strcpy_s(g_names.mine[0].text, "Zzyxmine"), strcpy_s(g_names.his[0].text, "Zzyxhis"), strcpy_s(g_names.who, "Zzyxhis"), g_names.mine[0].state = g_names.his[0].state = 2;
    const double x_was = g_echo.s.x;
    g_echo.s.x = 809.87;
    LogPair(SrtWrite), LogMoreEffects(), LogStructs(), LogFigures(), LogHits(), LogStones(), LogSky(), LogBuilds(), LogWear(), LogOwners(), LogGuard(), LogRoads(), LogSame(), LogPeople(), LogHarm();
    LogPuppets(), LogLead(), LogHurt(), LogHappens(), LogNoticed(), LogNames(), LogLift(), LogMap(), LogShipLook(), LogRope(), LogSync(SrtWrite), LogSounds(SrtWrite);
    const LONG events = g_events_written;
    for (int i = 0; i < kEvents && i < events; ++i) SrtWrite("%s", g_events[i]);
    bool clean = true;
    int lists = 0;
    for (char *at = g_sl_text, *end; (end = strchr(at, '\n')) != nullptr; at = end + 1) {
        *end = 0, ++lists;
        if (SrtQuad(at) || SrtPlace(at) || strstr(at, "Zzyx") || strstr(at, "coop.txt") || strstr(at, "echo") || strstr(at, " | ")) clean = false, printf("      not clean: %s\n", at);
    }
    printf("      (%d lines came, %d were written)\n", g_sl_came, lists);
    Check(clean && g_sl_came >= 40, "short log: of all lists and of the events of this whole test nothing is written that holds a name, an address or a place");
    g_names = names_was, g_echo.s.x = x_was;
    g_pair = pair_was, g_lan.wants = pick_was, g_two_pcs = two_was, g_net.play = line_was, InterlockedExchange(&g_echo.off, off_was), g_log_now = log_was;

    static BYTE manager[0x400], elsewhere[0x40];
    void *const queue_was = g_echo.save_queue.call_original, *const mask_was = g_echo.unsave_mask.call_original;
    BYTE* const manager_was = Global(kSaveManager);
    const auto pair_now = g_pair;
    const auto lan_now = g_lan;
    const bool two_now = g_two_pcs, leave_now = g_leave.open;
    g_echo.save_queue.call_original = reinterpret_cast<void*>(+[](void*, uint8_t, uint8_t, int, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t) -> uint64_t { return 77; });
    g_echo.unsave_mask.call_original = reinterpret_cast<void*>(+[](void*, uint64_t* out, const void*) -> uint64_t* { return *out = 0, out; });
    Put(g_echo.base, kSaveManager, reinterpret_cast<uint64_t>(manager));
    g_pair = PairGlue{}, g_lan = {}, g_two_pcs = true, g_leave.open = false;
    int asked = 0, waiting = 0, queued = 0;
    const BYTE types[] = {1, 2, 4, 8, 0x10, 0x40};
    for (const BYTE type : types) {
        uint64_t against = ~0ull;
        manager[0x130] = 0xFF;
        asked += UnsaveMaskHook(manager, &against, elsewhere) == &against && !against;
        manager[0x130] = type, against = ~0ull;
        waiting += UnsaveMaskHook(manager, &against, manager + 0x108) == &against && !against;
        queued += SaveQueueHook(nullptr, type, 0, 0, 0, 0, 0, 0, 0, 0) == 77;
    }
    g_echo.save_queue.call_original = queue_was, g_echo.unsave_mask.call_original = mask_was, Put(g_echo.base, kSaveManager, reinterpret_cast<uint64_t>(manager_was));
    g_pair = pair_now, g_lan = lan_now, g_two_pcs = two_now, g_leave.open = leave_now;
    const int all = kSavesAlone ? static_cast<int>(sizeof(types)) : 0;
    if (asked != all || waiting != all || queued != all) printf("      alone, of %d kinds of save pass: when asked %d, while waiting %d, at the queue %d; it should be %d\n", static_cast<int>(sizeof(types)), asked, waiting, queued, all);
    Check(asked == all && waiting == all && queued == all, "saves: whether the game saves by itself for somebody who plays alone is what release_kind.h says of this kind (kSavesAlone), at both hooks and for every kind of save");
}

static char g_vr_said[4][120];
static int g_vr_n = 0;
static bool g_vr_feed = true;
static bool VrShow(const char* text) { return g_vr_feed && (strcpy_s(g_vr_said[g_vr_n++ % 4], text), true); }
static void VersionsRehearsal() {
    void (*const log_was)(const char*, ...) = g_log_now;
    g_log_now = PrHear;
    static LanFind find;
    static VersionsMet v;
    find.count = 2, find.games[0] = {1, 2, 0x51, 3, 0}, find.games[1] = {3, 4, 0x52, 2, 0};
    g_pr_lines = 0;
    for (int i = 0; i < 200; ++i) SeesOtherVersions(v, find, i);
    const bool both = g_pr_lines == 2 && PrSaid("NOT joined: another version of the mod. Both PCs need") == 1 && PrSaid("NOT joined: another version of the game. Both PCs need") == 1 && PrSaid(kBuiltAt) == 2 && v.fit == 2 && v.seen == 199;
    find.games[0].mark = 0x53, find.games[1].fit = 1, SeesOtherVersions(v, find, 300);
    const bool started_again = g_pr_lines == 3 && v.fit == 3;
    for (uint64_t i = 0; i < 100; ++i) find.games[0].mark = 0x1000 + i, SeesOtherVersions(v, find, 400);
    const bool flood = g_pr_lines == kLanGames;
    find.count = 1, find.games[0].fit = 1, v = {}, g_pr_lines = 0, SeesOtherVersions(v, find, 500);
    Check(both && started_again && flood && !g_pr_lines && !v.fit, "versions: a Join that finds a game with another version says so in the log, once for each game and with the reason; a game that fits is not named");

    static PrPc host;
    const uint16_t hp = PrFreePort(), gp = PrFreePort();
    const auto lan_was = g_lan;
    const auto pair_was = g_pair;
    const bool two_was = g_two_pcs, apart_was = g_apart, started_was = g_net.started;
    const int mode_was = g_show.mode;
    const int64_t lag_was = g_show.lag;
    g_versions = {}, g_pr_lines = 0, g_net.started = false, g_two_pcs = false, g_pair = PairGlue{}, g_lan = {};
    g_lan.button = true;
    const bool up = SetApart() && PrOpen(&host, PrPair(PairRole::Host, 1, hp, 0, gp), kModBuild ^ 5, 0x9107, g_echo.size);
    LineStep(false, nullptr, true);
    g_lan.wants = PairRole::Join, LfOpen(&g_lan.find, g_echo.size, kModBuild, {hp});
    for (int i = 0; i < 500 && !(g_versions.fit && host.wire.misfits); ++i) LineStep(false, nullptr, true), Sleep(4);
    AcquireSRWLockExclusive(&host.wire.lock);
    const bool host_knows = host.wire.misfits > 0 && !host.wire.misfit_game && host.line->state == LineState::Calling && !host.wire.peer.sin_family;
    ReleaseSRWLockExclusive(&host.wire.lock);
    const int now_fit = OtherVersionNow(g_versions, ToMicro(Now())), later = OtherVersionNow(g_versions, g_versions.seen + kGameForgot + 1);
    const bool told = PrSaid("a game was found at home and is NOT joined: another version of the mod") == 1 && !PrSaid("multiplayer: a game was found\n");
    if (!(up && host_knows && told && now_fit == 3 && !later)) printf("      up %d, host %d, told %d, now %d, later %d\n", up, host_knows, told, now_fit, later);
    Check(up && host_knows && told && !g_lan.made && !g_pair.open && now_fit == 3 && !later, "versions: Join meets a host with another mod: no line opens, my log says why, and the host's side has counted it for his");
    ClosePairWire(&host.wire), CloseFind(&g_lan.find);

    Pair none;
    Check(ReadPair(setup::kCoopMenu, static_cast<int>(strlen(setup::kCoopMenu)), &none) == PairFile::Menu, "release: the one coop.txt its installer writes is read by the mod as: call nobody until Host or Join is chosen");

    g_pair.open = true, g_pair.version_told = true, g_pair.wire.misfits = 2, g_pair.wire.misfit_game = true;
    if (g_net.play) g_net.play->end = LineEnd::None;
    const bool host_game = OtherVersionNow(g_versions, 1) == 2;
    g_pair.wire.misfits = 0;
    if (g_net.play) g_net.play->end = LineEnd::OtherMod;
    const bool refused = OtherVersionNow(g_versions, 1) == 3;
    if (g_net.play) g_net.play->end = LineEnd::None;
    const bool calls_again = OtherVersionNow(g_versions, 1) == 3;
    g_pair.version_told = false;
    Check(host_game && refused && calls_again && !OtherVersionNow(g_versions, 1), "versions: a host knows which of the two it was, a refused guest keeps it while he calls again, and an open line ends it");
    if (g_net.play) FreshLine(g_net.play);
    g_versions = {}, g_lan = lan_was, g_pair = pair_was, g_two_pcs = two_was, g_apart = apart_was, g_net.started = started_was, g_show.mode = mode_was, g_show.lag = lag_was;

    v = {}, g_vr_n = 0;
    for (int i = 0; i < 50; ++i) VersionsStep(v, true, 3, false, &VrShow);
    const bool silent = !g_vr_n && kVersionWordsApproved;
    VersionsStep(v, false, 3, true, &VrShow);
    g_vr_feed = false, VersionsStep(v, true, 3, true, &VrShow);
    const bool waits = !g_vr_n && !v.said;
    g_vr_feed = true;
    for (int i = 0; i < 50; ++i) VersionsStep(v, true, 3, true, &VrShow);
    const bool once = g_vr_n == 1 && !strcmp(g_vr_said[0], kOtherModWords);
    VersionsStep(v, true, 0, true, &VrShow), VersionsStep(v, true, 2, true, &VrShow);
    Check(silent && waits && once && g_vr_n == 2 && !strcmp(g_vr_said[1], kOtherGameWords), "versions: the screen says nothing with the words switched off, and they are on in this build; then once for each meeting, in the world, with the right reason");

    void *const model_was = g_echo.sam_model, *const sam_was = g_echo.sam_entity;
    const LONG64 bits_was = g_echo.s.bits0;
    const bool names_was = g_names.on;
    static BYTE old_sam[8], model[8];
    g_versions = {}, g_vr_n = 0, g_vr_feed = true, g_two_pcs = true, g_pair.open = g_pair.version_told = true, g_pair.wire.misfits = 1, g_pair.wire.misfit_game = false;
    g_names.on = true, g_echo.s.bits0 = 0, g_echo.sam_entity = old_sam, g_echo.sam_model = nullptr;
    for (int i = 0; i < 50; ++i) VersionsTick(true, true, &VrShow);
    const bool not_yet = !g_vr_n && !g_versions.said;
    g_echo.sam_model = model, VersionsTick(false, true, &VrShow);
    g_echo.s.bits0 = kLeaveBits, VersionsTick(true, true, &VrShow), g_echo.s.bits0 = 0;
    g_names.on = false, VersionsTick(true, true, &VrShow), g_names.on = true;
    const bool nor_there = !g_vr_n && !g_versions.said;
    for (int i = 0; i < 50; ++i) VersionsTick(true, true, &VrShow);
    if (!not_yet || !nor_there || g_vr_n != 1) printf("      not yet %d, nor there %d, said %d times\n", not_yet, nor_there, g_vr_n);
    Check(not_yet && nor_there && g_vr_n == 1 && !strcmp(g_vr_said[0], kOtherModWords), "versions: in a second world of the same start it waits until this Sam is known too, not only until nothing loads");
    g_echo.sam_model = model_was, g_echo.sam_entity = sam_was, g_echo.s.bits0 = bits_was, g_names.on = names_was;
    g_versions = {}, g_pair = pair_was, g_two_pcs = two_was;
    g_log_now = log_was;
}
