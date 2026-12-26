#pragma once

namespace ds2coop {

constexpr uint32_t kListTable = 0x32F3438, kMakeElement = 0x2363E70, kShowElement = 0x2304500, kPutText = 0x158CEF0, kSelectItem = 0x22ED730, kMenuManager = 0x62473F8;
constexpr uint32_t kLineTable = 0x340B658, kTextTable = 0x3400268, kPressTable = 0x34006A0, kDoesTable = 0x3407DF0, kWordTable = 0x34004A8, kYesNoTable = 0x34006F8;
constexpr uint64_t kTitleList = 0x8547862827235008, kNewGameLine = 0xB5490C70B11DC4FC, kLoadGameLine = 0xC84695E902AB854A;
constexpr int kGameLines = 10, kOurLines = 7;

enum class MpPage { Main, Multiplayer, Lan };
struct MpLine {
    MpPage on;
    const char* word;
    void (*press)(BYTE*);
    bool grey;
};
void MpOpen(BYTE*);
void MpLan(BYTE*);
void MpOnline(BYTE*);
void MpBack(BYTE*);
void MpHost(BYTE*);
void MpJoin(BYTE*);
enum { kMpOpen, kMpLan, kMpOnline, kMpBackA, kMpHost, kMpJoin, kMpBackB };
constexpr MpLine kMpLines[kOurLines] = {{MpPage::Main, "Multiplayer", &MpOpen, false},       {MpPage::Multiplayer, "LAN", &MpLan, false}, {MpPage::Multiplayer, "Online", &MpOnline, true},
                                        {MpPage::Multiplayer, "Back", &MpBack, false},       {MpPage::Lan, "Host", &MpHost, false},       {MpPage::Lan, "Join", &MpJoin, false},
                                        {MpPage::Lan, "Back", &MpBack, false}};
constexpr char kMpHosts[] = "Multiplayer: Host", kMpJoins[] = "Multiplayer: Join";

struct MpMade {
    BYTE *like = nullptr, *line[kOurLines] = {}, *text[kOurLines] = {}, *word = nullptr;
    BYTE* all[kGameLines + kOurLines] = {};
};
struct MpState {
    bool on = false, ready = false, was[kGameLines] = {};
    volatile LONG dead = 0;
    MpPage page = MpPage::Main;
    BYTE *list = nullptr, *line[kOurLines] = {}, *text = nullptr, *game[kGameLines] = {};
    BYTE* words[3] = {};
    MpMade made[16];
    int mades = 0, builds = 0;
};
inline MpState g_mp;

template <class T> inline void Set(BYTE* at, size_t offset, T value) { memcpy(at + offset, &value, sizeof(value)); }
inline int CountAt(const BYTE* o, int at) { return Rd<int>(o, at); }
inline BYTE** ListAt(const BYTE* o, int at) { return Rd<BYTE**>(o, at + 8); }
inline bool IsA(const BYTE* o, uint32_t table) { return o && Rd<const BYTE*>(o, 0) == g_echo.base + table; }

struct MpRoom {
    BYTE* at;
    size_t left;
    uint64_t next = 0x44533243u;
    BYTE* Take(size_t n) {
        n = (n + 15) & ~static_cast<size_t>(15);
        if (n > left) return nullptr;
        BYTE* const p = at;
        return at += n, left -= n, p;
    }
    BYTE* Named(BYTE* o) {
        if (o) Set(o, 8, (Rd<int>(o, 8) & ~kUserBits) | kManyUsers), Set(o, 0x10, Rd<uint64_t>(o, 0x10) ^ (++next << 20));
        return o;
    }
    BYTE* Copy(const BYTE* from) {
        const int n = SizeOf(DescriptionOf(from));
        BYTE* const o = Take(static_cast<size_t>(n));
        if (o) memcpy(o, from, static_cast<size_t>(n));
        return Named(o);
    }
    BYTE* Make(uint32_t table) {
        BYTE* const o = Take(0x28);
        if (o) Set(o, 0, g_echo.base + table);
        return Named(o);
    }
    bool CopyList(BYTE* o, int offset, int more) {
        const int n = CountAt(o, offset);
        BYTE** const from = ListAt(o, offset);
        BYTE** const to = reinterpret_cast<BYTE**>(Take(static_cast<size_t>(n + more) * 8));
        if (!to) return false;
        for (int i = 0; i < n; ++i)
            if (!(to[i] = Copy(from[i]))) return false;
        return Set(o, static_cast<size_t>(offset) + 8, to), Set(o, static_cast<size_t>(offset) + 4, n + more), true;
    }
};
inline BYTE* MpText(const char* text) {
    BYTE* s = g_echo.base + kNoText;
    return Call<void>(kSetText, &s, text, static_cast<int>(strlen(text))), s;
}
inline bool MpAims(MpRoom& room, BYTE* press, void (*what)(BYTE*)) {
    if (!room.CopyList(press, 0x38, 0)) return false;
    BYTE* const does = ListAt(press, 0x38)[0];
    BYTE* const record = room.Take(0x60);
    if (!record) return false;
    memcpy(record, Rd<BYTE*>(does, 0x30), 0x60), Set(record, 0x30, what), Set(does, 0x30, record);
    return true;
}
inline const char* MpDiffers(const BYTE* list) {
    if (CountAt(list, 0x210) != kGameLines) return "it has not ten lines";
    BYTE** const line = ListAt(list, 0x210);
    for (int i = 0; i < kGameLines; ++i)
        if (!IsA(line[i], kLineTable)) return "one of its lines is of another kind";
    const BYTE* const g = line[1];
    if (IdOf(g).lo != kNewGameLine || IdOf(line[2]).lo != kLoadGameLine) return "its lines stand in another order";
    if (CountAt(g, 0x210) != 2 || !ListAt(g, 0x210)[0] || !IsA(ListAt(g, 0x210)[1], kTextTable) || !Rd<BYTE*>(ListAt(g, 0x210)[1], 0x210)) return "New Game is built in another way";
    if (CountAt(g, 0x188) != 3 || CountAt(g, 0x198) != 2 || Rd<BYTE*>(g, 0x48)) return "New Game has other presses";
    for (int i = 0; i < 3; ++i) {
        const BYTE* const press = ListAt(g, 0x188)[i];
        if (!IsA(press, kPressTable) || CountAt(press, 0x38) != 1 || !IsA(ListAt(press, 0x38)[0], kDoesTable)) return "a press of New Game is of another kind";
        const BYTE* const record = Rd<const BYTE*>(ListAt(press, 0x38)[0], 0x30);
        if (!record) return "a press of New Game has no function yet";
        if (i != 1 && (Rd<BYTE*>(record, 0x30) != g_echo.base + kTitleLines[1] || Rd<int>(record, 0x50) != 2)) return "New Game's function is another one";
    }
    return nullptr;
}
inline MpMade* MpBuild(MpState& s, const BYTE* list) {
    BYTE** const game = ListAt(list, 0x210);
    for (int i = 0; i < s.mades; ++i)
        if (s.made[i].like == game[1]) return &s.made[i];
    if (s.mades == ARRAYSIZE(s.made)) return nullptr;
    constexpr size_t kRoom = 0x10000;
    MpRoom room = {static_cast<BYTE*>(VirtualAlloc(nullptr, kRoom, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE)), kRoom};
    if (!room.at) return nullptr;
    room.next += static_cast<uint64_t>(++s.builds) << 8;
    MpMade& m = s.made[s.mades] = {};
    if (!s.words[0]) s.words[0] = MpText(kMpLines[0].word), s.words[1] = MpText(kMpHosts), s.words[2] = MpText(kMpJoins);
    for (int i = 0; i < kOurLines; ++i) {
        const MpLine& what = kMpLines[i];
        BYTE* const o = m.line[i] = room.Copy(game[1]);
        if (!o || !room.CopyList(o, 0x210, 0) || !room.CopyList(o, 0x188, 1) || !room.CopyList(o, 0x198, 0)) return nullptr;
        m.text[i] = ListAt(o, 0x210)[1];
        BYTE* const word = room.Make(kWordTable);
        if (!word) return nullptr;
        Set(word, 0x20, i ? MpText(what.word) : s.words[0]), Set(m.text[i], 0x210, word);
        if (!i) m.word = word;
        BYTE** const press = ListAt(o, 0x188);
        if (what.on != MpPage::Main) {
            BYTE* const hidden = room.Make(kYesNoTable);
            if (!hidden || !(press[3] = room.Copy(press[0]))) return nullptr;
            Set(o, 0x48, hidden);
            Set(o, 0x188, 4), Set(press[3], 0x60, 48);
            if (!MpAims(room, press[3], &MpBack)) return nullptr;
        } else {
            Set(o, 0x18C, 3);
        }
        if (what.grey) {
            BYTE* const grey = room.Make(kYesNoTable);
            if (!grey) return nullptr;
            Set(grey, 0x20, true), Set(o, 0x50, grey);
        }
        if (!MpAims(room, press[0], what.press) || !MpAims(room, press[2], what.press)) return nullptr;
    }
    int n = 0;
    for (int i = 0; i < kGameLines; ++i) {
        m.all[n++] = game[i];
        if (i == 2) m.all[n++] = m.line[0];
    }
    for (int i = 1; i < kOurLines; ++i) m.all[n++] = m.line[i];
    m.like = game[1];
    InterlockedIncrement(reinterpret_cast<volatile LONG*>(m.like + 8));
    return ++s.mades, &m;
}
inline bool MpFind(MpState& s, const MpMade& m, BYTE* list, const BYTE* from) {
    s.list = nullptr, s.text = nullptr;
    if (!list || Rd<const BYTE*>(list, 0x58) != from || CountAt(list, 0x20) != kGameLines + kOurLines) return false;
    BYTE** const child = Rd<BYTE**>(list, 0x28);
    int ours = 0, games = 0;
    for (int i = 0; i < kGameLines + kOurLines; ++i) {
        const BYTE* const d = child[i] ? Rd<const BYTE*>(child[i], 0x58) : nullptr;
        if (!d) return false;
        int k = 0;
        while (k < kOurLines && m.line[k] != d) ++k;
        if (k < kOurLines) s.line[k] = child[i], ++ours;
        else if (games < kGameLines) s.game[games++] = child[i];
    }
    if (ours != kOurLines || games != kGameLines) return false;
    for (int i = 0; i < CountAt(s.line[0], 0x20); ++i)
        if (Rd<const BYTE*>(Rd<BYTE**>(s.line[0], 0x28)[i], 0x58) == m.text[0]) s.text = Rd<BYTE**>(s.line[0], 0x28)[i];
    return s.text && (s.list = list) != nullptr;
}
inline BYTE* MpWord(MpState& s) {
    BYTE* const word = s.words[g_lan.wants == PairRole::Host ? 1 : g_lan.wants == PairRole::Join ? 2 : 0];
    for (int i = 0; i < s.mades; ++i) Set(s.made[i].word, 0x20, word);
    return word;
}
using MakeElement = BYTE* (*)(BYTE*, uint64_t, uint64_t, uint64_t);
inline BYTE* MpMakeHook(BYTE* from, uint64_t owner, uint64_t c, uint64_t d) {
    const MakeElement make = reinterpret_cast<MakeElement>(g_echo.base + kMakeElement);
    MpState& s = g_mp;
    if (s.dead || !s.on || IdOf(from).lo != kTitleList) return make(from, owner, c, d);
    MpMade* m = nullptr;
    const char* differs = nullptr;
    Guarded(&s.dead, "the Multiplayer button", [&] {
        differs = MpDiffers(from);
        if (!differs && !(m = MpBuild(s, from))) differs = "no room for our lines";
    });
    s.ready = false, s.page = MpPage::Main;
    if (m) MpWord(s);
    if (!m) {
        g_lan.button = false;
        return Event("multiplayer: no button in the title menu: %s", differs ? differs : "an error"), make(from, owner, c, d);
    }
    BYTE* const kept = Rd<BYTE*>(from, 0x218);
    const uint64_t many = Rd<uint64_t>(from, 0x210);
    Set(from, 0x218, m->all), Set(from, 0x210, static_cast<uint64_t>(kGameLines + kOurLines) << 32 | (kGameLines + kOurLines));
    BYTE* const list = make(from, owner, c, d);
    Set(from, 0x210, many), Set(from, 0x218, kept);
    Guarded(&s.dead, "the Multiplayer button", [&] { s.ready = MpFind(s, *m, list, from); });
    Event("multiplayer: the button is in the title menu%s", s.ready ? "" : ", but its lines were not found again: it does nothing");
    return list;
}

inline void MpShowPage(MpState& s, MpPage page, int first) {
    if (page == s.page) return;
    const auto show = [&](BYTE* line, bool yes) { Call<void>(kShowElement, line, yes); };
    if (s.page == MpPage::Main)
        for (int i = 0; i < kGameLines; ++i) s.was[i] = Rd<BYTE>(s.game[i], 0xC0) != 0;
    for (int i = 0; i < kOurLines; ++i)
        if (kMpLines[i].on == page) show(s.line[i], true);
    if (page == MpPage::Main)
        for (int i = 0; i < kGameLines; ++i) show(s.game[i], s.was[i]);
    Call<int>(kSelectItem, s.list, s.line[first], 0);
    for (int i = 0; i < kOurLines; ++i)
        if (kMpLines[i].on != page) show(s.line[i], false);
    if (page != MpPage::Main)
        for (int i = 0; i < kGameLines; ++i) show(s.game[i], false);
    s.page = page;
}
inline void MpSay(MpState& s) {
    const BYTE* const text = MpWord(s);
    Call<void>(kPutText, s.text, &text);
}
template <class F> inline void MpPressed(BYTE* title, F&& f) {
    MpState& s = g_mp;
    InterlockedOr(&g_intro.touched, 1);
    if (g_intro.hold) return void(InterlockedExchange(&g_intro.hold, 2));
    if (!s.ready || s.dead) return;
    Guarded(&s.dead, "the Multiplayer menu", [&] {
        BYTE* const manager = Rd<BYTE*>(g_echo.base, kMenuManager);
        BYTE* const sounds = manager ? Rd<BYTE*>(manager, 0xD0) : nullptr;
        if (sounds && Rd<BYTE*>(title, 0x140)) Set(sounds, 0x40, Rd<BYTE*>(title, 0x140)), Set(sounds, 0x48, true);
        f(s);
    });
}
inline bool MscOpen(BYTE* title);
inline void MscTitleOpened();
constexpr uint32_t kGreyElement = 0x23078B0;
inline void MpGreyOnline(MpState& s) {
    static const BYTE writes[] = {0x88, 0x91, 0xC1, 0x00, 0x00, 0x00, 0x4C, 0x8B, 0xF1};
    if (!g_steam_online || memcmp(g_echo.base + kGreyElement + 0x10, writes, sizeof(writes))) return;
    Call<void>(kGreyElement, s.line[kMpOnline], !OnlineOpens());
}
inline void MpOpen(BYTE* title) { MpPressed(title, [&](MpState& s) { if (!MscOpen(title)) MpGreyOnline(s), MpShowPage(s, MpPage::Multiplayer, kMpLan); }); }
inline void MpLan(BYTE* title) { MpPressed(title, [](MpState& s) { g_lan.online_page = false, MpShowPage(s, MpPage::Lan, kMpHost); }); }
inline void MpOnline(BYTE* title) {
    if (OnlineOpens()) MpPressed(title, [](MpState& s) { g_lan.online_page = true, MpShowPage(s, MpPage::Lan, kMpHost); });
}
inline void MpBack(BYTE* title) {
    MpPressed(title, [](MpState& s) { s.page == MpPage::Lan ? MpShowPage(s, MpPage::Multiplayer, kMpLan) : MpShowPage(s, MpPage::Main, kMpOpen); });
}
inline void MpChoose(BYTE* title, PairRole role) {
    MpPressed(title, [&](MpState& s) {
        OnlineSide();
        g_lan.wants = g_lan.wants == role ? PairRole::Alone : role, g_lan.picked = false, g_lan.nobody = g_lan.nobody && g_lan.wants == PairRole::Alone;
        Event("multiplayer: chosen in the menu: %s", g_lan.wants == PairRole::Host ? "Host" : g_lan.wants == PairRole::Join ? "Join" : "nobody");
        MpSay(s), MpShowPage(s, MpPage::Main, kMpOpen);
    });
}
inline void MpHost(BYTE* title) { MpChoose(title, PairRole::Host); }
inline void MpJoin(BYTE* title) { MpChoose(title, PairRole::Join); }

constexpr uint32_t kTitleStep = 0x14DD7E0;
constexpr int kTitleStepAt = 20;
inline void MpSayLate() {
    MpState& s = g_mp;
    if (s.ready && !s.dead && InterlockedExchange(&g_lan.say, 0)) Guarded(&s.dead, "the Multiplayer button", [&] { MpSay(s); });
}
inline uint64_t TitleStepHook(BYTE* title, uint64_t a, uint64_t b, uint64_t c) {
    const uint64_t r = reinterpret_cast<uint64_t (*)(BYTE*, uint64_t, uint64_t, uint64_t)>(g_echo.base + kTitleStep)(title, a, b, c);
    return MpSayLate(), r;
}
inline void PutTitleStep(bool in) {
    BYTE *const slot = g_echo.base + kTitleTable + kTitleStepAt * 8, *const own = g_echo.base + kTitleStep, *const ours = reinterpret_cast<BYTE*>(&TitleStepHook);
    if (Rd<BYTE*>(slot, 0) == (in ? own : ours)) Write8(slot, reinterpret_cast<uint64_t>(in ? ours : own));
}
inline BYTE* FindTitleList(BYTE* element, int deep = 0) {
    BYTE** const child = element ? Rd<BYTE**>(element, 0x28) : nullptr;
    for (int i = 0; child && i < CountAt(element, 0x20); ++i) {
        const BYTE* const from = child[i] ? Rd<const BYTE*>(child[i], 0x58) : nullptr;
        if (IsA(from, kListTable) && IdOf(from).lo == kTitleList) return child[i];
        if (BYTE* const found = child[i] && deep < 8 ? FindTitleList(child[i], deep + 1) : nullptr) return found;
    }
    return nullptr;
}
inline bool MpTitleOpened(BYTE* title) {
    MscTitleOpened();
    MpState& s = g_mp;
    if (!s.on || s.dead || !s.mades) return false;
    Guarded(&s.dead, "the Multiplayer button", [&] {
        BYTE* const list = FindTitleList(Rd<BYTE*>(title, 0xC8));
        const BYTE* const from = list ? Rd<const BYTE*>(list, 0x58) : nullptr;
        s.ready = false;
        for (int i = 0; from && i < s.mades; ++i)
            if (s.made[i].like == ListAt(from, 0x210)[1]) s.ready = MpFind(s, s.made[i], list, from);
        if (s.ready) MpSay(s);
        Event("multiplayer: title screen open, the button is %s", s.ready ? "ready" : "NOT ready");
    });
    return s.ready && !s.dead;
}

constexpr uint32_t kPauseTable = 0x32C5908, kPauseOpens = 0x14D6380, kPauseSave = 0x14E7120, kPauseLoad = 0x14E7130, kPauseLatest = 0x14E7160, kPauseTitle = 0x14E7150;
constexpr char kDisconnect[] = "Disconnect";

struct PauseState {
    bool on = false, changed = false, looked = false;
    volatile LONG dead = 0;
    uint64_t original = 0;
    BYTE *disconnect = nullptr, *was = nullptr;
    bool save = false, load = false, latest = false;
    int opened = 0, done = 0;
};
inline PauseState g_pause;
inline void PausePlayers(BYTE* menu, BYTE* load, bool together);
struct PauseLines {
    BYTE *save = nullptr, *load = nullptr, *latest = nullptr, *title = nullptr, *text = nullptr;
};
inline uint32_t LineCalls(const BYTE* line) {
    if (!IsA(line, kLineTable)) return 0;
    for (int i = 0; i < CountAt(line, 0x188); ++i) {
        const BYTE* const press = ListAt(line, 0x188)[i];
        if (!IsA(press, kPressTable)) continue;
        for (int k = 0; k < CountAt(press, 0x38); ++k) {
            const BYTE* const does = ListAt(press, 0x38)[k];
            const BYTE* const record = IsA(does, kDoesTable) ? Rd<const BYTE*>(does, 0x30) : nullptr;
            const uint64_t at = record ? Rd<uint64_t>(record, 0x30) - reinterpret_cast<uint64_t>(g_echo.base) : 0;
            if (at == kPauseSave || at == kPauseLoad || at == kPauseLatest || at == kPauseTitle) return static_cast<uint32_t>(at);
        }
    }
    return 0;
}
inline BYTE* TextOf(BYTE* element, int deep = 0) {
    BYTE** const child = Rd<BYTE**>(element, 0x28);
    for (int i = 0; child && i < CountAt(element, 0x20); ++i) {
        if (!child[i]) continue;
        if (IsA(Rd<const BYTE*>(child[i], 0x58), kTextTable)) return child[i];
        if (BYTE* const t = deep < 4 ? TextOf(child[i], deep + 1) : nullptr) return t;
    }
    return nullptr;
}
inline void FindPause(PauseLines& l, BYTE* element, int deep = 0) {
    BYTE** const child = Rd<BYTE**>(element, 0x28);
    for (int i = 0; child && i < CountAt(element, 0x20); ++i) {
        if (!child[i]) continue;
        const uint32_t calls = LineCalls(Rd<const BYTE*>(child[i], 0x58));
        if (calls == kPauseSave) l.save = child[i];
        else if (calls == kPauseLoad) l.load = child[i];
        else if (calls == kPauseLatest) l.latest = child[i];
        else if (calls == kPauseTitle) l.title = child[i], l.text = TextOf(child[i]);
        else if (deep < 6) FindPause(l, child[i], deep + 1);
    }
}
#ifndef DS2COOP_RELEASE
inline void PauseElements(FILE* out, BYTE* element, int deep, int& left) {
    if (!element || deep > 12 || --left < 0) return;
    const BYTE* const from = Rd<const BYTE*>(element, 0x58);
    const char* const says = IsA(from, kTextTable) ? Rd<const char*>(element, 0x128) : nullptr;
    fprintf(out, "%*selement %p, table %X, made from %p%s, shown %d, calls %X%s%.200s%s\n", deep * 2, "", element, static_cast<uint32_t>(Rd<const BYTE*>(element, 0) - g_echo.base), from,
            IsA(from, kTextTable) ? " (text)" : "", Rd<BYTE>(element, 0xC0), LineCalls(from), says ? " = \"" : "", says ? says : "", says ? "\"" : "");
    BYTE** const child = Rd<BYTE**>(element, 0x28);
    for (int i = 0; child && i < CountAt(element, 0x20); ++i) PauseElements(out, child[i], deep + 1, left);
}
inline void PauseLook(BYTE* self) {
    static volatile LONG dead = 0;
    Guarded(&dead, "a look at the pause menu", [&] {
        wchar_t path[MAX_PATH * 2];
        const DWORD n = GetModuleFileNameW(nullptr, path, ARRAYSIZE(path));
        wchar_t* const slash = n && n < ARRAYSIZE(path) - 40 ? wcsrchr(path, L'\\') : nullptr;
        if (!slash) return;
        wcscpy_s(slash + 1, 40, L"ds2coop\\pause-menu.txt");
        FILE* out = nullptr;
        if (_wfopen_s(&out, path, L"w") || !out) return Event("pause menu: pause-menu.txt could not be made");
        int left = 4000;
        TitleState t;
        __try {
            for (const int at : {0xB0, 0xB8, 0xC0, 0xC8}) fprintf(out, "+%X\n", at), PauseElements(out, Rd<BYTE*>(self, at), 1, left);
            fflush(out);
            for (const int at : {0x38, 0x40, 0x48, 0x50})
                if (const BYTE* const resource = Rd<const BYTE*>(self, at)) fprintf(out, "+%X\n", at), WriteTitleLook(t, resource, out);
        } __finally {
            fclose(out);
        }
        Event("pause menu: written to pause-menu.txt, %d elements%s", 4000 - (left < 0 ? 0 : left), left < 0 ? " (cut)" : "");
    });
}
#endif
inline void PauseOpened(PauseState& s, BYTE* self, bool together) {
    ++s.opened;
    if (!together && !s.changed) return;
    PauseLines l;
    BYTE* const list = Rd<BYTE*>(self, 0xB0);
    if (list) FindPause(l, list);
    const auto shows = [](BYTE* line) { return line && Rd<BYTE>(line, 0xC0) != 0; };
    const auto show = [](BYTE* line, bool yes) { if (line) Call<void>(kShowElement, line, yes); };
    const auto put = [&](const BYTE* word) { if (l.text && word) Call<void>(kPutText, l.text, &word); };
    if (together) {
        if (!s.disconnect) s.disconnect = MpText(kDisconnect);
        const char* const now = l.text ? Rd<const char*>(l.text, 0x128) : nullptr;
        if (now && strcmp(now, kDisconnect)) s.was = MpText(now);
        if (!s.changed) s.save = s.load = s.latest = false;
        s.save = s.save || shows(l.save), s.load = s.load || shows(l.load), s.latest = s.latest || shows(l.latest);
        put(s.disconnect), show(l.save, false), show(l.load, false), show(l.latest, false);
        PausePlayers(self, s.load ? l.load : nullptr, true);
        s.changed = true, ++s.done;
    } else {
        PausePlayers(self, l.load, false);
        if (l.text && !strcmp(Rd<const char*>(l.text, 0x128), kDisconnect)) put(s.was);
        if (s.save) show(l.save, true);
        if (s.load) show(l.load, true);
        if (s.latest) show(l.latest, true);
        s.changed = false;
    }
    if (s.looked) return;
    s.looked = true;
    Event("pause menu: Save %s, Load %s, Load Latest %s, return to title %s%s", l.save ? "found" : "NOT FOUND", l.load ? "found" : "NOT FOUND", l.latest ? "found" : "NOT FOUND", l.title ? "found" : "NOT FOUND", l.title && !l.text ? " (but not its word)" : "");
#ifndef DS2COOP_RELEASE
    PauseLook(self);
#endif
}
inline uint64_t PauseOpensHook(BYTE* self, uint64_t a, uint64_t b, uint64_t c) {
    const uint64_t r = reinterpret_cast<uint64_t (*)(BYTE*, uint64_t, uint64_t, uint64_t)>(g_pause.original)(self, a, b, c);
    if (!g_echo.off) Guarded(&g_pause.dead, "the pause menu", [&] { PauseOpened(g_pause, self, SavesOnLeaving()); });
    return r;
}

inline void OpenMultiplayer() {
    static const struct { uint32_t at; BYTE n, bytes[12]; } known[] = {
        {0x2363E88, 6, {0x48, 0x8B, 0xD1, 0x49, 0x8B, 0xCE}},
        {0x2363F02, 7, {0x48, 0x63, 0x00, 0x48, 0x8D, 0x2C, 0xC7}},
        {0x2304510, 6, {0x3A, 0x91, 0xC0, 0x00, 0x00, 0x00}},
        {0x158CF05, 7, {0x48, 0x81, 0xC1, 0x28, 0x01, 0x00, 0x00}},
        {0x22ED751, 6, {0xFF, 0x90, 0xF8, 0x00, 0x00, 0x00}},
        {0x2326335, 4, {0x49, 0x8B, 0x46, 0x30}}, {0x2326342, 4, {0x83, 0x78, 0x50, 0x02}},
        {0x232634B, 4, {0x48, 0x8B, 0x78, 0x30}},
    };
    MpState& s = g_mp;
    BYTE* const b = g_echo.base;
    BYTE* const slot = b + kListTable + 0x30;
    for (const auto& k : known)
        if (memcmp(b + k.at, k.bytes, k.n)) return Event("multiplayer: the game's code differs at %X: no button", k.at);
    if (Rd<BYTE*>(slot, 0) != b + kMakeElement) return Event("multiplayer: the game's code differs: no button");
    s.on = Write8(slot, reinterpret_cast<uint64_t>(&MpMakeHook));
    g_lan.button = s.on;
    if (g_steam_online) PutTitleStep(true);
    static const BYTE keeps[] = {0x48, 0x89, 0xBB, 0xB0, 0x00, 0x00, 0x00};
    BYTE* const pause = b + kPauseTable + kTitleOpensAt * 8;
    if (Rd<BYTE*>(pause, 0) != b + kPauseOpens || memcmp(b + 0x14D63CD, keeps, sizeof(keeps))) return Event("pause menu: the game's code differs, it stays as it is");
    g_pause.original = Rd<uint64_t>(pause, 0);
    g_pause.on = Write8(pause, reinterpret_cast<uint64_t>(&PauseOpensHook));
}
inline void CloseMultiplayer() {
    PutTitleStep(false);
    if (g_pause.on && Write8(g_echo.base + kPauseTable + kTitleOpensAt * 8, g_pause.original)) g_pause.on = false;
    if (g_mp.on && Write8(g_echo.base + kListTable + 0x30, reinterpret_cast<uint64_t>(g_echo.base + kMakeElement))) g_mp.on = g_lan.button = false;
}

}
