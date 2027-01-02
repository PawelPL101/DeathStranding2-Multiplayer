#pragma once

namespace ds2coop {

constexpr uint32_t kPersonOff = 0x1AF4700, kPersonSwitch = 0x1BCD510, kRouteOpen = 0x1BB0900, kTypeRoute = 0x4473A80;
constexpr int kRoutes = 32;
constexpr uint32_t kMechOff = 0x1BCD590;

struct Present {
    volatile LONG64 on_there[kPeople] = {}, off_there[kPeople] = {};
    volatile LONG64 open_there[kRoutes] = {}, shut_there[kRoutes] = {};
    volatile LONG running = 0, dead = 0, turned_on = 0, turned_off = 0, asked = 0, opened = 0, shut = 0;
    bool on = false;
    LONG64 looked = 0;
    int told_on = 0, told_off = 0, same = 0, only_there = 0, only_here = 0;
    int routes_open = 0, routes_shut = 0, sent_out = 0;
    Detour hook, route_hook, mech_hook;
    bool mechs = false;
};
inline Present g_present;

inline bool PersonOffHere(const BYTE* low) {
    const auto asks = reinterpret_cast<bool (*)(const BYTE*)>(g_present.hook.call_original);
    return asks ? asks(low) : false;
}
inline bool IsCampMech(const BYTE* low) {
    const SneakKind* const k = SneakOf(low);
    return k && k->stands;
}
inline bool MechOffHere(const BYTE* low) {
    const auto asks = reinterpret_cast<bool (*)(const BYTE*)>(g_present.mech_hook.call_original);
    return asks ? asks(low) : false;
}
inline bool RouteOpenHere(const BYTE* route) {
    const auto asks = reinterpret_cast<bool (*)(const BYTE*)>(g_present.route_hook.call_original);
    return asks ? asks(route) : false;
}
inline bool IsPorter(const BYTE* low) {
    const BYTE* const set = Rd<const BYTE*>(low, 0x4E8);
    return set && Rd<uint32_t>(set, 0x40) == kPorterType;
}
constexpr uint32_t kWarriorType = 4;
inline bool IsWarrior(const BYTE* low) {
    const BYTE* const set = Rd<const BYTE*>(low, 0x4E8);
    return set && Rd<uint32_t>(set, 0x40) == kWarriorType;
}
inline const BYTE* RouteOf(const BYTE* low) {
    BYTE* const body = Rd<BYTE*>(low, 0x48);
    const BYTE* const plan = body ? PuppetPart(body, kTypeRoute) : nullptr;
    return plan ? Rd<const BYTE*>(plan, 0x30) : nullptr;
}
inline uint32_t PresentMarks(const BYTE* low) {
    if (!g_present.on || g_present.dead) return 0;
    if (!IsBandit(low)) return g_present.mechs && IsCampMech(low) && MechOffHere(low) ? kMarkLeftOut : kMarkThere;
    if (IsWarrior(low)) return low[0x68] & 4 ? kMarkLeftOut : kMarkThere;
    if (!IsPorter(low)) return PersonOffHere(low) ? kMarkLeftOut : kMarkThere;
    const BYTE* const route = RouteOf(low);
    return !route ? 0 : (RouteOpenHere(route) ? kMarkThere : kMarkLeftOut) | (low[0x570] ? 0 : kMarkOut);
}
inline bool AsksOnlyTheStory(const BYTE* low) {
    const BYTE* const set = Rd<const BYTE*>(low, 0x4E8);
    if (!set || Rd<int>(low, 0x2D8) == 3) return false;
    const uint32_t type = Rd<uint32_t>(set, 0x40);
    return type != kPorterType;
}
inline int PresentThere(const Present& p, uint64_t id) {
    const LONG64 k = static_cast<LONG64>(id);
    if (k <= 0) return 0;
    for (int i = 0; i < kPeople; ++i) {
        if (p.on_there[i] == k) return 1;
        if (p.off_there[i] == k) return -1;
    }
    return 0;
}
inline bool PersonOffHook(const BYTE* low) {
    const bool here = PersonOffHere(low);
    if (!g_present.running) return here;
    bool off = here;
    __try {
        const BYTE* const body = Rd<const BYTE*>(low, 0x48);
        const int there = body && AsksOnlyTheStory(low) ? PresentThere(g_present, Rd<uint64_t>(body, 0x320)) : 0;
        if (there) off = there < 0;
        InterlockedIncrement(&g_present.asked);
        if (off != here) InterlockedIncrement(off ? &g_present.turned_off : &g_present.turned_on);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        InterlockedExchange(&g_present.dead, 1), InterlockedExchange(&g_present.running, 0);
        return here;
    }
    return off;
}
inline bool MechOffHook(const BYTE* low) {
    const bool here = MechOffHere(low);
    if (!g_present.running || BrokenOnPurpose(kBreakMechCamps)) return here;
    bool off = here;
    __try {
        const BYTE* const body = Rd<const BYTE*>(low, 0x48);
        const int there = body && IsCampMech(low) && StandsOf(low) != 3 ? PresentThere(g_present, Rd<uint64_t>(body, 0x320)) : 0;
        if (there) off = there < 0;
        if (off != here) InterlockedIncrement(off ? &g_present.turned_off : &g_present.turned_on);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        InterlockedExchange(&g_present.dead, 1), InterlockedExchange(&g_present.running, 0);
        return here;
    }
    return off;
}
inline bool RouteOpenHook(const BYTE* route) {
    const bool here = RouteOpenHere(route);
    if (!g_present.running) return here;
    const LONG64 k = static_cast<LONG64>(reinterpret_cast<uintptr_t>(route));
    for (int i = 0; i < kRoutes; ++i) {
        if (g_present.open_there[i] == k) return here || (InterlockedIncrement(&g_present.opened), true);
        if (g_present.shut_there[i] == k) return here && (InterlockedIncrement(&g_present.shut), false);
    }
    return here;
}
inline void ForgetPresent(Present& p) {
    InterlockedExchange(&p.running, 0);
    for (int i = 0; i < kRoutes; ++i) InterlockedExchange64(&p.open_there[i], 0), InterlockedExchange64(&p.shut_there[i], 0);
    p.routes_open = p.routes_shut = 0;
    for (int i = 0; i < kPeople; ++i) InterlockedExchange64(&p.on_there[i], 0), InterlockedExchange64(&p.off_there[i], 0);
    p.told_on = p.told_off = p.same = p.only_there = p.only_here = 0;
}
struct RouteWord {
    LONG64 at;
    bool open;
};
inline void KeepRoute(RouteWord* list, int* n, uint64_t id, bool open) {
    BYTE *const body = PuppetBody(id), *const low = body ? BanditLow(body) : nullptr;
    const LONG64 route = low ? static_cast<LONG64>(reinterpret_cast<uintptr_t>(RouteOf(low))) : 0;
    if (!route) return;
    for (int i = 0; i < *n; ++i)
        if (list[i].at == route) return;
    if (*n < kRoutes) list[(*n)++] = {route, open};
}
inline void SendOut(Present& p, const Puppets& u, const People& people) {
    for (int i = 0; i < kPeople; ++i) {
        const Person& who = people.mine[i];
        if (who.state != 2 || who.kind >> 8 != kPorterType + 1) continue;
        const int there = PuppetThere(u, people, i);
        if (there < 0 || !(u.his[there].marks & kMarkOut) || u.his[there].life != kPuppetUp) continue;
        BYTE *const body = PuppetBody(who.id), *const low = body ? BanditLow(body) : nullptr;
        if (!low || !IsPorter(low) || !low[0x570] || Rd<int>(low, 0x2D8) != 1) continue;
        const BYTE* const route = RouteOf(low);
        if (route && RouteOpenHook(route)) low[0x7CA] = 1, ++p.sent_out;
    }
}
inline void ReadPresent(Present& p, const Puppets& u, const People& people) {
    RouteWord routes[kRoutes] = {};
    int n = 0;
    p.told_on = p.told_off = p.same = p.only_there = p.only_here = 0;
    for (int i = 0; i < kPeople; ++i) {
        const Person& who = people.mine[i];
        const int there = who.state == 2 && who.kind >> 8 && who.kind >> 8 <= kSneakType ? PuppetThere(u, people, i) : -1;
        const uint32_t his = there >= 0 ? u.his[there].marks & (kMarkLeftOut | kMarkThere) : 0, mine = u.mine[i].id == who.id ? u.mine[i].marks & (kMarkLeftOut | kMarkThere) : 0;
        const bool porter = who.kind >> 8 == kPorterType + 1;
        InterlockedExchange64(&p.on_there[i], his == kMarkThere && !porter ? static_cast<LONG64>(who.id) : 0);
        InterlockedExchange64(&p.off_there[i], his == kMarkLeftOut && !porter ? static_cast<LONG64>(who.id) : 0);
        if (porter && his) KeepRoute(routes, &n, who.id, his == kMarkThere);
        p.told_on += his == kMarkThere, p.told_off += his == kMarkLeftOut;
        if (his && mine) ++(his == mine ? p.same : his == kMarkThere ? p.only_there : p.only_here);
    }
    p.routes_open = p.routes_shut = 0;
    for (int i = 0; i < kRoutes; ++i) {
        InterlockedExchange64(&p.open_there[i], routes[i].at && routes[i].open ? routes[i].at : 0);
        InterlockedExchange64(&p.shut_there[i], routes[i].at && !routes[i].open ? routes[i].at : 0);
        p.routes_open += routes[i].at && routes[i].open, p.routes_shut += routes[i].at && !routes[i].open;
    }
}
inline void PresentStep(Present& p, const Puppets& u, const People& people, bool plays, bool follows, LONG64 now) {
    if (!(plays && follows) && p.running) ForgetPresent(p);
    if (!plays || now - p.looked < g_echo.freq / 4) return;
    p.looked = now;
    if (follows) ReadPresent(p, u, people), InterlockedExchange(&p.running, 1);
    SendOut(p, u, people);
}
inline void PresentStep(bool world) {
    Present& p = g_present;
    if (!p.on) return;
    const SkyIn line = SkyInNow(world && g_echo.sam_model);
    const bool plays = g_two_pcs && line.open && line.world && !p.dead && !g_puppets.dead && !g_people.dead && g_echo.sam_entity && !(g_echo.s.bits0 & kLeaveBits) && g_leave.phase == LeavePhase::Idle;
    Guarded(&p.dead, "the host's people", [&] { PresentStep(p, g_puppets, g_people, plays, line.guest, Clock()); });
    if (p.dead) ForgetPresent(p);
}

inline void PreparePresent(NearPage& page) {
    static const struct { uint32_t at; BYTE n, bytes[16]; } known[] = {
        {kPersonOff, 16, {0x40, 0x53, 0x48, 0x83, 0xEC, 0x20, 0x48, 0x8B, 0xD9, 0x48, 0x8B, 0x89, 0xE8, 0x04, 0x00, 0x00}},
        {0x1AF471E, 7, {0x83, 0xBB, 0xD8, 0x02, 0x00, 0x00, 0x03}},
        {0x1AF4751, 7, {0x80, 0xBB, 0x70, 0x05, 0x00, 0x00, 0x00}},
        {0x1AF47DE, 4, {0x48, 0x8B, 0x53, 0x48}},
        {kPersonSwitch, 6, {0x40, 0x53, 0x48, 0x83, 0xEC, 0x20}},
        {0x1BCD51C, 6, {0xFF, 0x90, 0x68, 0x02, 0x00, 0x00}},
        {0x1BCD547, 7, {0x41, 0xD0, 0xE8, 0x41, 0xF6, 0xC0, 0x01}},
        {kRouteOpen, 16, {0x48, 0x89, 0x5C, 0x24, 0x08, 0x48, 0x89, 0x74, 0x24, 0x10, 0x57, 0x48, 0x83, 0xEC, 0x20, 0x48}},
        {0x1AF7973, 7, {0x48, 0x8B, 0x81, 0xE8, 0x04, 0x00, 0x00}},
        {0x1AF79A3, 7, {0xC6, 0x81, 0xCA, 0x07, 0x00, 0x00, 0x00}},
        {0x1AF79EC, 4, {0x48, 0x8B, 0x48, 0x30}},
        {0x1AF7A20, 8, {0x40, 0x84, 0xF6, 0x75, 0x45, 0x45, 0x84, 0xF6}},
        {0x1AF7CD0, 7, {0x44, 0x88, 0xA3, 0x70, 0x05, 0x00, 0x00}},
        {0x1AF34B4, 7, {0x0F, 0xB6, 0x93, 0xCA, 0x07, 0x00, 0x00}},
        {0x1BCCB56, 4, {0x83, 0x4B, 0x68, 0x04}},
        {0x1BCCC76, 4, {0x83, 0x63, 0x68, 0xFB}},
    };
    Present& p = g_present;
    p.on = false;
    bool same = g_people.on && g_puppets.on;
    for (const auto& k : known) same = same && !memcmp(g_echo.base + k.at, k.bytes, k.n);
    same = same && Rd<const BYTE*>(g_echo.base, kBanditLowVtable + 0x260) == g_echo.base + kPersonSwitch && Rd<const BYTE*>(g_echo.base, kBanditLowVtable + 0x268) == g_echo.base + kPersonOff;
    p.on = same && p.hook.Prepare(page, g_echo.base + kPersonOff, reinterpret_cast<const void*>(&PersonOffHook), 6) && p.route_hook.Prepare(page, g_echo.base + kRouteOpen, reinterpret_cast<const void*>(&RouteOpenHook), 5);
    static constexpr BYTE mech[16] = {0x40, 0x53, 0x48, 0x83, 0xEC, 0x20, 0x48, 0x8B, 0x81, 0x88, 0x00, 0x00, 0x00, 0x48, 0x8B, 0xD9}, asked[6] = {0xFF, 0x90, 0x60, 0x02, 0x00, 0x00};
    p.mechs = p.on && !memcmp(g_echo.base + kMechOff, mech, sizeof(mech)) && !memcmp(g_echo.base + 0x1BCC68D, asked, sizeof(asked));
    for (const SneakKind& k : kSneakKinds) p.mechs = p.mechs && (!k.stands || Rd<const BYTE*>(g_echo.base, k.vtable + 0x268) == g_echo.base + kMechOff);
    p.mechs = p.mechs && p.mech_hook.Prepare(page, g_echo.base + kMechOff, reinterpret_cast<const void*>(&MechOffHook), 6);
}
inline void ClosePresent() { g_present.hook.Disable(), g_present.route_hook.Disable(), g_present.mech_hook.Disable(), ForgetPresent(g_present), g_present.on = false; }
inline void OpenPresent() {
    if (g_present.on && !(g_want_apart && g_present.hook.Enable() && g_present.route_hook.Enable())) ClosePresent();
    if (g_present.on && g_present.mechs && !g_present.mech_hook.Enable()) g_present.mechs = false;
}
inline void LogPresent() {
    const Present& p = g_present;
    if (!g_log_now || !(g_two_pcs || p.dead)) return;
    g_log_now("people the story puts there%s%s%s%s: the host has %d and leaves out %d | my story says the same for %d, would leave out %d of his, would add %d | put there for him %ld times, left out for him %ld times, of %ld asked",
              p.on ? "" : " (OFF: the game's code differs)", p.dead ? " (OFF AFTER A FAULT)" : "", p.running ? "" : " (my own story counts)", p.mechs ? "" : " (NOT THE MECHS: the game's code differs)", p.told_on, p.told_off, p.same, p.only_there, p.only_here, p.turned_on, p.turned_off, p.asked);
    g_log_now("porters: the host's routes open %d, shut %d | opened for him %ld times, shut for him %ld times | brought out because the other PC has them out %d", p.routes_open, p.routes_shut, p.opened, p.shut, p.sent_out);
}

}
