#pragma once

namespace ds2coop {

constexpr uint32_t kShipManager = 0x623E5C0;
constexpr uint32_t kShipModel = 0x4332150;
constexpr uint32_t kShipPart = 0x43315A0;
constexpr uint32_t kShipColours = 0x17B8FEB7, kShipPattern = 0x74B7603A;
constexpr uint32_t kUiLists = 0x67B0C0;
constexpr uint32_t kShipOption = 0x16CA1B0;
constexpr uint32_t kMenuInput = 0x62473F8;
constexpr char kHostOnlyLook[] = "Only the host can change the DHV Magellan's look.";

struct ShipLook {
    uint32_t state;
    uint16_t number[3];
    uint16_t spare;
};
struct ShipLooks {
    ShipLook mine[1] = {}, his[1] = {};
    uint16_t own[3] = {}, checked[3] = {};
    int fits = -1;
    LONG64 asked = 0, looked = 0, wait = 0, said = 0;
    const BYTE* ship = nullptr;
    bool shows = false;
    bool on = false, option_on = false;
    volatile LONG dead = 0, option_dead = 0, refused = 0, blocks = 0, say = 0, pressed = 0;
    int told = 0, painted = 0, parts = 0, not_taken = 0, unlisted = 0, back = 0, ships = 0, lines = 0;
    Detour option;
};
inline ShipLooks g_ship;

struct ShipIn {
    bool world, tells, plays;
    LONG64 now;
};

inline bool GoodShipLook(const ShipLook& l) { return l.number[0] < 256 && l.number[1] < 256 && l.number[2] < 256; }

constexpr Field kShipSent[] = {{offsetof(ShipLook, number), 6, false}};
inline void SetShipTableAt(Tables* all, ShipLook* look, ShipLooks* with) {
    if (!look || all->tables < 19 || all->tables > 29) return;
    static BYTE nothing[8];
    for (; all->tables < 29; ++all->tables) {
        Table& e = all->table[all->tables];
        e.first = nothing, e.stride = sizeof(nothing), e.slots = 1;
        e.live = [](const Table&, const BYTE*, int, uint64_t* key) { return *key = 0, false; };
        e.begin = e.end = NothingToDo;
        e.good = [](const Table&, const BYTE*) { return false; };
        e.ready = [](const Table&, BYTE*, uint64_t) {};
    }
    Table& t = all->table[29];
    all->tables = 30;
    t.first = reinterpret_cast<BYTE*>(look), t.stride = sizeof(ShipLook), t.slots = 1, t.field = kShipSent, t.fields = 1, t.with = with;
    t.live = [](const Table&, const BYTE* e, int, uint64_t* key) { return *key = 1, As<ShipLook>(e).state == 2; };
    t.begin = [](const Table&, BYTE* e) { As<ShipLook>(e).state = 1; };
    t.good = [](const Table& tb, const BYTE* e) {
        const bool good = GoodShipLook(As<ShipLook>(e));
        if (!good && tb.with) InterlockedIncrement(&static_cast<ShipLooks*>(tb.with)->refused);
        return good;
    };
    t.ready = [](const Table&, BYTE* e, uint64_t) { As<ShipLook>(e).state = 2; };
    t.end = [](const Table&, BYTE* e) { As<ShipLook>(e) = {}; };
}
inline void SetShipTable(Tables* all, const TableSet& in) {
    SetShipTableAt(all, in.shells == g_shots.his ? g_ship.his : g_net.mine.shells && in.shells == g_net.mine.shells ? g_ship.mine : nullptr, &g_ship);
}

inline int ShipLookFits(const uint16_t* number) {
    const BYTE* const ui = Global(kUiHolder);
    if (!ui) return -1;
    const BYTE* lists = Rd<const BYTE*>(ui, 0xD0);
    if (!lists) {
        const BYTE* const all = Call<const BYTE*>(kUiLists);
        lists = all ? Rd<const BYTE*>(all, 0x258) : nullptr;
    }
    const BYTE *const colours = lists ? Rd<const BYTE*>(lists, 0xC0) : nullptr, *const patterns = lists ? Rd<const BYTE*>(lists, 0x90) : nullptr;
    if (!colours || !patterns) return -1;
    bool there[3] = {!number[0], !number[1], !number[2]};
    for (size_t i = 0; i <= 0x24; ++i) {
        const BYTE* const c = colours + 0x58 + i * 0x50;
        const uint16_t of_ship = Rd<uint16_t>(c, 0x48), n = of_ship < 0x8000 ? of_ship : Rd<uint16_t>(c, 0);
        there[0] = there[0] || (n == number[0] && (i < 0x18 || i == 0x1E));
        there[1] = there[1] || (n == number[1] && ((i < 0x18 && i != 3) || i == 0x24) && !c[0x28]);
    }
    for (size_t i = 0; i < 13; ++i) there[2] = there[2] || Rd<uint16_t>(patterns, 0x20 + i * 0x28) == number[2];
    return there[0] && there[1] && there[2];
}

inline void TellShip(BYTE* entity, uint32_t id, uint32_t a, uint32_t b) {
    alignas(16) BYTE message[0x40] = {};
    const BYTE* const kind = g_echo.base + kNotifyVtable;
    memcpy(message, &kind, 8), memcpy(message + 0x10, &id, 4), memcpy(message + 0x18, &a, 4), memcpy(message + 0x20, &b, 4);
    Call<void>(kSendLater, entity, static_cast<BYTE*>(message), 0);
}
inline int ShipDiffers(BYTE* entity, const uint16_t* want) {
    int wrong = 0;
    const BYTE* const model = static_cast<const BYTE*>(FindComponent(entity, kShipModel));
    if (model && model[0x58] && !model[0x60])
        wrong |= (Rd<uint16_t>(model, 0x82) != want[0] || Rd<uint16_t>(model, 0x84) != want[1] ? 1 : 0) | (Rd<uint16_t>(model, 0x86) != want[2] ? 2 : 0);
    const BYTE* const part = static_cast<const BYTE*>(FindComponent(entity, kShipPart));
    const BYTE* const of = part && part[0x50] ? Rd<const BYTE*>(part, 0x30) : nullptr;
    if (of) wrong |= (of[0x20] && Rd<uint16_t>(part, 0x52) != want[0] ? 1 : 0) | (of[0x23] && Rd<uint16_t>(part, 0x54) != want[2] ? 2 : 0);
    return wrong;
}
inline bool PaintShip(ShipLooks& s, BYTE* entity, const uint16_t* want, bool children, int depth, int* room) {
    if (--*room < 0) return true;
    bool right = true;
    if (const int wrong = ShipDiffers(entity, want)) {
        if (wrong & 2) TellShip(entity, kShipPattern, want[2], 0);
        if (wrong & 1) TellShip(entity, kShipColours, want[0], want[1]);
        ++(depth ? s.parts : s.painted);
        right = !ShipDiffers(entity, want);
        s.not_taken += !right;
    }
    if (children && depth < 4)
        for (BYTE* c = Rd<BYTE*>(entity, 0x88); c && *room > 0; c = Rd<BYTE*>(c, 0x90)) right = PaintShip(s, c, want, true, depth + 1, room) && right;
    return right;
}

inline void ShipLookStep(ShipLooks& s, const ShipIn& in) {
    const BYTE* const m = Global(kShipManager);
    if (!in.world || !m) return;
    memcpy(s.own, m + 0xD2, 6);
    if (in.tells && (s.mine[0].state != 2 || memcmp(s.mine[0].number, s.own, 6))) memcpy(s.mine[0].number, s.own, 6), s.mine[0].state = 2, ++s.told;

    bool his = in.plays && s.his[0].state == 2;
    if (his) {
        const bool other = memcmp(s.checked, s.his[0].number, 6) != 0;
        if (other || (s.fits < 0 && in.now - s.asked >= g_echo.freq)) {
            memcpy(s.checked, s.his[0].number, 6), s.asked = in.now, s.fits = ShipLookFits(s.checked);
            s.unlisted += s.fits == 0, s.looked = s.wait = 0;
        }
        his = s.fits == 1;
    }
    if (his && !s.shows) s.shows = true, s.looked = s.wait = 0;
    if (!s.shows) return;
    BYTE* const ship = Rd<BYTE*>(m, 0x18);
    if (ship != s.ship) s.ship = ship, s.ships += ship != nullptr, s.looked = s.wait = 0;
    if (!ship) {
        if (!his) s.shows = false, ++s.back;
        return;
    }
    if (s.wait && in.now - s.wait < g_echo.freq / 2) return;
    s.wait = 0;
    const bool children = !his || !s.looked || in.now - s.looked >= g_echo.freq / 4;
    if (children) s.looked = in.now;
    int room = 512;
    const bool right = PaintShip(s, ship, his ? s.checked : s.own, children, 0, &room);
    if (!right) s.wait = in.now;
    const BYTE* const model = static_cast<const BYTE*>(FindComponent(ship, kShipModel));
    if (!his && right && !(model && model[0x60])) s.shows = false, ++s.back;
}
inline void ShipLookStep(bool world) {
    ShipLooks& s = g_ship;
    if (!s.on) return;
    const SkyIn line = SkyInNow(world && g_echo.sam_model);
    InterlockedExchange(&s.blocks, line.guest && line.open && !s.dead);
    ShipIn in = {};
    in.world = line.world, in.tells = line.tells, in.plays = line.guest && line.open, in.now = Clock();
    Guarded(&s.dead, "the look of the ship", [&] { ShipLookStep(s, in); });
    if (!s.say || !in.world || !g_names.on || (g_echo.s.bits0 & kLeaveBits)) return;
    s.say = 0;
    if (s.said && in.now - s.said < g_echo.freq * 5) return;
    Guarded(&s.option_dead, "the line about the ship's look", [&] { if (ShowInFeed(kHostOnlyLook)) s.said = in.now, ++s.lines; });
}

inline bool RefuseShipOption(BYTE* menu) {
    const BYTE* const map = Rd<const BYTE*>(menu, 0xB8);
    if (Rd<int>(map, 0x2C) || map[0x20] != 2) return false;
    const BYTE* const m = Global(kShipManager);
    const BYTE* const settings = m ? Rd<const BYTE*>(Rd<const BYTE*>(m, 0x10), 0x20) : nullptr;
    BYTE* const fact = settings ? Rd<BYTE*>(settings, 0x28) : nullptr;
    if (!fact || !Call<BYTE>(kGetFact, Global(kFacts), g_echo.base + kEverybody, fact)) return false;
    BYTE* const input = Rd<BYTE*>(Global(kMenuInput), 0xD0);
    input[0x48] = 1, memset(input + 0x40, 0, 8);
    return true;
}
inline void ShipOptionHook(BYTE* menu) {
    ShipLooks& s = g_ship;
    bool refused = false;
    if (s.blocks && !s.option_dead && !g_echo.off) Guarded(&s.option_dead, "the option of the ship's look", [&] { refused = RefuseShipOption(menu); });
    if (refused) return InterlockedIncrement(&s.pressed), void(InterlockedExchange(&s.say, 1));
    reinterpret_cast<void (*)(BYTE*)>(s.option.call_original)(menu);
}

inline void PrepareShipLook(NearPage& page) {
    struct Known { uint32_t at; BYTE n, bytes[16]; };
    static const Known known[] = {
        {0xBBC83B, 4, {0x48, 0x89, 0x73, 0x18}},
        {0xBC22F2, 15, {0x44, 0x0F, 0xB7, 0x82, 0xD4, 0x00, 0x00, 0x00, 0x0F, 0xB7, 0x92, 0xD2, 0x00, 0x00, 0x00}},
        {0xBC230D, 7, {0x0F, 0xB7, 0x90, 0xD6, 0x00, 0x00, 0x00}},
        {0x130C60, 16, {0x48, 0x89, 0x5C, 0x24, 0x10, 0x48, 0x89, 0x6C, 0x24, 0x18, 0x57, 0x48, 0x83, 0xEC, 0x30, 0x48}},
        {0x130C75, 3, {0x45, 0x85, 0xC0}},
        {0x16A0902, 7, {0x89, 0x55, 0x97, 0x44, 0x89, 0x4D, 0x9F}},
        {0x16A0A49, 10, {0x89, 0x45, 0x9F, 0x41, 0x0F, 0xB7, 0xC1, 0x89, 0x45, 0xA7}},
        {0xBC1CA8, 5, {0x3D, 0xB7, 0xFE, 0xB8, 0x17}},
        {0xBC1EC8, 5, {0x3D, 0x3A, 0x60, 0xB7, 0x74}},
        {0xBC1E82, 4, {0x80, 0x79, 0x60, 0x00}},
        {0xBC1E88, 9, {0x44, 0x0F, 0xB7, 0x42, 0x20, 0x0F, 0xB7, 0x52, 0x18}},
        {0xBC244C, 4, {0xC6, 0x47, 0x58, 0x01}},
        {0xBC40A6, 7, {0x66, 0x89, 0x91, 0x82, 0x00, 0x00, 0x00}},
        {0xBC40B4, 8, {0x66, 0x44, 0x89, 0xB9, 0x84, 0x00, 0x00, 0x00}},
        {0xBC4377, 7, {0x66, 0x89, 0x91, 0x86, 0x00, 0x00, 0x00}},
        {0xBB9C5D, 11, {0x41, 0x8B, 0x06, 0xFF, 0xC0, 0x44, 0x3B, 0xF8, 0x0F, 0x8D, 0x96}},
        {0xBC158C, 7, {0x48, 0x8B, 0x9B, 0x88, 0x00, 0x00, 0x00}},
        {0xBC15AC, 7, {0x48, 0x8B, 0x9B, 0x90, 0x00, 0x00, 0x00}},
        {0xBCCCFA, 5, {0x3D, 0xB7, 0xFE, 0xB8, 0x17}},
        {0xBCCD08, 5, {0x3D, 0x3A, 0x60, 0xB7, 0x74}},
        {0xBCCD3A, 4, {0x80, 0x78, 0x20, 0x00}},
        {0xBCCD13, 4, {0x80, 0x78, 0x23, 0x00}},
        {0xBCCDC8, 4, {0xC6, 0x43, 0x50, 0x01}},
        {0xBC5C01, 4, {0x66, 0x89, 0x51, 0x52}},
        {0xBC5CE1, 4, {0x66, 0x89, 0x51, 0x54}},
        {0x67B0DE, 4, {0x48, 0x8B, 0x58, 0x78}},
        {0x17BF67D, 7, {0x4C, 0x8B, 0x90, 0x58, 0x02, 0x00, 0x00}},
        {0x17BF692, 7, {0x48, 0x8B, 0x83, 0xD0, 0x00, 0x00, 0x00}},
        {0x17BF6A7, 11, {0x48, 0xC1, 0xE2, 0x04, 0x48, 0x8B, 0x98, 0xC0, 0x00, 0x00, 0x00}},
        {0x17BF707, 7, {0x80, 0xBB, 0x80, 0x00, 0x00, 0x00, 0x00}},
        {0x17BF71F, 16, {0x0F, 0xB7, 0xB4, 0x73, 0x90, 0x00, 0x00, 0x00, 0x66, 0x85, 0xF6, 0x79, 0x04, 0x0F, 0xB7, 0x73}},
        {0x17BFEC0, 3, {0x80, 0xFB, 0x03}},
        {0x17BFECE, 3, {0x41, 0xB0, 0x24}},
        {0x17BFEFD, 5, {0xFE, 0xC3, 0x80, 0xFB, 0x18}},
        {0x17BFF10, 3, {0x41, 0xB0, 0x1E}},
        {0x16D13E6, 7, {0x48, 0x8B, 0x90, 0x90, 0x00, 0x00, 0x00}},
        {0x16D1523, 4, {0x0F, 0xB7, 0x43, 0x20}},
    };
    static const Known option[] = {
        {0x16CA1B0, 16, {0x40, 0x53, 0x48, 0x83, 0xEC, 0x30, 0x48, 0x8B, 0x81, 0xB8, 0x00, 0x00, 0x00, 0x48, 0x8B, 0xD9}},
        {0x16CA1C0, 4, {0x83, 0x78, 0x2C, 0x00}},
        {0x16CA1CA, 7, {0x0F, 0xB6, 0x48, 0x20, 0x83, 0xE9, 0x02}},
        {0x16CA23F, 12, {0x48, 0x8B, 0x48, 0x10, 0x48, 0x8B, 0x41, 0x20, 0x4C, 0x8B, 0x40, 0x28}},
        {0x16CA350, 14, {0x48, 0x8B, 0x05, 0xA1, 0xD0, 0xB7, 0x04, 0x48, 0x8B, 0x88, 0xD0, 0x00, 0x00, 0x00}},
        {0x16CA35E, 12, {0xC6, 0x41, 0x48, 0x01, 0x48, 0xC7, 0x41, 0x40, 0x00, 0x00, 0x00, 0x00}},
    };
    const auto same = [](const Known& k) { return !memcmp(g_echo.base + k.at, k.bytes, k.n); };
    bool look = true, button = true;
    for (const Known& k : known) look = look && same(k);
    for (const Known& k : option) button = button && same(k);
    g_ship.on = look;
    g_ship.option_on = look && button && g_ship.option.Prepare(page, g_echo.base + kShipOption, reinterpret_cast<const void*>(&ShipOptionHook), 13);
}
inline void OpenShipLook() {
    if (g_ship.option_on) g_ship.option_on = g_ship.option.Enable();
}
inline void LogShipLook() {
    const ShipLooks& s = g_ship;
    if (!g_log_now || !(g_two_pcs || g_apart)) return;
    const uint16_t *const o = s.own, *const h = s.his[0].number;
    char his[64] = "none";
    if (s.his[0].state == 2) _snprintf_s(his, _TRUNCATE, "%u/%u/%u (%s)", h[0], h[1], h[2], s.fits == 1 ? "in this game's lists" : s.fits == 0 ? "NOT IN THIS GAME'S LISTS" : "not checked");
    g_log_now("the ship's look: %s; mine %u/%u/%u, told %d times | the other one's %s, on my ship %s; ships seen %d, painted %d, their parts %d, not taken %d, back to mine %d | not listed %d, refused %ld | my option %s, refused %ld, line shown %d",
              !s.on ? "OFF (the game's code differs)" : s.dead ? "OFF AFTER A FAULT" : "on", o[0], o[1], o[2], s.told, his, s.shows ? "yes" : "no", s.ships, s.painted, s.parts, s.not_taken, s.back, s.unlisted, s.refused,
              !s.option_on ? "OFF (the game's code differs)" : s.option_dead ? "OFF AFTER A FAULT" : s.blocks ? "closed" : "open", s.pressed, s.lines);
}

}
