#pragma once

namespace ds2coop {

constexpr uint32_t kLoadPage = 0x14DE300, kFlow = 0x623E338;
constexpr BYTE kPageLoad = 0x12, kPageTitle = 0x25;
constexpr char kWordLoadPage[] = "Load", kWordHostWith[] = "Host: Pick a Save", kWordJoinWith[] = "Join: Pick a Save";
inline bool g_lan_online_saves = false;
struct SavePage {
    bool ready = false, on = false, hosts = false;
    volatile LONG dead = 0, stage = 0, picked = 0;
    BYTE sort = 0, number = 0;
    LONG64 at = 0;
    Detour load;
    BYTE *word[2] = {}, *game_word = nullptr, *head = nullptr;
    int tries = 0, opened = 0, backs = 0, loads = 0, never = 0;
};
inline SavePage g_save_page;

inline BYTE SavePageNow() {
    BYTE* const holder = Rd<BYTE*>(g_echo.base, kMscManager);
    BYTE* const manager = holder ? Rd<BYTE*>(holder, 0) : nullptr;
    const BYTE* const root = manager ? Rd<BYTE*>(manager, 0x19B8) : nullptr;
    return root ? Rd<BYTE>(root, 0x66) : 0;
}
inline bool SavePageIdle() { return !g_save_page.stage && SavePageNow() == kPageTitle; }
inline bool SavePageMay() { return g_save_page.on && !g_save_page.dead; }
inline void SavePageAsk(bool hosts) {
    SavePage& s = g_save_page;
    s.hosts = hosts, s.at = Now(), s.tries = 0, s.head = nullptr, InterlockedExchange(&s.picked, 0), InterlockedExchange(&s.stage, 1);
}
inline void SaveHeading(SavePage& s, const char* from, const BYTE* to, const BYTE* only) {
    BYTE* e = g_mp.list;
    for (int up = 0; e && up < 24; ++up, e = Rd<BYTE*>(e, 0x30)) {
        MscFound f = {nullptr, 0, 0, only, nullptr};
        MscFindText(f, e, from, 0);
        if (!f.many) continue;
        if (f.many > 1) return;
        if (!s.game_word) s.game_word = MpText(Rd<const char*>(f.text, 0x128));
        return s.head = f.text, Call<void>(kPutText, f.text, &to);
    }
}
inline void SavePageTick(BYTE* title) {
    SavePage& s = g_save_page;
    if (!s.stage || s.dead) return;
    Guarded(&s.dead, "the Load page for Host and Join", [&] {
        const BYTE now = SavePageNow();
        const bool late = Now() - s.at > 6 * g_echo.freq;
        if (s.stage == 1) {
            if (late) return s.stage = 0, ++s.never, Event("multiplayer: our screen did not close, no page was asked for");
            if (g_msc.page || now != kPageTitle || MscBusy()) return;
            return s.stage = 2, s.at = Now(), Call<void>(kLoadPage, title);
        }
        if (s.stage == 2) {
            if (now == kPageLoad) s.stage = 3, ++s.opened, Event("multiplayer: the game's Load page is there, for %s", s.hosts ? "Host" : "Join");
            else if (late) s.stage = 0, ++s.never, Event("multiplayer: the game's Load page did not come");
            return;
        }
        BYTE*& word = s.word[s.hosts];
        if (!word) word = MpText(s.hosts ? kWordHostWith : kWordJoinWith);
        if (now == kPageLoad) {
            if (!s.head && s.tries < 90) ++s.tries, SaveHeading(s, kWordLoadPage, word, nullptr);
            return;
        }
        if (now != kPageTitle || MscBusy()) return;
        s.stage = 0, ++s.backs;
        if (s.head && s.game_word) SaveHeading(s, s.hosts ? kWordHostWith : kWordJoinWith, s.game_word, s.head);
        MscOpen(title, g_lan_online_saves ? 1 : 0);
    });
}
inline void LoadOneHook(BYTE* ui, BYTE sort, BYTE number, BYTE reason, BYTE more) {
    SavePage& s = g_save_page;
    if (InterlockedCompareExchange(&s.stage, 0, 3) == 3) s.sort = sort, s.number = number, ++s.loads, InterlockedExchange(&s.picked, 1);
    reinterpret_cast<void (*)(BYTE*, BYTE, BYTE, BYTE, BYTE)>(s.load.call_original)(ui, sort, number, reason, more);
}
inline void SavePageStep() {
    SavePage& s = g_save_page;
    if (s.stage != 3 || s.dead) return;
    const BYTE* const flow = Rd<BYTE*>(g_echo.base, kFlow);
    if (!(SavePageNow() == 0 && flow && (Rd<uint16_t>(flow, 0x4D6) & 0x20)) && !(!g_echo.on_title && SavePageNow() != kPageLoad)) return;
    if (InterlockedCompareExchange(&s.stage, 0, 3) == 3) s.sort = s.number = 0, ++s.loads, InterlockedExchange(&s.picked, 1);
}
inline void PrepareSavePage(NearPage& page) {
    static const BYTE load[] = {0x48, 0x83, 0xEC, 0x28, 0x4C, 0x8B, 0x91, 0xB8, 0x19, 0x00, 0x00}, opens[] = {0x48, 0x89, 0x5C, 0x24, 0x08, 0x57, 0x48, 0x83, 0xEC, 0x60};
    SavePage& s = g_save_page;
    s.ready = !memcmp(g_echo.base + kLoadOne, load, sizeof(load)) && !memcmp(g_echo.base + kLoadPage, opens, sizeof(opens)) &&
              s.load.Prepare(page, g_echo.base + kLoadOne, reinterpret_cast<const void*>(&LoadOneHook), sizeof(load));
    if (!s.ready) Event("multiplayer: the game's Load page cannot be used here: our own list of saves stays");
}
inline void SavePageOn(bool on) {
    SavePage& s = g_save_page;
    if (on) s.on = s.ready && s.load.Enable();
    else s.load.Disable(), s.on = false;
}

}
