#pragma once

namespace ds2coop {

constexpr char kWordOpenGames[] = "Open Games";
constexpr char kWordLooking[] = "Looking for games...";
constexpr char kWordOtherGame[] = "Other game version";
constexpr char kWordOtherMod[] = "Other mod version";
constexpr char kWordPlayers[] = "Players";
constexpr char kWordKick[] = "Kick";
constexpr char kWordLan[] = "LAN", kWordOnline[] = "Online", kWordHost[] = "Host Game", kWordIsHost[] = "Host", kWordBack[] = "Back";
constexpr char kWordYourGame[] = "Your Game";
constexpr char kAboutHost[] = "Open your game to the other PCs in your home.\n\nPick a save, and they find your game here under Open Games.";
constexpr char kAboutLeave[] = "Stop hosting, or leave the game you picked.";
constexpr char kAboutLooking[] = "Games that are open on your home network show up here by themselves.";

enum : uint32_t { kRowHost = 1, kRowLeave, kRowBack, kRowBar, kRowLooking, kRowTop, kRowGames = 0x100, kRowSaves = 0x40 };
enum class Wish { None, Host, Join, Nobody };
struct LanPage {
    LanFind find;
    int64_t again = 0;
    bool looks = false;
    int most = 0, joins = 0, hosts = 0, nobody = 0;
    volatile LONG dead = 0;
    SRWLOCK lock = SRWLOCK_INIT;
    LanGame seen[kLanGames] = {};
    int count = 0;
    PairRole chosen = PairRole::Alone;
    Wish wish = Wish::None;
    LanGame pick = {};
    Wish asks = Wish::None;
    SavePick save[kPicksMost] = {}, with = {};
    int saves = 0;
    bool online = false;
    Wish on_page = Wish::None;
};
inline LanPage g_lan_page;
template <class F> inline void LanLocked(F&& f) {
    AcquireSRWLockExclusive(&g_lan_page.lock);
    __try {
        f(g_lan_page);
    } __finally {
        ReleaseSRWLockExclusive(&g_lan_page.lock);
    }
}

inline volatile LONG g_online_page_dead = 0;
struct RowsOut {
    MscRow* out;
    int most, n;
    void Add(uint32_t id, MscKind kind, bool grey, const char* title, const char* value = "") {
        if (n >= most) return;
        MscRow& r = out[n++];
        r = {}, r.id = id, r.kind = kind, r.grey = grey;
        _snprintf_s(r.title, _TRUNCATE, "%s", title), _snprintf_s(r.value, _TRUNCATE, "%s", value);
    }
    void Panel(uint32_t id, const char* about, int region) {
        if (!n || out[n - 1].id != id) return;
        _snprintf_s(out[n - 1].about, _TRUNCATE, "%s", about), out[n - 1].region = region;
    }
};
inline void OnlineRows(RowsOut& r, uint32_t* view);
inline Wish OnlinePressed(uint32_t id);
inline bool OnlineBack();
inline void OnlinePageStep(bool open, const SavePick* saves, int found);
inline void LogOnlinePage();
inline bool AskSave(LanPage& p, Wish w, bool online) {
    p.with = {}, p.online = online;
    if (p.saves && SavePageMay()) return p.on_page = w, true;
    if (p.saves) return p.asks = w, false;
    return p.wish = w, true;
}
inline int LanRows(int tab, MscRow* out, int most, uint32_t* view) {
    RowsOut r = {out, most, 0};
    if (tab > 1) return 0;
    bool ours = tab == 1;
    if (ours) LanLocked([&](const LanPage& p) { ours = p.asks == Wish::None || !p.online; });
    if (ours) return OnlineRows(r, view), r.n;
    LanLocked([&](const LanPage& p) {
        if (view) *view = static_cast<uint32_t>(p.asks);
        if (p.asks != Wish::None && p.online == (tab == 1)) {
            r.Add(kRowBar, MscKind::Bar, false, p.asks == Wish::Host ? kWordHostSave : kWordPickSave);
            for (int i = 0; i < p.saves; ++i) {
                char title[64], when[48];
                SaveWords(p.save[i], title, sizeof(title), when, sizeof(when)), r.Add(kRowSaves + static_cast<uint32_t>(i), MscKind::Line, false, title, when);
                r.Panel(kRowSaves + static_cast<uint32_t>(i), p.save[i].about, 0);
            }
            return r.Add(kRowBack, MscKind::Line, false, kWordBack);
        }
        r.Add(kRowTop, MscKind::Bar, false, kWordYourGame);
        if (p.chosen == PairRole::Alone) r.Add(kRowHost, MscKind::Line, false, kWordHost), r.Panel(kRowHost, kAboutHost, 0);
        else r.Add(kRowLeave, MscKind::Line, false, kDisconnect), r.Panel(kRowLeave, kAboutLeave, 0);
        r.Add(kRowBar, MscKind::Bar, false, kWordOpenGames);
        for (int i = 0; i < p.count; ++i) {
            const LanGame& g = p.seen[i];
            BYTE a[4];
            char at[32], play[16] = {};
            if (g.about.players) _snprintf_s(play, _TRUNCATE, "%d / %d", g.about.players, g.about.most);
            memcpy(a, &g.address, 4), _snprintf_s(at, _TRUNCATE, "%d.%d.%d.%d:%d", a[0], a[1], a[2], a[3], g.port);
            const char* const beside = g.fit == 2 ? kWordOtherGame : g.fit == 3 ? kWordOtherMod : !g.name[0] ? "" : play[0] ? play : at;
            r.Add(g.id + kRowGames, MscKind::Line, g.fit != 1, g.fit == 1 && g.name[0] ? g.name : at, beside);
            char about[sizeof(MscRow::about)];
            if (g.fit == 1 && g.name[0]) AboutText(about, g.name, g.about), r.Panel(g.id + kRowGames, about, g.about.region);
        }
        if (!p.count) r.Add(kRowLooking, MscKind::Note, true, kWordLooking), r.Panel(kRowLooking, kAboutLooking, 0);
    });
    return r.n;
}
inline bool LanPressed(int tab, uint32_t id) {
    bool done = false, was_asking = false;
    LanLocked([&](LanPage& p) {
        was_asking = p.asks != Wish::None && p.online == (tab == 1);
        if (!was_asking) return;
        const Wish asked = p.asks;
        if (id == kRowBack) p.asks = Wish::None;
        for (int i = 0; i < p.saves; ++i)
            if (id == kRowSaves + static_cast<uint32_t>(i)) p.with = p.save[i], p.wish = asked, p.asks = Wish::None, done = true;
    });
    if (was_asking) return done;
    if (tab == 1) {
        const Wish save = OnlinePressed(id);
        if (save != Wish::None) LanLocked([&](LanPage& p) { done = AskSave(p, save, true); });
        return done;
    }
    if (id == kRowBack) return true;
    LanLocked([&](LanPage& p) {
        const auto ask = [&](Wish w) { done = AskSave(p, w, false); };
        if (id == kRowLeave) p.with = {}, p.online = false, p.wish = Wish::Nobody, done = true;
        if (id == kRowHost) return ask(Wish::Host);
        for (int i = 0; i < p.count && !done; ++i)
            if (p.seen[i].id + kRowGames == id && p.seen[i].fit == 1) return p.pick = p.seen[i], ask(Wish::Join);
    });
    return done;
}
inline bool LanBack() {
    bool was = false;
    LanLocked([&](LanPage& p) { was = p.asks != Wish::None, p.asks = Wish::None; });
    return was || (Rd<BYTE>(g_msc.control, 0x38) == 1 && OnlineBack());
}
inline constexpr MscSource kLanSource = {&LanRows, &LanPressed, 2, {kWordLan, kWordOnline}, {kIconDisplay, kIconOnline}, &LanBack};

inline void LanSearch(LanPage& p, bool look, int64_t now) {
    if (!look) {
        if (p.looks) Event("multiplayer: the search for games ends: %d of them at the most, asked for names %s, refused packets %ld, no room %ld, not sent %ld", p.most, g_lan_names.asks ? "yes" : "no", p.find.refused, p.find.no_room, p.find.unsent);
        if (p.looks) CloseFind(&p.find), LanLocked([](LanPage& s) { s.count = 0; });
        return void((p.looks = false, p.again = 0));
    }
    if (!p.looks) p.looks = true, p.most = 0, p.again = 0, g_lan_names.asks = 0;
    if (p.find.s == INVALID_SOCKET) {
        if (now < p.again) return;
        p.again = now + 5 * kSecond;
        if (!OpenFind(&p.find, g_echo.size, kModBuild)) return Event("multiplayer: no search for games: %s. Tried again in 5 s", p.find.error ? p.find.error : "?");
        Event("multiplayer: looking for games at home (%d network(s))", p.find.nets);
    }
    FindStep(&p.find, now), LanAsksNames(&p.find, now);
}
inline void LanShows(LanPage& p) {
    const uint64_t own = g_pair.open && g_pair.wire.pair.role == PairRole::Host && g_net.play ? g_net.play->me.mark : 0;
    LanLocked([&](LanPage& s) {
        s.count = 0, s.chosen = g_lan.online ? PairRole::Alone : g_lan.wants;
        for (int i = 0; i < p.find.count; ++i)
            if (!own || p.find.games[i].mark != own) s.seen[s.count++] = p.find.games[i];
        p.most = s.count > p.most ? s.count : p.most;
    });
}
inline bool LanComesToMe(const LanGame& game) {
    PairWire& w = g_pair.wire;
    if (!g_two_pcs || !g_pair.open || w.pair.role != PairRole::Host) return false;
    AcquireSRWLockShared(&w.lock);
    const bool comes = w.peer.sin_family && !memcmp(&w.peer.sin_addr, &game.address, 4) && w.line && w.line->state != LineState::Closed;
    ReleaseSRWLockShared(&w.lock);
    return comes;
}
inline void PageGone(const MscSource* source) {
    if (g_msc.ours && g_msc.now == source) MscGiveBack(g_msc, "an error in what stands in it");
}
inline void KickedStaysOut();
inline void LanPageStep() {
    LanPage& p = g_lan_page;
    const MscState& m = g_msc;
    static volatile LONG out_dead = 0;
    Guarded(&out_dead, "a kicked player stays out", [] { KickedStaysOut(); });
    Guarded(&g_save_picks.dead, "loading the save he picked", [] { SavePickStep(); });
    Guarded(&p.dead, "the search for games", [&] {
        LanNameStep(Clock());
        LanSearch(p, m.page && m.ours && m.now == &kLanSource, ToMicro(Now()));
        SavePageStep();
        Wish wish = Wish::None;
        LanGame pick = {};
        SavePick with = {}, saves[kPicksMost];
        const bool open = m.page && m.ours && m.now == &kLanSource;
        static bool online = false;
        bool loads = false;
        const int found = open ? LookAtSaves(saves, kPicksMost) : 0;
        LanLocked([&](LanPage& s) {
            if (s.on_page != Wish::None) SavePageAsk(s.on_page == Wish::Host), g_lan_online_saves = s.online, s.on_page = Wish::None;
            if (InterlockedExchange(&g_save_page.picked, 0)) s.wish = g_save_page.hosts ? Wish::Host : Wish::Join, s.with = {g_save_page.sort, g_save_page.number, 0, {}}, loads = true;
            online = s.online, wish = s.wish, pick = s.pick, with = s.with, s.wish = Wish::None;
            if (!open) s.asks = Wish::None;
            else if (s.asks == Wish::None) memcpy(s.save, saves, sizeof(saves[0]) * static_cast<size_t>(found)), s.saves = found;
        });
        Guarded(&g_online_page_dead, "the tab Online", [&] { OnlinePageStep(open, saves, found); });
        if (!online && wish == Wish::Join && LanComesToMe(pick)) wish = Wish::None, Event("multiplayer: the game he pressed is of the PC that is already joining this one: this PC stays the host");
        if (wish != Wish::None) {
            if (online) {
                if (wish == Wish::Host && !HostOnline()) Event("multiplayer: Steam went away: nothing is opened");
                g_lan.picked = false;
            } else {
                g_lan.online_page = false, OnlineSide();
                g_lan.wants = wish == Wish::Host ? PairRole::Host : wish == Wish::Join ? PairRole::Join : PairRole::Alone;
                g_lan.picked = wish == Wish::Join, g_lan.pick = pick;
            }
            g_lan.nobody = wish == Wish::Nobody;
            ++(wish == Wish::Host ? p.hosts : wish == Wish::Join ? p.joins : p.nobody);
            Event("multiplayer: chosen on the screen: %s", wish == Wish::Host ? "Host" : wish == Wish::Join ? "Join, one game of the list" : "nobody");
            if (loads && !with.sort) Event("multiplayer: %s with the newest save, which is there already", wish == Wish::Host ? "hosts" : "joins");
            if (with.sort) Event("multiplayer: %s with a save: sort %d, number %d: %s", wish == Wish::Host ? "hosts" : "joins", with.sort, with.number, loads || LoadPicked(with) ? "loading" : "no menu to load it with");
            InterlockedExchange(&g_msc.say, 1);
        }
        LanShows(p);
    });
    if (p.dead && m.source == &kLanSource) MscFrom(nullptr, m.in_game), PageGone(&kLanSource);
}
inline void LogLanPage() {
    const MscState& m = g_msc;
    LogPictures(), LogOnlinePage();
    if (!g_log_now || (!m.source && !g_lan_page.dead)) return;
    g_log_now("multiplayer screen: %s | chosen there: Host %d, Join %d, nobody %d | my name told %ld times, names refused %ld", !m.on ? "OFF (the old lines)" : m.dead || g_lan_page.dead ? "OFF AFTER A FAULT (the old lines)" : "on",
              g_lan_page.hosts, g_lan_page.joins, g_lan_page.nobody, g_lan_names.told, g_lan_names.refused);
}

}
