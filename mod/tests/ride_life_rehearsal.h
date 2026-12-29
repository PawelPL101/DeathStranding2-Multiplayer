#pragma once

struct LfPair {
    BlowsMine mine[2];
    HisBlows his[2];
    RideLife life[2];
};
static LfPair g_lf;
static void LfWire(VhPair& p, int i) {
    SetBlowTableAt(&p.out[i], g_lf.mine[i].row, nullptr), SetBlowTableAt(&p.in[i], g_lf.his[1 - i].row, &g_lf.his[1 - i]);
    static SeatRow none[4];
    SetSeatTableAt(&p.out[i], &none[i], nullptr), SetSeatTableAt(&p.in[i], &none[2 + i], nullptr);
}
static void LfStep(VhPair& p, int i, const RidesIn& in) {
    BlowsTell(g_lf.mine[i], p.his[i], p.now), BlowsPlay(g_lf.life[i], g_lf.his[i], p.mine[i], in.my_ride), RideLivesAs(p.his[i]);
}
static BYTE* LfHis(VhPair& p, int i, int* slot) {
    for (int k = 0; k < kRideRows; ++k)
        if (p.his[i].stand[k].state == kRideStands) return *slot = k, p.his[i].stand[k].v;
    return *slot = -1, nullptr;
}
static void LfNote(BYTE* v, float amount, int serial, uint64_t sort = 0) {
    PutAt(v, 0x8B0 + 0x18, amount), PutAt(v, 0x8B0 + 0x20, serial), Put(v, 0x8B0 + 0x10, sort), PutAt<uint16_t>(v, 0x950, static_cast<uint16_t>(Rd<uint16_t>(v, 0x950) | 2));
}
static void LfHit(VhPair& p, int i, float amount, int serial, uint64_t sort = 0) {
    int slot;
    BYTE* const v = LfHis(p, i, &slot);
    if (!v) return;
    LfNote(v, amount, serial, sort), TakeBlow(g_lf.mine[i], slot, v + 0x8B0, p.now);
}
static float LfLife(const BYTE* v) { return v ? Rd<float>(v, 0x910) : -1; }

static BYTE g_lf_attack[0x40], *g_lf_who, g_lf_enemy[0x400];
static int g_lf_worked;
static BYTE* LfAttack(BYTE*) { return g_lf_attack; }
static BYTE* LfEntity(void*, const uint64_t* id) { return *id == 77 ? g_lf_who : nullptr; }
static bool LfGame(BYTE* part, BYTE*, BYTE* v, BYTE* again) { return ++g_lf_worked, LfNote(v, 12, 900 + g_lf_worked), part == v + 0x8B0 && again == v; }

static void RideLifeRehearsal(BYTE* img) {
    const uint64_t fade[2] = {Rd<uint64_t>(img, 0x33AF800 + 0x1C8), Rd<uint64_t>(img, 0x33AB6B8 + 0x1C8)};
    Check(g_ride_life.on && g_ride_life.hit.written, "vehicle hits: the game's code is as it was read, and the hook is in");
    static NearPage page;
    bool off = page.Allocate(img, 0x10000000);
    for (uint32_t at : {0x1F24775u, 0x1F2478Fu, 0x1F247BBu, 0xABEFE3u, 0x1F23C60u, 0x1F23861u, 0x1F2517Du, 0x1F249E3u, 0x1F25121u, 0x1F2519Bu, 0x1F25557u, 0x1F238F4u, 0x1F23991u}) {
        g_ride_life.hit.Disable();
        static RideLife was;
        memcpy(static_cast<void*>(&was), &g_ride_life, sizeof(was));
        DWORD old;
        VirtualProtect(img + at, 1, PAGE_EXECUTE_READWRITE, &old), img[at] ^= 1;
        page.used = 0, g_ride_life.on = true, PrepareRideLife(page), off = off && !g_ride_life.on;
        img[at] ^= 1, VirtualProtect(img + at, 1, old, &old);
        memcpy(static_cast<void*>(&g_ride_life), &was, sizeof(was)), g_ride_life.hit.Enable();
    }
    Check(off, "vehicle hits: one byte that differs, and only this part stays off");

    VhIn(img);
    VhPair& p = g_vh_pair;
    p.wire = &LfWire, p.more = &LfStep, g_lf = {};
    const bool wired = VhStart(p);
    Check(wired, "vehicle hits: the list has its number, 39");
    VhCar* const truck = VhNew(g_vh_world[0], 1, 1, 100);
    BYTE* const t = truck->b;
    VhPlace(t, 1000, 2000, 30), PutAt(t, 0x910, 80.0f);
    p.rides[0] = t, VhRun(p, 60), p.rides[0] = nullptr, VhRun(p, 90);
    int slot;
    BYTE* const v = LfHis(p, 1, &slot);
    LfHit(p, 1, 10, 501);
    const bool here_not = LfLife(v) == 80 && !(Rd<uint16_t>(v, 0x950) & 6);
    VhRun(p, 90);
    Check(v && here_not && LfLife(t) == 70 && LfLife(v) == 70, "vehicle hits: my hit on his is taken off on his PC, and then the one here is as whole as his");
    for (int i = 0; i < 6; ++i) LfHit(p, 1, 3, 510 + i), VhRun(p, 7);
    VhRun(p, 90);
    Check(LfLife(t) == 52 && LfLife(v) == 52 && g_lf.mine[1].hits == 7, "vehicle hits: six in a row count six times, though packets are lost");
    LfHit(p, 1, 5, 520), LfHit(p, 1, 5, 520), VhRun(p, 2), LfHit(p, 1, 5, 521), VhRun(p, 12), LfHit(p, 1, 5, 520), VhRun(p, 90);
    for (int more = 0; more < 10 && LfLife(v) != 47; ++more) VhRun(p, 30);
    Check(LfLife(t) == 47 && LfLife(v) == 47 && g_lf.mine[1].again == 3, "vehicle hits: the same attack again, or one too soon after it, does not count, as in the game");
    VhMeet(p), VhRun(p, 90);
    Check(LfLife(t) == 47 && LfLife(v) == 47, "vehicle hits: after the line was made anew nothing is taken off twice");
    const int made = g_vh_world[1].made;
    PutAt(t, 0x968, 123.0f), PutAt(t, 0xF20, 0.375f), PutAt(t, 0x91C, 0.5f), v[0xF38] = 0, VhRun(p, 90);
    Check(Rd<float>(v, 0x968) == 123 && Rd<float>(v, 0xF20) == 0.375f && Rd<float>(v, 0x91C) == 0.5f && !(v[0xF38] & 6) && g_vh_world[1].made == made, "vehicle hits: battery and wear are told too, and the same one goes on standing");
    PutAt(t, 0x910, 100.0f), VhRun(p, 90);
    const bool mended = LfLife(v) == 100;
    PutAt(v, 0x910, 3.0f), PutAt(v, 0x968, 1.0f), VhRun(p, 2);
    Check(mended && LfLife(v) == 100 && Rd<float>(v, 0x968) == 123 && LfLife(t) == 100, "vehicle hits: he mends his, and it is whole here too; what happens to it here by itself does not last and is not told");

    Put(t, 0x4B0, 5), LfHit(p, 1, 20, 530), VhRun(p, 60);
    const bool sat = LfLife(t) == 100 && g_lf.life[0].ridden == 1;
    Put(t, 0x4B0, ~0ull), VhRun(p, 60);
    Check(sat && LfLife(t) == 100, "vehicle hits: nothing is taken off it with somebody in it, and not afterwards either");
    p.rides[0] = t, LfHit(p, 1, 20, 531), VhRun(p, 40), p.rides[0] = nullptr, VhRun(p, 90);
    Check(LfLife(t) == 100 && g_lf.life[0].ridden == 2, "vehicle hits: nor when he just got on, and his game does not name him yet");
    LfHit(p, 1, 40000, 540), VhRun(p, 60);
    BYTE* const v2 = LfHis(p, 1, &slot);
    const bool left = LfLife(t) == kBlowLeaves && LfLife(v2) == kBlowLeaves;
    LfHit(p, 1, 50, 541), VhRun(p, 60);
    Check(left && LfLife(t) == kBlowLeaves && !truck->going && g_lf.life[0].spared == 2, "vehicle hits: mine never wreck his");
    PutAt(t, 0x910, 90.0f), VhRun(p, 60);
    struct LfHold { BYTE* v; HANDLE in, out; } hold = {t, CreateEventW(nullptr, TRUE, FALSE, nullptr), CreateEventW(nullptr, TRUE, FALSE, nullptr)};
    const HANDLE other = CreateThread(nullptr, 0, [](void* a) -> DWORD {
        LfHold& h = *static_cast<LfHold*>(a);
        EnterCriticalSection(reinterpret_cast<CRITICAL_SECTION*>(h.v + 0x2A8)), SetEvent(h.in), WaitForSingleObject(h.out, 20000);
        return LeaveCriticalSection(reinterpret_cast<CRITICAL_SECTION*>(h.v + 0x2A8)), 0u;
    }, &hold, 0, nullptr);
    WaitForSingleObject(hold.in, 20000);
    LfHit(p, 1, 10, 550), VhRun(p, 60);
    const bool waits = LfLife(t) == 90 && g_lf.life[0].busy > 0;
    SetEvent(hold.out), WaitForSingleObject(other, 20000), CloseHandle(other), CloseHandle(hold.in), CloseHandle(hold.out);
    VhRun(p, 60);
    Check(waits && LfLife(t) == 80, "vehicle hits: while the game works on it nothing is written into it, but in a later step");
    ForgetTables(&p.out[1], false), g_lf.mine[1] = {}, g_lf.mine[1].run = 5000;
    LfHit(p, 1, 4, 560), VhRun(p, 60);
    Check(LfLife(t) == 76, "vehicle hits: after another start of this game the sums begin anew, and count");
    LfHit(p, 1, 6, 570), VhRun(p, 1), VhPlace(t, 1015, 2000, 30), VhRun(p, 200);
    Check(LfLife(t) == 70 && LfLife(LfHis(p, 1, &slot)) == 70, "vehicle hits: one that is carried off meanwhile does not lose the hit");
    static BYTE all[0x400];
    void* const all_was = Global(kGameState);
    SetGlobal(kGameState, all);
    bool kept[4], came[4];
    for (int k = 0; k < 4; ++k) {
        PutAt(t, 0x910, 90.0f), VhRun(p, 60);
        if (k == 0) all[0x160] = 0x44;
        if (k == 1) PutAt(t, 0x93C, 1.5f);
        if (k == 2) t[0x950] |= 1;
        LfHit(p, 1, 10, 580 + k);
        for (int n = 0; n < 60; ++n) {
            if (k == 3) SetBits(t, 0x4E8, 4);
            VhRun(p, 1);
        }
        kept[k] = LfLife(t) == 90, all[0x160] = 4, t[0x950] &= 0xFE, VhRun(p, 90), came[k] = LfLife(t) == 80;
    }
    SetGlobal(kGameState, all_was);
    if (!came[0] || !came[1] || !came[2] || !came[3]) printf("      (%d %d %d %d)\n", came[0], came[1], came[2], came[3]);
    Check(kept[0] && kept[1] && kept[2] && kept[3] && came[0] && came[1] && came[2] && came[3] && g_lf.life[0].passed > 0, "vehicle hits: while his game takes nothing off vehicles the hit waits, and is not lost");
    PutAt(t, 0x910, 90.0f), VhRun(p, 60);
    for (int n = 0; n < 4; ++n) LfHit(p, 1, 2, 590 + n, 0x10);
    VhRun(p, 60);
    const bool quick = LfLife(t) == 82;
    LfHit(p, 1, 2, 600), LfHit(p, 1, 2, 601, 0x10), VhRun(p, 60);
    const bool pause = LfLife(t) == 80;
    LfHit(p, 1, 2, 610, 1ull << 30), VhRun(p, 10), LfHit(p, 1, 2, 611), VhRun(p, 10), LfHit(p, 1, 2, 610, 1ull << 30), VhRun(p, 60);
    if (!quick || !pause) printf("      (%d %d, %.1f)\n", quick, pause, LfLife(t));
    Check(quick && pause, "vehicle hits: quick hits of an attack that makes no pause all count, but not in the pause after another one");
    Check(LfLife(t) == 76, "vehicle hits: an attack that goes on beside another one counts once, as the game keeps them");
    Check(g_lf.life[1].put == 0 && g_lf.mine[0].hits == 0 && !g_vh_world[1].wrong_order && p.sound, "vehicle hits: the PC that only looks takes nothing off anything");

    {
        auto* const hit = reinterpret_cast<bool (*)(BYTE*, BYTE*, BYTE*, BYTE*)>(img + kRideHit);
        BYTE attack_was[14], entity_was[14], some[0x40] = {};
        memcpy(attack_was, img + kRideAttackOf, 14), memcpy(entity_was, img + kEntityOfId, 14);
        StandIn(kRideAttackOf, reinterpret_cast<const void*>(&LfAttack)), StandIn(kEntityOfId, reinterpret_cast<const void*>(&LfEntity));
        void *const way = g_ride_life.hit.call_original, *const sam_was = g_echo.sam_entity;
        g_ride_life.hit.call_original = reinterpret_cast<void*>(&LfGame);
        static BYTE sam[0x400];
        VhCar *const his = VhNew(g_vh_world[1], 1, kRideKind, 100), *const own = VhNew(g_vh_world[1], 1, 1, 100);
        g_echo.sam_entity = sam, g_his_rides.stand[2].v = his->b, g_his_rides.stand[2].state = kRideStands, g_my_blows = {}, g_lf_worked = 0;
        Put(g_lf_attack, 0x20, 77), g_lf_who = sam;
        const bool mine = hit(his->b + 0x8B0, some, his->b, his->b) && g_lf_worked == 1 && g_my_blows.sum[2] == 12 * 16 && !(Rd<uint16_t>(his->b, 0x950) & 6);
        g_lf_who = g_lf_enemy;
        const bool enemy = !hit(his->b + 0x8B0, some, his->b, his->b) && g_lf_worked == 1 && g_my_blows.sum[2] == 12 * 16;
        Put(g_lf_attack, 0x20, ~0ull);
        const bool nobody = !hit(his->b + 0x8B0, some, his->b, his->b) && g_lf_worked == 1 && g_my_blows.others == 2;
        const bool to_mine = hit(own->b + 0x8B0, some, own->b, own->b) && g_lf_worked == 2 && (Rd<uint16_t>(own->b, 0x950) & 2);
        Check(mine, "vehicle hits: my Sam's hit on the one that stands here for him is worked out by the game and noted for him");
        Check(enemy && nobody, "vehicle hits: an enemy's hit, or nobody's, does not count here");
        Check(to_mine, "vehicle hits: my own vehicles are hit as ever");
        Put(g_lf_attack, 0x20, 77), g_lf_who = reinterpret_cast<BYTE*>(8);
        const bool fault = !hit(his->b + 0x8B0, some, his->b, his->b) && g_ride_life.dead && !g_rides.dead && !g_echo.off && hit(own->b + 0x8B0, some, own->b, own->b);
        Check(fault, "vehicle hits: a fault in there switches off only this part");
        g_ride_life.dead = 0, g_ride_life.hit.call_original = way, g_echo.sam_entity = sam_was, g_his_rides = {}, g_my_blows = {};
        PutBack(img + kRideAttackOf, attack_was, 14), PutBack(img + kEntityOfId, entity_was, 14);
        VhGone(*his), VhGone(*own);
    }
    {
        const RideBlow good = {3, 7, 12.5f, 0};
        int refused = 0, wrong = 0;
        const auto bad = [&](auto change) { RideBlow b = good; change(b), ++wrong, refused += !GoodBlow(b); };
        bad([](RideBlow& b) { b.number = 0; }), bad([](RideBlow& b) { b.run = -1; }), bad([](RideBlow& b) { b.total = -1; }), bad([](RideBlow& b) { b.total = nanf(""); }), bad([](RideBlow& b) { b.total = 1e9f; }), bad([](RideBlow& b) { b.to = 2; });
        Check(GoodBlow(good) && refused == wrong, "vehicle hits: rows that make no sense are refused");
    }
    p.wire = nullptr, p.more = nullptr;
    VhOut(img, fade);
}
