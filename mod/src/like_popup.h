#pragma once

namespace ds2coop {

constexpr uint32_t kPopupAdd = 0x16364B0, kLikesLeast = 0x623F9A0, kLikesMost = 0x623F9A8;
constexpr int kPopupRoom = 32, kPopupKinds = 13;
constexpr size_t kPopupQueue = 0xA8, kPopupCount = 0x1228;

struct LikePopup {
    int64_t before, more;
    int key, wait, answer;
    uint32_t line;
    BYTE special, plus, second, sixth;
    int spare;
    int64_t of[kPopupKinds];
};
static_assert(sizeof(LikePopup) == 0x90 && offsetof(LikePopup, special) == 0x20 && offsetof(LikePopup, of) == 0x28);
struct Popups {
    bool on = false;
    volatile LONG dead = 0;
    int64_t given = 0;
    int shown = 0, full = 0, no_place = 0;
};
inline Popups g_popup;

inline int64_t PopupTotal(int64_t v) {
    const int64_t least = Rd<int64_t>(g_echo.base, kLikesLeast), most = Rd<int64_t>(g_echo.base, kLikesMost);
    return v < least ? least : v > most ? most : v;
}
inline void ShowPopup(uint32_t line, int amount) {
    Popups& p = g_popup;
    if (!p.on || amount <= 0) return;
    Guarded(&p.dead, "the pop-up for likes", [&] {
        const BYTE *const holder = Global(kFeedHolder), *const likes = Global(kLikes);
        const BYTE* const feed = holder ? Rd<const BYTE*>(holder, 0x10) : nullptr;
        BYTE* const queue = holder ? Rd<BYTE*>(holder, kPopupQueue) : nullptr;
        if (!queue || !likes || !feed || !Rd<const BYTE*>(feed, 0x28)) return void(++p.no_place);
        if (Rd<uint32_t>(queue, kPopupCount) >= kPopupRoom) return void(++p.full);
        const BYTE* const rule = Rd<const BYTE*>(likes, 0x18);
        const int64_t real = Rd<int64_t>(likes, 0x20) + Rd<int64_t>(likes, 0x28);
        LikePopup n = {};
        n.before = PopupTotal(real + p.given), n.more = PopupTotal(real + p.given + amount) - n.before;
        n.key = -1, n.wait = rule ? Rd<int>(rule, 0x38) : 0, n.line = line, n.plus = 1, n.of[0] = n.more;
        Call<void>(kPopupAdd, queue, &n);
        p.given += amount, ++p.shown;
    });
}
inline bool PopupKnown() {
    static const struct { uint32_t at; BYTE n, bytes[16]; } known[] = {
        {0x16364B0, 16, {0x48, 0x89, 0x5C, 0x24, 0x10, 0x48, 0x89, 0x74, 0x24, 0x18, 0x57, 0x48, 0x83, 0xEC, 0x20, 0x48}},
        {0x16364BF, 16, {0x48, 0x63, 0xB1, 0x28, 0x12, 0x00, 0x00, 0x48, 0x8B, 0xDA, 0x48, 0x8B, 0xF9, 0x83, 0xFE, 0x20}},
        {0x163671B, 6, {0xFF, 0x87, 0x28, 0x12, 0x00, 0x00}},
        {0x1E141D5, 7, {0x48, 0x8B, 0x3D, 0xDC, 0xB7, 0x42, 0x04}},
        {0x1E142B8, 8, {0x48, 0x8B, 0x4F, 0x28, 0x48, 0x03, 0x4F, 0x20}},
        {0x1E142C0, 7, {0x48, 0x8B, 0x15, 0xD9, 0xB6, 0x42, 0x04}},
        {0x1E142FD, 5, {0x44, 0x89, 0x6C, 0x24, 0x40}},
        {0x1E14317, 12, {0x48, 0x85, 0xC0, 0x74, 0x09, 0x8B, 0x40, 0x38, 0x89, 0x44, 0x24, 0x44}},
        {0x1E1433C, 5, {0x44, 0x88, 0x64, 0x24, 0x51}},
        {0x1E14351, 14, {0x41, 0x83, 0xFF, 0x02, 0x88, 0x44, 0x24, 0x50, 0x41, 0x8D, 0x47, 0xFA, 0x0F, 0x94}},
        {0x1E14373, 9, {0x3C, 0x0D, 0x73, 0x05, 0x48, 0x89, 0x54, 0xC4, 0x58}},
        {0x1E1437C, 7, {0x48, 0x8B, 0x0D, 0x7D, 0xA9, 0x3C, 0x08}},
        {0x1E14388, 7, {0x48, 0x8B, 0x89, 0xA8, 0x00, 0x00, 0x00}},
        {0x1E14392, 5, {0xE8, 0x19, 0x21, 0x82, 0xFF}},
        {0x1E192BD, 12, {0xC6, 0x85, 0xA8, 0x00, 0x00, 0x00, 0x07, 0xB8, 0x0A, 0x00, 0x00, 0x00}},
        {0x1637555, 14, {0x48, 0x8B, 0x8F, 0xB8, 0x00, 0x00, 0x00, 0x83, 0xB9, 0x28, 0x12, 0x00, 0x00, 0x00}},
    };
    for (const auto& k : known)
        if (memcmp(g_echo.base + k.at, k.bytes, k.n)) return false;
    return true;
}
inline void LogPopup() {
    const Popups& p = g_popup;
    g_log_now("the pop-up for likes he gave me%s%s: shown %d, no room %d, not there %d", p.on ? "" : " (OFF, DIFFERENT CODE)", p.dead ? " (OFF AFTER A FAULT)" : "", p.shown, p.full, p.no_place);
}

}
