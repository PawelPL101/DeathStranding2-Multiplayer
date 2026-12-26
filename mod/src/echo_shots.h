#pragma once

namespace ds2coop {

constexpr uint32_t kThrowCase = 0x2029DF0;
constexpr uint32_t kCases = 0x623FA58;
constexpr uint32_t kMakeCase = 0x1FB2990;
constexpr int kCaseOrders = 16, kShells = 128;
constexpr double kCaseNear = 1.5, kCaseFar = 40;

constexpr uint32_t kCatcherHit = 0x1FE94C0;
constexpr uint32_t kBolaFlies = 0x1FE0EB0;
constexpr uint32_t kLongLine = 0x1FB57F0;
constexpr uint32_t kKeepsGlow[3] = {0x2011120, 0x2013C80, 0x2020830};

struct Shell {
    volatile LONG state;
    bool played;
    LONG64 start;
    int kind;
    float number[3];
    double at[3];
    float turn[9], speed[3], spin[3];
};
constexpr int kGlows = 64;
struct Lasting {
    volatile LONG state;
    BYTE* p;
    WeakPtr weapon;
};
struct Shots {
    Detour shell, hit, rope, line, glow[3];
    Shell his[kShells] = {};
    Lasting lasting[kGlows] = {};
    volatile LONG noted = 0, full = 0, dead = 0, hits = 0, glows = 0;
    volatile LONG glow_full = 0;
    int thrown = 0, late = 0, far_off = 0, unknown = 0;
    bool on = false;
};
inline Shots g_shots;
inline Shell* g_my_shell = g_shots.his;

inline bool IsMine(BYTE* weapon) {
    const int whose = weapon && g_echo.sam_entity ? WhoseSound(weapon) : -1;
    return whose == 0 || whose == 1;
}
inline void OrderToShell(const BYTE* o, Shell* s) {
    s->kind = Rd<int>(o, 0);
    memcpy(s->number, o + 8, 12), memcpy(s->at, o + 0x18, 24), memcpy(s->turn, o + 0x30, 36), memcpy(s->speed, o + 0x60, 12), memcpy(s->spin, o + 0x70, 12);
}
inline void ShellToOrder(const Shell& s, const double* shift, BYTE* o) {
    memset(o, 0, 0x80);
    memcpy(o, &s.kind, 4), memcpy(o + 8, s.number, 12), memcpy(o + 0x30, s.turn, 36), memcpy(o + 0x60, s.speed, 12), memcpy(o + 0x70, s.spin, 12);
    for (int i = 0; i < 3; ++i) {
        const double v = s.at[i] + shift[i];
        memcpy(o + 0x18 + i * 8, &v, 8);
    }
}
inline void NoteShell(const BYTE* weapon) {
    const BYTE* system = Global(kCases);
    if (!system) return;
    const BYTE* order = nullptr;
    for (int i = Rd<int>(system, 0x880) - 1; i >= 0 && i < kCaseOrders && !order; --i) {
        const BYTE* o = system + 0x80 + i * 0x80;
        double far2 = 0;
        for (int k = 0; k < 3; ++k) {
            const double d = Rd<double>(o, 0x18 + k * 8) - Rd<double>(weapon, 0xE8 + k * 8);
            far2 += d * d;
        }
        if (far2 < kCaseNear * kCaseNear) order = o;
    }
    if (!order) return;
    for (int i = 0; i < kShells; ++i) {
        Shell& s = g_my_shell[i];
        if (s.state || InterlockedCompareExchange(&s.state, 1, 0)) continue;
        OrderToShell(order, &s);
        s.start = Clock(), s.played = false;
        MemoryBarrier();
        s.state = 2;
        return void(InterlockedIncrement(&g_shots.noted));
    }
    InterlockedIncrement(&g_shots.full);
}
inline void ShellHook(BYTE* part, int a, uint8_t b, float* way) {
    reinterpret_cast<void (*)(BYTE*, int, uint8_t, float*)>(g_shots.shell.call_original)(part, a, b, way);
    if (!part || !Listening() || g_shots.dead) return;
    __try {
        if (BYTE* weapon = Rd<BYTE*>(part, 0x50); IsMine(weapon)) NoteShell(weapon);
    } __except (FeatureFault(GetExceptionInformation(), &g_shots.dead, "empty cases and glows")) {
    }
}
inline bool OrderCase(const BYTE* order) {
    BYTE* system = Global(kCases);
    if (!system) return false;
    auto* lock = reinterpret_cast<volatile SHORT*>(system + 0x890);
    for (int tries = 0; InterlockedExchange16(lock, 1); ++tries) {
        if (tries > 20000) return false;
        YieldProcessor();
    }
    const int n = Rd<int>(system, 0x880);
    const bool room = n >= 0 && n < kCaseOrders;
    if (room) {
        const int more = n + 1;
        memcpy(system + 0x80 + n * 0x80, order, 0x80), memcpy(system + 0x880, &more, 4);
    }
    InterlockedExchange16(lock, 0);
    return room;
}
inline bool GoodShell(const Shell& s) {
    bool ok = s.start > 0 && s.kind >= 0 && s.kind < 11;
    for (float v : s.number) ok = ok && Finite(v) && fabsf(v) < 1e4f;
    for (double v : s.at) ok = ok && v == v && fabs(v) < 1e6;
    for (float v : s.turn) ok = ok && Finite(v) && fabsf(v) < 1.1f;
    for (float v : s.speed) ok = ok && Finite(v) && fabsf(v) < 100;
    for (float v : s.spin) ok = ok && Finite(v) && fabsf(v) < 1e4f;
    return ok;
}
inline void HeardShot(const double* at, const double* shift);
inline void PlayShell(Shell& s, LONG64 moment) {
    double shift[3], far2 = 0;
    BYTE* system = Global(kCases);
    s.played = true;
    if (!system || !GoodShell(s) || s.kind >= Rd<int>(system, 0x70) || !Rd<void*>(system, 0x18 + s.kind * 8)) return void(++g_shots.unknown);
    const Id no_id = {};
    if (moment - s.start > g_echo.freq / 2) return ++g_shots.late, SyncNever(kSyncCase, kWhyLate, moment, s.start, nullptr, no_id);
    if (!ShiftAt(s.start, shift)) return ++g_shots.late, SyncNever(kSyncCase, kWhyLate, moment, s.start, nullptr, no_id);
    for (int i = 0; i < 3; ++i) {
        const double d = s.at[i] + shift[i] - Rd<double>(g_echo.sam_entity, 0xE8 + i * 8);
        far2 += d * d;
    }
    HeardShot(s.at, shift);
    if (far2 > kCaseFar * kCaseFar) return void(++g_shots.far_off);
    alignas(16) BYTE order[0x80];
    ShellToOrder(s, shift, order);
    if (OrderCase(order)) ++g_shots.thrown, SyncStarted(kSyncCase, moment, s.start, false, nullptr, no_id);
    else ++g_shots.late, SyncNever(kSyncCase, kWhyMany, moment, s.start, nullptr, no_id);
}
inline bool BulletIsMine(const BYTE* slot) { return SamFired(slot - 0x4C8); }
inline bool RopeIsMine(const BYTE* rope) { return g_echo.sam_entity && Rd<uint64_t>(rope, 0x3F0) == Rd<uint64_t>(g_echo.sam_entity, 0x320); }
inline bool LineIsMine(const BYTE* line) { return IsMine(const_cast<BYTE*>(line)); }
template <bool (*Mine)(const BYTE*)>
inline bool AskMine(const BYTE* self) {
    if (!self || !Listening() || g_shots.dead) return false;
    __try {
        return Mine(self);
    } __except (FeatureFault(GetExceptionInformation(), &g_shots.dead, "empty cases and glows")) {
        return false;
    }
}
inline void HitHook(BYTE* line, void* b, int c, void* d) {
    const bool was = t_fx_mine;
    if ((t_fx_mine = AskMine<LineIsMine>(line)) == true) InterlockedIncrement(&g_shots.hits);
    reinterpret_cast<void (*)(BYTE*, void*, int, void*)>(g_shots.hit.call_original)(line, b, c, d);
    t_fx_mine = was;
}
inline void RopeHook(BYTE* rope, void* b, void* c, void* d) {
    const bool was = t_fx_mine;
    t_fx_mine = AskMine<RopeIsMine>(rope);
    reinterpret_cast<void (*)(BYTE*, void*, void*, void*)>(g_shots.rope.call_original)(rope, b, c, d);
    t_fx_mine = was;
}
inline void LineHook(BYTE* slot, void* at, void* way, float f, void* more) {
    const bool was = t_fx_mine;
    if ((t_fx_mine = AskMine<BulletIsMine>(slot)) == true) InterlockedIncrement(&g_shots.hits);
    reinterpret_cast<void (*)(BYTE*, void*, void*, float, void*)>(g_shots.line.call_original)(slot, at, way, f, more);
    t_fx_mine = was;
}
template <int N>
inline uint64_t GlowHook(BYTE* part, float f, void* c, void* d) {
    BYTE* const was = t_fx_weapon;
    if (part && Listening() && !g_shots.dead) __try {
            t_fx_weapon = Rd<BYTE*>(part, 0x50);
        } __except (FeatureFault(GetExceptionInformation(), &g_shots.dead, "empty cases and glows")) {
        }
    const uint64_t r = reinterpret_cast<uint64_t (*)(BYTE*, float, void*, void*)>(g_shots.glow[N].call_original)(part, f, c, d);
    t_fx_weapon = was;
    return r;
}
inline void NoteLasting(BYTE* p, BYTE* weapon) {
    for (Lasting& l : g_shots.lasting) {
        if (l.state || InterlockedCompareExchange(&l.state, 1, 0)) continue;
        Hold(p);
        l.p = p;
        SetWeak(&l.weapon, weapon);
        MemoryBarrier();
        l.state = 2;
        return;
    }
    InterlockedIncrement(&g_shots.glow_full);
}
inline int LastingOf(const BYTE* p) {
    if (g_shots.dead) return 2;
    int room = -1;
    for (const Lasting& l : g_shots.lasting) {
        if (l.state == 2 && l.p == p) return 1;
        if (!l.state) room = 0;
    }
    return room;
}
inline FxNote* NoteOf(const BYTE* p) {
    for (int i = 0; i < kFx; ++i)
        if (g_my_fx[i].state >= 2 && g_my_fx[i].source == p) return &g_my_fx[i];
    return nullptr;
}
inline void FreeLasting(Lasting& l) {
    SetWeak(&l.weapon, nullptr);
    Call<void>(kRelease, l.p);
    l.p = nullptr;
    MemoryBarrier();
    l.state = 0;
}
inline bool Glows(const BYTE* p) { return (Rd<uint32_t>(p, 0x8C) & 0x100) && !p[0x245] && !p[0x31A] && (Rd<int>(p, 0x210) > 0 || Rd<int>(p, 0x220) > 0 || Rd<int>(p, 0x170) > 0); }
inline void FollowLasting(bool calm) {
    for (Lasting& l : g_shots.lasting) {
        if (l.state != 2) continue;
        FxNote* n = NoteOf(l.p);
        BYTE* const weapon = l.weapon.target ? l.weapon.target - 0x20 : nullptr;
        const int holders = static_cast<int>(Rd<uint32_t>(l.p, 8) & 0x3FFFFF) - (n ? 1 : 0);
        const bool glows = calm && weapon && holders > 1 && Glows(l.p) && IsMine(weapon);
        if (glows && !n) KeepFx(l.p, 30, l.p + 0x20), InterlockedIncrement(&g_shots.glows);
        if (!glows && n) {
            n->stop = Clock(), n->source = nullptr;
            if (n->state == 3) n->state = 2;
            Call<void>(kRelease, l.p);
        }
        if (!weapon || holders <= 1) FreeLasting(l);
    }
}
inline void RunShots(bool shown, bool all, bool gone) {
    const bool play = shown && TimeRuns();
    const LONG64 moment = g_show.event, now = Clock();
    for (Lasting& l : g_shots.lasting)
        if (gone && l.state == 2) FreeLasting(l);
    if (!gone) FollowLasting(!all);
    for (Shell& s : g_shots.his)
        if (s.state == 2 && !s.played && (all || s.start <= moment)) {
            if (play && !all) PlayShell(s, moment);
            s.played = true;
        }
    for (int i = 0; i < kShells; ++i)
        if (Shell& s = g_my_shell[i]; s.state == 2 && (all || now - s.start > 4 * g_echo.freq)) s.state = 0;
}
inline bool PrepareStreams(NearPage& page); inline bool OpenStreams(); inline void CloseStreams(); inline void LogStreams();
inline void LogShots() {
    LogStreams();
    const Shots& s = g_shots;
    if (g_log_now) g_log_now("shots%s: empty cases noted %ld, thrown out for him %d (late %d, too far %d, unknown %d) | hits of catcher, rope and long line %ld, glows %ld | no room %ld, for a glow %ld",
                              !s.on ? " OFF (BYTES DIFFER)" : s.dead ? " OFF AFTER A FAULT" : "", s.noted, s.thrown, s.late, s.far_off, s.unknown, s.hits, s.glows, s.full, s.glow_full);
}
inline bool PrepareShots(NearPage& page) {
    if (!PrepareStreams(page)) return false;
    BYTE* b = g_echo.base;
    Shots& s = g_shots;
    const BYTE shell[] = {0x4C, 0x8B, 0xDC, 0x53, 0x56, 0x57, 0x41, 0x57, 0x48, 0x81, 0xEC, 0x38, 0x01, 0x00, 0x00};
    const BYTE push[] = {0xC5, 0xFC, 0x11, 0x84, 0x08, 0x80, 0x00, 0x00, 0x00}, make[] = {0x48, 0x8D, 0x57, 0x18}, weapon[] = {0x48, 0x8B, 0x43, 0x50};
    const BYTE hit[] = {0x48, 0x89, 0x74, 0x24, 0x10, 0x57, 0x48, 0x83, 0xEC, 0x20}, rope[] = {0x4C, 0x8B, 0xDC, 0x48, 0x81, 0xEC, 0x18, 0x04, 0x00, 0x00};
    const BYTE line[] = {0x48, 0x8B, 0xC4, 0x48, 0x89, 0x58, 0x10, 0x48, 0x89, 0x70, 0x18}, slot[] = {0x48, 0x8D, 0x8F, 0xC8, 0x04, 0x00, 0x00};
    const BYTE flame[] = {0x48, 0x89, 0x5C, 0x24, 0x08, 0x48, 0x89, 0x6C, 0x24, 0x10}, shock[] = {0x40, 0x53, 0x48, 0x83, 0xEC, 0x20};
    const BYTE beam[] = {0x48, 0x89, 0x5C, 0x24, 0x18, 0x56, 0x48, 0x81, 0xEC, 0xD0, 0x00, 0x00, 0x00};
    const bool same = !memcmp(b + kThrowCase, shell, sizeof(shell)) && !memcmp(b + 0x202A2B6, push, sizeof(push)) && !memcmp(b + 0x1FB29B7, make, sizeof(make)) &&
                      !memcmp(b + 0x2029FEE, weapon, sizeof(weapon)) && !memcmp(b + kCatcherHit, hit, sizeof(hit)) && !memcmp(b + kBolaFlies, rope, sizeof(rope)) &&
                      !memcmp(b + kLongLine, line, sizeof(line)) && !memcmp(b + 0x1FBA909, slot, sizeof(slot)) && !memcmp(b + kKeepsGlow[0], flame, sizeof(flame)) &&
                      !memcmp(b + kKeepsGlow[1], shock, sizeof(shock)) && !memcmp(b + kKeepsGlow[2], beam, sizeof(beam));
    if (!same) return true;
    s.on = s.shell.Prepare(page, b + kThrowCase, reinterpret_cast<const void*>(&ShellHook), 8) && s.hit.Prepare(page, b + kCatcherHit, reinterpret_cast<const void*>(&HitHook), 5) &&
           s.rope.Prepare(page, b + kBolaFlies, reinterpret_cast<const void*>(&RopeHook), 10) && s.line.Prepare(page, b + kLongLine, reinterpret_cast<const void*>(&LineHook), 7) &&
           s.glow[0].Prepare(page, b + kKeepsGlow[0], reinterpret_cast<const void*>(&GlowHook<0>), 5) && s.glow[1].Prepare(page, b + kKeepsGlow[1], reinterpret_cast<const void*>(&GlowHook<1>), 6) &&
           s.glow[2].Prepare(page, b + kKeepsGlow[2], reinterpret_cast<const void*>(&GlowHook<2>), 5);
    return s.on;
}
inline bool OpenShots() {
    if (!OpenStreams()) return false;
    Shots& s = g_shots;
    return !s.on || (s.shell.Enable() && s.hit.Enable() && s.rope.Enable() && s.line.Enable() && s.glow[0].Enable() && s.glow[1].Enable() && s.glow[2].Enable());
}
inline void CloseShots() {
    CloseStreams();
    Shots& s = g_shots;
    if (s.on) s.glow[2].Disable(), s.glow[1].Disable(), s.glow[0].Disable(), s.line.Disable(), s.rope.Disable(), s.hit.Disable(), s.shell.Disable();
}

}
