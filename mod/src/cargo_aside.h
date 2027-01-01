#pragma once

namespace ds2coop {

inline Lost& LostHere() { return g_ground.lost; }
inline Aside* AsideOf(Lost& l, uint32_t uid) {
    for (Aside& a : l.aside)
        if (a.stage && a.uid == uid) return &a;
    return nullptr;
}
inline bool IsAside(const Lost& l, uint64_t id) {
    for (const Aside& a : l.aside)
        if (a.stage && a.id == id) return true;
    return false;
}
inline LostName* TakenLost(Lost& l, uint32_t uid) {
    for (int i = 0; i < l.takens; ++i)
        if (l.taken[i].uid == uid) return &l.taken[i];
    return nullptr;
}
inline void LostIsTaken(Lost& l, uint32_t uid, bool by_me) {
    if (!uid) return;
    if (LostName* const known = TakenLost(l, uid)) known->by_me = by_me;
    else if (l.takens < kLostNames) l.taken[l.takens++] = {uid, by_me, 0};
    else ++l.no_name;
    if (by_me && l.tells < kLostTold) l.tell[l.tells++] = uid;
}
inline void LostMeets(Lost& l) {
    l.tells = 0;
    for (int i = 0; i < l.takens; ++i)
        if (l.taken[i].by_me && l.tells < kLostTold) l.tell[l.tells++] = l.taken[i].uid;
}
inline void LostHisGone(Lost& l) {
    for (int i = l.takens - 1; i >= 0; --i)
        if (!l.taken[i].by_me) l.taken[i] = l.taken[--l.takens];
}
inline double NearBoth(const double* at, const GroundIn& in) {
    const double a = in.sam ? Far2(at, in.sam) : 1e12, b = in.his ? Far2(at, in.his) : 1e12;
    return a < b ? a : b;
}
inline bool LostMayMove(const BYTE* p) { return MayBeTold(p) && p[0x82] != 0x0E && p[0x82] != 0x19 && !(Rd<uint32_t>(p, 0xEC) & 1); }

inline void FindLost(Ground& g, Ledger& l, BYTE* m, const GroundIn& in) {
    Lost& x = g.lost;
    BYTE* const sys = Global(kLostSystem);
    if (!x.on || !in.on || !sys || in.now - x.looked < g_echo.freq / 10) return;
    int rows = 0;
    Drop* free = nullptr;
    for (Drop& d : g.mine) {
        rows += d.state && d.lost;
        if (!d.state && !free) free = &d;
    }
    const bool looked = WithLost(sys, [&] {
        x.seens = 0, x.full = x.kinds = 0;
        for (int i = 0; i < l.knowns; ++i) {
            LedgerEntry& e = l.entry[l.known[i]];
            if (!e.id || e.stand_in) continue;
            if (e.uid && !e.uid_gone && (e.kind == kOnPlayer || e.kind == kOnVehicle)) e.uid_gone = true, ++x.touched, LostIsTaken(x, e.uid, true);
            if (e.kind != kOnGround || (e.order && !OfTakenOrder(e)) || e.used || GateHolds(e.id)) continue;
            const double far2 = NearBoth(e.at, in);
            if (!(far2 < kLostNear * kLostNear)) continue;
            if (e.order) {
                if (e.put_down) continue;
                if (x.seens < kLostSeen) x.seen[x.seens++] = {&e, 0, far2};
                else ++x.full;
                continue;
            }
            const BYTE* const r = LostRecordOf(sys, e.id);
            const LostRecord lost = r ? ReadLost(r) : LostRecord{};
            if (r && !lost.sure) { ++x.unsure; continue; }
            if (r && lost.may) e.uid = lost.uid;
            if (e.put_down || (r && !lost.may)) { x.kinds += !e.put_down; continue; }
            const bool fresh = lost.fresh && lost.id == e.id;
            if (!fresh && e.owner != kCargoMine) continue;
            if (x.seens < kLostSeen) x.seen[x.seens++] = {&e, fresh ? lost.uid : 0, far2};
            else ++x.full;
        }
    });
    if (!looked) return void(++x.busy);
    x.looked = in.now;
    LedgerEntry* best = nullptr;
    uint32_t best_uid = 0;
    double best2 = kLostNear * kLostNear;
    for (int i = 0; i < x.seens; ++i) {
        const LostSeen& s = x.seen[i];
        bool known = IsAside(x, s.e->id);
        for (const Drop& d : g.mine) known = known || (d.state && d.id == s.e->id);
        const BYTE* const p = known ? nullptr : CargoPiece(m, s.e->id);
        if (!p || Rd<void*>(p, 0x98) || !(s.e->order ? MayBeTold(p) : LostMayMove(p))) continue;
        if (rows >= kLostRows || !free) { ++x.full; continue; }
        if (s.far2 < best2) best = s.e, best2 = s.far2, best_uid = s.uid;
    }
    if (!best) return;
    const BYTE* const p = CargoPiece(m, best->id);
    if (!p) return;
    Drop& d = *free;
    d = {}, d.id = best->id, d.number = best->name.number, d.state = 1, d.at = in.now, d.lost = true, d.uid = best_uid, d.order = best->order;
    d.owner = best->owner == kCargoMine ? kDropOfTeller : best->owner ? kDropOfHearer : kDropOfNobody;
    memcpy(d.last, p + 0x40, 24);
    ++x.told;
}
inline bool LostGoes(const Drop& d, const GroundIn& in) { return d.lost && !(NearBoth(d.place, in) < kLostFar * kLostFar); }

enum class LostMine { None, Here, Unknown };
inline LostMine MineAt(uint32_t uid, uint64_t* id) {
    BYTE* const sys = Global(kLostSystem);
    if (!sys) return LostMine::None;
    LostMine mine = LostMine::Unknown;
    WithLost(sys, [&] {
        const BYTE* const r = LostRecordNamed(sys, uid);
        const LostRecord lost = r ? ReadLost(r) : LostRecord{};
        if (r && !lost.sure) return void(++LostHere().unsure);
        mine = lost.fresh && lost.may && lost.id != ~0ull && lost.id ? LostMine::Here : LostMine::None, *id = lost.id;
    });
    return mine;
}
inline void PutAsideSoon(Lost& x, uint32_t uid, uint64_t id, const GroundIn& in) {
    if (AsideOf(x, uid)) return;
    for (Aside& a : x.aside)
        if (!a.stage) return void((a = {}, a.uid = uid, a.id = id, a.stage = 1, a.at = in.now));
    ++x.no_park;
}
inline bool LostMayStand(Ground& g, Drop& d, const GroundIn& in) {
    Lost& x = g.lost;
    if (!d.uid) return true;
    if (const Aside* const a = AsideOf(x, d.uid)) return a->stage == 2;
    if (const LostName* const t = TakenLost(x, d.uid); t && t->by_me) return false;
    uint64_t id = 0;
    const LostMine mine = x.on ? MineAt(d.uid, &id) : LostMine::None;
    if (mine == LostMine::None) return true;
    if (mine == LostMine::Unknown) return ++x.busy, false;
    if (in.decides) return d.at = in.now + g_echo.freq, ++x.mine_first, false;
    return PutAsideSoon(x, d.uid, id, in), false;
}
inline bool LostAway(const Ground& g, const GroundIn& in, uint16_t area, uint32_t uid) {
    if (!in.on) return false;
    for (const Drop& d : g.his.row)
        if (d.state == 2 && d.uid == uid && d.area == area) return true;
    for (int i = 0; i < g.lost.takens; ++i)
        if (g.lost.taken[i].uid == uid) return !g.lost.taken[i].by_me;
    return false;
}
inline void StepAside(Ground& g, Ledger& l, BYTE* m, int i, const GroundIn& in, uint16_t area) {
    Lost& x = g.lost;
    Aside& a = x.aside[i];
    const auto ends = [&] { ParkNote(kParkDrops + i, 0, nullptr, nullptr), a = {}; };
    const bool away = LostAway(g, in, area, a.uid);
    BYTE* const p = CargoPiece(m, a.id);
    if (a.stage == 1) {
        if (!away || !p || Rd<void*>(p, 0x98)) return ends();
        uint64_t id = 0;
        if (!a.rests || in.now < a.at) return;
        if (g_lost_hook.running) return void(++x.stepping);
        if (LostMenu()) return void(++x.menu);
        const LostMine mine = MineAt(a.uid, &id);
        if (mine == LostMine::Unknown) return void(++x.busy);
        if (mine == LostMine::None || id != a.id) return ends();
        if (!LostMayMove(p)) return void((++x.category, a.at = in.now + 5 * g_echo.freq));
        if (!CargoGateReady() || !ParkIsThere(m)) return void((++x.no_park, a.at = in.now + g_echo.freq));
        for (Drop& d : g.mine)
            if (d.state && d.id == a.id) d = {};
        memcpy(a.place, p + 0x40, 24), memcpy(a.turn, p + 0x58, 36), a.area = Rd<uint16_t>(p, 0x80), a.marks = Rd<uint32_t>(p, 0xE8) & 0x300;
        ParkNote(kParkDrops + i, a.id, a.place, a.turn, false);
        Call<void>(kCargoPark, m, p);
        if (InPark(p)) return a.stage = 2, void(++x.put_away);
        ParkNote(kParkDrops + i, 0, nullptr, nullptr);
        return void((++x.no_park, a.at = in.now + g_echo.freq));
    }
    if (!p || !InPark(p)) return ends();
    if (away || in.now < a.at || a.area != area || !in.sam || !(Far2(a.place, in.sam) < kNearMe * kNearMe)) return;
    if (LostMenu()) return void(++x.menu);
    if (!TakePieceOut(p)) return a.at = in.now + g_echo.freq, void(++x.no_park);
    PutPieceAt(p, a.place, a.turn);
    x.marked += (Rd<uint32_t>(p, 0xE8) & 0x300) != a.marks;
    if (LedgerEntry* const e = EntryOf(l, a.id)) e->kind = kOnGround, e->slot = nullptr, e->put_down = false;
    ++x.back, ends();
}
inline void CargoLostStep(Ground& g, Ledger& l, BYTE* m, const GroundIn& in, uint16_t area) {
    Lost& x = g.lost;
    if (!x.on) return;
    if (in.line && !x.was_on) LostMeets(x);
    x.was_on = in.line;
    if (in.on && x.takens) {
        LostName& t = x.taken[x.look = (x.look + 1) % x.takens];
        uint64_t id = 0;
        if (!t.by_me && in.now - t.looked > g_echo.freq && !AsideOf(x, t.uid)) {
            const LostMine mine = MineAt(t.uid, &id);
            if (mine != LostMine::Unknown) t.looked = in.now;
            if (mine == LostMine::Here) PutAsideSoon(x, t.uid, id, in);
        }
    }
    x.now_aside = x.now = 0;
    for (int i = 0; i < kAsides; ++i) {
        if (x.aside[i].stage) StepAside(g, l, m, i, in, area);
        x.now_aside += x.aside[i].stage == 2;
    }
    for (const Drop& d : g.mine) x.now += d.state == 2 && d.lost;
    x.most = x.now_aside > x.most ? x.now_aside : x.most;
    uint32_t* const rest = x.rest;
    int n = 0;
    for (const Aside& a : x.aside)
        if (a.stage) rest[n++] = a.uid;
    for (const Drop& d : g.his.row)
        if (in.on && d.state == 2 && d.uid && d.area == area && (d.held || d.id)) rest[n++] = d.uid;
    for (int i = 0; i < x.takens; ++i)
        if (!x.taken[i].by_me) rest[n++] = x.taken[i].uid;
    if (n != x.blocks || memcmp(rest, x.block, sizeof(uint32_t) * static_cast<size_t>(n))) {
        AcquireSRWLockExclusive(&x.lock);
        memcpy(x.block, rest, sizeof(uint32_t) * static_cast<size_t>(n)), x.blocks = n;
        ReleaseSRWLockExclusive(&x.lock);
    }
    for (Aside& a : x.aside) a.rests = a.stage != 0;
}
inline void ForgetLost(Lost& x) {
    for (int i = 0; i < kAsides; ++i) x.aside[i] = {}, ParkNote(kParkDrops + i, 0, nullptr, nullptr);
    for (int i = x.takens - 1; i >= 0; --i)
        if (x.taken[i].by_me) x.taken[i] = x.taken[--x.takens];
    x.tells = 0, x.was_on = false;
    AcquireSRWLockExclusive(&x.lock);
    x.blocks = 0;
    ReleaseSRWLockExclusive(&x.lock);
}
inline void LogLost() {
    const Lost& x = g_ground.lost;
    g_log_now("lost cargo%s%s: told him ever %ld, now %d (most %d), no room %ld, kinds that are not shared %ld | mine put away for his %ld, now %d (most %ld), lies there again %ld (MARKED AS TOUCHED %ld), could not %ld, wrong category %ld | mine first %ld, taken by me %ld, numbers kept %d (no room %ld), "
              "generators at rest %d (held back %ld), waited: the game's lists %ld, a step under way %ld, a menu %ld, a link just changing %ld",
              g_lost_hook.on ? "" : g_lost_hook.no_room ? " (OFF, NO ROOM)" : " (OFF, DIFFERENT CODE)", g_lost_hook.dead ? " (OFF AFTER A FAULT)" : "", x.told, x.now, kLostRows, x.full, x.kinds, x.put_away, x.now_aside, x.most, x.back, x.marked, x.no_park,
              x.category, x.mine_first, x.touched, x.takens, x.no_name, x.blocks, x.blocked, x.busy, x.stepping, x.menu, x.unsure);
}

}
