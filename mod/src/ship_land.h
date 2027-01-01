#pragma once
#include "land_button.h"

namespace ds2coop {

constexpr uint32_t kKeyTable = 0x6281F68;
constexpr uint32_t kPadThere = 0x3B34D65;
constexpr int kRunSlot = 0xE4;
constexpr uint32_t kShipGoes = 0xBB3290;
constexpr uint32_t kShipStep = 0xBB53B0;
constexpr uint32_t kShipNear = 0xBB67B0;
constexpr uint32_t kShipFar = 0xBB65F0;
constexpr uint32_t kGetFloatFact = 0x1DB3E0;
constexpr char kLandUnder[] = "The DHV Magellan cannot land while someone is under it.";
constexpr double kLandHull = 32;
constexpr double kLandAsk = 80;
constexpr double kLandDeck = 2;
constexpr double kLandHold = 0.75, kLandRests = 0.3;
constexpr double kLandJump = 3;
constexpr double kFarGuess = 300;
constexpr int kLandDeaf = 5, kLandLatch = 15, kLandAsked = 10, kRiseSlow = 60, kLandYoung = 60, kLandSettles = 3;

enum class LandSays : LONG { Game, No, Yes };
struct LandMan {
    bool there;
    bool away;
    BYTE aboard;
    double at[3];
};
struct LandIn {
    bool world, session, leaving, guest;
    bool known, same;
    bool apart;
    bool free, key;
    LONG64 now;
    LandMan me, him;
    bool place_known;
    double place[3];
};
struct LandMetres { float far_, far_after, near_after, near_, area; bool known; };
inline void LandDrop(BYTE* ship) { Call<void>(kShipGoes, ship, static_cast<BYTE>(0)); }
constexpr uint32_t kShipSceneWaits = 0xBBE1B0;
inline bool LandInside() {
    const BYTE *const m = Global(0x623E5C0), *const all = m ? Rd<const BYTE*>(m, 0x10) : nullptr, *const c = all ? Rd<const BYTE*>(all, 0x30) : nullptr;
    if (!c) return false;
    const int n = Rd<int>(c, 0x58);
    const BYTE* const list = Rd<const BYTE*>(c, 0x60);
    if (n < 0 || n > 32 || (n && !list) || Call<uint8_t>(kShipSceneWaits, c + 0x48)) return false;
    for (int i = 0; i < n; ++i)
        if (Call<uint8_t>(kShipSceneWaits, list + 16 * i)) return false;
    return true;
}
struct ShipLand {
    Detour step, near_, far_;
    bool on = false;
    volatile LONG dead = 0;
    BYTE* volatile ship = nullptr;
    volatile LONG say_near = 0, say_far = 0, hold = 0;
    volatile LONG near_yes = 0, far_yes = 0, wrote = 0, held = 0, missing = 0;
    int state = -1, away_state = -1;
    int his_down = -1;
    bool order = false, asked = false, near_me = false, near_him = false, guards = false, gave_up = false, left_alone = false, boards = false;
    bool have_land = false, blocked = false, slow_told = false;
    bool young = false, no_hold = false;
    LONG64 born = 0;
    int jumped = 0;
    BYTE his_land = 0;
    LONG64 asked_at = 0, self_down = 0, last = 0, waits = 0, rises = 0;
    LONG yes_seen = 0, far_seen = 0;
    LandMetres metres = {};
    double place[3] = {};
    float height = 0;
    bool offers = false, shown = false, armed = false, fired = false;
    LONG64 held_since = 0, fired_at = 0;
    bool wanted = false, under_told = false;
    LONG64 under_said = 0;
    int under_lines = 0;
    double ask = kLandAsk;
    int key = -1;
    LONG64 key_at = 0;
    ULONG key_used = 0, key_foot = 0;
    LONG looked = 0;
    bool pad = false, ran = false;
    double was_at[3] = {};
    LONG64 was_when = 0;
    bool (*ready)() = &LandButtonReady;
    bool (*warn)(const char*) = &ShowWarning;
    void (*drop)(BYTE*) = &LandDrop;
    bool (*inside)() = &LandInside;
    int dropped = 0;
    int lines = 0, presses = 0, orders = 0, by_guest = 0, by_boarding = 0, too_soon = 0, landed = 0, rose = 0, refused = 0;
};
inline ShipLand g_land;

inline bool LandUp(int state) { return state >= 1 && state <= 3; }

inline BYTE* LandFact(BYTE* c, int which) {
    BYTE* const r = Rd<BYTE*>(c, 0x30);
    BYTE* const* const list = r && Rd<int>(r, 0x38) > which ? Rd<BYTE* const*>(r, 0x40) : nullptr;
    return list ? list[which] : nullptr;
}
inline bool LandTell(BYTE* c, int which, bool yes) {
    BYTE *const facts = Global(kFacts), *const fact = LandFact(c, which), *const entity = Rd<BYTE*>(c, 0x48);
    if (!facts || !fact || !entity) return InterlockedIncrement(&g_land.missing), false;
    if ((Call<BYTE>(kGetFact, facts, entity + 0x10, fact) != 0) != yes) Call<void>(kSetFact, facts, entity + 0x10, fact, static_cast<BYTE>(yes)), InterlockedIncrement(&g_land.wrote);
    return true;
}
inline bool LandAnswers(BYTE* c, volatile LONG* says, int which, volatile LONG* yes) {
    const LandSays s = static_cast<LandSays>(*says);
    if (g_land.dead || s == LandSays::Game || c != g_land.ship) return false;
    bool done = false;
    __try {
        done = LandTell(c, which, s == LandSays::Yes);
    } __except (FeatureFault(GetExceptionInformation(), &g_land.dead, "the ship's landing")) {
    }
    if (done && s == LandSays::Yes) InterlockedIncrement(yes);
    return done;
}
inline void ShipNearHook(BYTE* c) {
    if (!LandAnswers(c, &g_land.say_near, 8, &g_land.near_yes)) reinterpret_cast<void (*)(BYTE*)>(g_land.near_.call_original)(c);
}
inline void ShipFarHook(BYTE* c) {
    if (!LandAnswers(c, &g_land.say_far, 7, &g_land.far_yes)) reinterpret_cast<void (*)(BYTE*)>(g_land.far_.call_original)(c);
}
inline void ShipStepHook(BYTE* c) {
    if (g_land.hold && !g_land.dead && c == g_land.ship && c[0x194] == 4) return void(InterlockedIncrement(&g_land.held));
    reinterpret_cast<void (*)(BYTE*)>(g_land.step.call_original)(c);
}

constexpr LONG64 kLandTrip = 1ll << 13 | 1ll << 24 | 1ll << 31;
inline BYTE* LandShip() { BYTE* const m = g_echo.s.bits0 & kLandTrip ? nullptr : Global(kShipManager); return m ? Rd<BYTE*>(m, 0x30) : nullptr; }
inline float LandListed(const BYTE* r, int i) {
    const float* const list = Rd<int>(r, 0x58) > i ? Rd<const float*>(r, 0x60) : nullptr;
    return list ? list[i] : -1.0f;
}
inline LandMetres ReadLandMetres(const BYTE* c) {
    LandMetres m = {};
    const BYTE *const r = Rd<const BYTE*>(c, 0x30), *const manager = Global(kShipManager);
    if (!r) return m;
    m.far_ = LandListed(r, 2), m.far_after = LandListed(r, 3), m.near_after = LandListed(r, 4), m.near_ = LandListed(r, 5);
    const auto sane = [](float f) { return f > 1.0f && f < 5000.0f; };
    m.known = sane(m.far_) && sane(m.near_) && m.far_after >= 0.0f && m.far_after < 5000.0f && m.near_after >= 0.0f && m.near_after < 5000.0f;
    const BYTE* const all = Rd<const BYTE*>(manager, 0x10);
    const BYTE* const common = all ? Rd<const BYTE*>(all, 0x20) : nullptr;
    m.area = common ? Rd<float>(common, 0x20) : 0.0f;
    return m;
}
inline float LandHeight(BYTE* c) {
    BYTE *const r = Rd<BYTE*>(c, 0x30), *const facts = Global(kFacts), *const entity = Rd<BYTE*>(c, 0x48);
    BYTE* const* const list = r && Rd<int>(r, 0x48) > 1 ? Rd<BYTE* const*>(r, 0x50) : nullptr;
    if (!list || !list[1] || !facts || !entity) return 1000.0f;
    const float h = Call<float>(kGetFloatFact, facts, entity + 0x10, list[1]);
    return h >= 0.0f && h < 5000.0f ? h : 1000.0f;
}
inline double LandFlat(const ShipLand& s, const LandMan& p) { return sqrt((p.at[0] - s.place[0]) * (p.at[0] - s.place[0]) + (p.at[1] - s.place[1]) * (p.at[1] - s.place[1])); }
inline double LandOver(const ShipLand& s, const LandMan& p) { return p.at[2] - s.place[2] - s.height; }
inline bool LandUnder(const ShipLand& s, const LandMan& p) {
    return p.there && !p.away && !(p.aboard & 6) && LandFlat(s, p) < kLandHull && LandOver(s, p) < kLandDeck;
}
inline bool LandUnderHis(const ShipLand& s, const LandIn& in, const ShipOne& his) {
    return !in.apart && (!in.known || (his.down >= 1 && his.down <= 4)) && !in.him.aboard && LandUnder(s, in.him);
}
inline bool LandFar(const ShipLand& s, const LandMan& p, bool been_near) {
    if (p.aboard) return false;
    if (p.away) return true;
    if (!p.there) return false;
    const double d = LandFlat(s, p);
    return s.metres.known ? d > s.metres.far_ || (been_near && d > s.metres.far_after) : d > kFarGuess;
}

inline void ReadLandKeys(ShipLand& s) {
    s.key = -1, s.key_used = s.key_foot = 0;
    const BYTE* const own = Global(kKeyTable);
    if (!own) return;
    ULONG used[9] = {}, all = 0;
    for (int set = 0; set < 9; ++set) {
        const BYTE* const keys = own + 0x418 + set * 0x58;
        const int n = Rd<int>(keys, 8);
        const BYTE* const list = Rd<const BYTE*>(keys, 0x10);
        if (n <= 0 || n > 1000 || !list) {
            if (!set) return;
            continue;
        }
        for (int i = 0; i < n * 2; ++i) {
            const BYTE* const one = list + (i / 2) * 0x58 + (i % 2) * 0x18;
            const int k = Rd<int>(one, 4) == 2 ? LandScanAt(Rd<int>(one, 0x14)) : -1;
            if (k >= 0) used[set] |= 1ul << k;
        }
        all |= used[set];
    }
    s.key_used = all, s.key_foot = used[0];
    int least = 100;
    for (int k = 0; k < kLandScanCount; ++k) {
        if (used[0] & 1ul << k) continue;
        int sets = LandKeyBare(k) ? 50 : 0;
        for (const ULONG u : used) sets += u >> k & 1;
        if (sets < least) least = sets, s.key = k;
    }
}
inline bool LandPad() {
    const BYTE *const own = Global(kKeyTable), *const set = own ? Rd<const BYTE*>(own, 0xA0) : nullptr;
    return set && (set[0xD] ? set[0xD] == 1 : g_echo.base[kPadThere] != 0);
}
inline bool LandPadHeld(ShipLand& s, const LandIn& in) {
    BYTE* const sam = in.me.there ? static_cast<BYTE*>(g_echo.sam_entity) : nullptr;
    const BYTE* const b = sam ? static_cast<const BYTE*>(FindComponent(sam, kTypeController)) : nullptr;
    const bool held = b && (Rd<uint32_t>(b, 0x274 + (kRunSlot >> 5) * 4) >> (kRunSlot & 31) & 1);
    const LONG64 passed = in.now - s.was_when;
    if (passed > g_echo.freq / 10) {
        const double x = in.me.at[0] - s.was_at[0], y = in.me.at[1] - s.was_at[1];
        if (held && sqrt(x * x + y * y) * static_cast<double>(g_echo.freq) > static_cast<double>(passed)) s.ran = true;
        memcpy(s.was_at, in.me.at, sizeof(s.was_at)), s.was_when = in.now;
    }
    if (!held) s.ran = false;
    return held && !s.ran;
}
inline bool LandKeyDown(int scan) {
    using KeyFn = SHORT(WINAPI*)(int);
    using FrontFn = HWND(WINAPI*)();
#ifdef DS2COOP_HIDDEN
    static const KeyFn state = &HiddenKey;
    static const FrontFn front = &HiddenFront;
#else
    static const HMODULE u = GetModuleHandleW(L"user32.dll");
    static const KeyFn state = u ? reinterpret_cast<KeyFn>(GetProcAddress(u, "GetAsyncKeyState")) : nullptr;
    static const FrontFn front = u ? reinterpret_cast<FrontFn>(GetProcAddress(u, "GetForegroundWindow")) : nullptr;
    using PidFn = DWORD(WINAPI*)(HWND, LPDWORD);
    static const PidFn pid_of = u ? reinterpret_cast<PidFn>(GetProcAddress(u, "GetWindowThreadProcessId")) : nullptr;
    if (!pid_of) return false;
#endif
    const UINT key = LandMapKey(scan, MAPVK_VSC_TO_VK);
    if (!key || !state || !front || !(state(static_cast<int>(key)) & 0x8000)) return false;
#ifdef DS2COOP_HIDDEN
    return true;
#else
    DWORD pid = 0;
    return pid_of(front(), &pid), pid == GetCurrentProcessId();
#endif
}
inline void LandNothing(ShipLand& s) { s.say_near = s.say_far = 0, s.hold = 0; }
inline void LandOrder(ShipLand& s, ShipOne& mine, const char* who) {
    s.order = true, ++s.orders, ++mine.land;
    Event("landing: %s", who);
}
inline void LandPrompt(ShipLand& s, const LandIn& in, bool may) {
    const double d = in.me.there ? LandFlat(s, in.me) : 1e9;
    const double reach = s.ask;
    if (s.state != 3 || d > reach * 1.2) s.shown = false;
    s.offers = may && (s.pad || s.key >= 0) && d < reach;
    if (!s.offers) return void((s.held_since = 0, s.armed = false));
    if (!s.ready()) s.shown = false;
    else if (!s.shown) s.shown = true, ++s.lines;
    if (!s.shown) return void((s.held_since = 0, s.armed = false));
    if (!in.key) return void((s.armed = true, s.fired = false, s.held_since = 0));
    if (!s.armed || s.fired) return;
    if (!s.held_since) s.held_since = in.now;
    s.fired = in.now - s.held_since >= g_echo.freq * kLandHold;
    if (s.fired) s.fired_at = in.now;
}
struct LandLook { int scan; float ring; };
inline LandLook LandLookNow(const ShipLand& s, LONG64 now) {
    const bool rests = s.fired_at && now - s.fired_at < g_echo.freq * kLandRests;
    if ((!s.pad && s.key < 0) || (!rests && !(s.offers && s.shown))) return {};
    const double held = s.held_since ? static_cast<double>(now - s.held_since) / (g_echo.freq * kLandHold) : 0;
    return {s.pad ? -kRunSlot : kLandScans[s.key], rests || held > 1 ? 1.0f : static_cast<float>(held)};
}
inline void LandTellUnder(ShipLand& s, const LandIn& in, bool asked, bool someone) {
    const bool lands = (s.state == 3 && asked) || s.state == 4;
    if (!lands) return void(s.under_told = false);
    if (!someone || s.under_told || !in.free || (s.under_said && in.now - s.under_said < g_echo.freq)) return;
    s.under_said = in.now;
    if (s.warn(kLandUnder)) s.under_told = true, ++s.under_lines;
}
inline void LandStep(ShipLand& s, const LandIn& in, ShipOne& mine, const ShipOne& his) {
    BYTE *const c = in.world ? LandShip() : nullptr, *const manager = Global(kShipManager);
    LONG64 passed = s.last && in.now > s.last ? in.now - s.last : 0;
    if (passed > g_echo.freq / 10) passed = g_echo.freq / 10;
    s.last = in.now;
    if (c != s.ship) LandNothing(s), s.ship = c, s.state = -1, s.waits = 0, s.born = in.now, s.young = c && in.session && !in.guest && s.away_state >= 0;
    const int before = s.state;
    const float was_up = s.height;
    const bool was_boarding = s.boards;
    s.state = c ? c[0x194] : -1;
    const bool sound = !c || s.state < 6, whole = c && Rd<BYTE*>(c, 0x48) && Rd<BYTE*>(c, 0x30);
    if (c && whole) {
        s.metres = ReadLandMetres(c), s.height = LandHeight(c);
        memcpy(s.place, c + 0x150, sizeof(s.place));
    } else if (in.place_known) memcpy(s.place, in.place, sizeof(s.place));
    const ULONG orders = c ? Rd<ULONG>(manager, 0xC0) : 0;
    const bool boards = (orders & 0x100) != 0;
    if (boards != s.boards) s.boards = boards, Event("landing: somebody is %s; my ship is in state %d, open for it %d, orders %lX", boards ? "being boarded" : "no longer being boarded", s.state, c ? manager[0xA8] : 0, orders);
    if (c && s.state != before) {
        if (s.state == 0 || s.state == 3) s.near_me = s.near_him = false;
        s.landed += s.state == 0 && before > 0, s.rose += s.state == 3 && before >= 0, s.rises = 0, s.slow_told = false;
        Event("landing: my ship goes from state %d to %d (told: near %ld, far %ld; asked for %d; orders %lX; it was %.0f m up; I am %.0f m from its middle and %.1f m above it, aboard %d)", before, s.state, s.say_near, s.say_far, s.order, orders, was_up,
              in.me.there ? LandFlat(s, in.me) : -1.0, in.me.there ? LandOver(s, in.me) : 0.0, in.me.aboard);
        if (before == 4 && (s.state == 5 || s.state == 0) && was_up > kLandJump && was_up < 1000 && !boards && !was_boarding && !in.me.aboard) {
            ++s.jumped, s.no_hold = true;
            Event("landing: THE WAY DOWN ENDED %.0f m UP (it was held %ld steps): the game does not end it by the height. From now on it is not held in the air, it only does not begin while somebody is under it.", was_up, s.held);
        }
    }
    if (s.state >= 0) mine.down = static_cast<BYTE>(s.state > 5 ? 3 : s.state);
    const bool alone = c && (!whole || c[0x348] || Rd<BYTE*>(c, 0x390) || !sound || !s.metres.known);
    if (alone != s.left_alone) s.left_alone = alone, Event("landing: the ship is %s (fight %d, helps in one %d, metres %d)", alone ? "left alone" : "looked after", whole && c[0x348], whole && Rd<BYTE*>(c, 0x390), s.metres.known);

    if (!in.session) s.gave_up = false, s.have_land = false, s.his_down = -1, s.asked = false, s.away_state = -1, s.young = false, s.wanted = s.under_told = false;
    if (!s.on || !in.session || alone || s.gave_up) {
        const bool guard = s.guards && c && !alone && !in.leaving && in.world && LandUnder(s, in.me);
        s.guards = guard, s.order = false, s.offers = false, s.waits = 0;
        s.say_near = static_cast<LONG>(guard ? LandSays::No : LandSays::Game), s.say_far = 0, s.hold = guard && !s.no_hold;
        return;
    }
    s.guards = true;

    if (in.me.there && !in.me.away && LandFlat(s, in.me) < s.metres.near_) s.near_me = true;
    if (in.him.there && !in.him.away && LandFlat(s, in.him) < s.metres.near_) s.near_him = true;
    const bool me_under = LandUnder(s, in.me), someone = me_under || LandUnderHis(s, in, his);
    const bool by_itself = c && before == 3 && (s.state == 4 || s.state == 5 || s.state == 0) && s.say_near != static_cast<LONG>(LandSays::Yes);
    s.his_down = in.known ? his.down : -1;

    LandSays near_says = LandSays::No, far_says = LandSays::No;
    if (!in.guest) {
        if (!in.known) s.have_land = false;
        else if (!s.have_land) s.have_land = true, s.his_land = his.land;
        const bool he_asks = in.known && his.land != s.his_land;
        if (in.known) s.his_land = his.land;
        const bool up = LandUp(s.state);
        const bool me_far = c ? LandFar(s, in.me, s.near_me) : in.world && !in.me.aboard, where = c || in.place_known;
        const bool both_far = me_far && !in.him.aboard && (in.him.away || (where && LandFar(s, in.him, s.near_him)));
        if (c && s.young) {
            const bool want = s.away_state == 3;
            if (want && !up && (boards || in.me.aboard)) s.young = false, Event("landing: my ship is loaded on the ground, and I am aboard: it stays there, and his comes down");
            else if (want && !up && in.now - s.born > kLandYoung * g_echo.freq) s.young = false, Event("landing: my ship floated, was loaded on the ground and did not rise in %d s (what the game answered to its question: %d; I am %.0f m from it, the area is %.0f m): his comes down to it", kLandYoung, Rd<int>(c, 0x300), LandFlat(s, in.me), s.metres.area);
            else if (!want && up && both_far) s.young = false;
            else if (!want && up && !s.order) LandOrder(s, mine, "my ship is loaded again, and it was on the ground");
            else if (want == up && in.now - s.born > kLandSettles * g_echo.freq) s.young = false;
        }
        if (c && !s.young) s.away_state = up ? 3 : 0;
        else if (s.away_state < 0 && in.known) s.away_state = in.apart || LandUp(his.down) ? 3 : 0;
        const bool send_up = c && s.young && s.away_state == 3 && !up;
        const int state = c && up == (s.away_state == 3) ? s.state : s.away_state;
        if (he_asks && !in.same) ++s.refused, Event("landing: the other one asks for it, but our ships are not at the same point, or one of us travels");
        else if (he_asks && LandUp(state) && !s.order) ++s.by_guest, LandOrder(s, mine, "the other one asks for it");
        if (in.same && !LandUp(his.down) && in.him.aboard && LandUp(state) && !s.order) ++s.by_boarding, LandOrder(s, mine, "he is aboard his ship, and that is down: mine follows");
        if (by_itself && !s.order) ++s.by_boarding, ++mine.land, Event("landing: my ship went down by itself (orders %lX): his follows", orders);
        LandPrompt(s, in, c && s.state == 3 && !s.order && in.free && !orders);
        if (s.offers && s.fired && s.held_since) s.held_since = 0, ++s.presses, LandOrder(s, mine, "I ask for it");
        if (both_far) s.order = false;
        if (!c) {
            if (s.away_state >= 0 && s.order && !(where && someone)) s.away_state = 0, s.order = false;
            else if (both_far) s.away_state = 3;
            mine.down = static_cast<BYTE>(s.away_state < 0 ? 3 : s.away_state);
        } else if (send_up && s.order) s.away_state = 0, s.order = false;
        else {
            if (!up) s.order = false;
            mine.down = static_cast<BYTE>(state);
        }
        if (s.order && !someone) near_says = LandSays::Yes;
        if (both_far || (send_up && s.away_state == 3)) far_says = LandSays::Yes;
        if (s.state == 3 && s.order && someone != s.blocked) s.blocked = someone, s.too_soon += someone, Event("landing: %s (I am %.0f m from its middle, he %.0f; it is %.0f m up)", someone ? me_under ? "it waits, I stand under it" : "it waits, the other one stands under it" : "nobody stands under it any more",
                                                                                                                            in.me.there ? LandFlat(s, in.me) : -1.0, in.him.there ? LandFlat(s, in.him) : -1.0, s.height);
        else if (!s.order) s.blocked = false;
        LandTellUnder(s, in, s.order, someone);
    } else {
        if (by_itself) s.self_down = in.now, ++s.by_boarding, Event("landing: my ship went down by itself (orders %lX): the host's follows", orders);
        const bool latch = s.self_down && in.now - s.self_down < kLandLatch * g_echo.freq;
        if (!in.apart || s.state != 3 || LandFar(s, in.me, s.near_me)) s.order = false;
        LandPrompt(s, in, c && s.state == 3 && (in.apart ? !s.order : in.same && LandUp(his.down) && !s.asked) && in.free && !orders);
        if (s.offers && s.fired && s.held_since) {
            s.held_since = 0, ++s.presses;
            if (in.apart) s.order = true, ++s.orders, Event("landing: my own ship is to land; the host's stands somewhere else");
            else ++mine.land, s.asked = true, s.asked_at = in.now, Event("landing: I ask the host for it");
        }
        if (s.asked && (!in.same || !LandUp(his.down) || in.now - s.asked_at > kLandAsked * g_echo.freq)) s.asked = false;
        if (!in.known) near_says = far_says = LandSays::Game;
        else if (in.apart) far_says = LandSays::Game, near_says = s.order && !someone ? LandSays::Yes : LandSays::No;
        else {
            if (in.same) {
                if (!LandUp(his.down) && !someone) near_says = LandSays::Yes;
                if (LandUp(his.down) && !latch && !orders && !in.me.aboard) far_says = LandSays::Yes;
            }
            if (!c) mine.down = his.down;
        }
        if (!in.known) s.have_land = s.wanted = false;
        else if (!s.have_land) s.have_land = true, s.his_land = his.land;
        else if (his.land != s.his_land) s.his_land = his.land, s.wanted = true;
        if (!in.same || his.down == 0 || his.down == 5) s.wanted = false;
        LandTellUnder(s, in, s.asked || s.wanted, someone);
    }
    if (c && s.drop && (s.state == 4 || (BrokenOnPurpose(kBreakLandInside) && s.state >= 1 && s.state < 4)) && in.same && !in.apart && in.him.aboard && his.down == 0 && !me_under && !in.me.aboard && !boards && !orders && (BrokenOnPurpose(kBreakLandInside) || s.inside())) {
        ++s.dropped, s.order = s.asked = false, near_says = LandSays::No;
        s.drop(c);
        Event("landing: he boarded his ship in the air, and it jumped to the ground: so does mine (state now %d; I am %.0f m from its middle)", c[0x194], in.me.there ? LandFlat(s, in.me) : -1.0);
    }
    s.say_near = static_cast<LONG>(near_says), s.say_far = static_cast<LONG>(far_says), s.hold = c && s.state == 4 && someone && !s.no_hold;

    const LONG yes = s.near_yes, far_yes = s.far_yes;
    if (!c || s.state != 3 || near_says != LandSays::Yes) s.waits = 0;
    else if (yes != s.yes_seen) s.waits += passed;
    if (!c || s.state != 0 || far_says != LandSays::Yes) s.rises = 0;
    else if (far_yes != s.far_seen) s.rises += passed;
    s.yes_seen = yes, s.far_seen = far_yes;
    if (s.waits > kLandDeaf * g_echo.freq) {
        s.gave_up = true, s.order = false, LandNothing(s), s.guards = true;
        Event("landing: THE GAME DOES NOT ANSWER: told for %d s that a player is near, and the ship still floats. It is the game's own again until the line opens anew.", kLandDeaf);
    }
    if (s.rises > kRiseSlow * g_echo.freq && !s.slow_told) s.slow_told = true, Event("landing: both are far for %d s and the ship stays down (what the game answered to its question: %d)", kRiseSlow, Rd<int>(c, 0x300));
}

inline LandIn LandInNow(bool world) {
    const SkyIn line = SkyInNow(world && g_echo.sam_model);
    const ShipOne &mine = g_ship_one.mine[0], &his = g_ship_one.his[0];
    LandIn in = {};
    in.world = world, in.guest = line.guest, in.now = Clock(), in.leaving = g_leave.phase != LeavePhase::Idle;
    in.session = g_two_pcs && line.open && g_pair.seen == LineState::Open && !in.leaving && !g_echo.off;
    in.known = mine.state == 2 && his.state == 2, in.same = in.known && ShipSame();
    in.apart = in.known && memcmp(mine.point, his.point, 16);
    const uint32_t me = line.mine & 0xFFFF, him = line.his & 0xFFFF, ship = mine.state == 2 ? mine.region : me;
    const BYTE* const sam = line.world ? static_cast<const BYTE*>(g_echo.sam_entity) : nullptr;
    const uint32_t busy = kWordScene | kWordMoving;
    in.me.there = sam && !(line.mine & busy), in.me.aboard = mine.state == 2 ? mine.aboard : BYTE{0}, in.me.away = !(line.mine & kWordMoving) && me != kNoArea && ship != kNoArea && me != ship;
    if (sam) memcpy(in.me.at, sam + 0xE8, 24);
    in.him.aboard = his.state == 2 ? his.aboard : BYTE{0}, in.him.away = line.his_at && !(line.his & kWordMoving) && him != kNoArea && ship != kNoArea && him != ship;
    if (const LONG64 n = g_echo.ring_count) {
        const PoseRecord& r = g_echo.ring[(n - 1) % kRing];
        in.him.there = (line.his & kWordHere) && !(line.his & (busy | kWordNoSteps)) && line.his_at && line.micro - line.his_at < kWordFor && line.micro - ToMicro(r.qpc) < kMomentFor;
        memcpy(in.him.at, r.transform, 24);
    }
    in.him.there = in.him.there && SanePlace(in.him.at), in.me.there = in.me.there && SanePlace(in.me.at);
    in.free = in.me.there && !g_items.my_ride && !SeatHolds() && !(g_echo.s.bits0 & (kLeaveBits | kStandBits | 1ll << 2));
    BYTE point[16];
    uint16_t region;
    if (const BYTE* const p = in.session && !LandShip() && ShipPoint(point, &region) ? ShipPointOf(point) : nullptr) in.place_known = SanePlace(reinterpret_cast<const double*>(p + 0x50)), memcpy(in.place, p + 0x50, 24);
    return in;
}
inline void LandStep(bool world) {
    if (!g_two_pcs || !g_land.on) return;
    Guarded(&g_land.dead, "the ship's landing", [&] {
        ShipLand& s = g_land;
        LandIn in = LandInNow(world);
        if (in.session && world && (!s.key_at || in.now - s.key_at > 2 * g_echo.freq || s.looked != g_land_button.looked)) {
            const int key = s.key;
            s.key_at = in.now, s.looked = g_land_button.looked, ReadLandKeys(s);
            if (key != s.key) s.held_since = 0, s.armed = s.shown = false, Event("landing: the key is %02X (of mine the game uses %06lX, on foot %06lX)", s.key < 0 ? 0 : kLandScans[s.key], s.key_used, s.key_foot);
        }
        const bool pad = LandPad(), held = pad && LandPadHeld(s, in);
        if (pad != s.pad) s.pad = pad, s.held_since = 0, s.armed = false;
        in.key = in.free && (pad ? held : s.key >= 0 && LandKeyDown(kLandScans[s.key]));
        LandStep(s, in, g_ship_one.mine[0], g_ship_one.his[0]);
        const LandLook look = LandLookNow(s, in.now);
        LandButtonTell(look.scan, look.ring, s.presses, in.now);
    });
    if (g_land.dead) LandNothing(g_land), LandButtonTell(0, 0, 0, 0);
}

inline void PrepareLand(NearPage& page) {
    PrepareLandButton(page);
    static const struct { uint32_t at; BYTE n, bytes[16]; } known[] = {
        {0xBB53B0, 16, {0x48, 0x89, 0x5C, 0x24, 0x10, 0x56, 0x48, 0x81, 0xEC, 0xB0, 0x00, 0x00, 0x00, 0xC5, 0xF8, 0x29}},
        {0xBB3290, 14, {0x48, 0x89, 0x74, 0x24, 0x20, 0x57, 0x48, 0x83, 0xEC, 0x20, 0x0F, 0xB6, 0x81, 0x94}},
        {0xBB67B0, 16, {0x48, 0x89, 0x5C, 0x24, 0x08, 0x48, 0x89, 0x74, 0x24, 0x10, 0x57, 0x48, 0x83, 0xEC, 0x30, 0x48}},
        {0xBB65F0, 16, {0x48, 0x89, 0x5C, 0x24, 0x08, 0x48, 0x89, 0x74, 0x24, 0x10, 0x57, 0x48, 0x83, 0xEC, 0x30, 0x48}},
        {0xBB2ACE, 8, {0xE8, 0xDD, 0x28, 0x00, 0x00, 0x48, 0x8B, 0xCB}},
        {0xBB53CE, 7, {0x0F, 0xB6, 0x83, 0x94, 0x01, 0x00, 0x00}},
        {0xBB57A8, 7, {0x40, 0x38, 0xB3, 0x48, 0x03, 0x00, 0x00}},
        {0xBB57B9, 16, {0x48, 0x8B, 0xCB, 0xE8, 0x3F, 0x02, 0x00, 0x00, 0x48, 0x8B, 0xCB, 0xE8, 0xE7, 0x0F, 0x00, 0x00}},
        {0xBB57E7, 8, {0x48, 0x8B, 0xCB, 0xE8, 0x01, 0x0E, 0x00, 0x00}},
        {0xBB5649, 8, {0xC5, 0xFA, 0x10, 0xB2, 0x28, 0x02, 0x00, 0x00}},
        {0xBB6825, 7, {0x48, 0x8B, 0x87, 0x90, 0x03, 0x00, 0x00}},
        {0xBB680D, 8, {0xC5, 0xEB, 0x5C, 0x87, 0x58, 0x01, 0x00, 0x00}},
        {0xBB68CE, 5, {0xC5, 0xFA, 0x10, 0x48, 0x10}},
        {0xBB68D9, 5, {0xC5, 0xFA, 0x10, 0x60, 0x14}},
        {0xBB670E, 5, {0xC5, 0xFA, 0x10, 0x40, 0x08}},
        {0xBB6719, 5, {0xC5, 0xFA, 0x10, 0x60, 0x0C}},
        {0xBB6915, 16, {0x83, 0x78, 0x38, 0x08, 0x7E, 0x0A, 0x48, 0x8B, 0x40, 0x40, 0x48, 0x8B, 0x70, 0x40, 0xEB, 0x02}},
        {0xBB6755, 14, {0x83, 0x78, 0x38, 0x07, 0x7E, 0x0A, 0x48, 0x8B, 0x40, 0x40, 0x48, 0x8B, 0x70, 0x38}},
        {0xBB6CE0, 4, {0x4C, 0x8B, 0x40, 0x08}},
        {0xBBC9D9, 16, {0x48, 0x8B, 0x51, 0x10, 0x48, 0x8B, 0x4A, 0x20, 0x48, 0x8B, 0xD0, 0xC5, 0xFA, 0x10, 0x41, 0x20}},
        {0xBBCA1D, 5, {0x48, 0x83, 0x7B, 0x30, 0x00}},
        {0xBBCA28, 7, {0x80, 0xBB, 0xA8, 0x00, 0x00, 0x00, 0x00}},
        {0xBBCA35, 7, {0x83, 0xBB, 0xC0, 0x00, 0x00, 0x00, 0x00}},
        {0xF67F6F, 15, {0x48, 0x6B, 0xD6, 0x58, 0x48, 0x89, 0x41, 0x08, 0x48, 0x81, 0xC2, 0x18, 0x04, 0x00, 0x00}},
        {0xAF2E79, 8, {0x48, 0x8B, 0x48, 0x10, 0x48, 0x63, 0x40, 0x08}},
        {0xAF2ECA, 4, {0x48, 0x6B, 0xD0, 0x58}},
        {0xAF2F60, 4, {0x45, 0x8B, 0x45, 0x04}},
        {0xAF2FBC, 4, {0x49, 0x63, 0x5D, 0x14}},
    };
    bool same = true;
    for (const auto& k : known) same = same && !memcmp(g_echo.base + k.at, k.bytes, k.n);
    ShipLand& s = g_land;
    s.on = same && s.step.Prepare(page, g_echo.base + kShipStep, reinterpret_cast<const void*>(&ShipStepHook), 13) &&
           s.near_.Prepare(page, g_echo.base + kShipNear, reinterpret_cast<const void*>(&ShipNearHook), 15) &&
           s.far_.Prepare(page, g_echo.base + kShipFar, reinterpret_cast<const void*>(&ShipFarHook), 15);
}
inline void OpenLand() {
    OpenLandButton();
    ShipLand& s = g_land;
    if (s.on && !(s.step.Enable() && s.near_.Enable() && s.far_.Enable())) s.on = false, s.step.Disable(), s.near_.Disable(), s.far_.Disable();
}
inline void LogLand() {
    LogLandButton();
    const ShipLand& s = g_land;
    if (!g_log_now || !g_two_pcs) return;
    static const char* const says[] = {"the game's own", "no", "yes"};
    const LandMetres& m = s.metres;
    g_log_now("landing: %s; my ship %d, his %d, %.0f m up | near: %s, far: %s, held in the air %ld steps | asked for %d times (by me %d, by the other one %d, by itself %d), refused %d, waited for somebody under it %d, landed %d, rose %d | "
              "metres: far %.0f, then %.0f; near %.0f, then %.0f; area of its point %.0f | it began on the ground when loaded %d, ended its way down in the air %d | facts written %ld, not there %ld | offered %d times",
              !s.on ? "OFF (the game's code differs)" : s.dead ? "OFF AFTER A FAULT" : s.gave_up ? "THE GAME DID NOT ANSWER, its own way" : s.left_alone ? "left alone" : "on", s.state, s.his_down, s.height, says[s.say_near], says[s.say_far], s.held,
              s.orders, s.presses, s.by_guest, s.by_boarding, s.refused, s.too_soon, s.landed, s.rose, m.far_, m.far_after, m.near_, m.near_after, m.area, s.young, s.jumped, s.wrote, s.missing, s.lines);
}

}
