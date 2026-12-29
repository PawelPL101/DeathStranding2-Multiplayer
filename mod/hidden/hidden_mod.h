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
inline bool HiddenCommand(const char* line, char* json, int room) {
    HiddenText t{json, room};
    float metres = 60;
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
    return false;
}
}
