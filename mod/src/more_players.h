#pragma once
#include <windows.h>
#include <stdint.h>
#include <string.h>

namespace ds2more {

constexpr int kSeats = 3;
constexpr int kPlayers = kSeats + 1;

struct Layer {
    BYTE* target;
    void** original;
    void* own;
    const BYTE* entry;
    uint64_t was, is;
    volatile bool* covered;
    int chain;
};
constexpr int kLayers = 1024;
struct Layers {
    SRWLOCK lock = SRWLOCK_INIT;
    Layer layer[kLayers] = {};
    int count = 0, chains = 0;
};
inline Layers g_layers;
constexpr int kChains = 512;
inline thread_local const void* t_from[kChains] = {};

inline bool LayerThere(const BYTE* target, const BYTE* entry) {
    Layers& l = g_layers;
    bool there = false;
    AcquireSRWLockShared(&l.lock);
    for (int i = 0; i < l.count; ++i) there = there || (l.layer[i].target == target && l.layer[i].entry == entry);
    ReleaseSRWLockShared(&l.lock);
    return there;
}
template <class Write>
inline bool LayerOn(BYTE* target, void** original, const BYTE* entry, uint64_t was, uint64_t is, volatile bool* covered, int* chain, Write write) {
    Layers& l = g_layers;
    AcquireSRWLockExclusive(&l.lock);
    Layer* below = nullptr;
    for (int i = 0; i < l.count; ++i)
        if (l.layer[i].target == target) below = &l.layer[i];
    void* const own = *original;
    bool on = l.count < kLayers && (below || l.chains < kChains);
    if (on) {
        *covered = false, *chain = below ? below->chain : l.chains;
        if (below) *original = const_cast<BYTE*>(below->entry), *below->covered = true;
        MemoryBarrier();
        on = write(is);
        if (on) {
            l.chains += !below;
            l.layer[l.count++] = {target, original, own, entry, was, is, covered, *chain};
        } else {
            *original = own;
            if (below) *below->covered = false;
        }
    }
    ReleaseSRWLockExclusive(&l.lock);
    return on;
}
template <class Write>
inline bool LayerOff(BYTE* target, const BYTE* entry, Write write) {
    Layers& l = g_layers;
    AcquireSRWLockExclusive(&l.lock);
    int at = -1, below = -1, above = -1;
    for (int i = 0; i < l.count; ++i) {
        if (l.layer[i].target != target) continue;
        if (l.layer[i].entry == entry) at = i;
        else if (at < 0) below = i;
        else if (above < 0) above = i;
    }
    bool off = at >= 0;
    if (off) {
        if (above >= 0) *l.layer[above].original = *l.layer[at].original;
        else off = write(below >= 0 ? l.layer[below].is : l.layer[at].was);
        if (off && above < 0 && below >= 0) *l.layer[below].covered = false;
    }
    if (off) memmove(l.layer + at, l.layer + at + 1, sizeof(Layer) * static_cast<size_t>(l.count - at - 1)), --l.count;
    ReleaseSRWLockExclusive(&l.lock);
    return off;
}

enum class Part { None, Host, Friend };
struct Order {
    Part part = Part::None;
    bool calls = false;
    uint32_t partner = 0, local = 0;
    uint16_t port = 0, his_port = 0;
    bool home_only = true;
    int player = 0;
    int steam = 0;
};
struct Online {
    volatile LONG me = 0;
    volatile LONG64 id[kPlayers + 1] = {};
};
inline Online g_online;
struct State {
    volatile LONG open = 0, shown = 0;
    volatile uint32_t address = 0;
    void* volatile body = nullptr;
    double at[3] = {}, me[3] = {};
    double apart = 0;
    char gone[80] = {};
};
struct Rides {
    int numbers = 0;
    int (*number)(const void* v) = nullptr;
    void* (*mine)(int number) = nullptr;
    int (*stands)(const void* v) = nullptr;
    void* (*stand)(int number) = nullptr;
    bool (*led)(const void* v) = nullptr;
    bool (*free)(const void* v) = nullptr;
    bool (*lent)(const void* v) = nullptr;
    bool (*along)(const void* v) = nullptr;
    bool (*sits)(const void* v) = nullptr;
};
struct Seat {
    void (*tick)(void* state) = nullptr;
    void (*leaves)() = nullptr;
    const char* (*holds)() = nullptr;
    const char* (*clears)(bool late) = nullptr;
    void (*shows)() = nullptr;
    long (*leaks)() = nullptr;
    bool (*saving)() = nullptr;
    bool (*room)() = nullptr;
    bool (*cargo)(uint64_t id) = nullptr;
    bool (*person)(uint64_t id) = nullptr;
    bool (*wants)(uint64_t id, double* far_off, bool* seen) = nullptr;
    bool (*ride)(const void* v) = nullptr;
    Rides rides;
    bool (*built)(int number) = nullptr;
    bool (*crater)(const void* place) = nullptr;
    bool (*bt)(const void* name, uint32_t area) = nullptr;
    volatile LONG player = 0;
    SRWLOCK lock = SRWLOCK_INIT;
    Order order;
    volatile LONG serial = 0;
    State state;
};
struct Table {
    Seat seat[kSeats + 1];
    int me = 0;
    volatile LONG leaving = 0;
    void (*log)(const char*, ...) = nullptr;
};
inline Table g_table;
struct RideHome {
    void* v = nullptr;
    void* weak[3] = {};
    BYTE place[0x40] = {};
    float life[3] = {};
    unsigned area = 0, seats = 0;
    LONG64 gone = 0, asked = 0, tried = 0;
};
inline RideHome g_ride_home[32];
inline volatile LONG g_ride_homes_dead = 0;
inline int g_homes_back = 0, g_homes_left = 0, g_homes_full = 0;

inline bool SameOrder(const Order& a, const Order& b) {
    return a.part == b.part && a.calls == b.calls && a.partner == b.partner && a.local == b.local && a.port == b.port && a.his_port == b.his_port && a.home_only == b.home_only && a.player == b.player && a.steam == b.steam;
}
inline void Tell(int seat, const Order& order) {
    Seat& s = g_table.seat[seat];
    if (SameOrder(s.order, order)) return;
    AcquireSRWLockExclusive(&s.lock);
    s.order = order;
    ReleaseSRWLockExclusive(&s.lock);
    InterlockedIncrement(&s.serial);
}
inline bool CargoOfAnother(int seat, uint64_t id) {
    for (int i = 1; i <= kSeats; ++i)
        if (i != seat && g_table.seat[i].cargo && g_table.seat[i].cargo(id)) return true;
    return false;
}
inline bool RideOfAnother(int seat, const void* v) {
    for (int i = 1; i <= kSeats; ++i)
        if (i != seat && g_table.seat[i].ride && g_table.seat[i].ride(v)) return true;
    return false;
}
inline bool PersonOfAnother(int seat, uint64_t id) {
    for (int i = 1; i <= kSeats; ++i)
        if (i != seat && g_table.seat[i].person && g_table.seat[i].person(id)) return true;
    return false;
}
inline bool BuiltForAnother(int seat, int number) {
    for (int i = 1; i <= kSeats; ++i)
        if (i != seat && g_table.seat[i].built && g_table.seat[i].built(number)) return true;
    return false;
}
inline bool RideAsk(bool (*Rides::*what)(const void*), int seat, const void* v) {
    for (int i = 1; i <= kSeats; ++i)
        if (const auto ask = g_table.seat[i].rides.*what; i != seat && ask && ask(v)) return true;
    return false;
}
inline int NumberRide(int seat, const void* v, int last) {
    for (int i = 1; i <= kSeats; ++i) {
        const Rides& r = g_table.seat[i].rides;
        if (const int n = i != seat && r.number ? r.number(v) : 0) return n;
        if (i != seat && r.numbers > last) last = r.numbers;
    }
    return g_table.seat[seat].rides.numbers = last + 1;
}
inline bool RideKnown(const void* v) {
    for (int i = 1; i <= kSeats; ++i) {
        const Seat& s = g_table.seat[i];
        if ((s.ride && s.ride(v)) || (s.rides.number && s.rides.number(v)) || (s.rides.stands && s.rides.stands(v))) return true;
    }
    return false;
}
inline thread_local float g_bt_given = 0, g_bt_asked = 0;
inline thread_local int g_bt_runs = 0;
inline void BtRunBegins() { if (!g_bt_runs++) g_bt_given = g_bt_asked = 0; }
inline float BtRunEnds() { return --g_bt_runs, g_bt_given; }
inline uint64_t g_ropes_of_others[32] = {};
struct LineIs { volatile LONG open = 0, bad = 0; };
struct ManOf { uint64_t steam = 0; uint32_t id = 0; bool host = false; char name[64] = {}; };
inline ManOf g_man[kSeats];
inline uint32_t g_kick_him[kSeats] = {};
inline LineIs g_line_is[kSeats];
inline volatile LONG g_router_wanted = 0, g_router_runs = 0, g_router_says = 0;
inline volatile LONG g_host_is_bad = 0;
inline bool RopeOfAnother(uint64_t id) {
    for (uint64_t r : g_ropes_of_others)
        if (r == id && id) return true;
    return false;
}
inline bool RopeFrom(uint64_t id, bool on) {
    if (on && RopeOfAnother(id)) return true;
    for (uint64_t& r : g_ropes_of_others)
        if (r == (on ? 0 : id)) return r = on ? id : 0, true;
    if (on) g_ropes_of_others[id % 32] = id;
    return true;
}

struct BtClaim {
    uint64_t id;
    int seat;
    bool at_him;
    double far_off;
    LONG64 at;
};
constexpr int kBtClaims = 128;
inline BtClaim g_bt_claim[kBtClaims];
inline const BtClaim* BtHolder(uint64_t id, LONG64 now, LONG64 lasts) {
    for (const BtClaim& c : g_bt_claim)
        if (c.id == id && c.seat && now - c.at <= lasts) return &c;
    return nullptr;
}
inline bool BtClaims(uint64_t id, int seat, double far_off, bool at_him, LONG64 now, LONG64 lasts) {
    BtClaim* at = nullptr;
    for (BtClaim& c : g_bt_claim) {
        if (c.id == id && c.seat) { at = &c; break; }
        if (!at && (!c.seat || now - c.at > lasts)) at = &c;
    }
    if (!at) return false;
    *at = {id, seat, at_him, far_off, now};
    return true;
}
inline void BtLeaves(uint64_t id, int seat) {
    for (BtClaim& c : g_bt_claim)
        if (c.id == id && c.seat == seat) c = {};
}
struct Crater {
    uint64_t place[2];
    uint32_t number;
    double at[3], radius;
    bool stays;
};
struct Craters {
    SRWLOCK lock = SRWLOCK_INIT;
    Crater one[24];
    int count = 0;
    volatile LONG dead = 0, kept_out = 0;
};
inline Craters g_craters;
struct Fighter {
    bool runs, won, can, hits;
    uint64_t area[2];
    uint32_t map, fight;
    double at[3], far_off;
    int turn, seat;
};
struct Fight {
    Fighter me, other[kPlayers + 1];
    int lead = 0, turns = 0, asked = 0;
    uint64_t boss = 0;
    uint32_t done = 0, hurt = 0;
    bool done_won = false;
    LONG64 done_at = 0, asked_at = 0, hit_at = 0, turn_since = 0, had[kPlayers + 1] = {};
};
inline Fight g_fight = {};
struct StoryOut {
    BYTE* data[2] = {};
    uint32_t bytes[2] = {};
    LONG base[2] = {};
    volatile LONG id = 0;
};
inline volatile LONG g_story_falls[kSeats] = {};
inline volatile LONG g_story_has[kSeats] = {};
inline StoryOut g_story_out;
inline volatile LONG g_story_saves = 0;
inline volatile LONG g_story_leave = 0;
inline const void* volatile g_storm_place = nullptr;
inline volatile LONG64 g_storm_at = 0;
inline volatile LONG g_story_visits = 0;
struct StoryScene {
    BYTE net[16], node[16], seq[16];
};
struct StoryCall {
    volatile LONG serial = 0;
    volatile LONG phase = 0;
    volatile LONG block = 0;
    volatile LONG scenes = 0;
    StoryScene scene = {};
    volatile LONG into = 0, skips = 0, over = 0;
    volatile LONG wants = 0, of = 0;
    char who[32] = {};
    volatile LONG loads = 0;
    volatile LONG stands = 0;
    volatile LONG frame = 0, framed = 0;
    volatile LONG chose = 0;
    bool needs_host = false;
};
inline StoryCall g_story_call;
inline volatile LONG64 g_answered_at = 0;
inline volatile LONG g_scene_part = 0;
inline volatile LONG64 g_scene_part_at = 0;
struct StoryWish { BYTE seq[16] = {}; char name[32] = {}; };
inline StoryWish g_story_wish[kSeats];
inline volatile LONG g_story_answer[kSeats] = {}, g_story_heard[kSeats] = {};
inline volatile LONG g_story_busy[kSeats] = {};
inline volatile LONG g_pause_seat[kSeats] = {}, g_pause_wish = 0;
struct TerminalUser {
    double place[3];
    double thing[3];
    volatile bool has;
    volatile LONG64 at, asked;
};
inline TerminalUser g_terminal_users[kSeats] = {};
constexpr int kTrains = 40;
struct TrainRow {
    uint64_t key;
    LONG64 when;
    uint32_t name;
    float run;
    uint8_t line, back, rides, zero;
    int stop;
    uint32_t look;
    float at, speed, waited, pos[3];
};
struct TrainOrder {
    LONG64 at;
    float pace, to, speed;
    int stop;
    uint32_t look;
    bool put, dress;
};
struct OneTrain {
    BYTE* train;
    LONG64 seen, since, ran;
    uint32_t serial, name, look;
    LONG64 dressed;
    double at, length;
    float speed, waited, cruise, pos[3];
    int stop, stops;
    uint8_t line, back;
    bool rides, keeps;
    TrainOrder order;
};
struct TrainSeat {
    TrainRow mine[kTrains] = {}, his[kTrains] = {};
    int number = 0;
    LONG64 lag = 0;
    bool open = false, fresh = false;
};
struct Trains {
    SRWLOCK lock = SRWLOCK_INIT;
    OneTrain train[kTrains] = {};
    TrainSeat seat[kSeats];
    LONG64 runs = 0, decided = 0;
    uint32_t serials = 0;
    int lead = -1;
    double worst = 0;
    LONG puts = 0, followed = 0, dressed = 0;
    bool on = false;
};
inline Trains g_trains;
constexpr int kLoosePieces = 128;
inline const void* volatile g_loose_piece[kSeats][kLoosePieces] = {};
inline bool LooseOfAnother(int seat, const void* e) {
    for (int i = 0; i < kSeats; ++i)
        for (int k = 0; i != seat && k < kLoosePieces; ++k)
            if (g_loose_piece[i][k] == e) return true;
    return false;
}
inline bool g_joining = false;
inline bool g_alights = false;
inline bool RidesTrain(const double* at, LONG64 now, LONG64 second) {
    bool rides = false;
    AcquireSRWLockShared(&g_trains.lock);
    for (const OneTrain& t : g_trains.train) {
        const double x = t.pos[0] - at[0], y = t.pos[1] - at[1], z = t.pos[2] - at[2];
        rides = rides || (t.train && t.rides && now - t.seen < second && x * x + y * y + z * z < 20 * 20);
    }
    ReleaseSRWLockShared(&g_trains.lock);
    return rides;
}
constexpr int kNotedLamps = 24;
struct NotedLamp {
    volatile LONG state;
    bool stood;
    BYTE* light;
    LONG64 since;
};
inline NotedLamp g_noted_lamps[kNotedLamps] = {};
inline volatile LONG g_lamps_noted = 0;
inline bool g_lamps_on = false;
struct RoadLevel { uint32_t number; int level; };
inline bool g_road_open[kSeats] = {};
inline RoadLevel g_road_level[kSeats][512] = {};
inline int RoadLevelOf(uint32_t number, int but = 0) {
    int most = 0;
    for (int s = 0; s < kSeats; ++s)
        for (int i = 1; s != but - 1 && i < 512; ++i)
            if (g_road_level[s][i].number == number && g_road_level[s][i].level > most) most = g_road_level[s][i].level;
    return most;
}
inline int g_tar_here[kSeats * 2] = {};
inline int BtLead(const void* name, uint32_t area) {
    int lead = g_table.me;
    for (int i = 1; lead && i <= kSeats; ++i) {
        const Seat& s = g_table.seat[i];
        const int player = static_cast<int>(s.player);
        if (player && player < lead && s.bt && s.bt(name, area)) lead = player;
    }
    return lead;
}
constexpr int kRideOwner = 24;
inline int NameRide(int seat, const void* v) {
    for (int i = 1; i <= kSeats; ++i) {
        const Rides& r = g_table.seat[i].rides;
        if (const int n = i != seat && r.stands ? r.stands(v) : 0) return g_table.seat[i].player && n < 1 << kRideOwner ? static_cast<int>(g_table.seat[i].player) << kRideOwner | n : 0;
    }
    if (!g_table.me) return 0;
    for (int i = 1; i <= kSeats; ++i)
        if (const int n = g_table.seat[i].rides.number ? g_table.seat[i].rides.number(v) : 0) return n < 1 << kRideOwner ? g_table.me << kRideOwner | n : 0;
    return 0;
}
inline void* NamedRide(int name) {
    const int owner = name >> kRideOwner, number = name & ((1 << kRideOwner) - 1);
    if (owner < 1 || owner > kPlayers || !number) return nullptr;
    for (int i = 1; i <= kSeats; ++i) {
        const Seat& s = g_table.seat[i];
        const auto ask = owner == g_table.me ? s.rides.mine : s.player == owner ? s.rides.stand : nullptr;
        if (void* const v = ask ? ask(number) : nullptr) return v;
    }
    return nullptr;
}
inline const char* OthersHold(int seat) {
    for (int i = 1; i <= kSeats; ++i)
        if (const char* const why = i != seat && g_table.seat[i].holds ? g_table.seat[i].holds() : nullptr) return why;
    return nullptr;
}
inline const char* OthersClear(int seat, bool late) {
    const char* first = nullptr;
    for (int i = 1; i <= kSeats; ++i)
        if (const char* const why = i != seat && g_table.seat[i].clears ? g_table.seat[i].clears(late) : nullptr; why && !first) first = why;
    return first;
}
inline void OthersShow(int seat) {
    for (int i = 1; i <= kSeats; ++i)
        if (i != seat && g_table.seat[i].shows) g_table.seat[i].shows();
}
inline long OthersLeak(int seat) {
    long n = 0;
    for (int i = 1; i <= kSeats; ++i)
        if (i != seat && g_table.seat[i].leaks) n += g_table.seat[i].leaks();
    return n;
}
inline bool OthersSaving(int seat) {
    bool may = true;
    for (int i = 1; i <= kSeats; ++i)
        if (i != seat && g_table.seat[i].saving && !g_table.seat[i].saving()) may = false;
    return may;
}
inline bool OthersRoom(int seat) {
    for (int i = 1; i <= kSeats; ++i)
        if (i != seat && g_table.seat[i].room && g_table.seat[i].room()) return true;
    return false;
}
inline bool BodyOfAnother(const void* entity) {
    if (!entity) return false;
    for (int i = 1; i <= kSeats; ++i)
        if (g_table.seat[i].state.body == entity) return true;
    return false;
}

}
