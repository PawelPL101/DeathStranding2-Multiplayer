#pragma once

namespace ds2coop {

constexpr int kRideTable = 38, kRideRows = 16, kRideKind = 4;
static_assert(kRideKind == kHisRideKind);
constexpr uint32_t kRideManager = 0x623FA20;
constexpr uint32_t kRideSettings = 0xA1D5CE8;
constexpr uint32_t kRideMake = 0x1F25CB0;
constexpr uint32_t kRideRecord = 0x1F68B80;
constexpr uint32_t kRideSaved = 0x1F68540;
constexpr uint32_t kRideBoard = 0x1F6BDE0;
constexpr uint32_t kBoardCargo = 0x11C6E90;
constexpr uint32_t kRideMove = 0x1F6C540;
constexpr uint32_t kRideQuat = 0xD1980;
constexpr int kRidesFull = 100, kTrucksMost = 62, kBikesMost = 14, kBoardsMost = 14;
constexpr int kRideTries = 3, kRidePutBacks = 3;
constexpr double kRideLeadNear = 120;
constexpr double kRideAstray = 0.5, kRideSameSpot = 0.3, kBoardSameSpot = 0.05;
constexpr double kBoardRests = 2;
constexpr double kRideTellNear = 250, kRideTellFar = 400;
constexpr int kTruckRide = 1, kBikeRide = 2, kBoardRide = 3;
inline double SameSpot(int type) { return type == kBoardRide ? kBoardSameSpot : kRideSameSpot; }
inline bool RideWeKnow(int type) { return type >= kTruckRide && type <= kBoardRide; }
inline bool BoardPulled(const BYTE* v) { return Rd<int>(v, 0x490) == kBoardRide && Rd<const BYTE*>(v, 0x80); }
enum RideHow { kRideAway, kRideParked, kRideDriven };

struct RideRow {
    int number;
    int serial;
    int how, piece;
    int type, parts;
    uint32_t colour, colour2, look, area;
    float size[4];
    float life, whole, battery, wear[5];
    double place[3];
    float turn[9];
    int of;
    int wreck;
    float low;
    Id paint;
    char whose[kNameRoom];
};
static_assert(sizeof(RideRow) == 176 + kNameRoom && offsetof(RideRow, place) == 88 && offsetof(RideRow, paint) == 160, "sent as it lies here");
constexpr Field kRideFieldsSent[] = {{0, static_cast<int>(sizeof(RideRow)), false}};

struct RideWear {
    float to[5];
    int wreck, stage;
};
struct RideMine {
    RideRow row;
    BYTE* v;
    WeakPtr weak;
    LONG64 left, still, looked, used;
    double was[3];
    int lent;
    LONG64 wanted, gone;
    bool led;
    bool kept;
    bool both;
    BYTE seen[0x40];
    RideWear wear;
};
struct RidesMine {
    RideMine ride[kRideRows] = {};
    int numbers = 0;
    BYTE* last = nullptr;
    LONG64 scanned = 0;
    int near_ones = 0, lent = 0, back = 0, back_seen = 0, kept = 0;
    int told = 0, special = 0, pushed_out = 0, moved = 0, rolled = 0;
};
enum RideState { kNoRide, kRideComes, kRideStands, kRideGoes };
struct RideStand {
    int state;
    BYTE* volatile v;
    WeakPtr weak;
    int number, serial, tries, steps;
    LONG64 made, next, driven, hold;
    bool asked, late, waited, alone;
    bool blocked;
    int put_back;
    bool led;
    bool open, borrowed;
    LONG64 off;
    RideWear wear;
    LONG64 astray, right;
    LONG64 other;
    int other_serial;
};
struct RideBoth {
    int number;
    BYTE* v;
    WeakPtr weak;
    char whose[kNameRoom];
    int serial;
    bool mine, drove;
    LONG64 drives, two, apart, gone;
    int not_number, not_serial;
};
struct RidesHis {
    RideRow row[kRideRows] = {};
    RideStand stand[kRideRows] = {};
    bool plays = false;
    bool out[kRideRows] = {};
    RideBoth both[kRideRows] = {};
    int both_made = 0, both_parted = 0;
    int borrowed = 0, handed = 0, not_taken = 0;
    LONG64 roomed = 0;
    int cleared = 0;
    int stayed = 0, made = 0, taken = 0, remade = 0, lost = 0, no_room = 0, not_made = 0, no_recipe = 0, waited = 0, held = 0, held_long = 0, no_copy = 0, late = 0, early = 0, before = 0, after = 0, blocked = 0, put_back = 0, rested = 0;
    double slowest = 0, off = 0;
    volatile LONG refused = 0;
};
struct Rides {
    bool on = false;
    volatile LONG dead = 0, tidy_dead = 0;
    bool tidied = false;
    Detour saved, board, cargo;
    volatile LONG no_save = 0, no_board = 0, no_cargo = 0;
};
struct RidesIn;
inline void RideLikesStep(LONG64 now);
inline void LogRideLikes();
inline bool RideCopyShown(const RideRow& r, const RidesIn& in);
inline bool RideLeavesNow(RidesHis& h, const RideRow& r, const RideStand& s, const RidesIn& in);
inline void RideAges(RideMine* m, const RideRow& now);
inline void RideWears(BYTE* v, RideWear& w);
inline void RideTellsDirt(RideMine* m, const BYTE* v, LONG64 now);
inline bool SomebodyRides(const BYTE* v) { return Rd<uint64_t>(v, 0x4B0) != ~0ull; }
inline bool RideIsBorrowed(RidesHis& h, RideStand& s, const RideRow& r, const RidesIn& in);
inline void RidesLend(RidesMine& a, RidesHis& h, const RidesIn& in);
inline void RidesTakenBack(RidesMine& a, RidesHis& h);
inline bool RideIsMine(const RidesHis& h, int i);
inline void RideBothStep(RidesMine& a, RidesHis& h, const RidesIn& in);
inline void RideHomesStep(bool world);
inline void RideHomesAtOnce();
inline bool RideHomesWait();
inline void RideLifeStep(const BYTE* my_ride);
inline bool RidesAlong(const BYTE* v);
inline bool RideIsLed(const BYTE* v);
inline bool RideSeatFree(const BYTE* v);
inline bool RideCanLead(const RideRow& r);
inline bool RideLeadOn();
inline bool TakeWheel(BYTE* v, bool stop);
inline void RideLeadStep(const RidesIn& in);
inline void RideLeadStops();
inline RidesMine g_my_rides;
inline RidesHis g_his_rides;
inline Rides g_rides;

struct RidesIn {
    bool tells, plays, rests;
    uint16_t area;
    BYTE* my_ride;
    int my_piece;
    int his_ride;
    double sam[3];
    int copies, copy[4];
    double copy_at[4][3];
    float copy_turn[4][9];
    bool lends;
    RidesMine* mine;
    LONG64 now;
};

template <class T> inline void PutAt(BYTE* p, size_t at, T v) { memcpy(p + at, &v, sizeof(v)); }
inline void SetBits(BYTE* p, size_t at, uint32_t set, uint32_t clear = 0) { PutAt<uint32_t>(p, at, (Rd<uint32_t>(p, at) & ~clear) | set); }

inline bool GoodRide(const RideRow& r) {
    if (r.number <= 0 || r.serial <= 0 || r.how < kRideAway || r.how > kRideDriven || !RideWeKnow(r.type) || r.colour > 0xFFFF || r.colour2 > 0xFF || r.look > 0xFF || r.of < 0 || r.wreck < 0 || r.wreck > 1 || !(r.low >= 0 && r.low < 10)) return false;
    for (int i = 0; i < 5; ++i)
        if (!(r.wear[i] >= 0 && r.wear[i] <= (i ? 1.0f : 1000.0f))) return false;
    if (r.how != kRideParked) return true;
    BYTE place[0x40] = {};
    Hull hull;
    const auto part = [](float v, float most) { return Finite(v) && v >= 0 && v <= most; };
    if (r.area >= 0xFFFF || !SanePlace(r.place) || !part(r.life, 65000) || r.life < 1 || !part(r.whole, 1) || !part(r.battery, 65000)) return false;
    for (int i = 0; i < 9; ++i)
        if (!Finite(r.turn[i])) return false;
    for (int i = 0; i < 3; ++i)
        for (int k = i; k < 3; ++k) {
            const float* const a = r.turn + i * 3, *const b = r.turn + k * 3;
            if (!(fabsf(a[0] * b[0] + a[1] * b[1] + a[2] * b[2] - (i == k ? 1.0f : 0.0f)) < 0.02f)) return false;
        }
    memcpy(place, r.place, 24), memcpy(place + 24, r.turn, 36);
    return HullOf(place, r.size, &hull);
}
inline void SetRideTableAt(Tables* all, void* first, int stride, RidesHis* with) {
    if (!first || all->tables < 19 || all->tables > kRideTable) return;
    FillTables(all, kRideTable);
    Table& t = all->table[kRideTable];
    all->tables = kRideTable + 1;
    t.first = static_cast<BYTE*>(first), t.stride = stride, t.slots = kRideRows, t.field = kRideFieldsSent, t.fields = 1, t.with = with;
    t.live = [](const Table&, const BYTE* e, int, uint64_t* key) { return *key = static_cast<uint64_t>(As<RideRow>(e).number), As<RideRow>(e).number > 0; };
    t.begin = [](const Table&, BYTE* e) { As<RideRow>(e) = {}; };
    t.good = [](const Table& tb, const BYTE* e) {
        const bool good = GoodRide(As<RideRow>(e));
        if (!good && tb.with) InterlockedIncrement(&static_cast<RidesHis*>(tb.with)->refused);
        return good;
    };
    t.ready = [](const Table&, BYTE*, uint64_t) {};
    t.end = [](const Table&, BYTE* e) { As<RideRow>(e) = {}; };
}
inline void SetRideTable(Tables* all, const TableSet& in) {
    if (in.shells == g_shots.his) SetRideTableAt(all, g_his_rides.row, sizeof(RideRow), &g_his_rides);
    else if (g_net.mine.shells && in.shells == g_net.mine.shells) SetRideTableAt(all, g_my_rides.ride, sizeof(RideMine), nullptr);
}

inline bool RideAlive(const BYTE* v, const WeakPtr& w) { return v && w.target == v + 0x20 && !((Rd<uint64_t>(v, 0x98) >> 29) & 1); }
struct RideCount {
    int all, trucks, bikes, boards, own;
    bool here;
};
inline RideCount CountRides(const BYTE* m, const BYTE* v) {
    RideCount c = {Rd<int>(m, 0x7950), 0, 0, 0, 0, false};
    for (int i = 0; i < c.all && i < 114; ++i) {
        const BYTE* const o = Rd<const BYTE*>(m, 0x30 + static_cast<size_t>(i) * 0x110 + 0xA0);
        if (!o) continue;
        const int type = Rd<int>(o, 0x490);
        c.trucks += type == kTruckRide, c.bikes += type == kBikeRide, c.boards += type == kBoardRide, c.own += Rd<int>(o, 0x498) != kRideKind, c.here = c.here || o == v;
    }
    return c;
}
constexpr uint32_t kRideOwner = 0x1070;
inline int RideOwners(int* out, int room) {
    int n = 0;
    for (const RideMine& m : g_my_rides.ride)
        if (n < room && m.row.number && m.row.whose[0] && RideAlive(m.v, m.weak)) out[n++] = Rd<int>(m.v, kRideOwner);
    return n;
}
inline void ReadRide(const BYTE* v, RideRow* r) {
    memset(r->whose, 0, sizeof(r->whose));
    if (Rd<int>(v, 0x498) == 2 && Rd<int>(v, kRideOwner) && !NameOfOwner(Rd<int>(v, kRideOwner), r->whose)) memset(r->whose, 0, sizeof(r->whose));
    r->type = Rd<int>(v, 0x490), r->parts = Rd<int>(v, 0x494), r->colour = Rd<uint16_t>(v, 0x49C), r->colour2 = v[0x49E], r->area = Rd<uint16_t>(v, 0x510);
    r->life = floorf(Rd<float>(v, 0x910) + 0.5f), r->whole = Rd<float>(v, 0x91C), r->battery = floorf(Rd<float>(v, 0x968) + 0.5f);
    static constexpr int kWear[5] = {0xF1C, 0xF14, 0xF20, 0xF24, 0xF28};
    for (int i = 0; i < 5; ++i) r->wear[i] = Rd<float>(v, static_cast<size_t>(kWear[i]));
    r->wreck = v[0xF38] >> 2 & 1;
    for (int i = 0; i < 4; ++i) {
        const float edge = Rd<float>(v, static_cast<size_t>((i < 2 ? 0x170 : 0x180) + i % 2 * 4));
        r->size[i] = fabsf(edge) < 20 ? floorf(edge * 20 + 0.5f) / 20 : 0;
    }
    memcpy(r->place, v + 0xE8, 24), memcpy(r->turn, v + 0x100, 36);
    r->look = 0;
    const BYTE* const set = Global(kRideSettings);
    const uint64_t look = Rd<uint64_t>(v, 0x608);
    for (int i = 0; set && look && i < Rd<int>(set, 0x30) && i < 255; ++i)
        if (Rd<uint64_t>(Rd<const BYTE*>(set, 0x38), static_cast<size_t>(i) * 8) == look) {
            r->look = static_cast<uint32_t>(i) + 1;
            break;
        }
}
inline void KeepRideShut(BYTE* v, bool open = false) {
    SetBits(v, 0x4E8, open ? 0 : 4, open ? 4 : 0);
    v[0x500] |= 1;
    BYTE* const more = Rd<BYTE*>(v, 0x5F8);
    BYTE* const cargo = more ? Rd<BYTE*>(more, 0x50) : nullptr;
    if (cargo) cargo[0xBC] = 0;
}
inline BYTE* MakeRide(const RideRow& r) {
    BYTE* const m = Global(kRideManager);
    const BYTE* const set = Global(kRideSettings);
    const BYTE* const recipes = set && Rd<int>(set, 0x20) > r.type ? Rd<const BYTE*>(set, 0x28) : nullptr;
    if (!m || !recipes || !Rd<BYTE*>(recipes, static_cast<size_t>(r.type) * 8)) return nullptr;
    alignas(16) BYTE order[0x80] = {}, record[0xB0] = {};
    alignas(16) float rows[16] = {}, quat[4] = {};
    memcpy(order, r.place, 24), memcpy(order + 0x18, r.turn, 36);
    PutAt<int>(order, 0x40, r.type), PutAt<int>(order, 0x44, kRideKind), PutAt<int>(order, 0x48, r.parts), PutAt<const BYTE*>(order, 0x58, g_echo.base + kNoText);
    PutAt<uint16_t>(order, 0x68, static_cast<uint16_t>(r.colour)), order[0x6C] = 1, PutAt<uint16_t>(order, 0x6E, 0xFFFF);
    for (int i = 0; i < 3; ++i) memcpy(rows + i * 4, r.turn + i * 3, 12), PutAt<float>(record, 0x30 + static_cast<size_t>(i) * 4, static_cast<float>(r.place[i]));
    rows[15] = 1;
    Call<void>(kRideQuat, static_cast<float*>(quat), static_cast<const float*>(rows));
    memcpy(record + 0x3C, quat, 16);
    PutAt<int>(record, 0x2C, r.parts), PutAt<uint32_t>(record, 0x4C, r.wreck ? 0x80000u : 0u);
    PutAt<uint16_t>(record, 0x58, static_cast<uint16_t>(r.life)), PutAt<int16_t>(record, 0x5A, static_cast<int16_t>(r.whole * 1000.0f + 0.5f)), PutAt<uint16_t>(record, 0x5C, static_cast<uint16_t>(r.battery));
    PutAt<uint16_t>(record, 0x5E, static_cast<uint16_t>(r.area)), PutAt<uint16_t>(record, 0x60, static_cast<uint16_t>(r.colour));
    record[0x62] = kRideKind, record[0x63] = static_cast<BYTE>(r.look), record[0x6B] = static_cast<BYTE>(r.colour2);
    memcpy(record + 0x8C, r.wear, 20);
    uint64_t name = ~0ull;
    return Call<BYTE*>(kRideMake, m, static_cast<BYTE*>(order), &name, static_cast<BYTE*>(record));
}
inline void RideOut(RidesHis& h, RideStand& s) {
    BYTE *const v = s.v, *const em = Global(kEntityManager);
    if (s.state == kNoRide || s.state == kRideGoes) return;
    if (s.state == kRideStands && RideAlive(v, s.weak) && (SomebodyRides(v) || (RidesAlong(v) && !BrokenOnPurpose(kBreakRideTaken)))) return;
    s.state = kRideGoes, ++h.taken;
    if (!RideAlive(v, s.weak) || !em) return;
    SetBits(v, 0x4E8, 0x20);
    Call<void>(kShowEntity, v, static_cast<uint8_t>(0));
    reinterpret_cast<void (*)(BYTE*)>(Rd<void*>(Rd<BYTE*>(v, 0), 0x1C8))(v);
    Call<void>(kRemoveEntity, em, v, 0u, 0u);
}
inline int RidesHere(const RidesHis& h) {
    int n = 0;
    for (const RideStand& s : h.stand) n += s.state != kNoRide;
    return n;
}
inline int RidesLent(const RidesMine& a) {
    int n = 0;
    for (const RideMine& m : a.ride) n += m.row.number && m.lent;
    return n;
}
inline int RidesSatOn(const RidesHis& h) {
    int n = 0;
    for (const RideStand& s : h.stand) n += s.state == kRideStands && RideAlive(s.v, s.weak) && (SomebodyRides(s.v) || RidesAlong(s.v));
    return n;
}
inline bool RidesStandStill() { return RidesHere(g_his_rides) != RidesSatOn(g_his_rides) || RidesLent(g_my_rides) || RideHomesWait(); }

inline bool RidesKeptOut() { return g_rides.saved.written; }

inline void ForgetMine(RideMine& m) {
    if (m.weak.target || m.weak.prev || m.weak.next) SetWeak(&m.weak, nullptr);
    m = {};
}
inline RideMine* RowOfRide(RidesMine& a, BYTE* v, int type, uint32_t area) {
    RideMine *mine = nullptr, *room = nullptr;
    for (RideMine& m : a.ride)
        if (m.v == v && RideAlive(v, m.weak)) mine = &m;
    for (RideMine& m : a.ride)
        if (!mine && !m.lent && (!room || (room->row.number && (!m.row.number || m.used < room->used)))) room = &m;
    if (mine) return mine;
    a.pushed_out += room->row.number != 0;
    ForgetMine(*room);
    room->row.number = a.numbers = ds2more::NumberRide(kSeat, v, a.numbers), room->row.serial = 1, room->row.type = type, room->row.area = area;
    room->v = v, SetWeak(&room->weak, v);
    return room;
}
inline int RidesInScene(const RidesMine& a, const BYTE* m, const BYTE* sam, BYTE** out, int room) {
    int n = 0;
    double me[3];
    memcpy(me, sam + 0xE8, 24);
    for (int i = 0, count = Rd<int>(m, 0x7950); i < count && i < 114 && n < room; ++i) {
        BYTE* const v = Rd<BYTE*>(m, 0x30 + static_cast<size_t>(i) * 0x110 + 0xA0);
        if (!v || v == Rd<const BYTE*>(sam, 0x80)) continue;
        const int type = Rd<int>(v, 0x490), kind = Rd<int>(v, 0x498);
        const uint64_t flags = Rd<uint64_t>(v, 0x98);
        if (!RideWeKnow(type) || kind < 0 || kind > 2 || (flags & 6) != 2 || !(flags >> 27 & 1) || flags >> 29 & 1) continue;
        double at[3];
        memcpy(at, v + 0xE8, 24);
        if (!(Metres(at, me) < kUnheldRideNear)) continue;
        bool there = false;
        for (const RideMine& r : a.ride) there = there || (r.v == v && RideAlive(v, r.weak) && r.row.number && r.row.how == kRideParked && Metres(at, r.row.place) < 0.05);
        if (!there) out[n++] = v;
    }
    return n;
}
inline int RidesInScene(const BYTE* sam, BYTE** out, int room) {
    const BYTE* const m = Global(kRideManager);
    return m && g_rides.on && !g_rides.dead ? RidesInScene(g_my_rides, m, sam, out, room) : 0;
}
inline void RideShown(BYTE* v, int piece, LONG64 now) {
    RideMine* const mine = RowOfRide(g_my_rides, v, Rd<int>(v, 0x490), Rd<uint16_t>(v, 0x510));
    mine->row.piece = piece, mine->row.how = kRideDriven, mine->used = now, mine->left = 0;
    RideTellsDirt(mine, v, now);
}
inline void RidesNear(RidesMine& a, const RidesIn& in) {
    const BYTE* const m = Global(kRideManager);
    for (int i = 0, count = m ? Rd<int>(m, 0x7950) : 0; i < count && i < 114; ++i) {
        BYTE* const v = Rd<BYTE*>(m, 0x30 + static_cast<size_t>(i) * 0x110 + 0xA0);
        if (!v || v == in.my_ride) continue;
        const int type = Rd<int>(v, 0x490);
        const uint64_t flags = Rd<uint64_t>(v, 0x98);
        if (!RideWeKnow(type) || (Rd<int>(v, 0x498) != 1 && Rd<int>(v, 0x498) != 2) || (flags & 6) != 2 || flags >> 29 & 1 || SomebodyRides(v) || BoardPulled(v)) continue;
        if ((Rd<uint32_t>(v, 0x4E8) & 0x20) || (Rd<uint32_t>(v, 0x4F4) & 0x400) || !(Rd<float>(v, 0x910) >= 1) || Rd<uint16_t>(v, 0x510) == 0xFFFF) continue;
        double at[3];
        memcpy(at, v + 0xE8, 24);
        if (!(Metres(at, in.sam) < kRideTellNear)) continue;
        bool known = false, room = false;
        RideMine* out = nullptr;
        for (RideMine& r : a.ride) {
            known = known || (r.v == v && RideAlive(v, r.weak)), room = room || !r.row.number;
            if (!r.row.number || r.lent || r.v == in.my_ride) continue;
            double there[3] = {1e9, 0, 0};
            if (RideAlive(r.v, r.weak)) memcpy(there, r.v + 0xE8, 24);
            if (!out && (r.row.how == kRideAway || Metres(there, in.sam) > kRideTellFar)) out = &r;
        }
        if (known || (!room && !out)) continue;
        if (!room) ForgetMine(*out);
        RowOfRide(a, v, type, Rd<uint16_t>(v, 0x510))->used = in.now, ++a.near_ones;
    }
}
inline void RidesTell(RidesMine& a, const RidesIn& in) {
    const auto part = [&](double seconds) { return static_cast<LONG64>(seconds * static_cast<double>(g_echo.freq)); };
    BYTE* const v = in.tells ? in.my_ride : nullptr;
    const int type = v ? Rd<int>(v, 0x490) : 0, kind = v ? Rd<int>(v, 0x498) : 0;
    const bool his = v && kind == kRideKind && (in.his_ride || ds2more::RideOfAnother(kSeat, v));
    const bool goes = RideWeKnow(type) && ((kind >= 0 && kind <= 2) || his);
    if (v && v != a.last && RideWeKnow(type) && !goes) ++a.special;
    if (in.tells) a.last = v;
    if (goes) {
        RideMine* const mine = RowOfRide(a, v, type, in.area);
        if (in.my_piece >= 0) mine->row.piece = in.my_piece;
        if (mine->row.how != kRideDriven || !mine->row.whole) ReadRide(v, &mine->row);
        mine->row.how = kRideDriven, mine->used = in.now, mine->left = 0, mine->row.of = !his ? 0 : in.his_ride ? in.his_ride : ds2more::NameRide(kSeat, v);
        RideTellsDirt(mine, v, in.now);
    }
    if (in.tells && (!a.scanned || in.now - a.scanned >= part(0.5))) a.scanned = in.now, RidesNear(a, in);
    for (RideMine& m : a.ride) {
        if (!m.row.number) continue;
        if (!RideAlive(m.v, m.weak)) {
            ForgetMine(m);
            continue;
        }
        if (m.wear.stage) RideWears(m.v, m.wear);
        if (!in.tells || m.v == v || m.lent || ds2more::RideAsk(&ds2more::Rides::lent, kSeat, m.v)) continue;
        if (m.row.of >> ds2more::kRideOwner) {
            ForgetMine(m);
            continue;
        }
        double at[3];
        memcpy(at, m.v + 0xE8, 24);
        if (BoardPulled(m.v) || (Rd<uint32_t>(m.v, 0x4E8) & 0x20) || (Rd<uint32_t>(m.v, 0x4F4) & 0x400) || !(Rd<float>(m.v, 0x910) >= 1) || Rd<uint16_t>(m.v, 0x510) == 0xFFFF) {
            m.row.how = kRideAway, m.left = 0;
            continue;
        }
        if (m.row.how == kRideParked) {
            if (in.now - m.looked < part(0.5)) continue;
            m.looked = in.now;
            RideRow now = m.row;
            ReadRide(m.v, &now);
            if (Metres(at, m.row.place) < SameSpot(m.row.type) && now.parts == m.row.parts && now.colour == m.row.colour && now.colour2 == m.row.colour2 && now.look == m.row.look) {
                RideAges(&m, now);
                continue;
            }
            ++a.moved, m.row.how = kRideDriven, m.left = 0;
        }
        if (!m.left) m.left = m.still = in.now, memcpy(m.was, at, 24);
        if (Metres(at, m.was) > 0.02) m.still = in.now, memcpy(m.was, at, 24);
        const bool rolls = in.now - m.still < part(0.25);
        if (rolls && in.now - m.left < part(1.5)) continue;
        a.rolled += rolls, ++a.told;
        ReadRide(m.v, &m.row);
        ++m.row.serial, m.row.how = kRideParked, m.used = m.looked = in.now, m.left = 0;
    }
}

inline double RideNearestSam(const RidesIn& in, const RideRow& r) {
    BYTE place[0x40] = {};
    Hull hull;
    memcpy(place, r.place, 24), memcpy(place + 24, r.turn, 36);
    if (!HullOf(place, r.size, &hull) || fabs(in.sam[2] - r.place[2]) > 4) return 1e9;
    double on[2];
    NearestOn(hull.ends, in.sam, on);
    const double d = sqrt((in.sam[0] - on[0]) * (in.sam[0] - on[0]) + (in.sam[1] - on[1]) * (in.sam[1] - on[1])) - hull.half;
    return d < 0 ? 0 : d;
}
struct RideGround {
    double corner[4][2], z;
};
inline bool GroundOf(const BYTE* place, const float* size, RideGround* g) {
    const float* const turn = reinterpret_cast<const float*>(place + 24);
    Hull hull;
    if (!SanePlace(reinterpret_cast<const double*>(place)) || !HullOf(place, size, &hull)) return false;
    for (int k = 0; k < 4; ++k)
        for (int j = 0; j < 2; ++j) g->corner[k][j] = Rd<double>(place, static_cast<size_t>(j) * 8) + size[k == 1 || k == 2 ? 2 : 0] * turn[j] + size[k < 2 ? 1 : 3] * turn[3 + j];
    return g->z = Rd<double>(place, 16), true;
}
inline bool GroundsMeet(const RideGround& a, const RideGround& b) {
    if (fabs(a.z - b.z) > 4) return false;
    for (int side = 0; side < 4; ++side) {
        const RideGround& of = side < 2 ? a : b;
        const double x = of.corner[side % 2 + 1][1] - of.corner[side % 2][1], y = of.corner[side % 2][0] - of.corner[side % 2 + 1][0], long1 = sqrt(x * x + y * y);
        double least[2] = {1e30, 1e30}, most[2] = {-1e30, -1e30};
        for (int k = 0; k < 8; ++k) {
            const double* const c = (k < 4 ? a : b).corner[k % 4];
            const double at = long1 > 1e-3 ? (c[0] * x + c[1] * y) / long1 : 0;
            least[k / 4] = at < least[k / 4] ? at : least[k / 4], most[k / 4] = at > most[k / 4] ? at : most[k / 4];
        }
        if (most[0] - least[1] < 0.05 || most[1] - least[0] < 0.05) return false;
    }
    return true;
}
inline bool RideIsPutAside(const BYTE* v) { return (Rd<uint32_t>(v, 0x4E8) & 0x20) && (v[0x512] & 4); }
inline bool OwnRide(const BYTE* v) { return v && Rd<int>(v, 0x498) != kRideKind && !((Rd<uint64_t>(v, 0x98) >> 29) & 1) && !RideIsPutAside(v); }
inline bool OpenRide(const BYTE* v) { return v && Rd<int>(v, 0x498) == kRideKind && !((Rd<uint64_t>(v, 0x98) >> 29) & 1) && !(Rd<uint32_t>(v, 0x4E8) & 0x24); }
template <class F> inline void EachOwnRide(F f, bool and_open = false) {
    const BYTE* const m = Global(kRideManager);
    for (int i = 0; m && i < Rd<int>(m, 0x7950) && i < 114; ++i)
        if (const BYTE* const o = Rd<const BYTE*>(m, 0x30 + static_cast<size_t>(i) * 0x110 + 0xA0); OwnRide(o) || (and_open && OpenRide(o))) {
            BYTE place[0x40] = {};
            const float size[4] = {Rd<float>(o, 0x170), Rd<float>(o, 0x174), Rd<float>(o, 0x180), Rd<float>(o, 0x184)};
            memcpy(place, o + 0xE8, 0x3C), f(place, size);
        }
}
inline bool RideSpotTaken(const RideRow& r) {
    BYTE place[0x40] = {};
    RideGround his;
    bool taken = false;
    memcpy(place, r.place, 24), memcpy(place + 24, r.turn, 36);
    if (!GroundOf(place, r.size, &his)) return false;
    EachOwnRide([&](const BYTE* at, const float* size) {
        RideGround own;
        taken = taken || (GroundOf(at, size, &own) && GroundsMeet(his, own));
    });
    return taken;
}
inline bool OwnRideNear(const double* me, double reach) {
    bool near_me = false;
    EachOwnRide([&](const BYTE* at, const float* size) {
        Hull hull;
        double on[2];
        if (near_me || !HullOf(at, size, &hull) || fabs(Rd<double>(at, 16) - me[2]) > 4) return;
        NearestOn(hull.ends, me, on);
        near_me = sqrt((me[0] - on[0]) * (me[0] - on[0]) + (me[1] - on[1]) * (me[1] - on[1])) - hull.half < reach;
    }, true);
    return near_me;
}
inline bool RideAstray(const BYTE* v, const RideRow& r) {
    double at[3];
    memcpy(at, v + 0xE8, 24);
    if (Metres(at, r.place) > kRideAstray) return true;
    for (int i = 0; i < 3; ++i) {
        const float* const a = reinterpret_cast<const float*>(v + 0x100) + i * 3, *const b = r.turn + i * 3;
        if (a[0] * b[0] + a[1] * b[1] + a[2] * b[2] < 0.94f) return true;
    }
    return false;
}
inline void BoardRests(BYTE* v, const RideRow& r);
inline bool RideFull(const RideCount& c, int type) { return type == kTruckRide ? c.trucks >= kTrucksMost : type == kBikeRide ? c.bikes >= kBikesMost : c.boards >= kBoardsMost; }
inline bool RideMakesRoom(RidesHis& h, const BYTE* m, int type, const RidesIn& in) {
    constexpr double kRoomEvery = 3, kRoomFar = 60;
    constexpr int kRoomMost = 12;
    if (h.cleared >= kRoomMost || (h.roomed && static_cast<double>(in.now - h.roomed) < kRoomEvery * static_cast<double>(g_echo.freq))) return false;
    const BYTE *const sam = static_cast<const BYTE*>(g_echo.sam_entity), *far_one = nullptr;
    BYTE* const em = Global(kEntityManager);
    if (!sam || !em) return false;
    double me[3], most = kRoomFar;
    memcpy(me, sam + 0xE8, 24);
    for (int i = 0, n = Rd<int>(m, 0x7950); i < n && i < 114; ++i) {
        const BYTE* const o = Rd<const BYTE*>(m, 0x30 + static_cast<size_t>(i) * 0x110 + 0xA0);
        if (!o || Rd<int>(o, 0x490) != type || Rd<int>(o, 0x498) != 2 || SomebodyRides(o) || Rd<uint64_t>(o, 0x720) || Rd<uint64_t>(o, 0x728)) continue;
        if (ds2more::RideKnown(o) || RidesAlong(o)) continue;
        const double away = Metres(me, reinterpret_cast<const double*>(o + 0xE8));
        if (away > most) most = away, far_one = o;
    }
    h.roomed = in.now;
    if (!far_one) return false;
    ++h.cleared;
    Event("vehicles: no room for his (type %d): an online porter's one %.0f m from here goes", type, most);
    Call<void>(kRemoveEntity, em, const_cast<BYTE*>(far_one), 0u, 0u);
    return true;
}
inline void RideComes(RidesHis& h, RideStand& s, const RideRow& r, const RidesIn& in) {
    const BYTE* const m = Global(kRideManager);
    if (!m) return;
    const RideCount c = CountRides(m, nullptr);
    s.next = in.now + g_echo.freq;
    if (c.all >= kRidesFull || RideFull(c, r.type)) {
        if (RideMakesRoom(h, m, r.type, in)) s.next = in.now + g_echo.freq / 2;
        return void(++h.no_room);
    }
    BYTE* const v = MakeRide(r);
    ++s.tries;
    if (!v) return void(++h.no_recipe);
    s.v = v, SetWeak(&s.weak, v);
    s.open = s.borrowed = false, s.off = 0, s.wear = {}, memcpy(s.wear.to, r.wear, sizeof(r.wear)), s.wear.wreck = r.wreck;
    s.state = kRideComes, s.number = r.number, s.serial = r.serial, s.steps = 0, s.made = in.now, s.late = false;
    SetBits(v, 0x4E8, 0x20), SetBits(v, 0x4EC, 0x80);
    KeepRideShut(v);
    if (Rd<int>(v, 0x498) != kRideKind || Rd<int>(v, 0x490) != r.type || Rd<uint16_t>(v, 0x510) != r.area || !(Rd<float>(v, 0x910) >= 1) || Rd<uint64_t>(v, 0x720)) {
        Event("vehicles: the game made something else than was asked for (owner kind %d, type %d): taken out again, and no more of them", Rd<int>(v, 0x498), Rd<int>(v, 0x490));
        return ++h.not_made, RideOut(h, s), void(InterlockedExchange(&g_rides.dead, 1));
    }
    if (!h.made++) h.before = c.own;
}
inline bool RideGoesWithAnother(RideStand& s, const RideRow& r, const RidesIn& in) {
    constexpr double kOwnerTells = 6;
    if (!RideAlive(s.v, s.weak)) return false;
    if (ds2more::RideAsk(&ds2more::Rides::led, kSeat, s.v)) s.other = in.now, s.other_serial = r.serial;
    if (!s.other) return false;
    if (s.other != in.now && (r.number != s.number || r.serial != s.other_serial || r.how == kRideDriven || static_cast<double>(in.now - s.other) > kOwnerTells * static_cast<double>(g_echo.freq))) return s.other = 0, s.led = true, false;
    s.astray = s.driven = 0;
    KeepRideShut(s.v, ds2more::RideAsk(&ds2more::Rides::free, kSeat, s.v) || RidesAlong(s.v));
    return true;
}
inline void RidesPlay(RidesHis& h, const RidesIn& in) {
    const auto since = [&](LONG64 t) { return static_cast<double>(in.now - t) / static_cast<double>(g_echo.freq); };
    h.plays = in.plays;
    for (int i = 0; i < kRideRows; ++i) {
        const RideRow& r = h.row[i];
        RideStand& s = h.stand[i];
        const bool held = s.asked, seen = !held && RideCopyShown(r, in);
        if (!held) s.hold = 0;
        s.asked = false;
        if (s.state != kNoRide && !s.weak.target) {
            if (s.state != kRideGoes) ++h.lost, s.next = in.now + 10 * g_echo.freq;
            SetWeak(&s.weak, nullptr), s.v = nullptr, s.state = kNoRide, s.open = s.borrowed = false;
        }
        if (s.state == kRideStands && (RideIsBorrowed(h, s, r, in) || RideGoesWithAnother(s, r, in))) continue;
        s.open = false;
        if (r.number != s.number || r.serial != s.serial) {
            if (s.state == kNoRide) s.number = r.number, s.serial = r.serial, s.tries = 0, s.next = 0, s.waited = s.blocked = false, s.put_back = 0;
        }
        const bool leads = r.how == kRideDriven && RideCanLead(r);
        const bool same = r.number && r.number == s.number, here = in.plays && r.number && !RideIsMine(h, i) && r.how != kRideAway && r.area == in.area;
        if (s.state == kRideStands && same && here && leads) {
            s.led = true, s.driven = 0;
            KeepRideShut(s.v, RideSeatFree(s.v) || RidesAlong(s.v));
            continue;
        }
        if (s.led && s.state == kRideStands && same && here && r.how == kRideParked && r.serial != s.serial) {
            double at[3];
            memcpy(at, s.v + 0xE8, 24);
            if (Metres(at, r.place) > SameSpot(r.type)) {
                alignas(32) BYTE to[0x40] = {};
                memcpy(to, r.place, 24), memcpy(to + 24, r.turn, 36);
                Call<void>(kRideMove, static_cast<BYTE*>(s.v), static_cast<BYTE*>(to), 0, static_cast<uint16_t>(0xFFFF));
            }
            s.serial = r.serial, s.tries = s.put_back = 0, s.astray = 0, s.right = in.now, s.alone = true, ++h.stayed;
            memcpy(s.wear.to, r.wear, sizeof(r.wear)), s.wear.wreck = r.wreck;
        }
        if (r.how != kRideDriven) s.led = false;
        if (s.state == kRideStands && same && here && r.how == kRideDriven) {
            if (!s.driven) s.driven = in.now;
            if (RideLeavesNow(h, r, s, in)) RideOut(h, s);
            else KeepRideShut(s.v);
            continue;
        }
        s.driven = 0;
        if (in.rests && s.state == kRideStands && same && r.how == kRideParked && r.serial == s.serial && r.area == in.area) {
            KeepRideShut(s.v), ++h.rested;
            continue;
        }
        RideRow moving;
        int copy = -1;
        for (int k = 0; leads && k < in.copies; ++k)
            if (in.copy[k] == r.piece) copy = k;
        const bool wanted = here && same && ((r.how == kRideParked && r.serial == s.serial) || copy >= 0 || (leads && s.state == kRideComes));
        if (!wanted) {
            if (s.state == kRideStands && here && same && r.how == kRideParked) ++h.remade;
            if (s.state == kRideStands) s.tries = 0;
            else if (s.state == kRideComes && s.tries) --s.tries;
            RideOut(h, s);
            continue;
        }
        if (s.state == kNoRide) {
            if (s.tries >= kRideTries || in.now < s.next) continue;
            if (copy >= 0) {
                moving = r;
                memcpy(moving.place, in.copy_at[copy], 24), memcpy(moving.turn, in.copy_turn[copy], 36);
                if (in.now >= s.next && s.tries < 20 && Metres(moving.place, in.sam) < kRideLeadNear && RideNearestSam(in, moving) >= 0.1 && !RideSpotTaken(moving)) RideComes(h, s, moving, in);
                continue;
            }
            if (RideNearestSam(in, r) < 0.1) {
                h.waited += !s.waited, s.waited = true;
                continue;
            }
            if (RideSpotTaken(r)) {
                h.blocked += !s.blocked, s.blocked = true;
                continue;
            }
            RideComes(h, s, r, in);
        } else if (s.state == kRideComes) {
            KeepRideShut(s.v);
            const BYTE* const m = Global(kRideManager);
            const bool up = m && CountRides(m, s.v).here && !((Rd<uint64_t>(s.v, 0x98) >> 9) & 1) && ++s.steps >= 6;
            if ((!up || (seen && !leads)) && since(s.made) < 3) continue;
            s.late = !up, h.late += !up;
            SetBits(s.v, 0x4E8, 0, 0x20);
            Call<void>(kShowEntity, static_cast<BYTE*>(s.v), static_cast<uint8_t>(1));
            s.state = kRideStands, s.alone = false, s.astray = 0, s.right = in.now;
            if (up && since(s.made) > h.slowest) h.slowest = since(s.made);
        } else if (s.state == kRideStands) {
            s.open = !seen && !held;
            KeepRideShut(s.v, s.open);
            if (r.type == kBoardRide && since(s.right) < kBoardRests) BoardRests(s.v, r);
            if (!seen && !held) s.alone = true;
            if (seen && s.alone) {
                ++h.early, RideOut(h, s), s.next = in.now + g_echo.freq, --s.tries;
                continue;
            }
            if (Rd<int>(s.v, 0x498) != kRideKind) {
                RideOut(h, s), InterlockedExchange(&g_rides.dead, 1);
                Event("vehicles: the game changed whose a vehicle is: all of them are taken out");
                continue;
            }
            double at[3];
            memcpy(at, s.v + 0xE8, 24);
            const double off = fabs(at[2] - r.place[2]);
            if (off > h.off) h.off = off;
            if (const BYTE* const m = Global(kRideManager)) h.after = CountRides(m, nullptr).own;
            if (!RideAstray(s.v, r)) {
                if (s.astray) s.right = in.now;
                s.astray = 0;
                if (since(s.right) > 30) s.put_back = 0;
            } else if (!s.astray) s.astray = in.now;
            else if (since(s.astray) > 1 && s.put_back < kRidePutBacks && RideNearestSam(in, r) >= 0.1 && !RideSpotTaken(r)) {
                ++h.put_back, ++s.put_back, s.tries = 0, RideOut(h, s);
            }
        }
    }
}
inline void RidesAllOut(RidesHis& h) {
    for (RideStand& s : h.stand) RideOut(h, s);
}

inline bool IsHisRide(const BYTE* v) {
    if (!v || Rd<int>(v, 0x498) != kRideKind) return false;
    for (const RideStand& s : g_his_rides.stand)
        if (s.v == v) return true;
    return false;
}
inline bool RideSavedHook(BYTE* v) {
    if (IsHisRide(v)) return InterlockedIncrement(&g_rides.no_save), false;
    for (const RideMine& m : g_my_rides.ride)
        if (m.lent && m.v == v && v) v[0x512] &= ~4;
    return reinterpret_cast<bool (*)(BYTE*)>(g_rides.saved.call_original)(v);
}
inline void BoardCargoHook(BYTE* m, BYTE* v) {
    if (v && Rd<int>(v, 0x498) == kRideKind) return void(InterlockedIncrement(&g_rides.no_cargo));
    reinterpret_cast<void (*)(BYTE*, BYTE*)>(g_rides.cargo.call_original)(m, v);
}
inline bool RideBoardHook(BYTE* v, void* rider, uint8_t on, void* driver, uint8_t keep) {
    if (on && IsHisRide(v)) {
        bool open = false;
        for (const RideStand& s : g_his_rides.stand) open = open || (s.v == v && s.open);
        open = open || (RideIsLed(v) && RideSeatFree(v)) || ds2more::RideAsk(&ds2more::Rides::free, kSeat, v);
        if (!open || g_rides.dead) return InterlockedIncrement(&g_rides.no_board), false;
    }
    if (on && v) TakeWheel(v, false);
    return reinterpret_cast<bool (*)(BYTE*, void*, uint8_t, void*, uint8_t)>(g_rides.board.call_original)(v, rider, on, driver, keep);
}

inline void RidesTidy() {
    if (g_rides.tidied) return;
    g_rides.tidied = true, RideLeadStops();
    Guarded(&g_rides.tidy_dead, "his vehicles are taken out", [] { RidesTakenBack(g_my_rides, g_his_rides), RidesAllOut(g_his_rides), RideHomesAtOnce(); });
}
struct RideNames {
    volatile LONG dead = 0;
    LONG64 looked = 0;
    int given = 0, none = 0;
};
inline RideNames g_ride_names;
inline void RidesNamed(LONG64 now) {
    RideNames& n = g_ride_names;
    if (now - n.looked < g_echo.freq || !OwnersReady() || g_names.his[0].state != 2 || !g_names.his[0].text[0]) return;
    n.looked = now;
    for (const RideStand& s : g_his_rides.stand) {
        if (s.state != kRideStands || !RideAlive(s.v, s.weak) || Rd<int>(s.v, 0x498) != kRideKind || Rd<int>(s.v, kRideOwner)) continue;
        const RideRow* row = nullptr;
        for (const RideRow& r : g_his_rides.row)
            if (r.number && r.number == s.number) row = &r;
        char whose[kNameRoom] = {};
        const bool other = row && row->whose[0] && !row->whose[kNameRoom - 1] && CleanName(whose, row->whose);
        int handle = AccountFor(g_owners, other ? whose : g_names.his[0].text);
        if (!handle) { ++n.none; continue; }
        Call<void>(kAccountGive, static_cast<BYTE*>(s.v + kRideOwner), static_cast<const int*>(&handle));
        Call<void>(kAccountDrop, &handle), ++n.given;
    }
}
#ifdef DS2COOP_HIDDEN
inline volatile size_t g_audit_rides[2] = {};
#endif
inline void RidesStep(bool world) {
#ifdef DS2COOP_HIDDEN
    g_audit_rides[0] = reinterpret_cast<size_t>(g_his_rides.row), g_audit_rides[1] = sizeof(RideRow);
#endif
    if (!g_rides.on) return;
    if (!g_rides.dead) Guarded(&g_rides.dead, "the other player's vehicles", [&] {
        const SkyIn line = SkyInNow(world && g_echo.sam_model);
        const BYTE *const sam = static_cast<const BYTE*>(g_echo.sam_entity), *const co = Global(kAreaCoordinator);
        const bool calm = g_two_pcs && line.world && sam && !(g_echo.s.bits0 & kLeaveBits);
        RidesIn in = {};
        in.area = co && Rd<BYTE>(co, 0xA8) && !Rd<int>(co, 0x30) ? Rd<uint16_t>(co, 0x50) : 0xFFFF;
        in.tells = calm, in.plays = calm && line.open && in.area != 0xFFFF && g_leave.phase == LeavePhase::Idle;
        constexpr LONG64 away = 1ll << 13 | 1ll << 14 | 1ll << 24 | 1ll << 31;
        in.rests = g_two_pcs && line.world && sam && !calm && !(g_echo.s.bits0 & away) && line.open && in.area != 0xFFFF && g_leave.phase == LeavePhase::Idle;
        in.now = Clock(), in.my_ride = calm && IsRide(Rd<BYTE*>(sam, 0x80)) && !RidesAlong(Rd<BYTE*>(sam, 0x80)) ? Rd<BYTE*>(sam, 0x80) : nullptr, in.my_piece = -1;
        if (sam && line.world) memcpy(in.sam, sam + 0xE8, 24);
        for (int i = 0; in.my_ride && i < kPieces; ++i)
            if (const Piece& q = g_my_piece[i]; q.used && q.ride && q.source == in.my_ride) in.my_piece = q.id;
        for (const Piece& q : g_items.piece)
            if (q.used && q.ride && q.shown && in.copies < 4) memcpy(in.copy_at[in.copies], q.place, 24), memcpy(in.copy_turn[in.copies], reinterpret_cast<const BYTE*>(q.place) + 24, 36), in.copy[in.copies++] = q.id;
        in.mine = &g_my_rides, in.lends = g_two_pcs && line.open && g_leave.phase == LeavePhase::Idle;
        for (const RideStand& s : g_his_rides.stand)
            if (in.my_ride && s.v == in.my_ride && s.state == kRideStands) in.his_ride = s.number;
        if (g_two_pcs) RidesTell(g_my_rides, in);
        RideBothStep(g_my_rides, g_his_rides, in);
        RidesPlay(g_his_rides, in);
        if (g_two_pcs && line.world) RidesLend(g_my_rides, g_his_rides, in), Guarded(&g_ride_names.dead, "the name on his vehicle", [&] { RidesNamed(in.now); }), RideLikesStep(in.now);
        if (g_two_pcs) RideLeadStep(in), RideLifeStep(in.my_ride);
    });
    if (g_rides.dead) RidesTidy();
    if (kSeat == 1) Guarded(&ds2more::g_ride_homes_dead, "the way back of a vehicle that went along", [&] { RideHomesStep(world); });
}
inline void PrepareRides(NearPage& page) {
    static const struct { uint32_t at; BYTE n, bytes[20]; } known[] = {
        {kRideMake, 16, {0x48, 0x89, 0x5C, 0x24, 0x08, 0x48, 0x89, 0x74, 0x24, 0x10, 0x48, 0x89, 0x7C, 0x24, 0x18, 0x41}},
        {0x1F25D7C, 20, {0x48, 0x8B, 0xD6, 0x48, 0x8B, 0xCB, 0xE8, 0xF9, 0x2D, 0x04, 0x00, 0x45, 0x33, 0xC0, 0x48, 0x8B, 0xD3, 0xE8, 0x1E, 0xF7}},
        {0x1F5B3B0, 16, {0x40, 0x55, 0x56, 0x48, 0x83, 0xEC, 0x48, 0x8B, 0x42, 0x44, 0x48, 0x8B, 0xEA, 0x48, 0x89, 0x7C}},
        {0x1F5B3CD, 6, {0x89, 0x81, 0x98, 0x04, 0x00, 0x00}},
        {kRideRecord, 16, {0x48, 0x89, 0x5C, 0x24, 0x08, 0x57, 0x48, 0x81, 0xEC, 0xD0, 0x00, 0x00, 0x00, 0x48, 0x8B, 0xFA}},
        {0x1F68BC2, 8, {0xC5, 0xFA, 0x11, 0x83, 0x10, 0x09, 0x00, 0x00}},
        {kRideMove, 16, {0x48, 0x89, 0x5C, 0x24, 0x08, 0x48, 0x89, 0x74, 0x24, 0x10, 0x48, 0x89, 0x7C, 0x24, 0x18, 0x4C}},
        {0x1F68A42, 7, {0xF6, 0x87, 0x12, 0x05, 0x00, 0x00, 0x04}},
        {0x1F37E6F, 2, {0x0C, 0x02}}, {0x1F5BD15, 7, {0x80, 0x8B, 0x38, 0x0F, 0x00, 0x00, 0x02}},
        {0x1F68C68, 11, {0x0F, 0xB7, 0x47, 0x5E, 0x66, 0x89, 0x83, 0x10, 0x05, 0x00, 0x00}},
        {0x1F68C73, 10, {0x0F, 0xB6, 0x47, 0x62, 0x89, 0x83, 0x98, 0x04, 0x00, 0x00}},
        {0x1F68C26, 8, {0xC5, 0xFA, 0x11, 0x83, 0x68, 0x09, 0x00, 0x00}},
        {kRideSaved, 16, {0x40, 0x53, 0x48, 0x83, 0xEC, 0x20, 0x83, 0xB9, 0x90, 0x04, 0x00, 0x00, 0x03, 0x48, 0x8B, 0xD9}},
        {0x1F6859F, 14, {0x74, 0x0D, 0x83, 0xF9, 0x01, 0x74, 0x4C, 0x32, 0xC0, 0x48, 0x83, 0xC4, 0x20, 0x5B}},
        {kBoardCargo, 14, {0x48, 0x89, 0x5C, 0x24, 0x18, 0x48, 0x89, 0x6C, 0x24, 0x20, 0x56, 0x57, 0x41, 0x56}},
        {kRideBoard, 10, {0x48, 0x89, 0x5C, 0x24, 0x10, 0x48, 0x89, 0x6C, 0x24, 0x18}},
        {0x1F60F52, 8, {0x0F, 0xBA, 0xE2, 0x05, 0x0F, 0xB6, 0xC1, 0x40}},
        {0xC1AB95, 7, {0x83, 0x8B, 0xE8, 0x04, 0x00, 0x00, 0x20}},
        {0x1F5BCF0, 7, {0x83, 0x8B, 0x00, 0x05, 0x00, 0x00, 0x01}},
        {0x1F5BCFB, 7, {0xC6, 0x80, 0xBC, 0x00, 0x00, 0x00, 0x00}},
        {0x119B2E6, 7, {0x80, 0xB9, 0xBC, 0x00, 0x00, 0x00, 0x00}},
        {0x1F5DE1E, 12, {0x48, 0x8B, 0x03, 0x48, 0x8B, 0xCB, 0xFF, 0x90, 0xC8, 0x01, 0x00, 0x00}},
        {0x1F5DE31, 12, {0x45, 0x33, 0xC9, 0x45, 0x33, 0xC0, 0x48, 0x8B, 0xD3, 0xE8, 0x01, 0x8C}},
        {0x1F5BB36, 14, {0x48, 0x63, 0x82, 0x20, 0x79, 0x00, 0x00, 0x48, 0x69, 0xC8, 0x10, 0x01, 0x00, 0x00}},
        {0x1F25C1B, 6, {0x41, 0xB9, 0x40, 0x00, 0x00, 0x00}}, {0x1F25C13, 6, {0x41, 0xB9, 0x10, 0x00, 0x00, 0x00}},
        {0x1F5DCD2, 10, {0x81, 0x8F, 0xEC, 0x04, 0x00, 0x00, 0x80, 0x00, 0x00, 0x00}},
        {0x1F688CB, 8, {0x48, 0x63, 0x48, 0x30, 0x85, 0xC9, 0x7E, 0x24}}, {0x1F688D3, 7, {0x4C, 0x8B, 0x87, 0x08, 0x06, 0x00, 0x00}},
    };
    bool same = true;
    for (const auto& k : known) same = same && !memcmp(g_echo.base + k.at, k.bytes, k.n);
    g_rides.on = same && g_rides.saved.Prepare(page, g_echo.base + kRideSaved, reinterpret_cast<const void*>(&RideSavedHook), 6) &&
                 g_rides.board.Prepare(page, g_echo.base + kRideBoard, reinterpret_cast<const void*>(&RideBoardHook), 10) &&
                 g_rides.cargo.Prepare(page, g_echo.base + kBoardCargo, reinterpret_cast<const void*>(&BoardCargoHook), 5);
}
inline void OpenRides() {
    if (g_rides.on) g_rides.on = g_rides.saved.Enable() && g_rides.board.Enable() && g_rides.cargo.Enable();
}
inline void LogRides() {
    const RidesMine& m = g_my_rides;
    const RidesHis& h = g_his_rides;
    if (!g_log_now || !g_two_pcs) return;
    int rows = 0, up = 0;
    for (const RideRow& r : h.row) rows += r.number != 0;
    for (const RideStand& s : h.stand) up += s.state == kRideStands;
    g_log_now("vehicles: %s | mine: told %d times that one stands (%d while it still rolled), moved %d, special ones not told %d, no place in the list %d | the same one in both worlds: linked %d times, parted %d, back at its own place %d, left where it was %d, no room to remember the place %d%s", !g_rides.on ? "OFF (the game's code differs)" : g_rides.dead ? "OFF AFTER A FAULT" : "on",
              m.told, m.rolled, m.moved, m.special, m.pushed_out, h.both_made, h.both_parted, ds2more::g_homes_back, ds2more::g_homes_left, ds2more::g_homes_full, ds2more::g_ride_homes_dead ? " (THE WAY BACK IS OFF AFTER A FAULT)" : "");
    g_log_now("  his: in the list %d, stand here %d; made %d, taken out %d, stood anew %d, lost %d, no room %d, not made %d, nothing to make it from %d, refused %ld | getting in refused %ld, kept out of the save %ld, boards kept off the cargo list %ld | this PC's own vehicles: %d before the first, %d now",
              rows, up, h.made, h.taken, h.remade, h.lost, h.no_room, h.not_made, h.no_recipe, h.refused, g_rides.no_board, g_rides.no_save, g_rides.no_cargo, h.before, h.after);
    g_log_now("  whose: his name put on %d of his vehicles here, no account for it %d%s", g_ride_names.given, g_ride_names.none, g_ride_names.dead ? " (OFF AFTER A FAULT)" : "");
    LogRideLikes();
    g_log_now("  lending: my own ones near my Sam told %d | he drove off with one of mine %d times, it came back where he left it %d, where he was last seen on it %d, now %d; in use by me at that moment %d | I drove off with one of his %d times, his PC took it back %d, did not %d",
              m.near_ones, m.lent, m.back, m.back_seen, RidesLent(m), m.kept, h.borrowed, h.handed, h.not_taken);
    g_log_now("  the change: his picture held %d times, let go too early %d, he drove off without a picture %d, the picture came first %d, waited for my Sam %d and for a vehicle of this PC %d, moved here and put back %d; slowest to stand %.2f s, not awake in time %d, worst height off %.0f cm", h.held, h.held_long, h.no_copy, h.early, h.waited, h.blocked, h.put_back,
              h.slowest, h.late, h.off * 100);
}

}
