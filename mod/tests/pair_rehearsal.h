#pragma once
#include <limits>
#include "../src/echo_pair.h"
#include "../../installer/src/coop_text.h"

static bool g_pr_steam = false;
struct PrPc {
    PairWire wire = {};
    Line* line = nullptr;
    TableSet mine = {}, his = {};
    int shown = 0;
    uint32_t word = 0;
};
static int AloneText(char* out, size_t room) {
    const int n = snprintf(out, room, "%salone\r\n", "# Death Stranding 2: Multiplayer. Written by the installer: the one line below says what this PC does.\r\n");
    return n > 0 && static_cast<size_t>(n) < room ? n : 0;
}
static uint32_t PrAddress(int last) {
    if (g_pr_steam) return SteamLabel(last);
    const BYTE b[4] = {127, 0, 0, static_cast<BYTE>(last)};
    uint32_t a;
    memcpy(&a, b, 4);
    return a;
}
static uint16_t PrFreePort() {
    if (g_pr_steam) return kHomePort;
    HMODULE lib = LoadLibraryW(L"ws2_32.dll");
    auto make = reinterpret_cast<decltype(&::socket)>(GetProcAddress(lib, "socket"));
    auto bind_to = reinterpret_cast<decltype(&::bind)>(GetProcAddress(lib, "bind"));
    auto name = reinterpret_cast<decltype(&::getsockname)>(GetProcAddress(lib, "getsockname"));
    auto close = reinterpret_cast<decltype(&::closesocket)>(GetProcAddress(lib, "closesocket"));
    auto start = reinterpret_cast<decltype(&::WSAStartup)>(GetProcAddress(lib, "WSAStartup"));
    WSADATA data;
    start(MAKEWORD(2, 2), &data);
    const SOCKET s = make(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    sockaddr_in at = {};
    const BYTE here[4] = {127, 0, 0, 1};
    at.sin_family = AF_INET, memcpy(&at.sin_addr, here, 4);
    int n = sizeof(at);
    bind_to(s, reinterpret_cast<sockaddr*>(&at), n), name(s, reinterpret_cast<sockaddr*>(&at), &n);
    close(s);
    return NetOrder(at.sin_port);
}
static Pair PrPair(PairRole role, int me, uint16_t port, int partner, uint16_t his_port) {
    Pair p;
    p.role = role, p.local = PrAddress(me), p.port = port, p.partner = partner ? PrAddress(partner) : 0, p.his_port = his_port, p.home_only = false;
    if (g_pr_steam) p.steam = &g_ps.pc[me].wire;
    return p;
}
static bool PrOpen(PrPc* p, const Pair& pair, uint64_t mod, uint64_t mark, uint64_t game = 0x1108900) {
    if (!p->line) p->line = Room<Line>(), p->mine = LnTables(), p->his = LnTables();
    FreshLine(p->line);
    p->shown = 0;
    if (!OpenPairWire(&p->wire, pair)) return false;
    PairMeets(&p->wire);
    return OpenLine(p->line, {game, mod, mark}, p->mine, p->his, ToMicro(Now()), &PairOut, &p->wire) && RunPairWire(&p->wire, p->line);
}
static void PrStep(PrPc* p, const NewMoment* m) {
    for (int i = 1; g_pr_steam && i <= kPsPcs; ++i) SteamTidy(g_ps.pc[i].wire, ToMicro(Now()));
    if (!g_pr_steam && p->wire.pair.steam) SteamTidy(*p->wire.pair.steam, ToMicro(Now()));
    AcquireSRWLockExclusive(&p->wire.lock);
    const int64_t now = ToMicro(Now());
    p->wire.last_step = now;
    p->line->my_word = p->word;
    StepLine(p->line, now, m);
    ReadLine(p->line, now, [&](const PackedMoment&, int64_t) { ++p->shown; });
    ReleaseSRWLockExclusive(&p->wire.lock);
}
template <class Done> static void PrRun(std::initializer_list<PrPc*> pcs, int ms, Done&& done) {
    static PkOne one;
    static int i = 0;
    const ULONGLONG until = GetTickCount64() + static_cast<ULONGLONG>(ms) * (g_pr_steam ? 3 : 1);
    while (GetTickCount64() < until && !done()) {
        PkMake(&one, ++i, 0);
        one.r.qpc = one.f.qpc = Now();
        const NewMoment m = {&one.r, &one.f, &one.g, ToMicro(one.r.qpc)};
        for (PrPc* p : pcs) PrStep(p, &m);
        Sleep(4);
    }
}
static void PrOneHello(PrPc* caller, PrPc* host) {
    PrStep(caller, nullptr);
    for (const ULONGLONG until = GetTickCount64() + 6000; g_pr_steam && !host->wire.peer.sin_family && GetTickCount64() < until; Sleep(1)) PrStep(caller, nullptr);
    ClosePairWire(&caller->wire);
}
static LineState PrState(PrPc* p) {
    AcquireSRWLockExclusive(&p->wire.lock);
    const LineState s = p->line->state;
    ReleaseSRWLockExclusive(&p->wire.lock);
    return s;
}
static bool PrOpenBoth(PrPc* a, PrPc* b) { return PrState(a) == LineState::Open && PrState(b) == LineState::Open; }
static uint32_t PrHisWord(PrPc* p) {
    AcquireSRWLockExclusive(&p->wire.lock);
    const uint32_t w = p->line->his_word;
    ReleaseSRWLockExclusive(&p->wire.lock);
    return w;
}

static void PresenceRehearsal() {
    Presence ok = {};
    ok.open = true, ok.mine = kWordHere | 200, ok.his = kWordHere | 200, ok.now = 100 * kSecond, ok.word_at = ok.now - kSecond, ok.moment_at = ok.now - kSecond, ok.moments = 3, ok.look = true, ok.apart = 40;
    auto with = [&](auto change) {
        Presence p = ok;
        change(p);
        return WhyGone(p);
    };
    Check(WhyGone(ok) == Gone::No && with([](Presence& p) { p.apart = kTooFar; }) == Gone::No && with([](Presence& p) { p.word_at = p.now - kWordFor; }) == Gone::No &&
              with([](Presence& p) { p.moment_at = p.now - kMomentFor; }) == Gone::No && with([](Presence& p) { p.apart = 0; }) == Gone::No,
          "presence: line open, his word fresh, both in the world and in the same region, three moments, his outfit known, near enough: he is here");
    Check(with([](Presence& p) { p.open = false; }) == Gone::NoLine && with([](Presence& p) { p.word_at = p.now - kWordFor - 1; }) == Gone::NoNews && with([](Presence& p) { p.word_at = 0; }) == Gone::NoNews &&
              with([](Presence& p) { p.his &= ~kWordHere; }) == Gone::NoWorld && with([](Presence& p) { p.his |= kWordNoSteps, p.moment_at = p.now - kMomentFor - 1; }) == Gone::NoWorld && with([](Presence& p) { p.his |= kWordNoSteps; }) == Gone::No && with([](Presence& p) { p.his |= kWordScene; }) == Gone::Scene &&
              with([](Presence& p) { p.his |= kWordMoving; }) == Gone::Moving,
          "presence: no line, no news for 2 s, his game loads, he is in a cutscene or changes region: each hides him, with its own reason");
    Check(with([](Presence& p) { p.mine &= ~kWordHere; }) == Gone::MeGone && with([](Presence& p) { p.mine |= kWordScene; }) == Gone::MeGone && with([](Presence& p) { p.mine |= kWordMoving; }) == Gone::MeGone,
          "presence: while I am not in the world myself (loading, a cutscene, changing region) he is not made");
    Check(with([](Presence& p) { p.his = kWordHere | 100; }) == Gone::OtherArea && with([](Presence& p) { p.his = kWordHere | kNoArea; }) == Gone::No && with([](Presence& p) { p.mine = kWordHere | kNoArea; }) == Gone::No &&
              with([](Presence& p) { p.mine = p.his = kWordHere | kNoArea; }) == Gone::No,
          "presence: another region hides him; a region that is not known speaks against nobody");
    Check(with([](Presence& p) { p.moments = 2; }) == Gone::Few && with([](Presence& p) { p.moment_at = 0; }) == Gone::Few && with([](Presence& p) { p.moment_at = p.now - kMomentFor - 1; }) == Gone::Few &&
              with([](Presence& p) { p.look = false; }) == Gone::NoLook,
          "presence: too little of him here, his newest moment older than 3 s, or his outfit unknown: he waits");
    const double nan = std::numeric_limits<double>::quiet_NaN(), inf = std::numeric_limits<double>::infinity();
    Check(with([](Presence& p) { p.apart = kTooFar + 0.5; }) == Gone::Far && with([](Presence& p) { p.was_far = true, p.apart = kBackNear + 0.5; }) == Gone::Far && with([](Presence& p) { p.was_far = true, p.apart = kBackNear; }) == Gone::No &&
              with([&](Presence& p) { p.apart = nan; }) == Gone::Far && with([&](Presence& p) { p.apart = inf; }) == Gone::Far,
          "presence: beyond the far limit he is not made here, and he is back only when clearly nearer; a distance that is no number counts as far");
    Check(with([](Presence& p) { p.open = false, p.his |= kWordScene, p.apart = 9999; }) == Gone::NoLine && with([](Presence& p) { p.word_at = 0, p.his = 0; }) == Gone::NoNews &&
              with([](Presence& p) { p.his |= kWordScene | kWordMoving, p.mine = 0; }) == Gone::Scene && with([](Presence& p) { p.mine = 0, p.his = kWordHere | 100; }) == Gone::MeGone &&
              with([](Presence& p) { p.his = kWordHere | 100, p.moments = 0, p.apart = 9999; }) == Gone::OtherArea && with([](Presence& p) { p.moments = 0, p.look = false, p.apart = 9999; }) == Gone::Few,
          "presence: of several reasons the first one is told (the line, then his state, then mine, then the region, then what has come of him)");
    bool texts = true;
    for (int g = 0; g <= static_cast<int>(Gone::NoLook); ++g) texts = texts && GoneText(static_cast<Gone>(g)) && strlen(GoneText(static_cast<Gone>(g))) > 5;
    Check(texts && !strcmp(GoneText(Gone::No), "he is here") && strstr(GoneText(Gone::NoLook), "outfit") && strstr(GoneText(Gone::Far), "far"), "presence: every reason has its words for the log");

    const PairGlue keep = g_pair;
    const LONG keep_dead = g_net.dead;
    g_pair = PairGlue{}, g_net.dead = 0;
    const int64_t now = ToMicro(Now());
    const bool not_yet = !PairWants() && PairAway() && !strcmp(PairAway(), GoneText(Gone::NoLine));
    g_pair.gone = Gone::No, g_pair.here_since = now - kSteadyFor / 2;
    const bool early = !PairWants() && !PairAway();
    g_pair.here_since = now - kSteadyFor - 1000;
    const bool steady = PairWants();
    g_net.dead = 1;
    const bool off = !PairWants() && PairAway() && strstr(PairAway(), "switched itself off");
    g_net.dead = 0;
    Check(not_yet && early && steady && off, "presence: his body is made only after nothing has spoken against him for a second, and never while the line part of the mod is off");
    PairMade(false);
    const int64_t first = g_pair.next_try - ToMicro(Now());
    const bool waits = !PairWants() && g_pair.fails == 1;
    for (int i = 0; i < 5; ++i) PairMade(false);
    const int64_t sixth = g_pair.next_try - ToMicro(Now());
    PairMade(true);
    Check(waits && first > 2 * kSecond && first <= 3 * kSecond && sixth > 47 * kSecond && sixth <= 48 * kSecond && !g_pair.fails && g_pair.made == 1 && PairWants(),
          "presence: a body that could not be made is tried again after 3 s, 6 s, ... at most 48 s; once it is made, the count starts anew");
    g_pair.apart = kFeetNear - 1;
    const bool close_by = PairNear();
    g_pair.apart = kFeetNear + 1;
    Check(close_by && !PairNear(), "presence: his feet are fitted to my ground only while he is nearer than 150 m");
    {
        const bool was_two = g_two_pcs;
        g_two_pcs = true;
        const bool far_not_asked = !HisGroundAsked();
        g_pair.apart = kFeetNear - 1;
        const bool near_asked = HisGroundAsked();
        g_two_pcs = false, g_pair.apart = kFeetNear + 1;
        Check(far_not_asked && near_asked && HisGroundAsked(), "presence: the stones around him and his vehicle are searched and pushed only while he is near (on one PC always)");
        g_two_pcs = was_two;
    }
    g_pair = keep, g_net.dead = keep_dead;

    const Show keep_show = g_show;
    g_show = Show{};
    g_show.mode = kPartner, g_show.lag = 1000;
    ChooseMoment(50000, 49500, 40000, 0.016);
    const bool behind = g_show.live == 49000 && g_show.track == 49000 && g_show.event == 49000 && g_show.w == 0 && !g_show.on_track && !g_show.starved;
    ChooseMoment(50000, 48000, 40000, 0.016);
    const bool holds = g_show.live == 48000 && g_show.event == 48000 && g_show.starved == 1;
    ChooseMoment(50000, 49500, 49200, 0.016);
    const bool oldest = g_show.live == 49200 && g_show.starved == 1;
    g_show.push[0] = 0.25, g_show.push[1] = -0.5, g_show.push[2] = 0.125;
    double shift[3] = {9, 9, 9};
    const bool shifted = ShiftAt(12345, shift) && shift[0] == 0.25 && shift[1] == -0.5 && shift[2] == 0.125;
    g_show = keep_show;
    Check(behind && holds && oldest && shifted, "partner: he is shown a moment behind the present, at his own time; without news he holds his newest pose; what he does happens where it happened, moved only as far as he is");
}

static void PairFileRehearsal() {
    auto read = [](const char* text, Pair* out, size_t n = ~size_t{0}) { return ReadPair(text, n == ~size_t{0} ? strlen(text) : n, out); };
    auto is = [](const Pair& p, PairRole role, int a, int b, int c, int d) {
        const BYTE want[4] = {static_cast<BYTE>(a), static_cast<BYTE>(b), static_cast<BYTE>(c), static_cast<BYTE>(d)};
        return p.role == role && !memcmp(&p.partner, want, 4) && p.port == kHomePort && p.his_port == kHomePort && p.home_only && !p.local;
    };
    {
        const unsigned char host_at[4] = {192, 168, 50, 7};
        char as_host[200], as_guest[200];
        const int host_n = setup::CoopTextInto(true, host_at, as_host, sizeof(as_host)), guest_n = setup::CoopTextInto(false, host_at, as_guest, sizeof(as_guest));
        Pair hosts, joins;
        const bool host_read = host_n > 0 && ReadPair(as_host, static_cast<size_t>(host_n), &hosts) == PairFile::Good && is(hosts, PairRole::Host, 0, 0, 0, 0);
        const bool guest_read = guest_n > 0 && ReadPair(as_guest, static_cast<size_t>(guest_n), &joins) == PairFile::Good && is(joins, PairRole::Join, 192, 168, 50, 7);
        char small_room[20];
        Check(host_read && guest_read && !setup::CoopTextInto(false, host_at, small_room, sizeof(small_room)), "file: the installer's own coop.txt texts are read as host, and as join with the host's address");
        Check(!wcscmp(kPairName, DS2COOP_FOLDER L"\\" DS2COOP_PAIR_FILE), "file: the mod looks for coop.txt where the installer puts it");
    }
    {
        const unsigned char any_at[4] = {192, 168, 50, 7};
        char as_alone[200] = "", as_host_again[200] = "", small_alone[20];
        const int alone_n = AloneText(as_alone, sizeof(as_alone)), host_again_n = setup::CoopTextInto(true, any_at, as_host_again, sizeof(as_host_again));
        Pair lone;
        lone.his_port = 7;
        const PairFile alone_read = alone_n > 0 ? ReadPair(as_alone, static_cast<size_t>(alone_n), &lone) : PairFile::NotText;
        const char* const note_end = alone_n > 0 ? strchr(as_alone, '\n') : nullptr;
        const size_t note_n = note_end ? static_cast<size_t>(note_end - as_alone) + 1 : 0;
        const bool same_note = note_n > 2 && host_again_n > static_cast<int>(note_n) && !memcmp(as_alone, as_host_again, note_n) && as_alone[0] == '#' && !strcmp(as_alone + note_n, "alone\r\n");
        if (!(alone_read == PairFile::Alone && same_note)) printf("      (the installer's alone text: %d bytes, read as %d, the same note line %d)\n", alone_n, static_cast<int>(alone_read), same_note);
        Check(alone_read == PairFile::Alone && lone.role == PairRole::Alone && !lone.partner && lone.his_port == 7 && same_note && !AloneText(small_alone, sizeof(small_alone)),
              "file: the installer's third text (the same note line, then the one word alone) is read as alone, the one-PC test; no pair is filled in");
    }
    Pair p, q, r, s, t;
    Check(read("host", &p) == PairFile::Good && is(p, PairRole::Host, 0, 0, 0, 0) && read("HOST\r\n", &q) == PairFile::Good && is(q, PairRole::Host, 0, 0, 0, 0) &&
              read("# the other PC's\r\n\r\n  join 192.168.1.20 \t\r\n# done\r\n", &r) == PairFile::Good && is(r, PairRole::Join, 192, 168, 1, 20) &&
              read("host 10.0.0.7\n", &s) == PairFile::Good && is(s, PairRole::Host, 10, 0, 0, 7) && read("\xEF\xBB\xBFJoin 172.31.255.4", &t) == PairFile::Good && is(t, PairRole::Join, 172, 31, 255, 4),
          "pair file: host, host with an address, join with an address; notes, blank lines and Notepad's mark around it");
    const char* const unclear[] = {"join", "join ", "join 192.168.1", "join 192.168.1.256", "join 192.168.1.20x", "join 192.168.1.20 extra", "join 0192.168.1.20", "join 192.168..1", "join 192.168.1.", "join .192.168.1.2",
                                   "joyn 192.168.1.2", "hosts", "hos", "host yes", "192.168.1.20", "join 192.168.1.2.3", "join 192,168,1,2", "join -192.168.1.2", "join 192.168.1.+2", "host\njoin 192.168.1.2",
                                   "host\nhost", "join 192.168.1.2\njoin 192.168.1.2", "join192.168.1.2", "join 1920.168.1.2"};
    bool refused = true;
    for (const char* text : unclear) {
        Pair x;
        x.his_port = 7;
        const PairFile got = read(text, &x);
        if (got != PairFile::NotUnderstood || x.role != PairRole::Alone || x.partner || x.his_port != 7) refused = false, printf("      taken: [%s] as %d\n", text, static_cast<int>(got));
    }
    Check(refused, "pair file: what is not understood is refused whole (a word or a number missing, one too many, something after the address, two lines)");
    {
        const char* const lone_texts[] = {"alone", "alone\r\n", "ALONE\r\n", "Alone", "# just this PC\r\n\r\n  alone \t\r\n# done\r\n", "\xEF\xBB\xBF" "alone\r\n"};
        bool all_alone = true;
        for (const char* text : lone_texts) {
            Pair x;
            x.his_port = 7;
            const PairFile got = read(text, &x);
            if (got != PairFile::Alone || x.role != PairRole::Alone || x.partner || x.his_port != 7) all_alone = false, printf("      not read as alone: [%s] as %d\n", text, static_cast<int>(got));
        }
        Check(all_alone, "pair file: alone; also in capitals and with notes, blank lines and Notepad's mark around it, as host is read");
        const char* const not_alone[] = {"alone 192.168.1.20", "alone 10.0.0.7", "alone now", "alone alone", "alone\nalone", "alone\r\nalone\r\n", "alone\nhost", "host\nalone", "alone\njoin 192.168.1.2",
                                         "join 192.168.1.2\nalone", "alone host", "host alone", "join alone", "alon", "alones", "alone.", "al one", "alone#", "lone", "aloneX", "al\tone", "alone\n# a note\nALONE"};
        bool lone_refused = true;
        for (const char* text : not_alone) {
            Pair x;
            x.his_port = 7;
            const PairFile got = read(text, &x);
            if (got != PairFile::NotUnderstood || x.role != PairRole::Alone || x.partner || x.his_port != 7) lone_refused = false, printf("      taken: [%s] as %d\n", text, static_cast<int>(got));
        }
        Check(lone_refused, "pair file: alone with anything behind it, twice, or next to host or join is refused whole as not understood");
        Check(strstr(PairFileText(PairFile::Alone), kIsRelease ? "nobody" : "alone") && strstr(PairFileText(PairFile::WrongName), "coop.txt.txt") && strstr(PairFileText(PairFile::NotUnderstood), "join"),
              "pair file: alone has words of its own for the log, and the words of the other answers are still their own");
    }
    const char* const abroad[] = {"join 8.8.8.8", "join 172.32.0.1", "join 172.15.255.255", "join 192.169.1.1", "join 193.168.1.1", "join 127.0.0.1", "join 0.0.0.0", "join 255.255.255.255", "host 11.0.0.1", "host 100.64.0.1", "join 169.253.1.1"};
    bool home = true;
    for (const char* text : abroad) {
        Pair x;
        if (read(text, &x) != PairFile::NotHome || x.role != PairRole::Alone || x.partner) home = false, printf("      taken: [%s]\n", text);
    }
    Pair a, b, c;
    Check(home && read("join 10.255.255.255", &a) == PairFile::Good && read("join 172.16.0.1", &b) == PairFile::Good && read("join 169.254.7.7", &c) == PairFile::Good,
          "pair file: an address outside a home network is refused (the internet, this PC itself, nothing at all)");
    static char big[kPairFileMost + 2];
    memset(big, '#', sizeof(big));
    memcpy(big + kPairFileMost - 4, "host", 4), big[kPairFileMost - 5] = '\n';
    Pair w, x, y, z, e, v;
    const bool fits = read(big, &v, kPairFileMost) == PairFile::Good && v.role == PairRole::Host;
    Check(read("h\0o\0s\0t\0", &w, 8) == PairFile::NotText && read("\xFF\xFEh\0o\0s\0t\0", &x, 10) == PairFile::NotText && read("host\x80", &y) == PairFile::NotText && read("host\x01", &y) == PairFile::NotText &&
              fits && read(big, &z, kPairFileMost + 1) == PairFile::TooLong && read("", &e) == PairFile::Empty && read("# nothing\r\n\r\n   \r\n", &e) == PairFile::Empty && w.role == PairRole::Alone &&
              x.role == PairRole::Alone && y.role == PairRole::Alone && z.role == PairRole::Alone && e.role == PairRole::Alone,
          "pair file: what is not plain text, too long or empty is refused, and nothing is filled in");
    Check(HomeAddress(PrAddress(1)) == false && strstr(PairFileText(PairFile::NotHome), "home network") && strstr(PairFileText(PairFile::None), "none") && strstr(PairFileText(PairFile::NotUnderstood), "join") &&
              strstr(PairFileText(PairFile::NoRead), "opened") && strstr(PairFileText(PairFile::WrongName), "coop.txt.txt"),
          "pair file: each refusal has its own words for the log");
    wchar_t dir[MAX_PATH], path[MAX_PATH + 64], twice[MAX_PATH + 72];
    GetTempPathW(MAX_PATH, dir);
    swprintf_s(path, L"%sds2coop_test_%lu_coop.txt", dir, GetCurrentProcessId());
    swprintf_s(twice, L"%s.txt", path);
    auto write = [](const wchar_t* at, const char* text) {
        const HANDLE f = CreateFileW(at, GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
        DWORD n = 0;
        if (f != INVALID_HANDLE_VALUE) WriteFile(f, text, static_cast<DWORD>(strlen(text)), &n, nullptr), CloseHandle(f);
    };
    DeleteFileW(path), DeleteFileW(twice);
    Pair f1, f2, f3, f4, f5;
    const PairFile none = LoadPair(&f1, path);
    write(path, "# the other PC\r\njoin 192.168.1.20\r\n");
    const PairFile good = LoadPair(&f2, path);
    const HANDLE locked = CreateFileW(path, GENERIC_READ | GENERIC_WRITE, 0, nullptr, OPEN_EXISTING, 0, nullptr);
    const PairFile no_read = LoadPair(&f3, path);
    if (locked != INVALID_HANDLE_VALUE) CloseHandle(locked);
    write(path, "come and play");
    const PairFile unclear_file = LoadPair(&f5, path);
    DeleteFileW(path);
    write(twice, "host\r\n");
    const PairFile wrong_name = LoadPair(&f4, path);
    DeleteFileW(twice);
    Check(none == PairFile::None && good == PairFile::Good && is(f2, PairRole::Join, 192, 168, 1, 20) && locked != INVALID_HANDLE_VALUE && no_read == PairFile::NoRead && f3.role == PairRole::Alone &&
              unclear_file == PairFile::NotUnderstood && f5.role == PairRole::Alone && wrong_name == PairFile::WrongName && f4.role == PairRole::Alone && f1.role == PairRole::Alone,
          "pair file: read from the disk; one that cannot be opened, or that Notepad saved as coop.txt.txt, is told apart from no file at all");
    {
        char alone_file[200] = "";
        const int alone_file_n = AloneText(alone_file, sizeof(alone_file));
        write(path, alone_file);
        Pair f7, f8;
        f7.his_port = 7;
        const PairFile from_disk = LoadPair(&f7, path);
        DeleteFileW(path);
        const PairFile gone_again = LoadPair(&f8, path);
        if (from_disk != PairFile::Alone) printf("      (the installer's alone text from the disk: %d bytes, read as %d)\n", alone_file_n, static_cast<int>(from_disk));
        Check(alone_file_n > 0 && from_disk == PairFile::Alone && f7.role == PairRole::Alone && !f7.partner && f7.his_port == 7 && gone_again == PairFile::None && f8.role == PairRole::Alone,
              "pair file: read from the disk, the installer's alone text is alone; with the file gone it is no file at all, as before");
    }
    wchar_t real[MAX_PATH * 2], tiny[24];
    static wchar_t long_name[MAX_PATH * 2 + 40];
    for (size_t i = 0; i < ARRAYSIZE(long_name) - 1; ++i) long_name[i] = L'a';
    Pair f6;
    const wchar_t* tail = PairPath(real, ARRAYSIZE(real)) ? wcsstr(real, L"\\ds2coop\\coop.txt") : nullptr;
    Check(tail && !tail[17] && !PairPath(tiny, ARRAYSIZE(tiny)) && LoadPair(&f6, long_name) == PairFile::None && f6.role == PairRole::Alone,
          "pair file: it is looked for in the mod's folder next to the game; a path that does not fit is no file, and nothing is written past the end");
}

static void PairRehearsal() {
    if (!g_echo.freq) {
        LARGE_INTEGER f;
        QueryPerformanceFrequency(&f);
        g_echo.freq = f.QuadPart;
    }
    g_echo.on_title = false, g_echo.world_since = Now() - g_echo.freq * 60;
    if (!g_echo.sam_model) g_echo.sam_model = g_tsam.model;
    if (!g_pr_steam) PairFileRehearsal();
    if (!g_pr_steam) PresenceRehearsal();
    static PrPc host, guest, third, other;
    const uint16_t hp = PrFreePort(), gp = PrFreePort();
    auto never = [] { return false; };

    const bool started = PrOpen(&host, PrPair(PairRole::Host, 1, hp, 0, gp), 31, 0x1001) && PrOpen(&guest, PrPair(PairRole::Join, 2, gp, 1, hp), 31, 0x2001);
    if (!started) printf("      (host: %s, guest: %s)\n", host.wire.error ? host.wire.error : "-", guest.wire.error ? guest.wire.error : "-");
    PrRun({&host, &guest}, 3000, [&] { return PrOpenBoth(&host, &guest) && host.shown > 30 && guest.shown > 30; });
    uint32_t peer;
    memcpy(&peer, &host.wire.peer.sin_addr, 4);
    Check(started && PrOpenBoth(&host, &guest) && peer == PrAddress(2) && host.wire.peer.sin_port == NetOrder(gp) && host.wire.own_port && guest.wire.own_port,
          "pair: a host and the PC that calls it find each other over the sockets");
    Check(host.shown > 30 && guest.shown > 30 && !host.line->refused && !guest.line->refused && !host.wire.strangers && !host.wire.outside && !host.wire.dead && !guest.wire.dead,
          "pair: moments go both ways over the one line, and nothing is refused");
    {
        sockaddr_in nobody = host.wire.peer;
        nobody.sin_port = NetOrder(PrFreePort());
        const char junk[64] = {};
        Sleep(60);
        const LONG64 from = Now();
        for (int i = 0; i < 20; ++i) host.wire.f.out(host.wire.s, junk, sizeof(junk), 0, reinterpret_cast<const sockaddr*>(&nobody), sizeof(nobody));
        const double ms = static_cast<double>(Now() - from) * 1000.0 / static_cast<double>(g_echo.freq);
        int room = 0, size = sizeof(room);
        auto get = reinterpret_cast<decltype(&::getsockopt)>(GetProcAddress(GetModuleHandleW(L"ws2_32.dll"), "getsockopt"));
        const bool roomy = g_pr_steam || get && !get(host.wire.s, SOL_SOCKET, SO_RCVBUF, reinterpret_cast<char*>(&room), &size) && room >= 1 << 20;
        Check(ms < 250 && roomy, "wire: 20 sends while the thread waits take no time, and a burst of a second has room to wait in");
    }

    const int in = host.line->packets_in;
    const bool third_up = PrOpen(&third, PrPair(PairRole::Join, 3, gp, 1, hp), 31, 0x3001);
    PrRun({&host, &guest, &third}, 700, never);
    memcpy(&peer, &host.wire.peer.sin_addr, 4);
    Check(third_up && host.wire.strangers >= 2 && PrOpenBoth(&host, &guest) && PrState(&third) == LineState::Calling && peer == PrAddress(2) && host.line->his_mark == 0x2001 && host.line->packets_in > in &&
              !host.line->refused,
          "pair: while the line is open nobody else is heard: a third PC's calls are counted, not read");
    ClosePairWire(&third.wire);

    AcquireSRWLockExclusive(&guest.wire.lock);
    LeaveLine(guest.line, ToMicro(Now()));
    ReleaseSRWLockExclusive(&guest.wire.lock);
    PrRun({&host}, 1000, [&] { return PrState(&host) == LineState::Closed; });
    const bool left = PrState(&host) == LineState::Closed && host.line->end == LineEnd::Left;
    ClosePairWire(&guest.wire);
    AcquireSRWLockExclusive(&host.wire.lock);
    FreshLine(host.line), PairMeets(&host.wire);
    const bool nobody = !host.wire.peer.sin_family;
    OpenLine(host.line, {0x1108900, 31, 0x1002}, host.mine, host.his, ToMicro(Now()), &PairOut, &host.wire);
    ReleaseSRWLockExclusive(&host.wire.lock);
    host.shown = 0;
    const bool again = PrOpen(&third, PrPair(PairRole::Join, 3, gp, 1, hp), 31, 0x3002);
    PrRun({&host, &third}, 3000, [&] { return PrOpenBoth(&host, &third) && host.shown > 10; });
    memcpy(&peer, &host.wire.peer.sin_addr, 4);
    Check(left && nobody && again && PrOpenBoth(&host, &third) && peer == PrAddress(3) && host.shown > 10, "pair: after the partner left, the next meeting takes whoever calls then");
    ClosePairWire(&third.wire), ClosePairWire(&host.wire);

    PrOpen(&host, PrPair(PairRole::Host, 1, hp, 0, gp), 31, 0x1003);
    PrOpen(&third, PrPair(PairRole::Join, 3, gp, 1, hp), 31, 0x3003);
    PrOneHello(&third, &host);
    PrRun({&host}, 600, [&] { return host.wire.peer.sin_family != 0; });
    memcpy(&peer, &host.wire.peer.sin_addr, 4);
    const bool answered = host.wire.peer.sin_family && peer == PrAddress(3) && PrState(&host) == LineState::Calling;
    PrRun({&host}, static_cast<int>(kCallerForgot / 1000) + 1500, [&] { return !host.wire.peer.sin_family; });
    const bool forgotten = !host.wire.peer.sin_family;
    PrOpen(&third, PrPair(PairRole::Join, 3, gp, 1, hp), 31, 0x3004);
    PrOneHello(&third, &host);
    PrRun({&host}, 600, [&] { return host.wire.peer.sin_family != 0; });
    const LONG strangers = host.wire.strangers;
    PrOpen(&guest, PrPair(PairRole::Join, 2, gp, 1, hp), 31, 0x2003);
    PrRun({&host, &guest}, g_pr_steam ? 500 : 800, never);
    memcpy(&peer, &host.wire.peer.sin_addr, 4);
    const bool kept = host.wire.peer.sin_family && peer == PrAddress(3) && host.wire.strangers > strangers && PrState(&guest) == LineState::Calling && PrState(&host) == LineState::Calling;
    PrRun({&host, &guest}, static_cast<int>(kCallerForgot / 1000) + 4000, [&] { return PrOpenBoth(&host, &guest); });
    memcpy(&peer, &host.wire.peer.sin_addr, 4);
    if (!(answered && forgotten && kept && PrOpenBoth(&host, &guest))) printf("      (answered %d, forgotten %d, kept %d, host %d, guest %d, strangers %ld, misfits %ld, seat %d)\n", answered, forgotten, kept, static_cast<int>(PrState(&host)), static_cast<int>(PrState(&guest)), host.wire.strangers, host.wire.misfits, static_cast<int>(reinterpret_cast<const BYTE*>(&peer)[3]));
    Check(answered && forgotten && kept && PrOpenBoth(&host, &guest) && peer == PrAddress(2),
          "pair: a caller who never finishes is answered for a while (nobody else pushes him out meanwhile), then forgotten, and the next one gets in");
    bool kept_talking = false;
    for (int stretch = 0; stretch < 4 && !kept_talking; ++stretch) {
        const int out = host.line->packets_out;
        Sleep(700);
        kept_talking = host.line->packets_out > out + 5;
    }
    Check(kept_talking && PrOpenBoth(&host, &guest), "pair: while the game takes no steps, the thread says that this PC is still there");
    ClosePairWire(&guest.wire), ClosePairWire(&host.wire);

    PrOpen(&host, PrPair(PairRole::Host, 1, hp, 2, gp), 31, 0x1004);
    PrOpen(&third, PrPair(PairRole::Join, 3, gp, 1, hp), 31, 0x3004);
    PrRun({&host, &third}, 500, never), PrRun({&host, &third}, 8000, [&] { return host.wire.strangers >= 1; });
    const bool only = host.wire.strangers >= 1 && PrState(&host) == LineState::Calling && PrState(&third) == LineState::Calling && !host.line->his_mark;
    PrOpen(&guest, PrPair(PairRole::Host, 2, gp, 0, hp), 31, 0x2004);
    PrRun({&host, &third, &guest}, 15000, [&] { return PrOpenBoth(&host, &guest); });
    Check(only && PrOpenBoth(&host, &guest) && PrState(&third) == LineState::Calling && host.line->his_mark == 0x2004, "pair: a host that was given an address hears only that PC, and calls it too");
    ClosePairWire(&third.wire);

    if (!g_pr_steam) {
    ClosePairWire(&host.wire);
    PrOpen(&host, PrPair(PairRole::Host, 1, hp, 0, gp), 31, 0x1005);
    const bool second = PrOpen(&other, PrPair(PairRole::Join, 2, gp, 1, hp), 31, 0x4005);
    PrRun({&host, &other}, 3000, [&] { return PrOpenBoth(&host, &other); });
    Check(second && !other.wire.own_port && PrOpenBoth(&host, &other) && host.wire.peer.sin_port != NetOrder(gp), "pair: with his own port taken the caller still gets in");
    static PrPc late;
    late.line = Room<Line>(), FreshLine(late.line);
    Check(!OpenPairWire(&late.wire, PrPair(PairRole::Host, 1, hp, 0, gp)) && late.wire.error && strstr(late.wire.error, "in use") && late.wire.s == INVALID_SOCKET &&
              !OpenPairWire(&late.wire, PrPair(PairRole::Alone, 1, hp, 0, gp)) && !OpenPairWire(&late.wire, PrPair(PairRole::Join, 3, gp, 0, hp)),
          "pair: a host whose port is taken says so and does not start; nobody to play with does not start either");
    ClosePairWire(&other.wire);
    }
    ClosePairWire(&host.wire), ClosePairWire(&guest.wire);

    PrOpen(&host, PrPair(PairRole::Host, 1, hp, 2, gp), 31, 0x1006);
    PrOpen(&guest, PrPair(PairRole::Join, 2, gp, 1, hp), 32, 0x2006);
    PrRun({&host, &guest}, 3000, [&] { return PrState(&host) == LineState::Closed && PrState(&guest) == LineState::Closed; });
    Check(host.line->end == LineEnd::OtherMod && guest.line->end == LineEnd::OtherMod && !host.shown && !guest.shown && !host.line->packets_in && !guest.line->packets_in,
          "pair: another version of the mod on the other PC: both are told, and nothing else is read");
    ClosePairWire(&guest.wire), ClosePairWire(&host.wire);
    const auto settle = [] {
        for (int k = 0; g_pr_steam && k < 40; ++k, Sleep(10))
            for (int i = 1; i <= kPsPcs; ++i) SteamTidy(g_ps.pc[i].wire, ToMicro(Now()));
    };
    settle();
    PrOpen(&host, PrPair(PairRole::Host, 1, hp, 0, gp), 31, 0x1007);
    bool turned_away = true;
    for (int i = 0; i < 3; ++i) {
        ClosePairWire(&guest.wire), settle();
        PrOpen(&guest, PrPair(PairRole::Join, 2, gp, 1, hp), i < 2 ? 32 : 31, 0x2007 + static_cast<uint64_t>(i), i < 2 ? 0x1108900 : 0x1108901);
        PrRun({&host, &guest}, 1500, [&] { return PrState(&guest) == LineState::Closed; });
        const bool this_time = PrState(&guest) == LineState::Closed && guest.line->end == (i < 2 ? LineEnd::OtherMod : LineEnd::OtherGame) && PrState(&host) == LineState::Calling && !host.wire.peer.sin_family &&
                               host.wire.misfits > i && host.wire.misfit_game == (i == 2) && !host.line->packets_in;
        if (!this_time) printf("      (call %d: guest %d end %d, host %d, misfits %ld, game %d)\n", i, static_cast<int>(PrState(&guest)), static_cast<int>(guest.line->end), static_cast<int>(PrState(&host)), host.wire.misfits, host.wire.misfit_game);
        turned_away = turned_away && this_time;
    }
    ClosePairWire(&guest.wire);
    PrOpen(&guest, PrPair(PairRole::Join, 2, gp, 1, hp), 32, 0x2010);
    PrOpen(&third, PrPair(PairRole::Join, 3, gp, 1, hp), 31, 0x3007);
    PrRun({&host, &guest, &third}, 4000, [&] { return PrOpenBoth(&host, &third); });
    memcpy(&peer, &host.wire.peer.sin_addr, 4);
    Check(turned_away && PrOpenBoth(&host, &third) && peer == PrAddress(3) && PrState(&guest) != LineState::Open,
          "pair: a host that listens to anybody turns a caller with another version away and tells him, and goes on waiting: the right one gets in");
    ClosePairWire(&third.wire), ClosePairWire(&guest.wire), ClosePairWire(&host.wire);

    if (!g_pr_steam) {
    Pair strict = PrPair(PairRole::Host, 1, hp, 0, gp);
    strict.home_only = true;
    PrOpen(&host, strict, 31, 0x1007);
    PrOpen(&guest, PrPair(PairRole::Join, 2, gp, 1, hp), 31, 0x2007);
    PrRun({&host, &guest}, 600, never);
    Check(host.wire.outside >= 2 && !host.wire.strangers && PrState(&host) == LineState::Calling && !host.line->his_mark && !host.wire.peer.sin_family && !host.line->refused && host.wire.nobody >= 2,
          "pair: what does not come from a home network is not even looked at, and nothing is sent to nobody");
    ClosePairWire(&guest.wire), ClosePairWire(&host.wire);
    }

    host.word = kWordHere | 200, guest.word = kWordHere | kWordScene | 300;
    PrOpen(&host, PrPair(PairRole::Host, 1, hp, 0, gp), 31, 0x1008);
    PrOpen(&guest, PrPair(PairRole::Join, 2, gp, 1, hp), 31, 0x2008);
    PrRun({&host, &guest}, 3000, [&] { return PrOpenBoth(&host, &guest) && PrHisWord(&host) == guest.word && PrHisWord(&guest) == host.word; });
    const bool words = PrOpenBoth(&host, &guest) && PrHisWord(&host) == guest.word && PrHisWord(&guest) == host.word;
    PrRun({&host}, 1300, [&] { return (PrHisWord(&host) & kWordNoSteps) != 0; });
    const bool loads = PrHisWord(&host) == (guest.word | kWordNoSteps) && PrOpenBoth(&host, &guest);
    PrRun({&host, &guest}, 2000, [&] { return PrHisWord(&host) == guest.word; });
    Check(words && loads && PrHisWord(&host) == guest.word, "pair: each says where his Sam is with every packet; a game that takes no steps says so by itself, and takes it back with its next step");

    AcquireSRWLockExclusive(&host.wire.lock);
    const bool stuck = PairLeavesAtEnd(&host.wire);
    ReleaseSRWLockExclusive(&host.wire.lock);
    Check(!stuck && PrState(&host) == LineState::Open, "pair: the program ends while the line is busy: nobody waits, nothing is said");

    const bool at_end = PairLeavesAtEnd(&host.wire);
    PrRun({&guest}, 1500, [&] { return PrState(&guest) == LineState::Closed; });
    const int sent = host.line->packets_out;
    const LONG64 bytes = host.line->bytes_out;
    PairLeaves(&host.wire);
    Sleep(400);
    Check(at_end && PrState(&guest) == LineState::Closed && guest.line->end == LineEnd::Left && PrState(&host) == LineState::Closed && host.wire.left == 1 && host.line->packets_out == sent && host.line->bytes_out == bytes,
          "pair: when this PC's mod is off the other PC is told once that it left, and nothing more is sent");
    ClosePairWire(&guest.wire), ClosePairWire(&host.wire);
    PrOpen(&host, PrPair(PairRole::Host, 1, hp, 0, gp), 31, 0x1009);
    PrOpen(&guest, PrPair(PairRole::Join, 2, gp, 1, hp), 31, 0x2009);
    PrRun({&host, &guest}, 3000, [&] { return PrOpenBoth(&host, &guest); });
    const bool open_again = PrOpenBoth(&host, &guest);
    const LONG keep_dead = InterlockedExchange(&g_net.dead, 1);
    Sleep(400);
    InterlockedExchange(&g_net.dead, keep_dead);
    Check(open_again && host.wire.left == 1 && guest.wire.left == 1 && PrState(&host) == LineState::Closed && PrState(&guest) == LineState::Closed, "pair: the thread sees by itself that the mod is off, and leaves");
    ClosePairWire(&guest.wire), ClosePairWire(&host.wire);
    host.word = guest.word = 0;
}

static char g_pr_said[512][420];
static volatile LONG g_pr_lines = 0;
static void PrHear(const char* fmt, ...) {
    const LONG i = InterlockedIncrement(&g_pr_lines) - 1;
    va_list ap;
    va_start(ap, fmt);
    _vsnprintf_s(g_pr_said[i % 512], sizeof(g_pr_said[0]), _TRUNCATE, fmt, ap);
    va_end(ap);
}
static int PrSaid(const char* part) {
    int n = 0;
    for (int i = 0; i < 512 && i < g_pr_lines; ++i) n += strstr(g_pr_said[i], part) != nullptr;
    return n;
}
static void PairGameRehearsal(void (*record)(void*, int), void* with) {
    void (*const log_was)(const char*, ...) = g_log_now;
    g_pr_lines = 0, g_log_now = PrHear;
    static PrPc his;
    static PkOne one;
    alignas(8) static BYTE coordinator[0x100];
    const uint16_t hp = PrFreePort(), gp = PrFreePort(), region = 200;
    const BYTE* const keep_coordinator = Global(kAreaCoordinator);
    const int keep_mode = g_show.mode;
    const auto keep_bits = g_echo.s.bits0;
    const LONG64 scene_bit = kLeaveBits & -kLeaveBits;
    g_echo.s.bits0 &= ~kLeaveBits;
    memset(coordinator, 0, sizeof(coordinator));
    memcpy(coordinator + 0x50, &region, 2), coordinator[0xA8] = 1;
    SetGlobal(kAreaCoordinator, coordinator);
    g_echo.on_title = false, g_echo.world_since = Now() - g_echo.freq * 60;
    Presence seam = {};
    seam.open = seam.look = true, seam.now = seam.word_at = seam.moment_at = 5 * kSecond, seam.moments = 3, seam.apart = 5, seam.mine = kWordHere | 100;
    seam.his = MyWord(true, (1ll << 41 & kLeaveBits) != 0) | kWordHere;
    const bool dying = WhyGone(seam) != Gone::Scene;
    seam.his = MyWord(true, (1ll << 10 & kLeaveBits) != 0) | kWordHere;
    Check(dying && WhyGone(seam) == Gone::Scene, "two PCs: while he is in the Seam his body is not shown here; the moment in which he dies still is");
    const uint32_t w_here = MyWord(true, false), w_scene = MyWord(true, true), w_out = MyWord(false, false);
    Put32(coordinator, 0x30, 2);
    const uint32_t w_moving = MyWord(true, false);
    Put32(coordinator, 0x30, 0), coordinator[0xA8] = 0;
    const uint32_t w_unknown = MyWord(true, false);
    SetGlobal(kAreaCoordinator, nullptr);
    const uint32_t w_none = MyWord(true, false);
    coordinator[0xA8] = 1, SetGlobal(kAreaCoordinator, coordinator);
    Check(w_here == (kWordHere | 200) && w_scene == (kWordHere | kWordScene | 200) && w_out == 200 && w_moving == (kWordHere | kWordMoving | 200) && w_unknown == (kWordHere | kNoArea) && w_none == (kWordHere | kNoArea),
          "two PCs: my word says whether my Sam is in the world, in a scene or changing region, and in which region (unknown while the game does not say)");
    g_echo.s.bits0 |= kStandBits;
    const uint32_t w_paused = MyWord(true, false), w_paused_out = MyWord(false, false);
    g_echo.s.bits0 &= ~kStandBits;
    Check(w_paused == (kWordHere | kWordStands | 200) && w_paused_out == 200 && MyWord(true, false) == (kWordHere | 200),
          "two PCs: my word says that my game stands still while it is paused, and no longer when it runs again");

    SetApart();
    g_net.started = false, g_net.dead = 0, g_net.meetings = 0, g_net.shown = 0, g_net.lost_at = 0;
    g_two_pcs = false, g_pair = PairGlue{};
    g_echo.ring_count = 0, g_items.frames = 0;
    memset(static_cast<void*>(&g_looks.look), 0, sizeof(g_looks.look));
    ChooseLine(PairFile::Good, PrPair(PairRole::Host, 1, hp, 0, gp));
    auto mine_state = [&] {
        AcquireSRWLockExclusive(&g_pair.wire.lock);
        const LineState s = g_net.play->state;
        ReleaseSRWLockExclusive(&g_pair.wire.lock);
        return s;
    };
    Check(g_two_pcs && g_show.mode == kPartner && g_net.started && g_pair.file == PairFile::Good && g_pair.open && !g_pair.why && mine_state() == LineState::Calling && g_net.meetings == 1 &&
              g_show.lag == FromMicro(kPairDelay) && g_pair.wire.thread,
          "two PCs: with a coop.txt this PC opens its one line and waits for the other PC");

    int n = 0;
    double his_x = 5;
    bool he_steps = false, i_move = true;
    auto step = [&] {
        ++n;
        if (i_move) record(with, n);
        LineStep(true, g_tsam.e);
        if (he_steps) {
            PkMake(&one, n, 0);
            one.r.qpc = one.f.qpc = Now();
            PutD(one.r.transform, 0, Rd<double>(one.r.transform, 0) + his_x);
            const NewMoment m = {&one.r, &one.f, &one.g, ToMicro(one.r.qpc)};
            PrStep(&his, &m);
        }
        Sleep(4);
    };
    auto run = [&](int ms, auto&& done) {
        const ULONGLONG until = GetTickCount64() + static_cast<ULONGLONG>(ms);
        while (GetTickCount64() < until && !done()) step();
    };
    auto never = [] { return false; };
    auto is = [&](Gone g) { return [g] { return g_pair.gone == g; }; };
    auto back = [&] {
        run(5000, is(Gone::No));
        const bool not_at_once = g_pair.gone == Gone::No && !PairWants();
        run(3000, [&] { return PairWants(); });
        return not_at_once && g_pair.gone == Gone::No && PairWants();
    };
    auto he_calls = [&](uint64_t mark, uint64_t mod) {
        const bool up = PrOpen(&his, PrPair(PairRole::Join, 2, gp, 1, hp), mod, mark, static_cast<uint64_t>(g_echo.size));
        his.line->delay = kPairDelay;
        memset(static_cast<void*>(his.mine.looks), 0, sizeof(Looks));
        his.mine.looks->look = g_my_looks.look, his.mine.looks->look.known = true;
        return up;
    };
    run(150, never);
    Check(g_pair.gone == Gone::NoLine && !PairWants() && PairAway() && mine_state() == LineState::Calling && !g_echo.ring_count, "two PCs: nobody has called yet: no other Sam");
    {
        const bool quiet = !PrSaid("nobody answers");
        g_time_ahead += 11 * g_echo.freq;
        run(500, [&] { return PrSaid("nobody answers") > 0; });
        run(150, never);
        static char heard[8][1600];
        int hl = 0;
        LogPair([&](const char* text, auto... a) {
            if (hl < 8) sprintf_s(heard[hl++], text, a...);
        });
        bool counted = false;
        for (int i = 0; i < hl; ++i) counted = counted || (strstr(heard[i], "pair: ") && strstr(heard[i], "moments that made no sense 0, asked again for that 0"));
        Check(counted, "pair: the log says how many of his moments made no sense, and how often he was asked to begin again for that");
        bool reminded = false;
        for (int i = 0; i < hl; ++i) reminded = reminded || (strstr(heard[i], "STILL CALLING") && strstr(heard[i], "coop.txt") && strstr(heard[i], "Windows Firewall on both PCs?"));
        int to_nobody = -1, went_out = -1;
        for (int i = 0; i < hl; ++i)
            if (const char* at = strstr(heard[i], "(nobody to send to: ")) to_nobody = atoi(at + 20), went_out = strstr(heard[i], ", out ") ? atoi(strstr(heard[i], ", out ") + 6) : -1;
        if (!(to_nobody > 0 && to_nobody == went_out)) printf("      (out %d, to nobody %d)\n", went_out, to_nobody);
        Check(to_nobody > 0 && to_nobody == went_out && g_pair.wire.nobody == to_nobody, "two PCs: while nobody has called, the log says that the host's packets had nobody to go to");
        Check(quiet && PrSaid("calling for 10 s and nobody answers") == 1 && PrSaid("hellos of my own that came back: 0)") == 1 && PrSaid("does its coop.txt name this PC") == 1 &&
                  PrSaid("Windows Firewall on both PCs?") == 1 && mine_state() == LineState::Calling,
              "two PCs: nobody answers for 10 s: the log says so once, whole, with the three things to look at");
        Check(reminded, "two PCs: and while this PC keeps calling, the 5-second line of the log keeps saying it");
    }

    his.word = kWordHere | 200, he_steps = true;
    const bool called = he_calls(0x5001, kModBuild);
    run(6000, [&] { return g_pair.gone == Gone::No && PairWants(); });
    constexpr uint32_t kPlaceBits = (1u << kWordEarsShift) - 1;
    const double first_apart = g_pair.apart;
    if (!(first_apart > 2 && first_apart < 6)) printf("      (apart %.2f)\n", first_apart);
    if (g_pair.gone != Gone::No) printf("      (gone %d, my word %X, title %d, in for %lld, model %p)\n", static_cast<int>(g_pair.gone), g_pair.word, g_echo.on_title, (Now() - g_echo.world_since) / g_echo.freq, g_echo.sam_model);
    Check(called && mine_state() == LineState::Open && g_pair.gone == Gone::No && PairWants() && !PairAway() && g_looks.look.known && first_apart > 2 && first_apart < 6 && PairNear() && g_echo.ring_count >= 3 &&
              (g_pair.word & kPlaceBits) == (kWordHere | 200u) && g_net.meetings == 1 && his.shown > 10 && (PrHisWord(&his) & kPlaceBits) == (kWordHere | 200u) && PrHisWord(&his) >> kWordEarsShift,
          "two PCs: the other PC calls and says where its Sam is: a second later he may be made here, 5 m from my Sam, and the other PC has my Sam too");

    his.mine.looks->look.known = false;
    run(2500, is(Gone::NoLook));
    const bool no_outfit = g_pair.gone == Gone::NoLook && !g_looks.look.known && !PairWants() && PairAway();
    his.mine.looks->look.known = true;
    const bool outfit_back = back();
    Check(no_outfit && outfit_back && g_looks.look.known, "two PCs: while his PC does not tell his outfit he is not here; told again, he is back a second later");

    his.word = kWordHere | kWordScene | 200;
    run(2500, is(Gone::Scene));
    const bool scene = g_pair.gone == Gone::Scene && !PairWants() && PairAway() && strstr(PairAway(), "cutscene");
    his.word = kWordHere | 200;
    const bool scene_back = back();
    his.word = kWordHere | 300;
    run(2500, is(Gone::OtherArea));
    const bool other_region = g_pair.gone == Gone::OtherArea && !PairWants();
    his.word = kWordHere | kNoArea;
    const bool unknown_back = back();
    his.word = kWordHere | kWordMoving | 200;
    run(2500, is(Gone::Moving));
    const bool moving = g_pair.gone == Gone::Moving;
    his.word = kWordHere | 200;
    const bool moving_back = back();
    Check(scene && scene_back && other_region && unknown_back && moving && moving_back,
          "two PCs: he goes when he is in a cutscene, in another region or changing region, and is back a second after; a region that is not known hides nobody");
    {
        const LONG64 shown_at = g_show.event;
        g_show.event = 1;
        his.word = kWordHere | kWordStands | 200;
        run(2500, [&] { return g_pair.stands_seen != 0; });
        const bool not_yet = g_pair.stands_seen && !g_his_stands;
        g_show.event = Clock();
        step();
        const bool from_there = g_his_stands;
        run(2500, [&] { return g_his_stands; });
        const bool he_stands = g_his_stands && g_pair.gone == Gone::No && PairWants();
        g_echo.s.bits0 |= kStandBits;
        run(2500, [&] { return (PrHisWord(&his) & kWordStands) != 0; });
        const bool i_stand = (PrHisWord(&his) & kWordStands) && (g_pair.word & kWordStands) && g_pair.gone == Gone::No;
        g_echo.s.bits0 &= ~kStandBits;
        his.word = kWordHere | 200;
        run(2500, [&] { return !g_his_stands && !(PrHisWord(&his) & kWordStands); });
        Check(he_stands && i_stand && !g_his_stands && !(PrHisWord(&his) & kWordStands) && g_pair.gone == Gone::No && PairWants(),
              "two PCs: each PC tells the other while its game stands still (a pause), and that it runs again; nobody is taken out for it");
        g_show.event = 1;
        his.word = kWordHere | kWordStands | 200;
        const LONG64 word_from = Clock();
        run(2500, [&] { return g_his_stands; });
        const bool stood = g_his_stands && Clock() - word_from > g_echo.freq / 5;
        his.word = kWordHere | kWordStands | kWordScene | 200;
        run(2500, is(Gone::Scene));
        const bool let_go = g_pair.gone == Gone::Scene && !g_his_stands;
        his.word = kWordHere | 200;
        const bool here_again = back();
        Check(stood && let_go && here_again && !g_his_stands, "two PCs: a pause of his counts only while he is here: gone for another reason, it is not held on to");
        g_show.event = shown_at;
        Check(not_yet && from_there, "two PCs: his pause counts from the moment he is shown at, not from when his word came: what he did just before it is still shown");
    }

    he_steps = false;
    run(4500, is(Gone::NoWorld));
    const bool loading = g_pair.gone == Gone::NoWorld && mine_state() == LineState::Open;
    he_steps = true;
    const bool loaded = back();
    if (!loading || !loaded) printf("      (%d %d: gone %d, line %d)\n", loading, loaded, static_cast<int>(g_pair.gone), static_cast<int>(mine_state()));
    Check(loading && loaded, "two PCs: while his game takes no steps (it loads) he is gone, with the line still open; then he is back");

    his_x = kTooFar + 100;
    run(3000, is(Gone::Far));
    const bool beyond = g_pair.gone == Gone::Far && g_pair.too_far && !PairNear();
    his_x = (kTooFar + kBackNear) / 2;
    run(700, never);
    const bool still_far = g_pair.gone == Gone::Far;
    g_echo.s.bits0 |= scene_bit;
    run(2000, is(Gone::MeGone));
    const bool other_reason = g_pair.gone == Gone::MeGone;
    g_echo.s.bits0 &= ~scene_bit;
    run(1500, is(Gone::No));
    const bool far_kept = other_reason && g_pair.gone == Gone::Far && g_pair.too_far;
    his_x = kBackNear - 50;
    const bool nearer = back();
    Check(beyond && still_far && nearer && g_pair.apart > kBackNear - 60 && g_pair.apart < kBackNear - 45 && !PairNear(),
          "two PCs: beyond the far limit he is not made here, and he is back only when clearly nearer");
    Check(far_kept, "two PCs: another reason that hides him for a moment does not forget that he was too far");
    his_x = 5;
    run(400, never);

    g_echo.s.bits0 |= scene_bit;
    run(2000, [&] { return g_pair.gone == Gone::MeGone && (PrHisWord(&his) & kWordScene); });
    const bool me_gone = g_pair.gone == Gone::MeGone && (g_pair.word & kWordScene) && (PrHisWord(&his) & kWordScene) && !PairWants();
    const int during = his.line->moments_in;
    run(700, never);
    const bool nothing_sent = his.line->moments_in == during;
    g_echo.s.bits0 &= ~scene_bit;
    const bool me_back = back();
    Check(me_gone && nothing_sent && me_back && his.line->moments_in > during, "two PCs: while my Sam is in a cutscene nothing of him is sent, the other PC is told so, and nobody is made here; then both are back");
    g_echo.s.bits0 |= scene_bit, g_arriving = true;
    run(2000, is(Gone::MeGone));
    const int from = his.line->moments_in;
    run(700, never);
    const bool he_sees = g_pair.gone == Gone::MeGone && !PairWants() && !(PrHisWord(&his) & kWordScene) && (PrHisWord(&his) & kWordHere) && his.line->moments_in > from + 5;
    g_echo.s.bits0 &= ~scene_bit, g_arriving = false;
    Check(he_sees && back(), "two PCs: the scene in which my Sam arrives is sent like any other moment, and nobody is made here until it is over");

    bool i_am_there = true;
    auto loads = [&] {
        ++n;
        if (i_am_there) record(with, n);
        LineStep(i_am_there, i_am_there ? g_tsam.e : nullptr);
        PkMake(&one, n, 0);
        one.r.qpc = one.f.qpc = Now();
        PutD(one.r.transform, 0, Rd<double>(one.r.transform, 0) + his_x);
        const NewMoment m = {&one.r, &one.f, &one.g, ToMicro(one.r.qpc)};
        PrStep(&his, &m);
        Sleep(4);
    };
    const bool he_knew_my_look = his.his.looks->look.known;
    g_pair.fails = 3, g_pair.next_try = ToMicro(Now()) + 48 * kSecond;
    i_am_there = false;
    for (const ULONGLONG until = GetTickCount64() + 2500; GetTickCount64() < until && !(g_pair.gone == Gone::MeGone && !(PrHisWord(&his) & kWordHere) && !his.his.looks->look.known);) loads();
    const bool i_load = g_pair.gone == Gone::MeGone && !(g_pair.word & kWordHere) && !(PrHisWord(&his) & kWordHere) && !g_my_looks.look.known && !his.his.looks->look.known && !PairWants();
    i_am_there = true;
    for (const ULONGLONG until = GetTickCount64() + 5000; GetTickCount64() < until && !(g_pair.gone == Gone::No && PairWants() && his.his.looks->look.known);) loads();
    Check(he_knew_my_look && i_load && g_pair.gone == Gone::No && PairWants() && g_my_looks.look.known && his.his.looks->look.known && (PrHisWord(&his) & kWordHere),
          "two PCs: while my own game loads the other PC is told that my Sam is not there, and my outfit is told anew when I am back");

    const int stills = g_pair.stills, got = his.line->moments_in;
    i_move = false;
    run(1700, never);
    i_move = true;
    Check(g_pair.stills >= stills + 2 && g_pair.stills <= stills + 5 && his.line->moments_in >= got + 2 && g_pair.gone == Gone::No,
          "two PCs: while my game stands still (a pause, a menu) my newest pose is sent again twice a second: the other PC knows that I am still there");

    ClosePairWire(&his.wire);
    he_steps = false;
    run(4000, is(Gone::NoNews));
    const bool silent = g_pair.gone == Gone::NoNews && mine_state() == LineState::Open && !PairWants();
    he_steps = true;
    const bool again = he_calls(0x5002, kModBuild);
    run(8000, [&] { return g_net.meetings == 2 && g_pair.gone == Gone::No && PairWants(); });
    Check(silent && again && g_net.meetings == 2 && mine_state() == LineState::Open && g_pair.gone == Gone::No && PairWants() && g_looks.look.known && g_pair.hidden >= 6,
          "two PCs: his game is gone without a word: 2 s later he is hidden; it is started again: a new meeting begins at once, and he is back");

    PairLeaves(&his.wire);
    he_steps = false;
    run(3000, [&] { return g_net.meetings == 3 && g_pair.gone == Gone::NoLine; });
    AcquireSRWLockExclusive(&g_pair.wire.lock);
    const bool listens_to_all = !g_pair.wire.peer.sin_family;
    ReleaseSRWLockExclusive(&g_pair.wire.lock);
    Check(g_net.meetings == 3 && g_pair.gone == Gone::NoLine && !PairWants() && mine_state() == LineState::Calling && listens_to_all,
          "two PCs: he leaves: he is gone at once, and this PC waits for the next call, from anybody of the home network");
    ClosePairWire(&his.wire);
    static PrPc third;
    third.word = kWordHere | 200;
    const bool third_up = PrOpen(&third, PrPair(PairRole::Join, 3, gp, 1, hp), kModBuild, 0x7001, static_cast<uint64_t>(g_echo.size));
    for (const ULONGLONG until = GetTickCount64() + 4000; GetTickCount64() < until && !(mine_state() == LineState::Open && PrState(&third) == LineState::Open);) {
        record(with, ++n), LineStep(true, g_tsam.e), PrStep(&third, nullptr);
        Sleep(4);
    }
    uint32_t caller;
    memcpy(&caller, &g_pair.wire.peer.sin_addr, 4);
    Check(third_up && mine_state() == LineState::Open && PrState(&third) == LineState::Open && caller == PrAddress(3) && g_net.meetings == 3, "two PCs: after he left, the next meeting takes whoever of the home network calls then");
    g_names.on = true, g_names.said = true;
    PairGoes();
    for (const ULONGLONG until = GetTickCount64() + 700; GetTickCount64() < until;) record(with, ++n), LineStep(true, g_tsam.e), PrStep(&third, nullptr), Sleep(4);
    Check(PrState(&third) == LineState::Closed && third.line->end == LineEnd::Left && mine_state() == LineState::Closed && g_net.meetings == 3, "two PCs: I leave: he knows it at once, and no new line opens while my game goes to the title");
    NamesStep(true);
    Check(!g_names.said, "two PCs: I leave: my own game does not say that HE has disconnected");
    PairStays();
    run(3000, [&] { return g_net.meetings == 4; });
    ClosePairWire(&third.wire);

    const LONG64 poses = g_echo.ring_count;
    he_steps = true;
    static_assert(BuildOf("echo-test-1", "Dec 21 2026 10:00:00") != BuildOf("echo-test-1", "Dec 21 2026 10:00:01") && BuildOf("echo-test-1", "x") != BuildOf("echo-test-2", "x") &&
                  kModBuild == BuildOf(kEchoBuild, kBuiltAt) && kModBuild != BuildNumber(kEchoBuild), "the same name built again is another build");
    he_calls(0x5003, BuildOf(kEchoBuild, "Jan  1 2026 00:00:00"));
    run(4000, [&] { return g_pair.version_told && PrState(&his) == LineState::Closed; });
    run(300, never);
    Check(mine_state() == LineState::Calling && g_pair.gone == Gone::NoLine && !PairWants() && g_echo.ring_count == poses && g_pair.version_told && PrState(&his) == LineState::Closed &&
              his.line->end == LineEnd::OtherMod && PrSaid("calls with another version of the mod") == 1,
          "two PCs: another build of the mod on the other PC: both are told, nothing of him is read, no Sam is made, and this PC (it listens to anybody at home) goes on waiting");
    he_steps = false, ClosePairWire(&his.wire);
    const int open_told = PrSaid("line: open with the other PC (meeting 1)"), open_again = PrSaid("line: open with the other PC (meeting 2)");
    Check(open_told == 1 && open_again == 1, "two PCs: the log says once per meeting that the two PCs have found each other");

    static char told[12][1600];
    int lines = 0;
    auto note = [&](const char* text, auto... a) {
        if (lines < 12) sprintf_s(told[lines++], text, a...);
    };
    LogPair(note);
    bool no_address = true;
    for (int i = 0; i < lines; ++i) no_address = no_address && !strstr(told[i], "127.") && !strstr(told[i], "192.168");
    bool waiting_said = false, places_said = false;
    for (int i = 2; i < lines; ++i) waiting_said = waiting_said || (strstr(told[i], "STILL WAITING") && strstr(told[i], "another version of the mod")), places_said = places_said || strstr(told[i], "places");
    Check(lines >= 4 && !strncmp(told[0], "pair: ", 6) && strstr(told[0], "no line to the other PC") && strstr(told[0], "another version of the mod") && strstr(told[1], "packets in") &&
              strstr(told[1], "calls with another version") && waiting_said && places_said && no_address,
          "two PCs: the log says how the line is and why he is not here, and never an address");

    {
        const int told_before = PrSaid("very same file of the mod");
        const int meetings = g_net.meetings;
        he_steps = false, ClosePairWire(&his.wire);
        he_calls(0x5004, BuildOf(kEchoBuild, "Jan  1 2026 00:00:00"));
        he_steps = true;
        run(4000, [&] { return PrState(&his) == LineState::Closed; });
        run(200, never);
        const bool once = mine_state() == LineState::Calling && PrState(&his) == LineState::Closed && PrSaid("very same file of the mod") == told_before && told_before == 1 && g_net.meetings == meetings;
        he_steps = false, ClosePairWire(&his.wire);
        he_calls(0x5005, kModBuild);
        he_steps = true;
        run(6000, [&] { return mine_state() == LineState::Open && g_pair.gone == Gone::No; });
        char opened[80];
        sprintf_s(opened, "line: open with the other PC (meeting %d)", meetings);
        const bool right_file = mine_state() == LineState::Open && g_pair.gone == Gone::No && !g_pair.version_told && PrSaid(opened) == 1;
        if (!(once && right_file)) printf("      (once %d, right file %d, state %d, told %d, meetings %d of %d)\n", once, right_file, static_cast<int>(mine_state()), PrSaid("very same file of the mod"), g_net.meetings, meetings);
        Check(once && right_file, "two PCs: another build that calls again is told once and never ends the waiting; with the very same file the line opens at once");
        he_steps = false, ClosePairWire(&his.wire);
        const int over_before = PrSaid("line: over (");
        g_time_ahead += 11 * g_echo.freq;
        run(500, [&] { return mine_state() == LineState::Closed; });
        run(60, never);
        const bool lost = mine_state() == LineState::Closed && PrSaid("line: over (") == over_before + 1 && g_net.meetings == meetings;
        if (!lost) printf("      (state %d, over lines %d of %d, meetings %d of %d)\n", static_cast<int>(mine_state()), PrSaid("line: over ("), over_before + 1, g_net.meetings, meetings);
        g_time_ahead += 3 * g_echo.freq;
        run(500, [&] { return g_net.meetings == meetings + 1; });
        Check(lost && g_net.meetings == meetings + 1 && mine_state() == LineState::Calling, "two PCs: nothing from him for 10 s: the line is over, the log says why once, and 2 s later this PC calls again");
    }

    ClosePairWire(&g_pair.wire);
    g_pair = PairGlue{}, g_two_pcs = false, g_show.mode = keep_mode, g_net.started = false;
    ChooseLine(PairFile::NotUnderstood, Pair{});
    lines = 0;
    LogPair(note);
    run(100, never);
    Check(g_two_pcs && g_show.mode == kPartner && g_net.started && !g_pair.open && lines == 1 && strstr(told[0], "NO LINE") && strstr(told[0], "not understood") && !PairWants() && PairAway() && g_pair.gone == Gone::NoLine &&
              g_pair.wire.s == 0 && !g_pair.wire.thread,
          "two PCs: a coop.txt that is not understood: no line, nothing is opened, and no other Sam at all (never a copy of my own); the log says why");

    g_pair = PairGlue{}, g_two_pcs = false, g_net.started = false;
    ChooseLine(PairFile::Good, PrPair(PairRole::Join, 1, hp, 1, hp));
    run(1500, [&] { return g_pair.own_told; });
    Check(g_pair.open && g_pair.own_told && mine_state() == LineState::Calling && g_pair.gone == Gone::NoLine, "two PCs: an address in coop.txt that is this PC itself is noticed");
    ClosePairWire(&g_pair.wire);

    {
        g_pair = PairGlue{}, g_two_pcs = false, g_net.started = false;
        ChooseLine(PairFile::Good, PrPair(PairRole::Join, 1, hp, 2, gp));
        auto he_waits = [&](uint64_t mark, uint64_t mod) {
            ClosePairWire(&his.wire);
            const bool up = PrOpen(&his, PrPair(PairRole::Host, 2, gp, 0, hp), mod, mark, static_cast<uint64_t>(g_echo.size));
            his.line->delay = kPairDelay;
            memset(static_cast<void*>(his.mine.looks), 0, sizeof(Looks));
            his.mine.looks->look = g_my_looks.look, his.mine.looks->look.known = true;
            return up;
        };
        const int whole_before = PrSaid("It is tried again every 10 s");
        he_waits(0x6001, BuildOf(kEchoBuild, "Jan  1 2026 00:00:00"));
        he_steps = true;
        run(4000, [&] { return mine_state() == LineState::Closed && g_pair.version_told; });
        run(100, never);
        const int meetings = g_net.meetings;
        AcquireSRWLockExclusive(&g_pair.wire.lock);
        const LineEnd end = g_net.play->end;
        ReleaseSRWLockExclusive(&g_pair.wire.lock);
        const bool over = mine_state() == LineState::Closed && end == LineEnd::OtherMod && PrSaid("It is tried again every 10 s") == whole_before + 1 && g_pair.gone == Gone::NoLine && !PairWants();
        g_time_ahead += 11 * g_echo.freq;
        run(500, [&] { return g_net.meetings == meetings + 1; });
        const bool tried_again = g_net.meetings == meetings + 1;
        run(4000, [&] { return mine_state() == LineState::Closed; });
        run(200, never);
        const bool once = mine_state() == LineState::Closed && PrSaid("It is tried again every 10 s") == whole_before + 1 && PrState(&his) == LineState::Calling;
        he_steps = false, ClosePairWire(&his.wire);
        g_time_ahead += 11 * g_echo.freq;
        run(500, [&] { return g_net.meetings == meetings + 2; });
        g_time_ahead += 11 * g_echo.freq;
        run(300, never);
        static char heard_alone[12][1600];
        int ha = 0;
        LogPair([&](const char* text, auto... a) {
            if (ha < 12) sprintf_s(heard_alone[ha++], text, a...);
        });
        bool waiting_wrong = false, turned_wrong = false, calling_said = false;
        for (int i = 0; i < ha; ++i) {
            waiting_wrong = waiting_wrong || strstr(heard_alone[i], "STILL WAITING");
            turned_wrong = turned_wrong || strstr(heard_alone[i], "is turned away");
            calling_said = calling_said || strstr(heard_alone[i], "STILL CALLING");
        }
        const bool alone_said = mine_state() == LineState::Calling && g_net.meetings == meetings + 2 && !waiting_wrong && !turned_wrong && calling_said;
        if (!alone_said) printf("      (state %d, meetings %d of %d, STILL WAITING %d, turned away %d, STILL CALLING %d)\n", static_cast<int>(mine_state()), g_net.meetings, meetings + 2, waiting_wrong, turned_wrong, calling_said);
        Check(alone_said, "two PCs: I was the one refused for my build and the other PC has quit: my log says nobody answers, not that a caller is turned away");
        he_waits(0x6002, kModBuild);
        he_steps = true;
        g_time_ahead += 11 * g_echo.freq;
        run(6000, [&] { return mine_state() == LineState::Open && g_pair.gone == Gone::No; });
        const bool right_file = mine_state() == LineState::Open && g_pair.gone == Gone::No && !g_pair.version_told && g_net.meetings == meetings + 2;
        if (!(over && tried_again && once && right_file)) printf("      (over %d, tried again %d, once %d, right file %d; state %d, meetings %d of %d)\n", over, tried_again, once, right_file, static_cast<int>(mine_state()), g_net.meetings, meetings);
        Check(over && tried_again && once && right_file, "two PCs: the PC I call has another build: the line is over, told once and whole, and tried again every 10 s; with the very same file it opens");
        he_steps = false, ClosePairWire(&his.wire), ClosePairWire(&g_pair.wire);
    }

    g_two_pcs = false, g_show.mode = keep_mode, g_pair = PairGlue{};
    SetTogether();
    SetGlobal(kAreaCoordinator, keep_coordinator);
    g_echo.s.bits0 = keep_bits, g_his_stands = false;
    g_log_now = log_was;
}
