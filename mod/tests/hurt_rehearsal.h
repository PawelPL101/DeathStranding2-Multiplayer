#pragma once

struct HtHit {
    BYTE *victim, *ctx;
    float push[4], raw;
    double place[3];
};
struct HtWorld {
    alignas(16) BYTE bodies[0x200];
    alignas(16) BYTE sam[0x400], enemy[0x400], entity[0x400];
    BYTE table[0x40], param[4][0x120];
    BYTE* row[4];
    alignas(16) BYTE ctx[64][0x1F0], link[64][0x60];
    BYTE* attacker[64];
    int made, hits;
    HtHit hit[256];
};
static HtWorld* g_ht;
static void* g_ht_kind[2];
static void* HtType(void*) { return g_echo.base + 0x42D09D0; }
static uint64_t HtId(BYTE kind) { return static_cast<uint64_t>(kind) << 56 | 5ull << 41 | 77; }
static BYTE* HtEntity(void*, const uint64_t* id) { return *id == Rd<uint64_t>(g_ht->enemy, 0x320) ? g_ht->enemy : *id == Rd<uint64_t>(g_ht->entity, 0x320) ? g_ht->entity : nullptr; }
template <class T> static void HtPut(BYTE* p, size_t at, T v) { memcpy(p + at, &v, sizeof(v)); }
static BYTE* HtAttack(HtWorld& w, uint16_t attack, uint64_t who, uint32_t number) {
    const int i = w.made++ % 64;
    BYTE *c = w.ctx[i], *l = w.link[i], *info = c + 0x120;
    memset(c, 0, 0x1F0), memset(l, 0, 0x60);
    HtPut(c, 0, reinterpret_cast<void*>(g_ht_kind)), HtPut(c, 0x108, l), HtPut(l, 0x38, c + 0x20);
    HtPut(info, 8, number), HtPut(info, 0xC, attack), HtPut(info, 0x20, who);
    for (BYTE* p : w.row)
        if (Rd<uint16_t>(p, 0x20) == attack) HtPut(info, 0x18, p);
    if (who == Rd<uint64_t>(w.enemy, 0x320)) HtPut(c, 0x70, w.enemy + 0x20);
    for (int at : {0xA8, 0xAC, 0xB0}) HtPut(info, static_cast<size_t>(at), 1.0f);
    return c;
}
static BYTE* HtMake(BYTE* attacker, uint32_t attack) {
    static uint32_t number = 1000;
    g_ht->attacker[g_ht->made % 64] = attacker;
    return HtAttack(*g_ht, static_cast<uint16_t>(attack), ~0ull, ++number);
}
static float HtRate(BYTE*) { return 0.75f; }
static void HtTake(BYTE* victim, const BYTE* params) {
    HtHit& h = g_ht->hit[g_ht->hits++ % 256];
    BYTE* const link = Rd<BYTE*>(params, 0x20);
    h.victim = victim, h.ctx = link ? Rd<BYTE*>(link - 0x20, 0x38) - 0x20 : nullptr, h.raw = Rd<float>(params, 0x7C);
    memcpy(h.push, params + 0x10, 16), memcpy(h.place, params + 0x98, 24);
}
static uint64_t g_ht_got[16];
static int HtBlowGame(BYTE* a, const double* b, float c, float d, void* e, void* f, void* g, void* h, void* i, const float* j, int k, float l, int m, void* n, int o) {
    const uint64_t v[] = {U(a), U(b), static_cast<uint64_t>(c * 4), static_cast<uint64_t>(d * 4), U(e), U(f), U(g), U(h), U(i), U(j), static_cast<uint64_t>(k), static_cast<uint64_t>(l * 4), static_cast<uint64_t>(m), U(n), static_cast<uint64_t>(o)};
    return memcpy(g_ht_got, v, sizeof(v)), 7;
}
static int HtBlastGame(BYTE* a, const double* b, float c, float d, void* e, void* f, void* g, void* h, const float* i, int j, float k, int l, void* m) {
    const uint64_t v[] = {U(a), U(b), static_cast<uint64_t>(c * 4), static_cast<uint64_t>(d * 4), U(e), U(f), U(g), U(h), U(i), static_cast<uint64_t>(j), static_cast<uint64_t>(k * 4), static_cast<uint64_t>(l), U(m)};
    return memcpy(g_ht_got, v, sizeof(v)), 8;
}
static int HtSweepGame(BYTE* a, const double* b, const double* c, float d, float e, void* f, void* g, void* h, void* i, void* j, const float* k, int l) {
    const uint64_t v[] = {U(a), U(b), U(c), static_cast<uint64_t>(d * 4), static_cast<uint64_t>(e * 4), U(f), U(g), U(h), U(i), U(j), U(k), static_cast<uint64_t>(l)};
    return memcpy(g_ht_got, v, sizeof(v)), 9;
}
static int HtRodGame(BYTE* a, const double* b, const double* c, const double* d, float e, void* f, void* g, void* h, void* i, void* j, void* k) {
    const uint64_t v[] = {U(a), U(b), U(c), U(d), static_cast<uint64_t>(e * 4), U(f), U(g), U(h), U(i), U(j), U(k)};
    return memcpy(g_ht_got, v, sizeof(v)), 10;
}
static bool g_ht_wall;
static double g_ht_wall_x;
static int g_ht_rays;
static bool HtRay(const double* from, const double* to, double* hit, float*) {
    ++g_ht_rays;
    if (!g_ht_wall || (from[0] - g_ht_wall_x) * (to[0] - g_ht_wall_x) >= 0) return false;
    return memcpy(hit, from, 24), hit[0] = g_ht_wall_x, true;
}
static void HtFresh(HtWorld& w, double x) {
    memset(static_cast<void*>(&w), 0, sizeof(w));
    HtPut(w.bodies, 0x128, 100.0);
    const float damage[] = {40, 90, 15, 20}, again[] = {-1, -1, 0.2f, -1};
    const uint32_t flags[] = {0, 0x40, 0, 0x4000};
    for (int i = 0; i < 4; ++i) w.row[i] = w.param[i], HtPut(w.param[i], 0x20, static_cast<uint16_t>(700 + i)), HtPut(w.param[i], 0x38, damage[i]), HtPut(w.param[i], 0xD8, again[i]), HtPut(w.param[i], 0x110, flags[i]);
    HtPut(w.table, 0x20, 4), HtPut(w.table, 0x28, w.row);
    HtPut(w.sam, 0x320, HtId(0)), HtPut(w.sam, 0xE8, x), HtPut(w.sam, 0xF0, 50.0), HtPut(w.sam, 0xF8, 10.0);
    HtPut(w.enemy, 0x320, HtId(1)), HtPut(w.enemy, 0xE8, x - 2), HtPut(w.enemy, 0xF0, 50.0), HtPut(w.enemy, 0xF8, 10.0);
    HtPut(w.entity, 0x320, HtId(1) + 1);
}
static void HtUse(HtWorld& w) { g_ht = &w, SetGlobal(0x623DEB0, w.bodies), SetGlobal(kAttackTable, w.table); }

static void HurtRehearsal(BYTE* img) {
    Check(g_hurt.on && g_hurt.hook[0].written && g_hurt.hook[1].written && g_hurt.hook[2].written && g_hurt.hook[3].written, "hurt: the game's code is as it was read, and the four places are watched");
    {
        bool off = true;
        const auto kept = g_hurt;
        for (uint32_t at : {0xABF8BBu, 0xAC014Fu, 0xAC0A02u, 0xAC11F3u, 0xABE77Cu, 0xAC181Bu, 0xAC2E07u, 0xAC189Cu, 0xABE8C9u, 0xABE90Au, 0x1FBAA7Du, 0xAC3AC4u}) {
            DWORD old;
            VirtualProtect(img + at, 1, PAGE_EXECUTE_READWRITE, &old), img[at] ^= 1;
            static NearPage page;
            page = {}, page.Allocate(img, 0x7000000), g_hurt = {};
            PrepareHurt(page), off = off && !g_hurt.on;
            img[at] ^= 1, VirtualProtect(img + at, 1, old, &old), VirtualFree(page.mem, 0, MEM_RELEASE);
        }
        g_hurt = kept;
        Check(off, "hurt: one byte that differs, and only this part stays off");
    }
    {
        void* kept[4];
        const void* const games[] = {reinterpret_cast<const void*>(&HtBlowGame), reinterpret_cast<const void*>(&HtBlastGame), reinterpret_cast<const void*>(&HtSweepGame), reinterpret_cast<const void*>(&HtRodGame)};
        for (int i = 0; i < 4; ++i) kept[i] = g_hurt.hook[i].call_original, g_hurt.hook[i].call_original = const_cast<void*>(games[i]);
        const double a[3] = {}, b[3] = {}, c[3] = {};
        const float dir[4] = {};
        const auto p = [](uint64_t v) { return reinterpret_cast<void*>(v); };
        bool all = true;
        const auto same = [&](std::initializer_list<uint64_t> want, int got, int answer) {
            int i = 0;
            for (uint64_t v : want) all = all && g_ht_got[i++] == v;
            all = all && got == answer;
        };
        same({0, U(a), 6, 9, 105, 106, 107, 108, 109, U(dir), 11, 18, 113, 114, 115}, BlowHook(nullptr, a, 1.5f, 2.25f, p(105), p(106), p(107), p(108), p(109), dir, 11, 4.5f, 113, p(114), 115), 7);
        same({0, U(a), 6, 9, 105, 106, 107, 108, U(dir), 10, 18, 112, 113}, BlastHook(nullptr, a, 1.5f, 2.25f, p(105), p(106), p(107), p(108), dir, 10, 4.5f, 112, p(113)), 8);
        same({0, U(a), U(b), 6, 9, 106, 107, 108, 109, 110, U(dir), 112}, SweepHook(nullptr, a, b, 1.5f, 2.25f, p(106), p(107), p(108), p(109), p(110), dir, 112), 9);
        same({0, U(a), U(b), U(c), 9, 106, 107, 108, 109, 110, 111}, RodHook(nullptr, a, b, c, 2.25f, p(106), p(107), p(108), p(109), p(110), p(111)), 10);
        for (int i = 0; i < 4; ++i) g_hurt.hook[i].call_original = kept[i];
        Check(all, "hurt: every number and pointer goes on to the game as it came, on all four ways, and its answer comes back");
    }
    {
        const double o[3] = {0, 0, 0}, x1[3] = {1, 0, 0}, up[3] = {0.5, 3, -1}, up2[3] = {0.5, 3, 1}, far1[3] = {4, 0, 0}, far2[3] = {6, 0, 0}, y1[3] = {0, 1, 0};
        const double low[3] = {0.2, 0.2, -1}, high[3] = {0.2, 0.2, 1}, over[3] = {0.2, 0.2, 2}, over2[3] = {0.2, 0.2, 5}, side[3] = {-3, 0.5, 0}, side2[3] = {-2, 0.5, 0};
        double at[3];
        const bool lines = fabs(Between2(o, x1, up, up2, at) - 9) < 1e-9 && fabs(at[0] - 0.5) < 1e-9 && fabs(Between2(o, x1, far1, far2, at) - 9) < 1e-9 && fabs(at[0] - 1) < 1e-9 && fabs(Between2(o, o, up, up2, at) - 9.25) < 1e-9;
        const bool faces = Triangle2(o, x1, y1, low, high) == 0 && fabs(Triangle2(o, x1, y1, over, over2) - 4) < 1e-9 && fabs(Triangle2(o, x1, y1, side, side2) - 4) < 1e-9;
        Check(lines && faces, "hurt: distances between lines, points and a triangle come out right");
    }

    static HtWorld host, guest;
    static Hurts hh, gh;
    static Tables out[2], in[2];
    static Courier way[2], back[2];
    static BYTE find[14], make[14], take[14], rate[14];
    BYTE kept[2][8], kept_locks[6][8];
    const struct { uint32_t at; const void* fn; } locks[] = {{0x2C173C0, reinterpret_cast<const void*>(&TryAcquireSRWLockExclusive)}, {0x2C173E8, reinterpret_cast<const void*>(&AcquireSRWLockExclusive)},
                                                            {0x2C173F0, reinterpret_cast<const void*>(&ReleaseSRWLockExclusive)}, {0x2C17410, reinterpret_cast<const void*>(&TryAcquireSRWLockShared)},
                                                            {0x2C173F8, reinterpret_cast<const void*>(&AcquireSRWLockShared)}, {0x2C173A8, reinterpret_cast<const void*>(&ReleaseSRWLockShared)}};
    memcpy(kept[0], img + 0x623DEB0, 8), memcpy(kept[1], img + kAttackTable, 8);
    for (int i = 0; i < 6; ++i) memcpy(kept_locks[i], img + locks[i].at, 8), SetGlobal(locks[i].at, locks[i].fn);
    memcpy(find, img + kEntityOfId, 14), memcpy(make, img + kMakeAttack, 14), memcpy(take, img + 0x129DE0, 14), memcpy(rate, img + 0xABF2B0, 14);
    StandIn(kEntityOfId, reinterpret_cast<const void*>(&HtEntity)), StandIn(kMakeAttack, reinterpret_cast<const void*>(&HtMake)), StandIn(0x129DE0, reinterpret_cast<const void*>(&HtTake)), StandIn(0xABF2B0, reinterpret_cast<const void*>(&HtRate));
    g_ht_kind[0] = reinterpret_cast<void*>(&HtType);
    auto* const ray_was = g_feet.body_ray;
    const LONG feet_was = g_feet.dead;
    void *const sam_was = g_echo.sam_entity, *const body_was = g_body.entity;
    g_feet.body_ray = &HtRay, g_feet.dead = 0, g_echo.sam_entity = nullptr, g_body.entity = nullptr;
    const double wide_was = g_solid.wide;
    g_solid.wide = 0.7;

    HtFresh(host, 1000), HtFresh(guest, 1010);
    bool wired = true;
    const auto wire = [&](Tables& t, Hurt* list, Hurts* with) { t = {}, SetHurtTableAt(&t, list, with), wired = OpenTables(&t) && t.tables == kHurtTable + 1 && wired; };
    wire(out[0], hh.mine, &hh), wire(in[0], gh.his, &gh), wire(out[1], gh.mine, &gh), wire(in[1], hh.his, &hh);
    for (int i = 0; i < 2; ++i) OpenCourier(&way[i]), OpenCourier(&back[i]);
    LONG64 now = 3000 * g_echo.freq;
    bool open = true, sound = true, blocked = false, plays = true, tells = true;
    double him_x = 1010;
    int state = 0, area = 200;
    bool rides = false;
    static Person there[kPeople], here[kPeople];
    const auto one = [&](HtWorld& w, Hurts& h, bool owner) {
        HtUse(w);
        HurtIn n = {};
        n.tells = owner && tells && open, n.plays = !owner && plays && open, n.now = now, n.area = owner ? 200 : static_cast<uint32_t>(area), n.sam = w.sam, n.state = owner ? 0 : state, n.rides = rides, n.people = owner ? there : here;
        n.him[0] = owner ? him_x : 1000, n.him[1] = 50, n.him[2] = 10, memcpy(n.me, w.sam + 0xE8, 24);
        HurtStep(h, n);
    };
    const auto carry = [&] {
        for (int i = 0; i < 2 && open && !blocked && wired; ++i) {
            SendTables(&out[i], &way[i]);
            static BYTE packet[4096];
            const int n = PutParcels(&way[i], now, g_echo.freq / 10, packet, sizeof(packet));
            if (PkAny() % 4) sound = GetParcels(&back[i], packet, n, false, true) >= 0 && sound;
            while (const Parcel* q = NextParcel(&back[i])) sound = TakeParcel(&in[i], q->data, q->bytes, 0) && sound, Opened(&back[i]);
            const int a = PutParcels(&back[i], now, g_echo.freq / 10, packet, sizeof(packet));
            GetParcels(&way[i], packet, a, true, false);
        }
    };
    const auto run = [&](int steps) {
        for (int s = 0; s < steps; ++s) {
            now += g_echo.freq / 60;
            for (HtWorld* w : {&host, &guest}) HtPut(w->bodies, 0x128, Rd<double>(w->bodies, 0x128) + 1.0 / 60);
            one(host, hh, true), carry(), one(guest, gh, false);
        }
    };
    uint32_t number = 1;
    static BYTE bullet[8][0x300];
    const float ahead[4] = {5, 0, 0, 0};
    const auto strike = [&](Hurts& h, HtWorld& w, HurtWay kind, uint64_t who, double x, double y, uint16_t attack, uint32_t n, int which = 0, float amount = -1) {
        HtUse(w);
        BYTE* const c = HtAttack(w, attack, who, n);
        const double centre[3] = {x - 1, y, 11}, from[3] = {x - 1.5, y, 11}, to[3] = {x + 1.5, y, 11}, up[3] = {x + 1.5, y, 11.3};
        if (kind == HurtWay::Blow) AttackBlows(h, kind, c, centre, centre, nullptr, 0.8f, amount, ahead, 0, 2);
        if (kind == HurtWay::Blast) AttackBlows(h, kind, c, centre, centre, nullptr, 4, amount, ahead, 0, 2);
        if (kind == HurtWay::Sweep) AttackBlows(h, kind, c, from, to, nullptr, 0.2f, amount, ahead, 1, 1);
        if (kind == HurtWay::Rod) AttackBlows(h, kind, c, from, to, up, 0, amount, nullptr, 1, 1);
        if (kind != HurtWay::Bullet) return;
        BYTE* const b = bullet[which];
        memset(b, 0, 0x300);
        const float start[4] = {static_cast<float>(x - 4), static_cast<float>(y), 11, 0}, end[4] = {static_cast<float>(x + 3), static_cast<float>(y), 11, 0}, fly[4] = {300, 0, 0, 0};
        HtPut(b, 0x48, Rd<BYTE*>(c, 0x108) + 0x20), HtPut(b, 0x114, n), HtPut(b, 0x120, Rd<BYTE*>(c, 0x138)), b[0x19C] = 1, HtPut(b, 0x194, 2);
        memcpy(b + 0x130, start, 16), memcpy(b + 0x140, end, 16), memcpy(b + 0x150, fly, 16);
        HtPut(b, 0xBC, 1.0f), HtPut(b, 0xC0, 1.5f), HtPut(b, 0xC4, 1.0f), HtPut(b, 0xC8, 0.5f), HtPut(b, 0x16C, 42.0f), HtPut(b, 0x108, 3.0f), b[0x1A0] = 1;
        AttackFlies(h, b);
    };
    const HurtWay ways[] = {HurtWay::Bullet, HurtWay::Blow, HurtWay::Blast, HurtWay::Sweep, HurtWay::Rod};
    static const char* const names[] = {"a bullet", "a blow", "a blast", "a swept blow", "a charge rod"};
    run(5);
    for (int i = 0; i < 5; ++i) {
        char text[2][200];
        const int before = guest.hits, mine = host.hits;
        strike(hh, host, ways[i], HtId(1), 1010, 50, 700, ++number);
        run(60);
        const HtHit& h = guest.hit[before % 256];
        const BYTE* const info = h.ctx ? h.ctx + 0x120 : nullptr;
        bool good = guest.hits == before + 1 && host.hits == mine && h.victim == guest.sam && info && Rd<uint16_t>(info, 0xC) == 700 && Rd<BYTE*>(info, 0x18) == guest.param[0] && !guest.attacker[(guest.made + 63) % 64];
        good = good && fabs(h.place[0] - 1010) < 1e-6 && h.push[0] > 0.1f && fabsf(h.push[1]) < 0.01f && h.raw == 40;
        _snprintf_s(text[0], _TRUNCATE, "hurt: %s of an enemy that goes through him on the owner's PC hits his own Sam on his PC, once, as the same attack without an attacker", names[i]);
        if (!good) printf("      (hits %d, on the owner's PC %d, place %.3f, push %.2f %.2f %.2f, raw %.1f, info %d)\n", guest.hits - before, host.hits - mine, h.place[0], h.push[0], h.push[1], h.push[2], h.raw, info ? Rd<uint16_t>(info, 0xC) : -1);
        Check(good, text[0]);
        const int then = guest.hits, player = static_cast<int>(hh.by_player);
        for (HtWorld* w : {&host, &guest})
            for (uint64_t who : {HtId(0), Rd<uint64_t>(w->sam, 0x320), 0ull}) strike(w == &host ? hh : gh, *w, ways[i], who, w == &host ? 1010 : 1000, 50, 700, ++number);
        run(60);
        _snprintf_s(text[1], _TRUNCATE, "hurt: %s of a player hurts nobody, from either side", names[i]);
        Check(guest.hits == then && host.hits == mine && hh.by_player == player + 3, text[1]);
    }
    {
        const BYTE* const info = guest.hits ? guest.hit[0].ctx + 0x120 : guest.sam;
        double centre[3];
        memcpy(centre, info + 0x28, 24);
        Check(guest.hits && fabs(centre[0] - 998) < 1e-3 && info[0x88] == 1 && Rd<float>(info, 0x10) == 0.5f && Rd<float>(info, 0x98) == 42 && Rd<float>(info, 0x9C) == 3 && Rd<float>(info, 0xAC) == 1.5f && fabsf(guest.hit[0].push[0] - 30) < 0.01f, "hurt: a bullet's charge, flight, factors and push are those of the shot, and it is measured from where the enemy stands");
    }
    const auto count = [&](auto what) { const int b = guest.hits, o = host.hits; what(), run(90); return guest.hits - b + (host.hits - o) * 1000; };
    int wrong = 0;
    for (HurtWay k : ways) {
        for (BYTE kind : {BYTE{5}, BYTE{13}, BYTE{18}, BYTE{33}, BYTE{46}, BYTE{255}}) wrong += count([&] { strike(hh, host, k, HtId(kind), 1010, 50, 700, ++number); });
        g_body.entity = host.entity, wrong += count([&] { strike(hh, host, k, HtId(1) + 1, 1010, 50, 700, ++number); }), g_body.entity = nullptr;
        wrong += count([&] { strike(gh, guest, k, HtId(1), 1000, 50, 700, ++number); });
    }
    Check(!wrong && hh.by_other == 30 && hh.ours == 5 && !gh.enemy, "hurt: turrets, vehicles, mechs, loose things, anything that is ours, and people of the PC that does not own them: nothing on any way");
    int near_by = 0, through = 0;
    for (HurtWay k : ways) near_by += count([&] { strike(hh, host, k, HtId(1), 1010, k == HurtWay::Blast ? 54.6 : 51.2, 700, ++number); }), through += count([&] { strike(hh, host, k, HtId(1), 1010, 50.3, 700, ++number); });
    him_x = 1014.5, run(1), near_by += count([&] { strike(hh, host, HurtWay::Bullet, HtId(1), 1010, 50, 700, ++number); });
    him_x = 1010, run(1);
    Check(!near_by && through == 5, "hurt: what goes past him or ends before him does not hurt; what grazes him does");
    g_ht_wall = true, g_ht_wall_x = 1009.4;
    int walled = 0;
    const int walls = hh.walled;
    for (HurtWay k : ways) walled += k == HurtWay::Bullet ? 0 : count([&] { strike(hh, host, k, HtId(1), 1010, 50, 700, ++number); });
    const int shot = count([&] { strike(hh, host, HurtWay::Bullet, HtId(1), 1010, 50, 700, ++number); });
    HtPut(host.enemy, 0xE8, 1008.0), g_ht_wall_x = 1008.6;
    const int arm = count([&] { strike(hh, host, HurtWay::Blow, HtId(1), 1010, 50, 700, ++number); });
    g_ht_wall = false;
    const int free_arm = count([&] { strike(hh, host, HurtWay::Blow, HtId(1), 1010, 50, 700, ++number); });
    HtPut(host.enemy, 0xE8, 998.0);
    g_feet.body_ray = nullptr;
    const int blind = count([&] { strike(hh, host, HurtWay::Blow, HtId(1), 1010, 50, 700, ++number); });
    g_feet.body_ray = &HtRay;
    Check(!walled && shot == 1 && !arm && free_arm == 1 && !blind && hh.walled == walls + 5 && hh.no_ray == 1, "hurt: a wall between stops blows, blasts and the rod; a bullet was stopped by the game itself; without a way to look nothing is told");
    ++number;
    const int swing = count([&] { for (int i = 0; i < 20; ++i) strike(hh, host, HurtWay::Sweep, HtId(1), 1010, 50, 700, number), strike(hh, host, HurtWay::Blow, HtId(1), 1010, 50, 700, number), run(1); });
    ++number;
    const int burns = count([&] { for (int i = 0; i < 60; ++i) strike(hh, host, HurtWay::Blow, HtId(1), 1010, 50, 702, number), run(1); });
    ++number;
    const int lies = count([&] { for (int i = 0; i < 150; ++i) strike(hh, host, HurtWay::Bullet, HtId(1), 1010, 50, 700, number), run(1); });
    const int two = count([&] { strike(hh, host, HurtWay::Bullet, HtId(1), 1010, 50, 702, ++number, 1), run(20), strike(hh, host, HurtWay::Bullet, HtId(1), 1010, 50, 702, number, 2); });
    if (swing != 1 || burns != 5 || lies != 1 || two != 2) printf("      (swing %d, burns %d, lies %d, two %d)\n", swing, burns, lies, two);
    Check(swing == 1 && burns >= 4 && burns <= 6 && lies == 1 && two == 2, "hurt: one swing hits once, however often the game looks; a lasting one again after the time in the table; a bullet once; two bullets of one shot twice");
    const int both = count([&] { strike(hh, host, HurtWay::Bullet, HtId(1), 1010, 50, 700, ++number, 3), strike(hh, host, HurtWay::Blow, HtId(1), 1010, 50, 701, ++number); });
    Check(both == 2, "hurt: two attacks in one step are two hits");
    {
        Person p = {};
        p.id = HtId(1), p.state = 2, p.name = 77, p.kind = 0x501, p.area = 200, memset(&p.spot, 7, sizeof(p.spot));
        there[0] = p;
        const int not_here = count([&] { strike(hh, host, HurtWay::Bullet, HtId(1), 1010, 50, 700, ++number); });
        p.id = 991, here[3] = p;
        const int no = gh.no[static_cast<int>(HurtNo::HasHim)];
        const int has_him = count([&] { strike(hh, host, HurtWay::Bullet, HtId(1), 1010, 50, 700, ++number); });
        here[3].name = 78;
        const int another = count([&] { strike(hh, host, HurtWay::Bullet, HtId(1), 1010, 50, 700, ++number); });
        there[0] = here[3] = {};
        Check(not_here == 1 && !has_him && another == 1 && gh.no[static_cast<int>(HurtNo::HasHim)] == no + 1, "hurt: an enemy that his own game has too hurts him only there: never by both, never by one he does not see");
    }
    struct { const char* what; HurtNo no; } asks[] = {{"a pause, a scene, a room, the title, leaving", HurtNo::NotNow}, {"another area", HurtNo::Elsewhere}, {"far from where he was hit", HurtNo::Far}};
    bool refused = true;
    for (int i = 0; i < 3; ++i) {
        const int b = gh.no[static_cast<int>(asks[i].no)];
        if (i == 0) plays = false;
        if (i == 1) area = 100;
        if (i == 2) HtPut(guest.sam, 0xE8, 1030.0);
        const int got = count([&] { strike(hh, host, HurtWay::Bullet, HtId(1), 1010, 50, 700, ++number); });
        plays = true, area = 200, HtPut(guest.sam, 0xE8, 1010.0);
        run(30);
        refused = refused && !got && gh.no[static_cast<int>(asks[i].no)] == b + 1;
    }
    int down = 0;
    for (int s : {25, 27, 34, 35, 36, 37}) state = s, down += count([&] { strike(hh, host, HurtWay::Bullet, HtId(1), 1010, 50, 700, ++number); });
    state = 24;
    const int dodge = count([&] { strike(hh, host, HurtWay::Bullet, HtId(1), 1010, 50, 700, ++number); });
    state = 0;
    Check(refused && !down && gh.no[static_cast<int>(HurtNo::Down)] == 6 && dodge == 1, "hurt: nothing in a pause, a scene, elsewhere, far away or when he is down already, and it does not come later; a dodge is left to his own game");
    const int unknown = gh.no[static_cast<int>(HurtNo::Unknown)];
    HtPut(guest.param[1], 0x20, static_cast<uint16_t>(999));
    const int strange = count([&] { strike(hh, host, HurtWay::Bullet, HtId(1), 1010, 50, 701, ++number); });
    HtPut(guest.param[1], 0x20, static_cast<uint16_t>(701));
    Check(!strange && gh.no[static_cast<int>(HurtNo::Unknown)] == unknown + 1, "hurt: an attack that his game does not know is not made");
    HtPut(guest.param[3], 0x38, 12.0f);
    const int big = count([&] { strike(hh, host, HurtWay::Blow, HtId(1), 1010, 50, 703, ++number, 0, 5000); });
    const float raw = guest.hit[(guest.hits + 255) % 256].raw;
    HtPut(guest.param[3], 0x38, 20.0f);
    Check(big == 1 && raw == 12, "hurt: a number of damage beyond his own table is brought down to it");
    blocked = true, strike(hh, host, HurtWay::Bullet, HtId(1), 1010, 50, 700, ++number), run(20);
    const int short_wait = count([&] { blocked = false; }), old = gh.no[static_cast<int>(HurtNo::Old)];
    blocked = true, strike(hh, host, HurtWay::Bullet, HtId(1), 1010, 50, 700, ++number), run(110);
    const int long_wait = count([&] { blocked = false; });
    Check(short_wait == 1 && !long_wait && gh.no[static_cast<int>(HurtNo::Old)] == old + 1, "hurt: after a short stop of the line the hit still comes; after a long one it is too old and is let go");
    {
        const int b = guest.hits;
        strike(hh, host, HurtWay::Bullet, HtId(1), 1010, 50, 700, ++number), now += g_echo.freq / 60, one(host, hh, true), blocked = false;
        for (int i = 0; i < 12; ++i) carry(), now += g_echo.freq / 60;
        for (Hurt& e : hh.mine) e = {};
        for (int i = 0; i < 12; ++i) carry(), now += g_echo.freq / 60;
        run(60);
        Check(guest.hits == b + 1, "hurt: one that is told and taken back before his game takes a step still hits, once");
    }
    {
        const int b = guest.hits, t = gh.no[static_cast<int>(HurtNo::Twice)];
        strike(hh, host, HurtWay::Bullet, HtId(1), 1010, 50, 700, ++number), run(40);
        for (int i = 0; i < 2; ++i) ForgetTables(&out[i], false), ForgetTables(&in[i], true), ForgetCourier(&way[i]), ForgetCourier(&back[i]);
        run(90);
        Check(guest.hits == b + 1 && gh.no[static_cast<int>(HurtNo::Twice)] == t + 1, "hurt: a new meeting tells it again, and it does not hit again");
        const int f = hh.full, g = guest.hits;
        for (int i = 0; i < 40; ++i) strike(hh, host, HurtWay::Blow, HtId(1), 1010, 50, 700, ++number);
        run(200);
        const int most = guest.hits - g;
        const LONG lost = hh.lost;
        for (int i = 0; i < 100; ++i) strike(hh, host, HurtWay::Blow, HtId(1), 1010, 50, 700, ++number);
        const bool dropped = hh.lost == lost + 100 - kHurtQueue;
        run(200);
        Check(most == kHurts && hh.full == f + 8 + kHurtQueue - kHurts && dropped && count([&] { strike(hh, host, HurtWay::Blow, HtId(1), 1010, 50, 700, ++number); }) == 1, "hurt: with more at once than there is room for the rest is counted, and afterwards it goes on");
    }
    {
        int none = 0;
        const LONG64 seen = hh.enemy;
        tells = false, run(2), none += count([&] { strike(hh, host, HurtWay::Blow, HtId(1), 1010, 50, 700, ++number); }), tells = true;
        const bool deaf = hh.enemy == seen;
        run(2), rides = true, none += count([&] { strike(hh, host, HurtWay::Blow, HtId(1), 1010, 50, 700, ++number); }), rides = false;
        const int comes_back = count([&] { strike(hh, host, HurtWay::Blow, HtId(1), 1010, 50, 700, ++number); });
        strike(hh, host, HurtWay::Blow, HtId(1), 1010, 50, 700, ++number), tells = false, none += count([] {}), tells = true;
        run(2);
        Check(!none && deaf && hh.rode == 1 && hh.not_now >= 1 && comes_back == 1, "hurt: nothing while he is away or rides, not even the one of the last step; when he is back it goes on");
    }
    Check(wired && sound && !gh.refused && !hh.refused && !hh.dead && !gh.dead && !host.hits, "hurt: nothing was refused on the way, and nobody was ever hit on the owner's PC by this");
    {
        Hurt e = {};
        e.when = now, e.number = 5, e.attack = 700, e.area = 200, e.kind = kEnemyKind, e.way = static_cast<BYTE>(HurtWay::Blow), e.times[0] = e.times[1] = e.times[2] = 1, e.at[0] = 1010, e.at[1] = 50, e.at[2] = 10;
        const bool good = GoodHurt(e);
        int passed = 0;
        const auto bad = [&](auto change) { Hurt x = e; change(x), passed += GoodHurt(x); };
        bad([](Hurt& x) { x.kind = 0; }), bad([](Hurt& x) { x.kind = 33; }), bad([](Hurt& x) { x.way = 0; }), bad([](Hurt& x) { x.way = 6; }), bad([](Hurt& x) { x.attack = 0; }), bad([](Hurt& x) { x.charged = 2; });
        bad([](Hurt& x) { x.amount = NAN; }), bad([](Hurt& x) { x.amount = -5; }), bad([](Hurt& x) { x.times[1] = 50; }), bad([](Hurt& x) { x.times[2] = -1; }), bad([](Hurt& x) { x.charge = INFINITY; });
        bad([](Hurt& x) { x.flown = 1e9f; }), bad([](Hurt& x) { x.extra = NAN; }), bad([](Hurt& x) { x.push[2] = 1e6f; }), bad([](Hurt& x) { x.centre[0] = 5000; }), bad([](Hurt& x) { x.at[1] = NAN; }), bad([](Hurt& x) { x.when = 0; });
        Check(good && !passed, "hurt: a hit by a player, or with a number that makes no sense, is refused on his PC too");
    }
    {
        static Hurts kept_hurt;
        kept_hurt = g_hurt;
        void* const bullet_was = g_hits_of.bullet.call_original;
        const auto nothing = +[](BYTE*) {};
        g_hurt.hook[0].call_original = reinterpret_cast<void*>(&HtBlowGame), g_hurt.hook[1].call_original = reinterpret_cast<void*>(&HtBlastGame), g_hurt.hook[2].call_original = reinterpret_cast<void*>(&HtSweepGame);
        g_hurt.hook[3].call_original = reinterpret_cast<void*>(&HtRodGame), g_hits_of.bullet.call_original = reinterpret_cast<void*>(nothing);
        const double c[3] = {1008.8, 50, 11}, d[3] = {1011, 50, 11}, u[3] = {1011, 50, 11.4};
        const float dir[4] = {0, 6, 0, 0};
        int noted = 0;
        bool right = true;
        for (uint64_t who : {HtId(1), HtId(0), 0ull, ~0ull})
            for (int k = 0; k < 5; ++k) {
                HtUse(host);
                BYTE* const a = HtAttack(host, 700, who, 5000 + static_cast<uint32_t>(k));
                g_hurt.on = true, g_hurt.watch = 1, g_hurt.dead = 0, g_hurt.written = 0, g_hurt.him[0] = 1010, g_hurt.him[1] = 50, g_hurt.him[2] = 10;
                for (HurtAsk& q : g_hurt.ask) q = {};
                if (k == 0) memset(bullet[7], 0, 0x300), HtPut(bullet[7], 0x48, Rd<BYTE*>(a, 0x108) + 0x20), bullet[7][0x19C] = 1, HtPut(bullet[7], 0x130, 1000.0f), HtPut(bullet[7], 0x134, 50.0f), HtPut(bullet[7], 0x138, 11.0f), HtPut(bullet[7], 0x140, 1020.0f), HtPut(bullet[7], 0x144, 50.0f), HtPut(bullet[7], 0x148, 11.0f), BulletHitsHook(bullet[7]);
                if (k == 1) BlowHook(a, c, 1, 33, nullptr, nullptr, nullptr, nullptr, nullptr, dir, 1, 2, 8, nullptr, 0);
                if (k == 2) BlastHook(a, c, 3, 33, nullptr, nullptr, nullptr, nullptr, dir, 1, 2, 8, nullptr);
                if (k == 3) SweepHook(a, c, d, 0.1f, 33, nullptr, nullptr, nullptr, nullptr, nullptr, dir, 8);
                if (k == 4) RodHook(a, c, d, u, 33, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr);
                const HurtAsk& q = g_hurt.ask[0];
                noted += q.ready == 2;
                if (who == HtId(1)) right = right && q.ready == 2 && q.way == static_cast<HurtWay>(k + 1) && q.who == who && q.attack == 700 && (k == 0 || (q.amount == 33 && q.from[0] == 1008.8)) && (k != 1 && k != 2 ? fabsf(q.push[1]) < 0.01f : q.push[1] == 12);
            }
        Check(right && noted == 5, "hurt: at the five places in the game themselves an enemy's attack is noted with its way, amount and push, a player's or nobody's never");
        g_hurt = kept_hurt, g_hits_of.bullet.call_original = bullet_was;
    }
    {
        const auto kept_hurt = g_hurt;
        g_hurt.watch = 1, g_hurt.dead = 0, memset(static_cast<void*>(g_ht_got), 0, sizeof(g_ht_got));
        g_hurt.hook[0].call_original = reinterpret_cast<void*>(&HtBlowGame);
        const double c[3] = {};
        const int got = BlowHook(reinterpret_cast<BYTE*>(0x10), c, 1, 1, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, 0, 1, 0, nullptr, 0);
        Check(got == 7 && g_ht_got[0] == 0x10 && g_hurt.dead, "hurt: after a fault of its own the game's blow goes on as ever, and only this part stops");
        g_hurt = kept_hurt;
    }
    {
        const auto s_was = g_echo.s;
        const bool two_was = g_two_pcs, open_was = g_pair.open, stands_was = g_his_stands;
        const auto seen_was = g_pair.seen;
        const auto role_was = g_pair.wire.pair.role;
        const auto gone_was = g_pair.gone;
        const auto phase_was = g_leave.phase;
        const auto body_all = g_body.leaving;
        void* const model_was = g_echo.sam_model;
        const Line* const line_was = g_net.play;
        const LONG net_dead = g_net.dead, elsewhere = g_guest_elsewhere;
        static Line line;
        static BYTE co[0x200];
        BYTE* const co_was = Global(kAreaCoordinator);
        line = {}, line.state = LineState::Open, line.ready = true, co[0xA8] = 1, SetGlobal(kAreaCoordinator, co);
        const auto fresh = [&](PairRole role) {
            g_echo.s.bits0 = 0, g_two_pcs = true, g_pair.open = true, g_pair.seen = LineState::Open, g_pair.wire.pair.role = role, g_pair.gone = Gone::No, g_leave.phase = LeavePhase::Idle, g_body.leaving = false, g_his_stands = false;
            g_echo.sam_model = guest.sam, g_echo.sam_entity = guest.sam, g_body.entity = guest.entity, g_net.play = &line, g_net.dead = 0, g_guest_elsewhere = 0, line.state = LineState::Open, co[0xA8] = 1;
        };
        int bad = 0;
        for (PairRole role : {PairRole::Host, PairRole::Join}) {
            const bool owner = role == PairRole::Host;
            fresh(role);
            const HurtIn a = HurtInNow(true);
            bad += !a.tells || !a.plays;
            const auto off = [&](auto change, bool other = false) { fresh(role), change(); const HurtIn b = HurtInNow(!other); bad += b.tells || b.plays; };
            fresh(role), g_echo.s.bits0 = 1ll << 2;
            const HurtIn menu = HurtInNow(true);
            bad += !menu.tells || !menu.plays;
            for (int bit : {3, 6, 7, 13, 14, 24, 30, 31}) off([&] { g_echo.s.bits0 = 1ll << bit; });
            off([&] { g_leave.phase = static_cast<LeavePhase>(static_cast<int>(LeavePhase::Idle) + 1); }), off([&] { g_two_pcs = false; }), off([&] { line.state = LineState::Closed; }), off([&] { g_echo.sam_entity = nullptr; });
            off([&] { g_echo.sam_model = nullptr; }), off([&] { co[0xA8] = 0; }), off([&] { g_his_stands = true; }), off([] {}, true), off([&] { g_pair.open = false; });
            if (owner) off([&] { g_pair.gone = Gone::NoWorld; });
            for (int i = 0; i < 2; ++i) {
                fresh(role), i ? void(g_body.leaving = true) : void(g_body.entity = nullptr);
                bad += HurtInNow(true).tells;
            }
            fresh(role), g_guest_elsewhere = 1;
            const HurtIn far_off = HurtInNow(true);
            bad += far_off.plays || far_off.tells;
        }
        Check(!bad, "hurt: both tell what their own enemies do and both are hit by the other's; nothing alone, in a pause, scene, room, travel, on the title, while leaving, or with nobody there");
        g_echo.s = s_was, g_two_pcs = two_was, g_pair.open = open_was, g_pair.seen = seen_was, g_pair.wire.pair.role = role_was, g_pair.gone = gone_was, g_leave.phase = phase_was, g_body.leaving = body_all, g_his_stands = stands_was;
        g_echo.sam_model = model_was, g_net.play = const_cast<Line*>(line_was), g_net.dead = net_dead, g_guest_elsewhere = elsewhere, SetGlobal(kAreaCoordinator, co_was);
    }

    PutBack(img + kEntityOfId, find, 14), PutBack(img + kMakeAttack, make, 14), PutBack(img + 0x129DE0, take, 14), PutBack(img + 0xABF2B0, rate, 14);
    for (int i = 0; i < 6; ++i) SetGlobal(locks[i].at, Rd<void*>(kept_locks[i], 0));
    SetGlobal(0x623DEB0, Rd<void*>(kept[0], 0)), SetGlobal(kAttackTable, Rd<void*>(kept[1], 0));
    g_feet.body_ray = ray_was, g_feet.dead = feet_was, g_echo.sam_entity = static_cast<BYTE*>(sam_was), g_body.entity = static_cast<BYTE*>(body_was), g_solid.wide = wide_was;
}
