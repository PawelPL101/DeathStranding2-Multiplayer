#pragma once

namespace ds2coop {

inline const char* MoreHolds() { return g_pair.open || g_gate.shared || SomethingOfHis() ? WhyNotTogether() : nullptr; }
inline const char* MoreClears(bool late) {
    if (!g_more.taken) return nullptr;
    GuardNumbers();
    const int coming = HideHisBuilds(g_builds, true);
    if (SeatHolds()) return "NOT SAVED: my Sam was still in the truck of another player";
    if (RidesStandStill() && (!late || !RidesKeptOut())) return "NOT SAVED: a vehicle of another player was still there";
    if (coming) return "NOT SAVED: a building of another player was still on its way";
    if (!late && (g_body.entity || g_body.leaving)) return "NOT SAVED: another player was still there";
    if (!late && (CargoStandIns() || CargoParked())) return "NOT SAVED: cargo of another player was still there";
    if (!GuardReady() && SideListsNameHim()) return "NOT SAVED: a list of the game still names a building of another player";
    if (!CargoMayBeSaved()) return "NOT SAVED: cargo of another player could not be kept out";
    return g_guard.leaks = 0, nullptr;
}
inline void MoreShows() { HideHisBuilds(g_builds, false); }
inline long MoreLeaks() { return g_guard.leaks + g_materials.leaks + CargoLeaks(); }
inline bool MoreSaving() { return g_guard.leaks = 0, CargoMayBeSaved(); }
inline bool MoreRide(const void* v) { return IsHisRide(static_cast<const BYTE*>(v)); }
inline void MoreOpens() {
    ds2more::Seat& s = ThisSeat();
    s.cargo = &GateHolds, s.ride = &MoreRide;
    s.built = [](int number) { return MadeHere(g_builds, number); };
    s.person = [](uint64_t id) { return OwnedOf(g_puppets, id, true) != nullptr; };
    s.wants = [](uint64_t id, double* far_off, bool* seen) {
        const Owned* const o = OwnedOf(g_puppets, id, false);
        if (!o || !o->asks || Clock() - o->asks > g_echo.freq) return false;
        return *far_off = o->far_off, *seen = o->seen, true;
    };
    s.crater = [](const void* place) { return CraterTold(*static_cast<const Id*>(place)); };
    s.bt = [](const void* name, uint32_t area) { return g_two_pcs && BtCalled(g_bts.his, *static_cast<const Id*>(name), area) != nullptr; };
    ds2more::Rides& r = s.rides;
    r.number = [](const void* v) {
        for (const RideMine& m : g_my_rides.ride)
            if (v && m.v == v && m.row.number && RideAlive(m.v, m.weak)) return m.row.number;
        return 0;
    };
    r.mine = [](int number) -> void* {
        for (const RideMine& m : g_my_rides.ride)
            if (m.row.number == number && !m.row.of && RideAlive(m.v, m.weak)) return m.v;
        return nullptr;
    };
    r.stands = [](const void* v) {
        for (const RideStand& h : g_his_rides.stand)
            if (v && h.v == v && h.state == kRideStands && RideAlive(h.v, h.weak)) return h.number;
        return 0;
    };
    r.stand = [](int number) -> void* {
        for (const RideStand& h : g_his_rides.stand)
            if (h.number == number && h.state == kRideStands && RideAlive(h.v, h.weak)) return h.v;
        return nullptr;
    };
    r.lent = [](const void* v) {
        for (const RideMine& m : g_my_rides.ride)
            if (v && m.v == v && m.row.number && m.lent) return true;
        return false;
    };
    r.led = [](const void* v) { return RideIsLed(static_cast<const BYTE*>(v)); };
    r.free = [](const void* v) { return RideSeatFree(static_cast<const BYTE*>(v)); };
    r.along = [](const void* v) { return v && SeatTruck() == v; };
    r.sits = [](const void* v) { return v && SeatCarrier() == v; };
    if (kSeat > 1) s.holds = &MoreHolds, s.clears = &MoreClears, s.shows = &MoreShows, s.leaks = &MoreLeaks, s.saving = &MoreSaving, s.room = &RoomOfHis;
}

}
