#pragma once

namespace ds2coop {

constexpr uint32_t kWearLose = 0x128A5F0;
constexpr uint32_t kWearRemove = 0x127F5F0;
constexpr uint32_t kWearGone = 0x127EE70;
constexpr uint32_t kWearGive = 0x128D010;
constexpr uint32_t kWearSum = 0x128DA60;
constexpr uint32_t kWearLevel = 0x128DFA0;
constexpr uint32_t kWearStrengthIs = 0x128A3B0, kWearStrengthSet = 0x127FD10, kWearRepair = 0x127FBC0;
constexpr int kWearTable = 23, kMostMaterial = 1000000000;
constexpr int kWearCalm = 2;

struct BuildWear {
    BYTE state;
    bool known;
    int copy;
    float seen, want;
    int had[6];
    LONG64 at;
    uint32_t number;
    uint32_t run;
    float life;
    float done;
    int level;
    int given[6];
    int taken[6];
};
struct WearDone { uint32_t number, run; float life; int given[6]; };
struct Wears {
    BuildWear mine[kBuilds * 2] = {}, his[kBuilds * 2] = {};
    WearDone done[kBuilds] = {};
    Detour wear, remove, gone;
    bool on = false;
    volatile LONG dead = 0, hook_dead = 0, refused = 0, no_weather = 0, not_taken = 0, unsaid = 0;
    unsigned turn = 0;
    uint32_t runs = 0;
    int asked = 0, repaired = 0, hit = 0, put_in = 0, set = 0, filled = 0, levels = 0;
};
inline Wears g_wears;

inline bool GoodWear(const BuildWear& e, bool copy) {
    if (e.number < kFirstNumber || e.number > 0x7FFFFFFF || e.level < 0 || e.level > 9 || !(fabsf(e.done) < 1e8f) || !(fabsf(e.life) < 1e8f)) return false;
    if (copy ? !e.run : !(e.life >= 0 && e.life < 1e7f)) return false;
    for (int i = 0; i < 6; ++i)
        if (e.given[i] < 0 || e.given[i] > kMostMaterial || e.taken[i] < 0 || e.taken[i] > kMostMaterial) return false;
    return true;
}
constexpr Field kWearSent[] = {{offsetof(BuildWear, number), sizeof(BuildWear) - offsetof(BuildWear, number), false}};
inline void SetWearTableAt(Tables* all, BuildWear* wears, Wears* with) {
    if (!wears || all->tables < 17 || all->tables > kWearTable) return;
    static BYTE nothing[8];
    for (int i = all->tables; i < kWearTable; ++i) {
        Table& t = all->table[i];
        if (t.first) continue;
        t.first = nothing, t.stride = 8, t.slots = 1;
        t.live = [](const Table&, const BYTE*, int, uint64_t* key) { return *key = 0, false; };
        t.good = [](const Table&, const BYTE*) { return false; };
        t.begin = t.end = NothingToDo, t.ready = [](const Table&, BYTE*, uint64_t) {};
    }
    Table& t = all->table[kWearTable];
    all->tables = kWearTable + 1;
    t.first = reinterpret_cast<BYTE*>(wears), t.stride = sizeof(BuildWear), t.slots = kBuilds * 2, t.field = kWearSent, t.fields = 1, t.with = with;
    t.live = [](const Table&, const BYTE* e, int, uint64_t* key) { return *key = As<BuildWear>(e).number | 1ull << 63, As<BuildWear>(e).state == 2; };
    t.begin = [](const Table&, BYTE* e) { As<BuildWear>(e).state = 0; };
    t.good = [](const Table& tb, const BYTE* e) {
        const bool good = GoodWear(As<BuildWear>(e), (e - tb.first) / tb.stride >= kBuilds);
        if (!good) InterlockedIncrement(&static_cast<Wears*>(tb.with)->refused);
        return good;
    };
    t.ready = [](const Table&, BYTE* e, uint64_t) { As<BuildWear>(e).state = 2; };
    t.end = [](const Table&, BYTE* e) { As<BuildWear>(e) = {}; };
}
inline void SetWearTable(Tables* all, const TableSet& in) {
    SetWearTableAt(all, in.shells == g_shots.his ? g_wears.his : g_net.mine.shells && in.shells == g_net.mine.shells ? g_wears.mine : nullptr, &g_wears);
}

inline BYTE* BuildAt(BYTE* m, int number) {
    BYTE* const o = Call<BYTE*>(kBuildFind, m, number);
    if (!o || o[0x3CC] || !Rd<void*>(o, 0x38) || !Rd<void*>(o, 0xA0)) return nullptr;
    const BYTE *const t = Rd<BYTE*>(o, 0), *const b = g_echo.base;
    return Rd<const BYTE*>(t, 0x68) == b + kWearStrengthIs && Rd<const BYTE*>(t, 0xD8) == b + kWearStrengthSet && Rd<const BYTE*>(t, 0xA0) == b + kWearRepair ? o : nullptr;
}
inline void WearMaterials(BYTE* o, int* sum) {
    const int nobody = 0;
    Call<void>(kWearSum, o, sum, &nobody, static_cast<BYTE>(0));
}
inline bool AnyOf(const int* v) { return v[0] || v[1] || v[2] || v[3] || v[4] || v[5]; }

inline void WearOfMine(Wears& w, const Build& b, int i, BYTE* m, const BuildIn& in) {
    BuildWear& e = w.mine[i];
    if (b.state != 2) return void(e.state = 0);
    BYTE* const o = BuildAt(m, static_cast<int>(b.number));
    if (!o) return;
    const BuildWear& ask = w.his[kBuilds + i];
    WearDone& d = w.done[i];
    if (d.number != b.number) d = {}, d.number = b.number;
    if (ask.state == 2 && ask.number == b.number) {
        if (d.run != ask.run) d = {}, d.number = b.number, d.run = ask.run;
        int more[6];
        bool less = false;
        for (int k = 0; k < 6; ++k) more[k] = ask.given[k] - d.given[k], less = less || more[k] < 0;
        if (AnyOf(more) && !less) {
            memcpy(d.given, ask.given, sizeof(d.given)), ++w.put_in;
            Call<void>(kWearGive, o, static_cast<const int*>(more), static_cast<BYTE>(1));
            w.levels += Call<bool>(kWearLevel, o, static_cast<BYTE>(0));
        }
        const float change = ask.life - d.life;
        if (change != 0) {
            d.life = ask.life, ++(change > 0 ? w.repaired : w.hit);
            if (change > 0) reinterpret_cast<void (*)(BYTE*, float)>(Rd<void*>(Rd<BYTE*>(o, 0), 0xA0))(o, change);
            else Call<void>(kWearLose, o, change, static_cast<BYTE>(5));
        }
    }
    BuildWear n = e;
    n.number = b.number, n.run = d.run, n.done = d.life, n.life = Rd<float>(o, 0x218), n.level = o[0x3F5];
    memcpy(n.taken, d.given, sizeof(n.taken));
    WearMaterials(o, n.given);
    const bool same = e.state == 2 && e.number == n.number && e.run == n.run && e.done == n.done && e.level == n.level && !memcmp(e.given, n.given, sizeof(n.given)) && !memcmp(e.taken, n.taken, sizeof(n.taken));
    if (!same || n.life != e.seen) e.seen = n.life, e.at = in.now;
    const float most = Rd<float>(Rd<const BYTE*>(o, 0xA0), 0x1F4 + static_cast<size_t>(o[0x3F5]) * 4), shows = most > 100 && most < 1e7f ? most / 100 : 1;
    const float off = fabsf(n.life - e.life);
    if (same && (off == 0 || (off < shows && (n.life > 0) == (e.life > 0) && in.now - e.at < g_echo.freq * kWearCalm))) return;
    n.state = 2, n.seen = n.life, n.at = in.now, e = n;
}
inline void WearOfHis(Wears& w, const Build& b, int i, BYTE* m, const BuildIn& in) {
    BuildWear& a = w.mine[kBuilds + i];
    if (b.state != 2 || !b.number_here || !b.stood) return void(a.state = 0);
    if (a.state != 2 || a.number != b.number || a.copy != b.number_here) {
        a = {}, a.number = b.number, a.copy = b.number_here;
        a.run = static_cast<uint32_t>(in.now / (g_echo.freq / 1000 + 1)) + ++w.runs, a.run += !a.run, a.state = 2;
    }
    BYTE* const o = BuildAt(m, b.number_here);
    if (!o) return;
    int have[6];
    WearMaterials(o, have);
    if (a.known) {
        const float change = Rd<float>(o, 0x218) - a.seen;
        bool did = fabsf(change) > 0.01f;
        if (did) a.life += change;
        for (int k = 0; k < 6; ++k)
            if (have[k] > a.had[k] && a.given[k] < kMostMaterial - (have[k] - a.had[k])) a.given[k] += have[k] - a.had[k], did = true;
        w.asked += did;
    }
    if (const BuildWear& s = w.his[i]; s.state == 2 && s.number == b.number) {
        const bool heard = s.run == a.run;
        int more[6];
        for (int k = 0; k < 6; ++k) more[k] = s.given[k] + a.given[k] - (heard ? s.taken[k] : 0) - have[k];
        if (AnyOf(more)) Call<void>(kWearGive, o, static_cast<const int*>(more), static_cast<BYTE>(1)), ++w.filled;
        if (o[0x3F5] != s.level && (heard ? !memcmp(a.given, s.taken, sizeof(s.taken)) : !AnyOf(a.given))) w.levels += Call<bool>(kWearLevel, o, static_cast<BYTE>(0));
        const float now = Rd<float>(o, 0x218), is = s.life + a.life - (heard ? s.done : 0), want = is > 0 ? is : 0;
        if (fabsf(want - now) > 0.01f && !(a.known && want == a.want && now == a.seen))
            reinterpret_cast<void (*)(BYTE*, float)>(Rd<void*>(Rd<BYTE*>(o, 0), 0xD8))(o, want), ++w.set;
        a.want = want;
    }
    WearMaterials(o, a.had), a.seen = Rd<float>(o, 0x218), a.known = true;
}
inline void WearStep(Wears& w, const Builds& b, const BuildIn& in) {
    BYTE* const m = Global(kBuildings);
    if (!in.world || !m || m != b.manager) return;
    ++w.turn;
    for (int i = static_cast<int>(w.turn % 16); i < kBuilds; i += 16) {
        if (in.tells) WearOfMine(w, b.mine[i], i, m, in);
        WearOfHis(w, b.his[i], i, m, in);
    }
}
inline void WearStep(bool world) {
    if (!g_wears.on || !g_builds.on || g_builds.dead) return;
    const BuildIn in = BuildInNow(world);
    Guarded(&g_wears.dead, "strength of the shared buildings", [&] { if (!g_wears.dead) WearStep(g_wears, g_builds, in); });
}

inline bool IsCopy(const Builds& b, const BYTE* o) {
    if (!o || o[0x30] != 2 || Rd<uint64_t>(o, 0x58) || Rd<uint64_t>(o, 0x60)) return false;
    const int number = Rd<int>(o, 0x70);
    if (!number) return false;
    for (const Build& e : b.his)
        if (e.number_here == number) return true;
    for (const BuildGone& g : b.gone)
        if (g.until && g.number == number) return true;
    return false;
}
inline bool WearKept(Wears& w, const Builds& b, const BYTE* o, BYTE reason) { return reason >= 1 && reason <= 3 && IsCopy(b, o) && InterlockedIncrement(&w.no_weather); }
inline bool RemoveKept(Wears& w, const Builds& b, const BYTE* o, BYTE reason) { return reason == 1 && IsCopy(b, o) && InterlockedIncrement(&w.not_taken); }
inline void BuildLoseHook(BYTE* o, float change, BYTE reason) {
    bool kept = false;
    __try {
        kept = !g_wears.hook_dead && WearKept(g_wears, g_builds, o, reason);
    } __except (FeatureFault(GetExceptionInformation(), &g_wears.hook_dead, "wear of a building")) {
    }
    if (!kept) reinterpret_cast<void (*)(BYTE*, float, BYTE)>(g_wears.wear.call_original)(o, change, reason);
}
inline void BuildDownHook(BYTE* o, BYTE reason, BYTE animation, BYTE log) {
    bool kept = false;
    __try {
        kept = !g_wears.hook_dead && RemoveKept(g_wears, g_builds, o, reason);
    } __except (FeatureFault(GetExceptionInformation(), &g_wears.hook_dead, "taking down a building")) {
    }
    if (!kept) reinterpret_cast<void (*)(BYTE*, BYTE, BYTE, BYTE)>(g_wears.remove.call_original)(o, reason, animation, log);
}
inline bool GoesQuietly(const Builds& b, const BYTE* o) {
    const int number = o && o[0x30] == 2 ? Rd<int>(o, 0x70) : 0;
    if (!number) return false;
    for (const BuildGone& g : b.gone)
        if (g.number == number && g.tries) return true;
    return StandingGoes(number);
}
inline void BuildGoneHook(BYTE* o, BYTE reason, BYTE animation, BYTE log) {
    __try {
        if (log && !g_wears.hook_dead && GoesQuietly(g_builds, o)) log = 0, InterlockedIncrement(&g_wears.unsaid);
    } __except (FeatureFault(GetExceptionInformation(), &g_wears.hook_dead, "a building goes")) {
    }
    reinterpret_cast<void (*)(BYTE*, BYTE, BYTE, BYTE)>(g_wears.gone.call_original)(o, reason, animation, log);
}
inline void PrepareWear(NearPage& page) {
    static const struct { uint32_t at; BYTE n, bytes[16]; } known[] = {
        {0x128A5F0, 16, {0x48, 0x8B, 0xC4, 0x55, 0x53, 0x56, 0x57, 0x41, 0x54, 0x41, 0x55, 0x41, 0x56, 0x48, 0x8D, 0x68}},
        {0x127F5F0, 16, {0x40, 0x53, 0x48, 0x83, 0xEC, 0x30, 0x48, 0x8B, 0x41, 0x38, 0x48, 0x89, 0x6C, 0x24, 0x48, 0x48}},
        {0x127EE70, 16, {0x48, 0x89, 0x5C, 0x24, 0x18, 0x55, 0x56, 0x57, 0x41, 0x54, 0x41, 0x55, 0x41, 0x56, 0x41, 0x57}},
        {0x127F0D2, 5, {0x80, 0x7C, 0x24, 0x48, 0x00}},
        {0x128D010, 16, {0x48, 0x8B, 0xC4, 0x53, 0x57, 0x48, 0x81, 0xEC, 0x88, 0x01, 0x00, 0x00, 0x48, 0x89, 0x70, 0xE8}},
        {0x128D051, 6, {0x01, 0x87, 0x80, 0x02, 0x00, 0x00}},
        {0x128D0A9, 3, {0x45, 0x84, 0xFF}},
        {0x128DA60, 16, {0x48, 0x89, 0x5C, 0x24, 0x08, 0x48, 0x89, 0x6C, 0x24, 0x10, 0x48, 0x89, 0x74, 0x24, 0x18, 0x48}},
        {0x128DFA0, 16, {0x48, 0x89, 0x5C, 0x24, 0x08, 0x48, 0x89, 0x74, 0x24, 0x10, 0x57, 0x48, 0x83, 0xEC, 0x20, 0x48}},
        {0x128E002, 6, {0x88, 0x8F, 0xF5, 0x03, 0x00, 0x00}},
        {0x128A3B0, 9, {0xC5, 0xFA, 0x10, 0x81, 0x18, 0x02, 0x00, 0x00, 0xC3}},
        {0x127FD10, 16, {0x48, 0x89, 0x5C, 0x24, 0x10, 0x57, 0x48, 0x83, 0xEC, 0x70, 0x48, 0x8B, 0x41, 0x68, 0x33, 0xFF}},
        {0x127FBC0, 16, {0x48, 0x89, 0x5C, 0x24, 0x08, 0x57, 0x48, 0x83, 0xEC, 0x50, 0x48, 0x8B, 0x01, 0x48, 0x8B, 0xD9}},
    };
    Wears& w = g_wears;
    w.on = false;
    for (const auto& k : known)
        if (memcmp(g_echo.base + k.at, k.bytes, k.n)) return;
    const size_t used = page.used;
    w.on = w.wear.Prepare(page, g_echo.base + kWearLose, reinterpret_cast<const void*>(&BuildLoseHook), 13) && w.remove.Prepare(page, g_echo.base + kWearRemove, reinterpret_cast<const void*>(&BuildDownHook), 6) &&
           w.gone.Prepare(page, g_echo.base + kWearGone, reinterpret_cast<const void*>(&BuildGoneHook), 8);
    if (!w.on) page.used = used, w.wear = {}, w.remove = {}, w.gone = {};
}
inline void OpenWear() {
    Wears& w = g_wears;
    if (!w.on || (w.wear.Enable() && w.remove.Enable() && w.gone.Enable())) return;
    w.gone.Disable(), w.remove.Disable(), w.wear.Disable(), w.on = false;
}
inline void LogWear() {
    const Wears& w = g_wears;
    if (g_log_now)
        g_log_now("buildings 2%s%s: I did to his %d | done to mine for him: repaired %d, hit %d, materials %d | his copies here: strength set %d, materials set %d, not taken down %ld, went without a word %ld, weather kept off %ld (times the game asked, not changes) | levels worked out %d, refused %ld",
                  w.on ? "" : " (OFF, DIFFERENT CODE)", w.dead || w.hook_dead ? " (OFF AFTER A FAULT)" : "", w.asked, w.repaired, w.hit, w.put_in, w.set, w.filled, w.not_taken, w.unsaid, w.no_weather, w.levels, w.refused);
}

}
