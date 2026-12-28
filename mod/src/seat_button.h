#pragma once

namespace ds2coop {

constexpr int kSeatSlot = 0x7D53, kGetOnSlot = 0xA8;
enum SeatSays : LONG { kSaysNothing, kSaysRideAlong, kSaysGetOut };
constexpr const char* kSeatLines[] = {"Ride Along", "Get Out"};

struct SeatButton {
    volatile LONG dead = 0;
    volatile LONG says = 0, presses = 0;
    volatile LONG64 told = 0;
    LONG pressed = 0;
    int at = -1;
    bool up = false;
    BYTE spare[kButtonBytes] = {};
    BYTE* line[ARRAYSIZE(kSeatLines)] = {};
    int shown = 0, full = 0;
};
inline SeatButton g_seat_button;

inline void SeatButtonTell(LONG says, LONG presses, LONG64 now) {
    SeatButton& b = g_seat_button;
    InterlockedExchange(&b.presses, presses), InterlockedExchange64(&b.told, now), InterlockedExchange(&b.says, says);
}
inline bool IsSeatButton(const BYTE* e) { return e[0x8C] && Rd<int>(e, 0x10) == kSeatSlot; }
inline void TakeSeatButtonOut(SeatButton& b, BYTE* screen) {
    const int at = b.at;
    b.at = -1;
    if (at >= 0 && IsSeatButton(ButtonAt(screen, at))) memcpy(ButtonAt(screen, at), b.spare, sizeof(b.spare));
}
inline void PutSeatButtonIn(SeatButton& b, const BYTE* buttons, BYTE* screen, LONG64 now) {
    const BYTE* const player = Rd<const BYTE*>(buttons, 0x25068);
    const bool was_up = b.up;
    const LONG says = b.says, presses = b.presses;
    b.up = false;
    if (Rd<int>(screen, 0x5E8) || !player || !player[0x739D]) return;
    if (says <= kSaysNothing || says > static_cast<LONG>(ARRAYSIZE(kSeatLines)) || now - b.told > g_echo.freq / 2) return void(b.pressed = presses);
    const int n = ButtonsNow(screen);
    if (n == kButtonRoom) return void((++b.full, b.pressed = presses));
    const BYTE* const keys = Rd<const BYTE*>(player, 0x5B40);
    const BYTE context = keys ? keys[5] : kNoKeys;
    if (context == kNoKeys) return;
    BYTE* const e = ButtonAt(screen, n);
    memcpy(b.spare, e, sizeof(b.spare));
    const int none = 0, no_slot = -1, slot = kSeatSlot, action = kBoardAction;
    const uint64_t nothing = 0;
    memcpy(e, &none, 4), memcpy(e + 4, &action, 4), e[8] = kOwnText;
    e[0xC] = context, memcpy(e + 0x10, &slot, 4), memcpy(e + 0x14, &none, 4);
    e[0x18] = kNoKeys, memcpy(e + 0x1C, &no_slot, 4), memcpy(e + 0x20, &none, 4);
    memcpy(e + 0xB0, &nothing, 8), memcpy(e + 0x88, &none, 4), memset(e + 0x8D, 0, 3), e[0x93] = 0;
    if (presses != b.pressed) b.pressed = presses, e[0x8E] = 1;
    e[0x8C] = 1, b.at = n, b.up = true;
    if (was_up) return;
    if (!b.shown++) Event("second seat: its button is in the game's list for the first time: number %d", n + 1);
}
inline BYTE** SeatButtonLine(SeatButton& b) {
    const LONG says = b.says;
    const int i = says == kSaysGetOut ? 1 : 0;
    if (!b.line[i]) {
        BYTE* words = g_echo.base + kNoText;
        Call<void>(kSetText, &words, kSeatLines[i], static_cast<int>(strlen(kSeatLines[i])));
        b.line[i] = words;
    }
    return &b.line[i];
}

}
