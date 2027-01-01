#pragma once

namespace ds2coop {

constexpr char kWasKicked[] = "%s was kicked", kYouWereKicked[] = "You were kicked";
constexpr char kWasUnstable[] = "%s was disconnected. Their connection is unstable";
constexpr int kMen = 4;
constexpr int64_t kKickWaits = 5 * kSecond;
constexpr int64_t kKickHolds = 120 * kSecond;

struct KickWord { uint32_t state, say; };
constexpr Field kKickSent[] = {{offsetof(KickWord, say), 4, false}};
struct Kicks {
    KickWord mine[1] = {}, his[1] = {};
    bool on = false;
    uint32_t who = 0;
    int64_t open_since = 0, last = 0;
    LONG byes = 0;
    bool out = false;
    uint32_t why = kSayKicked;
    bool his_router = false;
    bool tell_him = false, tell_me = false;
    char name[kNameRoom] = {};
    volatile LONG dead = 0, refused = 0;
    int kicked = 0, forced = 0, was_kicked = 0;
};
inline Kicks g_kicks;
inline void SetKickTableAt(Tables* all, KickWord* words, Kicks* with) {
    if (!words || all->tables < 32 || all->tables > 43) return;
    static BYTE nothing[8];
    for (; all->tables < 43; ++all->tables) {
        Table& e = all->table[all->tables];
        e.first = nothing, e.stride = sizeof(nothing), e.slots = 1;
        e.live = [](const Table&, const BYTE*, int, uint64_t* key) { return *key = 0, false; };
        e.begin = e.end = NothingToDo;
        e.good = [](const Table&, const BYTE*) { return false; };
        e.ready = [](const Table&, BYTE*, uint64_t) {};
    }
    Table& t = all->table[43];
    all->tables = 44;
    t.first = reinterpret_cast<BYTE*>(words), t.stride = sizeof(KickWord), t.slots = 1, t.field = kKickSent, t.fields = 1, t.with = with;
    t.live = [](const Table&, const BYTE* e, int, uint64_t* key) { return *key = 1, As<KickWord>(e).state == 2; };
    t.begin = [](const Table&, BYTE* e) { As<KickWord>(e) = {1, 0}; };
    t.good = [](const Table& tb, const BYTE* e) {
        const bool good = As<KickWord>(e).say >= kSayKicked && As<KickWord>(e).say <= kSayMyRouter;
        if (!good && tb.with) InterlockedIncrement(&static_cast<Kicks*>(tb.with)->refused);
        return good;
    };
    t.ready = [](const Table&, BYTE* e, uint64_t) { As<KickWord>(e).state = 2; };
    t.end = [](const Table&, BYTE* e) { As<KickWord>(e) = {}; };
}
inline void SetKickTable(Tables* all, const TableSet& in) {
    SetKickTableAt(all, in.shells == g_shots.his ? g_kicks.his : g_net.mine.shells && in.shells == g_net.mine.shells ? g_kicks.mine : nullptr, &g_kicks);
}

struct KickIn {
    bool host, guest, open, world, title;
    uint32_t who;
    bool asked;
    const char* name;
    int64_t now;
    LONG byes;
    uint32_t why;
    bool my_router;
};
enum class KickDo { Nothing, Go, End };
inline KickDo KickStep(Kicks& k, const KickIn& in) {
    KickDo what = KickDo::Nothing;
    if (k.his[0].state == 2) {
        k.his[0].state = 1;
        const uint32_t say = k.his[0].say;
        if (in.host && say == kSayMyRouter) k.his_router = true;
        if (in.guest && say != kSayMyRouter) k.why = say, k.tell_me = say == kSayKicked, ++k.was_kicked, what = KickDo::Go;
    }
    if (in.asked && in.host && in.open && !k.on) {
        k.why = in.why ? in.why : kSayKicked;
        k.on = true, k.who = in.who, k.open_since = k.last = in.now, ++k.kicked;
        _snprintf_s(k.name, _TRUNCATE, "%s", in.name ? in.name : ""), k.tell_him = k.name[0] != 0 && k.why != kSayMine;
    }
    if (k.on && !in.host) k.on = false;
    if (k.on && in.open && in.who != k.who) k.on = false;
    if (k.on && in.open) {
        if (!k.open_since) k.open_since = in.now;
        k.last = in.now, k.byes = in.byes;
        if (in.now - k.open_since > kKickWaits) k.open_since = in.now, ++k.forced, what = KickDo::End;
    } else if (k.on) {
        k.open_since = 0;
        if (in.byes > k.byes || in.now - k.last > kKickHolds) k.on = false;
    }
    k.mine[0] = k.on && in.open ? KickWord{2, k.why} : in.guest && in.open && in.my_router ? KickWord{2, kSayMyRouter} : KickWord{};
    if (!in.open) k.his_router = false;
    if (in.title) k.tell_me = k.tell_him = false;
    if (k.tell_him && in.world) {
        char text[kNameRoom + sizeof(kWasUnstable)];
        _snprintf_s(text, _TRUNCATE, k.why == kSayKicked ? kWasKicked : kWasUnstable, k.name);
        if (ShowInFeedAs(text, kFeedGone)) k.tell_him = false, Event("players: said that the other one was kicked");
    }
    if (k.tell_me && in.world && ShowInFeedAs(kYouWereKicked, kFeedGone)) k.tell_me = false, Event("players: said that I was kicked");
    return what;
}
inline bool KickHolds() { return g_kicks.on && !g_kicks.dead; }
inline bool KickedOut() { return g_kicks.out; }
inline uint32_t KickedWhy() { return g_kicks.why; }
inline void KickedStaysOut() {
    Kicks& k = g_kicks;
    if (!k.out) return;
    if (!g_two_pcs || !g_pair.open || g_echo.on_title || g_lan.wants != PairRole::Alone) k.out = false;
    else PairGoes();
}

enum : uint32_t { kManMe = 1, kManBar, kManBack, kManKick, kManBlock, kManInvite, kManCode, kManPass, kManNote, kManFriend = 0x40, kManOther = 0x100 };
constexpr char kWordBlock[] = "Block", kWordInvite[] = "Invite a Friend", kWordInvited[] = "Invited", kWasBlocked[] = "%s was blocked";
struct Man { uint32_t id; bool host; char name[kNameRoom]; };
struct Players {
    SRWLOCK lock = SRWLOCK_INIT;
    Man man[kMen] = {};
    int count = 0;
    bool host = false;
    uint32_t kick = 0;
    char about[sizeof(MscRow::about)] = {};
    int region = 0;
    bool online = false, inviting = false, blocks = false;
    HostRules rules;
    LobbyFriend friends[kLobbyFriends] = {};
    int friends_count = 0;
    uint64_t invite = 0, invited[kLobbyFriends] = {};
    int invites = 0;
    volatile LONG ask = 0;
    bool line = false, told = false;
    BYTE *ours = nullptr, *was = nullptr;
    int opened = 0;
};
inline Players g_players;
template <class F> inline void MenLocked(F&& f) {
    AcquireSRWLockExclusive(&g_players.lock);
    __try {
        f(g_players);
    } __finally {
        ReleaseSRWLockExclusive(&g_players.lock);
    }
}
inline int PlayerRows(int tab, MscRow* out, int most, uint32_t* view) {
    RowsOut r = {out, most, 0};
    if (tab) return 0;
    MenLocked([&](Players& p) {
        const uint32_t ask = static_cast<uint32_t>(p.ask);
        const Man* him = nullptr;
        for (int i = 0; i < p.count; ++i)
            if (ask && p.man[i].id == ask && ask != kManMe) him = &p.man[i];
        if (ask && (!him || !p.host)) InterlockedExchange(&p.ask, 0), him = nullptr;
        if (him) {
            *view = him->id;
            r.Add(kManBar, MscKind::Bar, false, him->name), r.Add(kManBack, MscKind::Line, false, kWordBack), r.Add(kManKick, MscKind::Line, false, kWordKick);
            if (p.online) r.Add(kManBlock, MscKind::Line, false, kWordBlock), r.Panel(kManBlock, "This player leaves and cannot come back until you unblock them on the Online page of the title screen.", 0);
            return;
        }
        if (p.inviting) {
            *view = kManInvite;
            r.Add(kManBar, MscKind::Bar, false, kWordInvite), r.Add(kManBack, MscKind::Line, false, kWordBack);
            for (int i = 0; i < p.friends_count; ++i) {
                bool sent = false;
                for (int k = 0; k < p.invites; ++k) sent = sent || p.invited[k] == p.friends[i].who;
                r.Add(kManFriend + static_cast<uint32_t>(i), MscKind::Line, false, p.friends[i].name, sent ? kWordInvited : p.friends[i].plays ? "Playing" : "Online");
            }
            if (!p.friends_count) r.Add(kManNote, MscKind::Note, true, "No friend is online");
            return;
        }
        for (int i = 0; i < p.count; ++i) r.Add(p.man[i].id, p.man[i].id != kManMe && p.host ? MscKind::Line : MscKind::Note, false, p.man[i].name, p.man[i].host ? kWordIsHost : ""), r.Panel(p.man[i].id, p.about, p.region);
        if (!p.online || !p.host) return;
        if (p.count < kMen) r.Add(kManInvite, MscKind::Line, false, kWordInvite), r.Panel(kManInvite, "Your friend gets a Steam invite and comes straight into your game, without the password.", 0);
        char code[12];
        if (p.rules.kind == kGamePrivate && p.rules.code[0]) _snprintf_s(code, _TRUNCATE, "%.4s %s", p.rules.code, p.rules.code + 4), r.Add(kManCode, MscKind::Note, false, kOnCode, code);
        if (p.rules.password[0]) r.Add(kManPass, MscKind::Note, false, kOnPass, p.rules.password);
    });
    return r.n;
}
inline bool PlayerPressed(int tab, uint32_t id) {
    bool shuts = false;
    if (!tab)
        MenLocked([&](Players& p) {
            if (id == kManBack) InterlockedExchange(&p.ask, 0), p.inviting = false;
            else if (id == kManInvite) p.inviting = true;
            else if (id >= kManFriend && id < kManFriend + static_cast<uint32_t>(p.friends_count)) p.invite = p.friends[id - kManFriend].who;
            else if (id == kManKick || (id == kManBlock && p.online)) p.blocks = id == kManBlock, p.kick = static_cast<uint32_t>(p.ask), InterlockedExchange(&p.ask, 0), shuts = p.kick != 0;
            else if (p.host && id >= kManOther) InterlockedExchange(&p.ask, static_cast<LONG>(id));
        });
    return shuts;
}
inline constexpr MscSource kPlayerSource = {&PlayerRows, &PlayerPressed, 1, {kWordPlayers}, {kIconGame}};

inline const char* PauseWord(BYTE* element, uint32_t calls, int deep = 0) {
    BYTE** const child = element ? Rd<BYTE**>(element, 0x28) : nullptr;
    for (int i = 0; child && i < CountAt(element, 0x20); ++i) {
        const BYTE* const from = child[i] ? Rd<const BYTE*>(child[i], 0x58) : nullptr;
        for (int k = 0; IsA(from, kLineTable) && k < CountAt(from, 0x188); ++k) {
            const BYTE* const press = ListAt(from, 0x188)[k];
            const BYTE* const does = IsA(press, kPressTable) && CountAt(press, 0x38) ? ListAt(press, 0x38)[0] : nullptr;
            const BYTE* const record = IsA(does, kDoesTable) ? Rd<const BYTE*>(does, 0x30) : nullptr;
            const BYTE* const text = record && Rd<BYTE*>(record, 0x30) == g_echo.base + calls ? TextOf(child[i]) : nullptr;
            if (text) return Rd<const char*>(text, 0x128);
        }
        if (const char* const found = child[i] && deep < 6 ? PauseWord(child[i], calls, deep + 1) : nullptr) return found;
    }
    return nullptr;
}
inline void PausePlayers(BYTE*, BYTE* load, bool together) {
    Players& p = g_players;
    BYTE* const text = load ? TextOf(load) : nullptr;
    const char* const says = text ? Rd<const char*>(text, 0x128) : nullptr;
    const bool ours = says && !strcmp(says, kMpLines[0].word);
    const auto put = [&](const BYTE* word) { Call<void>(kPutText, text, &word); };
    p.line = together && says && g_msc.on && !g_msc.dead && g_msc.in_game && !g_kicks.dead;
    if (p.line) {
        if (!p.ours) p.ours = MpText(kMpLines[0].word);
        if (!ours) p.was = MpText(says);
        put(p.ours), Call<void>(kShowElement, load, true);
    } else if (ours && p.was) {
        put(p.was);
    }
    MlnSmallText(load, p.line);
    if (together && !p.told) p.told = true, Event("pause menu: the line to the players %s", p.line ? "is there" : !load ? "is NOT there: the game shows no Load line" : !says ? "is NOT there: the Load line has no word" : "is NOT there: the page is off");
}
inline bool PauseLinePressed(BYTE* menu) {
    Players& p = g_players;
    if (!p.line || (g_pause.dead && !(g_two_pcs && g_pair.open))) return false;
    MscState& s = g_msc;
    BYTE id = 0x13;
    bool opens = false;
    Guarded(&s.dead, "the Multiplayer screen", [&] {
        BYTE* const holder = Rd<BYTE*>(g_echo.base, kMscManager);
        BYTE* const manager = holder ? Rd<BYTE*>(holder, 0) : nullptr;
        const int i = manager ? Call<int>(kMscFindPage, manager + 0x19C0, &id) : -1;
        const BYTE* const state = i < 0 ? nullptr : Rd<BYTE*>(Rd<BYTE*>(manager, 0x19C0), static_cast<size_t>(i) * 0x18);
        opens = state && !Rd<BYTE>(state, 0x2A) && Rd<BYTE>(state, 0x2B) >= 1 && Rd<BYTE>(state, 0x2B) <= 3 && Rd<BYTE*>(menu, 0xB0) && !MscBusy() && !(MscOurs() && !s.seen);
    });
    InterlockedExchange(&p.ask, 0), p.inviting = false, p.invites = 0;
    if (s.on && !s.dead && !g_kicks.dead && s.in_game && opens) MscAsk(s, s.in_game, true, PauseWord(Rd<BYTE*>(menu, 0xB0), kMscPauseOptionsLine), kMscPauseOptions, menu), ++p.opened;
    else Call<void>(kMscNothing, menu);
    return true;
}

inline void PlayersStep(bool world) {
    Kicks& k = g_kicks;
    Guarded(&k.dead, "the list of players", [&] {
        const LONG byes = g_pair.wire.byes;
        const SkyIn line = SkyInNow(world && g_echo.sam_model);
        const PairRole role = g_pair.wire.pair.role;
        const bool two = g_two_pcs && g_pair.open, open = two && line.open && !g_pair.wire.left;
        KickIn in = {};
        in.host = two && role == PairRole::Host && !g_friend_link, in.guest = two && role == PairRole::Join && !g_friend_link, in.open = open, in.title = g_echo.on_title;
        in.world = line.world && g_echo.sam_entity && !(g_echo.s.bits0 & kLeaveBits), in.now = ToMicro(Now()), in.byes = byes;
        if (two) {
            AcquireSRWLockShared(&g_pair.wire.lock);
            memcpy(&in.who, &g_pair.wire.peer.sin_addr, 4);
            ReleaseSRWLockShared(&g_pair.wire.lock);
        }
        const bool there = open && !k.on, named = there && g_names.his[0].state == 2;
        BYTE a[4];
        char at[20];
        memcpy(a, &in.who, 4), _snprintf_s(at, _TRUNCATE, "%d.%d.%d.%d", a[0], a[1], a[2], a[3]);
        const bool steam = two && g_pair.wire.pair.steam;
        const int seat = steam ? g_steam_wire.only : 0;
        if (steam) _snprintf_s(at, _TRUNCATE, "Player %d", seat);
        const uint32_t his = kManOther + static_cast<uint32_t>(kSeat << 20) + static_cast<uint32_t>(g_net.meetings);
        ds2more::ManOf& man = ds2more::g_man[kSeat - 1];
        man.id = there ? his : 0, man.host = in.guest, _snprintf_s(man.name, _TRUNCATE, "%s", named ? g_names.his[0].text : at);
        man.steam = steam && there && seat >= 1 && seat <= ds2more::kPlayers ? static_cast<uint64_t>(ds2more::g_online.id[seat]) : 0;
        uint32_t& wish = ds2more::g_kick_him[kSeat - 1];
        in.asked = wish && wish == his && there, wish = 0;
        if (kSeat == 1) MenLocked([&](Players& p) {
            for (int i = 0; p.kick && i < ds2more::kSeats; ++i)
                if (ds2more::g_man[i].id == p.kick) p.blocks && BlockMan(g_online_file, ds2more::g_man[i].steam, ds2more::g_man[i].name) ? Event("players: that player is blocked from now on") : void(), i ? void(ds2more::g_kick_him[i] = p.kick) : void(in.asked = there);
            p.kick = 0, p.blocks = false;
            p.online = steam && in.host, p.rules = g_online_file.rules;
            if (!g_msc.page) p.inviting = false;
            const uint64_t invite = p.invite;
            p.invite = 0;
            if (invite && p.invites < kLobbyFriends) p.invited[p.invites++] = invite;
            if (g_steam_online) LobbyLocked(g_steam_lobby, [&] {
                g_steam_lobby.looks_friends = p.inviting && p.online;
                for (uint64_t& w : g_steam_lobby.asks_in)
                    if (invite && !w) { w = invite; break; }
                memcpy(p.friends, g_steam_lobby.friends, sizeof(p.friends)), p.friends_count = p.inviting ? g_steam_lobby.friends_count : 0;
            });
            p.count = 0, p.host = in.host;
            const auto add = [&](uint32_t id, bool host, const char* name) {
                Man& m = p.man[p.count++];
                m.id = id, m.host = host, _snprintf_s(m.name, _TRUNCATE, "%s", name);
            };
            if (two && g_names.mine[0].state == 2) add(kManMe, in.host, g_names.mine[0].text);
            for (const ds2more::ManOf& m : ds2more::g_man)
                if (m.id) add(m.id, m.host, m.name);
            const GameAbout game = two ? GameNow(line, in.host, there) : GameAbout{};
            AboutText(p.about, !game.players ? nullptr : in.guest ? (named ? g_names.his[0].text : nullptr) : g_names.mine[0].state == 2 ? g_names.mine[0].text : nullptr, game), p.region = game.region;
        });
        in.name = named ? g_names.his[0].text : nullptr;
        Guarded(&g_bad_line.dead, "a bad connection", [&] {
            BadLineStep(g_bad_line, open, in.now);
            InterlockedExchange(&ds2more::g_line_is[kSeat - 1].open, open);
            in.my_router = ds2more::g_router_says < 0;
            if (!in.host || !open) return;
            int others = 0, bad = 0;
            LineOfOthers(&others, &bad);
            const Whose whose = WhoseLine(g_bad_line.now, others, bad, ds2more::g_router_says, k.his_router ? -1 : 0);
            if (whose == Whose::Mine && !ds2more::g_host_is_bad) {
                InterlockedExchange(&ds2more::g_host_is_bad, 1);
                Event("line: MY connection stays bad (%d of %d seconds, other lines %d, bad as well %d, my router %ld): the session ends for everybody", g_bad_line.now, kBadWindow, others, bad, ds2more::g_router_says);
            }
            if (k.on || !(ds2more::g_host_is_bad || whose == Whose::His)) return;
            in.asked = true, in.why = ds2more::g_host_is_bad ? kSayMine : kSayYours, ++g_bad_line.ended;
            if (in.why == kSayYours) Event("line: HIS connection stays bad (%d of %d seconds, other lines %d, bad as well %d, his router %s): he is taken out", g_bad_line.now, kBadWindow, others, bad, k.his_router ? "bad" : "not known");
            g_bad_line.bits = 0, g_bad_line.now = 0;
        });
        const KickDo what = KickStep(k, in);
        if (what == KickDo::Go) {
            Event("players: the host has taken this PC out of the game (%s); it calls him no more", k.why == kSayYours ? "my connection is unstable" : k.why == kSayMine ? "his connection is unstable" : "Kick");
            PairGoes(), k.out = true, g_lan.wants = PairRole::Alone, g_lan.picked = false, g_lan.nobody = true, InterlockedExchange(&g_msc.say, 1);
        } else if (what == KickDo::End) {
            Event("players: the kicked PC did not go by itself, the line is ended here");
            AcquireSRWLockExclusive(&g_pair.wire.lock);
            if (g_net.play) LeaveLine(g_net.play, in.now);
            ReleaseSRWLockExclusive(&g_pair.wire.lock);
        }
    });
    if (k.dead) PageGone(&kPlayerSource);
}
inline void LogPlayers() {
    const Kicks& k = g_kicks;
    if (g_log_now && g_two_pcs) g_log_now("players: %s; the line in the pause menu %s, page opened %d times | kicked %d (ended here %d), I was kicked %d times, refused %ld", k.dead ? "OFF AFTER A FAULT" : "on",
                                          g_players.told ? g_players.line ? "there" : "not there" : "not asked for yet", g_players.opened, k.kicked, k.forced, k.was_kicked, k.refused);
    if (g_log_now && g_two_pcs) g_log_now("players: this line was bad for %d of the last %d seconds that counted (most %d)%s | my router %ld", g_bad_line.now, kBadWindow, g_bad_line.most, g_bad_line.dead ? ", OFF AFTER A FAULT" : "", ds2more::g_router_says);
}
inline void OpenLanPage() {
    if (g_msc.on) MscFrom(&kLanSource, &kPlayerSource);
}

}
