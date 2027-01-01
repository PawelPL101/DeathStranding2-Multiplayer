// Copyright (C) 2026 TrollTaylor and contributors, GPL-3.0. Stranded Together 2.
// Includes code from Stranded Together 2 by TrollTaylor, https://github.com/TrollTaylor/stranded-together-2 (changed for Death Stranding 2: Multiplayer).
#pragma once
#include "hidden.h"

namespace ds2coop {
inline bool HiddenChoose(bool host) {
    if (!g_lan.button) return false;
    g_lan.home_only = false, g_lan.online = false;
    g_lan.wants = host ? PairRole::Host : PairRole::Join, g_lan.nobody = false;
    if (!host) {
        const BYTE here[4] = {127, 0, 0, 1};
        g_lan.pick = {}, g_lan.pick.port = kHomePort, g_lan.pick.fit = 1, g_lan.picked = true;
        memcpy(&g_lan.pick.address, here, 4);
    }
    return true;
}
struct HiddenText {
    char* out;
    int room, n = 0;
    void Put(const char* f, ...) {
        va_list a;
        va_start(a, f);
        const int k = n < room - 1 ? _vsnprintf_s(out + n, static_cast<size_t>(room - n), _TRUNCATE, f, a) : 0;
        va_end(a);
        n = k < 0 ? room - 1 : n + k;
    }
};
inline void HiddenRide(HiddenText& t, const BYTE* v) {
    const double* const at = reinterpret_cast<const double*>(v + 0xE8);
    const BYTE* const driver = Rd<const BYTE*>(v, 0x5B8);
    t.Put("{\"v\":\"%p\",\"type\":%d,\"at\":[%.2f,%.2f,%.2f],\"b8\":\"%p\",\"c0\":\"%p\",\"4e8\":\"%X\",\"4f4\":\"%X\",\"life\":%.0f}", v, Rd<int>(v, 0x490), at[0], at[1], at[2], driver,
          Rd<const BYTE*>(v, 0x5C0), Rd<uint32_t>(v, 0x4E8), Rd<uint32_t>(v, 0x4F4), Rd<float>(v, 0x910));
}
inline int HiddenTell(char* json, int room) {
    HiddenText t{json, room};
    const bool line = g_pair.open && g_pair.wire.line && g_pair.wire.line->state == LineState::Open;
    t.Put("\"state\":\"%s\",\"why\":\"%s\",\"apart\":%.2f,\"off\":%s", line ? "up" : g_pair.open ? "waiting" : "alone", g_pair.why ? g_pair.why : "", g_pair.apart, g_echo.off ? "true" : "false");
    if (const BYTE* const his = g_body.entity) t.Put(",\"his\":[%.2f,%.2f,%.2f]", Rd<double>(his, 0xE8), Rd<double>(his, 0xF0), Rd<double>(his, 0xF8));
    int here = 0;
    for (const RideStand& s : g_his_rides.stand) here += s.state == kRideStands;
    int told = 0;
    for (const RideMine& m : g_my_rides.ride) told += m.row.number != 0;
    t.Put(",\"rides\":{\"told\":%d,\"his_here\":%d,\"dead\":%ld},\"people\":{\"now\":%d,\"bandits\":%d,\"porters\":%d}", told, here, g_rides.dead, g_people.now, g_people.bandits, g_people.porters);
    return t.n;
}
inline void HiddenGear(HiddenText& t) {
    const Frame *const mine = NewestFrame(), *const his = g_items.frames ? &g_items.ring[(g_items.frames - 1) % kFrames] : nullptr;
    const BYTE *const sam = LocalPlayerEntity(), *const room = RoomState();
    const LONG64 now = Now();
    double lift = 0;
    for (const Plate& p : g_doors.plate)
        if (!None(p.who) && fabs(p.moved ? p.off[2] : p.mine[2]) > fabs(lift)) lift = p.moved ? p.off[2] : p.mine[2];
    int drawn = 0;
    for (const Piece& q : g_items.piece) drawn += q.entity && q.drawn;
    t.Put("{\"ok\":true,\"bits\":\"%llX\",\"arriving\":%d,\"stays\":%d,\"room\":%d,\"kind\":%d,\"menu\":%d,\"sent\":%lld,\"sent_items\":%d,\"sent_shown\":%d,\"had\":%lld,\"had_items\":%d,\"live\":%d,\"drawn\":%d,\"made\":%d,\"body\":%d,\"suit\":%d,\"boots\":%d,\"dress\":%d,", g_echo.s.bits0, g_arriving, g_stays,
          room ? Rd<int>(room, 0x60) : -1, SceneKind(), g_echo.s.menu_sam_state, *g_my_framed, mine ? mine->items : -1, g_cargo_look.shown, g_items.frames, his ? his->items : -1, static_cast<int>(g_items.live), drawn, static_cast<int>(g_items.made), g_body.entity != nullptr, g_body.suit != nullptr, g_body.boots_in, g_body.dress_in);
    for (const Plate& p : g_doors.plate)
        if (!None(p.who) && p.moved && p.tells) {
            const PlateTime& n = p.told[(p.tells - 1) % kPlateTimes];
            double raw[3] = {};
            const LONG64 at = DoorsNow().shown;
            PlateAt(p, at, raw);
            t.Put("\"told\":%.3f,\"told_age\":%.2f,\"behind\":%.2f,\"raw\":%.3f,\"tells\":%d,", n.off[2], static_cast<double>(Clock() - n.at) / static_cast<double>(g_echo.freq), at ? static_cast<double>(Clock() - at) / static_cast<double>(g_echo.freq) : -1.0, raw[2], p.tells);
            break;
        }
    t.Put("\"sam\":%.3f,\"his\":%.3f,\"lift\":%.3f,\"age\":%.2f}", sam ? Rd<double>(sam, 0xF8) : 0.0, Rd<double>(g_body.spot, 16), lift, his ? static_cast<double>(now - his->qpc) / static_cast<double>(g_echo.freq) : -1.0);
}
inline void HiddenDoors(HiddenText& t, float metres) {
    const BYTE *const m = Rd<const BYTE*>(g_echo.base, 0x623F9B0), *const sam = LocalPlayerEntity();
    t.Put("{\"ok\":true,\"near\":[");
    bool any = false;
    const BYTE* const* const all = m && sam ? Rd<const BYTE* const*>(m, 0x11D8) : nullptr;
    for (int i = 0, n = all ? Rd<int>(m, 0x11D0) : 0; i < n && i < 4096; ++i) {
        const BYTE* const* const one = all[i] ? Rd<const BYTE* const*>(all[i], 0x30) : nullptr;
        for (int k = 0, had = one ? Rd<int>(all[i], 0x28) : 0; k < had && k < 4096; ++k) {
            const BYTE *const d = one[k], *const e = d ? Rd<const BYTE*>(d, 0x30) : nullptr;
            if (!e || Metres(reinterpret_cast<const double*>(e + 0xE8), reinterpret_cast<const double*>(sam + 0xE8)) > metres) continue;
            t.Put("%s[\"%08x%08x\",\"%p\",%d,%u,\"%08X\",\"%08X\",\"%08X\",%u,%u,%.3f,%.3f,%.3f,%u]", any ? "," : "", Rd<uint32_t>(d, 8), Rd<uint32_t>(d, 12), d, i, Rd<uint32_t>(d, 0xC4), Rd<uint32_t>(d, 0xC8), Rd<uint32_t>(d, 0xCC), Rd<uint32_t>(d, 0xD0),
                  Rd<uint32_t>(d, 0xD4), Rd<uint32_t>(d, 0xD8), Rd<double>(e, 0xE8), Rd<double>(e, 0xF0), Rd<double>(e, 0xF8), static_cast<uint32_t>(Rd<uint64_t>(e, 0x98) >> 9 & 1));
            any = true;
        }
    }
    t.Put("],\"him\":[%.4f,%.4f,%.4f],\"plates\":[", Rd<double>(g_body.spot, 0), Rd<double>(g_body.spot, 8), Rd<double>(g_body.spot, 16));
    any = false;
    for (const Plate& p : g_doors.plate)
        if (!None(p.who)) t.Put("%s[%.4f,%.4f,%.4f,%.4f,%d]", any ? "," : "", Rd<double>(p.home, 0), Rd<double>(p.home, 8), Rd<double>(p.home, 16), p.moved ? p.off[2] : p.mine[2], p.moved ? 1 : 0), any = true;
    t.Put("]}");
}
inline uint8_t HiddenTakes(const RayFilter*, BYTE* const*) { return 1; }
inline void HiddenProbe(HiddenText& t, double x, double y, double high, double low) {
    static const void* const calls[4] = {reinterpret_cast<const void*>(&RayFilterEnd), reinterpret_cast<const void*>(&RayFilterClear), reinterpret_cast<const void*>(&RayFilterOn), reinterpret_cast<const void*>(&HiddenTakes)};
    t.Put("{\"ok\":true,\"hits\":[");
    for (int i = 0; i < 24 && WorldCanAnswer(); ++i) {
        const double ray[6] = {x, y, high, x, y, low};
        alignas(16) RayHit h = {};
        h.body = ~0ull;
        RayFilter f = {calls, kLegLayer, 0xFF, 0, 0, 0, 0, nullptr, kFootTakes, {}, {}, 0};
        if (Call<int>(kCastRay, static_cast<void*>(nullptr), static_cast<const double*>(ray), &h, 1, &f, static_cast<void*>(nullptr), static_cast<uint8_t>(1)) != 1) break;
        t.Put("%s[\"%p\",%u,%.3f,%.2f,\"%llX\",%.4f]", i ? "," : "", h.thing, h.thing ? Rd<uint32_t>(h.thing, 0x50) & 0x7F : 0, h.at[2], h.normal[2], h.body, h.share);
        high = h.at[2] - 0.02;
    }
    t.Put("]}");
}
inline void HiddenPeople(HiddenText& t, float metres) {
    const BYTE *const m = Global(kNpcManager), *const sam = LocalPlayerEntity();
    t.Put("{\"ok\":true,\"owns\":%s,\"elsewhere\":%ld,\"near\":[", OwnsPeople() ? "true" : "false", g_guest_elsewhere);
    bool any = false;
    for (int i = 0, places = m && sam ? Rd<int>(m, 0x1418) : 0; i < places && i < kNpcPlaces && i / 64 < Rd<int>(m, 0x358); ++i) {
        if (!(Rd<uint64_t>(m, 0x360 + static_cast<size_t>(i / 64) * 8) >> (i % 64) & 1)) continue;
        const uint64_t id = Rd<uint64_t>(m, 0x3B0 + static_cast<size_t>(i) * 8);
        BYTE* const body = static_cast<int64_t>(id) > 0 ? Call<BYTE*>(kEntityOfId, nullptr, &id) : nullptr;
        if (!body || (Rd<uint64_t>(body, 0x98) >> 29 & 1)) continue;
        const double* const at = reinterpret_cast<const double*>(body + 0xE8);
        if (Metres(at, reinterpret_cast<const double*>(sam + 0xE8)) > metres) continue;
        const BYTE *const low = PuppetPart(body, kTypeNpcLow), *const bandit = PuppetLow(body);
        const BYTE* const set = bandit && IsBandit(bandit) ? Rd<const BYTE*>(bandit, 0x4E8) : nullptr;
        const Person* const known = PersonOfId(g_people.mine, id);
        const BYTE* const hurt = bandit ? PuppetPart(body, kTypeBanditDamage) : nullptr;
        const Gauge life = hurt ? LifeOf(hurt) : Gauge{}, mind = hurt ? MindOf(hurt) : Gauge{};
        t.Put("%s[\"%llx\",\"%08X\",\"%08X\",%d,%d,%.1f,%.1f,%.1f,%d,%d,%d,%d,%d,\"%p\",%.0f,%.0f]", any ? "," : "", id, low ? Rd<uint32_t>(low, 0x5C) : 0, known ? Short(known->spot) : 0, static_cast<int>(id >> 56),
              set ? static_cast<int>(Rd<uint32_t>(set, 0x40)) : -1, at[0], at[1], at[2], bandit ? IsBandit(bandit) ? Rd<int>(bandit, 0x2D8) : StandsOf(bandit) : -1, static_cast<int>(Rd<uint64_t>(body, 0x98) >> 9 & 1), known ? 1 : 0, OtherOwns(id) ? 1 : 0, Leads(id) ? 1 : 0, bandit, life.there ? life.now : -1, mind.there ? mind.now : -1);
        any = true;
    }
    BYTE* const sam_now = static_cast<BYTE*>(g_echo.sam_entity);
    const BYTE* const arm = sam_now ? MyScanArm(sam_now) : nullptr;
    t.Put("],\"scan\":[%d,%d,%d,%d],\"x\":[", arm ? Rd<int>(arm, 0x120) : -1, g_scanned.scans, g_scanned.found_him, g_scanned.lits);
    t.Put("],\"hurt\":[%d,%d,%d,%d,%d,%d],\"thrown\":%ld,\"flying\":[", static_cast<int>(g_hurt.touched[1] + g_hurt.touched[2] + g_hurt.touched[3] + g_hurt.touched[4] + g_hurt.touched[5]), static_cast<int>(g_hurt.touched[1]), g_hurt.told[1], g_hurt.told[2] + g_hurt.told[3] + g_hurt.told[4] + g_hurt.told[5], g_hurt.given, g_ears.state, g_thrown.enemies);
    bool more = false;
    for (const Flying& f : g_thrown.flying)
        if (f.entity) t.Put("%s[%.1f,%.1f,%.1f]", more ? "," : "", f.at[0], f.at[1], f.at[2]), more = true;
    t.Put("]}");
}
inline bool HiddenCommand(const char* line, char* json, int room) {
    HiddenText t{json, room};
    float metres = 60;
    double at[4] = {};
    if (!strncmp(line, "probe", 5)) return sscanf_s(line + 5, "%lf %lf %lf %lf", &at[0], &at[1], &at[2], &at[3]), HiddenProbe(t, at[0], at[1], at[2], at[3]), true;
    if (!strncmp(line, "groans", 6)) return t.Put("{\"ok\":true,\"known\":%ld,\"far_off\":%d,\"refused\":%d}", g_voices.groans, g_voices.far_off, g_voices.refused), true;
    if (!strncmp(line, "gear", 4)) return HiddenGear(t), true;
    if (!strncmp(line, "doors", 5)) return sscanf_s(line + 5, "%f", &metres), HiddenDoors(t, metres), true;
    if (!strncmp(line, "present ", 8)) return InterlockedExchange(&g_present.dead, line[8] == '0'), t.Put("{\"ok\":true,\"dead\":%ld,\"on\":%d,\"sent\":%d}", g_present.dead, g_present.on ? 1 : 0, g_present.sent_out), true;
    if (!strncmp(line, "links", 5)) {
        t.Put("{\"ok\":true,\"me\":%ld,\"links\":[", g_roster.me);
        for (int i = 1; i <= ds2more::kSeats; ++i) {
            const ds2more::Seat& s = ds2more::g_table.seat[i];
            t.Put("%s{\"seat\":%d,\"part\":%d,\"player\":%d,\"open\":%ld,\"shown\":%ld,\"apart\":%.2f,\"at\":[%.2f,%.2f,%.2f],\"gone\":\"%s\"}", i > 1 ? "," : "", i, static_cast<int>(s.order.part), s.order.player,
                  s.state.open, s.state.shown, s.state.apart, s.state.at[0], s.state.at[1], s.state.at[2], s.state.gone);
        }
        return t.Put("]}"), true;
    }
    if (!strncmp(line, "people", 6)) return sscanf_s(line + 6, "%f", &metres), HiddenPeople(t, metres), true;
    if (!strncmp(line, "rides", 5)) {
        sscanf_s(line + 5, "%f", &metres);
        const BYTE* const m = Global(kRideManager);
        const BYTE* const sam = LocalPlayerEntity();
        t.Put("{\"ok\":true,\"in\":\"%p\",\"near\":[", sam ? Rd<const BYTE*>(sam, 0x80) : nullptr);
        bool any = false;
        for (int i = 0, count = m && sam ? Rd<int>(m, 0x7950) : 0; i < count && i < 114; ++i) {
            const BYTE* const v = Rd<const BYTE*>(m, 0x30 + static_cast<size_t>(i) * 0x110 + 0xA0);
            if (!v || Metres(reinterpret_cast<const double*>(v + 0xE8), reinterpret_cast<const double*>(sam + 0xE8)) > metres) continue;
            t.Put(any ? "," : ""), HiddenRide(t, v), any = true;
        }
        return t.Put("]}"), true;
    }
    if (!strncmp(line, "make ", 5)) {
        RideRow r = {};
        float turn = 0;
        const int said = sscanf_s(line + 5, "%d %lf %lf %lf %f %d", &r.type, &r.place[0], &r.place[1], &r.place[2], &turn, &r.parts);
        const BYTE *const sam = LocalPlayerEntity(), *const set = Global(kRideSettings);
        if (said < 4 || r.type < 1 || !sam || !set) return t.Put("{\"ok\":false,\"error\":\"make <type> <x> <y> <z> [turn] [parts]\"}"), true;
        r.turn[0] = r.turn[4] = cosf(turn), r.turn[1] = sinf(turn), r.turn[3] = -sinf(turn), r.turn[8] = 1;
        r.life = 500, r.whole = 1, r.battery = 1000, r.area = 0xFFFF;
        const BYTE* const co = Global(kAreaCoordinator);
        if (co && Rd<BYTE>(co, 0xA8) && !Rd<int>(co, 0x30)) r.area = Rd<uint16_t>(co, 0x50);
        BYTE* const v = MakeRide(r);
        if (v) PutAt<int>(v, 0x498, 1);
        if (v && r.type == kBoardRide) Call<void>(kBoardCargo, Global(kCargoManager), v);
        return t.Put("{\"ok\":%s,\"v\":\"%p\",\"kinds\":%d,\"area\":%u}", v ? "true" : "false", v, Rd<int>(set, 0x20), r.area), true;
    }
    if (!strncmp(line, "builds", 6)) {
        t.Put("{\"ok\":true,\"his\":[");
        bool any = false;
        for (int i = 0; i < kBuilds; ++i) {
            const Build& e = g_builds.his[i];
            if (g_owners.copy[i].builder != kBuilderHis || !e.number_here) continue;
            const BYTE* const o = Call<BYTE*>(kBuildFind, Global(kBuildings), e.number_here);
            t.Put("%s{\"n\":%d,\"o\":\"%p\",\"stood\":%d,\"lacks\":%d,\"record\":\"", any ? "," : "", e.number_here, o, e.stood, g_owners.copy[i].lacks), any = true;
            for (int k = 0; k < kBuildBytes && k < 128; ++k) t.Put("%02x", e.record[k]);
            t.Put("\"}");
        }
        return t.Put("]}"), true;
    }
    if (!strncmp(line, "unbuild ", 8)) {
        const int number = atoi(line + 8);
        const BYTE* const o = Global(kBuildings) ? Call<BYTE*>(kBuildFind, Global(kBuildings), number) : nullptr;
        if (!o || o[0x30] != 1) return t.Put("{\"ok\":false,\"error\":\"unbuild <number of one of my own>\"}"), true;
        Call<void>(kBuildRemove, number);
        return t.Put("{\"ok\":true}"), true;
    }
    if (!strncmp(line, "build ", 6)) {
        int of = 0, now = 1, area = 100, version = kBuildVersion;
        double place[3] = {};
        BYTE* const m = Global(kBuildings);
        const int said = sscanf_s(line + 6, "%d %lf %lf %lf %d %d", &of, &place[0], &place[1], &place[2], &now, &area);
        BYTE* const like = said >= 4 && m ? Call<BYTE*>(kBuildFind, m, of) : nullptr;
        if (!like || !Rd<void*>(like, 0x38)) return t.Put("{\"ok\":false,\"error\":\"build <number of one that stands> <x> <y> <z> [0 = it stood there before] [area, 100 is the first map]\"}"), true;
        alignas(16) BYTE r[kBuildBytes];
        ReadBuild(like, r);
        const uint64_t none = ~0ull;
        const int number = static_cast<int>(InterlockedExchangeAdd(reinterpret_cast<volatile LONG*>(m + 0xB0), 1)) + static_cast<int>(kFirstNumber);
        r[2] = 1, r[4] = 0x63, r[5] = 0, memcpy(r + 0xC, &number, 4), memcpy(r + 0x10, place, 24), memcpy(r + 6, &area, 2), memset(r + 0x58, 0, 16), memcpy(r + 0x50, &none, 8), memset(r + 0xA0, 0, 4);
        BYTE* const d = Call<BYTE*>(kBuildRead, nullptr, static_cast<BYTE*>(r), nullptr, &version);
        if (!d) return t.Put("{\"ok\":false,\"error\":\"not made\"}"), true;
        if (now) d[0x94] = d[0x95] = 1;
        Call<void>(kBuildEnter, m, d);
        return t.Put("{\"ok\":true,\"n\":%d,\"kind\":%d}", number, r[0]), true;
    }
    return false;
}
}
