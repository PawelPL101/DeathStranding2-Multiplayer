#pragma once

struct SnStone {
    BYTE comp[0x300], inst[0x100], body[0x80], mp[0x80], recipe[0x40], ent[0x300], gimmick[0x80];
};
static SnStone g_sn[24];
static BYTE g_sn_world[0x300], g_sn_world2[0x300], g_sn_sys[0x400], g_sn_sys2[0x400], g_sn_other[0x100], g_sn_other_ear[0x10];
static BYTE g_sn_a[0x40], g_sn_b[0x80], g_sn_c[0x40], g_sn_d[0x80], g_sn_room[0x40], g_sn_noise[0x40], g_sn_ai[0x100], g_sn_made[0x100];
static BYTE* g_sn_table[64];
static BYTE* g_sn_holder[1];
static int g_sn_count = 0, g_sn_searches = 0, g_sn_yes = 0, g_sn_out_bad = 0, g_sn_on_bad = 0, g_sn_unlocked = 0;
static bool g_sn_twice = false;
static double g_sn_middle[3], g_sn_sam[3];
static float g_sn_radius = 0;
static const BYTE* g_sn_world_seen = nullptr;
static uint32_t g_sn_layer = 0, g_sn_group = 0;
static int g_sn_wide = 0, g_sn_wide_bad = 0;
static BYTE g_sn_odd[0x100];
static bool g_sn_odd_on = false;
static char g_sn_log[6][2000];
static int g_sn_logged = 0, g_sn_longest = 0;
static void SnHear(const char* fmt, ...) {
    va_list a;
    va_start(a, fmt);
    static char line[2000];
    const int wrote = _vsnprintf_s(line, sizeof(line), _TRUNCATE, fmt, a);
    va_end(a);
    const int length = wrote < 0 ? static_cast<int>(sizeof(line)) : wrote;
    if (length > g_sn_longest) g_sn_longest = length;
    if (g_sn_logged < 6) memcpy(g_sn_log[g_sn_logged], line, sizeof(line));
    ++g_sn_logged;
}
static int g_sn_wake[24], g_sn_dust[24], g_sn_dusted[24];
struct SnAdd {
    const BYTE* bi;
    uint32_t id;
    float v[4];
};
static SnAdd g_sn_adds[256];
static int g_sn_added = 0;
struct SnHeard {
    const BYTE *ai, *res;
    const void *zero, *zero2;
    const double* at;
};
static SnHeard g_sn_heard[8];
static int g_sn_heards = 0;
static void SnLocked() {
    if (!t_in_search) ++g_sn_unlocked;
}
static int SnIndex(const BYTE* comp) {
    for (int i = 0; i < 24; ++i)
        if (comp == g_sn[i].comp) return i;
    return -1;
}
struct SnRow {
    uint8_t layer, count, meets[66];
};
static const SnRow g_sn_rows[] = {
    {0x08, 33, {0x01, 0x02, 0x03, 0x07, 0x09, 0x0A, 0x0B, 0x11, 0x13, 0x15, 0x16, 0x18, 0x19, 0x1D, 0x24, 0x39, 0x3F, 0x40, 0x41, 0x43, 0x44, 0x46,
                0x49, 0x4D, 0x4F, 0x50, 0x51, 0x52, 0x6C, 0x6F, 0x72, 0x73, 0x77}},
    {0x1F, 33, {0x01, 0x02, 0x03, 0x07, 0x09, 0x0A, 0x0B, 0x11, 0x13, 0x15, 0x16, 0x18, 0x1D, 0x1F, 0x24, 0x39, 0x3F, 0x40, 0x41, 0x43, 0x44, 0x46,
                0x49, 0x4D, 0x4F, 0x50, 0x51, 0x52, 0x6C, 0x6F, 0x72, 0x73, 0x77}},
    {0x53, 34, {0x01, 0x02, 0x03, 0x06, 0x0A, 0x0B, 0x0D, 0x0F, 0x15, 0x16, 0x18, 0x1B, 0x1D, 0x1E, 0x25, 0x2C, 0x31, 0x39, 0x3C, 0x3F, 0x40, 0x43,
                0x44, 0x4E, 0x50, 0x51, 0x52, 0x53, 0x58, 0x69, 0x6C, 0x6F, 0x76, 0x77}},
    {0x09, 29, {0x02, 0x03, 0x07, 0x08, 0x0A, 0x11, 0x14, 0x15, 0x19, 0x1F, 0x21, 0x22, 0x24, 0x29, 0x33, 0x34, 0x3B, 0x41, 0x44, 0x46, 0x4D, 0x57,
                0x60, 0x61, 0x68, 0x6A, 0x6B, 0x6C, 0x75}},
    {0x6A, 41, {0x01, 0x02, 0x03, 0x04, 0x06, 0x09, 0x0B, 0x0C, 0x14, 0x15, 0x16, 0x17, 0x1A, 0x1D, 0x21, 0x22, 0x25, 0x26, 0x29, 0x34, 0x36, 0x3B,
                0x3F, 0x50, 0x51, 0x52, 0x58, 0x5B, 0x5C, 0x5E, 0x69, 0x6A, 0x6B, 0x6C, 0x6E, 0x6F, 0x70, 0x72, 0x73, 0x76, 0x77}},
    {0x6B, 41, {0x01, 0x02, 0x03, 0x04, 0x06, 0x09, 0x0B, 0x0C, 0x14, 0x15, 0x16, 0x17, 0x1A, 0x1D, 0x21, 0x22, 0x25, 0x26, 0x29, 0x34, 0x36, 0x3B,
                0x3F, 0x4A, 0x50, 0x51, 0x52, 0x58, 0x5B, 0x5C, 0x5E, 0x5F, 0x69, 0x6A, 0x6B, 0x6C, 0x6D, 0x6F, 0x72, 0x73, 0x77}},
    {0x6C, 47, {0x01, 0x02, 0x03, 0x04, 0x06, 0x08, 0x09, 0x0B, 0x0C, 0x14, 0x15, 0x16, 0x17, 0x1A, 0x1D, 0x1F, 0x21, 0x22, 0x25, 0x26, 0x29, 0x34,
                0x36, 0x3B, 0x3F, 0x4A, 0x50, 0x51, 0x52, 0x53, 0x58, 0x59, 0x5B, 0x5C, 0x5E, 0x5F, 0x66, 0x69, 0x6A, 0x6B, 0x6C, 0x6E, 0x6F, 0x72,
                0x73, 0x74, 0x77}},
    {0x69, 65, {0x01, 0x02, 0x03, 0x04, 0x06, 0x07, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F, 0x11, 0x14, 0x15, 0x16, 0x17, 0x18, 0x1A, 0x1D, 0x1E, 0x21, 0x22,
                0x24, 0x25, 0x26, 0x29, 0x2C, 0x33, 0x34, 0x35, 0x36, 0x39, 0x3A, 0x3B, 0x3C, 0x3F, 0x40, 0x41, 0x42, 0x43, 0x44, 0x46, 0x47, 0x49,
                0x4A, 0x4C, 0x4D, 0x50, 0x51, 0x52, 0x53, 0x54, 0x60, 0x61, 0x66, 0x69, 0x6A, 0x6B, 0x6C, 0x6E, 0x6F, 0x72, 0x73, 0x76, 0x77}},
};
static int g_sn_no_row = 0;
static const SnRow* SnRowOf(uint32_t layer) {
    for (const SnRow& r : g_sn_rows)
        if (r.layer == layer) return &r;
    return nullptr;
}
static bool SnInRow(const SnRow* r, uint32_t layer) {
    for (int i = 0; i < r->count; ++i)
        if (r->meets[i] == layer) return true;
    return false;
}
static uint32_t g_sn_stone_layer = 0x6A;
static bool SnMeets(uint32_t key, uint32_t layer) {
    if (key == 0x7F || layer == 0x7F) return false;
    if (!key || !layer) return true;
    if (const SnRow* r = SnRowOf(key)) return SnInRow(r, layer);
    return ++g_sn_no_row, false;
}
static bool SnLayersMeet(const BYTE* table, int layer, int other) {
    if (table != g_sn_world) ++g_sn_no_row;
    return SnMeets(static_cast<uint32_t>(layer), static_cast<uint32_t>(other));
}
static void SnSphere(BYTE* world, const double* middle, float radius, StoneFilter* f, uint64_t* out) {
    SnLocked();
    if (f->layer) ++g_sn_searches, g_sn_world_seen = world, memcpy(g_sn_middle, middle, 24), g_sn_radius = radius, g_sn_layer = f->layer, g_sn_group = f->group;
    else if (++g_sn_wide; world != g_sn_world_seen || memcmp(g_sn_middle, middle, 24) || radius != g_sn_radius || f->group != 0xFF || f->zero) ++g_sn_wide_bad;
    auto on = reinterpret_cast<uint8_t (*)(const StoneFilter*)>(f->calls[2]);
    auto takes = reinterpret_cast<uint8_t (*)(const StoneFilter*, BYTE* const*)>(f->calls[3]);
    if (!on(f)) return void(++g_sn_on_bad);
    auto ask = [&](BYTE* inst, uint32_t id) {
        if (!SnMeets(f->layer, Rd<uint32_t>(inst, 0x50) & 0x7F)) return;
        alignas(8) BYTE hit[0x18] = {};
        Put(hit, 0, reinterpret_cast<uint64_t>(inst)), memcpy(hit + 8, &id, 4);
        const uint32_t none = 0xFFFFFFFF;
        memcpy(hit + 0xC, &none, 4);
        g_sn_yes += takes(f, reinterpret_cast<BYTE* const*>(hit));
    };
    const double* origin = reinterpret_cast<const double*>(world + 0xF0);
    auto reached = [&](const SnStone& s) {
        double far2 = 0;
        for (int j = 0; j < 3; ++j) {
            const double lo = origin[j] + Rd<float>(s.body, 0x20 + 4 * j), hi = origin[j] + Rd<float>(s.body, 0x30 + 4 * j);
            const double d = middle[j] < lo ? lo - middle[j] : middle[j] > hi ? middle[j] - hi : 0;
            far2 += d * d;
        }
        return far2 <= static_cast<double>(radius) * radius;
    };
    if (g_sn_odd_on) ask(g_sn_odd, 42);
    ask(g_sn_other, 40);
    ask(g_sn_world2, 41);
    for (int i = 0; i < g_sn_count; ++i)
        if (reached(g_sn[i])) ask(g_sn[i].inst, Rd<uint32_t>(g_sn[i].inst, 0x88));
    if (g_sn_twice && g_sn_count && reached(g_sn[0])) ask(g_sn[0].inst, Rd<uint32_t>(g_sn[0].inst, 0x88));
    if (out[0] || out[1]) ++g_sn_out_bad;
}
static void SnWake(BYTE* comp) {
    SnLocked();
    if (const int i = SnIndex(comp); i >= 0) ++g_sn_wake[i];
}
static BYTE* SnBody(BYTE* comp) { return SnLocked(), Rd<BYTE*>(comp, 0x128); }
static void SnAddSpeed(const BYTE* bi, const uint32_t* id, const float* v) {
    SnLocked();
    if (g_sn_added < 256) g_sn_adds[g_sn_added].bi = bi, g_sn_adds[g_sn_added].id = *id, memcpy(g_sn_adds[g_sn_added].v, v, 16);
    ++g_sn_added;
}
static void SnDust(BYTE* comp) {
    SnLocked();
    const int i = SnIndex(comp);
    if (i < 0) return;
    ++g_sn_dust[i];
    float w = Rd<float>(comp, 0x228);
    if (w != 0) w = w + 0.1f < 1.0f ? w + 0.1f : 1.0f;
    else ++g_sn_dusted[i], w = 1.0f;
    memcpy(comp + 0x228, &w, 4);
}
static BYTE* SnNoise(BYTE* ai, const void* zero, const BYTE* res, const double* at, const void* zero2) {
    SnLocked();
    if (g_sn_heards < 8) g_sn_heard[g_sn_heards] = {ai, res, zero, zero2, at};
    ++g_sn_heards;
    memset(g_sn_made + 0x98, 0xAB, 8);
    return g_sn_made;
}
static const double* SnSamAt() { return g_sn_sam; }

static void SnMove(int i, double x, double y, double z, double half) {
    const float lo[3] = {static_cast<float>(x - 1000 - half), static_cast<float>(y - 2000 - half), static_cast<float>(z - half)},
                hi[3] = {static_cast<float>(x - 1000 + half), static_cast<float>(y - 2000 + half), static_cast<float>(z + half)};
    memcpy(g_sn[i].body + 0x20, lo, 12), memcpy(g_sn[i].body + 0x30, hi, 12);
}
static void SnPlace(BYTE* img, int i, double x, double y, double z, double half, uint8_t motion, float wait, bool heard = false) {
    SnStone& s = g_sn[i];
    memset(&s, 0, sizeof(s));
    const uint32_t id = static_cast<uint32_t>(i + 1);
    Put(s.comp, 0x30, reinterpret_cast<uint64_t>(s.recipe)), Put(s.comp, 0x48, reinterpret_cast<uint64_t>(s.ent)), Put(s.comp, 0x128, reinterpret_cast<uint64_t>(s.inst));
    Put(s.comp + 0x120, 0, reinterpret_cast<uint64_t>(img + (i & 1 ? kStoneLitVt : kStoneVt)));
    memcpy(s.comp + 0x224, &wait, 4);
    const float scale = 40, frame = 1.0f / 60, light = 2;
    memcpy(s.recipe + 0x38, &scale, 4), memcpy(s.ent + 0x228, &frame, 4);
    Put(s.inst, 0x40, reinterpret_cast<uint64_t>(s.comp + 0x120)), Put(s.inst, 0x58, reinterpret_cast<uint64_t>(g_sn_world2)), memcpy(s.inst + 0x88, &id, 4);
    const uint32_t word = g_sn_stone_layer | 0xFFu << 15;
    memcpy(s.inst + 0x50, &word, 4);
    memcpy(s.body + 0x70, &id, 4), s.body[0x77] = motion, Put(s.body, 0x48, reinterpret_cast<uint64_t>(s.mp)), memcpy(s.mp + 0x58, &light, 4);
    SnMove(i, x, y, z, half);
    if (heard) Put(s.comp, 0x60, reinterpret_cast<uint64_t>(s.gimmick)), Put(s.gimmick, 0x58, reinterpret_cast<uint64_t>(g_sn_a)), Put(s.recipe, 0x30, reinterpret_cast<uint64_t>(g_sn_noise));
    g_sn_table[id] = s.body;
}
static void SnClear() {
    memset(g_sn_wake, 0, sizeof(g_sn_wake)), memset(g_sn_dust, 0, sizeof(g_sn_dust)), memset(g_sn_dusted, 0, sizeof(g_sn_dusted)), g_sn_added = 0, g_sn_heards = 0;
    g_stones.moving = false, g_stones.touchings = 0;
}
static bool Near(float a, double b) { return fabs(a - b) <= 1e-4 * (1 + fabs(b)); }

static void StonesRehearsal(BYTE* img) {
    Stones& st = g_stones;
    Check(st.ready, "stones: the game's code is as read");
    {
        bool both_ways = true;
        for (const SnRow& a : g_sn_rows)
            for (const SnRow& b : g_sn_rows) both_ways = both_ways && SnInRow(&a, b.layer) == SnInRow(&b, a.layer);
        Check(both_ways && !SnMeets(8, 0x6A) && !SnMeets(8, 0x6B) && SnMeets(8, 0x6C) && !SnMeets(8, 0x69) && !SnMeets(0x1F, 0x6A) && !SnMeets(0x1F, 0x6B) && SnMeets(0x1F, 0x6C) &&
                  !SnMeets(0x53, 0x6A) && !SnMeets(0x53, 0x6B) && SnMeets(0x53, 0x6C) && SnMeets(0x53, 0x69) && SnMeets(9, 0x6A) && SnMeets(8, 1) && SnMeets(0x53, 1) && !SnMeets(9, 1) &&
                  SnMeets(0, 0x6A) && !SnMeets(0, 0x7F) && !g_sn_no_row,
              "stones: the pretend game's layer rows are the game's own, each search with its own: the companion body of Sam's walker (8), the walker (1F) and a vehicle (53) do not "
              "meet the small and middle gimmicks (6A, 6B) and do meet the heavy ones (6C); only the vehicle meets cargo (69); each row meets another both ways");
    }
    const uint32_t stood_in[] = {kSphereSearch, kStoneWake, kStoneBody, kAddSpeed, kStoneDust, kSamPlace, kNoise, kFindComponent, kLayersMeet};
    constexpr int kStood = sizeof(stood_in) / sizeof(stood_in[0]);
    BYTE keep[kStood][14];
    for (int i = 0; i < kStood; ++i) memcpy(keep[i], img + stood_in[i], 14);
    const uint64_t had_world = Rd<uint64_t>(img, kPhysics), had_ai = Rd<uint64_t>(img, kStimuli), had_table = Rd<uint64_t>(img, kLayerTable);
    StandIn(kSphereSearch, reinterpret_cast<const void*>(&SnSphere)), StandIn(kStoneWake, reinterpret_cast<const void*>(&SnWake));
    StandIn(kStoneBody, reinterpret_cast<const void*>(&SnBody)), StandIn(kAddSpeed, reinterpret_cast<const void*>(&SnAddSpeed));
    StandIn(kStoneDust, reinterpret_cast<const void*>(&SnDust)), StandIn(kSamPlace, reinterpret_cast<const void*>(&SnSamAt));
    StandIn(kNoise, reinterpret_cast<const void*>(&SnNoise)), StandIn(kFindComponent, reinterpret_cast<const void*>(&FakeFind));
    StandIn(kLayersMeet, reinterpret_cast<const void*>(&SnLayersMeet));
    SetGlobal(kPhysics, g_sn_world), SetGlobal(kStimuli, g_sn_ai), SetGlobal(kLayerTable, g_sn_world);
    PutD(g_sn_world, 0xF0, 1000), PutD(g_sn_world, 0xF8, 2000), PutD(g_sn_world, 0x100, 0);
    Put(g_sn_world, 0x2B0, reinterpret_cast<uint64_t>(g_sn_sys)), Put(g_sn_world2, 0x2B0, reinterpret_cast<uint64_t>(g_sn_sys2));
    g_sn_holder[0] = reinterpret_cast<BYTE*>(g_sn_table), Put(g_sn_sys, 0x1A0, reinterpret_cast<uint64_t>(g_sn_holder));
    Put(g_sn_other, 0x40, reinterpret_cast<uint64_t>(g_sn_other_ear)), Put(g_sn_other_ear, 0, reinterpret_cast<uint64_t>(img + kChargerVtable));
    const uint32_t ground_layer = 1, loose_layer = 3;
    memcpy(g_sn_other + 0x50, &ground_layer, 4), memcpy(g_sn_world2 + 0x50, &ground_layer, 4);
    Put(g_sn_a, 0x20, reinterpret_cast<uint64_t>(g_sn_b)), Put(g_sn_b, 0x78, reinterpret_cast<uint64_t>(g_sn_c)), Put(g_sn_c, 0x28, reinterpret_cast<uint64_t>(g_sn_d));
    Put(g_sn_d, 0x70, reinterpret_cast<uint64_t>(g_sn_room)), g_sn_room[0x38] = 1;
    const Stones kept = st;
    st.layer = 8, st.radius = 0.3f, st.height = 1.8f, st.strength = 1000;
    void (*const log_was)(const char*, ...) = g_log_now;
    BYTE* const nowhere = static_cast<BYTE*>(VirtualAlloc(nullptr, 0x10000, MEM_RESERVE, PAGE_NOACCESS));
    const uint32_t cargo_layer = 0x69, odd_layer = 0x2A;
    auto forget = [&] {
        for (int l = 0; l < kPhysLayers; ++l) {
            st.his_at[l] = 0, st.his_wide[l] = 0, st.sam_at[l] = 0, st.sam_wide[l] = 0, st.sam_kicked[l] = 0, st.sam_moved[l] = 0, st.sam_marked[l] = 0, st.sam_pushed[l] = 0;
            st.layer_said[l] = 0;
        }
        st.layers_said = 0, st.his_had = 0, st.sam_had = 0, st.ours_next = 0, st.sam_every = 0, st.sam_last = 0;
        memset(st.ours, 0, sizeof(st.ours));
    };
    auto said = [](const char* a, const char* b = "", LONG newest = 16) {
        int c = 0;
        for (LONG i = 1; i <= newest && i <= g_events_written; ++i) {
            const char* line = g_events[(g_events_written - i) % kEvents];
            c += strstr(line, a) && strstr(line, b);
        }
        return c;
    };
    constexpr double dt = 1.0 / 60;
    auto at = [&](double x, bool walks = true, double z = 10, double step = 1.0 / 60) {
        const double p[3] = {x, 2000, z};
        StonesAt(p, step, walks);
    };
    const BYTE *kick_bi = g_sn_sys2 + 0x1C0, *push_bi = g_sn_sys + 0x1C0;
    auto adds = [&](uint32_t id, const BYTE* bi) {
        int c = 0;
        for (int i = 0; i < g_sn_added && i < 256; ++i) c += g_sn_adds[i].id == id && g_sn_adds[i].bi == bi;
        return c;
    };

    SnClear(), g_sn_count = 0;
    const int searched = g_sn_searches;
    for (int i = 0; i < 5; ++i) at(1000);
    for (int i = 0; i < 5; ++i) at(1000 + 0.025 * i, false);
    Check(g_sn_searches == searched && !g_sn_added, "stones: while he stands still, or no foot of his is on the ground, the game is not even asked");

    static BYTE stone_sam[0x200], stone_cap[0x100], stone_walker[0x100];
    int n = 0;
    const LONG64 still_kept = g_echo.stood_still;
    LONG64 world = Clock();
    const double sam_far[3] = {1000, 2000, 10};
    BYTE *const capsule_of_was = g_capsule_of, *const capsule_was = static_cast<BYTE*>(g_capsule);
    auto walks_in = [&](uint32_t layer_now) { memcpy(stone_walker + 0x50, &layer_now, 4); };
    Put(stone_cap, 0x60, reinterpret_cast<uint64_t>(stone_walker)), Put(stone_walker, 0, reinterpret_cast<uint64_t>(img + kWalkerVt)), walks_in(0x1F);
    g_capsule_of = stone_sam, g_capsule = stone_cap;
    auto sam_looks = [&](double after) {
        world += static_cast<LONG64>(after * static_cast<double>(g_echo.freq));
        g_echo.stood_still = Now() - world;
        for (int i = 0; i < 8; ++i) StonesAtSam(g_sn_sam, sam_far, stone_sam);
    };
    auto walk_on = [&](int steps) {
        SnClear();
        for (int i = 0; i < steps; ++i) at(1000 + 0.025 * i);
    };
    auto wait_of = [&](int i) { return Rd<float>(g_sn[i].comp, 0x224); };
    auto set_wait = [&](int i, float w) { memcpy(g_sn[i].comp + 0x224, &w, 4); };
    auto set_speed = [&](int i, float v) { memcpy(g_sn[i].mp, &v, 4); };
    {
        forget(), g_sn_stone_layer = 0x6A, g_sn_count = 1;
        SnPlace(img, 0, 1000.45, 2000, 10.05, 0.05, 2, 0, true);
        const LONG kicks_a = st.kicks, woken_a = st.woken, shoves_a = st.shoves, dust_a = st.dust, noises_a = st.noises, seen_a = st.seen, only_a = st.wide_only, handed_a = st.handed,
                   wide_a = st.wide_handed, moving_a = st.wide_moving, searches_a = st.searches, touched_a = st.touched, unproven_a = st.unproven, proven_a = st.proven;
        const int wide_before = g_sn_wide;
        walk_on(12);
        const LONG looks = st.searches - searches_a;
        const bool found = looks == 11 && g_sn_wide - wide_before == looks && !g_sn_wide_bad && st.seen - seen_a == looks && st.wide_only - only_a == looks &&
                           st.handed - handed_a == 2 * looks && st.wide_handed - wide_a == 3 * looks && st.wide_moving - moving_a == looks && st.his_at[0x6A] == 1 && st.his_wide[0x6A] == 1;
        if (!found)
            printf("      (looks %ld, on every layer %d, not as the first %d, seen %ld, only there %ld, handed %ld and %ld, moving %ld, came within his reach in 6A %ld, of them only there %ld)\n",
                   looks, g_sn_wide - wide_before, g_sn_wide_bad, st.seen - seen_a, st.wide_only - only_a, st.handed - handed_a, st.wide_handed - wide_a, st.wide_moving - moving_a,
                   static_cast<long>(st.his_at[0x6A]), static_cast<long>(st.his_wide[0x6A]));
        Check(found, "stones: one in a layer that the layer the mod searches on (8, the companion body of Sam's walker) does not meet is not handed to that search; the second one, on "
                     "every layer, is handed it, and it is counted once in its layer");
        const bool untouched = !g_sn_added && !g_sn_wake[0] && !g_sn_dust[0] && !g_sn_heards && wait_of(0) == 0 && st.kicks == kicks_a && st.woken == woken_a && st.dust == dust_a &&
                               st.shoves == shoves_a && st.noises == noises_a && st.touched == touched_a + 1 && st.unproven == unproven_a + 1 && st.proven == proven_a;
        if (!untouched)
            printf("      (speed given %d times, woken %d, dust asked %d, noises %d, its wait %.2f, left as it lay %ld)\n", g_sn_added, g_sn_wake[0], g_sn_dust[0], g_sn_heards, wait_of(0),
                   st.unproven - unproven_a);
        Check(untouched, "stones: such a stone at his feet is counted and NOT touched while the game has not kicked a stone of its layer under Sam: no wake, no kick, no noise, no dust, no push");
        Check(said("stones: one lies in the physics' layer 6A, moving freely; the search on layer 08 (8 is the companion body of Sam's walker, 53 a vehicle) was NOT handed it, only the search on every layer was") == 1 &&
                  said("stones: one at his feet in layer 6A gets no kick: only the search on every layer was handed it, and the game has not kicked a stone of that layer under Sam") == 1,
              "stones: the layer such a stone lies in is named in the log once, and that it is left as it lies, once");

        g_sn_sam[0] = 1010, g_sn_sam[1] = 2000, g_sn_sam[2] = 10;
        g_sn_count = 2, SnPlace(img, 1, 1010, 2000, 10.05, 0.05, 2, 0);
        const LONG fresh_a = st.sam_fresh;
        sam_looks(0);
        set_speed(1, 0.6f), sam_looks(0.133);
        const bool moved_once = st.sam_at[0x6A] == 1 && st.sam_wide[0x6A] == 1 && st.sam_moved[0x6A] == 1;
        sam_looks(0.133);
        walk_on(12);
        Check(moved_once && st.sam_moved[0x6A] == 1 && !st.sam_kicked[0x6A] && st.sam_fresh == fresh_a &&
                  said("stones: under Sam one in layer 6A began to move (0.60 m/s) though the game set no kick mark on it") == 1 && !g_sn_added && !g_sn_wake[0] && !g_sn_dust[0] &&
                  st.unproven == unproven_a + 2 && st.his_at[0x6A] == 1,
              "stones: one that began to move under Sam though the game set no kick mark is counted for the log, once, and he still touches nothing");

        g_sn_stone_layer = 0x6C, g_sn_count = 3, SnPlace(img, 2, 1000.45, 2000, 10.05, 0.05, 2, 0);
        const LONG kicks_o = st.kicks;
        walk_on(12);
        const bool he_kicked = st.kicks == kicks_o + 1 && wait_of(2) == 2.0f && !g_sn_wake[0];
        SnMove(2, 1010.2, 2000, 10.05, 0.05);
        sam_looks(0.133);
        Check(he_kicked && st.sam_at[0x6C] == 1 && !st.sam_wide[0x6C] && !st.sam_kicked[0x6C] && st.sam_fresh == fresh_a,
              "stones: a mark he set himself (a stone he kicked that rolled to Sam's feet) is not taken for the game's kick");

        const LONG unproven_m = st.unproven, noises_m = st.noises;
        set_wait(1, 1.95f), sam_looks(0.133);
        const bool named_other = !st.sam_kicked[0x6A] && st.sam_marked[0x6A] == 1 && st.sam_fresh == fresh_a &&
                                 said("stones: a stone in layer 6A at Sam's feet got the game's own kick mark, but his walker does not meet that layer") == 1;
        g_sn_stone_layer = 0x6A, walk_on(12);
        const bool left_alone = !g_sn_added && !g_sn_wake[0] && !g_sn_dust[0] && st.noises == noises_m && st.unproven == unproven_m + 1;
        if (!(named_other && left_alone))
            printf("      (taken for Sam's kick %ld, counted as another's %ld, he pushed %d times)\n", static_cast<long>(st.sam_kicked[0x6A]), static_cast<long>(st.sam_marked[0x6A]), g_sn_added);
        Check(named_other && left_alone, "stones: a kick mark on a stone at Sam's feet that his walker cannot have touched (it asks on 1F, the stone lies in 6A) is something else's: it is "
                                         "counted and named as that, and he goes on leaving such stones alone");
        set_wait(1, 0), sam_looks(0.133);

        walks_in(0x09);
        set_wait(1, 1.95f), sam_looks(0.133);
        const bool proof = st.sam_kicked[0x6A] == 1 && st.sam_fresh == fresh_a + 1 &&
                           said("stones: under Sam the game itself kicked one in layer 6A", "From now on he wakes and kicks the stones of that layer at his own feet too") == 1;
        SnMove(0, 1050, 2000, 10.05, 0.05);
        g_sn_stone_layer = 0x6A, g_sn_count = 4, SnPlace(img, 3, 1000.45, 2000, 10.05, 0.05, 2, 0, true);
        const LONG kicks_p = st.kicks, dust_p = st.dust, shoves_p = st.shoves, noises_p = st.noises, proven_p = st.proven, unproven_p = st.unproven;
        SnClear();
        for (n = 0; n < 40 && !g_sn_added; ++n) at(1000 + 0.025 * n);
        const float kick_p = static_cast<float>(1.0 / 60 * st.speed[0] * 40);
        const bool kicked_p = n == 8 && g_sn_added == 1 && g_sn_wake[3] == 1 && g_sn_dusted[3] == 1 && st.dust == dust_p + 1 && st.kicks == kicks_p + 1 && g_sn_adds[0].id == 4 &&
                              g_sn_adds[0].bi == g_sn_sys2 + 0x1C0 && Near(g_sn_adds[0].v[0], kick_p) && wait_of(3) == 2.0f && g_sn_heards == 1 && st.noises == noises_p + 1 &&
                              st.shoves == shoves_p && st.proven == proven_p + 1 && st.unproven == unproven_p && st.his_at[0x6A] == 2;
        if (!(proof && kicked_p))
            printf("      (the game's kicks seen in 6A %ld, steps %d, speed given %d times, woken %d, dust shown %d, noises %d, its wait %.2f, woken on proof %ld)\n",
                   static_cast<long>(st.sam_kicked[0x6A]), n, g_sn_added, g_sn_wake[3], g_sn_dusted[3], g_sn_heards, wait_of(3), st.proven - proven_p);
        Check(proof && kicked_p, "stones: after the game itself kicked one of that layer under Sam (its own mark, new on a stone at Sam's feet), his next stone of that layer is woken, "
                                 "kicked with his speed, waits 2 s, makes its noise and shows its dust, as the game does it; it is still not pushed on");

        SnMove(3, 1050, 2001, 10.05, 0.05);
        g_sn_stone_layer = 0x6B, g_sn_count = 5, SnPlace(img, 4, 1000.45, 2000, 10.05, 0.05, 2, 0, true);
        walk_on(12);
        Check(!g_sn_added && !g_sn_wake[4] && !g_sn_dust[4] && !g_sn_heards && st.unproven == unproven_p + 1 && st.his_at[0x6B] == 1 && st.his_wide[0x6B] == 1 &&
                  said("stones: one at his feet in layer 6B gets no kick") == 1,
              "stones: that proof holds for the one layer only: a stone of another layer the search on layer 8 is not handed (6B) is still left as it lies");

        char want[800];
        _snprintf_s(want, _TRUNCATE,
                    "stones, the two searches: on layer 08 (that of the companion body of Sam's walker) the physics handed over %ld bodies, on a vehicle's layer 53 %ld, on every layer %ld "
                    "(%ld of them move freely); bodies passed over because their +40 points where nothing can be read: %ld | stones only the search on every layer was handed, counted at "
                    "every look: %ld | of those he walked into: given no kick, because the game has not kicked a stone of their layer under Sam, %ld; woken and kicked, because it "
                    "has, %ld | pushed by his legs: %ld (%ld times, at most %.1f m/s; at Sam's feet stones began to move at up to %.1f m/s) | Sam's walker: ",
                    st.handed, st.ride_handed, st.wide_handed, st.wide_moving, st.unread, st.wide_only, st.unproven, st.proven, st.pushed_on, st.leg_pushes, static_cast<double>(st.leg_fastest),
                    static_cast<double>(st.sam_fastest));
        g_sn_logged = 0, g_log_now = SnHear, LogStones(), g_log_now = log_was;
        const char *at_his = g_sn_log[3], *at_sams = g_sn_log[4];
        const bool told = g_sn_logged == 5 && strstr(g_sn_log[1], "stones: searches ") == g_sn_log[1] && strstr(g_sn_log[2], want) == g_sn_log[2] && st.handed > 0 &&
                          st.unproven - unproven_a == 5 && st.proven - proven_a == 1 &&
                          strstr(at_his, "stones at his feet, by the layer they lie in (each counted once, when it comes within reach): | 6A: 2, found only by the search on every layer, he "
                                         "may kick them: YES, the game kicked one of this layer under Sam | 6B: 1, found only by the search on every layer, he may kick them: no, his "
                                         "legs push them | 6C: 1, found by the search on layer 08 too, he may kick them: yes, as before (heavy ones only get the push)") == at_his &&
                          strstr(at_sams, "stones at Sam's feet, by the layer they lie in (each counted once, when it comes within reach): | 6A: 1, found only by the search on every layer; "
                                          "the game kicked 1, marked by something else 1, began to move without a kick 1 (0 of them the way he walked) | 6C: 1, found by the search on layer 08 too; the game "
                                          "kicked 0, marked by something else 0, began to move without a kick 0 (0 of them the way he walked)") == at_sams &&
                          !strstr(at_sams, "6B");
        if (!told) printf("      (lines %d)\n      [%s]\n      [%s]\n      [%s]\n", g_sn_logged, g_sn_log[2], at_his, at_sams);
        Check(told, "stones: the log tells what the physics handed each search, in which layers stones lie at his feet and at Sam's, for each layer what the game kicked under Sam and "
                    "what began to move without a kick, whether he may kick there, and how many stones he left as they lay for want of that proof");
        {
            const Stones as_it_was = st;
            const LONG big = 2000000000;
            for (int l = 0; l < kPhysLayers; ++l) st.his_at[l] = big, st.his_wide[l] = l & 1 ? big : 0, st.sam_at[l] = big, st.sam_wide[l] = l & 2 ? big : 0, st.sam_kicked[l] = l & 4 ? big : 0, st.sam_moved[l] = big, st.sam_marked[l] = big, st.sam_pushed[l] = l & 8 ? big : 0;
            st.handed = big, st.ride_handed = big, st.wide_handed = big, st.wide_moving = big, st.unread = big, st.wide_only = big, st.unproven = big, st.proven = big, st.pushed_on = big, st.leg_pushes = big, st.leg_fastest = 10, st.sam_fastest = 1000;
            st.searches = big, st.seen = big, st.more = big, st.touched = big, st.fixed = big, st.heavy = big, st.busy = big, st.woken = big, st.kicks = big, st.no_body = big, st.noises = big;
            st.cooling = big, st.dust = big, st.shoves = big, st.sam_searches = big, st.sam_seen = big, st.sam_fresh = big, st.loose_seen = big, st.loose_pushed = big, st.ride_searches = big;
            st.ride_seen = big, st.ride_pushed = big, st.ride_kicks = big, st.walker_kind = 1, st.walker_word = 0xFFFFFFFF, st.walker_given = 0xFFFFFFFF, st.layer = 0x7F;
            g_sn_logged = 0, g_sn_longest = 0, g_log_now = SnHear, LogStones(), g_log_now = log_was;
            const bool fits = g_sn_logged == 5 && g_sn_longest > 700 && g_sn_longest <= 990 && strstr(g_sn_log[3], " more layers that do not fit this line") &&
                              strstr(g_sn_log[4], " more layers that do not fit this line") && strstr(g_sn_log[3], " | 01: 2000000000, found only by the search on every layer");
            if (!fits) printf("      (lines %d, the longest %d letters)\n", g_sn_logged, g_sn_longest);
            st = as_it_was;
            Check(fits, "stones: with every counter as large as it gets and stones in all 128 layers, no line of the log is longer than 990 letters (the log's own line holds 1024 with "
                        "its time), and the lines by layers say how many layers did not fit");
        }
        forget(), g_sn_stone_layer = 0x6A, g_sn_count = 2;
        SnPlace(img, 0, 1050, 2000, 10.05, 0.05, 2, 0), SnPlace(img, 1, 1010, 2000, 10.05, 0.05, 2, 0);
        sam_looks(0), sam_looks(0.133);
        const LONG fresh_k = st.sam_fresh;
        set_wait(1, 1.86f), set_speed(1, 0.6f), sam_looks(0.133);
        const bool late_kick = st.sam_kicked[0x6A] == 1 && st.sam_fresh == fresh_k + 1 && !st.sam_moved[0x6A];
        set_wait(1, 1.33f), set_speed(1, 0), sam_looks(0.53);
        set_wait(1, 1.2f), set_speed(1, 0.6f), sam_looks(0.133);
        const bool pushed_on = st.sam_kicked[0x6A] == 1 && !st.sam_moved[0x6A];
        if (!(late_kick && pushed_on)) printf("      (a kick right after a look %d; pushed on while it waits %d: kicked %ld, moved %ld)\n", late_kick, pushed_on, static_cast<long>(st.sam_kicked[0x6A]), static_cast<long>(st.sam_moved[0x6A]));
        Check(late_kick && pushed_on, "stones: a kick in the frame right after a look at Sam's feet is counted as the game's kick, and a kicked stone that is pushed on while its wait still runs is not "
                                      "counted as one that moved without a kick");
        set_wait(1, 0), set_speed(1, 0), sam_looks(2.5), sam_looks(0.133);
        NoteOurKick(g_sn[1].comp), set_wait(1, 1.0f), sam_looks(1.0);
        Check(st.sam_kicked[0x6A] == 1 && !st.sam_marked[0x6A] && !st.sam_moved[0x6A], "stones: the mark he left on a stone at Sam's feet a second ago is not counted as the game's kick, for as long as it can be on the stone");
        BYTE* const rode = g_items.my_ride;
        set_wait(1, 0), set_speed(1, 0), sam_looks(0.6);
        const LONG at_sam_r = st.sam_searches;
        g_items.my_ride = stone_sam, set_speed(1, 0.6f), sam_looks(0.133);
        const bool not_asked = st.sam_searches == at_sam_r && !st.sam_moved[0x6A] && st.sam_kicked[0x6A] == 1;
        g_items.my_ride = rode, sam_looks(0.133);
        Check(not_asked && !st.sam_moved[0x6A] && st.sam_kicked[0x6A] == 1, "stones: while Sam rides, his feet are not looked at, and what his vehicle did to a stone is not counted when he is on foot again");
        walks_in(0x1F), forget(), g_sn_stone_layer = 0x6A, g_sn_count = 3, g_sn_sam[0] = 1010;
        SnPlace(img, 0, 1000.45, 2000, 10.05, 0.05, 2, 0, true), SnPlace(img, 1, 1010.3, 2000, 10.05, 0.05, 2, 0), SnPlace(img, 2, 1010.3, 2000.2, 10.05, 0.05, 2, 0);
        const LONG kicks_d = st.kicks, dust_d = st.dust, noises_d = st.noises, woken_d = st.woken, pushed_d = st.pushed_on, unproven_d = st.unproven;
        sam_looks(0), sam_looks(0.133);
        g_sn_sam[0] = 1010.1, set_speed(1, -0.6f), sam_looks(0.133);
        set_speed(2, 0.6f), sam_looks(0.133);
        const bool not_his = st.sam_moved[0x6A] == 2 && !st.sam_pushed[0x6A];
        set_speed(1, 0), set_speed(2, 0), sam_looks(0.133);
        g_sn_sam[0] = 1010.2, set_speed(1, 0.6f), sam_looks(0.133);
        const bool one_seen = st.sam_pushed[0x6A] == 1;
        walk_on(12);
        const bool once_is_none = !g_sn_added && !g_sn_wake[0] && st.unproven == unproven_d + 1 && st.pushed_on == pushed_d;
        g_sn_sam[0] = 1010.3, set_speed(2, 0.6f), sam_looks(0.133);
        const bool two_seen = st.sam_pushed[0x6A] == 2 && !st.sam_kicked[0x6A] &&
                              said("stones: under Sam two in layer 6A began to move the way he walked, with no kick mark: a body of his pushed them, as his own legs do it") == 1;
        walk_on(12);
        const bool walker_none = !g_sn_added && !g_sn_wake[0] && !g_sn_dust[0] && !g_sn_heards && wait_of(0) == 0 && st.kicks == kicks_d && st.dust == dust_d && st.noises == noises_d &&
                                 st.woken == woken_d && st.pushed_on == pushed_d && st.unproven == unproven_d + 2;
        g_sn_logged = 0, g_log_now = SnHear, LogStones(), g_log_now = log_was;
        const bool log_d = g_sn_logged == 5 && strstr(g_sn_log[2], "; at Sam's feet stones began to move at up to 0.6 m/s)") &&
                           strstr(g_sn_log[3], "| 6A: 1, found only by the search on every layer, he may kick them: no, his legs push them") &&
                           strstr(g_sn_log[4], "began to move without a kick 4 (2 of them the way he walked)");
        g_sn_stone_layer = 0x6B, g_sn_count = 4, SnMove(0, 1050, 2000, 10.05, 0.05), SnPlace(img, 3, 1000.45, 2000, 10.05, 0.05, 2, 0);
        walk_on(12);
        const bool other_layer = !g_sn_added && st.unproven == unproven_d + 3;
        if (!(not_his && one_seen && once_is_none && two_seen && walker_none && log_d && other_layer))
            printf("      (not his %d, one seen %d, once is none %d, two seen %d, still none %d, log %d, another layer %d)\n      [%s]\n      [%s]\n      [%s]\n", not_his, one_seen, once_is_none,
                   two_seen, walker_none, log_d, other_layer, g_sn_log[2], g_sn_log[3], g_sn_log[4]);
        Check(not_his && one_seen && once_is_none && two_seen && walker_none && log_d && other_layer,
              "stones: stones that began to move under Sam the way he walked are counted (not one that rolls towards him or moves while he stands), with their speed; the walker's part of him "
              "still does nothing to a stone the search on layer 8 is not handed");
        const Feet feet_was = g_feet;
        const float strong = st.strength;
        auto leg = [&](double x, double up = 0) {
            const double l[4][3] = {{x - 0.2, 2000, 10.9 + up}, {x - 0.1, 2000, 10.5 + up}, {x, 2000, 10.1 + up}, {x + 0.14, 2000, 10.03 + up}};
            memcpy(g_feet.leg_at[0], l, sizeof(l)), memcpy(g_feet.leg_at[1], l, sizeof(l));
            for (auto& j : g_feet.leg_at[1]) j[0] = j[0] - x + 999.5;
            g_feet.leg_known = true;
        };
        auto frame = [&](double step = 1.0 / 60) {
            const int had = g_sn_added;
            LegsAt(step);
            for (int i = had; i < g_sn_added; ++i)
                for (int j = 0; j < 3; ++j) {
                    float now;
                    memcpy(&now, g_sn[g_sn_adds[i].id - 1].mp + j * 4, 4), now += g_sn_adds[i].v[j], memcpy(g_sn[g_sn_adds[i].id - 1].mp + j * 4, &now, 4);
                }
        };
        auto lay = [&](uint32_t layer, uint8_t motion, float moves = 0) {
            SnClear(), st.leg_moving = false, st.leg_touchings = 0, g_sn_stone_layer = layer, g_sn_count = 1;
            SnPlace(img, 0, 1000.45, 2000, 10.05, 0.05, motion, 0, true), set_speed(0, moves);
        };
        auto swing = [&](double speed, int frames = 12) {
            for (int i = 0; i < frames; ++i) leg(1000.0 + speed * dt * i), frame();
        };
        auto speed_of = [&](int j) { return Rd<float>(g_sn[0].mp, j * 4); };
        g_body.live = {0, 0, 0}, g_body.mix = 0, g_feet.note[0].state = 0;
        const LONG on_e = st.pushed_on, kicks_e = st.kicks, noises_e = st.noises;
        lay(0x6A, 2), swing(3);
        const bool whole = fabs(speed_of(0) - 3) < 0.06 && speed_of(1) == 0 && fabs(speed_of(2)) < 0.3 && g_sn_added >= 1 && adds(1, push_bi) == g_sn_added && st.pushed_on == on_e + 1 &&
                           !g_sn_wake[0] && !g_sn_dust[0] && !g_sn_heards && st.kicks == kicks_e && st.noises == noises_e;
        if (!whole) printf("      (its speed %.2f %.2f %.2f, pushed %d times, counted %ld)\n", speed_of(0), speed_of(1), speed_of(2), g_sn_added, st.pushed_on - on_e);
        Check(whole, "stones: his foot, swinging at 3 m/s, meets a small stone (6A): the stone takes on the foot's whole speed, as under Sam, not a share of his walking speed; no wake, kick, noise or dust");
        st.strength = 1;
        const float none = 0.02f;
        lay(0x6A, 2), memcpy(g_sn[0].mp + 0x58, &none, 4), swing(3);
        const bool heavy_too = fabs(speed_of(0) - 3) < 0.06;
        st.strength = strong;
        lay(0x6B, 2), swing(1.5, 24);
        Check(heavy_too && fabs(speed_of(0) - 1.5) < 0.06, "stones: a leg gives way to nothing: a heavy stone gets the same speed, whatever the strength of Sam's walker, and one of the middle gimmicks (6B) too");
        lay(0x6A, 2, 4), swing(3, 5);
        const int faster = g_sn_added;
        lay(0x6A, 0), swing(3);
        const int fixed_one = g_sn_added;
        lay(0x09, 2), swing(3);
        const int not_met = g_sn_added;
        lay(0x6A, 2);
        for (int i = 0; i < 12; ++i) leg(1000.40, 0.3 - 0.02 * i), frame();
        const int trodden = g_sn_added;
        lay(0x6A, 2), leg(1000.2), frame(), leg(1000.3), frame(0), leg(1000.3), frame(), leg(1000.3), frame(), leg(1000.3), frame();
        const int stands = g_sn_added;
        lay(0x6A, 2), leg(999), frame(), leg(1000.3), frame();
        const int jumped_there = g_sn_added;
        lay(0x6A, 2), leg(1000.2), frame(), g_feet.leg_known = false, frame(), leg(1000.3), frame();
        const int unknown = g_sn_added;
        if (faster || fixed_one || not_met || trodden || stands || jumped_there || unknown)
            printf("      (pushed: a faster one %d, a fixed one %d, one of another layer %d, trodden on %d, stands %d, jumped %d, legs not known %d)\n", faster, fixed_one, not_met, trodden, stands, jumped_there, unknown);
        lay(0x6A, 2), swing(3);
        Check(g_sn_added && !faster && !fixed_one && !not_met && !trodden && !stands && !jumped_there && !unknown,
              "stones: his legs leave alone a stone that rolls away faster, a fixed one, one of a layer the game's leg bodies do not meet, one he treads on from above, and every stone while he stands, "
              "after a pause, after a jump of his place or when his legs were not known");
        g_feet = feet_was;
        forget();
        g_echo.stood_still = still_kept;
    }
    g_sn_stone_layer = 0x6C, forget();

    SnClear(), g_sn_count = 1;
    SnPlace(img, 0, 1000.45, 2000, 10.05, 0.05, 2, 0, true);
    const LONG kicks = st.kicks, shoves = st.shoves, dust = st.dust, noises = st.noises, cooling0 = st.cooling, only0 = st.wide_only, seen0 = st.seen, searches0 = st.searches;
    for (n = 0; n < 40 && !g_sn_added; ++n) at(1000 + 0.025 * n);
    const double vx = st.speed[0], s = 1.0 / 60;
    const bool asked = g_sn_world_seen == g_sn_world && g_sn_middle[0] == 1000 + 0.025 * (n - 1) && g_sn_middle[1] == 2000 && Near(static_cast<float>(g_sn_middle[2]), 10.3) &&
                       Near(g_sn_radius, 0.6) && g_sn_layer == 8 && g_sn_group == 0xFF && !g_sn_yes && !g_sn_out_bad && !g_sn_on_bad && g_sn_wide == g_sn_searches && !g_sn_wide_bad;
    Check(asked, "stones: the game's search is asked around his body, on the layer measured for Sam and once more on every layer; it is never told yes, so it keeps nothing");
    Check(st.wide_only == only0 && st.seen - seen0 == st.searches - searches0 && st.his_at[0x6C] == 1 && !st.his_wide[0x6C] &&
              said("stones: one lies in the physics' layer 6C, moving freely; the search on layer 08", "was handed it too", 3) == 1,
          "stones: one that both searches are handed is one stone, and not counted as found on every layer only");
    const float kick = static_cast<float>(s * vx * 40), hop = 0.2f * kick;
    const SnAdd& k0 = g_sn_adds[0];
    const bool kicked = n == 8 && g_sn_added == 2 && g_sn_wake[0] == 1 && g_sn_dusted[0] == 1 && st.dust == dust + 1 && k0.bi == kick_bi && k0.id == 1 && Near(k0.v[0], kick) &&
                        k0.v[1] == 0 && Near(k0.v[2], s * hop) && k0.v[3] == k0.v[2] && Rd<float>(g_sn[0].comp, 0x224) == 2.0f && st.kicks == kicks + 1;
    Check(kicked, "stones: when his foot meets one, it is woken, kicked with his speed as the game kicks with Sam's, waits 2 s, and shows its dust");
    const SnHeard& h0 = g_sn_heard[0];
    Check(g_sn_heards == 1 && h0.ai == g_sn_ai + 0xB8 && !h0.zero && h0.res == g_sn_noise && h0.at == reinterpret_cast<const double*>(g_sn[0].ent + 0xE8) && !h0.zero2 &&
              Rd<uint64_t>(g_sn_made, 0x98) == 0 && st.noises == noises + 1,
          "stones: the kick makes the noise the AI hears, where the stone is, as the game's own kick does");
    const SnAdd& p0 = g_sn_adds[1];
    Check(p0.bi == push_bi && p0.id == 1 && Near(p0.v[0], 0.9 * vx) && p0.v[1] == 0 && p0.v[2] == 0 && st.shoves == shoves + 1,
          "stones: and while it moves freely, he pushes it on along the ground (the body as the search found it)");
    float moving = 0.5f;
    memcpy(g_sn[0].mp, &moving, 4);
    at(1000 + 0.025 * n++);
    const double apart = sqrt(0.2 * 0.2 + 0.2 * 0.2) - 0.3, push = 0.9 * (st.speed[0] - 0.5) - apart * 0.4 / dt;
    const bool again = g_sn_added == 3 && g_sn_wake[0] == 2 && g_sn_dust[0] == 2 && g_sn_dusted[0] == 1 && st.dust == dust + 1 && st.kicks == kicks + 1 && g_sn_heards == 1 &&
                       Near(g_sn_adds[2].v[0], push);
    st.strength = 10;
    at(1000 + 0.025 * n++);
    const bool strong = g_sn_added == 4 && Near(g_sn_adds[3].v[0], 10 * dt * 2) && st.shoves == shoves + 3;
    st.strength = 0;
    at(1000 + 0.025 * n++);
    const bool unknown = g_sn_added == 4 && g_sn_wake[0] == 4;
    st.strength = 1000;
    const float over = 0;
    memcpy(g_sn[0].comp + 0x224, &over, 4);
    at(1000 + 0.025 * n++);
    const bool twice = g_sn_added == 6 && g_sn_adds[4].bi == kick_bi && g_sn_adds[5].bi == push_bi && st.kicks == kicks + 2 && g_sn_heards == 2 && g_sn_dusted[0] == 1 &&
                       st.cooling == cooling0;
    Check(again && strong && unknown && twice,
          "stones: while touched, woken every frame as for Sam; kicked again only when its 2 s are over, dust only when its own second is; the push: what is left of his "
          "speed into it and the overlap, at most Sam's strength, none while that is not known");

    SnClear(), g_sn_count = 1;
    SnPlace(img, 0, 999.6, 2000, 10.05, 0.05, 2, 0);
    const LONG touched = st.touched;
    for (int i = 0; i < 6; ++i) at(999.75 + 0.025 * i);
    Check(st.touched == touched && !g_sn_added && !g_sn_wake[0], "stones: one behind him, as he walks away: untouched");

    SnClear(), g_sn_count = 7;
    SnPlace(img, 0, 1000.45, 2000, 10.05, 0.05, 2, 0);
    SnPlace(img, 1, 1000.45, 2000, 10.05, 0.05, 2, 1.0f);
    SnPlace(img, 2, 1000.45, 2000, 10.05, 0.05, 2, 0);
    Put(g_sn[2].comp, 0x158, 1);
    SnPlace(img, 3, 1000.45, 2000, 10.05, 0.05, 2, 0);
    Put(g_sn[3].comp, 0x60, reinterpret_cast<uint64_t>(g_sn[3].gimmick)), g_sn[3].gimmick[0x60] = 3;
    SnPlace(img, 4, 1000.45, 2000, 10.05, 0.05, 2, 0, true);
    g_sn[4].inst[0x7B] = 1;
    SnPlace(img, 5, 1000.45, 2000, 10.05, 0.05, 0, 0);
    SnPlace(img, 6, 1000.45, 2000, 10.05, 0.05, 1, 0);
    const LONG heavy = st.heavy, cooling = st.cooling, no_body = st.no_body, busy = st.busy, fixed = st.fixed, touched7 = st.touched;
    for (n = 0; n < 40 && !g_sn_wake[0]; ++n) at(1000 + 0.025 * n);
    const bool kinds = g_sn_wake[0] == 1 && adds(1, kick_bi) == 1 && adds(1, push_bi) == 1 && g_sn_dusted[0] == 1 &&
                       g_sn_wake[1] == 1 && !adds(2, kick_bi) && adds(2, push_bi) == 1 && g_sn_dusted[1] == 1 && st.cooling == cooling + 1 &&
                       !g_sn_wake[2] && !g_sn_dust[2] && !adds(3, kick_bi) && adds(3, push_bi) == 1 && st.busy == busy + 1 &&
                       !g_sn_wake[3] && !g_sn_dust[3] && !adds(4, kick_bi) && adds(4, push_bi) == 1 && st.heavy == heavy + 1 &&
                       g_sn_wake[4] == 1 && !adds(5, kick_bi) && adds(5, push_bi) == 1 && st.no_body == no_body + 1 && Rd<float>(g_sn[4].comp, 0x224) == 2.0f &&
                       g_sn_heards == 1 && g_sn_heard[0].at == reinterpret_cast<const double*>(g_sn[4].ent + 0xE8) && g_sn_dusted[4] == 1 &&
                       !g_sn_wake[5] && !g_sn_dust[5] && !adds(6, kick_bi) && !adds(6, push_bi) && st.fixed == fixed + 1 &&
                       g_sn_wake[6] == 1 && adds(7, kick_bi) == 1 && !adds(7, push_bi) && g_sn_dusted[6] == 1 && st.touched == touched7 + 7;
    Check(kinds, "stones: one kicked lately: dust, no kick; busy ones and heavy gimmicks: only the push; one a kick may not push: its wait and noise; fixed ones: "
                 "nothing (Sam's body leaves them alone too); one the game moves: no push");
    at(1000 + 0.025 * n++);
    const bool next = g_sn_wake[0] == 2 && adds(1, kick_bi) == 1 && adds(1, push_bi) == 2 && g_sn_dusted[0] == 1 && g_sn_wake[1] == 2 && adds(2, push_bi) == 2 &&
                      st.cooling == cooling + 1 && adds(3, push_bi) == 2 && st.busy == busy + 1 && adds(4, push_bi) == 2 && st.heavy == heavy + 1 && g_sn_wake[4] == 2 &&
                      adds(5, push_bi) == 2 && st.no_body == no_body + 1 && !g_sn_wake[5] && st.fixed == fixed + 1 && g_sn_wake[6] == 2 && adds(7, kick_bi) == 1 &&
                      st.touched == touched7 + 7 && g_sn_heards == 1;
    Check(next, "stones: the next frame of the same touches: each again as the game does it, and counted once");

    bool quiet = true;
    for (int v = 0; v < 4; ++v) {
        SnClear(), g_sn_count = 1;
        SnPlace(img, 0, 1000.45, 2000, 10.05, 0.05, 2, 0, true);
        if (v == 0) g_sn_room[0x38] = 0;
        if (v == 1) Put(g_sn[0].recipe, 0x30, 0);
        if (v == 2) SetGlobal(kStimuli, nullptr);
        if (v == 3) Put(g_sn_a, 0x20, 0);
        const LONG k = st.kicks;
        for (n = 0; n < 40 && !g_sn_wake[0]; ++n) at(1000 + 0.025 * n);
        quiet = quiet && st.kicks == k + 1 && !g_sn_heards;
        g_sn_room[0x38] = 1, SetGlobal(kStimuli, g_sn_ai), Put(g_sn_a, 0x20, reinterpret_cast<uint64_t>(g_sn_b));
    }
    Check(quiet, "stones: no noise where its place lets none be heard, where its data has none, or without the AI");

    SnClear(), g_sn_count = 20;
    for (int i = 0; i < 20; ++i) SnPlace(img, i, 999.6, 2000, 10.05, 0.05, 2, 0);
    const LONG more = st.more, seen = st.seen;
    for (int i = 0; i < 6; ++i) at(1000 + 0.025 * i);
    const bool counted = st.more - more == 5 * 4 && st.seen - seen == 5 * kMostStones && !g_sn_added;
    SnClear(), g_sn_count = 1, g_sn_twice = true;
    SnPlace(img, 0, 1000.45, 2000, 10.05, 0.05, 2, 0);
    const LONG seen2 = st.seen, searches2 = st.searches;
    for (n = 0; n < 40 && !g_sn_wake[0]; ++n) at(1000 + 0.025 * n);
    g_sn_twice = false;
    const bool once = g_sn_wake[0] == 1 && g_sn_dust[0] == 1 && g_sn_added == 2 && st.searches > searches2 && st.seen - seen2 == st.searches - searches2;
    const LONG touched3 = st.touched, cooling3 = st.cooling;
    SetGlobal(kPhysics, nullptr), at(1000 + 0.025 * n++), SetGlobal(kPhysics, g_sn_world);
    const bool lost = !st.touchings && st.moving;
    at(1000 + 0.025 * n++);
    const bool anew = st.touched == touched3 + 1 && st.cooling == cooling3 + 1;
    const int before_jump = g_sn_searches;
    at(1005), at(1005.025, true, 10, 0.2);
    const bool jumped = g_sn_searches == before_jump && !st.moving;
    at(1005.05), at(NAN), at(1005.1);
    const bool no_number = g_sn_searches == before_jump && isfinite(st.speed[0]) && isfinite(st.speed[1]) && isfinite(st.speed[2]);
    at(1005.125);
    Check(counted && once && lost && anew && jumped && no_number && g_sn_searches == before_jump + 1,
          "stones: more than 16 at once are counted, not kept; one found twice is one; a failed search forgets the touches; a jump, a long frame or a place that is no number starts over");
    {
        at(1010), at(1010.025), at(1010.05), at(1010.075);
        const double walking = st.speed[0];
        const LONG caught_before = st.caught_up;
        at(1010.675);
        const bool no_kick_speed = walking > 0.5 && st.speed[0] == 0 && st.caught_up == caught_before + 1;
        at(1010.7), at(1010.725);
        if (!(no_kick_speed && st.speed[0] > 0)) printf("      (walking %.2f, after the catch-up %.2f, counted %ld)\n", walking, st.speed[0], st.caught_up - caught_before);
        Check(no_kick_speed && st.speed[0] > 0 && st.speed[0] < 2, "stones: a catch-up of his place within one frame is no speed (nothing is kicked with it), and he walks on");
    }

    SnClear(), g_sn_count = 1, st.strength = 1000;
    SnPlace(img, 0, 1000.225, 2000.45, 10.05, 0.05, 2, 0);
    int m = 0;
    for (; m < 40 && !g_sn_added; ++m) {
        const double p[3] = {1000 + 0.0125 * m, 2000 + 0.025 * m, 10};
        StonesAt(p, dt, true);
    }
    const double ex = st.speed[0], ey = st.speed[1];
    const float kx = static_cast<float>(s * ex * 40), ky = static_cast<float>(s * ey * 40);
    const float up = static_cast<float>(s * 0.2 * sqrt(static_cast<double>(kx) * kx + static_cast<double>(ky) * ky));
    const double ux = 0.1375, uy = 0.275, ul = sqrt(ux * ux + uy * uy);
    const double along = 0.9 * (ex * ux + ey * uy) / ul;
    const SnAdd &kd = g_sn_adds[0], &pd = g_sn_adds[1];
    Check(m == 8 && ey > 1 && Near(static_cast<float>(ex), ey / 2) && g_sn_added == 2 && kd.bi == kick_bi && Near(kd.v[0], kx) && Near(kd.v[1], ky) &&
              Near(kd.v[2], up) && pd.bi == push_bi && Near(pd.v[0], along * ux / ul) && Near(pd.v[1], along * uy / ul) && pd.v[2] == 0,
          "stones: walking along both ways, he touches it where he should, and the kick and the push go the way he walks");

    forget();
    SnClear(), g_sn_count = 2;
    SnPlace(img, 0, 1010, 2000, 10.05, 0.05, 2, 1.9f), SnPlace(img, 1, 1010.1, 2000, 10.05, 0.05, 2, 1.0f);
    static BYTE child[0x100], part1[0x10], part2[0x10];
    static BYTE* parts[2] = {part1, part2};
    Put(child, 0, reinterpret_cast<uint64_t>(img + kStoneVt)), Put(child, 0xA8, reinterpret_cast<uint64_t>(parts));
    const int32_t two = 2;
    memcpy(child + 0xB0, &two, 4);
    Put(part1, 0, reinterpret_cast<uint64_t>(img + 0x1000)), Put(part2, 0, reinterpret_cast<uint64_t>(img + 0x2000));
    Put(g_sn[1].comp, 0x158, reinterpret_cast<uint64_t>(child + 0x20));
    g_sn_sam[0] = 1010, g_sn_sam[1] = 2000, g_sn_sam[2] = 10;
    const double him[3] = {1000, 2000, 10}, close_by[3] = {1008, 2000, 10};
    const LONG sam_searches = st.sam_searches, fresh = st.sam_fresh, sam_seen = st.sam_seen;
    const LONG64 still_before = g_echo.stood_still;
    st.sam_every = 0, st.sam_last = 0, st.sam_had = 0, st.children_shown = 0, st.child_named = nullptr;
    auto last_event = [] { return static_cast<const char*>(g_events[(g_events_written - 1) % kEvents]); };
    world = Clock();
    auto look = [&](const double* from, double after, float first, float second) {
        memcpy(g_sn[0].comp + 0x224, &first, 4), memcpy(g_sn[1].comp + 0x224, &second, 4);
        world += static_cast<LONG64>(after * static_cast<double>(g_echo.freq));
        g_echo.stood_still = Now() - world;
        for (int i = 0; i < 8; ++i) StonesAtSam(g_sn_sam, from, stone_sam);
        return st.sam_fresh - fresh;
    };
    LONG counts[9];
    counts[0] = look(him, 0, 1.9f, 1.0f);
    const bool named = st.children_shown == 1 && strstr(last_event(), "a hard touch of Sam made at a stone: vtable 33A3758, parts 1000 2000");
    counts[1] = look(him, 0.133, 1.767f, 0.867f);
    counts[2] = look(him, 0.133, 1.634f, 1.95f);
    counts[3] = look(him, 0.133, 1.501f, 1.95f);
    counts[4] = look(him, 0.133, 2.0f, 1.95f);
    counts[5] = look(him, 3.0, 1.6f, 1.2f);
    counts[6] = look(him, 0.133, 1.95f, 1.2f);
    counts[7] = look(close_by, 0.133, 1.95f, 1.2f);
    counts[8] = look(him, 0.133, 1.95f, 1.2f);
    const LONG want[9] = {0, 0, 1, 1, 2, 3, 4, 4, 4};
    bool once_each = st.sam_searches == sam_searches + 8 && st.sam_seen == sam_seen + 16 && !g_sn_added && !g_sn_wake[0];
    for (int i = 0; i < 9; ++i) once_each = once_each && counts[i] == want[i];
    Check(once_each, "stones: at Sam's feet each kick Sam's own body gave a stone is counted once, and nothing is done to the stones");
    Check(st.sam_at[0x6C] == 2 && !st.sam_wide[0x6C] && st.sam_kicked[0x6C] == 4 && !st.sam_moved[0x6C] &&
              said("stones: under Sam the game itself kicked one in layer 6C", "He kicks those already: the search on layer 08 is handed them") == 1,
          "stones: at Sam's feet the stones and the game's kicks are kept by the layer the stones lie in: each stone once when it comes within reach, each kick once");
    g_echo.stood_still = still_before;
    Put(g_sn[0].comp, 0x158, 0x38);
    for (int i = 0; i < 16; ++i) StonesAtSam(g_sn_sam, him, stone_sam);
    const bool unread = st.children_shown == 2 && strstr(last_event(), "could not be read");
    Put(g_sn[0].comp, 0x158, reinterpret_cast<uint64_t>(child + 0x40));
    for (int i = 0; i < 8; ++i) StonesAtSam(g_sn_sam, him, stone_sam);
    Check(named && unread && st.children_shown == 2, "stones: what a hard touch of Sam made at a stone is named in the log once; one that cannot be read is said so; then no more");

    g_capsule_of = capsule_of_was, g_capsule = capsule_was;

    static BYTE sam_ent[0x200], cap[0x100], crecipe[0x60], cbody[0x50], cmover[0x40], walker[0x100], other_sam[5][0x200];
    Put(cap, 0x30, reinterpret_cast<uint64_t>(crecipe)), Put(crecipe, 0x50, reinterpret_cast<uint64_t>(cbody)), Put(crecipe, 0x20, reinterpret_cast<uint64_t>(cmover));
    const uint32_t layer = 0x89;
    const float round = 0.35f, high = 1.75f, strength = 500;
    memcpy(crecipe + 0x28, &layer, 4), memcpy(cbody + 0x44, &round, 4), memcpy(cbody + 0x40, &high, 4), memcpy(cmover + 0x3C, &strength, 4);
    const uint32_t walker_word = 0x1F, walker_given = 0x1F;
    Put(cap, 0x60, reinterpret_cast<uint64_t>(walker)), memcpy(cap + 0x84, &walker_given, 4);
    Put(walker, 0, reinterpret_cast<uint64_t>(img + kWalkerVt)), memcpy(walker + 0x50, &walker_word, 4);
    g_capsule_of = nullptr, g_capsule = cap;
    st.measured = nullptr, st.measured_ok = false, st.strength = 0, st.layer = 8;
    MeasureStones(sam_ent);
    const bool not_yet = !st.measured_ok && st.strength == 0 && st.layer == 8 && st.measured == sam_ent;
    g_capsule_of = sam_ent;
    for (int i = 0; i < 59; ++i) MeasureStones(sam_ent);
    const bool waits = !st.measured_ok;
    MeasureStones(sam_ent);
    Check(not_yet && waits && st.measured_ok && st.radius == 0.35f && st.height == 1.75f && st.strength == 500 && st.layer == 9,
          "stones: Sam's body in the physics is looked at again until it is known; no push before");
    {
        const bool proxy = st.walker_kind == 1 && st.walker_word == 0x1F && st.walker_given == 0x1F &&
                           strstr(last_event(), "stones: Sam's body in the physics: layer 09 (that of the companion body of his walker), 0.35 m round, 1.75 m high, strength 500 | his walker "
                                                "itself: a PhysicsCharacterMoverProxy that asks on layer 1F");
        auto another = [&](int i, const char* told) {
            g_capsule_of = other_sam[i], MeasureStones(other_sam[i]);
            return strstr(last_event(), "stones: Sam's body in the physics") && strstr(last_event(), told) && st.measured_ok;
        };
        Put(walker, 0, reinterpret_cast<uint64_t>(img + kWalkerBodyVt));
        const bool rigid = another(0, "his walker itself: a PhysicsCharacterMoverRigidBody, which no stone takes for a walker") && st.walker_kind == 2;
        Put(walker, 0, reinterpret_cast<uint64_t>(img + kStoneVt));
        const bool other_kind = another(1, "his walker itself: of a kind not known here") && st.walker_kind == 3;
        Put(cap, 0x60, 0);
        bool no_walker = another(2, "his walker itself: none at the moment") && st.walker_kind == 5;
        Put(cap, 0x60, reinterpret_cast<uint64_t>(walker)), Put(walker, 0, reinterpret_cast<uint64_t>(img + kWalkerVt));
        for (int i = 0; i < 119; ++i) MeasureStones(other_sam[2]);
        no_walker = no_walker && st.walker_kind == 5;
        MeasureStones(other_sam[2]);
        const bool found_later = st.walker_kind == 1 && strstr(last_event(), "stones: Sam's walker, looked at again: a PhysicsCharacterMoverProxy that asks on layer 1F");
        Check(no_walker && found_later, "stones: where Sam had no walker when his body was measured, it is looked for again and told in the log when it is there");
        const LONG lines_w = g_events_written;
        for (int i = 0; i < 360; ++i) MeasureStones(other_sam[2]);
        const bool told_once = g_events_written == lines_w;
        const uint32_t other_word = 0x09;
        memcpy(walker + 0x50, &other_word, 4);
        for (int i = 0; i < 120; ++i) MeasureStones(other_sam[2]);
        const bool told_new = st.walker_word == 0x09 && strstr(last_event(), "stones: Sam's walker, looked at again: a PhysicsCharacterMoverProxy that asks on layer 09");
        memcpy(walker + 0x50, &walker_word, 4);
        Check(told_once && told_new, "stones: when the game gives Sam's walker another layer while he plays, the log tells it, once");
        Put(cap, 0x60, reinterpret_cast<uint64_t>(nowhere));
        const bool unreadable = another(3, "his walker itself: could not be read") && st.walker_kind == 4;
        Put(cap, 0x60, reinterpret_cast<uint64_t>(walker)), Put(walker, 0, reinterpret_cast<uint64_t>(img + kWalkerVt));
        g_capsule_of = sam_ent, MeasureStones(sam_ent);
        if (!(proxy && rigid && other_kind && no_walker && unreadable))
            printf("      (a proxy %d, a rigid body %d, another kind %d, none %d, not to be read %d)\n", proxy, rigid, other_kind, no_walker, unreadable);
        Check(proxy && rigid && other_kind && no_walker && unreadable && st.walker_kind == 1 && st.measured == sam_ent && st.measured_ok && st.layer == 9,
              "stones: Sam's walker is looked at through his capsule and told in the log next to the layer of its companion body, with the layer it asks on (1F here); a walker of the "
              "rigid-body kind, of another kind, none, or one that cannot be read is told as that, and nothing is switched off");
    }

    const bool was_frozen = g_echo.frozen, was_standing = g_feet.standing;
    const LONG was_off = g_echo.off, was_feet_dead = g_feet.dead;
    const LONG64 was_still = g_echo.stood_still, was_ring = g_echo.ring[0].qpc;
    const int was_mode = g_body.mode;
    const float was_mix = g_body.mix;
    const Blend was_live = g_body.live;
    const GroundNote was_note = g_feet.note[0];
    double was_at[3];
    memcpy(was_at, g_show.at, 24);
    bool seen_now = true;
    auto walk = [&] {
        SnClear(), g_sn_count = 1;
        SnPlace(img, 0, 1000.45, 2000, 10.05, 0.05, 2, 0);
        const int before = g_sn_searches;
        for (int i = 0; i < 12; ++i) {
            g_show.at[0] = 1000 + 0.025 * i, g_show.at[1] = 2000, g_show.at[2] = 10;
            g_echo.stood_still -= g_echo.freq / 60;
            StonesStep(sam_ent, seen_now);
        }
        return g_sn_searches - before;
    };
    g_echo.frozen = false, g_echo.off = 0, g_feet.dead = 0, g_feet.standing = true, g_body.mode = 1, g_body.mix = 0, g_body.live = {0, 0, 0}, g_feet.note[0].state = 0;
    const LONG kicks_step = st.kicks;
    const bool walks = walk() > 0 && st.kicks == kicks_step + 1 && g_sn_wake[0] >= 1 && g_sn_layer == 9;
    int gated = 0, gates = 0;
    auto shut = [&](auto open, auto close) { open(), ++gates, gated += walk() == 0, close(); };
    shut([] { g_echo.frozen = true; }, [] { g_echo.frozen = false; });
    shut([] { g_feet.dead = 1; }, [] { g_feet.dead = 0; });
    shut([] { g_feet.standing = false; }, [] { g_feet.standing = true; });
    shut([] { g_echo.ring[0].qpc = 777, g_feet.note[0].qpc = 777, g_feet.note[0].state = kFloating; }, [] { g_feet.note[0].state = 0; });
    shut([] { g_body.mode = 0; }, [] { g_body.mode = 1; });
    shut([] { g_echo.off = 1; }, [] { g_echo.off = 0; });
    shut([&] { seen_now = false; }, [&] { seen_now = true; });
    shut([&] { st.ready = false; }, [&] { st.ready = true; });
    const bool walks_again = walk() > 0;
    const uint32_t lay_in = g_sn_stone_layer;
    const LONG leg_pushes = st.leg_pushes;
    SnClear(), st.leg_moving = false, g_sn_count = 1, g_sn_stone_layer = 0x6A, SnPlace(img, 0, 1000.45, 2000, 10.05, 0.05, 2, 0);
    for (int i = 0; i < 12; ++i) {
        g_show.at[0] = 999.8 + 0.025 * i, g_show.at[1] = 2000, g_show.at[2] = 10;
        for (int l = 0; l < 2; ++l)
            for (int j = 0; j < 4; ++j) g_feet.leg_at[l][j][0] = 999.9 + 0.05 * i + (j == 3 ? 0.14 : 0), g_feet.leg_at[l][j][1] = 2000 + l, g_feet.leg_at[l][j][2] = j == 3 ? 10.03 : 10.9 - 0.4 * j;
        g_feet.leg_known = true, g_echo.stood_still -= g_echo.freq / 60, StonesStep(sam_ent, true);
    }
    g_feet.leg_known = false, g_sn_stone_layer = lay_in;
    Check(st.leg_pushes > leg_pushes && adds(1, push_bi), "stones: in the game's frame his legs push too, from where they are shown");
    SnClear(), g_sn_count = 0;
    LONG64 world_now = Clock();
    g_echo.frozen = true, StonesStep(sam_ent, true), g_echo.frozen = false;
    for (int i = 1; i <= 12; ++i) {
        g_show.at[0] = 1000 + 0.025 * i, g_show.at[1] = 2000 - 0.0125 * i, g_show.at[2] = 10;
        world_now += g_echo.freq / 60;
        g_echo.stood_still = Now() - world_now;
        StonesStep(sam_ent, true);
    }
    const double settled = 1 - pow(0.75, 11);
    const bool timed = fabs(st.speed[0] - 1.5 * settled) < 0.01 && fabs(st.speed[1] + 0.75 * settled) < 0.01 && st.speed[2] == 0;
    g_echo.frozen = was_frozen, g_echo.off = was_off, g_feet.dead = was_feet_dead, g_feet.standing = was_standing, g_echo.stood_still = was_still;
    g_echo.ring[0].qpc = was_ring, g_body.mode = was_mode, g_body.mix = was_mix, g_body.live = was_live, g_feet.note[0] = was_note, memcpy(g_show.at, was_at, 24);
    g_capsule_of = nullptr, g_capsule = nullptr;
    Check(walks && gated == gates && gates == 8 && walks_again,
          "stones: only while he is shown walking, the world's time goes on (not in a pause) and nothing is switched off (also after a fault of his feet)");
    Check(timed, "stones: his speed is his steps over the world's own frame time");
    Check(!g_sn_unlocked && !t_in_search, "stones: the game's own code is only entered marked as such, so a fault in there ends the game and no lock of it stays held");

    auto loose = [&](int i, double x, double y, double z, double half, uint8_t motion) {
        SnPlace(img, i, x, y, z, half, motion, 0);
        Put(g_sn[i].inst, 0x40, 0), Put(g_sn[i].inst, 0x48, reinterpret_cast<uint64_t>(g_sn[i].ent));
        memcpy(g_sn[i].inst + 0x50, &loose_layer, 4);
    };
    st.layer = 8, st.radius = 0.3f, st.height = 1.8f, st.strength = 1000, st.speed[1] = 0;
    auto walk_in = [&] {
        SnClear();
        for (int i = 0; i < 12; ++i) at(1000 + 0.025 * i);
        return g_sn_added;
    };
    g_sn_count = 1, loose(0, 1000.45, 2000, 10.1, 0.1, 2);
    const LONG pushed = st.loose_pushed;
    const bool pushes = walk_in() > 0 && g_sn_adds[0].id == 1 && g_sn_adds[0].bi == push_bi && g_sn_adds[0].v[0] > 0 && g_sn_adds[0].v[0] <= 3 && g_sn_adds[0].v[2] == 0 && !g_sn_wake[0] &&
                        st.loose_pushed == pushed + g_sn_added;
    loose(0, 1000.45, 2000, 10.1, 0.1, 1);
    const bool held = !walk_in();
    loose(0, 1000.45, 2000, 10.1, 0.1, 2), Put(g_sn[0].ent, 0, reinterpret_cast<uint64_t>(img + kRideVtables[1]));
    const bool not_cars = !walk_in();
    Put(g_sn[0].ent, 0, 0), Put(g_sn[0].ent, 0x80, reinterpret_cast<uint64_t>(g_echo.sam_entity));
    const bool not_worn = !g_echo.sam_entity || !walk_in();
    Put(g_sn[0].ent, 0x80, 0), g_capsule_of = g_sn[0].ent, g_capsule = g_sn[0].recipe;
    const bool not_people = !walk_in();
    g_capsule_of = nullptr, g_capsule = nullptr;
    loose(0, 1000.45, 2000, 9.9, 0.1, 2);
    const bool stands_on = !walk_in();
    Check(pushes, "loose things: a small rock or a package is pushed along by his feet, as by Sam's");
    Check(held && not_cars && not_worn && not_people && stands_on, "loose things: not what is fixed, a vehicle, what Sam wears, somebody alive, or what he stands on");
    {
        loose(0, 1000.45, 2000, 10.1, 0.1, 2);
        memcpy(g_sn[0].inst + 0x50, &cargo_layer, 4);
        const LONG loose_seen = st.loose_seen, moving_c = st.wide_moving, seen_c = st.seen;
        Check(!walk_in() && st.loose_seen == loose_seen && st.seen == seen_c && st.wide_moving > moving_c,
              "loose things: what Sam's own body does not meet (cargo, in its own layer) is left alone as before: the search on every layer takes stones only");
        memcpy(g_sn_odd + 0x50, &odd_layer, 4);
        const LONG wide_c = st.wide_handed, searches_c = st.searches, unread_c = st.unread;
        Put(g_sn_odd, 0x40, 0x1000), g_sn_odd_on = true;
        const bool low = !walk_in();
        Put(g_sn_odd, 0x40, 0xFFFF800000000000ull);
        const bool high_up = !walk_in();
        g_sn_odd_on = false;
        Check(low && high_up && st.wide_handed - wide_c == 4 * (st.searches - searches_c) && st.unread == unread_c,
              "stones: a body whose +40 holds no address is handed to the search on every layer and is not read there");
    }

    auto drive = [&](int steps) {
        SnClear(), st.rolling = false;
        for (int i = 0; i < steps; ++i) {
            const Hull h = {{1000 + 0.2 * i, 2000, 1002 + 0.2 * i, 2000}, 0.5};
            StonesAtRide(h, 10, dt);
        }
        return g_sn_added;
    };
    g_sn_count = 3, loose(0, 1004, 2000.2, 10.1, 0.1, 2), loose(1, 1004, 2000, 12, 0.1, 2), SnPlace(img, 2, 1004, 1999.8, 10.1, 0.05, 2, 0);
    const LONG ride_kicks = st.ride_kicks;
    const bool hits = drive(12) > 0 && g_sn_layer == kVehicleLayer && adds(1, push_bi) > 0 && !adds(2, push_bi) && g_sn_wake[2] > 0 && adds(3, push_bi) > 0 && st.ride_kicks > ride_kicks;
    bool sane = true, hops = false;
    for (int i = 0; i < g_sn_added && i < 256; ++i)
        if (g_sn_adds[i].bi == push_bi) sane = sane && hypot(g_sn_adds[i].v[0], g_sn_adds[i].v[1]) < kVehicleHit + 0.01, hops = hops || g_sn_adds[i].v[2] > 0;
    Check(hits && sane && hops, "loose things: his vehicle pushes what lies in its way, kicks the stones, and leaves what is above it alone");
    {
        g_sn_stone_layer = 0x6A, g_sn_count = 4, SnPlace(img, 3, 1004, 1999.6, 10.1, 0.05, 2, 0);
        const LONG only_r = st.wide_only;
        st.sam_kicked[0x6A] = 1;
        Check(drive(12) > 0 && !g_sn_wake[3] && !adds(4, push_bi) && !adds(4, kick_bi) && st.wide_only > only_r,
              "loose things: a stone his vehicle's own layer does not meet is seen under it and left alone");
        st.sam_kicked[0x6A] = 0, g_sn_stone_layer = 0x6C, g_sn_count = 3;
    }
    {
        g_sn_count = 1, loose(0, 1004, 2000.2, 10.1, 0.1, 2);
        memcpy(g_sn[0].inst + 0x50, &cargo_layer, 4);
        const LONG ride_pushed = st.ride_pushed, ride_seen = st.ride_seen, ride_handed = st.ride_handed;
        const int given = drive(12);
        bool as_loose = given > 0;
        for (int i = 0; i < g_sn_added && i < 256; ++i)
            as_loose = as_loose && g_sn_adds[i].id == 1 && g_sn_adds[i].bi == push_bi && hypot(g_sn_adds[i].v[0], g_sn_adds[i].v[1]) < kVehicleHit + 0.01 && g_sn_adds[i].v[0] > 0 && g_sn_adds[i].v[2] > 0;
        if (!(as_loose && st.ride_handed > ride_handed))
            printf("      (pushes %d, seen under what he rides %ld, bodies handed to the search on 53: %ld)\n", given, st.ride_seen - ride_seen, st.ride_handed - ride_handed);
        Check(as_loose && st.ride_pushed == ride_pushed + given && st.ride_seen > ride_seen && st.ride_handed > ride_handed && !g_sn_wake[0],
              "loose things: cargo on the ground lies in its own layer (69), which a vehicle's layer really meets: the search under what he rides is handed it, and his vehicle pushes it "
              "away like any loose thing, at most 8 m/s in one go, with a small hop");
        g_sn_count = 3;
    }
    const int asked_before = g_sn_searches;
    SnClear(), st.rolling = false;
    for (int i = 0; i < 5; ++i) StonesAtRide(Hull{{1000, 2000, 1002, 2000}, 0.5}, 10, dt);
    Check(g_sn_searches == asked_before && !g_sn_added, "loose things: a vehicle that stands does nothing");
    StonesAtRide(Hull{{1003, 2000, 1005, 2000}, 0.5}, 10, dt);
    SnClear(), StonesAtRide(Hull{{1033, 2000, 1035, 2000}, 0.5}, 10, dt);
    Check(st.ride_speed[0] == 0 && !g_sn_added, "loose things: set to another place, it hits nothing on the way");

    Check(!g_sn_no_row, "stones: every search here asked on a layer whose real row the pretend game was given (8, 9 and 53; 0 meets every layer)");
    {
        Put(g_sn_odd, 0x40, reinterpret_cast<uint64_t>(nowhere)), g_sn_odd_on = true;
        g_sn_count = 1, g_sn_stone_layer = 0x6C, SnPlace(img, 0, 1000.45, 2000, 10.05, 0.05, 2, 0);
        const LONG unread_u = st.unread, searches_u = st.searches, kicks_u = st.kicks;
        walk_on(12);
        g_sn_odd_on = false;
        g_sn_logged = 0, g_log_now = SnHear, LogStones(), g_log_now = log_was;
        char want_u[120];
        _snprintf_s(want_u, _TRUNCATE, "bodies passed over because their +40 points where nothing can be read: %ld |", st.unread);
        Check(st.searches - searches_u == 11 && st.unread - unread_u == 11 && st.kicks == kicks_u + 1 && strstr(g_sn_log[2], want_u) && !t_in_search,
              "stones: a body whose +40 holds an address with nothing behind it is passed over and counted in the log; the fault stays where it happened, the search goes on (the stone "
              "beside it is still kicked) and nothing is switched off");
    }

    for (int i = 0; i < kStood; ++i) PutBack(img + stood_in[i], keep[i], 14);
    Put(img + kPhysics, 0, had_world), Put(img + kStimuli, 0, had_ai), Put(img + kLayerTable, 0, had_table);
    st = kept;
    const uint32_t flips[] = {kStoneWake + 3, kStoneBody + 3, kAddSpeed + 3, kStoneDust + 3, kSphereSearch + 3, kStoneKick + 3, kStoneTouch + 5, 0x1E998D5, 0x1E998F7,
                              0x1E99940, 0x1E99974, 0x1E9998F, 0x1E999B4, 0x2440AF2, 0x1E9C23F, kNoise + 1, 0x1E99A0E, 0x1E9987A, 0x1E99A7C, 0x1E99D9E,
                              0x1E99DBE, 0x1E9B613, 0x1E9B64C, 0x247E786, 0x2482EBB, 0x247EB43, 0x247EC02, 0x3460FA1, 0x34613AD, 0x3460EC9, 0x3461301,
                              0x34610E5, kStoneVt + 1, kStoneLitVt + 1, 0x2440833, 0x244087F, 0x2436951, 0x2436995, 0x2440B1F,
                              0x24407FD, 0x245653A, 0x2456588, 0x244B842, 0x244B937, 0x244B96D, 0x244B987, 0x2456826,
                              0x2436943, 0x2FCF35, 0x2FD193, 0x2FD207, 0x247BBC3, 0x247BBDD, 0x247D751, 0x2483055, 0x24810F5, kWalkerVt + 1, kWalkerBodyVt + 1};
    bool off = true;
    for (uint32_t a : flips) {
        DWORD old;
        VirtualProtect(img + a, 1, PAGE_EXECUTE_READWRITE, &old);
        img[a] ^= 1;
        off = off && PrepareStones() && !st.ready;
        img[a] ^= 1;
        VirtualProtect(img + a, 1, old, &old);
    }
    const LONG searches_now = st.searches;
    StonesStep(g_sn_world, true);
    off = off && st.searches == searches_now;
    Check(off && PrepareStones() && st.ready, "stones: any byte of the game that differs from what was read, and the stones are left as the game has them");
}
