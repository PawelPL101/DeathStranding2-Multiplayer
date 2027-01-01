#pragma once

namespace ds2coop {

namespace course_words {
constexpr char kAsked[] = "%s wants to set a course for the DHV Magellan. Hold the map button to agree.";
constexpr char kAskedWindow[] = "%s wants to set a course for the DHV Magellan.";
constexpr char kWaiting[] = "Waiting for %s to agree to the course.";
constexpr char kNo[] = "%s did not agree to the course.";
constexpr char kNotThere[] = "%s hasn't unlocked Australia yet, so you can't travel there together.";
constexpr char kBeside[] = "%s is standing right next to the DHV Magellan. They have to get in or step away first.";
constexpr char kNotNow[] = "%s cannot answer right now.";
}

constexpr uint32_t kCourseYes = 0x14C1E90, kCourseNo = 0x14C1F80, kCoursePage = 0x14C24B0;
constexpr uint32_t kCourseMenu = 0x14C1440;
constexpr uint32_t kTipShows = 0x1692530, kTipRest = 0x1692536;
constexpr uint32_t kSameButton = 0xE86180;
constexpr uint32_t kCourseCan = 0xBBDC60, kCourseCanVtable = 0x3202BD8;
constexpr uint32_t kCourseCanDone = 0xBBA650;
constexpr uint32_t kCourseStory[2] = {0x32020E8, 0x3202828};
constexpr uint32_t kButtons = 0x6281F68;
constexpr uint32_t kGoDark = 0x145F7A0, kGoLight = 0x145FD10, kDarkOrOnTheWay = 0x145F9E0, kDarkening = 0x145FA40;
constexpr uint32_t kTravelDark = 0x74C8B27E;
constexpr uint32_t kMapKey = 158, kGetOffKey = 168;
constexpr int kCourseWait = 30, kCourseLimit = 120, kCourseDarkFor = 5;
constexpr int kCourseLongest = 120;
constexpr double kCourseRepeat = 8, kCourseNoWindow = 3, kCourseWords = 2;
constexpr double kCourseHeld = 1.2;
constexpr double kCourseSeen = 0.7, kCourseAfter = 0.1;
constexpr int kCourseTurnedFor = 120, kCourseOwes = 60;
constexpr LONG64 kCourseMap = 1ll << 5;
constexpr LONG64 kCourseFights = 1ll << 16 | 1ll << 34 | 1ll << 54 | 1ll << 57 | 1ll << 58;
constexpr uint32_t kAskWindow = 0x14A0C20, kAskClose = 0x14A1CF0, kTextGiven = 0xA3940;
constexpr uint16_t kAskText = 0xD2;
constexpr int kCourseStill = 60;
constexpr LONG64 kCourseNever = kLeaveBits | 1ll << 10 | 1ll << 15 | 1ll << 38 | 1ll << 41 | 1ll << 42;
constexpr LONG64 kCourseMenus = 1ll | 1ll << 1 | 1ll << 2 | 1ll << 4 | 1ll << 5 | 1ll << 30;
constexpr LONG64 kCourseTravel = 1ll << 13 | 1ll << 24 | 1ll << 31;

enum class CourseMine { None, Asks, Agreed, Flies };
enum class CourseHis { None, Waits, Shown, Agreed, Darkens, Flies };
enum : LONG { kCourseLet = 1, kCourseDrop = 2 };
struct CourseWindow { const void* const* table; BYTE one = 1, single = 0, last = 0; };
inline CourseWindow g_course_window;
inline volatile LONG g_course_pressed = 0;
inline BYTE* CoursePageOfAll() {
    BYTE* const ui = Global(kUiHolder) ? Rd<BYTE*>(Global(kUiHolder), 0) : nullptr;
    return ui ? Rd<BYTE*>(ui, 0x19B8) : nullptr;
}
inline void CoursePressed(LONG what) { InterlockedCompareExchange(&g_course_pressed, what, 0), Call<void>(kAskClose); }
inline bool CourseOpenWindow(const char* words, bool only_ok = false) {
    static const void* const table[7] = {
        reinterpret_cast<const void*>(+[](CourseWindow*, int) {}), reinterpret_cast<const void*>(+[](CourseWindow*) { CoursePressed(1); }), reinterpret_cast<const void*>(+[](CourseWindow*) { CoursePressed(2); }),
        reinterpret_cast<const void*>(+[](CourseWindow*) { CoursePressed(2); }), reinterpret_cast<const void*>(+[](CourseWindow* w) { return w->one; }), reinterpret_cast<const void*>(+[](CourseWindow* w) { return w->single; }),
        reinterpret_cast<const void*>(+[](CourseWindow* w) { return w->last; })};
    BYTE* const page = CoursePageOfAll();
    if (!page) return false;
    g_course_window.table = table, g_course_window.single = only_ok, InterlockedExchange(&g_course_pressed, 0);
    Call<void>(kAskWindow, Rd<BYTE*>(Global(kUiHolder), 0), static_cast<BYTE>(!only_ok && (!g_course_hands.ready || g_course_hands.dead)), static_cast<BYTE>(only_ok), &g_course_window, kAskText, static_cast<BYTE>(only_ok));
    BYTE* text = g_echo.base + kNoText;
    Call<void>(kSetText, &text, words, static_cast<int>(strlen(words)));
    Call<void>(kTextGiven, page + 0xB8, &text), Call<void>(kFreeText, &text);
    return true;
}
inline void CourseCloseWindow() {
    BYTE* const page = CoursePageOfAll();
    if (!page) return;
    memset(page + 0xA8, 0, 8), page[0xB1] = 1;
    MemoryBarrier();
    page[0x64] |= 4;
}
inline bool CourseQuestionOpen() {
    const BYTE* const m = Global(kMenuInput);
    const BYTE* const box = m ? Rd<const BYTE*>(m, 0xA0) : nullptr;
    return box && Rd<const void*>(box, 0x48);
}
enum class CourseAsk { Line, Called, Open };
struct CourseTell { char words[256] = {}; LONG64 since = 0, free = 0; int shown = 0, lines = 0; };
inline CourseTell g_course_tell;
inline void CourseTellStep(CourseTell& t, LONG64 now) {
    if (!t.words[0]) return;
    if (CourseQuestionOpen()) return void(t.free = 0);
    if (!t.free) t.free = now;
    if (now - t.free < g_echo.freq * 3 / 10) return;
    if (CourseOpenWindow(t.words, true)) ++t.shown, Event("course: a box with OK for me");
    else if (ShowInFeed(t.words)) ++t.lines;
    else if (now - t.since < 20 * g_echo.freq) return;
    t.words[0] = 0;
}
struct CourseWays {
    bool (*same)() = [] { return ShipSame(); };
    bool (*point)(BYTE*, uint16_t*) = [](BYTE* p, uint16_t* r) { return ShipPoint(p, r); };
    BYTE* (*point_of)(const BYTE*) = [](const BYTE* g) { return ShipPointOf(g); };
    bool (*may)(const char**) = [](const char** w) { return ShipMayMove(w); };
    bool (*may_ask)(const char**) = [](const char** w) { return ShipMayMove(w, true); };
    bool (*may_follow)(const BYTE*, const char**) = [](const BYTE* g, const char** w) { return ShipMayFollow(g, w); };
    bool (*commit)(const BYTE*, const char**) = [](const BYTE* g, const char** w) { return ShipCommit(g, w); };
    void (*hold)(bool) = [](bool on) { CourseHold(on); };
};
struct Course {
    CourseWays ways;
    volatile LONG way = 0;
    volatile LONG held = 0, ended = 0, let = 0, flew = 0, missed = 0;
    volatile LONG verdict = 0, runs = 0, turned = 0;
    BYTE wants[16] = {};
    volatile LONG by_itself = 0;
    char box[256] = {};
    volatile LONG box_due = 0, box_dead = 0;
    bool said_waiting = false;
    BYTE *turning = nullptr, *turning_page = nullptr;
    int turned_for = 0;
    BYTE *listener = nullptr, *page = nullptr, *menu = nullptr, *anchor = nullptr;
    bool waits = false;
    CourseMine mine = CourseMine::None;
    CourseHis his = CourseHis::None;
    LONG seen = 0, runs_seen = 0, turned_seen = 0;
    uint16_t number = 0, question = 0;
    BYTE to[16] = {}, his_to[16] = {}, his_go = 0;
    LONG64 mine_at = 0, his_at = 0, page_at = 0;
    LONG64 early_at = 0;
    bool hasty = false;
    bool key_waits = false;
    int still = 0;
    LONG64 step_at = 0, asked_at = 0, drop_at = 0, owes_at = 0;
    LONG64 shown_at = 0, said_at = 0, window_at = 0, tip_until = 0;
    CourseAsk ask = CourseAsk::Line;
    bool by_line = false;
    bool no_window = false, never_window = false;
    int windows = 0, no_windows = 0, by_window = 0, by_key = 0, by_map = 0, said_no = 0, repeats = 0, tips = 0, boxes = 0, lines = 0;
    bool owed = false;
    bool up = false, dark = false, room = false, tip = false;
    LONG64 dark_at = 0, here_at = 0;
    bool left = false;
    int tries = 0, waited = 0;
    LONG64 tried = 0;
    const char* told = "";
    volatile LONG dead = 0, light_dead = 0, no_dead = 0;
    int asks = 0, yes = 0, no = 0, not_now = 0, late = 0, back = 0, lost = 0, alone = 0, flights = 0, too_long = 0;
    int asked = 0, said_yes = 0, said_not_now = 0, followed = 0, failed = 0, holds_riding = 0, opened_on = 0, opened_riding = 0, unsaid = 0, by_fight = 0;
    const char* why = "nothing yet";
};
struct CourseHooks {
    Detour yes, no, page;
    Patch8 tip;
    bool on = false;
};
inline Course g_course;
inline CourseHooks g_course_hooks;
inline volatile BYTE g_course_tip = 0;

struct CourseIn {
    bool line, host;
    bool world, never, menu;
    bool map, stands, calm;
    bool fights;
    bool key, tip, riding, same_key;
    LONG64 now;
    uint16_t region;
    ShipOne* mine;
    const ShipOne* his;
};

inline bool CourseWords(char (&text)[256], const char* words) {
    if (g_names.his[0].state != 2 || !GoodName(g_names.his[0].text)) return false;
    return _snprintf_s(text, _TRUNCATE, words, g_names.his[0].text), true;
}
inline int CourseYes(Course& c, BYTE* listener) {
    const LONG way = c.way;
    BYTE *const page = Rd<BYTE*>(listener, 0x10), *const menu = page ? Rd<BYTE*>(page, 0xB0) : nullptr, *const anchor = menu ? Rd<BYTE*>(menu, 0x28) : nullptr;
    if (c.turning && way == 2) return 1;
    c.turning = nullptr;
    if (!way && c.waits) c.waits = false, InterlockedExchange(&c.ended, c.held);
    if (!way || !anchor) return 0;
    if (menu[0x25] > 2 || (menu[0x25] == 2 && (Rd<uint32_t>(menu, 0x44) & 0x10))) return 0;
    if (c.waits && c.page == page && c.anchor == anchor) return 1;
    if (way != 1) return InterlockedIncrement(&c.turned), 2;
    const BYTE* const entry = Rd<const BYTE*>(anchor, 0x40);
    if (!entry) return InterlockedIncrement(&c.turned), 2;
    memcpy(c.wants, entry + 0x10, 16);
    c.listener = listener, c.page = page, c.menu = menu, c.anchor = anchor, c.waits = true, c.said_waiting = false, c.box_due = 0;
    InterlockedExchange(&c.verdict, 0);
    InterlockedIncrement(&c.held);
    return 1;
}
inline void CourseTakenBack(Course& c, const BYTE* listener) {
    c.turning = nullptr;
    if (c.waits && c.listener == listener) c.waits = false, InterlockedExchange(&c.by_itself, 0), InterlockedExchange(&c.ended, c.held);
}
inline bool CourseHeld(const Course& c, const BYTE* page) { return Rd<BYTE*>(page, 0xB0) == c.menu && Rd<BYTE*>(c.menu, 0x28) == c.anchor && CourseQuestionOpen(); }
inline int CourseBefore(Course& c, const BYTE* page) {
    InterlockedIncrement(&c.runs);
    if (c.turning && c.turning_page == page) {
        if (!CourseQuestionOpen()) c.turning = nullptr;
        else if (++c.turned_for > kCourseTurnedFor) return c.listener = c.turning, c.turning = nullptr, kCourseDrop;
        return 0;
    }
    if (!c.waits || c.page != page) return 0;
    if (!CourseHeld(c, page)) {
        c.waits = false, InterlockedExchange(&c.by_itself, 1), InterlockedExchange(&c.ended, c.held);
        return 0;
    }
    if (InterlockedExchange(&c.box_due, 0)) SayInQuestion(c.box), ++c.boxes;
    const LONG v = InterlockedExchange(&c.verdict, 0);
    if (!v) return 0;
    c.waits = false;
    if (v == kCourseDrop) InterlockedExchange(&c.ended, c.held);
    return v;
}
inline void CourseAfter(Course& c, const BYTE* page, BYTE step, bool busy) {
    if (c.page != page || c.let != c.held || c.flew == c.held || c.missed == c.held || step != 5 || c.menu[0x24] != 6) return;
    InterlockedExchange(busy ? &c.missed : &c.flew, c.held);
}

inline double CourseSeconds(const CourseIn& in, LONG64 since) { return static_cast<double>(in.now - since) / static_cast<double>(g_echo.freq); }
inline bool CourseSay(const char* words, bool loud = false) {
    char text[256];
    const bool given = CourseWords(text, words) && (loud ? ShowWarning(text) : ShowInFeed(text));
    return g_course.lines += given, given;
}
inline bool CourseArrived(const Course& c, const BYTE* to) {
    BYTE at[16];
    uint16_t region = 0;
    return c.ways.same() && c.ways.point(at, &region) && !memcmp(at, to, 16);
}
inline void CourseAnswer(Course& c, ShipOne& me, BYTE says, const char* why) {
    me.answer = c.question, me.says = says, c.why = why;
    ++(says == 1 ? c.said_yes : says == 2 ? c.said_no : c.said_not_now);
    c.his = says == 1 ? CourseHis::Agreed : CourseHis::None;
    Event("course: his course %u: I say %s (%s)", c.question, says == 1 ? "YES" : says == 2 ? "no" : "not now", why);
}
inline void CourseOff(Course& c, ShipOne& me, int* count, const char* words, const char* why, bool drop = true) {
    if (drop && words && CourseWords(c.box, words)) InterlockedExchange(&c.box_due, 1), c.drop_at = c.step_at + static_cast<LONG64>(kCourseWords * static_cast<double>(g_echo.freq));
    else if (drop) InterlockedExchange(&c.verdict, kCourseDrop);
    me.ask = 0, memset(me.to, 0, 16), c.mine = CourseMine::None, c.why = why, ++*count;
    Event("course: my course %u is off: %s", c.number, why);
    if (words && !CourseSay(words)) ++c.unsaid;
}
inline bool CourseMayGo(Course& c, const CourseIn& in, const BYTE* to, const char** why) {
    BYTE* const target = c.ways.point_of(to);
    *why = "that place is not known here";
    if (!target) return false;
    *why = "a place of the story";
    for (uint32_t story : kCourseStory)
        if (!memcmp(to, g_echo.base + story, 16)) return false;
    if (!c.ways.may(why)) return false;
    const BYTE aboard = in.mine->aboard;
    if (!in.host && (!c.ways.may_follow(to, why) || !aboard)) return !**why;
    const uint16_t region = Rd<uint16_t>(target, 0x48);
    *why = "the game has no rule for his cargo on the way to that region";
    if (aboard && region != in.region && !CargoRule(region)) return false;
    BYTE* const m = Global(kShipManager);
    *why = "the ship's manager is not there";
    if (!m) return false;
    alignas(16) BYTE ask[0x80] = {};
    const BYTE* const kind = g_echo.base + kCourseCanVtable;
    memcpy(ask, &kind, 8);
    const BYTE was = m[0xD0];
    Call<uint8_t>(kCourseCan, m, static_cast<BYTE*>(ask), target);
    const bool inside = m[0xD0] != 0;
    m[0xD0] = was;
    const uint32_t no = Rd<uint32_t>(ask, 0x10);
    Call<void>(kCourseCanDone, static_cast<BYTE*>(ask), 0);
    *why = no & 1 ? "he stands too near to the ship or to that place, and not in it" : "the game says no to that place";
    if (no) return false;
    *why = "he is in the ship, and the game would leave him behind";
    if (aboard && !inside && !(aboard & 2)) return false;
    return *why = "", true;
}

inline void MyCourseStep(Course& c, const CourseIn& in, bool there) {
    ShipOne& me = *in.mine;
    const ShipOne& he = *in.his;
    const LONG runs = c.runs, held = c.held;
    const LONG64 step = c.step_at && in.now - c.step_at < g_echo.freq ? in.now - c.step_at : 0;
    c.step_at = in.now;
    if (held != c.seen) c.drop_at = 0;
    if (c.drop_at && in.now >= c.drop_at) c.drop_at = 0, InterlockedExchange(&c.verdict, kCourseDrop);
    if (c.owes_at) {
        if (CourseSay(course_words::kNotNow)) c.owes_at = 0;
        else if (CourseSeconds(in, c.owes_at) > kCourseOwes || !in.line) c.owes_at = 0, Event("course: A COURSE ENDED WITHOUT A WORD on the screen: his name was never known");
    }
    if (runs != c.runs_seen) c.runs_seen = runs, c.still = 0, c.page_at = in.now;
    else if (c.still < 1 << 20) ++c.still;
    if (c.turned != c.turned_seen) c.turned_seen = c.turned, c.why = "turned away at once: no course now", c.owes_at = CourseSay(course_words::kNotNow) ? 0 : (++c.unsaid, in.now), Event("course: I may set none now: a flight is on, he is asking, or he is not in the world");
    const char* why = "";
    if (held != c.seen) {
        c.seen = held, ++c.asks, c.mine_at = c.asked_at = c.page_at = in.now, c.still = 0;
        memcpy(c.to, c.wants, 16);
        if (!there) return CourseOff(c, me, &c.lost, nullptr, "the other one is gone");
        if (c.mine != CourseMine::None || c.his >= CourseHis::Agreed || (c.his != CourseHis::None && !in.host) || (he.ask && he.ask != c.question && !in.host))
            return CourseOff(c, me, &c.not_now, course_words::kNotNow, "his own course comes first");
        if (!c.ways.point_of(c.to)) return CourseOff(c, me, &c.not_now, nullptr, "that place is not known here");
        if (Rd<uint16_t>(c.ways.point_of(c.to), 0x48) == 200 && in.region != 200 && !HeHasRegion200()) {
            if (!CourseWords(g_course_tell.words, course_words::kNotThere)) strcpy_s(g_course_tell.words, "The other player hasn't unlocked Australia yet, so you can't travel there together.");
            g_course_tell.since = in.now, g_course_tell.free = 0;
            return CourseOff(c, me, &c.not_now, nullptr, "that region is not open to him yet");
        }
        if (!c.ways.same()) return CourseOff(c, me, &c.not_now, nullptr, "the two ships are not at one place yet");
        if (!c.ways.may_ask(&why) && why != kShipListBusy) return CourseOff(c, me, &c.not_now, nullptr, why);
        if (c.his != CourseHis::None) CourseAnswer(c, me, 3, "both asked: the host's stands");
        if (!++c.number) ++c.number;
        memcpy(me.to, c.to, 16), me.ask = c.number, c.mine = CourseMine::Asks, c.why = "I ask";
        Event("course: I ask for course %u", c.number);
        char words[256];
        c.unsaid += !CourseWords(words, course_words::kWaiting);
        return;
    }
    if (c.mine == CourseMine::Asks) {
        if (c.ended == c.seen) {
            Event("course: that was %.1f s after I asked, by %s; his game stood still then: %s", CourseSeconds(in, c.asked_at), c.by_itself ? "the question going away BY ITSELF" : "my own No", in.stands ? "yes" : "no");
            return CourseOff(c, me, &c.back, nullptr, c.by_itself ? "the question went away" : "I took it back", false);
        }
        if (in.stands && CourseSeconds(in, c.asked_at) < kCourseLongest) c.mine_at += step;
        if (!there) return CourseOff(c, me, &c.lost, nullptr, "the line is gone");
        if (c.still > kCourseStill && CourseSeconds(in, c.page_at) > 1) return CourseOff(c, me, &c.back, nullptr, "the menu is gone");
        if (he.ask && !in.host) return CourseOff(c, me, &c.not_now, nullptr, "both asked: the host's stands");
        if (he.answer == me.ask && he.says) {
            if (he.says == 2) return CourseOff(c, me, &c.no, course_words::kNo, "he said no");
            if (he.says == 4) return CourseOff(c, me, &c.not_now, course_words::kBeside, "he stands beside the ship");
            if (he.says != 1) return CourseOff(c, me, &c.not_now, course_words::kNotNow, "he cannot be asked now");
            const bool same = c.ways.same(), may = c.ways.may_ask(&why);
            if (same && !may && why == kShipListBusy && CourseSeconds(in, c.mine_at) < kCourseWait) return;
            ++c.yes;
            if (!same || !may) return CourseOff(c, me, &c.not_now, nullptr, *why ? why : "the two ships are not at one place any more");
            InterlockedExchange(&c.verdict, kCourseLet);
            c.mine = CourseMine::Agreed, c.mine_at = in.now, c.why = "he said yes: the game goes on";
            return Event("course: he said YES to course %u: the game goes on with it", c.number);
        }
        if (CourseSeconds(in, c.mine_at) >= kCourseWait) return CourseOff(c, me, &c.late, course_words::kNo, "no answer");
        return;
    }
    if (c.mine == CourseMine::Agreed) {
        if (c.flew == c.seen) {
            c.mine = CourseMine::Flies, c.mine_at = in.now, ++c.flights, c.why = "it flies";
            if (there) ++me.go;
            else ++c.alone;
            return Event("course: my course %u FLIES%s", c.number, there ? ", and I say go" : ": alone, the line went after his yes");
        }
        if (c.missed == c.seen) return CourseOff(c, me, &c.no, nullptr, "THE GAME PASSED THE SHIP BY", false);
        if (c.ended == c.seen) return CourseOff(c, me, &c.back, nullptr, "I took it back in the same moment", false);
        if ((!there || (c.still > kCourseStill && CourseSeconds(in, c.page_at) > 1)) && InterlockedCompareExchange(&c.verdict, kCourseDrop, kCourseLet) == kCourseLet)
            return CourseOff(c, me, &c.lost, nullptr, there ? "the menu is gone" : "the line went before the game went on", false);
        if (c.let != c.seen) return;
        const BYTE* const menu = Call<const BYTE*>(kCourseMenu);
        if ((!menu || !(menu[0x20] & 1) || Rd<const BYTE*>(menu, 0x28) != c.anchor) && c.flew != c.seen) CourseOff(c, me, &c.back, nullptr, "the menu was closed before the ship moved", false);
        return;
    }
    if (c.mine == CourseMine::Flies) {
        const bool here = there && CourseArrived(c, c.to), late = CourseSeconds(in, c.mine_at) > kCourseLimit;
        if (there && !here && !late) return;
        c.owed = there && !here;
        c.too_long += late, c.why = here ? "both have arrived" : late ? "NOT ARRIVED AFTER TWO MINUTES" : "the line went in the flight: each ends his own";
        me.ask = 0, memset(me.to, 0, 16), c.mine = CourseMine::None;
        Event("course: my course %u: %s after %.1f s", c.number, c.why, CourseSeconds(in, c.mine_at));
    }
}

inline void CourseLight(Course& c) {
    BYTE* const ui = Global(kUiHolder);
    BYTE* const fader = ui ? Rd<BYTE*>(ui, 0x90) : nullptr;
    c.dark = false;
    if (!fader) return;
    fader[0x10] = 0;
    Call<void>(kGoLight, fader, kTravelDark, static_cast<BYTE>(0), static_cast<BYTE>(5), 1.0f, static_cast<BYTE>(0));
}
inline bool CourseDark() {
    BYTE* const ui = Global(kUiHolder);
    BYTE* const fader = ui ? Rd<BYTE*>(ui, 0x90) : nullptr;
    return !fader || (!Call<BYTE>(kDarkening, fader) && Call<BYTE>(kDarkOrOnTheWay, fader));
}
inline void HisCourseStep(Course& c, const CourseIn& in, bool there) {
    ShipOne& me = *in.mine;
    const ShipOne& he = *in.his;
    const uint16_t ask = there ? he.ask : static_cast<uint16_t>(0);
    const bool flew = there && he.go != c.his_go && c.his < CourseHis::Agreed;
    if (c.his != CourseHis::None && c.his < CourseHis::Darkens && (flew || (ask != c.question && (!there || he.go == c.his_go)))) {
        Event("course: his course %u is off: %s", c.question, flew ? "he flies already" : there ? "he took it back, or it took too long" : "the line is gone");
        c.his = CourseHis::None, c.why = "his course is off";
    }
    if (!there && c.his == CourseHis::Darkens) {
        if (c.dark) CourseLight(c);
        c.his = CourseHis::None, c.why = "the line went before the ship moved here";
        Event("course: %s", c.why);
    }
    if (!ask && c.his == CourseHis::None && (me.answer || c.question)) me.answer = 0, me.says = 0, c.question = 0;
    const char* why = "";
    if (ask && ask != c.question && c.his == CourseHis::None) {
        c.question = ask, c.his_go = he.go, c.his_at = in.now, ++c.asked;
        memcpy(c.his_to, he.to, 16);
        me.answer = 0, me.says = 0;
        c.his = CourseHis::Waits, c.no_window = c.key_waits = c.by_line = false;
        Event("course: he asks for course %u", ask);
        if (c.mine != CourseMine::None) return CourseAnswer(c, me, 3, in.host ? "both asked: the host's stands" : "my own flight is on");
        if (const BYTE* const to = c.ways.point_of(c.his_to); to && Rd<uint16_t>(to, 0x48) == 200 && in.region != 200 && !g_region200) return CourseAnswer(c, me, 3, "that region is not open to me yet");
        if (!c.ways.same()) return CourseAnswer(c, me, 3, "the two ships are not at one place");
        if (!CourseMayGo(c, in, c.his_to, &why) && why != kShipListBusy) return CourseAnswer(c, me, why == kShipBeside ? 4 : 3, why);
    }
    if (c.his == CourseHis::Waits || c.his == CourseHis::Shown) {
        if (!in.world || in.never) return CourseAnswer(c, me, 3, "a scene, a room, travel, loading or death");
        if (in.riding && in.same_key) return CourseAnswer(c, me, 3, "in a vehicle, and the map key is the one to get off");
    }
    if (c.his == CourseHis::Waits && !in.menu) {
        char words[256];
        const bool window = in.calm && !c.no_window && !c.never_window && CourseWords(words, course_words::kAsked);
        if (!window && !CourseSay(course_words::kAsked, true)) return void(c.why = "HE CANNOT BE ASKED: his name or the game's feed is not there");
        c.his = CourseHis::Shown, c.up = c.hasty = false, c.early_at = 0, c.shown_at = c.said_at = in.now, c.ask = CourseAsk::Line, c.why = "I am asked";
        Event("course: I am asked%s%s", window ? " by the window" : ": the line was given to the game's feed", in.riding ? "; I sit in a vehicle" : "");
    }
    if (c.his == CourseHis::Shown) {
        const char* yes = nullptr;
        const bool early = CourseSeconds(in, c.shown_at) < kCourseSeen;
        if (!in.key) c.hasty = false;
        else if (early && c.up) c.hasty = true;
        if (in.key && (c.hasty || !c.up)) c.early_at = in.now;
        const LONG pressed = c.ask == CourseAsk::Line ? 0 : g_course_pressed;
        if (pressed == 2) return CourseAnswer(c, me, 2, "No in the window");
        if (pressed == 1) yes = "Yes in the window", ++c.by_window;
        else if (((in.key && (!c.hasty || CourseSeconds(in, c.shown_at) >= kCourseHeld)) || c.key_waits) && c.up) yes = "the map key", ++c.by_key;
        else if ((in.map && c.ask == CourseAsk::Called) || (in.menu && c.ask == CourseAsk::Line)) {
            if (!in.map || early || (c.early_at && CourseSeconds(in, c.early_at) < kCourseSeen)) {
                ++c.opened_on, c.opened_riding += in.riding, Event("course: A MENU OPENED while I was asked, after %.1f s%s", CourseSeconds(in, c.shown_at), in.riding ? ", in a vehicle" : "");
                return void(c.his = CourseHis::Waits);
            }
            yes = "his map opened", ++c.by_map;
        }
        c.up = c.up || !in.key;
        if (yes) {
            const bool same = c.ways.same(), may = same && CourseMayGo(c, in, c.his_to, &why);
            if (same && !may && why == kShipListBusy) return void(c.up = c.key_waits = true);
            c.holds_riding += in.riding, c.tips += in.tip;
            if (!same) return CourseAnswer(c, me, 3, "the two ships are not at one place any more");
            if (!may) return CourseAnswer(c, me, why == kShipBeside ? 4 : 3, why);
            c.tip_until = in.now + static_cast<LONG64>(kCourseAfter * static_cast<double>(g_echo.freq));
            Event("course: %.1f s after the words%s", CourseSeconds(in, c.shown_at), in.tip ? "; a tip of the game waited for the same key" : "");
            return CourseAnswer(c, me, 1, yes);
        }
        if (c.ask != CourseAsk::Line && in.fights) {
            CourseCloseWindow(), c.ask = CourseAsk::Line, c.no_window = true, ++c.by_fight;
            Event("course: A FIGHT BEGAN while I was asked: the window goes, the line stays");
        } else if (c.ask == CourseAsk::Called) {
            if (CourseQuestionOpen()) c.ask = CourseAsk::Open, ++c.windows, Event("course: the window IS OPEN by the game's own word, %.2f s after it was asked for", CourseSeconds(in, c.window_at));
            else if (CourseSeconds(in, c.window_at) > kCourseNoWindow) CourseCloseWindow(), c.ask = CourseAsk::Line, c.never_window = true, ++c.no_windows, Event("course: THE WINDOW DID NOT COME: from now on only the line");
        } else if (c.ask == CourseAsk::Open) {
            if (!CourseQuestionOpen()) c.ask = CourseAsk::Line, c.no_window = true, Event("course: THE WINDOW WENT AWAY without an answer: the line");
        } else if (in.calm && !c.no_window && !c.never_window) {
            char text[256];
            if (CourseWords(text, course_words::kAskedWindow) && CourseOpenWindow(text)) c.ask = CourseAsk::Called, c.window_at = in.now;
        }
        const bool by_line = c.ask == CourseAsk::Line && (c.no_window || c.never_window);
        if (by_line && !c.by_line) c.said_at = 0;
        c.by_line = by_line;
        if (c.ask == CourseAsk::Line && CourseSeconds(in, c.said_at) >= kCourseRepeat && CourseSay(course_words::kAsked, true)) c.said_at = in.now, ++c.repeats;
        return;
    }
    if (c.his == CourseHis::Agreed && there && he.go != c.his_go) c.his = CourseHis::Darkens, c.his_at = in.now, c.dark = c.left = false, c.tries = 0, c.tried = 0, c.told = "", Event("course: he says go");
    if (c.his == CourseHis::Darkens) {
        c.left = c.left || he.moving || memcmp(he.point, me.point, 16);
        if (!c.dark) {
            if (c.left && c.ways.same()) {
                c.his = CourseHis::None, c.why = "the two ships are at one place again";
                return Event("course: his course %u: %s, before mine had begun", c.question, c.why);
            }
            if ((me.aboard & 4) || (c.tried && in.now - c.tried < g_echo.freq / 2)) return;
            c.tried = in.now;
            if (!CourseMayGo(c, in, c.his_to, &why)) {
                if (c.told != why) c.told = why, c.why = "MY SHIP WAITS until it may follow", Event("course: he has flown, and MY SHIP WAITS: %s", why);
                return;
            }
            c.room = (me.aboard & 2) != 0;
            if (me.aboard & 3) {
                BYTE* const ui = Global(kUiHolder);
                if (BYTE* const fader = ui ? Rd<BYTE*>(ui, 0x90) : nullptr) Call<void>(kGoDark, fader, kTravelDark, static_cast<BYTE>(0), static_cast<BYTE>(5), 1.0f);
                c.dark = true, c.dark_at = in.now, c.here_at = 0;
                return;
            }
        } else if (!CourseDark() && CourseSeconds(in, c.dark_at) < kCourseDarkFor) {
            return;
        } else if (c.tries < 2 && !CourseMayGo(c, in, c.his_to, &why)) {
            CourseLight(c), ++c.tries, c.tried = in.now;
            return Event("course: it was dark, and my ship may not go after all: %s", why);
        }
        c.waited = static_cast<int>(CourseSeconds(in, c.his_at));
        const bool moved = c.ways.commit(c.his_to, &why);
        if (!moved && why == kShipListBusy) return;
        ++(moved ? c.followed : c.failed);
        c.why = moved ? "my ship goes with his" : "THE SHIP DID NOT MOVE HERE";
        Event("course: %s%s%s (%d s after his go)", c.why, moved ? c.dark ? ", and I am aboard" : ", I am not aboard" : ": ", moved ? "" : why, c.waited);
        if (!moved && c.dark) CourseLight(c);
        c.his = CourseHis::Flies, c.his_at = in.now;
        return;
    }
    if (c.his == CourseHis::Flies) {
        const bool here = there && CourseArrived(c, c.his_to), late = CourseSeconds(in, c.his_at) > kCourseLimit;
        if (there && !here && !late) return;
        c.too_long += late, c.his = CourseHis::None;
        Event("course: his course %u: %s after %.1f s", c.question, here ? "both have arrived" : late ? "NOT ARRIVED AFTER TWO MINUTES" : "the line went in the flight", CourseSeconds(in, c.his_at));
    }
}
inline void CourseStep(Course& c, const CourseIn& in) {
    const bool there = in.line && in.mine->state == 2 && in.his->state == 2;
    MyCourseStep(c, in, there);
    HisCourseStep(c, in, there);
    if (c.ask != CourseAsk::Line && c.his != CourseHis::Shown) {
        if (!g_course_pressed) CourseCloseWindow();
        c.ask = CourseAsk::Line;
    }
    c.ways.hold(c.ask == CourseAsk::Open && in.world);
    if (c.dark && c.his != CourseHis::Darkens) {
        BYTE at[16];
        uint16_t region = 0;
        const bool here = in.world && !(g_echo.s.bits0 & kCourseTravel) && !in.mine->moving && c.ways.point(at, &region) && !memcmp(at, c.his_to, 16);
        if (!here) c.here_at = 0;
        else if (!c.here_at) c.here_at = in.now;
        if (here && !c.room && !CourseDark()) c.dark = false;
        else if (here ? c.room || CourseSeconds(in, c.here_at) > 3 : CourseSeconds(in, c.dark_at) > kCourseLimit) {
            if (!c.room || !here) Event("course: THE BLACK SCREEN WAS LEFT BY THE GAME: the mod gives the light back");
            CourseLight(c);
        }
    }
    c.owed = c.owed && there && in.his->answer == c.number && in.his->says == 1 && !CourseArrived(c, c.to);
    g_place.agreed = !in.host && (c.mine == CourseMine::Agreed || c.mine == CourseMine::Flies || c.owed);
    c.tip = (c.his == CourseHis::Shown && !in.menu) || in.now < c.tip_until;
    g_course_tip = c.tip;
    const bool free = c.mine == CourseMine::Asks || (c.mine == CourseMine::None && c.his < CourseHis::Agreed && (in.host || c.his == CourseHis::None));
    InterlockedExchange(&c.way, !in.line ? 0 : there && free ? 1 : 2);
}
inline bool AboardShip() { return g_ship_one.mine[0].state == 2 && g_ship_one.mine[0].aboard; }
inline bool CourseLine() { return g_two_pcs && g_pair.open && g_pair.seen == LineState::Open && g_leave.phase == LeavePhase::Idle && !g_echo.on_title; }
inline CourseIn CourseInNow(bool world) {
    const SkyIn line = SkyInNow(world && g_echo.sam_model);
    CourseIn in = {};
    in.host = g_pair.wire.pair.role == PairRole::Host, in.now = Now();
    in.line = line.open && CourseLine(), in.region = static_cast<uint16_t>(line.mine & 0xFFFF);
    in.world = line.world && g_echo.sam_entity, in.never = (g_echo.s.bits0 & kCourseNever) != 0, in.riding = MyRide() != nullptr;
    in.mine = g_ship_one.mine, in.his = g_ship_one.his;
    const BYTE* const ui = Global(kUiHolder);
    in.menu = (g_echo.s.bits0 & kCourseMenus) || (ui && Rd<BYTE*>(ui, 0) && Call<BYTE>(kMenuIsOpen, Rd<BYTE*>(ui, 0)));
    in.fights = (g_echo.s.bits0 & kCourseFights) != 0, in.map = (g_echo.s.bits0 & kCourseMap) != 0, in.stands = in.line && (line.his & kWordStands) && line.his_at && line.micro - line.his_at < kWordFor;
    if (g_course.his == CourseHis::Shown && g_course.ask == CourseAsk::Line && !g_course.no_window && !g_course.never_window && !in.menu)
        in.calm = !in.riding && !in.fights && !(LiftReasons() & (kNotFirm & ~Reason(41) & ~Reason(30) & ~Reason(39)));
    const BYTE* const keys = ui ? Rd<const BYTE*>(ui, 0xD8) : nullptr;
    in.key = keys && ((Rd<uint32_t>(keys, 0x1980 + kMapKey / 32 * 4) | Rd<uint32_t>(keys, 0x19B0 + kMapKey / 32 * 4)) >> kMapKey % 32 & 1);
    const BYTE* const screen = Global(kFeedHolder);
    const BYTE *const tips = screen ? Rd<const BYTE*>(screen, 0x98) : nullptr, *const news = screen ? Rd<const BYTE*>(screen, 0x1D0) : nullptr;
    const BYTE* const tip = tips && Rd<int>(tips, 0x58) > 0 ? Rd<const BYTE*>(tips, 0x60) : nullptr;
    in.tip = (tip && (Rd<LONG64>(tip, 0x30) || Rd<LONG64>(tip, 0x28) || tip[0x67])) || (news && news[0x138]);
    BYTE* const buttons = in.riding ? Global(kButtons) : nullptr;
    in.same_key = buttons && (Call<BYTE>(kSameButton, buttons + 0x100, kMapKey, kGetOffKey) || Call<BYTE>(kSameButton, buttons + 0x418, kMapKey, kGetOffKey));
    return in;
}
inline void CourseBroken(Course& c, ShipOne& me, bool line, LONG64 now) {
    InterlockedExchange(&c.way, line ? 2 : 0), me.ask = me.answer = 0, me.says = 0, g_course_tip = 0;
    c.ways.hold(false);
    if (c.dark) Guarded(&c.light_dead, "the light after a broken course", [&] {
        const BYTE* const m = Global(kShipManager);
        const bool travels = (g_echo.s.bits0 & kCourseTravel) || (m && (Rd<uint32_t>(m, 0xC0) & 0xE0E0));
        if (!travels || now - c.dark_at > kCourseLimit * g_echo.freq) CourseLight(c), Event("course: broken, and the light is back");
    });
}
inline void CourseStep(bool world) {
    Course& c = g_course;
    if (!g_course_hooks.on) return;
    Guarded(&c.dead, "the course of the ship", [&] { CourseStep(c, CourseInNow(world)), CourseTellStep(g_course_tell, Now()); });
    if (c.dead) g_place.agreed = false, CourseBroken(c, g_ship_one.mine[0], CourseLine(), Now());
}

inline void CourseYesHook(BYTE* listener) {
    Course& c = g_course;
    int what = 0;
    if (!g_echo.off) {
        Guarded(&c.dead, "the course of the ship", [&] { what = CourseYes(c, listener); });
        if (c.dead) what = c.way ? 2 : 0;
    }
    char text[256];
    if (what == 1) {
        if (!g_echo.off && c.waits && c.listener == listener && !c.said_waiting)
            Guarded(&c.box_dead, "the words in the question", [&] { if (CourseWords(text, course_words::kWaiting)) SayInQuestion(text), c.said_waiting = true, ++c.boxes; });
        return;
    }
    if (what == 2 && !c.dead && !g_echo.off) {
        bool said = false;
        Guarded(&c.box_dead, "the words in the question", [&] { if (CourseQuestionOpen() && CourseWords(text, course_words::kNotNow)) SayInQuestion(text), said = true, ++c.boxes; });
        if (said) return void((c.turning = listener, c.turning_page = Rd<BYTE*>(listener, 0x10), c.turned_for = 0));
    }
    reinterpret_cast<void (*)(BYTE*)>((what ? g_course_hooks.no : g_course_hooks.yes).call_original)(listener);
}
inline void CourseNoHook(BYTE* listener) {
    if (!g_echo.off) Guarded(&g_course.dead, "the course of the ship", [&] { CourseTakenBack(g_course, listener); });
    reinterpret_cast<void (*)(BYTE*)>(g_course_hooks.no.call_original)(listener);
}
inline uint64_t CoursePageHook(BYTE* page, uint64_t a, uint64_t b, uint64_t d) {
    Course& c = g_course;
    int what = 0;
    BYTE step = 0;
    bool busy = false;
    if (!g_echo.off) {
        Guarded(&c.dead, "the course of the ship", [&] {
            what = CourseBefore(c, page);
            const BYTE *const menu = Rd<BYTE*>(page, 0xB0), *const ship = Global(kShipManager);
            step = menu ? menu[0x24] : static_cast<BYTE>(0), busy = ship && (Rd<uint32_t>(ship, 0xC0) & 0x40);
        });
        if (c.dead && what) what = kCourseDrop;
        else if (c.dead && c.waits && c.page == page) Guarded(&c.no_dead, "the no to a held course", [&] { c.waits = false, what = CourseHeld(c, page) ? kCourseDrop : 0; });
    }
    if (what) reinterpret_cast<void (*)(BYTE*)>((what == kCourseLet ? g_course_hooks.yes : g_course_hooks.no).call_original)(c.listener);
    if (what == kCourseLet) InterlockedExchange(&c.let, c.held);
    const uint64_t r = reinterpret_cast<uint64_t (*)(BYTE*, uint64_t, uint64_t, uint64_t)>(g_course_hooks.page.call_original)(page, a, b, d);
    if (!g_echo.off) Guarded(&c.dead, "the course of the ship", [&] { CourseAfter(c, page, step, busy); });
    return r;
}

inline void PrepareShipCourse(NearPage& page) {
    static const struct { uint32_t at; BYTE n, bytes[16]; } known[] = {
        {kCourseYes, 10, {0x40, 0x53, 0x48, 0x83, 0xEC, 0x20, 0x48, 0x8B, 0x59, 0x10}},
        {0x14C1EC4, 11, {0x48, 0x8B, 0x8B, 0xB0, 0x00, 0x00, 0x00, 0x0F, 0xB6, 0x51, 0x25}},
        {0x14C1EE6, 8, {0x8B, 0x41, 0x44, 0xC1, 0xE8, 0x04, 0xA8, 0x01}},
        {0x14C1F1C, 11, {0x48, 0x8B, 0x83, 0xB0, 0x00, 0x00, 0x00, 0x83, 0x48, 0x20, 0x01}},
        {kCourseNo, 10, {0x40, 0x53, 0x48, 0x83, 0xEC, 0x20, 0x48, 0x8B, 0x59, 0x10}},
        {0x14C1FA9, 9, {0x48, 0x8B, 0x8B, 0xB0, 0x00, 0x00, 0x00, 0x33, 0xD2}},
        {kCourseMenu, 6, {0x40, 0x53, 0x48, 0x83, 0xEC, 0x20}},
        {0x14C1452, 5, {0xC6, 0x44, 0x24, 0x30, 0x2F}},
        {0x14C1789, 4, {0x48, 0x89, 0x51, 0x28}},
        {kCoursePage, 6, {0x40, 0x55, 0x48, 0x83, 0xEC, 0x30}},
        {0x14C24BD, 15, {0x48, 0x8B, 0xE9, 0x48, 0x8B, 0x90, 0xA0, 0x00, 0x00, 0x00, 0x48, 0x83, 0x7A, 0x48, 0x00}},
        {0x14C2753, 3, {0x4C, 0x8B, 0x35}},
        {0x14C275A, 7, {0x41, 0x8B, 0x86, 0xC0, 0x00, 0x00, 0x00}},
        {0x14C276C, 11, {0x49, 0x8B, 0x40, 0x28, 0x49, 0x89, 0x86, 0xC8, 0x00, 0x00, 0x00}},
        {0x14C2824, 11, {0x41, 0x81, 0x8E, 0xC0, 0x00, 0x00, 0x00, 0x80, 0x00, 0x00, 0x00}},
        {0x14C284A, 4, {0xC6, 0x40, 0x24, 0x06}},
        {kTipRest, 16, {0x48, 0x8B, 0x41, 0x60, 0x48, 0x85, 0xC0, 0x74, 0x19, 0x48, 0x83, 0x78, 0x30, 0x00, 0x75, 0x0F}},
        {0x1692546, 16, {0x48, 0x83, 0x78, 0x28, 0x00, 0x75, 0x08, 0x80, 0x78, 0x67, 0x00, 0x0F, 0x95, 0xC0, 0xC3, 0xB0}},
        {0xFE516A, 14, {0x48, 0x8B, 0x82, 0xD0, 0x01, 0x00, 0x00, 0x80, 0xB8, 0x38, 0x01, 0x00, 0x00, 0x00}},
        {0xFE4774, 5, {0xBA, 0x9E, 0x00, 0x00, 0x00}},
        {0xFE4780, 13, {0xC5, 0xFA, 0x10, 0x15, 0xF8, 0xCB, 0x47, 0x02, 0xE8, 0xB3, 0x1A, 0xEA, 0xFF}},
        {0x1693EA3, 7, {0x48, 0x8B, 0x88, 0xD8, 0x00, 0x00, 0x00}},
        {0x1693EAA, 10, {0xF7, 0x81, 0x90, 0x19, 0x00, 0x00, 0x00, 0x00, 0x00, 0x40}},
        {kMenuIsOpen, 10, {0x48, 0x8B, 0x81, 0xB8, 0x19, 0x00, 0x00, 0x48, 0x85, 0xC0}},
        {kAskWindow, 16, {0x48, 0x89, 0x5C, 0x24, 0x10, 0x55, 0x56, 0x57, 0x41, 0x54, 0x41, 0x55, 0x41, 0x56, 0x41, 0x57}},
        {0x14A0C75, 14, {0x48, 0x8B, 0x99, 0xB8, 0x19, 0x00, 0x00, 0x48, 0x8D, 0x8B, 0xB8, 0x00, 0x00, 0x00}},
        {0x14A0CA3, 5, {0x66, 0x83, 0x4B, 0x64, 0x04}},
        {0x14A0CBB, 7, {0xC6, 0x83, 0xB1, 0x00, 0x00, 0x00, 0x01}},
        {0x14A0CC2, 7, {0x48, 0x89, 0xBB, 0xA8, 0x00, 0x00, 0x00}},
        {0x14AA848, 4, {0x48, 0x8B, 0x4B, 0x10}},
        {0x14FFC71, 7, {0x80, 0xBA, 0xB1, 0x00, 0x00, 0x00, 0x00}},
        {0x14FFC96, 5, {0xE8, 0x55, 0x27, 0xDE, 0x00}},
        {0x14FFCA0, 8, {0x48, 0x83, 0xBA, 0xA8, 0x00, 0x00, 0x00, 0x00}},
        {kAskClose, 7, {0x48, 0x8B, 0x05, 0x01, 0x57, 0xDA, 0x04}},
        {kTextGiven, 6, {0x48, 0x89, 0x5C, 0x24, 0x10, 0x57}},
        {0x14A0840, 16, {0x48, 0x89, 0x5C, 0x24, 0x10, 0x57, 0x48, 0x83, 0xEC, 0x20, 0x48, 0x8B, 0x81, 0xB8, 0x19, 0x00}},
        {kSameButton, 8, {0x48, 0x83, 0xEC, 0x28, 0x48, 0x63, 0x41, 0x08}},
        {0xF651E2, 7, {0x49, 0x81, 0xC3, 0x90, 0x00, 0x00, 0x00}},
        {0xF6522D, 7, {0x49, 0x8D, 0x8B, 0x88, 0x03, 0x00, 0x00}},
        {0xF65236, 4, {0x49, 0x8D, 0x4B, 0x70}},
        {kGoDark, 10, {0x48, 0x89, 0x6C, 0x24, 0x18, 0x57, 0x48, 0x83, 0xEC, 0x20}},
        {kDarkOrOnTheWay, 14, {0x48, 0x89, 0x5C, 0x24, 0x08, 0x57, 0x48, 0x83, 0xEC, 0x20, 0x48, 0x8D, 0x59, 0x20}},
        {kDarkening, 14, {0x48, 0x89, 0x5C, 0x24, 0x08, 0x57, 0x48, 0x83, 0xEC, 0x20, 0x48, 0x8D, 0x59, 0x20}},
        {kGoLight, 6, {0x40, 0x56, 0x48, 0x83, 0xEC, 0x30}},
        {0x13C0EE9, 9, {0xC6, 0x47, 0x10, 0x00, 0xBA, 0x7E, 0xB2, 0xC8, 0x74}},
        {kCourseCan, 15, {0x48, 0x89, 0x5C, 0x24, 0x08, 0x48, 0x89, 0x74, 0x24, 0x10, 0x48, 0x89, 0x7C, 0x24, 0x18}},
        {0xBBDD10, 13, {0x80, 0xBF, 0xD8, 0x00, 0x00, 0x00, 0x00, 0x75, 0x04, 0x83, 0x4B, 0x10, 0x04}},
        {kCourseCanDone, 13, {0x48, 0x89, 0x5C, 0x24, 0x08, 0x57, 0x48, 0x83, 0xEC, 0x20, 0x48, 0x8B, 0xD9}},
        {0xBBA65F, 4, {0x48, 0x83, 0xC1, 0x58}},
        {0xBBDD72, 6, {0x88, 0x86, 0xD0, 0x00, 0x00, 0x00}},
    };
    CourseHooks& h = g_course_hooks;
    h.on = false;
    for (const auto& k : known)
        if (memcmp(g_echo.base + k.at, k.bytes, k.n)) return Event("course: the game's code differs at %X: every course is the game's own", k.at);
    BYTE *const code = page.Take(), *const target = g_echo.base + kTipShows;
    if (!code) return Event("course: no room for its hooks");
    BYTE stub[32] = {0x48, 0xB8, 0, 0, 0, 0, 0, 0, 0, 0, 0x80, 0x38, 0x00, 0x75, 0x0E, 0x83, 0x79, 0x58, 0x00, 0x7E, 0x05, 0xE9, 0, 0, 0, 0, 0x32, 0xC0, 0xC3, 0xB0, 0x01, 0xC3};
    const volatile BYTE* const flag = &g_course_tip;
    const int back = static_cast<int>(g_echo.base + kTipRest - (code + 26)), there = static_cast<int>(code - (target + 5));
    memcpy(stub + 2, &flag, 8), memcpy(stub + 22, &back, 4), memcpy(code, stub, sizeof(stub));
    const BYTE now[8] = {0x83, 0x79, 0x58, 0x00, 0x7E, 0x22, 0x48, 0x8B};
    BYTE then[8] = {0xE9, 0, 0, 0, 0, 0xCC, 0x48, 0x8B};
    memcpy(then + 1, &there, 4);
    h.on = h.tip.Prepare(target, now, then) && h.yes.Prepare(page, g_echo.base + kCourseYes, reinterpret_cast<const void*>(&CourseYesHook), 6) &&
           h.no.Prepare(page, g_echo.base + kCourseNo, reinterpret_cast<const void*>(&CourseNoHook), 6) &&
           h.page.Prepare(page, g_echo.base + kCoursePage, reinterpret_cast<const void*>(&CoursePageHook), 6);
    if (!h.on) Event("course: its hooks could not be prepared");
}
inline void OpenShipCourse() {
    CourseHooks& h = g_course_hooks;
    if (!h.on || (h.tip.Enable() && h.no.Enable() && h.page.Enable() && h.yes.Enable())) return;
    h.yes.Disable(), h.page.Disable(), h.no.Disable(), h.tip.Disable(), h.on = false;
}
inline void LogShipCourse() {
    const Course& c = g_course;
    if (!g_log_now || !g_two_pcs) return;
    static constexpr const char* kMine[] = {"none", "asked", "agreed", "flies"};
    static constexpr const char* kHis[] = {"none", "waits for me", "asked", "agreed", "gets dark", "flies"};
    g_log_now("course: %s; mine %s, his %s, last: %s | mine: asked %d, yes %d, no %d, not now %d, no answer %d, taken back %d, line lost %d, flown %d (alone %d), turned away %ld | his: asked %d, I said yes %d (in a vehicle %d), not now %d, followed %d, did not move %d | menus that opened under the held key %d (in a vehicle %d); flights over two minutes %d; last wait for my ship after his go %d s; lines not said %d | given to the feed %d (again %d); asked in the window %d, it did not come %d | my yes by the window %d, by the map key %d, by my map opening %d (under a tip of the game %d), my no %d | words put into my open question %d%s | his hands held %d (steps not %d%s), windows a fight took %d",
              !g_course_hooks.on ? "OFF (the game's code differs)" : c.dead ? "OFF AFTER A FAULT" : "on", kMine[static_cast<int>(c.mine)], kHis[static_cast<int>(c.his)], c.why, c.asks, c.yes, c.no, c.not_now, c.late, c.back, c.lost,
              c.flights, c.alone, c.turned, c.asked, c.said_yes, c.holds_riding, c.said_not_now, c.followed, c.failed, c.opened_on, c.opened_riding, c.too_long, c.waited, c.unsaid,
              c.lines, c.repeats, c.windows, c.no_windows, c.by_window, c.by_key, c.by_map, c.tips, c.said_no, c.boxes, c.box_dead ? " (OFF AFTER A FAULT)" : "",
              g_course_hands.times, g_course_hands.no_steps, g_course_hands.dead || g_course_hands.let_dead ? ", OFF AFTER A FAULT" : g_course_hands.ready ? "" : ", OFF: the code differs", c.by_fight);
}

}
