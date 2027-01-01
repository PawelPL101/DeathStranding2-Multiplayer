#pragma once

constexpr Id kRivers[] = {{0xE84770F213B1EFC6ull, 0x8519B6A3FAEF1FBEull}, {0x224C9C8EBF2B3A0Eull, 0x6653D3CC10F10596ull}, {0x7B494B59A9229526ull, 0xCFF83112FBC4AB95ull}, {0x4B459F69E002D3BCull, 0x4D7E88629D524887ull}};
struct QwRiver { alignas(16) BYTE control[0x40], what[0x40]; bool fact; };
struct QwWorld {
    alignas(16) BYTE m[0x3800];
    BYTE far_ones[3][0x50];
    BYTE near_what[3][0x80], far_what[3][0x80], other_what[0x80], place[7][0x40];
    BYTE water[0x40], list[4][0x28];
    QwRiver river[4];
    BYTE storm[0x80], storm_place[0x320];
    uint32_t dice;
    int begun, begun_far, river_steps, storm_steps;
    float told_strength, geyser_strength;
    Happens s;
};
static QwWorld* g_qw = nullptr;
static constexpr uint32_t kQwDice = 0x63C4DC0;
static float QwRoll(float from, float to) {
    const uint32_t was = Rd<uint32_t>(g_img, kQwDice), next = was * 0x19660D + 0x3C6EF35F, bits = was >> 9 | 0x3F800000;
    memcpy(g_img + kQwDice, &next, 4);
    float f;
    memcpy(&f, &bits, 4);
    return (to - from) * (f - 1.0f) + from;
}
static void QwNearSetup(BYTE* q, const Id*, uint8_t fore) {
    const BYTE* r = Rd<BYTE*>(q, 0x48);
    const float zero = 0, radius = Rd<float>(r, 0x2C), square = radius * radius;
    memcpy(q + 0x3C, &zero, 4), memcpy(q + 0x30, &radius, 4), memcpy(q + 0x34, &square, 4), memcpy(q + 0x38, r + 0x28, 4);
    float strength = QwRoll(Rd<float>(r, 0x30), Rd<float>(r, 0x34));
    memcpy(q + 8, Rd<BYTE*>(r, 0x20) + 0x20, 24), q[0x44] = fore, memcpy(q + 0x20, r + 0x10, 16);
    if (fore) memcpy(q + 0x38, r + 0x54, 4), strength = QwRoll(Rd<float>(r, 0x58), Rd<float>(r, 0x5C));
    memcpy(q + 0x40, &strength, 4);
    g_qw->geyser_strength = strength;
}
static void QwTell(BYTE* q) { ++(q == g_qw->m + 0x3590 ? g_qw->begun : g_qw->begun_far), g_qw->told_strength = Rd<float>(q, 0x40); }
static bool QwFact(const BYTE* fact, void*) { return *fact != 0; }
static void QwStormSteps(BYTE* c, void* message) {
    const BYTE* p = Rd<BYTE*>(c, 0x50);
    if (!p) return;
    float t = Rd<float>(c, 0x58);
    if (const BYTE* fact = Rd<BYTE*>(p, 0xF0)) t = Rd<float>(fact, 0);
    else if (t += Rd<float>(message, 0x1C), t > Rd<float>(p, 0xA0) - Rd<float>(p, 0x9C) / 2) t = -(Rd<float>(p, 0x9C) + Rd<float>(p, 0x98)) / 2;
    memcpy(c + 0x58, &t, 4), ++g_qw->storm_steps;
}
static void QwF(void* p, size_t off, float v) { memcpy(static_cast<BYTE*>(p) + off, &v, 4); }
static void QwWhat(QwWorld& w, BYTE* r, int place, const Id& id, const Id& far_id, float lasts, float radius, float from, float to) {
    memcpy(r + 0x10, &id, 16), memcpy(r + 0x60, &far_id, 16), Put(r, 0x20, reinterpret_cast<uint64_t>(w.place[place])), QwF(r, 0x28, lasts), QwF(r, 0x2C, radius), QwF(r, 0x30, from), QwF(r, 0x34, to);
    QwF(r, 0x54, 4), QwF(r, 0x58, 1), QwF(r, 0x5C, 2);
    PutD(w.place[place], 0x20, 1000 + place * 500), PutD(w.place[place], 0x28, -200), PutD(w.place[place], 0x30, 50);
}
static const Id kQwMission = {0x1234567812345678ull, 0x9ABCDEF09ABCDEF0ull};
static void QwLoad(QwWorld& w, BYTE* what) { Put(w.m, 0x3590 + 0x48, reinterpret_cast<uint64_t>(what)), Put(w.m, 0x3628, reinterpret_cast<uint64_t>(what)); }
static void QwFresh(QwWorld& w, uint32_t dice, float storm_at) {
    memset(static_cast<void*>(&w), 0, sizeof(w));
    w.dice = dice;
    Put(w.m, 0x3590, reinterpret_cast<uint64_t>(g_img + 0x339C0D0));
    const int fars = 3, waters = 4;
    memcpy(w.m + 0x3630, &fars, 4), Put(w.m, 0x3638, reinterpret_cast<uint64_t>(w.far_ones));
    const int of[3] = {0, 1, 3};
    for (int i = 0; i < 3; ++i) {
        QwWhat(w, w.far_what[i], i, kQuakes[of[i]].far_one, {}, 10, 450, 4, 9), QwWhat(w, w.near_what[i], 3 + i, i < 2 ? kQuakes[of[i]].near_one : kQuakes[4].near_one, kQuakes[i < 2 ? of[i] : 4].far_one, 13, 450, 4, 9);
        Put(w.far_ones[i], 0, reinterpret_cast<uint64_t>(g_img + 0x339BD88)), Put(w.far_ones[i], 0x48, reinterpret_cast<uint64_t>(w.far_what[i]));
    }
    QwWhat(w, w.other_what, 6, kQwMission, {}, 10, 100, 3, 3);
    memcpy(w.water + 0x18, &waters, 4), Put(w.water, 0x20, reinterpret_cast<uint64_t>(w.list));
    static uint64_t table[8];
    table[4] = reinterpret_cast<uint64_t>(g_img + kRiverAsks);
    for (int i = 0; i < 4; ++i) {
        const Id id = i == 2 ? kQwMission : kRivers[i];
        Put(w.river[i].control, 0, reinterpret_cast<uint64_t>(table)), memcpy(w.river[i].control + 0x10, &id, 16), Put(w.river[i].control, 0x20, reinterpret_cast<uint64_t>(&w.river[i].fact));
        Put(w.river[i].what, 0x30, reinterpret_cast<uint64_t>(w.river[i].control)), Put(w.list[i], 0x20, reinterpret_cast<uint64_t>(w.river[i].what)), w.list[i][0] = i < 3, QwF(w.list[i], 8, 2);
    }
    const Id storm = {77, 88};
    memcpy(w.storm_place + 0x10, &storm, 16), QwF(w.storm_place, 0x98, 60), QwF(w.storm_place, 0x9C, 200), QwF(w.storm_place, 0xA0, 1000);
    Put(w.storm, 0x50, reinterpret_cast<uint64_t>(w.storm_place)), QwF(w.storm, 0x58, storm_at);
}
static void QwUse(QwWorld& w) {
    if (g_qw) g_qw->dice = Rd<uint32_t>(g_img, kQwDice);
    g_qw = &w, g_happens_now = &w.s;
    memcpy(g_img + kQwDice, &w.dice, 4);
    SetGlobal(kGimmicks, w.m), SetGlobal(kWaterLevels, w.water);
}
static bool QwRuns(const BYTE* q) { return Rd<float>(q, 0x38) != 0 && Rd<float>(q, 0x38) > Rd<float>(q, 0x3C); }
static void QwGame(QwWorld& w, float dt) {
    QwUse(w);
    BYTE* const all[] = {w.m + 0x3590, w.far_ones[0], w.far_ones[1], w.far_ones[2]};
    for (BYTE* q : all)
        if (QwRuns(q)) {
            QwF(q, 0x3C, Rd<float>(q, 0x3C) + dt);
            if (!QwRuns(q)) QwF(q, 0x38, 0), QwF(q, 0x3C, 0);
        }
    for (auto& e : w.list) {
        if (!e[0]) continue;
        BYTE* const control = Rd<BYTE*>(Rd<BYTE*>(e, 0x20), 0x30);
        const bool yes = reinterpret_cast<uint8_t (*)(BYTE*)>(Rd<uint64_t>(Rd<BYTE*>(control, 0), 0x20))(control) != 0;
        const float length = Rd<float>(e, 8);
        if (e[1] == 0 && yes) e[1] = 1, QwF(e, 0x14, dt);
        else if (e[1] == 2 && !yes) e[1] = 3, QwF(e, 0x18, dt);
        else if (e[1] == 1) QwF(e, 0x14, Rd<float>(e, 0x14) + dt);
        else if (e[1] == 3) QwF(e, 0x18, Rd<float>(e, 0x18) + dt);
        if (Rd<float>(e, 0x14) > length) e[1] = 2, QwF(e, 0x14, length), QwF(e, 0x18, 0);
        if (Rd<float>(e, 0x18) > length) e[1] = 0, QwF(e, 0x14, 0), QwF(e, 0x18, 0);
        ++w.river_steps;
    }
    BYTE message[0x20] = {};
    QwF(message, 0x1C, dt);
    Call<void>(kStormStep, static_cast<BYTE*>(w.storm), static_cast<void*>(message));
}
static void QwNear(QwWorld& w, const Id& id, bool fore = false) { QwUse(w), Call<void>(kQuakeStart, &id, fore); }
static void QwFar(QwWorld& w, const Id& id) { QwUse(w), Call<void>(kQuakeStartFar, &id); }
static BYTE* QwQuake(QwWorld& w) { return w.m + 0x3590; }
static char g_qw_log[4][1200];
static int g_qw_logs = 0;
static void QwHear(const char* f, ...) {
    va_list a;
    va_start(a, f);
    if (g_qw_logs < 4) _vsnprintf_s(g_qw_log[g_qw_logs++], sizeof(g_qw_log[0]), _TRUNCATE, f, a);
    va_end(a);
}

static void QuakesRehearsal(BYTE* img) {
    Check(g_happens.on && img[kNearStart] == 0xE9 && img[kRiverAsks] == 0xE9, "world events: the game's code for quakes, rivers and storms is as read, and all seven hooks are placed");
    {
        static BYTE kept[sizeof(Happens)];
        CloseHappens();
        memcpy(kept, static_cast<void*>(&g_happens), sizeof(kept));
        NearPage page;
        page.Allocate(img, 0x10000000);
        PrepareHappens(page);
        bool off = g_happens.on && page.used == 7 * 64;
        for (uint32_t at : {kNearStart + 3, kNearSetup + 4, 0x1E25E56u, 0x1E25E82u, 0x1E25EBEu, 0x1E25ED5u, 0x1E25F32u, kFarStart + 8, kFarSetup + 3, 0x1E25BF8u, kQuakeStart + 4, 0x1EB0317u, 0x1EB0360u, kQuakeStartFar + 5, 0x1EA3C74u,
                            0x1EA3C80u, 0x1EA3CE5u, 0x1E0F939u, kStormStep + 13, 0x1E79508u, 0x1E79519u, 0x1E79526u, kRiverAsks + 8, 0x1F1CC02u, 0x1F1CC13u, 0x1F1CC17u, 0x1F1CC50u, 0x1F1CC65u, 0x1F1CC6Eu, 0x339C0D8u, 0x339BDB0u}) {
            DWORD old;
            page.used = 0, VirtualProtect(img + at, 1, PAGE_EXECUTE_READWRITE, &old), img[at] ^= 1;
            PrepareHappens(page);
            if (g_happens.on || page.used) off = false, printf("      (a changed byte at %X was not noticed)\n", at);
            img[at] ^= 1, VirtualProtect(img + at, 1, old, &old);
        }
        g_qw_logs = 0, LogHappensOf(g_happens, QwHear);
        off = off && strstr(g_qw_log[0], "OFF (BYTES DIFFER)");
        VirtualFree(page.mem, 0, MEM_RELEASE);
        memcpy(static_cast<void*>(&g_happens), kept, sizeof(kept)), OpenHappens();
        Check(off && g_happens.on && img[kFarSetup] == 0xE9, "world events: one byte that differs, at any place the mod relies on, and only this part stays off, no hook placed");
    }

    const struct { uint32_t at; const void* fn; } locks[] = {{0x2C17418, reinterpret_cast<const void*>(&TryAcquireSRWLockShared)}, {0x2C173D8, reinterpret_cast<const void*>(&AcquireSRWLockShared)},
                                                            {0x2C173E0, reinterpret_cast<const void*>(&ReleaseSRWLockShared)}};
    BYTE kept_locks[3][8], kept_globals[2][8], kept_code[2][14], kept_dice[4];
    for (int i = 0; i < 3; ++i) memcpy(kept_locks[i], img + locks[i].at, 8), SetGlobal(locks[i].at, locks[i].fn);
    memcpy(kept_globals[0], img + kGimmicks, 8), memcpy(kept_globals[1], img + kWaterLevels, 8), memcpy(kept_dice, img + kQwDice, 4);
    memcpy(kept_code[0], img + 0x1E27070, 14), memcpy(kept_code[1], img + 0x2287C80, 14);
    StandIn(0x1E27070, reinterpret_cast<const void*>(&QwTell)), StandIn(0x2287C80, reinterpret_cast<const void*>(&QwFact));
    void* const kept_near = g_happens.near_setup.call_original; void* const kept_storm = g_happens.storm.call_original;
    g_happens.near_setup.call_original = reinterpret_cast<void*>(&QwNearSetup), g_happens.storm.call_original = reinterpret_cast<void*>(&QwStormSteps);
    const LONG64 ahead = g_time_ahead;

    static QwWorld h, g;
    static Tables out, in;
    static Courier way, back;
    bool open = true, sound = true, wired = true, lossy = true;
    uint32_t h_area = 200, g_area = 200, h_bits = kWordHere, g_bits = kWordHere;
    bool two = true, leaving = false, ticks = true;
    const auto meet = [&] {
        out = {}, in = {};
        out.tables = in.tables = 1;
        static BYTE empty[8];
        for (Tables* t : {&out, &in}) t->table[0].first = empty, t->table[0].stride = 8, t->table[0].slots = 1, t->table[0].live = [](const Table&, const BYTE*, int, uint64_t* key) { return *key = 0, false; };
        SetHappenTableAt(&out, h.s.mine, &h.s), SetHappenTableAt(&in, g.s.his, &g.s);
        wired = wired && OpenTables(&out) && OpenTables(&in) && out.tables == 25 && in.tables == 25;
        OpenCourier(&way), OpenCourier(&back), ForgetCourier(&way), ForgetCourier(&back);
    };
    const auto start_over = [&](uint32_t dice_h, uint32_t dice_g) {
        QwFresh(h, dice_h, 100), QwFresh(g, dice_g, 400), g_qw = nullptr;
        open = true, lossy = true, two = true, leaving = false, ticks = true, h_area = g_area = 200, h_bits = g_bits = kWordHere;
        meet();
    };
    const auto step_of = [&](QwWorld& w, bool guest) {
        QwUse(w);
        SkyIn n = {};
        n.two = two, n.guest = guest && two, n.tells = !guest, n.open = open, n.world = true, n.qpc = Now(), n.micro = ToMicro(n.qpc), n.his_at = n.micro - 20000;
        n.mine = guest ? g_area | g_bits : h_area | h_bits, n.his = guest ? h_area | h_bits : g_area | g_bits;
        Guarded(&w.s.dead, "world events", [&] { HappenStep(w.s, HappenInOf(n, guest && leaving)); });
    };
    const auto run = [&](int steps) {
        for (int i = 0; i < steps; ++i) {
            g_time_ahead += g_echo.freq / 60;
            if (!(h_bits & kWordStands)) QwGame(h, 1.0f / 60);
            if (!(g_bits & kWordStands)) QwGame(g, 1.0f / 60);
            step_of(h, false);
            if (open) {
                SendTables(&out, &way);
                static BYTE packet[4096];
                int n = PutParcels(&way, Now(), g_echo.freq / 20, packet, sizeof(packet));
                if (!lossy || PkAny() >> 9 & 3) sound = GetParcels(&back, packet, n, false, true) >= 0 && sound;
                while (const Parcel* p = NextParcel(&back)) sound = TakeParcel(&in, p->data, p->bytes, 0) && sound, Opened(&back);
                n = PutParcels(&back, Now(), g_echo.freq / 20, packet, sizeof(packet)), GetParcels(&way, packet, n, true, false);
            }
            if (ticks) step_of(g, true);
        }
    };
    const auto quiet_line = [&] { h.s.lock = g.s.lock = SRWLOCK_INIT; };
    quiet_line();

    start_over(1, 99);
    QwLoad(h, h.near_what[0]), QwLoad(g, g.near_what[0]);
    run(60);
    const float dice_says = [&] { QwUse(h); const uint32_t keep = Rd<uint32_t>(img, kQwDice); const float v = QwRoll(4, 9); memcpy(img + kQwDice, &keep, 4); return v; }();
    QwNear(h, kQuakes[0].near_one);
    int late = 0;
    for (; late < 60 && !QwRuns(QwQuake(g)); ++late) run(1);
    const BYTE *hq = QwQuake(h), *gq = QwQuake(g);
    const float strong = Rd<float>(hq, 0x40);
    Check(QwRuns(gq) && late <= 20 && !memcmp(hq + 8, gq + 8, 24) && !memcmp(hq + 0x30, gq + 0x30, 12) && g.begun == 1 && !g.begun_far && g.s.n.started_near == 1 && sound && wired,
          "world events: a quake that begins by itself at the host's begins at the guest's within a third of a second, over a line that loses one packet in four: the same one, place, reach and length");
    Check(Rd<float>(gq, 0x40) == strong && g.told_strength == strong && g.geyser_strength == strong && Rd<float>(g.near_what[0], 0x30) == 4 && Rd<float>(g.near_what[0], 0x34) == 9 && g.s.n.strength_put == 1,
          "world events: it is as strong as the host's, also for what the game decides inside its setup; the numbers the game rolls between are as they were afterwards");
    Check(strong == dice_says && h.begun == 1 && !h.s.n.strength_put && !h.s.n.held, "world events: at the host's it is exactly the quake his own game rolled: nothing of his is changed");
    int over_h = 0, over_g = 0;
    for (int i = 1; i <= 900; ++i) {
        run(1);
        if (!over_h && !QwRuns(hq)) over_h = i;
        if (!over_g && !QwRuns(gq)) over_g = i;
    }
    Check(over_h && over_g && abs(over_h - over_g) <= 21 && g.begun == 1, "world events: it ends for both at the same time, and is not begun a second time");
    run(900);
    int left = 0;
    for (const Happening& x : h.s.mine) left += x.state && x.kind <= kHappensFar;
    for (const Happening& x : g.s.his) left += x.state && x.kind <= kHappensFar;
    Check(!left, "world events: ten seconds after its end it is taken out of the lists of both");
    QwNear(h, kQuakes[0].near_one, true), run(20);
    Check(QwRuns(gq) && gq[0x44] == 1 && Rd<float>(gq, 0x40) == Rd<float>(hq, 0x40) && Rd<float>(gq, 0x40) <= 2 && Rd<float>(gq, 0x38) == 4 && Rd<float>(g.near_what[0], 0x58) == 1 && Rd<float>(g.near_what[0], 0x5C) == 2,
          "world events: a foreshock begins as a foreshock there, as strong and as long as the host's");

    start_over(5, 7), QwLoad(h, h.near_what[0]), run(30);
    QwNear(h, kQuakes[0].near_one), run(20);
    Check(!g.begun && g.begun_far == 1 && QwRuns(g.far_ones[0]) && Rd<float>(g.far_ones[0], 0x40) == Rd<float>(hq, 0x40) && g.s.n.started_far == 1 && Rd<float>(g.far_what[0], 0x34) == 9,
          "world events: a guest too far away to have it loaded gets the distant form of the same quake, as strong");
    start_over(5, 7), QwLoad(g, g.near_what[1]), run(30);
    QwFar(h, kQuakes[1].far_one), run(20);
    Check(h.begun_far == 1 && g.begun == 1 && !g.begun_far && Rd<float>(QwQuake(g), 0x40) == Rd<float>(h.far_ones[1], 0x40), "world events: a guest who stands where the host's distant quake is gets the near one");
    QwLoad(h, h.near_what[2]), run(1000), QwNear(h, kQuakes[4].near_one), run(20);
    Check(h.begun == 1 && g.begun == 1 && !g.begun_far && g.s.n.not_loaded == 1, "world events: one of which the guest has neither form loaded is left out, and counted");

    start_over(11, 12), QwLoad(g, g.near_what[0]), run(30);
    QwNear(g, kQuakes[0].near_one), QwFar(g, kQuakes[1].far_one), run(5);
    Check(!g.begun && !g.begun_far && !QwRuns(QwQuake(g)) && !QwRuns(g.far_ones[1]) && g.s.n.held == 2 && !g.s.n.own_near, "world events: while the guest follows the host, his own near and distant quakes do not begin, and are counted");
    QwNear(h, kQuakes[0].near_one);
    Check(!h.begun, "world events: (the pretend host has nothing loaded: his game begins nothing)");
    QwLoad(h, h.near_what[0]), QwNear(h, kQuakes[0].near_one);
    Check(h.begun == 1 && !h.s.n.held, "world events: the host's own are never held back");
    start_over(21, 22), QwLoad(h, h.other_what), QwLoad(g, g.other_what), run(30);
    QwNear(h, kQwMission), run(30);
    const bool untold = h.begun == 1 && !g.begun && !h.s.n.told && h.s.n.scripted == 1;
    QwNear(g, kQwMission), run(5);
    const bool passes = g.begun == 1 && !g.s.n.held && g.s.n.scripted == 1;
    run(700), QwUse(g), Call<void>(0x1E0F790, static_cast<BYTE*>(g.m), &kQwMission, false), run(5);
    Check(untold && passes && g.begun == 2 && !g.s.n.held, "world events: a mission's quake and a BT catcher's are neither told nor held back, on either PC");
    start_over(23, 24), QwLoad(g, g.near_what[0]), QwLoad(h, h.near_what[0]), run(30);
    QwNear(g, kQwMission), run(5);
    Check(g.begun == 1 && !g.s.n.held, "world events: something else that asks while the area's quake is loaded is let through");

    const auto alone = [&](const char* what) {
        QwNear(g, kQuakes[0].near_one), QwNear(h, kQuakes[0].near_one), run(20);
        const bool ok = g.begun == 1 && !g.s.n.held && !g.s.n.started_near && !g.s.n.started_far && !g.s.n.strength_put;
        if (!ok) printf("      (%s: begun %d, held %d, started %d)\n", what, g.begun, g.s.n.held, g.s.n.started_near);
        return ok;
    };
    bool by_itself = true;
    for (int k = 0; k < 8; ++k) {
        start_over(31, 32), QwLoad(h, h.near_what[0]), QwLoad(g, g.near_what[0]), run(30);
        const char* const names[] = {"another area", "no line", "host in a scene", "me in a scene", "host changes region", "host loads", "disconnect saves", "a place with its own time"};
        if (k == 0) g_area = 100;
        if (k == 1) open = false;
        if (k == 2) h_bits |= kWordScene;
        if (k == 3) g_bits |= kWordScene;
        if (k == 4) h_bits |= kWordMoving;
        if (k == 5) h_bits |= kWordNoSteps;
        if (k == 6) leaving = true;
        if (k == 7) h_area = g_area = 500;
        run(2), by_itself = alone(names[k]) && by_itself;
    }
    Check(by_itself, "world events: in another area, without a line, with either in a scene, moving or loading, while Disconnect saves: his own quakes begin as ever, the host's do not");
    start_over(31, 32), QwLoad(g, g.near_what[0]), run(30), ticks = false;
    run(40), QwNear(g, kQuakes[0].near_one);
    Check(g.begun == 1, "world events: when the mod's own step stops (he loads), nothing is held back half a second later");
    ticks = true, run(700), QwNear(g, kQuakes[0].near_one), run(2);
    Check(g.begun == 1 && g.s.n.held == 1, "world events: and when he is back, the host decides again");

    start_over(41, 42), QwLoad(h, h.near_what[0]), QwLoad(g, g.near_what[0]), open = false, run(10);
    QwNear(h, kQuakes[0].near_one), run(300), open = true, run(60);
    Check(!g.begun && g.s.n.late == 1, "world events: a guest who comes in the middle of a quake does not get it from its beginning");
    start_over(43, 44), QwLoad(h, h.near_what[0]), QwLoad(g, g.near_what[0]), run(30), g_bits |= kWordStands;
    QwNear(h, kQuakes[0].near_one), run(60);
    const bool waits = !g.begun && !g.begun_far;
    g_bits &= ~kWordStands, run(2);
    Check(waits && g.begun == 1, "world events: nothing is begun in a pause; a short one, and it begins right after");
    start_over(45, 46), QwLoad(h, h.near_what[0]), QwLoad(g, g.near_what[0]), run(30), g_bits |= kWordStands;
    QwNear(h, kQuakes[0].near_one), run(240), g_bits &= ~kWordStands, run(10);
    Check(!g.begun && g.s.n.late == 1, "world events: after a longer pause it is left out");
    start_over(47, 48), QwLoad(h, h.near_what[0]), QwLoad(g, g.near_what[0]), run(30);
    QwNear(h, kQuakes[0].near_one), run(20);
    ForgetTables(&in, true), meet();
    QwF(QwQuake(g), 0x38, 0), run(40);
    Check(g.begun == 1 && g.s.n.twice == 1, "world events: the line starts over and tells the same quake again: it is not begun twice");
    start_over(49, 50), QwLoad(g, g.other_what), QwLoad(h, h.near_what[0]), run(30);
    QwFar(g, kQuakes[3].far_one), run(1);
    const int held_far = g.s.n.held;
    QwLoad(g, g.near_what[0]), QwNear(g, kQwMission);
    QwNear(h, kQuakes[0].near_one), run(20);
    Check(held_far == 1 && g.begun == 1 && !g.s.n.started_near && g.s.n.refused_by_game == 1, "world events: while another one runs there, the game's own rule holds: it does not begin a second, and the log says so");

    start_over(51, 52), QwLoad(h, h.near_what[0]), QwLoad(g, g.near_what[0]), QwF(h.near_what[0], 0x30, 15), QwF(h.near_what[0], 0x34, 15), run(30);
    QwNear(h, kQuakes[0].near_one), run(20);
    Check(g.begun == 1 && g.s.n.strength_odd == 1 && Rd<float>(QwQuake(g), 0x40) <= 9 && Rd<float>(QwQuake(g), 0x40) >= 4, "world events: a strength outside of what this quake can have is not taken: his own game rolls it");
    start_over(53, 54), run(5);
    for (Happening& x : h.s.mine)
        if (!x.state) x.state = 2, x.kind = kHappensRiver, x.id = {1, 1};
    QwFar(h, kQuakes[1].far_one), step_of(h, false);
    Check(h.begun_far == 1 && h.s.n.no_room >= 1 && !h.s.n.told && !h.s.dead, "world events: no place left in the list: that quake is not told, it is counted, and the host's game goes on");
    start_over(55, 56), QwUse(h);
    for (int i = 0; i < 20; ++i) QuakeSeen(h.s, QwQuake(h), kQwMission, false, false, false, false);
    Check(h.s.freshes == kFreshQuakes && h.s.n.lost == 4, "world events: more at once than the hooks can remember: counted as lost, nothing is written past the end");

    start_over(61, 62), run(30);
    g.river[1].fact = true, h.river[0].fact = h.river[2].fact = true, run(180);
    const bool rises = h.list[0][1] == 2 && g.list[0][1] >= 1 && g.list[0][1] <= 2, stays = g.list[1][1] == 0, every = g.list[2][1] == 2 && h.list[2][1] == 2;
    Check(rises && stays && !g.river[0].fact && g.river[1].fact, "world events: a river rises for the guest when it does for the host, and not when only his own game says so; his facts stay as they are");
    Check(every && g.s.n.river_other > 0 && h.s.n.river_other == 0 && h.s.n.rivers_told == 3, "world events: every water of the game's own list is the host's, whatever its number; the host's answers are his game's own");
    h_bits |= kWordStands, run(120);
    Check(g.list[0][1] == 2, "world events: while the host stands in a pause the river stays as it is");
    h_bits &= ~kWordStands, h.river[0].fact = false, run(200);
    Check(h.list[0][1] == 0 && g.list[0][1] == 0, "world events: and it falls again with the host's");
    h.river[0].fact = true, run(60), open = false, run(200);
    Check(g.list[0][1] == 0 && g.list[1][1] == 2 && h.list[0][1] == 2, "world events: without a line his rivers go where his own game says");
    QwUse(g);
    BYTE stranger[0x40];
    memcpy(stranger, g.river[1].control, 0x40), open = true, run(5), QwUse(g);
    const auto asks = [&](BYTE* c) { return reinterpret_cast<uint8_t (*)(BYTE*)>(img + kRiverAsks)(c) != 0; };
    Check(asks(stranger) && !asks(g.river[1].control), "world events: the same code asked for something that is no water of the game's own list: its own answer");

    start_over(71, 72), run(120);
    Check(fabsf(Rd<float>(h.storm, 0x58) - Rd<float>(g.storm, 0x58)) < 0.6f && fabsf(Rd<float>(h.storm, 0x58) - 102) < 0.2f && g.s.n.storms_set >= 1 && g.s.n.storms_set < 6 && !h.s.n.storms_set,
          "world events: a sandstorm that runs by a cycle is at the same place for both: the guest's time is set to the host's, not in every step, and the host's is his own");
    QwF(h.storm, 0x58, 899.5f), run(120);
    Check(Rd<float>(h.storm, 0x58) < 0 && fabsf(Rd<float>(h.storm, 0x58) - Rd<float>(g.storm, 0x58)) < 0.6f, "world events: and when the cycle begins again at the host's, it does at the guest's");
    h_area = 100, run(2), QwF(g.storm, 0x58, 500), run(60);
    Check(fabsf(Rd<float>(g.storm, 0x58) - 501) < 0.1f, "world events: in another area his storm goes on by itself");
    start_over(73, 74);
    static float day[2];
    day[0] = 300, day[1] = 340, Put(h.storm_place, 0xF0, reinterpret_cast<uint64_t>(&day[0])), Put(g.storm_place, 0xF0, reinterpret_cast<uint64_t>(&day[1])), run(120);
    Check(Rd<float>(g.storm, 0x58) == 340 && !g.s.n.storms_set && g.s.n.storms_by_fact == 1 && g.s.n.storm_apart > 39 && g.s.n.storm_apart < 41, "world events: a storm that follows a fact (the time of day, a script) is never written, only compared");
    start_over(77, 78), Put(g.storm_place, 0xF0, reinterpret_cast<uint64_t>(&day[1])), run(60);
    QwUse(g), QwF(g.storm, 0x58, 340), HappensFollowed(g.s) ? run(1) : run(0);
    Check(Rd<float>(g.storm, 0x58) == 340 && !g.s.n.storms_set, "world events: nor when only the guest's own storm follows a fact and the host's runs by the cycle");
    start_over(75, 76), QwF(g.storm_place, 0xA0, 600), QwF(h.storm, 0x58, 700), run(30);
    Check(!g.s.n.storms_set && fabsf(Rd<float>(g.storm, 0x58) - 400.5f) < 0.1f, "world events: a time that this storm cannot have is not taken");

    start_over(81, 82), two = false, QwLoad(g, g.near_what[0]), run(30);
    QwNear(g, kQuakes[0].near_one), h.river[0].fact = true, run(30);
    Check(g.begun == 1 && !g.s.n.held && !g.s.n.storms_set && !g.list[0][1] && fabsf(Rd<float>(g.storm, 0x58) - 401) < 0.1f, "world events: with one PC nothing of the game is changed");

    start_over(63, 64), QwF(h.list[0], 8, 60), QwF(g.list[0], 8, 60), h.list[0][1] = 1, QwF(h.list[0], 0x14, 30), g.list[0][1] = 3, QwF(g.list[0], 0x14, 60), QwF(g.list[0], 0x18, 5), h.river[0].fact = true, run(60);
    Check(h.list[0][1] == 1 && g.list[0][1] == 1 && fabsf(Rd<float>(h.list[0], 0x14) - Rd<float>(g.list[0], 0x14)) < 1.6f && !Rd<float>(g.list[0], 0x18) && g.s.n.river_set == 1 && !h.s.n.river_set, "world events: his water is as high as the host's, put there once, and the host's is never touched");

    {
        Happening q = {};
        q.at = Now(), q.id = kQuakes[0].near_one, q.kind = kHappensNear, q.strength = 5, q.lasts = 13, q.radius = 450, q.area = 200;
        Happening r = q, d = q;
        r.kind = kHappensRiver, r.id = kRivers[2], r.strength = r.lasts = r.radius = 0, d.kind = kHappensStorm, d.id = {77, 88}, d.value = -100;
        const bool good = GoodHappening(q) && GoodHappening(r) && GoodHappening(d);
        int through = 0, tried = 0;
        const auto bad = [&](Happening x, auto change) { change(x), ++tried, through += GoodHappening(x); };
        bad(q, [](Happening& x) { x.kind = 0; }), bad(q, [](Happening& x) { x.kind = 5; }), bad(q, [](Happening& x) { x.id = kQwMission; }), bad(q, [](Happening& x) { x.kind = kHappensFar; }), bad(q, [](Happening& x) { x.on = 2; });
        bad(q, [](Happening& x) { x.strength = NAN; }), bad(q, [](Happening& x) { x.strength = 21; }), bad(q, [](Happening& x) { x.strength = 0; }), bad(q, [](Happening& x) { x.lasts = 601; }), bad(q, [](Happening& x) { x.radius = -1; });
        bad(q, [](Happening& x) { x.middle[1] = NAN; }), bad(q, [](Happening& x) { x.middle[2] = 1e6; }), bad(q, [](Happening& x) { x.at = 0; }), bad(q, [](Happening& x) { x.area = kNoArea; }), bad(q, [](Happening& x) { x.zero[3] = 1; });
        bad(r, [](Happening& x) { x.id = {}; }), bad(r, [](Happening& x) { x.number = 4; }), bad(r, [](Happening& x) { x.value = INFINITY; }), bad(d, [](Happening& x) { x.id = {}; }), bad(d, [](Happening& x) { x.value = NAN; }), bad(d, [](Happening& x) { x.lasts = -1; });
        Check(good && !through && tried == 21, "world events: a kind, id, strength, length, reach, place, time or area that makes no sense is refused");
        start_over(91, 92), run(10);
        Happening& e = h.s.mine[kHappens - 1];
        e = q, e.id = kQwMission, e.state = 2, e.at = Now(), run(30);
        Check(g.s.n.refused >= 1 && !g.begun && !g.begun_far && !g.s.dead, "world events: a host that names a mission's quake gets nothing started");
    }

    start_over(93, 94), run(5), g.river[0].fact = true, QwUse(g);
    Put(g.water, 0x20, 0x10);
    const bool answers = asks(g.river[0].control);
    Put(g.water, 0x20, reinterpret_cast<uint64_t>(g.list));
    Check(answers && g.s.dead_rivers && asks(g.river[0].control) && !g.s.dead, "world events: a fault while a river is looked at: the game gets its own answer, only the rivers go off");
    QwLoad(g, g.near_what[0]), QwLoad(h, h.near_what[0]), QwNear(h, kQuakes[0].near_one), run(20);
    const bool still_quakes = g.begun == 1;
    run(1000), Put(g.m, 0x3628, 0x10), QwNear(h, kQuakes[0].near_one), run(20), QwLoad(g, g.near_what[0]), QwNear(g, kQuakes[0].near_one);
    Check(still_quakes && g.s.dead && !g.s.asking && g.begun == 2, "world events: a fault while a quake of the host's is looked at: that part goes off, and his own quakes begin as ever");

    g_qw_logs = 0, LogHappensOf(g.s, QwHear);
    memset(static_cast<void*>(&g.s.n), 0x7F, sizeof(g.s.n)), g.s.n.latest = 3, g.s.n.storm_apart = 999.9f, LogHappensOf(g.s, QwHear);
    bool fits = g_qw_logs == 4 && strstr(g_qw_log[0], "OFF AFTER A FAULT") && strstr(g_qw_log[0], "started near 1") && strstr(g_qw_log[1], "rivers OFF AFTER A FAULT here ");
    for (auto& l : g_qw_log) fits = fits && strlen(l) < 1000 && !strchr(l, '%') && !strstr(l, "0x");
    Check(fits, "world events: the log says in plain words what began, what was held back, told, started and left out, and fits its line");
    {
        static Tables his_tb, mine_tb, full;
        SetTables(&his_tb, Played());
        if (g_net.mine.shells) SetTables(&mine_tb, g_net.mine);
        full.tables = 26;
        static Happens lone;
        InterlockedExchange(&g_event_count, 0);
        SetHappenTableAt(&full, lone.his, &lone);
        Check(his_tb.tables >= 25 && his_tb.table[24].first == reinterpret_cast<BYTE*>(g_happens.his) && his_tb.table[24].with == &g_happens && OpenTables(&his_tb) &&
                  (!g_net.mine.shells || (mine_tb.tables >= 25 && mine_tb.table[24].first == reinterpret_cast<BYTE*>(g_happens.mine))) && full.tables == 26 && lone.no_table,
              "world events: their list is number 24 of what I tell and of what he plays; the free numbers before it do not stop the line; too many lists are said in the log");
    }

    g_happens.near_setup.call_original = kept_near, g_happens.storm.call_original = kept_storm, g_happens_now = &g_happens, g_qw = nullptr;
    PutBack(img + 0x1E27070, kept_code[0], 14), PutBack(img + 0x2287C80, kept_code[1], 14), memcpy(img + kQwDice, kept_dice, 4);
    for (int i = 0; i < 3; ++i) SetGlobal(locks[i].at, Rd<void*>(kept_locks[i], 0));
    SetGlobal(kGimmicks, Rd<void*>(kept_globals[0], 0)), SetGlobal(kWaterLevels, Rd<void*>(kept_globals[1], 0));
    g_time_ahead = ahead, InterlockedExchange(&g_event_left_out, 0);
}
