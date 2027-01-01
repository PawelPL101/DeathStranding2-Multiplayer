#pragma once

struct MsrNode { uint32_t number, pad; MsrNode* parent; int count, room; MsrNode** child; BYTE value[16]; int kind, pad2; const char* text; int left, pad3; };
static_assert(sizeof(MsrNode) == 0x48, "as 232B3D0 makes it");
static BYTE g_msr_manager[0x1B00], g_msr_control[0x100], g_msr_data[0x120], g_msr_page[0x140], g_msr_settings[16], g_msr_entry[0x18], g_msr_list[0x140], g_msr_lines[40][0x100], g_msr_title[0x160];
static BYTE* g_msr_holder[1];
static MsrNode *g_msr_root, *g_msr_config;
static int g_msr_light, g_msr_real_writes, g_msr_leaves, g_msr_walks, g_msr_takes_over, g_msr_nothing, g_msr_asked_settings, g_msr_questions, g_msr_selects, g_msr_opens, g_msr_real_presses;
static bool g_msr_null_settings, g_msr_never_comes, g_msr_stuck;
static BYTE g_msr_menus[0x140];
static bool g_msr_later;
static int g_msr_asks, g_msr_refused;
static bool MsrTakes() {
    const BYTE* const r = g_msr_menus;
    if (r[0x136] || r[0x122] || r[0x123] || Rd<int>(r, 0x7C) > 0 || Rd<int>(r, 0x88) > 0) return ++g_msr_refused, false;
    ++g_msr_asks;
    if (g_msr_later) g_msr_menus[0x74] = 0x21, g_msr_menus[0x7C] = 1;
    return true;
}

static void* MsrRoom(size_t n) { return calloc(1, n); }
static void MsrGrow(BYTE* a, int room) {
    int n;
    memcpy(&n, a, 4), memcpy(a + 4, &room, 4);
    void** const to = static_cast<void**>(calloc(static_cast<size_t>(room), 8));
    if (n > 1) memcpy(to, Rd<void*>(a, 8), static_cast<size_t>(n - 1) * 8);
    memcpy(a + 8, &to, 8);
}
static void MsrSetText(const BYTE** t, const char* s, int n) {
    MnText(t, s, n);
    const int none = -1;
    memcpy(const_cast<BYTE*>(*t) - 12, &none, 4);
}
static void MsrChanged() {}
static void MsrGone(MsrNode* parent, MsrNode* node, void*) {
    for (int i = 0; i < parent->count; ++i)
        if (parent->child[i] == node) { memmove(parent->child + i, parent->child + i + 1, static_cast<size_t>(parent->count - i - 1) * 8), --parent->count; return; }
}
static MsrNode* MsrFind(MsrNode* n, uint32_t number, int index = 0) {
    for (int i = 0; n && i < n->count; ++i)
        if (n->child[i]->number == number && !index--) return n->child[i];
    return nullptr;
}
static int MsrMany(MsrNode* n, uint32_t number) { int k = 0; while (MsrFind(n, number, k)) ++k; return k; }
static const char* MsrText(MsrNode* n, uint32_t number) { const MsrNode* const t = MsrFind(n, number); return t && t->kind == 4 ? t->text : "(none)"; }
static int MsrYes(MsrNode* n, uint32_t number) { const MsrNode* const t = MsrFind(n, number); return t && t->kind == 1 ? t->value[0] : -1; }
static MsrNode* MsrTabList(int tab) { return MsrFind(g_msr_config, 0x2E6D4D60, tab); }
static MsrNode* MsrLine(int tab, int i) { return MsrFind(MsrTabList(tab), 0x1232950C, i); }
static bool MsrSays(int tab, std::initializer_list<const char*> want) {
    int i = 0;
    for (const char* w : want) {
        MsrNode* const l = MsrLine(tab, i++);
        if (!l || strcmp(MsrText(l, 0x00E1229D), w + (*w == '-' || *w == '=')) || MsrYes(l, 0x43DDC068) != (*w == '=') || MsrYes(l, 0x6AFFC61C) != (*w != '-')) return false;
    }
    return !MsrLine(tab, i);
}

template <class F> static const void* MsrFn(F* f) { return reinterpret_cast<const void*>(f); }
static BYTE g_msr_real_row[10] = {7, 7, 7, 1};
static const BYTE* MsrSetting(BYTE*, uint64_t tab, uint64_t line, uint64_t) { return ++g_msr_asked_settings, tab > 7 || line > 5 || g_msr_null_settings ? nullptr : g_msr_real_row; }
static BYTE g_msr_keys[5][0xD0], g_msr_layers[0xD0], g_msr_legend[0x178];
static int g_msr_in_legend[16], g_msr_legend_n, g_msr_legends;
static uint64_t MsrKeyIn(BYTE* legend, uint64_t element, uint64_t key, uint64_t on) {
    if (legend == g_msr_legend && element && (on & 0xFF) == 1 && g_msr_legend_n < 16) g_msr_in_legend[g_msr_legend_n++] = Rd<int>(reinterpret_cast<BYTE*>(key), 0x60);
    return 0;
}
static bool g_msr_real_light;
static void MsrLegend(BYTE* layers) {
    if (layers != g_msr_layers) return;
    g_msr_legend_n = 0, ++g_msr_legends;
    constexpr int key[] = {48, 54, 57, 50, 50};
    for (int i = 0; i < (g_msr_real_light ? 5 : 1); ++i) {
        memcpy(g_msr_keys[i] + 0x60, &key[i], 4);
        Call<void>(0x22EF350, g_msr_legend, g_msr_lines[0], g_msr_keys[i], static_cast<uint64_t>(1));
    }
}
static bool MsrKey(int f) {
    for (int i = 0; i < g_msr_legend_n; ++i)
        if (g_msr_in_legend[i] == f) return f != 57 || MsrYes(MsrTabList(g_msr_control[0x38]), 0x57F15F09) == 1;
    return false;
}
static bool MsrSeen(int tab, int i) {
    MsrNode* const l = MsrLine(tab, i);
    const bool bar = MsrYes(l, 0x43DDC068) == 1;
    return MsrYes(g_msr_root, 0x677BA1C2) == 1 && l && MsrYes(l, 0x27E7C41D) == 1 && *MsrText(l, 0x00E1229D) && (bar ? MsrYes(l, 0x5D0C8D7B) == 0 : MsrYes(l, 0x43DDC068) == 0 && MsrYes(l, 0x5E7FD374) == 0);
}
static bool MsrAllSeen(int tab) {
    int n = 0;
    while (MsrLine(tab, n) && MsrSeen(tab, n)) ++n;
    return n && !MsrLine(tab, n);
}

static uint64_t MsrWriter(BYTE* data) {
    BYTE* const c = g_msr_control;
    if (!Rd<BYTE*>(c, 0x68) || c[0x9F] || c[0x38] == 0xFF) return 9;
    const int again = Rd<int>(c, 0x30) & ~Rd<int>(c, 0x34);
    const auto yes = [&](MsrNode* parent, uint32_t number, bool is) {
        const BYTE v = is;
        Call<BYTE>(0x68C850, data + 0x20, Call<BYTE*>(0x232B3D0, data + 0x20, parent, &number, 0), &v);
    };
    yes(g_msr_config, 0x637F56BB, c[0x38] != 8 && c[0x38] != 9);
    yes(g_msr_config, 0x78487ACA, true), yes(g_msr_root, 0x10E3DB42, true), yes(g_msr_root, 0x337AB097, false);
    if ((again & 4) || data[0xD8]) yes(g_msr_config, 0x4B797587, true);
    if ((again & 8) || data[0xD8]) yes(g_msr_root, 0x677BA1C2, true);
    if (again || data[0xD8]) {
        ++g_msr_real_writes;
        uint32_t heads = 0x39927D90, lists = 0x2E6D4D60, line = 0x1232950C, word = 0x00E1229D;
        for (int t = 0; t < 8; ++t) Call<BYTE*>(0x232B3D0, data + 0x20, g_msr_config, &heads, t), Call<BYTE*>(0x232B3D0, data + 0x20, g_msr_config, &lists, t), yes(MsrTabList(t), 0x57F15F09, true);
        for (int i = 0; i < 6; ++i) {
            BYTE* const l = Call<BYTE*>(0x232B3D0, data + 0x20, MsrTabList(c[0x38]), &line, i);
            BYTE* const node = Call<BYTE*>(0x232B3D0, data + 0x20, l, &word, 0);
            for (uint32_t is : {0x27E7C41Du, 0x6AFFC61Cu, 0x5E7FD374u, 0x1A462317u, 0x6424E4FDu}) yes(MsrLine(c[0x38], i), is, true);
            for (uint32_t no : {0x43DDC068u, 0x5D0C8D7Bu, 0x6112FB04u}) yes(MsrLine(c[0x38], i), no, false);
            const BYTE* t;
            MsrSetText(&t, "Brightness", 10), Call<BYTE>(0x1489DE0, data + 0x20, node, &t);
        }
        Call<BYTE>(0x232B810, data + 0x20, MsrTabList(c[0x38]), &line, 6);
    }
    const int done = -1;
    return memcpy(c + 0x34, &done, 4), data[0xD8] = 0, 9;
}
static void MsrDraw() { reinterpret_cast<uint64_t (*)(BYTE*, uint64_t, uint64_t, uint64_t)>(Rd<void*>(g_img, kMscData + 0x28))(g_msr_data, 0, 0, 0); }
static uint64_t MsrStep() { return reinterpret_cast<uint64_t (*)(BYTE*, uint64_t, uint64_t, uint64_t)>(Rd<void*>(g_img, kMscPage + 0xA0))(g_msr_page, 0, 0, 0); }
static void MsrFrame() { MsrDraw(), MsrStep(); }
static void MsrRealOpens(BYTE from) {
    BYTE* const c = g_msr_control;
    ++g_msr_opens, c[0x2C] = from, c[0x9F] = 0, c[0x38] = c[0x20] ? c[0x39] : 0, g_msr_light = 0;
    const int none = -1, zero = 0;
    memcpy(c + 0x30, &none, 4), memcpy(c + 0x34, &zero, 4), memcpy(c + 0x60, &zero, 4), Put(c, 0x68, reinterpret_cast<uint64_t>(g_msr_settings));
    g_msr_real_light = true, MsrLegend(g_msr_layers);
    reinterpret_cast<uint64_t (*)(BYTE*, uint64_t, uint64_t, uint64_t)>(Rd<void*>(g_img, kMscPage + 0x98))(g_msr_page, 0, 0, 0);
}
static void MsrOptions(BYTE* title) {
    if (title != g_msr_title) return;
    g_msr_control[0x2C] = 1;
    if (MsrTakes() && !g_msr_never_comes && !g_msr_later) MsrRealOpens(1);
}
static void MsrComes() { g_msr_menus[0x7C] = 0, MsrRealOpens(g_msr_control[0x2C]); }
static void MsrLeave(BYTE* c) {
    ++g_msr_leaves, g_msr_walks += c[0x38] != 0xFF, c[0x9F] = 1;
    if (!g_msr_stuck) reinterpret_cast<uint64_t (*)(BYTE*, uint64_t, uint64_t, uint64_t)>(Rd<void*>(g_img, kMscControl + 0x30))(c, 0, 0, 0);
    if (!g_msr_stuck) g_msr_real_light = false, MsrLegend(g_msr_layers);
}
static uint64_t MsrSame() { return 5; }
static void MsrTakesOver() { ++g_msr_takes_over; }
static void MsrNothing(BYTE* page) { g_msr_nothing += page == g_msr_page, Put(g_mn_sounds, 0x40, 0x2E0), g_mn_sounds[0x48] = 1; }
static int MsrLight(BYTE*) { return g_msr_light; }
static BYTE* MsrListNow(BYTE* page) { return page == g_msr_page && g_msr_control[0x38] < 8 ? g_msr_list : nullptr; }
static int MsrLineCount(BYTE*) { return MsrMany(MsrTabList(g_msr_control[0x38]), 0x1232950C); }
static BYTE* MsrLineAt(BYTE* list, int i) { return i >= 0 && i < MsrLineCount(list) ? g_msr_lines[i] : nullptr; }
static int MsrSelect(BYTE* list, BYTE* line, int again) {
    if (list != g_msr_list) return MnSelect(list, line, again);
    g_msr_light = static_cast<int>((line - g_msr_lines[0]) / 0x100), memcpy(g_msr_control + 0x60, &g_msr_light, 4), MsrLegend(g_msr_layers);
    return ++g_msr_selects, g_msr_light;
}
static int g_msr_to_tab = 0, g_msr_title_ticks = 0, g_msr_pause_opens = 0;
static BYTE g_msr_pause_state[0x40];
static void MsrToTab(BYTE* box, int tab, BYTE last) {
    if (box != Rd<BYTE*>(g_msr_page, 0xD8) || last) return;
    ++g_msr_to_tab, g_msr_control[0x38] = static_cast<BYTE>(tab), g_msr_light = 0;
    const int zero = 0;
    memcpy(g_msr_control + 0x60, &zero, 4);
}
static uint64_t MsrTitleTick(BYTE*) { return ++g_msr_title_ticks, 6; }
static void MsrPauseOptions(BYTE* menu) {
    if (g_msr_pause_state[0x2A]) return void(++g_msr_nothing);
    const BYTE from = g_msr_pause_state[0x2B];
    if (!Rd<BYTE*>(menu, 0xB0)) return;
    g_msr_control[0x2C] = from == 2 ? 3 : from == 1 ? 2 : from == 3 ? 4 : 0;
    if (!MsrTakes() || g_msr_never_comes || g_msr_later) return;
    ++g_msr_pause_opens, MsrRealOpens(g_msr_control[0x2C]);
}
static uint64_t MsrRealPress(BYTE*, uint64_t, uint64_t, uint64_t) { return ++g_msr_real_presses, 77; }
static uint64_t MsrDo(uint32_t rva, uint64_t a = 0) { return Call<uint64_t>(rva, g_msr_page, a, static_cast<uint64_t>(0), static_cast<uint64_t>(0)); }
static void MsrMove(int to) { g_msr_light = to, memcpy(g_msr_control + 0x60, &to, 4), MsrLegend(g_msr_layers); }
static void MsrTab(int to) { g_msr_control[0x38] = static_cast<BYTE>(to), MsrMove(0); }

struct MsrGame { uint32_t id; const char* name; };
static MsrGame g_msr_games[60];
static int g_msr_many = 0, g_msr_pressed = 0, g_msr_pressed_tab = 0;
static bool g_msr_shut = false, g_msr_breaks = false;
static uint32_t g_msr_pressed_id = 0, g_msr_view = 0;
static int MsrRows(int tab, MscRow* out, int most, uint32_t* view) {
    *view = g_msr_view;
    if (g_msr_breaks) *reinterpret_cast<volatile int*>(8) = 1;
    int n = 0;
    const auto add = [&](uint32_t id, MscKind kind, const char* title, const char* value) {
        if (n >= most) return;
        MscRow& r = out[n++] = {};
        r.id = id, r.kind = kind, r.grey = kind == MscKind::Note;
        _snprintf_s(r.title, _TRUNCATE, "%s", title), _snprintf_s(r.value, _TRUNCATE, "%s", value), _snprintf_s(r.about, _TRUNCATE, "about %s", title);
    };
    if (tab == 0) {
        add(1, MscKind::Bar, "Bar", "");
        for (int i = 0; i < g_msr_many; ++i) add(g_msr_games[i].id, MscKind::Line, g_msr_games[i].name, "1/4");
        if (!g_msr_many) add(2, MscKind::Note, "Nothing", "");
    }
    if (tab == 3) add(5, MscKind::Line, "Start", "");
    return n;
}
static bool MsrPressed(int tab, uint32_t id) { return ++g_msr_pressed, g_msr_pressed_tab = tab, g_msr_pressed_id = id, g_msr_shut; }
static constexpr MscSource kMsrSource = {&MsrRows, &MsrPressed, 4, {"LAN", "Online", "Third", "Fourth"}};
static void MsrGames(std::initializer_list<MsrGame> g) { g_msr_many = 0; for (const MsrGame& one : g) g_msr_games[g_msr_many++] = one; }

static BYTE* MsrWord(const char* word) {
    BYTE *const text = MnThing(kTextTable, 0x250), *const holds = MnThing(kWordTable, 0x28);
    return Put(holds, 0x20, reinterpret_cast<uint64_t>(MnWord(word))), Put(text, 0x210, reinterpret_cast<uint64_t>(holds)), text;
}
static BYTE* MsrBox(std::initializer_list<BYTE*> in) { BYTE* const b = MnThing(0x317F2D8, 0x230); return MnList(b, 0x210, in), b; }
static void MsrParents(BYTE* e) {
    for (int i = 0; i < Rd<int>(e, 0x20); ++i) Put(Rd<BYTE**>(e, 0x28)[i], 0x30, reinterpret_cast<uint64_t>(e)), MsrParents(Rd<BYTE**>(e, 0x28)[i]);
}

#include "page_looks_rehearsal.h"
#include "lan_page_rehearsal.h"
#include "panel_rehearsal.h"

static void ScreenRehearsal(BYTE* img) {
    const auto fresh = [&] {
        DWORD old;
        if (g_msc_page.mem) VirtualProtect(g_msc_page.mem, NearPage::kSize, PAGE_READWRITE, &old);
        g_msc_page.used = 0, g_msc = {}, PrepareScreen(0x10000000);
    };
    const auto all_out = [&] {
        bool out = !g_msc.on;
        for (const MscSlot& p : kMscSlots) out = out && Rd<BYTE*>(img, p.at) == img + p.game;
        for (int i = 0; i < 12; ++i) out = out && !memcmp(img + kMscKnown[i].at, kMscKnown[i].bytes, 8);
        return out;
    };
    const bool mp_was = g_mp.on;
    g_mp.on = true;
    fresh();
    const bool ready = g_msc.ready;
    OpenScreen();
    const bool was_on = g_msc.on;
    const size_t used = g_msc_page.used;
    bool in = g_msc.on && g_msc_page.used == 13 * 64;
    for (const MscSlot& p : kMscSlots) in = in && Rd<void*>(img, p.at) == reinterpret_cast<void*>(p.hook);
    for (int i = 0; i < 12; ++i) in = in && img[kMscKnown[i].at] == 0xE9;
    CloseScreen();
    if (!(ready && in)) printf("      (ready %d, in %d, on %d, page %u of %d)\n", ready, in, was_on, static_cast<unsigned>(used), 12 * 64);
    Check(ready && in && all_out(), "screen: its five pointers and thirteen hooks go in and out again");
    int refused = 0;
    for (const MscKnown& k : kMscKnown) {
        DWORD old;
        BYTE* const at = img + k.at + k.n - 1;
        VirtualProtect(at, 1, PAGE_EXECUTE_READWRITE, &old), *at ^= 1;
        fresh(), OpenScreen(), refused += !g_msc.ready && !g_msc.on;
        *at ^= 1, VirtualProtect(at, 1, old, &old);
    }
    for (const MscSlot& p : kMscSlots) {
        const uint64_t was = Rd<uint64_t>(img, p.at);
        Write8(img + p.at, was + 1), fresh(), OpenScreen(), refused += !g_msc.ready && !g_msc.on, Write8(img + p.at, was);
    }
    Check(refused == static_cast<int>(ARRAYSIZE(kMscKnown) + ARRAYSIZE(kMscSlots)) && all_out(), "screen: one byte of the game that differs, and nothing of it goes in");
    g_mp.on = false, fresh(), OpenScreen();
    const bool no_button = !g_msc.on;
    Check(no_button, "screen: without the button it stays out");

    const uint32_t stands[] = {0xA19D0, 0xBA2B0, 0x110BB0, 0x22E6790, kSetText, kSelectItem, kMakeElement, kMscLeave, 0x1603770, kMscNothing, kMscListNow, kMscLineAt, kMscLines, kMscWrites, kMscOpens, kMscTicks, kMscCloses, kMscToTab, kMscTitleTicks, 0x22E4300};
    const void* const plays[] = {MsrFn(&MsrRoom), MsrFn(&MsrGrow), MsrFn(&MsrChanged), MsrFn(&MsrGone), MsrFn(&MsrSetText), MsrFn(&MsrSelect), MsrFn(&MnMake), MsrFn(&MsrLeave), MsrFn(&MsrTakesOver), MsrFn(&MsrNothing), MsrFn(&MsrListNow), MsrFn(&MsrLineAt), MsrFn(&MsrLineCount), MsrFn(&MsrWriter), MsrFn(&MsrSame), MsrFn(&MsrSame), MsrFn(&MsrSame), MsrFn(&MsrToTab), MsrFn(&MsrTitleTick), MsrFn(&MsrLegend)};
    static BYTE keep[ARRAYSIZE(stands)][14];
    static_assert(ARRAYSIZE(stands) == ARRAYSIZE(plays), "one for each");
    for (int i = 0; i < static_cast<int>(ARRAYSIZE(stands)); ++i) memcpy(keep[i], img + stands[i], 14);
    void *const nodes_was = Rd<void*>(img, 0x6247400), *const manager_was = Rd<void*>(img, kMscManager), *const menu_was = Rd<void*>(img, kMenuManager), *const compare_was = Rd<void*>(img, 0x2C16B60);
    const bool intro_was = g_intro.on;
    const LONG hold_was = g_intro.hold;
    const LanPick lan_was = g_lan;
    g_mp = {}, g_pause = {}, g_lan = {}, g_intro.hold = 0, g_mn_used = 0, g_mn_els = 0;
    OpenMultiplayer(), fresh(), OpenScreen();
    const bool open_again = g_msc.on;
    for (int i = 0; i < static_cast<int>(ARRAYSIZE(stands)); ++i) StandIn(stands[i], plays[i]);
    SetGlobal(0x2C16B60, reinterpret_cast<const void*>(&memcmp));
    SetGlobal(0x6247400, nullptr), SetGlobal(kMscManager, g_msr_holder), SetGlobal(kMenuManager, g_mn_manager), Put(g_mn_manager, 0xD0, reinterpret_cast<uint64_t>(g_mn_sounds));
    void* const real[] = {reinterpret_cast<void*>(&MsrSetting), reinterpret_cast<void*>(&MsrRealPress)};
    for (int i = 0; i < 9; ++i) g_msc_hook[i].call_original = real[i != 0];
    g_msc_hook[9].call_original = reinterpret_cast<void*>(&MsrPauseOptions), g_msc_hook[10].call_original = reinterpret_cast<void*>(&MsrOptions);
    g_msc_hook[11].call_original = reinterpret_cast<void*>(&MsrKeyIn), Put(g_mn_manager, 0xA0, reinterpret_cast<uint64_t>(g_msr_layers)), g_msr_legends = 0;
    g_msr_holder[0] = g_msr_manager, Put(g_msr_manager, 0x19C0, reinterpret_cast<uint64_t>(g_msr_entry)), Put(g_msr_manager, 0x19B8, reinterpret_cast<uint64_t>(g_msr_menus)), memset(g_msr_menus, 0, sizeof(g_msr_menus)), g_msr_later = false;
    const int one = 1;
    const uint32_t hash = _mm_crc32_u8(0, 0x21) | 0x80000000u;
    memcpy(g_msr_manager + 0x19CC, &one, 4), Put(g_msr_entry, 0, reinterpret_cast<uint64_t>(g_msr_control)), g_msr_entry[8] = 0x21, memcpy(g_msr_entry + 0x10, &hash, 4);
    const auto node = [&] { MsrNode* const n = static_cast<MsrNode*>(calloc(1, sizeof(MsrNode))); return n->text = reinterpret_cast<const char*>(img + kNoText), n; };
    g_msr_root = node(), g_msr_config = node();
    memcpy(g_msr_data + 0x28, g_msr_root, sizeof(MsrNode)), g_msr_root = reinterpret_cast<MsrNode*>(g_msr_data + 0x28);
    Put(g_msr_data, 0xF0, reinterpret_cast<uint64_t>(g_msr_config));
    static void* list_table[0x40];
    list_table[0xC8 / 8] = reinterpret_cast<void*>(&MsrLight), Put(g_msr_list, 0, reinterpret_cast<uint64_t>(list_table));
    g_mn_title_like = MnThing(0x32C5568, 0xD8, 0x7171);
    BYTE* const title_list = MnTitleList();
    ListAt(title_list, 0x210)[4] = MnLine(0, "Options", kMscOptionsLine);
    BYTE *const made = MnMakeThroughTable(title_list), *const tabs = MsrBox({MsrBox({MsrWord("Brightness")})}), *const wide = MsrBox({MsrBox({MsrWord("OPTIONS")}), MsrBox({tabs})});
    BYTE* const shown = MnMake(MsrBox({wide, MsrWord("Options")}), 0, 0, 0);
    MsrParents(shown);
    const auto in_of = [](BYTE* e, int i) { return Rd<BYTE**>(e, 0x28)[i]; };
    BYTE *const big = in_of(in_of(in_of(shown, 0), 0), 0), *const other = in_of(shown, 1);
    Put(g_msr_page, 0xD0, reinterpret_cast<uint64_t>(g_msr_control)), Put(g_msr_page, 0xD8, reinterpret_cast<uint64_t>(in_of(in_of(in_of(shown, 0), 1), 0)));
    BYTE* const tabs_at = Rd<BYTE*>(g_msr_page, 0xD8);
    memset(g_msr_title, 0, sizeof(g_msr_title)), Put(g_msr_title, 0x140, 0x5050), Put(g_msr_title, 0x58, reinterpret_cast<uint64_t>(g_mn_title_like));
    Put(g_mn_event, 0xA0, reinterpret_cast<uint64_t>(g_mn_owner)), Put(g_mn_owner, 0x40, reinterpret_cast<uint64_t>(g_msr_title));
    const auto press_line = [&] { MnRun(g_mp.line[kMpOpen], 46); };
    const auto old_lines = [&] { const bool is = MnShown({"LAN", "Online", "Back"}); MnRun(g_mp.line[kMpBackA], 46); return is && g_mp.page == MpPage::Main; };
    g_msc.looked = true;

    wchar_t folder[MAX_PATH * 2], file[MAX_PATH * 2];
    GetModuleFileNameW(nullptr, folder, ARRAYSIZE(folder)), *wcsrchr(folder, L'\\') = 0, wcscat_s(folder, L"\\ds2coop");
    const bool folder_new = CreateDirectoryW(folder, nullptr) != 0;
    wcscpy_s(file, folder), wcscat_s(file, L"\\options-page.txt"), DeleteFileW(file);
    Put(g_msr_page, 0x58, reinterpret_cast<uint64_t>(title_list)), g_msc.looked = false;
    MsrRealOpens(2);
    const bool not_from_pause = !g_msc.looked && GetFileAttributesW(file) == INVALID_FILE_ATTRIBUTES;
    MsrLeave(g_msr_control), MsrRealOpens(1);
    WIN32_FILE_ATTRIBUTE_DATA size = {};
    const bool wrote = g_msc.looked && !g_msc.look_dead && GetFileAttributesExW(file, GetFileExInfoStandard, &size) && size.nFileSizeLow > 2000;
    DeleteFileW(file), MsrLeave(g_msr_control), MsrRealOpens(1);
    const bool only_once = GetFileAttributesW(file) == INVALID_FILE_ATTRIBUTES;
    MsrLeave(g_msr_control), g_msr_walks = g_msr_opens = 0;
    if (folder_new) RemoveDirectoryW(folder);
    Check(not_from_pause && wrote && only_once, "screen: what Options is made of is written to a file once, when it opens from the title");

    press_line();
    printf("      (open again %d, prepared %d, button %d %d, made %d, opens %d, old lines %d, dead %ld)\n", open_again, g_msc.ready, g_mp.on, g_mp.ready, made != nullptr, g_msr_opens, 0, g_msc.dead);
    Check(open_again && g_mp.ready && made && !g_msr_opens && old_lines(), "screen: as long as nobody fills it the button opens the old lines");

    for (int i = 0; i < 40; ++i) Put(g_msr_lines[i], 0, reinterpret_cast<uint64_t>(img) + 0x3404C00), Put(g_msr_lines[i], 0x30, reinterpret_cast<uint64_t>(tabs_at)), g_msr_lines[i][0xC0] = 1;
    MlrDress(tabs_at);
    MsrRealOpens(1), MsrFrame();
    const bool his_keys = MsrKey(48) && MsrKey(54) && MsrKey(50) && MsrKey(57);
    MsrLeave(g_msr_control), g_msr_walks = g_msr_opens = g_msr_real_writes = 0;
    g_msr_root->count = 0;

    MscFrom(&kMsrSource, nullptr), MsrGames({});
    g_msr_control[0x20] = 1, g_msr_control[0x39] = 6;
    press_line();
    const bool opened = g_msr_opens == 1 && g_msc.ours && g_msc.seen && g_mp.page == MpPage::Main && g_msr_control[0x38] == 0;
    MsrFrame();
    MsrNode* const tab1 = MsrFind(g_msr_config, 0x39927D90, 1);
    Check(opened && MsrSays(0, {"=Bar", "-Nothing"}) && MsrMany(g_msr_config, 0x39927D90) == 4 && MsrMany(g_msr_config, 0x2E6D4D60) == 4 && !strcmp(MsrText(tab1, 0x41E2ECB0), "Online") && MsrYes(g_msr_config, 0x1FBAED3F) == 1 && MsrYes(g_msr_config, 0x7E819DC8) == 0 && !g_msr_real_writes,
          "screen: Multiplayer opens the page at its first tab with four tabs of ours, a bar and a line; none of his settings is written");
    Check(MsrYes(g_msr_root, 0x677BA1C2) == 1 && MsrYes(g_msr_config, 0x637F56BB) == 1, "screen: the page can be seen, and so can the name of the tab");
    Check(!strcmp(MnSays(big), "Multiplayer") && !strcmp(MnSays(other), "Options") && !strcmp(MnSays(TextOf(g_mp.game[4])), "Options"), "screen: the big word nearest to the tabs reads Multiplayer; the title's own line does not change");

    Check(MsrAllSeen(0), "screen: everything the words of a line hang on is written, from the page down to the text");
    Check(his_keys && MsrKey(48) && !MsrKey(54) && !MsrKey(50) && !MsrKey(57), "screen: Esc stands at the bottom, and none of the keys that put settings back or hide the menu, also right after his own Options");
    const bool not_yet = !g_msc.stands[0];
    const auto after_a_second = [&] { if (g_msc.came) g_msc.came -= 2 * g_echo.freq; MsrFrame(); };
    after_a_second();
    const bool told = strstr(g_msc.stands, "the page 1, name of the tab 1, tab help 1, PC 1, hide key 0; tab 0, line 0 there 1, usable 1, letters 3; parts above it 5, not shown 0") != nullptr;
    if (!not_yet || !told) printf("      (%s)\n", g_msc.stands);
    Check(not_yet && told, "screen: a second after it opened the log says what the page hangs on and that every part above the line is shown");
    g_msc.stands[0] = 0, after_a_second();
    const bool only_the_once = !g_msc.stands[0];
    MsrDo(0x160EBA0), press_line(), MsrFrame();
    tabs_at[0xC0] = 0;
    MsrNode* const light_off = MsrFind(g_msr_root, 0x677BA1C2);
    after_a_second();
    const bool names_it = strstr(g_msc.stands, "not shown 1 (1 up") != nullptr;
    tabs_at[0xC0] = 1;
    MsrDo(0x160EBA0), g_msc.stands[0] = 0, press_line(), MsrFrame();
    if (light_off) light_off->number ^= 1;
    g_msc.came -= 2 * g_echo.freq, MsrStep();
    const bool misses_it = strstr(g_msc.stands, "the page -,") != nullptr;
    if (!only_the_once || !names_it || !misses_it) printf("      (%d %d %d: %s)\n", only_the_once, names_it, misses_it, g_msc.stands);
    if (light_off) light_off->number ^= 1;
    Check(only_the_once && names_it && misses_it, "screen: it says so once for each opening, names a part that is not shown, and a value that nobody wrote");
    MsrFrame();

    MsrGames({{11, "A"}, {12, "B"}, {13, "C"}}), MsrFrame();
    const auto does = [](int i) { return MsrYes(MsrLine(0, i), 0x6112FB04); };
    Check(does(0) == 0 && does(1) == 0 && does(3) == 0 && MlrClicks(1) == 1 && MlrClicks(3) == 1, "screen: no line has the arrow icon, as each has a click of its own; without one a click on it is not taken");
    const bool three = MsrSays(0, {"=Bar", "A", "B", "C"});
    MsrMove(2), MsrFrame();
    const bool lit = MsrYes(MsrLine(0, 2), 0x7580A44C) == 1 && MsrYes(MsrLine(0, 1), 0x7580A44C) == 0 && !strcmp(MsrText(MsrFind(g_msr_config, 0x02A2749E), 0x68F3268F), "about B") && !strcmp(MsrText(MsrLine(0, 2), 0x57EA77E2), "1/4");
    MsrGames({{14, "D"}, {13, "C"}, {12, "B"}}), MsrFrame();
    const bool places = MsrSays(0, {"=Bar", "-A", "B", "C", "D"}) && g_msr_light == 2;
    MsrGames({{12, "B2"}, {11, "A"}}), MsrFrame();
    const bool shorter = MsrSays(0, {"=Bar", "A", "B2"});
    Check(three && lit && places && shorter, "screen: lines come and go while it is open: each keeps its place, a lost one is grey, the last ones go, and the light and the words beside it follow");
    MsrGames({{11, "A"}}), MsrFrame();
    const bool stays = MsrSays(0, {"=Bar", "A", "-B2"}) && g_msr_light == 2;
    MsrMove(1), MsrFrame();
    Check(stays && MsrSays(0, {"=Bar", "A"}), "screen: the line under the light turns grey and goes only when the light has left it");
    MsrMove(9), MsrFrame();
    const bool last = g_msr_light == 1 && g_msr_selects == 1;
    for (int i = 0; i < 60; ++i) g_msr_games[i] = {100u + static_cast<uint32_t>(i), "Many"};
    g_msr_many = 60, MsrTab(3), MsrFrame(), MsrTab(0), MsrFrame();
    const bool most = MsrMany(MsrTabList(0), 0x1232950C) == kMscMost;
    MsrGames({}), MsrTab(1), MsrFrame(), MsrTab(0), MsrFrame();
    Check(last && most && MsrSays(0, {"=Bar", "-Nothing"}), "screen: a light below the end goes to the last line; no list is longer than there is room for; a tab entered again is laid out anew");

    MsrGames({{41, "P"}, {42, "Q"}}), MsrTab(1), MsrFrame(), MsrTab(0), MsrFrame(), MsrMove(2), MsrFrame();
    g_msr_view = 7, MsrGames({{51, "Back"}, {52, "Kick"}}), MsrFrame();
    const bool changed = MsrSays(0, {"=Bar", "Back", "Kick"}) && g_msr_light == 1;
    g_msr_pressed = 0, MsrDo(0x160E830);
    const bool waits_too = !g_msr_pressed;
    g_msr_view = 0, MsrGames({}), MsrTab(1), MsrFrame(), MsrTab(0), MsrFrame();
    Check(changed && waits_too, "screen: another view of a tab is laid out anew with the light on its second line, and the press that opened it presses nothing in it");
    MsrTab(6), MsrFrame();
    Check(g_msr_to_tab == 1 && g_msr_control[0x38] == 0 && g_msc.tabs_back == 1, "screen: Q or E on to a tab that is not ours comes back to the first one");

    const auto press = [&](int place) { g_msr_pressed = g_msr_nothing = 0, g_msr_light = place, MsrDo(0x160E830); return g_msr_pressed ? g_msr_pressed_id : 0u; };
    const bool note = !press(1) && g_msr_nothing == 1;
    MsrMove(1), MsrGames({{21, "E"}, {22, "F"}}), MsrFrame();
    const bool replaced = MsrSays(0, {"=Bar", "E", "F"}), too_soon = !press(1) && g_msr_nothing == 1;
    g_msc.list[0].since[1] -= g_echo.freq;
    const bool then = press(1) == 21 && g_msr_pressed_tab == 0, second = press(2) == 22;
    Check(note && replaced && too_soon && then && second, "screen: a press hands on the number of the line, not its place; a line that has just taken the place of \"nothing\" is not pressed by accident");
    MsrGames({{22, "F"}, {23, "G"}}), MsrFrame();
    const bool bar_no = !press(0) && g_msr_nothing == 1, lost_no = !press(1) && g_msr_nothing == 1, out_no = !press(4) && !press(-1) && !press(1000);
    MsrTab(1), MsrFrame();
    const bool empty_no = !press(0) && g_msr_nothing == 1;
    MsrTab(5), MsrFrame();
    const bool strange_no = !press(0) && g_msr_nothing == 1;
    MsrTab(3), MsrFrame();
    Check(bar_no && lost_no && out_no && empty_no && strange_no && press(0) == 5 && g_msr_pressed_tab == 3 && !g_msc.dead, "screen: a bar, a grey line, no line, an empty tab and a tab that is not ours: a press does nothing");
    g_mn_sounds[0x48] = 0, Put(g_mn_sounds, 0x40, 0x99), g_msr_real_presses = 0, g_msr_asked_settings = 0;
    const bool side = (MsrDo(0x160F420, 1) & 0xFF) == 1 && !Rd<uint64_t>(g_mn_sounds, 0x40) && g_mn_sounds[0x48] == 1;
    MsrDo(0x160FAF0, 6), MsrDo(0x160F860), MsrDo(0x160F070);
    const BYTE* const setting = Call<const BYTE*>(0x16046C0, g_msr_control, 0ull, 1ull, 1ull);
    Check(side && !g_msr_real_presses && !g_msr_asked_settings && setting && setting[0] == 0xFF && setting[1] == 0xFF && !setting[2] && !setting[3], "screen: left, right, revert, the questions and the compact list reach nothing of his settings; every line reads as a bar");

    const int leaves = g_msr_leaves;
    g_msr_stuck = true, MsrDo(0x160EBA0), MsrDo(0x160EBA0);
    const bool once = g_msr_leaves == leaves + 1 && !g_msr_walks && g_msr_control[0x38] == 0xFF;
    const int writes = g_msc.writes;
    MsrFrame();
    const bool quiet = g_msc.writes == writes;
    g_msr_stuck = false, reinterpret_cast<uint64_t (*)(BYTE*)>(Rd<void*>(img, kMscControl + 0x30))(g_msr_control);
    Check(once && quiet && !g_msc.ours && !g_msc.page && !g_msr_takes_over && !g_msr_real_presses, "screen: Esc closes it once, without a walk through his settings and without taking any over; nothing is written while it closes");
    MsrRealOpens(1), MsrFrame();
    const bool real_page = g_msr_real_writes == 1 && !strcmp(MsrText(MsrLine(0, 0), 0x00E1229D), "Brightness") && MsrMany(MsrTabList(0), 0x1232950C) == 6 && !strcmp(MnSays(big), "OPTIONS");
    const bool real_press = MsrDo(0x160E830) == 77 && MsrDo(0x160EBA0) == 77 && MsrDo(0x160F420, 1) == 77 && MsrDo(0x160FAF0) == 77 && MsrDo(0x160F860) == 77 && MsrDo(0x160F070) == 77 && Call<const BYTE*>(0x16046C0, g_msr_control, 0ull, 1ull, 1ull) == g_msr_real_row && !Call<const BYTE*>(0x16046C0, g_msr_control, 0ull, 9ull, 1ull);
    Check(MsrKey(48) && MsrKey(54) && MsrKey(50) && MsrKey(57), "screen: his real Options after ours, in the same run, has all its keys at the bottom");
    if (!real_page || !real_press) printf("      (%d writes, %s, %d lines, %s, presses %d)\n", g_msr_real_writes, MsrText(MsrLine(0, 0), 0x00E1229D), MsrMany(MsrTabList(0), 0x1232950C), MnSays(big), real_press);
    Check(real_page && real_press && MsrStep() == 5, "screen: the real Options after it is the game's own: his settings, its word, its presses");
    MsrLeave(g_msr_control), g_msr_walks = 0;

    press_line();
    const bool first = !strcmp(MnSays(big), "Multiplayer");
    MsrDo(0x160EBA0), press_line();
    const bool kept = !strcmp(MnSays(big), "Multiplayer");
    MsrDo(0x160EBA0);
    const BYTE* const options = MpText("OPTIONS");
    Call<void>(kPutText, big, &options), press_line();
    const bool anew = !strcmp(MnSays(big), "Multiplayer");
    MsrDo(0x160EBA0), MsrRealOpens(2);
    Check(!strcmp(MnSays(other), "Options"), "screen: opened twice in a row on a page the game kept, no other word of the page becomes Multiplayer");
    Check(first && kept && anew && !strcmp(MnSays(big), "OPTIONS"), "screen: opened again and again, on a page the game kept or made anew, the big word is ours; from the pause menu Options says its own");
    MsrLeave(g_msr_control), g_msr_walks = 0;

    g_msr_shut = true, press_line(), MsrFrame(), MsrTab(3), MsrFrame();
    const bool shuts = press(0) == 5 && !g_msc.ours && g_msr_control[0x38] == 0xFF && !g_msr_walks;
    g_msr_shut = false;
    Check(shuts && !g_msc.dead, "screen: a press can close the page");

    press_line(), MsrFrame(), MscTitleOpened();
    g_msr_real_writes = 0, MsrRealOpens(1), MsrFrame();
    Check(!g_msc.ours && !g_msc.dead && g_msr_real_writes == 1, "screen: when the title is open again, the next page is not ours unless our line asks for it");
    MsrLeave(g_msr_control), g_msr_walks = 0;

    MsrGames({{31, "H"}}), press_line(), MsrFrame();
    const bool fine = MsrSays(0, {"=Bar", "H"});
    const bool none_yet = !MsrKey(54) && !MsrKey(50);
    g_msr_real_writes = 0, g_msr_breaks = true, MsrFrame(), MsrFrame();
    const int legends = g_msr_legends;
    const bool keys_back = MsrKey(48) && MsrKey(54) && MsrKey(50) && MsrKey(57);
    MsrFrame(), MsrFrame();
    Check(none_yet && keys_back && g_msr_legends == legends, "screen: after an error, when the page has become his Options, its keys are back at once and without the light moving; that is done one time");
    const bool given = g_msc.dead && !g_msc.ours && g_msr_real_writes == 1 && !strcmp(MsrText(MsrLine(0, 0), 0x00E1229D), "Brightness") && !strcmp(MnSays(big), "OPTIONS");
    const BYTE* const below = Call<const BYTE*>(0x16046C0, g_msr_control, 0ull, 30ull, 1ull);
    const bool belt = below && below[0] == 0xFF && MsrDo(0x160E830) == 77;
    MsrLeave(g_msr_control), g_msr_walks = 0, g_msr_breaks = false;
    const int opens = g_msr_opens;
    press_line();
    Check(fine && given && belt && g_msr_opens == opens && old_lines(), "screen: an error in it: the page becomes the game's Options at once, and the button opens the old lines from then on");

    g_msc.dead = 0, g_msc.missed = 0, g_msr_later = true, g_msr_asks = g_msr_refused = 0, press_line();
    const bool on_its_way = g_msc.ours && !g_msc.seen && g_msr_asks == 1;
    press_line();
    const bool once_only = g_msr_asks == 1 && !g_msr_refused && !g_msc.dead && g_mp.page == MpPage::Main;
    g_msr_real_writes = 0, MsrComes(), MsrFrame(), g_msr_later = false;
    Check(on_its_way && once_only && g_msc.ours && g_msc.seen && MsrSays(0, {"=Bar", "H"}) && !g_msr_real_writes, "screen: pressed twice before the page is there: it is asked for once, comes as ours, and the old lines are not shown");
    MsrLeave(g_msr_control);

    int nothing_asked = 0, his_own = 0;
    for (const int at : {0x136, 0x122, 0x123, 0x7C, 0x88}) {
        g_msr_menus[at] = 1, g_msr_asks = g_msr_refused = 0, press_line();
        nothing_asked += !g_msr_asks && !g_msr_refused && !g_msc.ours && !g_msc.dead && g_mp.page == MpPage::Main;
        g_msr_menus[at] = 0, g_msr_real_writes = 0, MnRun(g_mp.game[4], 46), MsrFrame();
        his_own += g_msr_asks == 1 && !g_msc.ours && g_msr_real_writes == 1;
        MsrLeave(g_msr_control);
    }
    press_line();
    const bool then_ours = g_msc.ours && g_msc.seen;
    MsrDo(0x160EBA0);
    Check(nothing_asked == 5 && his_own == 5 && then_ours, "screen: while the game's menus are busy a press asks for nothing; his Options after it is his, and the next press opens ours");

    g_msr_never_comes = true, press_line();
    const bool still_waits = g_msc.ours && !g_msc.seen;
    g_msr_never_comes = false, g_msr_real_writes = 0, MnRun(g_mp.game[4], 46), MsrFrame();
    Check(still_waits && !g_msc.ours && !g_msc.dead && g_msr_real_writes == 1 && MsrKey(54) && MsrKey(50) && !strcmp(MsrText(MsrLine(0, 0), 0x00E1229D), "Brightness"), "screen: Options pressed while our page has not come yet shows his settings, not our page");
    MsrLeave(g_msr_control), g_msr_walks = 0;

    const auto misses = [&] { g_msr_never_comes = true, press_line(), g_msc.asked -= 6 * g_echo.freq, g_msr_never_comes = false; };
    g_msc.missed = 0, misses(), g_msr_real_writes = 0, MsrRealOpens(1), MsrFrame();
    const bool late = !g_msc.ours && !g_msc.dead && g_msr_real_writes == 1;
    MsrLeave(g_msr_control), press_line();
    const bool forgiven = g_msc.ours && g_msc.seen && !g_msc.missed;
    MsrDo(0x160EBA0), misses(), MscOurs(), misses(), MscOurs();
    const int asks = g_msr_asks;
    const bool gives_up = g_msc.dead && !g_msc.ours;
    press_line();
    const bool lines_again = g_msr_asks == asks && old_lines();
    g_msc.dead = 0, g_msc.missed = 0, memset(g_msr_entry + 0x10, 0, 4), press_line();
    Check(late && forgiven && gives_up && lines_again && !g_msc.ours && old_lines(), "screen: a page that does not come within five seconds is not ours and is asked for again; twice in a row, or without such a page, there are the old lines");

    PageLooksRehearsal(img);
    PageRehearsal(img);

    CloseScreen(), CloseMultiplayer();
    for (int i = 0; i < static_cast<int>(ARRAYSIZE(stands)); ++i) PutBack(img + stands[i], keep[i], 14);
    SetGlobal(0x2C16B60, compare_was), SetGlobal(0x6247400, nodes_was), SetGlobal(kMscManager, manager_was), SetGlobal(kMenuManager, menu_was);
    Check(all_out(), "screen: taken out again");
    g_msc = {}, g_mp = {}, g_mp.on = mp_was, g_pause = {}, g_lan = lan_was, g_intro.on = intro_was, g_intro.hold = hold_was;
}
