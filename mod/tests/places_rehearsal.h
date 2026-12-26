#pragma once

#include <utility>

static BYTE g_pl_gate[0x260], g_pl_gate_recipe[0x100], g_pl_station[0x400], g_pl_zone[3][0x200], g_pl_state[0x200];
static int g_pl_porters = 0, g_pl_lists = 0, g_pl_hidden = 0;
static bool g_pl_enemy = false;
static char g_pl_facts[200];
static void PCount(BYTE* gate) {
    for (uint32_t z : {0xD8u, 0x140u, 0x1A8u}) {
        if (gate[z + 0x62]) continue;
        memcpy(gate + z + 0x24, gate + z + 0x20, 4);
        const int n = z == 0xD8 ? g_pl_porters : 0;
        memcpy(gate + z + 0x20, &n, 4), memset(gate + z + 0x28, 0, 24);
        if (n) PutD(gate, z + 0x28, 1000.5), PutD(gate, z + 0x30, 2000), PutD(gate, z + 0x38, 50);
    }
}
static int PZones(void*, const BYTE* ids, BYTE* out) {
    ++g_pl_lists;
    if (Rd<int>(ids, 0) != 3 || Rd<int>(out, 0) != 0 || Rd<int>(out, 4) < 3) return Note("list-WRONG "), 0;
    for (int i = 0; i < 3; ++i) Put(Rd<BYTE*>(out, 8), i * 8, reinterpret_cast<uint64_t>(g_pl_zone[i]));
    const int three = 3;
    memcpy(out, &three, 4);
    return 3;
}
static uint8_t PInside(const double* at, const BYTE* zone, uint8_t exact) { return exact == 1 && fabs(at[0] - 1000) < (zone[0x148] == 0 ? 2 : zone[0x148] == 1 ? 6 : 12); }
static uint8_t PGetFact(BYTE* facts, const BYTE* who, const void* fact) {
    if (facts != g_pl_state + 8 || who != g_img + kEverybody) return Note("ask-WRONG "), 0;
    return fact == g_pl_gate ? g_pl_enemy : fact == g_pl_zone ? g_pl_hidden != 0 : 0;
}
static void PSetFact(BYTE*, const BYTE* who, const void* fact, uint8_t on) { strcat_s(g_pl_facts, who == g_pl_station + 0x10 && fact == g_pl_state ? on ? "near " : "away " : "WRONG "); }
static void PShow(BYTE* e, uint8_t on) { strcat_s(g_pl_facts, e != g_pl_station ? "WRONG " : on ? "show " : "hide "); }
static uint8_t PNobody(BYTE*, float) { return 0; }
static uint8_t PSam(BYTE*, float) { return 1; }
static int g_pl_game = 0;
static void PlTell(BYTE* queue, BYTE* lock, const BYTE* message, int) {
    strcat_s(g_pl_facts, queue != g_pl_station + 0x2D0 || lock != g_pl_station + 0x2A8 || Rd<uint32_t>(message, 0x10) != 0x4DD0A7CC ? "WRONG " : message[0x18] ? "open " : "close ");
}
static void PlWake(BYTE* e) { if (e != g_pl_station) Note("wake-WRONG "); }
static void PTerminal(BYTE* t) { ++g_pl_game, t[0x78] = 0; }

static BYTE g_pl_shelter[0x400], g_pl_spray[0x80], g_pl_spray_recipe[0x40], g_pl_shape[0x160], g_pl_shape2[0x160], g_pl_zone_a[0x80], g_pl_zone_b[0x80];
static BYTE g_pl_gen[0x400], g_pl_charger[0xA0], g_pl_charger_recipe[0x40], g_pl_bridge[0x400], g_pl_chiral[0x60], g_pl_chiral_recipe[0x40], g_pl_walk[0x200];
static BYTE *g_pl_img = nullptr, *g_pl_body = nullptr;
static const BYTE *g_pl_msg = nullptr, *g_pl_unlinked = nullptr;
static char g_pl_heard[300];
static int g_pl_links = 0, g_pl_fact = 0;
static bool g_pl_sam_on = false;
static void* PFind(BYTE* parts, const BYTE* type) {
    const BYTE* e = parts - 0xA0;
    const uint32_t t = static_cast<uint32_t>(type - g_pl_img);
    return e == g_pl_shelter && t == kSprayType ? g_pl_spray : e == g_pl_bridge && t == kDetectorType ? g_pl_walk : nullptr;
}
static uint8_t PInShelter(const double* at, const BYTE* shape, uint8_t exact) {
    const double reach = shape == g_pl_shape ? 5.5 : shape == g_pl_shape2 ? 8 : -1;
    return exact == 1 && fabs(at[2] - 50.9) < 1e-9 && fabs(at[0] - 1000) < reach && fabs(at[1] - 2000) < reach;
}
static void PTellShelter(BYTE* queue, BYTE* lock, const BYTE* m, int) {
    const bool right = queue == g_pl_shelter + 0x2D0 && lock == g_pl_shelter + 0x2A8 && Rd<BYTE*>(m, 0) == g_pl_img + kNotifyVtable && !m[8];
    const uint32_t id = Rd<uint32_t>(m, 0x10);
    const bool on = id == kSprayOn && Rd<float>(m, 0x18) == 4 && Rd<float>(m, 0x20) == 3, off = id == kSprayOff && !Rd<uint64_t>(m, 0x18) && !Rd<uint64_t>(m, 0x20);
    strcat_s(g_pl_heard, !right ? "WRONG " : on ? "on " : off ? "off " : "WRONG ");
}
static void PGame2(BYTE*, void*) { ++g_pl_game; }
static void PNothing2(BYTE*, void*) {}
static void PLink(BYTE*) { ++g_pl_links; }
static void PUnlink(BYTE* r) { --g_pl_links, g_pl_unlinked = r; }
static BYTE* g_pl_to = nullptr;
static int g_pl_charged = 0;
static void PCharge(BYTE*, BYTE*, float seconds, BYTE*) { g_pl_charged += seconds == 0.5f ? 1 : 100; }
static void PSendLater(BYTE* e, const BYTE* m, int mode) {
    const bool right = e == g_pl_gen && mode == 1 && Rd<BYTE*>(m, 0) == g_pl_img + kLineVtable && !m[8] && !Rd<uint32_t>(m, 0x10) && g_pl_links == 2 &&
                       Rd<BYTE*>(m, 0x18) == g_pl_gen + 0x20 && Rd<const BYTE*>(m, 0x30) == m + 0x18 && Rd<BYTE*>(m, 0x38) == (g_pl_to ? g_pl_to : g_pl_body) + 0x20 && Rd<const BYTE*>(m, 0x50) == m + 0x38;
    g_pl_msg = m, strcat_s(g_pl_heard, right ? "line " : "WRONG ");
}
static void PBridgeFact(BYTE*, const BYTE* who, const void* fact, uint8_t on) {
    if (who != g_pl_station + 0x10 || fact != g_pl_state) return void(strcat_s(g_pl_heard, "WRONG "));
    if (on != g_pl_fact) g_pl_fact = on, strcat_s(g_pl_heard, on ? "on " : "off ");
}
static void PChiralGame(BYTE* c, void*) {
    const uint8_t s = g_pl_sam_on;
    if (s != c[0x5C]) PBridgeFact(nullptr, g_pl_station + 0x10, g_pl_state, s), c[0x5C] = s;
}
static BYTE g_pl_tower[0x400], g_pl_odr[0x60], g_pl_odr_recipe[0x40], g_pl_fx[6][0x300], g_pl_player[0x700], g_pl_list[0x48];
static BYTE* g_pl_players[1];
static int g_pl_fx_made = 0, g_pl_fx_freed = 0;
static void POdradek(BYTE* c, void*) {
    const BYTE *r = Rd<BYTE*>(c, 0x30), *e = Rd<BYTE*>(c, 0x48), *pl = nullptr;
    BYTE* list = Global(kPlayerList);
    for (int i = 0; list && i < Rd<int>(list, 0x38); ++i)
        if (!Rd<int>(Rd<BYTE**>(list, 0x40)[i], 0x70)) pl = Rd<BYTE**>(list, 0x40)[i];
    if (!pl) return;
    const float dx = static_cast<float>(Rd<double>(pl, 0x650) - Rd<double>(e, 0xE8)), dy = static_cast<float>(Rd<double>(pl, 0x658) - Rd<double>(e, 0xF0)),
                dz = static_cast<float>(Rd<double>(pl, 0x660) - Rd<double>(e, 0xF8)), reach = Rd<float>(r, 0x30);
    BYTE* fx = Rd<BYTE*>(c, 0x50);
    if (!c[0x58] && dx * dx + dy * dy + dz * dz < reach * reach) {
        if (!fx) fx = g_pl_fx[g_pl_fx_made++ % 6], memset(fx, 0, 0x300), Put(fx, 0x10, reinterpret_cast<uint64_t>(e)), Put(c, 0x50, reinterpret_cast<uint64_t>(fx));
        fx[0x2AC] = 1, fx[0x2AD] = 0;
    } else if (fx) {
        if (fx[0x2AC]) fx[0x2AC] = 0;
        else fx[0x2AD] = 1, Put(c, 0x50, 0), ++g_pl_fx_freed;
    }
}

static BYTE g_pl_res[0x60], g_pl_sensor[8], g_pl_scan_sound[8], g_pl_audio[0x40], g_pl_camera[0xC0], g_pl_sound[16];
static void* g_pl_sound_vt[20];
static int g_pl_walls = 0, g_pl_plays = 0, g_pl_starts = 0, g_pl_stops = 0, g_pl_lets = 0;
static uint64_t g_pl_last_wall = 0, g_pl_last_hum = 0, g_pl_stopped[4] = {}, g_pl_let = 0;
static double g_pl_his_x = 0;
static bool g_pl_scan_wrong = false;
static uint8_t PScan(BYTE* copy, BYTE* sensor) {
    const bool ok = copy != g_pl_gate && sensor == g_pl_sensor && copy[0x210] == 1 && !Rd<int>(copy, 0x180) && !Rd<int>(copy, 0x184) && Rd<int>(copy, 0x160) == 1 &&
                    !Rd<int>(copy, 0x164) && Rd<double>(copy, 0x168) == g_pl_his_x && Rd<double>(copy, 0x170) == 2000 && Rd<uint64_t>(copy, 0x218) == g_pl_last_wall &&
                    Rd<uint64_t>(copy, 0x240) == g_pl_last_hum && Rd<BYTE*>(copy, 0x48) == g_pl_station && !memcmp(copy + 0x220, g_pl_gate + 0x220, 0x18) &&
                    !memcmp(copy, g_pl_gate, 0xD8) && (reinterpret_cast<uintptr_t>(_AddressOfReturnAddress()) & 15) == 8;
    bool both = false;
    for (const Wall& w : g_places.walls) both = both || (w.curtain && w.curtain == Rd<BYTE*>(copy, 0x218)) || (w.hum && w.hum == Rd<BYTE*>(copy, 0x240));
    if (!ok || both) Note("scan-WRONG "), g_pl_scan_wrong = true;
    ++g_pl_walls;
    static BYTE wall[64][0x210];
    g_pl_last_wall = reinterpret_cast<uint64_t>(wall[g_pl_walls & 63]), g_pl_last_hum = 0x6000 + g_pl_walls;
    Put(copy, 0x218, g_pl_last_wall), Put(copy, 0x240, g_pl_last_hum);
    return 1;
}
static void PLetGo(BYTE* what) { ++g_pl_lets, g_pl_let = reinterpret_cast<uint64_t>(what); }
static void PStop(BYTE* audio, BYTE* s) {
    if (audio != g_pl_audio) Note("stop-WRONG ");
    g_pl_stopped[g_pl_stops++ & 3] = reinterpret_cast<uint64_t>(s);
}
static BYTE* PPlay(BYTE* audio, void* zero, BYTE* res, int z) {
    if (audio != g_pl_audio || zero || res != g_pl_scan_sound || z) Note("play-WRONG ");
    return ++g_pl_plays, g_pl_sound;
}
static void PStart(BYTE* s) {
    if (s != g_pl_sound) Note("start-WRONG ");
    ++g_pl_starts;
}

static void PlacesRehearsal(BYTE* img) {
    Places& p = g_places;
    void *const keep[] = {p.gate.call_original, p.detector.call_original, p.terminal.call_original, Global(kGameState), Global(kFacts)};
    p.gate.call_original = reinterpret_cast<void*>(&PCount), p.detector.call_original = reinterpret_cast<void*>(&PNobody), p.terminal.call_original = reinterpret_cast<void*>(&PTerminal);
    SetGlobal(kGameState, g_pl_state), SetGlobal(kFacts, g_pl_state + 8);
    StandIn(kZonesOf, reinterpret_cast<const void*>(&PZones)), StandIn(kInsideZone, reinterpret_cast<const void*>(&PInside));
    StandIn(kGetFact, reinterpret_cast<const void*>(&PGetFact)), StandIn(kSetFact, reinterpret_cast<const void*>(&PSetFact)), StandIn(kShowEntity, reinterpret_cast<const void*>(&PShow));
    static BYTE body[0x200];
    alignas(16) BYTE place[0x40] = {};
    const float one = 1, half = 0.35f, less = -0.35f, tall = 1.8f, reach = 30, near_by = 5;
    auto turn = [&](BYTE* at, double angle) {
        const float c = static_cast<float>(cos(angle)), s = static_cast<float>(sin(angle)), m = -s;
        memcpy(at + 0x18, &c, 4), memcpy(at + 0x1C, &m, 4), memcpy(at + 0x24, &s, 4), memcpy(at + 0x28, &c, 4), memcpy(at + 0x38, &one, 4);
    };
    auto stand = [&](double x, double y) { PutD(place, 0, x), PutD(place, 8, y), PutD(place, 16, 50), turn(place, 0.4), HeIsAt(place, body); };
    memcpy(body + 0x170, &less, 4), memcpy(body + 0x174, &less, 4), memcpy(body + 0x180, &half, 4), memcpy(body + 0x184, &half, 4), memcpy(body + 0x188, &tall, 4);
    PutD(g_pl_station, 0xE8, 1000), PutD(g_pl_station, 0xF0, 2000), PutD(g_pl_station, 0xF8, 50);
    Put(g_pl_gate, 0x48, reinterpret_cast<uint64_t>(g_pl_station)), Put(g_pl_gate, 0x50, reinterpret_cast<uint64_t>(g_pl_gate_recipe)), memcpy(g_pl_gate_recipe + 0x20, &reach, 4);
    const int three = 3;
    memcpy(g_pl_gate + 0x88, &three, 4);
    for (int i = 0; i < 3; ++i) g_pl_zone[i][0x148] = static_cast<BYTE>(i);
    auto porters = [&](uint32_t z) { return Rd<int>(g_pl_gate, z + 0x20); };
    auto step = [&](double x) { stand(x, 2000), CountPeopleHook(g_pl_gate); };

    HeIsAt(nullptr, body);
    CountPeopleHook(g_pl_gate);
    Check(porters(0xD8) == 0 && g_pl_lists == 0, "gate: without him the game counts as always");
    step(1010);
    const bool far_only = porters(0x1A8) == 1 && !porters(0x140) && !porters(0xD8);
    step(1004);
    const bool near_too = porters(0x1A8) == 1 && porters(0x140) == 1 && !porters(0xD8) && Rd<int>(g_pl_gate, 0x164) == 1 && p.walls_quiet == 1 && !p.scans;
    step(1001);
    Check(far_only && near_too && porters(0xD8) == 1 && p.inside == 1 && Rd<double>(g_pl_gate, 0xD8 + 0x28) == 1001, "gate: he is counted like a porter, zone by zone; his coming starts no porter's scan (his own wall asks first, and this gate has none)");
    bool sam = false;
    for (uint32_t z : {0xD8u, 0x140u, 0x1A8u}) sam = sam || Rd<int>(g_pl_gate, z) || Rd<int>(g_pl_gate, z + 0x40);
    for (int i = 0; i < 50; ++i) step(1001);
    Check(!sam && !p.scans && p.walls_quiet == 1 && p.inside == 1 && porters(0xD8) == 1, "gate: never as the player, so no welcome; standing there starts nothing new");
    g_pl_porters = 1, step(1001);
    Check(porters(0xD8) == 2 && Rd<double>(g_pl_gate, 0xD8 + 0x28) == 1000.5, "gate: with a porter inside they are two, and the nearer one stays the nearer one");
    step(1040);
    Check(porters(0xD8) == 1 && !porters(0x1A8), "gate: he leaves, the porter is still counted");
    g_pl_porters = 0;
    auto none = [&](const char* what) { step(1001), Check(!porters(0xD8) && !porters(0x140) && !porters(0x1A8), what); };
    g_pl_gate_recipe[0x6B] = 1, none("gate: one that only looks for the player does not count him"), g_pl_gate_recipe[0x6B] = 0;
    const int lists = g_pl_lists;
    g_pl_gate[0x59] = 1, none("gate: a hidden one counts nobody"), g_pl_gate[0x59] = 0;
    g_pl_state[0x161] = 4, none("gate: nobody is counted while the game does not count"), g_pl_state[0x161] = 0;
    Put(g_pl_gate_recipe, 0x60, reinterpret_cast<uint64_t>(g_pl_gate)), g_pl_enemy = true, none("gate: where Sam is an enemy he does not pass as a porter"), g_pl_enemy = false;
    Check(g_pl_lists == lists, "gate: and none of the others asks for the zones");
    step(1001);
    const bool friendly = porters(0xD8) == 1;
    g_pl_gate[0xD8 + 0x62] = 1, PutD(g_pl_gate, 0xD8 + 0x28, 7), step(1001.5);
    Check(friendly && porters(0xD8) == 1 && Rd<double>(g_pl_gate, 0xD8 + 0x28) == 7 && porters(0x140) == 1, "gate: a locked zone stays as it is");
    g_pl_gate[0xD8 + 0x62] = 0;
    bool sides = true;
    BYTE* zone = g_pl_zone[0];
    zone[0x149] = 1;
    for (int i = 0; i < 8; ++i) {
        const double angle = i * 0.8 + 0.1;
        PutD(zone, 0xB0, 1000), PutD(zone, 0xB8, 2000), PutD(zone, 0xC0, 50), turn(zone + 0xB0, angle);
        step(1001);
        const double along = Rd<float>(zone, 0xB0 + 0x1C), other = Rd<float>(zone, 0xB0 + 0x24);
        const BYTE side = g_pl_gate[0xD8 + 0x61];
        if (side != (along < 0) && side != (other < 0)) sides = false;
    }
    Check(sides, "gate: on which side of it he stands is worked out by the game's own functions");
    zone[0x149] = 0;

    BYTE* spot = img + 0x1E8C051;
    DWORD old_protect;
    VirtualProtect(spot, 1, PAGE_EXECUTE_READWRITE, &old_protect);
    *spot ^= 1;
    CheckWalls();
    const bool differs = !p.walls_ok;
    *spot ^= 1;
    VirtualProtect(spot, 1, old_protect, &old_protect);
    CheckWalls();
    Check(differs && p.walls_ok, "wall: the gate's scan bytes are checked, and one that differs switches his wall off");
    g_calls[0] = 0;
    StandIn(kStartScan, reinterpret_cast<const void*>(&PScan)), StandIn(kLetGo, reinterpret_cast<const void*>(&PLetGo));
    StandIn(kSoundStop, reinterpret_cast<const void*>(&PStop)), StandIn(kSoundPlay, reinterpret_cast<const void*>(&PPlay));
    SetGlobal(kAudio, g_pl_audio), SetGlobal(kListener, g_pl_camera);
    Put(g_pl_sound, 0, reinterpret_cast<uint64_t>(g_pl_sound_vt)), g_pl_sound_vt[0x90 / 8] = reinterpret_cast<void*>(&PStart);
    Put(g_pl_res, 0x38, reinterpret_cast<uint64_t>(g_pl_sensor)), Put(g_pl_res, 0x48, reinterpret_cast<uint64_t>(g_pl_scan_sound));
    Put(g_pl_gate, 0x30, reinterpret_cast<uint64_t>(g_pl_res)), g_pl_gate[0xA7] = 9;
    PutD(g_pl_gate, 0x220, 1003), PutD(g_pl_gate, 0x228, 2000), PutD(g_pl_gate, 0x230, 50);
    PutD(g_pl_camera, 0xA0, 1000), PutD(g_pl_camera, 0xA8, 2010), PutD(g_pl_camera, 0xB0, 52);
    Put(g_pl_gate, 0x218, 0xAAAA), Put(g_pl_gate, 0x240, 0xBBBB);
    BYTE w_sams[0x248];
    memcpy(w_sams, g_pl_gate, 0x248);
    auto walk = [&](double x) { g_pl_his_x = x, step(x); };
    auto sams_kept = [&]() {
        return Rd<uint64_t>(g_pl_gate, 0x218) == 0xAAAA && Rd<uint64_t>(g_pl_gate, 0x240) == 0xBBBB && !g_pl_gate[0x210] && !Rd<int>(g_pl_gate, 0x140) &&
               !memcmp(g_pl_gate + 0x180, w_sams + 0x180, 0x20) && !memcmp(g_pl_gate + 0x200, w_sams + 0x200, 0x48) && !memcmp(g_pl_gate, w_sams, 0xD8);
    };
    walk(1010);
    const int w_quiet = p.walls_quiet;
    walk(1004);
    const bool w_first = g_pl_walls == 1 && p.scans == 1 && porters(0x140) == 1 && Rd<int>(g_pl_gate, 0x164) == 1 && g_pl_plays == 1 && g_pl_starts == 2 && !g_pl_stops;
    Check(w_first && sams_kept() && strstr(g_calls, "WRONG") == nullptr, "wall: coming into the Near zone from outside he gets his own wall and its sound; Sam's are untouched");
    for (int i = 0; i < 10; ++i) walk(1004);
    walk(1001), walk(1001), walk(1004), walk(1010);
    Check(g_pl_walls == 1 && g_pl_plays == 1 && p.walls_quiet == w_quiet, "wall: standing, going in to the middle and out again makes none");
    g_pl_audio[0x20] = 1;
    walk(1004);
    Check(g_pl_walls == 2 && g_pl_stops == 1 && g_pl_stopped[0] == reinterpret_cast<uint64_t>(g_pl_sound) && g_pl_plays == 2 && g_pl_starts == 3 && sams_kept(),
          "wall: coming in again, the game's own code gets his last wall to let go; his last sound is stopped first");
    g_pl_audio[0x20] = 0;
    walk(1010), walk(1002);
    const bool out = g_pl_walls == 2 && p.walls_out == 1;
    walk(1010), walk(1001);
    Check(out && g_pl_walls == 2 && p.walls_middle == 1, "wall: Sam's rule: none when he shows up nearer the middle than the scan point, or in the middle zone");
    walk(1010);
    PutD(g_pl_camera, 0xA8, 2080);
    walk(1004);
    Check(g_pl_walls == 3 && g_pl_plays == 2, "wall: beyond hearing range it is not heard, like everything of his");
    PutD(g_pl_camera, 0xA8, 2010);
    walk(1010);
    g_pl_gate_recipe[0x6B] = 1;
    const float no_reach = 0;
    float had_reach;
    memcpy(&had_reach, g_pl_gate_recipe + 0x20, 4), memcpy(g_pl_gate_recipe + 0x20, &no_reach, 4);
    const LONG pg = p.player_gates, pg_in = p.player_gates_in;
    walk(1004);
    Check(g_pl_walls == 4 && p.walls_player_only == 1 && !porters(0x140) && !porters(0xD8) && !porters(0x1A8) && sams_kept() && p.player_gates > pg && p.player_gates_in > pg_in,
          "wall: a gate that only looks for the player (the Magellan's door) gives him his wall by its zones alone, as the game's player search, even with no porter radius; it counts no porter");
    walk(1010);
    g_pl_gate_recipe[0x6B] = 0;
    walk(1004);
    const bool porter_reach = g_pl_walls == 4 && !porters(0x140) && !porters(0x1A8);
    walk(1010);
    memcpy(g_pl_gate_recipe + 0x20, &had_reach, 4);
    Check(porter_reach && !p.zones_unread, "wall: where he is counted as a porter, the porter radius still holds");
    struct { BYTE* at; BYTE on; const char* what; } quiets[] = {{g_pl_gate_recipe + 0x68, 1, "lift"}, {g_pl_gate_recipe + 0xC0, 1, "scans off"}, {g_pl_gate + 0xA7, 0, "state"}};
    bool none_made = true;
    for (auto& q : quiets) {
        const BYTE was = *q.at;
        *q.at = q.on;
        walk(1004), walk(1010);
        *q.at = was;
        none_made = none_made && g_pl_walls == 4;
    }
    Put(g_pl_res, 0x38, 0), walk(1004), walk(1010), Put(g_pl_res, 0x38, reinterpret_cast<uint64_t>(g_pl_sensor));
    Put(g_pl_gate_recipe, 0x60, reinterpret_cast<uint64_t>(g_pl_gate)), g_pl_enemy = true, walk(1004), walk(1010), g_pl_enemy = false, Put(g_pl_gate_recipe, 0x60, 0);
    Check(none_made && g_pl_walls == 4 && p.walls_lift == 1 && p.walls_quiet == w_quiet + 3, "wall: none at a private-room lift, with scans off, in a state it was put in, without a wall, or where Sam is an enemy");

    static BYTE others[kWalls][0x260];
    for (auto& o : others) memcpy(o, g_pl_gate, sizeof(o));
    g_pl_his_x = 1004;
    for (int i = 0; i < kWalls; ++i) g_pl_last_wall = g_pl_last_hum = 0, stand(1004, 2000), CountPeopleHook(others[i]);
    const bool w_full = p.walls_full == 1 && g_pl_walls == 4 + kWalls - 1;
    Wall* oldest = nullptr;
    for (Wall& w : p.walls)
        if (w.gate == others[0]) oldest = &w;
    const uint64_t held = oldest ? reinterpret_cast<uint64_t>(oldest->curtain) : 0;
    if (oldest) oldest->seen -= 3 * g_echo.freq;
    const int stops = g_pl_stops;
    g_pl_last_wall = g_pl_last_hum = 0, stand(1004, 2000), CountPeopleHook(others[kWalls - 1]);
    Check(w_full && held && g_pl_let == held && g_pl_lets == 1 && g_pl_stops == stops + 2 && g_pl_walls == 4 + kWalls, "wall: eight gates at once; an old one makes room and lets go of what it held");

    auto mine = [&](BYTE* gate) { for (Wall& w : p.walls) if (w.gate == gate) return &w; return static_cast<Wall*>(nullptr); };
    Wall* w = mine(others[2]);
    const int lets = g_pl_lets, stops2 = g_pl_stops;
    BYTE* const played = w ? w->curtain : nullptr;
    stand(1004, 2000);
    const bool not_yet = w && played && g_pl_lets == lets && w->curtain == played;
    if (played) played[0x201] = 1;
    stand(1004, 2000), stand(1004, 2000);
    Check(not_yet && g_pl_lets == lets + 1 && g_pl_let == reinterpret_cast<uint64_t>(played) && w->gate == others[2] && !w->curtain && w->hum && g_pl_stops == stops2,
          "wall: let go once, as soon as it has played; its hum stays, as the gate's does");
    if (w) w->seen -= 3 * g_echo.freq;
    Wall* v = mine(others[3]);
    if (v) v->seen -= 3 * g_echo.freq;
    BYTE* const unplayed = v ? v->curtain : nullptr;
    stand(1004, 2000);
    Check(v && unplayed && !v->gate && !w->gate && g_pl_lets == lets + 2 && g_pl_let == reinterpret_cast<uint64_t>(unplayed) && g_pl_stops >= stops2 + 2, "wall: a gate that has not run for 2 s keeps nothing of his");
    int left = 0;
    for (Wall& s : p.walls) left += s.gate != nullptr;
    HeIsAt(nullptr, nullptr);
    int after = 0;
    for (Wall& s : p.walls) after += s.gate || s.curtain || s.hum;
    Check(!g_pl_scan_wrong, "wall: what the game's own code lets go of is out of his slot first");
    Check(left > 0 && !after && g_pl_lets == lets + 2 + left, "wall: he is gone: every wall of his is let go at once");
    {
        static BYTE planted[4][0x210];
        BYTE* const a_gate = reinterpret_cast<BYTE*>(0x7700);
        auto plant = [&](int i, double seen_ago) {
            p.walls[0] = Wall{};
            p.walls[0].gate = a_gate, p.walls[0].curtain = planted[i], p.walls[0].made = Clock();
            p.walls[0].seen = Clock() - static_cast<LONG64>(seen_ago * static_cast<double>(g_echo.freq));
        };
        plant(0, 3.0), InterlockedExchange(&p.gate_dead, 1);
        const int lets_a = g_pl_lets;
        PlacesStep(true, place, body);
        const bool after_gate_fault = g_pl_lets == lets_a + 1 && g_pl_let == reinterpret_cast<uint64_t>(planted[0]) && !p.walls[0].gate && p.there;
        InterlockedExchange(&p.gate_dead, 0);
        Check(after_gate_fault, "wall: a fault at a gate's count does not stop the step that lets his walls go");
        plant(1, 0.0), InterlockedExchange(&p.step_dead, 1);
        PlacesStep(true, place, body);
        const bool after_step_fault = g_pl_lets == lets_a + 2 && g_pl_let == reinterpret_cast<uint64_t>(planted[1]) && !p.walls[0].gate && !p.there && !p.back_dead;
        InterlockedExchange(&p.step_dead, 0);
        Check(after_step_fault, "wall: a fault in that step itself: he is at no place any more, and every wall of his is let go");
        const bool two_was = g_two_pcs;
        const double apart_was = g_pair.apart;
        g_two_pcs = true, g_pair.places_far = false, g_pair.apart = 400;
        plant(2, 0.0);
        PlacesStep(true, place, body);
        const bool far_gone = !p.there && !p.walls[0].gate && g_pl_lets == lets_a + 3;
        g_pair.apart = 290, PlacesStep(true, place, body);
        const bool not_yet_back = !p.there;
        g_pair.apart = 260, PlacesStep(true, place, body);
        const bool back_again = p.there;
        g_two_pcs = false, g_pair.places_far = false, g_pair.apart = 400, PlacesStep(true, place, body);
        const bool one_pc_always = p.there;
        g_two_pcs = two_was, g_pair.apart = apart_was, g_pair.places_far = false;
        if (!(far_gone && not_yet_back && back_again && one_pc_always)) printf("      (far gone %d, not yet back %d, back %d, one PC %d)\n", far_gone, not_yet_back, back_again, one_pc_always);
        Check(far_gone && not_yet_back && back_again && one_pc_always, "wall: beyond 300 m from me he is at none of my buildings (back under 270 m; on one PC always there)");
        {
            plant(3, 0.0), p.there = true;
            const int lets_b = g_pl_lets;
            BYTE* const body_was = g_body.entity;
            g_body.entity = nullptr;
            InterlockedExchange(&g_echo.off, 1), InterlockedExchange(&g_left_cleanly, 0);
            LeaveCleanly(), LeaveCleanly();
            const bool on_leaving = g_pl_lets == lets_b + 1 && g_pl_let == reinterpret_cast<uint64_t>(planted[3]) && !p.walls[0].gate && !p.there;
            InterlockedExchange(&g_echo.off, 0), InterlockedExchange(&g_left_cleanly, 0);
            g_body.entity = body_was;
            if (!on_leaving) printf("      (lets %d of %d, gate %p, there %d)\n", g_pl_lets, lets_b + 1, static_cast<void*>(p.walls[0].gate), p.there);
            Check(on_leaving, "wall: the whole mod switched itself off: his walls are let go as it leaves, once, not kept until their area is gone");
            p.walls[0] = Wall{};
        }
        HeIsAt(nullptr, nullptr);
    }

    p.walls_ok = false;
    walk(1010), walk(1004);
    const bool as_before = g_pl_walls == 4 + kWalls && porters(0x140) == 1 && !Rd<int>(g_pl_gate, 0x164);
    g_pl_gate_recipe[0x6B] = 1, walk(1010), walk(1004), g_pl_gate_recipe[0x6B] = 0;
    p.walls_ok = true;
    Check(as_before && !porters(0x140) && g_pl_walls == 4 + kWalls && p.walls_ok && strstr(g_calls, "WRONG") == nullptr, "wall: when the bytes differ, the gate is left as it was");
    walk(1040);

    static BYTE detector[0x200], recipe[0x100];
    const float from[] = {-9, -9, -3, 0}, to[] = {5.5f, 9, 3, 0};
    memcpy(recipe + 0x70, from, 16), memcpy(recipe + 0x80, to, 16), memcpy(recipe + 0x90, from, 16), memcpy(recipe + 0xA0, to, 16), recipe[0xC0] = 1;
    turn(g_pl_station + 0xE8, 0);
    Put(detector, 0x30, reinterpret_cast<uint64_t>(recipe)), Put(detector, 0x48, reinterpret_cast<uint64_t>(g_pl_station));
    auto sees = [&](double x, double y) { return stand(x, y), HeIsHere(detector); };
    Check(sees(1000, 2000) && sees(1005, 2008) && sees(992, 1992) && !sees(1007, 2000) && !sees(1000, 2010.5) && !sees(990, 2000), "building: the game's own boxes say whether he is at the private room");
    turn(g_pl_station + 0xE8, 3.14159265 / 2);
    Check(sees(1000, 2008) != sees(1000, 1992) && sees(1008, 2000) && sees(992, 2000) && !sees(1010.5, 2000), "building: also when it stands another way");
    turn(g_pl_station + 0xE8, 0);
    recipe[0xC0] = 0;
    Check(!sees(1000, 2000), "building: one that does not look for Sam does not see him either");
    recipe[0xC0] = 1;
    stand(1000, 2000);
    Check(SomebodyHereHook(detector, 10) == 0 && p.noticed == 0, "building: whoever reads the list of who is there gets the game's own answer");
    BYTE keep_tell[14], keep_wake[14];
    memcpy(keep_tell, img + kTell, 14), memcpy(keep_wake, img + 0x1201A0, 14);
    StandIn(kTell, reinterpret_cast<const void*>(&PlTell)), StandIn(0x1201A0, reinterpret_cast<const void*>(&PlWake));
    detector[0x110] = 1;
    auto update = [&](double x) { g_pl_facts[0] = 0, stand(x, 2000), Call<void>(0x12CEEC0, static_cast<BYTE*>(detector)); };
    update(1020);
    const bool quiet = !g_pl_facts[0];
    update(1003);
    const bool told = !strcmp(g_pl_facts, "open ") && p.noticed == 1 && detector[0x111] == 1;
    update(1002);
    const bool once = !g_pl_facts[0] && p.noticed == 1 && p.kept == 1;
    update(1020);
    Check(quiet && told && once && !strcmp(g_pl_facts, "close "), "building: its own update opens it once for him and closes it when he has gone");
    p.noticed = 0;
    DWORD old_right;
    for (auto& k : {std::pair<uint32_t, BYTE*>{kTell, keep_tell}, {0x1201A0, keep_wake}})
        VirtualProtect(img + k.first, 14, PAGE_EXECUTE_READWRITE, &old_right), memcpy(img + k.first, k.second, 14), VirtualProtect(img + k.first, 14, old_right, &old_right);
    p.detector.call_original = reinterpret_cast<void*>(&PSam);
    Check(SomebodyHereHook(detector, 10) == 1 && p.noticed == 0, "building: with Sam there nothing changes");

    static BYTE terminal[0x100], holo[0x60];
    memcpy(holo + 0x38, &near_by, 4), Put(holo, 0x20, reinterpret_cast<uint64_t>(g_pl_state)), Put(holo, 0x30, reinterpret_cast<uint64_t>(g_pl_zone));
    Put(terminal, 0x30, reinterpret_cast<uint64_t>(holo)), Put(terminal, 0x48, reinterpret_cast<uint64_t>(g_pl_station)), Put(terminal, 0x58, 1);
    auto look = [&](double x) { g_pl_facts[0] = 0, stand(x, 2000), TerminalHook(terminal); };
    look(1020);
    const bool far_off = g_pl_game == 1 && !g_pl_facts[0];
    look(1003);
    const bool opens = g_pl_game == 1 && !strcmp(g_pl_facts, "near show ") && terminal[0x78] == 1 && p.opened == 1;
    look(1003);
    Check(far_off && opens && !strcmp(g_pl_facts, "show ") && p.opened == 1, "terminal: it opens for him, once, and stays shown");
    g_pl_hidden = 1, look(1003);
    Check(!strcmp(g_pl_facts, "hide "), "terminal: when the game hides it, it is hidden"), g_pl_hidden = 0;
    look(1020);
    Check(g_pl_game == 2 && terminal[0x78] == 0, "terminal: he has left, and the game closes it itself");

    g_pl_img = img, g_pl_body = body;
    struct Saved { uint32_t at; BYTE b[14]; };
    Saved saved[] = {{kTell, {}}, {kFindComponent, {}}, {kSendLater, {}}, {kLinkRef, {}}, {kUnlinkRef, {}}, {kSetFact, {}}, {kInsideZone, {}}};
    for (Saved& s : saved) memcpy(s.b, img + s.at, 14);
    StandIn(kTell, reinterpret_cast<const void*>(&PTellShelter)), StandIn(kFindComponent, reinterpret_cast<const void*>(&PFind));
    StandIn(kInsideZone, reinterpret_cast<const void*>(&PInShelter));
    p.zone.call_original = reinterpret_cast<void*>(&PGame2);
    const float spray_reach = 4, spray_time = 3;
    memcpy(g_pl_spray_recipe + 0x20, &spray_reach, 4), memcpy(g_pl_spray_recipe + 0x28, &spray_time, 4);
    Put(g_pl_spray, 0x30, reinterpret_cast<uint64_t>(g_pl_spray_recipe)), Put(g_pl_spray, 0x48, reinterpret_cast<uint64_t>(g_pl_shelter));
    for (BYTE* e : {g_pl_shelter, g_pl_gen}) PutD(e, 0xE8, 1000), PutD(e, 0xF0, 2000), PutD(e, 0xF8, 50);
    Put(g_pl_zone_a, 0x48, reinterpret_cast<uint64_t>(g_pl_shelter)), Put(g_pl_zone_a, 0x50, reinterpret_cast<uint64_t>(g_pl_shape));
    Put(g_pl_zone_b, 0x48, reinterpret_cast<uint64_t>(g_pl_shelter)), Put(g_pl_zone_b, 0x50, reinterpret_cast<uint64_t>(g_pl_shape2));
    auto heard = [&](const char* want) { return !strcmp(g_pl_heard, want); };
    auto in_zone = [&](double x, BYTE* z) { g_pl_heard[0] = 0, stand(x, 2000), ZoneHook(z, nullptr); };
    const int game_before = g_pl_game;
    in_zone(1100, g_pl_zone_a);
    const bool far_away = heard("");
    in_zone(1003, g_pl_zone_a);
    const bool starts = heard("on ") && p.sprayed == 1;
    in_zone(1002, g_pl_zone_a);
    Check(far_away && starts && heard("") && g_pl_game == game_before + 3, "shelter: it starts spraying for him once, with its own reach and time, told to the building alone");
    g_pl_spray[0x70] = 1, in_zone(1002, g_pl_zone_a);
    const bool sams = heard("") && !p.sprays.count;
    g_pl_spray[0x70] = 0, in_zone(1002, g_pl_zone_a);
    Check(sams && heard("on ") && p.sprayed == 2, "shelter: while Sam's own spray runs he leaves it alone; when the game has ended it for Sam, it starts again for him");
    in_zone(1010, g_pl_zone_a);
    Check(heard("off ") && p.sprays_off == 1 && !p.sprays.count, "shelter: it stops when he walks out");
    in_zone(1003, g_pl_zone_a), g_pl_heard[0] = 0, HeIsAt(nullptr, nullptr), ZoneHook(g_pl_zone_a, nullptr);
    Check(heard("off ") && !p.sprays.count, "shelter: and when he is gone");
    in_zone(1003, g_pl_zone_a);
    const bool first = heard("on ");
    in_zone(1007, g_pl_zone_b);
    const bool one_start = first && heard("") && p.sprays.count == 2;
    in_zone(1007, g_pl_zone_a);
    const bool still = heard("") && p.sprays.count == 1;
    in_zone(1012, g_pl_zone_b);
    Check(one_start && still && heard("off "), "shelter: with two zones it starts once and stops when he is out of both");
    Put(g_pl_zone_a, 0x48, reinterpret_cast<uint64_t>(g_pl_gen)), in_zone(1003, g_pl_zone_a);
    Check(heard("") && !p.sprays.count, "shelter: a building without a spray part hears nothing"), Put(g_pl_zone_a, 0x48, reinterpret_cast<uint64_t>(g_pl_shelter));

    static BYTE sam_e[0x5800], bag[0x17000], values[0x1400], other[0xA0];
    Put(sam_e, 0x56D0, reinterpret_cast<uint64_t>(bag)), Put(sam_e, 0x56C8, reinterpret_cast<uint64_t>(values)), Put(bag, 0, reinterpret_cast<uint64_t>(img + kInventoryVtable));
    Put(values, 0, reinterpret_cast<uint64_t>(img + kParamVtable)), Put(values, 0x13D8, reinterpret_cast<uint64_t>(g_pl_charger));
    Put(g_pl_charger, 0, reinterpret_cast<uint64_t>(img + kChargerVtable)), Put(g_pl_charger, 0x30, reinterpret_cast<uint64_t>(g_pl_charger_recipe));
    Put(g_pl_charger, 0x48, reinterpret_cast<uint64_t>(g_pl_gen)), Put(other, 0x48, reinterpret_cast<uint64_t>(g_pl_shelter));
    const float upto = 0.99f, charge = 50, most = 100, full = 99.5f;
    memcpy(g_pl_charger_recipe + 0x24, &upto, 4), memcpy(bag + 0x16C58 + 8, &charge, 4), memcpy(bag + 0x16C58 + 0xC, &most, 4);
    bag[0x16C51] = 1;
    const bool uses = ChargerSamUses(sam_e) == g_pl_gen;
    bag[0x16C51] = 0;
    const bool not_now = !ChargerSamUses(sam_e);
    bag[0x16C51] = 1, memcpy(bag + 0x16C58 + 8, &full, 4);
    const bool nearly_full = !ChargerSamUses(sam_e);
    memcpy(bag + 0x16C58 + 8, &charge, 4), Put(values, 0, 0);
    Check(uses && not_now && nearly_full && !ChargerSamUses(sam_e), "charging: Sam's own backpack tells which building charges him, and only while the game draws his line");
    Put(values, 0, reinterpret_cast<uint64_t>(img + kParamVtable));
    StandIn(kSendLater, reinterpret_cast<const void*>(&PSendLater)), StandIn(kLinkRef, reinterpret_cast<const void*>(&PLink)), StandIn(kUnlinkRef, reinterpret_cast<const void*>(&PUnlink));
    p.charger.call_original = reinterpret_cast<void*>(&PGame2);
    Put(g_pl_gen, 0x10, 0x6E7E0001), Put(g_pl_gen, 0x18, 0x6E7E);
    int keep_rides[kPieces];
    for (int i = 0; i < kPieces; ++i) keep_rides[i] = g_items.piece[i].ride, g_items.piece[i].ride = 0;
    auto charging = [&](double x, BYTE* from, BYTE* c) { g_pl_heard[0] = 0, g_pl_charger[0x90] = 0, stand(x, 2000), LineFor(from ? IdOf(from) : Id{}), ChargerHook(c, nullptr); };
    const int game_now = g_pl_game;
    charging(1003, g_pl_gen, g_pl_charger);
    const bool drawn = heard("line ") && p.lines == 1 && !g_pl_links && g_pl_unlinked == g_pl_msg + 0x18 && g_pl_charger[0x90] == 1 && p.blinks == 1;
    charging(1003, g_pl_gen, other);
    const bool only_that = heard("");
    charging(1003, nullptr, g_pl_charger);
    const bool not_charging = heard("") && !g_pl_charger[0x90];
    charging(1100, g_pl_gen, g_pl_charger);
    const bool too_far = heard("") && !g_pl_charger[0x90];
    g_pl_heard[0] = 0, g_pl_charger[0x90] = 0, HeIsAt(nullptr, nullptr), LineFor(IdOf(g_pl_gen)), ChargerHook(g_pl_charger, nullptr);
    const bool gone_dark = heard("") && !g_pl_charger[0x90];
    Put(g_pl_charger, 0, reinterpret_cast<uint64_t>(img + kParamVtable));
    charging(1003, g_pl_gen, g_pl_charger);
    const bool other_kind = heard("line ") && p.lines == 2 && !g_pl_charger[0x90] && p.blinks == 1;
    Put(g_pl_charger, 0, reinterpret_cast<uint64_t>(img + kChargerVtable));
    static BYTE pl_ride[0x400], pl_battery[0x20];
    auto* const had_ride = g_items.my_ride;
    const void* const keep_charge = p.charge.call_original;
    p.charge.call_original = reinterpret_cast<void*>(&PCharge);
    const float half_full = 50, full_up = 100, sends_below = 0.9f;
    static BYTE pl_recipe[0x40];
    const uint64_t had_recipe = Rd<uint64_t>(g_pl_charger, 0x30), had_building = Rd<uint64_t>(g_pl_charger, 0x48);
    memcpy(pl_recipe + 0x24, &sends_below, 4), Put(g_pl_charger, 0x30, reinterpret_cast<uint64_t>(pl_recipe)), Put(g_pl_charger, 0x48, reinterpret_cast<uint64_t>(g_pl_gen));
    memcpy(pl_battery + 8, &half_full, 4), memcpy(pl_battery + 0xC, &full_up, 4);
    g_items.my_ride = pl_ride, p.ride_charged = 0;
    ChargeHook(g_pl_charger, pl_battery, 0.5f, g_pl_body);
    const bool not_others = None(ChargerOfRide());
    memcpy(pl_battery + 8, &full_up, 4), ChargeHook(g_pl_charger, pl_battery, 0.5f, pl_ride);
    const bool full_one = None(ChargerOfRide());
    memcpy(pl_battery + 8, &half_full, 4), ChargeHook(g_pl_charger, pl_battery, 0.5f, pl_ride);
    const Id from_gen = IdOf(g_pl_gen), got = ChargerOfRide();
    const bool charged = !memcmp(&got, &from_gen, sizeof(Id)) && g_pl_charged == 3;
    p.ride_charged -= g_echo.freq / 5;
    const bool went_away = None(ChargerOfRide());
    g_items.my_ride = had_ride;
    static Piece keep_piece;
    keep_piece = g_items.piece[0];
    Piece& seat = g_items.piece[0];
    seat = Piece{}, seat.used = seat.shown = true, seat.ride = 1, seat.entity = pl_ride, seat.weak.target = pl_ride + 0x20;
    g_pl_to = pl_ride, charging(1003, g_pl_gen, g_pl_charger);
    const bool to_ride = heard("line ");
    --p.lines, --p.blinks;
    seat = keep_piece, g_pl_to = nullptr;
    Put(g_pl_charger, 0x30, had_recipe), Put(g_pl_charger, 0x48, had_building), memcpy(&p.charge.call_original, &keep_charge, 8);
    const int more_game = g_pl_game - game_now - 6;
    Check(not_others && full_one && charged && went_away && to_ride && more_game == 1, "charging: what Sam rides is charged: the line goes to what he rides, not for a full battery, and not for another vehicle");
    g_pl_game -= more_game;
    for (int i = 0; i < kPieces; ++i) g_items.piece[i].ride = keep_rides[i];
    if (!(drawn && only_that && not_charging && too_far && gone_dark && other_kind)) printf("  charging: %d %d %d %d %d %d | %d %d\n", drawn, only_that, not_charging, too_far, gone_dark, other_kind, g_pl_game, game_now);
    Check(drawn && only_that && not_charging && too_far && gone_dark && g_pl_game == game_now + 6 && other_kind,
          "charging: the building is asked for a line to him only while Sam was charging there, it is near, and he is there; its lights blink only for a line drawn");

    Put(g_pl_walk, 0x30, reinterpret_cast<uint64_t>(recipe)), Put(g_pl_walk, 0x48, reinterpret_cast<uint64_t>(g_pl_bridge));
    PutD(g_pl_bridge, 0xE8, 1000), PutD(g_pl_bridge, 0xF0, 2000), PutD(g_pl_bridge, 0xF8, 50), turn(g_pl_bridge + 0xE8, 0);
    Put(g_pl_bridge, 0x80, reinterpret_cast<uint64_t>(g_pl_station)), Put(g_pl_station, 0x320, 0x1F00000000000000ull);
    Put(g_pl_chiral, 0x30, reinterpret_cast<uint64_t>(g_pl_chiral_recipe)), Put(g_pl_chiral, 0x48, reinterpret_cast<uint64_t>(g_pl_bridge));
    Put(g_pl_chiral_recipe, 0x28, reinterpret_cast<uint64_t>(g_pl_state));
    StandIn(kSetFact, reinterpret_cast<const void*>(&PBridgeFact));
    p.chiral.call_original = reinterpret_cast<void*>(&PChiralGame);
    auto bridge = [&](double x, bool sam_on) { g_pl_heard[0] = 0, g_pl_sam_on = sam_on, stand(x, 2000), ChiralHook(g_pl_chiral, nullptr); };
    bridge(1020, false);
    const bool nobody = heard("");
    bridge(1000, false);
    const bool he_on = heard("on ") && p.bridged == 1;
    bridge(1001, false);
    Check(nobody && he_on && heard(""), "chiral bridge: it feels him through its own walk-on box, once, on the building itself");
    bridge(1001, true);
    const bool both = heard("");
    bridge(1001, false);
    Check(both && heard("") && g_pl_fact == 1 && p.bridge_kept == 1, "chiral bridge: Sam steps on and off while he stays on it, and it never goes off in between");
    bridge(1020, false);
    const bool he_off = heard("off ");
    bridge(1020, true);
    const bool sam_alone = heard("on ");
    bridge(1001, true), bridge(1020, true);
    const bool sam_stays = heard("") && g_pl_fact == 1;
    bridge(1020, false);
    Check(he_off && sam_alone && sam_stays && heard("off "), "chiral bridge: for Sam alone it is the game's own, and it goes off when the last of them has left");
    bridge(1001, false), g_pl_heard[0] = 0, HeIsAt(nullptr, nullptr), ChiralHook(g_pl_chiral, nullptr);
    Check(heard("off ") && !p.bridges.count && !g_pl_fact, "chiral bridge: and when he is gone");

    void* const list_was = Global(kPlayerList);
    Put(g_pl_list, 0x38, 1), g_pl_players[0] = g_pl_player, Put(g_pl_list, 0x40, reinterpret_cast<uint64_t>(g_pl_players)), SetGlobal(kPlayerList, g_pl_list);
    PutD(g_pl_tower, 0xE8, 1000), PutD(g_pl_tower, 0xF0, 2000), PutD(g_pl_tower, 0xF8, 50);
    const float odr_reach = 10;
    memcpy(g_pl_odr_recipe + 0x30, &odr_reach, 4);
    Put(g_pl_odr, 0x30, reinterpret_cast<uint64_t>(g_pl_odr_recipe)), Put(g_pl_odr, 0x48, reinterpret_cast<uint64_t>(g_pl_tower));
    p.odradek.call_original = reinterpret_cast<void*>(&POdradek);
    int two_shown = 0;
    auto shadows = [&] {
        int n = 0;
        for (const Shadow& s : p.shadow) n += s.of != nullptr;
        return n;
    };
    auto his_fx = [&]() -> BYTE* {
        for (const Shadow& s : p.shadow)
            if (s.of) return Rd<BYTE*>(s.part, 0x50);
        return nullptr;
    };
    auto showing = [](const BYTE* fx) { return fx && fx[0x2AC]; };
    auto sams_fx = [&] { return Rd<BYTE*>(g_pl_odr, 0x50); };
    auto odr = [&](double he, double sam_x) {
        stand(he, 2000), PutD(g_pl_player, 0x650, sam_x), PutD(g_pl_player, 0x658, 2000), PutD(g_pl_player, 0x660, 50), OdradekHook(g_pl_odr, nullptr);
        two_shown += showing(sams_fx()) && showing(his_fx());
    };
    odr(1100, 1100);
    Check(!g_pl_fx_made && !shadows(), "odradek: nobody near, nothing");
    odr(1003, 1100);
    BYTE* const his_first = his_fx();
    Check(showing(his_first) && !sams_fx() && shadows() == 1 && p.odradek_on == 1 && Rd<BYTE*>(his_first, 0x10) == g_pl_tower,
          "odradek: he comes near, the building shows its effect for him, made at the building; Sam's part is not touched");
    for (int i = 0; i < 20; ++i) odr(1003 + i * 0.3, 1100);
    Check(his_fx() == his_first && g_pl_fx_made == 1 && p.odradek_frames == 21 && Rd<float>(g_pl_odr_recipe, 0x30) == odr_reach && !sams_fx(),
          "odradek: it stays the one effect while he moves about, and the building's recipe stays as it is");
    odr(1009.9, 1100);
    const bool edge_in = showing(his_fx());
    odr(1010.1, 1100);
    const bool edge_out = his_fx() == his_first && !showing(his_first);
    Check(edge_in && edge_out, "odradek: his reach is the building's own, to the decimetre, and out of it the effect stops");
    odr(1010.1, 1100);
    Check(!shadows() && g_pl_fx_freed == 1 && !sams_fx(), "odradek: when it has faded his copy is dropped");
    odr(1003, 1002);
    Check(showing(sams_fx()) && !shadows(), "odradek: with both near, only Sam's shows");
    odr(1100, 1100), odr(1100, 1100), odr(1003, 1100);
    const bool his_again = showing(his_fx()) && !sams_fx();
    odr(1003, 1002);
    const bool gives_way = showing(sams_fx()) && !showing(his_fx());
    odr(1003, 1002);
    const bool dropped = !shadows();
    odr(1003, 1100);
    Check(his_again && gives_way && dropped && showing(his_fx()) && !showing(sams_fx()), "odradek: his gives way when Sam comes, and comes back when Sam leaves");
    Check(two_shown == 0, "odradek: never two at once");
    g_pl_odr[0x58] = 1, odr(1003, 1100), odr(1003, 1100), odr(1003, 1100);
    Check(!shadows() && !sams_fx(), "odradek: one the building may not show is not shown for him"), g_pl_odr[0x58] = 0;
    const int made = g_pl_fx_made;
    Put(g_pl_list, 0x38, 0), odr(1003, 1100);
    Check(!shadows() && g_pl_fx_made == made, "odradek: without a local player nothing is asked"), Put(g_pl_list, 0x38, 1);
    odr(1003, 1100);
    BYTE* const left_over = his_fx();
    const int lets_before = g_pl_lets;
    for (Shadow& s : p.shadow) s.seen -= g_echo.freq;
    stand(1003, 2000);
    const bool waits = shadows() == 1 && g_pl_lets == lets_before;
    for (Shadow& s : p.shadow) s.seen -= 2 * g_echo.freq;
    stand(1003, 2000), stand(1003, 2000);
    Check(left_over && waits && !shadows() && g_pl_lets == lets_before + 1 && g_pl_let == reinterpret_cast<uint64_t>(left_over),
          "odradek: a building that has not run for 2 s is gone: his effect is let go once, nothing of the building is read");

    stand(1001, 2000), p.when -= 3 * g_echo.freq;
    HimThere him;
    const bool old = !WhereIsHe(him);
    stand(1001, 2000), ++p.turn;
    Check(old && !WhereIsHe(him), "places: an old place, or one that is never finished, does not count"), --p.turn;
    Check(WhereIsHe(him) && him.at[0] == 1001, "places: and then he is there again");
    BYTE* const wrong = reinterpret_cast<BYTE*>(0x10);
    p.gate.call_original = p.terminal.call_original = reinterpret_cast<void*>(+[](BYTE*) {});
    CountPeopleHook(wrong), TerminalHook(wrong);
    Check(p.gate_dead && p.terminal_dead && !p.building_dead, "places: a fault switches off only that one"), p.gate_dead = p.terminal_dead = 0;
    p.zone.call_original = p.charger.call_original = p.chiral.call_original = reinterpret_cast<void*>(&PNothing2);
    LineFor(Id{1, 1}), ZoneHook(wrong, nullptr), ChargerHook(wrong, nullptr), ChiralHook(wrong, nullptr);
    Check(p.spray_dead && p.line_dead && p.chiral_dead && !p.building_dead && !p.gate_dead, "places: so do the zones, the charging lines and the chiral bridges");
    p.odradek.call_original = reinterpret_cast<void*>(&PNothing2);
    OdradekHook(wrong, nullptr);
    Check(p.odradek_dead && !p.building_dead && !p.gate_dead, "places: and the odradek effects");
    p.spray_dead = p.line_dead = p.chiral_dead = p.odradek_dead = 0;
    HeIsAt(nullptr, nullptr);
    for (const Saved& s : saved) {
        DWORD was;
        VirtualProtect(img + s.at, 14, PAGE_EXECUTE_READWRITE, &was), memcpy(img + s.at, s.b, 14), VirtualProtect(img + s.at, 14, was, &was);
    }
    Put(g_pl_station, 0x320, 0);
    p.gate.call_original = keep[0], p.detector.call_original = keep[1], p.terminal.call_original = keep[2];
    p.zone.call_original = p.charger.call_original = p.chiral.call_original = p.odradek.call_original = nullptr;
    SetGlobal(kGameState, keep[3]), SetGlobal(kFacts, keep[4]), SetGlobal(kPlayerList, list_was);
    memset(static_cast<void*>(p.shadow), 0, sizeof(p.shadow)), p.odradek_on = p.odradek_frames = 0;
    p.counted = p.scans = p.inside = p.refused = p.noticed = p.opened = p.kept = 0;
    p.sprayed = p.sprays_off = p.lines = p.bridged = p.bridge_kept = 0;
}
