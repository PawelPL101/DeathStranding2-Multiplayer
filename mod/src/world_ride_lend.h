#pragma once

namespace ds2coop {

constexpr double kLendPicture = 2, kLendGone = 1.5, kLendAnswer = 6, kLendSame = 1;

inline void ForgetBorrowed(const RidesIn& in, RideStand& s) {
    s.borrowed = false, s.off = 0;
    for (int i = 0; in.mine && i < kRideRows; ++i)
        if (RideMine& m = in.mine->ride[i]; m.row.number && m.row.of && m.v == s.v) ForgetMine(m);
}
inline bool RideIsBorrowed(RidesHis& h, RideStand& s, const RideRow& r, const RidesIn& in) {
    if (!RideAlive(s.v, s.weak) || RidesAlong(s.v)) return false;
    if (SomebodyRides(s.v) || s.v == in.my_ride) {
        h.borrowed += !s.borrowed;
        s.borrowed = s.open = true, s.off = s.astray = 0, s.driven = 0;
        KeepRideShut(s.v, true);
        return true;
    }
    if (!s.borrowed) return false;
    const bool his = r.number && r.number == s.number;
    if (his && r.how == kRideParked && r.serial != s.serial) {
        double at[3];
        memcpy(at, s.v + 0xE8, 24);
        ++h.handed, ForgetBorrowed(in, s);
        if (Metres(at, r.place) < kLendSame) s.serial = r.serial, s.tries = s.put_back = 0, s.right = in.now, memcpy(s.wear.to, r.wear, sizeof(r.wear)), s.wear.wreck = r.wreck;
        return false;
    }
    if (!his || r.how != kRideParked || (!in.plays && !in.rests)) return ForgetBorrowed(in, s), false;
    if (!s.off || !in.plays) s.off = in.now;
    if (static_cast<double>(in.now - s.off) > kLendAnswer * static_cast<double>(g_echo.freq)) return ++h.not_taken, ForgetBorrowed(in, s), false;
    s.open = true, KeepRideShut(s.v, true);
    return true;
}

constexpr double kBothDrive = 3, kBothApart = 10, kBothLate = 30, kBothGone = 35, kBothFar = 5;
constexpr double kHomeLimit = 2.5, kHomeAgain = 0.3;
inline bool RideLinked(const RidesHis& h, int i) { return !BrokenOnPurpose(kBreakRideTwin) && h.both[i].v && h.row[i].number && h.both[i].number == h.row[i].number; }
inline bool RideIsMine(const RidesHis& h, int i) { return h.row[i].of || RideLinked(h, i); }
inline bool RideIsThis(const RidesHis& h, int i, const RideMine& m) {
    const RideRow& r = h.row[i];
    return r.number && m.row.number && (r.of ? r.of == m.row.number : RideLinked(h, i) && h.both[i].v == m.v);
}
inline double RideOff(const BYTE* v, const double* place) {
    double at[3];
    memcpy(at, v + 0xE8, 24);
    return Metres(at, place);
}
inline uint32_t RideMark(const BYTE* v) {
    uint32_t h = 2166136261u;
    for (int i = 0; i < 8; ++i) h = (h ^ v[0x320 + i]) * 16777619u;
    return h;
}
inline bool RideBehind(const RideBoth& b, const RideRow& r) { return b.v && b.drove && r.how == kRideParked && RideOff(b.v, r.place) > kLendSame; }
inline void RideParts(RidesHis& h, int i, const char* why) {
    RideBoth& b = h.both[i];
    Event("vehicles: his number %d and mine (%08X) are two from now on: %s", b.number, RideAlive(b.v, b.weak) ? RideMark(b.v) : 0u, why);
    const int number = b.number, serial = h.row[i].number == number ? h.row[i].serial : 0;
    SetWeak(&b.weak, nullptr), b = {}, b.not_number = number, b.not_serial = serial, ++h.both_parted;
}
inline BYTE* RideLikeHis(const RidesMine& a, const RidesHis& h, const RideRow& r, const RidesIn& in) {
    const BYTE* const m = Global(kRideManager);
    BYTE* found = nullptr;
    double best = SameSpot(r.type);
    for (int i = 0, count = m ? Rd<int>(m, 0x7950) : 0; i < count && i < 114; ++i) {
        BYTE* const v = Rd<BYTE*>(m, 0x30 + static_cast<size_t>(i) * 0x110 + 0xA0);
        if (!v || Rd<int>(v, 0x498) != 2 || Rd<int>(v, 0x490) != r.type || Rd<uint16_t>(v, 0x510) != r.area || Rd<uint64_t>(v, 0x98) >> 29 & 1) continue;
        if ((Rd<uint32_t>(v, 0x4F4) & 0x400) || ((Rd<uint32_t>(v, 0x4E8) & 0x20) && !RideIsPutAside(v))) continue;
        double off = RideOff(v, r.place);
        for (const RideMine& o : a.ride)
            if (v == in.my_ride && r.how == kRideParked && o.v == v && o.row.number && o.row.how == kRideDriven && Metres(o.row.place, r.place) < off) off = Metres(o.row.place, r.place);
        if (!(off < best)) continue;
        bool used = false;
        for (int k = 0; k < kRideRows; ++k) used = used || (h.both[k].v == v && RideLinked(h, k));
        char whose[kNameRoom] = {};
        if (used || !Rd<int>(v, kRideOwner) || !NameOfOwner(Rd<int>(v, kRideOwner), whose) || strncmp(whose, r.whose, kNameRoom)) continue;
        best = off, found = v;
    }
    return found;
}
inline void RideBothStep(RidesMine& a, RidesHis& h, const RidesIn& in) {
    const auto over = [&](LONG64& from, bool is, double limit) {
        if (!is) return from = 0, false;
        if (!from) from = in.now;
        return static_cast<double>(in.now - from) > limit * static_cast<double>(g_echo.freq);
    };
    const bool off = BrokenOnPurpose(kBreakRideTwin);
    for (int i = 0; i < kRideRows; ++i) {
        const RideRow& r = h.row[i];
        RideBoth& b = h.both[i];
        if (!b.v) {
            if (off || !in.plays || !in.lends || !r.number || r.of || r.how == kRideAway || !r.whose[0] || r.whose[kNameRoom - 1]) continue;
            if ((r.number == b.not_number && r.serial == b.not_serial) || h.stand[i].state == kRideComes || h.stand[i].state == kRideStands) continue;
            BYTE* const v = RideLikeHis(a, h, r, in);
            if (!v) continue;
            for (int k = 0; k < kRideRows; ++k)
                if (h.both[k].v == v) RideParts(h, k, "he tells it under a new number");
            b = {}, b.number = r.number, b.v = v, SetWeak(&b.weak, v), memcpy(b.whose, r.whose, sizeof(b.whose)), b.serial = r.serial, ++h.both_made;
            Event("vehicles: his number %d and mine (%08X) are the same one (type %d)", b.number, RideMark(v), r.type);
        }
        if (off) {
            RideParts(h, i, "switched off");
            continue;
        }
        if (!RideAlive(b.v, b.weak)) {
            RideParts(h, i, "mine is not there any more");
            continue;
        }
        const bool known = r.number == b.number;
        if (r.number && (!known || r.of || r.type != Rd<int>(b.v, 0x490) || (r.whose[0] && strncmp(r.whose, b.whose, kNameRoom)))) {
            RideParts(h, i, "his number names another one");
            continue;
        }
        if (over(b.gone, !known || !in.lends, kBothGone)) {
            RideParts(h, i, "he does not tell of it any more");
            continue;
        }
        if (!known || !in.plays) {
            b.drives = b.two = b.apart = 0;
            continue;
        }
        const RideMine* row = nullptr;
        for (const RideMine& o : a.ride)
            if (o.v == b.v && o.row.number) row = &o;
        const bool lent = row && row->lent, mine = b.v == in.my_ride, other = ds2more::RideAsk(&ds2more::Rides::lent, kSeat, b.v), drives = r.how == kRideDriven;
        if (!lent && !other && ((Rd<uint32_t>(b.v, 0x4F4) & 0x400) || ((Rd<uint32_t>(b.v, 0x4E8) & 0x20) && !RideIsPutAside(b.v)))) {
            RideParts(h, i, "mine is in a garage");
            continue;
        }
        if (mine && !b.mine) b.serial = r.serial;
        b.mine = mine;
        if (over(b.drives, drives, kBothDrive)) b.drove = true;
        const bool his_own = mine && r.how == kRideParked && r.serial != b.serial && row && row->row.how == kRideDriven && Metres(r.place, row->row.place) > kLendSame;
        if (over(b.two, (drives && (mine || other)) || his_own, kBothDrive)) {
            RideParts(h, i, mine ? "each drives his own one" : "another player has mine along");
            continue;
        }
        if (mine || (!drives && RideOff(b.v, r.place) <= kLendSame)) b.drove = false;
        const bool apart = !drives && r.how == kRideParked && !mine && !other && !lent && !SomebodyRides(b.v) && RideOff(b.v, r.place) > kBothFar;
        if (over(b.apart, apart, b.drove ? kBothLate : kBothApart)) {
            RideParts(h, i, "they stand apart");
            continue;
        }
        if ((drives || b.drove) && !mine && !other && !lent)
            if (RideMine* const m = RowOfRide(a, b.v, r.type, Rd<uint16_t>(b.v, 0x510)); m->row.how == kRideAway && !m->row.whole) ReadRide(b.v, &m->row);
    }
    for (RideMine& m : a.ride) {
        bool linked = false;
        for (int i = 0; i < kRideRows; ++i) linked = linked || (RideLinked(h, i) && h.both[i].v == m.v);
        if (!linked || m.row.of || m.row.how != kRideDriven || m.v == in.my_ride || !RideAlive(m.v, m.weak) || !ds2more::RideAsk(&ds2more::Rides::lent, 0, m.v)) continue;
        ReadRide(m.v, &m.row), ++m.row.serial, m.row.how = kRideParked, m.left = 0, m.looked = in.now;
    }
}
inline WeakPtr& HomeWeak(ds2more::RideHome& e) {
    static_assert(sizeof(e.weak) == sizeof(WeakPtr), "the same for every link");
    return *reinterpret_cast<WeakPtr*>(e.weak);
}
inline BYTE* HomeRide(ds2more::RideHome& e) { return RideAlive(static_cast<BYTE*>(e.v), HomeWeak(e)) ? static_cast<BYTE*>(e.v) : nullptr; }
inline void HomeForgets(ds2more::RideHome& e) {
    SetWeak(&HomeWeak(e), nullptr);
    e.v = nullptr, e.seats = e.area = 0, e.gone = e.asked = e.tried = 0;
}
inline bool RideHomeKept(BYTE* v) {
    ds2more::RideHome* room = nullptr;
    for (ds2more::RideHome& e : ds2more::g_ride_home) {
        if (e.v && !HomeRide(e)) HomeForgets(e);
        if (e.v == v) return e.seats |= 1u << kSeat, true;
        if (!e.v && !room) room = &e;
    }
    if (!room || ds2more::g_ride_homes_dead) return ++ds2more::g_homes_full, false;
    memset(room->place, 0, sizeof(room->place)), memcpy(room->place, v + 0xE8, 0x3C);
    room->life[0] = Rd<float>(v, 0x910), room->life[1] = Rd<float>(v, 0x91C), room->life[2] = Rd<float>(v, 0x968);
    room->area = Rd<uint16_t>(v, 0x510), room->seats = 1u << kSeat, room->gone = room->asked = room->tried = 0;
    return SetWeak(&HomeWeak(*room), v), room->v = v, true;
}
inline int RideHomeTaken(const BYTE* v, const BYTE* place) {
    const BYTE* const m = Global(kRideManager);
    const auto ground = [](const BYTE* o, const BYTE* at, RideGround* g) {
        const float size[4] = {Rd<float>(o, 0x170), Rd<float>(o, 0x174), Rd<float>(o, 0x180), Rd<float>(o, 0x184)};
        return GroundOf(at, size, g);
    };
    RideGround home, there;
    int by = 0;
    if (!ground(v, place, &home)) return 1;
    for (int i = 0, count = m ? Rd<int>(m, 0x7950) : 0; i < count && i < 114; ++i) {
        const BYTE* const o = Rd<const BYTE*>(m, 0x30 + static_cast<size_t>(i) * 0x110 + 0xA0);
        if (!o || o == v || Rd<uint64_t>(o, 0x98) >> 29 & 1 || RideIsPutAside(o)) continue;
        alignas(32) BYTE at[0x40] = {};
        memcpy(at, o + 0xE8, 0x3C);
        if (ground(o, at, &there) && GroundsMeet(home, there)) by = Rd<int>(o, 0x498) != kRideKind ? 1 : by ? by : 2;
    }
    return by;
}
inline bool SamAtHome(const BYTE* sam, const BYTE* v, const BYTE* place) {
    RidesIn in = {};
    RideRow r = {};
    memcpy(in.sam, sam + 0xE8, 24), memcpy(r.place, place, 24), memcpy(r.turn, place + 24, 36);
    for (int i = 0; i < 4; ++i) r.size[i] = Rd<float>(v, static_cast<size_t>((i < 2 ? 0x170 : 0x180) + i % 2 * 4));
    return RideNearestSam(in, r) < 0.1;
}
inline void HomeLife(BYTE* v, const ds2more::RideHome& e) {
    RideRow r = {};
    r.life = e.life[0], r.whole = e.life[1], r.battery = e.life[2], RideTakesLife(v, r);
}
inline void RideGoesHome(BYTE* v, const ds2more::RideHome& e) {
    alignas(32) BYTE at[0x40] = {};
    memcpy(at, e.place, 0x3C);
    HomeLife(v, e);
    Call<void>(kRideMove, v, static_cast<BYTE*>(at), 0, static_cast<uint16_t>(e.area));
}
inline void HomeEnds(ds2more::RideHome& e, const char* left) {
    Event("vehicles: mine (%08X) %s%s", RideMark(static_cast<BYTE*>(e.v)), left ? "stays where it was left: " : "stands at its own place again", left ? left : "");
    ++(left ? ds2more::g_homes_left : ds2more::g_homes_back), HomeForgets(e);
}
inline void RideHomesStep(bool world) {
    const BYTE* const sam = world && g_echo.sam_model ? static_cast<const BYTE*>(g_echo.sam_entity) : nullptr;
    const bool leaves = g_leave.phase == LeavePhase::Clear;
    const LONG64 now = Now();
    const auto since = [&](LONG64 t) { return static_cast<double>(now - t) / static_cast<double>(g_echo.freq); };
    for (ds2more::RideHome& e : ds2more::g_ride_home) {
        if (!e.v) continue;
        BYTE* const v = HomeRide(e);
        if (!v) {
            HomeForgets(e);
            continue;
        }
        if (!sam || (g_leave.phase != LeavePhase::Idle && !leaves)) continue;
        const bool along = ds2more::RideAsk(&ds2more::Rides::along, 0, v);
        if ((Rd<const BYTE*>(sam, 0x80) == v && !along) || BoardPulled(v)) {
            HomeEnds(e, "my Sam has it himself");
            continue;
        }
        if (ds2more::RideAsk(&ds2more::Rides::lent, 0, v)) {
            e.gone = e.asked = 0;
            continue;
        }
        bool there = false;
        for (int i = 1; i <= ds2more::kSeats; ++i) there = there || ((e.seats >> i & 1) && ds2more::g_table.seat[i].state.open);
        if (!leaves) {
            if (there) e.gone = e.asked = 0;
            else if (!e.gone) e.gone = now;
            if (there || since(e.gone) < kBothGone) continue;
        }
        double place[3];
        memcpy(place, e.place, 24);
        if (RideOff(v, place) < (e.tried ? kLendSame : kRideSameSpot)) {
            HomeLife(v, e), HomeEnds(e, nullptr);
            continue;
        }
        const int by = RideHomeTaken(v, e.place);
        const bool sits = SomebodyRides(v) && !along, waits = along || by == 2 || SamAtHome(sam, v, e.place);
        if (by == 1 || sits) {
            HomeEnds(e, sits ? "somebody sits in it" : "another vehicle of mine stands at its place");
            continue;
        }
        if (!e.asked || (waits && !leaves)) e.asked = now;
        if (since(e.asked) > kHomeLimit) {
            HomeEnds(e, along ? "my Sam sits in it" : waits ? "somebody is at its place" : "the game did not move it");
            continue;
        }
        if (waits || (e.tried && since(e.tried) < kHomeAgain)) continue;
        e.tried = now, RideGoesHome(v, e);
    }
}
inline void RideHomesAtOnce() {
    const BYTE* const sam = static_cast<const BYTE*>(g_echo.sam_entity);
    if (!g_echo.off || !sam) return;
    for (ds2more::RideHome& e : ds2more::g_ride_home) {
        BYTE* const v = HomeRide(e);
        if (!v || ds2more::RideAsk(&ds2more::Rides::lent, 0, v)) continue;
        if (SomebodyRides(v) || BoardPulled(v) || Rd<const BYTE*>(sam, 0x80) == v || RideHomeTaken(v, e.place) || SamAtHome(sam, v, e.place)) HomeEnds(e, "it cannot go back now");
        else RideGoesHome(v, e), HomeEnds(e, nullptr);
    }
}
inline bool RideHomesWait() {
    if (g_leave.phase != LeavePhase::Clear || ds2more::g_ride_homes_dead) return false;
    for (const ds2more::RideHome& e : ds2more::g_ride_home)
        if (e.v) return true;
    return false;
}

inline void RidePutAside(BYTE* v) {
    SetBits(v, 0x4E8, 0x20), v[0x512] |= 4;
}
inline bool RideGivenBack(RidesMine& a, RideMine& m, const RideRow* b) {
    alignas(32) BYTE at[0x40] = {};
    BYTE* const v = m.v;
    if (b && !RideTakesLife(v, *b)) return false;
    if (b) memcpy(at, b->place, 24), memcpy(at + 24, b->turn, 36);
    else memcpy(at, m.seen, 0x3C);
    double here[3], there[3];
    memcpy(here, v + 0xE8, 24), memcpy(there, at, 24);
    if (!m.led || Metres(here, there) > 0.3) Call<void>(kRideMove, v, static_cast<BYTE*>(at), 0, static_cast<uint16_t>(b ? b->area : 0xFFFF));
    m.led = false, v[0x512] &= ~4, SetBits(v, 0x4E8, 0, 0x20);
    Call<void>(kShowEntity, v, static_cast<uint8_t>(1));
    if (b) {
        m.row.area = b->area, m.row.life = b->life, m.row.whole = b->whole, m.row.battery = b->battery;
        memcpy(m.wear.to, m.row.wear, sizeof(m.wear.to)), m.wear.wreck = m.row.wreck, m.wear.stage = 0;
        RideWearsAs(m.wear, *b);
    }
    memcpy(m.row.place, at, 24), memcpy(m.row.turn, at + 24, 36);
    ++m.row.serial, m.row.how = kRideParked, m.left = 0, m.lent = 0, m.gone = m.wanted = 0;
    m.looked = m.used = Clock();
    return b ? ++a.back : ++a.back_seen, true;
}
inline void RidesLend(RidesMine& a, RidesHis& h, const RidesIn& in) {
    const auto since = [&](LONG64 t) { return static_cast<double>(in.now - t) / static_cast<double>(g_echo.freq); };
    memset(h.out, 0, sizeof(h.out));
    for (RideMine& m : a.ride) {
        if (!m.row.number || m.row.of || !RideAlive(m.v, m.weak)) continue;
        int k = -1;
        for (int i = 0; i < kRideRows; ++i)
            if (RideIsThis(h, i, m) && (k < 0 || h.row[i].how == kRideDriven)) k = i;
        const RideRow* const b = k >= 0 ? &h.row[k] : nullptr;
        const bool drives = b && b->how == kRideDriven;
        int copy = -1;
        for (int i = 0; b && i < in.copies; ++i)
            if (in.copy[i] == b->piece) copy = i;
        const bool twin = b && !b->of, late = twin && RideBehind(h.both[k], *b);
        if (m.lent && m.both && (m.v == in.my_ride || (SomebodyRides(m.v) && !RidesAlong(m.v)))) m.lent = 0, m.led = m.both = false, m.gone = m.wanted = 0;
        if (!m.lent) {
            if ((!drives && !late) || !in.lends || !in.plays) {
                m.wanted = 0, m.kept = false;
                continue;
            }
            if (m.v == in.my_ride || SomebodyRides(m.v) || Rd<BYTE>(m.v, 0x4FC)) {
                a.kept += !m.kept, m.kept = true;
                continue;
            }
            if (twin && ds2more::RideAsk(&ds2more::Rides::lent, kSeat, m.v)) {
                m.wanted = 0;
                continue;
            }
            if (!m.wanted) m.wanted = in.now;
            if (drives && copy < 0 && since(m.wanted) < kLendPicture) continue;
            if (twin && !RideHomeKept(m.v)) continue;
            m.lent = b->number, m.both = twin, m.gone = 0, h.both[k].drove = false, ++a.lent;
            memset(m.seen, 0, sizeof(m.seen)), memcpy(m.seen, m.v + 0xE8, 0x3C);
            m.led = RideCanLead(*b);
            if (!m.led) RidePutAside(m.v), Call<void>(kShowEntity, m.v, static_cast<uint8_t>(0));
        }
        if (m.led && !RideLeadOn()) m.led = false, Call<void>(kShowEntity, m.v, static_cast<uint8_t>(0));
        if (!m.led) RidePutAside(m.v);
        if (copy >= 0) {
            alignas(16) BYTE at[0x40] = {};
            memcpy(at, in.copy_at[copy], 24), memcpy(at + 24, in.copy_turn[copy], 36);
            if (SanePlace(in.copy_at[copy])) memcpy(m.seen, at, 0x40);
        }
        if (!in.lends) {
            RideGivenBack(a, m, nullptr);
            continue;
        }
        if (k >= 0) h.out[k] = true;
        if (drives || !(in.plays || in.rests)) {
            m.gone = 0;
            continue;
        }
        if (!m.gone) m.gone = in.now;
        if (b && b->how == kRideParked) {
            if (RideNearestSam(in, *b) < 0.1 && since(m.gone) < kLendAnswer - 2) continue;
            if (RideGivenBack(a, m, b)) h.out[k] = h.both[k].drove = false;
        } else if (since(m.gone) > kLendGone) RideGivenBack(a, m, nullptr);
    }
}
inline void RidesTakenBack(RidesMine& a, RidesHis& h) {
    memset(h.out, 0, sizeof(h.out));
    for (RideMine& m : a.ride)
        if (m.row.number && m.lent && RideAlive(m.v, m.weak)) RideGivenBack(a, m, nullptr);
}

}
