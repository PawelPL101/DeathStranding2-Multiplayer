#pragma once

namespace ds2coop {

constexpr uint32_t kRoadGive = 0x1305630;
constexpr uint32_t kRoadNow = 0x13055D0;
constexpr uint32_t kMineGive = 0x1302FF0, kMineNow = 0x1302F90;
constexpr uint32_t kRoadCan = 0x128DE00;
constexpr uint32_t kRoadNeeds = 0x12920F0;
constexpr uint32_t kRoadTerminal = 0xDA4590;
constexpr int kRoadTable = 25, kRoads = 512, kRoadTries = 3, kRoadEvents = 60;

enum class RoadWaits { Unknown, Closed, Finished, NotLoaded, Damaged, Terminal, NoRoom, Count };

struct Road {
    BYTE state;
    BYTE tries;
    bool sent;
    BYTE* now;
    const BYTE* object;
    uint64_t name;
    int had[6], had_others[6];
    int owe[6];
    int done[6];
    int asked[6], others[6];
    uint32_t number;
    uint32_t run, to;
    int level;
    int given[6];
};
struct Roads {
    Road mine[kRoads] = {}, his[kRoads] = {};
    BYTE* found[kRoads] = {};
    bool on = false;
    volatile LONG dead = 0, refused = 0;
    LONG64 looked = 0;
    bool away = false;
    uint32_t run = 0, peer = 0, runs = 0;
    int worlds = 0;
    int waits[static_cast<int>(RoadWaits::Count)] = {};
    int known = 0, no_room = 0, told = 0, put_in = 0, arrived = 0, not_taken = 0, raised = 0, again = 0, meetings = 0, odd = 0, events = 0, unmarked = 0;
    int differ = 0, differ_number = 0, differ_mine = 0, differ_his = 0;
};
inline Roads g_roads;

inline bool GoodRoad(const Road& e, bool first) {
    if (!e.run || (first ? e.number != 0 : !e.number || e.number >= kFirstNumber) || e.level < 0 || e.level > 9) return false;
    for (int v : e.given)
        if (v < 0 || v > kMostMaterial || (first && v)) return false;
    return true;
}
constexpr Field kRoadSent[] = {{offsetof(Road, number), sizeof(Road) - offsetof(Road, number), false}};
inline void SetRoadTableAt(Tables* all, Road* roads, Roads* with) {
    if (!roads || all->tables > kRoadTable) return;
    FillTables(all, kRoadTable);
    Table& t = all->table[kRoadTable];
    all->tables = kRoadTable + 1;
    t.first = reinterpret_cast<BYTE*>(roads), t.stride = sizeof(Road), t.slots = kRoads, t.field = kRoadSent, t.fields = 1, t.with = with;
    t.live = [](const Table&, const BYTE* e, int, uint64_t* key) { return *key = As<Road>(e).number | 1ull << 63, As<Road>(e).state == 2; };
    t.begin = [](const Table&, BYTE* e) { As<Road>(e).state = 0; };
    t.good = [](const Table& tb, const BYTE* e) {
        const bool good = GoodRoad(As<Road>(e), e == tb.first);
        if (!good) InterlockedIncrement(&static_cast<Roads*>(tb.with)->refused);
        return good;
    };
    t.ready = [](const Table&, BYTE* e, uint64_t) { As<Road>(e).state = 2; };
    t.end = [](const Table&, BYTE* e) { As<Road>(e) = {}; };
}
inline void SetRoadTable(Tables* all, const TableSet& in) {
    SetRoadTableAt(all, in.shells == g_shots.his ? g_roads.his : g_net.mine.shells && in.shells == g_net.mine.shells ? g_roads.mine : nullptr, &g_roads);
}

inline bool RoadKind(BYTE kind) { return kind == 0xD || kind == 0x19; }
inline bool MineKind(BYTE kind) { return kind == 0x11 || kind == 0x12; }
inline int MineOwnLevel(BYTE* o);
inline BYTE* RoadWayIn(BYTE* o) {
    BYTE* const in = o + (o[0x28] == 0xD ? 0x420 : 0x428);
    const BYTE* const t = Rd<const BYTE*>(in, 0);
    const bool mine = MineKind(o[0x28]);
    return t && Rd<const BYTE*>(t, 0x20) == g_echo.base + (mine ? kMineNow : kRoadNow) && Rd<const BYTE*>(t, 0x28) == g_echo.base + (mine ? kMineGive : kRoadGive) ? in : nullptr;
}
inline void RoadOthers(const BYTE* o, int* sum) {
    memset(sum, 0, 24);
    if (const BYTE* const x = Rd<const BYTE*>(o, 0x1F8)) memcpy(sum, x + 0x28, 24);
}
inline Road* RoadOf(Road* list, uint32_t number, int guess) {
    if (list[guess].state && list[guess].number == number) return &list[guess];
    for (int i = 1; i < kRoads; ++i)
        if (list[i].state && list[i].number == number) return &list[i];
    return nullptr;
}
inline int FindRoads(Roads& s, BYTE* m) {
    int n = 0;
    auto* lock = reinterpret_cast<SRWLOCK*>(m + 0x60);
    AcquireSRWLockShared(lock);
    __try {
        const int count = Rd<int>(m, 0x30);
        const BYTE *names = Rd<const BYTE*>(m, 0x38), *all = Rd<const BYTE*>(m, 0x48);
        for (int i = 0; names && all && i < count && i < kBuildLimit; ++i) {
            const uint64_t name = Rd<uint64_t>(names, static_cast<size_t>(i) * 8);
            BYTE* const o = Rd<BYTE*>(all, static_cast<size_t>(name >> 41 & 0x7FFF) * 8);
            if (!o || Rd<uint64_t>(o, 0x68) != name || !(RoadKind(o[0x28]) || MineKind(o[0x28])) || !Rd<uint32_t>(o, 0x70) || Rd<uint32_t>(o, 0x70) >= kFirstNumber) continue;
            n < kRoads - 1 ? (void)(s.found[n++] = o) : (void)++s.no_room;
        }
    } __finally {
        ReleaseSRWLockShared(lock);
    }
    return n;
}
inline void RoadSeen(Roads& s, Road& r, BYTE* o) {
    int own[6], others[6];
    memcpy(own, o + 0x280, 24), RoadOthers(o, others);
    const int level = MineKind(o[0x28]) ? MineOwnLevel(o) : o[0x3F5];
    const uint64_t name = Rd<uint64_t>(o, 0x68);
    const bool anew = r.object && (s.away || r.object != o || r.name != name);
    const bool other = r.object && (r.object != o || r.name != name || s.worlds != g_builds.worlds);
    bool more = false, back = false;
    for (int k = 0; r.object && k < 6; ++k) {
        const int up = own[k] - r.had[k], lost = r.had_others[k] - others[k];
        if (anew && up < 0) r.owe[k] -= up;
        if (anew && lost > 0 && r.done[k]) r.done[k] -= lost < r.done[k] ? lost : r.done[k], back = true;
        if (up <= 0 || !s.peer) continue;
        const int known = up < r.owe[k] ? up : r.owe[k];
        r.owe[k] -= known;
        if (other) continue;
        if (up > known && r.given[k] <= kMostMaterial - (up - known)) r.given[k] += up - known, more = true;
    }
    if (back) r.sent = false, r.tries = 0, ++s.again;
    s.told += more;
    s.raised += r.object == o && level > r.level;
    memcpy(r.had, own, 24), memcpy(r.had_others, others, 24), r.object = o, r.name = name, r.level = level;
}
inline void RoadArrived(Roads& s, Road& r, BYTE* o) {
    int others[6];
    RoadOthers(o, others);
    bool took = false;
    for (int k = 0; k < 6; ++k) {
        const int in = others[k] - r.others[k], of_it = in < 0 ? 0 : in < r.asked[k] ? in : r.asked[k];
        r.done[k] += of_it, took = took || of_it;
    }
    r.sent = false, r.tries = took ? 0 : static_cast<BYTE>(r.tries + 1), s.arrived += took;
    if (s.events < kRoadEvents && ++s.events)
        Event("roads: segment %u, level %d: of his materials %d %d %d %d %d %d went into the game's list; so far %d %d %d %d %d %d have arrived%s", r.number, o[0x3F5], r.asked[0], r.asked[1], r.asked[2], r.asked[3], r.asked[4], r.asked[5],
              r.done[0], r.done[1], r.done[2], r.done[3], r.done[4], r.done[5], took ? "" : " (nothing of it)");
    if (r.tries < kRoadTries) return;
    for (int k = 0; k < 6; ++k) r.done[k] += r.asked[k];
    r.tries = 0, ++s.not_taken;
}
inline void RoadPut(Roads& s, const Road& his, Road* mine) {
    int more[6];
    bool less = false;
    for (int k = 0; k < 6; ++k) more[k] = his.given[k] - (mine ? mine->done[k] : 0), less = less || more[k] < 0;
    if (less) return void(++s.odd);
    if (!AnyOf(more)) return;
    const auto wait = [&](RoadWaits why) { ++s.waits[static_cast<int>(why)]; };
    BYTE* const o = mine ? mine->now : nullptr;
    if (!o) return wait(RoadWaits::Unknown);
    BYTE* const in = RoadWayIn(o);
    const bool dig = o && MineKind(o[0x28]);
    BYTE* const c = in ? Rd<BYTE*>(in, dig ? 0x20 : 8) : nullptr;
    if (mine->sent && c && (Rd<int>(c, 0x100) || c[0x110] || AnyOf(reinterpret_cast<const int*>(c + 0xC4)))) {
        if (!c[0x110]) Call<void>(dig ? kMineNow : kRoadNow, in);
        return wait(RoadWaits::NotLoaded);
    }
    if (mine->sent) {
        if (!c) mine->tries = 0;
        return RoadArrived(s, *mine, o);
    }
    if (o[0x34] != 3 || o[0x3CC] || o[0x3B7]) return wait(RoadWaits::Closed);
    const BYTE can = Call<BYTE>(kRoadCan, o);
    if (can == 2) return wait(RoadWaits::Finished);
    if (can > 3) return wait(RoadWaits::Closed);
    s.unmarked += can == 3;
    const BYTE* const state = c ? Rd<const BYTE*>(c, 0x58) : nullptr;
    if (!state || Rd<const BYTE*>(c, 0x50) != o || !Rd<void*>(o, 0x1F8) || !Rd<void*>(o, 0x38)) return wait(RoadWaits::NotLoaded);
    if (state[0x15] == 2) return wait(RoadWaits::Damaged);
    const BYTE* const open = Call<const BYTE*>(kRoadTerminal);
    if (open && Rd<uint64_t>(open, 8) == Rd<uint64_t>(o, 0x68)) return wait(RoadWaits::Terminal);
    int need[6], sum[6], put[6];
    Call<void>(kRoadNeeds, Rd<BYTE*>(o, 0x188), o[0x3F5] + 1, o[0x28], o[0x29], static_cast<int*>(need));
    WearMaterials(o, sum);
    for (int k = 0; k < 6; ++k) {
        const int room = need[k] > sum[k] ? need[k] - sum[k] : 0;
        mine->asked[k] = more[k] < room ? more[k] : room, put[k] = mine->asked[k];
        if (k && put[k] % 10) put[k] = more[k] < room ? put[k] - put[k] % 10 : (put[k] + 9) / 10 * 10;
        if (put[k] < mine->asked[k]) mine->asked[k] = put[k];
    }
    if (!AnyOf(put)) return wait(RoadWaits::NoRoom);
    RoadOthers(o, mine->others), mine->sent = true, ++s.put_in;
    FILETIME t;
    GetSystemTimeAsFileTime(&t);
    const int64_t micro = static_cast<int64_t>(static_cast<uint64_t>(t.dwHighDateTime) << 32 | t.dwLowDateTime) / 10 + 0xB36168B6A58000;
    const int nobody = 0;
    Call<void>(dig ? kMineGive : kRoadGive, in, micro, static_cast<const int*>(put), &nobody);
    Call<void>(dig ? kMineNow : kRoadNow, in);
}
inline void RoadsStep(Roads& s, const BuildIn& in) {
    BYTE* const m = Global(kBuildings);
    if (!in.world) s.away = true;
    static_assert(kRoads == 512);
    ds2more::g_road_open[kSeat - 1] = in.world && in.plays;
    if (!in.world || !m || in.now - s.looked < g_echo.freq / 2) return;
    s.looked = in.now;
    if (!s.run) s.run = static_cast<uint32_t>(in.now / (g_echo.freq / 1000 + 1)) + ++s.runs, s.run += !s.run, s.peer = 0;
    if (const Road& hello = s.his[0]; hello.state == 2 && hello.run != s.peer) {
        s.peer = hello.run, ++s.meetings;
        for (Road& r : s.mine)
            if (r.state) {
                const uint32_t number = r.number;
                r = {}, r.state = 2, r.number = number;
            }
    }
    const int n = FindRoads(s, m);
    for (Road& r : s.mine) r.now = nullptr;
    s.mine[0].state = 2;
    for (int i = 0; i < n; ++i) {
        const uint32_t number = Rd<uint32_t>(s.found[i], 0x70);
        Road* r = RoadOf(s.mine, number, i + 1);
        for (int k = 1; !r && k < kRoads; ++k)
            if (!s.mine[k].state) r = &s.mine[k], *r = {}, r->state = 2, r->number = number, ++s.known;
        if (!r) { ++s.no_room; continue; }
        r->now = s.found[i], RoadSeen(s, *r, s.found[i]);
    }
    s.away = false, s.worlds = g_builds.worlds;
    for (Road& r : s.mine) r.run = s.run, r.to = s.peer;
    memset(s.waits, 0, sizeof(s.waits)), s.differ = 0;
    for (int i = 1; i < kRoads && in.plays; ++i) {
        const Road& h = s.his[i];
        if (h.state != 2 || h.run != s.peer || h.to != s.run) continue;
        Road* const r = RoadOf(s.mine, h.number, i);
        if (r && r->now && r->level != h.level && !s.differ++) s.differ_number = static_cast<int>(h.number), s.differ_mine = r->level, s.differ_his = h.level;
        RoadPut(s, h, r);
    }
    for (int i = 1; i < kRoads; ++i) {
        const Road& h = s.his[i];
        const bool good = in.plays && h.state == 2 && h.run == s.peer && h.to == s.run;
        ds2more::g_road_level[kSeat - 1][i] = {good ? h.number : 0, good ? h.level : 0};
        Road& r = s.mine[i];
        if (const int more = r.state && r.now ? ds2more::RoadLevelOf(r.number, kSeat) : 0; more > r.level) r.level = more;
    }
}
inline void RoadsStep(bool world) {
    Roads& s = g_roads;
    if (s.run && (g_leave.phase == LeavePhase::Gone || g_echo.on_title)) {
        int left = 0;
        for (int v : s.waits) left += v;
        if (left) Event("roads: left while materials of the other one for %d segments were not in this world yet; they are not in its save", left);
        s.run = 0;
    }
    if (!s.on || !g_wears.on || !g_two_pcs) return;
    const BuildIn in = BuildInNow(world);
    Guarded(&s.dead, "shared roads", [&] { if (!s.dead) RoadsStep(s, in); });
}
inline void PrepareRoads() {
    static const struct { uint32_t at; BYTE n, bytes[16]; } known[] = {
        {0x1305630, 13, {0x48, 0x8B, 0x49, 0x08, 0x48, 0x85, 0xC9, 0x0F, 0x85, 0x43, 0xE6, 0x04, 0x00}},
        {0x13055D0, 16, {0x40, 0x57, 0x48, 0x83, 0xEC, 0x20, 0x48, 0x8B, 0x79, 0x08, 0x48, 0x85, 0xFF, 0x74, 0x3C, 0x48}},
        {0x1305601, 7, {0xC6, 0x87, 0x10, 0x01, 0x00, 0x00, 0x01}},
        {0x1353C80, 16, {0x48, 0x89, 0x5C, 0x24, 0x08, 0x48, 0x89, 0x6C, 0x24, 0x18, 0x48, 0x89, 0x74, 0x24, 0x20, 0x48}},
        {0x1353CBF, 7, {0x48, 0x8D, 0x8F, 0x00, 0x01, 0x00, 0x00}},
        {0x1353E13, 7, {0x41, 0x01, 0x86, 0xC4, 0x00, 0x00, 0x00}},
        {0x13559AE, 7, {0xC6, 0x87, 0x10, 0x01, 0x00, 0x00, 0x00}},
        {0x1355546, 7, {0x48, 0x8B, 0x88, 0xF8, 0x01, 0x00, 0x00}},
        {0x1355554, 4, {0x01, 0x44, 0x91, 0x28}},
        {0x1290E82, 6, {0xC4, 0xC1, 0x78, 0x10, 0x45, 0x28}},
        {0x135516C, 4, {0x0F, 0xB6, 0x46, 0x15}},
        {0x13551D3, 4, {0xC6, 0x46, 0x15, 0x02}},
        {0x128DE00, 16, {0x48, 0x89, 0x5C, 0x24, 0x20, 0x55, 0x56, 0x57, 0x48, 0x83, 0xEC, 0x70, 0x48, 0x8B, 0x05, 0xED}},
        {0x1291FBC, 4, {0x72, 0x07, 0xB0, 0x02}},
        {0x12920BA, 2, {0xB0, 0x01}},
        {0x12920F0, 16, {0x48, 0x89, 0x5C, 0x24, 0x08, 0x48, 0x89, 0x6C, 0x24, 0x10, 0x48, 0x89, 0x74, 0x24, 0x18, 0x57}},
        {0x12DF8DB, 5, {0x41, 0x80, 0x7E, 0x34, 0x03}},
        {0x12DF910, 8, {0x41, 0x0F, 0xB6, 0x86, 0xB7, 0x03, 0x00, 0x00}},
        {0xDA4590, 16, {0x48, 0x83, 0xEC, 0x28, 0x48, 0x8B, 0x05, 0xA5, 0x99, 0x49, 0x05, 0x48, 0x85, 0xC0, 0x74, 0x27}},
        {0x1354F19, 4, {0x48, 0x8B, 0x50, 0x08}},
        {0x1355103, 4, {0x49, 0x3B, 0x58, 0x68}},
    };
    bool same = true;
    for (const auto& k : known) same = same && !memcmp(g_echo.base + k.at, k.bytes, k.n);
    g_roads.on = same;
}
inline void LogRoads() {
    const Roads& s = g_roads;
    if (!g_log_now || !(g_two_pcs || s.meetings || s.dead || !s.on)) return;
    const auto w = [&](RoadWaits why) { return s.waits[static_cast<int>(why)]; };
    g_log_now("roads%s%s: segments here %d, meetings %d | I put in %d times | his: into the game's list %d, arrived %d, the game did not want %d, put in again after loading %d | waiting now: unknown here %d, not open here %d, finished here %d, not worked off or not loaded %d, damaged %d, terminal open %d, no room or under ten %d",
              s.on ? "" : " (OFF, DIFFERENT CODE)", s.dead ? " (OFF AFTER A FAULT)" : "", s.known, s.meetings, s.told, s.put_in, s.arrived, s.not_taken, s.again, w(RoadWaits::Unknown), w(RoadWaits::Closed), w(RoadWaits::Finished),
              w(RoadWaits::NotLoaded), w(RoadWaits::Damaged), w(RoadWaits::Terminal), w(RoadWaits::NoRoom));
    g_log_now("roads: levels gone up here %d | segments with another level than his now %d (one of them: %d, here %d, his %d) | refused %ld, odd %d, no room %d, no sign on the map %d", s.raised, s.differ, s.differ_number, s.differ_mine, s.differ_his, s.refused, s.odd, s.no_room, s.unmarked);
}

}
