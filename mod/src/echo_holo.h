#pragma once

namespace ds2coop {

constexpr uint32_t kHoloUpdate = 0x136C240;
constexpr uint32_t kHoloSees = 0x136C2A0;
constexpr uint32_t kHoloSeen = 0x136C2E5;
constexpr uint32_t kHoloLooks = 0x136CD10;
constexpr uint32_t kSamPlace = 0xDA12B0;

struct Holo {
    Patch8 sees, looks;
    bool ready = false;
    volatile LONG dead = 0;
    volatile LONG asked = 0, his = 0, turned = 0, turned_his = 0;
};
inline Holo g_holo;
inline thread_local double t_holo_seen[3], t_holo_look[3];

inline const double* NearerSam(BYTE* holo, double* mine, volatile LONG* his) {
    const double* sam = Call<const double*>(kSamPlace);
    if (!g_places.there || g_echo.off || g_holo.dead || !holo || reinterpret_cast<uintptr_t>(sam) < 0x10000) return sam;
    __try {
        const BYTE* e = Rd<BYTE*>(holo, 0x48);
        HimThere him;
        if (!e || !WhereIsHe(him)) return sam;
        double middle[3];
        memcpy(middle, e + 0xE8, 24);
        if (!(Apart2(him.at, middle) < Apart2(sam, middle))) return sam;
        memcpy(mine, him.at, 24);
        InterlockedIncrement(his);
        return mine;
    } __except (FeatureFault(GetExceptionInformation(), &g_holo.dead, "holograms see him")) {
    }
    return sam;
}
inline const double* HoloSeesHook(BYTE* holo) {
    InterlockedIncrement(&g_holo.asked);
    return NearerSam(holo, t_holo_seen, &g_holo.his);
}
inline const double* HoloLooksHook(BYTE* holo) {
    InterlockedIncrement(&g_holo.turned);
    return NearerSam(holo, t_holo_look, &g_holo.turned_his);
}

inline bool PrepareHolo(NearPage& page) {
    BYTE* b = g_echo.base;
    const BYTE start[] = {0x48, 0x8B, 0xC4, 0x48, 0x89, 0x58, 0x10, 0x48};
    const BYTE list[] = {0x48, 0x8B, 0x05, 0xA3, 0x1C, 0xED, 0x04, 0x4C, 0x8B, 0xE2};
    const BYTE found[] = {0x48, 0x8D, 0xB0, 0x50, 0x06, 0x00, 0x00, 0x48, 0x85, 0xC0, 0x75, 0x05,
                          0xBE, 0xC0, 0x03, 0x00, 0x00, 0x48, 0x8B, 0x5F, 0x48};
    const BYTE turn[] = {0x48, 0x8B, 0x4F, 0x48, 0xC5, 0xFB, 0x10, 0x81, 0xF8, 0x00, 0x00, 0x00};
    const BYTE sam[] = {0x48, 0x8B, 0x0D, 0x89, 0xCC, 0x49, 0x05, 0x48};
    const BYTE sees[8] = {0x48, 0x8B, 0xF9, 0x48, 0x85, 0xC0, 0x74, 0x38}, looks[8] = {0x02, 0x00, 0x00, 0xE8, 0x98, 0x45, 0xA3, 0xFF};
    if (memcmp(b + kHoloUpdate, start, 8) || memcmp(b + kHoloSees - 10, list, sizeof(list)) || memcmp(b + kHoloSeen - 17, found, sizeof(found)) ||
        memcmp(b + kHoloLooks + 8, turn, sizeof(turn)) || memcmp(b + kSamPlace, sam, 8) || memcmp(b + kHoloSees, sees, 8) || memcmp(b + kHoloLooks, looks, 8))
        return true;
    BYTE *one = page.Take(), *two = page.Take();
    if (!one || !two) return false;
    const BYTE first[] = {0x48, 0x83, 0xEC, 0x28,
                          0xFF, 0x15, 0x16, 0x00, 0x00, 0x00,
                          0x48, 0x83, 0xC4, 0x30,
                          0x48, 0x8B, 0xF0,
                          0xFF, 0x25, 0x00, 0x00, 0x00, 0x00};
    memcpy(one, first, sizeof(first));
    const void *seen = b + kHoloSeen, *see = reinterpret_cast<const void*>(&HoloSeesHook), *look = reinterpret_cast<const void*>(&HoloLooksHook);
    memcpy(one + 23, &seen, 8), memcpy(one + 32, &see, 8);
    const BYTE second[] = {0x48, 0x8B, 0xCF, 0xFF, 0x25, 0x00, 0x00, 0x00, 0x00};
    memcpy(two, second, sizeof(second)), memcpy(two + 9, &look, 8);
    const int64_t to_one = one - (b + kHoloSees + 8), to_two = two - (b + kHoloLooks + 8);
    if (to_one != static_cast<int32_t>(to_one) || to_two != static_cast<int32_t>(to_two)) return false;
    const int32_t r1 = static_cast<int32_t>(to_one), r2 = static_cast<int32_t>(to_two);
    BYTE sees_now[8] = {0x48, 0x8B, 0xF9, 0xE8}, looks_now[8] = {0x02, 0x00, 0x00, 0xE8};
    memcpy(sees_now + 4, &r1, 4), memcpy(looks_now + 4, &r2, 4);
    g_holo.ready = g_holo.sees.Prepare(b + kHoloSees, sees, sees_now) && g_holo.looks.Prepare(b + kHoloLooks, looks, looks_now);
    return true;
}
inline bool OpenHolo() { return !g_holo.ready || (g_holo.sees.Enable() && g_holo.looks.Enable()); }
inline void CloseHolo() { g_holo.looks.Disable(), g_holo.sees.Disable(); }

}
