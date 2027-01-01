#pragma once

namespace ds2coop {

constexpr uint32_t kMapFill = 0x17C6060;
constexpr uint32_t kMapSlot = 0x17E2D70;
constexpr uint32_t kMapAdd = 0x17CD3E0;
constexpr uint32_t kTextTakes = 0xA3940;
constexpr uint32_t kTextLays = 0x788C50, kTextSizes = 0x788A10;
constexpr uint32_t kTextSigns = 0x62473E0;
constexpr uint16_t kMapIcon = 0xF9;
constexpr BYTE kMapRank = 9;
constexpr float kMapFar = 1e30f;
constexpr int kMapMen = 1;

enum class OffMap { No, NoLine, NoNews, NoWorld, MeGone, Moving, OtherRegion, NoPlace, OtherShip };
inline const char* OffMapText(OffMap w) {
    static const char* const text[] = {"he is on it", "no line to the other PC", "nothing new is heard of him", "he is loading or not in the world", "I am not in the world myself", "one of us is changing region",
                                       "he is in another region", "his place is not known", "he is in his ship, and mine is somewhere else"};
    return text[static_cast<int>(w)];
}
struct MapIn {
    bool world, open;
    uint32_t mine, his;
    int64_t now, word_at, moment_at;
    double at[3];
    const char* name;
    bool other_ship;
};
struct MapMan {
    bool there;
    uint16_t area;
    float at[3];
    char name[kNameRoom];
};
struct MapPlayer {
    Detour fill, slot;
    SRWLOCK lock = SRWLOCK_INIT;
    MapMan man[kMapMen] = {};
    LONG64 noted = 0;
    OffMap off = OffMap::NoLine;
    bool on = false;
    volatile LONG dead = 0, name_dead = 0;
    volatile LONG open = 0, drawn = 0, other_map = 0, refused = 0, named = 0, nameless = 0;
};
inline MapPlayer g_map;
alignas(16) inline BYTE g_map_tag[kMapMen][0x200] = {};

inline OffMap WhyOffMap(const MapIn& in, bool was) {
    if (!in.open) return OffMap::NoLine;
    if (!in.word_at || in.now - in.word_at > kWordFor) return OffMap::NoNews;
    if ((in.his & kWordNoSteps) || !(in.his & kWordHere)) return OffMap::NoWorld;
    if (!in.world || !(in.mine & kWordHere)) return OffMap::MeGone;
    if ((in.his | in.mine) & kWordMoving) return OffMap::Moving;
    if ((in.his & 0xFFFF) != (in.mine & 0xFFFF) || (in.his & 0xFFFF) == kNoArea) return OffMap::OtherRegion;
    if (in.other_ship) return OffMap::OtherShip;
    if (in.his & kWordScene) return was ? OffMap::No : OffMap::NoPlace;
    if (!in.moment_at || in.now - in.moment_at > kMomentFor) return OffMap::NoPlace;
    for (double v : in.at)
        if (!(fabs(v) < 1e5)) return OffMap::NoPlace;
    return OffMap::No;
}
inline void MapStep(MapPlayer& m, const MapIn& in) {
    MapMan& man = m.man[0];
    MapMan now = {};
    m.off = WhyOffMap(in, man.there);
    if (m.off == OffMap::No) {
        now = man, now.there = true, now.area = static_cast<uint16_t>(in.his & 0xFFFF);
        for (int i = 0; i < 3 && !(in.his & kWordScene); ++i) now.at[i] = static_cast<float>(in.at[i]);
        memset(now.name, 0, sizeof(now.name));
        if (in.name) strncpy_s(now.name, in.name, _TRUNCATE);
    }
    AcquireSRWLockExclusive(&m.lock);
    man = now, m.noted = Now();
    ReleaseSRWLockExclusive(&m.lock);
}
inline void MapStep(bool world) {
    if (!g_map.on) return;
    const SkyIn line = SkyInNow(world && g_echo.sam_model);
    const LONG64 n = g_echo.ring_count;
    const PoseRecord* const newest = n ? &g_echo.ring[(n - 1) % kRing] : nullptr;
    MapIn in = {};
    in.world = line.world && g_leave.phase == LeavePhase::Idle && !g_echo.on_title, in.open = g_two_pcs && line.open;
    in.mine = line.mine, in.his = line.his, in.now = line.micro, in.word_at = line.his_at;
    if (newest) in.moment_at = ToMicro(newest->qpc), memcpy(in.at, newest->transform, sizeof(in.at));
    in.other_ship = ShipHidesHim();
    in.name = g_names.his[0].state == 2 ? g_names.his[0].text : nullptr;
    MapStep(g_map, in);
}

inline bool MapManNow(MapPlayer& m, int i, MapMan* out) {
    AcquireSRWLockShared(&m.lock);
    *out = m.man[i];
    const LONG64 noted = m.noted;
    ReleaseSRWLockShared(&m.lock);
    return out->there && Now() - noted < g_echo.freq * 3;
}
inline bool MapOpen(const BYTE* collector) {
    const uint32_t flags = Rd<uint32_t>(collector, 0x10);
    return (flags >> 7 & 1) && !(flags >> 10 & 1);
}
inline void PutOnMap(MapPlayer& m, BYTE* c) {
    if (!MapOpen(c)) return;
    InterlockedIncrement(&m.open);
    for (int i = 0; i < kMapMen; ++i) {
        MapMan man;
        if (!MapManNow(m, i, &man)) continue;
        const BYTE* const region = Rd<const BYTE*>(Rd<const BYTE*>(c, 8), 0x448);
        if (region && Rd<uint16_t>(region, 0x20) != man.area) { InterlockedIncrement(&m.other_map); continue; }
        alignas(16) const float at[4] = {man.at[0], man.at[1], man.at[2], 0};
        if (!Call<bool>(kMapAdd, c, kMapIcon, static_cast<const float*>(at), static_cast<BYTE*>(nullptr), uint64_t{0}, static_cast<BYTE*>(g_map_tag[i]), BYTE{0}, kMapRank, uint16_t{0})) {
            InterlockedIncrement(&m.refused);
            continue;
        }
        BYTE* const icon = Rd<BYTE*>(c, 0xA8) + (static_cast<ptrdiff_t>(Rd<int>(c, 0xA0)) - 1) * 0x90;
        if (Rd<int>(c, 0xA0) < 1 || Rd<BYTE*>(icon, 8) != g_map_tag[i] || Rd<uint16_t>(icon, 4) != kMapIcon) {
            if (!InterlockedExchange(&m.dead, 1)) Event("map: his icon is not where the game puts new ones: the other player on the map is switched off");
            return;
        }
        memcpy(icon + 0x54, &kMapFar, 4);
        if (InterlockedIncrement(&m.drawn) == 1) Event("map: the other player is on the open map for the first time");
    }
}
inline void MarksShow(BYTE* c);
inline void MapFillHook(BYTE* c) {
    reinterpret_cast<void (*)(BYTE*)>(g_map.fill.call_original)(c);
    Guarded(&g_map.dead, "the other player on the map", [&] { PutOnMap(g_map, c); });
    MarksShow(c);
}
inline bool MarkNamed(uint64_t key, char* name, size_t room);
inline bool NameWanted(MapPlayer& m, const BYTE* hud, BYTE* slot, MapMan* man) {
    const BYTE* const owner = Rd<const BYTE*>(slot, 0);
    if (Rd<uint16_t>(slot, 8) == 0x110 && MapOpen(hud + 0x39B60) && MarkNamed(reinterpret_cast<uint64_t>(owner), man->name, sizeof(man->name))) return slot[0x72] = 1, true;
    int i = 0;
    while (i < kMapMen && owner != g_map_tag[i]) ++i;
    if (i == kMapMen || Rd<uint16_t>(slot, 8) != kMapIcon || !MapOpen(hud + 0x39B60) || !MapManNow(m, i, man)) return false;
    if (!man->name[0]) return InterlockedIncrement(&m.nameless), false;
    slot[0x72] = 1;
    return true;
}
inline void WriteName(MapPlayer& m, BYTE* slot, const char* name) {
    BYTE* const text = Rd<BYTE*>(slot, 0x100);
    if (!text) return;
    BYTE* line = g_echo.base + kNoText;
    Call<void>(kSetText, &line, name, static_cast<int>(strlen(name)));
    Call<void>(kTextTakes, text + 0x360, &line);
    Call<void>(kFreeText, &line);
    if (BYTE* const signs = Global(kTextSigns)) {
        void* const* const ways = Rd<void* const*>(signs, 0);
        if (text[0x178]) reinterpret_cast<void (*)(BYTE*, BYTE*)>(ways[1])(signs, text + 0x170);
        reinterpret_cast<void (*)(BYTE*, BYTE*, BYTE*)>(ways[0])(signs, text + 0x360, text + 0x170);
    }
    Call<void>(kTextLays, text), Call<void>(kTextSizes, text);
    if (InterlockedIncrement(&m.named) == 1) Event("map: his name is under his icon for the first time");
}
inline void MapSlotHook(BYTE* hud, BYTE* slot, float seconds) {
    MapMan man;
    bool his = false;
    Guarded(&g_map.name_dead, "his name on the map", [&] { his = NameWanted(g_map, hud, slot, &man); });
    reinterpret_cast<void (*)(BYTE*, BYTE*, float)>(g_map.slot.call_original)(hud, slot, seconds);
    if (his) slot[0x72] = 0;
    if (his) Guarded(&g_map.name_dead, "his name on the map", [&] { WriteName(g_map, slot, man.name); });
}

inline bool MapBytes() {
    static const struct { uint32_t at; BYTE n, bytes[16]; } known[] = {
        {kMapFill, 16, {0x48, 0x89, 0x5C, 0x24, 0x10, 0x48, 0x89, 0x74, 0x24, 0x18, 0x57, 0x41, 0x54, 0x41, 0x55, 0x41}},
        {kMapSlot, 16, {0x48, 0x8B, 0xC4, 0x55, 0x56, 0x57, 0x41, 0x56, 0x48, 0x8D, 0x68, 0xB8, 0x48, 0x81, 0xEC, 0x28}},
        {kMapAdd, 16, {0x40, 0x55, 0x53, 0x56, 0x41, 0x56, 0x48, 0x8D, 0xAC, 0x24, 0x78, 0xFF, 0xFF, 0xFF, 0x48, 0x81}},
        {0x17C75ED, 12, {0x41, 0x8B, 0x4E, 0x10, 0x8B, 0xC1, 0xC1, 0xE8, 0x07, 0xA8, 0x01, 0x0F}},
        {0x17C631F, 7, {0x48, 0x8B, 0x81, 0x48, 0x04, 0x00, 0x00}},
        {0x17C632B, 5, {0x44, 0x0F, 0xB7, 0x60, 0x20}},
        {0x17DE768, 6, {0x8B, 0x87, 0x70, 0x9B, 0x03, 0x00}},
        {0x17DE753, 4, {0x44, 0x88, 0x6B, 0x72}},
        {0x17DE576, 16, {0x48, 0x8B, 0x46, 0x08, 0x48, 0x39, 0x03, 0x75, 0x0A, 0x0F, 0xB7, 0x46, 0x04, 0x66, 0x39, 0x43}},
        {0x17E1532, 7, {0x48, 0x81, 0xC2, 0xB0, 0x01, 0x00, 0x00}},
        {0x17CD6B2, 4, {0x4C, 0x89, 0x6D, 0xA8}},
        {0x17CDBF5, 6, {0xFF, 0x83, 0xA0, 0x00, 0x00, 0x00}},
        {0x17CD6B6, 7, {0x0F, 0xB6, 0x85, 0xE0, 0x00, 0x00, 0x00}},
        {0x17CDA59, 10, {0x0F, 0xB6, 0x85, 0xE8, 0x00, 0x00, 0x00, 0x88, 0x45, 0x27}},
        {0x17CB96C, 6, {0xC4, 0xC1, 0x7A, 0x10, 0x56, 0x54}},
        {0x17D2263, 8, {0x41, 0x80, 0xFE, 0x09, 0x75, 0x0C, 0x41, 0x3A}},
        {0x17E34CC, 4, {0x44, 0x38, 0x77, 0x72}},
        {0x17E3916, 4, {0x0F, 0xB6, 0x57, 0x72}},
        {0x17E3609, 7, {0x4C, 0x8B, 0xAF, 0x00, 0x01, 0x00, 0x00}},
        {0x17E3610, 7, {0x49, 0x8B, 0x8D, 0x60, 0x03, 0x00, 0x00}},
        {0x17E3684, 7, {0x45, 0x38, 0xB5, 0x78, 0x01, 0x00, 0x00}},
        {0x17E3690, 7, {0x49, 0x8D, 0x95, 0x70, 0x01, 0x00, 0x00}},
        {kTextTakes, 16, {0x48, 0x89, 0x5C, 0x24, 0x10, 0x57, 0x48, 0x83, 0xEC, 0x20, 0x48, 0x8B, 0xFA, 0x48, 0x8B, 0xD9}},
        {kTextLays, 14, {0x41, 0x57, 0x48, 0x83, 0xEC, 0x50, 0x48, 0x83, 0xB9, 0x28, 0x01, 0x00, 0x00, 0x00}},
        {kTextSizes, 14, {0x40, 0x56, 0x48, 0x83, 0xEC, 0x30, 0xC5, 0xF8, 0x29, 0x74, 0x24, 0x20, 0x48, 0x89}},
    };
    for (const auto& k : known)
        if (memcmp(g_echo.base + k.at, k.bytes, k.n)) return false;
    return true;
}
inline void PrepareMap(NearPage& page) {
    MapPlayer& m = g_map;
    m.on = false;
    if (!MapBytes()) return Event("map: the game's code differs: the other player is not shown on it");
    const size_t used = page.used;
    m.on = m.fill.Prepare(page, g_echo.base + kMapFill, reinterpret_cast<const void*>(&MapFillHook), 5) && m.slot.Prepare(page, g_echo.base + kMapSlot, reinterpret_cast<const void*>(&MapSlotHook), 5);
    if (!m.on) page.used = used, m.fill = {}, m.slot = {}, Event("map: no room for its hooks: the other player is not shown on it");
}
inline void OpenMap() {
    MapPlayer& m = g_map;
    if (!m.on || (m.fill.Enable() && m.slot.Enable())) return;
    m.slot.Disable(), m.fill.Disable(), m.on = false;
}
inline void CloseMap() {
    if (g_map.on) g_map.slot.Disable(), g_map.fill.Disable();
}
inline void LogMap() {
    const MapPlayer& m = g_map;
    if (g_log_now && g_two_pcs)
        g_log_now("on the map: %s%s | the map was open for pictures %ld, with his icon %ld, with his name %ld, his name not known %ld | the map showed another region %ld, the game hid all icons %ld%s",
                  !m.on ? "OFF (the game's code differs)" : m.dead ? "OFF AFTER A FAULT" : OffMapText(m.off), m.name_dead ? " (his name is OFF AFTER A FAULT)" : "", m.open, m.drawn, m.named, m.nameless, m.other_map,
                  m.refused, m.man[0].there && !m.open ? " | open the map to see him" : "");
}

}
