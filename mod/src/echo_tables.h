#pragma once
#include "echo_list.h"
#include "echo_streams.h"

namespace ds2coop {

struct TableSet {
    Steps* steps;
    SoundNote* sounds;
    Effect* effects;
    FxNote* moves;
    Piece* pieces;
    Lights* lamps;
    Looks* looks;
    Curtain* curtains;
    Shell* shells;
    Filings* filed;
    struct Stream* streams = nullptr;
};
inline TableSet Recorded() { return {g_my_steps, g_my_note, g_my_effect, g_my_fx, g_my_piece, g_my_lights, &g_my_looks, g_my_curtain, g_my_shell, g_my_filed}; }
inline TableSet Played() { return {&g_steps, g_voices.note, g_effects.effect, g_fx.note, g_items.piece, &g_lights, &g_looks, g_fx.curtain, g_shots.his, &g_his_filed}; }
inline constexpr Field kFiledFields[] = {{0, static_cast<int>(offsetof(Filed, used)), false}};

inline constexpr Field kNameFields[] = {{0, 48, false}};
inline constexpr Field kStepFields[] = {{offsetof(Step, qpc), 8, true}, {offsetof(Step, pos), static_cast<int>(offsetof(Step, played) - offsetof(Step, pos)), false}, {offsetof(Step, fresh), 1, false},
                                        {offsetof(Step, numbers), static_cast<int>(offsetof(Step, value) - offsetof(Step, numbers)), false}, {offsetof(Step, value), 8 * kNumbers, false}, {offsetof(Step, raw), 0xE0, false}};
constexpr int kSentAt = offsetof(SoundNote, sent);
inline constexpr Field kSoundFields[] = {{kSentAt + offsetof(SoundSent, start), 8, true}, {kSentAt + offsetof(SoundSent, stop), 8, true}, {kSentAt + offsetof(SoundSent, sound), 16, false},
                                         {kSentAt + offsetof(SoundSent, loop), 8, false}, {kSentAt + offsetof(SoundSent, joint), 0x50, false}, {kSentAt + offsetof(SoundSent, shape), 0x20, false}};
inline constexpr Field kEffectFields[] = {{offsetof(Effect, recipe), 24, false}, {offsetof(Effect, start), 8, true}, {offsetof(Effect, fade), 8, true}, {offsetof(Effect, stop), 8, true},
                                          {offsetof(Effect, joint), 16, false}, {offsetof(Effect, in_world), 1, false},
                                          {offsetof(Effect, tint), 27, false}};
inline constexpr Field kMoveFields[] = {{offsetof(FxNote, start), 8, true}, {offsetof(FxNote, stop), 8, true}, {offsetof(FxNote, recipe), static_cast<int>(offsetof(FxNote, places) - offsetof(FxNote, recipe)), false}};
inline constexpr Field kPieceFields[] = {{0, static_cast<int>(offsetof(Piece, loose)), false}, {offsetof(Piece, loose), 8, true}, {offsetof(Piece, ride), 20, false}};
inline constexpr Field kLampFields[] = {{offsetof(Light, recipe), 16, false}};
inline constexpr Field kLookFields[] = {{0, static_cast<int>(offsetof(Look, known)), false}};
inline constexpr Field kShadeFields[] = {{0, static_cast<int>(offsetof(Shade, put)), false}};
inline constexpr Field kTintFields[] = {{0, static_cast<int>(offsetof(Tint, used)), false}};
inline constexpr Field kToneFields[] = {{0, static_cast<int>(offsetof(Tone, used)), false}, {offsetof(Tone, at), 8, true}};
inline constexpr Field kCurtainFields[] = {{offsetof(Curtain, recipe), 32, false}, {offsetof(Curtain, sheet), 4, false}, {offsetof(Curtain, at), 24, false}, {offsetof(Curtain, start), 8, true},
                                           {offsetof(Curtain, joint), 16 + 0x40 + 0x40, false}, {offsetof(Curtain, in_world), 1, false}};
inline constexpr Field kShellFields[] = {{offsetof(Shell, start), 8, true}, {offsetof(Shell, kind), 16, false}, {offsetof(Shell, at), 24 + 60, false}};
static_assert(offsetof(Shell, number) == offsetof(Shell, kind) + 4 && offsetof(Shell, turn) == offsetof(Shell, at) + 24 && offsetof(Shell, spin) == offsetof(Shell, at) + 72, "these go together");
static_assert(offsetof(Curtain, kind) == offsetof(Curtain, recipe) + 16 && offsetof(Curtain, place) == offsetof(Curtain, joint) + 16 &&
              offsetof(Curtain, world) == offsetof(Curtain, place) + 0x40, "these go together");
static_assert(offsetof(Piece, size) == offsetof(Piece, ride) + 4, "these go together");
static_assert(offsetof(SoundSent, voice) == offsetof(SoundSent, loop) + 1 && offsetof(SoundSent, who) == offsetof(SoundSent, loop) + 2 && offsetof(SoundSent, made) == offsetof(SoundSent, loop) + 3 &&
              offsetof(SoundSent, thing) == offsetof(SoundSent, loop) + 4 && offsetof(Effect, wearer) == offsetof(Effect, recipe) + 20 &&
              offsetof(Step, name) == offsetof(Step, numbers) + 4, "these go together");

inline bool AllFinite(const void* at, int n) {
    for (int i = 0; i < n; ++i)
        if (!Finite(Rd<float>(static_cast<const BYTE*>(at), i * 4))) return false;
    return true;
}
inline bool PlainBool(const BYTE* b) { return *b < 2; }

template <class T> const T& As(const BYTE* e) { return *reinterpret_cast<const T*>(e); }
template <class T> T& As(BYTE* e) { return *reinterpret_cast<T*>(e); }
inline void NothingToDo(const Table&, BYTE*) {}

inline bool Within(const void* p, int count, float most) {
    for (int i = 0; i < count; ++i)
        if (!(fabsf(Rd<float>(p, static_cast<size_t>(i) * 4)) <= most)) return false;
    return true;
}
inline bool GoodBlock(const Step& s) {
    auto nothing = [&](int from, int to) {
        for (int i = from; i < to; ++i)
            if (s.raw[i]) return false;
        return true;
    };
    if (s.kind == kOneTime || s.kind == kLasting) {
        for (const auto& gap : kContactGaps)
            if (!nothing(gap.at, gap.at + gap.size)) return false;
        return nothing(0, 0x10) && nothing(0x98, 0xA0) && Rd<uint32_t>(s.raw, 0xA0) == 0xFFFFFFFF && nothing(0xB0, 0xD0) && s.raw[0xD0] < 2 && s.raw[0xD1] < 2 && nothing(0xD2, 0xD4) && Within(s.raw + 0x20, 16, 1e6f);
    }
    if (s.kind != kRipples) return nothing(0, 0xE0);
    for (int i = 0; i < 6; ++i)
        if (!(fabs(Rd<double>(s.raw, i * 8)) < 1e6)) return false;
    return Within(s.raw + 0x30, 4, 1e4f) && Rd<float>(s.raw, 0x40) >= 0 && Rd<float>(s.raw, 0x40) <= 1000 && Within(s.raw + 0x44, 1, 1e4f) && nothing(0x48, 0xE0);
}
inline bool GoodStep(const Steps& all, const Step& s) {
    bool ok = s.kind > kNone && s.kind < kKindsOfStep && s.numbers >= 0 && s.numbers <= kNumbers && Within(s.pos, 4, 1e6f) && Within(s.normal, 8, 1e4f) && Within(s.move, 4, 1e4f) &&
              PlainBool(reinterpret_cast<const BYTE*>(&s.fresh));
    for (int i = 0; ok && i < s.numbers; ++i) ok = s.name[i] < kNumberNames && all.name[s.name[i]][0] && NumberKind(static_cast<BYTE>(s.value[i])) && !(s.value[i] & 0xFFFFFF00);
    return ok && GoodBlock(s);
}
inline bool GoodLight(const BYTE* l) { return AllFinite(l, 4) && l[0x10] < 2 && !l[0x11] && !l[0x12] && !l[0x13] && AllFinite(l + 0x14, 1); }
inline bool GoodEffectPlace(const EffectPlace& p) {
    return AllFinite(p.place, 16) && GoodLight(p.light) && fabs(Rd<double>(p.seen, 0)) < 1e5 && fabs(Rd<double>(p.seen, 8)) < 1e5 && fabs(Rd<double>(p.seen, 16)) < 1e5 && AllFinite(p.seen + 24, 9) &&
           p.off < 2;
}
inline bool GoodEffect(const Effect& f) {
    bool ok = !None(f.recipe) && f.slot >= kSam && f.slot < kPieces && f.start > 0 && f.places > 0 && PlainBool(reinterpret_cast<const BYTE*>(&f.in_world));
    ok = ok && Within(f.tint, 6, 1e4f) && f.set[0] < 2 && f.set[1] < 2 && f.set[2] < 2;
    for (int i = 0; ok && i < f.places && i < kEffectPlaces; ++i) ok = GoodEffectPlace(f.place[static_cast<unsigned>(f.places - 1 - i) % kEffectPlaces]);
    return ok;
}

inline void SetSkyTable(Tables* all, const TableSet& in);
inline void SetBuildTable(Tables* all, const TableSet& in);
inline void SetPeopleTable(Tables* all, const TableSet& in);
inline void SetNoticedTable(Tables* all, const TableSet& in);
inline void SetNameTable(Tables* all, const TableSet& in);
inline void SetKickTable(Tables* all, const TableSet& in);
inline void SetSpotTable(Tables* all, const TableSet& in);
inline void SetDoorTable(Tables* all, const TableSet& in);
inline void SetVisitTable(Tables* all, const TableSet& in);
inline void SetHarmTable(Tables* all, const TableSet& in);
inline void SetPuppetTable(Tables* all, const TableSet& in);
inline void SetHurtTable(Tables* all, const TableSet& in);
inline void SetOwnerTable(Tables* all, const TableSet& in);
inline void SetHappenTable(Tables* all, const TableSet& in);
inline void SetWearTable(Tables* all, const TableSet& in);
inline void SetShipTable(Tables* all, const TableSet& in);
inline void SetShipOneTable(Tables* all, const TableSet& in);
inline void SetRopeTable(Tables* all, const TableSet& in);
inline void SetRideTable(Tables* all, const TableSet& in);
inline void SetBlowTable(Tables* all, const TableSet& in);
inline void SetSeatTable(Tables* all, const TableSet& in);
inline void SetCargoTables(Tables* all, const TableSet& in);
inline void SetFoundTable(Tables* all, const TableSet& in);
inline void SetRoadTable(Tables* all, const TableSet& in);
inline void SetLeadTable(Tables* all, const TableSet& in);
inline void SetCrewTable(Tables* all, const TableSet& in);
inline void SetVolleyTable(Tables* all, const TableSet& in);
inline void SetMurmurTable(Tables* all, const TableSet& in);
inline void SetSceneLampTable(Tables* all, const TableSet& in);
inline void SetTrainTable(Tables* all, const TableSet& in);
inline void SetGradeTable(Tables* all, const TableSet& in);
inline void SetStrangerTable(Tables* all, const TableSet& in);
inline void SetBtTable(Tables* all, const TableSet& in);
inline void SetCraterTable(Tables* all, const TableSet& in);
inline void SetCatcherTables(Tables* all, const TableSet& in);
inline void SetEwTable(Tables* all, const TableSet& in);
inline void SetSceneTable(Tables* all, const TableSet& in);
inline void SetCoffinTable(Tables* all, const TableSet& in);
inline void SetFactTable(Tables* all, const TableSet& in);
inline void SetMarkTable(Tables* all, const TableSet& in);
inline void SetRideLikeTable(Tables* all, const TableSet& in);
inline void SetTarTable(Tables* all, const TableSet& in);
inline void SetBodyTable(Tables* all, const TableSet& in);
constexpr int kListsBuilt = 64;
constexpr bool NobodysList(int i) { return (i >= 35 && i <= 36) || (i >= 51 && i <= 55) || (i >= 57 && i <= 58); }
inline bool ListsAreReal(const TableSet& in);
inline int ListsMissing(const Tables& all) {
    int missing = 0;
    for (int i = 0; i < kListsBuilt; ++i)
        if (!NobodysList(i) && (i >= all.tables || !all.table[i].fields) && !missing++) Event("line: LIST %d IS MISSING: what it carries never crosses", i);
    return missing;
}
inline void SetTables(Tables* all, const TableSet& in) {
    Table* t = all->table;
    auto path = [](Table& a, int at, int each, int room, int count) { a.path_at = at, a.path_each = each, a.path_room = room, a.count_at = count; };
    t[0].first = reinterpret_cast<BYTE*>(in.steps->name), t[0].stride = 48, t[0].slots = kNumberNames, t[0].field = kNameFields, t[0].fields = 1, t[0].with = in.steps;
    t[0].log = t[0].whole = true;
    t[0].newest = [](const Table& a) { return static_cast<LONG>(static_cast<Steps*>(a.with)->names); };
    t[0].empty = [](const Table& a) { static_cast<Steps*>(a.with)->names = 0, memset(a.first, 0, static_cast<size_t>(a.slots) * 48); };
    t[0].begin = NothingToDo, t[0].end = [](const Table&, BYTE* e) { memset(e, 0, 48); };
    t[0].good = [](const Table&, const BYTE* e) { return e[0] && !e[47]; };
    t[0].ready = [](const Table& a, BYTE*, uint64_t key) { static_cast<Steps*>(a.with)->names = static_cast<int>(key) + 1; };
    t[1].first = reinterpret_cast<BYTE*>(in.steps->ring), t[1].stride = sizeof(Step), t[1].slots = kSteps, t[1].field = kStepFields, t[1].fields = ARRAYSIZE(kStepFields);
    t[1].log = true, t[1].with = in.steps;
    t[1].newest = [](const Table& a) { return static_cast<LONG>(static_cast<Steps*>(a.with)->written); };
    t[1].begin = NothingToDo;
    t[1].good = [](const Table& a, const BYTE* e) { return GoodStep(*static_cast<Steps*>(a.with), As<Step>(e)); };
    t[1].ready = [](const Table& a, BYTE* e, uint64_t key) {
        As<Step>(e).played = As<Step>(e).kind == kNone;
        MemoryBarrier();
        static_cast<Steps*>(a.with)->written = static_cast<LONG>(key) + 1;
    };
    t[1].end = [](const Table&, BYTE* e) { As<Step>(e).played = true, As<Step>(e).kind = kNone, As<Step>(e).numbers = 0; };
    t[1].empty = [](const Table& a) {
        Steps& s = *static_cast<Steps*>(a.with);
        for (Step& one : s.ring) one.played = true;
        memset(s.missed, 0, sizeof(s.missed));
        s.written = s.from = 0;
    };
    t[2].first = reinterpret_cast<BYTE*>(in.sounds), t[2].stride = sizeof(SoundNote), t[2].slots = kNotes, t[2].field = kSoundFields, t[2].fields = ARRAYSIZE(kSoundFields);
    t[2].live = [](const Table&, const BYTE* e, int, uint64_t* key) {
        const SoundNote& n = As<SoundNote>(e);
        *key = static_cast<uint64_t>(n.sent.start) ^ n.sent.sound.lo;
        return n.state == 2;
    };
    t[2].begin = [](const Table&, BYTE* e) { SoundNote& n = As<SoundNote>(e); n.state = 1, n.inst = nullptr, n.played = n.waited = n.missed = n.begun = false, n.id = -1, n.tried = 0, n.barred = 0, n.reach = 0; };
    t[2].good = [](const Table&, const BYTE* e) {
        const SoundSent& s = As<SoundNote>(e).sent;
        const float* m = reinterpret_cast<const float*>(s.joint + 0x10);
        bool sane = AllFinite(s.joint + 0x10, 16);
        for (int i = 0; sane && i < 12; ++i) sane = fabsf(m[i]) <= 16;
        sane = sane && m[12] * m[12] + m[13] * m[13] + m[14] * m[14] <= kSoundFar * kSoundFar;
        return s.start > 0 && s.stop >= 0 && !None(s.sound) && PlainBool(reinterpret_cast<const BYTE*>(&s.loop)) && s.voice <= kGroan && sane &&
               !(s.who & ~(kByPlayer | kByThing)) &&
               PlainBool(&s.made) && (s.loop || !s.made) && s.thing >= 0;
    };
    t[2].ready = [](const Table&, BYTE* e, uint64_t) { MemoryBarrier(), As<SoundNote>(e).state = 2; };
    t[2].end = [](const Table&, BYTE* e) { EndHisNote(As<SoundNote>(e)); };
    t[3].first = reinterpret_cast<BYTE*>(in.effects), t[3].stride = sizeof(Effect), t[3].slots = kEffects, t[3].field = kEffectFields, t[3].fields = ARRAYSIZE(kEffectFields);
    path(t[3], offsetof(Effect, place), sizeof(EffectPlace), kEffectPlaces, offsetof(Effect, places));
    t[3].live = [](const Table&, const BYTE* e, int, uint64_t* key) {
        const Effect& f = As<Effect>(e);
        *key = static_cast<uint64_t>(f.start) ^ f.recipe.lo ^ f.id[0];
        return f.used && f.places > 0;
    };
    t[3].begin = [](const Table&, BYTE* e) { memset(e, 0, offsetof(Effect, recipe)); };
    t[3].good = [](const Table&, const BYTE* e) { return GoodEffect(As<Effect>(e)); };
    t[3].ready = [](const Table&, BYTE* e, uint64_t) { As<Effect>(e).used = true; };
    t[3].end = [](const Table&, BYTE* e) {
        Effect& f = As<Effect>(e);
        if (f.used && f.his) {
            BYTE* on = f.slot == kSam ? (BodyAlive() ? g_body.entity : nullptr) : f.slot >= 0 && f.slot < kPieces && PieceAlive(g_items.piece[f.slot]) ? g_items.piece[f.slot].entity : nullptr;
            if (on && on == f.on && HasPart(on, f.his, f.his_id)) RemoveEffect(&f, on, true);
            else OffTheBoard(&f);
        }
        f.his = f.on = nullptr, f.used = false;
    };
    t[4].first = reinterpret_cast<BYTE*>(in.moves), t[4].stride = sizeof(FxNote), t[4].slots = kFx, t[4].field = kMoveFields, t[4].fields = ARRAYSIZE(kMoveFields);
    path(t[4], offsetof(FxNote, place), sizeof(FxNote::place[0]), kFxPath, offsetof(FxNote, places));
    t[4].live = [](const Table&, const BYTE* e, int, uint64_t* key) {
        const FxNote& n = As<FxNote>(e);
        *key = static_cast<uint64_t>(n.start) ^ n.recipe.lo;
        return n.state == 2;
    };
    t[4].begin = [](const Table&, BYTE* e) { FxNote& n = As<FxNote>(e); n.state = 1, n.source = n.mine = nullptr, n.played = n.missed = n.begun = false, n.places = 0, n.heard = 0; };
    t[4].good = [](const Table&, const BYTE* e) {
        const FxNote& n = As<FxNote>(e);
        bool ok = n.start > 0 && n.stop >= 0 && n.places >= 0 && !None(n.recipe) && Within(&n.rate, 1, 1e4f) && Within(&n.size, 1, 1e4f) && n.line < 2 && n.cut < 2;
        for (int i = 0; ok && i < n.places && i < kFxPath; ++i) {
            const BYTE* at = n.place[static_cast<unsigned>(n.places - 1 - i) % kFxPath].at;
            ok = fabs(Rd<double>(at, 0)) < 1e6 && fabs(Rd<double>(at, 8)) < 1e6 && fabs(Rd<double>(at, 16)) < 1e6 && AllFinite(at + 24, 9);
            ok = ok && Within(&n.place[static_cast<unsigned>(n.places - 1 - i) % kFxPath].size, 1, 1e4f);
        }
        return ok;
    };
    t[4].ready = [](const Table&, BYTE* e, uint64_t) { MemoryBarrier(), As<FxNote>(e).state = 2; };
    t[4].end = [](const Table&, BYTE* e) { if (As<FxNote>(e).state == 2) FadeFx(&As<FxNote>(e)); As<FxNote>(e).state = 0; };
    t[5].first = reinterpret_cast<BYTE*>(in.pieces), t[5].stride = sizeof(Piece), t[5].slots = kPieces, t[5].field = kPieceFields, t[5].fields = ARRAYSIZE(kPieceFields);
    t[5].live = [](const Table&, const BYTE* e, int, uint64_t* key) { return *key = static_cast<uint64_t>(As<Piece>(e).id), As<Piece>(e).used; };
    t[5].begin = [](const Table&, BYTE* e) { memset(e + offsetof(Piece, source), 0, sizeof(Piece) - offsetof(Piece, source)); };
    t[5].good = [](const Table&, const BYTE* e) {
        const Piece& q = As<Piece>(e);
        return !None(q.model_res) && q.id > 0 && q.variations >= 0 && q.variations <= 4 && q.parts > 0 && q.parts <= kPieceParts && q.joints >= 0 && q.joints <= kPieceJoints && q.mark >= -1 && (q.mark < 0 ? 0 : q.mark & ~kHoloMark) <= 7 && q.loose >= 0 && (q.ride == 0 || q.ride == 1) &&
               fabsf(q.size[0]) <= 20 && fabsf(q.size[1]) <= 20 && fabsf(q.size[2]) <= 20 && fabsf(q.size[3]) <= 20;
    };
    t[5].ready = [](const Table&, BYTE* e, uint64_t) { As<Piece>(e).used = true; };
    t[5].end = [](const Table&, BYTE* e) { if (As<Piece>(e).used) Bury(&As<Piece>(e)); As<Piece>(e).used = false; };
    all->tables = 6;
    if (!in.lamps || !in.looks || !in.curtains || !in.shells) return;
    all->tables = 13;
    t[6].first = reinterpret_cast<BYTE*>(in.lamps->light), t[6].stride = sizeof(Light), t[6].slots = kLights, t[6].field = kLampFields, t[6].fields = 1, t[6].with = in.lamps;
    t[6].live = [](const Table& a, const BYTE* e, int slot, uint64_t* key) {
        const Light& l = As<Light>(e);
        return *key = l.recipe.lo ^ l.recipe.hi, slot < static_cast<Lights*>(a.with)->count && !None(l.recipe);
    };
    t[6].begin = [](const Table&, BYTE* e) { As<Light>(e) = {}; };
    t[6].good = [](const Table&, const BYTE* e) { return !None(As<Light>(e).recipe); };
    t[6].ready = [](const Table& a, BYTE* e, uint64_t) {
        Lights& all_of = *static_cast<Lights*>(a.with);
        if (const int n = static_cast<int>(&As<Light>(e) - all_of.light) + 1; n > all_of.count) all_of.count = n;
    };
    t[6].end = [](const Table&, BYTE* e) { As<Light>(e) = {}; };
    t[7].first = reinterpret_cast<BYTE*>(&in.looks->look), t[7].stride = sizeof(Look), t[7].slots = 1, t[7].field = kLookFields, t[7].fields = 1;
    t[7].live = [](const Table&, const BYTE* e, int, uint64_t* key) { return *key = 1, As<Look>(e).known; };
    t[7].begin = NothingToDo;
    t[7].good = [](const Table&, const BYTE* e) {
        const Look& l = As<Look>(e);
        const BYTE* from = l.worn;
        bool ok = !None(l.suit) && !None(l.unit) && Within(&l.colour, 1, 1e4f) && l.type < kModelTypes && l.hidden < 16 && l.booted < 2 && l.skeleton_on < 2;
        for (const auto& f : kWorn) ok = ok && GoodWorn(from, f.bytes, f.number), from += f.bytes;
        return ok;
    };
    t[7].ready = [](const Table&, BYTE* e, uint64_t) { As<Look>(e).known = true; };
    t[7].end = [](const Table&, BYTE* e) { As<Look>(e).known = false; };
    t[8].first = reinterpret_cast<BYTE*>(in.looks->shade), t[8].stride = sizeof(Shade), t[8].slots = kShades, t[8].field = kShadeFields, t[8].fields = 1;
    t[8].live = [](const Table&, const BYTE* e, int, uint64_t* key) {
        const Shade& s = As<Shade>(e);
        return *key = (static_cast<uint64_t>(s.part) << 32 | s.name) ^ static_cast<uint64_t>(s.id) << 20 ^ static_cast<uint64_t>(s.slot + 1) << 52, s.used;
    };
    t[8].begin = [](const Table&, BYTE* e) { As<Shade>(e) = {}; };
    t[8].good = [](const Table&, const BYTE* e) {
        const Shade& s = As<Shade>(e);
        return s.slot >= kSam && s.slot < kPieces && s.count >= 1 && s.count <= 4 && AllFinite(s.value, 4) && (s.slot != kSam || BodyNumber(s.name));
    };
    t[8].ready = [](const Table&, BYTE* e, uint64_t) { As<Shade>(e).used = true; };
    t[8].end = [](const Table&, BYTE* e) { As<Shade>(e).used = false; };
    t[9].first = reinterpret_cast<BYTE*>(in.looks->tint), t[9].stride = sizeof(Tint), t[9].slots = kTints, t[9].field = kTintFields, t[9].fields = 1;
    t[9].live = [](const Table&, const BYTE* e, int, uint64_t* key) {
        const Tint& c = As<Tint>(e);
        return *key = static_cast<uint64_t>(c.id) << 32 ^ static_cast<uint64_t>(c.slot + 1) << 8 ^ static_cast<uint64_t>(c.lamp), c.used;
    };
    t[9].begin = [](const Table&, BYTE* e) { As<Tint>(e) = {}; };
    t[9].good = [](const Table&, const BYTE* e) { const Tint& c = As<Tint>(e); return c.slot >= kSam && c.slot < kPieces && c.lamp >= 0 && c.lamp < kLights && Within(c.bytes + 2, 4, 1e6f); };
    t[9].ready = [](const Table&, BYTE* e, uint64_t) { As<Tint>(e).used = true; };
    t[9].end = [](const Table&, BYTE* e) { As<Tint>(e).used = false; };
    t[10].first = reinterpret_cast<BYTE*>(in.looks->tone), t[10].stride = sizeof(Tone), t[10].slots = kTones, t[10].field = kToneFields, t[10].fields = 2;
    t[10].live = [](const Table&, const BYTE* e, int, uint64_t* key) {
        *key = 7;
        for (const char* c = As<Tone>(e).name; As<Tone>(e).used && *c; ++c) *key = *key * 131 + static_cast<BYTE>(*c);
        return As<Tone>(e).used;
    };
    t[10].begin = [](const Table&, BYTE* e) { As<Tone>(e) = {}; };
    t[10].good = [](const Table&, const BYTE* e) {
        const Tone& c = As<Tone>(e);
        bool ok = c.name[0] == 'S' && !c.name[sizeof(c.name) - 1] && (c.whole == 0 || c.whole == 1) && (c.whole || Finite(Rd<float>(reinterpret_cast<const BYTE*>(&c.value), 0)));
        for (int i = 0; ok && c.name[i]; ++i) ok = c.name[i] > 32 && c.name[i] < 127;
        return ok;
    };
    t[10].ready = [](const Table&, BYTE* e, uint64_t) { As<Tone>(e).used = true; };
    t[10].end = [](const Table&, BYTE* e) { As<Tone>(e).used = false; };
    t[11].first = reinterpret_cast<BYTE*>(in.curtains), t[11].stride = sizeof(Curtain), t[11].slots = kCurtains, t[11].field = kCurtainFields, t[11].fields = ARRAYSIZE(kCurtainFields);
    t[11].live = [](const Table&, const BYTE* e, int, uint64_t* key) {
        const Curtain& c = As<Curtain>(e);
        return *key = static_cast<uint64_t>(c.start) ^ c.recipe.lo ^ c.sheet, c.state == 2;
    };
    t[11].begin = [](const Table&, BYTE* e) { Curtain& c = As<Curtain>(e); c.state = 1, c.scanner = c.his = nullptr, c.back = 0; };
    t[11].good = [](const Table&, const BYTE* e) {
        const Curtain& c = As<Curtain>(e);
        return (!None(c.recipe) || c.sheet) && !None(c.kind) && c.start > 0 && fabs(c.at[0]) < 1e6 && fabs(c.at[1]) < 1e6 && fabs(c.at[2]) < 1e6 && c.in_world < 2 &&
               AllFinite(c.place, 16) && AllFinite(c.world, 16);
    };
    t[11].ready = [](const Table&, BYTE* e, uint64_t) { MemoryBarrier(), As<Curtain>(e).state = 2; };
    t[11].end = [](const Table&, BYTE* e) { Curtain& c = As<Curtain>(e); c.scanner = c.his = nullptr, c.state = c.back ? 3 : 0; };
    t[12].first = reinterpret_cast<BYTE*>(in.shells), t[12].stride = sizeof(Shell), t[12].slots = kShells, t[12].field = kShellFields, t[12].fields = ARRAYSIZE(kShellFields);
    t[12].live = [](const Table&, const BYTE* e, int slot, uint64_t* key) { return *key = static_cast<uint64_t>(As<Shell>(e).start) ^ static_cast<uint64_t>(slot + 1) << 56, As<Shell>(e).state == 2; };
    t[12].begin = [](const Table&, BYTE* e) { As<Shell>(e).state = 1, As<Shell>(e).played = false; };
    t[12].good = [](const Table&, const BYTE* e) { return GoodShell(As<Shell>(e)); };
    t[12].ready = [](const Table&, BYTE* e, uint64_t) { MemoryBarrier(), As<Shell>(e).state = 2; };
    t[12].end = [](const Table&, BYTE* e) { As<Shell>(e).played = true, As<Shell>(e).state = 0; };
    if (!in.filed) return;
    all->tables = 14;
    t[13].first = reinterpret_cast<BYTE*>(in.filed->place), t[13].stride = sizeof(Filed), t[13].slots = kFiled, t[13].field = kFiledFields, t[13].fields = 1, t[13].with = in.filed;
    t[13].live = [](const Table&, const BYTE* e, int, uint64_t* key) {
        const Filed& p = As<Filed>(e);
        return *key = p.id.lo ^ (p.id.hi * 0x9E3779B97F4A7C15ull) ^ (static_cast<uint64_t>(p.file) << 32 | p.number), p.used;
    };
    t[13].begin = [](const Table&, BYTE* e) { As<Filed>(e).id = {}, As<Filed>(e).file = As<Filed>(e).number = 0; };
    t[13].good = [](const Table&, const BYTE* e) { return !None(As<Filed>(e).id) && As<Filed>(e).number < 1u << 24; };
    t[13].ready = [](const Table& a, BYTE* e, uint64_t) { FiledIn(static_cast<Filings*>(a.with), static_cast<int>((e - a.first) / a.stride)), Unrefuse(As<Filed>(e).id); };
    t[13].end = [](const Table& a, BYTE* e) { FiledOut(static_cast<Filings*>(a.with), static_cast<int>((e - a.first) / a.stride)); };
    SetStreamTable(all, in.streams ? in.streams : in.shells == g_shots.his ? g_streams.his : nullptr);
    SetSkyTable(all, in);
    SetBuildTable(all, in);
    SetPeopleTable(all, in);
    SetNameTable(all, in);
    SetHarmTable(all, in);
    SetNoticedTable(all, in);
    SetPuppetTable(all, in);
    SetShipOneTable(all, in);
    SetWearTable(all, in);
    SetHappenTable(all, in);
    SetRoadTable(all, in);
    SetLeadTable(all, in);
    SetOwnerTable(all, in);
    SetShipTable(all, in);
    SetHurtTable(all, in);
    SetRopeTable(all, in);
    SetCargoTables(all, in);
    SetFoundTable(all, in);
    SetEwTable(all, in);
    SetCoffinTable(all, in);
    SetFactTable(all, in);
    SetRideTable(all, in);
    SetBlowTable(all, in);
    SetSeatTable(all, in);
    SetMarkTable(all, in);
    SetRideLikeTable(all, in);
    SetKickTable(all, in);
    SetVolleyTable(all, in);
    SetBtTable(all, in);
    SetCraterTable(all, in);
    SetCatcherTables(all, in);
    SetTarTable(all, in);
    SetMurmurTable(all, in);
    SetSceneLampTable(all, in);
    SetTrainTable(all, in);
    SetBodyTable(all, in);
    SetSceneTable(all, in);
    SetGradeTable(all, in);
    SetSpotTable(all, in);
    SetDoorTable(all, in);
    SetVisitTable(all, in);
    SetCrewTable(all, in);
    SetStrangerTable(all, in);
    if (ListsAreReal(in)) ListsMissing(*all);
}
}
