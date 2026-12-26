#pragma once

namespace ds2coop {

constexpr uint32_t kTypeGrass = 0x42E1D90, kTypeSoftShadow = 0x4201BD0, kTypeStencil = 0x41E0660;
constexpr uint32_t kReadCurve = 0x2706C60;
constexpr int kGrassBytes = 0xC0;
constexpr int kMissing = 48;

#pragma warning(push)
#pragma warning(disable : 4324)
struct Wear {
    alignas(16) BYTE grass[kGrassBytes] = {};
    alignas(16) BYTE ride_grass[kGrassBytes] = {};
    int rides_bend = 0;
    BYTE* grass_from = nullptr;
    double at[3] = {}, speed = 0;
    LONG64 last = 0;
    bool checked = false;
    int values = 0, added = 0;
    volatile LONG dead = 0;
};
#pragma warning(pop)
inline Wear g_wear;

inline bool GoodWorn(const BYTE* from, int bytes, bool number) {
    for (int i = 0; i < bytes; i += number ? 4 : 1)
        if (number ? !Finite(Rd<float>(from, i)) : from[i] > 1) return false;
    return true;
}
inline void KeepWear() {
    const Look& l = g_want.look;
    BYTE* his = ModelControl(g_body.entity, 0x7D0);
    if (!l.known || !his || !g_want.table || g_want.table != Rd<BYTE*>(his, 0x2E18) || l.type != his[0x50]) return;
    const BYTE* from = l.worn;
    for (const auto& f : kWorn) {
        if (memcmp(his + f.at, from, f.bytes) && GoodWorn(from, f.bytes, f.number)) memcpy(his + f.at, from, f.bytes), ++g_wear.values;
        from += f.bytes;
    }
}
inline void AddPart(BYTE* part, uint32_t type, const char* name, BYTE* to = nullptr) {
    if (!to) to = static_cast<BYTE*>(g_body.entity);
    Event("body: he gets the %s", name);
    Call<void>(kAddPart, to, part);
    if (FindComponent(to, type)) ++g_wear.added;
    else Event("body: the %s did not appear", name);
}
inline void CompleteBody(BYTE* sam) {
    auto recipe = [](BYTE* e, uint32_t type) {
        BYTE* part = static_cast<BYTE*>(FindComponent(e, type));
        return part ? Rd<BYTE*>(part, 0x30) : nullptr;
    };
    uint32_t missing[kMissing];
    int n = 0;
    BYTE** mine = Rd<BYTE**>(sam, 0xA8);
    for (int i = 0; mine && i < Rd<int>(sam, 0xA0) && i < 256; ++i) {
        const uint32_t kind = mine[i] ? static_cast<uint32_t>(Rd<BYTE*>(mine[i], 0) - g_echo.base) : 0;
        bool known = !kind || kind == kEffectVtable || kind == kLampVtable;
        BYTE** his = Rd<BYTE**>(g_body.entity, 0xA8);
        for (int k = 0; his && k < Rd<int>(g_body.entity, 0xA0) && k < 256 && !known; ++k) known = his[k] && Rd<BYTE*>(his[k], 0) == g_echo.base + kind;
        for (int k = 0; k < n && !known; ++k) known = missing[k] == kind;
        if (!known && n < kMissing) missing[n++] = kind;
    }
    for (int i = 0; i < n; i += 12) {
        char line[160];
        size_t used = 0;
        for (int k = i; k < n && k < i + 12; ++k) used += static_cast<size_t>(sprintf_s(line + used, sizeof(line) - used, " %X", missing[k]));
        Event("body: parts only I have:%s", line);
    }
    if (BYTE* r = recipe(sam, kTypeSoftShadow); r && !FindComponent(g_body.entity, kTypeSoftShadow)) AddPart(r, kTypeSoftShadow, "soft shadow");
    if (BYTE* r = recipe(sam, kTypeStencil); r && !FindComponent(g_body.entity, kTypeStencil)) AddPart(r, kTypeStencil, "drawing mask");
    BYTE* grass = recipe(sam, kTypeGrass);
    if (!grass || !grass[0x20] || FindComponent(g_body.entity, kTypeGrass)) return;
    if (g_wear.grass_from != grass) {
        if ((Rd<int>(g_wear.grass, 8) & kUserBits) > kManyUsers) return;
        if (g_wear.grass_from) Call<void>(kRelease, g_wear.grass_from);
        Hold(grass), g_wear.grass_from = grass;
        memcpy(g_wear.grass, grass, kGrassBytes);
        const int many = (Rd<int>(grass, 8) & ~kUserBits) | kManyUsers;
        memcpy(g_wear.grass + 8, &many, 4), memset(g_wear.grass + 0xA8, 0, 8);
    }
    AddPart(g_wear.grass, kTypeGrass, "grass bending");
}
inline void BendGrass() {
    Wear& w = g_wear;
    const LONG64 now = Clock();
    const double dt = w.last ? static_cast<double>(now - w.last) / static_cast<double>(g_echo.freq) : 0;
    const double* at = reinterpret_cast<const double*>(g_body.spot);
    double far2 = 0;
    for (int i = 0; i < 3; ++i) far2 += (at[i] - w.at[i]) * (at[i] - w.at[i]);
    const double speed = dt > 0 && dt < 0.5 ? sqrt(far2) / dt : 0;
    if (speed < 15) w.speed += (speed - w.speed) * (dt / (dt + 0.1));
    memcpy(w.at, at, 24), w.last = now;
    const BYTE* curve = w.grass_from ? Rd<const BYTE*>(w.grass_from, 0xA8) : nullptr;
    if (!curve) return;
    const float radius = reinterpret_cast<float (*)(const BYTE*, float)>(g_echo.base + kReadCurve)(curve + 0x20, static_cast<float>(w.speed));
    if (Finite(radius) && radius >= 0 && radius < 5) memcpy(w.grass + 0xA0, &radius, 4);
}
inline void BendForRide() {
    Wear& w = g_wear;
    BYTE* const ride = HisRideEntity();
    if (!ride || !w.grass_from || FindComponent(ride, kTypeGrass)) return;
    const Piece* q = nullptr;
    for (const Piece& p : g_items.piece)
        if (p.used && p.entity == ride) q = &p;
    if (!q) return;
    const float wide = (q->size[2] - q->size[0]) / 2, along = (q->size[3] - q->size[1]) / 2, mid[2] = {(q->size[0] + q->size[2]) / 2, (q->size[1] + q->size[3]) / 2};
    if (!(wide > 0.1f && wide < 4 && along > 0.1f && along < 6) || !Finite(mid[0]) || !Finite(mid[1])) return;
    const float reach = along > 1 ? along - 1 : 0, radius = wide + 1, from[3] = {mid[0], mid[1] - reach, 0.8f}, to[3] = {mid[0], mid[1] + reach, 0.8f};
    if ((Rd<int>(w.ride_grass, 8) & kUserBits) <= kManyUsers) memcpy(w.ride_grass, w.grass, kGrassBytes);
    memcpy(w.ride_grass + 0x80, from, 12), memcpy(w.ride_grass + 0x90, to, 12), memcpy(w.ride_grass + 0xA0, &radius, 4);
    AddPart(w.ride_grass, kTypeGrass, "grass bending of what he rides", ride);
    ++w.rides_bend;
}
inline int RidesThatBend() { return g_wear.rides_bend; }
inline void PlayWear(BYTE* sam, bool whole) {
    if (!whole) return void(g_wear.checked = false);
    KeepWear();
    if (!g_wear.checked) g_wear.checked = true, CompleteBody(sam);
    BendGrass();
    BendForRide();
}

constexpr uint32_t kWetPrintVtable = 0x3233A80;
constexpr int kPrints = 10, kPrintSlot = 0x70, kPrintSlots = 0x6218;
constexpr float kPrintLife = 30;
constexpr double kPrintsASecond = 6, kPrintsAtOnce = 4;
struct WetPrints {
    BYTE* seen[kPrints] = {};
    bool primed = false, checked = false;
    uint32_t seq = 0, played = 0;
    float age = 0;
    BYTE kind = 0, first = 0;
    volatile LONG made = 0, failed = 0, dead = 0;
    LONG odd = 0, capped = 0;
    double budget = 0;
    LONG64 last = 0;
};
inline WetPrints g_wet;
inline bool WetPrintsKnown() {
    struct Known { uint32_t at; BYTE n, bytes[9]; };
    const Known known[] = {
        {0xE5B16E, 7, {0x48, 0x8B, 0x88, 0x98, 0x00, 0x00, 0x00}},
        {0xE5B1FB, 7, {0x48, 0x81, 0xC6, 0x18, 0x62, 0x00, 0x00}},
        {0xE5B2F0, 4, {0xC6, 0x46, 0x68, 0x01}},
        {0xE5B33D, 7, {0x4D, 0x89, 0xBE, 0x30, 0x03, 0x00, 0x00}},
        {0xE5B34E, 8, {0xC4, 0xC1, 0x7C, 0x11, 0x86, 0x50, 0x03, 0x00}},
        {0xE5B365, 9, {0xC4, 0x41, 0x7A, 0x11, 0x86, 0x94, 0x03, 0x00, 0x00}},
        {0xE5B36E, 7, {0x45, 0x88, 0xAE, 0x92, 0x03, 0x00, 0x00}},
        {0xE5B378, 7, {0x45, 0x88, 0xA6, 0x93, 0x03, 0x00, 0x00}},
        {0xDCCE2A, 7, {0x48, 0x8B, 0xB3, 0x30, 0x03, 0x00, 0x00}},
        {0xDCCFA6, 7, {0x48, 0x8D, 0x93, 0x50, 0x03, 0x00, 0x00}},
    };
    for (const Known& k : known)
        if (memcmp(g_echo.base + k.at, k.bytes, k.n)) return false;
    return true;
}
inline BYTE* SamsValues(BYTE* sam) {
    BYTE* v = sam ? Rd<BYTE*>(sam, 0x56C8) : nullptr;
    return v && Rd<BYTE*>(v, 0) == g_echo.base + kParamVtable ? v : nullptr;
}
inline void NoteWetPrint(BYTE* sam, Frame* f) {
    WetPrints& w = g_wet;
    if (!w.checked) {
        w.checked = true;
        if (!WetPrintsKnown()) w.dead = 1, Event("wet footprints: the game's bytes differ, his stay off");
    }
    Guarded(&w.dead, "wet footprints", [&] {
        const BYTE* v = SamsValues(sam);
        if (!v) return;
        for (int i = 0; i < kPrints; ++i) {
            BYTE* const link = Rd<BYTE*>(v, kPrintSlots + i * kPrintSlot);
            if (link && link != w.seen[i] && w.primed && v[kPrintSlots + i * kPrintSlot + 0x68]) {
                const BYTE* print = link - 0x20;
                if (Rd<BYTE*>(print, 0) == g_echo.base + kWetPrintVtable) w.age = Rd<float>(print, 0x394), w.kind = print[0x392], w.first = print[0x393], ++w.seq;
            }
            w.seen[i] = link;
        }
        w.primed = true;
    });
    f->wet_seq = w.seq, f->wet_age = w.age, f->wet_kind = w.kind, f->wet_first = w.first;
}
inline void MakeWetPrint(BYTE* body, BYTE* recipe, const Frame* now) {
    BYTE* base = g_echo.base;
    alignas(16) BYTE id[16], place[0x40];
    Call<void*>(kNewGuid, static_cast<void*>(id));
    memcpy(place, body + 0xE8, 0x40);
    BYTE* e = Call<BYTE*>(kCreateEntity, recipe, static_cast<const void*>(place), static_cast<const void*>(id));
    if (!e) return void(InterlockedIncrement(&g_wet.failed));
    BYTE* const whose = body + 0x20;
    memcpy(e + 0x350, place, 0x40), memcpy(e + 0x330, &whose, 8);
    Call<void>(kLinkRef, e + 0x330);
    memcpy(e + 0x394, &now->wet_age, 4), e[0x392] = now->wet_kind, e[0x393] = now->wet_first;
    reinterpret_cast<void (*)(void*, void*, uint8_t, uint8_t, uint8_t)>(base + kInitEntity)(e, nullptr, 0, 2, 0xFF);
    reinterpret_cast<uint8_t (*)(void*, void*, uint32_t)>(base + kAddEntity)(nullptr, e, 0);
    InterlockedIncrement(&g_wet.made);
}
inline void WetPrintFor(const Frame* now) {
    WetPrints& w = g_wet;
    if (!now || now->wet_seq == w.played) return;
    const bool next = now->wet_seq > w.played && now->wet_seq - w.played <= 4;
    w.played = now->wet_seq;
    BYTE* body = g_body.entity;
    if (!next || !body || g_body.leaving) return;
    if (!(now->wet_age >= 0 && now->wet_age <= kPrintLife) || now->wet_first > 1) return void(++w.odd);
    const LONG64 at = Clock();
    const double gained = w.last && at >= w.last ? static_cast<double>(at - w.last) * kPrintsASecond / static_cast<double>(g_echo.freq) : kPrintsAtOnce;
    w.budget = w.budget + gained > kPrintsAtOnce ? kPrintsAtOnce : w.budget + gained;
    w.last = at;
    if (w.budget < 1) return void(++w.capped);
    w.budget -= 1;
    Guarded(&w.dead, "wet footprints", [&] {
        const BYTE* v = SamsValues(LocalPlayerEntity());
        const BYTE* values_recipe = v ? Rd<BYTE*>(v, 0x30) : nullptr;
        BYTE* recipe = values_recipe ? Rd<BYTE*>(values_recipe, 0x98) : nullptr;
        if (recipe) MakeWetPrint(body, recipe, now);
    });
}

}
