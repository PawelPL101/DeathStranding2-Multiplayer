#pragma once

namespace ds2coop {

constexpr uint32_t kButtonList = 0xEDE9E0, kButtonText = 0x15BD470, kButtonKey = 0x1847EC0;
constexpr uint32_t kKeyPicture = 0x1476120, kPictureNow = 0x15B8EA0, kPictureTakes = 0x783E30, kButtonSound = 0x13A9110;
constexpr uint32_t kKeyPictures = 0x623EBF8, kButtonSounds = 0x623EB38, kSoundOrder = 0x3232E00;
constexpr uint32_t kButtonTextTakes = 0xA3940;
constexpr int kButtonRoom = 8, kButtonSlots = 0x16B, kBoardAction = 0x174, kLandSlot = 0x7D52, kNoSound = -1;
constexpr size_t kButtonFirst = 0x28, kButtonBytes = 0xB8;
constexpr BYTE kOwnText = 0xF9, kNoKeys = 9;
constexpr char kLandText[] = "Land DHV Magellan";
constexpr BYTE kLandScans[] = {0x18, 0x16, 0x26, 0x25, 0x24, 0x31, 0x19, 0x15, 0x23, 0x30, 0x22, 0x17, 0x2F, 0x14, 0x32, 0x2D, 0x2C, 0x2E, 0x0B, 0x0A, 0x09, 0x08, 0x07, 0x06};
constexpr int kLandScanCount = static_cast<int>(sizeof(kLandScans));

struct ButtonSound { int id = kNoSound, a = 0, b = 0; uint64_t c = 0; };
struct LandButton {
    Detour list, text, key;
    bool on = false;
    volatile LONG dead = 0;
    volatile LONG64 board_at = 0;
    volatile LONG bare = 0, looked = 0;
    volatile LONG scan = 0, ring = 0, presses = 0;
    volatile LONG64 told = 0;
    LONG pressed = 0;
    bool up = false;
    int at = -1;
    BYTE spare[kButtonBytes] = {};
    BYTE* words = nullptr;
    BYTE* letters[kLandScanCount] = {};
    int state = 0;
    BYTE marked = 0;
    ButtonSound comes, done;
    int shown = 0, gave_way = 0, full = 0, played = 0;
};
inline LandButton g_land_button;

inline bool LandButtonReady() {
    const LandButton& b = g_land_button;
    return b.on && !b.dead && b.board_at && Clock() - b.board_at < g_echo.freq / 2;
}
inline UINT LandMapKey(UINT code, UINT how) {
    using MapFn = UINT(WINAPI*)(UINT, UINT);
    static const HMODULE u = GetModuleHandleW(L"user32.dll");
    static const MapFn map = u ? reinterpret_cast<MapFn>(GetProcAddress(u, "MapVirtualKeyW")) : nullptr;
    return map ? map(code, how) : 0;
}
inline int LandScanAt(int scan) {
    int k = 0;
    while (k < kLandScanCount && kLandScans[k] != scan) ++k;
    return k < kLandScanCount ? k : -1;
}
inline bool LandKeyBare(int k) { return k >= 0 && (g_land_button.bare & 1l << k); }
inline void LandButtonTell(int scan, float ring, int presses, LONG64 now) {
    LandButton& b = g_land_button;
    InterlockedExchange(&b.ring, static_cast<LONG>(ring * 1000.0f)), InterlockedExchange(&b.presses, presses);
    InterlockedExchange64(&b.told, now), InterlockedExchange(&b.scan, scan);
}

inline BYTE* ButtonAt(BYTE* screen, int i) { return screen + kButtonFirst + static_cast<size_t>(i) * kButtonBytes; }
inline bool IsLandButton(const BYTE* e) { return e[0x8C] && Rd<int>(e, 0x10) == kLandSlot; }
inline int ButtonsNow(BYTE* screen) {
    int n = kButtonRoom;
    while (n > 0 && !ButtonAt(screen, n - 1)[0x8C]) --n;
    return n;
}
inline BYTE* ButtonScreen() {
    BYTE* const holder = Global(kFeedHolder);
    return holder ? Rd<BYTE*>(holder, 0x18) : nullptr;
}
inline void TakeLandButtonOut(LandButton& b, BYTE* screen) {
    const int at = b.at;
    b.at = -1;
    if (at < 0 || !IsLandButton(ButtonAt(screen, at))) return;
    const int last = ButtonsNow(screen) - 1;
    memmove(ButtonAt(screen, at), ButtonAt(screen, at + 1), static_cast<size_t>(last - at) * kButtonBytes);
    memcpy(ButtonAt(screen, last), b.spare, sizeof(b.spare));
}

inline ButtonSound ReadButtonSound(const BYTE* p) { return {Rd<int>(p, 0), Rd<int>(p, 4), Rd<int>(p, 8), Rd<uint64_t>(p, 0x10)}; }
inline void LearnFromBoard(LandButton& b, const BYTE* buttons, const BYTE* board) {
    const int state = Rd<int>(board, 0x14);
    b.state = state >= 0 && state <= 2 ? state : 0, b.marked = board[0x8D];
    for (int i = 0; i < kButtonSlots; ++i) {
        const BYTE* const r = buttons + 0x38388 + static_cast<size_t>(i) * kButtonBytes;
        if (Rd<int>(r, 0) != kBoardAction || !r[5]) continue;
        b.comes = ReadButtonSound(r + 0x98), b.done = ReadButtonSound(r + (r[0xA] ? 0x68 : 0x80));
        return;
    }
}
inline void PlayButtonSound(LandButton& b, const ButtonSound& s) {
    BYTE* const sounds = Global(kButtonSounds);
    if (s.id == kNoSound || !s.id || !sounds) return;
    alignas(16) BYTE order[0x60] = {};
    const BYTE* const kind = g_echo.base + kSoundOrder;
    const uint16_t both = 0x101;
    memcpy(order, &kind, 8), memcpy(order + 0x10, &both, 2), memcpy(order + 0x18, &s.id, 4), memcpy(order + 0x1C, &s.a, 4), memcpy(order + 0x20, &s.b, 4), memcpy(order + 0x28, &s.c, 8);
    Call<void>(kButtonSound, sounds, static_cast<BYTE*>(order), s.id), ++b.played;
}
inline void* LandKeyPicture(int scan, BYTE look) {
    BYTE* const all = Global(kKeyPictures);
    BYTE* const pictures = all ? Rd<BYTE*>(all, 0x88) : nullptr;
    if (!pictures || !scan) return nullptr;
    alignas(8) BYTE key[0x18] = {};
    const int keyboard = 2;
    memcpy(key + 4, &keyboard, 4), memcpy(key + 0x14, &scan, 4);
    const BYTE* const found = Call<const BYTE*>(kKeyPicture, pictures, static_cast<const BYTE*>(key), look, 0);
    if (!found) return nullptr;
    void* const wanted = Rd<void*>(found, look * size_t{0x20} + 0x30);
    return wanted ? wanted : Rd<void*>(found, 0x30);
}
}
#include "seat_button.h"
namespace ds2coop {

inline void PutLandButtonIn(LandButton& b, BYTE* buttons, BYTE* screen, LONG64 now) {
    const BYTE* const player = Rd<const BYTE*>(buttons, 0x25068);
    const bool was_up = b.up;
    b.up = false;
    if (Rd<int>(screen, 0x5E8) || !player || !player[0x739D]) return;
    const int n = ButtonsNow(screen);
    int board = 0;
    while (board < n && !(ButtonAt(screen, board)[0x8C] && Rd<int>(ButtonAt(screen, board), 4) == kBoardAction)) ++board;
    const LONG scan = b.scan, presses = b.presses;
    if (board == n) return void((b.gave_way += was_up, b.pressed = presses));
    LearnFromBoard(b, buttons, ButtonAt(screen, board));
    if (!b.looked) {
        LONG bare = 0;
        for (int k = 0; k < kLandScanCount; ++k) if (!LandKeyPicture(kLandScans[k], 0)) bare |= 1l << k;
        InterlockedExchange(&b.bare, bare), InterlockedExchange(&b.looked, 1);
        Event("landing: the game has no picture of these of my keys: %06lX", bare);
    }
    InterlockedExchange64(&b.board_at, now);
    if (!scan || (scan > 0 && LandScanAt(scan) < 0) || now - b.told > g_echo.freq / 2) return void(b.pressed = presses);
    if (n == kButtonRoom) return void((++b.full, b.pressed = presses));
    const BYTE context = ButtonAt(screen, board)[0xC];
    const int at = board;
    BYTE* const e = ButtonAt(screen, at);
    memcpy(b.spare, ButtonAt(screen, n), sizeof(b.spare));
    memmove(ButtonAt(screen, at + 1), e, static_cast<size_t>(n - at) * kButtonBytes), memcpy(e, b.spare, sizeof(b.spare));
    const int none = 0, no_slot = -1, slot = kLandSlot, action = kBoardAction;
    const uint64_t nothing = 0;
    const float ring = static_cast<float>(b.ring) / 1000.0f;
    memcpy(e, &none, 4), memcpy(e + 4, &action, 4), e[8] = kOwnText;
    e[0xC] = context, memcpy(e + 0x10, &slot, 4), memcpy(e + 0x14, &b.state, 4);
    e[0x18] = kNoKeys, memcpy(e + 0x1C, &no_slot, 4), memcpy(e + 0x20, &none, 4);
    memcpy(e + 0xB0, &nothing, 8), memcpy(e + 0x88, &ring, 4), memset(e + 0x8D, 0, 3), e[0x93] = 0;
    e[0x8D] = b.marked;
    if (presses != b.pressed) b.pressed = presses, e[b.marked ? 0x8F : 0x8E] = 1, PlayButtonSound(b, b.done);
    e[0x8C] = 1, b.at = at, b.up = true;
    if (was_up) return;
    PlayButtonSound(b, b.comes);
    if (!b.shown++) Event("landing: the button is in the game's list for the first time: number %d of %d, under the game's own for the ship, key %02lX", at + 1, n + 1, scan);
}

inline void ButtonListHook(BYTE* buttons) {
    LandButton& b = g_land_button;
    SeatButton& seat = g_seat_button;
    Guarded(&seat.dead, "the button for the second seat", [&] { if (BYTE* const screen = ButtonScreen()) TakeSeatButtonOut(seat, screen); });
    Guarded(&b.dead, "the button for the landing", [&] { if (BYTE* const screen = ButtonScreen()) TakeLandButtonOut(b, screen); });
    reinterpret_cast<void (*)(BYTE*)>(b.list.call_original)(buttons);
    Guarded(&b.dead, "the button for the landing", [&] { if (BYTE* const screen = ButtonScreen()) PutLandButtonIn(b, buttons, screen, Clock()); });
    Guarded(&seat.dead, "the button for the second seat", [&] { if (BYTE* const screen = ButtonScreen()) PutSeatButtonIn(seat, buttons, screen, Clock()); });
}
inline BYTE** ButtonTextHook(BYTE* drawn, BYTE** out, int i) {
    LandButton& b = g_land_button;
    BYTE** const text = reinterpret_cast<BYTE** (*)(BYTE*, BYTE**, int)>(b.text.call_original)(drawn, out, i);
    Guarded(&g_seat_button.dead, "the button for the second seat", [&] {
        BYTE* const screen = i >= 0 && i < kButtonRoom ? Rd<BYTE*>(drawn, 8) : nullptr;
        if (screen && IsSeatButton(ButtonAt(screen, i))) Call<void>(kButtonTextTakes, text, SeatButtonLine(g_seat_button));
    });
    Guarded(&b.dead, "the button for the landing", [&] {
        BYTE* const screen = i >= 0 && i < kButtonRoom ? Rd<BYTE*>(drawn, 8) : nullptr;
        if (!screen || !IsLandButton(ButtonAt(screen, i))) return;
        const int k = LandScanAt(b.scan);
        const bool letter = LandKeyBare(k);
        BYTE*& said = letter ? b.letters[k] : b.words;
        if (!said) {
            char line[48] = {};
            const UINT name = letter ? LandMapKey(LandMapKey(kLandScans[k], MAPVK_VSC_TO_VK), MAPVK_VK_TO_CHAR) & 0x7F : 0;
            name > 0x20 ? sprintf_s(line, "[%c] %s", static_cast<char>(name), kLandText) : strcpy_s(line, kLandText);
            BYTE* words = g_echo.base + kNoText;
            Call<void>(kSetText, &words, static_cast<const char*>(line), static_cast<int>(strlen(line)));
            said = words;
        }
        Call<void>(kButtonTextTakes, text, &said);
    });
    return text;
}
inline void ButtonKeyHook(BYTE* icon, BYTE context, int slot, BYTE look) {
    LandButton& b = g_land_button;
    if (slot == kSeatSlot) slot = kGetOnSlot;
    const LONG scan = b.scan;
    if (slot == kLandSlot && scan < 0) slot = -scan;
    if (slot != kLandSlot) return reinterpret_cast<void (*)(BYTE*, BYTE, int, BYTE)>(b.key.call_original)(icon, context, slot, look);
    Guarded(&b.dead, "the button for the landing", [&] {
        BYTE* const place = Rd<BYTE*>(icon, 0x20);
        void* const picture = LandKeyPicture(scan, look);
        if (place && picture && Call<void*>(kPictureNow, place) != picture) Call<void>(kPictureTakes, place, picture);
    });
}

inline void PrepareLandButton(NearPage& page) {
    static const struct { uint32_t at; BYTE n, bytes[16]; } known[] = {
        {0xEDE9E0, 15, {0x40, 0x55, 0x48, 0x8D, 0xAC, 0x24, 0xB0, 0xF9, 0xFE, 0xFF, 0xB8, 0x50, 0x07, 0x01, 0x00}},
        {0xEDEA16, 4, {0x48, 0x8B, 0x40, 0x18}},
        {0xEDEA1E, 7, {0x83, 0xB8, 0xE8, 0x05, 0x00, 0x00, 0x00}},
        {0xEDEA2B, 7, {0x48, 0x8B, 0x91, 0x68, 0x50, 0x02, 0x00}},
        {0xEDEA3D, 7, {0x44, 0x38, 0xAA, 0x9D, 0x73, 0x00, 0x00}},
        {0xEDF0FA, 7, {0x48, 0x69, 0xC0, 0xB8, 0x00, 0x00, 0x00}},
        {0xEDF2CD, 4, {0x41, 0x83, 0xFD, 0x08}},
        {0xEDF4A8, 4, {0x41, 0x89, 0x46, 0x04}},
        {0xEDF549, 16, {0x41, 0xC6, 0x86, 0x8C, 0x00, 0x00, 0x00, 0x01, 0x41, 0xC6, 0x86, 0x93, 0x00, 0x00, 0x00, 0x00}},
        {0xEDF7A0, 7, {0x48, 0x8D, 0x8B, 0x74, 0xFF, 0xFF, 0xFF}},
        {0xEDF7B1, 4, {0x48, 0x89, 0x43, 0xFC}},
        {0xEDF7C0, 7, {0x48, 0x8D, 0x9B, 0xB8, 0x00, 0x00, 0x00}},
        {0xEE0A15, 6, {0x66, 0xC7, 0x45, 0xA0, 0x01, 0x01}},
        {0xEE0A74, 7, {0x89, 0x84, 0x1E, 0x88, 0x83, 0x03, 0x00}},
        {0xEE0B0F, 7, {0x89, 0x84, 0x1E, 0xF0, 0x83, 0x03, 0x00}},
        {0xEE0B49, 7, {0x89, 0x84, 0x1E, 0x08, 0x84, 0x03, 0x00}},
        {0xEE0B83, 7, {0x89, 0x84, 0x1E, 0x20, 0x84, 0x03, 0x00}},
        {0xEE0CD2, 8, {0x44, 0x38, 0xB4, 0x1E, 0x92, 0x83, 0x03, 0x00}},
        {0xF90C95, 6, {0xC7, 0x03, 0x74, 0x01, 0x00, 0x00}},
        {0xFB4C00, 6, {0xC7, 0x03, 0x74, 0x01, 0x00, 0x00}},
        {0x15BC0C2, 9, {0xC5, 0xFA, 0x10, 0x9C, 0x01, 0xB0, 0x00, 0x00, 0x00}},
        {0x15BD470, 16, {0x48, 0x89, 0x5C, 0x24, 0x10, 0x48, 0x89, 0x74, 0x24, 0x18, 0x57, 0x48, 0x83, 0xEC, 0x20, 0x4D}},
        {0x15BD4AD, 5, {0x0F, 0xB6, 0x54, 0x01, 0x30}},
        {0x15BE552, 8, {0xC6, 0x84, 0x02, 0xB6, 0x00, 0x00, 0x00, 0x00}},
        {0x1847EC0, 12, {0x40, 0x53, 0x48, 0x83, 0xEC, 0x30, 0x48, 0x8B, 0xD9, 0x45, 0x8B, 0xD0}},
        {0x1847F0A, 7, {0x48, 0x8B, 0x89, 0x88, 0x00, 0x00, 0x00}},
        {0x1847F2D, 4, {0x4C, 0x8B, 0x43, 0x20}},
        {0x1476120, 16, {0x48, 0x89, 0x5C, 0x24, 0x18, 0x48, 0x89, 0x6C, 0x24, 0x20, 0x56, 0x57, 0x41, 0x57, 0x48, 0x83}},
        {0x14762AB, 8, {0x48, 0x83, 0xC2, 0x14, 0x48, 0x83, 0xC1, 0x20}},
        {0x1475E06, 9, {0x48, 0xC1, 0xE0, 0x05, 0x48, 0x8B, 0x44, 0x08, 0x30}},
        {0x15B8EA0, 7, {0x48, 0x8B, 0x81, 0x00, 0x02, 0x00, 0x00}},
        {0x783E30, 16, {0x40, 0x55, 0x56, 0x41, 0x57, 0x48, 0x83, 0xEC, 0x40, 0x48, 0x8B, 0xEA, 0x45, 0x33, 0xFF, 0x48}},
        {0x13A9110, 16, {0x40, 0x53, 0x57, 0x41, 0x56, 0x48, 0x83, 0xEC, 0x30, 0x41, 0x8B, 0xF8, 0x4C, 0x8B, 0xF2, 0x48}},
        {0xA3940, 16, {0x48, 0x89, 0x5C, 0x24, 0x10, 0x57, 0x48, 0x83, 0xEC, 0x20, 0x48, 0x8B, 0xFA, 0x48, 0x8B, 0xD9}},
        {0xA4100, 16, {0x48, 0x89, 0x6C, 0x24, 0x10, 0x48, 0x89, 0x74, 0x24, 0x18, 0x57, 0x48, 0x83, 0xEC, 0x20, 0x48}},
    };
    bool same = true;
    for (const auto& k : known) same = same && !memcmp(g_echo.base + k.at, k.bytes, k.n);
    LandButton& b = g_land_button;
    b.on = same && b.list.Prepare(page, g_echo.base + kButtonList, reinterpret_cast<const void*>(&ButtonListHook), 10) &&
           b.text.Prepare(page, g_echo.base + kButtonText, reinterpret_cast<const void*>(&ButtonTextHook), 10) &&
           b.key.Prepare(page, g_echo.base + kButtonKey, reinterpret_cast<const void*>(&ButtonKeyHook), 12);
}
inline void OpenLandButton() {
    LandButton& b = g_land_button;
    if (b.on && !(b.key.Enable() && b.text.Enable() && b.list.Enable())) b.on = false, b.list.Disable(), b.text.Disable(), b.key.Disable();
}
inline void LogLandButton() {
    const LandButton& b = g_land_button;
    if (!g_log_now || !g_two_pcs) return;
    g_log_now("second seat's button: %s; shown %d times, steps without room for it %d", !b.on ? "OFF (the game's code differs)" : g_seat_button.dead ? "OFF AFTER A FAULT" : "on", g_seat_button.shown, g_seat_button.full);
    g_log_now("landing button: %s; shown %d times, went with the game's own %d, no room for it %d, Board is %s now, key %02lX (no picture of %06lX), sounds played %d (comes %08X, pressed %08X), look %d %d",
              !b.on ? "OFF (the game's code differs)" : b.dead ? "OFF AFTER A FAULT" : "on", b.shown, b.gave_way, b.full, LandButtonReady() ? "there" : "not there", b.scan, b.bare, b.played, b.comes.id, b.done.id, b.state, b.marked);
}

}
