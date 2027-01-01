#pragma once

namespace ds2coop {

inline bool AboardShip();
inline bool ShipMiddle(double out[3], uint32_t region);

struct Beside {
    uint32_t state;
    uint16_t region, spare;
    double at[3];
    float turn[9];
    uint32_t tail;
};
static_assert(offsetof(Beside, turn) == offsetof(Beside, at) + 24, "a place of the game: three doubles, nine floats");
constexpr int kSpotTable = 60;
constexpr int kTrail = 96;
constexpr double kSpotApart = 1.5, kSpotNear = 280, kSpotBest = 1.5 + 1.5 * kSeat, kSpotKeeps = 12, kSpotJump = 4;
constexpr double kSpotShip = 65;
constexpr uint64_t Reason(int n) { return 1ull << n; }
constexpr uint64_t kNotFirm = Reason(1) | Reason(2) | Reason(3) | Reason(4) | Reason(5) | Reason(7) | Reason(8) | Reason(13) | Reason(19) | Reason(20) | Reason(22) | Reason(25) | Reason(28) | Reason(29) |
                              Reason(30) | Reason(31) | Reason(34) | Reason(36) | Reason(37) | Reason(38) | Reason(39) | Reason(41);

struct BesideIn {
    bool tells, firm;
    const BYTE* sam;
    uint32_t region;
    LONG64 now;
    bool ship_here;
    double ship[3];
};
struct BesideStood { double at[3]; float turn[9]; LONG64 when; };
struct BesidePlaces {
    Beside mine[1] = {}, his[1] = {};
    volatile LONG refused = 0, dead = 0;
    BesideStood trail[kTrail] = {};
    int kept = 0, next = 0;
    BesideStood waits = {};
    double last[3] = {};
    uint32_t region = 0;
    LONG64 looked = 0;
    double away = 0;
    uint64_t reasons = 0;
    int told = 0;
};
inline BesidePlaces g_spots;

inline double SpotMetres(const double* a, const double* b) { return sqrt((a[0] - b[0]) * (a[0] - b[0]) + (a[1] - b[1]) * (a[1] - b[1]) + (a[2] - b[2]) * (a[2] - b[2])); }
inline bool GoodBeside(const Beside& s) {
    for (double d : s.at) if (!(fabs(d) < 1e5)) return false;
    if (s.region != 100 && s.region != 200) return false;
    for (int r = 0; r < 3; ++r) {
        const float* const t = s.turn + r * 3;
        if (!(fabsf(t[0] * t[0] + t[1] * t[1] + t[2] * t[2] - 1) < 0.02f)) return false;
    }
    return true;
}
inline void SpotStep(BesidePlaces& s, const BesideIn& in) {
    if (!in.tells || !in.sam) return void((s.mine[0].state = 0, s.waits.when = 0, s.looked = 0));
    if (s.region != in.region) s.region = in.region, s.kept = s.next = 0, s.waits.when = 0, s.mine[0] = {};
    if (s.looked && in.now - s.looked < g_echo.freq / 4) return;
    BesideStood here = {};
    memcpy(here.at, in.sam + 0xE8, 24), memcpy(here.turn, in.sam + 0x100, 36), here.when = in.now;
    const auto by_ship = [&](const double* at) { return in.ship_here && sqrt((at[0] - in.ship[0]) * (at[0] - in.ship[0]) + (at[1] - in.ship[1]) * (at[1] - in.ship[1])) < kSpotShip; };
    const bool jumped = s.looked && !(SpotMetres(here.at, s.last) < kSpotJump);
    s.looked = in.now, memcpy(s.last, here.at, 24);
    if (!in.firm || jumped || by_ship(here.at)) s.waits.when = 0;
    else if (!s.waits.when) s.waits = here;
    else if (in.now - s.waits.when >= g_echo.freq) {
        bool there = false;
        for (int i = 0; i < s.kept; ++i)
            if (SpotMetres(s.trail[i].at, s.waits.at) < kSpotApart) s.trail[i] = s.waits, there = true;
        if (!there) s.trail[s.next] = s.waits, s.next = (s.next + 1) % kTrail, s.kept += s.kept < kTrail;
        s.waits = here;
    }
    const BesideStood* best = nullptr;
    double least = 0;
    for (int i = 0; i < s.kept; ++i) {
        const double away = SpotMetres(s.trail[i].at, here.at), odd = fabs(away - kSpotBest);
        if ((away >= kSpotApart || BrokenOnPurpose(kBreakSpot)) && away < kSpotNear && !by_ship(s.trail[i].at) && (!best || odd < least)) best = &s.trail[i], least = odd;
    }
    Beside& m = s.mine[0];
    s.away = m.state == 2 ? SpotMetres(m.at, here.at) : 0;
    if (m.state == 2 && s.away >= kSpotApart && s.away <= kSpotKeeps && !by_ship(m.at)) return;
    BesideStood step;
    if (!best && s.kept && in.firm && !by_ship(here.at) && !BrokenOnPurpose(kBreakSpot)) {
        step = here, best = &step;
        for (int i = 0; i < 3; ++i) step.at[i] -= kSpotApart * here.turn[3 + i];
    }
    if (!best) return void(m.state = 0);
    if (m.state == 2 && !memcmp(m.at, best->at, 24)) return;
    m.region = static_cast<uint16_t>(in.region), memcpy(m.at, best->at, 24), memcpy(m.turn, best->turn, 36), m.state = GoodBeside(m) ? 2u : 0u;
    s.away = SpotMetres(m.at, here.at), ++s.told;
}

constexpr Field kSpotSent[] = {{offsetof(Beside, region), 2, false}, {offsetof(Beside, at), 24, false}, {offsetof(Beside, turn), 36, false}};
inline void SetSpotTableAt(Tables* all, Beside* one, BesidePlaces* with) {
    if (!one || all->tables < 17 || all->tables > kSpotTable) return;
    static BYTE nothing[8];
    for (; all->tables < kSpotTable; ++all->tables) {
        Table& e = all->table[all->tables];
        e = {}, e.first = nothing, e.stride = 8, e.slots = 1;
        e.live = [](const Table&, const BYTE*, int, uint64_t* key) { return *key = 0, false; };
        e.good = [](const Table&, const BYTE*) { return false; };
        e.begin = e.end = NothingToDo, e.ready = [](const Table&, BYTE*, uint64_t) {};
    }
    Table& t = all->table[kSpotTable];
    all->tables = kSpotTable + 1;
    t.first = reinterpret_cast<BYTE*>(one), t.stride = sizeof(Beside), t.slots = 1, t.field = kSpotSent, t.fields = ARRAYSIZE(kSpotSent), t.with = with;
    t.live = [](const Table&, const BYTE* e, int, uint64_t* key) { return *key = 1, As<Beside>(e).state == 2; };
    t.begin = [](const Table&, BYTE* e) { As<Beside>(e).state = 1; };
    t.good = [](const Table& tb, const BYTE* e) {
        const bool good = GoodBeside(As<Beside>(e));
        if (!good && tb.with) InterlockedIncrement(&static_cast<BesidePlaces*>(tb.with)->refused);
        return good;
    };
    t.ready = [](const Table&, BYTE* e, uint64_t) { As<Beside>(e).state = 2; };
    t.end = [](const Table&, BYTE* e) { As<Beside>(e) = {}; };
}
inline void SetSpotTable(Tables* all, const TableSet& in) {
    SetSpotTableAt(all, in.shells == g_shots.his ? g_spots.his : g_net.mine.shells && in.shells == g_net.mine.shells ? g_spots.mine : nullptr, &g_spots);
}

}
