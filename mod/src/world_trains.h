#pragma once

namespace ds2coop {

constexpr uint32_t kMoveTrain = 0x1E65AC0;
constexpr uint32_t kPutTrain = 0x1E66CC0;
constexpr uint32_t kRouteTrain = 0x1E66E90;
constexpr uint32_t kLoadTrain = 0x1E642E0;
constexpr uint32_t kPaintTrain = 0x1E640F0;
constexpr uint32_t kTrainPaint = 0x4207190, kPartOfType = 0x11FFA0, kDropPart = 0x136E90, kNewName = 0x2070190, kGivePart = 0x1484A0;
constexpr int kTrainTable = 53;
constexpr double kTrainSeen = 400;

struct TrainHooks {
    Detour move;
    bool on = false;
    volatile LONG dead = 0;
    LONG refused = 0;
};
inline TrainHooks g_train_hooks;

inline uint32_t TrainLook(const BYTE* c) {
    return static_cast<uint32_t>(Rd<int>(c, 0x1C0) & 0xFF) | static_cast<uint32_t>(Rd<int>(c, 0x1C4) & 0xFF) << 8 | (Rd<BYTE>(c, 0x159) ? 1u << 16 : 0) | (Rd<BYTE>(c, 0x15B) ? 1u << 17 : 0);
}
inline void DressTrain(BYTE* c, uint32_t look) {
    const BYTE dark = look >> 16 & 1, paint = look >> 17 & 1;
    const bool was = c[0x159] != 0;
    c[0x159] = dark;
    if (dark && !was) {
        BYTE* const e = Rd<BYTE*>(c, 0x48);
        if (BYTE* const part = Call<BYTE*>(kPartOfType, e + 0xA0, g_echo.base + kTrainPaint)) Call<void>(kDropPart, e, part, static_cast<uint8_t>(1));
        if (BYTE* const what = Rd<BYTE*>(c, 0x1F0); what && !(Rd<uint64_t>(e, 0x98) >> 9 & 1)) {
            alignas(16) BYTE name[32] = {};
            Call<void*>(kGivePart, e, what, Call<void*>(kNewName, name));
        }
    }
    c[0x351] = 1;
    Call<void>(kLoadTrain, c, static_cast<int>(look & 0xFF), static_cast<int>(static_cast<signed char>(look >> 8 & 0xFF)));
    if (!dark && (was || (c[0x15B] != 0) != (paint != 0))) Call<void>(kPaintTrain, c, paint);
}
inline ds2more::OneTrain ReadTrain(const BYTE* c) {
    ds2more::OneTrain t = {};
    t.line = Rd<BYTE>(c, 0x330), t.back = Rd<BYTE>(c, 0x100) != 0, t.stop = Rd<int>(c, 0x128), t.stops = Rd<int>(c, 0x108);
    t.at = Rd<double>(c, 0xA0), t.length = Rd<double>(c, 0xA8), t.speed = Rd<float>(c, 0x1AC), t.waited = Rd<float>(c, 0x258);
    for (int i = 0; i < 3; ++i) t.pos[i] = static_cast<float>(Rd<double>(c, 0xC0 + 8 * i));
    t.look = TrainLook(c);
    t.rides = Rd<BYTE>(c, 0x1B0) != 0, t.keeps = Rd<BYTE>(c, 0x15E) || Rd<BYTE>(c, 0x25C);
    const BYTE* const kind = Rd<const BYTE*>(c, 0x30);
    t.cruise = (kind ? Rd<float>(kind, 0x5C) : 16) * (t.line >= 100 && t.line <= 103 ? 2 : 1);
    return t;
}
inline void MoveTrainHook(BYTE* train, float dt) {
    ds2more::Trains& all = ds2more::g_trains;
    TrainHooks& h = g_train_hooks;
    const auto original = reinterpret_cast<void (*)(BYTE*, float)>(h.move.call_original);
    if (g_echo.off || h.dead || !train) return original(train, dt);
    ds2more::TrainOrder order = {};
    const LONG64 now = Clock();
    AcquireSRWLockShared(&all.lock);
    for (const ds2more::OneTrain& t : all.train)
        if (t.train == train) order = t.order;
    ReleaseSRWLockShared(&all.lock);
    bool put = false;
    if (order.at && now - order.at < g_echo.freq / 2 && dt > 0) {
        if (order.put && !Rd<BYTE>(train, 0x15E) && order.stop >= 0 && order.stop < Rd<int>(train, 0x108)) {
            Call<void>(kPutTrain, train, order.to);
            memcpy(train + 0x128, &order.stop, 4);
            Call<void>(kRouteTrain, train);
            memcpy(train + 0x1AC, &order.speed, 4), put = true;
        } else dt *= order.pace;
    }
    original(train, dt);
    const bool dress = order.at && order.dress && !Rd<BYTE>(train, 0x15E) && !Rd<BYTE>(train, 0x25C);
    if (dress) DressTrain(train, order.look);
    ds2more::OneTrain t = ReadTrain(train);
    AcquireSRWLockExclusive(&all.lock);
    ds2more::OneTrain *mine = nullptr, *open = nullptr;
    for (ds2more::OneTrain& o : all.train)
        if (o.train == train) mine = &o;
        else if (!o.train) open = &o;
    if (!mine && open) *open = {}, open->train = train, open->serial = ++all.serials, open->since = now, mine = open;
    if (mine) {
        t.train = train, t.serial = mine->serial, t.since = mine->since, t.name = mine->name, t.order = mine->order, t.seen = now, t.dressed = dress ? now : mine->dressed, t.ran = dt > 0 ? now : mine->ran;
        if (put) t.order.put = false, ++all.puts;
        if (dress) t.order.dress = false, ++all.dressed;
        *mine = t;
    }
    ReleaseSRWLockExclusive(&all.lock);
}

constexpr Field kTrainSent[] = {{offsetof(ds2more::TrainRow, when), 8, true}, {offsetof(ds2more::TrainRow, name), sizeof(ds2more::TrainRow) - offsetof(ds2more::TrainRow, name), false}};
inline void SetTrainTable(Tables* all, const TableSet& in) {
    ds2more::TrainSeat& seat = ds2more::g_trains.seat[kSeat - 1];
    ds2more::TrainRow* const list = in.shells == g_shots.his ? seat.his : g_net.mine.shells && in.shells == g_net.mine.shells ? seat.mine : nullptr;
    if (!list || all->tables > kTrainTable) return;
    FillTables(all, kTrainTable);
    Table& t = all->table[kTrainTable];
    all->tables = kTrainTable + 1;
    t.first = reinterpret_cast<BYTE*>(list), t.stride = sizeof(ds2more::TrainRow), t.slots = ds2more::kTrains, t.field = kTrainSent, t.fields = 2, t.with = &g_train_hooks;
    t.live = [](const Table&, const BYTE* e, int, uint64_t* key) { return *key = As<ds2more::TrainRow>(e).key, As<ds2more::TrainRow>(e).key != 0; };
    t.begin = [](const Table&, BYTE* e) { As<ds2more::TrainRow>(e).key = 0; };
    t.good = [](const Table&, const BYTE* e) {
        const ds2more::TrainRow& m = As<ds2more::TrainRow>(e);
        const bool good = m.when > 0 && m.name && m.at >= -10 && m.at < 1e5f && m.speed >= 0 && m.speed < 200 && m.waited >= 0 && m.waited < 1e6f && m.run >= 0 && m.stop >= 0 && (m.look & 0xFF) < 32 && !(m.look >> 18) &&
                          fabsf(m.pos[0]) < 1e5f && fabsf(m.pos[1]) < 1e5f && fabsf(m.pos[2]) < 1e5f && m.back < 2 && m.rides < 2;
        if (!good) ++g_train_hooks.refused;
        return good;
    };
    t.ready = [](const Table&, BYTE* e, uint64_t key) { As<ds2more::TrainRow>(e).key = key; };
    t.end = [](const Table&, BYTE* e) { As<ds2more::TrainRow>(e).key = 0; };
}

inline double TrainSeconds(LONG64 ticks) { return static_cast<double>(ticks) / static_cast<double>(g_echo.freq); }
inline int HisNumber() {
    const int him = static_cast<int>(ds2more::g_table.seat[kSeat].player);
    return him ? him : g_friend_link ? 0 : ds2more::g_table.me == 1 ? 2 : 1;
}
inline void TellTrains(ds2more::Trains& all, ds2more::TrainSeat& seat, const ds2more::OneTrain* train, LONG64 now) {
    for (int i = 0; i < ds2more::kTrains; ++i) {
        const ds2more::OneTrain& t = train[i];
        ds2more::TrainRow& r = seat.mine[i];
        if (!t.train || !t.name) { r = {}; continue; }
        const double every = t.rides ? 0.1 : r.stop != t.stop || (r.speed > 0) != (t.speed > 0) ? 0.2 : 0.8;
        if (r.key == t.serial && now - r.when < static_cast<LONG64>(every * static_cast<double>(g_echo.freq))) continue;
        r.key = t.serial, r.when = t.seen, r.name = t.name, r.run = all.runs ? static_cast<float>(TrainSeconds(now - all.runs)) : 0;
        r.line = t.line, r.back = t.back, r.rides = t.rides, r.stop = t.stop, r.look = t.look, r.at = static_cast<float>(t.at), r.speed = t.speed, r.waited = t.waited;
        memcpy(r.pos, t.pos, 12);
    }
}
inline double AlongLine(const ds2more::OneTrain& t, double his) {
    double d = (his - t.at) * (t.back ? -1 : 1);
    if (t.length > 1) d -= t.length * floor(d / t.length + 0.5);
    return d;
}
inline const ds2more::TrainRow* TrainNamed(const ds2more::TrainSeat& s, uint32_t name) {
    for (const ds2more::TrainRow& r : s.his)
        if (r.key && r.name == name) return &r;
    return nullptr;
}
inline void NameTrains(ds2more::OneTrain* mine, const ds2more::TrainSeat& lead) {
    bool taken[ds2more::kTrains] = {}, has[ds2more::kTrains] = {};
    for (int i = 0; i < ds2more::kTrains; ++i)
        for (int k = 0; mine[i].train && k < ds2more::kTrains; ++k)
            if (lead.his[k].key && !taken[k] && lead.his[k].name == mine[i].name && lead.his[k].line == mine[i].line && lead.his[k].back == mine[i].back) {
                taken[k] = has[i] = true;
                break;
            }
    for (;;) {
        double best = 1e9;
        int from = -1, to = -1;
        for (int i = 0; i < ds2more::kTrains; ++i)
            for (int k = 0; mine[i].train && !has[i] && k < ds2more::kTrains; ++k) {
                if (!lead.his[k].key || taken[k] || lead.his[k].line != mine[i].line || lead.his[k].back != mine[i].back) continue;
                if (const double d = fabs(AlongLine(mine[i], lead.his[k].at)); d < best) best = d, from = i, to = k;
            }
        if (from < 0) return;
        has[from] = taken[to] = true, mine[from].name = lead.his[to].name;
    }
}
inline void RideAnother(ds2more::Trains& all, ds2more::OneTrain* mine, const double* me) {
    auto rider = [&](uint32_t name, int below) {
        for (const ds2more::TrainSeat& s : all.seat)
            if (const ds2more::TrainRow* const r = s.fresh && s.number < below ? TrainNamed(s, name) : nullptr; r && r->rides) return true;
        return false;
    };
    for (int i = 0; i < ds2more::kTrains; ++i) {
        ds2more::OneTrain& t = mine[i];
        if (!t.train || !t.rides || !t.name || !rider(t.name, ds2more::g_table.me)) continue;
        ds2more::OneTrain* other = nullptr;
        double most = -1;
        for (int k = 0; k < ds2more::kTrains; ++k) {
            ds2more::OneTrain& u = mine[k];
            if (k == i || !u.train || !u.name || u.rides || u.keeps || u.line != t.line || u.back != t.back || rider(u.name, 99)) continue;
            const double at[3] = {u.pos[0], u.pos[1], u.pos[2]};
            if (const double d = Apart2(at, me); d > most) most = d, other = &u;
        }
        if (!other) continue;
        Event("trains: another player rides %X already, so mine is %X from now on (line %d)", t.name, other->name, t.line);
        const uint32_t name = t.name;
        t.name = other->name, other->name = name;
    }
}
inline void FollowTrains(ds2more::Trains& all, ds2more::OneTrain* mine, const double* me, LONG64 now) {
    const int self = ds2more::g_table.me;
    double longest = all.runs ? TrainSeconds(now - all.runs) : 0;
    int lead = -1, number = self;
    for (int s = 0; s < ds2more::kSeats; ++s) {
        ds2more::TrainSeat& seat = all.seat[s];
        LONG64 newest = 0;
        double run = 0;
        for (const ds2more::TrainRow& r : seat.his)
            if (r.key && r.when > newest) newest = r.when, run = r.run + TrainSeconds(now - r.when);
        seat.fresh = seat.open && newest && now - newest < 3 * g_echo.freq;
        if (!seat.fresh || run < 1) continue;
        if (run > longest + 1 || (run > longest - 1 && seat.number && seat.number < number)) longest = run, lead = s, number = seat.number;
    }
    all.lead = lead;
    if (lead >= 0) NameTrains(mine, all.seat[lead]);
    RideAnother(all, mine, me);
    double worst = 0;
    for (int i = 0; i < ds2more::kTrains; ++i) {
        ds2more::OneTrain& t = mine[i];
        if (!t.train) continue;
        if (!t.name) t.name = static_cast<uint32_t>(self) << 24 | (t.serial & 0xFFFFFF);
        const ds2more::TrainRow* his = lead >= 0 ? TrainNamed(all.seat[lead], t.name) : nullptr;
        LONG64 late = 0;
        int rider = t.rides ? self : 99;
        if (t.rides) his = nullptr;
        for (const ds2more::TrainSeat& s : all.seat) {
            const ds2more::TrainRow* const r = s.fresh ? TrainNamed(s, t.name) : nullptr;
            if (r && r->rides && s.number < rider) his = r, rider = s.number, late = t.rides ? 0 : s.lag;
        }
        ds2more::TrainOrder o = {};
        if (his && t.length > 1) {
            const double gone = TrainSeconds(now - late - his->when), old = gone < -0.5 ? -0.5 : gone > 1.5 ? 1.5 : gone;
            const double there = his->at + (t.back ? -1 : 1) * his->speed * old, ahead = AlongLine(t, there);
            const double off = fabs(ahead), there_pos[3] = {his->pos[0], his->pos[1], his->pos[2]}, here_pos[3] = {t.pos[0], t.pos[1], t.pos[2]};
            const double near2 = Apart2(here_pos, me), far2 = Apart2(there_pos, me);
            const bool unseen = near2 > kTrainSeen * kTrainSeen && far2 > kTrainSeen * kTrainSeen;
            const bool ridden = his->rides != 0, close = near2 < 80 * 80;
            const bool stand = his->speed < 0.1f && t.speed < 0.1f && off < 3;
            o.at = now, o.pace = 1;
            if (!t.keeps && !t.rides && ((off > 25 && unseen) || (ridden && off > 6))) {
                o.put = true, o.stop = his->stop, o.speed = his->speed;
                o.to = static_cast<float>(there < 0 ? 0 : there > t.length ? t.length : there);
                if (static int told = 0; told < 80 && now - t.ran < g_echo.freq / 2 && ++told)
                    Event("trains: %X put from %.1f to %.1f of %.0f m (line %d%s, stop %d, his %d, speed %.1f, his %.1f)%s%s", t.name, t.at, there, t.length, t.line, t.back ? " back" : "", t.stop, his->stop, t.speed, his->speed,
                          ridden ? ", he rides on it" : "", unseen ? ", out of sight" : "");
            } else if (his->speed < 0.1f && t.speed < 0.1f && off < 3 && !ridden) {
                o.pace = static_cast<float>(1 + (his->waited + gone - t.waited) / 3);
            } else {
                const double speed = t.speed > 4 ? t.speed : 4;
                o.pace = static_cast<float>(1 + ahead / ((ridden ? 0.4 : 3) * speed));
            }
            if (his->look != t.look && !t.keeps && !t.rides && (unseen || ridden || o.put || stand || near2 > 200.0 * 200.0) && now - t.dressed > 5 * g_echo.freq) o.dress = true, o.look = his->look;
            const float low = ridden ? 0.0f : close ? 0.8f : 0.4f, high = ridden ? 3.0f : close ? 1.25f : 2.0f;
            o.pace = o.pace < low ? low : o.pace > high ? high : o.pace;
            if (off > worst) worst = off;
            ++all.followed;
        }
        t.order = o;
    }
    all.worst = worst;
}
inline void TrainStep(bool world, bool open) {
    ds2more::Trains& all = ds2more::g_trains;
    TrainHooks& h = g_train_hooks;
    ds2more::TrainSeat& seat = all.seat[kSeat - 1];
    const BYTE* const sam = static_cast<const BYTE*>(g_echo.sam_entity);
    seat.open = world && open && sam && all.on, seat.number = HisNumber(), seat.lag = g_show.lag;
    if (h.dead || !all.on) return;
    Guarded(&h.dead, "the trains", [&] {
        static ds2more::OneTrain now_there[ds2more::kTrains];
        const LONG64 now = Clock();
        if (now - all.decided > g_echo.freq / 200) {
            all.decided = now;
            AcquireSRWLockExclusive(&all.lock);
            LONG64 ran = 0;
            for (ds2more::OneTrain& t : all.train) {
                if (t.train && now - t.seen > g_echo.freq) t = {};
                if (t.train && t.ran > ran) ran = t.ran;
            }
            if (!ran || now - ran > g_echo.freq / 2) all.runs = 0;
            else if (!all.runs) all.runs = now;
            memcpy(now_there, all.train, sizeof(now_there));
            ReleaseSRWLockExclusive(&all.lock);
            bool any = false;
            for (const ds2more::TrainSeat& s : all.seat) any = any || s.open;
            if (any && sam) FollowTrains(all, now_there, reinterpret_cast<const double*>(sam + 0xE8), now);
            AcquireSRWLockExclusive(&all.lock);
            for (int i = 0; i < ds2more::kTrains; ++i) {
                ds2more::OneTrain& t = all.train[i];
                if (!t.train || t.train != now_there[i].train || t.serial != now_there[i].serial) continue;
                t.name = any ? now_there[i].name : 0, t.order = any ? now_there[i].order : ds2more::TrainOrder{};
            }
            ReleaseSRWLockExclusive(&all.lock);
        }
        if (seat.open) TellTrains(all, seat, now_there, now);
        else
            for (ds2more::TrainRow& r : seat.mine) r = {};
    });
}
inline void PrepareTrains(NearPage& page) {
    static const BYTE start[] = {0x4C, 0x8B, 0xDC, 0x57, 0x48, 0x81, 0xEC, 0x60, 0x01, 0x00, 0x00};
    TrainHooks& h = g_train_hooks;
    h.on = kSeat == 1 && !memcmp(g_echo.base + kMoveTrain, start, sizeof(start)) && h.move.Prepare(page, g_echo.base + kMoveTrain, reinterpret_cast<const void*>(&MoveTrainHook), 11);
}
inline void OpenTrains() {
    if (g_train_hooks.on) g_train_hooks.on = g_train_hooks.move.Enable(), ds2more::g_trains.on = g_train_hooks.on;
}
inline void LogTrains() {
    const ds2more::Trains& all = ds2more::g_trains;
    if (!g_log_now || kSeat != 1) return;
    int count = 0;
    for (const ds2more::OneTrain& t : all.train) count += t.train != nullptr;
    if (count || !all.on || g_train_hooks.dead)
        g_log_now("trains: %s | here %d | %s | farthest off %.1f m, put %ld, look taken over %ld, refused %ld", g_train_hooks.dead ? "OFF (a fault)" : all.on ? "in step" : "NOT ON", count,
                  all.lead < 0 ? "mine lead" : all.lead == 0 ? "I follow player link 1" : "I follow another link", all.worst, all.puts, all.dressed, g_train_hooks.refused);
}

}
