#pragma once

#include <intrin.h>

namespace ds2coop {

constexpr uint32_t kEntityPlace = 0x14B7F0;
constexpr uint32_t kMulePlace = 0x12DB040;
constexpr uint32_t kObjectId = 0x23F64B0;
constexpr uint32_t kGraphStamp = 0x6A3DBA8B, kGraphSize = 0x8579000;
constexpr uint32_t kMuleSlot = 0x84D2850, kPlaceSlot = 0x84D4220, kIdSlot = 0x84D4EF8;
constexpr uint32_t kInVehicle = 0xF1, kIsUp = 0xE6, kSettings = 0x210;
constexpr uint32_t kAppearDistance = 0xE8, kHideDistance = 0x14C;

struct GraphCall {
    const char* name;
    uint32_t at, slot;
    Patch8 patch;
};
struct Figures {
    GraphCall call[4] = {{"shelter turns", 0x64D482, kPlaceSlot}, {"figure turns", 0x1A7AEA8, kPlaceSlot}, {"figure comes up", 0x1A7B106, kPlaceSlot}, {"not in a vehicle", 0x1A7B42E, kIdSlot}};
    Patch8 mule;
    NearPage page;
    BYTE* dll = nullptr;
    const char* why = "waits for the game's graphs";
    bool ready = false, closed = false;
    volatile bool he_rides = false;
    volatile LONG dead = 0;
    volatile LONG turn_asked = 0, turn_his = 0, up_asked = 0, up_his = 0, on_foot = 0;
};
inline Figures g_figures;
struct MuleSeen { double at[3]; float apart; bool fresh; };
inline thread_local MuleSeen t_mule = {};
inline thread_local const void* t_up_frame = nullptr;
inline thread_local double t_up_apart2 = 0;

inline double* EntityPlace(double* out, const BYTE* e) { return Call<double*>(kEntityPlace, out, e); }
inline const BYTE* SamOfTheGame() {
    const double* at = Call<const double*>(kSamPlace);
    return reinterpret_cast<uintptr_t>(at) < 0x10000 ? nullptr : Rd<const BYTE*>(reinterpret_cast<const BYTE*>(at) - 0x650, 0x48);
}
inline float MuleHook(int structure, double* out) {
    const float apart = Call<float>(kMulePlace, structure, out);
    memcpy(t_mule.at, out, 24), t_mule.apart = apart, t_mule.fresh = true;
    return apart;
}
inline bool PlaceForHim(double* out, bool turning, double* apart2 = nullptr) {
    HimThere him;
    const BYTE* sam = nullptr;
    const MuleSeen mule = t_mule;
    if (!StructsCanAsk() || !WhereIsHe(him) || !(sam = SamOfTheGame())) return false;
    if (apart2) *apart2 = Apart2(him.at, out);
    double who[3];
    EntityPlace(who, sam);
    if (turning && mule.fresh) {
        const float x = static_cast<float>(who[0] - mule.at[0]), y = static_cast<float>(who[1] - mule.at[1]), z = static_cast<float>(who[2] - mule.at[2]);
        if (sqrtf(x * x + y * y + z * z) > mule.apart) memcpy(who, mule.at, 24);
    }
    if (!(Apart2(him.at, out) < Apart2(who, out))) return false;
    for (int i = 0; i < 3; ++i) out[i] = who[i] - (him.at[i] - out[i]);
    return true;
}
inline double* FigureTurnsHook(double* out, BYTE* part) {
    Figures& f = g_figures;
    double* r = EntityPlace(out, part);
    InterlockedIncrement(&f.turn_asked);
    if (!f.dead && part) {
        const double was[3] = {out[0], out[1], out[2]};
        __try {
            if (PlaceForHim(out, true)) InterlockedIncrement(&f.turn_his);
        } __except (FeatureFault(GetExceptionInformation(), &f.dead, "figures turn to him")) {
            memcpy(out, was, 24);
        }
    }
    t_mule.fresh = false;
    return r;
}
inline double* FigureUpHook(double* out, BYTE* part) {
    Figures& f = g_figures;
    const void* frame = static_cast<BYTE*>(_AddressOfReturnAddress()) + 8;
    double* r = EntityPlace(out, part);
    InterlockedIncrement(&f.up_asked);
    t_up_frame = nullptr, t_mule.fresh = false;
    if (!f.dead && part && !f.he_rides) {
        const double was[3] = {out[0], out[1], out[2]};
        __try {
            t_up_apart2 = -1;
            if (PlaceForHim(out, false, &t_up_apart2)) InterlockedIncrement(&f.up_his);
            if (t_up_apart2 >= 0) t_up_frame = frame;
        } __except (FeatureFault(GetExceptionInformation(), &f.dead, "figures come up for him")) {
            memcpy(out, was, 24);
        }
    }
    return r;
}
inline void* FigureIdHook(BYTE* entity) {
    BYTE* frame = static_cast<BYTE*>(_AddressOfReturnAddress()) + 8;
    if (t_up_frame == frame && frame[kInVehicle]) __try {
            const double reach = Rd<float>(Rd<const BYTE*>(frame, kSettings), frame[kIsUp] ? kHideDistance : kAppearDistance);
            if (!g_figures.dead && t_up_apart2 < reach * reach) frame[kInVehicle] = 0, InterlockedIncrement(&g_figures.on_foot);
        } __except (FeatureFault(GetExceptionInformation(), &g_figures.dead, "figures come up for him")) {
        }
    t_up_frame = nullptr;
    return Call<void*>(kObjectId, entity);
}

inline bool GraphsAsRead(const BYTE* d) {
    struct Known { uint32_t at; BYTE n, bytes[16]; };
    const Known known[] = {
        {0x64D443, 6, {0xFF, 0x15, 0x07, 0x54, 0xE8, 0x07}},
        {0x64D47A, 16, {0x48, 0x8B, 0x17, 0x48, 0x8D, 0x4C, 0x24, 0x50, 0xFF, 0x15, 0x98, 0x6D, 0xE8, 0x07, 0x31, 0xC0}},
        {0x64D4B1, 15, {0x48, 0x8D, 0x5C, 0x24, 0x50, 0xF2, 0x44, 0x0F, 0x5C, 0x43, 0x10, 0x66, 0x0F, 0x5C, 0x33}},
        {0x1A7AE67, 6, {0xFF, 0x15, 0xE3, 0x79, 0xA5, 0x06}},
        {0x1A7AEA0, 16, {0x49, 0x8B, 0x16, 0x48, 0x8D, 0x4C, 0x24, 0x50, 0xFF, 0x15, 0x72, 0x93, 0xA5, 0x06, 0x31, 0xC0}},
        {0x1A7B09B, 6, {0xFF, 0x15, 0xAF, 0x77, 0xA5, 0x06}},
        {0x1A7B100, 16, {0x4C, 0x89, 0xF9, 0x48, 0x89, 0xF2, 0xFF, 0x15, 0x14, 0x91, 0xA5, 0x06, 0xF2, 0x41, 0x0F, 0x5C}},
        {0x1A7B3D5, 8, {0x48, 0x8D, 0x9C, 0x24, 0xF1, 0x00, 0x00, 0x00}},
        {0x1A7B42A, 16, {0x49, 0x8B, 0x4D, 0x00, 0xFF, 0x15, 0xC4, 0x9A, 0xA5, 0x06, 0x48, 0x89, 0xC1, 0x48, 0x89, 0xF2}},
        {0x1A7B462, 3, {0x40, 0x8A, 0x2B}},
        {0x1A7B036, 8, {0x44, 0x88, 0x84, 0x24, 0xE6, 0x00, 0x00, 0x00}},
        {0x1A7B40B, 8, {0x48, 0x8B, 0x84, 0x24, 0x10, 0x02, 0x00, 0x00}},
        {0x1A7A7E6, 8, {0xF3, 0x0F, 0x10, 0x8E, 0xE8, 0x00, 0x00, 0x00}},
        {0x1A7A869, 8, {0xF3, 0x0F, 0x10, 0x8F, 0x4C, 0x01, 0x00, 0x00}},
    };
    for (const Known& k : known)
        if (memcmp(d + k.at, k.bytes, k.n)) return false;
    return true;
}
inline bool PrepareFigures(BYTE* d) {
    Figures& f = g_figures;
    BYTE* b = g_echo.base;
    const auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS64*>(d + reinterpret_cast<const IMAGE_DOS_HEADER*>(d)->e_lfanew);
    if (nt->FileHeader.TimeDateStamp != kGraphStamp || nt->OptionalHeader.SizeOfImage != kGraphSize) return f.why = "another fullgame.dll", false;
    if (!GraphsAsRead(d)) return f.why = "BYTES DIFFER", false;
    const uint64_t mule = reinterpret_cast<uint64_t>(b + kMulePlace);
    if (Rd<BYTE*>(d, kMuleSlot) != b + kMulePlace || Rd<BYTE*>(d, kPlaceSlot) != b + kEntityPlace || Rd<BYTE*>(d, kIdSlot) != b + kObjectId) return f.why = "its functions differ", false;
    if (!f.page.mem && !f.page.Allocate(d, kGraphSize)) return f.why = "no memory near it", false;
    const void* const to[] = {reinterpret_cast<const void*>(&FigureTurnsHook), reinterpret_cast<const void*>(&FigureTurnsHook), reinterpret_cast<const void*>(&FigureUpHook),
                              reinterpret_cast<const void*>(&FigureIdHook)};
    for (int i = 0; i < 4; ++i) {
        GraphCall& c = f.call[i];
        memcpy(f.page.mem + i * 8, &to[i], 8);
        const int64_t rel = f.page.mem + i * 8 - (d + c.at + 6);
        const uint32_t from = c.at & ~7u, in = c.at + 2 - from;
        const uint32_t spot = in >= 8 ? from + 8 : from, off = in >= 8 ? in - 8 : in;
        if (rel != static_cast<int32_t>(rel) || off > 4) return f.why = "too far away", false;
        const int32_t rel32 = static_cast<int32_t>(rel);
        BYTE now[8], then[8];
        memcpy(now, d + spot, 8), memcpy(then, now, 8), memcpy(then + off, &rel32, 4);
        if (!c.patch.Prepare(d + spot, now, then)) return f.why = "a spot cannot be changed", false;
    }
    const void* hook = reinterpret_cast<const void*>(&MuleHook);
    if (!f.mule.Prepare(d + kMuleSlot, reinterpret_cast<const BYTE*>(&mule), reinterpret_cast<const BYTE*>(&hook))) return f.why = "a spot cannot be changed", false;
    if (!f.page.Seal()) return f.why = "its page cannot be closed", false;
    f.dll = d;
    return true;
}
inline void CloseFigures() {
    CloseGuitar();
    Figures& f = g_figures;
    for (GraphCall& c : f.call) c.patch.Disable();
    f.mule.Disable();
    f.ready = false, f.closed = true;
}
inline bool OpenFigures() {
    Figures& f = g_figures;
    bool ok = f.mule.Enable();
    for (GraphCall& c : f.call) ok = ok && c.patch.Enable();
    if (!ok) return CloseFigures(), f.why = "a spot could not be changed", false;
    f.why = "on";
    return f.ready = true;
}
inline void TryFigures() {
    Figures& f = g_figures;
    if (f.ready || f.closed) return;
    HMODULE d = nullptr;
    if (!GetModuleHandleExW(0, L"fullgame.dll", &d)) return;
    for (uint32_t slot : {kMuleSlot, kPlaceSlot, kIdSlot})
        if (!Rd<BYTE*>(reinterpret_cast<BYTE*>(d), slot)) return void(FreeLibrary(d));
    if (!PrepareFigures(reinterpret_cast<BYTE*>(d)) || !OpenFigures()) return void(f.closed = true);
    OpenGuitar(reinterpret_cast<BYTE*>(d));
}
inline void LogFigures() {
    LogGuitar();
    const Figures& f = g_figures;
    if (g_log_now)
        g_log_now("figures on structures (%s%s): turning asked %ld, to him %ld | coming up asked %ld, he was nearer %ld, while Sam was in a vehicle %ld | "
                  "scanners%s: Sam walked in %ld, curtains noted %ld, played for him %ld, could not be made %ld, walls%s: Sam at scanners %ld, played for him %ld", f.why, f.dead ? ", OFF AFTER A FAULT" : "", f.turn_asked, f.turn_his,
                  f.up_asked, f.up_his, f.on_foot, !g_fx.enter.at ? " OFF (BYTES DIFFER)" : "", g_fx.walked_in, g_fx.curtains, g_fx.curtains_his, g_fx.curtains_not, g_fx.sheets ? "" : " OFF (BYTES DIFFER)", g_fx.sheets_sam, g_fx.sheets_his);
}

}
