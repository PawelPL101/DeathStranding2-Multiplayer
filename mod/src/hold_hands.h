#pragma once

namespace ds2coop {

constexpr uint32_t kHoldHands = 0x6EB500, kFreeHands = 0x6EB5F0;
constexpr uint32_t kHoldCamera = 0xE224D0, kCameraHolder = 0x623EA08;
struct HandsHold { uint32_t what = 3; BYTE on = 0; WeakPtr of = {}; };
static_assert(offsetof(HandsHold, on) == 4 && offsetof(HandsHold, of) == 8 && sizeof(HandsHold) == 8 + sizeof(WeakPtr));
struct CourseHands {
    HandsHold hold;
    const char* what = "";
    void* sam = nullptr;
    bool ready = false, camera = false;
    int times = 0, no_steps = 0;
    volatile LONG dead = 0, let_dead = 0;
};
inline CourseHands g_course_hands = {{3}, "while the window is open"};
inline CourseHands g_join_hands = {{7}, "while he comes in"};
inline CourseHands g_menu_hands = {{3}, "while his pause menu is open and the others go on"};
inline void FreeHands(CourseHands& h) {
    if (!h.sam) return;
    h.sam = nullptr;
    if (h.camera) h.camera = false, Call<void>(kHoldCamera, static_cast<BYTE>(0));
    if (h.hold.on) Call<void>(kFreeHands, &h.hold);
}
inline void HoldHands(CourseHands& h, bool on) {
    if (h.sam && (!on || h.dead || h.sam != g_echo.sam_entity)) Guarded(&h.let_dead, "his hands afterwards", [&] { FreeHands(h); });
    if (!on || !h.ready || h.dead || h.sam || !g_echo.sam_entity) return;
    Guarded(&h.dead, "holding his hands", [&] {
        h.sam = g_echo.sam_entity;
        Call<void>(kHoldHands, &h.hold, h.sam);
        const BYTE* const camera = Global(kCameraHolder);
        if (camera && !camera[0x2D]) h.camera = true, Call<void>(kHoldCamera, static_cast<BYTE>(1));
        ++h.times, h.no_steps += !h.hold.on;
        Event("hands: held %s: steps %s, camera %s", h.what, h.hold.on ? "yes" : "NO", h.camera ? "yes" : camera ? "by the game" : "NO");
    });
}
inline void CourseHold(bool on) { HoldHands(g_course_hands, on); }
inline void CourseFree() { FreeHands(g_course_hands), FreeHands(g_join_hands), FreeHands(g_menu_hands); }
inline void MenuHold() {
    LONG held = 0;
    for (const LONG h : g_pauses.held) held += h;
    HoldHands(g_menu_hands, held > 0 && !BrokenOnPurpose(kBreakMenuHold) && (g_echo.s.bits0 & 1ll << 2) && !g_echo.off && !g_echo.on_title && !g_join_hands.sam && !g_course_hands.sam);
}
inline void PrepareHands() {
    static const struct { uint32_t at; BYTE n, bytes[16]; } hands[] = {
        {0x6EB500, 16, {0x40, 0x56, 0x48, 0x83, 0xEC, 0x20, 0x48, 0x8B, 0x02, 0x48, 0x8B, 0xF1, 0x48, 0x8B, 0xCA, 0xFF}},
        {0x6EB51B, 4, {0x80, 0x7E, 0x04, 0x00}},
        {0x6EB594, 16, {0x48, 0x89, 0x34, 0xE8, 0x33, 0xC0, 0x48, 0x8B, 0x6C, 0x24, 0x38, 0x89, 0x83, 0x10, 0x5F, 0x00}},
        {0x6EB5F0, 16, {0x40, 0x53, 0x48, 0x83, 0xEC, 0x20, 0x80, 0x79, 0x04, 0x00, 0x48, 0x8B, 0xD9, 0x0F, 0x84, 0xF2}},
        {0xE224D0, 13, {0x48, 0x89, 0x5C, 0x24, 0x08, 0x57, 0x48, 0x83, 0xEC, 0x20, 0x48, 0x8B, 0x3D}},
        {0xE22502, 4, {0xC6, 0x47, 0x2D, 0x01}},
        {0xE2251B, 4, {0xC6, 0x47, 0x2D, 0x00}},
        {0xE215C0, 4, {0x0F, 0xB6, 0x5B, 0x2D}},
        {0x82210E, 16, {0x80, 0x7A, 0x43, 0x00, 0x0F, 0x44, 0xC1, 0x8B, 0xF0, 0x83, 0xCE, 0x02, 0x80, 0x7A, 0x44, 0x00}},
        {0x6EC550, 9, {0xF6, 0x81, 0x00, 0x5F, 0x00, 0x00, 0x01, 0x74, 0x09}},
        {0x6EC568, 5, {0xD1, 0xE8, 0xA8, 0x01, 0x74}},
    };
    bool same = true;
    for (const auto& k : hands)
        if (memcmp(g_echo.base + k.at, k.bytes, k.n)) same = false, Event("hands: the game's code differs at %X: the flight question holds his whole game, and nothing holds him while he comes in", k.at);
    g_course_hands.ready = g_join_hands.ready = g_menu_hands.ready = same;
}

}
