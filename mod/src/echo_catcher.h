// Where the areas are kept, how one is started, and that the catcher should go round were read from Stranded Together 2 by TrollTaylor,
// https://github.com/TrollTaylor/stranded-together-2, GPL-3.0 (docs/re/enemies.md, docs/live-enemies.md). Written anew.
#pragma once

namespace ds2coop {

constexpr int kFightTable = 47, kCatchPoses = 48, kCatchBones = 49, kCatchParts = 4;
constexpr uint32_t kFightStart = 0x18E1610;
constexpr uint64_t kCatcherKind = 5;
constexpr double kFightReach = 150, kFightAgain = 15, kFightTurn = 15, kFightIdle = 3, kFightNear = 50, kFightHits = 10, kFightBack = 100;
constexpr uint64_t kDyingBits = (1ull << 10) | (1ull << 41);
enum FightSays : uint32_t { kFightWon = 1, kFightCan = 2, kFightHit = 4 };

struct FightRow {
    BYTE state;
    Id area;
    uint32_t map, fight, says;
    int32_t at[3];
    int32_t life;
};
struct Catching {
    FightRow mine = {}, his = {};
    LeadPose my_pose[kCatchParts] = {}, his_pose[kCatchParts] = {};
    LeadBones my_bones[kCatchParts] = {}, his_bones[kCatchParts] = {};
    LeadCame came[kCatchParts] = {};
    Led led[kCatchParts] = {};
    LONG64 skew = 0, best[2] = {}, best_from = 0;
    bool skewed = false;
    LeadSum wait, apart;
    void *volatile mover = nullptr, *volatile brain = nullptr, *volatile model = nullptr;
    volatile LONG64 ticked = 0, shown = 0;
    volatile LONG dead = 0, refused = 0;
    bool on = false, holds = false;
    int parts = 0, begun = 0, jumped = 0, told = 0, joints = 0;
    const char* why = "";
    LONG64 last = 0, sent = 0;
    LONG64 differs = 0;
    uint32_t even_in = 0;
    int evened = 0;
};
inline Catching g_catching;
inline ds2more::Fight& TheFight() { return ds2more::g_fight; }

constexpr Field kFightSent[] = {{offsetof(FightRow, area), 16, false}, {offsetof(FightRow, map), 28, false}};
inline void SetCatcherTables(Tables* all, const TableSet& in) {
    Catching& c = g_catching;
    const bool his = in.shells == g_shots.his, mine = !his && g_net.mine.shells && in.shells == g_net.mine.shells;
    if ((!his && !mine) || all->tables < 28 || all->tables > kFightTable) return;
    FillTables(all, kFightTable);
    Table &f = all->table[kFightTable], &p = all->table[kCatchPoses], &b = all->table[kCatchBones];
    all->tables = kCatchBones + 1;
    f.first = reinterpret_cast<BYTE*>(his ? &c.his : &c.mine), f.stride = sizeof(FightRow), f.slots = 1, f.field = kFightSent, f.fields = ARRAYSIZE(kFightSent), f.with = nullptr;
    f.live = [](const Table&, const BYTE* e, int, uint64_t* key) { return *key = As<FightRow>(e).fight | 1ull << 63, As<FightRow>(e).state == 2; };
    f.begin = [](const Table&, BYTE* e) { As<FightRow>(e).state = 1; };
    f.good = [](const Table&, const BYTE* e) {
        const FightRow& r = As<FightRow>(e);
        bool good = !None(r.area) && r.fight;
        for (int32_t v : r.at) good = good && v < 100000000 && v > -100000000;
        if (!good) InterlockedIncrement(&g_catching.refused);
        return good;
    };
    f.ready = [](const Table&, BYTE* e, uint64_t) { As<FightRow>(e).state = 2; };
    f.end = [](const Table&, BYTE* e) { As<FightRow>(e) = {}; };
    p = all->table[kPoseTable], b = all->table[kBonesTable];
    p.first = reinterpret_cast<BYTE*>(his ? c.his_pose : c.my_pose), p.slots = kCatchParts, p.with = nullptr;
    b.first = reinterpret_cast<BYTE*>(his ? c.his_bones : c.my_bones), b.slots = kCatchParts, b.with = nullptr;
    p.good = [](const Table& tb, const BYTE* e) {
        const LeadPose& r = As<LeadPose>(e);
        Catching& to = g_catching;
        if (!GoodLeadPose(r)) return InterlockedIncrement(&to.refused), false;
        if (tb.first == reinterpret_cast<const BYTE*>(to.his_pose)) {
            LeadCame& l = to.came[(e - tb.first) / tb.stride];
            auto& k = l.kept[l.count % kLeadKept];
            k.name = r.name, k.time = r.time, k.turn = r.turn, memcpy(k.at, r.at, 12), memcpy(k.joint, r.joint, sizeof(k.joint)), ++l.count;
        }
        return true;
    };
}

inline Id FightName(const ds2more::Fighter& f) {
    uint64_t v[2] = {f.area[0] ^ f.fight * 0x9E3779B97F4A7C15ull, f.area[1]};
    Id name;
    memcpy(&name, v, 16);
    return name;
}
inline bool SameArea(const ds2more::Fighter& a, const ds2more::Fighter& b) { return a.runs && b.runs && a.map == b.map && a.area[0] == b.area[0] && a.area[1] == b.area[1]; }
inline BYTE* CatcherOf(const BYTE* area) {
    const BYTE* const w = Global(kBtWorld);
    if (!w || Rd<int>(w, 0x5570) <= static_cast<int>(kCatcherKind)) return nullptr;
    const BYTE* const t = w + 0x20E0 + kCatcherKind * 0xE8;
    const int n = Rd<int>(t, 0xD8);
    BYTE* const* const list = Rd<BYTE* const*>(t, 0xE0);
    BYTE* only = nullptr;
    int many = 0;
    for (int i = 0; list && i < n && n <= 0x8000; ++i) {
        BYTE* const body = list[i];
        if (!body || Rd<uint64_t>(body, 0x320) >> 56 != kCatcherKind) continue;
        if (!memcmp(body + 0x288, area + 0x10, 16)) return body;
        only = body, ++many;
    }
    return many == 1 ? only : nullptr;
}
constexpr uint64_t kStoryFight = 0x53544F5259ull;
inline BYTE* StoryBoss(bool had) {
    const BYTE* const w = Global(kBtWorld);
    if (!w) return nullptr;
    for (const uint64_t kind : {53ull, 38ull, 49ull, 30ull}) {
        if (Rd<int>(w, 0x5570) <= static_cast<int>(kind)) continue;
        const BYTE* const t = w + 0x20E0 + kind * 0xE8;
        const int n = Rd<int>(t, 0xD8);
        BYTE* const* const list = Rd<BYTE* const*>(t, 0xE0);
        for (int i = 0; list && i < n && n <= 0x8000; ++i) {
            BYTE* const body = list[i];
            if (!body || !StoryBossId(Rd<uint64_t>(body, 0x320)) || !Rd<const void*>(body, 0xC0)) continue;
            if (BtAwake(body) || (had && BtDead(body))) return body;
        }
    }
    return nullptr;
}
inline bool CatcherHere(BYTE** body, Id* name) {
    const ds2more::Fight& f = TheFight();
    if (!g_catching.on || g_catching.dead || !f.me.runs || !f.me.fight || !f.boss) return false;
    *body = PuppetBody(f.boss), *name = FightName(f.me);
    return *body != nullptr;
}
inline double FightFar(const double* a, const double* b) { return sqrt((a[0] - b[0]) * (a[0] - b[0]) + (a[1] - b[1]) * (a[1] - b[1]) + (a[2] - b[2]) * (a[2] - b[2])); }
inline int FightTurn(ds2more::Fight& f, int me, LONG64 now) {
    const auto who = [&](int p) -> const ds2more::Fighter* {
        const ds2more::Fighter& o = p == me ? f.me : f.other[p];
        return p == me || (SameArea(o, f.me) && o.fight == f.me.fight) ? &o : nullptr;
    };
    const double held = static_cast<double>(now - f.turn_since) / static_cast<double>(g_echo.freq);
    const ds2more::Fighter* const has = f.me.turn >= 1 && f.me.turn <= ds2more::kPlayers ? who(f.me.turn) : nullptr;
    const bool stays = has && has->can, idle = stays && !has->hits && has->far_off > kFightNear;
    if (has && f.me.turn) f.had[f.me.turn] = now;
    if (stays && held < (idle ? kFightIdle : kFightTurn)) return f.me.turn;
    int next = 0;
    for (int p = 1; p <= ds2more::kPlayers; ++p) {
        const ds2more::Fighter* const o = who(p);
        if (!o || !o->can || p == f.me.turn || (stays && !o->hits && o->far_off > kFightNear)) continue;
        if (!next || f.had[p] < f.had[next]) next = p;
    }
    if (!next) return stays ? f.me.turn : me;
    f.turn_since = now, ++f.turns;
    return next;
}
inline void FightStep(bool world) {
    ds2more::Fight& f = TheFight();
    const int me = ds2more::g_table.me;
    BYTE* const m = Global(kBossAreas);
    const BYTE* const co = Global(kAreaCoordinator);
    const BYTE* const sam = static_cast<const BYTE*>(g_echo.sam_entity);
    const bool there = world && m && co && sam && g_echo.sam_model && me;
    if (!there) {
        f.me = {}, f.lead = 0, f.boss = 0;
        if (g_echo.on_title) f.done = 0;
        return;
    }
    const LONG64 now = Clock();
    const uint64_t bits = static_cast<uint64_t>(g_echo.s.bits0);
    const bool can = !(bits & (static_cast<uint64_t>(kLeaveBits) | kDyingBits));
    const uint32_t map = Rd<uint16_t>(co, 0x50);
    double at[3];
    memcpy(at, sam + 0xE8, 24);
    BYTE* const area = Rd<BYTE*>(m, 0x20);
    BYTE* const lone = area ? nullptr : StoryBoss(f.me.runs && f.me.area[1] == kStoryFight);
    uint64_t name[2] = {};
    if (area) memcpy(name, area + 0x10, 16);
    else if (lone) name[0] = Rd<uint64_t>(lone, 0x320) >> 56, name[1] = kStoryFight;
    if (f.me.runs && memcmp(name, f.me.area, 16)) {
        f.done = f.me.fight, f.done_won = f.me.won, f.done_at = now;
        Event("boss area: over here%s", f.me.won ? ", the catcher is dead" : "");
        f.me = {}, f.boss = 0;
    }
    if (area || lone) {
        const bool fresh = !f.me.runs;
        if (fresh) f.me = {}, memcpy(f.me.area, name, 16), f.me.map = map, memcpy(f.me.at, area ? area + 0x20 : lone + 0xE8, 24), f.me.runs = true;
        for (int p = 1; p <= ds2more::kPlayers; ++p) {
            const ds2more::Fighter& o = f.other[p];
            if (p == me || !SameArea(o, f.me) || o.won || (!fresh && p > me) || o.fight == f.me.fight || (f.me.fight && p > me)) continue;
            f.me.fight = o.fight;
            break;
        }
        if (!f.me.fight) f.me.fight = static_cast<uint32_t>(me) << 28 | (static_cast<uint32_t>(now / (g_echo.freq / 16)) & 0xFFFFFFF);
        if (fresh) Event("boss area: runs here, fight %X, its middle %.0f m from my Sam", f.me.fight, FightFar(at, f.me.at)), f.turn_since = now;
        BYTE* const body = area ? CatcherOf(area) : lone;
        f.boss = body ? Rd<uint64_t>(body, 0x320) : 0;
        if (body && BtDead(body)) f.me.won = true;
        f.me.can = can, f.me.far_off = body ? FightFar(at, reinterpret_cast<const double*>(body + 0xE8)) : 999;
        const uint32_t hurt = BossHurt();
        if (hurt != f.hurt) f.hurt = hurt, f.hit_at = now;
        f.me.hits = f.hit_at && static_cast<double>(now - f.hit_at) < kFightHits * static_cast<double>(g_echo.freq);
    }
    f.lead = 0;
    if (f.me.runs) {
        int says = me;
        for (int p = 1; p < me; ++p)
            if (SameArea(f.other[p], f.me) && f.other[p].fight == f.me.fight) { says = p; break; }
        if (says == me) f.lead = f.me.turn = FightTurn(f, me, now);
        else {
            f.lead = f.me.turn = f.other[says].turn, f.turn_since = now;
            const int p = f.lead;
            if (p != me && (p < 1 || p > ds2more::kPlayers || !SameArea(f.other[p], f.me))) f.lead = says;
        }
        return;
    }
    if (area || !can || (f.asked_at && now - f.asked_at < g_echo.freq * 3)) return;
    for (int p = 1; p <= ds2more::kPlayers; ++p) {
        const ds2more::Fighter& o = f.other[p];
        if (p == me || !o.runs || o.won || o.area[1] == kStoryFight || o.map != map || FightFar(at, o.at) > kFightReach) continue;
        if (o.fight == f.done && (f.done_won || static_cast<double>(now - f.done_at) < kFightAgain * static_cast<double>(g_echo.freq))) continue;
        if (o.fight == f.done && FightFar(at, o.at) > kFightBack) continue;
        Id id;
        memcpy(&id, o.area, 16), f.asked_at = now, ++f.asked;
        Event("boss area: another player is in one %.0f m from my Sam, it starts here too", FightFar(at, o.at));
        Call<void>(kFightStart, static_cast<const void*>(&id));
        return;
    }
}

inline void CatcherLetGo(Catching& c) {
    c.mover = c.brain = c.model = nullptr, c.holds = false;
    for (Led& d : c.led) d.led = d.wrote = false;
}
inline void CatcherTell(Catching& c, BYTE* body, uint32_t fight, const LeadIn& in, double others) {
    const double every = (others < 80 ? 1 / 12.0 : 1 / 5.0) * (in.weak ? 2 : 1);
    if (in.waiting > 40 || static_cast<double>(in.now - c.sent) < every * static_cast<double>(g_echo.freq)) return;
    BYTE *const model = ModelOf(body), *const pose = model ? PoseOf(model) : nullptr;
    const int n = JointCount(pose);
    c.joints = n;
    if (n < 1 || n > kCatchParts * kLeadJoints) return;
    c.sent = in.now;
    float turn[9], q[4];
    memcpy(turn, body + 0x100, 36), TurnToQuat(turn, q);
    const float* const joint = Rd<const float*>(pose, 0x30);
    for (int k = 0; k < kCatchParts; ++k) {
        LeadPose& e = c.my_pose[k];
        LeadBones& b = c.my_bones[k];
        const int first = k * kLeadJoints;
        if (first >= n) { e = {}, b = {}; continue; }
        const uint32_t name = fight * 8 + static_cast<uint32_t>(k) + 1;
        const bool fresh = e.state != 2 || e.name != name;
        if (fresh) e = {}, b = {}, e.id = b.id = name, e.name = b.name = name;
        e.what = static_cast<uint32_t>(n) << 8 | kPuppetUp, e.turn = KeepTurn(e.turn, q);
        for (int i = 0; i < 3; ++i) e.at[i] = static_cast<int32_t>(floor(Rd<double>(body, 0xE8 + static_cast<size_t>(i) * 8) * 1000 + 0.5));
        for (int j = 0; j < kLeadJoints && first + j < n; ++j) {
            const float* const v = joint + static_cast<size_t>(first + j) * 12;
            e.joint[j] = fresh ? PackTurn(v) : KeepTurn(e.joint[j], v), b.at[j] = fresh ? PackBone(v + 4) : KeepBone(b.at[j], v + 4);
        }
        e.time = in.now > e.time ? in.now : e.time + 1, e.state = b.state = 2;
    }
    ++c.told;
}
inline const char* CatcherFollow(Catching& c, BYTE* body, uint64_t id, uint32_t fight, const LeadIn& in, double dt) {
    BYTE *const mover = Rd<BYTE*>(body, 0xC0), *const model = ModelOf(body), *const pose = model ? PoseOf(model) : nullptr;
    BYTE *const mind = PuppetPart(body, kTypeBrain), *const brain = mind ? Rd<BYTE*>(mind, 0x50) : nullptr;
    const int n = JointCount(pose), parts = (n + kLeadJoints - 1) / kLeadJoints;
    if (!mover || Rd<const BYTE*>(mover, 0) != g_echo.base + kFeetVtable || !brain || Rd<const BYTE*>(brain, 0) != g_echo.base + kBrainVtable) return "other parts";
    if (n < 1 || parts > kCatchParts) return "joints";
    double need = 0;
    for (int k = 0; k < parts; ++k) {
        const LeadPose& p = c.his_pose[k];
        const LeadBones& b = c.his_bones[k];
        const uint32_t name = fight * 8 + static_cast<uint32_t>(k) + 1;
        if (p.state != 2 || b.state != 2 || p.name != name || b.name != name) return "nothing told yet";
        if (static_cast<int>(p.what >> 8) != n) return "another body there";
        Led& d = c.led[k];
        if (d.id != id || d.fallen != static_cast<int>(name)) {
            memset(static_cast<void*>(&d), 0, sizeof(d));
            d.id = id, d.there = k, d.fallen = static_cast<int>(name), d.seen = c.came[k].count > kLeadKept ? c.came[k].count - kLeadKept : 0;
        }
        d.body = body, d.mover = mover, d.model = model, d.brain = brain, d.of = n, d.joints = n - k * kLeadJoints < kLeadJoints ? n - k * kLeadJoints : kLeadJoints;
        LeadNews(c, d, p, b, in.now);
        if (d.count < 2 || in.now - d.news > g_echo.freq * 3 / 2) return "no news";
        need = d.need > need ? d.need : need;
    }
    double at[3], other[3], found[3], apart = 0;
    float q[4], q2[4];
    for (int k = 0; k < parts; ++k) c.led[k].need = need, c.led[k].lag = c.led[0].lag, LeadChoose(c, c.led[k], in.now, dt, k ? other : at, k ? q2 : q);
    Led& d = c.led[0];
    memcpy(found, body + 0xE8, 24);
    for (int k = 0; k < 3; ++k) apart += (at[k] - found[k]) * (at[k] - found[k]);
    apart = sqrt(apart), c.apart.Add(apart);
    if (!c.holds) {
        const bool jump = apart > 25;
        float turn[9];
        memcpy(turn, body + 0x100, 36), TurnToQuat(turn, d.from);
        for (int k = 0; k < 3; ++k) d.off[k] = jump ? 0 : found[k] - at[k];
        d.glide = jump || apart < 2.5 ? 0.25 : apart / 10, d.w = jump ? 1.0f : 0.0f;
        ++c.begun, c.jumped += jump;
    }
    d.w = d.w + dt / 0.5 < 1 ? static_cast<float>(d.w + dt / 0.5) : 1.0f;
    for (int k = 0; k < 3; ++k) d.off[k] *= exp(-dt / d.glide), at[k] += d.off[k];
    if (d.w < 1) MixQuat(d.from, q, d.w, q);
    alignas(32) BYTE place[0x40];
    LeadGround(at, q, place);
    c.mover = mover, c.brain = brain, c.model = model, c.parts = parts, c.holds = true;
    Call<void>(kPlaceEntity, body, static_cast<const void*>(place));
    LeadPlace(d);
    for (int k = 0; k < parts; ++k) c.led[k].led = c.led[k].wrote = true;
    return nullptr;
}
inline void CatcherLife(Catching& c, BYTE* body, const ds2more::Fighter& me, const ds2more::Fighter* o, int partner, LONG64 now) {
    BYTE* const part = PuppetPart(body, kTypeNpcHarm);
    const Gauge life = part ? LifeOf(part) : Gauge{};
    c.mine.life = life.there && life.now >= 1 ? static_cast<int32_t>(life.now) : 0;
    const int32_t his = c.his.state == 2 ? c.his.life : 0;
    if (!o || !SameArea(*o, me) || o->fight != me.fight || !c.mine.life || !his || abs(c.mine.life - his) <= 2) {
        if (o && o->fight == me.fight && c.mine.life && his) c.even_in = me.fight;
        return void(c.differs = 0);
    }
    if (!c.differs) c.differs = now;
    if (static_cast<double>(now - c.differs) < 1.5 * static_cast<double>(g_echo.freq)) return;
    if (c.even_in == me.fight ? partner > ds2more::g_table.me : his > c.mine.life) return;
    if (his > life.most) return;
    Event("boss: he has %d left there and %d here: the same from now on", his, c.mine.life);
    As<float>(Rd<BYTE*>(part, 0x168) + 0x34) = static_cast<float>(his), c.mine.life = his, c.differs = 0, ++c.evened;
}
inline void CatcherStep(Catching& c, bool world) {
    ds2more::Fight& f = TheFight();
    const LeadIn in = LeadInNow(world);
    const int him = static_cast<int>(ds2more::g_table.seat[kSeat].player), partner = him ? him : g_friend_link ? 0 : ds2more::g_table.me == 1 ? 2 : 1;
    const double dt = c.last && in.now > c.last ? static_cast<double>(in.now - c.last) / static_cast<double>(g_echo.freq) : 0;
    c.last = in.now;
    for (int p = 1; p <= ds2more::kPlayers; ++p)
        if (p != partner && f.other[p].seat == kSeat) f.other[p] = {};
    if (partner >= 1 && partner <= ds2more::kPlayers) {
        ds2more::Fighter& o = f.other[partner];
        const FightRow& r = c.his;
        if (g_two_pcs && g_pair.open && r.state == 2) {
            memcpy(o.area, &r.area, 16), o.map = r.map, o.fight = r.fight, o.won = r.says & kFightWon, o.can = r.says & kFightCan, o.hits = r.says & kFightHit;
            o.turn = static_cast<int>(r.says >> 4 & 15), o.far_off = (r.says >> 8) / 10.0, o.runs = true, o.seat = kSeat;
            for (int k = 0; k < 3; ++k) o.at[k] = r.at[k] / 1000.0;
        } else if (o.seat == kSeat) o = {};
    }
    if (kSeat == 1) FightStep(world);
    const ds2more::Fighter& me = f.me;
    if (!in.world || !me.runs || !me.fight) {
        c.mine = {}, CatcherLetGo(c), c.why = "";
        for (int k = 0; k < kCatchParts; ++k) c.my_pose[k] = {}, c.my_bones[k] = {};
        return;
    }
    FightRow r = {};
    r.state = 2, memcpy(&r.area, me.area, 16), r.map = me.map, r.fight = me.fight;
    r.says = (me.won ? kFightWon : 0) | (me.can ? kFightCan : 0) | (me.hits ? kFightHit : 0) | static_cast<uint32_t>(me.turn & 15) << 4 | static_cast<uint32_t>((me.far_off < 999 ? me.far_off : 999) * 10) << 8;
    for (int k = 0; k < 3; ++k) r.at[k] = static_cast<int32_t>(floor(me.at[k] * 1000 + 0.5));
    r.life = c.mine.life;
    if (c.mine.state == 2 && (c.mine.says ^ r.says) >> 8 && !((c.mine.says ^ r.says) & 0xFF) && abs(static_cast<int>(c.mine.says >> 8) - static_cast<int>(r.says >> 8)) < 20) r.says = c.mine.says;
    c.mine = r;
    BYTE* const body = f.boss ? PuppetBody(f.boss) : nullptr;
    const bool lives = body && !BtDead(body) && BtAwake(body);
    if (!lives || f.lead != ds2more::g_table.me)
        for (int k = 0; k < kCatchParts; ++k) c.my_pose[k] = {}, c.my_bones[k] = {};
    if (!lives) c.mine.life = 0;
    if (!lives || dt <= 0) return CatcherLetGo(c), void(c.why = "");
    CatcherLife(c, body, me, partner >= 1 ? &f.other[partner] : nullptr, partner, in.now);
    if (f.lead == ds2more::g_table.me) {
        CatcherLetGo(c), c.why = "";
        const ds2more::Fighter* const o = partner >= 1 ? &f.other[partner] : nullptr;
        if (o && SameArea(*o, me)) CatcherTell(c, body, me.fight, in, o->far_off);
        return;
    }
    if (f.lead != partner) return CatcherLetGo(c), void(c.why = "");
    c.why = CatcherFollow(c, body, f.boss, me.fight, in, dt > 0.1 ? 0.1 : dt);
    if (c.why) CatcherLetGo(c);
}
inline void CatchersStep(bool world) {
    Catching& c = g_catching;
    if (!c.on) return;
    InterlockedExchange64(&c.ticked, Now());
    Guarded(&c.dead, "one catcher for all", [&] { CatcherStep(c, world); });
    if (c.dead) CatcherLetGo(c), c.mine = {};
}

inline bool CatcherRuns() { return !g_catching.dead && !g_echo.off && Now() - g_catching.ticked < g_echo.freq * 2; }
inline bool CatcherFeet(const void* mover) { return mover && g_catching.mover == mover && CatcherRuns(); }
inline bool CatcherMind(const void* brain) { return brain && g_catching.brain == brain && CatcherRuns(); }
inline bool CatcherAnimated(BYTE* model) {
    Catching& c = g_catching;
    if (c.model != model || !CatcherRuns()) return false;
    __try {
        const Led& d = c.led[0];
        if (!d.led || Rd<BYTE*>(model, 0x48) != d.body || Rd<uint64_t>(d.body, 0x320) != d.id) return true;
        alignas(32) BYTE place[0x40];
        memcpy(place, d.place, sizeof(place));
        Call<void>(kPlaceEntity, d.body, static_cast<const void*>(place));
        BYTE* const pose = PoseOf(model);
        if (!pose || JointCount(pose) != d.of) return true;
        float* const joint = Rd<float*>(pose, 0x30);
        for (int k = 0; k < c.parts; ++k)
            for (int j = 0; j < c.led[k].joints; ++j) {
                float* const o = joint + static_cast<size_t>(k * kLeadJoints + j) * 12;
                const float* const v = c.led[k].want + static_cast<size_t>(j) * 8;
                MixQuat(o, v, d.w, o);
                for (int i = 4; i < 7; ++i) o[i] += (v[i] - o[i]) * d.w;
            }
        if (SetJoints(model, joint, d.of)) InterlockedIncrement64(&c.shown);
    } __except (FeatureFault(GetExceptionInformation(), &c.dead, "one catcher for all")) {
    }
    return true;
}

inline void PrepareCatchers() {
    static const struct { uint32_t at; BYTE n, bytes[16]; } known[] = {
        {kFightStart, 11, {0x48, 0x83, 0xEC, 0x28, 0x4C, 0x8B, 0x15, 0x05, 0xDA, 0x95, 0x04}},
        {0x18E161B, 5, {0x49, 0x83, 0x7A, 0x20, 0x00}},
    };
    bool same = g_bts.on && g_lead.on && g_harm.on;
    for (const auto& k : known) same = same && !memcmp(g_echo.base + k.at, k.bytes, k.n);
    g_catching.on = same;
}
inline void LogCatchers() {
    Catching& c = g_catching;
    const ds2more::Fight& f = TheFight();
    if (!g_log_now || !(g_two_pcs || c.dead)) return;
    if (!c.on || c.dead || c.his.state || c.begun || (kSeat == 1 && f.me.runs))
        g_log_now("catcher%s%s: fight here %X, there %X, its turn is on player %d (I am %d), turns %d | led here %s%s, begun %d, jumped %d, %.2f m from his place on average, %.2f at most, poses shown %lld, told %d, joints %d, refused %ld | his life made the same %d | areas started for others %d",
                  c.on ? "" : " (OFF: the game's code differs)", c.dead ? " (OFF AFTER A FAULT)" : "", f.me.fight, c.his.state == 2 ? c.his.fight : 0, f.lead, ds2more::g_table.me, f.turns, c.holds ? "yes" : "no: ", c.holds || !c.why ? "" : c.why,
                  c.begun, c.jumped, c.apart.Mean(), c.apart.most, c.shown, c.told, c.joints, c.refused, c.evened, f.asked);
    c.apart = c.wait = {};
}

}
