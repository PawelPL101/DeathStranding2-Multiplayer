#pragma once

namespace ds2coop {

constexpr char kWordPickSave[] = "Pick a save to join this game", kWordHostSave[] = "Pick a save to host";
constexpr uint32_t kSaveList = 0xA1DE5F0;
constexpr uint32_t kLoadOne = 0x149FBB0;
constexpr uint32_t kGameUi = 0x623EBF8;
constexpr uint32_t kLoadPicture = 0x6F366C0;
constexpr uint32_t kLoadBusy = 0x709C60;
constexpr BYTE kLoadAsPicked = 1;
constexpr int kPicksMost = 12;

struct SavePick {
    BYTE sort, number;
    uint64_t when;
    char about[160];
    int episode = 0;
};
struct SavePicks {
    volatile LONG dead = 0;
    LONG64 began = 0;
    LONG64 quiet = 0;
    bool busy = false;
    int loads = 0, refused = 0, let_go = 0;
};
inline SavePicks g_save_picks;

inline bool SaveOfName(const char* name, SavePick* s) {
    static const struct { const char* begins; BYTE sort; } sorts[] = {{"manualsave", 1}, {"quicksave", 2}, {"autosave", 4}, {"checkpointsave", 8}};
    for (const auto& k : sorts) {
        const size_t n = strlen(k.begins);
        if (strncmp(name, k.begins, n)) continue;
        const char *const digits = name + n, *d = digits;
        int number = 0;
        for (; *d >= '0' && *d <= '9' && d - digits < 2; ++d) number = number * 10 + *d - '0';
        if (d == digits || (*d && *d != '.')) return false;
        s->sort = k.sort, s->number = static_cast<BYTE>(number);
        return true;
    }
    return false;
}
inline void SaveAbout(SavePick* s, const char* last, const char* episode) {
    char ep[56] = {}, what[160] = {};
    if (episode) _snprintf_s(ep, _TRUNCATE, "%.*s", static_cast<int>(strcspn(episode, "\r\n")), episode);
    if (last) _snprintf_s(what, _TRUNCATE, "%s", last);
    const char* played = "";
    for (char* p = what; (p = strstr(p, " - ")) != nullptr; ++p)
        if (p[3] >= '0' && p[3] <= '9' && !strstr(p + 3, " - ") && strchr(p + 3, ':')) { *p = 0, played = p + 3; break; }
    _snprintf_s(s->about, _TRUNCATE, "%s%s%s%s%s%s", ep, ep[0] && played[0] ? "\n" : "", played[0] ? "Play time " : "", played, (ep[0] || played[0]) && what[0] ? "\n\n" : "", what);
    size_t n = strlen(s->about);
    if (n + 1 < sizeof(s->about)) return;
    n -= 3;
    while (n && (s->about[n] & 0xC0) == 0x80) --n;
    memcpy(s->about + n, "...", 4);
}
inline int EpisodeOfSave(const char* text) {
    const char* const at = text ? strstr(text, "Ep ID.") : nullptr;
    int n = 0;
    for (int i = 6; at && i < 9; ++i) {
        if (at[i] < '0' || at[i] > '9') return 0;
        n = n * 10 + at[i] - '0';
    }
    return n < 100 ? n : 0;
}
inline int LookAtSaves(SavePick* out, int most) {
    const BYTE* const list = g_echo.base + kSaveList;
    const BYTE* const entries = Rd<const BYTE*>(list, 8);
    const int count = Rd<int>(list, 0);
    int n = 0;
    for (int i = 0; entries && i < count && i < 400; ++i) {
        const BYTE* const e = entries + static_cast<size_t>(i) * 0x40;
        const char* const name = Rd<const char*>(e, 0);
        SavePick s = {0, 0, Rd<uint64_t>(e, 8), {}};
        if (!name || !SaveOfName(name, &s)) continue;
        int at = n;
        while (at > 0 && out[at - 1].when < s.when) --at;
        if (at >= most) continue;
        SaveAbout(&s, Rd<const char*>(e, 0x10), Rd<const char*>(e, 0x20)), s.episode = EpisodeOfSave(Rd<const char*>(e, 0x20));
        for (int k = (n < most ? n : most - 1); k > at; --k) out[k] = out[k - 1];
        out[at] = s, n += n < most;
    }
    return n;
}
inline void SaveWords(const SavePick& s, char* title, size_t title_size, char* when, size_t when_size) {
    static const char* const months[] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};
    const char* const sort = s.sort == 1 ? "Manual Save" : s.sort == 2 ? "Quick Save" : s.sort == 4 ? "Autosave" : "Checkpoint";
    _snprintf_s(title, title_size, _TRUNCATE, "%s %d", sort, s.number + 1);
    FILETIME utc = {static_cast<DWORD>(s.when), static_cast<DWORD>(s.when >> 32)}, here;
    SYSTEMTIME t;
    if (s.when && FileTimeToLocalFileTime(&utc, &here) && FileTimeToSystemTime(&here, &t) && t.wMonth >= 1 && t.wMonth <= 12)
        _snprintf_s(when, when_size, _TRUNCATE, "%d %s %d, %02d:%02d", t.wDay, months[t.wMonth - 1], t.wYear, t.wHour, t.wMinute);
    else when[0] = 0;
}
inline bool LoadPicked(const SavePick& s) {
    BYTE* const outer = Rd<BYTE*>(g_echo.base, kGameUi);
    BYTE* const ui = outer ? Rd<BYTE*>(outer, 0) : nullptr;
    if (!ui) return ++g_save_picks.refused, false;
    Call<void>(kLoadOne, ui, s.sort, s.number, kLoadAsPicked, static_cast<BYTE>(0)), ++g_save_picks.loads;
    g_save_picks.began = Now(), g_save_picks.quiet = 0, g_save_picks.busy = false;
    return true;
}
inline void SavePickStep() {
    SavePicks& s = g_save_picks;
    if (!s.began) return;
    const LONG64 now = Now();
    const auto since = [&](LONG64 t) { return static_cast<double>(now - t) / static_cast<double>(g_echo.freq); };
    if (since(s.began) > 300) return void(s.began = 0);
    BYTE* const game = Rd<BYTE*>(g_echo.base, kGameModule);
    if (!game) return;
    if (Call<bool>(kLoadBusy, game)) return void((s.busy = true, s.quiet = 0));
    if (!s.busy) return;
    if (!s.quiet) s.quiet = now;
    BYTE* const picture = Rd<BYTE*>(g_echo.base, kLoadPicture);
    if (since(s.quiet) < 1 || !picture) return;
    if (picture[0xAA9]) picture[0xAA9] = 0, ++s.let_go, Event("multiplayer: the picked save is there after %.0f s", since(s.began));
    if (since(s.quiet) > 10) s.began = 0;
}

}
