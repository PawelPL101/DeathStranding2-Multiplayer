#pragma once

namespace ds2coop {

constexpr uint32_t kShowBig = 0x14CC580, kHideBig = 0x14CC7B0;
constexpr uint32_t kMenuIsOpen = 0x149FE50;
constexpr int kBigCorner = 5;
constexpr float kBigX = 960, kBigY = 200;
constexpr double kJoinLongest = 60;
constexpr double kJoinStuck = 10, kJoinLoads = 90;
constexpr double kJoinSettles = 1;
constexpr float kBigStays = 75;
constexpr char kStillConnecting[] = "You're still connecting. This can take up to a minute.";
constexpr LONG64 kJoinFights = 1ll << 16 | 1ll << 34 | 1ll << 54 | 1ll << 57 | 1ll << 58;

struct JoinText {
    LONG64 since = 0, ready = 0;
    LONG64 loads = 0, stuck = 0, story = 0, step = 0;
    int yields = 0;
    bool yielding = false;
    bool shows = false, done = false;
    LONG shown = 0;
    const char* why = "";
};
struct JoinIn {
    bool world, title, guest, calling, open;
    bool mine_away, his_known, his_here;
    bool arrived, fights;
    bool story;
    bool begins, travels, menu, stuck;
    LONG64 now;
    void (*hold)(bool);
    void (*screen)(bool);
};
inline JoinText g_join;
inline volatile LONG g_join_dead = 0;
inline bool g_join_on = false;

inline BYTE* BigTexts() {
    BYTE* const holder = Rd<BYTE*>(g_echo.base, kFeedHolder);
    return holder ? Rd<BYTE*>(holder, 0x50) : nullptr;
}
inline bool ShowBig(const char* text, float seconds) {
    if (!BigTexts()) return false;
    BYTE *line = g_echo.base + kNoText, *none = g_echo.base + kNoText;
    Call<void>(kSetText, &line, text, static_cast<int>(strlen(text)));
    Call<void>(kShowBig, kBigCorner, kBigX, kBigY, &line, &none, seconds);
    Call<void>(kFreeText, &line);
    return true;
}
inline void HideBig(const char* ours) {
    BYTE* const all = BigTexts();
    BYTE* const first = all && Rd<int>(all, 0x48) > 0 ? Rd<BYTE*>(all, 0x50) : nullptr;
    const char* const shows = first ? Rd<const char*>(first, 0) : nullptr;
    if (shows && *ours && !strcmp(shows, ours)) Call<void>(kHideBig, static_cast<BYTE>(0));
}

inline void JoinEnds(JoinText& j, const JoinIn& in, const char* why) {
    in.hold(false), in.screen(false);
    if (j.shows && in.world) HideBig(kStillConnecting);
    j.shows = false, j.done = true, j.why = why;
    Event("join: %s, %.1f s after he was in the world", why, j.since ? static_cast<double>(in.now - j.since) / static_cast<double>(g_echo.freq) : 0.0);
}
inline void JoinStep(JoinText& j, const JoinIn& in) {
    if (in.title) {
        if (j.since || j.done) in.hold(false), in.screen(false);
        const LONG shown = j.shown;
        return void((j = JoinText{}, j.shown = shown));
    }
    if (j.done) return;
    if (!in.guest) return void((j.since && (JoinEnds(j, in, "nobody else is there, or he hosts"), true)));
    if (!in.open && !in.calling) return void((j.since && (JoinEnds(j, in, "there is no line"), true)));
    const auto seconds = [&](LONG64 since) { return static_cast<double>(in.now - since) / static_cast<double>(g_echo.freq); };
    const LONG64 took = j.step ? in.now - j.step : 0;
    j.step = in.now;
    if (in.menu) {
        j.yields += !j.yielding, j.yielding = true, j.ready = j.stuck = 0;
        if (j.since) j.since += took;
        if (j.loads) j.loads += took;
        in.hold(false), in.screen(false);
        if (j.shows && in.world) HideBig(kStillConnecting);
        return void(j.shows = false);
    }
    j.yielding = false;
    if (!in.world) {
        in.hold(false);
        if (!j.loads && in.begins) j.loads = in.now;
        return in.screen((in.begins || in.travels) && !in.fights && seconds(j.loads ? j.loads : in.now) < kJoinLoads);
    }
    if (!j.since) j.since = in.now;
    if (!(in.open && in.arrived && in.his_known && in.his_here && !in.mine_away)) j.ready = 0;
    else if (!j.ready) j.ready = in.now;
    if (j.ready && seconds(j.ready) >= kJoinSettles) return JoinEnds(j, in, "he is in");
    if (!in.stuck) j.stuck = 0;
    else if (!j.stuck) j.stuck = in.now;
    if (j.stuck && seconds(j.stuck) >= kJoinStuck) return JoinEnds(j, in, "the game does not let him be taken to the host now: he plays on where he is");
    if (!in.story) j.story = 0;
    else if (!j.story) j.story = in.now;
    if (j.story && seconds(j.story) >= kJoinStuck) return JoinEnds(j, in, "the host is at a place of his story: he plays on where he is, and is asked when it goes on");
    if (seconds(j.since) >= kJoinLongest) return JoinEnds(j, in, "A MINUTE IS OVER, and he is let go all the same");
    in.hold(!in.fights), in.screen(!in.fights);
    if (!j.shows && ShowBig(kStillConnecting, kBigStays)) j.shows = true, ++j.shown, Event("join: he is told that he is still connecting");
}
inline bool StillJoining() {
    if (kSeat != 1) return ds2more::g_joining;
    return ds2more::g_joining = g_two_pcs && g_join_on && !g_join_dead && g_pair.wire.pair.role == PairRole::Join && !g_join.done;
}
inline void JoinStep(bool world) {
    if (!g_join_on || !g_two_pcs) return;
    const SkyIn line = SkyInNow(world && g_echo.sam_model);
    constexpr uint32_t away = kWordScene | kWordMoving | kWordNoSteps;
    JoinIn in = {};
    in.world = line.world && g_echo.sam_entity && !(g_echo.s.bits0 & kLeaveBits), in.title = g_echo.on_title;
    in.guest = g_pair.wire.pair.role == PairRole::Join;
    const bool stops = g_pair.wire.left || KickHolds() || g_echo.on_title;
    in.open = !stops && line.open && g_pair.seen == LineState::Open;
    in.calling = !stops && g_pair.open && !g_pair.why && g_pair.seen == LineState::Calling;
    in.mine_away = (line.mine & away) != 0 || !(line.mine & kWordHere);
    in.his_known = line.his_at && line.micro - line.his_at < kWordFor;
    in.his_here = (line.his & kWordHere) != 0;
    in.arrived = !g_lift_on || g_lift_dead || g_lift.phase == LiftPhase::Done || (line.his_at && LiftClosed(line.mine, line.his));
    const uint32_t his_map = line.his & 0xFFFF;
    in.story = in.open && in.his_known && in.his_here && his_map != 100 && his_map != 200 && his_map != kNoArea && his_map != (line.mine & 0xFFFF);
    in.begins = world && !in.title && !line.world;
    in.travels = g_lift.phase == LiftPhase::Asked || g_lift.phase == LiftPhase::Travels;
    in.stuck = in.open && g_lift.phase == LiftPhase::Waits && (g_lift.reasons != 0 || g_lift.states != 0 || g_lift.states2 != 0);
    constexpr LONG64 busy = 1ll << 13 | 1ll << 24 | 1ll << 31, pages = 0x3Fll | 1ll << 6 | 1ll << 7 | 1ll << 8 | 1ll << 9 | 1ll << 10 | 1ll << 12 | 1ll << 14 | 1ll << 19 | 1ll << 20 | 1ll << 21 | 1ll << 30 | 1ll << 38 | 1ll << 40 | 1ll << 45;
    const LONG64 now_on = g_echo.s.bits0;
    const BYTE* const ui = Global(kUiHolder);
    in.menu = world && !(now_on & busy) && !in.travels && ((now_on & pages) || (ui && Rd<BYTE*>(ui, 0) && Call<BYTE>(kMenuIsOpen, Rd<BYTE*>(ui, 0))));
    in.fights = (g_echo.s.bits0 & kJoinFights) != 0, in.now = Now(), in.hold = [](bool on) { HoldHands(g_join_hands, on); }, in.screen = &ShowJoinScreen;
    Guarded(&g_join_dead, "the guest comes in", [&] { JoinStep(g_join, in); });
    if (g_join_dead) HoldHands(g_join_hands, false), ShowJoinScreen(false);
}
inline void PrepareJoinText() {
    static const struct { uint32_t at; BYTE n, bytes[24]; } known[] = {
        {kMenuIsOpen, 10, {0x48, 0x8B, 0x81, 0xB8, 0x19, 0x00, 0x00, 0x48, 0x85, 0xC0}},
        {0x14CC580, 24, {0x48, 0x8B, 0xC4, 0x48, 0x89, 0x58, 0x08, 0x48, 0x89, 0x78, 0x10, 0x55, 0x48, 0x8D, 0x68, 0xA8, 0x48, 0x81, 0xEC, 0x50, 0x01, 0x00, 0x00, 0xC5}},
        {0x14CC5C9, 3, {0x89, 0x5D, 0xD4}},
        {0x14CC622, 7, {0x48, 0x8B, 0x05, 0xD7, 0x26, 0xD1, 0x08}},
        {0x14CC632, 4, {0x4C, 0x8B, 0x40, 0x50}},
        {0x14CC636, 4, {0x49, 0x63, 0x40, 0x48}},
        {0x14CC7B0, 23, {0x48, 0x8B, 0x05, 0x49, 0x25, 0xD1, 0x08, 0x44, 0x0F, 0xB6, 0xC1, 0x48, 0x8B, 0x50, 0x50, 0x48, 0x83, 0xC2, 0x48, 0xE9, 0x68, 0xD9, 0x19}},
    };
    bool same = true;
    for (const auto& k : known) same = same && !memcmp(g_echo.base + k.at, k.bytes, k.n);
    g_join_on = same;
}
inline void LogJoinText() {
    if (g_log_now && g_two_pcs) g_log_now("join: %s; text shown %d times, %s%s | held %d times (steps not %d%s) | warning over the screen %ld times, not to be seen %ld, no window %ld%s", !g_join_on ? "OFF (the game's code differs)" : g_join_dead ? "OFF AFTER A FAULT" : "on", g_join.shown, g_join.done ? "over: " : g_join.since ? "he is coming in" : "not begun", g_join.why,
                                              g_join_hands.times, g_join_hands.no_steps, g_join_hands.dead || g_join_hands.let_dead ? ", OFF AFTER A FAULT" : g_join_hands.ready ? "" : ", OFF: the code differs",
                                              g_join_screen.shown, g_join_screen.not_seen, g_join_screen.no_window, g_join_screen.dead ? ", OFF AFTER A FAULT" : "");
}

}
