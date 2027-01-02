#pragma once

struct VhGame;
struct VhCar {
    alignas(16) BYTE b[0x1180], more[0x60], cargo[0x200], body[0x500];
    WeakPtr* weak[8];
    VhGame* in;
    float paint[5];
    int painted, wrecked;
    int age, going, never;
    bool used, seen, shown_once;
};
struct VhGame {
    alignas(16) BYTE m[0x8000], em[0x20];
    VhCar car[130];
    int made, wrong_order, taken, taken_twice, taken_with_rider, faded;
    bool far_off;
    bool refuses;
    bool visible;
    int carried;
    int other_kind;
};
static VhGame* g_vh = nullptr;
static VhGame g_vh_world[2];
static BYTE g_vh_settings[0x60], g_vh_recipe[4][0x20], g_vh_look[3][8], g_vh_ref[2][0x10], g_vh_res[0x30], g_vh_special[0x20];
static void *g_vh_vtable[0x240 / 8], *g_vh_recipes[4], *g_vh_looks[3], *g_vh_recipe_vt[0x20], *g_vh_special_vt[0x20];
static VhCar* VhOf(const BYTE* v) {
    for (VhGame& g : g_vh_world)
        for (VhCar& c : g.car)
            if (c.b == v) return &c;
    return nullptr;
}
static bool VhNo(void*) { return false; }
static bool VhYes(void*) { return true; }
static void VhFade(BYTE* v) { ++VhOf(v)->in->faded; }
static void VhText(BYTE* to, const char* text, int n) { Put(to, 0, U(g_img + kNoText)), g_vh->wrong_order += n != 0 || text[0]; }
static void VhCargoArea(BYTE*, int) {}
static float VhWeight(BYTE*) { return 0; }
static bool VhNear(BYTE*, float) { return false; }
static void VhWeak(WeakPtr* w, BYTE* target) {
    if (w == &g_lead_ride.weak) return void(w->target = target);
    if (w->target)
        if (VhCar* c = VhOf(w->target - 0x20))
            for (WeakPtr*& o : c->weak)
                if (o == w) o = nullptr;
    w->target = target;
    if (!target) return;
    for (WeakPtr*& o : VhOf(target - 0x20)->weak)
        if (!o) return void(o = w);
    printf("      (the test's world has no room for one more weak pointer)\n"), ++g_vh->wrong_order;
}
static void VhPlace(BYTE* v, double x, double y, double z, float turn = 0) {
    const float rows[9] = {cosf(turn), sinf(turn), 0, -sinf(turn), cosf(turn), 0, 0, 0, 1};
    PutD(v, 0xE8, x), PutD(v, 0xF0, y), PutD(v, 0xF8, z), memcpy(v + 0x100, rows, 36);
}
static VhCar* VhNew(VhGame& g, int type, int kind, int area) {
    VhCar* c = nullptr;
    for (VhCar& o : g.car)
        if (!o.used) { c = &o; break; }
    memset(static_cast<void*>(c), 0, sizeof(*c));
    c->used = true, c->in = &g, c->seen = false;
    BYTE* const v = c->b;
    Put(v, 0, type == 1 ? U(g_img + 0x33AF800) : U(g_img + 0x33AB6B8)), Put(v, 0x68, U(g_vh_ref[0]));
    PutAt<int>(v, 0x490, type), PutAt<int>(v, 0x498, kind), PutAt<uint16_t>(v, 0x510, static_cast<uint16_t>(area)), Put(v, 0x4B0, ~0ull), PutAt<uint16_t>(v, 0x50E, 0);
    PutAt(v, 0x910, 100.0f), PutAt(v, 0x914, 100.0f), PutAt(v, 0x91C, 1.0f), PutAt(v, 0x968, 500.0f), PutAt(v, 0x96C, 500.0f);
    const float half[2] = {type == 1 ? 1.25f : 0.5f, type == 1 ? 3.0f : 1.25f};
    PutAt(v, 0x170, -half[0]), PutAt(v, 0x174, -half[1]), PutAt(v, 0x180, half[0]), PutAt(v, 0x184, half[1]);
    InitializeCriticalSection(reinterpret_cast<CRITICAL_SECTION*>(v + 0x2A8));
    Put(v, 0x5F8, U(c->more)), Put(c->more, 0x50, U(c->cargo)), c->cargo[0xBC] = 1;
    Put(v, 0x340, U(c->body)), Put(v, 0x348, U(c->body)), Put(c->body, 0x58, U(c->body));
    return c;
}
static BYTE* VhMake(BYTE* m, const BYTE* order, uint64_t* name, BYTE* record) {
    VhGame& g = *g_vh;
    ++g.made;
    const int type = Rd<int>(order, 0x40), kind = Rd<int>(order, 0x44);
    if (m != g.m || type < 1 || type > 3 || order[0x6C] != 1 || Rd<uint16_t>(order, 0x6E) != 0xFFFF || Rd<BYTE*>(order, 0x58) != g_img + kNoText || !name || *name != ~0ull || Rd<uint64_t>(order, 0x50) || Rd<uint64_t>(order, 0x60)) ++g.wrong_order;
    if (g.refuses) return nullptr;
    VhCar* const c = VhNew(g, type, g.other_kind ? g.other_kind : kind, 0xFFFF);
    memcpy(c->b + 0xE8, order, 0x3C);
    PutAt(c->b, 0x494, Rd<int>(order, 0x48));
    if (record) reinterpret_cast<void (*)(BYTE*, BYTE*)>(g_img + kRideRecord)(c->b, record);
    if (g.other_kind) PutAt(c->b, 0x498, g.other_kind);
    return c->b;
}
static void VhMoves(BYTE* v, const BYTE* to, int flags, uint16_t area) {
    memcpy(v + 0xE8, to, 0x3C), memcpy(v + 0x800, to, 0x3C), ++g_vh->carried, g_vh->wrong_order += flags != 0;
    if (area != 0xFFFF) PutAt<uint16_t>(v, 0x510, area);
}
static void VhBody(BYTE* body, const BYTE* to, const float*, const float*) {
    for (VhGame& g : g_vh_world)
        for (VhCar& c : g.car)
            if (c.used && c.body == body) memcpy(c.b + 0xE8, to, 0x3C);
}
static void VhShow(BYTE* v, uint8_t on) { VhOf(v)->seen = on != 0; }
static void VhRemove(BYTE* em, BYTE* v, uint32_t a, uint32_t b) {
    VhCar* const c = VhOf(v);
    if (!c || !c->used) return void(++g_vh->taken_twice);
    ++c->in->taken, c->in->taken_twice += c->going != 0, c->in->taken_with_rider += Rd<uint64_t>(v, 0x4B0) != ~0ull, c->in->wrong_order += em != c->in->em || a || b;
    c->going = 1;
}
static RideLead g_vh_lead[2];
static void VhLeadGoes(RideLead& l) { l.v = nullptr, l.want = nullptr, l.weak.target = nullptr, l.number = 0, l.cover = l.piece = -1, l.shown = l.hidden = l.mine = l.wheel_open = false, l.then = l.put = l.given = 0, l.puts = l.began = 0; }
static void VhSwapLead(int i) {
    static BYTE other[sizeof(RideLead)];
    const bool on = g_lead_ride.on;
    memcpy(other, static_cast<const void*>(&g_lead_ride), sizeof(other)), memcpy(static_cast<void*>(&g_lead_ride), &g_vh_lead[i], sizeof(other)), memcpy(static_cast<void*>(&g_vh_lead[i]), other, sizeof(other));
    g_lead_ride.on = on;
}
static void VhGone(VhCar& c) {
    for (WeakPtr* w : c.weak)
        if (w && w->target == c.b + 0x20) w->target = nullptr;
    for (RideLead* l : {&g_lead_ride, &g_vh_lead[0], &g_vh_lead[1]})
        if (l->weak.target == c.b + 0x20) l->weak.target = nullptr;
    memset(static_cast<void*>(&c), 0, sizeof(c));
}
static void VhStep(VhGame& g) {
    int n = 0;
    for (VhCar& c : g.car) {
        if (!c.used) continue;
        BYTE* const v = c.b;
        if (c.going || (c.age > 1 && Rd<float>(v, 0x910) <= 0)) {
            VhGone(c);
            continue;
        }
        const BYTE* const all = Global(kGameState);
        const float safe = Rd<float>(v, 0x93C) - 1 / 60.0f;
        PutAt(v, 0x93C, safe > 0 ? safe : 0.0f);
        if (!(Rd<uint32_t>(v, 0x4E8) & 4) && !(safe > 0) && !(v[0x950] & 1) && !(all && all[0x160] & 0x40)) {
            const float life = Rd<float>(v, 0x910) - Rd<float>(v, 0x918) - (Rd<uint16_t>(v, 0x950) & 2 ? Rd<float>(v, 0x8C8) : 0), most = Rd<float>(v, 0x914);
            PutAt(v, 0x910, life < 0 ? 0 : life > most ? most : life);
        }
        PutAt(v, 0x918, 0.0f);
        PutAt<uint16_t>(v, 0x950, static_cast<uint16_t>(Rd<uint16_t>(v, 0x950) & ~6));
        const bool sleeps = g.far_off || (v[0x512] & 4);
        Put(v, 0x98, (sleeps ? 1ull << 9 : 0) | (g.visible && !(Rd<uint32_t>(v, 0x4E8) & 0x20) ? 2ull : 0));
        if (v[0xF38] & 1) {
            for (int i = 0; i < 5; ++i) c.paint[i] += Rd<float>(v, 0xF14 + static_cast<size_t>(i ? i + 1 : 0) * 4);
            v[0xF38] &= ~1, ++c.painted;
        }
        if (v[0xF38] & 8) memset(c.paint, 0, sizeof(c.paint)), memset(v + 0xF14, 0, 24), v[0xF38] &= 0xF3;
        if (v[0xF38] & 2) v[0xF38] = static_cast<BYTE>((v[0xF38] & ~2) | 4), ++c.wrecked;
        LeadOrder o;
        if (RideLeadOn() && RideAwake(v) && LeadWants(g_lead_ride, v, &o)) memcpy(v + 0xE8, o.to, 0x3C);
        if (++c.age >= 3) {
            Put(g.m + 0x30 + static_cast<size_t>(n) * 0x110, 0xA0, U(v)), ++n;
            if (!sleeps) {
                c.seen = !(Rd<uint32_t>(v, 0x4E8) & 0x20), c.shown_once = c.shown_once || c.seen;
                SetBits(v, 0x4E8, 0, 4);
                if (!v[0x500]) c.cargo[0xBC] = 1;
            }
        }
    }
    PutAt<int>(g.m, 0x7950, n);
}
static void VhUse(VhGame& g) { g_vh = &g, SetGlobal(kRideManager, g.m), SetGlobal(kEntityManager, g.em); }
static void VhFresh(VhGame& g) { memset(static_cast<void*>(&g), 0, sizeof(g)); }
static int VhKind(const VhGame& g, int kind) {
    int n = 0;
    for (const VhCar& c : g.car) n += c.used && !c.going && Rd<int>(c.b, 0x498) == kind;
    return n;
}
static const VhCar* VhHis(const VhGame& g) {
    for (const VhCar& c : g.car)
        if (c.used && !c.going && Rd<int>(c.b, 0x498) == kRideKind) return &c;
    return nullptr;
}

constexpr uint32_t kVhStands[] = {kRideMove, kRideMake, 0xA4100, 0x1199D20, 0x11996A0, 0x1F6B4C0, kSetWeak, kShowEntity, kRemoveEntity, kBodyPlace};
static BYTE g_vh_kept[ARRAYSIZE(kVhStands)][14];
static void *g_vh_kept_global[3];
static void VhIn(BYTE* img) {
    for (size_t i = 0; i < ARRAYSIZE(kVhStands); ++i) memcpy(g_vh_kept[i], img + kVhStands[i], 14);
    const void* const fn[] = {reinterpret_cast<const void*>(&VhMoves), reinterpret_cast<const void*>(&VhMake), reinterpret_cast<const void*>(&VhText), reinterpret_cast<const void*>(&VhCargoArea), reinterpret_cast<const void*>(&VhWeight),
                              reinterpret_cast<const void*>(&VhNear), reinterpret_cast<const void*>(&VhWeak), reinterpret_cast<const void*>(&VhShow), reinterpret_cast<const void*>(&VhRemove), reinterpret_cast<const void*>(&VhBody)};
    for (size_t i = 0; i < ARRAYSIZE(kVhStands); ++i) StandIn(kVhStands[i], fn[i]);
    g_vh_kept_global[0] = Global(kRideManager), g_vh_kept_global[1] = Global(kRideSettings), g_vh_kept_global[2] = Global(kEntityManager);
    for (auto& f : g_vh_vtable) f = reinterpret_cast<void*>(&VhNo);
    g_vh_recipe_vt[0x50 / 8] = g_vh_recipe_vt[0x48 / 8] = reinterpret_cast<void*>(&VhNo), g_vh_special_vt[0x50 / 8] = g_vh_special_vt[0x48 / 8] = reinterpret_cast<void*>(&VhYes);
    for (int i = 0; i < 4; ++i) Put(g_vh_recipe[i], 0, U(g_vh_recipe_vt)), g_vh_recipes[i] = g_vh_recipe[i];
    for (int i = 0; i < 3; ++i) g_vh_looks[i] = g_vh_look[i];
    Put(g_vh_special, 0, U(g_vh_special_vt)), Put(g_vh_res, 0x20, U(g_vh_recipe[1]));
    Put(g_vh_ref[0], 0, U(g_vh_res)), Put(g_vh_ref[0], 8, 0x80ull << 52);
    PutAt<int>(g_vh_settings, 0x20, 4), Put(g_vh_settings, 0x28, U(g_vh_recipes)), PutAt<int>(g_vh_settings, 0x30, 3), Put(g_vh_settings, 0x38, U(g_vh_looks));
    SetGlobal(kRideSettings, g_vh_settings);
    for (uint32_t vt : {0x33AF800u, 0x33AB6B8u}) SetGlobal(vt + 0x1C8, reinterpret_cast<const void*>(&VhFade));
}
static void VhOut(BYTE* img, const uint64_t* fade) {
    for (size_t i = 0; i < ARRAYSIZE(kVhStands); ++i) PutBack(img + kVhStands[i], g_vh_kept[i], 14);
    SetGlobal(kRideManager, g_vh_kept_global[0]), SetGlobal(kRideSettings, g_vh_kept_global[1]), SetGlobal(kEntityManager, g_vh_kept_global[2]);
    SetGlobal(0x33AF800 + 0x1C8, reinterpret_cast<const void*>(fade[0])), SetGlobal(0x33AB6B8 + 0x1C8, reinterpret_cast<const void*>(fade[1]));
}

struct VhPair {
    RidesMine mine[2];
    RidesHis his[2];
    Tables out[2], in[2];
    Courier way[2], back[2];
    LONG64 now;
    bool open, sound;
    BYTE* rides[2];
    int piece[2];
    double shown_at[2][3];
    float shown_turn[2][9];
    bool leaves[2];
    int shown[2];
    bool plays[2], rests[2];
    int area[2];
    double sam[2][3];
    int late;
    int past[2][64], steps;
    int led[2];
    int none[2], both[2], alone[2];
    void (*wire)(VhPair&, int);
    void (*more)(VhPair&, int, const RidesIn&);
};
static VhPair g_vh_pair;
static void VhMeet(VhPair& p) {
    for (int i = 0; i < 2; ++i) ForgetTables(&p.out[i], false), ForgetTables(&p.in[i], true), ForgetCourier(&p.way[i]), ForgetCourier(&p.back[i]);
}
static bool VhWire(VhPair& p) {
    bool wired = true;
    for (int i = 0; i < 2; ++i) {
        p.out[i] = {}, p.in[i] = {}, p.out[i].tables = p.in[i].tables = 19;
        static BYTE empty[8];
        for (int k = 0; k < 19; ++k)
            for (Table* t : {&p.out[i].table[k], &p.in[i].table[k]}) t->first = empty, t->stride = 8, t->slots = 1, t->live = [](const Table&, const BYTE*, int, uint64_t* key) { return *key = 0, false; };
        SetRideTableAt(&p.out[i], p.mine[i].ride, sizeof(RideMine), nullptr), SetRideTableAt(&p.in[i], p.his[1 - i].row, sizeof(RideRow), &p.his[1 - i]);
        if (p.wire) p.wire(p, i);
        p.way[i] = Courier{}, p.back[i] = Courier{};
        wired = wired && OpenTables(&p.out[i]) && OpenTables(&p.in[i]) && p.out[i].tables == (p.wire ? 41 : 39) && p.in[i].tables == p.out[i].tables && OpenCourier(&p.way[i]) && OpenCourier(&p.back[i]);
    }
    return wired;
}
static void VhLeads(VhPair& p, int i, const RidesIn& in) {
    static BYTE his[sizeof(RidesHis)], mine[sizeof(RidesMine)];
    memcpy(his, static_cast<const void*>(&g_his_rides), sizeof(his)), memcpy(mine, static_cast<const void*>(&g_my_rides), sizeof(mine));
    memcpy(static_cast<void*>(&g_his_rides), &p.his[i], sizeof(his)), memcpy(static_cast<void*>(&g_my_rides), &p.mine[i], sizeof(mine));
    RideLeadStep(in);
    memcpy(static_cast<void*>(&g_his_rides), his, sizeof(his)), memcpy(static_cast<void*>(&g_my_rides), mine, sizeof(mine));
}
static void VhRun(VhPair& p, int steps) {
    while (steps--) {
        p.now += g_echo.freq / 60, ++p.steps;
        for (int i = 0; i < 2; ++i) {
            VhUse(g_vh_world[i]), VhSwapLead(i);
            const int comes = p.steps > p.late ? p.past[1 - i][(p.steps - p.late) % 64] : -1;
            if (comes >= 0) p.shown[i] = comes;
            else if (p.shown[i] >= 0 && !RidesHold(p.his[i], p.shown[i], p.now)) p.shown[i] = -1;
            RidesIn in = {};
            in.tells = p.open, in.plays = p.open && p.plays[i], in.rests = p.open && !p.plays[i] && p.rests[i], in.area = static_cast<uint16_t>(p.area[i]), in.my_ride = p.rides[i], in.my_piece = p.rides[i] ? p.piece[i] : -1, in.now = p.now;
            memcpy(in.sam, p.sam[i], 24);
            if (comes >= 0 && p.rides[1 - i]) memcpy(p.shown_at[i], p.rides[1 - i] + 0xE8, 24), memcpy(p.shown_turn[i], p.rides[1 - i] + 0x100, 36);
            if (p.shown[i] >= 0) memcpy(in.copy_at[0], p.shown_at[i], 24), in.copy[in.copies++] = p.shown[i];
            for (int k = 0; p.rides[i] && k < kRideRows; ++k)
                if (p.his[i].stand[k].v == p.rides[i] && p.his[i].stand[k].state == kRideStands) in.his_ride = p.his[i].stand[k].number;
            if (p.shown[i] >= 0) memcpy(in.copy_turn[0], p.shown_turn[i], 36);
            in.mine = &p.mine[i], in.lends = p.open && !p.leaves[i];
            RidesTell(p.mine[i], in);
            if (g_rides.dead) RidesAllOut(p.his[i]);
            else RidesPlay(p.his[i], in), RidesLend(p.mine[i], p.his[i], in), VhLeads(p, i, in);
            if (p.more) p.more(p, i, in);
            p.past[i][(p.steps + 1) % 64] = p.rides[i] ? p.piece[i] : -1;
            VhStep(g_vh_world[i]);
            const VhCar* const c = VhHis(g_vh_world[i]);
            const bool covered = p.shown[i] >= 0 && RideCovered(p.shown[i]);
            const bool real = c && c->seen, copy = p.shown[i] >= 0 && !covered;
            p.none[i] += !real && !copy, p.both[i] += real && copy, p.led[i] += covered;
            VhSwapLead(i);
        }
        for (int i = 0; i < 2 && p.open; ++i) {
            SendTables(&p.out[i], &p.way[i]);
            static BYTE packet[4096];
            const int n = PutParcels(&p.way[i], p.now, g_echo.freq / 10, packet, sizeof(packet));
            if (PkAny() % 4) p.sound = GetParcels(&p.back[i], packet, n, false, true) >= 0 && p.sound;
            while (const Parcel* q = NextParcel(&p.back[i])) p.sound = TakeParcel(&p.in[i], q->data, q->bytes, 0) && p.sound, Opened(&p.back[i]);
            const int a = PutParcels(&p.back[i], p.now, g_echo.freq / 10, packet, sizeof(packet));
            GetParcels(&p.way[i], packet, a, true, false);
        }
    }
}
static bool VhStart(VhPair& p) {
    const auto wire = p.wire;
    const auto more = p.more;
    memset(static_cast<void*>(&p), 0, sizeof(p));
    for (VhGame& g : g_vh_world) VhFresh(g);
    for (RideLead& l : g_vh_lead) memcpy(static_cast<void*>(&l), &g_lead_ride, sizeof(l)), VhLeadGoes(l);
    p.now = 1000 * g_echo.freq, p.open = p.sound = p.plays[0] = p.plays[1] = true, p.area[0] = p.area[1] = 100, p.late = 8;
    for (int i = 0; i < 2; ++i) p.shown[i] = -1, p.piece[i] = 7, p.sam[i][0] = 5000, p.sam[i][1] = 5000 + i * 50;
    for (auto& row : p.past)
        for (int& x : row) x = -1;
    g_rides.dead = 0, p.wire = wire, p.more = more;
    return VhWire(p);
}

static void RidesRehearsal(BYTE* img) {
    const uint64_t fade[2] = {Rd<uint64_t>(img, 0x33AF800 + 0x1C8), Rd<uint64_t>(img, 0x33AB6B8 + 0x1C8)};
    const bool on_was = g_rides.on, two_was = g_two_pcs;
    Check(g_rides.on && g_rides.saved.written && g_rides.board.written && g_rides.cargo.written, "vehicles: the game's code is as it was read, and the three hooks are in");
    static NearPage page;
    bool off = page.Allocate(img, 0x10000000);
    const Rides was = g_rides;
    for (uint32_t at : {0x1F25CB0u, 0x1F25D82u, 0x1F5B3CDu, 0x1F68C68u, 0x1F68C73u, 0x1F6859Fu, 0x1F60F52u, 0x1F5BCF0u, 0x1F5BB39u, 0x1F5DE33u, 0x1F688CBu, kBoardCargo + 6}) {
        g_rides.saved.Disable(), g_rides.board.Disable(), g_rides.cargo.Disable();
        DWORD old;
        VirtualProtect(img + at, 1, PAGE_EXECUTE_READWRITE, &old), img[at] ^= 1;
        page.used = 0, g_rides.on = false, PrepareRides(page), off = off && !g_rides.on;
        img[at] ^= 1, VirtualProtect(img + at, 1, old, &old);
        g_rides = was, g_rides.saved.Enable(), g_rides.board.Enable(), g_rides.cargo.Enable();
    }
    Check(off, "vehicles: one byte that differs, and only this part stays off");

    VhIn(img);
    VhPair& p = g_vh_pair;
    bool wired = VhStart(p);
    Check(wired, "vehicles: the list has its number, 38, and the numbers before it that nobody uses do not stop the others");

    VhCar* const truck = VhNew(g_vh_world[0], 1, 1, 100);
    BYTE* const t = truck->b;
    VhPlace(t, 1000, 2000, 30, 0.7f), PutAt(t, 0x494, 0x1234), PutAt<uint16_t>(t, 0x49C, 0x4321), PutAt<uint16_t>(t, 0x49E, 5), Put(t, 0x608, U(g_vh_look[1]));
    PutAt(t, 0x910, 77.0f), PutAt(t, 0x91C, 0.25f), PutAt(t, 0x968, 333.0f), PutAt(t, 0xF1C, 0.5f), PutAt(t, 0xF14, 0.125f), PutAt(t, 0xF20, 0.25f), PutAt(t, 0xF24, 0.75f), PutAt(t, 0xF28, 0.0625f);
    Put(t, 0x320, 0xDEADBEEF12345678), Put(t, 0x618, 0xDEADBEEF12345678);
    p.rides[0] = t, VhRun(p, 60);
    const bool drives = !VhHis(g_vh_world[1]) && p.his[1].row[0].how == kRideDriven && p.his[1].row[0].piece == 7 && p.shown[1] == 7;
    Check(drives, "vehicles: while he drives, only his picture of it is here");
    p.rides[0] = nullptr, VhRun(p, 90);
    const VhCar* const c = VhHis(g_vh_world[1]);
    const BYTE* const v = c ? c->b : g_vh_world[1].car[0].b;
    float turned = 0;
    for (int i = 0; i < 9; ++i) turned += fabsf(Rd<float>(v, 0x100 + static_cast<size_t>(i) * 4) - Rd<float>(t, 0x100 + static_cast<size_t>(i) * 4)) + fabsf(Rd<float>(v, 0x818 + static_cast<size_t>(i) * 4) - Rd<float>(t, 0x100 + static_cast<size_t>(i) * 4));
    Check(c && c->seen && g_vh_world[1].made == 1 && !g_vh_world[1].wrong_order && Rd<double>(v, 0xE8) == 1000 && Rd<double>(v, 0xF0) == 2000 && Rd<double>(v, 0xF8) == 30 && turned < 1e-4f && fabs(Rd<double>(v, 0x800) - 1000) < 0.01,
          "vehicles: he got off, and one real one stands where his stands and as it stands (both places the game keeps)");
    Check(c && Rd<int>(v, 0x490) == 1 && Rd<int>(v, 0x494) == 0x1234 && Rd<uint16_t>(v, 0x49C) == 0x4321 && Rd<uint16_t>(v, 0x49E) == 5 && Rd<uint64_t>(v, 0x600) == U(g_vh_look[1]) && Rd<uint16_t>(v, 0x510) == 100 &&
              Rd<float>(v, 0x910) == 77 && fabsf(Rd<float>(v, 0x91C) - 0.25f) < 0.002f && Rd<float>(v, 0x968) == 333 && Rd<float>(v, 0xF1C) == 0.5f && Rd<float>(v, 0xF14) == 0.125f && Rd<float>(v, 0xF20) == 0.25f &&
              Rd<float>(v, 0xF24) == 0.75f && Rd<float>(v, 0xF28) == 0.0625f && !(v[0xF38] & 6),
          "vehicles: with its parts, colours, look, area, life, battery and wear, put there by the game's own reader");
    Check(c && Rd<int>(v, 0x498) == 4 && !Rd<uint64_t>(v, 0x720) && !Rd<uint64_t>(v, 0x1070) && Rd<uint64_t>(v, 0x320) != 0xDEADBEEF12345678 && (Rd<uint32_t>(v, 0x4EC) & 0x80), "vehicles: it is nobody's: owner kind 4, no user, no name of his; and the game believes the servers know it");
    bool shut = c != nullptr;
    for (int i = 0; i < 40; ++i) VhRun(p, 1), shut = shut && !c->cargo[0xBC];
    Check(shut && (v[0x500] & 1), "vehicles: no cargo can be put on it, in any step");

    {
        auto* const ask = reinterpret_cast<bool (*)(BYTE*)>(img + kRideSaved);
        auto* const asks_itself = reinterpret_cast<bool (*)(const BYTE*)>(g_rides.saved.call_original);
        VhCar* const x = VhNew(g_vh_world[0], 1, 0, 100);
        bool says[6];
        for (int k = 0; k < 6; ++k) PutAt(x->b, 0x498, k), says[k] = ask(x->b);
        PutAt(x->b, 0x498, 2), PutAt(x->b, 0x4EC, 0x40);
        const bool loaded = ask(x->b);
        g_his_rides.stand[2].v = const_cast<BYTE*>(v);
        const LONG kept = g_rides.no_save;
        const bool his_own = asks_itself(v), his = ask(const_cast<BYTE*>(v)), counted = g_rides.no_save == kept + 1;
        Check(says[0] && says[1] && !says[2] && says[3] && !says[4] && !says[5] && loaded && !his_own && !his && counted, "vehicles: the game itself keeps owner kind 4 out of the save, and our hook does it once more; mine are asked as ever");
        static int boarded, off_again;
        const auto real = +[](BYTE*, void* rider, uint8_t on, void* driver, uint8_t keep) { boarded += on && rider && driver && keep == 3, off_again += !on; return true; };
        void* const way = g_rides.board.call_original;
        g_rides.board.call_original = reinterpret_cast<void*>(real);
        auto* const board = reinterpret_cast<bool (*)(BYTE*, void*, uint8_t, void*, uint8_t)>(img + kRideBoard);
        BYTE some[8];
        const bool no = !board(const_cast<BYTE*>(v), some, 1, some, 3) && !boarded, out = board(const_cast<BYTE*>(v), some, 0, some, 3) && off_again == 1, mine = board(t, some, 1, some, 3) && boarded == 1;
        g_rides.board.call_original = way;
        g_his_rides.stand[2].v = nullptr;
        Check(no && out && mine && g_rides.no_board > 0, "vehicles: nobody gets into his, out of it always, and into my own as ever");
        x->going = 1;
    }

    VhPlace(t, 1010, 2000, 30), VhRun(p, 120);
    const VhCar* c2 = VhHis(g_vh_world[1]);
    const bool same_one = c2 == c && g_vh_world[1].made == 1;
    g_lead_ride.on = false, VhPlace(t, 1020, 2000, 30), VhRun(p, 120);
    const VhCar* const c3 = VhHis(g_vh_world[1]);
    const bool anew = c3 && VhKind(g_vh_world[1], 4) == 1 && Rd<double>(c3->b, 0xE8) == 1020 && g_vh_world[1].made == 2;
    g_lead_ride.on = true, VhPlace(t, 1010, 2000, 30), VhRun(p, 120), c2 = VhHis(g_vh_world[1]);
    Check(c2 && VhKind(g_vh_world[1], 4) == 1 && Rd<double>(c2->b, 0xE8) == 1010 && same_one && anew && g_vh_world[1].made == 2, "vehicles: his was carried ten metres off: it stands there here too, once");
    SetBits(t, 0x4E8, 0x20), VhRun(p, 60);
    const bool garage = !VhKind(g_vh_world[1], 4);
    SetBits(t, 0x4E8, 0, 0x20), VhRun(p, 90);
    const bool back = VhKind(g_vh_world[1], 4) == 1;
    VhGone(*truck), VhRun(p, 60);
    Check(garage && back && !VhKind(g_vh_world[1], 4) && !p.mine[0].ride[0].row.number && !p.his[1].row[0].number, "vehicles: in his garage it is not here, out again it is, and what is destroyed there goes here");

    wired = VhStart(p);
    VhCar* const bike = VhNew(g_vh_world[0], 2, 2, 100);
    VhPlace(bike->b, 900, 900, 10), p.rides[0] = bike->b, VhRun(p, 30), p.rides[0] = nullptr, VhRun(p, 90);
    const bool stands = VhKind(g_vh_world[1], 4) == 1;
    int soon = 0;
    for (int n = 0; n < 5; ++n) {
        for (VhCar& x : g_vh_world[1].car)
            if (x.used) PutAt(x.b, 0x910, 0.0f);
        VhRun(p, 60), soon += VhKind(g_vh_world[1], 4), VhRun(p, 660);
    }
    Check(wired && stands && !soon && g_vh_world[1].made == kRideTries && p.his[1].lost == kRideTries, "vehicles: one that is destroyed only here comes back after ten seconds, and not for ever");

    VhStart(p);
    VhCar* const special = VhNew(g_vh_world[0], 1, 3, 100);
    p.rides[0] = special->b, VhRun(p, 30), p.rides[0] = nullptr, VhRun(p, 60);
    const bool nothing = !g_vh_world[1].made && p.mine[0].special == 1 && !p.mine[0].numbers;
    static VhCar* ten[18];
    for (int i = 0; i < 18; ++i) ten[i] = VhNew(g_vh_world[0], 1 + i % 2, 0, 100), VhPlace(ten[i]->b, 100 + i * 20, 0, 0), p.rides[0] = ten[i]->b, p.piece[0] = 20 + i, VhRun(p, 20), p.rides[0] = nullptr, VhRun(p, 60);
    VhRun(p, 60);
    bool newest = true;
    for (int i = 0; i < 18; ++i) {
        bool there = false;
        for (const VhCar& x : g_vh_world[1].car) there = there || (x.used && !x.going && Rd<double>(x.b, 0xE8) == 100 + i * 20);
        newest = newest && there == (i >= 2);
    }
    Check(nothing, "vehicles: a story vehicle is not told");
    Check(newest && VhKind(g_vh_world[1], 4) == 16 && p.mine[0].pushed_out == 2, "vehicles: the last sixteen he rode stand here, the oldest go");
    VhCar* const his_truck = VhNew(g_vh_world[1], 1, 1, 100);
    VhPlace(his_truck->b, 3000, 3000, 5), p.rides[1] = his_truck->b, VhRun(p, 30), p.rides[1] = nullptr, VhRun(p, 90);
    Check(VhKind(g_vh_world[0], 4) == 1 && VhKind(g_vh_world[1], 4) == 16 && p.his[0].before >= 1 && p.his[0].after == p.his[0].before && !g_vh_world[0].wrong_order, "vehicles: each PC shows the other's, and its own are as many as before");
    p.area[1] = 200, VhRun(p, 20);
    const bool elsewhere = !VhKind(g_vh_world[1], 4);
    p.area[1] = 100, VhRun(p, 90);
    const bool again = VhKind(g_vh_world[1], 4) == 16;
    p.plays[1] = false, VhRun(p, 2);
    const bool left = !VhKind(g_vh_world[1], 4) && !RidesHere(p.his[1]) && VhKind(g_vh_world[1], 1) == 1;
    p.plays[1] = true, VhRun(p, 90);
    const int made_before = p.his[1].made, taken_before = p.his[1].taken;
    p.plays[1] = false, p.rests[1] = true, VhRun(p, 600);
    const bool stays = VhKind(g_vh_world[1], 4) == 16 && RidesHere(p.his[1]) == 16;
    p.plays[1] = true, VhRun(p, 90);
    Check(stays && p.his[1].made == made_before && p.his[1].taken == taken_before && VhKind(g_vh_world[1], 4) == 16, "vehicles: this player is in a scene or dies: the parked ones stay where they are, and none is made anew");
    p.plays[1] = false, p.area[1] = 200, VhRun(p, 5);
    const bool moved_on = !VhKind(g_vh_world[1], 4);
    p.area[1] = 100, p.rests[1] = false, p.plays[1] = true, VhRun(p, 90), p.plays[1] = false, p.rests[1] = true, VhRun(p, 5), p.open = false, VhRun(p, 5);
    Check(moved_on && !VhKind(g_vh_world[1], 4), "vehicles: but in another area, or when the line is lost meanwhile, they go");
    p.open = true, p.rests[1] = false, VhMeet(p);
    p.plays[1] = true, VhRun(p, 90), VhMeet(p), p.open = false, VhRun(p, 20);
    Check(elsewhere && again && left, "vehicles: in another area and when this player leaves the game they are all gone two steps later, and mine is still there");
    Check(!VhKind(g_vh_world[1], 4) && !VhKind(g_vh_world[0], 4) && p.sound, "vehicles: the line is lost: none of his is left on either side");
    bool clean = true;
    for (const VhGame& g : g_vh_world) clean = clean && !g.taken_twice && !g.taken_with_rider && !g.wrong_order && g.faded == g.taken;
    Check(clean, "vehicles: each was taken out once and the way the game does it");

    VhStart(p);
    for (int i = 0; i < 14; ++i) VhPlace(VhNew(g_vh_world[1], 2, 1, 100)->b, 50 * i, 700, 0);
    VhCar* const one = VhNew(g_vh_world[0], 2, 1, 100);
    VhPlace(one->b, 900, 900, 10), p.rides[0] = one->b, VhRun(p, 30), p.rides[0] = nullptr, VhRun(p, 90);
    const bool full = !g_vh_world[1].made && p.his[1].no_room > 0;
    g_vh_world[1].car[3].going = 1, VhRun(p, 90);
    Check(full && g_vh_world[1].made == 1, "vehicles: where the game has no room for another, none is asked for until it has");
    VhStart(p);
    VhCar* const on_me = VhNew(g_vh_world[0], 1, 1, 100);
    VhPlace(on_me->b, 900, 900, 10, 0.3f), p.sam[1][0] = 900.5, p.sam[1][1] = 901, p.sam[1][2] = 10;
    p.rides[0] = on_me->b, VhRun(p, 30), p.rides[0] = nullptr, VhRun(p, 120);
    const bool waits = !g_vh_world[1].made && p.his[1].waited == 1;
    p.sam[1][0] = 905, VhRun(p, 60);
    Check(waits && g_vh_world[1].made == 1, "vehicles: it is not made on top of my Sam, but as soon as he is out of the way");
    int in_way[4] = {};
    bool then[2] = {};
    for (int k = 0; k < 4; ++k) {
        VhStart(p);
        VhCar *const parks = VhNew(g_vh_world[0], 1, k == 1 ? 0 : 1, 100), *const mine = VhNew(g_vh_world[1], 1, k == 1 ? 0 : 1, 100);
        VhPlace(parks->b, 900, 900, 10);
        if (k == 0) VhPlace(mine->b, 903.5, 900, 10, 1.5707963f);
        if (k == 1) VhPlace(mine->b, 900, 899, 10);
        if (k == 2) VhPlace(mine->b, 903.9, 903.9, 10, 0.7853982f);
        if (k == 3) VhPlace(mine->b, 900, 900, 20);
        p.rides[0] = parks->b, VhRun(p, 30), p.rides[0] = nullptr, VhRun(p, 120);
        in_way[k] = g_vh_world[1].made * 10 + p.his[1].blocked;
        if (k < 2) VhPlace(mine->b, 950, 900, 10), VhRun(p, 60), then[k] = g_vh_world[1].made == 1 && VhKind(g_vh_world[1], 4) == 1;
    }
    if (in_way[0] != 1 || in_way[1] != 1 || in_way[2] != 10 || in_way[3] != 10) printf("      (%d %d %d %d)\n", in_way[0], in_way[1], in_way[2], in_way[3]);
    Check(in_way[0] == 1 && in_way[1] == 1 && then[0] && then[1], "vehicles: it is not made inside a vehicle of mine, nor inside my copy of the same one, but as soon as that is gone");
    Check(in_way[2] == 10 && in_way[3] == 10, "vehicles: one of mine close beside it, or far above, does not hold it up");
    VhStart(p);
    VhCar* const pushed = VhNew(g_vh_world[0], 1, 1, 100);
    VhPlace(pushed->b, 900, 900, 10), p.rides[0] = pushed->b, VhRun(p, 30), p.rides[0] = nullptr, VhRun(p, 90);
    const auto moves = [&](double x, double z, float turn, int steps) {
        if (const VhCar* const it = VhHis(g_vh_world[1])) VhPlace(const_cast<BYTE*>(it->b), x, 900, z, turn);
        VhRun(p, steps);
        const VhCar* const now = VhHis(g_vh_world[1]);
        return now ? Rd<double>(now->b, 0xE8) : -1;
    };
    const bool little = moves(900.3, 10, 0, 200) == 900.3 && g_vh_world[1].made == 1, moment = moves(902, 10, 0, 30) == 902, put_back = moves(902, 10, 0, 150) == 900 && g_vh_world[1].made == 2;
    VhCar* const pusher = VhNew(g_vh_world[1], 1, 1, 100);
    VhPlace(pusher->b, 899, 900, 10);
    const bool no_room = moves(902, 10, 0, 300) == 902 && g_vh_world[1].made == 2;
    VhPlace(pusher->b, 800, 900, 10), VhRun(p, 150);
    const bool room = g_vh_world[1].made == 3 && Rd<double>(VhHis(g_vh_world[1])->b, 0xE8) == 900, over = moves(900, 10, 0.6f, 150) == 900 && g_vh_world[1].made == 4;
    for (int n = 0; n < 5; ++n) moves(900, 3, 0, 150);
    const bool enough = g_vh_world[1].made == 4 && VhKind(g_vh_world[1], 4) == 1;
    moves(900, 10, 0, 31 * 60);
    const bool later = moves(902, 10, 0, 150) == 900 && g_vh_world[1].made == 5;
    if (!little || !moment || !put_back || !no_room || !room || !over || !enough || !later) printf("      (%d %d %d %d %d %d %d %d made %d)\n", little, moment, put_back, no_room, room, over, enough, later, g_vh_world[1].made);
    Check(little && moment && put_back && over, "vehicles: one that is pushed or turned here is put back where his stands, after a moment");
    Check(no_room && room, "vehicles: not while my own stands in that place; till then it stays where it was pushed");
    Check(enough && later, "vehicles: three times at the most where it cannot stay; after half a minute in its place it counts anew");
    VhStart(p);
    VhCar* const slow = VhNew(g_vh_world[0], 1, 1, 100);
    VhPlace(slow->b, 900, 900, 10), g_vh_world[1].far_off = true, p.rides[0] = slow->b, VhRun(p, 30), p.rides[0] = nullptr;
    int cut = 0;
    for (int n = 0; n < 6; ++n) p.plays[1] = true, VhRun(p, 100), cut += p.his[1].stand[0].state == kRideComes, p.plays[1] = false, VhRun(p, 10);
    p.plays[1] = true, g_vh_world[1].far_off = false, VhRun(p, 120);
    Check(cut == 6 && VhKind(g_vh_world[1], 4) == 1 && p.his[1].stand[0].state == kRideStands, "vehicles: six scenes, each while it was still coming, and it stands all the same");
    VhStart(p), g_vh_world[1].other_kind = 1;
    VhCar* const odd = VhNew(g_vh_world[0], 1, 1, 100);
    VhPlace(odd->b, 900, 900, 10), p.rides[0] = odd->b, VhRun(p, 30), p.rides[0] = nullptr, VhRun(p, 90);
    Check(g_vh_world[1].made == 1 && g_vh_world[1].taken == 1 && !VhKind(g_vh_world[1], 1) && g_rides.dead, "vehicles: one that came as my own is taken out at once, and no more are asked for");
    g_rides.dead = 0;
    VhStart(p), g_vh_world[1].refuses = true;
    VhCar* const never = VhNew(g_vh_world[0], 1, 1, 100);
    VhPlace(never->b, 900, 900, 10), p.rides[0] = never->b, VhRun(p, 30), p.rides[0] = nullptr, VhRun(p, 600);
    Check(g_vh_world[1].made == kRideTries && p.his[1].no_recipe == kRideTries && !g_rides.dead, "vehicles: one the game does not make is asked for three times");
    g_vh_world[1].refuses = false;

    {
        RideRow good = {};
        ReadRide(never->b, &good), good.number = 3, good.serial = 2, good.how = kRideParked;
        int refused = 0, wrong = 0;
        const auto bad = [&](auto change) { RideRow r = good; change(r), ++wrong, refused += !GoodRide(r); };
        const float nan = nanf("");
        bad([](RideRow& r) { r.number = 0; }), bad([](RideRow& r) { r.type = 4; }), bad([](RideRow& r) { r.type = 0; }), bad([](RideRow& r) { r.how = 3; }), bad([](RideRow& r) { r.area = 0xFFFF; });
        bad([&](RideRow& r) { r.life = nan; }), bad([](RideRow& r) { r.life = 0; }), bad([](RideRow& r) { r.life = 70000; }), bad([](RideRow& r) { r.whole = 1.5f; }), bad([&](RideRow& r) { r.battery = -1; });
        bad([&](RideRow& r) { r.wear[4] = nan; }), bad([](RideRow& r) { r.place[1] = 1e9; }), bad([](RideRow& r) { r.turn[0] = 3; }), bad([&](RideRow& r) { r.turn[8] = nan; }), bad([](RideRow& r) { r.size[2] = 50; });
        bad([](RideRow& r) { r.look = 300; }), bad([](RideRow& r) { r.colour = 0x10000; }), bad([](RideRow& r) { r.turn[0] = 0, r.turn[1] = 1; });
        Check(GoodRide(good) && refused == wrong, "vehicles: rows that make no sense are refused");
    }
    VhUse(g_vh_world[1]);
    VhFresh(g_vh_world[1]);
    VhCar* const mine_here = VhNew(g_vh_world[1], 1, kRideKind, 100);
    g_his_rides.stand[0].v = mine_here->b, g_his_rides.stand[0].state = kRideStands, SetWeak(&g_his_rides.stand[0].weak, mine_here->b);
    g_two_pcs = false, g_rides.dead = 1, g_rides.tidied = false, RidesStep(true);
    const bool tidy = g_vh_world[1].taken == 1 && mine_here->going;
    RidesStep(true);
    Check(tidy && g_vh_world[1].taken == 1 && RidesStandStill(), "vehicles: after a fault what stands is taken out, once");
    VhStep(g_vh_world[1]);
    g_his_rides = {}, g_rides.dead = 0, g_rides.tidied = false;
    {
        VhFresh(g_vh_world[1]);
        static BYTE sam[0x6000], area[0x100];
        static Line line;
        line.state = LineState::Open, line.ready = true;
        auto* const play_was = g_net.play;
        void *const sam_was = g_echo.sam_entity, *const model_was = g_echo.sam_model, *const area_was = Global(kAreaCoordinator);
        const bool open_was = g_pair.open;
        const LONG64 bits_was = g_echo.s.bits0;
        const LeavePhase phase_was = g_leave.phase;
        static Piece piece_was;
        memcpy(static_cast<void*>(&piece_was), &g_my_piece[3], sizeof(Piece));
        VhCar* const truck_here = VhNew(g_vh_world[1], 1, 1, 100);
        VhPlace(truck_here->b, 100, 100, 5), PutD(sam, 0xE8, 100), PutD(sam, 0xF0, 100), PutD(sam, 0xF8, 5), Put(sam, 0x80, U(truck_here->b));
        area[0xA8] = 1, PutAt<uint16_t>(area, 0x50, 100), SetGlobal(kAreaCoordinator, area);
        g_net.play = &line, g_pair.open = true, g_two_pcs = true, g_echo.sam_entity = g_echo.sam_model = sam, g_echo.s.bits0 = 0xA00000000, g_leave.phase = LeavePhase::Idle;
        g_my_piece[3].used = true, g_my_piece[3].ride = 1, g_my_piece[3].source = truck_here->b, g_my_piece[3].id = 4711;
        RideRow& r = g_his_rides.row[0];
        ReadRide(never->b, &r), PutAt(reinterpret_cast<BYTE*>(&r), offsetof(RideRow, life), 100.0f);
        r.type = 1, r.whole = 1, r.area = 100, r.number = r.serial = 1, r.how = kRideParked, r.place[0] = 500, r.place[1] = 500, r.place[2] = 5;
        for (int i = 0; i < 9; ++i) r.turn[i] = i % 4 ? 0.0f : 1.0f;
        const float size[4] = {-1.25f, -3, 1.25f, 3};
        memcpy(r.size, size, 16);
        const LONG64 ahead_was = g_time_ahead;
        const auto steps = [](int n) { while (n--) g_time_ahead += g_echo.freq / 60, RidesStep(true), VhStep(g_vh_world[1]); };
        steps(20);
        const RideRow& me = g_my_rides.ride[0].row;
        const bool told = me.number == 1 && me.how == kRideDriven && me.piece == 4711 && me.type == 1;
        const bool stands_here = VhKind(g_vh_world[1], 4) == 1 && VhHis(g_vh_world[1])->seen && RidesStandStill();
        area[0x30] = 1, steps(3);
        const bool changes_area = !VhKind(g_vh_world[1], 4);
        area[0x30] = 0, steps(90);
        bool there_again = VhKind(g_vh_world[1], 4) == 1;
        g_leave.phase = LeavePhase::Clear, steps(3);
        const bool leaves = !VhKind(g_vh_world[1], 4) && !RidesStandStill() && VhKind(g_vh_world[1], 1) == 1;
        g_leave.phase = LeavePhase::Idle, steps(90), there_again = there_again && VhKind(g_vh_world[1], 4) == 1, line.state = LineState::Closed, steps(3);
        const bool closed = !VhKind(g_vh_world[1], 4);
        line.state = LineState::Open, steps(90), there_again = there_again && VhKind(g_vh_world[1], 4) == 1, RidesStep(false), VhStep(g_vh_world[1]);
        const bool no_world = !VhKind(g_vh_world[1], 4);
        if (!told || !stands_here || !changes_area || !there_again || !leaves || !closed || !no_world || g_rides.dead) printf("      (%d %d %d %d %d %d %d dead %ld)\n", told, stands_here, changes_area, there_again, leaves, closed, no_world, g_rides.dead);
        Check(told, "vehicles: the step tells what my Sam rides, with the number of its picture");
        Check(stands_here && changes_area && there_again, "vehicles: the step makes his in my area, and none while the area changes");
        Check(leaves && closed && no_world && !g_rides.dead, "vehicles: the step takes his out when I disconnect, when the line closes and when my world goes; mine stays");
        {
            BYTE* const kept_ride = Rd<BYTE*>(sam, 0x80);
            BYTE* const lifted_truck = truck_here->b;
            BYTE* found[4] = {};
            Put(sam, 0x80, 0), Put(lifted_truck, 0x98, 0x8000002), g_my_rides = {};
            double at[3];
            memcpy(at, lifted_truck + 0xE8, 24);
            double me_was[3];
            memcpy(me_was, sam + 0xE8, 24), memcpy(sam + 0xE8, at, 24), PutD(sam, 0xE8, at[0] + 10);
            const BYTE* const garage_list = Global(kRideManager);
            const bool seen = RidesInScene(g_my_rides, garage_list, sam, found, 4) == 1 && found[0] == lifted_truck;
            RideShown(lifted_truck, 4712, Clock());
            const RideMine& row = g_my_rides.ride[0];
            const bool told_so = row.v == lifted_truck && row.row.how == kRideDriven && row.row.piece == 4712 && row.row.number == 1;
            RideShown(lifted_truck, 4712, Clock());
            const bool once = g_my_rides.numbers == 1;
            g_my_rides.ride[0].row.how = kRideParked, memcpy(g_my_rides.ride[0].row.place, at, 24);
            const bool has_it = RidesInScene(g_my_rides, garage_list, sam, found, 4) == 0;
            g_my_rides.ride[0].row.place[2] += 1;
            const bool lifted = RidesInScene(g_my_rides, garage_list, sam, found, 4) == 1;
            Put(lifted_truck, 0x98, 0x8000006);
            const bool hidden = RidesInScene(g_my_rides, garage_list, sam, found, 4) == 0;
            Put(lifted_truck, 0x98, 0x8000002), PutD(sam, 0xE8, at[0] + 60);
            const bool far_away = RidesInScene(g_my_rides, garage_list, sam, found, 4) == 0;
            Check(seen && told_so && once, "vehicles: in a scene a truck of mine that nobody rides is found and told with its picture, once");
            Check(has_it && lifted && hidden && far_away, "vehicles: in a scene not one that he already has where it stands, but as soon as a lift moves it; not a hidden one, not one far away");
            memcpy(sam + 0xE8, me_was, 24), Put(sam, 0x80, U(kept_ride));
        }
        VhGone(*truck_here), g_his_rides = {}, g_my_rides = {};
        memcpy(static_cast<void*>(&g_my_piece[3]), &piece_was, sizeof(Piece));
        SetGlobal(kAreaCoordinator, area_was), g_net.play = play_was, g_pair.open = open_was, g_echo.sam_entity = sam_was, g_echo.sam_model = model_was, g_echo.s.bits0 = bits_was, g_leave.phase = phase_was, g_two_pcs = false, g_time_ahead = ahead_was;
        VhFresh(g_vh_world[1]);
    }
    RidesStep(true);
    Check(!g_vh_world[1].made && !g_my_rides.numbers, "vehicles: alone nothing is told and nothing is made");
    g_two_pcs = two_was, g_rides.on = on_was;
    VhOut(img, fade);
}
