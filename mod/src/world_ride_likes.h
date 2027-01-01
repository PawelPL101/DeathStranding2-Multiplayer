#pragma once

namespace ds2coop {

constexpr int kRideLikeTable = 42;
constexpr uint32_t kLikeMake = 0x1E133E0;
constexpr uint32_t kLikeHold = 0x1F3AE60;
constexpr uint32_t kRideLikeName = 0x1068, kRideLikeEntry = 0x1074, kRideLikeHolder = 0x1078;

struct RideLike {
    BYTE state, rest[3];
    uint32_t number, run;
    int hand, use, likes;
};
static_assert(sizeof(RideLike) == 24 && offsetof(RideLike, number) == 4);
struct RideLikeCopy { int hand, use, place; };
struct RideLikes {
    volatile LONG entries = 0, gave = 0, got = 0;
    RideLike mine[kRideRows * 2] = {}, his[kRideRows * 2] = {};
    OwnerDone done[kRideRows] = {};
    OwnerWait wait[kRideRows] = {};
    RideLikeCopy copy[kRideRows] = {};
    LONG64 looked = 0;
    uint32_t runs = 0;
    volatile LONG dead = 0, refused = 0;
    int none = 0;
    bool on = false;
};
inline RideLikes g_ride_likes;

inline BYTE LikeKind(int type) { return type == kTruckRide ? 0x29 : type == kBikeRide ? 0x28 : 0x2F; }
inline void RideLikesOfMine(RideLikes& w, int i) {
    const RideMine& r = g_my_rides.ride[i];
    RideLike& e = w.mine[i];
    OwnerDone& d = w.done[i];
    if (!r.row.number || r.row.of) return void((e = {}, LikesOfOthers(g_owners, d, 0, 0), d = {}));
    if (!RideAlive(r.v, r.weak)) return;
    const uint32_t number = static_cast<uint32_t>(r.row.number);
    if (d.number != number) LikesOfOthers(g_owners, d, 0, 0), d = {}, d.number = number;
    const int entry = Rd<int>(r.v, kRideLikeEntry);
    const LikesNow l = ReadLikes(g_owners, entry, &d.place, false);
    const RideLike& ask = w.his[kRideRows + i];
    if (l.there && ask.state == 2 && ask.number == number) {
        if (d.run != ask.run) d.run = ask.run, d.hand = d.use = 0;
        const int hand = ask.hand - d.hand, use = ask.use - d.use;
        if (hand >= 0 && use >= 0 && (hand || use)) {
            if (Rd<int>(r.v, 0x498) != 2) {
                OwnerWait& s = w.wait[i];
                if (s.number != number) s = {}, s.number = number;
                s.type = l.type, s.hand = LikesCut(int64_t{s.hand} + hand), s.use = LikesCut(int64_t{s.use} + use);
            }
            InterlockedExchangeAdd(&w.got, hand + use);
            d.hand = ask.hand, d.use = ask.use, d.all = LikesCut(int64_t{d.all} + hand + use);
        }
    }
    if (l.there) LikesOfOthers(g_owners, d, entry, d.all);
    RideLike n = {};
    n.state = 2, n.number = number, n.run = d.run, n.hand = d.hand, n.use = d.use;
    n.likes = l.there ? LikesCut(int64_t{l.total} + l.hand + l.use + ds2likes::Told(Global(kLikes), nullptr, entry)) : e.number == number ? e.likes : 0;
    if (memcmp(&n, &e, sizeof(n))) e = n;
}
inline void RideLikesOfHis(RideLikes& w, int i, LONG64 now) {
    const RideStand& s = g_his_rides.stand[i];
    RideLike& a = w.mine[kRideRows + i];
    RideLikeCopy& c = w.copy[i];
    if (s.state == kNoRide || !s.number) return void((a = {}, c = {}));
    const uint32_t number = static_cast<uint32_t>(s.number);
    if (a.state != 2 || a.number != number) a = {}, c = {}, a.state = 2, a.number = number, a.run = static_cast<uint32_t>(now / (g_echo.freq / 1000 + 1)) + ++w.runs, a.run += !a.run;
    if (s.state != kRideStands || !RideAlive(s.v, s.weak) || Rd<int>(s.v, 0x498) != kRideKind || !Ours(g_owners, Rd<int>(s.v, kRideOwner))) return;
    int entry = Rd<int>(s.v, kRideLikeEntry);
    if (!entry) {
        if (BrokenOnPurpose(kBreakRideLikes) || !RideWeKnow(Rd<int>(s.v, 0x490))) return;
        entry = Call<int>(kLikeMake, nullptr, static_cast<BYTE*>(s.v + kRideLikeName), static_cast<BYTE*>(s.v + kRideOwner), LikeKind(Rd<int>(s.v, 0x490)), static_cast<BYTE*>(s.v + 0xE8));
        if (!entry) return void(++w.none);
        memcpy(s.v + kRideLikeEntry, &entry, 4), Call<void>(kLikeHold, static_cast<BYTE*>(s.v + kRideLikeHolder), entry), InterlockedIncrement(&w.entries);
    }
    const LikesNow l = ReadLikes(g_owners, entry, &c.place, true);
    c.hand = LikesCut(int64_t{c.hand} + l.hand), c.use = LikesCut(int64_t{c.use} + l.use);
    const RideLike& real = w.his[i];
    if (!l.there || real.state != 2 || real.number != number) return;
    InterlockedExchangeAdd(&w.gave, c.hand - a.hand + c.use - a.use);
    a.hand = c.hand, a.use = c.use;
    const int want = LikesCut(int64_t{real.likes} + c.hand + c.use - (real.run == a.run ? int64_t{real.hand} + real.use : 0));
    if (want != l.total) Call<void>(kLikesTotal, nullptr, entry, want);
}
inline void ShowRideLikes(RideLikes& w, LONG64 now) {
    if (g_names.his[0].state != 2 || now - g_owners.shown_at < g_echo.freq) return;
    for (OwnerWait& e : w.wait) {
        if (!e.hand && !e.use) continue;
        if (Call<bool>(kLikeNotNow)) return;
        const bool use = !e.hand;
        ShowPopup(LineOfLikes(e.type, use), use ? e.use : e.hand);
        ShowLike(g_names.his[0].text, LineOfLikes(e.type, use), use ? e.use : e.hand) ? ++g_owners.shown : ++g_owners.no_line;
        (use ? e.use : e.hand) = 0, g_owners.shown_at = now;
        return;
    }
}
inline void RideLikesStep(LONG64 now) {
    RideLikes& w = g_ride_likes;
    if (!w.on || w.dead || !OwnersReady() || now - w.looked < g_echo.freq / 2) return;
    w.looked = now;
    Guarded(&w.dead, "likes on the other player's vehicles", [&] {
        for (int i = 0; i < kRideRows; ++i) RideLikesOfMine(w, i), RideLikesOfHis(w, i, now);
        ShowRideLikes(w, now);
    });
}

constexpr Field kRideLikeSent[] = {{offsetof(RideLike, number), 20, false}};
inline void SetRideLikeTable(Tables* all, const TableSet& in) {
    RideLike* const rows = in.shells == g_shots.his ? g_ride_likes.his : g_net.mine.shells && in.shells == g_net.mine.shells ? g_ride_likes.mine : nullptr;
    if (!rows || all->tables < 17 || all->tables > kRideLikeTable) return;
    FillTables(all, kRideLikeTable);
    Table& t = all->table[kRideLikeTable];
    all->tables = kRideLikeTable + 1;
    t.first = reinterpret_cast<BYTE*>(rows), t.stride = sizeof(RideLike), t.slots = kRideRows * 2, t.field = kRideLikeSent, t.fields = ARRAYSIZE(kRideLikeSent), t.with = nullptr;
    t.live = [](const Table&, const BYTE* e, int, uint64_t* key) { return *key = As<RideLike>(e).number | 1ull << 63, As<RideLike>(e).state == 2; };
    t.begin = [](const Table&, BYTE* e) { As<RideLike>(e).state = 1; };
    t.good = [](const Table& tb, const BYTE* e) {
        const RideLike& r = As<RideLike>(e);
        const auto much = [](int v) { return v >= 0 && v <= kMostLikes; };
        const bool good = r.number && r.number <= 0x7FFFFFFF && much(r.hand) && much(r.use) && much(r.likes) && ((e - tb.first) / tb.stride < kRideRows || r.run);
        if (!good) InterlockedIncrement(&g_ride_likes.refused);
        return good;
    };
    t.ready = [](const Table&, BYTE* e, uint64_t) { As<RideLike>(e).state = 2; };
    t.end = [](const Table&, BYTE* e) { As<RideLike>(e) = {}; };
}
inline void PrepareRideLikes() {
    static const struct { uint32_t at; BYTE n, bytes[16]; } known[] = {
        {0x1E133E0, 16, {0x48, 0x89, 0x5C, 0x24, 0x08, 0x48, 0x89, 0x6C, 0x24, 0x10, 0x48, 0x89, 0x74, 0x24, 0x18, 0x48}},
        {0x1F3AE60, 9, {0x40, 0x55, 0x57, 0x41, 0x56, 0x48, 0x83, 0xEC, 0x20}},
        {0x1F5BAA4, 3, {0x41, 0xB1, 0x2F}}, {0x1F5BAA9, 3, {0x41, 0xB1, 0x28}}, {0x1F5BAAE, 3, {0x41, 0xB1, 0x29}},
        {0x1F5BAB1, 7, {0x48, 0x8D, 0x93, 0x68, 0x10, 0x00, 0x00}}, {0x1F5BAC2, 6, {0x89, 0x83, 0x74, 0x10, 0x00, 0x00}}, {0x1F5BADC, 7, {0x48, 0x8D, 0x8B, 0x78, 0x10, 0x00, 0x00}},
    };
    g_ride_likes.on = true;
    for (const auto& k : known)
        if (memcmp(g_echo.base + k.at, k.bytes, k.n)) g_ride_likes.on = false;
    if (!g_ride_likes.on) Event("vehicles: the game's code for likes differs: the other player's cannot be liked");
}
inline void LogRideLikes() {
    const RideLikes& w = g_ride_likes;
    if (g_log_now && g_two_pcs) g_log_now("  likes: %s | his vehicles here with a count %ld (not made %d), given to his %ld, got for mine %ld, refused %ld", !w.on ? "OFF (the game's code differs)" : w.dead ? "OFF AFTER A FAULT" : "on", w.entries, w.none, w.gave, w.got, w.refused);
}

}
