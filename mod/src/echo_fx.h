#pragma once

#include <intrin.h>

namespace ds2coop {

constexpr uint32_t kMoveFxA = 0x476A70;
constexpr uint32_t kMoveFxB = 0x479BF0;
constexpr uint32_t kMakeParticles = 0x240F350;
constexpr uint32_t kParticleManager = 0x6247778;
constexpr uint32_t kAddParticles = 0x2421950;
constexpr uint32_t kStartParticles = 0x240DA50;
constexpr uint32_t kPlaceParticles = 0x270FEA0;
constexpr uint32_t kFadeParticles = 0x2423D20;
constexpr uint32_t kScene = 0x6F366A8;
constexpr uint32_t kCutParticles = 0xAC6DE0, kUnlistParticles = 0x2421AB0;
constexpr uint32_t kThrownLines = 0x1FEDB60;
constexpr uint32_t kPassBySound = 0xAC6F80, kHandSound = 0x2697600, kLooksThrough = 0x254B00, kWeaponSettings = 0x623FA50;
constexpr uint32_t kViewFxA = 0xE75472, kViewFxB = 0xE75A2D;
constexpr uint32_t kScannerEnter = 0x1E44930, kScannerEnterSlot = 0x339DC48;
constexpr uint32_t kScannerVtable = 0x33A4038;
constexpr uint32_t kSheetPlays = 0x1E94EF0;
constexpr uint32_t kScannerRests = 0x488270AB;
constexpr double kSheetBack = 3.0;
constexpr uint32_t kPartFx = 0x304824;
constexpr double kScannerSame = 0.05, kScannerSoon = 1.0;
constexpr double kCurtainEarly = 1.5, kCurtainLate = 0.5;
struct Curtain {
    volatile LONG state = 0;
    BYTE* scanner = nullptr;
    uint64_t id[2];
    BYTE* his = nullptr;
    int shows = 0;
    LONG64 back;
    Id recipe = {}, kind = {};
    uint32_t sheet = 0;
    double at[3];
    LONG64 start;
    uint64_t joint[2];
    BYTE place[0x40], world[0x40], in_world;
};
constexpr int kCurtains = 16, kFx = 256, kFxPath = 256, kMakers = 256;
constexpr int kFxAStep = 8;

struct FxNote {
    volatile LONG state;
    BYTE *source, *mine;
    bool played, missed;
    bool begun;
    int each;
    LONG64 heard;
    LONG64 start, stop;
    Id recipe;
    uint32_t seed[3], order;
    float rate, size;
    uint32_t colour;
    BYTE line;
    BYTE cut;
    BYTE spare[2];
    int places;
    struct { LONG64 qpc; BYTE at[0x40]; float size; uint32_t colour; } place[kFxPath];
};
struct Fx {
    Detour a, b, make, thrown;
    bool thrown_on = false;
    volatile LONG thrown_dead = 0, thrown_mine = 0;
    FxNote note[kFx] = {};
    volatile LONG noted = 0, full = 0, others = 0, nameless = 0;
    int unknown = 0;
    int played = 0, running = 0;
    LONG64 kept = 0;
    volatile LONG dead = 0;
    bool told = false;
    bool cut_on = false;
    volatile LONG cut_dead = 0;
    int cuts = 0, cut_not = 0;
    bool pass_on = false;
    volatile LONG pass_dead = 0;
    int passed = 0, pass_silent = 0;
    bool owed = false, owed_shown = false;
    Patch8 enter;
    struct { double at[3]; LONG64 when; } door[4] = {};
    SRWLOCK door_lock = SRWLOCK_INIT;
    int doors = 0;
    Curtain curtain[kCurtains];
    bool sheets = false;
    volatile LONG walked_in = 0, curtains = 0, curtains_his = 0, curtains_not = 0, sheets_sam = 0, sheets_his = 0;
    struct Maker { volatile LONG kind, from, on_me, on_him; bool logged; } maker[kMakers] = {};
};
inline Fx g_fx;
inline FxNote* g_my_fx = g_fx.note;
inline Curtain* g_my_curtain = g_fx.curtain;
inline void FxSent(const FxNote& n) { CheckSent(&n.start, sizeof(FxNote) - offsetof(FxNote, start), "move effects"); }

inline void KeepFx(BYTE* p, int each, const BYTE* at = nullptr, bool line = false);
inline thread_local bool t_fx_mine = false;
inline thread_local BYTE* t_fx_weapon = nullptr;
inline void NoteLasting(BYTE* p, BYTE* weapon);
inline void VolleyFxMade(BYTE* owner, BYTE* p);
inline void MuzzleSeen(BYTE* recipe, const BYTE* at, uint32_t from);
inline void NoteFx(BYTE* rep) {
    BYTE *p = Rd<BYTE*>(rep, 0x180), *actor = Rd<BYTE*>(rep, 0x10), *owner = actor ? Rd<BYTE*>(actor, 0x78) : nullptr, *recipe = p ? Rd<BYTE*>(p, 0x298) : nullptr;
    const int whose = owner && recipe ? WhoseSound(owner) : -1;
    if (whose == 0 || whose == 1) KeepFx(p, 70);
    else if (whose < 0 && recipe) VolleyFxMade(owner, p);
}
inline void KeepFx(BYTE* p, int each, const BYTE* at, bool line) {
    BYTE* const recipe = Rd<BYTE*>(p, 0x298);
    if (!recipe) return;
    const Id named = Name(recipe);
    if (None(named)) return void(InterlockedIncrement(&g_fx.nameless));
    for (int i = 0; i < kFx; ++i) {
        FxNote& n = g_my_fx[i];
        if (n.state != 0 || InterlockedCompareExchange(&n.state, 1, 0) != 0) continue;
        Hold(p);
        n.source = p, n.recipe = named, n.mine = nullptr;
        n.start = Clock(), n.stop = 0, n.played = n.missed = n.begun = false, n.places = 0, n.each = each;
        memcpy(n.seed, p + 0x2B0, 8), memcpy(n.seed + 2, p + 0x314, 4), memcpy(&n.order, p + 0x258, 4);
        n.line = line, n.cut = 0, memset(n.spare, 0, sizeof(n.spare)), n.heard = 0;
        if (at) n.place[0].qpc = n.start, memcpy(n.place[0].at, at, 0x40), n.place[0].size = Rd<float>(p, 0x3B0), n.place[0].colour = Rd<uint32_t>(p, 0x310), n.places = 1;
        MemoryBarrier();
        n.state = at ? 3 : 2;
        InterlockedIncrement(&g_fx.noted);
        return;
    }
    InterlockedIncrement(&g_fx.full);
}
template <int Which>
inline uint64_t MoveFxHook(void* rep, void* b, void* c, void* d) {
    const Detour& hook = Which == 0 ? g_fx.a : g_fx.b;
    const uint64_t r = reinterpret_cast<uint64_t (*)(void*, void*, void*, void*)>(hook.call_original)(rep, b, c, d);
    if (Listening() && !g_fx.dead && rep) __try {
            NoteFx(static_cast<BYTE*>(rep));
        } __except (FeatureFault(GetExceptionInformation(), &g_fx.dead, "move effects")) {
        }
    return r;
}
inline void NoteMaker(uint32_t from, BYTE* recipe, const BYTE* at) {
    if (from == kViewFxA || from == kViewFxB || !g_echo.sam_entity || !g_body.entity || !recipe) return;
    double me = 0, him = 0;
    for (int i = 0; i < 3; ++i) {
        const double p = Rd<double>(at, i * 8), a = p - Rd<double>(g_echo.sam_entity, 0xE8 + i * 8), b = p - g_show.at[i];
        me += a * a, him += b * b;
    }
    if (!(me < 9 || him < 9)) return;
    const LONG kind = static_cast<LONG>(_byteswap_ulong(Rd<uint32_t>(recipe, 0x10)));
    if (!kind) return;
    InterlockedIncrement(&g_fx.others);
    for (Fx::Maker& m : g_fx.maker) {
        if (m.kind == 0 && InterlockedCompareExchange(&m.kind, kind, 0) == 0) m.from = static_cast<LONG>(from);
        if (m.kind != kind) continue;
        InterlockedIncrement(me <= him ? &m.on_me : &m.on_him);
        return;
    }
}
inline void NoteOnHim(const BYTE* recipe) {
    const LONG kind = static_cast<LONG>(_byteswap_ulong(Rd<uint32_t>(recipe, 0x10)));
    for (Fx::Maker& m : g_fx.maker)
        if (kind && m.kind == kind) return void(InterlockedIncrement(&m.on_him));
}
inline int MissingOnHim(char* out, size_t size) {
    int n = 0;
    size_t used = 0;
    out[0] = 0;
    for (Fx::Maker& m : g_fx.maker) {
        if (!m.kind || m.on_me < 2 || m.on_him) continue;
        if (++n <= 24 && used + 32 < size) used += static_cast<size_t>(sprintf_s(out + used, size - used, " %08lX x%ld by %lX", m.kind, m.on_me, m.from));
    }
    return n;
}
inline void TellMissingOnHim() {
    if (!g_log_now) return;
    for (Fx::Maker& m : g_fx.maker) {
        const LONG kind = m.kind, on_me = m.on_me, on_him = m.on_him;
        if (!kind) continue;
        if (on_me >= 2 && !on_him && !m.logged) m.logged = true, g_log_now("effects: particles %08lX only on me so far (x%ld, made by the call at %lX)", kind, on_me, m.from);
        else if (on_him && m.logged) m.logged = false, g_log_now("effects: particles %08lX show on him too now", kind);
    }
}
inline thread_local bool t_making_curtain = false;
inline void NoteDoor(const BYTE* trigger) {
    const BYTE* gimmick = Rd<const BYTE*>(trigger, 0x150);
    if (!gimmick) return;
    Fx& f = g_fx;
    AcquireSRWLockExclusive(&f.door_lock);
    auto& d = f.door[f.doors++ % 4];
    __try {
        memcpy(d.at, gimmick - 0x20 + 0xE8, 24), d.when = Clock();
    } __finally {
        ReleaseSRWLockExclusive(&f.door_lock);
    }
    InterlockedIncrement(&f.walked_in);
}
inline bool JustWalkedIn(const BYTE* thing) {
    Fx& f = g_fx;
    if (!thing || thing == g_echo.sam_entity || thing == g_body.entity || ds2more::BodyOfAnother(thing)) return false;
    double at[3];
    memcpy(at, thing + 0xE8, 24);
    bool yes = false;
    AcquireSRWLockShared(&f.door_lock);
    for (const auto& d : f.door) {
        double far2 = 0;
        for (int i = 0; i < 3; ++i) far2 += (at[i] - d.at[i]) * (at[i] - d.at[i]);
        yes |= d.when && static_cast<double>(Clock() - d.when) < kScannerSoon * static_cast<double>(g_echo.freq) && far2 < kScannerSame * kScannerSame;
    }
    ReleaseSRWLockShared(&f.door_lock);
    return yes;
}
inline BYTE* ScannerPart(const BYTE* scanner, const uint64_t* id) {
    __try {
        if (id && memcmp(scanner + 0x10, id, 16)) return nullptr;
        const int n = Rd<int>(scanner, 0xA0);
        BYTE** c = Rd<BYTE**>(scanner, 0xA8);
        for (int i = 0; Rd<BYTE*>(scanner, 0x70) && c && i < n && i < 256; ++i)
            if (c[i] && Rd<BYTE*>(c[i], 0) == g_echo.base + kScannerVtable && Rd<const BYTE*>(c[i], 0x48) == scanner) return c[i];
    } __except (EXCEPTION_EXECUTE_HANDLER) {
    }
    return nullptr;
}
constexpr uint32_t kWorldLists = 0xA1B9A88, kWorldLock = 0x627E4D0;
inline bool g_world_busy = false;
constexpr int kScannersThere = 8;
inline int ScannersAt(const Curtain& c, BYTE** out) {
    g_world_busy = false;
    const int lists = Rd<int>(g_echo.base, kWorldLists);
    const BYTE* list = Rd<const BYTE*>(g_echo.base, kWorldLists + 8);
    auto* lock = reinterpret_cast<SRWLOCK*>(g_echo.base + kWorldLock);
    if (!list || lists < 1 || lists > 256) return 0;
    if (!TryAcquireSRWLockShared(lock)) return g_world_busy = true, 0;
    int found = 0;
    __try {
        for (int i = 0; i < lists && found < kScannersThere; ++i) {
            const int n = Rd<int>(list, i * 16);
            BYTE** const e = Rd<BYTE**>(list, i * 16 + 8);
            for (int k = 0; e && k < n && found < kScannersThere; ++k) {
                if (!e[k]) continue;
                double far2 = 0;
                for (int x = 0; x < 3; ++x) far2 += (Rd<double>(e[k], 0xE8 + x * 8) - c.at[x]) * (Rd<double>(e[k], 0xE8 + x * 8) - c.at[x]);
                const BYTE* part = far2 < kScannerSame * kScannerSame ? ScannerPart(e[k], nullptr) : nullptr;
                if (part && Rd<BYTE*>(part, 0x30) && IdOf(Rd<BYTE*>(part, 0x30)) == c.kind) out[found++] = e[k];
            }
        }
    } __finally {
        ReleaseSRWLockShared(lock);
    }
    return found;
}
inline BYTE* ScannerAt(const Curtain& c) {
    BYTE* all[kScannersThere];
    return ScannersAt(c, all) ? all[0] : nullptr;
}
constexpr uint32_t kSheetShows = 0xF8;
inline int SheetParts(const Curtain& c, BYTE** part) {
    BYTE* all[kScannersThere];
    int n = 0;
    if (g_apart) {
        const int there = ScannersAt(c, all);
        for (int i = 0; i < there; ++i)
            if ((part[n] = ScannerPart(all[i], nullptr)) != nullptr) ++n;
    } else if (c.scanner && (part[0] = ScannerPart(c.scanner, c.id)) != nullptr) {
        n = 1;
    }
    return n;
}
inline Curtain* NewCurtain(const BYTE* scanner) {
    for (int i = 0; i < kCurtains; ++i) {
        Curtain& c = g_my_curtain[i];
        if (c.state != 0 || InterlockedCompareExchange(&c.state, 1, 0) != 0) continue;
        c.scanner = const_cast<BYTE*>(scanner), c.his = nullptr, c.recipe = {}, c.sheet = 0, c.start = Clock(), c.back = 0;
        memset(c.joint, 0, sizeof(c.joint)), memset(c.place, 0, sizeof(c.place)), memset(c.world, 0, sizeof(c.world)), c.in_world = 0;
        memcpy(c.id, scanner + 0x10, 16), memcpy(c.at, scanner + 0xE8, 24);
        const BYTE* part = ScannerPart(scanner, nullptr);
        c.kind = part && Rd<BYTE*>(part, 0x30) ? IdOf(Rd<BYTE*>(part, 0x30)) : Id{};
        return &c;
    }
    InterlockedIncrement(&g_fx.full);
    return nullptr;
}
inline void NoteSheet(const BYTE* trigger) {
    const BYTE* scanner = Rd<const BYTE*>(trigger, 0x150);
    const BYTE* part = scanner ? ScannerPart(scanner -= 0x20, nullptr) : nullptr;
    if (!part || !g_fx.sheets) return;
    const uint32_t state = Rd<uint32_t>(part, 0x184), was = Rd<uint32_t>(part, 0x180);
    if (InterlockedIncrement(&g_fx.sheets_sam) <= 12) Event("Sam at a scanner: state %08X -> %08X, at %.1f %.1f", was, state, Rd<double>(scanner, 0xE8), Rd<double>(scanner, 0xF0));
    if (!state || state == kScannerRests) return;
    if (Curtain* c = NewCurtain(scanner)) {
        c->sheet = state;
        MemoryBarrier();
        c->state = 2;
    }
}
inline void NoteCurtain(const BYTE* at) {
    Fx& f = g_fx;
    BYTE* part = Rd<BYTE*>(at - 0x40, 0x20);
    if (!part || Rd<BYTE*>(part, 0) != g_echo.base + kEffectVtable) return;
    for (const Curtain& c : f.curtain)
        if (c.his == part) return;
    BYTE *thing = Rd<BYTE*>(part, 0x48), *recipe = Rd<BYTE*>(part, 0x30);
    if (!recipe || !EndsItself(recipe) || !JustWalkedIn(thing)) return;
    const Id named = Name(recipe);
    if (None(named)) return void(InterlockedIncrement(&f.nameless));
    Curtain* c = NewCurtain(thing);
    if (!c) return;
    c->recipe = named;
    memcpy(c->joint, part + 0x52, 16), memcpy(c->place, part + 0x70, 0x40), memcpy(c->world, part + 0xF0, 0x40);
    c->in_world = part[0x194];
    MemoryBarrier();
    c->state = 2;
    InterlockedIncrement(&f.curtains);
}
inline void ScannerEnterHook(BYTE* trigger, BYTE* entity) {
    const bool sam = Listening() && !g_fx.dead && trigger && entity && entity == g_echo.sam_entity;
    if (sam) __try {
            NoteDoor(trigger);
        } __except (FeatureFault(GetExceptionInformation(), &g_fx.dead, "move effects")) {
        }
    Call<void>(kScannerEnter, trigger, entity);
    if (sam && !g_fx.dead) __try {
            NoteSheet(trigger);
        } __except (FeatureFault(GetExceptionInformation(), &g_fx.dead, "move effects")) {
        }
}
inline BYTE* MakeParticlesHook(BYTE* recipe, const BYTE* at) {
    const uint32_t from = static_cast<uint32_t>(CameFrom(g_fx.make, _ReturnAddress()) - g_echo.base);
    const bool listen = Listening() && !g_fx.dead && at;
    if (listen) __try {
            NoteMaker(from, recipe, at);
        } __except (FeatureFault(GetExceptionInformation(), &g_fx.dead, "move effects")) {
        }
    BYTE* p = reinterpret_cast<BYTE* (*)(BYTE*, const BYTE*)>(g_fx.make.call_original)(recipe, at);
    if (listen && p && (t_fx_mine || t_fx_weapon)) __try {
            if (!g_fx.dead) t_fx_weapon ? NoteLasting(p, t_fx_weapon) : KeepFx(p, 20, at);
        } __except (FeatureFault(GetExceptionInformation(), &g_fx.dead, "move effects")) {
        }
    if (listen && p && !t_fx_mine && !t_fx_weapon) __try {
            if (!g_fx.dead) MuzzleSeen(recipe, at, from);
        } __except (FeatureFault(GetExceptionInformation(), &g_fx.dead, "move effects")) {
        }
    if (listen && from == kPartFx && g_fx.walked_in && !t_making_curtain) __try {
            if (!g_fx.dead) NoteCurtain(at);
        } __except (FeatureFault(GetExceptionInformation(), &g_fx.dead, "move effects")) {
        }
    return p;
}
inline BYTE* MyRide();
inline uint64_t ThrownLinesHook(BYTE* thrown, void* b, void* c, void* d) {
    bool mine = false;
    if (thrown && Listening() && !g_fx.dead && !g_fx.thrown_dead) __try {
            const BYTE* who = Rd<const BYTE*>(thrown, 0x358);
            mine = who && (who - 0x20 == g_echo.sam_entity || who - 0x20 == MyRide());
        } __except (FeatureFault(GetExceptionInformation(), &g_fx.thrown_dead, "lines of thrown things")) {
        }
    const bool was = t_fx_mine;
    if (mine) t_fx_mine = true, InterlockedIncrement(&g_fx.thrown_mine);
    const uint64_t r = reinterpret_cast<uint64_t (*)(BYTE*, void*, void*, void*)>(g_fx.thrown.call_original)(thrown, b, c, d);
    t_fx_mine = was;
    return r;
}

inline void FadeFx(FxNote* n) {
    BYTE* manager = Global(kParticleManager);
    if (!n->mine) return;
    if (manager) Call<void>(kFadeParticles, manager, n->mine);
    Call<void>(kRelease, n->mine);
    n->mine = nullptr, --g_fx.running;
}
inline void CutFx(FxNote* n) {
    BYTE *manager = Global(kParticleManager), *p = n->mine;
    if (!p) return;
    if (!g_fx.cut_on || g_fx.cut_dead || !manager || Rd<BYTE*>(p, 0x290) != manager) return ++g_fx.cut_not, FadeFx(n);
    n->mine = nullptr, --g_fx.running;
    __try {
        Call<void>(kCutParticles, p, static_cast<uint8_t>(0));
        Call<void>(kRelease, p);
        ++g_fx.cuts;
    } __except (FeatureFault(GetExceptionInformation(), &g_fx.cut_dead, "taking his bullet's line away")) {
    }
}
inline void FreeFx(FxNote* n) {
    FadeFx(n);
    FxSent(*n);
    if (n->source) Call<void>(kRelease, n->source);
    n->source = nullptr, n->recipe = {};
    MemoryBarrier();
    n->state = 0;
}
inline bool FxPlace(const FxNote& n, LONG64 moment, BYTE* out, float* size = nullptr, uint32_t* colour = nullptr) {
    const int have = n.places < kFxPath ? n.places : kFxPath;
    double shift[3];
    if (!have || !ShiftAt(moment, shift)) return false;
    int i = n.places - 1;
    while (i > n.places - have && n.place[i % kFxPath].qpc > moment) --i;
    const auto &from = n.place[i % kFxPath], &to = n.place[(i + 1 < n.places ? i + 1 : i) % kFxPath];
    memcpy(out, from.at, 0x40);
    double w = to.qpc > from.qpc ? static_cast<double>(moment - from.qpc) / static_cast<double>(to.qpc - from.qpc) : 0;
    w = w < 0 ? 0 : w > 1 ? 1 : w;
    for (int k = 0; k < 3; ++k) {
        const double v = Rd<double>(from.at, k * 8) * (1 - w) + Rd<double>(to.at, k * 8) * w + shift[k];
        memcpy(out + k * 8, &v, 8);
    }
    if (size) *size = static_cast<float>(from.size * (1 - w) + to.size * w);
    if (colour) {
        *colour = 0;
        for (int k = 0; k < 32; k += 8) *colour |= static_cast<uint32_t>(((from.colour >> k) & 0xFF) * (1 - w) + ((to.colour >> k) & 0xFF) * w + 0.5) << k;
    }
    return true;
}
inline bool StartFx(FxNote* n, const BYTE* place) {
    BYTE *manager = Global(kParticleManager), *scene = Global(kScene);
    if (!manager || !scene) return false;
    BYTE* const recipe = Find(n->recipe, Kind::MoveEffect);
    if (!recipe) {
        if (!n->missed) n->missed = true, ++g_fx.unknown;
        return false;
    }
    if (!g_fx.told) Event("effects: making his first one");
    BYTE* p = reinterpret_cast<BYTE* (*)(BYTE*, const BYTE*)>(g_fx.make.call_original)(recipe, place);
    if (!p) return true;
    Hold(p);
    n->mine = p, ++g_fx.running;
    Call<void>(kAddParticles, manager, p);
    if (!recipe[0x20]) Call<void>(kPlaceParticles, p, place);
    const uint32_t flags = Rd<uint32_t>(p, 0x8C) | 0x100;
    memcpy(p + 0x8C, &flags, 4);
    Call<void>(kStartParticles, p);
    memcpy(p + 0x2B0, n->seed, 8), memcpy(p + 0x314, n->seed + 2, 4), memcpy(p + 0x258, &n->order, 4);
    reinterpret_cast<void (*)(BYTE*, BYTE*)>(Rd<void*>(Rd<BYTE*>(scene, 0), 0x50))(scene, p + 0x60);
    ++g_fx.played, NoteOnHim(recipe);
    if (!g_fx.told) g_fx.told = true, Event("effects: first one runs");
    return true;
}
inline bool AtTheScanner(const Curtain& c, LONG64 moment) {
    const double f = static_cast<double>(g_echo.freq), since = static_cast<double>(moment - c.start) / f;
    if (since >= kCurtainLate) return true;
    if (since < -kCurtainEarly) return false;
    Blend b;
    alignas(16) BYTE then[0x40], before[0x40];
    if (!FindBlend(c.start, &b)) return since >= 0;
    BlendTransform(b, then);
    if (!FindBlend(c.start - g_echo.freq / 5, &b)) return since >= 0;
    BlendTransform(b, before);
    double way[2], along = 0;
    for (int i = 0; i < 2; ++i) way[i] = Rd<double>(then, i * 8) - Rd<double>(before, i * 8), along += way[i] * (g_show.at[i] - Rd<double>(then, i * 8));
    return way[0] * way[0] + way[1] * way[1] < 0.01 ? since >= 0 : along >= 0;
}
inline bool MakeCurtain(Curtain& c) {
    if (c.sheet) {
        BYTE* part[kScannersThere];
        const int n = SheetParts(c, part);
        c.shows = 0;
        for (int i = 0; i < n; ++i) {
            Call<void>(kSheetPlays, part[i], static_cast<const uint32_t*>(&c.sheet), static_cast<uint8_t>(1), static_cast<uint8_t>(1));
            c.shows += Rd<uint32_t>(part[i], kSheetShows) == c.sheet;
        }
        c.back = n ? Clock() + static_cast<LONG64>(kSheetBack * static_cast<double>(g_echo.freq)) : 0;
        return n > 0;
    }
    if (g_apart && !c.scanner && (c.scanner = ScannerAt(c)) != nullptr) memcpy(c.id, c.scanner + 0x10, 16);
    if (!c.scanner) return false;
    BYTE* part = ScannerPart(c.scanner, c.id);
    if (!part) return false;
    BYTE* recipe = Find(c.recipe, Kind::Effect);
    if (!recipe) return false;
    for (int at : {0x98, 0xC8, 0x118, 0x130, 0x140, 0x148, 0x150})
        if (Rd<void*>(recipe, at) || recipe[0x7D]) {
            if ((recipe = RecipeFor(recipe)) == nullptr) return false;
            break;
        }
    t_making_curtain = true;
    BYTE* his = Call<BYTE*>(kMakeEffect, c.scanner, recipe);
    t_making_curtain = false;
    if (!his || Rd<BYTE*>(his, 0) != g_echo.base + kEffectVtable) return false;
    c.his = his;
    memcpy(his + 0x52, c.joint, 16);
    if (c.in_world) memcpy(his + 0xF0, c.world, 0x40), his[0x194] = 1;
    if (memcmp(his + 0x70, c.place, 0x40)) {
        alignas(32) float place[16];
        memcpy(place, c.place, 0x40);
        Call<void>(kMoveEffect, his, static_cast<const float*>(place), static_cast<uint8_t>(0));
    }
    return true;
}
inline void CleanMyCurtains(bool all) {
    for (int i = 0; i < kCurtains; ++i)
        if (Curtain& c = g_my_curtain[i]; c.state == 2 && (all || Clock() - c.start > 10 * g_echo.freq)) c.scanner = nullptr, c.state = 0;
}
inline void RunCurtains(bool play, bool all) {
    for (Curtain& c : g_fx.curtain) {
        if (c.state < 2) continue;
        if (!all && c.state == 2 && play && AtTheScanner(c, g_show.event)) {
            g_world_busy = false;
            const bool made = MakeCurtain(c);
            if (!made && g_world_busy && g_show.event - c.start < g_echo.freq / 4) continue;
            InterlockedIncrement(!made ? &g_fx.curtains_not : c.sheet ? &g_fx.sheets_his : &g_fx.curtains_his);
            if (made) Event(c.sheet ? "a scanner's wall for him, %.2f s from Sam's moment, seen on %d" : "a scanner's curtain for him, %.2f s from Sam's moment", static_cast<double>(g_show.event - c.start) / static_cast<double>(g_echo.freq), c.shows);
            c.state = 3;
        }
        if (g_apart && all) c.state = 3;
        if (!all && c.back && Clock() >= c.back) {
            BYTE* part[kScannersThere];
            const int n = SheetParts(c, part);
            if (!n && g_apart && g_world_busy) continue;
            for (int i = 0; i < n; ++i)
                if (const uint32_t now = Rd<uint32_t>(part[i], 0x180); now && now != c.sheet && Rd<uint32_t>(part[i], kSheetShows) == c.sheet)
                    Call<void>(kSheetPlays, part[i], &now, static_cast<uint8_t>(1), static_cast<uint8_t>(1));
            c.back = 0;
        }
        if (!all && Clock() - c.start < 10 * g_echo.freq) continue;
        c.scanner = c.his = nullptr;
        if (g_apart) continue;
        c.recipe = {}, c.sheet = 0;
        MemoryBarrier();
        c.state = 0;
    }
}
inline void NotePlace(FxNote& n, const BYTE* p, LONG64 now) {
    auto& to = n.place[n.places % kFxPath];
    to.qpc = now, to.size = Rd<float>(p, 0x3B0), to.colour = Rd<uint32_t>(p, 0x310);
    memcpy(to.at, p + 0x20, 0x40);
    ++n.places;
    n.rate = Rd<float>(p, 0x2AC), n.size = to.size, n.colour = to.colour;
}
inline void FollowFx() {
    const LONG64 now = Clock();
    for (int i = 0; i < kFx; ++i) {
        FxNote& n = g_my_fx[i];
        if (n.state == 3 && n.source) {
            const BYTE* q = n.source;
            memcpy(n.seed, q + 0x2B0, 8), memcpy(n.seed + 2, q + 0x314, 4), memcpy(&n.order, q + 0x258, 4);
            n.rate = Rd<float>(q, 0x2AC), n.size = Rd<float>(q, 0x3B0), n.colour = Rd<uint32_t>(q, 0x310);
            if (!n.line && n.places == 1) n.place[0].size = n.size, n.place[0].colour = n.colour;
            MemoryBarrier();
            n.state = 2;
        }
        if (n.state != 2 || !n.source) continue;
        BYTE* p = n.source;
        if ((Rd<uint32_t>(p, 8) & 0x3FFFFF) <= 1 || p[0x245] || p[0x31A]) {
            NotePlace(n, p, now);
            n.cut = n.line && p[0x245] && !p[0x31A];
            n.stop = now, n.source = nullptr;
            Call<void>(kRelease, p);
        } else if (!n.places || now - n.place[(n.places - 1) % kFxPath].qpc > g_echo.freq / (n.each > 0 ? n.each : 70)) {
            NotePlace(n, p, now);
        }
    }
}
inline bool MyCamera(double* at) {
    BYTE* list = Global(kPlayerList);
    if (!list) return false;
    const int n = Rd<int>(list, 0x38);
    BYTE** players = Rd<BYTE**>(list, 0x40);
    for (int i = 0; players && i < n && i < 8; ++i)
        if (players[i] && Rd<int>(players[i], 0x70) == 0) {
            const BYTE* through = Call<BYTE*>(kLooksThrough, players[i]);
            if (through) memcpy(at, through + 0xE8, 24);
            return through != nullptr;
        }
    return false;
}
inline double NearTo(const double* a, const double* b, const double* p) {
    double way = 0, t = 0, far2 = 0;
    for (int i = 0; i < 3; ++i) way += (b[i] - a[i]) * (b[i] - a[i]), t += (p[i] - a[i]) * (b[i] - a[i]);
    t = way > 0 ? t / way : 0;
    t = t < 0 ? 0 : t > 1 ? 1 : t;
    for (int i = 0; i < 3; ++i) far2 += (a[i] + (b[i] - a[i]) * t - p[i]) * (a[i] + (b[i] - a[i]) * t - p[i]);
    return far2;
}
struct Passing {
    bool may = false;
    bool done = false;
    int looked = 0;
    double cam[3] = {};
    float near_enough = 0;
    BYTE* sound = nullptr;
};
inline void PassAt(const double* was, const double* is, Passing& p) {
    double moved = 0;
    for (int i = 0; i < 3; ++i) moved += (is[i] - was[i]) * (is[i] - was[i]);
    if (!p.may || p.done || moved < 1e-6) return;
    if (!p.looked) {
        p.looked = -1;
        BYTE* settings = Global(kWeaponSettings);
        settings = settings ? Rd<BYTE*>(settings, 0x18) : nullptr;
        if (settings && MyCamera(p.cam)) p.near_enough = Rd<float>(settings, 0x520), p.sound = Rd<BYTE*>(settings, 0x560), p.looked = p.near_enough > 0 && p.near_enough < 1000 ? 1 : -1;
    }
    if (p.looked < 0 || !(NearTo(was, is, p.cam) < static_cast<double>(p.near_enough) * p.near_enough)) return;
    p.done = true;
    BYTE* audio = Global(kSoundSystem);
    alignas(16) const double at[4] = {p.cam[0], p.cam[1], p.cam[2], 0};
    BYTE* inst = p.sound && audio ? Call<BYTE*>(kPassBySound, p.sound, static_cast<const double*>(at)) : nullptr;
    if (!inst) return void(++g_fx.pass_silent);
    reinterpret_cast<void (*)(BYTE*)>(Rd<void*>(Rd<BYTE*>(inst, 0), 0x90))(inst);
    Call<void>(kHandSound, audio, &inst);
    ++g_fx.passed;
}
inline void PassBy(FxNote& n, LONG64 moment, Passing& p) {
    if (moment < n.start) return;
    const LONG64 from = n.heard ? n.heard : n.start, to = n.stop && n.stop < moment ? n.stop : moment;
    n.heard = moment;
    if (!p.may || p.done || to <= from || moment - from > g_echo.freq / 4) return;
    alignas(32) BYTE a[0x40], b[0x40];
    if (!FxPlace(n, from, a) || !FxPlace(n, to, b)) return;
    PassAt(reinterpret_cast<const double*>(a), reinterpret_cast<const double*>(b), p);
}
inline void PassBySafely(FxNote& n, LONG64 moment, Passing& p) {
    __try {
        PassBy(n, moment, p);
    } __except (FeatureFault(GetExceptionInformation(), &g_fx.pass_dead, "his bullets passing my camera")) {
    }
}
inline void PlayFx(bool shown) {
    const bool play = shown && TimeRuns();
    const LONG64 moment = g_show.event, clock = Clock();
    const bool still = clock - g_fx.kept >= g_echo.freq || clock < g_fx.kept;
    if (still) g_fx.kept = clock;
    Passing passing;
    passing.may = play && g_voices.on && !g_voices.dead;
    int made = 0;
    const LONG64 here = SyncHere(g_sync.since[kSyncMove], play, moment);
    for (FxNote& n : g_fx.note) {
        if (n.state != 2) continue;
        if (n.line && g_fx.pass_on && !g_fx.pass_dead) PassBySafely(n, moment, passing);
        if (n.mine && still) StillUsed(n.recipe);
        alignas(32) BYTE place[0x40];
        const bool want = play && (n.mine || n.start <= moment) && (!n.stop || n.stop > moment);
        const bool burst = play && !n.mine && !n.played && n.stop && n.stop <= moment && n.start <= moment && moment - n.start < g_echo.freq / 4;
        bool fresh = false;
        if ((want || burst) && !n.mine && !n.played && made < kFxAStep && FxPlace(n, n.line ? n.start : moment, place)) {
            n.played = StartFx(&n, place), made += n.played;
            fresh = n.line && n.played && n.mine;
            if (n.played && !n.begun) n.begun = true, SyncStarted(kSyncMove, moment, SyncFrom(n.start, here), n.missed, nullptr, n.recipe);
        }
        if (play && !n.begun && !n.mine && !n.played && n.stop && n.stop <= moment && n.stop > here && !burst) n.begun = true, SyncNever(kSyncMove, n.missed ? kWhyNotHere : kWhyLate, moment, n.start, nullptr, n.recipe);
        float size = n.size;
        uint32_t colour = n.colour;
        if (n.mine && (want || fresh) && FxPlace(n, moment, place, &size, &colour)) {
            Call<void>(kPlaceParticles, n.mine, static_cast<const BYTE*>(place));
            memcpy(n.mine + 0x2AC, &n.rate, 4), memcpy(n.mine + 0x3B0, &size, 4), memcpy(n.mine + 0x310, &colour, 4);
        }
        if (n.mine && !want && !fresh) {
            play && n.cut && n.stop && n.stop <= moment ? CutFx(&n) : FadeFx(&n);
            if (!play && !(n.line && n.stop && n.stop <= moment)) n.played = false;
        }
    }
}
inline void RunFx(bool shown, bool later = false) {
    if (g_fx.owed) g_fx.owed = false, PlayFx(g_fx.owed_shown && shown);
    FollowFx();
    RunCurtains(shown && TimeRuns(), false);
    if (g_apart) CleanMyCurtains(false);
    if (later) g_fx.owed = true, g_fx.owed_shown = shown;
    else PlayFx(shown);
    const LONG64 keep = g_two_pcs ? g_echo.freq / 2 : 4 * g_echo.freq;
    for (int i = 0; i < kFx; ++i)
        if (FxNote& n = g_my_fx[i]; n.state == 2 && !n.source && !n.mine && Clock() - n.stop > keep) FreeFx(&n);
}
inline void PlayOwedFx(bool shown) {
    if (!g_fx.owed) return;
    g_fx.owed = false;
    PlayFx(g_fx.owed_shown && shown);
}
inline void DropFx() {
    for (FxNote& n : g_fx.note)
        if (n.state == 2 && n.mine) FadeFx(&n), n.played = false;
}
inline void ForgetFx() {
    g_fx.owed = false;
    DropFx();
    for (int i = 0; i < kFx; ++i)
        if (g_my_fx[i].state >= 2) FreeFx(&g_my_fx[i]);
    RunCurtains(false, true);
    if (g_apart) CleanMyCurtains(true);
}
inline void PrepareScanners() {
    BYTE* b = g_echo.base;
    const BYTE enter[] = {0x48, 0x85, 0xD2, 0x0F, 0x84, 0xB2, 0x01, 0x00, 0x00, 0x48, 0x89, 0x5C, 0x24, 0x18, 0x55, 0x48};
    const BYTE gimmick[] = {0x48, 0x8B, 0x8D, 0x50, 0x01, 0x00, 0x00, 0x48, 0x85, 0xC9, 0x0F, 0x84, 0x90, 0x00, 0x00, 0x00, 0x48, 0x83, 0xE9, 0x80};
    const BYTE made[] = {0x48, 0x8D, 0x56, 0x40, 0xE8, 0x2C, 0xAB, 0x10, 0x02};
    const BYTE part[] = {0x4C, 0x8B, 0x71, 0x20}, effect[] = {0x48, 0x8B, 0xF1}, recipe[] = {0x4D, 0x8B, 0x7E, 0x30};
    const uint64_t was = reinterpret_cast<uint64_t>(b + kScannerEnter);
    const void* hook = reinterpret_cast<const void*>(&ScannerEnterHook);
    if (memcmp(b + kScannerEnter, enter, sizeof(enter)) || memcmp(b + 0x1E44A33, gimmick, sizeof(gimmick)) || memcmp(b + 0x30481B, made, sizeof(made)) ||
        memcmp(b + 0x3047C2, part, sizeof(part)) || memcmp(b + 0x3047D9, effect, sizeof(effect)) || memcmp(b + 0x3047E0, recipe, sizeof(recipe))) return;
    const BYTE sheet[] = {0x40, 0x53, 0x56, 0x41, 0x54, 0x41, 0x56, 0x41, 0x57, 0x48, 0x83, 0xEC, 0x40, 0x48, 0x8B, 0x41, 0x60, 0x45, 0x0F, 0xB6, 0xF9, 0x8B, 0x1A, 0x45, 0x0F, 0xB6, 0xE0, 0x4C, 0x8B, 0xF2, 0x48, 0x8B}, again[] = {0x48, 0x85, 0xC0, 0x74, 0x29, 0x48, 0x8D, 0x50, 0xE0, 0x45, 0x84, 0xE4, 0x0F, 0x84, 0x3B, 0x01, 0x00, 0x00, 0x48, 0x8B, 0x4E, 0x48, 0x41, 0xB0, 0x01, 0xE8, 0xE8, 0x1E, 0x2A, 0xFE}, asks[] = {0x8B, 0x04, 0x28, 0x39, 0x86, 0x80, 0x01, 0x00, 0x00, 0x0F, 0x45, 0xF8, 0x89, 0xBE, 0x84, 0x01, 0x00, 0x00, 0x89, 0xBE, 0x88, 0x01, 0x00, 0x00};
    g_fx.sheets = !memcmp(b + kSheetPlays, sheet, sizeof(sheet)) && !memcmp(b + 0x1E94F8A, again, sizeof(again)) && !memcmp(b + 0x1E44AB3, asks, sizeof(asks));
    g_fx.enter.Prepare(b + kScannerEnterSlot, reinterpret_cast<const BYTE*>(&was), reinterpret_cast<const BYTE*>(&hook));
}
inline bool PrepareFx(NearPage& page) {
    const BYTE move[] = {0x48, 0x8B, 0xC4, 0x48, 0x81, 0xEC, 0xC8, 0x00, 0x00, 0x00, 0x48, 0x89, 0x58, 0x10, 0x48, 0x8B};
    const BYTE make[] = {0x48, 0x89, 0x5C, 0x24, 0x08, 0x48, 0x89, 0x74, 0x24, 0x10, 0x57, 0x48, 0x81, 0xEC, 0x90, 0x00};
    BYTE* base = g_echo.base;
    if (memcmp(base + kMoveFxA, move, 16) || memcmp(base + kMoveFxB, move, 16) || memcmp(base + kMakeParticles, make, 16)) return false;
    const BYTE cut[] = {0x48, 0x89, 0x5C, 0x24, 0x10, 0x56, 0x48, 0x83, 0xEC, 0x20, 0xC6, 0x81, 0x45, 0x02, 0x00, 0x00}, cut_how[] = {0x45, 0x84, 0xD2, 0x74, 0x19}, cut_out[] = {0xE9, 0xCC, 0xAB, 0x95, 0x01};
    const BYTE at_the_hit[] = {0x33, 0xD2, 0xE8, 0xF4, 0xE7, 0xB0, 0xFE}, unlist[] = {0x40, 0x53, 0x48, 0x83, 0xEC, 0x40, 0x48, 0x89, 0x7C, 0x24, 0x60, 0x48, 0x8D, 0x99, 0xB8, 0x06};
    g_fx.cut_on = !memcmp(base + kCutParticles, cut, sizeof(cut)) && !memcmp(base + 0xAC6E42, cut_how, sizeof(cut_how)) && !memcmp(base + 0xAC6EDF, cut_out, sizeof(cut_out)) &&
                  !memcmp(base + 0x1FB85E5, at_the_hit, sizeof(at_the_hit)) && !memcmp(base + kUnlistParticles, unlist, sizeof(unlist));
    const BYTE thrown[] = {0x48, 0x89, 0x5C, 0x24, 0x20, 0x56, 0x48, 0x81, 0xEC, 0x80, 0x01, 0x00, 0x00, 0x48, 0x8B, 0x05}, kept_a[] = {0x48, 0x89, 0xBB, 0x70, 0x0B, 0x00, 0x00}, kept_b[] = {0x48, 0x89, 0xBB, 0x78, 0x0B, 0x00, 0x00};
    const BYTE launcher[] = {0x48, 0x8D, 0x9F, 0x58, 0x03, 0x00, 0x00};
    g_fx.thrown_on = !memcmp(base + kThrownLines, thrown, sizeof(thrown)) && !memcmp(base + 0x1FEE031, kept_a, sizeof(kept_a)) && !memcmp(base + 0x1FEE0CE, kept_b, sizeof(kept_b)) &&
                     !memcmp(base + 0x1FF18F6, launcher, sizeof(launcher)) && g_fx.thrown.Prepare(page, base + kThrownLines, reinterpret_cast<const void*>(&ThrownLinesHook), 5);
    const BYTE pass[] = {0x48, 0x89, 0x5C, 0x24, 0x08, 0x57, 0x48, 0x83, 0xEC, 0x30, 0x48, 0x8B, 0xFA, 0x4C, 0x8B, 0xC1}, hand[] = {0x40, 0x55, 0x57, 0x48, 0x83, 0xEC, 0x38, 0x80, 0x79, 0x20, 0x00, 0x48, 0x8B, 0xFA, 0x48, 0x8B};
    const BYTE through[] = {0x48, 0x89, 0x5C, 0x24, 0x08, 0x57, 0x48, 0x83, 0xEC, 0x20, 0x48, 0x8D, 0x99, 0x00, 0x01, 0x00}, settings_from[] = {0x48, 0x8B, 0x05, 0x85, 0x61, 0x28, 0x04}, settings[] = {0x48, 0x8B, 0x50, 0x18};
    const BYTE how_near[] = {0xC5, 0xFA, 0x10, 0x8A, 0x20, 0x05, 0x00, 0x00}, which[] = {0x48, 0x8B, 0x88, 0x60, 0x05, 0x00, 0x00}, call_pass[] = {0x49, 0x8D, 0x97, 0xC0, 0x8C, 0x29, 0x00, 0xE8, 0xA4, 0xC7, 0xB0, 0xFE};
    const BYTE starts[] = {0x48, 0x8B, 0x00, 0xFF, 0x90, 0x90, 0x00, 0x00, 0x00}, call_hand[] = {0x48, 0x8B, 0x0D, 0xA4, 0x3F, 0x1F, 0x08, 0x48, 0x8D, 0x94, 0x24, 0xF0, 0x00, 0x00, 0x00, 0xE8, 0xF7, 0xCD, 0x6D, 0x00};
    const BYTE call_cam[] = {0xE8, 0xDF, 0xE2, 0x29, 0xFE}, cam_at[] = {0xC5, 0xF8, 0x10, 0x80, 0xE8, 0x00, 0x00, 0x00};
    g_fx.pass_on = !memcmp(base + kPassBySound, pass, sizeof(pass)) && !memcmp(base + kHandSound, hand, sizeof(hand)) && !memcmp(base + kLooksThrough, through, sizeof(through)) &&
                   !memcmp(base + 0x1FB98C4, settings_from, sizeof(settings_from)) && !memcmp(base + 0x1FB98E2, settings, sizeof(settings)) && !memcmp(base + 0x1FBA760, how_near, sizeof(how_near)) &&
                   !memcmp(base + 0x1FBA7C4, which, sizeof(which)) && !memcmp(base + 0x1FBA7D0, call_pass, sizeof(call_pass)) && !memcmp(base + 0x1FBA7EC, starts, sizeof(starts)) &&
                   !memcmp(base + 0x1FBA7F5, call_hand, sizeof(call_hand)) && !memcmp(base + 0x1FB681C, call_cam, sizeof(call_cam)) && !memcmp(base + 0x1FB67E7, cam_at, sizeof(cam_at));
    return g_fx.a.Prepare(page, base + kMoveFxA, reinterpret_cast<const void*>(&MoveFxHook<0>), 10) &&
           g_fx.b.Prepare(page, base + kMoveFxB, reinterpret_cast<const void*>(&MoveFxHook<1>), 10) &&
           g_fx.make.Prepare(page, base + kMakeParticles, reinterpret_cast<const void*>(&MakeParticlesHook), 5) && (PrepareScanners(), true);
}
inline void LogLines() {
    auto state = [](bool on, LONG dead) { return !on ? " OFF (BYTES DIFFER)" : dead ? " OFF AFTER A FAULT" : ""; };
    if (g_log_now) g_log_now("his bullets' lines%s: taken away at once %d, died out instead %d | lines of things I threw%s: set-ups %ld | his bullets passing my camera%s: heard %d, no sound from the game %d",
                             state(g_fx.cut_on, g_fx.cut_dead), g_fx.cuts, g_fx.cut_not, state(g_fx.thrown_on, g_fx.thrown_dead), g_fx.thrown_mine, state(g_fx.pass_on, g_fx.pass_dead), g_fx.passed, g_fx.pass_silent);
}
inline bool OpenFx() { return g_fx.a.Enable() && g_fx.b.Enable() && g_fx.make.Enable() && (!g_fx.enter.at || g_fx.enter.Enable()) && (!g_fx.thrown_on || g_fx.thrown.Enable()); }
inline void CloseFx() { g_fx.thrown.Disable(), g_fx.enter.Disable(), g_fx.make.Disable(), g_fx.b.Disable(), g_fx.a.Disable(); }

}
