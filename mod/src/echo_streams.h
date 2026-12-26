#pragma once

namespace ds2coop {

constexpr uint32_t kWeaponVtable = 0x33B1500;
constexpr uint32_t kChainVtable = 0x338D0C8;
constexpr uint32_t kChainRecipe = 0x338CDA0;
constexpr uint32_t kChainType = 0x1D5B0D0, kChainUpdate = 0x1D5B6A0;
constexpr uint32_t kTubeVtable = 0x3392BC8;
constexpr uint32_t kMaserHit = 0x2020B90;
constexpr int kStreams = 16, kUnshown = 64, kStreamParts = 8, kStreamTries = 6;
constexpr float kStreamFar = 30;

struct Stream {
    BYTE* source;
    LONG64 seen, named_at;
    bool used, running;
    bool begun, told;
    Id recipe;
    int slot, wearer;
    LONG64 from, till;
    float at[3], way[3];
};
static_assert(offsetof(Stream, slot) == offsetof(Stream, recipe) + 16 && offsetof(Stream, way) == offsetof(Stream, at) + 12 && sizeof(Stream) == offsetof(Stream, at) + 24, "these go together");
struct StreamPart {
    int slot;
    BYTE* on;
    Id recipe;
};
struct Streams {
    Detour hit;
    Stream his[kStreams] = {};
    StreamPart part[kStreamParts] = {};
    int parts = 0;
    uint64_t unshown[kUnshown] = {};
    int unshowns = 0;
    LONG64 kept = 0;
    LONG noted = 0, full = 0, nameless = 0, odd = 0;
    LONG added = 0, refused = 0, unknown = 0, wrong_kind = 0, lit = 0, hidden = 0;
    LONG taken = 0;
    int burning = 0;
    volatile LONG hits = 0, dead = 0, rec_dead = 0, hit_dead = 0, look_dead = 0;
    bool on = false, flames = false;
};
inline Streams g_streams;
inline Stream* g_my_stream = g_streams.his;

inline void TellUnshown(const Frame* f, BYTE* c, bool weapon) {
    Streams& s = g_streams;
    if (s.unshowns >= kUnshown) return;
    for (int i = 0; i < f->items; ++i)
        if (g_my_piece[f->item[i].slot].source == c) return;
    const BYTE* const made_from = RecipeOf(c);
    const int n = Rd<int>(c, 0xA0);
    BYTE** const list = Rd<BYTE**>(c, 0xA8);
    const BYTE* tube = nullptr;
    for (int i = 0; list && i < n && i < 8 && !tube; ++i)
        if (list[i] && Rd<BYTE*>(list[i], 0) == g_echo.base + kTubeVtable) tube = list[i];
    const bool drawn = (Rd<uint64_t>(c, 0x98) & 6) == 2, pours = tube && (tube[0x1608] || tube[0x1609]);
    if (!drawn && Rd<BYTE*>(c, 0xC8) && !tube) return;
    const uint64_t kind = static_cast<uint64_t>(Rd<BYTE*>(c, 0) - g_echo.base);
    const uint64_t key = (kind * 31 + (made_from ? Rd<uint64_t>(made_from, 0x10) : 0)) * 4 + (drawn ? 2 : 0) + (pours ? 1 : 0) + 1;
    for (int i = 0; i < s.unshowns; ++i)
        if (s.unshown[i] == key) return;
    s.unshown[s.unshowns++] = key;
    char parts[120] = "";
    size_t at = 0;
    for (int i = 0; list && i < n && i < 8; ++i) {
        const int more = list[i] ? _snprintf_s(parts + at, sizeof(parts) - at, _TRUNCATE, " +%llX", static_cast<uint64_t>(Rd<BYTE*>(list[i], 0) - g_echo.base)) : 0;
        if (more > 0) at += static_cast<size_t>(more);
    }
    const BYTE* const model = Rd<BYTE*>(c, 0xC8);
    Event("streams: %s that the other PC is not shown: object +%llX, model +%llX, drawn %d, made from %08X, %d parts:%s", weapon ? "a weapon of mine" : "a thing on my weapon", kind,
          model ? static_cast<uint64_t>(Rd<BYTE*>(model, 0) - g_echo.base) : 0ull, drawn ? 1 : 0, made_from ? Short(IdOf(made_from)) : 0u, n, parts);
    if (!tube) return;
    uint64_t piece = 0;
    bool object = false;
    const bool known = GameAddress(Rd<uint64_t>(tube, 0x178), &piece, &object) && object;
    Event("streams: ...it carries a stream of the water kind: asked %d, was %d, armed %d, numbers %.3f %.3f, its first piece +%llX", tube[0x1608], tube[0x1609], tube[0x160A],
          Rd<float>(tube, 0x16A8), Rd<float>(tube, 0x1788), known ? piece : 0ull);
}
inline void LookForUnshown(const Frame* f, BYTE* parent, int depth, int* left) {
    for (BYTE* c = Rd<BYTE*>(parent, 0x88); c && *left > 0; c = Rd<BYTE*>(c, 0x90)) {
        --*left;
        if (Rd<BYTE*>(c, 0) == g_echo.base + kWeaponVtable) {
            TellUnshown(f, c, true);
            int kids = 12;
            for (BYTE* k = Rd<BYTE*>(c, 0x88); k && kids-- > 0; k = Rd<BYTE*>(k, 0x90)) TellUnshown(f, k, false);
        }
        if (depth < 6) LookForUnshown(f, c, depth + 1, left);
    }
}
inline bool SaneStream(const float* at, const float* way) {
    float length = 0;
    for (int i = 0; i < 3; ++i) {
        if (!Finite(at[i]) || !Finite(way[i]) || fabsf(at[i]) > kStreamFar || fabsf(way[i]) > 2) return false;
        length += way[i] * way[i];
    }
    return length > 0.25f && length < 4;
}
inline bool GoodStream(const Stream& f) {
    return !None(f.recipe) && f.slot >= 0 && f.slot < kPieces && f.wearer > 0 && f.from > 0 && f.till >= f.from && SaneStream(f.at, f.way);
}
inline void SeenFromWeapon(const BYTE* weapon, const BYTE* part, float* at, float* way) {
    const float *turn = reinterpret_cast<const float*>(weapon + 0x100), *w = reinterpret_cast<const float*>(part + 0x60);
    double d[3];
    for (int i = 0; i < 3; ++i) d[i] = static_cast<double>(Rd<float>(part, 0x50 + i * 4)) - Rd<double>(weapon, 0xE8 + i * 8);
    for (int i = 0; i < 3; ++i) {
        at[i] = static_cast<float>(d[0] * turn[i * 3] + d[1] * turn[i * 3 + 1] + d[2] * turn[i * 3 + 2]);
        way[i] = w[0] * turn[i * 3] + w[1] * turn[i * 3 + 1] + w[2] * turn[i * 3 + 2];
    }
}
inline void NoteStream(const BYTE* weapon, BYTE* part, int slot, int wearer, LONG64 now) {
    Streams& s = g_streams;
    BYTE* const r = Rd<BYTE*>(part, 0x30);
    if (!r || Rd<BYTE*>(r, 0) != g_echo.base + kChainRecipe || (!part[0xC8] && !part[0xCA])) return;
    Stream *f = nullptr, *open = nullptr;
    for (int i = 0; i < kStreams; ++i) {
        Stream& o = g_my_stream[i];
        if (!o.used) {
            if (!open) open = &o;
        } else if (o.running && o.source == part && o.slot == slot && o.wearer == wearer) {
            f = &o;
            break;
        }
    }
    const LONG64 lead = g_echo.freq * 3 / 10;
    float at[3], way[3];
    SeenFromWeapon(weapon, part, at, way);
    if (!SaneStream(at, way)) return void(++s.odd);
    if (!f) {
        if (!open) return void(++s.full);
        const Id named = Name(r);
        if (None(named)) return void(++s.nameless);
        f = open;
        memset(static_cast<void*>(f), 0, sizeof(*f));
        f->used = f->running = true, f->source = part, f->recipe = named, f->slot = slot, f->wearer = wearer, f->from = f->named_at = now, f->till = now + lead;
        memcpy(f->at, at, 12), memcpy(f->way, way, 12);
        ++s.noted;
        CheckSent(&f->recipe, sizeof(Stream) - offsetof(Stream, recipe), "flames");
    } else {
        if (now - f->named_at > g_echo.freq) Name(r), f->named_at = now;
        if (f->till - now < lead * 2 / 3) f->till = now + lead;
        bool moved = false;
        for (int i = 0; i < 3; ++i) moved = moved || fabsf(at[i] - f->at[i]) > 0.03f || fabsf(way[i] - f->way[i]) > 0.03f;
        if (moved) memcpy(f->at, at, 12), memcpy(f->way, way, 12);
    }
    f->seen = now;
}
inline void RecordStreams(BYTE* sam, const Frame* f) {
    if (!f) return;
    const Streams& s = g_streams;
    const LONG64 now = f->qpc;
    for (int i = 0; i < kStreams; ++i)
        if (Stream& o = g_my_stream[i]; o.used && !o.running && now - o.till > 6 * g_echo.freq) o.used = false;
    for (int k = 0; k < f->items; ++k) {
        BYTE* const e = g_my_piece[f->item[k].slot].source;
        if (!e || Rd<BYTE*>(e, 0) != g_echo.base + kWeaponVtable) continue;
        const int n = s.flames ? Rd<int>(e, 0xA0) : 0;
        BYTE** const c = Rd<BYTE**>(e, 0xA8);
        for (int i = 0; c && i < n && i < 256; ++i)
            if (c[i] && Rd<BYTE*>(c[i], 0) == g_echo.base + kChainVtable) NoteStream(e, c[i], f->item[k].slot, f->item[k].id, now);
    }
    for (int i = 0; i < kStreams; ++i) {
        Stream& o = g_my_stream[i];
        if (!o.used || !o.running || o.seen == now) continue;
        o.running = false, o.source = nullptr;
        if (o.till > now) o.till = now;
        if (o.till < o.from) o.till = o.from;
    }
    int left = 300;
    if (sam && s.unshowns < kUnshown) Guarded(&g_streams.look_dead, "a look at what hangs on my weapons", [&] { LookForUnshown(f, sam, 0, &left); });
}
inline void KeepStreams() {
    Streams& s = g_streams;
    const LONG64 clock = Clock();
    if (clock - s.kept < g_echo.freq && clock >= s.kept) return;
    s.kept = clock;
    for (StreamPart& p : s.part) {
        if (!p.on) continue;
        const Piece& q = g_items.piece[p.slot];
        if (q.entity == p.on && PieceAlive(q)) StillUsed(p.recipe);
        else p.on = nullptr;
    }
}
inline void PlayStreams(LONG64 t) {
    Streams& s = g_streams;
    s.burning = 0;
    if (!s.flames) return;
    KeepStreams();
    if (!TimeRuns()) return;
    for (Stream& f : s.his) {
        if (!f.used || t < f.from) continue;
        if (t >= f.till && (f.begun || t - f.till > g_echo.freq / 4)) continue;
        if (f.slot < 0 || f.slot >= kPieces) continue;
        const Piece& q = g_items.piece[f.slot];
        if (!q.used || q.id != f.wearer || !q.shown || !q.set || !PieceAlive(q)) {
            ++s.hidden;
            continue;
        }
        BYTE* const recipe = Find(f.recipe, Kind::Any);
        if (!recipe || Rd<BYTE*>(recipe, 0) != g_echo.base + kChainRecipe) {
            if (!f.told) f.told = true, ++(recipe ? s.wrong_kind : s.unknown);
            continue;
        }
        BYTE* part = PartWith(q.entity, kChainVtable, recipe);
        if (!part) {
            if (s.refused >= kStreamTries) continue;
            Event("streams: adding the flame %08X to his weapon", Short(f.recipe));
            Call<void>(kAddPart, q.entity, recipe);
            part = PartWith(q.entity, kChainVtable, recipe);
            if (!part) {
                ++s.refused, Event("streams: the flame did not appear");
                continue;
            }
            ++s.added, s.part[static_cast<unsigned>(s.parts++) % kStreamParts] = {f.slot, q.entity, f.recipe};
        } else if (!part[0xC8] && part[0xCA]) {
            ++s.taken;
        }
        const float* turn = reinterpret_cast<const float*>(q.place + 24);
        alignas(16) float from[4], way[4];
        for (int j = 0; j < 3; ++j) {
            from[j] = static_cast<float>(Rd<double>(q.place, j * 8) + f.at[0] * turn[j] + f.at[1] * turn[3 + j] + f.at[2] * turn[6 + j]);
            way[j] = f.way[0] * turn[j] + f.way[1] * turn[3 + j] + f.way[2] * turn[6 + j];
        }
        from[3] = from[2], way[3] = way[2];
        if (!part[0xC9]) part[0xC9] = 1;
        memcpy(part + 0x50, from, 16), memcpy(part + 0x60, way, 16);
        part[0xC8] = 1;
        f.begun = true, ++s.lit, ++s.burning;
    }
}
inline constexpr Field kStreamFields[] = {{offsetof(Stream, recipe), 24, false}, {offsetof(Stream, from), 8, true}, {offsetof(Stream, till), 8, true}, {offsetof(Stream, at), 24, false}};
inline void SetStreamTable(Tables* all, Stream* streams) {
    if (!streams) return;
    Table& t = all->table[14];
    all->tables = 15;
    t.first = reinterpret_cast<BYTE*>(streams), t.stride = sizeof(Stream), t.slots = kStreams, t.field = kStreamFields, t.fields = ARRAYSIZE(kStreamFields);
    t.live = [](const Table&, const BYTE* e, int slot, uint64_t* key) {
        const Stream& f = *reinterpret_cast<const Stream*>(e);
        return *key = static_cast<uint64_t>(f.from) ^ f.recipe.lo ^ static_cast<uint64_t>(slot + 1) << 56, f.used;
    };
    t.begin = [](const Table&, BYTE* e) { memset(e, 0, offsetof(Stream, recipe)); };
    t.good = [](const Table&, const BYTE* e) { return GoodStream(*reinterpret_cast<const Stream*>(e)); };
    t.ready = [](const Table&, BYTE* e, uint64_t) { reinterpret_cast<Stream*>(e)->used = true; };
    t.end = [](const Table&, BYTE* e) { reinterpret_cast<Stream*>(e)->used = reinterpret_cast<Stream*>(e)->begun = false; };
}
inline void MaserHitHook(BYTE* part, void* hit) {
    const bool was = t_bullet;
    __try {
        BYTE* const weapon = part && Listening() && !g_streams.hit_dead ? Rd<BYTE*>(part, 0x50) : nullptr;
        const int who = weapon ? WhoseSound(weapon) : -1;
        if (who == 0 || who == 1) t_bullet = true, InterlockedIncrement(&g_streams.hits);
    } __except (FeatureFault(GetExceptionInformation(), &g_streams.hit_dead, "the maser's hits")) {
        t_bullet = was;
    }
    reinterpret_cast<void (*)(BYTE*, void*)>(g_streams.hit.call_original)(part, hit);
    t_bullet = was;
}
inline void LogStreams() {
    const Streams& s = g_streams;
    if (g_log_now) g_log_now("streams%s: flames of mine noted %ld (steps without a free place %ld, without an id %ld, at no sane place %ld) | his: parts added %ld (the game made none %ld), steps asked to draw %ld (the game's update took %ld of them), "
                              "steps his weapon was not shown %ld, not on this PC %ld, no flame %ld%s | unshown kinds of things on my weapons named above %d%s | ends of my maser's beam noted%s %ld",
                              !s.flames ? " OFF (BYTES DIFFER)" : s.rec_dead ? " (MINE OFF AFTER A FAULT)" : "", s.noted, s.full, s.nameless, s.odd, s.added, s.refused, s.lit, s.taken, s.hidden, s.unknown, s.wrong_kind,
                              s.dead ? " OFF AFTER A FAULT" : "", s.unshowns, s.look_dead ? " (OFF AFTER A FAULT)" : "", !s.on ? " OFF (BYTES DIFFER)" : s.hit_dead ? " OFF AFTER A FAULT" : "", s.hits);
}
inline bool PrepareStreams(NearPage& page) {
    BYTE* b = g_echo.base;
    Streams& s = g_streams;
    const BYTE gate[] = {0x80, 0xB9, 0xC9, 0x00, 0x00, 0x00, 0x00};
    const BYTE eats[] = {0x49, 0x8D, 0x96, 0xC8, 0x00, 0x00, 0x00, 0x0F, 0xB6, 0x02}, keeps[] = {0x41, 0x88, 0x86, 0xCA, 0x00, 0x00, 0x00};
    const BYTE asks[] = {0xC5, 0xF8, 0x11, 0x50, 0x50, 0xC5, 0xF8, 0x11, 0x58, 0x60, 0xC6, 0x80, 0xC8, 0x00, 0x00, 0x00, 0x01};
    const BYTE arms[] = {0xC6, 0x87, 0xC9, 0x00, 0x00, 0x00, 0x01}, made_from[] = {0x48, 0x8B, 0x41, 0x30};
    const BYTE on_weapon[] = {0x48, 0x8B, 0x4B, 0x50}, its_parts[] = {0x48, 0x81, 0xC1, 0xA0, 0x00, 0x00, 0x00};
    auto slot = [&](uint32_t vtable, int at, uint32_t fn) { return Rd<const BYTE*>(b, vtable + at) == b + fn; };
    auto calls = [&](uint32_t at, uint32_t target) { return b[at] == 0xE8 && at + 5 + Rd<int32_t>(b, at + 1) == target; };
    s.flames = !memcmp(b + 0x201089E, on_weapon, sizeof(on_weapon)) && !memcmp(b + 0x20108A9, its_parts, sizeof(its_parts)) && calls(0x20108B0, kFindComponent) &&
               !memcmp(b + kChainUpdate + 0x12, gate, sizeof(gate)) && !memcmp(b + 0x1D5BAF0, eats, sizeof(eats)) && !memcmp(b + 0x1D5BB1C, keeps, sizeof(keeps)) &&
               !memcmp(b + 0x20117AF, asks, sizeof(asks)) && !memcmp(b + 0x201099A, arms, sizeof(arms)) && !memcmp(b + 0x1D6343A, made_from, sizeof(made_from)) &&
               b[0x1D63420] == 0xE9 && 0x1D63425u + Rd<int32_t>(b, 0x1D63421) == kChainUpdate && slot(kChainVtable, 0, kChainType) && slot(kChainRecipe, 0x20, kChainType);
    const BYTE hit[] = {0x48, 0x89, 0x5C, 0x24, 0x08, 0x48, 0x89, 0x74, 0x24, 0x10, 0x48, 0x89, 0x7C, 0x24, 0x18, 0x4C, 0x89, 0x74, 0x24, 0x20, 0x41, 0x57};
    const BYTE asked[] = {0x48, 0x8D, 0x97, 0x80, 0x08, 0x00, 0x00, 0x48, 0x8B, 0xCF}, weapon[] = {0x48, 0x8B, 0x4B, 0x50};
    if (memcmp(b + kMaserHit, hit, sizeof(hit)) || memcmp(b + 0x202201A, asked, sizeof(asked)) || !calls(0x2022024, kMaserHit) || !calls(0x2020E8A, kStartImpact) ||
        !calls(0x2021CF0, kKeepsGlow[2]) || memcmp(b + 0x2020A14, weapon, sizeof(weapon)))
        return true;
    s.on = s.hit.Prepare(page, b + kMaserHit, reinterpret_cast<const void*>(&MaserHitHook), 5);
    return s.on;
}
inline bool OpenStreams() { return !g_streams.on || g_streams.hit.Enable(); }
inline void CloseStreams() {
    if (g_streams.on) g_streams.hit.Disable();
}

}
