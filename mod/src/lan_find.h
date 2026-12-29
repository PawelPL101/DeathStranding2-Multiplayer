#pragma once

namespace ds2coop {

constexpr int kLanGames = 8, kLanNets = 16;
constexpr int64_t kAskEvery = kSecond, kGameForgot = 4 * kSecond;

struct LanGame {
    uint32_t address;
    uint16_t port;
    uint64_t mark;
    int fit;
    int64_t heard;
    uint32_t id;
    char name[64];
    GameAbout about = {};
    int64_t asked = 0;
};
struct LanFind {
    PairSockets f = {};
    SOCKET s = INVALID_SOCKET;
    uint64_t game = 0, mod = 0, mark = 0;
    sockaddr_in to[kLanNets] = {};
    int nets = 0, count = 0;
    LanGame games[kLanGames] = {};
    int64_t asked = 0;
    LONG refused = 0, no_room = 0, unsent = 0;
    uint32_t ids = 0;
    bool home_only = true;
    const char* error = nullptr;
};
struct LanPick {
    bool made = false;
    Pair pair;
    bool button = false;
    PairRole wants = PairRole::Alone;
    bool ours = false;
    bool played = false;
    bool asked = false;
    bool picked = false;
    bool nobody = false;
    LanGame pick = {};
    bool home_only = true;
    LanFind find;
    int64_t again = 0;
    int mode = 0;
    bool online = false;
    bool online_page = false;
    bool online_world = false;
    volatile LONG say = 0;
};
inline LanPick g_lan;

inline uint32_t EverybodyOn(uint32_t address, uint32_t mask) { return !mask || mask == 0xFFFFFFFF || !HomeAddress(address) ? 0 : address | ~mask; }
inline void CloseFind(LanFind* l) {
    if (l->s != INVALID_SOCKET && l->f.close) l->f.close(l->s);
    l->s = INVALID_SOCKET, l->count = l->nets = 0;
}
inline void FindNets(LanFind* l) {
    struct Net { u_long flags; BYTE address[24], everybody[24], mask[24]; };
    static_assert(sizeof(Net) == 76);
    Net nets[64];
    DWORD got = 0;
    l->nets = 0;
    if (l->f.control && !l->f.control(l->s, 0x4004747F, nullptr, 0, nets, sizeof(nets), &got, nullptr, nullptr))
        for (DWORD i = 0; i < got / sizeof(Net) && l->nets < kLanNets; ++i) {
            if ((nets[i].flags & 7) != 3) continue;
            const uint32_t all = EverybodyOn(Rd<uint32_t>(nets[i].address, 4), Rd<uint32_t>(nets[i].mask, 4));
            sockaddr_in& to = l->to[l->nets];
            if (all) to = {}, to.sin_family = AF_INET, to.sin_port = NetOrder(kHomePort), memcpy(&to.sin_addr, &all, 4), ++l->nets;
        }
}
inline bool OpenFind(LanFind* l, uint64_t game, uint64_t mod, uint32_t local = 0) {
    CloseFind(l);
    l->game = game, l->mod = mod, l->asked = 0, l->refused = l->no_room = l->unsent = 0;
    if (!AnyNumbers(&l->mark, sizeof(l->mark))) return l->error = "no random numbers", false;
    l->mark |= 1;
    if ((l->error = LoadSockets(&l->f)) != nullptr) return false;
    l->s = l->f.make(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (l->s == INVALID_SOCKET) return l->error = "no socket", false;
    const int yes = 1;
    u_long go_on = 1;
    sockaddr_in at = {};
    at.sin_family = AF_INET;
    memcpy(&at.sin_addr, &local, 4);
    if (l->f.option(l->s, SOL_SOCKET, SO_BROADCAST, reinterpret_cast<const char*>(&yes), sizeof(yes)) || l->f.bind_to(l->s, reinterpret_cast<sockaddr*>(&at), sizeof(at)) ||
        l->f.mode(l->s, static_cast<long>(FIONBIO), &go_on))
        return l->error = "the socket cannot be set up", CloseFind(l), false;
    FindNets(l);
    return true;
}
inline void TakeGame(LanFind* l, const BYTE* packet, int n, const sockaddr_in& from, int64_t now) {
    uint32_t address;
    memcpy(&address, &from.sin_addr, 4);
    const bool home = HomeAddress(address) || (!l->home_only && static_cast<BYTE>(address) == 127);
    if (from.sin_family != AF_INET || !home || !GoodFindPacket(packet, n, kIHost) || Rd<uint64_t>(packet, 37) != l->mark) return void(++l->refused);
    const uint16_t port = NetOrder(from.sin_port);
    const uint64_t mark = Rd<uint64_t>(packet, 29);
    int i = 0;
    while (i < l->count && !(l->games[i].address == address && l->games[i].port == port) && l->games[i].mark != mark) ++i;
    if (i == kLanGames) return void(++l->no_room);
    if (i < l->count && l->games[i].mark == mark && l->games[i].address != address) return;
    LanGame one = {address, port, mark, Rd<uint64_t>(packet, 13) != l->game ? 2 : Rd<uint64_t>(packet, 21) != l->mod ? 3 : 1, now, 0, {}};
    if (i == l->count) ++l->count, one.id = ++l->ids;
    else one.id = l->games[i].id, l->games[i].mark == mark ? void((memcpy(one.name, l->games[i].name, sizeof(one.name)), one.about = l->games[i].about, one.asked = l->games[i].asked)) : void();
    l->games[i] = one;
}
inline bool LanTakesName(LanFind* l, const BYTE* packet, int n, const sockaddr_in& from);
inline void FindStep(LanFind* l, int64_t now) {
    if (l->s == INVALID_SOCKET) return;
    if (!l->asked || now - l->asked >= kAskEvery) {
        BYTE p[kHelloBytes];
        FindPacket(p, kWhoHosts, l->game, l->mod, l->mark, 0);
        l->asked = now;
        for (int i = 0; i < l->nets; ++i)
            if (l->f.out(l->s, reinterpret_cast<const char*>(p), sizeof(p), 0, reinterpret_cast<const sockaddr*>(&l->to[i]), sizeof(l->to[i])) != sizeof(p)) ++l->unsent;
    }
    BYTE packet[kPacketMost + 1];
    for (int left = 64; left > 0; --left) {
        sockaddr_in from = {};
        int size = sizeof(from);
        const int n = l->f.in(l->s, reinterpret_cast<char*>(packet), sizeof(packet), 0, reinterpret_cast<sockaddr*>(&from), &size);
        if (n < 0 && (l->f.error() == WSAECONNRESET || l->f.error() == WSAEMSGSIZE)) continue;
        if (n < 0) break;
        if (!LanTakesName(l, packet, n, from)) TakeGame(l, packet, n, from, now);
    }
    int kept = 0;
    for (int i = 0; i < l->count; ++i)
        if (now - l->games[i].heard <= kGameForgot) l->games[kept++] = l->games[i];
    l->count = kept;
}
inline void HostLan() { g_lan.pair = Pair{}, g_lan.pair.role = PairRole::Host, g_lan.pair.home_only = g_lan.home_only, g_lan.made = true; }
inline bool JoinLan(const LanGame& game) {
    if (game.fit != 1) return false;
    g_lan.pair = Pair{}, g_lan.pair.role = PairRole::Join, g_lan.pair.partner = game.address, g_lan.pair.his_port = game.port, g_lan.pair.home_only = g_lan.home_only, g_lan.made = true;
    return true;
}

}
