#pragma once

namespace ds2coop {

constexpr uint32_t kStampVtable = 0x3396DD0, kStampStart = 0x1DD9FA0;
constexpr uint32_t kPressVtable = 0x3158B78, kPressStart = 0x453CB0;
constexpr uint32_t kStampResVtable = 0x33973E0;
constexpr uint32_t kStampEffectVtable = 0x33F57F8;
constexpr uint32_t kTargetsVtable = 0x341DE48;
constexpr uint32_t kModelPartVtable = 0x3128830;
constexpr uint32_t kArtModelVtable = 0x313D5B0;
constexpr uint32_t kCoverSettingVtable = 0x313CC18;
constexpr uint32_t kTargetSnow = 1, kTargetTar = 64;
constexpr int kOwners = 6, kSeenParts = 2048, kCensusEvery = 600;

struct PartTally {
    int looks = 0, parts = 0, snow = 0, tar = 0, odd = 0;
    uint32_t flags = 0;
};
struct Snow {
    volatile LONG dead = 0, parts_dead = 0;
    uint64_t original[2] = {};
    volatile LONG64 n[2][3] = {};
    volatile LONG64 snow[3] = {}, tar[3] = {};
    volatile LONG flags = 0, unread = 0;
    volatile LONG lock = 0;
    uint32_t owner_type[kOwners] = {};
    LONG64 owner_n[kOwners] = {};
    LONG more_owners = 0;
    int frames = 0, censuses = 0, same_look = -1;
    PartTally all, sam;
    BYTE* seen[kSeenParts] = {};
};
inline Snow g_snow;

inline bool SnowKnown() {
    const BYTE* const b = g_echo.base;
    static const struct {
        uint32_t at;
        BYTE bytes[10];
        size_t n;
    } spots[] = {
        {kStampStart, {0x48, 0x89, 0x5C, 0x24, 0x08, 0x48, 0x89, 0x6C, 0x24, 0x10}, 10},
        {0x1DD9FB4, {0x48, 0x8B, 0x41, 0x38}, 4},
        {0x1DD9FBB, {0x48, 0x8B, 0x59, 0x40}, 4},
        {kPressStart, {0x48, 0x89, 0x5C, 0x24, 0x08, 0x48, 0x89, 0x6C, 0x24, 0x10}, 10},
        {0x453CD5, {0x48, 0x8B, 0x43, 0x38}, 4},
        {0x453CD9, {0x48, 0x8B, 0x7B, 0x40}, 4},
    };
    for (const auto& s : spots)
        if (memcmp(b + s.at, s.bytes, s.n)) return false;
    return Rd<const BYTE*>(b, kStampVtable + 0x28) == b + kStampStart && Rd<const BYTE*>(b, kPressVtable + 0x28) == b + kPressStart;
}
inline void CheckSnow() {
    if (!SnowKnown()) InterlockedExchange(&g_snow.dead, 1), Event("snow: the game's bytes differ, the stamps are not counted");
}

inline int WhoIs(const BYTE* owner) {
    for (int who = 0; who < 2; ++who) {
        const BYTE* const e = who ? g_body.entity : static_cast<const BYTE*>(g_echo.sam_entity);
        if (!e) continue;
        if (owner == e) return who;
        const int n = Rd<int>(e, 0xA0);
        BYTE* const* const c = Rd<BYTE* const*>(e, 0xA8);
        for (int i = 0; c && i < n && i < 256; ++i)
            if (c[i] == owner) return who;
    }
    return 2;
}
inline uint32_t StampTargets(const BYTE* self) {
    const BYTE* const b = g_echo.base;
    const BYTE* const r = Rd<const BYTE*>(self, 0x38);
    const BYTE* const e = r && Rd<const BYTE*>(r, 0) == b + kStampResVtable ? Rd<const BYTE*>(r, 0x38) : nullptr;
    const BYTE* const t = e && Rd<const BYTE*>(e, 0) == b + kStampEffectVtable ? Rd<const BYTE*>(e, 0x20) : nullptr;
    return t && Rd<const BYTE*>(t, 0) == b + kTargetsVtable ? Rd<uint32_t>(t, 0x20) : ~0u;
}
inline void NoteStamp(int kind, const BYTE* self) {
    Snow& w = g_snow;
    const BYTE* const owner = Rd<const BYTE*>(self, 0x40);
    const int who = owner ? WhoIs(owner) : 2;
    InterlockedIncrement64(&w.n[kind][who]);
    if (!kind) {
        const uint32_t f = StampTargets(self);
        if (f == ~0u) {
            InterlockedIncrement(&w.unread);
        } else {
            InterlockedOr(&w.flags, static_cast<LONG>(f));
            if (f & kTargetSnow) InterlockedIncrement64(&w.snow[who]);
            if (f & kTargetTar) InterlockedIncrement64(&w.tar[who]);
        }
    }
    if (who != 2 || !owner) return;
    const uint32_t type = static_cast<uint32_t>(Rd<uint64_t>(owner, 0) - reinterpret_cast<uint64_t>(g_echo.base));
    Grab(&w.lock);
    int i = 0;
    while (i < kOwners && w.owner_n[i] && w.owner_type[i] != type) ++i;
    if (i < kOwners) w.owner_type[i] = type, ++w.owner_n[i];
    else ++w.more_owners;
    Release(&w.lock);
}
inline uint64_t StampHook(BYTE* self, float t) {
    Guarded(&g_snow.dead, "snow stamps", [&] { NoteStamp(0, self); });
    return reinterpret_cast<uint64_t (*)(BYTE*, float)>(g_snow.original[0])(self, t);
}
inline uint64_t PressHook(BYTE* self, float t) {
    Guarded(&g_snow.dead, "snow stamps", [&] { NoteStamp(1, self); });
    return reinterpret_cast<uint64_t (*)(BYTE*, float)>(g_snow.original[1])(self, t);
}
inline void CloseSnow() {
    Snow& w = g_snow;
    if (!w.original[0]) return;
    BYTE* const b = g_echo.base;
    Write8(b + kStampVtable + 0x28, w.original[0]), Write8(b + kPressVtable + 0x28, w.original[1]);
}
inline bool OpenSnow() {
    Snow& w = g_snow;
    if (w.dead || kSeat > 1) return true;
    BYTE* const b = g_echo.base;
    w.original[0] = reinterpret_cast<uint64_t>(b + kStampStart), w.original[1] = reinterpret_cast<uint64_t>(b + kPressStart);
    if (!Write8(b + kStampVtable + 0x28, reinterpret_cast<uint64_t>(&StampHook)) || !Write8(b + kPressVtable + 0x28, reinterpret_cast<uint64_t>(&PressHook)))
        CloseSnow(), InterlockedExchange(&w.dead, 1), Event("snow: a slot could not be written, the stamps are not counted");
    return true;
}

inline bool FirstSeen(BYTE* part) {
    BYTE** const seen = g_snow.seen;
    int h = static_cast<int>((reinterpret_cast<uint64_t>(part) >> 4) * 0x9E3779B97F4A7C15ull >> 53) & (kSeenParts - 1);
    for (int i = 0; i < kSeenParts; ++i, h = (h + 1) & (kSeenParts - 1)) {
        if (seen[h] == part) return false;
        if (!seen[h]) return seen[h] = part, true;
    }
    return false;
}
inline void AddParts(const BYTE* holder, size_t at, int depth, PartTally& t);
inline void AddPart(BYTE* part, int depth, PartTally& t) {
    const BYTE* const b = g_echo.base;
    if (!part || Rd<const BYTE*>(part, 0) != b + kModelPartVtable) return void(++t.odd);
    if (t.parts >= kSeenParts * 3 / 4 || !FirstSeen(part)) return;
    ++t.parts;
    const BYTE* const tr = Rd<const BYTE*>(part, 0x68);
    if (tr && Rd<const BYTE*>(tr, 0) == b + kTargetsVtable) {
        const uint32_t f = Rd<uint32_t>(tr, 0x20);
        t.flags |= f, t.snow += (f & kTargetSnow) != 0, t.tar += (f & kTargetTar) != 0;
    }
    if (depth < 4) AddParts(part, 0x80, depth + 1, t);
}
inline void AddParts(const BYTE* holder, size_t at, int depth, PartTally& t) {
    const uint32_t n = Rd<uint32_t>(holder, at);
    BYTE* const* const list = Rd<BYTE* const*>(holder, at + 8);
    for (uint32_t i = 0; list && i < n && i < 512; ++i) AddPart(list[i], depth, t);
}
inline void AddArtModel(const BYTE* m, PartTally& t) {
    if (m && Rd<const BYTE*>(m, 0) == g_echo.base + kArtModelVtable) AddParts(m, 0x20, 0, t), AddParts(m, 0x38, 0, t);
}
inline void AddCover(const BYTE* c, PartTally& t) {
    if (c && Rd<const BYTE*>(c, 0) == g_echo.base + kCoverSettingVtable) AddArtModel(Rd<const BYTE*>(c, 0x28), t);
}
inline void AddLook(const BYTE* thing, PartTally& t) {
    const uint64_t type = TypeOf(thing);
    if (type == kModelResourceVtable) {
        ++t.looks, AddParts(thing, 0x28, 0, t);
    } else if (type == kArtPartsResourceVtable) {
        ++t.looks, AddArtModel(Rd<const BYTE*>(thing, 0x20), t);
        const uint32_t n = Rd<uint32_t>(thing, 0x28);
        BYTE* const* const covers = Rd<BYTE* const*>(thing, 0x30);
        for (uint32_t i = 0; covers && i < n && i < 64; ++i) AddCover(covers[i], t);
        for (size_t at = 0x38; at <= 0x58; at += 8) AddCover(Rd<const BYTE*>(thing, at), t);
    }
}
inline const BYTE* BodyLook(BYTE* e) {
    BYTE* const art = e ? ArtOf(e) : nullptr;
    const BYTE* const r = art ? Rd<const BYTE*>(art, 0x30) : nullptr;
    return r && Rd<const BYTE*>(r, 0) == g_echo.base + kArtPartsResourceVtable ? r : nullptr;
}
inline void PartCensus(BYTE* sam) {
    Snow& w = g_snow;
    static BYTE* things[kIds];
    int n = 0;
    Grab(&g_ids.lock);
    for (const IdEntry& e : g_ids.e)
        if (e.what) things[n++] = e.what;
    Release(&g_ids.lock);
    PartTally all, mine;
    memset(w.seen, 0, sizeof(w.seen));
    for (int i = 0; i < n; ++i) AddLook(things[i], all);
    memset(w.seen, 0, sizeof(w.seen));
    const BYTE* const look = BodyLook(sam);
    if (look) AddLook(look, mine);
    w.same_look = g_body.entity ? BodyLook(g_body.entity) == look : -1;
    w.all = all, w.sam = mine, ++w.censuses;
}
inline void SnowStep(bool calm, BYTE* sam) {
    Snow& w = g_snow;
    if (!calm || !sam || w.frames++ % kCensusEvery) return;
    Guarded(&w.parts_dead, "snow parts", [&] { PartCensus(sam); });
}

}
