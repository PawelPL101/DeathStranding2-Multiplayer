#pragma once

static uint8_t g_ck_busy = 0;
static uint8_t CkBusy(BYTE* m) { return m == g_ck_mgr ? g_ck_busy : uint8_t{9}; }

static void CargoLedgerRehearsal(BYTE* img) {
    g_img = img;
    Ledger& l = g_ledger;
    BYTE keep_busy[14], keep_mgr[8];
    memcpy(keep_busy, img + kCargoBusy, 14), memcpy(keep_mgr, img + kCargoManager, 8);
    PrepareLedger();
    Check(l.on, "cargo list: the game's code is as it was read");
    bool off = true;
    for (uint32_t at : {0x11E9D07u, 0x11D6D51u - 2, 0x11C5D3Eu, 0x11C60ACu, 0x11C8CB7u}) {
        DWORD old;
        VirtualProtect(img + at, 1, PAGE_EXECUTE_READWRITE, &old), img[at] ^= 1;
        PrepareLedger(), off = off && !l.on;
        img[at] ^= 1, VirtualProtect(img + at, 1, old, &old);
    }
    PrepareLedger();
    Check(off && l.on, "cargo list: one byte that differs, and only this part stays off");
    StandIn(kCargoBusy, reinterpret_cast<const void*>(&CkBusy)), SetGlobal(kCargoManager, g_ck_mgr);
    void (*const log_was)(const char*, ...) = g_log_now;
    g_log_now = NmHear, g_nm_lines = 0, InterlockedExchange(&g_event_count, 0), g_ck_busy = 0;
    ForgetLedger(l), l.sum = {}, l.next = 0;
    CkManager(kCkPlaces);
    memset(g_ck_item, 0, sizeof(g_ck_item));
    for (int i = 0; i < 8; ++i) CkInt(g_ck_item[i], 0x44, 0x1000 + i);
    const LONG64 given = 5000;
    Put(g_ck_mgr, 0x242C0, given);
    LedgerIn in = {};
    in.world = true;
    auto pass = [&] {
        const LONG was = l.sum.passes;
        for (int i = 0; i < 40 && l.sum.passes == was; ++i) LedgerStep(l, in);
        return l.sum.passes != was;
    };

    const struct { int carrier; BYTE slot; } where[] = {{-1, 0}, {0, 8}, {1, 1}, {2, 0}, {3, 0}, {4, 38}, {7, 28}, {5, kReservedSlot}, {5, 27}, {6, 0}};
    for (int i = 0; i < 1300; ++i) {
        BYTE* const p = CkPiece(i, 1000 + i, i % 5);
        PutD(p, 0x40, i), PutD(p, 0x48, 2), PutD(p, 0x50, 3);
        const auto& w = where[i < 1000 ? i / 100 : 0];
        CkInSlot(i, w.carrier, w.slot);
        if (i % 10 == 0) Put(p, 0x28, 0x500001234ull), Put(p, 0x30, 77);
    }
    static BYTE before[sizeof(g_ck_place)], before_mgr[sizeof(g_ck_mgr)];
    memcpy(before, g_ck_place, sizeof(before)), memcpy(before_mgr, g_ck_mgr, sizeof(before_mgr));
    Check(pass() && l.pieces == 1300 && l.at_kind[kOnGround] == 500 && l.at_kind[kOnPlayer] == 200 && l.at_kind[kOnVehicle] == 200 && l.at_kind[kOnShelf] == 300 && l.at_kind[kCargoParked] == 100 && !l.at_kind[kElsewhere],
          "cargo list: every piece once, each in its kind of place");
    Check(l.of_orders == 130, "cargo list: pieces of an order are told apart");
    Check(!l.sum.twice && !l.sum.reused && !l.sum.moved && !l.sum.gone && !l.sum.misplaced, "cargo list: nothing is wrong with them");
    pass(), pass();
    Check(l.pieces == 1300 && !l.sum.twice && !l.sum.reused && !l.sum.moved && !l.sum.gone && !l.sum.worn && !l.sum.rolled && l.sum.fresh == 1300, "cargo list: looked at again and again, nothing has changed");
    Check(!memcmp(before, g_ck_place, sizeof(before)) && !memcmp(before_mgr, g_ck_mgr, sizeof(before_mgr)), "cargo list: not one byte of the game is changed");
    const auto id_at = [](int i) { return Rd<uint64_t>(g_ck_place[i], 0x18); };
    const CargoName name = CargoNameOf(l, id_at(7));
    Check(name.number == 8 && name.whose == kCargoMine && !CargoNameOf(l, 7ull << 41 | 1).number && EntryNamed(l, name) == EntryOf(l, id_at(7)) && !EntryNamed(l, {kCargoMine, 5000}) && !EntryNamed(l, {}),
          "cargo list: a piece has a name for all PCs: whose it is and a number; it is found by it, a stranger has none");

    const auto owner = [&](int i) { const LedgerEntry* const e = EntryOf(l, id_at(i)); return e ? e->owner : 99; };
    Check(owner(1) == kNobodys && owner(10) == kCargoMine && owner(101) == kCargoMine && owner(301) == kNobodys && l.of_nobody == 1300 - 130 - 180, "cargo list: whose they are at first: orders and what he carries are his, the rest nobody's");
    CkInSlot(1, 1, 1), CkInSlot(2, 3, 0), pass();
    const bool took = owner(1) == kCargoMine && owner(2) == kCargoMine && l.sum.taken == 2;
    CkInSlot(1, -1, 0), CkInSlot(2, -1, 0), pass();
    Check(took && owner(1) == kCargoMine && owner(2) == kCargoMine, "cargo list: picked up, or put on his truck: his, also when he has put it down again");
    Check(FirstOwner(l, id_at(1), 2) == kCargoMine && FirstOwner(l, id_at(11), 2) == 2 && FirstOwner(l, id_at(11), 3) == 2 && FirstOwner(l, id_at(10), 2) == kCargoMine && FirstOwner(l, 11ull << 41 | 5, 2) == kNobodys,
          "cargo list: the first one who has it owns it for good, no second one after him; an order stays its owner's; a piece that is not there is nobody's");
    CkInSlot(11, 1, 1), pass(), CkInSlot(11, -1, 0), pass();
    Check(owner(11) == 2 && l.sum.taken == 3, "cargo list: I carry what the other player had first: it stays his");
    for (int bit : {8, 9}) CkInt(CkPiece(1450 + bit, 6000 + bit, 0), 0xE8, 1 << bit);
    CkInt(CkPiece(1460, 6010, 0), 0xE8, 1 << 10), pass();
    Check(owner(1458) == kCargoMine && owner(1459) == kCargoMine && owner(1460) == kNobodys, "cargo list: what the game says he has had in his hands before is his");
    CkInt(g_ck_mgr, 0x60, 1300), pass(), pass();
    l.sum.moved = l.sum.gone = l.sum.fresh = l.sum.taken = 0, l.sum.fresh = 1300;

    CkInSlot(3, 1, 1);
    pass();
    Check(l.sum.moved == 1 && l.at_kind[kOnGround] == 499 && l.at_kind[kOnPlayer] == 201, "cargo list: picked up: one move");
    CkInSlot(3, -1, 0), PutD(g_ck_place[4], 0x40, 90);
    const float hurt = 40;
    memcpy(g_ck_place[5] + 0x84, &hurt, 4);
    pass();
    Check(l.sum.moved == 2 && l.sum.rolled == 1 && l.sum.worn == 1, "cargo list: put down, rolled, damaged: each is told apart");

    CkInt(g_ck_mgr, 0x24550, 1);
    CkInSlot(3, 1, 1), CkInSlot(6, 2, 0);
    Check(!pass() && l.sum.moved == 2 && l.sum.menu > 0, "cargo list: while the cargo menu is open nothing is looked at");
    CkInSlot(3, -1, 0), CkInSlot(6, -1, 0), CkInt(g_ck_mgr, 0x24550, 0);
    pass();
    Check(l.sum.moved == 2, "cargo list: the menu's moves were undone: no change");
    CkInt(g_ck_mgr, 0x24550, 1), CkInSlot(6, 2, 0);
    pass();
    CkInt(g_ck_mgr, 0x24550, 0), pass();
    Check(l.sum.moved == 3, "cargo list: the menu was closed with a yes: one move");

    g_ck_place[8][0x83] = 3;
    pass();
    const bool still = !l.sum.gone;
    pass();
    Check(still && l.sum.gone == 1 && l.pieces == 1299, "cargo list: a piece that is being deleted is gone, the second time it is missed");
    Put(g_ck_place[8], 0x18, 8ull << 41 | 4000), g_ck_place[8][0x83] = 1, CkInSlot(8, 0, 9);
    pass();
    Put(g_ck_place[9], 0x18, 9ull << 41 | 4001), CkInSlot(9, 0, 9);
    pass();
    Check(l.sum.reused == 1 && l.sum.moved == 3 && l.sum.gone == 2 && l.sum.fresh == 1302 && l.pieces == 1300 && CargoNameOf(l, 9ull << 41 | 4001).number > 1303 && owner(9) == kCargoMine && !CargoNameOf(l, 9ull << 41 | 1009).number,
          "cargo list: a place used again holds a new piece, not the old one that moved");

    g_nm_lines = 0;
    const CargoName his1 = {2, 1011}, his2 = {2, 1012};
    const auto stand_in = [&](int place, int number, CargoName of) { const uint64_t id = static_cast<uint64_t>(place) << 41 | number; return CkPiece(place, number, 0), NameCargo(l, id, of, 2); };
    stand_in(1399, 1500, his1), pass();
    Check(!l.sum.twice && l.stand_ins == 1 && owner(1399) == 2 && EntryNamed(l, his1) == EntryOf(l, id_at(1399)) && CargoNameOf(l, id_at(1399)).whose == 2 && !SameName(CargoNameOf(l, id_at(1399)), {kCargoMine, 1011}),
          "cargo list: a piece that stands for one of another PC has the name and the owner it was told, from the first look on; it is not my piece with that number");
    NameCargo(l, id_at(1399), his1, kNobodys), CkInSlot(1399, 1, 1), pass(), CkInSlot(1399, -1, 0), pass();
    Check(owner(1399) == kNobodys && FirstOwner(l, id_at(1399), kCargoMine) == kCargoMine, "cargo list: a stand-in I pick up: whose it is then, its own PC says");
    l.sum.moved = 3, l.sum.taken = 0;
    stand_in(1400, 1501, his1), pass();
    Check(l.sum.twice == 1 && l.twins == 1 && NmSaid("IN TWO PLACES") == 1, "cargo list: ALARM: the same piece in two places, with a line in the log");
    pass();
    Check(l.sum.twice == 1, "cargo list: ...once, not in every pass");
    CkInt(g_ck_mgr, 0x60, Rd<int>(g_ck_mgr, 0x60) - 1);
    pass(), pass();
    Check(!l.twins && l.sum.twice == 1 && EntryNamed(l, his1), "cargo list: ...and it is over when the second one is gone");
    stand_in(1400, 1502, his1), pass();
    const bool both = l.twins == 1 && l.sum.twice == 2;
    g_ck_place[1399][0x83] = 3, pass(), pass();
    Check(both && !l.twins && EntryNamed(l, his1) == EntryOf(l, id_at(1400)), "cargo list: ...also when it is the first one that goes");
    Check(NameCargo(l, id_at(1400), his2, 2) && !EntryNamed(l, his1) && EntryNamed(l, his2), "cargo list: a name can be given again to a piece that is there");
    {
        const CargoName front = {2, 200}, behind = {2, 200 + kLedgerNames};
        stand_in(1401, 4200, front), pass(), stand_in(1402, 4201, behind), pass();
        const bool same_spot = NameSpot(front) == NameSpot(behind);
        Put(g_ck_place[1402], 0x18, 1402ull << 41 | 4300), pass();
        stand_in(1403, 4202, front), pass();
        Check(same_spot && l.sum.twice == 3 && l.twins == 1 && !EntryNamed(l, behind), "cargo list: ALARM also when another piece with a name kept at the same spot has gone");
        const bool on = g_cargo_gate.on;
        g_cargo_gate.on = true;
        const uint32_t next = l.next;
        for (int k : {1404, 1405}) CkPiece(k, 4400, 0), CargoGateToo(id_at(k), 0x1000);
        pass();
        Check(l.next == next && l.sum.twice == 3 && EntryOf(l, id_at(1404))->stand_in && !CargoNameOf(l, id_at(1404)).number && owner(1404) == kNobodys, "cargo list: a stand-in without a name is no piece of mine");
        GateEmpties(g_cargo_gate), g_cargo_gate.on = on;
        CkInt(g_ck_mgr, 0x60, 1300), pass(), pass();
        Check(l.pieces == 1300 && !l.twins && !l.stand_ins, "cargo list: ...and all of them are gone again");
        l.sum.twice = 1, l.sum.gone = 2, l.sum.reused = 1;
    }
    g_ck_live[Rd<int>(g_ck_mgr, 0x60)] = g_ck_place[20], CkInt(g_ck_mgr, 0x60, Rd<int>(g_ck_mgr, 0x60) + 1);
    pass();
    const bool listed = l.sum.listed_twice == 1 && l.pieces == 1300;
    CkInt(g_ck_mgr, 0x60, Rd<int>(g_ck_mgr, 0x60) - 1);
    const uint64_t right = Rd<uint64_t>(g_ck_place[21], 0x18);
    Put(g_ck_place[21], 0x18, 22ull << 41 | 1021), pass();
    Check(listed && l.sum.misplaced == 1, "cargo list: a piece listed twice, and one whose id names another place, are counted");
    Put(g_ck_place[21], 0x18, right), pass(), pass();

    const LONG gone_before = l.sum.gone, moved_before = l.sum.moved;
    g_ck_busy = 1, CkInSlot(30, 1, 1);
    Check(!pass() && l.sum.busy > 0 && l.sum.moved == moved_before, "cargo list: while the game is busy with cargo (loading, another area) nothing is looked at");
    g_ck_busy = 0, CkInSlot(30, -1, 0);
    auto* const lock = reinterpret_cast<SRWLOCK*>(g_ck_mgr + kCargoLock);
    AcquireSRWLockExclusive(lock);
    Check(!pass() && l.sum.locked > 0, "cargo list: while the game changes its list it is not waited for, only tried again");
    ReleaseSRWLockExclusive(lock);
    in.world = false;
    Check(!pass(), "cargo list: not in the world, nothing");
    in.world = true;
    Check(pass() && l.sum.moved == moved_before && l.sum.gone == gone_before && TryAcquireSRWLockExclusive(lock), "cargo list: afterwards all is as before, and the game's lock is free");
    ReleaseSRWLockExclusive(lock);
    Put(g_ck_mgr, 0x242C0, 4000);
    const LONG fresh_before = l.sum.fresh, worlds_before = l.sum.worlds;
    const uint32_t number_before = l.next;
    l.alias[50] = {id_at(50), his1, 2};
    pass();
    Check(l.sum.worlds == worlds_before + 1 && CargoNameOf(l, id_at(0)).number > number_before && CargoNameOf(l, id_at(50)).whose == kCargoMine && owner(11) == kNobodys && l.sum.gone == gone_before && l.sum.fresh == fresh_before + 1300 && l.pieces == 1300, "cargo list: another save is loaded: the list begins anew, nothing counts as gone, and no number is used again");
    in.title = true, LedgerStep(l, in), in.title = false;
    const bool empty = !l.pieces && !l.knowns && !EntryOf(l, id_at(0));
    Put(g_ck_mgr, 0x242C0, 9000), pass();
    Check(empty && l.sum.worlds == worlds_before + 2 && l.pieces == 1300 && l.sum.gone == gone_before, "cargo list: the title ends a world");
    CkInt(g_ck_mgr, 0x30, kPlacesMost + 1);
    Check(!pass() && l.sum.no_room > 0, "cargo list: more places than an id can name: it does not look, and says so");
    CkInt(g_ck_mgr, 0x30, kCkPlaces);

    {
        static BYTE* const big = static_cast<BYTE*>(VirtualAlloc(nullptr, 96 << 20, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
        l.sum.cost = l.sum.worst = l.sum.steps = 0;
        LONG64 cold = 0, cold_worst = 0;
        int steps = 0;
        const LONG was = l.sum.passes;
        for (; l.sum.passes < was + 6; ++steps) {
            for (int i = 0; big && i < 96 << 20; i += 64) ++big[i];
            const LONG64 t0 = Now();
            LedgerStep(l, in);
            const LONG64 t = Now() - t0;
            cold += t, cold_worst = t > cold_worst ? t : cold_worst;
        }
        LONG64 warm = Now();
        for (int i = 0; i < 600; ++i) LedgerStep(l, in);
        warm = Now() - warm;
        const double us = 1e6 / static_cast<double>(g_echo.freq);
        printf("      (1,300 pieces: %d steps a pass; a step %.0f us cold, worst %.0f us; %.1f us warm)\n", steps / 6, cold * us / steps, cold_worst * us, warm * us / 600);
        Check(cold * us / steps < 200, "cargo list: a step costs less than 0.2 ms, also when nothing of it is in the processor's memory");
        VirtualFree(big, 0, MEM_RELEASE);
    }

    g_nm_lines = 0, LogLedger();
    Check(NmSaid("cargo list: pieces 1300 (ground") == 1 && NmSaid("IN TWO PLACES now 0") == 1 && NmSaid("places reused 1") == 1 && !NmSaid("OFF"), "cargo list: one line of the log says what is where");
    Put(g_ck_place[40], 0x98, 0x10);
    for (int i = 0; i < 40; ++i) Guarded(&l.dead, "the cargo list", [&] { LedgerStep(l, in); });
    const bool free = TryAcquireSRWLockExclusive(lock);
    if (free) ReleaseSRWLockExclusive(lock);
    g_nm_lines = 0, LogLedger();
    Check(l.dead && free && NmSaid("OFF AFTER A FAULT") == 1, "cargo list: after a fault only this is off, the game's lock is given back, and the log says so");

    ForgetLedger(l), l.sum = {}, l.next = 0, InterlockedExchange(&l.dead, 0);
    PutBack(img + kCargoBusy, keep_busy, 14), SetGlobal(kCargoManager, reinterpret_cast<const void*>(Rd<uint64_t>(keep_mgr, 0)));
    g_log_now = log_was;
}
