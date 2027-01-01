#pragma once

template <class W> static void GrFresh(W new_world, int64_t given) {
    for (GrPc& p : g_gr) p.at.on = p.leaves = p.title = false;
    GrRun(5);
    for (int k = 0; k < 2; ++k) {
        GrTurn(k), new_world(given + k), GateEmpties(g_cargo_gate), g_cargo_gate.manager = g_ck_mgr;
        for (GatePark& q : g_cargo_gate.park) q = {};
        g_cargo_gate.parks = 0, g_gr[k].at.decides = k == 0, g_gr[k].at.his = g_gr[1 - k].sam, g_gr[k].sam[0] = 100, g_gr[k].at.world = true, g_gr_area[k] = 110;
        memset(g_lo_sys, 0, sizeof(g_lo_sys)), memset(g_lo_rec, 0, sizeof(g_lo_rec)), memset(g_lo_link, 0, sizeof(g_lo_link));
    }
    GrRun(5);
}

static int g_mn_account = 0, g_mn_panels = 0;
static uint8_t MnPanel(void*, void*, const int* account) { return g_mn_account = *account, ++g_mn_panels, uint8_t{1}; }
static void CargoHisNameRehearsal(BYTE* img, int his_place, int own_place, int order_place) {
    CargoOwner& c = g_cargo_owner;
    Check(c.home && c.whose.written && c.panel.written && c.ask[0].written && c.ask[1].written, "cargo owner: his name on my cargo: the game's code is as it was read, and all four places are changed");
    {
        const CargoOwner was = c;
        c.whose.Disable(), c.panel.Disable(), c.ask[0].Disable(), c.ask[1].Disable();
        const bool clean = img[kAsksWhose] == 0x48 && img[kOwnerPanel] == 0x48 && img[0x165711A] == 0xB2 && img[0x16578B0] == 0x1C;
        NearPage page;
        bool off = page.Allocate(img, 0x10000000);
        for (uint32_t at : {kIsAnothers + 12, 0x16488E4u, 0x1657118u, 0x16578ABu, kAsksWhose + 12, 0xC06BBDu, 0x165712Du, 0x16578C3u, 0x1657133u, 0x16578C9u, kOwnerPanel + 13, 0x16C5B4Cu, 0x16C11A6u, 0x16C14CEu, 0x16C14E5u, 0x16C159Eu, 0x11D6E13u, 0x11D6E25u, 0x11D6E31u, 0x165711Au, 0x16578B1u}) {
            DWORD old;
            VirtualProtect(img + at, 1, PAGE_EXECUTE_READWRITE, &old), img[at] ^= 1;
            page.used = 0, c.on = true, PrepareHisOnMine(page), off = off && !c.home && c.on;
            img[at] ^= 1, VirtualProtect(img + at, 1, old, &old);
        }
        c = was;
        c.whose.Enable(), c.panel.Enable(), c.ask[0].Enable(), c.ask[1].Enable();
        Check(clean && off && c.home && img[kAsksWhose] == 0xE9, "cargo owner: one byte that differs, and only his name on my cargo stays off");
    }
    const Ledger kept = g_ledger;
    g_ledger = g_gr[0].l;
    GrTurn(0);
    const int users = Rd<int>(g_ow->accounts, 0);
    (void)users;
    const uint64_t his = Rd<uint64_t>(g_ck_place[his_place], 0x18), own = Rd<uint64_t>(g_ck_place[own_place], 0x18), order = Rd<uint64_t>(g_ck_place[order_place], 0x18);
    Check(HisFirst(his) && !HisFirst(own) && !HisFirst(order) && !HisFirst(~0ull) && !HisFirst(0) && g_ledger.his_first == 1, "cargo owner: what he picked up first is his, also in my world; my own and my order's are not");
    CargoOwnerStep(true, nullptr);
    const bool nameless = !c.his;
    c.again = 0, CargoOwnerStep(true, "Bob");
    const int handle = c.his;
    const auto held = [&] { const BYTE* const o = OwPlace(handle); return o && Rd<int>(o, 0) == handle ? Rd<int>(o, 0x10) : 0; };
    Check(nameless && handle && Ours(g_owners, handle) && held() == 1 && !strcmp(Rd<const char*>(OwPlace(handle), 0x28), "Bob"), "cargo owner: his account is held once, and it is one of the mod's");

    BYTE* const page2 = static_cast<BYTE*>(VirtualAlloc(nullptr, 0x1000, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE));
    alignas(16) static BYTE look[0x80];
    const auto ask = [&](uint32_t back, const void* a, const void* b) {
        BYTE code[] = {0x48, 0x83, 0xEC, 0x28, 0x48, 0xB8, 0, 0, 0, 0, 0, 0, 0, 0, 0xFF, 0xE0};
        static const BYTE home[5] = {0x48, 0x83, 0xC4, 0x28, 0xC3};
        Put(code, 6, U(img + back - 5)), memcpy(page2, code, sizeof(code));
        BYTE bytes[5];
        memcpy(bytes, img + back, 5), PutBack(img + back, home, 5);
        const bool r = (reinterpret_cast<uint64_t (*)(const void*, const void*)>(page2)(a, b) & 0xFF) != 0;
        return PutBack(img + back, bytes, 5), r;
    };
    const auto look_at = [&](uint64_t id) { memset(look, 0, sizeof(look)), Put(look, 0x20, id), look[0x28] = 4, look[0x30] = 1; };
    bool yes = true, no = true, name = true, stays = true;
    for (int i = 0; i < 2; ++i) {
        const uint32_t is = kIsAsked[i] + (i ? 4u : 6u), whose = kWhoseAsked[i];
        look_at(his), yes = yes && ask(is, nullptr, look);
        look[0x4F] = 1, no = no && !ask(is, nullptr, look);
        look_at(his), look[0x28] = 3, no = no && !ask(is, nullptr, look);
        no = no && !ask(is, nullptr, nullptr);
        look_at(own), no = no && !ask(is, nullptr, look);
        look_at(order), no = no && !ask(is, nullptr, look);
        look_at(own), look[0x2C] = 0x10, yes = yes && ask(is, nullptr, look);
        look_at(his);
        int account = 0;
        ask(whose, look, &account), name = name && account == handle && held() == 2;
        Call<void>(kAccountDrop, &account);
        account = 0, look_at(own), ask(whose, look, &account), stays = stays && !account;
        account = 77, look_at(his), ask(whose, look, &account), stays = stays && account == 77;
    }
    Check(yes && no, "cargo owner: the look window is told that it is another player's, for a piece he had first and for nothing else");
    Check(name && stays && held() == 1, "cargo owner: ...and it gets his account, held once more for it");
    {
        void* const panel_was = c.panel.call_original;
        c.panel.call_original = reinterpret_cast<void*>(&MnPanel);
        static BYTE things[8][0x118];
        for (BYTE* t : {things[5], things[6]}) Put(t, 8, 1);
        Put(things[7], 8, ~0ull), Put(things[5], 0xB8, his), Put(things[6], 0xB8, own);
        const uint64_t things_was = Rd<uint64_t>(g_ck_mgr, 0x48);
        Put(g_ck_mgr, 0x48, U(things));
        const auto panel = [&](uint64_t id, int account) {
            static const BYTE begin[] = {0x41, 0x56, 0x48, 0x83, 0xEC, 0x20, 0x49, 0xBE}, home[7] = {0x48, 0x83, 0xC4, 0x20, 0x41, 0x5E, 0xC3};
            BYTE code[32];
            memset(look, 0, sizeof(look)), Put(look, 0x40, id), look[0x28] = 8, look[0x30] = 1;
            memcpy(code, begin, 8), Put(code, 8, U(look)), code[16] = 0x48, code[17] = 0xB8, Put(code, 18, U(img + kPanelAsked - 5)), code[26] = 0xFF, code[27] = 0xE0;
            memcpy(page2, code, 28);
            BYTE bytes[7];
            memcpy(bytes, img + kPanelAsked, 7), PutBack(img + kPanelAsked, home, 7), g_mn_account = -5;
            reinterpret_cast<uint8_t (*)(void*, void*, const int*)>(page2)(look, look, &account);
            PutBack(img + kPanelAsked, bytes, 7);
            return g_mn_account;
        };
        const auto mark = [](uint64_t i) { return 3ull << 56 | i << 41 | 9; };
        const LONG shown = c.on_mine;
        Check(panel(mark(5), 0) == handle && c.on_mine == shown + 1 && panel(mark(6), 0) == 0 && panel(mark(7), 0) == 0 && panel(5ull << 41, 0) == 0 && panel(~0ull, 0) == 0 && panel(mark(5), 123) == 123 && g_mn_panels == 6 && !c.dead,
              "cargo owner: the panel on the map gets his account for such a piece, and what the game had for everything else");
        c.panel.call_original = panel_was, Put(g_ck_mgr, 0x48, things_was);
    }
    CargoOwnerStep(false, "Bob");
    int left = 0;
    for (int i = 0; i < 600; ++i) left += Rd<int>(g_ow->accounts, i * 0x68u) == handle;
    look_at(his);
    Check(!c.his && !left && !ask(kIsAsked[0] + 6, nullptr, look), "cargo owner: we part, or I leave: his account is let go of before the save, and my cargo is mine to look at");
    VirtualFree(page2, 0, MEM_RELEASE);
    g_ledger = kept, c.again = 0;
}

template <class W> static void CargoMendedRehearsal(BYTE* img, W new_world) {
    GrPc &a = g_gr[0], &b = g_gr[1];
    g_lo_on = false;
    for (GrPc* p : {&a, &b}) p->g.sum = {}, p->l.sum = {}, p->g.lost.on = false;
    g_gr_wrong = 0;
    GrFresh(new_world, 200);
    a.at.on = b.at.on = true, GrRun(5);
    const auto lay = [&](int place, double x) { GrTurn(0), GrOnSam(place, 0, x), GrRun(4), GrTurn(0), GrLay(g_ck_place[place], x), GrRun(60); };
    const auto he_takes = [&](int place) { GrTurn(1); if (BYTE* const p = GrTwin(place)) GrTake(p); GrRun(20); };
    uint8_t copy[0x160];

    lay(40, 150), lay(1, 141), he_takes(40), GrTurn(1);
    if (BYTE* const p = GrTwin(40)) Call<void>(kCargoRemove, static_cast<BYTE*>(g_ck_mgr), p);
    GrRun(260), GrTurn(0);
    const bool away = GrParked(g_ck_place[40]) && a.g.sum.used == 1 && a.g.sum.used_kept == 1 && b.g.sum.lost == 1 && CargoParked() == 1 && !a.g.now_his;
    const bool noted = GateAsLying(g_ck_place[40], copy) && Rd<double>(copy, 0x40) == 150;
    int offered = 0;
    for (int i = 0; i < 40; ++i) GrRun(60), GrTurn(1), offered += GrTwin(40) != nullptr;
    Check(away && noted && !offered && b.g.sum.made == 2, "cargo hands: he uses it up: it is gone for both, and forty seconds later he has not been given it again");
    a.at.on = b.at.on = false, GrRun(10), GrTurn(0);
    const bool mine_again = GrAt(g_ck_place[40], 150) && !CargoParked() && a.g.sum.used_back == 1;
    a.at.on = b.at.on = true, GrRun(200), GrTurn(1);
    const bool not_told = !GrTwin(40) && GrTwin(1);
    GrTurn(0), GrTake(g_ck_place[40]), GrRun(5), GrTurn(0), GrLay(g_ck_place[40], 150), GrRun(100), GrTurn(1);
    Check(mine_again && not_told && !GrTwin(40), "cargo hands: ...when we part it lies in my world again, but he never gets it a second time");
    he_takes(1), GrTurn(1), b.at.world = false;
    if (BYTE* const p = GrTwin(1)) Call<void>(kCargoRemove, static_cast<BYTE*>(g_ck_mgr), p);
    GrRun(6), b.at.world = true, GrRun(400);
    Check(a.g.sum.used == 1 && !GrWrongNow(0, 1, 2), "cargo hands: it went while his game was loading: that is not used up, it lies there again");
    lay(41, 151), g_gr_cut = true, GrTurn(1), GrTake(GrTwin(41)), GrRun(3), GrTurn(1), Call<void>(kCargoRemove, static_cast<BYTE*>(g_ck_mgr), GrTwin(41)), GrRun(10), g_gr_cut = false, GrRun(60), GrTurn(0);
    const bool quick = GrParked(g_ck_place[41]) && a.g.sum.used == 2;
    lay(42, 152), g_gr_cut = true, GrTurn(1), GrTake(GrTwin(42)), GrRun(3), GrTurn(1), Call<void>(kCargoRemove, static_cast<BYTE*>(g_ck_mgr), GrTwin(42)), GrRun(10), GrTurn(0), g_gr_full = true, g_gr_cut = false, GrRun(60), GrTurn(0);
    const bool lies = GrAt(g_ck_place[42], 152) && a.g.sum.used == 3;
    g_gr_full = false, GrRun(400), GrTurn(1);
    if (!quick || !lies) printf("      quick %d, lies %d, used %ld, no park %ld, x %.1f\n", quick, lies, a.g.sum.used, a.g.sum.no_park, Rd<double>(g_ck_place[42], 0x40));
    Check(quick && lies && !GrTwin(42) && !GrTwin(41), "cargo hands: used up before I had heard of it, or with no place to park it: he does not get it again either");
    {
        int full = 0;
        GrTurn(0);
        for (DropUsed& u : a.g.used) full += u.id != 0;
        DropUsed keep[kUseds];
        memcpy(static_cast<void*>(keep), a.g.used, sizeof(keep));
        lay(43, 153), he_takes(43), GrTurn(0);
        for (DropUsed& u : a.g.used) if (!u.id) u.id = Rd<uint64_t>(g_ck_place[41], 0x18);
        GrTurn(1), Call<void>(kCargoRemove, static_cast<BYTE*>(g_ck_mgr), GrTwin(43)), GrRun(60), GrTurn(0);
        const bool back = GrAt(g_ck_place[43], 153);
        memcpy(static_cast<void*>(a.g.used), keep, sizeof(keep)), GrRun(400), GrTurn(1);
        Check(full == 1 && back && !GrTwin(43), "cargo hands: ...nor when more has been used up than can be put away");
    }

    GrTurn(0);
    const int kept_away = CargoParked();
    he_takes(1), GrTurn(1), GrLay(GrTwin(1), 700), b.sam[0] = 700, GrRun(60), GrTurn(0);
    const bool far_off = GrParked(g_ck_place[1]) && CargoParked() == kept_away && !a.g.now_his;
    const bool says = GateAsLying(g_ck_place[1], copy) && Rd<double>(copy, 0x40) == 700;
    GrTurn(1);
    Check(far_off && says && GrAt(GrTwin(1), 700) && b.g.now_here >= 1 && !b.g.now_hands, "cargo hands: he lays it down 600 m from me: it lies there for him, mine waits parked, and a save says that it lies there");
    he_takes(1), GrTurn(0);
    const bool carried = GrParked(g_ck_place[1]) && CargoParked() == kept_away + 1 && a.g.now_his == 1;
    GrTurn(1), GrLay(GrTwin(1), 710), GrRun(60), GrTurn(1), PutD(GrTwin(1), 0x40, 712), GrRun(60), GrTurn(0);
    const bool pushed_far = GrParked(g_ck_place[1]) && GateAsLying(g_ck_place[1], copy) && Rd<double>(copy, 0x40) == 712;
    a.sam[0] = 650, GrRun(60), GrTurn(0);
    Check(carried && pushed_far && GrAt(g_ck_place[1], 712) && a.g.sum.far_out == 1 && !GrWrongNow(0, 1, 2), "cargo hands: ...he can take it up again there, and push it; when I come near, mine lies where his does");
    GrTurn(0);
    int notes = 0;
    for (const GatePark& q : g_cargo_gate.park) notes += q.id && static_cast<uint64_t>(q.id) == Rd<uint64_t>(g_ck_place[1], 0x18);
    Check(!notes, "cargo hands: ...and is noted as parked no more");
    he_takes(1), a.sam[0] = 100, GrTurn(1), GrLay(GrTwin(1), 700), GrRun(60);
    a.at.on = b.at.on = false, GrRun(100), GrTurn(0);
    const bool waits = GrParked(g_ck_place[1]) && GateAsLying(g_ck_place[1], copy) && Rd<double>(copy, 0x40) == 700;
    a.sam[0] = 690, GrRun(10), GrTurn(0);
    Check(waits && GrAt(g_ck_place[1], 700), "cargo hands: he goes, and it still lies far from me: noted, and there when I come");
    a.sam[0] = b.sam[0] = 100, a.at.on = b.at.on = true, GrRun(100);
    GrTurn(0), GrTake(g_ck_place[1]), GrRun(5), GrTurn(0), GrLay(g_ck_place[1], 141), GrRun(60);
    Check(!GrWrongNow(0, 1, 2), "cargo hands: ...and together again as ever");
    lay(44, 144), g_gr_cut = true, GrTurn(1), GrTake(GrTwin(44)), GrRun(3), GrTurn(1), GrLay(GrTwin(44), 720), GrRun(40), g_gr_cut = false, GrRun(40), GrTurn(0);
    Check(GrParked(g_ck_place[44]) && !CargoParked() && a.g.sum.far_laid >= 3, "cargo hands: taken and laid down far away before I had heard of it: the same");

    const LONG pushed = a.g.sum.pushed;
    const int made = b.g.sum.made;
    GrTurn(1), PutD(GrTwin(1), 0x40, 145), GrRun(60), GrTurn(0);
    const LedgerEntry* const e = EntryOf(a.l, Rd<uint64_t>(g_ck_place[1], 0x18));
    Check(GrAt(g_ck_place[1], 145) && a.g.sum.pushed == pushed + 1 && e && e->owner == kCargoMine && !GrWrongNow(0, 1, 2) && b.g.sum.made == made, "cargo ground: he pushes mine with his truck: it is moved here too, and stays mine");
    const LONG moves = a.g.sum.pushed + b.g.sum.put_back;
    GrRun(600);
    Check(a.g.sum.pushed + b.g.sum.put_back == moves, "cargo ground: ...once, and then there is peace");
    GrTurn(0);
    BYTE* const order = GrOnSam(20, 0, 130);
    Put(order, 0x28, 0x500001234ull), Put(order, 0x30, 77);
    GrRun(5), GrTurn(0), GrLay(g_ck_place[20], 130), GrRun(60), GrTurn(1);
    if (BYTE* const p = GrTwin(20)) PutD(p, 0x40, 134);
    GrRun(60), GrTurn(1);
    const bool stays = GrAt(GrTwin(20), 134) && !b.g.sum.put_back;
    GrTurn(0);
    Check(stays && GrAt(g_ck_place[20], 134) && a.g.sum.pushed == pushed + 2 && Rd<uint64_t>(g_ck_place[20], 0x28) == 0x500001234ull, "cargo ground: an order piece that he pushes is moved here too, and stays of my order");
    GrTurn(0), GrOnSam(45, 0, 155), GrRun(4), GrTurn(0), GrLay(g_ck_place[45], 155);
    for (int i = 0; i < 500; ++i) {
        GrRun(1), GrTurn(1);
        if (BYTE* const p = GrTwin(45)) PutD(p, 0x50, -4);
    }
    GrTurn(0);
    Check(GrAt(g_ck_place[45], 155) && Rd<double>(g_ck_place[45], 0x50) == 3.25 && b.g.sum.uneven == 1 && a.g.sum.pushed == pushed + 2, "cargo ground: his ground is not as mine: his picture of it lies lower, mine stays, counted once");
    b.sam[0] = 3000, lay(46, 156), GrTurn(1);
    if (BYTE* const p = GrTwin(46)) PutD(p, 0x50, -90);
    GrRun(60);
    const bool still = a.g.sum.pushed == pushed + 2;
    b.sam[0] = 100, GrRun(60), GrTurn(1);
    Check(still && GrTwin(46) && Rd<double>(GrTwin(46), 0x50) == 3.25 && b.g.sum.came_near >= 1, "cargo ground: what fell through while he was far away lies right when he comes near");

    GrTurn(0);
    BYTE* const loose = CkPiece(47, 5047, 0);
    const float turn[9] = {0, 1, 0, -1, 0, 0, 0, 0, 1};
    PutD(loose, 0x40, 147), PutD(loose, 0x48, 20), memcpy(loose + 0x58, turn, 36), CkInt(loose, 0x120, 1), GrSetArea(loose, 110), GrUse(47), GrRun(10);
    a.l.entry[47].put_down = true;
    const auto row_of = [&](int place) -> const Drop* {
        for (const Drop& d : a.g.mine) if (d.state && d.id == Rd<uint64_t>(g_ck_place[place], 0x18)) return &d;
        return nullptr;
    };
    g_gr_cut = false, GrRun(60), GrTurn(0);
    const Drop* const row = row_of(47);
    const bool nobodys = row && row->state == 2 && row->owner == kDropOfNobody && !a.l.entry[47].owner;
    const uint32_t born = row ? row->born : 0;
    const LONG laid = a.g.sum.laid, yes = a.g.sum.yes;
    g_gr_cut = true, GrTurn(1), GrTake(GrTwin(47)), GrRun(3), GrTurn(1), GrLay(GrTwin(47), 148), GrRun(120), g_gr_cut = false;
    int parked = 0;
    for (int i = 0; i < 80; ++i) GrRun(1), GrTurn(0), parked += GrParked(g_ck_place[47]);
    const Drop* const after = row_of(47);
    const bool at_once = a.g.sum.laid == laid + 1 && a.g.sum.yes == yes + 1 && !parked && after && after->born == born;
    if (!nobodys || !at_once || after->owner != kDropOfHearer) printf("      nobody's %d, laid %ld, yes %ld, parked %d, row %u then %u, owner %d\n", nobodys, a.g.sum.laid - laid, a.g.sum.yes - yes, parked, born, after ? after->born : 0, after ? after->owner : -1);
    Check(nobodys && at_once && GrAt(g_ck_place[47], 148) && after->owner == kDropOfHearer && a.l.entry[47].owner == kCargoMine + 1, "cargo hands: up and down again before I had heard of it: it is his all the same, and he is told so");
    CargoHisNameRehearsal(img, 47, 1, 20);

    GrFresh(new_world, 150);
    a.sam[0] = b.sam[0] = 1000, a.at.on = b.at.on = true, a.g.sum.gave_way = 0, GrTurn(0);
    for (int i = 0; i < kDrops; ++i) GrOnSam(100 + i, 0, 1000 + i);
    GrRun(4), GrTurn(0);
    for (int i = 0; i < kDrops; ++i) GrLay(g_ck_place[100 + i], 1000 + i);
    GrRun(200);
    const bool all = a.g.now_mine == kDrops && !a.g.sum.gave_way && b.g.now_here == kDrops;
    lay(170, 1010);
    const bool none_here = a.g.no_room == 1 && !a.g.sum.gave_way;
    a.sam[0] = b.sam[0] = 4000;
    lay(171, 4000), GrTurn(1);
    const bool seen = GrAt(GrTwin(171), 4000) && a.g.sum.gave_way >= 1 && a.g.now_mine == kDrops;
    a.at.his = nullptr, lay(172, 4001);
    const LONG gave = a.g.sum.gave_way;
    GrRun(60), GrTurn(1);
    const bool unknown = !GrTwin(172) && a.g.sum.gave_way == gave;
    a.at.his = b.sam;
    he_takes(100);
    Check(all && none_here && seen && unknown, "cargo ground: 64 are told and lie far behind us: what I put down now is told in the place of the farthest; not while I do not know where he is");
    a.sam[0] = b.sam[0] = 1000, GrRun(300), GrTurn(0), GrTake(g_ck_place[170]), GrRun(200);
    int missing = 0;
    for (int i = 0; i < kDrops; ++i) GrTurn(1), missing += GrTwin(100 + i) == nullptr;
    if (missing) printf("      missing %d, told %d, no room %d, gave way %ld\n", missing, a.g.now_mine, a.g.no_room, a.g.sum.gave_way);
    Check(!missing, "cargo ground: ...and back there everything lies there for both again");

    if (g_gr_wrong || a.g.dead || b.g.dead || a.l.sum.twice || b.l.sum.twice) printf("      wrong %d, dead %ld %ld, twice %ld %ld\n", g_gr_wrong, a.g.dead, b.g.dead, a.l.sum.twice, b.l.sum.twice);
    Check(!g_gr_wrong && !a.g.dead && !b.g.dead && !a.g.sum.stuck && !b.g.sum.stuck, "cargo hands: all of this with calls as the game makes them, and without a fault");
    a.at.on = b.at.on = false, a.sam[0] = b.sam[0] = 100, GrRun(10);
}

static HANDLE g_mn_in = nullptr, g_mn_go = nullptr;
static void MnLongStep(BYTE*, int) { SetEvent(g_mn_in), WaitForSingleObject(g_mn_go, 20000); }
template <class W> static void CargoMendedLostRehearsal(BYTE* img, W new_world) {
    GrPc &a = g_gr[0], &b = g_gr[1];
    const auto begins = [&](int64_t given) {
        g_lo_on = false, GrFresh(new_world, given), g_lo_on = true;
        for (int k = 0; k < 2; ++k) {
            GrTurn(k), g_gr[k].g.lost.on = true, g_gr[k].g.lost.put_away = g_gr[k].g.lost.stepping = g_gr[k].g.lost.menu = 0;
            CkInt(g_lo_sys, 0x68, kLoGens), Put(g_lo_sys, 0x70, U(g_lo_rec));
            for (int i = 0; i < kLoGens; ++i) {
                CkInt(g_lo_rec[i], 0xC, 0x7000 + i), g_lo_rec[i][0x10] = g_lo_rec[i][0x11] = 0;
                g_lo_item[k][i] = i == 0 || i == 4 || i == 5 ? (k ? 5 : 0) : -1, g_lo_x[k][i] = 120 + i * 2 + k * 0.5;
                if (g_lo_item[k][i] >= 0) LoMake(i);
            }
        }
        GrRun(5);
    };
    begins(100);
    g_mn_in = CreateEventA(nullptr, FALSE, FALSE, nullptr), g_mn_go = CreateEventA(nullptr, FALSE, FALSE, nullptr);

    void* const step_was = g_lost_hook.step.call_original;
    g_lost_hook.step.call_original = reinterpret_cast<void*>(&MnLongStep);
    HANDLE t = CreateThread(nullptr, 0, [](void*) -> DWORD { return Call<void>(kLostStep, static_cast<BYTE*>(g_lo_sys), 9), 0; }, nullptr, 0, nullptr);
    WaitForSingleObject(g_mn_in, 20000);
    a.at.on = b.at.on = true, GrRun(120), GrTurn(1);
    if (b.g.lost.stepping <= 0 || b.g.lost.put_away) printf("      waited %ld, put away %ld\n", b.g.lost.stepping, b.g.lost.put_away);
    const bool held = !Rd<void*>(LoAt(0), 0x98) && LoFresh(0) && b.g.lost.stepping > 0 && !b.g.lost.put_away;
    SetEvent(g_mn_go), WaitForSingleObject(t, 20000), CloseHandle(t);
    g_lost_hook.step.call_original = step_was;
    static BYTE menu[0xC7300];
    menu[0xC7250] = 1, SetGlobal(kMenuData, menu), GrRun(60), GrTurn(1);
    const bool menu_waits = !Rd<void*>(LoAt(0), 0x98) && b.g.lost.menu > 0 && !b.g.lost.put_away;
    menu[0xC7250] = 0, GrRun(120), GrTurn(1);
    Check(held && !g_lost_hook.running && b.g.lost.put_away == 3 && GrParked(LoAt(0)), "lost cargo: a step of a generator is under way, with no lock held: nothing is put away until it is over");
    Check(menu_waits && !(Rd<uint32_t>(LoAt(0), 0xE8) & 0x300), "lost cargo: nor while a menu is open, when the game would take it for touched");

    {
        static volatile LONG frees;
        frees = -1, GrTurn(0);
        HANDLE m = CreateThread(nullptr, 0, [](void*) -> DWORD {
            auto *const all = reinterpret_cast<SRWLOCK*>(g_ck_mgr + kCargoLock), *const links = reinterpret_cast<SRWLOCK*>(g_lo_sys + 0x170);
            AcquireSRWLockExclusive(all);
            SetEvent(g_mn_in), Sleep(300);
            const bool free = TryAcquireSRWLockExclusive(links);
            if (free) ReleaseSRWLockExclusive(links);
            frees = free;
            return ReleaseSRWLockExclusive(all), 0;
        }, nullptr, 0, nullptr);
        WaitForSingleObject(g_mn_in, 20000);
        for (Drop& d : a.g.mine) d = {};
        a.g.lost.looked = 0;
        const LONG told = a.g.lost.told;
        FindLost(a.g, a.l, g_ck_mgr, a.at);
        WaitForSingleObject(m, 20000), CloseHandle(m);
        Check(frees == 1 && a.g.lost.told == told + 1, "lost cargo: the manager is waited for with none of the generators' locks held");
        GrRun(200);
    }

    GrTurn(0);
    {
        const uint64_t link = Rd<uint64_t>(g_lo_rec[5], 0);
        uint64_t id = 0;
        const LONG unsure = g_ground.lost.unsure;
        Put(g_lo_rec[5], 0, 0x10);
        const bool faulty = !LostLink(g_lo_rec[5], &id) && !ReadLost(g_lo_rec[5]).sure && MineAt(0x7005, &id) == LostMine::Unknown && g_ground.lost.unsure == unsure + 1;
        Put(g_lo_rec[5], 0, link);
        Check(faulty && ReadLost(g_lo_rec[5]).sure && MineAt(0x7005, &id) == LostMine::Here && !g_ground.dead, "lost cargo: a link that is gone while it is read: not known now, and the rest goes on");
        g_ground.lost.unsure = unsure;
    }

    begins(50), b.title = true, a.at.on = true, GrRun(5);
    GrTurn(0), GrTake(LoAt(4)), GrRun(30);
    b.at.on = true, GrRun(120);
    const bool heard = TakenLost(b.g.lost, 0x7004) && !TakenLost(b.g.lost, 0x7004)->by_me;
    b.title = false, b.at.world = false, GrRun(60), b.at.world = true, GrRun(200), GrTurn(1);
    Check(heard && !LoLies(128) && !LoLies(128.5) && GrParked(LoAt(4)), "lost cargo: joined from the title: what the host had taken before that is not there for the guest");

    b.at.on = false, b.leaves = true, GrRun(60), GrTurn(1);
    const bool out = GrAt(LoAt(4), 128.5) && LoFresh(4);
    b.at.on = true, b.leaves = false, GrRun(200), GrTurn(1);
    Check(out && !LoLies(128) && !LoLies(128.5) && GrParked(LoAt(4)), "lost cargo: he presses Disconnect and stays: what the host has taken is gone again");
    a.at.on = b.at.on = false, GrRun(60), GrTurn(1);
    Check(GrAt(LoAt(4), 128.5) && !b.g.lost.takens, "lost cargo: the line ends: then it is there for him");
    CloseHandle(g_mn_in), CloseHandle(g_mn_go);
    if (g_gr_wrong || a.g.dead || b.g.dead) printf("      wrong %d, dead %ld %ld\n", g_gr_wrong, a.g.dead, b.g.dead);
    Check(!g_gr_wrong && !a.g.dead && !b.g.dead, "lost cargo: all of this without a fault");
    (void)img;
}
