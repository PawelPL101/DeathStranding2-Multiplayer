#pragma once

namespace ds2coop {

constexpr uint32_t kEntityManager = 0x623DEB0;
constexpr uint32_t kMenuData = 0x623EA40;
constexpr uint32_t kAkukanVtable = 0x324EF08;
constexpr uint32_t kAkukanResourceVtable = 0x324ED18;
constexpr uint32_t kFixedMoverVtable = 0x312F4A0;
constexpr uint32_t kArtPartsComponentVtable = 0x313CD10;
constexpr uint32_t kArtPartsResourceVtable = 0x313CCB0;
constexpr uint32_t kModelControlVtable = 0x324B8D8;
constexpr uint32_t kTypeEquipment = 0x435ECE0;
constexpr uint32_t kItemTable = 0x623E5B0;
constexpr uint32_t kWearSkeleton = 0xEC7010;
constexpr uint32_t kTypeBoots = 0x435C9F0;
constexpr int kBootsAfter = 6;
constexpr int kMaxShadowResets = 20;
constexpr int kDressAfter = 3;
constexpr int kCalmSteps = 45;
constexpr int kEvents = 64;
constexpr LONG64 kLeaveBits = (1ll << 3) | (1ll << 6) | (1ll << 7) | (1ll << 10) | (1ll << 13) | (1ll << 14) | (1ll << 24) | (1ll << 31);

inline char g_events[kEvents][400];
inline volatile LONG g_events_written = 0;
constexpr LONG kEventsASecond = 120;
inline volatile LONG64 g_event_second = 0;
inline volatile LONG g_event_count = 0, g_event_left_out = 0;
inline void Event(const char* fmt, ...) {
    const LONG64 second = static_cast<LONG64>(GetTickCount64() / 1000) + 1;
    LONG left = 0;
    if (InterlockedExchange64(&g_event_second, second) != second) InterlockedExchange(&g_event_count, 0), left = InterlockedExchange(&g_event_left_out, 0);
    if (left > 0 && g_log_now) g_log_now("log: %ld lines were left out (more than %ld in one second)", left, kEventsASecond);
    if (strncmp(fmt, "FAULT", 5) && InterlockedIncrement(&g_event_count) > kEventsASecond) return void(InterlockedIncrement(&g_event_left_out));
    char* line = g_events[(InterlockedIncrement(&g_events_written) - 1) % kEvents];
    va_list ap;
    va_start(ap, fmt);
    _vsnprintf_s(line, sizeof(g_events[0]), _TRUNCATE, fmt, ap);
    va_end(ap);
    if (g_log_now) g_log_now("%s", line);
}

#pragma warning(push)
#pragma warning(disable : 4324)
struct WeakPtr {
    BYTE* target = nullptr;
    void *prev = nullptr, *next = nullptr;
};
struct Gear {
    BYTE* entity = nullptr;
    WeakPtr weak;
    BYTE* state = nullptr;
};
struct Body {
    Gear boots;
    bool wanted = false;
    int calm = 0;
    double lift = 0;
    bool world = false;
    int boots_in = 0;
    int boots_tries = 0;
    int shadow_resets = 0;
    BYTE* volatile entity = nullptr;
    WeakPtr weak;
    bool leaving = false;
    BYTE* mover = nullptr;
    BYTE* made_for = nullptr;
    alignas(16) BYTE guid[16] = {};
    alignas(16) BYTE spot[0x40] = {};
    int mode = 0;
    int dress_in = 0;
    BYTE* suit = nullptr;
    BYTE* suit_table = nullptr;
    BYTE* held[2] = {};
    int helds = 0;
    bool waited = false;
    int dress_waits = 0;
    volatile LONG copy_moves = 0;
    Blend live = {}, track = {};
    float mix = 0;
    bool blend_ok = false;
    float pose[80 * 12] = {};
    LONG64 last = 0;
    int numbers = 0, number_step = 0;
    volatile LONG64 animated = 0, posed = 0;
};
#pragma warning(pop)
inline Body g_body;
inline void* volatile g_body_model = nullptr;
inline const void* volatile g_guarded = nullptr;

inline bool IsOurBody(const void* component) {
    if (!g_guarded || !component) return false;
    const BYTE* owner = Rd<const BYTE*>(component, 0x48);
    return owner == g_guarded && Rd<uint64_t>(owner, 0x10) == Rd<uint64_t>(g_body.guid, 0) && Rd<uint64_t>(owner, 0x18) == Rd<uint64_t>(g_body.guid, 8);
}

inline void ForgetBody() {
    g_body_model = nullptr;
    g_body.entity = nullptr;
    g_body.mover = nullptr;
    g_body.mode = 0;
    g_body.copy_moves = 0;
    g_body.blend_ok = false;
    g_body.dress_in = g_body.boots_in = 0;
    g_body.suit = g_body.suit_table = nullptr;
}
inline void SetWeak(BYTE* entity) {
    reinterpret_cast<void (*)(WeakPtr*, BYTE*)>(g_echo.base + kSetWeak)(&g_body.weak, entity ? entity + 0x20 : nullptr);
}
inline void* FindComponent(BYTE* entity, uint32_t type) {
    return reinterpret_cast<void* (*)(void*, const void*)>(g_echo.base + kFindComponent)(entity + 0xA0, g_echo.base + type);
}
inline void SetWeak(WeakPtr* w, BYTE* entity) {
    reinterpret_cast<void (*)(WeakPtr*, BYTE*)>(g_echo.base + kSetWeak)(w, entity ? entity + 0x20 : nullptr);
}
inline bool GearAlive(const Gear& g) { return g.entity && g.weak.target == g.entity + 0x20 && !((Rd<uint64_t>(g.entity, 0x98) >> 29) & 1); }
inline void RemoveGear(Gear* g) {
    BYTE* em = Global(kEntityManager);
    if (em && GearAlive(*g)) {
        Event("echo Sam: removing his boots");
        reinterpret_cast<void (*)(void*, void*, uint32_t, uint32_t)>(g_echo.base + kRemoveEntity)(em, g->entity, 0, 1);
    }
    g->entity = g->state = nullptr;
}
}
#include "echo_thrown.h"
#include "echo_pace.h"
#include "echo_items.h"
#include "echo_marks.h"
#include "echo_senses.h"
#include "echo_points.h"
#include "echo_effects.h"
#include "echo_sound.h"
#include "echo_direct.h"
#include "echo_paint.h"
#include "echo_fx.h"
#include "echo_hits.h"
#include "echo_shots.h"
#include "echo_strikes.h"
#include "echo_feet.h"
#include "echo_solid.h"
#include "echo_places.h"
#include "echo_holo.h"
#include "echo_structs.h"
#include "echo_guitar.h"
#include "echo_figures.h"
#include "echo_stones.h"
#include "echo_watch.h"
#include "echo_load.h"
#include "echo_files.h"
#include "echo_snow.h"
namespace ds2coop {
inline void BodyAnimated(void* model) {
    InterlockedIncrement64(&g_body.animated);
    if (!g_body.copy_moves || !g_body.blend_ok) return;
    BYTE *m = static_cast<BYTE*>(model), *pose = PoseOf(m);
    if (!pose || JointCount(pose) != kJoints) return;
    if (SetJoints(m, g_body.pose, kJoints)) InterlockedIncrement64(&g_body.posed);
}
inline void ChoosePose() {
    auto at = [](const Blend& b, float* out) {
        MixJoints(reinterpret_cast<const float*>(g_echo.ring[b.older].joints), reinterpret_cast<const float*>(g_echo.ring[b.newer].joints), b.w, out, kJoints);
    };
    float second[kJoints * 12];
    const float w = g_body.mix;
    at(w < 1 ? g_body.live : g_body.track, g_body.pose);
    if (w > 0 && w < 1) at(g_body.track, second), MixJoints(g_body.pose, second, w, g_body.pose, kJoints);
}
inline bool HeIsShown() { return g_body.entity != nullptr; }
inline bool BodyAlive() {
    BYTE* e = g_body.entity;
    return e && g_body.weak.target == e + 0x20 && !((Rd<uint64_t>(e, 0x98) >> 29) & 1);
}
inline void Unlist();
inline void DropNoticed();
inline void RemoveBody(const char* why) {
    Unlist();
    BYTE* e = g_body.entity;
    BYTE* em = Global(kEntityManager);
    const bool alive = BodyAlive();
    if (alive) DropFace(e);
    Guarded(&g_voices.dead, "his sounds", [] { DropHisLoops(); });
    Guarded(&g_fx.dead, "move effects", [] { DropFx(); });
    if (g_body.world) Guarded(&g_steps.dead, "steps and splashes", [] { StopWades(true); });
    else DropWades();
    DropNoticed();
    RemoveItems();
    ForgetBody();
    ForgetSteps();
    RemoveGear(&g_body.boots);
    if (alive && em) {
        Event("echo Sam: removing him (%s)", why);
        reinterpret_cast<void (*)(void*, void*, uint32_t, uint32_t)>(g_echo.base + kRemoveEntity)(em, e, 0, 1);
        g_body.leaving = true;
        Event("echo Sam: removed");
    } else {
        g_body.leaving = g_body.weak.target || g_body.boots.weak.target || ItemsLeaving();
        if (!g_body.leaving) g_guarded = nullptr, LetGo(g_body.held, &g_body.helds);
        Event("echo Sam: the game already took him away (%s)", why);
    }
}

inline void TakeHimOut() {
    RopeGoes("the mod has switched itself off");
    RidesTidy();
    SeatTidy();
    if (g_body.entity) RemoveBody("the mod has switched itself off");
}
inline void NoticeGone() {
    if (g_body.entity && !BodyAlive()) RemoveBody("gone");
}

inline int g_left_behind = 0;
constexpr int kLeftMost = 3;
inline void LeftBehind() {
    if (++g_left_behind == kLeftMost) Event("echo Sam: his body could not be made %d times, and each try left something behind in the game: it is not tried again until the game is started anew", kLeftMost);
}
inline void MakeBody(BYTE* sam) {
    if (g_left_behind >= kLeftMost) return;
    BYTE* base = g_echo.base;
    BYTE* mgr = Global(kSubspaceMgr);
    BYTE* cfg = mgr ? Rd<BYTE*>(mgr, 8) : nullptr;
    BYTE* res = cfg ? Rd<BYTE*>(cfg, 0x28) : nullptr;
    if (!res || Rd<BYTE*>(res, 0) != base + kAkukanResourceVtable || !Global(kEntityManager)) return Event("echo Sam: recipe not loaded, nothing made");
    memcpy(g_body.spot, sam + 0xE8, 0x40);
    LONG64 unused = 0;
    if (g_show.mode == kPartner) {
        const LONG64 n = g_echo.ring_count;
        if (n < 1) return Event("echo Sam: nothing of him has come yet, nothing made");
        memcpy(g_body.spot, g_echo.ring[(n - 1) % kRing].transform, 0x40), memcpy(g_show.at, g_body.spot, 24), memset(g_show.push, 0, sizeof(g_show.push));
    } else if (g_show.mode != kBehind || !OnPath(g_path.dist - kGap, g_show.at, &unused)) {
        memcpy(g_show.at, sam + 0xE8, 24);
        if (g_show.mode != kFootsteps) g_show.at[0] += kSide;
    }
    memcpy(g_body.spot, g_show.at, 24);
    MeasureHim(sam);
    g_show.w = 0, g_show.on_track = false;
    g_body.last = 0, g_body.lift = 0;
    reinterpret_cast<void* (*)(void*)>(base + kNewGuid)(g_body.guid);
    Event("echo Sam: creating");
    BYTE* e = reinterpret_cast<BYTE* (*)(void*, const void*, const void*)>(base + kCreateEntity)(res, g_body.spot, g_body.guid);
    if (e && Rd<BYTE*>(e, 0) != base + kAkukanVtable) LeftBehind();
    if (!e || Rd<BYTE*>(e, 0) != base + kAkukanVtable) return Event("echo Sam: create gave something unexpected, stopped");
    g_guarded = e;
    SetWeak(e);
    Event("echo Sam: created, starting his parts");
    e[0x22E] = 1;
    reinterpret_cast<void (*)(void*, void*, uint8_t, uint8_t, uint8_t)>(base + kInitEntity)(e, nullptr, 0, 2, 0xFF);
    BYTE *model = Rd<BYTE*>(e, 0xC8), *mover = Rd<BYTE*>(e, 0xC0);
    if (!model || Rd<BYTE*>(model, 0) != base + kSkinnedModelVtable || !mover || Rd<BYTE*>(mover, 0) != base + kFixedMoverVtable)
        return LeftBehind(), Event("echo Sam: body parts missing, not added to the world");
    memcpy(mover + 0x60, g_body.spot, 0x40);
    g_body.mover = mover;
    g_body.made_for = sam;
    g_body.mode = 1;
    g_body.copy_moves = 1;
    g_body.blend_ok = false;
    g_body.animated = g_body.posed = 0;
    g_body.entity = e;
    Event("echo Sam: adding to the world");
    const uint8_t added = reinterpret_cast<uint8_t (*)(void*, void*, uint32_t)>(base + kAddEntity)(nullptr, e, 1);
    reinterpret_cast<void (*)(void*, uint8_t)>(base + kShowEntity)(e, 0);
    g_body_model = model;
    g_body.dress_in = kDressAfter;
    g_body.boots_in = kBootsAfter;
    g_body.waited = false, g_body.dress_waits = 0;
    g_body.shadow_resets = 0;
    g_body.boots_tries = 0;
    g_items.skeleton_tries = 0;
    for (Light& l : g_lights.light) l.refused = 0;
    EffectsAgain(kSam);
    Event("echo Sam: MADE (added %u, flags %llX) at %.1f %.1f %.1f", added, Rd<uint64_t>(e, 0x98), Rd<double>(g_body.spot, 0), Rd<double>(g_body.spot, 8), Rd<double>(g_body.spot, 16));
}

inline BYTE* SamSuit(BYTE* sam) {
    BYTE* part = Rd<BYTE*>(sam, 0xD8);
    BYTE* art = part && Rd<BYTE*>(part, 0) == g_echo.base + kArtPartsComponentVtable ? Rd<BYTE*>(part, 0x30) : nullptr;
    return art && Rd<BYTE*>(art, 0) == g_echo.base + kArtPartsResourceVtable ? art : nullptr;
}
inline BYTE* ModelControl(BYTE* entity, uint32_t offset) {
    BYTE* mc = Rd<BYTE*>(entity, offset);
    return mc && Rd<BYTE*>(mc, 0) == g_echo.base + kModelControlVtable ? mc : nullptr;
}
inline BYTE* SamBootsState(BYTE* sam, BYTE** recipe) {
    BYTE* equip = static_cast<BYTE*>(FindComponent(sam, kTypeEquipment));
    BYTE* res = equip ? Rd<BYTE*>(equip, 0x30) : nullptr;
    BYTE* worn = equip ? Rd<BYTE*>(equip, 0xF8) : nullptr;
    if (recipe) *recipe = res ? Rd<BYTE*>(res, 0x48) : nullptr;
    if (!res || !worn) return nullptr;
    BYTE* boots = static_cast<BYTE*>(FindComponent(worn - 0x20, kTypeBoots));
    return boots ? boots + 0x70 : nullptr;
}
}
#include "echo_look.h"
namespace ds2coop {

inline void Dress() {
    BYTE *base = g_echo.base, *e = g_body.entity, *art = g_want.suit, *to = ModelControl(e, 0x7D0);
    const Look& look = g_want.look;
    if (g_apart && to && !(art && g_want.table)) {
        if (!g_body.waited) g_body.waited = true, Event("echo Sam: his outfit is not here yet, he waits for it");
        if (++g_body.dress_waits == 100)
            Event("echo Sam: his outfit is STILL not here (suit %08X, its list %08X, known %d): this PC cannot find it in the game's files, he stays hidden", static_cast<uint32_t>(g_looks.look.suit.lo),
                  static_cast<uint32_t>(g_looks.look.unit.lo), g_looks.look.known);
        g_body.dress_in = kDressAfter;
        return;
    }
    if (g_two_pcs && to && !g_body.blend_ok) return void(g_body.dress_in = 1);
    if (!art || !look.known || !to) return Event("echo Sam: could not read my look, he stays undressed");
    Event("echo Sam: dressing (model type %u, suit %u, colour %.0f, hair %u)", look.type, look.style, look.colour, look.hair);
    if (g_apart) g_body.held[0] = art, g_body.held[1] = g_want.table - kUnitTable, g_body.helds = 2, Hold(g_body.held[0]), Hold(g_body.held[1]);
    reinterpret_cast<void (*)(void*)>(base + kDropSuitParts)(to);
    reinterpret_cast<void (*)(void*, void*)>(base + kSwapModel)(e, art);
    e[0x7C8] = look.type;
    reinterpret_cast<void (*)(void*, uint8_t)>(base + kSetModelType)(to, look.type);
    memcpy(to + 0x2E18, &g_want.table, 8);
    uint64_t passed_on[4] = {};
    reinterpret_cast<uint8_t (*)(void*, void*)>(base + kTellChildren)(e, passed_on);
    to[0x2E08] = look.style;
    memcpy(to + 0x2E20, &look.colour, 4);
    to[0x2E30] = look.hair;
    g_body.suit = art;
    g_body.suit_table = g_want.table;
    BYTE* model = Rd<BYTE*>(e, 0xC8);
    g_body_model = model && Rd<BYTE*>(model, 0) == base + kSkinnedModelVtable ? model : nullptr;
    reinterpret_cast<void (*)(void*, uint8_t)>(base + kShowEntity)(e, 1);
    reinterpret_cast<void (*)(void*, uint8_t, uint8_t)>(base + kCloseShadow)(e, 1, 1);
    Event("echo Sam: dressed and shown");
}

inline void GiveBoots(BYTE* sam) {
    BYTE *base = g_echo.base, *recipe = nullptr;
    const BYTE* from = g_want.look.boots;
    SamBootsState(sam, &recipe);
    if (!g_want.look.booted) return Event("echo Sam: he wears no boots now (they are made when he puts some on)");
    if (!recipe) return Event("echo Sam: what boots are made from could not be read from my Sam's equipment: he gets none");
    Event("echo Sam: making boots (type %u, left %u, right %u)", from[0], from[1], from[2]);
    alignas(16) BYTE id[16];
    reinterpret_cast<void* (*)(void*)>(base + kNewGuid)(id);
    BYTE* b = reinterpret_cast<BYTE* (*)(void*, const void*, const void*)>(base + kCreateEntity)(recipe, g_body.spot, id);
    if (!b) return Event("echo Sam: the game made no boots");
    SetWeak(&g_body.boots.weak, b);
    reinterpret_cast<void (*)(void*, void*, uint8_t, uint8_t, uint8_t)>(base + kInitEntity)(b, nullptr, 0, 2, 0xFF);
    reinterpret_cast<uint8_t (*)(void*, void*, uint32_t)>(base + kAddEntity)(nullptr, b, 1);
    g_body.boots.entity = b;
    g_body.boots_tries = 0;
    Event("echo Sam: putting his boots on");
    reinterpret_cast<void (*)(void*, void*, int)>(base + kSetParent)(b, g_body.entity, 1);
    reinterpret_cast<void (*)(void*, uint8_t)>(base + kGearFlag)(b, 1);
    BYTE* own = static_cast<BYTE*>(FindComponent(b, kTypeBoots));
    g_body.boots.state = own ? own + 0x70 : nullptr;
    reinterpret_cast<void (*)(void*, uint8_t, uint8_t)>(base + kCloseShadow)(g_body.entity, 1, 1);
    Event(own ? "echo Sam: boots on" : "echo Sam: boots have no boots part, they stay plain");
}
inline void KeepSkeleton() {
    BYTE* his = ModelControl(g_body.entity, 0x7D0);
    if (!g_want.look.known || !his) return;
    const BYTE want = g_want.look.skeleton;
    his[0x2DF8] = g_want.look.skeleton_on;
    if (his[0x2DE8] == want) return void(g_items.skeleton_tries = 0);
    if (g_items.skeleton_tries >= 10) return;
    ++g_items.skeleton_tries;
    BYTE *res = Rd<BYTE*>(his, 0x30), *table = Global(kItemTable), *item = nullptr;
    if (!res || !Rd<void*>(res, 0xD0) || Rd<int>(res, 0xC8) < 12 || !table) return Event("echo Sam: no exoskeleton looks loaded");
    const int n = Rd<int>(table, 0x10);
    BYTE** list = Rd<BYTE**>(table, 0x18);
    for (int i = 0; want && list && i < n && !item; ++i)
        if (list[i] && list[i][0x20] == want && list[i][0x22] == 6) item = list[i];
    if (want && !item) return Event("echo Sam: exoskeleton %u is not in the item list", want);
    Event("echo Sam: exoskeleton %u -> %u", his[0x2DE8], want);
    reinterpret_cast<void (*)(void*, void*, uint8_t)>(g_echo.base + kWearSkeleton)(his, item, 0);
}
inline void KeepStyle() {
    const Look& l = g_want.look;
    BYTE* his = ModelControl(g_body.entity, 0x7D0);
    if (!l.known || !his || !g_want.table || g_want.table != Rd<BYTE*>(his, 0x2E18)) return;
    if (l.style == his[0x2E08] && l.hair == his[0x2E30] && !memcmp(&l.colour, his + 0x2E20, 4)) return;
    his[0x2E08] = l.style, his[0x2E30] = l.hair;
    memcpy(his + 0x2E20, &l.colour, 4);
    Event("echo Sam: new style (suit %u, colour %.0f, hair %u)", l.style, l.colour, l.hair);
}
constexpr uint32_t kAddToShadowList = 0x3F7C50, kShadowList = 0xA1B9C10, kShadowCount = 0xA1B9C08, kShadowLock = 0x6281598;
struct SharpShadow {
    alignas(16) BYTE entity[0x80];
    alignas(32) BYTE rep[0x180];
    bool listed;
    int listings;
    volatile LONG dead;
};
inline SharpShadow g_sharp = {};
inline bool SharpShadowKnown() {
    const BYTE* b = g_echo.base;
    const BYTE add[] = {0x48, 0x89, 0x5C, 0x24, 0x08, 0x57, 0x48, 0x83, 0xEC, 0x20, 0x48, 0x8D, 0x0D};
    const BYTE entity[] = {0x4C, 0x8B, 0x71, 0x70}, box[] = {0xC4, 0xC1, 0x7C, 0x10, 0x86, 0x40, 0x01, 0x00, 0x00}, place[] = {0xC4, 0xC1, 0x7C, 0x10, 0x86, 0xA0, 0x00, 0x00, 0x00};
    auto to = [&](uint32_t at, uint32_t want) { return at + 7 + Rd<int32_t>(b, at + 3) == want; };
    return !memcmp(b + kAddToShadowList, add, sizeof(add)) && !memcmp(b + 0x6AAC8C, entity, 4) && !memcmp(b + 0x6AAC99, box, 9) && !memcmp(b + 0x6AACA8, place, 9) &&
           to(0x3F7C5A, kShadowLock) && to(0x3F7C6A, kShadowCount) && to(0x3F7C73, kShadowList) && to(0x6AAC5C, kShadowList) && to(0x6AAC63, kShadowCount);
}
inline void CheckSharpShadow() {
    if (!SharpShadowKnown()) InterlockedExchange(&g_sharp.dead, 1), Event("sharp shadow: the game's bytes differ, his stays the plain one");
}
inline void Unlist() {
    SharpShadow& s = g_sharp;
    if (!s.listed) return;
    BYTE* base = g_echo.base;
    AcquireSRWLockExclusive(reinterpret_cast<PSRWLOCK>(base + kShadowLock));
    BYTE** list = Rd<BYTE**>(base, kShadowList);
    int& count = *reinterpret_cast<int*>(base + kShadowCount);
    for (int i = 0; list && i < count; ++i)
        if (list[i] == s.entity) {
            memmove(list + i, list + i + 1, static_cast<size_t>(count - i - 1) * 8);
            --count;
            break;
        }
    ReleaseSRWLockExclusive(reinterpret_cast<PSRWLOCK>(base + kShadowLock));
    s.listed = false;
}
inline bool PairShadowNear();
inline BYTE* SharpBody() { return PairShadowNear() ? g_body.entity : nullptr; }
inline void ListHim(BYTE* body) {
    SharpShadow& s = g_sharp;
    const BYTE* rep = body ? Rd<BYTE*>(body, 0x70) : nullptr;
    if (!rep) return Unlist();
    BYTE* const own = s.rep;
    memcpy(s.entity + 0x70, &own, 8);
    memcpy(s.rep + 0xA0, rep + 0xA0, 0x40), memcpy(s.rep + 0x140, rep + 0x140, 0x20);
    if (!s.listed) Call<void>(kAddToShadowList, static_cast<void*>(nullptr), static_cast<BYTE*>(s.entity)), s.listed = true, ++s.listings;
}

inline void KeepLook() {
    if (g_want.look.known && g_want.look.booted && !g_body.boots.entity && !g_body.boots_in && g_body.suit && g_body.boots_tries < 3) ++g_body.boots_tries, g_body.boots_in = kBootsAfter;
    if (GearAlive(g_body.boots) && g_body.boots.state) {
        const Look& l = g_want.look;
        if (l.booted && memcmp(g_body.boots.state, l.boots, 32)) memcpy(g_body.boots.state, l.boots, 32);
        BYTE* his = ModelControl(g_body.entity, 0x7D0);
        for (int i = 0; l.known && his && i < 4; ++i) his[0x5E0 + i * 8] = static_cast<BYTE>((his[0x5E0 + i * 8] & ~1) | (l.hidden >> i & 1));
    }
    const bool wrong = !g_body.entity[0x22F] || (GearAlive(g_body.boots) && !g_body.boots.entity[0x22F]);
    if (wrong && g_body.shadow_resets < kMaxShadowResets) {
        ++g_body.shadow_resets;
        reinterpret_cast<void (*)(void*, uint8_t, uint8_t)>(g_echo.base + kCloseShadow)(g_body.entity, 1, 1);
    }
    Guarded(&g_sharp.dead, "sharp shadow", [] { ListHim(SharpBody()); });
}

inline void KeepNumbers(BYTE* sam) {
    if (++g_body.number_step % 10) return;
    const BYTE *mine = nullptr, *his = nullptr;
    int n = 0, h = 0, left = 40;
    LookOf(sam, &mine, &n);
    LookOf(g_body.entity, &his, &h);
    BYTE* art = ArtOf(g_body.entity);
    struct { uint32_t part, name; int count; float value[4]; } set[40];
    int sets = 0;
    for (int i = 0; art && i < n && sets < left; ++i) {
        const BYTE* v = mine + i * 0x28;
        const uint32_t part = Rd<uint32_t>(v, 0), name = Rd<uint32_t>(v, 8);
        bool same = false;
        if (!BodyNumber(name) || v[0x1C] < 1 || v[0x1C] > 4) continue;
        for (int k = 0; k < h && !same; ++k) same = !memcmp(his + k * 0x28, v, 4) && !memcmp(his + k * 0x28 + 8, v + 8, 4 + 4 * v[0x1C]);
        if (same) continue;
        set[sets].part = part, set[sets].name = name, set[sets].count = v[0x1C];
        memcpy(set[sets].value, v + 0xC, 16);
        bool good = true;
        for (int k = 0; k < v[0x1C]; ++k) good &= Finite(set[sets].value[k]);
        sets += good;
    }
    for (int i = 0; i < sets; ++i) {
        alignas(16) float value[4];
        memcpy(value, set[i].value, 16);
        Call<bool>(kSetShaderValue, art, static_cast<const uint32_t*>(&set[i].name), static_cast<const float*>(value), set[i].count, static_cast<const uint32_t*>(&set[i].part));
        ++g_body.numbers;
    }
}

}
#include "echo_wear.h"
#include "far_seen.h"
#include "echo_far.h"
#include "echo_apart.h"
#include "world_sky.h"
#include "world_kinds.h"
#include "world_print.h"
#include "world_build.h"
#include "world_standing.h"
#include "world_build2.h"
#include "save_guard.h"
#include "echo_people.h"
#include "people_owner.h"
#include "echo_puppets.h"
#include "people_present.h"
#include "echo_carried.h"
#include "echo_hurt.h"
#include "player_name.h"
#include "world_terminal.h"
#include "orders_story.h"
#include "building_owner.h"
#include "title_look.h"
#include "intro_window.h"
#include "multiplayer_menu.h"
#include "multiplayer_screen.h"
#include "region_panel.h"
#include "multiplayer_lines.h"
#include "lan_names.h"
#include "save_pick.h"
#include "save_page.h"
#include "lan_page.h"
#include "online_page.h"
#include "bad_line.h"
#include "players_page.h"
namespace ds2coop {
inline bool RidesStandStill();
inline bool RidesKeptOut();
inline bool SeatHolds();
}
#include "cargo_save_gate.h"
#include "leave_save.h"
#include "cargo_ledger.h"
#include "map_player.h"
#include "his_markers.h"
#include "world_events.h"
#include "enemy_look.h"
#include "echo_harm.h"
#include "echo_bodies.h"
#include "echo_spot.h"
#include "scene_doors.h"
#include "echo_lift.h"
#include "hold_hands.h"
#include "join_screen.h"
#include "join_text.h"
#include "echo_arrive.h"
#include "echo_noticed.h"
#include "ship_look.h"
#include "ship_one.h"
#include "ship_place.h"
#include "ship_land.h"
#include "ship_course.h"
#include "echo_rope.h"
#include "world_roads.h"
#include "cargo_owner.h"
#include "cargo_lost.h"
#include "cargo_ground.h"
#include "cargo_box.h"
#include "cargo_hands.h"
#include "cargo_aside.h"
#include "cargo_found.h"
#include "world_same.h"
#include "world_old_roads.h"
#include "world_mines.h"
#include "echo_lead.h"
#include "echo_bts.h"
#include "echo_mule_odradek.h"
#include "echo_volley.h"
#include "echo_murmur.h"
#include "scene_lamps.h"
#include "world_trains.h"
#include "echo_scanned.h"
#include "save_materials.h"
#include "save_gate.h"
#include "same_copies.h"
#include "save_copy.h"
#include "save_clock.h"
#include "save_lost.h"
#include "world_rides.h"
#include "echo_crater.h"
#include "echo_catcher.h"
#include "echo_tar.h"
#include "echo_ewmine.h"
#include "echo_coffin.h"
#include "world_ride_swap.h"
#include "world_ride_life.h"
#include "world_ride_dirt.h"
#include "world_ride_lend.h"
#include "world_ride_lead.h"
#include "world_ride_seat.h"
#include "world_ride_near.h"
#include "world_ride_likes.h"
#include "echo_crew.h"
#include "ride_watch.h"
#include "more_seat.h"
#include "story_blob.h"
#include "story_trophies.h"
#include "story_steps.h"
#include "host_facts.h"
#include "host_scenes.h"
#include "story_visit.h"
namespace ds2coop {

inline bool Pressed(int key) {
    using KeyFn = SHORT(WINAPI*)(int);
    using FrontFn = HWND(WINAPI*)();
    using PidFn = DWORD(WINAPI*)(HWND, LPDWORD);
    static KeyFn key_state = nullptr;
    static FrontFn front = nullptr;
    static PidFn window_pid = nullptr;
    static bool was[256] = {};
    if (!window_pid) {
        HMODULE u = GetModuleHandleW(L"user32.dll");
        if (!u) return false;
        key_state = reinterpret_cast<KeyFn>(GetProcAddress(u, "GetAsyncKeyState"));
        front = reinterpret_cast<FrontFn>(GetProcAddress(u, "GetForegroundWindow"));
        window_pid = reinterpret_cast<PidFn>(GetProcAddress(u, "GetWindowThreadProcessId"));
#ifdef DS2COOP_HIDDEN
        key_state = &HiddenKey, front = &HiddenFront;
#endif
        if (!key_state || !front || !window_pid) return window_pid = nullptr, false;
    }
    const bool down = (key_state(key) & 0x8000) != 0;
    const bool hit = down && !was[key];
    was[key] = down;
    DWORD pid = 0;
    if (hit) window_pid(front(), &pid);
    return hit && pid == GetCurrentProcessId();
}

inline void Move() {
    const LONG64 now = Clock(), poses = g_echo.ring_count;
    const double f = static_cast<double>(g_echo.freq), dt = g_body.last ? static_cast<double>(now - g_body.last) / f : 0;
    g_body.last = now;
    g_body.blend_ok = false;
    if (poses < 3) return;
    const bool geared = g_items.on && g_items.frames >= 3;
    const LONG64 pose = g_echo.ring[(poses - 1) % kRing].qpc, gear = geared ? g_items.ring[(g_items.frames - 1) % kFrames].qpc : pose;
    const LONG64 first_pose = g_echo.ring[(poses > kRing - 64 ? poses - (kRing - 64) : 0) % kRing].qpc;
    const LONG64 first_gear = !geared ? first_pose : g_items.ring[(g_items.frames > kFrames - 8 ? g_items.frames - (kFrames - 8) : 0) % kFrames].qpc;
    ChooseMoment(now, pose < gear ? pose : gear, first_pose > first_gear ? first_pose : first_gear, dt);
    g_body.mix = Mix();
    if (!FindBlend(g_show.live, &g_body.live) || !FindBlend(g_show.track, &g_body.track)) return;
    g_body.blend_ok = true;
    g_feet.bent = false;
    ChoosePose();
    if (g_body.mode != 1) return;
    alignas(16) BYTE at[0x40], turned[0x40];
    BlendTransform(g_body.mix < 1 ? g_body.live : g_body.track, at);
    if (g_body.mix > 0 && g_body.mix < 1) {
        BlendTransform(g_body.track, turned);
        float turn[9];
        for (int i = 0; i < 9; ++i) turn[i] = Rd<float>(at, 24 + i * 4) * (1 - g_body.mix) + Rd<float>(turned, 24 + i * 4) * g_body.mix;
        if (Straighten(turn)) memcpy(at + 24, turn, 36);
        else memcpy(at + 24, (g_body.mix < 0.5f ? at : turned) + 24, 36);
    }
    if (g_show.mode != kBehind) {
        for (int i = 0; i < 3; ++i) g_show.at[i] = Rd<double>(at, i * 8);
        if (g_show.mode == kBeside && g_feet.ray && !g_feet.dead) Guarded(&g_feet.dead, "feet on the ground", [&] {
                Seat seat;
                const bool rides = StateShown() == kRides && SeatAt(g_body.mix < 0.5f ? g_show.live : g_show.track, at, &seat);
                BesideSpot(g_show.at, dt, StateShown() == kFloating, rides ? &seat : nullptr);
            });
        else if (g_show.mode == kBeside) {
            const float* n = g_steps.normal;
            double lift = n[2] > 0.3f ? -n[0] * kSide / n[2] : 0;
            lift = lift > 1 ? 1 : lift < -1 ? -1 : lift;
            g_body.lift += (lift - g_body.lift) * (dt > 0 ? dt / (dt + 0.15) : 0);
            g_show.at[0] += kSide, g_show.at[2] += g_body.lift;
        }
    }
    if (SeatShowsHim(at)) return;
    double own[3];
    memcpy(own, g_show.at, 24);
    Guarded(&g_solid.dead, "soft collision", [&] { AroundMe(g_show.at, dt); });
    for (int i = 0; i < 3; ++i) g_show.push[i] = g_show.mode == kPartner ? g_show.at[i] - own[i] : 0;
    memcpy(at, g_show.at, 24);
    memcpy(g_body.spot, at, 0x40);
    Guarded(&g_feet.dead, "feet on the ground", [&] { FitFeet(g_body.suit && (!g_two_pcs || PairNear()) ? SkeletonOf(ModelFile(g_body.entity)) : nullptr, dt); });
}
inline bool GearBorrowed() {
    BYTE* menu = Global(kMenuData);
    return g_echo.s.menu_sam_state != 2 || (menu && menu[0xC7250] != 0);
}
inline bool KeepsHisGear() { return (g_apart || (g_echo.s.bits0 & 3)) && GearBorrowed(); }
inline bool LendsGear() { return g_apart && !(g_echo.s.bits0 & 3) && !BrokenOnPurpose(kBreakMenuGear); }
inline void Live(BYTE* sam) {
    if (g_body.suit && !KeepsHisGear()) KeepStyle(), KeepLook(), KeepSkeleton(), g_apart ? WearShades() : KeepNumbers(sam);
    else Unlist();
    Move();
    Guarded(&g_fx.dead, "move effects", [] { PlayOwedFx(g_body.entity && g_body.suit && g_body.mode == 1 && g_body.boots_in == 0); });
    memcpy(g_body.mover + 0x60, g_body.spot, 0x40);
    const bool whole = g_body.suit && g_body.boots_in == 0;
    Guarded(&g_steps.dead, "steps and splashes", [&] { RunSteps(g_steps.on && g_body.mode == 1 && g_body.suit); });
    t_his_contact = false, t_sound_away = -1;
    Guarded(&g_voices.dead, "his sounds", [&] { g_voices.on = g_steps.on && whole, PlaySounds(sam); });
    t_sound_away = -1;
    if (g_voices.dead && !g_voices.hush_told) g_voices.hush_told = true, Guarded(&g_voices.hush_dead, "his sounds, turned down", [] { HushHis(); });
    if (!KeepsHisGear()) Guarded(&g_wear.dead, "wear and weather", [&] { PlayWear(sam, whole); });
    if (whole && !g_far_sight.dead) Guarded(&g_far_sight.dead, "seeing him from far away", [&] { PlayFarSight(sam); });
    g_items.layers = 0;
    if (!g_items.on || !whole || !g_body.copy_moves || !g_body.blend_ok || !Blank()) return;
    const bool track = g_body.mix >= 0.5f;
    alignas(16) BYTE was[0x40];
    BlendTransform(track ? g_body.track : g_body.live, was);
    PlayItems(track ? g_show.track : g_show.live, track ? g_show.live : g_show.track, track ? 1 - g_body.mix : g_body.mix, g_body.spot, was);
    Guarded(&g_streams.dead, "his flames", [&] { PlayStreams(track ? g_show.track : g_show.live); });
    if (!g_ride_dirt.dead) Guarded(&g_ride_dirt.dead, "dirt on his vehicle", [] { PlayRideDirt(); });
    if (g_items.fresh && !g_two_pcs) Guarded(&g_paint.dead, "dirt", [&] { PlayPaint(sam, NewestFrame()->qpc); });
}
inline void BodyStep(bool world, BYTE* sam, bool f5, bool f6, bool f7, bool f9) {
    if (g_two_pcs) f5 = f6 = f7 = f9 = false;
#ifdef DS2COOP_RELEASE
    f5 = f6 = f7 = f9 = false;
#endif
    Guarded(&g_pauses.dead, "pausing together", [] { PauseStep(); });
    if (kSeat == 1) MenuHold();
    const bool scene = (g_echo.s.bits0 & kLeaveBits) && !g_stays;
    const bool calm = world && sam && !scene;
    g_body.world = calm;
    if (g_body.leaving && !g_body.weak.target && !g_body.boots.weak.target && !ItemsLeaving()) {
        g_body.leaving = false;
        g_guarded = nullptr;
        LetGo(g_body.held, &g_body.helds);
        Event("echo Sam: the game has fully destroyed him");
    }
    Wanted(world ? sam : nullptr);
    const bool borrowed = GearBorrowed(), keeps = KeepsHisGear();
    const bool paused = keeps || (g_echo.s.bits0 & kStandBits) != 0;
    auto stop = [&]() -> const char* {
        if (!BodyAlive()) return "gone";
        if (!world || !sam) return "loading or leaving the world";
        if (scene) return "cutscene, travel, room or game over";
        if (sam != g_body.made_for) return "Sam was re-created";
        if (g_leave.phase != LeavePhase::Idle) return "I am leaving the game";
        if (g_two_pcs) {
            if (const char* away = PairAway()) return away;
        } else if (g_apart && (g_net.dead || g_net.play->state == LineState::Closed)) return "the line is over";
        if (borrowed && !keeps) return "a menu with Sam opened";
        if (g_body.suit && (g_want.suit != g_body.suit || g_want.table != g_body.suit_table) && (!g_apart || g_want.suit)) return g_apart ? "his suit changed" : "my suit changed";
        return nullptr;
    };
    const char* why = g_body.entity ? stop() : nullptr;
    if (why) RemoveBody(why);
    const bool shown = calm || (world && sam && g_arriving);
    ItemsClean(calm, shown);
    TidyIds(!shown);
    LoadStep(calm, sam);
    FilesStep(calm);
    KeepPlaces(!calm || paused);
    SnowStep(calm, sam);
    TryFigures();
    Guarded(&g_voices.rec_dead, "my sounds for him", [&] { CleanSounds(shown); });
    if (g_apart && !calm) Guarded(&g_voices.dead, "his sounds", [] { StopLoops(); });
    Guarded(&g_shots.dead, "empty cases and glows", [&] { RunShots(calm && g_body.entity && g_body.suit && g_body.mode == 1 && g_body.boots_in == 0, !calm, !world || !sam); });
    Guarded(&g_fx.dead, "move effects", [&] { calm ? RunFx(g_body.entity && g_body.suit && g_body.mode == 1 && g_body.boots_in == 0, true) : ForgetFx(); });
    if (!calm) ForgetSteps(), DropWades(), ForgetPath(), ForgetFeet();
    Guarded(&g_steps.rec_dead, "my contacts for him", [&] { WatchContacts(calm ? sam : nullptr); });
    Guarded(&g_points.dead, "named points", [&] { LendPoints(calm ? sam : nullptr, calm && g_body.suit ? g_body.entity : nullptr); });
    if (why) return;
    const bool ready = calm && !paused && !borrowed && g_echo.sam_model;
    g_body.calm = ready && !g_body.entity && !g_body.leaving ? g_body.calm + 1 : 0;
    if (!world || !sam) return;
    if (paused) {
        if (g_body.entity) Live(sam);
        return;
    }
    if (f6) {
        static const char* const ways[] = {"1.5 m behind me, on my path", "beside my path, 3 s later", "exactly in my footsteps, 3 s later"};
        g_show.mode = (g_show.mode + 1) % 3;
        g_show.w = 0, g_show.on_track = false;
        Event("echo Sam: walks %s", ways[g_show.mode]);
    }
    if (f5 && g_body.entity) return g_body.wanted = false, RemoveBody("F5");
    if (f5 && g_body.wanted) return g_body.wanted = false, Event("echo Sam: switched off");
    if (g_two_pcs) g_body.wanted = !g_body.entity && g_left_behind < kLeftMost && g_leave.phase == LeavePhase::Idle && PairWants();
    if (g_body.wanted && g_body.calm > kCalmSteps) {
        Event(g_two_pcs ? "echo Sam: the other PC's Sam comes" : "echo Sam: coming back by himself");
        MakeBody(sam);
        if (g_two_pcs) PairMade(g_body.entity != nullptr);
        else g_body.wanted = g_body.entity != nullptr;
        return;
    }
    if (f5) {
        if (g_body.leaving) return Event("echo Sam: the last one is still leaving, try again");
        if (borrowed || !g_echo.sam_model || (g_echo.s.bits0 & kLeaveBits)) return Event("echo Sam: not now (wait 10 s after loading, close menus)");
        MakeBody(sam);
        g_body.wanted = g_body.entity != nullptr;
        return;
    }
    if (!g_body.entity) return;
    if (f7) g_body.copy_moves = !g_body.copy_moves, Event("echo Sam: copy moves %s", g_body.copy_moves ? "ON" : "off");
    if (f9) {
        g_steps.on = !g_steps.on, Event("echo Sam: sounds and footsteps %s", g_steps.on ? "ON" : "off");
        if (!g_steps.on) Guarded(&g_voices.dead, "his sounds", [] { StopLoops(); });
    }
    if (g_body.dress_in > 0 && --g_body.dress_in == 0) Dress();
    if (g_body.boots_in > (g_apart && !g_body.suit ? 1 : 0) && --g_body.boots_in == 0 && g_body.suit) GiveBoots(sam);
    Live(sam);
}

inline void VersionsTick(bool world, bool words, bool (*show)(const char*)) {
    const bool here = world && g_names.on && g_echo.sam_model && g_echo.sam_entity && !(g_echo.s.bits0 & kLeaveBits);
    Guarded(&g_versions.dead, "the line about another version", [&] { VersionsStep(g_versions, here, OtherVersionNow(g_versions, ToMicro(Now())), words, show); });
}
inline void SeatWorld(bool world, BYTE* sam, bool seen) {
    const bool host = !g_friend_link;
    if (host) SkyStep(world);
    BuildStep(world), WearStep(world), OwnerStep(world), GuardStep(world);
    CargoGateStep(), LedgerStep(world), GroundStep(world, sam), FoundStep(world);
    PeopleStep(world), HarmStep(world);
    if (host) PuppetsStep(world), BodiesStep(world), PresentStep(world), CarriedStep(world);
    CrewStep(world);
    if (host) LeadStep(world);
    BtsStep(world), CratersStep(world), CatchersStep(world), TarsStep(world), EwStep(world), CoffinStep(world);
    if (host) HappenStep(world);
    HostFactsStep(world), HostScenesStep(world);
    HurtStep(world), VolleyStep(world), ScannedStep(world);
    if (host) NoticedStep(world);
    PlayersStep(world), NamesStep(world);
    if (host) ShipLookStep(world), ShipPlaceStep(world, sam), LandStep(world), CourseStep(world);
    RidesStep(world), SeatStep(world, sam, seen), RideWatchStep(world, sam), RopeStep(world, sam, seen), DoorsStep(world), GateStep(world, sam);
    if (host) SpotStep(world), LiftStep(world), RoadsStep(world), SameStep(world);
    if (host) StoryStep(world);
}
inline void BodyTick(bool world, BYTE* sam) {
    SkyTickBegins();
#ifndef DS2COOP_RELEASE
    const bool f5 = Pressed(VK_F5), f6 = Pressed(VK_F6), f7 = Pressed(VK_F7), f9 = Pressed(VK_F9);
#else
    constexpr bool f5 = false, f6 = false, f7 = false, f9 = false;
#endif
    g_items.fresh = false;
    if (kSeat == 1) ArriveTick(world ? sam : nullptr);
    if (world && sam && g_echo.sam_model && g_items.on && *g_my_poses && (!(g_echo.s.bits0 & kLeaveBits) || g_arriving) && (!KeepsHisGear() || LendsGear())) {
        BYTE *equip = static_cast<BYTE*>(FindComponent(sam, kTypeEquipment)), *worn = equip ? Rd<BYTE*>(equip, 0xF8) : nullptr;
        RecordItems(sam, worn ? worn - 0x20 : nullptr, g_my_ring[(*g_my_poses - 1) % kRing].qpc, KeepsHisGear());
        Guarded(&g_streams.rec_dead, "my flames for him", [&] { if (g_items.fresh) RecordStreams(sam, NewestFrame()); });
    }
    Guarded(&g_voices.rec_dead, "my sounds for him", [&] { RideSounds(world && sam && g_echo.sam_model && (!(g_echo.s.bits0 & kLeaveBits) || g_arriving) ? sam : nullptr); });
    NoticeGone();
    if (kSeat == 1) PictureStep(), LanPageStep();
    if (g_apart) Guarded(&g_net.dead, "the line", [&] { kSeat == 1 ? LineStep(world && g_echo.sam_model, sam, g_echo.on_title) : SeatLine(world && g_echo.sam_model, sam); });
    if (kSeat == 1) Guarded(&g_more.dead, "more players", [] { MoreStep(); });
    SortSounds();
    BodyStep(world, sam, f5, f6, f7, f9);
    if (world) Guarded(&g_far.dead, "seen from far away", [&] { FarSeenStep(sam); });
    const bool here = !g_two_pcs || !PairAway();
    const bool seen = world && sam && g_body.entity && g_body.suit && !g_body.leaving && g_body.dress_in <= 0 && g_body.blend_ok && here, solid = seen && !g_stays && !(g_body.mode == 1 && g_show.mode == kFootsteps);
    Guarded(&g_solid.dead, "soft collision", [&] { WatchSolid(world ? sam : nullptr); });
    Hull hull;
    const Hull* ride = nullptr;
    if (solid) Guarded(&g_solid.dead, "soft collision", [&] { ride = HisRide(&hull); });
    SolidAt(solid ? reinterpret_cast<const double*>(g_body.spot) : nullptr, ride);
    g_figures.he_rides = seen && StateShown() == kRides;
    PlacesStep(seen, g_body.spot, g_body.entity);
    Guarded(&g_stones.dead, "stones at his feet", [&] { StonesStep(world ? sam : nullptr, seen); });
    if (kSeat > 1) return SeatWorld(world, sam, seen);
    SkyStep(world);
    BuildStep(world);
    WearStep(world);
    OwnerStep(world);
    GuardStep(world);
    CargoGateStep();
    LedgerStep(world);
    GroundStep(world, sam);
    FoundStep(world);
    PeopleStep(world);
    HarmStep(world);
    PuppetsStep(world);
    BodiesStep(world);
    PresentStep(world);
    CarriedStep(world);
    CrewStep(world);
    LeadStep(world);
    BtsStep(world);
    CatchersStep(world);
    TarsStep(world);
    EwStep(world);
    CoffinStep(world);
    CratersStep(world);
    HappenStep(world);
    HostFactsStep(world);
    HostScenesStep(world);
#ifndef DS2COOP_RELEASE
    EnemyLookStep(world);
#endif
    HurtStep(world);
    VolleyStep(world);
    MurmurStep(world);
    SceneLampStep(world);
    ScannedStep(world);
    NoticedStep(world);
    StoryStep(world);
    StoryOrdersStep(world, SkyInNow(world && g_echo.sam_model));
    PlayersStep(world);
    NamesStep(world);
    VersionsTick(world, kVersionWordsApproved, &ShowInFeed);
    SteamStep();
    ShipLookStep(world);
    ShipPlaceStep(world, sam);
    LandStep(world);
    CourseStep(world);
    RidesStep(world);
    SeatStep(world, sam, seen);
    RideWatchStep(world, sam);
    RopeStep(world, sam, seen);
    DoorsStep(world);
    GateStep(world, sam);
    SavingStep(world);
    LeaveStep();
    SpotStep(world);
    LiftStep(world);
    JoinStep(world);
    MapStep(world);
    MarksStep(world);
    RoadsStep(world);
    SameStep(world);
    if (kSeat == 1) OldRoadsStep(world);
    if (kSeat == 1) MinesStep(world);
}

}
