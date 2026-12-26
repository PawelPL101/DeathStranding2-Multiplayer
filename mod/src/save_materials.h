#pragma once

namespace ds2coop {

constexpr uint32_t kMaterialsOut = 0xB623A0;
constexpr uint32_t kBuildInfo = 0x1269580;

struct SaveMaterials {
    Detour writer, info;
    bool on = false;
    volatile LONG dead = 0;
    volatile LONG thread = 0;
    volatile LONG calls = 0, left_out = 0;
    volatile LONG leaks = 0;
};
inline SaveMaterials g_materials;

inline bool MaterialsReady() { return g_materials.on && !g_materials.dead; }
inline BYTE* BuildInfoHook(void* a, int number) {
    SaveMaterials& s = g_materials;
    BYTE* const info = reinterpret_cast<BYTE* (*)(void*, int)>(s.info.call_original)(a, number);
    if (!s.thread || !info || s.thread != static_cast<LONG>(GetCurrentThreadId())) return info;
    bool his = false;
    Guarded(&s.dead, "the raw materials in a save", [&] {
        if (!SameKnown(number)) return;
        const BYTE* const o = Call<BYTE*>(kBuildFind, Global(kBuildings), number);
        his = !o || o[0x30] == 2;
    });
    if (his) InterlockedIncrement(&s.left_out);
    return his ? nullptr : info;
}
inline void MaterialsOutHook(void* a, BYTE* stream) {
    SaveMaterials& s = g_materials;
    const auto write = reinterpret_cast<void (*)(void*, BYTE*)>(s.writer.call_original);
    if (!g_guard.numbers && !g_guard.no_room) return write(a, stream);
    const bool mine = !s.dead && !InterlockedCompareExchange(&s.thread, static_cast<LONG>(GetCurrentThreadId()), 0);
    InterlockedExchange(&s.leaks, !mine || g_guard.no_room);
    if (!mine) return write(a, stream);
    s.left_out = 0;
    __try {
        write(a, stream);
    } __finally {
        InterlockedExchange(&s.thread, 0), InterlockedIncrement(&s.calls);
        if (s.dead) InterlockedExchange(&s.leaks, 1);
    }
}
inline void PrepareMaterials(NearPage& page) {
    static const struct { uint32_t at; BYTE n, bytes[16]; } known[] = {
        {kMaterialsOut, 16, {0x48, 0x89, 0x54, 0x24, 0x10, 0x48, 0x89, 0x4C, 0x24, 0x08, 0x53, 0x55, 0x56, 0x57, 0x41, 0x54}},
        {kBuildInfo, 9, {0x89, 0x54, 0x24, 0x10, 0x57, 0x48, 0x83, 0xEC, 0x20}},
        {0xB624D0, 9, {0x48, 0x8B, 0x45, 0x40, 0x42, 0x8B, 0x54, 0x20, 0x60}},
        {0xB624DC, 5, {0xE8, 0x9F, 0x70, 0x70, 0x00}},
        {0xB62574, 7, {0x48, 0x39, 0x5C, 0xC7, 0xF8, 0x75, 0x03}},
        {0xB62616, 6, {0x48, 0x83, 0x3F, 0x00, 0x74, 0x32}},
        {0x127D1B7, 7, {0x49, 0x89, 0x86, 0x58, 0x02, 0x00, 0x00}},
        {0x1292BD6, 7, {0x48, 0x8B, 0x87, 0x60, 0x02, 0x00, 0x00}},
        {0x11847CA, 16, {0x4C, 0x8B, 0x87, 0x98, 0x00, 0x00, 0x00, 0x4D, 0x85, 0xC0, 0x74, 0x70, 0x49, 0x8B, 0x50, 0x08}},
        {0x1F2965E, 7, {0x4D, 0x63, 0xA5, 0x50, 0x79, 0x00, 0x00}},
        {0x1F2966D, 7, {0x49, 0x8D, 0x9D, 0xD0, 0x00, 0x00, 0x00}},
        {0x1F6858D, 6, {0x8B, 0x8B, 0x98, 0x04, 0x00, 0x00}},
    };
    SaveMaterials& s = g_materials;
    s.on = false;
    for (const auto& k : known)
        if (memcmp(g_echo.base + k.at, k.bytes, k.n)) return Event("raw materials in a save: the game's code differs at %X: a record of one of his buildings may stay in it", k.at);
    s.on = s.info.Prepare(page, g_echo.base + kBuildInfo, reinterpret_cast<const void*>(&BuildInfoHook), 5) &&
           s.writer.Prepare(page, g_echo.base + kMaterialsOut, reinterpret_cast<const void*>(&MaterialsOutHook), 5);
    if (!s.on) Event("raw materials in a save: no room for the hooks: a record of one of his buildings may stay in it");
}
inline void CloseMaterials() { g_materials.on = false, g_materials.writer.Disable(), g_materials.info.Disable(); }
inline void OpenMaterials() {
    SaveMaterials& s = g_materials;
    if (s.on && !(s.info.Enable() && s.writer.Enable())) CloseMaterials(), Event("raw materials in a save: the hooks could not be written");
}

}
