#pragma once

namespace ds2coop {

constexpr uint32_t kMlnOver = 0x160FC60, kMlnOverLine = 0x16257F0;
constexpr uint32_t kMlnAddPress = 0x2303B90, kMlnHasPress = 0xD0560;
constexpr uint32_t kMlnSetIcon = 0x67DA30, kMlnTabHead = 0x22FE3F0, kMlnTabAt = 0x22FD960;
constexpr uint32_t kMlnPanel = 0x317F2D8, kMlnTemplate = 0x3400308, kMlnData = 0x340BAD0, kMlnSns = 0x33010A8;
constexpr uint64_t kMlnRoot = 0x774AF68EB73AA82C, kMlnSnsLayer = 0x4746A836C3FC0A4A, kMlnSnsData = 0x7F48DED8B3E8D316, kMlnGlobe = 0x6D42ADD67536BDCF, kMlnSmall = 0xA64CB7B4CD8A250D;
constexpr char kWordView[] = "View the players in your game.";
constexpr int kMlnMade = 16, kMlnWait = 30, kMlnTries = 5;

enum MlnPart { kMlnClick, kMlnTabs, kMlnIcon, kMlnParts };
struct MlnPress { const BYTE* like; BYTE* press; };
struct MlnState {
    bool can[kMlnParts] = {};
    volatile LONG click_dead = 0, tabs_dead = 0, sound_dead = 0, icon_dead = 0, globe_dead = 0, small_dead = 0;
    MlnPress made[kMlnMade] = {};
    int mades = 0, clicks = 0;
    bool full = false;
    bool heard = false;
    int tab = -1;
    volatile BYTE has[kMscMost] = {}, failed[kMscMost] = {}, waits[kMscMost] = {};
    bool named = false, bare = false, tabs_told = false;
    int tabs_wait = 0, tries = 0, pause = 0;
    bool globe_asked = false, globe_told = false;
    BYTE* globe = nullptr;
    BYTE *small_ours = nullptr, *small_was = nullptr;
    bool small_told = false;
};
inline MlnState g_mln;

struct MlnKnown { MlnPart part; uint32_t at; BYTE n, bytes[8]; };
constexpr MlnKnown kMlnKnown[] = {
    {kMlnClick, kMlnOver, 8, {0x48, 0x89, 0x5C, 0x24, 0x10, 0x56, 0x48, 0x83}}, {kMlnClick, 0x160FC71, 6, {0x48, 0x8B, 0xF2, 0x48, 0x8B, 0xD9}},
    {kMlnClick, kMlnOverLine, 5, {0xE9, 0x6B, 0xA4, 0xFE, 0xFF}}, {kMlnClick, kMlnAddPress, 8, {0x40, 0x53, 0x56, 0x57, 0x48, 0x83, 0xEC, 0x60}},
    {kMlnClick, kMlnHasPress, 8, {0x48, 0x89, 0x5C, 0x24, 0x08, 0x48, 0x89, 0x7C}}, {kMlnClick, 0x23050EE, 7, {0x4C, 0x8D, 0xBE, 0xD0, 0x00, 0x00, 0x00}},
    {kMlnClick, 0x2326376, 5, {0x41, 0x80, 0x7E, 0x38, 0x00}}, {kMlnClick, 0x2326342, 4, {0x83, 0x78, 0x50, 0x02}},
    {kMlnClick, 0x22CE88A, 3, {0x3B, 0x4F, 0x60}}, {kMlnClick, 0x160FCB9, 4, {0x48, 0xC7, 0x40, 0x40}}, {kMlnClick, 0x160FCC1, 4, {0xC6, 0x40, 0x48, 0x01}},
    {kMlnTabs, kMlnTabHead, 8, {0x48, 0x89, 0x5C, 0x24, 0x08, 0x48, 0x89, 0x6C}}, {kMlnTabs, kMlnTabAt, 8, {0x48, 0x89, 0x5C, 0x24, 0x08, 0x48, 0x89, 0x6C}},
    {kMlnTabs, kShowElement, 8, {0x48, 0x89, 0x6C, 0x24, 0x18, 0x56, 0x48, 0x83}},
    {kMlnIcon, kMlnSetIcon, 8, {0x48, 0x89, 0x5C, 0x24, 0x08, 0x57, 0x48, 0x83}}, {kMlnIcon, 0x160ACA6, 7, {0x48, 0x8B, 0x87, 0xB8, 0x00, 0x00, 0x00}},
    {kMlnIcon, 0x160AD24, 4, {0x48, 0x8B, 0x1C, 0xC8}}, {kMlnIcon, 0x160AD9D, 5, {0xE8, 0x8E, 0x2C, 0x07, 0xFF}},
};
inline void MlnPrepare() {
    MlnState& m = g_mln;
    for (bool& can : m.can) can = true;
    for (const MlnKnown& k : kMlnKnown)
        if (m.can[k.part] && memcmp(g_echo.base + k.at, k.bytes, k.n)) m.can[k.part] = false, Event("multiplayer page: the game's code differs at %X: %s as before", k.at, k.part == kMlnClick ? "the icon and the click of a line" : k.part == kMlnTabs ? "the tabs" : "the icons of the tabs");
}

inline void MlnClicked(BYTE* page, BYTE* line) {
    MscState& s = g_msc;
    MlnState& m = g_mln;
    if (!m.heard) return;
    BYTE* sounds = nullptr;
    uint64_t sound = 0;
    BYTE said = 0;
    const auto quiet = [&] { Set(sounds, 0x40, static_cast<uint64_t>(0)), Set(sounds, 0x48, true); };
    Guarded(&m.sound_dead, "the sound of a click", [&] {
        BYTE* const manager = Rd<BYTE*>(g_echo.base, kMenuManager);
        sounds = manager ? Rd<BYTE*>(manager, 0xD0) : nullptr;
        if (sounds) sound = Rd<uint64_t>(sounds, 0x40), said = Rd<BYTE>(sounds, 0x48), quiet();
    });
    if (!sounds || !MscOurs()) return;
    bool there = false;
    Guarded(&m.click_dead, "a click on a line", [&] {
        const BYTE* const control = Rd<const BYTE*>(page, 0xD0);
        BYTE* const list = control != s.control || Rd<BYTE>(control, 0x9F) || Rd<BYTE>(control, 0x38) == 0xFF ? nullptr : Call<BYTE*>(kMscListNow, page);
        if (!list) return;
        Call<void>(kMlnOver, page, line);
        const int n = MscPlace(list);
        there = n >= 0 && n < Call<int>(kMscLines, list) && Call<BYTE*>(kMscLineAt, list, n) == line;
        if (there) Set(sounds, 0x40, sound), Set(sounds, 0x48, said);
    });
    if (!there) return;
    Guarded(&s.dead, "the Multiplayer screen", [&] { ++m.clicks, MscPress(s, page); });
    if (s.dead) Guarded(&m.sound_dead, "the sound of a click", quiet);
}
inline void MlnHear(MlnState& m, bool yes) {
    m.heard = yes;
    for (int i = 0; i < m.mades; ++i)
        if (m.made[i].press) Set(m.made[i].press, 0x60, yes ? 16 : 19);
}
inline BYTE* MlnMake(const BYTE* from) {
    const BYTE* like = nullptr;
    for (int i = 0; i < CountAt(from, 0x188); ++i) {
        const BYTE* const over = ListAt(from, 0x188)[i];
        if (!IsA(over, kPressTable)) continue;
        if (Rd<int>(over, 0x60) == 16) return nullptr;
        if (Rd<int>(over, 0x60) != 19 || Rd<int>(over, 0x64) || Rd<BYTE*>(over, 0x58) || CountAt(over, 0x38) != 1) continue;
        const BYTE* const does = ListAt(over, 0x38)[0];
        const BYTE* const record = IsA(does, kDoesTable) ? Rd<const BYTE*>(does, 0x30) : nullptr;
        if (record && Rd<BYTE*>(record, 0x30) == g_echo.base + kMlnOverLine && Rd<BYTE>(does, 0x38) == 1 && Rd<int>(record, 0x50) != 2) like = over;
    }
    if (!like) return nullptr;
    MpRoom room = {static_cast<BYTE*>(VirtualAlloc(nullptr, 0x1000, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE)), 0x1000};
    if (!room.at) return nullptr;
    room.next += static_cast<uint64_t>(++g_mp.builds) << 8;
    BYTE* const press = room.Copy(like);
    if (!press || !MpAims(room, press, reinterpret_cast<void (*)(BYTE*)>(&MlnClicked))) return nullptr;
    return Set(press, 0x60, 16), press;
}
inline BYTE* MlnPressFor(MlnState& m, const BYTE* from) {
    for (int i = 0; i < m.mades; ++i)
        if (m.made[i].like == from) return m.made[i].press;
    if (m.mades == kMlnMade) {
        if (!m.full) m.full = true, Event("multiplayer page: no room for another kind of line: it keeps the game's icon and click");
        return nullptr;
    }
    BYTE* const press = MlnMake(from);
    InterlockedIncrement(reinterpret_cast<volatile LONG*>(const_cast<BYTE*>(from) + 8));
    m.made[m.mades++] = {from, press};
    Event("multiplayer page: a click on a line (kind %d): %s", m.mades, press ? "ours, no icon" : "could not be made, the game's icon and click stay");
    return press;
}
inline void MlnLines(MscState& s, MlnState& m, BYTE* page, int tab) {
    BYTE* const list = tab < s.now->tabs ? Call<BYTE*>(kMscListNow, page) : nullptr;
    if (!list) return;
    const auto none = [&](int i) { m.has[i] = m.failed[i] = m.waits[i] = 0; };
    if (tab != m.tab) {
        for (int i = 0; i < kMscMost; ++i) none(i);
        m.tab = tab;
    }
    const int n = Call<int>(kMscLines, list);
    for (int i = 0; i < kMscMost; ++i) {
        BYTE* const line = i < n ? Call<BYTE*>(kMscLineAt, list, i) : nullptr;
        const BYTE* const from = line ? Rd<const BYTE*>(line, 0x58) : nullptr;
        if (i >= n) none(i);
        else if (!from) m.has[i] = 0;
        if (!from) continue;
        BYTE* press = MlnPressFor(m, from);
        const auto hangs = [&] { return press && Call<int>(kMlnHasPress, line + 0xD0, &press) != -1; };
        if (press && !hangs()) Call<void>(kMlnAddPress, line + 0xD0, &press, line);
        m.has[i] = hangs(), m.failed[i] = !m.has[i];
    }
}
inline bool MlnIcon(int tab, int i) {
    MlnState& m = g_mln;
    if (!m.can[kMlnClick] || m.click_dead) return true;
    if (tab != Rd<BYTE>(g_msc.control, 0x38) || i < 0 || i >= kMscMost || m.has[i]) return false;
    if (m.failed[i] || m.waits[i] >= kMlnWait) return true;
    return ++m.waits[i], false;
}

struct MlnTab { BYTE* blue[2]; };
inline bool MlnTabParts(BYTE* header, int t, MlnTab& out, bool& there) {
    BYTE* const one = Call<BYTE*>(kMlnTabAt, header, t);
    there = one != nullptr;
    if (!one || CountAt(one, 0x20) != 2) return false;
    BYTE *const named = Rd<BYTE**>(one, 0x28)[0], *const other = Rd<BYTE**>(one, 0x28)[1];
    if (!named || !other || CountAt(named, 0x20) != 5 || CountAt(other, 0x20) != 5 || !TextOf(named) || TextOf(other)) return false;
    out = {{Rd<BYTE**>(named, 0x28)[0], Rd<BYTE**>(named, 0x28)[3]}};
    return out.blue[0] && out.blue[1];
}
inline BYTE* MlnHeader(BYTE* page) {
    BYTE* const box = Rd<BYTE*>(page, 0xD8);
    return box ? Call<BYTE*>(kMlnTabHead, box) : nullptr;
}
inline void MlnBlue(const MlnTab& t, bool yes) {
    for (BYTE* const part : t.blue)
        if ((Rd<BYTE>(part, 0xC0) != 0) != yes) Call<void>(kShowElement, part, yes);
}
inline void MlnTabsBack(MlnState& m, BYTE* page) {
    m.named = false;
    if (!m.bare || m.tries == kMlnTries || --m.pause > 0) return;
    m.pause = 1 << (2 * m.tries++);
    volatile LONG broke = 0;
    BYTE* header = nullptr;
    Guarded(&broke, "giving the tabs of Options back", [&] { header = MlnHeader(page); });
    bool all = header != nullptr, there = all;
    for (int t = 0; there && t < 16; ++t) {
        broke = 0, there = false;
        bool good = false;
        Guarded(&broke, "giving the tabs of Options back", [&] {
            MlnTab one;
            good = MlnTabParts(header, t, one, there);
            if (good) MlnBlue(one, true);
        });
        if (broke || (there && !good)) all = false;
    }
    if (all) m.bare = false, Event("multiplayer page: the tabs look as the game has them again");
    else if (m.tries == kMlnTries) Event("multiplayer page: the blue of a tab could not be given back: tried again when a page opens");
}
inline void MlnTabsNow(MscState& s, MlnState& m, BYTE* page, int now) {
    const int tabs = s.now->tabs;
    if (tabs > 2 || now >= tabs) return;
    BYTE* const header = MlnHeader(page);
    MlnTab one[2];
    bool good = header != nullptr, there = false;
    for (int t = 0; good && t < tabs; ++t) good = MlnTabParts(header, t, one[t], there);
    if (!good) {
        if (m.named || m.bare) MlnTabsBack(m, page);
        if (++m.tabs_wait > kMlnWait && !m.tabs_told) m.tabs_told = true, Event("multiplayer page: the tabs are built in another way: they stay as they were");
        return;
    }
    for (int t = 0; t < tabs; ++t) m.bare = m.bare || t != now, MlnBlue(one[t], t == now);
    if (!m.named && !m.tabs_told) m.tabs_told = true, Event("multiplayer page: every tab says its name, only the chosen one is blue");
    m.named = true, m.tabs_wait = m.tries = m.pause = 0;
}
inline bool MlnNamed() { return g_mln.named && !g_mln.tabs_dead; }

inline BYTE* MlnFindGlobe(BYTE* page, int& step) {
    const BYTE* root = nullptr;
    BYTE* e = Rd<BYTE*>(page, 0xD8);
    for (int up = 0; e && up < 64 && !root; ++up, e = Rd<BYTE*>(e, 0x30)) {
        const BYTE* const from = Rd<const BYTE*>(e, 0x58);
        if (IsA(from, kMlnPanel) && IdOf(from).lo == kMlnRoot) root = from;
    }
    const auto in = [](const BYTE* o, int at, auto&& f) {
        for (int i = 0, n = CountAt(o, at); i < n && i < 256; ++i)
            if (const BYTE* const one = ListAt(o, at)[i]) f(one);
    };
    BYTE* globe = nullptr;
    step = root ? 2 : 1;
    if (root) in(root, 0x210, [&](const BYTE* page_of) {
        if (IsA(page_of, kMlnTemplate)) in(page_of, 0x48, [&](const BYTE* panel) {
            if (IsA(panel, kMlnPanel)) in(panel, 0x210, [&](const BYTE* layer) {
                if (IdOf(layer).lo != kMlnSnsLayer) return;
                step = 3;
                in(layer, 0x38, [&](const BYTE* data) {
                    if (!IsA(data, kMlnData) || IdOf(data).lo != kMlnSnsData) return;
                    const BYTE* const values = Rd<const BYTE*>(data, 0x38);
                    BYTE* const texture = IsA(values, kMlnSns) ? Rd<BYTE*>(values, 0xC0) : nullptr;
                    step = 4;
                    if (texture && IdOf(texture).lo == kMlnGlobe) globe = texture;
                });
            });
        });
    });
    return globe;
}
inline void MlnAskGlobe(MscState& s, MlnState& m, BYTE* page) {
    bool wants = false;
    for (int t = 0; t < s.now->tabs; ++t) wants = wants || s.now->icon[t] == kIconGlobe;
    if (!wants || m.globe_asked) return;
    int step = 0;
    m.globe = nullptr;
    Guarded(&m.globe_dead, "the way to the globe", [&] { m.globe = MlnFindGlobe(page, step); });
    m.globe_asked = true;
    if (!m.globe_told) m.globe_told = true, Event("multiplayer page: the icon of Online is the %s (step %d)", m.globe ? "globe" : "speech bubble, the globe was not reached", step);
}
inline void MlnHead(MscState& s, BYTE* tree, BYTE* data, BYTE* head, int t) {
    MlnState& m = g_mln;
    int at = s.now->icon[t];
    if (!m.can[kMlnIcon] || !at || (at == kIconGlobe && !m.globe_asked)) return;
    Guarded(&m.icon_dead, "the icons of the tabs", [&] {
        BYTE* icon = at == kIconGlobe ? m.globe : nullptr;
        if (at == kIconGlobe) at = kIconLanguage;
        const BYTE* const icons = Rd<const BYTE*>(data, 0xB8);
        if (!icon && IsA(icons, kMscIcons)) icon = Rd<BYTE*>(icons, static_cast<size_t>(at));
        if (BYTE* const node = icon ? MscAt(tree, head, 0x294C5442) : nullptr) Call<BYTE>(kMlnSetIcon, tree, node, icon);
    });
}

inline void MlnOpened(BYTE* page, bool ours) {
    MlnState& m = g_mln;
    m.named = false, m.tab = -1, m.tabs_wait = m.tries = m.pause = 0, m.globe_asked = false, m.globe = nullptr;
    if (!ours) MlnHear(m, false), MlnTabsBack(m, page);
}
inline void MlnStep(MscState& s, BYTE* page) {
    MlnState& m = g_mln;
    const BYTE* const control = Rd<const BYTE*>(page, 0xD0);
    const int now = control ? Rd<BYTE>(control, 0x38) : 0xFF;
    const bool open = now != 0xFF && !Rd<BYTE>(control, 0x9F), ours = open && MscOurs();
    if (ours && m.can[kMlnClick]) Guarded(&m.click_dead, "a click on a line", [&] { MlnLines(s, m, page, now); });
    MlnHear(m, ours && !m.click_dead);
    if (!open) return;
    if (!ours) return MlnTabsBack(m, page);
    const bool broke = m.tabs_dead != 0;
    if (m.can[kMlnTabs]) Guarded(&m.tabs_dead, "the tabs of the Multiplayer page", [&] { MlnTabsNow(s, m, page, now); });
    if (broke) MlnTabsBack(m, page);
    if (m.can[kMlnIcon]) MlnAskGlobe(s, m, page);
}

inline int MlnTexts(BYTE* e, BYTE** out, int most, int deep = 0) {
    int n = 0;
    BYTE** const child = Rd<BYTE**>(e, 0x28);
    for (int i = 0; child && i < CountAt(e, 0x20) && n < most; ++i) {
        if (!child[i]) continue;
        if (IsA(Rd<const BYTE*>(child[i], 0x58), kTextTable)) out[n++] = child[i];
        else if (deep < 6) n += MlnTexts(child[i], out + n, most - n, deep + 1);
    }
    return n;
}
inline void MlnSmallText(BYTE* load, bool ours) {
    MlnState& m = g_mln;
    if (!load) return;
    Guarded(&m.small_dead, "the small text in the pause menu", [&] {
        BYTE* text[3] = {};
        const int n = MlnTexts(load, text, 3);
        const char* const says = n == 2 && text[0] == TextOf(load) && IdOf(Rd<const BYTE*>(text[1], 0x58)).lo == kMlnSmall ? Rd<const char*>(text[1], 0x128) : nullptr;
        const auto put = [&](const BYTE* word) { Call<void>(kPutText, text[1], &word); };
        const bool is = says && !strcmp(says, kWordView);
        if (ours && says && !is) {
            if (!m.small_ours) m.small_ours = MpText(kWordView);
            m.small_was = MpText(says), put(m.small_ours);
            if (!m.small_told) Event("pause menu: the small text under Multiplayer changed");
        } else if (!ours && is && m.small_was) {
            put(m.small_was);
        } else if (ours && !says && !m.small_told) {
            Event("pause menu: the small text under Multiplayer was NOT FOUND (%d texts%s): it stays the game's", n, n == 2 ? ", another one" : "");
        }
        m.small_told = m.small_told || ours;
    });
}

}
