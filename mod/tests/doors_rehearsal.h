#pragma once

struct DrStation {
    BYTE s[0x100], e[0x130], recipe[0xA0];
};
static void DrFresh(DrStation& w, uint64_t name, bool gate, double x) {
    memset(static_cast<void*>(&w), 0, sizeof(w));
    Put(w.s, 0x48, U(w.e)), Put(w.s, 0x50, U(w.recipe)), Put(w.e, 0x10, name), Put(w.e, 0x18, name * 3), PutD(w.e, 0xE8, x), PutD(w.e, 0xF0, 50), PutD(w.e, 0xF8, 10);
    const float reach = 20;
    const int parts = gate ? 2 : 0;
    memcpy(w.recipe + 0x20, &reach, 4), memcpy(w.recipe + 0x80, &parts, 4);
    DoorRequest(w.s, kNoRequest, 0);
}
static void DrPlace(BYTE* e, uint64_t name, double z) {
    memset(e, 0, 0x130);
    const float turn[9] = {1, 0, 0, 0, 1, 0, 0, 0, 1};
    Put(e, 0x10, name), Put(e, 0x18, name * 3), PutD(e, 0xE8, 100), PutD(e, 0xF0, 50), PutD(e, 0xF8, z), memcpy(e + 0x100, turn, 36);
}

static void DoorsRehearsal(BYTE* img) {
    Doors& all = g_doors;
    NearPage& page = g_echo.page;
    const Detour held[3] = {all.hides, all.moves, all.meets};
    const size_t used = page.used;
    Check(all.on && !all.no_room && held[0].written && held[1].written && held[2].written, "doors: the game's code is as it was read");
    all.hides.Disable(), all.moves.Disable(), all.meets.Disable();
    const BYTE place_own[16] = {0x48, 0x89, 0x5C, 0x24, 0x08, 0x48, 0x89, 0x74, 0x24, 0x10, 0x57, 0x48, 0x83, 0xEC, 0x20, 0x48};
    BYTE place_now[16];
    memcpy(place_now, img + kPlaceEntity, 16), PutBack(img + kPlaceEntity, place_own, 16);
    bool off = true;
    for (const uint32_t at : {kStationHides, 0x1E8AA64u, 0x1E8AA77u, 0x1E8A561u, 0x1E8A90Bu, 0x1E8A917u, 0x1E8B2B8u, kPlateUpdate, 0xBF2DA2u, 0xBF2DB0u, kPlaceEntity, kQueryMeets, 0x2440955u, kEntityBody, kBodyLayerSet, kBodyBox, kPlayerTo}) {
        const BYTE was = img[at], other = static_cast<BYTE>(was ^ 1);
        PutBack(img + at, &other, 1), PrepareDoors(page), off = off && !all.on && page.used == used, PutBack(img + at, &was, 1);
    }
    Check(off, "doors: one byte that differs, and only this part stays off");
    page.used = NearPage::kSize - 8, PrepareDoors(page);
    Check(!all.on && all.no_room && page.used == NearPage::kSize - 8, "doors: no room for it, and it stays off");
    page.used = used, PutBack(img + kPlaceEntity, place_now, 16);

    const LONG64 f = g_echo.freq, tick = f / 60;
    static Doors host, guest;
    static DrStation hs, gs;
    LONG64 now = 5000 * f;
    double me[3] = {300, 50, 10};
    DoorsIn hi = {true, false, 0, 0, me, nullptr}, gi = {true, false, 0, 0, me, nullptr};
    const auto tell = [&](Doors& from, Doors& to, bool lost = false) {
        TellDoors(from, true, now);
        for (int i = 0; i < kDoors; ++i) to.now[i] = lost ? DoorRow{} : from.mine[i];
    };
    const auto station = [&](Doors& d, DrStation& w, DoorsIn in, bool hide) { return in.now = now, StationStep(d, w.s, hide, in); };
    const auto asks = [](const DrStation& w, BYTE want) { return w.s[0x9C] == want && w.s[0xA8] == want; };
    host = {}, guest = {}, DrFresh(hs, 77, false, 100), DrFresh(gs, 77, false, 100);
    bool quiet = !station(host, hs, hi, false) && station(guest, gs, gi, true);
    tell(host, guest), quiet = quiet && !host.told && station(guest, gs, gi, true) && asks(gs, kNoRequest);
    Check(quiet, "doors: outside a scene nobody is told anything, and a lift that is not there yet in my story stays away");
    hi.scene = true, DoorRequest(hs.s, 5, 1);
    const bool own = !station(host, hs, hi, false) && asks(hs, 5);
    tell(host, guest);
    const bool shown = !station(guest, gs, gi, true) && asks(gs, 5) && gs.s[0x9D] == 1;
    Check(own && host.told == 1 && shown && guest.shown == 1, "doors: he rides down: the lift of this place is there for me too and does what it does for him");
    DoorRequest(hs.s, 4, 0), now += tick, station(host, hs, hi, false), tell(host, guest);
    Check(None(guest.now[0].who), "doors: what only the game's own start asks for is not told");
    DoorRequest(hs.s, kNoRequest, 0), now += tick, station(host, hs, hi, false), tell(host, guest);
    bool rests = !station(guest, gs, gi, true) && asks(gs, kRestRequest);
    now += 2 * f, rests = rests && !station(guest, gs, gi, true) && asks(gs, kRestRequest);
    now += 2 * f;
    const bool gone = station(guest, gs, gi, true) && asks(gs, kNoRequest);
    Check(rests && gone, "doors: his scene is over: three seconds at rest, then it is away again as my story has it");
    DoorRequest(hs.s, 6, 0), station(host, hs, hi, false), tell(host, guest), DoorRequest(gs.s, 3, 0);
    const bool mine_first = !station(guest, gs, gi, false) && asks(gs, 3);
    DoorRequest(gs.s, kNoRequest, 0), gi.plays = false;
    const bool alone = station(guest, gs, gi, true) && asks(gs, kNoRequest);
    gi.plays = true, station(guest, gs, gi, false), gi.plays = false, now += tick;
    const bool lost = !station(guest, gs, gi, false) && asks(gs, kNoRequest);
    gi.plays = true;
    Check(mine_first && alone && lost, "doors: what my own game asks for comes first; without him nothing is changed and nothing stays behind");
    DrFresh(gs, 77, true, 100), me[0] = 110;
    DoorRequest(hs.s, 0, 0), station(host, hs, hi, false), tell(host, guest);
    const bool open_for_me = !station(guest, gs, gi, false) && asks(gs, kNoRequest) && guest.kept_open == 1;
    me[0] = 130;
    const bool shuts = !station(guest, gs, gi, false) && asks(gs, 0);
    me[0] = 110, DoorRequest(hs.s, 1, 0), DrFresh(gs, 77, true, 100), station(host, hs, hi, false), tell(host, guest);
    Check(open_for_me && shuts && !station(guest, gs, gi, false) && asks(gs, 1), "doors: a gate never shuts on me because his does, but it opens for both");

    DoorRow bad = {};
    bad.kind = kDoorPlate, bad.who.lo = 5, bad.want = kNoRequest, bad.at = 9;
    bool good = GoodDoor(bad);
    const auto refuses = [&](auto change) { DoorRow r = bad; change(r); return !GoodDoor(r); };
    good = good && refuses([](DoorRow& r) { r.off[2] = NAN; }) && refuses([](DoorRow& r) { r.off[2] = -61; }) && refuses([](DoorRow& r) { r.who = {}; }) && refuses([](DoorRow& r) { r.once = 2; }) && refuses([](DoorRow& r) { r.at = -1; });
    good = good && refuses([](DoorRow& r) { r.at = 0; }) && refuses([](DoorRow& r) { r.want = 3; }) && refuses([](DoorRow& r) { r.kind = 3; }) && refuses([](DoorRow& r) { r.kind = kDoorStation; }) && refuses([](DoorRow& r) { r.kind = kDoorStation, r.want = 4; });
    Check(good, "doors: a row that cannot be is refused");

    alignas(16) static BYTE he[0x130], ge[0x130];
    alignas(16) BYTE place[0x40];
    host = {}, guest = {}, hi = {true, false, 0, 0, nullptr, nullptr}, gi = {true, false, 0, 0, me, nullptr}, me[0] = 300;
    DrPlace(he, 9, 20), DrPlace(ge, 9, 20);
    double on_it[3] = {100, 50, 20}, depth = 0;
    const auto step = [&](Doors& d, BYTE* e, DoorsIn in) {
        in.now = now;
        const bool puts = PlateStep(d, e, in, place);
        if (puts) memcpy(e + 0xE8, place, 0x40);
        return puts;
    };
    const auto z = [](const BYTE* e) { return Rd<double>(e, 0xF8); };
    bool still = true;
    for (int i = 0; i < 60; ++i) now += tick, still = !step(host, he, hi) && !step(guest, ge, gi) && still, tell(host, guest);
    Check(still && !host.told && !memcmp(he, ge, 0x130), "lift: at rest nothing is moved and nothing told");
    hi.scene = true, hi.me = on_it, gi.him = nullptr;
    double worst = 0, jump = 0, before = 20;
    LONG64 sent = 0;
    int changes = 0;
    const auto ride = [&](double speed, double seconds, bool feet) {
        for (int i = 0; i < static_cast<int>(seconds * 60); ++i) {
            now += tick, depth += speed / 60, on_it[2] = 20 + depth, PutD(he, 0xF8, 20 + depth);
            step(host, he, hi), tell(host, guest);
            changes += guest.now[0].at != sent, sent = guest.now[0].at;
            gi.shown = now - f / 5;
            double seen[3] = {100, 50, 20 + (speed < 0 ? fmin(0.0, depth - speed * 0.2) : depth - speed * 0.2)};
            gi.him = feet ? seen : nullptr, step(guest, ge, gi);
            if (i > 40) worst = fmax(worst, fabs(z(ge) - seen[2]));
            jump = fmax(jump, fabs(z(ge) - before)), before = z(ge);
        }
    };
    ride(-1, 4, false);
    Check(host.told == 1 && guest.lowered == 1 && worst < 0.03 && jump < 0.05 && changes <= 42, "lift: it goes down for me as it does for him, smoothly, told ten times a second at the most");
    worst = 0, ride(-1, 1, true);
    Check(worst < 0.001 && guest.now[0].once == 1, "lift: and it is right under his feet");
    hi.scene = false, PutD(he, 0xF8, 20), now += tick, step(host, he, hi), tell(host, guest), step(guest, ge, gi);
    int up = 0;
    bool within = true;
    while (guest.plate[0].moved && up < 600) before = z(ge), now += tick, step(guest, ge, gi), within = within && z(ge) - before < 2.0 / 60 + 1e-9 && z(ge) <= 20 + 1e-9, ++up;
    Check(within && up > 100 && up < 200 && z(ge) == 20 && !memcmp(ge + 0xE8, guest.plate[0].home, 0x40), "lift: empty it comes up slowly, and stands where it stood, to the last bit");

    Plate p = {};
    Hole h = {};
    p.who.lo = 9, p.known = p.moved = p.solid = true, p.wide = 4.35, memcpy(p.home, ge + 0xE8, 0x40), p.off[2] = -2, h.floors = 1;
    double sam[3] = {110, 50, 20};
    const bool beside = !HoleStep(h, p, sam, now) && !h.open;
    sam[0] = 103;
    const bool opens = HoleStep(h, p, sam, now) && h.open && !h.fell;
    sam[2] = 18, HoleStep(h, p, sam, now);
    Check(beside && opens && h.fell, "shaft: beside it the floor holds, over it there is none, and he falls in");
    float way[4] = {1, 0, -0.01f, 7}, inside[4] = {0.2f, 0, 0.25f, 7};
    const bool wall = StaysInHole(h, sam, way) && fabs(sam[0] + way[0] - (100 + 4.35 - kHoleEdge)) < 1e-5 && way[1] == 0 && way[3] == 7;
    sam[0] = 100;
    const bool free_way = !StaysInHole(h, sam, inside) && inside[0] == 0.2f && inside[2] == 0.25f;
    Check(wall && free_way, "shaft: he cannot walk out through its wall, and moves as he likes in it");
    p.off[2] = -1.9, HoleStep(h, p, sam, now);
    float lifted[4] = {0, 0, 0, 0};
    const bool lifts = StaysInHole(h, sam, lifted) && fabs(lifted[2] - 0.1) < 1e-5;
    sam[2] = 20.5;
    float above[4] = {9, 0, 0, 0};
    Check(lifts && !StaysInHole(h, sam, above) && above[0] == 9, "shaft: the plate takes him up with it; above the floor nothing holds him");
    sam[2] = 19.97, p.solid = false;
    const bool shut = !HoleStep(h, p, sam, now) && !h.open;
    now += f;
    Check(shut && !HoleRescues(h, sam, now) && !h.fell, "shaft: he is up again: the floor is back and nobody is moved");
    p.solid = true, sam[2] = 18.5, HoleStep(h, p, sam, now), sam[2] = 10, HoleStep(h, p, sam, now);
    const bool waits = !h.open && h.fell && !HoleRescues(h, sam, now);
    now += f;
    Check(waits && !HoleRescues(h, nullptr, now) && HoleRescues(h, sam, now) && !HoleRescues(h, sam, now), "shaft: below the plate he is lost, and is put back on the floor, once");
    HoleStep(h, p, sam, now), sam[2] = 18.5, HoleStep(h, p, sam, now), p.solid = false, HoleStep(h, p, sam, now), sam[0] = 900, now += f;
    Check(!HoleRescues(h, sam, now), "shaft: somebody who is far away by then is left alone");
    p.solid = true, sam[0] = 100, h.floors = 0;
    Check(!HoleStep(h, p, sam, now), "shaft: a floor that is not known stays");

    alignas(16) static BYTE body[0x80];
    BYTE floor[0x60] = {}, other[0x60] = {};
    static uint8_t (*const yes)(void*, const BYTE*) = [](void*, const BYTE*) -> uint8_t { return 1; };
    all = {}, all.meets.call_original = reinterpret_cast<BYTE*>(yes), all.hole.floor[0] = floor, all.hole.floors = 1, Put(body, 0x50, U(floor));
    const bool holds = QueryMeetsHook(nullptr, body) == 1;
    all.hole.open = 1;
    const bool open = QueryMeetsHook(nullptr, body) == 0;
    Put(body, 0x50, U(other));
    const bool rest = QueryMeetsHook(nullptr, body) == 1;
    Put(body, 0x50, U(floor)), all.dead = 1;
    Check(holds && open && rest && QueryMeetsHook(nullptr, body) == 1, "shaft: only this floor is gone, only while the shaft is open, and not after a fault");
    all = {}, all.hole.open = 1, all.hole.wide = 4, all.hole.low = -1;
    const double from[3] = {0, 0, -1};
    float go[4] = {9, 0, 0, 0}, wants[4] = {1, 2, 3, 4}, front[4] = {0, 1, 0, 0}, top[4] = {0, 0, 1, 0}, got[4];
    BYTE walker[0x50] = {};
    static BYTE my_own[0x400];
    void* const sam_was = g_echo.sam_entity;
    g_echo.sam_entity = my_own, Put(walker, 0x48, U(my_own));
    const bool other_one = !ShaftStep(body, 0.016f, {from, go, wants, front, top}, got) && go[0] == 9;
    const bool mine = g_echo.sam_entity && ShaftStep(walker, 0.016f, {from, go, wants, front, top}, got) == false && go[0] == 9;
    go[0] = 5;
    const bool stops = ShaftStep(walker, 0.016f, {from, go, wants, front, top}, got) && fabsf(go[0] - 3.6f) < 1e-5f && got[0] < wants[0];
    const bool fault = !ShaftStep(reinterpret_cast<const BYTE*>(0x10), 0.016f, {from, go, wants, front, top}, got) && all.dead;
    g_echo.sam_entity = sam_was;
    Check(other_one && mine && stops && fault, "shaft: only my own Sam is stopped, and a fault switches this part off while the game walks on");
    all = {}, all.hides = held[0], all.moves = held[1], all.meets = held[2], all.on = all.hides.Enable() && all.moves.Enable() && all.meets.Enable();
}
