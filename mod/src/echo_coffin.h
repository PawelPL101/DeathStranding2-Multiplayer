#pragma once

namespace ds2more {

constexpr int kCoffins = 16, kCoffinRowsMax = 4;
struct CoffinHere {
    uint64_t name[2], id;
    uint32_t count, type, number;
    bool runs, mine;
    bool out;
    LONG64 seen, opened, number_at;
};
struct CoffinTold {
    uint64_t name[2];
    uint32_t count, type, number, runs;
    LONG64 opened;
};
struct Coffins {
    SRWLOCK lock = SRWLOCK_INIT;
    CoffinHere here[kCoffins] = {};
    CoffinTold told[kSeats + 1][kCoffinRowsMax] = {};
    volatile LONG opened = 0, opened_for_him = 0, came = 0, too_late = 0;
};
inline Coffins g_coffins;
inline CoffinHere* CoffinOf(const uint64_t* name) {
    for (CoffinHere& h : g_coffins.here)
        if (h.seen && h.name[0] == name[0] && h.name[1] == name[1]) return &h;
    return nullptr;
}

}

namespace ds2coop {

constexpr int kCoffinTable = 36;
constexpr uint32_t kCoffinStep = 0x1A8FED0, kCoffinCame = 0x1A9F780, kCoffinShape = 0x238D30, kCoffinFact = 0x148D40, kCoffinFacts = 0x62473C8, kCoffinMoment = 0x1A8F360, kTakeOut = 0x176A40;
constexpr double kCoffinFresh = 8;

struct CoffinRow {
    uint64_t id;
    BYTE state;
    Id name;
    uint32_t area, count, type, number;
    LONG64 opened;
    uint32_t runs, spare;
};
struct CameOut {
    uint64_t id;
    LONG64 there;
    bool led;
};
struct CoffinPart {
    CameOut out[16] = {};
    int gone = 0;
    CoffinRow mine[ds2more::kCoffinRowsMax] = {}, his[ds2more::kCoffinRowsMax] = {};
    Detour step, came;
    volatile LONG dead = 0, hook_dead = 0, refused = 0;
    bool on = false;
};
inline CoffinPart g_coffin;
struct CoffinNow { const BYTE* self; uint64_t name[2]; uint32_t count; };
inline thread_local CoffinNow t_coffin = {};

constexpr Field kCoffinSent[] = {{offsetof(CoffinRow, name), 32, false}, {offsetof(CoffinRow, opened), 8, true}, {offsetof(CoffinRow, runs), 8, false}};
inline void SetCoffinTable(Tables* all, const TableSet& in) {
    CoffinRow* const rows = in.shells == g_shots.his ? g_coffin.his : g_net.mine.shells && in.shells == g_net.mine.shells ? g_coffin.mine : nullptr;
    if (!rows || all->tables < 17 || all->tables > kCoffinTable) return;
    FillTables(all, kCoffinTable);
    Table& t = all->table[kCoffinTable];
    all->tables = kCoffinTable + 1;
    t.first = reinterpret_cast<BYTE*>(rows), t.stride = sizeof(CoffinRow), t.slots = ds2more::kCoffinRowsMax, t.field = kCoffinSent, t.fields = ARRAYSIZE(kCoffinSent), t.with = nullptr;
    t.live = [](const Table&, const BYTE* e, int, uint64_t* key) { return *key = As<CoffinRow>(e).id | 1ull << 63, As<CoffinRow>(e).state == 2; };
    t.begin = [](const Table&, BYTE* e) { As<CoffinRow>(e).state = 1; };
    t.good = [](const Table&, const BYTE* e) {
        const CoffinRow& r = As<CoffinRow>(e);
        const bool good = !None(r.name) && r.opened > 0 && r.type <= 1 && r.number <= 16 && r.count > 0 && r.count < 100000 && r.runs <= 1;
        if (!good) InterlockedIncrement(&g_coffin.refused);
        return good;
    };
    t.ready = [](const Table&, BYTE* e, uint64_t) { As<CoffinRow>(e).state = 2; };
    t.end = [](const Table&, BYTE* e) { As<CoffinRow>(e) = {}; };
}
inline bool CameOutOfOne(const BYTE* body, uint64_t id) {
    uint64_t name[2];
    return ds2more::CalledName(body, id, name);
}
struct OutNow { bool here, there, led; };
inline OutNow OutNowOf(uint64_t id) {
    for (const Person& p : g_people.mine) {
        if (p.state != 2 || p.id != id) continue;
        for (const Person& h : g_people.his)
            if (h.state == 2 && h.name == p.name && h.spot == p.spot) return {true, true, Leads(id)};
        return {true, false, false};
    }
    for (int i = 0; i < kBts; ++i) {
        const BtRow& r = g_bts.mine[i];
        if (r.state != 2 || r.id != id || g_bts.know[i].dead) continue;
        return {true, BtCalled(g_bts.his, r.name, r.area) != nullptr, g_bts.know[i].theirs};
    }
    return {};
}
inline void CoffinSeen(CoffinPart& s, uint64_t id, LONG64 now) {
    const BYTE* const body = PuppetBody(id);
    if (!body || !CameOutOfOne(body, id)) return;
    CameOut* room = nullptr;
    for (CameOut& o : s.out) {
        if (o.id == id) return;
        if (!o.id && !room) room = &o;
    }
    if (room) *room = {id, now, false};
}
inline void CoffinGone(CoffinPart& s, bool world) {
    const LONG64 now = Clock();
    if (!world || !g_two_pcs || !LeadInNow(world).world) return void(memset(s.out, 0, sizeof(s.out)));
    for (const Person& p : g_people.mine)
        if (p.state == 2) CoffinSeen(s, p.id, now);
    for (int i = 0; i < kBts; ++i)
        if (g_bts.mine[i].state == 2 && !g_bts.know[i].dead && g_bts.mine[i].id >> 56 == kHunterKind) CoffinSeen(s, g_bts.mine[i].id, now);
    for (CameOut& o : s.out) {
        if (!o.id) continue;
        const OutNow n = OutNowOf(o.id);
        BYTE* const body = n.here ? PuppetBody(o.id) : nullptr;
        if (!body) { o = {}; continue; }
        if (n.there) { o.there = now, o.led = n.led; continue; }
        if (!o.led || now - o.there < g_echo.freq / 3) continue;
        Call<void>(kTakeOut, Global(kBtWorld), body, 0, 0);
        o = {}, ++s.gone;
    }
}
inline void CoffinStep(bool world) {
    CoffinPart& s = g_coffin;
    if (!s.on || (!g_two_pcs && kSeat != 1)) return;
    Guarded(&s.dead, "who came out of a coffin goes for all", [&] { CoffinGone(s, world); });
    if (s.dead) return;
    ds2more::Coffins& w = ds2more::g_coffins;
    const BYTE* const co = Global(kAreaCoordinator);
    const uint32_t area = co ? Rd<uint16_t>(co, 0x50) : 0;
    const LONG64 now = Clock();
    AcquireSRWLockExclusive(&w.lock);
    for (int i = 0; i < ds2more::kCoffinRowsMax; ++i) {
        const CoffinRow& r = s.his[i];
        ds2more::CoffinTold& t = w.told[kSeat][i];
        t = {};
        if (!world || r.state != 2 || r.area != area) continue;
        memcpy(t.name, &r.name, 16), t.count = r.count, t.type = r.type, t.number = r.number, t.runs = r.runs, t.opened = r.opened;
    }
    for (CoffinRow& r : s.mine) {
        uint64_t name[2];
        memcpy(name, &r.name, 16);
        const ds2more::CoffinHere* const h = r.state == 2 ? ds2more::CoffinOf(name) : nullptr;
        if (r.state && (!world || !h || !h->mine || now - h->opened > g_echo.freq * 60)) r = {};
    }
    for (const ds2more::CoffinHere& h : w.here) {
        if (!world || !h.seen || !h.mine || !h.count || now - h.opened > g_echo.freq * 60) continue;
        Id name;
        memcpy(&name, h.name, 16);
        CoffinRow *row = nullptr, *room = nullptr;
        for (CoffinRow& r : s.mine) {
            if (r.state == 2 && r.name == name) row = &r;
            if (!r.state && !room) room = &r;
        }
        if (!row) row = room;
        if (!row) continue;
        row->id = h.id, row->name = name, row->area = area, row->count = h.count, row->type = h.type, row->number = h.number, row->opened = h.opened, row->runs = h.runs, row->state = 2;
    }
    ReleaseSRWLockExclusive(&w.lock);
}

inline void CoffinLooks(BYTE* self, bool on) {
    BYTE* const looks = Rd<BYTE*>(self, 0x60);
    BYTE* const v = Rd<BYTE*>(looks, 0x58) + static_cast<size_t>(Rd<int>(self, 0x78)) * 64;
    if (v[0xD] || (v[0x20] != 0) == on) return;
    const int n = Rd<int>(v, 8);
    v[0x20] = on;
    if (n != -1) Rd<void (*)(BYTE*, int, bool)>(Rd<const BYTE*>(looks, 0), 0x170)(looks, n, on);
}
inline void CoffinOpen(BYTE* self, uint32_t type) {
    BYTE* const looks = Rd<BYTE*>(self, 0x60);
    const uint32_t none = 0;
    memcpy(self + 0x84, &type, 4), memcpy(self + 0x94, &none, 4), memset(self + 0x90, 0, 2), memcpy(self + 0x88, &none, 4);
    CoffinLooks(self, true);
    Call<void>(kCoffinShape, looks, Rd<int>(self, 0x7C), static_cast<const void*>(self + 0x84));
    self[0x81] = 0, self[0x82] = 1, self[0x83] = 0;
    if (void* const asked = Rd<void*>(Rd<const BYTE*>(self, 0x30), 0x28)) Call<void>(kCoffinFact, Global(kCoffinFacts), Rd<BYTE*>(self, 0x48) + 0x10, asked, 0);
}
inline void CoffinShut(BYTE* self) { CoffinLooks(self, false), self[0x81] = 0, self[0x82] = 0, self[0x83] = 1, self[0x69] = 0; }
inline void CoffinLetOut(BYTE* self) {
    alignas(16) BYTE event[0x40] = {};
    memcpy(event + 0x10, Rd<const BYTE*>(self, 0x30) + 0x1C0, 8);
    Call<void>(kCoffinMoment, self, static_cast<void*>(event));
}
inline ds2more::CoffinHere* CoffinRoom(const uint64_t* name) {
    ds2more::CoffinHere* old = nullptr;
    for (ds2more::CoffinHere& h : ds2more::g_coffins.here)
        if (!old || h.seen < old->seen) old = &h;
    *old = {}, memcpy(old->name, name, 16);
    return old;
}
inline void CoffinStepHook(BYTE* self, float dt) {
    const auto original = reinterpret_cast<void (*)(BYTE*, float)>(g_coffin.step.call_original);
    CoffinPart& s = g_coffin;
    ds2more::Coffins& w = ds2more::g_coffins;
    BYTE* const body = Rd<BYTE*>(self, 0x48);
    if (!s.on || s.hook_dead || g_echo.off || !body || !Rd<BYTE*>(self, 0x60) || !Rd<BYTE*>(self, 0x30)) return original(self, dt);
    ds2more::CoffinTold t = {};
    bool open = false, let_out = false, shut = false, follows = false;
    __try {
        uint64_t name[2];
        memcpy(name, body + 0x288, 16);
        if (name[0] | name[1]) {
            const uint64_t id = Rd<uint64_t>(body, 0x320);
            const bool runs = self[0x82];
            const LONG64 now = Clock();
            AcquireSRWLockExclusive(&w.lock);
            for (int seat = 1; seat <= ds2more::kSeats; ++seat)
                for (const ds2more::CoffinTold& x : w.told[seat])
                    if (x.count > t.count && x.name[0] == name[0] && x.name[1] == name[1]) t = x;
            ds2more::CoffinHere* h = ds2more::CoffinOf(name);
            if (!h && (runs || t.count)) h = CoffinRoom(name);
            if (h) {
                h->id = id, h->seen = now;
                if (runs && !h->runs) h->count = (t.count > h->count ? t.count : h->count) + 1, h->opened = now, h->type = Rd<uint32_t>(self, 0x84), h->number = 0, h->mine = true, InterlockedIncrement(&w.opened);
                if (t.count > h->count) {
                    open = t.runs && !runs && now - t.opened < static_cast<LONG64>(kCoffinFresh * static_cast<double>(g_echo.freq));
                    if (!open) InterlockedIncrement(&w.too_late);
                    h->count = t.count, h->type = t.type, h->opened = t.opened, h->number_at = 0, h->out = !open, h->mine = false;
                }
                if (h->mine) {
                    if (runs && self[0x90]) h->number = Rd<uint32_t>(self, 0x98);
                } else if (t.count == h->count && t.number) {
                    if (!h->number_at) h->number_at = now;
                    if (!h->out && self[0x90]) h->out = true;
                    if (!h->out && !open && now - h->number_at > g_echo.freq / 5) let_out = h->out = true;
                    shut = runs && !open && !let_out && !t.runs && h->out && (!self[0x90] || self[0x90] > 2);
                    if (Rd<uint32_t>(self, 0x98) != t.number && (self[0x90] == 1 || self[0x90] == 2)) memcpy(self + 0x98, &t.number, 4);
                    follows = true;
                }
                h->runs = runs || open || let_out;
                if (h->runs || follows) t_coffin = {self, {name[0], name[1]}, h->count};
            }
            ReleaseSRWLockExclusive(&w.lock);
            if (open) CoffinOpen(self, t.type), InterlockedIncrement(&w.opened_for_him);
            if (let_out) CoffinLetOut(self);
            if (shut) CoffinShut(self);
            if (follows && (self[0x90] == 1 || self[0x90] == 2)) self[0x81] = self[0x82] = 1;
        }
    } __except (FeatureFault(GetExceptionInformation(), &s.hook_dead, "a Deng opens its coffin for all")) {
    }
    original(self, dt);
    t_coffin = {};
}
inline void CoffinCameHook(BYTE* list, BYTE* body) {
    const CoffinNow now = t_coffin;
    if (now.self && body && !g_coffin.hook_dead) {
        __try {
            uint64_t name[2] = {now.name[0] ^ (now.count * 0x9E3779B97F4A7C15ull), now.name[1] ^ ((Rd<uint32_t>(now.self, 0x94) + 1) * 0xC2B2AE3D27D4EB4Full)};
            ds2more::NameCalled(body, name);
            InterlockedIncrement(&ds2more::g_coffins.came);
        } __except (FeatureFault(GetExceptionInformation(), &g_coffin.hook_dead, "one who comes out of a Deng's coffin gets a name")) {
        }
    }
    reinterpret_cast<void (*)(BYTE*, BYTE*)>(g_coffin.came.call_original)(list, body);
}
inline void PrepareCoffin(NearPage& page) {
    CoffinPart& s = g_coffin;
    if (kSeat != 1) return void(s.on = true);
    static const BYTE step[] = {0x40, 0x53, 0x48, 0x83, 0xEC, 0x70, 0x80, 0xB9, 0x82, 0x00, 0x00, 0x00, 0x00}, came[] = {0x48, 0x83, 0xEC, 0x48, 0x48, 0x85, 0xD2};
    BYTE* const b = g_echo.base;
    if (memcmp(b + kCoffinStep, step, sizeof(step)) || memcmp(b + kCoffinCame, came, sizeof(came))) return;
    const size_t used = page.used;
    s.on = s.step.Prepare(page, b + kCoffinStep, reinterpret_cast<const void*>(&CoffinStepHook), 13) && s.came.Prepare(page, b + kCoffinCame, reinterpret_cast<const void*>(&CoffinCameHook), 7);
    if (!s.on) page.used = used, s.step = s.came = {};
}
inline void CloseCoffin() {
    for (Detour* d : {&g_coffin.step, &g_coffin.came})
        if (d->target) d->Disable();
}
inline void OpenCoffin() {
    if (kSeat != 1 || !g_coffin.on || (g_coffin.came.Enable() && g_coffin.step.Enable())) return;
    CloseCoffin(), g_coffin.on = false;
}
inline void LogCoffin() {
    const CoffinPart& s = g_coffin;
    const ds2more::Coffins& w = ds2more::g_coffins;
    if (!g_log_now || !(w.opened || w.opened_for_him || w.too_late || s.dead || s.hook_dead || !s.on)) return;
    g_log_now("Dengs' coffins%s%s: opened by themselves %ld, for him %ld, too late for it %ld | came out %ld, gone with his %d | refused %ld", s.on ? "" : " (OFF: the game's code differs)", s.dead || s.hook_dead ? " (OFF AFTER A FAULT)" : "",
              w.opened, w.opened_for_him, w.too_late, w.came, s.gone, s.refused);
}

}
