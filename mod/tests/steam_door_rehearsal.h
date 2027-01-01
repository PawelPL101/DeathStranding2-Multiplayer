#pragma once

static HostRules SdRules(int kind, const char* password = "", const char* code = "") {
    HostRules r;
    return r.kind = kind, strcpy_s(r.password, password), strcpy_s(r.code, code), r;
}
static LobbyPick SdPick(uint64_t lobby, const char* password = "", const char* code = "") {
    LobbyPick p;
    return p.lobby = lobby, p.open = true, strcpy_s(p.password, password), strcpy_s(p.code, code), p;
}
static void SdStrangers() {
    for (int i = 1; i <= kPsPcs; ++i)
        for (bool& f : g_ps.pc[i].friends) f = false;
}
static uint64_t SdOpen(const HostRules& rules) {
    SlWish(1, PairRole::Host, {}, rules);
    SlRun(4000, [] { return SlReady(1); }, 1);
    return SlLobbyOf(1) ? SlLobbyOf(1)->id : 0;
}
static int SdDenied(int pc) { return SlOf(pc).denied_for == SlOf(pc).want.number ? SlOf(pc).denied : -1; }
static bool SdAsks(int pc, const LobbyPick& pick) {
    SlOf(pc).denied_for = 0, SlWish(pc, PairRole::Join, pick);
    SlRun(6000, [&] { return SlReady(pc) || SdDenied(pc) >= 0; }, 6);
    return SlReady(pc);
}
static void SdTell(bool ok, int lines = 10) {
    for (int i = !ok && g_pr_lines > lines ? g_pr_lines - lines : 0; !ok && i < g_pr_lines; ++i) printf("      | %.150s\n", g_pr_said[i % 512]);
}
static void SdLooks(int pc, const char* code) { LobbyLocked(SlOf(pc), [&] { SlOf(pc).looks = SlOf(pc).looks_far = true, strcpy_s(SlOf(pc).looks_code, code); }); }

static void SteamDoorRehearsal() {
    BYTE salt[16], key[32], out[32], other[32];
    for (int i = 0; i < 16; ++i) salt[i] = static_cast<BYTE>(i);
    char hex[65] = {}, code[kCodeLetters + 1], code2[kCodeLetters + 1], mark[33], mark2[33];
    const bool slow = SlowKey("SECRET7", salt, key);
    HexOf(key, 32, hex);
    Check(slow && !_stricmp(hex, "e0a90989e7eaf475546244c2727922e362a811cc0b00f22f0a2e30da9bc9180d"), "steam door: the key made out of a password is the one another program makes of it (PBKDF2, SHA-256, 60000 rounds)");
    const bool proofs = ProofOf(key, 5, 6, out) && ProofOf(key, 5, 7, other) && !SameBytes(out, other, 32) && ProofOf(key, 4, 6, other) && !SameBytes(out, other, 32) && ProofOf(key, 5, 6, other) && SameBytes(out, other, 32);
    Check(proofs, "steam door: the answer to the password question is another one for every player and every lobby");
    Check(NewCode(code) && NewCode(code2) && GoodCode(code) && strcmp(code, code2) && CodeMark(code, mark) && CodeMark(code2, mark2) && strlen(mark) == 32 && strcmp(mark, mark2) && !strstr(mark, code) && !CodeMark("ABC", mark2) && !GoodCode("ABCDEFG0") && !GoodCode("ABCDEFGHJ") && !GoodCode(""),
          "steam door: codes come by chance, eight letters that cannot be mixed up; the lobby holds only a mark of one");
    Check(GoodPass("ABC") && GoodPass("SECRET712345") && !GoodPass("AB") && !GoodPass("SECRET7123456") && !GoodPass("abc") && !GoodPass("AB C") && !GoodPass(""), "steam door: a password has 3 to 12 large letters and digits");
    const DoorLine lines[] = {{0x1234567890ABCDEFull, 2, 0}, {7, 6, 0xDEADBEEF}};
    char text[400], half[400];
    DoorText(lines, 2, text, sizeof(text));
    DoorLine got = {};
    const bool read = DoorFor(text, 0x1234567890ABCDEFull, &got) && got.says == 2 && DoorFor(text, 7, &got) && got.says == 6 && got.of == 0xDEADBEEF && !DoorFor(text, 8, &got) && !DoorFor(text, 0, &got);
    int fooled = 0;
    for (size_t n = 0; n < strlen(text); ++n) strcpy_s(half, text), half[n] = 0, fooled += DoorFor(half, 7, &got);
    strcpy_s(half, text), half[17] = 'G', fooled += DoorFor(half, 7, &got), fooled += DoorFor(nullptr, 7, &got) + DoorFor("0000000000000007:1:00000000;", 7, &got) + DoorFor("0000000000000007:B:00000000;", 7, &got);
    Check(read && !fooled, "steam door: the host's answers are read as they were written; a text cut anywhere, or one that makes no sense, says nothing");
    Tries tries;
    int64_t t = 1000 * kSecond;
    for (int i = 0; i < kTriesFree - 1; ++i) TriedWrong(tries, 9, t);
    const bool free_ones = !TriesWait(tries, 9, t);
    TriedWrong(tries, 9, t);
    const bool waits = TriesWait(tries, 9, t + 59 * kSecond) && !TriesWait(tries, 9, t + 61 * kSecond) && !TriesWait(tries, 10, t);
    for (int i = 0; i < 20; ++i) TriedWrong(tries, 9, t);
    Check(free_ones && waits && TriesWait(tries, 9, t + 3599 * kSecond) && !TriesWait(tries, 9, t + 3601 * kSecond), "steam door: five wrong passwords are free, then there is a pause for that account alone, and it grows to an hour");
    wchar_t dir[MAX_PATH], rules[MAX_PATH], blocked[MAX_PATH];
    GetTempPathW(MAX_PATH, dir), _snwprintf_s(rules, _TRUNCATE, L"%lsds2coop-test-rules-%lu.txt", dir, GetCurrentProcessId()), _snwprintf_s(blocked, _TRUNCATE, L"%lsds2coop-test-blocked-%lu.txt", dir, GetCurrentProcessId());
    static OnlineFile a, b;
    a = b = OnlineFile{};
    a.rules = SdRules(kGamePrivate, "SECRET7", "ABCDEFGH"), a.show_ahead = a.show_full = true, a.show_locked = false;
    const bool blocks = BlockMan(a, 11, "One") && BlockMan(a, 12, "Two  words") && !BlockMan(a, 11, "One") && !BlockMan(a, 0, "x");
    for (uint64_t i = 1; i <= 20; ++i) WasIn(a, i, "Host");
    WasIn(a, 15, "Host");
    const bool wrote = WriteOnline(a, rules, blocked);
    ReadOnline(b, rules, blocked);
    Unblock(b, 11);
    Check(blocks && wrote && SameRules(a.rules, b.rules) && b.show_ahead && b.show_full && !b.show_locked && b.blocks == 1 && b.blocked[0].who == 12 && b.recents == kRecentMost && b.recent[0].who == 15 && b.recent[1].who == 20, "steam door: the host's rules, the blocked players and the last hosts come back from their files as they were");
    if (FILE* f = nullptr; !_wfopen_s(&f, rules, L"wb") && f) fputs("kind=9\npassword=a b\ncode=xx\nrecent=zz\nrecent=5\n=\nkind\n\xff\xfe\x01", f), fclose(f);
    b = OnlineFile{}, ReadOnline(b, rules, rules);
    Check(b.rules.kind == kGameFriends && !b.rules.password[0] && !b.rules.code[0] && !b.recents && !b.blocks, "steam door: a file full of nonsense changes nothing");
    DeleteFileW(rules), DeleteFileW(blocked);

    SlFresh(), SdStrangers();
    LobbyLocked(SlOf(1), [] { SlOf(1).region = 100, SlOf(1).episode = 7; });
    const uint64_t open = SdOpen(SdRules(kGamePublic));
    for (int i = 2; i <= 6; ++i) SdLooks(i, "");
    SlRun(4000, [] { return SlOf(2).shows == 1 && SlOf(2).shown[0].episode == 7; }, 6);
    const LobbyGame seen = SlOf(2).shown[0];
    Check(EpisodeOfSave("Do as you please\n\n\nEp ID.017:099998\nArea ID.0100\nDifficulty.05") == 17 && !EpisodeOfSave("Deliver it to 12 people") && !EpisodeOfSave("Ep ID.1") && !EpisodeOfSave(nullptr), "steam door: the episode of a save is read from its own line, never from its play time");
    Check(open && SlOf(2).shows == 1 && seen.fit == 1 && seen.kind == kGamePublic && !seen.lock && seen.players == 1 && seen.most == 4 && seen.region == 100 && seen.episode == 7 && !strcmp(seen.name, "Porter1") && !seen.who && seen.mark == MarkOf(g_ps.pc[1].id, open),
          "steam door: a public game stands in every stranger's list, with its host's name, the region and the episode");
    const bool two = SdAsks(2, SdPick(open)), three = SdAsks(3, SdPick(open)), four = SdAsks(4, SdPick(open));
    SlRun(1500, [] { return g_ps.pc[2].seats.id[4] && g_ps.pc[3].seats.id[4] && g_ps.pc[1].seats.id[4]; }, 6);
    bool same = two && three && four;
    for (int pc = 1; pc <= 4; ++pc) {
        same = same && g_ps.pc[pc].seats.me == pc;
        for (int s = 1; s <= 4; ++s) same = same && static_cast<uint64_t>(g_ps.pc[pc].seats.id[s]) == g_ps.pc[s].id;
    }
    Check(same && SwOf(2).seat[1].id == g_ps.pc[1].id && SlOf(3).players == 4, "steam door: four players come in one after the other, and every PC knows who has which number");
    const bool fifth = SdAsks(5, SdPick(open));
    Check(!fifth && (SdDenied(5) == kDoorFull || SlOf(5).does == LobbyDoes::Nothing) && !SwOf(5).seat[1].id && SlOf(1).players == 4, "steam door: a fifth one does not come in");
    SlWish(3, PairRole::Alone);
    SlRun(2000, [] { return !g_ps.pc[2].seats.id[3] && !SwOf(1).seat[3].id; }, 6);
    g_time_ahead += 11 * g_echo.freq;
    const bool now_he = SdAsks(5, SdPick(open));
    SlRun(1000, [] { return g_ps.pc[2].seats.id[3] != 0; }, 6);
    printf("      (in %d, denied %d, does %d, my number %ld, 2 sees %d, 4 has %ld, players %d)\n", now_he, SdDenied(5), static_cast<int>(SlOf(5).does), g_ps.pc[5].seats.me, g_ps.pc[2].seats.id[3] != 0, g_ps.pc[4].seats.me, SlOf(1).players);
    Check(now_he && g_ps.pc[5].seats.me == 3 && static_cast<uint64_t>(g_ps.pc[2].seats.id[3]) == g_ps.pc[5].id && g_ps.pc[4].seats.me == 4, "steam door: one goes, and the next one gets that number; the others keep theirs");
    Check(!PsBad() && SlNobodyNamed(), "steam door: all of that on Steam's own thread, and the log names nobody");

    SlFresh(), SdStrangers();
    const uint64_t locked = SdOpen(SdRules(kGamePublic, "SECRET7"));
    SdLooks(2, ""), SlRun(4000, [] { return SlOf(2).shows == 1; }, 6);
    bool told = false;
    if (const PsLobby* const l = SlLobbyOf(1))
        for (const PsData& d : l->data) told = told || strstr(d.value, "SECRET");
    Check(SlOf(2).shows == 1 && SlOf(2).shown[0].lock && !told, "steam door: the list says that a game asks for a password; the password itself stands nowhere");
    const bool without = SdAsks(2, SdPick(locked));
    const int asks = SdDenied(2);
    const bool wrong = SdAsks(2, SdPick(locked, "SECRET8"));
    const int no = SdDenied(2);
    const bool right = SdAsks(2, SdPick(locked, "SECRET7"));
    Check(!without && asks == kDoorAsksPass && !wrong && no == kDoorWrong && right && SwOf(1).seat[2].id == g_ps.pc[2].id && SlOf(1).wrong == 1, "steam door: without the password and with a wrong one nobody comes in, and he is told why; with the right one he does");
    SlWish(3, PairRole::Join, SdPick(locked, "GUESS"));
    SlRun(4000, [] { return SlLobbyOf(1) && PsIn(*SlLobbyOf(1), 3); }, 6);
    { PsHold hold; if (PsLobby* const l = SlLobbyOf(1)) strcpy_s(l->says[3], l->says[2]); }
    SlRun(600, [] { return SwOf(1).seat[3].id != 0; }, 6);
    Check(!SwOf(1).seat[3].id && SlOf(1).wrong >= 1, "steam door: the answer of another player opens nothing");
    { PsHold hold; if (PsLobby* const l = SlLobbyOf(1)) memset(l->says[3], 'Z', 500), l->says[3][500] = 0; }
    SlRun(200, [] { return false; }, 6);
    int in = 0, paused = 0;
    char guess[8];
    for (int i = 0; i < 6; ++i) _snprintf_s(guess, _TRUNCATE, "GUESS%d", i), in += SdAsks(4, SdPick(locked, guess)), paused += SdDenied(4) == kDoorPause;
    const bool even_right = SdAsks(4, SdPick(locked, "SECRET7"));
    const int why = SdDenied(4);
    g_time_ahead += 130 * g_echo.freq;
    const bool later = SdAsks(4, SdPick(locked, "SECRET7"));
    printf("      (in %d, paused %d, right %d, why %d, later %d)\n", in, paused, even_right, why, later), SdTell(!in && paused && !even_right && why == kDoorPause && later);
    Check(!in && paused && !even_right && why == kDoorPause && later, "steam door: who guesses has to wait, and then not even the right password helps until the pause is over");
    Check(!PsBad() && SlNobodyNamed(), "steam door: the password is in no line of the log");

    SlFresh();
    const uint64_t hidden = SdOpen(SdRules(kGamePrivate, "", "ABCDEFGH"));
    SdLooks(2, ""), SdLooks(3, "ABCDEFGJ");
    SlRun(1500, [] { return SlOf(2).shows || SlOf(3).shows; }, 6);
    const bool unseen = hidden && !SlOf(2).shows && !SlOf(3).shows && SlOf(2).searches && SlOf(3).searches;
    SdLooks(3, "ABCDEFGH"), g_time_ahead += 6 * g_echo.freq;
    SlRun(3000, [] { return SlOf(3).shows == 1; }, 6);
    const bool found = SlOf(3).shows == 1 && SlOf(3).shown[0].by_code && SlOf(3).shown[0].lobby == hidden;
    const bool comes = SdAsks(3, SdPick(hidden, "", "ABCDEFGH"));
    for (int i = 1; i <= kPsPcs; ++i) g_ps.pc[3].friends[i] = g_ps.pc[i].friends[3] = false;
    SlWish(1, PairRole::Alone), SlRun(2000, [] { return !SlReady(3); }, 6);
    const uint64_t next = SdOpen(SdRules(kGamePrivate, "", "ABCDEFGH"));
    g_time_ahead += 12 * g_echo.freq;
    SlRun(6000, [] { return SlReady(3); }, 6);
    printf("      (unseen %d, found %d, comes %d, another %d, ready %d, denied %d, does %d, searches %d, count %d)\n", unseen, found, comes, next != hidden, SlReady(3), SdDenied(3), static_cast<int>(SlOf(3).does), SlOf(3).searches, SlOf(3).count);
    SdTell(SlReady(3));
    Check(unseen && found && comes && next != hidden && SlReady(3) && SlOf(3).lobby == next, "steam door: a private game stands in no list, not even a friend's; its code finds it, a nearly right one does not, and finds the host's next one as well");
    Check(!PsBad() && SlNobodyNamed(), "steam door: and no code in the log");

    SlFresh(), SdStrangers();
    g_ps.pc[1].friends[2] = g_ps.pc[2].friends[1] = true;
    const uint64_t friends = SdOpen(SdRules(kGameFriends, "SECRET7"));
    if (PsLobby* const l = SlLobbyOf(1)) g_ps.pc[3].let_in = g_ps.pc[4].let_in = l->id;
    const bool stranger = SdAsks(3, SdPick(friends));
    const int not_his = SdDenied(3);
    SdTell(not_his == kDoorFriends);
    LobbyLocked(SlOf(1), [] { SlOf(1).looks_friends = true, SlOf(1).asks_in[0] = g_ps.pc[4].id; });
    SlRun(1000, [] { return g_ps.pc[1].invited_many == 1 && SlOf(1).friends_count == 1; }, 6);
    const bool list = SlOf(1).friends_count == 1 && SlOf(1).friends[0].who == g_ps.pc[2].id && SlOf(1).friends[0].plays;
    const bool invited = SdAsks(4, SdPick(friends));
    printf("      (stranger %d, denied %d, friends %d, invites %d, invited %d, denied %d)\n", stranger, not_his, SlOf(1).friends_count, g_ps.pc[1].invited_many, invited, SdDenied(4));
    Check(friends && !stranger && not_his == kDoorFriends && list && g_ps.pc[1].invites[0] == g_ps.pc[4].id && invited, "steam door: a game for friends takes no stranger in and says why; who was invited comes in without the password");

    LobbyLocked(SlOf(1), [] { SlOf(1).blocked[0] = g_ps.pc[4].id, SlOf(1).blocks = 1; });
    SlRun(400, [] { return false; }, 6);
    const bool still = SwOf(1).seat[2].id == g_ps.pc[4].id;
    g_time_ahead += 9 * g_echo.freq;
    SlRun(1000, [] { return !SwOf(1).seat[2].id; }, 6);
    const bool gone = !SwOf(1).seat[2].id;
    SlWish(4, PairRole::Alone), SlRun(200, [] { return false; }, 6);
    const bool again = SdAsks(4, SdPick(friends));
    const int says = SdDenied(4);
    LobbyLocked(SlOf(1), [] { SlOf(1).blocks = 0; });
    SlRun(200, [] { return false; }, 6);
    Check(still && gone && !again && says == kDoorBlocked && SdAsks(4, SdPick(friends)), "steam door: a blocked player loses his place and does not come back in, not even with an invite, until he is unblocked");

    SlFresh(), SdStrangers();
    const struct { const char *key, *value; } odd[] = {{"kind", "0"}, {"kind", "4"}, {"kind", ""}, {"lock", "2"}, {"players", "4294967297"}, {"most", "200"}, {"game", "0x1108900"}, {"ds2coop", "11"}};
    int shown = 0, tried = 0;
    for (const auto& o : odd) {
        for (PsLobby& l : g_ps.lobbies) l = PsLobby{};
        PsLobby& l = g_ps.lobbies[SlMade(3, 2, 10, "1108900", "1F", "1", "4")];
        PsPut(l, "kind", "2"), PsPut(l, "name", "Porter3"), PsPut(l, o.key, o.value);
        SlOf(2).count = SlOf(2).shows = 0, SdLooks(2, ""), g_time_ahead += 13 * g_echo.freq;
        const int searches = SlOf(2).searches;
        SlRun(1200, [&] { return SlOf(2).searches > searches + 1; }, 2);
        SlRun(200, [] { return false; }, 2), ++tried, shown += SlOf(2).shows != 0;
    }
    for (PsLobby& l : g_ps.lobbies) l = PsLobby{};
    PsLobby& long_one = g_ps.lobbies[SlMade(3, 2, 10, "1108900", "1F", "1", "4")];
    char wide[500];
    memset(wide, 'W', 499), wide[499] = 0;
    PsPut(long_one, "kind", "2"), PsPut(long_one, "name", wide), PsPut(long_one, "episode", "99999"), PsPut(long_one, "region", "-5"), PsPut(long_one, "host", "nonsense"), PsPut(long_one, "salt", wide), PsPut(long_one, "lock", "1"), long_one.hand = false, PsPut(long_one, "door", wide);
    SlOf(2).count = 0, g_time_ahead += 13 * g_echo.freq;
    SlRun(3000, [] { return SlOf(2).shows == 1; }, 2);
    const bool tame = SlOf(2).shows == 1 && strlen(SlOf(2).shown[0].name) < kFriendNameRoom && !SlOf(2).shown[0].episode && !SlOf(2).shown[0].region && !SlOf(2).shown[0].mark;
    SlWish(2, PairRole::Join, SdPick(long_one.id, "SECRET7"));
    SlRun(1500, [] { return SlOf(2).does == LobbyDoes::Inside; }, 2);
    SlRun(300, [] { return false; }, 2);
    g_time_ahead += 13 * g_echo.freq;
    SlRun(1000, [] { return SdDenied(2) >= 0; }, 2);
    Check(tried == 8 && !shown && tame && SdDenied(2) == 0 && !SwOf(2).seat[1].id && !PsBad(), "steam door: nonsense in a stranger's lobby is not shown; a name without end is cut, and a host who answers nonsense is left after a while");
    printf("      (shown %d, tame %d, denied %d)\n", shown, tame, SdDenied(2));
}
