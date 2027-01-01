#pragma once

constexpr int kCkCases = 200, kCkPlaces = 1500;
struct CkCase {
    alignas(16) BYTE e[0x2100], model[0x600], art[0x100], part[4 * 0x140], record[4 * kRecordBytes], helper[0x60], comp[0x60];
    float joint[64 * 12];
};
static CkCase g_ck[kCkCases];
alignas(16) static BYTE g_ck_mgr[0x36800], g_ck_place[kCkPlaces][0x160], g_ck_item[8][0x90], g_ck_res[4][0x80];
alignas(16) static BYTE g_ck_carrier[8][0xF0], g_ck_slot[kCkPlaces][0x200];
static int g_ck_free[kCkPlaces];
static BYTE* g_ck_live[kCkPlaces];
static int g_ck_noted = 0, g_ck_hide_at = -1, g_ck_hide = -1;

static void CkInt(BYTE* p, uint32_t at, int v) { memcpy(p + at, &v, 4); }
static void* CkFind(BYTE* at, const BYTE* type) {
    BYTE* const e = at - 0xA0;
    if (e >= g_ck[0].e && e < g_ck[kCkCases - 1].e + 1) {
        CkCase& c = g_ck[(e - g_ck[0].e) / sizeof(CkCase)];
        if (type != g_img + kTypeBaggagePart) return nullptr;
        if (g_ck_noted++ == g_ck_hide_at && g_ck_hide >= 0) {
            BYTE* const gone = g_ck[g_ck_hide].e;
            Put(gone, 0x98, Rd<uint64_t>(gone, 0x98) & ~2ull), Put(gone, 0xC8, 0), Put(gone, 0xD8, 0);
        }
        return Rd<void*>(c.comp, 0x50) ? c.comp : nullptr;
    }
    return TFind(at, type);
}
static void CkManager(int places) {
    memset(g_ck_mgr, 0, sizeof(g_ck_mgr)), memset(g_ck_place, 0, sizeof(g_ck_place)), memset(g_ck_slot, 0, sizeof(g_ck_slot));
    for (int i = 0; i < places; ++i) Put(g_ck_place[i], 0x18, ~0ull), Put(g_ck_place[i], 0x20, ~0ull), CkInt(g_ck_place[i], 0x80, 0xFFFFFF), g_ck_free[i] = i;
    CkInt(g_ck_mgr, 0x30, places), Put(g_ck_mgr, 0x38, U(g_ck_place)), CkInt(g_ck_mgr, 0x50, places), Put(g_ck_mgr, 0x58, U(g_ck_free));
    CkInt(g_ck_mgr, 0x60, 0), Put(g_ck_mgr, 0x68, U(g_ck_live));
    memset(g_ck_carrier, 0, sizeof(g_ck_carrier));
    const BYTE types[8] = {1, 19, 5, 6, 16, 17, 15, 7};
    for (int i = 0; i < 8; ++i) g_ck_carrier[i][0x10] = types[i];
}
static BYTE* CkPiece(int place, uint64_t number, int item) {
    BYTE* const p = g_ck_place[place];
    memset(p, 0, 0x160);
    Put(p, 0x18, static_cast<uint64_t>(place) << 41 | number), Put(p, 0x20, ~0ull), Put(p, 0x38, U(g_ck_item[item]));
    p[0x83] = 1;
    const float full = 100;
    memcpy(p + 0x84, &full, 4), memcpy(p + 0x88, &full, 4);
    int n = Rd<int>(g_ck_mgr, 0x60);
    g_ck_live[n++] = p, CkInt(g_ck_mgr, 0x60, n);
    return p;
}
static void CkInSlot(int place, int carrier, BYTE type) {
    if (carrier < 0) return void(Put(g_ck_place[place], 0x98, 0));
    BYTE* const s = g_ck_slot[place];
    s[0] = type, Put(s, 8, U(g_ck_carrier[carrier])), Put(g_ck_place[place], 0x98, U(s));
}
enum CkKind { kCkMoving, kCkPlain, kCkNoModel };
static BYTE* CkBody(int i, int place, CkKind kind, int joints, BYTE* parent, double x, double y, double z) {
    CkCase& c = g_ck[i];
    memset(static_cast<void*>(&c), 0, sizeof(c));
    BYTE* const e = c.e;
    Put(e, 0, U(g_img + kItemVtables[0])), Put(e, 0x98, 0x8000003), TPlace(e, x, y, z, 0);
    if (kind != kCkNoModel) {
        BYTE* const res = g_ck_res[kind == kCkPlain ? 1 : 0];
        Put(c.model, 0, U(g_img + (kind == kCkPlain ? kPlainModelVtable : kSkinnedModelVtable))), Put(c.model, 0x30, U(res)), Put(c.model, 0x48, U(e));
        CkInt(c.model, 0x58, 2), Put(c.model, 0x60, U(c.part)), Put(e, 0xC8, U(c.model));
        if (kind == kCkMoving) {
            Put(c.model, 0xD0 + 0x30, U(c.joint)), Put(c.model, 0xD0 + 0x38, U(c.joint + joints * 12));
            for (int j = 0; j < joints; ++j) c.joint[j * 12 + 3] = c.joint[j * 12 + 8] = c.joint[j * 12 + 9] = c.joint[j * 12 + 10] = c.joint[j * 12 + 11] = 1;
            Put(c.art, 0, U(g_img + kArtPartsComponentVtable)), Put(c.art, 0x30, U(g_ck_res[2])), Put(e, 0xD8, U(c.art));
            for (int k = 0; k < 2; ++k) Put(c.record, k * kRecordBytes + 8, U(e)), CkInt(c.record, k * kRecordBytes + 0x28, k), c.record[k * kRecordBytes + 0x2C] = 1;
            CkInt(c.art, 0x50, 2), Put(c.art, 0x58, U(c.record));
        }
    }
    if (place >= 0) {
        Put(c.helper, 0, U(g_img + kBaggageHelper)), Put(c.helper, 0x10, U(e)), Put(e, 0x190, U(c.helper));
        Put(c.comp, 0x48, U(e)), Put(c.comp, 0x50, U(g_ck_place[place])), Put(g_ck_place[place], 0xF8, U(e) + 0x20);
    }
    if (parent) MtParent(e, parent);
    return e;
}
static bool CkInFrame(const BYTE* e) {
    const Frame* const f = NewestFrame();
    for (int k = 0; f && k < f->items; ++k)
        if (g_my_piece[f->item[k].slot].source == e) return true;
    return false;
}

static void CargoLookRehearsal(BYTE* img) {
    g_img = img;
    CargoLook& s = g_cargo_look;
    s = {};
    BYTE keep_find[14], keep_mgr[8], keep_place[0x40];
    memcpy(keep_find, img + kFindComponent, 14), memcpy(keep_mgr, img + kCargoManager, 8), memcpy(keep_place, g_tsam.e + 0xE8, 0x40);
    const uint64_t keep_kids = Rd<uint64_t>(g_tsam.e, 0x88), keep_up = Rd<uint64_t>(g_tsam.e, 0x80), keep_next = Rd<uint64_t>(g_tsam.e, 0x90);
    void* const keep_sam = g_echo.sam_entity;
    BYTE *const keep_body = g_body.entity, *const keep_ride = g_items.my_ride;
    void (*const log_was)(const char*, ...) = g_log_now;
    const LONG64 keep_frames = g_items.frames, f = g_echo.freq;
    const int wrong_before = g_t_wrong, left_outs = g_items.left_outs, dropped = g_items.dropped;
    StandIn(kFindComponent, reinterpret_cast<const void*>(&CkFind)), SetGlobal(kCargoManager, g_ck_mgr);
    g_log_now = NmHear, g_nm_lines = 0, InterlockedExchange(&g_event_count, 0);
    g_echo.sam_entity = g_tsam.e, g_body.entity = g_techo.e, g_items.my_ride = nullptr, g_items.frames = 0;
    for (Piece& q : g_items.piece) q = {};
    Put(g_tsam.e, 0x88, 0), Put(g_tsam.e, 0x80, 0), Put(g_tsam.e, 0x90, 0), TPlace(g_tsam.e, 300, 5, 1, 0);
    const uint32_t res_kind[4] = {kModelResourceVtable, kPlainModelResource, kArtPartsResourceVtable, 0};
    for (int i = 0; i < 3; ++i) memset(g_ck_res[i], 0, 0x80), Put(g_ck_res[i], 0, U(img + res_kind[i])), CkInt(g_ck_res[i], 8, 1), CkInt(g_ck_res[i], 0x60, 2), CkInt(g_ck_res[i], 0x64, 2), Put(g_ck_res[i], 0x10, 0xCA60 + i), Put(g_ck_res[i], 0x18, 0xCA6);
    memset(g_ck_item, 0, sizeof(g_ck_item));
    for (int i = 0; i < 8; ++i) CkInt(g_ck_item[i], 0x44, 0x1000 + i), CkInt(g_ck_item[i], 0x68, 100), CkInt(g_ck_item[i], 0x64, 100);
    g_ck_item[1][0x49] = 6, g_ck_item[2][0x7C] = 1, g_ck_item[3][0x48] = 1;
    CkManager(kCkPlaces);

    LONG64 stamp = Clock();
    auto frame = [&] { stamp += f / 50, g_ck_noted = 0, RecordItems(g_tsam.e, nullptr, stamp); };
    CkBody(0, -1, kCkMoving, 40, g_tsam.e, 299.8, 5, 2.2);
    BYTE* const pack = g_ck[0].e;
    CkBody(1, -1, kCkMoving, 2, pack, 299.7, 5, 2.1), CkBody(2, -1, kCkMoving, 4, g_tsam.e, 300.2, 5, 2), CkBody(3, -1, kCkMoving, 30, g_tsam.e, 300.1, 5, 2.4);
    for (int i = 0; i < 2; ++i) Put(g_ck_carrier[i], 0x58, U(i ? pack : g_tsam.e));
    const int gear = 4;
    auto put_on = [&](int k, int item = 0, CkKind kind = kCkMoving, int joints = 2, BYTE slot = 1) {
        CkPiece(k, 1000 + k, item), CkInSlot(k, 1, slot);
        return CkBody(10 + k, k, kind, joints, pack, 299.6 - k / 5 * 0.05, 5 + (k % 5 - 2) * 0.05, 2.3 + k / 5 * 0.1);
    };
    auto body = [&](int k) { return g_ck[10 + k].e; };
    auto cases_in = [&](int from, int to) { int n = 0; for (int k = from; k < to; ++k) n += CkInFrame(body(k)); return n; };

    frame();
    Check(NewestFrame()->items == gear && s.on_him == 0 && s.shown == 0, "cargo look: Sam without cargo: his gear as ever, nothing counted");
    put_on(0);
    frame();
    Check(NewestFrame()->items == gear + 1 && CkInFrame(body(0)) && s.on_him == 1 && s.shown == 1 && NewestFrame()->item[gear].slot >= 0 && g_my_piece[NewestFrame()->item[gear].slot].source == body(0),
          "cargo look: one case on his back is in the picture, after his gear");
    const ItemNow one = NewestFrame()->item[gear];
    Check(fabs(one.at[0] + 0.4) < 1e-6 && fabs(one.at[2] - 1.3) < 1e-6, "cargo look: at its place on him");
    put_on(1, 0, kCkPlain);
    frame();
    Check(CkInFrame(body(1)) && s.shown == 2, "cargo look: a case of one solid piece, without a list of parts, is in the picture too");
    for (int k = 2; k < 40; ++k) put_on(k, k % 2 ? 0 : 4 + k % 3, k % 4 ? kCkMoving : kCkPlain);
    frame();
    Check(NewestFrame()->items == gear + 40 && cases_in(0, 40) == 40 && s.shown == 40 && !s.no_room, "cargo look: forty cases, all of them");

    for (int k = 40; k < 150; ++k) put_on(k);
    frame();
    const int most = kPieces - kCargoSpare - gear;
    bool gear_in = true;
    for (int i = 0; i < gear; ++i) gear_in = gear_in && CkInFrame(g_ck[i].e);
    Check(gear_in && NewestFrame()->items == kPieces - kCargoSpare, "cargo look: a full stack of 150 does not push his gear out");
    const int layers = most / 5 * 5;
    Check(cases_in(0, layers) == layers && cases_in(layers, layers + 5) == most - layers && cases_in(layers + 5, 150) == 0, "cargo look: the inner cases are shown, the outermost stay out");
    Check(s.on_him == 150 && s.shown == most && s.no_room == 150 - most, "cargo look: what stays out is counted");
    Check(g_items.left_outs == left_outs && g_items.dropped == dropped && !s.dead, "cargo look: no fault, and no line for each of them");
    int changes = 0;
    bool first_ones[150];
    for (int k = 0; k < 150; ++k) first_ones[k] = CkInFrame(body(k));
    for (int i = 0; i < 50; ++i) {
        for (int k = 0; k < 150; ++k) PutD(body(k), 0xE8, 299.6 - k / 5 * 0.05 + 0.03 * sin(i * 0.7 + k * 1.3)), PutD(body(k), 0xF8, 2.3 + k / 5 * 0.1 + 0.03 * cos(i * 0.9 + k));
        frame();
        for (int k = 0; k < 150; ++k) changes += first_ones[k] != CkInFrame(body(k));
    }
    Check(!changes, "cargo look: while the stack sways the same cases stay in the picture");
    CkBody(4, -1, kCkMoving, 2, g_tsam.e, 300.6, 5, 2);
    frame();
    Check(CkInFrame(g_ck[4].e) && NewestFrame()->items == kPieces - kCargoSpare && s.shown == most - 1, "cargo look: a new thing in his hand gets its place at once, for one case less");
    MtParent(g_ck[4].e, nullptr);
    static BYTE kid[450][0x300];
    memset(kid, 0, sizeof(kid));
    for (int i = 0; i < 450; ++i) Put(kid[i], 0, U(g_img + kItemVtables[0])), Put(kid[i], 0x90, i % 3 < 2 ? U(kid[i + 1]) : 0), Put(kid[i], 0x80, U(body(i / 3)));
    for (int k = 0; k < 150; ++k) Put(body(k), 0x88, U(kid[k * 3]));
    frame();
    gear_in = true;
    for (int i = 0; i < gear; ++i) gear_in = gear_in && CkInFrame(g_ck[i].e);
    Check(gear_in && s.on_him == 150 && s.shown == most && s.left > 0, "cargo look: what hangs on the cases does not take the room of his gear either");
    for (int k = 0; k < 150; ++k) Put(body(k), 0x88, 0);

    LONG64 with = 0, without = 0, worst = 0;
    for (int i = 0; i < 200; ++i) {
        const LONG64 t0 = Now();
        frame();
        const LONG64 t = Now() - t0;
        with += t, worst = t > worst ? t : worst;
    }
    const double us = 1e6 / static_cast<double>(f);
    {
        static PkOne walk;
        static Packer p;
        static Unpacker u;
        static BYTE wire[kPackedMost];
        p.next = 1, p.known = 0, p.refused = 0, u.newest = 0, u.bad = 0;
        for (int i = 0; p.kept && i < kMoments; ++i) p.kept[i].number = 0;
        for (int i = 0; u.kept && i < kMoments; ++i) u.kept[i].number = 0;
        int first = 0, sum = 0, most_bytes = 0, sent = 0, wrong = 0, still_sum = 0;
        for (int i = 0; i < 120; ++i) {
            PkMake(&walk, i, 0);
            const bool sways = i < 60;
            for (int k = 0; sways && k < 150; ++k) TPlace(body(k), 299.6 - k / 5 * 0.05 + 0.01 * sin(i * 0.4 + k * 0.1), 5 + (k % 5 - 2) * 0.05, 2.3 + k / 5 * 0.1 + 0.01 * cos(i * 0.4 + k * 0.1), 0.03f * sinf(i * 0.4f + k * 0.1f));
            frame();
            const LONG64 qpc = walk.r.qpc;
            memcpy(static_cast<void*>(&walk.f), static_cast<const void*>(NewestFrame()), sizeof(Frame));
            walk.f.qpc = qpc;
            const int n = Pack(&p, walk.r, walk.f, walk.g, qpc / 10, wire, kPackedMost);
            const PackedMoment* const m = n ? Unpack(&u, wire, n) : nullptr;
            wrong += !m || m->items != walk.f.items;
            if (p.next > 4) Arrived(&p, p.next - 4);
            if (i < 4) first = n > first ? n : first;
            else if (sways) sum += n, ++sent, most_bytes = n > most_bytes ? n : most_bytes;
            else if (i >= 70) still_sum += n;
        }
        printf("      (full stack: %d items, %d joints of %d; first moment %d bytes, then %d on average and %d at most while all sway, %d when they hang still: %.0f and %.0f KB/s at 30 a second)\n", NewestFrame()->items,
               NewestFrame()->joints, kFrameJoints, first, sum / sent, most_bytes, still_sum / 50, sum / sent * 30 / 1024.0, still_sum / 50 * 30 / 1024.0);
        Check(!wrong && first < kPackedMost / 2, "cargo look: a full stack goes over the line whole and comes out with as many things");
    }
    for (int k = 0; k < 150; ++k) MtParent(body(k), nullptr);
    for (int i = 0; i < 200; ++i) {
        const LONG64 t0 = Now();
        frame();
        without += Now() - t0;
    }
    printf("      (recording a moment: %.0f us with 150 cases, worst %.0f us, %.0f us without)\n", with * us / 200, worst * us, without * us / 200);
    Check((with - without) * us / 200 < 1000, "cargo look: less than a millisecond a step for 150 cases");
    Check(NewestFrame()->items == gear && !s.on_him, "cargo look: all put down: only his gear is left in the picture");

    CkManager(kCkPlaces);
    stamp += 6 * f;
    frame(), CleanMyItems(true);
    for (int k = 0; k < 60; ++k) put_on(k, 0, kCkMoving, 60);
    frame();
    const int joints_most = (kFrameJoints - 76) / 60;
    Check(s.shown == joints_most && s.no_room == 60 - joints_most && cases_in(0, joints_most / 5 * 5) == joints_most / 5 * 5 && NewestFrame()->joints <= kFrameJoints && g_items.left_outs == left_outs,
          "cargo look: cases with many joints: as many as there is room for, the rest counted, no line for each");
    for (int k = 0; k < 60; ++k) MtParent(body(k), nullptr);

    CkManager(kCkPlaces), stamp += 6 * f;
    frame(), CleanMyItems(true);
    put_on(0), put_on(1, 1), put_on(2, 2), put_on(3, 3, kCkMoving, 2, 10), put_on(4, 3), put_on(5, 0, kCkNoModel);
    frame();
    Check(CkInFrame(body(0)) && CkInFrame(body(1)) && !CkInFrame(body(2)) && s.left_out == 1, "cargo look: a carried body bag is in the picture; an animal stays out, and is counted");
    Check(CkInFrame(body(3)) && CkInFrame(body(4)) && s.on_him == 4 && s.shown == 3, "cargo look: a weapon at its own place on him is gear as before; the same weapon packed on the stack is cargo");
    Check(s.unseen == 1, "cargo look: a piece without a model is counted as not to be seen");
    Put(g_ck_place[0], 0xF8, U(body(4)) + 0x20);
    frame();
    const bool other = CkInFrame(body(0)) && s.on_him == 3;
    Put(g_ck[10].comp, 0x50, U(g_ck_mgr));
    frame();
    Check(other && CkInFrame(body(0)) && s.on_him == 3 && !s.dead, "cargo look: a body whose piece cannot be told is treated as gear, as before");
    Put(g_ck[10].comp, 0x50, U(g_ck_place[0])), Put(g_ck_place[0], 0xF8, U(body(0)) + 0x20);

    CkInSlot(0, 3, 0);
    frame();
    Check(s.on_him == 3 && s.on_ride == 1 && s.shown == 3, "cargo look: what lies on a vehicle is counted apart");
    CkInSlot(0, 1, 1);

    for (int k = 6; k < 20; ++k) put_on(k);
    g_ck_hide_at = 10, g_ck_hide = 10 + 19;
    frame();
    const bool gone = !CkInFrame(body(19)) && CkInFrame(body(18)) && CkInFrame(body(0)) && !s.dead;
    g_ck_hide_at = -1;
    MtParent(body(19), nullptr);
    frame();
    Check(gone && s.on_him == 17 && !CkInFrame(body(19)), "cargo look: a case taken off him in the middle of a step is not shown, and nothing breaks");

    {
        for (int k = 3; k < 20; ++k) MtParent(body(k), nullptr);
        put_on(20, 0, kCkPlain);
        for (int i = 0; i < 10; ++i) frame();
        const int made = g_t_made, keep_tn = g_tn;
        g_tn = 40;
        alignas(16) BYTE at[0x40];
        memcpy(at, g_tsam.e + 0xE8, 0x40);
        for (int i = 0; i < 12; ++i) PlayItems(stamp - f / 100, 0, 0, at), RunJobs();
        Piece *solid = nullptr, *moving = nullptr;
        for (Piece& q : g_items.piece) {
            if (q.used && q.source == body(20)) solid = &q;
            if (q.used && q.source == body(0)) moving = &q;
        }
        Check(moving && moving->entity && moving->shown && g_t_made > made, "cargo look: the other PC builds the case and shows it");
        Check(solid && solid->entity && solid->shown, "cargo look: also the one of a single solid piece");
        Check(g_t_wrong == wrong_before, "cargo look: each is added without a body in the physics, and no stand-in saw a wrong value");
        RemoveItems();
        for (Piece& q : g_items.piece)
            if (q.used) Bury(&q);
        TDestroy(), g_tn = keep_tn;
    }

    {
        CargoFlight& fl = g_flight;
        for (int k = 0; k < 21; ++k) MtParent(body(k), nullptr);
        CkManager(kCkPlaces), stamp += 6 * f, frame(), CleanMyItems(true);
        ForgetFlights(), fl = {};
        const Ground ground_was = g_ground;
        for (Drop& d : g_ground.mine) d = {};
        for (Drop& d : g_ground.his.row) d = {};
        for (int k = 0; k < 3; ++k) put_on(k);
        frame();
        const auto now_of = [&](int k) -> const ItemNow* {
            const Frame* const n = NewestFrame();
            for (int i = 0; i < n->items; ++i)
                if (g_my_piece[n->item[i].slot].source == body(k)) return &n->item[i];
            return nullptr;
        };
        const auto off = [&](int k) { CkInSlot(k, -1, 0), MtParent(body(k), nullptr); };
        const auto to = [&](int k, double x, double z) { PutD(body(k), 0xE8, x), PutD(body(k), 0xF8, z); };
        const int slot = now_of(1) ? now_of(1)->slot : -1;
        off(1), to(1, 301, 2.5), frame();
        const ItemNow* one_now = now_of(1);
        Check(fl.off == 1 && one_now && one_now->slot == slot && g_my_piece[slot].loose == stamp && CkInFrame(body(0)) && s.shown == 2, "cargo flight: thrown off his back it stays in the picture, as a thing in the world and as the same thing");
        const LONG64 since = stamp;
        bool all_there = true, mine = true;
        for (int i = 1; i <= 25; ++i) {
            to(1, 301 + 3.0 * i, 2.5 + 0.2 * i - 0.01 * i * i), frame(), one_now = now_of(1);
            all_there = all_there && one_now && fabs(one_now->at[0] - (1 + 3.0 * i)) < 1e-3 && g_my_piece[one_now->slot].loose == since, mine = mine && IsMyThrown(body(1)) && WhoseSound(body(1)) == 1;
        }
        Check(all_there && !fl.by_time, "cargo flight: it is followed frame by frame, 76 m away too");
        Check(mine && fl.fastest > 8, "cargo flight: while it flies, what sounds there is his");
        for (int i = 0; i < 20; ++i) frame();
        Check(now_of(1) && !IsMyThrown(body(1)), "cargo flight: it lies still: shown, and no longer a thing that flies");
        g_ground.mine[5].state = 1, g_ground.mine[5].id = Rd<uint64_t>(g_ck_place[1], 0x18);
        for (int i = 0; i < 100; ++i) frame();
        const bool waits = now_of(1) != nullptr;
        g_ground.mine[5].state = 2;
        for (int i = 0; i < 45; ++i) frame();
        const bool still = now_of(1) != nullptr;
        for (int i = 0; i < 10; ++i) frame();
        Check(waits && still && !now_of(1) && fl.by_list == 1, "cargo flight: the picture goes a second after the lists say that the case itself lies there");
        off(2), to(2, 302, 1), frame();
        g_ground.his.row[7].state = 2, g_ground.his.row[7].id = Rd<uint64_t>(g_ck_place[2], 0x18), g_ground.his.row[7].stage = kTaken;
        for (int i = 0; i < 100; ++i) frame();
        const bool his_waits = now_of(2) != nullptr;
        g_ground.his.row[7].stage = kLies;
        for (int i = 0; i < 60; ++i) frame();
        Check(his_waits && !now_of(2) && fl.by_list == 2, "cargo flight: the same for one of his that I throw");
        for (int k = 3; k < 8; ++k) put_on(k);
        frame(), off(3), frame();
        const bool flew = now_of(3) && g_my_piece[now_of(3)->slot].loose;
        CkInSlot(3, 1, 1), MtParent(body(3), pack), frame();
        Check(flew && fl.by_hand == 1 && now_of(3) && !g_my_piece[now_of(3)->slot].loose, "cargo flight: caught again it hangs on him again");
        const LONG offs = fl.off;
        CkInSlot(4, 4, 0), MtParent(body(4), nullptr), frame(), frame();
        Check(fl.off == offs && !now_of(4), "cargo flight: put on a shelf it has not come off: nothing flies");
        off(5), frame();
        BYTE kept_body[0x200];
        memcpy(kept_body, body(5), 0x200), memset(body(5), 0xDD, 0x200), Put(g_ck_place[5], 0xF8, 0), frame();
        const bool gone_first = fl.gone == 1;
        memcpy(body(5), kept_body, 0x200);
        off(6), memset(body(6), 0xDD, 0x200), Put(g_ck_place[6], 0x18, 77), frame();
        memset(body(6), 0, 0x200);
        Check(gone_first && fl.off == offs + 1 && !fl.dead && !s.dead && !now_of(5), "cargo flight: once its body is gone nothing of it is touched");
        off(7), frame();
        for (int i = 0; i < 29; ++i) stamp += f - f / 50, frame();
        const bool long_there = now_of(7) != nullptr;
        for (int i = 0; i < 3; ++i) stamp += f, frame();
        Check(long_there && !now_of(7) && fl.by_time == 1, "cargo flight: what no list ever names is shown for half a minute");
        put_on(8), frame(), off(8), to(8, 300 + 450, 1), frame();
        Check(!now_of(8) && fl.by_time == 2, "cargo flight: and nothing farther than 400 m");
        for (int k = 20; k < 60; ++k) put_on(k);
        frame();
        for (int k = 20; k < 60; ++k) off(k), to(k, 300 + k, 1);
        fl.full = 0, frame();
        gear_in = true;
        for (int i = 0; i < gear; ++i) gear_in = gear_in && CkInFrame(g_ck[i].e);
        Check(gear_in && cases_in(20, 60) == kFlights && fl.full == 40 - kFlights, "cargo flight: forty at once: as many as there is room for, the rest counted, his gear stays");
        ForgetFlights();
        for (int i = 0; i < 40; ++i) stamp += f, frame();
        g_nm_lines = 0, LogFlights();
        Check(NmSaid("cargo in flight") == 1 && NmSaid("came off me") == 1, "cargo flight: one line of the log says it all");
        g_ground = ground_was, ForgetFlights(), fl = {};
        for (int k = 0; k < 60; ++k) MtParent(body(k), nullptr);
        CkManager(kCkPlaces), frame(), CleanMyItems(true);
        put_on(0);
    }

    g_nm_lines = 0, LogCargoLook();
    Check(NmSaid("cargo look: on his back") == 1 && NmSaid("kinds seen") == 1 && !NmSaid("OFF"), "cargo look: one line of the log says how many");
    put_on(21);
    Put(g_ck[31].e, 0x190, 0x10);
    frame();
    const Frame* const broken = NewestFrame();
    frame();
    g_nm_lines = 0, LogCargoLook();
    gear_in = true;
    for (int i = 0; i < gear; ++i) gear_in = gear_in && CkInFrame(g_ck[i].e);
    if (!broken || !s.dead || !gear_in) printf("      broken %d, dead %ld, gear %d, items %d, flights dead %ld\n", broken != nullptr, s.dead, gear_in, NewestFrame()->items, g_flight.dead);
    Check(broken && s.dead && gear_in && NmSaid("OFF AFTER A FAULT") == 1, "cargo look: after a fault only this is off, his gear is still recorded, and the log says so");

    ItemsClean(false), TidyIds(true);
    for (Piece& q : g_items.piece) q = {};
    PutBack(img + kFindComponent, keep_find, 14), SetGlobal(kCargoManager, reinterpret_cast<const void*>(Rd<uint64_t>(keep_mgr, 0)));
    Put(g_tsam.e, 0x88, keep_kids), Put(g_tsam.e, 0x80, keep_up), Put(g_tsam.e, 0x90, keep_next), memcpy(g_tsam.e + 0xE8, keep_place, 0x40);
    g_echo.sam_entity = keep_sam, g_body.entity = keep_body, g_items.my_ride = keep_ride, g_items.frames = keep_frames, g_log_now = log_was;
    s = {};
    Check(g_t_wrong == wrong_before && Rd<int>(g_ck_res[0], 8) == 1 && Rd<int>(g_ck_res[1], 8) == 1, "cargo look: afterwards every model is given back");
}
