#pragma once

static void RideSwapBothWays(VhPair& p, bool led) {
    g_lead_ride.on = led;
    const auto say = [&](const char* what) { static char text[256]; return sprintf_s(text, "vehicle change%s: %s", led ? "" : " without leading", what), text; };
    VhStart(p);
    VhCar* const truck = VhNew(g_vh_world[0], 1, 1, 100);
    VhPlace(truck->b, 1000, 1000, 10);
    p.rides[0] = truck->b, VhRun(p, 40);
    p.sam[1][0] = 1060, p.sam[1][1] = 1030, p.sam[1][2] = 10;
    p.none[1] = p.both[1] = p.led[1] = 0;
    int most = 0, changes = 0;
    int by_picture = 0;
    bool stood = true, drove = true;
    for (int n = 0; n < 30; ++n) {
        p.late = 4 + n % 12;
        for (int i = 0; i < 64; ++i) p.past[0][i] = p.piece[0];
        p.rides[0] = nullptr;
        int before = p.both[1];
        VhRun(p, 200), most = p.both[1] - before > most ? p.both[1] - before : most, ++changes;
        stood = stood && VhHis(g_vh_world[1]) && VhHis(g_vh_world[1])->seen && p.shown[1] < 0;
        if (n % 3 == 2) p.piece[0] = 7 + n;
        p.rides[0] = truck->b, before = p.both[1];
        VhRun(p, 60), most = p.both[1] - before > most ? p.both[1] - before : most, ++changes;
        VhPlace(truck->b, 1000 + n * 5, 1000, 10);
        VhRun(p, 5);
        const VhCar* const c = VhHis(g_vh_world[1]);
        by_picture += !c;
        drove = drove && p.shown[1] == p.piece[0] && (led && c ? c->seen && g_vh_lead[1].shown && g_vh_lead[1].cover == p.piece[0] && Metres(reinterpret_cast<const double*>(c->b + 0xE8), reinterpret_cast<const double*>(truck->b + 0xE8)) < 0.01 : !c);
    }
    if (p.none[1] || most > 1) printf("      (%d steps with none, at most %d with two; led in %d)\n", p.none[1], most, p.led[1]);
    drove = drove && by_picture <= (led ? p.his[1].early : 30);
    if (led && by_picture) printf("      (%d of 30 times only his picture, it came first %d times)\n", by_picture, p.his[1].early);
    Check(stood && drove, led ? say("off it, the real one stands and the picture is gone; on it, the real one goes where he goes and the picture is hidden") : say("off it, the real one stands and the picture is gone; on it, the other way round"));
    Check(changes == 60 && !p.none[1], say("in sixty changes there was no step with nothing to see"));
    Check(most <= 1, say("and never two but in the one step of the change"));
    Check(!g_vh_world[1].taken_twice && !g_vh_world[1].wrong_order && p.his[1].no_copy == 0 && p.his[1].held == 30, say("each time one was made and one taken out"));

    VhStart(p);
    p.sam[1][0] = 1060, p.sam[1][1] = 1030, p.sam[1][2] = 10;
    VhCar* const quick = VhNew(g_vh_world[0], 2, 1, 100);
    VhPlace(quick->b, 1000, 1000, 10), p.rides[0] = quick->b, VhRun(p, 40), p.none[1] = p.both[1] = 0;
    for (int n = 0; n < 20; ++n) p.rides[0] = nullptr, VhRun(p, 14 + n), p.rides[0] = quick->b, VhRun(p, 20);
    VhRun(p, 60);
    Check((led ? VhKind(g_vh_world[1], 4) <= 1 && g_vh_lead[1].shown : !VhHis(g_vh_world[1]) && !RidesHere(p.his[1])) && !p.none[1] && p.both[1] <= 20, say("off and on again at once: nothing is left standing, nothing was gone"));

    VhStart(p);
    VhCar* const rolls = VhNew(g_vh_world[0], 1, 1, 100);
    VhPlace(rolls->b, 1000, 1000, 10), p.rides[0] = rolls->b, VhRun(p, 40), p.rides[0] = nullptr;
    for (int i = 0; i < 40; ++i) VhPlace(rolls->b, 1000 + i * 0.1, 1000, 10), VhRun(p, 1);
    const bool not_yet = !g_vh_world[1].made && p.shown[1] >= 0;
    VhRun(p, 60);
    const VhCar* const c = VhHis(g_vh_world[1]);
    Check(not_yet && c && fabs(Rd<double>(c->b, 0xE8) - 1003.9) < 0.01 && g_vh_world[1].made == 1, say("one that still rolls is told when it lies still, and stands there"));

    VhStart(p), g_vh_world[1].refuses = true;
    VhCar* const never = VhNew(g_vh_world[0], 1, 1, 100);
    VhPlace(never->b, 1000, 1000, 10), p.rides[0] = never->b, VhRun(p, 40), p.rides[0] = nullptr, VhRun(p, 200);
    const bool held = p.shown[1] >= 0;
    VhRun(p, 100);
    Check(held && p.shown[1] < 0 && p.his[1].held_long == 1, say("where the game makes none, his picture goes after four seconds"));
    VhStart(p), g_vh_world[1].far_off = true;
    VhCar* const far_one = VhNew(g_vh_world[0], 1, 1, 100);
    VhPlace(far_one->b, 1000, 1000, 10), p.rides[0] = far_one->b, VhRun(p, 40), p.rides[0] = nullptr, VhRun(p, 260);
    Check(VhHis(g_vh_world[1]) && VhHis(g_vh_world[1])->seen && p.shown[1] < 0 && p.his[1].late == 1, say("one that the game lets sleep does not stay hidden for ever"));
    p.late = 62, VhRun(p, 1);
    for (int& x : p.past[0]) x = -1;
    p.rides[0] = far_one->b;
    for (int i = 0; i < 60; ++i) VhRun(p, 1), p.past[0][(p.steps + 1) % 64] = -1;
    const bool still = VhHis(g_vh_world[1]) != nullptr;
    for (int i = 0; i < 120; ++i) VhRun(p, 1), p.past[0][(p.steps + 1) % 64] = -1;
    if (!led && (!still || VhHis(g_vh_world[1]) || p.his[1].no_copy != 1)) printf("      (still %d, there %d, without a picture %d, shown %d, how %d, state %d)\n", still, VhHis(g_vh_world[1]) != nullptr, p.his[1].no_copy, p.shown[1], p.his[1].row[0].how, p.his[1].stand[0].state);
    if (led) {
        const VhCar* const e = VhHis(g_vh_world[1]);
        bool open = false;
        for (const RideStand& x : p.his[1].stand) open = open || (x.v && x.open);
        const bool waits = still && e && e->seen && !open && !p.his[1].no_copy;
        VhPlace(far_one->b, 1300, 1000, 10), p.rides[0] = nullptr, VhRun(p, 120);
        return Check(waits && VhHis(g_vh_world[1]) == e && Rd<double>(e->b, 0xE8) == 1300 && g_vh_world[1].made == 1, say("he drives off and no picture comes: the empty one waits, shut, and stands where he parks his"));
    }
    Check(still && !VhHis(g_vh_world[1]) && p.his[1].no_copy == 1, say("he drives off and no picture comes: the empty one goes after two seconds"));
}

static void RideSwapRehearsal(BYTE* img) {
    const uint64_t fade[2] = {Rd<uint64_t>(img, 0x33AF800 + 0x1C8), Rd<uint64_t>(img, 0x33AB6B8 + 0x1C8)};
    const bool on_was = g_rides.on, two_was = g_two_pcs;
    VhIn(img);
    VhPair& p = g_vh_pair;
    const bool lead_was = g_lead_ride.on;
    RideSwapBothWays(p, true), RideSwapBothWays(p, false), g_lead_ride.on = lead_was;
    VhStart(p);
    Check(!RidesHold(p.his[1], 7, p.now) && !p.his[1].held, "vehicle change: what is in no list is hidden at once, as before");
    p.his[1].row[0].number = 1, p.his[1].row[0].piece = 7, p.his[1].row[0].how = kRideParked, p.his[1].plays = false;
    Check(!RidesHold(p.his[1], 7, p.now), "vehicle change: without the line nothing is held");

    Piece q = {};
    q.id = 7, q.ride = 1, q.shown = true;
    g_his_rides = {}, g_his_rides.plays = true, g_his_rides.row[0].number = 1, g_his_rides.row[0].piece = 7, g_his_rides.row[0].how = kRideParked;
    g_two_pcs = true, g_rides.on = true;
    const bool yes = RideHeld(q);
    q.ride = 0;
    const bool gear = RideHeld(q);
    q.ride = 1, q.shown = false;
    const bool hidden = RideHeld(q);
    q.shown = true, g_two_pcs = false;
    const bool alone = RideHeld(q);
    g_two_pcs = true, g_rides.dead = 1;
    const bool dead = RideHeld(q);
    Check(yes && !gear && !hidden && !alone && !dead, "vehicle change: only his vehicle that is shown, only with another PC, and not after a fault");
    g_his_rides = {}, g_rides.dead = 0, g_rides.on = on_was, g_two_pcs = two_was;
    VhOut(img, fade);
}
