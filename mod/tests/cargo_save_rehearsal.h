#pragma once

constexpr int kCsPlaces = 300, kCsPieces = 40;
struct CsFile { BYTE* data = nullptr; size_t n = 0, records = 0; bool ran = false; };
alignas(16) static BYTE g_cs_player[0x700], g_cs_players[0x60], g_cs_ride[0x340];
static BYTE* g_cs_one[1] = {g_cs_player};
static BYTE g_cs_coffin[2 * 0x68], g_cs_cart[2 * 0x28], g_cs_off[2 * 0x10], g_cs_area[0x18], g_cs_house[2 * 0x38], g_cs_paint[0x40];
static uint64_t g_cs_in1[2], g_cs_in2[2];
static BYTE* g_cs_animal[2];
static int g_cs_spot[2];
static BYTE g_cs_spot_type[2], g_cs_spot_more[2];
static void* g_cs_global_was[2];
static uint64_t CsId(int place) { return Rd<uint64_t>(g_ck_place[place], 0x18); }
static uint32_t CsHash(int place) { return Rd<uint32_t>(Rd<BYTE*>(g_ck_place[place], 0x38), 0x44); }
static BYTE* CsPiece(int i, int number = 0) {
    BYTE* const p = CkPiece(i, number ? number : 1000 + i, i % 5);
    CkInt(g_ck_mgr, 0x60, 0);
    for (int k = 0x40; k < 0x80; ++k) p[k] = static_cast<BYTE>(i * 5 + k);
    for (int k = 0xE8; k < 0xF4; ++k) p[k] = static_cast<BYTE>(i * 7 + k);
    CkInt(p, 0x120, 0x40000 + i);
    CkInSlot(i, i % 4 == 1 ? 1 : i % 4 == 2 ? 3 : -1, 1);
    if (i % 6 == 0) Put(p, 0xD0, U(g_cs_paint));
    return p;
}
static void CsEmpty(int i) {
    BYTE* const p = g_ck_place[i];
    memset(p, 0, 0x160), Put(p, 0x18, ~0ull), Put(p, 0x20, ~0ull), CkInt(p, 0x80, 0xFFFFFF), Put(p, 0xB0, ~0ull), Put(p, 0xB8, ~0ull), p[0xD8] = 0xFF;
    const double one = 1;
    memcpy(p + 0x60, &one, 8);
}
static void CsList(uint32_t at, int n, const void* list) { CkInt(g_ck_mgr, at, n), Put(g_ck_mgr, at + 8, U(list)); }
static void CsWorld() {
    CkManager(kCsPlaces);
    for (int i = 0; i < kCsPlaces; ++i) CsEmpty(i);
    memset(g_ck_item, 0, sizeof(g_ck_item));
    for (int i = 0; i < 8; ++i) CkInt(g_ck_item[i], 0x44, 0x1000 + i);
    for (int i = 0; i < 0x40; ++i) g_cs_paint[i] = static_cast<BYTE>(i * 3 + 1);
    for (int i = 0; i < kCsPieces; ++i) CsPiece(i);
    int frees = 0;
    for (int i = kCsPieces; i < kCsPlaces; ++i) g_ck_free[frees++] = i;
    CkInt(g_ck_mgr, 0x50, frees);
    Put(g_ck_mgr, 0x242C0, 5000);
    for (BYTE* t : {g_cs_coffin, g_cs_cart, g_cs_off}) memset(t, 0, 0x20);
    memset(g_cs_coffin, 0, sizeof(g_cs_coffin)), memset(g_cs_cart, 0, sizeof(g_cs_cart)), memset(g_cs_house, 0, sizeof(g_cs_house)), memset(g_cs_area, 0, sizeof(g_cs_area));
    Put(g_cs_ride, 0x320, 0x1234567812345678ull);
    Put(g_cs_coffin, 0, U(g_ck_place[4])), Put(g_cs_coffin, 8, U(g_cs_ride)), CsList(0x24460, 1, g_cs_coffin);
    Put(g_cs_cart, 0, U(g_ck_place[7])), Put(g_cs_cart, 8, U(g_cs_ride)), CsList(0x24488, 1, g_cs_cart);
    Put(g_cs_off, 0, CsId(8)), g_cs_off[8] = 3, CsList(0x244D0, 1, g_cs_off);
    for (uint32_t at = 0x24508; at <= 0x24520; at += 8) Put(g_ck_mgr, at, ~0ull);
    Put(g_ck_mgr, 0x24508, CsId(9));
    g_cs_in1[0] = CsId(10), g_cs_in2[0] = CsId(11), CsList(0x24528, 1, g_cs_in1), CsList(0x24538, 1, g_cs_in2);
    g_cs_spot[0] = 13, g_cs_spot[1] = 14, g_cs_spot_type[0] = 2, g_cs_spot_type[1] = 3;
    CkInt(g_cs_house, 0, 0x777), CkInt(g_cs_house, 8, 2), Put(g_cs_house, 0x10, U(g_cs_spot_type)), Put(g_cs_house, 0x20, U(g_cs_spot)), Put(g_cs_house, 0x30, U(g_cs_spot_more));
    g_cs_area[0] = 5, CkInt(g_cs_area, 8, 1), Put(g_cs_area, 0x10, U(g_cs_house)), CsList(0x244E0, 1, g_cs_area);
    CsList(0xC0, 0, g_cs_animal), CsList(0xD0, 0, g_cs_animal);
}
static void CsIn() {
    SgIn();
    memset(g_cs_players, 0, sizeof(g_cs_players)), CkInt(g_cs_players, 0x38, 1), Put(g_cs_players, 0x40, U(g_cs_one));
    g_cs_global_was[0] = Rd<void*>(g_img, kCargoManager), g_cs_global_was[1] = Rd<void*>(g_img, 0x623DF40);
    SetGlobal(kCargoManager, g_ck_mgr), SetGlobal(0x623DF40, g_cs_players);
}
static void CsOut() {
    SetGlobal(kCargoManager, g_cs_global_was[0]), SetGlobal(0x623DF40, g_cs_global_was[1]);
    SgOut();
}
static bool CsUnset(const BYTE* place, bool* unset) {
    alignas(32) static BYTE a[0x1E0], b[0x1E0];
    memset(a, 0, sizeof(a)), memset(b, 0xFF, sizeof(b));
    const auto fill = reinterpret_cast<void (*)(BYTE*, const BYTE*)>(g_cargo_gate.record.written ? g_cargo_gate.record.call_original : g_img + kCargoRecord);
    fill(a, place), fill(b, place);
    bool id_set = true;
    for (int i = 0; i < 0x1D0; ++i) unset[i] = a[i] != b[i], id_set = id_set && !(unset[i] && ((i >= 0xD0 && i < 0xD8) || (i >= 0x11C && i < 0x120) || i < 0x40));
    return id_set;
}
static bool g_cs_loose[0x400];
static BYTE g_cs_stack = 0;
__declspec(noinline) static void CsStack() {
    volatile BYTE below[0x4000];
    for (volatile BYTE& b : below) b = g_cs_stack;
}
static bool CsSave(CsFile& f) {
    if (!f.data) f.data = static_cast<BYTE*>(malloc(0x400000));
    g_sg_n = 0, g_sg_calls = 0, g_sg_used = 0, f.ran = false, f.n = f.records = 0;
    CsStack();
    __try {
        reinterpret_cast<void (*)(void*, BYTE*)>(g_img + kCargoWriter)(nullptr, g_sg_stream);
        f.ran = true;
    } __except (g_sg_broke = *GetExceptionInformation()->ExceptionRecord, EXCEPTION_EXECUTE_HANDLER) {
        if (g_sg_broke.ExceptionCode != 0xE0000001) printf("  cargo save: the writer broke off: %08lX at DS2.exe+%llX, address %llX\n", g_sg_broke.ExceptionCode, static_cast<unsigned long long>(static_cast<BYTE*>(g_sg_broke.ExceptionAddress) - g_img), g_sg_broke.ExceptionInformation[1]);
    }
    f.n = g_sg_n < 0x400000 ? g_sg_n : 0x400000;
    memcpy(f.data, g_sg_file, f.n);
    for (size_t i = 0; f.n > 0x1D0 && i < 0x100 && !f.records; ++i)
        if (Rd<uint64_t>(f.data, i + 0xD0) == CsId(0) && Rd<uint64_t>(f.data, i + 0x1D0 + 0xD0) == CsId(1)) f.records = i;
    bool unset[0x1D0];
    for (int p = 0; f.records && p < kCsPlaces; ++p) {
        BYTE* const rec = f.data + f.records + static_cast<size_t>(p) * 0x1D0;
        CsUnset(Rd<uint64_t>(rec, 0xD0) == ~0ull ? g_ck_place[kCsPlaces - 1] : g_ck_place[p], unset);
        for (int i = 0; i < 0x1D0; ++i)
            if (unset[i]) rec[i] = 0;
    }
    const size_t behind = f.records + kCsPlaces * 0x1D4;
    for (size_t i = 0; f.records && i < sizeof(g_cs_loose) && behind + i < f.n; ++i)
        if (g_cs_loose[i]) f.data[behind + i] = 0;
    return f.ran && f.records;
}
static bool CsSame(const CsFile& a, const CsFile& b, const char* what) {
    size_t at = 0;
    while (at < a.n && at < b.n && a.data[at] == b.data[at]) ++at;
    if (a.ran && b.ran && a.records && a.n == b.n && at == a.n) return true;
    printf("  cargo save: %s: %zu and %zu bytes, the same up to %zu (records from %zu: place %zu, at +%zX)\n", what, a.n, b.n, at, a.records, (at - a.records) / 0x1D0, (at - a.records) % 0x1D0);
    return false;
}
static int CsTraces(const CsFile& f, std::initializer_list<uint64_t> ids) {
    int n = 0;
    for (size_t i = 0; i + 8 <= f.n; ++i)
        for (uint64_t id : ids) n += Rd<uint64_t>(f.data, i) == id;
    return n;
}
static uint32_t CsOwner(const CsFile& f, int place) { return Rd<uint32_t>(f.data, f.records + kCsPlaces * 0x1D0 + place * 4); }
static uint64_t CsRecordId(const CsFile& f, int place) { return Rd<uint64_t>(f.data, f.records + place * 0x1D0 + 0xD0); }
static void* g_cs_real = nullptr;
static int g_cs_moment = 0;
static void CsJustNow(BYTE* record, const BYTE* place) {
    if (place == g_ck_place[100] && !g_cs_moment++) CsPiece(100, 7100);
    reinterpret_cast<void (*)(BYTE*, const BYTE*)>(g_cs_real)(record, place);
}

static void CargoSaveRehearsal(BYTE* img) {
    g_img = img;
    CargoGate& g = g_cargo_gate;
    const auto fresh = [&] { GateEmpties(g), g.dead = g.step_dead = 0, g.refused = 0, g.gone = g.worlds = 0, CargoMayBeSaved(); };
    Check(g.on && g.writer.written && g.record.written && img[kCargoWriter] == 0xE9 && img[kCargoRecord] == 0xE9, "cargo save: the game's code is as it was read, and both hooks are in");
    {
        const Detour writer = g.writer, record = g.record;
        CloseCargoGate();
        NearPage page;
        bool off = page.Allocate(img, 0x10000000) && img[kCargoWriter] == 0x48 && img[kCargoRecord] == 0x48;
        for (uint32_t at : {kCargoWriter + 2, 0x11E0B49u, 0x118465Au, 0x1184661u, 0x11846C1u, 0x11846CFu, 0x11E0C1Au, 0x11E0C3Fu, 0x11E0C82u, 0x11E0CE3u, 0x11E0DC3u, 0x11E0EA0u, 0x11E11A4u, 0x11E1C23u}) {
            DWORD old;
            VirtualProtect(img + at, 1, PAGE_EXECUTE_READWRITE, &old), img[at] ^= 1;
            page.used = 0, PrepareCargoGate(page), OpenCargoGate(), off = off && !g.on && !CargoGateReady() && !CargoGateToo(5, 1) && img[kCargoWriter] != 0xE9;
            img[at] ^= 1, VirtualProtect(img + at, 1, old, &old);
        }
        page.used = NearPage::kSize - 64, PrepareCargoGate(page);
        const bool full = !g.on;
        g.writer = writer, g.record = record, g.writer.written = g.record.written = false, g.on = true;
        OpenCargoGate();
        Check(off && full && CargoGateReady() && img[kCargoWriter] == 0xE9 && img[kCargoRecord] == 0xE9, "cargo save: one byte that differs, or no room: no hooks, and no stand-in may be made");
    }
    void (*const log_was)(const char*, ...) = g_log_now;
    g_log_now = NmHear, g_nm_lines = 0;
    CsIn();
    static CsFile plain, hooked, without, with;
    const int his[3] = {5, 12, 39};
    const auto told = [&] { bool ok = true; for (int i : his) ok = CargoGateToo(CsId(i), CsHash(i)) && ok; return ok; };
    const auto traces = [&](const CsFile& f) { return CsTraces(f, {5ull << 41 | 1005, 12ull << 41 | 1012, 39ull << 41 | 1039}); };

    fresh(), CsWorld();
    bool unset[0x1D0];
    const bool sets = CsUnset(g_ck_place[6], unset) && CsUnset(g_ck_place[299], unset);
    g.record.Disable(), g.writer.Disable();
    memset(g_cs_loose, 0, sizeof(g_cs_loose));
    g_cs_stack = 0xFF, CsSave(hooked), g_cs_stack = 0, CsSave(plain);
    const size_t behind = plain.records + kCsPlaces * 0x1D4;
    int loose = 0;
    for (size_t i = 0; i < sizeof(g_cs_loose) && behind + i < plain.n; ++i) g_cs_loose[i] = plain.data[behind + i] == 0 && hooked.data[behind + i] == 0xFF, loose += g_cs_loose[i];
    printf("      (what the game writes behind the owners: %zu bytes, %d of them never set)\n", plain.n - behind, loose);
    const bool bare = CsSave(plain) && loose < 40;
    g.record.Enable(), g.writer.Enable();
    const bool with_hooks = CsSave(hooked);
    Check(sets && bare && with_hooks && plain.n > kCsPlaces * 0x1D4 && CsRecordId(plain, 7) == CsId(7) && CsOwner(plain, 7) == 0x40007, "cargo save: the game's own writer runs here from beginning to end");
    Check(CsSame(plain, hooked, "with the hooks") && g.written == kCsPieces && !g.held_back && !g.leaks && g.calls == 1, "cargo save: with the hooks in and no stand-in it writes, byte for byte, what it writes without them");
    Check(traces(plain) == 3, "cargo save: without the gate the three pieces would be in it");

    CsWorld();
    for (int i : his) CsEmpty(i);
    CsSave(without);
    fresh(), CsWorld();
    const bool ok = told();
    static BYTE before[sizeof(g_ck_place)], before_mgr[sizeof(g_ck_mgr)];
    memcpy(before, g_ck_place, sizeof(before)), memcpy(before_mgr, g_ck_mgr, sizeof(before_mgr));
    CsSave(with);
    Check(ok && CsSame(without, with, "three stand-ins") && !traces(with), "cargo save: three stand-ins in the world: byte for byte what the game writes without them");
    Check(CsRecordId(with, 12) == ~0ull && Rd<uint32_t>(with.data, with.records + 12 * 0x1D0 + 0x11C) == ~0u && !CsOwner(with, 12) && CsOwner(with, 11) == 0x4000B, "cargo save: ...the loader finds empty places there, without an owner, and the pieces beside them as ever");
    Check(g.written == 37 && g.held_back == 3 && g.on_list == 3 && g.had_owner == 3 && !g.leaks && CargoStandIns() == 3, "cargo save: held back and counted");
    Check(!memcmp(before, g_ck_place, sizeof(before)) && !memcmp(before_mgr, g_ck_mgr, sizeof(before_mgr)), "cargo save: afterwards nothing of the game has changed, the owners are back");
    CkInt(g_ck_mgr, 0x50, 0), CsSave(with);
    Check(!traces(with) && !g.leaks && CsRecordId(with, 5) == ~0ull, "cargo save: also when no place is free any more");

    int leaks = 0, quiet = 0;
    const auto named = [&](auto put) {
        fresh(), CsWorld(), told(), CsSave(with), quiet += !g.leaks, CargoMayBeSaved();
        put(), CsSave(with), leaks += g.leaks > 0 && g.leak[0];
    };
    named([] { Put(g_cs_coffin, 0x68, U(g_ck_place[12])), CkInt(g_ck_mgr, 0x24460, 2); });
    named([] { Put(g_cs_cart, 0, U(g_ck_place[12])); });
    named([] { Put(g_cs_off, 0x10, CsId(12)), CkInt(g_ck_mgr, 0x244D0, 2); });
    for (static uint32_t at = 0x24508; at <= 0x24520; at += 8) named([] { Put(g_ck_mgr, at, CsId(12)); });
    named([] { g_cs_in1[1] = CsId(12), CkInt(g_ck_mgr, 0x24528, 2); });
    named([] { g_cs_in2[0] = CsId(12); });
    named([] { g_cs_spot[1] = 12; });
    Check(quiet == 10 && leaks == 10, "cargo save: a stand-in named in one of the game's lists of coffins, carts, gear and other areas is a leak, for each of the ten; a piece of his own there is none");
    int kinds = 0;
    for (uint32_t at : {0xC0u, 0xD0u}) {
        fresh(), CsWorld(), told();
        g_cs_animal[0] = g_ck_place[3], CsList(at, 1, g_cs_animal), kinds += !GateNames(g_ck_mgr);
        g_cs_animal[1] = g_ck_place[12], CsList(at, 2, g_cs_animal), kinds += GateNames(g_ck_mgr) && g.leaks == 1;
    }
    Check(kinds == 4, "cargo save: ...and the same for body bags and animals");

    static int late;
    const auto comes = [&](int owner) {
        fresh(), CsWorld(), told();
        late = owner;
        g_sg_at = [](int n) { if (n == 60) CkInt(CsPiece(200, 7200), 0x120, late), CargoGateToo(CsId(200), CsHash(200)); };
        CsSave(with), g_sg_at = nullptr;
        return CsRecordId(with, 200) == ~0ull;
    };
    const bool clean = comes(0) && !g.leaks && g.held_back == 4 && !CsTraces(with, {200ull << 41 | 7200});
    const bool owned = comes(0x55) && g.leaks > 0;
    Check(clean && owned, "cargo save: one that comes while the game writes is left out too; if its owner may have been written, that is a leak");
    fresh(), CsWorld(), told();
    CargoGateToo(100ull << 41 | 7100, 0x1000), g_cs_real = g.record.call_original, g_cs_moment = 0, g.record.call_original = reinterpret_cast<void*>(&CsJustNow);
    CsSave(with), g.record.call_original = g_cs_real;
    Check(g_cs_moment > 0 && CsRecordId(with, 100) == ~0ull && !CsTraces(with, {100ull << 41 | 7100}), "cargo save: also when it comes into its place in the very moment the place is written");

    fresh(), CsWorld();
    CargoGateToo(CsId(12), CsHash(12) + 1), CsSave(with);
    Check(g.leaks == 1 && strstr(g.leak, "another item"), "cargo save: a place with a stand-in's id that holds another item: the whole save is not to be trusted");

    fresh(), CsWorld();
    const bool nonsense = !CargoGateToo(0, 1) && !CargoGateToo(~0ull, 1) && !CargoGateToo(static_cast<uint64_t>(kCsPlaces) << 41 | 1, 1) && g.refused == 3 && !CargoStandIns();
    CkInt(g_ck_mgr, 0x50, 0);
    const bool no_blank = !CargoGateToo(CsId(12), CsHash(12));
    CkInt(g_ck_mgr, 0x50, 1), g_ck_free[0] = 7;
    const bool not_empty = !CargoGateToo(CsId(12), CsHash(12)) && !CargoStandIns();
    CsWorld();
    Check(nonsense && no_blank && not_empty && told() && told() && CargoStandIns() == 3, "cargo save: no id, no such place, or no empty place to show the game: that stand-in may not be; the same one twice counts once");
    const uint64_t waits = 150ull << 41 | 7150, id12 = CsId(12);
    CargoGateToo(waits, 0x1000), CargoGateStep(g, false);
    const bool waiting = CargoStandIns() == 4 && !CargoGateForget(id12) && CargoGateForget(waits) && !CargoGateForget(waits) && CargoStandIns() == 3;
    g_ck_place[12][0x83] = 3, CargoGateStep(g, false);
    const bool deleting = GateHolds(id12);
    CsEmpty(12), CargoGateStep(g, false);
    const bool went = !GateHolds(id12) && CargoStandIns() == 2 && g.gone == 1;
    CsPiece(12, 8012), CsSave(with);
    Check(waiting && deleting && went && CsRecordId(with, 12) == (12ull << 41 | 8012) && g.held_back == 2 && !g.leaks, "cargo save: known until its id has left its place, not a step less; then the place holds a piece of his own again, and that is saved");
    Put(g_ck_mgr, 0x242C0, 4000), CargoGateStep(g, false);
    const bool other_world = !CargoStandIns() && g.worlds == 1;
    CsSave(with);
    const bool his_again = CsRecordId(with, 5) == CsId(5) && CsRecordId(with, 39) == CsId(39) && CsOwner(with, 5) == 0x40005;
    told(), CargoGateStep(g, true);
    Check(other_world && his_again && !CargoStandIns(), "cargo save: another world is loaded, or the title comes: the same ids are pieces of his own there, and they are saved");

    bool safe = true;
    static int break_at;
    for (int at : {0, 5, 100, 400, 640}) {
        fresh(), CsWorld(), told(), break_at = at;
        memcpy(before, g_ck_place, sizeof(before));
        g_sg_at = [](int n) { if (n == break_at) RaiseException(0xE0000001, 0, 0, nullptr); };
        const bool broke = !CsSave(with);
        g_sg_at = nullptr;
        safe = safe && broke && !memcmp(before, g_ck_place, sizeof(before)) && !g.writing && CsSave(with) && CsSame(without, with, "after it broke off");
    }
    Check(safe && !g.dead, "cargo save: the writer breaks off, wherever: the owners are back, and the next save goes well");
    fresh(), CsWorld(), told();
    g_sg_at = [](int n) { if (n == 60) CkInt(g_ck_place[12], 0x120, 0x99); };
    CsSave(with), g_sg_at = nullptr;
    Check(Rd<int>(g_ck_place[12], 0x120) == 0x99 && Rd<int>(g_ck_place[5], 0x120) == 0x40005 && g.leaks, "cargo save: an owner the game gives meanwhile stays, and the save is not to be trusted");

    const double lay[3] = {70, 80, 9.5};
    const float turned[9] = {0, 1, 0, -1, 0, 0, 0, 0, 1};
    fresh(), CsWorld();
    CkInSlot(6, -1, 0), Put(g_ck_place[6], 0xA0, 0), g_ck_place[6][0x83] = 1, memcpy(g_ck_place[6] + 0x40, lay, 24), memcpy(g_ck_place[6] + 0x58, turned, 36);
    CsSave(without);
    CsWorld(), CkInSlot(6, 5, kReservedSlot), g_ck_place[6][0x83] = 2;
    memcpy(g_ck_place[6] + 0x40, lay + 1, 16);
    ParkNote(3, CsId(6), lay, turned);
    static BYTE park_before[sizeof(g_ck_place)];
    memcpy(park_before, g_ck_place, sizeof(park_before)), CsSave(with);
    Check(CargoParked() == 1 && g.park_written == 1 && CsSame(without, with, "a parked piece") && CsRecordId(with, 6) == CsId(6) && CsOwner(with, 6) == CsOwner(without, 6) && !memcmp(park_before, g_ck_place, sizeof(park_before)) && !g.leaks,
          "cargo save: a piece that is parked for the other player is written as lying where it lay last, and stays parked");
    ParkNote(3, 0, nullptr, nullptr), CsSave(hooked);
    Check(!CargoParked() && g.park_written == 1, "cargo save: ...only as long as it is noted as parked");
    g.park_written = 0;

    fresh(), CsWorld(), told();
    Put(g_ck_place[12], 0x38, 0x10);
    CsSave(with);
    const bool still_blank = with.ran && CsRecordId(with, 12) == ~0ull && CsRecordId(with, 13) == CsId(13);
    Check(still_blank && g.dead && g.leaks && !CargoGateReady() && !CargoGateToo(77, 1) && !CargoMayBeSaved(), "cargo save: a fault of its own: a leak, still not one byte of the stand-in, no more of them, and no save while they are there");
    for (int i : his) CsEmpty(i);
    g_nm_lines = 0, LogCargoGate();
    CargoGateStep(), CargoGateStep();
    const bool waits_seen = CargoStandIns() == 3;
    CsWorld(), CargoGateStep();
    for (int i : his) CsEmpty(i);
    CargoGateStep();
    Check(waits_seen && !CargoStandIns() && CargoMayBeSaved() && NmSaid("OFF AFTER A FAULT") == 1, "cargo save: ...when they have gone he can save again, and the log says it");

    fresh(), CsWorld(), told(), CsSave(with), g_nm_lines = 0, LogCargoGate();
    Check(NmSaid("cargo save: pieces written 37, stand-ins held back 3, on the list at that time 3") == 1 && !NmSaid("OFF"), "cargo save: one line of the log says what was written");
    fresh(), CsOut();
    g.ever_calls = g.ever_held = g.ever_leaks = 0, g.calls = 0, g.written = g.held_back = g.on_list = g.had_owner = 0;
    g_log_now = log_was;
}
