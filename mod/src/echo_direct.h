#pragma once

namespace ds2coop {

constexpr uint32_t kSoundAt = 0xAC6F80;
constexpr uint32_t kFreeSoundAt = 0xAC71C0;
constexpr uint32_t kMoveSound = 0x270FF00;
constexpr uint32_t kFollowSound = 0x1CF4C30;
constexpr int kDirect = 192, kHisDirect = 32;
constexpr double kThingWait = 0.5;
struct DirectSite {
    uint32_t call;
    BYTE how;
};
constexpr DirectSite kDirectSites[] = {{0x2011397, 0}, {0x1FFECB4, 0}, {0x2001C27, 0}, {0x20142BE, 0}, {0x2013D96, 0}, {0x20203D6, 0}, {0x20140CD, 0},
                                       {0x20140FB, 0}, {0x1FF6F5B, 0}, {0x1FF878B, 0}, {0x1FFA99B, 0}, {0x1FEB0D1, 1}, {0x1FF100E, 1}, {0x1FE16C2, 1}};
constexpr uint32_t kOtherSites[] = {0x1F9FF3B, 0x1FA10DB, 0x1FB1329, 0x1FB499D, 0x1FB9E6F, 0x1FBA7D7, 0x1FDCFD8, 0x1FE2E01, 0x1FE2EE5, 0x1FE55C5, 0x1FE5F39, 0x1FE5F8A, 0x1FE8F22, 0x1FE8F9C};
constexpr uint32_t kMissileSite = 0x1F9FF3B, kMissileMover = 0x33AFB60;
constexpr uint32_t kMissileBlock = 0x1F9FD8A, kMissileBlockEnd = 0x1F9FF40;
constexpr uint64_t kMissileBlockSum = 0x1216EC25E2F177FCull;
constexpr double kMissileMost = 30;
struct DirectLoop {
    volatile LONG state;
    BYTE* volatile inst;
    void* handle;
    WeakPtr owner;
    BYTE made, who;
    bool refused;
    bool counted;
    BYTE shape[0x20];
    volatile LONG over;
    LONG64 since;
    SoundNote* note;
    LONG64 note_start;
    bool missile;
    LONG64 told_at;
};
struct HisDirect {
    BYTE* inst;
    int state;
    volatile LONG over;
    bool with;
    double last[3];
};
struct Direct {
    Detour make, follow;
    DirectLoop mine[kDirect] = {};
    HisDirect his[kHisDirect] = {};
    bool on = false, follow_on = false, dead_told = false, hushed = false;
    volatile bool missile_on = false;
    volatile LONG dead = 0, play_dead = 0;
    volatile LONG seen = 0, full = 0, again = 0, elsewhere = 0, following = 0;
    volatile LONG missiles = 0, missile_fault = 0;
    int missile_told = 0, missile_unshown = 0, missile_long = 0;
    volatile LONG other[ARRAYSIZE(kOtherSites)] = {};
    char other_name[ARRAYSIZE(kOtherSites)][48] = {};
    int told = 0, ended = 0, reused = 0, kept_back = 0, waited = 0, unnamed = 0;
    int started = 0, with_thing = 0, given_back = 0, lost = 0, his_full = 0, no_sound = 0;
};
inline Direct g_direct;

inline bool KeepDirect(BYTE* inst, BYTE* owner, const BYTE* wrapper, bool missile = false) {
    Direct& d = g_direct;
    for (DirectLoop& l : d.mine)
        if (l.state == 2 && l.inst == inst && !l.over) InterlockedExchange(&l.over, 1), InterlockedIncrement(&d.again);
    for (DirectLoop& l : d.mine) {
        if (l.state || InterlockedCompareExchange(&l.state, 1, 0)) continue;
        l.inst = inst, l.handle = Rd<void*>(inst, 0x178), l.made = wrapper ? 0 : 1, l.refused = false, l.counted = false, l.over = 0, l.since = 0, l.note = nullptr, l.note_start = 0;
        l.missile = missile, l.told_at = 0;
        l.who = wrapper ? static_cast<BYTE>(Rd<uint32_t>(wrapper, 0x40) & (kByPlayer | kByThing)) : 0;
        memset(l.shape, 0, sizeof(l.shape));
        if (wrapper) memcpy(l.shape, wrapper + 0x20, 0x14);
        SetWeak(&l.owner, owner);
        MemoryBarrier();
        l.state = 2;
        InterlockedIncrement(&d.seen);
        return true;
    }
    InterlockedIncrement(&d.full);
    return false;
}
inline bool FliesWith(BYTE* inst, BYTE* owner, const BYTE* wrapper) { return g_direct.on && !g_direct.dead && KeepDirect(inst, owner, wrapper); }
inline BYTE* MissileThing(const BYTE* place) {
    __try {
        const BYTE* const mover = place - 0x448;
        if (Rd<const BYTE*>(mover, 0) != g_echo.base + kMissileMover) return nullptr;
        BYTE* const thing = Rd<BYTE*>(mover, 0x428);
        return thing && thing == Rd<BYTE*>(mover, 0x48) && IsThrown(thing) ? thing : nullptr;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        g_direct.missile_on = false;
        InterlockedIncrement(&g_direct.missile_fault);
        return nullptr;
    }
}
inline void NoteSoundAt(uintptr_t back, BYTE* sound, const BYTE* place, BYTE* inst) {
    for (const DirectSite& s : kDirectSites)
        if (back == s.call + 5) return void(KeepDirect(inst, const_cast<BYTE*>(place) - 0xE8, nullptr));
    if (back == kMissileSite + 5 && g_direct.missile_on) {
        if (BYTE* const thing = MissileThing(place)) {
            if (KeepDirect(inst, thing, nullptr, true)) InterlockedIncrement(&g_direct.missiles);
            return;
        }
    }
    for (size_t i = 0; i < ARRAYSIZE(kOtherSites); ++i) {
        if (back != kOtherSites[i] + 5) continue;
        if (InterlockedIncrement(&g_direct.other[i]) == 1) {
            char name[64];
            CopyName(name, Rd<const char*>(sound, 0xB0));
            memcpy(g_direct.other_name[i], name, 47);
        }
        return;
    }
    InterlockedIncrement(&g_direct.elsewhere);
}
inline BYTE* SoundAtHook(BYTE* sound, const BYTE* place) {
    const BYTE* const came = CameFrom(g_direct.make, _ReturnAddress());
    BYTE* const inst = reinterpret_cast<BYTE* (*)(BYTE*, const BYTE*)>(g_direct.make.call_original)(sound, place);
    if (!inst || !sound || !place || g_echo.off || g_ears.deaf || g_direct.dead) return inst;
    const uintptr_t back = static_cast<uintptr_t>(came - g_echo.base);
    __try {
        NoteSoundAt(back, sound, place, inst);
    } __except (FeatureFault(GetExceptionInformation(), &g_direct.dead, "my sounds made at a place")) {
    }
    return inst;
}
inline void NoteFollowing(BYTE* comp) {
    BYTE *const inst = Rd<BYTE*>(comp, 0x50), *const owner = Rd<BYTE*>(comp, 0x48);
    if (inst && owner && KeepDirect(inst, owner, nullptr)) InterlockedIncrement(&g_direct.following);
}
inline void* FollowSoundHook(BYTE* comp, void* b, void* c, void* e) {
    void* const back = reinterpret_cast<void* (*)(BYTE*, void*, void*, void*)>(g_direct.follow.call_original)(comp, b, c, e);
    if (!comp || g_echo.off || g_ears.deaf || g_direct.dead) return back;
    __try {
        NoteFollowing(comp);
    } __except (FeatureFault(GetExceptionInformation(), &g_direct.dead, "my sounds made at a place")) {
    }
    return back;
}
inline void DirectOver(void* inst) {
    for (DirectLoop& l : g_direct.mine)
        if (l.inst == inst && l.state == 2) InterlockedExchange(&l.over, 1);
    for (HisDirect& h : g_direct.his)
        if (h.inst == inst && h.state) InterlockedExchange(&h.over, 1);
}
inline int SoundsNow(const DirectLoop& l) {
    __try {
        const BYTE* const inst = l.inst;
        if (Rd<void*>(inst, 0x178) != l.handle) return -1;
        return inst[0x180] & 4 ? 1 : 0;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return -1;
    }
}
inline SoundNote* MyNote(const DirectLoop& l) {
    SoundNote* const n = l.note;
    return n && n->state == 2 && n->sent.loop && n->inst == l.inst && n->sent.start == l.note_start && !n->sent.stop ? n : nullptr;
}
inline void EndDirectNote(DirectLoop& l) {
    if (SoundNote* const n = MyNote(l)) n->sent.stop = Clock(), n->inst = nullptr, ++g_direct.ended;
    l.note = nullptr;
}
inline void DropDirect(DirectLoop& l) {
    SetWeak(&l.owner, nullptr);
    l.inst = nullptr;
    MemoryBarrier();
    l.state = 0;
}
inline int ThingOf(const BYTE* owner) {
    if (!owner || !IsThrown(owner)) return 0;
    const Frame* const newest = NewestFrame();
    for (int i = 0; i < kPieces; ++i)
        if (const Piece& q = g_my_piece[i]; q.used && q.source == owner && q.id > 0 && (!newest || q.seen >= newest->qpc)) return q.id;
    return 0;
}
inline void TellDirect(DirectLoop& l, BYTE* sam, BYTE* owner, LONG64 now) {
    Direct& d = g_direct;
    BYTE* const its = Loaded(static_cast<const BYTE*>(l.handle));
    if (!its || !MayCopy(its, 1, owner)) return void((l.refused = true, ++d.kept_back));
    const int thing = ThingOf(owner);
    if (!thing && l.missile) {
        if (!l.since) l.since = now, ++d.waited;
        return;
    }
    if (!thing && IsThrown(owner)) {
        if (!l.since) l.since = now, ++d.waited;
        if (now - l.since < static_cast<LONG64>(kThingWait * static_cast<double>(g_echo.freq))) return;
        char held[64];
        CopyName(held, Rd<const char*>(its, 0xB0));
        if (NotShared(held)) {
            if (!l.counted) l.counted = true, InterlockedIncrement(&g_voices.thing_unnumbered);
            return;
        }
    }
    double at[3];
    float turn[9];
    Relative(sam + 0xE8, owner + 0xE8, at, turn);
    if (!(at[0] * at[0] + at[1] * at[1] + at[2] * at[2] < kThrownFar * kThrownFar)) {
        if (!l.counted) l.counted = true, InterlockedIncrement(&g_voices.thing_far);
        return;
    }
    SoundNote* n = FreeNote();
    if (!n) return;
    Identity(n->sent.joint, static_cast<float>(at[0]), static_cast<float>(at[1]), static_cast<float>(at[2]));
    memcpy(n->sent.shape, l.shape, sizeof(l.shape));
    n->sent.who = l.who, n->sent.made = l.made, n->sent.thing = thing;
    char name[64];
    CopyName(name, Rd<const char*>(its, 0xB0));
    TrackLoop(l.inst);
    KeepNote(n, its, l.inst, VoiceKind(name));
    if (n->state == 2) l.note = n, l.note_start = n->sent.start, l.told_at = now, ++d.told, d.missile_told += l.missile;
    else l.refused = true, ++d.unnamed;
    l.since = 0;
}
inline void FollowDirect(BYTE* sam) {
    Direct& d = g_direct;
    const LONG64 now = Clock();
    for (DirectLoop& l : d.mine) {
        if (l.state != 2) continue;
        if (!l.over && l.owner.target && SoundsNow(l) >= 0) continue;
        EndDirectNote(l);
        if (!l.over && l.owner.target) ++d.reused;
        DropDirect(l);
    }
    for (DirectLoop& l : d.mine) {
        BYTE* const target = l.state == 2 && !l.over ? l.owner.target : nullptr;
        if (!target) continue;
        BYTE* const owner = target - 0x20;
        int whose = -1;
        if (sam && !l.refused && SoundsNow(l) == 1) whose = WhoseSound(owner);
        if (whose != 0 && whose != 1) {
            EndDirectNote(l);
            l.since = 0;
        } else if (SoundNote* const told = MyNote(l); !told) {
            TellDirect(l, sam, owner, now);
        } else if (l.missile) {
            if (ThingOf(owner) != told->sent.thing) {
                EndDirectNote(l), ++d.missile_unshown;
            } else if (now - l.told_at > static_cast<LONG64>(kMissileMost * static_cast<double>(g_echo.freq))) {
                EndDirectNote(l), l.refused = true, ++d.missile_long;
            }
        }
    }
}

inline void FromHim(const float* seen, double* at) {
    const float* t = reinterpret_cast<const float*>(g_body.spot + 24);
    for (int i = 0; i < 3; ++i) at[i] = g_show.at[i] + seen[0] * t[i] + seen[1] * t[3 + i] + seen[2] * t[6 + i];
}
inline void ToHim(const double* at, float* seen) {
    const float* t = reinterpret_cast<const float*>(g_body.spot + 24);
    const double d[3] = {at[0] - g_show.at[0], at[1] - g_show.at[1], at[2] - g_show.at[2]};
    for (int i = 0; i < 3; ++i) seen[i] = static_cast<float>(d[0] * t[i * 3] + d[1] * t[i * 3 + 1] + d[2] * t[i * 3 + 2]);
}
inline bool ThingAt(int thing, double* at) {
    if (thing <= 0) return false;
    for (const Piece& q : g_items.piece) {
        if (!q.used || q.id != thing) continue;
        if (!q.set || !PieceAlive(q)) return false;
        for (int i = 0; i < 3; ++i) at[i] = Rd<double>(q.place, i * 8);
        return Far2(at, g_show.at) < kSoundFar * kSoundFar;
    }
    return false;
}
inline void WhereDirect(const SoundSent& s, double* at, float* seen) {
    if (ThingAt(s.thing, at)) return ToHim(at, seen);
    memcpy(seen, s.joint + 16 + 48, 12);
    FromHim(seen, at);
}
inline bool PlaysDirect(const SoundSent& s) { return (s.made || s.thing) && g_direct.on && !g_direct.play_dead; }
inline float ThingAway(const BYTE* sam, const SoundSent& s) {
    double at[3];
    float seen[3];
    if (!s.thing || !PlaysDirect(s) || !ThingAt(s.thing, at)) return SoundAway(sam, s);
    ToHim(at, seen);
    if (!(seen[0] * seen[0] + seen[1] * seen[1] + seen[2] * seen[2] > kOwnPlace * kOwnPlace)) return -1;
    return static_cast<float>(sqrt(Far2(reinterpret_cast<const double*>(sam + 0xE8), at)));
}
inline HisDirect* HisDirectOf(int id) { return id >= kDirectId && id < kDirectId + kHisDirect ? &g_direct.his[id - kDirectId] : nullptr; }
inline void HushDirect() {
    const float nothing = 0;
    for (HisDirect& h : g_direct.his) {
        if (h.state != 1 && h.state != 2) continue;
        __try {
            if (IsHis(h.inst)) memcpy(h.inst + 0x124, &nothing, 4);
        } __except (EXCEPTION_EXECUTE_HANDLER) {
        }
        ForgetHis(h.inst);
        h.state = h.state == 1 ? 3 : 0;
    }
}
inline void FreeDirect(BYTE* inst) {
    if (inst[0x180] & 4) {
        inst[0x180] &= 0xFB;
        reinterpret_cast<void (*)(BYTE*, int)>(Rd<void*>(Rd<BYTE*>(inst, 0), 0x110))(inst, 0);
    }
    Call<void>(kFreeSoundAt, inst);
}
inline void TidyDirect() {
    Direct& d = g_direct;
    if (d.play_dead) {
        if (!d.hushed) d.hushed = true, HushDirect();
        return;
    }
    const BYTE* const system = Global(kSoundSystem);
    for (HisDirect& h : d.his) {
        if (h.over && (h.state == 1 || h.state == 2)) {
            ForgetHis(h.inst), ++d.lost;
            h.state = h.state == 1 ? 3 : 0;
            continue;
        }
        if (h.state != 2 || !system || !system[0x20]) continue;
        BYTE* const inst = h.inst;
        h.inst = nullptr, h.state = 0, ++d.given_back;
        ForgetHis(inst);
        Guarded(&d.play_dead, "his sounds made at a place", [&] { FreeDirect(inst); });
    }
}
inline int StartDirect(const SoundSent& s, BYTE* sound) {
    Direct& d = g_direct;
    int id = -1;
    Guarded(&d.play_dead, "his sounds made at a place", [&] {
        HisDirect* to = nullptr;
        for (HisDirect& h : d.his)
            if (!h.state && !to) to = &h;
        if (!to) return void(++d.his_full);
        double at[3];
        float seen[3];
        const bool with = ThingAt(s.thing, at);
        WhereDirect(s, at, seen);
        BYTE* const inst = Call<BYTE*>(kSoundAt, sound, static_cast<const double*>(at));
        if (!inst) return void(++d.no_sound);
        to->inst = inst, to->over = 0, to->with = with, to->state = 1;
        if (with) memcpy(to->last, at, sizeof(to->last));
        alignas(16) BYTE joint[0x50];
        Identity(joint, seen[0], seen[1], seen[2]);
        t_for_him = true;
        reinterpret_cast<void (*)(BYTE*)>(Rd<void*>(Rd<BYTE*>(inst, 0), 0x90))(inst);
        FadeHis(inst, true, joint, false);
        t_for_him = false;
        ++d.started, d.with_thing += with;
        id = kDirectId + static_cast<int>(to - d.his);
    });
    t_for_him = false;
    return id;
}
inline void MoveDirect(int id, const SoundSent& s) {
    HisDirect* const h = HisDirectOf(id);
    if (!h || h->state != 1 || h->over) return;
    Guarded(&g_direct.play_dead, "his sounds made at a place", [&] {
        double at[3];
        float seen[3];
        if (ThingAt(s.thing, at)) h->with = true, memcpy(h->last, at, sizeof(at)), ToHim(at, seen);
        else if (h->with) memcpy(at, h->last, sizeof(at)), ToHim(at, seen);
        else WhereDirect(s, at, seen);
        Call<void>(kMoveSound, h->inst, static_cast<const double*>(at));
        MoveHis(h->inst, seen);
    });
}
inline void StopDirect(int id) {
    HisDirect* const h = HisDirectOf(id);
    if (!h) return;
    if (h->state == 3) h->inst = nullptr, h->state = 0;
    if (h->state != 1) return;
    h->state = 2;
    TidyDirect();
}
inline void DirectSounds(BYTE* sam) {
    Direct& d = g_direct;
    Guarded(&d.dead, "my sounds made at a place", [&] { FollowDirect(sam); });
    if (d.dead && !d.dead_told) {
        d.dead_told = true;
        for (DirectLoop& l : d.mine)
            if (l.state == 2) EndDirectNote(l);
    }
    TidyDirect();
}
template <class F> inline void LogDirect(F log) {
    const Direct& d = g_direct;
    char others[900] = "";
    int at = 0;
    long long calls = 0;
    for (size_t i = 0; i < ARRAYSIZE(kOtherSites); ++i) {
        const LONG times = d.other[i];
        if (!times) continue;
        calls += times;
        const int w = _snprintf_s(others + at, sizeof(others) - at, _TRUNCATE, " %X x%ld %.40s", kOtherSites[i], times, d.other_name[i]);
        if (w < 0) break;
        at += w;
    }
    log("sounds made at a place%s%s: kept in mind %ld (of 'following sound' parts %ld, the same address again %ld, no room %ld), told him %d, ended %d, used again without a word %d, not for him by name %d, "
        "waited for a thrown thing to be shown %d, no id %d, times a thing was mine by who threw it %ld | his: started %d (at the thing they fly with %d), given back %d, "
        "ended by the game itself %d, no room %d, not made %d%s | by weapon code that does not say whose %lld (not sent, next line) | from elsewhere %ld",
        !d.on ? " OFF (BYTES DIFFER)" : d.dead ? " OFF AFTER A FAULT" : "", d.on && !d.follow_on ? " ('FOLLOWING SOUND' PARTS OFF: BYTES DIFFER)" : "", d.seen, d.following, d.again, d.full, d.told, d.ended, d.reused, d.kept_back, d.waited, d.unnamed, g_by_thrower, d.started, d.with_thing,
        d.given_back, d.lost, d.his_full, d.no_sound, d.play_dead ? " HIS OFF AFTER A FAULT" : "", calls, d.elsewhere);
    if (others[0]) log("weapon code that made a sound at a place without saying whose (not sent; call, times, first sound):%s", others);
    if (d.missiles || (d.on && !d.missile_on))
        log("flight sounds of missiles%s (made by the missile's mover, call 1F9FF3B): kept in mind %ld, told him %d, ended by the mod: the recorder showed the missile no more %d, after 30 s %d",
            d.missile_on ? "" : d.missile_fault ? " OFF AFTER A FAULT (counted in the line above, not sent)" : " OFF: BYTES DIFFER (counted in the line above, not sent)", d.missiles, d.missile_told,
            d.missile_unshown, d.missile_long);
}
inline bool PrepareDirect(NearPage& page) {
    BYTE* b = g_echo.base;
    g_direct.on = g_direct.follow_on = false, g_direct.missile_on = false;
    const BYTE thrower[] = {0x48, 0x8D, 0x9F, 0x58, 0x03, 0x00, 0x00}, plus20[] = {0x48, 0x8D, 0x68, 0x20};
    g_thrower_known = !memcmp(b + 0x1FF18F6, thrower, sizeof(thrower)) && !memcmp(b + 0x1FF192C, plus20, sizeof(plus20));
    struct Known { uint32_t at; BYTE n, bytes[16]; };
    const Known known[] = {
        {kSoundAt, 16, {0x48, 0x89, 0x5C, 0x24, 0x08, 0x57, 0x48, 0x83, 0xEC, 0x30, 0x48, 0x8B, 0xFA, 0x4C, 0x8B, 0xC1}},
        {0xAC6F99, 6, {0x41, 0xB9, 0x01, 0x00, 0x00, 0x00}},
        {kFreeSoundAt, 16, {0x48, 0x85, 0xC9, 0x0F, 0x84, 0x85, 0x00, 0x00, 0x00, 0x48, 0x89, 0x4C, 0x24, 0x08, 0x53, 0x48}},
        {0xAC7228, 7, {0x80, 0xA3, 0x80, 0x01, 0x00, 0x00, 0xFB}},
        {kMoveSound, 16, {0x40, 0x53, 0x48, 0x81, 0xEC, 0xA0, 0x00, 0x00, 0x00, 0xC5, 0xFC, 0x10, 0x41, 0x20, 0xC5, 0xFB}},
        {0x2692FBF, 10, {0x24, 0xFB, 0x0C, 0x04, 0x88, 0x86, 0x80, 0x01, 0x00, 0x00}},
        {0x2011E76, 7, {0xF6, 0x81, 0x80, 0x01, 0x00, 0x00, 0x04}},
        {0x2011E82, 6, {0xFF, 0x90, 0x90, 0x00, 0x00, 0x00}},
    };
    for (const Known& k : known)
        if (memcmp(b + k.at, k.bytes, k.n)) return true;
    auto calls = [&](uint32_t at, uint32_t want) { return b[at] == 0xE8 && at + 5 + Rd<int32_t>(b, at + 1) == want; };
    if (!calls(0xAC6F9F, 0x2696990) || !calls(0xAC7086, kMoveSound) || !calls(0xAC7244, 0x2697600) || !calls(0x2011E94, kMoveSound)) return true;
    const struct { uint32_t table, start, stop; } kinds[] = {{0x344D258, 0x26A2830, kStopSoundB}, {0x34606D8, 0x2692D90, kStopSoundC}, {0x344D7F8, 0x2692D90, kStopSoundA}};
    for (const auto& k : kinds)
        if (Rd<uint64_t>(b, k.table + 0x110) - Rd<uint64_t>(b, k.table + 0x90) != static_cast<uint64_t>(k.stop) - k.start) return true;
    const BYTE add[] = {0x48, 0x81, 0xC2, 0xE8, 0x00, 0x00, 0x00}, far_e8[] = {0xE8, 0x00, 0x00, 0x00};
    for (const DirectSite& s : kDirectSites) {
        const BYTE* c = b + s.call;
        const bool part = !memcmp(c - 7, add, 7) && c[-11] == 0x48 && c[-10] == 0x8B && (c[-9] & 0xF8) == 0x50 && (c[-9] & 7) != 4 && c[-8] == 0x50;
        const bool thing = c[-7] == 0x48 && c[-6] == 0x8D && (c[-5] & 0xF8) == 0x90 && (c[-5] & 7) != 4 && !memcmp(c - 4, far_e8, 4);
        if (!calls(s.call, kSoundAt) || !(s.how ? thing : part)) return true;
    }
    g_direct.on = g_direct.make.Prepare(page, b + kSoundAt, reinterpret_cast<const void*>(&SoundAtHook), 6);
    if (!g_direct.on) return false;
    const Known missile[] = {
        {0x1F9F649, 6, {0x0F, 0x84, 0x3B, 0x07, 0x00, 0x00}},
        {0x1F9FF40, 7, {0x48, 0x89, 0x87, 0x70, 0x05, 0x00, 0x00}},
        {0x1F9FF4C, 12, {0x48, 0x8B, 0x10, 0x48, 0x8B, 0xC8, 0xFF, 0x92, 0x90, 0x00, 0x00, 0x00}},
        {0x1FA309A, 4, {0x48, 0x8B, 0x79, 0x48}},
        {0x1FA3151, 7, {0x48, 0x89, 0xBB, 0x28, 0x04, 0x00, 0x00}},
        {0x1F9F542, 7, {0x48, 0x8B, 0x8B, 0x70, 0x05, 0x00, 0x00}},
        {0x1F9F54E, 9, {0x0F, 0xB6, 0x81, 0x80, 0x01, 0x00, 0x00, 0xA8, 0x04}},
        {0x1F9F559, 10, {0x24, 0xFB, 0x33, 0xD2, 0x88, 0x81, 0x80, 0x01, 0x00, 0x00}},
        {0x1F9F56B, 7, {0x48, 0xFF, 0xA0, 0x10, 0x01, 0x00, 0x00}},
        {0x1FA320C, 13, {0x80, 0xA1, 0x80, 0x01, 0x00, 0x00, 0xFB, 0xFF, 0x90, 0x10, 0x01, 0x00, 0x00}},
    };
    uint64_t sum = 0xCBF29CE484222325ull;
    for (uint32_t at = kMissileBlock; at < kMissileBlockEnd; ++at) sum = (sum ^ b[at]) * 0x100000001B3ull;
    bool as_read = sum == kMissileBlockSum && calls(kMissileSite, kSoundAt) && calls(0x1FA3220, kFreeSoundAt) &&
                   Rd<uint64_t>(b, kMissileMover + 51 * 8) - Rd<uint64_t>(b, kMissileMover + 41 * 8) == 0x1F9F580 - 0x1F9F4E0;
    for (const Known& k : missile) as_read = as_read && !memcmp(b + k.at, k.bytes, k.n);
    g_direct.missile_on = as_read;
    const Known follows[] = {
        {kFollowSound, 16, {0x48, 0x89, 0x5C, 0x24, 0x08, 0x48, 0x89, 0x74, 0x24, 0x10, 0x57, 0x48, 0x83, 0xEC, 0x20, 0x48}},
        {0x1CF4C5E, 11, {0x41, 0xB9, 0x01, 0x00, 0x00, 0x00, 0x4C, 0x8B, 0xC3, 0x33, 0xD2}},
        {0x1CF4C6E, 4, {0x48, 0x89, 0x47, 0x50}},
        {0x1CF4C7A, 14, {0x48, 0x8B, 0x57, 0x48, 0x48, 0x8B, 0xC8, 0x48, 0x81, 0xC2, 0xE8, 0x00, 0x00, 0x00}},
        {0x1CF4CC1, 6, {0xFF, 0x90, 0x90, 0x00, 0x00, 0x00}},
        {0x1CF4BA7, 13, {0x80, 0xA1, 0x80, 0x01, 0x00, 0x00, 0xFB, 0xFF, 0x90, 0x10, 0x01, 0x00, 0x00}},
    };
    bool same = calls(0x1CF4C69, 0x2696990) && calls(0x1CF4C88, kMoveSound);
    for (const Known& k : follows) same = same && !memcmp(b + k.at, k.bytes, k.n);
    g_direct.follow_on = same && g_direct.follow.Prepare(page, b + kFollowSound, reinterpret_cast<const void*>(&FollowSoundHook), 5);
    return true;
}
inline bool OpenDirect() { return (!g_direct.on || g_direct.make.Enable()) && (!g_direct.follow_on || g_direct.follow.Enable()); }
inline void CloseDirect() {
    if (g_direct.follow_on) g_direct.follow.Disable();
    if (g_direct.on) g_direct.make.Disable();
}

}
