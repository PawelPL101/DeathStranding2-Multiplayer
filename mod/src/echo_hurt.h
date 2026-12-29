#pragma once

namespace ds2coop {

constexpr uint32_t kBlowHits = 0xABF8B0, kBlastHits = 0xAC0140, kSweepHits = 0xAC09F0, kRodHits = 0xAC11E0;
constexpr uint32_t kMakeAttack = 0xABE770;
constexpr uint32_t kGiveHit = 0xAC1810;
constexpr uint32_t kHitOnce = 0xAC2E00;
constexpr uint32_t kAttackTable = 0x623FA50;
constexpr int kHurtTable = 30, kHurts = 32, kHurtQueue = 64, kHurtSeen = 64;
constexpr BYTE kEnemyKind = 1;
constexpr double kHurtReach = 15, kHurtOld = 1.5, kHurtTold = 2;

enum class HurtWay : BYTE { None, Bullet, Blow, Blast, Sweep, Rod, Count };
enum class HurtNo : BYTE { None, NotNow, Twice, Old, Elsewhere, Down, Unknown, Far, NotMade, Full, HasHim, Count };

struct HurtAsk {
    volatile LONG ready;
    uint64_t who, thing;
    double centre[3], from[3];
    float push[3], amount  , times[3], charge, flown, extra;
    uint32_t number;
    uint16_t attack;
    HurtWay way;
    BYTE charged;
};
struct Hurt {
    uint64_t key;
    LONG64 when;
    uint32_t number;
    uint16_t attack, area;
    BYTE kind, way, charged, spare;
    float amount, times[3], charge, flown, extra, push[3];
    float centre[3];
    float at[3];
    Id spot;
    uint32_t name, who_kind;
};
struct HurtIn {
    bool tells, plays;
    LONG64 now;
    uint32_t area;
    double him[3], me[3];
    const Person* people;
    BYTE* sam;
    int state;
    bool rides;
};
struct Hurts {
    Detour hook[4] = {};
    Hurt mine[kHurts] = {}, his[kHurts] = {}, inbox[kHurtQueue] = {};
    int waiting = 0;
    HurtAsk ask[kHurtQueue] = {};
    volatile LONG written = 0, lost = 0, watch = 0, dead = 0;
    volatile LONG64 touched[static_cast<int>(HurtWay::Count)] = {}, by_player = 0, by_other = 0, enemy = 0, odd = 0;
    uint32_t once[0x82] = {};
    uint64_t bullet[kHurtSeen] = {};
    uint32_t bullet_number[kHurtSeen] = {}, seen[kHurtSeen] = {};
    int bullets = 0, seens = 0;
    uint32_t number = 0;
    bool on = false;
    int told[static_cast<int>(HurtWay::Count)] = {}, walled = 0, again = 0, ours = 0, no_ray = 0, not_now = 0, full = 0, rode = 0, given = 0, by_him = 0, by_nobody = 0, refused = 0, no[static_cast<int>(HurtNo::Count)] = {};
    double him[3] = {};
};
inline Hurts g_hurt;

inline double HurtFar2(const double* a, const double* b) { return (a[0] - b[0]) * (a[0] - b[0]) + (a[1] - b[1]) * (a[1] - b[1]) + (a[2] - b[2]) * (a[2] - b[2]); }
inline double HurtDot(const double* a, const double* b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }
inline double HurtClip(double v) { return v < 0 ? 0 : v > 1 ? 1 : v; }
inline double Between2(const double* p1, const double* q1, const double* p2, const double* q2, double* near1) {
    double d1[3], d2[3], r[3], near2[3];
    for (int i = 0; i < 3; ++i) d1[i] = q1[i] - p1[i], d2[i] = q2[i] - p2[i], r[i] = p1[i] - p2[i];
    const double a = HurtDot(d1, d1), e = HurtDot(d2, d2), f = HurtDot(d2, r), c = HurtDot(d1, r), b = HurtDot(d1, d2), n = a * e - b * b;
    double s = a < 1e-12 ? 0 : e < 1e-12 ? HurtClip(-c / a) : n > 1e-12 * a * e ? HurtClip((b * f - c * e) / n) : 0, t = e < 1e-12 ? 0 : (b * s + f) / e;
    if (t < 0 || t > 1) t = HurtClip(t), s = a < 1e-12 ? 0 : HurtClip((b * t - c) / a);
    for (int i = 0; i < 3; ++i) near1[i] = p1[i] + d1[i] * s, near2[i] = p2[i] + d2[i] * t;
    return HurtFar2(near1, near2);
}
inline double Triangle2(const double* a, const double* b, const double* c, const double* p, const double* q) {
    double u[3], v[3], n[3], x[3], best = 1e30;
    const double* const corner[] = {a, b, c, a};
    for (int i = 0; i < 3; ++i) {
        const double d = Between2(corner[i], corner[i + 1], p, q, x);
        best = d < best ? d : best;
    }
    for (int i = 0; i < 3; ++i) u[i] = b[i] - a[i], v[i] = c[i] - a[i];
    n[0] = u[1] * v[2] - u[2] * v[1], n[1] = u[2] * v[0] - u[0] * v[2], n[2] = u[0] * v[1] - u[1] * v[0];
    const double nn = HurtDot(n, n);
    if (nn < 1e-18) return best;
    const double uu = HurtDot(u, u), uv = HurtDot(u, v), vv = HurtDot(v, v), hp = (HurtDot(n, p) - HurtDot(n, a)) / nn, hq = (HurtDot(n, q) - HurtDot(n, a)) / nn;
    const auto face = [&](const double* at) {
        double w[3];
        for (int i = 0; i < 3; ++i) w[i] = at[i] - a[i];
        const double wu = HurtDot(w, u), wv = HurtDot(w, v), k = (vv * wu - uv * wv) / nn, m = (uu * wv - uv * wu) / nn;
        return k >= 0 && m >= 0 && k + m <= 1;
    };
    if (face(p)) best = hp * hp * nn < best ? hp * hp * nn : best;
    if (face(q)) best = hq * hq * nn < best ? hq * hq * nn : best;
    if (hp * hq > 0 || hp == hq) return best;
    for (int i = 0; i < 3; ++i) x[i] = p[i] + (q[i] - p[i]) * hp / (hp - hq);
    return face(x) ? 0 : best;
}
inline double HurtRadius() { return g_solid.wide / 2; }
inline void HurtAxis(const double* feet, double* low, double* high) {
    for (int i = 0; i < 3; ++i) low[i] = high[i] = feet[i];
    low[2] += HurtRadius(), high[2] += kTall - HurtRadius();
}

inline bool EnemyAttacks(Hurts& h, uint64_t who) {
    const BYTE kind = static_cast<BYTE>(who >> 56);
    if (kind == kEnemyKind) return InterlockedIncrement64(&h.enemy), true;
    InterlockedIncrement64(kind ? &h.by_other : &h.by_player);
    return false;
}
inline HurtAsk* NewAsk(Hurts& h) {
    HurtAsk& q = h.ask[static_cast<uint32_t>(InterlockedIncrement(&h.written) - 1) % kHurtQueue];
    if (InterlockedCompareExchange(&q.ready, 1, 0)) return InterlockedIncrement(&h.lost), nullptr;
    return &q;
}
inline void AskOf(HurtAsk& q, const BYTE* ctx, HurtWay way, const double* from) {
    const BYTE *const info = ctx + 0x120, *const by = Rd<const BYTE*>(ctx, 0x70);
    q.who = Rd<uint64_t>(info, 0x20), q.thing = 0, q.way = way, q.number = Rd<uint32_t>(info, 8), q.attack = Rd<uint16_t>(info, 0xC), q.charged = info[0x88] != 0;
    q.charge = Rd<float>(info, 0x10), q.flown = Rd<float>(info, 0x98), q.extra = Rd<float>(info, 0x9C), memcpy(q.times, info + 0xA8, 12);
    memcpy(q.from, from, 24), memcpy(q.centre, by ? static_cast<const void*>(by - 0x20 + 0xE8) : from, 24);
}
inline void AskReady(Hurts& h, HurtAsk& q) {
    InterlockedIncrement64(&h.touched[static_cast<int>(q.way)]);
    InterlockedExchange(&q.ready, 2);
}
inline void AttackFlies(Hurts& h, const BYTE* b) {
    if (!h.watch || h.dead) return;
    __try {
        const BYTE* const link = Rd<const BYTE*>(b, 0x48);
        const BYTE* const end = link ? Rd<const BYTE*>(link - 0x20, 0x38) : nullptr;
        if (!b[0x19C] || !end) return;
        const BYTE* const ctx = end - 0x20;
        if (!EnemyAttacks(h, Rd<uint64_t>(ctx, 0x140))) return;
        double from[3], to[3], low[3], high[3], at[3];
        for (int i = 0; i < 3; ++i) from[i] = Rd<float>(b, 0x130 + static_cast<size_t>(i) * 4), to[i] = Rd<float>(b, 0x140 + static_cast<size_t>(i) * 4);
        HurtAxis(h.him, low, high);
        if (!(Between2(from, to, low, high, at) <= HurtRadius() * HurtRadius())) return;
        HurtAsk* const q = NewAsk(h);
        if (!q) return;
        AskOf(*q, ctx, HurtWay::Bullet, from);
        q->thing = reinterpret_cast<uint64_t>(b), q->number = Rd<uint32_t>(b, 0x114), q->amount = -1, q->charged = b[0x1A0] != 0;
        q->charge = Rd<float>(b, 0xC8), q->flown = Rd<float>(b, 0x16C), q->extra = Rd<float>(b, 0x108), memcpy(q->times, b + 0xBC, 12);
        for (int i = 0; i < 3; ++i) q->push[i] = 0.1f * Rd<float>(b, 0x150 + static_cast<size_t>(i) * 4);
        AskReady(h, *q);
    } __except (FeatureFault(GetExceptionInformation(), &h.dead, "enemies hurt the other player")) {
    }
}
inline void AttackBlows(Hurts& h, HurtWay way, const BYTE* ctx, const double* from, const double* to, const double* third, float radius, float amount, const float* dir, int mode, float impulse) {
    if (!h.watch || h.dead || !ctx) return;
    __try {
        if (!EnemyAttacks(h, Rd<uint64_t>(ctx, 0x140))) return;
        double low[3], high[3], at[3];
        HurtAxis(h.him, low, high);
        const double edge = radius + HurtRadius(), far2 = Between2(from, to, low, high, at);
        if (!((third ? Triangle2(from, to, third, low, high) : far2) <= edge * edge)) return;
        HurtAsk* const q = NewAsk(h);
        if (!q) return;
        AskOf(*q, ctx, way, from);
        q->amount = amount < 0 ? -1 : amount;
        const double strong = dir ? sqrt(static_cast<double>(dir[0]) * dir[0] + static_cast<double>(dir[1]) * dir[1] + static_cast<double>(dir[2]) * dir[2]) : 0;
        double out[3] = {h.him[0] - at[0], h.him[1] - at[1], (at[2] < low[2] ? low[2] : at[2] > high[2] ? high[2] : at[2]) - at[2]};
        double away = sqrt(HurtDot(out, out));
        const double left = radius > 0 && away < radius ? 1 - 0.9 * away / radius : radius > 0 ? 0.1 : 1;
        if (away < 0.01) {
            for (int i = 0; i < 3; ++i) out[i] = to[i] - from[i];
            away = sqrt(HurtDot(out, out));
        }
        const bool along = mode == 1 && strong > 1e-6;
        const double size = away > 1e-6 ? (strong > 1e-6 ? strong : 1) * left * impulse / away : 0;
        for (int i = 0; i < 3; ++i) q->push[i] = along ? dir[i] * impulse : static_cast<float>(out[i] * size);
        AskReady(h, *q);
    } __except (FeatureFault(GetExceptionInformation(), &h.dead, "enemies hurt the other player")) {
    }
}
inline void HurtBullet(BYTE* bullet) {
    if (g_hurt.on && !g_echo.off) AttackFlies(g_hurt, bullet);
}
inline int BlowHook(BYTE* ctx, const double* centre, float radius, float amount, void* a5, void* a6, void* a7, void* a8, void* a9, const float* dir, int mode, float impulse, int most, void* hits, int room) {
    AttackBlows(g_hurt, HurtWay::Blow, ctx, centre, centre, nullptr, radius, amount, dir, mode, impulse);
    return reinterpret_cast<decltype(&BlowHook)>(g_hurt.hook[0].call_original)(ctx, centre, radius, amount, a5, a6, a7, a8, a9, dir, mode, impulse, most, hits, room);
}
inline int BlastHook(BYTE* ctx, const double* centre, float radius, float amount, void* a5, void* a6, void* a7, void* a8, const float* dir, int mode, float impulse, int a12, void* a13) {
    AttackBlows(g_hurt, HurtWay::Blast, ctx, centre, centre, nullptr, radius, amount, dir, mode, impulse);
    return reinterpret_cast<decltype(&BlastHook)>(g_hurt.hook[1].call_original)(ctx, centre, radius, amount, a5, a6, a7, a8, dir, mode, impulse, a12, a13);
}
inline int SweepHook(BYTE* ctx, const double* from, const double* to, float radius, float amount, void* a6, void* a7, void* a8, void* a9, void* a10, const float* dir, int a12) {
    AttackBlows(g_hurt, HurtWay::Sweep, ctx, from, to, nullptr, radius, amount, nullptr, 0, 1);
    return reinterpret_cast<decltype(&SweepHook)>(g_hurt.hook[2].call_original)(ctx, from, to, radius, amount, a6, a7, a8, a9, a10, dir, a12);
}
inline int RodHook(BYTE* ctx, const double* a, const double* b, const double* c, float amount, void* a6, void* a7, void* a8, void* a9, void* a10, void* a11) {
    AttackBlows(g_hurt, HurtWay::Rod, ctx, a, b, c, 0, amount, nullptr, 0, 1);
    return reinterpret_cast<decltype(&RodHook)>(g_hurt.hook[3].call_original)(ctx, a, b, c, amount, a6, a7, a8, a9, a10, a11);
}

constexpr Field kHurtSent[] = {{offsetof(Hurt, when), 8, true}, {offsetof(Hurt, number), sizeof(Hurt) - offsetof(Hurt, number), false}};
inline bool GoodHurt(const Hurt& e) {
    const auto within = [](const float* v, int n, float most) {
        for (int i = 0; i < n; ++i)
            if (!(fabsf(v[i]) <= most)) return false;
        return true;
    };
    bool good = e.kind == kEnemyKind && e.way > 0 && e.way < static_cast<BYTE>(HurtWay::Count) && e.attack && e.charged < 2 && e.when > 0 && within(&e.amount, 1, 1e5f) && (e.amount >= 0 || e.amount == -1);
    for (float v : e.times) good = good && v >= 0 && v <= 10;
    return good && within(&e.charge, 1, 100) && within(&e.flown, 1, 1e4f) && within(&e.extra, 1, 1e4f) && within(e.push, 3, 1e4f) && within(e.centre, 3, 2000) && within(e.at, 3, 1e5f);
}
inline void FillTables(Tables* all, int upto) {
    static BYTE nothing[8];
    for (; all->tables < upto; ++all->tables) {
        Table& t = all->table[all->tables];
        t = {}, t.first = nothing, t.stride = sizeof(nothing), t.slots = 1;
        t.live = [](const Table&, const BYTE*, int, uint64_t* key) { return *key = 0, false; };
        t.good = [](const Table&, const BYTE*) { return false; };
        t.begin = t.end = [](const Table&, BYTE*) {};
        t.ready = [](const Table&, BYTE*, uint64_t) {};
    }
}
inline void SetHurtTableAt(Tables* all, Hurt* list, Hurts* with) {
    if (!list || all->tables > kHurtTable) return;
    FillTables(all, kHurtTable);
    Table& t = all->table[kHurtTable];
    all->tables = kHurtTable + 1;
    t.first = reinterpret_cast<BYTE*>(list), t.stride = sizeof(Hurt), t.slots = kHurts, t.field = kHurtSent, t.fields = 2, t.with = with;
    t.live = [](const Table&, const BYTE* e, int, uint64_t* key) { return *key = As<Hurt>(e).key, As<Hurt>(e).key != 0; };
    t.begin = [](const Table&, BYTE* e) { As<Hurt>(e).key = 0; };
    t.good = [](const Table& tb, const BYTE* e) {
        const bool good = GoodHurt(As<Hurt>(e));
        if (!good) ++static_cast<Hurts*>(tb.with)->refused;
        return good;
    };
    t.ready = [](const Table& tb, BYTE* e, uint64_t) {
        Hurts& h = *static_cast<Hurts*>(tb.with);
        if (h.waiting < kHurtQueue) h.inbox[h.waiting++] = As<Hurt>(e);
        else ++h.no[static_cast<int>(HurtNo::Full)];
    };
    t.end = [](const Table&, BYTE* e) { As<Hurt>(e) = {}; };
}
inline void SetHurtTable(Tables* all, const TableSet& in) {
    SetHurtTableAt(all, in.shells == g_shots.his ? g_hurt.his : g_net.mine.shells && in.shells == g_net.mine.shells ? g_hurt.mine : nullptr, &g_hurt);
}

inline BYTE* AttackById(uint16_t attack) {
    BYTE* const all = Global(kAttackTable);
    BYTE** const list = all ? Rd<BYTE**>(all, 0x28) : nullptr;
    for (int i = 0, n = list ? Rd<int>(all, 0x20) : 0; i < n; ++i)
        if (list[i] && Rd<uint16_t>(list[i], 0x20) == attack) return list[i];
    return nullptr;
}
inline bool HurtSeen(uint32_t* ring, int& at, uint32_t number) {
    for (int i = 0; i < kHurtSeen; ++i)
        if (ring[i] == number) return true;
    ring[at++ % kHurtSeen] = number;
    return false;
}
inline bool HurtBefore(Hurts& h, const HurtAsk& q, BYTE* param) {
    if (q.way == HurtWay::Bullet) {
        for (int i = 0; i < kHurtSeen; ++i)
            if (h.bullet[i] == q.thing && h.bullet_number[i] == q.number) return true;
        h.bullet[h.bullets % kHurtSeen] = q.thing, h.bullet_number[h.bullets++ % kHurtSeen] = q.number;
    }
    alignas(8) BYTE info[0xC0] = {};
    memcpy(info + 8, &q.number, 4), memcpy(info + 0x18, &param, 8);
    return !Call<bool>(kHitOnce, static_cast<void*>(h.once), static_cast<void*>(info), 1.0f);
}
inline bool WallBetween(const double* from, const double* feet) {
    for (double up : {1.2, 1.55, 0.35}) {
        const double to[3] = {feet[0], feet[1], feet[2] + up};
        double hit[3];
        float normal[3];
        if (!g_feet.body_ray(from, to, hit, normal)) return false;
    }
    return true;
}
inline void TellHurt(Hurts& h, const HurtAsk& q, const HurtIn& in) {
    if (in.rides) return void(++h.rode);
    BYTE* const by = Call<BYTE*>(kEntityOfId, nullptr, &q.who);
    if ((by && WhoseSound(by) >= 0) || OtherOwns(q.who)) return void(++h.ours);
    BYTE* const param = AttackById(q.attack);
    if (!param) return void(InterlockedIncrement64(&h.odd));
    if (q.way != HurtWay::Bullet) {
        double from[3];
        memcpy(from, q.from, 24);
        const double* const stands = by ? reinterpret_cast<const double*>(by + 0xE8) : nullptr;
        if (q.way != HurtWay::Blast && stands && HurtFar2(stands, in.him) < 16) memcpy(from, stands, 24), from[2] += 1.2;
        if (!g_feet.body_ray || g_feet.dead) return void(++h.no_ray);
        if (WallBetween(from, in.him)) return void(++h.walled);
    }
    if (HurtBefore(h, q, param)) return void(++h.again);
    Hurt* e = nullptr;
    for (Hurt& x : h.mine)
        if (!x.key) { e = &x; break; }
    if (!e) return void(++h.full);
    if (!h.number) h.number = static_cast<uint32_t>(in.now >> 8);
    *e = {}, e->when = in.now, e->number = ++h.number, e->attack = q.attack, e->area = static_cast<uint16_t>(in.area), e->kind = static_cast<BYTE>(q.who >> 56), e->way = static_cast<BYTE>(q.way), e->charged = q.charged;
    e->amount = q.amount, e->charge = q.charge, e->flown = q.flown, e->extra = q.extra, memcpy(e->times, q.times, 12), memcpy(e->push, q.push, 12);
    for (int i = 0; i < 3; ++i) e->centre[i] = static_cast<float>(q.centre[i] - in.him[i]), e->at[i] = static_cast<float>(in.him[i]);
    if (const Person* const p = in.people ? PersonOfId(in.people, q.who) : nullptr) e->name = p->name, e->spot = p->spot, e->who_kind = p->kind;
    if (!GoodHurt(*e)) return void((*e = {}, InterlockedIncrement64(&h.odd)));
    e->key = 1ull << 63 | e->number;
    ++h.told[e->way];
}
inline void TellHurts(Hurts& h, const HurtIn& in) {
    memcpy(h.him, in.him, 24);
    for (Hurt& e : h.mine)
        if (e.key && (!in.tells || in.now - e.when > static_cast<LONG64>(kHurtTold * static_cast<double>(g_echo.freq)))) e = {};
    const uint32_t first = static_cast<uint32_t>(h.written);
    for (int i = 0; i < kHurtQueue; ++i) {
        HurtAsk& q = h.ask[(first + static_cast<uint32_t>(i)) % kHurtQueue];
        if (q.ready != 2) continue;
        if (in.tells) TellHurt(h, q, in);
        else ++h.not_now;
        InterlockedExchange(&q.ready, 0);
    }
    InterlockedExchange(&h.watch, in.tells);
}
inline bool SamIsDown(int state) { return state == 25 || state == 27 || (state >= 34 && state <= 37); }
inline bool GiveHurt(const Hurt& e, const BYTE* param, const HurtIn& in, uint64_t by) {
    void* const from = by >> 56 == kEnemyKind ? Call<void*>(kEntityOfId, nullptr, &by) : nullptr;
    BYTE* const ctx = Call<BYTE*>(kMakeAttack, from, static_cast<uint32_t>(e.attack));
    if (!ctx || Rd<const BYTE*>(ctx, 0x138) != param) return false;
    BYTE* const info = ctx + 0x120;
    double centre[3];
    for (int i = 0; i < 3; ++i) centre[i] = in.me[i] + e.centre[i];
    memcpy(info + 0x10, &e.charge, 4), memcpy(info + 0x28, centre, 24), info[0x88] = e.charged, memcpy(info + 0x98, &e.flown, 4), memcpy(info + 0x9C, &e.extra, 4), memcpy(info + 0xA8, e.times, 12);
    const float most = Rd<float>(param, 0x38), amount = e.amount < most ? e.amount : -1;
    alignas(16) const float push[4] = {e.push[0], e.push[1], e.push[2], 0};
    Call<void>(kGiveHit, in.sam, ctx, amount, &push[0], 1.0f);
    return true;
}
inline HurtNo PlayHurt(Hurts& h, const Hurt& e, const HurtIn& in) {
    if (HurtSeen(h.seen, h.seens, e.number)) return HurtNo::Twice;
    if (!in.plays || !in.sam) return HurtNo::NotNow;
    if (!(llabs(in.now - e.when) <= static_cast<LONG64>(kHurtOld * static_cast<double>(g_echo.freq)))) return HurtNo::Old;
    if (e.area != in.area) return HurtNo::Elsewhere;
    if (SamIsDown(in.state)) return HurtNo::Down;
    CalledSo how = CalledSo::Nobody;
    const Person* const who = in.people && e.name ? PersonCalled(in.people, e.name, e.spot, e.who_kind, e.area, &how) : nullptr;
    if (who && Leads(who->id)) how = CalledSo::Nobody;
    if (how != CalledSo::Nobody && how != CalledSo::OtherSpot) return HurtNo::HasHim;
    const double at[3] = {e.at[0], e.at[1], e.at[2]};
    if (!(HurtFar2(at, in.me) <= kHurtReach * kHurtReach)) return HurtNo::Far;
    const BYTE* const param = AttackById(e.attack);
    if (!param) return HurtNo::Unknown;
    const bool led = who && how == CalledSo::Nobody;
    return GiveHurt(e, param, in, led ? who->id : 0) ? ++(led ? h.by_him : h.by_nobody), HurtNo::None : HurtNo::NotMade;
}
inline void PlayHurts(Hurts& h, const HurtIn& in) {
    const int n = h.waiting;
    h.waiting = 0;
    for (int i = 0; i < n; ++i) {
        const HurtNo no = PlayHurt(h, h.inbox[i], in);
        no == HurtNo::None ? ++h.given : ++h.no[static_cast<int>(no)];
    }
}
inline void HurtStep(Hurts& h, const HurtIn& in) { TellHurts(h, in), PlayHurts(h, in); }
inline HurtIn HurtInNow(bool world) {
    HurtIn in = {};
    in.now = Clock();
    BYTE *const sam = static_cast<BYTE*>(g_echo.sam_entity), *const co = Global(kAreaCoordinator);
    if (!world || !g_two_pcs || !sam || !g_echo.sam_model || !co || !Rd<BYTE>(co, 0xA8) || (g_echo.s.bits0 & (kLeaveBits | kStandBits | 1ll << 2)) || !TimeRuns() || g_leave.phase != LeavePhase::Idle) return in;
    if (!SkyInNow(true).open || PairAway()) return in;
    in.sam = sam, in.area = Rd<uint16_t>(co, 0x50), in.state = g_ears.state;
    memcpy(in.me, sam + 0xE8, 24);
    in.plays = !g_guest_elsewhere, in.people = g_people.mine;
    in.tells = !g_guest_elsewhere && g_body.entity && !g_body.leaving;
    if (in.tells) memcpy(in.him, g_body.spot, 24), in.rides = StateShown() == kRides;
    return in;
}
inline void HurtStep(bool world) {
    if (g_hurt.on) Guarded(&g_hurt.dead, "enemies hurt the other player", [&] { HurtStep(g_hurt, HurtInNow(world)); });
}
inline void PrepareHurt(NearPage& page) {
    static const struct { uint32_t at; BYTE n, bytes[16]; } known[] = {
        {kBlowHits, 15, {0x48, 0x8B, 0xC4, 0x48, 0x89, 0x58, 0x10, 0x48, 0x89, 0x70, 0x18, 0x48, 0x89, 0x78, 0x20}},
        {kBlastHits, 16, {0x4C, 0x8B, 0xDC, 0x49, 0x89, 0x5B, 0x18, 0x49, 0x89, 0x6B, 0x20, 0x57, 0x41, 0x54, 0x41, 0x55}},
        {kSweepHits, 16, {0x48, 0x8B, 0xC4, 0x55, 0x57, 0x41, 0x54, 0x41, 0x55, 0x41, 0x57, 0x48, 0x8D, 0xA8, 0x38, 0xF3}},
        {0xAC0A02, 7, {0x48, 0x81, 0xEC, 0xA0, 0x0D, 0x00, 0x00}},
        {kRodHits, 16, {0x48, 0x89, 0x5C, 0x24, 0x18, 0x48, 0x89, 0x74, 0x24, 0x20, 0x55, 0x57, 0x41, 0x55, 0x41, 0x56}},
        {0xAC11F2, 8, {0x48, 0x8D, 0xAC, 0x24, 0x40, 0xF4, 0xFF, 0xFF}},
        {kMakeAttack, 15, {0x48, 0x89, 0x5C, 0x24, 0x08, 0x48, 0x89, 0x74, 0x24, 0x10, 0x48, 0x89, 0x7C, 0x24, 0x18}},
        {0xABE8C3, 5, {0x48, 0x85, 0xFF, 0x74, 0x69}},
        {0xABE906, 11, {0x48, 0x8B, 0x80, 0x20, 0x03, 0x00, 0x00, 0x48, 0x89, 0x45, 0x00}},
        {kGiveHit, 16, {0x48, 0x89, 0x5C, 0x24, 0x08, 0x48, 0x89, 0x74, 0x24, 0x10, 0x57, 0x48, 0x81, 0xEC, 0x30, 0x01}},
        {0xAC1898, 8, {0xC5, 0xF8, 0x28, 0xDE, 0x48, 0x8D, 0x4C, 0x24}},
        {kHitOnce, 14, {0x4C, 0x8B, 0x42, 0x18, 0x4C, 0x8B, 0xD1, 0x0F, 0xB6, 0x82, 0x90, 0x00, 0x00, 0x00}},
        {0x1FBAA7B, 7, {0x80, 0xB9, 0x9C, 0x01, 0x00, 0x00, 0x00}},
        {0x1FBAA8B, 8, {0xC5, 0xF8, 0x5A, 0x91, 0x30, 0x01, 0x00, 0x00}},
        {0x1FBB38E, 4, {0x48, 0x8B, 0x41, 0x48}},
        {0xAC3AC1, 7, {0x4C, 0x8B, 0xA1, 0x10, 0x01, 0x00, 0x00}},
    };
    Hurts& h = g_hurt;
    bool same = true;
    for (const auto& k : known) same = same && !memcmp(g_echo.base + k.at, k.bytes, k.n);
    h.on = same && h.hook[0].Prepare(page, g_echo.base + kBlowHits, reinterpret_cast<const void*>(&BlowHook), 7) && h.hook[1].Prepare(page, g_echo.base + kBlastHits, reinterpret_cast<const void*>(&BlastHook), 7) &&
           h.hook[2].Prepare(page, g_echo.base + kSweepHits, reinterpret_cast<const void*>(&SweepHook), 5) && h.hook[3].Prepare(page, g_echo.base + kRodHits, reinterpret_cast<const void*>(&RodHook), 5);
}
inline void OpenHurt() {
    for (Detour& d : g_hurt.hook)
        if (g_hurt.on && !d.Enable()) g_hurt.on = false;
}
inline void LogHurt() {
    const Hurts& h = g_hurt;
    if (!g_log_now) return;
    const auto no = [&](HurtNo n) { return h.no[static_cast<int>(n)]; };
    g_log_now("enemies hurt the other player%s%s: told %d bullets, %d blows, %d blasts, %d swept blows, %d rods | attacks of enemies %lld, of players %lld, of others %lld | touched him %lld, behind a wall %d, "
              "hit him already %d, he rode %d, not now %d, ours %d, odd %lld, no way to look %d, list full %d, queue full %ld",
              h.on ? "" : " (OFF: the game's code differs)", h.dead ? " (OFF AFTER A FAULT)" : "", h.told[1], h.told[2], h.told[3], h.told[4], h.told[5], h.enemy, h.by_player, h.by_other,
              h.touched[1] + h.touched[2] + h.touched[3] + h.touched[4] + h.touched[5], h.walled, h.again, h.rode, h.not_now, h.ours, h.odd, h.no_ray, h.full, h.lost);
    g_log_now("hurt by the other PC's enemies: given to my Sam %d (from him %d, from nobody %d) | not given: my game has that enemy itself %d, down already %d, not now %d, too old %d, far from there %d, another area %d, told twice %d, not in my table %d, not made %d, too many %d, "
              "made no sense %d", h.given, h.by_him, h.by_nobody, no(HurtNo::HasHim), no(HurtNo::Down), no(HurtNo::NotNow), no(HurtNo::Old), no(HurtNo::Far), no(HurtNo::Elsewhere), no(HurtNo::Twice), no(HurtNo::Unknown), no(HurtNo::NotMade), no(HurtNo::Full), h.refused);
}

}
