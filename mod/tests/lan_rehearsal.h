#pragma once

static bool LfOpen(LanFind* l, uint64_t game, uint64_t mod, std::initializer_list<uint16_t> ports) {
    l->home_only = false;
    if (!OpenFind(l, game, mod, PrAddress(9))) return false;
    l->nets = 0;
    for (const uint16_t port : ports) {
        sockaddr_in& to = l->to[l->nets++];
        const uint32_t host = PrAddress(1);
        to = {}, to.sin_family = AF_INET, to.sin_port = NetOrder(port), memcpy(&to.sin_addr, &host, 4);
    }
    return true;
}
template <class Done> static void LfRun(LanFind* l, int ms, Done&& done) {
    const ULONGLONG until = GetTickCount64() + static_cast<ULONGLONG>(ms);
    while (GetTickCount64() < until && !done()) FindStep(l, ToMicro(Now())), Sleep(4);
}
static void LanRehearsal() {
    static PrPc host, other, guest;
    static LanFind find;
    const uint16_t hp = PrFreePort(), op = PrFreePort(), gp = PrFreePort();
    auto home = [](BYTE a, BYTE b, BYTE c, BYTE d) { const BYTE x[4] = {a, b, c, d}; return Rd<uint32_t>(x, 0); };

    PairSockets here;
    const char* const no_sockets = LoadSockets(&here);
    const SOCKET any = no_sockets ? INVALID_SOCKET : here.make(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    sockaddr_in everywhere = {}, stands = {}, away = {};
    const BYTE nowhere[4] = {192, 0, 2, 1};
    everywhere.sin_family = away.sin_family = AF_INET, away.sin_port = NetOrder(kHomePort), memcpy(&away.sin_addr, nowhere, 4);
    int stands_size = sizeof(stands);
    const auto name_of = reinterpret_cast<decltype(&::getsockname)>(GetProcAddress(LoadLibraryW(L"ws2_32.dll"), "getsockname"));
    const bool stood = any != INVALID_SOCKET && !here.bind_to(any, reinterpret_cast<const sockaddr*>(&everywhere), sizeof(everywhere)) && !name_of(any, reinterpret_cast<sockaddr*>(&stands), &stands_size);
    const LONG kept = g_here_kept;
    const bool stayed = stood && here.out(any, "x", 1, 0, reinterpret_cast<const sockaddr*>(&away), sizeof(away)) == 1 && g_here_kept == kept + 1;
    if (any != INVALID_SOCKET) here.close(any);
    Check(kHomePort != kModPort && kHomePort >= 42100, "tests: the port is one of their own, not the mod's");
    Check(stood && Rd<uint32_t>(reinterpret_cast<const BYTE*>(&stands.sin_addr), 0) == home(127, 0, 0, 1), "tests: a socket for every network stands on this PC alone");
    Check(stayed, "tests: what is meant for another PC does not leave this one");

    Check(EverybodyOn(home(10, 1, 2, 3), home(255, 255, 255, 0)) == home(10, 1, 2, 255) && EverybodyOn(home(172, 16, 5, 6), home(255, 240, 0, 0)) == home(172, 31, 255, 255) &&
              !EverybodyOn(home(10, 1, 2, 3), 0xFFFFFFFF) && !EverybodyOn(home(10, 1, 2, 3), 0) && !EverybodyOn(home(8, 8, 8, 8), home(255, 255, 255, 0)),
          "lan: everybody on a home network is reached; a network of one, or one that is not a home network, is left out");
    const bool opened = OpenFind(&find, 0x1108900, 31);
    bool only_home = true;
    for (int i = 0; i < find.nets; ++i) only_home = only_home && HomeAddress(Rd<uint32_t>(reinterpret_cast<const BYTE*>(&find.to[i].sin_addr), 0)) && find.to[i].sin_port == NetOrder(kHomePort);
    printf("      (this PC has %d home network(s))\n", find.nets);
    Check(opened && only_home, "lan: the search opens, and would ask only home networks");
    CloseFind(&find);

    const bool up = PrOpen(&host, PrPair(PairRole::Host, 1, hp, 0, gp), 31, 0x9001) && PrOpen(&other, PrPair(PairRole::Host, 1, op, 0, gp), 30, 0x9003) && LfOpen(&find, 0x1108900, 31, {hp, op});
    LfRun(&find, 3000, [&] { return find.count == 2; });
    const LanGame* mine = nullptr;
    const LanGame* old = nullptr;
    for (int i = 0; i < find.count; ++i) (find.games[i].port == hp ? mine : old) = &find.games[i];
    Check(up && mine && old && mine->fit == 1 && mine->mark == 0x9001 && mine->address == PrAddress(1) && old->fit == 3 && old->port == op, "lan: both open games are found; the one with another version of the mod is marked");
    Check(!host.wire.peer.sin_family && PrState(&host) == LineState::Calling && host.wire.asked >= 1 && !host.wire.strangers, "lan: being found changes nothing for the host: he waits as before");
    Pair picked;
    g_lan = {};
    const bool refused_old = old && !JoinLan(*old) && !g_lan.made;
    const bool took = mine && JoinLan(*mine) && g_lan.made && g_lan.pair.role == PairRole::Join && g_lan.pair.partner == PrAddress(1) && g_lan.pair.his_port == hp && g_lan.pair.home_only;
    picked = g_lan.pair, picked.local = PrAddress(2), picked.port = gp, picked.home_only = false;
    Check(refused_old && took, "lan: a found game can be picked, one with another version cannot");

    BYTE p[kHelloBytes];
    sockaddr_in from = {};
    const uint32_t a = PrAddress(1);
    from.sin_family = AF_INET, from.sin_port = NetOrder(1234), memcpy(&from.sin_addr, &a, 4);
    const int had = find.count;
    const LONG before = find.refused;
    FindPacket(p, kIHost, 0x1108900, 31, 0x77, find.mark ^ 2), TakeGame(&find, p, sizeof(p), from, 1);
    FindPacket(p, kWhoHosts, 0x1108900, 31, 0x77, find.mark), TakeGame(&find, p, sizeof(p), from, 1);
    FindPacket(p, kIHost, 0x1108900, 31, 0x77, find.mark), p[20] ^= 1, TakeGame(&find, p, sizeof(p), from, 1);
    FindPacket(p, kIHost, 0x1108900, 31, 0x77, find.mark), TakeGame(&find, p, sizeof(p) - 1, from, 1);
    find.home_only = true, TakeGame(&find, p, sizeof(p), from, 1), find.home_only = false;
    Check(find.count == had && find.refused == before + 5, "lan: an answer to somebody else, a question, a damaged or short packet and one from outside home are not taken");
    for (uint64_t i = 0; i < 12; ++i) {
        const int64_t now = ToMicro(Now());
        from.sin_port = NetOrder(static_cast<uint16_t>(2000 + i)), FindPacket(p, kIHost, 0x1108900, 31, 0x100 + i, find.mark), TakeGame(&find, p, sizeof(p), from, now);
    }
    const bool full = find.count == kLanGames && find.no_room == 12 - (kLanGames - had);
    const uint32_t b = PrAddress(5);
    memcpy(&from.sin_addr, &b, 4), FindPacket(p, kIHost, 0x1108900, 31, 0x9001, find.mark), TakeGame(&find, p, sizeof(p), from, ToMicro(Now()));
    Check(full && find.count == kLanGames && find.no_room == 12 - (kLanGames - had), "lan: the list never grows past its room, and one host seen over two networks is one game");

    const LONG asked = host.wire.asked;
    AcquireSRWLockExclusive(&host.wire.lock);
    const int64_t t = ToMicro(Now()) + kSecond;
    FindPacket(p, kWhoHosts, 0x1108900, 31, 0x55, 0);
    sockaddr_in asker = {};
    const uint32_t c = PrAddress(9);
    asker.sin_family = AF_INET, asker.sin_port = NetOrder(PrFreePort()), memcpy(&asker.sin_addr, &c, 4);
    for (int i = 0; i < 100; ++i) PairTakes(&host.wire, p, sizeof(p), asker, t + i * 1000);
    const LONG answers = host.wire.asked - asked;
    p[30] ^= 1;
    const LONG strangers = host.wire.strangers;
    PairTakes(&host.wire, p, sizeof(p), asker, t + kSecond);
    const bool bad = host.wire.strangers == strangers + 1 && host.wire.asked - asked == answers;
    host.wire.answered = 0;
    ReleaseSRWLockExclusive(&host.wire.lock);
    Check(answers == 5 && bad, "lan: a host answers a flood of questions only every 20 ms, and a damaged one never");

    const bool joins = PrOpen(&guest, picked, 31, 0x9002);
    PrRun({&host, &guest}, 3000, [&] { return PrOpenBoth(&host, &guest); });
    const bool open = joins && PrOpenBoth(&host, &guest);
    ClosePairWire(&other.wire);
    LfOpen(&find, 0x1108900, 31, {hp, op});
    const ULONGLONG until = GetTickCount64() + 700;
    while (GetTickCount64() < until) FindStep(&find, ToMicro(Now())), PrRun({&host, &guest}, 5, [] { return false; });
    Check(open && !find.count && PrOpenBoth(&host, &guest), "lan: the picked game is joined; a game that is full or closed is not found");
    from.sin_port = NetOrder(3000), FindPacket(p, kIHost, 0x1108900, 31, 0x500, find.mark), TakeGame(&find, p, sizeof(p), from, ToMicro(Now()));
    const bool there = find.count == 1;
    find.asked = ToMicro(Now()) + 60 * kSecond;
    FindStep(&find, find.games[0].heard + kGameForgot);
    const bool still = find.count == 1;
    FindStep(&find, find.games[0].heard + kGameForgot + 1);
    Check(there && still && !find.count, "lan: a game not heard of for 4 s leaves the list");
    ClosePairWire(&guest.wire), ClosePairWire(&host.wire);

    PrOpen(&host, PrPair(PairRole::Host, 1, hp, 2, gp), 31, 0x9004), LfOpen(&find, 0x1108900, 31, {hp});
    LfRun(&find, 400, [&] { return find.count > 0; });
    Check(!find.count && !host.wire.asked, "lan: a host that was given one PC answers no question");
    ClosePairWire(&host.wire), CloseFind(&find);

    Pair q;
    q.his_port = 7;
    Check(ReadPair("menu\r\n", 6, &q) == PairFile::Menu && q.his_port == 7 && ReadPair("menu 10.0.0.1", 13, &q) == PairFile::NotUnderstood && ReadPair("menu\nhost", 9, &q) == PairFile::NotUnderstood, "lan: coop.txt may say menu, and then nothing else");
    const bool two_was = g_two_pcs, apart_was = g_apart;
    const int mode_was = g_show.mode;
    const int64_t lag_was = g_show.lag;
    g_net.started = false, g_two_pcs = false, g_pair = PairGlue{}, g_lan = {};
    const bool set = SetApart();
    if (set) ChooseLine(PairFile::Menu, Pair{});
    LineStep(false, nullptr);
    const bool waits = set && g_net.started && g_two_pcs && g_pair.file == PairFile::Menu && !g_pair.open && g_pair.why && g_show.mode == kPartner;
    HostLan();
    g_lan.pair.local = PrAddress(1), g_lan.pair.port = hp, g_lan.pair.home_only = false;
    LineStep(false, nullptr);
    const bool opens = g_pair.open && g_pair.file == PairFile::Good && !g_pair.why && g_pair.wire.pair.role == PairRole::Host && g_pair.wire.own_port;
    const auto met = g_net.meetings;
    LineStep(false, nullptr);
    const bool once = g_pair.open && g_net.meetings == met;
    if (!(waits && opens && once)) printf("      (waits %d, opens %d, once %d, why %s)\n", waits, opens, once, g_pair.why ? g_pair.why : "-");
    Check(waits && opens && once, "lan: with menu no other PC is called until Host or Join is chosen; then the line opens");
    ClosePairWire(&g_pair.wire);
    g_pair = PairGlue{}, g_lan = {}, g_net.started = false;
    SetTogether();
    g_two_pcs = two_was, g_apart = apart_was, g_show.mode = mode_was, g_show.lag = lag_was;
}
