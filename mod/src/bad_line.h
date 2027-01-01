#pragma once
#include <iphlpapi.h>
#include <icmpapi.h>

namespace ds2coop {

constexpr int kBadWindow = 60, kBadEnds = 36, kBadToo = 20;
constexpr int kBadLoss = 12;
constexpr int64_t kBadTrip = 700000, kBadSpike = 250000, kBadSilence = kSecond, kBadGrace = 20 * kSecond;
constexpr uint32_t kSayKicked = 1, kSayYours = 2, kSayMine = 3, kSayMyRouter = 4;

struct SecondOfLine { bool open, loads; int loss, his_loss; int64_t trip, best, worst, silent, open_for; };
inline bool BadSecond(const SecondOfLine& s) {
    return s.silent > kBadSilence || s.loss >= kBadLoss || s.his_loss >= kBadLoss || s.trip > kBadTrip || (s.best && s.worst > s.best + kBadSpike);
}
struct BadLine {
    uint64_t bits = 0;
    int64_t at = 0;
    int now = 0, most = 0, ended = 0;
    volatile LONG dead = 0;
};
inline int BadOf(uint64_t bits) { return __popcnt(static_cast<unsigned>(bits)) + __popcnt(static_cast<unsigned>(bits >> 32)); }
inline void CountSecond(BadLine& b, const SecondOfLine& s) {
    if (!s.open || s.loads || s.open_for < kBadGrace) return;
    b.bits = (b.bits << 1 | (BadSecond(s) ? 1u : 0u)) & ((1ull << kBadWindow) - 1);
    b.now = BadOf(b.bits), b.most = b.now > b.most ? b.now : b.most;
}
enum class Whose { Nobody, His, Mine };
inline Whose WhoseLine(int bad, int others, int others_bad, int my_router, int his_router) {
    if (bad < kBadEnds) return Whose::Nobody;
    if (others) return others_bad == others ? Whose::Mine : Whose::His;
    return my_router < 0 && his_router >= 0 ? Whose::Mine : Whose::His;
}

struct RouterLook { int asked = 0, slow = 0, never = 0; uint32_t bits = 0; };
inline int RouterSays(const RouterLook& r) { return r.asked < 20 || r.never ? 0 : BadOf(r.bits) >= 5 ? -1 : 1; }
inline void RouterAnswer(RouterLook& r, bool good, bool ever) { ++r.asked, r.never = !ever, r.bits = r.bits << 1 | (good ? 0u : 1u); }
inline DWORD WINAPI RouterThread(void*) {
    using namespace ds2more;
    static bool ever = false;
    RouterLook look;
    __try {
        const HMODULE ip = LoadLibraryExW(L"iphlpapi.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
        const auto route = ip ? reinterpret_cast<decltype(&::GetBestRoute)>(GetProcAddress(ip, "GetBestRoute")) : nullptr;
        const auto make = ip ? reinterpret_cast<decltype(&::IcmpCreateFile)>(GetProcAddress(ip, "IcmpCreateFile")) : nullptr;
        const auto ask = ip ? reinterpret_cast<decltype(&::IcmpSendEcho)>(GetProcAddress(ip, "IcmpSendEcho")) : nullptr;
        const auto shut = ip ? reinterpret_cast<decltype(&::IcmpCloseHandle)>(GetProcAddress(ip, "IcmpCloseHandle")) : nullptr;
        MIB_IPFORWARDROW way = {};
        const HANDLE h = route && make && ask && shut && route(0x08080808, 0, &way) == NO_ERROR && way.dwForwardNextHop ? make() : INVALID_HANDLE_VALUE;
        while (h != INVALID_HANDLE_VALUE && static_cast<LONG>(GetTickCount() - static_cast<DWORD>(g_router_wanted)) < 10000) {
            char what[8] = "ds2coop";
            BYTE back[sizeof(ICMP_ECHO_REPLY) + 64] = {};
            const bool good = ask(h, way.dwForwardNextHop, what, sizeof(what), nullptr, back, sizeof(back), 400) && reinterpret_cast<ICMP_ECHO_REPLY*>(back)->Status == IP_SUCCESS;
            const bool quick = good && reinterpret_cast<ICMP_ECHO_REPLY*>(back)->RoundTripTime <= 100;
            ever |= good, RouterAnswer(look, quick, ever);
            InterlockedExchange(&g_router_says, RouterSays(look));
            Sleep(500);
        }
        if (h != INVALID_HANDLE_VALUE) shut(h);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
    }
    InterlockedExchange(&g_router_says, 0), InterlockedExchange(&g_router_runs, 0);
    return 0;
}
inline void AskRouter() {
    InterlockedExchange(&ds2more::g_router_wanted, static_cast<LONG>(GetTickCount()));
    if (InterlockedCompareExchange(&ds2more::g_router_runs, 1, 0)) return;
    if (const HANDLE t = CreateThread(nullptr, 0, &RouterThread, nullptr, 0, nullptr)) CloseHandle(t);
    else InterlockedExchange(&ds2more::g_router_runs, 0);
}

inline BadLine g_bad_line;
inline int LineWasBad() { return g_bad_line.now; }
inline void BadLineStep(BadLine& b, bool open, int64_t now) {
    if (now - b.at < kSecond) return;
    b.at = now;
    SecondOfLine s = {};
    AcquireSRWLockShared(&g_pair.wire.lock);
    if (Line* const l = g_net.play; l && open) {
        s = {l->state == LineState::Open, ((l->my_word | l->his_word) & kWordNoSteps) != 0, l->loss, l->his_loss, l->trip, 0, l->worst_trip, now - l->last_in, now - l->opened};
        for (const auto& one : l->bucket)
            if (one.when && now - one.when < kBuckets * kSecond / 2 && (!s.best || one.trip < s.best)) s.best = one.trip;
        l->worst_trip = 0;
    }
    ReleaseSRWLockShared(&g_pair.wire.lock);
    if (!open) return;
    const int was = b.now;
    CountSecond(b, s);
    if (b.now >= kBadToo / 2) AskRouter();
    if (was < kBadToo && b.now >= kBadToo) Event("line: BAD for %d of the last %d seconds (loss %d%%, his %d%%, there and back %.0f ms, at worst %.0f)", b.now, kBadWindow, s.loss, s.his_loss, s.trip / 1000.0, s.worst / 1000.0);
    ds2more::LineIs& is = ds2more::g_line_is[kSeat - 1];
    InterlockedExchange(&is.bad, b.now);
}
inline void LineOfOthers(int* others, int* bad) {
    *others = *bad = 0;
    for (int i = 0; i < ds2more::kSeats; ++i)
        if (i != kSeat - 1 && ds2more::g_line_is[i].open) ++*others, *bad += ds2more::g_line_is[i].bad >= kBadToo;
}

}
