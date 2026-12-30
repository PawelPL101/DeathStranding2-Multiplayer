struct SkTold { int old_day, old_hour, new_day, new_hour; };
struct SkPc {
    Sky sky;
    BYTE module[0x600], state[0x200], coord[0x100], clock[0x90];
    BYTE* mgr;
    SkyIn in;
    bool world, job_waits, no_mgr, bad_mgr, no_clock, bad_clock, nest, no_map;
    int difficulty, cell, jobs_due;
    float weather_speed;
    uint32_t dice;
    int bt[64];
    bool sunny[64];
    SkTold told[256];
    int tolds, clock_steps, weather_steps, passes, rolled, map_builds, saw_at_once, saw_nan;
    uint32_t got_ticks, got_seconds;
    BYTE shown[64];
    LsSide side;
    uint64_t map_cells;
    int read_low;
};
static SkPc g_sk_host, g_sk_guest, g_sk_twin, g_sk_more[2];
static SkPc* g_sk = nullptr;
static int g_sk_beside = 0;
static const double g_sk_spt = 1e-7;
static LONG64 g_sk_t = 0;
constexpr uint64_t kSkCells = 0x8000000000010F2Full;

static void SkPutF(void* p, size_t off, float v) { memcpy(static_cast<BYTE*>(p) + off, &v, 4); }
static void SkPutI(void* p, size_t off, int v) { memcpy(static_cast<BYTE*>(p) + off, &v, 4); }
static uint64_t SkU(const void* p) { return reinterpret_cast<uint64_t>(p); }
static float SkNan() {
    const uint32_t bits = 0x7FC00000;
    float f;
    memcpy(&f, &bits, 4);
    return f;
}
static void SkNow(LONG64 t) {
    LARGE_INTEGER q;
    QueryPerformanceCounter(&q);
    g_time_ahead = t - q.QuadPart;
}

static void SkHeard(void*, const BYTE* was, const BYTE* now) {
    SkPc& pc = *g_sk;
    if (pc.tolds < 256) pc.told[pc.tolds] = {Rd<int>(was, 8), Rd<int>(was, 0xC), Rd<int>(now, 8), Rd<int>(now, 0xC)};
    ++pc.tolds;
}
static void* g_sk_slots[2] = {nullptr, reinterpret_cast<void*>(&SkHeard)};
static void** g_sk_listener = g_sk_slots;
static void* g_sk_listeners[1] = {&g_sk_listener};
static void SkCut(BYTE* c, size_t at, float hour) {
    const int h = static_cast<int>(hour);
    const float m = (hour - static_cast<float>(h)) * 60.0f;
    const int mm = static_cast<int>(m);
    SkPutI(c, at, h), SkPutI(c, at + 4, mm), SkPutI(c, at + 8, static_cast<int>((m - static_cast<float>(mm)) * 60.0f));
}
static void SkAdvance(BYTE* c, float seconds) {
    float h = seconds / 3600.0f + Rd<float>(c, 0x20);
    SkCut(c, 0x2C, h), SkPutF(c, 0x20, h);
    if (h < 24.0f) return;
    int day = Rd<int>(c, 0x28);
    do h -= 24.0f, ++day;
    while (h >= 24.0f);
    SkPutF(c, 0x20, h), SkCut(c, 0x2C, h), SkPutI(c, 0x28, day);
}
static void SkWeatherStep(void*, float seconds);
static void SkClockStep(BYTE* c, uint32_t ticks) {
    SkPc& pc = *g_sk;
    ++pc.clock_steps, pc.got_ticks = ticks;
    if (!c) return;
    if (pc.nest) pc.nest = false, SkyWeatherStep(pc.sky, nullptr, 0.0f);
    c[0x7C] = 0;
    const BYTE* gs = Global(kGameState);
    const bool stands = gs && ((Rd<uint64_t>(gs, 0x160) & 0x82100F108167Full) || (Rd<uint32_t>(gs, 0x168) & 0x14A0));
    if (stands) c[0x7C] = 1;
    if (c[0x39] || stands) return;
    const float hour = Rd<float>(c, 0x20), night = 5.0f > hour || hour > 19.0f ? Rd<float>(c, 0x68) : 1.0f;
    SkPutF(c, 0x64, night);
    const double rest = static_cast<double>(ticks) * g_sk_spt * Rd<float>(c, 0x60) * night * Rd<float>(c, 0x78) * Rd<float>(c, 0x6C);
    if (const float left = Rd<float>(c, 0x3C); left > 0) {
        const float step = static_cast<float>(rest * Rd<float>(c, 0x40));
        SkPutF(c, 0x3C, left - step), SkAdvance(c, step);
    } else if (c[0x38] && !c[0x7D]) {
        SkAdvance(c, static_cast<float>(rest * static_cast<double>(86400.0f / Rd<float>(c, 0x44))));
    }
    if (Rd<int>(c, 0x28) != Rd<int>(c, 0x50) || static_cast<int>(Rd<float>(c, 0x20)) != static_cast<int>(Rd<float>(c, 0x48))) {
        void* const* list = Rd<void* const*>(c, 0x88);
        for (int i = 0; i < Rd<int>(c, 0x80); ++i) {
            void*** const listener = static_cast<void***>(list[i]);
            reinterpret_cast<void (*)(void*, const BYTE*, const BYTE*)>((*listener)[1])(listener, c + 0x48, c + 0x20);
        }
        memcpy(c + 0x48, c + 0x20, 0x18);
    }
}
static void SkSetTime(SkPc& pc, float hour) {
    const float now = Rd<float>(pc.clock, 0x20);
    SkAdvance(pc.clock, ((hour < now ? hour + 24.0f : hour) - now) * 3600.0f);
}
static void SkSleep(SkPc& pc) {
    const float now = Rd<float>(pc.clock, 0x20);
    SkSetTime(pc, now >= 5.0f && now < 17.0f ? 18.0f : 6.0f), pc.mgr[0x6B3D] = 1;
}
static void SkLoadClock(SkPc& pc, float hour, int day) {
    BYTE* c = pc.clock;
    SkPutF(c, 0x20, hour), SkPutI(c, 0x28, day), SkCut(c, 0x2C, hour), memcpy(c + 0x48, c + 0x20, 0x18);
}
static void SkLoadWeather(SkPc& pc) {
    BYTE* m = pc.mgr;
    SkPutF(m, 0x68D8, 30.0f), m[0x6B45] = 1, SkPutF(m, 0x68C4, 1.0f), SkPutF(m, 0x68CC, Rd<float>(m, 0x68C8) - 1.0f), SkPutF(m, 0x68D0, Rd<float>(m, 0x68C8) - 1.0f);
}
static void SkLoadSave(SkPc& pc) {
    BYTE* rows = pc.mgr + 0x8C0 + Rd<int>(pc.mgr, 0x68C0) * 64 * 0x60;
    for (int cell = 0; cell < 64; ++cell) {
        BYTE* r = rows + cell * 0x60;
        SkPutI(r, 0, (cell * 3 + 1) % 14), SkPutF(r, 4, Rd<float>(pc.mgr, 0x68C8) - 300.0f), SkPutF(r, 8, Rd<float>(pc.mgr, 0x68C8) + 18300.0f);
        for (int i = 0; i < 32; ++i) r[0xC + i] = static_cast<BYTE>((cell + i) & 3);
    }
    SkLoadWeather(pc);
}

static BYTE SkDice(SkPc& pc, float t, int cell, int kind) {
    static const int chance[14][3] = {{60, 85, 95}, {40, 75, 92}, {25, 60, 90}, {10, 40, 80}, {70, 90, 98}, {5, 20, 60}, {50, 70, 90},
                                      {30, 50, 70}, {20, 80, 95}, {45, 65, 85}, {15, 35, 55}, {65, 80, 99}, {35, 55, 75}, {55, 75, 88}};
    if (kind < 0 || kind > 13) return ++g_sk_beside, BYTE{0};
    uint32_t v = static_cast<uint32_t>(t / 600.0f) * 2654435761u ^ static_cast<uint32_t>(cell) * 40503u;
    v ^= v >> 13, v *= 0x5BD1E995u, v ^= v >> 15;
    const int roll = static_cast<int>(v % 100), harder = kind < 3 && pc.difficulty >= 5 ? 20 : 0;
    const int* c = chance[kind];
    return static_cast<BYTE>(roll < c[0] - harder ? 0 : roll < c[1] - harder ? 1 : roll < c[2] - harder ? 2 : 3);
}
static void SkJob(SkPc& pc) {
    BYTE* m = pc.mgr;
    --pc.jobs_due;
    const float seconds = Rd<float>(m, 0x6C08), hold = Rd<float>(m, 0x68D8);
    int whole = 0;
    if (!(hold > 0 && seconds < 4.0f && !m[0x6B45])) {
        const float sum = seconds + Rd<float>(m, 0x68C4);
        whole = static_cast<int>(floorf(sum));
        SkPutF(m, 0x68C4, sum - static_cast<float>(whole)), SkPutF(m, 0x68C8, Rd<float>(m, 0x68C8) + static_cast<float>(whole));
    }
    if (hold > 0) SkPutF(m, 0x68D8, hold - seconds > 0 ? hold - seconds : 0.0f);
    const float clock = Rd<float>(m, 0x68C8);
    const uint64_t cells = Rd<uint64_t>(m, 0x58);
    BYTE* rows = m + 0x8C0 + Rd<int>(m, 0x68C0) * 64 * 0x60;
    if (clock > Rd<float>(m, 0x68D0)) {
        ++pc.passes;
        for (int cell = 0; cell < 64; ++cell) {
            BYTE* r = rows + cell * 0x60;
            if (!(cells >> cell & 1) || !(Rd<float>(r, 4) <= clock && clock <= Rd<float>(r, 8))) continue;
            const int n = static_cast<int>(floorf((clock - Rd<float>(r, 4)) / 600.0f));
            if (n > 0 && n < 32) memmove(r + 0xC, r + 0xC + n, static_cast<size_t>(32 - n));
            SkPutF(r, 4, clock);
            if (!n) continue;
            r[0x58] &= 0xFE;
            if (cell != pc.cell || !m[0x6B3C]) continue;
            pc.dice = pc.dice * 1664525u + 1013904223u;
            if (pc.dice >> 16 & 3) r[0x58] |= 1;
        }
        for (int i = 0; i < 32; ++i) {
            const float t = clock + 600.0f * static_cast<float>(i);
            for (int cell = 0; cell < 64; ++cell) {
                BYTE* r = rows + cell * 0x60;
                if (!(cells >> cell & 1) || (Rd<float>(r, 4) <= t && t <= Rd<float>(r, 8))) continue;
                r[0xC + i] = SkDice(pc, t, cell, Rd<int>(r, 0)), SkPutF(r, 8, t), SkPutF(r, 4, clock), ++pc.rolled;
            }
        }
        SkPutF(m, 0x68CC, clock), SkPutF(m, 0x68D0, clock + 600.0f);
    }
    if (whole > 0) {
        for (int cell = 0; cell < 64; ++cell) {
            BYTE* r = rows + cell * 0x60;
            if (!(cells >> cell & 1)) continue;
            const uint32_t marks = (r[0x58] & 1u) | (pc.sunny[cell] ? 2u : 0u) | (pc.bt[cell] ? 4u : 0u);
            const int kind = Rd<int>(r, 0);
            SkPutI(r, 0x4C, pc.bt[cell]), memcpy(r + 0x58, &marks, 4);
            for (int i = 0; i < 32; ++i) {
                BYTE p = r[0xC + i];
                if (!i && (marks & 1) && p >= 2 && !(kind >= 3 && kind <= 5)) p = 1;
                if ((marks & 2) && p == 2) p = 1;
                if ((marks & 4) && p == 1) p = 2;
                r[0x2C + i] = p;
            }
        }
        m[0x6B45] = 0;
    }
    InterlockedDecrement(reinterpret_cast<volatile LONG*>(m + 0x71F0));
}
static void SkWeatherStep(void*, float seconds) {
    SkPc& pc = *g_sk;
    ++pc.weather_steps, memcpy(&pc.got_seconds, &seconds, 4);
    BYTE* m = Global(kWeatherMgr);
    if (!m) return;
    pc.saw_at_once += m[0x6B45] != 0, pc.saw_nan += Rd<float>(m, 0x7280) != Rd<float>(m, 0x7280);
    if (pc.jobs_due) SkJob(pc);
    const BYTE* gs = Global(kGameState);
    if (gs && (Rd<uint64_t>(gs, 0x160) & 0x821211D002223ull)) seconds = 0;
    if (m[0x6B3D]) m[0x6B3D] = 0, SkPutF(m, 0x68C8, Rd<float>(m, 0x68D0) + 4.0f);
    if (BYTE* gm = Global(kGameModule); gm && Rd<uint64_t>(gm, 0x58) > 0x10000) SkPutF(Rd<BYTE*>(gm, 0x58), 0x6C, pc.weather_speed);
    if (const BYTE* co = Global(kAreaCoordinator); !Rd<uint64_t>(m, 0x7250) && !pc.no_map && co && static_cast<uint32_t>(Rd<int>(co, 0x30) - 1) > 1u)
        Put(m, 0x7250, 1), Put(m, 0x58, pc.map_cells), SkPutI(m, 0x50, SkyCellCount(pc.map_cells));
    for (int cell = 0; cell < 64; ++cell) {
        const BYTE* r = m + 0x8C0 + (Rd<int>(m, 0x68C0) * 64 + cell) * 0x60;
        if (!(Rd<uint64_t>(m, 0x58) >> cell & 1) || Rd<float>(m, 0x68C8) > Rd<float>(r, 8)) continue;
        const float place = floorf((Rd<float>(m, 0x68C8) - Rd<float>(r, 4)) / Rd<float>(m, 0x68D4));
        pc.read_low += !(place >= 0.0f);
        const volatile BYTE piece = r[0x2C + (place >= 0.0f ? (place > 31.0f ? 31 : static_cast<int>(place)) : 0)];
        (void)piece;
    }
    InterlockedIncrement(reinterpret_cast<volatile LONG*>(m + 0x71F0));
    SkPutF(m, 0x6C08, seconds), ++pc.jobs_due;
}
static void SkMap(SkPc& pc, float ahead) {
    BYTE* m = pc.mgr;
    const float key = ahead + Rd<float>(m, 0x68C8);
    if (key == Rd<float>(m, 0x7280)) return;
    ++pc.map_builds, SkPutF(m, 0x7280, key);
    const BYTE* rows = m + 0x8C0 + Rd<int>(m, 0x68C0) * 64 * 0x60;
    for (int cell = 0; cell < 64; ++cell) {
        const int place = static_cast<int>(floorf((key - Rd<float>(rows + cell * 0x60, 4)) / 600.0f));
        pc.shown[cell] = rows[cell * 0x60 + 0x2C + (place < 0 ? 0 : place > 31 ? 31 : place)];
    }
}
static int g_sk_deaf_clock = 0, g_sk_deaf_weather = 0;
static uint32_t g_sk_deaf_ticks = 0;
static void SkDeafClock(BYTE*, uint32_t ticks) { ++g_sk_deaf_clock, g_sk_deaf_ticks = ticks; }
static void SkDeafWeather(void*, float) { ++g_sk_deaf_weather; }

static void SkFakes(Sky& s) {
    void (*const c)(BYTE*, uint32_t) = &SkClockStep;
    void (*const w)(void*, float) = &SkWeatherStep;
    memcpy(&s.clock.call_original, &c, 8), memcpy(&s.weather.call_original, &w, 8);
}
static void SkNewGame(SkPc& pc, float hour, int day, uint16_t area, float weather_clock, uint64_t cells) {
    if (!pc.mgr) pc.mgr = static_cast<BYTE*>(VirtualAlloc(nullptr, 0x8000, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
    memset(pc.module, 0, sizeof(pc.module)), memset(pc.state, 0, sizeof(pc.state)), memset(pc.coord, 0, sizeof(pc.coord)), memset(pc.clock, 0, sizeof(pc.clock)), memset(pc.mgr, 0, 0x8000);
    BYTE* c = pc.clock;
    SkPutF(c, 0x20, hour), SkPutI(c, 0x28, day), SkCut(c, 0x2C, hour), c[0x38] = 1, SkPutF(c, 0x44, 2800.0f), SkPutF(c, 0x60, 1.0f), SkPutF(c, 0x64, 1.0f), SkPutF(c, 0x68, 1.2f);
    SkPutF(c, 0x6C, 1.0f), SkPutF(c, 0x78, 1.0f), memcpy(c + 0x48, c + 0x20, 0x18), SkPutI(c, 0x80, 1), Put(c, 0x88, SkU(g_sk_listeners));
    Put(pc.module, 0x58, SkU(c));
    const uint16_t none = 0xFFFF;
    memcpy(pc.coord + 0x50, &area, 2), memcpy(pc.coord + 0x54, &none, 2), pc.coord[0xA8] = 1;
    BYTE* m = pc.mgr;
    int count = 0;
    for (uint64_t left = cells; left; left &= left - 1) ++count;
    Put(m, 0x58, cells), SkPutI(m, 0x50, count), SkPutI(m, 0x68C0, SkySetOf(area));
    const uint32_t story = static_cast<uint32_t>(day) * 3u + static_cast<uint32_t>(weather_clock) / 100u;
    for (int i = 0; i < 4 * 64; ++i) {
        BYTE* r = m + 0x8C0 + i * 0x60;
        const int set = i / 64, place = i % 64, sort = (place + set) % 3 == 2 && set == SkySetOf(area) ? 0 : (place + set) % 3;
        const float older = weather_clock > 1800.0f ? weather_clock - 1200.0f - 600.0f * static_cast<float>(set) : 0.0f;
        const float start = sort == 1 ? weather_clock + 60.0f * static_cast<float>(1 + place % 5) : sort == 2 ? older : -1.0f;
        SkPutI(r, 0, place ? static_cast<int>((static_cast<uint32_t>(place * 5 + 3 + set * 3) + story) % 14u) : 4), SkPutF(r, 4, start), SkPutF(r, 8, sort ? start + 18600.0f : -1.0f);
        for (int k = 0; sort && k < 32; ++k) r[0xC + k] = r[0x2C + k] = static_cast<BYTE>((static_cast<uint32_t>(place + k * 3 + set) + story) & 3u);
    }
    SkPutF(m, 0x68C4, 30.0f), SkPutF(m, 0x68C8, weather_clock), SkPutF(m, 0x68CC, -1000000.0f), SkPutF(m, 0x68D0, -1000000.0f), SkPutF(m, 0x68D4, 600.0f), Put(m, 0x7250, 1);
    pc.world = true, pc.job_waits = pc.no_mgr = pc.bad_mgr = pc.no_clock = pc.bad_clock = pc.nest = pc.no_map = false;
    pc.difficulty = 1, pc.cell = 5, pc.jobs_due = 0, pc.weather_speed = 1.0f, pc.dice = 12345;
    memset(pc.bt, 0, sizeof(pc.bt)), memset(pc.sunny, 0, sizeof(pc.sunny));
    pc.tolds = pc.clock_steps = pc.weather_steps = pc.passes = pc.rolled = pc.map_builds = pc.saw_at_once = pc.saw_nan = pc.read_low = 0;
    pc.map_cells = cells;
    memset(static_cast<void*>(&pc.sky), 0, sizeof(pc.sky)), pc.sky.on = true, SkFakes(pc.sky);
    pc.in = {};
}
static void SkLeave(SkPc& pc, uint16_t to, uint64_t cells) {
    memcpy(pc.coord + 0x54, &to, 2), SkPutI(pc.coord, 0x30, 1);
    BYTE* m = pc.mgr;
    Put(m, 0x7250, 0), SkPutI(m, 0x68C0, SkySetOf(to)), m[0x6B3B] = m[0x6B3C] = m[0x6B3D] = 0;
    pc.map_cells = cells;
}
static void SkArrive(SkPc& pc) {
    const uint16_t none = 0xFFFF;
    memcpy(pc.coord + 0x50, pc.coord + 0x54, 2), memcpy(pc.coord + 0x54, &none, 2), SkPutI(pc.coord, 0x30, 0);
}
static void SkTwinOf(SkPc& to, const SkPc& from) {
    if (!to.mgr) to.mgr = static_cast<BYTE*>(VirtualAlloc(nullptr, 0x8000, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
    memcpy(to.state, from.state, sizeof(to.state)), memcpy(to.coord, from.coord, sizeof(to.coord)), memcpy(to.clock, from.clock, sizeof(to.clock)), memcpy(to.mgr, from.mgr, 0x8000);
    memset(to.module, 0, sizeof(to.module)), Put(to.module, 0x58, SkU(to.clock));
    to.world = from.world, to.job_waits = from.job_waits, to.no_mgr = from.no_mgr, to.bad_mgr = to.bad_clock = to.nest = false, to.no_clock = from.no_clock, to.no_map = from.no_map;
    to.difficulty = from.difficulty, to.cell = from.cell, to.jobs_due = from.jobs_due, to.weather_speed = from.weather_speed, to.dice = from.dice;
    memcpy(to.bt, from.bt, sizeof(to.bt)), memcpy(to.sunny, from.sunny, sizeof(to.sunny));
    to.tolds = to.clock_steps = to.weather_steps = to.passes = to.rolled = to.read_low = 0;
    to.map_cells = from.map_cells;
}
static bool SkSameGame(const SkPc& a, const SkPc& b) { return !memcmp(a.clock, b.clock, sizeof(a.clock)) && !memcmp(a.mgr, b.mgr, kSkyMgrBytes); }
static void SkUse(SkPc& pc) {
    g_sk = &pc;
    Put(pc.module, 0x58, pc.no_clock ? 0 : pc.bad_clock ? 0x10 : SkU(pc.clock));
    Put(g_img, kGameModule, SkU(pc.module)), Put(g_img, kGameState, SkU(pc.state)), Put(g_img, kAreaCoordinator, SkU(pc.coord));
    Put(g_img, kWeatherMgr, pc.no_mgr ? 0 : pc.bad_mgr ? 0x10 : SkU(pc.mgr));
}
static uint32_t SkWord(const SkPc& pc) {
    const uint64_t bits = Rd<uint64_t>(pc.state, 0x160);
    uint32_t w = pc.coord[0xA8] ? Rd<uint16_t>(pc.coord, 0x50) : 0xFFFFu;
    if (pc.world) w |= kWordHere;
    if (bits & static_cast<uint64_t>(kLeaveBits)) w |= kWordScene;
    if (Rd<int>(pc.coord, 0x30)) w |= kWordMoving;
    if (pc.world && (bits & static_cast<uint64_t>(kStandBits))) w |= kWordStands;
    return w;
}
static uint32_t SkTicks(float dt) { return static_cast<uint32_t>(static_cast<double>(dt) / g_sk_spt + 0.5); }
static BYTE* SkClockOf(SkPc& pc) { return pc.no_clock ? nullptr : pc.bad_clock ? reinterpret_cast<BYTE*>(0x10) : pc.clock; }
static void SkTick(SkPc& pc) {
    SkUse(pc);
    SkyTickBegins(pc.sky);
    pc.in.world = pc.world, pc.in.qpc = Now(), pc.in.micro = ToMicro(pc.in.qpc), pc.in.mine = SkWord(pc);
    SkyStep(pc.sky, pc.in);
}
static void SkGame(SkPc& pc, float dt) {
    SkUse(pc);
    SkyClockStep(pc.sky, SkClockOf(pc), SkTicks(dt));
    SkyWeatherStep(pc.sky, nullptr, dt);
    if (!pc.job_waits && pc.jobs_due) SkJob(pc);
}
static void SkFrame(SkPc& pc, float dt) { SkTick(pc), SkGame(pc, dt); }
static void SkBare(SkPc& pc, float dt, uint32_t ticks) {
    SkUse(pc);
    SkClockStep(SkClockOf(pc), ticks);
    SkWeatherStep(nullptr, dt);
    if (!pc.job_waits && pc.jobs_due) SkJob(pc);
}
static void SkSide(LsSide& side, SkyTable* rows, Sky* with, bool playing) {
    if (!side.set.steps) LsMake(&side), side.set.streams = static_cast<Stream*>(VirtualAlloc(nullptr, sizeof(Stream) * kStreams, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
    SetTables(&side.tables, side.set), SetSkyTableAt(&side.tables, rows, with);
    OpenTables(&side.tables), ForgetTables(&side.tables, playing), ForgetCourier(&side.courier);
}
static int SkDeliver(LsSide& from, LsSide& to, int most = 1000) {
    SendTables(&from.tables, &from.courier);
    int n = 0;
    for (; from.courier.oldest != from.courier.next && n < most; ++from.courier.oldest, ++n)
        TakeParcel(&to.tables, from.courier.out[from.courier.oldest % kParcels].data, from.courier.out[from.courier.oldest % kParcels].bytes, 0);
    return n;
}
static void SkTime(float dt) { g_sk_t += static_cast<LONG64>(static_cast<double>(dt) * static_cast<double>(g_echo.freq)), SkNow(g_sk_t); }
static void SkRound(SkPc& h, SkPc& g, float dt, int most = 1000) {
    SkTime(dt);
    if (g.in.open) SkDeliver(h.side, g.side, most), g.in.his = SkWord(h), g.in.his_at = ToMicro(Now());
    SkFrame(h, dt), SkFrame(g, dt);
}
static void SkSession(SkPc& h, SkPc& g, float h_hour, float g_hour, uint16_t h_area, uint16_t g_area, int warm, uint64_t cells = ~0ull) {
    SkNewGame(h, h_hour, 3, h_area, 0, cells), SkNewGame(g, g_hour, 7, g_area, 5000, cells);
    g.difficulty = 7, g.bt[3] = 2, g.sunny[8] = true;
    h.in.tells = h.in.two = true, g.in.guest = g.in.two = g.in.open = true;
    SkSide(h.side, &h.sky.mine, &h.sky, false), SkSide(g.side, &g.sky.his, &g.sky, true);
    for (int i = 0; i < warm; ++i) SkRound(h, g, 1.0f / 60);
}
static float SkApart(const SkPc& h, const SkPc& g) {
    float d = Rd<float>(h.clock, 0x20) - Rd<float>(g.clock, 0x20);
    if (d > 12.0f) d -= 24.0f;
    if (d <= -12.0f) d += 24.0f;
    return d * 3600.0f;
}
static bool SkNatural(const SkPc& pc) {
    for (int i = 0; i < pc.tolds && i < 256; ++i)
        if ((pc.told[i].new_day - pc.told[i].old_day) * 24 + pc.told[i].new_hour - pc.told[i].old_hour != 1) return false;
    return true;
}
static bool SkRowsEq(const BYTE* a, const BYTE* b, uint64_t cells) {
    for (int cell = 0; cell < 64; ++cell) {
        const BYTE *x = a + cell * 0x60, *y = b + cell * 0x60;
        if ((cells >> cell & 1) && (memcmp(x, y, 0x2C) || ((x[0x58] ^ y[0x58]) & 1) || memcmp(x + 0x5C, y + 0x5C, 4))) return false;
    }
    return true;
}
static const BYTE* SkRows(const SkPc& pc) { return pc.mgr + 0x8C0 + Rd<int>(pc.mgr, 0x68C0) * 64 * 0x60; }
static bool SkRowsSame(const SkPc& h, const SkPc& g) {
    return Rd<uint64_t>(h.mgr, 0x58) == Rd<uint64_t>(g.mgr, 0x58) && Rd<int>(h.mgr, 0x68C0) == Rd<int>(g.mgr, 0x68C0) && SkRowsEq(SkRows(h), SkRows(g), Rd<uint64_t>(h.mgr, 0x58)) &&
           !memcmp(h.mgr + 0x68CC, g.mgr + 0x68CC, 8);
}
static bool SkOnlySky(const SkPc& a, const SkPc& b, int set, uint64_t cells) {
    const size_t first = 0x8C0 + static_cast<size_t>(set) * 64 * 0x60;
    for (size_t at = 0; at < kSkyMgrBytes; ++at) {
        if (a.mgr[at] == b.mgr[at] || (at >= 0x68C8 && at < 0x68D4) || (at >= 0x7280 && at < 0x7284) || at == 0x6B45) continue;
        if (at < first || at >= first + 64 * 0x60 || !(cells >> ((at - first) / 0x60) & 1)) return false;
        const size_t in = (at - first) % 0x60;
        if (in >= 0x2C && in < 0x5C && !(in == 0x58 && !((a.mgr[at] ^ b.mgr[at]) & 0xFE))) return false;
    }
    return true;
}
static char g_sk_lines[8][1100];
static int g_sk_line_count = 0;
static void SkHear(const char* fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    if (!strncmp(fmt, "sky", 3) && g_sk_line_count < 8) _vsnprintf_s(g_sk_lines[g_sk_line_count++], sizeof(g_sk_lines[0]), _TRUNCATE, fmt, ap);
    va_end(ap);
}
static bool SkLogged(const Sky& s, const char* part) {
    g_sk_line_count = 0, LogSkyOf(s, SkHear);
    for (int i = 0; i < g_sk_line_count; ++i)
        if (strstr(g_sk_lines[i], part)) return true;
    return false;
}

static void SkyRehearsal(BYTE* img) {
    const LONG64 ahead = g_time_ahead;
    void (*const log_was)(const char*, ...) = g_log_now;
    const uint32_t globals[] = {kGameModule, kGameState, kWeatherMgr, kAreaCoordinator};
    uint64_t kept[4];
    for (int i = 0; i < 4; ++i) kept[i] = Rd<uint64_t>(img, globals[i]), SetGlobal(globals[i], nullptr);
    static BYTE kept_sky[sizeof(Sky)];
    memcpy(kept_sky, &g_sky, sizeof(Sky));
    {
        LARGE_INTEGER q;
        QueryPerformanceCounter(&q);
        g_sk_t = q.QuadPart + ahead + 100 * g_echo.freq;
    }
    SkPc &h = g_sk_host, &g = g_sk_guest, &twin = g_sk_twin, &hb = g_sk_more[0];
    const float f60 = 1.0f / 60, slow = 0.5f;
    auto rounds = [&](int count, float dt = 1.0f / 60) {
        for (int i = 0; i < count; ++i) SkRound(h, g, dt);
    };
    auto host_changes_a_cell = [&](int cell) {
        BYTE* r = h.mgr + 0x8C0 + Rd<int>(h.mgr, 0x68C0) * 64 * 0x60 + cell * 0x60;
        r[0xC + 2] = static_cast<BYTE>((r[0xC + 2] + 1) & 3);
    };

    {
        SkNewGame(twin, 14.0f, 7, 300, 0, kSkCells);
        for (int i = 0; i < 4; ++i) SkBare(twin, slow, SkTicks(slow));
        const bool first = twin.passes == 1 && twin.rolled == 11 * 32 && Rd<float>(twin.mgr, 0x68CC) == 30.0f && Rd<float>(twin.mgr, 0x68D0) == 630.0f;
        SkPutF(twin.mgr, 0x68C8, 5.0f), SkPutF(twin.mgr, 0x68D0, 0.0f);
        const int rolled = twin.rolled;
        for (int i = 0; i < 4; ++i) SkBare(twin, slow, SkTicks(slow));
        const bool rolls = twin.rolled == rolled + 11 * 32;
        twin.bt[3] = 2, twin.sunny[8] = true;
        for (int i = 0; i < 4; ++i) SkBare(twin, slow, SkTicks(slow));
        const bool marks = Rd<int>(twin.mgr, 0x8C0 + 3 * 0x60 + 0x4C) == 2 && (twin.mgr[0x8C0 + 3 * 0x60 + 0x58] & 4) && (twin.mgr[0x8C0 + 8 * 0x60 + 0x58] & 2);
        SkSetTime(twin, 20.0f);
        SkBare(twin, slow, SkTicks(slow));
        const bool hears = twin.tolds == 1 && twin.told[0].old_day == 7 && twin.told[0].old_hour == 14 && twin.told[0].new_hour == 20;
        Put(twin.state, 0x160, static_cast<uint64_t>(kStandBits) | 1), SkPutF(twin.clock, 0x20, 22.5f);
        SkBare(twin, slow, SkTicks(slow));
        const bool stands = twin.tolds == 1 && twin.clock[0x7C] == 1 && Rd<float>(twin.clock, 0x20) == 22.5f && static_cast<int>(Rd<float>(twin.clock, 0x48)) == 20;
        const float clock = Rd<float>(twin.mgr, 0x68C8);
        for (int i = 0; i < 4; ++i) SkBare(twin, slow, SkTicks(slow));
        Check(first && rolls && marks && hears && stands && Rd<float>(twin.mgr, 0x68C8) == clock && twin.jobs_due == 0,
              "sky test: the pretend game is as unkind as the real one (rows rolled again under a foreign weather clock, marks written every second, listeners told of a jump, nothing in a pause)");
    }

    {
        const uint64_t there = 0x000000000F0F0F0Full;
        SkNewGame(twin, 14.0f, 7, 300, 0, kSkCells), SkNewGame(hb, 14.0f, 3, 300, 5000, kSkCells);
        bool stale = true;
        for (int set = 0; set < 4; ++set) {
            const BYTE *mine = hb.mgr + 0x8C0 + set * 64 * 0x60, *other = twin.mgr + 0x8C0 + set * 64 * 0x60;
            int made = 0, above = 0, older = 0;
            for (int cell = 0; cell < 64; ++cell) {
                const float start = Rd<float>(mine, cell * 0x60 + 4), until = Rd<float>(mine, cell * 0x60 + 8);
                made += start == -1.0f && until == -1.0f, above += start > 5000.0f, older += start >= 0.0f && start < 5000.0f && until > 5000.0f;
            }
            stale = stale && made > 5 && above > 5 && (set ? older > 5 : older == 0) && memcmp(mine, other, 64 * 0x60) && (!set || memcmp(mine, hb.mgr + 0x8C0, 64 * 0x60));
        }
        for (int i = 0; i < 4; ++i) SkBare(twin, slow, SkTicks(slow)), SkBare(hb, slow, SkTicks(slow));
        const int low = hb.read_low;
        for (int i = 0; i < 4; ++i) SkBare(hb, slow, SkTicks(slow));
        const bool no_cut = hb.passes == 1 && hb.read_low == low;
        static BYTE rows_were[4 * 64 * 0x60];
        memcpy(rows_were, twin.mgr + 0x8C0, sizeof(rows_were));
        const float last = Rd<float>(twin.mgr, 0x68CC), next = Rd<float>(twin.mgr, 0x68D0);
        twin.mgr[0x6B3C] = twin.mgr[0x6B3D] = 1;
        SkLeave(twin, 100, there);
        const bool begins = Rd<int>(twin.coord, 0x30) == 1 && Rd<uint16_t>(twin.coord, 0x54) == 100 && Rd<uint16_t>(twin.coord, 0x50) == 300 && !Rd<uint64_t>(twin.mgr, 0x7250) && Rd<int>(twin.mgr, 0x68C0) == 1 &&
                            Rd<uint64_t>(twin.mgr, 0x58) == kSkCells && !memcmp(rows_were, twin.mgr + 0x8C0, sizeof(rows_were)) && Rd<float>(twin.mgr, 0x68CC) == last && Rd<float>(twin.mgr, 0x68D0) == next &&
                            !twin.mgr[0x6B3C] && !twin.mgr[0x6B3D];
        SkBare(twin, f60, SkTicks(f60));
        SkPutI(twin.coord, 0x30, 2);
        SkBare(twin, f60, SkTicks(f60));
        const bool no_map = !Rd<uint64_t>(twin.mgr, 0x7250) && Rd<uint64_t>(twin.mgr, 0x58) == kSkCells;
        SkPutI(twin.coord, 0x30, 3);
        SkBare(twin, f60, SkTicks(f60));
        const bool map_at_3 = Rd<uint64_t>(twin.mgr, 0x7250) && Rd<uint64_t>(twin.mgr, 0x58) == there && Rd<int>(twin.mgr, 0x50) == 16;
        const bool as_was = Rd<float>(twin.mgr, 0x68CC) == last && Rd<float>(twin.mgr, 0x68D0) == next && twin.passes == 1 && SkRowsEq(rows_were + 64 * 0x60, twin.mgr + 0x8C0 + 64 * 0x60, ~0ull);
        SkLeave(hb, 200, there);
        SkBare(hb, f60, SkTicks(f60));
        SkArrive(hb);
        const bool arrives = !Rd<int>(hb.coord, 0x30) && Rd<uint16_t>(hb.coord, 0x50) == 200 && !Rd<uint64_t>(hb.mgr, 0x7250) && Rd<uint64_t>(hb.mgr, 0x58) == kSkCells && Rd<int>(hb.mgr, 0x68C0) == 2;
        SkBare(hb, f60, SkTicks(f60));
        const bool by_step = Rd<uint64_t>(hb.mgr, 0x7250) && Rd<uint64_t>(hb.mgr, 0x58) == there && Rd<int>(hb.mgr, 0x50) == 16 && hb.read_low > low;
        Check(stale && no_cut && begins && no_map && map_at_3 && as_was && arrives && by_step,
              "sky test: the pretend region change does what the real one does: while it runs the map of cells is forgotten and the set is the new area's, no row and no pass time is touched, and the old cell mask stays "
              "until the weather step loads the new map (not in the coordinator's states 1 and 2, but in any other); each set has stale rows of its own, other ones on each PC, and a start above the clock is read at place 0");
    }

    {
        SkNewGame(h, 14.0f, 7, 300, 0, kSkCells);
        memset(static_cast<void*>(&g_sky), 0, sizeof(Sky)), g_sky.on = true, SkFakes(g_sky);
        const SkyIn nobody = {};
        const uint32_t seconds_bits[] = {0x3C888889u, 0x7FC12345u, 0x80000000u, 0x00000001u};
        bool through = true;
        for (int i = 0; i < 4; ++i) {
            SkUse(h);
            float seconds;
            memcpy(&seconds, &seconds_bits[i], 4);
            SkyTickBegins(g_sky), SkyStep(g_sky, nobody);
            SkyClockHook(h.clock, 166667u + static_cast<uint32_t>(i)), SkyWeatherHook(nullptr, seconds);
            through = through && h.got_ticks == 166667u + static_cast<uint32_t>(i) && h.got_seconds == seconds_bits[i] && h.clock_steps == i + 1 && h.weather_steps == i + 1;
            if (h.jobs_due) SkJob(h);
        }
        Check(through, "sky: with nobody to follow both hooks hand on exactly what they were given: the tick count, and the seconds bit for bit");
        const SkyCount& n = g_sky.n;
        Check(n.ticks == 4 && n.clock_steps == 4 && n.weather_steps == 4 && n.clock_on_tick == 4 && !n.clock_elsewhere && !n.clock_no_tick && n.weather_on_tick == 4 && !n.weather_elsewhere && !n.weather_in_tick &&
                  !n.weather_in_clock && n.job_done == 4 && !n.job_running,
              "sky: ticks, clock steps and weather steps are counted, and on which thread each ran");
        SkyClockHook(h.clock, 777u);
        Check(h.got_ticks == 777u && n.clock_no_tick == 1 && n.clock_steps == 5, "sky: a clock step without a tick before it is counted and handed on as it is");
        HANDLE other = CreateThread(nullptr, 0, [](void* p) -> DWORD { return SkyClockHook(static_cast<SkPc*>(p)->clock, 5u), SkyWeatherHook(nullptr, 0.25f), DWORD{0}; }, &h, 0, nullptr);
        WaitForSingleObject(other, INFINITE), CloseHandle(other);
        if (h.jobs_due) SkJob(h);
        int threads = 0;
        for (const volatile LONG& id : g_sky.thread) threads += id != 0;
        Check(n.clock_elsewhere == 1 && n.weather_elsewhere == 1 && threads == 2 && h.got_ticks == 5u && g_sky.unsafe == 1,
              "sky: steps on another thread than the tick's are counted as that, and the weather step's threads are told apart");
    }

    {
        SkNewGame(h, 22.9f, 7, 300, 0, kSkCells);
        h.in.tells = true;
        SkSide(h.side, &h.sky.mine, &h.sky, false), SkSide(g.side, &h.sky.his, &h.sky, true);
        SkTwinOf(twin, h);
        for (int i = 0; i < 1000; ++i) SkTime(slow), SkDeliver(h.side, g.side), SkFrame(h, slow), SkBare(twin, slow, SkTicks(slow));
        const bool told = h.sky.his.now.used && h.sky.his.now.has == 1 && h.sky.his.cell[0].used && h.sky.proven;
        Check(SkSameGame(h, twin) && told && h.clock_steps == 1000 && twin.passes >= 1 && Rd<int>(h.clock, 0x28) == 8,
              "sky: in the one-PC test the sky is told and nothing is changed: after 1,000 steps the clock and the whole weather manager are byte for byte what they are without the mod");
        auto another_sky = [&] {
            h.sky.his.now.hour = 3.0f, h.sky.his.now.at = Now(), h.sky.his.now.weather += 2.0f;
            for (SkyRow& r : h.sky.his.cell) r.kind = static_cast<BYTE>((r.kind + 1) % 14), r.piece[1] ^= 1;
        };
        h.in = {}, h.in.guest = h.in.two = true;
        SkTwinOf(twin, h);
        for (int i = 0; i < 1000; ++i) SkTime(slow), another_sky(), SkFrame(h, slow), SkBare(twin, slow, SkTicks(slow));
        Check(SkSameGame(h, twin) && h.sky.n.why[kSkyNoLine] == 1000 && h.sky.proven, "sky: with no line to the host not one byte of the clock or of the weather manager is changed in 1,000 steps");
        h.in = {}, h.in.tells = h.in.two = h.in.open = true;
        SkTwinOf(twin, h);
        for (int i = 0; i < 1000; ++i) SkTime(slow), another_sky(), h.in.his = SkWord(h), h.in.his_at = ToMicro(Now()), SkFrame(h, slow), SkBare(twin, slow, SkTicks(slow));
        Check(SkSameGame(h, twin) && h.sky.n.told_now > 50, "sky: the host tells its sky and changes nothing in its own game, whatever sky is in its tables");
        h.in = {};
        SkTwinOf(twin, h);
        for (int i = 0; i < 200; ++i) SkTime(slow), another_sky(), SkFrame(h, slow), SkBare(twin, slow, SkTicks(slow));
        Check(SkSameGame(h, twin) && h.clock_steps == 3200, "sky: a PC that plays alone is not changed either");
    }

    {
        SkNewGame(h, 14.0f, 7, 300, 0, kSkCells);
        h.in.tells = true;
        SkSide(h.side, &h.sky.mine, &h.sky, false);
        auto frames = [&](int count) {
            for (int i = 0; i < count; ++i) SkTime(f60), SkFrame(h, f60);
        };
        frames(30);
        const SkyTable& mine = h.sky.mine;
        const BYTE* m = h.mgr;
        bool rows = true;
        for (int c = 0; c < 64; ++c) {
            const SkyRow& r = mine.cell[c];
            const BYTE* x = m + 0x8C0 + c * 0x60;
            if (!(kSkCells >> c & 1)) rows = rows && !r.used;
            else rows = rows && r.used && r.what == 1 && r.kind == Rd<int>(x, 0) && r.start == Rd<float>(x, 4) && r.until == Rd<float>(x, 8) && !memcmp(r.piece, x + 0xC, 32) && r.dry == (x[0x58] & 1) &&
                        r.chance == Rd<float>(x, 0x5C) && r.pass == Rd<float>(m, 0x68CC) && r.set == mine.now.set;
        }
        const SkyNow& now = mine.now;
        Check(rows && now.used && now.what == 2 && fabsf(now.hour - Rd<float>(h.clock, 0x20)) < 0.01f && now.day == 7 && now.runs == 1 && fabsf(now.speed - 86400.0f / 2800.0f) < 0.01f && now.has == 1 && now.set == 0 &&
                  now.area == 300 && now.cells == kSkCells && now.weather == Rd<float>(m, 0x68C8) && now.last == 30.0f && now.next == 630.0f,
              "sky: the host tells one small entry (hour, day, does it run, speed, weather clock, last and next pass, set, cells, area) and one row for each cell of its mask");
        const Table& t15 = h.side.tables.table[15];
        Check(kTables == 64 && h.side.tables.tables == 16 && t15.slots == 65 && t15.stride == 72 && WordsOf(t15) == 15 && t15.fields == 2 && t15.field[0].at == 8 && t15.field[0].bytes == 8 && t15.field[0].time &&
                  t15.field[1].at == 16 && t15.field[1].bytes == 52 && !t15.field[1].time && t15.first == reinterpret_cast<const BYTE*>(&h.sky.mine) && offsetof(SkyTable, now) == 64 * 72,
              "sky: the sky is the 16th table of 16: 64 rows and one small entry, each 60 bytes as it is sent");
        const LONG told0 = h.sky.n.told_now, rows0 = h.sky.n.told_rows;
        frames(1200);
        const LONG every = h.sky.n.told_now - told0;
        const bool steady = every >= 3 && every <= 5 && h.sky.n.told_rows == rows0;
        SkSleep(h);
        frames(30);
        Check(steady && h.sky.n.told_now > told0 + every && fabsf(now.hour - Rd<float>(h.clock, 0x20)) < 0.01f && now.hour > 17.9f && now.last == Rd<float>(m, 0x68CC) && now.last > 600.0f && h.sky.n.told_rows == rows0 + 11,
              "sky: the small entry is told again every 5 s, and at once after a jump of the host's time of day or of its weather; the rows only when they change");
        auto runs_with = [&](void (*change)(SkPc&)) { return change(h), frames(40), mine.now.runs; };
        const BYTE paused = runs_with([](SkPc& pc) { Put(pc.state, 0x160, static_cast<uint64_t>(kStandBits)); }), again = runs_with([](SkPc& pc) { Put(pc.state, 0x160, 0); });
        const BYTE script = runs_with([](SkPc& pc) { pc.clock[0x39] = 1; }), again2 = runs_with([](SkPc& pc) { pc.clock[0x39] = 0; });
        const BYTE timed = runs_with([](SkPc& pc) { SkPutF(pc.clock, 0x3C, 500.0f), SkPutF(pc.clock, 0x40, 1.0f); }), again3 = runs_with([](SkPc& pc) { SkPutF(pc.clock, 0x3C, 0.0f); });
        const BYTE off = runs_with([](SkPc& pc) { pc.clock[0x38] = 0; }), again4 = runs_with([](SkPc& pc) { pc.clock[0x38] = 1; });
        const BYTE off2 = runs_with([](SkPc& pc) { pc.clock[0x7D] = 1; }), again5 = runs_with([](SkPc& pc) { pc.clock[0x7D] = 0; });
        const BYTE still = runs_with([](SkPc& pc) { SkPutF(pc.clock, 0x60, 0.0f); }), again6 = runs_with([](SkPc& pc) { SkPutF(pc.clock, 0x60, 1.0f); });
        Check(!paused && again == 1 && !script && again2 == 1 && !timed && again3 == 1 && !off && again4 == 1 && !off2 && again5 == 1 && !still && again6 == 1,
              "sky: the host says that its clock does not run while it is paused, held by a script, in a timed change, switched off or without speed");
        const LONG unsettled = h.sky.n.quiet[kQuietUnsettled];
        SkLoadWeather(h);
        SkTime(f60), SkTick(h);
        const bool quiet = h.sky.n.quiet[kQuietUnsettled] == unsettled + 1;
        SkGame(h, f60), frames(30);
        Check(quiet && now.has == 1 && now.last == Rd<float>(m, 0x68CC) && mine.cell[0].pass == now.last && mine.cell[0].start == now.last, "sky: between a load and the pass that follows it the host tells no weather; after it, the rows of that pass");
        const LONG busy = h.sky.n.quiet[kQuietJob], rows_told = h.sky.n.told_rows;
        const float pass_told = now.last;
        h.mgr[0x6B3D] = 1, h.job_waits = true;
        frames(3);
        const bool not_told = h.sky.n.quiet[kQuietJob] == busy + 2 && h.sky.n.told_rows == rows_told && now.has == 0 && mine.cell[0].pass == pass_told && Rd<float>(m, 0x68CC) > pass_told;
        h.job_waits = false;
        if (h.jobs_due) SkJob(h);
        frames(2);
        Check(not_told && now.has == 1 && now.last == Rd<float>(m, 0x68CC) && now.last > pass_told && mine.cell[0].pass == now.last && h.sky.n.told_rows == rows_told + 11,
              "sky: while the forecast job of the step before is still running the host tells no weather, and it is counted; when it is done, the rows of its pass");
        const LONG out = h.sky.n.tell_out, told_before = h.sky.n.told_now;
        h.world = false;
        frames(400);
        const bool silent = h.sky.n.tell_out == out + 400 && h.sky.n.told_now == told_before;
        h.world = true;
        frames(2);
        Check(silent && h.sky.n.told_now == told_before + 1, "sky: a host that is not in the world tells nothing, and it is counted; back in it, it tells again at once");
        const LONG senseless = h.sky.n.quiet[kQuietOdd], waited = h.sky.n.quiet[kQuietUnsettled];
        const float pass_now = Rd<float>(m, 0x68CC);
        SkPutF(h.mgr, 0x8C0 + 5 * 0x60 + 4, pass_now + 1.0f);
        frames(3);
        const bool kept_back = now.has == 0 && h.sky.n.quiet[kQuietOdd] == senseless + 3 && h.sky.n.quiet[kQuietUnsettled] == waited;
        SkPutF(h.mgr, 0x8C0 + 5 * 0x60 + 4, pass_now);
        frames(2);
        Check(kept_back && now.has == 1 && now.last == pass_now, "sky: with a row whose start is above its last pass the host tells no weather, and that is counted as rows that make no sense, not as the wait between a load and its pass");
    }

    {
        SkNewGame(h, 14.0f, 7, 300, 0, kSkCells), SkNewGame(g, 9.0f, 50, 300, 5000, kSkCells);
        h.in.tells = true;
        SkSide(h.side, &h.sky.mine, &h.sky, false), SkSide(g.side, &g.sky.his, &g.sky, true);
        for (int i = 0; i < 40; ++i) SkTime(f60), SkDeliver(h.side, g.side), SkFrame(h, f60);
        SkDeliver(h.side, g.side);
        const SkyTable &sent = h.sky.mine, &got = g.sky.his;
        Check(got.now.used && got.now.has == 1 && got.cell[5].used && !got.cell[4].used && !memcmp(&got.cell[5].what, &sent.cell[5].what, 52) && !memcmp(&got.now.what, &sent.now.what, 52) &&
                  _abs64(got.now.at - sent.now.at) < g_echo.freq / 1000,
              "sky: what the host tells arrives on the other PC as it is: the small entry and a row for each cell of the mask");
        const struct { void (*spoil)(SkyRow&, SkyNow&); int why; } odd[] = {
            {[](SkyRow&, SkyNow& n) { n.hour = 24.0f; }, kOddHour},
            {[](SkyRow&, SkyNow& n) { n.hour = -1.0f; }, kOddHour},
            {[](SkyRow&, SkyNow& n) { n.hour = SkNan(); }, kOddHour},
            {[](SkyRow&, SkyNow& n) { n.day = -5; }, kOddDay},
            {[](SkyRow&, SkyNow& n) { n.day = 1000000; }, kOddDay},
            {[](SkyRow&, SkyNow& n) { n.speed = 1e9f; }, kOddSpeed},
            {[](SkyRow&, SkyNow& n) { n.speed = -1.0f; }, kOddSpeed},
            {[](SkyRow&, SkyNow& n) { n.speed = SkNan(); }, kOddSpeed},
            {[](SkyRow&, SkyNow& n) { n.runs = 2; }, kOddRuns},
            {[](SkyRow&, SkyNow& n) { n.has = 2; }, kOddHas},
            {[](SkyRow&, SkyNow& n) { n.has = 0; }, kOddHas},
            {[](SkyRow&, SkyNow& n) { n.weather = SkNan(); }, kOddWeather},
            {[](SkyRow&, SkyNow& n) { n.weather = 2e7f; }, kOddWeather},
            {[](SkyRow&, SkyNow& n) { n.last = n.weather + 1.0f; }, kOddLast},
            {[](SkyRow&, SkyNow& n) { n.last = -5.0f; }, kOddLast},
            {[](SkyRow&, SkyNow& n) { n.last = SkNan(); }, kOddLast},
            {[](SkyRow&, SkyNow& n) { n.next = n.last - 1.0f; }, kOddNext},
            {[](SkyRow&, SkyNow& n) { n.next = n.weather + 700.0f; }, kOddNext},
            {[](SkyRow&, SkyNow& n) { n.next = 1e30f; }, kOddNext},
            {[](SkyRow&, SkyNow& n) { n.set = 3; }, kOddSet},
            {[](SkyRow&, SkyNow& n) { n.set = 1; }, kOddSet},
            {[](SkyRow&, SkyNow& n) { n.cells &= ~1ull; }, kOddCells},
            {[](SkyRow&, SkyNow& n) { n.zero = 1; }, kOddZero},
            {[](SkyRow&, SkyNow& n) { n.rest[11] = 1; }, kOddZero},
            {[](SkyRow&, SkyNow& n) { n.what = 1; }, kOddPlace},
            {[](SkyRow& r, SkyNow&) { r.kind = 14; }, kOddKind},
            {[](SkyRow& r, SkyNow&) { r.kind = 200; }, kOddKind},
            {[](SkyRow& r, SkyNow&) { r.piece[7] = 4; }, kOddPiece},
            {[](SkyRow& r, SkyNow&) { r.dry = 2; }, kOddDry},
            {[](SkyRow& r, SkyNow&) { r.chance = 1.5f; }, kOddChance},
            {[](SkyRow& r, SkyNow&) { r.chance = SkNan(); }, kOddChance},
            {[](SkyRow& r, SkyNow&) { r.pass = SkNan(); }, kOddPass},
            {[](SkyRow& r, SkyNow&) { r.pass = r.start = -5.0f; }, kOddPass},
            {[](SkyRow& r, SkyNow&) { r.start = r.pass + 1.0f; }, kOddStart},
            {[](SkyRow& r, SkyNow&) { r.start = -2.0f; }, kOddStart},
            {[](SkyRow& r, SkyNow&) { r.start = -1e30f; }, kOddStart},
            {[](SkyRow& r, SkyNow&) { r.start = SkNan(); }, kOddStart},
            {[](SkyRow&, SkyNow& n) { n.weather += 2000.0f; }, kOddLastOld},
            {[](SkyRow& r, SkyNow&) { r.until = 1e30f; }, kOddUntil},
            {[](SkyRow& r, SkyNow&) { r.until = SkNan(); }, kOddUntil},
            {[](SkyRow& r, SkyNow&) { r.until = r.start - 2.0f; }, kOddUntil},
            {[](SkyRow& r, SkyNow&) { r.set = 3; }, kOddSet},
            {[](SkyRow& r, SkyNow&) { r.what = 2; }, kOddPlace}};
        int refused = 0;
        for (const auto& o : odd) {
            const SkyRow row = sent.cell[5];
            const SkyNow now = sent.now;
            const int before = g.side.tables.refused, in15 = g.side.tables.odd_in[15];
            const LONG counted = g.sky.n.odd[o.why];
            o.spoil(h.sky.mine.cell[5], h.sky.mine.now);
            const bool in_small = memcmp(&now.what, &sent.now.what, 52) != 0;
            SkDeliver(h.side, g.side);
            const bool out = g.side.tables.refused == before + 1 && g.side.tables.odd_in[15] == in15 + 1 && g.sky.n.odd[o.why] == counted + 1 && !(in_small ? got.now.used : got.cell[5].used);
            h.sky.mine.cell[5] = row, h.sky.mine.now = now;
            SkDeliver(h.side, g.side);
            if (out && got.now.used && got.cell[5].used) ++refused;
            else printf("      (nonsense number %d was not refused as it should be)\n", static_cast<int>(&o - odd));
        }
        Check(refused == static_cast<int>(ARRAYSIZE(odd)), "sky: nonsense from the other PC is refused entry by entry and counted by its reason (hour 24, day -5, speed 1e9, kind 14 and 200, a piece 4, until 1e30, set 3, cells without cell 0, ...)");
    }

    {
        bool close_by = true, forward = true, natural = true, only_ticks = true;
        for (int way = 0; way < 2; ++way) {
            SkSession(h, g, 14.0f, 14.0f + (way ? 100.0f : -100.0f) / 3600.0f, 300, 300, 0);
            SkTwinOf(twin, g);
            float before = Rd<float>(g.clock, 0x20);
            for (int i = 0; i < 1800; ++i) {
                SkRound(h, g, f60);
                SkUse(twin), SkClockStep(twin.clock, g.got_ticks);
                forward = forward && Rd<float>(g.clock, 0x20) >= before, before = Rd<float>(g.clock, 0x20);
            }
            close_by = close_by && fabsf(SkApart(h, g)) < 2.0f && g.sky.n.sets == 0 && g.sky.n.steered > 1700;
            only_ticks = only_ticks && !memcmp(g.clock, twin.clock, sizeof(g.clock));
            natural = natural && SkNatural(g) && g.tolds == (way ? 0 : 1) && g.sky.n.told_by_set == 0;
        }
        Check(close_by && forward, "sky: a guest up to 120 game seconds behind or ahead reaches the host's time of day within 30 s, and its clock never runs backwards");
        Check(only_ticks && natural, "sky: steering writes nothing: the clock is byte for byte what the game makes of the tick counts it was handed, and the mission scripts hear of natural hours only");
        SkSession(h, g, 14.0f, 14.0f - 119.0f / 3600.0f, 300, 300, 0);
        rounds(4);
        const bool steers = g.sky.n.sets == 0 && g.sky.n.steered >= 2;
        SkSession(h, g, 14.0f, 14.0f - 121.0f / 3600.0f, 300, 300, 0);
        rounds(4);
        Check(steers && g.sky.n.sets == 1 && fabsf(SkApart(h, g)) < 3.0f && g.tolds == 0 && g.sky.n.steered >= 1,
              "sky: 119 game seconds apart is steered, 121 is set once: the hour together with what the game last saw of it, so that nobody is told of a jump");
        SkSession(h, g, 14.0f, 14.0f - 100.0f / 3600.0f, 300, 300, 4);
        const LONG steered = g.sky.n.steered;
        SkTick(g), SkUse(g), SkyClockStep(g.sky, g.clock, 0xF0000000u);
        Check(g.got_ticks == 0xF0000000u && g.sky.n.too_many_ticks == 1 && g.sky.factor_now > 1.0f && g.sky.n.steered == steered && steered >= 2,
              "sky: a tick count that would overflow when it is multiplied is handed on as it is, and counted");
    }

    {
        SkSession(h, g, 23.0f + 50.0f / 60, 10.0f / 60, 300, 300, 0);
        rounds(4);
        const bool back = g.sky.n.sets == 1 && Rd<int>(g.clock, 0x28) == 6 && Rd<float>(g.clock, 0x20) > 23.8f && g.tolds == 0;
        rounds(1500);
        const bool once = Rd<int>(g.clock, 0x28) == 7 && Rd<float>(g.clock, 0x20) < 0.2f && g.tolds == 1 && SkNatural(g) && g.sky.n.sets == 1 && Rd<int>(h.clock, 0x28) == 4;
        SkSession(h, g, 10.0f / 60, 23.0f + 50.0f / 60, 300, 300, 0);
        rounds(4);
        Check(back && once && g.sky.n.sets == 1 && Rd<int>(g.clock, 0x28) == 8 && Rd<float>(g.clock, 0x20) < 0.2f && g.tolds == 0,
              "sky: a set over midnight goes the short way and keeps the guest's own count of days (one lower backwards, one higher forwards): no midnight twice, none skipped, nobody told of a jump");
        SkSession(h, g, 23.0f + 59.0f / 60 + 10.0f / 3600, 50.0f / 3600, 300, 300, 0);
        bool forward = true;
        float before = Rd<float>(g.clock, 0x20);
        for (int i = 0; i < 1200; ++i) SkRound(h, g, f60), forward = forward && Rd<float>(g.clock, 0x20) >= before, before = Rd<float>(g.clock, 0x20);
        const bool waits = forward && g.sky.n.sets == 0 && Rd<int>(g.clock, 0x28) == 7 && fabsf(SkApart(h, g)) < 3.0f && Rd<int>(h.clock, 0x28) == 4 && g.tolds == 0;
        SkSession(h, g, 50.0f / 3600, 23.0f + 59.0f / 60 + 10.0f / 3600, 300, 300, 0);
        rounds(1200);
        Check(waits && g.sky.n.sets == 0 && Rd<int>(g.clock, 0x28) == 8 && fabsf(SkApart(h, g)) < 3.0f && g.tolds == 1 && SkNatural(g),
              "sky: 100 game seconds apart across midnight is steered: the guest waits, or hurries through midnight, and counts that day once");
    }

    {
        SkSession(h, g, 14.0f, 14.0f, 300, 300, 10);
        Put(g.state, 0x160, 1ull << 7);
        rounds(5);
        SkSleep(g);
        rounds(60);
        const bool left = g.sky.n.sets == 0 && Rd<float>(g.clock, 0x20) > 18.0f && g.sky.n.why[kSkyMeScene] >= 60 && g.tolds == 1 && g.told[0].old_hour == 14 && g.told[0].new_hour == 18;
        Put(g.state, 0x160, 0);
        rounds(5);
        const bool set_back = g.sky.n.sets == 1 && fabsf(SkApart(h, g)) < 3.0f && Rd<int>(g.clock, 0x28) == 7;
        rounds(200);
        Check(left && set_back && g.tolds == 1 && g.sky.n.told_by_set == 0 && g.sky.n.told == 1 && g.sky.n.told_jumps == 1,
              "sky: in a scene of the guest's own nothing is touched, also when its game jumps to 18:00; after it the guest is set back to the host's hour and the mission scripts are not told that 20 hours passed");
        SkSession(h, g, 2.0f, 14.0f, 300, 300, 0);
        rounds(4);
        Check(g.sky.n.sets == 1 && g.tolds == 0 && fabsf(SkApart(h, g)) < 3.0f && Rd<int>(h.clock, 0x28) == 3 && Rd<int>(g.clock, 0x28) >= 7 && Rd<int>(g.clock, 0x28) <= 8,
              "sky: 12 hours off at a join: one set, nobody told; the hour only, never the host's day");
    }

    {
        SkSession(h, g, 14.0f, 14.0f, 300, 300, 30);
        SkTwinOf(hb, h);
        auto both = [&](int count) {
            for (int i = 0; i < count; ++i) SkRound(h, g, f60), SkBare(hb, f60, SkTicks(f60));
        };
        auto alone_while = [&](int why) {
            both(40);
            SkTwinOf(twin, g);
            const LONG counted = g.sky.n.why[why], sets = g.sky.n.sets;
            for (int i = 0; i < 120; ++i) SkRound(h, g, f60), SkBare(hb, f60, SkTicks(f60)), SkBare(twin, f60, SkTicks(f60));
            return !memcmp(g.clock, twin.clock, sizeof(g.clock)) && g.sky.n.why[why] == counted + 120 && g.sky.n.sets == sets;
        };
        Put(h.state, 0x160, static_cast<uint64_t>(kStandBits)), Put(hb.state, 0x160, static_cast<uint64_t>(kStandBits));
        both(40);
        const LONG hour_then = Rd<LONG>(g.clock, 0x20), rested = g.sky.n.why[kSkyHostStands];
        both(240);
        const bool paused = Rd<LONG>(g.clock, 0x20) == hour_then && g.sky.n.why[kSkyHostStands] == rested + 240;
        Put(h.state, 0x160, 0), Put(hb.state, 0x160, 0);
        const LONG sets = g.sky.n.sets;
        both(10);
        Check(paused && g.sky.n.sets == sets && fabsf(SkApart(h, g)) < 40.0f,
              "sky: while the host's game is paused the guest's clock stands still with it; afterwards it goes on from there, with no jump");
        h.clock[0x39] = hb.clock[0x39] = 1;
        const bool held = alone_while(kSkyHostHeld);
        h.clock[0x39] = hb.clock[0x39] = 0, SkPutF(h.clock, 0x60, 0.0f), SkPutF(hb.clock, 0x60, 0.0f);
        const bool still = alone_while(kSkyHostHeld);
        SkPutF(h.clock, 0x60, 1.0f), SkPutF(hb.clock, 0x60, 1.0f), Put(h.state, 0x160, 1ull << 7), Put(hb.state, 0x160, 1ull << 7);
        const bool scene = alone_while(kSkyHostScene);
        Put(h.state, 0x160, 0), Put(hb.state, 0x160, 0), h.world = hb.world = false;
        const bool loading = alone_while(kSkyHostOut);
        h.world = hb.world = true, SkLeave(h, 100, ~0ull), SkLeave(hb, 100, ~0ull);
        const bool moving = alone_while(kSkyHostMoves);
        SkArrive(h), SkArrive(hb);
        both(40);
        Check(held && still && scene && loading && moving && fabsf(SkApart(h, g)) < 3.0f,
              "sky: the guest's clock is left alone while the host's clock is held or has no speed and while the host is in a cutscene, loading or changing region; then it follows again");
        auto quiet_host = [&](int count, bool words, bool with_twin) {
            for (int i = 0; i < count; ++i) {
                SkTime(f60);
                if (words) g.in.his = SkWord(h), g.in.his_at = ToMicro(Now());
                SkFrame(h, f60), SkBare(hb, f60, SkTicks(f60)), SkFrame(g, f60);
                if (with_twin) SkBare(twin, f60, SkTicks(f60));
            }
        };
        quiet_host(125, false, false);
        SkTwinOf(twin, g);
        const LONG no_news = g.sky.n.why[kSkyNoNews];
        quiet_host(120, false, true);
        const bool gone = SkSameGame(g, twin) && g.sky.n.why[kSkyNoNews] == no_news + 120;
        quiet_host(16 * 60, true, false);
        SkTwinOf(twin, g);
        const LONG old_news = g.sky.n.why[kSkyOld];
        quiet_host(120, true, true);
        const bool stale = SkSameGame(g, twin) && g.sky.n.why[kSkyOld] == old_news + 120;
        both(300);
        Check(gone && stale && fabsf(SkApart(h, g)) < 3.0f && g.sky.why_now == kSkyFollows,
              "sky: a host that has said nothing for 2 s, or whose sky was told more than 15 s ago, is not followed: the guest's game is byte for byte its own, each counted; then it follows again");
        Check(SkSameGame(h, hb) && h.clock_steps > 1000, "sky: through all of it the host's own game is byte for byte what it is without the mod");
    }

    {
        const struct { void (*on)(SkPc&); int held; } holds[] = {{[](SkPc& pc) { pc.clock[0x39] = 1; }, kHeldScript},
                                                                  {[](SkPc& pc) { pc.clock[0x38] = 0; }, kHeldCycleOff},
                                                                  {[](SkPc& pc) { pc.clock[0x7D] = 1; }, kHeldSwitch},
                                                                  {[](SkPc& pc) { SkPutF(pc.clock, 0x3C, 50.0f), SkPutF(pc.clock, 0x40, 2.0f); }, kHeldTimed},
                                                                  {[](SkPc& pc) { Put(pc.state, 0x160, 1); }, kHeldPause}};
        bool all = true;
        for (const auto& hold : holds) {
            SkSession(h, g, 14.0f, 17.0f, 300, 300, 0);
            hold.on(g);
            SkTwinOf(twin, g);
            for (int i = 0; i < 120; ++i) SkRound(h, g, f60), SkBare(twin, f60, SkTicks(f60));
            all = all && SkSameGame(g, twin) && g.sky.n.sets == 0 && g.sky.n.steered == 0 && g.sky.n.order_held > 100 && g.sky.n.held[hold.held] >= 120;
        }
        Check(all, "sky: a guest whose own clock is held by a script, switched off, in a timed change or paused is neither set nor steered: no byte differs from the same game without the mod, and each reason is counted");
        bool stands_still = true;
        for (int apart = 0; apart < 2; ++apart) {
            SkSession(h, g, 14.0f, apart ? 14.0f - 60.0f / 3600.0f : 17.0f, 300, 300, 0);
            SkPutF(g.clock, 0x60, 0.0f);
            SkTwinOf(twin, g);
            for (int i = 0; i < 120; ++i) SkRound(h, g, f60), SkBare(twin, f60, SkTicks(f60));
            stands_still = stands_still && SkSameGame(g, twin) && g.sky.n.sets == 0 && g.sky.n.steered == 0 && g.sky.n.no_speed > 100;
        }
        Check(stands_still, "sky: a guest whose own game gives its clock no speed is neither set nor steered: no byte differs from the same game without the mod, and it is counted");
        SkSession(h, g, 14.0f, 14.0f, 300, 300, 30);
        SkSetTime(h, 18.0f);
        rounds(30);
        const bool first_set = g.sky.n.sets == 1 && g.sky.n.set_waits == 0;
        SkSetTime(h, 23.0f);
        rounds(20);
        const bool waits_a_second = g.sky.n.sets == 1 && g.sky.n.set_waits > 0 && fabsf(SkApart(h, g)) > 3600.0f;
        rounds(60);
        Check(first_set && waits_a_second && g.sky.n.sets == 2 && fabsf(SkApart(h, g)) < 3.0f && g.sky.n.told_by_set == 0,
              "sky: the hour is set once a second at the most: a second jump of the host's within that second waits, counted, and is then followed");
        SkSession(h, g, 14.0f, 17.0f, 300, 300, 0);
        SkRound(h, g, f60), SkRound(h, g, f60), SkTime(f60), SkDeliver(h.side, g.side), g.in.his = SkWord(h), g.in.his_at = ToMicro(Now());
        const float stood_at = Rd<float>(g.clock, 0x20);
        SkTick(g), SkUse(g), SkyClockStep(g.sky, g.clock, 0u);
        const bool not_done = g.sky.n.sets == 0 && g.sky.n.order_no_ticks == 1 && Rd<float>(g.clock, 0x20) == stood_at && stood_at > 16.9f && g.got_ticks == 0u;
        rounds(2);
        Check(not_done && g.sky.n.sets == 1 && g.sky.n.order_no_ticks == 1, "sky: in a clock step without ticks nothing is set or steered, and it is counted; the next step with ticks does it");
        const uint16_t areas[3][2] = {{400, 400}, {500, 300}, {300, 800}};
        bool own = true;
        for (const auto& a : areas) {
            SkSession(h, g, 14.0f, 17.0f, a[0], a[1], 0);
            SkTwinOf(twin, g);
            for (int i = 0; i < 120; ++i) SkRound(h, g, f60), SkBare(twin, f60, SkTicks(f60));
            own = own && SkSameGame(g, twin) && g.sky.n.sets == 0 && g.sky.n.steered == 0 && g.sky.n.why[kSkyOwnTime] > 100;
        }
        Check(own, "sky: in a place with its own time (areas 400, 500, 600, 800), mine or the host's, the guest's clock is left alone and the reason is counted");
        SkSession(h, g, 14.0f, 17.0f, 300, 300, 0);
        SkRound(h, g, f60), SkRound(h, g, f60), SkTime(f60), SkDeliver(h.side, g.side), g.in.his = SkWord(h), g.in.his_at = ToMicro(Now());
        SkTick(g), SkUse(g), SkyClockStep(g.sky, g.clock, 1000u);
        const bool used = g.sky.n.sets == 1 && g.got_ticks == 1000u;
        const float hour = Rd<float>(g.clock, 0x20);
        SkyClockStep(g.sky, g.clock, 2000u);
        const bool once = g.sky.n.sets == 1 && g.got_ticks == 2000u && g.sky.n.clock_no_tick == 1 && fabsf(Rd<float>(g.clock, 0x20) - hour) < 0.001f;
        SkLoadClock(g, 17.0f, 7);
        SkTime(1.5f), g.in.his_at = ToMicro(Now()), SkTick(g);
        SkTime(1.0f), SkUse(g), SkyClockStep(g.sky, g.clock, 3000u);
        Check(used && once && g.sky.n.sets == 1 && g.sky.n.order_late == 1 && g.got_ticks == 3000u && Rd<float>(g.clock, 0x20) > 16.9f,
              "sky: what the tick asks for is used by one clock step only, and not by one that comes late: a step without a tick before it is handed on as it is");
    }

    {
        SkNewGame(h, 14.0f, 3, 300, 0, ~0ull), SkNewGame(g, 14.0f, 7, 300, 5000, ~0ull);
        g.difficulty = 7, g.bt[3] = 2, g.sunny[8] = true, h.mgr[0x6B3C] = 1;
        h.in.tells = h.in.two = true, g.in.guest = g.in.two = true;
        SkSide(h.side, &h.sky.mine, &h.sky, false), SkSide(g.side, &g.sky.his, &g.sky, true);
        SkTwinOf(twin, g);
        for (int i = 0; i < 6000 && h.passes < 3; ++i) SkRound(h, g, slow), SkBare(twin, slow, SkTicks(slow));
        for (int i = 0; i < 5; ++i) SkRound(h, g, slow), SkBare(twin, slow, SkTicks(slow));
        const bool alone = h.passes == 3 && SkSameGame(g, twin) && g.sky.proven && !SkRowsSame(h, g);
        g.in.open = true;
        int parts = 0;
        bool nothing_yet = true;
        for (; parts < 20 && !g.sky.n.w_writes; ++parts) {
            nothing_yet = nothing_yet && !memcmp(g.mgr, twin.mgr, kSkyMgrBytes);
            SkRound(h, g, f60, 1), SkBare(twin, f60, SkTicks(f60));
        }
        const float last = Rd<float>(h.mgr, 0x68CC), next = Rd<float>(h.mgr, 0x68D0), weather = Rd<float>(g.mgr, 0x68C8);
        Check(alone && parts >= 4 && nothing_yet && g.sky.n.w_writes == 1 && g.sky.n.w_rows == 64 && SkRowsSame(h, g) && weather >= last && weather <= next - 1.0f && fabsf(weather - Rd<float>(h.mgr, 0x68C8)) <= 8.0f && g.saw_at_once == 1 && g.saw_nan == 1 &&
                  g.sky.n.map_resets == 1 && g.sky.n.at_once == 1 && g.sky.n.wait[kSkyNotWhole] + g.sky.n.why[kSkyNothingYet] >= 3,
              "sky: a guest who joins late writes no weather until every cell of ONE pass of the host's is there, then all of it in one step: rows, weather clock, last and next pass, at once, and the map's cache is reset");
        const int rolled = g.rolled, passes = g.passes;
        int guard = 0;
        for (; guard < 3000 && Rd<float>(h.mgr, 0x68D0) - Rd<float>(h.mgr, 0x68C8) > 3.0f; ++guard) SkRound(h, g, slow);
        SkPutF(h.mgr, 0x68D8, 60.0f);
        int at_the_edge = 0;
        for (; guard < 6000 && h.passes < 4; ++guard) {
            SkRound(h, g, slow);
            at_the_edge += h.passes < 4 && Rd<float>(g.mgr, 0x68C8) > Rd<float>(h.mgr, 0x68C8) && Rd<float>(g.mgr, 0x68C8) >= Rd<float>(h.mgr, 0x68D0) - 1.0f;
        }
        rounds(6, slow);
        const bool waited = h.passes == 4 && at_the_edge > 20 && SkRowsSame(h, g) && g.rolled == rolled && g.passes == passes && g.sky.n.w_back == 0;
        for (int pass = 0; pass < 2; ++pass) h.mgr[0x6B3D] = 1, rounds(8, slow);
        Check(waited && h.passes == 6 && SkRowsSame(h, g) && g.rolled == rolled && g.passes == passes && g.sky.n.w_back == 0 && g.sky.n.w_writes >= 4 && fabsf(Rd<float>(g.mgr, 0x68C8) - Rd<float>(h.mgr, 0x68C8)) <= 8.0f,
              "sky: through three more passes of the host's the guest's rows stay the host's, also when the guest's weather clock reaches the pass first: its own game rolls nothing, makes no pass of its own, and nothing has to be put back");
        const BYTE *r3 = g.mgr + 0x8C0 + 3 * 0x60, *r8 = g.mgr + 0x8C0 + 8 * 0x60;
        Check(Rd<int>(r3, 0x4C) == 2 && (r3[0x58] & 4) && (r8[0x58] & 2) && !(h.mgr[0x8C0 + 3 * 0x60 + 0x58] & 6) && g.sky.own_marks == 2 && g.sky.n.w_back == 0 && g_sk_beside == 0,
              "sky: the marks of the guest's own game (its BTs, its sunny spot) stay its own: counted as that, not put back, though the dice and the difficulty differ");
        BYTE* r9 = g.mgr + 0x8C0 + 9 * 0x60;
        SkPutI(r9, 0, (Rd<int>(r9, 0) + 1) % 14), r9[0xC + 3] ^= 1;
        rounds(2);
        Check(SkRowsSame(h, g) && g.sky.n.w_back == 1 && g.sky.n.put_kind == 1 && g.sky.n.put_pieces == 1, "sky: a cell that the guest's own script changes is put back at the next step, and counted");
        g.job_waits = true;
        host_changes_a_cell(12);
        rounds(2);
        const bool busy = g.sky.n.w_busy == 1 && !SkRowsSame(h, g);
        g.job_waits = false;
        if (g.jobs_due) SkJob(g);
        rounds(1);
        Check(busy && SkRowsSame(h, g) && g.sky.n.w_busy == 1, "sky: while the forecast job of the step before is still running nothing is written, and it is counted; the next step writes");
        Put(g.state, 0x160, static_cast<uint64_t>(kStandBits) | 1);
        rounds(3);
        SkMap(g, 0);
        const int builds = g.map_builds, nans = g.saw_nan;
        const LONG resets = g.sky.n.map_resets;
        host_changes_a_cell(1);
        rounds(20);
        SkMap(g, 0);
        const bool waits = !SkRowsSame(h, g) && g.map_builds == builds && g.sky.n.map_resets == resets && g.sky.n.why[kSkyMeStands] >= 20;
        Put(g.state, 0x160, 0);
        rounds(2);
        SkMap(g, 0);
        Check(waits && SkRowsSame(h, g) && g.sky.n.map_resets == resets + 1 && g.saw_nan > nans && g.map_builds == builds + 1 && g.shown[1] == g.mgr[0x8C0 + 1 * 0x60 + 0x2C],
              "sky: rows that arrive while the guest is paused on its map wait; when they are written the map's cache key is made a not-a-number and the map is built again");
        static BYTE old_rows[64 * 0x60];
        memcpy(old_rows, h.mgr + 0x8C0, sizeof(old_rows));
        h.mgr[0x6B3D] = 1;
        SkRound(h, g, f60, 0), SkRound(h, g, f60, 0);
        const LONG not_whole = g.sky.n.wait[kSkyNotWhole];
        SkRound(h, g, f60, 2), SkRound(h, g, f60, 0);
        const bool mixed = g.sky.his.cell[0].pass != g.sky.his.cell[63].pass && SkRowsEq(g.mgr + 0x8C0, old_rows, ~0ull) && g.sky.n.wait[kSkyNotWhole] == not_whole + 2;
        rounds(2);
        Check(h.passes == 7 && mixed && SkRowsSame(h, g), "sky: a pass of the host's that arrives in pieces: nothing is written from a set that is half old and half new; when it is whole, all of it");
        memcpy(old_rows, h.mgr + 0x8C0, sizeof(old_rows));
        h.mgr[0x6B3D] = 1;
        SkRound(h, g, f60, 0), SkRound(h, g, f60, 0), SkRound(h, g, f60, 2);
        ForgetTables(&g.side.tables, true), ForgetTables(&h.side.tables, false), ForgetCourier(&h.side.courier), ForgetCourier(&g.side.courier);
        const LONG nothing = g.sky.n.why[kSkyNothingYet];
        SkRound(h, g, f60, 0), SkRound(h, g, f60, 2);
        const bool over = !g.sky.his.now.used && SkRowsEq(g.mgr + 0x8C0, old_rows, ~0ull) && g.sky.n.why[kSkyNothingYet] == nothing + 2;
        rounds(3);
        Check(over && SkRowsSame(h, g), "sky: when the line starts over in the middle of a pass nothing is written until the whole set has come again");
        const LONG waits_before = g.sky.n.wait[kSkyNotWhole];
        g.sky.his.cell[40].used = false;
        SkPutI(r9, 0, (Rd<int>(r9, 0) + 1) % 14);
        rounds(10);
        const bool missing = !SkRowsSame(h, g) && g.sky.n.wait[kSkyNotWhole] == waits_before + 10;
        g.sky.his.cell[40].used = true;
        rounds(2);
        const bool there = SkRowsSame(h, g);
        h.sky.mine.cell[20].kind = 14, h.sky.mine.cell[20].piece[0] ^= 1;
        SkTwinOf(twin, g);
        const LONG kinds = g.sky.n.odd[kOddKind];
        for (int i = 0; i < 100; ++i) {
            SkTime(f60), SkDeliver(h.side, g.side), g.in.his = SkWord(h), g.in.his_at = ToMicro(Now());
            if (i == 90) SkLoadWeather(g), SkLoadWeather(twin);
            SkFrame(g, f60), SkBare(twin, f60, SkTicks(f60));
        }
        Check(missing && there && g.sky.n.odd[kOddKind] == kinds + 1 && !g.sky.his.cell[20].used && !memcmp(g.mgr, twin.mgr, kSkyMgrBytes) && g_sk_beside == 0 && twin.passes == 1,
              "sky: with one row missing, or one row of nonsense (kind 14), nothing at all is written: no byte of the guest's weather changes, and its dice never read beside their table");
        rounds(1500);
        const bool in_step = fabsf(SkApart(h, g)) < 3.0f && SkRowsSame(h, g);
        const LONG back_before = g.sky.n.w_back, sets_before = g.sky.n.sets, at_once_before = g.sky.n.at_once;
        const int passes_before = g.passes;
        g.world = false;
        SkPutF(g.mgr, 0x68C8, Rd<float>(h.mgr, 0x68CC) - 2000.0f);
        SkLoadSave(g), SkLoadClock(g, 12.0f, 50);
        rounds(3);
        const bool loaded = g.passes == passes_before + 1 && !SkRowsSame(h, g) && Rd<float>(g.mgr, 0x68C8) < Rd<float>(h.mgr, 0x68CC) - 1900.0f;
        g.world = true;
        rounds(1);
        const bool clock_in = Rd<float>(g.mgr, 0x68C8) >= Rd<float>(h.mgr, 0x68CC) && Rd<float>(g.mgr, 0x68C8) <= Rd<float>(h.mgr, 0x68D0) - 1.0f;
        rounds(2);
        Check(in_step && loaded && clock_in && g.passes == passes_before + 1 && SkRowsSame(h, g) && g.sky.n.w_back >= back_before + 64 && g.sky.n.sets == sets_before + 1 && g.sky.n.at_once == at_once_before + 1 && fabsf(SkApart(h, g)) < 3.0f && Rd<int>(g.clock, 0x28) == 50 &&
                  Rd<int>(h.clock, 0x28) != 50,
              "sky: after a load of the guest's own (other rows, and a pass forced at once) the host's rows are put back in one step and the hour is set once; the day stays the guest's own");
        memcpy(old_rows, h.mgr + 0x8C0, sizeof(old_rows));
        h.mgr[0x6B3D] = 1;
        SkRound(h, g, f60, 0), SkRound(h, g, f60, 0), SkRound(h, g, f60, 2);
        g.in.open = false;
        const bool nothing_written = SkRowsEq(g.mgr + 0x8C0, old_rows, ~0ull);
        SkTwinOf(twin, g);
        const float hour = Rd<float>(g.clock, 0x20), clock = Rd<float>(g.mgr, 0x68C8);
        const int own_passes = g.passes;
        for (int i = 0; i < 1300; ++i) SkRound(h, g, slow), SkBare(twin, slow, SkTicks(slow));
        Check(nothing_written && SkSameGame(g, twin) && Rd<float>(g.clock, 0x20) != hour && Rd<float>(g.mgr, 0x68C8) > clock + 600.0f && g.passes > own_passes && g.sky.n.why[kSkyNoLine] >= 1300,
              "sky: when the line ends in the middle of a set nothing of it is written and nothing is undone: for 1,300 steps the guest's game is byte for byte the same game without the mod, and its clock and weather move on by themselves");
        const LONG at_once = g.sky.n.at_once, followed = g.sky.n.why[kSkyFollows];
        ForgetTables(&g.side.tables, true), ForgetTables(&h.side.tables, false), ForgetCourier(&h.side.courier), ForgetCourier(&g.side.courier);
        g.in.open = true;
        rounds(8);
        const bool rows_back = SkRowsSame(h, g) && g.sky.n.at_once == at_once + 1;
        rounds(60, slow);
        Check(rows_back && g.sky.n.why[kSkyFollows] >= followed + 60 && fabsf(SkApart(h, g)) < 3.0f, "sky: when the host is back the guest follows its hour again and takes a whole set of its rows at once");
    }

    {
        SkSession(h, g, 14.0f, 15.0f, 100, 300, 0);
        SkTwinOf(twin, g);
        for (int i = 0; i < 700; ++i) SkRound(h, g, f60), SkBare(twin, f60, SkTicks(f60));
        const bool area = !memcmp(g.mgr, twin.mgr, kSkyMgrBytes) && g.sky.proven && fabsf(SkApart(h, g)) < 3.0f && g.sky.n.sets == 1 && g.sky.n.wait[kSkyOtherArea] > 50 && h.sky.mine.now.set == 1;
        h.coord[0xA8] = 0;
        const LONG steered = g.sky.n.steered;
        for (int i = 0; i < 100; ++i) SkRound(h, g, f60), SkBare(twin, f60, SkTicks(f60));
        const bool unknown = !memcmp(g.mgr, twin.mgr, kSkyMgrBytes) && g.sky.n.steered == steered + 100 && h.sky.mine.now.has == 0;
        SkSession(h, g, 14.0f, 14.0f, 300, 300, 700);
        const bool follows = SkRowsSame(h, g) && g.sky.n.w_writes >= 1;
        auto no_byte_while = [&](void (*on)(SkPc&), void (*off)(SkPc&), int wait) {
            on(g);
            host_changes_a_cell(7);
            SkTwinOf(twin, g);
            const LONG counted = g.sky.n.wait[wait];
            for (int i = 0; i < 60; ++i) SkRound(h, g, f60), SkBare(twin, f60, SkTicks(f60));
            const bool none = !memcmp(g.mgr, twin.mgr, kSkyMgrBytes) && g.sky.n.wait[wait] >= counted + 59;
            off(g), rounds(3);
            return none && SkRowsSame(h, g);
        };
        const bool set = no_byte_while([](SkPc& pc) { SkPutI(pc.mgr, 0x68C0, 2); }, [](SkPc& pc) { SkPutI(pc.mgr, 0x68C0, 0); }, kSkyOtherSet);
        const bool mask = no_byte_while([](SkPc& pc) { Put(pc.mgr, 0x58, 0x7FFFFFFFFFFFFFFFull); }, [](SkPc& pc) { Put(pc.mgr, 0x58, ~0ull); }, kSkyOtherCells);
        Check(area && unknown && follows && set && mask,
              "sky: with the host in another area, or an area that is not known, the hour is followed and no byte of the weather manager changes; the same in one area with another set or another cell mask, each counted");
        const struct { void (*on)(SkPc&); void (*off)(SkPc&); int what; } states[] = {
            {[](SkPc& pc) { Put(pc.state, 0x160, 1ull << 7); }, [](SkPc& pc) { Put(pc.state, 0x160, 0); }, 0},
            {[](SkPc& pc) { Put(pc.state, 0x160, 1ull << 13); }, [](SkPc& pc) { Put(pc.state, 0x160, 0); }, 0},
            {[](SkPc& pc) { Put(pc.state, 0x160, static_cast<uint64_t>(kStandBits)); }, [](SkPc& pc) { Put(pc.state, 0x160, 0); }, 0},
            {[](SkPc& pc) { pc.world = false; }, [](SkPc& pc) { pc.world = true; }, 0},
            {[](SkPc& pc) { SkLeave(pc, 300, ~0ull); }, [](SkPc& pc) { SkArrive(pc); }, 0},
            {[](SkPc& pc) { SkLeave(pc, 300, ~0ull), SkPutI(pc.coord, 0x30, 3); }, [](SkPc& pc) { SkArrive(pc); }, 0},
            {[](SkPc& pc) { pc.no_map = true, Put(pc.mgr, 0x7250, 0); }, [](SkPc& pc) { pc.no_map = false; }, 1},
            {[](SkPc& pc) { pc.no_mgr = true; }, [](SkPc& pc) { pc.no_mgr = false; }, 1},
            {[](SkPc& pc) { pc.no_clock = true; }, [](SkPc& pc) { pc.no_clock = false; }, 2}};
        int untouched = 0;
        for (const auto& s : states) {
            s.on(g);
            host_changes_a_cell(7), SkSetTime(h, fmodf(Rd<float>(h.clock, 0x20) + 2.0f, 24.0f));
            SkTwinOf(twin, g);
            const LONG at_once = g.sky.n.at_once;
            for (int i = 0; i < 60; ++i) SkRound(h, g, f60), SkBare(twin, f60, SkTicks(f60));
            const bool none = (s.what == 2 || !memcmp(g.mgr, twin.mgr, kSkyMgrBytes)) && (s.what == 1 || !memcmp(g.clock, twin.clock, sizeof(g.clock)));
            s.off(g), rounds(4);
            if (none && SkRowsSame(h, g) && fabsf(SkApart(h, g)) < 3.0f && !g.sky.dead && !g.sky.rows_dead && (s.what == 2 || g.sky.n.at_once == at_once + 1)) ++untouched;
            else printf("      (state number %d)\n", static_cast<int>(&s - states));
        }
        Check(untouched == static_cast<int>(ARRAYSIZE(states)),
              "sky: in a scene, a private room, a pause, while loading or changing area, without a map of cells, without a weather manager or a clock, no byte is changed by either hook; afterwards hour and weather are the host's again, the weather at once");
    }

    {
        const uint64_t there = 0x000000000F0F0F0Full;
        SkSession(h, g, 14.0f, 14.0f, 300, 300, 700, kSkCells);
        for (int pass = 0; pass < 2; ++pass) h.mgr[0x6B3D] = 1, rounds(8, slow);
        BYTE *h1 = h.mgr + 0x8C0 + 64 * 0x60, *g1 = g.mgr + 0x8C0 + 64 * 0x60;
        SkPutI(h1 + 0x60, 0, 9), SkPutF(h1 + 0x60, 4, 30.0f), SkPutF(h1 + 0x60, 8, 18630.0f);
        for (int k = 0; k < 32; ++k) h1[0x60 + 0xC + k] = static_cast<BYTE>(k & 3);
        int above = 0;
        for (int cell = 0; cell < 64; ++cell) above += (there >> cell & 1) && Rd<float>(g1, cell * 0x60 + 4) > Rd<float>(g.mgr, 0x68C8);
        const float last = Rd<float>(h.mgr, 0x68CC), next = Rd<float>(h.mgr, 0x68D0);
        const bool ready = h.passes == 3 && SkRowsSame(h, g) && !SkRowsEq(h1, g1, there) && above >= 4 && Rd<float>(g.mgr, 0x68C8) < 2000.0f;
        static BYTE host_rows[64 * 0x60];
        memcpy(host_rows, h1, sizeof(host_rows));
        const int low = g.read_low;
        SkTwinOf(twin, g);
        SkLeave(h, 100, there), SkLeave(g, 100, there), SkLeave(twin, 100, there);
        bool no_byte = true;
        for (int i = 0; i < 30; ++i) SkRound(h, g, f60), SkBare(twin, f60, SkTicks(f60)), no_byte = no_byte && !memcmp(g.mgr, twin.mgr, kSkyMgrBytes);
        const bool away = h.sky.mine.now.has == 0 && Rd<int>(g.mgr, 0x68C0) == 1 && Rd<uint64_t>(g.mgr, 0x58) == kSkCells && g.read_low > low;
        SkArrive(h), SkArrive(g), SkArrive(twin);
        const LONG unsettled = h.sky.n.quiet[kQuietUnsettled], odd_rows = h.sky.n.quiet[kQuietOdd], rows_taken = g.sky.n.w_rows, writes = g.sky.n.w_writes, refused = g.sky.n.odd[kOddStart];
        int steps = 0, has_at = 0;
        bool only_sky = true;
        for (; steps < 10 && g.sky.n.w_writes == writes; ++steps) {
            no_byte = no_byte && !memcmp(g.mgr, twin.mgr, kSkyMgrBytes);
            SkTime(f60), SkDeliver(h.side, g.side), g.in.his = SkWord(h), g.in.his_at = ToMicro(Now());
            SkFrame(h, f60);
            if (!has_at && h.sky.mine.now.has) has_at = steps + 1;
            SkTick(g), SkUse(g), SkyClockStep(g.sky, SkClockOf(g), SkTicks(f60)), SkyWeatherStep(g.sky, nullptr, f60);
            SkUse(twin), SkClockStep(SkClockOf(twin), SkTicks(f60)), SkWeatherStep(nullptr, f60);
            only_sky = only_sky && SkOnlySky(g, twin, 1, there);
            if (g.jobs_due) SkJob(g);
            if (twin.jobs_due) SkJob(twin);
        }
        const bool told = has_at >= 1 && has_at <= 3 && h.sky.mine.now.set == 1 && h.sky.mine.now.cells == there && h.sky.mine.now.last == last && h.sky.mine.cell[1].start == 30.0f && h.sky.mine.cell[1].pass == last &&
                          h.sky.n.quiet[kQuietUnsettled] == unsettled && h.sky.n.quiet[kQuietOdd] == odd_rows && SkRowsEq(host_rows, h1, ~0ull) && Rd<float>(h.mgr, 0x68CC) == last && Rd<float>(h.mgr, 0x68D0) == next;
        const bool taken = steps <= 5 && g.sky.n.w_writes == writes + 1 && g.sky.n.w_rows == rows_taken + 16 && SkRowsSame(h, g) && Rd<int>(g.mgr, 0x68C0) == 1 && Rd<uint64_t>(g.mgr, 0x58) == there &&
                           Rd<int>(g1, 0x60) == 9 && Rd<float>(g1, 0x60 + 4) == 30.0f && g.sky.n.odd[kOddStart] == refused;
        const int low_then = g.read_low;
        rounds(20);
        const bool settled = g.read_low == low_then && SkRowsSame(h, g) && g.sky.n.w_back == 0;
        h.mgr[0x6B3D] = 1, rounds(8, slow);
        Check(ready && away && told && h.passes == 4 && SkRowsSame(h, g) && Rd<float>(g1, 0x60 + 4) == Rd<float>(h.mgr, 0x68CC),
              "sky: after a region change into another set of rows, with no pass of its own on arrival, the host tells within a few steps the rows of that set as they are, older than its last pass, and nothing is counted as the "
              "wait after a load; its next pass is followed as any other");
        Check(ready && no_byte && taken && only_sky && settled,
              "sky: a guest that changes region with the host, into a set whose rows start above its own weather clock, changes no byte of its weather until the host's rows of that set are there, then takes them in one step: "
              "against the same game without the mod nothing differs but those rows, the weather clock, the pass times, the map's key and 'at once'");
        auto planned_then = [&](void (*happens)(SkPc&), const LONG& counter) {
            SkSession(h, g, 14.0f, 14.0f, 300, 300, 700);
            host_changes_a_cell(7);
            SkRound(h, g, f60);
            SkTime(f60), SkDeliver(h.side, g.side), g.in.his = SkWord(h), g.in.his_at = ToMicro(Now()), SkFrame(h, f60), SkTick(g);
            const bool planned = g.sky.plan.state == 1 && !SkRowsSame(h, g);
            happens(g);
            SkTwinOf(twin, g);
            const LONG counted = counter, written = g.sky.n.w_writes;
            SkGame(g, f60), SkBare(twin, f60, SkTicks(f60));
            return planned && !memcmp(g.mgr, twin.mgr, kSkyMgrBytes) && g.sky.n.w_writes == written && counter == counted + 1;
        };
        const bool starts_over = planned_then([](SkPc& pc) { SkLeave(pc, 100, ~0ull); }, g.sky.n.w_no_map);
        const bool unsettles = planned_then([](SkPc& pc) { SkPutI(pc.coord, 0x30, 3); }, g.sky.n.w_moving);
        Check(starts_over && unsettles,
              "sky: when the region change begins between the guest's tick and its weather step (the map forgotten, another set chosen), or the coordinator is no longer settled by then, what the tick planned is not written: no byte, counted");
        SkSession(h, g, 14.0f, 14.0f, 300, 300, 700);
        for (int pass = 0; pass < 2; ++pass) h.mgr[0x6B3D] = 1, rounds(8, slow);
        auto unheard = [&](int count) {
            for (int i = 0; i < count; ++i) SkTime(f60), g.in.his = SkWord(h), g.in.his_at = ToMicro(Now()), SkFrame(h, f60), SkFrame(g, f60);
        };
        const float pass_was = h.sky.mine.now.last;
        SkLeave(h, 100, ~0ull), unheard(3), SkArrive(h), unheard(3);
        const bool new_rows = SkRowsSame(h, g) == false && h.sky.mine.now.has == 1 && h.sky.mine.now.set == 1 && h.sky.mine.now.last == pass_was && h.sky.mine.cell[5].pass == pass_was && g.sky.his.now.set == 0;
        SkTwinOf(twin, g);
        const LONG not_whole = g.sky.n.wait[kSkyNotWhole], other_area = g.sky.n.wait[kSkyOtherArea];
        bool none = true;
        int parts = 0;
        for (; parts < 20 && g.sky.his.now.set != 1; ++parts) SkRound(h, g, f60, 1), SkBare(twin, f60, SkTicks(f60)), none = none && !memcmp(g.mgr, twin.mgr, kSkyMgrBytes);
        for (int i = 0; i < 5; ++i) SkRound(h, g, f60), SkBare(twin, f60, SkTicks(f60)), none = none && !memcmp(g.mgr, twin.mgr, kSkyMgrBytes);
        if (!none) printf("      (the guest wrote rows while what it had been told was part one set of the host's and part another)\n");
        Check(new_rows && parts >= 3 && none && g.sky.n.wait[kSkyNotWhole] >= not_whole + parts - 1 && g.sky.n.wait[kSkyOtherArea] >= other_area + 5,
              "sky: rows of the host's that belong to two different sets are never written as one, though they carry the same pass: while the host's rows of its new set arrive piece by piece, no byte of the guest's weather changes");
    }

    {
        auto own_place = [&](bool held) {
            SkSession(h, g, 14.0f, 14.0f, 400, 400, 0);
            if (held) h.clock[0x39] = 1;
            SkTwinOf(twin, g);
            for (int i = 0; i < 700; ++i) SkRound(h, g, f60), SkBare(twin, f60, SkTicks(f60));
            char counted[96];
            _snprintf_s(counted, sizeof(counted), _TRUNCATE, "pass times that make no sense 0, a place with its own time %ld |", g.sky.n.wait[kSkyOwnPlace]);
            return g.sky.proven && h.sky.mine.now.has == 1 && h.sky.mine.now.area == 400 && !SkRowsSame(h, g) && g.sky.n.w_writes == 0 && !memcmp(g.mgr, twin.mgr, kSkyMgrBytes) && g.sky.n.wait[kSkyOwnPlace] >= 600 &&
                   g.sky.why_now == (held ? kSkyHostHeld : kSkyOwnTime) && SkLogged(g.sky, "weather writing: on, waiting: a place with its own time") && SkLogged(g.sky, counted);
        };
        Check(own_place(false), "sky: in a place with its own time the guest writes no weather either: with both PCs in area 400 no byte of its weather manager differs from the same game without the mod, and the reason is counted and said");
        Check(own_place(true), "sky: the same when a script also holds the host's clock in that place: the place is worked out by itself, not from the reason the time of day gives");
        SkSession(h, g, 14.0f, 14.0f, 300, 300, 700);
        h.clock[0x39] = 1;
        rounds(40);
        const LONG writes_held = g.sky.n.w_writes;
        host_changes_a_cell(7);
        rounds(4);
        Check(g.sky.why_now == kSkyHostHeld && h.sky.mine.now.runs == 0 && SkRowsSame(h, g) && g.sky.n.w_writes == writes_held + 1 && g.sky.n.wait[kSkyOwnPlace] == 0,
              "sky: while the host's clock is only held, in an area without a time of its own, the time of day is not followed and the weather still is");
    }

    {
        SkSession(h, g, 14.0f, 14.0f, 300, 300, 0);
        g.job_waits = true;
        SkTwinOf(twin, g);
        for (int i = 0; i < 1500; ++i) SkRound(h, g, f60), SkBare(twin, f60, SkTicks(f60));
        const bool never = !g.sky.proven && !memcmp(g.mgr, twin.mgr, kSkyMgrBytes) && g.sky.n.w_writes == 0 && g.sky.n.wait[kSkyUnproven] > 1400 && g.sky.n.job_running > 1400 && fabsf(SkApart(h, g)) < 3.0f &&
                           SkLogged(g.sky, "weather writing: waiting for its self-check");
        SkPc& idle = g_sk_more[1];
        SkNewGame(idle, 14.0f, 7, 300, 0, ~0ull);
        for (int i = 0; i < 700; ++i) SkTime(f60), SkGame(idle, f60);
        SkSession(h, g, 14.0f, 14.0f, 300, 300, 599);
        const bool not_yet = !g.sky.proven && g.sky.n.w_writes == 0 && !SkRowsSame(h, g);
        rounds(2);
        Check(never && !idle.sky.proven && not_yet && g.sky.proven && g.sky.n.w_writes == 1 && SkRowsSame(h, g) && SkLogged(g.sky, "weather writing: on"),
              "sky: weather is written only after 600 weather steps in a row have fitted the safe pattern: never seen, never written, and the log says that it waits; seen, and writing begins");
        InterlockedExchange(&g_event_count, 0);
        const LONG said = g_events_written;
        for (int i = 0; i < 2; ++i) {
            SkTime(f60), SkUse(g);
            SkyTickBegins(g.sky), SkyWeatherStep(g.sky, nullptr, f60), SkyStep(g.sky, g.in);
            if (g.jobs_due) SkJob(g);
        }
        const bool off = g.sky.unsafe == 1 && g.sky.n.weather_in_tick == 2 && SrSaid(said, "sky: ") == 1;
        host_changes_a_cell(7);
        const LONG steered = g.sky.n.steered, writes = g.sky.n.w_writes;
        rounds(120);
        Check(off && !SkRowsSame(h, g) && g.sky.n.w_writes == writes && g.sky.n.wait[kSkyUnsafe] >= 120 && SkLogged(g.sky, "weather writing: OFF for this session") && g.sky.n.steered == steered + 120 &&
                  fabsf(SkApart(h, g)) < 3.0f && SrSaid(said, "sky: ") == 1,
              "sky: one weather step that overlaps the tick breaks the pattern: weather writing is off for the session, the log says so once in plain words, and the time of day is still followed");
        SkSession(h, g, 14.0f, 14.0f, 300, 300, 5);
        g.nest = true;
        rounds(1);
        const bool nested = g.sky.unsafe == 1 && g.sky.n.weather_in_clock == 1;
        SkSession(h, g, 14.0f, 14.0f, 300, 300, 5);
        SkUse(g);
        HANDLE other = CreateThread(nullptr, 0, [](void* p) -> DWORD { return SkyClockStep(static_cast<SkPc*>(p)->sky, static_cast<SkPc*>(p)->clock, 5u), DWORD{0}; }, &g, 0, nullptr);
        WaitForSingleObject(other, INFINITE), CloseHandle(other);
        Check(nested && g.sky.unsafe == 1 && g.sky.n.clock_elsewhere == 1, "sky: a weather step inside the clock step, or a clock step on another thread than the tick's, breaks the pattern too");
        SkNewGame(hb, 14.0f, 7, 300, 0, ~0ull);
        for (int i = 0; i < 300; ++i) SkTime(f60), SkTick(hb), SkUse(hb), SkyClockStep(hb.sky, hb.clock, SkTicks(f60));
        const bool before_any = hb.sky.n.ticks == 300 && hb.sky.n.clock_on_tick == 300 && hb.sky.n.clock_no_tick == 0 && hb.sky.n.weather_steps == 0;
        for (int i = 0; i < 700; ++i) SkTime(f60), SkGame(hb, f60);
        Check(before_any && hb.sky.n.job_done == 700 && !hb.sky.proven && hb.sky.n.proof_again == 1 && SkLogged(hb.sky, "self-check running: 100 of 600 steps, begun again 1 times"),
              "sky: a tick and a clock step count for the self-check only with the weather step that follows them: 300 of each before the first weather step, then 600 weather steps without a tick, prove nothing");
        auto one_weather = [&] {
            SkUse(hb), SkyWeatherStep(hb.sky, nullptr, f60);
            if (hb.jobs_due) SkJob(hb);
        };
        SkNewGame(hb, 14.0f, 7, 300, 0, ~0ull);
        for (int i = 0; i < 300; ++i) SkTime(f60), SkTick(hb), one_weather(), SkyClockStep(hb.sky, hb.clock, SkTicks(f60)), one_weather();
        const bool wrong_order = hb.sky.n.ticks == 300 && hb.sky.n.clock_on_tick == 300 && hb.sky.n.weather_steps == 600 && !hb.sky.unsafe && !hb.sky.proven && hb.sky.n.proof_again == 1;
        SkNewGame(hb, 14.0f, 7, 300, 0, ~0ull);
        for (int i = 0; i < 300; ++i) SkTime(f60), SkTick(hb), SkUse(hb), SkyClockStep(hb.sky, hb.clock, SkTicks(f60));
        for (int i = 0; i < 600; ++i) SkTime(f60), SkTick(hb), one_weather();
        const bool no_clock = hb.sky.n.ticks == 900 && hb.sky.n.clock_on_tick == 300 && hb.sky.n.weather_steps == 600 && !hb.sky.unsafe && !hb.sky.proven && hb.sky.n.proof_again == 1;
        if (!(wrong_order && no_clock)) printf("  sky, the self-check: a weather step between tick and clock step %d, no clock step %d\n", wrong_order, no_clock), fflush(stdout);
        Check(wrong_order && no_clock, "sky: the self-check asks for a tick AND a clock step before one and the same weather step: a weather step between the two, or ticks without clock steps, prove nothing");
    }

    {
        SkSession(h, g, 14.0f, 14.0f, 300, 300, 700);
        InterlockedExchange(&g_event_count, 0);
        const LONG said = g_events_written;
        void (*const deaf_weather)(void*, float) = &SkDeafWeather;
        void (*const deaf_clock)(BYTE*, uint32_t) = &SkDeafClock;
        memcpy(&g.sky.weather.call_original, &deaf_weather, 8);
        g.bad_mgr = true;
        const int heard = g_sk_deaf_weather, steps = g.clock_steps;
        const LONG steered = g.sky.n.steered;
        rounds(5);
        const bool weather_off = g.sky.rows_dead == 1 && g.sky.dead == 0 && g_sk_deaf_weather == heard + 5 && g.clock_steps == steps + 5 && g.sky.n.steered == steered + 5 && SrSaid(said, "FAULT") == 1 &&
                                 SrSaid(said, "the shared weather") == 1 && !g_echo.off;
        g.bad_mgr = false, SkFakes(g.sky);
        host_changes_a_cell(7);
        rounds(30);
        const bool stays_off = !SkRowsSame(h, g) && SkLogged(g.sky, "OFF AFTER A FAULT") && fabsf(SkApart(h, g)) < 3.0f;
        SkSession(h, g, 14.0f, 14.0f, 300, 300, 700);
        memcpy(&g.sky.clock.call_original, &deaf_clock, 8);
        g.bad_clock = true;
        const int heard_clock = g_sk_deaf_clock, weather_steps = g.weather_steps;
        rounds(5);
        const bool clock_off = g.sky.dead == 1 && g.sky.rows_dead == 0 && g_sk_deaf_clock == heard_clock + 5 && g_sk_deaf_ticks == SkTicks(f60) && g.weather_steps == weather_steps + 5 && SrSaid(said, "the shared time of day") == 1;
        host_changes_a_cell(7);
        rounds(4);
        Check(weather_off && stays_off && clock_off && SkRowsSame(h, g) && !g_echo.off,
              "sky: a fault while the weather manager or the clock is read switches off only that half of the sky, and the log says so: both steps of the game go on being called with what they were given, the other half goes on");
    }

    {
        static LsSide out[2];
        SkPc &g2 = g_sk_more[0], &g3 = g_sk_more[1];
        SkPc* const guests[3] = {&g, &g2, &g3};
        LsSide* const outs[3] = {&h.side, &out[0], &out[1]};
        SkNewGame(h, 9.0f, 3, 200, 0, ~0ull);
        SkNewGame(g, 3.0f, 7, 200, 5000, ~0ull), SkNewGame(g2, 21.5f, 90, 200, 900, ~0ull), SkNewGame(g3, 9.005f, 1, 200, 12345, ~0ull);
        g.difficulty = 7, g2.difficulty = 3, h.in.tells = h.in.two = true;
        for (int k = 0; k < 3; ++k) guests[k]->in.guest = guests[k]->in.two = guests[k]->in.open = true, SkSide(*outs[k], &h.sky.mine, &h.sky, false), SkSide(guests[k]->side, &guests[k]->sky.his, &guests[k]->sky, true);
        for (int i = 0; i < 800; ++i) {
            SkTime(f60);
            for (int k = 0; k < 3; ++k) SkDeliver(*outs[k], guests[k]->side), guests[k]->in.his = SkWord(h), guests[k]->in.his_at = ToMicro(Now());
            SkFrame(h, f60);
            for (int k = 0; k < 3; ++k) SkFrame(*guests[k], f60);
            if (i == 700) h.mgr[0x6B3D] = 1;
        }
        bool same = Rd<int>(g.mgr, 0x68C0) == 2 && h.passes == 2;
        for (int k = 0; k < 3; ++k) same = same && SkRowsSame(h, *guests[k]) && fabsf(SkApart(h, *guests[k])) < 3.0f && guests[k]->sky.n.w_writes >= 2;
        Check(same && Rd<int>(g.clock, 0x28) != Rd<int>(g2.clock, 0x28), "sky: one host and three guests (Australia, set 2): all three end with the host's rows and the host's hour, each with its own day");
    }

    {
        static LnPc a, b;
        static LsSide sets[4];
        static Sky tells, hears;
        const LONG64 freq = g_echo.freq;
        g_echo.freq = 10000000;
        LnPc* const pcs[2] = {&a, &b};
        auto get = [](size_t n) { return VirtualAlloc(nullptr, n, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE); };
        for (int i = 0; i < 2; ++i) {
            LnPc& p = *pcs[i];
            p.line = static_cast<Line*>(get(sizeof(Line))), p.wire = static_cast<LnPacket*>(get(sizeof(LnPacket) * kLnWire)), p.sent = static_cast<PackedMoment*>(get(sizeof(PackedMoment) * kMoments));
            for (int k = 0; k < 2; ++k) LsMake(&sets[i * 2 + k]), sets[i * 2 + k].set.streams = static_cast<Stream*>(get(sizeof(Stream) * kStreams));
            p.mine = sets[i * 2].set, p.his = sets[i * 2 + 1].set;
        }
        const LnNet awful = {"awful internet", 100, 100, 20, 5, 2, 2, 350};
        LnMeet(&a, &b, &awful, 4242);
        a.plays = b.plays = false;
        SetSkyTableAt(&a.line->mine, &tells.mine, &tells), SetSkyTableAt(&b.line->his, &hears.his, &hears);
        OpenTables(&a.line->mine), OpenTables(&b.line->his), ForgetTables(&a.line->mine, false), ForgetTables(&b.line->his, true);
        for (int pass = 0; pass < 3; ++pass) {
            const LONG64 at = LnClock(a, g_ln_now) * 10;
            const float last = 30.0f + 601.0f * static_cast<float>(pass);
            for (int c = 0; c < 64; ++c) {
                SkyRow& r = tells.mine.cell[c];
                r.used = true, r.at = at, r.what = 1, r.kind = static_cast<BYTE>((c + pass) % 14), r.dry = static_cast<BYTE>((c ^ pass) & 1), r.set = 0, r.start = r.pass = last, r.until = last + 18600.0f, r.chance = 0.25f;
                for (int k = 0; k < 32; ++k) r.piece[k] = static_cast<BYTE>((c * 7 + k * 3 + pass) & 3);
            }
            SkyNow& n = tells.mine.now;
            n = {}, n.used = true, n.at = at, n.what = 2, n.runs = 1, n.has = 1, n.hour = 14.0f + static_cast<float>(pass), n.speed = 30.857f, n.weather = last + 5.0f, n.last = last, n.next = last + 600.0f, n.day = 3, n.area = 300;
            n.cells = ~0ull;
            LnRun(&a, &b, 900);
        }
        for (int i = 0; i < 100 && (a.line->courier.oldest != a.line->courier.next || i < 4); ++i) LnRun(&a, &b, 100);
        bool same = hears.his.now.used && !memcmp(&hears.his.now.what, &tells.mine.now.what, 52);
        for (int c = 0; c < 64; ++c) same = same && hears.his.cell[c].used && !memcmp(&hears.his.cell[c].what, &tells.mine.cell[c].what, 52);
        LONG odds = 0;
        for (LONG v : hears.n.odd) odds += v;
        Check(same && !odds && !a.wrong && !b.wrong && a.line->mine.tables >= 16 && b.line->his.tables >= 16,
              "sky: over a line that loses, doubles, swaps, damages and cuts packets every row and the small entry arrive as the host has them");
        g_echo.freq = freq;
    }

    {
        SkSession(h, g, 14.0f, 14.0f - 30.0f / 3600.0f, 300, 300, 700);
        g_sk_line_count = 0, LogSkyOf(g.sky, SkHear);
        bool fits = g_sk_line_count == 6;
        for (int i = 0; i < g_sk_line_count; ++i) fits = fits && strlen(g_sk_lines[i]) < 1000 && !strstr(g_sk_lines[i], "0x") && !strchr(g_sk_lines[i], '%');
        int hh = 0, mm = 0, ss = 0;
        const char* said_at = strstr(g_sk_lines[0], "the host's day 3 ");
        const bool by_now = said_at && sscanf_s(said_at, "the host's day 3 %d:%d:%d by now", &hh, &mm, &ss) == 3 && strstr(said_at, " by now (runs at ") &&
                            fabsf(static_cast<float>(hh * 3600 + mm * 60 + ss) - Rd<float>(h.clock, 0x20) * 3600.0f) < 3.0f && SkLogged(g.sky, "self-check passed: 600 of 600 steps") &&
                            SkLogged(h.sky, "the host's is not followed on this PC");
        const bool says = SkLogged(g.sky, "this PC follows the host") && SkLogged(g.sky, "mine day 7 14:") && SkLogged(g.sky, "the host's day 3 14:") && SkLogged(g.sky, "apart ") && SkLogged(g.sky, "steered ") &&
                          SkLogged(g.sky, "set 0 times") && SkLogged(g.sky, "weather writing: on") && SkLogged(g.sky, "weather clock mine ") && SkLogged(g.sky, "rows taken from the host 64 in 1 steps") &&
                          SkLogged(g.sky, "sky threads: clock steps on the tick's thread 700, on another 0, without a tick before 0") && SkLogged(g.sky, "refused from the host 0:") &&
                          SkLogged(h.sky, "this PC is the host") && SkLogged(h.sky, "my sky told ");
        memset(static_cast<void*>(&g.sky.n), 0x7F, sizeof(g.sky.n)), g.sky.own_marks = 64, g.sky.apart = -43199.0f;
        g_sk_line_count = 0, LogSkyOf(g.sky, SkHear);
        bool long_fits = g_sk_line_count == 6;
        for (int i = 0; i < g_sk_line_count; ++i) long_fits = long_fits && strlen(g_sk_lines[i]) < 1000;
        SkSession(h, g, 14.0f, 14.0f, 300, 300, 3);
        h.in.two = false;
        SkTime(f60), SkFrame(h, f60);
        Check(fits && says && by_now && long_fits && SkLogged(h.sky, kIsRelease ? "no other PC" : "one-PC test"),
              "sky: every time the log is written it says in plain words what this PC has and what the host has, how far apart, what was steered and set, what was refused and why, the thread counters and whether weather is written; every line fits");
    }

    {
        static Tables his_tb, other_tb, mine_tb;
        SetTables(&his_tb, Played());
        SetTables(&other_tb, h.side.set);
        if (g_net.mine.shells) SetTables(&mine_tb, g_net.mine);
        const bool wired = his_tb.tables >= 19 && his_tb.table[15].first == reinterpret_cast<BYTE*>(&g_sky.his) && his_tb.table[15].with == &g_sky && other_tb.tables == 15 &&
                           (!g_net.mine.shells || (mine_tb.tables >= 19 && mine_tb.table[15].first == reinterpret_cast<BYTE*>(&g_sky.mine)));
        const bool two_was = g_two_pcs, apart_was = g_apart, open_was = g_pair.open;
        const PairRole role_was = g_pair.wire.pair.role;
        g_pair.open = false;
        g_two_pcs = false, g_apart = true, g_pair.wire.pair.role = PairRole::Join;
        const SkyIn one = SkyInNow(true);
        g_two_pcs = true, g_pair.wire.pair.role = PairRole::Join;
        const SkyIn join = SkyInNow(true);
        g_pair.wire.pair.role = PairRole::Host;
        const SkyIn host = SkyInNow(false);
        g_pair.wire.pair.role = PairRole::Alone;
        const SkyIn none = SkyInNow(true);
        g_two_pcs = two_was, g_apart = apart_was, g_pair.open = open_was, g_pair.wire.pair.role = role_was;
        Check(wired && one.tells && !one.guest && !one.two && one.world && join.guest && !join.tells && join.two && !join.open && host.tells && !host.guest && host.two && !host.world && !none.tells && !none.guest,
              "sky: the sky's table is the 16th of what I tell and of what he plays; only a PC that joins is a guest, only a host or the one-PC test tells its sky");
        static Tables short_tb;
        static Sky lone;
        SetTables(&short_tb, h.side.set);
        short_tb.tables = 14;
        InterlockedExchange(&g_event_count, 0);
        const LONG said = g_events_written;
        SetSkyTableAt(&short_tb, &lone.mine, &lone), SetSkyTableAt(&short_tb, &lone.his, &lone), SetSkyTableAt(&short_tb, nullptr, &lone);
        Check(short_tb.tables == 14 && SrSaid(said, "sky: its table could not be added") == 1 && SrSaid(said, "sky: ") == 1,
              "sky: when the sky's table cannot be added because the count of tables is not the one it expects, the log says so in plain words, once, instead of nothing");
    }

    {
        memcpy(static_cast<void*>(&g_sky), kept_sky, sizeof(Sky));
        const bool hooked = g_sky.on && img[kClockStep] == 0xE9 && img[kWeatherStep] == 0xE9;
        CloseSky();
        const bool bare = img[kClockStep] == 0x40 && img[kClockStep + 1] == 0x53 && img[kWeatherStep] == 0x48 && img[kWeatherStep + 1] == 0x8B;
        NearPage page;
        page.Allocate(img, 0x10000000);
        memset(static_cast<void*>(&g_sky), 0, sizeof(Sky));
        PrepareSky(page);
        const bool whole = g_sky.on && page.used == 128 && g_sky.clock.target == img + kClockStep && g_sky.weather.target == img + kWeatherStep;
        const uint32_t spots[] = {kClockStep + 3, kClockStep + 12, kWeatherStep + 1, kWeatherStep + 8, 0x71318A + 1, 0x71318F, 0x6EAC6D + 4, 0x6EAC81 + 3, 0x1EF2C60 + 1, 0x1EF2C7A + 1, 0x1EF3176 + 3,
                                  0x1EF255D + 3, 0x1EF3450 + 3, 0x1EF98EB + 17, 0x1EF2BB9 + 6, 0x1EF2C32 + 6, 0x1EF9FAA + 2, 0x1EF44B7 + 3, 0x1EF2C8C, 0x1EF2C89 + 1, 0x1EFB0EF + 12, 0x1EF2D74 + 3};
        int left = 0;
        for (uint32_t at : spots) {
            memset(static_cast<void*>(&g_sky), 0, sizeof(Sky)), page.used = 0;
            DWORD old;
            VirtualProtect(img + at, 1, PAGE_EXECUTE_READWRITE, &old);
            img[at] ^= 1;
            PrepareSky(page);
            if (!g_sky.on && page.used == 0 && !g_sky.clock.target) ++left;
            else printf("      (a changed byte at %X was not noticed)\n", at);
            img[at] ^= 1;
            VirtualProtect(img + at, 1, old, &old);
        }
        const bool says = SkLogged(g_sky, "OFF (BYTES DIFFER)");
        SkNewGame(h, 14.0f, 7, 300, 0, kSkCells);
        h.in.tells = true, h.sky.on = false;
        SkTime(f60), SkFrame(h, f60);
        const bool nothing = !h.sky.mine.now.used && h.clock_steps == 1 && h.weather_steps == 1;
        VirtualFree(page.mem, 0, MEM_RELEASE);
        memcpy(static_cast<void*>(&g_sky), kept_sky, sizeof(Sky)), OpenSky();
        Check(hooked && bare && whole && left == static_cast<int>(ARRAYSIZE(spots)) && says && nothing && img[kClockStep] == 0xE9 && img[kWeatherStep] == 0xE9,
              "sky: one byte of the game's code that differs, at any of the places the sky relies on: the sky stays off (the log says OFF (BYTES DIFFER)) and neither hook is placed");
    }

    for (int i = 0; i < 4; ++i) Put(img, globals[i], kept[i]);
    g_time_ahead = ahead, g_log_now = log_was;
}
