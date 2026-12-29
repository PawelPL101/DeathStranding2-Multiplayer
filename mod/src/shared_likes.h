#pragma once

namespace ds2likes {

constexpr int kShared = 1024;
struct Given { int number, more; const void *game, *line; };
struct Shared {
    SRWLOCK lock = SRWLOCK_INIT;
    Given given[kShared] = {};
    volatile LONG rows = 0, full = 0;
};
inline Shared g_shared;

inline int Told(const void* game, const void* line, int number) {
    Shared& s = g_shared;
    if (!number || !s.rows) return 0;
    int64_t all = 0;
    AcquireSRWLockShared(&s.lock);
    for (int i = 0; i < s.rows; ++i)
        if (s.given[i].number == number && s.given[i].game == game && (!line || s.given[i].line == line)) all += s.given[i].more;
    ReleaseSRWLockShared(&s.lock);
    return all > 999999999 ? 999999999 : static_cast<int>(all);
}
inline void Tell(const void* game, const void* line, int number, int more) {
    Shared& s = g_shared;
    if (!number) return;
    AcquireSRWLockExclusive(&s.lock);
    int at = 0;
    while (at < s.rows && (s.given[at].number != number || s.given[at].game != game || s.given[at].line != line)) ++at;
    if (at == s.rows && more > 0 && at == kShared) InterlockedIncrement(&s.full);
    else if (more > 0) s.given[at] = {number, more, game, line}, s.rows += at == s.rows;
    else if (at < s.rows) s.given[at] = s.given[s.rows - 1], --s.rows;
    ReleaseSRWLockExclusive(&s.lock);
}
inline void Forget(const void* line) {
    Shared& s = g_shared;
    AcquireSRWLockExclusive(&s.lock);
    for (int i = s.rows; i--;)
        if (s.given[i].line == line) s.given[i] = s.given[s.rows - 1], --s.rows;
    ReleaseSRWLockExclusive(&s.lock);
}

}
namespace ds2coop {

constexpr uint32_t kLikeCopy = 0x1E134C0;
constexpr uint32_t kLikeShows[] = {0x14BD900, 0x16564C3, 0x16565FC, 0x16568FD, 0x1656E7C, 0x16BE640, 0x16BF42A, 0x16C05C4, 0x1705A01, 0x17E6024, 0x17E60ED, 0x17E63D1, 0x17E65B8, 0x17E686A, 0x17E6962, 0x17E6AF2, 0x17E6C29, 0x17F026D};
constexpr uint64_t kLikeShown = 0x4C494B4553ull;

struct LikesShown {
    Detour copy;
    bool on = false;
    volatile LONG dead = 0, with_his = 0;
};
inline LikesShown g_likes_shown;

inline bool LikeWindow(uint32_t back) {
    for (const uint32_t at : kLikeShows)
        if (at == back) return true;
    return false;
}
inline uint8_t LikeCopyHook(void* how, int number, BYTE* out) {
    const uint32_t back = static_cast<uint32_t>(static_cast<BYTE*>(_ReturnAddress()) - g_echo.base);
    LikesShown& s = g_likes_shown;
    void* const shown = reinterpret_cast<void*>(kLikeShown);
    const bool window = how == shown || LikeWindow(back);
    const uint8_t there = reinterpret_cast<uint8_t (*)(void*, int, BYTE*)>(s.copy.call_original)(window ? shown : how, number, out);
    if (!window || !there || s.dead) return there;
    __try {
        if (const int more = ds2likes::Told(Global(kLikes), &g_owners, number)) {
            const int64_t all = int64_t{Rd<int>(out, 8)} + more;
            const int total = all > 999999999 ? 999999999 : static_cast<int>(all);
            memcpy(out + 8, &total, 4), InterlockedIncrement(&s.with_his);
        }
    } __except (FeatureFault(GetExceptionInformation(), &s.dead, "the likes of the others in a window")) {
    }
    return there;
}
inline void PrepareLikesShown(NearPage& page) {
    static const struct { uint32_t at; BYTE n, bytes[16]; } known[] = {
        {0x1E134C0, 16, {0x48, 0x89, 0x5C, 0x24, 0x08, 0x48, 0x89, 0x74, 0x24, 0x10, 0x48, 0x89, 0x7C, 0x24, 0x18, 0x41}},
        {0x1E134D5, 3, {0x48, 0x8B, 0x3D}},
        {0x1E134DC, 5, {0x4D, 0x8B, 0xF0, 0x8B, 0xF2}},
        {0x1E13504, 4, {0x39, 0x37, 0x74, 0x34}},
        {0x1E1354A, 8, {0x8B, 0x07, 0x41, 0x89, 0x06, 0x8B, 0x47, 0x04}},
        {0x1E13571, 3, {0x8B, 0x47, 0x08}},
        {0x1E13578, 4, {0x41, 0x89, 0x46, 0x08}},
        {0x1E13580, 7, {0x8B, 0x47, 0x0C, 0x41, 0x89, 0x46, 0x0C}},
        {0x1E13587, 7, {0x8B, 0x47, 0x10, 0x41, 0x89, 0x46, 0x10}},
    };
    LikesShown& s = g_likes_shown;
    s.on = false;
    for (const auto& k : known)
        if (memcmp(g_echo.base + k.at, k.bytes, k.n)) return;
    for (const uint32_t at : kLikeShows)
        if (g_echo.base[at - 5] != 0xE8 || at + Rd<int>(g_echo.base, at - 4) != kLikeCopy) return;
    s.on = s.copy.Prepare(page, g_echo.base + kLikeCopy, reinterpret_cast<const void*>(&LikeCopyHook), 5);
}
inline void OpenLikesShown() {
    LikesShown& s = g_likes_shown;
    if (s.on && !s.copy.Enable()) s.on = false;
}
inline void LogLikesShown() {
    const LikesShown& s = g_likes_shown;
    g_log_now("likes in the windows%s%s: buildings with likes of the others %ld (no room %ld), shown with them %ld times", s.on ? "" : " (OFF, DIFFERENT CODE)", s.dead ? " (OFF AFTER A FAULT)" : "", ds2likes::g_shared.rows, ds2likes::g_shared.full, s.with_his);
}

}
