#pragma once

struct LaFall { int steps; double down; bool folds; };
struct LaWorld {
    BdWorld w;
    LaFall fall[256];
    double from[256];
    int near_age[256], going[256], away_for[256];
};
static LaWorld* g_la = nullptr;
static char g_la_lines[16][1024];
static int g_la_said = 0;
static void LaLog(const char* format, ...) {
    va_list args;
    va_start(args, format), _vsnprintf_s(g_la_lines[g_la_said++ % 16], _TRUNCATE, format, args), va_end(args);
}
static void* g_la_table[2][0x60];
static BYTE g_la_kind[0x100], g_la_more[0x900], g_la_a8[0x40], g_la_180[0x40], g_la_text[0x40];
static BYTE g_la_part[0x900], g_la_rope[0x800], g_la_nodes[0xD0 * 4], g_la_list[0x10];

static int LaIndex(const LaWorld& l, const BYTE* o) { return static_cast<int>((o - l.w.object[0]) / static_cast<ptrdiff_t>(sizeof(l.w.object[0]))); }
static void LaDress(LaWorld& l, BYTE* o) {
    const float life = 500;
    o[0x29] = o[0x28] == 0xA ? 3 : 0xE;
    memcpy(o + 0xF0, o + 0x130, 64), memcpy(o + 0x218, &life, 4);
    Put(o, 0xA8, reinterpret_cast<uint64_t>(g_la_a8)), Put(o, 0x180, reinterpret_cast<uint64_t>(g_la_180)), Put(o, 0x1F0, reinterpret_cast<uint64_t>(g_la_text + 8));
    if (o[0x28] == 0xA) Put(o, 0, reinterpret_cast<uint64_t>(g_la_table[0])), o[0x4F6] = 1;
    if (o[0x28] == 0xB) Put(o, 0, reinterpret_cast<uint64_t>(g_la_table[1]));
    l.from[LaIndex(l, o)] = Rd<double>(o, 0x100);
}
static BYTE* LaPlace(LaWorld& l, int kind, double x, LaFall fall = {}) {
    g_la = &l, g_bd = &l.w;
    BYTE* const o = BdAdd(l.w, kind, 1, BdNumber(l.w), x);
    LaDress(l, o), l.fall[LaIndex(l, o)] = fall;
    return o;
}
static void LaRemove(int number) {
    BYTE* const o = BdFind(g_la->w.m, number);
    if (!o) return;
    if (!Rd<void*>(o, 0x38)) { ++g_la->w.wrong; return; }
    if (o[0x28] == 0xA && (o[0x4F4] || o[0x4F5])) return;
    const int i = LaIndex(*g_la, o);
    if (o[0x3CC]) return;
    if (o[0x28] == 0xA) {
        if (!reinterpret_cast<bool (*)(BYTE*, BYTE)>(g_img + 0x12F3BB0)(o, 1)) ++g_la->w.wrong;
        o[0x3CC] = 1, g_la->going[i] = o[0x4F4] ? 240 : 60;
    } else if (o[0x28] == 0xB) {
        o[0x3CC] = 1, g_la->going[i] = 30;
    } else {
        g_la->w.all[i] = nullptr, ++g_la->w.removed;
    }
}
static int g_la_loads = 6;
static void LaStep(LaWorld& l) {
    BdWorld& w = l.w;
    const int n = Rd<int>(w.m, 0x370), none = 0;
    for (int i = 0; i < n; ++i) {
        const BYTE* const d = w.queue[i];
        BYTE* const o = BdAdd(w, d[0x10], d[0x68], Rd<int>(d, 0x6C), Rd<double>(d, 0x18));
        memcpy(o + 0x130, d + 0x18, 60), memcpy(o + 0x32, d + 0x72, 2), memcpy(o + 0x58, d + 0x74, 16), o[0x3F5] = d[0x70];
        LaDress(l, o);
        if (d[0x10] == 0xA) o[0x4F6] = d[0x328], o[0x4FC] = d[0x32A], o[0x4F8] = d[0x68] == 1 ? d[0x32B] : 1, o[0x4E0] = d[0x33C], o[0x4F4] = d[0x32C];
        if (d[0x10] == 0xB) memcpy(o + 0x830, d + 0x700, 4), memcpy(o + 0x840, d + 0x710, 0x30), memcpy(o + 0x898, d + 0x328, 4), memcpy(o + 0x878, d + 0x748, 4);
    }
    memcpy(w.m + 0x370, &none, 4);
    for (int i = 0; i < w.count; ++i) {
        BYTE* const o = w.all[i];
        if (!o) continue;
        if (l.going[i] && !--l.going[i]) { w.all[i] = nullptr, ++w.removed; continue; }
        if (++w.age[i] == 5) Put(o, 0x38, 0x1234560), o[0x34] = 2;
        if (w.age[i] == 5 + g_la_loads) o[0x34] = 3, o[0x4FC] = o[0x28] == 0xA && o[0x30] != 1 ? 1 : o[0x4FC];
        if (w.age[i] < 5 || o[0x30] != 1) continue;
        const int t = ++l.near_age[i];
        if (o[0x28] == 0xA && !o[0x4FC]) {
            const LaFall& f = l.fall[i];
            const double part = f.steps ? static_cast<double>(t < f.steps ? t : f.steps) / f.steps : 1;
            PutD(o, 0x100, l.from[i] - f.down * part * part);
            if (t > f.steps + 10) o[0x4FC] = 1, o[0x4F5] = f.folds, l.going[i] = f.folds ? 240 : 0;
        }
    }
}
static void LaRopeAt(float end, bool set_up, bool at_rest) {
    const float length = 30, start[4] = {1, 2, 3, 3}, stop[4] = {end, 2, -20, -20};
    const uint32_t moving = at_rest ? 0 : 1;
    const int nodes = 2;
    g_la_rope[0x38] = 1, g_la_rope[0x710] = set_up ? 8 : 0;
    memcpy(g_la_rope + 0xAC, &length, 4), memcpy(g_la_rope + 0xE0, start, 16), memcpy(g_la_rope + 0x1B8, &moving, 4);
    memcpy(g_la_list, &nodes, 4), Put(g_la_list, 8, reinterpret_cast<uint64_t>(g_la_nodes)), Put(g_la_rope, 0x140, reinterpret_cast<uint64_t>(g_la_list));
    memcpy(g_la_nodes + 0xD0 + 0x10, stop, 16), memcpy(g_la_rope + 0x120 + 0x78, &nodes, 4);
    Put(g_la_part, 0x310, reinterpret_cast<uint64_t>(g_la_rope + 0x20));
}

static void LadderRehearsal(BYTE* img) {
    const uint32_t stands[] = {0xA19D0, 0xA2E20, kBuildFind, kBuildRemove, kBuildDrop, 0x2206B30};
    const void* const with[] = {reinterpret_cast<const void*>(&BdRoom), reinterpret_cast<const void*>(&BdGrow), reinterpret_cast<const void*>(&BdFind),
                                reinterpret_cast<const void*>(&LaRemove), reinterpret_cast<const void*>(&BdDrop), reinterpret_cast<const void*>(&BdListOf)};
    BYTE keep[6][14], kept_locks[3][8], kept_manager[8];
    for (int i = 0; i < 6; ++i) memcpy(keep[i], img + stands[i], 14), StandIn(stands[i], with[i]);
    const struct { uint32_t at; const void* fn; } locks[] = {{0x2C173C0, reinterpret_cast<const void*>(&TryAcquireSRWLockExclusive)}, {0x2C173E8, reinterpret_cast<const void*>(&AcquireSRWLockExclusive)},
                                                            {0x2C173F0, reinterpret_cast<const void*>(&ReleaseSRWLockExclusive)}};
    memcpy(kept_manager, img + kBuildings, 8);
    for (int i = 0; i < 3; ++i) memcpy(kept_locks[i], img + locks[i].at, 8), SetGlobal(locks[i].at, locks[i].fn);
    const int long_text = 0x13;
    memcpy(g_la_text, &long_text, 4), g_la_more[0x4F6] = 1, Put(g_la_kind, 0x30, reinterpret_cast<uint64_t>(g_la_more));
    for (int k = 0; k < 2; ++k) g_la_table[k][0x68 / 8] = img + 0x128A3B0, g_la_table[k][0x138 / 8] = img + (k ? 0x12EB940 : 0xBB3C0), g_la_table[k][0x118 / 8] = img + (k ? 0x12EB5F0 : 0x12F19F0);

    static LaWorld host, guest;
    static Builds hb, gb;
    static Tables out[2], in[2];
    static Courier way[2], back[2];
    static BYTE empty[8];
    LONG64 now = 20000 * g_echo.freq;
    bool sound = true;
    const auto fresh = [&] {
        g_bd_used = 0, sound = true;
        for (LaWorld* l : {&host, &guest}) {
            memset(static_cast<void*>(l), 0, sizeof(*l)), BdFresh(l->w, l == &host ? 40 : 900);
            for (int at : {0x20 + 0xA * 8, 0x138 + 3 * 8, 0x138 + 4 * 8}) Put(g_bd_config, at, reinterpret_cast<uint64_t>(g_la_kind));
        }
        hb = g_bd_none, gb = g_bd_none;
        for (int i = 0; i < 2; ++i) {
            memset(static_cast<void*>(&out[i]), 0, sizeof(Tables)), memset(static_cast<void*>(&in[i]), 0, sizeof(Tables));
            for (int k = 0; k < 16; ++k)
                for (Table* t : {&out[i].table[k], &in[i].table[k]}) t->first = empty, t->stride = 8, t->slots = 1, t->live = [](const Table&, const BYTE*, int, uint64_t* key) { return *key = 0, false; };
            for (Tables* t : {&out[i], &in[i]}) t->tables = 16;
            SetBuildTableAt(&out[i], i ? gb.mine : hb.mine, i ? &gb : &hb), SetBuildTableAt(&in[i], i ? hb.his : gb.his, i ? &hb : &gb);
            OpenTables(&out[i]), OpenTables(&in[i]), OpenCourier(&way[i]), OpenCourier(&back[i]);
        }
    };
    const auto one = [&](LaWorld& l, Builds& b, bool tells_all) {
        g_la = &l, g_bd = &l.w, SetGlobal(kBuildings, l.w.m);
        BuildIn n = {};
        n.world = n.tells = n.plays = true, n.all = tells_all, n.now = now;
        BuildStep(b, n), LaStep(l);
    };
    const auto run = [&](int steps, auto each) {
        for (int s = 0; s < steps; ++s) {
            now += g_echo.freq / 60;
            one(host, hb, true), one(guest, gb, false);
            for (int i = 0; i < 2; ++i) {
                SendTables(&out[i], &way[i]);
                static BYTE packet[4096];
                const int n = PutParcels(&way[i], now, g_echo.freq / 10, packet, sizeof(packet));
                sound = GetParcels(&back[i], packet, n, false, true) >= 0 && sound;
                while (const Parcel* p = NextParcel(&back[i])) sound = TakeParcel(&in[i], p->data, p->bytes, 0) && sound, Opened(&back[i]);
                const int a = PutParcels(&back[i], now, g_echo.freq / 10, packet, sizeof(packet));
                GetParcels(&way[i], packet, a, true, false);
            }
            each(s);
        }
    };
    const auto quietly = [](int) {};
    const auto copies = [](LaWorld& l, double x, bool solid) {
        int n = 0;
        for (int i = 0; i < l.w.count; ++i)
            if (const BYTE* const o = l.w.all[i]; o && o[0x30] == 2 && fabs(Rd<double>(o, 0xF0) - x) < 0.001) n += !solid || (Rd<void*>(o, 0x38) && o[0x34] == 3 && !o[0x3CC] && !o[0x4F4]);
        return n;
    };
    const auto copy_at = [](LaWorld& l, double x) -> BYTE* {
        for (int i = l.w.count - 1; i >= 0; --i)
            if (BYTE* const o = l.w.all[i]; o && o[0x30] == 2 && !o[0x3CC] && fabs(Rd<double>(o, 0xF0) - x) < 0.001) return o;
        return nullptr;
    };
    const auto height = [](const BYTE* o) { return o ? Rd<double>(o, 0x100) : 1e9; };
    struct Seen { int first = -1, holes = 0; };
    const auto watch = [&](LaWorld& l, double x, int steps) {
        Seen s;
        run(steps, [&](int i) {
            const bool there = copies(l, x, true) > 0;
            if (there && s.first < 0) s.first = i;
            if (!there && s.first >= 0) ++s.holes;
        });
        return s;
    };

    fresh(), run(100, quietly);
    BYTE* mine = LaPlace(guest, 0xA, 1000, {25, 0.02, false});
    Seen seen = watch(host, 1000, 300);
    BYTE* his = copy_at(host, 1000);
    printf("  ladder: stands there after %d steps, holes %d\n", seen.first, seen.holes);
    Check(sound && seen.first >= 0 && seen.first <= 36 + g_la_loads && !seen.holes, "ladder: a ladder the other one places stands here at most 0.6 s after he has built it, and stays");
    Check(his && his[0x28] == 0xA && his[0x4F6] == 1 && his[0x4F8] == 1 && fabs(height(his) - height(mine)) < 0.05 && Rd<uint64_t>(his, 0x58) == 0, "ladder: it is a ladder, shown, at his place, and does not go to the server");
    const int made = hb.made, told = gb.told;
    run(3000, quietly);
    Check(copy_at(host, 1000) == his && hb.made == made && gb.told == told && !hb.removed && !hb.lost && copies(host, 1000, false) == 1, "ladder: for 50 s after that it is neither told nor made again");
    g_la = &guest, g_bd = &guest.w, LaRemove(Rd<int>(mine, 0x70));
    const bool folds = mine[0x4F4] == 1 && mine[0x3CC] == 1;
    run(150, quietly);
    Check(folds && !copies(host, 1000, false), "ladder: he takes it back: the game's own code folds it up with him, and here it is gone too");
    run(400, quietly);
    Check(!guest.w.wrong && !host.w.wrong && hb.made == made && gb.ended == 1 && hb.removed == 1 && !hb.stuck, "ladder: and it does not come back");

    fresh(), run(100, quietly);
    mine = LaPlace(guest, 0xA, 2000, {40, 1.5, false});
    seen = watch(host, 2000, 400), his = copy_at(host, 2000);
    printf("  ladder that falls 0.7 s: after %d steps, holes %d, %.2f m off, made %d\n", seen.first, seen.holes, height(his) - height(mine), hb.made);
    Check(his && fabs(height(his) - height(mine)) < 0.01 && !seen.holes && hb.made == 1, "ladder: one that falls into place is told when it lies still, and made once");
    Check(gb.slowest_told > 0 && gb.slowest_told < 1000 && hb.slowest_stood > 0 && hb.slowest_stood < 500 && !gb.not_still && !hb.blinks && !hb.naps, "ladder: the counters for the log say so");
    Put(his, 0x38, 0), run(3, quietly), Put(his, 0x38, 0x1234560), run(64, quietly), his[0x34] = 2, run(3, quietly), his[0x34] = 3, run(64, quietly);
    Check(hb.blinks == 1 && hb.naps == 1 && copy_at(host, 2000) == his && hb.made == 1, "ladder: a copy whose thing goes for 3 frames and comes back is counted for the log, and not made again");
    void (*const log_was)(const char*, ...) = g_log_now;
    fresh(), run(100, quietly), g_log_now = LaLog, g_la_said = 0;
    mine = LaPlace(guest, 0xA, 3000, {150, 2.0, false});
    seen = watch(host, 3000, 900), his = copy_at(host, 3000);
    printf("  ladder that falls 2.5 s: after %d steps, holes %d, %.2f m off, made %d, left %d\n", seen.first, seen.holes, height(his) - height(mine), hb.made, copies(host, 3000, false));
    g_log_now = log_was;
    for (int i = 0; i < g_la_said && i < 16; ++i) printf("  log: %s\n", g_la_lines[i]);
    Check(g_la_said == 3 && strstr(g_la_lines[0], "NOT ready") && strstr(g_la_lines[1], "stands here") && strstr(g_la_lines[2], "at rest"), "ladder: one line each for told, stands here and at rest");
    Check(seen.first >= 0 && seen.first <= 90 && his && fabs(height(his) - height(mine)) < 0.01, "ladder: one that comes to rest only later stands here where it came to rest");
    Check(!seen.holes && hb.made == 2 && copies(host, 3000, false) == 1, "ladder: the old copy goes only when the new one stands: no moment without a ladder");
    Check(gb.moved == 1 && gb.not_still == 1 && hb.replaced == 1, "ladder: and the log says that it moved after it was told");
    fresh(), run(100, quietly);
    mine = LaPlace(guest, 0xA, 3200, {200, 0.1, false});
    run(100, quietly), his = copy_at(host, 3200);
    const float broken = -5, whole = 500;
    memcpy(mine + 0x218, &broken, 4), run(60, quietly), memcpy(mine + 0x218, &whole, 4), run(300, quietly);
    Check(his && copy_at(host, 3200) == his && hb.made == 1 && gb.odd > 0, "ladder: a record that makes no sense for a moment does not take the copy away");
    fresh(), run(100, quietly);
    LaPlace(guest, 0xA, 3500, {10, 0.3, true});
    int shown = 0;
    run(600, [&](int) { shown += copies(host, 3500, false); });
    Check(!shown && !hb.made && !hb.stuck, "ladder: one that finds no hold and folds up by itself is never told: a copy of it could not be taken away (12F3BF0)");

    fresh(), run(100, quietly);
    g_standing.tells = true, g_standing.open = false, LaPlace(host, 4, 9500), run(200, quietly);
    Check(!hb.told, "ladder: nobody is there: a new building of the host's is not told");
    fresh(), run(100, quietly);
    for (int i = 0; i < 60; ++i) LaPlace(host, 4, 10000 + i * 10);
    g_standing.tells = true, g_standing.open = false, run(300, quietly);
    const bool nobody = !hb.told;
    g_standing.open = g_standing.known = true, g_standing.area = 200, g_standing.at[0] = 10000, g_standing.at[1] = 200, g_standing.at[2] = 30, run(40, quietly);
    const int before = hb.told;
    LaPlace(host, 4, 10900);
    int most = 0, last = hb.told;
    seen = watch(guest, 10900, 14 + g_la_loads);
    run(400, [&](int) { most = hb.told - last > most ? hb.told - last : most, last = hb.told; });
    printf("  towers from before: told %d in 40 steps, the new one after %d steps, most at once %d\n", before, seen.first, most);
    Check(nobody && before <= 16 && seen.first >= 0 && most <= 8 && hb.told == 61, "ladder: what the host built before the other one came is told as slowly as ever, what he builds now at once");
    const int then = hb.told;
    for (int i = 0; i < 40; ++i) LaPlace(host, 4, 20000 + i * 10);
    run(60, quietly);
    const int in_a_second = hb.told - then;
    run(400, quietly);
    Check(in_a_second <= 24 && hb.told == then + 40, "ladder: forty at once keep the pace too");
    g_standing = {};

    fresh(), run(100, quietly);
    BYTE* const tower = LaPlace(guest, 4, 4000);
    seen = watch(host, 4000, 200);
    printf("  watch tower: after %d steps\n", seen.first);
    Check(seen.first >= 0 && seen.first <= 36, "ladder: any other building that is ready at once stands here as soon");
    tower[0x3F5] = 2;
    seen = watch(host, 4000, 900), his = copy_at(host, 4000);
    Check(his && his[0x3F5] == 2 && !seen.holes && copies(host, 4000, false) == 1 && hb.relevelled == 1, "ladder: a building made again for its level: no moment without it");
    tower[0x3F5] = 3;
    run(2000, [&](int) {
        if (hb.relevelled == 2 && guest.w.all[0]) g_la = &guest, g_bd = &guest.w, LaRemove(Rd<int>(tower, 0x70));
    });
    Check(!copies(host, 4000, false) && !hb.stuck && !host.w.wrong, "ladder: taken away while its copy is being made again: both go");
    fresh(), run(100, quietly);
    BYTE* const post = LaPlace(guest, 3, 4500);
    run(200, quietly), post[0x3F5] = 2, g_standing.still = true;
    his = copy_at(host, 4500), seen = watch(host, 4500, 900);
    static Wears guarded;
    const bool kept = !seen.holes && copies(host, 4500, true) == 1 && his == copy_at(host, 4500) && RemoveKept(guarded, hb, his, 1) && WearKept(guarded, hb, his, 2);
    g_standing.still = false, seen = watch(host, 4500, 900), his = copy_at(host, 4500);
    Check(kept && his && his[0x3F5] == 2 && !seen.holes && copies(host, 4500, false) == 1, "ladder: as long as the new one may not be made, the old one stays, and is still a copy that rain and the player here do not touch");
    fresh(), run(100, quietly);
    BYTE* const bridge = LaPlace(guest, 0xC, 4800);
    bridge[0x3B7] = 1;
    seen = watch(host, 4800, 200);
    Check(seen.first >= 60 && seen.first <= 110, "ladder: a building that is still being set up is told after a second, as before");

    fresh(), run(100, quietly), g_standing.still = true;
    LaPlace(guest, 0x15, 4900), run(40, quietly);
    const int soon = gb.told;
    run(80, quietly), g_standing.still = false;
    Check(!soon && gb.told == 1, "ladder: an electric fence is told after a second, as before");

    const auto rope_of = [](const BYTE* o) { return o ? Rd<float>(o, 0x850) : -1.f; };
    for (const bool host_builds : {false, true}) {
        LaWorld &from = host_builds ? host : guest, &to = host_builds ? guest : host;
        Builds& tob = host_builds ? gb : hb;
        fresh(), run(100, quietly);
        LaRopeAt(5, false, false);
        BYTE* const anchor = LaPlace(from, 0xB, 5000);
        run(4, quietly), Put(anchor, 0x430, reinterpret_cast<uint64_t>(g_la_part));
        LaRopeAt(9, true, false), run(16, quietly);
        const bool early = copies(to, 5000, false) > 0;
        LaRopeAt(12, true, true);
        seen = watch(to, 5000, 300), his = copy_at(to, 5000);
        const bool rope = his && rope_of(his) == 12 && Rd<float>(his, 0x858) == -20 && Rd<float>(his, 0x898) == 30 && Rd<float>(his, 0x840) == 1 && his[0x878] == 1 && his[0x87A] == 1;
        printf("  anchor: after %d steps, rope end %.0f\n", seen.first + 20, rope_of(his));
        Check(!early && seen.first >= 0 && seen.first <= 25 && !seen.holes && rope,
              host_builds ? "anchor: the same the other way round" : "anchor: it stands there once its rope lies still, with his rope: start, end and length");
        const int once = tob.made;
        LaRopeAt(20, true, false), run(1200, quietly);
        Check(copy_at(to, 5000) == his && tob.made == once && copies(to, 5000, false) == 1, "anchor: somebody climbs on the rope: the copy is not made again");
        g_la = &from, g_bd = &from.w, LaRemove(Rd<int>(anchor, 0x70)), run(300, quietly);
        Check(!copies(to, 5000, false) && !tob.stuck && !from.w.wrong && !to.w.wrong, "anchor: he takes it away: it goes there too");
    }
    fresh(), run(100, quietly);
    LaRopeAt(5, true, false);
    BYTE* const swinging = LaPlace(guest, 0xB, 6000);
    Put(swinging, 0x430, reinterpret_cast<uint64_t>(g_la_part));
    seen = watch(host, 6000, 300);
    Check(seen.first >= 60 && seen.first <= 110 && hb.made == 1, "anchor: a rope that does not come to rest is waited for one second, not longer");

    static Builds kept_builds;
    kept_builds = g_builds, g_builds = gb, g_log_now = LaLog, g_la_said = 0, LogBuilds(), g_log_now = log_was, g_builds = kept_builds;
    bool when = false;
    for (int i = 0; i < g_la_said && i < 16; ++i)
        if (strstr(g_la_lines[i], "buildings, when")) when = strstr(g_la_lines[i], "asleep 0") != nullptr, printf("  log: %s\n", g_la_lines[i]);
    Check(when, "ladder: the line with the counters is whole");
    g_standing = {};
    for (int i = 0; i < 6; ++i) PutBack(img + stands[i], keep[i], 14);
    for (int i = 0; i < 3; ++i) SetGlobal(locks[i].at, Rd<void*>(kept_locks[i], 0));
    SetGlobal(kBuildings, Rd<void*>(kept_manager, 0));
}
