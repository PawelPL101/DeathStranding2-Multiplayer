#pragma once

namespace ds2coop {

constexpr uint32_t kFastTravel = 0x13AFE10;
constexpr uint32_t kMayTravel = 0x1293920;
constexpr uint32_t kFacilityThing = 0x1269940;
constexpr uint32_t kStates = 0x623EB50;
constexpr uint32_t kTravelTable = 0x32A4E80;
constexpr uint32_t kMenuResource = 0x1466EF0;
constexpr int kTravelState = 9, kLifts = 64, kFacilities = 8192;
constexpr double kLiftNear = 150;
constexpr int kLiftWindow = 120, kLiftCalm = 1, kLiftTaken = 15, kLiftLimit = 120;
constexpr double kLiftBeside = 300;
constexpr double kLiftOwnWay = 60;
constexpr int kLiftNoSpot = 5;
constexpr uint32_t kTravelMove = 0x13C0390;
constexpr int kLiftPatience = 900, kLiftWrong = 5;
constexpr uint32_t kBaggage = 0x623EA48;
constexpr LONG64 kTravels = 1ll << 13;
constexpr LONG64 kLiftFine = 1ll << 60   | 1ll << 33 | 1ll << 35 | 1ll << 43 | 1ll << 44 | 1ll << 46 | 1ll << 47 | 1ll << 48 | 1ll << 52 | 1ll << 53;
constexpr LONG64 kLiftNever2 = 1ll | 1ll << 3 | 1ll << 5 | 1ll << 6 | 1ll << 7 | 1ll << 10 | 1ll << 15 | 1ll << 20;

enum class LiftPhase { Waits, Asked, Travels, Done };
struct LiftPlace { uint64_t name; uint32_t number; double at[3], away; bool room; };
struct Lift {
    LiftPhase phase = LiftPhase::Waits;
    LONG64 first = 0, calm = 0, since = 0;
    const char* why = "";
    LONG64 states = 0, states2 = 0;
    uint64_t reasons = 0;
    LiftPlace list[kLifts] = {};
    int lists = 0, centres = 0, other_region = 0, closed = 0;
    uint32_t number = 0;
    double to[3] = {}, before = 0, host_away = 0;
    int times = 0;
    LONG64 last = 0, free = 0, wrong = 0;
    uint32_t region = 0;
    int found = 0, facts[2] = {-1, -1};
    bool hangs = false;
    bool beside = false, again = false;
    volatile LONG put = 0;
    Beside spot = {};
    double door[3] = {};
    LONG64 spotless = 0;
};
struct LiftHook { Detour move; bool on = false; };
inline LiftHook g_lift_hook;
inline Lift g_lift;
inline volatile LONG g_lift_dead = 0;
inline bool g_lift_on = false;

struct LiftIn {
    bool guest, line, title, leaves;
    const BYTE* sam;
    LONG64 now;
    uint32_t mine, his;
    bool his_known;
    double host[3];
    const Beside* spot;
};

inline double Metres(const double* a, const double* b) { return sqrt((a[0] - b[0]) * (a[0] - b[0]) + (a[1] - b[1]) * (a[1] - b[1]) + (a[2] - b[2]) * (a[2] - b[2])); }
inline bool SanePlace(const double* p) { return fabs(p[0]) < 1e5 && fabs(p[1]) < 1e5 && fabs(p[2]) < 1e5; }
inline LONG64 LiftBits(size_t at = 0) {
    const BYTE* const gs = Global(kGameState);
    return gs ? Rd<LONG64>(gs, 0x160 + at) | Rd<LONG64>(gs, 0x170 + at) : ~0ll;
}
inline uint64_t LiftReasons() {
    BYTE* const m = Global(kSaveManager);
    if (!m || !g_echo.unsave_mask.call_original) return ~0ull;
    alignas(16) uint64_t none[5] = {}, why = 0;
    reinterpret_cast<uint64_t* (*)(void*, uint64_t*, const void*)>(g_echo.unsave_mask.call_original)(m, &why, none);
    return why & Rd<uint64_t>(m, 0x20);
}
inline bool StoryAllows(int* told) {
    BYTE *const holder = Global(kUiHolder), *const facts = Global(kFacts);
    BYTE* const menu = holder && facts ? Call<BYTE*>(kMenuResource, holder) : nullptr;
    BYTE* const saved = menu ? Rd<BYTE*>(menu, 0x58) : nullptr;
    told[0] = told[1] = -1;
    if (!saved) return false;
    for (int i = 0; i < 2; ++i)
        if (BYTE* const fact = Rd<BYTE*>(saved, 0xA0 + static_cast<size_t>(i) * 8)) told[i] = Call<uint8_t>(kGetFact, facts, g_echo.base + kEverybody, fact) != 0;
    return told[0] && told[1];
}
inline bool HasFacilities(uint32_t region) { return region == 100 || region == 200; }
inline bool AreaBusy() {
    const BYTE *const co = Global(kAreaCoordinator);
    BYTE* const gm = Global(kGameModule);
    return !co || !gm || !co[0xA8] || Call<uint8_t>(kIsLoading, gm);
}
inline const BYTE* CargoRule(uint32_t region) {
    const BYTE *const m = Global(kBaggage), *const all = m ? Rd<BYTE*>(m, 0x10) : nullptr, *const list = all ? Rd<BYTE*>(all, 0x378) : nullptr;
    const BYTE* found = nullptr;
    for (int i = 0, n = list ? Rd<int>(all, 0x370) : 0; i < n && i < 1024; ++i)
        if (const BYTE* const r = Rd<BYTE*>(list, static_cast<size_t>(i) * 8); r && r[0x20] == 1 && (Rd<uint16_t>(r, 0x22) == region || Rd<uint16_t>(r, 0x22) == 0xFFFF)) found = r;
    return found;
}
struct LeftLying { BYTE* rule = nullptr; BYTE was[4] = {}; int times = 0; };
inline LeftLying g_left_lying;
inline void CargoStaysBack() {
    LeftLying& l = g_left_lying;
    if (l.rule) memcpy(l.rule + 0x50, l.was, 4), l.rule = nullptr;
}
inline void CargoStays(const BYTE* rule) {
    CargoStaysBack();
    LeftLying& l = g_left_lying;
    BYTE* const r = const_cast<BYTE*>(rule);
    if (!r) return;
    for (int i = 0; i < 4; ++i) if (r[0x50 + i] > 1) return;
    memcpy(l.was, r + 0x50, 4), memset(r + 0x50, 0, 4), l.rule = r, ++l.times;
}
inline bool CarrierHangs(const BYTE* sam, bool before) {
    BYTE* const m = Global(kBaggage);
    if (!m) return false;
    auto* const lock = reinterpret_cast<SRWLOCK*>(m + 0x36758);
    if (!TryAcquireSRWLockShared(lock)) return before;
    bool hangs = false;
    __try {
        const BYTE* const list = Rd<BYTE*>(m, 0x24468);
        for (int i = 0, n = list ? Rd<int>(m, 0x24460) : 0; i < n && i < 4096; ++i) hangs = hangs || Rd<const BYTE*>(list, static_cast<size_t>(i) * 0x68 + 8) == sam;
    } __finally {
        ReleaseSRWLockShared(lock);
    }
    return hangs;
}
inline BYTE* TravelState() {
    BYTE* const m = Global(kStates);
    if (!m || m[0x40] || Rd<int>(m, 0x30) <= kTravelState || !Rd<BYTE*>(m, 0x38)) return nullptr;
    BYTE* const s = Rd<BYTE*>(Rd<BYTE*>(m, 0x38), kTravelState * 8);
    if (!s || Rd<BYTE*>(s, 0) != g_echo.base + kTravelTable || Rd<int>(s, 0x60) != 0xFFFF || Rd<int>(s, 0x68) != 0xFFFF) return nullptr;
    const BYTE* const more = Rd<BYTE*>(s, 0x80);
    return more && !more[0x55] ? s : nullptr;
}
inline bool OffersRoom(const BYTE* info) {
    const BYTE* const r = Rd<BYTE*>(info, 0x210);
    const int n = r ? Rd<int>(r, 0xC0) : 0, level = Rd<int>(info, 0x1E0) - 1;
    const BYTE* const list = n > 0 ? Rd<BYTE*>(r, 0xC8) : nullptr;
    const BYTE* const point = list ? Rd<BYTE*>(list, static_cast<size_t>(level < 0 ? 0 : level < n ? level : n - 1) * 8) : nullptr;
    return point && point[0x47];
}
inline void FindLifts(Lift& f, BYTE* m, uint32_t region, const double* host) {
    f.found = f.lists = f.centres = f.other_region = f.closed = 0;
    auto* const lock = reinterpret_cast<SRWLOCK*>(m + 0x60);
    AcquireSRWLockShared(lock);
    __try {
        const int count = Rd<int>(m, 0x30);
        const BYTE *const names = Rd<BYTE*>(m, 0x38), *const infos = Rd<BYTE*>(m, 0x58), *const ship = Rd<BYTE*>(m, 0x810);
        for (int i = 0; names && infos && i < count && i < kFacilities; ++i) {
            const uint64_t name = Rd<uint64_t>(names, static_cast<size_t>(i) * 8);
            if (name >> 56 != 0x1F) continue;
            const BYTE* const info = Rd<BYTE*>(infos, static_cast<size_t>(name >> 41 & 0x7FFF) * 8);
            if (!info || info == ship || Rd<uint64_t>(info, 8) != name || info[0x164] || Rd<int>(info, 0x160) <= 0) continue;
            ++f.centres;
            if (Rd<uint16_t>(info, 0x80) != region) { ++f.other_region; continue; }
            LiftPlace p = {name, Rd<uint32_t>(info, 0x160)};
            memcpy(p.at, info + 0x10, 24), p.away = Metres(p.at, host), p.room = OffersRoom(info);
            if (!SanePlace(p.at) || f.found == kLifts) continue;
            f.lists += p.room;
            int k = f.found++;
            for (; k > 0 && f.list[k - 1].away > p.away; --k) f.list[k] = f.list[k - 1];
            f.list[k] = p;
        }
    } __finally {
        ReleaseSRWLockShared(lock);
    }
}
inline void LookForRegion200(bool world, uint32_t mine) {
    static LONG64 looked = 0;
    static Lift all;
    if (g_echo.on_title) return void((g_region200 = false, looked = 0));
    if (!world || g_region200 || (looked && Now() - looked < 3 * g_echo.freq)) return;
    looked = Now();
    if (mine == 200) return void(g_region200 = true);
    BYTE* const m = Global(kBuildings);
    const double from[3] = {};
    if (!m || mine != 100) return;
    FindLifts(all, m, 200, from);
    for (int i = 0; i < all.found && !g_region200; ++i) g_region200 = Call<BYTE*>(kFacilityThing, m, &all.list[i].name) && Call<uint8_t>(kMayTravel, &all.list[i].name);
}
inline void LiftEnds(Lift& f, const char* why) {
    f.phase = LiftPhase::Done, f.why = why;
    Event("lift: %s", why);
}
inline void Arrive(Lift& f, const LiftIn& in, const double* me, LONG64 step) {
    const uint32_t from = in.mine & 0xFFFF, region = in.his & 0xFFFF;
    const auto seconds = [](LONG64 t) { return static_cast<double>(t) / static_cast<double>(g_echo.freq); };
    BYTE* const m = Global(kBuildings);
    if (!m) return LiftEnds(f, "not taken anywhere: the game has no list of facilities");
    FindLifts(f, m, region, in.host);
    for (int i = 0; i < f.found; ++i) {
        const LiftPlace& p = f.list[i];
        BYTE* const thing = Call<BYTE*>(kFacilityThing, m, &p.name);
        if (!thing) { ++f.closed; continue; }
        const bool his_own = Call<uint8_t>(kMayTravel, &p.name) != 0;
        alignas(16) BYTE spot[0x40] = {};
        reinterpret_cast<void* (*)(BYTE*, BYTE*)>(Rd<void*>(Rd<BYTE*>(thing, 0), 0x290))(thing, spot);
        memcpy(f.to, spot, 24);
        if (!SanePlace(f.to) || Metres(f.to, p.at) > 500) { ++f.closed; continue; }
        f.number = p.number, f.region = region, f.before = from == region ? Metres(me, f.to) : 0, f.host_away = p.away;
        const bool far_off = p.away > kLiftBeside;
        if (far_off && !in.spot && (f.again || seconds(f.spotless += step) < kLiftNoSpot)) return void(f.why = "the host stands nowhere he could come to (he drives, swims, climbs, fights ...)");
        f.beside = far_off && in.spot;
        if (!f.beside && from == region && f.before < kLiftNear) return LiftEnds(f, "not taken anywhere: he is already at the facility nearest the host");
        char here[64] = "";
        if (from == region) _snprintf_s(here, _TRUNCATE, "%.0f m from here", f.before);
        else _snprintf_s(here, _TRUNCATE, "he is in region %u now", from);
        Event("lift: the guest goes to facility %u in region %u, %.0f m from the host; %s (the game's own fast travel%s; its travel spot %.1f %.1f %.1f)", p.number, region, p.away, here,
              his_own ? "" : "; in his own story he has not reached it yet", f.to[0], f.to[1], f.to[2]);
        memcpy(f.door, f.to, 24), f.put = 0;
        if (f.beside) f.spot = *in.spot, Event("lift: that facility is too far from the host: the guest comes out beside him, %.1f m from where he stands now%s", Metres(f.spot.at, in.host), f.again ? " (second try)" : "");
        else if (far_off) Event("lift: for a while the host stood nowhere the guest could come to: the facility first, and beside him later");
        if (const BYTE* const r = from == region ? nullptr : CargoRule(region))
            Event("lift: the game's rule for his cargo on this way: collected near him %d, carriers %d, vehicles %d, animals %d, bodies %d, only weapons and items %d, to his private box %d | deleted %d, lost if touched %d, lost if not %d, backpack on the ground lost %d",
                  r[0x48], r[0x49], r[0x4A], r[0x4B], r[0x4C], r[0x4D], r[0x4E], r[0x50], r[0x51], r[0x52], r[0x53]);
        f.phase = LiftPhase::Asked, f.since = in.now, f.why = "asked", ++f.times;
        CargoStays(CargoRule(region));
        return Call<void>(kFastTravel, static_cast<int>(p.number), static_cast<int>(p.number), static_cast<uint8_t>(0), static_cast<uint8_t>(0));
    }
    Event("lift: no facility for him: %d big ones, %d of them in region %u (%d with a Private Room), of those closed to him %d, in another region %d", f.centres, f.found, region, f.lists, f.closed, f.other_region);
    LiftEnds(f, "not taken anywhere: no facility is open to him in the host's region");
}
constexpr char kLiftClosed[] = "the host is in a region that this player has not reached yet";
inline bool LiftClosed(uint32_t mine, uint32_t his) { return (his & 0xFFFF) == 200 && (mine & 0xFFFF) != 200 && !g_region200; }
inline const char* LiftWaits(Lift& f, const LiftIn& in) {
    f.reasons = 0, f.states = f.states2 = 0;
    if (in.leaves) return "Disconnect is saving";
    f.states = LiftBits() & ~kLiftFine, f.states2 = LiftBits(8) & kLiftNever2;
    if (f.states || f.states2) return "he is in a menu, a scene, a room, a fight, or loads";
    if (!HasFacilities(in.mine & 0xFFFF)) return "he is in a region without facilities";
    if (!HasFacilities(in.his & 0xFFFF)) return "the host is in a region with no facilities";
    if (LiftClosed(in.mine, in.his)) return kLiftClosed;
    if ((f.reasons = LiftReasons()) != 0) return "not safe now by the game's own rules (vehicle, falling, water, enemies, BTs, cargo on the move ...)";
    StoryAllows(f.facts);
    if (!TravelState()) return "the game takes no travel now";
    if (const BYTE* const ship = Global(0x623E5C0); ship && ((Rd<uint32_t>(ship, 0xC0) & 0xE0E0) || Rd<uint64_t>(ship, 0xC8))) return "the DHV Magellan is on its way";
    const BYTE* rule = nullptr;
    if ((in.mine & 0xFFFF) != (in.his & 0xFFFF)) {
        if (AreaBusy()) return "the game is changing a region already";
        if ((rule = CargoRule(in.his & 0xFFFF)) == nullptr) return "the game has no rule for his cargo on the way to the host's region";
        if (rule[0x50]) return "the game would delete his cargo on the way to the host's region";
    }
    if ((f.hangs = CarrierHangs(in.sam, f.hangs)) && !(rule && rule[0x49])) return "a carrier hangs on him, and it would stay behind";
    return nullptr;
}
inline bool LiftMoves(Lift& f, BYTE* travel) {
    double at[3];
    memcpy(at, travel + 0x58, 24);
    if (!f.beside || (f.phase != LiftPhase::Asked && f.phase != LiftPhase::Travels) || Rd<uint16_t>(travel, 0x98) != f.region || f.spot.region != f.region || !GoodBeside(f.spot) || !(Metres(at, f.door) < 50)) return false;
    memcpy(travel + 0x58, f.spot.at, 24), memcpy(travel + 0x70, f.spot.turn, 36);
    memcpy(f.to, f.spot.at, 24), InterlockedExchange(&f.put, 1);
    return true;
}
inline void LiftMoveHook(BYTE* travel) {
    if (g_lift_on && !g_echo.off) Guarded(&g_lift_dead, "the guest's arrival", [&] { LiftMoves(g_lift, travel); });
    reinterpret_cast<void (*)(BYTE*)>(g_lift_hook.move.call_original)(travel);
}
inline void LiftArrived(Lift& f, const LiftIn& in, const double* me, const char* how) {
    const bool same = (in.mine & 0xFFFF) == (in.his & 0xFFFF);
    const double away = same && in.his_known ? Metres(me, in.host) : -1;
    Event("lift: %.0f m from the host now%s (his place was %s)", away, same ? "" : ", in another region", f.beside ? f.put ? "beside the host" : "beside the host, AND THE TRAVEL WAS NOT GIVEN IT" : "the facility");
    if (f.times >= 2 || (away >= 0 && away <= kLiftBeside)) return LiftEnds(f, how);
    Event("lift: %s, and far from the host: one more try", how);
    f.phase = LiftPhase::Waits, f.again = true, f.why = "", f.first = in.now, f.calm = f.last = f.free = f.wrong = f.spotless = 0;
}
inline void LiftStep(Lift& f, const LiftIn& in) {
    const auto seconds = [&](LONG64 since) { return static_cast<double>(in.now - since) / static_cast<double>(g_echo.freq); };
    if (in.title) return void(f = Lift{});
    if (f.phase == LiftPhase::Done) return;
    if (in.spot && in.spot->region == f.region && !f.put) f.spot = *in.spot;
    if (f.phase == LiftPhase::Asked) {
        if (LiftBits() & kTravels) f.phase = LiftPhase::Travels, f.since = in.now, f.why = "on his way";
        else if (seconds(f.since) > kLiftTaken) LiftEnds(f, "THE GAME DID NOT TAKE THE TRAVEL");
        return;
    }
    if (f.phase == LiftPhase::Travels) {
        if (seconds(f.since) > kLiftLimit) return LiftEnds(f, "THE TRAVEL HAS NOT ENDED after two minutes");
        if (!in.sam || (LiftBits() & (kTravels | 1ll << 24 | 1ll << 31))) return void(f.wrong = 0);
        double me[3];
        if ((in.mine & 0xFFFF) != f.region) {
            if (!f.wrong) f.wrong = in.now;
            if (seconds(f.wrong) < kLiftWrong) return;
            Event("lift: the travel is over after %.1f s, and he is in region %u and not in %u", seconds(f.since), in.mine & 0xFFFF, f.region);
            memcpy(me, in.sam + 0xE8, 24);
            return LiftArrived(f, in, me, "THE GUEST IS NOT WHERE THE GAME SHOULD HAVE PUT HIM");
        }
        memcpy(me, in.sam + 0xE8, 24);
        if (!in.his_known && seconds(f.since) < kLiftLimit - 10) return;
        Event("lift: arrived after %.1f s, %.1f m from the travel spot of facility %u", seconds(f.since), Metres(me, f.to), f.number);
        return LiftArrived(f, in, me, Metres(me, f.to) < 50 ? "the guest has arrived" : "THE GUEST IS NOT WHERE THE GAME SHOULD HAVE PUT HIM");
    }
    if (f.again && in.sam) {
        double now[3];
        memcpy(now, in.sam + 0xE8, 24);
        if (Metres(now, f.to) > kLiftOwnWay && !BrokenOnPurpose(kBreakOwnWay)) return LiftEnds(f, "the second try is off: he has gone his own way");
    }
    const LONG64 step = f.last && in.now - f.last < g_echo.freq ? in.now - f.last : 0;
    f.last = in.now;
    const uint32_t nowhere = kWordScene | kWordMoving | kWordNoSteps;
    const bool both = in.guest && in.line && in.sam && in.his_known && (in.mine & kWordHere) && (in.his & kWordHere) && !((in.mine | in.his) & nowhere) && SanePlace(in.host);
    if (!f.first && !both) return void((f.calm = 0, f.why = "both are not in the world yet"));
    if (!f.first) f.first = in.now;
    double me[3] = {};
    if (in.sam) memcpy(me, in.sam + 0xE8, 24);
    const char* const why = both ? LiftWaits(f, in) : "one of the two is not in the world";
    if (!why && (in.mine & 0xFFFF) == (in.his & 0xFFFF) && Metres(me, in.host) < (f.again ? kLiftBeside : kLiftNear)) return LiftEnds(f, "not needed: he is already near the host");
    if (both && !f.states && !f.states2 && HasFacilities(in.his & 0xFFFF)) f.free += step;
    const bool long_ago = seconds(f.first) > kLiftPatience;
    if (long_ago || static_cast<double>(f.free) > static_cast<double>(kLiftWindow) * static_cast<double>(g_echo.freq)) {
        Event("lift: too late now (last reason: %s; states %llX %llX, the game's rules %llX)", why ? why : "none", f.states, f.states2, f.reasons);
        return LiftEnds(f, long_ago ? "not taken anywhere: he has been here for a quarter of an hour" : "not taken anywhere: there was no good moment in two free minutes");
    }
    if (why) {
        if (f.why != why) Event("lift: waits: %s (states %llX %llX, the game's rules %llX; he in region %u, the host in %u; fast travel unlocked %d, allowed %d)", why, f.states, f.states2, f.reasons, in.mine & 0xFFFF, in.his & 0xFFFF, f.facts[0], f.facts[1]);
        return void((f.why = why, f.calm = 0));
    }
    if (!f.calm) f.calm = in.now;
    f.why = "a good moment, for three seconds";
    if (seconds(f.calm) >= kLiftCalm) Arrive(f, in, me, step);
}
inline LiftIn LiftInNow(bool world) {
    const SkyIn line = SkyInNow(world && g_echo.sam_model);
    LiftIn in = {};
    in.guest = line.guest, in.line = line.open && g_pair.seen == LineState::Open, in.title = g_echo.on_title, in.leaves = g_leave.phase != LeavePhase::Idle;
    in.sam = line.world ? static_cast<const BYTE*>(g_echo.sam_entity) : nullptr, in.now = Now(), in.mine = line.mine, in.his = line.his;
    if (const LONG64 n = g_echo.ring_count) {
        const PoseRecord& r = g_echo.ring[(n - 1) % kRing];
        in.his_known = line.his_at && line.micro - line.his_at < kWordFor && line.micro - ToMicro(r.qpc) < kMomentFor;
        memcpy(in.host, r.transform, 24);
        const Beside& s = g_spots.his[0];
        if (in.his_known && s.state == 2 && s.region == (in.his & 0xFFFF) && Metres(s.at, in.host) < kSpotNear + 20) in.spot = &s;
    }
    return in;
}
inline bool FirmHere(BesidePlaces& s) {
    s.reasons = LiftReasons() & kNotFirm;
    return !s.reasons && !(LiftBits() & ~kLiftFine) && !(LiftBits(8) & kLiftNever2) && !AboardShip();
}
inline void SpotStep(bool world) {
    if (!g_lift_on || !g_two_pcs) return;
    Guarded(&g_spots.dead, "the place beside the host", [&] {
        const SkyIn line = SkyInNow(world && g_echo.sam_model);
        BesideIn in = {};
        in.tells = line.world && g_pair.wire.pair.role == PairRole::Host && HasFacilities(line.mine & 0xFFFF) && !(line.mine & (kWordScene | kWordMoving));
        in.sam = static_cast<const BYTE*>(g_echo.sam_entity), in.region = line.mine & 0xFFFF, in.now = Now();
        in.firm = in.tells && in.sam && (!g_spots.looked || in.now - g_spots.looked >= g_echo.freq / 4) && FirmHere(g_spots);
        in.ship_here = in.tells && ShipMiddle(in.ship, in.region);
        SpotStep(g_spots, in);
    });
    if (g_spots.dead) g_spots.mine[0].state = 0;
}
inline void LiftStep(bool world) {
    if (g_lift_on && g_two_pcs) Guarded(&g_lift_dead, "which regions are open to him", [&] { const SkyIn line = SkyInNow(world && g_echo.sam_model); LookForRegion200(line.world, line.mine & 0xFFFF); });
    if (g_lift_on && g_two_pcs) Guarded(&g_lift_dead, "the guest's arrival", [&] { LiftStep(g_lift, LiftInNow(world)); });
    if (g_left_lying.rule && ((g_lift.phase != LiftPhase::Asked && g_lift.phase != LiftPhase::Travels) || g_lift_dead)) {
        CargoStaysBack();
        Event("lift: his loose cargo stayed where it lay, and the game's own rule for it is back");
    }
}
inline void PrepareLift(NearPage& page) {
    static const struct { uint32_t at; BYTE n, bytes[16]; } known[] = {
        {kFastTravel, 10, {0x4C, 0x8B, 0xDC, 0x48, 0x81, 0xEC, 0x28, 0x01, 0x00, 0x00}},
        {0x13CD530, 16, {0x48, 0x89, 0x5C, 0x24, 0x20, 0x57, 0x48, 0x83, 0xEC, 0x20, 0x0F, 0xB6, 0x42, 0x0A, 0x48, 0x8B}},
        {0x13CD5A2, 4, {0x80, 0x7B, 0x40, 0x00}},
        {0x13CD651, 3, {0x3B, 0x43, 0x30}},
        {0x13CD65C, 4, {0x48, 0x8B, 0x43, 0x38}},
        {0x13C1BA0, 16, {0x81, 0x79, 0x60, 0xFF, 0xFF, 0x00, 0x00, 0x75, 0x0C, 0x81, 0x79, 0x68, 0xFF, 0xFF, 0x00, 0x00}},
        {0x13C1471, 4, {0x40, 0x38, 0x78, 0x55}},
        {0x13C1751, 3, {0x8B, 0x56, 0x0C}},
        {0x13C176C, 7, {0x0F, 0xB7, 0x88, 0x80, 0x00, 0x00, 0x00}},
        {0x13C1787, 7, {0x80, 0xB8, 0x64, 0x01, 0x00, 0x00, 0x1A}},
        {0x13C1803, 7, {0x41, 0xFF, 0x90, 0x90, 0x02, 0x00, 0x00}},
        {0x13C15A4, 7, {0x48, 0x8B, 0x88, 0x10, 0x08, 0x00, 0x00}},
        {0x13C19B8, 5, {0x48, 0x0F, 0xBA, 0xF0, 0x0D}},
        {kMayTravel, 12, {0x40, 0x53, 0x48, 0x83, 0xEC, 0x20, 0x48, 0x8B, 0x01, 0x45, 0x33, 0xC0}},
        {kFacilityThing, 14, {0x48, 0x89, 0x5C, 0x24, 0x10, 0x56, 0x48, 0x83, 0xEC, 0x20, 0x80, 0x7A, 0x07, 0x1F}},
        {0x12695FB, 4, {0x48, 0x8B, 0x47, 0x58}},
        {0xC07773, 7, {0x4C, 0x8B, 0x81, 0x10, 0x02, 0x00, 0x00}},
        {0xC0777F, 7, {0x45, 0x8B, 0x88, 0xC0, 0x00, 0x00, 0x00}},
        {0xC077DB, 7, {0x49, 0x8B, 0x80, 0xC8, 0x00, 0x00, 0x00}},
        {kMenuResource, 14, {0x40, 0x53, 0x48, 0x83, 0xEC, 0x20, 0x48, 0x83, 0xB9, 0xD0, 0x00, 0x00, 0x00, 0x00}},
        {0x11E7941, 8, {0x44, 0x0F, 0xB6, 0x80, 0xA0, 0x00, 0x00, 0x00}},
        {0x11E794D, 5, {0x44, 0x0F, 0xB7, 0x50, 0x54}},
        {0x11E799F, 4, {0x49, 0x8B, 0x46, 0x10}},
        {0x11E79B2, 14, {0x48, 0x8B, 0x88, 0x78, 0x03, 0x00, 0x00, 0x48, 0x63, 0x80, 0x70, 0x03, 0x00, 0x00}},
        {0x11E79D7, 4, {0x44, 0x38, 0x40, 0x20}},
        {0x11E79DD, 4, {0x0F, 0xB7, 0x50, 0x22}},
        {0x11E74A7, 4, {0x80, 0x78, 0x49, 0x00}},
        {0x11E74BE, 14, {0x48, 0x8B, 0x9E, 0x68, 0x44, 0x02, 0x00, 0x48, 0x63, 0x86, 0x60, 0x44, 0x02, 0x00}},
        {0x11E74CC, 4, {0x4C, 0x6B, 0xE0, 0x68}},
        {0x11E74E0, 4, {0x48, 0x8B, 0x43, 0x08}},
        {0x11CFBF0, 7, {0x48, 0x8D, 0x91, 0x58, 0x67, 0x03, 0x00}},
        {kTravelMove, 16, {0x40, 0x57, 0x48, 0x83, 0xEC, 0x50, 0x48, 0x8B, 0x05, 0xCB, 0x65, 0xEA, 0x04, 0x48, 0x8B, 0xF9}},
        {0x13C03DB, 7, {0x0F, 0xB7, 0x97, 0x98, 0x00, 0x00, 0x00}},
        {0x13C0428, 4, {0x48, 0x8D, 0x57, 0x58}},
        {0x13C04F5, 4, {0x4C, 0x8D, 0x4F, 0x58}},
        {0x13C0676, 5, {0xE8, 0x15, 0xFD, 0xFF, 0xFF}},
        {0x13C181B, 5, {0xC5, 0xFC, 0x11, 0x40, 0x58}},
    };
    g_lift_on = false;
    for (const auto& k : known)
        if (memcmp(g_echo.base + k.at, k.bytes, k.n)) return Event("lift: the game's code differs at %X: the guest stays where his save has him", k.at);
    g_lift_on = g_lift_hook.on = g_lift_hook.move.Prepare(page, g_echo.base + kTravelMove, reinterpret_cast<const void*>(&LiftMoveHook), 6);
    if (!g_lift_on) Event("lift: its hook could not be prepared: the guest stays where his save has him");
}
inline void OpenLift() {
    if (g_lift_on && g_lift_hook.on && !g_lift_hook.move.Enable()) g_lift_on = g_lift_hook.on = false;
}
inline void LogLift() {
    const Lift& f = g_lift;
    if (!g_log_now || !g_two_pcs) return;
    if (g_pair.wire.pair.role == PairRole::Host) {
        const BesidePlaces& s = g_spots;
        return g_log_now("beside the host%s: a place for the guest %s, %.1f m from me | places kept %d, told %d, not firm now because %llX", g_spots.dead ? " (OFF AFTER A FAULT)" : "", s.mine[0].state == 2 ? "yes" : "no", s.away, s.kept, s.told, s.reasons);
    }
    if (g_pair.wire.pair.role != PairRole::Join) return;
    g_log_now("lift%s%s: %s | travels %d, facility %u, %.0f m from the host, region %u | big facilities %d, in the host's region %d, with a Private Room there %d, closed to him %d, in another region %d | states %llX %llX, the game's rules %llX | fast travel unlocked %d, allowed %d | free for %.0f s | beside the host %s (given to the travel %ld), a place from him %s, without one %.0f s",
              g_lift_on ? "" : " (OFF: the game's code differs)", g_lift_dead ? " (OFF AFTER A FAULT)" : "", f.why, f.times, f.number, f.host_away, f.region, f.centres, f.found, f.lists, f.closed, f.other_region, f.states, f.states2, f.reasons, f.facts[0], f.facts[1],
              static_cast<double>(f.free) / static_cast<double>(g_echo.freq), f.beside ? "yes" : "no", f.put, g_spots.his[0].state == 2 ? "yes" : "no", static_cast<double>(f.spotless) / static_cast<double>(g_echo.freq));
}

}
