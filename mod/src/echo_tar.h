#pragma once

namespace ds2coop {

constexpr int kTarTable = 50, kTars = 2;
constexpr uint32_t kTarAdd = 0x1EBAD30, kTarTake = 0x1EBAF00, kHunterRings = 0x623F528;
constexpr double kTarSeen = 250, kTarMine = 60;

struct TarRow {
    BYTE state;
    LONG64 sent;
    uint32_t number, area, kind;
    int32_t at[3], now[3], mid[3];
    float reach[4];
    float look[17];
};
struct TarHere {
    uint32_t number;
    int mine;
};
struct Tars {
    TarRow mine[kTars] = {}, his[kTars] = {};
    TarHere here[kTars] = {};
    volatile LONG dead = 0, refused = 0;
    bool on = false;
    int told = 0, made = 0, taken = 0;
    LONG64 last = 0;
};
inline Tars g_tars;

constexpr Field kTarSent[] = {{offsetof(TarRow, number), 12, false}, {offsetof(TarRow, at), 36, false}, {offsetof(TarRow, reach), 16, false}, {offsetof(TarRow, look), 68, false}};
inline void SetTarTable(Tables* all, const TableSet& in) {
    TarRow* const rows = in.shells == g_shots.his ? g_tars.his : g_net.mine.shells && in.shells == g_net.mine.shells ? g_tars.mine : nullptr;
    if (!rows || all->tables < 17 || all->tables > kTarTable) return;
    FillTables(all, kTarTable);
    Table& t = all->table[kTarTable];
    all->tables = kTarTable + 1;
    t.first = reinterpret_cast<BYTE*>(rows), t.stride = sizeof(TarRow), t.slots = kTars, t.field = kTarSent, t.fields = ARRAYSIZE(kTarSent), t.with = nullptr;
    t.live = [](const Table&, const BYTE* e, int, uint64_t* key) { return *key = As<TarRow>(e).number | 1ull << 63, As<TarRow>(e).state == 2; };
    t.begin = [](const Table&, BYTE* e) { As<TarRow>(e).state = 1; };
    t.good = [](const Table&, const BYTE* e) {
        const TarRow& r = As<TarRow>(e);
        bool good = r.number && (r.kind & 0xFF) < 16;
        for (const int32_t* p : {r.at, r.now, r.mid})
            for (int k = 0; k < 3; ++k) good = good && p[k] < 100000000 && p[k] > -100000000;
        for (float v : r.reach) good = good && fabsf(v) < 500;
        for (float v : r.look) good = good && fabsf(v) < 100000;
        if (!good) InterlockedIncrement(&g_tars.refused);
        return good;
    };
    t.ready = [](const Table&, BYTE* e, uint64_t) { As<TarRow>(e).state = 2; };
    t.end = [](const Table&, BYTE* e) { As<TarRow>(e) = {}; };
}

inline double TarAway(const int32_t* at, const double* p) {
    const double x = at[0] / 1000.0 - p[0], y = at[1] / 1000.0 - p[1];
    return sqrt(x * x + y * y);
}
template <class Do> inline void EachTar(BYTE* m, Do&& each) {
    auto* const lock = reinterpret_cast<SRWLOCK*>(m + 0x12160);
    AcquireSRWLockExclusive(lock);
    __try {
        const int n = Rd<int>(m, 0x12128);
        BYTE* const* const list = Rd<BYTE* const*>(m, 0x12130);
        for (int i = 0; list && i < n && n < 1024; ++i)
            if (list[i]) each(list[i]);
    } __finally {
        ReleaseSRWLockExclusive(lock);
    }
}
inline bool TarIsHis(int number) {
    for (const int t : ds2more::g_tar_here)
        if (t == number + 1) return true;
    return false;
}
inline void TarGoes(Tars& t, BYTE* m, int i, bool call) {
    TarHere& h = t.here[i];
    if (!h.number) return;
    if (call && m) Call<void>(kTarTake, static_cast<void*>(m), h.mine);
    ds2more::g_tar_here[(kSeat - 1) * kTars + i] = 0, h = {}, ++t.taken;
}
inline void TarNow(BYTE* o, const TarRow& r, float part) {
    const auto place = [&](size_t at, const int32_t* v) {
        for (size_t k = 0; k < 3; ++k) {
            const double to = v[k] / 1000.0, was = Rd<double>(o, at + k * 8), next = fabs(to - was) > 5 ? to : was + (to - was) * part;
            memcpy(o + at + k * 8, &next, 8);
        }
    };
    const auto number = [&](size_t at, float to) {
        const float next = Rd<float>(o, at) + (to - Rd<float>(o, at)) * part;
        memcpy(o + at, &next, 4);
    };
    place(0, r.at), place(0x18, r.now), place(0x30, r.mid);
    number(0x60, r.reach[0]), number(0x64, r.reach[1]), number(0x68, r.reach[2]), number(0x74, r.reach[3]);
    for (size_t k = 0; k < 17; ++k) number(0x78 + k * 4, r.look[k]);
    o[0xC0] = r.kind >> 9 & 1;
}
inline void TarsTell(Tars& t, BYTE* m, const double* me, uint32_t area, bool caught, LONG64 now) {
    bool still[kTars] = {};
    EachTar(m, [&](BYTE* o) {
        const int number = Rd<int>(o, 0xC8);
        if (number < 0 || TarIsHis(number)) return;
        int k = 0;
        while (k < kTars && (t.mine[k].state != 2 || t.mine[k].number != static_cast<uint32_t>(number) + 1)) ++k;
        if (k == kTars) {
            const double* const at = reinterpret_cast<const double*>(o + 0x30);
            if (!caught || !o[0xBC] || sqrt((at[0] - me[0]) * (at[0] - me[0]) + (at[1] - me[1]) * (at[1] - me[1])) > kTarMine) return;
            for (k = 0; k < kTars && t.mine[k].state; ++k) {}
            if (k == kTars) return;
            t.mine[k] = {}, ++t.told;
            Event("tar: it rises around my Sam, told to the others: %.0f m", Rd<float>(o, 0x68));
        }
        still[k] = true;
        TarRow& r = t.mine[k];
        if (r.state == 2 && now - r.sent < g_echo.freq / 8) return;
        r.sent = now, r.number = static_cast<uint32_t>(number) + 1, r.area = area, r.kind = (Rd<uint32_t>(o, 0xC4) & 0xFF) | (o[0xBC] ? 1u << 8 : 0) | (o[0xC0] ? 1u << 9 : 0);
        for (size_t i = 0; i < 3; ++i) {
            r.at[i] = static_cast<int32_t>(floor(Rd<double>(o, i * 8) * 1000 + 0.5)), r.now[i] = static_cast<int32_t>(floor(Rd<double>(o, 0x18 + i * 8) * 1000 + 0.5));
            r.mid[i] = static_cast<int32_t>(floor(Rd<double>(o, 0x30 + i * 8) * 1000 + 0.5));
        }
        r.reach[0] = Rd<float>(o, 0x60), r.reach[1] = Rd<float>(o, 0x64), r.reach[2] = Rd<float>(o, 0x68), r.reach[3] = Rd<float>(o, 0x74);
        memcpy(r.look, o + 0x78, sizeof(r.look)), r.state = 2;
    });
    for (int k = 0; k < kTars; ++k)
        if (!still[k]) t.mine[k] = {};
}
inline void TarsShow(Tars& t, BYTE* m, const double* me, uint32_t area, bool open, double dt) {
    const TarRow* want[kTars] = {};
    for (const TarRow& r : t.his) {
        if (!open || r.state != 2 || r.area != area || TarAway(r.mid, me) > kTarSeen) continue;
        int i = 0;
        while (i < kTars && t.here[i].number != r.number) ++i;
        if (i == kTars) {
            for (i = 0; i < kTars && t.here[i].number; ++i) {}
            if (i == kTars) continue;
            double at[3];
            for (int k = 0; k < 3; ++k) at[k] = r.at[k] / 1000.0;
            const int number = Call<int>(kTarAdd, static_cast<void*>(m), static_cast<const double*>(at), static_cast<int>(r.kind & 0xFF));
            t.here[i] = {r.number, number}, ds2more::g_tar_here[(kSeat - 1) * kTars + i] = number + 1, ++t.made;
            EachTar(m, [&](BYTE* o) {
                if (Rd<int>(o, 0xC8) == number) TarNow(o, r, 1);
            });
            Event("tar: another player is caught %.0f m from my Sam, his tar is here too", TarAway(r.mid, me));
        }
        want[i] = &r;
    }
    for (int i = 0; i < kTars; ++i)
        if (t.here[i].number && !want[i]) TarGoes(t, m, i, true);
    bool found[kTars] = {}, turned = false;
    EachTar(m, [&](BYTE* o) {
        const int number = Rd<int>(o, 0xC8);
        for (int i = 0; i < kTars; ++i) {
            if (!want[i] || t.here[i].mine != number) continue;
            const BYTE shows = want[i]->kind >> 8 & 1;
            TarNow(o, *want[i], static_cast<float>(1 - exp(-dt / 0.12)));
            turned = turned || o[0xBC] != shows, o[0xBC] = shows, found[i] = true;
        }
    });
    if (turned) m[0x122E5] = 1;
    for (int i = 0; i < kTars; ++i)
        if (want[i] && !found[i]) TarGoes(t, m, i, false);
}
inline void TarsStep(bool world) {
    Tars& t = g_tars;
    const LONG64 now = Clock();
    const double dt = t.last && now > t.last ? static_cast<double>(now - t.last) / static_cast<double>(g_echo.freq) : 0;
    t.last = now;
    if (!t.on) return;
    if (t.dead || g_echo.on_title) {
        for (int i = 0; i < kTars; ++i) t.mine[i] = {}, TarGoes(t, nullptr, i, false);
        return;
    }
    bool any = false;
    for (const TarHere& h : t.here) any = any || h.number;
    if (!g_two_pcs && !any) return;
    Guarded(&t.dead, "the tar around a caught player", [&] {
        BYTE *const m = Global(kGroundManager), *const co = Global(kAreaCoordinator), *const sam = static_cast<BYTE*>(g_echo.sam_entity);
        const BYTE *const rings = Global(kHunterRings), *const areas = Global(kBossAreas);
        const bool ready = m && co && co[0xA8] && sam && g_echo.sam_model;
        if (!ready || !world)
            for (TarRow& r : t.mine) r = {};
        if (!ready) return;
        double me[3];
        memcpy(me, sam + 0xE8, 24);
        const uint32_t area = Rd<uint16_t>(co, 0x52);
        const bool open = g_two_pcs && g_pair.open, fight = areas && Rd<const BYTE*>(areas, 0x20);
        if (world && open) TarsTell(t, m, me, area, rings && Rd<int>(rings, 0x50) > 0 && !fight, now);
        else for (TarRow& r : t.mine) r = {};
        TarsShow(t, m, me, area, open && world, dt > 0.1 ? 0.1 : dt);
    });
}
inline void PrepareTar() {
    static const struct { uint32_t at; BYTE n, bytes[16]; } known[] = {
        {kTarAdd + 0x1E, 7, {0x48, 0x8B, 0x2D, 0xB3, 0x4C, 0x38, 0x04}},
        {kTarAdd + 0x3B, 5, {0xB9, 0xD0, 0x00, 0x00, 0x00}},
        {kTarTake + 0xB, 7, {0x48, 0x8D, 0x99, 0x60, 0x21, 0x01, 0x00}},
        {kTarTake + 0x63, 7, {0x44, 0x39, 0xB7, 0xC8, 0x00, 0x00, 0x00}},
    };
    bool same = true;
    for (const auto& k : known) same = same && !memcmp(g_echo.base + k.at, k.bytes, k.n);
    g_tars.on = same;
}
inline void LogTar() {
    const Tars& t = g_tars;
    if (g_log_now && (!t.on || t.dead || t.told || t.made || t.refused))
        g_log_now("tar%s%s: told %d, made here for him %d, taken away %d, refused %ld", t.on ? "" : " (OFF: the game's code differs)", t.dead ? " (OFF AFTER A FAULT)" : "", t.told, t.made, t.taken, t.refused);
}

}
