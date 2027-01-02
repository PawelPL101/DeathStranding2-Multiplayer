#pragma once

constexpr int kRpNodes = 60;
struct RpWorld {
    alignas(16) BYTE m[0x900];
    uint64_t names[8];
    BYTE* all[8];
    int count;
    struct Anchor {
        alignas(16) BYTE b[0x8B0], thing[0x400], part[0x720], card[0x4570], data[0x100];
        BYTE node[kRpNodes * kRopeNode];
        float each[kRpNodes];
        float answer[kRpNodes][4];
        int late, steps, one_hand, throws;
        float thrown[6];
        bool skipped_a_step;
    } a[3];
};
static RpWorld* g_rp = nullptr;
static int g_rp_spoiled = 0;
static BYTE* RpFind(BYTE* m, int number) {
    for (int i = 0; i < g_rp->count; ++i)
        if (m == g_rp->m && g_rp->all[i] && Rd<int>(g_rp->all[i], 0x70) == number) return g_rp->all[i];
    return nullptr;
}
static void RpOwnHands(BYTE* s) {
    if (Rd<BYTE*>(s - kRopeIn, 0x80)) return;
    ++g_rp_spoiled;
    const float bad[4] = {-1e7f, 3e8f, 0, 0};
    memcpy(s + 0x490, bad, 16), memcpy(s + 0x4A0, bad, 16);
}
static int g_rp_removed;
static void RpRemove(int) { ++g_rp_removed; }
static float* RpAt(BYTE* list, int i) { return reinterpret_cast<float*>(list + i * kRopeNode + 0x10); }
static void RpAdd(RpWorld& w, int number, int owner, double x, double y, double z) {
    const int i = w.count++;
    RpWorld::Anchor& a = w.a[i];
    const uint64_t name = 0x1Full << 56 | static_cast<uint64_t>(i) << 41 | 99;
    Put(a.b, 0, U(g_img + kRopeBuilding)), Put(a.b, 0x68, name), PutD(a.b, 0x130, x), PutD(a.b, 0x138, y), PutD(a.b, 0x140, z);
    a.b[0x28] = kRopeKind, a.b[0x30] = static_cast<BYTE>(owner), memcpy(a.b + 0x70, &number, 4);
    Put4(a.b, 0x420, kRpNodes), Put(a.b, 0x428, U(a.node)), Put(a.b, 0x430, U(a.thing + 0x20));
    for (int k = kRopeShape; k < 0x89C; ++k) a.b[k] = static_cast<BYTE>(k * 5 + number);
    Put(a.thing, 0x330, U(a.part + 0x20)), Put(a.thing, 0x350, U(a.b));
    BYTE* const p = a.part;
    Put(p, 0, U(g_img + kRopePart)), Put(p, 0x38, 0x1000), Put(p, 0x40, U(a.card)), Put(p, 0x48, U(a.thing)), Put(p, 0x110, U(a.b + 0x420)), Put(p, 0x120 + 8, U(a.data)), Put(p, 0x140, U(a.b + 0x420));
    Put(p, 0x120 + 0x90, U(p)), Put(p, 0x120 + 0x50, U(a.each));
    Put4(a.data, 0x4C, 0.5f), Put4(a.data, 0x20, kRpNodes);
    Put4(p, 0x194, kRpNodes), Put4(p, 0x198, kRpNodes), Put4(p, 0x1A4, 0x10), Put4(p, 0x1B8, 1), p[0x710] = 0x48 | 2, Put4(p, 0x604, 3), Put4(p, 0x608, 7), Put4(p, 0xD0, kRpNodes - 1);
    const double top[3] = {x, y, z + 1};
    PutHand(p, 0x5F0, top);
    for (int k = 0; k < kRpNodes; ++k) {
        float* const at = RpAt(a.node, k);
        at[0] = static_cast<float>(x + k * 0.4), at[1] = static_cast<float>(y), at[2] = static_cast<float>(z + 1 - k * 0.3), at[3] = at[2];
        memcpy(a.node + k * kRopeNode + 0x90, at, 16), Put4(a.node, static_cast<size_t>(k) * kRopeNode, 1);
        a.each[k] = 0.5f;
    }
    const double old[3] = {x + 1, y, z};
    for (int k = 0; k < 2; ++k) PutHand(p, 0x1C0 + static_cast<size_t>(k) * 0x20, old), Put4(p, 0x1D0 + static_cast<size_t>(k) * 0x20, 40 + k);
    Put4(p, 0x580, 2);
    w.names[i] = name, w.all[i] = a.b, Put4(w.m, 0x30, w.count);
}
static void RpFresh(RpWorld& w) {
    memset(static_cast<void*>(&w), 0, sizeof(w));
    Put(w.m, 0x38, U(w.names)), Put(w.m, 0x48, U(w.all));
}
static void RpStep(RpWorld::Anchor& a) {
    BYTE *const p = a.part, *const s = p + kRopeIn;
    if (a.late && !--a.late) a.card[0x455E] = 1;
    if ((p[0x710] & 0x48) != 0x48 || Rd<BYTE*>(a.b, 0x430) != a.thing + 0x20) return;
    if (!a.b[0x8A1] && !(p[0x710] & 1)) return;
    ++a.steps;
    if (p[0x708] && !(p[0x710] & 4)) {
        memcpy(a.thrown, p + 0xE0, 20), a.thrown[5] = p[0x711] & 1 ? Rd<float>(p, 0x70C) : 0, ++a.throws;
        p[0x711] &= ~1, Put4(p, 0x70C, 0), p[0x708] = 0, a.card[0x455E] = 0, a.late = 0;
        for (int i = 1; i < kRpNodes; ++i) {
            float* const at = RpAt(a.node, i);
            at[0] = Rd<float>(p, 0x5F0) + a.thrown[0] * 0.5f * static_cast<float>(i), at[1] = Rd<float>(p, 0x5F4) + a.thrown[1] * 0.5f * static_cast<float>(i), at[2] = Rd<float>(p, 0x5F8) - 1;
        }
        reinterpret_cast<void (*)(BYTE*, int)>(g_img + kRopeClean)(s, 0);
        a.b[0x8A1] = 0;
        return;
    }
    if (Rd<uint32_t>(p, 0x1A4) & 4) {
        if (a.card[0x455E])
            for (int i = 1; i < Rd<int>(p, 0x198); ++i) memcpy(RpAt(a.node, i), a.answer[i], 16);
        a.card[0x455E] = 0;
    }
    uint32_t f = Rd<uint32_t>(p, 0x1B8);
    if (f & 0x200) {
        ++a.one_hand;
        int n = 0;
        while (n < Rd<int>(p, 0x580) && Rd<int>(p, 0x1D0 + static_cast<size_t>(n) * 0x20) < Rd<int>(p, 0x600)) ++n;
        Put4(p, 0x580, n), Put4(p, 0x194, Rd<int>(p, 0x600));
    } else if (f & 2) {
        a.skipped_a_step = a.skipped_a_step || !a.one_hand;
        reinterpret_cast<void (*)(BYTE*)>(g_img + kRopeHands)(s);
        const bool a_first = (f & 0xC) != 0xC || (f & 0x10);
        const size_t hand[2] = {a_first ? 0x5B0u : 0x5C0u, a_first ? 0x5C0u : 0x5B0u};
        float from[3];
        memcpy(from, p + 0x5F0, 12);
        int at = 0;
        const auto lay = [&](const BYTE* to_) {
            float to[3];
            memcpy(to, to_, 12);
            const float d = sqrtf((to[0] - from[0]) * (to[0] - from[0]) + (to[1] - from[1]) * (to[1] - from[1]) + (to[2] - from[2]) * (to[2] - from[2]));
            int n = static_cast<int>(ceilf(d / 0.5f));
            n = !(d < 1000) || at + n > kRpNodes - 2 ? kRpNodes - 2 - at : n < 1 ? 1 : n;
            for (int i = 1; i <= n; ++i)
                for (int k = 0; k < 3; ++k) RpAt(a.node, at + i)[k] = from[k] + (to[k] - from[k]) * static_cast<float>(i) / static_cast<float>(n);
            at += n, memcpy(from, to, 12);
        };
        for (int i = 0; i < Rd<int>(p, 0x580); ++i) lay(p + 0x1C0 + i * 0x20), Put4(p, 0x1D0 + static_cast<size_t>(i) * 0x20, at);
        for (int i = 0; i < 2; ++i)
            if (f & (hand[i] == 0x5B0 ? 4u : 8u)) lay(p + hand[i]), Put4(p, hand[i] == 0x5B0 ? 0x604 : 0x608, at);
        Put4(p, 0x194, at + 1);
        for (int i = at + 1; i < Rd<int>(p, 0x198); ++i)
            if (!Rd<int>(a.node, static_cast<size_t>(i) * kRopeNode)) RpAt(a.node, i)[0] = from[0], RpAt(a.node, i)[1] = from[1], RpAt(a.node, i)[2] = from[2] - (i - at) * 0.5f;
        memcpy(p + 0x5A0, from, 12);
    }
    if (f & 1) {
        if (!a.late && !a.card[0x455E]) {
            for (int i = 0; i < kRpNodes; ++i) memcpy(a.answer[i], RpAt(a.node, i), 16);
            a.late = 3;
        }
    }
    a.b[0x8A1] = 0;
}
static double RpOff(const RpWorld::Anchor& a, int i, const double* v) { return i > 0 && i < kRpNodes ? RopeAway(a.node + static_cast<size_t>(i) * kRopeNode + 0x10, v) : 1e9; }
static bool RpSame(const RpWorld::Anchor& a, const RpWorld::Anchor& b) {
    return !memcmp(a.b, b.b, sizeof(a.b)) && !memcmp(a.part, b.part, sizeof(a.part)) && !memcmp(a.node, b.node, sizeof(a.node)) && !memcmp(a.each, b.each, sizeof(a.each));
}

static void RopeRehearsal(BYTE* img) {
    Check(g_rope.on && g_rope.hands.target == img + kRopeHands && g_rope.hands.target[0] == 0xE9, "rope: the game's code is as it was read");
    {
        bool off = true;
        const Detour hook = g_rope.hands, second = g_rope.part_of;
        static NearPage page;
        page.Allocate(img, g_echo.size);
        PutBack(img + kRopeHands, reinterpret_cast<const BYTE*>(&hook.original8), 8), PutBack(img + kRopePartOf, reinterpret_cast<const BYTE*>(&second.original8), 8);
        PrepareRope(page);
        const bool as_read = g_rope.on;
        for (uint32_t at : {0x12B9900u, 0x12B993Bu, 0x12B9953u, 0x12B9E9Fu, 0x1164069u, 0x116442Fu, 0xDBF534u, 0x116451Eu, 0x1164310u, 0x12C404Eu, 0x12C6525u, 0x12C6F22u, 0x12ECC62u, 0x12ED1B5u, 0x12ED1C7u}) {
            DWORD old;
            VirtualProtect(img + at, 1, PAGE_EXECUTE_READWRITE, &old), img[at] ^= 1;
            PrepareRope(page), off = off && !g_rope.on;
            img[at] ^= 1, VirtualProtect(img + at, 1, old, &old);
        }
        g_rope.hands = hook, g_rope.part_of = second, g_rope.on = true;
        const BYTE* const jump = reinterpret_cast<const BYTE*>(&hook.patched8);
        PutBack(img + kRopeHands, jump, 8), PutBack(img + kRopePartOf, reinterpret_cast<const BYTE*>(&second.patched8), 8);
        Check(as_read && off, "rope: one byte that differs, and only this part stays off");
    }
    BYTE find[14], manager[8];
    memcpy(find, img + kBuildFind, 14), memcpy(manager, img + kBuildings, 8);
    StandIn(kBuildFind, reinterpret_cast<const void*>(&RpFind));
    void* const own = g_rope.hands.call_original;
    g_rope.hands.call_original = reinterpret_cast<decltype(g_rope.hands.call_original)>(&RpOwnHands);
    static Build builds_was[kBuilds];
    memcpy(static_cast<void*>(builds_was), g_builds.his, sizeof(builds_was));

    static RpWorld host, guest, before;
    static Rope away;
    alignas(16) static BYTE sam[0x800], my_sam[0x800];
    static Tables out, in;
    static Courier way, back;
    static BYTE empty[8];
    for (Table* t : {out.table, in.table})
        for (int k = 0; k < 19; ++k) t[k].first = empty, t[k].stride = 8, t[k].slots = 1, t[k].live = [](const Table&, const BYTE*, int, uint64_t* key) { return *key = 0, false; };
    out.tables = in.tables = 19, SetRopeTableAt(&out, away.mine, &away), SetRopeTableAt(&in, g_rope.his, &g_rope);
    Check(OpenTables(&out) && OpenTables(&in) && out.tables == 32 && OpenCourier(&way) && OpenCourier(&back), "rope: it has its list, and an entry fits");
    const int left = 39, right = 9;
    memcpy(sam + 0x774 + 24, &left, 4), memcpy(sam + 0x774 + 12, &right, 4);

    LONG64 now = 1000 * g_echo.freq;
    const LONG64 step = g_echo.freq / 60, ahead = g_time_ahead;
    constexpr int kLag = 8;
    double hand[2][3] = {}, past[64][2][3] = {};
    int at = 0, state = 1, on = -1;
    uint32_t bits = 0;
    bool woken = false, open = true, shown = true, two = true, leaving = false, here = true, sound = true, frozen_card = false;
    const auto fresh = [&] {
        RpFresh(host), RpFresh(guest);
        RpAdd(host, 5000, 0, 100, 50, 20), RpAdd(guest, 5000, 0, 100, 50, 20);
        RpAdd(host, 11500, 1, 200, 50, 20), RpAdd(guest, 12700, 2, 200, 50, 20);
        RpAdd(host, 12050, 2, 300, 50, 20), RpAdd(guest, 11900, 1, 300, 50, 20);
    };
    bool mapped = true;
    const auto numbers = [&](bool of_host) {
        for (int i = 0; i < 2; ++i) g_builds.his[i].state = 0;
        if (mapped) g_builds.his[0].state = 2, g_builds.his[0].number = of_host ? 11900u : 11500u, g_builds.his[0].number_here = of_host ? 12050 : 12700;
    };
    const auto one = [&] {
        now += step, ++at;
        RopeIn n = {};
        g_rp = &guest, SetGlobal(kBuildings, guest.m), numbers(false);
        if (on >= 0) {
            BYTE* const p = guest.a[on].part;
            PutHand(p, 0x5B0, hand[0]), PutHand(p, 0x5C0, hand[1]), Put4(p, 0x1B8, 3u | bits);
        }
        memcpy(past[at % 64], hand, sizeof(hand));
        n.world = n.two = n.open = true, n.sam = sam, n.state = state, n.now = now, n.shown_at = now;
        TellRope(away, n, guest.m);
        if (open) {
            SendTables(&out, &way);
            static BYTE packet[4096];
            const int size = PutParcels(&way, now, g_echo.freq / 10, packet, sizeof(packet));
            sound = GetParcels(&back, packet, size, false, true) >= 0 && sound;
            while (const Parcel* q = NextParcel(&back)) sound = TakeParcel(&in, q->data, q->bytes, 0) && sound, Opened(&back);
            GetParcels(&way, packet, PutParcels(&back, now, g_echo.freq / 10, packet, sizeof(packet)), true, false);
        }
        g_rp = &host, SetGlobal(kBuildings, host.m), numbers(true);
        n = {}, n.world = here, n.two = two, n.open = open && two, n.shown = shown, n.leaving = leaving, n.sam = my_sam, n.state = 1, n.now = now, n.shown_at = now - kLag * step;
        n.hands = g_rope.his[0].state == 2, memcpy(n.hand, past[(at - kLag + 64) % 64], sizeof(n.hand));
        if (woken) for (RpWorld::Anchor& a : host.a) a.b[0x8A1] = 1;
        RopeStep(g_rope, n);
        for (RpWorld::Anchor& a : host.a) RpStep(a);
        (void)frozen_card;
    };
    const auto run = [&](int steps) { while (steps-- > 0) one(); };
    const float corner[2][3] = {{0.9f, 0.4f, 0.7f}, {1.6f, 0.8f, -0.5f}};
    const auto grab = [&](int which) {
        on = which, state = kOnRope, bits = 0x208;
        BYTE* const p = guest.a[which].part;
        const double x = Rd<double>(guest.a[which].b, 0x130);
        p[0x710] |= 1, Put(p, 0x80, U(sam)), Put4(p, 0x580, 0), Put4(p, 0x604, 4), Put4(p, 0x608, 6);
        const double low[3] = {x + 2, 51, 18}, high[3] = {x + 2, 51.1, 18.5};
        memcpy(hand[0], high, 24), memcpy(hand[1], low, 24);
        run(30);
        bits = 0x1C;
        for (int i = 0; i < 2; ++i) {
            const double c[3] = {x + corner[i][0], 50.0 + corner[i][1], 20.0 + corner[i][2]};
            PutHand(p, 0x1C0 + static_cast<size_t>(i) * 0x20, c), Put4(p, 0x1D0 + static_cast<size_t>(i) * 0x20, 2 + i);
        }
        Put4(p, 0x580, 2);
    };
    const auto drop = [&] {
        if (on >= 0) guest.a[on].part[0x710] &= ~1, Put(guest.a[on].part, 0x80, 0);
        on = -1, state = 1, run(7);
    };
    const auto goes = [&] { shown = false, run(12), drop(), shown = true, run(12); };
    const auto lies = [&] { run(static_cast<int>(kRopeFlies * 60) + 2); };
    const auto through = [&](const RpWorld::Anchor& a) {
        const double(*const h)[3] = past[(at - kLag + 64) % 64];
        const int na = Rd<int>(a.part, 0x604), nb = Rd<int>(a.part, 0x608), low = na > nb ? na : nb;
        const double* const lower = na > nb ? h[0] : h[1];
        bool hangs = low + 4 < kRpNodes;
        for (int i = low + 1; i < kRpNodes && hangs; ++i) hangs = fabs(RpAt(const_cast<BYTE*>(a.node), i)[0] - lower[0]) < 0.01 && RpAt(const_cast<BYTE*>(a.node), i)[2] < lower[2] - 0.4;
        return hangs && RpOff(a, na, h[0]) < 0.01 && RpOff(a, nb, h[1]) < 0.01;
    };

    fresh(), memcpy(static_cast<void*>(&before), &host, sizeof(host));
    run(20);
    Check(RpSame(host.a[0], before.a[0]) && !host.a[0].steps, "rope: nobody hangs on it: it is not touched, and it sleeps");
    grab(0);
    const bool one_hand = g_rope.phase == 1 && host.a[0].one_hand > 5 && Rd<uint32_t>(host.a[0].part, 0x1B8) & 0x200;
    run(20);
    RpWorld::Anchor& a = host.a[0];
    Check(through(a) && one_hand, "rope: it runs through both hands of the other player, where they are shown, and what is below them hangs free");
    Check(!a.skipped_a_step && Rd<uint32_t>(a.part, 0x1B8) == (0x1Fu), "rope: taken with one hand first and with both after the rope made a step, as the game does it");
    bool bent = Rd<int>(a.part, 0x580) == 2;
    for (int i = 0; i < 2; ++i) {
        const double c[3] = {100.0 + corner[i][0], 50.0 + corner[i][1], 20.0 + corner[i][2]};
        bent = bent && RopeAway(a.part + 0x1C0 + i * 0x20, c) < 0.01 && RpOff(a, Rd<int>(a.part, 0x1D0 + static_cast<size_t>(i) * 0x20), c) < 0.01;
    }
    Check(bent, "rope: it bends over the same edges as on his PC; bends of its own are gone");
    Check(!g_rp_spoiled && g_rope.skipped > 10 && !Rd<void*>(a.part, 0x80), "rope: the game does not look for the arms of a holder that is not there, and no player of this PC is entered as one");
    {
        bool follows = true;
        for (int i = 0; i < 120; ++i) {
            for (int k = 0; k < 2; ++k) hand[k][2] -= 0.02, hand[k][0] += 0.004;
            one(), follows = follows && through(a);
        }
        Check(follows, "rope: he climbs down two metres: in every step it goes through his hands");
        bits = 0x18;
        int changed = -1;
        for (int i = 0; i < 20; ++i)
            if (one(), changed < 0 && !(Rd<uint32_t>(a.part, 0x1B8) & 4)) changed = i;
        bits = 0xC, run(20);
        if (changed != kLag) printf("      (the hand let go after %d steps)\n", changed);
        Check(changed == kLag && (Rd<uint32_t>(a.part, 0x1B8) & 0x3C) == 0xC && through(a), "rope: a hand lets go at the moment he is shown doing it, and the order of his hands is his");
        BYTE* const p = guest.a[0].part;
        const double c[3] = {100.5, 50.2, 20.9};
        PutHand(p, 0x1C0, c), Put4(p, 0x580, 1), run(20);
        Check(Rd<int>(a.part, 0x580) == 1 && RopeAway(a.part + 0x1C0, c) < 0.01, "rope: his rope comes free of an edge, and so does mine");
        Put4(a.part, 0x580, 2), run(1);
        Check(Rd<int>(a.part, 0x580) == 1, "rope: a bend that only this PC finds is taken out again");
    }
    Check(!memcmp(host.a[1].part, before.a[1].part, sizeof(before.a[1].part)) && !host.a[1].steps && !host.a[2].steps, "rope: the other anchors are left alone");
    {
        bits = 0x2C, run(20);
        Check(!(Rd<uint32_t>(a.part, 0x1B8) & 0x20) && through(a), "rope: he holds still: the game here is not told, it would cut the rope off below his hands");
        const LONG64 since = g_rope.key;
        const int taken = g_rope.taken;
        BYTE* const q = guest.a[0].part;
        bool stays = true;
        for (int i = 0; i < 4; ++i) q[0x710] &= ~1, run(3), stays = stays && g_rope.phase == 2, q[0x710] |= 1, run(5), stays = stays && through(a);
        Check(stays && g_rope.key == since && g_rope.taken == taken && away.blinks >= 4, "rope: a hold that blinks on his PC is not let go: the rope does not lie anew each time");
        bits = 0xC, run(20);
        Check(RopeHidden(a.b, kRopeSearch) && !RopeHidden(host.a[1].b, kRopeSearch) && !RopeHidden(a.b, kRopeSearch + 0x2C2) && !RopeHidden(nullptr, kRopeSearch), "rope: one rope, one player: the game does not find the one he hangs on, and every other one it does");
        shown = false, run(12);
        const bool unseen = !g_rope.phase && RopeHidden(a.b, kRopeSearch);
        shown = true, run(20);
        Check(unseen && g_rope.phase == 2, "rope: nor while his body is not shown here");
    }
    drop(), run(12);
    Check(!g_rope.taken_by_him, "rope: he is off it: my Sam may take it again");
    const float way_x = static_cast<float>(hand[0][0] - 100), way_y = static_cast<float>(hand[0][1] - 50), way_long = sqrtf(way_x * way_x + way_y * way_y);
    const bool thrown = g_rope.phase == 3 && g_rope.throws == 1 && a.throws == 1 && fabsf(a.thrown[0] - way_x / way_long) < 0.01f && fabsf(a.thrown[1] - way_y / way_long) < 0.01f && !a.thrown[2] && fabsf(a.thrown[4] - way_long) < 0.05f && a.thrown[5] == 1;
    if (!thrown) printf("      (phase %d, throws %d %d, %.3f %.3f %.3f %.3f %.3f %.3f for %.3f %.3f %.3f)\n", g_rope.phase, g_rope.throws, a.throws, a.thrown[0], a.thrown[1], a.thrown[2], a.thrown[3], a.thrown[4], a.thrown[5], way_x / way_long, way_y / way_long, way_long);
    Check(thrown, "rope: he lets go: it is thrown away from the anchor, the way he hung, once, by the game's own throw");
    static BYTE landed[sizeof(a.node)];
    memcpy(landed, a.node, sizeof(landed));
    lies();
    const int asleep_at = a.steps;
    run(30);
    Check(g_rope.phase == 0 && !a.b[0x8A1] && a.steps == asleep_at && !(Rd<uint32_t>(a.part, 0x1B8) & 0x202) && !Rd<void*>(a.part, 0x80) && !(a.part[0x710] & 1) && !memcmp(landed, a.node, sizeof(landed)), "rope: five seconds later nobody holds it, it lies where it has landed, and it sleeps");
    grab(0), run(20);
    const bool twice = through(a);
    drop(), run(12);
    const bool thrown_too = g_rope.phase == 3 && a.throws == 2;
    lies(), run(12);
    Check(twice && thrown_too && g_rope.phase == 0 && !a.b[0x8A1], "rope: the same rope a second time");
    fresh(), memcpy(static_cast<void*>(&before), &host, sizeof(host));
    grab(0), run(20);
    const bool held_it = through(a);
    goes();
    Check(held_it && !a.throws && RpSame(a, before.a[0]) && !a.b[0x8A1] && g_rope.phase == 0, "rope: he is gone without letting go: byte by byte what it was before, and it sleeps");
    for (RpWorld* w : {&host, &before}) Put4(w->a[0].part, 0x1A4, 0x24);
    bool never_back = true;
    for (int i = 0; i < 4; ++i) grab(0), run(20 + i), goes(), a.b[0x8A1] = 1, run(6), never_back = never_back && RpSame(a, before.a[0]);
    Check(never_back, "rope: an answer of the graphics card that comes after he is gone does not bring his shape back");

    woken = true, grab(0), run(20);
    const bool awake = through(a) && g_rope.phase == 2 && Rd<int>(a.part, 0x580) == 2;
    woken = false, goes();
    Check(awake, "rope: also when the game wakes the rope in every step he holds it with both hands");
    {
        BYTE keep_remove[14];
        memcpy(keep_remove, img + kBuildRemove, 14), StandIn(kBuildRemove, reinterpret_cast<const void*>(&RpRemove));
        const auto to_go = [&](int which) {
            g_rp = &host, SetGlobal(kBuildings, host.m);
            Put(host.a[which].b, 0x38, 0x1000), g_rp_removed = 0;
            for (BuildGone& g : g_builds.gone) g = {};
            g_builds.gone[0].number = Rd<int>(host.a[which].b, 0x70);
            BuildIn n = {};
            n.world = true;
            for (int i = 0; i < 20; ++i) now += g_echo.freq, n.now = now, RemoveBuilds(g_builds, host.m, n);
            const int removed = g_rp_removed;
            const bool waits = g_builds.gone[0].number && !g_builds.gone[0].tries;
            g_builds.gone[0] = {}, Put(host.a[which].b, 0x38, Rd<uint64_t>(before.a[which].b, 0x38));
            return removed ? 1 : waits ? 0 : -1;
        };
        const bool on_was = g_rope.on;
        g_rope.on = true;
        grab(2), run(20);
        const int he = to_go(2);
        drop(), run(12);
        const int flies = to_go(2);
        lies();
        host.a[2].part[0x710] |= 1;
        const int me = to_go(2);
        host.a[2].part[0x710] &= ~1;
        const int nobody = to_go(2);
        g_rope.on = on_was;
        PutBack(img + kBuildRemove, keep_remove, 14);
        Check(!he && !flies && !me && nobody == 1, "rope: an anchor somebody hangs on is not taken away under him, neither under the other player nor under me; afterwards it goes");
    }

    fresh(), memcpy(static_cast<void*>(&before), &host, sizeof(host));
    grab(1), run(20);
    const bool mine = through(host.a[1]) && g_rope.his[0].whose == 2 && g_rope.number == 11500;
    goes(), grab(2), run(20);
    const bool his = through(host.a[2]) && g_rope.his[0].whose == 1 && g_rope.number == 12050 && !g_rope.by_place;
    goes();
    Check(mine && his && RpSame(host.a[1], before.a[1]) && RpSame(host.a[2], before.a[2]), "rope: the anchor is found by its number: the game's own, one I built, one he built");
    mapped = false, grab(2), run(20);
    const bool by_place = through(host.a[2]) && g_rope.by_place == 1;
    goes();
    PutD(host.a[2].b, 0x130, 303), grab(2), run(60);
    const bool nowhere = !g_rope.phase && g_rope.no_anchor == 1;
    drop(), run(12), PutD(host.a[2].b, 0x130, 300);
    Check(by_place && nowhere && RpSame(host.a[2], before.a[2]), "rope: an anchor without a common number is found by its place; with none there nothing happens");
    mapped = true;

    host.a[0].part[0x710] |= 1, Put(host.a[0].part, 0x80, U(my_sam)), Put4(host.a[0].part, 0x1B8, 1);
    memcpy(static_cast<void*>(&before.a[0]), &host.a[0], sizeof(before.a[0]));
    grab(0), run(60);
    const bool left_alone = RpSame(host.a[0], before.a[0]) && !g_rope.phase;
    drop(), run(12);
    Check(left_alone, "rope: my own Sam hangs on the same rope: nothing of it is touched");
    fresh(), memcpy(static_cast<void*>(&before), &host, sizeof(host));
    grab(0), run(20), host.a[0].part[0x710] |= 1, Put(host.a[0].part, 0x80, U(my_sam)), run(1);
    const uint32_t flags = Rd<uint32_t>(host.a[0].part, 0x1B8);
    memcpy(static_cast<void*>(&before.a[0]), &host.a[0], sizeof(before.a[0]));
    g_rope.lines = 0, run(1);
    Check(!g_rope.phase && !g_rope.part && Rd<uint32_t>(host.a[0].part, 0x1B8) == flags, "rope: my own Sam takes it from him: from then on it is the game's");
    drop(), run(12), g_rp_spoiled = 0;

    struct { const char* what; bool* flag; } ends[] = {{"he is not shown", &shown}, {"the line closes", &open}, {"this PC loads", &here}, {"nobody is there", &two}};
    bool all_back = true, all_again = true;
    for (auto& e : ends) {
        fresh(), memcpy(static_cast<void*>(&before), &host, sizeof(host));
        grab(0), run(20), *e.flag = false, run(1);
        const bool at_once = !memcmp(host.a[0].b + kRopeShape, before.a[0].b + kRopeShape, kRopeShapeBytes) && !g_rope.phase;
        run(12);
        if (!at_once || !RpSame(host.a[0], before.a[0])) all_back = false, printf("      (not put back: %s)\n", e.what);
        *e.flag = true, run(40), all_again = all_again && through(host.a[0]);
        drop(), run(12);
    }
    Check(all_back, "rope: he goes away, the line closes, this PC loads, nobody is there: the rope is as it was");
    Check(all_again, "rope: and when he is back while he still hangs there, it runs through his hands again");
    fresh(), memcpy(static_cast<void*>(&before), &host, sizeof(host));
    grab(0), run(20), leaving = true;
    for (int i = 0; i < kRopeShapeBytes; i += 7) host.a[0].b[kRopeShape + i] ^= 0x55;
    g_rp = &host, SetGlobal(kBuildings, host.m), numbers(true);
    RopeIn off = {};
    off.world = off.two = off.open = off.shown = off.leaving = true, off.sam = my_sam, off.now = now, off.shown_at = now;
    RopeStep(g_rope, off);
    bool saved_clean = !memcmp(host.a[0].node, before.a[0].node, sizeof(before.a[0].node)) && !memcmp(host.a[0].b + kRopeShape, before.a[0].b + kRopeShape, kRopeShapeBytes) &&
                       !memcmp(host.a[0].part + 0x1C0, before.a[0].part + 0x1C0, 0x3C4) && Rd<uint32_t>(host.a[0].part, 0x1B8) == 1;
    run(30);
    Check(saved_clean && RpSame(host.a[0], before.a[0]), "rope: I leave the game while he hangs there: before the save is asked for nothing of it is left, and he does not take it again");
    leaving = false, drop(), run(12);

    fresh(), memcpy(static_cast<void*>(&before), &host, sizeof(host));
    grab(0), run(20);
    Put(host.a[0].b, 0x430, 0), memset(host.a[0].b + kRopeShape, 0x77, kRopeShapeBytes), run(1);
    const bool shape = !memcmp(host.a[0].b + kRopeShape, before.a[0].b + kRopeShape, kRopeShapeBytes) && !memcmp(host.a[0].node, before.a[0].node, sizeof(before.a[0].node)) && !g_rope.phase;
    run(20), Put(host.a[0].b, 0x430, U(host.a[0].thing + 0x20)), memcpy(host.a[0].part, before.a[0].part, sizeof(before.a[0].part)), run(60);
    const bool taken_again = through(host.a[0]);
    goes();
    Check(shape && taken_again && RpSame(host.a[0], before.a[0]), "rope: its anchor is unloaded under him: the kept shape is the old one; it comes back, and he hangs on it again");
    grab(0), run(20), host.all[0] = nullptr, memcpy(static_cast<void*>(&before.a[0]), &host.a[0], sizeof(before.a[0]));
    const int gone = g_rope.gone;
    g_rp = &host, SetGlobal(kBuildings, host.m), numbers(true), off.leaving = false, off.now = now, off.shown_at = now, RopeStep(g_rope, off);
    Check(!g_rope.phase && g_rope.gone == gone + 1 && RpSame(host.a[0], before.a[0]), "rope: its anchor is gone: nothing is written to what it was");
    drop(), run(12);

    fresh(), memcpy(static_cast<void*>(&before), &host, sizeof(host));
    grab(0), run(20);
    for (int k = 0; k < 2; ++k) hand[k][0] += 400;
    run(20);
    const bool far_off = !g_rope.phase && RpSame(host.a[0], before.a[0]) && g_rope.too_far > 0;
    drop(), run(12);
    static RopeHeld good, bad;
    good = {}, good.state = 2, good.number = 5000, good.since = 5, good.bends = 1, good.flips = 1, good.flip[0] = {5, 0x1C, 0};
    const Table& t = in.table[31];
    const auto refused = [&](void (*spoil)(RopeHeld&)) { bad = good, spoil(bad); return !t.good(t, reinterpret_cast<const BYTE*>(&bad)); };
    const bool nonsense = t.good(t, reinterpret_cast<const BYTE*>(&good)) && refused([](RopeHeld& h) { h.whose = 3; }) && refused([](RopeHeld& h) { h.joint[1] = 80; }) && refused([](RopeHeld& h) { h.number = -4; }) &&
                          refused([](RopeHeld& h) { h.bends = 31; }) && refused([](RopeHeld& h) { h.bends = -1; }) && refused([](RopeHeld& h) { h.place[1] = NAN; }) && refused([](RopeHeld& h) { h.bend[0][2] = NAN; }) &&
                          refused([](RopeHeld& h) { h.bend[0][2] = 900; }) && refused([](RopeHeld& h) { h.flip[0].flags = 0x1001; }) && refused([](RopeHeld& h) { h.since = 0; });
    Check(far_off && nonsense && sound, "rope: hands that cannot reach it and numbers that make no sense: not shown, and the rope is as it was");

    {
        static BdWorld w;
        static Builds b;
        BYTE dropped[14];
        memcpy(dropped, img + kBuildDrop, 14), StandIn(kBuildDrop, reinterpret_cast<const void*>(&BdDrop));
        BdFresh(w, 5), g_bd = &w;
        BYTE* const o = BdAdd(w, kRopeKind, 1, 11001, 100);
        Put(o, 0x38, 0x1234560);
        BuildIn n = {};
        n.world = n.tells = n.all = true, n.now = now;
        const int reads = g_bd_reads;
        g_rope.phase = 2, g_rope.building = o;
        TellBuilds(b, w.m, n), n.now += 5 * g_echo.freq, TellBuilds(b, w.m, n);
        const bool waits = g_bd_reads == reads && b.mine[0].state == 1;
        g_rope.phase = 0, TellBuilds(b, w.m, n);
        Check(waits && g_bd_reads == reads + 1 && b.mine[0].state == 2, "rope: an anchor of mine is told to him only after he let go, with its own shape");
        PutBack(img + kBuildDrop, dropped, 14);
    }

    {
        fresh(), memcpy(static_cast<void*>(&before), &host, sizeof(host)), g_rp = &host, SetGlobal(kBuildings, host.m), numbers(true);
        static BYTE entity[0x200], model[0x100], file[0x40];
        static void* table[16];
        table[7] = reinterpret_cast<void*>(+[](BYTE*) -> BYTE* { return g_s_skeleton; });
        Put(entity, 0xC8, U(model)), Put(model, 0, U(img + kSkinnedModelVtable)), Put(model, 0x30, U(file)), Put(file, 0, U(table));
        BYTE* const entity_was = g_body.entity;
        const bool two_was = g_two_pcs;
        const auto seen_was = g_pair.seen;
        const Show show_was = g_show;
        const float mix_was = g_body.mix;
        const int state_was = g_ears.state;
        alignas(16) BYTE spot_was[0x40];
        memcpy(spot_was, g_body.spot, 0x40);
        static float pose_was[80 * 12];
        memcpy(pose_was, g_body.pose, sizeof(pose_was)), memcpy(g_body.pose, g_s_stand, sizeof(g_s_stand));
        const float lean[9] = {0, 1, 0, -0.5f, 0, 0.8660254f, 0.8660254f, 0, 0.5f};
        const double place[3] = {102, 51, 18};
        memcpy(g_body.spot, place, 24), memcpy(g_body.spot + 24, lean, 36);
        BYTE spot[0x40];
        memcpy(spot, g_body.spot, 0x40);
        const auto wire = [&](int steps) { for (; steps > 0; --steps) { g_time_ahead += step, RopeStep(true, my_sam, true); for (RpWorld::Anchor& x : host.a) RpStep(x); } };
        g_body.entity = entity, g_two_pcs = true, g_pair.seen = LineState::Open, g_ears.state = 1, g_body.mix = 0, g_show.live = Clock();
        RopeHeld& h = g_rope.his[0];
        h = {}, h.state = 2, h.number = 5000, h.joint[0] = 39, h.joint[1] = 9, h.since = 5, h.bent = 5, h.place[0] = 100, h.place[1] = 50, h.place[2] = 20, h.flips = 1, h.flip[0] = {5, 0x1C, 0};
        wire(10);
        double want[2][3];
        for (int i = 0; i < 2; ++i) {
            float v[3], turn[4];
            Whole(g_body.pose, g_s_bones, h.joint[i], v, turn), ToWorld(g_body.spot, v, want[i]);
        }
        const bool wired = g_rope.phase == 2 && RpOff(host.a[0], Rd<int>(host.a[0].part, 0x604), want[0]) < 0.01 && RpOff(host.a[0], Rd<int>(host.a[0].part, 0x608), want[1]) < 0.01 && Metres(want[0], want[1]) > 0.5;
        Check(wired && !memcmp(spot, g_body.spot, 0x40), "rope: the hands are those of the body that is shown, also when it leans far back; its place and turn are not touched");
        const int taken = g_rope.taken, let_go = g_rope.let_go, shifts = g_rope.shifts;
        const LONG64 began = h.since;
        bool kept = true;
        for (const int by : {1, -1, 3, 40, -25}) h.since += by, wire(3), kept = kept && g_rope.phase == 2 && g_rope.key == h.since;
        Check(kept && g_rope.taken == taken && g_rope.let_go == let_go && g_rope.shifts == shifts + 5, "rope: the clocks of the two PCs are measured anew while he holds it: it is still the same hold, and the rope does not lie anew");
        h.since = began + g_echo.freq, wire(30);
        Check(g_rope.phase == 2 && g_rope.let_go == let_go + 1 && g_rope.taken == taken + 1, "rope: a hold that began a second later is another one: he let go and took it again");
        static char text[1024];
        auto* const log_was = g_log_now;
        g_log_now = [](const char* f, ...) { va_list l; va_start(l, f), _vsnprintf_s(text, _TRUNCATE, f, l), va_end(l); };
        LogRope(), g_log_now = log_was;
        Check(strstr(text, "the rope of an anchor: on | ") && strstr(text, "his: runs through his hands; taken "), "rope: the log says whether his rope runs through his hands");
        g_leave.phase = LeavePhase::Clear, wire(1);
        const bool left_it = !g_rope.phase && !memcmp(host.a[0].b + kRopeShape, before.a[0].b + kRopeShape, kRopeShapeBytes);
        wire(8), g_leave.phase = LeavePhase::Idle;
        const bool clean = RpSame(host.a[0], before.a[0]);
        wire(40), g_pair.seen = LineState::Closed, wire(10);
        const bool closed = RpSame(host.a[0], before.a[0]);
        g_pair.seen = LineState::Open, g_two_pcs = false, wire(60);
        Check(left_it && clean && closed && RpSame(host.a[0], before.a[0]) && !g_rope.phase, "rope: Disconnect, a closed line, one PC alone: the rope is the game's own");
        g_two_pcs = true, wire(40);
        const bool held = g_rope.phase == 2;
        Put(host.a[0].part, 0x128, 0x10), wire(1);
        const bool fault = g_rope.dead && !g_echo.off;
        Put(host.a[0].part, 0x128, U(host.a[0].data)), wire(10);
        Check(held && fault && RpSame(host.a[0], before.a[0]) && !g_rope.phase, "rope: a fault inside it: only this part goes off, and the rope is put back");
        g_body.entity = entity_was, g_two_pcs = two_was, g_pair.seen = seen_was, g_show = show_was, g_body.mix = mix_was, g_ears.state = state_was;
        memcpy(g_body.spot, spot_was, 0x40), memcpy(g_body.pose, pose_was, sizeof(pose_was));
    }
    {
        const int state_was = g_ears.state;
        auto* const ray_was = g_feet.ray;
        auto* const body_ray_was = g_feet.body_ray;
        g_feet.ray = &SRay, g_feet.body_ray = &SBodyRay, g_s_world = 1;
        const auto stands = [&](int s) {
            ForgetFeet(), g_ears.state = s;
            for (int i = 0; i < 40; ++i) SSam(0, 0.02, 0), SHim(0, -1.4, floor(-1.4 / 0.3) * 0.17 + 0.17);
            return !memcmp(g_body.pose, g_s_stand, sizeof(g_s_stand)) && Rd<double>(g_body.spot, 16) == floor(-1.4 / 0.3) * 0.17 + 0.17;
        };
        const bool walks = !stands(1), hangs = stands(kOnRope);
        Check(walks && hangs && !Walks(kOnRope), "rope: on a rope his feet are not put on the ground, and he is not pushed aside by me");
        g_s_world = 0, g_ears.state = state_was, g_feet.ray = ray_was, g_feet.body_ray = body_ray_was, ForgetFeet();
    }

    const Detour hook = g_rope.hands;
    const Detour second_hook = g_rope.part_of;
    g_time_ahead = ahead, InterlockedExchange(&g_event_left_out, 0);
    g_rope = {}, g_rope.on = true, g_rope.part_of = second_hook, g_rope.hands = hook, g_rope.hands.call_original = static_cast<decltype(g_rope.hands.call_original)>(own);
    memcpy(static_cast<void*>(g_builds.his), builds_was, sizeof(builds_was));
    SetGlobal(kBuildings, Rd<void*>(manager, 0)), PutBack(img + kBuildFind, find, 14);
}
