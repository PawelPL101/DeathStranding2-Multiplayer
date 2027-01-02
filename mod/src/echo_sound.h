#pragma once

#include <nmmintrin.h>

namespace ds2coop {

constexpr uint32_t kTypeSounds = 0x41DFD70;
constexpr uint32_t kSoundSystem = 0xA1AE7A0;
constexpr uint32_t kPlayOnce = 0x1EC630;
constexpr uint32_t kMakeLoop = 0x1EC120;
constexpr uint32_t kStartLoop = 0x1EC1F0;
constexpr uint32_t kStopLoop = 0x1EC1B0;
constexpr uint32_t kSoundNumber = 0x1EBF50;
constexpr uint32_t kSoundInt = 0x1EC090;
constexpr uint32_t kRttiFloat = 0x3B507E0;
constexpr uint32_t kTypeController = 0x435EAD0;
constexpr uint32_t kSoundLocks = 0xA1AE39F;
constexpr int kNotes = 512, kMaxLoops = 48, kHisLoops = 128, kPending = 16;
constexpr float kHearing = 60;
constexpr float kFarHearing = 400;
constexpr float kOwnFull = 0.75f;
constexpr float kSmallThing = 12;
constexpr uint32_t kThreeD = 0x11;
constexpr float kVoiceFar = 150;
constexpr float kGroanFar = 20;
constexpr BYTE kSpeech = 1, kGroan = 2;
constexpr float kVoiceEdge = 2;
constexpr float kVoiceApart = 10;
constexpr float kEdge = 5;
constexpr float kOwnPlace = 5;
constexpr float kSoundFar = 512;
constexpr double kOnceRoom = 20, kOnceRate = 60;

#pragma warning(push)
#pragma warning(disable : 4324)
struct SoundSent {
    LONG64 start, stop;
    Id sound;
    bool loop;
    BYTE voice;
    BYTE who;
    BYTE made;
    int thing;
    alignas(16) BYTE joint[0x50];
    alignas(16) BYTE shape[0x20];
};
constexpr double kSoundWait = 15;
struct SoundNote {
    volatile LONG state;
    SoundSent sent;
    void* volatile inst;
    bool played;
    bool waited;
    bool missed;
    bool begun;
    int id;
    LONG64 tried;
    LONG64 barred;
    float reach;
};
#pragma warning(pop)
struct HisLoop {
    BYTE* volatile inst;
    BYTE* handle;
    float own, reach;
    float far_reach, far_full;
    float fixed;
    bool guitar;
    LONG64 born;
    bool part;
    volatile float now;
    bool timed;
    float speed, wrote;
    float at[3];
};
struct Voices {
    SoundNote note[kNotes] = {};
    HisLoop his[kHisLoops] = {};
    volatile float away = 0;
    volatile LONG faded = 0, shared = 0, guitar_told = 0;
    int far_off = 0, states = 0;
    volatile LONG kept = 0, full = 0, hint = 0;
    int waited = 0, reused = 0;
    int paused = 0;
    int played = 0, grunts = 0, loops = 0, late = 0, capped = 0, running = 0, steps = 0, unknown = 0, close = 0;
    int refused = 0;
    int left_range = 0;
    int hushed = 0;
    int own_place = 0;
    int far_heard = 0;
    volatile LONG thing_far = 0;
    volatile LONG thing_unnumbered = 0;
    volatile LONG own_faded = 0;
    int held = 0;
    int pending[kPending] = {}, pendings = 0, pending_lost = 0;
    volatile LONG his_full = 0, odd = 0;
    bool hush_told = false;
    volatile LONG hush_dead = 0;
    double budget = kOnceRoom;
    bool on = true, told = false;
    volatile LONG dead = 0;
    volatile LONG rec_dead = 0, state_dead = 0;
    LONG64 last = 0;
    float far_reach[kNotes] = {};
    Id groan[256] = {};
    volatile LONG groans = 0;
};
constexpr int kDirectId = 0x40000000;
inline bool PlaysDirect(const SoundSent& s);
inline int StartDirect(const SoundSent& s, BYTE* sound);
inline void MoveDirect(int id, const SoundSent& s);
inline void StopDirect(int id);
inline void TidyDirect();
inline float ThingAway(const BYTE* sam, const SoundSent& s);
inline int ThingOf(const BYTE* owner);
inline void DirectSounds(BYTE* sam);
template <class F> inline void LogDirect(F log);
inline Voices g_voices;
inline SoundNote* g_my_note = g_voices.note;

inline SoundNote* FreeNote() {
    const LONG from = InterlockedIncrement(&g_voices.hint);
    for (int i = 0; i < kNotes; ++i) {
        SoundNote& n = g_my_note[static_cast<ULONG>(from + i) % kNotes];
        if (n.state == 0 && InterlockedCompareExchange(&n.state, 1, 0) == 0) return &n;
    }
    InterlockedIncrement(&g_voices.full);
    return nullptr;
}
inline void Identity(BYTE* joint, float x, float y, float z) {
    const float m[16] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, x, y, z, 1};
    memset(joint, 0, 16);
    memcpy(joint + 16, m, 64);
}
inline void KeepNamed(SoundNote* n, const Id& sound, void* loop, BYTE voice) {
    SoundSent& s = n->sent;
    s.sound = sound;
    if (None(s.sound)) return void(InterlockedExchange(&n->state, 0));
    s.start = Clock(), s.stop = 0, s.loop = loop != nullptr, s.voice = voice;
    n->inst = loop, n->played = n->waited = n->missed = n->begun = false, n->id = -1, n->tried = 0, n->barred = 0, n->reach = 0;
    CheckSent(&s, sizeof(s), "sounds");
    MemoryBarrier();
    n->state = 2;
    InterlockedIncrement(&g_voices.kept);
}
inline BYTE VoiceKind(const char* name) { return !VoiceLike(name) ? 0 : GroanLike(name) ? kGroan : kSpeech; }
inline void KeepNote(SoundNote* n, BYTE* sound, void* loop, BYTE voice) { KeepNamed(n, Name(sound), loop, voice); }
inline volatile LONG g_vehicle_there = 0, g_vehicle_kept = 0;
inline bool OfVehicle(const char* name) {
    return (!strncmp(name, "sd_sfx_vh_", 10) || !strncmp(name, "sd_sfx_veh_", 11) || !strncmp(name, "sd_sfx_vehicle_", 15)) && !strstr(name, "_ride_o") && !strstr(name, "_seat_") &&
           !strstr(name, "_weapon_") && !strstr(name, "_wpn_") && !strstr(name, "_baggage_");
}
inline void KeepSound(BYTE* wrapper, BYTE* sound, BYTE* owner, int whose, void* loop) {
    if (g_voices.rec_dead) return;
    if (loop) EndSound(loop);
    char name[64];
    CopyName(name, Rd<const char*>(sound, 0xB0));
    if (g_vehicle_there && OfVehicle(name)) return void(InterlockedIncrement(&g_vehicle_kept));
    double at[3] = {};
    int thing = 0;
    if (whose != 0) {
        float turn[9];
        Relative(static_cast<BYTE*>(g_echo.sam_entity) + 0xE8, owner + 0xE8, at, turn);
        if (!(at[0] * at[0] + at[1] * at[1] + at[2] * at[2] < kThrownFar * kThrownFar)) return void(InterlockedIncrement(&g_voices.thing_far));
        thing = whose == 1 ? ThingOf(owner) : 0;
        if (!thing && IsThrown(owner) && NotShared(name)) return void(InterlockedIncrement(&g_voices.thing_unnumbered));
    }
    SoundNote* n = FreeNote();
    if (!n) return;
    if (whose == 0) memcpy(n->sent.joint, wrapper + 0x70, 0x50);
    else Identity(n->sent.joint, static_cast<float>(at[0]), static_cast<float>(at[1]), static_cast<float>(at[2]));
    memset(n->sent.shape, 0, sizeof(n->sent.shape));
    memcpy(n->sent.shape, wrapper + 0x20, 0x14);
    n->sent.who = static_cast<BYTE>(Rd<uint32_t>(wrapper, 0x40) & (kByPlayer | kByThing));
    n->sent.made = 0, n->sent.thing = thing;
    KeepNote(n, sound, loop, VoiceKind(name));
    if (loop && !Tracked(loop)) EndSound(loop);
}
inline void KeepVoice(BYTE* sound, bool groan) {
    if (!sound || g_voices.rec_dead) return;
    const BYTE* vt = Rd<BYTE*>(sound, 0);
    if (vt < g_echo.base + 0x3000000 || vt > g_echo.base + 0x3800000) return;
    SoundNote* n = FreeNote();
    if (!n) return;
    Identity(n->sent.joint, 0, 0.1f, 1.6f);
    memset(n->sent.shape, 0, sizeof(n->sent.shape));
    n->sent.who = 0;
    n->sent.made = 0, n->sent.thing = 0;
    KeepNote(n, sound, nullptr, groan ? kGroan : kSpeech);
}
inline void EndSound(void* inst) {
    for (int i = 0; i < kNotes; ++i)
        if (SoundNote& n = g_my_note[i]; n.state == 2 && n.sent.loop && n.inst == inst && !n.sent.stop) n.sent.stop = Clock(), n.inst = nullptr;
}
inline bool SameSound(const RideLoop& r) {
    __try {
        return Rd<void*>(static_cast<BYTE*>(r.inst), 0x178) == r.handle;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}
inline void NameAgain(const RideLoop& r) {
    __try {
        if (BYTE* its = r.handle ? Loaded(static_cast<BYTE*>(r.handle)) : nullptr; its && IdOf(its) == r.sound) Name(its);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
    }
}
inline bool RideSoundsThere();
inline bool RidesAlong(const BYTE* v);
inline void RideSounds(BYTE* sam) {
    InterlockedExchange(&g_vehicle_there, sam && (RideSoundsThere() || RidesAlong(Rd<const BYTE*>(sam, 0x80))));
    BYTE* const ride = sam && !RideSoundsThere() ? g_items.my_ride : nullptr;
    AcquireSRWLockExclusive(&g_ride_lock);
    if (!sam)
        for (RideLoop& r : g_ride_loop) r.noted = false;
    for (RideLoop& r : g_ride_loop) {
        void* const inst = r.inst;
        if (inst && !SameSound(r)) {
            if (r.noted) EndSound(inst);
            r.inst = nullptr, r.noted = false, ++g_voices.reused;
            continue;
        }
        if (!inst || (r.ride == ride) == r.noted) continue;
        if (r.noted) {
            EndSound(inst), r.noted = false;
            continue;
        }
        SoundNote* n = FreeNote();
        if (!n) break;
        double at[3];
        float turn[9], seat[3];
        Relative(sam + 0xE8, ride + 0xE8, at, turn);
        for (int i = 0; i < 3; ++i) seat[i] = static_cast<float>(at[i]) + r.at[0] * turn[i] + r.at[1] * turn[3 + i] + r.at[2] * turn[6 + i];
        Identity(n->sent.joint, seat[0], seat[1], seat[2]);
        memcpy(n->sent.shape, r.shape, sizeof(r.shape));
        n->sent.who = r.who;
        n->sent.made = 0, n->sent.thing = 0;
        NameAgain(r);
        KeepNamed(n, r.sound, inst, false);
        r.noted = true;
    }
    ReleaseSRWLockExclusive(&g_ride_lock);
    DirectSounds(sam);
}
inline void FreeNote(SoundNote* n) {
    n->inst = nullptr;
    MemoryBarrier();
    n->state = 0;
}
inline BYTE* HisSounds() {
    BYTE *system = Global(kSoundSystem), *comp = BodyAlive() ? static_cast<BYTE*>(FindComponent(g_body.entity, kTypeSounds)) : nullptr;
    return system && system[0x20] && comp && Rd<void*>(comp, 0x40) ? comp : nullptr;
}
inline void CopySoundNumbers(BYTE* sam) {
    const BYTE* mine = static_cast<const BYTE*>(FindComponent(sam, kTypeSounds));
    const int n = mine ? Rd<int>(mine, 0x70) : 0;
    const BYTE* list = mine ? Rd<const BYTE*>(mine, 0x78) : nullptr;
    for (int i = 0; list && i < n && i < 32; ++i) {
        const BYTE* v = list + i * 0x20;
        const char* name = Rd<const char*>(v, 0x18);
        if (!name || name[0] != 'S') continue;
        if (Rd<BYTE*>(v, 0) == g_echo.base + kRttiFloat) {
            const float value = Rd<float>(v, 8);
            if (Finite(value)) reinterpret_cast<void (*)(BYTE*, const char*, float)>(g_echo.base + kSoundNumber)(g_body.entity, name, value);
        } else {
            Call<void>(kSoundInt, static_cast<BYTE*>(g_body.entity), name, Rd<int>(v, 8));
        }
    }
}
inline bool CloseToHim() { return g_voices.away < kVoiceApart; }
inline bool IsHis(const BYTE* inst) {
    const int by = Rd<uint16_t>(inst, 0x60) & 0x31;
    if (by != 0x11 && by != 0x21 && by != 0x31) return by == 1;
    for (BYTE* volatile& s : g_his_shot)
        if (s == inst) return true;
    return false;
}
inline bool IsShot(const BYTE* sound) {
    const char* const name = sound ? Rd<const char*>(sound, 0xB0) : nullptr;
    return name && (!strncmp(name, "sd_sfx_weapon_", 14) || (!strncmp(name, "sd_sfx_wp", 9) && (strstr(name, "_fire") || strstr(name, "_shot"))));
}
inline bool MayPlayHere(const BYTE* sound, bool of_thrown = false) {
    char name[64];
    CopyName(name, Rd<const char*>(sound, 0xB0));
    return MayCross(name, of_thrown);
}
inline void MeasureHim(const BYTE* sam) { g_voices.away = static_cast<float>(sqrt(Far2(reinterpret_cast<const double*>(sam + 0xE8), g_show.at))); }
inline float PlaceAway(const BYTE* sam, const float* seen) {
    const float* t = reinterpret_cast<const float*>(g_body.spot + 24);
    double at[3];
    for (int i = 0; i < 3; ++i) at[i] = g_show.at[i] + seen[0] * t[i] + seen[1] * t[3 + i] + seen[2] * t[6 + i];
    return static_cast<float>(sqrt(Far2(reinterpret_cast<const double*>(sam + 0xE8), at)));
}
inline float SoundAway(const BYTE* sam, const BYTE* joint) {
    static const BYTE none[16] = {};
    const float* m = reinterpret_cast<const float*>(joint + 16);
    const float x = m[12], y = m[13], z = m[14];
    if (memcmp(joint, none, 16) || !(x * x + y * y + z * z > kOwnPlace * kOwnPlace)) return -1;
    if (!Finite(x) || !Finite(y) || !Finite(z)) return -1;
    return PlaceAway(sam, m + 12);
}
inline float SoundAway(const BYTE* sam, const SoundSent& s) { return SoundAway(sam, s.joint); }
inline uint32_t HisFlags(BYTE who) { return kOfMod | kThreeD | (who & (kByPlayer | kByThing)); }
inline bool KnownGroan(const Id& sound) {
    const LONG n = g_voices.groans, all = ARRAYSIZE(g_voices.groan);
    for (LONG i = 0; i < n && i < all; ++i)
        if (g_voices.groan[i] == sound) return true;
    return false;
}
inline void KnowGroan(const Id& sound) {
    if (None(sound) || KnownGroan(sound)) return;
    g_voices.groan[g_voices.groans % ARRAYSIZE(g_voices.groan)] = sound;
    MemoryBarrier();
    InterlockedIncrement(&g_voices.groans);
}
inline float Reach(const BYTE* sound) {
    const float most = sound ? Rd<float>(sound, 0xC0) : 0;
    const char* const name = sound ? Rd<const char*>(sound, 0xB0) : nullptr;
    if (name && !strncmp(name, "sd_sfx_item_pick_up", 19)) return most >= 1 && most < kSmallThing ? most : kSmallThing;
    char known[64];
    CopyName(known, name);
    const float all = GroanLike(known) || (sound && KnownGroan(IdOf(sound))) ? kGroanFar : SaidByNumber(known) ? kVoiceFar : kHearing;
    return most >= 1 && most < all ? most : all;
}
inline float ReachAt(const BYTE* sound, float* full = nullptr) {
    const float most = sound ? Rd<float>(sound, 0xC0) : 0;
    char name[64];
    CopyName(name, sound ? Rd<const char*>(sound, 0xB0) : nullptr);
    const bool by_the_game = most >= 1 && !VoiceLike(name) && strncmp(name, "sd_sfx_item_pick_up", 19) != 0;
    if (full) *full = by_the_game ? kOwnFull : 0.25f;
    return !by_the_game ? Reach(sound) : most < kFarHearing ? most : kFarHearing;
}
inline float Loudness(float away, float reach, float full = 0.25f) {
    const float near_by = reach * full;
    const float x = away <= near_by ? 1 : away >= reach ? 0 : (reach - away) / (reach - near_by);
    return x * x;
}
inline bool IsGuitar(const BYTE* sound) {
    const char* const name = sound ? Rd<const char*>(sound, 0xB0) : nullptr;
    return name && !strncmp(name, "sd_sfx_wpn_p_gtr", 16);
}
inline void FadeHis(BYTE* inst, bool lasting, const BYTE* joint, bool part) {
    BYTE* handle = Rd<BYTE*>(inst, 0x178);
    const BYTE* const its = Loaded(handle);
    float far_full = 0.25f;
    float own = Rd<float>(inst, 0x124);
    const float reach = Reach(its), far_reach = ReachAt(its, &far_full);
    if (!IsHis(inst) || !Finite(own) || own < 0 || own > 4) {
        if (t_for_him) InterlockedIncrement(&g_voices.odd);
        return;
    }
    const BYTE* const me = static_cast<const BYTE*>(g_echo.sam_entity);
    const float fixed = joint && me ? SoundAway(me, joint) : -1;
    if (fixed >= 0) InterlockedIncrement(&g_voices.own_faded);
    const float heard = fixed >= 0 ? Loudness(fixed, far_reach, far_full) : Loudness(g_voices.away, reach);
    part = part && g_loudness.on && !BrokenOnPurpose(kBreakShortLevel);
    if (part) own = 1;
    const float now = g_voices.dead ? 0 : own * heard;
    memcpy(inst + 0x124, &now, 4);
    InterlockedIncrement(&g_voices.faded);
    if (!lasting) return;
    for (HisLoop& l : g_voices.his) {
        if (InterlockedCompareExchangePointer(reinterpret_cast<void* volatile*>(&l.inst), reinterpret_cast<void*>(1), nullptr)) continue;
        l.handle = handle, l.own = own, l.reach = reach, l.far_reach = far_reach, l.far_full = far_full, l.fixed = fixed, l.part = part, l.now = now, l.timed = its && its[0x77], l.speed = l.wrote = 0, l.born = Clock(), l.guitar = IsGuitar(its);
        if (fixed >= 0) memcpy(l.at, joint + 16 + 48, 12);
        if (l.timed) PaceHis(inst, &l.speed, &l.wrote);
        MemoryBarrier();
        l.inst = inst;
        return;
    }
    InterlockedIncrement(&g_voices.his_full);
}
inline bool HisGoesWithTime(const BYTE* inst) {
    for (const HisLoop& l : g_voices.his)
        if (l.inst == inst) return l.timed && Rd<BYTE*>(inst, 0x178) == l.handle;
    return false;
}
inline bool InHis(const BYTE* inst) {
    for (const HisLoop& l : g_voices.his)
        if (l.inst == inst) return true;
    for (BYTE* volatile& s : g_his_shot)
        if (s == inst) return true;
    return false;
}
inline void HushHis() {
    const float nothing = 0;
    for (HisLoop& l : g_voices.his) {
        BYTE* inst = l.inst;
        if (inst > reinterpret_cast<BYTE*>(1) && Rd<BYTE*>(inst, 0x178) == l.handle && IsHis(inst)) l.now = nothing, memcpy(inst + 0x124, &nothing, 4);
    }
}
inline void ForgetHis(void* inst) {
    HushNoMore(inst);
    EndShot(inst);
    for (HisLoop& l : g_voices.his)
        if (l.guitar && l.inst == inst && InterlockedIncrement(&g_voices.guitar_told) <= 60) {
            char name[64];
            const BYTE* const its = Loaded(l.handle);
            CopyName(name, its ? Rd<const char*>(its, 0xB0) : nullptr);
            Event("guitar: his %s lasted %.2f s, loudness %.2f, switches %ld", name, static_cast<double>(Clock() - l.born) / static_cast<double>(g_echo.freq), Rd<float>(static_cast<BYTE*>(inst), 0x124), g_guitar.his);
        }
    for (HisLoop& l : g_voices.his) InterlockedCompareExchangePointer(reinterpret_cast<void* volatile*>(&l.inst), nullptr, inst);
}
inline void MoveHis(const BYTE* inst, const float* seen) {
    for (HisLoop& l : g_voices.his) {
        if (l.inst != inst) continue;
        memcpy(l.at, seen, 12);
        l.fixed = seen[0] * seen[0] + seen[1] * seen[1] + seen[2] * seen[2] > kOwnPlace * kOwnPlace ? 0.0f : -1.0f;
    }
}
inline void LevelHook(BYTE* inst, float step) {
    if (inst && !g_loudness.dead && !BrokenOnPurpose(kBreakShortLevel)) __try {
            const float none = 0;
            if (Hushed(inst)) memcpy(inst + 0x124, &none, 4);
            else if (Rd<uint16_t>(inst, 0x60) & 1 && Rd<float>(inst, 0x124) > 0)
                for (HisLoop& l : g_voices.his) {
                    if (l.inst != inst) continue;
                    if (!l.part) break;
                    const float now = l.now;
                    memcpy(inst + 0x124, &now, 4), InterlockedIncrement(&g_loudness.set);
                    break;
                }
        } __except (FeatureFault(GetExceptionInformation(), &g_loudness.dead, "how loud his sounds are")) {
        }
    reinterpret_cast<void (*)(BYTE*, float)>(g_loudness.hook.call_original)(inst, step);
}
constexpr BYTE kLevelBytes[] = {0x48, 0x8B, 0xC4, 0x55, 0x53, 0x56, 0x57, 0x48, 0x8D, 0x68, 0xA1, 0x48, 0x81, 0xEC, 0xE8, 0x00};
constexpr BYTE kLevelUsed[] = {0xC5, 0xF2, 0x59, 0x83, 0x24, 0x01, 0x00, 0x00}, kLevelPart[] = {0xC5, 0xFA, 0x11, 0x85, 0x24, 0x01, 0x00, 0x00};
inline void PrepareLevel(NearPage& page) {
    g_loudness.ready = SameBytes(kLevel, kLevelBytes, 16) && SameBytes(0x2693F1D, kLevelUsed, 8) && SameBytes(0x26940F7, kLevelUsed, 8) && SameBytes(0x1EF473, kLevelPart, 8) &&
                    g_loudness.hook.Prepare(page, g_echo.base + kLevel, reinterpret_cast<const void*>(&LevelHook), 7);
}
inline void OpenLevel() { g_loudness.on = g_loudness.ready && g_loudness.hook.Enable(); }
inline void CloseLevel() {
    if (g_loudness.on) g_loudness.hook.Disable(), g_loudness.on = false;
}
inline void FadeLoops() {
    for (HisLoop& l : g_voices.his) {
        BYTE* inst = l.inst;
        if (inst <= reinterpret_cast<BYTE*>(1)) continue;
        if (Rd<BYTE*>(inst, 0x178) != l.handle || !IsHis(inst)) {
            l.inst = nullptr;
            continue;
        }
        const BYTE* const me = static_cast<const BYTE*>(g_echo.sam_entity);
        const float now = l.own * (l.fixed >= 0 ? Loudness(me ? PlaceAway(me, l.at) : l.fixed, l.far_reach, l.far_full) : Loudness(g_voices.away, l.reach));
        l.now = now;
        if (!l.part) memcpy(inst + 0x124, &now, 4);
        if (l.timed) PaceHis(inst, &l.speed, &l.wrote);
    }
}
inline int CountApart(BYTE* fresh, BYTE** victim) {
    BYTE* sound = Loaded(Rd<BYTE*>(fresh, 0x178));
    if (!sound) return -1;
    const bool his = t_for_him || t_his_shot || InHis(fresh);
    const BYTE mode = sound[0x78], most = sound[0x79];
    const uint16_t soft = Rd<uint16_t>(fresh, 0x62);
    int same = 0, others = 0;
    BYTE *oldest = nullptr, *softest = nullptr;
    auto* lock = reinterpret_cast<SRWLOCK*>(((reinterpret_cast<uintptr_t>(g_echo.base) + kSoundLocks) & ~0x3Full) + (_mm_crc32_u64(0, reinterpret_cast<uintptr_t>(sound)) & 0xF) * 0x40);
    AcquireSRWLockExclusive(lock);
    __try {
        BYTE** list = Rd<BYTE**>(sound, 0xA0);
        const int n = Rd<int>(sound, 0xAC);
        for (int i = 0; list && i < n && i < 256; ++i) {
            BYTE* p = list[i];
            if (!p || p == reinterpret_cast<BYTE*>(-1) || p == fresh) continue;
            if (InHis(p) != his) {
                ++others;
                continue;
            }
            ++same;
            if (!oldest || Rd<uint64_t>(p, 0x1D0) < Rd<uint64_t>(oldest, 0x1D0)) oldest = p;
            if (!softest || Rd<uint16_t>(p, 0x62) > Rd<uint16_t>(softest, 0x62)) softest = p;
        }
    } __finally {
        ReleaseSRWLockExclusive(lock);
    }
    if (!others) return -1;
    InterlockedIncrement(&g_voices.shared);
    if (same < most) return 0;
    BYTE* out = mode == 1 ? oldest : mode == 2 && softest && Rd<uint16_t>(softest, 0x62) > soft ? softest : nullptr;
    if (!out) return 1;
    *victim = out;
    return 0;
}
inline uint8_t SoundLimitHook(BYTE* fresh, BYTE** victim) {
    int answer = -1;
    if (fresh && victim && Listening()) __try {
            answer = CountApart(fresh, victim);
        } __except (ListenFault(GetExceptionInformation(), 7)) {
            answer = -1;
        }
    return answer < 0 ? reinterpret_cast<uint8_t (*)(BYTE*, BYTE**)>(g_ears.limit.call_original)(fresh, victim) : static_cast<uint8_t>(answer);
}
inline void StopPending(BYTE* comp) {
    Voices& v = g_voices;
    for (int i = 0; comp && i < v.pendings; ++i) Call<void>(kStopLoop, comp, v.pending[i]);
    v.pendings = 0;
}
inline void StopLoops() {
    BYTE* comp = HisSounds();
    for (SoundNote& n : g_voices.note) {
        if (n.state != 2 || n.id < 0) continue;
        if (n.id >= kDirectId) StopDirect(n.id);
        else if (comp) Call<void>(kStopLoop, comp, n.id);
        n.id = -1;
    }
    for (SoundNote& n : g_voices.note) n.tried = 0;
    g_voices.running = 0;
    if (comp || !BodyAlive()) StopPending(comp);
}
inline void DropHisLoops() {
    StopLoops();
    g_voices.pendings = 0;
}
inline void EndHisNote(SoundNote& n) {
    Voices& v = g_voices;
    if (n.state == 2 && n.id >= 0) {
        if (n.id >= kDirectId) StopDirect(n.id);
        else if (BYTE* comp = HisSounds()) Call<void>(kStopLoop, comp, n.id);
        else if (BodyAlive() && v.pendings < kPending) v.pending[v.pendings++] = n.id;
        else if (BodyAlive()) ++v.pending_lost;
        if (v.running > 0) --v.running;
    }
    n.id = -1, n.state = 0;
}
inline void WearTones();
inline void WatchTerminal(const BYTE* sam, int state);
inline void ReadState(const BYTE* sam) {
    const BYTE* own = static_cast<const BYTE*>(FindComponent(const_cast<BYTE*>(sam), kTypeController));
    if (!own) return;
    const int state = Rd<int>(own, 0x7548);
    if (state != g_ears.state && g_voices.states++ < 400) Event("Sam's state: %d -> %d", g_ears.state, state);
    g_ears.state = state;
    WatchTerminal(sam, state);
}
inline void PlaySounds(BYTE* sam) {
    Voices& v = g_voices;
    const LONG64 now = Clock(), f = g_echo.freq, due = g_show.event;
    MeasureHim(sam);
    TidyDirect();
    BYTE* comp = v.on ? HisSounds() : nullptr;
    if (!comp) return;
    StopPending(comp);
    if (g_ears.deaf) {
        if (v.running) StopLoops();
        return;
    }
    v.budget += v.last ? kOnceRate * static_cast<double>(now - v.last) / static_cast<double>(f) : 0;
    if (v.budget > kOnceRoom) v.budget = kOnceRoom;
    v.last = now;
    if (v.steps++ % 4 == 0) g_apart ? WearTones() : CopySoundNumbers(sam);
    if (!g_apart) ReadState(sam);
    Moment shown;
    const Frame* const at = FindFrames(due, &shown) ? (shown.w >= 1 ? shown.b : shown.a) : nullptr;
    g_pace.his = at ? PaceOf(at->pace) : 1;
    InterlockedExchange(&g_guitar.his, at && v.away < kHearing ? at->guitar & 7 : 0), InterlockedExchange64(&g_guitar.his_at, now);
    FadeLoops();
    const bool hush = v.away < kVoiceApart || Resting();
    const LONG64 here = SyncHere(g_sync.since[kSyncLasting], true, due);
    for (SoundNote& n : v.note) {
        if (n.state != 2) continue;
        const SoundSent& s = n.sent;
        if (!s.loop) {
            if (n.played) continue;
            if (n.waited && s.start <= due && !Due(s.start)) {
                n.played = true, ++v.capped, SyncNever(kSyncOnce, kWhyMany, due, s.start, nullptr, s.sound);
                continue;
            }
            if (!Due(s.start)) {
                if (s.start <= due && !n.missed) n.played = true, ++v.late, SyncNever(kSyncOnce, kWhyLate, due, s.start, nullptr, s.sound);
                else if (s.start <= due) n.played = true, SyncNever(kSyncOnce, kWhyNotHere, due, s.start, nullptr, s.sound);
                else if (s.start > due && !(s.voice && hush)) Find(s.sound, Kind::Sound);
                continue;
            }
            if (!TimeRuns()) {
                n.played = true, ++v.paused;
                continue;
            }
            if (s.voice && hush) {
                n.played = true;
                if (v.away < kVoiceApart) ++v.close;
                else InterlockedIncrement(&g_ears.asleep);
                continue;
            }
            BYTE* const sound = Find(s.sound, Kind::Sound);
            if (!sound) {
                if (!n.missed) n.missed = true, ++v.unknown;
                continue;
            }
            n.played = true;
            if (!s.voice && !MayPlayHere(sound, s.thing != 0)) {
                ++v.refused;
                continue;
            }
            if (s.voice == kGroan) KnowGroan(s.sound);
            const float own = SoundAway(sam, s);
            if (own >= 0 ? own >= ReachAt(sound) : v.away >= Reach(sound)) {
                ++v.far_off;
                continue;
            }
            if (v.budget < 1) {
                n.played = false;
                if (!n.waited) n.waited = true, ++v.held;
                continue;
            }
            v.budget -= 1;
            SyncStarted(kSyncOnce, due, s.start, n.missed, Rd<const char*>(sound, 0xB0), s.sound);
            if (own >= 0) ++v.own_place;
            if (own >= kHearing) ++v.far_heard;
            if (!v.told) Event("sounds: playing his first one");
            ModAsks(comp, sound);
            reinterpret_cast<void (*)(BYTE*, BYTE*, uint32_t, const BYTE*, const BYTE*)>(g_echo.base + kPlayOnce)(comp, sound, HisFlags(s.who), s.joint, s.shape);
            if (!v.told) v.told = true, Event("sounds: played");
            ++(s.voice ? v.grunts : v.played);
            continue;
        }
        const LONG64 stop = s.stop;
        const bool lasts = (n.id >= 0 || s.start <= due) && (!stop || stop > due);
        float& far_reach = v.far_reach[&n - v.note];
        const float own = ThingAway(sam, s), away = own >= 0 ? own : v.away;
        const float reach = n.reach > 0 ? (own >= 0 ? far_reach : n.reach) : own >= 0 ? kFarHearing : kHearing;
        const bool quiet = s.voice && (Resting() || v.away < (n.id >= 0 ? kVoiceApart : kVoiceApart + kVoiceEdge)), heard = !quiet && away < (n.id >= 0 ? reach + kEdge : reach);
        const bool want = lasts && heard && (n.id >= 0 || TimeRuns());
        if (!heard) n.barred = due;
        if (!lasts && n.id < 0 && !n.played && !n.begun && s.start <= due && heard && stop > here && stop > n.barred)
            n.played = true, SyncNever(kSyncLasting, n.tried ? kWhyNotHere : n.waited ? kWhyMany : kWhyOver, due, s.start, nullptr, s.sound);
        if (want && n.id < 0 && v.running >= kMaxLoops && !n.played) {
            if (!n.waited) n.waited = true, ++v.waited;
        } else if (want && n.id < 0 && !n.played) {
            BYTE* const sound = Find(s.sound, Kind::Sound);
            if (sound && !s.voice && !MayPlayHere(sound, s.thing != 0)) {
                n.played = true, ++v.refused;
                continue;
            }
            if (sound && s.voice == kGroan) KnowGroan(s.sound);
            if (sound) n.reach = Reach(sound), far_reach = ReachAt(sound);
            if (sound && !(away < (own >= 0 ? far_reach : n.reach))) continue;
            n.id = !sound ? -1 : PlaysDirect(s) ? StartDirect(s, sound) : s.made ? -1 :
                   reinterpret_cast<int (*)(BYTE*, BYTE*, const BYTE*, const BYTE*, uint32_t)>(g_echo.base + kMakeLoop)(comp, sound, s.joint, s.shape, HisFlags(s.who));
            if (!sound && !n.tried) n.tried = now ? now : 1;
            if (!sound && now - n.tried < static_cast<LONG64>(kSoundWait * static_cast<double>(f))) continue;
            if (!sound) ++v.unknown;
            if (n.id < 0) {
                n.played = true;
            } else {
                if (n.id < kDirectId) ModAsks(comp, sound), Call<void>(kStartLoop, comp, n.id);
                ++v.running, ++v.loops;
                if (own >= 0) ++v.own_place;
                if (own >= kHearing) ++v.far_heard;
                if (!n.begun) n.begun = true, SyncStarted(kSyncLasting, due, SyncFrom(SyncFrom(s.start, here), n.barred), n.tried != 0, Rd<const char*>(sound, 0xB0), s.sound);
            }
        } else if (!want && n.id >= 0) {
            n.id >= kDirectId ? StopDirect(n.id) : Call<void>(kStopLoop, comp, n.id);
            n.id = -1, --v.running;
            if (!lasts) n.played = true;
            else ++(quiet ? v.hushed : v.left_range);
        } else if (n.id < 0 && !n.played && s.start > due && heard) {
            Find(s.sound, Kind::Sound);
        } else if (n.id >= kDirectId) {
            MoveDirect(n.id, s);
        }
    }
}
template <class F> inline void LogSounds(F log) {
    const Voices& v = g_voices;
    log("his sounds, more: at a place of their own: started %d (farther than 60 m from me: %d), "
        "turned down by that place %ld (the same number as started: the game hands the listener the place the mod gave) | "
        "one-shots that waited a step for room %d | with a player's mark and no place in the list of those %ld | "
        "from his contacts %ld (0: the game makes a contact's sound later and not through a sound part, so nothing of the mod turns it down) | "
        "sounds of things I threw that were not sent: %ld too far from me, %ld with an enemy's name while the thing had no number",
        v.own_place, v.far_heard, v.own_faded, v.held, g_ears.marks_full, g_ears.contact_sounds, v.thing_far, v.thing_unnumbered);
    log("how loud his sounds are%s%s: set where the game works it out %ld times | kept silent %ld (no room %ld)", g_loudness.on ? "" : " (OFF: the game's code differs)", g_loudness.dead ? " (OFF AFTER A FAULT)" : "", g_loudness.set, g_loudness.hushed, g_loudness.no_room);
    log("his sounds in slow motion: speeds changed %ld, steps of sounds with a clock of their own at his pace %ld%s", g_pace.set, g_pace.graphs,
        g_pace.dead ? " (OFF AFTER A FAULT)" : g_pace.on ? "" : " (clocks OFF, DIFFERENT CODE)");
    LogDirect(log);
}
inline void HoldLasting(LONG64 now) {
    static LONG64 last = 0;
    if (now - last < g_echo.freq) return;
    last = now;
    for (const SoundNote* list : {static_cast<const SoundNote*>(g_my_note), static_cast<const SoundNote*>(g_voices.note)})
        for (int i = 0; i < kNotes; ++i)
            if (const SoundNote& n = list[i]; n.state == 2 && n.sent.loop && !n.sent.stop) StillUsed(n.sent.sound);
}
inline void CleanSounds(bool world) {
    HoldLasting(Clock());
    const LONG64 now = Clock(), old = static_cast<LONG64>((kDelay + 2) * static_cast<double>(g_echo.freq));
    for (int i = 0; i < kNotes; ++i) {
        SoundNote& n = g_my_note[i];
        if (n.state != 2 || n.id >= 0) continue;
        const LONG64 end = n.sent.loop ? n.sent.stop : n.sent.start;
        if (!world || (end && now - end > old)) FreeNote(&n);
    }
}

}
