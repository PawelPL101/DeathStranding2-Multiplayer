#pragma once

namespace ds2coop {

constexpr uint32_t kHarmRun = 0x18AEE30;
constexpr uint32_t kAttackOf = 0x1FBE9C0;
constexpr uint32_t kBanditHarm = 0x33553C0;
constexpr uint32_t kMustUpdate = 0x1315F0;
constexpr uint32_t kRemembers = 0x1A45FC0;
constexpr uint32_t kRemember = 0x18999F0;
constexpr int kHarmSlots = 64, kHarmRoom = 32, kHarmGather = 64;
constexpr float kHarmMost = 1e5f, kHarmMargin = 8, kHarmPellets = 32;
constexpr double kHarmFar = 400;
constexpr uint32_t kPunch = 0x26C, kAttacks = 0x337;

struct Harm {
    uint64_t id;
    uint64_t flags;
    LONG64 at;
    uint32_t state;
    float highest;
    BYTE why;
    bool asked;
    Id spot;
    uint32_t name, kind, area;
    uint32_t attack, hits, all;
    float life, mind;
    float force[4];
    float place[3], dir[3], shove[3], from[3];
    int part;
    uint32_t marks;
};
constexpr int kHarmWords = (sizeof(Harm) - offsetof(Harm, spot)) / 4;

enum LateWhy : BYTE { kLateOther, kLateGone, kLateAsleep, kLateHeld, kLateSkipped, kLateWhys };
struct Struck { uint64_t id; LONG64 at; };
inline Struck g_struck[32];
inline int g_struck_next = 0;
inline LONG64 StruckAt(uint64_t id) {
    LONG64 at = 0;
    for (const Struck& s : g_struck) at = s.id == id && s.at > at ? s.at : at;
    return at;
}
struct HarmSum {
    Harm now;
    bool used, waits;
    LONG64 told;
};
struct HarmGun {
    SRWLOCK lock = SRWLOCK_INIT;
    Harm out[kHarmRoom] = {}, in[kHarmRoom] = {};
    int outs = 0;
    volatile LONG ins = 0;
};
struct HarmState {
    Harm mine[kHarmSlots] = {}, his[kHarmSlots] = {};
    volatile LONG count = 0;
    volatile LONG written = 0;
    LONG taken = 0;
    HarmGun shared = {};
    HarmSum sum[kHarmGather] = {};
    volatile LONG running = 0, dead = 0;
    bool on = false;
    uint64_t his_id = 0;
    float me[3] = {};
    volatile LONG seen = 0, copys = 0, others = 0, kinds = 0, was_dead = 0, lasting = 0, full = 0;
    struct Last { uint32_t attack; float life, mind; bool crosses; } last[8] = {};
    uint32_t lasts = 0;
    int sent = 0, gathered = 0, no_name = 0, twice = 0, not_near = 0, not_across = 0, no_damage = 0, no_room = 0;
    volatile LONG other_kind[4] = {};
    volatile LONG refused = 0, given = 0, downed = 0, given_dead = 0;
    int to_owner = 0, got = 0, not_now = 0, missing = 0, his_twice = 0, other_spot = 0, wrong_kind = 0, unknown = 0, too_much = 0, too_far = 0, late = 0, crowded = 0, lost = 0;
    float highest = 0;
    uint32_t highest_attack = 0, last_much = 0;
    int asked = 0, skipping = 0, late_by[kLateWhys] = {};
    volatile LONG longest = 0;
    uint64_t late_bits = 0;
    float late_camera = -1, late_me = -1;
    volatile LONG64 now = 0, as = 0;
    volatile LONG remembered = 0, not_remembered = 0, no_way = 0, alarm_dead = 0;
};
inline HarmState g_harm;
inline Detour g_harm_hook;

struct HarmIn {
    bool plays;
    LONG64 now;
    bool stands;
    uint64_t as;
};
inline uint64_t HisHitsAs();

inline bool Within(float v, float most) { return fabsf(v) <= most; }
inline bool ZeroOrOne(const float* v) {
    const float d = v[0] * v[0] + v[1] * v[1] + v[2] * v[2];
    return Within(v[0], 2) && Within(v[1], 2) && Within(v[2], 2) && (d < 1e-4f || (d > 0.8f && d < 1.2f));
}
inline bool Bola(uint32_t attack) { return attack >= 0x8B && attack <= 0x8F; }
inline bool Shove(uint32_t attack) { return attack == 0x23D; }
inline uint32_t AcrossAs(uint32_t attack) {
    switch (attack) {
    case 0: case 0x5F: case 0x23B: case 0x23C: case 0x240: case 0x260: case 0x261: case 0x262: case 0x284: case 0x285: case 0x2E0: case 0x2FB: return 0;
    case 0x23F: case 0x283: case 0x289: case 0x28D: return kPunch;
    default: return attack < kAttacks ? attack : 0;
    }
}
inline bool GoodHarm(const Harm& e) {
    bool good = e.name && !None(e.spot) && e.kind && (e.kind & 0xFF) < 0x40 && ((e.kind >> 8) <= 6 || e.kind >> 8 == kSneakType) && e.attack && AcrossAs(e.attack) == e.attack && e.hits && e.hits <= 255 && e.all <= 3;
    good = good && e.life >= 0 && e.life <= kHarmMost && e.mind >= 0 && e.mind <= kHarmMost && (e.life > 0 || e.mind > 0 || e.all || Bola(e.attack) || Shove(e.attack));
    for (float v : e.force) good = good && Within(v, kHarmMost);
    for (float v : e.place) good = good && Within(v, 5);
    for (float v : e.from) good = good && Within(v, kHarmMost);
    return good && ZeroOrOne(e.dir) && ZeroOrOne(e.shove) && e.part >= -1 && e.part < 4096 && (e.marks >> 8 & 0xFF) <= 5 && (e.marks >> 16 & 0xFF) <= 8;
}

constexpr Field kHarmSent[] = {{offsetof(Harm, spot), sizeof(Harm) - offsetof(Harm, spot), false}};
inline void SetHarmTableAt(Tables* all, Harm* list, HarmState* with) {
    if (!list || all->tables != 19) return;
    Table& t = all->table[19];
    all->tables = 20;
    t.first = reinterpret_cast<BYTE*>(list), t.stride = sizeof(Harm), t.slots = kHarmSlots, t.field = kHarmSent, t.fields = 1, t.with = with, t.log = true;
    t.newest = [](const Table& tb) { return static_cast<LONG>(static_cast<HarmState*>(tb.with)->count); };
    t.begin = [](const Table&, BYTE* e) { As<Harm>(e).state = 1; };
    t.good = [](const Table& tb, const BYTE* e) {
        const bool good = GoodHarm(As<Harm>(e));
        if (!good) InterlockedIncrement(&static_cast<HarmState*>(tb.with)->refused);
        return good;
    };
    t.end = [](const Table&, BYTE* e) { As<Harm>(e).state = 3; };
    t.ready = [](const Table& tb, BYTE* e, uint64_t key) {
        if (As<Harm>(e).state == 1) As<Harm>(e).state = 2;
        static_cast<HarmState*>(tb.with)->written = static_cast<LONG>(key) + 1;
    };
    t.empty = [](const Table& tb) {
        HarmState& h = *static_cast<HarmState*>(tb.with);
        for (Harm& e : h.his) e = {};
        h.written = h.taken = 0;
    };
}
inline void SetHarmTable(Tables* all, const TableSet& in) {
    SetHarmTableAt(all, in.shells == g_shots.his ? g_harm.his : g_net.mine.shells && in.shells == g_net.mine.shells ? g_harm.mine : nullptr, &g_harm);
}

struct Gauge {
    bool there;
    float now, most;
};
inline Gauge LifeOf(const BYTE* part) {
    const BYTE* const l = Rd<const BYTE*>(part, 0x168);
    return l && Rd<BYTE>(l, 0x28) & 1 ? Gauge{true, Rd<float>(l, 0x34), Rd<float>(l, 0x38)} : Gauge{false, 0, 0};
}
inline Gauge MindOf(const BYTE* part) {
    const BYTE* const l = Rd<const BYTE*>(part, 0x168);
    return l && Rd<BYTE>(l, 0x50) & 1 ? Gauge{true, Rd<float>(l, 0x5C), Rd<float>(l, 0x60)} : Gauge{false, 0, 0};
}
inline bool HarmIsMine(HarmState& h, const BYTE* r, uint64_t victim) {
    const uint64_t who = Rd<uint64_t>(r, 0xB0);
    BYTE* const by = Rd<BYTE*>(r, 0xB8);
    const int whose = by ? WhoseSound(by - 0x20) : -1;
    if (whose == 2 || (h.his_id && who == h.his_id)) return InterlockedIncrement(&h.copys), false;
    if (who != ~0ull && !(who >> 56)) return true;
    return (who == ~0ull || who >> 56 != victim >> 56) && (whose == 0 || whose == 1);
}
inline void ThreeFrom(float* to, const BYTE* r, size_t at) {
    memcpy(to, r + at, 12);
    if (!ZeroOrOne(to)) to[0] = to[1] = to[2] = 0;
}
inline bool HarmMachine(const BYTE* part, BYTE* body) {
    if (Rd<const BYTE*>(part, 0) == g_echo.base + kBanditHarm) return false;
    const BYTE* const low = PuppetLow(body);
    return low && !IsBandit(low);
}
inline void NoteHarm(HarmState& h, const BYTE* part, const BYTE* body, uint64_t id, const BYTE* r) {
    if (!Rd<BYTE>(r, 0xFA)) return;
    if (!HarmIsMine(h, r, id)) return void(InterlockedIncrement(&h.others));
    InterlockedIncrement(&h.seen);
    const Gauge life = LifeOf(part), mind = MindOf(part);
    if (life.there && life.now <= 0) return void(InterlockedIncrement(&h.was_dead));
    Harm e = {};
    e.id = id, e.attack = Rd<uint16_t>(r, 0xA8), e.hits = 1;
    if (Rd<const BYTE*>(part, 0) == g_echo.base + kBanditHarm && Rd<BYTE>(part, 0x8CA) && Rd<uint16_t>(part, 0x878) == e.attack) return void(InterlockedIncrement(&h.lasting));
    const float a = Rd<float>(r, 0), b = Rd<float>(r, 4);
    e.life = a > 0 ? a : 0, e.mind = b > 0 ? b : 0;
    if (e.life > kHarmMost || (life.there && e.life > life.most)) e.all |= 1, e.life = 0;
    if (e.mind > kHarmMost || (mind.there && e.mind > mind.most)) e.all |= 2, e.mind = 0;
    memcpy(e.force, r + 8, 16);
    for (float& v : e.force) v = Within(v, kHarmMost) ? v : 0;
    bool near_him = true, somewhere = false;
    for (int i = 0; i < 3; ++i) {
        e.place[i] = static_cast<float>(Rd<double>(r, 0x20 + i * 8) - Rd<double>(body, 0xE8 + i * 8)), near_him = near_him && Within(e.place[i], 5);
        e.from[i] = static_cast<float>(Rd<double>(r, 0xD8 + i * 8)), somewhere = somewhere || e.from[i] != 0;
    }
    if (!near_him) e.place[0] = e.place[1] = 0, e.place[2] = 1;
    if (!somewhere || !Within(e.from[0], kHarmMost) || !Within(e.from[1], kHarmMost) || !Within(e.from[2], kHarmMost)) memcpy(e.from, h.me, 12);
    ThreeFrom(e.dir, r, 0x50), ThreeFrom(e.shove, r, 0x60);
    e.part = Rd<int>(r, 0x1C), e.part = e.part >= 0 && e.part < 4096 ? e.part : -1;
    const int turn = Rd<int>(r, 0x74);
    const BYTE shot = Rd<BYTE>(r, 0xF0);
    e.marks = Rd<BYTE>(r, 0x19) | (turn > 0 && turn <= 5 ? turn : 0) << 8 | (shot <= 8 ? shot : 0) << 16 | static_cast<uint32_t>(Rd<BYTE>(r, 0x18)) << 24;
    if (Rd<uint64_t>(r, 0xA0) >> 21 & 1) e.flags = 1ull << 21;
    AcquireSRWLockExclusive(&h.shared.lock);
    const bool room = h.shared.outs < kHarmRoom;
    if (room) h.shared.out[h.shared.outs++] = e;
    ReleaseSRWLockExclusive(&h.shared.lock);
    if (!room) InterlockedIncrement(&h.full);
}
inline float AngleTo(const BYTE* body, const float* dir) {
    const float x = Rd<float>(body, 0x10C), y = Rd<float>(body, 0x110);
    if (dir[0] * dir[0] + dir[1] * dir[1] <= 0 || x * x + y * y <= 0) return 180;
    float a = atan2f(dir[1], dir[0]) - atan2f(y, x);
    while (a > 3.14159265f) a -= 6.2831853f;
    while (a < -3.14159265f) a += 6.2831853f;
    return a * 57.29578f;
}
inline bool RodAttack(uint32_t attack) { return (attack >= 0x164 && attack <= 0x19C) || (attack >= 0x26C && attack <= 0x292); }
inline bool SleepsHere(const BYTE* part) {
    const BYTE* const own = Rd<const BYTE*>(part, 0xA00);
    const BYTE* const low = own ? Rd<const BYTE*>(own, 0x1F0) : nullptr;
    return low && (Rd<uint32_t>(low, 0x2DC) & 0xE0000);
}
inline void PutHarmIn(BYTE* part, const BYTE* body, const Harm& e, float& left, bool after, BYTE* copy, bool machine) {
    alignas(32) BYTE r[0x100];
    Call<void*>(kHarmNew, static_cast<void*>(r));
    const Gauge life = LifeOf(part), mind = MindOf(part);
    float a = e.all & 1 ? life.most + 1 : e.life, b = e.all & 2 ? mind.most + 1 : e.mind;
    if (!machine && a > 0 && RodAttack(e.attack) && (after || SleepsHere(part))) a = 0;
    if (!machine && a > 0 && a >= left) {
        a = left > 1 ? left - 1 : 0;
        if (mind.there) b = mind.most + 1;
    }
    left -= a;
    const float angle = AngleTo(body, e.dir);
    memcpy(r, &a, 4), memcpy(r + 4, &b, 4), memcpy(r + 8, e.force, 16);
    r[0x18] = static_cast<BYTE>(e.marks >> 24), r[0x19] = static_cast<BYTE>(e.marks);
    const BYTE* const model = Rd<const BYTE*>(body, 0xC8);
    const int part_of = model && e.part < Rd<int>(model, 0x58) ? e.part : -1;
    memcpy(r + 0x1C, &part_of, 4);
    for (int i = 0; i < 3; ++i) {
        const double at = Rd<double>(body, 0xE8 + i * 8) + e.place[i], from = e.from[i];
        memcpy(r + 0x20 + i * 8, &at, 8), memcpy(r + 0xD8 + i * 8, &from, 8);
    }
    const float where[4] = {e.place[0], e.place[1], e.place[2], 0};
    memcpy(r + 0x40, where, 16), memcpy(r + 0x50, e.dir, 12), memcpy(r + 0x60, e.shove, 12), memcpy(r + 0x70, &angle, 4);
    const int turn = static_cast<int>(e.marks >> 8 & 0xFF);
    const uint16_t number = static_cast<uint16_t>(e.attack);
    memcpy(r + 0x74, &turn, 4), memcpy(r + 0xA0, &e.flags, 8), memcpy(r + 0xA8, &number, 2);
    r[0xF0] = static_cast<BYTE>(e.marks >> 16), r[0xFA] = 1;
    Call<void>(kHarmAdd, static_cast<void*>(part + 0x60), static_cast<const void*>(r));
    if (copy) memcpy(copy, r, sizeof(r));
}
constexpr int kHarmAtOnce = 8;
struct HarmGiven { alignas(32) BYTE r[kHarmAtOnce][0x100]; };
inline int HarmBefore(HarmState& h, BYTE* part, HarmGiven* what = nullptr) {
    BYTE* const body = Rd<BYTE*>(part, 0x48);
    if (!body) return 0;
    const uint64_t id = Rd<uint64_t>(body, 0x320);
    const bool bandit = Rd<const BYTE*>(part, 0) == g_echo.base + kBanditHarm;
    const int waiting = Rd<int>(part, 0x60);
    const BYTE* const list = Rd<const BYTE*>(part, 0x68);
    const bool machine = !bandit && (waiting > 0 || h.shared.ins) && HarmMachine(part, body);
    for (int i = 0; list && i < waiting && i < 64; ++i) {
        if (bandit || machine) { NoteHarm(h, part, body, id, list + static_cast<size_t>(i) * 0x100); continue; }
        if (!HarmIsMine(h, list + static_cast<size_t>(i) * 0x100, id)) continue;
        InterlockedIncrement(&h.kinds);
        const LONG kind = static_cast<LONG>(Rd<const BYTE*>(part, 0) - g_echo.base);
        for (volatile LONG& k : h.other_kind)
            if (const LONG was = InterlockedCompareExchange(&k, kind, 0); !was || was == kind) break;
    }
    if ((!bandit && !machine) || !h.shared.ins) return 0;
    Harm take[kHarmAtOnce];
    int n = 0;
    AcquireSRWLockExclusive(&h.shared.lock);
    for (LONG i = 0; i < h.shared.ins && n < kHarmAtOnce;) {
        if (h.shared.in[i].id != id) { ++i; continue; }
        take[n++] = h.shared.in[i];
        for (LONG k = i + 1; k < h.shared.ins; ++k) h.shared.in[k - 1] = h.shared.in[k];
        --h.shared.ins;
    }
    ReleaseSRWLockExclusive(&h.shared.lock);
    const Gauge life = LifeOf(part);
    if (n && (!life.there || life.now <= 0)) return InterlockedExchangeAdd(&h.given_dead, n), 0;
    float left = life.now;
    for (int i = 0; n && list && i < waiting && i < 64; ++i) left -= fmaxf(0, Rd<float>(list, static_cast<size_t>(i) * 0x100));
    for (int i = 0; i < n; ++i) {
        PutHarmIn(part, body, take[i], left, i > 0 || waiting > 0, what ? what->r[i] : nullptr, machine), InterlockedIncrement(&h.given);
        const LONG waited = static_cast<LONG>((h.now - take[i].at) * 1000 / g_echo.freq);
        if (waited > h.longest) h.longest = waited;
    }
    return n;
}
inline void HarmAfter(HarmState& h, BYTE* part, HarmGiven& what, int n) {
    const uint64_t as = static_cast<uint64_t>(h.as);
    if (!as) return;
    const BYTE *const table = Rd<const BYTE*>(part, 0), *const body = Rd<const BYTE*>(part, 0x48);
    for (int i = 0; i < n; ++i) {
        BYTE* const r = what.r[i];
        memcpy(r + 0xB0, &as, 8);
        r[0xA1] &= 0x7F;
        const float* const way = reinterpret_cast<const float*>(r + 0x50);
        if (way[0] * way[0] + way[1] * way[1] + way[2] * way[2] < 0.5f) {
            float to[3], d = 0;
            for (int k = 0; k < 3; ++k) to[k] = static_cast<float>(Rd<double>(body, 0xE8 + static_cast<size_t>(k) * 8) - Rd<double>(r, 0xD8 + static_cast<size_t>(k) * 8)), d += to[k] * to[k];
            if (d > 0.01f) for (float& v : to) v /= sqrtf(d);
            else InterlockedIncrement(&h.no_way);
            if (d > 0.01f) memcpy(r + 0x50, to, 12);
        }
        if (!reinterpret_cast<bool (*)(BYTE*, BYTE*)>(Rd<void*>(table, 0x380))(part, r)) { InterlockedIncrement(&h.not_remembered); continue; }
        reinterpret_cast<void (*)(BYTE*, BYTE*, int)>(Rd<void*>(table, 0x388))(part, r, 0);
        InterlockedIncrement(&h.remembered);
    }
}
inline bool IsDown(const BYTE* part) {
    const Gauge life = LifeOf(part), mind = MindOf(part);
    return (life.there && life.now <= 0) || (mind.there && mind.now <= 0);
}
struct BtBlow { bool on; uint64_t id; float before, given, asked; };
inline BtBlow BtBefore(BYTE* part);
inline void BtAfter(const BYTE* part, const BtBlow& w);
inline void HarmRunHook(BYTE* part, float step) {
    int given = 0;
    const BtBlow bt = part ? BtBefore(part) : BtBlow{};
    bool down = false;
    HarmGiven what;
    if (g_harm.running && !g_harm.dead && part) __try {
            down = g_harm.shared.ins && IsDown(part), given = HarmBefore(g_harm, part, &what);
        } __except (FeatureFault(GetExceptionInformation(), &g_harm.dead, "his hits do harm")) {
        }
    if (part && !g_puppets.dead) __try {
            SleepHere(part);
        } __except (FeatureFault(GetExceptionInformation(), &g_puppets.dead, "people are kept together")) {
        }
    reinterpret_cast<void (*)(BYTE*, float)>(g_harm_hook.call_original)(part, step);
    if (part) BtAfter(part, bt);
    if (given && !down && !g_harm.dead) __try {
            if (IsDown(part)) InterlockedIncrement(&g_harm.downed);
        } __except (FeatureFault(GetExceptionInformation(), &g_harm.dead, "his hits do harm")) {
        }
    if (given && !g_harm.alarm_dead) __try {
            HarmAfter(g_harm, part, what, given);
        } __except (FeatureFault(GetExceptionInformation(), &g_harm.alarm_dead, "his hits alarm people")) {
        }
}

inline void SendHarm(HarmState& h, HarmSum& s, LONG64 now) {
    h.mine[h.count % kHarmSlots] = s.now;
    MemoryBarrier();
    InterlockedIncrement(&h.count), ++h.sent;
    s.waits = false, s.told = now;
}
inline void GatherHarm(HarmState& h, const Person* people, Harm e) {
    const uint32_t as = AcrossAs(e.attack);
    g_struck[g_struck_next++ % 32] = {e.id, Clock()};
    h.last[h.lasts++ % 8] = {e.attack, e.life, e.mind, as != 0};
    if (!as) return void(++h.not_across);
    if (!(e.life > 0) && !(e.mind > 0) && !e.all && !Bola(as) && !Shove(as)) return void(++h.no_damage);
    const Person* const p = PersonOfId(people, e.id);
    if (!p) return void(++h.not_near);
    if (!p->name || None(p->spot)) return void(++h.no_name);
    CalledSo how;
    if (PersonCalled(people, p->name, p->spot, p->kind, p->area, &how), how != CalledSo::One) return void(++h.twice);
    e.attack = as, e.spot = p->spot, e.name = p->name, e.kind = p->kind, e.area = p->area;
    HarmSum *mine = nullptr, *free = nullptr;
    for (HarmSum& s : h.sum) {
        if (!s.used) { free = free ? free : &s; continue; }
        if (s.now.id == e.id && s.now.attack == e.attack) { mine = &s; break; }
    }
    if (!mine && !free) return void(++h.no_room);
    if (!mine) mine = free, *mine = {}, mine->used = true;
    if (mine->waits) {
        Harm& n = mine->now;
        ++h.gathered;
        e.hits += n.hits, e.life += n.life, e.mind += n.mind, e.all |= n.all;
        e.life = e.life < kHarmMost ? e.life : kHarmMost, e.mind = e.mind < kHarmMost ? e.mind : kHarmMost;
        e.hits = e.hits < 255 ? e.hits : 255;
    }
    mine->now = e, mine->waits = true;
}
inline void TellHarm(HarmState& h, const Person* people, LONG64 now) {
    static Harm out[kHarmRoom];
    AcquireSRWLockExclusive(&h.shared.lock);
    const int n = h.shared.outs;
    memcpy(static_cast<void*>(out), h.shared.out, sizeof(Harm) * static_cast<size_t>(n)), h.shared.outs = 0;
    ReleaseSRWLockExclusive(&h.shared.lock);
    for (int i = 0; i < n; ++i) GatherHarm(h, people, out[i]);
    int room = 16;
    for (HarmSum& s : h.sum) {
        if (!s.used) continue;
        const bool due = !s.told || now - s.told >= g_echo.freq / (s.now.flags >> 21 & 1 ? 2 : 10);
        if (s.waits && (due || s.now.all) && room > 0) --room, SendHarm(h, s, now);
        else if (!s.waits && due) s.used = false;
    }
}
inline float Charge(const BYTE* attack, size_t at) {
    const float a = Rd<float>(attack, at), b = Rd<float>(attack, at + 4), m = a > b ? a : b;
    return m > 1 && m < 20 ? m : 1;
}
inline void TakeHarm(HarmState& h, const Person* people, Harm& e, LONG64 now) {
    CalledSo how;
    const Person* const p = PersonCalled(people, e.name, e.spot, e.kind, e.area, &how);
    if (how == CalledSo::Twice) return void(++h.his_twice);
    if (how == CalledSo::OtherSpot) return void(++h.other_spot);
    if (how == CalledSo::OtherKind) return void(++h.wrong_kind);
    if (!p) return void(++h.missing);
    if (OtherOwns(p->id))
        if (const BYTE* const body = PuppetBody(p->id); body && Rd<uint64_t>(body, 0x98) >> 9 & 1) return void(++h.to_owner);
    const BYTE* const table = Global(kWeaponSettings);
    const BYTE* const attack = table ? Call<const BYTE*>(kAttackOf, nullptr, e.attack) : nullptr;
    if (!attack) return void(++h.unknown);
    const double from[3] = {e.from[0], e.from[1], e.from[2]};
    if (!(PersonFar2(p->at, from) < kHarmFar * kHarmFar)) return void(++h.too_far);
    const float a = Rd<float>(attack, 0x38), b = Rd<float>(attack, 0x3C), most = e.life > e.mind ? e.life : e.mind;
    const float one = (a > b ? a : b) * (Charge(attack, 0xE0) > Charge(attack, 0xF0) ? Charge(attack, 0xE0) : Charge(attack, 0xF0));
    e.flags = Rd<uint64_t>(attack, 0x110);
    const float hits = static_cast<float>(e.hits) * (e.flags >> 16 & 1 ? kHarmPellets : 1);
    const bool may_all = one > 0 || e.attack == 0x30E || e.attack == 0x2E7 || e.attack == 0x2E2;
    if ((e.all && !may_all) || !(most <= one * kHarmMargin * hits)) return h.last_much = e.attack, void(++h.too_much);
    e.highest = most > 0 ? most / (one * hits) : 0;
    if (e.highest > h.highest) h.highest = e.highest, h.highest_attack = e.attack;
    e.id = p->id, e.at = now;
    AcquireSRWLockExclusive(&h.shared.lock);
    const bool room = h.shared.ins < kHarmRoom;
    if (room) h.shared.in[h.shared.ins] = e, ++h.shared.ins;
    ReleaseSRWLockExclusive(&h.shared.lock);
    if (!room) ++h.crowded;
}
inline BYTE AskForHim(HarmState& h, uint64_t id, bool first, uint64_t* bits) {
    BYTE* const body = Call<BYTE*>(kEntityOfId, nullptr, &id);
    *bits = body ? Rd<uint64_t>(body, 0x98) : 0;
    if (!body || *bits >> 29 & 1) return kLateGone;
    if (*bits >> 9 & 1) return kLateAsleep;
    const BYTE* const low = PuppetLow(body);
    if (*bits >> 39 & 1 || (low && Rd<uint32_t>(low, 0x68) & 0x14)) return kLateHeld;
    if (first) ++h.asked, h.skipping += *bits >> 13 & 1;
    Call<void>(kMustUpdate, body);
    return *bits >> 13 & 1 ? kLateSkipped : kLateOther;
}
inline void AskForThem(HarmState& h) {
    struct { uint64_t id; bool asked; BYTE why; } who[kHarmRoom];
    int n = 0;
    AcquireSRWLockExclusive(&h.shared.lock);
    for (LONG i = 0; i < h.shared.ins; ++i) {
        int k = 0;
        while (k < n && who[k].id != h.shared.in[i].id) ++k;
        if (k == n) who[n++] = {h.shared.in[i].id, false, 0};
        who[k].asked = who[k].asked || h.shared.in[i].asked;
    }
    ReleaseSRWLockExclusive(&h.shared.lock);
    for (int k = 0; k < n; ++k) {
        uint64_t bits;
        who[k].why = AskForHim(h, who[k].id, !who[k].asked, &bits);
    }
    AcquireSRWLockExclusive(&h.shared.lock);
    for (LONG i = 0; i < h.shared.ins; ++i)
        for (int k = 0; k < n; ++k)
            if (who[k].id == h.shared.in[i].id) h.shared.in[i].why = who[k].why, h.shared.in[i].asked = h.shared.in[i].asked || who[k].why == kLateSkipped || who[k].why == kLateOther;
    ReleaseSRWLockExclusive(&h.shared.lock);
}
inline void NoteLate(HarmState& h, uint64_t id) {
    const BYTE* const body = Call<BYTE*>(kEntityOfId, nullptr, &id);
    h.late_bits = body ? Rd<uint64_t>(body, 0x98) : 0, h.late_camera = h.late_me = -1;
    if (!body) return;
    const double at[3] = {Rd<double>(body, 0xE8), Rd<double>(body, 0xF0), Rd<double>(body, 0xF8)};
    double camera[3];
    h.late_me = static_cast<float>(sqrt(PersonFar2(h.me, at)));
    if (MyCamera(camera)) h.late_camera = static_cast<float>(sqrt((at[0] - camera[0]) * (at[0] - camera[0]) + (at[1] - camera[1]) * (at[1] - camera[1]) + (at[2] - camera[2]) * (at[2] - camera[2])));
}
inline void HarmStep(HarmState& h, const Person* people, const HarmIn& in) {
    h.now = in.now, h.as = static_cast<LONG64>(in.plays ? in.as : 0);
    if (!in.plays) {
        h.running = 0;
        AcquireSRWLockExclusive(&h.shared.lock);
        h.shared.outs = 0, h.shared.ins = 0;
        ReleaseSRWLockExclusive(&h.shared.lock);
        for (HarmSum& s : h.sum) s = {};
    } else {
        TellHarm(h, people, in.now);
        AcquireSRWLockExclusive(&h.shared.lock);
        LONG kept = 0;
        uint64_t last = 0;
        for (LONG i = 0; in.stands && i < h.shared.ins; ++i) h.shared.in[i].at = in.now;
        for (LONG i = 0; i < h.shared.ins; ++i)
            if (in.now - h.shared.in[i].at <= g_echo.freq * 3) h.shared.in[kept++] = h.shared.in[i];
            else ++h.late_by[h.shared.in[i].why < kLateWhys ? h.shared.in[i].why : 0], last = h.shared.in[i].id;
        h.late += h.shared.ins - kept, h.shared.ins = kept;
        ReleaseSRWLockExclusive(&h.shared.lock);
        if (last) NoteLate(h, last);
    }
    if (h.written - h.taken > kHarmSlots) h.lost += h.written - h.taken - kHarmSlots, h.taken = h.written - kHarmSlots;
    for (; h.taken != h.written; ++h.taken) {
        Harm& e = h.his[h.taken % kHarmSlots];
        if (e.state == 2) {
            ++h.got;
            if (in.plays) TakeHarm(h, people, e, in.now);
            else ++h.not_now;
        }
        e.state = 0;
    }
    if (in.plays && !in.stands && h.shared.ins) AskForThem(h);
    h.running = in.plays;
}
inline void HarmStep(bool world) {
    if (!g_harm.on) return;
    const SkyIn line = SkyInNow(world && g_echo.sam_model);
    HarmIn in = {};
    in.plays = g_two_pcs && line.open && line.world && g_echo.sam_entity && !(g_echo.s.bits0 & kLeaveBits) && g_leave.phase == LeavePhase::Idle && g_people.on && !g_people.dead;
    in.now = Clock(), in.stands = (g_echo.s.bits0 & kStandBits) != 0, in.as = HisHitsAs();
    Guarded(&g_harm.dead, "his hits do harm", [&] {
        if (in.plays) {
            const BYTE *const me = static_cast<const BYTE*>(g_echo.sam_entity), *const he = g_body.leaving ? nullptr : g_body.entity;
            const uint64_t mine = Rd<uint64_t>(me, 0x320), his = he ? Rd<uint64_t>(he, 0x320) : 0;
            g_harm.his_id = his != mine && his != ~0ull ? his : 0;
            for (int i = 0; i < 3; ++i) g_harm.me[i] = static_cast<float>(Rd<double>(me, 0xE8 + i * 8));
        }
        HarmStep(g_harm, g_people.mine, in);
    });
    if (g_harm.dead) g_harm.running = 0;
}

inline void PrepareHarm(NearPage& page) {
    static const struct { uint32_t at; BYTE n, bytes[16]; } known[] = {
        {kHarmRun, 16, {0x48, 0x8B, 0xC4, 0x48, 0x89, 0x58, 0x18, 0xC5, 0xFA, 0x11, 0x48, 0x10, 0x55, 0x56, 0x57, 0x41}},
        {0x18AEED9, 4, {0x48, 0x8D, 0x4B, 0x60}},
        {0x18AEEE2, 4, {0x83, 0x7B, 0x60, 0x00}},
        {kHarmAdd, 16, {0x40, 0x53, 0x55, 0x56, 0x41, 0x54, 0x48, 0x83, 0xEC, 0x28, 0x8B, 0x29, 0x4C, 0x8B, 0xE2, 0x48}},
        {0x18B5CEB, 4, {0x48, 0xC1, 0xE1, 0x08}},
        {kHarmNew, 16, {0x33, 0xD2, 0x66, 0xC7, 0x41, 0x18, 0x00, 0xFF, 0x48, 0x89, 0x51, 0x20, 0x48, 0x8D, 0x41, 0x78}},
        {0xBAFA62, 11, {0x48, 0xC7, 0x81, 0xB0, 0x00, 0x00, 0x00, 0xFF, 0xFF, 0xFF, 0xFF}},
        {kAttackOf, 16, {0x4C, 0x8B, 0x1D, 0x89, 0x10, 0x28, 0x04, 0x45, 0x33, 0xC9, 0x49, 0x63, 0x43, 0x20, 0x85, 0xC0}},
        {0x1FBEA07, 4, {0x48, 0x8B, 0x04, 0xC8}},
        {0x18AD13C, 4, {0xF6, 0x40, 0x28, 0x01}},
        {0x18AD146, 5, {0xC5, 0xF8, 0x2F, 0x40, 0x34}},
        {0x1A444A2, 5, {0xC5, 0xFA, 0x10, 0x70, 0x38}},
        {0x1A44585, 4, {0xF6, 0x40, 0x50, 0x01}},
        {0x1A4458B, 5, {0xC5, 0xFA, 0x10, 0x70, 0x60}},
        {0x18AF8E6, 4, {0x48, 0x83, 0x3A, 0xFF}},
        {0x1A4536B, 7, {0x80, 0xBA, 0xFA, 0x00, 0x00, 0x00, 0x00}},
        {0x1A45415, 5, {0xC5, 0xFA, 0x10, 0x4A, 0x04}},
        {0x18B3685, 7, {0x66, 0x89, 0x87, 0xA8, 0x00, 0x00, 0x00}},
        {0x18B3697, 7, {0x48, 0x89, 0x87, 0xB0, 0x00, 0x00, 0x00}},
        {0x18B36C8, 4, {0x48, 0x8D, 0x58, 0xE0}},
        {0x1899466, 7, {0x48, 0x85, 0x87, 0xB0, 0x00, 0x00, 0x00}},
        {0x1A45033, 7, {0x66, 0x89, 0x87, 0x78, 0x08, 0x00, 0x00}},
        {0x1A45048, 7, {0xC6, 0x87, 0xCA, 0x08, 0x00, 0x00, 0x01}},
        {kMustUpdate, 16, {0x48, 0x83, 0xEC, 0x28, 0x48, 0x8B, 0x81, 0x98, 0x00, 0x00, 0x00, 0xC0, 0xE8, 0x06, 0xA8, 0x01}},
        {0x131607, 9, {0xF0, 0x48, 0x83, 0x89, 0x98, 0x00, 0x00, 0x00, 0x40}},
        {0x1B14CA, 13, {0x48, 0xBA, 0x40, 0x00, 0x00, 0x00, 0x20, 0x00, 0x00, 0x00, 0x4D, 0x8B, 0xD0}},
        {kRemembers, 16, {0x0F, 0xB7, 0x82, 0xA8, 0x00, 0x00, 0x00, 0xB9, 0xE2, 0x02, 0x00, 0x00, 0x66, 0x3B, 0xC1, 0x74}},
        {kRemember, 16, {0x48, 0x89, 0x5C, 0x24, 0x18, 0x56, 0x57, 0x41, 0x56, 0x48, 0x81, 0xEC, 0xB0, 0x00, 0x00, 0x00}},
    };
    g_harm.on = false;
    for (const auto& k : known)
        if (memcmp(g_echo.base + k.at, k.bytes, k.n)) return;
    if (Rd<const BYTE*>(g_echo.base, kBanditHarm + 0x250) != g_echo.base + 0x1A45360) return;
    if (Rd<const BYTE*>(g_echo.base, kBanditHarm + 0x380) != g_echo.base + kRemembers || Rd<const BYTE*>(g_echo.base, kBanditHarm + 0x388) != g_echo.base + kRemember) return;
    g_harm.on = g_harm_hook.Prepare(page, g_echo.base + kHarmRun, reinterpret_cast<const void*>(&HarmRunHook), 7);
}
inline void OpenHarm() {
    if (g_harm.on) g_harm.on = g_want_apart && g_harm_hook.Enable();
}
inline void CloseHarm() { g_harm_hook.Disable(), g_harm.running = 0, g_harm.on = false; }

inline void LogHarm() {
    HarmState& h = g_harm;
    if (!g_log_now || !(g_two_pcs || h.seen || h.dead)) return;
    g_log_now("harm%s%s%s: my hits on people %ld: told %d, gathered %d | not told: he was dead %ld, goes on by itself %ld, no hit for him %d, no damage %d, not in the list %d, no name %d, name twice %d, "
              "no room %ld and %d | not mine %ld (his copy's %ld) | on animals, machines or BTs %ld (%lX %lX %lX %lX)",
              h.on ? "" : " (OFF)", h.dead ? " (OFF AFTER A FAULT)" : "", h.running ? "" : " (not now)", h.seen, h.sent, h.gathered, h.was_dead, h.lasting, h.not_across, h.no_damage, h.not_near, h.no_name,
              h.twice, h.full, h.no_room, h.others, h.copys, h.kinds, h.other_kind[0], h.other_kind[1], h.other_kind[2], h.other_kind[3]);
    char line[8 * 40] = "";
    for (uint32_t i = h.lasts > 8 ? h.lasts - 8 : 0, at = 0; i < h.lasts; ++i) {
        const auto& l = h.last[i % 8];
        const int n = snprintf(line + at, sizeof(line) - at, " %X:%.0f/%.0f%s", l.attack, l.life, l.mind, l.crosses ? "" : " kept");
        if (n < 0 || (at += static_cast<uint32_t>(n)) >= sizeof(line) - 1) break;
    }
    if (h.lasts) g_log_now("harm, my newest hits (attack:life/mind):%s", line);
    g_log_now("harm, his hits: got %d, given %ld, went down by them %ld | not given: not now %d, not found %d, other spot %d, name twice %d, other kind %d, no such attack %d, too much %d (attack %X), too far %d, "
              "already dead %ld, asleep here and left to his owner %d, waited too long %d, no room %d, lost %d, refused %ld | highest against the table %.2f (attack %X)",
              h.got, h.given, h.downed, h.not_now, h.missing, h.other_spot, h.his_twice, h.wrong_kind, h.unknown, h.too_much, h.last_much, h.too_far, h.given_dead, h.to_owner, h.late, h.crowded, h.lost, h.refused,
              h.highest, h.highest_attack);
    g_log_now("harm, how his hits came in%s: people asked to step for it %d (left out by the game until then %d) | longest wait of a given one %ld ms | too late because gone %d, asleep %d, held %d, still left out %d, other %d "
              "(the last: bits %llX, %.0f m from my camera, %.0f m from me) | they remember him%s: %ld, not such a hit %ld, no direction %ld",
              h.alarm_dead ? " (ALARM OFF AFTER A FAULT)" : "", h.asked, h.skipping, h.longest, h.late_by[kLateGone], h.late_by[kLateAsleep], h.late_by[kLateHeld], h.late_by[kLateSkipped], h.late_by[kLateOther],
              h.late_bits, h.late_camera, h.late_me, h.as ? "" : " (not now)", h.remembered, h.not_remembered, h.no_way);
}

}
