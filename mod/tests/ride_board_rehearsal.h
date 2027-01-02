#pragma once

static int g_bd_asked = 0;
static void BdCargo(BYTE*, BYTE*) { ++g_bd_asked; }
static void RideBoardRehearsal(BYTE* img) {
    const uint64_t fade[2] = {Rd<uint64_t>(img, 0x33AF800 + 0x1C8), Rd<uint64_t>(img, 0x33AB6B8 + 0x1C8)};
    const bool on_was = g_rides.on, two_was = g_two_pcs;
    VhIn(img);
    VhPair& p = g_vh_pair;
    VhStart(p);
    VhCar* const mine = VhNew(g_vh_world[0], kBoardRide, 1, 100);
    BYTE* const b = mine->b;
    VhPlace(b, 1000, 1000, 10), p.rides[0] = b, VhRun(p, 60);
    const bool drives = p.his[1].row[0].type == kBoardRide && p.his[1].row[0].how == kRideDriven && !g_vh_world[1].made;
    p.rides[0] = nullptr, VhRun(p, 90);
    const auto at = [&] { const VhCar* const c = VhHis(g_vh_world[1]); return c && c->seen ? Rd<double>(c->b, 0xE8) : -1; };
    const VhCar* const c = VhHis(g_vh_world[1]);
    Check(drives && c && at() == 1000 && Rd<int>(c->b, 0x490) == kBoardRide && Rd<int>(c->b, 0x498) == kRideKind && !g_vh_world[1].wrong_order, "Coffin Board: he gets off it, and a real one stands here");
    VhRun(p, 60);
    bool open = false, stands = false;
    for (const RideStand& s : p.his[1].stand) open = open || (s.v && s.open), stands = stands || s.state == kRideStands;
    p.rides[0] = b, VhRun(p, 60);
    bool open_then = false;
    for (const RideStand& s : p.his[1].stand) open_then = open_then || (s.v && s.open);
    p.rides[0] = nullptr, VhRun(p, 120);
    Check(stands && open && !open_then, "Coffin Board: my Sam gets onto it while it stands alone, and nobody but its owner while he rides it");
    VhPlace(b, 1000.04, 1000, 10), VhRun(p, 120);
    const bool little = at() == 1000;
    VhPlace(b, 1000.08, 1000, 10), VhRun(p, 120);
    if (!little || at() != 1000.08) printf("      (%d, at %.2f)\n", little, at());
    Check(little && at() == 1000.08 && VhKind(g_vh_world[1], kRideKind) == 1, "Coffin Board: eight centimetres are already another place, four are not");

    const int made = g_vh_world[1].made;
    BYTE some[8] = {};
    Put(b, 0x80, U(some));
    bool none = true;
    VhRun(p, 60);
    for (int i = 0; i < 20; ++i) VhPlace(b, 1001 + i, 1000, 10.5), VhRun(p, 15), VhRun(p, i % 5 ? 0 : 120), none = none && !VhKind(g_vh_world[1], kRideKind);
    Put(b, 0x80, 0), VhPlace(b, 1020, 1000, 10), VhRun(p, 150);
    Check(none && at() == 1020 && g_vh_world[1].made == made + 1, "Coffin Board: while he pulls it behind him none stands here, not even when he rests; put down, one does");
    VhStart(p);
    VhCar* const pulled = VhNew(g_vh_world[0], kBoardRide, 1, 100);
    VhPlace(pulled->b, 5010, 5000, 0), Put(pulled->b, 0x80, U(some));
    RidesMine list = {};
    RidesIn in = {};
    in.now = p.now, in.tells = true, in.area = 100, memcpy(in.sam, p.sam[0], 24);
    VhRun(p, 5), VhUse(g_vh_world[0]), Put(pulled->b, 0x98, 0x8000002), RidesNear(list, in);
    const int while_pulled = list.near_ones;
    Put(pulled->b, 0x80, 0), RidesNear(list, in);
    if (while_pulled || list.near_ones != 1) printf("      (%d, %d)\n", while_pulled, list.near_ones);
    Check(!while_pulled && list.near_ones == 1, "Coffin Board: one beside me that nobody rides is told, but not one that somebody pulls");
    VhCar* const truck = VhNew(g_vh_world[0], kTruckRide, 1, 100);
    Put(truck->b, 0x80, U(some));
    Check(!BoardPulled(truck->b), "Coffin Board: a truck that stands on something is not pulled");

    VhStart(p);
    for (int i = 0; i < kBoardsMost; ++i) VhPlace(VhNew(g_vh_world[1], kBoardRide, 1, 100)->b, 50 * i, 700, 0);
    VhCar* const one = VhNew(g_vh_world[0], kBoardRide, 1, 100);
    VhPlace(one->b, 900, 900, 10), p.rides[0] = one->b, VhRun(p, 30), p.rides[0] = nullptr, VhRun(p, 90);
    const bool full = !g_vh_world[1].made && p.his[1].no_room > 0;
    g_vh_world[1].car[3].going = 1, VhRun(p, 90);
    Check(full && g_vh_world[1].made == 1, "Coffin Board: where there is no room for another, none is asked for until there is");

    auto* const cargo = reinterpret_cast<void (*)(BYTE*, BYTE*)>(img + kBoardCargo);
    void* const way = g_rides.cargo.call_original;
    g_rides.cargo.call_original = reinterpret_cast<void*>(&BdCargo);
    const LONG kept = g_rides.no_cargo;
    PutAt<int>(one->b, 0x498, kRideKind), cargo(some, one->b);
    const bool his = !g_bd_asked && g_rides.no_cargo == kept + 1;
    PutAt<int>(one->b, 0x498, 1), cargo(some, one->b);
    g_rides.cargo.call_original = way;
    Check(his && g_bd_asked == 1 && g_rides.no_cargo == kept + 1, "Coffin Board: his never gets a place in my cargo, which goes into my save; mine does as ever");
    for (VhGame& g : g_vh_world) VhFresh(g);
    g_two_pcs = two_was, g_rides.on = on_was;
    VhOut(img, fade);
}
