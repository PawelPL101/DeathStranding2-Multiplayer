#pragma once
#include <intrin.h>

constexpr int kMrHooks = 3;
static Detour g_mr_hook[kMrHooks];
static int g_mr_trace[8], g_mr_told;
static const BYTE* g_mr_from[kMrHooks];
template <int I> __declspec(noinline) static int MrHook(int x) {
    g_mr_from[I] = CameFrom(g_mr_hook[I], _ReturnAddress());
    if (g_mr_told < 8) g_mr_trace[g_mr_told++] = I;
    return reinterpret_cast<int (*)(int)>(g_mr_hook[I].call_original)(x) + 1;
}
static void* const g_mr_hooks[kMrHooks] = {reinterpret_cast<void*>(&MrHook<0>), reinterpret_cast<void*>(&MrHook<1>), reinterpret_cast<void*>(&MrHook<2>)};

static void MoreHooksRehearsal() {
    BYTE* const code = static_cast<BYTE*>(VirtualAlloc(nullptr, 0x1000, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE));
    NearPage page;
    const BYTE body[] = {0x8B, 0xC1, 0x83, 0xC0, 0x64, 0x90, 0x90, 0x90, 0xC3}, call[] = {0x48, 0x83, 0xEC, 0x28, 0xE8, 0x17, 0, 0, 0, 0x48, 0x83, 0xC4, 0x28, 0xC3};
    bool ready = code && page.Allocate(code, 0x1000);
    if (!ready) return Check(false, "more players: room for a little function");
    memcpy(code + 0x20, body, sizeof(body)), memcpy(code, call, sizeof(call));
    FlushInstructionCache(GetCurrentProcess(), code, 0x1000);
    BYTE was[16];
    memcpy(was, code + 0x20, 16);
    const auto asks = [&](int x) { return g_mr_told = 0, memset(g_mr_from, 0, sizeof(g_mr_from)), reinterpret_cast<int (*)(int)>(code)(x); };
    for (int i = 0; i < kMrHooks; ++i) g_mr_hook[i] = Detour{}, ready = g_mr_hook[i].Prepare(page, code + 0x20, g_mr_hooks[i], 5) && ready;
    ready = ready && page.Seal() && asks(5) == 105;
    int wrong = 0, runs = 0;
    const int orders[6][3] = {{0, 1, 2}, {0, 2, 1}, {1, 0, 2}, {1, 2, 0}, {2, 0, 1}, {2, 1, 0}};
    for (const auto& in : orders)
        for (const auto& out : orders) {
            bool on[kMrHooks] = {};
            const auto good = [&] {
                const int n = on[0] + on[1] + on[2], got = asks(5);
                bool ok = got == 105 + n && g_mr_told == n;
                for (int i = 0; i < kMrHooks; ++i) ok = ok && g_mr_from[i] == (on[i] ? code + 9 : nullptr) && g_mr_hook[i].written == on[i];
                for (int i = 0; ok && i < n; ++i) ok = on[g_mr_trace[i]] && (!i || g_mr_trace[i] != g_mr_trace[i - 1]);
                return ok;
            };
            for (const int i : in) wrong += !(g_mr_hook[i].Enable() && g_mr_hook[i].Enable() && (on[i] = true) && good()), ++runs;
            wrong += !(g_mr_trace[0] == in[2] && g_mr_trace[1] == in[1] && g_mr_trace[2] == in[0]);
            for (const int i : out) g_mr_hook[i].Disable(), g_mr_hook[i].Disable(), on[i] = false, wrong += !good(), ++runs;
            wrong += memcmp(was, code + 0x20, 16) != 0;
            g_mr_hook[in[0]].Enable(), g_mr_hook[in[1]].Enable(), g_mr_hook[in[0]].Disable(), g_mr_hook[in[2]].Enable(), g_mr_hook[in[0]].Enable();
            on[0] = on[1] = on[2] = true, wrong += !good(), ++runs;
            for (const int i : out) g_mr_hook[i].Disable(), on[i] = false, wrong += !good();
            wrong += memcmp(was, code + 0x20, 16) != 0;
        }
    Check(ready && runs == 252 && !wrong, "more players: three hooks on one place of the game: put in and taken out in any order, and twice, each is asked once, each knows who really called, and at the end the game's bytes are back");
    VirtualFree(page.mem, 0, MEM_RELEASE), VirtualFree(code, 0, MEM_RELEASE);
}

struct MrSent { BYTE p[kHelloBytes]; sockaddr_in to; };
static MrSent g_mr_sent[8];
static int g_mr_out;
static int WINAPI MrOut(SOCKET, const char* bytes, int n, int, const sockaddr* to, int) {
    if (n == kHelloBytes && g_mr_out < 8) memcpy(g_mr_sent[g_mr_out].p, bytes, kHelloBytes), memcpy(&g_mr_sent[g_mr_out].to, to, sizeof(sockaddr_in)), ++g_mr_out;
    return n;
}
static uint32_t MrAt(BYTE last) {
    const BYTE b[4] = {192, 168, 1, last};
    uint32_t a;
    return memcpy(&a, b, 4), a;
}
static const BYTE *g_mr_car[4], *g_mr_asked;
static void MrClears(ds2more::Table& t) {
    for (ds2more::Seat& s : t.seat) memset(static_cast<void*>(&s), 0, sizeof(s)), s.order = ds2more::Order{};
    t.me = 0, t.leaving = 0;
}

static void MoreRehearsal() {
    MoreHooksRehearsal();
    static ds2more::Table table_was;
    static PairGlue pair_was;
    ds2more::Table& t = ds2more::g_table;
    memcpy(static_cast<void*>(&table_was), &t, sizeof(t)), memcpy(static_cast<void*>(&pair_was), &g_pair, sizeof(g_pair));
    const bool two_was = g_two_pcs, off_was = g_echo.off;
    Line* const play_was = g_net.play;
    static Line line;
    MrClears(t), g_two_pcs = true, g_echo.off = false, g_roster_out = 0, g_roster.me = 0, g_roster.at = 0;

    memset(static_cast<void*>(&g_pair), 0, sizeof(g_pair));
    PairWire& w = g_pair.wire;
    FreshLine(&line);
    line.me = {0x1234, 0x777, 0x55}, line.state = LineState::Calling;
    w.line = &line, w.f.out = &MrOut, w.own_port = true, w.pair = Pair{}, w.pair.role = PairRole::Host, w.pair.port = 5000, w.pair.local = MrAt(1), g_pair.open = true;
    MoreStep();
    const ds2more::Order a = t.seat[2].order, b = t.seat[3].order;
    Check(t.me == 1 && a.part == ds2more::Part::Host && !a.calls && !a.partner && a.port == 5001 && a.player == 3 && b.part == ds2more::Part::Host && b.port == 5002 && b.player == 4 && a.local == MrAt(1) && t.seat[2].serial == 1,
          "more players: the host keeps two more places open, each on a port of its own, for player 3 and player 4");
    MoreStep();
    Check(t.seat[2].serial == 1 && t.seat[3].serial == 1, "more players: and what has not changed is not told again");
    w.pair.partner = MrAt(2), MoreStep();
    const bool named = t.seat[2].order.part == ds2more::Part::None;
    w.pair.partner = 0, w.pair.steam = &g_steam_wire, MoreStep();
    const bool steam = t.seat[2].order.part == ds2more::Part::None;
    w.pair.steam = nullptr, g_echo.off = true, MoreStep();
    const bool off = t.seat[2].order.part == ds2more::Part::None;
    g_echo.off = false, MoreStep();
    Check(named && steam && off && t.seat[2].order.part == ds2more::Part::Host, "more players: with one PC named in the file, over Steam, or with the mod switched off nobody else is waited for");

    sockaddr_in from = {}, other = {};
    from.sin_family = AF_INET, from.sin_port = NetOrder(6000);
    const uint32_t f2 = MrAt(2), f3 = MrAt(3);
    memcpy(&from.sin_addr, &f2, 4), other = from, memcpy(&other.sin_addr, &f3, 4);
    BYTE hello[kHelloBytes];
    FindPacket(hello, kHello, 0x1234, 0x777, 0x99, 0);
    Line caller;
    FreshLine(&caller);
    caller.me = {0x1234, 0x777, 0x99 | kMarkJoins};
    const bool early = PairSendsOn(&w, hello, sizeof(hello), other);
    line.state = LineState::Open, w.peer = from, g_pair.seen = LineState::Open;
    g_mr_out = 0;
    const int fit = HelloFit(&line, hello, sizeof(hello));
    const bool sent = PairSendsOn(&w, hello, sizeof(hello), other);
    const bool first = sent && g_mr_out == 1 && g_mr_sent[0].p[0] == kNextSeat && Rd<uint64_t>(g_mr_sent[0].p, 37) == 5001 && !memcmp(&g_mr_sent[0].to, &other, sizeof(other));
    if (!(!early && first)) printf("      (early %d sent %d out %d fit %d)\n", early, sent, g_mr_out, fit);
    t.seat[2].state.open = 1;
    const bool second = PairSendsOn(&w, hello, sizeof(hello), other) && g_mr_out == 2 && Rd<uint64_t>(g_mr_sent[1].p, 37) == 5002 && SeatFree();
    t.seat[3].state.open = 1;
    const bool full = !PairSendsOn(&w, hello, sizeof(hello), other) && g_mr_out == 2 && !SeatFree();
    Check(!early && first && second && full, "more players: who calls the host while player 2 plays is sent to the first free place, and to none when all four are there");
    const BYTE one = PlayersNow(false), all = PlayersNow(true);
    t.seat[3].state.open = 0;
    Check(one == 3 && all == 4 && PlayersNow(true) == 3 && kPlayersMost == 4, "more players: the list and the menu count everybody who is really there");

    t.seat[2].state.address = MrAt(7), t.seat[3].state.open = 1, t.seat[3].state.address = MrAt(8);
    SeatTellsState(), g_mr_out = 0, g_roster_out = 0;
    RosterOut(&w, 100 * kSecond), RosterOut(&w, 100 * kSecond + kSecond / 2);
    const BYTE* const r = g_mr_sent[0].p;
    const bool roster = g_mr_out == 1 && r[0] == kRoster && Rd<uint32_t>(r, 29) == 2 && Rd<uint32_t>(r, 33) == MrAt(2) && Rd<uint32_t>(r, 37) == MrAt(7) && Rd<uint32_t>(r, 41) == MrAt(8);
    RosterOut(&w, 102 * kSecond);
    Check(roster && g_mr_out == 2, "more players: once a second the host tells each friend which player he is and where the others are");

    BYTE told[kHelloBytes];
    PairWire his = {};
    static Line his_line;
    FreshLine(&his_line), his_line.me = {0x1234, 0x777, 0x66}, his_line.state = LineState::Calling;
    his.line = &his_line, his.pair.role = PairRole::Join, his.pair.partner = MrAt(1), his.pair.his_port = 5000, his.peer = from, his.peer.sin_port = NetOrder(5000);
    FindPacket(told, kNextSeat, 0x1234, 0x777, 0x55, 5002);
    const bool goes = PairSentOn(&his, told, sizeof(told)) && his.peer.sin_port == NetOrder(5002);
    PairMeets(&his);
    const bool again = his.peer.sin_port == NetOrder(5000);
    int bad = 0;
    for (const uint64_t port : {5000ull, 4999ull, 5004ull, 70536ull, 0ull}) FindPacket(told, kNextSeat, 0x1234, 0x777, 0x55, port), bad += PairSentOn(&his, told, sizeof(told));
    FindPacket(told, kNextSeat, 0x1234, 0x777, 0x55, 5001), told[40] ^= 1, bad += PairSentOn(&his, told, sizeof(told));
    FindPacket(told, kNextSeat, 0x1234, 0x777, 0x55, 5001), his_line.state = LineState::Open, bad += PairSentOn(&his, told, sizeof(told));
    Check(goes && again && !bad && his.peer.sin_port == NetOrder(5000), "more players: the friend goes to the place he is sent to, begins with the first one again next time, and does not follow nonsense");
    his_line.state = LineState::Calling;
    FindPacket(told, kNextSeat, 0x1234, 0x777, 0x55, 5001);
    const bool sent_on = PairSentOn(&his, told, sizeof(told)) && his.sent_on;
    const int64_t since_then = his.sent_on;
    PairAsksAgain(&his, since_then + 2 * kSecond);
    const bool patient = his.peer.sin_port == NetOrder(5001);
    PairAsksAgain(&his, since_then + 4 * kSecond);
    const bool asks_again = his.peer.sin_port == NetOrder(5000) && !his.sent_on;
    PairSentOn(&his, told, sizeof(told)), his_line.state = LineState::Open, PairAsksAgain(&his, his.sent_on + 4 * kSecond);
    Check(sent_on && patient && asks_again && his.peer.sin_port == NetOrder(5001), "more players: whose place was taken by somebody quicker asks the host again after 3 s, and who got in stays there");

    MrClears(t), g_roster.me = 0, g_roster.at = 0;
    memcpy(static_cast<void*>(&g_pair.wire.pair), &his.pair, sizeof(Pair)), g_pair.wire.pair.local = MrAt(9), line.state = LineState::Open;
    FindPacket(told, kRoster, 0x1234, 0x777, 3 | static_cast<uint64_t>(MrAt(2)) << 32, MrAt(3) | static_cast<uint64_t>(MrAt(4)) << 32);
    MoreStep();
    const bool alone = t.me == 0 && t.seat[2].order.part == ds2more::Part::None;
    const int64_t now = ToMicro(Now());
    RosterIn(w, told, sizeof(told), now), MoreStep();
    const ds2more::Order c = t.seat[2].order, d = t.seat[3].order;
    const bool lower = c.part == ds2more::Part::Friend && c.calls && c.partner == MrAt(2) && c.player == 2 && c.port == 5000 + 32 && c.his_port == 5000 + 23;
    const bool higher = d.part == ds2more::Part::Friend && !d.calls && d.partner == MrAt(4) && d.player == 4 && d.port == 5000 + 34 && d.his_port == 5000 + 43;
    Check(alone && t.me == 3 && lower && higher, "more players: player 3 calls player 2 and waits for player 4, each on ports that fit together");
    FindPacket(told, kRoster, 0x1234, 0x777, 3 | static_cast<uint64_t>(MrAt(2)) << 32, MrAt(3)), RosterIn(w, told, sizeof(told), now), MoreStep();
    const bool left = t.seat[2].order.part == ds2more::Part::Friend && t.seat[2].serial == 1 && t.seat[3].order.part == ds2more::Part::None;
    int took = 0;
    for (const auto& v : {std::pair<uint64_t, uint64_t>{0x1235, 4}, {0x1234, 1}, {0x1234, 5}}) FindPacket(told, kRoster, v.first, 0x777, v.second | static_cast<uint64_t>(MrAt(2)) << 32, 0), RosterIn(w, told, sizeof(told), now), took += g_roster.me != 3;
    InterlockedExchange64(&g_roster.at, now - 6 * kSecond), MoreStep();
    Check(left && !took && t.seat[2].order.part == ds2more::Part::None, "more players: who left is let go, the others stay; and without word from the host for 5 s every line between friends is closed");

    MrClears(t);
    static BYTE car[4];
    for (int i = 0; i < 4; ++i) g_mr_car[i] = car + i;
    ds2more::Rides &r1 = t.seat[1].rides, &r2 = t.seat[2].rides;
    r1.numbers = 4, r2.numbers = 9, t.me = 2, t.seat[1].player = 1, t.seat[2].player = 3;
    r1.number = [](const void* v) { return v == g_mr_car[0] ? 4 : 0; }, r2.number = [](const void* v) { return v == g_mr_car[3] ? 9 : 0; };
    r1.stands = [](const void* v) { return v == g_mr_car[1] ? 17 : 0; }, r2.stands = [](const void* v) { return v == g_mr_car[2] ? 17 : 0; };
    r1.stand = [](int n) -> void* { return n == 17 ? const_cast<BYTE*>(g_mr_car[1]) : nullptr; }, r2.stand = [](int n) -> void* { return n == 17 ? const_cast<BYTE*>(g_mr_car[2]) : nullptr; };
    r1.mine = [](int n) -> void* { return n == 4 ? const_cast<BYTE*>(g_mr_car[0]) : nullptr; }, r2.mine = [](int n) -> void* { return n == 9 ? const_cast<BYTE*>(g_mr_car[3]) : nullptr; };
    const int same = ds2more::NumberRide(2, car, 9), fresh = ds2more::NumberRide(1, car + 1, 4), next = ds2more::NumberRide(2, car + 2, 9);
    Check(same == 4 && fresh == 10 && next == 11, "more players: a vehicle of mine has one number for everybody, and no number comes twice");
    const int host_car = ds2more::NameRide(2, car + 1), third_car = ds2more::NameRide(1, car + 2), my_car = ds2more::NameRide(2, car);
    Check(host_car == (1 << 24 | 17) && third_car == (3 << 24 | 17) && my_car == (2 << 24 | 4) && ds2more::NamedRide(host_car) == car + 1 && ds2more::NamedRide(third_car) == car + 2 && ds2more::NamedRide(my_car) == car &&
              ds2more::NamedRide(2 << 24 | 9) == car + 3 && !ds2more::NamedRide(2 << 24 | 17) && !ds2more::NamedRide(4 << 24 | 17) && !ds2more::NamedRide(17) && !ds2more::NamedRide(0) && !ds2more::NamedRide(-1),
          "more players: the name of a vehicle says whose it is, so the same number of two owners is never mixed up");
    t.me = 0, t.seat[1].player = 0;
    Check(!ds2more::NameRide(2, car) && !ds2more::NameRide(2, car + 1) && !ds2more::NameRide(2, &t), "more players: whose it is not known gets no name");
    r2.led = [](const void* v) { return g_mr_asked = static_cast<const BYTE*>(v), v == g_mr_car[1]; };
    Check(ds2more::RideAsk(&ds2more::Rides::led, 1, car + 1) && !ds2more::RideAsk(&ds2more::Rides::led, 2, car + 1) && !ds2more::RideAsk(&ds2more::Rides::led, 1, car) && !ds2more::RideAsk(&ds2more::Rides::free, 1, car + 1),
          "more players: a question goes to the other lines and never to the one that asks");

    t.seat[2].built = [](int n) { return n == 11000; }, t.seat[3].cargo = [](uint64_t id) { return id == 77; }, t.seat[3].holds = [] { return "something"; };
    static Builds none = {};
    Check(MadeForHim(none, 11000) && !MadeHere(none, 11000) && !MadeForHim(none, 11001) && ds2more::CargoOfAnother(1, 77) && !ds2more::CargoOfAnother(3, 77) && !ds2more::CargoOfAnother(1, 78) && !strcmp(ds2more::OthersHold(1), "something") && !ds2more::OthersHold(3),
          "more players: a building or a piece of cargo that another line put here is not mine to pass on, and the save waits for every line");

    BYTE vehicle[0x700] = {};
    RideStand s = {};
    RideRow row = {};
    RidesIn in = {};
    t.seat[2].built = nullptr;
    in.now = 1000 * g_echo.freq, s.v = vehicle, s.weak = {}, s.number = 5, row.number = 5, row.serial = 8, row.how = kRideParked;
    static const BYTE* led;
    led = vehicle, t.seat[2].rides.led = [](const void* v) { return v == led; };
    const bool gone = !RideGoesWithAnother(s, row, in);
    s.weak.target = vehicle + 0x20;
    const bool goes_along = RideGoesWithAnother(s, row, in) && s.other == in.now;
    led = nullptr, in.now += 5 * g_echo.freq;
    const bool waits = RideGoesWithAnother(s, row, in);
    const LONG64 since = s.other;
    row.serial = 9;
    const bool told_place = !RideGoesWithAnother(s, row, in) && !s.other && s.led;
    row.serial = 8, s.other = since, s.other_serial = 8, s.led = false, in.now += 2 * g_echo.freq;
    const bool too_long = !RideGoesWithAnother(s, row, in) && !s.other && s.led;
    s.other = in.now - 1, s.other_serial = 8, row.how = kRideDriven;
    const bool driven = !RideGoesWithAnother(s, row, in) && !RideGoesWithAnother(s, row, in);
    Check(gone && goes_along && waits && told_place && too_long && driven,
          "more players: a vehicle that a third player drives is left to his line, and stays where he left it until its owner tells the new place, 6 s at the most");

    {
        static BYTE truck[0x900];
        const int truck_type = 1;
        const uint64_t nobody = ~0ull;
        const bool seats_on = g_seats.on, lead_on = g_lead_ride.on, shown = g_lead_ride.shown;
        BYTE* const v_was = g_lead_ride.v;
        const int number = g_lead_ride.number;
        MrClears(t), memcpy(truck + 0x490, &truck_type, 4), memcpy(truck + 0x4B0, &nobody, 8);
        g_seats.on = true, g_lead_ride.on = true, g_lead_ride.shown = true, g_lead_ride.v = truck, g_lead_ride.number = 5;
        const bool player = RideSeatFree(truck);
        g_lead_ride.number = -1;
        const bool stolen = RideSeatFree(truck);
        g_seats.on = seats_on, g_lead_ride.on = lead_on, g_lead_ride.shown = shown, g_lead_ride.v = v_was, g_lead_ride.number = number;
        Check(player && !stolen, "more players: there is a second seat in a truck with a number, a stolen one has its own, and none is offered in a truck without one");
    }
    {
        static BYTE list[0x8000], stolen[2][0x900];
        const void* const list_was = Global(kRideManager);
        memset(list, 0, sizeof(list)), memset(stolen, 0, sizeof(stolen));
        const int count = 2;
        const uint64_t looks = reinterpret_cast<uint64_t>(g_echo.base + kRideVtables[0]);
        for (int i = 0; i < 2; ++i) {
            const uint64_t v = reinterpret_cast<uint64_t>(stolen[i]);
            memcpy(stolen[i], &looks, 8), memcpy(stolen[i] + 0x498, &kOfEnemies, 4), stolen[i][0x720] = static_cast<BYTE>(i + 1);
            memcpy(list + 0x30 + static_cast<size_t>(i) * 0x110 + 0xA0, &v, 8);
        }
        memcpy(list + 0x7950, &count, 4), SetGlobal(kRideManager, list);
        const int one_number = CrewNumber(stolen[0]), two_number = CrewNumber(stolen[1]);
        const bool found = one_number > 0 && two_number > 0 && one_number != two_number && SeatNamed(one_number) == stolen[0] && SeatNamed(two_number) == stolen[1];
        const bool nobody = !SeatNamed(0) && !SeatNamed(one_number ^ two_number ^ 0x40000001) && !SeatNamed(2 << ds2more::kRideOwner | 9);
        SetGlobal(kRideManager, list_was);
        Check(found && nobody, "more players: a third player finds the stolen truck somebody sits in by its number, and no truck for any other number");
    }

    memcpy(static_cast<void*>(&t), &table_was, sizeof(t)), memcpy(static_cast<void*>(&g_pair), &pair_was, sizeof(g_pair));
    g_two_pcs = two_was, g_echo.off = off_was, g_net.play = play_was, g_roster.me = 0, g_roster.at = 0, g_roster_out = 0;
}
