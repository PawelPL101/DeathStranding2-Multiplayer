#pragma once

static uint64_t g_present_route[4][16], g_present_plan[300][16];
static int g_present_mine_off[300], g_present_open[4], g_present_which[300];
static void* PresentTestPart(void* parts, const void* type) {
    const int i = PuIndex(static_cast<BYTE*>(parts) - 0xA0);
    return type == g_echo.base + kTypeRoute ? g_present_which[i] < 0 ? nullptr : g_present_plan[i] : PuPart(parts, type);
}
static bool PresentTestOff(const BYTE* low) { return Rd<int>(low, 0x7D8) != 0; }
static bool PresentTestOpen(const BYTE* route) { return Rd<int>(route, 0x40) != 0; }

static void PresentRehearsal(BYTE* img) {
    static NearPage page;
    const bool room = page.mem || page.Allocate(img, 0x7000000);
    const auto ready = [&] { page.used = 0, PreparePresent(page); return g_present.on; };
    PreparePeople(), PreparePuppets();
    Check(room && ready(), "present: the game's code is as it was read");
    bool off = true;
    for (uint32_t at : {kPersonOff + 9, 0x1AF4720u, 0x1AF4753u, 0x1AF47E1u, kPersonSwitch + 5, 0x1BCD51Eu, 0x1BCD54Au, kRouteOpen + 4, 0x1AF7976u, 0x1AF79A5u, 0x1AF79EFu, 0x1AF7A24u, 0x1AF7CD3u, 0x1AF34B7u, 0x1BCCB59u, 0x1BCCC79u, kBanditLowVtable + 0x261, kBanditLowVtable + 0x269}) {
        DWORD old;
        VirtualProtect(img + at, 1, PAGE_EXECUTE_READWRITE, &old), img[at] ^= 1;
        off = off && !ready();
        img[at] ^= 1, VirtualProtect(img + at, 1, old, &old);
    }
    Check(off, "present: one byte that differs, and only this part stays off");
    Check(!PresentMarks(nullptr) && ready(), "present: switched off, it tells nothing");

    const struct { uint32_t at; const void* fn; } locks[] = {{0x2C173C0, reinterpret_cast<const void*>(&TryAcquireSRWLockExclusive)}, {0x2C173E8, reinterpret_cast<const void*>(&AcquireSRWLockExclusive)},
                                                            {0x2C173F0, reinterpret_cast<const void*>(&ReleaseSRWLockExclusive)}};
    BYTE kept_locks[3][8], kept[2][8], find[14];
    memcpy(kept[0], img + kNpcManager, 8), memcpy(kept[1], img + 0x623DEB0, 8), memcpy(find, img + kFindComponent, 14);
    for (int i = 0; i < 3; ++i) memcpy(kept_locks[i], img + locks[i].at, 8), SetGlobal(locks[i].at, locks[i].fn);
    StandIn(kFindComponent, reinterpret_cast<const void*>(&PresentTestPart));
    Present& p = g_present;
    p.hook.call_original = reinterpret_cast<void*>(&PresentTestOff), p.route_hook.call_original = reinterpret_cast<void*>(&PresentTestOpen);

    static People hp, gp;
    static Puppets hu, gu;
    PuWorld &host = g_pu_host, &guest = g_pu_guest;
    static uint64_t routes[2][4][16], plans[2][300][16];
    LONG64 now = 5000 * g_echo.freq;
    const auto use = [&](PuWorld& w) { g_pu = &w, PlUse(w), memcpy(g_present_plan, plans[&w == &guest], sizeof(g_present_plan)); };
    const auto says = [](PuWorld& w, int i, bool is_off) { const int v = is_off; memcpy(w.low[i] + 0x7D8, &v, 4); };
    const auto opens = [&](PuWorld& w, int r, bool open) { const int v = open; memcpy(reinterpret_cast<BYTE*>(routes[&w == &guest][r]) + 0x40, &v, 4); };
    const auto walks = [&](PuWorld& w, int i, int r) { Put(reinterpret_cast<BYTE*>(plans[&w == &guest][i]), 0x30, reinterpret_cast<uint64_t>(routes[&w == &guest][r])); };
    double far_x = 1000;
    bool knows = false, plays = true;
    const auto look = [&](PuWorld& w, People& pe, Puppets& pu, double me) {
        use(w);
        PeopleIn n = {};
        n.world = n.tells = true, n.now = now, n.area = 200, n.me[0] = me, n.me[1] = 50, n.knows_him = knows, n.told_at[0] = far_x, n.told_at[1] = 50;
        PeopleStep(pe, n);
        PuppetIn q = {};
        q.world = q.tells = true, q.now = now, memcpy(q.me, n.me, 24), memcpy(q.him, n.me, 24);
        PuppetsStep(pu, pe, q);
    };
    double host_x = 1000;
    const auto turn = [&] {
        now += g_echo.freq * 2;
        look(host, hp, hu, host_x), look(guest, gp, gu, 1000);
        memcpy(gp.his, hp.mine, sizeof(gp.his)), memcpy(gu.his, hu.mine, sizeof(gu.his)), memcpy(hp.his, gp.mine, sizeof(hp.his)), memcpy(hu.his, gu.mine, sizeof(hu.his));
        use(guest), PresentStep(p, gu, gp, plays, true, now);
    };
    PlFresh(host), PlFresh(guest);
    memset(g_present_which, 0, sizeof(g_present_which)), hp = {}, gp = {}, hu = {}, gu = {};
    int h[8], g[8];
    for (int i = 0; i < 8; ++i) h[i] = PuAdd(host, i, 980 + i * 4, i >= 5 ? 3 : i == 4 ? 4 : 0, 20 + i);
    for (int i = 7; i >= 0; --i) g[i] = PuAdd(guest, i, 980 + i * 4, i >= 5 ? 3 : i == 4 ? 4 : 0, 700 + i);
    const int alone = PuAdd(guest, 50, 1010, 0, 800);
    for (int i = 0; i < 8; ++i) says(host, h[i], i == 1 || i == 3), says(guest, g[i], i == 0 || i == 3);
    says(guest, alone, true);
    for (int i = 5; i < 8; ++i) walks(host, h[i], i == 7 ? 1 : 0), walks(guest, g[i], i == 7 ? 1 : 0), host.low[h[i]][0x570] = guest.low[g[i]][0x570] = 1;
    opens(host, 0, true), opens(guest, 1, true);
    const auto is_off = [&](int i) { return PersonOffHook(guest.low[i]); };
    const auto is_open = [&](int r) { return RouteOpenHook(reinterpret_cast<const BYTE*>(routes[1][r])); };

    Check(is_off(g[0]) && !is_off(g[1]) && !is_open(0) && is_open(1), "present: until the host has said something, my own story counts");
    turn();
    Check(p.running && !is_off(g[0]) && is_off(g[1]) && !is_off(g[2]) && is_off(g[3]), "present: who is there and who isn't follows the host's story, both ways");
    Check(is_off(alone), "present: whom the host does not know stays as my own story has him");
    Check(is_open(0) && !is_open(1) && !is_open(2) && p.routes_open == 1 && p.routes_shut == 1, "present: porters go out when the host's route is open, and stay in when it is shut");
    const int dead = 3, up = 1;
    memcpy(guest.low[g[0]] + 0x2D8, &dead, 4);
    const bool dead_mine = is_off(g[0]);
    memcpy(guest.low[g[0]] + 0x2D8, &up, 4);
    Check(dead_mine && !is_off(g[0]), "present: the dead are left to my own game");
    says(guest, g[4], true), says(host, h[4], true);
    const bool four_there = !is_off(g[4]);
    host.low[h[4]][0x68] = 4, says(guest, g[4], false), turn();
    const bool four_sent = is_off(g[4]);
    host.low[h[4]][0x68] = 0, says(host, h[4], false), turn();
    Check(four_there && four_sent && !is_off(g[4]), "present: a boss's men are there when they are there at the host's, whatever the story says, and gone when the boss has sent them away");
    turn();
    Check(!guest.low[g[5]][0x7CA] && !guest.low[g[7]][0x7CA], "present: while both keep their porters in, none is sent out");
    host.low[h[5]][0x570] = 0, host.low[h[7]][0x570] = 0, turn();
    Check(guest.low[g[5]][0x7CA] == 1 && !guest.low[g[6]][0x7CA] && !guest.low[g[7]][0x7CA], "present: a porter who is out there is sent out here, only he, and only on an open route");
    guest.low[g[5]][0x7CA] = 0, guest.low[g[5]][0x570] = 0, turn();
    Check(!guest.low[g[5]][0x7CA], "present: who is out already is not sent out again");
    const int down = 4;
    guest.low[g[5]][0x570] = 1, memcpy(host.low[h[5]] + 0x2D8, &down, 4), turn();
    Check(!guest.low[g[5]][0x7CA], "present: nor is one who lies on the ground there");
    memcpy(host.low[h[5]] + 0x2D8, &up, 4), host.low[h[5]][0x570] = 1, guest.low[g[5]][0x570] = 0, turn();
    use(host), now += g_echo.freq;
    PresentStep(p, hu, hp, true, false, now);
    Check(!p.running && host.low[h[5]][0x7CA] == 1 && !host.low[h[6]][0x7CA], "present: the host's own story always counts for him; a porter who is out at the guest's comes out at his too");
    use(host);
    Check(PersonOffHook(host.low[h[1]]) && !PersonOffHook(host.low[h[0]]), "present: nothing of the guest's story reaches the host");
    turn();
    const bool followed = p.running && !is_off(g[0]);
    plays = false, turn();
    Check(followed && !p.running && is_off(g[0]) && !is_off(g[1]) && !is_open(0) && is_open(1), "present: without the other player everything is as my own story has it");
    plays = true;

    host_x = 5000, turn(), now += g_echo.freq * 9, turn();
    const int unheard = p.told_on;
    knows = true, turn(), turn();
    Check(unheard == 2 && p.told_on == 5 && p.told_off == 3 && !is_off(g[0]), "present: a host far away still tells who is there around the guest");
    knows = false, host_x = 1000;

    Puppet x = {};
    x.marks = kMarkThere | kMarkOut;
    const bool one = GoodPuppet(x);
    x.marks = kMarkThere | kMarkLeftOut;
    const bool both = GoodPuppet(x);
    x.marks = kMarksAll + 1;
    Check(one && !both && !GoodPuppet(x), "present: there and not there at once, or a mark nobody knows, is refused");
    p.running = 1;
    const bool fault = PersonOffHook(guest.low[g[0]]) == false && [&] { BYTE bad[0x800] = {}; Put(bad, 0x48, uint64_t{0x10}), Put(bad, 0x4E8, uint64_t{0x10}); const int v = 1; memcpy(bad + 0x7D8, &v, 4); return PersonOffHook(bad); }();
    Check(fault && p.dead && !p.running && !PresentMarks(guest.low[g[0]]), "present: after a fault only this part is off, and the game gets its own answer");

    PutBack(img + kFindComponent, find, 14);
    for (int i = 0; i < 3; ++i) SetGlobal(locks[i].at, Rd<void*>(kept_locks[i], 0));
    SetGlobal(kNpcManager, Rd<void*>(kept[0], 0)), SetGlobal(0x623DEB0, Rd<void*>(kept[1], 0));
    p.~Present(), new (&p) Present;
}
