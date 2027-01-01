// The names, the places and the way a death is given were read from Stranded Together 2 by TrollTaylor, https://github.com/TrollTaylor/stranded-together-2, GPL-3.0, and written anew.
#pragma once

namespace ds2coop {

constexpr int kBtTable = 45, kBts = 64, kBtHits = 64;
constexpr uint32_t kBtWorld = 0x623DEB0, kBtHarm = 0x3358248, kTypeNpcHarm = 0x4432850, kFeetVtable = 0x337D010;
constexpr uint64_t kBtKind = 6, kHunterKind = 43;
constexpr double kBtNear = 220, kBtGone = 260, kBtAt = 3, kBtLeaves = 5;
constexpr double kBtForgets = 900;
enum BtSays : uint32_t { kBtFell = 1, kBtGuests = 2, kBtAtSam = 4, kBtTorn = 8 };

struct BtRow {
    uint64_t id;
    BYTE state;
    LONG64 sent;
    Id name;
    uint32_t area, says;
    LONG64 time;
    int32_t at[3];
    uint32_t turn;
    uint32_t hurt;
};
struct BtMine {
    BYTE *body, *mover;
    double hurt, shown[3], pace[3];
    LONG64 held_since, dead_at, news, torn;
    int32_t from[3];
    uint32_t taken;
    bool dead, his_death, struck, at_me, theirs, held;
    bool boss;
};
struct BtHit {
    uint64_t id;
    float amount;
};
struct BtOnce {
    uint64_t id;
    double hurt;
    float life;
    uint32_t taken;
    bool struck, his_death;
};
struct Bts {
    BtOnce once[kBts] = {};
    int onces = 0, again = 0;
    BtRow mine[kBts] = {}, his[kBts] = {};
    BtMine know[kBts] = {};
    void* volatile mover[kBts] = {};
    SRWLOCK lock = SRWLOCK_INIT;
    BtHit due[kBtHits] = {}, done[kBtHits] = {};
    int dues = 0, dones = 0;
    LONG64 neil_at = 0;
    LONG64 boss_waits = 0;
    LONG64 last = 0, looked = 0, ticked = 0;
    volatile LONG many = 0, dead = 0, hook_dead = 0, refused = 0, given = 0, lost = 0, kept = 0, limits = 0;
    volatile LONG64 feet_out = 0;
    bool on = false;
    int told = 0, both = 0, holding = 0, most = 0, mine_now = 0, begun = 0, jumped = 0, turns = 0, fell = 0, fell_there = 0, made_whole = 0, odd_mover = 0, old = 0;
    double sum = 0, worst = 0;
    LONG64 seen = 0;
    BtMine boss_was = {};
    Id boss_name = {};
    uint64_t boss_id = 0;
    uint32_t boss_told = 0;
};
inline Bts g_bts;

constexpr Field kBtSent[] = {{offsetof(BtRow, name), 24, false}, {offsetof(BtRow, time), 8, true}, {offsetof(BtRow, at), 20, false}};
inline void SetBtTable(Tables* all, const TableSet& in) {
    BtRow* const rows = in.shells == g_shots.his ? g_bts.his : g_net.mine.shells && in.shells == g_net.mine.shells ? g_bts.mine : nullptr;
    if (!rows || all->tables < 17 || all->tables > kBtTable) return;
    FillTables(all, kBtTable);
    Table& t = all->table[kBtTable];
    all->tables = kBtTable + 1;
    t.first = reinterpret_cast<BYTE*>(rows), t.stride = sizeof(BtRow), t.slots = kBts, t.field = kBtSent, t.fields = ARRAYSIZE(kBtSent), t.with = nullptr;
    t.live = [](const Table&, const BYTE* e, int, uint64_t* key) { return *key = As<BtRow>(e).id | 1ull << 63, As<BtRow>(e).state == 2; };
    t.begin = [](const Table&, BYTE* e) { As<BtRow>(e).state = 1; };
    t.good = [](const Table&, const BYTE* e) {
        const BtRow& r = As<BtRow>(e);
        bool good = !None(r.name) && r.time > 0 && r.hurt < 100000000;
        for (int32_t v : r.at) good = good && v < 100000000 && v > -100000000;
        if (!good) InterlockedIncrement(&g_bts.refused);
        return good;
    };
    t.ready = [](const Table&, BYTE* e, uint64_t) { As<BtRow>(e).state = 2; };
    t.end = [](const Table&, BYTE* e) { As<BtRow>(e) = {}; };
}

inline bool BtAwake(const BYTE* body) { return (Rd<uint64_t>(body, 0x98) & (1ull << 28 | 1ull << 29 | 1ull << 31 | 1ull << 9)) == 1ull << 28; }
inline bool StoryBossId(uint64_t id) {
    const int k = static_cast<int>(id >> 56);
    return k == 30 || k == 38 || k == 49 || k == 53;
}
inline bool BtDead(const BYTE* body) { return Rd<uint64_t>(body, 0x98) >> 8 & 1; }
inline double BtFar2(const BYTE* body, const double* from) {
    double d = 0;
    for (int k = 0; k < 3; ++k) d += (Rd<double>(body, 0xE8 + static_cast<size_t>(k) * 8) - from[k]) * (Rd<double>(body, 0xE8 + static_cast<size_t>(k) * 8) - from[k]);
    return d;
}
inline const BtRow* BtCalled(const BtRow* list, const Id& name, uint32_t area) {
    for (int i = 0; i < kBts; ++i)
        if (list[i].state == 2 && list[i].name == name && list[i].area == area) return &list[i];
    return nullptr;
}
inline void BtLetGo(Bts& b, int i) {
    if (b.know[i].held) b.know[i].held = false;
    b.mover[i] = nullptr;
}
inline float BtLife(uint64_t id) {
    BYTE *const body = PuppetBody(id), *const part = body ? PuppetPart(body, kTypeNpcHarm) : nullptr;
    const Gauge life = part ? LifeOf(part) : Gauge{};
    return life.there ? life.now : -1;
}
inline void BtForget(Bts& b, int i) {
    const BtMine& m = b.know[i];
    if (b.mine[i].state == 2 && !m.boss && !m.dead && (m.hurt > 0 || m.taken)) b.once[b.onces++ % kBts] = {b.mine[i].id, m.hurt, BtLife(b.mine[i].id), m.taken, m.struck, m.his_death};
    ds2more::BtLeaves(b.mine[i].id, kSeat), BtLetGo(b, i), b.mine[i] = {}, b.know[i] = {};
}
inline void BtAgain(Bts& b, BtRow& r, BtMine& m) {
    const float life = BtLife(r.id);
    for (BtOnce& o : b.once)
        if (o.id && o.id == r.id && !(life >= 0 && o.life >= 0 && life > o.life + 1)) m.hurt = o.hurt, m.taken = o.taken, m.struck = o.struck, m.his_death = o.his_death, r.hurt = static_cast<uint32_t>(o.hurt * 10), o = {}, ++b.again;
}

inline bool CatcherHere(BYTE** body, Id* name);
inline uint32_t BossHurt() {
    for (int i = 0; i < kBts; ++i)
        if (g_bts.mine[i].state == 2 && g_bts.know[i].boss && !g_bts.know[i].dead) return static_cast<uint32_t>(g_bts.know[i].hurt);
    return 0;
}
inline void LookForBoss(Bts& b, uint32_t area) {
    BYTE* body = nullptr;
    Id name = {};
    const bool here = CatcherHere(&body, &name);
    int room = -1;
    for (int k = 0; k < kBts; ++k) {
        if (b.mine[k].state != 2) { room = room < 0 ? k : room; continue; }
        if (!b.know[k].boss || b.know[k].dead) continue;
        if (here && b.mine[k].name == name && b.mine[k].id == Rd<uint64_t>(body, 0x320)) return;
        b.boss_was = b.know[k], b.boss_name = b.mine[k].name, b.boss_id = b.mine[k].id, b.boss_told = b.mine[k].hurt;
        BtForget(b, k), room = room < 0 ? k : room;
    }
    if (!here || room < 0 || !BtAwake(body) || BtDead(body)) return;
    for (int k = 0; k < kBts; ++k)
        if (b.mine[k].state == 2 && b.mine[k].name == name) return;
    BtRow& r = b.mine[room];
    r = {}, b.know[room] = {}, b.know[room].boss = true;
    r.id = Rd<uint64_t>(body, 0x320), r.name = name, r.area = area, r.state = 2, r.time = Clock();
    if (b.boss_name == name && b.boss_id == r.id) b.know[room] = b.boss_was, r.hurt = b.boss_told;
    for (int k = 0; k < 3; ++k) r.at[k] = static_cast<int32_t>(floor(Rd<double>(body, 0xE8 + static_cast<size_t>(k) * 8) * 1000 + 0.5));
}
inline void LookForBts(Bts& b, const double* me, uint32_t area, uint64_t kind) {
    const BYTE* const w = Global(kBtWorld);
    if (!w || Rd<int>(w, 0x5570) <= static_cast<int>(kind)) return;
    const BYTE* const t = w + 0x20E0 + kind * 0xE8;
    const int n = Rd<int>(t, 0xD8);
    BYTE* const* const list = Rd<BYTE* const*>(t, 0xE0);
    if (n <= 0 || n > 0x8000 || !list) return;
    for (int i = 0; i < n; ++i) {
        const BYTE* const body = list[i];
        if (!body || !BtAwake(body) || BtDead(body) || !(BtFar2(body, me) < kBtNear * kBtNear)) continue;
        const uint64_t id = Rd<uint64_t>(body, 0x320);
        Id name = Rd<Id>(body, 0x288);
        if (kind == kHunterKind) {
            uint64_t called[2];
            if (!ds2more::CalledName(body, id, called)) continue;
            memcpy(&name, called, sizeof(name));
        }
        if (None(name)) continue;
        int same = -1, room = -1, old = -1;
        for (int k = 0; k < kBts; ++k) {
            if (b.mine[k].state != 2) { room = room < 0 ? k : room; continue; }
            if (b.mine[k].name == name) { same = k; break; }
            if (b.know[k].dead && (old < 0 || b.know[k].dead_at < b.know[old].dead_at)) old = k;
        }
        if (same >= 0 && b.mine[same].id == id) continue;
        const bool again = same >= 0 && b.know[same].dead;
        if (same >= 0) BtForget(b, same), room = same;
        else if (room < 0 && old >= 0) BtForget(b, old), room = old;
        if (room < 0) return;
        BtRow& r = b.mine[room];
        r = {}, b.know[room] = {};
        r.id = id, r.name = name, r.area = area, r.state = 2;
        for (int k = 0; k < 3; ++k) r.at[k] = static_cast<int32_t>(floor(Rd<double>(body, 0xE8 + static_cast<size_t>(k) * 8) * 1000 + 0.5));
        r.time = Clock();
        BtAgain(b, r, b.know[room]);
        if (const BtRow* const his = again ? BtCalled(b.his, name, area) : nullptr) b.know[room].taken = his->hurt, b.know[room].struck = his->says & kBtFell;
    }
}
inline void LookForBts(Bts& b, const double* me, uint32_t area) {
    LookForBoss(b, area);
    LookForBts(b, me, area, kBtKind), LookForBts(b, me, area, kHunterKind);
}
inline void BtGive(Bts& b, uint64_t id, float amount) {
    AcquireSRWLockExclusive(&b.lock);
    int k = 0;
    while (k < b.dues && b.due[k].id != id) ++k;
    if (k < b.dues) b.due[k].amount += amount;
    else if (b.dues < kBtHits) b.due[b.dues++] = {id, amount};
    ReleaseSRWLockExclusive(&b.lock);
}
inline void BtDone(Bts& b, uint64_t id, float lost) {
    AcquireSRWLockExclusive(&b.lock);
    int k = 0;
    while (k < b.dones && b.done[k].id != id) ++k;
    if (k < b.dones) b.done[k].amount += lost;
    else if (b.dones < kBtHits) b.done[b.dones++] = {id, lost};
    ReleaseSRWLockExclusive(&b.lock);
}
inline void BtHitsStep(Bts& b) {
    BtHit done[kBtHits], due[kBtHits];
    int n, dues;
    AcquireSRWLockExclusive(&b.lock);
    n = b.dones, memcpy(done, b.done, sizeof(BtHit) * static_cast<size_t>(n)), b.dones = 0;
    dues = b.dues, memcpy(due, b.due, sizeof(BtHit) * static_cast<size_t>(dues));
    ReleaseSRWLockExclusive(&b.lock);
    for (int i = 0; i < dues; ++i) {
        BYTE* const body = PuppetBody(due[i].id);
        if (body && !BtDead(body)) {
            if (BtAwake(body)) Call<void>(kMustUpdate, static_cast<void*>(body));
            continue;
        }
        AcquireSRWLockExclusive(&b.lock);
        for (int k = 0; k < b.dues; ++k)
            if (b.due[k].id == due[i].id) { b.due[k] = b.due[--b.dues]; break; }
        ReleaseSRWLockExclusive(&b.lock);
    }
    for (int i = 0; i < n; ++i) {
        bool known = false;
        for (int k = 0; k < kBts; ++k)
            if (b.mine[k].state == 2 && b.mine[k].id == done[i].id) b.know[k].hurt += done[i].amount, known = true;
        if (!known && StoryBossId(done[i].id)) {
            const BYTE* const body = PuppetBody(done[i].id);
            if (body && !BtDead(body)) BtDone(b, done[i].id, done[i].amount);
        }
    }
}
inline bool BtIsGuests(const BtMine& m, const BtRow& his, uint64_t id, double mine_far, LONG64 now) {
    const ds2more::BtClaim* const c = ds2more::BtHolder(id, now, g_echo.freq);
    const bool others = c && c->seat != kSeat, had = m.theirs && !others, at_him = his.says & kBtAtSam, at_us = m.at_me || (others && c->at_him);
    if (at_him != at_us) return at_him;
    if (now - m.held_since < g_echo.freq) return had;
    const double him = (his.says >> 8) / 10.0, us = others && c->far_off < mine_far ? c->far_off : mine_far;
    return had ? !(us + 2 < him * 0.8) : him + 2 < us * 0.8;
}
enum class BtPart { None, Leads, Follows };
inline BtPart BtPartOf(const BtRow& r, bool guest) {
    if (!g_friend_link) return guest ? BtPart::Follows : BtPart::Leads;
    const int lead = ds2more::BtLead(&r.name, r.area);
    return !lead ? BtPart::None : lead == ds2more::g_table.me ? BtPart::Leads : lead == static_cast<int>(ds2more::g_table.seat[kSeat].player) ? BtPart::Follows : BtPart::None;
}
inline void BtFollow(Bts& b, int i, const BtRow& his, LONG64 now, double dt) {
    BtMine& m = b.know[i];
    BYTE* const mover = PuppetPart(m.body, kTypeGroundMover);
    if (!mover || Rd<BYTE*>(m.body, 0xC0) != mover || Rd<const BYTE*>(mover, 0) != g_echo.base + kFeetVtable) return ++b.odd_mover, BtLetGo(b, i);
    const double f = static_cast<double>(g_echo.freq);
    const bool runs = m.body && Rd<uint64_t>(m.body, 0x320) >> 56 == kHunterKind;
    const double fastest = runs ? 16 : 8;
    if (his.time != m.news) {
        const double gap = m.news ? static_cast<double>(his.time - m.news) / f : 0;
        for (int k = 0; k < 3; ++k) {
            const double v = gap > 0.05 && gap < 3 ? (his.at[k] - m.from[k]) / 1000.0 / gap : 0;
            m.pace[k] = v > fastest || v < -fastest ? 0 : v, m.from[k] = his.at[k];
        }
        m.news = his.time;
    }
    double age = static_cast<double>(now - his.time) / f, to[3], off2 = 0;
    if (age > 4) return ++b.old, BtLetGo(b, i);
    age = age < 0 ? 0 : age > 0.6 ? 0.6 : age;
    const bool fresh = !m.held || m.mover != mover;
    if (fresh) memcpy(m.shown, m.body + 0xE8, 24), m.mover = mover, m.held = true, ++b.begun;
    for (int k = 0; k < 3 && runs; ++k) m.shown[k] += m.pace[k] * dt;
    for (int k = 0; k < 3; ++k) to[k] = his.at[k] / 1000.0 + m.pace[k] * age, off2 += (to[k] - m.shown[k]) * (to[k] - m.shown[k]);
    const double off = sqrt(off2), soft = off * (1 - exp(-dt / 0.3)), most = (off > 5 ? off : 5) * dt, go = off > 40 ? off : soft < most ? soft : most;
    b.jumped += off > 40;
    if (off > 1e-6) for (int k = 0; k < 3; ++k) m.shown[k] += (to[k] - m.shown[k]) * go / off;
    b.sum += off, ++b.seen, b.worst = off > b.worst ? off : b.worst;
    float turn[9], q[4], want[4];
    memcpy(turn, m.body + 0x100, 36), TurnToQuat(turn, q), UnpackTurn(his.turn, want), MixQuat(q, want, static_cast<float>(1 - exp(-dt / 0.25)), q);
    alignas(32) BYTE place[0x40];
    LeadGround(m.shown, q, place);
    b.mover[i] = mover;
    Call<void>(kPlaceEntity, m.body, static_cast<const void*>(place));
    if (Rd<const void*>(mover, 0xC30)) memcpy(mover + 0xC38, m.body + 0xE8, 0x40);
    memset(mover + 0xE0, 0, 0x20);
    Call<void>(kFeetAt, static_cast<void*>(mover + 0x940), static_cast<const void*>(m.body + 0xE8), false);
    ++b.holding;
}
constexpr uint32_t kNeilHarm = 0x3371180;
constexpr uint32_t kNeilWhole = 0x1B97180, kNeilSelf = 0x33707E8, kNeilTorn = 0x10000;
constexpr double kNeilLate = 0.5;
inline BYTE* NeilIn(BYTE* body) {
    BYTE* const part = body ? PuppetPart(body, kTypeNpcHarm) : nullptr;
    BYTE* const self = part && Rd<const BYTE*>(part, 0) == g_echo.base + kNeilHarm ? Rd<BYTE*>(part, 0xA00) : nullptr;
    return self && Rd<const BYTE*>(self, 0) == g_echo.base + kNeilSelf && Rd<const BYTE*>(self, 0x1F0) ? self : nullptr;
}
inline bool NeilTorn(BYTE* body) {
    const BYTE* const self = NeilIn(body);
    return self && Rd<uint32_t>(Rd<const BYTE*>(self, 0x1F0), 0x2D4) & kNeilTorn;
}
inline void NeilAsHis(Bts& b, BtMine& m, const BtRow& his, LONG64 now) {
    if (his.says & kBtTorn || !NeilTorn(m.body)) return void(m.torn = 0);
    if (!m.torn) return void(m.torn = now);
    if (now - m.torn < static_cast<LONG64>(kNeilLate * static_cast<double>(g_echo.freq))) return;
    m.torn = 0, Call<void>(kNeilWhole, NeilIn(m.body)), ++b.made_whole;
    Event("Neil: he was still in pieces here, and is whole where he is led: made whole");
}
inline void BtTell(Bts& b, int i, const LeadIn& in, bool guest, bool mine_to_say, double far_off) {
    BtRow& r = b.mine[i];
    BtMine& m = b.know[i];
    const uint32_t said = (m.dead && !m.his_death ? kBtFell : 0) | (m.theirs && !guest ? kBtGuests : 0) | (m.at_me ? kBtAtSam : 0) | (m.boss && !m.dead && NeilTorn(m.body) ? kBtTorn : 0), hurt = static_cast<uint32_t>(m.hurt * 10);
    const bool news = (r.says & 0xFF) != said || r.hurt != hurt;
    if (!news && in.now - r.sent < static_cast<LONG64>(static_cast<double>(g_echo.freq) * (mine_to_say && !m.dead ? in.weak ? 0.4 : 0.2 : 1))) return;
    r.sent = in.now, r.hurt = hurt;
    if (m.dead) { r.says = said; return; }
    r.says = said | static_cast<uint32_t>(far_off * 10) << 8, r.time = in.now > r.time ? in.now : r.time + 1;
    for (int k = 0; k < 3; ++k) r.at[k] = static_cast<int32_t>(floor(Rd<double>(m.body, 0xE8 + static_cast<size_t>(k) * 8) * 1000 + 0.5));
    float turn[9], q[4];
    memcpy(turn, m.body + 0x100, 36), TurnToQuat(turn, q), r.turn = KeepTurn(r.turn, q);
}
inline void BtsStep(Bts& b, const LeadIn& in, bool guest, uint32_t area) {
    const double dt = b.last && in.now > b.last ? static_cast<double>(in.now - b.last) / static_cast<double>(g_echo.freq) : 0;
    b.last = in.now, b.told = b.both = b.holding = b.mine_now = 0;
    if (!in.world) {
        for (int i = 0; i < kBts; ++i)
            if (b.mine[i].state) BtForget(b, i);
        for (BtOnce& o : b.once) o = {};
        InterlockedExchange(&b.many, 0);
        return;
    }
    if (dt <= 0) return;
    if (in.now - b.looked > g_echo.freq / 4) b.looked = in.now, LookForBts(b, in.me, area);
    BtHitsStep(b);
    for (int i = 0; i < kBts; ++i) {
        BtRow& r = b.mine[i];
        BtMine& m = b.know[i];
        if (r.state != 2) continue;
        m.body = PuppetBody(r.id);
        if (m.body && !m.dead && BtDead(m.body)) m.dead = true, m.dead_at = in.now, m.his_death ? ++b.fell_there : ++b.fell, BtLetGo(b, i);
        if (m.dead) {
            if (m.body && BtAwake(m.body) && !BtDead(m.body)) { BtForget(b, i); continue; }
            if (r.area != area || in.now - m.dead_at > static_cast<LONG64>(static_cast<double>(g_echo.freq) * kBtForgets)) { BtForget(b, i); continue; }
            ++b.told, BtTell(b, i, in, guest, false, 0);
            continue;
        }
        const double far_off = m.body ? sqrt(BtFar2(m.body, in.me)) : 1e9;
        if (m.boss) {
            if (!m.body || r.area != area) { LookForBoss(b, area); continue; }
        } else if (!m.body || r.area != area || !BtAwake(m.body) || !(far_off < kBtGone)) { BtForget(b, i); continue; }
        m.at_me = far_off < (m.at_me ? kBtLeaves : kBtAt);
        const BtRow* const his = BtCalled(b.his, r.name, area);
        const bool fell = his && his->says & kBtFell;
        const BtPart part = BtPartOf(r, guest);
        if (his) {
            ++b.both;
            if (his->hurt < m.taken) m.taken = his->hurt;
            if (his->hurt > m.taken) BtGive(b, r.id, static_cast<float>(his->hurt - m.taken) / 10), m.taken = his->hurt;
            if (fell && !m.struck) m.struck = m.his_death = true, BtGive(b, r.id, 1e6f);
        }
        if (!fell) m.struck = false;
        if (his && m.boss && part == BtPart::Follows) NeilAsHis(b, m, *his, in.now);
        const bool was = m.theirs;
        if (!his || fell || m.boss) m.theirs = false;
        else m.theirs = part == BtPart::Follows ? !(his->says & kBtGuests) : part == BtPart::Leads && BtIsGuests(m, *his, r.id, far_off, in.now);
        if (part == BtPart::Leads && m.theirs) m.theirs = ds2more::BtClaims(r.id, kSeat, (his->says >> 8) / 10.0, his->says & kBtAtSam, in.now, g_echo.freq);
        else if (was || part == BtPart::None) ds2more::BtLeaves(r.id, kSeat);
        if (m.theirs != was) m.held_since = in.now, ++b.turns;
        if (m.theirs && !m.at_me) BtFollow(b, i, *his, in.now, dt > 0.1 ? 0.1 : dt);
        else BtLetGo(b, i), ++b.mine_now;
        ++b.told, BtTell(b, i, in, part == BtPart::Follows, !m.theirs, far_off);
    }
    LONG many = 0;
    for (int i = 0; i < kBts; ++i)
        if (b.mover[i]) many = i + 1;
    InterlockedExchange(&b.many, many);
    b.most = b.holding > b.most ? b.holding : b.most;
}
inline void BtsStep(bool world) {
    Bts& b = g_bts;
    if (!b.on || (!g_two_pcs && !b.many)) return;
    InterlockedExchange64(&b.ticked, Now());
    Guarded(&b.dead, "BTs are kept together", [&] {
        const LeadIn in = LeadInNow(world);
        const BYTE* const co = Global(kAreaCoordinator);
        BtsStep(b, in, SkyInNow(world && g_echo.sam_model).guest, co ? Rd<uint16_t>(co, 0x50) : 0);
    });
    if (!b.dead) return;
    InterlockedExchange(&b.many, 0);
    for (BtRow& r : b.mine) r.state = 0;
}

inline bool CatcherFeet(const void* mover);
inline bool BtHeld(const void* mover) {
    if (CatcherFeet(mover)) return true;
    if (!g_bts.many || g_bts.dead || !mover || g_echo.off || Now() - g_bts.ticked > g_echo.freq * 2) return false;
    for (int k = 0, n = g_bts.many; k < n && k < kBts; ++k)
        if (g_bts.mover[k] == mover) return InterlockedIncrement64(&g_bts.feet_out), true;
    return false;
}
inline bool IsNeil(const BYTE* part) { return Rd<const BYTE*>(part, 0) == g_echo.base + kNeilHarm; }
inline void NeilLimits(BYTE* part, float life) {
    int& n = As<int>(part + 0xA20);
    const BYTE* const list = Rd<const BYTE*>(part, 0xA28);
    if (!list || n <= 0 || n > 16) return;
    while (n > 0 && Rd<float>(list, 8 * (n - 1)) >= life) --n, InterlockedIncrement(&g_bts.limits);
}
inline void NeilOpen(BYTE* part, uint64_t id) {
    if (part[0x58] && Leads(id)) part[0x58] = 0;
}
inline BtBlow BtBefore(BYTE* part) {
    BtBlow w = {};
    Bts& b = g_bts;
    ds2more::BtRunBegins();
    if (!b.on || b.dead || b.hook_dead || !g_two_pcs) return w;
    __try {
        const BYTE* const body = Rd<const BYTE*>(part, 0x48);
        if (Rd<const BYTE*>(part, 0) != g_echo.base + kBtHarm && !(body && StoryBossId(Rd<uint64_t>(body, 0x320)))) return w;
        const Gauge life = LifeOf(part);
        if (!body || !life.there || life.now <= 0) return w;
        w.id = Rd<uint64_t>(body, 0x320), w.before = life.now, w.on = true;
        bool stale = false;
        if (IsNeil(part)) stale = Now() - b.neil_at > g_echo.freq, b.neil_at = Now(), NeilLimits(part, life.now), NeilOpen(part, w.id);
        const bool boss = StoryBossId(w.id);
        if (!b.dues || (boss && Now() < b.boss_waits)) return w;
        float amount = 0;
        AcquireSRWLockExclusive(&b.lock);
        for (int i = 0; i < b.dues; ++i)
            if (b.due[i].id == w.id) { amount = b.due[i].amount, b.due[i] = b.due[--b.dues]; break; }
        ReleaseSRWLockExclusive(&b.lock);
        if (!(amount > 0) || stale) return w;
        w.given = amount < life.now ? amount : life.most + 1, ds2more::g_bt_given += w.given;
        if (boss) w.asked = amount, ds2more::g_bt_asked += amount;
        alignas(32) BYTE r[0x100];
        Call<void*>(kHarmNew, static_cast<void*>(r));
        memcpy(r, &w.given, 4), memcpy(r + 0x20, body + 0xE8, 24), r[0xFA] = 1;
        if (boss) memset(r + 0xB0, 0, 8);
        Call<void>(kHarmAdd, static_cast<void*>(part + 0x60), static_cast<const void*>(r));
        InterlockedIncrement(&b.given);
    } __except (FeatureFault(GetExceptionInformation(), &b.hook_dead, "hits on BTs count for both")) {
        w = {};
    }
    return w;
}
inline void BtAfter(const BYTE* part, const BtBlow& w) {
    const float given = ds2more::BtRunEnds();
    if (!w.on) return;
    Bts& b = g_bts;
    __try {
        const Gauge life = LifeOf(part);
        const float now = life.now > 0 ? life.now : 0;
        if (w.asked > 0 && life.there && now > 0 && !IsNeil(part)) {
            const float all = ds2more::g_bt_asked, left = all - (w.before - now), mine = left < w.asked ? left : w.asked;
            if (mine > 0.5f) ds2more::g_bt_asked -= mine, BtGive(b, w.id, mine), b.boss_waits = Now() + g_echo.freq / 4, InterlockedIncrement(&b.kept);
        }
        const float lost = life.there ? w.before - now - given : 0;
        if (!(lost > 0.05f)) return;
        InterlockedIncrement(&b.lost);
        BtDone(b, w.id, lost);
    } __except (FeatureFault(GetExceptionInformation(), &b.hook_dead, "hits on BTs count for both")) {
    }
}

inline void PrepareBts() {
    static const struct { uint32_t at; BYTE n, bytes[16]; } known[] = {
        {0x178406, 8, {0x4A, 0x8B, 0x84, 0x0A, 0xC0, 0x21, 0x00, 0x00}},
        {0x178419, 7, {0x4C, 0x39, 0x81, 0x20, 0x03, 0x00, 0x00}},
    };
    bool same = g_lead.on && g_harm.on;
    for (const auto& k : known) same = same && !memcmp(g_echo.base + k.at, k.bytes, k.n);
    same = same && Rd<const BYTE*>(g_echo.base, kFeetVtable) >= g_echo.base && Rd<const BYTE*>(g_echo.base, kBtHarm) >= g_echo.base;
    g_bts.on = same;
}
inline void LogBts() {
    Bts& b = g_bts;
    if (!g_log_now || !(g_two_pcs || b.dead)) return;
    int his = 0;
    for (const BtRow& r : b.his) his += r.state == 2;
    if (!b.on || b.dead || b.hook_dead || b.told || his || b.most)
        g_log_now("BTs%s%s: %d told, %d of his, %d in both | %d are where he has them (most %d), %d are mine | from his place %.2f m on average, %.2f at most | taken over %d, jumped %d, changed hands %d | "
                  "hits: mine %ld, his given %ld (a boss of the story had to get the rest later: %ld) | fell here %d, there %d | other mover %d, no news %d, refused %ld, steps of their feet left out %lld",
                  b.on ? "" : " (OFF: the game's code differs)", b.dead || b.hook_dead ? " (OFF AFTER A FAULT)" : "", b.told, his, b.both, b.holding, b.most, b.mine_now, b.seen ? b.sum / static_cast<double>(b.seen) : 0.0, b.worst,
                  b.begun, b.jumped, b.turns, b.lost, b.given, b.kept, b.fell, b.fell_there, b.odd_mover, b.old, b.refused, b.feet_out);
    b.sum = b.worst = 0, b.seen = 0;
}

}
