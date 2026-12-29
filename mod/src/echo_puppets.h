#pragma once

namespace ds2coop {

constexpr uint32_t kPlacePerson = 0x1AF2DF0, kHitPerson = 0x18B2A00;
constexpr uint32_t kTypeGroundMover = 0x4482750, kTypeBanditDamage = 0x44582C0;
constexpr uint16_t kSleepHits[] = {49, 54, 122};
constexpr double kPorterAway = 120, kPorterApart = 3;
constexpr double kPuppetNear = 60, kPuppetApart = 25, kPuppetMost = 400, kPuppetReach = 250, kPuppetUnseen = 50;
constexpr double kOwnClear = 80, kOwnBack = 60, kOwnReach = 100, kOwnNearer = 15;
constexpr double kOwnKeeps = 10, kOwnWakes = 2, kOwnWaits = 20, kOwnSame = 5;
enum PuppetMarks : uint32_t { kMarkAwake = 1, kMarkYours = 2, kMarkBusy = 4, kMarkLeftOut = 8, kMarkThere = 16, kMarkOut = 32, kMarksAll = 63 };
inline uint32_t PresentMarks(const BYTE* low);
constexpr double kElsewhereFar = 640, kElsewhereNear = 600;

enum PuppetLife : uint32_t { kPuppetUp, kPuppetDown, kPuppetDead, kPuppetTaken, kPuppetLives };
struct Puppet {
    uint64_t id;
    BYTE state;
    LONG64 at_time;
    uint32_t name;
    float at[3];
    uint32_t life;
    uint32_t marks;
};
struct Owned {
    uint64_t id;
    bool given;
    LONG64 changed, wanted;
};
struct Followed {
    uint64_t id;
    LONG64 apart_since, down_since, placed_at, hit_at;
    int placed, hits;
};
struct FellThere {
    Id spot;
    uint32_t name, kind, area;
    LONG64 heard, hit_at;
    int hits;
};
constexpr int kFellRoom = 64;
constexpr double kFellKept = 300;
struct Puppets {
    Puppet mine[kPeople] = {}, his[kPeople] = {};
    Followed follow[kPeople] = {};
    Owned owned[kPeople] = {};
    uint64_t theirs[kPeople] = {};
    FellThere fell_there[kFellRoom] = {};
    int kept_fell = 0, fell_later = 0;
    int given = 0, given_most = 0, gave = 0, took = 0, gave_asleep = 0, waited = 0;
    int busy_here = 0, busy_there = 0, not_agreed = 0;
    uint32_t busy_bits = 0;
    LONG64 looked = 0;
    volatile LONG dead = 0, refused = 0;
    bool on = false;
    int told = 0, told_down = 0;
    int same = 0, twice = 0, alone = 0, other_kind = 0, asleep = 0, bound = 0, not_walking = 0, apart = 0, in_sight = 0, too_far = 0, only_here_down = 0;
    int porters_moved = 0;
    int placed = 0, hit = 0, fell = 0, would_not_fall = 0, no_hit = 0, most_same = 0;
    float farthest = 0, farthest_ever = 0;
};
inline Puppets g_puppets;

struct PuppetIn {
    bool world, tells, follows, sees;
    LONG64 now;
    double me[3], him[3], cam[3];
    bool decides;
    const uint64_t* theirs;
};
inline bool Theirs(const PuppetIn& in, int i, uint64_t id) { return in.theirs ? in.theirs[i] == id : in.follows; }

inline bool GoodPuppet(const Puppet& p) {
    for (float v : p.at)
        if (!(fabsf(v) < 1e5f)) return false;
    return p.life < kPuppetLives && p.marks <= kMarksAll && (p.marks & (kMarkLeftOut | kMarkThere)) != (kMarkLeftOut | kMarkThere);
}
constexpr Field kPuppetSent[] = {{offsetof(Puppet, name), sizeof(uint32_t) * 6, false}};
inline void SetPuppetTableAt(Tables* all, Puppet* list, Puppets* with) {
    if (!list || all->tables < 19 || all->tables > 21) return;
    static BYTE nobody[8];
    for (int i = all->tables; i < 21; ++i) {
        Table& e = all->table[i];
        e = {}, e.first = nobody, e.stride = 8, e.slots = 1;
        e.live = [](const Table&, const BYTE*, int, uint64_t* key) { return *key = 0, false; };
        e.good = [](const Table&, const BYTE*) { return false; };
        e.begin = e.end = NothingToDo, e.ready = [](const Table&, BYTE*, uint64_t) {};
    }
    Table& t = all->table[21];
    all->tables = 22;
    t.first = reinterpret_cast<BYTE*>(list), t.stride = sizeof(Puppet), t.slots = kPeople, t.field = kPuppetSent, t.fields = 1, t.with = with;
    t.live = [](const Table&, const BYTE* e, int, uint64_t* key) { return *key = As<Puppet>(e).id | 1ull << 63, As<Puppet>(e).state == 2; };
    t.begin = [](const Table&, BYTE* e) { As<Puppet>(e).state = 1, As<Puppet>(e).id = 0; };
    t.good = [](const Table& tb, const BYTE* e) {
        const bool good = GoodPuppet(As<Puppet>(e));
        if (!good && tb.with) InterlockedIncrement(&static_cast<Puppets*>(tb.with)->refused);
        return good;
    };
    t.ready = [](const Table&, BYTE* e, uint64_t) { As<Puppet>(e).state = 2; };
    t.end = [](const Table&, BYTE* e) { As<Puppet>(e) = {}; };
}
inline void SetPuppetTable(Tables* all, const TableSet& in) {
    SetPuppetTableAt(all, in.shells == g_shots.his ? g_puppets.his : g_net.mine.shells && in.shells == g_net.mine.shells ? g_puppets.mine : nullptr, &g_puppets);
}

inline BYTE* PuppetBody(uint64_t id) {
    BYTE* const body = static_cast<int64_t>(id) > 0 ? Call<BYTE*>(kEntityOfId, nullptr, &id) : nullptr;
    return body && !(Rd<uint64_t>(body, 0x98) >> 29 & 1) ? body : nullptr;
}
inline BYTE* PuppetPart(BYTE* body, uint32_t type) { return static_cast<BYTE*>(Call<void*>(kFindComponent, static_cast<void*>(body + 0xA0), static_cast<const void*>(g_echo.base + type))); }
inline BYTE* PuppetLow(BYTE* body) {
    BYTE* const low = PuppetPart(body, kTypeNpcLow);
    return low && Rd<const BYTE*>(low, 0) == g_echo.base + kBanditLowVtable ? low : nullptr;
}
inline uint32_t PuppetState(const BYTE* low) {
    const int state = Rd<int>(low, 0x2D8);
    return state == 4 ? kPuppetDown : state == 3 ? kPuppetDead : state == 5 ? kPuppetTaken : kPuppetUp;
}

inline void TellPuppets(Puppets& p, const People& people, const PuppetIn& in) {
    p.told = p.told_down = 0;
    for (int i = 0; i < kPeople; ++i) {
        const Person& who = people.mine[i];
        Puppet& e = p.mine[i];
        if (who.state != 2 || !(who.kind >> 8)) { e = {}; continue; }
        if (e.id != who.id) e = {}, e.id = who.id;
        const double edge = kPuppetNear * kPuppetNear;
        const bool near_one = PersonFar2(who.at, in.me) < edge || PersonFar2(who.at, in.him) < edge;
        const bool given = in.decides && p.owned[i].id == who.id && p.owned[i].given;
        if (e.state != 2 || near_one || given != !!(e.marks & kMarkYours) || in.now - e.at_time >= g_echo.freq) {
            BYTE *const body = PuppetBody(who.id), *const low = body ? PuppetLow(body) : nullptr;
            if (!low) { e = {}; continue; }
            Puppet now = e;
            double moved = 0;
            for (int k = 0; k < 3; ++k) {
                now.at[k] = floorf(static_cast<float>(Rd<double>(body, 0xE8 + static_cast<size_t>(k) * 8)) * 4 + 0.5f) / 4;
                moved += (now.at[k] - e.at[k]) * (now.at[k] - e.at[k]);
            }
            now.life = PuppetState(low), now.name = who.name, now.state = 2;
            if (!GoodPuppet(now)) { e = {}; continue; }
            const BYTE* const mover = PuppetPart(body, kTypeGroundMover);
            now.marks = (Rd<uint64_t>(body, 0x98) >> 9 & 1 ? 0 : kMarkAwake) | (Rd<uint32_t>(low, 0x68) & 0x14 || (now.life == kPuppetUp && (!mover || !mover[0x68])) ? kMarkBusy : 0) |
                        (given ? kMarkYours : 0) | PresentMarks(low);
            if (e.state != 2 || moved >= 0.25 || now.life != e.life || now.marks != e.marks) e = now;
            e.at_time = in.now;
        }
        ++p.told, p.told_down += e.life != kPuppetUp;
    }
}

inline bool SamePerson(const Person& a, const Person& b) {
    if (a.state != 2 || b.state != 2 || a.area != b.area || a.name != b.name) return false;
    return None(a.spot) && None(b.spot) ? a.name != 0 : a.spot == b.spot;
}
inline int PuppetThere(const Puppets& p, const People& people, int mine) {
    const Person& here = people.mine[mine];
    int there = -1, found = 0, of_me = 0;
    for (int k = 0; k < kPeople; ++k) {
        if (SamePerson(here, people.his[k])) there = k, ++found;
        of_me += SamePerson(here, people.mine[k]);
    }
    return found == 1 && of_me == 1 && people.his[there].kind == here.kind && p.his[there].state == 2 && p.his[there].name == here.name ? there : -1;
}
inline void DecideOwners(Puppets& p, const People& people, const PuppetIn& in) {
    const LONG64 f = g_echo.freq;
    p.given = p.waited = p.busy_here = p.busy_there = p.not_agreed = 0;
    for (int i = 0; i < kPeople; ++i) {
        const Person& who = people.mine[i];
        Owned& o = p.owned[i];
        if (o.id != who.id || who.state != 2) o = {}, o.id = who.state == 2 ? who.id : 0;
        const int there = o.id && who.kind >> 8 && who.kind >> 8 != 5 ? PuppetThere(p, people, i) : -1;
        BYTE *const body = there >= 0 ? PuppetBody(who.id) : nullptr, *const low = body ? PuppetLow(body) : nullptr;
        if (!low) { o.given = false, o.wanted = 0, p.theirs[i] = 0; continue; }
        const Puppet& his = p.his[there];
        const bool here_awake = !(Rd<uint64_t>(body, 0x98) >> 9 & 1), there_awake = his.marks & kMarkAwake;
        double me = 0, him = 0;
        for (int k = 0; k < 3; ++k) {
            const double at = o.given ? his.at[k] : Rd<double>(body, 0xE8 + static_cast<size_t>(k) * 8);
            me += (at - in.me[k]) * (at - in.me[k]), him += (at - in.him[k]) * (at - in.him[k]);
        }
        me = sqrt(me), him = sqrt(him);
        const bool sleeps = here_awake != there_awake;
        bool give = false;
        if (sleeps) give = there_awake;
        else if (here_awake) give = o.given ? me > kOwnBack && him < me + kOwnNearer : me > kOwnClear && him < kOwnReach && him + kOwnNearer < me;
        if (give == o.given) { o.wanted = 0; }
        else {
            if (!o.wanted) o.wanted = in.now;
            const LONG64 waits = in.now - o.wanted, kept = o.changed ? in.now - o.changed : f * 1000;
            const uint32_t life = PuppetState(low);
            const uint32_t bits = Rd<uint32_t>(low, 0x68) & 0x14;
            if (bits) p.busy_bits = bits;
            const bool busy = !give && (his.marks & kMarkBusy || bits);
            double off2 = 0;
            for (int k = 0; k < 3; ++k) off2 += (his.at[k] - Rd<double>(body, 0xE8 + static_cast<size_t>(k) * 8)) * (his.at[k] - Rd<double>(body, 0xE8 + static_cast<size_t>(k) * 8));
            const bool agree = give || ((life == kPuppetUp) == (his.life == kPuppetUp) && off2 < kOwnSame * kOwnSame) || waits >= f * static_cast<LONG64>(kOwnWaits);
            const bool due = static_cast<double>(waits) >= kOwnWakes * static_cast<double>(f) && (sleeps || static_cast<double>(kept) >= kOwnKeeps * static_cast<double>(f));
            if (due && !busy && agree) {
                o.given = give, o.changed = in.now, o.wanted = 0, ++(give ? p.gave : p.took), p.gave_asleep += give && sleeps;
            } else if (due) {
                ++p.waited, p.busy_here += !give && bits, p.busy_there += !give && his.marks & kMarkBusy, p.not_agreed += !agree;
            }
        }
        p.theirs[i] = o.given ? who.id : 0, p.given += o.given;
    }
    p.given_most = p.given > p.given_most ? p.given : p.given_most;
}
inline void ReadOwners(Puppets& p, const People& people) {
    p.given = 0;
    for (int i = 0; i < kPeople; ++i) {
        const Person& who = people.mine[i];
        const int there = who.state == 2 ? PuppetThere(p, people, i) : -1;
        const bool mine = there >= 0 && p.his[there].marks & kMarkYours;
        p.theirs[i] = who.state == 2 && !mine ? who.id : 0, p.given += mine;
    }
    p.given_most = p.given > p.given_most ? p.given : p.given_most;
}
inline bool Unseen(const PuppetIn& in, const double* at) {
    if (!in.sees) return false;
    double look = 0, far2 = 0, both = 0;
    for (int k = 0; k < 2; ++k) look += (in.me[k] - in.cam[k]) * (in.me[k] - in.cam[k]), both += (in.me[k] - in.cam[k]) * (at[k] - in.cam[k]), far2 += (at[k] - in.cam[k]) * (at[k] - in.cam[k]);
    return look > 1 && look < 400 && both < 0 && far2 >= kPuppetUnseen * kPuppetUnseen;
}
inline void PlacePuppet(BYTE* body, BYTE* low, const float* at) {
    alignas(32) BYTE place[0x40];
    memcpy(place, body + 0xE8, sizeof(place));
    for (int k = 0; k < 3; ++k) { const double v = at[k]; memcpy(place + k * 8, &v, 8); }
    Call<void>(kPlacePerson, low, static_cast<const BYTE*>(place));
}
struct SleepAsk { volatile LONG64 id; volatile LONG attack; LONG64 at; };
inline SleepAsk g_sleep[8];
inline volatile LONG g_sleep_runs = 0;
inline void SleepHere(BYTE* part) {
    if (!g_sleep_runs) InterlockedExchange(&g_sleep_runs, 1);
    const BYTE* body = nullptr;
    for (SleepAsk& a : g_sleep) {
        const LONG64 id = a.id;
        if (!id || (!body && !(body = Rd<const BYTE*>(part, 0x48))) || Rd<LONG64>(body, 0x320) != id) continue;
        if (Rd<const BYTE*>(Rd<const BYTE*>(part, 0), 0x90) != g_echo.base + kHitPerson) continue;
        const LONG attack = a.attack;
        if (InterlockedCompareExchange64(&a.id, 0, id) == id) Call<void>(kHitPerson, part, static_cast<uint32_t>(attack), false, false);
    }
}
inline bool HitPuppet(BYTE* body, LONG64 now) {
    if (!g_sleep_runs) return false;
    BYTE* const part = PuppetPart(body, kTypeBanditDamage);
    if (!part || Rd<const BYTE*>(Rd<const BYTE*>(part, 0), 0x90) != g_echo.base + kHitPerson) return false;
    const BYTE* const known = Global(kWeaponSettings);
    if (!known) return false;
    const int n = Rd<int>(known, 0x20);
    BYTE* const* const rows = Rd<BYTE* const*>(known, 0x28);
    for (uint16_t attack : kSleepHits)
        for (int i = 0; rows && i < n && i < 4096; ++i)
            if (rows[i] && Rd<uint16_t>(rows[i], 0x20) == attack) {
                for (SleepAsk& a : g_sleep) {
                    if (a.id && now - a.at < g_echo.freq * 2) continue;
                    InterlockedExchange64(&a.id, 0), InterlockedExchange(&a.attack, attack), a.at = now;
                    return InterlockedExchange64(&a.id, Rd<LONG64>(body, 0x320)), true;
                }
                return false;
            }
    return false;
}

inline bool Leads(uint64_t id);
inline void FollowPuppets(Puppets& p, const People& people, const PuppetIn& in) {
    p.same = p.twice = p.alone = p.other_kind = p.asleep = p.bound = p.not_walking = p.apart = p.in_sight = p.too_far = p.only_here_down = 0, p.farthest = 0;
    static bool met[kPeople];
    memset(met, 0, sizeof(met));
    int room = 2;
    for (int i = 0; i < kPeople; ++i) {
        const Person& there = people.his[i];
        const Puppet& told = p.his[i];
        if (there.state != 2 || told.state != 2 || told.name != there.name) continue;
        int mine = -1, found = 0, of_them = 0;
        for (int k = 0; k < kPeople; ++k) {
            if (SamePerson(there, people.mine[k])) mine = k, ++found;
            of_them += SamePerson(there, people.his[k]);
        }
        if (!found) { ++p.alone; continue; }
        if (found > 1 || of_them > 1) { ++p.twice; continue; }
        const Person& here = people.mine[mine];
        if (!Theirs(in, mine, here.id)) continue;
        if (here.kind != there.kind || here.kind >> 8 == 5) { ++p.other_kind; continue; }
        ++p.same;
        Followed& f = p.follow[mine];
        if (f.id != here.id) f = {}, f.id = here.id;
        met[mine] = true;
        BYTE *const body = PuppetBody(here.id), *const low = body ? PuppetLow(body) : nullptr, *const mover = low ? PuppetPart(body, kTypeGroundMover) : nullptr;
        if (!low) { f = {}; continue; }
        const uint32_t life = PuppetState(low);
        double at[3], to[3], far2 = 0, me2 = 0;
        for (int k = 0; k < 3; ++k) at[k] = Rd<double>(body, 0xE8 + static_cast<size_t>(k) * 8), to[k] = told.at[k], far2 += (to[k] - at[k]) * (to[k] - at[k]), me2 += (to[k] - in.me[k]) * (to[k] - in.me[k]);
        const float apart = static_cast<float>(sqrt(far2));
        if (apart > p.farthest) p.farthest = apart;
        if (apart > p.farthest_ever) p.farthest_ever = apart;
        if (told.life == kPuppetUp || told.life == kPuppetTaken) f.down_since = f.hit_at = 0, f.hits = 0;
        if (f.hits > 0 && f.hits < 9 && life == kPuppetDown) f.hits = 9, ++p.fell;
        p.only_here_down += told.life == kPuppetUp && life != kPuppetUp;
        if (Rd<int>(low, 0x2D8) != 1 || told.life == kPuppetTaken) { f.apart_since = f.down_since = 0; continue; }
        const bool aside = Rd<uint64_t>(body, 0x98) >> 9 & 1;
        if (aside && here.kind >> 8 == kPorterType + 1) {
            ++p.asleep, f.down_since = 0;
            if (told.life != kPuppetUp || !(apart >= kPorterApart) || Rd<uint32_t>(low, 0x68) & 0x14) { f.apart_since = 0; continue; }
            if (!f.apart_since) f.apart_since = in.now;
            if (in.now - f.apart_since < g_echo.freq || !room) continue;
            --room, ++p.porters_moved, f.apart_since = 0;
            PlacePuppet(body, low, told.at);
            continue;
        }
        if (aside) { ++p.asleep, f.apart_since = f.down_since = 0; continue; }
        if (Rd<uint32_t>(low, 0x68) & 0x14) { ++p.bound, f.apart_since = f.down_since = 0; continue; }
        if (!mover || !mover[0x68]) { ++p.not_walking, f.apart_since = f.down_since = 0; continue; }
        if (told.life != kPuppetUp) {
            if (!f.down_since) f.down_since = in.now;
            if (in.now - f.down_since >= (Leads(here.id) ? g_echo.freq * 7 / 10 : g_echo.freq * 4) && f.hits < 3 && (!f.hit_at || in.now - f.hit_at >= g_echo.freq * 3)) {
                ++f.hits, f.hit_at = in.now;
                HitPuppet(body, in.now) ? ++p.hit : ++p.no_hit;
            } else if (f.hits == 3 && in.now - f.hit_at >= g_echo.freq * 3) {
                f.hits = 10, ++p.would_not_fall;
            }
        }
        if (!(apart >= kPuppetApart) || Leads(here.id)) { f.apart_since = 0; continue; }
        ++p.apart;
        if (!f.apart_since) f.apart_since = in.now;
        if (in.now - f.apart_since < g_echo.freq * 3) continue;
        double here2 = 0;
        for (int k = 0; k < 3; ++k) here2 += (at[k] - in.me[k]) * (at[k] - in.me[k]);
        const bool porter = here.kind >> 8 == kPorterType + 1, comes = porter && here2 > kPorterAway * kPorterAway;
        if ((!porter && !(apart <= kPuppetMost)) || !(me2 <= kPuppetReach * kPuppetReach)) { ++p.too_far; continue; }
        if (!comes && (!Unseen(in, at) || !Unseen(in, to))) { ++p.in_sight; continue; }
        if (f.placed && in.now - f.placed_at < g_echo.freq * (10ll << (f.placed < 5 ? f.placed - 1 : 4))) continue;
        if (!room) continue;
        --room, ++f.placed, ++p.placed, f.placed_at = in.now, f.apart_since = 0;
        PlacePuppet(body, low, told.at);
    }
    for (int k = 0; k < kPeople; ++k)
        if (!met[k] && p.follow[k].id) p.follow[k] = {};
    p.most_same = p.same > p.most_same ? p.same : p.most_same;
}
inline bool SameFell(const FellThere& m, const Person& who) { return m.heard && m.name == who.name && m.spot == who.spot && m.area == who.area && m.kind == who.kind; }
inline void RememberFallen(Puppets& p, const People& people, const PuppetIn& in) {
    for (int k = 0; k < kPeople; ++k) {
        const Person& there = people.his[k];
        const Puppet& told = p.his[k];
        if (there.state != 2 || told.state != 2 || told.name != there.name || !there.name || None(there.spot) || there.kind >> 8 == 5) continue;
        int mine = -1;
        for (int i = 0; i < kPeople; ++i)
            if (SamePerson(there, people.mine[i])) mine = i;
        if (mine >= 0 && !Theirs(in, mine, people.mine[mine].id)) continue;
        FellThere *m = nullptr, *free = nullptr;
        for (FellThere& x : p.fell_there) {
            if (SameFell(x, there)) { m = &x; break; }
            if (!x.heard && !free) free = &x;
        }
        if (told.life == kPuppetUp || told.life == kPuppetTaken) {
            if (m) *m = {};
            continue;
        }
        if (!m && (m = free) != nullptr) *m = {}, m->spot = there.spot, m->name = there.name, m->kind = there.kind, m->area = there.area;
        if (m) m->heard = in.now;
    }
    p.kept_fell = 0;
    for (FellThere& m : p.fell_there) {
        if (!m.heard) continue;
        if (static_cast<double>(in.now - m.heard) > kFellKept * static_cast<double>(g_echo.freq)) { m = {}; continue; }
        ++p.kept_fell;
        int mine = -1, found = 0;
        bool told = false;
        for (int i = 0; i < kPeople; ++i) {
            if (people.mine[i].state == 2 && SameFell(m, people.mine[i])) mine = i, ++found;
            told = told || (people.his[i].state == 2 && SameFell(m, people.his[i]));
        }
        if (found != 1 || told) continue;
        BYTE *const body = PuppetBody(people.mine[mine].id), *const low = body ? PuppetLow(body) : nullptr, *const mover = low ? PuppetPart(body, kTypeGroundMover) : nullptr;
        if (!low) continue;
        const uint32_t life = PuppetState(low);
        if (life != kPuppetUp) { p.fell_later += m.hits > 0, m = {}; continue; }
        if (Rd<uint64_t>(body, 0x98) >> 9 & 1 || Rd<uint32_t>(low, 0x68) & 0x14 || !mover || !mover[0x68] || Rd<int>(low, 0x2D8) != 1) continue;
        if (m.hits && in.now - m.hit_at < g_echo.freq * 3) continue;
        if (m.hits >= 3) { m = {}; continue; }
        ++m.hits, m.hit_at = in.now, HitPuppet(body, in.now);
    }
}
inline void PuppetsStep(Puppets& p, const People& people, const PuppetIn& in) {
    if (!in.world || !in.tells)
        for (Puppet& e : p.mine) e = {};
    if (!in.world || !in.follows)
        for (Followed& f : p.follow) f = {};
    if (!in.world || !in.theirs) memset(p.theirs, 0, sizeof(p.theirs)), memset(static_cast<void*>(p.owned), 0, sizeof(p.owned)), p.given = 0;
    if (!in.world || in.now - p.looked < g_echo.freq / 4) return;
    p.looked = in.now;
    if (in.theirs) in.decides ? DecideOwners(p, people, in) : ReadOwners(p, people);
    if (in.tells) TellPuppets(p, people, in);
    if (in.follows) FollowPuppets(p, people, in);
    if (in.theirs) RememberFallen(p, people, in);
}

inline bool GuestElsewhere(const SkyIn& line, double apart, bool was) {
    if (!line.guest || !line.open) return false;
    if (!(line.mine & kWordHere)) return was;
    if (!(line.his & kWordHere) || (line.his & kWordNoSteps)) return true;
    const uint32_t his = line.his & 0xFFFF, mine = line.mine & 0xFFFF;
    if (his != mine && his != kNoArea && mine != kNoArea) return true;
    return apart > (was ? kElsewhereNear : kElsewhereFar);
}
inline void PuppetsStep(bool world) {
    const SkyIn line = SkyInNow(world && g_echo.sam_model);
    InterlockedExchange(&g_guest_elsewhere, GuestElsewhere(line, g_pair.apart, g_guest_elsewhere != 0));
    if (!g_puppets.on || !g_two_pcs) return;
    PuppetIn in = {};
    in.world = line.world && g_echo.sam_entity && !(g_echo.s.bits0 & kLeaveBits) && g_leave.phase == LeavePhase::Idle && line.open, in.now = Clock();
    in.tells = true, in.follows = !g_guest_elsewhere, in.decides = !line.guest;
    if (!g_guest_elsewhere) in.theirs = g_puppets.theirs;
    if (in.world) memcpy(in.me, static_cast<const BYTE*>(g_echo.sam_entity) + 0xE8, 24), memcpy(in.him, g_body.spot, 24);
    Guarded(&g_puppets.dead, "people of both PCs kept together", [&] {
        if (in.world && in.follows) in.sees = MyCamera(in.cam);
        PuppetsStep(g_puppets, g_people, in);
    });
    if (g_puppets.dead) {
        for (Puppet& e : g_puppets.mine) e = {};
        memset(g_puppets.theirs, 0, sizeof(g_puppets.theirs));
    }
}
inline bool OtherOwns(uint64_t id) {
    if (!g_two_pcs || g_puppets.dead || !id) return false;
    for (uint64_t t : g_puppets.theirs)
        if (t == id) return true;
    return false;
}
inline void PreparePuppets() {
    static const struct { uint32_t at; BYTE n, bytes[16]; } known[] = {
        {kPlacePerson, 16, {0x48, 0x89, 0x5C, 0x24, 0x10, 0x57, 0x48, 0x83, 0xEC, 0x20, 0x48, 0x8B, 0xD9, 0x45, 0x33, 0xC9}},
        {0x1AF2E0F, 7, {0xC6, 0x83, 0x48, 0x01, 0x00, 0x00, 0x01}},
        {0x132740, 16, {0x48, 0x89, 0x5C, 0x24, 0x08, 0x48, 0x89, 0x74, 0x24, 0x10, 0x57, 0x48, 0x81, 0xEC, 0xC0, 0x00}},
        {kHitPerson, 16, {0x48, 0x89, 0x74, 0x24, 0x20, 0x55, 0x41, 0x54, 0x41, 0x55, 0x41, 0x56, 0x41, 0x57, 0x48, 0x8D}},
        {0x18B2A5A, 15, {0x4C, 0x8B, 0xC0, 0x41, 0x8B, 0xD5, 0x48, 0x8B, 0x01, 0x66, 0x3B, 0x70, 0x20, 0x74, 0x14}},
        {0x1AEB780, 10, {0x83, 0xB9, 0xD8, 0x02, 0x00, 0x00, 0x01, 0x0F, 0x94, 0xC0}},
        {0x1A4D05A, 7, {0x83, 0xB9, 0xD8, 0x02, 0x00, 0x00, 0x04}},
        {0x3873C0, 9, {0x8B, 0x41, 0x68, 0xC1, 0xE8, 0x02, 0x24, 0x01, 0xC3}},
        {0x435C80, 5, {0x0F, 0xB6, 0x41, 0x68, 0xC3}},
    };
    bool same = g_people.on;
    for (const auto& k : known) same = same && !memcmp(g_echo.base + k.at, k.bytes, k.n);
    g_puppets.on = same && Rd<const BYTE*>(g_echo.base + kBanditLowVtable, 0x1D0) == g_echo.base + kPlacePerson;
}
inline void LogPuppets() {
    const Puppets& p = g_puppets;
    if (!g_log_now) return;
    g_log_now("people kept together%s%s: %s decides for them%s | told %d, of them not up %d | the same on both %d (most %d), only there %d, twice %d, of another kind %d, refused %ld | farthest apart %.0f m (ever %.0f) | "
              "far apart %d: in my sight %d, too far %d; placed so far %d | hit so far %d, went down %d, would not %d, no such hit %d, down only here %d | left alone: put aside by the game %d, in a scene %d, not on foot %d | porters put where the other PC has them while the game rests them %d",
              p.on ? "" : " (OFF: the game's code differs)", p.dead ? " (OFF AFTER A FAULT)" : "", OwnsPeople() ? "this PC" : "the other PC", g_guest_elsewhere ? " (the host is elsewhere)" : "", p.told, p.told_down,
              p.same, p.most_same, p.alone, p.twice, p.other_kind, p.refused, p.farthest, p.farthest_ever, p.apart, p.in_sight, p.too_far, p.placed, p.hit, p.fell, p.would_not_fall, p.no_hit, p.only_here_down,
              p.asleep, p.bound, p.not_walking, p.porters_moved);
    if (g_two_pcs)
        g_log_now("people, one owner each: the guest owns %d now (most %d) | given to him %d times, %d of them asleep at the host; taken back %d; should change but cannot yet %d (busy here %d, there %d, not in the same place or state %d; bits of the last %X) | lay there when last heard of %d, laid down here later %d", p.given, p.given_most, p.gave, p.gave_asleep,
                  p.took, p.waited, p.busy_here, p.busy_there, p.not_agreed, p.busy_bits, p.kept_fell, p.fell_later);
}

}
