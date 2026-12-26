#pragma once

namespace ds2coop {

constexpr uint32_t kSameTell = 0x128C240;
constexpr uint32_t kSameNoBody = 0x12827C0;
constexpr uint32_t kSameShell = 0x13132B0;
constexpr int kSameAtOnce = 16, kSameWait = 10;
constexpr double kSameNear = 3;
constexpr uint64_t kSameOnLine = 1ull << 20, kSameOnRope = 1ull << 41;

struct SameIn {
    bool world, his;
    bool me;
    double my_at[3];
    uint64_t (*reasons)();
    LONG64 now;
};
struct SameMark { int number; BYTE* building; };
struct Same {
    bool on = false, shell_on = false;
    volatile LONG dead = 0, shell_dead = 0, late_dead = 0;
    Detour shell;
    LONG64 looked = 0, left = 0;
    bool more = false;
    volatile LONG saving = 0;
    int marks = 0;
    SameMark mark[kBuildLimit] = {};
    int own = 0, online = 0, aside = 0, loaded = 0, held = 0, coming = 0, put_aside = 0, put_back = 0, kinds[64] = {};
    int roads = 0, rails = 0, roads_his = 0, rails_his = 0;
    volatile LONG no_shell = 0, saves = 0, in_save = 0, leaks = 0;
};
inline Same g_same;

inline bool SameOnline(const BYTE* o) { return o[0x30] == 2 && Rd<uint32_t>(o, 0x70) >= kFirstNumber && !o[0x3CC]; }
inline bool SameAside(const BYTE* o) { return o[0x30] == 2 && o[0x3C8] && o[0x34] != 3; }
inline bool SameKnown(int number) {
    AcquireSRWLockShared(&g_guard.lock);
    const int at = GuardPlace(number);
    const bool known = at < g_guard.numbers && g_guard.number[at].number == number;
    ReleaseSRWLockShared(&g_guard.lock);
    return known;
}
template <class F>
inline void SameEach(BYTE* m, F f) {
    auto* const lock = reinterpret_cast<SRWLOCK*>(m + 0x60);
    AcquireSRWLockShared(lock);
    __try {
        const int count = Rd<int>(m, 0x30);
        const BYTE *names = Rd<const BYTE*>(m, 0x38), *all = Rd<const BYTE*>(m, 0x48);
        for (int i = 0; names && all && i < count && i < kBuildLimit; ++i) {
            const uint64_t name = Rd<uint64_t>(names, static_cast<size_t>(i) * 8);
            BYTE* const o = Rd<BYTE*>(all, static_cast<size_t>(name >> 41 & 0x7FFF) * 8);
            if (o && Rd<uint64_t>(o, 0x68) == name) f(o);
        }
    } __finally {
        ReleaseSRWLockShared(lock);
    }
}
inline void SameSwitch(BYTE* o, bool aside) {
    o[0x3C8] = aside, o[0x3B5] = 1;
    Call<void>(kSameTell, o);
    if (aside) Call<void>(kSameNoBody, o);
}
inline bool SameHeld(const BYTE* m, const BYTE* o, const SameIn& in, bool goes) {
    const BYTE kind = o[0x28];
    if (goes && kind == kCatapult && Rd<int>(o, 0x420) != -1) return true;
    if (goes && in.reasons && (kind == kZipline || (kBuildTwoEnds >> kind & 1))) {
        const uint64_t why = in.reasons();
        if (why != ~0ull && (why & (kind == kZipline ? kSameOnLine : kSameOnRope))) return true;
    }
    if (!in.me) return false;
    StandingSpot spot = StandingSpotOf(StandingSettings(m, kind, o[0x29]), StandingPlace(m, o));
    const float near_by = goes ? static_cast<float>(kSameNear) : 0;
    for (int i = 0; i < 2; ++i) spot.low[i] -= near_by, spot.high[i] += near_by;
    return SpotHolds(spot, in.my_at);
}
inline void SameRoads(Same& s, BYTE* o) {
    const Roads& r = g_roads;
    for (int i = 1; i < kRoads; ++i) {
        const Road& h = r.his[i];
        if (h.state != 2 || h.number != Rd<uint32_t>(o, 0x70) || h.run != r.peer || h.to != r.run) continue;
        const bool rail = o[0x28] == 0x19;
        if (h.level >= 2 && o[0x3F5] < 2) ++(rail ? s.rails_his : s.roads_his);
        if (h.level != o[0x3F5]) ++(rail ? s.rails : s.roads);
        return;
    }
}
inline void SameLook(Same& s, const Builds& b, BYTE* m, const SameIn& in) {
    static BYTE* seen[kBuildLimit];
    int n = 0;
    SameEach(m, [&](BYTE* o) { seen[n++] = o; });
    const int loaded_was = s.loaded;
    s.own = s.online = s.aside = s.loaded = s.held = s.roads = s.rails = s.roads_his = s.rails_his = 0, s.more = false;
    memset(s.kinds, 0, sizeof(s.kinds));
    s.coming = Rd<int>(m, 0x380);
    if (in.his) s.left = 0;
    else if (!s.left) s.left = in.now;
    bool going = false;
    for (const BuildGone& g : b.gone) going = going || g.number;
    const bool waits = !in.his && going && GuardReady() && in.now - s.left < g_echo.freq * kSameWait;
    int room = kSameAtOnce;
    bool freed = false;
    for (int i = 0; i < n; ++i) {
        BYTE* const o = seen[i];
        const BYTE kind = o[0x28];
        const int number = Rd<int>(o, 0x70);
        if (RoadKind(kind) && number < static_cast<int>(kFirstNumber)) SameRoads(s, o);
        if (o[0x30] == 1 && !o[0x3CC] && number >= static_cast<int>(kFirstNumber)) {
            ++s.own;
            if (kind < 64 && (!BuildKind(kind) || KindOff(kind))) ++s.kinds[kind];
        }
        if (!SameOnline(o)) continue;
        const bool aside = o[0x3C8] != 0, copy = !aside && (SameKnown(number) || MadeForHim(b, number)), wants = in.his && !copy;
        s.online += !copy;
        if (aside != wants) {
            if ((aside && waits) || SameHeld(m, o, in, wants)) ++s.held;
            else if (!room) s.more = true;
            else --room, SameSwitch(o, wants), ++(wants ? s.put_aside : s.put_back), freed = freed || wants;
        }
        s.aside += o[0x3C8] != 0, s.loaded += o[0x3C8] && o[0x34] == 3;
    }
    if (freed || s.loaded < loaded_was) {
        g_standing.near_looked = 0;
        for (StandingHeld& h : g_standing.held)
            if (h.why == 1) h.until = 0;
    }
}
inline void SameRun(Same& s, const Builds& b, BYTE* m, const SameIn& in) {
    if (!m || !in.world || s.saving) return;
    if (s.dead) {
        Guarded(&s.late_dead, "one world for both, putting back", [&] { SameEach(m, [](BYTE* o) { if (SameOnline(o) && o[0x3C8]) o[0x3C8] = 0, o[0x3B5] = 1; }); });
        return;
    }
    if (in.now - s.looked < g_echo.freq / (s.more ? 20 : 2)) return;
    s.looked = in.now;
    Guarded(&s.dead, "one world for both", [&] { SameLook(s, b, m, in); });
}

inline void SameOutOfSave(BYTE* m) {
    Same& s = g_same;
    s.marks = 0, InterlockedExchange(&s.saving, 1);
    GuardTry([&] {
        SameEach(m, [&](BYTE* o) {
            if (SameOnline(o) && o[0x3C8]) s.mark[s.marks++] = {Rd<int>(o, 0x70), o}, o[0x3C8] = 0;
        });
    });
    s.in_save = s.marks, InterlockedIncrement(&s.saves);
}
inline bool SameSetAside(const BYTE* o) {
    for (int i = 0; i < g_same.marks; ++i)
        if (g_same.mark[i].building == o) return true;
    return false;
}
inline void SameBackAfterSave(BYTE* m) {
    Same& s = g_same;
    GuardTry([&] {
        SameEach(m, [&](const BYTE* o) {
            if (SameOnline(o) && o[0x3C8]) InterlockedIncrement(&g_guard.leaks), InterlockedIncrement(&s.leaks);
        });
    });
    while (s.marks && !GuardTry([&] {
        while (s.marks) {
            const SameMark x = s.mark[--s.marks];
            if (Call<BYTE*>(kBuildFind, m, x.number) == x.building) x.building[0x3C8] = 1;
        }
    })) {}
    InterlockedExchange(&s.saving, 0);
}
constexpr int kLikeMay = 1, kLikeFixed = 4;
inline BYTE* g_same_open[kBuildLimit];
inline int g_same_opened = 0;
inline int SameLikesOpen(BYTE* list) {
    static int entry[kBuildLimit];
    int n = 0;
    g_same_opened = 0;
    BYTE* const m = Global(kBuildings);
    if (!m) return 0;
    GuardTry([&] {
        SameEach(m, [&](BYTE* o) {
            if (SameOnline(o) && (o[0x3C8] || SameSetAside(o)) && !o[0x3D9] && Rd<int>(o, 0x244)) entry[n++] = Rd<int>(o, 0x244);
        });
        if (!n) return;
        std::sort(entry, entry + n);
        BYTE* const* const all = Rd<BYTE* const*>(list, 8);
        const int count = Rd<int>(list, 0);
        for (int i = 0; all && i < count && g_same_opened < kBuildLimit; ++i) {
            BYTE* const e = all[i];
            if (!e || !std::binary_search(entry, entry + n, Rd<int>(e, 0)) || (Rd<int>(e, 0xB8) & (kLikeMay | kLikeFixed))) continue;
            g_same_open[g_same_opened++] = e;
            InterlockedOr(reinterpret_cast<volatile LONG*>(e + 0xB8), kLikeMay);
        }
    });
    return g_same_opened;
}
inline void SameLikesShut() {
    GuardTry([&] { while (g_same_opened) InterlockedAnd(reinterpret_cast<volatile LONG*>(g_same_open[--g_same_opened] + 0xB8), ~kLikeMay); });
    g_same_opened = 0;
}
inline void SameLeaves() {
    BYTE* const m = Global(kBuildings);
    if (GuardReady() || !m) return;
    static BYTE* seen[kBuildLimit];
    int n = 0;
    SameEach(m, [&](BYTE* o) { if (SameOnline(o) && o[0x3C8]) seen[n++] = o; });
    for (int i = 0; i < n; ++i) SameSwitch(seen[i], false), ++g_same.put_back;
}

inline SameIn SameInOf(const SkyIn& line, bool world, bool two) {
    SameIn in = {};
    in.world = world && line.world && !(g_echo.s.bits0 & kLeaveBits) && g_leave.phase == LeavePhase::Idle, in.now = Clock();
    in.his = in.world && two && line.guest && line.open && g_builds.on && !g_builds.dead && GuardReady() && g_owners.on && g_owners.likes.call_original;
    in.reasons = &LiftReasons;
    return in;
}
inline void SameStep(bool world) {
    if (!g_same.on) return;
    SameIn in = SameInOf(SkyInNow(world && g_echo.sam_model), world, g_two_pcs);
    if (const BYTE* const sam = in.world ? static_cast<const BYTE*>(g_echo.sam_entity) : nullptr) in.me = true, memcpy(in.my_at, sam + 0xE8, 24);
    SameRun(g_same, g_builds, Global(kBuildings), in);
}

inline bool CatapultReady() { return g_same.shell_on && !g_same.shell_dead; }
inline int CatapultShellHook(BYTE* o) {
    bool copy = false;
    __try {
        copy = !g_same.shell_dead && o[0x30] == 2 && (g_guard.no_room || SameKnown(Rd<int>(o, 0x70)));
    } __except (FeatureFault(GetExceptionInformation(), &g_same.shell_dead, "the catapult's shell")) {
    }
    if (copy) return InterlockedIncrement(&g_same.no_shell), -1;
    return reinterpret_cast<int (*)(BYTE*)>(g_same.shell.call_original)(o);
}

inline void PrepareSame(NearPage& page) {
    static const struct { uint32_t at; BYTE n, bytes[17]; } known[] = {
        {kSameTell, 10, {0x48, 0x89, 0x5C, 0x24, 0x10, 0x57, 0x48, 0x83, 0xEC, 0x20}},
        {kSameNoBody, 16, {0x40, 0x53, 0x48, 0x83, 0xEC, 0x20, 0x48, 0x8B, 0x81, 0xC8, 0x02, 0x00, 0x00, 0x48, 0x8B, 0xD9}},
        {0x128C502, 17, {0x48, 0x8B, 0xCF, 0xC6, 0x87, 0xC8, 0x03, 0x00, 0x00, 0x01, 0xC6, 0x87, 0xB5, 0x03, 0x00, 0x00, 0x01}},
        {0x128C536, 17, {0x48, 0x8B, 0xCF, 0xC6, 0x87, 0xC8, 0x03, 0x00, 0x00, 0x00, 0xC6, 0x87, 0xB5, 0x03, 0x00, 0x00, 0x01}},
        {0x1268093, 8, {0x41, 0x80, 0xBE, 0xC8, 0x03, 0x00, 0x00, 0x00}},
        {0x12680EB, 8, {0x41, 0x80, 0xBE, 0xC8, 0x03, 0x00, 0x00, 0x00}},
        {0x1283268, 7, {0x80, 0xB9, 0xC8, 0x03, 0x00, 0x00, 0x00}},
        {0x12DFC08, 7, {0x45, 0x38, 0xA6, 0xC8, 0x03, 0x00, 0x00}},
        {0x1280072, 7, {0x0F, 0xB6, 0x8F, 0xC8, 0x03, 0x00, 0x00}},
        {0x127B844, 7, {0x41, 0x88, 0x86, 0xC8, 0x03, 0x00, 0x00}},
    };
    static const struct { uint32_t at; BYTE n, bytes[17]; } catapult[] = {
        {kSameShell, 17, {0x48, 0x89, 0x5C, 0x24, 0x10, 0x56, 0x48, 0x83, 0xEC, 0x60, 0x48, 0x8D, 0x99, 0x70, 0x04, 0x00, 0x00}},
        {0x1312BEF, 7, {0x83, 0xBF, 0x20, 0x04, 0x00, 0x00, 0xFF}},
        {0x1312E3C, 11, {0x8B, 0x93, 0x20, 0x04, 0x00, 0x00, 0x83, 0xFA, 0xFF, 0x74, 0x22}},
        {0x131278E, 11, {0x8B, 0x93, 0x20, 0x04, 0x00, 0x00, 0x83, 0xFA, 0xFF, 0x74, 0x2F}},
        {0x13145DC, 5, {0x83, 0xFA, 0xFF, 0x0F, 0x84}},
        {0x1312746, 6, {0x89, 0x87, 0x30, 0x01, 0x00, 0x00}},
        {0x125E796, 6, {0x8B, 0x87, 0x30, 0x01, 0x00, 0x00}},
        {0x125ECAC, 4, {0x4C, 0xE7, 0x25, 0x01}},
    };
    Same& s = g_same;
    s.on = true, s.shell_on = false;
    for (const auto& k : known) s.on = s.on && !memcmp(g_echo.base + k.at, k.bytes, k.n);
    if (!s.on) Event("same world: the game's code differs: the guest keeps seeing other players' buildings of his own game");
    bool same = g_kinds.on;
    for (const auto& k : catapult) same = same && !memcmp(g_echo.base + k.at, k.bytes, k.n);
    s.shell.call_original = nullptr;
    if (same) same = s.shell.Prepare(page, g_echo.base + kSameShell, reinterpret_cast<const void*>(&CatapultShellHook), 10);
    if (!same) s.shell.call_original = nullptr, Event("same world: no catapults are sent: the game's code differs, or there is no room for the hook");
}
inline void OpenSame() { g_same.shell_on = g_same.shell.call_original && g_same.shell.Enable(); }
inline void CloseSame() { g_same.shell_on = false, g_same.shell.Disable(); }
inline void LogSame() {
    const Same& s = g_same;
    if (!g_log_now) return;
    g_log_now("same world%s%s: other players' buildings of my own game %d, put aside now %d (still loaded %d), I am at them, or his are still going %d, waiting in the game's list %d | put aside in all %d, back in all %d | my own %d | saves %ld: shown in the last one %ld, could not %ld",
              s.on ? "" : " (OFF, DIFFERENT CODE)", s.dead ? " (OFF AFTER A FAULT)" : "", s.online, s.aside, s.loaded, s.held, s.coming, s.put_aside, s.put_back, s.own, s.saves, s.in_save, s.leaks);
    char kinds[200] = "";
    int used = 0;
    for (int k = 0; k < 64 && used >= 0 && used < 160; ++k)
        if (s.kinds[k]) used += _snprintf_s(kinds + used, sizeof(kinds) - static_cast<size_t>(used), _TRUNCATE, " kind %X: %d,", k, s.kinds[k]);
    g_log_now("same world: my own that are not sent:%s (2 safe house, 5 catapult, E its shell, 1A boring machine) | catapults%s, copies left without a shell %ld | another level at his PC: roads %d (finished there, not here %d), monorails %d (%d)",
              kinds[0] ? kinds : " none", s.shell_dead ? " OFF AFTER A FAULT" : s.shell_on ? " are sent" : " are NOT sent", s.no_shell, s.roads, s.roads_his, s.rails, s.rails_his);
}

}
