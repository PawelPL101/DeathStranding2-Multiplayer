#pragma once

#pragma warning(push)
#pragma warning(disable : 4324)

#include <intrin.h>

namespace ds2coop {

constexpr uint32_t kPlaceImpact = 0x25C4E0;
constexpr uint32_t kStartImpact = 0x3BEA60;
constexpr uint32_t kFeedImpact = 0x3CFE10;
constexpr uint32_t kMoveImpact = 0x3BF210;
constexpr uint32_t kStopImpact = 0x3CF940;
constexpr uint32_t kSamStepPlaced = 0xE8ED0D;
constexpr uint32_t kSamStepStarted = 0xE8EDB2;
constexpr uint32_t kSamHitPlaced = 0xE898BA;
constexpr uint32_t kSamHitStarted = 0xE89A05;
constexpr uint32_t kSamWadePlaced = 0xE8DAF9;
constexpr uint32_t kSamWadeStarted = 0xE8E065;
constexpr uint32_t kSamWadeFed = 0xE8DF8A;
constexpr uint32_t kImpactManager = 0x623DFC0;
constexpr uint32_t kWaterOfMoves = 0x2BE170;
constexpr uint32_t kContactOfMoves = 0x4432B0;
constexpr uint32_t kRipple = 0x2274C80;
constexpr uint32_t kWaterWorld = 0x6F366C0;
constexpr uint32_t kWaterSystem = 0x2C6B30;
constexpr uint32_t kTypePlayerPart = 0x435EFA0;
constexpr uint32_t kOnce[] = {0x7F3E9E, 0x7F4E13, 0x7F5A51, 0x2BBA93, 0x2BB49D, 0x2BB91B, 0x123B83C};
constexpr uint32_t kNoText = 0x3B34CA0;
constexpr uint32_t kSetText = 0xA4100;
constexpr uint32_t kFreeText = 0xA38A0;
constexpr uint32_t kAddNumber = 0x80B430;
constexpr uint32_t kFreeNumbers = 0x1422B0;
constexpr uint32_t kProgramStarted = 0x1D40048;
constexpr uint32_t kWheelStarted[] = {0x1F6EB85, 0x1F7033E, 0x1F6EE7F, 0x1F6FB84};
constexpr uint32_t kPunchHit = 0x992342;
constexpr int kSteps = 2048, kWades = 32, kNumbers = 8, kNumberNames = 32, kContactKinds = 96;

enum : BYTE { kNone, kStep, kSplash, kWade, kOneTime, kLasting, kRipples, kKindsOfStep };
inline bool Lasts(BYTE kind) { return kind == kWade || kind == kLasting; }
struct Step {
    LONG64 qpc;
    float pos[4], normal[4], dir[4];
    Id foot, ground;
    uint32_t key;
    BYTE kinds[12];
    float move[4];
    BYTE force[16];
    BYTE marks[7];
    BYTE kind;
    bool played, fresh;
    int numbers;
    BYTE name[kNumbers];
    uint64_t value[kNumbers];
    alignas(16) BYTE raw[0xE0];
};
struct ContactKind {
    volatile LONG particles, from, seen;
};
struct Wade {
    uint32_t key;
    BYTE* mine;
    LONG64 fed;
    LONG at;
    LONG64 qpc;
    bool moved;
};
struct Steps {
    Step ring[kSteps] = {};
    char name[kNumberNames][48] = {};
    int names = 0;
    LONG more = 0;
    LONG odd_numbers = 0;
    BYTE odd_kind = 0;
    volatile LONG silent[kKindsOfStep] = {};
    volatile LONG written = 0;
    volatile LONG lock = 0;
    volatile LONG from = 0;
    volatile LONG dropped = 0, thread = 0, splashes = 0, wades = 0;
    LONG played = 0, nothing = 0, skipped = 0, splashed = 0, waded = 0;
    double budget = 64;
    LONG64 ran = 0;
    LONG capped = 0;
    volatile LONG strikes[4] = {}, far_strikes = 0, not_my_strikes[4] = {}, thrown_rings = 0;
    volatile LONG nameless = 0;
    LONG unknown = 0;
    LONG came_late = 0;
    LONG missed[kSteps] = {};
    struct { void* at; uint32_t number; LONG64 used; } keys[32] = {};
    uint32_t next_key = 0;
    Wade wade[kWades] = {};
    struct { void* key; LONG64 at; } last[32] = {};
    void* volatile own[3] = {};
    void* volatile wheel[16] = {};
    volatile LONG next_wheel = 0, shots = 0, wheels = 0, blows = 0;
    volatile LONG far_shots = 0;
    volatile LONG taken[kKindsOfStep] = {}, given[kKindsOfStep] = {};
    ContactKind contact[kContactKinds] = {};
    Detour water, moves, ripple;
    float normal[3] = {0, 0, 1};
    bool on = true;
    volatile LONG dead = 0;
    volatile LONG rec_dead = 0;
};
template <class R, class... A>
inline R Call(uint32_t rva, A... a) { return reinterpret_cast<R (*)(A...)>(g_echo.base + rva)(a...); }
inline Steps g_steps;
inline Steps* g_my_steps = &g_steps;
inline thread_local Step t_step;
inline thread_local BYTE t_placed = kNone;
inline thread_local bool t_mine = false;
inline thread_local bool t_bullet = false;
constexpr BYTE kStrikeThrown = 1, kStrikeWeapon = 2, kStrikeBlast = 3, kStrikeNotMine = 0x80;
inline thread_local BYTE t_strike = 0;
inline bool MyStrike() { return t_strike && !(t_strike & kStrikeNotMine); }
inline thread_local bool t_his_contact = false;
inline thread_local float t_sound_away = -1;
inline bool AtMyRide(const float* at);
inline bool AtMyThrown(const float* at, float reach = 3);
inline bool RingOfMyBullet(const void* from, const double* at);
inline bool RingOfMyThrown(const void* from, const double* at);
inline bool SamStrikes();
inline bool SamClimbs();
inline int WhoseSound(BYTE* e);
inline void* FindComponent(BYTE* entity, uint32_t type);

inline BYTE ContactPlaced(const void* from) {
    const uint32_t at = static_cast<uint32_t>(static_cast<const BYTE*>(from) - g_echo.base);
    return at == kSamStepPlaced ? kStep : at == kSamHitPlaced ? kSplash : at == kSamWadePlaced ? kWade : kNone;
}
inline void PlaceImpactHook(const float* pos, const float* normal, const float* dir, void* ground, int body, void* data) {
    const BYTE* const came = CameFrom(g_echo.place_impact, _ReturnAddress());
    const BYTE kind = g_echo.off ? static_cast<BYTE>(kNone) : ContactPlaced(came);
    if (kind != kNone) {
        memcpy(t_step.pos, pos, 12);
        memcpy(t_step.normal, normal, 12);
        memcpy(t_step.dir, dir, 12);
        t_placed = kind;
    }
    reinterpret_cast<void (*)(const float*, const float*, const float*, void*, int, void*)>(g_echo.place_impact.call_original)(pos, normal, dir, ground, body, data);
}

inline int NumberName(const char* text) {
    Steps& g = *g_my_steps;
    for (int i = 0; i < g.names; ++i)
        if (!strncmp(g.name[i], text, sizeof(g.name[i]))) return i;
    if (g.names == kNumberNames || strnlen(text, sizeof(g.name[0])) >= sizeof(g.name[0])) return -1;
    strcpy_s(g.name[g.names], text);
    return g.names++;
}
inline bool NumberKind(BYTE kind) { return kind == 1 || kind == 3 || kind == 5 || kind == 6; }
#ifdef DS2COOP_HIDDEN
inline LONG g_skel_told[2][5] = {};
inline void NoteSkelNumber(int his, const Step& s) {
    int at = 4;
    for (int k = 0; k < s.numbers; ++k)
        if (!strcmp(g_steps.name[s.name[k]], "SdParamIsUseActiveSkelton")) { const uint32_t v = static_cast<uint32_t>(s.value[k] >> 32); at = v < 3 ? static_cast<int>(v) : 3; }
    InterlockedIncrement(&g_skel_told[his][at]);
}
#endif
inline void ReadNumbers(const BYTE* d, Step* s) {
    const int n = Rd<int>(d, 0xC0);
    const BYTE* list = Rd<const BYTE*>(d, 0xC8);
    for (int i = 0; list && i < n && s->numbers < kNumbers; ++i) {
        const char* text = Rd<const char*>(list, i * 16);
        const BYTE kind = list[i * 16 + 8];
        if (!NumberKind(kind)) {
            if (!g_steps.odd_numbers++) g_steps.odd_kind = kind;
            continue;
        }
        const int name = text ? NumberName(text) : -1;
        if (name < 0) continue;
        s->name[s->numbers] = static_cast<BYTE>(name);
        s->value[s->numbers++] = kind | static_cast<uint64_t>(Rd<uint32_t>(list, i * 16 + 12)) << 32;
    }
}
inline uint32_t KeyOf(void* at) {
    if (!at) return 0;
    int old = 0;
    for (int i = 0; i < 32; ++i) {
        if (g_steps.keys[i].at == at) return g_steps.keys[i].used = Clock(), g_steps.keys[i].number;
        if (g_steps.keys[i].used < g_steps.keys[old].used) old = i;
    }
    return g_steps.keys[old] = {at, ++g_steps.next_key, Clock()}, g_steps.next_key;
}
template <class F>
inline void AddStep(BYTE kind, void* key, F fill, bool fresh = false) {
    for (int tries = 0; InterlockedCompareExchange(&g_steps.lock, 1, 0); ++tries) {
        if (tries > 200) return void(InterlockedIncrement(&g_steps.dropped));
        YieldProcessor();
    }
    const LONG64 now = Clock();
    bool keep = true;
    const Step* told = nullptr;
    if (Lasts(kind)) {
        int at = 0;
        for (int i = 0; i < 32; ++i) {
            if (g_steps.last[i].key == key) {
                at = i;
                break;
            }
            if (g_steps.last[i].at < g_steps.last[at].at) at = i;
        }
        keep = fresh || g_steps.last[at].key != key || now - g_steps.last[at].at > g_echo.freq / 32;
        if (keep) g_steps.last[at] = {key, now};
    }
    if (keep) {
        Step& s = g_my_steps->ring[g_my_steps->written % kSteps];
        memset(&s, 0, sizeof(s));
        s.qpc = now;
        s.kind = kind, s.key = KeyOf(key), s.played = false, s.fresh = fresh;
        s.numbers = 0;
        fill(&s);
        InterlockedIncrement(&g_steps.taken[kind]);
        g_steps.thread = static_cast<LONG>(GetCurrentThreadId());
        if (kind == kSplash) ++g_steps.splashes;
        if (kind == kWade) ++g_steps.wades;
        MemoryBarrier();
        InterlockedIncrement(&g_my_steps->written);
        told = &s;
    }
    InterlockedExchange(&g_steps.lock, 0);
    if (told) CheckSent(told, sizeof(Step), "steps");
}
inline bool NameMaterials(const BYTE* d, Id* foot, Id* ground) {
    if (!Rd<void*>(d, 0) || !Rd<void*>(d, 8)) return false;
    *foot = Name(Rd<BYTE*>(d, 0)), *ground = Name(Rd<BYTE*>(d, 8));
    return !None(*foot) && !None(*ground) ? true : (InterlockedIncrement(&g_steps.nameless), false);
}
inline void RecordStep(const BYTE* d, BYTE kind, void* key) {
    t_placed = kNone;
    Id foot, ground;
    if (!NameMaterials(d, &foot, &ground)) return;
    AddStep(kind, key, [&](Step* s) {
        memcpy(s->pos, t_step.pos, 16), memcpy(s->normal, t_step.normal, 16), memcpy(s->dir, t_step.dir, 16);
        s->foot = foot, s->ground = ground;
        memcpy(s->kinds, d + 0x10, sizeof(s->kinds));
        memcpy(s->move, d + 0x70, 16);
        memcpy(s->force, d + 0x84, sizeof(s->force));
        memcpy(s->marks, d + 0xA4, sizeof(s->marks));
        if (Rd<uint64_t>(d, 0xB0) || Rd<uint64_t>(d, 0xB8)) ++g_steps.more;
        ReadNumbers(d, s);
#ifdef DS2COOP_HIDDEN
        if (kind == kStep) NoteSkelNumber(0, *s);
#endif
    });
}

inline constexpr struct { int at, size; } kContactGaps[] = {{0x1C, 4}, {0x94, 4}, {0xAB, 5}, {0xD4, 12}};
inline void WorldPlace(const BYTE* d, float* m) {
    memcpy(m, d + 0x20, 0x40);
    BYTE* on = Rd<BYTE*>(d, 0x98);
    if (!on) return;
    alignas(32) BYTE out[0x60] = {};
    const BYTE* w = reinterpret_cast<const BYTE* (*)(BYTE*, BYTE*, int)>(Rd<void*>(Rd<BYTE*>(on, 0), 8))(on, out, Rd<int>(d, 0xA0));
    float t[9], r[16];
    memcpy(t, w + 24, 36), memcpy(r, m, 64);
    for (int i = 0; i < 4; ++i)
        for (int j = 0; j < 3; ++j) m[i * 4 + j] = r[i * 4] * t[j] + r[i * 4 + 1] * t[3 + j] + r[i * 4 + 2] * t[6 + j] + (i == 3 ? static_cast<float>(Rd<double>(w, j * 8)) : 0);
}
inline double Away(const float* at, const double* from) {
    double sum = 0;
    for (int i = 0; i < 3; ++i) sum += (at[i] - from[i]) * (at[i] - from[i]);
    return sum;
}
inline bool HeIsShown();
inline bool BodyAlive();
inline void RecordWhole(const BYTE* d, BYTE kind, void* key, bool fresh = false, bool mine_anywhere = false) {
    if (!Rd<void*>(d, 0) || !Rd<void*>(d, 8)) return;
    alignas(16) float at[16];
    WorldPlace(d, at);
    const double me[3] = {g_echo.s.x, g_echo.s.y, g_echo.s.z}, mine = Away(at + 12, me);
    if (kind == kOneTime && !mine_anywhere && !(mine < 4 && (!HeIsShown() || mine <= Away(at + 12, g_show.at)))) return;
    Id foot, ground;
    if (!NameMaterials(d, &foot, &ground)) return;
    AddStep(kind, key, [&](Step* s) {
        memcpy(s->raw, d, sizeof(s->raw));
        memset(s->raw, 0, 16), s->foot = foot, s->ground = ground;
        memcpy(s->raw + 0x20, at, 0x40);
        const int none = -1;
        memset(s->raw + 0x98, 0, 8), memcpy(s->raw + 0xA0, &none, 4);
        memset(s->raw + 0xB0, 0, 0x24);
        if (t_bullet) s->raw[0xD0] = d[0xD0] != 0, s->raw[0xD1] = d[0xD1] != 0;
        for (const auto& gap : kContactGaps) memset(s->raw + gap.at, 0, static_cast<size_t>(gap.size));
        if (Rd<uint64_t>(d, 0xB0) || Rd<uint64_t>(d, 0xB8)) ++g_steps.more;
        ReadNumbers(d, s);
    }, fresh);
}
inline bool OnlyOnce(uint32_t from) {
    for (uint32_t at : kOnce)
        if (at == from) return true;
    return false;
}
inline void NoteContact(uint32_t from, const BYTE* made, const BYTE* d) {
    const double me[3] = {g_echo.s.x, g_echo.s.y, g_echo.s.z};
    if (!g_echo.sam_entity || Rd<void*>(d, 0x98) || !(Away(reinterpret_cast<const float*>(d + 0x50), me) < 6)) return;
    for (int i = 0; i < 9; ++i) {
        const BYTE* effect = Rd<const BYTE*>(made, 0x248 + i * 8);
        const int n = effect ? Rd<int>(effect, 0x60) : 0;
        const BYTE* list = n > 0 && n < 32 ? Rd<const BYTE*>(effect, 0x68) : nullptr;
        for (int k = 0; list && k < n; ++k) {
            const BYTE* particles = Rd<const BYTE*>(list, k * 0x18);
            const LONG kind = particles ? static_cast<LONG>(_byteswap_ulong(Rd<uint32_t>(particles, 0x10))) : 0;
            if (!kind) continue;
            for (ContactKind& c : g_steps.contact) {
                if (!c.particles && InterlockedCompareExchange(&c.particles, kind, 0) == 0) c.from = static_cast<LONG>(from);
                if (c.particles != kind || c.from != static_cast<LONG>(from)) continue;
                InterlockedIncrement(&c.seen);
                break;
            }
        }
    }
}
inline uint64_t WaterOfMovesHook(void* state, BYTE* whose, void* c, void* d, uint64_t e, uint64_t f) {
    const bool was = t_mine;
    const int who = g_echo.off || g_steps.rec_dead || !whose ? -1 : WhoseSound(whose);
    t_mine = who == 0 || who == 1;
    const uint64_t r = reinterpret_cast<uint64_t (*)(void*, BYTE*, void*, void*, uint64_t, uint64_t)>(g_steps.water.call_original)(state, whose, c, d, e, f);
    t_mine = was;
    return r;
}
inline void ContactOfMovesHook(BYTE* rep, float dt) {
    const bool was = t_mine;
    BYTE *actor = g_echo.off || g_steps.rec_dead || !rep ? nullptr : Rd<BYTE*>(rep, 0x10), *whose = actor ? Rd<BYTE*>(actor, 0x78) : nullptr;
    const int who = whose ? WhoseSound(whose) : -1;
    t_mine = who == 0 || who == 1;
    reinterpret_cast<void (*)(BYTE*, float)>(g_steps.moves.call_original)(rep, dt);
    t_mine = was;
}
inline bool RingIsMine(const void* back, const double* from) {
    return t_mine || RingOfMyBullet(back, from) || RingOfMyThrown(back, from);
}
inline void RippleHook(BYTE* system, const double* from, const double* to, const float* way, float radius, float strength) {
    const BYTE* const came = CameFrom(g_steps.moves, _ReturnAddress());
    if (!g_steps.rec_dead && RingIsMine(came, from))
        Guarded(&g_steps.rec_dead, "my contacts for him", [&] {
            AddStep(kRipples, nullptr, [&](Step* s) {
                memset(s->raw, 0, sizeof(s->raw));
                memcpy(s->raw, from, 24), memcpy(s->raw + 0x18, to, 24), memcpy(s->raw + 0x30, way, 16), memcpy(s->raw + 0x40, &radius, 4), memcpy(s->raw + 0x44, &strength, 4);
            });
        });
    reinterpret_cast<void (*)(BYTE*, const double*, const double*, const float*, float, float)>(g_steps.ripple.call_original)(system, from, to, way, radius, strength);
}
inline void WatchContacts(BYTE* sam) {
    BYTE *part = sam ? static_cast<BYTE*>(FindComponent(sam, kTypePlayerPart)) : nullptr, *drawn = part ? Rd<BYTE*>(part, 0x40) : nullptr;
    const bool known = drawn && Rd<BYTE*>(drawn, 0x20) == part;
    for (int i = 0; i < 3; ++i) g_steps.own[i] = known ? Rd<void*>(drawn, 0x190 + i * 8) : nullptr;
}
inline bool OwnContact(const void* instance) {
    for (void* volatile const& o : g_steps.own)
        if (instance && o == instance) return true;
    for (void* volatile const& w : g_steps.wheel)
        if (instance && w == instance) return true;
    return false;
}
inline void RecordWheel(const BYTE* d, uint32_t from, void* made) {
    alignas(16) float at[16];
    WorldPlace(d, at);
    if (!AtMyRide(at + 12)) return;
    const bool lasts = from == kWheelStarted[0] || from == kWheelStarted[1];
    if (lasts && !OwnContact(made)) g_steps.wheel[static_cast<ULONG>(InterlockedIncrement(&g_steps.next_wheel)) % 16] = made;
    InterlockedIncrement(&g_steps.wheels);
    RecordWhole(d, lasts ? kLasting : kOneTime, lasts ? made : nullptr, lasts, true);
}
inline void RecordBlow(const BYTE* d) {
    alignas(16) float at[16];
    WorldPlace(d, at);
    const double me[3] = {g_echo.s.x, g_echo.s.y, g_echo.s.z}, far2 = Away(at + 12, me);
    InterlockedIncrement(&g_sync.blows);
    if (d[0xD2]) InterlockedIncrement(&g_sync.blow_marked);
    else if (!SamStrikes()) return void(InterlockedIncrement(&g_sync.blow_state));
    else if (!(far2 < 9)) return void(InterlockedIncrement(&g_sync.blow_far));
    else if (HeIsShown() && !(far2 <= Away(at + 12, g_show.at))) return void(InterlockedIncrement(&g_sync.blow_his));
    InterlockedIncrement(&g_steps.blows);
    RecordWhole(d, kOneTime, nullptr, false, true);
}
inline bool FromWheel(uint32_t from) {
    for (uint32_t at : kWheelStarted)
        if (at == from) return true;
    return false;
}
inline void RouteContact(uint32_t from, const BYTE* data, void* made) {
    for (void* volatile& w : g_steps.wheel)
        if (w == made) w = nullptr;
    if (t_bullet) InterlockedIncrement(&g_steps.shots), RecordWhole(data, kOneTime, nullptr, false, true);
    else if (MyStrike()) InterlockedIncrement(&g_steps.strikes[t_strike & 3]), RecordWhole(data, kOneTime, nullptr, false, true);
    else if (FromWheel(from)) RecordWheel(data, from, made);
    else if (from == kPunchHit) RecordBlow(data);
    else if (from == kProgramStarted) SamClimbs() ? RecordWhole(data, kOneTime, nullptr) : void();
    else if (t_mine) RecordWhole(data, kLasting, made, true);
    else if (OnlyOnce(from)) RecordWhole(data, kOneTime, nullptr);
    if (t_strike & kStrikeNotMine) InterlockedIncrement(&g_steps.not_my_strikes[t_strike & 3]);
    if (from) NoteContact(from, static_cast<BYTE*>(made), data);
}
inline void* StartImpactHook(void* manager, const BYTE* data) {
    const uint64_t back = static_cast<uint64_t>(CameFrom(g_echo.start_impact, _ReturnAddress()) - g_echo.base);
    const uint32_t from = back < 0x10000000 ? static_cast<uint32_t>(back) : 0;
    const BYTE placed = g_echo.off ? static_cast<BYTE>(kNone) : t_placed;
    if ((placed == kStep && from == kSamStepStarted) || (placed == kSplash && from == kSamHitStarted)) RecordStep(data, placed, nullptr);
    void* made = reinterpret_cast<void* (*)(void*, const BYTE*)>(g_echo.start_impact.call_original)(manager, data);
    if (placed == kWade && from == kSamWadeStarted && made) RecordStep(data, kWade, made);
    if (made && !g_echo.off && !g_steps.rec_dead) Guarded(&g_steps.rec_dead, "my contacts for him", [&] { RouteContact(from, data, made); });
    if (!made && (t_bullet || t_strike) && !g_echo.off && !g_steps.rec_dead)
        Guarded(&g_steps.rec_dead, "my contacts for him", [&] {
            if (t_bullet) InterlockedIncrement(&g_steps.shots), InterlockedIncrement(&g_steps.far_shots);
            else if (MyStrike()) InterlockedIncrement(&g_steps.strikes[t_strike & 3]), InterlockedIncrement(&g_steps.far_strikes);
            else return void(InterlockedIncrement(&g_steps.not_my_strikes[t_strike & 3]));
            RecordWhole(data, kOneTime, nullptr, false, true);
        });
    if (!made && ((placed == kStep && from == kSamStepStarted) || (placed == kSplash && from == kSamHitStarted))) InterlockedIncrement(&g_steps.silent[placed]);
    return made;
}
inline void FeedImpactHook(void* instance, const BYTE* data) {
    const BYTE* const came = CameFrom(g_echo.feed_impact, _ReturnAddress());
    if (!g_echo.off && t_placed == kWade && came == g_echo.base + kSamWadeFed) RecordStep(data, kWade, instance);
    else if (!g_echo.off && !g_steps.rec_dead && (t_mine || OwnContact(instance))) Guarded(&g_steps.rec_dead, "my contacts for him", [&] { RecordWhole(data, kLasting, instance); });
    reinterpret_cast<void (*)(void*, const BYTE*)>(g_echo.feed_impact.call_original)(instance, data);
}

inline void AddNumbers(const Step& s, BYTE* d) {
    for (int i = 0; i < s.numbers; ++i) {
        const char* name = g_steps.name[s.name[i]];
        struct { BYTE* text; uint64_t value; } one = {g_echo.base + kNoText, s.value[i]};
        Call<void>(kSetText, &one.text, name, static_cast<int>(strlen(name)));
        Call<void>(kAddNumber, d + 0xC0, &one);
        Call<void>(kFreeText, &one.text);
    }
}
inline void FillContact(const Step& s, const double* shift, BYTE* d, BYTE* foot, BYTE* ground) {
    if (s.kind == kOneTime || s.kind == kLasting) {
        memcpy(d, s.raw, 0xE0);
        memcpy(d, &foot, 8), memcpy(d + 8, &ground, 8);
        for (int i = 0; i < 3; ++i) reinterpret_cast<float*>(d + 0x50)[i] += static_cast<float>(shift[i]);
        return AddNumbers(s, d);
    }
    memset(d, 0, 0xE0);
    for (int i = 0; i < 4; ++i) reinterpret_cast<float*>(d + 0x20 + i * 0x10)[i] = 1.0f;
    const uint32_t none = 0xFFFFFFFF;
    memcpy(d + 0xA0, &none, 4);
    d[0xA4] = d[0xA5] = d[0xA7] = 0xFF;
    d[0xA9] = 1;
    memcpy(d, &foot, 8);
    memcpy(d + 8, &ground, 8);
    memcpy(d + 0x10, s.kinds, sizeof(s.kinds));
    alignas(16) float pos[4] = {}, normal[4], dir[4];
    for (int i = 0; i < 3; ++i) pos[i] = s.pos[i] + static_cast<float>(shift[i]);
    memcpy(normal, s.normal, 16);
    memcpy(dir, s.dir, 16);
    reinterpret_cast<void (*)(const float*, const float*, const float*, void*, int, void*)>(g_echo.base + kPlaceImpact)(pos, normal, dir, nullptr, -1, d);
    memcpy(d + 0x84, s.force, sizeof(s.force));
    memcpy(d + 0xA4, s.marks, sizeof(s.marks));
    AddNumbers(s, d);
    if (s.kind != kStep) memcpy(d + 0x70, s.move, 16);
}
inline void StopWade(Wade* w) {
    reinterpret_cast<void (*)(BYTE*, uint8_t)>(g_echo.base + kStopImpact)(w->mine, 0);
    w->mine[0x241] = 1;
    *w = {};
}
inline void StartContact(const Step& s, LONG at, BYTE* manager, BYTE* d) {
    auto start = reinterpret_cast<BYTE* (*)(void*, const BYTE*)>(g_echo.base + kStartImpact);
    if (!Lasts(s.kind)) {
#ifdef DS2COOP_HIDDEN
        if (s.kind == kStep) NoteSkelNumber(1, s);
#endif
        t_his_contact = true;
        BYTE* made = start(manager, d);
        t_his_contact = false;
        if (made) made[2] = made[3] = 1, made[0x241] = 1, ++(s.kind == kStep ? g_steps.played : g_steps.splashed), ++g_steps.given[s.kind];
        else ++g_steps.nothing;
        return;
    }
    Wade* open = nullptr;
    for (Wade& w : g_steps.wade) {
        if (w.mine && w.key == s.key && s.fresh) StopWade(&w);
        if (w.mine && w.key == s.key) {
            w.fed = Clock(), w.at = at, w.qpc = s.qpc;
            return;
        }
        if (!w.mine && !open) open = &w;
    }
    t_his_contact = true;
    BYTE* made = open ? start(manager, d) : nullptr;
    t_his_contact = false;
    if (made) *open = {s.key, made, Clock(), at, s.qpc, true}, ++g_steps.waded, ++g_steps.given[s.kind];
    else ++g_steps.nothing;
}
inline void PlayRing(const Step& s, const double* shift) {
    BYTE *world = Global(kWaterWorld), *systems = world ? Rd<BYTE*>(world, 0x928) : nullptr, *water = systems ? Call<BYTE*>(kWaterSystem, systems) : nullptr;
    if (!water) return void(++g_steps.nothing);
    double from[3], to[3];
    alignas(16) float way[4];
    for (int i = 0; i < 3; ++i) from[i] = Rd<double>(s.raw, i * 8) + shift[i], to[i] = Rd<double>(s.raw, 0x18 + i * 8) + shift[i];
    memcpy(way, s.raw + 0x30, 16);
    Call<void>(kRipple, water, static_cast<const double*>(from), static_cast<const double*>(to), static_cast<const float*>(way), Rd<float>(s.raw, 0x40), Rd<float>(s.raw, 0x44));
    ++g_steps.given[kRipples];
}
inline void HeardContact(const Step& s, const double* shift);
inline void PlayContact(const Step& s, LONG at, const double* shift) {
    if (s.kind == kRipples) return PlayRing(s, shift);
    BYTE* manager = Global(kImpactManager);
    if (!manager) return;
    BYTE *foot = Find(s.foot, Kind::Material), *ground = Find(s.ground, Kind::Material);
    if (!foot || !ground) return;
    alignas(16) BYTE d[0xE0];
    FillContact(s, shift, d, foot, ground);
    const float* const own = s.kind == kOneTime || s.kind == kLasting ? reinterpret_cast<const float*>(s.raw + 0x50) : s.pos;
    const double me[3] = {g_echo.s.x, g_echo.s.y, g_echo.s.z};
    double far2 = 0;
    for (int k = 0; k < 3; ++k) far2 += (own[k] + shift[k] - me[k]) * (own[k] + shift[k] - me[k]);
    t_sound_away = static_cast<float>(sqrt(far2));
    StartContact(s, at, manager, d);
    HeardContact(s, shift);
    t_sound_away = -1;
    if (s.numbers) Call<void>(kFreeNumbers, d + 0xC0);
}
inline void StopWades(bool all) {
    for (Wade& w : g_steps.wade)
        if (w.mine && (all || Clock() - w.fed > g_echo.freq * 3 / 20)) StopWade(&w);
}
inline const float* PlaceOf(const Step& s) { return s.kind == kLasting ? reinterpret_cast<const float*>(s.raw + 0x50) : s.pos; }
inline void GlideWades() {
    BYTE* const manager = Global(kImpactManager);
    const LONG written = g_steps.written;
    for (Wade& w : g_steps.wade) {
        if (!w.mine || !manager) continue;
        if (w.moved) {
            w.moved = false;
            continue;
        }
        const Step& s = g_steps.ring[static_cast<ULONG>(w.at) % kSteps];
        double shift[3], then[3];
        if (s.qpc != w.qpc || s.key != w.key || !Lasts(s.kind) || !ShiftAt(s.qpc, shift)) continue;
        for (LONG i = w.at + 1; i < written; ++i) {
            const Step& n = g_steps.ring[static_cast<ULONG>(i) % kSteps];
            if (n.kind != s.kind || n.key != s.key || n.qpc <= s.qpc) continue;
            if (n.fresh || n.qpc - s.qpc > g_echo.freq * 3 / 20 || !ShiftAt(n.qpc, then)) break;
            double t = static_cast<double>(g_show.event - s.qpc) / static_cast<double>(n.qpc - s.qpc);
            t = t < 0 ? 0 : t > 1 ? 1 : t;
            for (int k = 0; k < 3; ++k) shift[k] += t * (then[k] - shift[k] + PlaceOf(n)[k] - PlaceOf(s)[k]);
            break;
        }
        BYTE *foot = Find(s.foot, Kind::Material), *ground = Find(s.ground, Kind::Material);
        if (!foot || !ground) continue;
        alignas(16) BYTE d[0xE0];
        FillContact(s, shift, d, foot, ground);
        reinterpret_cast<void (*)(void*, BYTE*, const BYTE*)>(g_echo.base + kMoveImpact)(manager, w.mine, d);
        if (s.numbers) Call<void>(kFreeNumbers, d + 0xC0);
    }
}
inline void ForgetSteps() { g_steps.from = g_steps.written; }
inline void DropWades() { memset(static_cast<void*>(g_steps.wade), 0, sizeof(g_steps.wade)); }

inline void RunSteps(bool shown) {
    const bool play = shown && TimeRuns();
    const LONG64 clock = Clock();
    g_steps.budget += g_steps.ran && clock > g_steps.ran ? 600.0 * static_cast<double>(clock - g_steps.ran) / static_cast<double>(g_echo.freq) : 0;
    if (g_steps.budget > 64) g_steps.budget = 64;
    g_steps.ran = clock;
    const LONG written = g_steps.written;
    LONG i = written - (kSteps - 8) > g_steps.from ? written - (kSteps - 8) : static_cast<LONG>(g_steps.from);
    for (; i < written; ++i) {
        Step& s = g_steps.ring[i % kSteps];
        if (s.played) continue;
        if (!Due(s.qpc)) {
            if (g_steps.missed[i % kSteps] == i + 1 && s.qpc <= g_show.event) g_steps.missed[i % kSteps] = 0, s.played = true, SyncNever(kSyncContact, kWhyNotHere, g_show.event, s.qpc, nullptr, s.ground);
            continue;
        }
        const bool waited = g_steps.missed[i % kSteps] == i + 1;
        if (play && s.kind != kRipples && !(Find(s.foot, Kind::Material) && Find(s.ground, Kind::Material))) {
            if (!waited) g_steps.missed[i % kSteps] = i + 1, ++g_steps.unknown;
            continue;
        }
        if (waited) g_steps.missed[i % kSteps] = 0;
        s.played = true;
        if (s.kind == kStep) memcpy(g_steps.normal, s.normal, 12);
        double shift[3];
        if (!play || !ShiftAt(s.qpc, shift)) {
            ++g_steps.skipped;
            continue;
        }
        if (g_steps.budget < 1) {
            ++g_steps.capped;
            continue;
        }
        g_steps.budget -= 1;
        static bool told[kKindsOfStep] = {};
        static const char* const names[] = {"", "step", "splash", "wading", "contact of his body", "lasting contact of his body", "ring on the water"};
        const bool first = !told[s.kind];
        const LONG before = g_steps.nothing;
        told[s.kind] = true;
        if (first) Event("echo Sam: first %s, playing it", names[s.kind]);
        PlayContact(s, i, shift);
        if (waited) ++g_steps.came_late;
        SyncStarted(kSyncContact, g_show.event, s.qpc, waited, nullptr, s.ground);
        if (first) Event("echo Sam: first %s done (%s)", names[s.kind], g_steps.nothing == before ? "effect started" : "no effect here");
    }
    StopWades(false);
    if (play) GlideWades();
}

inline bool PrepareSteps(NearPage& page) {
    const BYTE water[] = {0x40, 0x55, 0x56, 0x41, 0x56, 0x41, 0x57, 0x48, 0x8D, 0xAC, 0x24, 0x78, 0xFE, 0xFF, 0xFF, 0x48};
    const BYTE moves[] = {0x48, 0x8B, 0xC4, 0x55, 0x57, 0x48, 0x8D, 0xA8, 0xC8, 0xFE, 0xFF, 0xFF, 0x48, 0x81, 0xEC, 0x28};
    const BYTE ring[] = {0x48, 0x89, 0x5C, 0x24, 0x10, 0x48, 0x89, 0x6C, 0x24, 0x18, 0x48, 0x89, 0x74, 0x24, 0x20, 0x41};
    const BYTE find[] = {0x48, 0x89, 0x5C, 0x24, 0x08, 0x48, 0x89, 0x6C};
    BYTE* base = g_echo.base;
    if (memcmp(base + kWaterOfMoves, water, 16) || memcmp(base + kContactOfMoves, moves, 16) || memcmp(base + kRipple, ring, 16) || memcmp(base + kWaterSystem, find, 8)) return false;
    for (uint32_t from : kWheelStarted)
        if (Rd<BYTE>(base, from - 5) != 0xE8 || static_cast<uint32_t>(from + Rd<int32_t>(base, from - 4)) != kStartImpact) return false;
    for (uint32_t from : {kProgramStarted})
        if (Rd<BYTE>(base, from - 5) != 0xE8 || static_cast<uint32_t>(from + Rd<int32_t>(base, from - 4)) != kStartImpact) return false;
    for (uint32_t from : kOnce)
        if (Rd<BYTE>(base, from - 5) != 0xE8 || static_cast<uint32_t>(from + Rd<int32_t>(base, from - 4)) != kStartImpact) return false;
    return g_steps.water.Prepare(page, base + kWaterOfMoves, reinterpret_cast<const void*>(&WaterOfMovesHook), 7) &&
           g_steps.moves.Prepare(page, base + kContactOfMoves, reinterpret_cast<const void*>(&ContactOfMovesHook), 5) &&
           g_steps.ripple.Prepare(page, base + kRipple, reinterpret_cast<const void*>(&RippleHook), 5);
}
inline bool OpenSteps() { return g_steps.water.Enable() && g_steps.moves.Enable() && g_steps.ripple.Enable(); }
inline void CloseSteps() { g_steps.ripple.Disable(), g_steps.moves.Disable(), g_steps.water.Disable(); }

}
#pragma warning(pop)
