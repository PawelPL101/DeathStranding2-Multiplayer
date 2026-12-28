#pragma once

struct SlPc {
    alignas(16) BYTE m[0x700], c[0x420], entity[0x400];
    BYTE res[0x100], all[0x40], common[0x40], point[0x80], sam[0x700], list[0x60];
    BYTE* sams[1];
    BYTE facts[16];
    BYTE* fact[16];
    float turn, height, metres[20];
    BYTE* floats[2];
    int late, rising;
    bool deaf, loaded;
    int under;
    bool timed;
    bool rides;
    BYTE room;
    int downs, ups;
    int wrong;
    ShipLand s;
    ShipOne mine[1], his[1];
    ShipOnes with;
    LandIn in;
};
static SlPc* g_sl = nullptr;
static bool g_sl_feed = true, g_sl_ready = true;
static char g_sl_key = 0;
static BYTE SlGet(void*, const BYTE* guid, const BYTE* fact) { return g_sl->wrong += guid != g_sl->entity + 0x10 || !fact, fact ? *fact : 0; }
static void SlSet(void*, const BYTE* guid, BYTE* fact, BYTE on) { g_sl->wrong += guid != g_sl->entity + 0x10 || (fact != g_sl->facts + 7 && fact != g_sl->facts + 8), *fact = on; }
static float SlGetFloat(void*, const BYTE*, const float* fact) { return *fact; }
static void SlSetFloat(void*, const BYTE*, float* fact, float to) { *fact = to; }
static void SlNothing() {}
static bool SlWarn(const char* text) { return g_sl->under += g_sl_feed && !strcmp(text, "The DHV Magellan cannot land while someone is under it."), g_sl_feed; }
static bool SlReady(char key) { return g_sl_key = key, g_sl_ready; }

static void SlBreaks(BYTE* c) {
    __try {
        ShipNearHook(c);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
    }
}
static void SlState(SlPc& p, int to) {
    p.downs += p.c[0x194] == 3 && to != 3, p.ups += p.c[0x194] == 0 && to == 1;
    p.c[0x194] = static_cast<BYTE>(to), p.late = p.rising = 0;
    if (to == 0) p.c[0x27C] = p.c[0x27D] = 0, p.facts[7] = 0, p.height = 0, p.m[0xA8] = 0;
    if (to == 3) p.c[0x27C] = p.c[0x27D] = 0, p.facts[8] = 0, p.height = 100;
    if (to == 2) p.m[0xA8] = 1;
    if (to == 4) { const float v = 20; memcpy(p.c + 0x294, &v, 4), p.c[0x282] = 1; }
    if (to == 5) p.m[0xA8] = 0;
}
static double SlFlat(const SlPc& p) { return sqrt(pow(Rd<double>(p.sam, 0x650) - Rd<double>(p.c, 0x150), 2) + pow(Rd<double>(p.sam, 0x658) - Rd<double>(p.c, 0x158), 2)); }
static void SlGraph(SlPc& p) {
    if (p.deaf) return;
    switch (p.c[0x194]) {
        case 0:
            if (p.facts[7] && ++p.late > 20 && SlFlat(p) > Rd<float>(p.common, 0x20)) SlState(p, 1);
            break;
        case 1: if (++p.rising > 30) SlState(p, 2); break;
        case 2: p.height += 1; if (++p.rising > 90) SlState(p, 3); break;
        case 3: if (p.facts[8] && ++p.late > 20) SlState(p, 4); break;
        case 4: if (p.timed ? ++p.rising > 120 : p.height <= 0) SlState(p, 5); break;
        case 5: if (++p.rising > 30) SlState(p, 0); break;
        default: ++p.wrong;
    }
}
static void SlAt(SlPc& p, double away, double up = 0) { PutD(p.sam, 0x650, 1000 + away), PutD(p.sam, 0x658, 2000), PutD(p.sam, 0x660, 50 + up); }
static void SlPart(SlPc& p) {
    memset(p.c, 0, sizeof(p.c)), p.facts[7] = p.facts[8] = 0, p.height = 0, p.late = p.rising = 0;
    Put(p.c, 0x30, reinterpret_cast<uint64_t>(p.res)), Put(p.c, 0x48, reinterpret_cast<uint64_t>(p.entity));
    PutD(p.c, 0x150, 1000), PutD(p.c, 0x158, 2000), PutD(p.c, 0x160, 50), p.loaded = true;
}
static void SlFresh(SlPc& p, int state) {
    memset(static_cast<void*>(&p), 0, sizeof(p)), p.s = ShipLand{};
    const int one = 1, two = 2, many = 16, all = 20;
    const float dt = 1.0f / 60, radius = 80;
    for (int i = 0; i < 20; ++i) p.metres[i] = 7;
    p.metres[2] = 260, p.metres[3] = 220, p.metres[4] = 130, p.metres[5] = 120, p.metres[15] = 20;
    for (int i = 0; i < 16; ++i) p.fact[i] = p.facts + i, p.entity[0x10 + i] = static_cast<BYTE>(i + 1), p.mine[0].point[i] = static_cast<BYTE>(0x40 + i);
    p.floats[0] = reinterpret_cast<BYTE*>(&p.turn), p.floats[1] = reinterpret_cast<BYTE*>(&p.height);
    Put(p.m, 0x10, reinterpret_cast<uint64_t>(p.all)), Put(p.all, 0x20, reinterpret_cast<uint64_t>(p.common)), memcpy(p.common + 0x20, &radius, 4);
    SlPart(p), memcpy(p.entity + 0x228, &dt, 4);
    memcpy(p.res + 0x38, &many, 4), Put(p.res, 0x40, reinterpret_cast<uint64_t>(p.fact)), memcpy(p.res + 0x48, &two, 4), Put(p.res, 0x50, reinterpret_cast<uint64_t>(p.floats));
    memcpy(p.res + 0x58, &all, 4), Put(p.res, 0x60, reinterpret_cast<uint64_t>(p.metres));
    p.sams[0] = p.sam, memcpy(p.list + 0x38, &one, 4), Put(p.list, 0x40, reinterpret_cast<uint64_t>(p.sams));
    p.m[0xA8] = 1, SlState(p, state), SlAt(p, 400), p.downs = p.ups = 0;
    p.mine[0].state = 2, p.mine[0].region = 100;
}

struct LbGame {
    alignas(16) BYTE buttons[0x50000], player[0x8000], screen[0x800], holder[0x40], keys[0x10], pictures[0x100], atlas[0x100], drawn[0x40], icon[0x40], place[0x10];
    BYTE picture[2][0x80];
    int action[9], shows;
    bool dirty;
    int sounds[8], sound_count, takes;
    const void* taken;
    bool known;
    int scan;
    char text[64];
    int slot_seen;
};
static LbGame* g_lb = nullptr;
static void LbList(BYTE*) {
    LbGame& g = *g_lb;
    int n = 0;
    for (; n < g.shows; ++n) {
        BYTE* const e = g.screen + 0x28 + n * 0xB8;
        g.dirty = g.dirty || Rd<int>(e, 0x10) == kLandSlot;
        const int slot = 0x20 + n, state = 0;
        memcpy(e + 4, &g.action[n], 4), e[8] = 0xE7, e[0xC] = 1, memcpy(e + 0x10, &slot, 4), memcpy(e + 0x14, &state, 4), e[0x8C] = 1, e[0x93] = 0;
    }
    for (; n < 8; ++n) memset(g.screen + 0x28 + n * 0xB8, 0, 0xB8), g.screen[0x28 + n * 0xB8 + 8] = 0xF9;
}
static BYTE** LbText(BYTE*, BYTE** out, int) { static char board[] = "Board DHV Magellan"; return *out = reinterpret_cast<BYTE*>(board), out; }
static void LbSetText(const BYTE** t, const char* s, int n) { static char kept[64]; strncpy_s(kept, s, static_cast<size_t>(n)), *t = reinterpret_cast<const BYTE*>(kept); }
static void LbTakes(BYTE** to, BYTE** from) { *to = *from; }
static void LbKey(BYTE*, BYTE, int slot, BYTE) { g_lb->slot_seen = slot; }
static BYTE* LbPicture(BYTE* atlas, const BYTE* key, BYTE, int) { return g_lb->scan = Rd<int>(key, 0x14), g_lb->known && atlas == g_lb->atlas && Rd<int>(key, 4) == 2 ? g_lb->picture[0] : nullptr; }
static const void* LbPictureNow(BYTE*) { return g_lb->taken; }
static void LbPictureTakes(BYTE* place, const void* picture) { g_lb->takes += place == g_lb->place, g_lb->taken = picture; }
static void LbSound(BYTE*, const BYTE* order, int id) { if (g_lb->sound_count < 8) g_lb->sounds[g_lb->sound_count++] = Rd<int>(order, 0x18) == id && Rd<uint16_t>(order, 0x10) == 0x101 ? id : -7; }

static void LandButtonRehearsal(BYTE* img) {
    LandButton& b = g_land_button;
    const LandButton was = b;
    const auto bytes_there = [&](const Detour& d) { return d.written && d.target[0] == 0xE9; };
    Check(was.on && bytes_there(was.list) && bytes_there(was.text) && bytes_there(was.key), "landing button: the game's code is as it was read, and its three hooks are in");
    if (!was.on) return;
    b.list.Disable(), b.text.Disable(), b.key.Disable();
    static NearPage page;
    page.Allocate(img, g_echo.size);
    const BYTE set_text[14] = {0x48, 0x89, 0x6C, 0x24, 0x10, 0x48, 0x89, 0x74, 0x24, 0x18, 0x57, 0x48, 0x83, 0xEC};
    BYTE set_text_was[14];
    memcpy(set_text_was, img + kSetText, 14), PutBack(img + kSetText, set_text, 14);
    PrepareLandButton(page);
    bool off = b.on;
    for (uint32_t at : {0xEDE9E0u, 0xEDEA19u, 0xEDEA20u, 0xEDEA2Eu, 0xEDEA40u, 0xEDF0FDu, 0xEDF2D0u, 0xEDF4ABu, 0xEDF54Cu, 0xEDF7A3u, 0xEE0A78u, 0xEE0B13u, 0xEE0CD7u, 0xF90C97u, 0xFB4C02u, 0x15BC0C7u, 0x15BD470u, 0x15BD4B1u, 0x15BE555u, 0x1847EC0u, 0x1847F0Du, 0x1476124u, 0x14762AEu, 0x1475E0Eu, 0x15B8EA3u, 0x783E30u, 0x13A9110u}) {
        DWORD old;
        VirtualProtect(img + at, 1, PAGE_EXECUTE_READWRITE, &old), img[at] ^= 1;
        b.on = true, page.used = 0, PrepareLandButton(page), off = off && !b.on;
        img[at] ^= 1, VirtualProtect(img + at, 1, old, &old);
    }
    PutBack(img + kSetText, set_text_was, 14);
    Check(off, "landing button: one byte that differs, and it stays off");
    b = was;

    const auto fn = [](auto f) { return reinterpret_cast<const void*>(f); };
    const struct { uint32_t at; const void* f; } stand[] = {{kSetText, fn(&LbSetText)}, {kButtonTextTakes, fn(&LbTakes)}, {kKeyPicture, fn(&LbPicture)}, {kPictureNow, fn(&LbPictureNow)}, {kPictureTakes, fn(&LbPictureTakes)}, {kButtonSound, fn(&LbSound)}};
    constexpr uint32_t kGlobals[] = {kFeedHolder, kKeyPictures, kButtonSounds};
    BYTE code[ARRAYSIZE(stand)][14], global[ARRAYSIZE(kGlobals)][8];
    for (size_t i = 0; i < ARRAYSIZE(stand); ++i) memcpy(code[i], img + stand[i].at, 14), StandIn(stand[i].at, stand[i].f);
    for (size_t i = 0; i < ARRAYSIZE(kGlobals); ++i) memcpy(global[i], img + kGlobals[i], 8);
    static LbGame game;
    LbGame& g = game;
    LONG64 now = 0;
    const int comes = 0x1111, pressed = 0x2222, marked = 0x3333;
    const auto address = [](const void* p) { return reinterpret_cast<uint64_t>(p); };
    const auto entry = [&](int i) { return g.screen + 0x28 + i * 0xB8; };
    const auto fresh = [&] {
        memset(static_cast<void*>(&g), 0, sizeof(g)), g_lb = &g, g.known = true;
        Put(g.buttons, 0x25068, address(g.player)), g.player[0x739D] = 1, Put(g.player, 0x5B40, address(g.keys)), g.keys[5] = 1, Put(g.holder, 0x18, address(g.screen));
        Put(g.pictures, 0x88, address(g.atlas)), Put(g.picture[0], 0x30, address(g.picture[1])), Put(g.picture[0], 0x50, address(g.picture[1] + 8));
        Put(g.drawn, 8, address(g.screen)), Put(g.icon, 0x20, address(g.place));
        BYTE* const r = g.buttons + 0x38388 + 0xC0 * 0xB8;
        const int action = kBoardAction;
        memcpy(r, &action, 4), r[5] = 1, memcpy(r + 0x98, &comes, 4), memcpy(r + 0x80, &pressed, 4), memcpy(r + 0x68, &marked, 4);
        SetGlobal(kFeedHolder, g.holder), SetGlobal(kKeyPictures, g.pictures), SetGlobal(kButtonSounds, g.atlas);
        b = {}, b.on = true;
        b.list.call_original = reinterpret_cast<decltype(b.list.call_original)>(&LbList), b.text.call_original = reinterpret_cast<decltype(b.text.call_original)>(&LbText), b.key.call_original = reinterpret_cast<decltype(b.key.call_original)>(&LbKey);
        g.shows = 3, g.action[0] = 0x25, g.action[1] = kBoardAction, g.action[2] = 0x31, now = Clock();
    };
    const auto tell = [&](int scan, float ring = 0, int presses = 0) { LandButtonTell(scan, ring, presses, Clock()), ButtonListHook(g.buttons); };
    const auto actions = [&](int first, int second, int third, int count) { return Rd<int>(entry(0), 4) == first && Rd<int>(entry(1), 4) == second && Rd<int>(entry(2), 4) == third && ButtonsNow(g.screen) == count; };

    fresh(), tell(0);
    const bool none = actions(0x25, kBoardAction, 0x31, 3) && !b.up;
    tell(0x26);
    const bool under = b.up && b.at == 2 && actions(0x25, kBoardAction, kBoardAction, 4) && IsLandButton(entry(2)) && !IsLandButton(entry(1)) && Rd<int>(entry(3), 4) == 0x31 && g.scan == 0x26 && entry(2)[0xC] == 1 && entry(2)[0x18] == 9;
    Check(none && under, "landing button: it stands directly after the game's own button for the ship, and that and all others stay");
    for (int i = 0; i < 100; ++i) tell(0x26, 0.5f);
    Check(!g.dirty && IsLandButton(entry(2)) && ButtonsNow(g.screen) == 4 && Rd<float>(entry(2), 0x88) == 0.5f && b.shown == 1 && g.sound_count == 1 && g.sounds[0] == comes, "landing button: the game never meets it in its own list; it is there once, its ring as told, and it sounds once when it comes");
    tell(0x26, 1, 1);
    const bool press = entry(2)[0x8E] == 1 && !entry(2)[0x8F] && g.sound_count == 2 && g.sounds[1] == pressed;
    tell(0x26, 1, 1);
    Check(press && !entry(2)[0x8E] && g.sound_count == 2, "landing button: pressed: the game's own animation and sound, one time");
    tell(0);
    Check(!b.up && !g.dirty && actions(0x25, kBoardAction, 0x31, 3) && !IsLandButton(entry(3)), "landing button: it goes away without a trace");
    BYTE* text = nullptr;
    tell(0x26);
    const bool ours = !strcmp(reinterpret_cast<char*>(*ButtonTextHook(g.drawn, &text, 2)), "Land DHV Magellan"), its = !strcmp(reinterpret_cast<char*>(*ButtonTextHook(g.drawn, &text, 1)), "Board DHV Magellan");
    const bool outside = !strcmp(reinterpret_cast<char*>(*ButtonTextHook(g.drawn, &text, 8)), "Board DHV Magellan");
    Check(ours && its && outside && !b.dead, "landing button: it says Land DHV Magellan, and the game's own buttons keep their words");
    ButtonKeyHook(g.icon, 1, 0x21, 0);
    const bool own_key = g.slot_seen == 0x21 && !g.takes;
    tell(0x25), ButtonKeyHook(g.icon, 1, kLandSlot, 0), ButtonKeyHook(g.icon, 1, kLandSlot, 0);
    const bool letter = g.slot_seen == 0x21 && g.scan == 0x25 && g.takes == 1 && g.taken == g.picture[1];
    ButtonKeyHook(g.icon, 1, kLandSlot, 1);
    Check(own_key && letter && g.taken == g.picture[1] + 8, "landing button: the picture is that of its own key, and the game is never asked for a slot it does not have");

    fresh(), g.shows = 0, tell(0x26);
    const bool alone = b.up && b.at == 0 && b.alone == 1 && ButtonsNow(g.screen) == 1 && !g.sound_count;
    g.shows = 2, g.action[1] = 0x31, tell(0x26);
    Check(alone && b.at == 2 && !g.dirty, "landing button: without the game's own button for the ship it is the last one");
    fresh(), g.shows = 8, tell(0x26);
    const bool full = !b.up && b.full == 1 && ButtonsNow(g.screen) == 8;
    g.shows = 7, tell(0x26);
    Check(full && b.up && ButtonsNow(g.screen) == 8 && !b.dead, "landing button: eight are there already: it waits for room and takes nobody's place");
    fresh(), g.player[0x739D] = 0, tell(0x26);
    const bool hidden = !b.up;
    g.player[0x739D] = 1, g.screen[0x5E8] = 1, tell(0x26);
    const bool busy = !b.up;
    g.screen[0x5E8] = 0, tell(0x26);
    const bool there = b.up;
    LandButtonTell(0x26, 0, 0, Clock() - g_echo.freq), ButtonListHook(g.buttons);
    Check(hidden && busy && there && !b.up, "landing button: the game shows no buttons: neither does the mod; nobody tells it anything any more: it goes");
    fresh(), g.known = false, tell(0x26);
    const bool waits = !b.up && LandKeyBare(0) && LandButtonReady('L') && !b.shown;
    tell(0x26);
    BYTE* named = nullptr;
    const bool lettered = b.up && b.shown == 1 && !strcmp(reinterpret_cast<char*>(*ButtonTextHook(g.drawn, &named, 2)), "[L] Land DHV Magellan");
    Check(waits && lettered, "landing button: no picture of the key: first another key may take its place, and if none does, the button comes with the letter in its words");
    tell(0), g.known = true, tell(0x26);
    Check(b.up && !LandKeyBare(0) && !strcmp(reinterpret_cast<char*>(*ButtonTextHook(g.drawn, &named, 2)), "Land DHV Magellan"), "landing button: the picture is there later on: the button is as it should be");
    bool same_keys = ARRAYSIZE(kLandScans) == ARRAYSIZE(kLandKeys);
    for (size_t i = 0; i < ARRAYSIZE(kLandScans); ++i) same_keys = same_keys && kLandScans[i] == kLandKeys[i].scan && kLandLetters[i][1] == kLandKeys[i].name;
    Check(same_keys, "landing button: its keys and letters are the ones the landing asks with");
    fresh();
    const BYTE mark = 1;
    g.buttons[0x38388 + 0xC0 * 0xB8 + 0xA] = 1, tell(0x26), b.marked = mark, LearnFromBoard(b, g.buttons, entry(1));
    Check(b.done.id == marked, "landing button: a button the game marks has its other sound");
    {
        SeatButton& q = g_seat_button;
        const auto says = [&](LONG what, LONG presses = 0) { SeatButtonTell(what, presses, Clock()), ButtonListHook(g.buttons); };
        q = {}, fresh(), says(kSaysNothing);
        const bool quiet = !q.up && ButtonsNow(g.screen) == 3;
        says(kSaysRideAlong);
        BYTE* line = nullptr;
        const bool last = q.up && q.at == 3 && IsSeatButton(entry(3)) && ButtonsNow(g.screen) == 4 && !strcmp(reinterpret_cast<char*>(*ButtonTextHook(g.drawn, &line, 3)), "Ride Along") && !strcmp(reinterpret_cast<char*>(*ButtonTextHook(g.drawn, &line, 1)), "Board DHV Magellan");
        Check(quiet && last, "second seat's button: beside his truck it stands last and says Ride Along, and the game's own buttons keep their words");
        ButtonKeyHook(g.icon, 1, kSeatSlot, 0);
        Check(g.slot_seen == kGetOn && kGetOnSlot == kGetOn && !g.takes, "second seat's button: its key is the game's own for getting on a vehicle, whatever the player has set");
        for (int i = 0; i < 100; ++i) says(kSaysRideAlong);
        const bool steady = q.shown == 1 && ButtonsNow(g.screen) == 4 && !entry(3)[0x8E];
        says(kSaysGetOut, 1);
        const bool out = entry(3)[0x8E] == 1 && !strcmp(reinterpret_cast<char*>(*ButtonTextHook(g.drawn, &line, 3)), "Get Out");
        says(kSaysGetOut, 1);
        Check(steady && out && !entry(3)[0x8E], "second seat's button: in the seat it says Get Out, and a press shows one time");
        says(kSaysNothing);
        Check(!q.up && actions(0x25, kBoardAction, 0x31, 3) && !IsSeatButton(entry(3)) && !entry(3)[0x8C], "second seat's button: it goes away without a trace");
        LandButtonTell(0x26, 0, 0, Clock()), says(kSaysRideAlong);
        const bool both = IsLandButton(entry(2)) && IsSeatButton(entry(4)) && ButtonsNow(g.screen) == 5;
        LandButtonTell(0, 0, 0, Clock()), says(kSaysNothing);
        Check(both && ButtonsNow(g.screen) == 3 && actions(0x25, kBoardAction, 0x31, 3), "second seat's button: together with the landing button, both in their places, and both leave");
        g.shows = 8, says(kSaysRideAlong);
        const bool full_now = !q.up && q.full == 1 && ButtonsNow(g.screen) == 8;
        g.shows = 3, SeatButtonTell(kSaysRideAlong, 0, Clock() - g_echo.freq), ButtonListHook(g.buttons);
        const bool old = !q.up;
        g.player[0x739D] = 0, says(kSaysRideAlong);
        Check(full_now && old && !q.up && !q.dead && !b.dead, "second seat's button: no room, nobody tells it anything, or the game shows no buttons: it is not there");
        fresh(), q = {}, Put(g.holder, 0x18, 0x10), says(kSaysRideAlong);
        Check(q.dead != 0, "second seat's button: a fault inside it switches it off");
        q = {};
    }
    fresh(), Put(g.holder, 0x18, 0x10), tell(0x26);
    g_seat_button = {};
    Check(b.dead && !LandButtonReady('L'), "landing button: a fault inside it: only this part goes off");
    ButtonKeyHook(g.icon, 1, kLandSlot, 0);
    Check(!g.slot_seen && !g.takes, "landing button: and even then the game is never asked for a slot it does not have");

    for (size_t i = 0; i < ARRAYSIZE(stand); ++i) PutBack(img + stand[i].at, code[i], 14);
    for (size_t i = 0; i < ARRAYSIZE(kGlobals); ++i) SetGlobal(kGlobals[i], Rd<void*>(global[i], 0));
    b = was, b.key.Enable(), b.text.Enable(), b.list.Enable();
}

static void LandRehearsal(BYTE* img) {
    LandButtonRehearsal(img);
    const LandButton button_was = g_land_button;
    g_land_button.list.Disable(), g_land_button.text.Disable(), g_land_button.key.Disable();
    const ShipLand was = g_land;
    Check(was.on && was.step.written && was.near_.written && was.far_.written, "landing: the game's code is as it was read, and its three hooks are in");
    g_land.step.Disable(), g_land.near_.Disable(), g_land.far_.Disable();
    static NearPage page;
    page.Allocate(img, g_echo.size);
    bool off = true;
    for (uint32_t at : {0xBB53B2u, 0xBB67B9u, 0xBB65F9u, 0xBB53D1u, 0xBB57C5u, 0xBB57EBu, 0xBB680Fu, 0xBB68D2u, 0xBB6719u, 0xBB6918u, 0xBB6762u, 0xBB6CE3u, 0xBBC9E8u, 0xBBCA20u, 0xBBCA2Au, 0xBBCA37u, 0xF67F7Au, 0xAF2FBFu}) {
        DWORD old;
        VirtualProtect(img + at, 1, PAGE_EXECUTE_READWRITE, &old), img[at] ^= 1;
        g_land.on = true, page.used = 0, PrepareLand(page), off = off && !g_land.on;
        img[at] ^= 1, VirtualProtect(img + at, 1, old, &old);
    }
    Check(off, "landing: one byte that differs, and it stays off");
    g_land = was, g_land.step.Enable(), g_land.near_.Enable(), g_land.far_.Enable();
    g_land_button = button_was, g_land_button.list.Enable(), g_land_button.text.Enable(), g_land_button.key.Enable();

    const struct { uint32_t at; const void* fn; } stand[] = {
        {kGetFact, reinterpret_cast<const void*>(&SlGet)}, {kSetFact, reinterpret_cast<const void*>(&SlSet)}, {kGetFloatFact, reinterpret_cast<const void*>(&SlGetFloat)}, {0x1DB520, reinterpret_cast<const void*>(&SlSetFloat)},
        {0xBB6970, reinterpret_cast<const void*>(&SlNothing)}, {0xBB6320, reinterpret_cast<const void*>(&SlNothing)}, {0xBB5A00, reinterpret_cast<const void*>(&SlNothing)}, {0xBB5B70, reinterpret_cast<const void*>(&SlNothing)}};
    constexpr uint32_t kGlobals[] = {kShipManager, kFacts, kPlayerList, kKeyTable};
    BYTE code[ARRAYSIZE(stand)][14], global[ARRAYSIZE(kGlobals)][8];
    for (size_t i = 0; i < ARRAYSIZE(stand); ++i) memcpy(code[i], img + stand[i].at, 14), StandIn(stand[i].at, stand[i].fn);
    for (size_t i = 0; i < ARRAYSIZE(kGlobals); ++i) memcpy(global[i], img + kGlobals[i], 8);
    static BYTE facts[8];
    SetGlobal(kFacts, facts);

    static SlPc pc[2];
    SlPc &host = pc[0], &guest = pc[1];
    static Tables out[2], in[2];
    static Courier way[2], back[2];
    static BYTE empty[8];
    LONG64 now = 9000 * g_echo.freq;
    bool open = true, sound = true, leaving = false, wired = true;
    const auto step = [&](SlPc& p, const SlPc& o, bool is_guest) {
        g_sl = &p, SetGlobal(kShipManager, p.m), SetGlobal(kPlayerList, p.list), Put(p.m, 0x30, p.loaded ? reinterpret_cast<uint64_t>(p.c) : 0);
        if (p.rides) PutD(p.sam, 0x660, 50 + p.height + 3.5);
        ShipOne& tell = p.mine[0];
        const bool hull = p.loaded && SlFlat(p) < 25 && fabs(Rd<double>(p.sam, 0x660) - (50 + p.height)) < 15;
        tell.aboard = static_cast<BYTE>((hull && !p.room ? 1 : 0) | p.room | (Rd<int>(p.m, 0xC0) & 0x100 ? 4 : 0)), tell.down = p.loaded ? p.c[0x194] : 3;
        LandIn i = p.in;
        i.world = true, i.session = open && !leaving, i.leaving = leaving, i.guest = is_guest, i.now = now;
        const ShipOne &a = p.mine[0], &b = p.his[0];
        i.known = a.state == 2 && b.state == 2, i.apart = i.known && memcmp(a.point, b.point, 16), i.same = i.known && !i.apart && !a.moving && !b.moving;
        i.me.aboard = a.aboard, i.him.aboard = b.aboard;
        i.free = true, i.me.there = !p.in.me.there, i.him.there = open && !p.in.him.there;
        memcpy(i.me.at, p.sam + 0x650, 24), memcpy(i.him.at, o.sam + 0x650, 24);
        i.place_known = !p.loaded, memcpy(i.place, p.c + 0x150, 24);
        g_land = p.s, LandStep(g_land, i, p.mine[0], p.his[0]);
        if (p.loaded) Call<void>(kShipStep, p.c), SlGraph(p);
        p.s = g_land;
    };
    const auto run = [&](int steps) {
        for (int n = 0; n < steps; ++n) {
            now += g_echo.freq / 60;
            step(host, guest, false), step(guest, host, true);
            for (int i = 0; i < 2 && open; ++i) {
                SendTables(&out[i], &way[i]);
                static BYTE packet[4096];
                const int size = PutParcels(&way[i], now, g_echo.freq / 10, packet, sizeof(packet));
                static int missed[2];
                if (PkAny() % 4 || missed[i] == 2 || host.s.his_down < 0 || guest.s.his_down < 0) missed[i] = 0, sound = GetParcels(&back[i], packet, size, false, true) >= 0 && sound;
                else ++missed[i];
                while (const Parcel* p = NextParcel(&back[i])) sound = TakeParcel(&in[i], p->data, p->bytes, 0) && sound, Opened(&back[i]);
                const int a = PutParcels(&back[i], now, g_echo.freq / 10, packet, sizeof(packet));
                GetParcels(&way[i], packet, a, true, false);
            }
        }
    };
    const auto fresh = [&](int hosts, int guests, int first = 90) {
        open = true, leaving = false, g_sl_feed = g_sl_ready = true, g_sl_key = 0;
        SlFresh(host, hosts), SlFresh(guest, guests);
        for (SlPc& p : pc) p.s.step = was.step, p.s.near_ = was.near_, p.s.far_ = was.far_, p.s.on = true, p.s.key = 0, p.s.ready = &SlReady, p.s.warn = &SlWarn, p.under = 0;
        for (int i = 0; i < 2; ++i) {
            for (Tables* t : {&out[i], &in[i]}) {
                *t = {};
                for (int k = 0; k < 21; ++k) t->table[k].first = empty, t->table[k].stride = 8, t->table[k].slots = 1, t->table[k].live = [](const Table&, const BYTE*, int, uint64_t* key) { return *key = 0, false; };
                t->tables = 21;
            }
            if (OpenCourier(&way[i]) && OpenCourier(&back[i])) ForgetCourier(&way[i]), ForgetCourier(&back[i]);
            SetShipOneTableAt(&out[i], pc[i].mine, &pc[i].with), SetShipOneTableAt(&in[i], pc[1 - i].his, &pc[1 - i].with);
            wired = OpenTables(&out[i]) && OpenTables(&in[i]) && out[i].tables == 23 && in[i].tables == 23 && OpenCourier(&way[i]) && OpenCourier(&back[i]) && wired;
        }
        run(first);
    };
    const auto states = [&](int a, int b) { return host.c[0x194] == a && guest.c[0x194] == b; };
    const auto show = [&](const char* what) {
        for (const SlPc& p : pc) printf("  %s: state %d, %.0f m up, told near %ld far %ld hold %ld, facts %d %d, order %d, down %d, his %d, waits %lld, gave up %d, wrong %d\n", what, p.c[0x194], p.height, p.s.say_near, p.s.say_far, p.s.hold, p.facts[7], p.facts[8], p.s.order, p.mine[0].down, p.his[0].down, p.s.waits, p.s.gave_up, p.wrong);
    };
    const auto check = [&](bool ok, const char* what) { if (!ok) show("landing"); Check(ok, what); };
    const auto boards = [&](SlPc& p) {
        const ULONG boarding = 0x100, nothing = 0;
        memcpy(p.m + 0xC0, &boarding, 4), SlState(p, 0), run(10), SlAt(p, 10, 3.5), memcpy(p.m + 0xC0, &nothing, 4);
    };
    const auto offered = [&] { return host.s.lines + guest.s.lines; };
    const auto look = [&](const SlPc& p) { return LandLookNow(p.s, now); };
    const auto press = [&](SlPc& p, int steps) { p.in.key = true, run(steps), p.in.key = false, run(2); };

    open = false, fresh(3, 3);
    open = false, run(5), SlAt(host, 119), run(60);
    const bool comes_down = host.c[0x194] == 4;
    run(600);
    const bool down_alone = host.c[0x194] == 0 && guest.c[0x194] == 3;
    SlAt(host, 219), run(200);
    const bool stays = host.c[0x194] == 0;
    SlAt(host, 221), run(400);
    check(wired && comes_down && down_alone && stays && host.c[0x194] == 3 && !host.s.near_yes && !host.s.far_yes && !offered() && !look(host).on && !look(guest).on, "landing: nobody on the line: it lands when he comes near and rises when he is far, as the game does it; the mod says nothing");

    fresh(3, 3), SlAt(host, 110), SlAt(guest, 105), run(1200);
    check(states(3, 3) && !host.facts[8] && !guest.facts[8] && !host.wrong && !guest.wrong, "landing: together it does not land by itself, however near and however long they stand there");
    check(offered() == 2 && look(host).on && look(guest).on && look(host).key == 'L' && look(host).scan == 0x26 && g_sl_key == 'L' && host.s.offers && guest.s.offers, "landing: each of them gets the button, with the key L in it, once and not again and again");
    SlAt(host, 300), run(5), SlAt(host, 100), run(5);
    {
        const int was_offered = offered(), was_key = host.s.key;
        bool each = true;
        for (int k = 1; k < static_cast<int>(ARRAYSIZE(kLandKeys)); ++k) host.s.key = k, run(5), each = each && look(host).on && look(host).key == kLandKeys[k].name && look(host).scan == kLandKeys[k].scan;
        check(each && offered() == was_offered, "landing: with another key free the button shows that key");
        host.s.key = was_key;
    }
    check(offered() == 3, "landing: he went away and came back: offered once more");
    SlAt(host, 300), run(2);
    const bool away = !look(host).on;
    SlAt(host, 100), run(2);
    const bool again = look(host).on;
    SlState(host, 0), run(1);
    const bool on_ground = !look(host).on;
    check(away && again && on_ground, "landing: the button goes away when he does, and when the ship does not float");
    fresh(3, 3), SlAt(host, 100), run(30);
    { const bool there = look(host).on;
      const ULONG boarding = 0x100, nothing = 0;
      memcpy(host.m + 0xC0, &boarding, 4), run(1);
      const bool while_boarding = !look(host).on;
      memcpy(host.m + 0xC0, &nothing, 4), run(1);
      const bool back_again = look(host).on;
      open = false, run(1);
      check(there && while_boarding && back_again && !look(host).on, "landing: the button goes away while he boards the ship, and when the line is lost"); }
    fresh(3, 3), SlAt(host, 115), SlAt(guest, 115), run(1200);
    const bool from_afar = offered() == 2 && look(host).on;
    SlAt(host, 90), run(1200);
    const bool stays_on = offered() == 2 && look(host).on;
    SlAt(host, 90), run(5);
    const float ring_before = look(host).ring;
    host.in.key = true, run(20);
    const float ring_part = look(host).ring;
    run(15);
    const float ring_more = look(host).ring;
    host.in.key = false, run(2);
    const bool lets_go_of_it = look(host).ring == 0 && look(host).on && !host.s.presses;
    host.in.key = true, run(47);
    const bool full_ring = host.s.presses == 1 && look(host).on && look(host).ring == 1;
    run(30), host.in.key = false;
    if (!full_ring || look(host).on) printf("  landing: the ring: %.2f %.2f %.2f, presses %d, on %d\n", ring_before, ring_part, ring_more, host.s.presses, look(host).on);
    check(from_afar && stays_on && ring_before == 0 && ring_part > 0.3f && ring_part < 0.5f && ring_more > ring_part && ring_more < 0.9f && lets_go_of_it && full_ring && !look(host).on, "landing: one button for one approach; its ring fills while he holds the key and is empty when he lets go; it is full when it counts, and then the button goes");
    fresh(3, 3), SlAt(host, 10), run(60);
    check(!host.s.lines && !look(host).on, "landing: he comes under the ship from the start: no button there");
    fresh(3, 3), SlAt(host, 100), SlAt(guest, 90), run(600);
    press(host, 30);
    const bool tap = !host.s.presses;
    press(host, 50), run(60);
    for (int n = 0; n < 60 && !states(4, 4); ++n) run(1);
    const bool both_down = states(4, 4), high = host.height > 50 && guest.height > 50;
    run(600);
    check(tap && both_down && high && states(0, 0) && host.s.presses == 1 && host.s.orders == 1 && host.mine[0].land == 1 && !host.s.no_hold && !guest.s.no_hold, "landing: the host holds the key (a tap is nothing): it comes down on both PCs, with its own slow way down");
    SlAt(guest, 400), run(900);
    const bool one_left = states(0, 0);
    SlAt(host, 219), run(400);
    const bool not_yet = states(0, 0);
    SlAt(host, 221), run(400);
    check(one_left && not_yet && states(3, 3) && host.s.rose == 1 && guest.s.rose == 1, "landing: one stays with it: it stays down on both PCs. Both are away: it rises on both");
    SlAt(host, 100), SlAt(guest, 100), run(600);
    check(states(3, 3), "landing: and it does not come down by itself after that either");
    host.in.key = false, press(guest, 60), run(600);
    check(states(0, 0) && guest.s.presses == 1 && host.s.by_guest == 1 && host.s.orders == 2, "landing: the guest asks for it: the host's PC lets it land, on both");
    run(200), SlAt(guest, 500), SlAt(host, 500), run(500);
    SlAt(guest, 100), run(30), press(guest, 60), run(600);
    check(states(0, 0) && host.s.by_guest == 2 && guest.mine[0].land == 2 && sound, "landing: the guest alone at it, the host half a kilometre off: it lands for him too");
    host.room = 2, SlAt(guest, 500), run(600);
    const bool aboard = states(0, 0);
    host.room = 0, host.in.me.there = guest.in.him.there = true, run(600);
    const bool loads = states(0, 0);
    host.in.me.there = guest.in.him.there = false, run(400);
    check(aboard && loads && states(3, 3), "landing: somebody aboard, or somebody whose place is not known, is not away: it stays down for him");
    fresh(0, 0, 0), SlAt(host, 100), SlAt(guest, 60), run(100), SlAt(host, 400), host.in.him.away = true, host.in.him.there = true, SlAt(guest, 60), guest.room = 2, run(200);
    const bool in_room = host.c[0x194] == 0;
    guest.room = 0, run(100);
    check(host.c[0x194] != 0, "landing: he is in another region: that is away");
    check(in_room, "landing: he is in the ship's own room, whatever region the game calls that: he is aboard, and not away");
    host.in.him = {};

    fresh(3, 3), host.in.key = true, SlAt(host, 100), run(200);
    const bool held_before = !host.s.presses;
    host.in.key = false, run(2), host.in.key = true, run(300);
    check(held_before && host.s.presses == 1 && host.s.orders == 1, "landing: a key that was down before he came does not count; one long press is one");
    fresh(3, 3), host.s.key = -1, SlAt(host, 100), host.in.key = true, run(5), host.in.key = false, run(5), host.in.key = true, run(100);
    check(!offered() && !look(host).on && !host.s.presses, "landing: no key is free: nothing is offered and nothing happens");
    fresh(3, 3), host.metres[4] = 400, SlAt(host, 131), run(60);
    const bool too_far = !offered() && !look(host).on;
    g_sl_ready = false, SlAt(host, 100), run(5), press(host, 60);
    const bool without = !offered() && !look(host).on && !host.s.presses;
    g_sl_ready = true, run(5);
    check(too_far && without && offered() == 1 && look(host).on, "landing: not offered from too far; the button cannot be shown: the key does nothing; it can: offered");

    fresh(3, 3), SlAt(guest, 20), SlAt(host, 100), run(10), press(host, 60), run(400);
    const bool waits_up = states(3, 3) && host.s.order && host.s.too_soon == 1 && !host.s.gave_up;
    SlAt(guest, 100), run(90);
    check(waits_up && states(4, 4), "landing: the other one stands under it: it waits up there, and comes down when he has left");
    const bool both_told = host.under == 1 && guest.under == 1;
    SlAt(guest, 30), run(30);
    const float at = guest.height, at_host = host.height;
    run(300);
    const bool hangs = states(4, 4) && guest.height == at && host.height == at_host && at > 5 && at_host > 5 && guest.s.held > 250;
    SlAt(guest, 100), run(600);
    check(hangs && states(0, 0), "landing: he runs under it on its way down: it waits in the air on both PCs, and goes on when he is out");
    check(both_told && host.under == 1 && guest.under == 1, "landing: somebody is under it: both are told so, once for each landing, however often he runs in and out");
    fresh(3, 3), SlAt(guest, 100), SlAt(host, 100), run(70), SlAt(host, 20), g_sl_feed = false, press(guest, 60), run(100);
    const bool no_feed = !host.under && !guest.under && states(3, 3);
    g_sl_feed = true, run(70);
    const bool both_now = host.under == 1 && guest.under == 1;
    SlAt(host, 100), run(900);
    check(no_feed && both_now && states(0, 0) && host.under == 1 && guest.under == 1, "landing: the guest asks and the host stands under it: told on both, as soon as the feed is there");
    fresh(3, 3), SlAt(guest, 100), SlAt(host, 100), run(70), press(guest, 60), run(900);
    check(states(0, 0) && !host.under && !guest.under, "landing: nobody is under it: that line is not shown");
    fresh(3, 3), SlAt(guest, 20, 140), SlAt(host, 100), run(10), press(host, 60), run(90);
    check(states(4, 4), "landing: somebody high above it on a rock is not under it");
    guest.rides = true, run(600);
    check(states(0, 0) && !guest.s.held && !host.s.held, "landing: somebody on its deck comes down with it, and does not hold it up");
    fresh(3, 3), SlAt(guest, 100), SlAt(host, 100), run(10), press(host, 60);
    for (int n = 0; n < 900 && guest.height > 12; ++n) run(1);
    SlAt(guest, 10), run(5);
    { const float low = guest.height;
      run(400);
      const bool spared = guest.mine[0].aboard == 1 && low > 5 && guest.c[0x194] == 4 && guest.height == low;
      SlAt(guest, 100), run(400);
      check(spared && states(0, 0), "landing: he runs under its middle in its last metres, where the other part takes him for aboard already: it waits for him all the same"); }
    fresh(3, 3), host.metres[4] = host.metres[5] = guest.metres[4] = guest.metres[5] = 30, SlAt(host, 20), run(60);
    const bool not_below = !offered();
    SlAt(host, 60), run(60), press(host, 60), run(600);
    check(not_below && offered() == 1 && states(0, 0), "landing: its own metres for near are smaller than its hull: he is asked beside it and not under it, so that he is not in its way himself");
    fresh(3, 3);
    { const float wide = 200; memcpy(host.common + 0x20, &wide, 4), memcpy(guest.common + 0x20, &wide, 4); }
    SlAt(host, 100), SlAt(guest, 120), run(60), press(host, 60), run(600);
    check(states(0, 0) && !host.s.too_soon, "landing: the area of its point is far wider than the ship: who stands in it is not under the ship");
    fresh(3, 3), guest.timed = true, SlAt(guest, 100), SlAt(host, 100), run(10), press(host, 60), run(60);
    for (int n = 0; n < 600 && guest.c[0x194] != 4; ++n) run(1);
    SlAt(guest, 30), run(600);
    const bool fell = guest.c[0x194] == 0 && guest.s.no_hold && guest.s.jumped == 1 && !host.s.no_hold;
    guest.s.held = 0, SlAt(guest, 400), SlAt(host, 400), run(600);
    const bool rose = states(3, 3);
    SlAt(guest, 30), SlAt(host, 100), run(60), press(host, 60), run(200);
    const bool never_begins = states(3, 3);
    SlAt(guest, 100), run(90);
    for (int n = 0; n < 600 && guest.c[0x194] != 4; ++n) run(1);
    SlAt(guest, 30), run(5);
    check(fell && rose && never_begins && guest.c[0x194] == 4 && !guest.s.held, "landing: the data brings it down whether it waits or not: noticed, and from then on it is not held in the air; it still does not begin while somebody is under it");

    fresh(3, 3), SlAt(guest, 100), SlAt(host, 300), run(60), boards(guest), run(1500);
    check(states(0, 0) && host.s.by_boarding == 1 && guest.s.by_boarding == 1 && !guest.ups, "landing: his ship goes down because he boards it there: mine follows, and his does not rise again under him");
    fresh(3, 3), SlAt(host, 100), SlAt(guest, 300), run(60), boards(host), run(1500);
    check(states(0, 0) && host.s.by_boarding == 1 && !host.ups, "landing: the host's goes down because he boards it: the guest's follows");
    fresh(3, 3), SlAt(guest, 100), SlAt(host, 300), run(60), boards(guest), run(60), SlAt(guest, 30), run(1500);
    check(states(0, 0) && !guest.ups && !host.s.held, "landing: he walks out over the ramp before mine is down: he is beside a ship that stands, nothing can fall on him, and mine comes down");
    fresh(3, 3), SlAt(guest, 100), SlAt(host, 300), run(60), SlState(guest, 0), run(1500);
    check(states(3, 3) && !host.s.orders && guest.ups == 1, "landing: his ship goes down and he is not aboard: mine stays up, and his rises again");
    { const ULONG boarding = 0x100;
      fresh(3, 0, 0), memcpy(guest.m + 0xC0, &boarding, 4), run(200);
      const bool kept = guest.c[0x194] == 0 && !guest.ups;
      memset(guest.m + 0xC0, 0, 4), run(900);
      check(kept && states(3, 3), "landing: while he is being boarded his ship is not sent up"); }

    fresh(3, 0), run(300);
    const bool up = states(3, 3);
    fresh(0, 3, 0), SlAt(host, 100), run(700);
    check(up && states(0, 0), "landing: he joins and his ship is not where mine is: his does what mine has done");
    fresh(0, 3, 0), SlAt(host, 100), SlAt(guest, 20), run(700);
    const bool not_on_him = guest.c[0x194] == 3 && !guest.s.gave_up;
    SlAt(guest, 100), run(700);
    check(not_on_him && states(0, 0), "landing: he stands under his when he joins: it waits for him");
    fresh(0, 3, 0), SlAt(host, 30), SlAt(guest, 100), run(700);
    check(states(0, 0), "landing: he joins while I stand beside my ship, which is down: on his PC I am under his, but nothing can fall on me, and his comes down");
    fresh(3, 3), host.loaded = false, SlAt(host, 900), SlAt(guest, 100), run(60), press(guest, 60), run(700);
    const bool far_off = guest.c[0x194] == 0 && host.mine[0].down == 0;
    SlPart(host), run(700);
    check(far_off && states(0, 0), "landing: the host is so far off that the ship is not loaded there: it lands for the guest, and the host's follows when it is loaded");
    host.loaded = false, SlAt(guest, 400), run(500);
    check(guest.c[0x194] == 3 && host.mine[0].down == 3, "landing: and it rises again when the guest is away");
    host.loaded = false, SlAt(guest, 100), run(60), press(guest, 60), run(700), SlPart(host), SlState(host, 3), host.downs = guest.ups = 0, run(900);
    check(states(0, 0) && host.downs == 1 && !guest.ups, "landing: mine is loaded and the data puts it into the sky, although it was down: it lands, and his stays down");
    fresh(3, 3), guest.loaded = false, SlAt(guest, 900), SlAt(host, 100), run(120), SlAt(guest, 300), SlPart(guest), run(900);
    check(states(3, 3) && !host.downs && !host.s.orders && guest.ups == 1, "landing: he comes from far and his ship is loaded there, on the ground as always: mine does not land for that, and his rises");
    fresh(3, 3), host.loaded = false, SlAt(host, 900), SlAt(guest, 100), run(120), SlAt(host, 300), SlPart(host), run(900);
    check(states(3, 3) && !guest.downs && host.ups == 1 && !host.s.young, "landing: I come from far and mine is loaded, on the ground as always: his does not land for that, and mine rises, although he is near it");
    fresh(3, 3), host.loaded = false, SlAt(host, 900), SlAt(guest, 100), run(120), SlAt(host, 10, 3.5), SlPart(host), run(900);
    check(states(0, 0) && !host.ups, "landing: I arrive inside it: that ship stays down, and his comes down to it");
    fresh(3, 3), host.loaded = false, SlAt(host, 900), SlAt(guest, 100), run(120), SlAt(host, 40), SlPart(host), run(1200);
    const bool waits_long = states(0, 3) && !guest.downs;
    run(3000);
    check(waits_long && states(0, 0) && guest.downs == 1, "landing: mine is loaded and cannot rise, because I stand at it: his waits a minute, then comes down, so that both have the same");
    fresh(3, 3), host.loaded = false, SlAt(host, 900), SlAt(guest, 100), run(120), SlAt(host, 40), SlPart(host), run(60), press(guest, 60), run(700);
    check(states(0, 0) && host.s.by_guest == 1 && !host.ups && !host.s.young, "landing: and when somebody asks for the landing meanwhile, it is down already, and his comes at once");
    fresh(0, 0, 0), SlAt(host, 100), SlAt(guest, 500), run(60), host.mine[0].moving = 1, host.in.me.there = guest.in.him.there = true, run(400);
    const bool patient_far = states(0, 0) && !guest.ups;
    host.mine[0].moving = 0, host.in.me.there = guest.in.him.there = false, run(400);
    check(patient_far && states(0, 0) && !guest.ups, "landing: the host at the landed ship loads for a while: the guest's does not rise for that, however far he is");
    fresh(0, 0, 0), guest.mine[0].point[3] ^= 1, SlAt(host, 100), SlAt(guest, 500), run(600);
    check(states(0, 3), "landing: the two ships are not at the same point: his rises when he is far, as the game does it");
    fresh(3, 3), guest.mine[0].point[3] ^= 1, SlAt(guest, 100), run(120), press(guest, 60), run(400);
    const bool not_alone = guest.s.presses == 1 && !guest.mine[0].land;
    run(400);
    check(not_alone && states(3, 0) && !host.s.orders, "landing: the two ships are not at the same point: his own lands when he asks for it, the host's is told nothing and stays up");
    ++guest.mine[0].land, run(60);
    check(states(3, 0) && host.s.refused == 1, "landing: a word for the host's ship all the same: not done, and noted");
    fresh(3, 3), guest.mine[0].point[3] ^= 1, SlAt(guest, 100), run(700);
    check(states(3, 3), "landing: the two ships are not at the same point, and he asks for nothing: his stays up");
    fresh(3, 3), guest.mine[0].state = host.mine[0].state = 0, run(60), SlAt(guest, 100), run(700);
    check(guest.c[0x194] == 0 && host.c[0x194] == 3, "landing: nothing is known of the host's ship: the guest's is the game's own");
    fresh(3, 3), SlAt(guest, 100), SlAt(host, 100), guest.mine[0].down = 0, run(1);
    { ShipOne bad = guest.mine[0];
      bad.down = 6;
      const bool state = !GoodShipOne(bad);
      bad.down = 5, bad.aboard = 8;
      check(state && !GoodShipOne(bad) && GoodShipOne(guest.mine[0]), "landing: a state that no ship has is refused"); }

    fresh(3, 3), SlAt(guest, 20), SlAt(host, 100), run(60), open = false, run(500);
    const bool spared = guest.c[0x194] == 3 && host.c[0x194] == 0;
    SlAt(guest, 100), run(700);
    check(spared && guest.c[0x194] == 0 && !guest.s.say_near, "landing: the line is lost while he stands under it: it does not drop on him, and is the game's own when he has left; the host's at once");
    fresh(3, 3), SlAt(guest, 30), SlAt(host, 100), SlState(guest, 4), run(30), open = false;
    { const float h = guest.height; run(100); const bool still = guest.height == h; leaving = true, run(2);
      check(still && !guest.s.say_near && !guest.s.hold && !host.s.say_near, "landing: on its way down it waits too; but when he leaves with a save the mod lets go of everything first"); }

    fresh(3, 3), SlAt(host, 100), SlAt(guest, 100), host.deaf = true, run(60);
    const LONG written = g_events_written;
    g_event_count = 0;
    press(host, 60), run(230);
    const bool patient = !host.s.gave_up;
    run(150);
    int told = 0;
    for (LONG i = written; i < g_events_written; ++i) told += strstr(g_events[i % kEvents], "THE GAME DOES NOT ANSWER") != nullptr;
    const bool gave_up = host.s.gave_up && !host.s.say_near && !host.s.say_far && told == 1;
    host.deaf = false, run(900);
    check(patient && gave_up && states(0, 0), "landing: the data does not answer within five seconds: said once in the log, and the ship is the game's own again; the guest's still follows it");
    open = false, run(5), open = true, run(5);
    check(!host.s.gave_up, "landing: with a new line it is tried again");
    fresh(3, 3), host.c[0x348] = 1, run(5), SlAt(host, 100), run(300);
    const bool fight = host.s.left_alone && !host.s.say_near;
    host.c[0x348] = 0, Put(host.c, 0x390, reinterpret_cast<uint64_t>(host.metres)), run(5);
    const bool helps = host.s.left_alone && !host.s.say_near;
    Put(host.c, 0x390, 0), host.metres[5] = -1, run(5);
    check(fight && helps && host.s.left_alone, "landing: the fight against it, a ship that shoots, or metres that make no sense: left to the game");
    fresh(3, 3), SlAt(host, 100), run(5);
    g_sl = &host, g_land = host.s, SetGlobal(kShipManager, host.m), SetGlobal(kPlayerList, host.list), Put(host.res, 0x40, 0x10);
    LandTell(host.c, 99, true);
    const bool none = g_land.missing == 1;
    SlBreaks(host.c);
    check(none && g_land.dead, "landing: a fault inside it: only this part goes off, and the game's own function is asked");
    Put(host.res, 0x40, reinterpret_cast<uint64_t>(host.fact)), SlAt(host, 100), host.facts[8] = 0, Call<void>(kShipStep, host.c);
    check(host.facts[8] == 1, "landing: and from then on the game answers for itself");

    static BYTE own[0x800], binds[2][3][0x58];
    memset(own, 0, sizeof(own)), memset(binds, 0, sizeof(binds));
    const auto bind = [&](int bank, int i, int which, int device, int raw) { memcpy(binds[bank][i] + which * 0x18 + 4, &device, 4), memcpy(binds[bank][i] + which * 0x18 + 0x14, &raw, 4); };
    const int three = 3;
    ShipLand k = {};
    SetGlobal(kKeyTable, nullptr), ReadLandKeys(k);
    const bool no_table = k.key == -1;
    SetGlobal(kKeyTable, own), ReadLandKeys(k);
    const bool no_list = k.key == -1 && !k.keys_read;
    memcpy(own + 0x418 + 8, &three, 4), Put(own, 0x418 + 0x10, reinterpret_cast<uint64_t>(binds[0])), bind(0, 0, 0, 2, 0x11), bind(0, 1, 0, 1, 0x26);
    ReadLandKeys(k);
    const bool l_free = k.key == 0 && k.keys_read;
    const LONG was_bare = g_land_button.bare;
    g_land_button.bare = 1, ReadLandKeys(k);
    const bool with_picture = k.key == 1;
    g_land_button.bare = 0x3F, ReadLandKeys(k);
    Check(with_picture && k.key == 0, "landing: of the free keys one the game has a picture of; if it has none at all, the first free one");
    g_land_button.bare = was_bare;
    bind(0, 2, 1, 2, 0x26), ReadLandKeys(k);
    const bool taken = k.key == 1 && k.key_used == 1;
    memcpy(own + 0x418 + 6 * 0x58 + 8, &three, 4), Put(own, 0x418 + 6 * 0x58 + 0x10, reinterpret_cast<uint64_t>(binds[1])), bind(1, 0, 0, 2, 0x25), bind(1, 0, 1, 2, 0x18), ReadLandKeys(k);
    const bool elsewhere = k.key == 3;
    bind(1, 1, 0, 2, 0x16), bind(1, 1, 1, 2, 0x24), bind(1, 2, 0, 2, 0x31), ReadLandKeys(k);
    Check(no_table && no_list && l_free && taken && elsewhere && k.key == -1, "landing: the key is one that none of the player's own key settings uses, on foot or anywhere else; none is free, or they cannot be read: no key");

    static Line line;
    static BYTE body[0x400], model[8];
    const bool two_was = g_two_pcs, apart_was = g_apart, open_was = g_pair.open;
    const PairRole role_was = g_pair.wire.pair.role;
    const LineState seen_was = g_pair.seen;
    auto* const line_was = g_net.play;
    auto* const model_was = g_echo.sam_model;
    auto* const entity_was = g_echo.sam_entity;
    const LONG64 bits_was = g_echo.s.bits0;
    const ShipOne mine_was = g_ship_one.mine[0], his_was = g_ship_one.his[0];
    const LeavePhase phase_was = g_leave.phase;
    SlFresh(host, 3), g_sl = &host, SetGlobal(kShipManager, host.m), Put(host.m, 0x30, reinterpret_cast<uint64_t>(host.c)), SetGlobal(kPlayerList, host.list), SetGlobal(kKeyTable, own);
    PutD(body, 0xE8, 1100), PutD(body, 0xF0, 2000), PutD(body, 0xF8, 50);
    line.state = LineState::Open, line.ready = true, line.his_word = kWordHere | kNoArea;
    g_echo.sam_model = model, g_echo.sam_entity = body, g_echo.s.bits0 = 0, g_net.play = &line, g_leave.phase = LeavePhase::Idle;
    const auto wired_as = [&](bool two, PairRole role) {
        g_two_pcs = two, g_apart = !two, g_pair.open = two, g_pair.wire.pair.role = role, g_pair.seen = two ? LineState::Open : LineState::Closed;
        const Detour a = g_land.step, b = g_land.near_, c = g_land.far_;
        g_land = {}, g_land.on = true, g_land.step = a, g_land.near_ = b, g_land.far_ = c, g_land.ready = &SlReady, g_land.warn = &SlWarn;
        g_ship_one.mine[0] = host.mine[0], g_ship_one.his[0] = host.mine[0], g_ship_one.his[0].down = 0, g_ship_one.mine[0].down = 0;
        LandStep(true);
    };
    wired_as(true, PairRole::Join);
    const bool guest_lands = g_land.say_near == 2 && g_ship_one.mine[0].down == 3;
    wired_as(true, PairRole::Host);
    const bool host_not = g_land.say_near == 1;
    g_leave.phase = LeavePhase::Save, LandStep(true);
    const bool lets_go = !g_land.say_near && !g_land.say_far && !g_land.hold;
    g_leave.phase = LeavePhase::Idle;
    wired_as(false, PairRole::Join);
    Check(guest_lands && host_not && lets_go && !g_land.say_near && !g_land.ship && g_ship_one.mine[0].down == 0, "landing: as it is wired: the guest's follows, the host's waits for a word, nothing while a save is written, nothing at all in the one-PC test");
    wired_as(true, PairRole::Host);
    static char text[2048];
    auto* const log_was = g_log_now;
    g_log_now = [](const char* f, ...) { va_list a; va_start(a, f), _vsnprintf_s(text, _TRUNCATE, f, a), va_end(a); };
    LogLand(), g_log_now = log_was;
    const bool logged = strstr(text, "landing: on; my ship 3, his 0, 100 m up | near: no, far: ") && strstr(text, "metres: far 260, then 220; near 120, then 130; area of its point 80 |") && strlen(text) < 1000;
    if (!logged) printf("  landing: %s\n", text);
    Check(logged, "landing: the log says what it was told and with which metres");
    PutD(body, 0xE8, 1100), g_land_button.scan = 0, LandStep(true);
    const LandLook wired_look = LandLookNow(g_land, Clock());
    Check(wired_look.on == (g_land.offers && g_land.shown) && g_land_button.scan == wired_look.scan && g_land_button.told > 0, "landing: as it is wired: the button is told each step whether it is there and with which key");
    Put(host.c, 0x30, 0x10), LandStep(true);
    Check(g_land.dead && !g_land.say_near && !g_land.hold, "landing: a fault in the step: off, and the hooks let everything through");

    g_two_pcs = two_was, g_apart = apart_was, g_pair.open = open_was, g_pair.wire.pair.role = role_was, g_pair.seen = seen_was, g_net.play = line_was, g_echo.sam_model = model_was, g_echo.sam_entity = entity_was, g_echo.s.bits0 = bits_was;
    g_ship_one.mine[0] = mine_was, g_ship_one.his[0] = his_was, g_leave.phase = phase_was;
    for (size_t i = 0; i < ARRAYSIZE(stand); ++i) PutBack(img + stand[i].at, code[i], 14);
    for (size_t i = 0; i < ARRAYSIZE(kGlobals); ++i) SetGlobal(kGlobals[i], Rd<void*>(global[i], 0));
    g_land = was, g_land_button = button_was;
}
