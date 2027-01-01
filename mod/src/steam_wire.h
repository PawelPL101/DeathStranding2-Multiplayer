#pragma once

namespace ds2coop {

constexpr int kSteamSeats = 4, kSteamBatch = 32, kSteamLeaving = 8;
constexpr int kSteamChannel = 0x4432;
constexpr int kSteamFlags = 1 | 32;
constexpr int kSteamQueueMost = 64 * 1024;
constexpr int64_t kSteamWatchEvery = kSecond / 10;
constexpr int64_t kSteamByeFor = 3 * kSecond / 10;
constexpr int64_t kSteamMarkFor = 5 * kSecond;
constexpr int kSteamDirect = 104, kSteamWhole = 33;
constexpr int kSteamConnected = 3, kSteamRelayReady = 100;

struct SteamIdentity {
    uint32_t kind, size;
    uint64_t id;
    BYTE rest[0x78];
};
static_assert(sizeof(SteamIdentity) == 0x88);
struct SteamInfo {
    SteamIdentity who;
    int64_t user;
    uint32_t listen;
    BYTE address[18];
    uint16_t pad;
    uint32_t his_relay, relay;
    int state, end;
    char never[256];
    int flags;
    uint32_t more[63];
};
static_assert(sizeof(SteamInfo) == 696 && offsetof(SteamInfo, address) == 148 && offsetof(SteamInfo, relay) == 172 && offsetof(SteamInfo, flags) == 440);
struct SteamQuick {
    int state, ping;
    float quality[2], out[2], in[2];
    int rate, unreliable, reliable, unanswered;
    int64_t waits;
    int32_t more[16];
};
static_assert(sizeof(SteamQuick) == 120 && offsetof(SteamQuick, unreliable) == 0x24);
constexpr size_t kMessageData = 0, kMessageBytes = 8, kMessageWho = 0x10;

struct SteamSeat {
    uint64_t id = 0;
    volatile LONG queue = 0;
    int state = 0, end = 0, ping = 0;
    int64_t unmarked = 0;
    bool told = false;
};
struct SteamWire {
    const SteamCalls* f = &g_steam.f;
    SRWLOCK lock = SRWLOCK_INIT;
    SteamSeat seat[kSteamSeats + 1] = {};
    struct { uint64_t id; int64_t at; } leaving[kSteamLeaving] = {};
    void* volatile batch[kSteamBatch] = {};
    int have = 0, at = 0;
    volatile LONG open = 0;
    volatile int channel = kSteamChannel;
    int only = 0;
    bool locked = false;
    const char* volatile refused = nullptr;
    BOOLEAN(NTAPI* ends)() = nullptr;
    int64_t opened = 0, watched = 0, relay_from = 0;
    int relay = 0, whole = 0;
    int64_t delay = 0;
    volatile LONG dropped = 0, unsent = 0, no_seat = 0, unknown = 0, too_long = 0;
    int answer = 0, sessions = 0;
};
inline SteamWire g_steam_wire;
inline thread_local SteamWire* t_steam_for = nullptr;
inline thread_local int t_steam_error = 0;

inline int SteamChannel(int one, int other) { return kSteamChannel + 8 * (one < other ? one : other) + (one < other ? other : one); }
inline uint32_t SteamLabel(int seat) {
    const BYTE b[4] = {10, 83, 0, static_cast<BYTE>(seat)};
    uint32_t a;
    memcpy(&a, b, 4);
    return a;
}
inline int SteamSeatOf(uint32_t label) {
    BYTE b[4];
    memcpy(b, &label, 4);
    return b[0] == 10 && b[1] == 83 && !b[2] && b[3] >= 1 && b[3] <= kSteamSeats ? b[3] : 0;
}
inline SteamIdentity SteamWho(uint64_t id) {
    SteamIdentity who = {};
    who.kind = 16, who.size = 8, who.id = id;
    return who;
}
inline uint64_t SteamAt(SteamWire& w, int seat) {
    if (seat < 1 || seat > kSteamSeats) return 0;
    AcquireSRWLockShared(&w.lock);
    const uint64_t id = w.seat[seat].id;
    ReleaseSRWLockShared(&w.lock);
    return id;
}
inline int SteamSeatWith(SteamWire& w, uint64_t id) {
    int found = 0;
    AcquireSRWLockShared(&w.lock);
    for (int i = 1; id && i <= kSteamSeats; ++i)
        if (w.seat[i].id == id) found = i;
    ReleaseSRWLockShared(&w.lock);
    return found;
}
inline void SteamEnds(SteamWire& w, uint64_t id) {
    SteamCall([&] {
        void* const m = w.f->messages();
        const SteamIdentity who = SteamWho(id);
        if (m) w.f->CloseSession(m, &who);
    });
}
inline uint64_t SteamLater(SteamWire& w, uint64_t id, int64_t at) {
    int place = 0;
    for (int i = kSteamLeaving - 1; i >= 0; --i) {
        if (w.leaving[i].id == id) return w.leaving[i].at = at, 0;
        if (!w.leaving[i].id || (w.leaving[place].id && w.leaving[i].at < w.leaving[place].at)) place = i;
    }
    const uint64_t out = w.leaving[place].id;
    w.leaving[place] = {id, at};
    return out;
}
inline void SteamStays(SteamWire& w, uint64_t id) {
    for (auto& one : w.leaving)
        if (one.id == id) one = {};
}
inline void SeatSteam(SteamWire& w, int seat, uint64_t id, int64_t now) {
    if (seat < 1 || seat > kSteamSeats) return;
    uint64_t ends = 0;
    AcquireSRWLockExclusive(&w.lock);
    const uint64_t was = w.seat[seat].id;
    if (was != id) {
        w.seat[seat] = {};
        w.seat[seat].id = id;
        if (was) ends = SteamLater(w, was, now + kSteamByeFor);
        if (id) SteamStays(w, id);
    }
    ReleaseSRWLockExclusive(&w.lock);
    if (ends) SteamEnds(w, ends);
}
inline void SteamTidy(SteamWire& w, int64_t now) {
    uint64_t due[kSteamLeaving] = {};
    AcquireSRWLockExclusive(&w.lock);
    for (int i = 0; i < kSteamLeaving; ++i)
        if (w.leaving[i].id && now >= w.leaving[i].at) due[i] = w.leaving[i].id, w.leaving[i] = {};
    ReleaseSRWLockExclusive(&w.lock);
    for (const uint64_t id : due)
        if (id) SteamEnds(w, id);
}
inline void SteamRefuse(SteamWire& w, const char* why) {
    if (InterlockedExchangePointer(reinterpret_cast<void* volatile*>(const_cast<char* volatile*>(&w.refused)), const_cast<char*>(why))) return;
    for (int i = 1; i <= kSteamSeats; ++i)
        if (const uint64_t id = SteamAt(w, i)) SteamEnds(w, id);
    const int64_t again = ToMicro(Now()) + kSteamByeFor;
    AcquireSRWLockExclusive(&w.lock);
    for (int i = 1; i <= kSteamSeats; ++i)
        if (w.seat[i].id) SteamLater(w, w.seat[i].id, again);
    ReleaseSRWLockExclusive(&w.lock);
    Event("steam: ONLINE IS OFF until the game is started again: %s", why);
}

inline const char* SteamLock(SteamWire& w) {
    void* const r = w.f->relay();
    if (!r) return "Steam is not there";
    if (!w.locked && !w.f->SetNumber(r, kSteamDirect, 0)) return SteamRefuse(w, "Steam did not take the setting that keeps addresses hidden"), w.refused;
    w.locked = true;
    int type = 0, value = -1;
    size_t bytes = sizeof(value);
    const int answer = w.f->GetSetting(r, kSteamDirect, 1, 0, &type, &value, &bytes);
    if (answer < 1 || type != 1 || bytes != sizeof(value) || value) return SteamRefuse(w, "Steam did not keep the setting that keeps addresses hidden"), w.refused;
    return nullptr;
}

inline void SteamRelay(SteamWire& w) {
    void* const r = w.f->relay();
    if (!r) return;
    w.f->StartRelay(r);
    if (w.relay_from) return;
    w.relay_from = ToMicro(Now());
    int type = 0;
    size_t bytes = sizeof(w.whole);
    if (w.f->GetSetting(r, kSteamWhole, 1, 0, &type, &w.whole, &bytes) < 1) w.whole = 0;
    Event("steam: direct connections are off (asked back: 0). Largest whole message %d (0: not told)", w.whole);
}

inline void SteamLetGo(SteamWire& w, int i) {
    if (void* const m = InterlockedExchangePointer(&w.batch[i], nullptr)) SteamCall([&] { w.f->Release(m); });
}
inline void SteamLetAllGo(SteamWire& w) {
    for (int i = 0; i < kSteamBatch; ++i) SteamLetGo(w, i);
    w.at = w.have = 0;
}
inline bool SteamFill(SteamWire& w) {
    if (w.refused || g_steam.dead) return false;
    if (w.at < w.have) return true;
    SteamLetAllGo(w);
    SteamCall([&] {
        void* const m = w.f->messages();
        const int n = m ? w.f->Receive(m, w.channel, const_cast<void**>(w.batch), kSteamBatch) : 0;
        w.have = n > 0 && n <= kSteamBatch ? n : 0;
    });
    return w.have > 0;
}
inline void SteamWatch(SteamWire& w, int64_t now) {
    if (w.refused || g_steam.dead || (w.watched && now - w.watched < kSteamWatchEvery)) return;
    w.watched = now;
    const char* wrong = nullptr;
    SteamCall([&] {
        void *const m = w.f->messages(), *const r = w.f->relay();
        if (r && w.relay != kSteamRelayReady) {
            w.relay = w.f->RelayStatus(r, nullptr);
            if (w.relay == kSteamRelayReady) Event("steam: relay ready after %.1f s", static_cast<double>(now - w.relay_from) / kSecond);
        }
        if (!m) return;
        for (int i = 1; i <= kSteamSeats && !wrong; ++i) {
            const uint64_t id = SteamAt(w, i);
            if (!id) continue;
            SteamSeat& s = w.seat[i];
            const SteamIdentity who = SteamWho(id);
            w.f->Accept(m, &who);
            SteamInfo info = {};
            SteamQuick quick = {};
            const int state = w.f->SessionInfo(m, &who, &info, &quick);
            bool address = false;
            for (const BYTE b : info.address) address = address || b;
            const bool relayed = (info.flags & 16) || info.relay;
            SecureZeroMemory(&info, offsetof(SteamInfo, state)), SecureZeroMemory(info.never, sizeof(info.never));
            s.state = state, s.end = info.end, s.ping = quick.ping, InterlockedExchange(&s.queue, state ? quick.unreliable : 0);
            if (state != kSteamConnected) s.told = false, s.unmarked = 0;
            else if (!s.told) s.told = true, ++w.sessions, Event("steam: session connected after %.1f s, relayed %s, address empty %s", static_cast<double>(now - w.opened) / kSecond, relayed ? "yes" : "NOT KNOWN YET", address ? "NO" : "yes");
            if (state && address) wrong = "Steam made a direct connection";
            else if (state != kSteamConnected || relayed) s.unmarked = 0;
            else if (!s.unmarked) s.unmarked = now;
            else if (now - s.unmarked > kSteamMarkFor) wrong = "the connection has no sign of Steam's relay";
        }
    });
    if (wrong) SteamRefuse(w, wrong);
}

inline int WINAPI SteamError() { return t_steam_error; }
inline SOCKET WINAPI SteamMake(int, int, int) {
    SteamWire* const w = t_steam_for;
    t_steam_for = nullptr;
    const char* const why = !w ? "nobody said which line it is for" : w->refused ? w->refused : InterlockedExchange(&w->open, 1) ? "the last line is still open" : nullptr;
    if (why) return t_steam_error = WSAENOTSOCK, Event("steam: no line was made: %s", why), INVALID_SOCKET;
    const int64_t now = ToMicro(Now());
    AcquireSRWLockExclusive(&w->lock);
    for (int i = 1; i <= kSteamSeats; ++i) {
        const uint64_t id = w->seat[i].id;
        w->seat[i] = {};
        w->seat[i].id = id;
        if (id) SteamStays(*w, id);
    }
    ReleaseSRWLockExclusive(&w->lock);
    w->opened = now, w->watched = 0;
    return reinterpret_cast<SOCKET>(w);
}
inline int WINAPI SteamBind(SOCKET, const sockaddr*, int) { return 0; }
inline int WINAPI SteamMode(SOCKET, long, u_long*) { return 0; }
inline int WINAPI SteamOption(SOCKET, int, int, const char*, int) { return 0; }
inline int WINAPI SteamOut(SOCKET s, const char* bytes, int n, int, const sockaddr* to, int) {
    SteamWire& w = *reinterpret_cast<SteamWire*>(s);
    t_steam_error = WSAENOTCONN;
    if ((w.ends && w.ends()) || w.refused || g_steam.dead || n <= 0) return -1;
    uint32_t label;
    memcpy(&label, &reinterpret_cast<const sockaddr_in*>(to)->sin_addr, 4);
    const int seat = SteamSeatOf(label);
    const uint64_t id = SteamAt(w, seat);
    if (!id) return InterlockedIncrement(&w.no_seat), -1;
    if (w.seat[seat].queue > kSteamQueueMost) return InterlockedIncrement(&w.dropped), t_steam_error = WSAENOBUFS, -1;
    int answer = 0;
    SteamCall([&] {
        void* const m = w.f->messages();
        const SteamIdentity who = SteamWho(id);
        if (m) answer = w.f->Send(m, &who, bytes, static_cast<uint32_t>(n), kSteamFlags, w.channel);
    });
    if (answer == 1) return n;
    return InterlockedIncrement(&w.unsent), w.answer = answer, -1;
}
inline int WINAPI SteamIn(SOCKET s, char* out, int room, int, sockaddr* from, int* size) {
    SteamWire& w = *reinterpret_cast<SteamWire*>(s);
    if (w.refused) SteamLetAllGo(w);
    while (SteamFill(w)) {
        const int i = w.at++;
        const BYTE* const m = static_cast<const BYTE*>(w.batch[i]);
        int n = -1, seat = 0;
        if (m) SteamCall([&] {
            const SteamIdentity* const who = reinterpret_cast<const SteamIdentity*>(m + kMessageWho);
            seat = who->kind == 16 && who->size == 8 ? SteamSeatWith(w, who->id) : 0;
            n = Rd<int>(m, kMessageBytes);
            if (seat && n > 0 && n <= room) memcpy(out, Rd<const void*>(m, kMessageData), static_cast<size_t>(n));
        });
        SteamLetGo(w, i);
        if (!seat) { InterlockedIncrement(&w.unknown); continue; }
        if (n <= 0 || n > room) { InterlockedIncrement(&w.too_long); continue; }
        sockaddr_in at = {};
        const uint32_t label = SteamLabel(seat);
        at.sin_family = AF_INET, at.sin_port = NetOrder(kHomePort), memcpy(&at.sin_addr, &label, 4);
        memcpy(from, &at, sizeof(at)), *size = sizeof(at);
        return n;
    }
    return t_steam_error = WSAEWOULDBLOCK, -1;
}
inline int WINAPI SteamWait(int, fd_set* any, fd_set*, fd_set*, const timeval* most) {
    SteamWire& w = *reinterpret_cast<SteamWire*>(any->fd_array[0]);
    const LONG64 until = Now() + FromMicro(most->tv_sec * kSecond + most->tv_usec);
    for (;;) {
        SteamWatch(w, ToMicro(Now()));
        if (SteamFill(w)) return 1;
        if (Now() >= until) return 0;
        Sleep(2);
    }
}
inline int WINAPI SteamClose(SOCKET s) {
    SteamWire& w = *reinterpret_cast<SteamWire*>(s);
    SteamLetAllGo(w);
    const int64_t at = ToMicro(Now()) + kSteamByeFor;
    uint64_t ends[kSteamSeats + 1] = {};
    AcquireSRWLockExclusive(&w.lock);
    for (int i = 1; i <= kSteamSeats; ++i)
        if (w.seat[i].id && (!w.only || w.only == i)) ends[i] = SteamLater(w, w.seat[i].id, at);
    ReleaseSRWLockExclusive(&w.lock);
    for (const uint64_t id : ends)
        if (id) SteamEnds(w, id);
    InterlockedExchange(&w.open, 0);
    return 0;
}
inline const char* LoadSteamSockets(PairSockets* f, SteamWire* w) {
    *f = {};
    if (w->refused) return w->refused;
    const char* why = "Steam is not there";
    if (w->f->messages) SteamCall([&] { why = w->f->messages() ? SteamLock(*w) : why; });
    if (g_steam.dead) return "the Steam part of the mod has switched itself off";
    if (why) return why;
    if (!w->ends)
        if (const HMODULE nt = GetModuleHandleW(L"ntdll.dll")) w->ends = reinterpret_cast<BOOLEAN(NTAPI*)()>(GetProcAddress(nt, "RtlDllShutdownInProgress"));
    SteamCall([&] { SteamRelay(*w); });
    f->error = &SteamError, f->make = &SteamMake, f->bind_to = &SteamBind, f->out = &SteamOut, f->in = &SteamIn, f->wait = &SteamWait, f->close = &SteamClose, f->mode = &SteamMode, f->option = &SteamOption;
    t_steam_for = w;
    return nullptr;
}

constexpr int64_t kSteamDelayMost = 250000, kSteamDelayRoom = 80000, kSteamDelayASecond = 10000;
inline int64_t SteamDelayFor(int64_t trip, int64_t uneven = 0) {
    const int64_t want = trip / 2 + (uneven * 3 > kSteamDelayRoom ? uneven * 3 : kSteamDelayRoom);
    return want < kPairDelay ? kPairDelay : want > kSteamDelayMost ? kSteamDelayMost : want;
}
inline int64_t SteamDelayNext(int64_t was, int64_t trip, int64_t passed, int64_t uneven = 0) {
    const int64_t want = SteamDelayFor(trip, uneven), by = kSteamDelayASecond * (passed < 0 ? 0 : passed > kSecond ? kSecond : passed) / kSecond;
    return want > was + by ? was + by : want < was - by ? was - by : want;
}
inline int64_t g_delay_at = 0, g_delay_for = 0;
inline void StepDelay(SteamWire* w, Line* l, int64_t now) {
    if (l->state != LineState::Open || !l->ready || !l->trip) return;
    const bool first = g_delay_for != l->opened;
    if (!first && now - g_delay_at < kSecond / 100) return;
    l->delay = first ? SteamDelayFor(l->trip) : SteamDelayNext(l->delay, l->trip, now - g_delay_at, l->uneven);
    g_delay_for = l->opened, g_delay_at = now;
    if (w) w->delay = l->delay;
    g_show.lag = FromMicro(l->delay);
}

inline void SteamStep() {
    if (!g_steam_online) return;
    const int64_t now = ToMicro(Now());
    if (!g_steam.up && !g_steam.missing && !g_steam.dead && now - g_steam.asked >= kSecond)
        if (const HMODULE lib = GetModuleHandleW(L"steam_api64.dll")) SteamCall([&] { LookForSteam(g_steam, now, &SteamFromGame, lib, GameSteamUp()); });
    if (g_steam.ready) SteamTidy(g_steam_wire, now);
}
template <class F> inline void LogSteamWire(const SteamWire& w, F log) {
    if (!w.relay_from && !w.refused) return;
    char seats[320] = "";
    int used = 0;
    for (int i = 1; i <= kSteamSeats && used >= 0; ++i)
        if (const SteamSeat& s = w.seat[i]; s.id) used += _snprintf_s(seats + used, sizeof(seats) - used, _TRUNCATE, " | seat %d: state %d, end %d, ping %d, queue %ld bytes", i, s.state, s.end, s.ping, s.queue);
    log("steam: %s%s, relay %s (state %d), sessions %d%s | dropped for the queue %ld, not taken by Steam %ld (last answer %d), to nobody %ld, from somebody without a seat %ld, of a wrong length %ld | delay now %d ms%s",
        w.refused ? "OFF: " : w.open ? "line open" : "no line", w.refused ? w.refused : "", w.relay == kSteamRelayReady ? "ready" : "NOT ready", w.relay, w.sessions, seats, w.dropped, w.unsent, w.answer, w.no_seat, w.unknown, w.too_long,
        static_cast<int>(w.delay / 1000), g_steam.dead ? " | OFF AFTER A FAULT" : "");
}
inline void LogOnline();
inline void LogSteam() {
    if (!g_log_now || !g_steam_online) return;
    if (!g_steam.up && !g_steam.missing) g_log_now("steam: not up%s (the game says %d)", g_steam.dead ? ", OFF AFTER A FAULT" : "", g_steam.why);
    LogSteamWire(g_steam_wire, g_log_now);
    LogOnline();
}

}
