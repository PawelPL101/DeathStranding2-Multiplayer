// Includes code from Stranded Together 2 by TrollTaylor, https://github.com/TrollTaylor/stranded-together-2 (changed)
// Copyright (C) 2026 TrollTaylor and contributors, GPL-3.0.
#pragma once

namespace ds2coop {

constexpr uint32_t kGameStateOf = 0x623E4C0, kNetworks = 0x623E000;
constexpr uint32_t kNetByGuid = 0x4990D0, kNetGoesTo = 0x493F10, kNetNodeOf = 0x48BF30, kNetBegins = 0x48C0D0;
constexpr LONG64 kResultShown = 1ll << 12, kOwnScene = 1ll | 1ll << 3 | 1ll << 10 | 1ll << 14 | 1ll << 15 | 1ll << 41, kStoryLoads = 1ll << 24 | 1ll << 31;
constexpr double kAnswerIn = 25, kThereIn = 75, kStoryRests = 2.5, kFollowsAfter = 0.5, kFreeIn = 8, kNotAgain = 300, kBesideFor = 5, kDownMost = 600, kDownFor = 3, kAheadEvery = 150, kAheadSoon = 8;
constexpr char kStoryAsk[] = "%s's story goes on. Do you want to be there?", kStoryBusy[] = "%s can't join your story right now.", kStoryNo[] = "%s stays where they are.";
constexpr wchar_t kStoryWaits[] = L"WAITING FOR THE OTHER PLAYER", kStoryWaits2[] = L"They are choosing whether to join you for this part of the story.", kStoryComes2[] = L"They are on their way.",
                  kStoryVotes[] = L"WAITING FOR EVERYONE'S VOTE", kStoryRest[] = L"WAITING FOR EVERYONE ELSE", kStoryRest2[] = L"It goes on as soon as everyone has voted.",
                  kStoryGoes[] = L"JOINING THE STORY", kStoryGoes2[] = L"Your own game is kept. You'll be back at this exact spot afterwards.", kStoryResult[] = L"WAITING FOR THE HOST", kStoryResult2[] = L"They are looking at the result of their delivery.", kStoryDown[] = L"YOU WERE DOWN", kStoryDown2[] = L"You'll be back beside the others in a moment.", kStoryHome[] = L"BACK TO YOUR OWN GAME", kStoryHome2[] = L"Nothing of yours was changed.";

enum StoryPhase : LONG { kStoryQuiet, kStoryOffers, kStoryWaitsFor, kStoryRuns };
enum GuestPhase : LONG { kGuestNone, kGuestAsked, kGuestNo, kGuestBusy, kGuestComes, kGuestThere, kGuestPlays, kGuestGoesHome, kGuestFell, kGuestNeeds };

struct StorySays {
    LONG serial, phase, block, scenes;
    ds2more::StoryScene scene;
    LONG into;
    LONG skips;
    LONG over;
    LONG plays;
    LONG stands;
    LONG loads;
    LONG frame, framed;
    LONG wants, of;
    char who[32];
    LONG chose;
    StepsOn steps;
};
static_assert(sizeof(StorySays) <= kVisitData);
struct SceneNow {
    bool any = false;
    BYTE kind = 0;
    ds2more::StoryScene is = {};
    BYTE* network = nullptr;
    const BYTE* recipe = nullptr;
};
struct StoryVisit {
    LONG64 scene_over = 0;
    bool ending = false;
    LONG64 covered = 0;
    LONG64 steps_wait = 0;
    LONG64 begun_at = 0;
    volatile LONG dead = 0, home_dead = 0;
    int64_t meeting = 0;
    LONG64 since = 0, last_scene = 0, goes_at = 0;
    LONG told_no = 0;
    BYTE done[16] = {};
    bool held = false, snapped = false, loaded = false, again = false;
    LONG64 rests = 0;
    LONG rests_for = 0;
    LONG fight_for = 0;
    LONG expected = 0, fell[ds2more::kSeats] = {};
    LONG64 scene_at = 0;
    LONG64 calm = 0, ahead = 0, idle = 0;
    GuestPhase me = kGuestNone;
    LONG serial = 0, scenes = 0, asked = 0;
    LONG brought = 0, brought_now = 0;
    LONG64 aside_at = 0, aside_did = 0;
    LONG64 at = 0, other = 0;
    bool window = false, loads = false, own = false;
    int step = 0;
    LONG kept = 0, used = 0, falls = 0;
    LONG64 down = 0, seen = 0;
    bool was_scene = false, covers = false;
    wchar_t votes[48] = {};
    LONG64 beside = 0;
    BYTE wish[16] = {};
    ds2more::StoryScene theirs = {};
    int offered = 0, joined = 0, refused = 0, homes = 0, begun = 0, not_begun = 0, late = 0, aheads = 0, agains = 0, backs = 0, asides = 0;
    double waited = 0, load = 0;
#ifdef DS2COOP_HIDDEN
    volatile LONG test = 0;
    bool told = false;
    int says = 0;
#endif
};
inline StoryVisit g_visit;
inline JoinScreen g_story_screen, g_vote_screen;

inline double StorySeconds(LONG64 since) { return static_cast<double>(Now() - since) / static_cast<double>(g_echo.freq); }
inline void StoryScreen(const wchar_t* big, const wchar_t* small_) {
    JoinScreen& s = g_story_screen;
    if (!big) {
        if (s.asked) InterlockedExchange64(&g_keys_held, 0);
        return void(InterlockedExchange64(&s.asked, 0));
    }
    InterlockedExchange64(&g_keys_held, Now());
    s.big = big, s.small_ = small_, InterlockedExchange64(&s.asked, Now()), RunScreen(s);
}
inline void StoryHold(bool on) {
    StoryVisit& v = g_visit;
    BYTE* const gm = Global(kGameModule);
    if (v.held == on || !gm) return;
    const Detour& d = on ? g_pauses.stops : g_pauses.goes;
    v.held = on;
    if (d.call_original) reinterpret_cast<bool (*)(BYTE*, BYTE)>(d.call_original)(gm, static_cast<BYTE>(2));
    else Call<bool>(on ? kGamePauses : kGameGoesOn, gm, static_cast<BYTE>(2));
}

inline bool Readable(const void* p) {
    MEMORY_BASIC_INFORMATION m;
    return reinterpret_cast<uintptr_t>(p) >= 0x10000 && !(reinterpret_cast<uintptr_t>(p) & 7) && VirtualQuery(p, &m, sizeof(m)) && m.State == MEM_COMMIT && !(m.Protect & (PAGE_NOACCESS | PAGE_GUARD)) &&
           static_cast<const BYTE*>(p) + 0x20 <= static_cast<const BYTE*>(m.BaseAddress) + m.RegionSize;
}
inline SceneNow WhatPlays(bool story = false) {
    SceneNow s;
    const BYTE *const gs = Global(kGameStateOf), *const table = gs ? Rd<const BYTE*>(gs, 0x188) : nullptr, *const e = table ? Rd<const BYTE*>(table, 0) : nullptr;
    const int room = e ? Rd<int>(table, 0xC) : 0;
    const BYTE* best = nullptr;
    for (int i = 0; i < room && i < 64; ++i) {
        const BYTE* const one = e + i * 0x1C;
        if (Rd<uint32_t>(one, 0x18) && (!best || one[0x14] > best[0x14])) best = one;
    }
    if (!best) return s;
    memcpy(s.is.seq, best, 16), s.kind = best[0x14];
    if (story && s.kind != 1 && s.kind != 7) return s;
    BYTE* const nets = Global(kNetworks);
    BYTE* const* const list = nets ? Rd<BYTE* const*>(nets, 8) : nullptr;
    static struct { BYTE seq[16]; int at; LONG64 looked; } last = {{}, -1, 0};
    const int many = list ? Rd<int>(nets, 0) : 0;
    const bool other = memcmp(last.seq, s.is.seq, 16) != 0;
    if (other) memcpy(last.seq, s.is.seq, 16), last.looked = 0;
    const bool all = !last.looked || Now() - last.looked > g_echo.freq / 20;
    for (int step = last.at >= 0 && last.at < many ? -1 : 0; step < (all ? many : 0); ++step) {
        const int i = step < 0 ? last.at : step;
        if (!step) last.looked = Now();
        BYTE* const n = list[i];
        const BYTE *const recipe = n ? Rd<const BYTE*>(n, 0x58) : nullptr, *const active = recipe && Rd<int>(n, 0x70) > 0 ? Rd<const BYTE*>(n, 0x78) : nullptr;
        for (int k = 0; active && k < Rd<int>(n, 0x70) && k < 8; ++k) {
            const BYTE *const at = Rd<const BYTE*>(active, 8 * k), *const node = at ? Rd<const BYTE*>(at, 8) : nullptr, *const plays = node ? Rd<const BYTE*>(node, 0x20) : nullptr;
            if (!Readable(plays) || memcmp(plays + 0x10, s.is.seq, 16)) continue;
            memcpy(s.is.net, recipe + 0x10, 16), memcpy(s.is.node, node + 0x10, 16), s.network = n, s.recipe = plays, s.any = true, last.at = i;
            return s;
        }
    }
    return s;
}
constexpr uint32_t kIconEvent = 0x332B0F8, kChoiceEvent = 0x3302AD0;
inline bool SceneNeedsHost(const SceneNow& s) {
    if (!s.any || !s.recipe) return false;
    const int n = Rd<int>(s.recipe, 0x108);
    const BYTE* const list = Rd<const BYTE*>(s.recipe, 0x110);
    for (int i = 0; list && i < n && i < 20000; ++i) {
        const BYTE* const e = Rd<const BYTE*>(list, 0x40 * i + 8);
        const BYTE* const type = e ? Rd<const BYTE*>(e, 0) : nullptr;
        if (type == g_echo.base + kIconEvent || type == g_echo.base + kChoiceEvent) return true;
    }
    return false;
}
inline bool SceneBegins(const ds2more::StoryScene& w) {
    BYTE* const nets = Global(kNetworks);
    BYTE* const n = nets ? Call<BYTE*>(kNetByGuid, nets, static_cast<const BYTE*>(w.net)) : nullptr;
    const BYTE* const recipe = n ? Rd<const BYTE*>(n, 0x58) : nullptr;
    const BYTE* const* const nodes = recipe ? Rd<const BYTE* const*>(recipe, 0x30) : nullptr;
    const BYTE* node = nullptr;
    for (int i = 0; nodes && i < Rd<int>(recipe, 0x28); ++i)
        if (nodes[i] && !memcmp(nodes[i] + 0x10, w.node, 16)) node = nodes[i];
    if (!node) return false;
    if (!Rd<int>(n, 0x70) && !Rd<int>(n, 0x100) && !Rd<int>(n, 0x108)) return Call<void>(kNetBegins, n, node), true;
    alignas(16) static BYTE visited[0x210];
    memset(visited, 0, sizeof(visited));
    BYTE* const to = Call<BYTE*>(kNetNodeOf, n, node);
    return to ? Call<void>(kNetGoesTo, n, to, static_cast<BYTE*>(visited)), true : false;
}
constexpr uint32_t kSceneTo = 0x3F8F00, kSceneType = 0x314A378;
constexpr double kStartsIn = 4, kStepBegins = 1.5, kStepWaits = 4, kStaysCovered = 2.5;
constexpr int kFrameLine = 3, kFrameOff = 8, kFrameMost = 900, kPressedBy = 45;
struct SceneStep {
    LONG framed = 0;
    int moved = 0;
    BYTE seq[16] = {}, before[16] = {};
    bool stands = false, pressed = false;
    BYTE* old = nullptr;
    LONG64 old_at = 0, said = 0;
    int ended = 0, aligned = 0, pauses = 0, rested = 0;
    LONG64 until = 0;
    bool rests = false;
    int last = -1, went = 0;
    LONG64 still = 0;
    BYTE needed[16] = {};
};
inline SceneStep g_scene_step;
inline BYTE* RunsAs(const SceneNow& s) {
    BYTE* const at = s.any && s.network ? Rd<BYTE*>(s.network, 0x128) : nullptr;
    return at && Readable(at - 0x20) && Rd<const BYTE*>(at - 0x20, 0) == g_echo.base + kSceneType ? at - 0x20 : nullptr;
}
constexpr uint32_t kUiState = 0xA1DED00;
constexpr uint32_t kPressed = 0x15BA6E0;
inline bool PressesItself(bool due, bool& did) {
    BYTE *const ui = Global(kUiState), *const asks = ui ? Rd<BYTE*>(ui, 0x18) : nullptr;
    if (!asks || Rd<int>(asks, 0x5E8) != 1) return false;
    if (due && !did) did = true, Call<void>(kPressed, asks);
    asks[0xBB] = !did;
    return true;
}
inline bool OwnScene() { return (g_echo.s.bits0 & kOwnScene) || (g_echo.s.bits1 & 1ll << (83 - 64)); }
inline SceneNow HostPlays() {
    if (!OwnScene()) return WhatPlays();
    const bool room = !BrokenOnPurpose(kBreakRoomScene) && (g_echo.s.bits0 & kOwnScene) == 1ll << 3 && !(g_echo.s.bits1 & 1ll << (83 - 64));
    const SceneNow s = room ? WhatPlays(true) : SceneNow{};
    return s.any ? s : SceneNow{};
}
inline bool StoryPlace() {
    const uint32_t area = MyWord(true, false) & 0xFFFF;
    return area != 100 && area != 200;
}

inline bool NoScene(const ds2more::StoryScene& w) {
    for (const BYTE b : w.seq) if (b) return false;
    return true;
}
constexpr uint32_t kPutPlayer = 0x752560;
inline bool StandAside(StoryVisit& v) {
    const BYTE* const sam = static_cast<const BYTE*>(g_echo.sam_model ? g_echo.sam_entity : nullptr);
    BYTE *const all = Global(kPlayerList), *const list = all ? Rd<BYTE*>(all, 0x40) : nullptr, *const player = list ? Rd<BYTE*>(list, 0) : nullptr;
    const int me = ds2more::g_table.me > 1 ? ds2more::g_table.me : 2;
    if (!sam || !player) return false;
    double from[3], to[3];
    memcpy(from, sam + 0xE8, 24);
    for (int k = 0; k < kLaidRing; ++k) {
        if (!SpotBeside(from, (k + (me - 2) * 3) % kLaidRing, to)) continue;
        const double off = sqrt((to[0] - from[0]) * (to[0] - from[0]) + (to[1] - from[1]) * (to[1] - from[1]));
        if (off < 1.3 && off > 0.1) for (int i = 0; i < 2; ++i) to[i] = from[i] + (to[i] - from[i]) * 1.3 / off;
        alignas(32) BYTE place[0x40] = {};
        to[2] -= 0.2, memcpy(place, to, 24), memcpy(place + 0x18, sam + 0x100, 36);
        return Call<void>(kPutPlayer, player, static_cast<const void*>(place), 0, 0, 0), ++v.asides, true;
    }
    return false;
}

inline LONG Answers(LONG serial, LONG from, LONG to) {
    LONG n = 0;
    for (int i = 0; i < ds2more::kSeats; ++i) n += ds2more::g_story_heard[i] == serial && ds2more::g_story_answer[i] >= from && ds2more::g_story_answer[i] <= to;
    return n;
}
inline LONG OthersOpen() {
    LONG n = 0;
    for (const LONG s : ds2more::g_pause_seat) n += s != 0;
    return n;
}
inline void HostStory(StoryVisit& v, bool world) {
    ds2more::StoryCall& c = ds2more::g_story_call;
    const bool result = (g_echo.s.bits0 & kResultShown) != 0;
    const SceneNow plays = world && !result ? HostPlays() : SceneNow{};
    const bool fresh = plays.any && memcmp(plays.is.seq, c.scene.seq, 16);
    if (plays.any || result) v.last_scene = Now();
    const auto tell = [&] { if (memcmp(c.scene.seq, plays.is.seq, 16) || !v.scene_at) v.scene_at = Now(); c.needs_host = SceneNeedsHost(plays); c.scene = plays.is, MemoryBarrier(), InterlockedIncrement(&c.scenes); };
    const LONG64 bits = g_echo.s.bits0;
    const bool out = !world || !g_echo.sam_entity || (bits & (kStoryLoads | 1ll << 14 | 1ll << 41));
    if (out || plays.any || result) v.calm = 0; else if (!v.calm) v.calm = Now();
    InterlockedExchange(&c.over, !out && !plays.any && !result && StorySeconds(v.calm) > 0.5);
    const auto quiet = [&] { StoryHold(false), StoryScreen(nullptr, nullptr), InterlockedExchange(&c.phase, kStoryQuiet); };
    const auto offers = [&] {
        StoryHold(true), c.into = 0, v.since = Now(), v.snapped = v.again = v.loaded = false, v.expected = 0, v.goes_at = 0, memset(v.fell, 0, sizeof(v.fell)), ++v.offered;
        InterlockedExchange(&c.block, ds2more::g_story_out.id + 1), InterlockedIncrement(&c.serial), InterlockedExchange(&c.phase, kStoryOffers);
    };
    switch (c.phase) {
        case kStoryQuiet:
            if (LaneBusy() || g_snap.worker) v.idle = Now();
            if (bits & kStoryLoads) memset(v.done, 0, 16);
            if (!plays.any && OthersOpen() && v.calm && StorySeconds(v.calm) > 6 && !(bits & (kCourseMenus | kCourseTravel | kOwnScene)) &&
                StorySeconds(v.ahead) > (!ds2more::g_story_out.id ? 0 : AllHave(ds2more::g_story_out.id) ? kAheadEvery : kAheadSoon) && StorySeconds(v.idle) > kAheadSoon)
                if (v.ahead = Now(), SnapBegins(&g_host_block, true)) ++v.aheads;
            if (!StoryPlace()) v.fight_for = 0;
            if (v.rests && (StorySeconds(v.rests) > kNotAgain || OthersOpen() > v.rests_for)) v.rests = 0;
            if (!plays.any && !out && v.calm && StorySeconds(v.calm) > 3 && StoryPlace() && !AboardShip() && (bits & 1ll << 16) && !v.rests && OthersOpen() > v.fight_for && !StillJoining() && g_snap.phase == SnapPhase::Idle && !g_snap.worker &&
                (!ds2more::g_story_out.id || AllHave(ds2more::g_story_out.id) || StorySeconds(v.calm) > 20)) {
                v.fight_for = OthersOpen(), c.scene = {}, InterlockedIncrement(&c.scenes), offers();
                return Event("story: a fight of my story runs: the others are asked");
            }
            if (!plays.any || (plays.kind != 1 && plays.kind != 7) || !memcmp(plays.is.seq, v.done, 16) || out || v.rests || !OthersOpen() || StillJoining() || g_snap.phase != SnapPhase::Idle || g_snap.worker) return;
            memcpy(v.done, plays.is.seq, 16), tell(), offers();
            v.fight_for = OthersOpen();
            return Event("story: a scene begins: the others are asked (scene kind %d)", plays.kind);
        case kStoryOffers:
        case kStoryWaitsFor: {
            const LONG open = OthersOpen(), no = Answers(c.serial, kGuestNo, kGuestBusy), comes = Answers(c.serial, kGuestComes, kGuestPlays), there = Answers(c.serial, kGuestThere, kGuestPlays);
            const double took = StorySeconds(v.since);
            if (!v.snapped) v.snapped = SnapBegins(&g_host_block, true);
            if (open > 1 && c.phase == kStoryOffers && !v.again) _snwprintf_s(v.votes, _TRUNCATE, L"%ld of %ld have voted.", no + comes, open), StoryScreen(kStoryVotes, v.votes);
            else StoryScreen(kStoryWaits, comes || v.again ? kStoryComes2 : kStoryWaits2);
            if (v.again) {
                const LONG need = v.expected < open ? v.expected : open;
                if (v.snapped && need && there < need && took < kThereIn) return;
                if (!need || !v.snapped || !there) return Event("story: nobody came along (%ld of %ld)", there, need), quiet();
                v.waited = took, v.goes_at = Now(), InterlockedExchange(&c.phase, kStoryRuns);
                return Event("story: after my load it goes on together, %.1f s: %ld with me", took, there);
            }
            if (!open || (!v.snapped && took > 3) || (!comes && (no >= open || took > kAnswerIn))) {
                v.waited = took, Event("story: it goes on alone after %.1f s (%ld there, %ld said no%s)", took, open, no, v.snapped ? "" : ", THIS GAME COULD NOT BE KEPT IN MEMORY");
                if (Answers(c.serial, kGuestNo, kGuestNo) || !no) v.rests = Now(), v.rests_for = open;
                return quiet();
            }
            if (comes && (no + comes >= open || took > kAnswerIn)) InterlockedExchange(&c.phase, kStoryWaitsFor);
            if (c.phase != kStoryWaitsFor || (there < comes && took < kThereIn)) return;
            v.waited = took, v.goes_at = Now(), InterlockedExchange(&c.phase, kStoryRuns);
            return Event("story: it goes on together after %.1f s: %ld with me, %ld said no", took, there, no);
        }
        case kStoryRuns:
            if (v.held && StorySeconds(v.goes_at) > 0.05) v.scene_at += Now() - v.since, quiet(), InterlockedExchange(&c.phase, kStoryRuns);
            if (bits & kStoryLoads) v.loaded = true;
            InterlockedExchange(&c.loads, result ? 2 : v.loaded);
            const LONG needs = Answers(c.serial, kGuestNeeds, kGuestNeeds);
            if ((v.loaded || (needs && !v.held && g_snap.phase == SnapPhase::Idle && !g_snap.worker)) && !out && (plays.any || StorySeconds(v.calm) > 0.4) && !SaveJobRuns() && !SaveWaits()) {
                v.expected = Answers(c.serial, kGuestComes, kGuestPlays) + Answers(c.serial, kGuestFell, kGuestNeeds), v.loaded = false;
                if (!v.expected) return Event("story: I have loaded, and nobody is with me"), quiet();
                v.again = true, v.snapped = SnapBegins(&g_host_block, true), v.since = Now(), v.goes_at = 0, memset(v.fell, 0, sizeof(v.fell)), ++v.agains;
                if (plays.any) tell(); else c.scene = {}, InterlockedIncrement(&c.scenes);
                c.into = plays.any && needs ? static_cast<LONG>(StorySeconds(v.scene_at) * 1000) : 0;
                StoryHold(true), InterlockedExchange(&c.block, ds2more::g_story_out.id + 1), InterlockedExchange(&c.phase, kStoryWaitsFor), InterlockedIncrement(&c.serial);
                return needs ? Event("story: my scene is not there for %ld of them: %ld get my game as it is now", needs, v.expected) : Event("story: I have loaded: %ld come along", v.expected);
            }
            if (!out && !v.held && !v.loaded && v.calm && StorySeconds(v.calm) > 0.5 && g_snap.phase == SnapPhase::Idle && !g_snap.worker) {
                bool one = false;
                for (int i = 0; i < ds2more::kSeats; ++i) one = one || (ds2more::g_story_answer[i] == kGuestFell && ds2more::g_story_heard[i] == c.serial && ds2more::g_story_falls[i] != v.fell[i]);
                const LONG next = ds2more::g_story_out.id + 1;
                if (one && SnapBegins(&g_host_block, true)) {
                    InterlockedExchange(&c.block, next);
                    for (int i = 0; i < ds2more::kSeats; ++i) v.fell[i] = ds2more::g_story_falls[i];
                    Event("story: one of them fell: he gets my game as it is now");
                }
            }
            if (fresh) tell();
            if (plays.any && (plays.kind == 1 || plays.kind == 7)) memcpy(v.done, plays.is.seq, 16);
            if ((!Answers(c.serial, kGuestComes, kGuestPlays) && !Answers(c.serial, kGuestFell, kGuestNeeds)) || (StorySeconds(v.last_scene) > kStoryRests && !StoryPlace() && !out && !v.loaded && !(bits & 1ll << 16)))
                Event("story: this part is over"), quiet();
    }
}

inline bool HostBlockHere(LONG id) { return g_host_block.id >= id && g_host_block.id && !g_unpacking.worker; }
inline void GuestIs(StoryVisit& v, GuestPhase to) { v.ending = false, v.scene_over = 0, v.me = to, v.at = Now(), v.step = 0; }
inline void GoHome(StoryVisit& v, const char* why) {
    if (v.window) CourseCloseWindow(), v.window = false;
    StoryHold(false);
    if (v.me == kGuestComes && !v.loads) return StoryScreen(nullptr, nullptr), GuestIs(v, kGuestNone);
    Event("story: home again: %s", why), GuestIs(v, kGuestGoesHome);
}
constexpr double kWithHim = 30;
inline double HostAway(double* level = nullptr) {
    const BYTE* const sam = static_cast<const BYTE*>(g_echo.sam_model ? g_echo.sam_entity : nullptr);
    const LONG64 n = g_echo.ring_count;
    if (level) *level = 1e9;
    if (!sam || !n || !g_net.play || ((g_net.play->his_word ^ MyWord(true, false)) & 0xFFFF)) return 1e9;
    const PoseRecord& his = g_echo.ring[(n - 1) % kRing];
    if (static_cast<double>(Now() - his.qpc) > 3.0 * static_cast<double>(g_echo.freq)) return 1e9;
    double me[3], him[3];
    memcpy(me, sam + 0xE8, 24), memcpy(him, his.transform, 24);
    const double flat2 = (me[0] - him[0]) * (me[0] - him[0]) + (me[1] - him[1]) * (me[1] - him[1]);
    if (level) *level = sqrt(flat2);
    return sqrt(flat2 + (me[2] - him[2]) * (me[2] - him[2]));
}
inline void BesideStep(StoryVisit& v, bool world) {
    if (world && HostAway() < kWithHim) v.beside = Now();
}
constexpr double kAsideAfter = 0.5, kAsideMost = 8, kOneSpot = 0.9, kLeftBehind = 25;
inline bool BesideHost() {
    BYTE *const all = Global(kPlayerList), *const list = all ? Rd<BYTE*>(all, 0x40) : nullptr, *const player = list ? Rd<BYTE*>(list, 0) : nullptr;
    const LONG64 n = g_echo.ring_count;
    if (!player || !n) return false;
    alignas(32) BYTE place[0x40] = {};
    memcpy(place, g_echo.ring[(n - 1) % kRing].transform, 24 + 36);
    for (int i = 0; i < 3; ++i) if (!(fabs(Rd<double>(place, i * 8)) < 1e6)) return false;
    return Call<void>(kPutPlayer, player, static_cast<const void*>(place), 0, 0, 0), true;
}
inline void AsideStep(StoryVisit& v, bool scene) {
    if (!v.aside_at) return;
    if (scene || StorySeconds(v.aside_at) > kAsideMost) return void((v.aside_at = 0, v.brought_now = 0));
    if (StorySeconds(v.aside_at) < kAsideAfter || (v.aside_did && StorySeconds(v.aside_did) < 1)) return;
    double level, away = HostAway(&level);
    if (away < 1e8 && away > kLeftBehind) {
        v.aside_did = Now();
        if (++v.brought_now > 3 || !BesideHost()) v.aside_at = 0;
        else Event("story: after the scene the host stood %.0f m from me: put beside him", away), ++v.brought;
        return;
    }
    if (away > 2.5 || level > kOneSpot) return;
    v.aside_did = Now();
    if (!StandAside(v)) v.aside_at = 0;
}
inline const char* WhyNotNow(bool world) {
    const LONG64 b = g_echo.s.bits0;
    return ds2more::g_story_leave ? "I am leaving" : !world || !g_echo.sam_entity ? "I am not in the world" : StillJoining() ? "I am still joining" : SaveJobRuns() ? "the game saves" : g_snap.phase != SnapPhase::Idle ? "my game goes into memory" :
           b & (kJoinFights & ~(1ll << 34 | 1ll << 58)) ? "I am in a fight" : b & kCourseMenus ? "a menu is open" : b & (kCourseTravel | 1ll << 6) ? "I travel, or a scene runs" : OwnScene() ? "a scene of my own" :
           g_leave.phase != LeavePhase::Idle ? "I am leaving" : CourseQuestionOpen() ? "another question is open" : nullptr;
}
inline void GuestStory(StoryVisit& v, bool world, bool open) {
    const StorySays& h = As<StorySays>(g_lane.his[0].data);
    const bool hears = open && g_lane.his[0].state == 2 && g_lane.his[0].kind == kRowSays;
    const LONG phase = hears ? h.phase : kStoryQuiet;
    const bool loading = (g_echo.s.bits0 & kStoryLoads) || SaveJobRuns() || !world || !g_echo.sam_entity;
    char words[256];
    if (hears && phase == kStoryWaitsFor && h.serial != v.serial && (v.me == kGuestPlays || v.me == kGuestFell || v.me == kGuestNeeds || v.me == kGuestThere)) {
        StoryHold(false), v.serial = h.serial, v.down = 0, GuestIs(v, kGuestComes), v.step = 1;
        Event("story: the host has loaded: I go along");
    }
    if (ds2more::g_story_leave && ds2more::g_story_visits && v.me != kGuestGoesHome) GoHome(v, "I want to disconnect");
    switch (v.me) {
        case kGuestNone:
        case kGuestNo:
        case kGuestBusy:
            if (v.me == kGuestNo && v.held) {
                if (hears && phase == kStoryOffers && h.serial == v.serial && StorySeconds(v.at) < kAnswerIn + 5) return StoryScreen(kStoryRest, kStoryRest2);
                StoryHold(false), StoryScreen(nullptr, nullptr);
            }
            if (phase != kStoryOffers || h.serial == v.serial) return;
            if (v.asked != h.serial) v.asked = h.serial, v.other = Now();
            if (const char* const why = WhyNotNow(world)) {
                if (StorySeconds(v.other) < kFreeIn) return;
                return Event("story: I am asked, but cannot now: %s (state %llX)", why, g_echo.s.bits0), v.serial = h.serial, GuestIs(v, kGuestBusy);
            }
            v.serial = h.serial, v.scenes = 0;
            if (v.beside && StorySeconds(v.beside) < kBesideFor) {
                v.window = v.loads = v.own = false, ++v.joined;
                Event("story: I am beside the host: I come along without a question");
                return GuestIs(v, kGuestComes);
            }
            v.window = CourseWords(words, kStoryAsk) ? CourseOpenWindow(words) : CourseOpenWindow("The host's story goes on. Do you want to be there?");
            StoryHold(v.window);
            Event("story: I am asked%s", v.window ? "" : ", but the window does not open");
            return GuestIs(v, v.window ? kGuestAsked : kGuestBusy);
        case kGuestAsked: {
            LONG said = g_course_pressed;
#ifdef DS2COOP_HIDDEN
            if (!said && v.says && StorySeconds(v.at) > 1.5) said = v.says, CourseCloseWindow();
#endif
            if (phase != kStoryOffers && phase != kStoryWaitsFor) return CourseCloseWindow(), StoryHold(false), v.window = false, GuestIs(v, kGuestNone);
            if (!said) return;
            v.window = false, v.loads = false, v.own = false;
            if (said == 1) ++v.joined; else ++v.refused;
            Event("story: %s after %.1f s", said == 1 ? "YES" : "no", StorySeconds(v.at));
            return GuestIs(v, said == 1 ? kGuestComes : kGuestNo);
        }
        case kGuestComes:
            if (phase == kStoryOffers && !v.again) StoryScreen(kStoryRest, kStoryRest2); else StoryScreen(kStoryGoes, kStoryGoes2);
            if (!hears || phase == kStoryQuiet) return GoHome(v, "the host went on without me");
            if (StorySeconds(v.at) > kThereIn) return GoHome(v, "I DID NOT GET THERE");
            if (v.step == 0) v.kept = g_mine_block.id, v.step = SnapBegins(&g_mine_block, false);
            if (v.step == 1 && g_snap.phase == SnapPhase::Idle) {
                if (!v.loads && g_mine_block.id == v.kept) return StoryHold(false), GuestIs(v, kGuestBusy), StoryScreen(nullptr, nullptr);
                if (!HostBlockHere(h.block)) return;
                StoryHold(false);
                if (!KeepTrophies()) return Event("story: the achievements could not be kept back: I stay in my own game"), StoryHold(false), GuestIs(v, kGuestBusy), StoryScreen(nullptr, nullptr);
                InterlockedExchange(&ds2more::g_story_visits, 1);
                if (!BlockLoads(g_host_block)) return void(InterlockedExchange(&ds2more::g_story_visits, 0));
                v.loads = true, v.used = g_host_block.id, v.step = 2, v.other = Now();
                return;
            }
            if (v.step == 2 && !loading && StorySeconds(v.other) > 1) v.load = StorySeconds(v.other), v.step = 3, v.seen = 0;
            if (v.step == 3 && NoScene(h.scene)) v.step = 4, v.other = 0;
            if (v.step == 3) {
                const SceneNow mine = WhatPlays();
                if (mine.any && !memcmp(mine.is.seq, h.scene.seq, 16)) v.step = 4;
                else if (SceneBegins(h.scene)) ++v.begun, v.step = 4, v.other = Now();
                else if (StorySeconds(v.other) > 20) ++v.not_begun, v.step = 4, v.other = 0, Event("story: THE HOST'S SCENE IS NOT LOADED HERE");
                return;
            }
            if (v.step == 4) {
                const SceneNow mine = WhatPlays();
                if (!mine.any && v.other && StorySeconds(v.other) < 6) return;
                if (mine.any && !v.seen) v.seen = Now();
                if (mine.any && !memcmp(mine.is.seq, h.scene.seq, 16) && h.into < 30000 && StorySeconds(v.seen) * 1000 < h.into) return;
                if (!mine.any) v.aside_at = Now();
                StoryHold(true), v.scenes = h.scenes, v.was_scene = mine.any, GuestIs(v, kGuestThere);
                Event("story: I am there (loaded in %.1f s), %s", v.load, mine.any ? memcmp(mine.is.seq, h.scene.seq, 16) ? "in ANOTHER scene" : "in the same scene" : "WITHOUT the scene");
            }
            return;
        case kGuestThere:
            StoryScreen(kStoryGoes, kStoryGoes2);
            if (hears && phase == kStoryWaitsFor && StorySeconds(v.at) < kThereIn) return;
            StoryHold(false), StoryScreen(nullptr, nullptr);
            if (!hears || phase == kStoryQuiet) return GoHome(v, "the host's scene was over");
            return v.other = 0, GuestIs(v, kGuestPlays);
        case kGuestPlays: {
            if (!hears || phase == kStoryQuiet) {
                const SceneNow mine = WhatPlays();
                if (hears && mine.any && StorySeconds(v.at) < 600 && StorySeconds(v.other ? v.other : (v.other = Now())) < 20) return;
                return GoHome(v, hears ? "this part of the story is over" : "the line to the host is gone");
            }
            if (loading) return void(v.other = 0);
            const SceneNow mine = WhatPlays();
            if (v.was_scene && !mine.any) v.aside_at = v.scene_over = Now();
            AsideStep(v, mine.any);
            v.was_scene = mine.any;
            if (h.loads && !mine.any) return StoryHold(true), v.covers = true, v.covered = Now(), v.down = 0, v.other = 0, h.loads == 2 ? StoryScreen(kStoryResult, kStoryResult2) : StoryScreen(kStoryGoes, kStoryGoes2);
            const bool ending = !BrokenOnPurpose(kBreakGoesHome) && !mine.any && !h.loads && !v.covers && v.scene_over && StorySeconds(v.scene_over) < kStoryRests + 1.5 && !StoryPlace() && !(g_echo.s.bits0 & 1ll << 16);
            if (ending != v.ending) v.ending = ending, ending ? StoryScreen(kStoryHome, kStoryHome2) : StoryScreen(nullptr, nullptr);
            if (v.covers && !mine.any && h.loads == 0 && StorySeconds(v.covered) < kStaysCovered) return;
            if (v.covers) StoryHold(false), v.covers = false, StoryScreen(nullptr, nullptr);
            if (!(g_echo.s.bits0 & (1ll << 14 | 1ll << 41)) || mine.any) v.down = 0;
            else if (!v.down) v.down = Now();
            if (v.down && StorySeconds(v.down) > (g_echo.s.bits0 & 1ll << 14 ? 0.2 : kDownFor)) return ++v.falls, v.down = 0, GuestIs(v, kGuestFell), Event("story: I fell, and ask for the host's game as it is now");
            if (mine.any || NoScene(h.scene) || h.scenes != v.scenes) v.begun_at = 0;
            else if (v.begun_at && StorySeconds(v.begun_at) > kStartsIn && h.frame > 60 && !h.over && memcmp(g_scene_step.needed, h.scene.seq, 16)) {
                memcpy(g_scene_step.needed, h.scene.seq, 16), v.begun_at = 0, ++v.not_begun;
                return GuestIs(v, kGuestNeeds), Event("story: the host's scene was begun here and does not run: I ask for his game as it is now");
            }
            if (h.scenes == v.scenes || NoScene(h.scene) || (mine.any && !memcmp(mine.is.seq, h.scene.seq, 16))) return void((v.scenes = h.scenes, v.other = 0));
            if (!v.other) v.other = Now();
            if (g_order_steps.did && StorySeconds(g_order_steps.did) < kStepBegins) return;
            SceneStep& k = g_scene_step;
            const bool chain = mine.any && !memcmp(mine.is.net, h.scene.net, 16), ahead = mine.any && !memcmp(k.before, h.scene.seq, 16);
            const bool answered = ds2more::g_answered_at && StorySeconds(ds2more::g_answered_at) < 12;
            if (StorySeconds(v.other) < (answered ? 0.1 : ahead ? 2.5 : chain ? 0.25 : mine.any ? 4 : kFollowsAfter)) return;
            InterlockedExchange64(&ds2more::g_answered_at, 0);
            k.old = chain ? nullptr : RunsAs(mine), k.old_at = Now();
            const bool did = SceneBegins(h.scene);
            ++(did ? v.begun : v.not_begun), ++v.late, v.scenes = h.scenes, v.other = 0;
            if (!did) GuestIs(v, kGuestNeeds);
            v.begun_at = did ? Now() : 0;
            return Event("story: the host's next scene %s", did ? "is begun here, it did not come by itself" : "is not loaded here: I ask for his game as it is now");
        }
        case kGuestNeeds:
            StoryScreen(kStoryGoes, kStoryGoes2);
            if (!hears || phase == kStoryQuiet || StorySeconds(v.at) > kThereIn) return GoHome(v, "the host's scene did not come here");
            return;
        case kGuestFell:
            StoryScreen(kStoryDown, kStoryDown2);
            if (!hears || phase == kStoryQuiet) return GoHome(v, "the host went on while I was down");
            if (v.step == 0) {
                if (StorySeconds(v.at) > kDownMost) return GoHome(v, "I COULD NOT COME BACK");
                if (h.block <= v.used || !HostBlockHere(h.block) || !BlockLoads(g_host_block)) return;
                v.used = g_host_block.id, v.step = 1, v.other = Now();
                return;
            }
            if (loading || StorySeconds(v.other) < 1) return;
            v.aside_at = Now(), StoryScreen(nullptr, nullptr), ++v.backs, v.scenes = h.scenes, v.was_scene = false;
            Event("story: I am back beside the host, %.1f s after I fell", StorySeconds(v.at));
            return v.other = 0, GuestIs(v, kGuestPlays);
        case kGuestGoesHome:
            StoryScreen(kStoryHome, kStoryHome2);
            if (v.step == 0 && StorySeconds(v.at) > 0.3) {
                StoryHold(false);
                if ((!world && StorySeconds(v.at) < 20) || !BlockLoads(g_mine_block)) return;
                v.step = 1, v.other = Now();
                return;
            }
            if (v.step != 1 || StorySeconds(v.other) < 1 || (loading && StorySeconds(v.other) < 90)) return;
            InterlockedExchange(&ds2more::g_story_visits, 0), StoryScreen(nullptr, nullptr), ++v.homes;
            Event("story: I am in my own game again after %.1f s; achievements kept back meanwhile: %ld", StorySeconds(v.other), g_trophies.held);
            return GuestIs(v, kGuestNone);
    }
}

inline void StoryRow(StoryVisit& v, bool host) {
    VisitRow& r = g_lane.mine[0];
    ds2more::StoryCall& c = ds2more::g_story_call;
    StorySays s = {};
    if (host) s.serial = c.serial, s.phase = c.phase, s.block = c.block, s.scenes = c.scenes, s.scene = c.scene, s.into = c.into, s.skips = c.skips, s.chose = c.chose, s.over = c.over, s.stands = c.stands, s.loads = c.loads, s.frame = c.frame, s.framed = c.framed, s.wants = c.wants, s.of = c.of, memcpy(s.who, c.who, sizeof(s.who));
    else s.serial = v.serial, s.phase = v.me, s.block = g_host_block.id, s.scenes = v.falls, memcpy(s.scene.seq, v.wish, 16);
    s.steps.n = -1;
    if (host && g_echo.sam_model && !c.loads && !((g_echo.s.bits0 & kStoryLoads))) s.steps = StepsNow();
    if (host && c.phase == kStoryRuns) {
        const SceneNow mine = WhatPlays();
        s.plays = mine.any && !memcmp(mine.is.seq, c.scene.seq, 16);
    }
    if (r.state == 2 && !memcmp(r.data, &s, sizeof(s))) return;
    r.kind = kRowSays, r.what = r.at = 0, r.bytes = sizeof(s), memcpy(r.data, &s, sizeof(s)), r.state = 2;
}
constexpr uint32_t kTaskText = 0x1670230;
constexpr LONG64 kTextWaits = 10;
constexpr uint32_t kSkipAsked = 0x820480;
constexpr uint32_t kSkipBegins = 0x46B380;
constexpr double kSkipLives = 4, kSceneOver = 6;
constexpr uint32_t kSkipFades = 0xB56AA0;
constexpr uint32_t kSkipMenu = 0x1513620, kMenuCloses = 0x15136A0, kSkipChosen = 0x623DCE2;
struct SceneSkip {
    Detour asks, begins, fades, menu;
    volatile LONG asker = 0;
    volatile LONG wished = 0;
    bool on = false;
    volatile LONG mine = 0;
    volatile LONG64 let = 0;
    volatile LONG64 watches = 0;
    volatile LONG went = 0;
    LONG heard = 0, seen = 0;
    bool knows = false;
    LONG64 over = 0;
};
inline SceneSkip g_scene_skip;
inline bool Watches(LONG64 now) { return g_scene_skip.watches && now - g_scene_skip.watches < g_echo.freq; }
inline void SkipBeginsHook(BYTE* event, BYTE how) {
    SceneSkip& k = g_scene_skip;
    const bool his_key = k.asker && k.asker == static_cast<LONG>(GetCurrentThreadId());
    if (his_key && !g_echo.off && !g_visit.dead && Watches(Now())) return void(InterlockedIncrement(&k.wished));
    if (his_key) InterlockedIncrement(&k.mine), InterlockedIncrement(&ds2more::g_story_call.skips);
    reinterpret_cast<void (*)(BYTE*, BYTE)>(k.begins.call_original)(event, how);
}
inline void SkipFadesHook(void* scene, int how) {
    SceneSkip& k = g_scene_skip;
    if (k.asker && k.asker == static_cast<LONG>(GetCurrentThreadId()) && !g_echo.off && !g_visit.dead && Watches(Now())) return;
    reinterpret_cast<void (*)(void*, int)>(k.fades.call_original)(scene, how);
}
inline void SkipMenuHook(void* a) {
    SceneSkip& k = g_scene_skip;
    if (g_echo.off || g_visit.dead || !Watches(Now())) return reinterpret_cast<void (*)(void*)>(k.menu.call_original)(a);
    InterlockedIncrement(&k.wished);
    Call<void>(kMenuCloses);
    g_echo.base[kSkipChosen] = 0;
}
inline bool SceneSkipHook(BYTE* event, float dt) {
    SceneSkip& k = g_scene_skip;
    const auto own = reinterpret_cast<bool (*)(BYTE*, float)>(k.asks.call_original);
    const LONG64 now = Now(), let = k.let;
    if (event && let && !g_echo.off && !g_visit.dead && Watches(now) && now - let < static_cast<LONG64>(g_echo.freq * kSkipLives) && !event[0x48]) {
        const BYTE* const recipe = Rd<const BYTE*>(event, 0x38);
        InterlockedExchange64(&k.let, 0), InterlockedIncrement(&k.went);
        if (BYTE* const runs = Rd<BYTE*>(event, 0x40))
            if (BYTE* const id = Call<BYTE*>(0x3EE550, runs)) reinterpret_cast<void (*)(void*, int)>(k.fades.call_original)(id + 0x10, 1);
        reinterpret_cast<void (*)(BYTE*, BYTE)>(k.begins.call_original)(event, recipe ? recipe[0x40] : static_cast<BYTE>(0));
    }
    InterlockedExchange(&k.asker, static_cast<LONG>(GetCurrentThreadId()));
    const bool did = own(event, dt);
    InterlockedExchange(&k.asker, 0);
    return did;
}
constexpr uint32_t kChoiceStep = 0x15A06E0, kChoiceSets = 0x15A15F0, kChoiceAny = 0x159ECC0;
constexpr BYTE kChoiceWaits = 2, kChoiceMade = 3, kChoiceTurns = 4;
struct SceneChoice {
    Detour step, sets;
    bool on = false, drops = false, dropped = false;
    volatile LONG thread = 0, due = 0, made = 0, held = 0, shown = 0;
    volatile LONG64 due_at = 0;
    LONG heard = 0;
};
inline SceneChoice g_choice;
inline void ChoiceSetsHook(BYTE* w, BYTE state) {
    SceneChoice& k = g_choice;
    if (k.drops && k.thread == static_cast<LONG>(GetCurrentThreadId()) && (state == kChoiceMade || state == kChoiceTurns) && Call<bool>(kChoiceAny, Rd<BYTE*>(w, 0xB8))) return void(k.dropped = true);
    reinterpret_cast<void (*)(BYTE*, BYTE)>(k.sets.call_original)(w, state);
}
inline void ChoiceStepHook(BYTE* w, float dt) {
    SceneChoice& k = g_choice;
    const auto own = reinterpret_cast<void (*)(BYTE*, float)>(k.step.call_original);
    const LONG64 now = Now();
    BYTE* const says = w ? Rd<BYTE*>(w, 0xB8) : nullptr;
    const bool waits = says && w[0x978] == kChoiceWaits && !g_echo.off && !g_visit.dead;
    if (!waits) return own(w, dt);
    if (!Watches(now)) {
        own(w, dt);
        const BYTE is = w[0x978];
        if ((is != kChoiceMade || !says[0x428]) && is != kChoiceTurns) return;
        const LONG n = InterlockedIncrement(&k.made) & 0x7FFF, page = Rd<int>(w, 0x980) & 15;
        InterlockedExchange(&ds2more::g_story_call.chose, n << 16 | (is == kChoiceTurns ? 0x8000 | (Rd<int>(w, 0x984) > 0 ? 0x4000 : 0) : 0) | page << 8 | (is == kChoiceMade ? says[0x428] : 0));
        return;
    }
    if (const LONG due = InterlockedExchange(&k.due, 0)) {
        if (now - k.due_at < g_echo.freq * 4 && Call<bool>(kChoiceAny, says)) {
            const bool turns = due & 0x8000;
            const int dir = due & 0x4000 ? 1 : -1, page = due >> 8 & 15;
            if (turns) memcpy(w + 0x984, &dir, 4);
            else says[0x428] = static_cast<BYTE>(due & 0xFF), memcpy(says + 0x42C, &page, 4);
            InterlockedIncrement(&k.shown);
            return reinterpret_cast<void (*)(BYTE*, BYTE)>(k.sets.call_original)(w, turns ? kChoiceTurns : kChoiceMade);
        }
    }
    BYTE sounds[12], none[12];
    memcpy(sounds, w + 0x96C, 12), memset(none, 0xFF, 12), memcpy(w + 0x96C, none, 12);
    const BYTE answer = says[0x428];
    const int page = Rd<int>(says, 0x42C), turn = Rd<int>(w, 0x984);
    InterlockedExchange(&k.thread, static_cast<LONG>(GetCurrentThreadId())), k.dropped = false, k.drops = true;
    own(w, dt);
    k.drops = false, memcpy(w + 0x96C, sounds, 12);
    if (k.dropped) says[0x428] = answer, memcpy(says + 0x42C, &page, 4), memcpy(w + 0x984, &turn, 4), InterlockedIncrement(&k.held);
}
inline void ChoiceHears(LONG chose, bool with) {
    SceneChoice& k = g_choice;
    if (!with) return void((k.heard = chose, InterlockedExchange(&k.due, 0)));
    if (k.heard == chose) return;
    k.heard = chose, InterlockedExchange64(&k.due_at, Now()), InterlockedExchange(&k.due, chose);
    if (!(chose & 0x8000)) InterlockedExchange64(&ds2more::g_answered_at, Now());
    Event("story: the host has answered in the scene (%ld)", chose & 0xFF);
}
constexpr double kVoteOpen = 30;
struct SkipVote {
    wchar_t text[64] = {};
    LONG wants = 0, of = 0;
    LONG64 at = 0;
    BYTE seq[16] = {};
    bool had[ds2more::kSeats] = {}, closed = false, stands = false;
};
inline SkipVote g_skip_vote;
inline void ShowVote(LONG wants, LONG of, const char* who, bool stands = false) {
    SkipVote& t = g_skip_vote;
    if (stands && !t.stands) {
        wchar_t name[32] = {};
        MultiByteToWideChar(CP_UTF8, 0, g_names.his[0].state == 2 ? g_names.his[0].text : "The host", -1, name, 31);
        _snwprintf_s(t.text, _TRUNCATE, L"%s paused", name);
    }
    if (wants && !stands && (wants != t.wants || of != t.of || t.stands) && who[0]) {
        wchar_t name[32] = {};
        MultiByteToWideChar(CP_UTF8, 0, who, -1, name, 31);
        _snwprintf_s(t.text, _TRUNCATE, L"%s wants to skip %ld/%ld", name, wants, of);
        Event("story: %ld of %ld want to skip the scene", wants, of);
    }
    t.wants = wants, t.of = of, t.stands = stands;
    JoinScreen& s = g_vote_screen;
    const bool on = (wants || stands) && t.text[0];
    s.strip = true, s.big = t.text, s.small_ = nullptr, InterlockedExchange64(&s.asked, on ? Now() : 0);
    if (on) RunScreen(s);
}
inline void HostVote(const StoryVisit&) {
    ds2more::StoryCall& c = ds2more::g_story_call;
    const bool runs = c.phase == kStoryRuns && !c.over && !NoScene(c.scene);
    SkipVote& t = g_skip_vote;
    LONG wants = 0, of = 1;
    if (memcmp(t.seq, c.scene.seq, 16) || !runs) memcpy(t.seq, c.scene.seq, 16), t.at = 0, t.closed = false, memset(t.had, 0, sizeof(t.had));
    for (int i = 0; i < ds2more::kSeats; ++i) {
        const bool there = runs && ds2more::g_story_heard[i] == c.serial && ds2more::g_story_answer[i] == kGuestPlays, does = there && !c.needs_host && !memcmp(ds2more::g_story_wish[i].seq, c.scene.seq, 16);
        of += there, wants += does;
        if (does && !t.had[i]) memcpy(c.who, ds2more::g_story_wish[i].name, sizeof(c.who));
        t.had[i] = does;
    }
    if (wants && !t.at) t.at = Now();
    if (t.at && !t.closed && StorySeconds(t.at) > kVoteOpen) t.closed = true, Event("story: not all wanted to skip within %.0f s: only my own key skips this scene now", kVoteOpen);
    if (t.closed) wants = 0;
    InterlockedExchange(&c.of, of), InterlockedExchange(&c.wants, wants), ShowVote(wants, of, c.who);
}
inline void SceneSkipStep(StoryVisit& v, const StorySays& h, bool hears) {
    SceneSkip& k = g_scene_skip;
    const bool with = v.me == kGuestPlays && hears && h.phase != kStoryQuiet;
    ChoiceHears(h.chose, with);
    if (!with) return void((k.knows = false, k.over = 0, memset(v.wish, 0, 16), ShowVote(0, 0, ""), InterlockedExchange64(&k.watches, 0), InterlockedExchange64(&k.let, 0)));
    InterlockedExchange64(&k.watches, Now());
    if (!k.knows) k.knows = true, k.heard = h.skips, k.seen = k.wished;
    if (k.seen != k.wished) {
        k.seen = k.wished;
        if (v.was_scene && !h.over) memcpy(v.wish, h.scene.seq, 16);
    }
    char who[32];
    memcpy(who, h.who, sizeof(who)), who[31] = 0, ShowVote(h.wants, h.of, who, h.stands != 0);
    if (k.heard != h.skips) k.heard = h.skips, InterlockedExchange64(&k.let, Now()), Event("story: the host has skipped, and my scene with him");
    if (!v.was_scene || !h.over) k.over = 0;
    else if (!k.over) k.over = Now();
    else if (StorySeconds(k.over) > kSceneOver) k.over = 0, InterlockedExchange64(&k.let, Now()), Event("story: the host's scene is over long since: mine is skipped");
}
inline void ScenePartIs(LONG part) { InterlockedExchange(&ds2more::g_scene_part, part), InterlockedExchange64(&ds2more::g_scene_part_at, part ? Now() : 0); }
inline void HostScene(const StoryVisit& v, bool world) {
    ds2more::StoryCall& c = ds2more::g_story_call;
    SceneStep& k = g_scene_step;
    const SceneNow s = world && c.phase == kStoryRuns && !v.held ? HostPlays() : SceneNow{};
    const bool part = s.any && (s.kind == 1 || s.kind == 7) && Answers(c.serial, kGuestPlays, kGuestPlays) > 0;
    ScenePartIs(part ? 1 : 0);
    LONG real = 0;
    for (const LONG p : g_pauses.real) real += p;
    const LONG stands = part && real > 0;
    if (stands != c.stands) InterlockedExchange(&c.stands, stands), k.pauses += stands, Event("story: %s", stands ? "I have paused the scene, for all" : "the scene goes on for all");
    const BYTE* const run = part ? RunsAs(s) : nullptr;
    if (!run || stands) return void(k.said = 0);
    if (memcmp(k.seq, s.is.seq, 16)) memcpy(k.seq, s.is.seq, 16), k.said = 0, k.moved = 0;
    if (k.said && StorySeconds(k.said) < (k.moved < 5 ? 0.5 : 10)) return;
    k.said = Now(), ++k.moved, InterlockedExchange(&c.frame, Rd<int>(run, 0x34C)), InterlockedIncrement(&c.framed);
}
inline void GuestScene(StoryVisit& v, const StorySays& h, bool hears) {
    SceneStep& k = g_scene_step;
    const bool with = v.me == kGuestPlays && hears && h.phase == kStoryRuns;
    const SceneNow s = with ? WhatPlays() : SceneNow{};
    const bool same = s.any && !memcmp(s.is.seq, h.scene.seq, 16);
    ScenePartIs(with && s.any && !h.over ? 2 : 0);
    const bool stands = with && same && h.stands;
    if (!with || !same) k.until = 0;
    const bool rests = stands || Now() < k.until;
    if (rests != k.rests) k.rests = rests, StoryHold(rests);
    if (stands != k.stands) {
        k.stands = stands, k.pauses += stands, k.moved = 0;
        Event("story: %s", stands ? "the host has paused the scene" : "the scene goes on");
    }
    if (!with || !s.any) {
        k.old = nullptr, memset(k.seq, 0, 16), memset(k.before, 0, 16);
        return;
    }
    if (memcmp(k.seq, s.is.seq, 16)) memcpy(k.before, k.seq, 16), memcpy(k.seq, s.is.seq, 16), k.moved = 0, k.framed = h.framed, k.pressed = false, k.last = -1, k.went = 0, k.still = Now();
    const BYTE* const mine = RunsAs(s);
    const bool asks = PressesItself(!same || (mine && Rd<int>(mine, 0x33C) - Rd<int>(mine, 0x34C) < kPressedBy), k.pressed);
    BYTE* const run = RunsAs(s);
    if (k.old && k.old != run && StorySeconds(k.old_at) > 0.3) {
        if (Readable(k.old) && Rd<const BYTE*>(k.old, 0) == g_echo.base + kSceneType && Rd<int>(k.old, 0x34C) < Rd<int>(k.old, 0x33C)) Call<void>(kSceneTo, k.old, -1, false), ++k.ended;
        k.old = nullptr;
    }
    if (!run || !same || rests) return void(k.still = Now());
    const int at = Rd<int>(run, 0x34C);
    if (at != k.last) k.went += k.last >= 0, k.last = at, k.still = Now();
    if (k.went < 2) {
        if (StorySeconds(k.still) < kStartsIn || h.frame < 60 || !memcmp(k.needed, s.is.seq, 16)) return;
        memcpy(k.needed, s.is.seq, 16), ++v.not_begun, GuestIs(v, kGuestNeeds);
        return Event("story: the scene does not start here: I ask for the host's game as it is now");
    }
    if (k.framed == h.framed) return;
    k.framed = h.framed;
    const int now = Rd<int>(run, 0x34C), off = h.frame + kFrameLine - now;
    if (off <= -kFrameOff && off >= -kFrameMost && k.moved < 3 && !asks) {
        k.until = Now() + -off * g_echo.freq / 60, ++k.moved, ++k.rested;
        return Event("story: my scene was %d frames ahead of the host's: it waits for his", -off);
    }
    if (off < kFrameOff || off > kFrameMost || k.moved >= 3 || asks || now + off >= Rd<int>(run, 0x33C) - 60) return;
    Call<void>(kSceneTo, run, now + off, false), ++k.moved, ++k.aligned, k.last = Rd<int>(run, 0x34C);
    Event("story: my scene was %d frames behind the host's: brought to his", off);
}
inline void PrepareSceneSkip(NearPage& page) {
    static const BYTE step[] = {0x4C, 0x8B, 0xDC, 0x55, 0x57, 0x49, 0x8D, 0x6B, 0xA1}, sets[] = {0x4C, 0x8B, 0xDC, 0x56, 0x41, 0x54, 0x48, 0x83, 0xEC, 0x68};
    g_choice.on = kSeat == 1 && !memcmp(g_echo.base + kChoiceStep, step, sizeof(step)) && !memcmp(g_echo.base + kChoiceSets, sets, sizeof(sets)) &&
                  g_choice.step.Prepare(page, g_echo.base + kChoiceStep, reinterpret_cast<const void*>(&ChoiceStepHook), 5) && g_choice.sets.Prepare(page, g_echo.base + kChoiceSets, reinterpret_cast<const void*>(&ChoiceSetsHook), 6);
    static const BYTE start[] = {0x48, 0x8B, 0xC4, 0x48, 0x89, 0x58, 0x18}, begins[] = {0x48, 0x89, 0x5C, 0x24, 0x08}, fades[] = {0x48, 0x89, 0x5C, 0x24, 0x08, 0x57},
                      menu[] = {0x40, 0x53, 0x48, 0x83, 0xEC, 0x20, 0x48, 0x8B, 0x05}, closes[] = {0x48, 0x83, 0xEC, 0x58, 0x48, 0x8B, 0x05};
    SceneSkip& k = g_scene_skip;
    k.on = kSeat == 1 && !memcmp(g_echo.base + kSkipAsked, start, sizeof(start)) && !memcmp(g_echo.base + kSkipBegins, begins, sizeof(begins)) && !memcmp(g_echo.base + kSkipFades, fades, sizeof(fades)) && !memcmp(g_echo.base + kSkipMenu, menu, sizeof(menu)) &&
           !memcmp(g_echo.base + kMenuCloses, closes, sizeof(closes)) && k.menu.Prepare(page, g_echo.base + kSkipMenu, reinterpret_cast<const void*>(&SkipMenuHook), 6) &&
           k.begins.Prepare(page, g_echo.base + kSkipBegins, reinterpret_cast<const void*>(&SkipBeginsHook), 5) && k.fades.Prepare(page, g_echo.base + kSkipFades, reinterpret_cast<const void*>(&SkipFadesHook), 5) && k.asks.Prepare(page, g_echo.base + kSkipAsked, reinterpret_cast<const void*>(&SceneSkipHook), 7);
}
inline void OpenSceneSkip() {
    if (g_choice.on) g_choice.on = g_choice.sets.Enable() && g_choice.step.Enable();
    if (g_scene_skip.on) g_scene_skip.on = g_scene_skip.begins.Enable() && g_scene_skip.fades.Enable() && g_scene_skip.menu.Enable() && g_scene_skip.asks.Enable();
}
struct TaskText {
    Detour step;
    bool on = false;
    volatile LONG64 held = 0;
    volatile LONG waited = 0;
};
inline TaskText g_task_text;
inline void TaskTextHook(BYTE* text, const void* m) {
    TaskText& t = g_task_text;
    const LONG64 held = t.held;
    if (held && Now() - held < g_echo.freq * kTextWaits && !g_echo.off && !g_visit.dead && text && !text[0xC8]) return void(InterlockedIncrement(&t.waited));
    reinterpret_cast<void (*)(BYTE*, const void*)>(t.step.call_original)(text, m);
}
inline void TaskTextStep(const StoryVisit& v) {
    const bool waits = (v.me == kGuestComes && v.loads) || v.me == kGuestThere || v.me == kGuestNeeds || v.me == kGuestFell || (v.me == kGuestPlays && v.was_scene);
    InterlockedExchange64(&g_task_text.held, waits ? Now() : 0);
}
inline void PrepareTaskText(NearPage& page) {
    static const BYTE start[] = {0xC5, 0xFA, 0x10, 0x4A, 0x10, 0xE9, 0xC6, 0x02, 0x00, 0x00};
    TaskText& t = g_task_text;
    t.on = kSeat == 1 && !memcmp(g_echo.base + kTaskText, start, sizeof(start)) && t.step.Prepare(page, g_echo.base + kTaskText, reinterpret_cast<const void*>(&TaskTextHook), 5);
}
inline void OpenTaskText() {
    if (g_task_text.on) g_task_text.on = g_task_text.step.Enable();
}

inline void StoryStep(bool world) {
    StoryVisit& v = g_visit;
    if (kSeat == 1 && (!g_two_pcs || v.dead || (v.me != kGuestThere && v.me != kGuestPlays))) InterlockedExchange(&g_order_steps.guest, 0);
    if (!g_two_pcs) return;
    Guarded(&v.dead, "the story together", [&] {
        const SkyIn line = SkyInNow(world && g_echo.sam_model);
        const Line* const l = g_net.play;
        const bool host_now = !line.guest;
        const int64_t meeting = l ? static_cast<int64_t>(g_net.meetings) << 32 | l->round : 0;
        if (v.meeting != meeting) v.meeting = meeting, LaneForgets(g_lane), InterlockedExchange(&ds2more::g_story_has[kSeat - 1], 0), g_unpacking.tried = 0, InterlockedExchange(&g_host_block.id, host_now ? g_host_block.id : 0);
        if (kSeat == 1) SnapStep();
        const bool host = !line.guest, open = line.two && line.open;
        if (host) {
            const StorySays& his = As<StorySays>(g_lane.his[0].data);
            const bool says = open && g_lane.his[0].state == 2 && g_lane.his[0].kind == kRowSays;
            InterlockedExchange(&ds2more::g_story_has[kSeat - 1], says ? his.block : 0), InterlockedExchange(&ds2more::g_story_falls[kSeat - 1], says ? his.scenes : 0);
            if (says && his.serial == ds2more::g_story_call.serial && his.serial != v.told_no && (his.phase == kGuestNo || his.phase == kGuestBusy)) {
                char words[256];
                v.told_no = his.serial;
                if (CourseWords(words, his.phase == kGuestNo ? kStoryNo : kStoryBusy)) ShowInFeed(words);
            }
            InterlockedExchange(&ds2more::g_story_answer[kSeat - 1], says ? his.phase : 0), InterlockedExchange(&ds2more::g_story_heard[kSeat - 1], says ? his.serial : 0);
            ds2more::StoryWish& wish = ds2more::g_story_wish[kSeat - 1];
            if (says && his.phase == kGuestPlays) {
                memcpy(wish.seq, his.scene.seq, 16);
                if (g_names.his[0].state == 2) strncpy_s(wish.name, g_names.his[0].text, _TRUNCATE);
            } else memset(wish.seq, 0, 16);
            if (kSeat == 1) HostStory(v, world), HostScene(v, world), HostVote(v);
            const bool waits = ds2more::g_story_call.phase == kStoryOffers || ds2more::g_story_call.phase == kStoryWaitsFor;
            if (l && open) LaneSends(g_lane, l->mine, l->courier.next - l->courier.oldest > (waits ? 440u : 200u) ? 0 : waits ? kVisitRows : 12);
            StoryRow(v, true);
        } else if (kSeat == 1) {
            UnpackStep();
            GuestStory(v, world, open);
            TaskTextStep(v);
            {
                const StorySays& h = As<StorySays>(g_lane.his[0].data);
                const bool hears = open && g_lane.his[0].state == 2 && g_lane.his[0].kind == kRowSays;
                BesideStep(v, world), SceneSkipStep(v, h, hears), GuestScene(v, h, hears);
                const bool with_him = v.me == kGuestThere || v.me == kGuestPlays;
                InterlockedExchange(&g_order_steps.guest, with_him && world);
                if (g_order_steps.on && with_him && world && hears && !h.loads && g_echo.sam_model && !(g_echo.s.bits0 & kStoryLoads)) {
                    const SceneNow mine = WhatPlays();
                    const bool ahead = mine.any && (!h.plays || memcmp(mine.is.seq, h.scene.seq, 16));
                    if (!ahead) v.steps_wait = 0;
                    else if (!v.steps_wait) v.steps_wait = Now();
                    if (ahead && StorySeconds(v.steps_wait) < kStepWaits) g_order_steps.since = 0;
                    else StepsAsHis(h.steps, h.plays);
                }
            }
            StoryRow(v, false);
        }
#ifdef DS2COOP_HIDDEN
        if (!v.told) v.told = true, Event("story: test switch at %p", static_cast<void*>(const_cast<LONG*>(&v.test)));
        if (const LONG t = v.test) {
            v.test = 0;
            const bool did = t == 1 ? SnapBegins(&g_host_block, true) : t == 2 ? SnapBegins(&g_mine_block, false) : t == 3 ? HostBlockHere(1) && BlockLoads(g_host_block) : t == 4 ? BlockLoads(g_mine_block) : t == 5 || t == 6 ? (v.says = t - 4, true) : false;
            Event("story: test %ld: %s", t, did ? "begun" : "NOT POSSIBLE");
        }
#endif
    });
    if (v.dead && v.held) StoryHold(false), StoryScreen(nullptr, nullptr);
    if (v.dead && kSeat == 1 && ds2more::g_story_visits)
        Guarded(&v.home_dead, "the way home from the host's story", [&] {
            if (v.me != kGuestGoesHome) GuestIs(v, kGuestGoesHome);
            GuestStory(v, world, false);
        });
}
inline void LogStoryVisit() {
    if (!g_log_now || !g_two_pcs) return;
    const StorySnap& s = g_snap;
    const StoryLane& l = g_lane;
    const StoryVisit& v = g_visit;
    static LONG64 steps_told = -1;
    const LONG64 steps = static_cast<LONG64>(g_order_steps.switched) << 32 | static_cast<uint32_t>(g_order_steps.kept_out);
    if (kSeat == 1 && steps != steps_told) steps_told = steps, g_log_now("story steps%s: switched as the host's %ld, own ones not done here %ld", g_order_steps.on ? "" : " (OFF)", g_order_steps.switched, g_order_steps.kept_out);
    if (kSeat == 1) g_log_now("story: %s | host: phase %ld, asked %d times, waited %.1f s | me: %d, went %d times (%.1f s), said no %d, home %d, scenes begun here %d (%d late), not loaded %d | in memory %d (slowest %.2f s), refused %d, lost %d, packed to %.2f MB in %.1f s | sent ahead %d, differences %d, together after a load %d, back after a fall %d, stood aside %d | unpacked whole %d, differences %d, damaged %d | the task's text %s, waited %ld frames | words over the screen %ld times%s",
                              v.dead ? "OFF AFTER A FAULT" : "on", ds2more::g_story_call.phase, v.offered, v.waited, v.me, v.joined, v.load, v.refused, v.homes, v.begun, v.late, v.not_begun, s.made, s.slowest, s.refused, s.lost, s.packed_bytes / 1e6, s.packing, v.aheads, s.differs, v.agains, v.backs, v.asides, g_unpacking.whole, g_unpacking.differs, g_unpacking.damaged, g_task_text.on ? "on" : "OFF", g_task_text.waited, g_story_screen.shown, g_story_screen.dead ? " (OFF)" : "");
    g_log_now("story lane: sending no %ld, %u of %u | came no %u, %u of %u, whole %ld, took %.1f s, did not fit %d", l.sends, l.at, l.sends ? ds2more::g_story_out.bytes[(l.sends - 1) & 1] + 4 : 0, l.in_what, l.in_at, l.in_bytes, l.whole, l.took, l.wrong);
}

}
