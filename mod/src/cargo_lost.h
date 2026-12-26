#pragma once

namespace ds2coop {

constexpr uint32_t kLostSystem = 0x63C0060, kLostData = 0x623F988;
constexpr uint32_t kLostStep = 0x1DF2E20;
constexpr uint32_t kLostOf = 0x1DF1B40;
constexpr int kLostRecord = 0x28, kLostRows = 40, kLostNames = 256, kLostTold = 64, kLostSeen = 512;
constexpr double kLostNear = 150, kLostFar = 200;

struct LostRecord {
    uint32_t uid;
    bool may, fresh;
    uint64_t id;
    bool sure;
};
struct LostSeen {
    LedgerEntry* e;
    uint32_t uid;
    double far2;
};
struct Aside {
    uint32_t uid;
    BYTE stage;
    bool rests;
    uint64_t id;
    double place[3];
    float turn[9];
    uint16_t area;
    uint32_t marks;
    LONG64 at;
};
struct LostName {
    uint32_t uid;
    bool by_me;
    LONG64 looked;
};
struct Lost {
    Aside aside[kAsides] = {};
    LostName taken[kLostNames] = {};
    int takens = 0, look = 0;
    bool on = false, was_on = false;
    uint32_t tell[kLostTold] = {};
    int tells = 0;
    LONG64 looked = 0;
    LostSeen seen[kLostSeen] = {};
    int seens = 0;
    SRWLOCK lock = SRWLOCK_INIT;
    uint32_t block[kParkDrops + kAsides + kLostNames] = {};
    int blocks = 0;
    uint32_t rest[kParkDrops + kAsides + kLostNames] = {};
    volatile LONG blocked = 0;
    int now = 0, now_aside = 0;
    LONG told = 0, full = 0, kinds = 0, busy = 0, mine_first = 0, put_away = 0, back = 0, no_park = 0, category = 0, touched = 0, no_name = 0, most = 0, marked = 0, stepping = 0, unsure = 0, menu = 0;
};
struct LostHook {
    Detour step;
    bool on = false, no_room = false;
    volatile LONG dead = 0;
    volatile LONG running = 0;
};
inline LostHook g_lost_hook;

template <class F> inline bool WithLost(BYTE* sys, F f) {
    auto *const step = reinterpret_cast<SRWLOCK*>(sys + 0x178), *const links = reinterpret_cast<SRWLOCK*>(sys + 0x170);
    if (!TryAcquireSRWLockShared(step)) return false;
    const bool both = TryAcquireSRWLockShared(links);
    __try {
        if (both) f();
    } __finally {
        if (both) ReleaseSRWLockShared(links);
        ReleaseSRWLockShared(step);
    }
    return both;
}
inline bool LostLink(const BYTE* r, uint64_t* id) {
    __try {
        const BYTE* const link = Rd<const BYTE*>(r, 0);
        const uint64_t was = link ? Rd<uint64_t>(link, 0x20) : ~0ull;
        MemoryBarrier();
        return *id = was, Rd<const BYTE*>(r, 0) == link;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}
inline LostRecord ReadLost(const BYTE* r) {
    LostRecord l = {Rd<uint32_t>(r, 0xC), false, (Rd<uint16_t>(r, 0x16) & 8) != 0, ~0ull, false};
    const BYTE *const data = Global(kLostData), *const d = data ? Rd<const BYTE*>(data, Rd<uint16_t>(r, 0x10) * size_t{8}) : nullptr;
    l.may = l.uid && l.uid != ~0u && d && d[0x64] && !d[0x65] && !d[0x67];
    l.sure = LostLink(r, &l.id);
    return l;
}
inline const BYTE* LostRecordOf(BYTE* sys, uint64_t id) { return Call<const BYTE*>(kLostOf, sys, &id); }
inline const BYTE* LostRecordNamed(const BYTE* sys, uint32_t uid) {
    const BYTE* const first = Rd<const BYTE*>(sys, 0x70);
    for (int i = 0, n = first ? Rd<int>(sys, 0x68) : 0; i < n; ++i)
        if (Rd<uint32_t>(first + static_cast<size_t>(i) * kLostRecord, 0xC) == uid) return first + static_cast<size_t>(i) * kLostRecord;
    return nullptr;
}
inline bool LostRests(Lost& l, uint32_t uid) {
    bool rests = false;
    AcquireSRWLockShared(&l.lock);
    for (int i = 0; i < l.blocks && !rests; ++i) rests = l.block[i] == uid;
    ReleaseSRWLockShared(&l.lock);
    if (rests) InterlockedIncrement(&l.blocked);
    return rests;
}
inline Lost& LostHere();
inline bool LostMenu() { const BYTE* const m = Global(kMenuData); return m && m[0xC7250]; }
inline void LostStepHook(BYTE* sys, int index) {
    bool rests = false;
    InterlockedIncrement(&g_lost_hook.running);
    if (!g_lost_hook.dead) {
        __try {
            rests = LostHere().blocks && LostRests(LostHere(), Rd<uint32_t>(Rd<const BYTE*>(sys, 0x70), static_cast<size_t>(index) * kLostRecord + 0xC));
        } __except (FeatureFault(GetExceptionInformation(), &g_lost_hook.dead, "lost cargo")) {
        }
    }
    if (!rests) reinterpret_cast<void (*)(BYTE*, int)>(g_lost_hook.step.call_original)(sys, index);
    InterlockedDecrement(&g_lost_hook.running);
}
inline void PrepareLost(NearPage& page) {
    static const struct { uint32_t at; BYTE n, bytes[16]; } known[] = {
        {kLostStep, 14, {0x4C, 0x8B, 0xDC, 0x56, 0x57, 0x41, 0x56, 0x48, 0x81, 0xEC, 0x40, 0x01, 0x00, 0x00}},
        {0x1DF2E3F, 9, {0x48, 0x8B, 0x41, 0x70, 0x0F, 0xB7, 0x4C, 0xD0, 0x16}},
        {0x1DF2D84, 15, {0x49, 0x8B, 0xCE, 0x48, 0x8B, 0x14, 0x06, 0x8B, 0x52, 0x10, 0xE8, 0x8D, 0x00, 0x00, 0x00}},
        {0x1DF3130, 9, {0xB9, 0xF7, 0xFF, 0x00, 0x00, 0x66, 0x21, 0x4F, 0x16}},
        {kLostOf, 16, {0x48, 0x89, 0x5C, 0x24, 0x08, 0x57, 0x48, 0x83, 0xEC, 0x20, 0x48, 0x8B, 0xF9, 0x48, 0x81, 0xC1}},
        {0x1DF1B4D, 7, {0x48, 0x81, 0xC1, 0x90, 0x11, 0x00, 0x00}},
        {0x1DF0A06, 9, {0x8B, 0x41, 0x48, 0x89, 0x45, 0xAF, 0x89, 0x45, 0xB3}},
        {0x1DF09D4, 3, {0x8B, 0x77, 0x68}},
        {0x1DF6476, 4, {0x48, 0x8B, 0x1C, 0xC8}},
        {0x1DF6491, 11, {0x41, 0x0F, 0xB6, 0x44, 0xEE, 0x16, 0xC0, 0xE8, 0x03, 0xA8, 0x01}},
        {0x1DF64B3, 3, {0x38, 0x43, 0x67}}, {0x1DF64BC, 3, {0x38, 0x43, 0x65}}, {0x1DF669B, 4, {0x80, 0x7A, 0x64, 0x00}},
        {0x1DF64C5, 4, {0x49, 0x8B, 0x1C, 0xEE}}, {0x1DF64D2, 4, {0x48, 0x8B, 0x5B, 0x20}},
        {0x1DF15A4, 7, {0x48, 0x8D, 0xB1, 0x78, 0x01, 0x00, 0x00}}, {0x1DF7362, 7, {0x4C, 0x8D, 0xAD, 0x70, 0x01, 0x00, 0x00}},
        {0x119420F, 14, {0x48, 0x8B, 0x05, 0x2A, 0xA8, 0x0A, 0x05, 0x80, 0xB8, 0x50, 0x72, 0x0C, 0x00, 0x00}},
    };
    LostHook& h = g_lost_hook;
    bool same = true;
    for (const auto& k : known) same = same && !memcmp(g_echo.base + k.at, k.bytes, k.n);
    h.on = same && h.step.Prepare(page, g_echo.base + kLostStep, reinterpret_cast<const void*>(&LostStepHook), 7);
}
inline void OpenLost() {
    if (g_lost_hook.on && !g_lost_hook.step.Enable()) g_lost_hook.on = LostHere().on = false, g_lost_hook.no_room = true;
}

}
