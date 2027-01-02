#pragma once

namespace ds2coop {

constexpr int kRideHoldLimit = 4;
constexpr int kRideLeaveLimit = 2;

inline bool RidesHold(RidesHis& h, int piece, LONG64 now) {
    if (!h.plays) return false;
    for (int i = 0; i < kRideRows; ++i) {
        const RideRow& r = h.row[i];
        RideStand& s = h.stand[i];
        if (!r.number || r.piece != piece || r.how == kRideAway) continue;
        if (RideIsMine(h, i) && !h.out[i]) return false;
        if (r.how == kRideParked && s.state == kRideStands && s.number == r.number && s.serial == r.serial) return false;
        s.asked = true;
        if (!s.hold) s.hold = now, ++h.held;
        if (now - s.hold <= kRideHoldLimit * g_echo.freq) return true;
        return ++h.held_long, false;
    }
    return false;
}
inline bool RideHeld(const Piece& q) {
    return g_two_pcs && g_rides.on && !g_rides.dead && q.ride && q.shown && RidesHold(g_his_rides, q.id, Clock());
}
inline bool RideCopyShown(const RideRow& r, const RidesIn& in) {
    for (int i = 0; i < in.copies; ++i)
        if (in.copy[i] == r.piece || Metres(in.copy_at[i], r.place) < 1) return true;
    return false;
}
inline bool RideLeavesNow(RidesHis& h, const RideRow& r, const RideStand& s, const RidesIn& in) {
    if (RideCopyShown(r, in)) return true;
    if (in.now - s.driven <= kRideLeaveLimit * g_echo.freq) return false;
    return ++h.no_copy, true;
}

}
