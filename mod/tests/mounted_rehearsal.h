#pragma once

static Thing* MtThing(uint32_t vtable, int res, uint64_t flags, double x, double z) {
    if (g_tn == static_cast<int>(ARRAYSIZE(g_t))) Check(false, "mounted: the pretend game has no room for one more thing"), --g_tn;
    Thing* t = &g_t[g_tn++];
    memset(static_cast<void*>(t), 0, sizeof(*t));
    Put(t->e, 0, U(g_img + vtable)), Put(t->e, 0x98, flags & 1 ? flags | 0x8000000 : flags);
    TModel(t, g_r[res]), TArt(t, g_r[res + 1]);
    for (int j = 0; j < 8; ++j) t->joint[j * 12 + 3] = 1;
    TPlace(t->e, x, 5, z, 0);
    return t;
}
static void MtParent(BYTE* child, BYTE* parent) {
    if (BYTE* const old = Rd<BYTE*>(child, 0x80)) {
        if (Rd<BYTE*>(old, 0x88) == child) Put(old, 0x88, Rd<uint64_t>(child, 0x90));
        for (BYTE* c = Rd<BYTE*>(old, 0x88); c; c = Rd<BYTE*>(c, 0x90))
            if (Rd<BYTE*>(c, 0x90) == child) Put(c, 0x90, Rd<uint64_t>(child, 0x90));
    }
    Put(child, 0x80, U(parent)), Put(child, 0x90, parent ? Rd<uint64_t>(parent, 0x88) : 0);
    if (parent) Put(parent, 0x88, U(child));
}
static int g_mt_let_go = 0;
static uint64_t MtLetGo(BYTE* e, uint64_t, uint64_t, uint64_t) {
    const int falling = 3;
    if (e) memcpy(e + 0x3A0, &falling, 4);
    return ++g_mt_let_go, 0;
}
static BYTE* g_mt_made = nullptr;
static int g_mt_broke = 0;
static uint64_t MtBreaks(BYTE*, uint64_t, uint64_t, uint64_t) {
    ++g_mt_broke;
    if (g_mt_made) reinterpret_cast<void (*)(BYTE*)>(g_img + kLetGoBreak - 9)(g_mt_made);
    return 0;
}
static BYTE g_mt_site[3][14];
static uint32_t g_mt_site_at[3];
static int g_mt_sites = 0;
static void MtCallSite(uint32_t back) {
    const BYTE in[] = {0x48, 0x83, 0xEC, 0x28}, out[] = {0x48, 0x83, 0xC4, 0x28, 0xC3};
    DWORD old;
    VirtualProtect(g_img + back - 9, 16, PAGE_EXECUTE_READWRITE, &old);
    if (g_mt_sites < 3) g_mt_site_at[g_mt_sites] = back, memcpy(g_mt_site[g_mt_sites++], g_img + back - 9, 14);
    memcpy(g_img + back - 9, in, 4), memcpy(g_img + back, out, 5);
}

static void MountedRehearsal() {
    Mounted& mt = g_mounted;
    Check(mt.sits_as_read && mt.outline_as_read && mt.lasers_as_read && mt.on,
          "mounted: the game's code is as read (a weapon's owner word, the outline hung on the player, the sight part, the two functions of a part that breaks off)");
    const LONG64 f = g_echo.freq;
    BYTE *const keep_sam = static_cast<BYTE*>(g_echo.sam_entity), *const keep_body = static_cast<BYTE*>(g_body.entity), *const keep_ride = g_items.my_ride;
    const uint64_t keep_kids = Rd<uint64_t>(g_tsam.e, 0x88), keep_up = Rd<uint64_t>(g_tsam.e, 0x80), keep_next = Rd<uint64_t>(g_tsam.e, 0x90);
    BYTE keep_place[0x40];
    memcpy(keep_place, g_tsam.e + 0xE8, 0x40);
    const int keep_tn = g_tn, wrong_before = g_t_wrong;
    static Thing kept[16];
    memcpy(static_cast<void*>(kept), static_cast<const void*>(&g_t[56]), sizeof(kept));
    BYTE* const keep_left = g_items.left_ride;
    void (*const log_was)(const char*, ...) = g_log_now;
    g_log_now = NmHear, g_nm_lines = 0, InterlockedExchange(&g_event_count, 0);
    mt.hung_other = 0, mt.other = nullptr;
    g_echo.sam_entity = g_tsam.e, g_body.entity = g_techo.e, g_items.my_ride = nullptr;
    Put(g_tsam.e, 0x88, 0), Put(g_tsam.e, 0x80, 0), Put(g_tsam.e, 0x90, 0);
    TPlace(g_tsam.e, 300, 5, 1, 0);
    g_tn = 56;
    LONG64 stamp = Clock();
    if (const Frame* const newest = NewestFrame(); newest && newest->qpc > stamp) stamp = newest->qpc;
    auto frame = [&] { TSettle(), stamp += f / 50, RecordItems(g_tsam.e, nullptr, stamp); };
    auto in_frame = [&](const Thing* t) {
        const Frame* const newest = NewestFrame();
        int n = 0;
        for (int k = 0; newest && newest->qpc == stamp && k < newest->items; ++k) n += g_my_piece[newest->item[k].slot].source == t->e;
        return n;
    };
    auto slot_of = [&](const Thing* t) {
        const Frame* const newest = NewestFrame();
        for (int k = 0; newest && k < newest->items; ++k)
            if (g_my_piece[newest->item[k].slot].source == t->e) return newest->item[k].slot;
        return -1;
    };
    static BYTE once[0x110], sound_part[0x60], rep[0x40], inst[0x200], handle[0x10], box[0x30];
    static const char click[] = "sd_sfx_test_click";
    Put(rep, 0x20, U(sound_part)), Put(once, 0x40, 0x31), Put(handle, 0, U(box)), Put(handle, 8, 1ull << 59), Put(box, 0x20, U(Res(1))), Put(inst, 0x178, U(handle)), Put(once, 8, U(inst));
    const uint64_t click_named = Rd<uint64_t>(Res(1), 0xB0);
    Put(Res(1), 0xB0, U(click));
    auto heard = [&](const Thing* t) { return Put(sound_part, 0x48, U(t->e)), NoteSound(once, rep) != nullptr; };
    Thing* const can = MtThing(kItemVtables[0], 0, 3, 300.2, 1.0);
    MtParent(can->e, g_tsam.e);

    Thing* const turret = MtThing(kItemVtables[0], 4, 3, 301, 0.5);
    Thing* const gun = MtThing(kWeaponEntity, 8, 3, 300.5, 1.2);
    Thing* const belt = MtThing(kItemVtables[5], 0, 3, 300.5, 1.3);
    MtParent(belt->e, gun->e);
    auto sit = [&] { Put(gun->e, kOwnerWord, U(g_tsam.e) + 0x20), MtParent(gun->e, turret->e), MtParent(g_tsam.e, gun->e); };
    auto leave = [&] { MtParent(g_tsam.e, nullptr), MtParent(gun->e, nullptr), Put(gun->e, kOwnerWord, 0); };
    static BYTE bullet[0x600], case_part[0x80];
    Put(bullet, 8, U(g_tsam.e) + 0x20);
    const void *const keep_shell = g_shots.shell.call_original, *const shell_fn = reinterpret_cast<const void*>(&ShCase);
    memcpy(&g_shots.shell.call_original, &shell_fn, 8);
    const uint64_t keep_cases = Rd<uint64_t>(g_img, kCases);
    const int no_orders = 0;
    SetGlobal(kCases, g_s_cases), memcpy(g_s_cases + 0x880, &no_orders, 4);
    Put(case_part, 0x50, U(gun->e));
    auto throws_case = [&] {
        const LONG noted = g_shots.noted;
        memcpy(g_s_cases + 0x880, &no_orders, 4), ShellHook(case_part, 3, 1, nullptr);
        return g_shots.noted - noted;
    };
    frame();
    const bool fired_before = SamFired(bullet);
    Check(WhoseSound(gun->e) == -1 && !heard(gun) && !throws_case() && !in_frame(gun) && in_frame(can) == 1 && !mt.my_mount,
          "mounted: a gun on a structure that nobody sits at is nobody's: no sound, no case, no item");
    sit(), frame();
    Check(mt.my_mount == gun->e && !g_items.my_ride && !mt.mount_dead && !g_echo.off, "mounted: the weapon Sam hangs on and owns is what he sits at (no ride, no fault)");
    Check(in_frame(gun) == 1 && in_frame(belt) == 1 && in_frame(can) == 1 && !in_frame(turret), "mounted: it is copied with what hangs on it, like a ride; the structure under it is not");
    Check(WhoseSound(gun->e) == 1 && WhoseSound(belt->e) == 1 && WhoseSound(g_tsam.e) == 0 && heard(gun), "mounted: the shot sound of the gun he sits at is his");
    Check(throws_case() == 1, "mounted: the empty case of the gun he sits at is his");
    Check(fired_before && SamFired(bullet), "mounted: its bullet was his before and still is (it carries the owner)");
    Check(WhoseSound(turret->e) == -1 && !heard(turret), "mounted: the structure itself stays nobody's until structures are shared: nothing of it leaks half-way");
    const int gun_slot = slot_of(gun);
    const uint64_t gun_parts = Rd<uint64_t>(gun->e, 0xA8);
    const int gun_count = Rd<int>(gun->e, 0xA0), one_part = 1;
    memcpy(gun->e + 0xA0, &one_part, 4), Put(gun->e, 0xA8, 0x10), mt.looks = 0;
    leave(), frame();
    Check(!mt.laser_dead, "laser sights: the gun he sat at a frame ago is not looked at after he left it (it may be gone)");
    memcpy(gun->e + 0xA0, &gun_count, 4), Put(gun->e, 0xA8, gun_parts), InterlockedExchange(&mt.laser_dead, 0);
    Check(!mt.my_mount && WhoseSound(gun->e) == -1 && !heard(gun) && !throws_case() && !in_frame(gun) && !in_frame(belt) && in_frame(can) == 1,
          "mounted: he gets up: the gun is nobody's again, at once");
    sit(), frame(), frame();
    Check(mt.my_mount == gun->e && in_frame(gun) == 1 && heard(gun) && gun_slot >= 0 && slot_of(gun) == gun_slot && mt.sat == 2,
          "mounted: he sits down again: copied again in the same place of the table, counted twice");
    {
        Put(gun->e, kOwnerWord, U(g_techo.e) + 0x20), frame();
        const bool others = !mt.my_mount && WhoseSound(gun->e) == -1;
        Put(gun->e, kOwnerWord, U(g_tsam.e) + 0x20), Put(gun->e, 0, U(g_img + kItemVtables[0])), frame(), frame();
        const bool no_weapon = !mt.my_mount && WhoseSound(gun->e) == -1;
        Put(gun->e, 0, U(g_img + kRideVtables[1])), frame();
        const bool ride = !mt.my_mount && g_items.my_ride == gun->e && WhoseSound(gun->e) == 1;
        Put(gun->e, 0, U(g_img + kWeaponEntity)), frame();
        g_items.left_ride = nullptr;
        Check(others && no_weapon && ride && mt.my_mount == gun->e && !g_items.my_ride, "mounted: a weapon another one owns, a thing that is no weapon and a vehicle are not 'what he sits at'");
        Check(mt.hung_other == 1 && NmSaid("mounted: Sam hangs on a thing that is neither a vehicle nor a weapon or device he owns") == 1,
              "mounted: the log says once what he hangs on when it is none of these (so a run shows a class this rule does not know)");
        Put(gun->e, 0, U(g_img + kEquipmentEntity)), frame();
        const bool device = mt.my_mount == gun->e && in_frame(gun) == 1 && in_frame(belt) == 1 && WhoseSound(gun->e) == 1 && heard(gun) && mt.sat == 3;
        Put(gun->e, 0, U(g_img + kWeaponEntity)), frame();
        Check(device && mt.my_mount == gun->e && mt.sat == 3, "mounted: a device of the other class with the same owner word, that he hangs on and owns, counts the same way");
    }
    {
        Piece& his = g_items.piece[kPieces - 1];
        BYTE* const was = his.entity;
        his.entity = turret->e;
        const bool is_his = WhoseSound(turret->e) == 2 && !heard(turret);
        his.entity = was;
        Check(is_his && WhoseSound(g_techo.e) == 2, "mounted: his own copies stay his: nothing of them goes back to his PC");
    }
    {
        const uint64_t kids = Rd<uint64_t>(gun->e, 0x88);
        const LONG64 frames = *g_my_framed;
        Put(gun->e, 0x88, 0x10), frame();
        const bool off = mt.mount_dead && !mt.my_mount && *g_my_framed == frames + 1 && NewestFrame()->items == 1 && in_frame(can) == 1 && !in_frame(gun) && WhoseSound(gun->e) == -1 && !g_echo.off;
        Put(gun->e, 0x88, kids), frame();
        const bool stays_off = !mt.my_mount && !in_frame(gun);
        InterlockedExchange(&mt.mount_dead, 0), frame();
        Check(off && stays_off && mt.my_mount == gun->e && in_frame(gun) == 1, "mounted: a fault while the gun is read switches only this off: no half-read gun is sent, his other things go on");
    }
    leave(), frame();
    RunShots(false, true, true);

    static BYTE outline_part[0x40], other_part[0x40];
    static BYTE* outline_parts[2] = {other_part, outline_part};
    const int two = 2;
    Put(outline_part, 0, U(g_img + kOutlineVtable)), Put(other_part, 0, U(g_img + kLampVtable));
    Thing* const outline = MtThing(kItemVtables[0], 4, 3, 302, 1.0);
    Thing* const on_outline = MtThing(kItemVtables[0], 0, 3, 302, 1.5);
    memcpy(outline->e + 0xA0, &two, 4), Put(outline->e, 0xA8, U(outline_parts));
    MtParent(on_outline->e, outline->e), MtParent(outline->e, g_tsam.e);
    frame();
    Check(!in_frame(outline) && !in_frame(on_outline) && in_frame(can) == 1 && mt.outlines == 1 && mt.outline_parts == 1 && !mt.outline_dead,
          "outline: the placing outline of a structure tool, and what hangs on it, is not copied as an item of his");
    Check(WhoseSound(outline->e) == -1 && WhoseSound(on_outline->e) == -1 && !heard(outline) && WhoseSound(can->e) == 1 && heard(can), "outline: its sound is not 'his gear'; his real gear still is");
    Put(outline->e, 0x98, 0x8000001), frame();
    Check(!in_frame(outline) && WhoseSound(outline->e) == -1 && mt.outlines == 1, "outline: hidden it is still known (the same one, counted once)");
    MtParent(outline->e, nullptr), frame();
    Check(!mt.outline, "outline: the tool is put away: nothing is kept in mind");
    Put(outline->e, 0x98, 0x8000003), MtParent(outline->e, g_tsam.e), frame(), frame();
    Check(mt.outlines == 2 && !in_frame(outline) && WhoseSound(outline->e) == -1, "outline: readied again: left out again");
    {
        MtParent(outline->e, can->e), frame();
        const bool elsewhere = !mt.outline && in_frame(outline) == 1;
        MtParent(outline->e, nullptr);
        Thing* const odd = MtThing(kItemVtables[0], 0, 1, 300.4, 1.0);
        memcpy(odd->e + 0xA0, &two, 4), Put(odd->e, 0xA8, 0x10);
        MtParent(odd->e, g_tsam.e);
        const LONG64 frames = *g_my_framed;
        frame();
        const bool off = mt.outline_dead && *g_my_framed == frames + 1 && in_frame(can) == 1 && !g_echo.off;
        MtParent(odd->e, nullptr), MtParent(outline->e, g_tsam.e), frame();
        const bool as_before = in_frame(outline) == 1 && WhoseSound(outline->e) == 1;
        InterlockedExchange(&mt.outline_dead, 0), MtParent(outline->e, nullptr), frame();
        Check(elsewhere && off && as_before, "outline: only what hangs on the player himself is one; a fault while looking switches only this off, the frame is whole");
    }

    {
        Ladders& s = g_ladders;
        static BYTE list[0x100], ladder[0x600], *all[8];
        const uint64_t name = 0x1Full << 56 | uint64_t{3} << 41 | 9;
        static uint64_t names[1];
        BYTE* const kept_list = Rd<BYTE*>(g_img, kLadderList);
        const int kept_state = g_ears.state;
        s.as_read = false, s.dead = 0, PrepareLadders();
        Thing* const rungs = MtThing(kItemVtables[0], 4, 3, 303, 1.0);
        memset(list, 0, sizeof(list)), memset(ladder, 0, sizeof(ladder)), names[0] = name, all[3] = ladder;
        const int one_of = 1;
        memcpy(list + 0x30, &one_of, 4), Put(list, 0x38, U(names)), Put(list, 0x48, U(all));
        Put(ladder, 0x68, name), ladder[0x28] = 0xA;
        SetGlobal(kLadderList, list);
        g_ears.state = 1, s.left_out = 0;
        MtParent(rungs->e, g_tsam.e), frame();
        const bool in_hand = s.as_read && in_frame(rungs) == 1 && !s.left_out;
        Put(ladder, 0x38, U(rungs->e + 0x20)), MtParent(rungs->e, nullptr), frame(), frame(), frame();
        MtParent(rungs->e, g_tsam.e), frame();
        const bool falling = in_frame(rungs) == 1;
        g_ears.state = kOnLadder, frame();
        const bool climbs = !in_frame(rungs) && in_frame(can) == 1 && s.left_out == 1;
        g_ears.state = 1, ladder[0x4FC] = 1, frame();
        const bool first_step = !in_frame(rungs);
        ladder[0x4F4] = 1, frame();
        const bool folds = in_frame(rungs) == 1;
        ladder[0x4F4] = 0, ladder[0x28] = 0xC, frame();
        const bool no_ladder = in_frame(rungs) == 1;
        ladder[0x28] = 0xA, Put(ladder, 0x68, name + 1), frame();
        const bool gone = in_frame(rungs) == 1;
        Put(ladder, 0x68, name), SetGlobal(kLadderList, nullptr), frame();
        const bool no_list = in_frame(rungs) == 1 && !s.dead;
        MtParent(rungs->e, nullptr), g_ears.state = kept_state, SetGlobal(kLadderList, kept_list), frame();
        Check(in_hand && falling, "ladder: in his hand, and on its way to its place, it is copied as before");
        Check(climbs && first_step, "ladder: one that stands and that he climbs is no thing of his: the other player does not see a second one, his gear stays");
        Check(folds && no_ladder && gone && no_list, "ladder: while it folds up, as another building, or when the game has none, nothing is left out");
    }

    {
        UnheldAll& u = g_unheld;
        static BYTE list[0x100], ladder[0x600], *all[8];
        static uint64_t names[1];
        const uint64_t name = 0x1Full << 56 | uint64_t{3} << 41 | 9;
        BYTE* const kept_list = Rd<BYTE*>(g_img, kLadderList);
        const bool kept_two = g_two_pcs;
        Thing* const rungs = MtThing(kItemVtables[0], 4, 3, 303, 1.0);
        Thing* const far_one = MtThing(kItemVtables[0], 4, 3, 390, 1.0);
        memset(list, 0, sizeof(list)), memset(ladder, 0, sizeof(ladder)), names[0] = name, all[3] = ladder;
        const auto counts = [&](int given, int count) { memcpy(list + 0xB0, &given, 4), memcpy(list + 0x30, &count, 4); };
        Put(list, 0x38, U(names)), Put(list, 0x48, U(all));
        Put(ladder, 0x68, name), ladder[0x28] = 0xA, ladder[0x30] = 1, Put(ladder, 0x38, U(rungs->e + 0x20));
        const auto loose = [&](const Thing* t) { const int at = slot_of(t); return at >= 0 ? g_my_piece[at].loose : 0; };
        g_two_pcs = true, ForgetUnheld(), u.ladders = u.folded = 0, u.dead = 0;
        SetGlobal(kLadderList, list), counts(70, 0), frame(), frame();
        const bool none = !in_frame(rungs);
        counts(71, 1), frame();
        const LONG64 since = loose(rungs);
        const bool at_once = in_frame(rungs) == 1 && since && u.ladders == 1;
        for (int i = 0; i < 40; ++i) frame();
        const bool falls = in_frame(rungs) == 1 && loose(rungs) == since;
        ladder[0x4FC] = 1;
        for (int i = 0; i < 40; ++i) frame();
        const bool stands_on = in_frame(rungs) == 1;
        for (int i = 0; i < 60; ++i) frame();
        const bool over = !in_frame(rungs);
        Check(none && at_once && falls && u.ladders == 1, "ladder: from the step in which it leaves his hand the other player sees it shoot up and fall, as one thing in the world");
        Check(stands_on && over, "ladder: it is shown until the other PC has built it, a second and a half after it lies, and then no more");
        ladder[0x4F4] = 1;
        for (int i = 0; i < 8; ++i) frame();
        const bool folds = in_frame(rungs) == 1 && u.folded == 1;
        ladder[0x4F4] = 0, ladder[0x4FC] = 0, ladder[0x30] = 2, ForgetUnheld(), counts(72, 1), frame(), frame();
        const bool not_his = !in_frame(rungs);
        ladder[0x30] = 1, Put(ladder, 0x38, U(far_one->e + 0x20)), counts(73, 1), frame(), frame();
        const bool not_far = !in_frame(far_one);
        Put(ladder, 0x38, U(rungs->e + 0x20)), counts(140, 1), frame();
        const bool loaded = !in_frame(rungs);
        Check(folds && not_his && not_far && loaded, "ladder: folding up is shown too; not a copy of his, not one far away, not what a loaded world brings");
        ForgetUnheld(), SetGlobal(kLadderList, kept_list), g_two_pcs = kept_two, frame();
        Check(!u.dead && !in_frame(rungs), "ladder: the world is gone: nothing of this is kept");
    }

    {
        static Frame a, b;
        const int slot = kPieces - 2;
        const LONG64 keep_loose = g_items.piece[slot].loose;
        g_items.piece[slot].loose = 0, mt.held = mt.held_short = mt.held_slow = 0, mt.held_most = 0, memset(mt.held_at, 0, sizeof(mt.held_at));
        const float straight[9] = {1, 0, 0, 0, 1, 0, 0, 0, 1};
        a.qpc = stamp + f, b.qpc = a.qpc + f / 50, a.items = b.items = 1;
        a.item[0].slot = b.item[0].slot = slot, a.item[0].id = b.item[0].id = 77;
        a.item[0].at[0] = 0.3, b.item[0].at[0] = 0.6, memcpy(a.item[0].turn, straight, 36), memcpy(b.item[0].turn, straight, 36);
        double at[3];
        float turn[9], joint[12];
        const LONG held = mt.held;
        Moment m = {&a, &b, 0.5f};
        const bool stands = ItemAt(m, slot, 77, 0, at, turn, joint) && at[0] == 0.3;
        Check(stands && mt.held == held + 1 && mt.held_short == 1 && !mt.held_slow && fabsf(mt.held_most - 0.3f) < 1e-3f, "jumps: a piece that moved 0.3 m between two moments stands still, and that is counted");
        ItemAt(m, slot, 77, 0, at, turn, joint);
        m.w = 1;
        const bool there = ItemAt(m, slot, 77, 0, at, turn, joint) && at[0] == 0.6;
        Check(there && mt.held == held + 1, "jumps: counted once for a pair of moments, however many steps show it; then it is at its new place");
        a.qpc += f, b.qpc = a.qpc + f / 50, b.item[0].at[0] = 0.4, m.w = 0.5f;
        const bool slides = ItemAt(m, slot, 77, 0, at, turn, joint) && fabs(at[0] - 0.35) < 1e-6 && mt.held == held + 1;
        a.qpc += f, b.qpc = a.qpc + f * 6 / 100, b.item[0].at[0] = 1.3;
        const bool late = ItemAt(m, slot, 77, 0, at, turn, joint) && at[0] == 0.3 && mt.held == held + 2 && mt.held_slow == 1 && mt.held_short == 1 && fabsf(mt.held_most - 1.0f) < 1e-3f;
        Check(slides && late, "jumps: a short move slides and is not counted; one between moments 60 ms apart is counted as that");
        const LONG held_now = mt.held;
        const float most = mt.held_most;
        PlaceHeld(-1, 1, 1, 2), PlaceHeld(kPieces, 1, 1, 2), PlaceHeld(slot, nan(""), 5, 6);
        Check(mt.held == held_now + 1 && mt.held_most == most && mt.held_short == 1 && mt.held_slow == 1, "jumps: a place that is no number, or a piece outside the table, does no harm to the count");
        g_items.piece[slot].loose = keep_loose;
    }

    if (mt.on) {
        const void *const keep_breaks = mt.breaks.call_original, *const keep_let_go = mt.let_go.call_original;
        const void *const breaks_fn = reinterpret_cast<const void*>(&MtBreaks), *const let_go_fn = reinterpret_cast<const void*>(&MtLetGo);
        memcpy(&mt.breaks.call_original, &breaks_fn, 8), memcpy(&mt.let_go.call_original, &let_go_fn, 8);
        MtCallSite(kLetGoBreak), MtCallSite(kLetGoMagazine), MtCallSite(kLetGoCage[0]);
        Thing* const rod = MtThing(kWeaponEntity, 8, 3, 300.3, 1.2);
        MtParent(rod->e, g_tsam.e);
        static BYTE rod_part[0x80], foreign_part[0x80];
        Put(rod_part, 0x50, U(rod->e)), Put(foreign_part, 0x50, U(turret->e));
        auto breaks = [&](BYTE* part, Thing* made) { g_mt_made = made ? made->e : nullptr, BreaksHook(part, 0, 0, 0); };
        auto piece = [&](uint64_t flags) { return MtThing(kItemVtables[4], 0, flags, 301, 1.0); };
        auto loose = [&](const Thing* t) {
            for (int k = 0; k < kPieces; ++k)
                if (g_my_piece[k].used && g_my_piece[k].source == t->e) return g_my_piece[k].loose;
            return LONG64{0};
        };
        frame();
        Thing* const chip = piece(3);
        breaks(rod_part, chip);
        const bool noted = mt.noted == 1 && mt.my_breaks == 1 && g_mt_broke == 1 && g_mt_let_go == 1 && Rd<int>(chip->e, 0x3A0) == 3 && !t_my_break;
        frame();
        Check(noted && in_frame(chip) == 1 && loose(chip) == stamp && mt.followed == 1 && !mt.note[0].state && !mt.note[0].weak.target,
              "parts: the part that breaks off my melee weapon is noted where the game lets it go, and is in the next frame as a loose piece");
        frame(), frame();
        Check(in_frame(chip) == 1 && loose(chip) == stamp - 2 * (f / 50), "parts: it is followed on, with the moment it came off");
        Thing* const foreign = piece(3);
        breaks(foreign_part, foreign);
        Put(foreign_part, 0x50, U(g_techo.e));
        breaks(foreign_part, foreign);
        reinterpret_cast<void (*)(BYTE*)>(g_img + kLetGoBreak - 9)(foreign->e);
        frame();
        Check(mt.noted == 1 && mt.other_breaks == 2 && mt.not_mine == 3 && !in_frame(foreign), "parts: one off somebody else's weapon, or off his copy, is not mine");
        reinterpret_cast<void (*)(BYTE*)>(g_img + kLetGoMagazine - 9)(foreign->e), LetGoHook(foreign->e, 0, 0, 0), frame();
        Check(mt.noted == 1 && mt.by_magazine == 1 && mt.by_other == 1 && !in_frame(foreign), "parts: what the game lets go elsewhere (a magazine) is counted and left to its own way");
        {
            Thing* const bar = piece(3);
            MtParent(bar->e, turret->e);
            reinterpret_cast<void (*)(BYTE*)>(g_img + kLetGoCage[0] - 9)(bar->e);
            Put(bar->e, 0xD8, 0), MtParent(bar->e, nullptr);
            reinterpret_cast<void (*)(BYTE*)>(g_img + kLetGoCage[0] - 9)(bar->e);
            frame();
            Check(mt.by_cage == 2 && mt.cage_hung == 1 && mt.cage_plain == 1 && mt.noted == 1 && !in_frame(bar) && !mt.parts_dead && !g_echo.off,
                  "parts: for the pieces of a weapon's cage the log will say whether they still hang on something when they are let go, and what they are made of");
        }
        {
            Thing *const slow = piece(2), *const never = piece(2), *const short_lived = piece(3);
            breaks(rod_part, slow), frame();
            const bool waits = !in_frame(slow) && mt.followed == 1;
            Put(slow->e, 0x98, 0x8000003), frame();
            const bool then = in_frame(slow) == 1 && mt.followed == 2;
            breaks(rod_part, never);
            for (LetGoNote& n : mt.note)
                if (n.state == 2) n.at -= f;
            frame();
            const bool given_up = !in_frame(never) && mt.never_in == 1;
            breaks(rod_part, short_lived), short_lived->gone = true, TDestroy(), frame();
            const bool was_gone = !in_frame(short_lived) && mt.gone == 1;
            Thing* const twice = piece(3);
            breaks(rod_part, twice), breaks(rod_part, twice), frame();
            bool all_free = true;
            for (const LetGoNote& n : mt.note) all_free = all_free && !n.state && !n.weak.target;
            Check(waits && then && given_up && was_gone && in_frame(twice) == 1 && all_free,
                  "parts: one that joins the world a moment later is followed from then; one that never joins or is gone already is given up; twice is once");
        }
        {
            for (int i = 0; i < kLetGoNotes + 2; ++i) breaks(rod_part, chip);
            const bool full = mt.full == 2;
            ForgetFollowed();
            bool forgotten = true;
            for (const LetGoNote& n : mt.note) forgotten = forgotten && !n.state && !n.weak.target;
            frame();
            Check(full && forgotten && !in_frame(chip), "parts: more at once than there is room for are counted; when the world goes none is kept");
        }
        {
            const int broke = g_mt_broke;
            const LONG noted_before = mt.noted;
            breaks(reinterpret_cast<BYTE*>(0x10), chip);
            const bool off = mt.parts_dead && g_mt_broke == broke + 1 && mt.noted == noted_before && !t_my_break;
            breaks(rod_part, chip), frame();
            Check(off && mt.noted == noted_before && in_frame(can) == 1 && !g_echo.off, "parts: a fault while the weapon is read switches only this off; the game's own function runs as always");
            InterlockedExchange(&mt.parts_dead, 0);
        }
        MtParent(rod->e, nullptr);
        memcpy(&mt.breaks.call_original, &keep_breaks, 8), memcpy(&mt.let_go.call_original, &keep_let_go, 8);
    } else Check(false, "parts: the two functions of a part that breaks off are hooked");

    {
        Thing* const rifle = MtThing(kWeaponEntity, 8, 3, 300.3, 1.2);
        MtParent(rifle->e, g_tsam.e);
        static BYTE sight_part[0x80], beam_part[0x60], npc_part[0x40];
        static BYTE* rifle_parts[2] = {sight_part, npc_part};
        const int one = 1;
        mt.weapons = mt.with_part = mt.with_beam = mt.beam_on = mt.npc_sight = 0, mt.beam_was_on = false;
        Put(sight_part, 0, U(g_img + kAttachmentVtable)), Put(sight_part, 0x50, U(rifle->e)), Put(npc_part, 0, U(g_img + kNpcSightVtable));
        memcpy(rifle->e + 0xA0, &one, 4), Put(rifle->e, 0xA8, U(rifle_parts));
        auto look = [&] { mt.looks = 0, frame(); };
        look();
        const bool plain = mt.weapons == 1 && mt.with_part == 1 && !mt.with_beam && !mt.beam_on && !mt.npc_sight;
        Put(sight_part, 0x68, U(beam_part)), look();
        const bool has_one = mt.with_beam == 1 && !mt.beam_on;
        sight_part[0x74] = 1, look(), look();
        const bool lit = mt.beam_on == 1;
        sight_part[0x74] = 0, look(), sight_part[0x74] = 1, look();
        memcpy(rifle->e + 0xA0, &two, 4), look();
        Check(plain && has_one && lit && mt.beam_on == 2 && mt.npc_sight == 1 && mt.weapons == 7 && !mt.laser_dead,
              "laser sights: the log will say whether a weapon of his has a sight, how often its beam went on, and whether it is an enemy-style one");
        const LONG looked = mt.weapons;
        frame(), frame();
        Check(mt.weapons == looked, "laser sights: looked at only every 16th frame");
        {
            InterlockedExchange(&mt.outline_dead, 1);
            Put(rifle->e, 0x98, 0x8000001), Put(rifle->e, 0xA8, 0x10);
            const LONG64 frames = *g_my_framed;
            look();
            const bool off = mt.laser_dead && *g_my_framed == frames + 1 && in_frame(can) == 1 && !in_frame(rifle) && !g_echo.off;
            Put(rifle->e, 0xA8, U(rifle_parts)), Put(rifle->e, 0x98, 0x8000003);
            const LONG seen = mt.weapons;
            look();
            Check(off && mt.weapons == seen && in_frame(rifle) == 1 && in_frame(can) == 1, "laser sights: a fault while a weapon is looked at switches only the watch off; his things are copied as before");
            InterlockedExchange(&mt.laser_dead, 0), InterlockedExchange(&mt.outline_dead, 0);
        }
        MtParent(rifle->e, nullptr);
    }

    frame();
    Check(NmSaid("mounted: Sam sits at a weapon") == 4 && NmSaid("mounted: the placing outline of a structure tool hangs on Sam") == 2 && NmSaid("mounted: a part broke off my melee weapon") == 4 &&
              NmSaid("mounted: a weapon of Sam has a laser sight") == 1 && NmSaid("the laser sight of a weapon of Sam went on") == 2 && NmSaid("laser sight part of an enemy") == 1 && NmSaid("FAULT") == 4,
          "mounted: the log says when he sat down, when an outline was left out, when a part broke off, what a sight did, and each fault");
    g_nm_lines = 0, LogMounted();
    Check(NmSaid("mounted: sat down at a weapon 4 times (sits at one now: no; not copied 0; hung on something else 1 times) | placing outlines left out 2, things on them") == 1 &&
              NmSaid("pieces that jumped instead of sliding 3 (under half a metre 1, moments more than 40 ms apart 1, farthest 1.00 m)") == 1 &&
              NmSaid("mounted 2: parts off a melee weapon: breaks of mine") == 1 && NmSaid("weapon cage 2 (still hanging on something 1, without a parts list 1), magazines 1, empty cases 0, thrown 0, other 1") == 1 &&
              NmSaid("laser sights: weapons looked at 8, with a lamp and sight part 7, with a beam 6, beam went on 2, enemy-style sight 1") == 1 && !NmSaid("OFF"),
          "mounted: two lines of the log say what happened");
    g_nm_lines = 0, InterlockedExchange(&mt.mount_dead, 1), LogMounted(), InterlockedExchange(&mt.mount_dead, 0);
    Check(NmSaid("sat down at a weapon OFF AFTER A FAULT") == 1, "mounted: and which part is off after a fault");

    ItemsClean(false), TidyIds(true);
    RunShots(false, true, true), SetGlobal(kCases, reinterpret_cast<const void*>(keep_cases)), memcpy(&g_shots.shell.call_original, &keep_shell, 8);
    Put(Res(1), 0xB0, click_named);
    Put(g_tsam.e, 0x88, keep_kids), Put(g_tsam.e, 0x80, keep_up), Put(g_tsam.e, 0x90, keep_next), memcpy(g_tsam.e + 0xE8, keep_place, 0x40);
    g_echo.sam_entity = keep_sam, g_body.entity = keep_body, g_items.my_ride = keep_ride, g_items.left_ride = keep_left, g_tn = keep_tn, g_log_now = log_was;
    memcpy(static_cast<void*>(&g_t[56]), static_cast<const void*>(kept), sizeof(kept));
    Check(!mt.mount_dead && !mt.outline_dead && !mt.parts_dead && !mt.laser_dead && !mt.my_mount && !mt.outline && g_t_wrong == wrong_before && g_items.frames == 0,
          "mounted: nothing of the rehearsal stays, and no stand-in saw a wrong value");
    for (int i = 0; i < g_mt_sites; ++i) memcpy(g_img + g_mt_site_at[i] - 9, g_mt_site[i], 14);
    bool sites_back = g_mt_sites == 3;
    for (int i = 0; i < g_mt_sites; ++i) sites_back = sites_back && !memcmp(g_img + g_mt_site_at[i] - 9, g_mt_site[i], 14);
    Check(sites_back, "mounted: the game's bytes around the three calls the rehearsal made callable are the game's own again");
}
