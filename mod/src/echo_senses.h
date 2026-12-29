#pragma once

#include <initializer_list>
#include <intrin.h>

extern "C" IMAGE_DOS_HEADER __ImageBase;
namespace ds2coop {

constexpr uint32_t kLampVtable = 0x319E9F0;
constexpr uint32_t kEffectVtable = 0x3139E20;
constexpr uint32_t kRemovePart = 0x136E90;
constexpr int kLights = 64;

struct Light {
    Id recipe;
    int refused;
    bool told;
    LONG64 last;
};
struct Lights {
    Light light[kLights] = {};
    int count = 0, added = 0, no_room = 0, unknown = 0;
    LONG64 kept = 0;
};
inline Lights g_lights;
inline Lights* g_my_lights = &g_lights;

inline BYTE* PartWith(const BYTE* e, uint32_t vtable, const BYTE* recipe) {
    const int n = Rd<int>(e, 0xA0);
    BYTE** c = Rd<BYTE**>(e, 0xA8);
    for (int i = 0; c && i < n && i < 256; ++i)
        if (c[i] && Rd<BYTE*>(c[i], 0) == g_echo.base + vtable && Rd<BYTE*>(c[i], 0x30) == recipe) return c[i];
    return nullptr;
}
inline BYTE* PartWith(const BYTE* e, uint32_t vtable, const Id& recipe) {
    const int n = Rd<int>(e, 0xA0);
    BYTE** c = Rd<BYTE**>(e, 0xA8);
    for (int i = 0; c && i < n && i < 256; ++i)
        if (c[i] && Rd<BYTE*>(c[i], 0) == g_echo.base + vtable && Rd<BYTE*>(c[i], 0x30) && IdOf(Rd<BYTE*>(c[i], 0x30)) == recipe) return c[i];
    return nullptr;
}
inline bool IsMark(const BYTE* part) { return Rd<BYTE*>(part, 0) == g_echo.base + kMarkVtable; }
inline BYTE* LampWith(const BYTE* e, const Id& recipe) {
    const int n = Rd<int>(e, 0xA0);
    BYTE** c = Rd<BYTE**>(e, 0xA8);
    for (int i = 0; c && i < n && i < 256; ++i)
        if (c[i] && (Rd<BYTE*>(c[i], 0) == g_echo.base + kLampVtable || IsMark(c[i])) && Rd<BYTE*>(c[i], 0x30) && IdOf(Rd<BYTE*>(c[i], 0x30)) == recipe) return c[i];
    return nullptr;
}
inline uint64_t RecordLights(BYTE* e) {
    const int n = Rd<int>(e, 0xA0);
    BYTE** c = Rd<BYTE**>(e, 0xA8);
    uint64_t bits = 0;
    const LONG64 now = Clock();
    Lights& own = *g_my_lights;
    for (int i = 0; c && i < n && i < 256; ++i) {
        const bool mark = c[i] && e == g_items.my_ride && IsMark(c[i]);
        BYTE* r = c[i] && (mark || Rd<BYTE*>(c[i], 0) == g_echo.base + kLampVtable) ? Rd<BYTE*>(c[i], 0x30) : nullptr;
        const Id id = r ? Name(r) : Id{};
        if (None(id)) continue;
        int k = 0;
        while (k < own.count && !(own.light[k].recipe == id)) ++k;
        if (k == kLights) {
            for (k = 0; k < kLights && now - own.light[k].last < 30 * g_echo.freq; ++k) {}
            if (k == kLights) {
                ++g_lights.no_room;
                continue;
            }
            own.light[k] = {id, 0, false, now};
        }
        if (k == own.count) own.light[own.count++] = {id, 0, false, now};
        own.light[k].last = now;
        if (mark ? MarkIsOn(c[i]) : Rd<int>(c[i], 0x50) > 0) bits |= 1ull << k;
    }
    return bits;
}
inline const BYTE* TintFor(int slot, int id, int lamp);
inline bool PlayLights(BYTE* e, uint64_t bits, const BYTE* from, int slot, int id) {
    for (int k = 0; k < g_lights.count; ++k) {
        Light& l = g_lights.light[k];
        if (None(l.recipe)) continue;
        const bool want = bits >> k & 1;
        BYTE* part = LampWith(e, l.recipe);
        BYTE* const recipe = !part && want && l.refused < 3 ? Find(l.recipe, Kind::Lamp) : nullptr;
        if (!part && want && l.refused < 3 && !recipe && !l.told) l.told = true, ++g_lights.unknown;
        if (recipe) {
            Event("lights: adding lamp %d to his %s", k, e == g_body.entity ? "body" : "gear");
            Call<void>(kAddPart, e, recipe);
            part = LampWith(e, l.recipe);
            if (!part) ++l.refused, Event("lights: lamp %d did not appear", k);
            else if (!IsMark(part)) memcpy(part + 0x50, "\1\0\0\0", 4);
            ++g_lights.added;
            return true;
        }
        if (!part) continue;
        if (IsMark(part)) {
            BYTE own[20];
            const BYTE* mine = from && want && !g_apart ? PartWith(from, kMarkVtable, l.recipe) : nullptr;
            if (mine) MarkBytes(mine, own);
            DrawMark(e, part, !want ? nullptr : g_apart ? TintFor(slot, id, k) : mine ? own : nullptr);
            continue;
        }
        if (const BYTE* mine = from && want ? PartWith(from, kLampVtable, l.recipe) : nullptr) {
            if (memcmp(part + 0x54, mine + 0x54, 2)) memcpy(part + 0x54, mine + 0x54, 2);
            if (memcmp(part + 0x60, mine + 0x60, 0x11)) memcpy(part + 0x60, mine + 0x60, 0x11);
        }
        if (const BYTE* tint = g_apart && want ? TintFor(slot, id, k) : nullptr) {
            if (memcmp(part + 0x54, tint, 2)) memcpy(part + 0x54, tint, 2);
            if (memcmp(part + 0x60, tint + 2, 0x11)) memcpy(part + 0x60, tint + 2, 0x11);
        }
        const int on = want;
        if ((Rd<int>(part, 0x50) > 0) != want) memcpy(part + 0x50, &on, 4), Event("lights: lamp %d %s", k, want ? "on" : "off");
    }
    return false;
}
inline void KeepLights() {
    const LONG64 clock = Clock();
    if (clock - g_lights.kept < g_echo.freq && clock >= g_lights.kept) return;
    g_lights.kept = clock;
    for (int k = 0; k < g_lights.count && k < kLights; ++k)
        if (!None(g_lights.light[k].recipe)) StillUsed(g_lights.light[k].recipe);
}
inline void ForgetLights() {
    if (g_apart) {
        for (Light& l : g_lights.light) l.refused = 0, l.told = false;
        return;
    }
    memset(static_cast<void*>(g_lights.light), 0, sizeof(g_lights.light));
    g_lights.count = 0;
}

constexpr uint32_t kPlaySound = 0x1ED500;
constexpr uint32_t kStartTalk = 0x3510D0;
constexpr uint32_t kStopSoundA = 0x26A75C0, kStopSoundB = 0x26A2A10, kStopSoundC = 0x281D620;
constexpr uint32_t kSoundOver = 0x269A460;
constexpr uint32_t kGraphSound = 0x344FC10;
constexpr uint32_t kSpokenSound = 0x31311B0;
constexpr uint32_t kCameraVtable = 0x3136ED8;
constexpr int kHeardQueue = 1024, kHeardKinds = 512, kOpenLoops = 64;

enum : BYTE { kOneShot, kAnimLoop, kHandle, kVoice };
struct Heard {
    volatile LONG ready;
    BYTE kind, group, whose;
    bool spoken, allowed;
    BYTE listens;
    uint32_t flags, hash, owner;
    BYTE marks[6];
    BYTE loops, timed;
    uint32_t id4;
    float nearest, farthest;
    char name[64];
};
struct Listener {
    Heard queue[kHeardQueue] = {};
    volatile LONG written = 0, lost = 0, started = 0, stopped = 0, deaf = 0;
    volatile LONG faults = 0, fault_place = 0, fault_code = 0;
    volatile LONG64 fault_at = 0;
    LONG read = 0;
    Heard known[kHeardKinds] = {};
    int times[kHeardKinds] = {}, count = 0;
    void* volatile open[kOpenLoops] = {};
    Detour play, talk, stop_a, stop_b, stop_c, limit, over;
    volatile int state = 0;
    volatile LONG asleep = 0;
    volatile LONG contact_sounds = 0;
    volatile LONG marks_full = 0;
};
inline Listener g_ears;
void KeepSound(BYTE* wrapper, BYTE* resource, BYTE* owner, int whose, void* loop);
void KeepVoice(BYTE* resource, bool groan = false);
void EndSound(void* inst);
void FadeHis(BYTE* inst, bool lasting, const BYTE* joint = nullptr);
void ForgetHis(void* inst);
uint8_t SoundLimitHook(BYTE* fresh, BYTE** victim);

inline BYTE* Loaded(const BYTE* handle) {
    BYTE* box = handle && (Rd<uint64_t>(handle, 8) >> 59 & 1) ? Rd<BYTE*>(handle, 0) : nullptr;
    return box ? Rd<BYTE*>(box, 0x20) : nullptr;
}
inline bool ForMyEarsOnly(const char* name) {
    for (const char* start : {"sd_hud", "sd_ui", "sd_sfx_hud", "sd_sfx_camera", "sd_vibration", "sd_sfx_sam_battery", "sd_sfx_sam_jump_", "sd_sfx_jump_", "sd_sfx_vh_jump_",
                              "sd_sfx_veh_jump_", "sd_sfx_sam_mvmt_jump_double", "sd_sfx_sam_mvmt_jump_whoosh", "sd_sfx_p_ads_", "sd_sfx_rod_ads_", "sd_sfx_slow_motion_"})
        if (!strncmp(name, start, strlen(start))) return true;
    return strstr(name, "_mute_ui") || strstr(name, "_battery_") || strstr(name, "_stinger");
}
inline bool SaidByNumber(const char* name) {
    const auto digit = [](char c) { return c >= '0' && c <= '9'; };
    return (!strncmp(name, "sam_", 4) && digit(name[4])) || (!strncmp(name, "sq", 2) && digit(name[2]));
}
inline bool VoiceLike(const char* name) {
    if (SaidByNumber(name)) return true;
    return strstr(name, "_vox") || !strncmp(name, "sd_sfx_sam_mvmt_tired_", 22) || !strncmp(name, "sd_sfx_sam_idle_rest_sleep", 26);
}
inline bool GroanLike(const char* name) { return !strcmp(name, "sam_2521"); }
inline bool NotShared(const char* name) {
    for (const char* start : {"sd_sfx_bandit_", "sd_sfx_mule_", "sd_sfx_odr_bandit_"})
        if (!strncmp(name, start, strlen(start))) return true;
    return false;
}
inline bool MayCross(const char* name, bool of_thrown = false) {
    if (!name[0] || ForMyEarsOnly(name) || (!of_thrown && NotShared(name))) return false;
    return !strncmp(name, "sd_sfx_", 7) || !strncmp(name, "se_sfx_", 7) || VoiceLike(name);
}
inline bool g_thrower_known = false;
inline volatile LONG g_by_thrower = 0;
inline bool FliesWith(BYTE* inst, BYTE* owner, const BYTE* wrapper);
inline void DirectOver(void* inst);
inline bool PrepareDirect(NearPage& page);
inline bool OpenDirect();
inline void CloseDirect();
inline thread_local bool t_for_him = false;

inline bool ThrownByMe(const BYTE* e) {
    if (!g_thrower_known || Rd<const BYTE*>(e, 0) != g_echo.base + kThrownVtable) return false;
    const BYTE* const who = Rd<const BYTE*>(e, 0x358);
    return who && (who - 0x20 == g_echo.sam_entity || who - 0x20 == MyRide() || ThrownForBoth(who - 0x20));
}
inline int WhoseSound(BYTE* e) {
    for (int i = 0; e && i < 8; ++i, e = Rd<BYTE*>(e, 0x80)) {
        if (const int sat_at = WhoseMounted(e)) return sat_at;
        if (e == g_echo.sam_entity) return i ? 1 : 0;
        if (e == g_body.entity) return 2;
        if (IsMyThrown(e)) return 1;
        if (ThrownByMe(e)) return InterlockedIncrement(&g_by_thrower), 1;
        if (e == g_items.my_ride) return 1;
        for (const Piece& q : g_items.piece)
            if (q.entity == e) return 2;
    }
    return -1;
}
inline void Hear(const Heard& h) {
    const LONG at = InterlockedIncrement(&g_ears.written) - 1;
    Heard& q = g_ears.queue[at % kHeardQueue];
    if (q.ready) return void(InterlockedIncrement(&g_ears.lost));
    q = h;
    MemoryBarrier();
    q.ready = 1;
}
inline void CopyName(char* out, const char* s) {
    int i = 0;
    for (; s && i < 63 && s[i] >= 32 && s[i] < 127; ++i) out[i] = s[i];
    out[i] = 0;
}
inline bool MayCopy(BYTE* r, uint32_t flags, BYTE* e) {
    const BYTE* group = Rd<BYTE*>(r, 0x20);
    const int g = group ? group[0x21] : 0;
    char name[64];
    CopyName(name, Rd<const char*>(r, 0xB0));
    return (flags & 1) && Rd<BYTE*>(r, 0) != g_echo.base + kSpokenSound && (g < 1 || g > 3) && MayCross(name, IsMyThrown(e) || ThrownByMe(e)) && Rd<BYTE*>(e, 0) != g_echo.base + kCameraVtable;
}
inline BYTE* RideUnder(BYTE* e) {
    for (int i = 0; e && i < 8; ++i, e = Rd<BYTE*>(e, 0x80)) {
        if (e == g_echo.sam_entity || e == g_body.entity) return nullptr;
        if (IsRide(e)) return e;
    }
    return nullptr;
}
struct RideLoop {
    void* volatile inst;
    void* handle;
    BYTE* ride;
    Id sound;
    BYTE shape[0x20];
    float at[3];
    bool noted;
    BYTE who;
};
inline RideLoop g_ride_loop[64] = {};
inline SRWLOCK g_ride_lock = SRWLOCK_INIT;
inline volatile LONG g_ride_loops = 0, g_ride_full = 0;
inline void KeepRideLoop(void* inst, BYTE* ride, BYTE* owner, BYTE* sound, const BYTE* wrapper) {
    const Id named = Name(sound);
    double at[3];
    float turn[9];
    if (None(named) || !inst) return;
    Relative(ride + 0xE8, owner + 0xE8, at, turn);
    void* const handle = Rd<void*>(static_cast<BYTE*>(inst), 0x178);
    const BYTE who = static_cast<BYTE>(Rd<uint32_t>(wrapper, 0x40) & 6);
    BYTE shape[0x14];
    memcpy(shape, wrapper + 0x20, sizeof(shape));
    AcquireSRWLockExclusive(&g_ride_lock);
    RideLoop* to = nullptr;
    for (RideLoop& r : g_ride_loop)
        if (r.inst == inst || (!r.inst && !to)) to = &r;
    if (to) {
        if (to->inst && to->noted) EndSound(inst);
        to->handle = handle, to->ride = ride, to->sound = named, to->noted = false;
        memset(to->shape, 0, sizeof(to->shape)), memcpy(to->shape, shape, sizeof(shape));
        to->who = who;
        for (int i = 0; i < 3; ++i) to->at[i] = static_cast<float>(at[i]);
        to->inst = inst;
        InterlockedIncrement(&g_ride_loops);
    } else InterlockedIncrement(&g_ride_full);
    ReleaseSRWLockExclusive(&g_ride_lock);
}
inline void ForgetRideLoop(void* inst) {
    for (RideLoop& r : g_ride_loop) {
        if (r.inst != inst) continue;
        AcquireSRWLockExclusive(&g_ride_lock);
        if (r.inst == inst) {
            if (r.noted) EndSound(inst);
            r.inst = nullptr, r.noted = false;
        }
        ReleaseSRWLockExclusive(&g_ride_lock);
    }
}
constexpr int kCloseBy = 3;
inline bool CloseToSam(const BYTE* e) {
    if (!g_echo.sam_model || g_echo.s.bits0 & (1ll << 13 | 1ll << 24 | 1ll << 31)) return false;
    double far2 = 0;
    for (int i = 0; i < 3; ++i) {
        const double d = Rd<double>(e + 0xE8, i * 8) - Rd<double>(static_cast<const BYTE*>(g_echo.sam_entity) + 0xE8, i * 8);
        far2 += d * d;
    }
    return far2 < 9;
}
inline int WhoseNow(BYTE* e, const BYTE* wrapper) {
    const int whose = WhoseSound(e);
    return whose == -1 && (Rd<uint32_t>(wrapper, 0x40) & 0x20) && JustLeft(e) ? 1 : whose;
}
inline BYTE* NoteSound(BYTE* wrapper, BYTE* rep) {
    BYTE *comp = rep ? Rd<BYTE*>(rep, 0x20) : nullptr, *e = comp ? Rd<BYTE*>(comp, 0x48) : nullptr, *inst = Rd<BYTE*>(wrapper, 8);
    int whose = WhoseNow(e, wrapper);
    if (whose < 0 && e && CloseToSam(e)) whose = kCloseBy;
    if (whose < 0 || !inst) return nullptr;
    BYTE* r = Loaded(Rd<BYTE*>(inst, 0x178));
    Heard h = {};
    h.whose = static_cast<BYTE>(whose);
    h.flags = Rd<uint32_t>(wrapper, 0x40);
    h.kind = wrapper[0x100] == 1 ? kAnimLoop : h.flags & 0x20 ? kOneShot : kHandle;
    h.owner = static_cast<uint32_t>(Rd<BYTE*>(e, 0) - g_echo.base);
    if (r) {
        BYTE* group = Rd<BYTE*>(r, 0x20);
        h.spoken = Rd<BYTE*>(r, 0) == g_echo.base + kSpokenSound;
        h.group = group ? group[0x21] : 0;
        h.hash = Rd<uint32_t>(r, 0xB8);
        h.loops = r[0x74], h.timed = r[0x77], h.id4 = _byteswap_ulong(Rd<uint32_t>(r, 0x10));
        h.nearest = Rd<float>(r, 0x64), h.farthest = Rd<float>(r, 0xC0);
        CopyName(h.name, Rd<const char*>(r, 0xB0));
        h.listens = Rd<BYTE*>(r, 0) != g_echo.base + kGraphSound ? 8 : static_cast<BYTE>((Rd<int>(r, 0xD0 + 7 * 4) != -1) | (Rd<int>(r, 0xD0 + 8 * 4) != -1) << 1 | (Rd<int>(r, 0xD0 + 9 * 4) != -1) << 2);
    }
    h.allowed = r && whose != kCloseBy && MayCopy(r, h.flags, e);
    Hear(h);
    return h.allowed && whose < 2 ? r : nullptr;
}
inline bool Tracked(const void* inst) {
    for (void* volatile& o : g_ears.open)
        if (o == inst) return true;
    return false;
}
inline bool TrackLoop(void* inst) {
    if (Tracked(inst)) return true;
    for (void* volatile& o : g_ears.open)
        if (!InterlockedCompareExchangePointer(&o, inst, nullptr)) return InterlockedIncrement(&g_ears.started), true;
    InterlockedIncrement(&g_ears.lost);
    return false;
}
constexpr int kResting = 8, kPrivateRoom = 36;
inline int SamStateNow() { return g_ears.state; }
inline bool Resting() { return g_ears.state == kResting || g_ears.state == kPrivateRoom; }
inline void NoteTalk(BYTE* comp, BYTE* msg) {
    const int whose = WhoseSound(Rd<BYTE*>(comp, 0x48)), n = Rd<int>(msg, 0x80);
    BYTE* list = Rd<BYTE*>(msg, 0x88);
    for (int i = 0; whose >= 0 && list && i < n && i < 8; ++i) {
        BYTE* s = Rd<BYTE*>(list, i * 0x18);
        if (!s) continue;
        Heard h = {};
        h.kind = kVoice, h.whose = static_cast<BYTE>(whose);
        h.hash = Rd<uint32_t>(s, 0x10);
        h.marks[0] = s[0x20], h.marks[1] = s[0x30], h.marks[2] = s[0x33], h.marks[3] = s[0x34], h.marks[4] = s[0x35];
        h.marks[5] = Rd<void*>(s, 0x48) != nullptr;
        h.allowed = whose == 0 && h.marks[0] != 2;
        Hear(h);
        if (h.allowed) KeepVoice(Rd<BYTE*>(s, 0x38), !h.marks[1] && !h.marks[2] && !h.marks[3] && !h.marks[5]);
    }
}
constexpr LONG kMostListenFaults = 200, kFaultInMod = 0x80;
inline int ListenFault(const EXCEPTION_POINTERS* x, int place) {
    const BYTE* const at = static_cast<const BYTE*>(x->ExceptionRecord->ExceptionAddress);
    const bool game = at >= g_echo.base && at < g_echo.base + g_echo.size;
    const LONG64 from = at - (game ? g_echo.base : reinterpret_cast<const BYTE*>(&__ImageBase));
    const LONG code = static_cast<LONG>(x->ExceptionRecord->ExceptionCode), n = InterlockedIncrement(&g_ears.faults);
    if (n == 1) g_ears.fault_at = from, g_ears.fault_code = code, InterlockedExchange(&g_ears.fault_place, place | (game ? 0 : kFaultInMod));
    if (n >= kMostListenFaults) InterlockedExchange(&g_ears.deaf, 1);
    if (n <= 5 || n == kMostListenFaults)
        Event("FAULT %08lX at %s+%llX in: the listener for sounds, place %d, number %ld. %s", code, game ? "DS2.exe" : "the mod", from, place, n, n >= kMostListenFaults ? "Too many: it is switched off." : "Only this sound is left out.");
    return EXCEPTION_EXECUTE_HANDLER;
}
inline bool Listening() { return !g_echo.off && !g_ears.deaf && g_echo.sam_entity; }

constexpr uint32_t kByPlayer = 2, kByMe = 8;
constexpr uint32_t kByThing = 4;
inline BYTE* volatile g_his_shot[128] = {};
inline thread_local bool t_his_shot = false;
inline void EndShot(void* inst) {
    for (BYTE* volatile& s : g_his_shot)
        if (s == inst) InterlockedCompareExchangePointer(reinterpret_cast<void* volatile*>(&s), nullptr, inst);
}
inline bool MarkShot(BYTE* inst) {
    for (BYTE* volatile& s : g_his_shot)
        if (s == inst || !InterlockedCompareExchangePointer(reinterpret_cast<void* volatile*>(&s), inst, nullptr)) return true;
    return false;
}
inline void Stopped(void* inst);
inline void VolleySoundMade(BYTE* wrapper, BYTE* owner);
inline void PlaySoundHook(BYTE* wrapper, BYTE* rep) {
    const bool on = Listening() && wrapper;
    bool loop = false;
    BYTE *sound = nullptr, *owner = nullptr, *ride = nullptr, *rides = nullptr;
    bool lasts = false;
    int whose = -1;
    const bool contact = on && t_his_contact;
    if (on && !contact) __try {
            BYTE* comp = rep ? Rd<BYTE*>(rep, 0x20) : nullptr;
            owner = comp ? Rd<BYTE*>(comp, 0x48) : nullptr;
            whose = WhoseNow(owner, wrapper);
            sound = NoteSound(wrapper, rep);
            if (whose < 0) VolleySoundMade(wrapper, owner);
            ride = whose == 2 ? nullptr : RideUnder(owner);
            BYTE* const from = Rd<BYTE*>(wrapper, 8);
            const BYTE* const what = from ? Loaded(Rd<BYTE*>(from, 0x178)) : nullptr;
            lasts = wrapper[0x100] == 1 || !(Rd<uint32_t>(wrapper, 0x40) & 0x20) || (what && what[0x74]);
            if (ride && lasts) {
                BYTE* const inst = Rd<BYTE*>(wrapper, 8);
                BYTE* const its = inst ? Loaded(Rd<BYTE*>(inst, 0x178)) : nullptr;
                if (its && MayCopy(its, Rd<uint32_t>(wrapper, 0x40), owner)) Hold(its), rides = its;
                sound = nullptr;
            }
            loop = !ride && (whose == 0 || whose == 1) && lasts;
            if (sound && !loop) KeepSound(wrapper, sound, owner, whose, nullptr);
            if (sound && loop) Hold(sound);
        } __except (ListenFault(GetExceptionInformation(), 1)) {
            sound = nullptr;
        }
    const bool shot = whose == 2 && (Rd<uint32_t>(wrapper, 0x40) & (kByPlayer | kByThing)) && !(Rd<uint32_t>(wrapper, 0x40) & kByMe);
    const bool his = whose == 2 || contact;
    t_his_shot = shot, t_for_him = his;
    reinterpret_cast<void (*)(BYTE*, BYTE*)>(g_ears.play.call_original)(wrapper, rep);
    t_his_shot = false, t_for_him = false;
    if (on) __try {
            if (void* inst = Rd<void*>(wrapper, 8)) Stopped(inst);
        } __except (ListenFault(GetExceptionInformation(), 2)) {
        }
    if (his) __try {
            if (shot && Rd<BYTE*>(wrapper, 8) && !MarkShot(Rd<BYTE*>(wrapper, 8))) InterlockedIncrement(&g_ears.marks_full);
            if (contact) InterlockedIncrement(&g_ears.contact_sounds);
            t_for_him = true;
            if (BYTE* inst = Rd<BYTE*>(wrapper, 8)) FadeHis(inst, true, owner && owner == g_body.entity ? wrapper + 0x70 : nullptr);
            t_for_him = false;
        } __except (ListenFault(GetExceptionInformation(), 3)) {
            t_for_him = false;
        }
    if (rides) __try {
            KeepRideLoop(Rd<void*>(wrapper, 8), ride, owner, rides, wrapper);
            Call<void>(kRelease, rides);
        } __except (ListenFault(GetExceptionInformation(), 4)) {
        }
    if (loop) __try {
            if (void* inst = Rd<void*>(wrapper, 8); inst && TrackLoop(inst) && sound && !(whose == 1 && IsThrown(owner) && FliesWith(static_cast<BYTE*>(inst), owner, wrapper)))
                KeepSound(wrapper, sound, owner, whose, inst);
            if (sound) Call<void>(kRelease, sound);
        } __except (ListenFault(GetExceptionInformation(), 5)) {
        }
}
inline void StartTalkHook(BYTE* comp, BYTE* msg) {
    const bool fresh = Listening() && comp && msg && !msg[0x90];
    reinterpret_cast<void (*)(BYTE*, BYTE*)>(g_ears.talk.call_original)(comp, msg);
    if (fresh) __try {
            if (msg[0x90]) NoteTalk(comp, msg);
        } __except (ListenFault(GetExceptionInformation(), 6)) {
        }
}
inline void Stopped(void* inst) {
    for (void* volatile& o : g_ears.open)
        if (o == inst && InterlockedCompareExchangePointer(&o, nullptr, inst) == inst) InterlockedIncrement(&g_ears.stopped), EndSound(inst);
    ForgetRideLoop(inst);
    ForgetHis(inst);
}
inline void StopSoundHookA(void* inst, int mode) { Stopped(inst), reinterpret_cast<void (*)(void*, int)>(g_ears.stop_a.call_original)(inst, mode); }
inline void StopSoundHookB(void* inst, int mode) { Stopped(inst), reinterpret_cast<void (*)(void*, int)>(g_ears.stop_b.call_original)(inst, mode); }
inline void StopSoundHookC(void* inst, int mode) { Stopped(inst), reinterpret_cast<void (*)(void*, int)>(g_ears.stop_c.call_original)(inst, mode); }

inline void SoundOverHook(void* manager, void* inst) { Stopped(inst), DirectOver(inst), reinterpret_cast<void (*)(void*, void*)>(g_ears.over.call_original)(manager, inst); }

inline void SortSounds() {
    for (int budget = 64; budget > 0 && g_ears.read != g_ears.written; --budget, ++g_ears.read) {
        Heard& q = g_ears.queue[g_ears.read % kHeardQueue];
        if (!q.ready) return;
        int i = 0;
        while (i < g_ears.count && !(g_ears.known[i].hash == q.hash && g_ears.known[i].kind == q.kind && g_ears.known[i].whose == q.whose && g_ears.known[i].flags == q.flags)) ++i;
        if (i == g_ears.count && i < kHeardKinds) {
            static const char* const kinds[] = {"one-shot", "anim loop", "handle", "voice"};
            static const char* const who[] = {"Sam", "his gear", "THE ECHO", "SOMETHING CLOSE TO SAM"};
            g_ears.known[g_ears.count++] = q;
            if (q.kind == kVoice)
                Event("heard: %s voice %08X %s | delivery %u subtitles %u shout %u growl %u breath %u text %u", who[q.whose], q.hash, q.allowed ? "COPY" : "leave", q.marks[0],
                      q.marks[1], q.marks[2], q.marks[3], q.marks[4], q.marks[5]);
            else
                Event("heard: %s %s %08X %s | flags %X group %u%s owner %X asks who %u loops %u timed %u id %08X %s | carries %g to %g m by the game's own numbers", who[q.whose], kinds[q.kind], q.hash, q.allowed ? "COPY" : "leave", q.flags, q.group,
                      q.spoken ? " spoken" : "", q.owner, q.listens, q.loops, q.timed, q.id4, q.name, q.nearest, q.farthest);
        }
        if (i < kHeardKinds) ++g_ears.times[i];
        q.ready = 0;
    }
}

constexpr BYTE kPlayBytes[] = {0x40, 0x53, 0x41, 0x55, 0x41, 0x57, 0x48, 0x83, 0xEC, 0x30, 0x48, 0x8B, 0xD9, 0x4C, 0x8B, 0xEA};
constexpr BYTE kTalkBytes[] = {0x40, 0x55, 0x56, 0x41, 0x57, 0x48, 0x8D, 0x6C, 0x24, 0xB9, 0x48, 0x81, 0xEC, 0xE0, 0x00, 0x00};
constexpr BYTE kStopBytesA[] = {0x48, 0x89, 0x5C, 0x24, 0x08, 0x57, 0x48, 0x83, 0xEC, 0x20, 0x8B, 0xDA, 0x41, 0xB9, 0x30, 0x00};
constexpr BYTE kStopBytesB[] = {0x40, 0x53, 0x48, 0x83, 0xEC, 0x20, 0x48, 0x83, 0xB9, 0x28, 0x03, 0x00, 0x00, 0x00, 0x48, 0x8B};
constexpr BYTE kStopBytesC[] = {0x40, 0x53, 0x48, 0x83, 0xEC, 0x20, 0x48, 0x8B, 0xD9, 0x48, 0x8B, 0x89, 0x20, 0x03, 0x00, 0x00};
constexpr uint32_t kSoundLimit = 0x2693120;
constexpr BYTE kLimitBytes[] = {0x48, 0x89, 0x7C, 0x24, 0x20, 0x41, 0x56, 0x48, 0x83, 0xEC, 0x20, 0x4C, 0x8B, 0x81, 0x78, 0x01};
constexpr BYTE kOverBytes[] = {0x48, 0x89, 0x74, 0x24, 0x18, 0x57, 0x48, 0x83, 0xEC, 0x20, 0x48, 0x8B, 0xFA, 0x48, 0xC7, 0x82};
inline bool PrepareEars(NearPage& page) {
    BYTE* b = g_echo.base;
    return SameBytes(kPlaySound, kPlayBytes, 16) && SameBytes(kStartTalk, kTalkBytes, 16) && SameBytes(kStopSoundA, kStopBytesA, 16) &&
           SameBytes(kStopSoundB, kStopBytesB, 16) && SameBytes(kStopSoundC, kStopBytesC, 16) && SameBytes(kSoundLimit, kLimitBytes, 16) &&
           SameBytes(kSoundOver, kOverBytes, 16) && g_ears.over.Prepare(page, b + kSoundOver, reinterpret_cast<const void*>(&SoundOverHook), 10) &&
           g_ears.limit.Prepare(page, b + kSoundLimit, reinterpret_cast<const void*>(&SoundLimitHook), 5) &&
           g_ears.play.Prepare(page, b + kPlaySound, reinterpret_cast<const void*>(&PlaySoundHook), 6) &&
           g_ears.talk.Prepare(page, b + kStartTalk, reinterpret_cast<const void*>(&StartTalkHook), 5) &&
           g_ears.stop_a.Prepare(page, b + kStopSoundA, reinterpret_cast<const void*>(&StopSoundHookA), 5) &&
           g_ears.stop_b.Prepare(page, b + kStopSoundB, reinterpret_cast<const void*>(&StopSoundHookB), 6) &&
           g_ears.stop_c.Prepare(page, b + kStopSoundC, reinterpret_cast<const void*>(&StopSoundHookC), 6) && PrepareDirect(page) && (PreparePace(page), true);
}
inline void CloseEars() { ClosePace(), CloseDirect(), g_ears.over.Disable(), g_ears.limit.Disable(), g_ears.stop_c.Disable(), g_ears.stop_b.Disable(), g_ears.stop_a.Disable(), g_ears.talk.Disable(), g_ears.play.Disable(); }
inline bool OpenEars() {
    if (g_ears.play.Enable() && g_ears.talk.Enable() && g_ears.stop_a.Enable() && g_ears.stop_b.Enable() && g_ears.stop_c.Enable() && g_ears.limit.Enable() && g_ears.over.Enable() && OpenDirect()) return OpenPace(), true;
    return CloseEars(), false;
}

}
