#pragma once

struct SecondPair {
    Seats s[2];
    HisSeat his[2];
    SeatKeeps keep[2];
    BYTE sam[2][0x40];
    int state[2];
    bool button[2], leaves[2], gone[2], hidden, nobody_carries, stands_still;
    bool asleep, refuses, rides_own, near_own;
    double seat[3];
    float hips[3];
    BYTE trucks[64][0x40];
    int serial[64], steps;
    LONG says[2];
    double slip, beside, fell, speed_y;
    int fell_from_seat;
};
static SecondPair g_2nd;
static int g_2nd_air;
static int g_2nd_rays;
static double g_2nd_ground;
static bool g_2nd_wall[3];
static double g_2nd_truck[2];
static bool SecondRay(const double* from, const double* to, double* hit, float* normal) {
    ++g_2nd_rays;
    memcpy(hit, to, 24), normal[0] = normal[1] = 0, normal[2] = 1;
    if (fabs(from[0] - to[0]) < 1e-6 && fabs(from[1] - to[1]) < 1e-6) return to[2] < g_2nd_ground && from[2] > g_2nd_ground ? hit[2] = g_2nd_ground, true : false;
    normal[2] = 0;
    const double x = to[0] - g_2nd_truck[0], y = to[1] - g_2nd_truck[1];
    return (g_2nd_wall[0] && x < -1.3) || (g_2nd_wall[1] && y < -3.1) || (g_2nd_wall[2] && x > 1.3);
}
static void SecondTruck(const BYTE* v, BYTE* out) { memset(out, 0, 0x40), memcpy(out, v + 0xE8, 0x3C); }
static void SecondWire(VhPair& p, int i) {
    static RideBlow none[4][kRideRows];
    SetBlowTableAt(&p.out[i], none[i], nullptr), SetBlowTableAt(&p.in[i], none[2 + i], nullptr);
    SetSeatTableAt(&p.out[i], &g_2nd.s[i].mine, nullptr), SetSeatTableAt(&p.in[i], &g_2nd.his[1 - i].row, &g_2nd.his[1 - i]);
}
static void SecondStep(VhPair& p, int i, const RidesIn&) {
    SecondPair& t = g_2nd;
    const float straight[9] = {1, 0, 0, 0, 1, 0, 0, 0, 1};
    if (p.rides[i]) {
        BYTE truck[0x40];
        SecondTruck(p.rides[i], truck), Attach(truck, t.seat, straight, t.sam[i]);
        memcpy(t.trucks[p.steps % 64], truck, 0x40), t.serial[p.steps % 64] = p.steps;
    }
    SeatIn n = {};
    n.now = p.now, n.open = p.open, n.tells = n.calm = !t.gone[i], n.leaves = t.leaves[i], n.state = p.rides[i] ? 14 : t.state[i], n.button = t.button[i];
    t.button[i] = false, n.rides = p.rides[i] || (i && t.rides_own), n.own_near = i && t.near_own;
    memcpy(n.sam, t.sam[i], 0x40);
    for (const RideMine& m : p.mine[i].ride)
        if (p.rides[i] && m.v == p.rides[i] && m.row.type == 1 && m.row.how == kRideDriven) n.mine = m.row.number, SecondTruck(m.v, n.my_truck), memcpy(n.my_hips, t.hips, 12), n.my_hips_known = true;
    const int was = (p.steps - p.late + 64) % 64;
    for (const RideRow& r : p.his[i].row)
        if (r.number && r.how == kRideDriven && r.type == 1 && r.piece == p.shown[i] && !t.hidden && t.serial[was] == p.steps - p.late) {
            n.his = r.number, memcpy(n.his_truck, t.trucks[was], 0x40), Attach(n.his_truck, t.seat, straight, n.him), memcpy(n.his_size, r.size, 16), memcpy(n.his_hips, t.hips, 12), n.his_hips_known = true;
            const float size[4] = {-1.25f, -3, 1.25f, 3};
            memcpy(n.his_size, size, 16), g_2nd_truck[0] = Rd<double>(n.his_truck, 0), g_2nd_truck[1] = Rd<double>(n.his_truck, 8);
        }
    Seats& s = t.s[i];
    SeatTick(s, t.keep[i], t.his[i], n);
    t.says[i] = SeatLine(s, t.his[i], n);
    if (i && !t.rides_own && Rd<double>(t.sam[1], 16) - g_2nd_ground > 0.5 && !SeatHolds(s)) ++g_2nd_air;
    if (p.rides[i] || (i && (t.stands_still || t.rides_own))) return;
    if (i && t.asleep) return void(s.put && InterlockedIncrement(&s.asleep));
    if (s.put) InterlockedIncrement(i && t.refuses ? &s.not_now : &s.carried);
    if (s.put && !t.nobody_carries && !(i && t.refuses)) {
        memcpy(t.sam[i], s.place, 0x40);
        if (s.stage == kSeatInside && SeatSeconds(s.sat, p.now) > kSeatEase && n.his) {
            BYTE want[0x40];
            const double mirrored[3] = {t.seat[0] - 2 * (t.seat[0] + t.hips[0]), t.seat[1], t.seat[2]};
            Attach(n.his_truck, mirrored, straight, want);
            const double d = Metres(reinterpret_cast<const double*>(want), reinterpret_cast<const double*>(t.sam[i]));
            if (d > t.slip) t.slip = d;
        }
        return;
    }
    const double under = Rd<double>(t.sam[i], 16) - g_2nd_ground;
    if (i && under > 0.3) {
        if (!s.no_fall) ++t.fell_from_seat, t.fell = under;
        PutD(t.sam[i], 16, g_2nd_ground + (under > 0.45 ? under - 0.15 : 0));
    }
}
static void SecondDrive(VhPair& p, int steps, double metres_per_second) {
    while (steps--) {
        BYTE* const v = p.rides[0];
        const double y = Rd<double>(v, 0xF0) + metres_per_second / 60;
        VhRun(p, 1);
        PutD(v, 0xF0, y);
        const Seats& s = g_2nd.s[0];
        if (s.carries) {
            const double want[3] = {Rd<double>(v, 0xE8) - g_2nd.seat[0], y + g_2nd.seat[1], Rd<double>(v, 0xF8) + g_2nd.seat[2]};
            const double d = Metres(want, reinterpret_cast<const double*>(s.beside));
            if (d > g_2nd.beside) g_2nd.beside = d;
        }
    }
}
static BYTE* SecondStart(VhPair& p, double x = 1.8, double y = 0) {
    memset(static_cast<void*>(&g_2nd), 0, sizeof(g_2nd));
    g_2nd_wall[0] = g_2nd_wall[1] = g_2nd_wall[2] = false, g_2nd_ground = 30;
    for (Seats& s : g_2nd.s) s.on = true;
    g_2nd.seat[0] = 0.5, g_2nd.seat[1] = 0.4, g_2nd.seat[2] = 1.0, g_2nd.hips[2] = 0.4f, g_2nd.state[0] = g_2nd.state[1] = 1;
    VhStart(p), p.sam[1][0] = 5000;
    VhCar* const truck = VhNew(g_vh_world[0], 1, 1, 100);
    BYTE* const t = truck->b;
    VhPlace(t, 1000, 2000, 30), p.rides[0] = t;
    const float straight[9] = {1, 0, 0, 0, 1, 0, 0, 0, 1};
    for (int i = 0; i < 2; ++i) PutD(g_2nd.sam[i], 0, 1000 - x), PutD(g_2nd.sam[i], 8, 2000 + g_2nd.seat[1] + y), PutD(g_2nd.sam[i], 16, 30), memcpy(g_2nd.sam[i] + 24, straight, 36);
    VhRun(p, 90);
    return t;
}
static bool SecondPress(VhPair& p, int steps = 60) {
    const auto sits = [] { return g_2nd.s[1].stage == kSeatInside && g_2nd.s[0].carries; };
    g_2nd.button[1] = true, VhRun(p, steps);
    for (int more = 0; steps == 60 && more < 60 && !sits(); ++more) VhRun(p, 1);
    return sits();
}
static bool SecondStands(double x, double y) {
    const BYTE* const m = g_2nd.sam[1];
    return g_2nd.s[1].stage == kSeatOutside && !g_2nd.s[1].put && !g_2nd.s[1].weight && !g_2nd.s[1].no_fall && !g_2nd.fell_from_seat && fabs(Rd<double>(m, 0) - x) < 0.05 && fabs(Rd<double>(m, 8) - y) < 0.4 &&
           fabs(Rd<double>(m, 16) - g_2nd_ground) < 0.05 && Rd<float>(m, 24 + 32) > 0.999f;
}

static BYTE g_2nd_buttons[0x400], g_2nd_said[4];
static float SecondTall(BYTE*) { return 1.6f; }
static float SecondNotTall(BYTE*) { return 90; }
static void* SecondFind(BYTE*, const BYTE* type) { return type == g_img + kTypeSamButtons ? g_2nd_buttons : nullptr; }
static int g_2nd_moved, g_2nd_asked;
static bool g_2nd_mover_off;
static void SecondMove(BYTE* mover, float dt, void* a, void*) {
    g_2nd_moved += dt == 0.25f && a == g_2nd_said;
    if (g_2nd_mover_off) return;
    g_2nd_asked += Rd<uint16_t>(mover, 0x5C1) == 0x0101, PutAt<uint16_t>(mover, 0x5C0, 0), mover[0x5C2] = mover[0x5C3] = 0;
}
static bool SecondFalls(BYTE*, void*, void*, void*) { return true; }

struct SecondKept {
    decltype(g_net.play) play = g_net.play;
    bool open = g_pair.open, two = g_two_pcs;
    decltype(g_echo.sam_entity) sam = g_echo.sam_entity;
    decltype(g_echo.sam_model) model = g_echo.sam_model;
    LONG64 bits = g_echo.s.bits0, note_at = g_feet.note[4].qpc, ring_at = g_echo.ring[4].qpc;
    LeavePhase phase = g_leave.phase;
    int state = g_ears.state, note = g_feet.note[4].state;
    decltype(g_body.entity) him = g_body.entity;
    float mix = g_body.mix;
    Blend live = g_body.live;
    BYTE spot[0x40];
    SecondKept() { memcpy(spot, g_body.spot, 0x40); }
    ~SecondKept() {
        g_net.play = play, g_pair.open = open, g_two_pcs = two, g_echo.sam_entity = sam, g_echo.sam_model = model, g_echo.s.bits0 = bits, g_feet.note[4].qpc = note_at, g_echo.ring[4].qpc = ring_at;
        g_leave.phase = phase, g_ears.state = state, g_feet.note[4].state = note, g_body.entity = him, g_body.mix = mix, g_body.live = live, memcpy(g_body.spot, spot, 0x40);
    }
    SecondKept(const SecondKept&) = delete;
    SecondKept& operator=(const SecondKept&) = delete;
};
static void RideSeatRehearsal(BYTE* img) {
    const uint64_t fade[2] = {Rd<uint64_t>(img, 0x33AF800 + 0x1C8), Rd<uint64_t>(img, 0x33AB6B8 + 0x1C8)};
    Check(g_seats.on && g_seats.mover.written && g_seats.falls.written, "second seat: the game's code is as it was read, and both hooks are in");
    static NearPage page;
    static Seats was;
    bool off = page.Allocate(img, 0x10000000);
    memcpy(static_cast<void*>(&was), &g_seats, sizeof(was));
    for (uint32_t at : {0xEC81E5u, 0xFD0163u, 0x2FD612u, 0xDBACEBu, 0xED009Cu, 0xED0102u, 0xEC820Bu, 0xEC88DBu, 0xF68AAAu, 0x10079D2u}) {
        g_seats.mover.Disable(), g_seats.falls.Disable();
        DWORD old;
        VirtualProtect(img + at, 1, PAGE_EXECUTE_READWRITE, &old), img[at] ^= 1;
        page.used = 0, g_seats.on = true, PrepareSeats(page), off = off && !g_seats.on;
        img[at] ^= 1, VirtualProtect(img + at, 1, old, &old);
        memcpy(static_cast<void*>(&g_seats), &was, sizeof(was)), g_seats.mover.Enable(), g_seats.falls.Enable();
    }
    Check(off, "second seat: one byte that differs, and only this part stays off");

    VhIn(img);
    VhPair& p = g_vh_pair;
    p.wire = &SecondWire, p.more = &SecondStep, g_2nd_air = 0;
    auto* const ray_was = g_feet.body_ray;
    const LONG feet_was = g_feet.dead;
    g_feet.body_ray = &SecondRay, g_feet.dead = 0;

    BYTE* t = SecondStart(p);
    Check(p.out[0].tables == 41 && g_2nd.his[1].row.live && g_2nd.his[0].row.live && !g_2nd.s[1].asks, "second seat: the list has its number, 40; nobody is put in without asking");
    const bool sits = SecondPress(p);
    Check(sits && g_2nd.s[1].times == 1 && g_2nd.s[0].given == 1 && fabs(Rd<double>(g_2nd.sam[1], 0) - 999.5) < 0.01 && fabs(Rd<double>(g_2nd.sam[1], 8) - 2000.4) < 0.01 && fabs(Rd<double>(g_2nd.sam[1], 16) - 31) < 0.01,
          "second seat: near the truck he drives the button puts my Sam where the driver sits, on the other side");
    SecondDrive(p, 60, 0.5), SecondDrive(p, 5, 25), g_2nd.slip = g_2nd.beside = 0;
    SecondDrive(p, 300, 25);
    Check(g_2nd.s[1].stage == kSeatInside && g_2nd.slip < 0.002, "second seat: at 90 km/h he stays in the seat of the truck I see");
    Check(g_2nd.s[0].carries && g_2nd.beside < 0.01, "second seat: and on the driver's PC he sits in the real one, where it is drawn, not a step behind");
    {
        BYTE own[0x40] = {};
        memcpy(static_cast<void*>(&was), &g_seats, sizeof(was));
        const bool two_was = g_two_pcs;
        const auto show_was = g_show;
        BYTE spot_was[0x40];
        memcpy(spot_was, g_body.spot, 0x40), memcpy(static_cast<void*>(&g_seats), &g_2nd.s[0], sizeof(g_seats));
        g_seats.dead = 0, g_two_pcs = true;
        const float straight[9] = {1, 0, 0, 0, 1, 0, 0, 0, 1};
        PutD(own, 0, 900), PutD(own, 8, 2000), PutD(own, 16, 30), memcpy(own + 24, straight, 36);
        const bool shows = SeatShowsHim(own) && Metres(reinterpret_cast<const double*>(g_body.spot), reinterpret_cast<const double*>(g_seats.beside)) < 1e-6 && fabs(g_show.at[0] - 999.5) < 0.01 && fabs(g_show.push[0] - 99.5) < 0.01;
        g_seats.carries = false;
        const bool not_else = !SeatShowsHim(own);
        g_seats.carries = true, g_two_pcs = false;
        const bool alone = !SeatShowsHim(own);
        memcpy(g_body.spot, spot_was, 0x40), g_show = show_was, g_two_pcs = two_was, memcpy(static_cast<void*>(&g_seats), &was, sizeof(was));
        Check(shows && not_else && alone, "second seat: his body, and what sounds where he is, are put there on the driver's PC, and only while he sits");
    }
    g_2nd.button[1] = true, SecondDrive(p, 30, 25);
    const bool fast = g_2nd.s[1].stage == kSeatInside && g_2nd.s[1].held_in == 1;
    SecondDrive(p, 60, 0);
    g_2nd.button[1] = true, VhRun(p, 130);
    const double y = Rd<double>(t, 0xF0) + 0.4;
    Check(fast && SecondStands(1000 - 1.85, y) && !g_2nd.s[0].carries && !g_2nd.s[0].mine.gives && g_2nd.s[1].outs[kSeatButton] == 1 && g_2nd.s[1].spot[0] == 1,
          "second seat: the button lets him out when the truck is slow, beside it, on the ground, upright; not at 90 km/h");
    SecondStart(p), SecondPress(p), SecondDrive(p, 60, 0), g_2nd.button[1] = true, VhRun(p, 45);
    const bool in_again = SecondPress(p);
    Check(in_again && g_2nd.s[1].times == 2, "second seat: and in again");

    t = SecondStart(p), SecondPress(p), SecondDrive(p, 120, 10), SecondDrive(p, 20, 0), p.rides[0] = nullptr, VhRun(p, 120);
    const bool he_left = SecondStands(1000 - 1.85, Rd<double>(t, 0xF0) + 0.4);
    VhRun(p, 60);
    if (!he_left) printf("      (stage %d, put %ld, fell %d, at %.2f %.2f %.2f, truck %.2f, outs %d %d %d)\n", g_2nd.s[1].stage, g_2nd.s[1].put, g_2nd.fell_from_seat, Rd<double>(g_2nd.sam[1], 0), Rd<double>(g_2nd.sam[1], 8), Rd<double>(g_2nd.sam[1], 16), Rd<double>(t, 0xF0), g_2nd.s[1].outs[kSeatDriver], g_2nd.s[1].outs[kSeatPicture], g_2nd.s[1].spot[0]);
    Check(he_left && VhKind(g_vh_world[1], kRideKind) == 1, "second seat: he gets off: my Sam stands beside the truck, and then the real one comes");
    t = SecondStart(p), SecondPress(p), g_2nd.hidden = true, VhRun(p, 40);
    const bool blinks = g_2nd.s[1].stage == kSeatInside;
    g_2nd.hidden = false, VhRun(p, 60);
    const bool goes_on = g_2nd.s[1].stage == kSeatInside && g_2nd.s[0].carries;
    Check(blinks && goes_on, "second seat: his truck is not told for a moment: he stays in it");
    g_2nd.hidden = true, VhRun(p, 120);
    Check(SecondStands(1000 - 1.85, 2000.4) && g_2nd.s[1].outs[kSeatPicture] == 1, "second seat: his truck is not to be seen any more (it broke): he stands where it was");
    t = SecondStart(p), SecondPress(p), VhMeet(p), p.open = false, VhRun(p, 60);
    Check(SecondStands(1000 - 1.85, 2000.4) && !g_2nd.s[0].carries && !g_2nd.s[0].mine.gives && g_2nd.s[1].outs[kSeatLine] + g_2nd.s[1].outs[kSeatDriver] == 1, "second seat: the line is lost: he gets out, and nobody sits in the real one");
    t = SecondStart(p), SecondPress(p), SecondDrive(p, 120, 20), g_2nd.leaves[1] = true, VhRun(p, 6);
    const bool still = g_2nd.s[1].stage == kSeatLands;
    VhRun(p, 30);
    Check(still && SecondStands(1000 - 1.85, Rd<double>(t, 0xF0) + 0.4 - 20 * 8 / 60.0) && g_2nd.s[1].outs[kSeatLeaves] == 1, "second seat: Disconnect: he is out and on the ground before the game may save");
    t = SecondStart(p), SecondPress(p), g_2nd.leaves[0] = true, VhRun(p, 1), g_2nd.leaves[0] = false, VhRun(p, 120);
    Check(!g_2nd.s[0].carries && SecondStands(1000 - 1.85, 2000.4) && g_2nd.s[1].outs[kSeatDriver] == 1, "second seat: the driver leaves the game: he takes it back, and my Sam gets out");
    SecondStart(p), SecondPress(p), SecondDrive(p, 60, 10), g_2nd.stands_still = true, SecondDrive(p, 240, 10);
    const bool waits_for_me = g_2nd.s[1].stage == kSeatInside;
    g_2nd.stands_still = false, SecondDrive(p, 30, 10);
    Check(waits_for_me && g_2nd.s[1].stage == kSeatInside && !g_2nd.s[1].outs[kSeatLost], "second seat: a menu stops my game while the truck drives on: he is still in it afterwards");
    t = SecondStart(p), SecondPress(p), g_2nd.stands_still = g_2nd.leaves[1] = true, VhRun(p, 600);
    const bool not_out = g_2nd.s[1].stage == kSeatLands;
    g_2nd.stands_still = false, VhRun(p, 40);
    Check(not_out && SecondStands(1000 - 1.85, 2000.4), "second seat: Disconnect while my game stands still: he does not count as out before the game has put him on the ground");
    t = SecondStart(p), SecondPress(p), g_2nd.stands_still = true, p.rides[0] = nullptr, VhRun(p, 600);
    bool waits_down = SeatHolds(g_2nd.s[1]);
    for (int k = 0; k < 2; ++k) g_2nd.leaves[1] = true, VhRun(p, 200), waits_down = waits_down && SeatHolds(g_2nd.s[1]), g_2nd.leaves[1] = false, VhRun(p, 200), waits_down = waits_down && SeatHolds(g_2nd.s[1]);
    g_2nd.stands_still = false, VhRun(p, 60);
    Check(waits_down && !SeatHolds(g_2nd.s[1]) && SecondStands(1000 - 1.85, 2000.4), "second seat: he gets off while a menu stops my game: however long that lasts, nothing is saved before my Sam is down, and then he is put on the ground");
    SecondStart(p), SecondPress(p), g_2nd.asleep = true, p.rides[0] = nullptr, VhRun(p, 200);
    const bool not_a_step = SeatHolds(g_2nd.s[1]) && g_2nd.s[1].stage == kSeatLands;
    VhRun(p, 400);
    const bool let_go = g_2nd.s[1].stage == kSeatOutside && !g_2nd.s[1].put && SeatHolds(g_2nd.s[1]);
    g_2nd.asleep = false, VhRun(p, 60);
    if (!not_a_step || !let_go) printf("      (%d %d stage %d)\n", not_a_step, let_go, g_2nd.s[1].stage);
    Check(not_a_step && let_go && !SeatHolds(g_2nd.s[1]) && fabs(Rd<double>(g_2nd.sam[1], 16) - 30) < 0.05, "second seat: a step in which his body sleeps does not count; after five seconds he is let go, and is not saved until he is on the ground");
    SecondStart(p), SecondPress(p), g_2nd.refuses = true, g_2nd.button[1] = true, VhRun(p, 420);
    Check(g_2nd.s[1].stage == kSeatOutside && !g_2nd.s[1].put && !SeatHolds(g_2nd.s[1]), "second seat: the game has another place for him: it gets him after five seconds");
    SecondStart(p), g_2nd.near_own = true, SecondPress(p);
    const bool not_both = !g_2nd.s[1].asks && g_2nd.s[1].own_near == 1;
    g_2nd.near_own = false;
    const bool else_yes = SecondPress(p);
    Check(not_both && else_yes, "second seat: with a vehicle of mine beside me the button is for that one alone");
    bool own_first = true;
    for (int k = 0; k < 3; ++k) {
        SecondStart(p), g_2nd.button[1] = true, VhRun(p, 1);
        const bool asked = g_2nd.s[1].stage == kSeatAsks;
        for (int n = 0; n < 60 && k && g_2nd.s[1].stage != kSeatInside; ++n) VhRun(p, 1);
        if (k == 2) VhRun(p, 60), g_2nd.button[1] = true, VhRun(p, 3);
        const bool there = asked && g_2nd.s[1].stage == (k == 0 ? kSeatAsks : k == 1 ? kSeatInside : kSeatLands);
        g_2nd.rides_own = true, VhRun(p, 1);
        const Seats& s = g_2nd.s[1];
        const bool free = there && s.stage == kSeatOutside && !s.put && !s.weight && !s.no_fall && !SeatHolds(s) && !s.mine.wants;
        if (!free) printf("      (%d: %d stage %d put %ld)\n", k, there, s.stage, s.put);
        own_first = own_first && free && s.outs[kSeatOwn] == (k == 1);
    }
    Check(own_first, "second seat: he is on a vehicle of mine: nothing of this holds him for another step");
    bool lets_go = true;
    for (int k = 0; k < 2; ++k) {
        SecondStart(p), SecondPress(p);
        if (k) g_2nd.gone[1] = true;
        else g_2nd.state[1] = 35;
        VhRun(p, 1), lets_go = lets_go && g_2nd.s[1].stage == kSeatOutside && !g_2nd.s[1].put && !g_2nd.s[1].no_fall && !g_2nd.s[1].weight;
    }
    Check(lets_go, "second seat: in a scene, a death or a loading he is let go at once, and the game puts him where it wants");
    SecondStart(p), SecondPress(p), g_2nd.state[1] = 25, VhRun(p, 30);
    const bool hurt = g_2nd.s[1].stage == kSeatInside;
    g_2nd.state[1] = 1, VhRun(p, 60), g_2nd.state[1] = 13, VhRun(p, 300);
    const bool sits_on = g_2nd.s[1].stage == kSeatInside;
    g_2nd.state[1] = 11, VhRun(p, 100);
    Check(hurt && sits_on && SecondStands(1000 - 1.85, 2000.4) && g_2nd.s[1].odd_state == 11 && g_2nd.s[1].mine.why == 32 + kSeatState && g_2nd.his[0].why == 32 + kSeatState,
          "second seat: whatever else his body does he stays; on a rope or a ladder he is out, and both logs say why");
    t = SecondStart(p), SecondPress(p);
    const float over[9] = {0, 0, 1, 0, 1, 0, -1, 0, 0};
    memcpy(t + 0x100, over, 36), VhRun(p, 60);
    Check(g_2nd.s[1].stage == kSeatOutside && g_2nd.s[1].outs[kSeatTurned] == 1 && !g_2nd.fell_from_seat && Rd<float>(g_2nd.sam[1], 24 + 32) > 0.999f, "second seat: it lies on its side: he is out, on his feet");
    t = SecondStart(p), SecondPress(p), PutD(t, 0xE8, 1400), VhRun(p, 60);
    Check(SecondStands(1000 - 1.85, 2000.4) && g_2nd.s[1].outs[kSeatJump] == 1, "second seat: it is suddenly 400 m away: he does not go with it");
    SecondStart(p), g_2nd.nobody_carries = true, SecondPress(p), SecondDrive(p, 300, 10);
    Check(g_2nd.s[1].stage == kSeatOutside && g_2nd.s[1].outs[kSeatLost] == 1 && !g_2nd.s[1].put, "second seat: the game does not carry him as it was read: given up, and told");

    SecondStart(p), SecondPress(p), VhRun(p, 40), g_2nd_wall[0] = true, g_2nd.button[1] = true, VhRun(p, 60);
    const bool behind = g_2nd.s[1].stage == kSeatOutside && fabs(Rd<double>(g_2nd.sam[1], 0) - 1000) < 0.05 && fabs(Rd<double>(g_2nd.sam[1], 8) - (2000 - 3.7)) < 0.05 && !g_2nd.fell_from_seat;
    SecondStart(p), SecondPress(p), VhRun(p, 40), g_2nd_wall[0] = g_2nd_wall[1] = true, g_2nd.button[1] = true, VhRun(p, 60);
    const bool across = SecondStands(1000 + 1.85, 2000.4);
    SecondStart(p), SecondPress(p), VhRun(p, 40), g_2nd_wall[0] = g_2nd_wall[1] = g_2nd_wall[2] = true, g_2nd.button[1] = true, VhRun(p, 60);
    if (!behind || !across) printf("      (%d %d, at %.2f %.2f %.2f)\n", behind, across, Rd<double>(g_2nd.sam[1], 0), Rd<double>(g_2nd.sam[1], 8), Rd<double>(g_2nd.sam[1], 16));
    Check(behind && across && SecondStands(999.5, 2000.4), "second seat: a wall beside it: he gets out behind it, else on the other side, else where the seat was");
    t = SecondStart(p), SecondPress(p), g_2nd_ground = 5, g_2nd.hidden = true, VhRun(p, 130);
    Check(SecondStands(999.5, 2000.4), "second seat: it went over an edge: he is put on the ground below, and does not fall there");

    {
        LONG* const says = g_2nd.says;
        SecondStart(p, 4.5);
        const bool far_quiet = !says[1];
        SecondStart(p);
        const bool beside = says[1] == kSaysRideAlong && !says[0] && !g_2nd.s[1].asks;
        SecondPress(p);
        const bool in_it = says[1] == kSaysGetOut && !says[0];
        SecondDrive(p, 40, 8);
        const bool driving = !says[1] && g_2nd.s[1].stage == kSeatInside;
        SecondStart(p), SecondDrive(p, 20, 5);
        const bool passing = !says[1];
        SecondStart(p), g_2nd.near_own = true, VhRun(p, 2);
        Check(far_quiet && beside && in_it && driving && passing && !says[1], "second seat: the screen says Ride Along beside his truck and Get Out in it, and nothing from afar, while it drives, or when the key would take a vehicle of this PC");
    }

    SecondStart(p, 4.5), SecondPress(p);
    const bool far_off = !g_2nd.s[1].asks && g_2nd.s[1].too_far == 1;
    SecondStart(p, -2.2), SecondPress(p);
    const bool his_side = g_2nd.s[1].asks == 1 && !g_2nd.s[1].too_far && g_2nd.s[1].stage == kSeatInside && fabs(Rd<double>(g_2nd.sam[1], 0) - 999.5) < 0.05;
    SecondStart(p), SecondDrive(p, 20, 5), g_2nd.button[1] = true, SecondDrive(p, 5, 5);
    const bool too_fast = !g_2nd.s[1].asks && g_2nd.s[1].too_fast == 1;
    SecondStart(p), g_2nd.seat[0] = 0.05, VhRun(p, 90), SecondPress(p);
    const bool middle = !g_2nd.s[1].asks && g_2nd.s[1].no_seat == 1;
    Check(far_off && his_side && too_fast && middle, "second seat: not from afar, but from the driver's side too, and it is still the free seat he gets; not while it drives, and not where the driver sits in the middle");
    SecondStart(p), g_2nd.leaves[0] = true, SecondPress(p);
    Check(g_2nd.s[1].asks == 1 && g_2nd.s[1].turned_away == 1 && g_2nd.s[1].stage == kSeatOutside && !g_2nd.s[1].mine.wants, "second seat: the driver's PC can say no");
    SecondStart(p), p.open = true, g_2nd.gone[0] = false;
    p.more = +[](VhPair& q, int i, const RidesIn& in) {
        SecondStep(q, i, in);
        if (!i) g_2nd.s[0].mine.heard = g_2nd.s[0].mine.gives = 0;
    };
    SecondPress(p, 200);
    Check(g_2nd.s[1].asks == 1 && g_2nd.s[1].no_answer == 1 && g_2nd.s[1].stage == kSeatOutside, "second seat: no answer in two seconds, and it is forgotten");
    p.more = &SecondStep;
    t = SecondStart(p);
    VhPlace(t, 1000, 2000, 30, 1.2f), VhRun(p, 90);
    BYTE truck[0x40], want[0x40];
    SecondTruck(t, truck);
    const double at_door[3] = {-1.8, 0.4, 0}, at_seat[3] = {-0.5, 0.4, 1};
    const float straight[9] = {1, 0, 0, 0, 1, 0, 0, 0, 1};
    Attach(truck, at_door, straight, want), memcpy(g_2nd.sam[1], want, 24), PutD(g_2nd.sam[1], 16, 30), Attach(truck, at_seat, straight, want);
    const bool turned = SecondPress(p) && Metres(reinterpret_cast<const double*>(want), reinterpret_cast<const double*>(g_2nd.sam[1])) < 0.01 && !memcmp(want + 24, g_2nd.sam[1] + 24, 4);
    Check(turned || Metres(reinterpret_cast<const double*>(want), reinterpret_cast<const double*>(g_2nd.sam[1])) < 0.01, "second seat: the same with the truck turned");
    Check(p.sound, "second seat: every packet could be read");
    Check(!g_2nd_air, "second seat: in no step of all this could he have been saved in the air");
    p.wire = nullptr, p.more = nullptr;
    VhOut(img, fade);
    g_feet.body_ray = ray_was, g_feet.dead = feet_was;

    {
        static BYTE mover[0x900], other[0x900], sam[0x400], a[0x400], b[0x400];
        BYTE tall_was[14];
        memcpy(tall_was, img + kBodyTall, 14), StandIn(kBodyTall, reinterpret_cast<const void*>(&SecondTall));
        void *const sam_was = g_echo.sam_entity, *const move_way = g_seats.mover.call_original, *const fall_way = g_seats.falls.call_original;
        g_seats.mover.call_original = reinterpret_cast<void*>(&SecondMove), g_seats.falls.call_original = reinterpret_cast<void*>(&SecondFalls), g_echo.sam_entity = sam;
        Put(mover, 0x48, U(sam)), Put(mover, 0x330, U(a)), Put(a, 0x330, U(b)), Put(b, 0x1E0, U(b + 0x40)), Put(other, 0x48, U(a));
        auto* const step = reinterpret_cast<void (*)(BYTE*, float, void*, void*)>(img + kSamMover);
        auto* const falls = reinterpret_cast<bool (*)(BYTE*, void*, void*, void*)>(img + kSamFalls);
        PutD(g_seats.place, 0, 11), PutD(g_seats.place, 8, 12), PutD(g_seats.place, 16, 13), memcpy(g_seats.place + 24, straight, 36);
        g_2nd_moved = g_2nd_asked = 0;
        step(mover, 0.25f, g_2nd_said, nullptr);
        const bool alone = g_2nd_moved == 1 && !g_2nd_asked && falls(mover, nullptr, nullptr, nullptr);
        g_seats.put = g_seats.no_fall = 1;
        step(mover, 0.25f, g_2nd_said, nullptr), step(other, 0.25f, g_2nd_said, nullptr);
        const bool put = g_2nd_moved == 3 && g_2nd_asked == 1 && Rd<double>(mover, 0x618) == 11 && Rd<double>(mover, 0x620) == 12 && fabs(Rd<double>(mover, 0x628) - 13.8) < 1e-6 && Rd<float>(mover, 0x630) == 1 && !falls(mover, nullptr, nullptr, nullptr);
        PutAt<uint16_t>(mover, 0x5C1, 0), mover[0x5C0] = 1, step(mover, 0.25f, g_2nd_said, nullptr);
        const bool not_now = g_2nd_asked == 1 && g_seats.not_now == 1;
        mover[0x5C0] = 0, StandIn(kBodyTall, reinterpret_cast<const void*>(&SecondNotTall)), step(mover, 0.25f, g_2nd_said, nullptr);
        const bool no_body = g_2nd_asked == 1 && g_seats.no_body == 1;
        const LONG carried = g_seats.carried;
        StandIn(kBodyTall, reinterpret_cast<const void*>(&SecondTall)), g_2nd_mover_off = true, step(mover, 0.25f, g_2nd_said, nullptr);
        const bool slept = g_seats.carried == carried && g_seats.asleep == 1 && !Rd<uint16_t>(mover, 0x5C1);
        g_2nd_mover_off = false, g_seats.put = 0, step(mover, 0.25f, g_2nd_said, nullptr), g_seats.put = 1;
        Check(slept && carried == 1 && g_2nd_asked == 1, "second seat: a step that gives up at once has not carried him, and the place it was asked for is not left behind for a later one");
        g_2nd_moved -= 2;
        Check(alone, "second seat: on foot my Sam's step and his fall are the game's own");
        Check(put && not_now && no_body, "second seat: in the seat his step gets the place, half his height higher as the game wants it, and only his; not when the game says no");
        Put(mover, 0x330, 8), g_seats.stage = kSeatInside, step(mover, 0.25f, g_2nd_said, nullptr);
        const bool fault = g_seats.dead && !g_rides.dead && !g_echo.off && g_2nd_moved == 6 && falls(mover, nullptr, nullptr, nullptr);
        SeatStep(false, nullptr, false);
        Check(fault && g_seats.stage == kSeatOutside && !g_seats.put && !g_seats.no_fall && !SeatHolds(), "second seat: a fault in there switches off only this part, and he walks again");
        g_seats.dead = 0, g_seats.mover.call_original = move_way, g_seats.falls.call_original = fall_way, g_echo.sam_entity = sam_was, PutBack(img + kBodyTall, tall_was, 14);
        memcpy(static_cast<void*>(&g_seats), &was, sizeof(was));
    }
    {
        static BYTE bones[0x40], bone[kJoints * 0x20], model[0x3E0];
        static float now[kJoints * 12];
        static float pose_was[kJoints * 12];
        const char* const names[8] = {"JNT_C_B_000_Root", "JNT_C_B_001_Hips", "JNT_C_B_002_Spine", "JNT_L_B_001_Arm", "JNT_L_B_003_Hand", "JNT_R_B_001_Arm", "JNT_L_B_100_Leg", "JNT_R_B_100_Leg"};
        const int up[8] = {-1, 0, 1, 2, 3, 2, 1, 1};
        for (int j = 0; j < kJoints; ++j) Put(bone, static_cast<size_t>(j) * 0x20 + 0x10, U(j < 8 ? names[j] : "finger")), PutAt<int16_t>(bone, static_cast<size_t>(j) * 0x20 + 0x1C, static_cast<int16_t>(j < 8 ? up[j] : 4));
        Put(bones, 0x38, U(bone));
        memcpy(pose_was, g_body.pose, sizeof(pose_was));
        for (int j = 0; j < kJoints; ++j)
            for (int k = 0; k < 12; ++k) now[j * 12 + k] = k == 3 ? 1.0f : k == 4 ? 1.0f : 0.0f, g_body.pose[j * 12 + k] = k == 3 ? 1.0f : k == 4 ? 2.0f : 0.0f;
        float hips[3] = {};
        const SeatBones bones_was = g_seat_bones;
        const bool found = HipsOf(g_body.pose, bones, hips) && fabsf(hips[0] - 4) < 1e-6f && g_seat_bones.arm[3] && g_seat_bones.arm[4] && g_seat_bones.arm[5] && g_seat_bones.arm[40] && !g_seat_bones.arm[6] && !g_seat_bones.arm[2];
        BYTE matrices[14];
        memcpy(matrices, img + kBuildModelSpace, 14), StandIn(kBuildModelSpace, reinterpret_cast<const void*>(+[](BYTE*, int, int) {}));
        Put(model, 0xD0 + 0x30, U(now)), Put(model, 0xD0 + 0x38, U(now + kJoints * 12));
        SeatSits(model);
        const bool not_yet = now[4] == 1 && now[2 * 12 + 4] == 1;
        g_seats.weight = 500, g_seats.snap = true, SeatSits(model);
        const bool half = fabsf(now[2 * 12 + 4] - 1.5f) < 1e-5f && now[4 * 12 + 4] == 1;
        for (int j = 0; j < kJoints; ++j) now[j * 12 + 4] = 7;
        g_seats.weight = 1000, SeatSits(model);
        const bool whole = now[2 * 12 + 4] == 2 && now[6 * 12 + 4] == 2 && now[4 * 12 + 4] == 1 && now[40 * 12 + 4] == 1;
        Check(found && not_yet && half && whole, "second seat: he sits as the driver sits, with his own arms; nothing of his pose is touched on foot");
        memcpy(g_body.pose, pose_was, sizeof(pose_was)), g_seat_bones = bones_was, g_seat_pose.have = false, PutBack(img + kBuildModelSpace, matrices, 14);
        memcpy(static_cast<void*>(&g_seats), &was, sizeof(was));
    }
    {
        static BYTE sam[0x6000], him[0x400], model[0x100], file[0x40], bones[0x40], bone[kJoints * 0x20], truck_b[0x1180];
        static void* file_vt[8];
        static Line line;
        static Piece piece_was;
        static float pose_was[kJoints * 12];
        const SecondKept kept;
        memcpy(static_cast<void*>(&piece_was), &g_items.piece[2], sizeof(Piece)), memcpy(pose_was, g_body.pose, sizeof(pose_was));
        BYTE find_was[14];
        memcpy(find_was, img + kFindComponent, 14), StandIn(kFindComponent, reinterpret_cast<const void*>(&SecondFind));
        static BYTE* the_bones;
        the_bones = bones;
        file_vt[0x38 / 8] = reinterpret_cast<void*>(+[](BYTE*) { return the_bones; });
        const char* const names[2] = {"JNT_C_B_000_Root", "JNT_C_B_001_Hips"};
        for (int j = 0; j < kJoints; ++j) Put(bone, static_cast<size_t>(j) * 0x20 + 0x10, U(j < 2 ? names[j] : "x")), PutAt<int16_t>(bone, static_cast<size_t>(j) * 0x20 + 0x1C, static_cast<int16_t>(j - 1));
        Put(bones, 0x38, U(bone)), Put(file, 0, U(file_vt)), Put(model, 0, U(img + kSkinnedModelVtable)), Put(model, 0x30, U(file)), Put(him, 0xC8, U(model));
        for (int j = 0; j < kJoints; ++j)
            for (int k = 0; k < 12; ++k) g_body.pose[j * 12 + k] = k == 3 ? 1.0f : 0.0f;
        line.state = LineState::Open, line.ready = true;
        g_net.play = &line, g_pair.open = true, g_two_pcs = true, g_echo.sam_entity = g_echo.sam_model = sam, g_echo.s.bits0 = 0xA00000000, g_leave.phase = LeavePhase::Idle, g_ears.state = 1, g_body.entity = him, g_seat_bones = {};
        g_body.mix = 0, g_body.live = {4, 5, 0}, g_feet.note[4].state = kRides, g_feet.note[4].qpc = g_echo.ring[4].qpc = 99;
        Piece& q = g_items.piece[2];
        BYTE seat[0x40] = {};
        q.used = q.shown = true, q.ride = 1, q.id = 4712;
        const float size[4] = {-1.25f, -3, 1.25f, 3};
        memcpy(q.size, size, 16), PutD(q.place, 0, 500), PutD(q.place, 8, 600), PutD(q.place, 16, 5), memcpy(q.place + 24, straight, 36);
        PutD(seat, 0, 500.5), PutD(seat, 8, 600.4), PutD(seat, 16, 6), memcpy(seat + 24, straight, 36), memcpy(g_body.spot, seat, 0x40);
        PutD(sam, 0xE8, 498.2), PutD(sam, 0xF0, 600.4), PutD(sam, 0xF8, 5), memcpy(sam + 0x100, straight, 36), Put(sam, 0x80, 0);
        g_his_rides = {}, g_my_rides = {}, g_his_seat = {};
        RideRow& r = g_his_rides.row[1];
        r.number = 6, r.serial = 1, r.how = kRideDriven, r.type = 1, r.piece = 4712;
        g_his_seat.row.live = 1;
        const LONG64 ahead_was = g_time_ahead;
        auto* const ray_then = g_feet.body_ray;
        const LONG feet_then = g_feet.dead;
        g_feet.body_ray = &SecondRay, g_feet.dead = 0, g_2nd_ground = 5, g_2nd_wall[0] = g_2nd_wall[1] = g_2nd_wall[2] = false;
        void* const garage_was = Global(kRideManager);
        VhFresh(g_vh_world[1]), SetGlobal(kRideManager, g_vh_world[1].m);
        VhCar* const near_me = VhNew(g_vh_world[1], 1, 1, 100);
        VhPlace(near_me->b, 494.8, 600.4, 5);
        for (int n = 0; n < 4; ++n) VhStep(g_vh_world[1]);
        const auto steps = [&](int n) { while (n--) g_time_ahead += g_echo.freq / 60, SeatStep(true, sam, true), g_seats.carried = g_seats.carried + (g_seats.put != 0), (g_seats.put ? memcpy(sam + 0xE8, g_seats.place, 0x3C) : nullptr), PutAt<uint32_t>(g_2nd_buttons, 0x2B8, 0); };
        const auto press = [&] { PutAt<uint32_t>(g_2nd_buttons, 0x2B8, 0x100); };
        steps(40);
        const bool live = g_seats.mine.live == 1 && g_seats.ride.good && fabs(g_seats.ride.hip - 0.5) < 1e-6 && !g_seats.asks;
        PutAt<uint32_t>(g_2nd_buttons, 0x2B8, 0xFFFFFEFF), steps(1);
        const bool other_button = !g_seats.asks;
        press(), steps(1);
        const bool mine_first = !g_seats.asks && g_seats.own_near == 1;
        PutAt(near_me->b, 0x498, kRideKind), steps(20), press(), steps(1);
        Check(mine_first && g_seats.asks == 1, "second seat: the step sees a vehicle of mine beside my Sam, and leaves the button to the game");
        const bool asks = other_button && g_seats.mine.wants == 6 && g_seats.mine.ask == 1;
        g_his_seat.row.gives = 6, g_his_seat.row.heard = 1, steps(60);
        memcpy(sam + 0xE8, g_seats.place, 0x3C), steps(30);
        const bool in_it = g_seats.stage == kSeatInside && g_seats.put && g_seats.weight == 1000 && fabs(Rd<double>(g_seats.place, 0) - 499.5) < 0.01 && SeatHolds() && !g_seats.dead;
        g_leave.phase = LeavePhase::Clear, steps(1);
        const bool holds = SeatHolds();
        steps(40);
        const bool leaves = holds && !SeatHolds() && g_seats.stage == kSeatOutside && g_seats.outs[kSeatLeaves] == 1;
        g_leave.phase = LeavePhase::Idle;
        r.type = 2, steps(40), press(), steps(1);
        const bool no_bike = g_seats.asks == 1;
        r.type = 1, g_feet.note[4].state = 1, steps(40), press(), steps(1);
        const bool not_driven = g_seats.asks == 1;
        Put(truck_b, 0, U(img + 0x33AF800)), PutD(truck_b, 0xE8, 500), PutD(truck_b, 0xF0, 600), PutD(truck_b, 0xF8, 5), memcpy(truck_b + 0x100, straight, 36);
        Put(sam, 0x80, U(truck_b)), memcpy(sam + 0xE8, seat, 0x3C), g_ears.state = 14;
        RideMine& m = g_my_rides.ride[3];
        m.v = truck_b, m.row.number = 9, m.row.type = 1, m.row.how = kRideDriven;
        g_his_seat.row = {1, 0, 9, 4, 0, 0, 0, 0};
        const LONG64 poses_was = *g_my_poses;
        if (!poses_was) *g_my_poses = 1;
        PoseRecord& mine = g_my_ring[(*g_my_poses - 1) % kRing];
        static BYTE joints_was[sizeof(mine.joints)];
        memcpy(joints_was, mine.joints, sizeof(joints_was)), memcpy(mine.joints, g_body.pose, sizeof(joints_was));
        steps(60);
        const bool gives = g_seats.mine.gives == 9 && g_seats.mine.heard == 4 && !g_seats.carries;
        g_his_seat.row.sits = 1, steps(2);
        const bool carries = g_seats.carries && fabs(Rd<double>(g_seats.beside, 0) - 499.5) < 0.01;
        line.state = LineState::Closed, steps(1);
        const bool closed = !g_seats.carries && !g_seats.mine.gives;
        if (!live || !asks || !in_it || !leaves || !no_bike || !not_driven || !gives || !carries || !closed) printf("      (%d %d %d %d %d %d %d %d %d dead %ld)\n", live, asks, in_it, leaves, no_bike, not_driven, gives, carries, closed, g_seats.dead);
        Check(live && asks, "second seat: the step finds the seat of the truck he drives, and the game's own button for getting on asks for it, no other");
        Check(in_it && leaves, "second seat: he sits, and after Disconnect was pressed the save waits until he is out");
        Check(no_bike && not_driven, "second seat: a tri-cruiser has none, and a truck nobody drives neither");
        Check(gives && carries && closed && !g_seats.dead, "second seat: my Sam drives: he may sit with me, is carried when he does, and not without the line");
        Put(sam, 0x80, 0), PutD(sam, 0xE8, 500), PutD(sam, 0xF0, 600), PutD(sam, 0xF8, 6), memcpy(g_seats.place, sam + 0xE8, 0x3C), g_seats.stage = kSeatInside, g_seats.hangs = 1, g_seats.dead = 1, steps(2);
        const bool in_air = SeatHolds() && !g_seats.put && g_seats.stage == kSeatOutside;
        PutD(sam, 0xF8, 5), steps(1);
        const bool down = !SeatHolds();
        g_seats.hangs = 1, SeatStep(false, nullptr, false);
        Check(in_air && down && !SeatHolds() && !g_seats.down_dead, "second seat: after a fault he is let go at once, and counts as out when he is on the ground, or when the world is gone");
        VhFresh(g_vh_world[1]), SetGlobal(kRideManager, garage_was), g_feet.body_ray = ray_then, g_feet.dead = feet_then;
        memcpy(mine.joints, joints_was, sizeof(joints_was)), *g_my_poses = poses_was, g_time_ahead = ahead_was;
        memcpy(static_cast<void*>(&g_items.piece[2]), &piece_was, sizeof(Piece)), memcpy(g_body.pose, pose_was, sizeof(pose_was)), PutBack(img + kFindComponent, find_was, 14);
        g_his_rides = {}, g_my_rides = {}, g_his_seat = {}, g_seat_bones = {};
        memcpy(static_cast<void*>(&g_seats), &was, sizeof(was));
    }
    {
        static RideWatch w;
        w = {};
        LONG64 now = 5000 * g_echo.freq;
        alignas(16) BYTE car[0x40] = {};
        const float car_turn[9] = {0, -1, 0, 1, 0, 0, 0, 0, 1};
        PutD(car, 0, 1000), PutD(car, 8, 2000), PutD(car, 16, 30), memcpy(car + 24, car_turn, 36);
        double me[3] = {1000, 1990, 30};
        const int from = g_events_written;
        g_event_count = 0;
        for (int i = 0; i < 180; ++i) now += g_echo.freq / 60, me[1] += 3.0 / 60 * (i >= 60), RideWatchStep(w, me, i < 120 ? 1 : 13, nullptr, 0, now);
        const bool quiet = g_events_written == from;
        me[2] = 31;
        for (int i = 0; i < 200; ++i) now += g_echo.freq / 60, g_event_count = 0, RideWatchStep(w, me, 14, car, 1, now);
        const int lines = g_events_written - from;
        bool side = false, seat = false, fits = true;
        for (int i = from; i < from + lines; ++i) {
            const char* const e = g_events[i % kEvents];
            side = side || strstr(e, ": 7.") || strstr(e, "s 7."), seat = seat || strstr(e, "state 14: 4.0 0.0 1.0"), fits = fits && strlen(e) < 395;
        }
        if (!(quiet && lines >= 5 && lines < 12 && side && seat && fits)) for (int i = from; i < from + lines; ++i) printf("      %s\n", g_events[i % kEvents]);
        Check(quiet && lines >= 5 && lines < 12 && side && seat && fits, "getting on: the log tells from which side of the vehicle, how fast and by which way he came to the seat, once");
        for (int i = 0; i < 6000; ++i) now += g_echo.freq / 60, RideWatchStep(w, me, 14, i % 200 < 100 ? car : nullptr, 1, now);
        const int most = g_events_written;
        for (int i = 0; i < 600; ++i) now += g_echo.freq / 60, RideWatchStep(w, me, 14, i % 200 < 100 ? car : nullptr, 1, now);
        RideWatchStep(w, nullptr, 0, nullptr, 0, now);
        Check(w.told == kWatchTold && g_events_written == most && !w.count, "getting on: told so many times in a session and no more");
    }
    {
        const SeatRow good = {1, 0, 3, 5, 1, 0, 0, 0};
        int refused = 0, wrong = 0;
        const auto bad = [&](auto change) { SeatRow r = good; change(r), ++wrong, refused += !GoodSeat(r); };
        bad([](SeatRow& r) { r.live = 2; }), bad([](SeatRow& r) { r.to = 1; }), bad([](SeatRow& r) { r.wants = -1; }), bad([](SeatRow& r) { r.sits = 2; }), bad([](SeatRow& r) { r.wants = 0; }), bad([](SeatRow& r) { r.gives = -4; }), bad([](SeatRow& r) { r.why = kSeatWhys; });
        Check(GoodSeat(good) && refused == wrong, "second seat: rows that make no sense are refused");
    }
}
