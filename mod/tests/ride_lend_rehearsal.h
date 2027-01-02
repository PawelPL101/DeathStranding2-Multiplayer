#pragma once

static void LdSits(VhPair& p, int i, BYTE* v, bool on) { Put(v, 0x4B0, on ? 5 : ~0ull), p.rides[i] = on ? v : nullptr; }
static bool LdAside(const BYTE* v) { return !VhOf(v)->seen && (Rd<uint32_t>(v, 0x4E8) & 0x20) && (v[0x512] & 4) && (Rd<uint64_t>(v, 0x98) >> 9 & 1); }
static bool LdHere(const BYTE* v, double x) { return VhOf(v)->seen && !(Rd<uint32_t>(v, 0x4E8) & 0x20) && !(v[0x512] & 4) && fabs(Rd<double>(v, 0xE8) - x) < 0.01; }
static int LdMineOf(const VhPair& p, int i) {
    int n = 0;
    for (const RideMine& m : p.mine[i].ride) n += m.row.number && m.row.of;
    return n;
}

static void RideLendBothWays(BYTE* img, bool led) {
    const bool lead_was = g_lead_ride.on;
    g_lead_ride.on = led;
    static char text[256];
    const auto say = [&](const char* what) { return sprintf_s(text, "lend%s: %s", led ? "" : " without leading", what), text; };
    const auto lent_well = [&](const BYTE* his, const BYTE* mine) {
        return led ? VhOf(his)->seen && !(Rd<uint32_t>(his, 0x4E8) & 0x20) && !(his[0x512] & 4) && g_vh_lead[0].shown && g_vh_lead[0].mine && g_vh_lead[0].v == his && g_vh_lead[0].cover == g_vh_pair.shown[0] && fabs(Rd<double>(his, 0xE8) - Rd<double>(mine, 0xE8)) < 0.01 : LdAside(his);
    };
    const uint64_t fade[2] = {Rd<uint64_t>(img, 0x33AF800 + 0x1C8), Rd<uint64_t>(img, 0x33AB6B8 + 0x1C8)};
    VhIn(img);
    VhPair& p = g_vh_pair;
    p.wire = &LfWire, p.more = &LfStep, g_lf = {};
    VhStart(p), g_vh_world[0].visible = true;
    VhCar *const own = VhNew(g_vh_world[0], 1, 1, 100), *const level = VhNew(g_vh_world[0], 1, 0, 100), *const far_one = VhNew(g_vh_world[0], 2, 1, 100), *const shut = VhNew(g_vh_world[0], 2, 1, 100);
    VhPlace(own->b, 5020, 5000, 0), VhPlace(level->b, 5040, 5000, 0), VhPlace(far_one->b, 5400, 5000, 0), VhPlace(shut->b, 5060, 5000, 0), SetBits(shut->b, 0x4E8, 0x20);
    VhRun(p, 150);
    Check(VhKind(g_vh_world[1], 4) == 1 && VhHis(g_vh_world[1])->seen && Rd<double>(VhHis(g_vh_world[1])->b, 0xE8) == 5020 && p.mine[0].near_ones == 1, say("what stands near him is seen here although he has not ridden it; nothing of the level's, nothing far off or in a garage"));
    for (int i = 0; i < 20; ++i) VhPlace(VhNew(g_vh_world[0], i % 2 + 1, 1, 100)->b, 5000, 5060 + i * 8, 0);
    VhRun(p, 200);
    Check(VhKind(g_vh_world[1], 4) <= kRideRows && VhKind(g_vh_world[1], 4) >= 14 && p.mine[0].pushed_out == 0 && p.sound, say("with more than there is room for the first ones stay, and none pushes another out"));

    VhStart(p);
    VhCar* const truck = VhNew(g_vh_world[0], 1, 1, 100);
    BYTE* const t = truck->b;
    PutAt(t, 0xF20, 0.25f), VhPlace(t, 1000, 2000, 30), LdSits(p, 0, t, true), VhRun(p, 40), LdSits(p, 0, t, false), VhRun(p, 90);
    int slot;
    VhCar* s = VhOf(LfHis(p, 1, &slot));
    const bool clean = !s->wrecked && s->painted <= 1 && s->paint[2] <= 0.26f;
    for (int i = 0; i < 40; ++i) PutAt(t, 0xF20, 0.25f + i * 0.001f), PutAt(s->b, 0xF20, 0.7f), VhRun(p, 10);
    const bool rests = !s->wrecked && s->painted <= 1;
    PutAt(t, 0xF20, 0.6f), VhRun(p, 120);
    const bool dirtier = fabsf(s->paint[2] - 0.6f) < 0.01f && s->painted <= 2 && !s->wrecked;
    if (!clean || !rests || !dirtier) printf("      (%d %d %d: painted %d, %.2f, wrecked %d)\n", clean, rests, dirtier, s->painted, s->paint[2], s->wrecked);
    Check(clean && rests && dirtier, say("his looks as worn as his, painted once and not in each step, and never like a wreck"));
    t[0xF38] |= 4, VhRun(p, 120);
    const bool wreck = s->wrecked == 1;
    t[0xF38] &= 0xFB, VhRun(p, 120);
    Check(wreck && s->wrecked == 1 && !(s->b[0xF38] & 4), say("only when his has the look of a wreck this one gets it, and it goes when he has repaired his"));

    VhStart(p);
    VhCar* const his = VhNew(g_vh_world[0], 1, 1, 100);
    BYTE* const h = his->b;
    PutAt(h, 0x910, 90.0f), VhPlace(h, 1000, 2000, 30), LdSits(p, 0, h, true), VhRun(p, 40), LdSits(p, 0, h, false), VhRun(p, 90);
    BYTE* g = LfHis(p, 1, &slot);
    const bool open = g && p.his[1].stand[slot].open && !(Rd<uint32_t>(g, 0x4E8) & 4) && (g[0x500] & 1);
    LdSits(p, 1, g, true), VhRun(p, 90);
    Check(open && lent_well(h, g) && p.shown[0] == 7 && p.mine[0].lent == 1 && VhKind(g_vh_world[0], 4) == 0 && VhOf(g)->used && Rd<double>(h, 0xE8) == 1000, led ? say("I get on his, and on his PC his own goes along with me, and the picture of me driving it is hidden for it") : say("I get on his, and on his PC his own is put aside and only the picture of me driving it is to be seen"));
    for (int i = 0; i < 100; ++i) VhPlace(g, 1000 + i, 2000, 30), PutAt(g, 0x910, 90 - i * 0.2f), PutAt(g, 0x968, 500 - i * 1.0f), VhRun(p, 2);
    const bool on_way = lent_well(h, g) && VhOf(g)->seen && VhOf(g)->used && g_vh_world[1].made == 1 && !g_vh_world[1].taken;
    p.none[0] = p.both[0] = 0;
    int none = 0, both = 0;
    LdSits(p, 1, g, false);
    for (int i = 0; i < 200; ++i) VhRun(p, 1), none += !VhOf(h)->seen && p.shown[0] < 0, both += VhOf(h)->seen && p.shown[0] >= 0 && !(g_vh_lead[0].shown && g_vh_lead[0].cover == p.shown[0]);
    const bool back = LdHere(h, 1099) && fabsf(Rd<float>(h, 0x910) - 70) < 1.1f && fabsf(Rd<float>(h, 0x968) - 401) < 1.1f && p.mine[0].back == 1 && !p.mine[0].back_seen;
    const bool same = VhOf(g)->used && VhOf(g)->seen && g_vh_world[1].made == 1 && p.his[1].handed == 1 && !LdMineOf(p, 1) && !p.his[1].stand[slot].borrowed;
    if (!on_way || !back || !same || none || both > 1) printf("      (%d %d %d, none %d both %d, x %.2f life %.1f battery %.1f back %d/%d made %d handed %d of %d)\n", on_way, back, same, none, both, Rd<double>(h, 0xE8), Rd<float>(h, 0x910), Rd<float>(h, 0x968), p.mine[0].back, p.mine[0].back_seen, g_vh_world[1].made, p.his[1].handed, LdMineOf(p, 1));
    Check(on_way && back, say("I get off, and his own stands there with its life and its battery as I left them"));
    Check(same && !none && both <= 1, say("the one I drove goes on standing here, and on his PC there was no step with none and only one with two"));
    bool all = true;
    double x = 1099;
    for (int n = 0; n < 12; ++n) {
        g = LfHis(p, 1, &slot);
        all = all && g;
        if (!g) break;
        LdSits(p, 1, g, true), VhRun(p, 20 + n * 9), x += 7, VhPlace(g, x, 2000, 30), VhRun(p, 5), LdSits(p, 1, g, false), VhRun(p, 260);
        all = all && LdHere(h, x) && !RidesLent(p.mine[0]);
        LdSits(p, 0, h, true), VhRun(p, 60), all = all && (led || !LfHis(p, 1, &slot)), x += 5, VhPlace(h, x, 2000, 30), LdSits(p, 0, h, false), VhRun(p, 150);
        const BYTE* const now = LfHis(p, 1, &slot);
        if (!all || !now) {
            printf("      (round %d: %d, here %d, lent %d)\n", n, all, now != nullptr, RidesLent(p.mine[0]));
            for (int k = 0; k < 3; ++k) printf("      row %d: number %d serial %d how %d of %d | stands state %d number %d serial %d tries %d blocked %d waited %d | owner's number %d how %d of %d lent %d | mine %d of %d how %d\n", k, p.his[1].row[k].number, p.his[1].row[k].serial, p.his[1].row[k].how, p.his[1].row[k].of, p.his[1].stand[k].state, p.his[1].stand[k].number, p.his[1].stand[k].serial, p.his[1].stand[k].tries, p.his[1].stand[k].blocked, p.his[1].stand[k].waited, p.mine[0].ride[k].row.number, p.mine[0].ride[k].row.how, p.mine[0].ride[k].row.of, p.mine[0].ride[k].lent, p.mine[1].ride[k].row.number, p.mine[1].ride[k].row.of, p.mine[1].ride[k].row.how);
        }
        all = all && now && Rd<double>(now, 0xE8) == x;
        if (!all) break;
    }
    if (!all) return p.wire = nullptr, p.more = nullptr, g_lead_ride.on = lead_was, Check(false, say("twelve times")), VhOut(img, fade);
    Check(all && VhKind(g_vh_world[0], 1) == 1 && VhKind(g_vh_world[1], 4) == 1 && !g_vh_world[1].taken_with_rider && !g_vh_world[1].taken_twice, say("twelve times each drives it in turn, and there is always one of it on each PC"));
    g = LfHis(p, 1, &slot), LdSits(p, 1, g, true), VhRun(p, 60);
    for (int n = 0; n < 15; ++n) LdSits(p, 1, g, false), VhRun(p, 5 + n * 6), LdSits(p, 1, g, true), VhRun(p, 30);
    VhRun(p, 200);
    const bool still_on = VhOf(g)->used && lent_well(h, g);
    x += 30, VhPlace(g, x, 2000, 30), LdSits(p, 1, g, false), VhRun(p, 300);
    Check(still_on && LdHere(h, x) && !g_vh_world[1].taken_with_rider && VhKind(g_vh_world[1], 4) == 1, say("off and on again at once: it is never taken from under me, and comes back in the end"));

    g = LfHis(p, 1, &slot), LdSits(p, 1, g, true), LdSits(p, 0, h, true), VhRun(p, 200);
    const bool each = VhOf(g)->used && !p.mine[0].ride[0].lent && VhOf(h)->seen && p.mine[0].kept >= 1;
    LdSits(p, 1, g, false), VhRun(p, 200);
    const bool goes = led ? LfHis(p, 1, &slot) && g_vh_lead[1].shown && g_vh_lead[1].v == LfHis(p, 1, &slot) && fabs(Rd<double>(g_vh_lead[1].v, 0xE8) - Rd<double>(h, 0xE8)) < 0.01 && VhKind(g_vh_world[1], 4) == 1 : !LfHis(p, 1, &slot);
    LdSits(p, 0, h, false), VhRun(p, 200);
    Check(each && goes && LfHis(p, 1, &slot) && LdHere(h, x), led ? say("both get on in the same moment: the owner keeps it, and when I am off mine goes along with his") : say("both get on in the same moment: the owner keeps it, and when I am off mine goes"));

    g = LfHis(p, 1, &slot), LdSits(p, 1, g, true), VhRun(p, 60);
    for (int i = 0; i < 40; ++i) VhPlace(g, x + i, 2000, 30), VhRun(p, 2);
    VhRun(p, 30);
    const LONG no_save = g_rides.no_save;
    g_my_rides.ride[0].v = h, g_my_rides.ride[0].lent = 1;
    const bool saves = reinterpret_cast<bool (*)(BYTE*)>(img + kRideSaved)(h) && !(h[0x512] & 4) && g_rides.no_save == no_save;
    g_my_rides.ride[0].v = nullptr, g_my_rides.ride[0].lent = 0, VhRun(p, 2);
    Check(saves && lent_well(h, g), say("while I drive it his own goes into his save, not as one that is held asleep, and only his"));
    p.leaves[0] = true, p.plays[0] = false, VhRun(p, 3);
    const bool given = LdHere(h, x + 39) && !RidesLent(p.mine[0]) && p.mine[0].back_seen == 1;
    p.open = false, VhRun(p, 120);
    const bool sits = VhOf(g)->used && !VhOf(g)->going;
    LdSits(p, 1, g, false), VhRun(p, 30);
    if (!given || !sits || VhKind(g_vh_world[1], 4)) printf("      (given %d x %.1f of %.1f, sits %d, left %d)\n", given, Rd<double>(h, 0xE8), x + 39, sits, VhKind(g_vh_world[1], 4));
    Check(given, say("he leaves the game: his own stands where he saw me on it last, before his game saves"));
    Check(sits && !VhKind(g_vh_world[1], 4) && !g_vh_world[1].taken_with_rider, say("the line is lost: it is not taken from under me, and goes when I am off"));

    VhStart(p);
    VhCar* const bike = VhNew(g_vh_world[0], 2, 1, 100);
    VhPlace(bike->b, 900, 900, 10), LdSits(p, 0, bike->b, true), VhRun(p, 40), LdSits(p, 0, bike->b, false), VhRun(p, 90);
    g = LfHis(p, 1, &slot), LdSits(p, 1, g, true), VhRun(p, 60), VhPlace(g, 930, 900, 10), VhRun(p, 30);
    LdSits(p, 1, g, false), PutAt(g, 0x910, 0.0f), VhRun(p, 200);
    Check(!VhOf(bike->b)->going && VhOf(bike->b)->seen && !RidesLent(p.mine[0]) && (Rd<double>(bike->b, 0xE8) == 930 || Rd<double>(bike->b, 0xE8) == 900), say("it is wrecked while I have it: his own is back and whole"));
    VhStart(p), g_lf = {};
    VhCar* const hit = VhNew(g_vh_world[0], 1, 1, 100);
    VhPlace(hit->b, 900, 900, 10), LdSits(p, 0, hit->b, true), VhRun(p, 40), LdSits(p, 0, hit->b, false), VhRun(p, 90);
    g = LfHis(p, 1, &slot), LdSits(p, 1, g, true), VhRun(p, 30), PutAt(g, 0x918, 25.0f), VhRun(p, 60);
    const bool hurt = LfLife(g) == 75 && LfLife(hit->b) == 100;
    LdSits(p, 1, g, false), VhRun(p, 200);
    Check(hurt && LfLife(hit->b) == 75 && LfLife(LfHis(p, 1, &slot)) == 75, say("what hits it while I drive counts, and his own has it afterwards"));
    SetBits(hit->b, 0x4E8, 0x20), hit->b[0x512] |= 4;
    const bool aside = !OwnRide(hit->b);
    SetBits(hit->b, 0x4E8, 0, 0x20), hit->b[0x512] &= ~4;
    Check(aside && OwnRide(hit->b) && p.sound, say("what is put aside is in nobody's way"));
    p.wire = nullptr, p.more = nullptr, g_lead_ride.on = lead_was;
    VhOut(img, fade);
}
static void RideLendRehearsal(BYTE* img) { RideLendBothWays(img, true), RideLendBothWays(img, false); }
