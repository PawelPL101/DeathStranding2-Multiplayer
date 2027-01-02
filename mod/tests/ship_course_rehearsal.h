#pragma once
#include <new>

struct ScPc {
    BYTE m[0x700], page[0x140], menu[0x100], listener[0x20], box[0x60], button[0x140], input[0x100], keys[0x60], ui[0x1A00], holder[0x100], root[0x100], look[0x150], fader[0x40], pressed[0x1A00];
    BYTE res[0x40], rooms[0x40], page_res[0x300];
    BYTE* list[3];
    Course course;
    ShipOnes ones;
    int at, going, steps;
    bool open;
    bool world, never, in_menu, key, tip, riding, same_key, may, refuses, held;
    bool aboard, room, no_light;
    int player_at;
    int black;
    int black_for;
    int yes, closed, forgot, commits, by_mod, bright, dark_first, wrong, opened_map;
    bool host, near_it, outside;
    int cannot;
    int asked, let_go;
    bool gap, breaks, breaks_flying;
    char said[8][200];
    int lines;
    bool in_map, calm, window, no_window;
    char given[200], asked_in[200], box_says[200];
    int windows, taken_away, boxes;
    bool hands_held, fights;
    int hands_times;
    void* answers;
#ifndef MEET_52
    CourseWindow obj;
    LONG answer;
#endif
};
static ScPc* g_sc = nullptr;
static BYTE g_sc_point[4][0x100], g_sc_entry[4][0x20];
static const char* g_sc_wrong = "";
static CourseIn g_sc_in;
static void ScBreaks() { static BYTE* volatile nowhere = nullptr; nowhere[0x10] = 1; }
static void ScWrong(const char* what) { ++g_sc->wrong, g_sc_wrong = what; }
static void ScClose(BYTE* box) {
    if (box != g_sc->box || !Rd<uint64_t>(box, 0x48)) ScWrong("closed what is not open");
    Put(box, 0x48, 0), ++g_sc->closed;
    if (g_sc->gap) g_sc->gap = false, CourseStep(g_course, g_sc_in);
}
static void ScForget(BYTE* menu, BYTE* anchor) {
    if (menu != g_sc->menu || anchor) ScWrong("forgets something else");
    Put(menu, 0x28, 0), ++g_sc->forgot;
}
static int ScFind(BYTE*, const BYTE* what) { return *what == 0x2F ? 2 : -1; }
static void ScNothing() {}
static void ScDarken(BYTE* look, BYTE, float, const uint32_t*) { look[0x14C] = 3; }
static void ScPre(BYTE* m, BYTE, BYTE) {
    if (m != g_sc->m || g_sc->going >= 0) ScWrong("a second move while one is on");
    ++g_sc->commits;
}
static void ScCloseMenu(BYTE*, BYTE, BYTE) { g_sc->open = false, memset(g_sc->menu + 0x20, 0, 16); }
static void ScGoDark(BYTE* f, uint32_t name, BYTE a, BYTE b, float s) {
    if (f != g_sc->fader || name != 0x74C8B27E || a || b != 5 || s != 1.0f) ScWrong("goes dark in another way");
    g_sc->black = 1, g_sc->black_for = 0;
}
static void ScGoLight(BYTE* f, uint32_t name, BYTE a, BYTE b, float s, BYTE all) {
    if (f != g_sc->fader || name != 0x74C8B27E || a || b != 5 || s != 1.0f || all || f[0x10]) ScWrong("goes light in another way");
    g_sc->black = 0, ++g_sc->bright;
}
static BYTE ScDarkening(BYTE*) { return g_sc->black == 1; }
static BYTE ScDark(BYTE*) { return g_sc->black == 1 || g_sc->black == 2; }
static void ScFeed(const char** text) { strcpy_s(g_sc->said[g_sc->lines++ % 8], *text); }
static void ScFeedAs(BYTE*, const char** text) { ScFeed(text); }
static void ScGiven(const char** to, const char** from) {
    if (reinterpret_cast<BYTE*>(to) != g_sc->root + 0xB8) return;
    if (*from != reinterpret_cast<const char*>(g_img) + kNoText) strcpy_s(g_sc->given, *from); else g_sc->given[0] = 0;
}
static void ScBoxSays(BYTE* ui, const char** text) {
    if (ui != g_sc->ui || !Rd<uint64_t>(g_sc->box, 0x48)) return ScWrong("words for a question that is not open");
    strcpy_s(g_sc->box_says, *text), ++g_sc->boxes;
}
static void ScTouched(BYTE*) {}
static void ScHold(bool on) {
    if (on && !g_sc->window) ScWrong("his hands are held without a window");
    g_sc->hands_times += on && !g_sc->hands_held, g_sc->hands_held = on;
}
static const void* g_sc_look[0x40];
static void ScPage(ScPc& p) {
    BYTE* const r = p.root;
    if (p.window && !Rd<uint64_t>(p.box, 0x48)) p.window = false, p.answers = nullptr;
    if (!(r[0x64] & 4) || !r[0xB1]) return;
    if (Rd<uint64_t>(p.box, 0x48)) {
        if (!p.window) ScWrong("the mod closes a question that is the game's");
        Put(p.box, 0x48, 0), p.window = false, p.answers = nullptr, ++p.taken_away;
    } else if (!Rd<uint64_t>(r, 0xA8)) r[0xB1] = 0, r[0x64] = 0;
    else if (!p.no_window) {
        if (p.in_menu || p.open) ScWrong("a window over his menu");
        p.window = true, p.answers = Rd<void*>(r, 0xA8), strcpy_s(p.asked_in, p.given), ++p.windows;
        Put(r, 0xA8, 0), r[0xB1] = 0, Put(p.box, 0x48, 1);
    }
}
static void ScAnswer(ScPc& p, bool yes) {
    if (p.window) reinterpret_cast<void (*)(void*)>(static_cast<void**>(Rd<void*>(p.answers, 0))[yes ? 1 : 2])(p.answers);
}
static void ScWindowReady(ScPc& p) { g_sc_look[0xC8 / 8] = reinterpret_cast<const void*>(&ScTouched), Put(p.look, 0, reinterpret_cast<uint64_t>(g_sc_look)); }
static BYTE ScSameButton(BYTE* table, int a, int b) { return table == g_sc->pressed + 0x418 && a == 158 && b == 168 && g_sc->same_key; }
static BYTE ScMenuOpen(BYTE* ui) { return ui == g_sc->ui && (g_sc->in_menu || g_sc->window); }

static bool ScSame() {
    if (g_sc->breaks_flying && g_sc->going >= 0) ScBreaks();
    const ShipOne &a = g_ship_one.mine[0], &b = g_ship_one.his[0];
    return a.state == 2 && b.state == 2 && !a.moving && !b.moving && !memcmp(a.point, b.point, 16);
}
static bool ScPoint(BYTE* out, uint16_t* region) { return memcpy(out, g_sc_entry[g_sc->at] + 0x10, 16), *region = 100, true; }
static BYTE* ScPointOf(const BYTE* guid) {
    for (int i = 0; i < 3; ++i) if (!memcmp(guid, g_sc_entry[i] + 0x10, 16)) return g_sc_point[i];
    return nullptr;
}
static bool ScMay(const char** why) { return *why = "the pretend ship may not", g_sc->may && g_sc->going < 0; }
static BYTE ScCan(BYTE* m, BYTE* ask, BYTE* point) {
    if (m != g_sc->m || !point || Rd<BYTE*>(ask, 0) != g_img + 0x3202BD8 || Rd<uint32_t>(ask, 0x10)) ScWrong("the game's check is asked in another way");
    const bool in = g_sc->aboard || g_sc->room;
    const uint32_t no = (g_sc->cannot && point == g_sc_point[g_sc->cannot] ? 4u : 0u) | (g_sc->near_it && !in ? 1u : 0u);
    ++g_sc->asked, Put32(ask, 0x10, no), m[0xD0] = in && !g_sc->outside && !g_sc->room;
    return !no;
}
static void ScCanDone(BYTE* ask, int free_it) {
    if (free_it || Rd<BYTE*>(ask, 0) != g_img + 0x3202BD8) ScWrong("the message is let go in another way");
    ++g_sc->let_go;
}
static bool ScCommit(const BYTE* guid, const char** why) {
    if (!ScMay(why) || g_sc->refuses) return false;
    if (g_sc->breaks) ScBreaks();
    alignas(16) BYTE ask[0x80] = {};
    Put(ask, 0, reinterpret_cast<uint64_t>(g_img + 0x3202BD8));
    if (g_sc->host || g_sc->aboard || g_sc->room) ++g_sc->let_go;
    if ((g_sc->host || g_sc->aboard || g_sc->room) && !ScCan(g_sc->m, ask, ScPointOf(guid))) return *why = "the game says no", false;
    if ((g_sc->aboard || g_sc->room) && g_sc->black == 2) ++g_sc->dark_first;
    ++g_sc->by_mod, Put(g_sc->m, 0xC8, reinterpret_cast<uint64_t>(ScPointOf(guid))), ScPre(g_sc->m, 0, 0), Put32(g_sc->m, 0xC0, 0x80);
    return true;
}
static void ScGame(ScPc& p) {
    const uint32_t bits = Rd<uint32_t>(p.menu, 0x20);
    if (p.open && (bits & 1)) {
        const BYTE step = p.menu[0x24];
        Put32(p.menu, 0x20, step == 1 ? bits | 4 : step == 2 ? bits & ~4u : step == 3 ? bits | 0x20 : step == 4 ? bits & ~0x20u : bits), p.menu[0x24] = step;
    }
    if (p.black == 1 && ++p.black_for > 30) p.black = 2;
    if ((Rd<uint32_t>(p.m, 0xC0) & 0x80) && p.going < 0) {
        for (int i = 0; i < 3; ++i) if (Rd<BYTE*>(p.m, 0xC8) == g_sc_point[i]) p.going = i;
        p.steps = 120;
    }
    if (p.going >= 0 && --p.steps <= 0) {
        p.at = p.going, p.going = -1, Put32(p.m, 0xC0, 0), Put(p.m, 0xC8, 0);
        if (p.aboard || p.room) p.player_at = p.at;
        if (p.aboard && !p.room && !p.no_light) p.black = 0;
    }
    ShipOne& me = g_ship_one.mine[0];
    me.state = 2, me.moving = p.going >= 0, me.region = 100, me.aboard = static_cast<BYTE>((p.aboard ? 1 : 0) | (p.room ? 2 : 0));
    memcpy(me.point, g_sc_entry[p.at] + 0x10, 16);
}
static void ScPick(ScPc& p, int where, int kind = 0) {
    p.open = true, memset(p.menu + 0x20, 0, 16), p.menu[0x25] = static_cast<BYTE>(kind);
    Put(p.menu, 0x28, reinterpret_cast<uint64_t>(g_sc_point[where])), Put(p.box, 0x48, 1), p.look[0x14C] = 0;
}

static void ShipCourseRehearsal(BYTE* img) {
    CourseHooks hooks = g_course_hooks;
    Check(hooks.on && hooks.tip.written && hooks.yes.written && hooks.no.written && hooks.page.written, "course: the game's code is as it was read, and all four places are hooked");
    static NearPage page;
    if (!page.Allocate(img, g_echo.size)) return Check(false, "course: no room for its hooks near the game: nothing of it was tested");
    for (Detour* d : {&hooks.yes, &hooks.no, &hooks.page}) d->Disable();
    hooks.tip.Disable(), page.used = 0, PrepareShipCourse(page);
    bool off = g_course_hooks.on;
    for (uint32_t at : {0x14C1ECDu, 0x14C1F23u, 0x14C24C9u, 0x14C276Eu, 0x14C282Au, 0x1692540u, 0xFE516Cu, 0xFE4775u, 0x1693EACu, 0x13C0EEEu, 0xBBDC66u, 0xBBDD12u, 0xBBDD74u, 0xBBA662u}) {
        DWORD old;
        VirtualProtect(img + at, 1, PAGE_EXECUTE_READWRITE, &old), img[at] ^= 1;
        g_course_hooks.on = true, page.used = 0, PrepareShipCourse(page), off = off && !g_course_hooks.on;
        img[at] ^= 1, VirtualProtect(img + at, 1, old, &old);
    }
    g_course_hooks = hooks, OpenShipCourse();
    off = off && g_course_hooks.on && g_course_hooks.yes.written && g_course_hooks.tip.written;
    Check(off, "course: one byte that differs, and every course is the game's own");

    {
        static BYTE tips[0x80], tip[0x80];
        BYTE call[40] = {0x48, 0x83, 0xEC, 0x28, 0x48, 0xBA, 1, 2, 3, 4, 5, 6, 7, 8, 0x48, 0xB8, 0, 0, 0, 0, 0, 0, 0, 0, 0xFF, 0xD0, 0x48, 0x8B, 0xC2, 0x48, 0x83, 0xC4, 0x28, 0xC3};
        const BYTE* const target = img + kTipShows;
        memcpy(call + 16, &target, 8);
        BYTE* const code = static_cast<BYTE*>(VirtualAlloc(nullptr, 4096, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE));
        memcpy(code, call, sizeof(call));
        const auto shows = [&] { return reinterpret_cast<BYTE (*)(BYTE*)>(img + kTipShows)(tips) != 0; };
        const auto kept = [&] { return reinterpret_cast<uint64_t (*)(BYTE*)>(code)(tips) == 0x0807060504030201; };
        g_course_tip = 0;
        bool right = !shows() && kept();
        Put32(tips, 0x58, 1), right = right && !shows();
        Put(tips, 0x60, reinterpret_cast<uint64_t>(tip)), right = right && !shows() && kept();
        tip[0x67] = 1, right = right && shows() && kept(), tip[0x67] = 0;
        Put(tip, 0x28, 5), right = right && shows(), Put(tip, 0x28, 0);
        Put(tip, 0x30, 5), right = right && shows() && kept(), Put(tip, 0x30, 0);
        memset(tips, 0, sizeof(tips)), g_course_tip = 1;
        const bool asked = shows() && kept();
        g_course_tip = 0;
        Check(right && asked && !shows(), "course: 1692530 answers as ever, and yes while he is asked; rdx comes back as it was");
        VirtualFree(code, 0, MEM_RELEASE);
    }

    const struct { uint32_t at; const void* fn; } stand[] = {
        {0x22E23F0, reinterpret_cast<const void*>(&ScClose)}, {0x14C1770, reinterpret_cast<const void*>(&ScForget)}, {0x843BF0, reinterpret_cast<const void*>(&ScFind)}, {0x16A21D0, reinterpret_cast<const void*>(&ScNothing)},
        {0x1501720, reinterpret_cast<const void*>(&ScDarken)}, {0x149FF80, reinterpret_cast<const void*>(&ScNothing)}, {0x149FEA0, reinterpret_cast<const void*>(&ScNothing)}, {0x14A67C0, reinterpret_cast<const void*>(&ScCloseMenu)},
        {0xBBE3F0, reinterpret_cast<const void*>(&ScNothing)}, {0xBBE490, reinterpret_cast<const void*>(&ScNothing)}, {0xBBD320, reinterpret_cast<const void*>(&ScPre)}, {kGoDark, reinterpret_cast<const void*>(&ScGoDark)},
        {kGoLight, reinterpret_cast<const void*>(&ScGoLight)}, {kDarkening, reinterpret_cast<const void*>(&ScDarkening)}, {kDarkOrOnTheWay, reinterpret_cast<const void*>(&ScDark)}, {kShowInfo, reinterpret_cast<const void*>(&ScFeed)}, {kFeedQueue, reinterpret_cast<const void*>(&ScFeedAs)}, {0xA3940, reinterpret_cast<const void*>(&ScGiven)}, {0x14A0840, reinterpret_cast<const void*>(&ScBoxSays)},
        {kSetText, reinterpret_cast<const void*>(&NmText)}, {kFreeText, reinterpret_cast<const void*>(&ScNothing)}, {kSameButton, reinterpret_cast<const void*>(&ScSameButton)}, {kMenuIsOpen, reinterpret_cast<const void*>(&ScMenuOpen)},
        {kCourseCan, reinterpret_cast<const void*>(&ScCan)}, {kCourseCanDone, reinterpret_cast<const void*>(&ScCanDone)}};
    constexpr uint32_t kGlobals[] = {kShipManager, kMenuInput, kUiHolder, kFeedHolder, kButtons, 0x623E338, kBaggage};
    static BYTE code[ARRAYSIZE(stand)][14], global[ARRAYSIZE(kGlobals)][8];
    for (size_t i = 0; i < ARRAYSIZE(stand); ++i) memcpy(code[i], img + stand[i].at, 14), StandIn(stand[i].at, stand[i].fn);
    for (size_t i = 0; i < ARRAYSIZE(kGlobals); ++i) memcpy(global[i], img + kGlobals[i], 8);
    static BYTE screen[0x200], feed[0x1000];
    memset(screen, 0, sizeof(screen)), Put(screen, 0x10, reinterpret_cast<uint64_t>(feed)), SetGlobal(kFeedHolder, screen);
    static BYTE regions[0x400];
    SetGlobal(0x623E338, regions);
    static BYTE baggage[0x20], cargo[0x400], rule[0x40];
    static BYTE* rules[1] = {rule};
    memset(cargo, 0, sizeof(cargo)), Put(baggage, 0x10, reinterpret_cast<uint64_t>(cargo)), Put(cargo, 0x378, reinterpret_cast<uint64_t>(rules)), SetGlobal(kBaggage, baggage);
    rule[0x20] = 1, Put32(rule, 0x22, 200);
    for (int i = 0; i < 4; ++i) {
        for (int k = 0; k < 16; ++k) g_sc_entry[i][0x10 + k] = static_cast<BYTE>(i * 16 + k + 1);
        Put(g_sc_point[i], 0x40, reinterpret_cast<uint64_t>(g_sc_entry[i]));
    }
    const Course course_was = g_course;
    const ShipOnes ones_was = g_ship_one;
    const PlayerName name_was = g_names.his[0];
    const LONG64 bits_was = g_echo.s.bits0;
    g_names.his[0] = {}, g_names.his[0].state = 2, strcpy_s(g_names.his[0].text, "Player"), g_echo.s.bits0 = 0;

    static ScPc pc[2];
    static Tables out[2], in[2];
    static Courier way[2], back[2];
    static BYTE empty[8];
    LONG64 now = 9000 * g_echo.freq;
    bool line = true, sound = true;
    int loses = 4;
    uint32_t thrown = 1;
    const auto dice = [&] { return thrown = thrown * 1664525 + 1013904223, thrown >> 16; };
    const auto play = [&](int i, auto f) {
        ScPc& p = pc[i];
        g_sc = &p, g_course = p.course, g_ship_one = p.ones, g_course_window = p.obj, g_course_pressed = p.answer;
        SetGlobal(kShipManager, p.m), SetGlobal(kMenuInput, p.input), SetGlobal(kUiHolder, p.holder), SetGlobal(kButtons, p.pressed);
        f(p);
        p.course = g_course, p.ones = g_ship_one, p.obj = g_course_window, p.answer = g_course_pressed;
    };
    const auto wire = [&](int i) {
        const int j = 1 - i;
        out[i] = {}, in[i] = {}, way[i] = {}, back[i] = {};
        for (Tables* t : {&out[i], &in[i]}) {
            for (int k = 0; k < 17; ++k) t->table[k].first = empty, t->table[k].stride = 8, t->table[k].slots = 1, t->table[k].live = [](const Table&, const BYTE*, int, uint64_t* key) { return *key = 0, false; };
            t->tables = 17;
        }
        pc[j].ones.his[0] = {};
        SetShipOneTableAt(&out[i], pc[i].ones.mine, &pc[i].ones), SetShipOneTableAt(&in[i], pc[j].ones.his, &pc[j].ones);
        return OpenTables(&out[i]) && OpenTables(&in[i]) && out[i].tables == 23 && OpenCourier(&way[i]) && OpenCourier(&back[i]);
    };
    const auto step_pc = [&](int i) {
        play(i, [&](ScPc& p) {
            if (p.open) reinterpret_cast<void (*)(BYTE*)>(img + kCoursePage)(p.page);
            ScPage(p);
            CourseIn c = {};
            c.line = line, c.host = !i, c.world = p.world, c.never = p.never, c.menu = p.in_menu || p.open || p.window, c.map = p.in_map, c.calm = p.calm && !p.fights, c.fights = p.fights, c.stands = line && (pc[1 - i].in_menu || pc[1 - i].open), c.key = p.key, c.tip = p.tip, c.riding = p.riding, c.same_key = p.same_key, c.now = now;
            c.mine = g_ship_one.mine, c.his = g_ship_one.his;
            g_sc_in = c;
            Guarded(&g_course.dead, "the course of the ship", [&] { CourseStep(g_course, c); });
            if (g_course.dead) CourseBroken(g_course, g_ship_one.mine[0], line, now);
            ScGame(p);
        });
    };
    const auto run = [&](int steps) {
        for (int s = 0; s < steps; ++s) {
            now += g_echo.freq / 60;
            for (int i = 0; i < 2; ++i) step_pc(i);
            for (int i = 0; i < 2 && line; ++i) {
                SendTables(&out[i], &way[i]);
                static BYTE packet[4096];
                const int n = PutParcels(&way[i], now, g_echo.freq / 10, packet, sizeof(packet));
                if (!loses || dice() % static_cast<uint32_t>(loses)) sound = GetParcels(&back[i], packet, n, false, true) >= 0 && sound;
                while (const Parcel* q = NextParcel(&back[i])) sound = TakeParcel(&in[i], q->data, q->bytes, 0) && sound, Opened(&back[i]);
                const int a = PutParcels(&back[i], now, g_echo.freq / 10, packet, sizeof(packet));
                GetParcels(&way[i], packet, a, true, false);
            }
        }
    };
    const auto cut = [&] { line = false, pc[0].ones.his[0] = {}, pc[1].ones.his[0] = {}; };
    const auto fresh = [&] {
        line = false, loses = 4, thrown = 1;
        for (ScPc& p : pc) {
            memset(static_cast<void*>(&p), 0, sizeof(p)), new (&p.course) Course, new (&p.ones) ShipOnes;
            p.course.ways.same = &ScSame, p.course.ways.point = &ScPoint, p.course.ways.point_of = &ScPointOf, p.course.ways.may = p.course.ways.may_ask = &ScMay, p.course.ways.may_follow = [](const BYTE*, const char** w) { return *w = "", true; }, p.course.ways.commit = &ScCommit, p.course.ways.hold = &ScHold;
            ScWindowReady(p);
            p.going = -1, p.world = p.may = true, p.host = &p == pc, p.m[0xD0] = 0x55;
            Put(p.m, 0x10, reinterpret_cast<uint64_t>(p.res)), Put(p.res, 0x40, reinterpret_cast<uint64_t>(p.rooms));
            Put(p.listener, 0, reinterpret_cast<uint64_t>(img + 0x32C1D40)), Put(p.listener, 0x10, reinterpret_cast<uint64_t>(p.page)), Put(p.button, 0x130, reinterpret_cast<uint64_t>(p.listener)), Put(p.button, 0x58, reinterpret_cast<uint64_t>(p.page_res));
            Put(p.page, 0xB0, reinterpret_cast<uint64_t>(p.menu)), Put(p.page, 0x58, reinterpret_cast<uint64_t>(p.page_res));
            Put(p.input, 0xA0, reinterpret_cast<uint64_t>(p.box)), Put(p.input, 0xD0, reinterpret_cast<uint64_t>(p.keys));
            Put(p.holder, 0, reinterpret_cast<uint64_t>(p.ui)), Put(p.holder, 0x90, reinterpret_cast<uint64_t>(p.fader)), Put(p.holder, 0xD8, reinterpret_cast<uint64_t>(p.pressed)), p.fader[0x10] = 7;
            static BYTE lists[2][72];
            Put(lists[&p - pc], 48, reinterpret_cast<uint64_t>(p.menu)), Put(p.ui, 0x19C0, reinterpret_cast<uint64_t>(lists[&p - pc]));
            Put(p.ui, 0x19B8, reinterpret_cast<uint64_t>(p.root)), p.root[0x18] = 1, Put(p.root, 0x10, reinterpret_cast<uint64_t>(p.look));
        }
        const bool ok = wire(0) && wire(1);
        line = true, run(80);
        return ok;
    };
    const auto press = [&](int i, bool yes) { play(i, [&](ScPc& p) { p.yes += yes; if (Rd<uint64_t>(p.box, 0x48)) reinterpret_cast<void (*)(BYTE*)>(img + (yes ? 0x1516CA0 : 0x1516C40))(p.button); }); };
    const auto asks = [&](int i, int where) { ScPick(pc[i], where), run(3), press(i, true); };
    const auto hold = [&](int i, int steps) {
        for (int s = 0; s < 300 && pc[1 - i].ones.mine[0].ask && pc[i].course.question != pc[1 - i].ones.mine[0].ask; ++s) run(1);
        pc[i].key = false, run(5), pc[i].key = true, run(steps), pc[i].key = false, run(5); };
    const auto last = [&](int i) { return pc[i].lines ? pc[i].said[(pc[i].lines - 1) % 8] : ""; };
    const auto says = [&](int i, const char* words) {
        char text[200];
        _snprintf_s(text, _TRUNCATE, words, "Player");
        return !strcmp(last(i), text);
    };
    const auto question = [&](int i) { return Rd<uint64_t>(pc[i].box, 0x48) != 0; };
    const auto still = [&](int i) { return !pc[i].commits && pc[i].going < 0 && !pc[i].at && !(pc[i].menu[0x20] & 1) && !Rd<uint32_t>(pc[i].m, 0xC0) && pc[i].m[0xD0] == 0x55 && !pc[i].black && !pc[i].wrong; };
    const auto idle = [&](int i) { const Course& c = pc[i].course; return c.mine == CourseMine::None && c.his == CourseHis::None && !pc[i].ones.mine[0].ask && !pc[i].ones.mine[0].answer && !pc[i].ones.mine[0].says && c.way == 1; };
    const auto both_at = [&](int where) { return pc[0].at == where && pc[1].at == where && pc[0].commits == 1 && pc[1].commits == 1 && !pc[0].wrong && !pc[1].wrong; };
    const auto shown = [&](const char* what, bool ok) {
        if (!ok) for (int i = 0; i < 2; ++i) printf("  course: %s: %s: at %d, commits %d (by the mod %d), question %d, mine %d his %d, way %ld, ask %u answer %u says %u, black %d, lines %d \"%s\", last: %s, wrong %d %s\n", what, i ? "guest" : "host", pc[i].at, pc[i].commits, pc[i].by_mod, question(i), static_cast<int>(pc[i].course.mine),
            static_cast<int>(pc[i].course.his), pc[i].course.way, pc[i].ones.mine[0].ask, pc[i].ones.mine[0].answer, pc[i].ones.mine[0].says, pc[i].black, pc[i].lines, last(i), pc[i].course.why, pc[i].wrong, g_sc_wrong);
        return ok;
    };

    fresh(), cut(), run(5), asks(1, 1), run(300);
    Check(shown("alone", pc[1].at == 1 && pc[1].commits == 1 && !pc[1].open && !pc[1].lines && !pc[1].course.asks && !pc[0].at && !pc[0].lines), "course: nobody on the line: his yes is the game's, and nobody is told anything");

    for (int from = 0; from < 2; ++from) {
        const int to = 1 - from;
        const bool wired = fresh();
        asks(from, 1), run(120);
        const bool waits = question(from) && still(from) && still(to) && !strcmp(pc[from].box_says, "Waiting for Player to agree to the course.") && !pc[from].lines && says(to, course_words::kAsked) && pc[to].lines == 1 && pc[to].course.tip && !pc[from].course.tip;
        press(from, true), press(from, true), run(30);
        const bool again = question(from) && still(from) && !pc[from].lines;
        hold(to, 80), run(60);
        const bool begun = !question(from) && !pc[to].course.tip;
        run(500);
        Check(shown("agreed", wired && waits && again), from ? "course: the guest's yes is held: nothing of the ship is touched on either PC, the host is asked once; pressing again changes nothing"
                                                             : "course: the host's yes is held: nothing of the ship is touched on either PC, the guest is asked once; pressing again changes nothing");
        Check(shown("agreed", begun && both_at(1) && !pc[from].by_mod && pc[to].by_mod == 1 && !pc[to].black && !pc[to].dark_first && !pc[from].open && idle(from) && idle(to) && pc[from].ones.mine[0].go == 1 && !pc[to].ones.mine[0].go),
              from ? "course: the host holds the map key: both ships fly once, the host's by the mod and without a black screen; afterwards all is as before" : "course: the guest holds the map key: both ships fly once; afterwards all is as before");
    }
    asks(0, 2), run(60), hold(1, 80), run(500);
    Check(shown("second", pc[0].at == 2 && pc[1].at == 2 && pc[0].commits == 2 && pc[1].commits == 2 && idle(0) && idle(1)), "course: then the other one asks, and it works again");

    fresh(), asks(0, 1), run(60);
    pc[1].key = false, run(5), pc[1].key = true;
    for (int s = 0; s < 200 && !pc[0].commits; ++s) {
        run(1);
        if (pc[1].commits > pc[0].commits) pc[1].wrong = 1;
    }
    Check(shown("order", pc[0].commits == 1 && !pc[1].commits && !pc[1].wrong), "course: the ship of the one who agreed moves after the asker's, never before");

    fresh(), pc[1].aboard = true, asks(0, 1), run(60), hold(1, 80), run(600);
    Check(shown("deck", both_at(1) && pc[1].dark_first == 1 && pc[1].player_at == 1 && !pc[1].black && !pc[1].bright && idle(1)), "course: he is on the deck: first the black screen, then he goes with the ship; the game itself gives the light back");
    fresh(), pc[1].room = true, asks(0, 1), run(60), hold(1, 80), run(600);
    Check(shown("room", both_at(1) && pc[1].dark_first == 1 && pc[1].player_at == 1 && !pc[1].black && pc[1].bright == 1 && idle(1)), "course: he is in the ship's room: the game leaves the black there, and the mod gives the light back once he has arrived");
    fresh(), pc[1].aboard = pc[1].no_light = true, asks(0, 1), run(60), hold(1, 80), run(700);
    Check(shown("no light", both_at(1) && !pc[1].black && pc[1].bright == 1 && idle(1)), "course: the game leaves the black on the deck after all: the mod gives the light back after three seconds");
    fresh(), pc[1].aboard = true, pc[1].refuses = true, asks(0, 1), run(60), hold(1, 80), run(400);
    Check(shown("did not move", pc[0].at == 1 && !pc[1].at && !pc[1].black && pc[1].bright == 1 && pc[1].course.failed == 1 && pc[1].course.way == 2), "course: the commit itself refuses, although all was asked before: no black screen is left, the log counts it, and no new course meanwhile");
    run(121 * 60);
    Check(shown("two minutes", idle(0) && pc[1].course.mine == CourseMine::None && pc[1].course.his == CourseHis::None && pc[0].course.too_long == 1), "course: after two minutes without both arriving, courses are allowed again");

    fresh(), asks(0, 1), run(29 * 60);
    const bool still_open = question(0) && !pc[0].closed;
    run(240);
    Check(shown("no answer", still_open && !question(0) && pc[0].closed == 1 && pc[0].forgot == 1 && still(0) && still(1) && says(0, course_words::kNo) && says(1, course_words::kAsked) && idle(0) && idle(1)),
          "course: no answer for 30 s: the game's own no, nothing has happened to a ship");
    hold(1, 120), run(60);
    Check(shown("too late", still(0) && still(1) && idle(0) && idle(1)), "course: a yes that comes too late moves nothing");
    fresh(), asks(1, 1), run(60), press(1, false), run(320);
    const bool taken = !question(1) && pc[1].closed == 1 && pc[1].forgot == 1 && pc[0].lines == 1 && !pc[0].course.tip;
    hold(0, 120), run(60);
    Check(shown("taken back", taken && still(0) && still(1) && idle(0) && idle(1)), "course: he takes it back with the game's own No: holding the key does nothing any more, and no line is shown that was not approved");
    fresh(), pc[1].never = true, asks(0, 1), run(320);
    Check(shown("not now", !question(0) && still(0) && still(1) && says(0, course_words::kNotNow) && !pc[1].lines && idle(0) && idle(1)), "course: he is in a scene, a room, loading or dead: not now, at once, and he sees nothing");
    fresh(), pc[1].riding = pc[1].same_key = true, asks(0, 1), run(320);
    Check(shown("same key", !question(0) && still(0) && !pc[1].lines && idle(1)), "course: in a vehicle, and his map key is also the one to get off: not now, he is not asked to hold it");
    fresh(), pc[1].riding = true, asks(0, 1), run(60), hold(1, 80), run(500);
    Check(shown("rides", both_at(1) && pc[1].course.holds_riding == 1), "course: in a vehicle with two keys: he can agree, and the log counts it");
    fresh(), asks(0, 1), run(60), pc[1].never = true, run(320);
    Check(shown("scene comes", !question(0) && still(0) && still(1) && says(0, course_words::kNotNow)), "course: a scene begins while he is asked: not now");
    fresh(), asks(0, 1), run(60);
    play(1, [&](ScPc&) { g_course.his = CourseHis::Agreed, g_ship_one.mine[0].answer = g_course.question, g_ship_one.mine[0].says = 2; }), run(320);
    Check(shown("no", !question(0) && still(0) && still(1) && says(0, course_words::kNo)), "course: his no is the game's own no");

    Check(!strcmp(course_words::kAsked, "%s wants to set a course for the DHV Magellan. Hold the map button to agree.") && !strcmp(course_words::kWaiting, "Waiting for %s to agree to the course.") &&
              !strcmp(course_words::kNo, "%s did not agree to the course.") && !strcmp(course_words::kNotNow, "%s cannot answer right now."),
          "course: its words are the four expected ones");
    fresh(), g_names.his[0].state = 1, asks(0, 1), run(60), hold(1, 120), run(60);
    const bool unnamed = question(0) && still(0) && still(1) && !pc[0].lines && !pc[1].lines && !pc[1].course.tip && pc[0].course.unsaid == 1;
    g_names.his[0].state = 2, run(10);
    const bool named = pc[1].lines == 1 && says(1, course_words::kAsked) && pc[1].course.tip;
    hold(1, 80), run(500);
    Check(shown("no name", unnamed && named && both_at(1)), "course: as long as his name is not known he is not asked, and a held key is no yes; then he is");

    fresh(), pc[1].key = true, asks(0, 1), run(200);
    const bool was_down = still(0) && question(0);
    hold(1, 4), run(500);
    Check(shown("key", was_down && both_at(1)), "course: a key that was down before he was asked is no yes; let go and touched for a moment it is one");
    fresh(), pc[1].tip = true, asks(0, 1), run(60), hold(1, 4), run(500);
    Check(shown("tip", both_at(1) && pc[1].course.tips == 1), "course: a tip of the game that waits for the same key does not take his yes away");
    fresh(), asks(0, 1), run(60 * 20);
    const int again_said = pc[1].lines;
    hold(1, 4), run(500);
    Check(shown("again", again_said == 3 && both_at(1)), "course: as long as he is asked the line comes again every eight seconds");
    fresh(), pc[1].in_menu = true, asks(0, 1), run(60);
    const bool later = !pc[1].lines && !pc[1].course.tip && question(0);
    hold(1, 120);
    const bool not_there = question(0) && still(0);
    pc[1].in_menu = false, run(10);
    const bool now_asked = says(1, course_words::kAsked) && pc[1].course.tip;
    pc[1].in_menu = true, run(100);
    const bool opened = question(0) && pc[1].course.opened_on == 1 && !pc[1].course.tip;
    pc[1].key = false, pc[1].in_menu = false, run(5), hold(1, 80), run(500);
    Check(shown("menu", later && not_there && now_asked && opened && pc[1].lines == 2 && both_at(1)), "course: in a menu he is not asked, and a held key there is no yes; asked when he is out, again after every menu that is not his map; it is counted");

    fresh(), pc[0].may = false, asks(0, 1), run(320);
    const bool mine_first = !question(0) && still(0) && still(1) && !pc[1].lines && idle(0);
    fresh(), pc[1].may = false, asks(0, 1), run(320);
    const bool his_first = !question(0) && still(0) && still(1) && !pc[1].lines && says(0, course_words::kNotNow);
    fresh(), asks(0, 1), run(60), pc[1].may = false, hold(1, 80), run(320);
    const bool his_yes = !question(0) && still(0) && still(1) && says(0, course_words::kNotNow) && pc[1].course.said_yes == 0;
    fresh(), asks(0, 1), run(60), pc[0].may = false, hold(1, 80), run(60);
    const bool my_yes = !question(0) && still(0) && still(1) && pc[0].course.yes == 1 && idle(0) && idle(1);
    Check(shown("may not", mine_first && his_first && his_yes && my_yes), "course: one of the two ships may not move, at the question or at the yes: no ship moves");
    fresh(), pc[1].at = 2, run(320), asks(0, 1), run(320);
    Check(shown("two places", !question(0) && !pc[0].commits && !pc[1].commits && !pc[1].lines), "course: the two ships are not at one place yet: no course");
    fresh(), asks(0, 3), run(320);
    Check(shown("unknown place", !question(0) && !pc[0].commits && !pc[1].lines), "course: a place that is not in the list: no course");

    Check(img[0x13C6E13] == 0xB2 && img[0x13C6E14] == 1 && img[0x13C6E3F] == 0xE8 && 0x13C6E44 + Rd<int>(img, 0x13C6E40) == static_cast<int>(kAskWindow),
          "course: the game's own question while one plays holds the game: its first u8 is 1");
    const auto window = [&](int i) { return pc[i].window && !strcmp(pc[i].asked_in, "Player wants to set a course for the DHV Magellan."); };
    const auto closed_all = [&] { return !pc[0].window && !pc[1].window && !question(0) && !question(1) && !pc[0].root[0xB1] && !pc[1].root[0xB1] && !pc[0].hands_held && !pc[1].hands_held; };
    for (int from = 0; from < 2; ++from) {
        const int to = 1 - from;
        fresh(), pc[to].calm = true, asks(from, 1);
        const bool at_once = !strcmp(pc[from].box_says, "Waiting for Player to agree to the course.") && pc[from].boxes == 1;
        run(20 * 60);
        const bool stays = window(to) && pc[to].windows == 1 && pc[to].hands_held && pc[to].hands_times == 1 && !pc[to].lines && !pc[from].lines && !pc[from].hands_held && !pc[to].course.tip && question(from) && still(0) && still(1);
        play(to, [](ScPc& p) { ScAnswer(p, true); }), run(500);
        Check(shown("window yes", at_once && stays && both_at(1) && closed_all() && pc[to].course.by_window == 1), "course: he is asked in the game's own question window, with the approved words; it stays for as long as he is asked; the asker reads in his own that he waits; Yes: both fly");
    }
    fresh(), pc[1].calm = true, asks(0, 1), run(60), play(1, [](ScPc& p) { ScAnswer(p, false); }), run(60);
    const bool told_no = question(0) && !strcmp(pc[0].box_says, "Player did not agree to the course.");
    run(200);
    Check(shown("window no", told_no && closed_all() && still(0) && still(1) && pc[1].course.said_no == 1 && idle(0) && idle(1)), "course: No in the window: the asker reads it for two seconds, then the game's own no; no ship moves");
    fresh(), pc[1].calm = true, asks(0, 1), run(60), hold(1, 4), run(500);
    Check(shown("window, key", both_at(1) && closed_all() && pc[1].taken_away == 1), "course: the map key is a yes under the window too, and the window goes");
    for (int late : {6, 45}) {
        fresh(), asks(0, 1);
        int steps = 0;
        while (pc[1].course.his != CourseHis::Shown && ++steps < 600) run(1);
        run(6), hold(1, late), pc[1].in_menu = pc[1].in_map = true, run(30);
        const bool no_yes = steps < 600 && still(0) && still(1) && !pc[1].course.said_yes && question(0);
        pc[1].in_menu = pc[1].in_map = false, run(120), hold(1, 4), run(500);
        Check(shown("early", no_yes && both_at(1)), late < 10 ? "course: the map key in the moment the words come is no yes; pressed again it is" : "course: the same when it is let go later: neither the key nor the map that opens is a yes");
    }
    fresh(), pc[1].calm = true, asks(0, 1), run(60);
    const bool was_there = window(1) && pc[1].hands_held;
    press(0, false), run(60);
    Check(shown("window, taken back", was_there && closed_all() && still(0) && still(1) && pc[0].course.back == 1 && pc[1].taken_away == 1), "course: the asker's own No works at any time, and the window goes from the other one's screen");
    fresh(), pc[1].calm = true, asks(0, 1), run(60), cut(), run(60);
    Check(shown("window, line gone", closed_all() && still(0) && still(1)), "course: the line goes: no window stays on his screen");
    fresh(), pc[1].calm = pc[1].no_window = true, asks(0, 1), run(5 * 60);
    const bool none_came = !pc[1].windows && !pc[1].hands_times && pc[1].course.no_windows == 1 && !pc[1].root[0xB1] && pc[1].course.tip;
    hold(1, 4), run(500);
    const bool with_line = both_at(1);
    asks(0, 2), run(60), hold(1, 4), run(500);
    Check(shown("no window", none_came && with_line && pc[1].at == 2 && pc[1].course.no_windows == 1), "course: the window does not come: after three seconds it is taken back, the line and the key do, and it is not tried again");
    fresh(), asks(0, 1), run(90), pc[1].in_menu = pc[1].in_map = true, run(60), pc[1].in_menu = pc[1].in_map = false, run(500);
    Check(shown("map", both_at(1) && pc[1].course.by_map == 1), "course: his map opens while he is asked, and nobody saw a press: that is his yes");
    fresh(), pc[1].in_menu = pc[1].in_map = pc[1].calm = true, asks(0, 1), run(60 * 60);
    const bool waits_long = question(0) && !pc[1].lines && !pc[1].windows && still(0);
    pc[1].in_menu = pc[1].in_map = false, run(30);
    const bool out_now = window(1);
    play(1, [](ScPc& p) { ScAnswer(p, true); }), run(500);
    Check(shown("asked in his map", waits_long && out_now && both_at(1)), "course: he was in his map for a minute when he was asked: the asker waits, that is no yes, and he is asked as soon as he is out");
    fresh(), pc[1].in_menu = true, asks(0, 1), run(121 * 60);
    const bool not_yet = question(0);
    run(33 * 60);
    Check(shown("in a menu for good", not_yet && !question(0) && still(0) && still(1) && idle(0)), "course: he stays in his menu: after two minutes his thirty seconds run, then the asker is free again");
    fresh(), pc[1].calm = true, asks(0, 1), run(60), pc[1].never = true, run(320);
    Check(shown("window, scene", closed_all() && still(0) && still(1) && says(0, course_words::kNotNow)), "course: a scene begins under the window: it goes, and the asker reads why");
    fresh(), g_names.his[0].state = 1, pc[1].may = false, pc[0].ones.his[0].state = 1;
    play(0, [&](ScPc&) { g_ship_one.his[0].state = 1; CourseIn c = {}; c.line = c.host = c.world = true, c.now = now, c.mine = g_ship_one.mine, c.his = g_ship_one.his; CourseStep(g_course, c); });
    ScPick(pc[0], 1), press(0, true), run(30);
    const bool wordless = !question(0) && !pc[0].lines && still(0);
    g_names.his[0].state = 2, run(30);
    Check(shown("no name yet", wordless && pc[0].lines == 1 && says(0, course_words::kNotNow)), "course: turned away while he loads and his name is not known: it is said as soon as it is");
    fresh(), pc[1].never = true, asks(0, 1), run(60);
    const bool says_why = question(0) && !strcmp(pc[0].box_says, "Player cannot answer right now.");
    run(320);
    Check(shown("why", says_why && !question(0) && still(0)), "course: a course that cannot be asked says so in the question itself before it closes");

    const auto refused = [&](int from, int lines) { return !question(from) && still(0) && still(1) && says(from, course_words::kNotNow) && pc[1 - from].lines == lines && idle(0) && idle(1); };
    fresh(), pc[1].aboard = true, pc[0].cannot = 1, asks(1, 1), run(320);
    const bool not_in_use = refused(1, 0);
    fresh(), pc[0].near_it = true, asks(1, 1), run(320);
    const bool beside = refused(1, 0);
    fresh(), pc[1].aboard = true, pc[1].cannot = 1, asks(0, 1), run(320);
    const bool his_cargo = refused(0, 0);
    fresh(), pc[1].aboard = pc[1].outside = true, asks(0, 1), run(320);
    const bool left_behind = refused(0, 0);
    Check(shown("cannot", not_in_use && beside && his_cargo && left_behind && pc[1].asked == 1 && pc[1].let_go == 1), "course: his game would not let the ship go to that place (not in use, he stands beside it, his cargo, he would be left behind): not now, and no ship flies");
    fresh(), pc[1].aboard = true, asks(1, 1), run(60), pc[0].near_it = true, hold(0, 80), run(320);
    const bool beside_later = refused(1, 1) && !pc[0].course.said_yes;
    fresh(), asks(0, 1), run(60), pc[1].aboard = true, pc[1].cannot = 1, hold(1, 80), run(320);
    Check(shown("cannot, at the yes", beside_later && refused(0, 1)), "course: the same when it comes up between the question and his yes");
    fresh(), pc[1].cannot = 1, pc[1].near_it = true, asks(0, 1), run(60), hold(1, 80), run(500);
    Check(shown("only the place", both_at(1) && idle(0) && idle(1)), "course: the guest who is not aboard: only his ship's place changes, and the game's check does not hold that up");
    BYTE entry_was[16];
    memcpy(entry_was, g_sc_entry[2] + 0x10, 16);
    bool story = true;
    for (uint32_t at : {0x32020E8u, 0x3202828u}) memcpy(g_sc_entry[2] + 0x10, img + at, 16), fresh(), asks(0, 2), run(320), story = story && refused(0, 0);
    memcpy(g_sc_entry[2] + 0x10, entry_was, 16);
    Check(shown("story", story), "course: one of the two places of the story: not now");
    Put32(g_sc_point[2], 0x48, 200);
    fresh(), pc[1].aboard = true, asks(0, 2), run(320);
    const bool no_rule = shown("no rule", refused(0, 0));
    Put32(cargo, 0x370, 1), fresh(), pc[1].aboard = true, asks(0, 2), run(60), hold(1, 80), run(600);
    Check(shown("region", no_rule && both_at(2)), "course: he is aboard, and the place is in another region: only when the game has a rule for his cargo");
    Put32(cargo, 0x370, 0), Put32(g_sc_point[2], 0x48, 0);

    const auto agrees_then_busy = [&](int i) {
        pc[i].key = true;
        for (int s = 0; s < 200 && pc[i].course.his != CourseHis::Agreed; ++s) run(1);
        pc[i].key = pc[i].may = false;
    };
    for (int in_ship = 0; in_ship < 2; ++in_ship) {
        fresh(), pc[0].aboard = in_ship != 0, asks(1, 1), run(60), agrees_then_busy(0), run(500);
        const bool waits = pc[1].at == 1 && !pc[0].at && !pc[0].commits && !pc[0].black && pc[0].course.his == CourseHis::Darkens && pc[0].course.way == 2;
        run(180 * 60), asks(1, 2), run(200), asks(0, 2), run(200);
        const bool closed = !question(0) && !question(1) && pc[1].commits == 1 && !pc[0].commits && !pc[0].black && !pc[0].bright && pc[0].course.his == CourseHis::Darkens;
        pc[0].open = pc[1].open = false, pc[0].may = true, run(500);
        Check(shown("busy after the go", waits && closed && both_at(1) && pc[0].by_mod == 1 && pc[0].dark_first == in_ship && !pc[0].black && idle(0) && idle(1) && pc[0].course.waited > 180),
              in_ship ? "course: the same when he is aboard: the black screen comes only then" : "course: he said yes and may not move for three minutes after the go: his ship follows as soon as it may; no new course meanwhile");
    }
    fresh(), pc[1].aboard = true, asks(0, 1), run(60), hold(1, 1);
    for (int s = 0; s < 300 && pc[1].black != 1; ++s) run(1);
    pc[1].may = false, run(120);
    const bool light_again = pc[1].bright == 1 && !pc[1].black && !pc[1].commits && pc[1].course.his == CourseHis::Darkens;
    pc[1].may = true, run(600);
    Check(shown("between", light_again && both_at(1) && pc[1].dark_first == 1 && !pc[1].black && idle(0) && idle(1)), "course: something comes between while it gets dark: light again, and he follows later");
    fresh(), asks(1, 1), run(60), agrees_then_busy(0), run(400);
    const bool owes = pc[1].at == 1 && !pc[0].commits && pc[0].course.his == CourseHis::Darkens;
    pc[1].at = 0, run(60), pc[0].may = true, run(121 * 60);
    Check(shown("together again", owes && !pc[0].at && !pc[0].commits && idle(0) && idle(1)), "course: the two ships are at one place again before his could follow: the flight is over, and none comes late");
    fresh(), asks(1, 1), run(60), agrees_then_busy(0), run(400), cut(), run(5), pc[0].may = true, run(300);
    Check(shown("owed, line gone", pc[1].at == 1 && still(0) && pc[0].course.his == CourseHis::None && !pc[0].course.way), "course: the line goes while his ship still waits: it stays where it is");

    fresh(), asks(0, 1), run(60), pc[0].gap = true, hold(1, 80), run(500);
    Check(shown("gap", !pc[0].gap && both_at(1) && pc[0].ones.mine[0].go == 1 && idle(0) && idle(1)), "course: the mod's step in the middle of the game's yes: the course goes on, and the other one gets his go");

    fresh(), pc[1].aboard = pc[1].breaks = true, asks(0, 1), run(60), hold(1, 80), run(400);
    Check(shown("breaks in the dark", pc[1].course.dead && !pc[1].commits && !pc[1].black && pc[1].bright == 1 && !pc[1].course.dark && !pc[1].wrong), "course: a fault while the mod has made it dark: the light comes back");
    fresh(), pc[1].room = pc[1].breaks_flying = true, asks(0, 1), run(60), hold(1, 80);
    for (int s = 0; s < 300 && !pc[1].course.dead; ++s) run(1);
    run(20);
    const bool under_way = pc[1].course.dead && pc[1].going == 1 && pc[1].black == 2 && !pc[1].bright;
    run(300);
    Check(shown("breaks in the flight", under_way && pc[1].at == 1 && !pc[1].black && pc[1].bright == 1), "course: a fault while he flies: the light comes when the travel is over, not before");
    fresh(), asks(0, 1), run(60), play(0, [](ScPc&) { g_course.dead = 1; }), run(320);
    const bool let_go = !question(0) && pc[0].closed == 1 && still(0) && still(1) && !pc[0].ones.mine[0].ask;
    hold(1, 120), asks(0, 1), run(120);
    const bool never_alone = !question(0) && still(0) && still(1);
    cut(), run(5), asks(0, 1), run(300);
    Check(shown("broken, on the line", let_go && never_alone && pc[0].at == 1), "course: a fault while he waits for the yes: the game's own no, and no course at all as long as the other one is on the line; alone it is the game's again");

    fresh(), ScPick(pc[0], 1), ScPick(pc[1], 2), run(3), press(0, true), press(1, true), run(60);
    const bool one = question(0) && !question(1) && still(0) && still(1) && pc[1].open && !pc[1].lines && pc[0].course.mine == CourseMine::Asks && pc[1].course.mine == CourseMine::None;
    pc[1].open = false, run(20);
    const bool hosts = says(1, course_words::kAsked);
    hold(1, 80), run(500);
    Check(shown("both", one && hosts && both_at(1)), "course: both ask at once: the host's stands, the guest is asked, and both fly to the host's place");
    fresh(), asks(1, 2), run(60);
    const bool host_is_asked = says(0, course_words::kAsked);
    asks(0, 1), run(60);
    const bool turned = question(0) && !question(1) && still(1);
    pc[1].open = false, run(20), hold(1, 80), run(500);
    Check(shown("host over guest", host_is_asked && turned && both_at(1)), "course: the host is asked and sets a course of his own: his stands");
    fresh(), asks(0, 1), run(60), asks(1, 2), run(320);
    Check(shown("guest over host", question(0) && !question(1) && still(1) && says(1, course_words::kNotNow) && pc[1].course.turned == 1), "course: the guest is asked and sets one of his own: the game's own no at once");

    fresh(), pc[1].aboard = true, asks(0, 1), run(60), hold(1, 80);
    for (int s = 0; s < 200 && pc[0].at != 1; ++s) run(1);
    const bool only_his = pc[0].at == 1 && pc[1].at == 0;
    asks(0, 2), run(130);
    const bool too_soon = only_his && !question(0) && pc[0].commits == 1;
    run(600), asks(0, 2), run(60);
    Check(shown("in flight", too_soon && question(0) && pc[0].course.mine == CourseMine::Asks), "course: his ship is there and mine not yet: no new course; when both have arrived, again");

    fresh(), asks(0, 1), run(60), cut(), run(5);
    const bool asked_gone = !question(0) && pc[0].closed == 1;
    hold(1, 120), run(60);
    Check(shown("line 1", asked_gone && still(0) && still(1) && pc[1].course.his == CourseHis::None && pc[1].lines == 1), "course: the line goes while he is asked: the game's own no, and holding the key moves nothing");
    fresh(), loses = 0, asks(0, 1), run(60);
    play(1, [&](ScPc&) { CourseAnswer(g_course, g_ship_one.mine[0], 1, "test"); });
    for (int s = 0; s < 20 && pc[0].course.mine != CourseMine::Agreed; ++s) run(1);
    const bool agreed = pc[0].course.mine == CourseMine::Agreed && question(0) && pc[0].course.verdict == kCourseLet;
    cut(), pc[0].open = false, run(1), pc[0].open = true, run(5);
    Check(shown("line 2", agreed && !question(0) && pc[0].closed == 1 && still(0) && still(1) && pc[0].course.mine == CourseMine::None && pc[1].course.his == CourseHis::None), "course: the line goes after the yes and before the game went on: the game's own no, no ship moves");
    fresh(), loses = 0, asks(0, 1), run(60);
    play(1, [&](ScPc&) { CourseAnswer(g_course, g_ship_one.mine[0], 1, "test"); });
    for (int s = 0; s < 20 && question(0); ++s) run(1);
    const bool given = !question(0) && !pc[0].commits && pc[0].course.let == 1;
    cut(), run(500);
    Check(shown("line 3", given && pc[0].at == 1 && pc[0].course.alone == 1 && still(1) && pc[1].course.his == CourseHis::None && pc[0].course.mine == CourseMine::None && pc[0].course.way == 0),
          "course: the line goes after the game went on, which cannot be stopped: the asker flies, as he does alone; the other ship stays");
    fresh(), loses = 0, pc[1].aboard = true, asks(0, 1), run(60), hold(1, 1);
    for (int s = 0; s < 200 && pc[1].course.his != CourseHis::Darkens; ++s) run(1);
    run(2);
    const bool darkens = pc[1].black == 1 && !pc[1].commits && pc[0].commits == 1;
    cut(), run(500);
    Check(shown("line 4", darkens && pc[0].at == 1 && !pc[1].commits && !pc[1].at && !pc[1].black && pc[1].bright == 1), "course: the line goes after the go, before the other ship moved: it stays, and no black screen is left");
    fresh(), pc[1].room = true, asks(0, 1), run(60), hold(1, 80);
    for (int s = 0; s < 300 && !pc[1].commits; ++s) run(1);
    run(20), cut();
    const bool flying = pc[1].going == 1 && pc[1].black == 2;
    run(500);
    Check(shown("line 5", flying && both_at(1) && !pc[1].black && pc[1].bright == 1 && pc[0].course.mine == CourseMine::None && pc[1].course.his == CourseHis::None && pc[1].course.way == 0), "course: the line goes in the flight: each ends his own, with the light back");
    const bool wired_again = wire(0) && wire(1);
    line = true, run(320), pc[1].room = false, asks(1, 2), run(60), hold(0, 80), run(500);
    Check(shown("line again", wired_again && pc[0].at == 2 && pc[1].at == 2 && idle(0) && idle(1)), "course: a new line after it: a course works as before");

    fresh(), asks(0, 1), run(60), pc[0].open = false, run(100);
    const bool gone = pc[0].course.mine == CourseMine::None && !pc[0].ones.mine[0].ask && still(1) && !pc[1].course.tip && pc[1].lines == 1;
    pc[0].open = true, run(5);
    Check(shown("menu gone", gone && !question(0) && still(0)), "course: the menu does not run any more: the question is over for both, and when it runs again the game says no");
    fresh(), asks(0, 1), run(60), Put(pc[0].box, 0x48, 0), run(30);
    Check(shown("box gone", idle(0) && still(0) && still(1) && !pc[1].course.tip && pc[1].lines == 1), "course: the question on his screen goes away in another way: taken back");
    fresh(), loses = 0, asks(0, 1), run(60), pc[1].key = true;
    for (int s = 0; s < 200 && !pc[0].course.let; ++s) run(1);
    pc[1].key = false, pc[0].open = false, memset(pc[0].menu + 0x20, 0, 16), run(30);
    Check(shown("wiped", pc[0].course.mine == CourseMine::None && !pc[0].commits && !pc[1].commits && idle(1)), "course: he agreed, but the menu was closed before the ship moved: the other ship stays too");
    fresh(), loses = 0, asks(0, 1), run(60);
    pc[1].key = false, run(5), pc[1].key = true;
    for (int s = 0; s < 200 && pc[0].menu[0x24] != 5; ++s) run(1);
    Put32(pc[0].m, 0xC0, 0x40), pc[0].look[0x14C] = 3, run(3);
    const bool passed = pc[0].course.missed == 1;
    Put32(pc[0].m, 0xC0, 0), run(100);
    Check(shown("passed by", passed && !pc[0].commits && !pc[1].commits && !pc[1].at && idle(1)), "course: the game passes the ship by, because it is still moving: the other ship stays too");

    fresh();
    bool plain = true;
    for (int kind : {3, 4}) ScPick(pc[0], 1, kind), run(2), press(0, true), plain = plain && !question(0) && still(0), run(2);
    ScPick(pc[0], 1, 2), Put32(pc[0].menu, 0x44, 0x10), press(0, true);
    plain = plain && pc[0].menu[0x25] == 1 && !question(0) && !pc[0].course.asks;
    ScPick(pc[0], 1, 1), run(2), press(0, true), run(30);
    Check(shown("other questions", plain && question(0) && pc[0].course.asks == 1 && pc[0].course.mine == CourseMine::Asks), "course: too close or too little is the game's own no, forbidden cargo asks its second question, and only that yes is held");
    fresh(), pc[0].ones.his[0].state = 1, run(0);
    play(0, [&](ScPc&) { g_ship_one.his[0].state = 1; CourseIn c = {}; c.line = c.host = c.world = true, c.now = now, c.mine = g_ship_one.mine, c.his = g_ship_one.his; CourseStep(g_course, c); });
    ScPick(pc[0], 1), press(0, true), run(200);
    Check(shown("not there", pc[0].course.turned == 1 && !question(0) && still(0)), "course: he is on the line but his ship is not known yet: the game's own no, never a flight alone");
    Check(sound, "course: everything that was sent was understood");

    ShipOne odd = {};
    odd.state = 2;
    bool good = !GoodShipOne(odd);
    odd.point[0] = 1, good = good && GoodShipOne(odd);
    odd.ask = 1, good = good && !GoodShipOne(odd), odd.to[3] = 1, good = good && GoodShipOne(odd), odd.says = 1, good = good && !GoodShipOne(odd), odd.answer = 1, good = good && GoodShipOne(odd);
    odd.says = 4, good = good && GoodShipOne(odd), odd.says = 5, good = good && !GoodShipOne(odd), odd.says = 0, odd.down = 6, good = good && !GoodShipOne(odd), odd.down = 0, odd.moving = 2, good = good && !GoodShipOne(odd), odd.moving = 0, odd.aboard = 8;
    Check(good && !GoodShipOne(odd), "course: a course to nowhere, or an answer to nothing, is refused");

    fresh(), pc[1].calm = true, asks(0, 1), run(60);
    const bool held_first = window(1) && pc[1].hands_held;
    pc[1].fights = true, run(2);
    const bool free_at_once = !pc[1].hands_held;
    run(120);
    const bool line_stays = !pc[1].window && !question(1) && !pc[1].root[0xB1] && question(0) && still(0) && still(1) && pc[1].course.by_fight == 1 && pc[1].course.tip && pc[1].lines == 1 && says(1, course_words::kAsked);
    pc[1].fights = false, run(300);
    const bool not_again = pc[1].windows == 1 && !pc[1].hands_held;
    hold(1, 4), run(500);
    Check(shown("window, fight", held_first && free_at_once && line_stays && not_again && both_at(1)), "course: a fight begins under the window: his hands are free at once, the window goes and does not come back, the line stays and the map key is still a yes");
    fresh(), pc[1].calm = true, asks(0, 1), run(60);
    const bool held_then = pc[1].hands_held;
    pc[1].never = true, run(2);
    const bool hands_go = !pc[1].hands_held;
    run(300);
    Check(shown("window, scene", held_then && hands_go && closed_all() && still(0) && still(1)), "course: a scene, loading or death under the window: his hands are free, no window stays");
    fresh(), pc[1].calm = true, asks(0, 1), run(60);
    const bool held_too = pc[1].hands_held;
    play(1, [&](ScPc& p) { g_course.dead = 1, CourseBroken(g_course, g_ship_one.mine[0], true, now), p.course = g_course; });
    Check(held_too && !pc[1].hands_held, "course: it breaks under the window: his hands are free");

    {
        static BYTE body[8], player[0x200], control[0x6000], cam[0x400];
        static void *table[0x20], *list[8], *ctable[4];
        static int held, freed;
        table[0x78 / 8] = reinterpret_cast<void*>(+[](void*) -> void* { return player; });
        ctable[0] = ctable[1] = ctable[2] = ctable[3] = reinterpret_cast<void*>(+[](void*) {});
        memset(control, 0, sizeof(control)), Put(body, 0, reinterpret_cast<uint64_t>(table)), Put(player, 0x138, reinterpret_cast<uint64_t>(control)), Put(control, 0, reinterpret_cast<uint64_t>(ctable));
        Put32(control, 0x5F1C, 8), Put(control, 0x5F20, reinterpret_cast<uint64_t>(list));
        const HandsHold scene = {4, 1, {}};
        list[0] = const_cast<HandsHold*>(&scene), Put32(control, 0x5F18, 1), Put32(control, 0x5F10, 4);
        BYTE cam_was[8], cam_code[14], link_code[2][14];
        memcpy(link_code[0], img + 0x2071F80, 14), memcpy(link_code[1], img + 0x2072000, 14);
        StandIn(0x2071F80, reinterpret_cast<const void*>(+[](BYTE* w) { Put(w, 8, 0), Put(w, 16, 0), Put(control, 8, reinterpret_cast<uint64_t>(w)); }));
        StandIn(0x2072000, reinterpret_cast<const void*>(+[](BYTE* w) { if (Rd<BYTE*>(w, 0)) memset(w, 0, 24), Put(control, 8, 0); }));
        memcpy(cam_was, img + kCameraHolder, 8), memcpy(cam_code, img + kHoldCamera, 14);
        memset(cam, 0, sizeof(cam)), SetGlobal(kCameraHolder, cam), held = freed = 0;
        StandIn(kHoldCamera, reinterpret_cast<const void*>(+[](BYTE on) { cam[0x2D] = on, ++(on ? held : freed); }));
        const auto slot = [&](const void* f) { DWORD old; VirtualProtect(img + 0x2C16B48, 8, PAGE_READWRITE, &old), Put(img, 0x2C16B48, reinterpret_cast<uint64_t>(f)), VirtualProtect(img + 0x2C16B48, 8, old, &old); };
        const void* const move_was = Rd<const void*>(img, 0x2C16B48);
        slot(reinterpret_cast<const void*>(static_cast<void* (*)(void*, const void*, size_t)>(&memmove)));
        const CourseHands hands_was = g_course_hands;
        void* const sam_was = g_echo.sam_entity;
        g_course_hands = {{3}, "test"}, g_course_hands.ready = true, g_echo.sam_entity = body;
        const auto blocks = [&](int what) { return reinterpret_cast<BYTE (*)(BYTE*, int)>(img + 0x6EC550)(control + 0x10, what) != 0; };
        const auto free_now = [&] { return Rd<int>(control, 0x5F18) == 1 && list[0] == &scene && Rd<int>(control, 0x5F10) == 4 && !blocks(0) && !blocks(1) && !blocks(5) && !cam[0x2D] && !g_course_hands.hold.on && !Rd<BYTE*>(control, 8); };
        bool right = free_now();
        CourseHold(false), right = right && free_now() && !held && !freed;
        CourseHold(true), CourseHold(true);
        const bool holds = Rd<int>(control, 0x5F18) == 2 && list[1] == &g_course_hands.hold && Rd<int>(control, 0x5F10) == 7 && blocks(0) && blocks(1) && blocks(5) && !blocks(2) && cam[0x2D] && held == 1;
        CourseHold(false), CourseHold(false);
        Check(right && holds && free_now() && freed == 1 && g_course_hands.times == 1 && !g_course_hands.no_steps && !g_course_hands.dead && !g_course_hands.let_dead, "course: the game's own hold takes his steps and his turning, once, and gives back exactly that; a scene's own hold stays");
        cam[0x2D] = 1, CourseHold(true), CourseHold(false);
        Check(cam[0x2D] == 1 && held == 1 && freed == 1 && Rd<int>(control, 0x5F18) == 1, "course: a camera that the game holds itself stays held");
        cam[0x2D] = 0, CourseHold(true), g_echo.sam_entity = nullptr, CourseHold(true);
        Check(free_now(), "course: his body goes (loading): nothing stays held");
        g_echo.sam_entity = body, CourseHold(true), memset(&g_course_hands.hold.of, 0, sizeof(WeakPtr)), CourseHold(false);
        Check(!g_course_hands.hold.on && !g_course_hands.sam, "course: his controls were taken down under the window, and the game has emptied the link: it is let go without them");
        list[1] = nullptr, Put32(control, 0x5F18, 1), Put32(control, 0x5F10, 4), Put(control, 8, 0);
        CourseHold(true), CourseFree();
        Check(free_now(), "course: the mod switches itself off under the window: nothing stays held");
        Put(player, 0x138, 0), CourseHold(true), CourseHold(false), Put(player, 0x138, reinterpret_cast<uint64_t>(control));
        Check(free_now() && g_course_hands.no_steps == 1 && !g_course_hands.dead && !g_course_hands.let_dead, "course: a player without controls: said in the log, and nothing breaks");
        g_course_hands = hands_was, g_echo.sam_entity = sam_was;
        slot(move_was);
        PutBack(img + 0x2071F80, link_code[0], 14), PutBack(img + 0x2072000, link_code[1], 14), PutBack(img + kHoldCamera, cam_code, 14), memcpy(img + kCameraHolder, cam_was, 8);
    }

    fresh();
    {
        static Line lines;
        static BYTE sam[8], tips[0x80], tip[0x80], news[0x200];
        const bool two_was = g_two_pcs, open_was = g_pair.open, title_was = g_echo.on_title;
        const PairRole role_was = g_pair.wire.pair.role;
        const auto seen_was = g_pair.seen;
        auto* const line_was = g_net.play;
        void* const model_was = g_echo.sam_model;
        void* const sam_was = g_echo.sam_entity;
        BYTE* const ride_was = g_items.my_ride;
        g_two_pcs = g_pair.open = true, g_echo.on_title = false, g_pair.wire.pair.role = PairRole::Join, g_pair.seen = LineState::Open, lines.state = LineState::Open, lines.ready = true, g_net.play = &lines;
        g_echo.sam_model = g_echo.sam_entity = sam, g_items.my_ride = nullptr;
        play(1, [&](ScPc& p) {
            const auto look = [&] { return CourseInNow(true); };
            CourseIn a = look();
            bool right = a.line && !a.host && a.world && !a.menu && !a.key && !a.tip && !a.never && !a.riding && a.mine == g_ship_one.mine && a.his == g_ship_one.his;
            Put32(p.pressed, 0x1990, 0x40000000), right = right && look().key, Put32(p.pressed, 0x1990, 0xBFFFFFFF), right = right && !look().key;
            p.in_menu = true, right = right && look().menu, p.in_menu = false;
            for (int bit : {0, 1, 2, 4, 5, 30}) g_echo.s.bits0 = 1ll << bit, right = right && look().menu && !look().never;
            for (int bit : {3, 6, 7, 10, 13, 14, 15, 24, 31, 38, 41, 42}) g_echo.s.bits0 = 1ll << bit, right = right && look().never;
            g_echo.s.bits0 = 0;
            Put(screen, 0x98, reinterpret_cast<uint64_t>(tips)), Put(screen, 0x1D0, reinterpret_cast<uint64_t>(news)), Put(tips, 0x60, reinterpret_cast<uint64_t>(tip));
            right = right && !look().tip, tip[0x67] = 1, right = right && !look().tip;
            Put32(tips, 0x58, 1), right = right && look().tip, tip[0x67] = 0, right = right && !look().tip;
            news[0x138] = 1, right = right && look().tip, news[0x138] = 0;
            p.same_key = true, right = right && !look().same_key, g_items.my_ride = sam, right = right && look().riding && look().same_key, p.same_key = false, right = right && !look().same_key, g_items.my_ride = nullptr;
            g_leave.phase = LeavePhase::Clear, right = right && !look().line, g_leave.phase = LeavePhase::Idle;
            g_pair.seen = LineState::Closed, right = right && !look().line, g_pair.seen = LineState::Open;
            g_two_pcs = false, right = right && !look().line, g_two_pcs = true;
            g_pair.wire.pair.role = PairRole::Host, right = right && look().host;
            Check(right, "course: the map key, menus, scenes, tips, the vehicle, the line and the role are read where the game and the mod keep them");
            CourseStep(true);
            const bool holds = g_course.way == 1;
            static char text[1024];
            auto* const log_was = g_log_now;
            g_log_now = [](const char* f, ...) { va_list v; va_start(v, f), _vsnprintf_s(text, _TRUNCATE, f, v), va_end(v); };
            LogShipCourse(), g_log_now = log_was;
            Check(holds && strstr(text, "course: on; mine none, his none, last: nothing yet") && strstr(text, "flights over two minutes 0"), "course: its line in the log");
            g_two_pcs = false, CourseStep(true);
            const bool single = !g_course.way;
            g_two_pcs = true, CourseStep(true);
            g_ship_one.mine[0].ask = 5, g_course_tip = 1;
            const BYTE* const was = Rd<BYTE*>(p.menu, 0x28);
            Put(p.menu, 0x28, 0x10), Put(p.box, 0x48, 1);
            reinterpret_cast<void (*)(BYTE*)>(img + kCourseYes)(p.listener);
            const bool no = g_course.dead && !Rd<uint64_t>(p.box, 0x48) && !(p.menu[0x20] & 1);
            CourseStep(true);
            Put(p.menu, 0x28, reinterpret_cast<uint64_t>(was));
            const bool quiet = g_course.way == 2 && !g_course_tip && !g_ship_one.mine[0].ask;
            Put(p.menu, 0x28, reinterpret_cast<uint64_t>(g_sc_point[1])), Put(p.box, 0x48, 1);
            reinterpret_cast<void (*)(BYTE*)>(img + kCourseYes)(p.listener);
            const bool still_no = !Rd<uint64_t>(p.box, 0x48) && !(p.menu[0x20] & 1);
            g_two_pcs = false, CourseStep(true);
            Put(p.menu, 0x28, reinterpret_cast<uint64_t>(g_sc_point[1])), Put(p.box, 0x48, 1);
            reinterpret_cast<void (*)(BYTE*)>(img + kCourseYes)(p.listener);
            Check(single && no && quiet && still_no && !g_course.way && (p.menu[0x20] & 1), "course: a fault inside it: that press is a no, and so is every later one while the other one is on the line, for he cannot be asked; alone, courses are the game's again");
            g_two_pcs = true;
        });
        g_two_pcs = two_was, g_pair.open = open_was, g_echo.on_title = title_was, g_pair.wire.pair.role = role_was, g_pair.seen = seen_was, g_net.play = line_was, g_echo.sam_model = model_was, g_items.my_ride = ride_was;
        g_echo.sam_entity = sam_was;
    }

    g_course = course_was, g_ship_one = ones_was, g_names.his[0] = name_was, g_echo.s.bits0 = bits_was, g_course_tip = 0, g_sc = nullptr;
    for (size_t i = 0; i < ARRAYSIZE(stand); ++i) PutBack(img + stand[i].at, code[i], 14);
    for (size_t i = 0; i < ARRAYSIZE(kGlobals); ++i) SetGlobal(kGlobals[i], Rd<void*>(global[i], 0));
}
