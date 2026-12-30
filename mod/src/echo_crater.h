// Where the records are and what each number in them is was read from Stranded Together 2 by TrollTaylor, https://github.com/TrollTaylor/stranded-together-2, GPL-3.0
#pragma once

namespace ds2coop {

constexpr int kCraterTable = 46, kCraters = 8, kCraterRecord = 0x78;
constexpr uint32_t kGroundManager = 0x623FA08, kBossAreas = 0x623F020, kCraterAdd = 0x1EBC460, kCraterTake = 0x18DFDA0, kCraterSaves = 0x1EB5130, kDrySpot = 0x1EF8040, kSkyOfCraters = 0x623FA10;
constexpr double kCraterClear = 8, kCraterBuilt = 15, kCraterFar = 60;

struct CraterRow {
    BYTE state;
    bool dried;
    uint32_t number;
    Id place;
    int32_t at[3], radius;
    uint32_t area, kind;
    float angle, birth;
    uint32_t dry;
};
struct Craters {
    CraterRow mine[kCraters] = {}, his[kCraters] = {};
    volatile LONG dead = 0, refused = 0;
    bool on = false;
    LONG64 looked = 0;
    Detour saves;
    float since = -1;
    int told = 0, dried = 0, made = 0, waits_sam = 0, waits_built = 0, waits_fight = 0, taken = 0;
};
inline Craters g_craters;
using CraterHere = ds2more::Crater;
inline ds2more::Craters& TheCraters() { return ds2more::g_craters; }
inline bool SamePlace(const CraterHere& c, const Id& place) { return !memcmp(c.place, &place, 16); }
inline bool CraterTold(const Id& place) {
    for (const CraterRow& r : g_craters.his)
        if (g_two_pcs && r.state == 2 && r.place == place) return true;
    return false;
}

constexpr Field kCraterSent[] = {{offsetof(CraterRow, place), 16, false}, {offsetof(CraterRow, at), 16, false}, {offsetof(CraterRow, area), 20, false}};
inline void SetCraterTable(Tables* all, const TableSet& in) {
    CraterRow* const rows = in.shells == g_shots.his ? g_craters.his : g_net.mine.shells && in.shells == g_net.mine.shells ? g_craters.mine : nullptr;
    if (!rows || all->tables < 17 || all->tables > kCraterTable) return;
    FillTables(all, kCraterTable);
    Table& t = all->table[kCraterTable];
    all->tables = kCraterTable + 1;
    t.first = reinterpret_cast<BYTE*>(rows), t.stride = sizeof(CraterRow), t.slots = kCraters, t.field = kCraterSent, t.fields = ARRAYSIZE(kCraterSent), t.with = nullptr;
    t.live = [](const Table&, const BYTE* e, int, uint64_t* key) { return *key = As<CraterRow>(e).number | 1ull << 63, As<CraterRow>(e).state == 2; };
    t.begin = [](const Table&, BYTE* e) { As<CraterRow>(e).state = 1; };
    t.good = [](const Table&, const BYTE* e) {
        const CraterRow& r = As<CraterRow>(e);
        bool good = !None(r.place) && r.radius > 0 && r.radius < 500000 && (r.kind & 0xFF) < 3 && r.kind >> 8 < 20000 && isfinite(r.angle) && isfinite(r.birth);
        for (int32_t v : r.at) good = good && v < 100000000 && v > -100000000;
        if (!good) InterlockedIncrement(&g_craters.refused);
        return good;
    };
    t.ready = [](const Table&, BYTE* e, uint64_t) { As<CraterRow>(e).state = 2; };
    t.end = [](const Table&, BYTE* e) { As<CraterRow>(e) = {}; };
}

inline uint32_t DrySpotAt(const double* at) {
    BYTE* const w = Global(kSkyOfCraters);
    if (!w) return 0;
    uint32_t found = 0;
    auto* const lock = reinterpret_cast<SRWLOCK*>(w + 0x7200);
    AcquireSRWLockShared(lock);
    __try {
        const int n = Rd<int>(w, 0xA0);
        const BYTE* const first = Rd<const BYTE*>(w, 0xA8);
        const float cell = Rd<float>(w, 0x80);
        for (int i = 0; first && cell > 0 && i < n && i < 256 && !found; ++i) {
            const BYTE* const o = first + static_cast<size_t>(i) * 0x30;
            const double x = (Rd<float>(o, 0) - Rd<float>(w, 0x90)) / cell + Rd<double>(w, 0x10), y = (Rd<float>(o, 4) - Rd<float>(w, 0x94)) / cell + Rd<double>(w, 0x18);
            const float radius = Rd<float>(o, 0x10) / cell, left = Rd<float>(o, 0x18);
            if (Rd<uint64_t>(o, 0x20) || !(fabs(x - at[0]) < 1 && fabs(y - at[1]) < 1) || !(radius >= 1 && radius < 2000) || !(left >= 1 && left < 60000)) continue;
            found = static_cast<uint32_t>(radius + 0.5f) | static_cast<uint32_t>(left) << 16;
        }
    } __finally {
        ReleaseSRWLockShared(lock);
    }
    return found;
}
inline void DrySpotComes(Craters& c, CraterRow& r) {
    BYTE* const w = Global(kSkyOfCraters);
    const float radius = static_cast<float>(r.dry & 0xFFFF), left = static_cast<float>(r.dry >> 16);
    double at[3];
    for (int k = 0; k < 3; ++k) at[k] = r.at[k] / 1000.0;
    if (!w || radius < 1 || radius > 2000 || left < 1) return;
    r.dried = true;
    if (DrySpotAt(at)) return;
    reinterpret_cast<void (*)(void*, const double*, float, float, float, BYTE, void*, BYTE)>(g_echo.base + kDrySpot)(w, at, radius, left, 1.0f, 0, nullptr, 1);
    ++c.dried;
    Event("craters: the sky clears around the other player's voidout here too, %.0f m, %.0f s", radius, left);
}

template <class Do> inline void EachCrater(BYTE* m, Do what) {
    const auto list = [&](size_t at) {
        const int n = Rd<int>(m, at);
        BYTE* const first = Rd<BYTE*>(m, at + 8);
        for (int i = 0; first && i < n && i < 4096; ++i) what(first + static_cast<size_t>(i) * kCraterRecord);
    };
    auto* const fresh = reinterpret_cast<CRITICAL_SECTION*>(m + 0x12408);
    EnterCriticalSection(fresh);
    __try { list(0x12448); } __finally { LeaveCriticalSection(fresh); }
    auto* const lock = reinterpret_cast<SRWLOCK*>(m + 0x12430);
    AcquireSRWLockShared(lock);
    __try { list(0x12438); } __finally { ReleaseSRWLockShared(lock); }
}
inline float CraterDay() {
    const BYTE *const gm = Global(kGameModule), *const t = gm ? Rd<const BYTE*>(gm, 0x58) : nullptr;
    if (!t) return -1;
    const float part = Rd<float>(t, 0x20) / 24;
    return static_cast<float>(Rd<int>(t, 0x28)) + (part < 0 ? 0 : part > 1 ? 1 : part);
}
inline double CraterAway(const double* at, const double* p) { return sqrt((at[0] - p[0]) * (at[0] - p[0]) + (at[1] - p[1]) * (at[1] - p[1])); }
inline bool CraterIsHis(const Id& place, uint32_t number) {
    ds2more::Craters& h = TheCraters();
    for (int i = 0; i < h.count; ++i)
        if (h.one[i].number == number && SamePlace(h.one[i], place)) return true;
    return false;
}
inline void CraterDrops(int i) {
    ds2more::Craters& h = TheCraters();
    AcquireSRWLockExclusive(&h.lock);
    h.one[i] = h.one[--h.count];
    ReleaseSRWLockExclusive(&h.lock);
}
inline bool CraterHitsBuilt(const double* at, double reach) {
    BYTE* const m = Global(kBuildings);
    if (!m) return true;
    bool hit = false;
    auto* lock = reinterpret_cast<SRWLOCK*>(m + 0x60);
    AcquireSRWLockShared(lock);
    __try {
        const int count = Rd<int>(m, 0x30);
        const BYTE *names = Rd<const BYTE*>(m, 0x38), *all = Rd<const BYTE*>(m, 0x48);
        for (int i = 0; names && all && i < count && i < kBuildLimit && !hit; ++i) {
            const uint64_t name = Rd<uint64_t>(names, static_cast<size_t>(i) * 8);
            const BYTE* const o = Rd<const BYTE*>(all, static_cast<size_t>(name >> 41 & 0x7FFF) * 8);
            if (!o || Rd<uint64_t>(o, 0x68) != name || o[0x30] != 1 || o[0x3CC] || Rd<uint32_t>(o, 0x70) < kFirstNumber || MadeForHim(g_builds, Rd<int>(o, 0x70))) continue;
            hit = CraterAway(at, reinterpret_cast<const double*>(StandingPlace(m, o))) < reach;
        }
    } __finally {
        ReleaseSRWLockShared(lock);
    }
    return hit;
}
inline bool CraterHoldsMine(const CraterHere& c, const double* me) {
    if (me && CraterAway(c.at, me) < c.radius + 2) return true;
    const BYTE* const m = Global(kRideManager);
    for (int i = 0, n = m ? Rd<int>(m, 0x7950) : 0; i < n && i < 114; ++i) {
        const BYTE* const v = Rd<const BYTE*>(m, 0x30 + static_cast<size_t>(i) * 0x110 + 0xA0);
        if (v && Rd<int>(v, 0x498) != kRideKind && CraterAway(c.at, reinterpret_cast<const double*>(v + 0xE8)) < c.radius + 2) return true;
    }
    return false;
}
inline void CraterComes(Craters& c, BYTE* m, const CraterRow& r, const double* me) {
    double at[3];
    for (int k = 0; k < 3; ++k) at[k] = r.at[k] / 1000.0;
    const double radius = r.radius / 1000.0;
    const BYTE* const areas = Global(kBossAreas);
    if (CraterAway(at, me) < radius + kCraterClear) return void(++c.waits_sam);
    if (areas && Rd<const BYTE*>(areas, 0x20)) return void(++c.waits_fight);
    if (CraterHitsBuilt(at, radius + kCraterBuilt)) return void(++c.waits_built);
    const float wait = static_cast<float>(r.kind >> 8) / 1000;
    ds2more::Craters& h = TheCraters();
    if (h.count >= static_cast<int>(ARRAYSIZE(h.one))) return;
    auto* const fresh = reinterpret_cast<CRITICAL_SECTION*>(m + 0x12408);
    EnterCriticalSection(fresh);
    __try {
        const int before = Rd<int>(m, 0x12448);
        reinterpret_cast<void (*)(void*, const double*, float, float, uint32_t, const Id*, uint32_t)>(g_echo.base + kCraterAdd)(nullptr, at, static_cast<float>(radius), wait > 0.5f ? wait : 0.5f, 0, &r.place, r.kind & 0xFF);
        if (Rd<int>(m, 0x12448) != before + 1) __leave;
        BYTE* const o = Rd<BYTE*>(m, 0x12450) + static_cast<size_t>(before) * kCraterRecord;
        memcpy(o + 0x5C, &r.angle, 4);
        CraterHere one = {{}, Rd<uint32_t>(o, 0x50), {at[0], at[1], at[2]}, radius, false};
        memcpy(one.place, &r.place, 16);
        AcquireSRWLockExclusive(&h.lock);
        h.one[h.count++] = one;
        ReleaseSRWLockExclusive(&h.lock);
        ++c.made;
        Event("craters: one of the other player's opens here too, %.0f m across, %.0f m from my Sam", radius * 2, CraterAway(at, me));
    } __finally {
        LeaveCriticalSection(fresh);
    }
}
inline bool CraterStillHis(const Id& place) {
    for (int i = 1; i <= ds2more::kSeats; ++i)
        if (const auto ask = ds2more::g_table.seat[i].crater; ask && ask(&place)) return true;
    return false;
}
inline void CratersLook(Craters& c, BYTE* m, const double* me, uint32_t area) {
    struct Seen { Id place; uint32_t number, area, flags; double at[3]; float radius, angle, birth, wait; };
    static Seen seen[256];
    int n = 0;
    EachCrater(m, [&](BYTE* o) {
        constexpr float kStaysShut = 1.5f;
        if (!o[0x44] && Rd<float>(o, 0x4C) < kStaysShut && CraterIsHis(Rd<Id>(o, 0x64), Rd<uint32_t>(o, 0x50)) && CraterAway(reinterpret_cast<const double*>(o + 0x20), me) < Rd<float>(o, 0x38) + kCraterClear)
            memcpy(o + 0x4C, &kStaysShut, 4);
        if (n == static_cast<int>(ARRAYSIZE(seen))) return;
        Seen& s = seen[n];
        s.place = Rd<Id>(o, 0x64), s.number = Rd<uint32_t>(o, 0x50), s.area = Rd<uint32_t>(o, 0x58), s.flags = Rd<uint32_t>(o, 0x60);
        memcpy(s.at, o + 0x20, 24), s.radius = Rd<float>(o, 0x38), s.angle = Rd<float>(o, 0x5C), s.birth = Rd<float>(o, 0x74), s.wait = o[0x44] ? 0 : Rd<float>(o, 0x4C);
        n += !(s.flags & 0xA) && !None(s.place);
    });
    const auto here = [&](const Id& place, uint32_t number, bool other) {
        for (int i = 0; i < n; ++i)
            if (seen[i].place == place && (seen[i].number == number) != other) return true;
        return false;
    };
    if (kSeat == 1) {
        ds2more::Craters& h = TheCraters();
        for (int i = h.count - 1; i >= 0; --i) {
            CraterHere& o = h.one[i];
            Id place;
            memcpy(&place, o.place, 16);
            if (!here(place, o.number, false) || here(place, o.number, true)) { CraterDrops(i); continue; }
            o.stays = CraterHoldsMine(o, me);
            if (o.stays || CraterStillHis(place) || CraterAway(o.at, me) < o.radius + kCraterFar) continue;
            Call<void>(kCraterTake, static_cast<const void*>(&place)), ++c.taken, CraterDrops(i);
        }
    }
    c.told = 0;
    for (CraterRow& r : c.mine) {
        bool still = false;
        for (int i = 0; i < n && r.state; ++i) still = still || (seen[i].place == r.place && seen[i].number == r.number);
        if (!still) r = {};
    }
    const float day = CraterDay();
    if (!g_two_pcs || g_pair.seen != LineState::Open || day < 0) return void(c.since = -1);
    if (c.since < 0 || day < c.since) c.since = day;
    for (int i = 0; i < n; ++i) {
        const Seen& s = seen[i];
        if (s.birth < c.since || CraterIsHis(s.place, s.number)) continue;
        CraterRow *room = nullptr, *same = nullptr;
        for (CraterRow& r : c.mine) {
            if (r.state && r.place == s.place && r.number == s.number) same = &r;
            if (!r.state && !room) room = &r;
        }
        ++c.told;
        if (same && !same->dry) same->dry = DrySpotAt(s.at);
        if (same || !room) continue;
        for (int k = 0; k < 3; ++k) room->at[k] = static_cast<int32_t>(floor(s.at[k] * 1000 + 0.5));
        room->place = s.place, room->number = s.number, room->radius = static_cast<int32_t>(s.radius * 1000), room->area = s.area, room->kind = (s.flags >> 4 & 0xF) | static_cast<uint32_t>(s.wait > 0 && s.wait < 19 ? s.wait * 1000 : 0) << 8, room->angle = s.angle, room->birth = s.birth;
        room->dry = DrySpotAt(s.at);
        room->state = 2;
        Event("craters: a voidout here, told to the others: %.0f m across", s.radius * 2.0);
    }
    const BYTE* const areas = Global(kBossAreas);
    const bool fight = areas && Rd<const BYTE*>(areas, 0x20);
    for (CraterRow& r : c.his) {
        if (r.state != 2 || r.area != area) continue;
        if (r.dry && !r.dried && !fight) DrySpotComes(c, r);
        bool there = false;
        for (int i = 0; i < n; ++i) there = there || seen[i].place == r.place;
        for (int i = 0; i < TheCraters().count; ++i) there = there || SamePlace(TheCraters().one[i], r.place);
        if (!there) CraterComes(c, m, r, me);
    }
}
inline void CratersStep(bool world) {
    Craters& c = g_craters;
    if (g_echo.on_title) {
        for (CraterRow& r : c.mine) r = {};
        c.since = -1, c.told = 0;
        AcquireSRWLockExclusive(&TheCraters().lock);
        TheCraters().count = 0;
        ReleaseSRWLockExclusive(&TheCraters().lock);
        return;
    }
    if (!c.on || TheCraters().dead || !world || (!g_two_pcs && !TheCraters().count)) return;
    const LONG64 now = Clock();
    if (now - c.looked < g_echo.freq / 2) return;
    c.looked = now;
    Guarded(&c.dead, "craters are there for both", [&] {
        BYTE *const m = Global(kGroundManager), *const co = Global(kAreaCoordinator), *const sam = static_cast<BYTE*>(g_echo.sam_entity);
        if (!m || !co || !co[0xA8] || !sam || !g_echo.sam_model) return;
        double me[3];
        memcpy(me, sam + 0xE8, 24);
        CratersLook(c, m, me, Rd<uint16_t>(co, 0x52));
    });
}
inline void CraterSavesHook(void* a, void* stream) {
    ds2more::Craters& h = TheCraters();
    const auto write = reinterpret_cast<void (*)(void*, void*)>(g_craters.saves.call_original);
    BYTE* const m = Global(kGroundManager);
    static BYTE list[256 * kCraterRecord];
    if (!m || !h.count) return write(a, stream);
    auto* const lock = reinterpret_cast<SRWLOCK*>(m + 0x12430);
    AcquireSRWLockExclusive(lock);
    AcquireSRWLockShared(&h.lock);
    const int n = Rd<int>(m, 0x12438);
    BYTE* const first = Rd<BYTE*>(m, 0x12440);
    int left = 0;
    for (int i = 0; first && i < n && n <= 256; ++i) {
        const BYTE* const o = first + static_cast<size_t>(i) * kCraterRecord;
        bool out = false;
        for (int k = 0; k < h.count; ++k) out = out || (!h.one[k].stays && h.one[k].number == Rd<uint32_t>(o, 0x50) && SamePlace(h.one[k], Rd<Id>(o, 0x64)));
        if (!out) memcpy(list + static_cast<size_t>(left++) * kCraterRecord, o, kCraterRecord);
        else InterlockedIncrement(&h.kept_out);
    }
    ReleaseSRWLockShared(&h.lock);
    const bool other = first && n <= 256 && left < n;
    BYTE* const mine = list;
    if (other) memcpy(m + 0x12440, &mine, 8), memcpy(m + 0x12438, &left, 4);
    __try {
        write(a, stream);
    } __finally {
        if (other) memcpy(m + 0x12440, &first, 8), memcpy(m + 0x12438, &n, 4);
        ReleaseSRWLockExclusive(lock);
    }
}
inline void PrepareCraters(NearPage& page) {
    static const struct { uint32_t at; BYTE n, bytes[16]; } known[] = {
        {kCraterSaves, 9, {0x40, 0x53, 0x48, 0x83, 0xEC, 0x20, 0x48, 0x8B, 0xDA}},
        {kDrySpot, 12, {0x48, 0x8B, 0xC4, 0x48, 0x89, 0x58, 0x08, 0x48, 0x89, 0x70, 0x10, 0x57}},
    };
    bool same = true;
    for (const auto& k : known) same = same && !memcmp(g_echo.base + k.at, k.bytes, k.n);
    if (kSeat == 1) same = same && g_craters.saves.Prepare(page, g_echo.base + kCraterSaves, &CraterSavesHook, 9);
    g_craters.on = same;
}
inline void OpenCraters() {
    if (kSeat == 1 && g_craters.on && !g_craters.saves.Enable()) g_craters.on = false, InterlockedExchange(&TheCraters().dead, 1);
}
inline void LogCraters() {
    const Craters& c = g_craters;
    if (!g_log_now || !(g_two_pcs || c.dead)) return;
    int his = 0;
    for (const CraterRow& r : c.his) his += r.state == 2;
    if (!c.on || c.dead || c.told || his || TheCraters().count)
        g_log_now("craters%s%s: %d told, %d of his, %d of others here (made %d, taken away %d, dry spots %d) | waited: my Sam in it %d, something built in it %d, a fight %d | left out of a save %ld, refused %ld", c.on ? "" : " (OFF: the game's code differs)",
                  c.dead ? " (OFF AFTER A FAULT)" : "", c.told, his, TheCraters().count, c.made, c.taken, c.dried, c.waits_sam, c.waits_built, c.waits_fight, TheCraters().kept_out, c.refused);
}

}
