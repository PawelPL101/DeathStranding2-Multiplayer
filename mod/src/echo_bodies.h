#pragma once

namespace ds2coop {

constexpr int kBodyTable = 54, kBodies = 64, kBodiesKnown = 192;
constexpr uint32_t kMenManager = 0x623F348, kMenVtable = 0x3355360, kMenWriter = 0x1A3C7D0;
constexpr uint32_t kManState = 0x1AF2640, kManUnmark = 0x1AF2930, kManTells = 0x1359E0;
constexpr uint32_t kIntoBag = 0x31EC500, kIntoBagNote = 0x560305BE;
constexpr uint32_t kClocks = 0x623E5F0;
constexpr uint32_t kBodyBag = 0x37F93B2, kInBag = 0x400;
constexpr int kInBagMark = 11, kRecordOfMan = 0xB8, kMenMost = 8192;
constexpr LONG kKillsHim = 3;

enum BodyIs : uint32_t { kBodyNone, kBodyLies, kBodyBagged, kBodyGone };
struct BodyRow {
    BYTE state;
    uint32_t name, is;
    float at[3];
};
struct BodyKnown {
    uint32_t name;
    BodyIs is;
    bool his;
    bool was_his;
    bool kept;
    bool bag_here;
    bool gone_there;
    LONG64 asked;
    LONG64 copy_at;
    LONG64 lost_at;
    uint64_t id;
    BYTE before[kRecordOfMan];
};
struct Bodies {
    BodyRow mine[kBodies] = {}, his[kBodies] = {};
    BodyKnown known[kBodiesKnown] = {};
    SRWLOCK lock = SRWLOCK_INIT;
    Detour writer;
    BYTE* copy = nullptr;
    const BYTE* list = nullptr;
    LONG64 looked = 0;
    volatile LONG dead = 0, save_dead = 0, refused = 0, saves = 0, kept_out = 0, unbagged_in = 0;
    bool on = false;
    int told = 0, no_room = 0;
    int gated = 0, killed = 0, asked = 0, bagged = 0, gone = 0, clocks = 0, back = 0, far_off = 0, copies_gone = 0;
};
inline Bodies g_bodies;

constexpr Field kBodySent[] = {{offsetof(BodyRow, name), 20, false}};
inline void SetBodyTable(Tables* all, const TableSet& in) {
    BodyRow* const rows = in.shells == g_shots.his ? g_bodies.his : g_net.mine.shells && in.shells == g_net.mine.shells ? g_bodies.mine : nullptr;
    if (!rows || all->tables < 17 || all->tables > kBodyTable) return;
    FillTables(all, kBodyTable);
    Table& t = all->table[kBodyTable];
    all->tables = kBodyTable + 1;
    t.first = reinterpret_cast<BYTE*>(rows), t.stride = sizeof(BodyRow), t.slots = kBodies, t.field = kBodySent, t.fields = 1, t.with = nullptr;
    t.live = [](const Table&, const BYTE* e, int, uint64_t* key) { return *key = As<BodyRow>(e).name | 1ull << 63, As<BodyRow>(e).state == 2; };
    t.begin = [](const Table&, BYTE* e) { As<BodyRow>(e).state = 1; };
    t.good = [](const Table&, const BYTE* e) {
        const BodyRow& r = As<BodyRow>(e);
        bool good = r.name && r.is >= kBodyLies && r.is <= kBodyGone;
        for (const float v : r.at) good = good && fabsf(v) < 1e5f;
        if (!good) InterlockedIncrement(&g_bodies.refused);
        return good;
    };
    t.ready = [](const Table&, BYTE* e, uint64_t) { As<BodyRow>(e).state = 2; };
    t.end = [](const Table&, BYTE* e) { As<BodyRow>(e) = {}; };
}

struct Men { BYTE* records; int count; const int* names; int name_n; };
inline bool MenNow(const BYTE* u, Men* m) {
    if (!u || Rd<const BYTE*>(u, 0) != g_echo.base + kMenVtable) return false;
    *m = {Rd<BYTE*>(u, 0x80), Rd<int>(u, 0x78), Rd<const int*>(u, 8), Rd<int>(u, 0x14)};
    return m->records && m->names && m->count > 0 && m->count < kMenMost && m->name_n > 0 && m->name_n < 4 * kMenMost;
}
inline BYTE* RecordOfMan(const Men& m, uint32_t name) {
    for (int i = 0; i < m.name_n; ++i)
        if (m.names[i * 3 + 2] && static_cast<uint32_t>(m.names[i * 3]) == name) return m.names[i * 3 + 1] >= 0 && m.names[i * 3 + 1] < m.count ? m.records + static_cast<size_t>(m.names[i * 3 + 1]) * kRecordOfMan : nullptr;
    return nullptr;
}
inline BodyIs BodyOfRecord(const BYTE* r) {
    const int state = Rd<int>(r, 0x8C);
    return state == 5 ? kBodyGone : state != 3 ? kBodyNone : Rd<uint32_t>(r, 0x90) & kInBag ? kBodyBagged : kBodyLies;
}
inline BodyKnown* KnownBody(uint32_t name) {
    for (BodyKnown& k : g_bodies.known)
        if (name && k.name == name) return &k;
    return nullptr;
}
inline BodyKnown* NewBody(uint32_t name) {
    for (BodyKnown& k : g_bodies.known)
        if (!k.name) return k = {}, k.name = name, &k;
    return ++g_bodies.no_room, nullptr;
}

inline uint32_t ManInBag(const BYTE* piece) {
    const uint64_t id = Rd<uint64_t>(piece, 0xB8);
    for (const BodyKnown& k : g_bodies.known)
        if (k.name && k.id && k.id == id) return k.name;
    BYTE *const body = PuppetBody(id), *const low = body ? BanditLow(body) : nullptr;
    return low ? Rd<uint32_t>(low, 0x5C) : 0;
}
inline bool IsBag(const BYTE* piece) {
    const BYTE* const item = Rd<const BYTE*>(piece, 0x38);
    return item && Rd<uint32_t>(item, 0x44) == kBodyBag;
}
inline bool BagMayBeMade(uint32_t name, uint64_t* id) {
    const BodyKnown* const k = KnownBody(name);
    *id = k && k->id ? k->id : ~0ull;
    BYTE *const body = *id != ~0ull ? PuppetBody(*id) : nullptr, *const low = body ? BanditLow(body) : nullptr;
    if (!low) return *id = ~0ull, k != nullptr;
    return Rd<int>(low, 0x2D8) == 3;
}
inline bool BagGoneThere(uint32_t name) {
    const BodyKnown* const k = KnownBody(name);
    return k && k->gone_there;
}
inline void BagIsUsedUp(uint32_t name) {
    if (BodyKnown* const k = KnownBody(name)) k->is = kBodyGone;
}

inline const Person* ManHere(uint32_t name) {
    const Person* one = nullptr;
    for (const Person& p : g_people.mine)
        if (p.state == 2 && p.name == name) { if (one) return nullptr; one = &p; }
    return one;
}
inline void ClockStaysFull(const BYTE* low, const BYTE* r, uint32_t name) {
    BYTE* const clocks = Global(kClocks);
    const int at = low && Rd<int>(low, 0x5D0) >= 0 ? Rd<int>(low, 0x5D0) : Rd<int>(r, 0x9C);
    BYTE* const all = clocks ? Rd<BYTE*>(clocks, 0x10) : nullptr;
    if (!all || at < 0 || at >= Rd<int>(clocks, 8) || Rd<uint32_t>(all + static_cast<size_t>(at) * 16, 4) != name) return;
    memcpy(all + static_cast<size_t>(at) * 16, clocks + 0x30, 4), ++g_bodies.clocks;
}
inline void IntoBag(BYTE* body) {
    alignas(16) uint64_t note[6] = {reinterpret_cast<uint64_t>(g_echo.base + kIntoBag), 0, kIntoBagNote, 0, 0, 0};
    Call<void>(kManTells, static_cast<void*>(body), static_cast<void*>(note));
}
inline void MarkRecord(BYTE* r, uint32_t set, uint32_t clear) {
    const uint32_t marks = (Rd<uint32_t>(r, 0x90) | set) & ~clear;
    memcpy(r + 0x90, &marks, 4);
}
inline bool CopyWentAway(BodyKnown& k, BYTE* r, LONG64 now) {
    if (k.is == kBodyGone || !k.copy_at || BodyOfRecord(r) != kBodyGone) return k.lost_at = 0, false;
    if (!k.lost_at) k.lost_at = now;
    if (now - k.lost_at < g_echo.freq / 2) return true;
    const Person* const man = ManHere(k.name);
    BYTE *const body = man ? PuppetBody(man->id) : nullptr, *const low = body ? BanditLow(body) : nullptr;
    const int three = 3;
    const uint32_t why = Rd<uint32_t>(r, 0x50) & ~4u;
    if (low) Call<void>(kManState, static_cast<void*>(low), 3);
    memcpy(r + 0x8C, &three, 4), memcpy(r + 0x50, &why, 4), MarkRecord(r, kInBag, 0);
    return k.lost_at = 0, ++g_bodies.copies_gone, true;
}
inline void BodyAsKnown(BodyKnown& k, BYTE* r, const BodyRow* told, const double* me, LONG64 now) {
    Bodies& b = g_bodies;
    const BodyIs is = BodyOfRecord(r);
    const Person* const man = ManHere(k.name);
    BYTE *const body = man ? PuppetBody(man->id) : nullptr, *const low = body ? BanditLow(body) : nullptr;
    if (low) k.id = man->id;
    if (k.his && is >= kBodyLies) ClockStaysFull(low, r, k.name);
    if (is >= k.is) return;
    if (!low) {
        const double x = Rd<double>(r, 0) - me[0], y = Rd<double>(r, 8) - me[1];
        if (man || x * x + y * y < 700.0 * 700) return;
        const int state = k.is == kBodyGone ? 5 : 3, none = -1;
        if (is == kBodyNone && told)
            for (size_t i = 0; i < 3; ++i) { const double v = told->at[i]; memcpy(r + i * 8, &v, 8); }
        memcpy(r + 0x8C, &state, 4), memcpy(r + 0x9C, &none, 4), ++b.far_off;
        return MarkRecord(r, k.is == kBodyLies ? 0 : kInBag, 0);
    }
    const int state = Rd<int>(low, 0x2D8);
    if (state != 3 && state != 5) {
        if (Rd<uint32_t>(low, 0x68) & 0x14 || Rd<uint64_t>(body, 0x98) >> 9 & 1 || now - k.asked < g_echo.freq * 6 / 10) return;
        BYTE* const part = g_sleep_runs ? PuppetPart(body, kTypeBanditDamage) : nullptr;
        if (part && Rd<const BYTE*>(Rd<const BYTE*>(part, 0), 0x90) == g_echo.base + kHitPerson && AskHit(static_cast<LONG64>(man->id), kKillsHim, now)) k.asked = now, ++b.asked;
        return;
    }
    if (state == 3 && is == kBodyNone) return void(++b.killed);
    if (state == 3 && !(Rd<uint32_t>(low, 0x2DC) & kInBag)) IntoBag(body), MarkRecord(r, kInBag, 0), ++b.bagged;
    if (k.is == kBodyGone && state == 3) {
        const int five = 5;
        const uint32_t why = Rd<uint32_t>(r, 0x50) | 4;
        Call<void>(kManState, static_cast<void*>(low), 5);
        memcpy(r + 0x8C, &five, 4), memcpy(r + 0x50, &why, 4), ++b.gone;
    }
}
inline void LookAtBags(Bodies& b) {
    const BYTE* const m = Global(kCargoManager);
    const Ledger& l = g_ledger;
    for (BodyKnown& k : b.known) k.bag_here = false;
    for (int i = 0; m && l.entry && i < l.knowns; ++i) {
        const LedgerEntry& e = l.entry[l.known[i]];
        if (!e.id || e.hash != kBodyBag) continue;
        const BYTE* const p = PlaceAt(m, l.known[i]);
        BodyKnown* const k = p && Rd<uint64_t>(p, 0x18) == e.id ? KnownBody(ManInBag(p)) : nullptr;
        if (!k) continue;
        if (e.stand_in) { k->copy_at = Clock(); continue; }
        k->bag_here = true, k->copy_at = 0;
        if (k->his && !GateHolds(e.id)) b.gated += CargoGateToo(e.id, e.hash);
    }
}
inline void BodiesStep(Bodies& b, BYTE* u, const Men& men, const double* me, bool open, LONG64 now) {
    if (u != b.list) b.list = u, memset(static_cast<void*>(b.known), 0, sizeof(b.known));
    static BYTE* record_of[kBodiesKnown];
    LookAtBags(b);
    AcquireSRWLockExclusive(&b.lock);
    __try {
        for (BodyKnown& k : b.known) k.was_his = false;
        if (open)
            for (const BodyRow& h : b.his) {
                if (h.state != 2) continue;
                BodyKnown* k = KnownBody(h.name);
                if (!k) {
                    BYTE* const r = RecordOfMan(men, h.name);
                    const BodyIs is = r ? BodyOfRecord(r) : kBodyGone;
                    if (h.is == kBodyGone || is == kBodyGone || !(k = NewBody(h.name))) continue;
                    k->is = is, k->his = is == kBodyNone;
                    if (k->his) memcpy(k->before, r, kRecordOfMan), k->kept = true;
                }
                k->was_his = true;
                if (h.is > k->is) k->is = static_cast<BodyIs>(h.is), k->gone_there = h.is == kBodyGone;
            }
        for (int i = 0; i < men.name_n; ++i) {
            const int* const n = men.names + i * 3;
            if (!n[2] || n[1] < 0 || n[1] >= men.count) continue;
            const BYTE* const r = men.records + static_cast<size_t>(n[1]) * kRecordOfMan;
            const BodyIs is = BodyOfRecord(r);
            if (is == kBodyNone) continue;
            BodyKnown* k = KnownBody(static_cast<uint32_t>(n[0]));
            if (!k && (is == kBodyGone || !(k = NewBody(static_cast<uint32_t>(n[0]))))) continue;
            if (is == kBodyGone && k->is != kBodyGone && k->copy_at) continue;
            if (is > k->is) k->is = is;
        }
    } __finally {
        ReleaseSRWLockExclusive(&b.lock);
    }
    for (int i = 0; i < kBodiesKnown; ++i) {
        BodyKnown& k = b.known[i];
        BYTE* const r = record_of[i] = k.name ? RecordOfMan(men, k.name) : nullptr;
        if (!r) continue;
        if (CopyWentAway(k, r, now)) continue;
        const BodyIs is = BodyOfRecord(r);
        const Person* const man = ManHere(k.name);
        if (is == kBodyNone && !k.was_his && !(k.asked && now - k.asked < g_echo.freq * 3)) {
            AcquireSRWLockExclusive(&b.lock), k = {}, ReleaseSRWLockExclusive(&b.lock);
            continue;
        }
        if (man) k.id = man->id;
        if (!open && !k.his && is == kBodyBagged && !k.bag_here) {
            BYTE *const body = man ? PuppetBody(man->id) : nullptr, *const low = body ? BanditLow(body) : nullptr;
            if (low) Call<void>(kManUnmark, static_cast<void*>(low), kInBagMark);
            MarkRecord(r, 0, kInBag), k.is = kBodyLies, ++b.back;
            continue;
        }
        const BodyRow* told = nullptr;
        for (const BodyRow& h : b.his)
            if (h.state == 2 && h.name == k.name) told = &h;
        BodyAsKnown(k, r, told, me, now);
    }
    b.told = 0;
    bool taken[kBodiesKnown] = {};
    for (BodyRow& m : b.mine) {
        int k = 0;
        while (k < kBodiesKnown && (m.state != 2 || b.known[k].name != m.name)) ++k;
        if (!open || k == kBodiesKnown || !record_of[k] || BodyOfRecord(record_of[k]) == kBodyNone) { m = {}; continue; }
        taken[k] = true, m.is = b.known[k].is, ++b.told;
    }
    for (int k = 0; open && k < kBodiesKnown; ++k) {
        if (taken[k] || !b.known[k].name || !record_of[k] || BodyOfRecord(record_of[k]) == kBodyNone) continue;
        BodyRow* free = nullptr;
        for (BodyRow& m : b.mine)
            if (!m.state) { free = &m; break; }
        if (!free) { ++b.no_room; break; }
        free->name = b.known[k].name, free->is = b.known[k].is, free->state = 2, ++b.told;
        for (size_t i = 0; i < 3; ++i) free->at[i] = static_cast<float>(Rd<double>(record_of[k], i * 8));
    }
}
inline void BodiesStep(bool world) {
    Bodies& b = g_bodies;
    if (!b.on || b.dead) return;
    const LONG64 now = Clock();
    if (g_echo.on_title) {
        if (!b.list) return;
        AcquireSRWLockExclusive(&b.lock);
        b.list = nullptr, memset(static_cast<void*>(b.known), 0, sizeof(b.known)), memset(static_cast<void*>(b.mine), 0, sizeof(b.mine));
        return ReleaseSRWLockExclusive(&b.lock);
    }
    if (!g_two_pcs || now - b.looked < g_echo.freq / 8) return;
    b.looked = now;
    Guarded(&b.dead, "bodies are the same ones for both", [&] {
        BYTE *const manager = Global(kMenManager), *const u = manager ? Rd<BYTE*>(manager, 0x168) : nullptr, *const sam = static_cast<BYTE*>(g_echo.sam_model ? g_echo.sam_entity : nullptr);
        Men men;
        if (!world || !sam || !g_echo.sam_model || !MenNow(u, &men)) return;
        double me[3];
        memcpy(me, sam + 0xE8, 24);
        BodiesStep(b, u, men, me, g_pair.open, now);
    });
}

inline bool MenForSave(Bodies& b, const BYTE* u, BYTE* list) {
    Men men;
    if (b.save_dead || !b.copy || !MenNow(u, &men)) return false;
    bool any = false;
    Guarded(&b.save_dead, "his dead stay out of the save", [&] {
        AcquireSRWLockShared(&b.lock);
        __try {
            for (const BodyKnown& k : b.known) any = any || k.name;
            if (!any) return;
            memcpy(list, u, 0x100), memcpy(b.copy, men.records, static_cast<size_t>(men.count) * kRecordOfMan);
            const Men mine = {b.copy, men.count, men.names, men.name_n};
            for (const BodyKnown& k : b.known) {
                BYTE* const r = k.name ? RecordOfMan(mine, k.name) : nullptr;
                if (!r || BodyOfRecord(r) == kBodyNone) continue;
                if (k.his && k.kept) memcpy(r, k.before, kRecordOfMan), InterlockedIncrement(&b.kept_out);
                else if (!k.his && BodyOfRecord(r) == kBodyBagged && !k.bag_here) MarkRecord(r, 0, kInBag), InterlockedIncrement(&b.unbagged_in);
            }
            memcpy(list + 0x80, &b.copy, 8);
        } __finally {
            ReleaseSRWLockShared(&b.lock);
        }
    });
    return any && !b.save_dead;
}
inline void MenWriterHook(BYTE* u, void* stream) {
    static SRWLOCK one = SRWLOCK_INIT;
    AcquireSRWLockExclusive(&one);
    alignas(32) BYTE list[0x100];
    InterlockedIncrement(&g_bodies.saves);
    reinterpret_cast<void (*)(BYTE*, void*)>(g_bodies.writer.call_original)(MenForSave(g_bodies, u, list) ? list : u, stream);
    ReleaseSRWLockExclusive(&one);
}
inline void PrepareBodies(NearPage& page) {
    static const struct { uint32_t at; BYTE n, bytes[16]; } known[] = {
        {kMenWriter, 15, {0x48, 0x89, 0x5C, 0x24, 0x08, 0x48, 0x89, 0x6C, 0x24, 0x10, 0x48, 0x89, 0x74, 0x24, 0x18}},
        {0x1A3C870, 7, {0x4C, 0x69, 0xC0, 0xB8, 0x00, 0x00, 0x00}},
        {0x1A3C87A, 7, {0x4C, 0x03, 0x87, 0x80, 0x00, 0x00, 0x00}},
        {0x1A3C95E, 7, {0x41, 0x8B, 0x80, 0x90, 0x00, 0x00, 0x00}},
        {0x1A3C89C, 7, {0x41, 0x8B, 0x80, 0x9C, 0x00, 0x00, 0x00}},
        {0x1A3C52B, 4, {0x83, 0x7F, 0xF0, 0x03}},
        {0x1A3C4FA, 3, {0x83, 0x3F, 0xFF}},
        {0xBFE4D7, 4, {0x83, 0x7F, 0x08, 0x00}}, {0xBFE4DD, 8, {0x48, 0xC1, 0xE0, 0x04, 0x48, 0x03, 0x47, 0x10}}, {0xBFE4E7, 4, {0x83, 0x78, 0x04, 0xFF}},
        {0x1A3C51D, 5, {0xC5, 0xFA, 0x10, 0x48, 0x30}},
        {kManState + 0x1D, 6, {0x89, 0x9F, 0xD8, 0x02, 0x00, 0x00}},
        {kManUnmark + 0x3C, 7, {0x41, 0x21, 0x90, 0xDC, 0x02, 0x00, 0x00}},
        {0x1AFA106, 10, {0xF7, 0x81, 0xDC, 0x02, 0x00, 0x00, 0x00, 0x04, 0x00, 0x00}},
        {kManTells, 3, {0x45, 0x33, 0xC0}},
    };
    bool same = true;
    for (const auto& k : known)
        if (memcmp(g_echo.base + k.at, k.bytes, k.n)) same = false, Event("bodies: the game's code differs at %X", k.at);
    Bodies& b = g_bodies;
    if (same && !b.copy) b.copy = static_cast<BYTE*>(VirtualAlloc(nullptr, static_cast<size_t>(kMenMost) * kRecordOfMan, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
    b.on = same && b.copy && b.writer.Prepare(page, g_echo.base + kMenWriter, reinterpret_cast<const void*>(&MenWriterHook), 5);
}
inline void OpenBodies() {
    Bodies& b = g_bodies;
    if (b.on) b.on = g_want_apart && b.writer.Enable();
}
inline void LogBodies() {
    const Bodies& b = g_bodies;
    int known = 0, his = 0, is[4] = {};
    for (const BodyKnown& k : b.known) known += k.name != 0, his += k.name && k.his, is[k.is & 3] += k.name != 0;
    if (g_log_now)
        g_log_now("bodies%s%s%s: known %d (lie %d, in a bag %d, gone %d), killed by him %d, told %d, no room %d, bags kept out %d | made dead here %d after %d hits, far off %d, bagged %d, gone %d, clocks kept full %d, bag went with him %d, only my copy of the bag went %d | saves %ld, kept out %ld, "
                  "lying in the save %ld, refused %ld",
                  b.on ? "" : " (OFF)", b.dead ? " (OFF AFTER A FAULT)" : "", b.save_dead ? " (SAVE: OFF AFTER A FAULT)" : "", known, is[1], is[2], is[3], his, b.told, b.no_room, b.gated, b.killed, b.asked, b.far_off, b.bagged, b.gone, b.clocks, b.back, b.copies_gone, b.saves,
                  b.kept_out, b.unbagged_in, b.refused);
}

}
