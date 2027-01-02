#pragma once
namespace ds2coop {

constexpr uint32_t kClockStep = 0x6EAA90;
constexpr uint32_t kWeatherStep = 0x1EF2C80;
constexpr uint32_t kWeatherMgr = 0x623FA10;
constexpr int kSkyCells = 64, kSkyThreads = 16;
constexpr LONG kSkyProof = 600;
constexpr size_t kSkyRowsAt = 0x8C0, kSkyRowBytes = 0x60, kSkyMgrBytes = 0x76E0;
constexpr double kSkySetApart = 120.0;
constexpr uint64_t kClockMenus = 1ull << 2 | 1ull << 5 | 1ull << 9;
inline Patch8 g_clock_menus;
constexpr uint64_t kClockStands = 0x82100F108167Full;
constexpr uint32_t kClockStandsToo = 0x14A0;

struct SkyRow {
    bool used;
    BYTE unused[7];
    LONG64 at;
    BYTE what, kind, dry, set;
    float start, until, chance, pass;
    BYTE piece[32];
};
struct SkyNow {
    bool used;
    BYTE unused[7];
    LONG64 at;
    BYTE what, runs, set, has;
    float hour, speed, weather, last, next;
    int32_t day;
    uint16_t area, zero;
    uint64_t cells;
    BYTE rest[12];
};
static_assert(sizeof(SkyRow) == 72 && sizeof(SkyNow) == 72 && offsetof(SkyRow, what) == 16 && offsetof(SkyNow, what) == 16 && offsetof(SkyNow, cells) == 48, "the sky's entries");
struct SkyTable {
    SkyRow cell[kSkyCells];
    SkyNow now;
};

enum SkyOdd : int { kOddPlace, kOddWhat, kOddZero, kOddKind, kOddPiece, kOddDry, kOddChance, kOddPass, kOddStart, kOddUntil, kOddHour, kOddDay, kOddRuns, kOddSpeed, kOddHas, kOddWeather, kOddLast, kOddNext, kOddSet, kOddCells, kOddLastOld, kSkyOdds };
enum SkyWhy : int { kSkyFollows, kSkyNoLine, kSkyNoNews, kSkyHostOut, kSkyHostScene, kSkyHostMoves, kSkyHostStands, kSkyMeOut, kSkyMeScene, kSkyMeMoves, kSkyMeStands, kSkyNothingYet, kSkyOld, kSkyHostHeld, kSkyOwnTime, kSkyWhys };
enum SkyWait : int { kSkyWrites, kSkyAsClock, kSkyUnproven, kSkyUnsafe, kSkyOtherArea, kSkyNoWeather, kSkyOtherSet, kSkyOtherCells, kSkyNoMap, kSkyNotWhole, kSkyOddPasses, kSkyOwnPlace, kSkyWaits };
enum SkyHeld : int { kHeldNot, kHeldPause, kHeldScript, kHeldTimed, kHeldCycleOff, kHeldSwitch, kSkyHelds };
enum SkyQuiet : int { kQuietNot, kQuietNoManager, kQuietNoMap, kQuietMoving, kQuietJob, kQuietSet, kQuietUnsettled, kQuietOdd, kSkyQuiets };

struct SkyIn {
    bool guest, tells, two, open, world;
    uint32_t mine, his;
    int64_t his_at, micro;
    LONG64 qpc;
};
struct SkyAsk {
    int what;
    double factor;
    float hour, apart;
    int day_step;
    BYTE* clock;
    LONG64 at;
};
struct SkyOrder {
    volatile LONG state;
    SkyAsk ask;
};
struct SkyPlanRow {
    int32_t kind;
    float start, until, chance;
    BYTE dry, piece[32];
};
struct SkyPlan {
    volatile LONG state;
    bool at_once;
    BYTE* mgr;
    LONG64 at, told, rows_at;
    uint64_t cells;
    int32_t set;
    uint32_t area;
    float weather, last, next;
    SkyPlanRow row[kSkyCells];
};
struct SkyMine {
    bool clock, mgr;
    int32_t day, set;
    float hour, rate, per_day, factor[4], weather, last, next;
    uint64_t cells;
};
struct SkyCount {
    LONG ticks, clock_steps, weather_steps, clock_on_tick, clock_elsewhere, clock_no_tick, weather_on_tick, weather_elsewhere, weather_in_tick, weather_in_clock, weather_twice, job_running, job_done, proof_again;
    LONG steered, sets, day_floor, told, told_jumps, told_by_set, held[kSkyHelds], scene_steps, scene_held;
    LONG order_held, order_no_ticks, order_late, order_other_clock, order_busy, too_many_ticks, no_speed, set_waits, no_clock, why[kSkyWhys];
    LONG told_now, told_rows, tell_out, tell_no_clock, tell_odd, quiet[kSkyQuiets], seen_dry, seen_factor, seen_extra;
    LONG wait[kSkyWaits], w_followed, w_writes, w_takes, w_rows, w_back, put_kind, put_pieces, put_dry, put_times, w_clock_set, w_pass_set, map_resets, at_once;
    LONG w_busy, w_late, w_other_mgr, w_no_map, w_changed, w_moving, w_unproven, plan_busy, odd[kSkyOdds];
};
struct Sky {
    Detour clock, weather;
    bool on, no_room;
    volatile LONG dead, rows_dead;
    volatile LONG no_table;
    SkyTable mine, his;
    SkyOrder order;
    SkyPlan plan;
    SkyIn in;
    SkyMine me;
    double carry;
    volatile LONG in_tick, in_clock, in_weather, ticked, unsafe, proven, followed;
    volatile LONG thread[kSkyThreads];
    volatile LONG proof, proof_ticks, proof_clocks, proof_free;
    volatile LONG proof_tick, proof_clock;
    DWORD tick_thread;
    const char* unsafe_why;
    volatile LONG64 stepped_at, set_at;
    bool eases;
    LONG64 told_used, rows_used;
    int load_sets, why_now, wait_now, own_marks, chances;
    float apart, factor_now, factor_least, factor_most, largest_set;
    SkyCount n;
};
inline Sky g_sky = {};

inline int SkySetOf(uint32_t area) { return area == 100 ? 1 : area == 200 ? 2 : 0; }
inline bool SkyOwnTime(uint32_t area) { return area == 400 || area == 500 || area == 600 || area == 800; }
inline int SkyCellCount(uint64_t cells) {
    int count = 0;
    for (; cells; cells &= cells - 1) ++count;
    return count;
}
inline bool SkyWithin(float v, float least, float most) { return Finite(v) && v >= least && v <= most; }

inline bool GoodSkyRow(const SkyRow& r, int* why) {
    auto no = [&](int odd) { return *why = odd, false; };
    if (r.what != 1) return no(kOddPlace);
    if (r.set > 2) return no(kOddSet);
    if (r.kind > 13) return no(kOddKind);
    for (BYTE p : r.piece)
        if (p > 3) return no(kOddPiece);
    if (r.dry > 1) return no(kOddDry);
    if (!SkyWithin(r.chance, 0.0f, 1.0f)) return no(kOddChance);
    if (!SkyWithin(r.pass, 0.0f, 16777215.0f)) return no(kOddPass);
    if (!SkyWithin(r.start, -1.0f, r.pass)) return no(kOddStart);
    if (!SkyWithin(r.until, r.start - 1.0f, r.pass + 32 * 600.0f + 601.0f)) return no(kOddUntil);
    return true;
}
inline bool GoodSkyNow(const SkyNow& n, int* why) {
    auto no = [&](int odd) { return *why = odd, false; };
    static const BYTE nothing[12] = {};
    if (n.what != 2) return no(kOddPlace);
    if (n.zero || memcmp(n.rest, nothing, sizeof(n.rest))) return no(kOddZero);
    if (!(Finite(n.hour) && n.hour >= 0.0f && n.hour < 24.0f)) return no(kOddHour);
    if (n.day < 0 || n.day >= 1000000) return no(kOddDay);
    if (n.runs > 1) return no(kOddRuns);
    if (!SkyWithin(n.speed, 0.0f, 5000.0f)) return no(kOddSpeed);
    if (n.has > 1) return no(kOddHas);
    if (!n.has) return memcmp(&n.weather, nothing, 12) || n.set || n.cells ? no(kOddHas) : true;
    if (!(Finite(n.weather) && n.weather >= 0.0f && n.weather < 16777216.0f)) return no(kOddWeather);
    if (!SkyWithin(n.last, 0.0f, n.weather)) return no(kOddLast);
    if (n.weather - n.last > 1200.0f) return no(kOddLastOld);
    if (!SkyWithin(n.next, n.last, n.weather + 601.0f)) return no(kOddNext);
    if (n.set > 2 || n.set != SkySetOf(n.area)) return no(kOddSet);
    if (!(n.cells & 1)) return no(kOddCells);
    return true;
}
constexpr Field kSkySent[] = {{8, 8, true}, {16, 52, false}};
inline void SetSkyTableAt(Tables* all, SkyTable* rows, Sky* with) {
    if (!rows) return;
    if (all->tables != 15) {
        if (with && !InterlockedExchange(&with->no_table, 1))
            Event("sky: its table could not be added to the line: there are %d tables where 15 are expected. So this PC neither tells its sky nor follows another.", all->tables);
        return;
    }
    Table& t = all->table[15];
    all->tables = 16;
    t.first = reinterpret_cast<BYTE*>(rows), t.stride = sizeof(SkyRow), t.slots = kSkyCells + 1, t.field = kSkySent, t.fields = ARRAYSIZE(kSkySent), t.with = with;
    t.live = [](const Table&, const BYTE* e, int slot, uint64_t* key) { return *key = static_cast<uint64_t>(slot) + 1, e[0] != 0; };
    t.begin = [](const Table&, BYTE* e) { memset(e, 0, 8); };
    t.good = [](const Table& tb, const BYTE* e) {
        int why = kOddPlace;
        const bool row = (e - tb.first) / tb.stride < kSkyCells;
        const bool good = row ? GoodSkyRow(*reinterpret_cast<const SkyRow*>(e), &why) : GoodSkyNow(*reinterpret_cast<const SkyNow*>(e), &why);
        if (!good && tb.with) InterlockedIncrement(&static_cast<Sky*>(tb.with)->n.odd[why]);
        return good;
    };
    t.ready = [](const Table&, BYTE* e, uint64_t) { e[0] = 1; };
    t.end = [](const Table&, BYTE* e) { e[0] = 0; };
}
inline void SetSkyTable(Tables* all, const TableSet& in) {
    SetSkyTableAt(all, in.shells == g_shots.his ? &g_sky.his : g_net.mine.shells && in.shells == g_net.mine.shells ? &g_sky.mine : nullptr, &g_sky);
}

inline void SkyUnsafe(Sky& s, const char* what) {
    if (InterlockedExchange(&s.unsafe, 1)) return;
    s.unsafe_why = what;
    Event("sky: %s. That is not the order the shared weather relies on, so this PC writes no weather for the rest of this session. The time of day is still followed.", what);
}

inline float SkyRate(const BYTE* c) {
    const float hour = Rd<float>(c, 0x20), night = 5.0f > hour || hour > 19.0f ? Rd<float>(c, 0x68) : 1.0f;
    const float rate = 86400.0f / Rd<float>(c, 0x44) * Rd<float>(c, 0x60) * night * Rd<float>(c, 0x78) * Rd<float>(c, 0x6C);
    return SkyWithin(rate, 0.0f, 5000.0f) ? rate : 0.0f;
}
inline void SkyLookClock(Sky& s) {
    SkyMine& m = s.me;
    const BYTE* gm = Global(kGameModule);
    const BYTE* c = gm ? Rd<const BYTE*>(gm, 0x58) : nullptr;
    m.clock = c != nullptr;
    if (!c) return;
    m.hour = Rd<float>(c, 0x20), m.day = Rd<int32_t>(c, 0x28), m.rate = SkyRate(c), m.per_day = Rd<float>(c, 0x44);
    m.factor[0] = Rd<float>(c, 0x60), m.factor[1] = Rd<float>(c, 0x64), m.factor[2] = Rd<float>(c, 0x78), m.factor[3] = Rd<float>(c, 0x6C);
    if (m.factor[2] != 1.0f) ++s.n.seen_factor;
}
inline void SkyLookWeather(Sky& s) {
    SkyMine& m = s.me;
    const BYTE* mgr = Global(kWeatherMgr);
    m.mgr = mgr != nullptr;
    if (!mgr) return;
    m.weather = Rd<float>(mgr, 0x68C8), m.last = Rd<float>(mgr, 0x68CC), m.next = Rd<float>(mgr, 0x68D0), m.set = Rd<int32_t>(mgr, 0x68C0), m.cells = Rd<uint64_t>(mgr, 0x58);
    if (mgr[0x6B3C]) ++s.n.seen_dry;
    if (Rd<uint32_t>(mgr, 0x6B40)) ++s.n.seen_extra;
}

inline void SkyTellRows(Sky& s, const SkyIn& in, SkyNow* now) {
    SkyCount& n = s.n;
    const BYTE *mgr = Global(kWeatherMgr), *co = Global(kAreaCoordinator);
    if (!mgr) return void(++n.quiet[kQuietNoManager]);
    if (!Rd<uint64_t>(mgr, 0x7250)) return void(++n.quiet[kQuietNoMap]);
    if (!co || !Rd<BYTE>(co, 0xA8) || Rd<int>(co, 0x30)) return void(++n.quiet[kQuietMoving]);
    if (Rd<LONG>(mgr, 0x71F0)) return void(++n.quiet[kQuietJob]);
    const int32_t set = Rd<int32_t>(mgr, 0x68C0);
    const uint64_t cells = Rd<uint64_t>(mgr, 0x58);
    const float weather = Rd<float>(mgr, 0x68C8), last = Rd<float>(mgr, 0x68CC), next = Rd<float>(mgr, 0x68D0);
    if (set < 0 || set > 2 || set != SkySetOf(now->area) || !(cells & 1)) return void(++n.quiet[kQuietSet]);
    if (!(next - 1.0f >= last)) return void(++n.quiet[kQuietUnsettled]);
    static SkyRow fresh[kSkyCells];
    const BYTE* rows = mgr + kSkyRowsAt + static_cast<size_t>(set) * kSkyCells * kSkyRowBytes;
    int chances = 0;
    for (int cell = 0; cell < kSkyCells; ++cell) {
        SkyRow& r = fresh[cell];
        r = {};
        if (!(cells >> cell & 1)) continue;
        const BYTE* x = rows + static_cast<size_t>(cell) * kSkyRowBytes;
        const int32_t kind = Rd<int32_t>(x, 0);
        r.used = true, r.what = 1, r.set = static_cast<BYTE>(set), r.kind = static_cast<BYTE>(kind < 0 || kind > 255 ? 255 : kind), r.dry = x[0x58] & 1, r.start = Rd<float>(x, 4), r.until = Rd<float>(x, 8), r.chance = Rd<float>(x, 0x5C), r.pass = last;
        memcpy(r.piece, x + 0xC, sizeof(r.piece));
        int odd;
        if (!GoodSkyRow(r, &odd)) return void(++n.quiet[kQuietOdd]);
        chances += r.chance > 0.0f;
    }
    SkyNow with = *now;
    with.has = 1, with.set = static_cast<BYTE>(set), with.cells = cells, with.weather = weather, with.last = last, with.next = next;
    int odd;
    if (!GoodSkyNow(with, &odd)) return void(++n.quiet[kQuietOdd]);
    if (Rd<LONG>(mgr, 0x71F0) || Rd<float>(mgr, 0x68CC) != last || Rd<float>(mgr, 0x68C8) != weather) return void(++n.quiet[kQuietJob]);
    for (int cell = 0; cell < kSkyCells; ++cell) {
        SkyRow& to = s.mine.cell[cell];
        if (!fresh[cell].used) {
            to.used = false;
            continue;
        }
        if (to.used && !memcmp(&to.what, &fresh[cell].what, 52)) continue;
        fresh[cell].at = in.qpc, to = fresh[cell], ++n.told_rows;
    }
    *now = with, s.chances = chances;
}
inline void SkyTell(Sky& s, const SkyIn& in) {
    SkyCount& n = s.n;
    if (!in.world) return void(++n.tell_out);
    const BYTE *gm = Global(kGameModule), *c = gm ? Rd<const BYTE*>(gm, 0x58) : nullptr, *co = Global(kAreaCoordinator);
    if (!c) return void(++n.tell_no_clock);
    SkyNow now = {};
    now.used = true, now.what = 2, now.hour = Rd<float>(c, 0x20), now.day = Rd<int32_t>(c, 0x28), now.speed = SkyRate(c);
    now.area = co && Rd<BYTE>(co, 0xA8) ? Rd<uint16_t>(co, 0x50) : kNoArea;
    const bool stepped = s.stepped_at && in.qpc - s.stepped_at <= 2 * g_echo.freq;
    now.runs = !c[0x7C] && !c[0x39] && !c[0x7D] && c[0x38] && !(Rd<float>(c, 0x3C) > 0.0f) && stepped && now.speed > 0.0f;
    Guarded(&s.rows_dead, "the shared weather", [&] { SkyTellRows(s, in, &now); });
    int odd;
    if (!GoodSkyNow(now, &odd)) return void(++n.tell_odd);
    SkyNow& was = s.mine.now;
    const double since = was.used ? static_cast<double>(in.qpc - was.at) / static_cast<double>(g_echo.freq) : 1e9;
    bool tell = !was.used || since >= 5.0 || now.runs != was.runs || now.has != was.has || now.set != was.set || now.cells != was.cells || now.area != was.area || now.day != was.day || now.last != was.last ||
                now.next != was.next;
    if (!tell && since >= 0.25) {
        double off = fmod(static_cast<double>(was.hour) + (was.runs ? static_cast<double>(was.speed) * since / 3600.0 : 0.0), 24.0) - static_cast<double>(now.hour);
        if (off > 12.0) off -= 24.0;
        if (off <= -12.0) off += 24.0;
        tell = fabs(off) * 3600.0 > 60.0 || (now.has && (now.weather < was.weather || static_cast<double>(now.weather) > static_cast<double>(was.weather) + since + 2.0));
    }
    if (!tell) return;
    now.at = in.qpc, was = now, ++n.told_now;
}

inline int SkyBase(const Sky& s, const SkyIn& in) {
    if (!in.open) return kSkyNoLine;
    if (!in.his_at || in.micro - in.his_at > kWordFor) return kSkyNoNews;
    if ((in.his & kWordNoSteps) || !(in.his & kWordHere)) return kSkyHostOut;
    if (in.his & kWordScene) return kSkyHostScene;
    if (in.his & kWordMoving) return kSkyHostMoves;
    if (in.his & kWordStands) return kSkyHostStands;
    if (!in.world || !(in.mine & kWordHere)) return kSkyMeOut;
    if (in.mine & kWordScene) return kSkyMeScene;
    if (in.mine & kWordMoving) return kSkyMeMoves;
    if (in.mine & kWordStands) return kSkyMeStands;
    if (!s.his.now.used) return kSkyNothingYet;
    if (in.qpc - s.his.now.at > 15 * g_echo.freq) return kSkyOld;
    return kSkyFollows;
}
inline bool SkyPlanClock(Sky& s, const SkyIn& in, const SkyNow& now, SkyAsk* ask) {
    SkyCount& n = s.n;
    const BYTE* gm = Global(kGameModule);
    BYTE* clock = gm ? Rd<BYTE*>(gm, 0x58) : nullptr;
    if (!clock) return ++n.no_clock, false;
    const float mine = Rd<float>(clock, 0x20);
    double ago = static_cast<double>(in.qpc - now.at) / static_cast<double>(g_echo.freq);
    ago = ago < 0.0 ? 0.0 : ago > 15.0 ? 15.0 : ago;
    const double host = fmod(static_cast<double>(now.hour) + static_cast<double>(now.speed) * ago / 3600.0, 24.0);
    double ahead = host - static_cast<double>(mine);
    if (ahead > 12.0) ahead -= 24.0;
    if (ahead <= -12.0) ahead += 24.0;
    s.apart = static_cast<float>(ahead * 3600.0);
    const float rate = SkyRate(clock);
    if (!(Finite(mine) && mine >= 0.0f && mine < 24.0f) || !(rate > 0.01f)) return ++n.no_speed, false;
    *ask = {};
    ask->clock = clock, ask->at = in.qpc, ask->apart = s.apart;
    if (fabs(ahead) * 3600.0 <= kSkySetApart) {
        const double factor = (static_cast<double>(now.speed) + ahead * 3600.0 / 5.0) / static_cast<double>(rate);
        ask->what = 1, ask->factor = factor < 0.0 ? 0.0 : factor > 4.0 ? 4.0 : factor;
        return true;
    }
    if (s.set_at && in.qpc - s.set_at < g_echo.freq) return ++n.set_waits, false;
    const float hour = static_cast<float>(host);
    ask->what = 2, ask->hour = hour >= 24.0f || hour < 0.0f ? 0.0f : hour;
    ask->day_step = static_cast<double>(mine) + ahead >= 24.0 ? 1 : static_cast<double>(mine) + ahead < 0.0 ? -1 : 0;
    return true;
}
inline int SkyPlanWeather(Sky& s, const SkyIn& in, int base, bool own_place, const SkyNow& now, SkyPlan* p) {
    if (base != kSkyFollows) return kSkyAsClock;
    if (own_place) return kSkyOwnPlace;
    if (s.unsafe) return kSkyUnsafe;
    if (!s.proven) return kSkyUnproven;
    if (!now.has) return kSkyNoWeather;
    const uint32_t area = in.mine & 0xFFFF;
    if (area == kNoArea || now.area != area) return kSkyOtherArea;
    BYTE* mgr = Global(kWeatherMgr);
    if (!mgr || !Rd<uint64_t>(mgr, 0x7250)) return kSkyNoMap;
    const int32_t set = Rd<int32_t>(mgr, 0x68C0);
    if (set < 0 || set > 2 || set != SkySetOf(area) || set != now.set) return kSkyOtherSet;
    if (Rd<uint64_t>(mgr, 0x58) != now.cells) return kSkyOtherCells;
    if (!(now.next - 1.0f >= now.last)) return kSkyOddPasses;
    LONG64 newest = 0;
    for (int cell = 0; cell < kSkyCells; ++cell) {
        if (!(now.cells >> cell & 1)) continue;
        const SkyRow& r = s.his.cell[cell];
        if (!r.used || r.pass != now.last || r.set != now.set) return kSkyNotWhole;
        SkyPlanRow& to = p->row[cell];
        to.kind = r.kind, to.start = r.start, to.until = r.until, to.chance = r.chance, to.dry = r.dry, memcpy(to.piece, r.piece, sizeof(to.piece));
        if (r.at > newest) newest = r.at;
    }
    p->mgr = mgr, p->at = in.qpc, p->told = now.at, p->rows_at = newest, p->cells = now.cells, p->set = set, p->area = area, p->weather = now.weather, p->last = now.last, p->next = now.next, p->at_once = !s.eases;
    return kSkyWrites;
}
inline void SkySet(Sky& s, BYTE* clock, const SkyAsk& ask) {
    SkyCount& n = s.n;
    const float hour = ask.hour;
    int32_t day = Rd<int32_t>(clock, 0x28) + ask.day_step;
    if (day < 0) day = 0, ++n.day_floor;
    const int32_t h = static_cast<int32_t>(hour);
    const float minutes = (hour - static_cast<float>(h)) * 60.0f;
    const int32_t m = static_cast<int32_t>(minutes), sec = static_cast<int32_t>((minutes - static_cast<float>(m)) * 60.0f);
    memcpy(clock + 0x20, &hour, 4), memcpy(clock + 0x28, &day, 4), memcpy(clock + 0x2C, &h, 4), memcpy(clock + 0x30, &m, 4), memcpy(clock + 0x34, &sec, 4);
    memcpy(clock + 0x48, clock + 0x20, 0x18);
    InterlockedExchange64(&s.set_at, Now());
    if (fabsf(ask.apart) > s.largest_set) s.largest_set = fabsf(ask.apart);
    s.carry = 0, ++n.sets;
}
constexpr uint64_t kBitLoads = 1ull << 24;
inline void SkyLoads(Sky& s, const SkyIn& in, const SkyNow& now) {
    if (!(g_echo.s.bits0 & kBitLoads) || !now.runs) return;
    SkyIn there = in;
    there.world = true, there.mine = (in.mine | kWordHere) & ~(kWordScene | kWordMoving | kWordStands);
    if (SkyBase(s, there) != kSkyFollows) return;
    SkyAsk ask;
    if (SkyPlanClock(s, in, now, &ask) && ask.what == 2) SkySet(s, ask.clock, ask), ++s.load_sets;
}
inline bool SkyRests(const Sky& s, const SkyIn& in) {
    SkyIn runs = in;
    runs.his &= ~kWordStands;
    return (in.his & kWordStands) && SkyBase(s, runs) == kSkyFollows;
}
inline bool SkyRestsClock(const SkyIn& in, SkyAsk* ask) {
    const BYTE* gm = Global(kGameModule);
    BYTE* const clock = gm ? Rd<BYTE*>(gm, 0x58) : nullptr;
    if (!clock) return false;
    *ask = {}, ask->clock = clock, ask->at = in.qpc, ask->what = 1, ask->factor = 0;
    return true;
}
inline void SkyFollow(Sky& s, const SkyIn& in) {
    SkyCount& n = s.n;
    const int base = SkyBase(s, in);
    const bool rests = SkyRests(s, in);
    const SkyNow now = s.his.now;
    const bool own_place = SkyOwnTime(in.mine & 0xFFFF) || SkyOwnTime(in.his & 0xFFFF) || SkyOwnTime(now.area);
    int why = base;
    if (why == kSkyFollows && !now.runs) why = kSkyHostHeld;
    if (why == kSkyFollows && own_place) why = kSkyOwnTime;
    ++n.why[why], s.why_now = why;
    if (why == kSkyMeOut && !own_place) Guarded(&s.dead, "the shared time of day", [&] { SkyLoads(s, in, now); });
    SkyOrder& o = s.order;
    if (InterlockedCompareExchange(&o.state, 3, 0) == 0 || InterlockedCompareExchange(&o.state, 3, 1) == 1) {
        bool have = false;
        if (why == kSkyFollows) Guarded(&s.dead, "the shared time of day", [&] { have = SkyPlanClock(s, in, now, &o.ask); });
        else if (rests && !own_place) Guarded(&s.dead, "the shared time of day", [&] { have = SkyRestsClock(in, &o.ask); });
        InterlockedExchange(&o.state, have ? 1 : 0);
    } else {
        ++n.order_busy;
    }
    if (InterlockedExchange(&s.followed, 0)) s.eases = true;
    if (s.rows_dead) return;
    SkyPlan& p = s.plan;
    int wait = s.wait_now;
    if (InterlockedCompareExchange(&p.state, 3, 0) == 0 || InterlockedCompareExchange(&p.state, 3, 1) == 1) {
        wait = kSkyAsClock;
        bool have = false;
        Guarded(&s.rows_dead, "the shared weather", [&] { wait = SkyPlanWeather(s, in, rests ? kSkyFollows : base, own_place, now, &p), have = wait == kSkyWrites; });
        InterlockedExchange(&p.state, have ? 1 : 0);
    } else {
        ++n.plan_busy;
    }
    ++n.wait[wait], s.wait_now = wait;
    if (wait != kSkyWrites && wait != kSkyNotWhole) s.eases = false;
}

inline void SkyTickBegins(Sky& s) {
    if (!s.on) return;
    s.tick_thread = GetCurrentThreadId();
    InterlockedExchange(&s.in_tick, 1);
    if (s.in_weather) InterlockedIncrement(&s.n.weather_in_tick), SkyUnsafe(s, "the mod's own step began while a weather step of the game was running");
}
inline void SkyStep(Sky& s, const SkyIn& in) {
    if (!s.on) return;
    InterlockedIncrement(&s.n.ticks), InterlockedExchange(&s.proof_tick, 1);
    s.in = in;
    Guarded(&s.dead, "the shared time of day", [&] { SkyLookClock(s); });
    Guarded(&s.rows_dead, "the shared weather", [&] { SkyLookWeather(s); });
    if (in.tells) Guarded(&s.dead, "the shared time of day", [&] { SkyTell(s, in); });
    if (in.guest) SkyFollow(s, in);
    InterlockedExchange(&s.ticked, 1), InterlockedExchange(&s.in_tick, 0);
}

inline uint32_t SkyClockBefore(Sky& s, BYTE* clock, uint32_t ticks, const SkyAsk* ask, bool* did_set) {
    SkyCount& n = s.n;
    const BYTE* gs = Global(kGameState);
    const bool stands = gs && ((Rd<uint64_t>(gs, 0x160) & (g_clock_menus.written ? kClockStands & ~kClockMenus : kClockStands)) || (Rd<uint32_t>(gs, 0x168) & kClockStandsToo));
    const int held = stands ? kHeldPause : clock[0x39] ? kHeldScript : Rd<float>(clock, 0x3C) > 0.0f ? kHeldTimed : !clock[0x38] ? kHeldCycleOff : clock[0x7D] ? kHeldSwitch : kHeldNot;
    if (held) ++n.held[held];
    if (s.in.mine & kWordScene) ++n.scene_steps, n.scene_held += held != kHeldNot;
    if (!ask) return ticks;
    if (ask->clock != clock) return ++n.order_other_clock, ticks;
    if (Now() - ask->at > g_echo.freq / 4) return ++n.order_late, ticks;
    if (!ticks) return ++n.order_no_ticks, ticks;
    if (held) return ++n.order_held, ticks;
    if (ask->what == 2) {
        SkySet(s, clock, *ask), *did_set = true;
        return ticks;
    }
    const double want = static_cast<double>(ticks) * ask->factor + s.carry;
    if (!(want >= 0.0 && want < 4294967296.0)) return ++n.too_many_ticks, ticks;
    const uint32_t hand = static_cast<uint32_t>(want);
    const float factor = static_cast<float>(ask->factor);
    s.carry = want - static_cast<double>(hand), s.factor_now = factor;
    if (!n.steered || factor < s.factor_least) s.factor_least = factor;
    if (!n.steered || factor > s.factor_most) s.factor_most = factor;
    ++n.steered;
    return hand;
}
inline void SkyClockStep(Sky& s, BYTE* clock, uint32_t ticks) {
    const auto original = reinterpret_cast<void (*)(BYTE*, uint32_t)>(s.clock.call_original);
    if (!s.on || g_echo.off) return original(clock, ticks);
    SkyCount& n = s.n;
    const bool ticked = InterlockedExchange(&s.ticked, 0) != 0;
    InterlockedIncrement(&n.clock_steps);
    if (!ticked) InterlockedIncrement(&n.clock_no_tick);
    if (s.tick_thread && GetCurrentThreadId() == s.tick_thread) {
        InterlockedIncrement(&n.clock_on_tick);
        if (ticked) InterlockedExchange(&s.proof_clock, 1);
    } else if (s.tick_thread) {
        InterlockedIncrement(&n.clock_elsewhere), SkyUnsafe(s, "a clock step of the game ran on another thread than the mod's own step");
    }
    if (s.in_weather) InterlockedIncrement(&n.weather_in_clock), SkyUnsafe(s, "a clock step of the game began while its weather step was running");
    InterlockedIncrement(&s.in_clock);
    SkyAsk ask = {};
    const bool asked = InterlockedCompareExchange(&s.order.state, 2, 1) == 1;
    if (asked) ask = s.order.ask, InterlockedExchange(&s.order.state, 0);
    uint32_t hand = ticks;
    bool did_set = false, looked = false;
    int32_t day_seen = 0, hour_seen = 0;
    if (!clock) {
        InterlockedIncrement(&n.no_clock);
    } else {
        Guarded(&s.dead, "the shared time of day", [&] {
            const uint32_t to_hand = SkyClockBefore(s, clock, ticks, asked ? &ask : nullptr, &did_set);
            day_seen = Rd<int32_t>(clock, 0x50), hour_seen = static_cast<int32_t>(Rd<float>(clock, 0x48));
            hand = to_hand, looked = true;
        });
    }
    original(clock, hand);
    if (looked) {
        Guarded(&s.dead, "the shared time of day", [&] {
            const int32_t day = Rd<int32_t>(clock, 0x50), hour = static_cast<int32_t>(Rd<float>(clock, 0x48));
            if (day == day_seen && hour == hour_seen) return;
            const bool next = (day - day_seen) * 24 + hour - hour_seen == 1;
            ++n.told, n.told_jumps += !next, n.told_by_set += !next && did_set;
        });
    }
    if (ticks) InterlockedExchange64(&s.stepped_at, Now());
    InterlockedDecrement(&s.in_clock);
}

inline void SkyWeatherBefore(Sky& s, float seconds) {
    SkyCount& n = s.n;
    BYTE* mgr = Global(kWeatherMgr);
    const LONG job = mgr ? Rd<LONG>(mgr, 0x71F0) : 0;
    if (mgr) InterlockedIncrement(job ? &n.job_running : &n.job_done);
    if (!s.unsafe && !s.proven) {
        const bool tick = InterlockedExchange(&s.proof_tick, 0) != 0, clock_step = InterlockedExchange(&s.proof_clock, 0) != 0;
        if (tick && clock_step) InterlockedIncrement(&s.proof_ticks), InterlockedIncrement(&s.proof_clocks);
        if (mgr && !job) InterlockedIncrement(&s.proof_free);
        if (InterlockedIncrement(&s.proof) >= kSkyProof) {
            const LONG ticks = InterlockedExchange(&s.proof_ticks, 0), clocks = InterlockedExchange(&s.proof_clocks, 0), done = InterlockedExchange(&s.proof_free, 0);
            InterlockedExchange(&s.proof, 0);
            if (ticks >= kSkyProof / 2 && clocks >= kSkyProof / 2 && done >= kSkyProof / 2) InterlockedExchange(&s.proven, 1);
            else InterlockedIncrement(&n.proof_again);
        }
    }
    SkyPlan& p = s.plan;
    if (InterlockedCompareExchange(&p.state, 2, 1) != 1) return;
    const BYTE* co = Global(kAreaCoordinator);
    if (s.unsafe || !s.proven) {
        ++n.w_unproven;
    } else if (!mgr || mgr != p.mgr) {
        ++n.w_other_mgr;
    } else if (Now() - p.at > g_echo.freq / 4) {
        ++n.w_late;
    } else if (job) {
        ++n.w_busy;
    } else if (!Rd<uint64_t>(mgr, 0x7250)) {
        ++n.w_no_map;
    } else if (Rd<uint64_t>(mgr, 0x58) != p.cells || Rd<int32_t>(mgr, 0x68C0) != p.set) {
        ++n.w_changed;
    } else if (!co || !Rd<BYTE>(co, 0xA8) || Rd<int>(co, 0x30) || Rd<uint16_t>(co, 0x50) != p.area) {
        ++n.w_moving;
    } else {
        BYTE* rows = mgr + kSkyRowsAt + static_cast<size_t>(p.set) * kSkyCells * kSkyRowBytes;
        const bool news = p.rows_at != s.rows_used;
        int written = 0, marks = 0;
        for (int cell = 0; cell < kSkyCells; ++cell) {
            if (!(p.cells >> cell & 1)) continue;
            BYTE* r = rows + static_cast<size_t>(cell) * kSkyRowBytes;
            const SkyPlanRow& w = p.row[cell];
            marks += (r[0x58] & 6) != 0;
            const bool kind = Rd<int32_t>(r, 0) != w.kind, pieces = memcmp(r + 0xC, w.piece, sizeof(w.piece)) != 0, dry = (r[0x58] & 1) != w.dry;
            const bool times = memcmp(r + 4, &w.start, 4) || memcmp(r + 8, &w.until, 4) || memcmp(r + 0x5C, &w.chance, 4);
            if (!kind && !pieces && !dry && !times) continue;
            memcpy(r, &w.kind, 4), memcpy(r + 4, &w.start, 4), memcpy(r + 8, &w.until, 4), memcpy(r + 0xC, w.piece, sizeof(w.piece)), memcpy(r + 0x5C, &w.chance, 4);
            r[0x58] = static_cast<BYTE>((r[0x58] & 0xFE) | w.dry);
            ++written;
            if (!news) n.put_kind += kind, n.put_pieces += pieces, n.put_dry += dry, n.put_times += times && !kind && !pieces && !dry;
        }
        s.own_marks = marks;
        if (written) {
            const uint32_t no_number = 0x7FC00000;
            memcpy(mgr + 0x7280, &no_number, 4);
            ++n.w_writes, ++n.map_resets, n.w_takes += news, (news ? n.w_rows : n.w_back) += written;
            if (p.at_once) mgr[0x6B45] = 1, ++n.at_once;
        }
        if (memcmp(mgr + 0x68CC, &p.last, 4) || memcmp(mgr + 0x68D0, &p.next, 4)) memcpy(mgr + 0x68CC, &p.last, 4), memcpy(mgr + 0x68D0, &p.next, 4), ++n.w_pass_set;
        const float mine = Rd<float>(mgr, 0x68C8);
        float to = p.told != s.told_used ? p.weather : mine;
        const float whole = Finite(seconds) && seconds > 0.0f ? floorf(seconds < 600.0f ? seconds : 600.0f) : 0.0f;
        if (!(to <= p.next - 1.0f - whole)) to = p.next - 1.0f - whole;
        if (!(to >= p.last)) to = p.last;
        if (memcmp(&to, &mine, 4)) memcpy(mgr + 0x68C8, &to, 4), ++n.w_clock_set;
        s.told_used = p.told, s.rows_used = p.rows_at, ++n.w_followed;
        InterlockedExchange(&s.followed, 1);
    }
    InterlockedExchange(&p.state, 0);
}
inline void SkyWeatherStep(Sky& s, void* unused, float seconds) {
    const auto original = reinterpret_cast<void (*)(void*, float)>(s.weather.call_original);
    if (!s.on || g_echo.off) return original(unused, seconds);
    SkyCount& n = s.n;
    const LONG me = static_cast<LONG>(GetCurrentThreadId());
    InterlockedIncrement(&n.weather_steps);
    if (s.tick_thread) InterlockedIncrement(static_cast<DWORD>(me) == s.tick_thread ? &n.weather_on_tick : &n.weather_elsewhere);
    for (volatile LONG& id : s.thread)
        if (id == me || (!id && (InterlockedCompareExchange(&id, me, 0) == 0 || id == me))) break;
    if (InterlockedIncrement(&s.in_weather) > 1) InterlockedIncrement(&n.weather_twice), SkyUnsafe(s, "two weather steps of the game ran at once");
    if (s.in_tick) InterlockedIncrement(&n.weather_in_tick), SkyUnsafe(s, "a weather step of the game ran while the mod's own step was running");
    if (s.in_clock) InterlockedIncrement(&n.weather_in_clock), SkyUnsafe(s, "a weather step of the game ran while its clock step was running");
    Guarded(&s.rows_dead, "the shared weather", [&] { SkyWeatherBefore(s, seconds); });
    original(unused, seconds);
    InterlockedDecrement(&s.in_weather);
}
inline void SkyClockHook(BYTE* clock, uint32_t ticks) { SkyClockStep(g_sky, clock, ticks); }
inline void SkyWeatherHook(void* unused, float seconds) { SkyWeatherStep(g_sky, unused, seconds); }

constexpr uint32_t kSetHourSlot = 0x84D4530, kSetHour = 0x74F220;
constexpr uint32_t kRestSets[] = {0x2D0F94F, 0x2D0F9A0, 0x2D0F9E0, 0x2183671};
enum RoomWhat : LONG { kRoomAlone, kRoomHost, kRoomGuest, kRoomGuestNoHour };
struct RoomHour {
    Patch8 slot;
    BYTE* dll = nullptr;
    void* original = nullptr;
    bool tried = false, on = false;
    volatile LONG dead = 0, what = 0, hour = 0;
    volatile LONG held = 0;
    LONG told = 0;
};
inline RoomHour g_room_hour;
inline bool RestHeld(Sky& s, RoomHour& r) {
    const LONG what = r.what, bits = r.hour;
    if (g_echo.off || s.dead || what == kRoomAlone || BrokenOnPurpose(kBreakRoomHour)) return false;
    const BYTE* gm = Global(kGameModule);
    BYTE* clock = gm ? Rd<BYTE*>(gm, 0x58) : nullptr;
    if (!clock) return false;
    if (what == kRoomGuest) {
        SkyAsk ask = {};
        memcpy(&ask.hour, &bits, 4);
        const float mine = Rd<float>(clock, 0x20);
        float ahead = ask.hour - mine;
        if (ahead > 12.0f) ahead -= 24.0f, ask.day_step = -1;
        if (ahead <= -12.0f) ahead += 24.0f, ask.day_step = 1;
        ask.what = 2, ask.apart = ahead * 3600.0f;
        if (Finite(mine) && mine >= 0.0f && mine < 24.0f) SkySet(s, clock, ask);
    }
    InterlockedIncrement(&r.held);
    return true;
}
inline void SetHourHook(float hour, float seconds) {
    const BYTE* const back = static_cast<const BYTE*>(_ReturnAddress());
    RoomHour& r = g_room_hour;
    bool rest = false, held = false;
    for (uint32_t at : kRestSets) rest |= back == r.dll + at;
    if (rest) Guarded(&r.dead, "the hour in a room", [&] { held = RestHeld(g_sky, r); });
    if (!held) reinterpret_cast<void (*)(float, float)>(r.original)(hour, seconds);
}
inline void OpenRoomHour(RoomHour& r) {
    r.tried = true;
    BYTE* const d = g_figures.dll;
    BYTE* const game = g_echo.base + kSetHour;
    bool same = Rd<BYTE*>(d, kSetHourSlot) == game;
    for (uint32_t at : kRestSets) same = same && d[at - 6] == 0xFF && d[at - 5] == 0x15 && d + at + Rd<int32_t>(d, at - 4) == d + kSetHourSlot;
    const void* const hook = reinterpret_cast<const void*>(&SetHourHook);
    r.dll = d, r.original = game;
    r.on = same && r.slot.Prepare(d + kSetHourSlot, reinterpret_cast<const BYTE*>(&r.original), reinterpret_cast<const BYTE*>(&hook)) && r.slot.Enable();
    Event("room hour: %s", r.on ? "on" : "OFF, DIFFERENT CODE: each one's rest moves his own clock");
}
inline void RoomHourStep(const Sky& s, const SkyIn& in) {
    RoomHour& r = g_room_hour;
    if (!r.tried && g_figures.ready) Guarded(&r.dead, "the hour in a room", [&] { OpenRoomHour(r); });
    bool open = in.two && in.open;
    if (!in.guest)
        for (int i = 2; i <= ds2more::kSeats; ++i) open |= ds2more::g_table.seat[i].state.open != 0;
    LONG what = !open ? kRoomAlone : in.guest ? kRoomGuestNoHour : kRoomHost;
    const SkyNow& now = s.his.now;
    const double ago = static_cast<double>(in.qpc - now.at) / static_cast<double>(g_echo.freq);
    if (what == kRoomGuestNoHour && now.used && ago <= 15.0 && !SkyOwnTime(in.mine & 0xFFFF) && !SkyOwnTime(now.area)) {
        float hour = static_cast<float>(fmod(static_cast<double>(now.hour) + (now.runs && ago > 0.0 ? static_cast<double>(now.speed) * ago / 3600.0 : 0.0), 24.0));
        if (!(hour >= 0.0f && hour < 24.0f)) hour = 0.0f;
        LONG bits;
        memcpy(&bits, &hour, 4);
        InterlockedExchange(&r.hour, bits), what = kRoomGuest;
    }
    InterlockedExchange(&r.what, what);
    if (r.told != r.held) r.told = r.held, Event("room hour: a rest did not move the clock (%ld so far), %s", r.told, what == kRoomHost ? "this PC is the host" : what == kRoomGuest ? "it has the host's hour" : "no hour of the host's to take");
}

inline SkyIn SkyInNow(bool world) {
    SkyIn in = {};
    PairGlue& g = g_pair;
    const PairRole role = g.wire.pair.role;
    in.two = g_two_pcs, in.guest = g_two_pcs && (g_friend_link || role == PairRole::Join), in.tells = g_two_pcs ? role == PairRole::Host && !g_friend_link : g_apart;
    in.world = world, in.qpc = Now(), in.micro = ToMicro(in.qpc), in.mine = MyWord(world, (g_echo.s.bits0 & kLeaveBits) != 0);
    if (g_two_pcs && g.open) {
        AcquireSRWLockShared(&g.wire.lock);
        if (const Line* l = g_net.play) in.open = l->state == LineState::Open && l->ready, in.his = l->his_word, in.his_at = l->his_word_at;
        ReleaseSRWLockShared(&g.wire.lock);
    }
    return in;
}
inline void SkyTickBegins() { SkyTickBegins(g_sky); }
inline void SkyStep(bool world) {
#ifdef DS2COOP_HIDDEN
    if (g_sky.on && BrokenOnPurpose(kBreakClock) == g_clock_menus.written) BrokenOnPurpose(kBreakClock) ? g_clock_menus.Disable() : static_cast<void>(g_clock_menus.Enable());
#endif
    if (!g_sky.on) return;
    const SkyIn in = SkyInNow(world && g_echo.sam_model);
    SkyStep(g_sky, in);
    if (kSeat == 1) RoomHourStep(g_sky, in);
}

inline void SkyClockText(char* out, size_t room, int day, float hour) {
    if (!(Finite(hour) && hour >= 0.0f && hour < 24.0f)) return void(_snprintf_s(out, room, _TRUNCATE, "day %d, an hour that makes no sense", day));
    const int h = static_cast<int>(hour);
    const float minutes = (hour - static_cast<float>(h)) * 60.0f;
    const int m = static_cast<int>(minutes);
    _snprintf_s(out, room, _TRUNCATE, "day %d %02d:%02d:%02d", day, h, m, static_cast<int>((minutes - static_cast<float>(m)) * 60.0f));
}
inline void LogSkyOf(const Sky& s, void (*log)(const char*, ...)) {
    static const char* const kWhy[kSkyWhys] = {"the host's time of day is followed", "no line to the host", "no news from the host for 2 s", "the host is loading", "the host is in a scene", "the host changes region",
                                               "the host's game is paused", "this PC is loading", "this PC is in a scene", "this PC changes region", "this PC's game is paused", "the host has told nothing yet",
                                               "what the host told is older than 15 s", "the host's clock does not run", "a place with its own time"};
    static const char* const kWait[kSkyWaits] = {"", "as the time of day", "", "", "the host is in another area", "the host tells no weather now", "another set of rows", "other cells", "no map of cells",
                                                 "the host's pass is not all here yet", "pass times that make no sense", "a place with its own time"};
    const SkyCount& n = s.n;
    const SkyIn& in = s.in;
    const SkyMine& me = s.me;
    const SkyNow& his = s.his.now;
    const char* off = !s.on ? (s.no_room ? " OFF (ITS HOOKS COULD NOT BE PLACED)" : " OFF (BYTES DIFFER)") : s.dead ? " OFF AFTER A FAULT" : "";
    const char* role = !s.on        ? "not used"
                       : in.guest   ? "this PC follows the host: "
                       : !in.tells  ? "nobody to share the sky with: nothing is told, nothing is changed"
                       : in.two     ? "this PC is the host: it tells its sky and changes nothing in its own game"
#ifndef DS2COOP_RELEASE
                                    : "one-PC test: this PC tells its sky to itself and changes nothing";
#else
                                    : "no other PC";
#endif
    char mine[64], host[160];
    _snprintf_s(host, sizeof(host), _TRUNCATE, "%s", in.guest ? "nothing told yet" : "is not followed on this PC");
    SkyClockText(mine, sizeof(mine), me.day, me.hour);
    float apart = 0.0f;
    if (his.used) {
        char when[64];
        const double ago = static_cast<double>(Now() - his.at) / static_cast<double>(g_echo.freq);
        float by_now = his.runs ? static_cast<float>(fmod(static_cast<double>(his.hour) + static_cast<double>(his.speed) * (ago < 0.0 ? 0.0 : ago > 15.0 ? 15.0 : ago) / 3600.0, 24.0)) : his.hour;
        if (!(by_now < 24.0f)) by_now = 0.0f;
        SkyClockText(when, sizeof(when), his.day, by_now);
        _snprintf_s(host, sizeof(host), _TRUNCATE, "%s by now (%s at %.1f, told %.1f s ago)", when, his.runs ? "runs" : "does not run", his.speed, ago);
        if (me.clock) apart = (by_now - me.hour > 12.0f ? by_now - me.hour - 24.0f : by_now - me.hour <= -12.0f ? by_now - me.hour + 24.0f : by_now - me.hour) * 3600.0f;
    }
    log("sky%s: %s%s | time of day: mine %s at %.1f game s a second (a day takes %.0f s; factors %.2f %.2f %.2f %.2f), the host's %s, apart %.0f game s (a minus: mine is ahead) | steered %ld steps (factor now %.2f, least %.2f, most %.2f), "
        "set %ld times (largest %.0f game s) | hours told to the mission scripts %ld (not the next hour: %ld; by a set of mine: %ld) | my clock held: paused %ld, script %ld, timed change %ld, cycle off %ld, switch %ld | "
        "in a scene %ld steps (held %ld), set while loading %d times",
        off, role, s.on && in.guest ? kWhy[s.why_now] : "", me.clock ? mine : "no clock", me.rate, me.per_day, me.factor[0], me.factor[1], me.factor[2], me.factor[3], host, apart, n.steered, s.factor_now, s.factor_least,
        s.factor_most, n.sets, s.largest_set, n.told, n.told_jumps, n.told_by_set, n.held[kHeldPause], n.held[kHeldScript], n.held[kHeldTimed], n.held[kHeldCycleOff], n.held[kHeldSwitch], n.scene_steps, n.scene_held, s.load_sets);
    log("sky clock: steps in which the host's time was followed %ld | not followed: no line %ld, no news %ld, host loading %ld, host in a scene %ld, host changing region %ld, host paused %ld, me loading %ld, me in a scene %ld, "
        "me changing region %ld, me paused %ld, nothing told yet %ld, told too long ago %ld, host's clock not running %ld, a place with its own time %ld | asked of the clock step and not done: my clock held %ld, no ticks %ld, "
        "too late %ld, another clock %ld, busy %ld, too many ticks %ld, my clock has no speed %ld, a set too soon after a set %ld, no clock %ld | day kept at 0 %ld",
        n.why[kSkyFollows], n.why[kSkyNoLine], n.why[kSkyNoNews], n.why[kSkyHostOut], n.why[kSkyHostScene], n.why[kSkyHostMoves], n.why[kSkyHostStands], n.why[kSkyMeOut], n.why[kSkyMeScene], n.why[kSkyMeMoves],
        n.why[kSkyMeStands], n.why[kSkyNothingYet], n.why[kSkyOld], n.why[kSkyHostHeld], n.why[kSkyOwnTime], n.order_held, n.order_no_ticks, n.order_late, n.order_other_clock, n.order_busy, n.too_many_ticks, n.no_speed,
        n.set_waits, n.no_clock, n.day_floor);
    log("sky told: my sky told %ld times, rows %ld | not told: not in the world %ld, no clock %ld, numbers that make no sense %ld | weather not told: no manager %ld, no map of cells %ld, changing region %ld, "
        "forecast job running %ld, set or cells that make no sense %ld, between a load and its pass %ld, rows that make no sense %ld | seen: dry switch %ld, cells with a chance above 0 now %d, third speed factor not 1 %ld, "
        "extra seconds %ld",
        n.told_now, n.told_rows, n.tell_out, n.tell_no_clock, n.tell_odd, n.quiet[kQuietNoManager], n.quiet[kQuietNoMap], n.quiet[kQuietMoving], n.quiet[kQuietJob], n.quiet[kQuietSet], n.quiet[kQuietUnsettled],
        n.quiet[kQuietOdd], n.seen_dry, s.chances, n.seen_factor, n.seen_extra);
    char writing[300];
    if (!s.on || !in.guest) _snprintf_s(writing, sizeof(writing), _TRUNCATE, "not on this PC (only a PC that joins writes weather)");
    else if (s.unsafe) _snprintf_s(writing, sizeof(writing), _TRUNCATE, "OFF for this session (%s)", s.unsafe_why ? s.unsafe_why : "the safe order was broken");
    else if (!s.proven) _snprintf_s(writing, sizeof(writing), _TRUNCATE, "waiting for its self-check (%ld of %ld safe steps)", s.proof, kSkyProof);
    else _snprintf_s(writing, sizeof(writing), _TRUNCATE, "on%s%s", s.wait_now != kSkyWrites ? ", waiting: " : "", kWait[s.wait_now]);
    log("sky weather%s: weather writing: %s | weather clock mine %.0f, the host's %.0f; last pass mine %.0f, the host's %.0f; next pass mine %.0f, the host's %.0f; set mine %d, the host's %d; cells mine %d, the host's %d | "
        "steps followed %ld; rows taken from the host %ld in %ld steps; put back %ld (kind %ld, pieces %ld, dry %ld, times only %ld); weather clock set %ld, pass times set %ld, map key reset %ld, shown at once %ld; "
        "cells with marks of my own game %d",
        !s.on ? "" : s.rows_dead ? " OFF AFTER A FAULT" : "", writing, me.weather, his.weather, me.last, his.last, me.next, his.next, me.set, his.set, SkyCellCount(me.cells), SkyCellCount(his.cells), n.w_followed, n.w_rows,
        n.w_takes, n.w_back, n.put_kind, n.put_pieces, n.put_dry, n.put_times, n.w_clock_set, n.w_pass_set, n.map_resets, n.at_once, s.own_marks);
    log("sky weather waits: steps in which no weather was to be written: as the time of day %ld, self-check not passed yet %ld, self-check failed %ld, host in another area %ld, host tells no weather %ld, another set %ld, "
        "other cells %ld, no map of cells %ld, the host's pass not all here %ld, pass times that make no sense %ld, a place with its own time %ld | asked of the weather step and not done: self-check %ld, another manager %ld, too late %ld, "
        "forecast job still running %ld, no map of cells %ld, set or cells changed %ld, changing region %ld, busy %ld",
        n.wait[kSkyAsClock], n.wait[kSkyUnproven], n.wait[kSkyUnsafe], n.wait[kSkyOtherArea], n.wait[kSkyNoWeather], n.wait[kSkyOtherSet], n.wait[kSkyOtherCells], n.wait[kSkyNoMap], n.wait[kSkyNotWhole], n.wait[kSkyOddPasses], n.wait[kSkyOwnPlace],
        n.w_unproven, n.w_other_mgr, n.w_late, n.w_busy, n.w_no_map, n.w_changed, n.w_moving, n.plan_busy);
    int threads = 0;
    for (const volatile LONG& id : s.thread) threads += id != 0;
    LONG refused = 0;
    for (LONG v : n.odd) refused += v;
    log("sky threads: clock steps on the tick's thread %ld, on another %ld, without a tick before %ld | weather steps on the tick's thread %ld, on others %ld (%d different threads) | weather step while the tick ran %ld, "
        "while a clock step ran %ld, two at once %ld | forecast job still running at a weather step %ld, done %ld | self-check %s: %ld of %ld steps, begun again %ld times | refused from the host %ld: place %ld, zero %ld, "
        "kind %ld, piece %ld, dry %ld, chance %ld, pass %ld, start %ld, until %ld, hour %ld, day %ld, runs %ld, speed %ld, has %ld, weather %ld, last %ld, last too old %ld, next %ld, set %ld, cells %ld",
        n.clock_on_tick, n.clock_elsewhere, n.clock_no_tick, n.weather_on_tick, n.weather_elsewhere, threads, n.weather_in_tick, n.weather_in_clock, n.weather_twice, n.job_running, n.job_done,
        s.unsafe ? "failed" : s.proven ? "passed" : "running", s.proven ? kSkyProof : s.proof, kSkyProof, n.proof_again, refused, n.odd[kOddPlace], n.odd[kOddZero], n.odd[kOddKind], n.odd[kOddPiece], n.odd[kOddDry], n.odd[kOddChance],
        n.odd[kOddPass], n.odd[kOddStart], n.odd[kOddUntil], n.odd[kOddHour], n.odd[kOddDay], n.odd[kOddRuns], n.odd[kOddSpeed], n.odd[kOddHas], n.odd[kOddWeather], n.odd[kOddLast], n.odd[kOddLastOld], n.odd[kOddNext], n.odd[kOddSet],
        n.odd[kOddCells]);
}
inline void LogSky() {
    if (g_log_now) LogSkyOf(g_sky, g_log_now);
}

inline void PrepareSky(NearPage& page) {
    Sky& s = g_sky;
    BYTE* b = g_echo.base;
    static const BYTE clock_step[] = {0x40, 0x53, 0x48, 0x83, 0xEC, 0x30, 0x48, 0x8B, 0xD9, 0xC6, 0x41, 0x7C, 0x00};
    static const BYTE weather_step[] = {0x48, 0x8B, 0xC4, 0x53, 0x56, 0x48, 0x83, 0xEC, 0x68};
    static const BYTE calls_clock[] = {0x49, 0x8B, 0x4D, 0x58, 0xE8};
    static const BYTE seen_from[] = {0xC5, 0xF8, 0x10, 0x43, 0x20, 0xC5, 0xFB, 0x10, 0x4B, 0x30};
    static const BYTE seen_to[] = {0xC5, 0xF8, 0x11, 0x06, 0xC5, 0xFB, 0x11, 0x4E, 0x10};
    static const BYTE in_front[] = {0x80, 0x39, 0x00, 0x75, 0x06, 0x80, 0x79, 0x02, 0x00, 0x74, 0x14};
    static const BYTE jumps_in[] = {0xE9, 0x01, 0x00, 0x00, 0x00};
    static const BYTE job_count[] = {0xF0, 0xFF, 0x83, 0xF0, 0x71, 0x00, 0x00};
    static const BYTE job_has[] = {0x4C, 0x89, 0x71, 0x18};
    static const BYTE start_is[] = {0x41, 0x8B, 0x86, 0xC8, 0x68, 0x00, 0x00, 0x89, 0x82, 0xC4, 0x08, 0x00, 0x00};
    static const BYTE row_at[] = {0x48, 0x8D, 0x14, 0x40, 0x41, 0xB8, 0x04, 0x00, 0x00, 0x00, 0x48, 0xC1, 0xE2, 0x05, 0x48, 0x81, 0xC2, 0xC0, 0x08, 0x00, 0x00};
    static const BYTE set_two[] = {0xC7, 0x83, 0xC0, 0x68, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00};
    static const BYTE set_one[] = {0xC7, 0x83, 0xC0, 0x68, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00};
    static const BYTE at_once[] = {0xC6, 0x86, 0x45, 0x6B, 0x00, 0x00, 0x01};
    static const BYTE at_once_over[] = {0x41, 0xC6, 0x86, 0x45, 0x6B, 0x00, 0x00, 0x00};
    static const BYTE map_key[] = {0xC5, 0xF2, 0x58, 0x83, 0xC8, 0x68, 0x00, 0x00, 0xC5, 0xF8, 0x2E, 0x83, 0x80, 0x72, 0x00, 0x00};
    static const BYTE map_there[] = {0x48, 0x39, 0xB3, 0x50, 0x72, 0x00, 0x00};
    static const BYTE takes_mgr[] = {0x48, 0x8B, 0x1D};
    const struct {
        uint32_t at;
        const BYTE* bytes;
        size_t count;
    } lists[] = {{kClockStep, clock_step, sizeof(clock_step)}, {kWeatherStep, weather_step, sizeof(weather_step)}, {0x71318A, calls_clock, sizeof(calls_clock)}, {0x6EAC6D, seen_from, sizeof(seen_from)},
                 {0x6EAC81, seen_to, sizeof(seen_to)},         {0x1EF2C60, in_front, sizeof(in_front)},           {0x1EF2C7A, jumps_in, sizeof(jumps_in)},       {0x1EF3176, job_count, sizeof(job_count)},
                 {0x1EF255D, job_has, sizeof(job_has)},        {0x1EF3450, start_is, sizeof(start_is)},           {0x1EF98EB, row_at, sizeof(row_at)},           {0x1EF2BB9, set_two, sizeof(set_two)},
                 {0x1EF2C32, set_one, sizeof(set_one)},        {0x1EF9FAA, at_once, sizeof(at_once)},             {0x1EF44B7, at_once_over, sizeof(at_once_over)}, {0x1EFB0EF, map_key, sizeof(map_key)},
                 {0x1EF2D74, map_there, sizeof(map_there)},    {0x1EF2C89, takes_mgr, sizeof(takes_mgr)}};
    bool same = 0x713193u + static_cast<uint32_t>(Rd<int32_t>(b, 0x71318F)) == kClockStep && 0x1EF2C90u + static_cast<uint32_t>(Rd<int32_t>(b, 0x1EF2C8C)) == kWeatherMgr;
    for (const auto& l : lists) same = same && !memcmp(b + l.at, l.bytes, l.count);
    s.on = s.no_room = false;
    if (!same) return;
    const size_t used = page.used;
    s.on = s.clock.Prepare(page, b + kClockStep, reinterpret_cast<const void*>(&SkyClockHook), sizeof(clock_step)) &&
           s.weather.Prepare(page, b + kWeatherStep, reinterpret_cast<const void*>(&SkyWeatherHook), sizeof(weather_step));
    if (!s.on) s.no_room = true, page.used = used, s.clock = {}, s.weather = {};
    static const BYTE rule[8] = {0xC9, 0x74, 0x2B, 0x48, 0xB8, 0x7F, 0x16, 0x08}, without[8] = {0xC9, 0x74, 0x2B, 0x48, 0xB8, 0x5B, 0x14, 0x08};
    if (s.on && !g_clock_menus.Prepare(b + 0x6EAAA8, rule, without)) Event("sky: the clock's rule differs: it stands while a menu is open");
}
inline void OpenSky() {
    Sky& s = g_sky;
    if (!s.on) return;
    if (s.clock.Enable() && s.weather.Enable()) return void(g_clock_menus.Enable());
    s.weather.Disable(), s.clock.Disable(), s.on = false, s.no_room = true;
}
inline void CloseSky() {
    g_room_hour.slot.Disable();
    g_clock_menus.Disable();
    if (g_sky.on) g_sky.weather.Disable(), g_sky.clock.Disable();
}

}
