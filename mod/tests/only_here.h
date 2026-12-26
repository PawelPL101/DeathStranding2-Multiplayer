#pragma once
#include <winsock.h>

namespace ds2coop {

constexpr uint16_t kModPort = 41777;
inline decltype(&::bind) g_here_bind;
inline decltype(&::sendto) g_here_out;
inline volatile LONG g_here_moved = 0, g_here_kept = 0;

inline bool IsHere(const void* address) { return *static_cast<const BYTE*>(address) == 127; }
inline int WINAPI BindHere(SOCKET s, const sockaddr* asked, int n) {
    sockaddr_in at = *reinterpret_cast<const sockaddr_in*>(asked);
    const BYTE here[4] = {127, 0, 0, 1};
    if (!IsHere(&at.sin_addr)) memcpy(&at.sin_addr, here, 4), InterlockedIncrement(&g_here_moved);
    return g_here_bind(s, reinterpret_cast<const sockaddr*>(&at), n);
}
inline int WINAPI OutHere(SOCKET s, const char* data, int bytes, int flags, const sockaddr* to, int n) {
    if (!to || !IsHere(&reinterpret_cast<const sockaddr_in*>(to)->sin_addr)) return InterlockedIncrement(&g_here_kept), bytes;
    return g_here_out(s, data, bytes, flags, to, n);
}
void OnlyHere(PairSockets* f) {
    g_here_bind = f->bind_to, g_here_out = f->out;
    f->bind_to = &BindHere, f->out = &OutHere;
}
uint16_t TestPort() {
    HMODULE lib = LoadLibraryExW(L"ws2_32.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
    const auto wake = reinterpret_cast<decltype(&::WSAStartup)>(GetProcAddress(lib, "WSAStartup"));
    const auto make = reinterpret_cast<decltype(&::socket)>(GetProcAddress(lib, "socket"));
    const auto bind_to = reinterpret_cast<decltype(&::bind)>(GetProcAddress(lib, "bind"));
    const auto shut = reinterpret_cast<decltype(&::closesocket)>(GetProcAddress(lib, "closesocket"));
    constexpr int kFirst = 42100, kMany = 6900;
    WSADATA data;
    if (!wake || !make || !bind_to || !shut || wake(MAKEWORD(2, 2), &data)) return kFirst;
    const BYTE here[4] = {127, 0, 0, 1};
    for (int i = 0; i < 200; ++i) {
        const uint16_t port = static_cast<uint16_t>(kFirst + (GetCurrentProcessId() / 4 * 7 + static_cast<DWORD>(i)) % kMany);
        const SOCKET s = make(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
        sockaddr_in at = {};
        at.sin_family = AF_INET, at.sin_port = static_cast<u_short>((port << 8) | (port >> 8)), memcpy(&at.sin_addr, here, 4);
        const bool got = s != INVALID_SOCKET && !bind_to(s, reinterpret_cast<const sockaddr*>(&at), sizeof(at));
        if (s != INVALID_SOCKET) shut(s);
        if (got) return port;
    }
    return kFirst;
}

}
