#pragma once

struct Route {
    LONG64 t;
    double x = 0, y = 0, z = 0, turn = 0, speed = 0;
    double sx[4000], sy[4000], sz[4000];
    LONG64 st[4000];
    int n = 0;
    double worst_off = 0, worst_jump = 0, worst_height = 0, last[3] = {};
    bool fresh = true;

    void Step(double v, double heading) {
        const double f = static_cast<double>(g_echo.freq);
        t += static_cast<LONG64>(f / 100);
        turn = heading, speed = v;
        x += cos(turn) * v / 100, y += sin(turn) * v / 100;
        z = x > 3 && x < 8 ? (x - 3) * 0.6 : x >= 8 ? 3.0 : 0;
        BYTE at[0x40] = {};
        const float c = static_cast<float>(cos(turn)), s = static_cast<float>(sin(turn)), rows[9] = {s, -c, 0, c, s, 0, 0, 0, 1};
        memcpy(at, &x, 8), memcpy(at + 8, &y, 8), memcpy(at + 16, &z, 8), memcpy(at + 24, rows, 36);
        WalkPath(at, t);
        sx[n] = x, sy[n] = y, sz[n] = z, st[n++] = t;
        ChooseMoment(t, t, st[n > 900 ? n - 900 : 0], 0.01);
        const double* h = g_show.at;
        if (!fresh) {
            const double d = sqrt((h[0] - last[0]) * (h[0] - last[0]) + (h[1] - last[1]) * (h[1] - last[1]) + (h[2] - last[2]) * (h[2] - last[2]));
            if (d > worst_jump) worst_jump = d;
        }
        fresh = false;
        memcpy(last, h, 24);
        if (g_show.w > 0) {
            int i = n - 1;
            while (i > 0 && st[i] > g_show.track) --i;
            const double w = i + 1 < n ? static_cast<double>(g_show.track - st[i]) / static_cast<double>(st[i + 1] - st[i]) : 0;
            const int j = i + 1 < n ? i + 1 : i;
            const double ox = sx[i] + (sx[j] - sx[i]) * w - h[0], oy = sy[i] + (sy[j] - sy[i]) * w - h[1], oz = sz[i] + (sz[j] - sz[i]) * w - h[2];
            const double off = sqrt(ox * ox + oy * oy);
            if (off > worst_off) worst_off = off;
            if (fabs(oz) > worst_height) worst_height = fabs(oz);
        }
    }
    double Away() const { return sqrt((x - g_show.at[0]) * (x - g_show.at[0]) + (y - g_show.at[1]) * (y - g_show.at[1]) + (z - g_show.at[2]) * (z - g_show.at[2])); }
};

static void PathRehearsal() {
    static Route r;
    r.t = g_echo.freq * 1000;
    ForgetPath();
    g_show = Show{};
    for (int i = 0; i < 100; ++i) r.Step(0, 0);
    Check(fabs(g_show.at[0] + 1.5) < 1e-6 && g_show.w == 0, "path: Sam stands still: he is 1.5 m behind his back and copies him at once");
    for (int i = 0; i < 200; ++i) r.Step(0, i * 0.01);
    Check(fabs(g_show.at[0] + 1.5) < 1e-6, "path: Sam turns on the spot: he stays where he is");
    for (int i = 0; i < 60; ++i) r.Step(1.4, 0);
    Check(g_show.w == 0 && fabs(r.Away() - 1.5) < 0.02, "path: the first steps: the ground behind Sam's start is unknown, he copies the present");
    for (int i = 0; i < 200; ++i) r.Step(1.4, 0);
    Check(g_show.w == 1 && fabs(r.Away() - 1.5) < 0.1, "path: walking: 1.5 m behind, and he shows how Sam walked right there");
    for (int i = 0; i < 400; ++i) r.Step(1.4, 0);
    Check(r.z > 1.5 && g_show.w == 1 && r.worst_height < 0.01, "path: stairs: his height is the height Sam had there (worst error below 1 cm)");
    for (int i = 0; i < 300; ++i) r.Step(1.4, 1.2);
    Check(g_show.w == 1 && r.worst_off < 0.02, "path: a corner: he walks the same corner, not a short cut");
    r.worst_jump = 0;
    for (int i = 0; i < 120; ++i) r.Step(0, 1.2);
    const double stop = r.Away();
    Check(g_show.w == 0 && fabs(stop - 1.5) < 0.02 && r.worst_jump < 0.016, "path: Sam stops: he stops 1.5 m behind without a jump, and copies the present again");
    const int before = g_show.switches;
    for (int i = 0; i < 300; ++i) r.Step(i % 40 < 20 ? 0.15 : 0, 1.2);
    Check(g_show.switches == before, "path: tiny shuffles do not make him switch back and forth");
    for (int i = 0; i < 300; ++i) r.Step(i < 60 ? 1.4 + i * 0.08 : 6.2, 1.2);
    Check(g_show.w == 1 && fabs(r.Away() - 1.5) < 0.1, "path: sprint: still 1.5 m behind and on Sam's track");
    for (int i = 0; i < 100; ++i) r.Step(0, 1.2);
    r.worst_jump = 0;
    for (int i = 0; i < 300; ++i) r.Step(1.4, 1.2 + 3.14159265);
    Check(r.worst_jump < 0.016 && g_show.w == 1, "path: Sam walks back the way he came: he follows around, no jumps");
    r.x += 100, r.fresh = true;
    r.Step(0, 0);
    Check(fabs(g_show.at[0] - (r.x - 1.5)) < 1e-6 && g_show.w == 0, "path: a teleport starts a new path");
    g_show.event = r.t;
    Check(Due(r.t) && Due(r.t - g_echo.freq / 5) && !Due(r.t + 1) && !Due(r.t - g_echo.freq / 2), "path: things are played on time or not at all");
    g_show = Show{};
    ForgetPath();
}

static bool ClockNotLoading(void*) { return false; }
static void ClockRehearsal(BYTE* img) {
    static BYTE gm[0x500], gs[0x200], state[0x10];
    g_img = img;
    StandIn(kIsLoading, reinterpret_cast<const void*>(&ClockNotLoading));
    Put(gm, 0x490, reinterpret_cast<uint64_t>(state)), Put(state, 0, reinterpret_cast<uint64_t>(img + kInGameVtable));
    SetGlobal(kGameModule, gm), SetGlobal(kGameState, gs);
    const double f = static_cast<double>(g_echo.freq);
    const LONG64 poses = g_echo.ring_count;
    auto run = [&](bool paused) {
        for (int i = 0; i < 12; ++i) {
            Sleep(5);
            if (!paused) ++g_echo.ring_count;
            Tick(state);
        }
        return Clock();
    };
    const LONG64 a = run(false), b = run(false), c = run(true), d = run(false);
    Check(static_cast<double>(b - a) / f > 0.05, "clock: runs while the world runs");
    Check(fabs(static_cast<double>(c - b) / f) < 0.02, "clock: stands still while the game is paused");
    Check(d > c && static_cast<double>(d - c) / f > 0.04, "clock: and goes on after the pause");
    g_echo.ring_count = poses;
    g_echo.stood_still = 0, g_echo.last_tick = g_echo.tick_poses = 0, g_echo.frozen = false;
    SetGlobal(kGameModule, nullptr), SetGlobal(kGameState, nullptr);
}
