#pragma once
#include <string.h>

namespace ds2bad {
constexpr int kLetters = 8192;
struct Letter { LONG64 due; int(WINAPI* out)(SOCKET, const char*, int, int, const sockaddr*, int); SOCKET s; sockaddr_in to; int bytes; volatile LONG full; char data[1250]; };
inline Letter* g_letter = nullptr;
inline volatile LONG g_wait = 0, g_uneven = 0, g_loss = 0, g_spike = 0, g_every = 0, g_on = 0, g_next = 0, g_sent = 0, g_lost = 0, g_seed = 12345;
inline LONG64 Ms10() { LARGE_INTEGER n, f; QueryPerformanceCounter(&n), QueryPerformanceFrequency(&f); return n.QuadPart * 10000 / f.QuadPart; }
inline unsigned Dice(unsigned most) { const LONG v = InterlockedExchangeAdd(&g_seed, 0x61C88647); unsigned x = static_cast<unsigned>(v); x ^= x << 13, x ^= x >> 17, x ^= x << 5; return most ? x % most : 0; }
inline DWORD WINAPI Post(void*) {
    for (;;) {
        const LONG64 now = Ms10();
        for (int i = 0; i < kLetters; ++i)
            if (Letter& l = g_letter[i]; l.full == 2 && l.due <= now) l.out(l.s, l.data, l.bytes, 0, reinterpret_cast<const sockaddr*>(&l.to), sizeof(l.to)), InterlockedExchange(&l.full, 0), InterlockedIncrement(&g_sent);
        Sleep(1);
    }
}
inline void Set(int wait, int uneven, int loss, int spike, int every) {
    if (!g_letter) g_letter = static_cast<Letter*>(VirtualAlloc(nullptr, sizeof(Letter) * kLetters, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE)), CloseHandle(CreateThread(nullptr, 0, &Post, nullptr, 0, nullptr));
    g_wait = wait, g_uneven = uneven, g_loss = loss, g_spike = spike, g_every = every, g_on = wait || uneven || loss || spike;
}
template <class Out> inline int Send(Out out, SOCKET s, const char* data, int bytes, const sockaddr_in& to) {
    if (!g_on || !g_letter || bytes > static_cast<int>(sizeof(Letter::data))) return out(s, data, bytes, 0, reinterpret_cast<const sockaddr*>(&to), sizeof(to));
    if (static_cast<LONG>(Dice(1000)) < g_loss * 10) return InterlockedIncrement(&g_lost), bytes;
    LONG64 wait = g_wait * 10ll + Dice(g_uneven * 10 + 1);
    if (g_spike && g_every) if (const LONG64 in = Ms10() % (g_every * 10000ll); in < g_spike * 10ll) wait += g_spike * 10ll - in;
    for (int k = 0; k < kLetters; ++k) {
        Letter& l = g_letter[static_cast<unsigned>(InterlockedIncrement(&g_next)) % kLetters];
        if (InterlockedCompareExchange(&l.full, 1, 0)) continue;
        l.due = Ms10() + wait, l.out = out, l.s = s, l.to = to, l.bytes = bytes, memcpy(l.data, data, bytes), InterlockedExchange(&l.full, 2);
        return bytes;
    }
    return bytes;
}
}
