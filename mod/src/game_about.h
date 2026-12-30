#pragma once

namespace ds2coop {

constexpr int kPlayersMost = 4;
constexpr int kPlayersEver = 4;
constexpr uint16_t kMexico = 100, kAustralia = 200;
constexpr char kTextHost[] = "Host: %s", kTextPlayers[] = "Players: %d / %d", kTextMexico[] = "Mexico", kTextAustralia[] = "Australia";

struct GameAbout {
    uint16_t region;
    BYTE players, most;
};
static_assert(sizeof(GameAbout) == 4, "it goes over the line as it stands");

inline BYTE PlayersNow(bool other) {
    int n = other ? 2 : 1;
    for (int i = 2; i <= ds2more::kSeats; ++i) n += ds2more::g_table.seat[i].state.open != 0;
    return static_cast<BYTE>(n);
}
inline const char* RegionName(int region) { return region == kMexico ? kTextMexico : region == kAustralia ? kTextAustralia : nullptr; }
inline uint16_t RegionOf(uint32_t word) {
    const uint16_t area = static_cast<uint16_t>(word);
    return (word & kWordHere) && !(word & (kWordMoving | kWordNoSteps)) && RegionName(area) ? area : uint16_t{0};
}
inline bool TakeAbout(const BYTE* from, GameAbout* out) {
    GameAbout a;
    memcpy(&a, from, sizeof(a));
    if ((a.players || a.most) && (!a.players || a.players > a.most || a.most > kPlayersEver)) return false;
    if (!RegionName(a.region)) a.region = 0;
    return *out = a, true;
}
template <size_t N> inline void AboutText(char (&out)[N], const char* host, const GameAbout& a) {
    char line[3][96] = {};
    const char* const region = RegionName(a.region);
    if (host && *host) _snprintf_s(line[0], _TRUNCATE, kTextHost, host);
    if (a.players) _snprintf_s(line[1], _TRUNCATE, kTextPlayers, a.players, a.most);
    if (region) _snprintf_s(line[2], _TRUNCATE, "%s", region);
    out[0] = 0;
    for (const char* l : line)
        if (*l) {
            if (out[0]) strncat_s(out, "\n", _TRUNCATE);
            strncat_s(out, l, _TRUNCATE);
        }
}

}
