#pragma once

namespace ds2coop {

constexpr char kOnHost[] = "Host a Game", kOnByCode[] = "Join with a Code", kOnFriendsBar[] = "Friends' Games", kOnPublicBar[] = "Public Games", kOnFilterBar[] = "Filters";
constexpr char kOnFull[] = "Full Games", kOnLocked[] = "Games with a Password", kOnAhead[] = "Games Ahead of Your Story", kOnShown[] = "Shown", kOnHidden[] = "Hidden";
constexpr char kOnWho[] = "Who Can Join", kOnPass[] = "Password", kOnNoPass[] = "None", kOnCode[] = "Code", kOnNewCode[] = "New Code", kOnStart[] = "Pick a Save and Start";
constexpr char kOnBlocked[] = "Blocked Players", kOnUnblock[] = "Unblock", kOnDone[] = "Done", kOnDelete[] = "Delete", kOnPaste[] = "Paste", kOnCancel[] = "Cancel", kOnPick[] = "Pick a Save", kOnLeave[] = "Leave";
constexpr char kOnJoinAnyway[] = "Join Anyway", kOnTryAgain[] = "Enter the Password", kOnNoSteam[] = "Steam is not connected";

enum class OnView : int { Main, Host, HostPass, Code, Find, Pass, Spoiler, No, Blocked, Joining, Inside };
enum : uint32_t { kOnRowBar = 1, kOnRowHost, kOnRowByCode, kOnRowLeave, kOnRowFull, kOnRowLocked, kOnRowAhead, kOnRowBlocked, kOnRowWho, kOnRowPass, kOnRowCode, kOnRowNewCode, kOnRowStart, kOnRowBack,
                  kOnRowDone, kOnRowDelete, kOnRowPaste, kOnRowNote, kOnRowYes, kOnRowPick, kOnRowBarFilter, kOnRowBarFriends, kOnRowBarPublic, kOnRowNoFriends, kOnRowNoPublic, kOnRowLetter = 0x100, kOnRowMan = 0x200, kOnRowGame = 0x10000 };
constexpr LONG64 kOnFindFor = 15;
struct OnlinePage {
    volatile LONG dead = 0;
    int hosts = 0, joins = 0, refused = 0;
    bool keys[256] = {};
    SRWLOCK lock = SRWLOCK_INIT;
    OnView view = OnView::Main;
    HostRules rules;
    bool full = false, locked = true, ahead = false, edited = false, offered = false;
    SteamMan blocked[kBlockedMost] = {};
    int blocks = 0;
    FriendGame game[kLobbyGames] = {};
    int games = 0, episode = 0, no = 0;
    FriendGame pick = {};
    char code[kCodeLetters + 1] = {}, word[kPassMost + 1] = {}, joined[kFriendNameRoom] = {};
    LONG64 finds = 0;
    PairRole chosen = PairRole::Alone;
    OnlineIs is = {};
    bool copied = false;
    bool join = false, again = false, leave = false, copy = false, paste = false, fresh = false;
    uint64_t unblock = 0;
};
inline OnlinePage g_online_page;
template <class F> inline void OnLocked(F&& f) {
    AcquireSRWLockExclusive(&g_online_page.lock);
    __try {
        f(g_online_page);
    } __finally {
        ReleaseSRWLockExclusive(&g_online_page.lock);
    }
}

inline int EpisodeNow() {
    static volatile LONG dead = 0;
    int id = 0;
    Guarded(&dead, "the episode", [&] {
        const BYTE* const holder = Rd<const BYTE*>(g_echo.base, 0x623EB20);
        BYTE* const goals = holder && !g_echo.on_title ? Rd<BYTE*>(holder, 0x20) : nullptr;
        const BYTE* const now = goals ? Call<const BYTE*>(0x13A4C00, goals) : nullptr;
        id = now ? Rd<int>(now, 0x28) : 0;
    });
    return id > 0 && id < 100 ? id : 0;
}
inline int RegionNow() { return RegionOf(g_pair.word); }
inline bool OnAhead(const OnlinePage& p, const FriendGame& g) { return g.episode > 1 && g.episode > p.episode; }

inline void OnAbout(const OnlinePage& p, const FriendGame& g, char (&out)[sizeof(MscRow::about)]) {
    const char* const region = RegionName(static_cast<uint16_t>(g.region));
    char episode[24] = {};
    if (g.episode) _snprintf_s(episode, _TRUNCATE, "Episode %d\n", g.episode);
    _snprintf_s(out, _TRUNCATE, "Host: %s\nPlayers: %d / %d\n%s%s%s%s%s%s", g.name, g.players, g.most, episode, region ? region : "", region ? "\n" : "", OnAhead(p, g) ? "Further in the story than you\n" : "",
                g.lock ? "Asks for a password\n" : "", g.known ? "You have played here before" : "");
}
inline void OnGames(const OnlinePage& p, RowsOut& r, bool friends) {
    int n = 0, hidden = 0;
    for (int i = 0; i < p.games; ++i) {
        const FriendGame& g = p.game[i];
        if (g.by_code || g.friends != friends) continue;
        if (!friends && ((!p.full && g.players >= g.most) || (!p.locked && g.lock) || (!p.ahead && OnAhead(p, g)) || g.fit != 1)) { ++hidden; continue; }
        char value[48], about[sizeof(MscRow::about)], episode[16] = {};
        if (g.episode) _snprintf_s(episode, _TRUNCATE, "Ep. %d   ", g.episode);
        _snprintf_s(value, _TRUNCATE, "%s%s%d / %d", episode, g.lock ? "Password   " : "", g.players, g.most);
        r.Add(kOnRowGame + g.number, MscKind::Line, g.fit != 1 || g.players >= g.most, g.name, g.fit == 2 ? kWordOtherGame : g.fit == 3 ? kWordOtherMod : value);
        OnAbout(p, g, about), r.Panel(kOnRowGame + g.number, about, g.region), ++n;
    }
    const uint32_t note = friends ? kOnRowNoFriends : kOnRowNoPublic;
    if (n && !hidden) return;
    char text[64];
    if (hidden) _snprintf_s(text, _TRUNCATE, hidden == 1 ? "%d game is hidden" : "%d games are hidden", hidden);
    else strcpy_s(text, friends ? "No friend is hosting right now" : kWordLooking);
    r.Add(note, MscKind::Note, true, text);
    r.Panel(note, hidden ? "These games are full, ask for a password, are further in the story than you, or have another version. Change the filters above to see them." : friends ? "Games that your Steam friends host show up here by themselves." : "Open games from all over the world show up here by themselves.", 0);
}
inline void OnLetters(RowsOut& r, const char* title, const char* typed, int most, bool code) {
    char shows[24] = {};
    const int n = static_cast<int>(strlen(typed));
    for (int i = 0, at = 0; i < (code ? most : n + (n < most)); ++i) {
        if (code && i == most / 2) shows[at++] = ' ';
        shows[at++] = i < n ? typed[i] : '_';
    }
    r.Add(kOnRowBar, MscKind::Bar, false, title);
    r.Add(kOnRowDone, MscKind::Line, false, kOnDone, shows), r.Panel(kOnRowDone, code ? "Type the code on your keyboard, paste it, or pick its letters below." : "3 to 12 letters and numbers. Type on your keyboard, or pick below.", 0);
    r.Add(kOnRowDelete, MscKind::Line, false, kOnDelete), r.Add(kOnRowPaste, MscKind::Line, false, kOnPaste);
    const char* const all = code ? kCodeOf : "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789";
    for (const char* c = all; *c; ++c) {
        const char one[2] = {*c, 0};
        r.Add(kOnRowLetter + static_cast<uint32_t>(*c), MscKind::Line, false, one);
    }
    r.Add(kOnRowBack, MscKind::Line, false, kWordBack);
}
inline const char* OnWhy(int says) {
    switch (says) {
        case kDoorAsksPass: return "This game asks for a password.";
        case kDoorWrong: return "The password is wrong.";
        case kDoorPause: return "Too many wrong passwords. Try again later.";
        case kDoorFull: return "This game is full.";
        case kDoorBlocked: return "You are blocked by this host.";
        case kDoorFriends: return "This game is for the host's friends only.";
        case 0: return "There is no open game with this code.";
        default: return "The host did not answer.";
    }
}
inline void OnlineRows(RowsOut& r, uint32_t* view) {
    OnLocked([&](const OnlinePage& p) {
        OnView v = p.view;
        if (p.chosen == PairRole::Join) v = p.is.does == LobbyDoes::Inside && p.is.players ? OnView::Inside : OnView::Joining;
        if (view) *view = 0x100 + static_cast<uint32_t>(v) + (v == OnView::Main ? (p.chosen == PairRole::Host ? 0x1000 : 0) + (p.offered ? 0x2000 : 0) + (p.blocks ? 0x4000 : 0) : 0);
        const auto bar = [&](const char* text) { r.Add(kOnRowBar, MscKind::Bar, false, text); };
        const auto line = [&](uint32_t id, const char* text, const char* value = "", const char* about = "") { r.Add(id, MscKind::Line, false, text, value), r.Panel(id, about, 0); };
        const auto note = [&](const char* text, const char* about = "") { r.Add(kOnRowNote, MscKind::Note, false, text), r.Panel(kOnRowNote, about, 0); };
        const char* const kinds[] = {"Friends Only", "Everyone", "Only with the Code"};
        const char* const kind = kinds[p.rules.kind - 1];
        char text[sizeof(MscRow::about)];
        switch (v) {
            case OnView::Joining:
                bar("Joining"), line(kOnRowLeave, kOnCancel), note("Connecting to the host...");
                return;
            case OnView::Inside:
                bar(p.joined[0] ? p.joined : "Joined"), line(kOnRowPick, kOnPick, "", "Your place is kept. Pick the save you want to play with.");
                if (p.pick.episode && OnAhead(p, p.pick)) _snprintf_s(text, _TRUNCATE, "The host is in episode %d, further in the story than you.", p.pick.episode), note(text, text);
                line(kOnRowLeave, kOnLeave);
                return;
            case OnView::Host:
                bar(kOnHost), line(kOnRowStart, kOnStart, "", "You can be up to 4 players. Everybody plays in your world with their own save.");
                line(kOnRowWho, kOnWho, kind, p.rules.kind == kGameFriends ? "Your Steam friends see your game and can join it." : p.rules.kind == kGamePublic ? "Everyone sees your game in the list of public games." : "Your game is in no list. It is found with its code or by your invite.");
                line(kOnRowPass, kOnPass, p.rules.password[0] ? p.rules.password : kOnNoPass, "Whoever joins has to enter it. Friends you invite from the game do not need it.");
                if (p.rules.kind == kGamePrivate) {
                    char code[12];
                    _snprintf_s(code, _TRUNCATE, "%.4s %s", p.rules.code, p.rules.code + 4);
                    line(kOnRowCode, kOnCode, p.copied ? "Copied" : code, "Give this code to the people you want to play with. Press to copy it."), line(kOnRowNewCode, kOnNewCode, "", "The old code does not work any more then.");
                }
                return;
            case OnView::HostPass: return OnLetters(r, kOnPass, p.word, kPassMost, false);
            case OnView::Pass: return OnLetters(r, p.no == kDoorWrong ? "Wrong Password" : kOnTryAgain, p.word, kPassMost, false);
            case OnView::Code: return OnLetters(r, kOnByCode, p.code, kCodeLetters, true);
            case OnView::Find: bar(kOnByCode), line(kOnRowBack, kOnCancel), note("Looking for the game..."); return;
            case OnView::Spoiler:
                _snprintf_s(text, _TRUNCATE, "This host is in episode %d. Playing there can show you parts of the story that you have not seen yet.", p.pick.episode);
                bar("Story Spoilers"), line(kOnRowBack, kWordBack, "", text), line(kOnRowYes, kOnJoinAnyway, "", text);
                return;
            case OnView::No:
                bar("Could Not Join"), line(kOnRowBack, kWordBack, "", OnWhy(p.no)), note(OnWhy(p.no), OnWhy(p.no));
                return;
            case OnView::Blocked:
                bar(kOnBlocked), line(kOnRowBack, kWordBack);
                for (int i = 0; i < p.blocks; ++i) line(kOnRowMan + static_cast<uint32_t>(i), p.blocked[i].name, kOnUnblock, "Press to let this player join your games again.");
                if (!p.blocks) note("Nobody is blocked");
                return;
            default: break;
        }
        bar(kWordYourGame);
        if (p.chosen == PairRole::Host) line(kOnRowLeave, kDisconnect, kind, kAboutLeave);
        else if (!p.offered) note(kOnNoSteam, "Playing over the internet needs Steam to be online.");
        else line(kOnRowHost, kOnHost, "", "Open your game for friends, for everyone, or only for people with a code."), line(kOnRowByCode, kOnByCode, "", "Join a private game with the code of its host.");
        if (p.blocks) line(kOnRowBlocked, kOnBlocked);
        if (!p.offered) return;
        r.Add(kOnRowBarFriends, MscKind::Bar, false, kOnFriendsBar), OnGames(p, r, true);
        r.Add(kOnRowBarFilter, MscKind::Bar, false, kOnFilterBar);
        line(kOnRowAhead, kOnAhead, p.ahead ? kOnShown : kOnHidden, "Public games whose host is further in the story than you. They can spoil it."), line(kOnRowLocked, kOnLocked, p.locked ? kOnShown : kOnHidden), line(kOnRowFull, kOnFull, p.full ? kOnShown : kOnHidden);
        r.Add(kOnRowBarPublic, MscKind::Bar, false, kOnPublicBar), OnGames(p, r, false);
    });
}

inline void OnGoes(OnlinePage& p) {
    if (p.view != OnView::Spoiler && p.view != OnView::Pass && !p.ahead && OnAhead(p, p.pick)) return void(p.view = OnView::Spoiler);
    if (p.view != OnView::Pass && p.pick.lock) return p.word[0] = 0, p.no = 0, void(p.view = OnView::Pass);
    p.join = true;
}
inline void OnType(OnlinePage& p, char c) {
    const bool code = p.view == OnView::Code;
    if (!code && p.view != OnView::Pass && p.view != OnView::HostPass) return;
    char* const to = code ? p.code : p.word;
    const size_t n = strlen(to), most = code ? kCodeLetters : kPassMost;
    if (!c) { if (n) to[n - 1] = 0; return; }
    if (c >= 'a' && c <= 'z') c = static_cast<char>(c - 'a' + 'A');
    if (n >= most || !(code ? strchr(kCodeOf, c) != nullptr : (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9'))) return;
    to[n] = c, to[n + 1] = 0;
}
inline bool OnLetterDown() {
    for (int k = '0'; k <= 'Z'; ++k)
        if ((k <= '9' || k >= 'A') && g_online_page.keys[k]) return true;
    return false;
}
inline Wish OnlinePressed(uint32_t id) {
    Wish save = Wish::None;
    OnLocked([&](OnlinePage& p) {
        const bool typing = p.view == OnView::Code || p.view == OnView::Pass || p.view == OnView::HostPass;
        if (typing && OnLetterDown()) return;
        if (id > kOnRowLetter && id < kOnRowLetter + 0x80) return OnType(p, static_cast<char>(id - kOnRowLetter));
        if (id >= kOnRowMan && id < kOnRowMan + static_cast<uint32_t>(p.blocks)) return void(p.unblock = p.blocked[id - kOnRowMan].who);
        if (id >= kOnRowGame) {
            for (int i = 0; i < p.games; ++i)
                if (kOnRowGame + p.game[i].number == id && p.game[i].fit == 1) return p.pick = p.game[i], p.code[0] = p.word[0] = 0, OnGoes(p);
            return;
        }
        switch (id) {
            case kOnRowHost: p.view = OnView::Host, p.fresh = !p.rules.code[0]; return;
            case kOnRowByCode: p.view = OnView::Code, p.code[0] = 0; return;
            case kOnRowLeave: p.leave = true; return;
            case kOnRowBlocked: p.view = OnView::Blocked; return;
            case kOnRowFull: p.full = !p.full, p.edited = true; return;
            case kOnRowLocked: p.locked = !p.locked, p.edited = true; return;
            case kOnRowAhead: p.ahead = !p.ahead, p.edited = true; return;
            case kOnRowWho: p.rules.kind = p.rules.kind % 3 + 1, p.edited = true, p.copied = false; return;
            case kOnRowCode: p.copy = p.copied = true; return;
            case kOnRowNewCode: p.fresh = true, p.copied = false; return;
            case kOnRowPass: p.view = OnView::HostPass, strcpy_s(p.word, p.rules.password); return;
            case kOnRowStart: save = Wish::Host; return;
            case kOnRowPick: save = Wish::Join; return;
            case kOnRowYes: return OnGoes(p);
            case kOnRowDelete: return OnType(p, 0);
            case kOnRowPaste: p.paste = true; return;
            case kOnRowDone:
                if (p.view == OnView::Code && GoodCode(p.code)) p.view = OnView::Find, p.finds = Now();
                else if (p.view == OnView::HostPass && (!p.word[0] || GoodPass(p.word))) strcpy_s(p.rules.password, p.word), p.edited = true, p.view = OnView::Host;
                else if (p.view == OnView::Pass && GoodPass(p.word)) p.no ? void(p.again = true) : OnGoes(p);
                return;
            case kOnRowBack: p.view = p.view == OnView::HostPass ? OnView::Host : p.view == OnView::Find ? OnView::Code : OnView::Main; return;
            default: return;
        }
    });
    return save;
}
inline bool OnlineBack() {
    bool was = false;
    OnLocked([&](OnlinePage& p) {
        if (p.chosen == PairRole::Join || p.view == OnView::Main) return;
        was = true, p.view = p.view == OnView::HostPass ? OnView::Host : p.view == OnView::Find ? OnView::Code : OnView::Main;
    });
    return was;
}

inline void OnClipboard(OnlinePage& p, bool in, const char* text) {
    if (!OpenClipboard(nullptr)) return;
    if (in) {
        const HANDLE h = GetClipboardData(CF_UNICODETEXT);
        const SIZE_T room = h ? GlobalSize(h) / 2 : 0;
        if (const wchar_t* const w = h ? static_cast<const wchar_t*>(GlobalLock(h)) : nullptr) {
            OnLocked([&](OnlinePage& s) {
                (s.view == OnView::Code ? s.code : s.word)[0] = 0;
                for (SIZE_T i = 0; i < room && i < 64 && w[i]; ++i)
                    if (w[i] < 0x80 && w[i] > ' ') OnType(s, static_cast<char>(w[i]));
            });
            GlobalUnlock(h);
        }
    } else if (const HGLOBAL h = GlobalAlloc(GMEM_MOVEABLE, 2 * (strlen(text) + 1))) {
        wchar_t* const w = static_cast<wchar_t*>(GlobalLock(h));
        for (size_t i = 0; i <= strlen(text); ++i) w[i] = static_cast<wchar_t>(text[i]);
        GlobalUnlock(h), EmptyClipboard();
        if (!SetClipboardData(CF_UNICODETEXT, h)) GlobalFree(h);
    }
    CloseClipboard();
    (void)p;
}
inline void OnKeys(OnlinePage& p, bool typing) {
    DWORD of = 0;
    const HWND front = GetForegroundWindow();
    const bool mine = typing && front && GetWindowThreadProcessId(front, &of) && of == GetCurrentProcessId();
    for (int k = VK_BACK; k <= 'Z'; ++k) {
        if (k != VK_BACK && !(k >= '0' && k <= '9') && !(k >= 'A' && k <= 'Z')) continue;
        const bool down = mine && (GetAsyncKeyState(k) & 0x8000);
        if (down && !p.keys[k]) OnLocked([&](OnlinePage& s) { OnType(s, k == VK_BACK ? '\0' : static_cast<char>(k)); }), g_msc.light_to = 1;
        p.keys[k] = down;
    }
}
inline void OnlinePageStep(bool open, const SavePick* saves, int found) {
    static bool looked = false;
    OnlineFile& o = g_online_file;
    OnlinePage& p = g_online_page;
    if (!g_steam_online) return;
    if (!open) {
        if (looked) OnlineLooks(false), OnKeys(p, false), InterlockedExchange(&g_msc.hold_tab, -1);
        looked = false;
        OnLocked([](OnlinePage& s) {
            if (s.view != OnView::No && s.view != OnView::Pass) s.view = OnView::Main;
        });
    }
    int episode = 0;
    for (int i = 0; open && i < found; ++i) {
        const int is = saves[i].episode;
        episode = is > episode ? is : episode;
    }
    FriendGame games[kLobbyGames];
    const int n = open ? FriendGames(games, kLobbyGames) : 0;
    const OnlineIs is = OnlineNow();
    const LONG no = InterlockedExchange(&g_online_no, 0);
    const PairRole chosen = g_lan.online ? g_lan.wants : PairRole::Alone;
    bool join = false, again = false, leave = false, copy = false, paste = false, typing = false, finding = false;
    uint64_t unblock = 0;
    char code[kCodeLetters + 1] = {}, own[kCodeLetters + 1] = {}, word[kPassMost + 1] = {}, joined[kFriendNameRoom] = {};
    uint32_t number = 0;
    LobbyLocked(g_steam_lobby, [&] { memcpy(joined, g_steam_lobby.in_name, sizeof(joined)); });
    OnLocked([&](OnlinePage& s) {
        if (s.fresh && NewCode(s.rules.code)) s.edited = true;
        s.fresh = false;
        if (s.unblock) unblock = s.unblock, s.unblock = 0;
        if (s.edited) o.rules = s.rules, o.show_full = s.full, o.show_locked = s.locked, o.show_ahead = s.ahead, o.changed = true, s.edited = false;
        else s.rules = o.rules, s.full = o.show_full, s.locked = o.show_locked, s.ahead = o.show_ahead;
        s.offered = OnlineOffered(), s.is = is, s.chosen = chosen, memcpy(s.joined, joined, sizeof(joined));
        if (open) memcpy(s.game, games, sizeof(games[0]) * static_cast<size_t>(n)), s.games = n, s.episode = episode;
        if (no) ++s.refused, s.no = static_cast<int>(no), s.view = no == kDoorAsksPass || no == kDoorWrong ? OnView::Pass : OnView::No, s.word[0] = 0;
        if (s.view == OnView::Find) {
            for (int i = 0; i < s.games && s.view == OnView::Find; ++i)
                if (s.game[i].by_code && s.game[i].fit == 1) s.pick = s.game[i], OnGoes(s);
            if (s.view == OnView::Find && Now() - s.finds > kOnFindFor * g_echo.freq) s.no = 0, s.view = OnView::No;
        }
        finding = s.view == OnView::Find || ((s.view == OnView::Spoiler || s.view == OnView::Pass || s.join) && s.code[0]);
        if (finding) strcpy_s(code, s.code);
        join = s.join, again = s.again, leave = s.leave, copy = s.copy, paste = s.paste, number = s.pick.number;
        strcpy_s(word, s.word), strcpy_s(own, s.rules.code);
        s.join = s.again = s.leave = s.copy = s.paste = false;
        typing = s.view == OnView::Code || s.view == OnView::Pass || s.view == OnView::HostPass;
    });
    if (unblock) Unblock(o, unblock), Event("multiplayer: a player was unblocked");
    OnLocked([&](OnlinePage& s) { memcpy(s.blocked, o.blocked, sizeof(s.blocked)), s.blocks = o.blocks; });
    if (open) looked = true, OnlineLooks(true, code), OnKeys(p, typing), InterlockedExchange(&g_msc.hold_tab, typing ? 1 : -1);
    if (copy) OnClipboard(p, false, own);
    if (paste) OnClipboard(p, true, nullptr);
    if (InterlockedExchange(&g_online_shows, 0) && !open) InterlockedExchange(&g_msc.opens_at, 1);
    if (leave) LeaveOnline(), g_lan.nobody = true, InterlockedExchange(&g_msc.say, 1), Event("multiplayer: left the choice over Steam");
    if (join || again) {
        const bool good = again ? AgainOnline(word) : JoinOnline(number, word, code);
        if (good) ++p.joins, g_lan.picked = g_lan.nobody = false, InterlockedExchange(&g_msc.say, 1);
        OnLocked([&](OnlinePage& s) { good ? void(s.view = OnView::Main) : void((s.no = kDoorMost + 1, s.view = OnView::No)); });
        Event("multiplayer: chosen on the screen: a game over Steam%s", good ? "" : ": it is not there any more");
    }
    SecureZeroMemory(word, sizeof(word));
}
inline void LogOnlinePage() {
    const OnlinePage& p = g_online_page;
    if (g_log_now && g_steam_online) g_log_now("online page: %s | hosted %d, joined %d, turned away %d | blocked %d, played with before %d", p.dead ? "OFF AFTER A FAULT" : "on", p.hosts, p.joins, p.refused, g_online_file.blocks, g_online_file.recents);
}

}
