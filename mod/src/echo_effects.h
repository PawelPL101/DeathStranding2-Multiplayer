#pragma once

#pragma warning(push)
#pragma warning(disable : 4324)

#include <initializer_list>

namespace ds2coop {

constexpr uint32_t kMakeEffect = 0x205E60;
constexpr uint32_t kEndEffects = 0x104E130;
constexpr uint32_t kMoveEffect = 0x304360;
constexpr uint32_t kOnNumber = 0xE7BDC0, kOnNumberState = 0x3245180;
constexpr int kEffects = 128, kEffectPlaces = 128, kCleanRecipes = 192, kRecipeBytes = 0x160;
constexpr uint32_t kStopEmitting = 0x304630, kStartEmitting = 0x3045F0;
constexpr int kUserBits = 0x3FFFFF, kManyUsers = 0x100000;

struct EffectPlace {
    LONG64 at;
    BYTE place[0x40], light[0x18];
    alignas(8) BYTE seen[0x3C];
    BYTE off;
    BYTE unused[3];
};
static_assert(sizeof(EffectPlace) == 0xA0, "one point of an effect's path is as long as the list can send it (echo_list.h, kElementWords)");
struct Effect {
    BYTE* source;
    uint64_t id[2];
    bool used;
    BYTE *on, *his;
    uint64_t his_id[2];
    alignas(8) BYTE shown[0x40];
    BYTE world[0x40];
    LONG64 barred;
    LONG64 went;
    LONG64 seen, named_at;
    bool done, fading, mine_seen, compared, told;
    bool begun;
    bool had_particles, was_on, taken;
    bool his_off;
    int tries;
    float mine_at[3];
    Id recipe;
    int slot, wearer;
    LONG64 start, fade, stop;
    uint64_t joint[2];
    uint64_t asked[2];
    int under, number;
    bool named, lost, in_world;
    float tint[4], size, rate;
    BYTE set[3];
    int places;
    EffectPlace place[kEffectPlaces];
};
static_assert(offsetof(Effect, set) == offsetof(Effect, tint) + 24, "what a program set goes over the line as one piece of 27 bytes (echo_tables.h, kEffectFields)");
inline void EffectSent(const Effect& f) { CheckSent(&f.recipe, sizeof(Effect) - offsetof(Effect, recipe), "effects"); }
struct CleanRecipe {
    BYTE *source, *unused;
    alignas(16) BYTE bytes[kRecipeBytes];
};
struct Effects {
    Effect effect[kEffects] = {};
    CleanRecipe clean[kCleanRecipes] = {};
    BYTE* told[96] = {};
    int cleans = 0, tolds = 0, made = 0, faded = 0, removed = 0, refused = 0, no_room = 0, running = 0;
    int named = 0, numbered = 0, lost = 0, compared = 0, off_place = 0, nameless = 0, unknown = 0;
    float worst = 0;
    volatile LONG thrown_dead = 0;
    volatile LONG emit_dead = 0;
    int stopped = 0, started = 0, ended_early = 0;
    int again = 0;
    int thrown_fx = 0, thrown_waits = 0;
    int thrown_odd = 0;
    int thrown_things = 0, thrown_part = 0, thrown_system = 0, thrown_plain = 0, thrown_plain_unseen = 0;
    const BYTE* skipped[32] = {};
    int skips = 0, more_skipped = 0;
    int programmed = 0, odd_numbers = 0;
    int placed = 0, placed_blind = 0;
};
inline Effects g_effects;
inline Effect* g_my_effect = g_effects.effect;

inline bool Visible(const BYTE* r) { return Rd<void*>(r, 0xA8) || Rd<void*>(r, 0xD0) || Rd<void*>(r, 0x128); }
inline bool NeedsCleaning(const BYTE* r) {
    for (int at : {0x80, 0x98, 0xC0, 0xC8, 0x118, 0x130, 0x140, 0x148, 0x150})
        if (Rd<void*>(r, at)) return true;
    return r[0x7D] != 0;
}
inline BYTE* RecipeFor(BYTE* r) {
    if (!NeedsCleaning(r)) return r;
    CleanRecipe* open = nullptr;
    for (int i = 0; i < kCleanRecipes; ++i) {
        CleanRecipe& c = g_effects.clean[(g_effects.cleans + i) % kCleanRecipes];
        if (c.source == r) return c.bytes;
        const int users = Rd<int>(c.bytes, 8) & kUserBits;
        if (!c.source && !open && (users == 0 || users == kManyUsers)) open = &c;
    }
    if (!open) return nullptr;
    g_effects.cleans = static_cast<int>(open - g_effects.clean) + 1;
    Hold(r);
    memcpy(open->bytes, r, kRecipeBytes);
    const int many = (Rd<int>(r, 8) & ~kUserBits) | kManyUsers;
    memcpy(open->bytes + 8, &many, 4);
    for (int at : {0x80, 0x98, 0xC0, 0xC8, 0x118, 0x130, 0x140, 0x148, 0x150}) memset(open->bytes + at, 0, 8);
    if (r[0x7D]) open->bytes[0x7C] = 1, open->bytes[0x7D] = 0;
    open->source = r;
    return open->bytes;
}
inline bool EndsItself(const BYTE* r) { return r[0x7C] || r[0x7D]; }
inline bool HasPart(const BYTE* e, const BYTE* part, const uint64_t* id) {
    const int n = Rd<int>(e, 0xA0);
    BYTE** c = Rd<BYTE**>(e, 0xA8);
    for (int i = 0; c && i < n && i < 256; ++i)
        if (c[i] == part) return !memcmp(part + 0x10, id, 16);
    return false;
}

inline void DropEffect(Effect* f) {
    EffectSent(*f);
    memset(static_cast<void*>(f), 0, offsetof(Effect, place));
}
inline const BYTE* StoodFor(const BYTE* sam, LONG64 at, LONG64 now) {
    const LONG64 n = *g_my_poses;
    for (LONG64 i = n - 1; at != now && i >= 0 && i > n - 17; --i)
        if (g_my_ring[i % kRing].qpc == at) return g_my_ring[i % kRing].transform;
    return sam + 0xE8;
}
inline void SeenFrom(const BYTE* stood, const BYTE* world, BYTE* out) {
    alignas(8) BYTE item[0x40] = {};
    double at[3];
    float turn[9];
    for (int i = 0; i < 3; ++i) at[i] = Rd<float>(world, 48 + i * 4), memcpy(item + i * 8, &at[i], 8), memcpy(item + 24 + i * 12, world + i * 16, 12);
    Relative(stood, item, at, turn);
    memcpy(out, at, 24), memcpy(out + 24, turn, 36);
}
inline bool StoodWhen(LONG64 when, BYTE* stood) {
    Blend around;
    if (!when || !FindBlend(when, &around)) return false;
    const PoseRecord &older = g_echo.ring[around.older], &newer = g_echo.ring[around.newer];
    if (when < older.qpc || when > newer.qpc || newer.qpc - older.qpc > g_echo.freq / 4) return false;
    BlendTransform(around, stood);
    return true;
}
inline void InHisWorld(const BYTE* seen, BYTE* world, const BYTE* then = nullptr, const BYTE* was = nullptr) {
    alignas(16) BYTE from[0x40];
    alignas(8) BYTE item[0x40];
    memcpy(from, then && was ? then : g_body.spot, 0x40);
    for (int i = 0; then && was && i < 3; ++i) {
        const double v = Rd<double>(then, i * 8) + Rd<double>(g_body.spot, i * 8) - Rd<double>(was, i * 8);
        memcpy(from + i * 8, &v, 8);
    }
    Attach(from, reinterpret_cast<const double*>(seen), reinterpret_cast<const float*>(seen + 24), item);
    float m[16] = {};
    for (int i = 0; i < 3; ++i) memcpy(m + i * 4, item + 24 + i * 12, 12), m[12 + i] = static_cast<float>(Rd<double>(item, i * 8));
    m[15] = 1;
    memcpy(world, m, 0x40);
}
inline int NumberedJoint(const BYTE* part) {
    const BYTE* drawn = Rd<BYTE*>(part, 0x40);
    if (!drawn || Rd<const BYTE*>(drawn, 0x20) != part || Rd<BYTE*>(drawn, 0x198) != g_echo.base + kOnNumber) return -1;
    const BYTE* data = Rd<BYTE*>(drawn, 0x1A0);
    return data && Rd<BYTE*>(data, 0) == g_echo.base + kOnNumberState ? Rd<int>(data, 0x10) : -1;
}
inline void HangOn(BYTE* e, const BYTE* part, Effect* f, float* place) {
    uint64_t name[2];
    memcpy(name, part + 0x52, 16), memcpy(place, part + 0x70, 0x40);
    const bool fresh = memcmp(name, f->asked, 16) != 0;
    if (fresh) memcpy(f->asked, name, 16), memcpy(f->joint, name, 16), f->named = f->lost = false, f->under = -2, f->number = 0;
    if (g_points.dead) return;
    if (!name[0] && !name[1]) {
        const int n = e == g_echo.sam_entity ? NumberedJoint(part) : -1;
        BYTE* mine = n < 0 || n + 1 == f->number ? nullptr : SkeletonOf(ModelFile(e));
        uint64_t plain[2];
        if (!mine || !JointName(mine, n, plain)) return;
        if (!f->number) ++g_effects.numbered;
        f->number = n + 1, memcpy(f->joint, plain, 16);
        return;
    }
    if (!fresh && !f->named) return;
    BYTE* skeleton = SkeletonOf(ModelFile(e));
    if (!skeleton) return;
    if (fresh) {
        f->named = JointNumber(skeleton, name) < 0;
        if (!f->named) return;
        ++g_effects.named;
    }
    int joint = -1;
    float offset[16];
    if (!AskPoint(e, name, &joint, offset)) {
        if (!f->lost) f->lost = true, ++g_effects.lost;
        return;
    }
    if (joint != f->under) {
        uint64_t plain[2] = {};
        if (joint >= 0 && !JointName(skeleton, joint, plain)) return;
        f->under = joint, memcpy(f->joint, plain, 16);
    }
    Times(reinterpret_cast<const float*>(part + 0x70), offset, place);
}
inline bool DrawnAt(const BYTE* body, const BYTE* part, float* at) {
    const BYTE* drawn = Rd<BYTE*>(part, 0x40);
    if (!drawn || Rd<const BYTE*>(drawn, 0x20) != part || (!Rd<double>(drawn, 0x40) && !Rd<double>(drawn, 0x48))) return false;
    double p[3];
    float turn[9];
    Relative(body, drawn + 0x40, p, turn);
    for (int i = 0; i < 3; ++i) at[i] = static_cast<float>(p[i]);
    return true;
}
inline void LightOf(const BYTE* part, BYTE* light) {
    memcpy(light, part + 0x150, 0x18);
    light[0x10] = light[0x10] != 0;
    memset(light + 0x11, 0, 3);
}
inline void SetLight(BYTE* part, const BYTE* light) {
    if (memcmp(part + 0x150, light, 0x10)) memcpy(part + 0x150, light, 0x10);
    if (part[0x160] != light[0x10]) part[0x160] = light[0x10];
    if (memcmp(part + 0x164, light + 0x14, 4)) memcpy(part + 0x164, light + 0x14, 4);
}
inline int ParticlesOf(const BYTE* part) {
    int state = 0;
    Guarded(&g_effects.emit_dead, "emitting of effects", [&] {
        const BYTE* const drawn = Rd<BYTE*>(part, 0x40);
        const BYTE* const p = drawn && Rd<const BYTE*>(drawn, 0x20) == part ? Rd<BYTE*>(drawn, 0x1D8) : nullptr;
        if (p) state = !p[0x245] ? 2 : p[0x244] ? 3 : 1;
    });
    return state;
}
inline void NoteProgram(const BYTE* part, Effect* f) {
    if (!part[0x1AA] && !part[0x1AB] && !part[0x1AC]) return;
    float v[6];
    memcpy(v, part + 0x140, 16), memcpy(v + 4, part + 0x1A0, 8);
    auto sane = [](const float* x, int n) {
        for (int i = 0; i < n; ++i)
            if (!(fabsf(x[i]) <= 1e4f)) return false;
        return true;
    };
    const bool was = f->set[0] || f->set[1] || f->set[2], colour = part[0x1AA] && sane(v, 4), size = part[0x1AB] && sane(v + 4, 1), rate = part[0x1AC] && sane(v + 5, 1);
    if (colour) memcpy(f->tint, v, 16), f->set[0] = 1;
    if (size) f->size = v[4], f->set[1] = 1;
    if (rate) f->rate = v[5], f->set[2] = 1;
    if ((part[0x1AA] && !colour) || (part[0x1AB] && !size) || (part[0x1AC] && !rate)) ++g_effects.odd_numbers;
    if (!was && (f->set[0] || f->set[1] || f->set[2])) ++g_effects.programmed;
}
inline void NoteSkipped(const BYTE* r, int slot) {
    Effects& g = g_effects;
    if (!Rd<void*>(r, 0x150) && !Rd<void*>(r, 0x140) && !Rd<void*>(r, 0x148)) return;
    for (int i = 0; i < g.skips; ++i)
        if (g.skipped[i] == r) return;
    if (g.skips == static_cast<int>(ARRAYSIZE(g.skipped))) return void(++g.more_skipped);
    g.skipped[g.skips++] = r;
    static const struct {
        int at;
        const char* what;
    } kHas[] = {{0x150, "an effect graph"}, {0x140, "a start program"}, {0x148, "an end program"}, {0x130, "a screen effect"}, {0x80, "a sound"}, {0xC0, "a force field"}, {0xC8, "a shake"}, {0x118, "a rumble"}};
    char has[200] = "";
    size_t n = 0;
    for (const auto& h : kHas)
        if (Rd<void*>(r, h.at) && n < sizeof(has) - 1) _snprintf_s(has + n, sizeof(has) - n, _TRUNCATE, "%s%s", n ? ", " : ", but ", h.what), n = strlen(has);
    Event("effects: %08X on my %s is not copied: it has no particles, light or ripples%s", _byteswap_ulong(static_cast<uint32_t>(IdOf(r).lo)), slot == kSam ? "body" : "gear", has);
}
inline void NoteEffect(const BYTE* sam, BYTE* e, BYTE* part, int slot, int wearer, LONG64 now) {
    BYTE* r = Rd<BYTE*>(part, 0x30);
    if (r && !Visible(r)) NoteSkipped(r, slot);
    if (!r || !Visible(r)) return;
    Effect *f = nullptr, *open = nullptr;
    for (int i = 0; i < kEffects; ++i) {
        Effect& o = g_my_effect[i];
        if (!o.used) {
            if (!open) open = &o;
        } else if (o.source == part && !o.stop && o.slot == slot && o.wearer == wearer && !memcmp(o.id, part + 0x10, 16)) {
            f = &o;
            break;
        }
    }
    const LONG64 over = g_two_pcs ? g_echo.freq * 5 / 2 : 6 * g_echo.freq;
    for (int i = 0; !f && !open && i < kEffects; ++i) {
        Effect& o = g_my_effect[i];
        if (o.stop && now - o.stop > over && !o.his) DropEffect(&o), open = &o;
    }
    if (!f) {
        if (!open) return void(++g_effects.no_room);
        const Id named = Name(r);
        if (None(named)) return void(++g_effects.nameless);
        f = open;
        memset(static_cast<void*>(f), 0, offsetof(Effect, place));
        f->used = true, f->source = part, f->recipe = named, f->slot = slot, f->wearer = wearer, f->start = f->named_at = now;
        memcpy(f->id, part + 0x10, 16);
    } else if (now - f->named_at > g_echo.freq) {
        Name(r), f->named_at = now;
    }
    f->seen = now;
    NoteProgram(part, f);
    if (part[0x50] && !EndsItself(r) && !f->fade) f->fade = now;
    const int particles = ParticlesOf(part);
    if (particles >= 2) f->was_on = true;
    if (particles) f->had_particles = true;
    else if (f->had_particles && !f->taken && !g_effects.emit_dead) f->taken = true, ++g_effects.ended_early;
    alignas(32) float place[16];
    HangOn(e, part, f, place);
    if (!f->mine_seen && now - f->start > g_echo.freq / 12) f->mine_seen = DrawnAt(sam + 0xE8, part, f->mine_at);
    const bool in_world = part[0x194] != 0, moved = in_world && (!f->in_world || memcmp(f->world, part + 0xF0, 0x40));
    f->in_world = in_world;
    EffectPlace* last = f->places ? &f->place[(f->places - 1) % kEffectPlaces] : nullptr;
    BYTE light[0x18];
    LightOf(part, light);
    const BYTE off = g_effects.emit_dead ? static_cast<BYTE>(last && last->off) : static_cast<BYTE>(particles ? particles == 3 || (particles == 1 && f->was_on) : f->had_particles);
    if (last && !moved && !memcmp(last->place, place, 0x40) && !memcmp(last->light, light, 0x18) && last->off == off) return;
    if (!last || now - last->at > g_echo.freq / 35) {
        const EffectPlace* before = last;
        last = &f->place[f->places++ % kEffectPlaces], last->at = now;
        if (before && in_world) memcpy(last->seen, before->seen, sizeof(last->seen));
        else memset(last->seen, 0, sizeof(last->seen));
    }
    if (moved) memcpy(f->world, part + 0xF0, 0x40), SeenFrom(StoodFor(sam, last->at, now), f->world, last->seen);
    memcpy(last->place, place, 0x40);
    memcpy(last->light, light, 0x18);
    last->off = off, memset(last->unused, 0, sizeof(last->unused));
}
inline void NoteEffectsOf(const BYTE* sam, BYTE* e, int slot, int wearer, LONG64 now) {
    const int n = Rd<int>(e, 0xA0);
    BYTE** c = Rd<BYTE**>(e, 0xA8);
    for (int i = 0; c && i < n && i < 256; ++i)
        if (c[i] && Rd<BYTE*>(c[i], 0) == g_echo.base + kEffectVtable) NoteEffect(sam, e, c[i], slot, wearer, now);
}
constexpr uint32_t kThrownFxVtable = 0x33C80B0, kParticleRecipe = 0x3410350;
inline int LastingOf(const BYTE* p);
inline void NoteLasting(BYTE* p, BYTE* weapon);
inline void ThrownPartsOf(BYTE* e) {
    const int n = Rd<int>(e, 0xA0);
    BYTE** c = Rd<BYTE**>(e, 0xA8);
    for (int i = 0; c && i < n && i < 256; ++i) {
        if (!c[i] || Rd<BYTE*>(c[i], 0) != g_echo.base + kThrownFxVtable) continue;
        const int systems = Rd<int>(c[i], 0x50);
        BYTE** const list = Rd<BYTE**>(c[i], 0x58);
        for (int k = 0; list && k < systems && k < 16; ++k) {
            BYTE* const p = list[k];
            const BYTE* const made_of = p ? Rd<BYTE*>(p, 0x298) : nullptr;
            const bool system = made_of && Rd<BYTE*>(made_of, 0) == g_echo.base + kParticleRecipe;
            const int known = system ? LastingOf(p) : 1;
            if (p && !system) ++g_effects.thrown_odd;
            if (known == 0) NoteLasting(p, e), ++g_effects.thrown_fx;
            else if (known < 0) ++g_effects.thrown_waits;
        }
    }
}
inline void NoteThrownParts(BYTE* thing) {
    Guarded(&g_effects.thrown_dead, "particles of thrown things", [&] {
        ThrownPartsOf(thing);
        int left = 16;
        for (BYTE* c = Rd<BYTE*>(thing, 0x88); c && left-- > 0; c = Rd<BYTE*>(c, 0x90)) ThrownPartsOf(c);
    });
}
inline void CountThrown(BYTE* thing, bool shown, BYTE* told) {
    Guarded(&g_effects.thrown_dead, "particles of thrown things", [&] {
        int has = 1;
        auto look = [&](BYTE* e) {
            const int n = Rd<int>(e, 0xA0);
            BYTE** c = Rd<BYTE**>(e, 0xA8);
            for (int i = 0; c && i < n && i < 256; ++i) {
                const BYTE* const kind = c[i] ? Rd<BYTE*>(c[i], 0) : nullptr;
                if (kind == g_echo.base + kEffectVtable) has |= shown ? 8 : 16;
                if (kind != g_echo.base + kThrownFxVtable) continue;
                has |= 2;
                const int systems = Rd<int>(c[i], 0x50);
                BYTE** const list = Rd<BYTE**>(c[i], 0x58);
                for (int k = 0; list && k < systems && k < 16; ++k) {
                    const BYTE* const made_of = list[k] ? Rd<BYTE*>(list[k], 0x298) : nullptr;
                    if (made_of && Rd<BYTE*>(made_of, 0) == g_echo.base + kParticleRecipe) has |= 4;
                }
            }
        };
        look(thing);
        int left = 16;
        for (BYTE* c = Rd<BYTE*>(thing, 0x88); c && left-- > 0; c = Rd<BYTE*>(c, 0x90)) look(c);
        const int fresh = has & ~*told;
        *told = static_cast<BYTE>(*told | has);
        Effects& g = g_effects;
        g.thrown_things += fresh & 1, g.thrown_part += (fresh >> 1) & 1, g.thrown_system += (fresh >> 2) & 1, g.thrown_plain += (fresh >> 3) & 1, g.thrown_plain_unseen += (fresh >> 4) & 1;
    });
}
inline void RecordEffects(BYTE* sam, const Frame* f) {
    NoteEffectsOf(sam, sam, kSam, 0, f->qpc);
    for (int k = 0; k < f->items; ++k) {
        BYTE* const e = g_my_piece[f->item[k].slot].source;
        NoteEffectsOf(sam, e, f->item[k].slot, f->item[k].id, f->qpc);
        if (!IsThrown(e)) continue;
        int left = 16;
        for (BYTE* c = Rd<BYTE*>(e, 0x88); c && left-- > 0; c = Rd<BYTE*>(c, 0x90)) {
            bool own = false;
            for (int i = 0; i < f->items && !own; ++i) own = g_my_piece[f->item[i].slot].source == c;
            if (!own) NoteEffectsOf(sam, c, f->item[k].slot, f->item[k].id, f->qpc);
        }
    }
    for (int i = 0; i < kEffects; ++i)
        if (Effect& e = g_my_effect[i]; e.used && !e.stop && e.seen != f->qpc) e.stop = f->qpc;
}

inline const EffectPlace& PlaceAt(const Effect& f, LONG64 t) {
    const int first = f.places > kEffectPlaces ? f.places - kEffectPlaces : 0;
    int i = f.places - 1;
    while (i > first && f.place[i % kEffectPlaces].at > t) --i;
    return f.place[i % kEffectPlaces];
}
inline LONG64 ToldAt(const Effect& f, const EffectPlace& p) {
    const int first = f.places > kEffectPlaces ? f.places - kEffectPlaces : 0;
    int i = f.places - 1;
    while (i >= first && &f.place[i % kEffectPlaces] != &p) --i;
    if (i < first) return 0;
    while (i > first && !memcmp(f.place[(i - 1) % kEffectPlaces].seen, p.seen, sizeof(p.seen))) --i;
    const bool whole = !first && f.place[0].at - f.start < g_echo.freq / 35;
    return i > first || whole ? f.place[i % kEffectPlaces].at : 0;
}
inline void SetEffect(Effect& f, const BYTE* recipe, LONG64 t, bool moving, const BYTE* was = nullptr) {
    const EffectPlace& p = PlaceAt(f, t);
    alignas(32) float place[16];
    memcpy(place, p.place, 0x40);
    if (memcmp(f.his + 0x52, f.joint, 16)) memcpy(f.his + 0x52, f.joint, 16);
    const bool placed = f.in_world && (Rd<float>(p.seen, 24) || Rd<float>(p.seen, 28) || Rd<float>(p.seen, 32));
    if (placed && (!f.his[0x194] || memcmp(f.shown, p.seen, sizeof(p.seen)))) {
        memcpy(f.shown, p.seen, sizeof(p.seen));
        alignas(16) BYTE then[0x40];
        const bool known = was && StoodWhen(ToldAt(f, p), then);
        InHisWorld(p.seen, f.his + 0xF0, known ? then : nullptr, was);
        ++(known ? g_effects.placed : g_effects.placed_blind);
        f.his[0x194] = 1;
    }
    if (memcmp(f.his + 0x70, place, 0x40)) Call<void>(kMoveEffect, f.his, static_cast<const float*>(place), static_cast<uint8_t>(moving));
    if (Rd<void*>(recipe, 0xD0)) SetLight(f.his, p.light);
    if (f.set[0] && (!f.his[0x1AA] || memcmp(f.his + 0x140, f.tint, 16))) memcpy(f.his + 0x140, f.tint, 16), f.his[0x1AA] = 1;
    if (f.set[1] && (!f.his[0x1AB] || memcmp(f.his + 0x1A0, &f.size, 4))) memcpy(f.his + 0x1A0, &f.size, 4), f.his[0x1AB] = 1;
    if (f.set[2] && (!f.his[0x1AC] || memcmp(f.his + 0x1A4, &f.rate, 4))) memcpy(f.his + 0x1A4, &f.rate, 4), f.his[0x1AC] = 1;
    if ((p.off != 0) != f.his_off && !g_effects.emit_dead) {
        f.his_off = p.off != 0;
        ++(f.his_off ? g_effects.stopped : g_effects.started);
        Guarded(&g_effects.emit_dead, "emitting of effects", [&] { Call<void>(f.his_off ? kStopEmitting : kStartEmitting, f.his); });
    }
}
inline void MakeEffect(Effect* f, BYTE* recipe, BYTE* e, LONG64 t, const BYTE* was = nullptr) {
    bool told = g_effects.tolds == 96;
    for (int i = 0; i < g_effects.tolds && !told; ++i) told = g_effects.told[i] == recipe;
    if (!told) {
        g_effects.told[g_effects.tolds++] = recipe;
        char cleaned[96] = "";
        if (NeedsCleaning(recipe)) {
            const bool start = Rd<void*>(recipe, 0x140) != nullptr, end = Rd<void*>(recipe, 0x148) != nullptr, graph = Rd<void*>(recipe, 0x150) != nullptr;
            _snprintf_s(cleaned, _TRUNCATE, " (cleaned%s%s%s%s%s%s)", start || end || graph ? ", it had:" : "", start ? " a start program" : "", start && (end || graph) ? "," : "", end ? " an end program" : "",
                        end && graph ? "," : "", graph ? " an effect graph" : "");
        }
        Event("effects: first %08X on his %s%s", _byteswap_ulong(static_cast<uint32_t>(f->recipe.lo)), f->slot == kSam ? "body" : "gear", cleaned);
    }
    BYTE* r = RecipeFor(recipe);
    BYTE* his = r ? Call<BYTE*>(kMakeEffect, e, r) : nullptr;
    if (!his || Rd<BYTE*>(his, 0) != g_echo.base + kEffectVtable) {
        if (++f->tries >= 30) f->done = true, ++g_effects.refused;
        return;
    }
    f->his = his, f->on = e, f->fading = false;
    f->his_off = false;
    memcpy(f->his_id, his + 0x10, 16);
    SetEffect(*f, recipe, t, false, was);
    ++g_effects.made;
    if (!f->begun) f->begun = true, SyncStarted(kSyncEffect, t, SyncFrom(SyncFrom(f->start, g_sync.since[kSyncEffect].since), f->barred), f->told, nullptr, f->recipe);
}
inline void RemoveEffect(Effect* f, BYTE* e, bool done) {
    Call<void>(kRemovePart, e, f->his, static_cast<uint8_t>(1));
    f->his = f->on = nullptr;
    f->done = done;
    ++g_effects.removed;
}
inline void OffTheBoard(Effect* f) {
    if (f->his && f->on && BoardStillThere(f->on) && HasPart(f->on, f->his, f->his_id)) RemoveEffect(f, f->on, false);
}
inline void FadeEffect(Effect* f) {
    BYTE* list[1] = {f->his};
    struct {
        void* unused;
        int count;
        BYTE** list;
    } slot = {nullptr, 1, list};
    f->fading = true;
    ++g_effects.faded;
    Call<void>(kEndEffects, static_cast<void*>(&slot), static_cast<uint8_t>(0), static_cast<uint8_t>(0));
}
inline void ComparePlace(Effect* f) {
    float his[3];
    if (f->compared || !f->mine_seen || !DrawnAt(g_body.spot, f->his, his)) return;
    f->compared = true, ++g_effects.compared;
    float d = 0;
    for (int i = 0; i < 3; ++i) d += (his[i] - f->mine_at[i]) * (his[i] - f->mine_at[i]);
    d = sqrtf(d);
    if (d > g_effects.worst) g_effects.worst = d;
    if (d <= 0.3f) return;
    if (++g_effects.off_place <= 24)
        Event("effects: %08X is %.2f m off: on me at %.2f %.2f %.2f, on him at %.2f %.2f %.2f (side, forward, up)%s%s", _byteswap_ulong(static_cast<uint32_t>(f->recipe.lo)), d, f->mine_at[0], f->mine_at[1],
              f->mine_at[2], his[0], his[1], his[2], f->named ? ", on a named point" : "", f->in_world ? ", placed in the world" : "");
}
inline void PlayEffects(LONG64 t, const bool* in, const BYTE* was = nullptr) {
    int added = 0;
    const LONG64 here = SyncHere(g_sync.since[kSyncEffect], true, t);
    g_effects.running = 0;
    for (Effect& f : g_effects.effect) {
        if (!f.used) continue;
        const bool body = f.slot == kSam;
        const Piece* q = body ? nullptr : &g_items.piece[f.slot];
        BYTE* e = body ? g_body.entity : q->used && q->id == f.wearer && PieceAlive(*q) ? q->entity : nullptr;
        BYTE* const board = e && !body ? BoardInstead(q->id) : nullptr;
        if (board && f.his && f.on == e && HasPart(e, f.his, f.his_id)) RemoveEffect(&f, e, false);
        if (board) e = board;
        if (f.on && f.on != e) OffTheBoard(&f);
        if (!e || (f.on && f.on != e)) f.his = f.on = nullptr;
        if (!e) continue;
        if (f.his && !HasPart(e, f.his, f.his_id)) f.his = nullptr, f.done = true, f.went = t;
        if (f.done && !f.his && (!f.went || t - f.went < g_echo.freq / 2)) continue;
        if (!f.his && f.stop && t >= f.stop) {
            if (!f.begun && !f.done && t - f.stop < g_echo.freq / 2 && f.stop > here && !(f.barred && t - f.barred < g_echo.freq / 4)) f.begun = true, SyncNever(kSyncEffect, f.told ? kWhyNotHere : kWhyOver, t, f.start, nullptr, f.recipe);
            continue;
        }
        BYTE* const recipe = Find(f.recipe, Kind::Effect);
        if (!recipe) {
            if (!f.told) f.told = true, ++g_effects.unknown;
            continue;
        }
        const bool shown = body || in[f.slot], over = f.stop && t >= f.stop, ends_itself = EndsItself(recipe);
        if (!shown) f.barred = t;
        if (f.done && !f.his && ends_itself && !over && !f.fade && !PlaceAt(f, t).off && !NeedsCleaning(recipe)) f.done = false, f.went = 0, ++g_effects.again;
        if (f.his) {
            ++g_effects.running;
            if (!shown || t < f.start) RemoveEffect(&f, e, false);
            else if (over && ((!ends_itself && !f.fading) || t - f.stop > 2 * g_echo.freq)) RemoveEffect(&f, e, true);
            else if (((f.fade && t >= f.fade) || over) && !f.fading) FadeEffect(&f);
            else if (!over && !f.fading) SetEffect(f, recipe, t, true, was);
            if (f.his && t - f.start > g_echo.freq / 12 && t - f.start < g_echo.freq / 2) ComparePlace(&f);
            continue;
        }
        if (f.done || !shown || over || t < f.start || (f.fade && t >= f.fade) || added == 4) continue;
        if (ends_itself && t - f.start > g_echo.freq / 2 && (f.stop ? f.stop - f.start : t - f.start) < 4 * g_echo.freq) {
            if (!f.begun && f.start > here && f.start > f.barred) f.begun = true, SyncNever(kSyncEffect, f.told ? kWhyNotHere : kWhyLate, t, f.start, nullptr, f.recipe);
            continue;
        }
        MakeEffect(&f, recipe, e, t, was);
        ++added;
    }
}
inline void EffectsAgain(int slot) {
    for (Effect& f : g_effects.effect)
        if (f.used && f.slot == slot) OffTheBoard(&f), f.his = f.on = nullptr, f.done = f.fading = false, f.tries = 0;
}
inline void ForgetMyEffects() {
    for (int i = 0; i < kEffects; ++i) g_my_effect[i].used = false;
}
inline void ForgetEffects() {
    for (Effect& f : g_effects.effect) {
        if (!f.used) continue;
        OffTheBoard(&f);
        if (!g_apart) DropEffect(&f);
        else f.his = f.on = nullptr, f.done = f.fading = false, f.tries = 0;
    }
    for (CleanRecipe& c : g_effects.clean)
        if (c.source) Call<void>(kRelease, c.source), c.source = nullptr;
    g_effects.tolds = 0;
}
inline void LogMoreEffects() {
    const Effects& g = g_effects;
    if (g_log_now)
        g_log_now("effects, more: made again after he was out of sight %d | told to stop emitting %d, to emit again %d, mine whose particles the game took away %d%s | a program set colour, size or rate on %d of mine (no number in %d steps) | "
                  "kinds only a program draws, not copied %d%s | particles of thrown things: followed %d, steps without a place %d, looks at something that is no particle system %d%s | "
                  "things I threw %d: with an effect part of their own %d (a particle system in it %d), with ordinary effects on them %d, the same on a thing he does not show %d | "
                  "placed in the world %d times by where he stood at that moment, %d times by where he is shown (his pose of that moment was not there)",
                  g.again, g.stopped, g.started, g.ended_early, g.emit_dead ? " (OFF AFTER A FAULT)" : "", g.programmed, g.odd_numbers, g.skips, g.more_skipped ? " (and more)" : "", g.thrown_fx, g.thrown_waits,
                  g.thrown_odd, g.thrown_dead ? " (OFF AFTER A FAULT)" : "", g.thrown_things, g.thrown_part, g.thrown_system, g.thrown_plain, g.thrown_plain_unseen, g.placed, g.placed_blind);
}

}
#pragma warning(pop)
