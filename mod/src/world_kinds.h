#pragma once

namespace ds2coop {

constexpr uint32_t kKindFind = 0x12699D0;
constexpr int kKindFirst = 0x2AF8;
constexpr int kKindOwn = 1 << 30;
constexpr int kFenceLinks = 16, kKindsKept = 64;
constexpr BYTE kZipline = 9, kFence = 0x15, kFixedGun = 0x17, kLight = 0x22;
constexpr BYTE kCatapult = 5;
constexpr uint64_t kKindsMore = 1ull << kCatapult | 1ull << kZipline | 1ull << 0x14 | 1ull << kFence | 1ull << 0x16 | 1ull << kFixedGun | 1ull << 0x20 | 1ull << 0x21 | 1ull << kLight;

struct KindKept { const void* of; uint32_t his; int here; };
struct Kinds {
    KindKept kept[kKindsKept] = {};
    int number = 0, links[kFenceLinks] = {}, linked = 0;
    bool fence = false, on = false;
    int told = 0, made = 0, joined = 0, unjoined = 0;
};
inline Kinds g_kinds;

inline bool KindMore(BYTE kind) { return kind < 64 && (kKindsMore >> kind & 1); }
inline bool KindOff(BYTE kind) { return KindMore(kind) && (!g_kinds.on || (kind == kCatapult && !CatapultReady())); }

inline bool GoodKind(const BYTE* r) {
    if (!KindMore(r[0])) return true;
    if (!g_kinds.on) return false;
    if (r[0] == kCatapult) return CatapultReady() && Rd<int>(r, 0x130) == -1 && fabsf(Rd<float>(r, 0x140)) < 1e5f && fabsf(Rd<float>(r, 0x144)) < 1e5f && fabsf(Rd<float>(r, 0x148)) < 1e5f && !Rd<uint32_t>(r, 0x14C);
    const float strength = Rd<float>(r, 0x130);
    switch (r[0]) {
        case kZipline: return r[0x131] <= 3 && Rd<int>(r, 0x134) >= 0;
        case kFence:
            for (int i = 0; i < kFenceLinks; ++i) {
                const int n = Rd<int>(r, 0x130 + static_cast<size_t>(i) * 4);
                if (n != -1 && n <= 0) return false;
            }
            return Rd<uint32_t>(r, 0x170) <= 100000;
        case kFixedGun: return strength >= 0 && strength < 1e7f && Rd<uint32_t>(r, 0x138) <= 100000;
        case kLight: return Rd<int>(r, 0x130) == -1 && Rd<uint32_t>(r, 0x134) < 256 && r[0x138] <= 1;
        case 0x14: return true;
        default: return strength >= 0 && strength < 1e7f;
    }
}

template <class B>
void KindTell(const B& b, BYTE* r) {
    const int none = -1;
    if (!KindMore(r[0])) return;
    ++g_kinds.told;
    if (r[0] == kLight) memcpy(r + 0x130, &none, 4);
    if (r[0] == kCatapult) memcpy(r + 0x130, &none, 4), memset(r + 0x14C, 0, 4);
    if (r[0] != kFence) return;
    for (int i = 0; i < kFenceLinks; ++i) {
        int n = Rd<int>(r, 0x130 + static_cast<size_t>(i) * 4);
        if (n <= 0 || n >= kKindOwn) n = -1;
        for (const auto& his : b.his)
            if (n > 0 && his.state && his.number_here == n) { n = his.number < static_cast<uint32_t>(kKindOwn) ? static_cast<int>(his.number) | kKindOwn : -1; break; }
        memcpy(r + 0x130 + i * 4, &n, 4);
    }
}

template <class B>
int KindHere(const B& b, BYTE* m, uint32_t his) {
    for (const auto& e : b.his)
        if (e.state && e.number == his && e.number_here) return e.number_here;
    KindKept* free = nullptr;
    for (KindKept& k : g_kinds.kept) {
        if (k.of == &b && k.his == his) return k.here;
        if (!k.of && !free) free = &k;
    }
    if (!free) return ++g_kinds.unjoined, -1;
    *free = {&b, his, static_cast<int>(InterlockedExchangeAdd(reinterpret_cast<volatile LONG*>(m + 0xB0), 1)) + kKindFirst};
    return free->here;
}
template <class B, class E>
void KindBegins(const B& b, BYTE* m, const E& e) {
    Kinds& g = g_kinds;
    g.number = g.linked = 0, g.fence = e.record[0] == kFence;
    for (const KindKept& k : g.kept)
        if (k.of == &b && k.his == e.number) g.number = k.here;
    if (!g.fence) return;
    const auto join = [&](int here) {
        for (int i = 0; i < g.linked; ++i)
            if (g.links[i] == here) return;
        if (here > 0 && g.linked < kFenceLinks) g.links[g.linked++] = here;
    };
    const auto link = [](const BYTE* r, int i) { return Rd<int>(r, 0x130 + static_cast<size_t>(i) * 4); };
    for (int i = 0; i < kFenceLinks; ++i) {
        const int n = link(e.record, i);
        if (n <= 0 || n == static_cast<int>(e.number)) continue;
        if (n < kKindFirst) join(n);
        else if (n < kKindOwn) join(KindHere(b, m, static_cast<uint32_t>(n)));
        else if (Call<BYTE*>(kKindFind, m, n & ~kKindOwn)) join(n & ~kKindOwn);
    }
    for (const auto& x : b.his)
        if (x.state == 2 && &x != &e && x.record[0] == kFence)
            for (int i = 0; i < kFenceLinks; ++i)
                if (link(x.record, i) == static_cast<int>(e.number)) join(KindHere(b, m, x.number));
}
inline void KindFix(BYTE* r) {
    const Kinds& g = g_kinds;
    if (g.number) memcpy(r + 0xC, &g.number, 4);
    r[5] &= 0xFB;
    if (g.fence && r[0] == kFence) memset(r + 0x130, 0xFF, kFenceLinks * 4), memcpy(r + 0x130, g.links, static_cast<size_t>(g.linked) * 4);
}
template <class B, class E>
void KindEnds(const B& b, E& e) {
    Kinds& g = g_kinds;
    if (!e.number_here) return;
    for (KindKept& k : g.kept)
        if (k.of == &b && k.his == e.number) e.number_here = k.here, k = {};
    if (KindMore(e.record[0])) ++g.made, g.joined += g.linked;
}
template <class B>
void KindWorld(const B& b) {
    for (KindKept& k : g_kinds.kept)
        if (k.of == &b) k = {};
}

inline void PrepareKinds() {
    static const struct { uint32_t at; BYTE n, bytes[10]; } known[] = {
        {0x125ECBC, 4, {0xB7, 0xE7, 0x25, 0x01}},
        {0x125ECE8, 4, {0xD0, 0xE8, 0x25, 0x01}},
        {0x125ECEC, 4, {0xDC, 0xEB, 0x25, 0x01}},
        {0x125ECF0, 4, {0x3C, 0xE6, 0x25, 0x01}},
        {0x125ECF4, 4, {0xF4, 0xE5, 0x25, 0x01}},
        {0x125ED18, 4, {0xFC, 0xEA, 0x25, 0x01}},
        {0x125ED1C, 4, {0x32, 0xEB, 0x25, 0x01}},
        {0x125ED20, 4, {0x68, 0xEB, 0x25, 0x01}},
        {0x124ABCC, 6, {0x88, 0x87, 0x31, 0x01, 0x00, 0x00}}, {0x124ABDD, 6, {0x89, 0x87, 0x34, 0x01, 0x00, 0x00}},
        {0x125E7F7, 7, {0x0F, 0xB6, 0x87, 0x31, 0x01, 0x00, 0x00}}, {0x125E804, 6, {0x8B, 0x87, 0x34, 0x01, 0x00, 0x00}},
        {0x1323BC6, 6, {0x89, 0x87, 0x70, 0x01, 0x00, 0x00}}, {0x1323C12, 7, {0x89, 0x94, 0x38, 0x2C, 0x01, 0x00, 0x00}},
        {0x125EC2F, 7, {0x48, 0x8D, 0x9F, 0x30, 0x01, 0x00, 0x00}}, {0x125EC36, 4, {0x4C, 0x8D, 0x63, 0x40}}, {0x125EC43, 4, {0x41, 0x83, 0xFE, 0xFF}}, {0x125EC67, 6, {0x8B, 0x87, 0x70, 0x01, 0x00, 0x00}},
        {0x12448D9, 8, {0xC5, 0xFA, 0x11, 0x87, 0x30, 0x01, 0x00, 0x00}}, {0x1290198, 8, {0xC5, 0xFA, 0x10, 0x83, 0x30, 0x01, 0x00, 0x00}},
        {0x12EDCE9, 8, {0xC5, 0xFA, 0x11, 0x87, 0x30, 0x01, 0x00, 0x00}}, {0x12EDCFE, 6, {0x89, 0x8F, 0x38, 0x01, 0x00, 0x00}},
        {0x125E62B, 6, {0x8B, 0x8F, 0x38, 0x01, 0x00, 0x00}},
        {0x132071B, 6, {0x89, 0x87, 0x30, 0x01, 0x00, 0x00}}, {0x1320727, 6, {0x89, 0x87, 0x34, 0x01, 0x00, 0x00}}, {0x1320739, 6, {0x88, 0x87, 0x38, 0x01, 0x00, 0x00}},
        {0x125EBB2, 6, {0x8B, 0x87, 0x30, 0x01, 0x00, 0x00}}, {0x125EBBE, 6, {0x8B, 0x87, 0x34, 0x01, 0x00, 0x00}}, {0x125EBCA, 7, {0x0F, 0xB6, 0x87, 0x38, 0x01, 0x00, 0x00}},
    };
    bool same = true;
    for (const auto& k : known) same = same && !memcmp(g_echo.base + k.at, k.bytes, k.n);
    g_kinds.on = same;
}
inline void LogKinds() {
    const Kinds& k = g_kinds;
    int kept = 0;
    for (const KindKept& x : k.kept) kept += x.of != nullptr;
    if (g_log_now)
        g_log_now("more building kinds%s (zipline, transponder, fence, shield, fixed gun, water gun, shock cannon, light): mine told %d | his made %d, fences joined %d, numbers kept for fences to come %d, joints without room %d",
                  k.on ? "" : " (OFF, DIFFERENT CODE)", k.told, k.made, k.joined, kept, k.unjoined);
}

}
