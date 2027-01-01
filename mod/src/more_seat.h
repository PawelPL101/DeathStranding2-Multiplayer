#pragma once
#include <stdarg.h>
#include <stdio.h>

namespace ds2coop {

constexpr uint16_t FriendPort(int from, int to) { return static_cast<uint16_t>(10 * from + to); }

struct MoreSeats {
    LONG taken = 0;
    bool lost = false;
    int64_t again = 0, told_at = 0;
    ds2more::Part part = ds2more::Part::None;
    int player = 0;
    int stopped = 0;
    volatile LONG dead = 0, talks = 0;
};
inline MoreSeats g_more;

inline ds2more::Seat& ThisSeat() { return ds2more::g_table.seat[kSeat]; }
inline void SeatStops() {
    if (g_pair.open) PairLeaves(&g_pair.wire), ClosePairWire(&g_pair.wire);
    g_pair = PairGlue{};
    g_more.stopped = 0;
}
inline void SeatTellsState() {
    ds2more::State& s = ThisSeat().state;
    const bool open = g_pair.open && g_pair.seen == LineState::Open;
    uint32_t address = 0;
    if (open) memcpy(&address, &g_pair.wire.peer.sin_addr, 4);
    s.address = address, s.body = g_body.entity, s.apart = g_pair.apart;
    if (const BYTE* const b = g_body.entity) memcpy(s.at, b + 0xE8, 24);
    strncpy_s(s.gone, GoneText(g_pair.gone), _TRUNCATE);
    InterlockedExchange(&ThisSeat().player, !g_pair.open ? 0 : kSeat > 1 ? g_more.player : g_pair.wire.pair.role == PairRole::Host ? 2 : 1);
    InterlockedExchange(&s.shown, g_body.entity != nullptr), InterlockedExchange(&s.open, open);
}
inline void SeatLine(bool world, BYTE* sam) {
    ds2more::Seat& s = ThisSeat();
    MoreSeats& m = g_more;
    if (!g_net.started) ChooseLine(PairFile::Menu, Pair{});
    if (m.taken != s.serial) {
        m.taken = s.serial;
        AcquireSRWLockShared(&s.lock);
        const ds2more::Order o = s.order;
        ReleaseSRWLockShared(&s.lock);
        SeatStops();
        m.part = o.part, m.player = o.player, m.again = 0, g_friend_link = o.part == ds2more::Part::Friend;
        if (o.part != ds2more::Part::None) {
            Pair p;
            p.role = o.calls ? PairRole::Join : PairRole::Host, p.partner = o.partner, p.local = o.local, p.home_only = o.home_only;
            p.port = o.port, p.his_port = o.his_port;
            if (o.steam) p.steam = &g_steam_wire, g_steam_wire.channel = SteamChannel(o.steam, o.player), g_steam_wire.only = o.player;
            if (o.steam) SeatSteam(g_steam_wire, o.player, static_cast<uint64_t>(ds2more::g_online.id[o.player]), ToMicro(Now()));
            ChooseLine(PairFile::Good, p);
        }
    }
    if (g_pair.wire.pair.steam) SeatSteam(g_steam_wire, m.player, static_cast<uint64_t>(ds2more::g_online.id[m.player]), ToMicro(Now()));
    if (m.part != ds2more::Part::None && !g_pair.open) {
        const int64_t now = ToMicro(Now());
        if (!m.again) m.again = now + 5 * kSecond;
        else if (now >= m.again) m.again = now + 5 * kSecond, g_pair.why = nullptr, OpenPair();
    }
    TellFiled();
    PairStep(world, sam);
}
inline void SeatTick(void* state) {
    if (g_more.dead || (!g_more.taken && !ThisSeat().serial)) return;
    if (!InterlockedExchange(&g_more.talks, 1)) g_more.told_at = 0;
    const auto phase = static_cast<LeavePhase>(ds2more::g_table.leaving);
    if (phase == LeavePhase::Gone) PairGoes();
    else if (g_leave.phase == LeavePhase::Gone) PairStays();
    g_leave.phase = phase;
    SeatTicks(state);
    SeatTellsState();
}
template <class LogFn>
inline void EchoLogLoop(LogFn log);
inline void SeatLeavesAtTheEnd() { PairLeavesAtTheEnd(); }
inline void SeatSays(const char* fmt, ...) {
    const auto log = ds2more::g_table.log;
    if (!log) return;
    char line[900];
    va_list ap;
    va_start(ap, fmt);
    _vsnprintf_s(line, sizeof(line), _TRUNCATE, fmt, ap);
    va_end(ap);
    log("[link %d] %s", kSeat, line);
}
inline DWORD WINAPI SeatLogThread(void*) {
    __try {
        while (!g_more.talks) Sleep(500);
        g_log_now = &SeatSays;
        EchoLogLoop(&SeatSays);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
    }
    return 0;
}
inline bool SeatPrepares(BYTE* base, size_t size) {
    g_want_apart = true, g_want_places = true;
    return PrepareEcho(base, size);
}
inline bool SeatOpens(BYTE* base) {
    if (!OpenEcho(base)) return false;
    ds2more::Seat& s = ThisSeat();
    s.leaves = &SeatLeavesAtTheEnd, s.tick = &SeatTick;
    if (const HANDLE t = CreateThread(nullptr, 0, &SeatLogThread, nullptr, 0, nullptr)) CloseHandle(t);
    return true;
}

struct Roster {
    volatile LONG me = 0;
    volatile uint32_t address[ds2more::kPlayers + 1] = {};
    volatile LONG64 at = 0;
};
inline Roster g_roster;
constexpr int64_t kRosterEvery = kSecond, kRosterFor = 5 * kSecond;
inline int64_t g_roster_out = 0;
inline void RosterOut(PairWire* w, int64_t now) {
    if (w->pair.role != PairRole::Host || !w->peer.sin_family || !w->line || w->line->state != LineState::Open || now - g_roster_out < kRosterEvery) return;
    g_roster_out = now;
    uint32_t a[ds2more::kPlayers + 1] = {};
    for (int i = 1; i <= ds2more::kSeats; ++i)
        if (ds2more::g_table.seat[i].state.open) a[i + 1] = ds2more::g_table.seat[i].state.address;
    BYTE p[kHelloBytes];
    FindPacket(p, kRoster, w->line->me.game, w->line->me.mod, static_cast<uint64_t>(kSeat + 1) | static_cast<uint64_t>(a[2]) << 32, a[3] | static_cast<uint64_t>(a[4]) << 32);
    w->f.out(w->s, reinterpret_cast<const char*>(p), sizeof(p), 0, reinterpret_cast<const sockaddr*>(&w->peer), sizeof(w->peer));
}
inline void RosterIn(const PairWire& w, const BYTE* packet, int n, int64_t now) {
    if (w.pair.role != PairRole::Join || !GoodFindPacket(packet, n, kRoster) || Rd<uint64_t>(packet, 13) != w.line->me.game || Rd<uint64_t>(packet, 21) != w.line->me.mod) return;
    const int me = static_cast<int>(Rd<uint32_t>(packet, 29));
    if (me < 2 || me > ds2more::kPlayers) return;
    g_roster.address[2] = Rd<uint32_t>(packet, 33), g_roster.address[3] = Rd<uint32_t>(packet, 37), g_roster.address[4] = Rd<uint32_t>(packet, 41);
    InterlockedExchange(&g_roster.me, me), InterlockedExchange64(&g_roster.at, now);
}
inline bool PairSendsOn(PairWire* w, const BYTE* packet, int n, const sockaddr_in& from) {
    if (w->pair.role != PairRole::Host || w->pair.partner || kSeat != 1 || w->line->state != LineState::Open || n != kHelloBytes || packet[0] != kHello || HelloFit(w->line, packet, n) > 1) return false;
    for (int i = 2; i <= ds2more::kSeats; ++i) {
        const ds2more::Seat& s = ds2more::g_table.seat[i];
        if (s.order.part != ds2more::Part::Host || s.state.open) continue;
        BYTE p[kHelloBytes];
        FindPacket(p, kNextSeat, w->line->me.game, w->line->me.mod, w->line->me.mark, s.order.port);
        w->f.out(w->s, reinterpret_cast<const char*>(p), sizeof(p), 0, reinterpret_cast<const sockaddr*>(&from), sizeof(from));
        return true;
    }
    return false;
}
inline bool SeatFree() {
    for (int i = 2; i <= ds2more::kSeats; ++i)
        if (ds2more::g_table.seat[i].order.part == ds2more::Part::Host && !ds2more::g_table.seat[i].state.open) return true;
    return false;
}
inline bool PairSentOn(PairWire* w, const BYTE* packet, int n) {
    if (w->pair.role != PairRole::Join || w->line->state == LineState::Open || !GoodFindPacket(packet, n, kNextSeat)) return false;
    const uint64_t port = Rd<uint64_t>(packet, 37);
    if (port <= w->pair.his_port || port > static_cast<uint64_t>(w->pair.his_port) + ds2more::kSeats) return false;
    w->peer.sin_port = NetOrder(static_cast<uint16_t>(port)), w->sent_on = ToMicro(Now());
    return true;
}
constexpr int64_t kSentOnFor = 3 * kSecond;
inline void PairAsksAgain(PairWire* w, int64_t now) {
    if (!w->sent_on || now - w->sent_on < kSentOnFor) return;
    w->sent_on = 0;
    if (w->pair.role == PairRole::Join && w->pair.partner && w->line->state != LineState::Open) w->peer.sin_port = NetOrder(w->pair.his_port);
}
inline void MoreStep() {
    InterlockedExchange(&ds2more::g_table.leaving, static_cast<LONG>(g_leave.phase));
    const PairWire& w = g_pair.wire;
    const bool open = g_pair.open && g_pair.seen == LineState::Open, home = g_two_pcs && g_pair.open && !w.pair.steam && !g_echo.off;
    ds2more::g_table.me = !g_two_pcs || !g_pair.open ? 0 : w.pair.role == PairRole::Host ? 1 : w.pair.steam ? static_cast<int>(ds2more::g_online.me) : static_cast<int>(g_roster.me);
    ds2more::Order order[ds2more::kSeats + 1];
    const int64_t now = ToMicro(Now());
    if (home && w.pair.role == PairRole::Host && !w.pair.partner && w.own_port)
        for (int i = 2; i <= ds2more::kSeats; ++i) {
            ds2more::Order& o = order[i];
            o.part = ds2more::Part::Host, o.local = w.pair.local, o.port = static_cast<uint16_t>(w.pair.port + i - 1), o.his_port = o.port, o.home_only = w.pair.home_only, o.player = i + 1;
        }
    else if (home && open && w.pair.role == PairRole::Join && g_roster.me && now - g_roster.at < kRosterFor)
        for (int p = 2, seat = 2; p <= ds2more::kPlayers; ++p) {
            const int me = g_roster.me;
            if (p == me) continue;
            ds2more::Order& o = order[seat++];
            const uint32_t address = g_roster.address[p];
            if (!address) continue;
            o.part = ds2more::Part::Friend, o.calls = me > p, o.partner = address, o.local = w.pair.local, o.home_only = w.pair.home_only, o.player = p;
            o.port = static_cast<uint16_t>(w.pair.his_port + FriendPort(me, p)), o.his_port = static_cast<uint16_t>(w.pair.his_port + FriendPort(p, me));
        }
    const int number = static_cast<int>(ds2more::g_online.me);
    if (g_two_pcs && g_pair.open && w.pair.steam && !g_echo.off && number)
        for (int p = 2, seat = 2; p <= ds2more::kPlayers && seat <= ds2more::kSeats; ++p) {
            if (p == number || (number == 1 && p == 2)) continue;
            ds2more::Order& o = order[seat++];
            if (!ds2more::g_online.id[p]) continue;
            o.part = number == 1 ? ds2more::Part::Host : ds2more::Part::Friend, o.calls = number > p, o.partner = SteamLabel(p), o.player = p, o.steam = number;
        }
    for (int i = 2; i <= ds2more::kSeats; ++i) ds2more::Tell(i, order[i]);
    SeatTellsState();
}

}
