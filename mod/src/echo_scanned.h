// Includes code from Wilder Together by VectorMan896, https://github.com/VectorMan896/wilder-together
// Copyright (C) 2026 VectorMan896 and contributors, GPL-3.0, changed: its scan glow.
#pragma once

namespace ds2coop {

constexpr uint32_t kOutlineAdd = 0xB46780;
constexpr uint32_t kOutlineDraw = 0x2213500;
constexpr uint32_t kOutlineLooks = 0x623EA48;
constexpr uint32_t kPartOff = 0x136E90;
constexpr uint32_t kTypeOutlineEffect = 0x449C180, kTypeScanArm = 0x434D020;
constexpr BYTE kFoundByScan = 11, kThroughWalls = 4;
constexpr int kLitMost = 160;
constexpr uint32_t kScanWaves = 0x623E9F0;
constexpr double kLitFor = 12, kScanWide = 135, kScanStarts = 5;

struct Lit { BYTE *entity, *part; };
#pragma warning(push)
#pragma warning(disable : 4324)
struct Scanned {
    Detour draw;
    bool on = false, opened = false;
    volatile LONG dead = 0, left_out = 0;
    Lit lit[kLitMost] = {};
    int lits = 0;
    LONG64 scan = 0, next = 0;
    double from[3] = {}, way = 0;
    bool has_way = false, was_scanning = false, decided = false, found = false;
    alignas(16) BYTE look[0xD0] = {};
    BYTE* look_of = nullptr;
    int scans = 0, found_him = 0, other_way = 0, too_far = 0;
    double reach = 0, wave = 0;
    int waves = 0;
    bool runs = false;
    int parts = 0, refused = 0, taken = 0, no_look = 0;
};
#pragma warning(pop)
inline Scanned g_scanned;

inline unsigned BonesAPoint(const BYTE* part) {
    __try {
        const BYTE* const mesh = Rd<const BYTE*>(part, 0);
        if (!(Rd<uint16_t>(Rd<const BYTE*>(mesh, 0x70), 0x30) >> 12 & 1)) return 0;
        const BYTE* const layout = Rd<const BYTE*>(mesh, 8);
        unsigned bones = 0;
        for (int s = 0, streams = Rd<int>(layout, 0xB8); s < streams && s < 4; ++s) {
            const BYTE* const format = Rd<const BYTE*>(layout, 0x18 + static_cast<size_t>(s) * 0x28 + 0x18);
            for (int i = 0, n = Rd<int>(format, 4); i < n && i < 32; ++i) {
                const BYTE* const e = format + 8 + static_cast<size_t>(i) * 4;
                if (e[3] == 0x10 || e[3] == 0x12 || e[3] == 0x14) bones += e[2];
            }
        }
        return bones;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return 0;
    }
}
inline void* OutlineDrawHook(void* a, void* b, void* outline, unsigned pass, const BYTE* part, void* c) {
    if (BonesAPoint(part) > 11) return InterlockedIncrement(&g_scanned.left_out), nullptr;
    return reinterpret_cast<void* (*)(void*, void*, void*, unsigned, const BYTE*, void*)>(g_scanned.draw.call_original)(a, b, outline, pass, part, c);
}

inline BYTE* OutlineOf(BYTE* entity) { return static_cast<BYTE*>(Call<void*>(kFindComponent, static_cast<void*>(entity + 0xA0), static_cast<const void*>(g_echo.base + kTypeOutlineEffect))); }
inline BYTE* ScanLook(Scanned& s) {
    const BYTE *const all = Global(kOutlineLooks), *const looks = all ? Rd<const BYTE*>(all, 0x18) : nullptr;
    BYTE* const* const sets = looks ? Rd<BYTE* const*>(looks, 0x38) : nullptr;
    for (int i = 0, n = sets ? Rd<int>(looks, 0x30) : 0; i < n && i < 64; ++i) {
        if (!sets[i] || sets[i][0x20] != kFoundByScan) continue;
        BYTE* const r = Rd<BYTE*>(sets[i], 0x28);
        if (!r) return nullptr;
        if (r != s.look_of) {
            memcpy(s.look, r, sizeof(s.look)), s.look[0x20] = kThroughWalls;
            const uint32_t held = Rd<uint32_t>(s.look, 8) + 0x100000;
            memcpy(s.look + 8, &held, 4), s.look_of = r;
        }
        return s.look;
    }
    return nullptr;
}
inline void EachPartOfHim(BYTE* root, BYTE** out, int& n, int depth) {
    if (n < kLitMost) out[n++] = root;
    int left = 256;
    for (BYTE* c = Rd<BYTE*>(root, 0x88); c && left-- > 0 && depth < 6; c = Rd<BYTE*>(c, 0x90)) EachPartOfHim(c, out, n, depth + 1);
}
inline void LightHim(Scanned& s, BYTE* him) {
    BYTE* const look = ScanLook(s);
    if (!look) return void(++s.no_look);
    BYTE* all[kLitMost];
    int n = 0;
    EachPartOfHim(him, all, n, 0);
    for (int i = 0; i < n && s.lits < kLitMost; ++i) {
        const uint64_t flags = Rd<uint64_t>(all[i], 0x98);
        if (!Rd<BYTE*>(all[i], 0xD8) || !(flags & 2) || flags & 4 || !(flags >> 27 & 1) || flags >> 29 & 1 || OutlineOf(all[i])) continue;
        BYTE* const made = Call<BYTE*>(kOutlineAdd, all[i], look);
        if (!made || OutlineOf(all[i]) != made) { ++s.refused; continue; }
        const float glow[4] = {0.03f, 0.35f, 4.95f, 1}, line[4] = {0.08f, 0.9f, 4.95f, 1};
        memcpy(made + 0x50, glow, 16), memcpy(made + 0x60, line, 16), made[0xAC] = made[0xAE] = 1;
        s.lit[s.lits++] = {all[i], made}, ++s.parts;
    }
}
inline void DarkAgain(Scanned& s, BYTE* him) {
    BYTE* all[kLitMost];
    int n = 0;
    if (s.lits && him) EachPartOfHim(him, all, n, 0);
    for (int i = 0; i < s.lits; ++i)
        for (int k = 0; k < n; ++k)
            if (all[k] == s.lit[i].entity) {
                if (OutlineOf(all[k]) == s.lit[i].part) Call<void>(kPartOff, all[k], s.lit[i].part, true), ++s.taken;
                break;
            }
    s.lits = 0;
}
inline BYTE* MyScanArm(BYTE* sam) {
    BYTE *const gear = Rd<BYTE*>(sam, 0x5718), *const arm = gear ? Rd<BYTE*>(gear, 0xB90) : nullptr, *const owner = arm ? Rd<BYTE*>(arm, 0x48) : nullptr;
    return owner && Call<void*>(kFindComponent, static_cast<void*>(owner + 0xA0), static_cast<const void*>(g_echo.base + kTypeScanArm)) == arm ? arm : nullptr;
}
inline void ScannedStep(Scanned& s, BYTE* sam, BYTE* him, LONG64 now) {
    const double f = static_cast<double>(g_echo.freq);
    const BYTE* const arm = MyScanArm(sam);
    const bool scanning = arm && Rd<uint32_t>(arm, 0x120) == 2;
    if (scanning && !s.was_scanning) {
        DarkAgain(s, him);
        s.scan = now, s.next = 0, s.has_way = s.decided = s.found = false, ++s.scans;
        memcpy(s.from, sam + 0xE8, 24);
        const BYTE* const w = Global(kScanWaves);
        s.waves = w ? Rd<int>(w, 0xA4) : 0, s.runs = false;
    }
    if (scanning && !s.has_way && now - s.scan < g_echo.freq / 3 && Rd<uint32_t>(arm, 0xC8) & 0x80)
        if (const BYTE* const origin = Rd<const BYTE*>(arm, 0xD8)) {
            const double x = Rd<double>(arm, 0x280) - Rd<double>(origin, 0xC8), y = Rd<double>(arm, 0x288) - Rd<double>(origin, 0xD0);
            if (x * x + y * y >= 1 && x * x + y * y < 1e10) s.way = atan2(y, x), s.has_way = true;
        }
    s.was_scanning = scanning;
    if (!s.scan) return;
    const double since = static_cast<double>(now - s.scan) / f;
    if (!him || since > kLitFor) {
        DarkAgain(s, him);
        if (since > kLitFor) s.scan = 0;
        return;
    }
    if (!s.decided) {
        const BYTE* const w = Global(kScanWaves);
        if (!w) return;
        if (!s.runs) {
            s.runs = w[0x28] && Rd<int>(w, 0xA4) != s.waves;
            if (!s.runs) return void(s.decided = since > kScanStarts);
        }
        double d[3], far2 = 0;
        for (int i = 0; i < 3; ++i) d[i] = Rd<double>(him, 0xE8 + static_cast<size_t>(i) * 8) - s.from[i], far2 += d[i] * d[i];
        s.reach = Rd<float>(w, 0xA0), s.wave = Rd<float>(w, 0x98);
        if (far2 > s.wave * s.wave) {
            if (!w[0x28]) s.decided = true, ++s.too_far;
            return;
        }
        s.decided = true;
        s.found = !s.has_way || far2 < 9 || fabs(remainder(atan2(d[1], d[0]) - s.way, 6.283185307179586)) <= kScanWide / 360 * 3.141592653589793;
        ++(s.found ? s.found_him : s.other_way);
    }
    if (!s.found || now < s.next) return;
    s.next = now + g_echo.freq / 2;
    LightHim(s, him);
}
inline void ScannedStep(bool world) {
    Scanned& s = g_scanned;
    if (!s.opened || s.dead || !g_two_pcs) return;
    BYTE* const sam = static_cast<BYTE*>(g_echo.sam_entity);
    if (!world || !sam || !g_echo.sam_model || g_echo.s.bits0 & kLeaveBits || g_leave.phase != LeavePhase::Idle) return void((s.lits = 0, s.scan = 0, s.was_scanning = false));
    Guarded(&s.dead, "my scan lights him up", [&] { ScannedStep(s, sam, g_body.entity && !g_body.leaving && BodyAlive() ? g_body.entity : nullptr, Clock()); });
}
inline void PrepareScanned(NearPage& page) {
    static const struct { uint32_t at; BYTE n, bytes[16]; } known[] = {
        {kOutlineAdd, 15, {0x48, 0x89, 0x5C, 0x24, 0x08, 0x48, 0x89, 0x6C, 0x24, 0x10, 0x48, 0x89, 0x74, 0x24, 0x18}},
        {kOutlineDraw, 15, {0x4C, 0x8B, 0xDC, 0x45, 0x89, 0x4B, 0x20, 0x49, 0x89, 0x53, 0x10, 0x49, 0x89, 0x4B, 0x08}},
        {kPartOff, 16, {0x4C, 0x8B, 0xDC, 0x55, 0x41, 0x56, 0x41, 0x57, 0x48, 0x83, 0xEC, 0x70, 0x48, 0x8B, 0x81, 0x98}},
        {0x1D0B3B7, 14, {0x48, 0x8B, 0x0D, 0x8A, 0x36, 0x53, 0x04, 0x48, 0x8B, 0x51, 0x18, 0x4C, 0x8B, 0x42}},
        {0x1D0B3D6, 4, {0x80, 0x7B, 0x20, 0x0B}},
    };
    Scanned& s = g_scanned;
    s.on = true;
    for (const auto& k : known) s.on = s.on && !memcmp(g_echo.base + k.at, k.bytes, k.n);
    s.on = s.on && s.draw.Prepare(page, g_echo.base + kOutlineDraw, reinterpret_cast<const void*>(&OutlineDrawHook), 7);
}
inline void OpenScanned() { g_scanned.opened = g_scanned.on && g_scanned.draw.Enable(); }
inline void LogScanned() {
    const Scanned& s = g_scanned;
    if (!g_log_now || !(g_two_pcs || s.scans)) return;
    g_log_now("scan%s%s: my scans %d, found him %d, went another way %d | parts of him lit %d, dark again %d, refused %d, no look %d, parts with too many bones left out %ld | lit now %d | my scan reaches %.0f m, too far for it %d", s.opened ? "" : " (OFF: the game's code differs)",
              s.dead ? " (OFF AFTER A FAULT)" : "", s.scans, s.found_him, s.other_way, s.parts, s.taken, s.refused, s.no_look, s.left_out, s.lits, s.reach, s.too_far);
}

}
