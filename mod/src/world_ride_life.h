#pragma once

namespace ds2coop {

constexpr int kBlowTable = 39;
constexpr uint32_t kRideHit = 0x1F24770;
constexpr uint32_t kRideAttackOf = 0xABEFE0;
constexpr float kBlowMost = 60000, kBlowLeaves = 1;
constexpr double kBlowPause = 0.083;

struct RideBlow {
    int number;
    int run;
    float total;
    int to;
};
static_assert(sizeof(RideBlow) == 16, "sent as it lies here");
constexpr Field kBlowSent[] = {{0, static_cast<int>(sizeof(RideBlow)), false}};

struct BlowsMine {
    RideBlow row[kRideRows] = {};
    volatile LONG sum[kRideRows] = {};
    volatile LONG64 last[kRideRows][2] = {};
    volatile LONG64 at[kRideRows] = {};
    int run = 0;
    volatile LONG hits = 0, again = 0, others = 0, nothing = 0;
};
struct HisBlows {
    RideBlow row[kRideRows] = {};
    volatile LONG refused = 0;
};
struct BlowTaken {
    int number, run;
    float total;
};
struct RideLife {
    bool on = false;
    volatile LONG dead = 0;
    Detour hit;
    BlowTaken taken[kRideRows] = {};
    int put = 0, ridden = 0, spared = 0, busy = 0, shown = 0, worn = 0, passed = 0;
    double amount = 0;
};
inline BlowsMine g_my_blows;
inline HisBlows g_his_blows;
inline RideLife g_ride_life;

inline bool GoodBlow(const RideBlow& b) { return b.number > 0 && b.run > 0 && Finite(b.total) && b.total >= 0 && b.total <= 1e6f && !b.to; }
inline void SetBlowTableAt(Tables* all, RideBlow* first, HisBlows* with) {
    if (!first || all->tables != kBlowTable) return;
    Table& t = all->table[kBlowTable];
    all->tables = kBlowTable + 1;
    t.first = reinterpret_cast<BYTE*>(first), t.stride = sizeof(RideBlow), t.slots = kRideRows, t.field = kBlowSent, t.fields = 1, t.with = with;
    t.live = [](const Table&, const BYTE* e, int, uint64_t* key) { return *key = static_cast<uint64_t>(As<RideBlow>(e).run), As<RideBlow>(e).number > 0; };
    t.begin = t.end = [](const Table&, BYTE* e) { As<RideBlow>(e) = {}; };
    t.good = [](const Table& tb, const BYTE* e) {
        const bool good = GoodBlow(As<RideBlow>(e));
        if (!good && tb.with) InterlockedIncrement(&static_cast<HisBlows*>(tb.with)->refused);
        return good;
    };
    t.ready = [](const Table&, BYTE*, uint64_t) {};
}
inline void SetBlowTable(Tables* all, const TableSet& in) {
    if (in.shells == g_shots.his) SetBlowTableAt(all, g_his_blows.row, &g_his_blows);
    else if (g_net.mine.shells && in.shells == g_net.mine.shells) SetBlowTableAt(all, g_my_blows.row, nullptr);
}

inline void TakeBlow(BlowsMine& b, int i, BYTE* part, LONG64 now) {
    volatile SHORT* const flags = reinterpret_cast<volatile SHORT*>(part + 0xA0);
    const SHORT was = InterlockedAnd16(flags, static_cast<SHORT>(~6));
    if (!(was & 2)) return void(InterlockedIncrement(&b.nothing));
    const float amount = Rd<float>(part, 0x18);
    const uint64_t sort = Rd<uint64_t>(part, 0x10);
    volatile LONG64* const last = &b.last[i][sort >> 30 & 1];
    const LONG64 serial = 1ll << 32 | Rd<uint32_t>(part, 0x20);
    if (!Finite(amount) || !(amount > 0)) return void(InterlockedIncrement(&b.nothing));
    const LONG64 before = b.at[i];
    if (*last == serial || (before && static_cast<double>(now - before) < kBlowPause * static_cast<double>(g_echo.freq))) return void(InterlockedIncrement(&b.again));
    InterlockedExchange64(last, serial);
    if (!(sort & 0x10)) InterlockedExchange64(&b.at[i], now);
    InterlockedExchangeAdd(&b.sum[i], static_cast<LONG>((amount < kBlowMost ? amount : kBlowMost) * 16 + 0.5f));
    InterlockedIncrement(&b.hits);
}
inline bool RideHitHook(BYTE* part, BYTE* hit, BYTE* v, BYTE* again) {
    const auto game = [&] { return reinterpret_cast<bool (*)(BYTE*, BYTE*, BYTE*, BYTE*)>(g_ride_life.hit.call_original)(part, hit, v, again); };
    if (g_ride_life.dead || g_echo.off || !v || part != v + 0x8B0) return game();
    int i = -1;
    bool mine = false;
    __try {
        for (int k = 0; k < kRideRows && Rd<int>(v, 0x498) == kRideKind; ++k)
            if (g_his_rides.stand[k].v == v && !g_his_rides.stand[k].borrowed) i = k;
        if (i >= 0 && hit) {
            const BYTE* const attack = Call<const BYTE*>(kRideAttackOf, hit);
            const uint64_t who = attack ? Rd<uint64_t>(attack, 0x20) : ~0ull;
            BYTE* const by = who != ~0ull ? Call<BYTE*>(kEntityOfId, nullptr, &who) : nullptr;
            const int whose = by ? WhoseSound(by) : -1;
            mine = whose == 0 || whose == 1;
        }
    } __except (FeatureFault(GetExceptionInformation(), &g_ride_life.dead, "hits on his vehicles")) {
        return false;
    }
    if (i < 0) return game();
    if (!mine) return InterlockedIncrement(&g_my_blows.others), false;
    const bool took = game();
    __try {
        if (took) TakeBlow(g_my_blows, i, part, Clock());
    } __except (FeatureFault(GetExceptionInformation(), &g_ride_life.dead, "hits on his vehicles")) {
    }
    return took;
}
inline void BlowsTell(BlowsMine& b, const RidesHis& h, LONG64 now) {
    for (int i = 0; i < kRideRows; ++i) {
        const RideStand& s = h.stand[i];
        RideBlow& r = b.row[i];
        const int number = s.state == kRideStands ? s.number : 0;
        if (r.number && h.row[i].number != r.number) r = {};
        const LONG sum = InterlockedExchange(&b.sum[i], 0);
        if (!sum || !number) continue;
        if (r.number != number) {
            if (!b.run) b.run = static_cast<int>(now & 0x3FFFFFFF);
            r = {number, b.run = b.run % 0x7FFFFFF0 + 1, 0, 0};
        }
        r.total += static_cast<float>(sum) / 16;
        if (r.total > 1e6f) r = {};
    }
}

struct RideLock {
    CRITICAL_SECTION* const lock;
    const bool held;
    explicit RideLock(BYTE* v) : lock(reinterpret_cast<CRITICAL_SECTION*>(v + 0x2A8)), held(TryEnterCriticalSection(lock) != 0) {}
    ~RideLock() { if (held) LeaveCriticalSection(lock); }
    RideLock(const RideLock&) = delete;
    RideLock& operator=(const RideLock&) = delete;
};
inline bool RideSettles(const BYTE* v) {
    const BYTE* const g = Global(kGameState);
    return !(g && Rd<BYTE>(g, 0x160) & 0x40) && !(Rd<float>(v, 0x93C) > 0) && !(v[0x950] & 1) && !(Rd<uint32_t>(v, 0x4E8) & 4);
}
inline void BlowsPlay(RideLife& l, const HisBlows& his, const RidesMine& mine, const BYTE* my_ride) {
    for (int i = 0; i < kRideRows; ++i) {
        const RideMine& m = mine.ride[i];
        BlowTaken& t = l.taken[i];
        if (t.number != m.row.number) t = {m.row.number, 0, 0};
        if (!m.row.number || m.lent || m.row.of || !RideAlive(m.v, m.weak)) continue;
        for (const RideBlow& b : his.row) {
            if (b.number != m.row.number) continue;
            if (b.run != t.run) t.run = b.run, t.total = 0;
            const float more = b.total - t.total;
            if (!(more > 0)) continue;
            if (m.v == my_ride || SomebodyRides(m.v)) {
                ++l.ridden, t.total = b.total;
                continue;
            }
            const RideLock lock(m.v);
            if (!lock.held) {
                ++l.busy;
                continue;
            }
            if (!RideSettles(m.v)) {
                ++l.passed;
                continue;
            }
            t.total = b.total;
            const float life = Rd<float>(m.v, 0x910), due = Rd<float>(m.v, 0x918), most = life - due - kBlowLeaves;
            if (!Finite(life) || !Finite(due) || !(most > 0)) {
                ++l.spared;
                continue;
            }
            l.spared += more > most;
            PutAt<float>(m.v, 0x918, due + (more < most ? more : most));
            ++l.put, l.amount += more < most ? more : most;
        }
    }
}
inline void RideAges(RideMine* m, const RideRow& now) {
    m->row.life = now.life, m->row.whole = now.whole, m->row.battery = now.battery;
    if (!m->wear.stage) memcpy(m->row.wear, now.wear, sizeof(now.wear)), m->row.wreck = now.wreck;
}
constexpr float kWearSeen = 0.1f;
inline void RideWears(BYTE* v, RideWear& w) {
    static constexpr int kWear[5] = {0xF1C, 0xF14, 0xF20, 0xF24, 0xF28};
    if (w.stage == 1) v[0xF38] |= 8, w.stage = 2;
    else if (w.stage == 2 && !(v[0xF38] & 8)) {
        for (int i = 0; i < 5; ++i) PutAt<float>(v, static_cast<size_t>(kWear[i]), w.to[i]);
        v[0xF38] |= w.wreck ? 3 : 1, w.stage = 0, ++g_ride_life.worn;
    }
}
inline void RideWearsAs(RideWear& w, const RideRow& r) {
    bool other = w.wreck != r.wreck;
    for (int i = 0; i < 5; ++i) other = other || fabsf(w.to[i] - r.wear[i]) >= kWearSeen;
    if (other) memcpy(w.to, r.wear, sizeof(w.to)), w.wreck = r.wreck, w.stage = 1;
}
inline bool RideTakesLife(BYTE* v, const RideRow& r) {
    if (fabsf(Rd<float>(v, 0x910) - r.life) < 0.01f && fabsf(Rd<float>(v, 0x91C) - r.whole) < 0.0015f && fabsf(Rd<float>(v, 0x968) - r.battery) < 0.01f) return true;
    const RideLock lock(v);
    if (!lock.held) return ++g_ride_life.busy, false;
    PutAt<float>(v, 0x910, r.life), PutAt<float>(v, 0x91C, r.whole), PutAt<float>(v, 0x968, r.battery);
    return ++g_ride_life.shown, true;
}
inline void RideShowsLife(BYTE* v, const RideRow& r, RideWear& w) { RideTakesLife(v, r), RideWearsAs(w, r), RideWears(v, w); }
inline void RideLivesAs(RidesHis& h) {
    for (int i = 0; i < kRideRows; ++i) {
        RideStand& s = h.stand[i];
        const RideRow& r = h.row[i];
        if (s.state == kRideStands && !s.borrowed && r.number == s.number && r.serial == s.serial && r.how == kRideParked && RideAlive(s.v, s.weak)) RideShowsLife(s.v, r, s.wear);
    }
}

inline void RideLifeStep(const BYTE* my_ride) {
    if (!g_ride_life.on) return;
    Guarded(&g_ride_life.dead, "hits on his vehicles", [&] {
        BlowsTell(g_my_blows, g_his_rides, Clock());
        BlowsPlay(g_ride_life, g_his_blows, g_my_rides, my_ride);
        RideLivesAs(g_his_rides);
    });
}
inline void PrepareRideLife(NearPage& page) {
    static const struct { uint32_t at; BYTE n, bytes[16]; } known[] = {
        {kRideHit, 16, {0x48, 0x89, 0x5C, 0x24, 0x10, 0x48, 0x89, 0x6C, 0x24, 0x18, 0x56, 0x57, 0x41, 0x54, 0x41, 0x56}},
        {0x1F2478F, 5, {0xC5, 0xF8, 0x2F, 0x41, 0x60}},
        {0x1F247BB, 4, {0x48, 0x8B, 0x4D, 0x20}},
        {kRideAttackOf, 16, {0x48, 0x89, 0x5C, 0x24, 0x08, 0x57, 0x48, 0x83, 0xEC, 0x20, 0x48, 0x8B, 0x41, 0x20, 0xBA, 0x38}},
        {0x1F23C60, 15, {0x48, 0x8B, 0xC4, 0x48, 0x89, 0x58, 0x18, 0x57, 0x48, 0x81, 0xEC, 0xF0, 0x00, 0x00, 0x00}},
        {0x1F23860, 16, {0x40, 0x53, 0x56, 0x41, 0x55, 0x41, 0x57, 0x48, 0x83, 0xEC, 0x78, 0xC5, 0xFA, 0x10, 0x41, 0x70}},
        {0x1F2511D, 15, {0xC5, 0xFA, 0x10, 0x81, 0x8C, 0x00, 0x00, 0x00, 0x0F, 0xB6, 0x81, 0xA0, 0x00, 0x00, 0x00}},
        {0x1F25195, 7, {0xF6, 0x80, 0x60, 0x01, 0x00, 0x00, 0x40}},
        {0x1F25555, 4, {0x44, 0x89, 0x73, 0x68}},
        {0x1F238F0, 5, {0x48, 0x0F, 0xBA, 0xE1, 0x1E}}, {0x1F2398E, 4, {0xF6, 0x43, 0x10, 0x10}},
        {0x1F25179, 8, {0x41, 0xF6, 0x80, 0xE8, 0x04, 0x00, 0x00, 0x04}},
        {0x1F249E2, 5, {0xC5, 0xFA, 0x5C, 0x71, 0x68}},
    };
    bool same = g_rides.on;
    for (const auto& k : known) same = same && !memcmp(g_echo.base + k.at, k.bytes, k.n);
    g_ride_life.on = same && g_ride_life.hit.Prepare(page, g_echo.base + kRideHit, reinterpret_cast<const void*>(&RideHitHook), 5);
}
inline void OpenRideLife() {
    if (g_ride_life.on) g_ride_life.on = g_rides.on && g_ride_life.hit.Enable();
}
inline void LogRideLife() {
    const RideLife& l = g_ride_life;
    const BlowsMine& b = g_my_blows;
    if (!g_log_now || !g_two_pcs) return;
    g_log_now("  hits: %s | mine on his: told %ld, too soon after the last %ld, without effect %ld, by others and not counted here %ld | his on mine: put in %d times, %.0f in all, not with somebody in it %d, not the last of its life %d, a moment later %d, waited while the game took nothing %d, refused %ld | life or battery put on %d times, dirt and rust %d times",
              !l.on ? "OFF (the game's code differs)" : l.dead ? "OFF AFTER A FAULT" : "on", b.hits, b.again, b.nothing, b.others, l.put, l.amount, l.ridden, l.spared, l.busy, l.passed, g_his_blows.refused, l.shown, l.worn);
}

}
