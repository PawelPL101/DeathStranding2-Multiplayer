#pragma once

namespace ds2coop {

constexpr uint32_t kCargoPark = 0x11C7570;
constexpr uint32_t kCargoSlotList = 0x1198FD0;
constexpr BYTE kWarehouse = 17;
constexpr double kNearMe = 100;
constexpr int kNotHeard = 3;

inline bool InPark(const BYTE* p) {
    const BYTE* const slot = Rd<const BYTE*>(p, 0x98);
    return slot && CargoPlaceOf(slot) == kCargoParked;
}
inline bool ParkIsThere(BYTE* m) {
    BYTE* const* const carrier = Rd<BYTE* const*>(m, 0x24270);
    for (int i = 0, n = carrier ? Rd<int>(m, 0x24268) : 0; i < n; ++i)
        if (carrier[i][0x10] == kWarehouse) return Call<void*>(kCargoSlotList, carrier[i], kReservedSlot) != nullptr;
    return false;
}
inline bool LostGoes(const Drop& d, const GroundIn& in);
inline void FindLost(Ground& g, Ledger& l, BYTE* m, const GroundIn& in);
inline void CargoLostStep(Ground& g, Ledger& l, BYTE* m, const GroundIn& in, uint16_t area);
inline void ForgetLost(Lost& x);
inline void LostHisGone(Lost& l);
inline bool NearMe(const double* at, const GroundIn& in) { return in.sam && Far2(at, in.sam) < kNearMe * kNearMe; }
inline bool ParkIt(Ground& g, BYTE* m, int i, Drop& d, BYTE* p) {
    if (!CargoGateReady() || !ParkIsThere(m)) return ++g.sum.no_park, false;
    if (Rd<void*>(p, 0x98) && !InPark(p) && !TakePieceOut(p)) return ++g.sum.not_out, false;
    ParkNote(i, d.id, d.place, d.turn);
    Call<void>(kCargoPark, m, p);
    if (InPark(p)) return true;
    ParkNote(i, 0, nullptr, nullptr);
    return ++g.sum.no_park, false;
}
inline bool Unpark(Ground& g, int i, Drop& d, BYTE* p, const double* place, const float* turn, uint16_t area, const GroundIn& in) {
    if (in.now < d.at) return false;
    if (!TakePieceOut(p)) return d.at = in.now + g_echo.freq, ++g.sum.not_out, false;
    if (Rd<uint16_t>(p, 0x80) != area) Call<void>(kCargoArea, p, area);
    PutPieceAt(p, place, turn);
    ParkNote(i, 0, nullptr, nullptr);
    memcpy(d.place, place, 24), memcpy(d.turn, turn, 36), memcpy(d.last, place, 24);
    d.area = area, d.held = 0, d.change = NextChange(g), d.at = in.now;
    return true;
}
inline bool AtFeet(const double* place, uint16_t its_area, int i, const GroundIn& in, uint16_t area, double* to);
inline bool BringBack(Ground& g, int i, Drop& d, BYTE* p, const GroundIn& in, uint16_t area) {
    if (!in.sam || area == 0xFFFF || (g_items.my_ride && !(d.area == area && NearMe(d.place, in)))) return false;
    if (d.box) {
        BYTE* const m = Global(kCargoManager);
        if (m && BoxAt(m, d.box, d.place) && PutInBox(m, p, d.box, d.place)) {
            if (d.wears) PutState(p, d.worn, d.worn[2]), memcpy(d.wear, p + 0x84, 12), d.wears = false;
            ParkNote(i, 0, nullptr, nullptr);
            return d.held = 0, d.change = NextChange(g), d.at = in.now, ++g.sum.back, ++d.moves, true;
        }
        d.box = 0;
    }
    double place[3];
    const bool here = !AtFeet(d.place, d.area, i, in, area, place);
    float turn[9];
    memcpy(turn, d.turn, 36);
    if (!Unpark(g, i, d, p, place, turn, area, in)) return false;
    if (d.wears) PutState(p, d.worn, d.worn[2]), memcpy(d.wear, p + 0x84, 12), d.wears = false;
    return ++g.sum.back, ++(here ? g.sum.back_here : g.sum.back_feet), ++d.moves, true;
}
constexpr double kLaidOff = 1.9, kLaidMore = 0.9;
constexpr int kLaidRing = 8, kLaidSpots = 24;
struct LaidBeside { double at[3]; LONG64 when; };
inline LaidBeside g_beside[kDrops] = {};
inline int g_beside_n = 0;
inline bool SpotBeside(const double* sam, int k, double* to) {
    const int ring = k / kLaidRing;
    const double turn = k * (2 * 3.14159265 / kLaidRing) + ring * 0.4, off = kLaidOff + kLaidMore * ring;
    const double x = sam[0] + off * cos(turn), y = sam[1] + off * sin(turn);
    to[0] = x, to[1] = y, to[2] = sam[2] + 0.3;
    if (!g_feet.body_ray) return true;
    double hit[3];
    float n[3];
    const double chest[3] = {sam[0], sam[1], sam[2] + 1}, there[3] = {x + 0.5 * cos(turn), y + 0.5 * sin(turn), sam[2] + 1};
    if (g_feet.body_ray(chest, there, hit, n)) return false;
    const double top[3] = {x, y, sam[2] + 1}, low[3] = {x, y, sam[2] - 1.5};
    if (!g_feet.body_ray(top, low, hit, n) || !(n[2] > 0.75f) || !(fabs(hit[2] - sam[2]) < 0.8)) return false;
    return to[2] = hit[2] + 0.25, true;
}
inline bool AtFeet(const double* place, uint16_t its_area, int i, const GroundIn& in, uint16_t area, double* to) {
    memcpy(to, place, 24);
    if (its_area == area && NearMe(place, in)) return false;
    const LONG64 lately = in.now - g_echo.freq * 20;
    for (int k = 0; k < kLaidSpots; ++k) {
        if (!SpotBeside(in.sam, k, to)) continue;
        bool taken = false;
        for (const LaidBeside& b : g_beside) taken = taken || (b.when > lately && Far2(b.at, to) < 0.95 * 0.95);
        if (taken) continue;
        LaidBeside& b = g_beside[g_beside_n++ % kDrops];
        return memcpy(b.at, to, 24), b.when = in.now, true;
    }
    const double turn = i * 0.8, off = kLaidOff + 0.1 * (i / 8);
    return to[0] = in.sam[0] + off * cos(turn), to[1] = in.sam[1] + off * sin(turn), to[2] = in.sam[2] + 0.4, true;
}
inline bool UsedUp(Ground& g, Ledger& l, BYTE* m, int i, Drop& d, BYTE* p, const GroundIn& in, uint16_t area) {
    if (d.hash == kBodyBag) {
        BagIsUsedUp(static_cast<uint32_t>(d.variation));
        ParkNote(i, 0, nullptr, nullptr), Discard(g, d.id), d = {}, ++g.sum.used;
        return true;
    }
    if (d.order) {
        if (InPark(p) && !BringBack(g, i, d, p, in, area)) return false;
        ParkNote(i, 0, nullptr, nullptr), d = {}, ++g.sum.orders;
        return true;
    }
    DropUsed* free = nullptr;
    int k = 0;
    for (; k < kUseds && !free; ++k)
        if (!g.used[k].id) free = &g.used[k];
    if (free && !InPark(p) && !ParkIt(g, m, i, d, p)) free = nullptr;
    if (!free && InPark(p) && !BringBack(g, i, d, p, in, area)) return false;
    FirstOwner(l, d.id, kCargoMine + 1);
    if (LedgerEntry* const e = EntryOf(l, d.id)) e->used = true;
    ++g.sum.used;
    if (free) {
        *free = {d.id, {}, {}, d.area, {d.worn[0], d.worn[1], d.worn[2]}, d.wears, 0};
        memcpy(free->place, d.place, 24), memcpy(free->turn, d.turn, 36);
        ParkNote(kParkDrops + kAsides + k - 1, d.id, d.place, d.turn), ++g.sum.used_kept;
    }
    ParkNote(i, 0, nullptr, nullptr), d = {};
    return true;
}
inline void KeepUsed(Ground& g, BYTE* m, int k, const GroundIn& in, uint16_t area) {
    DropUsed& u = g.used[k];
    const int note = kParkDrops + kAsides + k;
    BYTE* const p = CargoPiece(m, u.id);
    if (!p || !InPark(p)) return ParkNote(note, 0, nullptr, nullptr), void(u = {});
    if (in.on || in.now < u.at || !in.sam || area == 0xFFFF || (g_items.my_ride && !(u.area == area && NearMe(u.place, in)))) return;
    if (!TakePieceOut(p)) return u.at = in.now + g_echo.freq, void(++g.sum.not_out);
    double place[3];
    AtFeet(u.place, u.area, k, in, area, place);
    if (Rd<uint16_t>(p, 0x80) != area) Call<void>(kCargoArea, p, area);
    PutPieceAt(p, place, u.turn);
    if (u.wears) PutState(p, u.worn, u.worn[2]);
    ParkNote(note, 0, nullptr, nullptr), u = {}, ++g.sum.used_back;
}
inline bool WornMore(const Drop& d, const BYTE* p) {
    return fabsf(Rd<float>(p, 0x84) - d.wear[0]) >= 1 || fabsf(Rd<float>(p, 0x88) - d.wear[1]) >= 1;
}
inline void LiesFar(Ground& g, int i, Drop& d, const Hand& h) {
    memcpy(d.place, h.place, 24), memcpy(d.turn, h.turn, 36), memcpy(d.last, h.place, 24);
    ParkNote(i, d.id, d.place, d.turn, false);
    d.box = 0;
    memcpy(d.wear, h.wear, 8), d.amount = h.amount < d.amount ? h.amount : d.amount, memcpy(d.worn, d.wear, 12), d.wears = true;
    d.held = 0, d.away = true, d.change = NextChange(g), ++d.moves, ++g.sum.far_laid;
}
inline bool LayThere(Ground& g, BYTE* m, int i, Drop& d, BYTE* p, const Hand& h, const GroundIn& in) {
    if (InPark(p) || !NearMe(h.place, in)) return (InPark(p) || ParkIt(g, m, i, d, p)) && (LiesFar(g, i, d, h), true);
    if (Rd<void*>(p, 0x98) && !TakePieceOut(p)) return ++g.sum.not_out, false;
    d.box = 0;
    PutPieceAt(p, h.place, h.turn), PutState(p, h.wear, h.amount), ReadDrop(d, p), memcpy(d.place, h.place, 24), memcpy(d.last, h.place, 24);
    return d.at = in.now, d.change = NextChange(g), ++d.moves, true;
}
inline bool BoxThere(Ground& g, BYTE* m, int i, Drop& d, BYTE* p, const Hand& h, const GroundIn& in) {
    if (!BoxAt(m, h.box, h.place) || !PutInBox(m, p, h.box, h.place)) return false;
    PutState(p, h.wear, h.amount), ParkNote(i, 0, nullptr, nullptr), ReadDrop(d, p), memcpy(d.place, h.place, 24), memcpy(d.last, h.place, 24);
    d.box = h.box, d.held = 0, d.lost = d.away = d.wears = false, d.at = in.now, d.change = NextChange(g), ++d.moves, ++g_box.back;
    return true;
}
inline void KeepAway(Ground& g, Ledger& l, BYTE* m, int i, Drop& d, BYTE* p, const GroundIn& in, uint16_t area) {
    if (d.area == area && NearMe(d.place, in) && in.now >= d.at) {
        if (!TakePieceOut(p)) return d.at = in.now + g_echo.freq, void(++g.sum.not_out);
        PutPieceAt(p, d.place, d.turn), PutState(p, d.worn, d.worn[2]), ParkNote(i, 0, nullptr, nullptr);
        memcpy(d.last, d.place, 24), d.away = d.wears = false, d.at = in.now, ++g.sum.far_out;
        return;
    }
    const Hand& h = g.his.hand[i];
    if (!in.on || h.state != 2 || h.number != d.number || h.change != d.change || h.area != d.area) return;
    if (h.what == 3) return void((++g.sum.claims, UsedUp(g, l, m, i, d, p, in, area)));
    if (h.what == 1 || h.what == 5) {
        ParkNote(i, d.id, d.place, d.turn);
        d.away = false, d.held = 2, d.change = NextChange(g), d.at = d.heard = in.now, d.answered = true, ++g.sum.claims, ++g.sum.yes;
        if (FirstOwner(l, d.id, kCargoMine + 1) == kCargoMine + 1) d.owner = kDropOfHearer;
        return;
    }
    if (h.what == 2 && FirstOwner(l, d.id, kCargoMine + 1) == kCargoMine + 1) d.owner = kDropOfHearer;
    LayThere(g, m, i, d, p, h, in);
}
inline void KeepDrop(Ground& g, Ledger& l, BYTE* m, int i, const GroundIn& in, uint16_t area) {
    Drop& d = g.mine[i];
    BYTE* const p = CargoPiece(m, d.id);
    const auto ends = [&] { ParkNote(i, 0, nullptr, nullptr), d = {}; };
    if (!p) return g.sum.left_park += d.held || d.away, ends();
    if (d.hash == kBodyBag && BagGoneThere(static_cast<uint32_t>(d.variation))) return Discard(g, d.id), ends();
    if (d.away && InPark(p)) return KeepAway(g, l, m, i, d, p, in, area);
    if (d.away) return ++g.sum.left_park, ends();
    if (d.held) {
        if (!InPark(p)) return void((++g.sum.left_park, ends()));
        const BYTE* const body = Rd<const BYTE*>(p, 0xF8);
        if (d.answered && body && in.now - d.at > g_echo.freq && (Rd<uint64_t>(body - 0x20, 0x98) & 2)) ++g.sum.body, d.answered = false;
        const Hand& h = g.his.hand[i];
        const bool speaks = in.on && h.state == 2 && h.number == d.number;
        if (speaks) d.heard = in.now, memcpy(d.worn, h.wear, 8), d.worn[2] = h.amount, d.wears = true;
        if (speaks && h.what == 3 && h.change == d.change) return void(UsedUp(g, l, m, i, d, p, in, area));
        if (speaks && h.what == 5 && h.change == d.change && in.now >= d.at) {
            if (!BoxThere(g, m, i, d, p, h, in)) d.at = in.now + g_echo.freq;
            return;
        }
        if (speaks && h.what == 2 && h.change == d.change) {
            if (h.area != d.area) return ++g.sum.silent, void(BringBack(g, i, d, p, in, area));
            if (!NearMe(h.place, in)) return ++g.sum.laid, LiesFar(g, i, d, h);
            if (!Unpark(g, i, d, p, h.place, h.turn, h.area, in)) return;
            d.box = 0;
            PutState(p, h.wear, h.amount), ReadDrop(d, p), memcpy(d.place, h.place, 24), ++d.moves, ++g.sum.laid;
        } else if (!in.on || in.now - d.heard > kNotHeard * g_echo.freq) {
            g.sum.silent += in.on, BringBack(g, i, d, p, in, area);
        }
        return;
    }
    const bool boxed = d.box && InBox(p, d.box, d.place);
    if (d.box && !boxed && !Rd<void*>(p, 0x98)) return ends();
    if (Rd<void*>(p, 0x98) && !boxed) return void((g.sum.faster += g.his.hand[i].state == 2 && g.his.hand[i].number == d.number, ends()));
    if (!in.on) return ends();
    if (d.state == 1) {
        if (!Rests(d, p, in.now)) return;
        ReadDrop(d, p), d.born = d.change = NextChange(g);
        if (GoodDrop(d)) d.state = 2, ++g.sum.told;
        return;
    }
    const Hand& h = g.his.hand[i];
    if (h.state == 2 && h.number == d.number) {
        if (h.change != d.change) {
            if (d.old != h.change) d.old = h.change, ++g.sum.old;
        } else if (h.what == 3) {
            memcpy(d.worn, h.wear, 8), d.worn[2] = h.amount, d.wears = true, ++g.sum.claims;
            return void(UsedUp(g, l, m, i, d, p, in, area));
        } else if (d.no != d.change) {
            ++g.sum.claims;
            if (h.area != d.area) {
                d.no = d.change, ++g.sum.no;
            } else if (h.what == 4) {
                LayThere(g, m, i, d, p, h, in) ? ++g.sum.pushed : (d.no = d.change, ++g.sum.no);
            } else if (h.what == 2) {
                if (!LayThere(g, m, i, d, p, h, in)) return void((d.no = d.change, ++g.sum.no));
                d.lost = false, ++g.sum.yes, ++g.sum.laid;
                if (FirstOwner(l, d.id, kCargoMine + 1) == kCargoMine + 1) d.owner = kDropOfHearer;
            } else if (h.what == 5 && BoxThere(g, m, i, d, p, h, in)) {
                ++g.sum.yes;
            } else if (ParkIt(g, m, i, d, p)) {
                d.lost = d.wears = false;
                d.held = 2, d.change = NextChange(g), d.at = d.heard = in.now, d.answered = true, ++g.sum.yes;
                if (FirstOwner(l, d.id, kCargoMine + 1) == kCargoMine + 1) d.owner = kDropOfHearer;
            } else {
                d.no = d.change, ++g.sum.no;
            }
            return;
        }
    } else if (d.no == d.change) {
        d.change = NextChange(g);
    }
    if (d.box && !(NearBoth(d.place, in) < kBoxFar * kBoxFar)) return ends();
    if (LostGoes(d, in)) return ends();
    if (memcmp(d.wear, p + 0x84, 8) && WornMore(d, p)) memcpy(d.wear, p + 0x84, 12), ++g.sum.worn;
    if (!d.box && Rests(d, p, in.now) && Far2(d.last, d.place) > 0.25 * 0.25) ReadDrop(d, p), ++d.moves, ++g.sum.moved;
}

inline void SayHand(Hand& h, const Drop& d, const BYTE* p, BYTE what) {
    h.state = 2, h.number = d.number, h.change = d.change, h.what = what, h.to = 0;
    const bool lies = what == 2 || what == 4;
    memcpy(h.place, lies ? reinterpret_cast<const double*>(p + 0x40) : d.place, 24), memcpy(h.turn, lies ? reinterpret_cast<const float*>(p + 0x58) : d.turn, 36);
    memcpy(h.wear, p + 0x84, 8), memcpy(&h.amount, p + 0x8C, 4), h.area = lies ? Rd<uint16_t>(p, 0x80) : d.area, h.box = 0;
}
inline void SaySlot(Hand& h, const Drop& d, const BYTE* p) {
    const BYTE* const slot = Rd<const BYTE*>(p, 0x98);
    const uint32_t box = g_box_on ? BoxWord(slot) : 0;
    double at[3];
    SayHand(h, d, p, 1);
    if (box && BoxPlace(Rd<const BYTE*>(slot, 8), at)) h.what = 5, h.box = box, memcpy(h.place, at, 24), h.area = Rd<uint16_t>(p, 0x80);
}
inline bool GiveBack(Drop& d, Hand& h, BYTE* p) {
    if (d.box) {
        if (!PutInBox(Global(kCargoManager), p, d.box, d.place)) return false;
    } else {
        if (!TakePieceOut(p)) return false;
        PutPieceAt(p, d.place, d.turn);
    }
    return d.stage = kLies, d.moved = d.moves, d.settled = false, h = {}, true;
}
inline void Settles(Ground& g, Drop& d, Hand& h, BYTE* p, const GroundIn& in) {
    const auto put = [&](LONG& why) { PutPieceAt(p, d.place, d.turn), d.settled = false, h = {}, ++why; };
    double at[3];
    memcpy(at, p + 0x40, 24);
    const bool near_now = NearMe(d.place, in), comes = near_now && !d.near_me, off = Far2(at, d.place) > 0.25 * 0.25;
    d.near_me = near_now;
    if (comes && off) return put(g.sum.came_near);
    if (!near_now) return void((d.settled = false, h = {}));
    if (!Rests(d, p, in.now)) return;
    if (!off) return void((d.settled = true, h = {}));
    if (!d.settled) return void((g.sum.uneven += h.state == 0 && d.at != 1, d.at = 1));
    if (d.no == d.change) return put(g.sum.put_back);
    SayHand(h, d, p, 4);
}
inline bool OwnOneThere(const Ledger& l, Drop& d, int i, LONG64 now) {
    static LONG64 next[kDrops];
    static bool there[kDrops];
    if (!d.order) return false;
    if (now < next[i] && next[i] - now < 2 * g_echo.freq) return there[i];
    next[i] = now + g_echo.freq, there[i] = false;
    const double near2 = d.box ? 9 : 2.25;
    for (int k = 0; k < l.knowns && !there[i]; ++k) {
        const LedgerEntry& e = l.entry[l.known[k]];
        there[i] = e.id && e.order && !e.stand_in && e.hash == d.hash && e.kind != kOnPlayer && e.kind != kCargoParked && Far2(e.at, d.place) < near2;
    }
    return there[i];
}
inline void PlayDrop(Ground& g, Ledger& l, BYTE* m, int i, const GroundIn& in, uint16_t area, int* room) {
    Drop& d = g.his.row[i];
    Hand& h = g.hand[i];
    if (d.stage == kNotMade && OwnOneThere(l, d, i, in.now)) return void(h = {});
    if (d.stage == kNotMade) return h = {}, MakeStandIn(g, m, d, in, area, room);
    if (d.stage == kUsedUp) return void(h.change = d.change);
    if (d.stage == kLeftOut || !d.id) return void(h = {});
    if (d.stage == kAskedFor) return AwaitStandIn(g, m, d, in);
    BYTE* const p = CargoPiece(m, d.id);
    if (!p) {
        if (StillInPlace(m, d.id)) return;
        ++(d.stage == kTaken ? g.sum.lost : g.sum.by_itself);
        const bool used = d.stage == kTaken && h.state == 2 && in.now - g.gap_at > 2 * g_echo.freq;
        CargoGateForget(d.id), d.id = 0;
        if (used && d.hash == kBodyBag) BagIsUsedUp(static_cast<uint32_t>(d.variation));
        if (used) return d.stage = kUsedUp, h.what = 3, void(h.change = d.change);
        d.stage = kNotMade, d.at = g.gap ? 0 : in.now + 30 * g_echo.freq, h = {};
        return;
    }
    if (!d.named && EntryOf(l, d.id)) d.named = NameCargo(l, d.id, {kCargoMine + 1, d.number}, d.owner == kDropOfTeller ? BYTE{kCargoMine + 1} : d.owner == kDropOfHearer ? kCargoMine : kNobodys);
    const bool in_slot = Rd<void*>(p, 0x98) != nullptr;
    if (d.stage == kLies) {
        const bool boxed = d.box && InBox(p, d.box, d.place);
        if ((!in_slot || boxed) && OwnOneThere(l, d, i, in.now)) return Discard(g, d.id), d.id = 0, d.stage = kNotMade, h = {}, void(d.at = 0);
        if (boxed && d.area == area) {
            if (memcmp(d.worn, d.wear, 12)) PutState(p, d.wear, d.amount), memcpy(d.worn, d.wear, 12);
            return d.moved = d.moves, d.settled = false, void(h = {});
        }
        if (!boxed && d.moved != d.moves && (!in_slot || BoxWord(Rd<const BYTE*>(p, 0x98))) && (d.box || in_slot) && d.area == area) return void(GiveBack(d, h, p));
        if (d.box && !boxed) return d.stage = kTaken, d.heard = in.now, d.answered = false, ++g_box.taken, SaySlot(h, d, p);
        if (in_slot && !boxed) return d.stage = kTaken, d.heard = in.now, d.answered = false, SaySlot(h, d, p);
        if (d.area != area) return Discard(g, d.id), d.id = 0, d.stage = kNotMade, void(d.at = 0);
        if (d.moved != d.moves) PutPieceAt(p, d.place, d.turn), d.moved = d.moves, d.settled = false, h = {};
        if (memcmp(d.worn, d.wear, 12)) PutState(p, d.wear, d.amount), memcpy(d.worn, d.wear, 12);
        return Settles(g, d, h, p, in);
    }
    if (d.no == d.change && h.change == d.change && !d.held) return void(g.sum.not_out += !GiveBack(d, h, p));
    if (!d.answered && d.change != h.change) {
        const LONG64 took = in.now - d.heard;
        d.answered = true, g.sum.answer += took, ++g.sum.answers, g.sum.worst = took > g.sum.worst ? took : g.sum.worst;
    }
    if (h.what == 5 && d.change != h.change && !d.held && d.box && InBox(p, d.box, d.place)) return d.stage = kLies, d.moved = d.moves, d.settled = false, ++g_box.given, void(h = {});
    if (in_slot) return SaySlot(h, d, p);
    if (h.what == 2 && d.change != h.change && !d.held) {
        double at[3];
        memcpy(at, p + 0x40, 24);
        if (Far2(at, d.place) > 0.25 * 0.25) PutPieceAt(p, d.place, d.turn);
        d.stage = kLies, d.moved = d.moves, d.settled = false, h = {};
        return;
    }
    if (h.what == 2) return void(h.change = d.change);
    h.change = d.change;
    if (Rd<uint16_t>(p, 0x80) != d.area || area != d.area) return;
    if (Rests(d, p, in.now)) SayHand(h, d, p, 2);
}

inline void AnotherWorld(Ground& g) {
    for (DropGone& x : g.gone) x = {};
    for (int i = 0; i < kDrops; ++i) {
        Drop& d = g.his.row[i];
        d.id = 0, d.stage = kNotMade, d.at = 0, d.named = false;
        g.mine[i] = {}, g.hand[i] = {}, ParkNote(i, 0, nullptr, nullptr);
    }
    for (int k = 0; k < kUseds; ++k) g.used[k] = {}, ParkNote(kParkDrops + kAsides + k, 0, nullptr, nullptr);
    ForgetLost(g.lost);
}
inline void LineIsOver(Ground& g) {
    for (Hand& h : g.hand) h = {};
    g.lost.was_on = false, LostHisGone(g.lost);
}
inline void GroundStep(Ground& g, Ledger& l, const GroundIn& in) {
    if (!in.line) LineIsOver(g);
    BYTE* const m = Global(kCargoManager);
    if (!in.world || !m) return void((g.gap = true, g.gap_at = in.now));
    if (Call<uint8_t>(kCargoBusy, m)) return void((g.gap = true, g.gap_at = in.now));
    if (Rd<int>(m, 0x24550) > 0) return;
    const int64_t given = Rd<int64_t>(m, 0x242C0);
    if (m != g.manager || given < g.given) g.manager = m, ++g.sum.worlds, AnotherWorld(g);
    const uint16_t area = CargoAreaNow();
    FindLost(g, l, m, in);
    if (in.on) FindDrops(g, l, m, in);
    FindBoxed(g, l, m, in, area);
    g.now_mine = g.now_here = g.now_his = g.now_hands = 0;
    int room = 2;
    for (int i = 0; i < kDrops; ++i) {
        if (g.mine[i].state) KeepDrop(g, l, m, i, in, area);
        Drop& d = g.his.row[i];
        if (!in.on || d.state != 2) g.hand[i] = {};
        if (!in.on) Discard(g, d.id), d.id = 0, d.stage = kNotMade, d.at = d.heard = 0, d.named = false;
        else if (d.state == 2) PlayDrop(g, l, m, i, in, area, &room);
        g.now_mine += g.mine[i].state == 2, g.now_his += g.mine[i].held != 0, g.now_here += d.stage == kLies, g.now_hands += d.stage == kTaken;
    }
    for (int k = 0; k < kUseds; ++k)
        if (g.used[k].id) KeepUsed(g, m, k, in, area);
    g.most = g.now_mine > g.most ? g.now_mine : g.most;
    CargoLostStep(g, l, m, in, area);
    RemoveStandIns(g, m, in);
    g.gap = false, g.given = Rd<int64_t>(m, 0x242C0);
}
inline void GroundStep(bool world, const BYTE* sam) {
    Ground& g = g_ground;
    if (!g.on) return;
    if (g_echo.on_title) {
        if (g.manager) AnotherWorld(g), g.manager = nullptr;
        Guarded(&g.dead, "cargo on the ground", [&] { CargoOwnerStep(false, nullptr); });
        return;
    }
    const SkyIn line = SkyInNow(world && g_echo.sam_model);
    const bool idle = g_leave.phase == LeavePhase::Idle;
    GroundIn in = {};
    in.world = line.world && sam && !(g_echo.s.bits0 & kLeaveBits) && (idle || g_leave.phase == LeavePhase::Clear), in.now = Clock();
    in.line = g_two_pcs && line.open && !g_ledger.dead, in.on = in.line && idle;
    double at[3] = {};
    if (sam) memcpy(at, sam + 0xE8, 24), in.sam = at;
    double his[3] = {};
    if (g_body.entity && !g_body.leaving) memcpy(his, g_body.spot, 24), in.his = his;
    in.decides = OwnsPeople();
    if (g_names.his[0].state == 2) in.his_name = g_names.his[0].text;
    Guarded(&g.dead, "cargo on the ground", [&] { GroundStep(g, g_ledger, in), CargoOwnerStep(in.on, in.his_name); });
    if (g.dead && !in.line) LineIsOver(g);
}
inline bool CargoSettled(const Ground& g, uint64_t id) {
    for (int i = 0; id && i < kDrops; ++i) {
        const Drop &a = g.mine[i], &b = g.his.row[i];
        if (a.state && a.id == id) return a.state == 2 && !a.held;
        if (b.state == 2 && b.id == id) return b.stage == kLies;
    }
    return false;
}
inline bool CargoSettled(uint64_t id) { return CargoSettled(g_ground, id); }
inline void PrepareGround() {
    static const struct { uint32_t at; BYTE n, bytes[16]; } known[] = {
        {kCargoAsk, 16, {0x40, 0x56, 0x41, 0x56, 0x41, 0x57, 0x48, 0x83, 0xEC, 0x40, 0x48, 0x83, 0x79, 0x10, 0x00, 0x4D}},
        {0x11C5D64, 7, {0x49, 0x89, 0x9F, 0xE8, 0x00, 0x00, 0x00}},
        {kCargoDefaults, 16, {0x48, 0x83, 0xEC, 0x28, 0x33, 0xD2, 0x48, 0x89, 0x11, 0x48, 0x89, 0x51, 0x08, 0xC7, 0x41, 0x10}},
        {0xABD1E3, 7, {0xC7, 0x41, 0x68, 0xFF, 0xFF, 0x00, 0x04}},
        {kAccountDrop, 16, {0x41, 0x56, 0x48, 0x83, 0xEC, 0x20, 0x83, 0x39, 0x00, 0x4C, 0x8B, 0xF1, 0x0F, 0x8D, 0xE5, 0x00}},
        {kCargoFind, 16, {0x48, 0x89, 0x5C, 0x24, 0x08, 0x57, 0x48, 0x83, 0xEC, 0x30, 0x48, 0x8B, 0xDA, 0x48, 0x8B, 0xF9}},
        {kCargoRemove, 16, {0x48, 0x83, 0xEC, 0x38, 0x48, 0x89, 0x5C, 0x24, 0x48, 0x48, 0x8B, 0xDA, 0x48, 0x89, 0x7C, 0x24}},
        {kCargoItem, 16, {0x48, 0x8B, 0x05, 0x29, 0xF5, 0x6C, 0x05, 0x45, 0x33, 0xC9, 0x48, 0x63, 0x48, 0x18, 0x85, 0xC9}},
        {kCargoBody, 16, {0x40, 0x53, 0x48, 0x83, 0xEC, 0x20, 0x44, 0x8B, 0x52, 0x44, 0x45, 0x33, 0xC9, 0x44, 0x0F, 0xB6}},
        {kAreaNow, 16, {0x48, 0x83, 0xEC, 0x28, 0x48, 0x8B, 0x05, 0x2D, 0x0E, 0xBC, 0x05, 0x48, 0x85, 0xC0, 0x74, 0x12}},
        {0x11C8230, 7, {0x49, 0x69, 0xFE, 0xF0, 0x00, 0x00, 0x00}},
        {0x11C823E, 7, {0x48, 0x8B, 0xB7, 0xE8, 0x00, 0x00, 0x00}},
        {0x11C83EA, 3, {0x8B, 0x57, 0x10}},
        {0x11C86B0, 9, {0x8B, 0x4F, 0x14, 0x89, 0x88, 0x90, 0x00, 0x00, 0x00}},
        {0x11C8C1C, 4, {0x48, 0x8D, 0x57, 0x18}},
        {0x11C858B, 8, {0xC5, 0xFA, 0x10, 0x87, 0xB4, 0x00, 0x00, 0x00}},
        {0x11C85FE, 8, {0xC5, 0xFA, 0x10, 0x87, 0xBC, 0x00, 0x00, 0x00}},
        {0x11C8671, 8, {0xC5, 0xFA, 0x10, 0x87, 0xC4, 0x00, 0x00, 0x00}},
        {kCargoPark, 16, {0x48, 0x89, 0x5C, 0x24, 0x08, 0x57, 0x48, 0x83, 0xEC, 0x20, 0x48, 0x63, 0x81, 0x68, 0x42, 0x02}},
        {0x11C75C5, 2, {0xB2, 0x39}},
        {0x11C75D8, 14, {0x41, 0xB0, 0x01, 0x48, 0x8B, 0xD7, 0x48, 0x8B, 0xC8, 0xE8, 0x4A, 0xC9, 0xFC, 0xFF}},
        {kCargoSlotList, 16, {0x48, 0x89, 0x7C, 0x24, 0x20, 0x41, 0x56, 0x48, 0x83, 0xEC, 0x20, 0x48, 0x63, 0x41, 0x28, 0x45}},
        {kCargoOut, 16, {0x48, 0x89, 0x5C, 0x24, 0x08, 0x48, 0x89, 0x6C, 0x24, 0x10, 0x48, 0x89, 0x74, 0x24, 0x18, 0x57}},
        {kCargoPut, 16, {0x48, 0x89, 0x5C, 0x24, 0x08, 0x48, 0x89, 0x74, 0x24, 0x10, 0x48, 0x89, 0x7C, 0x24, 0x18, 0x4C}},
        {0xD802C3, 6, {0x45, 0x33, 0xC9, 0x41, 0xB0, 0x01}},
        {0xD802D4, 10, {0x45, 0x33, 0xC9, 0x48, 0x8D, 0x55, 0x60, 0x41, 0xB0, 0x01}},
        {kCargoArea, 16, {0x40, 0x53, 0x48, 0x81, 0xEC, 0xF0, 0x00, 0x00, 0x00, 0x48, 0x8B, 0xD9, 0x66, 0x39, 0x91, 0x80}},
        {0x11CA156, 9, {0x45, 0x33, 0xC9, 0x41, 0xB0, 0x01, 0x48, 0x8B, 0xD3}},
        {0x11AFE44, 7, {0x44, 0x38, 0xA0, 0xB0, 0x00, 0x00, 0x00}},
    };
    bool same = true;
    for (const auto& k : known) same = same && !memcmp(g_echo.base + k.at, k.bytes, k.n);
    g_ground.on = same && g_ledger.on && g_cargo_gate.on, g_ground.lost.on = g_ground.on && g_lost_hook.on, PrepareBox();
}
inline void LogGround() {
    LogBox();
    const Ground& g = g_ground;
    const GroundSums& s = g.sum;
    const double ms = 1e3 / static_cast<double>(g_echo.freq);
    const CargoOwner& o = g_cargo_owner;
    g_log_now("cargo ground%s%s: told him %ld, now %d (most %d of %d), no room %d, left out %d, moved %ld | his: here now %d, asked %ld, made %ld after %.1f steps (most %ld), refused %ld, dropped by the game %ld, category %ld, gone by itself %ld, item unknown %ld, "
              "its sort not loaded here %ld times, not made because of the save %ld, made no sense %ld, removed %ld, would not go %ld | worlds %ld",
              g.on ? "" : " (OFF, DIFFERENT CODE)", g.dead ? " (OFF AFTER A FAULT)" : "", s.told, g.now_mine, g.most, kDrops, g.no_room, g.left_out, s.moved, g.now_here, s.asked, s.made, s.made ? static_cast<double>(s.steps) / s.made : 0.0, s.most_steps,
              s.refused, s.dropped, s.category, s.by_itself, s.unknown, s.bodiless, s.not_safe, g.odd, s.removed, s.stuck, s.worlds);
    g_log_now("cargo hands: he has %d of mine, I have %d of his | his claims %ld, yes %ld, no %ld, too old %ld, I was faster %ld, laid down by him %ld | my answers after %.0f ms (worst %.0f), of an order and given back %ld, vanished in my hands %ld | "
              "came back %ld (where it lay %ld, beside me %ld), nothing heard %ld | parked now %d, could not park %ld, would not come out %ld, left by itself %ld, BODY STILL TO BE SEEN %ld | owners%s: with a name %ld, without %ld, name shown %ld, kept at a pick-up %ld",
              g.now_his, g.now_hands, s.claims, s.yes, s.no, s.old, s.faster, s.laid, s.answers ? static_cast<double>(s.answer) * ms / s.answers : 0.0, static_cast<double>(s.worst) * ms, s.orders, s.lost, s.back, s.back_here, s.back_feet, s.silent,
              CargoParked(), s.no_park, s.not_out, s.left_park, s.body, o.on ? "" : o.no_room ? " (OFF, NO ROOM)" : " (OFF, DIFFERENT CODE)", o.named, o.no_account, o.shown, o.kept);
    g_log_now("cargo hands, more: used up by him %ld (kept away until we part %ld, back since %ld) | laid down far from me %ld (out of its slot since %ld) | pushed: by him %ld, mine put right %ld, UNEVEN GROUND %ld, put right as I came near %ld | far ones that gave way %ld | "
              "mine that he had first%s%s: now %d, his name shown %ld",
              s.used, s.used_kept, s.used_back, s.far_laid, s.far_out, s.pushed, s.put_back, s.uneven, s.came_near, s.gave_way, o.home ? "" : " (NOT SHOWN, DIFFERENT CODE)", o.dead ? " (OFF AFTER A FAULT)" : "", g_ledger.his_first, o.on_mine);
}

}
