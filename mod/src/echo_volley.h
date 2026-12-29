#pragma once

namespace ds2coop {

constexpr int kVolleyTable = 44, kVolleys = 128, kVolleyQueue = 256, kVolleyOpen = 64, kVolleyLoose = 64, kVolleyDue = 192, kVolleyLines = 96, kVolleyNames = 24;
constexpr double kVolleyGather = 0.05, kVolleyApart = 0.08;
constexpr double kVolleyTold = 0.6, kVolleyFlies = 1.5;
constexpr double kVolleyFar = 300, kVolleyMuzzle = 1.5;
constexpr double kVolleyLate = 0.3, kVolleyLag = 0.25;
constexpr double kVolleyBody = 3, kVolleyDistant = 60;
constexpr double kVolleyRate = 90, kVolleyWeak = 30;
constexpr double kVolleySounds = 50, kVolleyAtOnce = 10;
constexpr int kVolleyAStep = 8;
enum : BYTE { kVolleyLine = 1, kVolleyFlash = 2, kVolleyShot = 4 };

struct VolleyAsk {
    volatile LONG ready;
    BYTE part, rank;
    uint64_t who;
    LONG64 when;
    BYTE* p;
    Id what;
    alignas(16) BYTE at[0x40];
    char name[48];
};
struct Volley {
    uint64_t key;
    LONG64 when;
    uint32_t name;
    BYTE slot;
    BYTE parts, over, spare;
    int32_t at[3], to[3];
    float flown;
    uint32_t turn, flash_turn;
    int16_t flash_at[4];
    float rate, size;
    uint32_t colour;
    Id line, flash, sound;
};
struct VolleyOpen {
    bool used;
    uint64_t who;
    BYTE* p;
    BYTE rank;
    int told;
    Volley v;
};
struct VolleyFx {
    uint64_t key;
    bool flash;
    int steps;
    LONG64 begun;
    Volley v;
};
enum class VolleyNo : BYTE { NotHere, Down, Elsewhere, Late, Files, Room, Count };
struct VolleyIn {
    bool tells, plays, sounds, weak;
    LONG64 now;
    double me[3], him[3];
    const Person *people, *his;
    const Lead* lead;
};
struct Volleys {
    Volley mine[kVolleys] = {}, his[kVolleys] = {}, inbox[kVolleyDue] = {}, due[kVolleyDue] = {};
    int waiting = 0, dues = 0;
    VolleyAsk ask[kVolleyQueue] = {}, loose[kVolleyLoose] = {};
    VolleyOpen open[kVolleyOpen] = {};
    VolleyFx fx[kVolleyLines] = {};
    FxNote note[kVolleyLines] = {};
    uint64_t seen[kVolleys] = {}, number = 0;
    int seens = 0;
    volatile LONG written = 0, lost = 0, watch = 0, dead = 0, end_dead = 0, refused = 0;
    LONG64 last = 0;
    double tokens = 0, sounds = 0;
    int told = 0, with_flash = 0, with_sound = 0, by_place = 0, alone = 0, nobody = 0, far_off = 0, full = 0, held = 0;
    int lines = 0, flashes = 0, shots = 0, silent = 0, not_led = 0, no[static_cast<int>(VolleyNo::Count)] = {}, names = 0;
    uint32_t said[kVolleyNames] = {};
    LeadSum late;
};
inline Volleys g_volleys;

constexpr int kMuzzleKeeps = 32;
constexpr double kMuzzleNear = 0.6;
struct Muzzle {
    volatile LONG written = 0, made = 0, found = 0;
    struct Seen { LONG64 when; BYTE* recipe; alignas(16) BYTE at[0x40]; uint32_t from; } seen[kMuzzleKeeps] = {};
    struct Fired { LONG64 when; uint64_t who; BYTE* recipe; double at[3]; } fired[kMuzzleKeeps] = {};
    uint32_t said[24] = {};
    volatile LONG names = 0;
    SRWLOCK lock = SRWLOCK_INIT;
};
inline Muzzle g_muzzle;

inline uint64_t CrewGunner(const BYTE* v);
inline uint64_t VolleyWho(const BYTE* e) {
    for (int i = 0; e && i < 8; ++i, e = Rd<const BYTE*>(e, 0x80))
        if (const uint64_t id = Rd<uint64_t>(e, 0x320); id >> 56 == kEnemyKind) return id;
        else if (id >> 56 == 14) return CrewGunner(e);
    return 0;
}
inline int VolleyRank(const char* name) {
    if (strstr(name, "reload") || strstr(name, "equip") || strstr(name, "_ads_") || strstr(name, "dry") || strstr(name, "empty") || strstr(name, "_lp")) return 0;
    const bool fires = strstr(name, "fire") || strstr(name, "shot") || strstr(name, "shoot");
    const bool weapon = !strncmp(name, "sd_sfx_wp", 9) || !strncmp(name, "sd_sfx_weapon", 13) || strstr(name, "gun") || strstr(name, "rifle");
    return strncmp(name, "sd_sfx_", 7) && strncmp(name, "se_sfx_", 7) ? 0 : weapon && fires ? 3 : fires ? 2 : weapon ? 1 : 0;
}
inline VolleyAsk* NewVolleyAsk(Volleys& v) {
    VolleyAsk& q = v.ask[static_cast<uint32_t>(InterlockedIncrement(&v.written) - 1) % kVolleyQueue];
    if (InterlockedCompareExchange(&q.ready, 1, 0)) return InterlockedIncrement(&v.lost), nullptr;
    return &q;
}
inline void NoteVolley(Volleys& v, BYTE part, uint64_t who, BYTE* resource, const BYTE* at, BYTE* p, BYTE rank, const char* name) {
    const Id what = Name(resource);
    if (None(what)) return;
    VolleyAsk* const q = NewVolleyAsk(v);
    if (!q) return;
    q->part = part, q->rank = rank, q->who = who, q->when = Clock(), q->what = what, q->p = p, memcpy(q->at, at, 0x40), CopyName(q->name, name);
    if (p) Hold(p);
    InterlockedExchange(&q->ready, 2);
}
inline bool VolleyWatched() { return g_volleys.watch && !g_volleys.dead && !g_echo.off; }
inline BYTE* VolleyLineOf(BYTE* bullet) {
    if (!VolleyWatched() || !bullet) return nullptr;
    __try {
        return Rd<BYTE*>(bullet, 0x220);
    } __except (FeatureFault(GetExceptionInformation(), &g_volleys.dead, "enemies' shots")) {
        return nullptr;
    }
}
inline bool AtMuzzle(const BYTE* at, const double* from) {
    double d2 = 0;
    for (int i = 0; i < 3; ++i) d2 += (Rd<double>(at, i * 8ull) - from[i]) * (Rd<double>(at, i * 8ull) - from[i]);
    return d2 < kMuzzleNear * kMuzzleNear;
}
inline void MuzzleFlash(uint64_t who, BYTE* recipe, const BYTE* at, uint32_t from) {
    Muzzle& m = g_muzzle;
    InterlockedIncrement(&m.found);
    const uint32_t kind = _byteswap_ulong(Rd<uint32_t>(recipe, 0x10));
    int i = 0;
    while (i < m.names && i < 24 && m.said[i] != kind) ++i;
    if (i == m.names && i < 24) m.said[i] = kind, InterlockedIncrement(&m.names), Event("enemies' shots: at the muzzle of one the game makes %08X (from %X)", kind, from);
    NoteVolley(g_volleys, kVolleyFlash, who, recipe, at, nullptr, 0, nullptr);
}
inline void MuzzleSeen(BYTE* recipe, const BYTE* at, uint32_t from) {
    if (!VolleyWatched() || !recipe) return;
    Muzzle& m = g_muzzle;
    const LONG64 now = Clock(), apart = static_cast<LONG64>(kVolleyApart * static_cast<double>(g_echo.freq));
    uint64_t who = 0;
    AcquireSRWLockExclusive(&m.lock);
    Muzzle::Seen& s = m.seen[static_cast<uint32_t>(m.made++) % kMuzzleKeeps];
    s.when = now, s.recipe = recipe, s.from = from, memcpy(s.at, at, 0x40);
    for (const Muzzle::Fired& f : m.fired)
        if (f.who && now - f.when < apart && f.recipe != recipe && AtMuzzle(at, f.at)) who = f.who;
    ReleaseSRWLockExclusive(&m.lock);
    if (who) MuzzleFlash(who, recipe, at, from);
}
inline void MuzzleFired(uint64_t who, BYTE* recipe, const BYTE* at) {
    Muzzle& m = g_muzzle;
    const LONG64 now = Clock(), apart = static_cast<LONG64>(kVolleyApart * static_cast<double>(g_echo.freq));
    Muzzle::Seen got[4];
    int n = 0;
    AcquireSRWLockExclusive(&m.lock);
    Muzzle::Fired& f = m.fired[static_cast<uint32_t>(m.written++) % kMuzzleKeeps];
    f.when = now, f.who = who, f.recipe = recipe, memcpy(f.at, at, 24);
    for (const Muzzle::Seen& s : m.seen)
        if (s.recipe && n < 4 && now - s.when < apart && s.recipe != recipe && AtMuzzle(s.at, f.at)) got[n++] = s;
    ReleaseSRWLockExclusive(&m.lock);
    for (int i = 0; i < n; ++i) MuzzleFlash(who, got[i].recipe, got[i].at, got[i].from);
}
inline void VolleyLineMade(BYTE* bullet, const BYTE* had) {
    if (!VolleyWatched() || !bullet) return;
    __try {
        BYTE* const line = Rd<BYTE*>(bullet, 0x220);
        if (!line || line == had) return;
        const BYTE* const by = Rd<const BYTE*>(bullet, 8);
        const uint64_t who = by ? VolleyWho(by - 0x20) : 0;
        BYTE* const recipe = Rd<BYTE*>(line, 0x298);
        if (who && recipe) NoteVolley(g_volleys, kVolleyLine, who, recipe, line + 0x20, line, 0, nullptr), MuzzleFired(who, recipe, line + 0x20);
    } __except (FeatureFault(GetExceptionInformation(), &g_volleys.dead, "enemies' shots")) {
    }
}
inline void VolleyFxMade(BYTE* owner, BYTE* p) {
    if (!VolleyWatched() || !p) return;
    __try {
        if (BYTE* const recipe = Rd<BYTE*>(p, 0x298)) NoteVolley(g_volleys, kVolleyFlash, VolleyWho(owner), recipe, p + 0x20, nullptr, 0, nullptr);
    } __except (FeatureFault(GetExceptionInformation(), &g_volleys.dead, "enemies' shots")) {
    }
}
inline void VolleySoundMade(BYTE* wrapper, BYTE* owner) {
    if (!VolleyWatched() || !owner) return;
    __try {
        BYTE* const inst = Rd<BYTE*>(wrapper, 8);
        BYTE* const sound = inst ? Loaded(Rd<BYTE*>(inst, 0x178)) : nullptr;
        if (!sound || sound[0x74] || wrapper[0x100] == 1 || !(Rd<uint32_t>(wrapper, 0x40) & 1)) return;
        char name[64];
        CopyName(name, Rd<const char*>(sound, 0xB0));
        if (const int rank = VolleyRank(name)) NoteVolley(g_volleys, kVolleyShot, VolleyWho(owner), sound, owner + 0xE8, nullptr, static_cast<BYTE>(rank), name);
    } __except (FeatureFault(GetExceptionInformation(), &g_volleys.dead, "enemies' shots")) {
    }
}

constexpr Field kVolleySent[] = {{offsetof(Volley, when), 8, true}, {offsetof(Volley, name), sizeof(Volley) - offsetof(Volley, name), false}};
inline bool GoodVolley(const Volley& e) {
    double way2 = 0;
    for (int i = 0; i < 3; ++i) {
        if (e.at[i] > 100000000 || e.at[i] < -100000000 || e.to[i] > 100000000 || e.to[i] < -100000000) return false;
        way2 += (e.to[i] - e.at[i]) * 1e-3 * ((e.to[i] - e.at[i]) * 1e-3);
    }
    return e.when > 0 && e.name && e.slot < kPeople && (e.parts & kVolleyLine) && !(e.parts & 0xF8) && e.over < 2 && way2 < 4e6 && e.flown >= 0 && e.flown <= 10 && fabsf(e.rate) <= 1e4f &&
           e.size >= 0 && e.size <= 1e4f && !None(e.line) && !None(e.flash) == ((e.parts & kVolleyFlash) != 0) && !None(e.sound) == ((e.parts & kVolleyShot) != 0);
}
inline void SetVolleyTableAt(Tables* all, Volley* list, Volleys* with) {
    if (!list || all->tables > kVolleyTable) return;
    FillTables(all, kVolleyTable);
    Table& t = all->table[kVolleyTable];
    all->tables = kVolleyTable + 1;
    t.first = reinterpret_cast<BYTE*>(list), t.stride = sizeof(Volley), t.slots = kVolleys, t.field = kVolleySent, t.fields = 2, t.with = with;
    t.live = [](const Table&, const BYTE* e, int, uint64_t* key) { return *key = As<Volley>(e).key, As<Volley>(e).key != 0; };
    t.begin = [](const Table&, BYTE* e) { As<Volley>(e).key = 0; };
    t.good = [](const Table& tb, const BYTE* e) {
        const bool good = GoodVolley(As<Volley>(e));
        if (!good) InterlockedIncrement(&static_cast<Volleys*>(tb.with)->refused);
        return good;
    };
    t.ready = [](const Table& tb, BYTE* e, uint64_t key) {
        Volleys& v = *static_cast<Volleys*>(tb.with);
        As<Volley>(e).key = key;
        if (v.waiting < kVolleyDue) v.inbox[v.waiting++] = As<Volley>(e);
        else ++v.no[static_cast<int>(VolleyNo::Room)];
    };
    t.end = [](const Table&, BYTE* e) { As<Volley>(e) = {}; };
}
inline void SetVolleyTable(Tables* all, const TableSet& in) {
    SetVolleyTableAt(all, in.shells == g_shots.his ? g_volleys.his : g_net.mine.shells && in.shells == g_net.mine.shells ? g_volleys.mine : nullptr, &g_volleys);
}

inline double VolleyFar2(const int32_t* at, const double* from) {
    double d = 0;
    for (int i = 0; i < 3; ++i) d += (at[i] * 1e-3 - from[i]) * (at[i] * 1e-3 - from[i]);
    return d;
}
inline bool VolleyPlace(const BYTE* from, int32_t* at) {
    for (int i = 0; i < 3; ++i) {
        const double v = Rd<double>(from, static_cast<size_t>(i) * 8);
        if (!(fabs(v) < 1e5)) return false;
        at[i] = static_cast<int32_t>(floor(v * 1000 + 0.5));
    }
    return true;
}
inline uint32_t VolleyTurn(const BYTE* from) {
    float turn[9], q[4];
    memcpy(turn, from + 24, 36), TurnToQuat(turn, q);
    return PackTurn(q);
}
inline void VolleyRelease(BYTE*& p) {
    if (BYTE* const was = p) p = nullptr, Call<void>(kRelease, was);
}
inline void VolleyName(Volleys& v, const VolleyAsk& q, bool taken) {
    const uint32_t id = Short(q.what);
    for (int i = 0; i < v.names; ++i)
        if (v.said[i] == id) return;
    if (v.names < kVolleyNames) v.said[v.names++] = id, Event(taken ? "enemies' shots: the sound of one is %s" : "enemies' shots: no shot near the sound %s", q.name);
}
inline bool VolleyJoin(Volleys& v, const VolleyAsk& q) {
    VolleyOpen* best = nullptr;
    LONG64 least = static_cast<LONG64>(kVolleyApart * static_cast<double>(g_echo.freq));
    double from[3];
    memcpy(from, q.at, 24);
    for (VolleyOpen& o : v.open) {
        if (!o.used || o.told >= 0 || (q.who ? q.who != o.who : !(VolleyFar2(o.v.at, from) < kVolleyMuzzle * kVolleyMuzzle))) continue;
        if (q.part == kVolleyFlash ? (o.v.parts & kVolleyFlash) != 0 : q.rank <= o.rank) continue;
        if (const LONG64 off = llabs(o.v.when - q.when); off <= least) least = off, best = &o;
    }
    if (!best) return false;
    v.by_place += !q.who;
    if (q.part == kVolleyShot) return best->rank = q.rank, best->v.sound = q.what, best->v.parts |= kVolleyShot, VolleyName(v, q, true), true;
    int32_t at[3];
    if (!VolleyPlace(q.at, at)) return true;
    for (int i = 0; i < 3; ++i) {
        const int32_t d = at[i] - best->v.at[i];
        best->v.flash_at[i] = static_cast<int16_t>(d > 5000 ? 5000 : d < -5000 ? -5000 : d);
    }
    return best->v.flash = q.what, best->v.flash_turn = VolleyTurn(q.at), best->v.parts |= kVolleyFlash, true;
}
inline void VolleyFollow(VolleyOpen& o, LONG64 now) {
    const BYTE* const p = o.p;
    const double age = static_cast<double>(now - o.v.when) / static_cast<double>(g_echo.freq);
    const bool ends = (Rd<uint32_t>(p, 8) & 0x3FFFFF) <= 1 || p[0x245] || p[0x31A];
    const float size = Rd<float>(p, 0x3B0), rate = Rd<float>(p, 0x2AC);
    VolleyPlace(p + 0x20, o.v.to), o.v.flown = static_cast<float>(age), o.v.colour = Rd<uint32_t>(p, 0x310);
    o.v.size = size >= 0 && size <= 1e4f ? size : 1, o.v.rate = fabsf(rate) <= 1e4f ? rate : 1;
    if (ends || age > kVolleyFlies) o.v.over = 1, VolleyRelease(o.p);
}
inline void VolleyTell(Volleys& v, VolleyOpen& o, const VolleyIn& in) {
    const Person* const who = in.people ? PersonOfId(in.people, o.who) : nullptr;
    if (!who || !who->name) return void(++v.nobody);
    if (!(VolleyFar2(o.v.at, in.him) < kVolleyFar * kVolleyFar) && !(VolleyFar2(o.v.to, in.him) < kVolleyFar * kVolleyFar)) return void(++v.far_off);
    if (v.tokens < 1) return void(++v.held);
    int at = 0;
    while (at < kVolleys && v.mine[at].key) ++at;
    if (at == kVolleys) return void(++v.full);
    o.v.name = who->name, o.v.slot = static_cast<BYTE>(who - in.people);
    if (!GoodVolley(o.v)) return void(++v.nobody);
    if (!v.number) v.number = static_cast<uint64_t>(in.now >> 8);
    o.v.key = 1ull << 63 | ++v.number, v.mine[at] = o.v, o.told = at, v.tokens -= 1;
    ++v.told, v.with_flash += (o.v.parts & kVolleyFlash) != 0, v.with_sound += (o.v.parts & kVolleyShot) != 0;
}
inline void VolleyQuiet(Volleys& v) {
    for (VolleyOpen& o : v.open) VolleyRelease(o.p), o = {};
    for (VolleyAsk& q : v.ask)
        if (q.ready == 2) VolleyRelease(q.p), InterlockedExchange(&q.ready, 0);
    for (VolleyAsk& q : v.loose) q.ready = 0;
    for (Volley& e : v.mine) e = {};
}
inline void TellVolleys(Volleys& v, const VolleyIn& in, double dt) {
    const double f = static_cast<double>(g_echo.freq), rate = in.weak ? kVolleyWeak : kVolleyRate;
    v.tokens += dt * rate, v.tokens = v.tokens > rate / 3 ? rate / 3 : v.tokens;
    const uint32_t first = static_cast<uint32_t>(v.written);
    for (int i = 0; i < kVolleyQueue; ++i) {
        VolleyAsk& q = v.ask[(first + static_cast<uint32_t>(i)) % kVolleyQueue];
        if (q.ready != 2) continue;
        if (q.part == kVolleyLine) {
            VolleyOpen* to = nullptr;
            for (VolleyOpen& o : v.open)
                if (!o.used) { to = &o; break; }
            Volley e = {};
            if (to && VolleyPlace(q.at, e.at)) e.when = q.when, e.parts = kVolleyLine, e.line = q.what, e.turn = VolleyTurn(q.at), *to = {true, q.who, q.p, 0, -1, e};
            else ++v.full, VolleyRelease(q.p);
        } else {
            VolleyAsk* to = &v.loose[0];
            for (VolleyAsk& l : v.loose)
                if (!l.ready) { to = &l; break; }
                else if (l.when < to->when) to = &l;
            const LONG was = q.ready;
            memcpy(static_cast<void*>(to), &q, sizeof(q)), to->ready = was;
        }
        q.p = nullptr, InterlockedExchange(&q.ready, 0);
    }
    for (VolleyAsk& q : v.loose) {
        if (!q.ready) continue;
        if (VolleyJoin(v, q)) q.ready = 0;
        else if (static_cast<double>(in.now - q.when) > kVolleyApart * 1.5 * f) {
            if (q.who) ++v.alone;
            if (q.who && q.part == kVolleyShot) VolleyName(v, q, false);
            q.ready = 0;
        }
    }
    for (VolleyOpen& o : v.open) {
        if (!o.used) continue;
        if (o.p) VolleyFollow(o, in.now);
        if (o.told < 0) {
            if (static_cast<double>(in.now - o.v.when) < kVolleyGather * f) continue;
            VolleyTell(v, o, in);
            if (o.told < 0) { VolleyRelease(o.p), o = {}; continue; }
        } else if (o.v.over && v.mine[o.told].key == o.v.key) v.mine[o.told] = o.v;
        if (!o.p) o = {};
    }
    for (Volley& e : v.mine)
        if (e.key && static_cast<double>(in.now - e.when) > (e.over ? kVolleyTold : kVolleyTold + kVolleyFlies) * f) e = {};
}

inline void VolleyEnd(Volleys& v, int i, bool cut) {
    FxNote& n = v.note[i];
    if (n.mine) cut ? CutFx(&n) : FadeFx(&n);
    v.fx[i].key = 0;
}
inline void VolleyNobody(Volleys& v) {
    v.waiting = v.dues = 0;
    for (int i = 0; i < kVolleyLines; ++i)
        if (v.fx[i].key || v.note[i].mine) VolleyEnd(v, i, false);
}
inline void VolleyAt(const Volley& e, double age, BYTE* place) {
    const double w = e.flown > 0.001f ? (e.over && age > e.flown ? 1 : age / e.flown) : e.over ? 1 : 0;
    double at[3];
    float q[4];
    for (int k = 0; k < 3; ++k) at[k] = (e.at[k] + static_cast<double>(e.to[k] - e.at[k]) * w) / 1000;
    UnpackTurn(e.turn, q), LeadGround(at, q, place);
}
inline bool VolleyMake(Volleys& v, const Volley& e, bool flash, LONG64 now) {
    int i = 0;
    while (i < kVolleyLines && v.fx[i].key) ++i;
    if (i == kVolleyLines) return ++v.no[static_cast<int>(VolleyNo::Room)], false;
    FxNote& n = v.note[i];
    n.recipe = flash ? e.flash : e.line, n.missed = false, n.mine = nullptr;
    const uint32_t chance = static_cast<uint32_t>(e.key) * 2654435761u;
    n.seed[0] = chance, n.seed[1] = chance ^ 0x5bd1e995, n.seed[2] = chance >> 7, n.order = 0;
    alignas(32) BYTE place[0x40];
    if (flash) {
        double at[3];
        float q[4];
        for (int k = 0; k < 3; ++k) at[k] = (e.at[k] + e.flash_at[k]) / 1000.0;
        UnpackTurn(e.flash_turn, q), LeadGround(at, q, place);
    } else VolleyAt(e, 0, place);
    StartFx(&n, place);
    if (!n.mine) return ++v.no[static_cast<int>(VolleyNo::Files)], false;
    VolleyFx& x = v.fx[i];
    x.key = e.key, x.flash = flash, x.steps = 0, x.begun = now, x.v = e;
    return ++(flash ? v.flashes : v.lines), true;
}
inline void VolleyHeard(Volleys& v, const Volley& e, const VolleyIn& in) {
    BYTE *const sound = Find(e.sound, Kind::Sound), *const audio = Global(kSoundSystem);
    if (!sound) return void(++v.no[static_cast<int>(VolleyNo::Files)]);
    char name[64];
    CopyName(name, Rd<const char*>(sound, 0xB0));
    const float reach = ReachAt(sound);
    if (!in.sounds || !audio || !audio[0x20] || !g_fx.pass_on || sound[0x74] || !VolleyRank(name) || v.sounds < 1 || !(VolleyFar2(e.at, in.me) < static_cast<double>(reach) * reach)) return void(++v.silent);
    alignas(16) const double at[4] = {e.at[0] / 1000.0, e.at[1] / 1000.0, e.at[2] / 1000.0, 0};
    BYTE* inst = Call<BYTE*>(kPassBySound, sound, static_cast<const double*>(at));
    if (!inst) return void(++v.silent);
    v.sounds -= 1, ++v.shots;
    reinterpret_cast<void (*)(BYTE*)>(Rd<void*>(Rd<BYTE*>(inst, 0), 0x90))(inst);
    Call<void>(kHandSound, audio, &inst);
}
inline int VolleyIsDue(Volleys& v, const Volley& e, const VolleyIn& in) {
    const auto never = [&](VolleyNo why) { return ++v.no[static_cast<int>(why)], -1; };
    const double f = static_cast<double>(g_echo.freq);
    const Person& there = in.his[e.slot];
    CalledSo how;
    const Person* const here = there.state == 2 && there.name == e.name ? PersonCalled(in.people, there.name, there.spot, there.kind, there.area, &how) : nullptr;
    const Led* led = nullptr;
    if (here)
        for (const Led& d : in.lead->led)
            if (d.led && d.id == here->id) led = &d;
    const LONG64 moment = in.now - (in.lead->skewed ? in.lead->skew : 0) - static_cast<LONG64>((led ? led->lag : kVolleyLag) * f);
    if (moment < e.when) return e.when - moment > g_echo.freq * 3 ? never(VolleyNo::Late) : 0;
    if (static_cast<double>(moment - e.when) > kVolleyLate * f) return never(VolleyNo::Late);
    BYTE *const body = here ? PuppetBody(here->id) : nullptr, *const low = body ? PuppetLow(body) : nullptr;
    if (!low) return never(VolleyNo::NotHere);
    if (Rd<int>(low, 0x2D8) != 1) return never(VolleyNo::Down);
    if (!led) {
        double off2 = 0;
        for (int k = 0; k < 3; ++k) off2 += (e.at[k] * 1e-3 - Rd<double>(body, 0xE8 + static_cast<size_t>(k) * 8)) * (e.at[k] * 1e-3 - Rd<double>(body, 0xE8 + static_cast<size_t>(k) * 8));
        if (!(off2 < kVolleyBody * kVolleyBody) && VolleyFar2(e.at, in.me) < kVolleyDistant * kVolleyDistant) return never(VolleyNo::Elsewhere);
        ++v.not_led;
    }
    v.late.Add(static_cast<double>(moment - e.when) / f);
    return 1;
}
inline void PlayVolleys(Volleys& v, const VolleyIn& in, double dt) {
    const double f = static_cast<double>(g_echo.freq);
    v.sounds += dt * kVolleySounds, v.sounds = v.sounds > kVolleyAtOnce ? kVolleyAtOnce : v.sounds;
    for (int i = 0; i < v.waiting; ++i) {
        const Volley& e = v.inbox[i];
        bool again = false;
        for (uint64_t k : v.seen) again = again || k == e.key;
        if (again) continue;
        v.seen[v.seens++ % kVolleys] = e.key;
        if (v.dues < kVolleyDue) v.due[v.dues++] = e;
        else ++v.no[static_cast<int>(VolleyNo::Room)];
    }
    v.waiting = 0;
    const auto newest = [&](Volley& e) {
        for (const Volley& h : v.his)
            if (h.key == e.key && !e.over) return void(e = h);
    };
    Passing passing;
    passing.may = in.sounds;
    for (int i = 0; i < kVolleyLines; ++i) {
        VolleyFx& x = v.fx[i];
        if (!x.key) continue;
        newest(x.v), ++x.steps;
        const double age = static_cast<double>(in.now - x.begun) / f, before = age - dt;
        if (x.flash) { VolleyEnd(v, i, false); continue; }
        alignas(32) BYTE place[0x40], was[0x40];
        VolleyAt(x.v, age, place), VolleyAt(x.v, before > 0 ? before : 0, was);
        if (g_fx.pass_on && !g_fx.pass_dead) PassAt(reinterpret_cast<const double*>(was), reinterpret_cast<const double*>(place), passing);
        if ((x.v.over && before >= x.v.flown) || age > kVolleyFlies) { VolleyEnd(v, i, true); continue; }
        BYTE* const p = v.note[i].mine;
        Call<void>(kPlaceParticles, p, static_cast<const BYTE*>(place));
        memcpy(p + 0x2AC, &x.v.rate, 4), memcpy(p + 0x3B0, &x.v.size, 4), memcpy(p + 0x310, &x.v.colour, 4);
    }
    int made = 0, left = 0;
    for (int i = 0; i < v.dues; ++i) {
        Volley e = v.due[i];
        newest(e);
        const int now = made < kVolleyAStep ? VolleyIsDue(v, e, in) : 0;
        if (now > 0) {
            made += VolleyMake(v, e, false, in.now);
            if (e.parts & kVolleyFlash) made += VolleyMake(v, e, true, in.now);
            if (e.parts & kVolleyShot) VolleyHeard(v, e, in);
        } else if (!now) {
            Find(e.line, Kind::MoveEffect);
            if (e.parts & kVolleyFlash) Find(e.flash, Kind::MoveEffect);
            if (e.parts & kVolleyShot) Find(e.sound, Kind::Sound);
            v.due[left++] = e;
        }
    }
    v.dues = left;
}
inline void VolleyStep(Volleys& v, const VolleyIn& in) {
    const double dt = v.last && in.now > v.last ? static_cast<double>(in.now - v.last) / static_cast<double>(g_echo.freq) : 0;
    v.last = in.now;
    InterlockedExchange(&v.watch, in.tells);
    if (in.tells) TellVolleys(v, in, dt > 0.1 ? 0.1 : dt);
    else VolleyQuiet(v);
    if (in.plays) PlayVolleys(v, in, dt > 0.1 ? 0.1 : dt);
    else VolleyNobody(v);
}
inline VolleyIn VolleyInNow(bool world) {
    const HurtIn gate = HurtInNow(world);
    VolleyIn in = {};
    in.now = gate.now, in.tells = gate.tells, in.plays = gate.plays && !(g_echo.s.bits0 & kLeaveBits), in.sounds = g_voices.on && !g_voices.dead && !g_ears.deaf;
    if (gate.tells || gate.plays) memcpy(in.me, gate.me, 24), memcpy(in.him, gate.him, 24);
    in.people = g_people.mine, in.his = g_people.his, in.lead = &g_lead;
    if (in.tells) in.weak = LeadInNow(world).weak;
    return in;
}
inline void VolleyStep(bool world) {
    Volleys& v = g_volleys;
    if (!v.dead) Guarded(&v.dead, "enemies' shots", [&] { VolleyStep(v, VolleyInNow(world)); });
    if (!v.dead || v.end_dead) return;
    InterlockedExchange(&v.watch, 0);
    Guarded(&v.end_dead, "enemies' shots end", [&] { VolleyQuiet(v), VolleyNobody(v); });
}
inline void LogVolleys() {
    Volleys& v = g_volleys;
    if (!g_log_now || !(g_two_pcs || v.dead)) return;
    const auto no = [&](VolleyNo w) { return v.no[static_cast<int>(w)]; };
    const char* const off = v.dead ? " (OFF AFTER A FAULT)" : "";
    if (OwnsPeople())
        g_log_now("enemies' shots%s: told %d, with a flash %d, with a sound %d | flash or sound known only by its place %d, without a bullet %d | not told: nobody on the list %d, too far %d, no room %d, too many %d, lost %ld",
                  off, v.told, v.with_flash, v.with_sound, v.by_place, v.alone, v.nobody, v.far_off, v.full, v.held, v.lost);
    else
        g_log_now("enemies' shots%s: lines %d, flashes %d, sounds %d (silent %d), %.0f ms after his moment, %.0f at most | of somebody not led %d | not shown: not here %d, lies here %d, stands elsewhere %d, too late %d, "
                  "file not here %d, no room %d, refused %ld",
                  off, v.lines, v.flashes, v.shots, v.silent, v.late.Mean() * 1000, v.late.most * 1000.0f, v.not_led, no(VolleyNo::NotHere), no(VolleyNo::Down), no(VolleyNo::Elsewhere), no(VolleyNo::Late),
                  no(VolleyNo::Files), no(VolleyNo::Room), v.refused);
    v.late = {};
}

}
