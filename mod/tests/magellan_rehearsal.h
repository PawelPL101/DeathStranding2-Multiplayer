#pragma once

struct MgGame {
    alignas(16) BYTE m[0x700];
    BYTE entity[4][0x400];
    BYTE part[4][0xA0], of[4][0x160];
    BYTE* list[4][1];
    int shown[4][2];
    bool deaf;
    int sent, wrong;
};
static MgGame* g_mg = nullptr;
static BYTE g_mg_resource[0x20], g_mg_common[0x40], g_mg_scene_list[0x60], g_mg_ui[0x100], g_mg_root[0x300], g_mg_lists[0x100], g_mg_colours[0xC20], g_mg_patterns[0x248];
static BYTE g_mg_scene_fact[8], g_mg_open_fact[8];
static bool g_mg_scene = false, g_mg_unlocked = true, g_mg_root_there = true;
static int g_mg_entered = 0, g_mg_root_asked = 0;
static int MgWhich(const BYTE* e) {
    for (int i = 0; i < 4; ++i) if (e == g_mg->entity[i]) return i;
    return ++g_mg->wrong, 0;
}
static void* MgFind(BYTE* parts, const BYTE* type) {
    const int n = Rd<int>(parts, 0);
    BYTE* const* const list = Rd<BYTE* const*>(parts, 8);
    for (int i = 0; i < n; ++i) {
        const BYTE* const table = Rd<const BYTE*>(list[i], 0);
        if ((table == g_img + 0x32027C0 && type == g_img + kShipModel) || (table == g_img + 0x3202978 && type == g_img + kShipPart)) return list[i];
    }
    return nullptr;
}
static void MgSend(BYTE* e, BYTE* message, int how) {
    const int i = MgWhich(e);
    ++g_mg->sent;
    g_mg->wrong += how != 0 || Rd<BYTE*>(message, 0) != g_img + 0x31EC500 || message[8] || Rd<BYTE*>(g_mg->m, 0x18) != g_mg->entity[0];
    if (i == 1 && g_mg->deaf) return;
    reinterpret_cast<void (*)(BYTE*, BYTE*)>(g_img + (i ? 0xBCCCF0 : 0xBCCEF0))(g_mg->part[i], message);
}
static void MgHang(BYTE* e, uint16_t pattern, uint16_t main, void*, void*) { const int i = MgWhich(e); g_mg->shown[i][0] = pattern, g_mg->shown[i][1] = main; }
static BYTE MgFact(void*, const void*, const BYTE* fact) { return fact == g_mg_scene_fact ? g_mg_scene : fact == g_mg_open_fact ? g_mg_unlocked : 0; }
static BYTE* MgRoot() { return ++g_mg_root_asked, g_mg_root_there ? g_mg_root : nullptr; }
static void MgNothing() {}
static void MgAddPart(int i) { reinterpret_cast<void (*)(BYTE*)>(g_img + 0xBCCD70)(g_mg->part[i]); }
static void MgScene() { reinterpret_cast<void (*)(BYTE*)>(g_img + 0xBCCF00)(g_mg->part[0]); }
static void MgShipComes(MgGame& g) {
    g_mg = &g, SetGlobal(kShipManager, g.m);
    Put(g.m, 0x18, reinterpret_cast<uint64_t>(g.entity[0])), g.part[0][0x60] = !g_mg_scene;
    MgScene(), g.part[0][0x58] = 1;
    for (int i = 1; i < 4; ++i) MgAddPart(i);
}
static void MgShipGoes(MgGame& g) {
    Put(g.m, 0x18, 0), g.part[0][0x58] = 0;
    for (int i = 1; i < 4; ++i) g.part[i][0x50] = 0, memset(g.part[i] + 0x52, 0, 4);
}
static void MgFresh(MgGame& g) {
    memset(static_cast<void*>(&g), 0, sizeof(g));
    for (int i = 0x100; i < 0x700; ++i) g.m[i] = static_cast<BYTE>(i * 7);
    Put(g.m, 0x10, reinterpret_cast<uint64_t>(g_mg_resource));
    for (int i = 0; i < 4; ++i) {
        const int one = 1;
        g.list[i][0] = g.part[i];
        memcpy(g.entity[i] + 0xA0, &one, 4), Put(g.entity[i], 0xA8, reinterpret_cast<uint64_t>(g.list[i]));
        Put(g.part[i], 0, reinterpret_cast<uint64_t>(g_img + (i ? 0x3202978 : 0x32027C0)));
        Put(g.part[i], 0x30, reinterpret_cast<uint64_t>(g.of[i])), Put(g.part[i], 0x48, reinterpret_cast<uint64_t>(g.entity[i]));
        if (i) g.of[i][0x20] = 1, g.of[i][0x23] = i != 2;
    }
    Put(g.of[0], 0x50, reinterpret_cast<uint64_t>(g_mg_scene_fact));
    Put(g.entity[0], 0x88, reinterpret_cast<uint64_t>(g.entity[1])), Put(g.entity[1], 0x90, reinterpret_cast<uint64_t>(g.entity[2])), Put(g.entity[2], 0x88, reinterpret_cast<uint64_t>(g.entity[3]));
}
static void MgChoose(MgGame& g, int main, int second, int pattern) {
    const uint16_t n[3] = {static_cast<uint16_t>(main), static_cast<uint16_t>(second), static_cast<uint16_t>(pattern)};
    memcpy(g.m + 0xD2, n, 6);
}
static bool MgShows(const MgGame& g, int main, int second, int pattern) {
    const BYTE* s = g.part[0];
    bool same = Rd<uint16_t>(s, 0x82) == main && Rd<uint16_t>(s, 0x84) == second && Rd<uint16_t>(s, 0x86) == pattern && g.shown[0][0] == pattern && g.shown[0][1] == main;
    for (int i = 1; i < 4; ++i) same = same && Rd<uint16_t>(g.part[i], 0x52) == main && g.shown[i][1] == main && (i == 2 || (Rd<uint16_t>(g.part[i], 0x54) == pattern && g.shown[i][0] == pattern));
    return same;
}
static void MgMenuLists() {
    memset(g_mg_colours, 0, sizeof(g_mg_colours)), memset(g_mg_patterns, 0, sizeof(g_mg_patterns));
    for (int i = 0; i < 0x25; ++i) {
        BYTE* const c = g_mg_colours + 0x58 + i * 0x50;
        const uint16_t n = static_cast<uint16_t>(i), of_ship = static_cast<uint16_t>(i >= 0x21 ? 100 + i : 0xFFFF);
        memcpy(c, &n, 2), memcpy(c + 0x48, &of_ship, 2), c[0x28] = i == 5 || i == 6;
    }
    for (int i = 0; i < 13; ++i) { const uint16_t n = static_cast<uint16_t>(i); memcpy(g_mg_patterns + 0x20 + i * 0x28, &n, 2); }
    Put(g_mg_lists, 0xC0, reinterpret_cast<uint64_t>(g_mg_colours)), Put(g_mg_lists, 0x90, reinterpret_cast<uint64_t>(g_mg_patterns));
    Put(g_mg_root, 0x258, reinterpret_cast<uint64_t>(g_mg_lists)), Put(g_mg_ui, 0xD0, 0);
}

static void MagellanRehearsal(BYTE* img) {
    const ShipLooks was = g_ship;
    Check(was.on && was.option_on && was.option.written, "ship: the game's code is as it was read, and the button is hooked");
    g_ship.option.Disable();
    static NearPage page;
    page.Allocate(img, g_echo.size);
    const auto flipped = [&](uint32_t at) {
        DWORD old;
        VirtualProtect(img + at, 1, PAGE_EXECUTE_READWRITE, &old), img[at] ^= 1;
        g_ship.on = g_ship.option_on = true, page.used = 0, PrepareShipLook(page);
        img[at] ^= 1, VirtualProtect(img + at, 1, old, &old);
    };
    bool off = true, only = true;
    for (uint32_t at : {0xBBC83Eu, 0xBC22F6u, 0xBC2310u, 0x130C62u, 0x16A0903u, 0xBC1CA9u, 0xBC1ECAu, 0xBC40A9u, 0xBC437Au, 0xBC158Fu, 0xBCCD3Du, 0xBC5C04u, 0x17BF680u, 0x16D1526u}) flipped(at), off = off && !g_ship.on && !g_ship.option_on;
    for (uint32_t at : {0x16CA1B9u, 0x16CA1C2u, 0x16CA24Au, 0x16CA361u}) flipped(at), only = only && g_ship.on && !g_ship.option_on;
    Check(off && only, "ship: one byte that differs, and the look stays off; one of the button's, and only the button is left alone");
    g_ship = was, g_ship.option.Enable();

    const struct { uint32_t at; const void* fn; } stand[] = {
        {kFindComponent, reinterpret_cast<const void*>(&MgFind)}, {kSendLater, reinterpret_cast<const void*>(&MgSend)}, {0xBB9BD0, reinterpret_cast<const void*>(&MgHang)}, {kGetFact, reinterpret_cast<const void*>(&MgFact)},
        {kUiLists, reinterpret_cast<const void*>(&MgRoot)}, {0x14C280, reinterpret_cast<const void*>(&MgNothing)}, {0x14CE00, reinterpret_cast<const void*>(&MgNothing)}, {0x13F8D0, reinterpret_cast<const void*>(&MgNothing)},
        {0x16A2750, reinterpret_cast<const void*>(&MgNothing)}, {0x16C82B0, reinterpret_cast<const void*>(+[] { ++g_mg_entered; })}};
    constexpr uint32_t kGlobals[] = {kShipManager, kUiHolder, kMenuInput, 0x623E558};
    BYTE code[ARRAYSIZE(stand)][14], global[ARRAYSIZE(kGlobals)][8];
    for (size_t i = 0; i < ARRAYSIZE(stand); ++i) memcpy(code[i], img + stand[i].at, 14), StandIn(stand[i].at, stand[i].fn);
    for (size_t i = 0; i < ARRAYSIZE(kGlobals); ++i) memcpy(global[i], img + kGlobals[i], 8);
    SetGlobal(kUiHolder, g_mg_ui), SetGlobal(0x623E558, nullptr), MgMenuLists();
    Put(g_mg_resource, 0, 0), Put(g_mg_common, 0x28, reinterpret_cast<uint64_t>(g_mg_open_fact));
    static BYTE resource[0x50];
    Put(resource, 0x20, reinterpret_cast<uint64_t>(g_mg_common)), Put(resource, 0x28, reinterpret_cast<uint64_t>(g_mg_scene_list));

    static MgGame host, guest;
    static ShipLooks h, g;
    static Tables out[2], in[2];
    static Courier way[2], back[2];
    MgFresh(host), MgFresh(guest);
    for (MgGame* x : {&host, &guest}) Put(x->m, 0x10, reinterpret_cast<uint64_t>(resource));
    static BYTE empty[8];
    bool wired = true;
    for (int i = 0; i < 2; ++i) {
        for (Tables* t : {&out[i], &in[i]}) {
            for (int k = 0; k < 19; ++k) t->table[k].first = empty, t->table[k].stride = 8, t->table[k].slots = 1, t->table[k].live = [](const Table&, const BYTE*, int, uint64_t* key) { return *key = 0, false; };
            t->tables = 19;
        }
        SetShipTableAt(&out[i], i ? g.mine : h.mine, i ? &g : &h), SetShipTableAt(&in[i], i ? h.his : g.his, i ? &h : &g);
        wired = OpenTables(&out[i]) && OpenTables(&in[i]) && out[i].tables == 30 && in[i].tables == 30 && OpenCourier(&way[i]) && OpenCourier(&back[i]) && wired;
    }
    Check(wired, "ship: its table is number 29, and the numbers kept free before it do not stop the list");
    LONG64 now = 5000 * g_echo.freq;
    bool open = true, sound = true, host_in = true, guest_in = true;
    const auto play = [&](MgGame& game, ShipLooks& s, bool tells, bool plays, bool world) { g_mg = &game, SetGlobal(kShipManager, game.m), ShipLookStep(s, {world, tells, plays, now}); };
    const auto run = [&](int steps) {
        for (int s = 0; s < steps; ++s) {
            now += g_echo.freq / 60;
            play(host, h, true, false, host_in), play(guest, g, false, open, guest_in);
            for (int i = 0; i < 2 && open; ++i) {
                SendTables(&out[i], &way[i]);
                static BYTE packet[4096];
                const int n = PutParcels(&way[i], now, g_echo.freq / 10, packet, sizeof(packet));
                if (PkAny() % 4) sound = GetParcels(&back[i], packet, n, false, true) >= 0 && sound;
                while (const Parcel* p = NextParcel(&back[i])) sound = TakeParcel(&in[i], p->data, p->bytes, 0) && sound, Opened(&back[i]);
                const int a = PutParcels(&back[i], now, g_echo.freq / 10, packet, sizeof(packet));
                GetParcels(&way[i], packet, a, true, false);
            }
        }
    };

    MgChoose(host, 7, 2, 1), MgChoose(guest, 3, 4, 0), MgShipComes(host), MgShipComes(guest);
    static BYTE own[sizeof(guest.m)];
    memcpy(own, guest.m, sizeof(own));
    const bool before = MgShows(guest, 3, 4, 0) && MgShows(host, 7, 2, 1);
    run(90);
    if (!MgShows(guest, 7, 2, 1)) printf("  ship: shows %u/%u/%u, his %u state %u, fits %d, sent %d\n", Rd<uint16_t>(guest.part[0], 0x82), Rd<uint16_t>(guest.part[0], 0x84), Rd<uint16_t>(guest.part[0], 0x86), g.his[0].number[0], g.his[0].state, g.fits, guest.sent);
    Check(before && sound && MgShows(guest, 7, 2, 1), "ship: the one who joins sees the host's look, on the ship and on every part of it, over a line that loses one packet in four");
    MgChoose(host, 10, 0x85 + 3, 12), run(60);
    const bool all_three = MgShows(guest, 10, 136, 12);
    MgChoose(host, 10, 136, 3), run(60);
    const bool pattern = MgShows(guest, 10, 136, 3);
    MgChoose(host, 0x1E, 136, 3), run(60);
    Check(all_three && pattern && MgShows(guest, 0x1E, 136, 3), "ship: each change of the host is there within a second, one number or all three");
    const int sent = guest.sent;
    run(600);
    Check(guest.sent == sent && h.told == 4 && !host.sent && !g.told, "ship: once it shows, no more messages; the host's game gets none at all, and the guest tells nothing");
    MgShipGoes(guest), run(120);
    MgChoose(host, 7, 2, 1), run(240);
    MgShipComes(guest);
    const bool his_own = MgShows(guest, 3, 4, 0);
    run(1);
    Check(his_own && MgShows(guest, 7, 2, 1) && g.ships == 2, "ship: it was away, the host changed it meanwhile, and it comes back: the host's look with the next step");
    MgAddPart(1), run(20);
    Check(MgShows(guest, 7, 2, 1), "ship: a part that is loaded later gets it too");
    g_mg = &guest, SetGlobal(kShipManager, guest.m), g_mg_scene = true, MgScene();
    const int in_scene = guest.sent;
    run(120);
    const bool plain = !Rd<uint32_t>(guest.part[0], 0x82) && !Rd<uint16_t>(guest.part[0], 0x86) && guest.sent == in_scene;
    g_mg = &guest, SetGlobal(kShipManager, guest.m), g_mg_scene = false, MgScene();
    const bool own_again = Rd<uint16_t>(guest.part[0], 0x82) == 3;
    run(1);
    Check(plain && own_again && MgShows(guest, 7, 2, 1), "ship: a scene that wants the plain ship keeps it, and afterwards the host's look is back");
    Check(!memcmp(own, guest.m, sizeof(own)) && !guest.wrong && !host.wrong, "ship: in all this nothing of the guest's own look was written: memory and save keep 3/4/0");
    guest_in = false, MgChoose(host, 4, 4, 4), run(60);
    const bool waits = MgShows(guest, 7, 2, 1);
    guest_in = true, run(1);
    Check(waits && MgShows(guest, 4, 4, 4), "ship: while his PC loads nothing is touched, then it follows");
    host_in = false, MgChoose(host, 0, 0, 0), run(60);
    const bool kept = MgShows(guest, 4, 4, 4);
    MgChoose(host, 4, 4, 4), host_in = true;
    Check(kept, "ship: while the host loads, the numbers his game has for a moment are not told");
    guest.deaf = true, MgChoose(host, 7, 2, 1), run(30);
    const int deaf_from = guest.sent;
    run(600);
    const bool calm = guest.sent - deaf_from <= 45 && guest.sent > deaf_from && g.not_taken > 0;
    guest.deaf = false, run(40);
    Check(calm && MgShows(guest, 7, 2, 1), "ship: a part that does not take the message is asked twice a second, not in every step");

    const auto fits = [](int a, int b, int c) { const uint16_t n[3] = {static_cast<uint16_t>(a), static_cast<uint16_t>(b), static_cast<uint16_t>(c)}; return ShipLookFits(n); };
    Check(fits(7, 2, 1) == 1 && fits(0, 0, 0) == 1 && fits(0x17, 0x17, 12) == 1 && fits(0x1E, 136, 0) == 1 && fits(5, 2, 1) == 1 && fits(2, 5, 1) == 0 && fits(2, 3, 1) == 0 && fits(3, 2, 1) == 1 && fits(0x18, 2, 1) == 0 && fits(136, 2, 1) == 0 &&
              fits(2, 0x1E, 1) == 0 && fits(2, 0x24, 1) == 0 && fits(7, 2, 13) == 0,
          "ship: main colour, second colour and pattern are looked up in the lists of the game's menu, each in its own");
    MgChoose(host, 0x20, 2, 1), run(60);
    const bool refused = MgShows(guest, 3, 4, 0) && g.unlisted == 1;
    MgChoose(host, 7, 2, 1), run(240);
    const bool again = MgShows(guest, 7, 2, 1);
    MgChoose(host, 300, 2, 1), run(60);
    Check(refused && again && MgShows(guest, 3, 4, 0) && g.refused == 1, "ship: numbers that are in no list are not shown: he sees his own look until they make sense again");
    MgChoose(host, 7, 2, 1), run(240);
    const bool revived = MgShows(guest, 7, 2, 1);
    g_mg_root_there = false, MgChoose(host, 8, 2, 1), g_mg_root_asked = 0, run(180);
    const bool holds = MgShows(guest, 3, 4, 0) && g_mg_root_asked >= 2 && g_mg_root_asked <= 4;
    g_mg_root_there = true, run(70);
    Check(revived && holds && MgShows(guest, 8, 2, 1), "ship: the lists are not loaded yet: asked for once a second, and then it shows");
    bool nothing_taken = true;
    for (uint32_t k : {19u, 24u, 28u}) {
        static Change c;
        static BYTE data[64];
        memset(data, 0, sizeof(data)), c = {}, c.what = kBegin, c.table = k, c.key = 1;
        BitsOut s(data, sizeof(data));
        uint32_t none = kNoMore;
        PassChange(s, c, in[0], KnownTo), s.Bits(none, 2);
        const int odd = in[0].odd_in[k];
        TakeParcel(&in[0], data, (s.at + 7) / 8, 0), nothing_taken = nothing_taken && in[0].odd_in[k] == odd + 1;
    }
    Check(nothing_taken, "ship: something sent for a list number that is kept free is refused, and nothing breaks");

    run(30), open = false, run(2);
    const bool mine_again = MgShows(guest, 3, 4, 0) && !g.shows;
    const int after = guest.sent;
    run(300);
    Check(mine_again && guest.sent == after && !memcmp(own, guest.m, sizeof(own)), "ship: the line ends: his own look is back on the ship and its parts, and then nothing is sent any more");
    open = true, run(30);
    const bool host_again = MgShows(guest, 8, 2, 1);
    MgShipGoes(guest), open = false, run(5);
    const bool done = !g.shows;
    MgShipComes(guest), run(60);
    Check(host_again && done && MgShows(guest, 3, 4, 0) && !guest.wrong, "ship: the line ends while the ship is away: it comes back in his own look");
    open = true, run(30), g_mg = &guest, SetGlobal(kShipManager, guest.m), g_mg_scene = true, MgScene(), open = false, run(30), g_mg = &guest, SetGlobal(kShipManager, guest.m), g_mg_scene = false, MgScene(), run(5);
    Check(MgShows(guest, 3, 4, 0) && !g.shows, "ship: the line ends in the middle of a scene: his own look after it");

    static BYTE menu[0x100], map[0x9000], stick[0x800], spot[0x100], input[0x100], keys[0x100], other[0x100];
    Put(menu, 0xB8, reinterpret_cast<uint64_t>(map)), Put(menu, 0xC0, reinterpret_cast<uint64_t>(stick)), Put(stick, 0x538, reinterpret_cast<uint64_t>(spot));
    Put(input, 0xD0, reinterpret_cast<uint64_t>(keys)), Put(input, 0xA0, reinterpret_cast<uint64_t>(other)), SetGlobal(kMenuInput, input);
    const auto press = [&](int state, bool busy) {
        const int flags = busy ? 0x800 : 0;
        memset(keys, 0xEE, sizeof(keys)), memset(other, 0xEE, sizeof(other)), map[0x88CA] = 0, map[0x20] = static_cast<BYTE>(state), memcpy(map + 0x2C, &flags, 4), g_mg_entered = 0;
        reinterpret_cast<void (*)(BYTE*)>(img + kShipOption)(menu);
        return map[0x88CA] == 2 && g_mg_entered == 1;
    };
    g_ship.blocks = 0, g_ship.say = g_ship.pressed = 0;
    const bool single = press(2, false) && !g_ship.pressed;
    g_mg_unlocked = false;
    const bool locked = !press(2, false);
    BYTE no[sizeof(keys)];
    memcpy(no, keys, sizeof(no));
    g_ship.blocks = 1;
    const bool locked_too = !press(2, false) && !g_ship.pressed;
    g_mg_unlocked = true;
    const bool closed = !press(2, false) && !memcmp(no, keys, sizeof(no)) && g_ship.pressed == 1 && g_ship.say == 1;
    const bool others = !press(5, false) && other[0xD0] == 1 && !press(2, true) && g_ship.pressed == 1;
    Check(single && locked && locked_too, "ship: alone, or as the host, the button opens the look as ever; not open in the story yet: the game itself says no");
    Check(closed && others, "ship: on the guest's PC the button does what the game does when it is not open; its other uses stay");

    static Line line;
    static BYTE feed[0x1000], holder[0x20], time[0x100], sam[8];
    BYTE held[2][8], make[14], drop[14], kept_locks[3][8];
    const struct { uint32_t at; const void* fn; } locks[] = {{0x2C173C0, reinterpret_cast<const void*>(&TryAcquireSRWLockExclusive)}, {0x2C173E8, reinterpret_cast<const void*>(&AcquireSRWLockExclusive)},
                                                            {0x2C173F0, reinterpret_cast<const void*>(&ReleaseSRWLockExclusive)}};
    for (int i = 0; i < 3; ++i) memcpy(kept_locks[i], img + locks[i].at, 8), SetGlobal(locks[i].at, locks[i].fn);
    memcpy(held[0], img + kFeedHolder, 8), memcpy(held[1], img + 0x623E338, 8), memcpy(make, img + kSetText, 14), memcpy(drop, img + kFreeText, 14);
    StandIn(kSetText, reinterpret_cast<const void*>(&NmText)), StandIn(kFreeText, reinterpret_cast<const void*>(&MgNothing));
    for (int i = 0; i < 100; ++i) Put(feed, 0x30 + i * 40, reinterpret_cast<uint64_t>(img + kNoText));
    Put(holder, 0x10, reinterpret_cast<uint64_t>(feed)), SetGlobal(kFeedHolder, holder), SetGlobal(0x623E338, time);
    const bool two_was = g_two_pcs, apart_was = g_apart, open_was = g_pair.open;
    const PairRole role_was = g_pair.wire.pair.role;
    auto* const line_was = g_net.play;
    void* const model_was = g_echo.sam_model;
    const LONG64 bits_was = g_echo.s.bits0;
    g_echo.sam_model = sam, g_echo.s.bits0 = 0, line.state = LineState::Open, line.ready = true, g_net.play = &line;
    const auto wired_as = [&](bool two, PairRole role) {
        g_two_pcs = two, g_apart = !two, g_pair.open = two, g_pair.wire.pair.role = role;
        const Detour hook = g_ship.option;
        g_ship = {}, g_ship.on = g_ship.option_on = true, g_ship.option = hook;
        MgShipGoes(guest), MgShipComes(guest), guest.sent = 0;
        g_ship.his[0] = {2, {7, 2, 1}, 0};
        ShipLookStep(true);
    };
    wired_as(true, PairRole::Join);
    const bool joins = g_ship.blocks == 1 && MgShows(guest, 7, 2, 1) && g_ship.mine[0].state != 2;
    press(2, false), ShipLookStep(true);
    const bool said = Rd<int>(feed, 0x30 + 0xFA0) == 1 && !strcmp(Rd<const char*>(feed + 0x30, 0), "Only the host can change the DHV Magellan's look.");
    for (int i = 0; i < 5; ++i) press(2, false), ShipLookStep(true);
    Check(joins && said && Rd<int>(feed, 0x30 + 0xFA0) == 1, "ship: a guest: the host's look, and the approved line in the feed, not once more with every press");
    static char text[1024];
    auto* const log_was = g_log_now;
    g_log_now = [](const char* f, ...) { va_list a; va_start(a, f), _vsnprintf_s(text, _TRUNCATE, f, a), va_end(a); };
    LogShipLook(), g_log_now = log_was;
    const bool logged = !strcmp(text, "the ship's look: on; mine 3/4/0, told 0 times | the other one's 7/2/1 (in this game's lists), on my ship yes; ships seen 1, painted 1, their parts 3, not taken 0, back to mine 0 | not listed 0, refused 0 | my option closed, refused 6, line shown 1");
    if (!logged) printf("  ship: %s\n", text);
    Check(logged, "ship: the log says whose look is shown, and what the button did");
    line.state = LineState::Closed, ShipLookStep(true);
    const bool gone = g_ship.blocks == 0 && MgShows(guest, 3, 4, 0);
    line.state = LineState::Open, wired_as(true, PairRole::Host);
    const bool hosts = !g_ship.blocks && !guest.sent && MgShows(guest, 3, 4, 0) && g_ship.mine[0].state == 2 && g_ship.mine[0].number[1] == 4;
    wired_as(false, PairRole::Join);
    Check(gone && hosts && !g_ship.blocks && !guest.sent && MgShows(guest, 3, 4, 0) && g_ship.mine[0].state == 2, "ship: nobody on the line, a host, or the one-PC test: his own look and an open button; host and test tell theirs");
    wired_as(true, PairRole::Join);
    Put(guest.m, 0x18, 0x10), ShipLookStep(true), ShipLookStep(true);
    Check(g_ship.dead && !g_ship.blocks && press(2, false), "ship: a fault inside it: only this part goes off, and the button is the game's again");

    g_two_pcs = two_was, g_apart = apart_was, g_pair.open = open_was, g_pair.wire.pair.role = role_was, g_net.play = line_was, g_echo.sam_model = model_was, g_echo.s.bits0 = bits_was;
    PutBack(img + kSetText, make, 14), PutBack(img + kFreeText, drop, 14);
    for (int i = 0; i < 3; ++i) SetGlobal(locks[i].at, Rd<void*>(kept_locks[i], 0));
    SetGlobal(kFeedHolder, Rd<void*>(held[0], 0)), SetGlobal(0x623E338, Rd<void*>(held[1], 0));
    for (size_t i = 0; i < ARRAYSIZE(stand); ++i) PutBack(img + stand[i].at, code[i], 14);
    for (size_t i = 0; i < ARRAYSIZE(kGlobals); ++i) SetGlobal(kGlobals[i], Rd<void*>(global[i], 0));
    g_ship = was;
}
