#pragma once

constexpr int kUnheld = 6, kUnheldRides = 4;
constexpr double kUnheldNear = 25, kUnheldRideNear = 40;
constexpr double kUnheldLies = 1.5, kUnheldLongest = 15;
struct Unheld {
    WeakPtr weak;
    LONG64 loose, lies;
    uint64_t name;
    bool folds;
};
struct UnheldAll {
    Unheld is[kUnheld] = {};
    LONG64 looked = 0;
    int given = 0, count = 0;
    volatile LONG dead = 0;
    LONG ladders = 0, folded = 0, rides = 0, full = 0, unseen = 0, longest = 0;
    bool scene = false;
};
inline UnheldAll g_unheld;
inline int RidesInScene(const BYTE* sam, BYTE** out, int room);
inline void RideShown(BYTE* v, int piece, LONG64 now);

inline Unheld* UnheldFor(UnheldAll& s, BYTE* thing, LONG64 now, bool* fresh) {
    Unheld* open = nullptr;
    for (Unheld& u : s.is) {
        if (u.loose && u.weak.target == thing + 0x20) return &u;
        if (!u.loose && !open) open = &u;
    }
    if (!open) return ++s.full, nullptr;
    SetWeak(&open->weak, thing), open->loose = now, open->lies = 0, open->name = 0, open->folds = false, *fresh = true;
    return open;
}
inline void UnheldEnds(UnheldAll& s, Unheld* u, LONG64 now) {
    const LONG ms = static_cast<LONG>((now - u->loose) * 1000 / g_echo.freq);
    s.longest = ms > s.longest ? ms : s.longest;
    if (u->weak.target || u->weak.prev || u->weak.next) SetWeak(&u->weak, nullptr);
    *u = {};
}
inline bool LadderGoes(const BYTE* o) { return o[0x30] == 1 && o[0x28] == 0xA && (o[0x4F4] || o[0x4F5] || !o[0x4FC]) && Rd<BYTE*>(o, 0x38); }
inline void FindLadders(UnheldAll& s, const BYTE* sam, LONG64 now) {
    BYTE* const m = Rd<BYTE*>(g_echo.base, kLadderList);
    if (!m) return;
    const int given = Rd<int>(m, 0xB0), count = Rd<int>(m, 0x30);
    bool going = false;
    for (const Unheld& u : s.is) going = going || (u.loose && u.name && !u.lies);
    if (given == s.given && count == s.count && !going && now - s.looked < g_echo.freq / 10 && now >= s.looked) return;
    const bool first = given - s.given > 4 || given < s.given;
    s.given = given, s.count = count, s.looked = now;
    struct { BYTE* thing; uint64_t name; bool folds; } found[kUnheld];
    int n = 0;
    auto* const lock = reinterpret_cast<SRWLOCK*>(m + 0x60);
    AcquireSRWLockShared(lock);
    __try {
        const BYTE *const names = Rd<const BYTE*>(m, 0x38), *const all = Rd<const BYTE*>(m, 0x48);
        for (int i = 0; names && all && i < count && i < 0x8000 && n < kUnheld; ++i) {
            const uint64_t name = Rd<uint64_t>(names, static_cast<size_t>(i) * 8);
            const BYTE* const o = Rd<const BYTE*>(all, static_cast<size_t>(name >> 41 & 0x7FFF) * 8);
            if (o && Rd<uint64_t>(o, 0x68) == name && LadderGoes(o)) found[n++] = {Rd<BYTE*>(o, 0x38) - 0x20, name, o[0x4F4] || o[0x4F5]};
        }
    } __finally {
        ReleaseSRWLockShared(lock);
    }
    for (int i = 0; i < n; ++i) {
        if (!(Far2(reinterpret_cast<const double*>(found[i].thing + 0xE8), reinterpret_cast<const double*>(sam + 0xE8)) < kUnheldNear * kUnheldNear)) continue;
        if (first && !found[i].folds) continue;
        bool fresh = false;
        Unheld* const u = UnheldFor(s, found[i].thing, now, &fresh);
        if (!u) continue;
        if (fresh) u->name = found[i].name, u->folds = found[i].folds, ++(u->folds ? s.folded : s.ladders);
        if (found[i].folds) u->lies = 0;
    }
}
inline bool LadderLies(uint64_t name) {
    BYTE* const m = Rd<BYTE*>(g_echo.base, kLadderList);
    if (!m) return true;
    bool lies = true;
    auto* const lock = reinterpret_cast<SRWLOCK*>(m + 0x60);
    AcquireSRWLockShared(lock);
    __try {
        const BYTE* const all = Rd<const BYTE*>(m, 0x48);
        const BYTE* const o = all ? Rd<const BYTE*>(all, static_cast<size_t>(name >> 41 & 0x7FFF) * 8) : nullptr;
        lies = !o || Rd<uint64_t>(o, 0x68) != name || !LadderGoes(o);
    } __finally {
        ReleaseSRWLockShared(lock);
    }
    return lies;
}
inline void RecordUnheld(Frame* f, BYTE* sam, int* left) {
    UnheldAll& s = g_unheld;
    if (!g_two_pcs || s.dead) return;
    BYTE* const ridden = g_items.my_ride;
    Guarded(&s.dead, "ladders and vehicles that move by themselves", [&] {
        const LONG64 now = f->qpc;
        if (g_ladders.as_read) FindLadders(s, sam, now);
        const bool scene = (g_echo.s.bits0 >> 6 & 1) != 0;
        BYTE* rides[kUnheldRides];
        const int n = scene ? RidesInScene(sam, rides, kUnheldRides) : 0;
        if (scene != s.scene) s.scene = scene;
        for (int i = 0; i < n; ++i) {
            bool fresh = false;
            Unheld* const u = UnheldFor(s, rides[i], now, &fresh);
            if (fresh && s.rides++ < 12) Event("scene: a vehicle (type %d) %.1f m from my Sam is shown to the other player", Rd<int>(rides[i], 0x490), sqrt(Far2(reinterpret_cast<const double*>(rides[i] + 0xE8), reinterpret_cast<const double*>(sam + 0xE8))));
            if (u) u->lies = now;
        }
        for (Unheld& u : s.is) {
            if (!u.loose) continue;
            BYTE* const e = u.weak.target ? u.weak.target - 0x20 : nullptr;
            const bool ladder = u.name != 0;
            if (!e || !InWorld(e) || (Rd<uint64_t>(e, 0x98) >> 29 & 1) || (!ladder && (u.lies != now || e == Rd<BYTE*>(sam, 0x80))) || (ladder && now - u.loose > static_cast<LONG64>(kUnheldLongest * g_echo.freq))) {
                UnheldEnds(s, &u, now);
                continue;
            }
            if (ladder) {
                if (!LadderLies(u.name)) u.lies = 0;
                else if (!u.lies) u.lies = now;
                else if (now - u.lies > static_cast<LONG64>(kUnheldLies * g_echo.freq)) { UnheldEnds(s, &u, now); continue; }
                if (Rd<BYTE*>(e, 0x80)) continue;
            } else {
                g_items.my_ride = e;
            }
            const int own = RecordItem(f, sam, e, nullptr, u.loose);
            if (own == kNobody) ++s.unseen;
            else if (!ladder) WalkLoose(f, sam, e, own, nullptr, 1, left, u.loose), RideShown(e, g_my_piece[own].id, now);
            g_items.my_ride = ridden;
        }
    });
    g_items.my_ride = ridden;
}
inline void ForgetUnheld() {
    for (Unheld& u : g_unheld.is)
        if (u.loose) UnheldEnds(g_unheld, &u, u.loose);
}
inline void LogUnheld() {
    const UnheldAll& s = g_unheld;
    if (g_log_now) g_log_now("moving by themselves%s: ladders I put down %ld, folded up %ld, vehicles in a scene %ld | no room %ld, not to be seen %ld steps, longest %ld ms", s.dead ? " (OFF AFTER A FAULT)" : "", s.ladders, s.folded, s.rides, s.full, s.unseen, s.longest);
}
