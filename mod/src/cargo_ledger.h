#pragma once

namespace ds2coop {

constexpr uint32_t kCargoBusy = 0x11CA860;
constexpr uint32_t kCargoLock = 0x36738;
constexpr BYTE kReservedSlot = 57;
constexpr int kLedgerSlice = 256;
constexpr BYTE kNobodys = 0, kCargoMine = 1;

enum CargoAt : BYTE { kOnGround, kOnPlayer, kOnVehicle, kOnShelf, kCargoParked, kElsewhere, kCargoAts };
struct CargoName {
    BYTE whose;
    uint32_t number;
};
struct CargoAlias {
    uint64_t id;
    CargoName name;
    BYTE owner;
};
struct LedgerEntry {
    uint64_t id;
    CargoName name;
    const BYTE* slot;
    double at[3];
    float wear[2];
    uint32_t hash;
    int next;
    LONG pass;
    CargoAt kind;
    BYTE missed;
    BYTE owner;
    bool order, twin;
    bool stand_in;
    bool put_down;
    bool used;
    BYTE sort;
    bool uid_gone;
    uint32_t uid;
};
inline bool OfTakenOrder(const LedgerEntry& e) { return (e.sort >= 1 && e.sort <= 4) || e.sort == 17 || e.sort == 18; }
struct LedgerIn {
    bool world, title;
};
struct LedgerSums {
    LONG passes = 0, twice = 0, reused = 0, fresh = 0, gone = 0, moved = 0, rolled = 0, worn = 0, listed_twice = 0, misplaced = 0, worlds = 0, taken = 0;
    LONG busy = 0, menu = 0, locked = 0, no_room = 0;
    LONG64 cost = 0, worst = 0, steps = 0;
};
struct Ledger {
    LedgerEntry* entry = nullptr;
    CargoAlias* alias = nullptr;
    int* first = nullptr;
    int *known = nullptr, knowns = 0;
    const BYTE* manager = nullptr;
    int64_t given = 0;
    uint32_t next = 0;
    int at = 0;
    int pieces = 0, of_orders = 0, stand_ins = 0, of_nobody = 0, at_kind[kCargoAts] = {}, twins = 0, his_first = 0;
    int now_orders = 0, now_stand_ins = 0, now_nobody = 0, now_kind[kCargoAts] = {}, now_first = 0;
    LedgerSums sum;
    bool on = false;
    volatile LONG dead = 0;
};
constexpr int kLedgerNames = 4096;
inline Ledger g_ledger;

inline int NameSpot(const CargoName& n) { return static_cast<int>((n.number * 31u + n.whose * 977u) % kLedgerNames); }
inline bool SameName(const CargoName& a, const CargoName& b) { return a.number == b.number && a.whose == b.whose; }
inline void TakeName(Ledger& l, int place) {
    LedgerEntry& e = l.entry[place];
    if (!e.name.number) return;
    int* at = &l.first[NameSpot(e.name)];
    while (*at && *at != place + 1) at = &l.entry[*at - 1].next;
    if (*at) *at = e.next;
    e.next = 0;
    if (e.twin) return void((--l.twins, e.twin = false));
    for (int k = l.first[NameSpot(e.name)]; k; k = l.entry[k - 1].next)
        if (LedgerEntry& o = l.entry[k - 1]; o.twin && SameName(o.name, e.name)) return void((--l.twins, o.twin = false));
}
inline void GiveName(Ledger& l, int place, const CargoName& name) {
    LedgerEntry& e = l.entry[place];
    e.name = name, e.next = 0;
    if (!name.number) return;
    int& first = l.first[NameSpot(name)];
    for (int k = first; k; k = l.entry[k - 1].next) {
        const LedgerEntry& o = l.entry[k - 1];
        if (!SameName(o.name, name)) continue;
        e.twin = true, ++l.twins;
        if (++l.sum.twice <= 12)
            Event("cargo list: ALARM: piece %u of player %d (1: here; item %08X) is IN TWO PLACES: place %d (%d) and place %d (%d)", name.number, name.whose, e.hash, k - 1, o.kind, place, e.kind);
        break;
    }
    e.next = first, first = place + 1;
}
inline LedgerEntry* EntryOf(Ledger& l, uint64_t id) {
    LedgerEntry* const e = l.entry ? &l.entry[GatePlace(id)] : nullptr;
    return e && id && e->id == id ? e : nullptr;
}
inline CargoName CargoNameOf(Ledger& l, uint64_t id) {
    const LedgerEntry* const e = EntryOf(l, id);
    return e ? e->name : CargoName{};
}
inline LedgerEntry* EntryNamed(Ledger& l, const CargoName& name) {
    for (int k = l.first && name.number ? l.first[NameSpot(name)] : 0; k; k = l.entry[k - 1].next)
        if (SameName(l.entry[k - 1].name, name)) return &l.entry[k - 1];
    return nullptr;
}
inline BYTE FirstOwner(Ledger& l, uint64_t id, BYTE who) {
    LedgerEntry* const e = EntryOf(l, id);
    if (!e) return kNobodys;
    if (!e->owner && who) e->owner = who, ++l.sum.taken;
    return e->owner;
}
inline bool NameCargo(Ledger& l, uint64_t id, const CargoName& name, BYTE owner) {
    if (!l.alias || !id || id == ~0ull) return false;
    l.alias[GatePlace(id)] = {id, name, owner};
    if (LedgerEntry* const e = EntryOf(l, id)) TakeName(l, GatePlace(id)), GiveName(l, GatePlace(id), name), e->owner = owner, e->stand_in = true;
    return true;
}
inline void ForgetLedger(Ledger& l) {
    if (l.entry) memset(static_cast<void*>(l.entry), 0, sizeof(LedgerEntry) * kPlacesMost);
    if (l.alias) memset(static_cast<void*>(l.alias), 0, sizeof(CargoAlias) * kPlacesMost);
    if (l.first) memset(l.first, 0, sizeof(int) * kLedgerNames);
    l.knowns = l.at = 0, l.manager = nullptr, l.given = 0;
    l.pieces = l.of_orders = l.stand_ins = l.of_nobody = l.twins = l.now_orders = l.now_stand_ins = l.now_nobody = l.his_first = l.now_first = 0;
    memset(l.at_kind, 0, sizeof(l.at_kind)), memset(l.now_kind, 0, sizeof(l.now_kind));
}

inline bool CarrierOfMine(uint64_t id) {
    const LedgerEntry* const e = g_ledger.entry ? EntryOf(g_ledger, id) : nullptr;
    return e && !e->stand_in && e->owner == kCargoMine;
}
inline bool CarrierOfNobody(uint64_t id) {
    const LedgerEntry* const e = EntryOf(g_ledger, id);
    return e && !e->stand_in && e->owner != kCargoMine;
}
inline CargoAt CargoPlaceOf(const BYTE* slot) {
    const BYTE* const carrier = slot ? Rd<const BYTE*>(slot, 8) : nullptr;
    if (!carrier) return slot ? kElsewhere : kOnGround;
    switch (carrier[0x10]) {
    case 15: return kOnGround;
    case 1: case 19: return kOnPlayer;
    case 4: case 5: case 6: return kOnVehicle;
    case 17: return slot[0] == kReservedSlot ? kCargoParked : kOnShelf;
    case 7: case 8: case 16: case 20: case 21: case 23: case 24: case 28: return kOnShelf;
    default: return kElsewhere;
    }
}
inline void LookAtPiece(Ledger& l, const BYTE* p, const BYTE* places, int count) {
    const uint64_t id = Rd<uint64_t>(p, 0x18);
    const BYTE state = p[0x83];
    if (!state || state == 3 || id == ~0ull || p < places) return;
    const int place = static_cast<int>((p - places) / kPlaceBytes);
    if (place >= count) return;
    if (GatePlace(id) != place) return void(++l.sum.misplaced);
    LedgerEntry& e = l.entry[place];
    if (e.id == id && e.pass == l.sum.passes + 1) return void(++l.sum.listed_twice);
    const BYTE* const slot = Rd<const BYTE*>(p, 0x98);
    const CargoAt kind = CargoPlaceOf(slot);
    double at[3];
    float wear[2];
    memcpy(at, p + 0x40, 24), memcpy(wear, p + 0x84, 8);
    if (e.id != id) {
        if (e.id) TakeName(l, place), ++l.sum.reused, ++l.sum.gone;
        else l.known[l.knowns++] = place;
        const BYTE* const item = Rd<const BYTE*>(p, 0x38);
        const uint64_t order = Rd<uint64_t>(p, 0x28);
        e = {};
        e.id = id, e.hash = item ? Rd<uint32_t>(item, 0x44) : 0, e.kind = kind;
        e.order = (order & 0x1FFFFFFF) && (order >> 32 & 0x3F);
        e.sort = e.order ? static_cast<BYTE>(order >> 32 & 0x3F) : BYTE{0};
        ++l.sum.fresh;
        const CargoAlias& a = l.alias[place];
        e.stand_in = a.id == id || GateHolds(id) || ds2more::CargoOfAnother(kSeat, id);
        if (a.id == id) GiveName(l, place, a.name), e.owner = a.owner;
        else if (!e.stand_in) GiveName(l, place, {kCargoMine, ++l.next});
        if (!e.stand_in && (e.order || kind == kOnPlayer || (Rd<uint32_t>(p, 0xE8) >> 8 & 3))) e.owner = kCargoMine;
    } else {
        const double x = at[0] - e.at[0], y = at[1] - e.at[1], z = at[2] - e.at[2];
        if (kind != e.kind || slot != e.slot) ++l.sum.moved;
        else if (!slot && x * x + y * y + z * z > 0.05 * 0.05) ++l.sum.rolled;
        if (memcmp(wear, e.wear, 8)) ++l.sum.worn;
        if (!e.owner && !e.stand_in && kind != e.kind && (kind == kOnPlayer || kind == kOnVehicle || e.kind == kOnShelf)) e.owner = kCargoMine, ++l.sum.taken;
        if (kind != e.kind) e.put_down = kind == kOnGround && (e.kind == kOnPlayer || e.kind == kOnVehicle || e.kind == kCargoParked || e.kind == kOnShelf || (e.kind == kElsewhere && e.owner == kCargoMine));
    }
    e.slot = slot, e.kind = kind, e.pass = l.sum.passes + 1, e.missed = 0;
    memcpy(e.at, at, 24), memcpy(e.wear, wear, 8);
    ++l.now_kind[kind], l.now_orders += e.order, l.now_stand_ins += e.stand_in, l.now_nobody += !e.owner, l.now_first += !e.stand_in && e.owner > kCargoMine;
}
inline void EndPass(Ledger& l) {
    const LONG pass = ++l.sum.passes;
    int kept = 0;
    for (int i = 0; i < l.knowns; ++i) {
        const int place = l.known[i];
        LedgerEntry& e = l.entry[place];
        if (e.pass != pass && ++e.missed > 1) {
            TakeName(l, place), ++l.sum.gone, e = {};
            continue;
        }
        l.known[kept++] = place;
    }
    l.knowns = kept, l.at = 0;
    l.pieces = 0, l.of_orders = l.now_orders, l.stand_ins = l.now_stand_ins, l.of_nobody = l.now_nobody, l.his_first = l.now_first, l.now_orders = l.now_stand_ins = l.now_nobody = l.now_first = 0;
    for (int k = 0; k < kCargoAts; ++k) l.pieces += l.at_kind[k] = l.now_kind[k], l.now_kind[k] = 0;
}
inline void LedgerAgain(Ledger& l) {
    if (!l.at) return;
    for (int i = 0; i < l.knowns; ++i)
        if (LedgerEntry& e = l.entry[l.known[i]]; e.pass == l.sum.passes + 1) e.pass = l.sum.passes;
    l.at = 0, l.now_orders = l.now_stand_ins = l.now_nobody = l.now_first = 0, memset(l.now_kind, 0, sizeof(l.now_kind));
}
inline bool LedgerRoom(Ledger& l) {
    const auto room = [](size_t bytes) { return VirtualAlloc(nullptr, bytes, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE); };
    if (!l.entry) l.entry = static_cast<LedgerEntry*>(room(sizeof(LedgerEntry) * kPlacesMost));
    if (!l.alias) l.alias = static_cast<CargoAlias*>(room(sizeof(CargoAlias) * kPlacesMost));
    if (!l.first) l.first = static_cast<int*>(room(sizeof(int) * kLedgerNames));
    if (!l.known) l.known = static_cast<int*>(room(sizeof(int) * kPlacesMost));
    return l.entry && l.alias && l.first && l.known;
}
inline void LedgerWalk(Ledger& l, const BYTE* m, SRWLOCK* lock, bool* over) {
    __try {
        const BYTE* const places = Rd<const BYTE*>(m, 0x38);
        const BYTE* const* const live = Rd<const BYTE* const*>(m, 0x68);
        const int count = Rd<int>(m, 0x30), n = Rd<int>(m, 0x60);
        const int end = l.at + kLedgerSlice < n ? l.at + kLedgerSlice : n;
        for (; places && live && count <= kPlacesMost && l.at < end; ++l.at)
            if (const BYTE* const p = live[l.at]) LookAtPiece(l, p, places, count);
        *over = l.at >= n;
    } __finally {
        ReleaseSRWLockShared(lock);
    }
}
inline void LedgerStep(Ledger& l, const LedgerIn& in) {
    BYTE* const m = Global(kCargoManager);
    if (in.title) return void((l.manager ? ForgetLedger(l) : void()));
    if (!in.world || !m || !LedgerRoom(l)) return LedgerAgain(l);
    const LONG64 t0 = Now();
    if (Call<uint8_t>(kCargoBusy, m)) return ++l.sum.busy, LedgerAgain(l);
    if (Rd<int>(m, 0x24550) > 0) return ++l.sum.menu, LedgerAgain(l);
    if (Rd<int>(m, 0x30) > kPlacesMost) return void(++l.sum.no_room);
    const int64_t given = Rd<int64_t>(m, 0x242C0);
    if (m != l.manager || given < l.given) ForgetLedger(l), l.manager = m, ++l.sum.worlds;
    l.given = given;
    auto* const lock = reinterpret_cast<SRWLOCK*>(m + kCargoLock);
    if (!TryAcquireSRWLockShared(lock)) return void(++l.sum.locked);
    bool over = false;
    LedgerWalk(l, m, lock, &over);
    if (over) EndPass(l);
    const LONG64 took = Now() - t0;
    l.sum.cost += took, l.sum.worst = took > l.sum.worst ? took : l.sum.worst, ++l.sum.steps;
}
inline void LedgerStep(bool world) {
    if (!g_ledger.on) return;
    LedgerIn in = {};
    in.world = world && g_echo.sam_model && !(g_echo.s.bits0 & kLeaveBits) && g_leave.phase == LeavePhase::Idle, in.title = g_echo.on_title;
    Guarded(&g_ledger.dead, "the cargo list", [&] { LedgerStep(g_ledger, in); });
}
inline void PrepareLedger() {
    static const struct { uint32_t at; BYTE n, bytes[27]; } known[] = {
        {0x11CA860, 16, {0x40, 0x53, 0x48, 0x83, 0xEC, 0x20, 0x48, 0x8B, 0x05, 0xFB, 0xC0, 0x09, 0x05, 0x48, 0x8B, 0xD9}},
        {0x11E9D04, 12, {0x48, 0x8B, 0x3B, 0x48, 0x8B, 0xCF, 0xFF, 0x15, 0x08, 0xD7, 0xA2, 0x01}},
        {0x11D6D20, 7, {0x48, 0x8D, 0x91, 0x38, 0x67, 0x03, 0x00}},
        {0x11D6D3A, 23, {0x48, 0x8B, 0xC2, 0x48, 0xC1, 0xF8, 0x29, 0x25, 0xFF, 0x7F, 0x00, 0x00, 0x48, 0x69, 0xD8, 0x60, 0x01, 0x00, 0x00, 0x48, 0x03, 0x5F, 0x38}},
        {0x11D6D58, 14, {0x84, 0xC0, 0x74, 0x58, 0x3C, 0x03, 0x74, 0x54, 0x48, 0x39, 0x53, 0x18, 0x75, 0x4E}},
        {0x11C5D3C, 9, {0x8B, 0x18, 0x48, 0xC1, 0xE3, 0x29, 0x48, 0x0B, 0x1F}},
        {0x11C60AA, 6, {0x8B, 0x87, 0x50, 0x45, 0x02, 0x00}},
        {0x122EB7A, 5, {0x48, 0x8B, 0x49, 0x08, 0xE8}},
        {0x11C8CB4, 4, {0x49, 0x8D, 0x4D, 0x60}},
    };
    bool same = true;
    for (const auto& k : known) same = same && !memcmp(g_echo.base + k.at, k.bytes, k.n);
    g_ledger.on = same;
}
inline void LogLedger() {
    const Ledger& l = g_ledger;
    const LedgerSums& s = l.sum;
    const double us = 1e6 / static_cast<double>(g_echo.freq);
    g_log_now("cargo list%s%s: pieces %d (ground %d, player %d, vehicle %d, shelf %d, parked %d, elsewhere %d; of orders %d, nobody had yet %d, of another player %d, mine that he had first %d), IN TWO PLACES now %d, ever %ld (listed twice %ld, at a wrong place %ld), places reused %ld | "
              "came %ld, gone %ld, moved %ld, rolled %ld, damaged or mended %ld, got their first owner %ld | whole passes %ld, worlds %ld, not looked: game busy %ld, cargo menu %ld, list in use %ld, no room %ld | cost %.0f us on average, %.0f at worst",
              l.on ? "" : " (OFF, DIFFERENT CODE)", l.dead ? " (OFF AFTER A FAULT)" : "", l.pieces, l.at_kind[kOnGround], l.at_kind[kOnPlayer], l.at_kind[kOnVehicle], l.at_kind[kOnShelf], l.at_kind[kCargoParked], l.at_kind[kElsewhere],
              l.of_orders, l.of_nobody, l.stand_ins, l.his_first, l.twins, s.twice, s.listed_twice, s.misplaced, s.reused, s.fresh, s.gone, s.moved, s.rolled, s.worn, s.taken, s.passes, s.worlds, s.busy, s.menu, s.locked, s.no_room,
              s.steps ? static_cast<double>(s.cost) * us / static_cast<double>(s.steps) : 0.0, static_cast<double>(s.worst) * us);
}

}
