#pragma once

namespace ds2coop {

constexpr uint32_t kStreamingManager = 0x6266938;
constexpr uint32_t kManagerVtable = 0x3453158;
constexpr uint32_t kSystemVtable = 0x34532A0;
constexpr uint32_t kRegisterRef = 0x26D9AD0;
constexpr uint32_t kWantRef = 0x26DADA0;
constexpr uint32_t kDropRef = 0x26D9C30;
constexpr uint32_t kResetRef = 0x26E4EC0;
constexpr uint32_t kFindLoaded = 0x26F7550;
constexpr uint32_t kFindRoot = 0xB45170;
constexpr uint32_t kGraphVtable = 0x3454B08;
constexpr uint32_t kEmptyString = 0x3B34CA0;
constexpr uint32_t kBodyVariantVtable = 0x3245A40;
constexpr uint32_t kFadeType = 0x3382590, kVariationType = 0x313D968, kEffectType = 0x31391E8, kMaterialType = 0x33F1CD0, kMoveEffectType = 0x3410350;
constexpr uint32_t kTypeStreamingControl = 0x4351A80;

constexpr int kLoadSlots = 64, kLoadingAtOnce = 8, kRefusedIds = 64, kKinds = static_cast<int>(Kind::Count);
constexpr double kLoadWait = 15, kRefuseFor = 60, kCensusAfter = 60, kPlaceWait = 2;
static_assert(kSoundWait == kLoadWait, "a lasting sound waits as long as the loader tries");

struct GamePath {
    const char* text;
    uint32_t hash, unused;
};
struct LoadSlot {
    Id id;
    void* ref;
    LONG64 asked;
    bool arrived;
    Kind kind;
};
struct RefusedId {
    Id id;
    LONG64 until;
    Kind kind;
};
struct KindSeen {
    uint32_t first;
    LONG others;
};
struct Loader {
    volatile LONG dead = 0, census_dead = 0;
    bool calm = false;
    LoadSlot slot[kLoadSlots] = {};
    RefusedId refused[kRefusedIds] = {};
    int next_refused = 0;
    KindSeen kind[kKinds] = {};
    volatile LONG give_back_dead = 0;
    LONG not_ready = 0, from_game = 0, asked = 0, arrived = 0, gave_up = 0, wrong_kind = 0, waited = 0, let_go = 0, refusing = 0, not_root = 0;
    LONG no_place = 0;
    LONG own_place = 0;
    LONG too_big = 0;
    uint32_t odd_type = 0;
    Kind odd_kind = Kind::Any;
    double slowest = 0;
    LONG64 calm_since = 0;
    bool census = false;
    int variants = 0, variants_loaded = 0, test_type = -1, test_state = 0;
    Id test = {};
    LONG64 test_from = 0;
};
inline Loader g_load;

inline const char* KindName(Kind k) {
    static const char* const names[kKinds] = {"any", "model", "look", "fade", "variation", "sound", "effect", "move effect", "lamp", "material", "body variant"};
    const int i = static_cast<int>(k);
    return i >= 0 && i < kKinds ? names[i] : "?";
}
inline const char* ModelTypeName(int t) {
    static const char* const names[] = {"suit", "porter", "private room", "skeleton", "apathetic", "naked", "jacket", "naked top", "body bag"};
    return t >= 0 && t < 9 ? names[t] : "?";
}

inline bool LoaderKnown() {
    const BYTE* b = g_echo.base;
    const BYTE reg[] = {0x48, 0x89, 0x5C, 0x24, 0x08, 0x48, 0x89, 0x6C, 0x24, 0x10, 0x48, 0x89, 0x74, 0x24, 0x18, 0x48, 0x89, 0x7C, 0x24, 0x20, 0x41, 0x56, 0x48, 0x83,
                        0xEC, 0x20, 0x33, 0xDB, 0x49, 0x8B, 0xF1, 0x4D, 0x8B, 0xF0, 0x48, 0x8B, 0xFA, 0x48, 0x8B, 0xE9, 0x48, 0x39, 0x1A, 0x75, 0x1E, 0xB9, 0x10, 0x00};
    const BYTE want[] = {0x4C, 0x8B, 0x0A, 0x4D, 0x85, 0xC9, 0x74, 0x24, 0x4D, 0x8B, 0x09, 0x4D, 0x85, 0xC9, 0x74, 0x1C, 0x49, 0x8B, 0x41, 0x18, 0x49, 0x0B, 0x41, 0x10,
                         0x74, 0x12, 0x45, 0x84, 0xC0, 0x74, 0x08, 0x45, 0x33, 0xC9, 0xE9, 0x09, 0x00, 0x00, 0x00, 0xE9, 0x34, 0x04, 0x00, 0x00, 0xC3, 0xCC, 0xCC, 0xCC};
    const BYTE reset[] = {0x40, 0x53, 0x48, 0x83, 0xEC, 0x20, 0x48, 0x8B, 0x01, 0x48, 0x8B, 0xD9, 0x48, 0x85, 0xC0, 0x74, 0x6C, 0x48, 0x83, 0x38, 0x00, 0x74, 0x55, 0x48,
                          0x8B, 0x40, 0x08, 0x48, 0xB9, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0x0F, 0x00, 0x48, 0x89, 0x7C, 0x24, 0x30, 0x48, 0x8B, 0xF8, 0x48, 0xC1, 0xE8};
    const BYTE find[] = {0x48, 0x89, 0x5C, 0x24, 0x08, 0x48, 0x89, 0x6C, 0x24, 0x10, 0x48, 0x89, 0x74, 0x24, 0x18, 0x48, 0x89, 0x7C, 0x24, 0x20, 0x41, 0x56, 0x48, 0x83,
                         0xEC, 0x20, 0x48, 0x8D, 0x99, 0xA8, 0x00, 0x00, 0x00, 0x48, 0x8B, 0xF1, 0x48, 0x8B, 0xCB, 0x41, 0x8B, 0xE9, 0x49, 0x8B, 0xF8, 0xFF, 0x15, 0x65};
    const BYTE known[] = {0x48, 0x83, 0xEC, 0x28, 0x48, 0x8B, 0x89, 0xC8, 0x00, 0x00, 0x00, 0x4C, 0x8D, 0x44, 0x24, 0x30, 0x48, 0x81, 0xC1, 0x20, 0x01, 0x00, 0x00, 0xE8, 0x44, 0xE3, 0x44, 0xFE};
    const BYTE root[] = {0x48, 0x89, 0x5C, 0x24, 0x08, 0x48, 0x89, 0x74, 0x24, 0x10, 0x48, 0x89, 0x7C, 0x24, 0x18, 0x4C, 0x89, 0x74, 0x24, 0x20, 0x4C, 0x8B, 0x09, 0x4D, 0x8B, 0xF0, 0x4D, 0x85, 0xC9, 0x0F, 0x84},
               answer[] = {0x4A, 0x8B, 0x44, 0x08, 0x10, 0x49, 0x89, 0x06, 0xB0, 0x01};
    const BYTE sys_at[] = {0x48, 0x8B, 0x89, 0x78, 0x05, 0x00, 0x00}, arrives[] = {0x48, 0x89, 0x5F, 0x20}, id_at[] = {0xC5, 0xF8, 0x11, 0x43, 0x10};
    auto to = [&](uint32_t at, uint32_t target) { return at + 7 + Rd<int32_t>(b, at + 3) == target; };
    auto slot = [&](uint32_t vtable, int at, uint32_t fn) { return Rd<const BYTE*>(b, vtable + at) == b + fn; };
    return !memcmp(b + kRegisterRef, reg, sizeof(reg)) && !memcmp(b + kWantRef, want, sizeof(want)) && !memcmp(b + kResetRef, reset, sizeof(reset)) &&
           !memcmp(b + 0x26F6E10, known, sizeof(known)) && !memcmp(b + kFindRoot, root, sizeof(root)) && !memcmp(b + 0xB45278, answer, sizeof(answer)) &&
           !memcmp(b + kFindLoaded, find, sizeof(find)) && !memcmp(b + 0x26D9F42, sys_at, sizeof(sys_at)) && !memcmp(b + 0x26DAFD9, arrives, sizeof(arrives)) &&
           !memcmp(b + 0x26D9A45, id_at, sizeof(id_at)) && to(0xE7AA9C, kStreamingManager) && to(0x26D9A0C, kEmptyString) && slot(kManagerVtable, 0x10, kRegisterRef) &&
           slot(kManagerVtable, 0x28, kDropRef) && slot(kManagerVtable, 0x40, kWantRef) && slot(kSystemVtable, 0x80, kFindLoaded);
}
inline void CheckLoader() {
    if (!LoaderKnown()) InterlockedExchange(&g_load.dead, 1), Event("loader: the game's bytes differ, his side finds only what this PC named itself (as in step 1)");
}

inline BYTE* LoadManager() {
    BYTE* m = Global(kStreamingManager);
    if (!m || Rd<BYTE*>(m, 0) != g_echo.base + kManagerVtable) return nullptr;
    BYTE* s = Rd<BYTE*>(m, 0x578);
    return s && Rd<BYTE*>(s, 0) == g_echo.base + kSystemVtable ? m : nullptr;
}
inline bool CanAsk(BYTE* manager, const Id& id) {
    BYTE* const graph = Rd<BYTE*>(Rd<BYTE*>(manager, 0x578), 0xC8);
    if (None(id) || !graph || Rd<BYTE*>(graph, 0) != g_echo.base + kGraphVtable) return false;
    BYTE* file = nullptr;
    return reinterpret_cast<uint8_t (*)(BYTE*, const Id*, BYTE**)>(g_echo.base + kFindRoot)(graph + 0x120, &id, &file) && file;
}
inline BYTE* LoadedThing(BYTE* manager, const Id& id) {
    BYTE* out = nullptr;
    const uint8_t ok = reinterpret_cast<uint8_t (*)(BYTE*, void*, const Id*, uint8_t, BYTE**)>(g_echo.base + kFindLoaded)(Rd<BYTE*>(manager, 0x578), nullptr, &id, 1, &out);
    if (!ok && out) GiveBack(out), out = nullptr;
    return out;
}
inline uint64_t TypeOf(const BYTE* thing) { return Rd<uint64_t>(thing, 0) - reinterpret_cast<uint64_t>(g_echo.base); }
inline bool KindFits(BYTE* thing, Kind k, const Id& id) {
    if (!(IdOf(thing) == id)) return false;
    const uint32_t want = k == Kind::Model ? kModelResourceVtable : k == Kind::Art ? kArtPartsResourceVtable : k == Kind::BodyVariant ? kBodyVariantVtable : k == Kind::Fade ? kFadeType :
                          k == Kind::Variation ? kVariationType : k == Kind::Effect ? kEffectType : k == Kind::Material ? kMaterialType : k == Kind::MoveEffect ? kMoveEffectType : 0;
    if (!want || TypeOf(thing) == want || (k == Kind::Model && TypeOf(thing) == kPlainModelResource)) return true;
    if (!g_load.odd_type) g_load.odd_type = static_cast<uint32_t>(TypeOf(thing)), g_load.odd_kind = k;
    return false;
}
inline void Learn(const BYTE* thing, Kind k) {
    if (k == Kind::Any) return;
    KindSeen& s = g_load.kind[static_cast<int>(k)];
    const uint32_t vt = static_cast<uint32_t>(TypeOf(thing));
    if (!s.first) s.first = vt;
    else if (s.first != vt) ++s.others;
}
inline bool IsRefused(const Id& id, Kind kind) {
    for (const RefusedId& r : g_load.refused)
        if (r.id == id && (r.kind == Kind::Any || r.kind == kind) && Clock() < r.until) return true;
    return false;
}
inline void Refuse(const Id& id, Kind kind, double seconds = kRefuseFor) {
    g_load.refused[g_load.next_refused++ % kRefusedIds] = {id, Clock() + static_cast<LONG64>(seconds * static_cast<double>(g_echo.freq)), kind};
}
inline void Unrefuse(const Id& id) {
    for (RefusedId& r : g_load.refused)
        if (r.id == id) r.until = 0;
}
inline void LetGo(LoadSlot& s) {
    if (s.ref) reinterpret_cast<void (*)(void**)>(g_echo.base + kResetRef)(&s.ref);
    s.id = {}, s.asked = 0, s.arrived = false, s.kind = Kind::Any;
    ++g_load.let_go;
}
inline void FileLook(const Id& id, BYTE* mine, const IdEntry& e);
inline BYTE* FromPlace(BYTE* manager, const Id& id, Kind kind, const Filed& place, bool own);
inline void Unpin(uint32_t cover);
inline bool PlacesWork();
inline bool RootTooBig(BYTE* manager, const Id& id);
inline void LoaderForget(const IdEntry& e) {
    for (LoadSlot& s : g_load.slot)
        if (s.asked && s.id == e.id) Guarded(&g_load.dead, "loader", [&] { LetGo(s); });
    Unpin(e.cover);
}
inline BYTE* FromGameOrAsk(const Id& id, Kind kind) {
    Loader& l = g_load;
    BYTE* manager = LoadManager();
    if (!manager) return ++l.not_ready, nullptr;
    for (const LoadSlot& s : l.slot)
        if (s.asked && s.id == id) return nullptr;
    if (IsRefused(id, kind)) return ++l.refusing, nullptr;
    if (BYTE* t = LoadedThing(manager, id)) {
        BYTE* kept = nullptr;
        bool first = false;
        if (!KindFits(t, kind, id)) ++l.wrong_kind, Refuse(id, kind);
        else if (Learn(t, kind), !None(Name(t))) kept = InMyTable(id, &first);
        GiveBack(t);
        if (kept) ++l.from_game;
        return kept;
    }
    const Filed* p = PlacesWork() ? HisFiled(id) : nullptr;
    Filed mine = {};
    if (const KnownPlace* k = !p && PlacesWork() ? KnownOf(id) : nullptr) mine.id = id, mine.file = k->file, mine.number = k->number, p = &mine;
    if (p) {
        BYTE* const got = FromPlace(manager, id, kind, *p, p == &mine);
        if (got && p == &mine) ++l.own_place;
        return got;
    }
    if (!CanAsk(manager, id)) {
        if (g_apart) return ++l.no_place, Refuse(id, Kind::Any, kPlaceWait), nullptr;
        if (++l.not_root <= 24) Event("loader: %s %08X is not here, and the game's files do not name it: left out, not asked for", KindName(kind), Short(id));
        return Refuse(id, Kind::Any), nullptr;
    }
    if (RootTooBig(manager, id)) return ++l.too_big, Refuse(id, Kind::Any), nullptr;
    int asking = 0;
    LoadSlot* open = nullptr;
    for (LoadSlot& s : l.slot) {
        if (s.asked && !s.arrived) ++asking;
        if (!s.asked && !open) open = &s;
    }
    if (asking >= kLoadingAtOnce || !open) return ++l.waited, nullptr;
    const GamePath path = {reinterpret_cast<const char*>(g_echo.base + kEmptyString), 0xFFFFFFFFu, 0};
    open->id = id, open->kind = kind, open->asked = Clock(), open->arrived = false;
    reinterpret_cast<void (*)(BYTE*, void**, const GamePath*, const Id*)>(g_echo.base + kRegisterRef)(manager, &open->ref, &path, &open->id);
    reinterpret_cast<void (*)(BYTE*, void**, uint8_t)>(g_echo.base + kWantRef)(manager, &open->ref, 1);
    ++l.asked;
    return nullptr;
}
inline BYTE* Find(const Id& id, Kind kind) {
    if (None(id)) return nullptr;
    Loader& l = g_load;
    bool first = false;
    IdEntry e;
    if (BYTE* mine = InMyTable(id, &first, &e)) {
        InterlockedIncrement(&g_ids.found);
        if (!KindFits(mine, kind, id)) return ++l.wrong_kind, nullptr;
        if (first) Learn(mine, kind);
        if (e.checked != 2 && l.calm) FileLook(id, mine, e);
        return mine;
    }
    InterlockedIncrement(&g_ids.missing);
    BYTE* got = nullptr;
    if (l.calm) Guarded(&l.dead, "loader", [&] { got = FromGameOrAsk(id, kind); });
    return got;
}

inline void Census(BYTE* sam) {
    Loader& l = g_load;
    const double freq = static_cast<double>(g_echo.freq);
    if (!sam || !l.calm) return;
    if (!l.census) {
        if (!l.calm_since || static_cast<double>(Clock() - l.calm_since) < kCensusAfter * freq) return;
        l.census = true;
        BYTE* part = static_cast<BYTE*>(reinterpret_cast<void* (*)(void*, const void*)>(g_echo.base + kFindComponent)(sam + 0xA0, g_echo.base + kTypeStreamingControl));
        BYTE* res = part ? Rd<BYTE*>(part, 0x30) : nullptr;
        const int n = res ? Rd<int>(res, 0x20) : 0;
        BYTE* defs = res ? Rd<BYTE*>(res, 0x28) : nullptr;
        char missing[120] = {};
        for (int i = 0; defs && i < n && i < 16; ++i) {
            BYTE* const def = defs + i * 0x20;
            BYTE* const holder = Rd<BYTE*>(def, 0x18);
            BYTE* const link = holder ? Rd<BYTE*>(holder, 0) : nullptr;
            if (!link) continue;
            ++l.variants;
            const Id id = Rd<Id>(link, 0x10);
            if (Rd<BYTE*>(link, 0x20)) {
                ++l.variants_loaded;
                continue;
            }
            if (missing[0]) strncat_s(missing, ", ", _TRUNCATE);
            strncat_s(missing, ModelTypeName(def[8]), _TRUNCATE);
            if (None(l.test) && !None(id) && !g_two_pcs) l.test = id, l.test_type = def[8];
        }
        Event("loader: Sam's streamed body variants %d, loaded %d, not loaded: %s%s", l.variants, l.variants_loaded, missing[0] ? missing : "none", part ? "" : " (Sam has no streaming part)");
        if (!None(l.test)) l.test_from = Clock(), l.test_state = 1;
        return;
    }
    if (l.test_state != 1) return;
    const LONG from_game = l.from_game;
    if (Find(l.test, Kind::BodyVariant)) {
        l.test_state = l.from_game != from_game ? 4 : 2;
        const double ms = static_cast<double>(Clock() - l.test_from) * 1000.0 / freq;
        Event("loader: test load of the %s body variant %08X: %s after %.0f ms", ModelTypeName(l.test_type), Short(l.test), l.test_state == 4 ? "it was loaded already" : "ARRIVED", ms);
    } else if (IsRefused(l.test, Kind::BodyVariant)) {
        l.test_state = 3;
        Event("loader: test load of the %s body variant %08X GAVE UP after %.0f s", ModelTypeName(l.test_type), Short(l.test), kLoadWait);
    }
}

inline void LoadStep(bool calm, BYTE* sam) {
    Loader& l = g_load;
    l.calm = calm && !l.dead;
    if (!calm) l.calm_since = 0;
    else if (!l.calm_since) l.calm_since = Clock();
    if (l.dead && !calm) Guarded(&l.give_back_dead, "loader, giving back", [&] {
        for (LoadSlot& s : l.slot)
            if (s.asked) LetGo(s);
    });
    Guarded(&l.dead, "loader", [&] {
        const LONG64 now = Clock(), wait = static_cast<LONG64>(kLoadWait * static_cast<double>(g_echo.freq));
        for (LoadSlot& s : l.slot) {
            if (!s.asked || (s.arrived && calm)) continue;
            if (!calm) {
                LetGo(s);
                continue;
            }
            BYTE* const link = s.ref ? Rd<BYTE*>(s.ref, 0) : nullptr;
            BYTE* const thing = link ? Rd<BYTE*>(link, 0x20) : nullptr;
            if (thing) {
                bool first = false;
                if (!KindFits(thing, s.kind, s.id)) {
                    ++l.wrong_kind, Refuse(s.id, s.kind), LetGo(s);
                } else if (Learn(thing, s.kind), !None(Name(thing)) && InMyTable(s.id, &first)) {
                    s.arrived = true, ++l.arrived;
                    const double ms = static_cast<double>(now - s.asked) * 1000.0 / static_cast<double>(g_echo.freq);
                    if (ms > l.slowest) l.slowest = ms;
                } else {
                    ++l.waited, LetGo(s);
                }
            } else if (now - s.asked > wait) {
                ++l.gave_up, Refuse(s.id, Kind::Any), LetGo(s);
            }
        }
    });
    if (!l.dead) Guarded(&l.census_dead, "loader census", [&] { Census(sam); });
}

}
