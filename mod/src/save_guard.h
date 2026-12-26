#pragma once

namespace ds2coop {

constexpr uint32_t kBuildWriter = 0x125BEE0;
constexpr uint32_t kWriteSets = 0x12703F0;
constexpr uint32_t kFillPart = 0x1290E60;
constexpr uint32_t kDisasters = 0x623EAD0;
constexpr uint32_t kListOut = 0x1253820;
constexpr uint32_t kListIn = 0x1253600;
constexpr uint32_t kTowers = 0x623EAF8;
constexpr uint32_t kPlacesKept = 0x623E380;
constexpr int kGuardRoom = 2048, kGuardEntries = 256, kGuardKeys = 256, kGuardInner = 4096;

struct GuardNumber { int number; LONG64 at; };
struct GuardMark { int number; BYTE* building; };
struct GuardEntry { BYTE key[0x18]; int age, number; };
struct SaveGuard {
    Detour writer, sets, part;
    bool on = false;
    volatile LONG dead = 0;
    SRWLOCK lock = SRWLOCK_INIT;
    int numbers = 0;
    GuardNumber number[kGuardRoom] = {};
    volatile LONG no_room = 0;
    const BYTE* manager = nullptr;
    int given = 0;
    SRWLOCK run = SRWLOCK_INIT;
    volatile DWORD thread = 0;
    int copies = 0, marks = 0, entries = 0;
    int copy[kGuardRoom] = {};
    GuardMark mark[kGuardRoom] = {};
    GuardEntry entry[kGuardEntries] = {};
    uint64_t tower = 0;
    BYTE keys[kGuardKeys * 0x30] = {};
    int inner[kGuardInner * 2] = {};
    volatile LONG calls = 0, leaks = 0;
    volatile LONG late = 0;
    int left_out = 0, parts = 0, named = 0, still_marked = 0;
    double ms = 0;
    int places = -1, places_with = -1;
};
inline SaveGuard g_guard;

inline bool GuardReady() { return g_guard.on && !g_guard.dead; }
inline int GuardPlace(int number) {
    int from = 0, to = g_guard.numbers;
    while (from < to) {
        const int mid = (from + to) / 2;
        g_guard.number[mid].number < number ? from = mid + 1 : to = mid;
    }
    return from;
}
inline bool GuardToo(int number) {
    if (number <= 0) return false;
    SaveGuard& g = g_guard;
    AcquireSRWLockExclusive(&g.lock);
    const int at = GuardPlace(number);
    const bool known = at < g.numbers && g.number[at].number == number, room = known || g.numbers < kGuardRoom;
    if (!known && room) {
        memmove(g.number + at + 1, g.number + at, static_cast<size_t>(g.numbers - at) * sizeof(GuardNumber));
        g.number[at] = {number, Now()}, ++g.numbers;
    }
    ReleaseSRWLockExclusive(&g.lock);
    if (!room) InterlockedIncrement(&g.no_room);
    return room;
}
inline void GuardNumbers() {
    SaveGuard& g = g_guard;
    BYTE* const m = Global(kBuildings);
    if (!m) return;
    const int given = Rd<int>(m, 0xB0);
    if (m != g.manager || given < g.given) {
        AcquireSRWLockExclusive(&g.lock);
        g.numbers = 0, g.no_room = 0;
        ReleaseSRWLockExclusive(&g.lock);
        g.manager = m;
    }
    g.given = given;
    if (g.numbers > kGuardRoom * 3 / 4 || g.no_room) {
        for (int i = g.numbers - 1; i >= 0; --i) {
            const GuardNumber n = g.number[i];
            if (Now() - n.at < g_echo.freq * 60 || Call<BYTE*>(kBuildFind, m, n.number)) continue;
            AcquireSRWLockExclusive(&g.lock);
            const int at = GuardPlace(n.number);
            memmove(g.number + at, g.number + at + 1, static_cast<size_t>(--g.numbers - at) * sizeof(GuardNumber));
            ReleaseSRWLockExclusive(&g.lock);
        }
        g.no_room = 0;
    }
    if (g_builds.manager != m || given < g_builds.given) return;
    for (const Build& e : g_builds.his)
        if (e.number_here) GuardToo(e.number_here);
    for (const BuildGone& e : g_builds.gone)
        if (e.number) GuardToo(e.number);
    for (int i = 0; i < g_standing.lefts; ++i) GuardToo(g_standing.left[i]);
}
inline void GuardStep(bool world) {
    if (g_echo.on_title) {
        AcquireSRWLockExclusive(&g_guard.lock);
        g_guard.numbers = 0, g_guard.no_room = 0;
        ReleaseSRWLockExclusive(&g_guard.lock);
        g_guard.manager = nullptr;
        return;
    }
    static LONG64 looked = 0;
    if (Now() - looked < g_echo.freq / 2) return;
    looked = Now();
    Guarded(&g_guard.dead, "the save guard", [&] {
        GuardNumbers();
        const BYTE* const p = world ? Global(kPlacesKept) : nullptr;
        if (p) (g_body.entity ? g_guard.places_with : g_guard.places) = Rd<int>(p, 0x18);
    });
}

inline bool GuardNames(int number) {
    int from = 0, to = g_guard.copies;
    while (from < to) {
        const int mid = (from + to) / 2;
        g_guard.copy[mid] < number ? from = mid + 1 : to = mid;
    }
    return from < g_guard.copies && g_guard.copy[from] == number;
}
inline void GuardCopy(SaveGuard& g) {
    AcquireSRWLockShared(&g.lock);
    g.copies = g.numbers;
    for (int i = 0; i < g.copies; ++i) g.copy[i] = g.number[i].number;
    ReleaseSRWLockShared(&g.lock);
}
template <class F>
inline bool GuardTry(F f) {
    volatile LONG broke = 0;
    Guarded(&broke, "the save guard", f);
    if (!broke) return true;
    InterlockedExchange(&g_guard.dead, 1), InterlockedIncrement(&g_guard.leaks);
    return false;
}
template <class F>
inline void Locked(void* lock, F f) {
    auto* const l = static_cast<SRWLOCK*>(lock);
    AcquireSRWLockExclusive(l);
    __try {
        f();
    } __finally {
        ReleaseSRWLockExclusive(l);
    }
}
template <class F>
inline void ListedOfHis(BYTE* d, F f) {
    Locked(d + 0xB0, [&] {
        BYTE* const all = Rd<BYTE*>(d, 0xA0);
        const int room = Rd<int>(d, 0xAC);
        for (int i = 0; all && i < room; ++i) {
            BYTE* const e = all + static_cast<size_t>(i) * 0x38;
            if (!Rd<uint32_t>(e, 0x30)) continue;
            const BYTE* const list = Rd<const BYTE*>(e, 0x28);
            for (int k = 0; list && k < Rd<int>(e, 0x20); ++k)
                if (GuardNames(Rd<int>(list, static_cast<size_t>(k) * 4))) f(e, Rd<int>(list, static_cast<size_t>(k) * 4));
        }
    });
}
inline void GuardHides(SaveGuard& g, BYTE* m) {
    GuardCopy(g);
    if (g.no_room) InterlockedIncrement(&g.leaks);
    BYTE* const t = Global(kTowers);
    const uint64_t tower = t ? Rd<uint64_t>(t, 0x10) : ~0ull;
    int kept = 0;
    bool his_tower = false;
    for (int i = 0; i < g.copies; ++i) {
        const int number = g.copy[i];
        BYTE* const o = Call<BYTE*>(kBuildFind, m, number);
        if (o && o[0x30] != 2) continue;
        g.copy[kept++] = number;
        if (!o) continue;
        Locked(o + 0x380, [&] {
            if (o[0x3CC]) return;
            g.mark[g.marks++] = {number, o};
            o[0x3CC] = 1;
        });
        his_tower = his_tower || (tower != ~0ull && Rd<uint64_t>(o, 0x68) == tower);
    }
    g.copies = kept;
    g.left_out = g.marks;
    if (!kept) return;
    if (BYTE* const d = Global(kDisasters)) {
        ListedOfHis(d, [&](const BYTE* e, int number) {
            if (g.entries == kGuardEntries) return void(InterlockedIncrement(&g.leaks));
            GuardEntry& x = g.entry[g.entries++];
            memcpy(x.key, e, 0x18), x.age = Rd<int>(e, 0x18), x.number = number;
        });
        for (int i = 0; i < g.entries; ++i) Call<void>(kListOut, nullptr, &g.entry[i].number);
        g.named += g.entries;
    }
    if (his_tower)
        Locked(t + 0x30, [&] {
            const uint64_t none = ~0ull;
            if (Rd<uint64_t>(t, 0x10) == tower) memcpy(t + 0x10, &none, 8), g.tower = tower, ++g.named;
        });
}
inline void GuardChecks(SaveGuard& g, BYTE* m) {
    if (BYTE* const d = Global(kDisasters)) ListedOfHis(d, [&](const BYTE*, int) { InterlockedIncrement(&g.leaks), InterlockedIncrement(&g.late); });
    GuardCopy(g);
    for (int i = 0; i < g.copies; ++i) {
        const BYTE* const o = Call<BYTE*>(kBuildFind, m, g.copy[i]);
        if (o && o[0x30] == 2 && !o[0x3CC]) InterlockedIncrement(&g.leaks), InterlockedIncrement(&g.late);
    }
}
inline void GuardUnmarks(SaveGuard& g, BYTE* m) {
    while (g.marks) {
        const GuardMark x = g.mark[--g.marks];
        if (Call<BYTE*>(kBuildFind, m, x.number) != x.building) continue;
        Locked(x.building + 0x380, [&] { x.building[0x3CC] = 0; });
    }
}
inline void GuardPutsBack(SaveGuard& g, BYTE* m) {
    if (g.tower) {
        BYTE* const t = Global(kTowers);
        Locked(t + 0x30, [&] {
            if (Rd<uint64_t>(t, 0x10) == ~0ull) memcpy(t + 0x10, &g.tower, 8);
        });
        g.tower = 0;
    }
    BYTE* const d = Global(kDisasters);
    while (d && g.entries) {
        GuardEntry& x = g.entry[--g.entries];
        if (!Call<BYTE*>(kBuildFind, m, x.number)) continue;
        Call<void>(kListIn, nullptr, static_cast<BYTE*>(x.key), &x.number);
        Locked(d + 0xB0, [&] {
            BYTE* const all = Rd<BYTE*>(d, 0xA0);
            for (int i = 0; all && i < Rd<int>(d, 0xAC); ++i) {
                BYTE* const e = all + static_cast<size_t>(i) * 0x38;
                if (Rd<uint32_t>(e, 0x30) && !memcmp(e + 4, x.key + 4, 0x14)) memcpy(e + 0x18, &x.age, 4);
            }
        });
    }
}
inline void ShipWriter(bool begins);
inline void BuildWriterHook(void* self, BYTE* stream) {
    SaveGuard& g = g_guard;
    const auto write = reinterpret_cast<void (*)(void*, BYTE*)>(g.writer.call_original);
    BYTE* const m = Global(kBuildings);
    if (g.dead && m) return ShipWriter(true), write(self, stream), ShipWriter(false);
    if (g.dead || !m) return write(self, stream);
    AcquireSRWLockExclusive(&g.run);
    const LONG64 t0 = Now();
    LONG64 took = 0;
    g.marks = g.entries = g.parts = g.named = g.left_out = 0, g.tower = 0, g.leaks = g.late = 0;
    __try {
        if (GuardTry([&] { GuardHides(g, m); })) g.thread = GetCurrentThreadId();
        SameOutOfSave(m);
        ShipWriter(true);
        took = Now() - t0;
        write(self, stream);
    } __finally {
        const LONG64 t1 = Now();
        g.thread = 0;
        if (!g.dead) GuardTry([&] { GuardChecks(g, m); });
        SameBackAfterSave(m);
        ShipWriter(false);
        while (g.marks && !GuardTry([&] { GuardUnmarks(g, m); })) {}
        g.still_marked = g.marks;
        GuardTry([&] { GuardPutsBack(g, m); });
        InterlockedIncrement(&g.calls);
        g.ms = static_cast<double>(took + Now() - t1) * 1000.0 / static_cast<double>(g_echo.freq);
        ReleaseSRWLockExclusive(&g.run);
    }
}
inline bool SetWithoutHis(SaveGuard& g, BYTE* set, BYTE* copy) {
    bool his = false, room = true;
    int keys = 0, inner = 0, taken = 0;
    AcquireSRWLockShared(reinterpret_cast<SRWLOCK*>(set));
    __try {
        const BYTE* const all = Rd<const BYTE*>(set, 8);
        for (int i = 0; all && room && i < Rd<int>(set, 0x14); ++i) {
            const BYTE* const e = all + static_cast<size_t>(i) * 0x30;
            if (!Rd<uint32_t>(e, 0x28)) continue;
            if (keys == kGuardKeys) { room = false; break; }
            const int* const list = Rd<const int*>(e, 0x18);
            const int first = inner;
            bool his_here = false;
            for (int k = 0; list && k < Rd<int>(e, 0x24); ++k) {
                if (!list[k * 2]) continue;
                if (GuardNames(list[k * 2 + 1])) { his = his_here = true, ++taken; continue; }
                if (inner == kGuardInner) { room = false; break; }
                g.inner[inner * 2] = list[k * 2], g.inner[inner * 2 + 1] = list[k * 2 + 1], ++inner;
            }
            if (his_here && inner == first) continue;
            BYTE* const to = g.keys + static_cast<size_t>(keys++) * 0x30;
            const int* const from = g.inner + static_cast<size_t>(first) * 2;
            const int count = inner - first;
            memcpy(to, e, 0x30), memcpy(to + 0x18, &from, 8), memcpy(to + 0x20, &count, 4), memcpy(to + 0x24, &count, 4);
        }
        for (int i = 0; all && !room && !his && i < Rd<int>(set, 0x14); ++i) {
            const BYTE* const e = all + static_cast<size_t>(i) * 0x30;
            const int* const list = Rd<const int*>(e, 0x18);
            for (int k = 0; Rd<uint32_t>(e, 0x28) && list && k < Rd<int>(e, 0x24); ++k) his = his || (list[k * 2] && GuardNames(list[k * 2 + 1]));
        }
    } __finally {
        ReleaseSRWLockShared(reinterpret_cast<SRWLOCK*>(set));
    }
    if (his && !room) InterlockedIncrement(&g.leaks);
    if (!his || !room) return false;
    const BYTE* const first = g.keys;
    memset(copy, 0, 0x18), memcpy(copy + 8, &first, 8), memcpy(copy + 0x10, &keys, 4), memcpy(copy + 0x14, &keys, 4);
    g.named += taken;
    return true;
}
inline void WriteSetsHook(BYTE* set, BYTE* stream) {
    SaveGuard& g = g_guard;
    alignas(8) BYTE copy[0x18];
    bool without = false;
    if (g.thread == GetCurrentThreadId()) GuardTry([&] { without = SetWithoutHis(g, set, copy); });
    reinterpret_cast<void (*)(BYTE*, BYTE*)>(g.sets.call_original)(without ? static_cast<BYTE*>(copy) : set, stream);
}
inline void FillPartHook(BYTE* part, int number, BYTE* record) {
    SaveGuard& g = g_guard;
    if (g.thread == GetCurrentThreadId() && GuardNames(number)) return void(++g.parts);
    reinterpret_cast<void (*)(BYTE*, int, BYTE*)>(g.part.call_original)(part, number, record);
}
inline bool SideListsNameHim() {
    SaveGuard& g = g_guard;
    BYTE *const m = Global(kBuildings), *const d = Global(kDisasters), *const t = Global(kTowers);
    bool named = false;
    AcquireSRWLockExclusive(&g.run);
    __try {
        GuardCopy(g);
        const uint64_t tower = t ? Rd<uint64_t>(t, 0x10) : ~0ull;
        for (int i = 0; m && tower != ~0ull && i < g.copies; ++i) {
            const BYTE* const o = Call<BYTE*>(kBuildFind, m, g.copy[i]);
            named = named || (o && o[0x30] == 2 && Rd<uint64_t>(o, 0x68) == tower);
        }
        if (d) {
            ListedOfHis(d, [&](const BYTE*, int) { named = true; });
            alignas(8) BYTE copy[0x18];
            const LONG leaks = g.leaks;
            for (int at : {8, 0x20}) named = SetWithoutHis(g, d + at, copy) || g.leaks != leaks || named;
            g.leaks = leaks;
        }
    } __finally {
        ReleaseSRWLockExclusive(&g.run);
    }
    return named;
}

inline void PrepareGuard(NearPage& page) {
    static const struct { uint32_t at; BYTE n, bytes[16]; } known[] = {
        {kBuildWriter, 16, {0x4C, 0x8B, 0xDC, 0x55, 0x57, 0x49, 0x8D, 0xAB, 0xD8, 0xF7, 0xFF, 0xFF, 0x48, 0x81, 0xEC, 0x18}},
        {0x125BFA4, 8, {0x45, 0x0F, 0xB6, 0xBF, 0xCC, 0x03, 0x00, 0x00}},
        {0x125CA52, 3, {0x49, 0x8B, 0xCF}},
        {kWriteSets, 16, {0x40, 0x56, 0x41, 0x54, 0x41, 0x56, 0x41, 0x57, 0x48, 0x83, 0xEC, 0x28, 0x4C, 0x8B, 0xFA, 0x4C}},
        {kFillPart, 16, {0x48, 0x8B, 0xC4, 0x41, 0x55, 0x48, 0x83, 0xEC, 0x40, 0x4C, 0x8B, 0xE9, 0xB9, 0x0A, 0x00, 0x00}},
        {kListOut, 16, {0x48, 0x89, 0x4C, 0x24, 0x08, 0x41, 0x56, 0x48, 0x83, 0xEC, 0x30, 0x48, 0x89, 0x5C, 0x24, 0x48}},
        {kListIn, 16, {0x48, 0x8B, 0xC4, 0x56, 0x48, 0x83, 0xEC, 0x70, 0x48, 0x89, 0x78, 0x10, 0x48, 0x8B, 0xFA, 0x4C}},
        {kBuildFind, 14, {0x48, 0x89, 0x74, 0x24, 0x18, 0x57, 0x48, 0x83, 0xEC, 0x20, 0x8B, 0xFA, 0x48, 0x8B}},
        {0x125C0D7, 8, {0x48, 0x8D, 0x4E, 0x08, 0x48, 0x8B, 0xD7, 0xE8}},
        {0x125C0E3, 8, {0x48, 0x8D, 0x4E, 0x20, 0x48, 0x8B, 0xD7, 0xE8}},
        {0x125C0EF, 6, {0x8B, 0x96, 0xA8, 0x00, 0x00, 0x00}},
        {0x125C0FD, 7, {0x4C, 0x63, 0xA6, 0xAC, 0x00, 0x00, 0x00}},
        {0x125C217, 4, {0x48, 0x8D, 0x53, 0x10}},
        {0x129D001, 4, {0x48, 0x89, 0x43, 0x10}},
        {0x125C528, 3, {0x8B, 0x70, 0x70}},
        {0x1290E7E, 4, {0x41, 0x89, 0x50, 0x1C}},
        {0x127040D, 4, {0x4D, 0x63, 0x66, 0x14}},
        {0x12704DA, 4, {0x8B, 0x54, 0xC2, 0x04}},
        {0x127FF1B, 7, {0x0F, 0xB6, 0x41, 0x30, 0x88, 0x42, 0x02}},
    };
    SaveGuard& g = g_guard;
    g.on = false;
    for (const auto& k : known)
        if (memcmp(g_echo.base + k.at, k.bytes, k.n)) return Event("save guard: the game's code differs at %X: his buildings are marked for the whole Disconnect instead", k.at);
    g.on = g.sets.Prepare(page, g_echo.base + kWriteSets, reinterpret_cast<const void*>(&WriteSetsHook), 6) &&
           g.part.Prepare(page, g_echo.base + kFillPart, reinterpret_cast<const void*>(&FillPartHook), 5) &&
           g.writer.Prepare(page, g_echo.base + kBuildWriter, reinterpret_cast<const void*>(&BuildWriterHook), 5);
    if (!g.on) Event("save guard: no room for its hooks: his buildings are marked for the whole Disconnect instead");
}
inline void CloseGuard() { g_guard.on = false, g_guard.writer.Disable(), g_guard.sets.Disable(), g_guard.part.Disable(); }
inline void OpenGuard() {
    SaveGuard& g = g_guard;
    if (!g.on || (g.sets.Enable() && g.part.Enable() && g.writer.Enable())) return;
    CloseGuard(), Event("save guard: its hooks could not be written: his buildings are marked for the whole Disconnect instead");
}
inline void LogGuard() {
    const SaveGuard& g = g_guard;
    if (g_log_now)
        g_log_now("save guard%s%s: knows %d of his buildings (no room %ld) | writer ran %ld times; the last time left out %d buildings, %d things on them, %d names in lists, could not leave out %ld, marks left on %d, %.2f ms | places kept in a save: %d, while the other Sam is there %d",
                  g.on ? "" : " (OFF, the old way)", g.dead ? " (OFF AFTER A FAULT)" : "", g.numbers, g.no_room, g.calls, g.left_out, g.parts, g.named, g.leaks, g.still_marked, g.ms, g.places, g.places_with);
}

}
