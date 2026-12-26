#pragma once

constexpr int kMmRoom = 340, kMmSlots = 256;
struct MmText { int users, hash, length, room; char text[80]; };
alignas(16) static BYTE g_mm_hud[0x3B400], g_mm_menu[0x9A00], g_mm_region[0x200], g_mm_res[0x800], g_mm_res2[0x400], g_mm_pic[0x100], g_mm_all[0x200], g_mm_curve[0x40];
alignas(16) static BYTE g_mm_list[kMmRoom * 0x90], g_mm_more[kMmRoom * 2 * 0x90], g_mm_words[kMmSlots][0x400];
static MmText g_mm_pool[600];
static int g_mm_fills, g_mm_draws, g_mm_wrong, g_mm_signs, g_mm_grown, g_mm_games, g_mm_lay, g_mm_size;
static bool g_mm_world;
static BYTE* const g_mm_c = g_mm_hud + 0x39B60;
static BYTE* MmSlotAt(int i) { return g_mm_hud + 0x1B0 + i * 0x230; }
static BYTE* MmEntry(int i) { return Rd<BYTE*>(g_mm_c, 0xA8) + i * 0x90; }
static int MmCount() { return Rd<int>(g_mm_c, 0xA0); }
template <class T> static void MmPut(BYTE* p, size_t at, T v) { memcpy(p + at, &v, sizeof(T)); }

static void MmMakeText(const char** t, const char* s, int n) {
    for (MmText& p : g_mm_pool)
        if (p.users == 1000) {
            p.users = 1001, p.hash = -1, p.length = n, p.room = 64, memcpy(p.text, s, static_cast<size_t>(n)), p.text[n] = 0;
            return void(*t = p.text);
        }
    ++g_mm_wrong;
}
static void MmDropText(const char** t) { --reinterpret_cast<int*>(const_cast<char*>(*t) - 16)[0]; }
static int MmTextsHeld() {
    int n = 0;
    for (const MmText& p : g_mm_pool) n += p.users - 1000;
    return n;
}
struct MmSigns { void (*take)(void*, const char**, BYTE*); void (*back)(void*, BYTE*); };
static void MmTake(void*, const char** text, BYTE* place) { g_mm_wrong += place[8] || !*text, place[8] = 1, ++g_mm_signs; }
static void MmBack(void*, BYTE* place) { g_mm_wrong += !place[8], place[8] = 0, --g_mm_signs; }
static const MmSigns g_mm_sign_ways = {&MmTake, &MmBack};
static const MmSigns* g_mm_signer = &g_mm_sign_ways;
static void MmLays(BYTE* text) { g_mm_wrong += !text[0x178], ++g_mm_lay; }
static void MmSizes(BYTE*) { ++g_mm_size; }
static const char* MmWords(int slot) { return Rd<const char*>(g_mm_words[slot], 0x360); }
static bool MmSeen(int slot) { return g_mm_words[slot][0x15E] != 0; }

static void MmGameSets(BYTE* text, const char* words) {
    if (!strcmp(Rd<const char*>(text, 0x360), words)) return;
    const char* t = nullptr;
    MmMakeText(&t, words, static_cast<int>(strlen(words)));
    reinterpret_cast<void (*)(BYTE*, const char**)>(g_img + 0xA3940)(text + 0x360, &t), MmDropText(&t);
    if (text[0x178]) MmBack(nullptr, text + 0x170);
    MmTake(nullptr, reinterpret_cast<const char**>(text + 0x360), text + 0x170);
}
static void MmDraw(BYTE* hud, BYTE* slot, float seconds) {
    g_mm_wrong += hud != g_mm_hud || seconds != 0.016f, ++g_mm_draws;
    if (!slot[0x29]) return;
    if (!slot[0x28]) {
        if (++slot[0x2A] > 3) return void((Rd<BYTE*>(slot, 0x100)[0x15E] = 0, memset(slot, 0, 0x100)));
        slot[0x29] = 5;
    } else slot[0x29] = 2, slot[0x2A] = 0;
    BYTE* const text = Rd<BYTE*>(slot, 0x100);
    char metres[16];
    _snprintf_s(metres, _TRUNCATE, "%dm", static_cast<int>(Rd<float>(slot, 0x74)));
    if (slot[0x72]) MmGameSets(text, metres);
    text[0x15E] = slot[0x72];
}
static void MmFill(BYTE* c) {
    g_mm_wrong += c != g_mm_c, ++g_mm_fills;
    for (int i = 0; i < g_mm_games; ++i) {
        BYTE* const e = MmEntry(i);
        memset(e, 0, 0x90);
        MmPut<int>(e, 0, i), MmPut<uint16_t>(e, 4, 0x2D), MmPut<uint64_t>(e, 8, 0x5000u + static_cast<unsigned>(i)), MmPut<float>(e, 0x30, 100.0f + static_cast<float>(i));
        MmPut<float>(e, 0x54, i ? static_cast<float>(i) * 50 : 4.0f), e[0x87] = 5, MmPut<uint64_t>(e, 0x68, ~0ull), MmPut<int>(e, 0x78, 0);
    }
    MmPut<int>(c, 0xA0, g_mm_games), MmPut<uint16_t>(c, 0xB0, static_cast<uint16_t>(g_mm_games));
}
static BYTE* MmGrow(BYTE* old, size_t bytes) {
    ++g_mm_grown, g_mm_wrong += bytes > sizeof(g_mm_more);
    memcpy(g_mm_more, old, static_cast<size_t>(MmCount()) * 0x90);
    return g_mm_more;
}
static bool MmAddsNothing(BYTE*, uint16_t, const float*, BYTE*, uint64_t, BYTE*, BYTE, BYTE, uint16_t) { return true; }

static int g_mm_hovered;
static int g_mm_metres;
static bool MmSeenAnywhere(const char* words) {
    for (int i = 0; i < kMmSlots; ++i)
        if (MmSeen(i) && !strcmp(MmWords(i), words)) return true;
    return false;
}
static void MmPicture() {
    MmPut<int>(g_mm_c, 0xA0, 0);
    reinterpret_cast<void (*)(BYTE*)>(g_img + kMapFill)(g_mm_c);
    const bool map = Rd<uint32_t>(g_mm_c, 0x10) >> 7 & 1;
    for (int i = 0; map && i < MmCount() && i < kMmRoom; ++i)
        if (reinterpret_cast<bool (*)(BYTE*, BYTE*, float)>(g_img + 0x17CBE20)(g_mm_c, MmEntry(i), Rd<float>(MmEntry(i), 0x54)))
            MmEntry(i)[0x66] = 1, g_mm_hovered += Rd<BYTE*>(MmEntry(i), 8) == g_map_tag[0];
    for (int i = 0; i < kMmSlots; ++i) MmSlotAt(i)[0x28] = 0;
    for (int i = 0; i < MmCount() && i < kMmSlots; ++i) {
        const BYTE* const e = MmEntry(i);
        BYTE *slot = nullptr, *free = nullptr;
        for (int k = 0; k < kMmSlots && !slot; ++k) {
            BYTE* const s = MmSlotAt(k);
            if (s[0x28]) continue;
            if (s[0x29] && Rd<uint64_t>(s, 0) == Rd<uint64_t>(e, 8) && Rd<uint16_t>(s, 8) == Rd<uint16_t>(e, 4)) slot = s;
            else if (!free && !s[0x29]) free = s;
        }
        if (!slot && !(slot = free)) continue;
        MmPut(slot, 0, Rd<uint64_t>(e, 8)), MmPut(slot, 8, Rd<uint16_t>(e, 4)), slot[0x28] = 1, slot[0x29] = slot[0x29] ? slot[0x29] : 1;
        MmPut<float>(slot, 0x74, map ? 0.0f : 123.0f), slot[0x72] = map ? 0 : 1;
        MmPut<BYTE*>(slot, 0x100, g_mm_words[(slot - MmSlotAt(0)) / 0x230]);
    }
    for (int i = 0; i < kMmSlots; ++i) reinterpret_cast<void (*)(BYTE*, BYTE*, float)>(g_img + kMapSlot)(g_mm_hud, MmSlotAt(i), 0.016f);
    g_mm_metres += map && MmSeenAnywhere("0m");
}
static int MmHis() {
    for (int i = 0; i < MmCount() && i < kMmRoom; ++i)
        if (Rd<BYTE*>(MmEntry(i), 8) == g_map_tag[0]) return i;
    return -1;
}
static int MmHisSlot() {
    for (int i = 0; i < kMmSlots; ++i)
        if (MmSlotAt(i)[0x29] && Rd<BYTE*>(MmSlotAt(i), 0) == g_map_tag[0]) return i;
    return -1;
}
static void MmFlags(uint32_t f) { MmPut(g_mm_c, 0x10, f); }
static char g_mm_log[1100];
static void MmHear(const char* fmt, ...) {
    va_list ap;
    va_start(ap, fmt), _vsnprintf_s(g_mm_log, _TRUNCATE, fmt, ap), va_end(ap);
}

static void MapnameRehearsal(BYTE* img) {
    void* const fill_was = g_map.fill.call_original;
    void* const slot_was = g_map.slot.call_original;
    {
        static NearPage page;
        page.mem = static_cast<BYTE*>(VirtualAlloc(nullptr, NearPage::kSize, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
        const bool was = g_map.on;
        const Detour fill = g_map.fill, slot = g_map.slot;
        CloseMap();
        page.used = 0, PrepareMap(page);
        int left = 0, tried = 0;
        for (uint32_t at : {0x17C6061u, 0x17E2D74u, 0x17CD3E1u, 0x17C75EEu, 0x17C6322u, 0x17C632Fu, 0x17DE76Au, 0x17DE755u, 0x17DE579u, 0x17E1535u, 0x17CD6B4u, 0x17CDBF7u, 0x17CD6B9u, 0x17CDA5Cu, 0x17CB971u,
                            0x17E34CFu, 0x17E3919u, 0x17E360Cu, 0x17E3613u, 0x17E3687u, 0x17E3693u, 0xA3945u, 0x788C52u, 0x788A12u, 0x17D2266u}) {
            DWORD old;
            VirtualProtect(img + at, 1, PAGE_EXECUTE_READWRITE, &old), img[at] ^= 1;
            ++tried, left += !MapBytes();
            img[at] ^= 1, VirtualProtect(img + at, 1, old, &old);
        }
        const bool same = MapBytes();
        g_map.fill = fill, g_map.slot = slot, g_map.on = was, OpenMap();
        Check(was && g_map.on && same && left == tried, "map: the game's code is as it was read; one byte that differs in any of 25 places, and only this part stays off");
        VirtualFree(page.mem, 0, MEM_RELEASE);
    }

    struct Kept { uint32_t at; BYTE was[14]; } kept[] = {{kSetText, {}}, {kFreeText, {}}, {kTextLays, {}}, {kTextSizes, {}}, {0x17C5110, {}}, {0xE1D70, {}}, {kMapAdd, {}}, {kReadCurve, {}}};
    for (Kept& k : kept) memcpy(k.was, img + k.at, 14);
    void *const all_was = Rd<void*>(img, 0x623E4C0), *const signs_was = Rd<void*>(img, kTextSigns), *const cards_was = Rd<void*>(img, 0x623E670);
    SetGlobal(0x623E4C0, g_mm_all), SetGlobal(kTextSigns, &g_mm_signer), SetGlobal(0x623E670, nullptr);
    StandIn(kSetText, reinterpret_cast<const void*>(&MmMakeText)), StandIn(kFreeText, reinterpret_cast<const void*>(&MmDropText));
    StandIn(kTextLays, reinterpret_cast<const void*>(&MmLays)), StandIn(kTextSizes, reinterpret_cast<const void*>(&MmSizes));
    StandIn(0x17C5110, reinterpret_cast<const void*>(+[](float* place, float*) { place[0] = place[1] = place[2] = 0; }));
    StandIn(kReadCurve, reinterpret_cast<const void*>(+[](const BYTE*, float) { return 30.0f; }));
    StandIn(0xE1D70, reinterpret_cast<const void*>(&MmGrow));
    g_map.fill.call_original = reinterpret_cast<void*>(&MmFill), g_map.slot.call_original = reinterpret_cast<void*>(&MmDraw);

    for (MmText& p : g_mm_pool) p.users = 1000;
    for (auto& w : g_mm_words) MmPut<BYTE*>(w, 0x360, img + kNoText);
    MmPut<BYTE*>(g_mm_res, 0x750, g_mm_res2);
    for (int i = 0; i < 0xE6; ++i) MmPut<BYTE*>(g_mm_res, 0x20 + static_cast<size_t>(i) * 8, g_mm_pic);
    for (int i = 0xE6; i < 0x12F; ++i) MmPut<BYTE*>(g_mm_res2, static_cast<size_t>(i) * 8 - 0x710, g_mm_pic);
    MmPut<BYTE*>(g_mm_region, 0xF0, g_mm_curve), MmPut<uint16_t>(g_mm_region, 0x20, 200);
    MmPut<BYTE*>(g_mm_menu, 0x448, g_mm_region), g_mm_menu[0x20] = 1;
    MmPut<BYTE*>(g_mm_c, 8, g_mm_menu), MmPut<BYTE*>(g_mm_c, 0x98, g_mm_res), MmPut<BYTE*>(g_mm_c, 0xA8, g_mm_list), MmPut<int>(g_mm_c, 0xA4, kMmRoom);
    constexpr uint32_t kOpen = 1u << 7;

    MapPlayer& m = g_map;
    const auto fresh = [&] { m.man[0] = {}, m.noted = 0, m.off = OffMap::NoLine, m.dead = m.name_dead = 0, m.open = m.drawn = m.other_map = m.refused = m.named = m.nameless = 0; };
    fresh();
    constexpr uint32_t kIn = 200 | kWordHere;
    MapIn in = {true, true, kIn, kIn, 100 * kSecond, 100 * kSecond, 100 * kSecond, {1500.5, -2300.25, 88}, "Lou \xE5\xB1\xB1"};
    const auto later = [&](double x) { in.now += 16000, in.word_at = in.moment_at = in.now, in.at[0] = x; MapStep(m, in); };

    {
        struct { const char* what; OffMap want; void (*change)(MapIn&); } cases[] = {
            {"here", OffMap::No, [](MapIn&) {}},
            {"no line", OffMap::NoLine, [](MapIn& i) { i.open = false; }},
            {"no word yet", OffMap::NoNews, [](MapIn& i) { i.word_at = 0; }},
            {"an old word", OffMap::NoNews, [](MapIn& i) { i.word_at -= kWordFor + 1; }},
            {"he loads", OffMap::NoWorld, [](MapIn& i) { i.his |= kWordNoSteps; }},
            {"he is on the title", OffMap::NoWorld, [](MapIn& i) { i.his &= ~static_cast<uint32_t>(kWordHere); }},
            {"I am on the title", OffMap::MeGone, [](MapIn& i) { i.world = false; }},
            {"he changes region", OffMap::Moving, [](MapIn& i) { i.his |= kWordMoving; }},
            {"I change region", OffMap::Moving, [](MapIn& i) { i.mine |= kWordMoving; }},
            {"another region", OffMap::OtherRegion, [](MapIn& i) { i.his = 100 | kWordHere; }},
            {"a region nobody knows", OffMap::OtherRegion, [](MapIn& i) { i.his = i.mine = kNoArea | kWordHere; }},
            {"an old moment", OffMap::NoPlace, [](MapIn& i) { i.moment_at -= kMomentFor + 1; }},
            {"a place that is no number", OffMap::NoPlace, [](MapIn& i) { i.at[1] = sqrt(-1.0); }},
            {"a place outside every world", OffMap::NoPlace, [](MapIn& i) { i.at[2] = 1e9; }},
            {"his pause", OffMap::No, [](MapIn& i) { i.his |= kWordStands; }},
            {"my pause", OffMap::No, [](MapIn& i) { i.mine |= kWordStands; }},
            {"a cutscene before any place", OffMap::NoPlace, [](MapIn& i) { i.his |= kWordScene; }},
        };
        bool right = true;
        for (auto& c : cases) {
            fresh();
            MapIn i = in;
            c.change(i), MapStep(m, i);
            if (m.off != c.want || m.man[0].there != (c.want == OffMap::No)) right = false, printf("      (%s: %s)\n", c.what, OffMapText(m.off));
        }
        Check(right, "map: he is on it exactly while he is in the world in my region and his place is fresh and makes sense; a pause of either does not take him off");
        fresh(), MapStep(m, in);
        MapIn i = in;
        i.his |= kWordScene, i.moment_at -= 10 * kSecond, i.at[0] = 5, MapStep(m, i);
        const bool stays = m.man[0].there && m.man[0].at[0] == 1500.5f;
        i.his = 100 | kWordHere, MapStep(m, i), i.his = kIn | kWordScene, MapStep(m, i);
        Check(stays && !m.man[0].there, "map: in a cutscene or a room of his he stays where he was last; a place from before another region is not used again");
    }

    fresh(), g_mm_games = 5, MmFlags(kOpen), later(1500.5), MmPicture();
    int at = MmHis();
    const BYTE* e = MmEntry(at < 0 ? 0 : at);
    Check(at == 5 && MmCount() == 6 && Rd<uint16_t>(e, 4) == 0xF9 && !Rd<uint16_t>(e, 6) && !Rd<uint64_t>(e, 0x10) && !Rd<uint64_t>(e, 0x18) && e[0x87] == 9 && Rd<float>(e, 0x30) == 1500.5f &&
              Rd<float>(e, 0x34) == -2300.25f && Rd<float>(e, 0x38) == 88 && m.drawn == 1,
          "map: the game's own function puts one icon at his place: a porter's, with no marker behind it, with the rank of my own icon");
    bool moves = true;
    for (int i = 0; i < 50; ++i) later(1500 + i), MmPicture(), moves = moves && MmHis() == 5 && MmCount() == 6 && Rd<float>(MmEntry(5), 0x30) == 1500.0f + static_cast<float>(i);
    Check(moves, "map: it moves with him, and there is never a second one");
    {
        const float place[4] = {1549, -2300.25f, 88, 0};
        memcpy(g_mm_c + 0x50, place, 16);
        g_mm_hovered = 0;
        MmPicture();
        const bool other = MmEntry(0)[0x66] == 1;
        const bool his = reinterpret_cast<bool (*)(BYTE*, BYTE*, float)>(img + 0x17CBE20)(g_mm_c, MmEntry(5), 0.0f);
        if (!other || !his || g_mm_hovered) printf("      (the game's %d, his at no distance %d, his %d)\n", other, his, g_mm_hovered);
        Check(other && his && !g_mm_hovered && !MmEntry(5)[0x66], "map: with the cursor right on him the game finds its own icons and never his: nothing to select, to travel to or to route to");
        struct { BYTE map, more[7]; BYTE* res; } order = {1, {}, g_mm_res};
        const auto first = [&](BYTE* a, BYTE* b) { return reinterpret_cast<bool (*)(void*, BYTE*, BYTE*)>(img + 0x17D1F30)(&order, a, b); };
        Check(MmHis() == 5 && first(MmEntry(5), MmEntry(0)) && !first(MmEntry(0), MmEntry(5)), "map: in the game's own order he comes before icons that are nearer to the cursor: a map with too many icons still shows him");
    }
    {
        g_mm_games = kMmRoom - 1, MmPut<int>(g_mm_c, 0xA4, kMmRoom - 1), g_mm_grown = 0;
        MmPicture();
        Check(g_mm_grown == 1 && MmCount() == kMmRoom && MmHis() == kMmRoom - 1 && Rd<float>(MmEntry(kMmRoom - 1), 0x54) > 1e20f, "map: the game's list is full: the game makes it longer, and his icon is found where it went");
        g_mm_games = 5, MmPut<BYTE*>(g_mm_c, 0xA8, g_mm_list), MmPut<int>(g_mm_c, 0xA4, kMmRoom);
        for (int i = 0; i < 8; ++i) MmPicture();
    }

    int s = MmHisSlot();
    Check(s >= 0 && MmSeen(s) && !strcmp(MmWords(s), "Lou \xE5\xB1\xB1") && m.named > 0, "map: his name stands under his icon, also in letters that are not ours");
    int others = 0;
    for (int i = 0; i < kMmSlots; ++i) others += i != s && MmSeen(i);
    Check(!others, "map: no other icon on the map gets a text");
    in.name = nullptr, later(1500), MmPicture();
    const bool plain = MmHis() == 5 && !MmSeen(MmHisSlot());
    in.name = "Sam", later(1500), MmPicture();
    Check(plain && MmSeen(MmHisSlot()) && !strcmp(MmWords(MmHisSlot()), "Sam"), "map: while his name is not known the icon stands alone; it comes when it is known");

    const auto none = [&](const char* what) {
        MmPicture();
        const bool gone = MmHis() < 0 && MmCount() == g_mm_games && !MmSeenAnywhere("Sam");
        if (!gone) printf("      (still there: %s)\n", what);
        for (int i = 0; i < 6; ++i) MmPicture();
        return gone && MmHisSlot() < 0;
    };
    const auto back = [&] { later(1500), MmPicture(); return MmHis() == 5 && MmSeenAnywhere("Sam"); };
    bool goes = true, comes = true;
    in.open = false, later(1500), goes = none("the line is over") && goes, in.open = true, comes = back() && comes;
    in.his = 100 | kWordHere, later(1500), goes = none("another region") && goes, in.his = kIn, comes = back() && comes;
    in.world = false, later(1500), goes = none("my title") && goes, in.world = true, comes = back() && comes;
    Check(goes && comes, "map: he leaves, goes to another region, or I go to the title: the very next picture has neither icon nor name, and he comes back");
    MmPut<uint16_t>(g_mm_region, 0x20, 100), later(1500);
    MmPicture();
    const bool at_once = MmHis() < 0 && MmCount() == 5;
    for (int i = 0; i < 6; ++i) MmPicture();
    const bool foreign = at_once && none("the map of another region") && m.other_map > 0;
    MmPut<uint16_t>(g_mm_region, 0x20, 200);
    MmPut<BYTE*>(g_mm_menu, 0x448, nullptr), later(1500), MmPicture();
    const bool own = MmHis() == 5;
    MmPut<BYTE*>(g_mm_menu, 0x448, g_mm_region);
    Check(foreign && own && back(), "map: a map that shows another region does not show him");
    g_time_ahead += g_echo.freq * 4;
    const bool stale = none("no step for four seconds");
    Check(stale && back(), "map: when the game takes no more steps he does not stay on the map");
    MmFlags(kOpen | 1u << 10);
    const bool special = none("the picture without players");
    MmFlags(kOpen), MmPut<uint32_t>(g_mm_all, 0x168, 1u << 15);
    const LONG refused = m.refused;
    MmPicture();
    const bool hidden = MmHis() < 0 && MmCount() == 5 && m.refused == refused + 1 && !m.dead;
    MmPut<uint32_t>(g_mm_all, 0x168, 0);
    Check(special && hidden && back(), "map: where the game hides my own icon or all of them it hides his too");

    {
        const bool before = back();
        bool quiet = true;
        MmFlags(0);
        const LONG open = m.open, named = m.named;
        for (int i = 0; i < 8; ++i) MmPicture(), quiet = quiet && MmHis() < 0 && MmCount() == 5 && !MmSeenAnywhere("Sam");
        bool metres = true;
        for (int i = 0; i < 5; ++i) metres = metres && MmSeen(i) && !strcmp(MmWords(i), "123m");
        Check(before && quiet && m.open == open && m.named == named, "map: in the world there is neither icon nor name: no name tag, no compass mark, also not while his icon still fades");
        MmFlags(kOpen), later(1500), MmPicture();
        const int his = MmHisSlot();
        MmFlags(0);
        for (int i = 0; i < 8; ++i) MmPicture();
        g_mm_games = 6, MmPicture();
        Check(metres && his == 5 && MmSeen(his) && !strcmp(MmWords(his), "123m"), "map: the place his icon had on the screen is used again by the game, with the game's own text");
        g_mm_games = 5;
    }

    {
        for (int i = 0; i < 8; ++i) MmPicture();
        const auto kinds = [] { int n = 0; for (auto& w : g_mm_words) n += w[0x178] != 0; return n; };
        int icons = 0, left = 0;
        for (int i = 0; i < 100; ++i) {
            in.open = i % 7 != 3, MmFlags(kOpen);
            for (int k = 0; k < 6; ++k) later(1500 + k), MmPicture(), icons += MmHis() >= 0;
            MmFlags(0);
            for (int k = 0; k < 6; ++k) MmPicture();
            left += MmHisSlot() >= 0 || MmHis() >= 0;
        }
        in.open = true;
        int holding = 0;
        for (auto& w : g_mm_words) holding += Rd<BYTE*>(w, 0x360) != img + kNoText;
        const int held = MmTextsHeld();
        Check(icons == 86 * 6 && !left, "map: opened and closed a hundred times: he is on it each time he is there, and nothing of him is left when it closes");
        if (held != holding || g_mm_signs != kinds() || g_mm_wrong) printf("      (texts held %d of %d, letters %d of %d, wrong %d)\n", held, holding, g_mm_signs, kinds(), g_mm_wrong);
        Check(held == holding && g_mm_signs == kinds() && !g_mm_wrong && g_mm_lay == g_mm_size, "map: and every text and every letter that was taken was given back");
    }

    {
        const LONG off_was = g_echo.off;
        MmFlags(kOpen), later(1500), MmPicture();
        const int his = MmHisSlot();
        const int fills = g_mm_fills, draws = g_mm_draws;
        BYTE* const text = Rd<BYTE*>(MmSlotAt(his), 0x100);
        SetGlobal(kTextSigns, reinterpret_cast<void*>(0x10));
        in.name = "Lou", later(1500), MmPicture(), MmPicture(), SetGlobal(kTextSigns, &g_mm_signer), MmPicture();
        Check(m.name_dead && !m.dead && MmHis() == 5 && !text[0x15E] && !g_echo.off, "map: a fault while his name is written: from the next picture on the icon stands alone, and nothing else stops");
        MmPut<BYTE*>(g_mm_c, 8, reinterpret_cast<BYTE*>(0x10));
        reinterpret_cast<void (*)(BYTE*)>(img + kMapFill)(g_mm_c);
        MmPut<BYTE*>(g_mm_c, 8, g_mm_menu), MmPicture();
        Check(m.dead && MmHis() < 0 && MmCount() == 5 && g_mm_fills == fills + 5 && g_mm_draws == draws + 4 * kMmSlots && !g_echo.off, "map: a fault while the icon is added: only the icon is gone, the game's own list and drawing go on");
        g_echo.off = off_was;
        fresh(), in.name = "Sam";
        for (int i = 0; i < 6; ++i) MmPicture();
        StandIn(kMapAdd, reinterpret_cast<const void*>(&MmAddsNothing));
        later(1500), MmPicture();
        const bool stops = m.dead && MmCount() == 5 && Rd<float>(MmEntry(4), 0x54) == 200.0f;
        PutBack(img + kMapAdd, kept[6].was, 14);
        Check(!g_mm_metres, "map: never a number of metres where his name was, not even while his icon fades");
        Check(stops, "map: an icon that did not go where the mod looks for it could be selected: the part stops itself, and no icon of the game is changed");
    }

    {
        fresh();
        static volatile LONG stop;
        static volatile LONG mixed, looks;
        stop = mixed = looks = 0, m.noted = Now();
        const HANDLE reader = CreateThread(nullptr, 0, [](void*) -> DWORD {
            while (!stop) {
                MapMan w;
                if (!MapManNow(g_map, 0, &w)) continue;
                InterlockedIncrement(&looks);
                if (strcmp(w.name, w.at[0] == 1 ? "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa" : "bbbbbbbbbbbb")) InterlockedIncrement(&mixed);
            }
            return 0;
        }, nullptr, 0, nullptr);
        for (int i = 0; i < 200000 || (looks < 1000 && i < 20000000); ++i) in.name = i & 1 ? "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa" : "bbbbbbbbbbbb", in.at[0] = i & 1, MapStep(m, in);
        stop = 1, WaitForSingleObject(reader, INFINITE), CloseHandle(reader);
        Check(!mixed && looks >= 1000, "map: his place and his name are read whole while my step writes them");
        in.name = "Sam", in.at[0] = 1500;
    }

    {
        static Line line;
        Line* const play_was = g_net.play;
        const bool two_was = g_two_pcs, open_was = g_pair.open, title_was = g_echo.on_title;
        void* const model_was = g_echo.sam_model;
        void* const entity_was = g_echo.sam_entity;
        const auto phase_was = g_leave.phase;
        const LONG64 bits_was = g_echo.s.bits0, count_was = g_echo.ring_count;
        static PoseRecord pose_was;
        pose_was = g_echo.ring[0];
        const PlayerName name_was = g_names.his[0];
        static BYTE region[0x100];
        void* const area_was = Rd<void*>(img, kAreaCoordinator);
        region[0xA8] = 1, MmPut<uint16_t>(region, 0x50, 200), SetGlobal(kAreaCoordinator, region);
        static BYTE body[0x200];
        g_echo.sam_model = body, g_echo.sam_entity = body, g_echo.on_title = false, g_leave.phase = LeavePhase::Idle, g_echo.s.bits0 = 0;
        g_net.play = &line, line.state = LineState::Open, line.ready = true, line.his_word = kIn, g_pair.open = true;
        const double place[3] = {-700.5, 12, 3.25};
        g_echo.ring_count = 1, memcpy(g_echo.ring[0].transform, place, 24);
        g_names.his[0] = {}, g_names.his[0].state = 2, strcpy_s(g_names.his[0].text, "Lou3");
        const auto step = [&](bool world) { line.his_word_at = ToMicro(Now()), g_echo.ring[0].qpc = Now(), MapStep(world); return m.man[0].there; };
        fresh(), g_two_pcs = true;
        const bool there = step(true) && m.man[0].at[0] == -700.5f && m.man[0].at[2] == 3.25f && m.man[0].area == 200 && !strcmp(m.man[0].name, "Lou3");
        g_names.his[0].state = 1;
        const bool no_name = step(true) && !m.man[0].name[0];
        const bool world = !step(false) && step(true);
        g_leave.phase = LeavePhase::Save;
        const bool out = !step(true);
        g_leave.phase = LeavePhase::Idle, g_two_pcs = false;
        const bool alone = !step(true);
        g_two_pcs = true, line.state = LineState::Calling;
        const bool nobody = !step(true);
        Check(there && no_name && world && out, "map: his place comes from the newest moment of his, his name from the join line; while I leave (and its save is written) he is not on it");
        Check(alone && nobody, "map: with one PC, and with nobody there, nothing is ever added");
        g_net.play = play_was, g_two_pcs = two_was, g_pair.open = open_was, g_echo.on_title = title_was, g_echo.sam_model = model_was, g_echo.sam_entity = entity_was, g_leave.phase = phase_was;
        g_echo.s.bits0 = bits_was, g_echo.ring_count = count_was, g_echo.ring[0] = pose_was, g_names.his[0] = name_was, SetGlobal(kAreaCoordinator, area_was);

        const auto log_was = g_log_now;
        fresh(), in.name = "Zebra", later(1500), MmFlags(kOpen), MmPicture(), MmPicture();
        g_two_pcs = true, g_log_now = &MmHear, g_mm_log[0] = 0, LogMap();
        const bool says = strstr(g_mm_log, "on the map: he is on it") && strstr(g_mm_log, "pictures 2, with his icon 2") && strstr(g_mm_log, "with his name 2") && !strstr(g_mm_log, "Zebra") && strlen(g_mm_log) < 600;
        if (!says) printf("      (%s)\n", g_mm_log);
        g_two_pcs = false, g_mm_log[0] = 0, LogMap();
        const bool silent = !g_mm_log[0];
        g_two_pcs = two_was, g_log_now = log_was;
        Check(says && silent, "map: the log says how often he was drawn and why not, and never his name");
    }

    for (Kept& k : kept) PutBack(img + k.at, k.was, 14);
    SetGlobal(0x623E4C0, all_was), SetGlobal(kTextSigns, signs_was), SetGlobal(0x623E670, cards_was);
    fresh(), g_map.fill.call_original = fill_was, g_map.slot.call_original = slot_was;
}
