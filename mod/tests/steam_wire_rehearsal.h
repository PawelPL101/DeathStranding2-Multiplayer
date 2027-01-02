#pragma once

static SteamWire& SwOf(int pc) { return g_ps.pc[pc].wire; }
static Pair SwPair(PairRole role, int me, int partner = 0) {
    Pair p;
    p.role = role, p.partner = partner ? SteamLabel(partner) : 0, p.steam = &SwOf(me);
    return p;
}
static bool SwNever() { return false; }
static void SwClose(PrPc* a, PrPc* b) {
    PairLeaves(&a->wire), PairLeaves(&b->wire), ClosePairWire(&a->wire), ClosePairWire(&b->wire);
    Sleep(static_cast<DWORD>(kSteamByeFor / 1000) + 30);
    for (int i = 1; i <= kPsPcs; ++i) SteamTidy(SwOf(i), ToMicro(Now()));
}
static bool SwMeet(PrPc* host, PrPc* guest, uint64_t mark, int ms = 5000) {
    const bool up = PrOpen(host, SwPair(PairRole::Host, 1), 31, mark) && PrOpen(guest, SwPair(PairRole::Join, 2, 1), 31, mark + 0x1000);
    PrRun({host, guest}, ms, [&] { return PrOpenBoth(host, guest); });
    return up && PrOpenBoth(host, guest);
}
static bool SwNobodyNamed() {
    char id[kPsPcs + 1][3][32];
    for (int i = 1; i <= kPsPcs; ++i) sprintf_s(id[i][0], "%llu", kPsIds + i), sprintf_s(id[i][1], "%llX", kPsIds + i), sprintf_s(id[i][2], "%llx", kPsIds + i);
    bool clean = true;
    for (int l = 0; l < 512 && l < g_pr_lines; ++l) {
        clean = clean && !strstr(g_pr_said[l], "203.0.113") && !strstr(g_pr_said[l], "10.83") && !strstr(g_pr_said[l], "steamid");
        for (int i = 1; i <= kPsPcs; ++i)
            for (const char* text : {id[i][0], id[i][1], id[i][2]}) clean = clean && !strstr(g_pr_said[l], text);
    }
    return clean;
}

static void SteamWireRehearsal() {
    void (*const log_was)(const char*, ...) = g_log_now;
    const LONG64 lag_was = g_show.lag;
    g_steam.dead = 0;

    printf("---- the two-PC rehearsal again, over the pretend Steam\n");
    PsBegin(3, 3, 20, 100);
    g_ps.bad = {}, g_ps.alive = 0;
    g_pr_lines = 0, g_log_now = PrHear;
    g_pr_steam = true;
    PairRehearsal();
    g_pr_steam = false;
    printf("---- (%ld messages sent, %ld lost while the way was found, %ld sessions ended)\n", g_ps.sent, g_ps.early, g_ps.closed);
    Check(!PsBad() && !g_ps.alive && !g_steam.dead && !SwOf(1).refused && !SwOf(2).refused && !SwOf(3).refused, "steam wire: in all of that every message was released once, and nothing was asked of Steam in a wrong way");
    Check(PrSaid("steam: direct connections are off (asked back: 0)") >= 3 && PrSaid("steam: relay ready after") >= 1 && PrSaid("steam: session connected after") >= 3 && PrSaid("relayed yes, address empty yes") == PrSaid("steam: session connected after") && SwNobodyNamed(),
          "steam wire: the log says that no direct connection can come, when the relay was ready and that each session is relayed; and never who or where somebody is");

    static PrPc host, guest;
    for (int way = 0; way < 2; ++way) {
        PsBegin(0, 0, 5, 20);
        g_ps.no_lock = way == 0, g_ps.false_lock = way == 1, g_ps.sent = 0, g_pr_lines = 0;
        const bool up = PrOpen(&host, SwPair(PairRole::Host, 1), 31, 0x1101);
        const char* const why = host.wire.error;
        g_ps.no_lock = g_ps.false_lock = false;
        const bool later = PrOpen(&host, SwPair(PairRole::Host, 1), 31, 0x1102);
        Check(!up && !later && why && strstr(why, "keeps addresses hidden") && host.wire.s == INVALID_SOCKET && !host.wire.thread && !g_ps.sent && PrSaid("steam: ONLINE IS OFF") == 1,
              way ? "steam wire: the setting against direct connections did not stay: no line in this run, and nothing was sent" : "steam wire: the setting against direct connections is not taken: no line in this run, and nothing was sent");
    }

    PsBegin(0, 0, 5, 20);
    g_pr_lines = 0;
    bool met = SwMeet(&host, &guest, 0x1201);
    g_ps.goes_direct = true;
    PrRun({&host, &guest}, 400, [&] { return SwOf(1).refused && SwOf(2).refused; });
    const LONG sent = g_ps.sent;
    PrRun({&host, &guest}, 100, SwNever);
    Check(met && SwOf(1).refused && SwOf(2).refused && !g_ps.pc[1].to[2].state && !g_ps.pc[2].to[1].state && g_ps.sent == sent && PrSaid("Steam made a direct connection") == 2 && SwNobodyNamed(),
          "steam wire: an address in a connection ends every session at once, nothing more is sent, and the log says it without the address");
    SwClose(&host, &guest);
    g_ps.goes_direct = false;
    Check(!PrOpen(&host, SwPair(PairRole::Host, 1), 31, 0x1202) && host.wire.error && strstr(host.wire.error, "direct connection"), "steam wire: and after that no line opens again in this run");
    PsBegin(0, 0, 5, 20);
    g_ps.no_mark = true, g_pr_lines = 0;
    met = SwMeet(&host, &guest, 0x1203);
    PrRun({&host, &guest}, 300, SwNever);
    const bool patient = !SwOf(1).refused && !SwOf(2).refused;
    g_time_ahead += 5 * g_echo.freq + g_echo.freq / 2;
    PrRun({&host, &guest}, 300, [&] { return SwOf(1).refused || SwOf(2).refused; });
    PrRun({&host, &guest}, 50, SwNever);
    const bool one_did = SwOf(1).refused || SwOf(2).refused, apart = g_ps.pc[1].to[2].state != 3 && g_ps.pc[2].to[1].state != 3;
    Check(met && patient && one_did && apart && PrSaid("relayed NOT KNOWN YET, address empty yes") == 2 && PrSaid("no sign of Steam's relay") >= 1, "steam wire: a connection without a sign of the relay for five seconds is not trusted either");
    SwClose(&host, &guest);

    PsBegin(0, 0, 60, 120);
    met = SwMeet(&host, &guest, 0x1301);
    PairLeaves(&guest.wire), ClosePairWire(&guest.wire);
    SteamTidy(SwOf(2), ToMicro(Now()));
    const bool still = g_ps.pc[2].to[1].state == 3;
    PrRun({&host}, 200, [&] { return PrState(&host) == LineState::Closed; });
    const bool told = PrState(&host) == LineState::Closed && host.line->end == LineEnd::Left;
    Sleep(static_cast<DWORD>(kSteamByeFor / 1000));
    SteamTidy(SwOf(2), ToMicro(Now()));
    Check(met && still && told && !g_ps.pc[2].to[1].state && g_ps.pc[1].to[2].state == 4, "steam wire: who leaves is still heard: his bye arrives, and only then the session ends");
    ClosePairWire(&host.wire);
    met = SwMeet(&host, &guest, 0x1302);
    PairLeaves(&guest.wire), ClosePairWire(&guest.wire);
    const LONG closed = g_ps.closed;
    PrOpen(&guest, SwPair(PairRole::Join, 2, 1), 31, 0x2302);
    PrRun({&guest}, static_cast<int>(kSteamByeFor / 1000) + 150, SwNever);
    Check(met && g_ps.closed == closed && g_ps.pc[2].to[1].state == 3, "steam wire: back at once: the old end does not take the new line's session with it");
    SwClose(&host, &guest);

    PsBegin(0, 0, 5, 20);
    met = SwMeet(&host, &guest, 0x1401);
    g_ps.pc[1].waits = kSteamQueueMost + 1;
    PrRun({&host, &guest}, 400, [&] { return SwOf(1).dropped > 3; });
    PrRun({&host, &guest}, 80, SwNever);
    const LONG dropped = SwOf(1).dropped, before = SwOf(1).seat[2].queue;
    const int out = guest.line->packets_in;
    PrRun({&host, &guest}, 200, SwNever);
    const bool held = guest.line->packets_in <= out + 2 && SwOf(1).dropped > dropped;
    g_ps.pc[1].waits = kSteamQueueMost;
    PrRun({&host, &guest}, 400, [&] { return guest.line->packets_in > out + 10; });
    Check(met && dropped > 3 && before == kSteamQueueMost + 1 && held && guest.line->packets_in > out + 10 && host.wire.unsent >= SwOf(1).dropped && PrOpenBoth(&host, &guest) && !SwOf(1).unsent,
          "steam wire: with more than 64 KB waiting at Steam a packet is dropped and counted, not put behind them; then it goes on");

    {
        SeatSteam(SwOf(1), 3, 0, ToMicro(Now()));
        const LONG strangers = host.wire.strangers;
        BYTE junk[1400] = {kHello};
        AcquireSRWLockExclusive(&g_ps.lock);
        PsFly(3, 1, junk, 45, kSteamChannel, 0, 1), PsFly(2, 1, junk, kPacketMost + 2, kSteamChannel, 0, 1), PsFly(2, 1, junk, 0, kSteamChannel, 0, 1), PsFly(2, 1, junk, 45, 7, 0, 1);
        ReleaseSRWLockExclusive(&g_ps.lock);
        PrRun({&host, &guest}, 300, SwNever);
        const bool heard = SwOf(1).unknown == 1 && SwOf(1).too_long == 2 && host.wire.strangers == strangers && !host.line->refused;
        sockaddr_in to = {};
        to.sin_family = AF_INET;
        int refused = 0;
        for (const uint32_t label : {SteamLabel(3), SteamLabel(0), SteamLabel(5), uint32_t{0x0100007F}})
            memcpy(&to.sin_addr, &label, 4), refused += SteamOut(reinterpret_cast<SOCKET>(&SwOf(1)), "x", 1, 0, reinterpret_cast<sockaddr*>(&to), sizeof(to)) == -1;
        Check(heard && refused == 4 && SwOf(1).no_seat == 4 && PrOpenBoth(&host, &guest), "steam wire: only who has a seat is heard or sent to; what is too long or empty is passed over, and the line goes on");
    }
    SwClose(&host, &guest);
    Check(!g_ps.alive && !PsBad(), "steam wire: and every message was given back once");
    PsBegin(0, 0, 5, 20);
    SwOf(1).seat[3] = SteamSeat{};
    PrOpen(&host, SwPair(PairRole::Host, 1), 31, 0x1501);
    PrOpen(&guest, SwPair(PairRole::Join, 3, 1), 31, 0x2501);
    PrRun({&host, &guest}, 400, SwNever);
    const bool outside = !g_ps.pc[1].to[3].yes && g_ps.pc[1].to[3].state && PrState(&guest) == LineState::Calling && !host.wire.strangers && !host.wire.peer.sin_family;
    SeatSteam(SwOf(1), 3, g_ps.pc[3].id, ToMicro(Now()));
    PrRun({&host, &guest}, 1500, [&] { return PrOpenBoth(&host, &guest); });
    Check(outside && PrOpenBoth(&host, &guest), "steam wire: a caller without a seat is never let in; with one he is");
    SwClose(&host, &guest);

    PsBegin(10, 10, 20, 300);
    met = SwMeet(&host, &guest, 0x1601, 8000);
    PrRun({&host, &guest}, 2000, SwNever);
    Check(met && PrOpenBoth(&host, &guest) && host.shown > 20 && guest.shown > 20 && host.line->twice > 0 && !host.line->refused && !guest.line->refused, "steam wire: a bad line (20 to 300 ms, a tenth lost, a tenth doubled, out of order) stays open and brings him");

    g_ps.pc[1].here = false;
    const int in = guest.line->packets_in;
    PrRun({&host, &guest}, 300, SwNever);
    const int silent = guest.line->packets_in;
    PrRun({&host, &guest}, 200, SwNever);
    const bool quiet = guest.line->packets_in == silent && silent <= in + 60 && !g_steam.dead && SwOf(1).unsent > 0 && !host.wire.dead;
    g_ps.pc[1].here = true;
    SwClose(&host, &guest);
    PsBegin(0, 0, 5, 20);
    met = SwMeet(&host, &guest, 0x1701);
    g_pr_lines = 0, g_ps.pc[1].breaks = true;
    PrRun({&host, &guest}, 400, [&] { return g_steam.dead != 0; });
    const bool dead = g_steam.dead && !host.wire.dead && PrSaid("FAULT") == 1 && PrSaid("in: Steam. Only this is switched off") == 1;
    const LONG after = g_ps.sent;
    PrRun({&host, &guest}, 100, SwNever);
    ClosePairWire(&host.wire), ClosePairWire(&guest.wire);
    const bool stays_off = g_ps.sent == after && !PrOpen(&host, SwPair(PairRole::Host, 1), 31, 0x1702);
    g_ps.pc[1].breaks = false, g_steam.dead = 0, g_ps.alive = 0;
    Check(quiet, "steam wire: Steam goes away in the middle: the line falls silent, nothing breaks");
    Check(met && dead && stays_off, "steam wire: a fault in Steam switches off Steam alone, told once, and no line opens after it");
    PsBegin(0, 0, 5, 20);
    PrOpen(&host, SwPair(PairRole::Host, 1), 31, 0x1703);
    Check(!PrOpen(&guest, SwPair(PairRole::Host, 1), 31, 0x1704) && host.wire.thread, "steam wire: one line at a time over the same Steam");
    ClosePairWire(&host.wire);

    PsBegin(0, 0, 5, 20);
    met = SwMeet(&host, &guest, 0x1801);
    SwOf(1).ends = []() -> BOOLEAN { return TRUE; };
    AcquireSRWLockExclusive(&host.wire.lock);
    AcquireSRWLockExclusive(&SwOf(1).lock);
    const HANDLE leaves = CreateThread(nullptr, 0, [](void* line) -> DWORD { return LeaveLine(static_cast<Line*>(line), ToMicro(Now())), 0; }, host.line, 0, nullptr);
    const bool no_wait = leaves && WaitForSingleObject(leaves, 1000) == WAIT_OBJECT_0;
    ReleaseSRWLockExclusive(&SwOf(1).lock);
    if (leaves) WaitForSingleObject(leaves, 5000), CloseHandle(leaves);
    ReleaseSRWLockExclusive(&host.wire.lock);
    PrRun({&guest}, 200, SwNever);
    Check(met && no_wait && PrState(&host) == LineState::Closed && PrState(&guest) == LineState::Open, "steam wire: at the program's end nothing is said to Steam any more (the other PC finds out by the silence)");
    SwOf(1).ends = nullptr;
    SwClose(&host, &guest);

    int64_t delay = kPairDelay;
    int steps = 0;
    for (; delay != SteamDelayFor(200000) && steps < 10000; ++steps) delay = SteamDelayNext(delay, 200000, kSecond / 60);
    Check(SteamDelayFor(1800) == 100000 && SteamDelayFor(40000) == 100000 && SteamDelayFor(120000) == 140000 && SteamDelayFor(200000) == 180000 && SteamDelayFor(2000000) == 250000 && steps > 60 * 7 && steps < 60 * 9 &&
              SteamDelayNext(180000, 1000, kSecond) == 170000 && SteamDelayNext(180000, 1000, 60 * kSecond) == 170000 && SteamDelayNext(105000, 1000, kSecond) == 100000 && SteamDelayNext(150000, 200000, -5) == 150000,
          "steam wire: he is shown half of there and back plus 80 ms behind, 100 to 250 ms, and that moves by at most 10 ms in a second");
    Check(!PsBad() && !g_ps.alive, "steam wire: nothing was asked of Steam in a wrong way, and nothing of its was kept");
    g_log_now = log_was, g_show.lag = lag_was;
}

static void SteamGameRehearsal(void (*record)(void*, int), void* with) {
    void (*const log_was)(const char*, ...) = g_log_now;
    g_pr_lines = 0, g_log_now = PrHear;
    static PrPc his;
    static PkOne one;
    alignas(8) static BYTE coordinator[0x100];
    const uint16_t region = 200;
    const BYTE* const keep_coordinator = Global(kAreaCoordinator);
    const int keep_mode = g_show.mode;
    const auto keep_bits = g_echo.s.bits0;
    const LONG64 keep_ahead = g_time_ahead;
    g_echo.s.bits0 &= ~kLeaveBits;
    memcpy(coordinator + 0x50, &region, 2), coordinator[0xA8] = 1;
    SetGlobal(kAreaCoordinator, coordinator);
    g_echo.on_title = false, g_echo.world_since = Now() - g_echo.freq * 60;
    PsBegin(2, 2, 90, 130);
    g_ps.bad = {}, g_ps.alive = 0;
    SetApart();
    g_net.started = false, g_net.dead = 0, g_net.meetings = 0, g_net.shown = 0, g_net.lost_at = 0;
    g_two_pcs = false, g_pair = PairGlue{}, g_echo.ring_count = 0, g_items.frames = 0;
    memset(static_cast<void*>(&g_looks.look), 0, sizeof(g_looks.look));
    int n = 0;
    bool he_steps = false;
    auto step = [&] {
        record(with, ++n);
        LineStep(true, g_tsam.e);
        SteamTidy(SwOf(1), ToMicro(Now()));
        if (he_steps) {
            PkMake(&one, n, 0);
            one.r.qpc = one.f.qpc = Now();
            PutD(one.r.transform, 0, Rd<double>(one.r.transform, 0) + 5);
            const NewMoment m = {&one.r, &one.f, &one.g, ToMicro(one.r.qpc)};
            PrStep(&his, &m);
        }
        Sleep(4);
    };
    auto run = [&](int ms, auto&& done) {
        for (const ULONGLONG until = GetTickCount64() + static_cast<ULONGLONG>(ms); GetTickCount64() < until && !done();) step();
    };
    auto mine = [&] {
        AcquireSRWLockExclusive(&g_pair.wire.lock);
        const LineState s = g_net.play->state;
        ReleaseSRWLockExclusive(&g_pair.wire.lock);
        return s;
    };
    ChooseLine(PairFile::Good, SwPair(PairRole::Host, 1));
    run(100, SwNever);
    g_time_ahead += 11 * g_echo.freq;
    run(300, [&] { return PrSaid("nobody answers") > 0; });
    run(50, SwNever);
    static char heard[12][1600];
    int hl = 0;
    auto note = [&](const char* text, auto... a) { if (hl < 12) sprintf_s(heard[hl++], text, a...); };
    LogPair(note);
    bool calls = false, home_words = PrSaid("coop.txt") || PrSaid("Firewall");
    for (int i = 0; i < hl; ++i) calls = calls || strstr(heard[i], "STILL CALLING over Steam"), home_words = home_words || strstr(heard[i], "coop.txt") || strstr(heard[i], "Firewall");
    Check(g_pair.open && mine() == LineState::Calling && PrSaid("pair: this PC waits for the other PC to call over Steam") == 1 && PrSaid("calling for 10 s and nobody answers") == 1 && calls && !home_words,
          "steam, two PCs: the line opens over Steam and waits; while nobody answers the log speaks of Steam, not of coop.txt or the firewall");

    his.word = kWordHere | 200, he_steps = true;
    PrOpen(&his, SwPair(PairRole::Join, 2, 1), kModBuild, 0x9001, static_cast<uint64_t>(g_echo.size));
    his.line->delay = 250000;
    memset(static_cast<void*>(his.mine.looks), 0, sizeof(Looks));
    his.mine.looks->look = g_my_looks.look, his.mine.looks->look.known = true;
    run(12000, [&] { return g_pair.gone == Gone::No && PairWants(); });
    const int64_t delay = g_net.play->delay, trip = g_net.play->trip;
    if (!(delay > 150000 && delay < 250000)) printf("      (there and back %.0f ms, delay %.0f ms)\n", static_cast<double>(trip) / 1000, static_cast<double>(delay) / 1000);
    Check(mine() == LineState::Open && g_pair.gone == Gone::No && PairWants() && g_echo.ring_count >= 3 && g_net.meetings == 1, "steam, two PCs: the other player calls over Steam, his Sam is there and may be made");
    Check(trip > 150000 && delay > 150000 && delay < 250000 && g_show.lag == FromMicro(delay), "steam, two PCs: he is shown later than at home because the way is longer, and the line and the picture have the same delay");
    int64_t least = delay, most = delay;
    bool even = true;
    const LONG64 from = Now();
    run(1000, [&] {
        const int64_t d = g_net.play->delay;
        least = d < least ? d : least, most = d > most ? d : most, even = even && g_show.lag == FromMicro(d);
        return false;
    });
    const double secs = static_cast<double>(Now() - from) / static_cast<double>(g_echo.freq);
    Check(even && static_cast<double>(most - least) <= 10500 * (secs + 0.1), "steam, two PCs: and while he is seen it moves by no more than 10 ms in a second");

    hl = 0;
    LogSteamWire(SwOf(1), note);
    Check(hl == 1 && strstr(heard[0], "steam: line open, relay ready") && strstr(heard[0], "seat 2: state 3") && strstr(heard[0], "delay now ") && !strstr(heard[0], "10.83") && SwNobodyNamed(),
          "steam, two PCs: the log's line says how the session is, and not whose");

    PairLeaves(&his.wire), ClosePairWire(&his.wire);
    he_steps = false;
    run(3000, [&] { return g_net.meetings == 2 && g_pair.gone == Gone::NoLine; });
    Check(g_net.meetings == 2 && g_pair.gone == Gone::NoLine && mine() == LineState::Calling && g_net.play->delay == kPairDelay && g_show.lag == FromMicro(kPairDelay), "steam, two PCs: he leaves: he is gone at once, and the next meeting begins as the first did");
    PairLeaves(&g_pair.wire), ClosePairWire(&g_pair.wire);
    Sleep(static_cast<DWORD>(kSteamByeFor / 1000) + 30);
    SteamTidy(SwOf(1), ToMicro(Now())), SteamTidy(SwOf(2), ToMicro(Now()));
    Check(!g_ps.pc[1].to[2].state && !g_ps.pc[2].to[1].state && !g_ps.alive && !PsBad(), "steam, two PCs: after the line is closed no session is left at Steam");

    g_time_ahead = keep_ahead;
    g_two_pcs = false, g_show.mode = keep_mode, g_pair = PairGlue{};
    SetTogether();
    SetGlobal(kAreaCoordinator, keep_coordinator);
    g_echo.s.bits0 = keep_bits, g_his_stands = false;
    g_log_now = log_was;
}
