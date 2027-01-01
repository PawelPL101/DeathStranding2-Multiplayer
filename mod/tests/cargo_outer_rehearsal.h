#pragma once

static Tables g_ou_out[2], g_ou_in[2];
static Courier g_ou_way[2], g_ou_back[2];
static Line g_ou_line;
static BYTE g_ou_sam[0x200];
static bool g_ou_world = true, g_ou_sound = true, g_ou_guest = false;
static uint8_t g_ou_busy = 0;
static PlayerName g_ou_names[2];

static bool OuOpen() { return g_ou_line.state == LineState::Open; }
static void OuMe() {
    GrTurn(0);
    PutD(g_ou_sam, 0xE8, g_gr[0].sam[0]), PutD(g_ou_sam, 0xF0, g_gr[0].sam[1]), PutD(g_ou_sam, 0xF8, g_gr[0].sam[2]);
    g_fo_now = g_fo[0], SetGlobal(kFoundManager, g_fo[0]->m), g_ck_busy = g_ou_busy;
    CargoGateStep(), LedgerStep(g_ou_world), GroundStep(g_ou_world, g_ou_sam), FoundStep(g_ou_world);
    if (!g_echo.on_title) GrGame();
    for (int i = 0; i < kLoGens && !g_echo.on_title; ++i)
        if (!LostRests(g_ground.lost, Rd<uint32_t>(g_lo_rec[i], 0xC))) LoStep(g_lo_sys, i);
    g_ck_busy = 0;
    g_gr[0].g = g_ground, g_gr[0].l = g_ledger;
}
static void OuLine() {
    if (!OuOpen()) return;
    static BYTE packet[8192];
    for (int k = 0; k < 2; ++k) {
        SendTables(&g_ou_out[k], &g_ou_way[k]);
        if (!k) g_ou_line.mine.here[kFoundTable] = g_ou_out[0].here[kFoundTable];
        const int n = PutParcels(&g_ou_way[k], g_gr_time, g_echo.freq / 10, packet, sizeof(packet));
        g_ou_sound = GetParcels(&g_ou_back[1 - k], packet, n, false, true) >= 0 && g_ou_sound;
        while (const Parcel* q = NextParcel(&g_ou_back[1 - k])) g_ou_sound = TakeParcel(&g_ou_in[1 - k], q->data, q->bytes, 0) && g_ou_sound, Opened(&g_ou_back[1 - k]);
        const int answer = PutParcels(&g_ou_back[1 - k], g_gr_time, g_echo.freq / 10, packet, sizeof(packet));
        GetParcels(&g_ou_way[k], packet, answer, true, false);
    }
}
static void OuRun(int steps) {
    for (; steps > 0; --steps) {
        g_time_ahead += g_echo.freq / 60, g_gr_time = Clock();
        OuMe();
        g_fo_now = g_fo[1], SetGlobal(kFoundManager, g_fo[1]->m), g_gr[1].at.on = OuOpen(), g_gr[1].at.his_name = g_ou_names[1].state == 2 ? g_ou_names[1].text : "Ann";
        GrStep(1), OuLine();
    }
}
static void OuMeets() {
    for (int k = 0; k < 2; ++k) ForgetTables(&g_ou_out[k], false), ForgetTables(&g_ou_in[k], true), ForgetCourier(&g_ou_way[k]), ForgetCourier(&g_ou_back[k]);
    g_ou_line.state = g_pair.seen = LineState::Open, g_ou_line.ready = true, g_ou_line.end = LineEnd::None;
}
static void OuParts() { CloseLine(&g_ou_line, LineEnd::Silent), g_pair.seen = g_ou_line.state; }
static BYTE* OuTwin(int pc, int place) { return GrTurn(pc), GrTwin(place); }
static BYTE* OuReal(int pc, int place) { return GrTurn(pc), g_ck_place[place]; }
static bool OuMaySave() { return GrTurn(0), !CargoStandIns() && !CargoParked() && CargoMayBeSaved(); }
static void OuCheck(bool ok, const char* what) {
    char text[300];
    _snprintf_s(text, _TRUNCATE, "cargo, as the game's step calls it (%s): %s", g_ou_guest ? "guest" : "host", what);
    Check(ok, text);
}
static void OuPcWorld(int pc, int64_t given) {
    GrTurn(pc), CkManager(kGrPlaces);
    for (int i = 0; i < kGrPlaces; ++i) CsEmpty(i);
    for (int i = 0; i < 100; ++i) g_ck_free[i] = kGrPlaces - 100 + i;
    for (int i = 0; i < 8; ++i) g_gr_carriers[i + 1] = g_ck_carrier[i];
    g_gr_carriers[0] = g_ck_carrier[0];
    CkInt(g_ck_mgr, 0x50, 100), CkInt(g_ck_mgr, 0x24268, 8), Put(g_ck_mgr, 0x24270, U(g_gr_carriers + 1)), Put(g_ck_mgr, 0x10, U(g_gr_world)), Put(g_ck_mgr, 0x242C0, static_cast<uint64_t>(given));
    CkInt(g_ck_mgr, 0x1216C, 256), Put(g_ck_mgr, 0x12170, U(g_gr_queue)), CkInt(g_ck_mgr, 0x1217C, 256), Put(g_ck_mgr, 0x12180, U(g_gr_del));
    memset(g_lo_sys, 0, sizeof(g_lo_sys)), memset(g_lo_rec, 0, sizeof(g_lo_rec)), memset(g_lo_link, 0, sizeof(g_lo_link));
    CkInt(g_lo_sys, 0x68, kLoGens), Put(g_lo_sys, 0x70, U(g_lo_rec)), g_lo_category = 0;
    for (int i = 0; i < kLoGens; ++i) CkInt(g_lo_rec[i], 0xC, 0x7000 + i), g_lo_item[pc][i] = i < 2 ? (pc ? 5 : 0) : -1, g_lo_x[pc][i] = 120 + 4 * i + pc * 0.5;
    if (!pc) g_lo_item[0][2] = 0, g_lo_x[0][2] = 400;
    for (int i = 0; i < 3 - pc; ++i) LoMake(i);
    for (int i = 0; i < 4; ++i) FoMake(*g_fo[pc], i, 7, 100);
}

static void CargoOuterRole(bool guest, int64_t given) {
    GrPc& other = g_gr[1];
    g_ou_guest = guest, g_pair.wire.pair.role = guest ? PairRole::Join : PairRole::Host, other.at.decides = guest;
    g_echo.on_title = other.title = false, g_ou_world = other.at.world = true;
    for (int k = 0; k < 2; ++k) OuPcWorld(k, given + k);
    OuRun(20);
    const LONG told = g_ground.sum.told, told_lost = g_ground.lost.told;
    OuCheck(!g_ground.now_mine && OwnsPeople() && OuMaySave(), "with no line nothing is told, and a save may be made");
    OuMeets(), OuRun(260);
    OuCheck(OwnsPeople() == !guest && g_names.his[0].state == 2 && !strcmp(g_names.his[0].text, "Bob"), "the line opens: who decides, and his name, are known");
    GrTurn(guest ? 0 : 1);
    const bool aside = GrParked(LoAt(0)) && GrParked(LoAt(1));
    GrTurn(guest ? 1 : 0);
    OuCheck(aside && GrAt(LoAt(0), g_lo_x[guest][0]) && g_ground.lost.told - told_lost >= (guest ? 0 : 2), "lost cargo: the host's lies there for both, and the guest's own is put away");
    OuCheck((OuTwin(guest ? 0 : 1, LoPiece(0)) != nullptr) && (!guest || (LostRests(g_ground.lost, 0x7000) && LostRests(g_ground.lost, 0x7001) && !LostRests(g_ground.lost, 0x7002))), "...the guest sees the host's piece, and the generators of his own rest");

    GrTurn(0), GrOnSam(10, 0, 110), GrTurn(1), GrOnSam(30, 0, 112), OuRun(10);
    GrTurn(0), GrLay(g_ck_place[10], 110), GrTurn(1), GrLay(g_ck_place[30], 112), OuRun(60);
    OuCheck(GrAt(OuTwin(1, 10), 110) && g_ground.sum.told > told, "what I put down is told in the real list, and lies there for him");
    BYTE* const his = OuTwin(0, 30);
    const BYTE* const account = his ? OwPlace(Rd<int>(his, 0x120)) : nullptr;
    OuCheck(GrAt(his, 112) && account && !strcmp(Rd<const char*>(account, 0x28), "Bob") && GateHolds(Rd<uint64_t>(his, 0x18)), "a row that comes in the real list becomes a stand-in here, with his name, and is kept out of a save");
    if (BYTE* const p = OuTwin(1, 10)) GrTake(p);
    if (BYTE* const p = OuTwin(0, 30)) GrTake(p);
    if (BYTE* const p = guest ? nullptr : OuTwin(1, LoPiece(0))) GrTake(p);
    OuRun(60);
    const bool his_first = guest ? !g_cargo_owner.his : g_ledger.his_first == 1 && g_cargo_owner.his && !strcmp(Rd<const char*>((GrTurn(0), OwPlace(g_cargo_owner.his)), 0x28), "Bob");
    OuCheck(GrParked(OuReal(0, 10)) && GrInHand(OuTwin(1, 10)) && GrParked(OuReal(1, 30)) && GrInHand(OuTwin(0, 30)), "he takes one of mine and I one of his: each is in one place only");
    OuCheck(his_first && (GrTurn(0), CargoParked() == (guest ? 1 : 2)) && !OuMaySave(), "his name is held for the one he had first, and Disconnect would wait");

    GrTurn(0), g_fo_now = g_fo[0], SetGlobal(kFoundManager, nullptr);
    const LONG here = g_finds.taken_here, there = g_finds.taken_there;
    Call<void>(kFoundTake, FoEntry(*g_fo[0], 1)), memset(FoEntry(*g_fo[0], 1), 0, kFoundEach);
    TakeSeen(g_gr_finds[1], FoEntry(*g_fo[1], 2)), memset(FoEntry(*g_fo[1], 2), 0, kFoundEach);
    OuRun(60);
    OuCheck(g_finds.taken_here == here + 1 && !FoEntry(*g_fo[1], 1)[3] && FoEntry(*g_fo[1], 0)[3] == 1, "a crystal I take is gone for him too, and no other");
    OuCheck(g_finds.taken_there == there + 1 && !FoEntry(*g_fo[0], 2)[3] && FoEntry(*g_fo[0], 0)[3] == 1 && g_finds.together, "...and one that he takes is gone here");

    const LONG made = g_ground.sum.made, back = g_ground.sum.back;
    g_ou_world = false, OuRun(200);
    bool waits = GrParked(OuReal(0, 10)) && GrInHand(OuTwin(0, 30)) && g_ground.gap;
    g_ou_world = true, OuRun(30), waits = waits && !g_ground.gap, g_echo.s.bits0 |= kLeaveBits, OuRun(200), waits = waits && g_ground.gap, g_echo.s.bits0 &= ~kLeaveBits, OuRun(60);
    OuCheck(waits && !g_ground.gap && GrParked(OuReal(0, 10)) && GrInHand(OuTwin(1, 10)) && GrParked(OuReal(1, 30)) && GrInHand(OuTwin(0, 30)) && g_ground.sum.made == made && g_ground.sum.back == back, "my world is hidden and shown again: nothing has changed hands, and nothing is made twice");

    g_leave.phase = LeavePhase::Clear, OuRun(5);
    OuCheck(OuMaySave() && !g_cargo_owner.his && GrAt(OuReal(0, 10), 110) && !g_finds.together, "Disconnect: his things are gone, mine lie there, his name is let go of, and the save may be made at once");
    GrTurn(0);
    if (guest) OuCheck(GrAt(LoAt(0), 120) && GrAt(LoAt(1), 124), "...and so do my own things that were put away for his");
    g_leave.phase = LeavePhase::Save, OuRun(5);
    const bool stays = OuMaySave();
    g_leave.phase = LeavePhase::Idle, OuRun(300);
    OuCheck(stays && GrAt(OuReal(0, 10), 110) && GrAt(OuTwin(1, 10), 110) && GrAt(OuReal(1, 30), 112) && GrAt(OuTwin(0, 30), 112), "...taken back: what each of us had of the other one's lies where it lay, for both");

    if (BYTE* const p = OuTwin(1, 10)) GrTake(p);
    if (BYTE* const p = OuTwin(0, 30)) GrTake(p);
    OuRun(30);
    const bool both = GrParked(OuReal(0, 10)) && GrInHand(OuTwin(0, 30));
    OuParts(), OuRun(5);
    OuCheck(both && OuMaySave() && GrAt(OuReal(0, 10), 110) && !OuTwin(0, 30) && !g_cargo_owner.his && !g_finds.together, "the line ends: what he had lies in my world again, nothing of his is left, and the save may be made");
    GrTurn(0);
    if (guest) OuCheck(GrAt(LoAt(0), 120) && GrAt(LoAt(1), 124) && !g_ground.lost.blocks, "...what I had put away for his lies at its place, and its generators run again");
    OuMeets(), OuRun(300);
    OuCheck(GrAt(OuTwin(1, 10), 110) && GrAt(OuTwin(0, 30), 112), "a new line: both lie there for both again");

    if (guest) {
        if (BYTE* const p = OuTwin(0, LoPiece(1))) GrTake(p);
        OuRun(30);
    } else {
        GrTurn(0), GrTake(LoAt(1)), OuRun(30);
    }
    GrTurn(1);
    if (!guest) OuCheck(GrParked(LoAt(1)), "lost cargo I take is told, and his own piece there is put away");
    static const char* const ways[] = {"a cargo menu is open", "my world is hidden", "the game's cargo is busy"};
    for (int way = 0; way < 3; ++way) {
        char text[200];
        if (BYTE* const p = OuTwin(0, 30)) GrTake(p);
        if (BYTE* const p = OuTwin(1, 10)) GrTake(p);
        OuRun(60);
        const bool had = GrInHand(OuTwin(0, 30)) && GrParked(OuReal(0, 10)) && (guest || g_cargo_owner.his);
        GrTurn(0);
        if (way == 0) CkInt(g_ck_mgr, 0x24550, 1);
        g_ou_world = way != 1, g_ou_busy = way == 2;
        OuRun(5), OuParts(), OuRun(20);
        GrTurn(1);
        const bool his_back = guest || GrAt(LoAt(1), g_lo_x[1][1]);
        const bool nameless = !g_cargo_owner.his;
        OuMeets(), OuRun(30);
        int says = 0;
        for (const Hand& h : g_gr[1].g.his.hand) says += h.state == 2;
        _snprintf_s(text, _TRUNCATE, "the line ends and opens while %s: he is not told that I still have what was in my hands on the old line", ways[way]);
        OuCheck(had && !says, text);
        OuCheck(nameless && GrParked(OuReal(0, 10)), "...his name is let go of all the same, and what he had of mine waits until my step runs again");
        GrTurn(0), CkInt(g_ck_mgr, 0x24550, 0), g_ou_world = true, g_ou_busy = 0, OuRun(400), GrTurn(1);
        _snprintf_s(text, _TRUNCATE, "...%s: the lost cargo I had taken is told again, and his own piece is put away again", ways[way]);
        if (!guest) OuCheck(his_back && GrParked(LoAt(1)), text);
        OuCheck(GrAt(OuReal(1, 30), 112) && GrAt(OuTwin(0, 30), 112) && GrAt(OuReal(0, 10), 110) && GrAt(OuTwin(1, 10), 110), "...and all the rest lies there for both, also what each had of the other one's");
    }

    PutD(g_body.spot, 0, 390), OuRun(60);
    const bool near_him = GrAt(OuTwin(1, LoPiece(2)), 400);
    g_body.leaving = true, OuRun(60);
    OuCheck(near_him && !OuTwin(1, LoPiece(2)), "lost cargo far from me and near him is told; with his Sam gone here it is not");
    g_body.leaving = false, PutD(g_body.spot, 0, 101);

    g_echo.on_title = other.title = true, OuParts(), OuRun(5);
    OuCheck(!g_ground.manager && !g_ledger.manager && !g_ground.lost.takens && !g_cargo_owner.his && !g_finds.keeps && OuMaySave(), "on the title nothing is left of it");
    OuCheck(!g_ground.dead && !g_ledger.dead && !g_found_hooks.dead && !g_cargo_gate.dead && !g_cargo_gate.step_dead && !g_cargo_owner.dead && g_ou_sound && !g_gr_wrong && !g_ledger.sum.twice, "no fault, no piece in two places, and every call to the game had what the game's own calls have");
}

static void CargoOuterRehearsal(BYTE* img) {
    g_img = img;
    static Ground ground_was;
    static Finds finds_was;
    const Ledger ledger_was = g_ledger, looked_was[2] = {g_gr[0].l, g_gr[1].l};
    const Names names_was = g_names;
    const TableSet mine_was = g_net.mine;
    auto* const play_was = g_net.play;
    const bool two_was = g_two_pcs, open_was = g_pair.open, title_was = g_echo.on_title, leaving_was = g_body.leaving, gens_was = g_lo_on;
    const LineState seen_was = g_pair.seen;
    const PairRole role_was = g_pair.wire.pair.role;
    const LONG elsewhere_was = g_guest_elsewhere;
    auto* const model_was = g_echo.sam_model;
    const LONG64 bits_was = g_echo.s.bits0, ahead_was = g_time_ahead, again_was = g_cargo_owner.again;
    const LeavePhase phase_was = g_leave.phase;
    BYTE* const body_was = g_body.entity;
    BYTE spot_was[0x40];
    memcpy(spot_was, g_body.spot, sizeof(spot_was));
    ground_was = g_ground, finds_was = g_finds;
    static Ground fresh_ground;
    static Finds fresh_finds;

    g_ground = fresh_ground, g_finds = fresh_finds, g_ledger = {}, PrepareLedger(), PrepareGround();
    Check(g_ground.on && g_ground.lost.on && g_ledger.on && g_found_hooks.on && g_cargo_gate.on && g_cargo_owner.home && !g_cargo_owner.his, "cargo, as the game's step calls it: every part of it is on");

    const struct { uint32_t at; const void* fn; } globals[] = {
        {0x2C173C0, reinterpret_cast<const void*>(&TryAcquireSRWLockExclusive)}, {0x2C173E8, reinterpret_cast<const void*>(&AcquireSRWLockExclusive)}, {0x2C173F0, reinterpret_cast<const void*>(&ReleaseSRWLockExclusive)},
        {0x2C17418, reinterpret_cast<const void*>(&TryAcquireSRWLockShared)}, {0x2C173D8, reinterpret_cast<const void*>(&AcquireSRWLockShared)}, {0x2C173E0, reinterpret_cast<const void*>(&ReleaseSRWLockShared)},
        {0x2C17410, reinterpret_cast<const void*>(&TryEnterCriticalSection)}, {0x2C173F8, reinterpret_cast<const void*>(&EnterCriticalSection)}, {0x2C173A8, reinterpret_cast<const void*>(&LeaveCriticalSection)},
        {0x2C17958, reinterpret_cast<const void*>(&strncmp)}, {kCargoManager, g_ck_mgr}, {kAreaWorld, g_gr_world}, {0x623E540, g_gr_items}, {kAccounts, nullptr}, {0xA1D5CA0, nullptr}, {kMenuData, nullptr},
        {kLostSystem, g_lo_sys}, {kLostData, g_lo_table}, {kFoundManager, nullptr}};
    const struct { uint32_t at; const void* fn; } stands[] = {
        {kCargoBusy, reinterpret_cast<const void*>(&CkBusy)}, {kAreaNow, reinterpret_cast<const void*>(&GrArea)}, {kCargoOut, reinterpret_cast<const void*>(&GrOut)}, {kCargoBody, reinterpret_cast<const void*>(&GrBody)}, {kCargoPut, reinterpret_cast<const void*>(&GrPut)},
        {kCargoSlotList, reinterpret_cast<const void*>(&GrList)}, {0x1193F30, reinterpret_cast<const void*>(&GrPark)}, {kCargoArea, reinterpret_cast<const void*>(&GrSetArea)}, {kSetText, reinterpret_cast<const void*>(&OwSetText)},
        {kFreeText, reinterpret_cast<const void*>(&OwFreeText)}, {kAccountMake, reinterpret_cast<const void*>(&OwMake)}, {kAccountDrop, reinterpret_cast<const void*>(&OwDrop)}, {kLostOf, reinterpret_cast<const void*>(&LoRecordOf)},
        {kFoundAway, reinterpret_cast<const void*>(&FoAway)}};
    constexpr int kGlobals = ARRAYSIZE(globals), kStands = ARRAYSIZE(stands);
    BYTE kept_globals[kGlobals][8], kept_code[kStands][14];
    for (int i = 0; i < kGlobals; ++i) memcpy(kept_globals[i], img + globals[i].at, 8), SetGlobal(globals[i].at, globals[i].fn);
    for (int i = 0; i < kStands; ++i) memcpy(kept_code[i], img + stands[i].at, 14), StandIn(stands[i].at, stands[i].fn);
    void (*const log_was)(const char*, ...) = g_log_now;
    g_log_now = NmHear, g_nm_lines = 0;

    size_t room = 0;
    for (const auto& part : kGrParts) room += part.bytes;
    CargoGate& gate = g_cargo_gate;
    GateEmpties(gate), g_gr_now = -1, g_gr_wrong = 0, g_gr_stops = g_gr_full = g_gr_sticks = false, g_lo_on = true;
    for (int k = 0; k < 2; ++k) {
        GrPc& p = g_gr[k];
        memset(p.store, 0, room), memset(static_cast<void*>(p.held), 0, sizeof(p.held)), memset(static_cast<void*>(p.park), 0, sizeof(p.park));
        p.helds = p.parks = 0, p.given = 0, p.blank_ok = p.leaves = p.title = false, p.at = {}, p.at.his = g_gr[1 - k].sam;
        p.sam[0] = 100 + k, p.sam[1] = 20, p.sam[2] = 3, g_gr_area[k] = 110, g_gr_budget[k] = 9999;
        g_fo[k] = static_cast<FoWorld*>(VirtualAlloc(nullptr, sizeof(FoWorld), MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
    }
    ForgetLedger(g_gr[1].l), g_gr[1].l.sum = {}, g_gr[1].g = fresh_ground, g_gr[1].g.on = g_gr[1].g.lost.on = true, g_gr_finds[1] = fresh_finds;
    for (volatile int& o : g_owners.ours) o = 0;
    g_cargo_owner.again = 0;

    static Tables real_mine, real_his;
    static Shell shells[kShells];
    static BYTE empty[8];
    if (!g_net.mine.shells) g_net.mine = Played(), g_net.mine.shells = shells;
    SetTables(&real_mine, g_net.mine), SetTables(&real_his, Played());
    bool wired = real_mine.table[kGroundTable].first == reinterpret_cast<const BYTE*>(g_ground.mine) && real_his.table[kFoundTable].first == reinterpret_cast<const BYTE*>(g_finds.his);
    for (int k = 0; k < 2; ++k)
        for (Tables* t : {&g_ou_out[k], &g_ou_in[k]}) {
            const bool out = t == &g_ou_out[k];
            for (int i = 0; i < 18; ++i) t->table[i].first = empty, t->table[i].stride = 8, t->table[i].slots = 1, t->table[i].live = [](const Table&, const BYTE*, int, uint64_t* key) { return *key = 0, false; };
            t->tables = 18, SetNameTableAt(t, &g_ou_names[out ? 0 : 1], nullptr);
            SetCargoTablesAt(t, out ? g_gr[1].g.mine : g_gr[1].g.his.row, out ? g_gr[1].g.hand : g_gr[1].g.his.hand, &g_gr[1].g);
            SetFoundTableAt(t, out ? g_gr_finds[1].mine : g_gr_finds[1].his, &g_gr_finds[1]);
            for (int i : {18, kGroundTable, kHandTable, kFoundTable})
                if (!k) t->table[i] = (out ? real_mine : real_his).table[i];
            wired = OpenTables(t) && t->tables == kFoundTable + 1 && wired;
        }
    Check(wired, "cargo, as the game's step calls it: the real lists of my name, cargo, hands and what is found are the ones on the line");
    g_names = {}, g_ou_names[0] = g_ou_names[1] = {}, g_ou_names[0].state = 2, strcpy_s(g_ou_names[0].text, "Bob");

    static BYTE model[0x10], body[0x200];
    g_two_pcs = true, g_pair.open = true, g_pair.seen = LineState::Calling, g_guest_elsewhere = 0, g_net.play = &g_ou_line, g_ou_line.state = LineState::Calling;
    g_echo.sam_model = decltype(g_echo.sam_model)(model), g_echo.s.bits0 = 0, g_leave.phase = LeavePhase::Idle;
    g_body.entity = body, g_body.leaving = false, PutD(g_body.spot, 0, 101), PutD(g_body.spot, 8, 20), PutD(g_body.spot, 16, 3);
    CargoOuterRole(false, 500000);
    CargoOuterRole(true, 900000);

    {
        const LONG dead_was = g_ground.dead;
        const Hand hand_was = g_ground.hand[0];
        g_echo.on_title = false, OuMeets();
        g_ground.dead = 1, g_ground.hand[0].state = 2;
        GroundStep(true, g_ou_sam);
        const bool stays = g_ground.hand[0].state == 2;
        OuParts(), GroundStep(true, g_ou_sam);
        if (!stays || g_ground.hand[0].state) printf("  after a fault: stays %d, then %d, title %d\n", stays, g_ground.hand[0].state, g_echo.on_title);
        Check(stays && !g_ground.hand[0].state, "cargo, as the game's step calls it: after a fault the next line is not told what I had on this one");
        g_ground.dead = dead_was, g_ground.hand[0] = hand_was;
    }

    g_two_pcs = false, g_log_now = log_was;
    for (FoWorld*& w : g_fo) VirtualFree(w, 0, MEM_RELEASE), w = nullptr;
    GateEmpties(gate), gate.refused = gate.worlds = gate.gone = 0, gate.dead = 0;
    for (GatePark& q : gate.park) q = {};
    gate.parks = 0;
    for (volatile int& o : g_owners.ours) o = 0;
    for (int i = 0; i < kStands; ++i) PutBack(img + stands[i].at, kept_code[i], 14);
    for (int i = 0; i < kGlobals; ++i) SetGlobal(globals[i].at, Rd<void*>(kept_globals[i], 0));
    for (void* p : {static_cast<void*>(g_ledger.entry), static_cast<void*>(g_ledger.alias), static_cast<void*>(g_ledger.first), static_cast<void*>(g_ledger.known)}) VirtualFree(p, 0, MEM_RELEASE);
    g_ledger = ledger_was, g_gr[0].l = looked_was[0], g_gr[1].l = looked_was[1], g_ground = ground_was, g_finds = finds_was, g_names = names_was;
    g_net.mine = mine_was, g_net.play = play_was, g_two_pcs = two_was, g_pair.open = open_was, g_pair.seen = seen_was, g_pair.wire.pair.role = role_was, g_guest_elsewhere = elsewhere_was;
    g_echo.on_title = title_was, g_echo.sam_model = model_was, g_echo.s.bits0 = bits_was, g_leave.phase = phase_was, g_time_ahead = ahead_was, g_cargo_owner.again = again_was;
    g_body.entity = body_was, g_body.leaving = leaving_was, memcpy(g_body.spot, spot_was, sizeof(spot_was)), g_lo_on = gens_was;
}
