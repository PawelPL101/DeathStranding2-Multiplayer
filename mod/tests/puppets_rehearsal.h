#pragma once

struct PuWorld : PlWorld {
    BYTE mover[300][0x80], damage[300][0x100], queue[300][0x100 * 8];
};
static PuWorld *g_pu, g_pu_host, g_pu_guest;
static struct { int moved, wrong, hits, brains; uint16_t attack; bool asked, falls; const void* by; } g_pus;
static uint64_t g_pu_table[0x100];
static int PuIndex(const void* body) { return static_cast<int>((static_cast<const BYTE*>(body) - g_pu->body[0]) / sizeof(g_pu->body[0])); }
static void* PuPart(void* parts, const void* type) {
    const int i = PuIndex(static_cast<BYTE*>(parts) - 0xA0);
    if (type == g_echo.base + kTypeNpcLow) return g_pu->low[i];
    if (type == g_echo.base + kTypeGroundMover) return g_pu->mover[i];
    return type == g_echo.base + kTypeBanditDamage ? g_pu->damage[i] : nullptr;
}
static void PuMove(BYTE* body, const BYTE* to, bool tell, bool other) {
    ++g_pus.moved, g_pus.wrong += !tell || other || reinterpret_cast<uintptr_t>(body) - reinterpret_cast<uintptr_t>(g_pu->body) >= sizeof(g_pu->body);
    memcpy(body + 0xE8, to, 0x40);
}
static void PuHit(BYTE* part, const BYTE* record) {
    const int i = static_cast<int>((part - g_pu->damage[0]) / sizeof(g_pu->damage[0]));
    ++g_pus.hits, g_pus.attack = Rd<uint16_t>(record, 0xA8), g_pus.by = Rd<void*>(record, 0xB8), g_pus.asked = Rd<BYTE>(record, 0xFB) != 0;
    if (g_pus.falls) { const int down = 4; memcpy(g_pu->low[i] + 0x2D8, &down, 4); }
}
static void PuBrain() { ++g_pus.brains; }
static int PuAdd(PuWorld& w, uint32_t n, double x, int type, int counter) {
    g_pu = &w;
    const int i = PlAdd(w, 0x100 + n, 0xA00 + n, x, type, counter), up = 1, room = 8;
    memcpy(w.low[i] + 0x2D8, &up, 4), Put(w.low[i], 0x48, reinterpret_cast<uint64_t>(w.body[i])), w.mover[i][0x68] = 1;
    for (int k = 0; k < 9; ++k) { const float turn = 0.1f * static_cast<float>(k + 1); memcpy(w.body[i] + 0x100 + k * 4, &turn, 4); }
    Put(w.damage[i], 0, reinterpret_cast<uint64_t>(g_pu_table)), Put(w.damage[i], 0x48, reinterpret_cast<uint64_t>(w.body[i]));
    memcpy(w.damage[i] + 0x64, &room, 4), Put(w.damage[i], 0x68, reinterpret_cast<uint64_t>(w.queue[i]));
    return i;
}

static void PuppetsRehearsal(BYTE* img) {
    PreparePuppets();
    Check(g_puppets.on, "together: the game's code is as it was read");
    bool off = true;
    for (uint32_t at : {0x1AF2DF3u, 0x1AF2E11u, 0x132745u, 0x18B2A06u, 0x18B2A65u, 0x1AEB782u, 0x1A4D060u, 0x3873C5u, 0x435C83u, kBanditLowVtable + 0x1D1}) {
        DWORD old;
        VirtualProtect(img + at, 1, PAGE_EXECUTE_READWRITE, &old), img[at] ^= 1;
        PreparePuppets(), off = off && !g_puppets.on;
        img[at] ^= 1, VirtualProtect(img + at, 1, old, &old);
    }
    Check(off, "together: one byte that differs, and only this part stays off");
    PreparePuppets();

    const struct { uint32_t at; const void* fn; } locks[] = {{0x2C173C0, reinterpret_cast<const void*>(&TryAcquireSRWLockExclusive)}, {0x2C173E8, reinterpret_cast<const void*>(&AcquireSRWLockExclusive)},
                                                            {0x2C173F0, reinterpret_cast<const void*>(&ReleaseSRWLockExclusive)}};
    const struct { uint32_t at; const void* fn; } stand[] = {{kFindComponent, reinterpret_cast<const void*>(&PuPart)}, {0x132740, reinterpret_cast<const void*>(&PuMove)},
                                                            {0x18CA240, reinterpret_cast<const void*>(&PuBrain)}, {0x81BF40, reinterpret_cast<const void*>(&PuBrain)}, {0x1AF59A0, reinterpret_cast<const void*>(&PuBrain)}};
    BYTE kept_locks[3][8], kept[3][8], code[5][14];
    memcpy(kept[0], img + kNpcManager, 8), memcpy(kept[1], img + 0x623DEB0, 8), memcpy(kept[2], img + kWeaponSettings, 8);
    for (int i = 0; i < 3; ++i) memcpy(kept_locks[i], img + locks[i].at, 8), SetGlobal(locks[i].at, locks[i].fn);
    for (int i = 0; i < 5; ++i) memcpy(code[i], img + stand[i].at, 14), StandIn(stand[i].at, stand[i].fn);
    g_pu_table[18] = reinterpret_cast<uint64_t>(img + kHitPerson), g_pu_table[21] = reinterpret_cast<uint64_t>(&PuHit);
    alignas(16) static BYTE attacks[0x40], row[3][0x200];
    static BYTE* rows[3] = {row[0], row[1], row[2]};
    const int three = 3;
    const uint16_t numbers[3] = {7, 122, 49};
    for (int i = 0; i < 3; ++i) memcpy(row[i] + 0x20, &numbers[i], 2);
    memcpy(attacks + 0x20, &three, 4), Put(attacks, 0x28, reinterpret_cast<uint64_t>(rows)), SetGlobal(kWeaponSettings, attacks);

    PuWorld &host = g_pu_host, &guest = g_pu_guest;
    static People hp, gp;
    static Puppets hu, gu;
    static Tables out[2], in[2];
    static Courier way[2], back[2];
    static BYTE empty[8];
    const auto start = [&] {
        PlFresh(host), PlFresh(guest);
        memset(host.mover, 0, sizeof(host.mover)), memset(guest.mover, 0, sizeof(guest.mover)), memset(host.damage, 0, sizeof(host.damage)), memset(guest.damage, 0, sizeof(guest.damage));
        hp = {}, gp = {}, hu = {}, gu = {}, g_pus = {};
        for (int i = 0; i < 2; ++i) ForgetTables(&out[i], false), ForgetTables(&in[i], true), ForgetCourier(&way[i]), ForgetCourier(&back[i]);
    };
    for (Tables* t : {&out[0], &out[1], &in[0], &in[1]})
        for (int k = 0; k < 19; ++k) {
            Table& e = t->table[k];
            e.first = empty, e.stride = 8, e.slots = 1, e.live = [](const Table&, const BYTE*, int, uint64_t* key) { return *key = 0, false; };
        }
    const auto wire = [&](Tables& t, Person* list, People* with, Puppet* list2, Puppets* with2) {
        t.tables = 17, SetPeopleTableAt(&t, list, with), SetPuppetTableAt(&t, list2, with2);
        const bool waits = t.tables == 18;
        t.tables = 19, SetPuppetTableAt(&t, list2, with2);
        return waits && t.tables == 22 && OpenTables(&t);
    };
    const bool wired = wire(out[0], hp.mine, &hp, hu.mine, &hu) && wire(in[0], gp.his, &gp, gu.his, &gu) && wire(out[1], gp.mine, &gp, gu.mine, &gu) && wire(in[1], hp.his, &hp, hu.his, &hu);
    for (int i = 0; i < 2; ++i) OpenCourier(&way[i]), OpenCourier(&back[i]);
    uint64_t no_key = 1;
    Check(wired && !out[0].table[19].live(out[0].table[19], empty, 0, &no_key) && !in[0].table[20].good(in[0].table[20], empty),
          "together: list 21 opens although 19 and 20 are not built in, and those are lists of nothing");

    LONG64 now = 3000 * g_echo.freq;
    bool open = true, sound = true, world = true, sees = true, leads = true, apart = true, owners = false;
    double host_x = 1000, guest_x = 1050, cam_x = 1045;
    const auto one = [&](PuWorld& w, People& p, Puppets& u, double me, double him, bool host_side) {
        g_pu = &w, PlUse(w);
        PeopleIn n = {};
        n.world = world, n.tells = true, n.plays = open, n.now = now, n.area = 200, n.me[0] = me, n.me[1] = 50, n.him[0] = him, n.him[1] = 50;
        PeopleStep(p, n);
        PuppetIn q = {};
        q.world = world && open, q.tells = host_side && leads, q.follows = !host_side && leads, q.sees = sees, q.now = now;
        memcpy(q.me, n.me, 24), memcpy(q.him, n.him, 24), q.cam[0] = cam_x, q.cam[1] = 50;
        if (owners) q.tells = q.follows = leads, q.decides = host_side, q.theirs = u.theirs;
        const int hits = g_pus.hits;
        PuppetsStep(u, p, q);
        apart = apart && g_pus.hits == hits;
        const int worked_off = 0;
        for (int i = 0; i < w.count; ++i) SleepHere(w.damage[i]), memcpy(w.damage[i] + 0x60, &worked_off, 4);
    };
    const auto run = [&](double seconds) {
        for (int s = 0; s < static_cast<int>(seconds * 60); ++s) {
            now += g_echo.freq / 60;
            one(host, hp, hu, host_x, guest_x, true), one(guest, gp, gu, guest_x, host_x, false);
            for (int i = 0; i < 2 && open; ++i) {
                SendTables(&out[i], &way[i]);
                static BYTE packet[4096];
                const int n = PutParcels(&way[i], now, g_echo.freq / 10, packet, sizeof(packet));
                if (PkAny() % 4) sound = GetParcels(&back[i], packet, n, false, true) >= 0 && sound;
                while (const Parcel* q = NextParcel(&back[i])) sound = TakeParcel(&in[i], q->data, q->bytes, 0) && sound, Opened(&back[i]);
                const int a = PutParcels(&back[i], now, g_echo.freq / 10, packet, sizeof(packet));
                GetParcels(&way[i], packet, a, true, false);
            }
        }
    };
    const auto x_of = [](PuWorld& w, int i) { return Rd<double>(w.body[i], 0xE8); };
    const auto put = [](PuWorld& w, int i, double x) { PutD(w.body[i], 0xE8, x); };
    const auto state = [](PuWorld& w, int i, int s) { memcpy(w.low[i] + 0x2D8, &s, 4); };

    start();
    int h[12], g[12];
    for (int i = 0; i < 12; ++i) h[i] = PuAdd(host, i, i < 6 ? 900 + i * 4 : 1150 + i * 4, i == 2 ? 3 : 5, 7 + i);
    for (int i = 11; i >= 0; --i) g[i] = PuAdd(guest, i, i < 6 ? 903 + i * 4 : 1147 + i * 4, i == 2 ? 3 : 5, 900 + i);
    static BYTE was[2][sizeof(guest.body) + sizeof(guest.low)];
    const auto picture = [&](BYTE* to) { memcpy(to, guest.body, sizeof(guest.body)), memcpy(to + sizeof(guest.body), guest.low, sizeof(guest.low)); };
    picture(was[0]), run(10), picture(was[1]);
    Check(sound && hu.told == 12 && gu.same == 12 && !gu.alone && !gu.twice && fabsf(gu.farthest - 3) < 0.3f && !hu.same && !gu.told, "together: all twelve are found again on the other PC, over a line that loses one packet in four");
    Check(gu.same == 12 && !memcmp(was[0], was[1], sizeof(was[0])) && !g_pus.moved && !g_pus.hits, "together: people who are where they should be are not touched, not one byte of them");
    put(guest, g[1], 860), put(guest, g[8], 1220);
    run(2);
    const int soon = g_pus.moved;
    run(4);
    const float turned = Rd<float>(guest.body[g[1]], 0x100 + 8 * 4);
    Check(!soon && g_pus.moved == 1 && !g_pus.wrong && gu.placed == 1 && fabs(x_of(guest, g[1]) - 904) < 0.2 && fabs(Rd<double>(guest.body[g[1]], 0xF8) - 10) < 0.2 && guest.low[g[1]][0x148] == 1 && fabsf(turned - 0.9f) < 0.001f,
          "together: who has been far from his place for 3 s, behind my camera, is placed there by the game's own function, facing as he did");
    Check(x_of(guest, g[8]) == 1220 && gu.apart == 1 && gu.in_sight == 1, "together: before my camera nobody is moved");
    cam_x = 1055;
    run(5);
    Check(fabs(x_of(guest, g[8]) - 1182) < 0.2 && gu.placed == 2, "together: and once I have turned round, he is");
    cam_x = 1045, put(guest, g[2], 1130);
    put(host, h[7], 1010), put(guest, g[7], 940);
    run(6);
    Check(x_of(guest, g[2]) == 1130 && x_of(guest, g[7]) == 940 && gu.in_sight == 2, "together: nobody goes from or to where I could see it");
    put(guest, g[2], 908), put(host, h[7], 1178), put(guest, g[7], 1178), put(guest, g[3], 890), run(6);
    Check(x_of(guest, g[3]) == 890 && gu.apart == 0, "together: a few steps off are left as they are");
    put(guest, g[3], 860), sees = false, run(6);
    const bool blind = x_of(guest, g[3]) == 860;
    sees = true, cam_x = 1049.5, run(6);
    Check(blind && x_of(guest, g[3]) == 860, "together: without a camera, or with one that stands in Sam, nobody is moved");
    cam_x = 1045;
    Put(guest.body[g[3]], 0x98, 1ull << 9), Put(guest.body[g[3]], 0x80, reinterpret_cast<uint64_t>(guest.body[g[4]])), run(6);
    const bool aside = x_of(guest, g[3]) == 860 && gu.asleep == 1 && !gu.porters_moved;
    Put(guest.body[g[3]], 0x80, 0), run(6);
    Check(fabs(x_of(guest, g[3]) - 912) < 0.3 && gu.asleep == 1 && gu.porters_moved == 1 && gu.placed == 2, "together: one the game has put aside, and who rides nothing, is laid where the other PC has him, once");
    put(guest, g[3], 860);
    Put(guest.body[g[3]], 0x98, 0), guest.low[g[3]][0x68] = 4, run(6);
    const bool scene = x_of(guest, g[3]) == 860 && gu.bound == 1;
    guest.low[g[3]][0x68] = 0, guest.mover[g[3]][0x68] = 0, run(6);
    const bool rides = x_of(guest, g[3]) == 860 && gu.not_walking == 1;
    guest.mover[g[3]][0x68] = 1;
    if (!aside || !scene || !rides) printf("  together: aside %d scene %d rides %d | asleep %d bound %d not walking %d\n", aside, scene, rides, gu.asleep, gu.bound, gu.not_walking);
    Check(aside && scene && rides, "together: nobody is moved whom the game has put aside on what he rides, who is in a scene, or who is not on his feet");
    run(5);
    const int once = gu.placed;
    for (int i = 0; i < 100; ++i) put(guest, g[3], 860), run(1);
    Check(fabs(once - 3) < 0.5 && gu.placed - once >= 2 && gu.placed - once <= 4, "together: somebody whose own way leads him off again is placed less and less often");
    put(guest, g[3], 912);

    state(host, h[9], 4), run(3);
    const int early = g_pus.hits;
    g_pus.falls = true, run(3);
    Check(!early && g_pus.hits == 1 && g_pus.attack == 49 && !g_pus.by && !g_pus.asked && gu.fell == 1 && hu.told_down == 1, "together: who is down there for 4 s and up here is hit once with a tranquilizer, by nobody");
    Check(apart, "together: the hit is given where the game works off his hits, not from the step");
    run(10), state(guest, g[9], 1), run(20);
    Check(g_pus.hits == 1, "together: when he wakes here first he is left awake");
    state(host, h[9], 1), run(3), state(host, h[9], 4), run(6);
    Check(g_pus.hits == 2, "together: the next time he goes down there counts anew");
    state(host, h[9], 1), state(guest, g[9], 1), run(2), state(host, h[9], 4), run(2), state(guest, g[9], 4), run(10);
    Check(g_pus.hits == 2, "together: a hit that both PCs had anyway is not given twice");
    state(host, h[9], 1), run(10);
    Check(g_pus.hits == 2 && Rd<int>(guest.low[g[9]], 0x2D8) == 4 && gu.only_here_down == 1, "together: who is down only here is left to the game, which wakes him");
    state(guest, g[9], 1), g_pus.falls = false, state(host, h[10], 4), run(30);
    Check(g_pus.hits == 5 && gu.would_not_fall == 1, "together: who lies there and will not fall here is given up after three hits");
    state(host, h[10], 1), run(2), state(host, h[10], 3), run(11.6);
    if (g_pus.hits != 8 || gu.would_not_fall != 1) printf("  together: dead there: %d hits, would not fall %d\n", g_pus.hits, gu.would_not_fall);
    Check(g_pus.hits == 8 && gu.would_not_fall == 1, "together: dead there is asleep here: three hits at first, as for anybody");
    run(30);
    const int dead_hits = g_pus.hits;
    run(20);
    Check(dead_hits == 13 && g_pus.hits == 13 && gu.would_not_fall == 2, "together: and five more, because the dead do not get up again; then it is given up");
    state(host, h[10], 1), run(2), state(host, h[10], 5), run(10);
    Check(g_pus.hits == 13, "together: who was taken away there is left alone here");
    state(host, h[10], 1), guest.low[g[10]][0x68] = 0x10, run(2), state(host, h[10], 4), run(10);
    const bool lies_in_scene = g_pus.hits == 13;
    state(host, h[10], 3), run(30);
    Check(lies_in_scene && g_pus.hits == 13, "together: and nobody is hit in a scene, also not who is dead there");
    state(host, h[10], 1), run(2), state(host, h[10], 4), run(1);
    guest.low[g[10]][0x68] = 0;
    const uint16_t gone_number = 8;
    memcpy(row[2] + 0x20, &gone_number, 2), g_pus.falls = true, run(6);
    const bool other = g_pus.hits == 14 && g_pus.attack == 122;
    memcpy(row[1] + 0x20, &gone_number, 2), state(host, h[11], 4), run(6);
    Check(other && g_pus.hits == 14 && gu.no_hit > 0, "together: the next tranquilizer the game knows is taken; if it knows none, nothing is done");
    memcpy(row[1] + 0x20, &numbers[1], 2), memcpy(row[2] + 0x20, &numbers[2], 2);

    start(), cam_x = 1045, sees = true;
    const int h_rests = PuAdd(host, 20, 1060, 3, 5001), h_walks = PuAdd(host, 21, 1070, 3, 5002), h_near = PuAdd(host, 22, 1090, 3, 5003), h_away = PuAdd(host, 23, 3000, 3, 5004), h_mule = PuAdd(host, 24, 1080, 5, 5005),
              h_gone = PuAdd(host, 25, 3200, 3, 5006), h_scene = PuAdd(host, 26, 1085, 3, 5007);
    const int g_rests = PuAdd(guest, 20, 4000, 3, 6001), g_walks = PuAdd(guest, 21, 4100, 3, 6002), g_near = PuAdd(guest, 22, 1150, 3, 6003), g_away = PuAdd(guest, 23, 4200, 3, 6004), g_mule = PuAdd(guest, 24, 4300, 5, 6005),
              g_gone = PuAdd(guest, 25, 4400, 3, 6006), g_scene = PuAdd(guest, 26, 4500, 3, 6007);
    for (int i : {g_rests, g_gone, g_scene}) Put(guest.body[i], 0x98, 1ull << 9);
    guest.low[g_scene][0x68] = 4;
    run(8);
    Check(gu.same == 6 && gu.alone == 1 && hu.told == 7, "porters: they are found again on the other PC however far they are; a MULE so far off is not told");
    Check(fabs(x_of(guest, g_rests) - 1060) < 0.3 && fabs(x_of(guest, g_gone) - 3200) < 0.3 && gu.porters_moved == 2, "porters: one the game has put aside is laid where the other PC has him, once, near me or not");
    Check(fabs(x_of(guest, g_walks) - 1070) < 0.3 && gu.placed == 1, "porters: one who walks far from me comes to where the other PC has him, also where I look");
    Check(x_of(guest, g_near) == 1150 && x_of(guest, g_away) == 4200 && x_of(guest, g_mule) == 4300 && x_of(guest, g_scene) == 4500, "porters: nobody jumps before my eyes, and who is awake far from both, no porter, or in a scene is left alone");
    Check(x_of(host, h_rests) == 1060 && x_of(host, h_walks) == 1070 && x_of(host, h_near) == 1090 && x_of(host, h_away) == 3000 && x_of(host, h_mule) == 1080 && x_of(host, h_gone) == 3200 && x_of(host, h_scene) == 1085, "porters: and none of the host's is touched");
    Put(guest.body[g_rests], 0x98, 0);
    const int before_wakes = g_pus.moved;
    run(5);
    Check(g_pus.moved == before_wakes, "porters: once he is there and awake he is not placed again");
    const auto dice = g_pk_seed;
    start();
    const int h_ten = PuAdd(host, 30, 1060, 3, 5010), g_ten = PuAdd(guest, 30, 1070, 3, 6010), h_two = PuAdd(host, 31, 1080, 3, 5011), g_two = PuAdd(guest, 31, 1082, 3, 6011);
    for (int i : {g_ten, g_two}) Put(guest.body[i], 0x98, 1ull << 9);
    run(8);
    Check(fabs(x_of(guest, g_ten) - 1060) < 0.3 && x_of(guest, g_two) == 1082 && x_of(host, h_ten) == 1060 && x_of(host, h_two) == 1080, "porters: one put aside ten metres off is laid right, two metres off he is left");
    g_pk_seed = dice;

    start();
    const int hd = PuAdd(host, 1, 900, 5, 1), ha = PuAdd(host, 2, 900, 5, 2), hk = PuAdd(host, 3, 900, 5, 3), gd = PuAdd(guest, 1, 800, 5, 1), gd2 = PuAdd(guest, 1, 810, 5, 2), ga = PuAdd(guest, 5, 820, 5, 3),
              gk = PuAdd(guest, 3, 830, 3, 4);
    PuAdd(host, 6, 900, -1, 6), PuAdd(guest, 6, 800, -1, 6);
    for (int i : {hd, ha, hk}) state(host, i, 4);
    picture(was[0]), run(12), picture(was[1]);
    Check(hu.told == 3 && gu.twice == 1 && gu.alone == 1 && gu.other_kind == 1 && !gu.same && gd != gd2 && ga != gk && !memcmp(was[0], was[1], sizeof(was[0])) && !g_pus.hits && !g_pus.moved,
          "together: who is there twice, on one PC only or of another kind is left alone");
    start(), g_pus.falls = true;
    const int hb = PuAdd(host, 4, 900, 4, 4), gb = PuAdd(guest, 4, 840, 4, 5);
    run(6);
    const bool warrior_placed = gu.same == 1 && !gu.other_kind && fabs(x_of(guest, gb) - 900) < 0.3;
    state(host, hb, 4), run(6);
    Check(warrior_placed && g_pus.hits == 1 && Rd<int>(guest.low[gb], 0x2D8) == 4, "together: a boss's warrior is placed and falls as on the other PC, like all others");
    g_pus.falls = false;

    int ends = 0;
    for (int way_out = 0; way_out < 4; ++way_out) {
        start(), leads = open = world = true;
        const int a = PuAdd(host, 1, 900, 5, 1), b = PuAdd(guest, 1, 850, 5, 1), c = PuAdd(host, 2, 904, 5, 2);
        PuAdd(guest, 2, 904, 5, 2), state(host, c, 4), run(2.5);
        const bool ready = gu.same == 2 && gu.apart == 1;
        (way_out == 0 ? open : way_out == 1 ? world : leads) = false;
        if (way_out == 3) leads = true, PlGone(host, a), PlGone(host, c);
        picture(was[0]), run(8), picture(was[1]);
        ends += ready && x_of(guest, b) == 850 && !g_pus.moved && !g_pus.hits && !memcmp(was[0], was[1], sizeof(was[0]));
        leads = open = world = true;
    }
    Check(ends == 4, "together: when the line ends, the world goes, nobody decides for me any more or the person is gone there, nothing is done to anybody");
    Check(!g_pus.brains, "together: no brain is put to sleep and nobody is made to faint for ever, so nobody can be left like that");
    start();
    PuAdd(host, 1, 900, 5, 1), run(1), world = false, run(2);
    int left = 0;
    for (int i = 0; i < kPeople; ++i) left += hu.mine[i].state != 0 || gu.his[i].state != 0;
    Check(!left && sound, "together: outside the world nobody is told, and what was told is taken back");
    world = true;

    {
        const auto mine_at = [](const People& p, uint32_t n) { for (int i = 0; i < kPeople; ++i) if (p.mine[i].state == 2 && p.mine[i].name == 0x100 + n) return i; return -1; };
        const auto host_has = [&](uint32_t n) { const int i = mine_at(hp, n); return i >= 0 && hu.theirs[i] != hp.mine[i].id; };
        const auto guest_has = [&](uint32_t n) { const int i = mine_at(gp, n); return i >= 0 && gu.theirs[i] != gp.mine[i].id; };
        int two = 0, none = 0, most_two = 0, most_none = 0;
        const auto watch = [&](double seconds) {
            for (int s = 0; s < static_cast<int>(seconds * 60); ++s) {
                run(1.01 / 60);
                const bool a = host_has(1), b = guest_has(1), both = mine_at(hp, 1) >= 0 && mine_at(gp, 1) >= 0;
                two = both && a && b ? two + 1 : 0, none = both && !a && !b ? none + 1 : 0;
                most_two = two > most_two ? two : most_two, most_none = none > most_none ? none : most_none;
            }
        };
        const auto sleeps = [](PuWorld& w, int i, bool yes) { Put(w.body[i], 0x98, yes ? 1ull << 9 : 0); };
        start(), owners = true, host_x = 1000, guest_x = 1050, cam_x = 1045, g_pus.falls = true;
        const int ha1 = PuAdd(host, 1, 1040, 5, 1), hb1 = PuAdd(host, 2, 1044, 5, 2), gb1 = PuAdd(guest, 2, 1044, 5, 8), ga1 = PuAdd(guest, 1, 1040, 5, 9);
        watch(15);
        Check(host_has(1) && host_has(2) && !guest_has(1) && !guest_has(2) && !hu.gave, "one owner: near both of us everybody stays with the host, as before");
        host_x = 965, watch(15);
        const bool between = host_has(1) && !hu.gave;
        host_x = 900, watch(1);
        const bool not_at_once = host_has(1);
        watch(3);
        Check(between && not_at_once && guest_has(1) && guest_has(2) && !host_has(1) && hu.gave == 2 && gu.given == 2, "one owner: once the host is far and the guest is there, they are the guest's, after two seconds");
        state(guest, ga1, 4), g_pus.hits = 0, watch(8);
        Check(Rd<int>(host.low[ha1], 0x2D8) == 4 && Rd<int>(guest.low[ga1], 0x2D8) == 4 && g_pus.hits == 1 && hu.fell == 1, "one owner: whom the guest knocks out lies there on the host's PC too");
        state(host, hb1, 4), watch(8);
        Check(Rd<int>(guest.low[gb1], 0x2D8) == 1, "one owner: and what is only so on the host's PC does not touch somebody the guest owns");
        state(host, hb1, 1);
        state(host, ha1, 1), g_pus.falls = false, watch(2), host_x = 1010, watch(8);
        const bool waits = guest_has(1) && !guest_has(2) && host_has(2);
        g_pus.falls = true, watch(1), state(host, ha1, 4), watch(4);
        Check(waits && host_has(1) && !guest_has(1) && hu.took == 2 && Rd<int>(guest.low[ga1], 0x2D8) == 4, "one owner: the host takes them back when he comes, but nobody stands up again by that");
        start(), owners = true, host_x = 1000, guest_x = 1050, g_pus.falls = true;
        const int hs = PuAdd(host, 1, 1066, 5, 1), gs = PuAdd(guest, 1, 1066, 5, 9);
        sleeps(host, hs, true), watch(5);
        const bool gets = guest_has(1) && !host_has(1) && hu.gave_asleep == 1;
        state(guest, gs, 4), g_pus.hits = 0, watch(6);
        const bool not_hit = !g_pus.hits && Rd<int>(host.low[hs], 0x2D8) == 1;
        sleeps(host, hs, false), host_x = 1050, watch(8);
        Check(gets && not_hit && g_pus.hits == 1 && Rd<int>(host.low[hs], 0x2D8) == 4 && Rd<int>(guest.low[gs], 0x2D8) == 4, "one owner: who sleeps at the host's is the guest's, and lies there when the host comes and he wakes");
        watch(10);
        Check(host_has(1) && !guest_has(1), "one owner: then he is the host's again");
        {
            ds2more::Seat& third = ds2more::g_table.seat[2];
            const auto person_was = third.person;
            const auto wants_was = third.wants;
            static uint64_t asked;
            static double third_far;
            start(), owners = true, host_x = 1000, guest_x = 1050, g_pus.falls = true;
            PuAdd(host, 1, 1040, 5, 1), PuAdd(guest, 1, 1040, 5, 9), watch(3);
            asked = hp.mine[mine_at(hp, 1)].id, third_far = 200;
            third.person = [](uint64_t id) { return id == asked; };
            host_x = 900, watch(8);
            const Owned* const o = OwnedOf(hu, asked, false);
            const bool one_only = host_has(1) && !guest_has(1) && !hu.gave && o && o->asks && now - o->asks < g_echo.freq && o->far_off > 5 && o->far_off < 15 && !OwnedOf(hu, asked, true);
            Check(one_only, "one owner: whom another player on this PC's list already has is not given a second time, but it is noted who would like him");
            third.person = nullptr, watch(8);
            const bool given = guest_has(1) && !host_has(1) && hu.gave == 1 && OwnedOf(hu, asked, true) && !OwnedOf(hu, asked + 1, true);
            third.wants = [](uint64_t id, double* far_off, bool* seen) { return *far_off = third_far, *seen = third_far < 20, id == asked; };
            watch(12);
            const bool stays = guest_has(1) && !hu.took;
            third_far = 2, watch(4);
            third.person = [](uint64_t id) { return id == asked; };
            watch(4);
            Check(given && stays && host_has(1) && !guest_has(1) && hu.took == 1, "one owner: he goes on to a third player only when that one is clearly nearer, and not back at once");
            third.person = person_was, third.wants = wants_was;
        }
        for (int way_to = 0; way_to < 2; ++way_to) {
            start(), owners = true, host_x = way_to ? 400 : 900, guest_x = 1050, g_pus.falls = true;
            const int hl1 = PuAdd(host, 1, 1040, 5, 1), hl2 = PuAdd(host, 2, 1044, 5, 2), gl1 = PuAdd(guest, 1, 1040, 5, 9);
            PuAdd(guest, 2, 1044, 5, 8), sleeps(host, hl1, true), watch(5);
            state(guest, gl1, 4), watch(3), guest_x = 1500, watch(3), g_pus.hits = 0;
            const bool still_up = Rd<int>(host.low[hl1], 0x2D8) == 1;
            host_x = 1000, sleeps(host, hl1, false), watch(6);
            const bool lies = Rd<int>(host.low[hl1], 0x2D8) == 4 && Rd<int>(host.low[hl2], 0x2D8) == 1 && g_pus.hits == 1 && hu.fell_later == 1;
            state(host, hl1, 1), watch(10);
            Check(still_up && lies && Rd<int>(host.low[hl1], 0x2D8) == 1 && g_pus.hits == 1,
                  way_to ? "one owner: also when the host was too far away to have him at all" : "one owner: whom the guest knocked out before he left lies there when the host comes, and is left to wake up after that");
        }
        start(), owners = true, host_x = 900, guest_x = 1050, g_pus.falls = true;
        const int ho = PuAdd(host, 1, 1040, 5, 1), go = PuAdd(guest, 1, 1040, 5, 9);
        sleeps(host, ho, true), watch(5), state(guest, go, 4), watch(3), guest_x = 1500, watch(2), now += g_echo.freq * 301, watch(1), host_x = 1000, sleeps(host, ho, false), g_pus.hits = 0, watch(6);
        Check(!g_pus.hits && Rd<int>(host.low[ho], 0x2D8) == 1, "one owner: after five minutes it is forgotten");
        start(), owners = true, host_x = 1000, guest_x = 1050, PuAdd(host, 1, 1040, 5, 1), PuAdd(guest, 1, 1040, 5, 9), watch(3);
        for (int i = 0; i < 60; ++i) host_x = i % 2 ? 955 : 985, watch(1);
        const int edge = hu.gave + hu.took;
        for (int i = 0; i < 60; ++i) host_x = i % 2 ? 900 : 1000, watch(3);
        Check(!edge && hu.gave + hu.took <= 19, "one owner: on the edge nobody goes to and fro, and never sooner than after ten seconds");
        start(), owners = true, host_x = 900, guest_x = 1050;
        const int hc = PuAdd(host, 1, 1040, 5, 1);
        PuAdd(guest, 1, 1040, 5, 9), PuAdd(host, 2, 1040, 5, 2), PuAdd(guest, 2, 1040, 5, 8), PuAdd(guest, 2, 1041, 5, 7), PuAdd(host, 3, 1040, 4, 3), PuAdd(guest, 3, 1040, 4, 6);
        host.low[hc][0x68] = 4, watch(12);
        const bool given = hu.gave == 2 && !hu.waited && guest_has(1) && !guest_has(2) && guest_has(3);
        host_x = 1010, watch(12);
        const bool in_scene = hu.took == 1 && host_has(3) && !guest_has(3) && hu.waited == 1 && hu.busy_here == 1 && hu.busy_bits == 4 && guest_has(1);
        host.low[hc][0x68] = 0, watch(3);
        if (!given || !in_scene) printf("  one owner: gave %d waited %d has %d %d %d | took %d waited %d busy %d bits %X\n", hu.gave, hu.waited, guest_has(1), guest_has(2), guest_has(3), hu.took, hu.waited, hu.busy_here, hu.busy_bits);
        Check(given, "one owner: somebody who is busy is given all the same (16 of 21 were not in build 59); a boss's warrior too; a name that is there twice never is");
        Check(in_scene && hu.took == 2 && host_has(1) && !guest_has(1), "one owner: but he is not taken back in a scene");
        open = false, run(1);
        int kept_ones = 0;
        for (int i = 0; i < kPeople; ++i) kept_ones += hu.theirs[i] != 0 || hu.owned[i].given;
        Check(!kept_ones, "one owner: when the line ends everybody is his own PC's again");
        open = true;
        printf("      one owner: both had him for %.2f s at most, neither for %.2f s\n", most_two / 60.0, most_none / 60.0);
        Check(most_two < 60 && most_none < 60, "one owner: two owners or none only for as long as the news take, less than a second with one packet in four lost");
        owners = false, host_x = 1000, guest_x = 1050, cam_x = 1045, g_pus.falls = true;
    }

    start();
    for (int i = 0; i < 20; ++i) PuAdd(host, i, 990 + i, 5, i + 1), PuAdd(guest, i, 990 + i, 5, i + 1);
    run(3);
    const LONG64 before = out[0].bits[21], before17 = out[0].bits[17];
    for (int s = 0; s < 100; ++s) {
        for (int i = 0; i < 20; ++i) put(host, i, x_of(host, i) + (s / 25 % 2 ? -0.14 : 0.14) * 1), PutD(host.body[i], 0xF0, Rd<double>(host.body[i], 0xF0) + (s / 50 % 2 ? -0.1 : 0.1));
        run(0.1);
    }
    const double each = static_cast<double>(out[0].bits[21] - before) / 8 / 10;
    printf("      together: 20 people who walk cost %.0f bytes a second (list 17: %.0f)\n", each, static_cast<double>(out[0].bits[17] - before17) / 8 / 10);
    Check(gu.same == 20 && each > 50 && each < 1500, "together: twenty people who walk cost less than 1500 bytes a second");

    run(3);
    const LONG64 calm = out[0].bits[21];
    for (int s = 0; s < 40; ++s) {
        for (int i = 0; i < 20; ++i) put(host, i, x_of(host, i) + (s % 2 ? -0.3 : 0.3));
        run(0.25);
    }
    Check(out[0].bits[21] == calm, "together: people who only shift on their feet cost nothing");

    Puppet p = {};
    const bool good = GoodPuppet(p);
    int through = 0;
    const auto bad = [&](auto change) { Puppet y = p; change(y), through += GoodPuppet(y); };
    bad([](Puppet& y) { y.at[0] = NAN; }), bad([](Puppet& y) { y.at[2] = 2e5f; }), bad([](Puppet& y) { y.life = 4; }), bad([](Puppet& y) { y.marks = kMarksAll + 1; });
    Check(good && !through, "together: a place or state that makes no sense is refused");

    SkyIn l = {};
    l.guest = l.open = true, l.mine = l.his = 200 | kWordHere;
    const auto with = [&](auto change, double apart, bool before_it) { SkyIn y = l; change(y); return GuestElsewhere(y, apart, before_it); };
    const auto same = [](SkyIn&) {};
    Check(!with(same, 100, false) && !with(same, 620, false) && with(same, 700, false) && with(same, 620, true) && !with(same, 590, true) && !with(same, NAN, false) && with([](SkyIn& y) { y.his = 300 | kWordHere; }, 100, false) &&
              with([](SkyIn& y) { y.his = 200; }, 100, false) && !with([](SkyIn& y) { y.his = kNoArea | kWordHere; }, 100, false) && !with([](SkyIn& y) { y.guest = false, y.his = 300 | kWordHere; }, 9000, true) &&
              !with([](SkyIn& y) { y.open = false; }, 9000, true) && with([](SkyIn& y) { y.mine = 200; }, 100, true) && !with([](SkyIn& y) { y.mine = 200; }, 9000, false),
          "together: a guest in another area, or too far away for anybody to be near both, decides for his own people; else the host does");

    {
        static Line line;
        alignas(16) static BYTE sam[0x200];
        const auto kept_play = g_net.play;
        const auto kept_open = g_pair.open;
        const auto kept_seen = g_pair.seen;
        const auto kept_role = g_pair.wire.pair.role;
        const auto kept_two = g_two_pcs;
        const auto kept_phase = g_leave.phase;
        const auto kept_bits = g_echo.s.bits0;
        const auto kept_sam = g_echo.sam_entity;
        const auto kept_model = g_echo.sam_model;
        const auto kept_apart = g_pair.apart;
        BYTE kept_list[8];
        memcpy(kept_list, img + kPlayerList, 8), SetGlobal(kPlayerList, nullptr);
        const auto runs = [&] { g_puppets.looked = 0, PuppetsStep(true); return g_puppets.looked != 0; };
        const auto set = [&] {
            line.state = LineState::Open, line.ready = true, line.his_word = MyWord(true, false) | kWordHere, g_net.play = &line, g_pair.open = true, g_pair.seen = LineState::Open, g_pair.wire.pair.role = PairRole::Join;
            g_two_pcs = true, g_leave.phase = LeavePhase::Idle, g_echo.s.bits0 = 0, g_pair.apart = 10, g_echo.sam_entity = sam, g_echo.sam_model = sam;
        };
        set();
        const bool goes = runs() && !g_guest_elsewhere && !OwnsPeople();
        int still = 0;
        g_leave.phase = LeavePhase::Clear, still += !runs(), g_leave.phase = LeavePhase::Save, still += !runs(), set();
        g_echo.s.bits0 = 1ll << 3, still += !runs(), set();
        g_two_pcs = false, still += !runs() && !g_guest_elsewhere, set();
        line.state = LineState::Calling, still += !runs(), set();
        g_puppets.dead = 1, still += !runs(), g_puppets.dead = 0;
        g_pair.apart = 5000, runs();
        const bool far_off = g_guest_elsewhere && OwnsPeople();
        g_pair.apart = 10, runs();
        Check(goes && far_off && !g_guest_elsewhere && still == 6, "together: nothing is done in the one-PC test, without a line, in a scene, while Disconnect saves, or after a fault");
        g_net.play = kept_play, g_pair.open = kept_open, g_pair.seen = kept_seen, g_pair.wire.pair.role = kept_role, g_two_pcs = kept_two, g_leave.phase = kept_phase, g_echo.s.bits0 = kept_bits;
        g_echo.sam_entity = kept_sam, g_echo.sam_model = kept_model, g_pair.apart = kept_apart, g_guest_elsewhere = 0, SetGlobal(kPlayerList, Rd<void*>(kept_list, 0));
        g_puppets = {};
        PreparePuppets();
    }

    for (int i = 0; i < 5; ++i) PutBack(img + stand[i].at, code[i], 14);
    for (int i = 0; i < 3; ++i) SetGlobal(locks[i].at, Rd<void*>(kept_locks[i], 0));
    SetGlobal(kNpcManager, Rd<void*>(kept[0], 0)), SetGlobal(0x623DEB0, Rd<void*>(kept[1], 0)), SetGlobal(kWeaponSettings, Rd<void*>(kept[2], 0));
}
