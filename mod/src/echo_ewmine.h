#pragma once

namespace ds2more {

constexpr int kEwHere = 48, kEwLeads = 16;
enum EwPhase : uint32_t { kEwIdle = 0, kEwNotices = 1, kEwDrills = 2, kEwBurst = 4, kEwDisarmed = 5 };
struct EwHere {
    uint64_t name[2], id;
    uint32_t phase;
    bool led;
    double at[3];
    float turn[9];
    LONG64 seen, over;
};
struct EwLead {
    uint64_t name[2];
    uint32_t phase, turn;
    double at[3], pace[3];
    LONG64 time;
};
struct EwMines {
    SRWLOCK lock = SRWLOCK_INIT;
    EwHere here[kEwHere] = {};
    EwLead lead[kSeats + 1][kEwLeads] = {};
    volatile LONG64 open_until = 0;
    volatile LONG woke = 0, burst = 0, disarmed = 0, quiet = 0, held = 0, begun = 0, steps = 0;
    double worst = 0;
};
inline EwMines g_ew;
inline EwHere* EwFind(const uint64_t* name) {
    for (EwHere& h : g_ew.here)
        if (h.id && h.name[0] == name[0] && h.name[1] == name[1]) return &h;
    return nullptr;
}

}

namespace ds2coop {

constexpr int kEwTable = 35, kEwRows = 16;
constexpr uint32_t kEwStep = 0x19B6F00, kEwBursts = 0x19B7340, kEwDisarms = 0x19B7A70, kTypeEwMine = 0x444D970;
constexpr double kEwKept = 900, kEwFresh = 4;

struct EwRow {
    uint64_t id;
    BYTE state;
    LONG64 sent;
    Id name;
    uint32_t area, phase;
    LONG64 time;
    int32_t at[3];
    uint32_t turn;
};
struct EwNews {
    Id name;
    LONG64 time;
    int32_t at[3];
    double pace[3];
};
struct Ews {
    EwRow mine[kEwRows] = {}, his[kEwRows] = {};
    EwNews news[kEwRows] = {};
    Detour step, bursts;
    volatile LONG dead = 0, hook_dead = 0, refused = 0;
    bool on = false;
    int told = 0, both = 0;
};
inline Ews g_ews;
inline thread_local const BYTE* t_ew_led = nullptr;

constexpr Field kEwSent[] = {{offsetof(EwRow, name), 24, false}, {offsetof(EwRow, time), 8, true}, {offsetof(EwRow, at), 16, false}};
inline void SetEwTable(Tables* all, const TableSet& in) {
    EwRow* const rows = in.shells == g_shots.his ? g_ews.his : g_net.mine.shells && in.shells == g_net.mine.shells ? g_ews.mine : nullptr;
    if (!rows || all->tables < 17 || all->tables > kEwTable) return;
    FillTables(all, kEwTable);
    Table& t = all->table[kEwTable];
    all->tables = kEwTable + 1;
    t.first = reinterpret_cast<BYTE*>(rows), t.stride = sizeof(EwRow), t.slots = kEwRows, t.field = kEwSent, t.fields = ARRAYSIZE(kEwSent), t.with = nullptr;
    t.live = [](const Table&, const BYTE* e, int, uint64_t* key) { return *key = As<EwRow>(e).id | 1ull << 63, As<EwRow>(e).state == 2; };
    t.begin = [](const Table&, BYTE* e) { As<EwRow>(e).state = 1; };
    t.good = [](const Table&, const BYTE* e) {
        const EwRow& r = As<EwRow>(e);
        bool good = !None(r.name) && r.time > 0 && r.phase >= ds2more::kEwNotices && r.phase <= ds2more::kEwDisarmed && r.phase != 3;
        for (int32_t v : r.at) good = good && v < 100000000 && v > -100000000;
        if (!good) InterlockedIncrement(&g_ews.refused);
        return good;
    };
    t.ready = [](const Table&, BYTE* e, uint64_t) { As<EwRow>(e).state = 2; };
    t.end = [](const Table&, BYTE* e) { As<EwRow>(e) = {}; };
}

inline void EwStep(Ews& s, const LeadIn& in, bool guest, uint32_t area) {
    ds2more::EwMines& w = ds2more::g_ew;
    const bool open = in.world || in.calm;
    ds2more::EwLead lead[ds2more::kEwLeads] = {};
    int leads = 0;
    s.both = s.told = 0;
    if (in.world) InterlockedExchange64(&w.open_until, in.now + g_echo.freq);
    const bool he_first = g_friend_link ? static_cast<int>(ds2more::g_table.seat[kSeat].player) < ds2more::g_table.me : guest;
    AcquireSRWLockExclusive(&w.lock);
    for (int i = 0; in.world && i < kEwRows; ++i) {
        const EwRow& r = s.his[i];
        if (r.state != 2 || r.area != area || leads >= ds2more::kEwLeads) continue;
        EwNews& n = s.news[i];
        if (!(n.name == r.name)) n = {}, n.name = r.name;
        if (n.time != r.time) {
            const double gap = n.time ? static_cast<double>(r.time - n.time) / static_cast<double>(g_echo.freq) : 0;
            for (int k = 0; k < 3; ++k) n.pace[k] = gap > 0.02 && gap < 1 ? (r.at[k] - n.at[k]) / 1000.0 / gap : 0, n.at[k] = r.at[k];
            n.time = r.time;
        }
        const double age = static_cast<double>(in.now - r.time) / static_cast<double>(g_echo.freq);
        if (r.phase < ds2more::kEwBurst && age > kEwFresh) continue;
        uint64_t name[2];
        memcpy(name, &r.name, 16);
        const ds2more::EwHere* const h = ds2more::EwFind(name);
        if (r.phase < ds2more::kEwBurst && h && h->phase && !h->led && !he_first) continue;
        ds2more::EwLead& l = lead[leads++];
        memcpy(l.name, name, 16), l.phase = r.phase, l.turn = r.turn, l.time = r.time;
        for (int k = 0; k < 3; ++k) l.at[k] = r.at[k] / 1000.0, l.pace[k] = n.pace[k] > 30 || n.pace[k] < -30 ? 0 : n.pace[k];
        ++s.both;
    }
    memcpy(w.lead[kSeat], lead, sizeof(lead));
    if (kSeat == 1 && !open)
        for (ds2more::EwHere& h : w.here) h = {};
    for (ds2more::EwHere& h : w.here) {
        if (!h.id) continue;
        const double unseen = static_cast<double>(in.now - h.seen) / static_cast<double>(g_echo.freq);
        const bool over = h.phase >= ds2more::kEwBurst;
        if (kSeat == 1 && unseen > (over ? kEwKept : 3)) { h = {}; continue; }
        Id name;
        memcpy(&name, h.name, 16);
        EwRow *row = nullptr, *room = nullptr;
        for (EwRow& r : s.mine) {
            if (r.state == 2 && r.name == name) row = &r;
            if (!r.state && !room) room = &r;
        }
        if (!in.world || !h.phase || (h.led && !over)) {
            if (row) *row = {};
            continue;
        }
        if (row && row->id != h.id) *row = {};
        if (!row) row = room;
        if (!row) continue;
        ++s.told;
        const bool news = !row->state || row->phase != h.phase;
        if (!news && (over || in.now - row->sent < static_cast<LONG64>(static_cast<double>(g_echo.freq) * (in.weak ? 0.2 : 0.08)))) continue;
        float q[4];
        TurnToQuat(h.turn, q);
        row->turn = KeepTurn(row->state ? row->turn : 0, q);
        for (int k = 0; k < 3; ++k) row->at[k] = static_cast<int32_t>(floor(h.at[k] * 1000 + 0.5));
        row->id = h.id, row->name = name, row->area = area, row->phase = h.phase, row->sent = in.now, row->time = h.seen > row->time ? h.seen : row->time + 1, row->state = 2;
    }
    for (EwRow& r : s.mine) {
        uint64_t name[2];
        memcpy(name, &r.name, 16);
        if (r.state == 2 && !ds2more::EwFind(name)) r = {};
    }
    ReleaseSRWLockExclusive(&w.lock);
}
inline void EwStep(bool world) {
    Ews& s = g_ews;
    if (!s.on || (!g_two_pcs && kSeat != 1)) return;
    Guarded(&s.dead, "drilling mines are kept together", [&] {
        const BYTE* const co = Global(kAreaCoordinator);
        EwStep(s, LeadInNow(world), SkyInNow(world && g_echo.sam_model).guest, co ? Rd<uint16_t>(co, 0x50) : 0);
    });
    if (s.dead) memset(ds2more::g_ew.lead[kSeat], 0, sizeof(ds2more::g_ew.lead[kSeat]));
}

inline uint32_t EwPhaseOf(const BYTE* self) { return self[0x44C1] ? ds2more::kEwBurst : self[0x44C2] ? ds2more::kEwDisarmed : self[0x44BA] > 2 ? ds2more::kEwIdle : self[0x44BA]; }
inline void EwNote(const BYTE* self, bool led) {
    const BYTE* const body = Rd<const BYTE*>(self, 0x48);
    uint64_t name[2];
    memcpy(name, body + 0x288, 16);
    const uint32_t phase = EwPhaseOf(self);
    ds2more::EwHere* h = ds2more::EwFind(name);
    if (!h) {
        if (!phase || !(name[0] | name[1])) return;
        for (ds2more::EwHere& x : ds2more::g_ew.here)
            if (!x.id) { h = &x; break; }
        if (!h) return;
        *h = {}, memcpy(h->name, name, 16);
    }
    const LONG64 now = Clock();
    if (h->phase >= ds2more::kEwBurst && phase < ds2more::kEwBurst) h->over = h->seen;
    if (h->phase >= ds2more::kEwBurst && phase == h->phase) return;
    h->id = Rd<uint64_t>(body, 0x320), h->phase = phase, h->led = led, h->seen = now;
    memcpy(h->at, body + 0xE8, 24), memcpy(h->turn, body + 0x100, 36);
}
inline bool EwLed(const BYTE* self, ds2more::EwLead* out) {
    uint64_t name[2];
    memcpy(name, Rd<const BYTE*>(self, 0x48) + 0x288, 16);
    const ds2more::EwHere* const h = ds2more::EwFind(name);
    int best = -1, first = 0;
    for (int seat = 1; seat <= ds2more::kSeats; ++seat)
        for (const ds2more::EwLead& l : ds2more::g_ew.lead[seat]) {
            if (!l.phase || l.name[0] != name[0] || l.name[1] != name[1]) continue;
            const bool over = l.phase >= ds2more::kEwBurst;
            if (over && h && l.time <= h->over + g_echo.freq) continue;
            const int player = static_cast<int>(ds2more::g_table.seat[seat].player) - (over ? 1000 : 0);
            if (best >= 0 && player >= first) continue;
            best = seat, first = player, *out = l;
        }
    return best >= 0;
}
inline void EwPlace(BYTE* self, const ds2more::EwLead& l) {
    BYTE* const body = Rd<BYTE*>(self, 0x48);
    double age = static_cast<double>(Clock() - l.time) / static_cast<double>(g_echo.freq), at[3], off2 = 0;
    age = age < 0 ? 0 : age > 0.3 ? 0.3 : age;
    for (int k = 0; k < 3; ++k) {
        const double to = l.at[k] + (l.phase == ds2more::kEwDrills ? l.pace[k] * age : 0), was = Rd<double>(body, 0xE8 + static_cast<size_t>(k) * 8);
        at[k] = to, off2 += (to - was) * (to - was);
    }
    if (off2 < 25 && l.phase < ds2more::kEwBurst)
        for (int k = 0; k < 3; ++k) {
            const double was = Rd<double>(body, 0xE8 + static_cast<size_t>(k) * 8);
            at[k] = was + (at[k] - was) * 0.35;
        }
    if (const double off = sqrt(off2); off > ds2more::g_ew.worst) ds2more::g_ew.worst = off;
    float q[4];
    UnpackTurn(l.turn, q);
    alignas(32) BYTE place[0x40];
    LeadGround(at, q, place);
    memcpy(self + 0x4428, at, 24);
    Call<void>(kPlaceEntity, body, static_cast<const void*>(place));
}
inline void EwBurstsHook(BYTE* self) {
    if (t_ew_led && t_ew_led == self) return void(InterlockedIncrement(&ds2more::g_ew.held));
    reinterpret_cast<void (*)(BYTE*)>(g_ews.bursts.call_original)(self);
}
inline void EwStepHook(BYTE* self, BYTE* msg) {
    const auto original = reinterpret_cast<void (*)(BYTE*, BYTE*)>(g_ews.step.call_original);
    ds2more::EwMines& w = ds2more::g_ew;
    Ews& s = g_ews;
    if (!s.on || s.hook_dead || g_echo.off || Clock() > w.open_until || !Rd<const BYTE*>(self, 0x48)) return original(self, msg);
    ds2more::EwLead l = {};
    bool led = false;
    __try {
        AcquireSRWLockShared(&w.lock);
        led = EwLed(self, &l);
        ReleaseSRWLockShared(&w.lock);
        const uint32_t phase = EwPhaseOf(self);
        if (led && phase < ds2more::kEwBurst && self[0x44BA] < 3) {
            if (l.phase >= ds2more::kEwBurst) {
                const bool now = Clock() - l.time < g_echo.freq * 3;
                if (now && l.phase == ds2more::kEwBurst) EwPlace(self, l), Call<void>(kEwBursts, self), InterlockedIncrement(&w.burst);
                else Call<void>(kEwDisarms, self), InterlockedIncrement(now ? &w.disarmed : &w.quiet);
            } else if (!self[0x44BA]) {
                self[0x44BA] = 1, InterlockedIncrement(&w.woke);
            } else if (self[0x44BA] == 2) {
                memset(self + 0x4490, 0, 4), memset(self + 0x4480, 0, 4);
            }
        } else if (phase >= ds2more::kEwBurst) {
            led = false;
        }
    } __except (FeatureFault(GetExceptionInformation(), &s.hook_dead, "a drilling mine is where the other player has it")) {
        return original(self, msg);
    }
    if (led) t_ew_led = self;
    original(self, msg);
    t_ew_led = nullptr;
    __try {
        if (led && self[0x44BA] == 2 && !self[0x44C1] && !self[0x44C2] && l.phase == ds2more::kEwDrills) EwPlace(self, l), InterlockedIncrement(&w.steps);
        AcquireSRWLockExclusive(&w.lock);
        EwNote(self, led);
        ReleaseSRWLockExclusive(&w.lock);
    } __except (FeatureFault(GetExceptionInformation(), &s.hook_dead, "a drilling mine is told to the other player")) {
    }
}
inline void PrepareEw(NearPage& page) {
    Ews& s = g_ews;
    if (kSeat != 1) return void(s.on = true);
    static const BYTE step[] = {0x48, 0x89, 0x5C, 0x24, 0x18, 0x48, 0x89, 0x6C, 0x24, 0x20, 0x57}, bursts[] = {0x48, 0x8B, 0xC4, 0x55, 0x57, 0x48, 0x8D, 0xA8, 0x18, 0xFF, 0xFF, 0xFF}, disarms[] = {0x53, 0x48, 0x83, 0xEC, 0x20, 0x80, 0xB9, 0xC2, 0x44};
    BYTE* const b = g_echo.base;
    if (memcmp(b + kEwStep, step, sizeof(step)) || memcmp(b + kEwBursts, bursts, sizeof(bursts)) || (memcmp(b + kEwDisarms, disarms, sizeof(disarms)) && memcmp(b + kEwDisarms + 1, disarms, sizeof(disarms)))) return;
    const size_t used = page.used;
    s.on = s.step.Prepare(page, b + kEwStep, reinterpret_cast<const void*>(&EwStepHook), 10) && s.bursts.Prepare(page, b + kEwBursts, reinterpret_cast<const void*>(&EwBurstsHook), 12);
    if (!s.on) page.used = used, s.step = s.bursts = {};
}
inline void CloseEw() {
    for (Detour* d : {&g_ews.step, &g_ews.bursts})
        if (d->target) d->Disable();
}
inline void OpenEw() {
    if (kSeat != 1 || !g_ews.on || (g_ews.bursts.Enable() && g_ews.step.Enable())) return;
    CloseEw(), g_ews.on = false;
}
inline void LogEw() {
    const Ews& s = g_ews;
    const ds2more::EwMines& w = ds2more::g_ew;
    if (!g_log_now || !(s.told || s.both || w.woke || w.burst || s.dead || s.hook_dead || !s.on)) return;
    g_log_now("drilling mines%s%s: told %d, his %d | here for him: woken %ld, burst %ld, disarmed %ld, gone quietly %ld, moved %ld times, did not burst by itself %ld, at most %.2f m from his place | refused %ld",
              s.on ? "" : " (OFF: the game's code differs)", s.dead || s.hook_dead ? " (OFF AFTER A FAULT)" : "", s.told, s.both, w.woke, w.burst, w.disarmed, w.quiet, w.steps, w.held, w.worst, s.refused);
}

}
