// Includes code from Stranded Together 2 by TrollTaylor, https://github.com/TrollTaylor/stranded-together-2 (changed)
// Copyright (C) 2026 TrollTaylor and contributors
// and from Wilder Together by VectorMan896, GPL-3.0 (changed): the layout of the game's own markers, icons without a marker behind them, the entry to the marker lookup, routes.
#pragma once

namespace ds2coop {

constexpr int kMarkTable = 41, kMarkRows = 100, kMarkSets = 5, kMarkPoints = 20, kMarkBytes = 0x70, kMarkPictures = kMarkSets * 11;
constexpr uint32_t kMarkManager = 0x623E638, kMarkPool = 0x7620, kMarkHidden = 0x763F, kMarkFind = 0xC05BA0, kGameBits = 0x623E4C0, kScreenHas = 0x1469610, kMapData = 0x169F9B0, kLinesUpdate = 0x18806D0,
                   kLineDraw = 0x1881240, kArrowsUpdate = 0xC0D190, kMarkBits = 0x7638, kMarkArrows = 0x7A50;
constexpr uint16_t kMarkIcon = 0x110;
constexpr int kLineMost = 0x60;
constexpr int kMarksInWorld = 20;
constexpr double kMarkLook = .5;
constexpr uint64_t kMarkTag = 0x4D4B50 | static_cast<uint64_t>(kSeat);

struct MarkRow {
    BYTE state, rest[3];
    BYTE set, point, number, none;
    uint16_t area, spare;
    float at[3];
};
static_assert(sizeof(MarkRow) == 24 && offsetof(MarkRow, set) == 4);
struct MarkShown { float at[3]; BYTE set, point, number; bool lone; };
struct HisMarks {
    volatile LONG on_map = 0, in_world = 0;
    LONG count = 0;
    volatile LONG routes = 0;
    MarkShown shown[kMarkRows] = {};
    MarkRow mine[kMarkRows] = {}, his[kMarkRows] = {};
    SRWLOCK lock = SRWLOCK_INIT;
    LONG64 noted = 0, looked = 0;
    uint16_t area = 0;
    char name[64] = {};
    Detour find, lines, arrows;
    BYTE* gate = nullptr;
    volatile LONG dead = 0, lines_dead = 0, arrows_dead = 0, refused = 0, no_room = 0, pictures = 0, drawn = 0;
    int told = 0, had = 0;
    bool on = false, lines_on = false, arrows_on = false;
};
inline HisMarks g_his_marks;
struct alignas(16) LinePiece { float from[4], to[4], colour[4]; };
struct LinePieces { int count, room; const LinePiece* first; };

inline bool GoodMark(const MarkRow& r) {
    if (r.set >= kMarkSets || r.point >= kMarkPoints || r.number > 10) return false;
    for (const float v : r.at)
        if (!(fabsf(v) < 1e5f)) return false;
    return true;
}
inline void MarksTell(HisMarks& s, bool world, uint16_t area) {
    const BYTE* const all = world ? Global(kMarkManager) : nullptr;
    const BYTE* const pool = all ? Rd<const BYTE*>(all, kMarkPool) : nullptr;
    s.told = 0;
    for (int i = 0; i < kMarkRows; ++i) {
        MarkRow now = {};
        if (pool) {
            const BYTE* const m = pool + i * kMarkBytes;
            now.set = m[0x60], now.point = m[0x61], now.number = m[0x62], now.area = Rd<uint16_t>(m, 0x2A), memcpy(now.at, m + 0x10, 12);
            if (now.area == 0xFFFF) now.area = area;
            if (!(m[0x30] & 1) || m[0x41] || !GoodMark(now)) now = {};
            else now.state = 2, ++s.told;
        }
        if (memcmp(&s.mine[i], &now, sizeof(now))) s.mine[i] = now;
    }
}

inline bool MarkIsMine(const HisMarks& s, const MarkRow& his) {
    for (const MarkRow& m : s.mine)
        if (m.state == 2 && m.area == his.area && fabsf(m.at[0] - his.at[0]) < .5f && fabsf(m.at[1] - his.at[1]) < .5f) return true;
    return false;
}
inline void MarksChoose(HisMarks& s, bool world, uint16_t area) {
    static MarkShown now[kMarkRows];
    int n = 0, in_set[kMarkSets] = {};
    if (world && !BrokenOnPurpose(kBreakMarks))
        for (const MarkRow& r : s.his)
            if (r.state == 2 && r.area == area && !MarkIsMine(s, r)) now[n++] = {{r.at[0], r.at[1], r.at[2]}, r.set, r.point, r.number, false}, ++in_set[r.set];
    const auto before = [](const MarkShown& a, const MarkShown& b) { return a.set != b.set ? a.set < b.set : a.point < b.point; };
    for (int i = 1; i < n; ++i)
        for (int k = i; k > 0 && before(now[k], now[k - 1]); --k) { const MarkShown x = now[k]; now[k] = now[k - 1], now[k - 1] = x; }
    for (int i = 0; i < n; ++i) now[i].lone = in_set[now[i].set] == 1;
    if (n != s.had) Event("markers: of the other player's %d are to be seen here", n), s.had = n;
    AcquireSRWLockExclusive(&s.lock);
    memcpy(s.shown, now, sizeof(MarkShown) * static_cast<size_t>(n)), s.count = n, s.area = area, s.noted = Now();
    strncpy_s(s.name, g_names.his[0].state == 2 ? g_names.his[0].text : "", _TRUNCATE);
    ReleaseSRWLockExclusive(&s.lock);
}
inline void MarksStep(bool world) {
    HisMarks& s = g_his_marks;
    const LONG64 now = Now();
    if (!s.on || now - s.looked < static_cast<LONG64>(g_echo.freq * kMarkLook)) return;
    s.looked = now;
    Guarded(&s.dead, "the other player's markers", [&] {
        const SkyIn line = SkyInNow(world && g_echo.sam_model);
        const uint16_t area = static_cast<uint16_t>(line.mine & 0xFFFF);
        const bool here = line.world && area != kNoArea && g_two_pcs;
        MarksTell(s, here, area), MarksChoose(s, here && line.open, area);
    });
}
inline int MarksNow(HisMarks& s, MarkShown* out, uint16_t* area) {
    AcquireSRWLockShared(&s.lock);
    const int n = Now() - s.noted < g_echo.freq * 3 ? s.count : 0;
    memcpy(out, s.shown, sizeof(MarkShown) * static_cast<size_t>(n)), *area = s.area;
    ReleaseSRWLockShared(&s.lock);
    return n;
}

inline bool ScreenHas(BYTE bit) { return Call<bool>(kScreenHas, bit); }
inline bool OwnMarksHidden() {
    const BYTE *const bits = Global(kGameBits), *const all = Global(kMarkManager);
    return !bits || !all || (Rd<uint32_t>(bits, 0x168) & 0x100020) || ScreenHas(0x16) || (all[kMarkHidden] & 1);
}
inline bool MapHasMarks(BYTE mode, uint32_t more) {
    if (mode == 7 || mode == 9) return more >> 5 & 1;
    return mode > 32 || !(0x103010405ull >> mode & 1);
}
inline uint64_t MarkNumber(const MarkShown& m, int slot) {
    return kMarkTag << 40 | static_cast<uint64_t>(m.set * 11 + (m.lone ? 0 : m.number)) << 8 | static_cast<uint64_t>(slot);
}
inline bool MarkNamed(uint64_t key, char* name, size_t room) {
    HisMarks& s = g_his_marks;
    if (!s.on || s.dead || key >> 40 != kMarkTag || (key >> 8 & 0xFF) % 11 > 1) return false;
    AcquireSRWLockShared(&s.lock);
    strncpy_s(name, room, s.name, _TRUNCATE);
    ReleaseSRWLockShared(&s.lock);
    return name[0] != 0;
}
inline void MarksShow(BYTE* c) {
    HisMarks& s = g_his_marks;
    if (!s.on || s.dead) return;
    Guarded(&s.dead, "the other player's markers", [&] {
        MarkShown all[kMarkRows];
        uint16_t area = 0;
        const int n = MarksNow(s, all, &area);
        const uint32_t flags = Rd<uint32_t>(c, 0x10);
        const bool map = flags >> 7 & 1;
        int added = 0;
        bool shows = n > 0 && !OwnMarksHidden();
        if (shows && map) {
            const BYTE *const data = Rd<const BYTE*>(c, 8), *const region = Rd<const BYTE*>(data, 0x448);
            shows = MapHasMarks(data[0x20], Rd<uint32_t>(data, 0x30)) && (!region || Rd<uint16_t>(region, 0x20) == area);
        } else if (shows) {
            shows = !ScreenHas(0x2C);
        }
        const BYTE rank = flags >> 9 & 1 ? 10 : 0;
        for (int i = 0; shows && i < n && (map || added < kMarksInWorld); ++i) {
            const MarkShown& m = all[i];
            if (!m.number) continue;
            alignas(16) const float at[4] = {m.at[0], m.at[1], m.at[2], 0};
            if (!Call<bool>(kMapAdd, c, kMarkIcon, static_cast<const float*>(at), static_cast<BYTE*>(nullptr), uint64_t{0}, MarkNumber(m, i), BYTE{0}, rank, uint16_t{0})) {
                InterlockedIncrement(&s.no_room);
                continue;
            }
            ++added;
            BYTE* const icon = Rd<BYTE*>(c, 0xA8) + (static_cast<ptrdiff_t>(Rd<int>(c, 0xA0)) - 1) * 0x90;
            if (map && Rd<int>(c, 0xA0) > 0 && Rd<uint64_t>(icon, 8) == MarkNumber(m, i)) memcpy(icon + 0x54, &kMapFar, 4);
        }
        InterlockedExchange(map ? &s.on_map : &s.in_world, added);
    });
}
inline const BYTE* MarkStandIn(void*, BYTE, uint64_t number) {
    struct Pictures { BYTE p[kMarkPictures][kMarkBytes]; };
    static const Pictures all = [] {
        Pictures m = {};
        for (int i = 0; i < kMarkPictures; ++i) m.p[i][0x60] = static_cast<BYTE>(i / 11), m.p[i][0x61] = 1, m.p[i][0x62] = static_cast<BYTE>(i % 11);
        return m;
    }();
    InterlockedIncrement(&g_his_marks.pictures);
    const size_t i = number >> 8 & 0xFF;
    return all.p[i < kMarkPictures ? i : 0];
}
inline void WriteMarkGate(BYTE* at, const void* answer, void* const* original) {
    const uint32_t tag = static_cast<uint32_t>(kMarkTag);
    BYTE c[] = {0x80, 0xFA, 0x03, 0x75, 0x1A, 0x4C, 0x89, 0xC0, 0x48, 0xC1, 0xE8, 0x28, 0x3D, 0, 0, 0, 0, 0x75, 0x0C, 0x48, 0xB8, 0, 0, 0, 0, 0, 0, 0, 0, 0xFF, 0xE0, 0x48, 0xB8, 0, 0, 0, 0, 0, 0, 0, 0, 0xFF, 0x20};
    memcpy(c + 13, &tag, 4), memcpy(c + 21, &answer, 8), memcpy(c + 33, &original, 8);
    memcpy(at, c, sizeof(c));
}
inline void MarkRoutes(BYTE* lines) {
    HisMarks& s = g_his_marks;
    MarkShown all[kMarkRows];
    uint16_t area = 0;
    const int n = MarksNow(s, all, &area);
    const BYTE* const data = n > 1 ? Call<const BYTE*>(kMapData) : nullptr;
    if (!data || !(Rd<uint32_t>(data, 0x24) & 8) || !MapHasMarks(data[0x20], Rd<uint32_t>(data, 0x30)) || OwnMarksHidden()) return;
    if (Rd<uint16_t>(data, data[0x20] == 4 && Rd<uint32_t>(data, 0x24) & 0x10 ? 0x4B2 : 0x462) != area) return;
    for (int i = 0; i < n;) {
        LinePiece pieces[kMarkPoints];
        const int first = i;
        int count = 0;
        for (++i; i < n && all[i].set == all[first].set; ++i) {
            const float *a = all[i - 1].at, *b = all[i].at;
            if (count < kMarkPoints) pieces[count++] = {{a[0], a[1], a[2], a[2]}, {b[0], b[1], b[2], b[2]}, {1, 1, 1, 1}};
        }
        if (!count) continue;
        const LinePieces line = {count, count, pieces};
        Call<void>(kLineDraw, lines, kLineMost - 1 - (kSeat - 1) * kMarkSets - all[first].set, static_cast<const LinePieces*>(&line));
        InterlockedIncrement(&s.drawn);
    }
}
inline void LinesUpdateHook(BYTE* lines, float seconds) {
    reinterpret_cast<void (*)(BYTE*, float)>(g_his_marks.lines.call_original)(lines, seconds);
    if (g_his_marks.lines_on) Guarded(&g_his_marks.lines_dead, "the other player's routes", [&] { MarkRoutes(lines); });
}

struct alignas(16) HisManager { BYTE all[0x7C00], pool[kMarkRows * kMarkBytes]; MarkShown has[kMarkRows]; int count, none[3]; };
inline HisManager g_his_manager;
inline void HisArrows(const BYTE* mine, bool moved) {
    HisManager& h = g_his_manager;
    MarkShown now[kMarkRows];
    uint16_t area = 0;
    const int n = MarksNow(g_his_marks, now, &area);
    uint32_t bits = Rd<uint32_t>(h.all, kMarkBits);
    if (n != h.count || memcmp(now, h.has, sizeof(MarkShown) * static_cast<size_t>(n))) {
        memset(h.pool, 0, sizeof(h.pool)), memcpy(h.has, now, sizeof(MarkShown) * static_cast<size_t>(n)), h.count = n;
        for (int i = 0; i < n; ++i) {
            BYTE* const m = h.pool + i * kMarkBytes;
            const float at[4] = {now[i].at[0], now[i].at[1], now[i].at[2], now[i].at[2]};
            memcpy(m + 0x10, at, 16), m[0x28] = 3, m[0x2A] = m[0x2B] = 0xFF, m[0x2C] = 3, m[0x30] = 1, m[0x60] = now[i].set, m[0x61] = now[i].point, m[0x62] = now[i].number;
        }
        bits |= 4;
    }
    if (moved) bits |= 0x10;
    BYTE* const pool = h.pool;
    memcpy(h.all + kMarkBits, &bits, 4), memcpy(h.all + kMarkPool, &pool, 8), memcpy(h.all + 0x7B10, mine + 0x7B10, 16);
    reinterpret_cast<void (*)(BYTE*)>(g_his_marks.arrows.call_original)(h.all);
    LONG stand = 0;
    for (int i = 0; i < kMarkSets; ++i) stand += Rd<const BYTE*>(h.all, kMarkArrows + i * 8) != nullptr;
    InterlockedExchange(&g_his_marks.routes, stand);
}
inline void ArrowsUpdateHook(BYTE* manager) {
    const bool moved = Rd<uint32_t>(manager, kMarkBits) >> 4 & 1;
    reinterpret_cast<void (*)(BYTE*)>(g_his_marks.arrows.call_original)(manager);
    if (g_his_marks.arrows_on && !g_his_marks.arrows_dead) Guarded(&g_his_marks.arrows_dead, "the other player's light arrows", [&] { HisArrows(manager, moved); });
}

constexpr Field kMarkSent[] = {{offsetof(MarkRow, set), 20, false}};
inline void SetMarkTable(Tables* all, const TableSet& in) {
    MarkRow* const rows = in.shells == g_shots.his ? g_his_marks.his : g_net.mine.shells && in.shells == g_net.mine.shells ? g_his_marks.mine : nullptr;
    if (!rows || all->tables < 17 || all->tables > kMarkTable) return;
    FillTables(all, kMarkTable);
    Table& t = all->table[kMarkTable];
    all->tables = kMarkTable + 1;
    t.first = reinterpret_cast<BYTE*>(rows), t.stride = sizeof(MarkRow), t.slots = kMarkRows, t.field = kMarkSent, t.fields = ARRAYSIZE(kMarkSent), t.with = nullptr;
    t.live = [](const Table&, const BYTE* e, int, uint64_t* key) {
        uint64_t k[3] = {};
        memcpy(k, e + 4, 20);
        return *key = ((k[0] * 0x9E3779B97F4A7C15ull ^ k[1]) * 0x9E3779B97F4A7C15ull ^ k[2]) | 1, As<MarkRow>(e).state == 2;
    };
    t.begin = [](const Table&, BYTE* e) { As<MarkRow>(e).state = 1; };
    t.good = [](const Table&, const BYTE* e) {
        const bool good = GoodMark(As<MarkRow>(e));
        if (!good) InterlockedIncrement(&g_his_marks.refused);
        return good;
    };
    t.ready = [](const Table&, BYTE* e, uint64_t) { As<MarkRow>(e).state = 2; };
    t.end = [](const Table&, BYTE* e) { As<MarkRow>(e) = {}; };
}
inline void PrepareMarks(NearPage& page) {
    HisMarks& s = g_his_marks;
    BYTE* const b = g_echo.base;
    static const BYTE height[] = {0x41, 0x80, 0x7D, 0x41, 0x00}, number[] = {0x41, 0x80, 0x7D, 0x62, 0x00}, icon[] = {0xBA, 0x10, 0x01, 0x00, 0x00},
                      picture[] = {0x0F, 0xB6, 0x59, 0x60}, look[] = {0xB2, 0x03}, screen[] = {0x48, 0x8B, 0x05}, lines[] = {0x4C, 0x8B, 0xDC, 0x49, 0x89, 0x4B, 0x08, 0x53, 0x57, 0x41, 0x54, 0x41, 0x55},
                      draw[] = {0x83, 0xFA, 0x60, 0x0F, 0x8D}, data[] = {0x40, 0x53, 0x48, 0x83, 0xEC, 0x20, 0x48, 0x8B, 0x05};
    const auto same = [&](uint32_t at, const auto& bytes) { return !memcmp(b + at, bytes, sizeof(bytes)); };
    if (!g_map.on || !(same(0x17C7862, height) && same(0x17C786D, number) && same(0x17C787C, icon) && same(0xC069C6, picture) && same(0x17E45EB, look) && same(kScreenHas, screen)) || page.used + 256 > NearPage::kSize)
        return Event("markers: the game's code differs: the other player's are not shown");
    const size_t used = page.used;
    s.gate = page.mem + page.used, page.used += 64;
    static const BYTE lookup[] = {0x0F, 0xB6, 0xC2, 0x4C, 0x63, 0x8C, 0x81, 0x24, 0x75, 0x00, 0x00};
    s.on = same(kMarkFind, lookup) && s.find.Prepare(page, b + kMarkFind, s.gate, sizeof(lookup));
    if (!s.on) return page.used = used, s.find = {}, Event("markers: the game's lookup differs: the other player's are not shown");
    WriteMarkGate(s.gate, reinterpret_cast<const void*>(&MarkStandIn), &s.find.call_original);
    const size_t with = page.used;
    s.lines_on = same(kLinesUpdate, lines) && same(kLineDraw, draw) && same(kMapData, data) && s.lines.Prepare(page, b + kLinesUpdate, reinterpret_cast<const void*>(&LinesUpdateHook), 7);
    if (!s.lines_on) page.used = with, s.lines = {};
    static const BYTE update[] = {0x40, 0x53, 0x48, 0x83, 0xEC, 0x20, 0x48, 0x8B, 0xD9, 0x48, 0x8B, 0x0D}, make[] = {0x8B, 0x81, 0x38, 0x76, 0x00, 0x00};
    const size_t last = page.used;
    s.arrows_on = same(kArrowsUpdate, update) && !memcmp(b + 0xC0C4C3, make, sizeof(make)) && s.arrows.Prepare(page, b + kArrowsUpdate, reinterpret_cast<const void*>(&ArrowsUpdateHook), 9);
    if (!s.arrows_on) page.used = last, s.arrows = {};
}
inline void OpenMarks() {
    HisMarks& s = g_his_marks;
    if (s.on && !s.find.Enable()) s.find.Disable(), s.on = false;
    if (s.lines_on && !s.lines.Enable()) s.lines.Disable(), s.lines_on = false;
    if (s.arrows_on && !s.arrows.Enable()) s.arrows.Disable(), s.arrows_on = false;
}
inline void CloseMarks() {
    if (g_his_marks.arrows_on) g_his_marks.arrows.Disable();
    if (g_his_marks.lines_on) g_his_marks.lines.Disable();
    if (g_his_marks.on) g_his_marks.find.Disable();
}
inline void LogMarks() {
    const HisMarks& s = g_his_marks;
    if (g_log_now && g_two_pcs)
        g_log_now("markers: %s%s%s | mine told %d, of his to be seen %ld: on the map %ld, in the world %ld, routes as light %ld | pictures asked %ld, lines drawn %ld | refused %ld, no room %ld", !s.on ? "OFF (the game's code differs)" : s.dead ? "OFF AFTER A FAULT" : "on",
                  !s.lines_on ? " (routes OFF)" : s.lines_dead ? " (routes OFF AFTER A FAULT)" : "",
                  !s.arrows_on ? " (light arrows OFF)" : s.arrows_dead ? " (light arrows OFF AFTER A FAULT)" : "", s.told, s.count, s.on_map, s.in_world, s.routes, s.pictures, s.drawn, s.refused, s.no_room);
}

}
