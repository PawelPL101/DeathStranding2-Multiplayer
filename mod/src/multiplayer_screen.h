#pragma once

namespace ds2coop {

constexpr int kMscTabs = 4, kMscMost = 48;

constexpr uint32_t kMscData = 0x32E4080, kMscControl = 0x32E44E0, kMscPage = 0x32E4888;
constexpr uint32_t kMscWrites = 0x160A270, kMscCloses = 0x1602B00, kMscOpens = 0x160E0C0, kMscTicks = 0x160E300;
constexpr uint32_t kMscManager = 0x623EBF8, kMscFindPage = 0x843BF0, kMscOptions = 0x14DE4D0, kMscOptionsLine = 0x14E6EF0, kMscLeave = 0x1603A70, kMscNothing = 0x1878110;
constexpr uint32_t kMscNode = 0x232B3D0, kMscDrop = 0x232B810, kMscSetYes = 0x68C850, kMscSetText = 0x1489DE0, kMscNoText = 0xA4540;
constexpr uint32_t kMscListNow = 0x160E630, kMscLineAt = 0x22F0F00, kMscLines = 0x22F0DF0;
constexpr uint32_t kMscToTab = 0x22FE640;
constexpr uint32_t kMscTitleTicks = 0x14DD7E0, kMscPauseLoad = 0x14D6BF0, kMscPauseOptions = 0x14D7180, kMscPauseOptionsLine = 0x14E7100;
constexpr uint32_t kMscFind = 0x22E6A90;
constexpr uint32_t kMscKeyIn = 0x22EF350, kMscKeysAgain = 0x22E4300;
constexpr uint32_t kMscLayerTag = 0x3402E88, kMscPlainTags[] = {0x3403630, 0x3404198, 0x3403BA0, 0x32C0EB8, 0x34040D0};
enum : int { kMscRestoreAll = 54, kMscRestoreOne = 50 };
constexpr LONG64 kMscWait = 5;
constexpr int kMscMisses = 2;

enum class MscKind { Bar, Line, Note };
struct MscRow {
    uint32_t id;
    MscKind kind;
    bool grey;
    char title[64], value[48], about[160];
    int region;
};
struct MscSource {
    int (*rows)(int tab, MscRow* out, int most, uint32_t* view);
    bool (*pressed)(int tab, uint32_t id);
    int tabs;
    const char* tab[kMscTabs];
    int icon[kMscTabs];
    bool (*back)() = nullptr;
};
constexpr uint32_t kMscIcons = 0x32E41E0;
enum : int { kIconGame = 0x30, kIconDisplay = 0x60, kIconLanguage = 0x80, kIconGlobe = -1 };
constexpr int kIconOnline = kIconGlobe;
struct MscState;
inline bool MlnIcon(int tab, int i);
inline bool MlnNamed();
inline void MlnHead(MscState& s, BYTE* tree, BYTE* data, BYTE* head, int t);
inline void MlnStep(MscState& s, BYTE* page);
inline void MlnOpened(BYTE* page, bool ours);
inline void MlnPrepare();
inline void PrepareSavePage(NearPage& page);
inline void SavePageOn(bool on);
inline void SavePageTick(BYTE* title);
inline bool SavePageIdle();
struct MscList {
    MscRow row[kMscMost];
    bool lost[kMscMost];
    LONG64 since[kMscMost];
    int count;
    int used;
    uint32_t view;
};
struct MscText { BYTE* text; char says[160]; };
struct MscState {
    bool on = false, ready = false;
    volatile LONG dead = 0, look_dead = 0, head_dead = 0;
    volatile LONG ours = 0, page = 0, seen = 0;
    volatile LONG asks = 0;
    int missed = 0;
    LONG64 asked = 0;
    const MscSource *source = nullptr, *in_game = nullptr, *now = nullptr;
    bool paused = false;
    char word[64] = {};
    volatile LONG hold_tab = -1;
    volatile LONG opens_at = -1;
    volatile LONG say = 0;
    int light_to = -1, tabs_back = 0;
    BYTE* control = nullptr;
    SRWLOCK lock = SRWLOCK_INIT;
    MscList list[kMscTabs] = {};
    MscRow got[kMscMost] = {};
    MscText tab[kMscTabs] = {}, title[kMscTabs][kMscMost] = {}, value[kMscTabs][kMscMost] = {}, label = {}, about = {}, head = {};
    BYTE *head_ours = nullptr, *head_game = nullptr;
    BYTE *head_text = nullptr, *menu_list = nullptr;
    bool headed = false, looked = false;
    int writes = 0, ticks = 0, made = 0, wanted = 0, presses = 0, full = 0, light_moved = 0;
    volatile LONG keys_dead = 0, stands_dead = 0;
    volatile LONG keys_out = 0;
    LONG64 came = 0;
    BYTE* data = nullptr;
    char stands[320] = {};
    uint64_t writer = 0, closer = 0, opener = 0, ticker = 0, title_ticker = 0;
};
inline MscState g_msc;
inline Detour g_msc_hook[12];
inline NearPage g_msc_page;
inline void MscFrom(const MscSource* title, const MscSource* in_game) { g_msc.source = title, g_msc.in_game = in_game; }

inline bool MscEnd(MscState& s, const char* how);
inline void MscCame(MscState& s) {
    if (!InterlockedExchange(&s.seen, 1)) s.came = Now();
    s.missed = 0;
}
inline bool MscMine(const MscState& s, const BYTE* control) {
    const BYTE from = Rd<BYTE>(control, 0x2C);
    return s.paused ? from >= 2 && from <= 4 : from == 1;
}
inline BYTE* MscController() {
    BYTE* const holder = Rd<BYTE*>(g_echo.base, kMscManager);
    BYTE* const manager = holder ? Rd<BYTE*>(holder, 0) : nullptr;
    BYTE id = 0x21;
    const int i = manager ? Call<int>(kMscFindPage, manager + 0x19C0, &id) : -1;
    return i < 0 ? nullptr : Rd<BYTE*>(Rd<BYTE*>(manager, 0x19C0), static_cast<size_t>(i) * 0x18);
}
inline bool MscBusy() {
    BYTE* const holder = Rd<BYTE*>(g_echo.base, kMscManager);
    BYTE* const manager = holder ? Rd<BYTE*>(holder, 0) : nullptr;
    const BYTE* const root = manager ? Rd<BYTE*>(manager, 0x19B8) : nullptr;
    return !root || Rd<BYTE>(root, 0x136) || Rd<BYTE>(root, 0x122) || Rd<BYTE>(root, 0x123) || Rd<int>(root, 0x7C) > 0 || Rd<int>(root, 0x88) > 0;
}
inline void MscGiveBack(MscState& s, const char* why) {
    if (!InterlockedExchange(&s.ours, 0)) return;
    if (s.control) Set(s.control, 0x34, 0), Set(s.control, 0x30, -1);
    Event("multiplayer screen: the page is the game's own again (%s)", why);
}
inline bool MscOurs() {
    MscState& s = g_msc;
    if (!s.ours) return false;
    if (!s.dead && !s.seen && Now() - s.asked > kMscWait * g_echo.freq) {
        if (MscEnd(s, "it did not come") && !s.paused && ++s.missed >= kMscMisses) InterlockedExchange(&s.dead, 1), Event("multiplayer screen: %d pages in a row did not come: the old lines from now on", s.missed);
        return false;
    }
    else if (s.dead) MscGiveBack(s, "an error");
    return s.ours != 0;
}
template <class F> inline void MscLocked(MscState& s, F&& f) {
    AcquireSRWLockExclusive(&s.lock);
    __try {
        f();
    } __finally {
        ReleaseSRWLockExclusive(&s.lock);
    }
}

inline void MscMerge(MscState& s, MscList& l, int n, int light, LONG64 now) {
    bool had[kMscMost] = {};
    for (int i = 0; i < l.count; ++i) {
        l.lost[i] = true;
        for (int k = 0; k < n && l.lost[i]; ++k)
            if (!had[k] && s.got[k].id == l.row[i].id) l.row[i] = s.got[k], had[k] = true, l.lost[i] = false;
        if (l.lost[i]) l.row[i].grey = true, l.row[i].about[0] = 0, l.row[i].region = 0;
    }
    while (l.count && l.lost[l.count - 1] && l.count - 1 != light) --l.count;
    for (int k = 0; k < n; ++k) {
        if (had[k]) continue;
        int to = 0;
        while (to < l.count && !(l.lost[to] && l.row[to].kind == MscKind::Note)) ++to;
        if (to == kMscMost) { ++s.full; continue; }
        l.since[to] = to < l.used ? now : 0;
        l.row[to] = s.got[k], l.lost[to] = false;
        if (to == l.count) ++l.count;
        if (l.used < l.count) l.used = l.count;
    }
}

inline BYTE* MscAt(BYTE* tree, BYTE* parent, uint32_t number, int index = 0) { return Call<BYTE*>(kMscNode, tree, parent, &number, index); }
inline void MscYes(BYTE* tree, BYTE* parent, uint32_t number, bool yes) {
    BYTE v = yes ? 1 : 0;
    if (BYTE* const node = MscAt(tree, parent, number)) Call<BYTE>(kMscSetYes, tree, node, &v);
}
inline void MscSay(BYTE* tree, BYTE* parent, uint32_t number, MscText& t, const char* says) {
    if (!t.text) t.text = g_echo.base + kNoText, t.says[0] = 0;
    if (strncmp(t.says, says, sizeof(t.says) - 1)) {
        _snprintf_s(t.says, _TRUNCATE, "%s", says);
        if (t.says[0]) Call<void>(kSetText, &t.text, t.says, static_cast<int>(strlen(t.says)));
        else Call<void>(kMscNoText, &t.text);
    }
    if (BYTE* const node = MscAt(tree, parent, number)) Call<BYTE>(kMscSetText, tree, node, &t.text);
}
inline void MscLine(MscState& s, BYTE* tree, BYTE* line, int tab, int i, bool light) {
    const MscRow& r = s.list[tab].row[i];
    const bool bar = r.kind == MscKind::Bar;
    MscSay(tree, line, 0x00E1229D, s.title[tab][i], r.title), MscSay(tree, line, 0x57EA77E2, s.value[tab][i], r.value);
    MscYes(tree, line, 0x43DDC068, bar), MscYes(tree, line, 0x7580A44C, light), MscYes(tree, line, 0x27E7C41D, true);
    MscYes(tree, line, 0x6AFFC61C, !r.grey), MscYes(tree, line, 0x2585B379, !r.grey), MscYes(tree, line, 0x5D0C8D7B, !r.title[0]);
    MscYes(tree, line, 0x6112FB04, r.kind == MscKind::Line && !r.grey && MlnIcon(tab, i));
    for (uint32_t no : {0x6424E4FDu, 0x0421D118u, 0x78D69C6Cu, 0x5E7FD374u, 0x1A462317u}) MscYes(tree, line, no, false);
}
inline void MscPicture(BYTE* data, BYTE* tree, BYTE* detail, int region);
inline void MscPictureOut(BYTE* data);
inline void MscWrite(MscState& s, BYTE* data, BYTE* control) {
    BYTE *const tree = data + 0x20, *const config = Rd<BYTE*>(data, 0xF0);
    const int tab = Rd<BYTE>(control, 0x38), light = Rd<int>(control, 0x60);
    if (!config || tab == 0xFF) return;
    const LONG64 now = Now();
    const int tabs = s.now->tabs;
    for (int t = 0; t < tabs; ++t) {
        MscList& l = s.list[t];
        uint32_t view = 0;
        const int n = s.now->rows(t, s.got, kMscMost, &view);
        MscLocked(s, [&] {
            const bool other = l.count && l.view != view;
            if (t != tab || other) l.count = l.used = 0;
            l.view = view;
            MscMerge(s, l, n < 0 ? 0 : n > kMscMost ? kMscMost : n, t == tab ? light : -1, now);
            if (!other || t != tab) return;
            for (int i = 0; i < l.count; ++i) l.since[i] = now;
            s.light_to = 1;
        });
        BYTE *const head = MscAt(tree, config, 0x39927D90, t), *const list = MscAt(tree, config, 0x2E6D4D60, t);
        if (!head || !list) return;
        MscYes(tree, list, 0x57F15F09, false);
        MscYes(tree, head, 0x7580A44C, t == tab || MlnNamed()), MscSay(tree, head, 0x41E2ECB0, s.tab[t], s.now->tab[t]), MlnHead(s, tree, data, head, t);
        for (int i = 0; i < l.count; ++i)
            if (BYTE* const line = MscAt(tree, list, 0x1232950C, i)) MscLine(s, tree, line, t, i, t == tab && i == light);
        uint32_t lines = 0x1232950C;
        Call<BYTE>(kMscDrop, tree, list, &lines, l.count);
    }
    uint32_t heads = 0x39927D90, lists = 0x2E6D4D60;
    Call<BYTE>(kMscDrop, tree, config, &heads, tabs), Call<BYTE>(kMscDrop, tree, config, &lists, tabs);
    const bool wide = tabs == 2 && MlnNamed();
    MscYes(tree, config, 0x52F922EF, wide), MscYes(tree, config, 0x1FBAED3F, !wide);
    for (uint32_t no : {0x6DD16E3Cu, 0x7E819DC8u, 0x0CEA1ECBu, 0x2092A1ECu, 0x7DC238DFu}) MscYes(tree, config, no, false);
    MscYes(tree, config, 0x4B797587, true);
    MscYes(tree, data + 0x28, 0x677BA1C2, true);
    const MscRow* const r = tab < tabs && light >= 0 && light < s.list[tab].count && s.list[tab].row[light].kind != MscKind::Bar ? &s.list[tab].row[light] : nullptr;
    const char* const word = tab < tabs ? s.now->tab[tab] : "";
    MscSay(tree, config, 0x16373116, s.head, word);
    if (BYTE* const detail = MscAt(tree, config, 0x02A2749E)) {
        MscSay(tree, detail, 0x1B192E51, s.label, r ? r->title : word), MscSay(tree, detail, 0x68F3268F, s.about, r ? r->about : "");
        MscPicture(data, tree, detail, r ? r->region : 0);
    }
    ++s.writes;
}

struct MscFound { BYTE* text; int many, looked; const BYTE *only, *not_in; };
inline void MscFindText(MscFound& f, BYTE* e, const char* word, int deep) {
    if (!e || e == g_mp.list || e == f.not_in || deep > 24 || ++f.looked > 6000) return;
    const char* const says = IsA(Rd<const BYTE*>(e, 0x58), kTextTable) ? Rd<const char*>(e, 0x128) : nullptr;
    if (says && (!f.only || e == f.only) && !_stricmp(says, word)) f.text = e, ++f.many;
    BYTE** const child = Rd<BYTE**>(e, 0x28);
    for (int i = 0; child && i < CountAt(e, 0x20); ++i) MscFindText(f, child[i], word, deep + 1);
}
inline bool MscHeading(MscState& s, BYTE* page, const char* from, const BYTE* to, const BYTE* only = nullptr) {
    BYTE* e = Rd<BYTE*>(page, 0xD8);
    for (int up = 0; e && up < 24; ++up, e = Rd<BYTE*>(e, 0x30)) {
        MscFound f = {nullptr, 0, 0, only, s.menu_list};
        MscFindText(f, e, from, 0);
        if (f.many == 1) {
            const char* const says = Rd<const char*>(f.text, 0x128);
            if (to == s.head_ours && strcmp(says, kMpLines[0].word) && (!s.head_game || strcmp(reinterpret_cast<const char*>(s.head_game), says))) s.head_game = MpText(says);
            return s.head_text = f.text, Call<void>(kPutText, f.text, &to), true;
        }
        if (f.many) return false;
    }
    return false;
}
inline const char* MscOptionsWord() {
    for (BYTE* line : g_mp.game) {
        const BYTE* const from = line ? Rd<const BYTE*>(line, 0x58) : nullptr;
        for (int i = 0; from && i < CountAt(from, 0x188); ++i) {
            const BYTE* const press = ListAt(from, 0x188)[i];
            const BYTE* const does = IsA(press, kPressTable) && CountAt(press, 0x38) ? ListAt(press, 0x38)[0] : nullptr;
            const BYTE* const record = IsA(does, kDoesTable) ? Rd<const BYTE*>(does, 0x30) : nullptr;
            const BYTE* const text = record && Rd<BYTE*>(record, 0x30) == g_echo.base + kMscOptionsLine ? TextOf(line) : nullptr;
            if (text) return Rd<const char*>(text, 0x128);
        }
    }
    return nullptr;
}
inline void MscHeadingNow(MscState& s, BYTE* page, bool ours) {
    if (!ours && !s.headed) return;
    Guarded(&s.head_dead, "the heading of the Multiplayer screen", [&] {
        if (!ours) {
            s.headed = false;
            return void(MscHeading(s, page, kMpLines[0].word, s.head_game, s.head_text));
        }
        const char* const word = s.word;
        if (!*word) return Event("multiplayer screen: heading: the menu's Options line was not found");
        if (!s.head_ours) s.head_ours = MpText(kMpLines[0].word);
        s.headed = (s.headed && MscHeading(s, page, kMpLines[0].word, s.head_ours, s.head_text)) || MscHeading(s, page, word, s.head_ours);
        Event("multiplayer screen: heading %s", s.headed ? "changed" : "NOT FOUND: the page still says Options");
    });
}
inline void MscLook(MscState& s, const BYTE* page) {
    if (s.looked) return;
    s.looked = true;
    Guarded(&s.look_dead, "a look at the Options page", [&] {
        wchar_t path[MAX_PATH * 2];
        const DWORD n = GetModuleFileNameW(nullptr, path, ARRAYSIZE(path));
        wchar_t* const slash = n && n < ARRAYSIZE(path) - 40 ? wcsrchr(path, L'\\') : nullptr;
        const BYTE* const resource = Rd<const BYTE*>(page, kTitleResource);
        if (!slash || !resource) return;
        wcscpy_s(slash + 1, 40, L"ds2coop\\options-page.txt");
        FILE* out = nullptr;
        if (_wfopen_s(&out, path, L"w") || !out) return Event("options page: options-page.txt could not be made");
        const LONG64 from = Now();
        TitleState t;
        __try {
            WriteTitleLook(t, resource, out);
        } __finally {
            fclose(out);
        }
        Event("options page: %d objects written in %d lines, cut %d, %.0f ms (options-page.txt)", t.objects, t.lines, t.cut, static_cast<double>(Now() - from) * 1000 / static_cast<double>(g_echo.freq));
    });
}

inline bool MscEnd(MscState& s, const char* how) {
    if (!InterlockedExchange(&s.page, 0)) return false;
    InterlockedExchange(&s.ours, 0);
    Event("multiplayer screen: closed (%s) after %.1f s: written %d times, the list showed %d lines of %d, presses %d, light moved %d, no room %d, back to the first tab %d", how,
          static_cast<double>(Now() - s.asked) / static_cast<double>(g_echo.freq), s.writes, s.made, s.wanted, s.presses, s.light_moved, s.full, s.tabs_back);
    return true;
}
inline bool MscAsk(MscState& s, const MscSource* source, bool paused, const char* word, uint32_t options, BYTE* menu, int tab = 0) {
    MscEnd(s, "it was never said");
    Guarded(&s.dead, "the Multiplayer screen", [&] {
        if ((s.control = MscController()) == nullptr) return Event("multiplayer screen: the game has no Options page");
        for (MscList& l : s.list) l.count = l.used = 0;
        s.writes = s.ticks = s.made = s.wanted = s.presses = s.full = s.light_moved = s.tabs_back = 0, s.light_to = -1;
        s.came = 0, s.data = nullptr, InterlockedExchange(&s.keys_out, 0);
        _snprintf_s(s.word, _TRUNCATE, "%s", word ? word : "");
        s.now = source, s.paused = paused, s.asked = Now(), s.menu_list = paused ? Rd<BYTE*>(menu, 0xB0) : nullptr;
        Set(s.control, 0x20, static_cast<BYTE>(tab)), InterlockedExchange(&s.hold_tab, -1);
        InterlockedExchange(&s.seen, 0), InterlockedExchange(&s.page, 1), InterlockedExchange(&s.ours, 1), InterlockedExchange(&s.asks, 1);
        Call<void>(options, menu);
    });
    InterlockedExchange(&s.asks, 0);
    return s.ours && !s.dead;
}
inline bool MscOpen(BYTE* title, int tab) {
    MscState& s = g_msc;
    if (MscOurs() && !s.seen) return true;
    if (!s.on || s.dead || !s.source) return false;
    bool busy = false;
    Guarded(&s.dead, "the Multiplayer screen", [&] { busy = MscBusy(); });
    if (busy) return Event("multiplayer screen: the menus are busy, nothing was asked for"), true;
    if (s.dead) return false;
    return MscAsk(s, s.source, false, MscOptionsWord(), kMscOptions, title, tab);
}
inline void MscTitleOpened() {
    MscState& s = g_msc;
    if (InterlockedExchange(&s.ours, 0) && !s.paused && !Rd<BYTE>(s.control, 0x9F)) Event("multiplayer screen: the title opened while the page was %s", s.seen ? "still open" : "not there yet");
}
inline void MscShut(BYTE* control) {
    if (Rd<BYTE>(control, 0x9F)) return;
    Set(control, 0x38, static_cast<BYTE>(0xFF));
    Call<void>(kMscLeave, control);
}
inline int MscPlace(BYTE* list) { return list ? reinterpret_cast<int (*)(BYTE*)>(Rd<void*>(Rd<BYTE*>(list, 0), 0xC8))(list) : -1; }
inline BYTE* MscThere(BYTE* parent, uint32_t number, int index = 0) { return parent ? Call<BYTE*>(kMscFind, parent, &number, index) : nullptr; }
inline char MscIs(BYTE* parent, uint32_t number) {
    const BYTE* const node = MscThere(parent, number);
    return !node || Rd<int>(node, 0x30) != 1 ? '-' : Rd<BYTE>(node, 0x20) ? '1' : '0';
}
inline void MscStands(MscState& s, BYTE* page) {
    BYTE *const control = Rd<BYTE*>(page, 0xD0), *const root = s.data + 0x28, *const config = Rd<BYTE*>(s.data, 0xF0), *const list = Call<BYTE*>(kMscListNow, page);
    const int tab = Rd<BYTE>(control, 0x38), place = MscPlace(list), n = place < 0 ? 0 : place;
    BYTE *const pane = MscThere(config, 0x2E6D4D60, tab), *const line = MscThere(pane, 0x1232950C, n), *const words = MscThere(line, 0x00E1229D);
    BYTE* e = list && n < Call<int>(kMscLines, list) ? Call<BYTE*>(kMscLineAt, list, n) : nullptr;
    int parts = 0, hidden = 0, at = 0;
    uint32_t kind = 0;
    uint64_t id = 0;
    for (; e && e != page && parts < 64 && !IsA(e, kMscLayerTag); e = Rd<BYTE*>(e, 0x30), ++parts) {
        bool plain = false;
        for (const uint32_t table : kMscPlainTags) plain = plain || IsA(e, table);
        if (plain || Rd<BYTE>(e, 0xC0)) continue;
        if (hidden++) continue;
        const BYTE* const from = Rd<const BYTE*>(e, 0x58);
        at = parts, kind = from ? static_cast<uint32_t>(Rd<const BYTE*>(from, 0) - g_echo.base) : 0, id = from ? IdOf(from).lo : 0;
    }
    _snprintf_s(s.stands, _TRUNCATE, "the page %c, name of the tab %c, tab help %c, PC %c, hide key %c; tab %d, line %d there %c, usable %c, letters %d; parts above it %d, not shown %d (%d up: kind %X, %llX)",
                MscIs(root, 0x677BA1C2), MscIs(config, 0x637F56BB), MscIs(config, 0x4B797587), MscIs(root, 0x10E3DB42), MscIs(pane, 0x57F15F09), tab, n, MscIs(line, 0x27E7C41D), MscIs(line, 0x6AFFC61C),
                words && Rd<int>(words, 0x30) == 4 ? static_cast<int>(strlen(Rd<const char*>(words, 0x38))) : -1, parts, hidden, at, kind, id);
    Event("multiplayer screen: a second after it opened (1 yes, 0 no, - never written): %s; Restore keys kept out %ld", s.stands, s.keys_out);
}
inline void MscKeysNow() {
    BYTE* const manager = Rd<BYTE*>(g_echo.base, kMenuManager);
    if (BYTE* const layers = manager ? Rd<BYTE*>(manager, 0xA0) : nullptr) Call<void>(kMscKeysAgain, layers);
}

inline void MscPress(MscState& s, BYTE* page) {
    BYTE* const control = Rd<BYTE*>(page, 0xD0);
    const int tab = Rd<BYTE>(control, 0x38), n = MscPlace(Call<BYTE*>(kMscListNow, page));
    uint32_t id = 0;
    bool good = false;
    if (tab < s.now->tabs)
        MscLocked(s, [&] {
            const MscList& l = s.list[tab];
            good = n >= 0 && n < l.count && l.row[n].kind == MscKind::Line && !l.row[n].grey && !l.lost[n] && (!l.since[n] || Now() - l.since[n] > g_echo.freq * 3 / 10);
            if (good) id = l.row[n].id;
        });
    if (!good) return Call<void>(kMscNothing, page);
    ++s.presses;
    if (s.now->pressed(tab, id)) MscShut(control);
}
inline void MscTick(MscState& s, BYTE* page) {
    BYTE* const control = Rd<BYTE*>(page, 0xD0);
    const int tab = Rd<BYTE>(control, 0x38);
    if (tab == 0xFF || Rd<BYTE>(control, 0x9F)) return;
    if (const LONG hold = s.hold_tab; hold >= 0 && tab != hold && Rd<BYTE*>(page, 0xD8)) return Call<void>(kMscToTab, Rd<BYTE*>(page, 0xD8), static_cast<int>(hold), 0);
    if (tab >= s.now->tabs) {
        BYTE* const box = Rd<BYTE*>(page, 0xD8);
        if (box && s.tabs_back < 1000) Call<void>(kMscToTab, box, 0, 0), ++s.tabs_back;
        return;
    }
    const int many = s.list[tab].count;
    BYTE* const list = Call<BYTE*>(kMscListNow, page);
    if (!list || !many) return;
    if (!(s.ticks++ % 64)) s.made = Call<int>(kMscLines, list), s.wanted = many;
    if (s.light_to >= 0 && Call<int>(kMscLines, list) == many) {
        BYTE* const to = Call<BYTE*>(kMscLineAt, list, s.light_to < many ? s.light_to : many - 1);
        s.light_to = -1;
        if (to) Call<int>(kSelectItem, list, to, 0), ++s.light_moved;
        return;
    }
    if (MscPlace(list) < many) return;
    if (BYTE* const last = Call<BYTE*>(kMscLineAt, list, many - 1)) Call<int>(kSelectItem, list, last, 0), ++s.light_moved;
}

using MscGame = uint64_t (*)(BYTE*, uint64_t, uint64_t, uint64_t);
inline uint64_t MscWritesHook(BYTE* data, uint64_t a, uint64_t b, uint64_t c) {
    MscState& s = g_msc;
    BYTE* const control = s.control;
    const bool ours = MscOurs() && MscMine(s, control) && Rd<BYTE*>(control, 0x68) && !Rd<BYTE>(control, 0x9F);
    if (ours) Set(control, 0x34, -1), Set(data, 0xD8, static_cast<BYTE>(0));
    MscPictureOut(data);
    const uint64_t r = reinterpret_cast<MscGame>(s.writer)(data, a, b, c);
    if (ours) Guarded(&s.dead, "the Multiplayer screen", [&] { MscCame(s), s.data = data, MscWrite(s, data, control), Set(control, 0x34, -1); });
    if (ours) MscOurs();
    return r;
}
inline uint64_t MscClosesHook(BYTE* control, uint64_t a, uint64_t b, uint64_t c) {
    const uint64_t r = reinterpret_cast<MscGame>(g_msc.closer)(control, a, b, c);
    if (control == g_msc.control) MscEnd(g_msc, "the page");
    return r;
}
inline uint64_t MscOpensHook(BYTE* page, uint64_t a, uint64_t b, uint64_t c) {
    MscState& s = g_msc;
    const uint64_t r = reinterpret_cast<MscGame>(s.opener)(page, a, b, c);
    const BYTE* const control = Rd<const BYTE*>(page, 0xD0);
    if (!control) return r;
    const bool ours = MscOurs() && MscMine(s, control);
    if (ours) MscCame(s), Event("multiplayer screen: open%s", s.paused ? " from the pause menu" : "");
    MscHeadingNow(s, page, ours);
    MlnOpened(page, ours);
    if (Rd<BYTE>(control, 0x2C) == 1) MscLook(s, page);
    return r;
}
inline uint64_t MscTicksHook(BYTE* page, uint64_t a, uint64_t b, uint64_t c) {
    MscState& s = g_msc;
    const uint64_t r = reinterpret_cast<MscGame>(s.ticker)(page, a, b, c);
    if (MscOurs()) Guarded(&s.dead, "the Multiplayer screen", [&] { MscTick(s, page); });
    else if (s.headed) MscHeadingNow(s, page, false);
    MlnStep(s, page);
    if (s.ours && s.came && s.data && Now() - s.came > g_echo.freq) s.came = 0, Guarded(&s.stands_dead, "the look at the Multiplayer screen", [&] { MscStands(s, page); });
    if (!s.ours && s.page && InterlockedExchange(&s.keys_out, 0)) Guarded(&s.keys_dead, "the keys of Options", [] { MscKeysNow(); });
    return r;
}
inline uint64_t MscTitleTicksHook(BYTE* title, uint64_t a, uint64_t b, uint64_t c) {
    MscState& s = g_msc;
    const uint64_t r = reinterpret_cast<MscGame>(s.title_ticker)(title, a, b, c);
    SavePageTick(title);
    if (s.opens_at >= 0 && !s.page && s.on && !s.dead && SavePageIdle() && !MscBusy()) MscOpen(title, static_cast<int>(InterlockedExchange(&s.opens_at, -1)));
    if (s.say && !s.page && g_mp.ready && !g_mp.dead && InterlockedExchange(&s.say, 0)) Guarded(&g_mp.dead, "the Multiplayer button", [&] { MpSay(g_mp); });
    return r;
}
inline const BYTE* MscSettingHook(BYTE* control, uint64_t tab, uint64_t line, uint64_t whole) {
    static const BYTE bar[16] = {0xFF, 0xFF};
    if (MscOurs()) return bar;
    const BYTE* const r = reinterpret_cast<const BYTE* (*)(BYTE*, uint64_t, uint64_t, uint64_t)>(g_msc_hook[0].call_original)(control, tab, line, whole);
    return r || !g_msc.page ? r : bar;
}
template <int kHook, class F> inline uint64_t MscPressed(BYTE* page, uint64_t a, uint64_t b, uint64_t c, uint64_t answer, F&& f) {
    if (!MscOurs()) return reinterpret_cast<MscGame>(g_msc_hook[kHook].call_original)(page, a, b, c);
    Guarded(&g_msc.dead, "the Multiplayer screen", [&] { f(); });
    return answer;
}
inline uint64_t MscAcceptHook(BYTE* page, uint64_t a, uint64_t b, uint64_t c) { return MscPressed<1>(page, a, b, c, 0, [&] { MscPress(g_msc, page); }); }
inline uint64_t MscCancelHook(BYTE* page, uint64_t a, uint64_t b, uint64_t c) { return MscPressed<2>(page, a, b, c, 0, [&] {
    if (!g_msc.now || !g_msc.now->back || !g_msc.now->back()) MscShut(Rd<BYTE*>(page, 0xD0));
}); }
inline uint64_t MscSidewaysHook(BYTE* page, uint64_t a, uint64_t b, uint64_t c) {
    return MscPressed<3>(page, a, b, c, 1, [] {
        BYTE* const manager = Rd<BYTE*>(g_echo.base, kMenuManager);
        BYTE* const sounds = manager ? Rd<BYTE*>(manager, 0xD0) : nullptr;
        if (sounds) Set(sounds, 0x40, static_cast<uint64_t>(0)), Set(sounds, 0x48, true);
    });
}
template <int kHook> inline uint64_t MscNoHook(BYTE* page, uint64_t a, uint64_t b, uint64_t c) {
    return MscPressed<kHook>(page, a, b, c, 0, [] {});
}

inline bool PauseLinePressed(BYTE* menu);
inline uint64_t MscPauseLoadHook(BYTE* menu, uint64_t a, uint64_t b, uint64_t c) { return PauseLinePressed(menu) ? 0 : reinterpret_cast<MscGame>(g_msc_hook[8].call_original)(menu, a, b, c); }

inline uint64_t MscKeyHook(BYTE* legend, uint64_t element, uint64_t key, uint64_t on) {
    MscState& s = g_msc;
    const int f = s.ours && !s.dead && key ? Rd<int>(reinterpret_cast<const BYTE*>(key), 0x60) : 0;
    if (f == kMscRestoreAll || f == kMscRestoreOne) return InterlockedIncrement(&s.keys_out), 0;
    return reinterpret_cast<MscGame>(g_msc_hook[11].call_original)(legend, element, key, on);
}

template <int kHook> inline uint64_t MscOptionsHook(BYTE* menu, uint64_t a, uint64_t b, uint64_t c) {
    MscState& s = g_msc;
    if (!s.asks && s.ours && !s.seen) MscEnd(s, "Options was pressed");
    return reinterpret_cast<MscGame>(g_msc_hook[kHook].call_original)(menu, a, b, c);
}

struct MscSlot { uint32_t at, game; uint64_t MscState::*original; uint64_t (*hook)(BYTE*, uint64_t, uint64_t, uint64_t); };
constexpr MscSlot kMscSlots[] = {{kMscData + 0x28, kMscWrites, &MscState::writer, &MscWritesHook}, {kMscControl + 0x30, kMscCloses, &MscState::closer, &MscClosesHook},
                                 {kMscPage + 0x98, kMscOpens, &MscState::opener, &MscOpensHook}, {kMscPage + 0xA0, kMscTicks, &MscState::ticker, &MscTicksHook},
                                 {kTitleTable + 0xA0, kMscTitleTicks, &MscState::title_ticker, &MscTitleTicksHook}};
struct MscKnown { uint32_t at; BYTE n, bytes[8]; };
constexpr MscKnown kMscKnown[] = {
    {0x16046C0, 8, {0x48, 0x89, 0x5C, 0x24, 0x08, 0x48, 0x89, 0x6C}}, {0x160E830, 8, {0x48, 0x89, 0x5C, 0x24, 0x10, 0x48, 0x89, 0x6C}},
    {0x160EBA0, 8, {0x48, 0x89, 0x5C, 0x24, 0x08, 0x48, 0x89, 0x74}}, {0x160F420, 8, {0x48, 0x89, 0x5C, 0x24, 0x10, 0x44, 0x88, 0x44}},
    {0x160FAF0, 8, {0x48, 0x89, 0x5C, 0x24, 0x08, 0x57, 0x48, 0x83}}, {0x160F860, 8, {0x40, 0x53, 0x48, 0x83, 0xEC, 0x30, 0x48, 0x8B}},
    {0x160F070, 8, {0x48, 0x89, 0x5C, 0x24, 0x10, 0x57, 0x48, 0x83}}, {0x160E790, 8, {0x48, 0x89, 0x5C, 0x24, 0x08, 0x57, 0x48, 0x83}},
    {kMscPauseLoad, 8, {0x48, 0x89, 0x5C, 0x24, 0x18, 0x48, 0x89, 0x6C}},
    {kMscPauseOptions, 8, {0x48, 0x89, 0x5C, 0x24, 0x10, 0x48, 0x89, 0x6C}}, {kMscOptions, 8, {0x40, 0x53, 0x48, 0x83, 0xEC, 0x60, 0x48, 0x8B}},
    {kMscKeyIn, 8, {0x44, 0x88, 0x4C, 0x24, 0x20, 0x48, 0x89, 0x4C}},
    {0x22EF378, 6, {0x49, 0x8B, 0xF8, 0x4C, 0x8B, 0xEA}}, {0x88BA60, 4, {0x8B, 0x41, 0x60, 0xC3}},
    {kMscKeysAgain, 8, {0x41, 0x55, 0xB8, 0x50, 0x20, 0x00, 0x00, 0xE8}}, {kMscFind, 8, {0x48, 0x89, 0x5C, 0x24, 0x08, 0x48, 0x89, 0x7C}}, {0x2304510, 6, {0x3A, 0x91, 0xC0, 0x00, 0x00, 0x00}},
    {kMscToTab, 8, {0x48, 0x89, 0x5C, 0x24, 0x08, 0x48, 0x89, 0x6C}},
    {0x14D7225, 3, {0x38, 0x58, 0x2A}}, {0x14D722E, 4, {0x0F, 0xB6, 0x40, 0x2B}},
    {kMscLeave, 8, {0x48, 0x8B, 0xC4, 0x48, 0x89, 0x48, 0x08, 0x41}},
    {kMscNothing, 8, {0x48, 0x89, 0x5C, 0x24, 0x08, 0x57, 0x48, 0x83}}, {kMscListNow, 8, {0x40, 0x53, 0x48, 0x83, 0xEC, 0x20, 0x48, 0x8B}},
    {kMscNode, 8, {0x48, 0x89, 0x54, 0x24, 0x10, 0x55, 0x56, 0x41}}, {kMscDrop, 8, {0x48, 0x89, 0x5C, 0x24, 0x08, 0x55, 0x56, 0x57}},
    {kMscSetYes, 8, {0x40, 0x55, 0x56, 0x57, 0x48, 0x83, 0xEC, 0x40}}, {kMscSetText, 8, {0x48, 0x89, 0x54, 0x24, 0x10, 0x55, 0x57, 0x41}},
    {kMscNoText, 8, {0x48, 0x89, 0x5C, 0x24, 0x08, 0x57, 0x48, 0x83}}, {kMscLineAt, 8, {0x48, 0x89, 0x5C, 0x24, 0x08, 0x48, 0x89, 0x6C}},
    {kMscLines, 8, {0x48, 0x89, 0x5C, 0x24, 0x18, 0x48, 0x89, 0x6C}}, {kMscFindPage, 8, {0x48, 0x89, 0x5C, 0x24, 0x08, 0x48, 0x89, 0x7C}},
    {0x1602750, 7, {0xC7, 0x41, 0x30, 0xFF, 0xFF, 0xFF, 0xFF}}, {0x1602757, 7, {0xC7, 0x41, 0x34, 0x00, 0x00, 0x00, 0x00}},
    {0x1602B14, 4, {0x0F, 0xB6, 0x53, 0x2C}}, {0x1602B6D, 4, {0x0F, 0xB6, 0x43, 0x38}},
    {0x160A2F3, 7, {0x49, 0x8B, 0x95, 0xF0, 0x00, 0x00, 0x00}}, {0x160E884, 7, {0x48, 0x8B, 0x8F, 0xD8, 0x00, 0x00, 0x00}},
    {0x149F265, 7, {0x48, 0x8B, 0x89, 0xB8, 0x19, 0x00, 0x00}}, {0x14A64C7, 7, {0x80, 0xBB, 0x36, 0x01, 0x00, 0x00, 0x00}},
    {0x14A64D4, 7, {0x80, 0xBB, 0x22, 0x01, 0x00, 0x00, 0x00}}, {0x14A64E1, 7, {0x80, 0xBB, 0x23, 0x01, 0x00, 0x00, 0x00}},
    {0x14A64EE, 4, {0x83, 0x7B, 0x7C, 0x00}}, {0x14A64F8, 7, {0x83, 0xBB, 0x88, 0x00, 0x00, 0x00, 0x00}},
    {0x160E8C1, 6, {0xFF, 0x90, 0xC8, 0x00, 0x00, 0x00}},
};
inline void PrepareScreen(size_t image_size) {
    MscState& s = g_msc;
    BYTE* const b = g_echo.base;
    s.ready = false;
    for (const MscKnown& k : kMscKnown)
        if (memcmp(b + k.at, k.bytes, k.n)) return Event("multiplayer screen: the game's code differs at %X: the old lines stay", k.at);
    for (const MscSlot& p : kMscSlots)
        if (Rd<BYTE*>(b, p.at) != b + p.game) return Event("multiplayer screen: the game's table differs at %X: the old lines stay", p.at);
    NearPage& page = g_msc_page;
    if (!page.mem && !page.Allocate(b, image_size)) return Event("multiplayer screen: no memory near the game: the old lines stay");
    const struct { uint32_t at; const void* hook; size_t stolen; } hooks[] = {
        {0x16046C0, reinterpret_cast<const void*>(&MscSettingHook), 5}, {0x160E830, reinterpret_cast<const void*>(&MscAcceptHook), 5}, {0x160EBA0, reinterpret_cast<const void*>(&MscCancelHook), 5},
        {0x160F420, reinterpret_cast<const void*>(&MscSidewaysHook), 5}, {0x160FAF0, reinterpret_cast<const void*>(&MscNoHook<4>), 5}, {0x160F860, reinterpret_cast<const void*>(&MscNoHook<5>), 6},
        {0x160F070, reinterpret_cast<const void*>(&MscNoHook<6>), 5}, {0x160E790, reinterpret_cast<const void*>(&MscNoHook<7>), 5}, {kMscPauseLoad, reinterpret_cast<const void*>(&MscPauseLoadHook), 5},
        {kMscPauseOptions, reinterpret_cast<const void*>(&MscOptionsHook<9>), 5}, {kMscOptions, reinterpret_cast<const void*>(&MscOptionsHook<10>), 6},
        {kMscKeyIn, reinterpret_cast<const void*>(&MscKeyHook), 5}};
    static_assert(ARRAYSIZE(hooks) == ARRAYSIZE(g_msc_hook), "one for each");
    for (int i = 0; i < static_cast<int>(ARRAYSIZE(hooks)); ++i)
        if (!g_msc_hook[i].Prepare(page, b + hooks[i].at, hooks[i].hook, hooks[i].stolen)) return Event("multiplayer screen: no room for its hooks: the old lines stay");
    PrepareSavePage(page);
    s.ready = page.Seal();
    MlnPrepare();
}
inline void CloseScreen() {
    MscState& s = g_msc;
    for (const MscSlot& p : kMscSlots)
        if (s.*p.original) Write8(g_echo.base + p.at, s.*p.original);
    for (Detour& d : g_msc_hook) d.Disable();
    SavePageOn(false);
    s.on = false;
}
inline void OpenScreen() {
    MscState& s = g_msc;
    if (!s.ready || !g_mp.on) return;
    bool in = true;
    for (Detour& d : g_msc_hook) in = in && d.Enable();
    for (const MscSlot& p : kMscSlots) {
        s.*p.original = Rd<uint64_t>(g_echo.base, p.at);
        in = in && Write8(g_echo.base + p.at, reinterpret_cast<uint64_t>(p.hook));
    }
    if (!in) return CloseScreen(), Event("multiplayer screen: its hooks could not be put in: the old lines stay");
    SavePageOn(true);
    s.on = true;
}

}
