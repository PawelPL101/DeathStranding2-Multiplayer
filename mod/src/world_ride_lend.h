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
            if (h.row[i].number && h.row[i].of == m.row.number && (k < 0 || h.row[i].how == kRideDriven)) k = i;
        const RideRow* const b = k >= 0 ? &h.row[k] : nullptr;
        const bool drives = b && b->how == kRideDriven;
        int copy = -1;
        for (int i = 0; b && i < in.copies; ++i)
            if (in.copy[i] == b->piece) copy = i;
        if (!m.lent) {
            if (!drives || !in.lends || !in.plays) {
                m.wanted = 0, m.kept = false;
                continue;
            }
            if (m.v == in.my_ride || SomebodyRides(m.v) || Rd<BYTE>(m.v, 0x4FC)) {
                a.kept += !m.kept, m.kept = true;
                continue;
            }
            if (!m.wanted) m.wanted = in.now;
            if (copy < 0 && since(m.wanted) < kLendPicture) continue;
            m.lent = b->number, m.gone = 0, ++a.lent;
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
            if (RideGivenBack(a, m, b)) h.out[k] = false;
        } else if (since(m.gone) > kLendGone) RideGivenBack(a, m, nullptr);
    }
}
inline void RidesTakenBack(RidesMine& a, RidesHis& h) {
    memset(h.out, 0, sizeof(h.out));
    for (RideMine& m : a.ride)
        if (m.row.number && m.lent && RideAlive(m.v, m.weak)) RideGivenBack(a, m, nullptr);
}

}
