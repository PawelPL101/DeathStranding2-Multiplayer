#pragma once

namespace ds2coop {

constexpr uint32_t kRoomTable = 0x32A6E38;
constexpr int kRoomState = 4, kRoomLeaves = 5, kNoStep = 0xFFFF;
constexpr int kArriveFor = 15, kArriveStarts = 3;
constexpr int kRoomLines = 60;

struct Arriving {
    bool way = false, out = false;
    LONG64 since = 0;
};
inline bool Arrives(Arriving& a, LONG64 bits, int room_step, LONG64 now) {
    constexpr LONG64 room = 1ll << 3, scene = 1ll << 6 | 1ll << 7, travels = 1ll << 13, busy = travels | 1ll << 24 | 1ll << 31;
    const LONG64 leave = bits & kLeaveBits;
    if (leave & busy) {
        a.way = a.way || (leave & travels), a.since = 0;
        return false;
    }
    if (leave & ~(room | scene)) return a = Arriving{}, false;
    if (leave & room) {
        if (room_step != kRoomLeaves) return a = Arriving{}, false;
        if (!a.out) a = Arriving{}, a.out = true;
    }
    if (!a.way && !a.out) return false;
    if (!a.since) a.since = now;
    const LONG64 took = now - a.since;
    if (took > kArriveFor * g_echo.freq || (!leave && took > kArriveStarts * g_echo.freq)) {
        if (leave & room) return false;
        return a = Arriving{}, false;
    }
    return leave != 0;
}

constexpr int kStayFor = 20;
constexpr double kStayNear = 15, kStayJump = 2;
struct Train {
    bool rode = false;
    int jumps = 0;
    double last[3] = {};
    LONG64 off = 0;
};
inline int OnTrain(bool scene, const double* at, LONG64 now) {
    static Train t;
    if (scene && ds2more::RidesTrain(at, now, g_echo.freq)) {
        t.rode = true, t.jumps = 0, t.off = now, memcpy(t.last, at, 24);
        return ds2more::g_alights = false, 1;
    }
    if (!t.rode || !scene || now - t.off > 40 * g_echo.freq) return t.rode = ds2more::g_alights = false, 0;
    if (Metres(at, t.last) > 2) ++t.jumps;
    memcpy(t.last, at, 24), ds2more::g_alights = t.jumps > 1;
    return t.jumps == 1 ? 2 : 1;
}
struct Staying {
    bool known = false, over = false;
    double from[3] = {}, last[3] = {};
    LONG64 since = 0;
};
inline bool StaysHere(Staying& s, LONG64 bits, int room_step, const double* at, LONG64 now) {
    constexpr LONG64 room = 1ll << 3, scene = 1ll << 6 | 1ll << 7;
    const LONG64 leave = bits & kLeaveBits;
    if (!at) return s = Staying{}, false;
    if (!leave) return OnTrain(false, at, now), s = Staying{}, s.known = true, memcpy(s.from, at, 24), memcpy(s.last, at, 24), false;
    if (const int train = OnTrain(!(leave & ~(room | scene)), at, now)) {
        s = Staying{}, s.known = true, memcpy(s.from, at, 24), memcpy(s.last, at, 24);
        return train == 1;
    }
    if (!s.known || s.over) return false;
    if (!s.since || (bits & 1)) s.since = now;
    const bool inside = (leave & room) && (room_step >= 3 || Metres(at, s.last) > kStayJump);
    memcpy(s.last, at, 24);
    s.over = (leave & ~(room | scene)) || inside || now - s.since > kStayFor * g_echo.freq || !(Metres(at, s.from) <= kStayNear);
    return !s.over;
}

inline int SceneKind() {
    const BYTE* const gs = Global(kGameState);
    const BYTE* const t = gs ? Rd<const BYTE*>(gs, 0x188) : nullptr;
    if (!t || Rd<int>(t, 0x10) != 6 || Rd<int>(t, 8) <= 0) return -1;
    const BYTE* const list = Rd<const BYTE*>(t, 0);
    int kind = -1;
    for (int i = 0, n = Rd<int>(t, 0xC); list && i < n && i < 64; ++i)
        if (const BYTE* const s = list + static_cast<size_t>(i) * 0x1C; Rd<uint32_t>(s, 0x18)) kind = s[0x14] == 1 || s[0x14] == 2 || kind < 0 ? s[0x14] : kind;
    return kind;
}
struct RoomWatch {
    LONG64 bits = 0, told = 0;
    int step = kNoStep, next = kNoStep, lines = 0;
};
inline Arriving g_arrive;
inline Staying g_stay;
inline RoomWatch g_room_watch;
constexpr double kRoomBehind = 20;
struct RoomBehind {
    bool in = false;
    double at[3] = {};
};
inline bool StillInRoom(RoomBehind& r, LONG64 bits, int step, const double* at) {
    if (!(bits & kLeaveBits) || !at) return r.in = false;
    if (step != kNoStep && step >= 3) return memcpy(r.at, at, 24), r.in = true;
    if (r.in && !(Metres(at, r.at) <= kRoomBehind)) r.in = false;
    return r.in;
}
inline RoomBehind g_room_behind;
inline volatile LONG g_arrive_dead = 0;
inline bool g_arrive_on = false;

inline const BYTE* RoomState() {
    const BYTE* const m = Global(kStates);
    const BYTE* const list = m && Rd<int>(m, 0x30) > kRoomState ? Rd<BYTE*>(m, 0x38) : nullptr;
    const BYTE* const s = list ? Rd<BYTE*>(list, kRoomState * 8) : nullptr;
    return s && Rd<BYTE*>(s, 0) == g_echo.base + kRoomTable ? s : nullptr;
}
inline const char* StepText(char (&out)[16], int step) {
    if (step == kNoStep) return "none";
    return _snprintf_s(out, _TRUNCATE, "%d", step), out;
}
inline void WatchRoom(RoomWatch& w, const BYTE* sam, LONG64 bits, int step, int next, LONG64 now) {
    constexpr LONG64 looked = kLeaveBits | 1ll << 32 | 1ll << 38;
    bits &= looked;
    const bool changed = bits != w.bits || step != w.step || next != w.next;
    const bool moves = (step != kNoStep && step != 3) || g_arriving;
    if (!changed && !(moves && w.lines < kRoomLines && now - w.told > g_echo.freq)) return;
    if (!bits && step == kNoStep) w.lines = 0;
    else ++w.lines;
    const BYTE* const co = Global(kAreaCoordinator);
    char is[16], will[16], place[80] = "not in the world";
    if (sam) _snprintf_s(place, _TRUNCATE, "%.1f %.1f %.1f", Rd<double>(sam, 0xE8), Rd<double>(sam, 0xF0), Rd<double>(sam, 0xF8));
    w.bits = bits, w.step = step, w.next = next, w.told = now;
    if (bits & (1ll << 6 | 1ll << 7) && *g_my_poses) {
        const float* const j = reinterpret_cast<const float*>(g_my_ring[(*g_my_poses - 1) % kRing].joints);
        Event("room: the scene is of kind %d; his root is %.1f %.1f %.1f from him, %s", SceneKind(), j[4], j[5], j[6], g_arriving ? "now" : "as it was last told");
    }
    Event("room: step %s, next %s, states %llX, region change %d (reason %d) in region %u | Sam %s | the other PC %s", StepText(is, step), StepText(will, next), bits, co ? Rd<int>(co, 0x30) : -1, co ? co[0xA0] : -1,
          co && co[0xA8] ? Rd<uint16_t>(co, 0x50) : 0u, place, g_arriving ? "sees this scene" : bits & kLeaveBits ? "does not see me" : "sees me");
}
inline void ArriveStep(const BYTE* sam) {
    const BYTE* const s = RoomState();
    const int step = s ? Rd<int>(s, 0x60) : kNoStep, next = s ? Rd<int>(s, 0x68) : kNoStep;
    const LONG64 now = Now();
    double at[3];
    if (sam) memcpy(at, sam + 0xE8, 24);
    const int kind = g_echo.s.bits0 & (1ll << 6 | 1ll << 7) ? SceneKind() : -1;
    const bool behind = StillInRoom(g_room_behind, g_echo.s.bits0, step, sam ? at : nullptr);
    const bool arrives = Arrives(g_arrive, g_echo.s.bits0, step, now) && !behind;
    bool stays = StaysHere(g_stay, g_echo.s.bits0, step, sam ? at : nullptr, now);
    if (stays && (kind == 1 || kind == 2)) stays = false, g_stay.over = true;
    g_arriving = (arrives || stays) && g_two_pcs, g_stays = stays && g_two_pcs;
    WatchRoom(g_room_watch, sam, g_echo.s.bits0, step, next, now);
}
inline void ArriveTick(const BYTE* sam) {
    if (g_echo.on_title) g_arrive = Arriving{}, g_stay = Staying{}, g_room_behind = RoomBehind{};
    g_arriving = g_stays = false;
    if (g_arrive_on) Guarded(&g_arrive_dead, "the arrival as the other PC sees it", [&] { ArriveStep(sam); });
    if (g_arrive_dead) g_arriving = g_stays = false;
}
inline void PrepareArrive() {
    static const struct { uint32_t at; BYTE n, bytes[8]; } known[] = {
        {0x13CE0B4, 7, {0xC7, 0x46, 0x60, 0xFF, 0xFF, 0x00, 0x00}},
        {0x13CE7EB, 7, {0xC7, 0x45, 0x60, 0x01, 0x00, 0x00, 0x00}},
        {0x13CE9E8, 7, {0xC7, 0x43, 0x60, 0x03, 0x00, 0x00, 0x00}},
        {0x13CEA10, 5, {0x48, 0x83, 0xEC, 0x38, 0x48}},
    };
    g_arrive_on = false;
    for (const auto& k : known)
        if (memcmp(g_echo.base + k.at, k.bytes, k.n)) return Event("room: the game's code differs at %X: the other PC does not see my arrival", k.at);
    g_arrive_on = true;
}

}
