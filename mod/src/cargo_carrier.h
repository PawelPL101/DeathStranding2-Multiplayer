#pragma once

constexpr int kCarriers = 3, kCarried = 40, kFlyingCarrier = 8, kCartSlots = 4;
constexpr int kCarriersHere = 12;
constexpr double kCarrierFar = 120;
struct CarrierLoad { BYTE* body; const BYTE* piece; uint64_t id; };
struct Carriers {
    CarrierLoad own[kCarriers] = {}, on[kCarried] = {}, here[kCarriersHere] = {};
    int owns = 0, ons = 0, heres = 0;
    LONG doubles = 0;
    LONG64 looked = 0, since = 0;
    LONG shown = 0, loads = 0, unseen = 0;
    volatile LONG dead = 0;
};
inline Carriers g_carriers;
inline bool CarrierOfMine(uint64_t id);
inline bool CarrierOfNobody(uint64_t id);

inline void FindCarriers(Carriers& c, const BYTE* sam) {
    const BYTE *const manager = Rd<const BYTE*>(g_echo.base, kCargoManager), *const first = manager ? Rd<const BYTE*>(manager, 0x38) : nullptr;
    const int n = first ? Rd<int>(manager, 0x30) : 0;
    c.owns = c.ons = c.heres = 0;
    if (n <= 0 || n > kPlacesMost) return;
    const auto body = [&](const BYTE* p) { BYTE* const part = Rd<BYTE*>(p, 0xF8); return part ? part - 0x20 : nullptr; };
    const auto alive = [&](const BYTE* p) { return p[0x83] && p[0x83] != 3 && Rd<uint64_t>(p, 0x18) != ~0ull && Rd<const BYTE*>(p, 0x38); };
    for (int i = 0; i < 2 * n && (c.owns < kCarriers || i < n); ++i) {
        const BYTE* const p = first + static_cast<size_t>(i % n) * kPlaceBytes;
        if (!alive(p) || Rd<const BYTE*>(p, 0x38)[0x49] != kFlyingCarrier || Rd<void*>(p, 0x98) || !body(p)) continue;
        const uint64_t id = Rd<uint64_t>(p, 0x18);
        if (Far2(reinterpret_cast<const double*>(p + 0x40), reinterpret_cast<const double*>(sam + 0xE8)) > kCarrierFar * kCarrierFar) continue;
        if (i < n && c.heres < kCarriersHere && CarrierOfNobody(id)) c.here[c.heres++] = {body(p), p, id};
        if (c.owns >= kCarriers || !(i < n ? CarrierOfMine(id) : CarrierOfNobody(id))) continue;
        c.own[c.owns++] = {body(p), p, id};
    }
    for (int i = 0; c.owns && i < n && c.ons < kCarried; ++i) {
        const BYTE* const p = first + static_cast<size_t>(i) * kPlaceBytes;
        const BYTE* const slot = alive(p) ? Rd<const BYTE*>(p, 0x98) : nullptr;
        const BYTE* const carrier = slot ? Rd<const BYTE*>(slot, 8) : nullptr;
        if (!carrier || carrier[0x10] != kCartSlots || !body(p)) continue;
        bool near_one = false;
        for (int k = 0; k < c.owns; ++k) near_one = near_one || Far2(reinterpret_cast<const double*>(p + 0x40), reinterpret_cast<const double*>(c.own[k].body + 0xE8)) < 3 * 3;
        if (near_one) c.on[c.ons++] = {body(p), p, Rd<uint64_t>(p, 0x18)};
    }
}
inline bool CarrierStandsHere(const BYTE* place, int joints) {
    Carriers& c = g_carriers;
    for (int i = 0; !c.dead && i < c.heres; ++i) {
        const CarrierLoad& x = c.here[i];
        if (!SamePiece(x.piece, x.id, x.body) || Far2(reinterpret_cast<const double*>(place), reinterpret_cast<const double*>(x.body + 0xE8)) > 0.6 * 0.6) continue;
        BYTE* const m = ModelOf(x.body);
        if (m && JointCount(PoseOf(m)) == joints) return ++c.doubles, true;
    }
    return false;
}
inline void RecordCarriers(Frame* f, BYTE* sam) {
    Carriers& c = g_carriers;
    CargoLook& look = g_cargo_look;
    Guarded(&c.dead, "floating carriers", [&] {
        if (!c.since) c.since = f->qpc;
        if (f->qpc - c.looked > g_echo.freq / 10) c.looked = f->qpc, FindCarriers(c, sam);
        const auto take = [&](const CarrierLoad& x) {
            if (!SamePiece(x.piece, x.id, x.body) || !InWorld(x.body) || f->items >= kPieces - kCargoSpare) return false;
            look.now = x.body;
            const int own = RecordItem(f, sam, x.body, nullptr, c.since);
            look.now = nullptr;
            if (own == kNobody) return ++c.unseen, false;
            int left = 16;
            for (BYTE* k = Rd<BYTE*>(x.body, 0x88); k && left-- > 0; k = Rd<BYTE*>(k, 0x90))
                if (Rd<BYTE*>(k, 0) == g_echo.base + kCoverVtable) RecordLayer(f, k, own);
            return true;
        };
        c.shown = c.loads = 0;
        for (int i = 0; i < c.owns; ++i) c.shown += take(c.own[i]);
        for (int i = 0; i < c.ons; ++i) c.loads += take(c.on[i]);
    });
    look.now = nullptr;
}
