#pragma once
#include <winsock.h>

namespace ds2coop {

struct Wire;
struct WireEnd {
    Wire* wire;
    SOCKET s;
    Line* line;
};
struct Sockets {
    decltype(&::WSAStartup) start;
    decltype(&::socket) make;
    decltype(&::bind) bind_to;
    decltype(&::connect) tie;
    decltype(&::getsockname) name;
    decltype(&::send) out;
    decltype(&::recv) in;
    decltype(&::select) wait;
    decltype(&::closesocket) close;
    decltype(&::ioctlsocket) mode;
};
struct Wire {
    Sockets f;
    WireEnd end[2];
    SRWLOCK lock;
    volatile int64_t last_step;
    const char* error;
    HANDLE thread;
    volatile LONG stop, unsent, dead;
};

inline bool AnyNumbers(void* to, ULONG n) {
    HMODULE lib = LoadLibraryExW(L"advapi32.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
    auto get = lib ? reinterpret_cast<BOOLEAN(WINAPI*)(void*, ULONG)>(GetProcAddress(lib, "SystemFunction036")) : nullptr;
    return get && get(to, n);
}
inline void CloseWire(Wire* w) {
    InterlockedExchange(&w->stop, 1);
    if (w->thread) WaitForSingleObject(w->thread, 2000), CloseHandle(w->thread), w->thread = nullptr;
    for (WireEnd& e : w->end)
        if (e.wire && e.s != INVALID_SOCKET) w->f.close(e.s), e.s = INVALID_SOCKET;
}
inline bool OpenWire(Wire* w) {
    HMODULE lib = LoadLibraryExW(L"ws2_32.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
    auto get = [&](auto* to, const char* name) { return (*to = reinterpret_cast<std::remove_reference_t<decltype(*to)>>(lib ? GetProcAddress(lib, name) : nullptr)) != nullptr; };
    Sockets& f = w->f;
    InitializeSRWLock(&w->lock);
    w->stop = 0;
    for (WireEnd& e : w->end) e = {w, INVALID_SOCKET, nullptr};
    if (!get(&f.start, "WSAStartup") || !get(&f.make, "socket") || !get(&f.bind_to, "bind") || !get(&f.tie, "connect") || !get(&f.name, "getsockname") || !get(&f.out, "send") ||
        !get(&f.in, "recv") || !get(&f.wait, "select") || !get(&f.close, "closesocket") || !get(&f.mode, "ioctlsocket"))
        return w->error = "Windows sockets not found", false;
    WSADATA data;
    if (f.start(MAKEWORD(2, 2), &data)) return w->error = "Windows sockets do not start", false;
    sockaddr_in at[2] = {};
    for (int i = 0; i < 2; ++i) {
        at[i].sin_family = AF_INET;
        const BYTE home[4] = {127, 0, 0, 1};
        memcpy(&at[i].sin_addr, home, 4);
        int n = sizeof(at[i]);
        u_long go_on = 1;
        w->end[i].s = f.make(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
        if (w->end[i].s == INVALID_SOCKET || f.bind_to(w->end[i].s, reinterpret_cast<sockaddr*>(&at[i]), n) || f.name(w->end[i].s, reinterpret_cast<sockaddr*>(&at[i]), &n) ||
            f.mode(w->end[i].s, static_cast<long>(FIONBIO), &go_on))
            return w->error = "no port", CloseWire(w), false;
    }
    for (int i = 0; i < 2; ++i)
        if (f.tie(w->end[i].s, reinterpret_cast<sockaddr*>(&at[!i]), sizeof(at[0]))) return w->error = "the two ends could not be tied", CloseWire(w), false;
    return true;
}
inline void WireOut(void* with, const BYTE* packet, int bytes) {
    WireEnd& e = *static_cast<WireEnd*>(with);
    if (e.wire->f.out(e.s, reinterpret_cast<const char*>(packet), bytes, 0) != bytes) InterlockedIncrement(&e.wire->unsent);
}
inline void Drain(Wire* w) {
    BYTE packet[kPacketMost + 1];
    for (WireEnd& e : w->end)
        for (int left = 256; left > 0; --left) {
            const int n = w->f.in(e.s, reinterpret_cast<char*>(packet), sizeof(packet), 0);
            if (n <= 0) break;
            const int64_t now = ToMicro(Now());
            AcquireSRWLockExclusive(&w->lock);
            __try {
                TakePacket(e.line, packet, n, now);
            } __finally {
                ReleaseSRWLockExclusive(&w->lock);
            }
        }
}
inline void StillHere(Wire* w) {
    AcquireSRWLockExclusive(&w->lock);
    __try {
        const int64_t now = ToMicro(Now());
        if (now - w->last_step > kSecond / 5)
            for (WireEnd& e : w->end) KeepLine(e.line, now);
    } __finally {
        ReleaseSRWLockExclusive(&w->lock);
    }
}
inline DWORD WINAPI WireThread(void* with) {
    Wire* w = static_cast<Wire*>(with);
    while (!w->stop) {
        fd_set any;
        any.fd_count = 2, any.fd_array[0] = w->end[0].s, any.fd_array[1] = w->end[1].s;
        timeval most = {0, 50000};
        const int n = w->f.wait(0, &any, nullptr, nullptr, &most);
        if (n < 0) Sleep(50);
        __try {
            if (n > 0) Drain(w);
            StillHere(w);
        } __except (NoteFault(GetExceptionInformation())) {
            InterlockedExchange(&w->dead, 1);
            return 0;
        }
    }
    return 0;
}
inline bool RunWire(Wire* w, Line* first, Line* second) {
    w->end[0].line = first, w->end[1].line = second;
    w->last_step = ToMicro(Now());
    w->thread = CreateThread(nullptr, 0, &WireThread, w, 0, nullptr);
    return w->thread != nullptr;
}
}
