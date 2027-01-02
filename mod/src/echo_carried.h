#pragma once

namespace ds2coop {

constexpr uint32_t kSoldierEvent = 0x19DBA80, kMakeName = 0xB86A0, kEntityNamed = 0x178320, kTypeMechSoldier = 0x4450600;
constexpr uint32_t kSoldierKind = kSneakType << 8 | 33, kDroneKind = kSneakType << 8 | 35, kDogKind = kSneakType << 8 | 36;
struct CarriedSide { uint32_t hangs, sort, made, event, settings[2]; };
constexpr CarriedSide kCarriedSides[] = {{0x268, 0x270, 0x290, 0x3B8, {0x148, 0x178}}, {0x278, 0x280, 0x2B0, 0x3C0, {0x150, 0x180}}};
struct OffBack {
    Id name, soldier;
    LONG64 asked, gone, hit_at;
    int asks, hits;
    bool made;
};
struct Carried {
    OffBack list[32] = {};
    int next = 0, made = 0, bare = 0, would_not = 0, left_over = 0, unknown = 0;
    LONG64 looked = 0;
    volatile LONG dead = 0;
    bool on = false;
};
inline Carried g_carried;

inline OffBack& OffBackOf(Carried& c, const Id& name) {
    for (OffBack& l : c.list)
        if (l.name == name) return l;
    OffBack& l = c.list[c.next++ & 31];
    return l = {}, l.name = name, l;
}
inline bool NamedHere(const Id& name) { return Call<void*>(kEntityNamed, static_cast<void*>(nullptr), &name) != nullptr; }
inline int LetsGo(Carried& c, BYTE* body, const Id& name) {
    BYTE* const part = PuppetPart(body, kTypeMechSoldier);
    const BYTE* const set = part ? Rd<const BYTE*>(part, 0x30) : nullptr;
    if (!set) return 0;
    for (const CarriedSide& side : kCarriedSides)
        for (int sort = 1; sort <= 2; ++sort) {
            const BYTE* const settings = Rd<const BYTE*>(set, side.settings[sort - 1]);
            if (!settings) continue;
            Id made = {};
            Call<void*>(kMakeName, &made, static_cast<const void*>(body + 0x288), static_cast<const void*>(settings + 0x10));
            if (!(made == name)) continue;
            const void* const event[4] = {nullptr, nullptr, Rd<const void*>(set, side.event), nullptr};
            if (!event[2] || part[side.sort] != sort || !Rd<void*>(part, side.hangs) || Rd<void*>(part, side.made)) return ++c.bare, -1;
            Call<void>(kSoldierEvent, static_cast<void*>(part), static_cast<const void*>(event));
            return NamedHere(name) ? (++c.made, 1) : (++c.would_not, -1);
        }
    return 0;
}
inline void CarriedStep(Carried& c, const Puppets& u, const People& people, LONG64 now) {
    if (now - c.looked < g_echo.freq / 4) return;
    c.looked = now, c.unknown = 0;
    for (int k = 0; k < kPeople; ++k) {
        const Person& there = people.his[k];
        const Puppet& told = u.his[k];
        if (there.state != 2 || told.state != 2 || told.name != there.name || told.life != kPuppetUp || (there.kind != kDogKind && there.kind != kDroneKind) || None(there.spot)) continue;
        if (NamedHere(there.spot)) continue;
        bool mine = false;
        for (const Person& p : people.mine) mine = mine || SamePerson(there, p);
        if (mine) continue;
        ++c.unknown;
        OffBack& l = OffBackOf(c, there.spot);
        if (l.asks >= 3 || (l.asked && now - l.asked < g_echo.freq * 3)) continue;
        for (const Person& p : people.mine) {
            if (p.state != 2 || p.kind != kSoldierKind || p.area != there.area) continue;
            BYTE* const body = PuppetBody(p.id);
            if (!body || Rd<uint64_t>(body, 0x98) >> 9 & 1) continue;
            const int did = LetsGo(c, body, there.spot);
            if (!did) continue;
            l.asked = now, ++l.asks, l.soldier = p.spot, l.made = l.made || did > 0;
            break;
        }
        if (l.made) return;
    }
    for (OffBack& l : c.list) {
        if (!l.made) continue;
        const Person *mine = nullptr, *his = nullptr, *soldier = nullptr;
        for (int k = 0; k < kPeople; ++k) {
            if (people.mine[k].state == 2 && people.mine[k].spot == l.name) mine = &people.mine[k];
            if (people.his[k].state == 2 && people.his[k].spot == l.name) his = &people.his[k];
            if (people.his[k].state == 2 && people.his[k].spot == l.soldier) soldier = &people.his[k];
        }
        if (!mine || his || !soldier) { l.gone = 0; continue; }
        if (!l.gone) l.gone = now;
        if (now - l.gone < g_echo.freq * 5 || l.hits >= 3 || (l.hit_at && now - l.hit_at < g_echo.freq * 3)) continue;
        BYTE *const body = PuppetBody(mine->id), *const low = body ? PuppetLow(body) : nullptr;
        if (!low || StandsOf(low) == 3 || Rd<uint64_t>(body, 0x98) >> 9 & 1) continue;
        l.hit_at = now, ++l.hits, c.left_over += HitPuppet(body, now);
    }
}
inline void CarriedStep(bool world) {
    Carried& c = g_carried;
    if (!c.on || BrokenOnPurpose(kBreakReinforce)) return;
    const SkyIn line = SkyInNow(world && g_echo.sam_model);
    if (!g_two_pcs || !line.open || !line.world || c.dead || g_puppets.dead || g_people.dead || g_guest_elsewhere || !g_echo.sam_entity || g_echo.s.bits0 & kLeaveBits || g_leave.phase != LeavePhase::Idle) return;
    Guarded(&c.dead, "what a soldier takes off his back", [&] { CarriedStep(c, g_puppets, g_people, Clock()); });
}
inline void PrepareCarried() {
    static const struct { uint32_t at; BYTE n, bytes[16]; } known[] = {
        {kSoldierEvent, 16, {0x40, 0x57, 0x48, 0x81, 0xEC, 0xD0, 0x01, 0x00, 0x00, 0x48, 0x8B, 0x05, 0x70, 0xDD, 0xFD, 0x01}},
        {kMakeName, 16, {0x48, 0x89, 0x5C, 0x24, 0x20, 0x55, 0x48, 0x8D, 0x6C, 0x24, 0xA9, 0x48, 0x81, 0xEC, 0xB0, 0x00}},
        {kEntityNamed, 15, {0x48, 0x89, 0x5C, 0x24, 0x08, 0x48, 0x89, 0x74, 0x24, 0x10, 0x57, 0x48, 0x83, 0xEC, 0x20}},
        {0x19DBC53, 7, {0x48, 0x3B, 0x88, 0xB8, 0x03, 0x00, 0x00}},
        {0x19DC8D6, 7, {0x48, 0x3B, 0x88, 0xC0, 0x03, 0x00, 0x00}},
        {0x19DBFEE, 7, {0x0F, 0xB6, 0x87, 0x70, 0x02, 0x00, 0x00}},
        {0x19DCC4D, 7, {0x0F, 0xB6, 0x87, 0x80, 0x02, 0x00, 0x00}},
        {0x19DC031, 7, {0x4C, 0x8B, 0x80, 0x48, 0x01, 0x00, 0x00}},
        {0x19DC661, 7, {0x4C, 0x8B, 0x80, 0x78, 0x01, 0x00, 0x00}},
        {0x19DCC90, 7, {0x4C, 0x8B, 0x80, 0x50, 0x01, 0x00, 0x00}},
        {0x19DCE05, 7, {0x4C, 0x8B, 0x80, 0x80, 0x01, 0x00, 0x00}},
        {0x19DC293, 8, {0xE8, 0x88, 0xC0, 0x79, 0xFE, 0x48, 0x85, 0xC0}},
    };
    bool same = g_people.on && g_puppets.on;
    for (const auto& k : known) same = same && !memcmp(g_echo.base + k.at, k.bytes, k.n);
    g_carried.on = same;
}
inline void LogCarried() {
    const Carried& c = g_carried;
    if (!g_log_now || !(g_two_pcs || c.dead)) return;
    g_log_now("dogs and drones off a soldier's back%s%s: he has %d that I do not have | let go here too %d, nothing hung there any more %d, the game would not %d | broken here because he has it no more %d",
              c.on ? "" : " (OFF: the game's code differs)", c.dead ? " (OFF AFTER A FAULT)" : "", c.unknown, c.made, c.bare, c.would_not, c.left_over);
}

}
