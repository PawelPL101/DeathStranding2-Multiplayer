#pragma once

namespace ds2coop {

inline volatile LONG g_guest_elsewhere = 0;
inline bool OwnsPeople() {
    if (g_friend_link) return false;
    return !g_two_pcs || !g_pair.open || g_pair.seen != LineState::Open || g_pair.wire.pair.role != PairRole::Join || g_guest_elsewhere;
}

}
