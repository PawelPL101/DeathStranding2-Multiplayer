#pragma once

namespace ds2coop {

constexpr int kNameBytes = kHelloBytes + kNameRoom + static_cast<int>(sizeof(GameAbout));
constexpr int64_t kAboutAgain = 3 * kSecond;
struct LanNames {
    char mine[kNameRoom] = {};
    GameAbout about = {};
    LONG64 asked = 0;
    int64_t answered = 0, asks = 0;
    volatile LONG told = 0, refused = 0;
};
inline LanNames g_lan_names;

inline void NamePacket(BYTE* p, BYTE kind, uint64_t game, uint64_t mod, uint64_t mark, uint64_t to, const char* name, const GameAbout* about = nullptr) {
    FindPacket(p, kind, game, mod, mark, to);
    memset(p + kHelloBytes, 0, kNameBytes - kHelloBytes);
    if (name) memcpy(p + kHelloBytes, name, kNameRoom);
    if (about) memcpy(p + kHelloBytes + kNameRoom, about, sizeof(*about));
    const uint64_t check = CheckOf(p, kNameBytes, kLineMagic, 0);
    memcpy(p + 1, &check, 8);
}
inline bool GoodNamePacket(const BYTE* packet, int bytes, BYTE kind, uint64_t game, uint64_t mod) {
    BYTE p[kNameBytes];
    if (bytes != kNameBytes || packet[0] != kind) return false;
    memcpy(p, packet, kNameBytes);
    const uint64_t check = Rd<uint64_t>(p, 1);
    return check == CheckOf(p, bytes, kLineMagic, 0) && Rd<uint32_t>(p, 9) == kLineMagic && Rd<uint64_t>(p, 13) == game && Rd<uint64_t>(p, 21) == mod && Rd<uint64_t>(p, 29);
}
inline void PairTellsName(PairWire* w, const BYTE* packet, int n, const sockaddr_in& from, int64_t now) {
    LanNames& s = g_lan_names;
    const Line& l = *w->line;
    if (w->pair.role != PairRole::Host || w->pair.partner || (l.state == LineState::Open && !SeatFree()) || !GoodNamePacket(packet, n, kWhoseGame, l.me.game, l.me.mod) || Rd<uint64_t>(packet, 37) != l.me.mark) return void(++w->strangers);
    if (!s.mine[0] || (s.answered && now - s.answered < kAnswerEvery)) return;
    GameAbout about = s.about;
    if (now - w->last_step > 3 * kSecond / 4) about.region = 0;
    BYTE p[kNameBytes];
    NamePacket(p, kMyName, l.me.game, l.me.mod, l.me.mark, Rd<uint64_t>(packet, 29), s.mine, &about);
    s.answered = now, InterlockedIncrement(&s.told);
    w->f.out(w->s, reinterpret_cast<const char*>(p), sizeof(p), 0, reinterpret_cast<const sockaddr*>(&from), sizeof(from));
}
inline void LanAboutStep(LanNames& s) {
    if (!g_two_pcs || !g_pair.open || g_pair.wire.pair.role != PairRole::Host) return;
    AcquireSRWLockExclusive(&g_pair.wire.lock);
    s.about = {RegionOf(g_pair.word), PlayersNow(g_pair.wire.line && g_pair.wire.line->state == LineState::Open), kPlayersMost};
    ReleaseSRWLockExclusive(&g_pair.wire.lock);
}
inline void LanNameStep(LONG64 now) {
    LanNames& s = g_lan_names;
    LanAboutStep(s);
    if (!g_two_pcs || !g_pair.open || g_pair.wire.pair.role != PairRole::Host || s.mine[0] || (s.asked && now - s.asked < g_echo.freq)) return;
    s.asked = now;
    char name[kNameRoom];
    if (!CleanName(name, g_names.steam ? g_names.steam() : SteamName())) return;
    AcquireSRWLockExclusive(&g_pair.wire.lock);
    memcpy(s.mine, name, sizeof(name));
    ReleaseSRWLockExclusive(&g_pair.wire.lock);
}
inline void LanAsksNames(LanFind* l, int64_t now) {
    LanNames& s = g_lan_names;
    if (l->s == INVALID_SOCKET || (s.asks && now - s.asks < kAskEvery)) return;
    for (int i = 0; i < l->count; ++i) {
        LanGame& g = l->games[i];
        if (g.fit != 1 || (g.name[0] && now - g.asked < kAboutAgain)) continue;
        BYTE p[kNameBytes];
        NamePacket(p, kWhoseGame, l->game, l->mod, l->mark, g.mark, nullptr);
        sockaddr_in to = {};
        to.sin_family = AF_INET, to.sin_port = NetOrder(g.port), memcpy(&to.sin_addr, &g.address, 4);
        s.asks = g.asked = now;
        if (l->f.out(l->s, reinterpret_cast<const char*>(p), sizeof(p), 0, reinterpret_cast<const sockaddr*>(&to), sizeof(to)) != sizeof(p)) ++l->unsent;
    }
}
inline bool LanTakesName(LanFind* l, const BYTE* packet, int n, const sockaddr_in& from) {
    if (n != kNameBytes || packet[0] != kMyName) return false;
    char name[kNameRoom];
    GameAbout about = {};
    memcpy(name, packet + kHelloBytes, sizeof(name));
    static_assert(sizeof(LanGame::name) == kNameRoom, "a name fits");
    if (GoodNamePacket(packet, n, kMyName, l->game, l->mod) && Rd<uint64_t>(packet, 37) == l->mark && GoodName(name) && TakeAbout(packet + kHelloBytes + kNameRoom, &about))
        for (int i = 0; i < l->count; ++i) {
            LanGame& g = l->games[i];
            if (g.mark == Rd<uint64_t>(packet, 29) && !memcmp(&g.address, &from.sin_addr, 4) && g.port == NetOrder(from.sin_port)) return memcpy(g.name, name, sizeof(name)), g.about = about, true;
        }
    return InterlockedIncrement(&g_lan_names.refused), true;
}

}
