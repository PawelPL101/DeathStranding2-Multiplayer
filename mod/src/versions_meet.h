#pragma once

namespace ds2coop {

constexpr bool kVersionWordsApproved = true;
constexpr char kOtherModWords[] = "The other player has a different version of the mod. Both of you need the same one.";
constexpr char kOtherGameWords[] = "The other player has a different version of the game. Both of you need the same one.";

struct VersionsMet {
    uint64_t told[kLanGames] = {};
    int tolds = 0, fit = 0;
    int64_t seen = 0;
    bool said = false;
    LONG shown = 0;
    volatile LONG dead = 0;
};
inline VersionsMet g_versions;

inline void SeesOtherVersions(VersionsMet& v, const LanFind& find, int64_t now) {
    for (int i = 0; i < find.count; ++i) {
        const LanGame& g = find.games[i];
        if (g.fit != 2 && g.fit != 3) continue;
        v.fit = g.fit, v.seen = now;
        bool told = v.tolds == kLanGames;
        for (int k = 0; k < v.tolds; ++k) told = told || v.told[k] == g.mark;
        if (told) continue;
        v.told[v.tolds++] = g.mark;
        Event("multiplayer: a game was found at home and is NOT joined: %s. Both PCs need the same game version and the very same file of the mod: this PC has %s, built %s (the first line of each log says it). The search goes on",
              WhyClosed(g.fit == 2 ? LineEnd::OtherGame : LineEnd::OtherMod), kEchoBuild, kBuiltAt);
    }
}
inline int OtherVersionNow(VersionsMet& v, int64_t now) {
    if (!g_two_pcs) return 0;
    if (!g_pair.open) return g_lan.wants == PairRole::Join && v.fit && now - v.seen <= kGameForgot ? v.fit : 0;
    if (!g_pair.version_told) return 0;
    const LineEnd end = g_net.play ? g_net.play->end : LineEnd::None;
    if (end == LineEnd::OtherGame || end == LineEnd::OtherMod) v.fit = end == LineEnd::OtherGame ? 2 : 3;
    else if (g_pair.wire.misfits) v.fit = g_pair.wire.misfit_game ? 2 : 3;
    return v.fit;
}
inline void VersionsStep(VersionsMet& v, bool world, int fit, bool words, bool (*show)(const char*)) {
    if (!fit) return void(v.said = false);
    if (!words || !world || v.said || !show(fit == 2 ? kOtherGameWords : kOtherModWords)) return;
    v.said = true, ++v.shown, Event("multiplayer: the screen says that the other player has another version of the %s", fit == 2 ? "game" : "mod");
}

}
