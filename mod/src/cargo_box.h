#pragma once

namespace ds2coop {

constexpr uint32_t kCargoInto = 0x1198A60;
constexpr int kBoxRows = 32;
constexpr double kBoxNear = 60, kBoxFar = 90, kBoxSame = 2;
constexpr BYTE kEnemyBox = 9, kPublicShelf = 28;

struct BoxSums { LONG told = 0, put_in = 0, no_box = 0, would_not = 0, taken = 0, given = 0, back = 0, full = 0; int now = 0, his = 0; };
inline BoxSums g_box;
inline bool g_box_on = false;

inline uint32_t BoxWord(const BYTE* slot) {
    const BYTE* const carrier = slot ? Rd<const BYTE*>(slot, 8) : nullptr;
    if (!carrier) return 0;
    const BYTE kind = carrier[0x10], type = slot[0];
    if (kind == kEnemyBox || ((kind == 7 || kind == 8 || kind == 16) && type == kPublicShelf)) return kind | static_cast<uint32_t>(type) << 8;
    return 0;
}
inline bool GoodBox(uint32_t box) {
    const uint32_t kind = box & 0xFF, type = box >> 8;
    return !box || (type < 0x40 && (kind == kEnemyBox || ((kind == 7 || kind == 8 || kind == 16) && type == kPublicShelf)));
}
inline bool BoxPlace(const BYTE* carrier, double* at) {
    const BYTE* const body = Rd<const BYTE*>(carrier, 0x58);
    if (!body) return false;
    memcpy(at, body + 0xE8, 24);
    return true;
}
inline BYTE* BoxAt(BYTE*, uint32_t box, const double* place) {
    BYTE* const m = Global(kBuildings);
    if (!m) return nullptr;
    BYTE* best = nullptr;
    double best2 = kBoxSame * kBoxSame;
    AcquireSRWLockShared(reinterpret_cast<SRWLOCK*>(m + 0x60));
    BYTE* const* const list = Rd<BYTE* const*>(m, 0x48);
    for (int i = 0, n = list ? Rd<int>(m, 0x30) : 0; i < n && i < 65536; ++i) {
        BYTE* const carrier = list[i] ? Rd<BYTE*>(list[i], 0x258) : nullptr;
        double at[3];
        if (!carrier || carrier[0x10] != (box & 0xFF) || !BoxPlace(carrier, at)) continue;
        if (const double d2 = Far2(at, place); d2 < best2) best = carrier, best2 = d2;
    }
    ReleaseSRWLockShared(reinterpret_cast<SRWLOCK*>(m + 0x60));
    return best;
}
inline bool InBox(const BYTE* p, uint32_t box, const double* place) {
    const BYTE* const slot = Rd<const BYTE*>(p, 0x98);
    double at[3];
    return box && slot && BoxWord(slot) == box && BoxPlace(Rd<const BYTE*>(slot, 8), at) && Far2(at, place) < kBoxSame * kBoxSame;
}
inline bool PutInBox(BYTE* m, BYTE* p, uint32_t box, const double* place) {
    BYTE* const carrier = BoxAt(m, box, place);
    if (!carrier) return ++g_box.no_box, false;
    if (Rd<void*>(p, 0x98) && !TakePieceOut(p)) return ++g_box.would_not, false;
    Call<uint8_t>(kCargoInto, carrier, p, static_cast<uint8_t>(box >> 8), uint8_t{1});
    return InBox(p, box, place) ? (++g_box.put_in, true) : (++g_box.would_not, false);
}
inline void FindBoxed(Ground& g, Ledger& l, BYTE* m, const GroundIn& in, uint16_t area) {
    if (!g_box_on || !in.on) return;
    int rows = 0;
    for (const Drop& d : g.mine) rows += d.state && d.box;
    g_box.now = rows;
    for (int i = 0; i < l.knowns; ++i) {
        const LedgerEntry& e = l.entry[l.known[i]];
        if (!e.id || (e.kind != kOnShelf && e.kind != kElsewhere) || e.stand_in || e.used || (e.order && !OfTakenOrder(e)) || !e.name.number || !e.slot || GateHolds(e.id)) continue;
        if (!(NearBoth(e.at, in) < kBoxNear * kBoxNear)) continue;
        Drop* free = nullptr;
        bool known = false;
        for (Drop& x : g.mine) {
            if (x.state && x.id == e.id) { known = true; break; }
            if (!x.state && !free) free = &x;
        }
        if (known) continue;
        const BYTE* const p = CargoPiece(m, e.id);
        const BYTE* const slot = p ? Rd<const BYTE*>(p, 0x98) : nullptr;
        const uint32_t box = BoxWord(slot);
        double at[3];
        if (!box || Rd<uint16_t>(p, 0x80) != area || !MayBeTold(p) || !BoxPlace(Rd<const BYTE*>(slot, 8), at) || !(NearBoth(at, in) < kBoxNear * kBoxNear)) continue;
        if (rows >= kBoxRows || !free) { ++g_box.full; return; }
        Drop& d = *free;
        d = {}, d.id = e.id, d.number = e.name.number, d.at = in.now;
        d.order = e.order;
        ReadDrop(d, p), memcpy(d.place, at, 24), memcpy(d.last, at, 24);
        d.box = box, d.born = d.change = NextChange(g);
        d.owner = e.owner == kCargoMine ? kDropOfTeller : e.owner ? kDropOfHearer : kDropOfNobody;
        if (!GoodDrop(d)) { d = {}; continue; }
        d.state = 2, ++rows, ++g_box.told;
    }
}
inline void PrepareBox() {
    static const BYTE into[] = {0x48, 0x89, 0x5C, 0x24, 0x08, 0x57, 0x48, 0x83, 0xEC, 0x20, 0x48, 0x8B, 0xFA, 0x41, 0x0F, 0xB6, 0xD9, 0x41, 0x0F, 0xB6, 0xD0};
    g_box_on = g_ground.on && !memcmp(g_echo.base + kCargoInto, into, sizeof(into));
}
inline void LogBox() {
    const BoxSums& b = g_box;
    g_log_now("cargo boxes%s: told %ld, now %d of %d, no room %ld | put into my box %ld, no such box here %ld, would not go in %ld | his taken by me %ld, put into a box by me %ld, mine put into a box by him %ld", g_box_on ? "" : " (OFF)", b.told, b.now, kBoxRows, b.full, b.put_in, b.no_box,
              b.would_not, b.taken, b.given, b.back);
}

}
