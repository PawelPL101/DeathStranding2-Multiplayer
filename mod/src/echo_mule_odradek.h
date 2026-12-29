#pragma once

namespace ds2coop {

constexpr uint32_t kOdrArmState = 0x1C091D0, kOdrArmAction = 0x1C09120, kOdrLightState = 0x1C08F20, kOdrLightAction = 0x1C08E10;
constexpr uint32_t kOdrSetLight = 0x1C03120;
constexpr uint32_t kTypeOdrMove = 0x4479E80, kTypeOdrLight = 0x4479C70;
constexpr int kOdrMost = 64, kOdrNowhere = INT_MIN;
constexpr uint32_t kOdrThere = 1u << 31;

struct OdrParts { BYTE *arm, *head, *light; };
struct MuleOdradeks {
    bool on = false;
    LONG dead = 0;
    Detour hook[4];
    void* volatile part[kOdrMost * 3] = {};
    volatile LONG many = 0;
    int count = 0, told = 0, lit = 0, moved = 0, none = 0;
    volatile LONG64 left_out = 0;
};
inline MuleOdradeks g_mule_odr;

inline OdrParts OdradekOf(BYTE* body) {
    OdrParts o = {};
    BYTE* arm = Rd<BYTE*>(body, 0x88);
    for (int i = 0; arm && i < 40; ++i, arm = Rd<BYTE*>(arm, 0x90))
        if ((o.arm = static_cast<BYTE*>(FindComponent(arm, kTypeOdrMove))) != nullptr) break;
    if (!o.arm) return {};
    BYTE* head = Rd<BYTE*>(arm, 0x88);
    for (int i = 0; head && i < 10; ++i, head = Rd<BYTE*>(head, 0x90))
        if ((o.head = static_cast<BYTE*>(FindComponent(head, kTypeOdrMove))) != nullptr) { o.light = static_cast<BYTE*>(FindComponent(head, kTypeOdrLight)); break; }
    return o.head && o.light ? o : OdrParts{};
}
inline void OdradekTold(BYTE* body, uint32_t* how, int32_t* look) {
    const OdrParts o = OdradekOf(body);
    look[0] = look[1] = look[2] = kOdrNowhere;
    if (!o.arm) return void(*how = 0);
    *how = kOdrThere | (Rd<uint32_t>(o.light, 0x84) & 15) | (Rd<BYTE>(o.arm, 0x8C) & 15u) << 4 | (Rd<BYTE>(o.arm, 0x84) & 15u) << 8 | (Rd<BYTE>(o.head, 0x84) & 15u) << 12;
    double at[3];
    memcpy(at, o.head + 0x90, 24);
    if (fabs(at[0]) < 1e5 && fabs(at[1]) < 1e5 && fabs(at[2]) < 1e5)
        for (int k = 0; k < 3; ++k) look[k] = static_cast<int32_t>(floor(at[k] * 4 + 0.5));
}
struct OdrState {
    void* table;
    uint64_t sent;
    BYTE folded, a[3];
    int light;
    BYTE move, b[7];
    double look[3];
};
static_assert(offsetof(OdrState, folded) == 0x10 && offsetof(OdrState, light) == 0x14 && offsetof(OdrState, move) == 0x18 && offsetof(OdrState, look) == 0x20);

inline void OdradekShown(BYTE* body, uint32_t how, const int32_t* look) {
    MuleOdradeks& m = g_mule_odr;
    if (!m.on || m.dead || !(how & kOdrThere) || m.count >= kOdrMost) return;
    const OdrParts o = OdradekOf(body);
    if (!o.arm) return void(++m.none);
    void* volatile* const mine = m.part + m.count++ * 3;
    mine[0] = o.arm, mine[1] = o.head, mine[2] = o.light;
    const bool nowhere = look[0] == kOdrNowhere;
    const int light = static_cast<int>(how & 15), lights = Rd<int>(Rd<BYTE*>(o.light, 0x30), 0x20);
    OdrState s = {};
    s.folded = how >> 4 & 15, s.light = 9;
    if (s.folded > 3) s.folded = 3;
    for (int k = 0; k < 3; ++k) s.look[k] = nowhere ? static_cast<double>(FLT_MAX) : look[k] / 4.0;
    BYTE* const part[2] = {o.arm, o.head};
    for (int i = 0; i < 2; ++i) {
        s.move = how >> (8 + 4 * i) & 15;
        if (s.move > 6) s.move = 6;
        if (Rd<BYTE>(part[i], 0x8C) == s.folded && Rd<BYTE>(part[i], 0x84) == s.move && !memcmp(part[i] + 0x90, s.look, 24)) continue;
        m.moved += Rd<BYTE>(part[i], 0x8C) != s.folded || Rd<BYTE>(part[i], 0x84) != s.move;
        reinterpret_cast<void (*)(void*, const void*)>(m.hook[0].call_original)(part[i], &s);
    }
    if (light < 9 && light < lights && Rd<int>(o.light, 0x84) != light) *reinterpret_cast<float*>(o.light + 0x8C) = 0, Call<void>(kOdrSetLight, o.light, light), ++m.lit;
}
inline void OdradeksBegin() { g_mule_odr.count = 0; }
inline void OdradeksEnd() {
    MuleOdradeks& m = g_mule_odr;
    for (int i = m.count * 3; i < m.many; ++i) m.part[i] = nullptr;
    InterlockedExchange(&m.many, m.count * 3);
}

template <int N> void OdradekHook(void* part, void* message) {
    MuleOdradeks& m = g_mule_odr;
    if (m.many && !m.dead && !g_lead.dead && !g_echo.off && Now() - g_lead.ticked < g_echo.freq * 2)
        for (int i = 0, n = m.many; i < n && i < kOdrMost * 3; ++i)
            if (m.part[i] == part) return void(InterlockedIncrement64(&m.left_out));
    reinterpret_cast<void (*)(void*, void*)>(m.hook[N].call_original)(part, message);
}

inline void PrepareMuleOdradeks(NearPage& page) {
    static const struct { uint32_t at; BYTE n, bytes[16]; } known[] = {
        {kOdrArmAction, 10, {0x40, 0x53, 0x48, 0x83, 0xEC, 0x20, 0x80, 0x7A, 0x25, 0x00}},
        {kOdrArmState, 10, {0x48, 0x89, 0x5C, 0x24, 0x08, 0x48, 0x89, 0x74, 0x24, 0x10}},
        {kOdrLightAction, 13, {0x48, 0x89, 0x5C, 0x24, 0x18, 0x55, 0x56, 0x57, 0x48, 0x8D, 0x6C, 0x24, 0xB9}},
        {kOdrLightState, 12, {0xC5, 0xFA, 0x10, 0x89, 0x8C, 0x00, 0x00, 0x00, 0xC5, 0xF8, 0x57, 0xC0}},
        {kOdrSetLight, 9, {0x40, 0x53, 0x56, 0x41, 0x55, 0x48, 0x83, 0xEC, 0x40}},
    };
    MuleOdradeks& m = g_mule_odr;
    m.on = false;
    if (!g_lead.on) return;
    for (const auto& k : known)
        if (memcmp(g_echo.base + k.at, k.bytes, k.n)) return;
    m.on = m.hook[0].Prepare(page, g_echo.base + kOdrArmState, reinterpret_cast<const void*>(static_cast<void (*)(void*, void*)>(&OdradekHook<0>)), 10) &&
           m.hook[1].Prepare(page, g_echo.base + kOdrArmAction, reinterpret_cast<const void*>(static_cast<void (*)(void*, void*)>(&OdradekHook<1>)), 10) &&
           m.hook[2].Prepare(page, g_echo.base + kOdrLightState, reinterpret_cast<const void*>(static_cast<void (*)(void*, void*)>(&OdradekHook<2>)), 12) &&
           m.hook[3].Prepare(page, g_echo.base + kOdrLightAction, reinterpret_cast<const void*>(static_cast<void (*)(void*, void*)>(&OdradekHook<3>)), 13);
}
inline void CloseMuleOdradeks() {
    for (Detour& d : g_mule_odr.hook) d.Disable();
    g_mule_odr.on = false;
}
inline void OpenMuleOdradeks() {
    if (!g_mule_odr.on) return;
    bool in = g_lead.on;
    for (Detour& d : g_mule_odr.hook) in = in && d.Enable();
    if (!in) CloseMuleOdradeks();
}
inline void LogMuleOdradeks() {
    const MuleOdradeks& m = g_mule_odr;
    g_log_now("the MULEs' Odradeks%s%s: %d as on the other PC, lights changed %d, moves changed %d, without one %d | own wishes left out %lld", m.on ? "" : " (OFF: the game's code differs, or no room)",
              m.dead ? " (OFF AFTER A FAULT)" : "", m.count, m.lit, m.moved, m.none, m.left_out);
}

}
