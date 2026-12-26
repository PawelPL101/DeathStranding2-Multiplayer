#pragma once

static BYTE g_fg_sam[0x200], g_fg_part[0x200], g_fg_player[0x800];
static double g_fg_mule[3];
static float g_fg_mule_apart = 1e30f, g_fg_turn[4];
static bool g_fg_vehicle = false, g_fg_bent = false;
static int g_fg_set = 0;
static void FgEven(void* ret) { g_fg_bent |= (reinterpret_cast<uintptr_t>(ret) & 15) != 8; }
static void* FgNull(void*) { return nullptr; }
static void* FgPlayer(int) { return g_fg_player; }
static void* FgEntity(BYTE* p) { return p ? Rd<void*>(p, 0x48) : nullptr; }
static int FgId(void*) { return 5; }
static double* FgPlace(double* out, const BYTE* e) { return FgEven(_AddressOfReturnAddress()), memcpy(out, e + 0xE8, 24), out; }
static float FgMule(int id, double* out) { return FgEven(_AddressOfReturnAddress()), g_fg_bent |= id != 5, memcpy(out, g_fg_mule, 24), g_fg_mule_apart; }
static float* FgTurn(float* out, void*) {
    memset(out, 0, 64);
    return out[0] = out[5] = out[10] = out[15] = 1, out;
}
static float FgRoot(float x) { return sqrtf(x); }
static void* FgManager(void*, uint64_t* id) { return *id = 9, g_fg_part; }
static int FgVariable(void*, const char* name) { return strcmp(name, "TargetDirection") ? -1 : 3; }
static void FgSet(void*, int id, const float* v) { g_fg_set += id == 3, memcpy(g_fg_turn, v, 16); }
static void* FgObject(void*) { return FgEven(_AddressOfReturnAddress()), g_fg_part; }
static bool FgFact(void*, const void* fact) { return fact == reinterpret_cast<void*>(uintptr_t{0x138}); }
static uint32_t FgState() { return 0; }
static void FgAsk(void*, void*, void*, void*, void*, void*, void*, void*, void*, void*, void*, void*, void*, void*, void*, void*, void*, void*, void*, void*, void*, void*, void*, void*, void*,
                  BYTE* in_vehicle, void*) { *in_vehicle = g_fg_vehicle; }
static const double* FgSamPlace() { return reinterpret_cast<const double*>(g_fg_player + 0x650); }
static const double* FgNobody() { return reinterpret_cast<const double*>(uintptr_t{0x3C0}); }

static void FiguresRehearsal(BYTE* img, const wchar_t* exe) {
    wchar_t path[MAX_PATH];
    wcscpy_s(path, exe);
    wchar_t* cut = path;
    for (wchar_t* p = path; *p; ++p)
        if (*p == L'\\' || *p == L'/') cut = p + 1;
    wcscpy_s(cut, path + MAX_PATH - cut, L"LocalCacheWinGame\\fullgame.dll");
    BYTE* d = reinterpret_cast<BYTE*>(LoadLibraryExW(path, nullptr, DONT_RESOLVE_DLL_REFERENCES));
    Check(d != nullptr, "figures: the game's graphs are there");
    if (!d) return;
    const uint32_t stands[] = {kEntityPlace, kMulePlace, kObjectId, kSamPlace};
    BYTE keep[4][14];
    for (int i = 0; i < 4; ++i) memcpy(keep[i], img + stands[i], 14);
    StandIn(kEntityPlace, reinterpret_cast<const void*>(&FgPlace)), StandIn(kMulePlace, reinterpret_cast<const void*>(&FgMule));
    StandIn(kObjectId, reinterpret_cast<const void*>(&FgObject)), StandIn(kSamPlace, reinterpret_cast<const void*>(&FgSamPlace));
    Figures& f = g_figures;
    TryFigures();
    Check(!f.ready && !f.closed, "figures: waits while the graphs do not have their functions yet");
    auto slot = [&](uint32_t at, const void* fn) { memcpy(d + at, &fn, 8); };
    const struct { uint32_t at; const void* fn; } slots[] = {
        {0x84D41D8, reinterpret_cast<const void*>(&FgNull)}, {0x84D51E8, reinterpret_cast<const void*>(&FgPlayer)}, {0x84D5250, reinterpret_cast<const void*>(&FgEntity)},
        {0x84D2730, reinterpret_cast<const void*>(&FgId)}, {kPlaceSlot, img + kEntityPlace}, {kMuleSlot, img + kMulePlace}, {0x84D4218, reinterpret_cast<const void*>(&FgTurn)},
        {0x84D4D08, reinterpret_cast<const void*>(&FgRoot)}, {0x84D2230, reinterpret_cast<const void*>(&FgManager)}, {0x84D21C0, reinterpret_cast<const void*>(&FgVariable)},
        {0x84D21B8, reinterpret_cast<const void*>(&FgSet)}, {kIdSlot, img + kObjectId}, {0x84D4380, reinterpret_cast<const void*>(&FgFact)},
        {0x84D2B68, reinterpret_cast<const void*>(&FgState)}, {0x84D2B60, reinterpret_cast<const void*>(&FgState)}, {0x84D3668, reinterpret_cast<const void*>(&FgAsk)}};
    for (auto& s : slots) slot(s.at, s.fn);
    static uint8_t switch_is = 0;
    const void* const switches = reinterpret_cast<const void*>(+[](const char*) -> uint8_t { return switch_is; });
    slot(kSwitchSlot, switches);

    static BYTE before[0x100];
    auto flip = [&](uint32_t at) {
        DWORD old;
        VirtualProtect(d + at, 1, PAGE_EXECUTE_READWRITE, &old), d[at] ^= 1, VirtualProtect(d + at, 1, old, &old);
    };
    bool refused = true;
    const auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS64*>(d + reinterpret_cast<const IMAGE_DOS_HEADER*>(d)->e_lfanew);
    for (uint32_t at : {static_cast<uint32_t>(reinterpret_cast<const BYTE*>(&nt->FileHeader.TimeDateStamp) - d), 0x64D448u, 0x64D487u, 0x64D4BFu, 0x1A7AE6Cu, 0x1A7AEADu, 0x1A7B0A0u, 0x1A7B10Bu,
                        0x1A7B3D9u, 0x1A7B433u, 0x1A7B464u, 0x1A7B03Au, 0x1A7B40Fu, 0x1A7A7EAu, 0x1A7A86Du, kMuleSlot, kPlaceSlot, kIdSlot}) {
        flip(at);
        refused = refused && !PrepareFigures(d) && !f.mule.written;
        for (auto& c : f.call) refused = refused && !c.patch.written;
        flip(at);
    }
    Check(refused, "figures: one byte, function or version that differs, and nothing is changed");
    const uint32_t spots[] = {0x64D480, 0x1A7AEA8, 0x1A7B108, 0x1A7B430, kMuleSlot};
    for (int i = 0; i < 5; ++i) memcpy(before + i * 8, d + spots[i], 8);
    TryFigures();
    bool spots_ok = f.ready && !strcmp(f.why, "on");
    const int off[] = {4, 2, 0, 0};
    for (int i = 0; i < 4; ++i) {
        BYTE now[8];
        memcpy(now, d + spots[i], 8), memcpy(now + off[i], before + i * 8 + off[i], 4);
        spots_ok = spots_ok && !memcmp(now, before + i * 8, 8) && memcmp(d + spots[i], before + i * 8, 8);
    }
    Check(spots_ok, "figures: only the four distances of the calls change");

    {
        Guitar& g = g_guitar;
        const auto ask = [&](int i, uint8_t sams) { return GuitarAnswer(d + kGuitarAsks[i].back, sams); };
        const bool taken = g.on && Rd<const void*>(d, kSwitchSlot) == reinterpret_cast<const void*>(&SwitchHook) && g.original == switches;
        g.his = 5, g.his_at = Clock(), g.mine = 0;
        const bool his = ask(0, 0) == 1 && ask(1, 0) == 0 && ask(2, 0) == 1 && g.for_him == 2 && g.mine == 0;
        const bool both = ask(1, 1) == 1 && g.mine == 2 && ask(0, 1) == 1 && g.mine == 3 && ask(1, 0) == 0 && g.mine == 1 && g.for_him == 2;
        if (!taken || !his || !both) printf("  guitar switches: %d %d %d\n", taken, his, both);
        Check(taken && his && both, "guitar: each of its switches is on while Sam has it on or he had it on at the moment that is shown; what is recorded of Sam is Sam's alone");
        switch_is = 0;
        const bool others = reinterpret_cast<uint8_t (*)(const char*)>(Rd<void*>(d, kSwitchSlot))("DSSdPlayerWeaponGuitarFire") == 0;
        switch_is = 1;
        Check(others && reinterpret_cast<uint8_t (*)(const char*)>(Rd<void*>(d, kSwitchSlot))("DSSdPlayerIsInside") == 1, "guitar: whoever else asks for a switch gets the game's answer");
        g.his_at = Clock() - g_echo.freq;
        Check(ask(0, 0) == 0, "guitar: when nobody shows him any more, his switches are off");
        g.his = 0, g.mine = 0;
        CloseGuitar();
        bool same = Rd<const void*>(d, kSwitchSlot) == switches;
        for (const GuitarAsk& a : kGuitarAsks)
            for (uint32_t at : {a.name + 5, a.back - 13, a.back - 9, a.back - 6, a.back - 3}) flip(at), same = same && !OpenGuitar(d) && Rd<const void*>(d, kSwitchSlot) == switches, flip(at);
        Check(same, "guitar: closed, or one byte that differs, and the game's own question stands");
        Check(OpenGuitar(d) && g.on, "guitar: on again");
    }
    Put(g_fg_player, 0x48, reinterpret_cast<uint64_t>(g_fg_sam));
    alignas(16) BYTE place[0x40] = {};
    const float one = 1;
    memcpy(place + 0x18, &one, 4), memcpy(place + 0x28, &one, 4), memcpy(place + 0x38, &one, 4);
    static BYTE body[0x200], data[0x200];
    auto at = [](BYTE* e, double x, double y) { PutD(e, 0xE8, x), PutD(e, 0xF0, y), PutD(e, 0xF8, 50); };
    auto him = [&](double x, double y) { PutD(place, 0, x), PutD(place, 8, y), PutD(place, 16, 50), HeIsAt(place, body); };
    auto gone = [&] { HeIsAt(nullptr, body); };
    at(g_fg_part, 1000, 2000);
    BYTE* ctx[2] = {g_fg_part, nullptr};
    auto turns = [&](double x, double y) {
        bool ok = true;
        for (int which = 0; which < 2; ++which) {
            uint32_t state[8] = {0xFFFFFFFF};
            BYTE done = 0;
            g_fg_set = 0, memset(g_fg_turn, 0, 16);
            if (which) reinterpret_cast<bool (*)(void*, void*, void*, void*)>(d + 0x64D378)(ctx, nullptr, state, nullptr);
            else reinterpret_cast<void (*)(void*, BYTE*, uint32_t*, uint32_t*)>(d + 0x1A7ADA2)(ctx, &done, state, state + 2);
            ok = ok && g_fg_set == 1 && fabs(g_fg_turn[0] - x) < 1e-4 && fabs(g_fg_turn[1] - y) < 1e-4 && fabs(g_fg_turn[2]) < 1e-4;
        }
        return ok;
    };
    for (uint32_t i = 0; i < 0x1A0; i += 8) Put(data, i, i);
    const float appear = 12, hide = 13;
    const uint32_t factor = 1;
    memcpy(data + 0xE8, &appear, 4), memcpy(data + 0x14C, &hide, 4), memcpy(data + 0x128, &factor, 4);
    data[0x100] = data[0x118] = 0, data[0x119] = 1;
    auto up = [&](bool is_up = false) {
        BYTE yes = 9;
        reinterpret_cast<void (*)(void*, float, bool, BYTE*, BYTE*)>(d + 0x1A7B002)(ctx, is_up ? hide : appear, is_up, &yes, data);
        return yes;
    };
    gone(), at(g_fg_sam, 1005, 2000);
    const bool alone = turns(1, 0) && up() == 1;
    at(g_fg_sam, 1020, 2000);
    Check(alone && turns(1, 0) && up() == 0, "figures: without him they turn to Sam and come up for him, as in the game");
    him(1000, 2005);
    const bool his = turns(0, 1) && up() == 1;
    him(1000, 2030);
    const bool sams = turns(1, 0) && up() == 0;
    him(1000, 2012.5);
    const bool edge = up() == 0 && up(true) == 1;
    him(1000, 2013.5);
    Check(his && sams && edge && up(true) == 0, "figures: they turn to the nearer one, come up at 12 m from him and go away at 13 m");
    at(g_fg_sam, 1005, 2000), him(1000, 2030);
    Check(up() == 1 && turns(1, 0), "figures: he is far away, Sam is near: still up, and looking at Sam");
    g_fg_vehicle = true, gone();
    const bool waits = up() == 0;
    him(1000, 2008);
    const bool for_him = up() == 1;
    him(1000, 2012.5);
    const bool too_far = up() == 0 && up(true) == 1;
    him(1000, 2004);
    Check(waits && for_him && too_far && up() == 1, "figures: Sam sits in a vehicle: up only when he himself is near enough");
    f.he_rides = true;
    const bool rides = up() == 0;
    at(g_fg_sam, 1005, 2000), g_fg_vehicle = false;
    const bool for_sam = up() == 1;
    at(g_fg_sam, 1030, 2000);
    const bool for_nobody = up() == 0;
    f.he_rides = false;
    Check(rides && for_sam && for_nobody && up() == 1, "figures: he rides: none comes up for him, only for Sam, until he gets off");
    g_fg_vehicle = true, at(g_fg_sam, 1005, 2000);
    data[0x119] = 0, him(1000, 2030);
    Check(up() == 1, "figures: one that does not mind the vehicle is as in the game");
    data[0x119] = 1, g_fg_vehicle = false;
    g_fg_mule[0] = 1000, g_fg_mule[1] = 2008, g_fg_mule[2] = 50, g_fg_mule_apart = 8;
    at(g_fg_sam, 1030, 2000), gone();
    const bool mule = turns(0, 1);
    him(990, 2000);
    const bool mule_nearer = turns(0, 1);
    him(994, 2000);
    Check(mule && mule_nearer && turns(-1, 0) && up() == 1, "figures: the game's Mule keeps his place in it");
    g_fg_mule_apart = 1e30f;
    StandIn(kSamPlace, reinterpret_cast<const void*>(&FgNobody));
    const bool nobody = up() == 0 && !f.dead;
    StandIn(kSamPlace, reinterpret_cast<const void*>(&StBroken));
    const LONG was = f.dead;
    const bool fault = turns(1, 0) && f.dead && !was;
    StandIn(kSamPlace, reinterpret_cast<const void*>(&FgSamPlace));
    him(1000, 2001);
    Check(nobody && fault && turns(1, 0), "figures: no player, or a fault: as the game has it");
    f.dead = 0;
    Check(turns(0, 1) && !g_fg_bent, "figures: on again, and the stack was even at every call");
    CloseFigures();
    bool back = true;
    for (int i = 0; i < 5; ++i) back = back && !memcmp(before + i * 8, d + spots[i], 8);
    back = back && Rd<const void*>(d, kSwitchSlot) == switches;
    Check(back && turns(1, 0), "figures: closing gives the graphs their bytes back");
    TryFigures();
    Check(!f.ready, "figures: once closed they stay closed");
    gone(), f = Figures{};
    for (int i = 0; i < 4; ++i) PutBack(img + stands[i], keep[i], 14);
    FreeLibrary(reinterpret_cast<HMODULE>(d));
}
