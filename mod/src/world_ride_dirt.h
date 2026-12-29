#pragma once

namespace ds2coop {

constexpr uint32_t kDirtBall = 0x121700;
constexpr uint32_t kDirtAllOver = 0x1224F0;
constexpr uint32_t kDirtWash = 0x121120;
constexpr uint32_t kDirtColour[5] = {0x6285BA0, 0x6285B90, 0x6285C50, 0x6285C50, 0x6285BB0};
constexpr float kDirtSeen = 0.02f, kDirtLeast = 0.00098f;
constexpr double kDirtEvery = 0.25;
constexpr int kDirtTries = 3;

struct RideDab {
    float one[4], two[4], none[4];
    int takes;
    float zero;
};
static_assert(offsetof(RideDab, two) == 0x10 && offsetof(RideDab, takes) == 0x30 && offsetof(RideDab, zero) == 0x34, "as the game reads it");
struct RideCoat {
    const BYTE* on;
    int id, tries;
    float now[5];
};
struct RideDirt {
    bool on = false;
    LONG64 looked = 0;
    RideCoat coat[kPieces] = {};
    int given = 0, refused = 0, waited = 0, unknown = 0, strokes = 0, washed = 0;
    float most = 0;
    volatile LONG dead = 0;
};
inline RideDirt g_ride_dirt;

inline float DirtLow(const BYTE* v) {
    const BYTE *const recipe = RecipeOf(v), *const parts = recipe ? Rd<const BYTE*>(recipe, 0xB8) : nullptr, *const wheel = parts ? Rd<const BYTE*>(parts, 0x30) : nullptr;
    const float low = wheel ? Rd<float>(wheel, 0) * 2 + 0.15f : 0;
    return Finite(low) && low > 0 && low < 10 ? low : 0;
}
inline Id DirtRecipe(const BYTE* v) {
    const BYTE* const part = Rd<const BYTE*>(v, 0xED8);
    BYTE* const recipe = part ? Rd<BYTE*>(part, 0x30) : nullptr;
    return recipe ? Name(recipe) : Id{};
}
inline void RideTellsDirt(RideMine* m, const BYTE* v, LONG64 now) {
    if (m->looked && now >= m->looked && now - m->looked < g_echo.freq / 2) return;
    m->looked = now;
    RideRow r = m->row;
    ReadRide(v, &r);
    for (float& w : r.wear) w = floorf(w * 50 + 0.5f) / 50;
    RideAges(m, r);
    m->row.low = DirtLow(v), m->row.paint = DirtRecipe(v);
}

inline BYTE* DirtPartFor(const RideRow& r) {
    const BYTE* const m = Global(kRideManager);
    for (int i = 0, count = m ? Rd<int>(m, 0x7950) : 0; i < count && i < 114; ++i) {
        const BYTE* const v = Rd<const BYTE*>(m, 0x30 + static_cast<size_t>(i) * 0x110 + 0xA0);
        if (!v || Rd<int>(v, 0x490) != r.type || Rd<uint64_t>(v, 0x98) >> 29 & 1) continue;
        const BYTE* const part = Rd<const BYTE*>(v, 0xED8);
        BYTE* const recipe = part ? Rd<BYTE*>(part, 0x30) : nullptr;
        if (recipe && IdOf(recipe) == r.paint) return Name(recipe), recipe;
    }
    BYTE* const recipe = Find(r.paint, Kind::Any);
    if (!recipe) return nullptr;
    for (int i = 0, count = m ? Rd<int>(m, 0x7950) : 0; i < count && i < 114; ++i) {
        const BYTE* const v = Rd<const BYTE*>(m, 0x30 + static_cast<size_t>(i) * 0x110 + 0xA0);
        const BYTE* const part = v ? Rd<const BYTE*>(v, 0xED8) : nullptr;
        const BYTE* const other = part ? Rd<const BYTE*>(part, 0x30) : nullptr;
        if (other && Rd<const BYTE*>(other, 0) == Rd<const BYTE*>(recipe, 0)) return recipe;
    }
    return nullptr;
}
inline void DirtStroke(BYTE* part, const BYTE* e, const RideRow& r, int which, float more) {
    const float* const colour = reinterpret_cast<const float*>(g_echo.base + kDirtColour[which]);
    alignas(16) RideDab dab = {};
    float* const to = which == 1 || which == 4 ? dab.one : dab.two;
    for (int i = 0; i < 4; ++i) {
        to[i] = colour[i] * (which ? more + kDirtLeast : 1);
        if (!Finite(to[i]) || fabsf(to[i]) > 100) return;
    }
    alignas(16) float up[4] = {};
    alignas(16) double middle[4] = {};
    memcpy(up, e + 0x118, 12), memcpy(middle, e + 0xE8, 24);
    const float ball = which ? r.low : r.wear[0] > r.low ? r.wear[0] : r.low;
    const bool over = which == 2 || which == 4 || (!which && r.wear[0] >= (r.type == 1 ? 3.0f : 1.0f));
    if (over) Call<void>(kDirtAllOver, part, &dab);
    else if (ball > 0) Call<void>(kDirtBall, part, which ? 1 : 0, static_cast<const void*>(middle), static_cast<const void*>(up), ball, static_cast<const void*>(&dab), static_cast<const void*>(nullptr));
    else return;
    ++g_ride_dirt.strokes;
}
inline void DirtOn(RideDirt& d, RideCoat& c, const Piece& q, const RideRow& r) {
    if (c.on != q.entity || c.id != q.id) c = {q.entity, q.id, 0, {}};
    bool dirty = false, less = false;
    for (int i = 0; i < 5; ++i) dirty = dirty || r.wear[i] - c.now[i] >= kDirtSeen, less = less || c.now[i] - r.wear[i] >= kWearSeen;
    if (!dirty && !less) return;
    BYTE* const part = PaintOf(q.entity);
    if (!part) {
        if (c.tries >= kDirtTries || None(r.paint)) return;
        BYTE* const recipe = DirtPartFor(r);
        if (!recipe) return void(++d.unknown);
        if (!d.given) Event("dirt: the vehicle he drives gets the part for it");
        ++c.tries;
        Call<void>(kAddPart, q.entity, recipe);
        ++(PaintOf(q.entity) ? d.given : d.refused);
        return;
    }
    if (!PaintReady(part)) return void(++d.waited);
    if (less) {
        if (Call<bool>(kDirtWash, part)) memset(c.now, 0, sizeof(c.now)), ++d.washed;
        return;
    }
    for (int i = 0; i < 5; ++i) {
        const float more = r.wear[i] - c.now[i];
        if (more < kDirtSeen) continue;
        DirtStroke(part, q.entity, r, i, more), c.now[i] = r.wear[i];
        if (r.wear[i] > d.most) d.most = r.wear[i];
    }
}
inline void PlayRideDirt() {
    RideDirt& d = g_ride_dirt;
    const LONG64 now = Clock();
    if (!d.on || !g_two_pcs || (now >= d.looked && static_cast<double>(now - d.looked) < kDirtEvery * static_cast<double>(g_echo.freq))) return;
    d.looked = now;
    for (int i = 0; i < kPieces; ++i) {
        const Piece& q = g_items.piece[i];
        if (!q.used || !q.ride || !q.shown || !q.set || q.failed || !PieceAlive(q)) continue;
        for (const RideRow& r : g_his_rides.row)
            if (r.number && r.how == kRideDriven && r.piece == q.id) {
                if (!None(r.paint)) StillUsed(r.paint);
                DirtOn(d, d.coat[i], q, r);
                break;
            }
    }
}
inline void PrepareRideDirt() {
    static const struct { uint32_t at; BYTE n, bytes[16]; } known[] = {
        {kDirtBall, 16, {0x4C, 0x8B, 0xDC, 0x55, 0x57, 0x41, 0x56, 0x48, 0x81, 0xEC, 0x70, 0x05, 0x00, 0x00, 0x48, 0x8B}},
        {kDirtAllOver, 9, {0x40, 0x55, 0x57, 0x48, 0x81, 0xEC, 0x38, 0x04, 0x00}},
        {kDirtWash, 10, {0x40, 0x57, 0x48, 0x83, 0xEC, 0x20, 0x80, 0x79, 0x53, 0x00}},
        {0x1F34FF0, 4, {0x83, 0x79, 0x74, 0x03}},
        {0x1F37EE5, 4, {0x48, 0x89, 0x43, 0x18}},
        {0x1F37610, 2, {0xA8, 0x01}},
    };
    bool same = g_rides.on;
    for (const auto& k : known) same = same && !memcmp(g_echo.base + k.at, k.bytes, k.n);
    g_ride_dirt.on = same;
}
inline void LogRideDirt() {
    const RideDirt& d = g_ride_dirt;
    if (!g_log_now || !g_two_pcs) return;
    float mine = 0;
    for (const RideMine& m : g_my_rides.ride)
        if (m.row.number && m.row.how == kRideDriven)
            for (float w : m.row.wear) mine = w > mine ? w : mine;
    g_log_now("  dirt while driving: %s | the one I drive %.2f | on his: part given %d times, did not take %d, recipe not here %d, not ready %d, strokes %d, washed %d, most %.2f",
              !d.on ? "OFF (the game's code differs)" : d.dead ? "OFF AFTER A FAULT" : "on", mine, d.given, d.refused, d.unknown, d.waited, d.strokes, d.washed, d.most);
}

}
