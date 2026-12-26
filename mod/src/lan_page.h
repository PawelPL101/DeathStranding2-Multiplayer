#pragma once

namespace ds2coop {

constexpr char kWordOpenGames[] = "Open Games";
constexpr char kWordLooking[] = "Looking for games...";
constexpr char kWordOtherGame[] = "Other game version";
constexpr char kWordOtherMod[] = "Other mod version";
constexpr char kWordPlayers[] = "Players";
constexpr char kWordKick[] = "Kick";
constexpr char kWordLan[] = "LAN", kWordOnline[] = "Online", kWordHost[] = "Host", kWordBack[] = "Back";

enum : uint32_t { kRowHost = 1, kRowLeave, kRowBack, kRowBar, kRowLooking, kRowOnline, kRowGames = 0x100 };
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
inline int LanRows(int tab, MscRow* out, int most, uint32_t*) {
    RowsOut r = {out, most, 0};
    if (tab == 1) return r.Add(kRowOnline, MscKind::Note, true, kWordOnline), r.n;
    if (tab) return 0;
    LanLocked([&](const LanPage& p) {
        if (p.chosen == PairRole::Alone) r.Add(kRowHost, MscKind::Line, false, kWordHost);
        else r.Add(kRowLeave, MscKind::Line, false, kDisconnect);
        r.Add(kRowBack, MscKind::Line, false, kWordBack), r.Add(kRowBar, MscKind::Bar, false, kWordOpenGames);
        for (int i = 0; i < p.count; ++i) {
            const LanGame& g = p.seen[i];
            BYTE a[4];
            char at[32];
            memcpy(a, &g.address, 4), _snprintf_s(at, _TRUNCATE, "%d.%d.%d.%d:%d", a[0], a[1], a[2], a[3], g.port);
            const char* const beside = g.fit == 2 ? kWordOtherGame : g.fit == 3 ? kWordOtherMod : g.name[0] ? at : "";
            r.Add(g.id + kRowGames, MscKind::Line, g.fit != 1, g.fit == 1 && g.name[0] ? g.name : at, beside);
            char about[sizeof(MscRow::about)];
            if (g.fit == 1 && g.name[0]) AboutText(about, g.name, g.about), r.Panel(g.id + kRowGames, about, g.about.region);
        }
        if (!p.count) r.Add(kRowLooking, MscKind::Note, true, kWordLooking);
    });
    return r.n;
}
inline bool LanPressed(int tab, uint32_t id) {
    if (tab) return false;
    if (id == kRowBack) return true;
    bool done = false;
    LanLocked([&](LanPage& p) {
        if (id == kRowHost || id == kRowLeave) p.wish = id == kRowHost ? Wish::Host : Wish::Nobody, done = true;
        for (int i = 0; i < p.count && !done; ++i)
            if (p.seen[i].id + kRowGames == id && p.seen[i].fit == 1) p.pick = p.seen[i], p.wish = Wish::Join, done = true;
    });
    return done;
}
inline constexpr MscSource kLanSource = {&LanRows, &LanPressed, 2, {kWordLan, kWordOnline}, {kIconDisplay, kIconOnline}};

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
        s.count = 0, s.chosen = g_lan.wants;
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
    Guarded(&p.dead, "the search for games", [&] {
        LanNameStep(Clock());
        LanSearch(p, m.page && m.ours && m.now == &kLanSource, ToMicro(Now()));
        Wish wish = Wish::None;
        LanGame pick = {};
        LanLocked([&](LanPage& s) { wish = s.wish, pick = s.pick, s.wish = Wish::None; });
        if (wish == Wish::Join && LanComesToMe(pick)) wish = Wish::None, Event("multiplayer: the game he pressed is of the PC that is already joining this one: this PC stays the host");
        if (wish != Wish::None) {
            g_lan.online_page = false, OnlineSide();
            g_lan.wants = wish == Wish::Host ? PairRole::Host : wish == Wish::Join ? PairRole::Join : PairRole::Alone;
            g_lan.picked = wish == Wish::Join, g_lan.pick = pick;
            g_lan.nobody = wish == Wish::Nobody;
            ++(wish == Wish::Host ? p.hosts : wish == Wish::Join ? p.joins : p.nobody);
            Event("multiplayer: chosen on the screen: %s", wish == Wish::Host ? "Host" : wish == Wish::Join ? "Join, one game of the list" : "nobody");
            InterlockedExchange(&g_msc.say, 1);
        }
        LanShows(p);
    });
    if (p.dead && m.source == &kLanSource) MscFrom(nullptr, m.in_game), PageGone(&kLanSource);
}
inline void LogLanPage() {
    const MscState& m = g_msc;
    LogPictures();
    if (!g_log_now || (!m.source && !g_lan_page.dead)) return;
    g_log_now("multiplayer screen: %s | chosen there: Host %d, Join %d, nobody %d | my name told %ld times, names refused %ld", !m.on ? "OFF (the old lines)" : m.dead || g_lan_page.dead ? "OFF AFTER A FAULT (the old lines)" : "on",
              g_lan_page.hosts, g_lan_page.joins, g_lan_page.nobody, g_lan_names.told, g_lan_names.refused);
}

}
