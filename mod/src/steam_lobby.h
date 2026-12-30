#pragma once

namespace ds2coop {

inline bool CleanName(char* out, const char* in);

constexpr int kLobbySeats = 2;
constexpr int kLobbyGames = 8, kLobbyLate = 4, kFriendNameRoom = 64;
constexpr int kLobbyFriendsOnly = 1, kFriendsAll = 4;
constexpr int kLobbyMade = 513, kLobbyEntered = 504, kLobbyInvite = 333;
constexpr int64_t kLobbyTurnEvery = kSecond / 20, kLobbyLookEvery = kSecond, kLobbyAskEvery = 3 * kSecond, kLobbyForgot = 3 * kSecond;
constexpr int64_t kLobbyAnswerFor = 20 * kSecond;
constexpr int64_t kLobbyAgain = 5 * kSecond, kLobbyNotSoon = 10 * kSecond, kLobbyNotHis = 60 * kSecond;
constexpr int64_t kLobbyGrace = 30 * kSecond;
constexpr int64_t kInviteGood = 300 * kSecond;
constexpr char kLobbyOurs[] = "ds2coop", kLobbyGame[] = "game", kLobbyMod[] = "mod", kLobbyPlayers[] = "players", kLobbyMost[] = "most";

struct SteamMade { int result, pad; uint64_t lobby; };
struct SteamEntered { uint64_t lobby; uint32_t rights; bool locked; uint32_t answer, pad; };
struct SteamPlays { uint64_t game; uint32_t address; uint16_t port, query; uint64_t lobby; };
struct SteamInvite { uint64_t lobby, who; };
static_assert(sizeof(SteamMade) == 16 && sizeof(SteamEntered) == 24 && offsetof(SteamEntered, answer) == 16 && sizeof(SteamPlays) == 24 && sizeof(SteamInvite) == 16);

struct LobbyPick {
    uint64_t lobby = 0, who = 0;
    bool operator==(const LobbyPick& o) const { return lobby == o.lobby && who == o.who; }
};
struct LobbyWant {
    PairRole role = PairRole::Alone;
    LobbyPick pick;
    int number = 0;
};
struct LobbyCall {
    uint64_t call = 0, lobby = 0;
    int64_t since = 0;
};
struct LobbyGame {
    uint64_t lobby = 0, who = 0;
    uint32_t number = 0;
    int fit = 0;
    int players = 0, most = 0;
    int64_t seen = 0, asked = 0, not_before = 0;
    char name[kFriendNameRoom] = {};
};
enum class LobbyDoes { Nothing, Making, Hosting, Entering, Inside };
struct SteamLobby;
struct SteamListener {
    const void* const* table;
    BYTE flags;
    int number;
    SteamLobby* to;
};
static_assert(offsetof(SteamListener, flags) == 8 && offsetof(SteamListener, number) == 12);

struct SteamLobby {
    const SteamCalls* f = &g_steam.f;
    SteamWire* wire = &g_steam_wire;
    uint64_t game = 0, mod = 0;
    SRWLOCK lock = SRWLOCK_INIT;
    LobbyWant want;
    bool looks = false;
    bool may_listen = false;
    int ready_for = 0;
    int players = 0;
    LobbyDoes now_does = LobbyDoes::Nothing;
    LobbyGame shown[kLobbyGames];
    int shows = 0;
    SteamInvite invite = {};
    int64_t invited_at = 0;
    SteamInvite seek = {};
    SteamInvite found = {};
    uint64_t found_for = 0;
    LobbyPick pick;
    bool anew = false, read_command = false, waits_told = false;
    LobbyDoes does = LobbyDoes::Nothing;
    LobbyWant has;
    uint64_t me = 0, lobby = 0, host = 0;
    uint64_t pick_host = 0;
    bool host_here = false, locked = false, stranger_told = false;
    LobbyCall call, late[kLobbyLate];
    LobbyGame games[kLobbyGames];
    int count = 0, said_players = 0, seen_before[5] = {-1, 0, 0, 0, 0};
    uint32_t numbers = 0;
    uint64_t seat_in[kSteamSeats + 1] = {};
    int64_t away[kSteamSeats + 1] = {};
    int64_t turned = 0, looked = 0, again = 0, opened = 0;
    SteamListener listener = {};
    bool listens = false;
    int made = 0, entered = 0, refused = 0, no_answer = 0, left_late = 0, no_room = 0, no_seat = 0, strangers = 0, senseless = 0, lost = 0, invites = 0, answer = 0;
};
inline SteamLobby g_steam_lobby;

template <class F> inline void LobbyLocked(SteamLobby& b, F&& f) {
    AcquireSRWLockExclusive(&b.lock);
    f();
    ReleaseSRWLockExclusive(&b.lock);
}
inline void LobbySays(SteamLobby& b, int ready_for) {
    LobbyLocked(b, [&] { b.ready_for = ready_for, b.now_does = b.does, b.players = b.said_players; });
}

inline int LobbyAnswer(SteamLobby& b, const LobbyCall& c, uint64_t* lobby) {
    void* const u = b.f->utils();
    bool failed = false;
    if (!u || !b.f->CallDone(u, c.call, &failed)) return 0;
    if (c.lobby) {
        SteamEntered e = {};
        const bool got = b.f->CallResult(u, c.call, &e, sizeof(e), kLobbyEntered, &failed) && !failed;
        b.answer = got ? static_cast<int>(e.answer) : -1, *lobby = c.lobby;
        return got && e.answer == 1 && e.lobby == c.lobby ? 1 : -1;
    }
    SteamMade m = {};
    const bool got = b.f->CallResult(u, c.call, &m, sizeof(m), kLobbyMade, &failed) && !failed;
    b.answer = got ? m.result : -1, *lobby = m.lobby;
    return got && m.result == 1 && m.lobby ? 1 : -1;
}
inline void LobbyPutLate(SteamLobby& b) {
    if (!b.call.call) return;
    int place = 0;
    for (int i = kLobbyLate - 1; i >= 0; --i)
        if (!b.late[i].call || (b.late[place].call && b.late[i].since < b.late[place].since)) place = i;
    b.late[place] = b.call, b.call = {};
}
inline void LobbyLate(SteamLobby& b, int64_t now) {
    for (LobbyCall& c : b.late) {
        if (!c.call) continue;
        const int answer_was = b.answer;
        uint64_t lobby = 0;
        const int a = LobbyAnswer(b, c, &lobby);
        b.answer = answer_was;
        if (!a && now - c.since < 600 * kSecond) continue;
        void* const m = b.f->lobbies();
        if (a == 1 && m && lobby != b.lobby && lobby != b.call.lobby) b.f->LeaveLobby(m, lobby), ++b.left_late;
        c = {};
    }
}
inline void LobbyOut(SteamLobby& b) {
    void* const m = b.f->lobbies();
    if (b.lobby && m) b.f->LeaveLobby(m, b.lobby);
    b.lobby = 0, b.host_here = false, b.does = LobbyDoes::Nothing;
}
inline void LobbyEnds(SteamLobby& b, int64_t now) {
    const bool was = b.does != LobbyDoes::Nothing;
    LobbyPutLate(b), LobbyOut(b);
    b.host = 0, b.again = 0, b.said_players = 0, b.stranger_told = false;
    for (int i = 1; i <= kSteamSeats; ++i) SeatSteam(*b.wire, i, 0, now), b.seat_in[i] = 0, b.away[i] = 0;
    for (LobbyGame& g : b.games) g.not_before = 0;
    LobbySays(b, 0);
    if (was) Event("steam: the lobby is left");
}
inline bool LobbyMayBegin(SteamLobby& b) {
    if (b.locked) return true;
    void* const u = b.f->user();
    if (!u || !b.f->lobbies() || !b.f->friends() || SteamLock(*b.wire)) return false;
    SteamRelay(*b.wire);
    b.me = b.f->MyId(u);
    return b.locked = b.me != 0;
}
inline bool LobbyNumber(SteamLobby& b, void* m, uint64_t lobby, const char* key, int base, uint64_t* out) {
    const char* const text = b.f->LobbyData(m, lobby, key);
    int n = 0;
    uint64_t value = 0;
    for (; text && text[n]; ++n) {
        const char c = text[n];
        const int d = c >= '0' && c <= '9' ? c - '0' : c >= 'A' && c <= 'F' ? c - 'A' + 10 : 99;
        if (d >= base || n == 16) return false;
        value = value * static_cast<uint64_t>(base) + static_cast<uint64_t>(d);
    }
    return n && (*out = value, true);
}
inline void LobbyReads(SteamLobby& b, void* m, LobbyGame& g) {
    uint64_t ours = 0, game = 0, mod = 0, players = 0, most = 0;
    g.fit = 0;
    if (!LobbyNumber(b, m, g.lobby, kLobbyOurs, 10, &ours) || ours != 1) return;
    if (!LobbyNumber(b, m, g.lobby, kLobbyGame, 16, &game) || !LobbyNumber(b, m, g.lobby, kLobbyMod, 16, &mod) || !LobbyNumber(b, m, g.lobby, kLobbyPlayers, 10, &players) ||
        !LobbyNumber(b, m, g.lobby, kLobbyMost, 10, &most) || !players || players > most || most < 2 || most > static_cast<uint64_t>(kSteamSeats))
        return void(++b.senseless);
    g.players = static_cast<int>(players), g.most = static_cast<int>(most);
    g.fit = game != b.game ? 2 : mod != b.mod ? 3 : 1;
}
inline bool LobbyWrites(SteamLobby& b, void* m, const char* key, const char* how, uint64_t value) {
    char text[24];
    sprintf_s(text, how, value);
    return b.f->SetLobbyData(m, b.lobby, key, text);
}
inline uint64_t LobbyOf(SteamLobby& b, uint64_t who) {
    void *const f = b.f->friends(), *const u = b.f->utils();
    SteamPlays p = {};
    if (!f || !u || !who || !b.f->FriendPlays(f, who, &p)) return 0;
    SecureZeroMemory(&p.address, sizeof(p.address));
    return p.game == b.f->AppId(u) ? p.lobby : 0;
}

inline void LobbyLooks(SteamLobby& b, int64_t now) {
    if (b.looked && now - b.looked < kLobbyLookEvery) return;
    b.looked = now;
    void *const f = b.f->friends(), *const u = b.f->utils(), *const m = b.f->lobbies();
    if (!f || !u || !m) return;
    const uint32_t app = b.f->AppId(u);
    int seen[5] = {b.f->FriendCount(f, kFriendsAll), 0, 0, 0, 0};
    for (int i = 0; i < seen[0] && i < 2000; ++i) {
        const uint64_t who = b.f->FriendAt(f, i, kFriendsAll);
        SteamPlays p = {};
        if (!who || !b.f->FriendPlays(f, who, &p)) continue;
        SecureZeroMemory(&p.address, sizeof(p.address));
        if (p.game != app) continue;
        ++seen[1];
        if (!p.lobby || p.lobby == b.lobby) continue;
        ++seen[2];
        int k = 0;
        while (k < b.count && b.games[k].lobby != p.lobby) ++k;
        if (k == kLobbyGames) { ++b.no_room; continue; }
        LobbyGame& g = b.games[k];
        if (k == b.count) ++b.count, g = LobbyGame{}, g.lobby = p.lobby, g.number = ++b.numbers;
        if (g.seen != now) {
            if (g.who != who) g.who = who, g.name[0] = 0;
            g.seen = now;
            if (!g.name[0]) CleanName(g.name, b.f->FriendName(f, who));
            if (g.lobby == b.has.pick.lobby && !b.pick_host) b.pick_host = who;
        }
    }
    int kept = 0;
    for (int i = 0; i < b.count; ++i) {
        if (now - b.games[i].seen > kLobbyForgot || b.games[i].lobby == b.lobby) continue;
        if (kept != i) b.games[kept] = b.games[i];
        LobbyGame& g = b.games[kept++];
        if (!g.asked || now - g.asked >= kLobbyAskEvery) g.asked = now, b.f->AskLobbyData(m, g.lobby);
        LobbyReads(b, m, g);
        seen[3] += g.fit != 0, seen[4] += g.fit == 1;
    }
    b.count = kept;
    LobbyLocked(b, [&] {
        b.shows = 0;
        for (int i = 0; i < b.count; ++i)
            if (b.games[i].fit) b.shown[b.shows++] = b.games[i];
    });
    if (memcmp(seen, b.seen_before, sizeof(seen)))
        memcpy(b.seen_before, seen, sizeof(seen)), Event("steam: %d friends, %d in this game, %d with a lobby, %d of this mod, %d that fit", seen[0], seen[1], seen[2], seen[3], seen[4]);
}

inline void LobbySeeks(SteamLobby& b, const SteamInvite& seek) {
    for (int i = 0; i < b.count; ++i) {
        const LobbyGame& g = b.games[i];
        if (g.fit != 1 || g.players >= g.most || (g.lobby != seek.lobby && LobbyOf(b, seek.who) != g.lobby)) continue;
        return LobbyLocked(b, [&] { b.found = {g.lobby, seek.who ? seek.who : g.who}, b.found_for = seek.lobby; });
    }
}

inline void LobbyDoor(SteamLobby& b, int64_t now) {
    void *const m = b.f->lobbies(), *const f = b.f->friends();
    if (!m || !f) return;
    uint64_t in[16];
    int others = 0;
    bool here = false;
    for (int i = 0, n = b.f->MemberCount(m, b.lobby); i < n && others < 16; ++i) {
        const uint64_t id = b.f->MemberAt(m, b.lobby, i);
        if (id == b.me) here = true;
        else if (id) in[others++] = id;
    }
    if (!here || b.f->LobbyOwner(m, b.lobby) != b.me) {
        ++b.lost, LobbyOut(b), b.again = now + kLobbyAgain, LobbySays(b, 0);
        return Event("steam: the lobby is gone. A new one in 5 s");
    }
    for (int s = 2; s <= kSteamSeats; ++s) {
        const uint64_t id = SteamAt(*b.wire, s);
        bool inside = false;
        for (int i = 0; i < others; ++i) inside = inside || in[i] == id;
        if (!id) continue;
        if (inside) b.seat_in[s] = b.lobby, b.away[s] = 0;
        else if (b.seat_in[s] == b.lobby && b.wire->open && b.wire->seat[s].state == kSteamConnected && (!b.away[s] || now - b.away[s] < kLobbyGrace)) {
            if (!b.away[s]) b.away[s] = now, Event("steam: a player is not in the lobby any more, but the line to him lives: his seat is kept for 30 s");
        } else if (b.seat_in[s] == b.lobby || now - b.opened > kLobbyGrace) b.away[s] = 0, SeatSteam(*b.wire, s, 0, now), b.seat_in[s] = 0, Event("steam: a player left the lobby");
    }
    for (int i = 0; i < others; ++i) {
        if (SteamSeatWith(*b.wire, in[i])) continue;
        if (!b.f->IsFriend(f, in[i], kFriendsAll)) {
            if (!b.stranger_told) b.stranger_told = true, ++b.strangers, Event("steam: somebody in the lobby is no friend of this account: he gets no seat");
            continue;
        }
        int s = 2;
        while (s <= kLobbySeats && SteamAt(*b.wire, s)) ++s;
        if (s > kLobbySeats) { ++b.no_seat; continue; }
        SeatSteam(*b.wire, s, in[i], now), b.seat_in[s] = b.lobby;
        Event("steam: a player came into the lobby");
    }
    if (b.said_players != others + 1 && LobbyWrites(b, m, kLobbyPlayers, "%llu", static_cast<uint64_t>(others + 1))) b.said_players = others + 1, LobbySays(b, b.has.number);
}
inline bool g_lobby_waits = true;
inline bool HostIsIn() { return !g_lobby_waits || (!g_echo.on_title && g_echo.world_since && g_echo.sam_model && Now() - g_echo.world_since > g_echo.freq * kSettles); }
inline void LobbyHosts(SteamLobby& b, int64_t now) {
    void* const m = b.f->lobbies();
    if (!m) return;
    if (b.does == LobbyDoes::Nothing) {
        if (now < b.again || !HostIsIn()) return;
        b.call = {b.f->CreateLobby(m, kLobbyFriendsOnly, kLobbySeats), 0, now}, b.does = LobbyDoes::Making;
        if (!b.call.call) return b.does = LobbyDoes::Nothing, b.again = now + kLobbyAgain, Event("steam: a lobby cannot be asked for. Tried again in 5 s");
        return LobbySays(b, 0);
    }
    if (b.does == LobbyDoes::Hosting) return LobbyDoor(b, now);
    uint64_t lobby = 0;
    const int a = LobbyAnswer(b, b.call, &lobby), ms = static_cast<int>((now - b.call.since) / 1000);
    if (!a && now - b.call.since < kLobbyAnswerFor) return;
    if (a != 1) {
        a ? ++b.refused : ++b.no_answer;
        if (!a) LobbyPutLate(b);
        b.call = {}, b.does = LobbyDoes::Nothing, b.again = now + kLobbyAgain, LobbySays(b, 0);
        return a ? Event("steam: lobby asked for, answer after %d ms, result %d: none was made. Tried again in 5 s", ms, b.answer) : Event("steam: lobby asked for, NO answer in %d ms. Tried again in 5 s", ms);
    }
    b.call = {}, b.lobby = lobby, b.does = LobbyDoes::Hosting, b.opened = now, b.said_players = 1, b.stranger_told = false, ++b.made;
    if (!LobbyWrites(b, m, kLobbyGame, "%llX", b.game) || !LobbyWrites(b, m, kLobbyMod, "%llX", b.mod) || !LobbyWrites(b, m, kLobbyPlayers, "%llu", 1) || !LobbyWrites(b, m, kLobbyMost, "%llu", kLobbySeats) ||
        !LobbyWrites(b, m, kLobbyOurs, "%llu", 1))
        return LobbyOut(b), b.again = now + kLobbyAgain, LobbySays(b, 0), Event("steam: the lobby did not take what has to stand in it. Tried again in 5 s");
    LobbySays(b, b.has.number);
    Event("steam: lobby open (friends only), answer after %d ms, result 1. Its number has the usual upper half: %s", ms, lobby >> 32 == 0x01860000 ? "yes" : "no");
}

inline bool LobbyWanted(SteamLobby& b, const LobbyGame& g) {
    if (b.host) return LobbyOf(b, b.host) == g.lobby;
    if (b.has.pick.lobby || b.has.pick.who) return g.lobby == b.has.pick.lobby || LobbyOf(b, b.has.pick.who) == g.lobby || LobbyOf(b, b.pick_host) == g.lobby;
    return true;
}
inline void LobbyNot(SteamLobby& b, uint64_t lobby, int64_t until) {
    for (int i = 0; i < b.count; ++i)
        if (b.games[i].lobby == lobby) b.games[i].not_before = until;
}
inline void LobbyInside(SteamLobby& b, void* m, int64_t now) {
    const uint64_t owner = b.f->LobbyOwner(m, b.lobby), lobby = b.lobby;
    if (b.host_here) {
        if (owner == b.host) {
            const int players = b.f->MemberCount(m, lobby);
            if (players > 0 && players != b.said_players) b.said_players = players, LobbySays(b, b.has.number);
            return;
        }
        LobbyOut(b), b.again = now + kSecond, LobbySays(b, 0);
        return Event(owner ? "steam: the host has left the lobby. Looking for his next one" : "steam: this PC is not in the lobby any more. Looking for the host's next one");
    }
    if (!owner && now - b.opened < kLobbyAgain) return;
    LobbyGame g;
    g.lobby = b.lobby, LobbyReads(b, m, g);
    void* const f = b.f->friends();
    const bool friends = f && owner && owner != b.me && b.f->IsFriend(f, owner, kFriendsAll);
    if (!friends || g.fit != 1 || (b.host && owner != b.host)) {
        if (owner && owner != b.me && !friends) ++b.strangers;
        LobbyOut(b), LobbyNot(b, lobby, now + (owner && !friends ? kLobbyNotHis : kLobbyNotSoon)), LobbySays(b, 0);
        return Event("steam: out of that lobby again: %s", !owner || owner == b.me ? "its host is gone" : !friends ? "its host is no friend of this account" : g.fit != 1 ? "it does not fit any more" : "it is another host's");
    }
    const int players = b.f->MemberCount(m, lobby);
    b.host = owner, b.host_here = true, b.said_players = players > 0 ? players : g.players;
    if (b.has.pick.lobby) b.pick_host = owner;
    SeatSteam(*b.wire, 1, owner, now);
    LobbySays(b, b.has.number);
    Event("steam: in the host's lobby (%d of %d)", b.said_players, g.most);
}
inline void LobbyJoins(SteamLobby& b, int64_t now) {
    void* const m = b.f->lobbies();
    if (!m) return;
    if (b.does == LobbyDoes::Inside) return LobbyInside(b, m, now);
    if (b.does == LobbyDoes::Nothing) {
        if (now < b.again) return;
        for (int i = 0; i < b.count; ++i) {
            const LobbyGame& g = b.games[i];
            if (g.fit != 1 || g.players >= g.most || now < g.not_before || !LobbyWanted(b, g)) continue;
            for (LobbyCall& c : b.late)
                if (c.call && c.lobby == g.lobby && now - c.since < kLobbyAnswerFor) return b.call = c, c = {}, b.does = LobbyDoes::Entering, LobbySays(b, 0);
            b.call = {b.f->JoinLobby(m, g.lobby), g.lobby, now};
            if (!b.call.call) { LobbyNot(b, g.lobby, now + kLobbyNotSoon), b.call = {}; continue; }
            return b.does = LobbyDoes::Entering, LobbySays(b, 0);
        }
        return;
    }
    uint64_t lobby = 0;
    const int a = LobbyAnswer(b, b.call, &lobby), ms = static_cast<int>((now - b.call.since) / 1000);
    if (!a && now - b.call.since < kLobbyAnswerFor) return;
    if (a != 1) {
        a ? ++b.refused : ++b.no_answer;
        LobbyNot(b, b.call.lobby, now + kLobbyNotSoon);
        if (!a) LobbyPutLate(b);
        b.call = {}, b.does = LobbyDoes::Nothing, LobbySays(b, 0);
        return a ? Event("steam: a friend's lobby did not let us in after %d ms (answer %d). Not tried again for 10 s", ms, b.answer) : Event("steam: a friend's lobby: NO answer in %d ms. Not tried again for 10 s", ms);
    }
    b.call = {}, b.lobby = lobby, b.does = LobbyDoes::Inside, b.host_here = false, b.opened = now, ++b.entered;
    LobbySays(b, 0);
    Event("steam: let into a friend's lobby after %d ms", ms);
    LobbyInside(b, m, now);
}
inline void LobbyTurn(SteamLobby& b, int64_t now, bool off = false) {
    if (b.turned && now - b.turned < kLobbyTurnEvery) return;
    b.turned = now;
    LobbyWant want;
    bool looks = false;
    SteamInvite seek = {};
    LobbyLocked(b, [&] { want = b.want, seek = b.seek, looks = b.looks || seek.lobby; });
    if (off || b.wire->refused) want.role = PairRole::Alone, looks = false;
    LobbyLate(b, now);
    if (want.number != b.has.number || want.role != b.has.role) {
        LobbyEnds(b, now);
        if (want.role != PairRole::Join || !(want.pick == b.has.pick)) b.pick_host = 0;
        b.has = want;
    }
    if (want.role != PairRole::Join && !looks && (b.count || b.shows)) b.count = b.seen_before[0] = 0, LobbyLocked(b, [&] { b.shows = 0; });
    if ((want.role == PairRole::Alone && !looks) || !LobbyMayBegin(b)) return;
    if (looks || (want.role == PairRole::Join && b.does != LobbyDoes::Inside)) LobbyLooks(b, now);
    if (looks && seek.lobby) LobbySeeks(b, seek);
    if (want.role == PairRole::Host) LobbyHosts(b, now);
    if (want.role == PairRole::Join) LobbyJoins(b, now);
}

inline void InviteCame(SteamLobby& b, const SteamInvite& taken) {
    const int64_t now = ToMicro(Now());
    LobbyLocked(b, [&] { b.invite = taken, b.invited_at = now, b.found_for = 0, ++b.invites; });
}
inline void InviteOver(SteamLobby& b) { LobbyLocked(b, [&] { b.invite = b.seek = {}, b.found_for = 0; }), b.waits_told = false; }
inline void InviteRun(SteamListener* self, const SteamInvite* data) {
    if (!self->to || g_steam.dead || !data) return;
    SteamLobby& b = *self->to;
    SteamInvite taken = {};
    SteamCall([&] { taken = *data; });
    if (taken.lobby) InviteCame(b, taken);
}
inline void InviteRunLong(SteamListener* self, const SteamInvite* data, bool, uint64_t) { InviteRun(self, data); }
inline int InviteSize(SteamListener*) { return sizeof(SteamInvite); }
inline void* const g_invite_table[3] = {reinterpret_cast<void*>(&InviteRunLong), reinterpret_cast<void*>(&InviteRun), reinterpret_cast<void*>(&InviteSize)};
inline void LobbyListens(SteamLobby& b) {
    bool may = false;
    LobbyLocked(b, [&] { may = b.may_listen; });
    if (b.listens || !may) return;
    b.listens = true, b.listener = {g_invite_table, 0, 0, &b};
    b.f->Listen(&b.listener, kLobbyInvite);
}
inline uint64_t LobbyInCommand(const wchar_t* line) {
    static const wchar_t word[] = L"+connect_lobby";
    const wchar_t* p = line ? wcsstr(line, word) : nullptr;
    if (!p || (p != line && p[-1] != L' ' && p[-1] != L'"')) return 0;
    p += ARRAYSIZE(word) - 1;
    if (*p != L' ') return 0;
    while (*p == L' ' || *p == L'"') ++p;
    uint64_t value = 0;
    int n = 0;
    for (; *p >= L'0' && *p <= L'9'; ++p, ++n) {
        if (n == 19) return 0;
        value = value * 10 + static_cast<uint64_t>(*p - L'0');
    }
    return n && (!*p || *p == L' ' || *p == L'"') ? value : 0;
}

constexpr uint32_t kPumpCall = 0xD03076;
struct SteamPump {
    void (*original)() = nullptr;
    BYTE* slot = nullptr;
    bool tried = false;
    LONG turns = 0;
    int64_t last = 0, longest = 0, asked = 0;
};
inline SteamPump g_pump;
inline BYTE* ImportSlot(BYTE* base, const char* file, const char* name) {
    const uint32_t dir = Rd<uint32_t>(base, Rd<uint32_t>(base, 0x3C) + 24 + 112 + 8);
    for (const BYTE* d = dir ? base + dir : nullptr; d && Rd<uint32_t>(d, 12); d += 20) {
        if (_stricmp(reinterpret_cast<const char*>(base + Rd<uint32_t>(d, 12)), file) || !Rd<uint32_t>(d, 0)) continue;
        const BYTE* const names = base + Rd<uint32_t>(d, 0);
        for (uint32_t i = 0; const uint64_t at = Rd<uint64_t>(names, i * 8); ++i)
            if (!(at >> 63) && !strcmp(reinterpret_cast<const char*>(base + at + 2), name)) return base + Rd<uint32_t>(d, 16) + i * 8;
    }
    return nullptr;
}
inline void SteamStillOn(int64_t now) {
    if (g_pump.asked && now - g_pump.asked < kSecond) return;
    g_pump.asked = now;
    void* const u = g_steam.f.user();
    const bool on = u && g_steam.f.LoggedOn(u);
    if (on == g_steam.logged_on) return;
    g_steam.logged_on = on, Event("steam: %s", on ? "it has its servers now" : "it has NO way to its servers: Online is grey meanwhile");
}
inline void PumpHook() {
    g_pump.original();
    if (!g_steam_online || g_steam.dead) return;
    const int64_t now = ToMicro(Now());
    if (g_pump.last && now - g_pump.last > g_pump.longest) g_pump.longest = now - g_pump.last;
    g_pump.last = now, ++g_pump.turns;
    SteamCall([&] { SteamStillOn(now), LobbyListens(g_steam_lobby), LobbyTurn(g_steam_lobby, now, g_echo.off || g_net.dead); });
}
inline void OpenPump(BYTE* base) {
    g_pump.tried = true;
    BYTE* const slot = ImportSlot(base, "steam_api64.dll", "SteamAPI_RunCallbacks");
    const BYTE* const call = base + kPumpCall;
    if (!slot || call[0] != 0xFF || call[1] != 0x15 || call + 6 + Rd<int32_t>(call, 2) != slot || !Rd<uint64_t>(slot, 0)) return Event("steam: the game's code differs: no playing online");
    g_pump.original = reinterpret_cast<void (*)()>(Rd<uint64_t>(slot, 0));
    if (Write8(slot, reinterpret_cast<uint64_t>(&PumpHook))) g_pump.slot = slot;
}

inline bool OnlineOver() { return g_steam.dead || g_steam.missing || (g_pump.tried && !g_pump.slot) || g_steam_wire.refused || g_steam_lobby.wire->refused; }
inline bool OnlineOffered() { return g_steam_online && g_steam.up && g_steam.logged_on && g_pump.slot && !OnlineOver(); }
inline bool OnlineOpens() { return OnlineOffered() || (g_steam_online && g_lan.online && g_lan.wants != PairRole::Alone); }
inline bool OnlineChanged() {
    const LanPick& p = g_lan;
    return g_steam_online && p.ours && (p.online != (p.pair.steam != nullptr) || (p.online && p.wants == PairRole::Join && !(g_steam_lobby.pick == g_steam_lobby.want.pick)));
}
inline bool SavesOnLeaving() { return (g_two_pcs && g_pair.open) || g_lan.online_world; }
inline void OnlineAnew() { if (g_steam_online) g_steam_lobby.anew = true, g_lan.online_world = false; }
inline void OnlineStep(bool world, bool title) {
    if (!g_steam_online) return;
    SteamLobby& b = g_steam_lobby;
    LanPick& p = g_lan;
    if (g_steam.up && !g_pump.tried) b.game = g_echo.size, b.mod = kModBuild, OpenPump(g_echo.base);
    if (!b.read_command) {
        b.read_command = true;
        if (const uint64_t lobby = LobbyInCommand(GetCommandLineW())) InviteCame(b, {lobby, 0}), Event("steam: the game was started by an accepted invite");
    }
    if (world && p.button && p.online && p.wants != PairRole::Alone) p.online_world = true;
    const bool now = title && !world && p.button;
    if (now && p.online && p.wants != PairRole::Alone && OnlineOver())
        p.wants = PairRole::Alone, InterlockedExchange(&p.say, 1), Event("steam: no game over Steam can come any more before the game is started again: the choice is taken back");
    SteamInvite invite = {}, found = {};
    bool use = false, old = false;
    const int64_t at = ToMicro(Now());
    LobbyLocked(b, [&] {
        b.may_listen = b.may_listen || title;
        invite = b.invite;
        if (invite.lobby && b.found_for == invite.lobby) found = b.found;
        old = invite.lobby && at - b.invited_at > kInviteGood;
        use = invite.lobby && !old && now && !OnlineOver() && (p.wants == PairRole::Alone || found.lobby);
        if (use || old) b.invite = {}, b.found_for = 0;
        b.seek = now ? b.invite : SteamInvite{};
    });
    if (use) p.online = true, p.wants = PairRole::Join, b.pick = found.lobby ? LobbyPick{found.lobby, found.who} : LobbyPick{invite.lobby, invite.who}, b.waits_told = false, InterlockedExchange(&p.say, 1), Event("steam: an accepted invite is used now");
    else if (old) b.waits_told = false, Event("steam: an accepted invite was not used within 5 minutes: forgotten");
    else if (invite.lobby && !b.waits_told) b.waits_told = true, Event(now ? "steam: an invite was accepted; something else is chosen here, so it waits until its game is seen" : "steam: an invite was accepted; it waits for the title screen");
    const PairRole role = p.button && p.online ? p.wants : PairRole::Alone;
    const LobbyPick pick = role == PairRole::Join ? b.pick : LobbyPick{};
    if (role == b.want.role && pick == b.want.pick && !b.anew) return;
    if ((g_pair.open && g_pair.wire.pair.steam) || OnlineChanged()) return;
    b.anew = false;
    LobbyLocked(b, [&] { b.want = {role, pick, b.want.number + 1}; });
    if (role != PairRole::Alone) Event("steam: %s", role == PairRole::Host ? "a lobby is opened for friends" : pick.lobby || pick.who ? "looking for the game that was picked" : "looking for a friend's game");
}
inline bool OnlineLine() {
    SteamLobby& b = g_steam_lobby;
    bool ready = false;
    LobbyLocked(b, [&] { ready = b.ready_for && b.ready_for == b.want.number && b.want.role == g_lan.wants; });
    if (!g_steam_online || !ready || b.anew) return false;
    g_lan.pair = Pair{}, g_lan.pair.role = g_lan.wants, g_lan.pair.steam = b.wire, g_lan.made = true;
    if (g_lan.wants == PairRole::Join) g_lan.pair.partner = SteamLabel(1);
    return true;
}

struct FriendGame {
    uint32_t number;
    int fit;
    int players, most;
    char name[kFriendNameRoom];
};
struct OnlineIs {
    LobbyDoes does;
    int players;
};
inline void OnlineLooks(bool on) { if (g_steam_online) LobbyLocked(g_steam_lobby, [&] { g_steam_lobby.looks = on; }); }
inline int FriendGames(FriendGame* out, int most) {
    int n = 0;
    LobbyLocked(g_steam_lobby, [&] {
        for (; n < g_steam_lobby.shows && n < most; ++n) {
            const LobbyGame& g = g_steam_lobby.shown[n];
            out[n].number = g.number, out[n].fit = g.fit, out[n].players = g.players, out[n].most = g.most, memcpy(out[n].name, g.name, sizeof(out[n].name));
        }
    });
    return n;
}
inline OnlineIs OnlineNow() {
    OnlineIs is = {};
    LobbyLocked(g_steam_lobby, [&] { is = {g_steam_lobby.now_does, g_steam_lobby.players}; });
    return is;
}
inline bool HostOnline() {
    if (!OnlineOffered()) return false;
    return InviteOver(g_steam_lobby), g_steam_lobby.pick = {}, g_lan.online = true, g_lan.wants = PairRole::Host, true;
}
inline bool JoinOnline(uint32_t number) {
    LobbyPick pick;
    LobbyLocked(g_steam_lobby, [&] {
        for (int i = 0; i < g_steam_lobby.shows; ++i)
            if (const LobbyGame& g = g_steam_lobby.shown[i]; number && g.number == number && g.fit == 1 && g.players < g.most) pick = {g.lobby, g.who};
    });
    if (!pick.lobby || !OnlineOffered()) return false;
    return InviteOver(g_steam_lobby), g_steam_lobby.pick = pick, g_lan.online = true, g_lan.wants = PairRole::Join, true;
}
inline void LeaveOnline() {
    if (g_lan.online) g_lan.wants = PairRole::Alone;
}
inline void OnlineSide() {
    if (!g_steam_online) return;
    InviteOver(g_steam_lobby);
    if (g_lan.online != g_lan.online_page || g_steam_lobby.pick.lobby) g_lan.wants = PairRole::Alone, g_lan.online = g_lan.online_page;
    g_steam_lobby.pick = {};
}

template <class F> inline void LogLobby(const SteamLobby& b, F log) {
    static const char* const does[] = {"in no lobby", "asked for a lobby", "hosts", "is being let in", "is in a friend's"};
    log("steam lobby: this PC %s (wish %d), players %d | made %d, entered %d, refused %d (last answer %d), no answer %d, lost %d, left too late %d | games seen %d, no room %d, senseless %d | no friend %d, no seat %d | invites %d, listens %s",
        does[static_cast<int>(b.does)], static_cast<int>(b.has.role), b.said_players, b.made, b.entered, b.refused, b.answer, b.no_answer, b.lost, b.left_late, b.count, b.no_room, b.senseless, b.strangers, b.no_seat, b.invites, b.listens ? "yes" : "no");
}
inline void LogOnline() {
    static LONG turns = 0;
    static int64_t at = 0;
    const int64_t now = ToMicro(Now());
    if (!g_pump.slot || !g_log_now) return;
    g_log_now("steam: its thread runs %.0f times a second, longest gap %.0f ms", at && now > at ? static_cast<double>(g_pump.turns - turns) * kSecond / static_cast<double>(now - at) : 0.0, static_cast<double>(g_pump.longest) / 1000);
    turns = g_pump.turns, at = now, g_pump.longest = 0;
    LogLobby(g_steam_lobby, g_log_now);
}

}
