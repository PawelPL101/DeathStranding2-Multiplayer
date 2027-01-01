#pragma once

constexpr int kGrPlaces = 500;
static BYTE g_gr_queue[256][0xF0], g_gr_world[0x40], g_gr_items[0x40], g_gr_list[0x20];
static BYTE *g_gr_del[256], *g_gr_item[8], *g_gr_carriers[9];
static uint16_t g_gr_area[2] = {110, 110};
static int g_gr_budget[2] = {9999, 9999}, g_gr_now = -1, g_gr_wrong = 0, g_gr_automatic = 0;
static bool g_gr_stops = false, g_gr_full = false, g_gr_sticks = false;

struct GrPc {
    Ledger l;
    Ground g;
    Tables out, in;
    Courier way, back;
    GroundIn at;
    double sam[3];
    GateHeld held[kGrPlaces];
    LONG helds, parks;
    GatePark park[kParks];
    int64_t given;
    bool blank_ok;
    bool leaves, title;
    OwWorld* accounts;
    BYTE* store;
};
static GrPc g_gr[2];
static Finds g_gr_finds[2];
constexpr int kLoGens = 12;
alignas(16) static BYTE g_lo_sys[0x200], g_lo_rec[kLoGens][0x28], g_lo_link[kLoGens][0x40];
static void LoGame(int pc);
static const struct { void* at; size_t bytes; } kGrParts[] = {{g_lo_sys, sizeof(g_lo_sys)}, {g_lo_rec, sizeof(g_lo_rec)}, {g_lo_link, sizeof(g_lo_link)}, {g_ck_mgr, 0x24600}, {g_ck_place, kGrPlaces * 0x160}, {g_ck_slot, kGrPlaces * 0x200}, {g_ck_live, kGrPlaces * 8}, {g_ck_free, kGrPlaces * 4}, {g_gr_queue, sizeof(g_gr_queue)}, {g_gr_del, sizeof(g_gr_del)}};
static uint16_t GrArea(const BYTE* world) { return world == g_gr_world ? g_gr_area[g_gr_now] : uint16_t{1}; }
static void GrTurn(int pc) {
    if (g_gr_now == pc) return;
    CargoGate& t = g_cargo_gate;
    for (int out = 1; out >= 0; --out) {
        if (out && g_gr_now < 0) continue;
        GrPc& p = g_gr[out ? g_gr_now : pc];
        size_t at = 0;
        for (const auto& part : kGrParts) out ? memcpy(p.store + at, part.at, part.bytes) : memcpy(part.at, p.store + at, part.bytes), at += part.bytes;
        if (out) memcpy(static_cast<void*>(p.held), t.held, sizeof(p.held)), memcpy(static_cast<void*>(p.park), t.park, sizeof(p.park)), p.helds = t.count, p.parks = t.parks, p.given = t.given, p.blank_ok = t.blank_ok;
        else memcpy(static_cast<void*>(t.held), p.held, sizeof(p.held)), memcpy(static_cast<void*>(t.park), p.park, sizeof(p.park)), t.count = p.helds, t.parks = p.parks, t.given = p.given, t.blank_ok = p.blank_ok;
    }
    g_cargo_gate.manager = g_ck_mgr, g_ow = g_gr[pc].accounts, SetGlobal(kAccounts, g_ow->accounts);
    g_gr_now = pc;
}
static uint8_t GrOut(BYTE* slot, BYTE* p, uint8_t a, void* b) {
    g_gr_wrong += !slot || Rd<BYTE*>(p, 0x98) != slot || a != 1 || b;
    if (g_gr_sticks) return 0;
    return Put(p, 0x98, 0), Put(p, 0xA0, 0), p[0x83] = 1, uint8_t{1};
}
static void GrIn(BYTE* p, int carrier, BYTE type) {
    CkInSlot(static_cast<int>((p - g_ck_place[0]) / 0x160), carrier, type), p[0x83] = 2;
}
static void* GrList(BYTE* carrier, uint8_t type) { return g_gr_wrong += type != kReservedSlot || carrier[0x10] != kWarehouse, g_gr_full ? nullptr : g_gr_list; }
static uint8_t GrPark(BYTE* list, BYTE* p, uint8_t a) { return g_gr_wrong += list != g_gr_list || a != 1, GrIn(p, 5, kReservedSlot), CkInt(p, 0xE8, Rd<int>(p, 0xE8) | (LostMenu() ? 0x100 : 0)), uint8_t{1}; }
static void GrPut(BYTE* p, const BYTE* to, uint8_t a, uint8_t b) { g_gr_wrong += a != 1 || b || Rd<void*>(p, 0x98) != nullptr, memcpy(p + 0x40, to, 0x40); }
static void GrSetArea(BYTE* p, uint16_t area) { memcpy(p + 0x80, &area, 2); }
static void GrFree(int place) { int n = Rd<int>(g_ck_mgr, 0x50); g_ck_free[n++] = place, CkInt(g_ck_mgr, 0x50, n); }
static void GrGame() {
    BYTE* const m = g_ck_mgr;
    if (g_gr_stops) return;
    int dels = 0;
    for (int i = 0, n = Rd<int>(m, 0x12178); i < n; ++i) {
        BYTE* const p = g_gr_del[i];
        if (p[0x83] != 3) {
            int live = Rd<int>(m, 0x60), k = 0;
            while (k < live && g_ck_live[k] != p) ++k;
            for (; k + 1 < live; ++k) g_ck_live[k] = g_ck_live[k + 1];
            CkInt(m, 0x60, live - 1), Put(p, 0x98, 0), p[0x83] = 3, g_gr_del[dels++] = p;
            continue;
        }
        OwDrop(reinterpret_cast<int*>(p + 0x120));
        const int place = static_cast<int>((p - g_ck_place[0]) / 0x160);
        CsEmpty(place), GrFree(place);
    }
    CkInt(m, 0x12178, dels);
    if (dels || g_ck_busy) return;
    for (int i = 0, n = Rd<int>(m, 0x12168); i < n; ++i) {
        BYTE* const w = g_gr_queue[i];
        const uint64_t id = Rd<uint64_t>(w, 0xE8);
        BYTE* const item = Call<BYTE*>(kCargoItem, nullptr, Rd<uint32_t>(w, 0x10));
        if (!item || g_gr_budget[g_gr_now] <= 0) { OwDrop(reinterpret_cast<int*>(w + 0xE0)), GrFree(GatePlace(id)); continue; }
        --g_gr_budget[g_gr_now];
        BYTE* const p = CkPiece(GatePlace(id), id & ((1ull << 41) - 1), 0);
        Put(p, 0x38, U(item)), Put(p, 0x28, Rd<uint64_t>(w, 0)), Put(p, 0x30, Rd<uint64_t>(w, 8));
        p[0x82] = w[0x69] == 0xFF ? (w[0xAA] ? BYTE{3} : static_cast<BYTE>(g_gr_automatic)) : w[0x69];
        memcpy(p + 0x40, w + 0x18, 0x40), memcpy(p + 0x80, w + 0x58, 2), memcpy(p + 0x84, w + 0xB4, 4), memcpy(p + 0x88, w + 0xBC, 4), memcpy(p + 0x8C, w + 0xC4, 4), memcpy(p + 0x90, w + 0x14, 4);
        CkInt(p, 0xEC, w[0xAA] ? 1 : 0), CkInt(p, 0x120, Rd<int>(w, 0xE0) ? Rd<int>(w, 0xE0) : 1);
    }
    CkInt(m, 0x12168, 0);
}
static LONG64 g_gr_time = 0;
static bool g_gr_bodiless = false;
static BYTE* GrBody(BYTE*, BYTE* item) { return g_gr_bodiless ? nullptr : item; }
static bool g_gr_sound = true, g_gr_cut = false;
static int g_gr_lose = 0;
static uint32_t g_gr_seed = 1;
static uint32_t GrDice(uint32_t n) { return g_gr_seed = g_gr_seed * 1664525u + 1013904223u, (g_gr_seed >> 8) % n; }
static void GrStep(int k) {
    GrPc& p = g_gr[k];
    GrTurn(k), p.at.now = g_gr_time, p.at.sam = p.sam, p.at.line = p.at.on || p.leaves;
    CargoGateStep(g_cargo_gate, false);
    if (p.title) {
        LedgerStep(p.l, {false, true});
        if (p.g.manager) AnotherWorld(p.g), p.g.manager = nullptr;
        return FoundStep(g_gr_finds[k], p.g.lost, {p.at.on, p.at.decides, true, p.at.now, false, p.at.line});
    }
    LedgerStep(p.l, {p.at.world, false});
    GroundStep(p.g, p.l, p.at), GrGame(), LoGame(k);
    FoundStep(g_gr_finds[k], p.g.lost, {p.at.on, p.at.decides, false, p.at.now, p.at.world, p.at.line});
}
static void GrLine() {
    for (int k = 0; k < 2; ++k) {
        GrPc &from = g_gr[k], &to = g_gr[1 - k];
        GrTurn(1 - k);
        SendTables(&from.out, &from.way);
        static BYTE packet[8192];
        const int n = PutParcels(&from.way, g_gr_time, g_echo.freq / 10, packet, sizeof(packet));
        if (g_gr_cut || GrDice(100) < static_cast<uint32_t>(g_gr_lose)) continue;
        g_gr_sound = GetParcels(&to.back, packet, n, false, true) >= 0 && g_gr_sound;
        while (const Parcel* q = NextParcel(&to.back)) g_gr_sound = TakeParcel(&to.in, q->data, q->bytes, 0) && g_gr_sound, Opened(&to.back);
        const int a = PutParcels(&to.back, g_gr_time, g_echo.freq / 10, packet, sizeof(packet));
        if (GrDice(100) >= static_cast<uint32_t>(g_gr_lose)) GetParcels(&from.way, packet, a, true, false);
    }
}
static void GrRun(int steps) {
    for (; steps > 0; --steps) g_gr_time += g_echo.freq / 60, GrStep(0), GrStep(1), GrLine();
}
static void GrUse(int place) {
    int n = Rd<int>(g_ck_mgr, 0x50);
    for (int i = n - 1; i >= 0; --i)
        if (g_ck_free[i] == place) g_ck_free[i] = g_ck_free[--n], CkInt(g_ck_mgr, 0x50, n);
}
static BYTE* GrOnSam(int place, int item, double x) {
    BYTE* const p = CkPiece(place, 1000 + place, item);
    const float turn[9] = {0, 1, 0, -1, 0, 0, 0, 0, 1}, wear[3] = {80.0f + place % 7, 41.5f, 6};
    PutD(p, 0x40, x), PutD(p, 0x48, 20.5), PutD(p, 0x50, 3.25), memcpy(p + 0x58, turn, 36), memcpy(p + 0x84, wear, 12), CkInt(p, 0x90, place % 4), CkInt(p, 0x120, 1);
    GrSetArea(p, g_gr_area[g_gr_now]);
    GrUse(place), GrIn(p, 1, 1);
    return p;
}
static void GrTake(BYTE* p, int carrier = 1) { Call<void>(kOwnerOff, p), GrIn(p, carrier, 1); }
static void GrLay(BYTE* p, double x) { GrOut(Rd<BYTE*>(p, 0x98), p, 1, nullptr), PutD(p, 0x40, x), GrSetArea(p, g_gr_area[g_gr_now]); }
static BYTE* GrTwin(int place) {
    const GrPc &here = g_gr[g_gr_now], &home = g_gr[1 - g_gr_now];
    const uint32_t number = home.l.entry[place].name.number;
    for (const Drop& d : here.g.his.row)
        if (number && d.state == 2 && d.number == number && d.id && Rd<uint64_t>(g_ck_place[GatePlace(d.id)], 0x18) == d.id && g_ck_place[GatePlace(d.id)][0x83] != 3 && d.stage >= kLies) return g_ck_place[GatePlace(d.id)];
    return nullptr;
}
static bool GrAt(const BYTE* p, double x) { return p && !Rd<void*>(p, 0x98) && fabs(Rd<double>(p, 0x40) - x) < 0.01; }
static bool GrParked(const BYTE* p) { return InPark(p); }
static bool GrInHand(const BYTE* p) { return p && Rd<BYTE*>(p, 0x98) && !InPark(p); }
static int GrWrongNow(int home, int first, int last) {
    int wrong = 0;
    for (int i = first; i < last; ++i) {
        GrTurn(home);
        const BYTE* const p = g_ck_place[i];
        const bool hand = GrInHand(p), parked = GrParked(p), there = p[0x83] == 1 || p[0x83] == 2;
        double x = Rd<double>(p, 0x40);
        bool away = false;
        for (const Drop& d : g_gr[home].g.mine)
            if (parked && d.state == 2 && d.away && d.id == Rd<uint64_t>(p, 0x18)) away = g_cargo_gate.park[&d - g_gr[home].g.mine].id == static_cast<LONG64>(d.id) && g_cargo_gate.park[&d - g_gr[home].g.mine].place[0] == d.place[0] && Far2(d.place, g_gr[home].sam) > 100.0 * 100, x = d.place[0];
        GrTurn(1 - home);
        const BYTE* const twin = GrTwin(i);
        const bool ok = there && (hand ? !twin : parked && !away ? GrInHand(twin) : GrAt(twin, x));
        if (!ok) ++wrong, printf("      piece %d of PC %d: here %s, there %s\n", i, home, !there ? "gone" : hand ? "in hand" : parked ? "parked" : "lies", !twin ? "none" : GrInHand(twin) ? "in hand" : "lies");
    }
    return wrong;
}

static void CargoOwnerRehearsal(BYTE* img) {
    CargoOwner& c = g_cargo_owner;
    Check(c.on && c.name.written && c.off.written && img[kMadeUpName] == 0xE9 && img[kOwnerOff] == 0xE9, "cargo owner: the game's code is as it was read, and both hooks are in");
    const CargoOwner was = c;
    c.off.Disable(), c.name.Disable();
    NearPage page;
    bool off = page.Allocate(img, 0x10000000);
    for (uint32_t at : {kMadeUpName + 11, kOwnerOff + 9, 0xC516A4u, 0x1657159u, 0x16578EFu, 0x165783Fu, 0x16C5B8Au, 0x11C8C39u, 0x11C88BEu, 0x11D0E8Au}) {
        DWORD old;
        VirtualProtect(img + at, 1, PAGE_EXECUTE_READWRITE, &old), img[at] ^= 1;
        page.used = 0, PrepareCargoOwner(page), OpenCargoOwner(), off = off && !c.on && img[kMadeUpName] != 0xE9;
        img[at] ^= 1, VirtualProtect(img + at, 1, old, &old);
    }
    c = was, c.name.written = c.off.written = false, OpenCargoOwner();
    Check(off && c.on && img[kMadeUpName] == 0xE9, "cargo owner: one byte that differs, and only the names stay off");

    BYTE* const page2 = static_cast<BYTE*>(VirtualAlloc(nullptr, 0x1000, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE));
    alignas(16) static BYTE account[2][0x68];
    static OwWorld* const w = static_cast<OwWorld*>(VirtualAlloc(nullptr, sizeof(OwWorld), MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
    g_ow = w;
    const int handles[2] = {static_cast<int>(0x80004001u), static_cast<int>(0x80008002u)};
    for (int i = 0; i < 2; ++i) memcpy(account[i], &handles[i], 4), Put(account[i], 8, U(OwText("n_Somebody", 10)));
    const int slot_was = g_owners.ours[7];
    g_owners.ours[7] = handles[0];
    const auto from = [&](uint32_t back, BYTE* text) {
        BYTE code[] = {0x48, 0x83, 0xEC, 0x28, 0x48, 0xB8, 0, 0, 0, 0, 0, 0, 0, 0, 0xFF, 0xE0};
        static const BYTE home[5] = {0x48, 0x83, 0xC4, 0x28, 0xC3};
        Put(code, 6, U(img + back - 5)), memcpy(page2, code, sizeof(code));
        BYTE kept[5];
        memcpy(kept, img + back, 5), PutBack(img + back, home, 5);
        const bool r = reinterpret_cast<uint8_t (*)(BYTE*)>(page2)(text) != 0;
        return PutBack(img + back, kept, 5), r;
    };
    bool shows = true, others = true;
    for (uint32_t back : kShowsName) shows = shows && !from(back, account[0] + 8), others = others && from(back, account[1] + 8);
    Check(shows, "cargo owner: in the look window and on the map panel a name of the mod counts as a real one");
    Check(others && from(0xC522C0, account[0] + 8) && from(0x1659D89, account[0] + 8), "cargo owner: made-up names that are not the mod's stay what they are, and so does his for everybody else who asks, above all who asks the service");
    Put(account[0], 8, U(OwText("steam_1", 7)));
    Check(!from(0x165715D, account[0] + 8) && !from(0xC522C0, account[0] + 8), "cargo owner: a name of a service is a real one, as before");
    g_owners.ours[7] = slot_was, VirtualFree(page2, 0, MEM_RELEASE);
}

static int g_gr_longest = 0;
static void GrLength(const char* fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    const int n = _vscprintf(fmt, ap);
    g_gr_longest = n > g_gr_longest ? n : g_gr_longest;
    va_end(ap);
}

template <class W> static void CargoLostRehearsal(BYTE* img, W new_world);
template <class W> static void CargoMendedRehearsal(BYTE* img, W new_world);
template <class W> static void CargoMendedLostRehearsal(BYTE* img, W new_world);
static void CargoHandsRehearsal(BYTE* img) {
    g_img = img;
    const struct { uint32_t at; const void* fn; } globals[] = {
        {0x2C173C0, reinterpret_cast<const void*>(&TryAcquireSRWLockExclusive)}, {0x2C173E8, reinterpret_cast<const void*>(&AcquireSRWLockExclusive)}, {0x2C173F0, reinterpret_cast<const void*>(&ReleaseSRWLockExclusive)},
        {0x2C17418, reinterpret_cast<const void*>(&TryAcquireSRWLockShared)}, {0x2C173D8, reinterpret_cast<const void*>(&AcquireSRWLockShared)}, {0x2C173E0, reinterpret_cast<const void*>(&ReleaseSRWLockShared)},
        {0x2C17410, reinterpret_cast<const void*>(&TryEnterCriticalSection)}, {0x2C173F8, reinterpret_cast<const void*>(&EnterCriticalSection)}, {0x2C173A8, reinterpret_cast<const void*>(&LeaveCriticalSection)},
        {0x2C17958, reinterpret_cast<const void*>(&strncmp)}, {kCargoManager, g_ck_mgr}, {kAreaWorld, g_gr_world}, {0x623E540, g_gr_items}, {kAccounts, nullptr}, {0xA1D5CA0, nullptr}, {kMenuData, nullptr}};
    const struct { uint32_t at; const void* fn; } stands[] = {
        {kCargoBusy, reinterpret_cast<const void*>(&CkBusy)}, {kAreaNow, reinterpret_cast<const void*>(&GrArea)}, {kCargoOut, reinterpret_cast<const void*>(&GrOut)}, {kCargoBody, reinterpret_cast<const void*>(&GrBody)}, {kCargoPut, reinterpret_cast<const void*>(&GrPut)},
        {kCargoSlotList, reinterpret_cast<const void*>(&GrList)}, {0x1193F30, reinterpret_cast<const void*>(&GrPark)}, {kCargoArea, reinterpret_cast<const void*>(&GrSetArea)}, {kSetText, reinterpret_cast<const void*>(&OwSetText)},
        {kFreeText, reinterpret_cast<const void*>(&OwFreeText)}, {kAccountMake, reinterpret_cast<const void*>(&OwMake)}, {kAccountDrop, reinterpret_cast<const void*>(&OwDrop)}};
    PrepareGround();
    Check(g_ground.on, "cargo ground: the game's code is as it was read");
    bool off = true;
    for (uint32_t at : {0x11C5C0Fu, 0x11C5D67u, 0xABD1E6u, 0xC53BF2u, 0x11D6D12u, 0x11C6035u, 0xB6F012u, 0x11DCB03u, 0x6A5B31u, 0x11C8234u, 0x11C823Fu, 0x11C83ECu, 0x11C86B2u, 0x11C8C1Fu, 0x11C8590u, 0x11C8603u, 0x11C8675u, 0x11C757Du, 0x11C75C6u, 0x11C75E3u, 0x1198FD9u,
                        0x1191DBEu, 0x1231FCEu, 0xD802C8u, 0xD802DAu, 0x122FE85u, 0x11CA15Bu, 0x11AFE46u}) {
        DWORD old;
        VirtualProtect(img + at, 1, PAGE_EXECUTE_READWRITE, &old), img[at] ^= 1;
        PrepareGround(), off = off && !g_ground.on;
        img[at] ^= 1, VirtualProtect(img + at, 1, old, &old);
    }
    g_cargo_gate.on = false, PrepareGround(), off = off && !g_ground.on, g_cargo_gate.on = true;
    PrepareGround();
    Check(off && g_ground.on, "cargo ground: one byte that differs, or no hooks on the save, and all of it stays off");

    constexpr int kGlobals = ARRAYSIZE(globals), kStands = ARRAYSIZE(stands);
    BYTE kept_globals[kGlobals][8], kept_code[kStands][14];
    for (int i = 0; i < kGlobals; ++i) memcpy(kept_globals[i], img + globals[i].at, 8), SetGlobal(globals[i].at, globals[i].fn);
    for (int i = 0; i < kStands; ++i) memcpy(kept_code[i], img + stands[i].at, 14), StandIn(stands[i].at, stands[i].fn);
    CargoOwnerRehearsal(img);
    void (*const log_was)(const char*, ...) = g_log_now;
    g_log_now = NmHear, g_nm_lines = 0, InterlockedExchange(&g_event_count, 0), g_ck_busy = 0;
    CargoGate& gate = g_cargo_gate;
    GateEmpties(gate), gate.dead = 0;

    memset(g_ck_item, 0, sizeof(g_ck_item));
    for (int i = 0; i < 8; ++i) CkInt(g_ck_item[i], 0x44, 0x1000 + i), CkInt(g_ck_item[i], 0x68, 100), CkInt(g_ck_item[i], 0x64, 50), CkInt(g_ck_item[i], 0x58, 10), g_gr_item[i] = g_ck_item[i];
    g_ck_item[1][0x49] = 6, g_ck_item[2][0x7C] = 1, g_ck_item[3][0x48] = 3, CkInt(g_ck_item[4], 0x44, 0x7F544FFE), g_ck_item[6][0x48] = 2, g_ck_item[6][0x49] = 18;
    CkInt(g_gr_items, 0x18, 7), Put(g_gr_items, 0x20, U(g_gr_item));
    size_t room = 0;
    for (const auto& part : kGrParts) room += part.bytes;
    static BYTE empty[8];
    bool wired = true;
    const auto new_world = [&](int64_t given) {
        CkManager(kGrPlaces);
        for (int i = 0; i < kGrPlaces; ++i) CsEmpty(i);
        for (int i = 0; i < 100; ++i) g_ck_free[i] = kGrPlaces - 100 + i;
        for (int i = 0; i < 8; ++i) g_gr_carriers[i + 1] = g_ck_carrier[i];
        g_gr_carriers[0] = g_ck_carrier[0];
        CkInt(g_ck_mgr, 0x50, 100), CkInt(g_ck_mgr, 0x24268, 8), Put(g_ck_mgr, 0x24270, U(g_gr_carriers + 1));
        Put(g_ck_mgr, 0x10, U(g_gr_world)), Put(g_ck_mgr, 0x242C0, static_cast<uint64_t>(given));
        CkInt(g_ck_mgr, 0x1216C, 256), Put(g_ck_mgr, 0x12170, U(g_gr_queue)), CkInt(g_ck_mgr, 0x1217C, 256), Put(g_ck_mgr, 0x12180, U(g_gr_del));
    };
    static const char* const names[2] = {"Ann", "Bob"};
    for (int k = 0; k < 2; ++k) {
        GrPc& p = g_gr[k];
        p.l.on = true, p.store = static_cast<BYTE*>(VirtualAlloc(nullptr, room, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
        new_world(500000 + 400000 * k);
        size_t at = 0;
        for (const auto& part : kGrParts) memcpy(p.store + at, part.at, part.bytes), at += part.bytes;
        for (Tables* t : {&p.out, &p.in}) {
            for (int i = 0; i < 19; ++i) t->table[i].first = empty, t->table[i].stride = 8, t->table[i].slots = 1, t->table[i].live = [](const Table&, const BYTE*, int, uint64_t* key) { return *key = 0, false; };
            t->tables = 19;
            t == &p.out ? SetCargoTablesAt(t, p.g.mine, p.g.hand, &p.g) : SetCargoTablesAt(t, p.g.his.row, p.g.his.hand, &p.g);
            SetFoundTableAt(t, t == &p.out ? g_gr_finds[k].mine : g_gr_finds[k].his, &g_gr_finds[k]);
            wired = OpenTables(t) && t->tables == 35 && wired;
        }
        p.at.world = p.at.on = true, p.at.his_name = names[1 - k], p.given = 0;
        p.accounts = static_cast<OwWorld*>(VirtualAlloc(nullptr, sizeof(OwWorld), MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
        InitializeCriticalSection(AccountLock(p.accounts->accounts)), p.accounts->given = 100 + 3000 * k;
        p.sam[0] = 100, p.sam[1] = 20, p.sam[2] = 3;
        OpenCourier(&p.way), OpenCourier(&p.back);
    }
    g_gr_now = -1, g_gr_time = 9000 * g_echo.freq, g_gr_wrong = 0;
    GrPc &a = g_gr[0], &b = g_gr[1];
    Check(wired, "cargo ground: lists 32 and 33, and empty ones for the numbers of other parts before them");

    GrTurn(0);
    for (int i = 0; i < 4; ++i) GrOnSam(i, i % 2 ? 5 : 0, 100 + i);
    for (int i = 4; i < 7; ++i) GrLay(GrOnSam(i, 0, 100 + i), 100 + i);
    for (int i = 7; i < 11; ++i) GrOnSam(i, i - 6, 100 + i);
    Put(GrOnSam(11, 6, 111), 0x20, 5ull << 41 | 1), CkInt(GrOnSam(12, 0, 112), 0xE8, 0x1020), GrIn(g_ck_place[3], 3, 0);
    GrRun(6);
    Check(!a.g.sum.told && !b.g.sum.asked, "cargo ground: nothing is told of what he carries, nor of what lies there anyway");
    GrTurn(0);
    for (int i : {0, 1, 2, 3, 7, 8, 9, 10, 11, 12}) GrLay(g_ck_place[i], 100 + i);
    GrRun(15);
    const bool waits = !a.g.sum.told;
    GrTurn(0), PutD(g_ck_place[1], 0x40, 141);
    GrRun(20);
    const LONG three = a.g.sum.told;
    GrRun(30);
    Check(waits && three == 3 && a.g.sum.told == 4, "cargo ground: what he puts down, or what falls off his truck, is told once it rests");
    Check(a.g.left_out == 6 && a.g.now_mine == 4, "cargo ground: bodies, animals, special things, carts, what a slot uses up, and the items with their own ways are left out");

    GrTurn(1);
    BYTE* p1 = GrTwin(1);
    Check(GrAt(GrTwin(0), 100) && GrAt(p1, 141) && GrAt(GrTwin(2), 102) && GrAt(GrTwin(3), 103) && b.g.sum.made == 4 && b.g.now_here == 4 && Rd<int>(g_ck_mgr, 0x60) == 4, "cargo ground: they lie in the other PC's game too, each once");
    GrTurn(0);
    BYTE real[0x160];
    memcpy(real, g_ck_place[1], 0x160);
    GrTurn(1);
    Check(p1 && !memcmp(p1 + 0x40, real + 0x40, 60) && !memcmp(p1 + 0x80, real + 0x80, 2) && !memcmp(p1 + 0x84, real + 0x84, 16) && Rd<uint32_t>(Rd<BYTE*>(p1, 0x38), 0x44) == 0x1005, "cargo ground: the same item, colour, place, turn, wear and amount");
    Check(p1 && !Rd<uint64_t>(p1, 0x28) && !Rd<uint64_t>(p1, 0x30) && !p1[0x82] && !b.g.sum.category && CargoStandIns() == 4 && GateHolds(Rd<uint64_t>(p1, 0x18)), "cargo ground: of no order, of the ordinary kind, and kept out of a save");
    const CargoName name = p1 ? CargoNameOf(b.l, Rd<uint64_t>(p1, 0x18)) : CargoName{};
    Check(name.whose == 2 && name.number == a.l.entry[1].name.number && !b.l.sum.twice, "cargo ground: the cargo list knows it by the real one's name");
    const auto account_of = [&](const BYTE* p) { const BYTE* const o = p ? OwPlace(Rd<int>(p, 0x120)) : nullptr; return o && Rd<int>(o, 0) == Rd<int>(p, 0x120) ? Rd<const char*>(o, 0x28) : ""; };
    Check(p1 && (Rd<uint32_t>(p1, 0xEC) & 1) && !strcmp(account_of(p1), "Ann") && Ours(g_owners, Rd<int>(p1, 0x120)), "cargo owner: the stand-in has the name of the one it belongs to, and is another player's piece for the game");

    GrTake(p1), GrRun(3), GrTurn(0);
    Check(GrParked(g_ck_place[1]) && a.g.sum.yes == 1 && !Rd<int>(g_ck_mgr, 0x12178) && CargoParked() == 1, "cargo hands: he picks it up, and mine is parked at once: it is in one place only");
    GrRun(200), GrTurn(1), p1 = GrTwin(1);
    Check(GrInHand(p1) && !strcmp(account_of(p1), "Ann") && g_cargo_owner.kept && b.g.now_hands == 1 && !b.l.twins && a.g.sum.claims == 1 && b.g.sum.answers == 1, "cargo hands: he goes on carrying it, and it still has its first owner's name");
    const float worn[3] = {60, 70, 9};
    if (p1) memcpy(p1 + 0x84, worn, 12), GrLay(p1, 160);
    GrRun(60), GrTurn(0);
    const BYTE* const back = g_ck_place[1];
    Check(GrAt(back, 160) && !CargoParked() && Rd<float>(back, 0x84) == 60 && Rd<float>(back, 0x88) == 50 && Rd<float>(back, 0x8C) == 6 && a.g.sum.laid == 1 && Rd<uint64_t>(back, 0x18) == Rd<uint64_t>(real, 0x18), "cargo hands: he puts it down: mine lies there, the same piece, as worn as he left it");
    GrTurn(1);
    Check(GrAt(GrTwin(1), 160) && b.g.sum.made == 4 && !b.g.now_hands && !strcmp(account_of(GrTwin(1)), "Ann"), "cargo hands: ...his stays the same one, and whose it is does not change");
    GrTurn(0), GrTake(g_ck_place[1]);
    GrRun(6), GrTurn(1);
    Check(!GrTwin(1) && CargoStandIns() == 3 && Rd<int>(g_ck_mgr, 0x60) == 3, "cargo hands: I pick it up again: it is gone over there");
    GrTurn(0), GrLay(g_ck_place[1], 141), GrRun(60);
    Check(!GrWrongNow(0, 0, 4), "cargo hands: and down again: it lies there for both");
    GrTurn(0), PutD(g_ck_place[2], 0x40, 105), GrRun(60), GrTurn(1);
    Check(GrAt(GrTwin(2), 105) && a.g.sum.moved == 1 && b.g.sum.made == 5, "cargo ground: pushed along here, it is moved over there, without a new one");

    LONG yes = a.g.sum.yes;
    GrTurn(0), GrTake(g_ck_place[0]), GrTurn(1), GrTake(GrTwin(0));
    GrRun(8), GrTurn(1);
    const bool gone = !GrTwin(0) && Rd<int>(g_ck_mgr, 0x60) == 3;
    GrTurn(0);
    Check(gone && GrInHand(g_ck_place[0]) && !GrWrongNow(0, 0, 4) && a.g.sum.yes == yes, "cargo hands: both take it in the same step: there is one, the one who is at home has it");
    GrTurn(0), GrLay(g_ck_place[0], 100), GrRun(60);
    yes = a.g.sum.yes;
    const LONG too_old = a.g.sum.old;
    g_gr_cut = true, GrTurn(1), GrTake(GrTwin(0)), GrRun(5), GrTurn(0), GrTake(g_ck_place[0]), GrRun(5), GrTurn(0), GrLay(g_ck_place[0], 130), GrRun(30), g_gr_cut = false, GrRun(60), GrTurn(0);
    Check(GrAt(g_ck_place[0], 130) && a.g.sum.yes == yes && a.g.sum.old > too_old && !GrWrongNow(0, 0, 4), "cargo hands: he took it from where it no longer lay: too old, it stays where I put it since");
    GrTurn(0), GrTake(g_ck_place[0]), GrRun(5), GrTurn(0), GrLay(g_ck_place[0], 100), GrRun(60);
    yes = a.g.sum.yes;
    g_gr_cut = true, GrTurn(1), GrTake(GrTwin(0)), GrRun(5), GrTurn(1), GrLay(GrTwin(0), 120), GrRun(40), g_gr_cut = false, GrRun(20);
    Check(a.g.sum.yes == yes + 1 && !GrWrongNow(0, 0, 4), "cargo hands: up and down again before I had heard of it: it lies where he put it");
    GrTurn(0);
    const bool there = GrAt(g_ck_place[0], 120);
    GrTurn(1), GrTake(GrTwin(0)), GrRun(1), g_gr_cut = true, GrRun(30), g_gr_cut = false, GrRun(30), GrTurn(0);
    Check(there && GrParked(g_ck_place[0]) && !GrWrongNow(0, 0, 4), "cargo hands: the answer is late: nothing is lost and nothing is there twice");
    GrTurn(1), GrLay(GrTwin(0), 121), GrRun(26), GrTurn(1), GrTake(GrTwin(0)), GrRun(60);
    Check(!GrWrongNow(0, 0, 4), "cargo hands: put down and picked up at once");
    GrTurn(1), GrLay(GrTwin(0), 100), GrRun(60);

    GrTurn(0);
    BYTE* const order = GrOnSam(20, 0, 130);
    Put(order, 0x28, 0x500001234ull), Put(order, 0x30, 77);
    GrRun(5), GrTurn(0), GrLay(g_ck_place[20], 130), GrRun(60), GrTurn(1);
    BYTE* const seen = GrTwin(20);
    const bool shown = GrAt(seen, 130) && !Rd<uint64_t>(seen, 0x28) && !strcmp(account_of(seen), "Ann");
    if (seen) GrTake(seen);
    GrRun(60), GrTurn(0);
    BYTE* const of_mine = g_ck_place[20];
    const auto of_order = [&] { return Rd<uint64_t>(of_mine, 0x28) == 0x500001234ull && Rd<uint64_t>(of_mine, 0x30) == 77; };
    Check(shown && GrParked(of_mine) && of_order() && b.g.now_hands == 1, "cargo hands: a piece of my order can be carried by him, with my name on it; mine is put away meanwhile and still belongs to the order");
    GrTurn(1), GrLay(GrTwin(20), 132), GrRun(60), GrTurn(0);
    Check(GrAt(of_mine, 132) && of_order() && !b.g.now_hands, "cargo hands: ...and where he lays it down, mine lies, for the order it is of");
    GrTake(of_mine), GrRun(60), GrTurn(1);
    const bool let_go = !GrTwin(20) || Rd<void*>(GrTwin(20), 0x98) || !b.g.now_hands;
    GrTurn(0), GrLay(of_mine, 130), GrRun(60);
    Check(let_go && GrAt(of_mine, 130) && of_order(), "cargo hands: ...I can take it back and go on with the order");

    GrTurn(1), GrOnSam(30, 0, 200), GrRun(5), GrTurn(1), GrLay(g_ck_place[30], 200), GrRun(60), GrTurn(0);
    BYTE* const bobs = GrTwin(30);
    Check(GrAt(bobs, 200) && !strcmp(account_of(bobs), "Bob") && a.g.sum.made == 1 && b.g.now_mine == 1, "cargo ground: the other way round it is the same, and what stands for his is not told back to him");
    GrTake(bobs), GrRun(60);
    Check(!GrWrongNow(1, 30, 31) && !GrWrongNow(0, 0, 4), "cargo hands: ...also when I carry his");
    GrTurn(0), GrLay(GrTwin(30), 201), GrRun(60);

    GrTurn(1), GrTake(GrTwin(2)), GrRun(20), g_gr_area[1] = 120, GrRun(5), GrTurn(1), GrLay(GrTwin(2), 300);
    if (BYTE* const p = GrTwin(2)) GrSetArea(p, 110);
    GrRun(30), GrTurn(1);
    if (BYTE* const p = GrTwin(2)) GrSetArea(p, 120);
    GrRun(400), GrTurn(0);
    const bool still = GrParked(g_ck_place[2]) && a.g.now_his == 1;
    GrTurn(1);
    const bool lies = b.g.now_here == 0 && b.g.now_hands == 1 && CargoStandIns() == 1;
    g_gr_area[1] = 110, GrRun(200), GrTurn(1);
    Check(still && lies && b.g.now_here == 4, "cargo hands: put down in another area it stays his, and what lies here is not there; back again, it is");
    GrTurn(1), GrTake(g_ck_place[GatePlace(b.g.his.row[2].id)]), GrRun(5), GrTurn(1), GrLay(GrTwin(2), 105), GrRun(60);
    Check(!GrWrongNow(0, 0, 4), "cargo hands: brought back here it lies for both");
    GrTurn(1), CkInt(g_ck_mgr, 0x24550, 1), GrTake(GrTwin(1));
    yes = a.g.sum.yes, GrRun(30);
    const bool menu = a.g.sum.yes == yes;
    GrTurn(1), CkInt(g_ck_mgr, 0x24550, 0), GrRun(30);
    const bool after = a.g.sum.yes == yes + 1;
    GrTurn(0), CkInt(g_ck_mgr, 0x24550, 1), GrTurn(1), GrLay(GrTwin(1), 141), GrRun(60), GrTurn(0);
    const bool mine_menu = GrParked(g_ck_place[1]);
    CkInt(g_ck_mgr, 0x24550, 0), GrRun(30);
    Check(menu && after && mine_menu && !GrWrongNow(0, 0, 4), "cargo hands: with a cargo menu open nothing is settled on that PC, and after it everything is");

    const auto he_has = [&](int place, double x) { GrTurn(0), GrTake(g_ck_place[place]), GrRun(3), GrTurn(0), GrLay(g_ck_place[place], x), GrRun(60), GrTurn(1), GrTake(GrTwin(place)), GrRun(30); };
    he_has(0, 100), he_has(1, 260), he_has(2, 105);
    GrTurn(0), GrSetArea(g_ck_place[2], 110), a.sam[0] = 100;
    const bool three_parked = CargoParked() == 3;
    a.at.on = b.at.on = false, GrRun(3), GrTurn(0);
    const double far1 = Rd<double>(g_ck_place[1], 0x40);
    Check(three_parked && !CargoParked() && GrAt(g_ck_place[0], 100) && GrAt(g_ck_place[2], 105) && fabs(far1 - 100) < 3 && !Rd<void*>(g_ck_place[1], 0x98) && a.g.sum.back_here == 2 && a.g.sum.back_feet == 1,
          "cargo hands: he goes with three of mine: they lie in my world again, where they were, and the one from far away at my feet");
    GrTurn(1);
    Check(!CargoStandIns() && Rd<int>(g_ck_mgr, 0x60) == 1 && !b.g.now_hands, "cargo hands: ...and nothing of mine stays with him, not in his hands either");
    int users = 0;
    for (int i = 0; i < 600; ++i) users += Rd<int>(b.accounts->accounts, i * 0x68u + 0x10);
    Check(!users, "cargo owner: the name is let go of with the last of them");
    a.at.on = b.at.on = true, GrRun(90);
    Check(!GrWrongNow(0, 0, 4) && !GrWrongNow(1, 30, 31), "cargo hands: he is back, and it lies for both");
    he_has(0, 100), g_gr_area[0] = 130, GrRun(10), b.at.on = false, GrRun(150), GrTurn(0);
    const bool silent = GrParked(g_ck_place[0]);
    GrRun(60), GrTurn(0);
    Check(silent && !Rd<void*>(g_ck_place[0], 0x98) && Rd<uint16_t>(g_ck_place[0], 0x80) == 130 && fabs(Rd<double>(g_ck_place[0], 0x40) - 100) < 3 && a.g.sum.silent == 1, "cargo hands: I am in another area and his game says nothing for three seconds: it lies at my feet, in that area");
    GrTurn(0);
    for (int i : {0, 1, 2, 3, 20}) GrSetArea(g_ck_place[i], 110);
    g_gr_area[0] = 110, b.at.on = true, GrTurn(0), GrTake(g_ck_place[0]), GrRun(5), GrTurn(0), GrLay(g_ck_place[0], 100), GrRun(100);
    Check(!GrWrongNow(0, 0, 4), "cargo hands: ...and back here it is as before");

    GrTurn(1), g_gr_full = true, GrTake(GrTwin(0)), GrRun(20), GrTurn(1);
    const bool given_back = GrAt(GrTwin(0), 100) && a.g.sum.no_park == 1;
    g_gr_full = false, GrTurn(0);
    CkInt(g_ck_mgr, 0x24268, 5);
    PutD(g_ck_place[0], 0x40, 99), GrRun(60), GrTurn(1), GrTake(GrTwin(0)), GrRun(20), GrTurn(1);
    const bool none = GrAt(GrTwin(0), 99) && a.g.sum.no_park == 2 && !g_gr_wrong;
    GrTurn(0), CkInt(g_ck_mgr, 0x24268, 8);
    Check(given_back && none && !CargoParked(), "cargo hands: no place to park it: he does not get it, his goes back to where it lay");
    GrRun(20), GrTurn(1), GrTake(GrTwin(0)), GrRun(20), GrTurn(0);
    const bool now_he_can = GrParked(g_ck_place[0]) && a.g.sum.no_park == 2;
    GrTurn(1), GrLay(GrTwin(0), 99), GrRun(60), GrTurn(0);
    Check(now_he_can && GrAt(g_ck_place[0], 99) && !GrWrongNow(0, 0, 4), "cargo hands: ...a no is not for ever: when there is a place again he can take it");
    GrTurn(0), GrTake(g_ck_place[0]), GrRun(5), GrTurn(0), GrLay(g_ck_place[0], 100), GrRun(60);
    he_has(0, 100), g_gr_sticks = true, a.at.on = false, GrRun(100), GrTurn(0);
    const bool stuck = GrParked(g_ck_place[0]) && CargoParked() == 1 && a.g.sum.not_out >= 1 && a.g.sum.not_out <= 3;
    g_gr_sticks = false, GrRun(70), GrTurn(0);
    Check(stuck && GrAt(g_ck_place[0], 100) && !CargoParked(), "cargo hands: it would not come out of its slot: tried again each second, and noted as parked until then");
    a.at.on = true, GrRun(100);
    he_has(1, 141), GrTurn(0), GrIn(g_ck_place[1], 1, 1), GrRun(10), GrTurn(1);
    Check(!GrTwin(1) && a.g.sum.left_park == 1 && !GrWrongNow(0, 0, 4), "cargo hands: the game itself takes it out of the slot: then it is here, and not with him");
    GrTurn(0), GrLay(g_ck_place[1], 141), GrRun(60);
    static BYTE body[0x100];
    he_has(1, 141), GrTurn(0), Put(g_ck_place[1], 0xF8, U(body) + 0x20), GrRun(90);
    const bool hidden = !a.g.sum.body;
    GrTurn(1), GrLay(GrTwin(1), 141), GrRun(60), Put(body, 0x98, 2), GrTurn(1), GrTake(GrTwin(1)), GrRun(200), GrTurn(0), Put(g_ck_place[1], 0xF8, 0);
    Check(hidden && a.g.sum.body == 1, "cargo hands: a parked piece that can still be seen is counted, once");
    GrTurn(1), GrLay(GrTwin(1), 141), GrRun(60);

    const auto put = [&](int place, int item, double x) { GrTurn(0), GrOnSam(place, item, x), GrRun(4), GrTurn(0), GrLay(g_ck_place[place], x), GrRun(1); };
    GrTurn(1), Put(g_ck_mgr, 0x10, 0);
    int standing = CargoStandIns();
    put(31, 0, 160), GrRun(200), GrTurn(1);
    const bool no = b.g.sum.refused >= 2 && b.g.sum.refused <= 4 && !GrTwin(31) && CargoStandIns() == standing;
    Put(g_ck_mgr, 0x10, U(g_gr_world)), GrRun(70), GrTurn(1);
    Check(no && GrAt(GrTwin(31), 160), "cargo ground: refused by the game (id -1): asked again once a second, and then it is there");
    g_gr_budget[1] = 0;
    put(32, 0, 161), GrRun(120), GrTurn(1);
    const bool dropped = b.g.sum.dropped == 1 && CargoStandIns() == standing + 1 && !GrTwin(32);
    g_gr_budget[1] = 9999, GrRun(320), GrTurn(1);
    Check(dropped && GrAt(GrTwin(32), 161), "cargo ground: dropped by the game because there are too many: seen, let go, and tried again later");
    LONG asked = b.g.sum.asked;
    GrTurn(0), g_gr_item[7] = g_ck_item[7], put(33, 7, 163), GrRun(150);
    Check(b.g.sum.unknown == 1 && b.g.sum.asked == asked, "cargo ground: an item this game does not know: no stand-in");
    g_gr_bodiless = true, put(35, 0, 165), GrRun(400), GrTurn(1);
    const bool bodiless = b.g.sum.bodiless >= 1 && b.g.sum.asked == asked && !GrTwin(35);
    g_gr_bodiless = false, GrRun(330), GrTurn(1);
    Check(bodiless && GrAt(GrTwin(35), 165), "cargo ground: cargo of a part of the story that is not loaded here is not made (the game would crash), and is there once it is loaded");
    GrTurn(0), CsEmpty(35), GrRun(60), asked = b.g.sum.asked;
    gate.on = false, put(34, 0, 164), GrRun(150), GrTurn(1);
    const bool unsafe = b.g.sum.asked == asked && b.g.sum.not_safe >= 1;
    gate.on = true, GrRun(70), GrTurn(1);
    Check(unsafe && GrAt(GrTwin(34), 164), "cargo ground: without the hook on the save nothing is made; with it, it is");
    b.at.his_name = nullptr, put(35, 0, 165), GrRun(150), GrTurn(1);
    const bool nameless = !GrTwin(35);
    GrRun(200), GrTurn(1);
    Check(nameless && GrAt(GrTwin(35), 165) && Rd<int>(GrTwin(35), 0x120) == 1 && !(Rd<uint32_t>(GrTwin(35), 0xEC) & 1), "cargo owner: his name is waited for, four seconds; then it comes without one");
    b.at.his_name = names[0];
    Check(!g_gr_wrong, "cargo hands: every call to the game had what the game's own calls have");

    {
        Drop good = {};
        for (const Drop& d : b.g.his.row)
            if (d.state == 2 && d.stage == kLies) good = d;
        const auto bad = [&](auto change) { Drop d = good; change(d); return !GoodDrop(d); };
        Check(GoodDrop(good) && bad([](Drop& d) { d.place[1] = NAN; }) && bad([](Drop& d) { d.place[0] = 1e9; }) && bad([](Drop& d) { d.turn[4] = 7; }) && bad([](Drop& d) { d.wear[0] = -1; }) && bad([](Drop& d) { d.wear[1] = INFINITY; }) &&
                  bad([](Drop& d) { d.amount = NAN; }) && bad([](Drop& d) { d.hash = 0x5E576A19; }) && bad([](Drop& d) { d.number = 0; }) && bad([](Drop& d) { d.owner = 3; }) && bad([](Drop& d) { d.held = 1; }) && bad([](Drop& d) { d.order = 2; }),
              "cargo ground: what makes no sense is not taken");
        Hand h = {};
        SayHand(h, good, g_ck_place[31], 1);
        const auto bad_hand = [&](auto change) { Hand d = h; change(d); return !GoodHand(d); };
        Check(GoodHand(h) && bad_hand([](Hand& d) { d.what = 5; }) && bad_hand([](Hand& d) { d.what = 0; }) && bad_hand([](Hand& d) { d.to = 2; }) && bad_hand([](Hand& d) { d.place[2] = INFINITY; }) && bad_hand([](Hand& d) { d.wear[0] = NAN; }) && bad_hand([](Hand& d) { d.number = 0; }), "cargo hands: ...nor here");
        const uint32_t was = a.g.mine[0].hash;
        const LONG odd = b.g.odd, count = b.g.now_here;
        a.g.mine[0].hash = 0x5E576A19, GrRun(5);
        const bool refused = b.g.odd == odd + 1 && b.g.now_here == count - 1;
        a.g.mine[0].hash = was, GrRun(70);
        Check(refused && b.g.now_here == count && g_gr_sound, "cargo ground: ...and what had been made of it goes; once it makes sense it is made again");
    }

    GrTurn(0);
    for (int i : {31, 32, 33, 34, 35}) GrTake(g_ck_place[i]);
    GrRun(20);
    int both = 0, moves = 0, longest = 0, since[4] = {};
    for (int i = 0; i < 12000; ++i) {
        g_gr_lose = i % 3000 < 2500 ? 33 : 0;
        if (i % 7 == 0) {
            const int pc = GrDice(2), place = GrDice(4);
            GrTurn(pc);
            BYTE* const p = pc ? GrTwin(place) : g_ck_place[place];
            if (p && !InPark(p)) ++moves, Rd<void*>(p, 0x98) ? GrLay(p, 100 + GrDice(60)) : GrTake(p);
        }
        GrRun(1);
        for (int k = 0; k < 4; ++k) {
            GrTurn(0);
            const bool me = GrInHand(g_ck_place[k]);
            GrTurn(1);
            since[k] = me && GrInHand(GrTwin(k)) ? since[k] + 1 : 0, both += since[k] == 1, longest = since[k] > longest ? since[k] : longest;
        }
    }
    g_gr_lose = 0, GrRun(300);
    printf("      (%d times picked up or put down; %d times in both hands for a moment, %d steps at most; claims %ld, too old %ld)\n", moves, both, longest, a.g.sum.claims, a.g.sum.old);
    Check(moves > 900 && !GrWrongNow(0, 0, 4) && longest < 120, "cargo hands: ten minutes of it with a third of all packets lost: in the end there is one of each, in one place");
    Check(!a.l.sum.twice && !b.l.sum.twice && a.g.sum.left_park == 1 && !b.g.sum.lost && !a.g.sum.used && !a.g.sum.stuck && !b.g.sum.stuck && !g_gr_wrong && !a.g.dead && !b.g.dead, "cargo hands: ...none was lost, none was there twice, none would not go");

    a.at.on = b.at.on = false, GrRun(20), a.at.on = b.at.on = true, GrTurn(0);
    for (int i = 0; i < 200; ++i) GrOnSam(100 + i, 0, 1000 + i);
    GrRun(4), GrTurn(0);
    for (int i = 0; i < 200; ++i) GrLay(g_ck_place[100 + i], 1000 + i);
    GrRun(300), GrTurn(1);
    Check(a.g.now_mine == kDrops && a.g.no_room >= 200 - kDrops && b.g.now_here == kDrops && CargoStandIns() == kDrops, "cargo ground: 200 at once: 64 are told, the rest is counted");
    {
        double cost[2];
        for (int k = 1; k >= 0; --k) {
            GrTurn(k);
            const LONG64 t0 = Now();
            for (int i = 0; i < 1000; ++i) g_gr[k].at.now += g_echo.freq / 10, GroundStep(g_gr[k].g, g_gr[k].l, g_gr[k].at);
            cost[k] = static_cast<double>(Now() - t0) * 1e3 / static_cast<double>(g_echo.freq);
        }
        g_gr_time = a.at.now > b.at.now ? a.at.now : b.at.now;
        printf("      (a step with a look at all pieces: %.1f us where 200 lie, %.1f us where 64 stand-ins lie)\n", cost[0], cost[1]);
        Check(cost[0] < 300 && cost[1] < 300, "cargo ground: a step with all of them costs less than 0.3 ms");
    }

    GrTurn(1);
    BYTE* const old = g_ck_live[0];
    const uint64_t old_id = Rd<uint64_t>(old, 0x18);
    new_world(400), GateEmpties(gate), g_cargo_gate.manager = g_ck_mgr;
    GrUse(GatePlace(old_id)), Put(CkPiece(GatePlace(old_id), 5, 0), 0x18, old_id), PutD(g_ck_place[GatePlace(old_id)], 0x40, 5);
    b.at.world = false, GrRun(3), b.at.world = true, GrRun(2), GrTurn(1);
    const bool own = !GateHolds(old_id) && Rd<uint64_t>(g_ck_place[GatePlace(old_id)], 0x18) == old_id;
    GrRun(60), GrTurn(1);
    if (!own || b.g.sum.worlds != 2 || b.g.now_here != a.g.now_mine) printf("      own %d, worlds %ld, here %d of %d, twice %ld\n", own, b.g.sum.worlds, b.g.now_here, a.g.now_mine, b.l.sum.twice);
    Check(own && b.g.sum.worlds == 2 && b.g.now_here == a.g.now_mine && !b.l.sum.twice && GrAt(g_ck_place[GatePlace(old_id)], 5), "cargo ground: another save is loaded: a piece of his own with a number a stand-in had is his own, and the stand-ins are made anew");

    GrTurn(0), GrTake(g_ck_place[100]), GrTake(g_ck_place[101]), GrRun(5), g_gr_stops = true, GrRun(60), GrTurn(1);
    int waiting = 0;
    for (const Drop& d : b.g.his.row) waiting += d.stage == kAskedFor;
    b.at.on = false, GrRun(20), GrTurn(1);
    const bool held = CargoStandIns() == kDrops && Rd<int>(g_ck_mgr, 0x12168) == waiting && waiting > 0;
    g_gr_stops = false, GrRun(400), GrTurn(1);
    if (!held || CargoStandIns()) printf("      held %d, waiting %d, stand-ins %d, live %d\n", held, waiting, CargoStandIns(), Rd<int>(g_ck_mgr, 0x60));
    Check(held && !CargoStandIns() && Rd<int>(g_ck_mgr, 0x60) == 1 && !b.g.now_here && !b.g.sum.stuck, "cargo ground: he leaves while one still waits to be made: it is held back until then, taken out as soon as it is made, and none is left");

    b.at.on = true, GrRun(200);
    GrTurn(1);
    BYTE* const last = b.g.now_here ? g_ck_live[Rd<int>(g_ck_mgr, 0x60) - 1] : nullptr;
    if (last) GrTake(last);
    GrRun(20), GrTurn(0);
    const bool parked = CargoParked() == 1, title_was = g_echo.on_title;
    const Ground kept_ground = g_ground;
    g_ground = a.g, g_ground.on = true, g_echo.on_title = true, GroundStep(true, nullptr);
    Check(parked && !CargoParked() && !g_ground.manager && !g_ground.mine[0].state && !g_ground.hand[0].state, "cargo hands: on the title nothing is left of it, and a number that was parked is an ordinary one again");
    g_echo.on_title = title_was;

    g_nm_lines = 0, LogGround();
    Check(NmSaid("cargo ground: told him ") == 1 && NmSaid("cargo hands: he has ") == 1 && NmSaid("cargo hands, more: ") == 1 && !NmSaid("Ann") && !NmSaid("Bob"), "cargo ground: three lines of the log say it all, and no name is in them");
    g_log_now = GrLength, LogGround(), LogCargoGate(), g_log_now = NmHear;
    Check(g_gr_longest > 300 && g_gr_longest < 850, "cargo ground: they fit into a line, also with bigger numbers");
    g_ground = kept_ground;
    CargoLostRehearsal(img, new_world);
    CargoMendedRehearsal(img, new_world);

    GateEmpties(gate), gate.refused = gate.worlds = gate.gone = 0, gate.dead = 0;
    for (GatePark& k : gate.park) k = {};
    gate.parks = 0;
    for (volatile int& o : g_owners.ours) o = 0;
    for (int i = 0; i < kStands; ++i) PutBack(img + stands[i].at, kept_code[i], 14);
    for (int i = 0; i < kGlobals; ++i) SetGlobal(globals[i].at, Rd<void*>(kept_globals[i], 0));
    g_log_now = log_was;
}
