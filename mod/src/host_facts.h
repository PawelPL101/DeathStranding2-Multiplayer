#pragma once
#include <nmmintrin.h>

namespace ds2more { inline volatile LONG g_fact_loads = 0; }

namespace ds2coop {

constexpr int kFactTable = 37, kFactRows = 256, kFactRoom = 16384;
constexpr uint32_t kFactApply = 0x229C080, kFactLoad = 0x22925A0, kFactWrite = 0x2291E60, kFactWrite2 = 0x2292380, kFactShards = 0x6F36B40, kFactYesNo = 0x312C500;
constexpr double kFactsStay = 3, kOrderJust = 10, kOrderBefore = 3;

struct FactRow {
    BYTE state;
    LONG64 at;
    Id id;
    uint32_t on, spare;
};
struct FactSeen { Id id; LONG64 moved; BYTE on, used, said; };
struct FactLent { Id id; BYTE own, now, had, used; };
struct HostFacts {
    volatile LONG writes = 0, swapped = 0;
    FactRow mine[kFactRows] = {}, his[kFactRows] = {};
    FactSeen seen[kFactRoom] = {};
    SRWLOCK lock = SRWLOCK_INIT;
    FactLent lent[kFactRows] = {};
    Detour load, write, write2;
    volatile LONG dead = 0, refused = 0;
    LONG loads = -1;
    int at = 0, told = 0, taken = 0, back = 0, full = 0, own_moves = 0, seens = 0;
    bool on = false, based = false, was_running = false;
    LONG64 runs_at = 0, order_look = 0, open_at = 0;
    double worst = 0;
};
inline HostFacts g_host_facts;

struct FactTable { BYTE* entries; int room; SRWLOCK* lock; };
inline bool FactTableOf(BYTE* db, FactTable* t) {
    const BYTE* const all = Rd<const BYTE*>(db, 0x10);
    const Id world = Rd<Id>(g_echo.base, kEverybody);
    for (int i = 0; all && i < Rd<int>(db, 0x1C) && i < 65536; ++i) {
        const BYTE* const e = all + static_cast<size_t>(i) * 0x20;
        if (!Rd<uint32_t>(e, 0x18) || !(Rd<Id>(e, 0) == world)) continue;
        BYTE* const box = Rd<BYTE*>(e, 0x10) + 0x48;
        *t = {Rd<BYTE*>(box, 8), Rd<int>(box, 0x14), reinterpret_cast<SRWLOCK*>(g_echo.base + kFactShards + ((_mm_crc32_u64(0, reinterpret_cast<uint64_t>(box)) & 0x1F) << 6))};
        return t->entries && t->room > 0 && t->room <= 1 << 16;
    }
    return false;
}
inline bool FactTableNow(FactTable* t) {
    BYTE* const db = Rd<BYTE*>(g_echo.base, kFacts);
    if (!db) return false;
    AcquireSRWLockShared(reinterpret_cast<SRWLOCK*>(db + 8));
    const bool found = FactTableOf(db, t);
    ReleaseSRWLockShared(reinterpret_cast<SRWLOCK*>(db + 8));
    return found;
}
inline BYTE* FactEntry(const FactTable& t, const Id& id) {
    const uint32_t hash = static_cast<uint32_t>(_mm_crc32_u64(_mm_crc32_u64(0, id.lo), id.hi)) | 0x80000000u;
    for (int i = 0; i < t.room; ++i) {
        BYTE* const e = t.entries + static_cast<size_t>((hash + static_cast<uint32_t>(i)) % static_cast<uint32_t>(t.room)) * 0x18;
        const uint32_t h = Rd<uint32_t>(e, 0x14);
        if (!h) return nullptr;
        if (h == hash && Rd<Id>(e, 0) == id) return e;
    }
    return nullptr;
}
inline int FactValue(const FactTable& t, const Id& id, bool* saved = nullptr) {
    AcquireSRWLockShared(t.lock);
    const BYTE* const e = FactEntry(t, id);
    const int v = e ? e[0x10] != 0 : -1;
    if (saved) *saved = e && (e[0x11] & 1);
    ReleaseSRWLockShared(t.lock);
    return v;
}
inline FactSeen* SeenOf(HostFacts& s, const Id& id, bool make) {
    for (uint32_t i = 0, h = static_cast<uint32_t>(id.lo ^ id.hi >> 17); i < kFactRoom; ++i) {
        FactSeen& f = s.seen[(h + i) % kFactRoom];
        if (f.used && f.id == id) return &f;
        if (!f.used) return make && s.seens < kFactRoom / 2 ? (++s.seens, f = {id, 0, 0, 1, 0}, &f) : nullptr;
    }
    return nullptr;
}
inline void TellFact(HostFacts& s, const Id& id, bool on) {
    FactRow *room = nullptr, *old = nullptr;
    for (FactRow& r : s.mine) {
        if (r.state == 2 && r.id == id) return void((r.on = on, r.at = Now()));
        if (!r.state && !room) room = &r;
        if (r.state && (!old || r.at < old->at)) old = &r;
    }
    if (!room) return void((*old = {}, ++s.full));
    room->at = Now(), room->id = id, room->on = on, room->spare = 0, room->state = 2, ++s.told;
    Event("order's things: switch %08X is %s here, and so for everyone", Short(id), on ? "on" : "off");
}
template <class F> inline void LookOverFacts(HostFacts& s, const FactTable& t, F&& f) {
    struct Moved { Id id; BYTE on; } moved[64];
    int n = 0;
    AcquireSRWLockShared(t.lock);
    const int end = s.at + 512 < t.room ? s.at + 512 : t.room;
    for (; s.at < end && n < 64; ++s.at) {
        const BYTE* const e = t.entries + static_cast<size_t>(s.at) * 0x18;
        if (!Rd<uint32_t>(e, 0x14) || !(e[0x11] & 1)) continue;
        const Id id = Rd<Id>(e, 0);
        const BYTE on = e[0x10] != 0;
        FactSeen* const k = SeenOf(s, id, !s.based);
        if (!s.based) { if (k) k->on = on; continue; }
        if (!k || k->on != on) moved[n++] = {id, on};
    }
    ReleaseSRWLockShared(t.lock);
    if (s.at >= t.room) s.at = 0, s.based = true;
    for (int i = 0; i < n; ++i) f(moved[i].id, moved[i].on != 0);
}
inline void TellOrder(HostFacts& s, const FactTable& t) {
    EachRunningMain([&](const BYTE* o, const BYTE* r) {
        const auto tell = [&](const BYTE* fact) { if (fact && FactValue(t, IdOf(fact)) == 1) TellFact(s, IdOf(fact), true); };
        BYTE* const what = Rd<BYTE*>(o, 0x10);
        const int* const scenes = what ? Rd<const int* (*)(BYTE*)>(Rd<const BYTE*>(what, 0), 0x60)(what) : nullptr;
        const BYTE* const list = scenes ? Rd<const BYTE*>(reinterpret_cast<const BYTE*>(scenes), 8) : nullptr;
        for (int i = 0; list && i < *scenes && i < 256; ++i)
            if (const BYTE* const scene = Rd<const BYTE*>(list, 8 * i)) tell(Rd<const BYTE*>(scene, 0x30));
        const BYTE* const all = Rd<const BYTE*>(r, 0x20);
        for (int i = 0; all && i < Rd<int>(r, 0x18) && i < 256; ++i)
            if (const BYTE* const step = StepAt(all, i)) tell(Rd<const BYTE*>(step, 0x88)), tell(Rd<const BYTE*>(step, 0x90));
    });
}
inline void HostTells(HostFacts& s, const FactTable& t, LONG64 now) {
    if (now - s.order_look > g_echo.freq / 2) {
        s.order_look = now;
        bool runs = false;
        EachRunningMain([&](const BYTE*, const BYTE*) { runs = true; });
        if (runs) s.runs_at = now;
        if (runs && !s.was_running && s.based) {
            TellOrder(s, t);
            for (const FactSeen& f : s.seen)
                if (f.used && f.moved && SecondsOf(now - f.moved) < kOrderBefore) TellFact(s, f.id, f.on != 0);
        }
        if (s.based) s.was_running = runs;
    }
    const bool order = s.runs_at && SecondsOf(now - s.runs_at) < kOrderJust;
    LookOverFacts(s, t, [&](const Id& id, bool on) {
        if (FactSeen* const k = SeenOf(s, id, true)) k->on = on, k->moved = now;
        bool told = false;
        for (const FactRow& r : s.mine) told = told || (r.state == 2 && r.id == id);
        if (!told && !order) return;
        const int full = s.full;
        TellFact(s, id, on);
        if (s.full != full) if (FactSeen* const k = SeenOf(s, id, true)) k->on = !on;
    });
}
inline void GuestTakes(HostFacts& s, const FactTable& t, bool open, LONG64 now) {
    if (open) s.open_at = now;
    int lent = 0;
    for (const FactLent& l : s.lent) lent += l.used;
    LookOverFacts(s, t, [&](const Id& id, bool on) {
        FactSeen* const k = SeenOf(s, id, true);
        if (!k) return;
        if (!lent) return void((k->on = on, k->said = 0));
        for (const FactLent& l : s.lent)
            if (l.used && l.id == id) return;
        if (!k->said && s.own_moves++ < 40) Event("order's things: switch %08X went %s here by itself while the host's are lent", Short(id), on ? "on" : "off");
        k->said = 1;
    });
    if (!s.based) return;
    BYTE* const db = Rd<BYTE*>(g_echo.base, kFacts);
    struct Set { Id id; BYTE on; } set[kFactRows];
    int n = 0;
    if (!TryAcquireSRWLockExclusive(&s.lock)) return;
    const bool stays = open || (s.open_at && SecondsOf(now - s.open_at) < kFactsStay);
    if (open && !BrokenOnPurpose(kBreakHostFacts))
        for (const FactRow& r : s.his) {
            if (r.state != 2) continue;
            FactLent *mine = nullptr, *room = nullptr;
            for (FactLent& l : s.lent) {
                if (l.used && l.id == r.id) mine = &l;
                if (!l.used && !room) room = &l;
            }
            if (mine && mine->now == (r.on != 0)) continue;
            const int here = FactValue(t, r.id);
            if (!mine && here == static_cast<int>(r.on)) continue;
            if (!mine) {
                if (!room) { ++s.full; continue; }
                const FactSeen* const k = SeenOf(s, r.id, false);
                *room = {r.id, static_cast<BYTE>(k ? k->on : here == 1), 0, static_cast<BYTE>(here >= 0), 1}, mine = room, ++s.taken;
            }
            mine->now = r.on != 0, set[n++] = {r.id, mine->now};
        }
    for (FactLent& l : s.lent) {
        if (!l.used || n >= kFactRows) continue;
        bool told = false;
        for (const FactRow& r : s.his) told = told || (r.state == 2 && r.id == l.id);
        if (told ? stays : open ? false : stays) continue;
        set[n++] = {l.id, l.own}, l = {}, ++s.back;
    }
    ReleaseSRWLockExclusive(&s.lock);
    for (int i = 0; i < n; ++i) {
        Call<void>(kFactApply, db, g_echo.base + kEverybody, &set[i].id, static_cast<uint8_t>(set[i].on));
        Event("order's things: switch %08X is %s here now", Short(set[i].id), set[i].on ? "on" : "off");
    }
}
inline void HostFactsStep(bool world) {
    HostFacts& s = g_host_facts;
    if (!s.on || s.dead) return;
    Guarded(&s.dead, "the things of the host's order", [&] {
        const LONG64 now = Now();
        if (s.loads != ds2more::g_fact_loads) {
            if (!TryAcquireSRWLockExclusive(&s.lock)) return;
            memset(static_cast<void*>(s.lent), 0, sizeof(s.lent)), memset(static_cast<void*>(s.seen), 0, sizeof(s.seen)), memset(static_cast<void*>(s.mine), 0, sizeof(s.mine));
            s.loads = ds2more::g_fact_loads, s.at = s.seens = 0, s.based = s.was_running = false, s.runs_at = s.open_at = 0;
            ReleaseSRWLockExclusive(&s.lock);
        }
        const SkyIn line = SkyInNow(world && g_echo.sam_model);
        FactTable t;
        if (!line.world || g_echo.on_title || ds2more::g_story_visits || !FactTableNow(&t)) return;
        if (line.guest) {
            if (kSeat == 1) GuestTakes(s, t, line.two && line.open && line.his_at && line.micro - line.his_at <= kWordFor, now);
        } else if (line.tells) HostTells(s, t, now);
        const double took = SecondsOf(Now() - now) * 1e6;
        if (took > s.worst) s.worst = took;
    });
}

inline void SwapFacts(HostFacts& s, bool own) {
    if (BrokenOnPurpose(kBreakFactSave)) return;
    FactTable t;
    if (!FactTableNow(&t)) return;
    AcquireSRWLockExclusive(t.lock);
    for (const FactLent& l : s.lent) {
        BYTE* const e = l.used && l.had ? FactEntry(t, l.id) : nullptr;
        if (e) e[0x10] = own ? l.own : l.now, own ? InterlockedIncrement(&s.swapped) : 0;
    }
    ReleaseSRWLockExclusive(t.lock);
}
template <int Which> inline uint64_t FactWriteHook(void* a, void* stream, void* version, void* d) {
    HostFacts& s = g_host_facts;
    const auto original = reinterpret_cast<uint64_t (*)(void*, void*, void*, void*)>((Which ? s.write2 : s.write).call_original);
    AcquireSRWLockExclusive(&s.lock);
    Guarded(&s.dead, "his own switches go into his save", [&] { SwapFacts(s, true); });
    const uint64_t r = original(a, stream, version, d);
    Guarded(&s.dead, "the host's switches after a save", [&] { SwapFacts(s, false); });
    ReleaseSRWLockExclusive(&s.lock);
    InterlockedIncrement(&s.writes);
    return r;
}
inline uint64_t FactLoadHook(void* a, void* stream, void* c, void* d) {
    const uint64_t r = reinterpret_cast<uint64_t (*)(void*, void*, void*, void*)>(g_host_facts.load.call_original)(a, stream, c, d);
    InterlockedIncrement(&ds2more::g_fact_loads);
    return r;
}

constexpr Field kFactSent[] = {{offsetof(FactRow, id), 24, false}};
inline void SetFactTable(Tables* all, const TableSet& in) {
    FactRow* const rows = in.shells == g_shots.his ? g_host_facts.his : g_net.mine.shells && in.shells == g_net.mine.shells ? g_host_facts.mine : nullptr;
    if (!rows || all->tables < 17 || all->tables > kFactTable) return;
    FillTables(all, kFactTable);
    Table& t = all->table[kFactTable];
    all->tables = kFactTable + 1;
    t.first = reinterpret_cast<BYTE*>(rows), t.stride = sizeof(FactRow), t.slots = kFactRows, t.field = kFactSent, t.fields = ARRAYSIZE(kFactSent), t.with = nullptr;
    t.live = [](const Table&, const BYTE* e, int, uint64_t* key) { return *key = As<FactRow>(e).id.lo ^ As<FactRow>(e).id.hi | 1, As<FactRow>(e).state == 2; };
    t.begin = [](const Table&, BYTE* e) { As<FactRow>(e).state = 1; };
    t.good = [](const Table&, const BYTE* e) {
        const bool good = !None(As<FactRow>(e).id) && As<FactRow>(e).on <= 1;
        if (!good) InterlockedIncrement(&g_host_facts.refused);
        return good;
    };
    t.ready = [](const Table&, BYTE* e, uint64_t) { MemoryBarrier(), As<FactRow>(e).state = 2; };
    t.end = [](const Table&, BYTE* e) { As<FactRow>(e) = {}; };
}
inline void PrepareHostFacts(NearPage& page) {
    HostFacts& s = g_host_facts;
    if (kSeat != 1) return void(s.on = true);
    BYTE* const b = g_echo.base;
    static const BYTE load[] = {0x4C, 0x8B, 0xDC, 0x55, 0x53, 0x56, 0x48, 0x8B, 0xEC, 0x48, 0x83, 0xEC, 0x60}, write[] = {0x48, 0x89, 0x5C, 0x24, 0x20, 0x48, 0x89, 0x4C, 0x24, 0x08, 0x55, 0x56, 0x57},
                      write2[] = {0x48, 0x89, 0x5C, 0x24, 0x18, 0x48, 0x89, 0x4C, 0x24, 0x08, 0x55, 0x56, 0x57}, apply[] = {0x40, 0x53, 0x55, 0x56, 0x57, 0x41, 0x54, 0x41, 0x55, 0x41, 0x56, 0x41, 0x57, 0x48, 0x81, 0xEC, 0xC8};
    if (memcmp(b + kFactLoad, load, sizeof(load)) || memcmp(b + kFactWrite, write, sizeof(write)) || memcmp(b + kFactWrite2, write2, sizeof(write2)) || memcmp(b + kFactApply, apply, sizeof(apply))) return;
    const size_t used = page.used;
    s.on = s.load.Prepare(page, b + kFactLoad, reinterpret_cast<const void*>(&FactLoadHook), 6) && s.write.Prepare(page, b + kFactWrite, reinterpret_cast<const void*>(&FactWriteHook<0>), 5) &&
           s.write2.Prepare(page, b + kFactWrite2, reinterpret_cast<const void*>(&FactWriteHook<1>), 5);
    if (!s.on) page.used = used, s.load = s.write = s.write2 = {};
}
inline void CloseHostFacts() {
    for (Detour* d : {&g_host_facts.load, &g_host_facts.write, &g_host_facts.write2})
        if (d->target) d->Disable();
}
inline void OpenHostFacts() {
    HostFacts& s = g_host_facts;
    if (kSeat != 1 || !s.on || (s.load.Enable() && s.write.Enable() && s.write2.Enable())) return;
    CloseHostFacts(), s.on = false;
}
inline void LogHostFacts() {
    HostFacts& s = g_host_facts;
    int told = 0, lent = 0;
    for (const FactRow& r : s.mine) told += r.state == 2;
    for (const FactLent& l : s.lent) lent += l.used;
    if (g_log_now) g_log_now("order's things%s%s: told now %d (in all %d), lent now %d (in all %d, given back %d), moved here by themselves meanwhile %d | written into saves %ld times, own ones put in %ld | loads %ld, no room %d, refused %ld, worst %.0f us",
                             s.on ? "" : " (OFF: the game's code differs)", s.dead ? " (OFF AFTER A FAULT)" : "", told, s.told, lent, s.taken, s.back, s.own_moves, s.writes, s.swapped, ds2more::g_fact_loads, s.full, s.refused, s.worst);
}

}
