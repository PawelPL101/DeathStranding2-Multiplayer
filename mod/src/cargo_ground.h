#pragma once

namespace ds2coop {

constexpr int kGroundTable = 32, kHandTable = 33;
constexpr uint32_t kCargoAsk = 0x11C5C00;
constexpr uint32_t kCargoDefaults = 0xABD190;
constexpr uint32_t kCargoFind = 0x11D6D10;
constexpr uint32_t kCargoRemove = 0x11C6030;
constexpr uint32_t kCargoItem = 0xB6F010;
constexpr uint32_t kCargoBody = 0x11DCB00;
constexpr uint32_t kCargoOut = 0x1191DB0;
constexpr uint32_t kCargoPut = 0x1231FC0;
constexpr uint32_t kCargoArea = 0x122FE80;
constexpr uint32_t kAreaNow = 0x6A5B30;
constexpr uint32_t kAreaWorld = 0x623E338;
constexpr int kDrops = kParkDrops;
constexpr int kDropsGone = 256;
constexpr uint32_t kOwnWays[] = {0x5E576A19, 0x2A889790, 0x648BD970, 0x3B2EAD77, 0x7F544FFE, 0x6C04BC0A, 0x4111FB17, 0x3041BD9B};
constexpr BYTE kDropOfNobody = 0, kDropOfTeller = 1, kDropOfHearer = 2;

enum DropStage : BYTE { kNotMade, kAskedFor, kLies, kTaken, kLeftOut, kUsedUp };
struct Drop {
    BYTE state;
    DropStage stage;
    bool named, answered;
    int steps;
    uint64_t id;
    LONG64 at;
    LONG64 heard;
    double last[3];
    uint32_t moved, old;
    float worn[3];
    bool wears;
    bool lost;
    bool away;
    bool settled, near_me;
    double place[3];
    float turn[9];
    uint32_t number;
    uint32_t born;
    uint32_t change;
    uint32_t moves;
    uint32_t no;
    uint32_t hash;
    int variation;
    float wear[2], amount;
    uint16_t area;
    BYTE owner;
    BYTE held;
    int order;
    uint32_t uid;
    uint32_t box;
};
struct Hand {
    BYTE state;
    double place[3];
    float turn[9];
    uint32_t number, change;
    float wear[2], amount;
    uint16_t area;
    BYTE what;
    BYTE to;
    uint32_t box;
};
struct DropGone { uint64_t id; LONG64 at; int tries; };
struct DropUsed {
    uint64_t id;
    double place[3];
    float turn[9];
    uint16_t area;
    float worn[3];
    bool wears;
    LONG64 at;
};
struct GroundIn {
    bool world, on;
    bool line;
    LONG64 now;
    const double* sam;
    const double* his;
    bool decides;
    const char* his_name;
};
struct GroundHis {
    Drop row[kDrops] = {};
    Hand hand[kDrops] = {};
};
struct GroundSums {
    LONG told = 0, asked = 0, made = 0, refused = 0, dropped = 0, category = 0, removed = 0, by_itself = 0, unknown = 0, bodiless = 0, not_safe = 0, stuck = 0, worlds = 0, moved = 0, steps = 0, most_steps = 0;
    LONG claims = 0, yes = 0, no = 0, old = 0, laid = 0, orders = 0, faster = 0, lost = 0, silent = 0, no_park = 0, left_park = 0, not_out = 0, body = 0;
    LONG back = 0, back_here = 0, back_feet = 0, worn = 0;
    LONG used = 0, used_kept = 0, used_back = 0, far_laid = 0, far_out = 0, gave_way = 0;
    LONG pushed = 0, put_back = 0, uneven = 0, came_near = 0;
    LONG64 answer = 0, worst = 0;
    LONG answers = 0;
};
struct Ground {
    Drop mine[kDrops] = {};
    Hand hand[kDrops] = {};
    GroundHis his;
    DropGone gone[kDropsGone] = {};
    DropUsed used[kUseds] = {};
    LONG64 gap_at = 0;
    const BYTE* manager = nullptr;
    int64_t given = 0;
    LONG64 looked = 0;
    uint32_t changes = 0;
    bool on = false, gap = false;
    volatile LONG dead = 0, odd = 0;
    GroundSums sum;
    Lost lost;
    int no_room = 0, left_out = 0, now_mine = 0, now_here = 0, now_his = 0, now_hands = 0, most = 0;
};
inline Ground g_ground;

inline bool OwnWay(uint32_t hash) {
    for (uint32_t h : kOwnWays)
        if (h == hash) return true;
    return false;
}
inline bool GoodSpot(const double* place, const float* turn) {
    for (int i = 0; i < 3; ++i)
        if (!(fabs(place[i]) < 1e5)) return false;
    for (int i = 0; i < 9; i += 3) {
        const float n = turn[i] * turn[i] + turn[i + 1] * turn[i + 1] + turn[i + 2] * turn[i + 2];
        if (!(n > 0.98f && n < 1.02f)) return false;
    }
    return true;
}
inline bool GoodState(const float* wear, float amount) { return wear[0] >= 0 && wear[0] < 1e7f && wear[1] >= 0 && wear[1] < 1e7f && amount >= 0 && amount < 1e7f; }
inline bool GoodBox(uint32_t box);
inline BYTE* BoxAt(BYTE* m, uint32_t box, const double* place);
inline bool InBox(const BYTE* p, uint32_t box, const double* place);
inline bool PutInBox(BYTE* m, BYTE* p, uint32_t box, const double* place);
inline bool GoodDrop(const Drop& d) {
    return GoodBox(d.box) && GoodSpot(d.place, d.turn) && GoodState(d.wear, d.amount) && d.number && d.born && d.change && d.hash && d.hash != ~0u && !OwnWay(d.hash) && d.owner <= kDropOfHearer && (!d.held || d.held == 2) && (d.order == 0 || d.order == 1) && (d.hash != kBodyBag || d.variation);
}
inline bool GoodHand(const Hand& h) { return GoodSpot(h.place, h.turn) && GoodState(h.wear, h.amount) && h.number && h.change && h.what >= 1 && h.what <= 5 && (h.what == 5) == (h.box != 0) && GoodBox(h.box) && !h.to; }
inline void Discard(Ground& g, uint64_t id) {
    if (!id) return;
    for (DropGone& x : g.gone)
        if (!x.id) return void(x = {id, 0, 0});
    ++g.sum.stuck;
}
inline void DropEnds(Ground& g, Drop& d) { Discard(g, d.id), d = {}; }

constexpr Field kDropSent[] = {{offsetof(Drop, place), 116, false}};
constexpr Field kHandSent[] = {{offsetof(Hand, place), 88, false}};
static_assert(offsetof(Drop, box) + 4 - offsetof(Drop, place) == 116 && offsetof(Hand, box) + 4 - offsetof(Hand, place) == 88);
inline void SetCargoTablesAt(Tables* all, Drop* rows, Hand* hands, Ground* with) {
    if (!rows || !hands || all->tables < 19 || all->tables > kGroundTable) return;
    FillTables(all, kGroundTable);
    Table& t = all->table[kGroundTable];
    t.first = reinterpret_cast<BYTE*>(rows), t.stride = sizeof(Drop), t.slots = kDrops, t.field = kDropSent, t.fields = 1, t.with = with;
    t.live = [](const Table&, const BYTE* e, int, uint64_t* key) { return *key = static_cast<uint64_t>(As<Drop>(e).born) << 32 | As<Drop>(e).number, As<Drop>(e).state == 2; };
    t.begin = [](const Table& tb, BYTE* e) { DropEnds(*static_cast<Ground*>(tb.with), As<Drop>(e)), As<Drop>(e).state = 1; };
    t.good = [](const Table& tb, const BYTE* e) {
        const bool good = GoodDrop(As<Drop>(e));
        if (!good) InterlockedIncrement(&static_cast<Ground*>(tb.with)->odd);
        return good;
    };
    t.ready = [](const Table&, BYTE* e, uint64_t) { As<Drop>(e).state = 2; };
    t.end = [](const Table& tb, BYTE* e) { DropEnds(*static_cast<Ground*>(tb.with), As<Drop>(e)); };
    Table& h = all->table[kHandTable];
    h.first = reinterpret_cast<BYTE*>(hands), h.stride = sizeof(Hand), h.slots = kDrops, h.field = kHandSent, h.fields = 1, h.with = with;
    h.live = [](const Table&, const BYTE* e, int, uint64_t* key) { return *key = As<Hand>(e).number | 1ull << 63, As<Hand>(e).state == 2; };
    h.begin = [](const Table&, BYTE* e) { As<Hand>(e) = {}; };
    h.good = [](const Table& tb, const BYTE* e) {
        const bool good = GoodHand(As<Hand>(e));
        if (!good) InterlockedIncrement(&static_cast<Ground*>(tb.with)->odd);
        return good;
    };
    h.ready = [](const Table&, BYTE* e, uint64_t) { As<Hand>(e).state = 2; };
    h.end = [](const Table&, BYTE* e) { As<Hand>(e) = {}; };
    all->tables = kHandTable + 1;
}
inline void SetCargoTables(Tables* all, const TableSet& in) {
    Ground& g = g_ground;
    if (in.shells == g_shots.his) SetCargoTablesAt(all, g.his.row, g.his.hand, &g);
    else if (g_net.mine.shells && in.shells == g_net.mine.shells) SetCargoTablesAt(all, g.mine, g.hand, &g);
}

inline uint16_t CargoAreaNow() {
    const BYTE* const world = Global(kAreaWorld);
    return world ? Call<uint16_t>(kAreaNow, world) : uint16_t{0xFFFF};
}
inline BYTE* CargoPiece(BYTE* m, uint64_t id) { return Call<BYTE*>(kCargoFind, m, &id); }
inline bool StillInPlace(const BYTE* m, uint64_t id) {
    const BYTE* const p = PlaceAt(m, GatePlace(id));
    return p && Rd<uint64_t>(p, 0x18) == id;
}
inline void PutPieceAt(BYTE* p, const double* place, const float* turn) {
    alignas(32) BYTE to[0x40] = {};
    memcpy(to, place, 24), memcpy(to + 24, turn, 36);
    Call<void>(kCargoPut, p, static_cast<BYTE*>(to), uint8_t{1}, uint8_t{0});
}
inline bool TakePieceOut(BYTE* p) {
    if (BYTE* const slot = Rd<BYTE*>(p, 0x98)) Call<uint8_t>(kCargoOut, slot, p, uint8_t{1}, static_cast<void*>(nullptr));
    return !Rd<void*>(p, 0x98);
}
inline void PutState(BYTE* p, const float* wear, float amount) {
    const BYTE* const item = Rd<const BYTE*>(p, 0x38);
    if (!item) return;
    const auto least = [](float a, float b) { return a < b ? a : b; };
    const float now[3] = {least(wear[0], static_cast<float>(Rd<uint32_t>(item, 0x68))), least(wear[1], static_cast<float>(Rd<uint32_t>(item, 0x64))), least(amount, Rd<float>(p, 0x8C))};
    auto* const lock = reinterpret_cast<SRWLOCK*>(p + 0x128);
    AcquireSRWLockExclusive(lock);
    memcpy(p + 0x84, now, 12);
    ReleaseSRWLockExclusive(lock);
}

inline bool MayBeTold(const BYTE* p) {
    const BYTE* const item = Rd<const BYTE*>(p, 0x38);
    if (!item || item[0x48] == 3 || (item[0x49] == 6 && !IsBag(p)) || item[0x49] == 18   || item[0x49] == 8   || item[0x7C] || OwnWay(Rd<uint32_t>(item, 0x44)) || p[0x82] == 0x16) return false;
    if ((Rd<uint32_t>(p, 0xE8) & 0x1020) == 0x1020) return false;
    return !(Rd<uint32_t>(p, 0xEC) & 0x40000);
}
inline void ReadDrop(Drop& d, const BYTE* p) {
    const BYTE* const item = Rd<const BYTE*>(p, 0x38);
    memcpy(d.place, p + 0x40, 24), memcpy(d.turn, p + 0x58, 36);
    d.hash = Rd<uint32_t>(item, 0x44), d.area = Rd<uint16_t>(p, 0x80);
    memcpy(d.wear, p + 0x84, 8), memcpy(&d.amount, p + 0x8C, 4);
    if (d.hash != kBodyBag) d.variation = Rd<int>(p, 0x90);
    else if (const uint32_t man = ManInBag(p)) d.variation = static_cast<int>(man);
}
inline uint32_t NextChange(Ground& g) { return ++g.changes ? g.changes : ++g.changes; }
inline bool Rests(Drop& d, const BYTE* p, LONG64 now) {
    double at[3];
    memcpy(at, p + 0x40, 24);
    if (Far2(at, d.last) > 0.05 * 0.05) memcpy(d.last, at, 24), d.at = now;
    return now - d.at >= g_echo.freq * 2 / 5;
}
inline double NearBoth(const double* at, const GroundIn& in);
inline Drop* FarthestGives(Ground& g, const double* at, const GroundIn& in) {
    if (!in.his) return nullptr;
    Drop* last = nullptr;
    double far2 = 100.0 * 100;
    for (int i = 0; i < kDrops; ++i) {
        Drop& x = g.mine[i];
        if (x.held || x.away || (g.his.hand[i].state == 2 && g.his.hand[i].number == x.number)) continue;
        if (const double d2 = NearBoth(x.last, in); d2 > far2) last = &x, far2 = d2;
    }
    if (!last || sqrt(far2) < sqrt(NearBoth(at, in)) + 50) return nullptr;
    return ++g.sum.gave_way, last;
}
inline void FindDrops(Ground& g, Ledger& l, BYTE* m, const GroundIn& in) {
    if (in.now - g.looked < g_echo.freq / 10) return;
    g.looked = in.now, g.no_room = g.left_out = 0;
    for (int i = 0; i < l.knowns; ++i) {
        const LedgerEntry& e = l.entry[l.known[i]];
        const bool bag = e.hash == kBodyBag;
        if (!e.id || (!e.put_down && !bag) || e.kind != kOnGround || e.stand_in || e.used || !e.name.number || (GateHolds(e.id) && !bag)) continue;
        Drop* free = nullptr;
        bool known = false;
        for (Drop& x : g.mine) {
            if (x.state && x.id == e.id) { known = true; break; }
            if (!x.state && !free) free = &x;
        }
        if (known) continue;
        const BYTE* const p = CargoPiece(m, e.id);
        if (!p || Rd<void*>(p, 0x98)) continue;
        if (!MayBeTold(p)) { ++g.left_out; continue; }
        for (Drop& x : g.mine)
            if (!free && x.lost && !x.held) free = &x;
        if (!free) free = FarthestGives(g, e.at, in);
        if (!free) { ++g.no_room; continue; }
        Drop& d = *free;
        d = {}, d.id = e.id, d.number = e.name.number, d.state = 1, d.at = in.now, d.order = e.order;
        d.owner = e.owner == kCargoMine ? kDropOfTeller : e.owner ? kDropOfHearer : kDropOfNobody;
        memcpy(d.last, p + 0x40, 24);
    }
}

inline bool WaitsToBeMade(BYTE* m, uint64_t id) {
    auto* const lock = reinterpret_cast<SRWLOCK*>(m + kCargoLock);
    bool waits = false;
    AcquireSRWLockShared(lock);
    __try {
        const BYTE* const all = Rd<const BYTE*>(m, 0x12170);
        for (int i = 0, n = Rd<int>(m, 0x12168); all && i < n && !waits; ++i) waits = Rd<uint64_t>(all, static_cast<size_t>(i) * 0xF0 + 0xE8) == id;
    } __finally {
        ReleaseSRWLockShared(lock);
    }
    return waits;
}
inline uint64_t AskForPiece(BYTE* m, const Drop& d, const char* his_name, uint64_t man) {
    alignas(32) BYTE want[0x100] = {};
    uint64_t id = ~0ull;
    Call<BYTE*>(kCargoDefaults, static_cast<BYTE*>(want));
    memcpy(want + 0x10, &d.hash, 4), memcpy(want + 0x18, d.place, 24), memcpy(want + 0x30, d.turn, 36), memcpy(want + 0x58, &d.area, 2);
    want[0x69] = 0;
    if (d.hash == kBodyBag) want[0x69] = 0xA, memcpy(want + 0x98, &man, 8);
    else memcpy(want + 0x14, &d.variation, 4);
    memcpy(want + 0xB4, &d.wear[0], 4), memcpy(want + 0xBC, &d.wear[1], 4), memcpy(want + 0xC4, &d.amount, 4);
    if (d.owner == kDropOfTeller) OwnerIntoAsk(want, his_name);
    Call<BYTE*>(kCargoAsk, m, &id, static_cast<BYTE*>(want));
    Call<void>(kAccountDrop, static_cast<BYTE*>(want + 0xE0));
    return id;
}
inline bool LostMayStand(Ground& g, Drop& d, const GroundIn& in);
inline void MakeStandIn(Ground& g, BYTE* m, Drop& d, const GroundIn& in, uint16_t area, int* room) {
    if (!d.heard) d.heard = in.now;
    if (in.now < d.at || d.held || d.area != area || !*room) return;
    if (d.owner == kDropOfTeller && !in.his_name && in.now - d.heard < kOwnerWait * g_echo.freq) return;
    uint64_t man = 0;
    if (d.hash == kBodyBag && !BagMayBeMade(static_cast<uint32_t>(d.variation), &man)) return void(d.at = in.now + g_echo.freq / 4);
    if (!LostMayStand(g, d, in)) return;
    if (d.box && !BoxAt(m, d.box, d.place)) return void(d.at = in.now + g_echo.freq);
    --*room;
    BYTE* const item = Call<BYTE*>(kCargoItem, nullptr, d.hash);
    if (!item) return void((++g.sum.unknown, d.stage = kLeftOut));
    if (!Call<BYTE*>(kCargoBody, m, item)) return void((++g.sum.bodiless, d.at = in.now + 5 * g_echo.freq));
    d.at = in.now + g_echo.freq;
    if (!CargoGateReady()) return void(++g.sum.not_safe);
    const uint64_t id = AskForPiece(m, d, in.his_name, man);
    ++g.sum.asked;
    if (!id || id == ~0ull) return void(++g.sum.refused);
    if (!CargoGateToo(id, d.hash)) return void((++g.sum.not_safe, Discard(g, id)));
    d.id = id, d.stage = kAskedFor, d.steps = 0, d.named = d.settled = d.near_me = false, d.moved = d.moves;
}
inline void AwaitStandIn(Ground& g, BYTE* m, Drop& d, const GroundIn& in) {
    ++d.steps;
    if (WaitsToBeMade(m, d.id)) return;
    if (BYTE* const p = CargoPiece(m, d.id)) {
        if (d.box && !PutInBox(m, p, d.box, d.place)) return void((Discard(g, d.id), d.id = 0, d.stage = kNotMade, d.at = in.now + 10 * g_echo.freq));
        d.stage = kLies, ++g.sum.made, g.sum.steps += d.steps, g.sum.most_steps = d.steps > g.sum.most_steps ? d.steps : g.sum.most_steps;
        if (p[0x82] && d.hash != kBodyBag && ++g.sum.category <= 8) Event("cargo ground: a stand-in (item %08X) came out in category %d", d.hash, p[0x82]);
        return;
    }
    if (StillInPlace(m, d.id)) return;
    CargoGateForget(d.id), d.id = 0, d.stage = kNotMade, d.at = in.now + 5 * g_echo.freq, ++g.sum.dropped;
}
inline void RemoveStandIns(Ground& g, BYTE* m, const GroundIn& in) {
    for (DropGone& x : g.gone) {
        if (!x.id || (!x.tries && WaitsToBeMade(m, x.id))) continue;
        if (BYTE* const p = CargoPiece(m, x.id)) {
            if (x.tries && in.now < x.at) continue;
            if (++x.tries == 13) ++g.sum.stuck;
            x.at = in.now + 5 * g_echo.freq;
            Call<void>(kCargoRemove, m, p);
        } else if (!StillInPlace(m, x.id)) {
            CargoGateForget(x.id), x = {}, ++g.sum.removed;
        }
    }
}

}
