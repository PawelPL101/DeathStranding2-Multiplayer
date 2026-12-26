#pragma once

namespace ds2coop {

struct ShipOne {
    uint32_t state;
    BYTE point[16];
    uint16_t region;
    BYTE moving;
    BYTE down;
    BYTE aboard;
    BYTE land;
    uint16_t ask;
    BYTE to[16];
    uint16_t answer;
    BYTE says;
    BYTE go;
};
struct ShipOnes {
    ShipOne mine[1] = {}, his[1] = {};
    volatile LONG refused = 0;
};
inline ShipOnes g_ship_one;

constexpr int kShipOneTable = 22;
constexpr Field kShipOneSent[] = {{offsetof(ShipOne, point), 16, false}, {offsetof(ShipOne, region), 2, false}, {offsetof(ShipOne, moving), 4, false}, {offsetof(ShipOne, ask), 2, false},
                                  {offsetof(ShipOne, to), 16, false},    {offsetof(ShipOne, answer), 2, false}, {offsetof(ShipOne, says), 2, false}};
inline bool GoodShipOne(const ShipOne& s) {
    static const BYTE nowhere[16] = {};
    return memcmp(s.point, nowhere, 16) && s.moving < 2 && s.down < 6 && s.aboard < 8 && s.says < 4 && (!s.ask || memcmp(s.to, nowhere, 16)) && (!s.says || s.answer);
}
inline void SetShipOneTableAt(Tables* all, ShipOne* one, ShipOnes* with) {
    if (!one || all->tables < 17 || all->tables > kShipOneTable) return;
    static BYTE nothing[8];
    for (; all->tables < kShipOneTable; ++all->tables) {
        Table& e = all->table[all->tables];
        e = {}, e.first = nothing, e.stride = 8, e.slots = 1;
        e.live = [](const Table&, const BYTE*, int, uint64_t* key) { return *key = 0, false; };
        e.good = [](const Table&, const BYTE*) { return false; };
        e.begin = e.end = NothingToDo, e.ready = [](const Table&, BYTE*, uint64_t) {};
    }
    Table& t = all->table[kShipOneTable];
    all->tables = kShipOneTable + 1;
    t.first = reinterpret_cast<BYTE*>(one), t.stride = sizeof(ShipOne), t.slots = 1, t.field = kShipOneSent, t.fields = ARRAYSIZE(kShipOneSent), t.with = with;
    t.live = [](const Table&, const BYTE* e, int, uint64_t* key) { return *key = 1, As<ShipOne>(e).state == 2; };
    t.begin = [](const Table&, BYTE* e) { As<ShipOne>(e).state = 1; };
    t.good = [](const Table& tb, const BYTE* e) {
        const bool good = GoodShipOne(As<ShipOne>(e));
        if (!good && tb.with) InterlockedIncrement(&static_cast<ShipOnes*>(tb.with)->refused);
        return good;
    };
    t.ready = [](const Table&, BYTE* e, uint64_t) { As<ShipOne>(e).state = 2; };
    t.end = [](const Table&, BYTE* e) { As<ShipOne>(e) = {}; };
}
inline void SetShipOneTable(Tables* all, const TableSet& in) {
    SetShipOneTableAt(all, in.shells == g_shots.his ? g_ship_one.his : g_net.mine.shells && in.shells == g_net.mine.shells ? g_ship_one.mine : nullptr, &g_ship_one);
}

}
