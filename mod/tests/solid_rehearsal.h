#pragma once

static int g_o_walks = 0;
static float g_o_way[4], g_o_wish[4], g_o_dt, g_o_last;
static const float* g_o_wish_at;
static bool g_o_ground = true;
static float g_o_normal[4] = {0, 0, 1, 0};
static void OWalk(BYTE*, float dt, const double*, float* way, const float* wish, const float* forward, const float* up, float last) {
    ++g_o_walks, g_o_dt = dt, g_o_last = last, g_o_wish_at = wish;
    memcpy(g_o_wish, wish, 16);
    if (g_o_ground) {
        alignas(16) float speed[4] = {}, ground[4] = {}, normal[4], out[4] = {};
        memcpy(normal, g_o_normal, 16);
        reinterpret_cast<float* (*)(float*, const float*, const float*, const float*, float, const float*, const float*, const float*, uint8_t, float)>(g_img + 0xDA09F0)(out, speed, wish, forward, 100.0f, ground, normal, up, 0, 0);
        for (int i = 0; i < 4; ++i) way[i] = out[i] * dt;
    }
    memcpy(g_o_way, way, 16);
}
static double ODice() {
    static uint32_t s = 12345;
    s = s * 1664525 + 1013904223;
    return (s >> 8) / 16777216.0;
}
static BYTE g_o_capsule[0x40], g_o_recipe[0x60], g_o_body[0x48];
static void* OFind(void*, const void* type) { return type == g_img + kTypeCapsule ? g_o_capsule : nullptr; }

static void SolidRehearsal(BYTE* img) {
    const double him[3] = {100, 200, 30}, wide = 0.7;
    bool deeper = false, longer = false, outward = false, height = false, touched = false;
    int cut = 0;
    for (int i = 0; i < 300000; ++i) {
        const double turn = ODice() * 6.2831853, off = 0.16 + ODice() * 1.4, way_turn = ODice() * 6.2831853, len = ODice() * (i % 3 ? 0.12 : 1.5);
        const double me[3] = {him[0] + off * cos(turn), him[1] + off * sin(turn), him[2] + ODice() - 0.5};
        float way[4] = {static_cast<float>(len * cos(way_turn)), static_cast<float>(len * sin(way_turn)), -0.02f, 0.5f};
        const float before[4] = {way[0], way[1], way[2], way[3]};
        const bool changed = KeepOut(me, him, wide, way);
        cut += changed;
        const double ex = me[0] + way[0] - him[0], ey = me[1] + way[1] - him[1], end = sqrt(ex * ex + ey * ey), floor_at = off < wide ? off : wide;
        if (changed && end < floor_at - 1e-5) deeper = true;
        if (!changed) {
            const double bx = me[0] + before[0] - him[0], by = me[1] + before[1] - him[1];
            if (sqrt(bx * bx + by * by) < floor_at - 1e-5) deeper = true;
        }
        const double grown = sqrt(double(way[0]) * way[0] + double(way[1]) * way[1]) - sqrt(double(before[0]) * before[0] + double(before[1]) * before[1]);
        if (grown > 1e-6) longer = true;
        const double ux = me[0] - him[0], uy = me[1] - him[1];
        if (changed && before[0] * ux + before[1] * uy >= 0) outward = true;
        if (way[2] != before[2] || way[3] != before[3]) height = true;
        if (!changed && memcmp(way, before, 16)) touched = true;
    }
    Check(cut > 20000 && !deeper, "soft collision: 300000 random steps, nobody gets deeper into him");
    Check(!longer && !outward, "soft collision: no step gets longer, and walking away is never touched (nobody is pushed)");
    Check(!height && !touched, "soft collision: up and down belong to the game, and free steps stay as they are");

    double me[3] = {98, 200, 30};
    for (int i = 0; i < 400; ++i) {
        float way[4] = {0.05f, 0, 0, 0};
        KeepOut(me, him, wide, way);
        me[0] += way[0], me[1] += way[1];
    }
    Check(fabs(me[0] - 99.3) < 1e-3 && me[1] == 200, "soft collision: straight at him I stop 0.70 m away");
    me[0] = 98, me[1] = 200.1;
    double closest = 9;
    for (int i = 0; i < 400; ++i) {
        float way[4] = {0.05f, 0, 0, 0};
        KeepOut(me, him, wide, way);
        me[0] += way[0], me[1] += way[1];
        const double d = sqrt((me[0] - 100) * (me[0] - 100) + (me[1] - 200) * (me[1] - 200));
        if (d < closest) closest = d;
    }
    Check(me[0] > 102 && closest > 0.6999, "soft collision: a little beside his middle I slide around him and walk on");
    bool out = true;
    for (int from = 0; from < 24; ++from)
        for (int dir = 0; dir < 24; ++dir) {
            const double off = 0.02 + from % 6 * 0.12, a = from * 0.7, b = dir * 6.2831853 / 24;
            double p[3] = {him[0] + off * cos(a), him[1] + off * sin(a), him[2]};
            for (int i = 0; i < 120; ++i) {
                const double wobble = b + 0.15 * sin(i * 0.2);
                float way[4] = {static_cast<float>(0.04 * cos(wobble)), static_cast<float>(0.04 * sin(wobble)), 0, 0};
                KeepOut(p, him, wide, way);
                p[0] += way[0], p[1] += way[1];
            }
            if (sqrt((p[0] - him[0]) * (p[0] - him[0]) + (p[1] - him[1]) * (p[1] - him[1])) < wide) out = false;
        }
    Check(out, "soft collision: if we overlap, I can walk out in any direction");
    float way[4] = {0.5f, 0, 0, 0};
    const double above[3] = {99.5, 200, 32}, close_by[3] = {99.9, 200, 30};
    Check(!KeepOut(above, him, wide, way) && !KeepOut(close_by, him, wide, way) && way[0] == 0.5f, "soft collision: above him, or in the very same place, nothing is stopped");

    static BYTE mover[0x200], sam[0x200], other[0x200];
    void* const keep_original = g_solid.walk.call_original;
    void* const keep_sam = g_echo.sam_entity;
    g_solid.walk.call_original = reinterpret_cast<void*>(&OWalk);
    g_echo.sam_entity = sam;
    Put(mover, 0x48, U(sam));
    const double start[3] = {99.2, 200, 30};
    alignas(16) float forward[4] = {1, 0, 0, 0}, up[4] = {0, 0, 1, 0}, wish[4] = {};
    auto walk = [&](float x) {
        float w[4] = {x, 0, 0, 0};
        wish[0] = wish[2] = wish[3] = 0, wish[1] = x / 0.016f;
        WalkStepHook(mover, 0.016f, start, w, wish, forward, up, 0.25f);
        return g_o_way[0];
    };
    SolidAt(nullptr);
    Check(fabsf(walk(0.5f) - 0.5f) < 1e-5f && g_solid.steps == 0 && g_o_dt == 0.016f && g_o_last == 0.25f && g_o_wish_at == wish, "soft collision: without him the game walks as always");
    SolidAt(him);
    Check(fabsf(walk(0.5f) - 0.1f) < 1e-4f && g_solid.steps == 1 && g_solid.held == 1 && wish[1] == 0.5f / 0.016f, "soft collision: on the ground my step ends in front of him");
    g_o_ground = false;
    Check(fabsf(walk(0.5f) - 0.1f) < 1e-4f && g_solid.held == 2, "soft collision: in the air too");
    g_o_ground = true;
    Put(mover, 0x48, U(other));
    Check(fabsf(walk(0.5f) - 0.5f) < 1e-5f && g_solid.steps == 2 && g_o_wish_at == wish, "soft collision: somebody else's step is never touched");
    Put(mover, 0x48, U(sam));
    g_solid.when -= g_echo.freq;
    Check(fabsf(walk(0.5f) - 0.5f) < 1e-5f && g_solid.held == 2, "soft collision: an old place of his does not count");

    struct Walk { double closest; bool longer; };
    auto walks = [&](double slope, bool ground) {
        Walk r = {99, false};
        const double tilt = slope * 3.14159265 / 180;
        g_o_normal[0] = static_cast<float>(sin(tilt)), g_o_normal[2] = static_cast<float>(cos(tilt)), g_o_ground = ground;
        for (int n = 0; n < 60; ++n) {
            const double from = ODice() * 6.2831853, look = ODice() * 6.2831853, aim = (ODice() - 0.5) * 0.6;
            double p[3] = {him[0] + 2 * cos(from), him[1] + 2 * sin(from), him[2]};
            forward[0] = static_cast<float>(cos(look)), forward[1] = static_cast<float>(sin(look));
            const double side[2] = {sin(look), -cos(look)};
            for (int i = 0; i < 300; ++i) {
                const double vx = -4 * cos(from + aim), vy = -4 * sin(from + aim);
                float w[4] = {static_cast<float>(vx * 0.016), static_cast<float>(vy * 0.016), 0, 0};
                wish[0] = static_cast<float>(vx * side[0] + vy * side[1]), wish[1] = static_cast<float>(vx * forward[0] + vy * forward[1]), wish[2] = wish[3] = 0;
                SolidAt(him);
                WalkStepHook(mover, 0.016f, p, w, wish, forward, up, 0);
                if (sqrt(double(g_o_way[0]) * g_o_way[0] + double(g_o_way[1]) * g_o_way[1]) > 4 * 0.016 + 1e-5) r.longer = true;
                p[0] += g_o_way[0], p[1] += g_o_way[1];
                const double d = sqrt((p[0] - him[0]) * (p[0] - him[0]) + (p[1] - him[1]) * (p[1] - him[1]));
                if (d < r.closest) r.closest = d;
            }
        }
        return r;
    };
    const Walk flat = walks(0, true), hill = walks(20, true), steep = walks(40, true), air = walks(0, false);
    g_o_normal[0] = 0, g_o_normal[2] = 1, g_o_ground = true, forward[0] = 1, forward[1] = 0;
    Check(flat.closest > 0.699 && air.closest > 0.699 && hill.closest > 0.6 && steep.closest > 0.5, "soft collision: 240 runs at him with the game's own walking formula, nobody gets through");
    Check(!flat.longer && !hill.longer && !steep.longer && !air.longer, "soft collision: and no step is faster than I wanted");

    const Hull board = {{100, 199.4, 100, 200.6}, 0.425};
    double nearest_side = 9, through_end = 9;
    for (int k = 0; k < 2; ++k) {
        double p[3] = {k ? 100.0 : 97, k ? 203.0 : 200.55, 30};
        for (int i = 0; i < 400; ++i) {
            float w[4] = {k ? 0 : 0.05f, k ? -0.05f : 0, 0, 0};
            forward[0] = k ? 0.0f : 1.0f, forward[1] = k ? -1.0f : 0.0f;
            wish[0] = wish[2] = wish[3] = 0, wish[1] = 0.05f / 0.016f;
            SolidAt(him, &board);
            WalkStepHook(mover, 0.016f, p, w, wish, forward, up, 0);
            p[0] += g_o_way[0], p[1] += g_o_way[1];
            double near_by[2];
            NearestOn(board.ends, p, near_by);
            const double d = hypot(p[0] - near_by[0], p[1] - near_by[1]);
            double& least = k ? through_end : nearest_side;
            if (d < least) least = d;
        }
    }
    forward[0] = 1, forward[1] = 0;
    Check(nearest_side > 0.774 && nearest_side < 0.8 && through_end > 0.774 && through_end < 0.8, "soft collision: I stop at the side and at the end of his ride, not at its middle");
    const double top[3] = {99.5, 200, 30};
    double off_it = 0;
    {
        double p[3] = {top[0], top[1], top[2]};
        SolidAt(him, &board);
        float w[4] = {0, 0, 0, 0};
        wish[1] = 0, WalkStepHook(mover, 0.016f, p, w, wish, forward, up, 0);
        const bool stays = g_o_way[0] == 0 && g_o_way[1] == 0;
        for (int i = 0; i < 60; ++i) {
            float out_way[4] = {-0.05f, 0, 0, 0};
            forward[0] = -1, wish[1] = 0.05f / 0.016f;
            WalkStepHook(mover, 0.016f, p, out_way, wish, forward, up, 0);
            p[0] += g_o_way[0], p[1] += g_o_way[1];
        }
        off_it = stays ? top[0] - p[0] : 0;
        forward[0] = 1;
    }
    Check(off_it > 2.9, "soft collision: nobody is pushed off or away by his ride, and I can walk out of it freely");
    SolidAt(him);
    Check(g_solid.apart == g_solid.wide && g_solid.ends[1] == him[1] && g_solid.ends[3] == him[1], "soft collision: he gets off, and is round again");
    const LONG held = g_solid.held;
    float bad[4] = {NAN, 0, 0, 0};
    WalkStepHook(mover, 0.016f, start, bad, wish, forward, up, 0);
    float still[4] = {0.5f, 0, 0, 0};
    g_o_ground = false;
    WalkStepHook(mover, 0, start, still, wish, forward, up, 0), WalkStepHook(mover, 0.016f, start, still, wish, nullptr, up, 0);
    g_o_ground = true;
    Check(g_solid.held == held && !g_solid.dead && g_o_wish_at == wish, "soft collision: nonsense numbers are passed on as they are");
    BYTE* const wrong = reinterpret_cast<BYTE*>(0x10);
    const int before = g_o_walks;
    float w[4] = {0.5f, 0, 0, 0};
    WalkStepHook(wrong, 0.016f, start, w, wish, forward, up, 0);
    Check(g_solid.dead && g_o_walks == before + 1 && g_o_wish_at == wish && fabsf(walk(0.5f) - 0.5f) < 1e-5f, "soft collision: a fault switches it off, the game walks on");
    g_solid.dead = 0;

    StandIn(kFindComponent, reinterpret_cast<const void*>(&OFind));
    const float radius = 0.32f, tall = 1.8f, silly = 4;
    Put(g_o_capsule, 0x30, U(g_o_recipe)), Put(g_o_recipe, 0x50, U(g_o_body)), memcpy(g_o_body + 0x44, &radius, 4), memcpy(g_o_body + 0x40, &tall, 4);
    Put(sam, 0xE8, static_cast<uint64_t>(0)), memcpy(sam + 0xE8, &him[0], 8), memcpy(sam + 0xF0, &him[1], 8), memcpy(sam + 0xF8, &him[2], 8);
    g_solid.measured = false, WatchSolid(sam);
    const double measured = g_solid.wide;
    Check(fabs(measured - 0.64) < 1e-6 && g_solid.touches == 1 && g_solid.nearest < 0.01, "soft collision: as wide as Sam's own body in the game");
    memcpy(g_o_body + 0x44, &silly, 4), g_solid.wide = 0.7, g_solid.measured = false, WatchSolid(sam);
    Check(g_solid.wide == 0.7, "soft collision: a silly width is not believed");
    auto stand = [&](double x) { memcpy(sam + 0xE8, &x, 8), ++g_solid.held, g_solid.began = 0.75, WatchSolid(sam); };
    g_solid.held_at = 99, g_solid.leaks = 0, g_solid.held_before = g_solid.held;
    stand(99.31);
    Check(fabs(g_solid.held_at - 0.69) < 1e-6 && g_solid.leaks == 0, "soft collision: the log shows how close a stopped step came");
    stand(99.6);
    Check(g_solid.leaks == 1, "soft collision: and it would say if I got through all the same");
    const auto keep_ray = g_feet.body_ray;
    g_feet.body_ray = nullptr;
    g_solid.wide = 0.8;
    const double here[3] = {100, 200, 30};
    struct Trip { double closest, fastest, far_off, end; };
    auto trip = [&](double aside, double speed, double stop_at, int steps) {
        Trip r = {99, 0, 0, 99};
        double last[2] = {97, 200 + aside}, x = 97;
        g_solid.off[0] = g_solid.off[1] = 0, g_solid.path[0] = x, g_solid.path[1] = 200 + aside, g_solid.path[2] = 30, g_solid.through = g_solid.around = false;
        for (int i = 0; i < steps; ++i) {
            if (x < stop_at) x += speed * 0.016;
            double at[3] = {x, 200 + aside, 30};
            StepAround(at, here, true, 0.016);
            const double d = sqrt((at[0] - 100) * (at[0] - 100) + (at[1] - 200) * (at[1] - 200)), v = sqrt((at[0] - last[0]) * (at[0] - last[0]) + (at[1] - last[1]) * (at[1] - last[1])) / 0.016;
            const double off = sqrt((at[0] - x) * (at[0] - x) + (at[1] - 200 - aside) * (at[1] - 200 - aside));
            if (d < r.closest) r.closest = d;
            if (v > r.fastest) r.fastest = v;
            if (off > r.far_off) r.far_off = off;
            r.end = off, last[0] = at[0], last[1] = at[1];
        }
        return r;
    };
    const Trip slow = trip(0.0, 1.5, 104, 600), side = trip(0.3, 4, 108, 400), wide_by = trip(0.9, 4, 108, 400), stays = trip(0.1, 1.5, 100, 600);
    char text[200];
    snprintf(text, sizeof(text), "soft collision: he walks around me and back to his path (closest %.2f and %.2f, at most %.1f and %.1f m/s, left %.3f and %.3f)", slow.closest, side.closest, slow.fastest, side.fastest, slow.end, side.end);
    Check(slow.closest > 0.76 && side.closest > 0.76 && slow.end < 0.01 && side.end < 0.01 && slow.fastest < 6 && side.fastest < 9, text);
    Check(wide_by.far_off < 1e-9, "soft collision: when his path does not touch me he stays exactly on it");
    Check(stays.closest > 0.76 && stays.end < 1.0, "soft collision: his path ends where I stand: he stops next to me");
    for (int i = 0; i < 600; ++i) {
        double at[3] = {100, 200.1, 30}, gone[3] = {90, 200, 30};
        StepAround(at, gone, true, 0.016);
        if (i == 599) Check(fabs(at[0] - 100) < 0.001 && fabs(at[1] - 200.1) < 0.001, "soft collision: when I leave he takes his own place");
    }
    const LONG passed = g_solid.throughs;
    double p[3] = {100, 200.1, 30}, way_out[3];
    for (int i = 0; i < 200; ++i) memcpy(way_out, p, 24), StepAround(way_out, here, true, 0.016);
    p[0] = 130;
    StepAround(p, here, true, 0.016);
    Check(p[0] == 130 && p[1] == 200.1, "soft collision: when he is put somewhere else nothing of the detour is left");
    g_solid.path[0] = 100, g_solid.path[1] = 200, g_solid.path[2] = 30;
    g_feet.body_ray = [](const double*, const double*, double*, float*) { return true; };
    bool got_past = false;
    double walls = 97;
    g_solid.off[0] = g_solid.off[1] = 0, g_solid.path[0] = 97;
    for (int i = 0; i < 1000; ++i) {
        walls += 0.02;
        double at[3] = {walls, 200, 30};
        StepAround(at, here, true, 0.016);
        got_past = at[0] > 103 && fabs(at[0] - walls) < 0.01 && fabs(at[1] - 200) < 0.01;
    }
    Check(got_past && g_solid.throughs == passed + 1, "soft collision: in a corridor with no way around me he is never stuck, he gets through after 3 m");
    g_feet.body_ray = nullptr;
    g_solid.off[0] = g_solid.off[1] = 0, g_solid.path[0] = 100, g_solid.path[1] = 200, g_solid.path[2] = 30, g_solid.through = false;
    double ride[3] = {100, 200.1, 30}, over[3] = {100, 200, 32.5};
    StepAround(ride, here, false, 0.016), StepAround(over, here, true, 0.016);
    Check(ride[0] == 100 && ride[1] == 200.1 && over[0] == 100 && over[1] == 200, "soft collision: in a vehicle, on a zipline or high above me he keeps his path");
    Check(!Walks(kOnLadder), "soft collision: on a ladder nobody is led around the other one through the air");
    Check(!Walks(14) && !Walks(15) && !Walks(35) && !Walks(36) && Walks(1) && Walks(13) && Walks(12), "soft collision: vehicles, ziplines and scenes are left out");
    g_feet.body_ray = keep_ray;
    g_solid.off[0] = g_solid.off[1] = g_solid.path[0] = g_solid.path[1] = g_solid.path[2] = 0, g_solid.through = g_solid.around = false, g_solid.arounds = g_solid.throughs = 0;

    SolidAt(nullptr);
    g_solid.walk.call_original = keep_original, g_echo.sam_entity = keep_sam;
    g_solid.steps = g_solid.held = g_solid.inside = 0, g_solid.touches = 0, g_solid.nearest = g_solid.held_at = 99, g_solid.held_before = g_solid.leaks = 0, g_solid.measured = false, g_solid.touching = false, g_solid.wide = 0.7;
    (void)img;
}
