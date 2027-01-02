#pragma once

namespace ds2more {

struct Called { const void* body; uint64_t id, name[2]; ULONGLONG at; };
inline Called g_called[64] = {};
inline SRWLOCK g_called_lock = SRWLOCK_INIT;
inline int g_called_next = 0;
inline void NameCalled(const void* body, const uint64_t* name) {
    AcquireSRWLockExclusive(&g_called_lock);
    for (Called& c : g_called)
        if (c.body == body) c = {};
    g_called[g_called_next++ & 63] = {body, 0, {name[0], name[1]}, GetTickCount64()};
    ReleaseSRWLockExclusive(&g_called_lock);
}
inline bool CalledName(const void* body, uint64_t id, uint64_t* name) {
    bool found = false;
    AcquireSRWLockExclusive(&g_called_lock);
    for (Called& c : g_called) {
        if (!id || c.body != body || (c.id ? c.id != id : GetTickCount64() - c.at > 60000)) continue;
        c.id = id, name[0] = c.name[0], name[1] = c.name[1], found = true;
    }
    ReleaseSRWLockExclusive(&g_called_lock);
    return found;
}

}

namespace ds2coop {

constexpr uint32_t kNpcManager = 0x623EC28;
constexpr uint32_t kEntityOfId = 0x1783C0;
constexpr uint32_t kTypeNpcLow = 0x443F3E0;
constexpr uint32_t kBanditLowVtable = 0x3363AC8;
constexpr uint32_t kSneakType = 8;
constexpr uint32_t kNeilLow = 0x33719F8;
struct SneakKind { uint32_t vtable, stands; };
constexpr SneakKind kSneakKinds[] = {{0x334E188, 0x380}, {0x3364068, 0x380}, {0x334EB60, 0x380}, {0x3359930, 0x380}, {0x335FD08, 0x180}, {0x3364F10, 0}, {kNeilLow, 0}};
inline const SneakKind* SneakOf(const BYTE* low) {
    const BYTE* const vtable = low ? Rd<const BYTE*>(low, 0) : nullptr;
    for (const SneakKind& k : kSneakKinds)
        if (vtable == g_echo.base + k.vtable) return &k;
    return nullptr;
}
constexpr int kPeople = 128, kNpcPlaces = 525;
constexpr uint32_t kPorterType = 3;
constexpr double kPeopleNear = 300, kPeopleGone = 340;

struct Person {
    uint64_t id;
    BYTE state;
    bool here;
    bool listed;
    Id spot;
    uint32_t name;
    uint32_t kind;
    uint32_t area;
    float at[3];
};
struct PeopleMatch {
    int both = 0, by_name = 0, by_spot = 0, only_his = 0, only_mine = 0, twice = 0, other_kind = 0;
    float farthest = 0;
};
struct People {
    Person mine[kPeople] = {}, his[kPeople] = {};
    LONG64 looked = 0;
    volatile LONG dead = 0, refused = 0;
    bool on = false;
    int now = 0, far_off = 0, no_body = 0, no_part = 0, no_room = 0, told = 0, no_name = 0, no_spot = 0, porters = 0, bandits = 0, others = 0, most = 0, logged = 0;
    PeopleMatch match, best;
};
inline People g_people;

struct PeopleIn {
    bool world, tells, plays, decides;
    uint32_t area;
    LONG64 now;
    double me[3], him[3];
    bool knows_him;
    double told_at[3];
};

inline double PersonFar2(const float* at, const double* from) {
    double d = 0;
    for (int i = 0; i < 3; ++i) d += (at[i] - from[i]) * (at[i] - from[i]);
    return d;
}
inline Id SpotId(const BYTE* spot) {
    Id id = {};
    __try {
        if (spot) id = Rd<Id>(spot, 0x10);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        id = {};
    }
    return id;
}
inline bool GoodPerson(const Person& p) {
    for (float v : p.at)
        if (!(fabsf(v) < 1e5f)) return false;
    return p.kind && (p.kind & 0xFF) < 0x40 && ((p.kind >> 8) <= 6 || p.kind >> 8 == kSneakType);
}

constexpr Field kPersonSent[] = {{offsetof(Person, spot), sizeof(Person) - offsetof(Person, spot), false}};
inline const Person* PersonOfId(const Person* list, uint64_t id) {
    for (int i = 0; i < kPeople; ++i)
        if (list[i].state == 2 && list[i].id == id) return &list[i];
    return nullptr;
}
enum class CalledSo { Nobody, One, Twice, OtherSpot, OtherKind };
inline const Person* PersonCalled(const Person* list, uint32_t name, const Id& spot, uint32_t kind, uint32_t area, CalledSo* how) {
    const Person* found = nullptr;
    int same = 0, elsewhere = 0;
    for (int i = 0; name && !None(spot) && i < kPeople; ++i) {
        const Person& p = list[i];
        if (p.state != 2 || p.name != name || p.area != area) continue;
        if (p.spot == spot) found = &p, ++same;
        else ++elsewhere;
    }
    *how = same > 1 ? CalledSo::Twice : same ? (found->kind == kind ? CalledSo::One : CalledSo::OtherKind) : elsewhere ? CalledSo::OtherSpot : CalledSo::Nobody;
    return *how == CalledSo::One ? found : nullptr;
}

inline void SetPeopleTableAt(Tables* all, Person* people, People* with) {
    if (!people || all->tables != 17) return;
    Table& t = all->table[17];
    all->tables = 18;
    t.first = reinterpret_cast<BYTE*>(people), t.stride = sizeof(Person), t.slots = kPeople, t.field = kPersonSent, t.fields = 1, t.with = with;
    t.live = [](const Table&, const BYTE* e, int, uint64_t* key) { return *key = As<Person>(e).id | 1ull << 63, As<Person>(e).state == 2; };
    t.begin = [](const Table&, BYTE* e) { As<Person>(e).state = 1, As<Person>(e).id = 0; };
    t.good = [](const Table& tb, const BYTE* e) {
        const bool good = GoodPerson(As<Person>(e));
        if (!good && tb.with) InterlockedIncrement(&static_cast<People*>(tb.with)->refused);
        return good;
    };
    t.ready = [](const Table&, BYTE* e, uint64_t) { As<Person>(e).state = 2; };
    t.end = [](const Table&, BYTE* e) { As<Person>(e) = {}; };
}
inline void SetPeopleTable(Tables* all, const TableSet& in) {
    SetPeopleTableAt(all, in.shells == g_shots.his ? g_people.his : g_net.mine.shells && in.shells == g_net.mine.shells ? g_people.mine : nullptr, &g_people);
}

struct PorterNote {
    uint64_t id;
    bool porter;
};
inline PorterNote g_porter_note[kNpcPlaces];
inline bool PorterAt(int place, uint64_t id, BYTE* body) {
    PorterNote& n = g_porter_note[place];
    if (n.id == id) return n.porter;
    const BYTE* const low = static_cast<const BYTE*>(Call<void*>(kFindComponent, static_cast<void*>(body + 0xA0), static_cast<const void*>(g_echo.base + kTypeNpcLow)));
    if (!low) return false;
    const bool bandit = Rd<const BYTE*>(low, 0) == g_echo.base + kBanditLowVtable;
    const BYTE* const set = bandit ? Rd<const BYTE*>(low, 0x4E8) : nullptr;
    if (bandit && !set) return false;
    n = {id, set && Rd<uint32_t>(set, 0x40) == kPorterType};
    return n.porter;
}
inline void NameOfPerson(const BYTE* low, const BYTE* body, uint32_t* name, Id* spot) {
    *name = Rd<uint32_t>(low, 0x5C), *spot = SpotId(Rd<const BYTE*>(low, 0x60));
    if (!None(*spot)) return;
    uint64_t called[2];
    const uint64_t sort = Rd<uint64_t>(body, 0x320) >> 56;
    memcpy(called, body + (sort == 35 || sort == 36 ? 0x10 : 0x288), 16);
    if (!ds2more::CalledName(body, Rd<uint64_t>(body, 0x320), called) && !(called[0] | called[1])) return;
    memcpy(spot, called, 16);
    const uint64_t mixed = (called[0] ^ called[1]) * 0x9E3779B97F4A7C15ull;
    *name = static_cast<uint32_t>(mixed >> 32) | 1;
}
inline bool HasThere(const People& p, uint32_t name, const Id& spot, uint16_t area) {
    if (!name) return false;
    for (const Person& h : p.his)
        if (h.state == 2 && h.name == name && h.spot == spot && h.area == area) return true;
    return false;
}
inline bool AskedFor(const People& p, const Person* e, const BYTE* body, const PeopleIn& in) {
    if (!in.decides) return false;
    if (e) return HasThere(p, e->name, e->spot, static_cast<uint16_t>(in.area));
    const BYTE* const low = static_cast<const BYTE*>(Call<void*>(kFindComponent, static_cast<void*>(const_cast<BYTE*>(body) + 0xA0), static_cast<const void*>(g_echo.base + kTypeNpcLow)));
    if (!low) return false;
    uint32_t name;
    Id spot;
    NameOfPerson(low, body, &name, &spot);
    return HasThere(p, name, spot, static_cast<uint16_t>(in.area));
}
inline void LookAtPeople(People& p, const BYTE* m, const PeopleIn& in) {
    p.now = p.far_off = p.no_body = p.no_part = p.no_room = p.no_name = p.no_spot = p.porters = p.bandits = p.others = 0;
    for (Person& e : p.mine) e.here = false;
    const int words = Rd<int>(m, 0x358), places = Rd<int>(m, 0x1418);
    for (int i = 0; i < places && i < kNpcPlaces && i / 64 < words; ++i) {
        if (!(Rd<uint64_t>(m, 0x360 + static_cast<size_t>(i / 64) * 8) >> (i % 64) & 1)) continue;
        const uint64_t id = Rd<uint64_t>(m, 0x3B0 + static_cast<size_t>(i) * 8);
        BYTE* const body = static_cast<int64_t>(id) > 0 ? Call<BYTE*>(kEntityOfId, nullptr, &id) : nullptr;
        if (!body || (Rd<uint64_t>(body, 0x98) >> 29 & 1)) { ++p.no_body; continue; }
        ++p.now;
        const float at[3] = {static_cast<float>(Rd<double>(body, 0xE8)), static_cast<float>(Rd<double>(body, 0xF0)), static_cast<float>(Rd<double>(body, 0xF8))};
        Person *e = nullptr, *free = nullptr;
        for (Person& x : p.mine) {
            if (x.id == id) { e = &x; break; }
            if (!x.id && !free) free = &x;
        }
        const double far_edge = e ? kPeopleGone : kPeopleNear;
        const bool near_one = PersonFar2(at, in.me) < far_edge * far_edge || (in.knows_him && PersonFar2(at, in.told_at) < far_edge * far_edge);
        if (!near_one && !PorterAt(i, id, body) && !AskedFor(p, e, body, in)) { ++p.far_off; continue; }
        if (!e) {
            BYTE* const low = static_cast<BYTE*>(Call<void*>(kFindComponent, static_cast<void*>(body + 0xA0), static_cast<const void*>(g_echo.base + kTypeNpcLow)));
            if (!low) { ++p.no_part; continue; }
            if (!free) { ++p.no_room; continue; }
            uint32_t kind = static_cast<uint32_t>(id >> 56);
            if (Rd<const BYTE*>(low, 0) == g_echo.base + kBanditLowVtable)
                if (const BYTE* const set = Rd<const BYTE*>(low, 0x4E8)) kind |= (Rd<uint32_t>(set, 0x40) + 1 & 0xFF) << 8;
            if (SneakOf(low)) kind |= kSneakType << 8;
            *(e = free) = {}, e->id = id, e->kind = kind, e->state = 2;
            NameOfPerson(low, body, &e->name, &e->spot);
            ++p.told;
        }
        e->here = true, e->area = in.area;
        for (int k = 0; k < 3; ++k) e->at[k] = floorf(at[k] * 2 + 0.5f) / 2;
        if (!GoodPerson(*e)) { *e = {}; continue; }
        p.no_name += !e->name, p.no_spot += None(e->spot);
        const uint32_t type = e->kind >> 8;
        ++(type == 4 ? p.porters : type ? p.bandits : p.others);
    }
    int near_me = 0;
    for (Person& e : p.mine) {
        if (e.id && !e.here) e = {};
        near_me += e.state == 2;
    }
    p.most = near_me > p.most ? near_me : p.most;
}
inline void MatchPeople(People& p, const PeopleIn& in) {
    PeopleMatch r;
    const double edge = (kPeopleNear - 20) * (kPeopleNear - 20);
    const auto near_both = [&](const Person& e) { return e.state == 2 && PersonFar2(e.at, in.me) < edge && PersonFar2(e.at, in.him) < edge; };
    for (const Person& h : p.his) {
        if (!near_both(h)) continue;
        const Person* found = nullptr;
        int names = 0, spots = 0;
        for (const Person& m : p.mine) {
            if (m.state != 2 || m.area != h.area) continue;
            const bool name = h.name && m.name == h.name, spot = !None(h.spot) && m.spot == h.spot;
            names += name, spots += spot;
            if (spot || (name && !found)) found = &m;
        }
        r.by_name += names == 1, r.by_spot += spots == 1, r.twice += names > 1 || spots > 1;
        if (!found) { ++r.only_his; continue; }
        ++r.both, r.other_kind += found->kind != h.kind;
        const double at[3] = {found->at[0], found->at[1], found->at[2]};
        const float apart = static_cast<float>(sqrt(PersonFar2(h.at, at)));
        r.farthest = apart > r.farthest ? apart : r.farthest;
    }
    for (const Person& m : p.mine) {
        if (!near_both(m)) continue;
        bool found = false;
        for (const Person& h : p.his) found = found || (h.state == 2 && h.area == m.area && ((m.name && h.name == m.name) || (!None(m.spot) && h.spot == m.spot)));
        r.only_mine += !found;
    }
    p.match = r;
    if (r.both + r.only_his + r.only_mine > p.best.both + p.best.only_his + p.best.only_mine) p.best = r;
}
inline void PeopleStep(People& p, const PeopleIn& in) {
    const BYTE* const m = Global(kNpcManager);
    if (!in.world || !m || !in.tells) {
        for (Person& e : p.mine) e = {};
        p.match = {};
        return;
    }
    if (in.now - p.looked < g_echo.freq / 2) return;
    p.looked = in.now;
    LookAtPeople(p, m, in);
    in.plays ? MatchPeople(p, in) : (void)(p.match = {});
}
inline void PeopleStep(bool world) {
    if (!g_people.on) return;
    const SkyIn line = SkyInNow(world && g_echo.sam_model);
    const BYTE* const co = Global(kAreaCoordinator);
    PeopleIn in = {};
    in.world = line.world && g_echo.sam_entity && !(g_echo.s.bits0 & kLeaveBits) && co && Rd<BYTE>(co, 0xA8), in.now = Clock();
    in.decides = g_two_pcs && !line.guest, in.tells = g_two_pcs || g_apart, in.plays = (g_two_pcs ? line.open : g_apart) && g_body.entity && !g_body.leaving;
    if (in.world) in.area = Rd<uint16_t>(co, 0x50), memcpy(in.me, static_cast<const BYTE*>(g_echo.sam_entity) + 0xE8, 24), memcpy(in.him, g_body.spot, 24);
    const LONG64 heard = g_echo.ring_count;
    if (in.world && g_two_pcs && line.open && heard > 0 && line.his & kWordHere && (line.his & 0xFFFF) == (line.mine & 0xFFFF)) in.knows_him = true, memcpy(in.told_at, g_echo.ring[(heard - 1) % kRing].transform, 24);
    Guarded(&g_people.dead, "people near him and me", [&] { PeopleStep(g_people, in); });
}
inline void PreparePeople() {
    static const struct { uint32_t at; BYTE n, bytes[16]; } known[] = {
        {0x1783C0, 14, {0x4C, 0x8B, 0x0D, 0xE9, 0x5A, 0x0C, 0x06, 0x4C, 0x8B, 0x02, 0x49, 0x8B, 0xC8, 0x48}},
        {0x178406, 8, {0x4A, 0x8B, 0x84, 0x0A, 0xC0, 0x21, 0x00, 0x00}},
        {0x178419, 7, {0x4C, 0x39, 0x81, 0x20, 0x03, 0x00, 0x00}},
        {0x18A458F, 14, {0x4C, 0x8B, 0xBB, 0x50, 0x03, 0x00, 0x00, 0x4C, 0x8D, 0xB3, 0x58, 0x03, 0x00, 0x00}},
        {0x18A45AC, 7, {0x41, 0x8B, 0xBE, 0xC0, 0x10, 0x00, 0x00}},
        {0x18A45F4, 5, {0x49, 0x09, 0x54, 0xCE, 0x08}},
        {0x18A4600, 5, {0x49, 0x89, 0x44, 0xCE, 0x58}},
        {0x192D142, 4, {0x44, 0x89, 0x47, 0x5C}},
        {0x192D14F, 4, {0x48, 0x89, 0x47, 0x60}},
        {0x1615C2, 6, {0x8B, 0x81, 0xB0, 0x00, 0x00, 0x00}},
        {0x1B0FC65, 7, {0x48, 0x8B, 0x83, 0xE8, 0x04, 0x00, 0x00}},
        {0x1B0FC71, 4, {0x83, 0x78, 0x40, 0x03}},
    };
    bool same = true;
    for (const auto& k : known) same = same && !memcmp(g_echo.base + k.at, k.bytes, k.n);
    g_people.on = same;
}
inline void LogPeople() {
    People& p = g_people;
    if (!g_log_now) return;
    const auto near_now = [](const Person* list) {
        int n = 0;
        for (int i = 0; i < kPeople; ++i) n += list[i].state == 2;
        return n;
    };
    const PeopleMatch &r = p.match, &b = p.best;
    g_log_now("people%s%s: in the world %d, near me %d (most %d): bandits and MULEs %d, porters %d, others %d; spot without a name %d, without an id %d | told %d, his list %d, refused %d | "
              "too far %d, no body %d, no such part %d, no room %d",
              p.on ? "" : " (OFF: the game's code differs)", p.dead ? " (OFF AFTER A FAULT)" : "", p.now, near_now(p.mine), p.most, p.bandits, p.porters, p.others, p.no_name, p.no_spot, p.told,
              near_now(p.his), p.refused, p.far_off, p.no_body, p.no_part, p.no_room);
    g_log_now("people near both of us: the same on both %d (by name %d, by spot %d), only he has %d, only I have %d, a name or spot twice %d, of another kind %d, farthest apart %.1f m | "
              "when most were near both: same %d (by name %d, by spot %d), only he %d, only I %d, twice %d, other kind %d, farthest apart %.1f m",
              r.both, r.by_name, r.by_spot, r.only_his, r.only_mine, r.twice, r.other_kind, r.farthest, b.both, b.by_name, b.by_spot, b.only_his, b.only_mine, b.twice, b.other_kind, b.farthest);
    for (Person& e : p.mine) {
        if (e.state != 2 || e.listed || p.logged >= 200) continue;
        e.listed = true, ++p.logged;
        g_log_now("people: name %08X spot %08X kind %X type %d area %u at %.0f %.0f %.0f", e.name, Short(e.spot), e.kind & 0xFF, static_cast<int>(e.kind >> 8) - 1, e.area, e.at[0], e.at[1], e.at[2]);
    }
}

}
