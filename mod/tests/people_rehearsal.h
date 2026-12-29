#pragma once

struct PlWorld {
    alignas(16) BYTE manager[0x2A00];
    alignas(16) BYTE bodies[0x5600];
    BYTE records[kNpcPlaces * 0x50];
    BYTE body[300][0x330], low[300][0x7E0], spot[300][0xB8], set[300][0x48];
    BYTE* row[300];
    int count;
};
static void* PlPart(void* parts, const void* type) {
    return type == g_echo.base + kTypeNpcLow ? Rd<void*>(parts, 0) : nullptr;
}
static void PlUse(PlWorld& w) { SetGlobal(kNpcManager, w.manager), SetGlobal(0x623DEB0, w.bodies); }
static void PlFresh(PlWorld& w) {
    memset(static_cast<void*>(&w), 0, sizeof(w));
    const int words = 9, places = kNpcPlaces, kinds = 0x40, room = 300;
    memcpy(w.manager + 0x358, &words, 4), memcpy(w.manager + 0x1418, &places, 4), Put(w.manager, 0x350, reinterpret_cast<uint64_t>(w.records));
    memcpy(w.bodies + 0x5570, &kinds, 4), memcpy(w.bodies + 1 * 0xE8 + 0x21B8, &room, 4), Put(w.bodies, 1 * 0xE8 + 0x21C0, reinterpret_cast<uint64_t>(w.row));
}
static uint64_t PlId(const PlWorld& w, int i) { return Rd<uint64_t>(w.body[i], 0x320); }
static int PlAdd(PlWorld& w, uint32_t name, uint64_t spot, double x, int type, int counter) {
    const int i = w.count++;
    const uint64_t id = 1ull << 56 | static_cast<uint64_t>(i) << 41 | static_cast<uint64_t>(counter);
    Put(w.body[i], 0x320, id), PutD(w.body[i], 0xE8, x), PutD(w.body[i], 0xF0, 50), PutD(w.body[i], 0xF8, 10), Put(w.body[i], 0xA0, reinterpret_cast<uint64_t>(w.low[i]));
    Put(w.low[i], 0, reinterpret_cast<uint64_t>(g_echo.base + (type < 0 ? 0x3338878 : kBanditLowVtable)));
    memcpy(w.low[i] + 0x5C, &name, 4), Put(w.low[i], 0x60, reinterpret_cast<uint64_t>(w.spot[i])), Put(w.low[i], 0x4E8, type < 0 ? 0xDEAD0000 : reinterpret_cast<uint64_t>(w.set[i]));
    Put(w.spot[i], 0x10, spot), Put(w.spot[i], 0x18, spot * 3), memcpy(w.set[i] + 0x40, &type, 4);
    w.row[i] = w.body[i];
    PlUse(w);
    Call<void*>(0x18A4550, nullptr, &id);
    return i;
}
static void PlGone(PlWorld& w, int i, bool from_list = true) {
    for (int k = 0; from_list && k < kNpcPlaces; ++k)
        if (Rd<uint64_t>(w.manager, 0x3B0 + k * 8) == PlId(w, i)) Put(w.manager, 0x360 + k / 64 * 8, Rd<uint64_t>(w.manager, 0x360 + k / 64 * 8) & ~(1ull << k % 64));
    w.row[i] = nullptr;
}

static void PeopleRehearsal(BYTE* img) {
    PreparePeople();
    Check(g_people.on, "people: the game's code is as it was read");
    bool off = true;
    for (uint32_t at : {0x1783C1u, 0x178408u, 0x18A4592u, 0x18A45F6u, 0x18A4604u, 0x192D145u, 0x192D152u, 0x1B0FC74u}) {
        DWORD old;
        VirtualProtect(img + at, 1, PAGE_EXECUTE_READWRITE, &old), img[at] ^= 1;
        PreparePeople(), off = off && !g_people.on;
        img[at] ^= 1, VirtualProtect(img + at, 1, old, &old);
    }
    Check(off, "people: one byte that differs, and only this part stays off");
    PreparePeople();

    const struct { uint32_t at; const void* fn; } locks[] = {{0x2C173C0, reinterpret_cast<const void*>(&TryAcquireSRWLockExclusive)}, {0x2C173E8, reinterpret_cast<const void*>(&AcquireSRWLockExclusive)},
                                                            {0x2C173F0, reinterpret_cast<const void*>(&ReleaseSRWLockExclusive)}};
    BYTE kept_locks[3][8], kept[2][8], find[14];
    memcpy(kept[0], img + kNpcManager, 8), memcpy(kept[1], img + 0x623DEB0, 8), memcpy(find, img + kFindComponent, 14);
    for (int i = 0; i < 3; ++i) memcpy(kept_locks[i], img + locks[i].at, 8), SetGlobal(locks[i].at, locks[i].fn);
    StandIn(kFindComponent, reinterpret_cast<const void*>(&PlPart));

    static PlWorld host, guest;
    static People hp, gp;
    static Tables out[2], in[2];
    static Courier way[2], back[2];
    static BYTE empty[8];
    PlFresh(host), PlFresh(guest);
    for (int i = 0; i < 2; ++i)
        for (int k = 0; k < 17; ++k)
            for (Table* t : {&out[i].table[k], &in[i].table[k]}) t->first = empty, t->stride = 8, t->slots = 1, t->live = [](const Table&, const BYTE*, int, uint64_t* key) { return *key = 0, false; };
    bool wired = true;
    const auto wire = [&](Tables& t, Person* list, People* with) { t.tables = 17, SetPeopleTableAt(&t, list, with), wired = OpenTables(&t) && t.tables == 18 && wired; };
    wire(out[0], hp.mine, &hp), wire(in[0], gp.his, &gp), wire(out[1], gp.mine, &gp), wire(in[1], hp.his, &hp);
    for (int i = 0; i < 2; ++i) OpenCourier(&way[i]), OpenCourier(&back[i]);
    LONG64 now = 2000 * g_echo.freq;
    bool open = true, sound = true, world = true;
    double host_x = 1000, guest_x = 1050;
    const auto one = [&](PlWorld& w, People& p, double me, double him) {
        PlUse(w);
        PeopleIn n = {};
        n.world = world, n.tells = true, n.plays = open, n.now = now, n.area = 200, n.me[0] = me, n.me[1] = 50, n.him[0] = him, n.him[1] = 50;
        PeopleStep(p, n);
    };
    const auto run = [&](int steps) {
        for (int s = 0; s < steps; ++s) {
            now += g_echo.freq / 60;
            one(host, hp, host_x, guest_x), one(guest, gp, guest_x, host_x);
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

    for (int i = 0; i < 12; ++i) PlAdd(host, 0x1000 + i, 0xA000 + i, 1010 + i * 3, 5, 7 + i);
    PlAdd(host, 0x2000, 0xB000, 1100, 3, 40), PlAdd(host, 0x3000, 0xC000, 1120, -1, 41), PlAdd(host, 0x4000, 0xD000, 1700, 5, 42), PlAdd(host, 0x2100, 0xB100, 3900, 3, 47);
    PlAdd(guest, 0x3000, 0xC000, 1120, -1, 900), PlAdd(guest, 0x2000, 0xB000, 1104, 3, 901);
    for (int i = 11; i >= 0; --i) PlAdd(guest, 0x1000 + i, 0xA000 + i, 1010 + i * 3, 5, 950 + i);
    run(300);
    const PeopleMatch m = gp.match;
    Check(wired && sound && hp.now == 16 && hp.far_off == 1 && hp.bandits == 12 && hp.porters == 2 && hp.others == 1,
          "people: everybody the game has put in its list is found with his kind; who is far away is not told, but for a porter");
    Check(m.both == 14 && m.by_name == 14 && m.by_spot == 14 && !m.only_his && !m.only_mine && !m.twice && !m.other_kind && fabsf(m.farthest - 4) < 0.6f && hp.match.both == 14,
          "people: the same people in another order and with other ids are matched one to one, over a line that loses one packet in four");
    PlAdd(host, 0x5000, 0xE000, 1030, 5, 43), PlGone(guest, 5, false), PlGone(guest, 6);
    run(200);
    Check(gp.match.both == 12 && gp.match.only_his == 3 && !gp.match.only_mine && gp.no_body == 1 && hp.match.only_mine == 3 && !hp.match.only_his,
          "people: who stands on one PC only is counted as such, on both PCs");
    PlAdd(host, 0x1000, 0xA100, 1031, 5, 44), PlAdd(guest, 0x1000, 0xA100, 1031, 5, 970), PlAdd(host, 0, 0, 1032, 5, 45), PlAdd(guest, 0, 0, 1032, 5, 971);
    run(200);
    Check(gp.match.both == 13 && gp.match.twice == 2 && gp.match.by_name == 11 && gp.match.by_spot == 13 && gp.match.only_his == 4 && gp.match.only_mine == 1 && gp.no_name == 1 && gp.no_spot == 1,
          "people: a name that two of them have is counted, and the spot's id still tells them apart; no name matches nobody");
    PlGone(host, 0);
    run(200);
    const int before = hp.told;
    PlAdd(host, 0x6000, 0xF000, 1040, 0, 46);
    run(200);
    bool told = false;
    for (const Person& h : gp.his) told = told || (h.state == 2 && h.name == 0x6000 && h.kind == (1u | 1u << 8));
    Check(hp.told == before + 1 && told, "people: a new one takes the place of one who is gone, and is told as himself");
    for (int i = 0; i < 150; ++i) PlAdd(host, 0x7000 + i, 0x17000 + i, 1010 + i * 0.5, 5, 100 + i);
    run(400);
    Check(hp.no_room > 0 && sound && !gp.refused, "people: with more than there is room for, the rest is left out and counted");
    guest_x = 5000;
    run(300);
    printf("      people: apart: now %d %d %d, his %d; best %d %d %d\n", gp.match.both, gp.match.only_his, gp.match.only_mine, hp.match.only_mine, gp.best.both, gp.best.only_his, gp.best.only_mine);
    Check(!gp.match.both && !gp.match.only_his && !gp.match.only_mine && !hp.match.only_mine && gp.best.both == 12 && gp.best.only_his == 116 && gp.best.only_mine == 1, "people: with the two far apart nobody is compared, and the fullest look is kept");
    world = false;
    run(120);
    int left = 0;
    for (const Person& e : hp.mine) left += e.state != 0;
    for (const Person& e : gp.his) left += e.state != 0;
    Check(!left, "people: outside the world nobody is told, and what was told is taken back");
    Person p = {};
    p.kind = 1 | 6 << 8;
    const bool good = GoodPerson(p);
    int through = 0;
    const auto bad = [&](auto change) { Person x = p; change(x), through += GoodPerson(x); };
    bad([](Person& x) { x.at[1] = NAN; }), bad([](Person& x) { x.at[2] = 2e5f; }), bad([](Person& x) { x.kind = 0; }), bad([](Person& x) { x.kind = 0x7F; }), bad([](Person& x) { x.kind = 1 | 9 << 8; });
    Check(good && !through, "people: a place or kind that makes no sense is refused");
    Check(None(SpotId(reinterpret_cast<const BYTE*>(0x10))) && !g_people.dead, "people: a spot that was unloaded has no id, and nothing breaks");

    PutBack(img + kFindComponent, find, 14);
    for (int i = 0; i < 3; ++i) SetGlobal(locks[i].at, Rd<void*>(kept_locks[i], 0));
    SetGlobal(kNpcManager, Rd<void*>(kept[0], 0)), SetGlobal(0x623DEB0, Rd<void*>(kept[1], 0));
}
