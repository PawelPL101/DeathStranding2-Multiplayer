#pragma once
#ifdef DS2COOP_HIDDEN
#include "bad_on_purpose.h"
#endif

namespace ds2coop {

#ifdef DS2COOP_TEST_PROGRAM
struct PairSockets;
uint16_t TestPort();
void OnlyHere(PairSockets*);
inline const uint16_t kHomePort = TestPort();
#else
constexpr uint16_t kHomePort = 41777;
#endif
constexpr int64_t kCallerForgot = 3 * kSecond;
constexpr int kPairFileMost = 2048;

struct SteamWire;
enum class PairRole { Alone, Host, Join };
enum class PairFile { None, Good, Empty, NotText, TooLong, NotUnderstood, NotHome, NoRead, WrongName, Alone, Menu };
struct Pair {
    PairRole role = PairRole::Alone;
    uint32_t partner = 0;
    uint16_t port = kHomePort;
    uint16_t his_port = kHomePort;
    uint32_t local = 0;
    bool home_only = true;
    SteamWire* steam = nullptr;
};

inline bool HomeAddress(uint32_t address) {
    BYTE b[4];
    memcpy(b, &address, 4);
    return b[0] == 10 || (b[0] == 172 && b[1] >= 16 && b[1] <= 31) || (b[0] == 192 && b[1] == 168) || (b[0] == 169 && b[1] == 254);
}
inline bool ReadAddress(const char* p, const char* end, uint32_t* out) {
    BYTE b[4];
    for (int i = 0; i < 4; ++i) {
        int value = 0, digits = 0;
        for (; p < end && *p >= '0' && *p <= '9' && digits < 4; ++p, ++digits) value = value * 10 + (*p - '0');
        if (!digits || digits > 3 || value > 255) return false;
        b[i] = static_cast<BYTE>(value);
        if (i < 3 && (p >= end || *p++ != '.')) return false;
    }
    if (p != end) return false;
    memcpy(out, b, 4);
    return true;
}
inline PairFile ReadPair(const char* text, size_t n, Pair* out) {
    if (n > kPairFileMost) return PairFile::TooLong;
    if (n >= 3 && !memcmp(text, "\xEF\xBB\xBF", 3)) text += 3, n -= 3;
    for (size_t i = 0; i < n; ++i) {
        const BYTE c = static_cast<BYTE>(text[i]);
        if ((c < 0x20 && c != '\t' && c != '\r' && c != '\n') || c >= 0x7F) return PairFile::NotText;
    }
    auto blank = [](char c) { return c == ' ' || c == '\t' || c == '\r'; };
    Pair found;
    bool any = false;
    bool menu = false;
    bool lone = false;
    for (const char *line = text, *const end = text + n; line < end;) {
        const char* stop = line;
        while (stop < end && *stop != '\n') ++stop;
        const char *a = line, *z = stop;
        while (a < z && blank(*a)) ++a;
        while (z > a && blank(z[-1])) --z;
        line = stop < end ? stop + 1 : end;
        if (a == z || *a == '#') continue;
        if (any) return PairFile::NotUnderstood;
        const char* word = a;
        while (a < z && !blank(*a)) ++a;
        char role[8] = {};
        if (a - word == 5) {
            for (int i = 0; i < 5; ++i) role[i] = static_cast<char>(word[i] | 0x20);
            if (memcmp(role, "alone", 5) || a != z) return PairFile::NotUnderstood;
            lone = any = true;
            continue;
        }
        if (a - word != 4) return PairFile::NotUnderstood;
        for (int i = 0; i < 4; ++i) role[i] = static_cast<char>(word[i] | 0x20);
        if (!memcmp(role, "host", 4)) found.role = PairRole::Host;
        else if (!memcmp(role, "join", 4)) found.role = PairRole::Join;
        else if (!memcmp(role, "menu", 4) && a == z) {
            menu = any = true;
            continue;
        } else return PairFile::NotUnderstood;
        while (a < z && blank(*a)) ++a;
        if (a == z) {
            if (found.role == PairRole::Join) return PairFile::NotUnderstood;
        } else {
            if (!ReadAddress(a, z, &found.partner)) return PairFile::NotUnderstood;
            if (!HomeAddress(found.partner)) return PairFile::NotHome;
        }
        any = true;
    }
    if (!any) return PairFile::Empty;
    if (menu) return PairFile::Menu;
    if (lone) return PairFile::Alone;
    *out = found;
    return PairFile::Good;
}
inline const char* PairFileText(PairFile f) {
    static const char* const text[] = {"there is none", "good", "it is empty", "it is not plain text (save it as plain text, not as Unicode)", "it is too long",
                                       "it is not understood (one line: host, host and an address, or join and an address)",
                                       "the address in it is not one of a home network (10.x, 172.16 to 31.x, 192.168.x, 169.254.x)",
                                       "it cannot be opened (is it open in another program?)",
                                       "it is named coop.txt.txt (Windows hides the second .txt): rename it to coop.txt",
#ifndef DS2COOP_RELEASE
                                       "it says alone (no other PC: the one-PC test)", "it says menu (Host or Join is chosen in the game)"};
#else
                                       "it asks for nobody", "Host or Join is chosen in the game"};
#endif
    return text[static_cast<int>(f)];
}
constexpr wchar_t kPairName[] = L"ds2coop\\coop.txt";
inline bool PairPath(wchar_t* path, DWORD room) {
    const DWORD n = GetModuleFileNameW(nullptr, path, room);
    wchar_t* slash = n && n < room ? wcsrchr(path, L'\\') : nullptr;
    if (!slash || static_cast<size_t>(path + room - (slash + 1)) < ARRAYSIZE(kPairName) + 4) return false;
    memcpy(slash + 1, kPairName, sizeof(kPairName));
    return true;
}
inline PairFile LoadPair(Pair* out, const wchar_t* at = nullptr) {
    wchar_t path[MAX_PATH * 2];
    if (at) {
        const size_t n = wcsnlen(at, ARRAYSIZE(path));
        if (n + 5 > ARRAYSIZE(path)) return PairFile::None;
        memcpy(path, at, (n + 1) * sizeof(wchar_t));
    } else if (!PairPath(path, ARRAYSIZE(path))) return PairFile::None;
    const HANDLE file = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE) {
        const DWORD why = GetLastError();
        if (why != ERROR_FILE_NOT_FOUND && why != ERROR_PATH_NOT_FOUND) return PairFile::NoRead;
        memcpy(path + wcslen(path), L".txt", 5 * sizeof(wchar_t));
        return GetFileAttributesW(path) != INVALID_FILE_ATTRIBUTES ? PairFile::WrongName : PairFile::None;
    }
    char text[kPairFileMost + 1];
    DWORD got = 0;
    const BOOL read = ReadFile(file, text, sizeof(text), &got, nullptr);
    CloseHandle(file);
    return read ? ReadPair(text, got, out) : PairFile::NotText;
}

struct PairSockets {
    decltype(&::WSAStartup) start;
    decltype(&::WSAGetLastError) error;
    decltype(&::socket) make;
    decltype(&::bind) bind_to;
    decltype(&::sendto) out;
    decltype(&::recvfrom) in;
    decltype(&::select) wait;
    decltype(&::closesocket) close;
    decltype(&::ioctlsocket) mode;
    decltype(&::setsockopt) option;
    int(WINAPI* control)(SOCKET, DWORD, void*, DWORD, void*, DWORD, DWORD*, void*, void*);
};
struct PairWire {
    PairSockets f;
    Pair pair;
    SOCKET s;
    Line* line;
    SRWLOCK lock;
    sockaddr_in peer;
    bool own_port;
    volatile int64_t last_step;
    int64_t heard;
    const char* error;
    HANDLE thread;
    volatile LONG stop, unsent, dead;
    volatile LONG left;
    LONG strangers, outside, nobody;
    LONG asked;
    int64_t answered;
    LONG misfits;
    bool misfit_game;
    int64_t misfit_answered;
    volatile LONG byes;
    LONG both_join;
    int64_t sent_on;
};

inline u_short NetOrder(uint16_t port) { return static_cast<u_short>((port << 8) | (port >> 8)); }
inline void ClosePairWire(PairWire* w) {
    InterlockedExchange(&w->stop, 1);
    if (w->thread) WaitForSingleObject(w->thread, 2000), CloseHandle(w->thread), w->thread = nullptr;
    if (w->s != INVALID_SOCKET && w->f.close) w->f.close(w->s);
    w->s = INVALID_SOCKET;
}
inline const char* LoadSockets(PairSockets* to_fill) {
    HMODULE lib = LoadLibraryExW(L"ws2_32.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
    auto get = [&](auto* to, const char* name) { return (*to = reinterpret_cast<std::remove_reference_t<decltype(*to)>>(lib ? GetProcAddress(lib, name) : nullptr)) != nullptr; };
    PairSockets& f = *to_fill;
    if (!get(&f.start, "WSAStartup") || !get(&f.error, "WSAGetLastError") || !get(&f.make, "socket") || !get(&f.bind_to, "bind") || !get(&f.out, "sendto") || !get(&f.in, "recvfrom") ||
        !get(&f.wait, "select") || !get(&f.close, "closesocket") || !get(&f.mode, "ioctlsocket") || !get(&f.option, "setsockopt"))
        return "Windows sockets not found";
    get(&f.control, "WSAIoctl");
#ifdef DS2COOP_TEST_PROGRAM
    OnlyHere(&f);
#endif
    WSADATA data;
    return f.start(MAKEWORD(2, 2), &data) ? "Windows sockets do not start" : nullptr;
}
const char* LoadSteamSockets(PairSockets* f, SteamWire* w);
void StepDelay(SteamWire* w, Line* l, int64_t now);
inline bool OpenPairWire(PairWire* w, const Pair& pair) {
    PairSockets& f = w->f;
    InitializeSRWLock(&w->lock);
    w->pair = pair, w->s = INVALID_SOCKET, w->stop = 0, w->peer = {}, w->own_port = true, w->heard = 0, w->error = nullptr, w->thread = nullptr;
    w->unsent = w->dead = w->left = 0, w->strangers = w->outside = w->nobody = 0, w->asked = 0, w->answered = 0, w->misfits = 0, w->misfit_game = false, w->misfit_answered = 0;
    w->byes = w->both_join = 0, w->sent_on = 0;
    if (pair.role == PairRole::Alone || (pair.role == PairRole::Join && !pair.partner)) return w->error = "nobody to play with", false;
    if (const char* why = pair.steam ? LoadSteamSockets(&f, pair.steam) : LoadSockets(&f)) return w->error = why, false;
    w->s = f.make(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (w->s == INVALID_SOCKET) return w->error = "no socket", false;
    const int only_me = 1;
    f.option(w->s, SOL_SOCKET, ~SO_REUSEADDR, reinterpret_cast<const char*>(&only_me), sizeof(only_me));
    sockaddr_in at = {};
    at.sin_family = AF_INET, at.sin_port = NetOrder(pair.port);
    memcpy(&at.sin_addr, &pair.local, 4);
    if (f.bind_to(w->s, reinterpret_cast<sockaddr*>(&at), sizeof(at))) {
        at.sin_port = 0, w->own_port = false;
        if (pair.role != PairRole::Join || f.bind_to(w->s, reinterpret_cast<sockaddr*>(&at), sizeof(at))) return w->error = "the port is in use by another program", ClosePairWire(w), false;
    }
    u_long go_on = 1;
    if (f.mode(w->s, static_cast<long>(FIONBIO), &go_on)) return w->error = "the socket cannot be set up", ClosePairWire(w), false;
    if (f.control) {
        BOOL off = FALSE;
        DWORD got = 0;
        f.control(w->s, 0x9800000C, &off, sizeof(off), nullptr, 0, &got, nullptr, nullptr);
        f.control(w->s, 0x9800000F, &off, sizeof(off), nullptr, 0, &got, nullptr, nullptr);
    }
    const int room = 1 << 20;
    f.option(w->s, SOL_SOCKET, SO_RCVBUF, reinterpret_cast<const char*>(&room), sizeof(room));
    if (pair.partner) {
        w->peer.sin_family = AF_INET, w->peer.sin_port = NetOrder(pair.his_port);
        memcpy(&w->peer.sin_addr, &pair.partner, 4);
    }
    return true;
}
inline void PairOut(void* with, const BYTE* packet, int bytes) {
    PairWire& w = *static_cast<PairWire*>(with);
    if (!w.peer.sin_family) return void(++w.nobody);
#ifdef DS2COOP_HIDDEN
    if (ds2bad::g_on) return void(ds2bad::Send(w.f.out, w.s, reinterpret_cast<const char*>(packet), bytes, w.peer));
#endif
    if (w.f.out(w.s, reinterpret_cast<const char*>(packet), bytes, 0, reinterpret_cast<const sockaddr*>(&w.peer), sizeof(w.peer)) != bytes) InterlockedIncrement(&w.unsent);
}
inline void PairMeets(PairWire* w) {
    if (!w->pair.partner) w->peer = {};
    else w->peer.sin_port = NetOrder(w->pair.his_port);
    w->heard = 0;
}
inline bool FromHome(const PairWire& w, uint32_t address) {
    BYTE first;
    memcpy(&first, &address, 1);
    return HomeAddress(address) || (!w.pair.home_only && first == 127);
}
constexpr int64_t kAnswerEvery = kSecond / 50;
inline void FindPacket(BYTE* p, BYTE kind, uint64_t game, uint64_t mod, uint64_t mark, uint64_t to) {
    memset(p, 0, kHelloBytes);
    p[0] = kind;
    memcpy(p + 9, &kLineMagic, 4), memcpy(p + 13, &game, 8), memcpy(p + 21, &mod, 8), memcpy(p + 29, &mark, 8), memcpy(p + 37, &to, 8);
    const uint64_t check = CheckOf(p, kHelloBytes, kLineMagic, 0);
    memcpy(p + 1, &check, 8);
}
inline bool GoodFindPacket(const BYTE* packet, int bytes, BYTE kind) {
    BYTE p[kHelloBytes];
    if (bytes != kHelloBytes || packet[0] != kind) return false;
    memcpy(p, packet, kHelloBytes);
    const uint64_t check = Rd<uint64_t>(p, 1);
    return check == CheckOf(p, bytes, kLineMagic, 0) && Rd<uint32_t>(p, 9) == kLineMagic && Rd<uint64_t>(p, 29);
}
inline bool SeatFree();
inline volatile LONG g_host_loads = 0;
constexpr LONG64 kSettles = 3;
inline bool Settled() {
    static bool settled = false;
    if (g_echo.on_title || !g_echo.world_since) return settled = false;
    return settled = settled || (g_echo.sam_model && Now() - g_echo.world_since > g_echo.freq * kSettles);
}
inline void PairAnswers(PairWire* w, const BYTE* packet, int n, const sockaddr_in& from, int64_t now) {
    if (w->pair.role != PairRole::Host || w->pair.partner || (w->line->state == LineState::Open && !SeatFree()) || !GoodFindPacket(packet, n, kWhoHosts)) return void(++w->strangers);
    if (g_host_loads) return;
    if (const bool game = Rd<uint64_t>(packet, 13) != w->line->me.game; game || Rd<uint64_t>(packet, 21) != w->line->me.mod) ++w->misfits, w->misfit_game = game;
    if (now - w->answered < kAnswerEvery && w->answered) return;
    BYTE p[kHelloBytes];
    FindPacket(p, kIHost, w->line->me.game, w->line->me.mod, w->line->me.mark, Rd<uint64_t>(packet, 29));
    w->answered = now, ++w->asked;
    w->f.out(w->s, reinterpret_cast<const char*>(p), sizeof(p), 0, reinterpret_cast<const sockaddr*>(&from), sizeof(from));
}
constexpr BYTE kWhoseGame = 0x4C, kMyName = 0x4D, kNextSeat = 0x4E, kRoster = 0x4F;
inline bool SeatFree();
inline bool PairSendsOn(PairWire* w, const BYTE* packet, int n, const sockaddr_in& from);
inline bool PairSentOn(PairWire* w, const BYTE* packet, int n);
inline void PairAsksAgain(PairWire* w, int64_t now);
inline void RosterIn(const PairWire& w, const BYTE* packet, int n, int64_t now);
inline void RosterOut(PairWire* w, int64_t now);
constexpr uint64_t kMarkJoins = 1ull << 63;
inline void PairTellsName(PairWire* w, const BYTE* packet, int n, const sockaddr_in& from, int64_t now);
inline void PairTakes(PairWire* w, const BYTE* packet, int n, const sockaddr_in& from, int64_t now) {
    uint32_t address, known;
    memcpy(&address, &from.sin_addr, 4), memcpy(&known, &w->peer.sin_addr, 4);
    if (from.sin_family != AF_INET || !FromHome(*w, address)) return void(++w->outside);
    if (w->pair.partner && address != w->pair.partner) return void(++w->strangers);
    Line* const l = w->line;
    if (w->pair.role == PairRole::Join && n == kHelloBytes && packet[0] == kHello && (Rd<uint64_t>(packet, 29) & kMarkJoins) && Rd<uint64_t>(packet, 29) != l->me.mark) return void(++w->both_join);
    if (w->peer.sin_family && address == known && from.sin_port == w->peer.sin_port) {
        w->heard = now;
        if (packet[0] == kRoster) return RosterIn(*w, packet, n, now);
        if (packet[0] == kNextSeat) return void(PairSentOn(w, packet, n));
        const bool open = l->state == LineState::Open;
        TakePacket(l, packet, n, now);
        if (open && l->state == LineState::Closed && packet[0] == kBye) InterlockedIncrement(&w->byes);
        return;
    }
    if (packet[0] == kWhoHosts) return PairAnswers(w, packet, n, from, now);
    if (packet[0] == kWhoseGame) return PairTellsName(w, packet, n, from, now);
    const bool same_pc = w->peer.sin_family && address == known, quiet = l->state != LineState::Open || now - l->last_in > kSecond;
    const bool half_open = w->peer.sin_family && !same_pc && l->state == LineState::Calling && now - w->heard < kCallerForgot;
    if (!(same_pc && quiet) && PairSendsOn(w, packet, n, from)) return;
    if (n != kHelloBytes || packet[0] != kHello || half_open || !(same_pc ? quiet : w->pair.role == PairRole::Host && l->state != LineState::Open)) return void(++w->strangers);
    if (!w->pair.partner && !same_pc) {
        const int fit = HelloFit(l, packet, n);
        if (fit > 1) {
            ++w->misfits, w->misfit_game = fit == 2;
            if (now - w->misfit_answered >= kHelloEvery) {
                const sockaddr_in talk = w->peer;
                const int64_t said = l->last_hello;
                w->misfit_answered = now, w->peer = from, SendHello(l, now), w->peer = talk, l->last_hello = said;
            }
            return;
        }
    }
    const sockaddr_in was = w->peer;
    w->peer = from;
    const bool heard = TakePacket(l, packet, n, now) && l->his_mark && l->his_mark == Rd<uint64_t>(packet, 29);
    if (heard) w->heard = now;
    else w->peer = was, ++w->strangers;
}
inline void PairDrain(PairWire* w) {
    BYTE packet[kPacketMost + 1];
    for (int left = 256; left > 0; --left) {
        sockaddr_in from = {};
        int size = sizeof(from);
        const int n = w->f.in(w->s, reinterpret_cast<char*>(packet), sizeof(packet), 0, reinterpret_cast<sockaddr*>(&from), &size);
        if (n < 0) {
            const int why = w->f.error();
            if (why == WSAECONNRESET || why == WSAEMSGSIZE) continue;
            break;
        }
        if (n == 0 || size < static_cast<int>(sizeof(from))) continue;
        const int64_t now = ToMicro(Now());
        AcquireSRWLockExclusive(&w->lock);
        __try {
            PairTakes(w, packet, n, from, now);
        } __finally {
            ReleaseSRWLockExclusive(&w->lock);
        }
    }
}
inline void PairStillHere(PairWire* w) {
    AcquireSRWLockExclusive(&w->lock);
    __try {
        const int64_t now = ToMicro(Now());
        Line* const l = w->line;
        if (!w->pair.partner && w->peer.sin_family && l->state == LineState::Calling && now - w->heard > kCallerForgot) w->peer = {};
        PairAsksAgain(w, now);
        if (now - w->last_step > 3 * kSecond / 4) l->my_word |= kWordNoSteps;
        if (now - w->last_step > kSecond / 5) KeepLine(l, now);
    } __finally {
        ReleaseSRWLockExclusive(&w->lock);
    }
}
inline void PairLeaves(PairWire* w) {
    if (InterlockedExchange(&w->left, 1)) return;
    AcquireSRWLockExclusive(&w->lock);
    __try {
        if (w->line) LeaveLine(w->line, ToMicro(Now()));
    } __finally {
        ReleaseSRWLockExclusive(&w->lock);
    }
}
inline DWORD WINAPI PairThread(void* with) {
    PairWire* w = static_cast<PairWire*>(with);
    while (!w->stop) {
        fd_set any;
        any.fd_count = 1, any.fd_array[0] = w->s;
        timeval most = {0, 50000};
        const int n = w->f.wait(0, &any, nullptr, nullptr, &most);
        if (n < 0) Sleep(50);
        __try {
            if (n > 0) PairDrain(w);
            if (g_echo.off || g_net.dead) PairLeaves(w);
            else PairStillHere(w);
        } __except (NoteFault(GetExceptionInformation())) {
            InterlockedExchange(&w->dead, 1);
            return 0;
        }
    }
    return 0;
}
inline bool RunPairWire(PairWire* w, Line* line) {
    w->line = line;
    w->last_step = ToMicro(Now());
    w->thread = CreateThread(nullptr, 0, &PairThread, w, 0, nullptr);
    return w->thread != nullptr;
}
constexpr uint32_t kAreaCoordinator = 0x6266968;
constexpr uint16_t kNoArea = 0xFFFF;
constexpr int64_t kWordFor = 2 * kSecond;
constexpr int64_t kMomentFor = 3 * kSecond;
constexpr int64_t kSteadyFor = kSecond;
constexpr int64_t kStillEvery = kSecond / 2;
constexpr int64_t kPairDelay = 100000;
constexpr double kTooFar = 1000, kBackNear = 950;
constexpr double kFeetNear = 150;
constexpr double kPlacesFar = 300, kPlacesBack = 270;
constexpr double kShadowFar = 20, kShadowBack = 17;

inline bool ShipHidesHim();
enum class Gone { No, NoLine, NoNews, NoWorld, Scene, Moving, OtherArea, OtherShip, Far, MeGone, Few, NoLook };
inline const char* GoneText(Gone g) {
    static const char* const text[] = {"he is here", "no line to the other PC", "nothing new is heard of him", "he is loading or not in the world", "he is in a cutscene, a room or travelling",
                                       "he is changing region", "he is in another region", "he is in his ship, and mine is somewhere else", "he is far away", "I am not in the world myself", "too little of him has come yet",
                                       "his outfit has not come yet"};
    return text[static_cast<int>(g)];
}
struct Presence {
    bool open;
    uint32_t mine, his;
    int64_t now, word_at, moment_at;
    int moments;
    bool look;
    double apart;
    bool was_far;
    bool other_ship;
};
inline Gone WhyGone(const Presence& p) {
    if (!p.open) return Gone::NoLine;
    if (!p.word_at || p.now - p.word_at > kWordFor) return Gone::NoNews;
    if (!(p.his & kWordHere) || ((p.his & kWordNoSteps) && !(p.moment_at && p.now - p.moment_at <= kMomentFor))) return Gone::NoWorld;
    if (p.his & kWordScene) return Gone::Scene;
    if (p.his & kWordMoving) return Gone::Moving;
    if (!(p.mine & kWordHere) || (p.mine & (kWordScene | kWordMoving))) return Gone::MeGone;
    const uint32_t his = p.his & 0xFFFF, mine = p.mine & 0xFFFF;
    if (his != mine && his != kNoArea && mine != kNoArea) return Gone::OtherArea;
    if (p.other_ship) return Gone::OtherShip;
    if (p.moments < 3 || !p.moment_at || p.now - p.moment_at > kMomentFor) return Gone::Few;
    if (!p.look) return Gone::NoLook;
    if (!(p.apart <= (p.was_far ? kBackNear : kTooFar))) return Gone::Far;
    return Gone::No;
}
inline uint32_t MyWord(bool in_world, bool scene) {
    const BYTE* c = Global(kAreaCoordinator);
    const bool known = c && Rd<BYTE>(c, 0xA8);
    uint32_t word = known ? Rd<uint16_t>(c, 0x50) : kNoArea;
    if (in_world) word |= kWordHere;
    if (scene) word |= kWordScene;
    if (known && Rd<int>(c, 0x30) != 0) word |= kWordMoving;
    if (in_world && (g_echo.s.bits0 & kStandBits)) word |= kWordStands;
    return word;
}
enum : BYTE { kEarsListen = 1, kEarsDeaf = 2, kEarsRecDead = 4, kEarsHeard = 8, kEarsKept = 16, kEarsMoves = 32, kEarsCases = 64, kEarsPlays = 128 };
inline bool g_region200 = false;
inline uint32_t EarsWord(int64_t micro) {
    const uint32_t which = static_cast<uint32_t>(micro / (kSecond / 2) % 7) + 1, at = static_cast<uint32_t>(g_ears.fault_at);
    uint32_t value = 0;
    if (which == 1)
        value = (Listening() ? kEarsListen : 0) | (g_ears.deaf ? kEarsDeaf : 0) | (g_voices.rec_dead ? kEarsRecDead : 0) | (g_ears.written ? kEarsHeard : 0) | (g_voices.kept ? kEarsKept : 0) |
                (g_fx.noted ? kEarsMoves : 0) | (g_shots.noted ? kEarsCases : 0) | (g_voices.played ? kEarsPlays : 0);
    else if (which == 2) value = (g_ears.faults < 127 ? static_cast<uint32_t>(g_ears.faults) : 127) | (g_region200 ? 0x80 : 0);
    else if (which < 7) value = at >> (which - 3) * 8 & 0xFF;
    else value = static_cast<uint32_t>(g_ears.fault_place) & 0xFF;
    return (which | value << 3) << kWordEarsShift;
}
struct HisEars {
    BYTE value[8] = {}, known = 0;
};
inline HisEars g_his_ears;
inline bool HeHasRegion200() { return !(g_his_ears.known & 4) || (g_his_ears.value[2] & 0x80); }
inline void TakeEars(HisEars& e, uint32_t word) {
    const uint32_t which = word >> kWordEarsShift & 7;
    if (which) e.value[which] = static_cast<BYTE>(word >> (kWordEarsShift + 3)), e.known |= static_cast<BYTE>(1u << which);
}
template <class F> inline void LogEars(const HisEars& e, F log) {
    if (e.known != 0xFE) return log("his PC's listener: not told yet");
    const BYTE w = e.value[1];
    const uint32_t at = e.value[3] | e.value[4] << 8 | e.value[5] << 16 | static_cast<uint32_t>(e.value[6]) << 24;
    log("his PC's listener: %s%s | heard %s, sounds noted for me %s, move effects %s, empty cases %s | plays mine %s | faults %d%s, the first at %s+%X, place %d", w & kEarsDeaf ? "OFF AFTER FAULTS" : w & kEarsListen ? "on" : "NOT LISTENING",
        w & kEarsRecDead ? ", HIS NOTES ARE OFF AFTER A FAULT" : "", w & kEarsHeard ? "yes" : "NOTHING", w & kEarsKept ? "yes" : "NONE", w & kEarsMoves ? "yes" : "none", w & kEarsCases ? "yes" : "none", w & kEarsPlays ? "yes" : "none",
        e.value[2] & 127, (e.value[2] & 127) == 127 ? " or more" : "", e.value[7] & kFaultInMod ? "the mod" : "DS2.exe", at, e.value[7] & 0x7F);
}

struct PairGlue {
    PairFile file = PairFile::None;
    PairWire wire = {};
    bool open = false;
    const char* why = nullptr;
    Gone gone = Gone::NoLine;
    int64_t here_since = 0;
    LONG64 stands_seen = 0;
    bool too_far = false;
    bool places_far = false;
    bool shadow_far = false;
    double apart = 0;
    uint32_t word = 0;
    int64_t moment_out = 0;
    int64_t lost_at = 0, calling_since = 0;
    bool hinted = false, own_told = false, version_told = false, both_told = false;
    LONG misfits_seen = 0;
    LineState seen = LineState::Calling;
    int fails = 0;
    int64_t next_try = 0;
    int stills = 0, hidden = 0, made = 0;
    Gone told = Gone::NoLine;
    bool told_any = false;
};
inline PairGlue g_pair;
inline void PairGoes() { PairLeaves(&g_pair.wire); }
inline void PairStays() { InterlockedExchange(&g_pair.wire.left, 0); }
inline bool PairLeavesAtEnd(PairWire* w) {
    if (!w->line || w->left || !TryAcquireSRWLockExclusive(&w->lock)) return false;
    w->left = 1, LeaveLine(w->line, ToMicro(Now()));
    ReleaseSRWLockExclusive(&w->lock);
    return true;
}
inline void PairLeavesAtTheEnd() {
    __try {
        PairLeavesAtEnd(&g_pair.wire);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
    }
}

inline const char* PairAway() {
    if (g_net.dead) return "the line part of the mod has switched itself off";
    return g_pair.gone == Gone::No ? nullptr : GoneText(g_pair.gone);
}
inline bool PairWants() {
    const PairGlue& g = g_pair;
    const int64_t now = ToMicro(Now());
    return !g_net.dead && g.gone == Gone::No && g.here_since && now - g.here_since >= kSteadyFor && now >= g.next_try;
}
inline void PairMade(bool made) {
    PairGlue& g = g_pair;
    if (made) return void((g.fails = 0, g.next_try = 0, ++g.made));
    const int64_t wait = 3 * kSecond << (g.fails < 4 ? g.fails : 4);
    ++g.fails, g.next_try = ToMicro(Now()) + wait;
    Event("pair: his body could not be made (try %d), again in %d s", g.fails, static_cast<int>(wait / kSecond));
}
inline bool PairNear() { return g_pair.apart < kFeetNear; }
inline bool PairShadowNear() {
    double apart = g_pair.apart;
    if (!g_two_pcs) {
        const BYTE* const me = static_cast<const BYTE*>(g_echo.sam_entity);
        double d2 = 0;
        for (int i = 0; me && i < 3; ++i) d2 += (Rd<double>(g_body.spot, i * 8) - Rd<double>(me, 0xE8 + i * 8)) * (Rd<double>(g_body.spot, i * 8) - Rd<double>(me, 0xE8 + i * 8));
        apart = sqrt(d2);
    }
    g_pair.shadow_far = !(apart <= (g_pair.shadow_far ? kShadowBack : kShadowFar));
    return !g_pair.shadow_far;
}
inline bool PairAtPlaces() {
    g_pair.places_far = !(g_pair.apart <= (g_pair.places_far ? kPlacesBack : kPlacesFar));
    return !g_pair.places_far;
}

inline bool PairMeet(int64_t now) {
    Apart& a = g_net;
    PairGlue& g = g_pair;
    uint64_t mark = 0;
    if (!AnyNumbers(&mark, sizeof(mark))) return false;
    FreshLine(a.play);
    a.play->delay = kPairDelay, g_show.lag = FromMicro(kPairDelay);
    ++a.meetings;
    PairMeets(&g.wire);
    g.calling_since = now, g.hinted = false;
    mark = (mark & ~kMarkJoins) | (g.wire.pair.role == PairRole::Join ? kMarkJoins : 0);
    return OpenLine(a.play, {g_echo.size, kModBuild, mark | 1}, a.mine, Played(), now, &PairOut, &g.wire);
}
inline bool StillMoment(NewMoment* out, int64_t now) {
    Apart& a = g_net;
    const Frame* f = NewestFrame();
    if (!a.poses || !f) return false;
    *out = {&a.ring[(a.poses - 1) % kRing], f, &a.ground[(a.poses - 1) % kRing], now};
    return true;
}
inline void OpenPair() {
    PairGlue& g = g_pair;
    const int64_t now = ToMicro(Now());
    if (!OpenPairWire(&g.wire, g.wire.pair)) return void(g.why = g.wire.error ? g.wire.error : "no connection on this PC");
    if (!PairMeet(now) || !RunPairWire(&g.wire, g_net.play)) return g.why = "the line could not start", ClosePairWire(&g.wire);
    g.open = true;
    if (g.wire.pair.steam) return Event("pair: this PC %s over Steam", g.wire.pair.role == PairRole::Host ? "waits for the other PC to call" : "calls the other PC");
    Event("pair: this PC %s%s", g.wire.pair.role == PairRole::Host ? (g.wire.pair.partner ? "waits for the one PC named in coop.txt, and calls it" : "waits for the other PC to call") : "calls the PC named in coop.txt",
          g.wire.own_port ? "" : " (the usual port is taken on this PC: another one is used)");
}
inline void TerminalStep(bool world, bool open, uint32_t his);
inline void TrainStep(bool world, bool open);
inline void PairStep(bool world, BYTE* sam) {
    Apart& a = g_net;
    PairGlue& g = g_pair;
    if (!g.open) return TerminalStep(false, false, 0), TrainStep(false, false), PauseSeat(false, 0);
    const LONG64 t0 = Now();
    const bool hidden = (g_echo.s.bits0 & kLeaveBits) != 0, scene = hidden && !g_arriving, mine = world && sam && !scene;
    NewMoment fresh = {};
    bool has = mine && RecordMine(sam, &fresh);
    if (!world) ForgetMine(), g.fails = 0, g.next_try = 0;
    PairWire& w = g.wire;
    Presence p = {};
    AcquireSRWLockExclusive(&w.lock);
    __try {
        Line* const l = a.play;
        const int64_t now = ToMicro(Now());
        w.last_step = now;
        if (l->state == LineState::Closed) {
            const bool version = l->end == LineEnd::OtherGame || l->end == LineEnd::OtherMod;
            if (!g.lost_at) {
                g.lost_at = now;
                if (!version) Event("line: over (%s)", WhyClosed(l->end));
                else if (!g.version_told)
                    Event("line: over (%s). Both PCs need the same game version and the very same file of the mod: this PC has %s, built %s (the first line of each log says it). It is tried again every 10 s",
                          WhyClosed(l->end), kEchoBuild, kBuiltAt);
                g.version_told = version;
            }
            if (!w.left && now - g.lost_at >= (l->end == LineEnd::Left ? 0 : version ? 10 * kSecond : 2 * kSecond)) g.lost_at = 0, PairMeet(now);
        }
        if (mine && !has && now - g.moment_out > kStillEvery && StillMoment(&fresh, now)) has = true, ++g.stills;
        if (has) g.moment_out = now;
        l->my_word = g.word = MyWord(world && sam, scene) | PauseWord(EarsWord(now));
        const int refused = l->packer.refused;
        StepLine(l, now, has ? &fresh : nullptr);
        if (l->packer.refused != refused) {
            static int told = 0;
            if (static int last = 0; last != g_refused_why && told < 40) {
                last = g_refused_why, ++told;
                const Frame* const f = fresh.frame;
                const int i = g_refused_why - 100, joint = g_refused_at - kJoints;
                const float* const q = g_refused_why > 20 && g_refused_why < 100 ? joint < 0 ? reinterpret_cast<const float*>(fresh.pose->joints) + g_refused_at * 12 : f->joint + joint * 12 : nullptr;
                Event("line: a moment of mine makes no sense and is not sent: reason %d, number %d of %d things and %d joints, %.2f %.2f %.2f %.2f", g_refused_why, g_refused_at, f->items, f->joints,
                      i >= 0 && i < f->items ? f->item[i].at[0] : q ? q[4] : 0.0, i >= 0 && i < f->items ? f->item[i].at[1] : q ? q[5] : 0.0, i >= 0 && i < f->items ? f->item[i].at[2] : q ? q[6] : 0.0,
                      i >= 0 && i < f->items ? f->item[i].turn[0] : q ? q[3] : 0.0);
            }
        }
        StepDelay(w.pair.steam, l, now);
        if (!w.pair.steam) RosterOut(&w, now);
        ReadLine(l, now, [](const PackedMoment& m, int64_t when) { ShowMoment(m, when); });
        if (g.seen != LineState::Open && l->state == LineState::Open) g_his_ears = {};
        if (g.seen != LineState::Open && l->state == LineState::Open) g.version_told = false, Event("line: open with the other PC (meeting %d)", a.meetings);
        g.seen = l->state;
        if (w.misfits != g.misfits_seen) {
            g.misfits_seen = w.misfits;
            if (!g.version_told)
                g.version_told = true, Event("line: a PC at home calls with %s and is not let in. Both PCs need the same game version and the very same file of the mod: this PC has %s, built %s (the first line of each log says it). This PC goes on waiting",
                                             WhyClosed(w.misfit_game ? LineEnd::OtherGame : LineEnd::OtherMod), kEchoBuild, kBuiltAt);
        }
        if (l->state == LineState::Calling && !g.hinted && now - g.calling_since > 10 * kSecond) {
            g.hinted = true;
            Event("line: calling for 10 s and nobody answers (this PC %s; dropped unread: %ld from somebody else, %ld from outside a home network; hellos of my own that came back: %d)",
                  w.pair.role == PairRole::Host ? "waits" : "calls", w.strangers, w.outside, l->own_hello);
            if (w.pair.steam) Event("line: that is normal while the other player has not chosen Online yet. If he has: is Steam online on both PCs? (the 'steam:' lines say how far it came)");
            else Event("line: that is normal while the other PC's game is not running yet. If it is running: does its coop.txt name this PC, and may the game use the private network in Windows Firewall on both PCs?");
        }
        if (l->own_hello && !g.own_told) g.own_told = true, Event("line: my own hello came back: the address in coop.txt is this PC itself");
        if (w.both_join && !g.both_told) g.both_told = true, Event("line: the other PC has chosen Join as well, so nobody would be the host: no line. One of the two has to choose Host");
        p.open = l->state == LineState::Open && l->ready, p.his = l->his_word, p.word_at = l->his_word_at, p.now = now;
        if (p.open) TakeEars(g_his_ears, l->his_word);
        PauseSeat(p.open, p.his);
    } __finally {
        ReleaseSRWLockExclusive(&w.lock);
    }
    const LONG64 n = g_echo.ring_count;
    const PoseRecord* newest = n ? &g_echo.ring[(n - 1) % kRing] : nullptr;
    const BYTE* me = world && sam ? sam + 0xE8 : nullptr;
    p.mine = hidden && !g_stays ? g.word | kWordScene : g.word, p.moments = n > 3 ? 3 : static_cast<int>(n), p.moment_at = newest ? ToMicro(newest->qpc) : 0, p.look = g_looks.look.known, p.was_far = g.too_far;
    if (me && newest) {
        double d2 = 0;
        for (int i = 0; i < 3; ++i) d2 += (Rd<double>(me, i * 8) - Rd<double>(newest->transform, i * 8)) * (Rd<double>(me, i * 8) - Rd<double>(newest->transform, i * 8));
        g.apart = sqrt(d2);
    }
    p.apart = g.apart, p.other_ship = ShipHidesHim();
    const bool settled = Settled();
    if (!settled) p.mine &= ~kWordHere;
    if (kSeat == 1) InterlockedExchange(&g_host_loads, !settled && g_pair.wire.pair.role == PairRole::Host);
    const Gone gone = WhyGone(p);
    if (gone == Gone::Far) g.too_far = true;
    else if (gone == Gone::No || g.apart <= kBackNear) g.too_far = false;
    if (gone != Gone::No) g.here_since = 0, g.hidden += g.gone == Gone::No;
    else if (!g.here_since) g.here_since = p.now;
    g.gone = gone;
    const bool stands = gone == Gone::No && (p.his & kWordStands) != 0;
    if (!stands) g.stands_seen = 0;
    else if (!g.stands_seen) g.stands_seen = Clock();
    g_his_stands = stands && (g_show.event >= g.stands_seen || Clock() - g.stands_seen > g_echo.freq / 4);
    if (!g.told_any || g.told != gone) g.told_any = true, g.told = gone, Event("pair: %s", GoneText(gone));
    TerminalStep(world && sam, p.open, p.his);
    TrainStep(world && sam, p.open);
    const LONG64 took = Now() - t0;
    a.cost += took, a.most = took > a.most ? took : a.most, ++a.steps;
}
template <class F> inline void LogPair(F log) {
    const Apart& a = g_net;
    const PairGlue& g = g_pair;
    if (!g_two_pcs) return;
    if (!g.open) return log("pair: NO LINE to the other PC (%s). The other Sam is not shown.", g.why ? g.why : "not started yet");
    static LONG64 bytes = 0, cost = 0, at = 0;
    static LONG steps = 0;
    static int odd_told = 0, odd_meeting = 0;
    const Line& l = *a.play;
    const LONG64 now = Now();
    const double s = at ? static_cast<double>(now - at) / static_cast<double>(g_echo.freq) : 5, us = 1e6 / static_cast<double>(g_echo.freq);
    const uint32_t mine = g.word, his = l.his_word;
    const bool turns_away = l.state == LineState::Calling && g.version_told && g.wire.misfits > 0;
    log("pair: %s | line %s%s, meetings %d, started over %d, moments that made no sense %d, asked again for that %d | me: region %u%s%s%s%s | him: region %u%s%s%s%s%s, %.0f m away | shown %d times, hidden %d times, standing poses sent %d, held his newest pose %d times",
        GoneText(g.gone), l.state == LineState::Open ? "open" : l.state == LineState::Calling ? "calling" : "over: ",
        l.state == LineState::Closed ? WhyClosed(l.end) : turns_away ? (g.wire.misfit_game ? " (a caller with another version of the game is turned away)" : " (a caller with another version of the mod is turned away)") : "",
        a.meetings, l.started_over, l.unpacker.bad, l.asked_for_senseless,
        mine & 0xFFFF, mine & kWordHere ? ", here" : ", not in the world", mine & kWordScene ? ", scene" : "", mine & kWordMoving ? ", changing region" : "", mine & kWordStands ? ", paused" : "",
        his & 0xFFFF, his & kWordHere ? ", here" : ", not in the world", his & kWordScene ? ", scene" : "", his & kWordMoving ? ", changing region" : "", his & kWordStands ? ", paused" : "", his & kWordNoSteps ? ", loading" : "", g.apart, g.made, g.hidden, g.stills, g_show.starved);
    log("line: %.1f KB/s, packets in %d, out %d (nobody to send to: %ld), refused %d, twice %d, loss %d%% (his %d%%) | moments out %d, shown %d, missing %d, late %d, off time %d | there and back %.1f ms (uneven %.0f, shown %.0f behind) | step %.0f us, worst %.0f us | "
        "dropped unread: %ld from somebody else, %ld from outside a home network, %ld calls with another version | not sent %ld%s",
        static_cast<double>(l.bytes_out - bytes) / 1024 / s, l.packets_in, l.packets_out, g.wire.nobody, l.refused, l.twice, l.loss, l.his_loss, l.moments_out, a.shown, l.skipped, l.late, l.off_time, static_cast<double>(l.trip) / 1000, static_cast<double>(l.uneven) / 1000, static_cast<double>(l.delay) / 1000,
        a.steps != steps ? static_cast<double>(a.cost - cost) * us / (a.steps - steps) : 0.0, static_cast<double>(a.most) * us, g.wire.strangers, g.wire.outside, g.wire.misfits, g.wire.unsent,
        g.wire.dead ? ", THE THREAD HAS STOPPED" : a.dead ? ", SWITCHED OFF" : "");
    if (turns_away)
        log("pair: STILL WAITING. A PC at home has called %ld times with %s: it is not let in. Both PCs need the same game version and the very same file of the mod (this PC: %s, built %s).",
            g.wire.misfits, WhyClosed(g.wire.misfit_game ? LineEnd::OtherGame : LineEnd::OtherMod), kEchoBuild, kBuiltAt);
    else if (l.state == LineState::Calling && g.hinted && g.wire.pair.steam)
        log("pair: STILL CALLING over Steam, nobody has answered for %d s. Has the other player chosen Online, and is Steam online on both PCs?", static_cast<int>((ToMicro(now) - g.calling_since) / kSecond));
    else if (l.state == LineState::Calling && g.hinted)
        log("pair: STILL CALLING, nobody has answered for %d s. Is the other PC's game running with the mod, does its coop.txt name this PC, and may the game use the private network in Windows Firewall on both PCs?",
            static_cast<int>((ToMicro(now) - g.calling_since) / kSecond));
    if (l.state == LineState::Open) LogEars(g_his_ears, log);
    const LONG64* b = l.mine.bits;
    log("line, lists in KB: names %.1f, steps %.1f, sounds %.1f, effects %.1f, trails %.1f, items %.1f, lamps %.1f, look %.1f, shader numbers %.1f, lamp colours %.1f, sound numbers %.1f, scanners %.1f, empty cases %.1f, places %.1f | "
        "refused %d (taken up again %d), passed over %d, no room %ld, look without an id %ld, waiting for an answer %u",
        b[0] / 8192.0, b[1] / 8192.0, b[2] / 8192.0, b[3] / 8192.0, b[4] / 8192.0, b[5] / 8192.0, b[6] / 8192.0, b[7] / 8192.0, b[8] / 8192.0, b[9] / 8192.0, b[10] / 8192.0, b[11] / 8192.0, b[12] / 8192.0, b[13] / 8192.0,
        l.his.refused, l.his.revived, l.mine.skipped, g_my_looks.no_room, g_my_looks.nameless, l.courier.next - l.courier.oldest);
    if (odd_meeting != a.meetings) odd_meeting = a.meetings, odd_told = 0;
    for (; odd_told < l.his.odds; ++odd_told) {
        const Odd& o = l.his.odd[odd_told];
        log("line: entry %d made no sense: table %d, %s, place %u, path %u", odd_told + 1, o.table, o.what == kBegin ? "new" : "changed", o.slot, o.count);
        auto numbers = [&](const char* name, const uint32_t* v, int count) {
            char text[400];
            for (int i = 0, lines = 0; i < count && lines < 6; ++lines) {
                int len = 0;
                for (text[0] = 0; i < count && len < 370; ++i)
                    if (v[i]) len += sprintf_s(text + len, sizeof(text) - static_cast<size_t>(len), " %d:%X", i, v[i]);
                if (len) log("line:   %s%s", name, text);
            }
        };
        numbers("entry", o.word, o.words), numbers("newest place", o.element, o.more);
    }
    bytes = l.bytes_out, cost = a.cost, steps = a.steps, at = now;
}
}
