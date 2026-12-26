#pragma once

namespace ds2coop {

constexpr uint32_t kCargoWriter = 0x11E0B10;
constexpr uint32_t kCargoRecord = 0x1184650;
constexpr int kGateOwners = 1024;

struct GateHeld {
    volatile LONG64 id;
    volatile uint32_t hash;
    bool seen;
};
struct GateOwner { BYTE* piece; uint64_t id; LONG owner; };
struct GatePark {
    volatile LONG64 id;
    double place[3];
    float turn[9];
    bool waits;
};
constexpr int kParkDrops = 64, kAsides = 64, kUseds = 64, kParks = kParkDrops + kAsides + kUseds;
struct CargoGate {
    Detour writer, record;
    bool on = false, no_room = false, blank_ok = false;
    volatile LONG dead = 0, step_dead = 0;
    GateHeld* held = nullptr;
    volatile LONG count = 0;
    GatePark park[kParks] = {};
    volatile LONG parks = 0, park_most = 0;
    volatile LONG64 park_written = 0;
    const BYTE* manager = nullptr;
    int64_t given = 0;
    alignas(16) BYTE blank[kPlaceBytes] = {};
    SRWLOCK run = SRWLOCK_INIT;
    volatile bool writing = false;
    GateOwner owner[kGateOwners] = {};
    int owners = 0;
    volatile LONG calls = 0, leaks = 0;
    volatile LONG written = 0, held_back = 0, on_list = 0, had_owner = 0;
    double ms = 0;
    const char* volatile leak = "";
    volatile LONG ever_leaks = 0, ever_held = 0, ever_calls = 0;
    LONG refused = 0, worlds = 0, gone = 0;
};
inline CargoGate g_cargo_gate;

inline bool CargoGateReady() { return g_cargo_gate.on && !g_cargo_gate.dead && g_cargo_gate.held; }
inline int CargoStandIns() { return g_cargo_gate.count; }
inline LONG CargoLeaks() { return g_cargo_gate.leaks; }
inline int GatePlace(uint64_t id) { return static_cast<int>(id >> 41 & 0x7FFF); }
inline bool GateHolds(uint64_t id) { return id && id != ~0ull && g_cargo_gate.held && static_cast<uint64_t>(g_cargo_gate.held[GatePlace(id)].id) == id; }
inline int CargoParked() {
    int n = 0;
    for (const GatePark& k : g_cargo_gate.park) n += k.id != 0 && k.waits;
    return n;
}
inline void ParkNote(int i, uint64_t id, const double* place, const float* turn, bool waits = true) {
    GatePark& k = g_cargo_gate.park[i];
    if (InterlockedExchange64(&k.id, 0)) InterlockedDecrement(&g_cargo_gate.parks);
    if (!id) return;
    memcpy(k.place, place, 24), memcpy(k.turn, turn, 36), k.waits = waits;
    InterlockedExchange64(&k.id, static_cast<LONG64>(id)), InterlockedIncrement(&g_cargo_gate.parks);
    if (g_cargo_gate.parks > g_cargo_gate.park_most) g_cargo_gate.park_most = g_cargo_gate.parks;
}
inline bool GateAsLying(const BYTE* place, BYTE* copy) {
    const uint64_t id = Rd<uint64_t>(place, 0x18);
    for (const GatePark& k : g_cargo_gate.park) {
        if (!id || static_cast<uint64_t>(k.id) != id) continue;
        memcpy(copy, place, 0x118), memset(copy + 0x118, 0, kPlaceBytes - 0x118);
        memset(copy + 0x98, 0, 16), copy[0x83] = 1;
        memcpy(copy + 0x40, k.place, 24), memcpy(copy + 0x58, k.turn, 36);
        return true;
    }
    return false;
}
inline void GateLeak(const char* what) { g_cargo_gate.leak = what, InterlockedIncrement(&g_cargo_gate.leaks), InterlockedIncrement(&g_cargo_gate.ever_leaks); }
inline const BYTE* PlaceAt(const BYTE* m, int i) {
    const BYTE* const places = m ? Rd<const BYTE*>(m, 0x38) : nullptr;
    return places && i >= 0 && i < Rd<int>(m, 0x30) && i < kPlacesMost ? places + static_cast<size_t>(i) * kPlaceBytes : nullptr;
}
inline bool GateBlank(CargoGate& g, const BYTE* m) {
    if (g.blank_ok) return true;
    const int* const free = Rd<const int*>(m, 0x58);
    for (int i = free ? Rd<int>(m, 0x50) - 1 : -1, tries = 64; i >= 0 && tries; --i, --tries) {
        const BYTE* const p = PlaceAt(m, free[i]);
        if (!p || Rd<uint64_t>(p, 0x18) != ~0ull || Rd<uint64_t>(p, 0x28) || Rd<uint64_t>(p, 0x30) || Rd<void*>(p, 0x38) || Rd<void*>(p, 0x98) || Rd<void*>(p, 0xD0)) continue;
        memcpy(g.blank, p, kPlaceBytes), memset(g.blank + 0x118, 0, kPlaceBytes - 0x118);
        return g.blank_ok = true;
    }
    return false;
}
inline void GateEmpties(CargoGate& g) {
    if (g.held) memset(static_cast<void*>(g.held), 0, sizeof(GateHeld) * kPlacesMost);
    InterlockedExchange(&g.count, 0), g.manager = nullptr, g.given = 0, g.blank_ok = false;
}
inline bool GateWorld(CargoGate& g) {
    const BYTE* const m = Global(kCargoManager);
    const int64_t given = m ? Rd<int64_t>(m, 0x242C0) : 0;
    if (m && (m != g.manager || given < g.given)) g.worlds += g.count != 0, GateEmpties(g), g.manager = m;
    g.given = given;
    return m != nullptr;
}
inline bool CargoGateToo(uint64_t id, uint32_t hash) {
    CargoGate& g = g_cargo_gate;
    bool ok = false;
    if (CargoGateReady() && id && id != ~0ull)
        Guarded(&g.dead, "the save gate of cargo", [&] {
            if (!GateWorld(g) || !PlaceAt(g.manager, GatePlace(id)) || !GateBlank(g, g.manager)) return;
            GateHeld& h = g.held[GatePlace(id)];
            if (!h.id) InterlockedIncrement(&g.count);
            h.hash = hash, h.seen = false;
            InterlockedExchange64(&h.id, static_cast<LONG64>(id));
            ok = true;
        });
    g.refused += !ok;
    return ok;
}
inline bool CargoGateForget(uint64_t id) {
    CargoGate& g = g_cargo_gate;
    if (!GateHolds(id)) return false;
    const BYTE* const p = PlaceAt(Global(kCargoManager), GatePlace(id));
    if (p && Rd<uint64_t>(p, 0x18) == id) return false;
    InterlockedExchange64(&g.held[GatePlace(id)].id, 0), InterlockedDecrement(&g.count);
    return true;
}
inline void CargoGateStep(CargoGate& g, bool title) {
    if (title) return GateEmpties(g);
    if (!g.count || !GateWorld(g)) return;
    for (int i = 0, left = g.count; i < kPlacesMost && left > 0; ++i) {
        GateHeld& h = g.held[i];
        if (!h.id) continue;
        --left;
        const BYTE* const p = PlaceAt(g.manager, i);
        const bool there = p && Rd<uint64_t>(p, 0x18) == static_cast<uint64_t>(h.id);
        if (there) h.seen = true;
        else if (h.seen) InterlockedExchange64(&h.id, 0), InterlockedDecrement(&g.count), ++g.gone;
    }
}
inline void CargoGateStep() {
    if (g_cargo_gate.on) Guarded(&g_cargo_gate.step_dead, "the list of stand-ins", [&] { CargoGateStep(g_cargo_gate, g_echo.on_title); });
}
inline bool CargoMayBeSaved() {
    CargoGate& g = g_cargo_gate;
    g.calls = g.leaks = 0, g.written = g.held_back = g.on_list = g.had_owner = 0, g.leak = "";
    return (!g.count && !g.parks) || CargoGateReady();
}
inline bool CargoPassedBy() { return (g_cargo_gate.count || g_cargo_gate.parks) && !g_cargo_gate.calls; }

inline bool GateNames(const BYTE* m) {
    const char* where = nullptr;
    const auto id = [&](uint64_t x, const char* what) { if (GateHolds(x)) where = what; };
    const auto piece = [&](const BYTE* p, const char* what) { if (p) id(Rd<uint64_t>(p, 0x18), what); };
    const auto list = [&](uint32_t at, size_t each, auto f) {
        const BYTE* const e = Rd<const BYTE*>(m, at + 8);
        for (int i = 0, n = e ? Rd<int>(m, at) : 0; i < n; ++i) f(e + i * each);
    };
    list(0x24460, 0x68, [&](const BYTE* e) { piece(Rd<const BYTE*>(e, 0), "a coffin"); });
    list(0x24488, 0x28, [&](const BYTE* e) { piece(Rd<const BYTE*>(e, 0), "a cart"); });
    list(0xD0, 8, [&](const BYTE* e) { piece(Rd<const BYTE*>(e, 0), "an animal"); });
    list(0xC0, 8, [&](const BYTE* e) { piece(Rd<const BYTE*>(e, 0), "a body bag"); });
    list(0x244D0, 0x10, [&](const BYTE* e) { id(Rd<uint64_t>(e, 0), "gear taken off him"); });
    for (uint32_t at = 0x24508; at <= 0x24520; at += 8) id(Rd<uint64_t>(m, at), "the coffin he rides");
    list(0x24528, 8, [&](const BYTE* e) { id(Rd<uint64_t>(e, 0), "in the coffin he rides"); });
    list(0x24538, 8, [&](const BYTE* e) { id(Rd<uint64_t>(e, 0), "in the coffin he rides"); });
    list(0x244E0, 0x18, [&](const BYTE* area) {
        const BYTE* const b = Rd<const BYTE*>(area, 0x10);
        for (int i = 0, n = b ? Rd<int>(area, 8) : 0; i < n; ++i) {
            const int* const place = Rd<const int*>(b + i * 0x38, 0x20);
            for (int k = 0, c = place ? Rd<int>(b + i * 0x38, 8) : 0; k < c; ++k) piece(PlaceAt(m, place[k]), "in a building of another area");
        }
    });
    if (where) GateLeak(where);
    return where != nullptr;
}
inline void GateOwners(CargoGate& g, const BYTE* m, bool out) {
    if (out) g.owners = 0;
    for (int i = 0, left = g.count; i < kPlacesMost && left > 0; ++i) {
        const uint64_t id = static_cast<uint64_t>(g.held[i].id);
        if (!id) continue;
        --left;
        BYTE* const p = const_cast<BYTE*>(PlaceAt(m, i));
        if (!p || Rd<uint64_t>(p, 0x18) != id || !Rd<LONG>(p, 0x120)) continue;
        if (!out || g.owners == kGateOwners) { GateLeak("the owner of a stand-in"); continue; }
        g.owner[g.owners++] = {p, id, InterlockedExchange(reinterpret_cast<volatile LONG*>(p + 0x120), 0)};
        InterlockedIncrement(&g.had_owner);
    }
}
inline void GatePutBack(CargoGate& g) {
    while (g.owners) {
        const GateOwner& o = g.owner[--g.owners];
        if (Rd<uint64_t>(o.piece, 0x18) == o.id) InterlockedCompareExchange(reinterpret_cast<volatile LONG*>(o.piece + 0x120), o.owner, 0);
    }
}
template <class F>
inline void GateTry(F f) {
    volatile LONG broke = 0;
    Guarded(&broke, "the save gate of cargo", f);
    if (broke) InterlockedExchange(&g_cargo_gate.dead, 1), GateLeak("a fault");
}
inline void CargoWriterHook(void* unused, BYTE* stream) {
    CargoGate& g = g_cargo_gate;
    AcquireSRWLockExclusive(&g.run);
    const LONG64 t0 = Now();
    const bool any = g.count != 0;
    InterlockedExchange(&g.written, 0), InterlockedExchange(&g.held_back, 0), InterlockedExchange(&g.had_owner, 0), InterlockedExchange(&g.on_list, g.count);
    g.writing = true;
    LONG64 mine = 0;
    if (any && g.dead) GateLeak("the gate is off");
    if (any) GateTry([&] { if (const BYTE* const m = Global(kCargoManager)) GateOwners(g, m, true), GateNames(m); });
    __try {
        mine = Now() - t0;
        reinterpret_cast<void (*)(void*, BYTE*)>(g.writer.call_original)(unused, stream);
    } __finally {
        const LONG64 t1 = Now();
        if (g.count) GateTry([&] { if (const BYTE* const m = Global(kCargoManager)) GateOwners(g, m, false), GateNames(m); });
        GateTry([&] { GatePutBack(g); });
        g.owners = 0, g.writing = false;
        g.ms = static_cast<double>(mine + Now() - t1) * 1000 / static_cast<double>(g_echo.freq);
        InterlockedIncrement(&g.calls), InterlockedIncrement(&g.ever_calls);
        ReleaseSRWLockExclusive(&g.run);
    }
}
inline void CargoRecordHook(BYTE* record, const BYTE* place) {
    CargoGate& g = g_cargo_gate;
    const auto put = [&](const BYTE* p) { reinterpret_cast<void (*)(BYTE*, const BYTE*)>(g.record.call_original)(record, p); };
    bool out = false;
    if (g.count) {
        const uint64_t id = Rd<uint64_t>(place, 0x18);
        if (GateHolds(id)) GateTry([&] {
            const BYTE* const what = Rd<const BYTE*>(place, 0x38);
            if (what && Rd<uint32_t>(what, 0x44) != g.held[GatePlace(id)].hash) GateLeak("a place with a stand-in's id holds another item");
            out = true;
        }), out = true;
    }
    alignas(16) BYTE lying[kPlaceBytes];
    bool parked = false;
    if (!out && g.parks) GateTry([&] { parked = GateAsLying(place, lying); });
    if (parked) InterlockedIncrement64(&g.park_written);
    put(out ? g.blank : parked ? lying : place);
    if (g.count && GateHolds(Rd<uint64_t>(record, 0xD0))) put(g.blank), out = true;
    if (out && Rd<uint64_t>(record, 0xD0) != ~0ull) GateLeak("a record that is not empty");
    if (out) InterlockedIncrement(&g.held_back), InterlockedIncrement(&g.ever_held);
    else if (Rd<uint64_t>(record, 0xD0) != ~0ull) InterlockedIncrement(&g.written);
}
inline void PrepareCargoGate(NearPage& page) {
    static const struct { uint32_t at; BYTE n, bytes[20]; } known[] = {
        {kCargoWriter, 15, {0x48, 0x89, 0x5C, 0x24, 0x08, 0x48, 0x89, 0x74, 0x24, 0x18, 0x48, 0x89, 0x7C, 0x24, 0x20}},
        {0x11E0B48, 3, {0x48, 0x8B, 0xFA}},
        {kCargoRecord, 15, {0x48, 0x89, 0x5C, 0x24, 0x08, 0x48, 0x89, 0x74, 0x24, 0x10, 0x57, 0x48, 0x83, 0xEC, 0x60}},
        {0x118465F, 13, {0x48, 0x8D, 0xB2, 0x28, 0x01, 0x00, 0x00, 0x48, 0x8B, 0xD9, 0x48, 0x8B, 0xCE}},
        {0x11846BE, 4, {0x48, 0x8B, 0x47, 0x18}},
        {0x11846CC, 7, {0x48, 0x89, 0x83, 0xD0, 0x00, 0x00, 0x00}},
        {0x11E0C17, 7, {0x48, 0x69, 0xD0, 0x60, 0x01, 0x00, 0x00}},
        {0x11E0C3E, 5, {0xE8, 0x0D, 0x3A, 0xFA, 0xFF}},
        {0x11E0C7F, 7, {0x8B, 0x8C, 0x03, 0x20, 0x01, 0x00, 0x00}},
        {0x11E0CE0, 7, {0x49, 0x8B, 0x97, 0x68, 0x44, 0x02, 0x00}},
        {0x11E0DC0, 7, {0x49, 0x8B, 0x8F, 0x90, 0x44, 0x02, 0x00}},
        {0x11E0E9D, 7, {0x49, 0x8B, 0x9F, 0xD8, 0x44, 0x02, 0x00}},
        {0x11E11A1, 4, {0x48, 0x8B, 0x46, 0x20}},
        {0x11E1C1E, 6, {0x49, 0x83, 0x7C, 0x0E, 0x18, 0xFF}},
    };
    CargoGate& g = g_cargo_gate;
    bool same = true;
    for (const auto& k : known) same = same && !memcmp(g_echo.base + k.at, k.bytes, k.n);
    if (!g.held) g.held = static_cast<GateHeld*>(VirtualAlloc(nullptr, sizeof(GateHeld) * kPlacesMost, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
    g.on = same && g.held && g.writer.Prepare(page, g_echo.base + kCargoWriter, reinterpret_cast<const void*>(&CargoWriterHook), 5) &&
           g.record.Prepare(page, g_echo.base + kCargoRecord, reinterpret_cast<const void*>(&CargoRecordHook), 5);
}
inline void CloseCargoGate() { g_cargo_gate.on = false, g_cargo_gate.record.Disable(), g_cargo_gate.writer.Disable(); }
inline void OpenCargoGate() {
    if (!g_cargo_gate.on || (g_cargo_gate.record.Enable() && g_cargo_gate.writer.Enable())) return;
    CloseCargoGate(), g_cargo_gate.no_room = true;
}
inline void LogCargoGate() {
    const CargoGate& g = g_cargo_gate;
    g_log_now("cargo save%s%s: pieces written %ld, stand-ins held back %ld, on the list at that time %ld, with an owner %ld, in %.2f ms | times written %ld, held back ever %ld, COULD NOT BE LEFT OUT %ld%s%s | parked now %ld (most %ld), written as lying %lld | stand-ins now %ld, gone %ld, not allowed %ld, let go with another world %ld",
              g.on ? "" : g.no_room ? " (OFF, NO ROOM FOR ITS HOOKS: no stand-ins)" : " (OFF, DIFFERENT CODE: no stand-ins)", g.dead ? " (OFF AFTER A FAULT: no more stand-ins)" : "", g.written, g.held_back, g.on_list, g.had_owner, g.ms,
              g.ever_calls, g.ever_held, g.ever_leaks, g.leak[0] ? ", the last: " : "", g.leak, g.parks, g.park_most, g.park_written, g.count, g.gone, g.refused, g.worlds);
}

}
