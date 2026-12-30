#pragma once

namespace ds2coop {

constexpr uint32_t kMadeUpName = 0xC522E0;
constexpr uint32_t kOwnerOff = 0x122F820;
constexpr uint32_t kIsAnothers = 0x16488D0;
constexpr uint32_t kAsksWhose = 0xC06B90;
constexpr uint32_t kOwnerPanel = 0x16C5B30;
constexpr uint32_t kMarkedThing = 0x11D6C10;
constexpr uint32_t kIsAsked[] = {0x1657118, 0x16578B0}, kWhoseAsked[] = {0x1657131, 0x16578C7}, kPanelAsked = 0x16C15A2;
constexpr uint32_t kShowsName[] = {0x165715D, 0x16578F3, 0x1657843, 0x16C5B8E};

struct CargoOwner {
    Detour name, off;
    Detour whose, panel;
    Patch8 ask[2];
    bool home = false;
    volatile int his = 0;
    LONG64 again = 0;
    volatile LONG dead = 0, on_mine = 0;
    bool on = false, no_room = false;
    volatile LONG shown = 0, kept = 0;
    LONG named = 0, no_account = 0;
};
inline CargoOwner g_cargo_owner;

inline bool MadeUpNameHook(BYTE* text) {
    const uint32_t back = static_cast<uint32_t>(CameFrom(g_cargo_owner.name, _ReturnAddress()) - g_echo.base);
    CargoOwner& c = g_cargo_owner;
    const bool made_up = reinterpret_cast<bool (*)(BYTE*)>(c.name.call_original)(text);
    if (!made_up || GradeShows(back, Rd<int>(text - 8, 0))) return false;
    for (uint32_t place : kShowsName)
        if (back == place && Ours(g_owners, Rd<int>(text - 8, 0))) return InterlockedIncrement(&c.shown), false;
    return true;
}
inline void OwnerOffHook(BYTE* piece) {
    CargoOwner& c = g_cargo_owner;
    if (GateHolds(Rd<uint64_t>(piece, 0x18))) return void(InterlockedIncrement(&c.kept));
    reinterpret_cast<void (*)(BYTE*)>(c.off.call_original)(piece);
}
inline void OwnerIntoAsk(BYTE* want, const char* name) {
    CargoOwner& c = g_cargo_owner;
    const int handle = c.on && name && *name ? AccountFor(g_owners, name) : 0;
    if (!handle) return void(++c.no_account);
    memcpy(want + 0xE0, &handle, 4), want[0xAA] = 1, ++c.named;
}
inline bool HisFirst(uint64_t id) {
    const LedgerEntry* const e = id && id != ~0ull ? EntryOf(g_ledger, id) : nullptr;
    return e && !e->stand_in && !e->order && e->owner > kCargoMine;
}
inline uint8_t IsAnothersHook(void* a, const BYTE* look) {
    CargoOwner& c = g_cargo_owner;
    uint8_t yes = Call<uint8_t>(kIsAnothers, a, look);
    if (!yes && c.his)
        Guarded(&c.dead, "his name on my cargo", [&] {
            if (look && (look[0x30] & 1) && look[0x28] == 4 && !(look[0x4F] & 1) && HisFirst(Rd<uint64_t>(look, 0x20))) yes = 1;
        });
    return yes;
}
inline void AsksWhoseHook(BYTE* look, int* account) {
    CargoOwner& c = g_cargo_owner;
    const uint32_t back = static_cast<uint32_t>(CameFrom(g_cargo_owner.whose, _ReturnAddress()) - g_echo.base);
    reinterpret_cast<void (*)(BYTE*, int*)>(c.whose.call_original)(look, account);
    const int his = c.his;
    if (!his || (back != kWhoseAsked[0] && back != kWhoseAsked[1])) return;
    Guarded(&c.dead, "his name on my cargo", [&] {
        if (static_cast<uint32_t>(*account) < 2 && HisFirst(Rd<uint64_t>(look, 0x20))) Call<void>(kAccountGive, account, &his), InterlockedIncrement(&c.on_mine);
    });
}
inline uint8_t OwnerPanelHook(void* panel, void* part, const int* account, const BYTE* look) {
    CargoOwner& c = g_cargo_owner;
    const uint32_t back = static_cast<uint32_t>(CameFrom(g_cargo_owner.panel, _ReturnAddress()) - g_echo.base);
    const int his = c.his;
    if (his && back == kPanelAsked && !*account)
        Guarded(&c.dead, "his name on my cargo", [&] {
            BYTE* const m = Global(kCargoManager);
            uint64_t id = Rd<uint64_t>(look, 0x40);
            if (!m || id == ~0ull || id >> 56 != 3) return;
            const BYTE* const thing = Call<const BYTE*>(kMarkedThing, m, &id);
            if (thing && HisFirst(Rd<uint64_t>(thing, 0xB8))) account = &his, InterlockedIncrement(&c.on_mine);
        });
    return reinterpret_cast<uint8_t (*)(void*, void*, const int*)>(c.panel.call_original)(panel, part, account);
}
inline void CargoOwnerStep(bool together, const char* name) {
    CargoOwner& c = g_cargo_owner;
    const bool want = c.home && !c.dead && together && name && *name && g_ledger.his_first > 0;
    if (want == (c.his != 0)) return;
    if (!want) {
        int handle = InterlockedExchange(reinterpret_cast<volatile LONG*>(&c.his), 0);
        return Call<void>(kAccountDrop, &handle);
    }
    if (Clock() < c.again) return;
    c.again = Clock() + g_echo.freq;
    const int handle = AccountFor(g_owners, name);
    handle ? InterlockedExchange(reinterpret_cast<volatile LONG*>(&c.his), handle) : ++c.no_account;
}
inline void PrepareHisOnMine(NearPage& page) {
    static const struct { uint32_t at; BYTE n, bytes[16]; } known[] = {
        {kIsAnothers, 16, {0x48, 0x85, 0xD2, 0x74, 0x4B, 0xF6, 0x42, 0x30, 0x01, 0x74, 0x45, 0x80, 0x7A, 0x28, 0x04, 0x75}},
        {0x16488E1, 13, {0x0F, 0xB7, 0x4A, 0x4E, 0x0F, 0xB7, 0xC1, 0x66, 0xC1, 0xE8, 0x08, 0xA8, 0x01}},
        {0x1657116, 3, {0x48, 0x8B, 0xD7}}, {0x16578A9, 3, {0x48, 0x8B, 0xD7}},
        {kAsksWhose, 16, {0x48, 0x89, 0x5C, 0x24, 0x18, 0x57, 0x48, 0x83, 0xEC, 0x20, 0x8B, 0x41, 0x2C, 0x48, 0x8D, 0x79}},
        {0xC06BBA, 4, {0x48, 0x8B, 0x41, 0x20}},
        {0x165712C, 5, {0xE8, 0x5F, 0xFA, 0x5A, 0xFF}}, {0x16578C2, 5, {0xE8, 0xC9, 0xF2, 0x5A, 0xFF}},
        {0x1657131, 7, {0x83, 0xBD, 0x74, 0x01, 0x00, 0x00, 0x02}}, {0x16578C7, 7, {0x83, 0xBD, 0x74, 0x01, 0x00, 0x00, 0x02}},
        {kOwnerPanel, 16, {0x48, 0x89, 0x5C, 0x24, 0x10, 0x55, 0x56, 0x57, 0x41, 0x54, 0x41, 0x55, 0x41, 0x56, 0x41, 0x57}},
        {0x16C5B47, 6, {0x41, 0x8B, 0x00, 0x49, 0x8B, 0xF8}},
        {0x16C11A4, 3, {0x4D, 0x8B, 0xF0}},
        {0x16C14CB, 10, {0x41, 0x8B, 0x4E, 0x2C, 0xC1, 0xE9, 0x04, 0x48, 0x89, 0x45}},
        {0x16C14E2, 4, {0x49, 0x8B, 0x4E, 0x40}}, {0x16C159D, 5, {0xE8, 0x8E, 0x45, 0x00, 0x00}},
        {0x11D6E10, 8, {0x48, 0xC1, 0xF8, 0x38, 0x48, 0x83, 0xF8, 0x03}}, {0x11D6E24, 5, {0xE8, 0xE7, 0xFD, 0xFF, 0xFF}}, {0x11D6E2E, 7, {0x48, 0x8B, 0x80, 0xB8, 0x00, 0x00, 0x00}},
    };
    static const BYTE now[2][8] = {{0xD7, 0xE8, 0xB2, 0x17, 0xFF, 0xFF, 0x84, 0xC0}, {0x1C, 0x10, 0xFF, 0xFF, 0x84, 0xC0, 0x74, 0x7F}};
    CargoOwner& c = g_cargo_owner;
    c.home = false;
    bool same = c.on;
    for (const auto& k : known) same = same && !memcmp(g_echo.base + k.at, k.bytes, k.n);
    BYTE *const to_is = same ? page.Take() : nullptr, *const to_panel = to_is ? page.Take() : nullptr;
    if (!to_panel) return;
    PutAbsJump(to_is, reinterpret_cast<const void*>(&IsAnothersHook));
    static const BYTE keep[3] = {0x4D, 0x8B, 0xCE};
    memcpy(to_panel, keep, 3), PutAbsJump(to_panel + 3, reinterpret_cast<const void*>(&OwnerPanelHook));
    bool good = true;
    for (int i = 0; i < 2; ++i) {
        const int at = i ? 0 : 2;
        BYTE then[8];
        memcpy(then, now[i], 8);
        const int32_t way = static_cast<int32_t>(to_is - (g_echo.base + kIsAsked[i] + at + 4));
        memcpy(then + at, &way, 4), good = c.ask[i].Prepare(g_echo.base + kIsAsked[i], now[i], then) && good;
    }
    c.home = good && c.whose.Prepare(page, g_echo.base + kAsksWhose, reinterpret_cast<const void*>(&AsksWhoseHook), 5) && c.panel.Prepare(page, g_echo.base + kOwnerPanel, to_panel, 5);
}
inline void PrepareCargoOwner(NearPage& page) {
    static const struct { uint32_t at; BYTE n, bytes[16]; } known[] = {
        {kMadeUpName, 16, {0x40, 0x53, 0x48, 0x83, 0xEC, 0x20, 0x48, 0x8B, 0xD9, 0x48, 0x8B, 0x09, 0x83, 0x79, 0xF8, 0x02}},
        {kOwnerOff, 16, {0x40, 0x57, 0x48, 0x83, 0xEC, 0x20, 0xF6, 0x81, 0xEC, 0x00, 0x00, 0x00, 0x01, 0x48, 0x8B, 0xF9}},
        {0xC516A1, 4, {0x48, 0x8D, 0x71, 0x08}},
        {0x1657158, 7, {0xE8, 0x83, 0xB1, 0x5F, 0xFF, 0x84, 0xC0}},
        {0x16578EE, 7, {0xE8, 0xED, 0xA9, 0x5F, 0xFF, 0x84, 0xC0}},
        {0x165783E, 7, {0xE8, 0x9D, 0xAA, 0x5F, 0xFF, 0x84, 0xC0}},
        {0x16C5B89, 7, {0xE8, 0x52, 0xC7, 0x58, 0xFF, 0x84, 0xC0}},
        {0x11C8C37, 10, {0x8B, 0x8F, 0xE0, 0x00, 0x00, 0x00, 0x85, 0xC9, 0x74, 0x33}},
        {0x11C88BC, 7, {0x80, 0xBF, 0xAA, 0x00, 0x00, 0x00, 0x00}},
        {0x11D0E7C, 16, {0xF6, 0x87, 0xEC, 0x00, 0x00, 0x00, 0x01, 0x74, 0x0F, 0x83, 0xBF, 0x20, 0x01, 0x00, 0x00, 0x02}},
    };
    CargoOwner& c = g_cargo_owner;
    bool same = g_owners.on;
    for (const auto& k : known) same = same && !memcmp(g_echo.base + k.at, k.bytes, k.n);
    c.on = same && c.name.Prepare(page, g_echo.base + kMadeUpName, reinterpret_cast<const void*>(&MadeUpNameHook), 9) &&
           c.off.Prepare(page, g_echo.base + kOwnerOff, reinterpret_cast<const void*>(&OwnerOffHook), 13);
    PrepareHisOnMine(page);
}
inline void OpenCargoOwner() {
    CargoOwner& c = g_cargo_owner;
    if (!c.on) return;
    if (!c.name.Enable() || !c.off.Enable()) return c.off.Disable(), c.name.Disable(), c.on = c.home = false, void(c.no_room = true);
    if (!c.home || (c.whose.Enable() && c.panel.Enable() && c.ask[0].Enable() && c.ask[1].Enable())) return;
    c.ask[1].Disable(), c.ask[0].Disable(), c.panel.Disable(), c.whose.Disable(), c.home = false;
}

}
