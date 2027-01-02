#pragma once

static SteamLobby& SlOf(int pc) { return g_ps.pc[pc].lobby; }
static void SlWish(int pc, PairRole role, LobbyPick pick = {}, HostRules rules = {}) {
    LobbyLocked(SlOf(pc), [&] { SlOf(pc).want.role = role, SlOf(pc).want.pick = pick, SlOf(pc).want.rules = rules, ++SlOf(pc).want.number; });
}
static void SlDoors() {
    PsHold hold;
    for (PsLobby& l : g_ps.lobbies) {
        if (!l.id || !l.hand) continue;
        DoorLine line[kDoorRoom];
        int n = 0;
        for (int i = 0; i < l.members; ++i)
            if (l.member[i] != l.owner && n < 3) line[n] = {MarkOf(g_ps.pc[l.member[i]].id, l.id), n + 2, 0}, ++n;
        char text[400];
        DoorText(line, n, text, sizeof(text)), PsPut(l, "door", text);
    }
}
template <class Done> static bool SlRun(int ms, Done&& done, int pcs = 3) {
    for (const ULONGLONG until = GetTickCount64() + static_cast<ULONGLONG>(ms); GetTickCount64() < until;) {
        for (int i = 1; i <= pcs; ++i) PsPump(i), SteamTidy(SwOf(i), ToMicro(Now()));
        SlDoors();
        if (done()) return true;
        Sleep(3);
    }
    return false;
}
static bool SlReady(int pc) { return SlOf(pc).ready_for && SlOf(pc).ready_for == SlOf(pc).want.number; }
static int SlLobbies() {
    int n = 0;
    for (const PsLobby& l : g_ps.lobbies) n += l.id != 0;
    return n;
}
static PsLobby* SlLobbyOf(int pc) {
    for (PsLobby& l : g_ps.lobbies)
        if (l.id && l.owner == pc) return &l;
    return nullptr;
}
static int SlMade(int owner, int kind, int most, const char* game, const char* mod, const char* players, const char* seats) {
    for (int i = 0; i < kPsLobbyRoom; ++i) {
        PsLobby& l = g_ps.lobbies[i];
        if (l.id) continue;
        l = {}, l.id = 0x0186000000000000ull + 5000 + ++g_ps.lobby_ids, l.kind = kind, l.most = most, l.owner = owner, l.member[0] = owner, l.members = 1, l.since[owner] = PsNow();
        PsPut(l, "ds2coop", "1"), PsPut(l, "game", game), PsPut(l, "mod", mod), PsPut(l, "players", players), PsPut(l, "most", seats), PsPut(l, "kind", "1"), PsPut(l, "lock", "0"), l.hand = true;
        return i;
    }
    return -1;
}
static void SlFresh() {
    PsBegin(0, 0, 5, 20);
    for (int i = 1; i <= kPsPcs; ++i)
        for (SteamSeat& s : SwOf(i).seat) s = SteamSeat{};
    g_ps.bad = {}, g_ps.alive = 0, g_pr_lines = 0;
}
static bool SlNobodyNamed() {
    bool clean = SwNobodyNamed();
    for (int l = 0; l < 512 && l < g_pr_lines; ++l) clean = clean && !strstr(g_pr_said[l], "Porter") && !strstr(g_pr_said[l], "10977524") && !strstr(g_pr_said[l], "18600000") && !strstr(g_pr_said[l], "SECRET7");
    return clean;
}
static void SteamDoorRehearsal();
static LONG g_sl_originals = 0;
static void SlOriginal() { ++g_sl_originals, PsRunCallbacks(1); }

static void SteamLobbyRehearsal(BYTE* img) {
    void (*const log_was)(const char*, ...) = g_log_now;
    const LONG64 ahead_was = g_time_ahead;
    g_lobby_waits = false;
    g_event_count = 0;
    static PrPc host, guest;
    g_log_now = PrHear, g_steam.dead = 0;
    static_assert(kNameRoom == kFriendNameRoom);
    Check(!g_pump.slot && !g_steam_lobby.want.number, "steam lobby: before anything is chosen nothing of the game was changed and nothing was wished for");

    BYTE* const slot = ImportSlot(img, "steam_api64.dll", "SteamAPI_RunCallbacks");
    Check(slot == img + 0x2C17D10 && !ImportSlot(img, "steam_api64.dll", "SteamAPI_RunCallback") && !ImportSlot(img, "steam_api65.dll", "SteamAPI_RunCallbacks"),
          "steam lobby: the pointer through which the game runs Steam's callbacks is found by its name, where it was read");
    const uint64_t slot_was = Rd<uint64_t>(slot, 0);
    DWORD old;
    VirtualProtect(img + kPumpCall, 8, PAGE_EXECUTE_READWRITE, &old);
    img[kPumpCall + 2] ^= 8, g_pump = {}, OpenPump(img);
    const bool differs = !g_pump.slot && g_pump.tried && Rd<uint64_t>(slot, 0) == slot_was && PrSaid("no playing online") == 1;
    img[kPumpCall + 2] ^= 8, VirtualProtect(img + kPumpCall, 8, old, &old);
    if (!differs) printf("      (slot %d, tried %d, same %d, said %d of %d lines)\n", g_pump.slot != nullptr, g_pump.tried, Rd<uint64_t>(slot, 0) == slot_was, PrSaid("no playing online"), g_pr_lines);
    Check(differs, "steam lobby: another call there, and the pointer stays as it is");

    SlFresh();
    g_ps.sent = 0;
    SlWish(1, PairRole::Host);
    const bool open = SlRun(40000, [] { return SlReady(1); });
    const PsLobby* const l1 = SlLobbyOf(1);
    Check(open && l1 && l1->kind == 1 && l1->most == kLobbyCrowd && l1->members == 1 && g_ps.made == 1 && PrSaid("steam: lobby open (friends only)") == 1 && PrSaid("usual upper half: yes") == 1 && SwOf(1).locked && g_ps.pc[1].direct == 0 && !g_ps.sent,
          "steam lobby: Host makes one lobby, for friends only, after direct connections were switched off");
    SlWish(2, PairRole::Join);
    const bool in = SlRun(40000, [] { return SlReady(2) && SwOf(1).seat[2].id != 0; });
    Check(in && l1->members == 2 && SwOf(2).seat[1].id == g_ps.pc[1].id && SwOf(1).seat[2].id == g_ps.pc[2].id && !SwOf(1).seat[1].id && !SwOf(1).seat[3].id && !SwOf(2).seat[2].id && SlOf(1).players == 2,
          "steam lobby: Join finds the friend's game, goes in, and each has the other at his seat and nobody else");
    Check(in && SwMeet(&host, &guest, 0x3101), "steam lobby: and over these seats the line opens");
    SlRun(1500, [] { return SlOf(1).count + SlOf(2).count > 90; }, 2);
    Check(SlOf(2).players == 2 && SlOf(1).players == 2 && PrSaid("steam: in the host's lobby (2 of 4)") == 1, "steam lobby: the guest, too, knows that two are in the lobby, though the host had not counted him yet when he was let in");
    Check(g_ps.made == 1 && g_ps.entered == 1 && !g_ps.left && PrOpenBoth(&host, &guest), "steam lobby: afterwards nothing is made or entered again");
    { PsHold hold; if (PsLobby* const l = SlLobbyOf(1)) l->member[l->members++] = 4, l->since[4] = PsNow(); }
    SlRun(1000, [] { return SlOf(2).players == 3; }, 2);
    const int three = SlOf(2).players;
    { PsHold hold; if (PsLobby* const l = SlLobbyOf(1)) PsGo(*l, 4); }
    SlRun(1000, [] { return SlOf(2).players == 2; }, 2);
    Check(three == 3 && SlOf(2).players == 2, "steam lobby: the guest's number follows who comes and goes");

    SlWish(1, PairRole::Alone);
    const bool alone = SlRun(40000, [] { return SlLobbies() == 0; });
    Check(alone && PrSaid("the host has left the lobby") == 1 && !SlReady(2) && !SwOf(1).seat[2].id && SwOf(2).seat[1].id == g_ps.pc[1].id, "steam lobby: the host leaves: his lobby does not stay with the guest, and the guest's seat for him stays");
    SwClose(&host, &guest);
    SlMade(3, 1, 2, "1108900", "1F", "1", "2");
    SlRun(40000, [] { return g_ps.entered > 1; });
    const bool waits = !SlReady(2) && SlOf(2).count == 1 && SlOf(2).shows == 1 && SlOf(2).shown[0].fit == 1 && g_ps.entered == 1;
    SlWish(1, PairRole::Host);
    const bool back = SlRun(40000, [] { return SlReady(1) && SlReady(2) && SwOf(1).seat[2].id != 0; });
    Check(waits && back && SlLobbyOf(1) && SlLobbyOf(1)->members == 2, "steam lobby: the guest waits for his host's next game and goes into no other friend's; there he goes in by himself");
    SlWish(1, PairRole::Alone), SlWish(2, PairRole::Alone);
    SlRun(40000, [] { return SlLobbies() == 1; });
    Check(SlLobbies() == 1 && !SwOf(2).seat[1].id && !SwOf(1).seat[2].id && !SlOf(2).host, "steam lobby: a choice taken back leaves no lobby and no seat behind");
    Check(!PsBad() && SlNobodyNamed(), "steam lobby: every call came from the thread that runs Steam's callbacks, and the log names nobody and no lobby");

    SlFresh();
    SlMade(1, 1, 2, "1108901", "1F", "1", "2"), SlMade(3, 1, 2, "1108900", "20", "1", "2");
    LobbyLocked(SlOf(2), [] { SlOf(2).looks = true; });
    SlRun(40000, [] { return SlOf(2).shows == 2; });
    const bool lists = SlOf(2).shows == 2 && SlOf(2).shown[0].fit == 2 && SlOf(2).shown[1].fit == 3 && SlOf(2).shown[0].number && SlOf(2).shown[0].number != SlOf(2).shown[1].number && !strcmp(SlOf(2).shown[0].name, "Porter1");
    SlWish(2, PairRole::Join);
    SlRun(1500, [] { return SlOf(2).does != LobbyDoes::Nothing; });
    Check(lists && SlOf(2).does == LobbyDoes::Nothing && !g_ps.entered, "steam lobby: a friend's game with another number of the game or of the mod is listed as such and never entered");
    int wrong = 0, tried = 0, good = 0;
    const struct { const char *key, *value; } bad[] = {{"players", "2"}, {"players", "3"}, {"players", "0"}, {"players", "-1"}, {"players", "99999999999999999999"}, {"most", "77"}, {"most", ""}, {"mod", "1f"}, {"game", " 1108900"}, {"ds2coop", "0"}, {"ds2coop", ""}, {"players", "1"}};
    for (const auto& one : bad) {
        SlFresh();
        PsPut(g_ps.lobbies[SlMade(1, 1, 4, "1108900", "1F", "1", "2")], one.key, one.value);
        SlWish(2, PairRole::Join), ++tried;
        for (int i = 0; i < 4; ++i) SlRun(130, [] { return SlOf(2).does != LobbyDoes::Nothing; }), g_time_ahead += g_echo.freq;
        if (tried == 12) good = SlOf(2).does != LobbyDoes::Nothing;
        else if (SlOf(2).does != LobbyDoes::Nothing || SlOf(2).count != 1 || (SlOf(2).shows && strcmp(one.value, "2"))) ++wrong, printf("      (%s '%s': does %d, seen %d, shown %d)\n", one.key, one.value, static_cast<int>(SlOf(2).does), SlOf(2).count, SlOf(2).shows);
    }
    Check(tried == 12 && !wrong && good, "steam lobby: a full game, a lobby that is not of this mod, and nonsense in it are not entered");
    SlFresh();
    SlMade(1, 1, 2, "1108900", "1F", "1", "2");
    g_ps.pc[1].plays = 480;
    SlWish(2, PairRole::Join);
    SlRun(1500, [] { return SlOf(2).count > 0; });
    const bool other_game = !SlOf(2).count;
    g_ps.pc[1].plays = 3280350u, g_ps.pc[2].friends[1] = false;
    SlRun(1500, [] { return SlOf(2).count > 0; });
    Check(other_game && !SlOf(2).count && !g_ps.entered, "steam lobby: the lobby of a friend who plays something else, or of somebody who is no friend, is not even seen");

    SlFresh();
    g_ps.pc[2].friends[1] = false, g_ps.pc[1].friends[2] = false;
    PsLobby& strange = g_ps.lobbies[SlMade(1, 1, 4, "1108900", "1F", "1", "4")];
    strange.member[strange.members++] = 3, strange.since[3] = PsNow();
    SlWish(2, PairRole::Join);
    SlRun(40000, [] { return PrSaid("out of that lobby again") > 0; });
    SlRun(1500, [] { return g_ps.entered > 1; });
    Check(g_ps.entered == 1 && g_ps.left == 1 && !SwOf(2).seat[1].id && !SlReady(2) && PrSaid("its host is no friend of this account") == 1 && strange.members == 2, "steam lobby: a game whose host is no friend is left at once, gets no seat, and is not tried again and again");
    SlFresh();
    g_ps.pc[1].friends[2] = false;
    SlWish(1, PairRole::Host);
    SlRun(40000, [] { return SlReady(1); });
    if (PsLobby* const l = SlLobbyOf(1)) l->member[l->members++] = 2, l->since[2] = PsNow();
    SlRun(400, [] { return false; });
    const bool no_seat = !SwOf(1).seat[2].id && PrSaid("he gets no seat") == 1;
    if (PsLobby* const l = SlLobbyOf(1)) for (int i = 3; i <= 6; ++i) l->member[l->members++] = i, l->since[i] = PsNow();
    SlRun(1000, [] { return SwOf(1).seat[4].id != 0 && SlOf(1).no_seat > 0; });
    Check(no_seat && SwOf(1).seat[2].id == g_ps.pc[3].id && SwOf(1).seat[3].id == g_ps.pc[4].id && SwOf(1).seat[4].id == g_ps.pc[5].id && SlOf(1).no_seat > 0 && SlOf(1).players == 4, "steam lobby: who is in the lobby and no friend of the host gets no seat; a friend does, as long as there is one");
    if (PsLobby* const l = SlLobbyOf(1)) PsGo(*l, 3);
    SlRun(1000, [] { return SwOf(1).seat[2].id == g_ps.pc[6].id; });
    Check(SwOf(1).seat[2].id == g_ps.pc[6].id && PrSaid("a player left the lobby") == 1, "steam lobby: who leaves gives his seat back, to the next one");

    const int made = g_ps.made;
    if (PsLobby* const l = SlLobbyOf(1)) *l = PsLobby{};
    SlRun(300, [] { return SlOf(1).lost > 0; });
    const bool kept = SlOf(1).lost == 1 && SwOf(1).seat[2].id == g_ps.pc[6].id && !SlLobbyOf(1);
    g_time_ahead += 5 * g_echo.freq;
    const bool anew = SlRun(2000, [] { return SlReady(1); }) && g_ps.made == made + 1;
    SlRun(200, [] { return false; });
    const bool grace = SwOf(1).seat[2].id == g_ps.pc[6].id;
    g_time_ahead += 31 * g_echo.freq;
    SlRun(400, [] { return !SwOf(1).seat[2].id; });
    Check(kept && anew && grace && !SwOf(1).seat[2].id && !PsBad(), "steam lobby: a lost lobby is made anew; who played keeps his seat meanwhile, and loses it half a minute later if he did not come back");

    SlFresh();
    SlWish(1, PairRole::Host), SlWish(2, PairRole::Join);
    SlRun(40000, [] { return SlReady(2) && SwOf(1).seat[2].id != 0; });
    const auto both = [&](int ms, auto&& done) {
        bool good = false;
        PrRun({&host, &guest}, ms, [&] { for (int i = 1; i <= 2; ++i) PsPump(i), SteamTidy(SwOf(i), ToMicro(Now())); return good = done(); });
        return good;
    };
    const auto drops = [](int pc) { PsHold hold; if (PsLobby* const l = SlLobbyOf(1)) PsGo(*l, pc); };
    const bool line = SwMeet(&host, &guest, 0x3201);
    const LONG went_in = g_ps.entered;
    drops(2);
    both(250, SwNever);
    const bool seat_kept = SwOf(1).seat[2].id == g_ps.pc[2].id;
    const bool in_again = both(6000, [&] { return g_ps.entered > went_in && SlLobbyOf(1) && SlLobbyOf(1)->members == 2; });
    both(500, SwNever);
    Check(line && seat_kept && in_again && PrOpenBoth(&host, &guest) && !PrSaid("a player left the lobby") && SwOf(1).seat[2].id == g_ps.pc[2].id && SwOf(2).seat[1].id == g_ps.pc[1].id && g_ps.pc[1].to[2].state == 3,
          "steam lobby: a guest who only fell out of the lobby keeps his seat while the line lives, and goes in again by himself; the line never breaks");
    g_ps.pc[1].plays = 0;
    drops(2);
    both(300, SwNever);
    const bool waits_for = SwOf(1).seat[2].id != 0;
    g_time_ahead += 31 * g_echo.freq;
    SlRun(400, [] { return !SwOf(1).seat[2].id; });
    Check(waits_for && !SwOf(1).seat[2].id && PrSaid("a player left the lobby") == 1, "steam lobby: one who does not come back loses his seat after half a minute, line or no line");
    SwClose(&host, &guest);
    SlFresh();
    SlWish(1, PairRole::Host), SlWish(2, PairRole::Join);
    SlRun(40000, [] { return SlReady(2) && SwOf(1).seat[2].id != 0; });
    const bool line2 = SwMeet(&host, &guest, 0x3301);
    PairLeaves(&guest.wire), ClosePairWire(&guest.wire), SlWish(2, PairRole::Alone);
    PrRun({&host}, 3000, [&] { for (int i = 1; i <= 2; ++i) PsPump(i), SteamTidy(SwOf(i), ToMicro(Now())); return !SwOf(1).seat[2].id; });
    Check(line2 && !SwOf(1).seat[2].id, "steam lobby: a guest who leaves as one does gives his seat back within moments");
    ClosePairWire(&host.wire), Sleep(static_cast<DWORD>(kSteamByeFor / 1000) + 30);

    SlFresh();
    g_ps.refuse_make = 1;
    SlWish(1, PairRole::Host);
    SlRun(1500, [] { return PrSaid("result 16: none was made") > 0; });
    SlRun(300, [] { return false; });
    const bool refused = PrSaid("result 16: none was made") == 1 && !g_ps.made;
    g_ps.fail_calls = 1, g_time_ahead += 5 * g_echo.freq;
    SlRun(1500, [] { return SlOf(1).refused == 2; });
    g_ps.lose_calls = 1, g_time_ahead += 5 * g_echo.freq;
    SlRun(400, [] { return false; });
    const bool patient = SlOf(1).does == LobbyDoes::Making && SlOf(1).refused == 2;
    g_time_ahead += 21 * g_echo.freq;
    SlRun(500, [] { return SlOf(1).no_answer == 1; });
    for (PsCall& c : g_ps.pc[1].call) c.never = false;
    g_time_ahead += 5 * g_echo.freq;
    const bool finally = SlRun(40000, [] { return SlReady(1) && SlOf(1).left_late == 1; });
    Check(refused && patient && SlOf(1).no_answer == 1 && finally && SlLobbies() == 1 && SlLobbyOf(1) && SlLobbyOf(1)->id == SlOf(1).lobby, "steam lobby: refused, broken off or never answered: tried again; a lobby that comes too late is left, and one stays");
    SlWish(2, PairRole::Join), g_ps.refuse_enter = 1;
    SlRun(40000, [] { return PrSaid("did not let us in") > 0; });
    SlRun(1500, [] { return SlReady(2); });
    const bool not_soon = !SlReady(2) && PrSaid("did not let us in") == 1;
    g_time_ahead += 10 * g_echo.freq;
    Check(not_soon && SlRun(40000, [] { return SlReady(2); }), "steam lobby: not let in: that one is tried again ten seconds later, not at once");
    SlFresh();
    for (int i = 0; i < 4; ++i) SlWish(1, i % 2 ? PairRole::Alone : PairRole::Host), SlRun(60, [] { return SlOf(1).does == LobbyDoes::Making; }), g_time_ahead += g_echo.freq / 10;
    SlRun(1200, [] { return SlOf(1).left_late == 2; });
    Check(g_ps.made == 2 && SlOf(1).left_late == 2 && !SlLobbies() && !PsBad(), "steam lobby: Host and back twice before Steam has answered: both lobbies are left when they come");
    SlMade(3, 1, 2, "1108900", "1F", "1", "2");
    SlWish(2, PairRole::Join);
    SlRun(40000, [] { return SlOf(2).does == LobbyDoes::Entering; });
    SlWish(2, PairRole::Alone);
    SlRun(600, [] { return SlOf(2).left_late == 1; });
    Check(SlOf(2).left_late == 1 && g_ps.entered == 1 && g_ps.left == 3 && SlLobbyOf(3) && SlLobbyOf(3)->members == 1, "steam lobby: a Join taken back while Steam lets us in: out again when the answer comes");

    SlWish(2, PairRole::Join);
    SlRun(40000, [] { return SlOf(2).does == LobbyDoes::Entering; });
    SlWish(2, PairRole::Join), g_time_ahead += g_echo.freq / 10, SlRun(5, [] { return false; });
    { PsHold hold; for (PsCall& c : g_ps.pc[2].call) c.due = 0; }
    SlRun(40000, [] { return SlReady(2) || SlOf(2).refused; });
    Check(SlReady(2) && !SlOf(2).refused && SlLobbyOf(3) && SlLobbyOf(3)->members == 2 && !PsBad(), "steam lobby: the same Join begun anew before Steam has answered: he is let in once and stays");

    SlFresh();
    g_ps.no_lock = true, SlWish(1, PairRole::Host), SlWish(2, PairRole::Join);
    SlRun(700, [] { return false; });
    const bool never = !g_ps.calls || (!g_ps.made && SlOf(1).does == LobbyDoes::Nothing && !SlOf(1).call.call);
    SlFresh();
    SlWish(1, PairRole::Host), SlRun(40000, [] { return SlReady(1); });
    const bool was_open = SlLobbies() == 1;
    SteamRefuse(SwOf(1), "test");
    SlRun(400, [] { return !SlLobbies(); });
    const bool left = !SlLobbies() && !SlReady(1);
    SlRun(300, [] { return false; });
    Check(never && was_open && left && g_ps.made == 1, "steam lobby: once direct connections cannot be ruled out no lobby is made, and an open one is left");
    SlFresh();
    SlWish(1, PairRole::Host), SlRun(40000, [] { return SlReady(1); });
    g_time_ahead += g_echo.freq;
    t_ps_runs = 1, LobbyTurn(SlOf(1), ToMicro(Now()), true), t_ps_runs = 0;
    Check(!SlLobbies() && !SwOf(1).seat[2].id && !SlReady(1), "steam lobby: the mod switches itself off: its lobby is left");

    SlFresh();
    PsPump(1);
    const bool not_yet = !g_ps.pc[1].listener;
    SlOf(1).may_listen = true, PsPump(1), PsPump(1);
    g_ps.pc[1].invited = {77, 88};
    PsPump(1);
    Check(not_yet && g_ps.pc[1].listener && SlOf(1).invite.lobby == 77 && SlOf(1).invite.who == 88 && SlOf(1).invites == 1 && !PsBad(), "steam lobby: it listens for accepted invites once, only from Steam's own thread and not before the title screen");
    Check(LobbyInCommand(L"\"C:\\Games\\DS2.exe\" +connect_lobby 109775240000000123 -x") == 109775240000000123 && LobbyInCommand(L"DS2.exe +connect_lobby \"42\"") == 42 && !LobbyInCommand(L"DS2.exe") && !LobbyInCommand(L"DS2.exe +connect_lobby") &&
              !LobbyInCommand(L"DS2.exe +connect_lobby 12a") && !LobbyInCommand(L"DS2.exe +connect_lobbyx 12") && !LobbyInCommand(L"DS2.exe x+connect_lobby 12") && !LobbyInCommand(L"DS2.exe +connect_lobby 99999999999999999999") && !LobbyInCommand(nullptr),
          "steam lobby: an invite that started the game is read from its command line, and nothing else is");
    SlFresh();
    SlMade(1, 1, 2, "1108900", "1F", "1", "2");
    const uint64_t wanted = g_ps.lobbies[SlMade(3, 1, 2, "1108900", "1F", "1", "2")].id;
    SlWish(2, PairRole::Join, {wanted, 0});
    SlRun(40000, [] { return SlReady(2); });
    const bool that_one = SlReady(2) && SlOf(2).lobby == wanted && SwOf(2).seat[1].id == g_ps.pc[3].id;
    SlWish(2, PairRole::Join, {wanted + 1000, 0});
    SlRun(2500, [] { return SlReady(2); });
    const bool nobodys = !SlReady(2) && g_ps.entered == 1;
    SlWish(2, PairRole::Join, {wanted + 1000, g_ps.pc[1].id});
    SlRun(40000, [] { return SlReady(2); });
    Check(that_one && nobodys && SlReady(2) && SwOf(2).seat[1].id == g_ps.pc[1].id, "steam lobby: a picked game or an invite leads to that game or that friend; one that no friend of mine is in is never entered");
    SlFresh();
    SlWish(1, PairRole::Host);
    SlRun(40000, [] { return SlReady(1); });
    const uint64_t first = SlLobbyOf(1) ? SlLobbyOf(1)->id : 0;
    SlWish(2, PairRole::Join, {first, 0});
    const bool once = SlRun(40000, [] { return SlReady(2); });
    SlMade(3, 1, 2, "1108900", "1F", "1", "2");
    SlWish(1, PairRole::Alone), SlWish(2, PairRole::Join, {first, 0});
    SlRun(500, [] { return false; });
    SlWish(1, PairRole::Host);
    SlRun(40000, [] { return SlReady(1) && SlReady(2); });
    Check(first && once && SlReady(2) && SwOf(2).seat[1].id == g_ps.pc[1].id && SlLobbyOf(1) && SlLobbyOf(1)->id != first, "steam lobby: started by an invite, the guest finds that friend again in the next session too");
    SlFresh();
    SlWish(1, PairRole::Host);
    SlRun(40000, [] { return SlReady(1); });
    const uint64_t second = SlLobbyOf(1) ? SlLobbyOf(1)->id : 0;
    g_ps.refuse_enter = 1, SlWish(2, PairRole::Join, {second, 0});
    SlRun(40000, [] { return PrSaid("did not let us in") > 0; });
    if (PsLobby* const l = SlLobbyOf(1)) *l = PsLobby{};
    SlRun(300, [] { return false; });
    g_time_ahead += 5 * g_echo.freq;
    SlRun(40000, [] { return SlReady(1) && SlReady(2); });
    Check(second && SlReady(2) && SlOf(2).lobby != second && SwOf(2).seat[1].id == g_ps.pc[1].id, "steam lobby: and also when that friend's lobby was made anew before he was let in");
    Check(!PsBad(), "steam lobby: nothing was asked of Steam in a wrong way");
    SteamDoorRehearsal();
    for (int i = 1; i <= kPsPcs; ++i) SlWish(i, PairRole::Alone);
    SlRun(100, [] { return false; });
    g_log_now = log_was, g_time_ahead = ahead_was;
}

static LONG g_sl_greys = 0;
static BYTE* g_sl_grey_line = nullptr;
static bool g_sl_grey = false;
static void SlGrey(BYTE* line, bool grey) { ++g_sl_greys, g_sl_grey_line = line, g_sl_grey = grey, line[0xC1] = grey; }
static volatile LONG g_sl_stop = 0;
static LONG g_sl_title_steps = 0;
static uint64_t SlTitleStep(BYTE* title, uint64_t a, uint64_t b, uint64_t c) { return ++g_sl_title_steps, title == g_mn_self ? a + b + c : 0; }
static void SlTell(bool ok, int lines = 14) {
    if (ok) return;
    printf("      (wants %d, online %d, line %d over Steam %d, menu off %ld, Steam off %ld, says '%s', page %d)\n", static_cast<int>(g_lan.wants), g_lan.online, g_pair.open, g_pair.wire.pair.steam != nullptr, g_mp.dead, g_steam.dead, g_mp.text ? MnSays(g_mp.text) : "", static_cast<int>(g_mp.page));
    for (int i = g_pr_lines > lines ? g_pr_lines - lines : 0; i < g_pr_lines; ++i) printf("      | %.200s\n", g_pr_said[i % 512]);
}
static void OnlineMenuPart(BYTE* img) {
    void (*const log_was)(const char*, ...) = g_log_now;
    const Steam steam_was = g_steam;
    const LONG64 ahead_was = g_time_ahead;
    BYTE* const slot = ImportSlot(img, "steam_api64.dll", "SteamAPI_RunCallbacks");
    const uint64_t slot_was = Rd<uint64_t>(slot, 0);
    const auto online_line = [&](int which) { MnRun(g_mp.line[kMpOpen], 46), MnRun(g_mp.line[kMpOnline], 46), MnRun(g_mp.line[which], 46); };
    const auto lan_line = [&](int which) { MnRun(g_mp.line[kMpOpen], 46), MnRun(g_mp.line[kMpLan], 46), MnRun(g_mp.line[which], 46); };
    g_lobby_waits = false;
    g_event_count = 0;
    SlFresh();
    g_log_now = PrHear;
    for (int i = 1; i <= 2; ++i) SlOf(i).game = g_echo.size, SlOf(i).mod = kModBuild;
    Write8(slot, reinterpret_cast<uint64_t>(&SlOriginal));
    g_steam = Steam{}, g_steam.f = g_ps.pc[1].calls, g_steam.ready = g_steam.up = true;
    g_steam_lobby = SteamLobby{}, g_steam_lobby.f = &g_ps.pc[1].calls, g_steam_lobby.wire = &SwOf(1), g_pump = {}, g_sl_originals = g_sl_greys = 0;
    if (!g_steam_online) {
        const LONG asked = g_ps.asked;
        const int selects = g_mn_selects;
        memset(g_mn_sounds, 0, sizeof(g_mn_sounds)), MnRun(g_mp.line[kMpOpen], 46);
        const bool page = MnShown({"LAN", "Online", "Back"});
        memset(g_mn_sounds, 0, sizeof(g_mn_sounds)), MnRun(g_mp.line[kMpOnline], 46), MnRun(g_mp.line[kMpOnline], 16);
        const bool nothing = MnShown({"LAN", "Online", "Back"}) && !g_mn_sounds[0x48] && g_mn_selects == selects + 1;
        MnRun(g_mp.line[kMpBackA], 46);
        for (int i = 0; i < 20; ++i) LineStep(false, nullptr, true), SteamStep();
        LogSteam();
        FriendGame none[2];
        const bool refuses = !OnlineOffered() && !HostOnline() && !JoinOnline(1) && !FriendGames(none, 2);
        g_lan.online = true, OnlineSide(), OnlineLooks(true), g_lan.online = false;
        Check(page && nothing && refuses && g_ps.asked == asked && Rd<uint64_t>(slot, 0) == reinterpret_cast<uint64_t>(&SlOriginal) && !g_pump.tried && !g_sl_greys && !g_steam_lobby.want.number && !g_steam_lobby.looks && !g_steam_lobby.read_command && !g_pr_lines &&
                  g_lan.wants == PairRole::Alone && !g_pair.open,
              "online off: the Online line is grey and does nothing, no function of Steam is asked for, the game's pointer is untouched, and the log says nothing");
        Write8(slot, slot_was), g_steam = steam_was, g_steam_lobby = SteamLobby{}, g_log_now = log_was;
        return;
    }
    BYTE title_code[14];
    memcpy(title_code, img + kTitleStep, 14), StandIn(kTitleStep, reinterpret_cast<const void*>(&SlTitleStep)), g_sl_title_steps = 0;
    const auto title_step = [&] { return reinterpret_cast<uint64_t (*)(BYTE*, uint64_t, uint64_t, uint64_t)>(Rd<void*>(img, kTitleTable + 160))(g_mn_self, 6, 7, 8) == 21; };
    void* const compare_was = Rd<void*>(img, 0x2C16B60);
    SetGlobal(0x2C16B60, reinterpret_cast<const void*>(&memcmp));
    const auto button = [](const char* says) { return !strcmp(MnSays(g_mp.text), says); };
    g_sl_stop = 0;
    const HANDLE pumps = CreateThread(nullptr, 0, [](void* at) -> DWORD {
        t_ps_runs = 1;
        while (!g_sl_stop) (*static_cast<void (**)()>(at))(), Sleep(3);
        return 0;
    }, slot, 0, nullptr);
    const auto run = [&](int ms, auto&& done, bool world = false, bool title = true) {
        for (const ULONGLONG until = GetTickCount64() + static_cast<ULONGLONG>(ms); GetTickCount64() < until;) {
            LineStep(world, world ? g_tsam.e : nullptr, title), PsPump(2);
            for (int i = 1; i <= 2; ++i) SteamTidy(SwOf(i), ToMicro(Now()));
            if (done()) return true;
            Sleep(3);
        }
        return false;
    };
    run(100, SwNever);
    Check(Rd<uint64_t>(slot, 0) == reinterpret_cast<uint64_t>(&PumpHook) && g_pump.turns > 5 && g_sl_originals >= g_pump.turns && OnlineOffered() && !g_ps.made, "online: with Steam up its thread goes through us, the game's own call always first; nothing is made before a choice");
    MnRun(g_mp.line[kMpOpen], 46);
    const bool lit = g_sl_greys == 1 && g_sl_grey_line == g_mp.line[kMpOnline] && !g_sl_grey;
    MnRun(g_mp.line[kMpOnline], 46);
    const bool same_page = MnShown({"Host", "Join", "Back"}) && g_mn_lit == g_mp.line[kMpHost];
    MnRun(g_mp.line[kMpBackB], 46);
    const bool up = MnShown({"LAN", "Online", "Back"}) && g_lan.wants == PairRole::Alone && !g_lan.online;
    MnRun(g_mp.line[kMpBackA], 46);
    Check(lit && same_page && up, "online: the line is not grey any more; it opens Host, Join, Back, and Back chooses nothing");

    online_line(kMpHost);
    const bool said = MnShown({"Continue", "New Game", "Load Game", "Multiplayer: Host", "Recap", "Options", "Update", "PSN overlay", "Quit"});
    const bool opened = run(4000, [] { return g_pair.open; });
    Check(said && opened && g_lan.online && g_two_pcs && g_pair.wire.pair.steam == &SwOf(1) && g_pair.wire.pair.role == PairRole::Host && g_lan.ours && SlLobbies() == 1 && OnlineNow().does == LobbyDoes::Hosting && OnlineNow().players == 1,
          "online: Host opens a lobby and then the line over Steam, and the button says so with the words it has");
    static PrPc his;
    SlWish(2, PairRole::Join);
    run(5000, [] { return SlReady(2); });
    SwOf(2).channel = SteamChannel(2, 1), SwOf(2).only = 1;
    Pair to_me = SwPair(PairRole::Join, 2, 1);
    const bool calls = PrOpen(&his, to_me, kModBuild, 0x4101, static_cast<uint64_t>(g_echo.size));
    const auto he_too = [&](auto&& done) { return [&] { return PrStep(&his, nullptr), done(); }; };
    const auto mine = [&] {
        AcquireSRWLockExclusive(&g_pair.wire.lock);
        const LineState s = g_net.play->state;
        ReleaseSRWLockExclusive(&g_pair.wire.lock);
        return s;
    };
    run(6000, he_too([&] { return mine() == LineState::Open && PrState(&his) == LineState::Open; }));
    if (mine() != LineState::Open || OnlineNow().players != 2) printf("      (calls %d, mine %d, his %d, players %d, his seat ready %d, loads %ld)\n", calls, static_cast<int>(mine()), static_cast<int>(PrState(&his)), OnlineNow().players, SlReady(2), g_host_loads), SlTell(false, 24);
    Check(calls && mine() == LineState::Open && PrState(&his) == LineState::Open && OnlineNow().players == 2, "online: the friend finds the game, is let in, and the line between the two is open");
    lan_line(kMpHost);
    const bool other = g_lan.wants == PairRole::Host && !g_lan.online;
    run(1500, he_too([&] { return PrState(&his) == LineState::Closed && !SlLobbyOf(1); }));
    Check(other && his.line->end == LineEnd::Left && g_pair.open && !g_pair.wire.pair.steam && !SlLobbyOf(1) && !SwOf(1).seat[2].id, "online: Host on the LAN page changes over to the home network; the friend is told, and the lobby is left");
    lan_line(kMpHost), run(60, SwNever);
    Check(g_lan.wants == PairRole::Alone && !g_pair.open, "online: pressed again there, it is taken back");
    ClosePairWire(&his.wire);

    SlWish(2, PairRole::Host);
    run(3000, [] { return SlReady(2); });
    online_line(kMpJoin);
    const bool joined = run(6000, [] { return g_pair.open; });
    Check(joined && g_lan.wants == PairRole::Join && g_lan.online && g_pair.wire.pair.role == PairRole::Join && g_pair.wire.pair.partner == SteamLabel(1) && g_pair.wire.pair.steam == &SwOf(1) && g_lan.find.s == INVALID_SOCKET && SwOf(1).seat[1].id == g_ps.pc[2].id,
          "online: Join looks for a friend's game, goes in and calls its host; the home network is not searched");
    const int number = g_steam_lobby.want.number;
    const LONG entered = g_ps.entered;
    run(150, SwNever, true, false);
    LeaveOnline(), run(150, SwNever, true, false);
    const bool stays = g_pair.open && g_steam_lobby.want.number == number && SwOf(1).seat[1].id;
    g_lan.wants = PairRole::Join;
    run(100, [&] { return !g_pair.open; });
    const bool closed = !g_pair.open && g_lan.wants == PairRole::Alone;
    run(1500, [] { return !SwOf(1).seat[1].id; });
    run(300, SwNever);
    const bool stays_out = !g_pair.open && !SwOf(1).seat[1].id && g_lan.wants == PairRole::Alone && g_ps.entered == entered;
    const int after = g_steam_lobby.want.number;
    online_line(kMpJoin);
    run(6000, [] { return g_pair.open; });
    if (!stays || !closed || !stays_out || !g_pair.open) printf("      (stays %d, closed %d, out %d, open %d, numbers %d %d %d, entered %ld %ld)\n", stays, closed, stays_out, g_pair.open, number, after, g_steam_lobby.want.number, entered, g_ps.entered);
    Check(stays && closed && stays_out && g_pair.open && g_steam_lobby.want.number == after + 1 && g_ps.entered == entered + 1 && g_lan.wants == PairRole::Join, "online: a world keeps the lobby and the line; back on the title screen both end and nothing stays chosen; Join pressed there goes in anew");
    online_line(kMpJoin), run(400, [] { return !SwOf(1).seat[1].id; });
    Check(g_lan.wants == PairRole::Alone && !g_pair.open && !SwOf(1).seat[1].id && SlLobbyOf(2) && SlLobbyOf(2)->members == 1, "online: Join pressed again: the line is closed and the lobby left");

    FriendGame list[4];
    OnlineLooks(true);
    run(4000, [&] { return FriendGames(list, 4) == 1; });
    const bool listed = FriendGames(list, 4) == 1 && list[0].fit == 1 && list[0].players == 1 && list[0].most == 4 && list[0].number && !strcmp(list[0].name, "Porter2");
    const bool not_that = !JoinOnline(0) && !JoinOnline(list[0].number + 1) && g_lan.wants == PairRole::Alone;
    const bool that = JoinOnline(list[0].number);
    run(5000, [] { return g_pair.open; });
    const bool there = g_pair.open && SwOf(1).seat[1].id == g_ps.pc[2].id;
    LeaveOnline(), OnlineLooks(false);
    run(400, [] { return !g_pair.open && !SwOf(1).seat[1].id && !g_steam_lobby.count; });
    Check(listed && not_that && that && there && !g_pair.open && !FriendGames(list, 4) && !g_steam_lobby.count, "online, for the screen: the list of friends' games, a game out of it by its number, and out again");

    AcquireSRWLockExclusive(&g_ps.lock);
    g_ps.pc[1].invited = {SlLobbyOf(2)->id, g_ps.pc[2].id};
    ReleaseSRWLockExclusive(&g_ps.lock);
    run(300, SwNever, true, false);
    const bool in_world = g_lan.wants == PairRole::Alone && PrSaid("it waits for the title screen") == 1 && !PrSaid("an accepted invite is used now");
    run(6000, [] { return g_pair.open && g_pair.wire.pair.steam; });
    Check(in_world && PrSaid("an accepted invite is used now") == 1 && g_lan.wants == PairRole::Join && g_lan.online && g_pair.open && g_pair.wire.pair.steam && SwOf(1).seat[1].id == g_ps.pc[2].id, "online: an accepted invite takes nobody out of his world; on the title screen it leads to that friend's game");
    const bool word_was = button("Multiplayer"), stepped = title_step();
    Check(word_was && stepped && g_sl_title_steps == 1 && button("Multiplayer: Join") && title_step() && !g_mp.dead, "online: after an invite the button says Join too, put there in the title menu's own step, after the game's own");
    online_line(kMpJoin);
    const bool any_now = g_lan.wants == PairRole::Join && !g_steam_lobby.pick.lobby;
    online_line(kMpJoin);
    Check(any_now && g_lan.wants == PairRole::Alone, "online: Join pressed after an invite means any friend's game; pressed once more it is taken back");
    const auto invites = [&](uint64_t lobby, uint64_t who) {
        AcquireSRWLockExclusive(&g_ps.lock);
        g_ps.pc[1].invited = {lobby, who};
        ReleaseSRWLockExclusive(&g_ps.lock);
    };
    run(600, [] { return !g_pair.open && !SwOf(1).seat[1].id; });
    lan_line(kMpHost);
    run(1000, [] { return g_pair.open; });
    invites(77777, g_ps.pc[3].id);
    run(2500, [] { return g_lan.wants != PairRole::Host || g_lan.online; });
    const bool left_alone = g_lan.wants == PairRole::Host && !g_lan.online && g_pair.open && !g_pair.wire.pair.steam;
    const int wishes = PrSaid("looking for the game that was picked");
    invites(SlLobbyOf(2) ? SlLobbyOf(2)->id : 0, g_ps.pc[2].id);
    run(6000, [] { return g_pair.open && g_pair.wire.pair.steam; });
    title_step();
    Check(left_alone && PrSaid("looking for the game that was picked") == wishes + 1 && g_lan.online && g_lan.wants == PairRole::Join && g_pair.open && g_pair.wire.pair.steam == &SwOf(1) && button("Multiplayer: Join"), "online: an invite takes the place of another choice only when its game is really there; then the button says so");
    SlTell(left_alone && g_lan.online && g_lan.wants == PairRole::Join && g_pair.open && g_pair.wire.pair.steam == &SwOf(1) && button("Multiplayer: Join"));
    LeaveOnline(), run(1000, [] { return !g_pair.open && !SwOf(1).seat[1].id; });
    lan_line(kMpHost), run(200, SwNever), invites(77777, g_ps.pc[3].id), run(200, SwNever), lan_line(kMpHost);
    run(500, [] { return g_lan.wants != PairRole::Alone; });
    Check(g_lan.wants == PairRole::Alone && !g_pair.open, "online: whoever chooses in the menu after an invite has chosen: the invite that waited is gone");
    SlTell(g_lan.wants == PairRole::Alone && !g_pair.open);
    lan_line(kMpHost), run(1000, [] { return g_pair.open; });
    invites(SlLobbyOf(2) ? SlLobbyOf(2)->id : 0, g_ps.pc[2].id);
    run(300, SwNever, true, false);
    g_time_ahead += 3600 * g_echo.freq;
    run(100, SwNever, true, false);
    const bool goes_on = !g_lan.online && g_lan.wants == PairRole::Host && g_pair.open && !g_pair.wire.pair.steam && PrSaid("forgotten") == 1;
    run(2500, [] { return g_lan.online; });
    const bool forgotten = !g_lan.online && g_lan.wants == PairRole::Alone && !g_pair.open && PrSaid("forgotten") == 1;
    Check(goes_on && forgotten, "online: an invite that was not used for minutes is forgotten; the choice for the home network stays as long as that world does");
    SlTell(goes_on && forgotten);
    lan_line(kMpHost), run(1000, [] { return g_pair.open; });
    const int used = PrSaid("an accepted invite is used now");
    invites(SlLobbyOf(2) ? SlLobbyOf(2)->id : 0, g_ps.pc[2].id);
    run(300, SwNever, true, false);
    const bool still_home = !g_lan.online && g_lan.wants == PairRole::Host && g_pair.open && !g_pair.wire.pair.steam;
    run(6000, [] { return g_pair.open && g_pair.wire.pair.steam; });
    Check(still_home && g_lan.online && g_lan.wants == PairRole::Join && g_pair.open && g_pair.wire.pair.steam && SwOf(1).seat[1].id == g_ps.pc[2].id && PrSaid("an accepted invite is used now") == used + 1, "online: an invite accepted in the middle of a multiplayer game is used too, once he is back on the title screen");
    LeaveOnline(), run(1000, [] { return !g_pair.open && !SwOf(1).seat[1].id; });
    g_lan.wants = PairRole::Alone, run(200, SwNever);
    g_ps.pc[1].offline = true, g_time_ahead += 2 * g_echo.freq, run(200, SwNever);
    MnRun(g_mp.line[kMpOpen], 46);
    const bool grey_now = g_sl_grey && !OnlineOffered() && !HostOnline();
    MnRun(g_mp.line[kMpOnline], 46);
    const bool shut = MnShown({"LAN", "Online", "Back"});
    MnRun(g_mp.line[kMpBackA], 46);
    g_ps.pc[1].offline = false, g_time_ahead += 2 * g_echo.freq, run(200, SwNever);
    g_ps.refuse_make = 100000;
    const bool offered = HostOnline();
    run(200, SwNever);
    g_ps.pc[1].offline = true, g_time_ahead += 2 * g_echo.freq, run(200, SwNever);
    const bool chosen = g_lan.wants == PairRole::Host && !g_pair.open;
    online_line(kMpHost), run(100, SwNever);
    Check(grey_now && shut && offered && chosen && g_lan.wants == PairRole::Alone && button("Multiplayer"), "online: without Steam's servers Online is grey; a choice made before can still be taken back");
    SlTell(grey_now && shut && offered && chosen && g_lan.wants == PairRole::Alone && button("Multiplayer"));
    g_ps.pc[1].offline = false, g_time_ahead += 2 * g_echo.freq, run(200, SwNever);
    const bool chosen2 = HostOnline();
    run(200, SwNever);
    const bool title_not = !SavesOnLeaving();
    run(200, SwNever, true, false);
    const bool world_saves = !g_pair.open && SavesOnLeaving();
    LeaveOnline(), run(100, SwNever, true, false);
    const bool still_saves = SavesOnLeaving() && g_pair.file == PairFile::Menu && g_two_pcs;
    run(100, SwNever);
    Check(chosen2 && title_not && world_saves && still_saves && !SavesOnLeaving(), "online: a world that began with a choice over Steam is saved on Disconnect although no line ever opened; on the title screen that is over");
    SlTell(chosen2 && title_not && world_saves && still_saves && !SavesOnLeaving());
    g_ps.refuse_make = 0, g_time_ahead += 6 * g_echo.freq;
    const bool hosts = HostOnline() && run(5000, [] { return g_pair.open && g_pair.wire.pair.role == PairRole::Host; }) && SlLobbyOf(1);
    LeaveOnline(), run(1000, [] { return !g_pair.open && !SlLobbyOf(1); });
    Check(hosts && !g_pair.open && !SlLobbyOf(1), "online, for the screen: Host opens a game, and leaving takes it away again");
    Check(!PsBad() && SlNobodyNamed(), "online: in all of that Steam was only asked on its own thread, and the log names nobody");

    g_lan.wants = PairRole::Alone, run(400, [] { return !g_pair.open && !SwOf(1).seat[1].id; });
    g_steam_lobby.f = nullptr;
    online_line(kMpHost);
    run(1000, [] { return g_steam.dead != 0; });
    const LONG originals = g_sl_originals;
    run(100, SwNever);
    MnRun(g_mp.line[kMpOpen], 46);
    const bool grey_again = g_sl_grey && !OnlineOffered();
    title_step();
    const bool no_promise = g_lan.wants == PairRole::Alone && button("Multiplayer");
    MnRun(g_mp.line[kMpOnline], 46);
    const bool still = MnShown({"LAN", "Online", "Back"});
    MnRun(g_mp.line[kMpBackA], 46);
    Check(g_steam.dead && g_sl_originals > originals + 5 && grey_again && still && !g_mp.dead, "online: a fault switches off Steam alone; the game's own call goes on, and Online is grey again");

    Check(no_promise, "online: after that fault the choice is taken back: the button promises no game that cannot come");
    PutBack(img + kTitleStep, title_code, 14), SetGlobal(0x2C16B60, compare_was);
    g_lan.wants = PairRole::Alone, g_lan.online = g_lan.online_page = false, LineStep(false, nullptr, true);
    g_sl_stop = 1;
    if (pumps) WaitForSingleObject(pumps, 5000), CloseHandle(pumps);
    Write8(slot, slot_was);
    g_pump = {}, g_steam = steam_was, g_steam_lobby = SteamLobby{}, g_log_now = log_was, g_time_ahead = ahead_was;
}
