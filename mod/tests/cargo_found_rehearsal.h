#pragma once

static BYTE g_lo_data[3][0x80];
static const BYTE* g_lo_table[3];
static bool g_lo_on = false;
static int g_lo_item[2][kLoGens], g_lo_ran = 0;
static double g_lo_x[2][kLoGens];
static BYTE g_lo_category = 0;
static int LoPiece(int gen) { return 300 + gen; }
static void LoMake(int gen) {
    BYTE* const p = CkPiece(LoPiece(gen), 7000 + gen, g_lo_item[g_gr_now][gen]);
    const float turn[9] = {0, 1, 0, -1, 0, 0, 0, 0, 1}, wear[3] = {70.0f + gen, 40, 3};
    PutD(p, 0x40, g_lo_x[g_gr_now][gen]), PutD(p, 0x48, 20), PutD(p, 0x50, 3), memcpy(p + 0x58, turn, 36), memcpy(p + 0x84, wear, 12), CkInt(p, 0x120, 1), p[0x82] = g_lo_category;
    GrSetArea(p, g_gr_area[g_gr_now]), GrUse(LoPiece(gen));
    Put(g_lo_link[gen], 0x20, Rd<uint64_t>(p, 0x18)), Put(g_lo_rec[gen], 0, U(g_lo_link[gen])), g_lo_rec[gen][0x16] |= 8;
}
static void LoStep(BYTE* sys, int gen) {
    BYTE* const r = g_lo_rec[gen];
    ++g_lo_ran, g_gr_wrong += sys != g_lo_sys;
    if (!(r[0x16] & 8)) {
        const double away = g_lo_x[g_gr_now][gen] - g_gr[g_gr_now].sam[0];
        if (!Rd<void*>(r, 0) && !(r[0x16] & 0x80) && fabs(away) < 300 && fabs(away) > 5 && g_lo_item[g_gr_now][gen] >= 0) LoMake(gen);
        return;
    }
    const BYTE* const p = g_ck_place[LoPiece(gen)];
    if (Rd<uint64_t>(p, 0x18) == Rd<uint64_t>(g_lo_link[gen], 0x20) && Rd<void*>(p, 0x98)) r[0x16] = static_cast<BYTE>(r[0x16] & ~8);
}
static void* LoRecordOf(BYTE* sys, const uint64_t* id) {
    g_gr_wrong += sys != g_lo_sys;
    for (int i = 0; i < kLoGens; ++i)
        if (Rd<void*>(g_lo_rec[i], 0) && Rd<uint64_t>(g_lo_link[i], 0x20) == *id) return g_lo_rec[i];
    return nullptr;
}
static void LoGame(int pc) {
    if (!g_lo_on) return;
    for (int i = 0; i < kLoGens; ++i)
        if (!LostRests(g_gr[pc].g.lost, Rd<uint32_t>(g_lo_rec[i], 0xC))) LoStep(g_lo_sys, i);
}
static BYTE* LoAt(int gen) { return g_ck_place[LoPiece(gen)]; }
static bool LoFresh(int gen) { return g_lo_rec[gen][0x16] & 8; }
static BYTE* LoLies(double x) {
    BYTE* found = nullptr;
    for (int i = 0, n = Rd<int>(g_ck_mgr, 0x60); i < n; ++i)
        if (GrAt(g_ck_live[i], x) && g_ck_live[i][0x83] != 3) {
            if (found) return nullptr;
            found = g_ck_live[i];
        }
    return found;
}
static uint32_t LoHash(const BYTE* p) { return p ? Rd<uint32_t>(Rd<const BYTE*>(p, 0x38), 0x44) : 0; }

template <class W> static void CargoLostRehearsal(BYTE* img, W new_world) {
    Check(g_lost_hook.on && img[kLostStep] == 0xE9 && g_ground.lost.on, "lost cargo: the game's code is as it was read, and the hook is in");
    {
        const void* const was = g_lost_hook.step.call_original;
        memcpy(&g_lost_hook.step.call_original, &(const void* const&)reinterpret_cast<const void*>(&LoStep), 8);
        g_gr_now = 0, Put(g_lo_sys, 0x70, U(g_lo_rec)), g_ground.lost.block[0] = 0x7001, g_ground.lost.blocks = 1, g_lo_ran = 0;
        for (int i = 0; i < 3; ++i) CkInt(g_lo_rec[i], 0xC, 0x7000 + i), g_lo_rec[i][0x16] = 0x80;
        for (int i = 0; i < 3; ++i) Call<void>(kLostStep, static_cast<BYTE*>(g_lo_sys), i);
        const bool two = g_lo_ran == 2;
        g_ground.lost.blocks = 0, Call<void>(kLostStep, static_cast<BYTE*>(g_lo_sys), 1);
        Check(two && g_lo_ran == 3 && g_ground.lost.blocked == 1, "lost cargo: a generator that rests is passed over, every other runs as ever");
        g_ground.lost.blocked = 0, memcpy(&g_lost_hook.step.call_original, &was, 8);
        NearPage page;
        bool off = page.Allocate(img, 0x10000000);
        LostHook kept = g_lost_hook;
        kept.step.Disable();
        for (uint32_t at : {kLostStep + 9, 0x1DF2E42u, 0x1DF2D8Bu, 0x1DF3131u, kLostOf + 11, 0x1DF1B50u, 0x1DF0A08u, 0x1DF09D6u, 0x1DF6479u, 0x1DF6496u, 0x1DF64B5u, 0x1DF64BEu, 0x1DF669Du, 0x1DF64C8u, 0x1DF64D5u, 0x1DF15A7u, 0x1DF7365u, 0x1194213u, 0x1194218u}) {
            DWORD old;
            VirtualProtect(img + at, 1, PAGE_EXECUTE_READWRITE, &old), img[at] ^= 1;
            page.used = 0, PrepareLost(page), off = off && !g_lost_hook.on;
            img[at] ^= 1, VirtualProtect(img + at, 1, old, &old);
        }
        g_lost_hook = kept, g_lost_hook.step.written = false, OpenLost();
        Check(off && g_lost_hook.on && img[kLostStep] == 0xE9, "lost cargo: one byte that differs, and all of it stays off");
    }
    BYTE kept_of[14], kept_globals[2][8];
    memcpy(kept_of, img + kLostOf, 14), memcpy(kept_globals[0], img + kLostSystem, 8), memcpy(kept_globals[1], img + kLostData, 8);
    StandIn(kLostOf, reinterpret_cast<const void*>(&LoRecordOf)), SetGlobal(kLostSystem, g_lo_sys), SetGlobal(kLostData, g_lo_table);
    for (int i = 0; i < 3; ++i) g_lo_table[i] = g_lo_data[i];
    g_lo_data[0][0x64] = 1, g_lo_data[2][0x64] = g_lo_data[2][0x65] = 1;

    GrPc &a = g_gr[0], &b = g_gr[1];
    static const int items[2][kLoGens] = {{0, 0, -1, 0, 5, 0, 0, 0, 0, 0, 0, -1}, {5, -1, 5, 5, 5, 0, 5, 5, 5, 5, 5, -1}};
    g_lo_on = true;
    for (GrPc* p : {&a, &b}) p->at.on = false;
    GrRun(5);
    static BYTE kept_store[2][8];
    for (int k = 0; k < 2; ++k) {
        GrTurn(k), new_world(300 + k), GateEmpties(g_cargo_gate), g_cargo_gate.manager = g_ck_mgr;
        for (GatePark& q : g_cargo_gate.park) q = {};
        g_cargo_gate.parks = 0, g_gr[k].at.decides = k == 0, g_gr[k].at.his = g_gr[1 - k].sam, g_gr[k].sam[0] = 100, g_gr[k].g.lost.on = true;
        memset(g_lo_sys, 0, sizeof(g_lo_sys)), memset(g_lo_rec, 0, sizeof(g_lo_rec)), memset(g_lo_link, 0, sizeof(g_lo_link));
        CkInt(g_lo_sys, 0x68, kLoGens), Put(g_lo_sys, 0x70, U(g_lo_rec));
        for (int i = 0; i < kLoGens; ++i) {
            const uint16_t kind = i == 3 ? 1 : i == 6 ? 2 : 0;
            CkInt(g_lo_rec[i], 0xC, 0x7000 + i), memcpy(g_lo_rec[i] + 0x10, &kind, 2);
            g_lo_item[k][i] = items[k][i], g_lo_x[k][i] = (i == 7 ? 2000 : i == 9 ? 330 : 120 + i * 2) + k * 0.5;
            g_lo_category = k == 1 && i == 8 ? 0x0E : 0;
            if (items[k][i] >= 0 && i != 7 && !(i == 1 && k == 1)) LoMake(i);
        }
        g_lo_category = 0;
    }
    (void)kept_store;
    GrTurn(0);
    BYTE* const old_one = CkPiece(200, 5200, 0), *const stray = CkPiece(201, 5201, 0);
    CkInt(old_one, 0xE8, 0x100), PutD(old_one, 0x40, 90), PutD(old_one, 0x48, 20), PutD(stray, 0x40, 91), PutD(stray, 0x48, 20);
    const float turn[9] = {0, 1, 0, -1, 0, 0, 0, 0, 1};
    for (BYTE* p : {old_one, stray}) memcpy(p + 0x58, turn, 36), CkInt(p, 0x120, 1), GrSetArea(p, 110);
    GrUse(200), GrUse(201);
    GrTurn(1);
    BYTE before[0x160], record[0x28];
    memcpy(before, LoAt(0), 0x160), memcpy(record, g_lo_rec[0], 0x28);
    GrRun(5);
    Check(!a.g.lost.told && !b.g.lost.told, "lost cargo: with nobody on the line nothing is told and nothing is put away");

    a.at.on = b.at.on = true, GrRun(60), g_lo_item[1][1] = 5, GrRun(240);
    GrTurn(1);
    Check(GrParked(LoAt(0)) && GrAt(LoLies(120), 120) && LoHash(LoLies(120)) == 0x1000 && !LoLies(120.5), "lost cargo: where both have one the guest sees the host's, and his own is put away");
    Check(!memcmp(g_lo_rec[0], record, 0x28) && LoFresh(0), "lost cargo: the record of its generator is as it was, though the game goes on looking after its generators");
    Check(LoLies(122) && LoHash(LoLies(122)) == 0x1000 && !Rd<void*>(g_lo_rec[1], 0) && b.g.lost.blocked > 0, "lost cargo: what only the host has yet is there for the guest, and his game makes none there");
    Check(LoLies(90) && !LoLies(91), "lost cargo: my own things from before are told too; what has no name and no owner is not");
    Check(GrAt(LoAt(3), 126.5) && !LoLies(126) && GrAt(LoAt(6), 132.5) && !LoLies(132) && b.g.lost.kinds == 2, "lost cargo: with a destination, or of a kind the game itself leaves alone: each keeps his own, counted");
    Check(GrAt(LoAt(8), 136.5) && !LoLies(136) && b.g.lost.category >= 1, "lost cargo: one the Warehouse would change is not put away, and the host's is not shown on top of it");
    uint8_t copy[0x160];
    const bool lying = GateAsLying(LoAt(0), copy);
    Check(lying && !memcmp(copy, before, 0x118) && !CargoParked() && CargoMayBeSaved(), "lost cargo: a save written now says that it lies where it lay, whole; Disconnect does not wait for it");
    GrTurn(0);
    Check(GrAt(LoAt(0), 120) && LoFresh(0) && !LoLies(120.5) && LoLies(124.5) && LoHash(LoLies(124.5)) == 0x1005, "lost cargo: the host keeps his own, and sees what only the guest has");
    Check(!Rd<void*>(g_lo_rec[7], 0) && a.g.lost.now == 7, "lost cargo: nothing is told of what is far away");

    GrTurn(1), GrTake(LoLies(120)), GrRun(10), GrTurn(0);
    const bool parked = GrParked(LoAt(0));
    GrTurn(1);
    BYTE* const twin = g_ck_place[GatePlace(b.g.his.row[0].id)];
    (void)twin;
    for (int i = 0, n = Rd<int>(g_ck_mgr, 0x60); i < n; ++i)
        if (GrInHand(g_ck_live[i])) { GrLay(g_ck_live[i], 140.25); break; }
    GrRun(60), GrTurn(0);
    Check(parked && GrAt(LoAt(0), 140.25) && !LoFresh(0), "lost cargo: the guest takes the host's one and lays it down elsewhere: the host's own piece lies there");
    GrTurn(1);
    Check(LoLies(140.25) && GrParked(LoAt(0)) && LoFresh(0) && !LoLies(120) && !LoLies(120.5), "lost cargo: ...and the guest's own stays away, nothing grows at the old place");

    GrTurn(0), GrTake(LoAt(4)), GrRun(60), GrTurn(1);
    const bool away = !LoLies(128) && !LoLies(128.5) && GrParked(LoAt(4)) && TakenLost(b.g.lost, 0x7004) && !TakenLost(b.g.lost, 0x7004)->by_me;
    GrTake(LoAt(2)), GrRun(60), GrTurn(0);
    Check(away && !LoLies(124.5) && TakenLost(a.g.lost, 0x7002), "lost cargo: what one of us takes is gone for the other, also the other's own piece");
    g_lo_item[0][2] = 0, GrRun(60), GrTurn(0);
    const bool none = !Rd<void*>(g_lo_rec[2], 0);
    Check(none, "lost cargo: and the other's game makes no new one there while we are together");

    GrTurn(0);
    const float worn = 61;
    memcpy(LoAt(5) + 0x84, &worn, 4), GrRun(60), GrTurn(1);
    Check(LoLies(130) && Rd<float>(LoLies(130), 0x84) == 61, "lost cargo: how worn it is, its own PC says");
    GrTake(LoLies(130)), GrRun(10), GrTurn(1);
    const float worse = 33;
    for (int i = 0, n = Rd<int>(g_ck_mgr, 0x60); i < n; ++i)
        if (GrInHand(g_ck_live[i]) && g_ck_live[i] != LoAt(2)) memcpy(g_ck_live[i] + 0x84, &worse, 4);
    GrRun(30);

    GrTurn(1);
    for (int at : {0x178, 0x170}) {
        const LONG busy = b.g.lost.busy;
        uint64_t id = 0;
        AcquireSRWLockExclusive(reinterpret_cast<SRWLOCK*>(g_lo_sys + at));
        const bool unknown = MineAt(0x7000, &id) == LostMine::Unknown;
        b.g.lost.looked = 0, FindLost(b.g, b.l, g_ck_mgr, b.at);
        ReleaseSRWLockExclusive(reinterpret_cast<SRWLOCK*>(g_lo_sys + at));
        Check(unknown && b.g.lost.busy == busy + 1 && MineAt(0x7000, &id) == LostMine::Here, at == 0x178 ? "lost cargo: while the game has one of its locks nothing is asked and nothing waits" : "lost cargo: nor while it changes its links");
    }

    b.sam[0] = 5000, a.at.on = b.at.on = false, GrRun(60), GrTurn(0);
    Check(GrAt(LoAt(5), 130) && Rd<float>(LoAt(5), 0x84) == 33, "cargo hands: he goes with it in his hands: it lies in my world again, as worn as he left it");
    GrTurn(1);
    const bool far_off = GrParked(LoAt(0)) && GrParked(LoAt(4)) && !CargoParked() && CargoMayBeSaved() && GateAsLying(LoAt(4), copy);
    b.sam[0] = 100, GrRun(30), GrTurn(1);
    Check(far_off && !memcmp(LoAt(0) + 0x40, before + 0x40, 60) && !Rd<void*>(LoAt(0), 0x98) && GrAt(LoAt(4), 128.5) && LoFresh(0) && LoFresh(4) && !b.g.lost.now_aside, "lost cargo: alone again: mine lie at their places as soon as I am near, untouched as ever, not before");
    Check(Rd<void*>(g_lo_rec[1], 0) && !b.g.lost.blocks, "lost cargo: and my game makes what it had held back");
    GrTurn(0);
    Check(Rd<void*>(g_lo_rec[2], 0) && !CargoStandIns(), "lost cargo: the same for the host, and nothing of the guest's is left with him");

    a.at.on = b.at.on = true, GrRun(300), GrTurn(1);
    Check(GrParked(LoAt(4)) && !LoLies(128) && !LoLies(128.5), "lost cargo: together again: what I had taken is gone for him again");
    Check(LoLies(140.25) && !b.g.sum.stuck && !a.g.sum.stuck, "lost cargo: and what he had laid down lies there for both");
    int natural = 0;
    for (const Drop& d : b.g.mine) natural += d.state && !d.lost;
    Check(!natural && !b.g.lost.marked, "lost cargo: what had only made way does not count as put down by me");

    const LONG asides = b.g.lost.now_aside;
    a.sam[0] = b.sam[0] = 900, GrRun(60);
    Check(asides > 0 && !a.g.lost.now && !b.g.lost.now, "lost cargo: far from both of us it is told no more");
    a.sam[0] = b.sam[0] = 100, GrRun(200);
    const int lost_before = a.g.lost.now;
    GrTurn(0);
    for (int i = 0; i < 64; ++i) GrOnSam(210 + i, 0, 1000 + i);
    GrRun(4), GrTurn(0);
    for (int i = 0; i < 64; ++i) GrLay(g_ck_place[210 + i], 1000 + i);
    GrRun(200);
    Check(lost_before > 3 && !a.g.lost.now && a.g.now_mine == kDrops, "lost cargo: what one of us puts down goes before what lies there by itself");
    GrTurn(0);
    for (int i = 0; i < 64; ++i) GrTake(g_ck_place[210 + i]);
    GrRun(200);

    {
        Lost& x = b.g.lost;
        GrTurn(1);
        for (int i = 0; i < 300; ++i) LostIsTaken(x, 0x9000 + i, false);
        Check(x.takens == kLostNames && x.no_name > 40, "lost cargo: too many numbers: counted");
        GrRun(5), GrTurn(1);
        Check(x.blocks <= static_cast<int>(ARRAYSIZE(x.block)) && !b.g.dead, "lost cargo: and the list for the game's step holds them all");
        x.takens = 0;
        for (int i = 0; i < 80; ++i) PutAsideSoon(x, 0xA000 + i, 1, b.at);
        int used = 0;
        for (const Aside& q : x.aside) used += q.stage != 0;
        Check(used == kAsides, "lost cargo: no more is put away than there is room for");
        GrRun(5);
    }
    if (a.g.dead || b.g.dead || g_gr_wrong) printf("      dead %ld %ld, wrong %d\n", a.g.dead, b.g.dead, g_gr_wrong);
    Check(!a.g.dead && !b.g.dead && !g_gr_wrong && !a.l.sum.twice && !b.l.sum.twice, "lost cargo: no fault, no piece in two places, and every call to the game had what the game's own calls have");

    GrTurn(1);
    AnotherWorld(b.g);
    int notes = 0;
    for (const GatePark& q : g_cargo_gate.park) notes += q.id != 0;
    Check(!notes && !g_cargo_gate.parks && !b.g.lost.takens && !b.g.lost.blocks, "lost cargo: another world: nothing is remembered of the old one");
    const Ground kept = g_ground;
    g_ground = a.g, g_nm_lines = 0, LogLost(), g_log_now = GrLength, g_gr_longest = 0, LogLost(), g_log_now = NmHear;
    Check(NmSaid("lost cargo") == 1 && g_gr_longest > 200 && g_gr_longest < 850, "lost cargo: one line of the log says it all, and it fits");
    g_ground = kept;
    CargoMendedLostRehearsal(img, new_world);
    g_lo_on = false, PutBack(img + kLostOf, kept_of, 14), SetGlobal(kLostSystem, Rd<void*>(kept_globals[0], 0)), SetGlobal(kLostData, Rd<void*>(kept_globals[1], 0));
}

struct FoWorld {
    BYTE m[0xCA0 + kFoundEntries * kFoundEach];
    Finds f;
    Lost lost;
    double sam;
    int shown, wrong;
};
static FoWorld* g_fo[2];
static FoWorld* g_fo_now = nullptr;
static BYTE* FoEntry(FoWorld& w, int i) { return w.m + 0xCA0 + i * kFoundEach; }
static uint32_t FoId(int i) { return 0xC0000000u + i * 7919u; }
static void FoMake(FoWorld& w, int i, BYTE kind, double x) {
    BYTE* const e = FoEntry(w, i);
    const uint32_t id = FoId(i);
    memset(e, 0, kFoundEach), e[2] = kind, e[3] = 1, PutD(e, 0x18, x), memcpy(e + 0x58, &id, 4);
}
static void FoAway(int, uint32_t id) {
    for (int i = 0; i < kFoundEntries; ++i) {
        BYTE* const e = FoEntry(*g_fo_now, i);
        if (e[3] && Rd<uint32_t>(e, 0x58) == id) return g_fo_now->wrong += (Rd<uint32_t>(e, 4) & 0x20) != 0, void(memset(e, 0, kFoundEach));
    }
    ++g_fo_now->wrong;
}
static void FoGame(BYTE* img, FoWorld& w, LONG64 now) {
    for (int i = 0; i < kFoundEntries; ++i) {
        BYTE* const e = FoEntry(w, i);
        if (e[3] != 1) continue;
        const double d = Rd<double>(e, 0x18) - w.sam;
        const float d2 = static_cast<float>(d * d);
        if (Rd<uint32_t>(e, 4) & 6) {
            if (d2 > 200 * 200) CkInt(e, 4, Rd<int>(e, 4) & ~6);
            continue;
        }
        const int known = DrawKnown(w.f, e, 0, d2, now);
        const int r = known >= 0 ? known : reinterpret_cast<uint8_t (*)(BYTE*, BYTE*, uint8_t, float)>(g_found_hooks.draw.call_original)(w.m, e, 0, d2);
        if (known == -1) DrawSeen(w.f, e);
        if (!r && d2 < 100 * 100) CkInt(e, 4, Rd<int>(e, 4) | 6);
    }
    (void)img;
}
static bool FoShown(FoWorld& w, int i) { return FoEntry(w, i)[3] == 1 && (Rd<uint32_t>(FoEntry(w, i), 4) & 6); }

static void CargoFoundRehearsal(BYTE* img) {
    g_img = img;
    Check(g_found_hooks.on && img[kFoundTake] == 0xE9 && img[kFoundDraw] == 0xE9, "crystals: the game's code is as it was read, and both hooks are in");
    BYTE kept_away[14], kept_mgr[8], kept_reach[0x48];
    memcpy(kept_away, img + kFoundAway, 14), memcpy(kept_mgr, img + kFoundManager, 8), memcpy(kept_reach, img + kFoundReach, sizeof(kept_reach));
    DWORD rw;
    VirtualProtect(img + kFoundReach, sizeof(kept_reach), PAGE_READWRITE, &rw), VirtualProtect(img + 0x63C4DC0, 4, PAGE_READWRITE, &rw);
    for (int i = 0; i < 3; ++i) PutF(img, kFoundReach + i * 0x18, 100.0f * 100), PutF(img, kFoundReach + i * 0x18 + 4, 150.0f * 150);
    for (int k = 0; k < 2; ++k) {
        g_fo[k] = static_cast<FoWorld*>(VirtualAlloc(nullptr, sizeof(FoWorld), MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
        g_fo[k]->f.lock = g_fo[k]->f.door = g_fo[k]->lost.lock = SRWLOCK_INIT;
        for (int i = 0; i < 3; ++i) PutF(g_fo[k]->m, 0x20 + i * 0x1C, 0.5f), g_fo[k]->m[0x20 + i * 0x1C + 0x18] = 1;
    }
    FoWorld &a = *g_fo[0], &b = *g_fo[1];
    SetGlobal(kFoundManager, nullptr);

    {
        Finds& f = g_finds;
        const Finds was = f;
        f.waits = 0;
        FoMake(a, 0, 1, 0);
        BYTE* const e = FoEntry(a, 0);
        const auto ask = [&](uint8_t sure, float d2) { return Call<uint8_t>(kFoundDraw, static_cast<BYTE*>(a.m), e, sure, d2); };
        const bool near_first = ask(0, 50 * 50) == 1 && !e[0x98], sure = ask(1, 50 * 50) == 0 && !f.waits;
        const bool far_off = ask(0, 200 * 200) == 1 && e[0x98] == 2, mid = ask(0, 120 * 120) == 1 && e[0x98] == 2 && !f.waits;
        const uint8_t r = ask(0, 90 * 90);
        Check(near_first && sure && far_off && mid && (e[0x98] & 4) && r == (e[0x98] & 8 ? 0 : 1) && f.waits == 1 && f.wait[0].id == FoId(0) && f.wait[0].what == (r ? kFoundLost : kFoundWon),
              "crystals: the game draws as ever, with all four arguments, and what it drew is noted");
        FoMake(a, 1, 7, 0), Call<void>(kFoundTake, FoEntry(a, 1));
        FoMake(a, 2, 0x16, 0), Call<void>(kFoundTake, FoEntry(a, 2)), FoMake(a, 2, 0x18, 0), Call<void>(kFoundTake, FoEntry(a, 2)), FoMake(a, 2, 0x3A, 0), Call<void>(kFoundTake, FoEntry(a, 2));
        FoMake(a, 2, 7, 0), FoEntry(a, 2)[3] = 2, Call<void>(kFoundTake, FoEntry(a, 2));
        Check(f.waits == 2 && f.wait[1].id == FoId(1) && f.wait[1].what == kFoundTaken, "crystals: a taken plant is noted; dropped crystals, the collector's items and a BT's core are not, nor one that is already being taken");
        FoMake(a, 3, 1, 0);
        BYTE* const known = FoEntry(a, 3);
        const auto ask3 = [&](uint8_t sure_too, float d2) { return Call<uint8_t>(kFoundDraw, static_cast<BYTE*>(a.m), known, sure_too, d2); };
        InterlockedExchange(&f.together, 1), Keep(f, FoId(3), 1, kFoundLost, false, Clock());
        known[0x98] = 2;
        const bool sure_wins = ask3(1, 50 * 50) == 0 && known[0x98] == 2;
        CkInt(known, 4, 0x20);
        const bool marked = ask3(0, 50 * 50) == 0 && known[0x98] == 2;
        CkInt(known, 4, 0), known[0x98] = 0;
        const bool not_near = ask3(0, 50 * 50) == 1 && !known[0x98] && ask3(0, 200 * 200) == 1 && ask3(0, 120 * 120) == 1 && known[0x98] == 2;
        const bool lost = ask3(0, 90 * 90) == 1 && known[0x98] == 4;
        Keep(f, FoId(3), 1, kFoundWon, false, Clock());
        Check(sure_wins && marked && not_near && lost && ask3(0, 90 * 90) == 0 && (known[0x98] & 12) == 12 && f.waits == 2, "crystals: his draw counts where and when the game itself would draw, not for marked ones, nor where it does not ask the dice");
        InterlockedExchange(&f.together, was.together), memset(static_cast<void*>(f.keep), 0, sizeof(f.keep)), f.keeps = 0;
        f.waits = was.waits, f.drawn = was.drawn;
        FoundHooks kept = g_found_hooks;
        kept.take.Disable(), kept.draw.Disable();
        NearPage page;
        bool off = page.Allocate(img, 0x10000000);
        for (uint32_t at : {kFoundTake + 11, 0x1D08B6Fu, 0x1D08C7Cu, kFoundAway + 13, 0x1D11247u, kFoundDraw + 7, 0x1D2095Au, 0x1D209FCu, 0x1D20A2Du, 0x1D20AEDu, 0x1D20B0Cu, 0x1D19EE2u, 0x1D16F6Cu, 0x1D16F96u, 0x1D16FABu}) {
            DWORD old;
            VirtualProtect(img + at, 1, PAGE_EXECUTE_READWRITE, &old), img[at] ^= 1;
            page.used = 0, PrepareFound(page), off = off && !g_found_hooks.on;
            img[at] ^= 1, VirtualProtect(img + at, 1, old, &old);
        }
        g_found_hooks = kept, g_found_hooks.take.written = g_found_hooks.draw.written = false, OpenFound();
        Check(off && g_found_hooks.on && img[kFoundTake] == 0xE9 && img[kFoundDraw] == 0xE9, "crystals: one byte that differs, and only this part stays off");
    }
    StandIn(kFoundAway, reinterpret_cast<const void*>(&FoAway));

    static Tables out[2], in_[2];
    static Courier way[2], back[2];
    static BYTE empty[8];
    bool wired = true, sound = true, open = false;
    for (int i = 0; i < 2; ++i) {
        for (int k = 0; k < 19; ++k)
            for (Table* t : {&out[i].table[k], &in_[i].table[k]}) t->first = empty, t->stride = 8, t->slots = 1, t->live = [](const Table&, const BYTE*, int, uint64_t* key) { return *key = 0, false; };
        out[i].tables = in_[i].tables = 19;
        SetFoundTableAt(&out[i], g_fo[i]->f.mine, &g_fo[i]->f), SetFoundTableAt(&in_[i], g_fo[1 - i]->f.his, &g_fo[1 - i]->f);
        wired = OpenTables(&out[i]) && OpenTables(&in_[i]) && out[i].tables == 35 && in_[i].tables == 35 && OpenCourier(&way[i]) && OpenCourier(&back[i]) && wired;
    }
    LONG64 now = 20000 * g_echo.freq;
    int losing = 3;
    bool loads = false, title = false, leaves = false;
    const auto run = [&](int steps) {
        for (; steps > 0; --steps) {
            now += g_echo.freq / 60;
            for (int i = 0; i < 2; ++i) {
                FoWorld& w = *g_fo[i];
                g_fo_now = &w, SetGlobal(kFoundManager, w.m);
                if (i && (loads || title)) SetGlobal(kFoundManager, reinterpret_cast<void*>(0x10));
                else FoGame(img, w, now);
                FoundStep(w.f, w.lost, {open && !(i && leaves), i == 0, i && title, now, !(i && (loads || title)), open});
            }
            for (int i = 0; i < 2 && open; ++i) {
                SendTables(&out[i], &way[i]);
                static BYTE packet[4096];
                const int n = PutParcels(&way[i], now, g_echo.freq / 10, packet, sizeof(packet));
                if (PkAny() % losing) sound = GetParcels(&back[i], packet, n, false, true) >= 0 && sound;
                while (const Parcel* q = NextParcel(&back[i])) sound = TakeParcel(&in_[i], q->data, q->bytes, 0) && sound, Opened(&back[i]);
                const int c = PutParcels(&back[i], now, g_echo.freq / 10, packet, sizeof(packet));
                GetParcels(&way[i], packet, c, true, false);
            }
        }
    };
    const auto meet = [&](bool on) {
        open = on;
        for (int i = 0; i < 2; ++i) ForgetTables(&out[i], false), ForgetTables(&in_[i], true), ForgetCourier(&way[i]), ForgetCourier(&back[i]);
    };
    const auto differ = [&](int first, int last) { int n = 0; for (int i = first; i < last; ++i) n += FoShown(a, i) != FoShown(b, i); return n; };
    const auto shown = [&](FoWorld& w, int first, int last) { int n = 0; for (int i = first; i < last; ++i) n += FoShown(w, i); return n; };
    memset(a.m + 0xCA0, 0, kFoundEntries * kFoundEach), a.f.waits = 0;
    for (FoWorld* w : {&a, &b}) {
        for (int i = 0; i < 400; ++i) FoMake(*w, i, static_cast<BYTE>(i % 3), 1000 + i % 20);
        for (int i = 400; i < 440; ++i) FoMake(*w, i, static_cast<BYTE>(3 + i % 0x12), 3000);
        w->sam = 0;
    }
    run(30), a.sam = b.sam = 1000, run(30);
    const int apart = differ(0, 400), a_has = shown(a, 0, 400);
    Check(wired && apart > 120 && a_has > 120 && a_has < 280, "crystals: alone each game draws for itself, and they differ");
    a.sam = b.sam = 0;
    for (FoWorld* w : {&a, &b})
        for (int i = 0; i < 400; ++i) FoMake(*w, i, static_cast<BYTE>(i % 3), 1000 + i % 20);
    memset(static_cast<void*>(a.f.keep), 0, sizeof(a.f.keep)), memset(static_cast<void*>(b.f.keep), 0, sizeof(b.f.keep)), a.f.keeps = b.f.keeps = 0;

    meet(true), run(30), a.sam = 1000, run(60);
    const int first_ones = shown(a, 0, 400);
    b.sam = 1000, run(60);
    printf("      %d differ, %d, %d and %d shown, same %ld, late %ld, waits lost %ld\n", differ(0, 400), first_ones, shown(a, 0, 400), shown(b, 0, 400), b.f.same, b.f.late, a.f.lost_waits);
    Check(sound && first_ones > 120 && first_ones < 280 && !differ(0, 400) && shown(a, 0, 400) == first_ones && b.f.same == 400, "crystals: the host is there first: the guest's game draws the same 400, on a line that loses every third packet");
    a.sam = b.sam = 0, run(20);
    for (FoWorld* w : {&a, &b})
        for (int i = 500; i < 700; ++i) FoMake(*w, i, static_cast<BYTE>(i % 3), 1000);
    run(20), b.sam = 1000, run(60), a.sam = 1000, run(60);
    printf("      %d differ, drawn %ld, shown %d\n", differ(0, 700), b.f.drawn, shown(b, 500, 700));
    Check(!differ(0, 700) && b.f.drawn == 200 + 400 && shown(b, 500, 700) > 60, "crystals: the guest is there first: the host has what the guest drew");
    a.sam = b.sam = 0, run(20);
    for (FoWorld* w : {&a, &b})
        for (int i = 700; i < 900; ++i) FoMake(*w, i, static_cast<BYTE>(i % 3), 1000);
    run(20), a.sam = b.sam = 1000, run(1);
    const int split = differ(700, 900), hosts = shown(a, 700, 900);
    run(90);
    printf("      %d differ, split %d, ties %ld, away %ld %ld, shown %d %d\n", differ(700, 900), split, a.f.ties, a.f.away, b.f.away, shown(a, 700, 900), hosts);
    Check(split > 50 && !differ(700, 900) && shown(a, 700, 900) == hosts && a.f.ties > 50 && a.f.away == 0 && b.f.away > 10, "crystals: both draw in the same moment: a moment later the guest has the host's");

    const auto take = [&](FoWorld& w, int i) { TakeSeen(w.f, FoEntry(w, i)), memset(FoEntry(w, i), 0, kFoundEach); };
    int wild = 0, wild2 = 0;
    while (!FoShown(a, wild)) ++wild;
    wild2 = wild + 1;
    while (!FoShown(a, wild2)) ++wild2;
    a.sam = b.sam = 1000;
    take(a, 400), take(a, wild), take(b, 401), take(b, wild2);
    CkInt(FoEntry(b, 402), 4, 0x20), take(a, 402);
    run(60);
    Check(!FoEntry(b, 400)[3] && !FoEntry(b, wild)[3] && !FoEntry(a, 401)[3] && !FoEntry(a, wild2)[3] && FoEntry(b, 403)[3] == 1, "crystals: what one takes is gone for the other, both ways, and nothing else");
    Check(FoEntry(b, 402)[3] == 1 && b.f.marked > 0 && !a.wrong && !b.wrong, "crystals: one that is marked on his map stays, and is counted");
    FoMake(b, 400, FoEntry(a, 403)[2], 3000), FoMake(b, wild, static_cast<BYTE>(wild % 3), 1000 + wild % 20), b.sam = 0, run(5), b.sam = 1000, run(60);
    Check(!FoEntry(b, 400)[3] && !FoShown(b, wild) && !FoEntry(b, wild)[3], "crystals: his game loads the place anew: gone again");
    loads = true, run(20), take(a, 404), run(60), loads = false, FoMake(b, 400, 5, 3000), run(60);
    Check(!FoEntry(b, 400)[3] && !FoEntry(b, 404)[3] && FoEntry(b, 405)[3] == 1, "crystals: a loading screen: what was taken before and meanwhile is gone afterwards");
    FoMake(a, wild, static_cast<BYTE>(wild % 3), 1000 + wild % 20), a.sam = 0, run(5);
    now += (kFoundLasts + 1) * g_echo.freq;
    for (int tries = 0; tries < 40 && !FoShown(a, wild); ++tries) FoMake(a, wild, static_cast<BYTE>(wild % 3), 1000 + wild % 20), a.sam = 0, run(3), now += (kFoundLasts + 1) * g_echo.freq, a.sam = 1000, run(3);
    b.sam = 0, FoMake(b, wild, static_cast<BYTE>(wild % 3), 1000 + wild % 20), run(20), b.sam = 1000, run(60);
    Check(FoShown(a, wild) && FoShown(b, wild), "crystals: it has grown again where it was taken: then it is there for both");

    LostIsTaken(a.lost, 0x7777, true), run(30);
    Check(TakenLost(b.lost, 0x7777) && !TakenLost(b.lost, 0x7777)->by_me && !a.lost.tells, "crystals: list 34 also says which lost cargo was taken");

    open = false, run(5);
    FoMake(b, 400, 5, 3000), run(40);
    const bool back_again = FoEntry(b, 400)[3] == 1 && !Holds(b.f, FoId(400), now);
    meet(true), run(60);
    Check(back_again && !FoEntry(b, 400)[3], "crystals: alone again what he had taken is there for me; together again it is gone");
    leaves = true, run(5), take(a, 407), FoMake(b, 400, 5, 3000), run(40);
    const bool rests = FoEntry(b, 400)[3] == 1 && b.f.together == 0;
    leaves = false, run(60);
    Check(rests && !FoEntry(b, 400)[3] && !FoEntry(b, 407)[3] && FoEntry(b, 408)[3] == 1, "crystals: he presses Disconnect and stays: what was taken before and meanwhile is gone for him");
    open = false, run(5), a.sam = b.sam = 0, title = true, run(3), memset(b.m + 0xCA0, 0, kFoundEntries * kFoundEach);
    for (int i = 1000; i < 1200; ++i) FoMake(a, i, static_cast<BYTE>(i % 3), 1000);
    FoMake(a, 1200, 6, 1000), FoMake(a, 1201, 6, 1000), run(20), a.sam = 1000, run(20), take(a, 1200);
    meet(true), run(200);
    const int knows = b.f.keeps;
    for (int i = 1000; i < 1200; ++i) FoMake(b, i, static_cast<BYTE>(i % 3), 1000);
    FoMake(b, 1200, 6, 1000), FoMake(b, 1201, 6, 1000), title = false, run(20), b.sam = 1000, run(60);
    printf("      from the title: knew %d, %d differ, shown %d\n", knows, differ(1000, 1200), shown(b, 1000, 1200));
    Check(knows > 200 && !differ(1000, 1200) && shown(b, 1000, 1200) > 60 && !FoEntry(b, 1200)[3] && FoEntry(b, 1201)[3] == 1, "crystals: joined from the title: what the host took and drew before that is the same for the guest");
    take(b, 1201), run(5), title = true, run(5);
    Check(!b.f.has_mine && !Holds(b.f, FoId(1201), now) && KeepSpot(b.f, FoId(1200))->what == kFoundTaken, "crystals: on the title my own world is forgotten, his is not");
    title = false, run(5);
    const LONG64 t0 = Now();
    for (int i = 0; i < 20000; ++i) Keep(a.f, 0x10000u + i * 3u, 1, kFoundWon, true, now);
    const double us = static_cast<double>(Now() - t0) * 1e6 / static_cast<double>(g_echo.freq) / 20000;
    Check(a.f.keeps <= kFoundKeeps * 3 / 4 && a.f.full > 0 && Holds(a.f, 0x10000u + 19999 * 3u, now) == kFoundWon && !Holds(a.f, 5, now) && KeepSpot(a.f, FoId(400))->what == kFoundTaken && us < 50, "crystals: 20,000 draws: the oldest go, what was taken stays, and it costs nothing");
    {
        const LONG64 t1 = Now();
        g_fo_now = &b, SetGlobal(kFoundManager, b.m);
        for (int i = 0; i < 1000; ++i) FoundStep(b.f, b.lost, {true, false, false, now, true, true});
        const double each = static_cast<double>(Now() - t1) * 1e6 / static_cast<double>(g_echo.freq) / 1000;
        printf("      (a step of crystals and plants: %.1f us)\n", each);
        Check(each < 100, "crystals: a step costs less than 0.1 ms");
    }
    const Found good = {2, 5, 4, kFoundTaken, 0, 0};
    const auto bad = [&](auto change) { Found e = good; change(e); return !GoodFound(e); };
    Check(GoodFound(good) && bad([](Found& e) { e.id = 0; }) && bad([](Found& e) { e.id = ~0u; }) && bad([](Found& e) { e.kind = 0x18; }) && bad([](Found& e) { e.kind = 0x3D; }) && bad([](Found& e) { e.what = 9; }) && bad([](Found& e) { e.what = 0; }) &&
              bad([](Found& e) { e.what = kFoundWon; }) && bad([](Found& e) { e.to = 1; }) && bad([](Found& e) { e.what = kFoundPiece; }),
          "crystals: what makes no sense is not taken");
    FoundStep(b.f, b.lost, {false, false, true, now, false});
    Check(!b.f.keeps && !Holds(b.f, FoId(401), now) && !b.f.waits, "crystals: on the title everything is forgotten");
    const Finds kept_finds = g_finds;
    void (*const log_was)(const char*, ...) = g_log_now;
    g_finds.taken_here = 9, g_log_now = NmHear, g_nm_lines = 0, LogFound(), g_log_now = GrLength, g_gr_longest = 0, LogFound(), g_log_now = log_was;
    Check(NmSaid("crystals and plants") == 1 && NmSaid("lost cargo") == 1 && NmSaid("cargo in flight") == 1 && g_gr_longest < 850, "crystals: three lines of the log for all that is found, and they fit");
    g_finds.taken_here = kept_finds.taken_here;
    PutBack(img + kFoundAway, kept_away, 14), SetGlobal(kFoundManager, Rd<void*>(kept_mgr, 0)), memcpy(img + kFoundReach, kept_reach, sizeof(kept_reach));
    for (FoWorld*& w : g_fo) VirtualFree(w, 0, MEM_RELEASE), w = nullptr;
}
