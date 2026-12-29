// Stranded Together 2 (native/mod/features/enemies.cpp, docs/re/enemies.md) by TrollTaylor, https://github.com/TrollTaylor/stranded-together-2, GPL-3.0. Written anew for this mod.
#pragma once

namespace ds2coop {

constexpr int kCrewTable = 62, kCrewRows = 8, kCrewLed = 4, kCrewKept = 24, kOfEnemies = 3;
constexpr double kCrewTold = 420, kCrewParked = 0.6;

struct CrewRow {
    BYTE state;
    LONG64 sent;
    uint32_t name, driver;
    LONG64 time;
    int32_t at[3];
    uint32_t turn, says;
    uint32_t hurt;
    int32_t aim[3];
};
struct CrewLife {
    uint32_t name;
    BYTE* v;
    WeakPtr weak;
    float life, by_him;
    double hurt, taken;
    bool known, last_here;
    LONG64 nobody;
};
struct CrewMoment {
    LONG64 time;
    int32_t at[3];
    uint32_t turn;
};
struct CrewTruck {
    uint32_t name;
    BYTE* v;
    CrewMoment kept[kCrewKept];
    int count;
    LONG64 last, news, off_since, moved_at;
    double lag;
    int lead;
};
struct Crew {
    CrewRow mine[kCrewRows] = {}, his[kCrewRows] = {};
    CrewTruck truck[kCrewRows] = {};
    CrewLife life[kCrewRows * 2] = {};
    RideLead lead[kCrewLed];
    RideWheel wheel[kCrewLed] = {};
    LONG64 last = 0;
    bool on = true;
    volatile LONG dead = 0, refused = 0, gun = 0;
    int told = 0, led = 0, begun = 0, brought = 0, unknown = 0, full = 0, out = 0, carried = 0, blows = 0;
    double worst = 0;
};
inline Crew g_crew;
inline bool CrewOn() { return g_crew.on && !g_crew.dead && g_two_pcs && RideLeadOn(); }
inline RideLead* CrewLead(int i) { return i < kCrewLed ? &g_crew.lead[i] : nullptr; }
inline bool IsCrewWheel(const void* c) { return c >= g_crew.wheel && c < g_crew.wheel + kCrewLed; }

inline uint32_t CrewName(const BYTE* v) {
    if (!v || !IsRide(v) || Rd<int>(v, 0x498) != kOfEnemies) return 0;
    uint32_t h = 2166136261u;
    for (int i = 0; i < 16; ++i) h = (h ^ v[0x720 + i]) * 16777619u;
    return h & ~1u;
}
template <class F>
inline void EachCrewTruck(F f) {
    const BYTE* const m = Global(kRideManager);
    for (int i = 0, n = m ? Rd<int>(m, 0x7950) : 0; i < n && i < 114; ++i)
        if (BYTE* const v = Rd<BYTE*>(m, 0x30 + static_cast<size_t>(i) * 0x110 + 0xA0); v && !(Rd<uint64_t>(v, 0x98) >> 29 & 1))
            if (const uint32_t name = CrewName(v)) f(v, name);
}
inline int CrewNumber(const BYTE* v) {
    const uint32_t name = CrewName(v);
    return name ? static_cast<int>(name >> 1 & 0x3FFFFFFF | 0x40000000) : 0;
}
inline BYTE* CrewNumbered(int number) {
    BYTE* found = nullptr;
    if (number >> 30 == 1) EachCrewTruck([&](BYTE* v, uint32_t) { if (CrewNumber(v) == number) found = v; });
    return found;
}
inline BYTE* CrewTruckOf(uint32_t name) {
    BYTE* found = nullptr;
    if (name) EachCrewTruck([&](BYTE* v, uint32_t n) { if (n == name) found = v; });
    return found;
}
inline uint64_t DriverOf(const BYTE* v) { const uint64_t d = Rd<uint64_t>(v, 0x4B0); return d == ~0ull ? 0 : d; }
inline bool PlayerDrives(const BYTE* v) { return !(Rd<uint64_t>(v, 0x4B0) >> 56); }
inline uint32_t CrewSeat(const BYTE* body) {
    if (!CrewOn() || !body) return 0;
    const BYTE* const v = Rd<const BYTE*>(body, 0x80);
    const uint32_t name = CrewName(v);
    return name ? name | (DriverOf(v) == Rd<uint64_t>(body, 0x320) ? 1u : 0u) : 0;
}

constexpr Field kCrewSent[] = {{offsetof(CrewRow, name), 8, false}, {offsetof(CrewRow, time), 8, true}, {offsetof(CrewRow, at), 36, false}};
inline void SetCrewTable(Tables* all, const TableSet& in) {
    CrewRow* const rows = in.shells == g_shots.his ? g_crew.his : g_net.mine.shells && in.shells == g_net.mine.shells ? g_crew.mine : nullptr;
    if (!rows || all->tables < 17 || all->tables > kCrewTable) return;
    FillTables(all, kCrewTable);
    Table& t = all->table[kCrewTable];
    all->tables = kCrewTable + 1;
    t.first = reinterpret_cast<BYTE*>(rows), t.stride = sizeof(CrewRow), t.slots = kCrewRows, t.field = kCrewSent, t.fields = ARRAYSIZE(kCrewSent), t.with = nullptr;
    t.live = [](const Table&, const BYTE* e, int, uint64_t* key) { return *key = As<CrewRow>(e).name | 1ull << 63, As<CrewRow>(e).state == 2; };
    t.begin = [](const Table&, BYTE* e) { As<CrewRow>(e).state = 1; };
    t.good = [](const Table&, const BYTE* e) {
        const CrewRow& r = As<CrewRow>(e);
        bool good = r.name && !(r.name & 1) && r.time > 0 && !(r.says >> 28) && r.hurt < 10000000;
        for (int32_t v : r.at) good = good && v < 100000000 && v > -100000000;
        for (int32_t v : r.aim) good = good && v < 100000000 && v > -100000000;
        if (!good) InterlockedIncrement(&g_crew.refused);
        return good;
    };
    t.ready = [](const Table&, BYTE* e, uint64_t) { As<CrewRow>(e).state = 2; };
    t.end = [](const Table&, BYTE* e) { As<CrewRow>(e) = {}; };
}

inline uint32_t OneByte(float v) { return static_cast<uint32_t>(static_cast<int>(floorf((v > 1 ? 1 : v < -1 ? -1 : v) * 100 + 0.5f)) + 128) & 255; }
inline float FromByte(uint32_t w, int k) { return static_cast<float>(static_cast<int>(w >> k * 8 & 255) - 128) / 100; }
inline const CrewRow* CrewRowOf(const CrewRow* list, uint32_t name) {
    for (int i = 0; i < kCrewRows; ++i)
        if (list[i].state == 2 && list[i].name == name) return &list[i];
    return nullptr;
}
inline uint32_t CrewCalled(uint64_t id) {
    for (const Person& p : g_people.mine)
        if (p.state == 2 && p.id == id) return p.name;
    return 0;
}
inline CrewLife* CrewHurt(Crew& c, BYTE* v, uint32_t name, const CrewRow* his) {
    CrewLife* l = nullptr;
    for (CrewLife& k : c.life)
        if (k.name == name) l = &k;
    for (CrewLife& k : c.life)
        if (!l && (!k.name || !RideAlive(k.v, k.weak))) l = &k;
    if (!l) return nullptr;
    const float life = Rd<float>(v, 0x910), due = Rd<float>(v, 0x918);
    if (!Finite(life) || !Finite(due)) return nullptr;
    if (l->name != name || l->v != v || !RideAlive(l->v, l->weak)) {
        *l = {}, l->name = name, l->v = v, SetWeak(&l->weak, v), l->life = life;
        l->hurt = life < Rd<float>(v, 0x914) ? Rd<float>(v, 0x914) - life : 0;
    }
    if (life < l->life) {
        const float lost = l->life - life, own = lost - l->by_him;
        l->by_him = own < 0 ? -own : 0, l->hurt += own > 0 ? own : 0;
    }
    l->life = life;
    if (his && his->hurt < l->taken) l->taken = 0;
    if (his && his->hurt > l->taken && life > 0) {
        const RideLock lock(v);
        if (lock.held && RideSettles(v)) {
            float more = static_cast<float>(his->hurt - l->taken);
            if (PlayerDrives(v) && more > life - due - 1) more = life - due > 1 ? life - due - 1 : 0;
            PutAt<float>(v, 0x918, due + more), l->by_him += more, l->taken = his->hurt, ++c.blows;
        }
    }
    return l;
}
inline BYTE* CrewArm(const BYTE* v) {
    const BYTE* kid = Rd<const BYTE*>(v, 0x88);
    for (int i = 0; kid && i < 64; ++i, kid = Rd<const BYTE*>(kid, 0x90)) {
        BYTE* const* const parts = Rd<BYTE* const*>(kid, 0xA8);
        for (int k = 0, n = Rd<int>(kid, 0xA0); parts && k < n && k < 64; ++k)
            if (parts[k] && Rd<const BYTE*>(parts[k], 0) == g_echo.base + 0x33AF4B0) return parts[k];
    }
    return nullptr;
}
inline void CrewAims(const Crew& c, const BYTE* my_ride) {
    for (const CrewRow& r : c.his) {
        if (r.state != 2 || !(r.says >> 25 & 1)) continue;
        const CrewRow* const mine = CrewRowOf(c.mine, r.name);
        BYTE* const v = mine && mine->says >> 25 & 1 ? nullptr : CrewTruckOf(r.name);
        BYTE* const arm = v && v != my_ride ? CrewArm(v) : nullptr;
        if (!arm) continue;
        const bool aims = r.says >> 27 & 1;
        for (int k = 0; k < 3 && aims; ++k) PutAt<double>(arm, 0x50 + static_cast<size_t>(k) * 8, r.aim[k] / 1000.0);
        if (arm[0x98] != static_cast<BYTE>(aims)) arm[0x98] = aims;
    }
}
inline void CrewTell(Crew& c, const LeadIn& in, bool decides, const BYTE* my_ride) {
    bool kept[kCrewRows] = {};
    EachCrewTruck([&](BYTE* v, uint32_t name) {
        double me = 0, him = 0;
        for (int k = 0; k < 3; ++k) {
            const double at = Rd<double>(v, 0xE8 + static_cast<size_t>(k) * 8);
            me += (at - in.me[k]) * (at - in.me[k]), him += (at - in.him[k]) * (at - in.him[k]);
        }
        const uint64_t driver = DriverOf(v);
        const CrewRow* const his = CrewRowOf(c.his, name);
        const bool sam = v == my_ride && PlayerDrives(v);
        if (g_friend_link ? !sam : ds2more::RideAsk(&ds2more::Rides::led, kSeat, v)) return;
        const bool drives = sam || (driver && !PlayerDrives(v) && !OtherOwns(driver));
        if (sqrt(me < him ? me : him) > kCrewTold || (PlayerDrives(v) && !sam)) return;
        CrewLife* const l = CrewHurt(c, v, name, his);
        if (!l) return;
        const uint32_t hurt = static_cast<uint32_t>(l->hurt < 9999999 ? l->hurt : 9999999);
        const bool he_drives = his && his->says >> 24 & 1, he_tells = his && his->says >> 25 & 1;
        if (!l->known) l->known = true, l->last_here = decides && !he_tells;
        if (drives && (!he_drives || decides || sam)) l->last_here = true;
        else if (he_drives) l->last_here = false;
        if (l->last_here || he_tells || !his) l->nobody = 0;
        else if (!l->nobody) l->nobody = in.now;
        else if (decides && in.now - l->nobody > g_echo.freq * 2) l->last_here = true;
        const bool tells = l->last_here;
        int slot = -1;
        for (int i = 0; i < kCrewRows; ++i)
            if (c.mine[i].state == 2 && c.mine[i].name == name) slot = i;
        for (int i = 0; i < kCrewRows && slot < 0; ++i)
            if (!c.mine[i].state) slot = i;
        if (slot < 0) return void(++c.full);
        kept[slot] = true;
        CrewRow& r = c.mine[slot];
        if (r.state == 2 && r.hurt == hurt && tells == !!(r.says >> 25 & 1) && in.now - r.sent < g_echo.freq * (drives ? him < 200.0 * 200 ? 6 : 15 : 100) / 100) return;
        CrewRow now = {};
        float q[4];
        now.state = 2, now.sent = in.now, now.name = name, now.driver = tells && drives && !sam ? CrewCalled(driver) : 0, now.hurt = hurt, now.time = in.now > r.time ? in.now : r.time + 1;
        for (int k = 0; k < 3; ++k) {
            const double at = Rd<double>(v, 0xE8 + static_cast<size_t>(k) * 8);
            if (!(fabs(at) < 1e5)) return void(kept[slot] = false);
            now.at[k] = static_cast<int32_t>(floor(at * 1000 + 0.5));
        }
        TurnToQuat(reinterpret_cast<const float*>(v + 0x100), q), now.turn = KeepTurn(r.state == 2 ? r.turn : 0, q);
        const BYTE* const wheel = Rd<const BYTE*>(v, 0x5C0);
        const RideControls s = drives && wheel ? WheelHeard(wheel) : kHandsOff;
        now.says = OneByte(s.accel) | OneByte(s.steer) << 8 | OneByte(s.throttle) << 16 | (tells && drives ? 1u << 24 : 0) | (tells ? 1u << 25 : 0) | (tells && sam ? 1u << 26 : 0);
        if (const BYTE* const arm = tells ? CrewArm(v) : nullptr; arm && arm[0x98]) {
            bool near_it = true;
            for (int k = 0; k < 3; ++k) near_it = near_it && fabs(Rd<double>(arm, 0x50 + static_cast<size_t>(k) * 8) - Rd<double>(v, 0xE8 + static_cast<size_t>(k) * 8)) < 2000;
            for (int k = 0; k < 3 && near_it; ++k) now.aim[k] = static_cast<int32_t>(floor(Rd<double>(arm, 0x50 + static_cast<size_t>(k) * 8) * 1000 + 0.5));
            now.says |= near_it ? 1u << 27 : 0;
        }
        r = now;
    });
    c.told = 0;
    for (int i = 0; i < kCrewRows; ++i) kept[i] ? void(++c.told) : void(c.mine[i] = {});
}

inline bool CrewPoseAt(const CrewTruck& t, LONG64 when, double* at, float* q) {
    if (!t.count) return false;
    const int have = t.count < kCrewKept ? t.count : kCrewKept;
    const CrewMoment *a = &t.kept[(t.count - have) % kCrewKept], *b = a;
    for (int i = t.count - have; i < t.count; ++i) {
        b = &t.kept[i % kCrewKept];
        if (b->time >= when) break;
        a = b;
    }
    if (a->time > when) b = a;
    float w = b->time > a->time ? static_cast<float>(static_cast<double>(when - a->time) / static_cast<double>(b->time - a->time)) : 1;
    w = w < 0 ? 0 : w > 1 ? 1 : w;
    double far2 = 0;
    for (int k = 0; k < 3; ++k) far2 += static_cast<double>(b->at[k] - a->at[k]) * (b->at[k] - a->at[k]) * 1e-6;
    if (far2 > 400) w = 1;
    float p1[4], p2[4];
    for (int k = 0; k < 3; ++k) at[k] = (a->at[k] + static_cast<double>(b->at[k] - a->at[k]) * w) / 1000;
    UnpackTurn(a->turn, p1), UnpackTurn(b->turn, p2), MixQuat(p1, p2, w, q);
    return true;
}
inline void CrewEnds(CrewTruck& t) {
    if (t.lead >= 0) RideLeadEnds(g_crew.lead[t.lead]);
    t.lead = -1;
}
inline void CrewStops() {
    for (RideLead& l : g_crew.lead) RideLeadEnds(l);
    for (CrewTruck& t : g_crew.truck) t = {}, t.lead = -1;
}
inline bool CrewPicture() {
    for (const Piece& q : g_items.piece)
        if (q.used && q.ride && q.shown) return true;
    return false;
}
inline BYTE* CrewOfHisSam(const RidesIn& in, int* copy) {
    if (!CrewOn() || !in.plays) return nullptr;
    for (const CrewRow& r : g_crew.his) {
        if (r.state != 2 || !(r.says >> 26 & 1)) continue;
        double best = 12;
        *copy = -1;
        for (int k = 0; k < in.copies; ++k) {
            double there[3], told[3] = {r.at[0] / 1000.0, r.at[1] / 1000.0, r.at[2] / 1000.0};
            memcpy(there, in.copy_at[k], 24);
            if (const double off = Metres(there, told); off < best) best = off, *copy = k;
        }
        BYTE* const v = *copy >= 0 ? CrewTruckOf(r.name) : nullptr;
        return v && v != in.my_ride && (!SomebodyRides(v) || RidesAlong(v)) ? v : nullptr;
    }
    return nullptr;
}
inline void CrewFollow(Crew& c, const LeadIn& in, const BYTE* my_ride) {
    const double f = static_cast<double>(g_echo.freq);
    c.led = c.unknown = 0;
    for (int i = 0; i < kCrewRows; ++i) {
        const CrewRow& r = c.his[i];
        CrewTruck& t = c.truck[i];
        BYTE* const v = r.state == 2 ? CrewTruckOf(r.name) : nullptr;
        const CrewRow* const mine = CrewRowOf(c.mine, r.name);
        if (!v || PlayerDrives(v) || v == my_ride || !(r.says >> 25 & 1) || (mine && mine->says >> 25 & 1) || (r.says >> 26 & 1 && CrewPicture())) {
            c.unknown += r.state == 2 && !v;
            if (t.name) CrewEnds(t), t = {}, t.lead = -1;
            continue;
        }
        if (t.name != r.name || t.v != v) CrewEnds(t), t = {}, t.lead = -1, t.name = r.name, t.v = v;
        if (r.time != t.last) {
            const double gap = t.last ? static_cast<double>(r.time - t.last) / f : 0;
            if (gap < 0 || gap > 3) t.count = 0;
            t.last = r.time, t.news = in.now;
            CrewMoment& m = t.kept[t.count++ % kCrewKept];
            m.time = r.time, m.turn = r.turn, memcpy(m.at, r.at, 12);
        }
        const bool drives = r.says >> 24 & 1;
        const double wish = g_lead.skewed ? 0.2 : 0.25;
        t.lag = t.lag > 0 ? t.lag + (wish - t.lag) * 0.02 : wish;
        double at[3];
        float q[4], turn[9];
        if (!CrewPoseAt(t, in.now - (g_lead.skewed ? g_lead.skew : in.now - r.time) - static_cast<LONG64>(t.lag * f), at, q)) continue;
        QuatToTurn(q, turn);
        double here[3];
        memcpy(here, v + 0xE8, 24);
        const double off = Metres(here, at);
        const CrewMoment &one = t.kept[(t.count > 1 ? t.count - 2 : 0) % kCrewKept], &two = t.kept[(t.count - 1) % kCrewKept];
        for (int k = 0; k < 3; ++k)
            if (abs(one.at[k] - two.at[k]) > 30) t.moved_at = in.now;
        if (!(off > kCrewParked)) t.off_since = 0;
        else if (!t.off_since) t.off_since = in.now;
        const bool wants = drives || (t.moved_at && in.now - t.moved_at < g_echo.freq * 3) || (t.off_since && in.now - t.off_since > g_echo.freq);
        if (!wants) { CrewEnds(t); continue; }
        if (off > kLeadLost) {
            for (RideLead& l : c.lead)
                if (l.v == v) l.then = 0;
            if (in.now - t.moved_at > 0 && (!t.off_since || in.now - t.off_since > g_echo.freq / 2)) {
                alignas(32) BYTE to[0x40] = {};
                memcpy(to, at, 24), memcpy(to + 24, turn, 36);
                Call<void>(kRideMove, v, static_cast<BYTE*>(to), 0, static_cast<uint16_t>(0xFFFF)), ++c.brought, t.off_since = in.now;
            }
        }
        if (t.lead < 0) {
            for (int k = 0; k < kCrewLed && t.lead < 0; ++k)
                if (!c.lead[k].v) t.lead = k;
            if (t.lead < 0) { ++c.full; continue; }
            RideLead& l = c.lead[t.lead];
            l.v = v, SetWeak(&l.weak, v), l.then = 0, l.given = 0, l.shown = true, ++c.begun;
            memset(l.speed, 0, sizeof(l.speed)), memset(l.spin, 0, sizeof(l.spin));
        }
        RideLead& l = c.lead[t.lead];
        if (!RideAlive(l.v, l.weak)) { CrewEnds(t); continue; }
        LeadPace(l, at, turn, in.now);
        ++c.led, l.off = off;
        if (off < kLeadLost && off > c.worst) c.worst = off;
        RideWheel& w = c.wheel[t.lead];
        AcquireSRWLockExclusive(&w.lock);
        w.says = {FromByte(r.says, 0), 0, FromByte(r.says, 1), 1, FromByte(r.says, 2), 0};
        ReleaseSRWLockExclusive(&w.lock);
        if (drives && !DriverOf(v) && !HasOurWheel(v) && in.now - l.given > g_echo.freq) l.given = in.now, l.engines += GiveWheel(v, w);
        else if (!drives && HasOurWheel(v)) TakeWheel(v, true);
    }
}

inline bool CrewCarry(uint32_t ride, LONG64 when, double* at, float* q, Led& d, double dt) {
    if (!CrewOn()) return false;
    const CrewTruck* t = nullptr;
    for (const CrewTruck& k : g_crew.truck)
        if (k.name && k.name == (ride & ~1u) && k.count) t = &k;
    double truck[3], rel[3];
    float tq[4], turn[9], rel_q[4];
    if (!t || !t->v || !CrewPoseAt(*t, when, truck, tq)) return false;
    alignas(32) BYTE from[0x40] = {}, he[0x40] = {}, out[0x40] = {};
    LeadGround(truck, tq, from), LeadGround(at, q, he), Relative(from, he, rel, turn);
    if (rel[0] * rel[0] + rel[1] * rel[1] + rel[2] * rel[2] > 100) return false;
    TurnToQuat(turn, rel_q);
    const double k = d.ride == (ride & ~1u) && dt < 0.5 ? 1 - exp(-dt / 0.15) : 1;
    if (k >= 1) memcpy(d.rel, rel, sizeof(rel)), memcpy(d.rel_q, rel_q, sizeof(rel_q));
    for (int i = 0; i < 3; ++i) d.rel[i] += (rel[i] - d.rel[i]) * k;
    MixQuat(d.rel_q, rel_q, static_cast<float>(k), d.rel_q);
    d.ride = ride & ~1u, d.truck = t->v;
    QuatToTurn(d.rel_q, turn), Attach(t->v + 0xE8, d.rel, turn, out);
    memcpy(at, out, 24), TurnToQuat(reinterpret_cast<const float*>(out + 24), q);
    return ++g_crew.carried, true;
}
inline void CrewSeatNow(const Led& d, BYTE* place) {
    if (!d.ride || d.w < 1 || !d.wrote) return;
    alignas(32) BYTE out[0x40] = {};
    float turn[9];
    QuatToTurn(d.rel_q, turn), Attach(d.truck + 0xE8, d.rel, turn, out);
    if (SanePlace(reinterpret_cast<const double*>(out)) && Metres(reinterpret_cast<const double*>(out), reinterpret_cast<const double*>(place)) < 5) memcpy(place, out, 0x3C);
}
inline void CrewAfterFrame() {
    if (!CrewOn() || !LeadRuns()) return;
    for (Led& d : g_lead.led) {
        if (!d.led || !d.ride || !d.truck || d.w < 1 || !d.wrote || CrewTruckOf(d.ride) != d.truck || PuppetBody(d.id) != d.body) continue;
        alignas(32) BYTE out[0x40] = {};
        float turn[9];
        QuatToTurn(d.rel_q, turn), Attach(d.truck + 0xE8, d.rel, turn, out);
        if (SanePlace(reinterpret_cast<const double*>(out))) Call<void>(kPlaceEntity, d.body, static_cast<const void*>(out)), memcpy(d.place, out, 0x3C);
    }
}
inline int CrewGives(int i, int there, const BYTE* body, bool given, uint32_t his_marks) {
    if (!CrewOn()) return -1;
    const uint32_t here = CrewSeat(body), seat = given ? g_lead.his_bones[there].state == 2 ? g_lead.his_bones[there].ride : 0 : here;
    if (!seat) return -1;
    if (seat & 1) return (given ? here == seat : (his_marks & kMarkDrives) != 0) ? -1 : given;
    const BYTE* const v = CrewTruckOf(seat);
    const uint64_t driver = v ? DriverOf(v) : 0;
    for (int k = 0; k < kPeople && driver; ++k)
        if (g_people.mine[k].state == 2 && g_people.mine[k].id == driver && k != i) return g_puppets.owned[k].id == driver && g_puppets.owned[k].given;
    return given;
}

inline uint64_t CrewGunner(const BYTE* v) { return CrewOn() && !PlayerDrives(v) && CrewName(v) ? InterlockedIncrement(&g_crew.gun), DriverOf(v) : 0; }
inline void CrewOut() { ++g_crew.out; }
inline void CrewStep(bool world) {
    Crew& c = g_crew;
    if (!g_two_pcs) return;
    Guarded(&c.dead, "the MULEs' trucks", [&] {
        const LeadIn in = LeadInNow(world);
        if (!CrewOn() || !in.world || g_guest_elsewhere) {
            CrewStops();
            for (CrewRow& r : c.mine) r = {};
            return;
        }
        c.last = in.now;
        CrewTell(c, in, !SkyInNow(true).guest, g_items.my_ride), CrewFollow(c, in, g_items.my_ride), CrewAims(c, g_items.my_ride);
    });
    if (c.dead) CrewStops();
}
inline void LogCrew() {
    const Crew& c = g_crew;
    if (!g_log_now || !g_two_pcs) return;
    g_log_now("the MULEs' trucks: %s | told %d, led %d (begun %d, brought %d, not here %d, no room %d, worst %.2f m) | seated in both %d, carried %d, got out %d, hurt for him %d times | from its gun %ld | refused %ld", c.dead ? "OFF AFTER A FAULT" : CrewOn() ? "on" : "off",
              c.told, c.led, c.begun, c.brought, c.unknown, c.full, c.worst, g_lead.no[static_cast<int>(LeadNo::Sits)], c.carried, c.out, c.blows, c.gun, c.refused);
}

}
