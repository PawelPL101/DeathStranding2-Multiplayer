#pragma once

namespace ds2coop {

constexpr uint32_t kShowInfo = 0x14CB320, kFeedHolder = 0xA1DED00, kFeedQueue = 0x16334D0, kFeedClock = 0x623E338;
struct FeedLook { BYTE colour, sound; };
constexpr FeedLook kFeedWarning = {2, 5};
constexpr FeedLook kFeedCame = {5, 3};
constexpr FeedLook kFeedGone = {2, 6};
constexpr int kNameRoom = 64;
constexpr char kHasConnected[] = "%s has connected";
constexpr char kConnecting[] = "%s is connecting";
constexpr char kSomebody[] = "A player";
constexpr double kNameFor = 3;
constexpr char kHasDisconnected[] = "%s has disconnected";

struct PlayerName {
    uint32_t state, in;
    char text[kNameRoom];
};
struct Names {
    PlayerName mine[1] = {}, his[1] = {};
    volatile LONG refused = 0, dead = 0;
    LONG shown = 0;
    LONG64 asked = 0;
    bool on = false, said = false, coming = false;
    LONG64 opened = 0;
    char who[kNameRoom] = {};
    const char* (*steam)() = nullptr;
};
inline Names g_names;

inline bool CleanName(char* out, const char* in) {
    int n = 0;
    for (int i = 0; in && in[i] && i < 512;) {
        const BYTE c = static_cast<BYTE>(in[i]);
        const int bytes = c < 0x80 ? 1 : (c & 0xE0) == 0xC0 ? 2 : (c & 0xF0) == 0xE0 ? 3 : (c & 0xF8) == 0xF0 ? 4 : 0;
        wchar_t wide[4];
        bool whole = bytes > 0;
        for (int k = 1; whole && k < bytes; ++k) whole = (static_cast<BYTE>(in[i + k]) & 0xC0) == 0x80;
        if (!whole || !MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, in + i, bytes, wide, 4)) { ++i; continue; }
        if (n + bytes >= kNameRoom) break;
        if (c >= 0x20 && c != 0x7F && c != '<' && c != '>') memcpy(out + n, in + i, bytes), n += bytes;
        i += bytes;
    }
    while (n && out[n - 1] == ' ') --n;
    memset(out + n, 0, static_cast<size_t>(kNameRoom - n));
    return n > 0;
}
inline bool GoodName(const char* text) {
    char again[kNameRoom];
    return !text[kNameRoom - 1] && CleanName(again, text) && !memcmp(again, text, kNameRoom);
}
inline const char* SteamName() {
    const HMODULE lib = GetModuleHandleW(L"steam_api64.dll");
    const auto friends = lib ? reinterpret_cast<void* (*)()>(GetProcAddress(lib, "SteamAPI_SteamFriends_v017")) : nullptr;
    const auto name = lib ? reinterpret_cast<const char* (*)(void*)>(GetProcAddress(lib, "SteamAPI_ISteamFriends_GetPersonaName")) : nullptr;
    void* const f = friends && name ? friends() : nullptr;
    return f ? name(f) : nullptr;
}

constexpr Field kNameSent[] = {{offsetof(PlayerName, in), 4, false}, {offsetof(PlayerName, text), kNameRoom, false}};
inline void SetNameTableAt(Tables* all, PlayerName* names, Names* with) {
    if (!names || all->tables != 18) return;
    Table& t = all->table[18];
    all->tables = 19;
    t.first = reinterpret_cast<BYTE*>(names), t.stride = sizeof(PlayerName), t.slots = 1, t.field = kNameSent, t.fields = ARRAYSIZE(kNameSent), t.with = with;
    t.live = [](const Table&, const BYTE* e, int, uint64_t* key) { return *key = 1, As<PlayerName>(e).state == 2; };
    t.begin = [](const Table&, BYTE* e) { As<PlayerName>(e).state = 1; };
    t.good = [](const Table& tb, const BYTE* e) {
        const bool good = GoodName(As<PlayerName>(e).text) && As<PlayerName>(e).in <= 1;
        if (!good && tb.with) InterlockedIncrement(&static_cast<Names*>(tb.with)->refused);
        return good;
    };
    t.ready = [](const Table&, BYTE* e, uint64_t) { As<PlayerName>(e).state = 2; };
    t.end = [](const Table&, BYTE* e) { As<PlayerName>(e) = {}; };
}
inline void SetNameTable(Tables* all, const TableSet& in) {
    SetNameTableAt(all, in.shells == g_shots.his ? g_names.his : g_net.mine.shells && in.shells == g_net.mine.shells ? g_names.mine : nullptr, &g_names);
}

inline bool ShowInFeed(const char* text) {
    BYTE* const holder = Rd<BYTE*>(g_echo.base, kFeedHolder);
    if (!holder || !Rd<BYTE*>(holder, 0x10)) return false;
    BYTE* line = g_echo.base + kNoText;
    Call<void>(kSetText, &line, text, static_cast<int>(strlen(text)));
    Call<void>(kShowInfo, &line);
    Call<void>(kFreeText, &line);
    return true;
}
inline bool KickHolds();
inline bool ShowInFeedAs(const char* text, FeedLook look) {
    BYTE* const holder = Rd<BYTE*>(g_echo.base, kFeedHolder);
    BYTE* const feed = holder ? Rd<BYTE*>(holder, 0x10) : nullptr;
    const BYTE* const clock = Rd<const BYTE*>(g_echo.base, kFeedClock);
    if (!feed || !clock) return false;
    BYTE* line = g_echo.base + kNoText;
    int more = 0;
    Call<void>(kSetText, &line, text, static_cast<int>(strlen(text)));
    SRWLOCK* const lock = reinterpret_cast<SRWLOCK*>(feed + 0xFD8);
    AcquireSRWLockExclusive(lock);
    Call<void>(kFeedQueue, feed + 0x30, &line, 0, look.colour, static_cast<BYTE>(0), look.sound, static_cast<BYTE>(0), static_cast<float>(Rd<double>(clock, 0xD8)), 0, &more);
    ReleaseSRWLockExclusive(lock);
    Call<void>(kFreeText, &line);
    return true;
}
inline bool ShowWarning(const char* text) { return ShowInFeedAs(text, kFeedWarning); }
struct NamesIn {
    bool world, tells, open;
    bool in = true;
    LONG64 now;
};
inline void NamesStep(Names& n, const NamesIn& in) {
    if (in.tells && (in.world || in.open) && n.mine[0].state != 2 && (!n.asked || in.now - n.asked > g_echo.freq)) {
        n.asked = in.now;
        if (CleanName(n.mine[0].text, n.steam ? n.steam() : SteamName())) n.mine[0].state = 2;
    }
    n.mine[0].in = in.in;
    if (!in.open) n.opened = 0;
    else if (!n.opened) n.opened = in.now;
    const auto say = [&](const char* words, const char* who, FeedLook look) {
        char text[kNameRoom + sizeof(kHasDisconnected)];
        _snprintf_s(text, _TRUNCATE, words, who);
        return ShowInFeedAs(text, look) && ++n.shown;
    };
    if (!in.world || !in.in) return;
    const PlayerName& he = n.his[0];
    const bool named = he.state == 2;
    if (!in.open) {
        if ((n.said || n.coming) && say(kHasDisconnected, n.who, kFeedGone)) n.said = n.coming = false, Event("names: said that the other one has disconnected");
    } else if (!n.said && named && he.in) {
        memcpy(n.who, he.text, sizeof(n.who));
        if (say(kHasConnected, n.who, kFeedCame)) n.said = true, n.coming = false, Event("names: said that the other one has connected");
    } else if (!n.said && !n.coming && (named || static_cast<double>(in.now - n.opened) > kNameFor * static_cast<double>(g_echo.freq))) {
        if (named) memcpy(n.who, he.text, sizeof(n.who));
        else strcpy_s(n.who, kSomebody);
        if (say(kConnecting, n.who, kFeedCame)) n.coming = true, Event("names: said that %s is connecting", named ? "the other one" : "somebody (his name is not known yet)");
    }
    if (named && n.coming) memcpy(n.who, he.text, sizeof(n.who));
}
inline bool StillJoining();
inline void NamesStep(bool world) {
    if (!g_names.on) return;
    if (g_two_pcs && g_pair.wire.left) return void(g_names.said = g_names.coming = false);
    if (KickHolds()) return void(g_names.said = g_names.coming = false);
    if (g_echo.on_title) g_names.said = g_names.coming = false;
    const SkyIn line = SkyInNow(world && g_echo.sam_model);
    NamesIn in = {};
    in.world = line.world && g_echo.sam_entity && !(g_echo.s.bits0 & kLeaveBits), in.now = Clock();
    in.tells = g_two_pcs || g_apart, in.open = g_two_pcs ? line.open : g_apart && g_net.play && g_net.play->state == LineState::Open;
    if (g_echo.on_title && !in.open) g_names.mine[0] = {}, g_names.asked = 0;
    in.in = !StillJoining();
    Guarded(&g_names.dead, "the line that says who has connected", [&] { NamesStep(g_names, in); });
}
inline void PrepareNames() {
    static const struct { uint32_t at; BYTE n, bytes[64]; } known[] = {
        {0x14CB32F, 10, {0x48, 0x8B, 0x05, 0xCA, 0x39, 0xD1, 0x08, 0x48, 0x8B, 0xE9}},
        {0x14CB341, 11, {0x48, 0x8B, 0x70, 0x10, 0x48, 0x8D, 0xBE, 0xD8, 0x0F, 0x00, 0x00}},
        {0x14CB3A9, 5, {0xE8, 0x22, 0x81, 0x16, 0x00}},
        {0x1633621, 8, {0x48, 0x8B, 0xCB, 0xE8, 0x17, 0x03, 0xA7, 0xFE}},
        {0x14CB362, 28, {0x48, 0x8B, 0x05, 0xCF, 0x2F, 0xD7, 0x04, 0x48, 0x8D, 0x4E, 0x30, 0x45, 0x33, 0xC9, 0x45, 0x33, 0xC0, 0x48, 0x8B, 0xD5, 0xC5, 0xFB, 0x10, 0x80, 0xD8, 0x00, 0x00, 0x00}},
        {0x14CB394, 21, {0xC5, 0xFA, 0x11, 0x44, 0x24, 0x38, 0xC6, 0x44, 0x24, 0x30, 0x00, 0xC6, 0x44, 0x24, 0x28, 0x0C, 0xC6, 0x44, 0x24, 0x20, 0x00}},
        {0x1633629, 62, {0x8B, 0x84, 0x24, 0x80, 0, 0, 0, 0x48, 0x8B, 0x8C, 0x24, 0xB8, 0, 0, 0, 0x89, 0x43, 0x08, 0x0F, 0xB6, 0x84, 0x24, 0x88, 0, 0, 0, 0x88, 0x43, 0x10, 0x0F, 0xB6, 0x84, 0x24, 0x90, 0, 0, 0, 0x88, 0x43, 0x11,
                         0x0F, 0xB6, 0x84, 0x24, 0x98, 0, 0, 0, 0x88, 0x43, 0x12, 0x0F, 0xB6, 0x84, 0x24, 0xA0, 0, 0, 0, 0x88, 0x43, 0x13}},
        {0x1633667, 10, {0x8B, 0x84, 0x24, 0xB0, 0, 0, 0, 0x89, 0x43, 0x1C}},
        {0x1635383, 8, {0x41, 0x0F, 0xB6, 0x44, 0x24, 0x42, 0x3C, 0x0C}},
        {0x1635389 + 4, 6, {0x48, 0x05, 0xC2, 0x00, 0x00, 0x00}},
    };
    bool same = true;
    for (const auto& k : known) same = same && !memcmp(g_echo.base + k.at, k.bytes, k.n);
    g_names.on = same;
}
inline void LogNames() {
    const Names& n = g_names;
    if (g_log_now && (g_two_pcs || g_apart)) g_log_now("names: %s; mine %s, the other one's %s, shown in the feed %d times, refused %d", !n.on ? "OFF (the game's code differs)" : n.dead ? "OFF AFTER A FAULT" : "on",
                                  n.mine[0].state == 2 ? "known" : "not known", n.his[0].state == 2 ? "known" : "not known", n.shown, n.refused);
}

}
