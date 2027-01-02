#pragma once

namespace ds2coop {

constexpr int kSceneTable = 56, kSceneRows = 1536, kScenesLent = 256, kScenesMost = 16384, kSceneStorms = 8;
constexpr uint32_t kSceneList = 0x623DF58, kSceneSays = 0x29A940, kSceneFind = 0x2A4A70, kSceneLeaves = 0x29DF20, kSceneAsks = 0x29DE20;
constexpr double kSceneNear = 500, kSceneFar = 600, kScenesStay = 3, kSceneStood = 1, kSceneOut = 3, kSceneComes = 10;

constexpr LONG64 kSceneOwnBits = 1ll << 0 | 1ll << 12 | 1ll << 20;
constexpr LONG64 kSceneInside = 1ll << 3 | 1ll << 6;
constexpr LONG64 kSceneTravels = 1ll << 13 | 1ll << 24 | 1ll << 31;

struct SceneRow {
    BYTE state;
    Id id;
    uint32_t on, what;
};
struct SceneLent { Id id; BYTE now, used; };
struct SceneSeen { Id id; BYTE here, host, own; };
struct HostScenes {
    volatile LONG said = 0, lent_now = 0;
    SceneRow mine[kSceneRows] = {}, his[kSceneRows] = {};
    SceneLent lent[kScenesLent] = {};
    short row_at[kScenesMost] = {};
    LONG64 other[kSceneRows] = {};
    SceneSeen seen[kSceneRows] = {};
    LONG64 busy_at = 0;
    double out[3] = {};
    LONG64 came_at = 0;
    int left_own = 0;
    int row = 0;
    Id storm[kSceneStorms] = {};
    volatile LONG dead = 0, refused = 0;
    LONG64 open_at = 0, looked = 0, storm_look = 0;
    LONG loads = -1;
    int at = 0, told = 0, full = 0, back = 0, own_moves = 0, gone = 0;
    double worst = 0;
    bool on = false;
};
inline HostScenes g_host_scenes;

constexpr uint64_t kSceneOfOrder[2][2] = {{0xD648D225BB5E1085ULL, 0x270B1BE5AB88E293ULL}, {0x1C454C4BE83FCA5CULL, 0xB413F4547BC2EDA6ULL}};
inline bool SceneOfOrder(const Id& id) {
    for (const auto& k : kSceneOfOrder)
        if (id.lo == k[0] && id.hi == k[1]) return true;
    return false;
}
inline bool SceneTableNow(BYTE** first, int* count) {
    BYTE* const all = Rd<BYTE*>(g_echo.base, kSceneList);
    if (!all) return false;
    *first = Rd<BYTE*>(all, 0xE0), *count = Rd<int>(all, 0xEC);
    return *first && *count > 0 && *count <= kScenesMost;
}
inline BYTE* SceneIn(const BYTE* entry) { return Rd<uint32_t>(entry, 0x20) ? Rd<BYTE*>(entry, 0) : nullptr; }
inline BYTE* SceneOf(const Id& id) {
    Id ask = id;
    BYTE* const s = Call<BYTE*>(kSceneFind, nullptr, &ask);
    return s && IdOf(s) == id && Rd<const void*>(s, 0x408) ? s : nullptr;
}
inline void SceneTold(BYTE* scene, bool on) { Call<void>(kSceneSays, static_cast<BYTE*>(scene + 0x78), Rd<void*>(scene, 0x408), nullptr, static_cast<uint8_t>(on)), InterlockedIncrement(&g_host_scenes.said); }
inline double SceneApart(const BYTE* scene, const double to[3]) { return hypot(Rd<double>(scene, 0x20) - to[0], Rd<double>(scene, 0x28) - to[1]); }
inline bool SceneHolds(const BYTE* scene, const void* what) {
    const BYTE* const c = Rd<BYTE>(scene, 0x494) == 1 ? Rd<const BYTE*>(scene, 0x230) : nullptr;
    const int n = c ? Rd<int>(c, 0x38) : 0;
    const void* const* const list = c ? Rd<const void* const*>(c, 0x40) : nullptr;
    for (int i = 0; list && i < n && i < 100000; ++i)
        if (list[i] == what) return true;
    return false;
}
inline bool SceneIsStorm(const HostScenes& s, const Id& id) {
    for (const Id& k : s.storm)
        if (k == id) return true;
    return false;
}
inline void SceneStormFound(HostScenes& s, LONG64 now) {
    const void* const place = ds2more::g_storm_place;
    if (!place || now - s.storm_look < g_echo.freq || now - ds2more::g_storm_at > g_echo.freq) return;
    s.storm_look = now;
    BYTE* first;
    int count;
    if (!SceneTableNow(&first, &count)) return;
    for (int i = 0; i < count; ++i) {
        const BYTE* const scene = SceneIn(first + static_cast<size_t>(i) * 0x28);
        if (!scene || !Rd<const void*>(scene, 0x408) || !SceneHolds(scene, place)) continue;
        const Id id = IdOf(scene);
        if (SceneIsStorm(s, id)) return;
        for (Id& k : s.storm)
            if (None(k)) return void((k = id, Event("the host's scenes: %08X brings a sandstorm", Short(id))));
        return;
    }
}
inline void HostSceneNow(HostScenes& s, int row, bool on, LONG64 now) {
    SceneRow& r = s.mine[row];
    if ((r.on != 0) == on) s.other[row] = 0;
    else if (!s.other[row]) s.other[row] = now;
    else if (SecondsOf(now - s.other[row]) >= kSceneStood) r.on = on, s.other[row] = 0;
}
inline void TellScene(HostScenes& s, const Id& id, bool on, uint32_t what, short* row_at = nullptr, LONG64 now = 0) {
    if (row_at && *row_at) {
        SceneRow& r = s.mine[*row_at - 1];
        if (r.state == 2 && r.id == id && r.what == what) return now ? HostSceneNow(s, *row_at - 1, on, now) : void(r.on = on);
    }
    SceneRow* room = nullptr;
    for (SceneRow& r : s.mine) {
        if (r.state == 2 && r.id == id) {
            if (row_at) *row_at = static_cast<short>(&r - s.mine + 1);
            if (now && r.what == what) return HostSceneNow(s, static_cast<int>(&r - s.mine), on, now);
            return void((r.on = on, r.what = what));
        }
        if (!r.state && !room) room = &r;
    }
    if (!room) return void(++s.full);
    s.other[room - s.mine] = 0, room->id = id, room->on = on, room->what = what, MemoryBarrier(), room->state = 2, ++s.told;
    if (row_at) *row_at = static_cast<short>(room - s.mine + 1);
}
inline bool SceneAsked(const HostScenes& s, const Id& id) {
    for (const SceneRow& r : s.his)
        if (r.state == 2 && r.what == 2 && r.id == id) return true;
    return false;
}
inline void HostTellsScenes(HostScenes& s, const double my[3], const double* his, LONG64 now, bool busy) {
    const auto apart = [&](const BYTE* scene) { const double a = SceneApart(scene, my), b = his ? SceneApart(scene, his) : a; return a < b ? a : b; };
    BYTE* first;
    int count;
    if (!SceneTableNow(&first, &count)) return;
    for (int n = 0; n < kSceneRows / 8; ++n, s.row = (s.row + 1) % kSceneRows) {
        SceneRow& r = s.mine[s.row];
        if (r.state != 2) continue;
        const BYTE* const scene = SceneOf(r.id);
        if (busy && scene && SceneApart(scene, s.out) < kSceneNear) continue;
        if (!scene || r.what != 1 || (!(apart(scene) < kSceneFar) && !SceneIsStorm(s, r.id) && !SceneAsked(s, r.id))) { r = {}, s.other[s.row] = 0; continue; }
        HostSceneNow(s, s.row, Rd<BYTE>(scene, 0x419) != 0, now);
    }
    if (s.at >= count) s.at = 0;
    for (const int end = s.at + 400 < count ? s.at + 400 : count; s.at < end; ++s.at) {
        const BYTE* const scene = SceneIn(first + static_cast<size_t>(s.at) * 0x28);
        if (!scene || !Rd<const void*>(scene, 0x408) || (busy && SceneApart(scene, s.out) < kSceneNear)) continue;
        const Id id = IdOf(scene);
        if (apart(scene) < kSceneNear || SceneIsStorm(s, id)) TellScene(s, id, Rd<BYTE>(scene, 0x419) != 0, 1, &s.row_at[s.at], now);
    }
    for (const SceneRow& r : s.his)
        if (r.state == 2 && r.what == 2)
            if (const BYTE* const scene = SceneOf(r.id)) TellScene(s, r.id, Rd<BYTE>(scene, 0x419) != 0, 1, nullptr, now);
}
inline void SceneBack(HostScenes& s, SceneLent& l) {
    if (BYTE* const scene = SceneOf(l.id)) {
        const BYTE before = Rd<BYTE>(scene, 0x419);
        Call<void>(kSceneLeaves, scene), Call<void>(kSceneAsks, scene, static_cast<BYTE*>(scene + 0x540));
        const BYTE own = Rd<BYTE>(scene, 0x419);
        if (own != before) scene[0x419] = before, SceneTold(scene, own != 0);
    }
    l = {}, ++s.back;
}
inline void GuestFollowsScenes(HostScenes& s, bool open, LONG64 now) {
    if (open) s.open_at = now;
    for (SceneRow& r : s.mine)
        if (r.state == 2 && r.what != 2) r = {};
    for (const Id& k : s.storm)
        if (!None(k)) TellScene(s, k, false, 2);
    const bool inside = g_echo.s.bits0 & kSceneInside && !BrokenOnPurpose(kBreakOwnScenes);
    const bool stays = open || (s.open_at && SecondsOf(now - s.open_at) < kScenesStay);
    for (SceneLent& l : s.lent) {
        if (!l.used) continue;
        bool told = false;
        for (const SceneRow& r : s.his) told = told || (r.state == 2 && r.what == 1 && r.id == l.id && !BrokenOnPurpose(kBreakHostScenes));
        if (told && inside && !SceneIsStorm(s, l.id)) {
            const Id id = l.id;
            SceneBack(s, l);
            for (SceneSeen& k : s.seen)
                if (k.id == id) k = {};
            continue;
        }
        if (!(told ? stays : !open && stays)) SceneBack(s, l);
    }
    int lent = 0;
    const bool busy = s.busy_at && SecondsOf(now - s.busy_at) < kSceneOut && !BrokenOnPurpose(kBreakOwnScenes);
    const bool came = s.came_at && SecondsOf(now - s.came_at) < kSceneComes;
    bool any_own = false;
    for (const SceneSeen& k : s.seen) any_own = any_own || k.own;
    if (open && !BrokenOnPurpose(kBreakHostScenes))
        for (int i = 0; i < kSceneRows; ++i) {
            const SceneRow& r = s.his[i];
            SceneSeen& k = s.seen[i];
            if (r.state != 2 || r.what != 1) {
                if (!k.own) k = {};
                continue;
            }
            if (SceneOfOrder(r.id)) continue;
            BYTE* const scene = SceneOf(r.id);
            if (!scene) { ++s.gone, k = {}; continue; }
            const bool storm = SceneIsStorm(s, r.id);
            const bool want = r.on != 0, here = Rd<BYTE>(scene, 0x419) != 0;
            if (!(k.id == r.id)) {
                bool own = false;
                if (any_own)
                    for (SceneSeen& o : s.seen)
                        if (o.own && o.id == r.id) own = here != want, o = {};
                k = {r.id, here, want, own};
            } else if ((k.host != 0) != want) k.host = want, k.own = 0;
            else if ((k.here != 0) != here) ++s.own_moves, k.own = here != want && busy && !came, s.left_own += k.own;
            if ((k.own && storm && !busy) || BrokenOnPurpose(kBreakOwnScenes)) k.own = 0;
            k.here = here;
            if (here == want || k.own || busy) continue;
            SceneLent *l = nullptr, *room = nullptr;
            for (SceneLent& e : s.lent) {
                if (e.used && e.id == r.id) l = &e;
                if (!e.used && !room) room = &e;
            }
            if (!l) {
                if (!room) { ++s.full; continue; }
                *room = {r.id, 0, 1}, l = room;
                Event("the host's scenes: %08X %s here as at the host", Short(r.id), want ? "runs" : "is off");
            }
            l->now = want, SceneTold(scene, want), k.here = Rd<BYTE>(scene, 0x419) != 0;
        }
    else
        for (SceneSeen& k : s.seen)
            if (!k.own) k = {};
    for (const SceneLent& l : s.lent) lent += l.used;
    s.lent_now = lent;
}
inline void HostScenesStep(bool world) {
    HostScenes& s = g_host_scenes;
    if (!s.on || s.dead) return;
    Guarded(&s.dead, "the scenes of the host's world", [&] {
        const LONG64 now = Now();
        if (s.loads != ds2more::g_fact_loads) {
            s.loads = ds2more::g_fact_loads, memset(static_cast<void*>(s.lent), 0, sizeof(s.lent)), s.at = 0, s.open_at = 0, s.lent_now = 0;
            for (SceneRow& r : s.mine) r = {};
            for (SceneSeen& k : s.seen) k = {};
            for (LONG64& o : s.other) o = 0;
        }
        if (g_echo.s.bits0 & (kLeaveBits | kSceneOwnBits)) s.busy_at = now;
        if (g_echo.s.bits0 & kSceneTravels) s.came_at = now;
        const SkyIn line = SkyInNow(world && g_echo.sam_model);
        if (!line.world || !g_echo.sam_entity || g_echo.on_title || ds2more::g_story_visits) return;
        SceneStormFound(s, now);
        if (line.guest) {
            if (kSeat != 1 || now - s.looked < g_echo.freq / 5) return;
            s.looked = now, GuestFollowsScenes(s, line.two && line.open && line.his_at && line.micro - line.his_at <= kWordFor, now);
        } else if (line.tells && line.two && !(g_echo.s.bits0 & kSceneTravels)) {
            double my[3];
            const bool busy = s.busy_at && SecondsOf(now - s.busy_at) < kSceneOut;
            memcpy(my, static_cast<const BYTE*>(g_echo.sam_entity) + 0xE8, sizeof(my));
            if (!busy || !(s.out[0] || s.out[1])) memcpy(s.out, my, sizeof(my));
            HostTellsScenes(s, my, g_show.at[0] || g_show.at[1] ? g_show.at : nullptr, now, busy);
        }
        const double took = SecondsOf(Now() - now) * 1e6;
        if (took > s.worst) s.worst = took;
    });
}

constexpr Field kSceneSent[] = {{offsetof(SceneRow, id), 24, false}};
inline void SetSceneTable(Tables* all, const TableSet& in) {
    SceneRow* const rows = in.shells == g_shots.his ? g_host_scenes.his : g_net.mine.shells && in.shells == g_net.mine.shells ? g_host_scenes.mine : nullptr;
    if (!rows || all->tables < 17 || all->tables > kSceneTable) return;
    FillTables(all, kSceneTable);
    Table& t = all->table[kSceneTable];
    all->tables = kSceneTable + 1;
    t.first = reinterpret_cast<BYTE*>(rows), t.stride = sizeof(SceneRow), t.slots = kSceneRows, t.field = kSceneSent, t.fields = ARRAYSIZE(kSceneSent), t.with = nullptr;
    t.live = [](const Table&, const BYTE* e, int, uint64_t* key) { return *key = As<SceneRow>(e).id.lo ^ As<SceneRow>(e).id.hi | 1, As<SceneRow>(e).state == 2; };
    t.begin = [](const Table&, BYTE* e) { As<SceneRow>(e).state = 1; };
    t.good = [](const Table&, const BYTE* e) {
        const SceneRow& r = As<SceneRow>(e);
        const bool good = !None(r.id) && r.on <= 1 && r.what >= 1 && r.what <= 2;
        if (!good) InterlockedIncrement(&g_host_scenes.refused);
        return good;
    };
    t.ready = [](const Table&, BYTE* e, uint64_t) { MemoryBarrier(), As<SceneRow>(e).state = 2; };
    t.end = [](const Table&, BYTE* e) { As<SceneRow>(e) = {}; };
}
inline void PrepareHostScenes() {
    static const BYTE says[] = {0x48, 0x89, 0x5C, 0x24, 0x08, 0x48, 0x89, 0x6C, 0x24, 0x10, 0x48, 0x89, 0x74, 0x24, 0x18, 0x57}, find[] = {0x48, 0x89, 0x5C, 0x24, 0x08, 0x48, 0x89, 0x6C, 0x24, 0x10},
                      leaves[] = {0x4C, 0x8B, 0xDC, 0x56, 0x48, 0x83, 0xEC, 0x60}, asks[] = {0x4C, 0x8B, 0xDC, 0x55, 0x48, 0x83, 0xEC, 0x60},
                      list[] = {0x48, 0x8B, 0x2D, 0xBA, 0x94, 0xF9, 0x05}, note[] = {0x48, 0x83, 0xC1, 0x88};
    const BYTE* const b = g_echo.base;
    g_host_scenes.on = !memcmp(b + kSceneSays, says, sizeof(says)) && !memcmp(b + kSceneFind, find, sizeof(find)) && !memcmp(b + kSceneLeaves, leaves, sizeof(leaves)) && !memcmp(b + kSceneAsks, asks, sizeof(asks)) &&
                       !memcmp(b + 0x2A4A97, list, sizeof(list)) && !memcmp(b + 0x29AA60, note, sizeof(note));
    if (!g_host_scenes.on) Event("the host's scenes: the game's code differs: a sandstorm or a facility can look different for a guest");
}
inline void LogHostScenes() {
    const HostScenes& s = g_host_scenes;
    int told = 0, storms = 0;
    for (const SceneRow& r : s.mine) told += r.state == 2;
    for (const Id& k : s.storm) storms += !None(k);
    if (g_log_now) g_log_now("the host's scenes%s%s: told now %d (in all %d, sandstorms known %d) | put as at the host now %ld, said %ld times, given back %d, moved by his own game meanwhile %d, left to him %d | no room %d, not known here %d, refused %ld, worst step %.0f us",
                             s.on ? "" : " (OFF: the game's code differs)", s.dead ? " (OFF AFTER A FAULT)" : "", told, s.told, storms, s.lent_now, s.said, s.back, s.own_moves, s.left_own, s.full, s.gone, s.refused, s.worst);
}

}
