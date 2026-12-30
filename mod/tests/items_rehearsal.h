#pragma once
#include <initializer_list>

struct Thing {
    alignas(16) BYTE e[0x5800], model[0x600], art[0x100], face[0x300], face_own[0x100], store[0x80], look[0x28 * 4], var_comp[0x40], list[0x20];
    BYTE part[64 * 0x140], record[64 * kRecordBytes];
    float joint[256 * 12], value[173];
    WeakPtr* weak;
    bool gone;
};
static Thing g_t[80], g_tsam, g_techo;
static int g_tn = 0, g_t_made = 0, g_t_removed = 0, g_t_place = 0, g_t_wrong = 0, g_t_look = 0, g_t_want = 0;
static float g_t_value = 0;
alignas(16) static BYTE g_skeleton[0x40], g_bones[256 * 0x20];
static int g_t_switched = 0;
alignas(16) static BYTE g_t_blank[0x100], g_r[16][0x80];

static uint64_t U(const void* p) { return reinterpret_cast<uint64_t>(p); }
static Thing* TOf(const void* p) {
    for (Thing& t : g_t)
        if (p == t.e || p == t.model || p == t.art) return &t;
    return nullptr;
}
static void TModel(Thing* t, BYTE* res) {
    const int parts = Rd<int>(res, 0x60), joints = Rd<int>(res, 0x64);
    Put(t->model, 0, U(g_img + kSkinnedModelVtable)), Put(t->model, 0x30, U(res)), Put(t->model, 0x48, U(t->e));
    memcpy(t->model + 0x58, &parts, 4);
    Put(t->model, 0x60, U(t->part));
    Put(t->e, 0xC8, U(t->model));
    if (Rd<BYTE*>(res, 0) == g_img + kPlainModelResource) {
        Put(t->model, 0, U(g_img + kPlainModelVtable)), memset(t->model + 0xD0, 0xDD, 0x180);
        return;
    }
    Put(t->model, 0xD0 + 0x30, U(t->joint)), Put(t->model, 0xD0 + 0x38, U(t->joint + joints * 12));
    Put(t->model, 0xD0 + 0x20, U(g_skeleton)), Put(g_skeleton, 0x38, U(g_bones));
    const int16_t none = -1;
    memcpy(g_bones + 0x1C, &none, 2);
}
static void TArt(Thing* t, BYTE* res) {
    Put(t->art, 0, U(g_img + kArtPartsComponentVtable)), Put(t->art, 0x30, U(res));
    Put(t->e, 0xD8, U(t->art));
    const int parts = Rd<int>(res - 0x80, 0x60);
    for (int i = 0; i < parts && i < 64; ++i) {
        Put(t->record, i * kRecordBytes + 8, U(t->e)), memcpy(t->record + i * kRecordBytes + 0x28, &i, 4);
        t->record[i * kRecordBytes + 0x2C] = 1;
    }
    memcpy(t->art + 0x50, &parts, 4), Put(t->art, 0x58, U(t->record));
    if (!res[0x68]) return;
    Put(t->art, 0x98, U(t->face));
    Put(t->face, 0, U(g_img + kFaceVtable)), Put(t->face, 0x48, U(t->face_own)), Put(t->face_own, 0x80, U(t->e));
    Put(t->face, 0x178, U(t->value)), Put(t->face, 0x180, U(t->value + 173));
    Put(t->face, 0xE0 + 0x98, U(t->value)), Put(t->face, 0xE0 + 0xA0, U(t->value + 173));
}
static void TPlace(BYTE* e, double x, double y, double z, float a) {
    const float r[9] = {cosf(a), sinf(a), 0, -sinf(a), cosf(a), 0, 0, 0, 1};
    PutD(e, 0xE8, x), PutD(e, 0xF0, y), PutD(e, 0xF8, z);
    memcpy(e + 0x100, r, 36);
}
static void THang(Thing* parent, Thing* child) { Put(child->e, 0x90, Rd<uint64_t>(parent->e, 0x88)), Put(parent->e, 0x88, U(child->e)); }

static BYTE* TMake(const BYTE* rtti) {
    if (rtti != g_img + kRttiEntityResource) ++g_t_wrong;
    memset(g_t_blank, 0, sizeof(g_t_blank));
    g_t_blank[0x37] = 1;
    return Put(g_t_blank, 0, U(g_img + kEntityResourceVtable)), g_t_blank;
}
static void TTables(BYTE* r) { g_t_wrong += r != g_t_blank || Rd<int>(r, 8) != 1 || r[0x20] != 6 || r[0x37]; }
static BYTE* TCreate(BYTE* res, const void*, const void*) {
    g_t_wrong += res != g_t_blank;
    Thing* t = &g_t[g_tn++];
    memset(static_cast<void*>(t), 0, sizeof(*t));
    Put(t->e, 0, U(g_img + kItemVtables[0]));
    return ++g_t_made, t->e;
}
static void TWeak(WeakPtr* w, BYTE* target) {
    for (Thing& t : g_t)
        if (w->target && t.weak == w) t.weak = nullptr;
    w->target = target;
    if (target) TOf(target - 0x20)->weak = w;
}
static void TInit(BYTE* e, void* a, uint8_t b, uint8_t c, uint8_t d) { g_t_wrong += !TOf(e) || a || b || c != 2 || d != 0xFF || e[0x22E] != 1 || !TOf(e)->weak; }
static BYTE g_t_fade[0x70];
static int g_t_faded = 0;
static void TAddPart(BYTE* e, BYTE* res) {
    if (res == g_t_fade) return void((g_t_faded += Rd<BYTE*>(e, 0x80) == g_techo.e ? 1 : 1000, g_t_wrong += Rd<int>(res, 8) < 2));
    g_t_wrong += Rd<int>(res, 8) < 2, TModel(TOf(e), res);
}
static void TSwap(BYTE* e, BYTE* art) { g_t_wrong += Rd<int>(art, 8) < 2 || !Rd<void*>(e, 0xC8), TArt(TOf(e), art); }
static void* TVariation(BYTE* e, BYTE* v) { return g_t_wrong += !Rd<void*>(e, 0xD8) || Rd<int>(v, 8) < 2, TOf(e)->e[0x2B0] = 1, nullptr; }
static void TSettle() {
    static double last[ARRAYSIZE(g_t)][3];
    for (int i = 0; i < static_cast<int>(ARRAYSIZE(g_t)); ++i) {
        const uint64_t was = Rd<uint64_t>(g_t[i].e, 0x98);
        if (was & 0x8000000) Put(g_t[i].e, 0x98, memcmp(last[i], g_t[i].e + 0xE8, 24) ? was | 1 : was & ~1ull);
        memcpy(last[i], g_t[i].e + 0xE8, 24);
    }
}
static uint8_t TAdd(void*, BYTE* e, uint32_t no_collision) { return g_t_wrong += no_collision != 1, Put(e, 0x98, Rd<uint64_t>(e, 0x98) | 0x8000001 | 2), uint8_t{1}; }
static void TShow(BYTE* e, uint8_t on) { Put(e, 0x98, on ? Rd<uint64_t>(e, 0x98) | 2 : Rd<uint64_t>(e, 0x98) & ~2ull); }
static void TShadow(BYTE* e, uint8_t on, uint8_t kids) { g_t_wrong += !on || kids != 1, e[0x22F] = 1; }
static void TRemove(void* em, BYTE* e, uint32_t a, uint32_t b) {
    g_t_wrong += em != g_em || a || b != 1 || !TOf(e) || TOf(e)->gone;
    TOf(e)->gone = true, ++g_t_removed;
}
static void TDestroy() {
    for (Thing& t : g_t)
        if (t.gone && t.weak) t.weak->target = nullptr, t.weak = nullptr;
}
static void TRelease(BYTE* r) { g_t_wrong += Rd<int>(r, 8) < 2, InterlockedDecrement(reinterpret_cast<volatile LONG*>(r + 8)); }
static void TPlaceAt(BYTE* e, const BYTE* at) { memcpy(e + 0xE8, at, 0x40), ++g_t_place; }
static void TWant(BYTE*) { ++g_t_want; }
static void TSwitch(BYTE* record, uint8_t on) {
    Thing* t = nullptr;
    for (Thing& x : g_t)
        if (record >= x.record && record < x.record + sizeof(x.record)) t = &x;
    if (record >= g_techo.record && record < g_techo.record + sizeof(g_techo.record)) t = &g_techo;
    g_t_wrong += !t || Rd<BYTE*>(record, 8) != t->e, record[0x2C] = on, ++g_t_switched;
}
static void TParent(BYTE* child, BYTE* parent, int mode) {
    g_t_wrong += !TOf(child) || parent != g_techo.e || mode != 1 || !(Rd<uint64_t>(child, 0x98) & 0x8000000);
    Put(child, 0x80, U(parent));
}
static void TFlag(BYTE* e, uint8_t v) { g_t_wrong += !TOf(e) || v != 1 || Rd<BYTE*>(e, 0x80) != g_techo.e; }
static bool TValue(BYTE* art, const uint32_t* name, const float* v, int n, const uint32_t* part) {
    return g_t_wrong += !TOf(art) || n != 1 || *name != 0x32D5AE44 || *part != 0, g_t_value = v[0], ++g_t_look, true;
}
static void* TFind(BYTE* at, const BYTE* type) {
    if (type == g_img + kTypeShaderValues) return Rd<void*>(at - 0xA0, 0x2B8);
    if (type == g_img + kTypePaint) return Rd<void*>(at - 0xA0, 0x2000);
    if (type == g_img + kTypeFade) return Rd<void*>(at - 0xA0, 0x2010);
    if (type == g_img + kTypeController) return Rd<void*>(at - 0xA0, 0x2018);
    if (type == g_img + kTypeSounds) return Rd<void*>(at - 0xA0, 0x2008);
    if (type == g_img + kTypeEquipment) return Rd<void*>(at - 0xA0, 0x2020);
    if (type == g_img + kTypePlayerPart) return Rd<void*>(at - 0xA0, 0x2028);
    return nullptr;
}
static void TMatrices(BYTE*, int from, int) { g_t_wrong += from != 0; }

static Thing* TItem(Thing* parent, int res, uint32_t vtable, bool visible) {
    Thing* t = &g_t[g_tn++];
    Put(t->e, 0, U(g_img + vtable)), Put(t->e, 0x98, visible ? 0x8000003 : 0x8000001);
    TModel(t, g_r[res]), TArt(t, g_r[res + 1]);
    THang(parent, t);
    memcpy(t->e + 0xE8, g_tsam.e + 0xE8, 24);
    return t;
}
static void SeenAt(const BYTE* e, double* at) {
    const float *turn = reinterpret_cast<const float*>(e + 0x100), *j = TOf(e)->joint;
    for (int i = 0; i < 3; ++i) at[i] = Rd<double>(e, 0xE8 + i * 8) + j[4] * turn[i] + j[5] * turn[3 + i] + j[6] * turn[6 + i];
}
static BYTE* g_t_launched = nullptr;
static BYTE* TLaunch(const BYTE*) { return g_t_launched; }
static void TBola(BYTE*, void*) {}
static int PiecesShown() {
    int n = 0;
    for (const Piece& q : g_items.piece) n += q.entity && (Rd<uint64_t>(q.entity, 0x98) & 2);
    return n;
}
static Piece* PieceOf(const Thing* t) {
    for (Piece& q : g_items.piece)
        if (q.used && q.source == t->e) return &q;
    return nullptr;
}
static void RunJobs() {
    for (Piece& q : g_items.piece)
        if (q.model) PieceAnimated(q.model);
}

alignas(16) static BYTE g_l_res[5][0x180], g_l_comp[8][0x200], g_l_list[2][0x80];
static int g_l_made = 0, g_l_removed = 0;
static void LAdd(BYTE* e, BYTE* res) {
    BYTE* c = g_l_comp[5 + g_l_made++ % 3];
    memset(c, 0, 0x200);
    Put(c, 0, U(g_img + kLampVtable)), Put(c, 0x30, U(res));
    const int n = Rd<int>(e, 0xA0), more = n + 1;
    Put(Rd<BYTE*>(e, 0xA8), n * 8, U(c)), memcpy(e + 0xA0, &more, 4);
}
static int g_e_deleted = 0;
static void ECount(BYTE* c, int by) {
    BYTE* r = Rd<BYTE*>(c, 0x30);
    const LONG old = InterlockedExchangeAdd(reinterpret_cast<volatile LONG*>(r + 8), by);
    g_e_deleted += by < 0 && (old & 0x3FFFFF) == 1;
}
static void LRemove(BYTE* e, BYTE* c, uint8_t now) {
    if (e == g_techo.e && Rd<BYTE*>(c, 0) == g_img + kEffectVtable) ECount(c, -1);
    const int n = Rd<int>(e, 0xA0), less = n - 1;
    BYTE** list = Rd<BYTE**>(e, 0xA8);
    for (int i = 0; i < n; ++i)
        if (list[i] == c) list[i] = list[n - 1], memcpy(e + 0xA0, &less, 4), g_l_removed += now;
}
static int LampOn(int res) {
    BYTE* c = PartWith(g_techo.e, kLampVtable, g_l_res[res]);
    return c ? Rd<int>(c, 0x50) : -1;
}
alignas(16) static BYTE g_e_comp[24][0x200];
static int g_e_made = 0, g_e_faded = 0;
static void ENew(BYTE* c, BYTE left) {
    const float one = 1.0f;
    for (int i = 0; i < 4; ++i) memcpy(c + 0x150 + i * 4, &one, 4);
    c[0x160] = 0, memset(c + 0x161, left, 3), memcpy(c + 0x164, &one, 4);
}
static BYTE* EMake(BYTE* e, BYTE* res) {
    BYTE* c = g_e_comp[12 + g_e_made % 12];
    memset(c, 0, 0x200);
    ENew(c, 0xAB);
    Put(c, 0, U(g_img + kEffectVtable)), Put(c, 0x10, 1000 + g_e_made++), Put(c, 0x30, U(res)), Put(c, 0x48, U(e));
    memcpy(c + 0x52, res + 0x60, 16), ECount(c, 1);
    c[0x50] = res[0x7C] || res[0x7D];
    const int n = Rd<int>(e, 0xA0), more = n + 1;
    Put(Rd<BYTE*>(e, 0xA8), n * 8, U(c)), memcpy(e + 0xA0, &more, 4);
    return c;
}
static void EMove(BYTE* c, const float* place, uint8_t moving) {
    memcpy(c + 0x70, place, 0x40);
    if (!moving) memcpy(c + 0xB0, place, 0x40);
}
static void EEnd(BYTE* slots, uint8_t slot, uint8_t now) {
    if (slot || now || Rd<int>(slots, 8) != 1) ++g_t_wrong;
    Rd<BYTE**>(slots, 0x10)[0][0x50] = 1;
    ++g_e_faded;
}
static void EOnSam(int i, BYTE* res, int id) {
    ENew(g_e_comp[i], 0xFF);
    Put(g_e_comp[i], 0, U(g_img + kEffectVtable)), Put(g_e_comp[i], 0x10, id), Put(g_e_comp[i], 0x30, U(res));
    g_e_comp[i][0x50] = res[0x7C] || res[0x7D];
    const int n = Rd<int>(g_tsam.e, 0xA0), more = n + 1;
    Put(Rd<BYTE*>(g_tsam.e, 0xA8), n * 8, U(g_e_comp[i])), memcpy(g_tsam.e + 0xA0, &more, 4);
}
static void EClear() {
    while (const int n = Rd<int>(g_techo.e, 0xA0)) LRemove(g_techo.e, Rd<BYTE**>(g_techo.e, 0xA8)[n - 1], 0);
}
static int EOnHim(const BYTE* res) {
    int k = 0;
    for (int i = 0; i < Rd<int>(g_techo.e, 0xA0); ++i) k += Rd<BYTE*>(Rd<BYTE**>(g_techo.e, 0xA8)[i], 0x30) == res;
    return k;
}
static void EffectsRehearsal() {
    StandIn(kMakeEffect, reinterpret_cast<const void*>(&EMake)), StandIn(kEndEffects, reinterpret_cast<const void*>(&EEnd)), StandIn(kMoveEffect, reinterpret_cast<const void*>(&EMove));
    alignas(16) static BYTE res[4][0x180], list[2][0x100];
    const int none = 0, one = 1;
    for (int i = 0; i < 4; ++i) Put(res[i], 0, U(g_img + kEffectType)), memcpy(res[i] + 8, &one, 4), Put(res[i], 0x10, 0xEFF00 + i), Put(res[i], 0x18, 0x5EC1);
    Put(res[0], 0xA8, 1), res[0][0x7C] = 1, Put(res[0], 0x80, 7), Put(res[0], 0xC8, 8), res[0][0x7D] = 1;
    Put(res[1], 0xD0, 1);
    Put(res[2], 0x128, 1), res[2][0x7C] = 1;
    Put(res[3], 0xC8, 1);
    memcpy(g_tsam.e + 0xA0, &none, 4), Put(g_tsam.e, 0xA8, U(list[0]));
    memcpy(g_techo.e + 0xA0, &none, 4), Put(g_techo.e, 0xA8, U(list[1]));
    BYTE *const was = g_body.entity, *const was_mark = g_body.weak.target;
    g_body.entity = g_techo.e, g_body.weak.target = g_techo.e + 0x20;
    ForgetEffects();
    static Frame f;
    f.items = 0;
    const LONG64 s = g_echo.freq, t0 = 1000 * s;
    auto record = [&](double at) { f.qpc = t0 + static_cast<LONG64>(at * s), RecordEffects(g_tsam.e, &f); };
    bool in[kPieces] = {};
    const LONG effects_before = g_sync.kind[kSyncEffect].started, effects_never = g_sync.kind[kSyncEffect].never[kWhyLate] + g_sync.kind[kSyncEffect].never[kWhyOver];
    auto play = [&](double at) { PlayEffects(t0 + static_cast<LONG64>(at * s), in); };
    EOnSam(0, res[0], 1), EOnSam(1, res[1], 2), EOnSam(2, res[3], 3);
    record(0);
    Put(g_e_comp[0], 0xA0, 0x3F000000), Put(g_e_comp[1], 0x158, 0x3F0000003E800000);
    const float strong = 0.75f;
    g_e_comp[1][0x160] = 0x80, memcpy(g_e_comp[1] + 0x164, &strong, 4);
    record(0.01);
    EOnSam(3, res[0], 4), Put(g_e_comp[3], 0xA0, 0x3E000000);
    const float weak = 0.5f;
    memcpy(g_e_comp[1] + 0x164, &weak, 4);
    record(0.5);
    LRemove(g_tsam.e, g_e_comp[0], 0);
    record(1);
    g_e_comp[1][0x50] = 1;
    record(1.5);
    LRemove(g_tsam.e, g_e_comp[1], 0), LRemove(g_tsam.e, g_e_comp[3], 0);
    record(2);
    Check(g_e_made == 0, "effects: recording alone starts nothing on him");
    bool lights = false, only_read = true, taken = true;
    for (const Effect& e : g_effects.effect)
        for (int i = 0; e.used && i < e.places && i < kEffectPlaces; ++i) {
            const BYTE* l = e.place[i].light;
            lights = true, only_read = only_read && l[0x10] < 2 && !l[0x11] && !l[0x12] && !l[0x13], taken = taken && GoodEffect(e);
        }
    Check(lights && only_read, "effects: of a light's switch only the byte the game reads is kept, not what its memory held after it");
    Check(lights && taken, "effects: the other PC takes every one of them (launch 30: the bike's speed effect was refused 186 times)");
    bool by_id = g_effects.effect[0].used;
    for (const Effect& e : g_effects.effect)
        if (e.used) by_id = by_id && !Addresses(&e.recipe, sizeof(Effect) - offsetof(Effect, recipe)) && (e.recipe == IdOf(res[0]) || e.recipe == IdOf(res[1]));
    static BYTE bomb[0x200], blast[0x200], blast_parts[0x40];
    Put(bomb, 0, U(g_img + kThrownVtable)), Put(bomb, 0x88, U(blast)), Put(blast, 0x80, U(bomb)), Put(blast, 0xA8, U(blast_parts));
    Put(blast_parts, 0, U(g_e_comp[5])), memcpy(blast + 0xA0, &one, 4);
    Put(g_e_comp[5], 0, U(g_img + kEffectVtable)), Put(g_e_comp[5], 0x10, 77), Put(g_e_comp[5], 0x30, U(res[1]));
    Piece& thrown = g_my_piece[kPieces - 1];
    const Piece keep_piece = thrown;
    thrown.source = bomb, f.items = 1, f.item[0].slot = kPieces - 1, f.item[0].id = 4321;
    record(2.1);
    int on_it = 0;
    for (const Effect& e : g_effects.effect) on_it += e.used && e.slot == kPieces - 1 && e.wearer == 4321 && e.recipe == IdOf(res[1]) && !e.stop;
    Put(bomb, 0, U(g_img + kItemVtables[0])), record(2.2);
    int not_on_gear = 1;
    for (Effect& e : g_effects.effect)
        if (e.used && e.slot == kPieces - 1) not_on_gear = e.stop != 0, e = Effect{};
    f.items = 0, memcpy(&thrown, &keep_piece, sizeof(Piece));
    Check(on_it == 1 && not_on_gear, "effects: the blast of what Sam threw runs on what he threw");
    Check(by_id, "effects: what would be sent names each recipe by its id, with no address in it");
    play(-0.1);
    Check(g_e_made == 0, "effects: nothing before its moment");
    play(0.02);
    const BYTE *punch = g_effects.effect[0].his, *glow = g_effects.effect[1].his;
    Check(g_e_made == 2 && punch && glow, "effects: the punch and the glow start, what only shakes my camera does not");
    Check(punch && Rd<uint64_t>(punch, 0xA0) == 0x3F000000 && Rd<uint64_t>(punch, 0xE0) == 0x3F000000, "effects: the punch sits where mine sits");
    Check(glow && Rd<uint64_t>(glow, 0x158) == 0x3F0000003E800000 && glow[0x160] == 1 && Rd<float>(glow, 0x164) == 0.75f, "effects: the glow has the colour, the switch and the strength mine has");
    Check(glow && punch && glow[0x161] == 0xAB && glow[0x163] == 0xAB && punch[0x160] == 0 && punch[0x161] == 0xAB, "effects: what his memory held after the switch stays as it was");
    const BYTE* clean = punch ? Rd<const BYTE*>(punch, 0x30) : nullptr;
    Check(clean && clean != res[0] && Rd<uint64_t>(clean, 0xA8) == 1 && !Rd<uint64_t>(clean, 0x80) && !Rd<uint64_t>(clean, 0xC8) && !clean[0x7D] && Rd<uint64_t>(res[0], 0x80) == 7,
          "effects: his copy has no second sound, no shake and never deletes him; the game's recipe is untouched");
    play(0.6);
    Check(g_e_made == 3 && EOnHim(clean) == 2, "effects: two of the same kind run side by side (both hands)");
    Check(glow && Rd<float>(glow, 0x164) == 0.5f && glow[0x160] == 1 && Rd<uint64_t>(glow, 0x158) == 0x3F0000003E800000, "effects: when only the strength of mine changes, his follows");
    play(0.9);
    Check(g_e_faded == 0, "effects: the game's own mark on a punch does not mean that it is over");
    play(1.1), play(1.15);
    Check(EOnHim(clean) == 2 && g_e_faded == 1, "effects: one that ends by itself is asked to end once when mine is gone, and gets the time for it");
    LRemove(g_techo.e, const_cast<BYTE*>(punch), 0);
    play(1.2);
    Check(g_e_made == 3 && EOnHim(clean) == 1 && g_effects.effect[0].done, "effects: ended by itself, it is not started again");
    play(1.6), play(1.7);
    Check(g_e_faded == 2 && glow[0x50] == 1, "effects: the glow dies out when mine did, asked once");
    g_l_removed = 0;
    play(3.9);
    Check(EOnHim(clean) == 1 && EOnHim(res[1]) == 1, "effects: still inside the two seconds");
    play(4.1);
    Check(EOnHim(clean) == 0 && EOnHim(res[1]) == 0 && g_l_removed == 2, "effects: what did not end by then is taken away");
    EOnSam(4, res[1], 5), EOnSam(5, res[2], 6);
    record(5);
    play(5.1);
    Check(g_e_made == 5 && EOnHim(res[2]) == 1, "effects: ripples in water are copied too");
    Check(g_sync.kind[kSyncEffect].started == effects_before + 5, "sync: every effect that is made on him is counted");
    EClear();
    EffectsAgain(kSam);
    LRemove(g_tsam.e, g_e_comp[5], 0);
    record(6), record(6.1);
    play(6.05);
    Check(EOnHim(res[1]) == 1 && EOnHim(res[2]) == 0, "effects: a new body gets what still runs on me, and no late short one");
    Check(g_sync.kind[kSyncEffect].started == effects_before + 5 && g_sync.kind[kSyncEffect].never[kWhyLate] + g_sync.kind[kSyncEffect].never[kWhyOver] == effects_never,
          "sync: what is made again on a new body is not counted as a new start, and a short one that had its time is not counted as lost");
    {
        const LONG slow = g_sync.kind[kSyncEffect].slow;
        const int made = g_e_made;
        for (Effect& glowing : g_effects.effect)
            if (glowing.used && glowing.his) glowing.begun = false;
        EClear(), EffectsAgain(kSam);
        play(6.6);
        Check(EOnHim(res[1]) == 1 && g_sync.kind[kSyncEffect].started == effects_before + 6 && g_sync.kind[kSyncEffect].slow == slow,
              "sync: an effect that was already running on me when he came to be shown is not counted as late");
        g_e_made = made;
    }
    LRemove(g_tsam.e, g_e_comp[4], 0);
    record(7), play(7.1);
    Check(EOnHim(res[1]) == 0, "effects: gone at once when mine was gone at once");
    {
        static BYTE board[0x1200], picture[0x1200], its[2][0x100];
        static Piece piece_was;
        Piece& q = g_items.piece[5];
        memcpy(static_cast<void*>(&piece_was), &q, sizeof(Piece));
        const int made = g_e_made, removed = g_l_removed, held = Rd<int>(res[1], 8);
        Put(picture, 0xA8, U(its[0])), Put(board, 0xA8, U(its[1])), PutAt<int>(board, 0x490, kBoardRide);
        q.used = true, q.id = 77, q.entity = picture, q.ride = 1, q.weak.target = picture + 0x20;
        Effect* tar = nullptr;
        for (Effect& e : g_effects.effect)
            if (!e.used) tar = &e;
        *tar = Effect{};
        tar->used = tar->begun = true, tar->recipe = IdOf(res[1]), tar->slot = 5, tar->wearer = 77, tar->start = t0 + 8 * s, tar->places = 1, tar->place[0].at = tar->start;
        for (int i = 0; i < 4; ++i) tar->place[0].place[i * 5] = 1;
        in[5] = true;
        const auto on = [&](BYTE* e) { return Rd<int>(e, 0xA0); };
        play(8.1);
        const bool before = on(picture) == 1 && on(board) == 0;
        const bool lead_was = g_lead_ride.on;
        g_lead_ride.on = true, g_lead_ride.v = board, g_lead_ride.weak.target = board + 0x20, g_lead_ride.cover = 77;
        play(8.2);
        const bool moved = on(picture) == 0 && on(board) == 1 && tar->on == board;
        play(8.25);
        const bool once = on(board) == 1;
        g_lead_ride.cover = -1, play(8.3);
        const bool back = on(picture) == 1 && on(board) == 0;
        g_lead_ride.cover = 77, play(8.4), EffectsAgain(5);
        const bool left = on(board) == 0 && !tar->his;
        PutAt<int>(board, 0x490, kTruckRide), play(8.5);
        const bool truck = on(picture) == 1 && on(board) == 0;
        Check(before && moved && once, "effects: where the real Coffin Board stands in for its picture, the tar under it runs on the real one");
        Check(back && left, "effects: and it is taken off the board again when the picture comes back or the list is new");
        Check(truck, "effects: a truck's stay on its picture");
        g_lead_ride.on = lead_was, g_lead_ride.v = nullptr, g_lead_ride.weak.target = nullptr, g_lead_ride.cover = -1;
        *tar = Effect{}, in[5] = false, g_e_made = made, g_l_removed = removed, PutAt<int>(res[1], 8, held);
        memcpy(static_cast<void*>(&q), &piece_was, sizeof(Piece));
    }
    static BYTE spark[2][0x20];
    Put(spark[0], 0x10, 0x11223344), Put(spark[1], 0x10, 0x55667788);
    const Show show = g_show;
    auto* const sam = g_echo.sam_entity;
    g_echo.sam_entity = g_tsam.e;
    double near_me[3], near_him[3], far_off[3];
    for (int i = 0; i < 3; ++i) near_me[i] = Rd<double>(g_tsam.e, 0xE8 + i * 8), g_show.at[i] = near_me[i] + (i == 0 ? 2 : 0), near_him[i] = near_me[i] + (i == 0 ? 1.9 : 0), far_off[i] = near_me[i] + 50;
    char missing[256];
    for (int i = 0; i < 3; ++i) NoteMaker(0x304824, spark[0], reinterpret_cast<BYTE*>(near_me)), NoteMaker(0x3D0A6B, spark[1], reinterpret_cast<BYTE*>(near_me));
    NoteMaker(0x304824, spark[0], reinterpret_cast<BYTE*>(near_him)), NoteMaker(0x304824, spark[1], reinterpret_cast<BYTE*>(far_off));
    Check(MissingOnHim(missing, sizeof(missing)) == 1 && !strcmp(missing, " 88776655 x3 by 3D0A6B"), "effects: the log names what shows only on me");
    g_show = show, g_echo.sam_entity = sam;
    memset(static_cast<void*>(g_fx.maker), 0, sizeof(g_fx.maker));
    const float quarter[9] = {0, 1, 0, -1, 0, 0, 0, 0, 1}, half_up[16] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0.5f, 0, 0.25f, 1};
    EClear(), memcpy(g_tsam.e + 0xA0, &none, 4), record(7.5), play(9.9), record(16), play(16);
    const uint64_t hand[2] = {0x1122334455667788, 0x99AABBCCDDEEFF00};
    EOnSam(7, res[0], 50), memcpy(g_e_comp[7] + 0x52, hand, 16);
    alignas(8) BYTE my_place[0x40], his_spot[0x40];
    memcpy(my_place, g_tsam.e + 0xE8, 0x40), memcpy(his_spot, g_body.spot, 0x40);
    const double me[3] = {800, -75, 147}, him[3] = {810, -75, 140};
    const float straight[9] = {1, 0, 0, 0, 1, 0, 0, 0, 1}, at_fist[16] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 800.5f, -74, 148.5f, 1};
    memcpy(g_tsam.e + 0xE8, me, 24), memcpy(g_tsam.e + 0x100, straight, 36), memcpy(g_body.spot, him, 24), memcpy(g_body.spot + 24, quarter, 36);
    EOnSam(8, res[2], 51), memcpy(g_e_comp[8] + 0xF0, at_fist, 0x40), g_e_comp[8][0x194] = 1;
    record(17);
    const double walked = 801;
    memcpy(g_tsam.e + 0xE8, &walked, 8), record(17.1);
    play(17.02);
    const BYTE *tied = nullptr, *burst = nullptr;
    for (const Effect& e : g_effects.effect)
        if (e.his) (e.source == g_e_comp[7] ? tied : burst) = e.his;
    Check(tied && !memcmp(tied + 0x52, hand, 16) && !tied[0x194], "effects: the punch is tied to his hand like mine");
    const float* w = burst ? reinterpret_cast<const float*>(burst + 0xF0) : half_up;
    Check(burst && burst[0x194] == 1 && w[12] == 809 && w[13] == -74.5f && w[14] == 141.5f && w[15] == 1 && w[1] == 1 && w[4] == -1, "effects: a burst at a place in the world is at that place seen from him");
    memcpy(g_body.spot, me, 24), play(17.12);
    Check(burst && w[12] == 809 && w[13] == -74.5f, "effects: and it stays there when he walks on");
    EClear(), memcpy(g_tsam.e + 0xA0, &none, 4), record(18), play(18.1);
    memcpy(g_tsam.e + 0xE8, my_place, 0x40), memcpy(g_body.spot, his_spot, 0x40);
    const int lost = g_effects.no_room;
    for (int i = 0; i < 400; ++i) {
        memcpy(g_tsam.e + 0xA0, &none, 4);
        Put(g_e_comp[6], 0, 0), EOnSam(6, res[0], 100 + i);
        record(30 + i * 0.1), play(27 + i * 0.1);
        EClear();
    }
    Check(g_effects.no_room == lost && g_e_made > 300, "effects: a long fight never runs out of places");
    memcpy(g_tsam.e + 0xA0, &none, 4);
    ForgetEffects(), TidyIds(true);
    Check(g_e_deleted == 0, "effects: the game never deletes a recipe of ours (that was the crash of launch 7)");
    bool even = true;
    for (auto& r : res) even = even && Rd<int>(r, 8) == 1;
    Check(even && Rd<int>(clean, 8) > 1000, "effects: every recipe is given back once, the cleaned ones are never freed");
    Effect& stranger = g_effects.effect[5];
    stranger.used = true, stranger.slot = kSam, stranger.recipe = IdOf(res[1]), stranger.start = t0, stranger.places = 1;
    const int made_before = g_e_made, unknown_before = g_effects.unknown;
    play(0.5), play(0.6);
    Check(g_e_made == made_before && g_effects.unknown == unknown_before + 1 && !stranger.his, "effects: one whose recipe this PC does not have is left out, asked again, counted once");
    Effect& glowing = g_effects.effect[6];
    glowing.used = true, glowing.source = g_e_comp[1], glowing.slot = kSam, glowing.recipe = IdOf(res[1]), glowing.start = glowing.named_at = t0;
    memcpy(glowing.id, g_e_comp[1] + 0x10, 16);
    const bool gone = !Find(IdOf(res[1]));
    NoteEffect(g_tsam.e, g_tsam.e, g_e_comp[1], kSam, 0, t0 + s / 2);
    const bool early = !Find(IdOf(res[1]));
    NoteEffect(g_tsam.e, g_tsam.e, g_e_comp[1], kSam, 0, t0 + 2 * s);
    Check(gone && early && Find(IdOf(res[1])) == res[1], "effects: while mine runs, its recipe is named again once a second, so the ids keep it");
    ForgetEffects();
    Check(!g_items.effects_dead, "effects: no fault");
    g_body.entity = was, g_body.weak.target = was_mark;
}
static void SensesRehearsal() {
    StandIn(kAddPart, reinterpret_cast<const void*>(&LAdd)), StandIn(kRemovePart, reinterpret_cast<const void*>(&LRemove));
    const int two = 2, zero = 0, one = 1, five = 5;
    for (int i = 0; i < 2; ++i) {
        memcpy(g_l_res[i] + 8, &one, 4), Put(g_l_res[i], 0x10, 0x1A3B0 + i), Put(g_l_res[i], 0x18, 0x1A3B);
        Put(g_l_comp[i], 0, U(g_img + kLampVtable)), Put(g_l_comp[i], 0x30, U(g_l_res[i]));
        Put(g_l_list[0], i * 8, U(g_l_comp[i]));
    }
    g_l_comp[0][0x50] = 1;
    memcpy(g_tsam.e + 0xA0, &two, 4), Put(g_tsam.e, 0xA8, U(g_l_list[0]));
    memcpy(g_techo.e + 0xA0, &zero, 4), Put(g_techo.e, 0xA8, U(g_l_list[1]));
    ForgetLights();
    const uint64_t bits = RecordLights(g_tsam.e);
    Check(g_lights.count == 2 && bits == 1, "lights: two lamps known, lamp 2 is off");
    auto play = [](uint64_t b) { PlayLights(g_techo.e, b, g_tsam.e, kSam, 0); };
    play(0);
    Check(g_l_made == 0, "lights: none on me, none on him");
    play(bits);
    Check(g_l_made == 1 && LampOn(0) == 1 && LampOn(1) == -1, "lights: they follow mine without any key, and the lamp that is off stays away");
    play(0);
    Check(LampOn(0) == 0, "lights: lamp off when mine was switched off");
    play(3), play(3);
    Check(LampOn(0) == 1 && LampOn(1) == 1, "lights: and both on");
    {
        const LONG64 keep_still = g_echo.stood_still, keep_frames = g_items.frames;
        auto* const keep_body = g_body.entity;
        auto* const keep_for = g_body.made_for;
        static Frame wears;
        static const bool none_in[kPieces] = {};
        wears = {}, wears.lights = 3;
        g_items.frames = 2, g_body.entity = g_techo.e, g_body.made_for = g_tsam.e;
        auto known = [](const Id& id) {
            bool first = false;
            return InMyTable(id, &first) != nullptr;
        };
        const Id lamp0 = IdOf(g_l_res[0]), lamp1 = IdOf(g_l_res[1]);
        bool kept = known(lamp0) && known(lamp1);
        for (int s = 0; s < 30; ++s) {
            g_echo.stood_still -= g_echo.freq;
            PlayAllLights(&wears, none_in);
            g_ids.tidied = 0, TidyIds(false);
        }
        kept = kept && known(lamp0) && known(lamp1);
        Check(kept && LampOn(0) == 1 && LampOn(1) == 1 && g_l_made == 2, "lights: what the lamps he wears are made from stays asked for (its file is not given back under them after 20 s)");
        g_echo.stood_still = keep_still, g_items.frames = keep_frames, g_body.entity = keep_body, g_body.made_for = keep_for;
    }
    g_l_comp[0][0x54] = 0, g_l_comp[0][0x55] = 1, Put(g_l_comp[0], 0x60, 0x3E8000003DCCCCCD), g_l_comp[0][0x70] = 1;
    play(3);
    const BYTE* lamp = PartWith(g_techo.e, kLampVtable, g_l_res[0]);
    Check(lamp && !memcmp(lamp + 0x54, g_l_comp[0] + 0x54, 2) && !memcmp(lamp + 0x60, g_l_comp[0] + 0x60, 0x11), "lights: a lamp has the colour mine has (Odradek)");
    play(0);
    Check(LampOn(0) == 0 && LampOn(1) == 0, "lights: all of mine off, all of his off");
    Check(Rd<int>(g_l_comp[0], 0x50) == 1 && Rd<int>(g_tsam.e, 0xA0) == 2, "lights: mine are never touched");
    static BYTE many[kLights][0x180], worn[0x180];
    for (int i = 0; i < kLights; ++i) {
        Put(many[i], 8, 1), Put(many[i], 0x10, 0x3A3A00 + i), Put(many[i], 0x18, 0x3A3A);
        Put(worn, 0, U(g_img + kLampVtable)), Put(worn, 0x30, U(many[i])), worn[0x50] = 1;
        Put(g_l_list[0], 0, U(worn));
        RecordLights(g_tsam.e);
    }
    const int lost = g_lights.no_room;
    for (Light& l : g_lights.light) l.last -= 31 * g_echo.freq;
    const uint64_t again = RecordLights(g_tsam.e);
    Put(g_l_list[0], 0, U(g_l_comp[0]));
    Check(lost == 2 && g_lights.count == kLights && (again & 1) && g_lights.light[0].recipe == IdOf(many[kLights - 1]), "lights: when all places are used, old ones make room");
    ForgetLights(), TidyIds(true);
    for (const auto& m : many)
        if (Rd<int>(m, 8) != 1) Check(false, "lights: a recipe of an old outfit was not given back");
    Check(g_lights.count == 0 && Rd<int>(g_l_res[0], 8) == 1 && Rd<int>(g_l_res[1], 8) == 1, "lights: every recipe is given back once");
    alignas(16) static BYTE bare[0x100];
    g_lights.light[0] = {IdOf(g_l_res[0]), 0, false, Clock()}, g_lights.count = 1;
    const int made_before = g_l_made, unknown_before = g_lights.unknown;
    PlayLights(bare, 1, nullptr, kSam, 0);
    Check(g_l_made == made_before && g_lights.unknown == unknown_before + 1, "lights: a lamp this PC does not have is left out");
    ForgetLights();
    EffectsRehearsal();

    static BYTE talk[0x60], msg[0xA0], said[5][0x60], list[5 * 0x18];
    g_echo.sam_entity = g_tsam.e;
    Put(talk, 0x48, U(g_tsam.e));
    said[0][0x35] = 1, said[1][0x34] = 1, said[2][0x33] = said[2][0x30] = 1, said[3][0x33] = 1, said[3][0x20] = 2;
    Put(said[1], 0x40, 1);
    Put(said[4], 0x48, U(msg));
    for (int i = 0; i < 5; ++i) said[i][0x10] = static_cast<BYTE>(i + 1), Put(list, i * 0x18, U(said[i]));
    memcpy(msg + 0x80, &five, 4), Put(msg, 0x88, U(list));
    g_ears.count = 0;
    NoteTalk(talk, msg);
    SortSounds();
    Check(g_ears.count == 5 && g_ears.known[0].allowed && g_ears.known[1].allowed, "voice: breaths and grunts will be copied");
    Check(g_ears.known[2].allowed && !g_ears.known[3].allowed && g_ears.known[4].allowed, "voice: what he says in words too; a radio voice will not");
    static BYTE doll[0x100];
    Put(doll, 0x80, U(g_tsam.e)), Put(talk, 0x48, U(doll));
    const LONG kept = g_voices.kept;
    NoteTalk(talk, msg);
    SortSounds();
    bool silent = g_ears.count == 10;
    for (int i = 5; i < g_ears.count; ++i) silent = silent && !g_ears.known[i].allowed;
    Check(silent && g_voices.kept == kept, "voice: Dollman talks only to me, he is never heard from him");
    Put(talk, 0x48, U(g_tsam.e));
    g_ears.state = kResting, g_ears.count = 0;
    NoteTalk(talk, msg);
    SortSounds();
    Check(g_ears.count == 5 && g_ears.known[0].allowed && g_ears.known[1].allowed && !g_ears.asleep,
          "voice: my breathing while I rest or sleep is told like any other: the other PC decides whether its player hears it");
    g_ears.state = 1;
    NoteTalk(talk, msg);
    SortSounds();
    g_ears.state = 0;

    static BYTE wrap[0x110], rep[0x40], comp[0x60], inst[0x200], handle[0x10], box[0x30], res[0xC0];
    Put(wrap, 8, U(inst)), Put(inst, 0x178, U(handle)), Put(handle, 0, U(box)), Put(handle, 8, 1ull << 59), Put(box, 0x20, U(res));
    Put(res, 0xB0, U("sd_sfx_cloth_test")), res[0xB8] = 9;
    Put(rep, 0x20, U(comp));
    static BYTE pack[0x100];
    Put(pack, 0x80, U(g_tsam.e)), Put(comp, 0x48, U(pack));
    wrap[0x40] = 0x21;
    g_ears.count = 0;
    NoteSound(wrap, rep);
    wrap[0x40] = 0x20, Put(comp, 0x48, U(g_tsam.e));
    NoteSound(wrap, rep);
    static BYTE other[0x100];
    Put(comp, 0x48, U(other)), PutD(other + 0xE8, 0, Rd<double>(g_tsam.e + 0xE8, 0) + 50);
    NoteSound(wrap, rep);
    SortSounds();
    Check(g_ears.count == 2 && g_ears.known[0].whose == 1 && g_ears.known[0].allowed && !strcmp(g_ears.known[0].name, "sd_sfx_cloth_test"), "sounds: a 3D sound of my backpack will be copied");
    Check(g_ears.known[1].whose == 0 && !g_ears.known[1].allowed, "sounds: a 2D sound is left out, and other people's sounds are not even noted");
    for (int i = 0; i < 3; ++i) PutD(other + 0xE8, i * 8, Rd<double>(g_tsam.e + 0xE8, i * 8) + 1);
    wrap[0x40] = 0x21;
    const bool taken = NoteSound(wrap, rep) != nullptr;
    SortSounds();
    Check(!taken && g_ears.count == 3 && g_ears.known[2].whose == kCloseBy && !g_ears.known[2].allowed, "sounds: a stranger's sound right next to Sam goes to the log, never to him");
    g_ears.started = g_ears.stopped = 0;
    TrackLoop(inst), TrackLoop(inst), Stopped(wrap), Stopped(inst), Stopped(inst);
    Check(g_ears.started == 1 && g_ears.stopped == 1, "sounds: a loop is counted once when it starts and once when it ends");
    g_echo.sam_entity = nullptr;
}

#include "extras_rehearsal.h"
#include "ride_rehearsal.h"
#include "strikes_rehearsal.h"
#include "scanner_rehearsal.h"
#include "pack_rehearsal.h"
#include "apart_rehearsal.h"
#include "mark_rehearsal.h"
#include "wear_rehearsal.h"
#include "effects2_rehearsal.h"
#include "mounted_rehearsal.h"

static void GearRehearsal() {
    const LONG64 f = g_echo.freq, t0 = Now() - 5 * f, keep_still = g_echo.stood_still;
    const LONG64 keep_frames = g_items.frames;
    alignas(16) BYTE body[0x40];
    BYTE e[0x140];
    TPlace(e, 700, 50, 10, 0);
    memcpy(body, e + 0xE8, 0x40);
    g_tn = 50, g_items.frames = 0;
    for (Piece& q : g_items.piece) q = {};
    auto piece = [&](int slot, int id, const Id& model, const Id& art, int parts, int joints) -> Piece& {
        Piece& q = g_items.piece[slot];
        q = {};
        q.used = true, q.id = id, q.model_res = model, q.art_res = art, q.parts = parts, q.joints = joints, q.mark = -1;
        return q;
    };
    auto frame = [&](LONG64 qpc, std::initializer_list<int> slots, std::initializer_list<int> joint_at, int joints) {
        Frame& fr = g_items.ring[g_items.frames % kFrames];
        memset(static_cast<void*>(&fr), 0, sizeof(fr));
        fr.qpc = qpc, fr.joints = joints;
        auto at = joint_at.begin();
        for (int slot : slots) {
            ItemNow& n = fr.item[fr.items++];
            n.slot = slot, n.id = g_items.piece[slot].id, n.joint_at = *at++;
            n.at[2] = 1, n.turn[0] = n.turn[4] = n.turn[8] = 1;
            g_items.piece[slot].seen = qpc;
        }
        for (int j = 0; j < kFrameJoints; ++j) fr.joint[j * 12 + 3] = 1, fr.joint[j * 12 + 4] = j < joints ? 0.5f : 777.0f;
        ++g_items.frames;
    };
    auto play = [&](LONG64 t) { PlayItems(t, 0, 0, body), RunJobs(); };
    const Id canteen_model = Name(g_r[0]), canteen_art = Name(g_r[1]);
    const Id pouch_model = IdOf(g_r[4]), pouch_art = IdOf(g_r[5]);

    Piece& a = piece(0, 11, {0xBAD0001, 1}, {}, 2, 0);
    Piece& b = piece(1, 12, pouch_model, pouch_art, 3, 2);
    Piece& c = piece(2, 13, canteen_model, canteen_art, 2, 2);
    frame(t0, {0, 1, 2}, {0, 0, 2}, 4), frame(t0 + f / 100, {0, 1, 2}, {0, 0, 2}, 4);
    const int made = g_t_made;
    play(t0 + f / 200);
    Check(g_t_made == made + 1 && c.entity && !a.entity && !b.entity && !a.failed && !b.failed, "gear: two pieces this PC cannot build do not keep the next one from being built");
    Name(g_r[4]), Name(g_r[5]);
    play(t0 + f / 200);
    const bool waits = !b.entity && g_t_made == made + 1;
    g_echo.stood_still -= f / 3;
    play(t0 + f / 200);
    Check(waits && b.entity && g_t_made == made + 2 && !a.entity, "gear: a piece whose things are not here yet is tried again a quarter of a second later, and built once they have come");
    play(t0 + f / 200), play(t0 + f / 200);
    Check(c.shown && b.shown && TOf(c.entity)->joint[4] == 0.5f, "gear: both are shown, with their joints from the frame");

    frame(t0 + 2 * f / 100, {1, 2}, {0, 3}, 4), frame(t0 + 3 * f / 100, {1, 2}, {0, 3}, 4);
    play(t0 + 5 * f / 200);
    const bool cut = !c.shown && b.shown && TOf(c.entity)->joint[4] == 0.5f && TOf(c.entity)->joint[16] == 0.5f;
    frame(t0 + 4 * f / 100, {1, 2}, {0, -1}, 4), frame(t0 + 5 * f / 100, {1, 2}, {0, -1}, 4);
    play(t0 + 9 * f / 200);
    const bool before_begin = !c.shown && TOf(c.entity)->joint[4] == 0.5f;
    frame(t0 + 6 * f / 100, {1, 2}, {0, 2}, 4), frame(t0 + 7 * f / 100, {1, 2}, {0, 2}, 4);
    play(t0 + 13 * f / 200);
    Check(cut && before_begin && c.shown, "gear: a piece whose joints would lie outside the frame is not shown from that frame (nothing behind it is read), and is back with the next good one");

    const int removed = g_t_removed;
    BYTE* const old = c.entity;
    c.joints = 3;
    play(t0 + 13 * f / 200);
    TDestroy();
    g_echo.stood_still -= f / 3;
    play(t0 + 13 * f / 200);
    Check(g_t_removed >= removed + 1 && c.entity != old && c.failed && !c.entity && Rd<int>(g_r[0], 8) >= 2,
          "gear: a built piece whose number of joints is changed in its place is taken away; built anew it comes out different and is not used");
    c.joints = 2, c.failed = false;
    TDestroy();
    g_echo.stood_still -= f / 3;
    play(t0 + 13 * f / 200), play(t0 + 13 * f / 200), play(t0 + 13 * f / 200);
    const bool again = c.entity && c.shown;

    auto known = [&](const Id& id) {
        bool first = false;
        IdEntry copy = {};
        return InMyTable(id, &first, &copy) != nullptr;
    };
    bool kept = known(canteen_model) && known(pouch_art);
    for (int s = 0; s < 30; ++s) {
        g_echo.stood_still -= f;
        play(t0 + 13 * f / 200);
        g_ids.tidied = 0, TidyIds(false);
    }
    kept = kept && known(canteen_model) && known(canteen_art) && known(pouch_model) && known(pouch_art);
    Check(again && kept && c.entity && b.entity, "gear: what a built piece is made of stays asked for as long as the piece is there (its file is not given back under it after 20 s)");

    Check(g_items.outside >= 2 && g_items.remade == 1, "gear: both are counted for the log");
    RemoveItems();
    for (Piece& q : g_items.piece)
        if (q.used) Bury(&q);
    TDestroy();
    ItemsClean(false), TidyIds(true);
    for (Piece& q : g_items.piece) q = {};
    bool even = !ItemsLeaving();
    for (int i = 0; i < 11; ++i) even = even && Rd<int>(g_r[i], 8) == 1;
    Check(even && g_t_wrong == 0, "gear: afterwards every model is given back exactly once, and no stand-in saw a wrong value");
    g_echo.stood_still = keep_still, g_items.frames = keep_frames;
}

static void SwapRehearsal() {
    const LONG64 f = g_echo.freq, t0 = Now() - 5 * f, keep_still = g_echo.stood_still, keep_frames = g_items.frames;
    alignas(16) BYTE body[0x40];
    BYTE e[0x140];
    TPlace(e, 700, 50, 10, 0);
    memcpy(body, e + 0xE8, 0x40);
    const auto fresh = [&] {
        RemoveItems();
        for (Piece& q : g_items.piece)
            if (q.used) Bury(&q);
        TDestroy(), ItemsClean(false), TidyIds(true);
        for (Piece& q : g_items.piece) q = {};
        g_tn = 50, g_items.frames = 0;
    };
    const auto piece = [&](int slot, int res, int parts, int joints) -> Piece& {
        Piece& q = g_items.piece[slot];
        q = {};
        q.used = true, q.id = 40 + slot, q.model_res = Name(g_r[res]), q.art_res = Name(g_r[res + 1]), q.parts = parts, q.joints = joints, q.mark = -1;
        return q;
    };
    const auto frame = [&](int hundredth, int slot, double away) {
        Frame& fr = g_items.ring[g_items.frames % kFrames];
        memset(static_cast<void*>(&fr), 0, sizeof(fr));
        fr.qpc = t0 + hundredth * f / 100, fr.joints = 4, fr.items = 1;
        ItemNow& n = fr.item[0];
        n.slot = slot, n.id = 40 + slot, n.at[0] = away, n.at[2] = 1, n.turn[0] = n.turn[4] = n.turn[8] = 1;
        g_items.piece[slot].seen = fr.qpc;
        for (int j = 0; j < 4; ++j) fr.joint[j * 12 + 3] = 1, fr.joint[j * 12 + 4] = 0.5f;
        ++g_items.frames;
    };
    const auto play = [&](double hundredth) { PlayItems(t0 + static_cast<LONG64>(hundredth * static_cast<double>(f) / 100), 0, 0, body), RunJobs(); };

    fresh();
    Piece* a = &piece(0, 0, 2, 2);
    Piece* b = &piece(1, 0, 2, 2);
    frame(0, 0, 0), frame(1, 0, 0), frame(2, 0, 0);
    for (int i = 0; i < 4; ++i) play(0.5);
    const int ahead = g_items.ahead, bridged = g_items.bridged;
    frame(3, 1, 0), frame(4, 1, 0), frame(5, 1, 0);
    play(1), play(1.2), play(1.5);
    const bool hidden = a->shown && b->entity && !b->shown && !b->drawn && PiecesShown() == 1 && g_items.ahead == ahead + 1;
    play(3.5);
    Check(hidden && !a->shown && b->shown && PiecesShown() == 1 && g_items.bridged == bridged, "swap: what he holds next is made as soon as it is known, stays hidden until its moment, and is there at that very step");

    fresh();
    a = &piece(0, 0, 2, 2), b = &piece(1, 0, 2, 2);
    frame(0, 0, 0), frame(1, 0, 0);
    for (int i = 0; i < 4; ++i) play(0.5);
    frame(2, 1, 0), frame(3, 1, 0);
    bool one = true;
    int kept = 0;
    for (int i = 0; i < 6; ++i) play(2.5), one = one && PiecesShown() == 1 && a->shown != b->shown, kept += a->shown;
    Check(one && kept == 2 && b->shown && !a->shown && g_items.bridged == bridged + 1, "swap: a ladder that goes from his hands to the ground is on the screen in every step, once: the old one stays until the new one is there");

    fresh();
    a = &piece(0, 0, 2, 2), b = &piece(1, 0, 2, 2);
    frame(0, 0, 0), frame(1, 0, 0);
    for (int i = 0; i < 4; ++i) play(0.5);
    frame(2, 1, 3), frame(3, 1, 3), play(2.5);
    const bool far_off = !a->shown && !b->shown;
    fresh();
    a = &piece(0, 0, 2, 2), b = &piece(1, 4, 3, 2);
    frame(0, 0, 0), frame(1, 0, 0);
    for (int i = 0; i < 4; ++i) play(0.5);
    frame(2, 1, 0), frame(3, 1, 0), play(2.5);
    const bool other = !a->shown && !b->shown && b->entity;
    Check(far_off && other, "swap: a thing three metres away or of another make is no reason to keep the old one");

    fresh();
    a = &piece(0, 0, 2, 2), b = &piece(1, 0, 2, 2);
    frame(0, 0, 0), frame(1, 0, 0);
    for (int i = 0; i < 4; ++i) play(0.5);
    frame(2, 1, 0), frame(3, 1, 0), play(2.5), b->runs = 0;
    const bool waits = a->shown;
    g_echo.stood_still -= f / 2, PlayItems(t0 + 5 * f / 200, 0, 0, body);
    Check(waits && !a->shown, "swap: and never longer than 0.3 seconds");
    fresh();
    bool even = !ItemsLeaving();
    for (int i = 0; i < 11; ++i) even = even && Rd<int>(g_r[i], 8) == 1;
    Check(even && g_t_wrong == 0, "swap: afterwards every model is given back exactly once, and no stand-in saw a wrong value");
    g_echo.stood_still = keep_still, g_items.frames = keep_frames;
}

static void ItemsRehearsal(BYTE* img) {
    g_img = img;
    const struct { uint32_t rva; const void* fn; } fakes[] = {
        {kMakeObject, reinterpret_cast<const void*>(&TMake)},     {kBuildTables, reinterpret_cast<const void*>(&TTables)},
        {kCreateEntity, reinterpret_cast<const void*>(&TCreate)}, {kInitEntity, reinterpret_cast<const void*>(&TInit)},
        {kAddPart, reinterpret_cast<const void*>(&TAddPart)},     {kSwapModel, reinterpret_cast<const void*>(&TSwap)},
        {kAddVariation, reinterpret_cast<const void*>(&TVariation)}, {kAddEntity, reinterpret_cast<const void*>(&TAdd)},
        {kShowEntity, reinterpret_cast<const void*>(&TShow)},     {kCloseShadow, reinterpret_cast<const void*>(&TShadow)},
        {kRemoveEntity, reinterpret_cast<const void*>(&TRemove)}, {kRelease, reinterpret_cast<const void*>(&TRelease)},
        {kPlaceEntity, reinterpret_cast<const void*>(&TPlaceAt)}, {kWantUpdate, reinterpret_cast<const void*>(&TWant)},
        {kSetPart, reinterpret_cast<const void*>(&TSwitch)}, {kSetParent, reinterpret_cast<const void*>(&TParent)}, {kGearFlag, reinterpret_cast<const void*>(&TFlag)},   {kSetShaderValue, reinterpret_cast<const void*>(&TValue)},
        {kFindComponent, reinterpret_cast<const void*>(&TFind)},  {kSetWeak, reinterpret_cast<const void*>(&TWeak)},
        {kBuildModelSpace, reinterpret_cast<const void*>(&TMatrices)}, {kNewGuid, reinterpret_cast<const void*>(&FakeGuid)}};
    for (auto& f : fakes) StandIn(f.rva, f.fn);
    SetGlobal(kEntityManager, g_em);
    const int kinds[][3] = {{2, 2, 0}, {35, 187, 0}, {3, 2, 0}, {20, 80, 1}, {24, 4, 0}};
    for (int i = 0; i < 5; ++i)
        for (int k = 0; k < 2; ++k) {
            BYTE* r = g_r[i * 2 + k];
            const int one = 1;
            Put(r, 0, U(img + (k ? kArtPartsResourceVtable : kModelResourceVtable)));
            memcpy(r + 8, &one, 4), memcpy(r + 0x60, &kinds[i][0], 4), memcpy(r + 0x64, &kinds[i][1], 4), Put(r, 0x10, 0x17E00 + i * 2 + k), Put(r, 0x18, 0x17E);
            r[0x68] = static_cast<BYTE>(kinds[i][2]);
        }
    const int one = 1;
    Put(g_r[10], 0, U(img + kVariationType)), memcpy(g_r[10] + 8, &one, 4), Put(g_r[10], 0x10, 0x17E10), Put(g_r[10], 0x18, 0x17E);
    Put(g_r[11], 0x10, 0x17E11), Put(g_r[11], 0x18, 0x17E);
    g_r[11][0x68] = 1;
    memcpy(g_r[10] + 0x60, &kinds[0][0], 4);
    for (Thing* t : {&g_tsam, &g_techo}) TArt(t, g_r[11]);
    g_items.on = true;
    g_body.entity = g_techo.e, g_body.weak.target = g_techo.e + 0x20;
    g_techo.e[0x22C] = 6;
    Thing* canteen = TItem(&g_tsam, 0, kItemVtables[0], true);
    Thing* pack = TItem(&g_tsam, 2, kItemVtables[0], true);
    Thing* pouch = TItem(pack, 4, kItemVtables[2], true);
    Thing* doll = TItem(&g_tsam, 6, kItemVtables[0], true);
    Thing* grenade = TItem(&g_tsam, 8, kItemVtables[1], false);
    Thing* shoes = TItem(&g_tsam, 4, kItemVtables[0], true);
    Thing* camera = TItem(&g_tsam, 4, 0x3136ED8, true);
    Put(pack->var_comp, 0, U(img + kVariationVtable)), Put(pack->var_comp, 0x30, U(g_r[10])), Put(pack->list, 0, U(pack->var_comp));
    memcpy(pack->e + 0xA0, &one, 4), Put(pack->e, 0xA8, U(pack->list));
    Put(pack->store, 0x58, U(pack->look)), memcpy(pack->store + 0x50, &one, 4), Put(pack->e, 0x2B8, U(pack->store));
    static BYTE fade[0x40];
    Put(fade, 0x30, U(g_t_fade)), Put(g_t_fade, 0, U(img + kFadeType)), Put(g_t_fade, 8, 1), Put(g_t_fade, 0x10, 0xFADE), Put(g_t_fade, 0x18, 0xFADE), Put(pack->e, 0x2010, U(fade));
    const uint32_t name = 0x32D5AE44;
    const float wear = 0.3f;
    memcpy(pack->look + 4, &name, 4), memcpy(pack->look + 8, &name, 4), memcpy(pack->look + 0xC, &wear, 4), pack->look[0x1C] = 1;

    const LONG64 f = g_echo.freq, start = Now() - 10 * f;
    static LONG64 kept_time[kRing];
    static BYTE kept_place[kRing][0x40];
    const LONG64 keep_poses = g_echo.ring_count;
    for (int i = 0; i < kRing; ++i) kept_time[i] = g_echo.ring[i].qpc, memcpy(kept_place[i], g_echo.ring[i].transform, 0x40);
    alignas(16) BYTE keep_spot[0x40];
    memcpy(keep_spot, g_body.spot, 0x40);
    auto pose = [&](LONG64 when) {
        PoseRecord& r = g_echo.ring[g_echo.ring_count % kRing];
        r.qpc = when, memcpy(r.transform, g_tsam.e + 0xE8, 0x40), ++g_echo.ring_count;
    };
    const LONG loose_in_world = g_items.in_world, loose_from_him = g_items.not_in_world;
    Thing* food = nullptr;
    float more_turn = 0;
    double more_way = 0;
    auto frame = [&](int i) {
        const double x = 500 + i * 0.02 + more_way, t = i / 100.0;
        const float a = static_cast<float>(i) * 0.005f + more_turn;
        TPlace(g_tsam.e, x, 50, 10, a);
        auto hang = [&](Thing* q, double ox, double oz) { TPlace(q->e, x + ox * cosf(a), 50 + ox * sinf(a), 10 + oz, a); };
        hang(canteen, t < 2 ? 0.3 : 0.8, t < 2 ? 1.0 : 1.5), hang(pack, -0.3, 1.3), hang(pouch, -0.5, 1.2), hang(doll, 0.2, 1.1);
        for (int j = 0; j < 80; ++j) doll->joint[j * 12 + 3] = 1, doll->joint[j * 12 + 4] = static_cast<float>(i);
        for (int j = 0; j < 187; ++j) pack->joint[j * 12 + 3] = 1;
        for (int j = 0; j < 173; ++j) g_tsam.value[j] = static_cast<float>(i) / 1000, doll->value[j] = 0.25f;
        pack->record[7 * kRecordBytes + 0x2C] = g_tsam.record[kRecordBytes + 0x2C] = t < 2;
        if (i == 250) food = TItem(&g_tsam, 8, kItemVtables[1], true), hang(food, 0.8, 1.5);
        if (i == 300) Put(g_tsam.e, 0x88, Rd<uint64_t>(food->e, 0x90));
        const LONG64 framed = g_items.frames;
        TSettle();
        pose(start + i * f / 100);
        RecordItems(g_tsam.e, shoes->e, start + i * f / 100);
        if (g_items.frames == framed) --g_echo.ring_count;
    };
    g_tn = 10;
    for (int i = 0; i < 200; ++i) frame(i);
    const Frame& last = g_items.ring[199];
    Check(last.items == 4 && last.joints == 2 + 187 + 2 + 80 && last.faces == 2, "items: canteen, backpack, pouch, Dollman and two faces recorded; hidden, shoes and camera left out");
    Check(!PieceOf(grenade) && !PieceOf(camera) && Rd<int>(g_r[2], 8) == 2 && Rd<int>(g_r[10], 8) == 2, "items: their models are held while we need them");

    alignas(16) BYTE body[0x40];
    auto play = [&](double at) {
        BYTE e[0x140];
        TPlace(e, 500 + at * 0.02 + 1.5, 50, 10, static_cast<float>(at) * 0.005f);
        memcpy(body, e + 0xE8, 0x40);
        PlayItems(start + static_cast<LONG64>(at * static_cast<double>(f) / 100), 0, 0, body);
        RunJobs();
    };
    Check(Blank() && Rd<int>(g_t_blank, 8) == 1 && g_t_blank[0x20] == 6, "items: one empty recipe, with his update rate");
    play(100.5);
    Check(g_t_made == 2 && PiecesShown() == 0, "items: two pieces in one step, still hidden");
    play(100.5), play(100.5);
    Check(g_t_made == 4 && PiecesShown() == 2, "items: the other two in the next step; shown after their job ran twice");
    play(100.5);
    Check(PiecesShown() == 4 && g_t_want > 0 && g_t_wrong == 0, "items: all four shown, every call had the right values");
    Check(TOf(PieceOf(pack)->entity)->e[0x2B0] == 1, "items: the backpack has its variation");
    Check(g_t_faded == 1 && Rd<int>(g_t_fade, 8) == 3 && g_items.fades == 1, "items: the backpack fades with his body when the camera is inside him, as mine does with me (held by the ids and by his piece)");
    const Piece* packed = PieceOf(pack);
    Check(packed && packed->model_res == IdOf(g_r[2]) && packed->art_res == IdOf(g_r[3]) && packed->variation[0] == IdOf(g_r[10]) && packed->fade_res == IdOf(g_t_fade) &&
              !Addresses(packed, offsetof(Piece, source)),
          "items: what would be sent names what a piece is made of by ids, with no address in it");
    Piece* stranger = nullptr;
    for (Piece& q : g_items.piece)
        if (!q.used && !q.weak.target && !stranger) stranger = &q;
    stranger->used = true, stranger->id = 999, stranger->model_res = {0xBAD0BAD, 1}, stranger->art_res = IdOf(g_r[3]), stranger->parts = 2, stranger->joints = 2;
    const int made_before = g_t_made;
    const LONG unknown_before = g_items.unknown;
    MakePiece(stranger), MakePiece(stranger);
    Check(g_t_made == made_before && !stranger->entity && !stranger->failed && g_items.unknown == unknown_before + 1, "items: one this PC does not have is not made, asked again, counted once");
    memset(static_cast<void*>(stranger), 0, sizeof(Piece));
    double at[3];
    SeenAt(PieceOf(canteen)->entity, at);
    const float ang = 100.5f * 0.005f;
    alignas(16) BYTE own[0x40];
    const double off[3] = {0.3, 0, 1.0};
    const float same[9] = {1, 0, 0, 0, 1, 0, 0, 0, 1};
    Attach(body, off, same, own);
    bool there = Rd<BYTE*>(PieceOf(canteen)->entity, 0x80) == g_techo.e;
    for (int i = 0; i < 3; ++i) there = there && fabs(Rd<double>(PieceOf(canteen)->entity, 0xE8 + i * 8) - Rd<double>(own, i * 8)) < 1e-3;
    for (int i = 0; i < 9; ++i) there = there && fabsf(Rd<float>(PieceOf(canteen)->entity, 0x100 + i * 4) - Rd<float>(own, 24 + i * 4)) < 1e-4f;
    Check(there, "items: every piece is a child of his body and stands at its own place on him, like mine on me");
    Check(!memcmp(TOf(PieceOf(canteen)->entity)->joint, canteen->joint, 2 * kJointBytes), "items: ...so its joints are exactly mine (the wrist ring measures from there)");
    Check(fabs(at[0] - (500 + 2.01 + 1.5 + 0.3 * cosf(ang))) < 1e-3 && fabs(at[1] - (50 + 0.3 * sinf(ang))) < 1e-3 && fabs(at[2] - 11.0) < 1e-5,
          "items: the canteen hangs on his belt, also while he turns");
    Check(fabsf(TOf(PieceOf(doll)->entity)->joint[5 * 12 + 4] - 100.5f) < 1e-3, "items: Dollman moves exactly like mine did");
    const Thing* dp = TOf(PieceOf(doll)->entity);
    const float* list = Rd<const float*>(g_items.face[0].pose, 0x98);
    Check(Rd<BYTE*>(g_techo.face, 0x238) == g_items.face[0].pose && fabsf(list[60] - 0.1005f) < 1e-5 && g_techo.face[0x2BD] == 1, "face: his 173 values are mine of 3 s ago");
    Check(Rd<BYTE*>(dp->face, 0x238) == g_items.face[1].pose && Rd<const float*>(g_items.face[1].pose, 0x98)[3] == 0.25f, "face: Dollman has his own");
    Check(Rd<uint64_t>(g_tsam.face, 0x238) == 0 && Rd<uint64_t>(doll->face, 0x238) == 0, "face: mine and my Dollman's are never touched");

    frame(200);
    play(199.2);
    SeenAt(PieceOf(canteen)->entity, at);
    Check(fabs(at[2] - 11.0) < 1e-5, "drinking: until the moment itself the canteen stays on the belt, no sliding");
    Check(fabsf(g_t_value - 0.3f) < 1e-6 && g_t_look == 1, "looks: the backpack's wear is copied once");
    const float more = 0.6f;
    memcpy(pack->look + 0xC, &more, 4);
    for (int i = 201; i < 260; ++i) frame(i);
    Check(fabsf(g_t_value - 0.6f) < 1e-6 && g_t_look == 2, "looks: and again when it changes");
    play(201.5);
    SeenAt(PieceOf(canteen)->entity, at);
    Check(fabs(at[2] - 11.5) < 1e-5, "drinking: then it is in his hand");
    const BYTE* worn = TOf(PieceOf(pack)->model)->record;
    Check(!worn[7 * kRecordBytes + 0x2C] && worn[8 * kRecordBytes + 0x2C] && g_techo.record[0x2C] && !g_techo.record[kRecordBytes + 0x2C] && g_t_switched == 2,
          "part switches follow mine, on the backpack and on the body, and only what changed is touched");
    play(100.5);
    Check(worn[7 * kRecordBytes + 0x2C] && g_techo.record[kRecordBytes + 0x2C], "...and back");
    PlayItems(start + f, start + 2 * f, 0.25f, body), RunJobs();
    Check(fabsf(TOf(PieceOf(doll)->entity)->joint[5 * 12 + 4] - 125.0f) < 1e-2, "two moments at once: three quarters of one, one quarter of the other");
    play(201.5);
    for (int i = 260; i < 390; ++i) frame(i);
    Check(Rd<int>(g_r[8], 8) == 3 && Rd<int>(g_r[9], 8) == 3 && PieceOf(food)->entity && !PieceOf(food)->shown, "food: already eaten, but its model is still held for him, and his is ready and hidden until its moment");
    for (int i = 0; i < 4; ++i) play(280);
    Check(PiecesShown() == 5 && PieceOf(food) && PieceOf(food)->shown, "food: he holds it, 3 s later");
    play(305);
    Check(PiecesShown() == 4 && !PieceOf(food)->shown, "food: and then it is gone");

    const uint64_t photo = U(g_t_blank);
    Put(g_techo.face, 0x238, photo);
    play(310);
    Check(Rd<uint64_t>(g_techo.face, 0x238) == photo && g_items.foreign_face == 1, "face: photo mode's own face is left alone");
    Put(g_techo.face, 0x238, U(g_items.face[0].pose));
    DropFace(g_techo.e);
    Check(Rd<uint64_t>(g_techo.face, 0x238) == 0, "face: given back before he is removed");

    const int five = 5;
    Thing* odd = TItem(&g_tsam, 4, kItemVtables[0], true);
    memcpy(odd->model + 0x58, &five, 4);
    for (int i = 390; i < 400; ++i) frame(i);
    const int removed = g_t_removed;
    play(395), play(395);
    Check(PieceOf(odd)->failed && !PieceOf(odd)->entity && g_t_removed == removed + 1 && g_items.failed == 1, "an item that comes out different is taken away and not tried again");

    ItemsClean(true);
    Check(PieceOf(food) != nullptr, "slots stay while the last 5 seconds may still show them");
    for (int i = 400; i < 920; i += 1) frame(i);
    ItemsClean(true);
    TDestroy();
    ItemsClean(true);
    for (IdEntry& s : g_ids.e)
        if (s.what == g_r[8] || s.what == g_r[9]) s.asked -= 21 * g_echo.freq;
    g_ids.tidied = 0, TidyIds(false);
    Check(!PieceOf(food) && Rd<int>(g_r[8], 8) == 1 && Rd<int>(g_r[9], 8) == 1, "food: its model is given back to the game 20 s after Sam last had it");

    Thing* const gun = TItem(&g_tsam, 0, kItemVtables[1], true);
    Thing* const box = TItem(gun, 4, 0x33808D8, true);
    Thing* const clip = TItem(gun, 0, 0x33B1658, true);
    for (Thing* t : {box, clip}) Put(t->e, 0x80, U(gun->e));
    const double lies[3] = {500 + 1000 * 0.02 + 0.5, 50.4, 10};
    auto with_gun = [&](int from, int to) {
        for (int i = from; i < to; ++i) {
            for (Thing* t : {gun, box, clip})
                if (i < 1000 || t == gun) TPlace(t->e, 500 + i * 0.02 + 0.4, 50, 11, 0.1f);
            if (i == 1000) {
                Put(gun->e, 0x88, 0);
                for (Thing* t : {box, clip}) Put(t->e, 0x80, 0), TPlace(t->e, lies[0], lies[1], lies[2], 0.7f);
            }
            frame(i);
        }
    };
    auto beside = [&](double at, double side = 1.5) {
        const LONG64 when = start + static_cast<LONG64>(at * static_cast<double>(f) / 100);
        alignas(16) BYTE was[0x40];
        Blend around;
        if (!FindBlend(when, &around)) return void(++g_t_wrong);
        BlendTransform(around, was);
        memcpy(body, was, 0x40);
        const double x = Rd<double>(body, 0) + side;
        memcpy(body, &x, 8);
        memcpy(g_body.spot, body, 0x40);
        PlayItems(when, 0, 0, body, was), RunJobs();
    };
    auto away = [&](Thing* t, double x, double y, double z) {
        const Piece* q = PieceOf(t);
        if (!q || !q->entity || !q->shown) return 99.0;
        const double to[3] = {x, y, z};
        return sqrt(Far2(reinterpret_cast<const double*>(q->place), to));
    };
    with_gun(920, 1100);
    for (int i = 0; i < 5; ++i) beside(960, 2.5);
    beside(960);
    Check(away(box, 500 + 960 * 0.02 + 1.9, 50, 11) < 1e-3 && away(clip, 500 + 960 * 0.02 + 1.9, 50, 11) < 1e-3, "package: what a gun is packed in and its magazine hang on him like mine, also when mine have already come off");
    beside(1001.5);
    const double at_once = away(box, lies[0] + 1.5, lies[1], lies[2]);
    beside(1098.5, 2.5);
    Check(at_once < 1e-3 && away(box, lies[0] + 1.5, lies[1], lies[2]) < 1e-3 && away(clip, lies[0] + 1.5, lies[1], lies[2]) < 1e-3 && g_fell == 2, "package: it breaks off and lies on the ground where it fell, while he walks on");
    box->weak->target = nullptr, box->weak = nullptr;
    Put(clip->e, 0x80, U(pack->e));
    with_gun(1100, 1200);
    beside(1150);
    int watched = 0;
    for (const Follow& w : g_follow) watched += w.weak.target != nullptr;
    Check(!PieceOf(box)->shown && !PieceOf(clip)->shown && PieceOf(gun)->shown && !watched, "package: gone from him when the game has taken it away, or when it hangs on something else");
    const int bare = g_items.ring[(g_items.frames - 1) % kFrames].items;
    Thing* const splinter = TItem(gun, 4, 0x33808D8, true);
    Put(splinter->e, 0x80, U(gun->e));
    TPlace(splinter->e, 520, 50, 11, 0), frame(1200);
    Put(gun->e, 0x88, 0), Put(splinter->e, 0x80, 0), frame(1201);
    const bool near_him = g_items.ring[(g_items.frames - 1) % kFrames].items == bare + 1;
    TPlace(splinter->e, 580, 50, 11, 0), frame(1202);
    const bool far_off = g_items.ring[(g_items.frames - 1) % kFrames].items == bare && !splinter->weak;
    TPlace(splinter->e, 520, 50, 11, 0), THang(gun, splinter), Put(splinter->e, 0x80, U(gun->e)), frame(1203);
    Put(gun->e, 0x88, 0), Put(splinter->e, 0x80, 0), frame(1204);
    const bool again = g_items.ring[(g_items.frames - 1) % kFrames].items == bare + 1;
    TPlace(splinter->e, 580, 50, 11, 0), frame(1204 + 2900);
    const bool still = g_items.ring[(g_items.frames - 1) % kFrames].items == bare + 1;
    frame(1204 + 3001);
    const bool too_long = g_items.ring[(g_items.frames - 1) % kFrames].items == bare;
    Check(near_him && far_off && again && still && too_long, "package: a piece is followed for 40 m and 30 s at most");
    Put(gun->e, 0x88, 0);
    for (int i = 4110; i < 4200; ++i) frame(i);
    const int walking = g_items.ring[(g_items.frames - 1) % kFrames].items;
    Thing* const board = TItem(gun, 0, 0x33AE468, true);
    Thing* const flag = TItem(board, 4, kItemVtables[0], true);
    Put(gun->e, 0x88, 0), Put(board->e, 0x90, 0), Put(flag->e, 0x80, U(board->e)), Put(flag->e, 0x90, U(g_tsam.e)), Put(g_tsam.e, 0x80, U(board->e));
    const uint64_t sams_next = Rd<uint64_t>(g_tsam.e, 0x90);
    Put(g_tsam.e, 0x90, 0);
    const float least[2] = {-0.44f, -1.04f}, most[2] = {0.42f, 1.03f};
    memcpy(board->e + 0x170, least, 8), memcpy(board->e + 0x180, most, 8);
    for (int i = 4200; i < 4300; ++i) {
        for (Thing* t : {board, flag}) TPlace(t->e, 500 + i * 0.02, 50, 9.9, static_cast<float>(i) * 0.005f);
        frame(i);
    }
    const bool once = g_items.ring[(g_items.frames - 1) % kFrames].items == walking + 2;
    for (int i = 0; i < 5; ++i) beside(4250);
    const double mid[2] = {500 + 4250 * 0.02 + 1.5, 50}, along = 4250 * 0.005;
    Check(once && PieceOf(board)->ride == 1 && PieceOf(flag)->ride == 0 && away(board, mid[0], mid[1], 9.9) < 1e-3 && away(flag, mid[0], mid[1], 9.9) < 1e-3,
          "ride: the board he stands on is seen under him, with what hangs on it, and he himself is not looked through twice");
    Hull hull = {};
    const double half_long = 2.1 / 2 - 0.85 / 2;
    const bool shape = HisRide(&hull) == &hull && fabs(hull.half - 0.425) < 1e-4;
    const double across = (0.4 - 0.45) / 2, ex = mid[0] + across * cos(along) - half_long * sin(along), ey = mid[1] + across * sin(along) + half_long * cos(along);
    const double gap = fabs(hull.ends[2] - ex) + fabs(hull.ends[3] - ey), length = hypot(hull.ends[2] - hull.ends[0], hull.ends[3] - hull.ends[1]);
    Check(shape && gap < 0.06 && fabs(length - 2 * half_long) < 0.03, "ride: and its shape for the soft collision is as long, as wide and turned as it is");
    float odd_size[4] = {-9, -9, 9, 9}, none[4] = {};
    Hull not_this;
    Check(!HullOf(PieceOf(board)->place, odd_size, &not_this) && !HullOf(PieceOf(board)->place, none, &not_this), "ride: a size that cannot be is not believed");
    Put(g_tsam.e, 0x80, 0), Put(g_tsam.e, 0x90, sams_next);
    for (int i = 4300; i < 4400; ++i) frame(i);
    beside(4350);
    Check(!PieceOf(board)->shown && !PieceOf(flag)->shown && PieceOf(gun)->shown && !HisRide(&hull), "ride: he gets off, and it is gone");
    const BYTE* const someone = board->e;
    Put(board->e, 0, U(g_img + 0x3119BC8)), Put(g_tsam.e, 0x80, U(someone)), frame(4400);
    Check(g_items.ring[(g_items.frames - 1) % kFrames].items == walking, "ride: only what can be ridden is shown");
    Put(g_tsam.e, 0x80, 0);
    static BYTE plain[2][0x80];
    memcpy(plain, g_r[0], sizeof(plain));
    const int no_joints = 0;
    Put(plain[0], 0, U(g_img + kPlainModelResource)), memcpy(plain[0] + 0x64, &no_joints, 4);
    for (int i = 0; i < 2; ++i) memcpy(plain[i] + 8, &one, 4), Put(plain[i], 0x10, 0x64E0 + i), Put(plain[i], 0x18, 0x64E);
    const void *keep_launch = g_thrown.launch.call_original, *launch_fn = reinterpret_cast<const void*>(&TLaunch);
    memcpy(&g_thrown.launch.call_original, &launch_fn, 8);
    auto* const keep_sam = g_echo.sam_entity;
    g_echo.sam_entity = g_tsam.e;
    static BYTE how[0x100];
    auto launch = [&](const void* by, Thing* again = nullptr) {
        Thing* t = again ? again : &g_t[g_tn++];
        Put(t->e, 0, U(g_img + kThrownVtable)), Put(t->e, 0x98, 0), TModel(t, plain[0]), TArt(t, plain[1]);
        g_t_launched = t->e, Put(how, 0x20, U(by));
        g_t_wrong += LaunchHook(how) != t->e;
        return t;
    };
    auto fly = [&](Thing* t, int i) { TPlace(t->e, 588 + (i - 4410) * 0.5, 50, 12, 0); };
    for (int i = 4401; i < 4410; ++i) frame(i);
    const int empty_hands = g_items.ring[(g_items.frames - 1) % kFrames].items;
    Thing* const enemys = launch(gun->e);
    Thing* const bomb = launch(g_tsam.e);
    Thing* const blast = &g_t[g_tn++];
    const bool noted = g_thrown.noted == 1 && g_thrown.others == 1 && !enemys->weak;
    bool all_in = true, far_seen = true;
    for (int i = 4410; i < 4490; ++i) {
        if (i == 4411) Put(bomb->e, 0x98, 0x8000003);
        if (i < 4450) fly(bomb, i);
        if (i == 4450) Put(bomb->e, 0x80, U(someone));
        if (i == 4460) {
            Put(bomb->e, 0x98, 0x8000001), Put(blast->e, 0x98, 0x8000001), Put(blast->e, 0x80, U(bomb->e)), THang(bomb, blast);
        }
        if (i == 4480) bomb->weak->target = nullptr, bomb->weak = nullptr, Put(bomb->e, 0x88, 0);
        frame(i);
        all_in &= g_items.ring[(g_items.frames - 1) % kFrames].items == empty_hands + (i < 4480);
        far_seen &= IsMyThrown(bomb->e) == (i < 4480);
    }
    if (!noted || !all_in || !PieceOf(bomb)) printf("  thrown: noted %ld others %ld faults %ld weak %d items %d of %d piece %d dropped %d nameless %d tn %d flying %d\n", g_thrown.noted, g_thrown.others, g_thrown.dead, enemys->weak != nullptr, g_items.ring[(g_items.frames - 1) % kFrames].items, empty_hands, PieceOf(bomb) != nullptr, g_items.dropped, g_items.piece_nameless, g_tn, IsMyThrown(bomb->e)), fflush(stdout);
    Check(noted && all_in, "thrown: what Sam throws is followed from its first moment until it is gone, also stuck and gone off; what others throw is not");
    for (int i = 0; i < 5; ++i) beside(4440);
    const Piece* shot = PieceOf(bomb);
    const double in_air = away(bomb, 588 + 30 * 0.5 + 1.5, 50, 12);
    beside(4440.5);
    const double between = away(bomb, 588 + 30.5 * 0.5 + 1.5, 50, 12);
    Check(shot && !shot->joints && in_air < 1e-3 && between < 0.011, "thrown: his flies beside mine, with a model that has no joints, and smoothly between two frames");
    auto parts_on = [&] {
        int n = 0;
        BYTE* list;
        for (int i = 0, all = PartRecords(shot->entity, &list); i < all; ++i) n += list[i * kRecordBytes + 0x2C];
        return n;
    };
    const int flying = parts_on();
    beside(4470);
    Check(flying > 0 && shot->shown && parts_on() == 0, "thrown: gone off it is not seen any more, but still there for its blast");
    beside(4485);
    Check(!shot->shown, "thrown: and then it is gone from him too");
    const float lying = static_cast<float>(Rd<double>(bomb->e, 0xE8)), by_it[3] = {lying + 2.5f, 50, 12}, not_by_it[3] = {lying + 4, 50, 12};
    Fly(bomb->e, 1);
    Check(AtMyThrown(by_it) && !AtMyThrown(not_by_it) && WhoseSound(blast->e) == 1 && WhoseSound(enemys->e) == -1, "thrown: its sounds and contacts are Sam's, another's are not");
    EndFlights(2);
    Check(far_seen && WhoseSound(blast->e) == -1, "thrown: until it is gone");
    Put(bomb->e, 0x88, 0);
    Thing* const shell = launch(g_tsam.e);
    Put(shell->e, 0x98, 0x8000003), TPlace(shell->e, 888, 50, 60, 0), frame(4491);
    const bool seen_far = IsMyThrown(shell->e) && g_items.ring[(g_items.frames - 1) % kFrames].items == empty_hands + 1;
    TPlace(shell->e, 1000, 50, 60, 0), frame(4492);
    Check(seen_far && !IsMyThrown(shell->e) && g_items.ring[(g_items.frames - 1) % kFrames].items == empty_hands, "thrown: 300 m away it is still followed, past 400 m not any more");
    static BYTE guide[2][0x80], recipe[4][0x200], link[2][0x10];
    memcpy(guide, plain, sizeof(guide));
    const uint32_t guide_id = kGuideModel;
    memcpy(guide[0] + 0x10, &guide_id, 4);
    Put(board->e, 0, U(g_img + kRideVtables[1])), Put(g_tsam.e, 0x80, U(board->e));
    const uint64_t on_board = Rd<uint64_t>(board->e, 0x88), after_sam = Rd<uint64_t>(g_tsam.e, 0x90);
    Put(g_tsam.e, 0x90, 0), Put(board->e, 0x88, U(g_tsam.e));
    frame(4493);
    const int driving = g_items.ring[(g_items.frames - 1) % kFrames].items;
    Thing *const pack_on = &g_t[g_tn++], *const screen = &g_t[g_tn++], *const screen2 = &g_t[g_tn++], *const line = &g_t[g_tn++];
    Put(pack_on->e, 0, U(g_img + kItemVtables[0])), Put(pack_on->e, 0x98, 0x8000003), TModel(pack_on, plain[0]);
    Put(screen->e, 0, U(g_img + kItemVtables[0])), Put(screen->e, 0x98, 0x8000003), TModel(screen, guide[0]);
    Put(screen2->e, 0, U(g_img + kItemVtables[0])), Put(screen2->e, 0x98, 0x8000003), TModel(screen2, plain[0]);
    for (int i = 0; i < 2; ++i) Put(link[i], 0, U(recipe[i * 2])), Put(link[i], 8, 0x80ull << 52);
    Put(board->e, 0x68, U(link[0])), Put(recipe[0], 0x20, U(recipe[1])), Put(recipe[1], 0xC0, U(recipe[3])), Put(recipe[3], 0, U(g_img + kVehicleGameVtable));
    Put(screen2->e, 0x68, U(link[1])), Put(recipe[2], 0x20, U(guide[1])), Put(recipe[3], 0x168, U(guide[1]));
    Thing* const mounted_gun = TItem(board, 8, kItemVtables[1], true);
    Put(mounted_gun->e, 0x80, U(board->e)), Put(mounted_gun->e, 0x88, 0);
    Put(line->e, 0, U(g_img + kCatcherVtable)), Put(line->e, 0x98, 0x8000003), TModel(line, g_r[8]), Put(line->e, 0x80, U(mounted_gun->e)), THang(mounted_gun, line);
    for (Thing* t : {pack_on, screen, screen2}) Put(t->e, 0x80, U(board->e)), THang(board, t);
    for (int i = 4494; i < 4499; ++i) {
        for (Thing* t : {pack_on, mounted_gun, line}) TPlace(t->e, 590 + i * 0.01, 50, 11, 0);
        frame(i);
    }
    const int with_mounts = g_items.ring[(g_items.frames - 1) % kFrames].items;
    for (int i = 0; i < 5; ++i) beside(4497);
    const Piece *const solid = PieceOf(pack_on), *const rope = PieceOf(line);
    if (with_mounts != driving + 3 || !solid || !rope) printf("  mounted: items %d of %d, solid %d rope %d\n", with_mounts, driving, solid != nullptr, rope != nullptr);
    Check(with_mounts == driving + 3 && solid && solid->shown && !solid->joints && None(solid->art_res) && PieceOf(mounted_gun) && PieceOf(mounted_gun)->shown && rope && rope->shown && rope->joints,
          "mounted: what hangs on his vehicle is copied whatever it is made of, and the line of a cargo catcher with its gun");
    Check(!PieceOf(screen) && !PieceOf(screen2), "mounted: the driving guide is the driver's own, known by its model or by the vehicle's recipe");
    const void *const keep_bola = g_thrown.bola.call_original, *const bola_fn = reinterpret_cast<const void*>(&TBola);
    memcpy(&g_thrown.bola.call_original, &bola_fn, 8);
    const LONG mine_now = g_thrown.noted, others_now = g_thrown.others;
    Thing* const rocket = launch(board->e);
    const bool from_ride = g_thrown.noted == mine_now + 1;
    const uint64_t sams_id = Rd<uint64_t>(g_tsam.e, 0x320), boards_id = Rd<uint64_t>(board->e, 0x320);
    Put(g_tsam.e, 0x320, 0x1F0000000000AAAAull), Put(board->e, 0x320, 0x1F0000000000BBBBull);
    BYTE* bola[3];
    for (int i = 0; i < 3; ++i) bola[i] = g_t[g_tn++].e, Put(bola[i], 0, U(g_img + kBolaVtable)), Put(bola[i], 0x3F0, i == 0 ? 0x1F0000000000AAAAull : i == 1 ? 0x1F0000000000BBBBull : 0x1F0000000000CCCCull), BolaHook(bola[i], nullptr);
    Check(from_ride && g_thrown.noted == mine_now + 3 && g_thrown.others == others_now + 1 && IsThrown(bola[0]) && rocket, "mounted: what his vehicle launches is his, and so is the rope of a bola gun; an enemy's is not");
    ForgetThrown();
    Put(g_tsam.e, 0x320, sams_id), Put(board->e, 0x320, boards_id), memcpy(&g_thrown.bola.call_original, &keep_bola, 8);
    Put(board->e, 0x88, on_board), Put(g_tsam.e, 0x90, after_sam), Put(g_tsam.e, 0x80, 0), Put(board->e, 0, U(g_img + 0x3119BC8)), Put(board->e, 0x68, 0), frame(4499);
    const int keep_state = g_ears.state;
    int climbs = 0;
    for (int s = 0; s < 40; ++s) g_ears.state = s, climbs += SamClimbs() ? s == 10 || s == 13 || s == 21 || s == 22 ? 1 : 100 : 0;
    g_ears.state = keep_state;
    Check(climbs == 4, "contacts: one that does not say whose it is is taken as his only while he climbs, jumps, falls or steps up");
    const LONG older_in_world = g_items.in_world - loose_in_world, older_from_him = g_items.not_in_world - loose_from_him;
    if (older_in_world != 11 || older_from_him) printf("  loose, the checks before the missile: placed in the world %ld times, from where he stands %ld times\n", older_in_world, older_from_him), fflush(stdout);
    Check(older_in_world == 11 && !older_from_him,
          "loose: the pretend game hands over his pose of every moment as the game does, so the package that falls off him and the grenade he throws are placed in the world in all 11 placings of the older checks, none from where he stands");
    {
        auto extra = [](double i) { return i <= 4559 ? 0.0 : i >= 4590 ? 31 * 0.045 : (i - 4559) * 0.045; };
        auto rocket_x = [](int i) { return i < 4503 ? 600.0 : i < 4540 ? 600.0 + (i - 4502) * 4.0 : i < 4580 ? 748.0 : 655.0; };
        int threw_then[5] = {}, threw_now[5] = {};
        long loose_then[3] = {}, loose_now[3] = {};
        float fastest = 0;
        auto loose_said = [&](long* n) {
            const char* const said = E2Tells(LogMounted, "loose things placed in the world in ");
            return said && sscanf_s(said, "loose things placed in the world in %ld steps (Sam's pose of that moment was not there in %ld), slid over 3 m or more because they flew %ld times (fastest %f m/s)", n,
                                    n + 1, n + 2, &fastest) == 4;
        };
        const bool threw_said = E2Thrown(threw_then), world_said = loose_said(loose_then);
        Thing* const missile = launch(g_tsam.e);
        Thing* const fin = TItem(missile, 0, kItemVtables[0], true);
        Put(missile->e, 0x98, 0x8000003), Put(fin->e, 0x80, U(missile->e));
        alignas(16) static BYTE flame2[0x80];
        memset(flame2, 0, sizeof(flame2)), Put(flame2, 0, U(g_img + kEffectVtable));
        Put(missile->list, 0, U(flame2)), memcpy(missile->e + 0xA0, &one, 4), Put(missile->e, 0xA8, U(missile->list));
        auto moment = [&](int i) {
            TPlace(missile->e, rocket_x(i), 50, 12, 0), TPlace(fin->e, rocket_x(i), 50.5, 12.2, 0);
            more_turn = static_cast<float>(extra(i)), frame(i), more_turn = 0;
        };
        auto show = [&](double at) { beside(at); };
        auto held_to = [&](const Thing* t, int i) { return PieceOf(t) && g_mounted.held_at[PieceOf(t) - g_items.piece] == start + i * f / 100; };
        for (int i = 4500; i < 4600; ++i) moment(i);
        for (int i = 0; i < 6; ++i) show(4520);
        show(4520.5);
        const double in_flight = away(missile, 600 + 18.5 * 4 + 1.5, 50, 12), part_mid = away(fin, 600 + 18.5 * 4 + 1.5, 50.5, 12.2);
        show(4502.5);
        const double first = away(missile, 602 + 1.5, 50, 12);
        Check(in_flight < 0.01 && first < 0.01, "rocket: one that flies 4 m between two moments slides on the copy, from its first metre on, and is not held back and then thrown forward");
        Check(part_mid < 0.01, "rocket: what hangs on it flies with it, and is on it between two moments too");
        show(4570.5);
        const double lain = away(missile, 748 + 1.5, 50, 12), part_lying = away(fin, 748 + 1.5, 50.5, 12.2);
        const int held_while_lying = held_to(missile, 4571) + held_to(fin, 4571);
        Check(lain < 0.01 && part_lying < 0.01 && !held_while_lying, "rocket: lying 150 m away it stays where it lies while he turns fast, and that is not counted as a jump");
        g_mounted.held_most = 0;
        show(4579.5);
        const double stays = away(missile, 748 + 1.5, 50, 12), part_stays = away(fin, 748 + 1.5, 50.5, 12.2);
        const int jumped = held_to(missile, 4580) + held_to(fin, 4580);
        const LONG counted = g_mounted.held;
        show(4579.5);
        const LONG once_more = g_mounted.held - counted;
        show(4580);
        const double put = away(missile, 655 + 1.5, 50, 12), part_put = away(fin, 655 + 1.5, 50.5, 12.2);
        if (!(in_flight < 0.01 && first < 0.01 && part_mid < 0.01 && lain < 0.01 && part_lying < 0.01 && stays < 0.01 && part_stays < 0.01 && put < 0.01 && part_put < 0.01))
            printf("  rocket: off by: mid-flight %.3f m, first metre %.3f, its part %.3f | lying %.3f, part %.3f, held %d | before the jump %.3f, part %.3f, after %.3f, part %.3f, counted %d (again %ld), farthest %.2f | things %d\n", in_flight,
                   first, part_mid, lain, part_lying, held_while_lying, stays, part_stays, put, part_put, jumped, once_more, g_mounted.held_most, g_tn),
                fflush(stdout);
        Check(stays < 0.01 && part_stays < 0.01 && put < 0.01 && part_put < 0.01 && jumped == 2 && !once_more && fabsf(g_mounted.held_most - 93) < 0.01f,
              "rocket: when the game takes it and puts it 93 m away it is a jump, counted once, as 93 m: it stands at its old place until the next moment, then at the new one, with its part");
        const bool one_thing = threw_said && E2Thrown(threw_now) && threw_now[0] == threw_then[0] + 1 && threw_now[1] == threw_then[1] && threw_now[2] == threw_then[2] && threw_now[3] == threw_then[3] + 1 &&
                               threw_now[4] == threw_then[4];
        Check(one_thing, "rocket: the log counts it as one thrown thing that he shows, with ordinary effects on it and no effect part of its own");
        const bool world_now = world_said && loose_said(loose_now);
        if (!one_thing || !world_now || loose_now[2] != loose_then[2] + 4)
            printf("  rocket, the log: thrown said %d: %d %d %d %d %d, then %d %d %d %d %d | loose said %d %d: %ld %ld %ld, then %ld %ld %ld, fastest %.1f\n", threw_said, threw_then[0], threw_then[1], threw_then[2],
                   threw_then[3], threw_then[4], threw_now[0], threw_now[1], threw_now[2], threw_now[3], threw_now[4], world_said, world_now, loose_then[0], loose_then[1], loose_then[2], loose_now[0], loose_now[1],
                   loose_now[2], fastest),
                fflush(stdout);
        Check(world_now && loose_now[0] > loose_then[0] && loose_now[1] == loose_then[1] && loose_now[2] == loose_then[2] + 4 && fabsf(fastest - 400) < 1,
              "rocket: the log says how often a loose thing was placed in the world, how often Sam's pose was missing for that, how often one slid because it flew, and the fastest: 400 m/s here");
        if (missile->weak) missile->weak->target = nullptr, missile->weak = nullptr;
        Put(missile->e, 0x88, 0);
    }
    {
        const int things_left = static_cast<int>(ARRAYSIZE(g_t)) - g_tn;
        if (things_left < 12) printf("  loose: the pretend game has %d things left\n", things_left), fflush(stdout);
        Check(things_left >= 12, "loose: the pretend game has room for the things of these checks");
        auto spin = [](int i) { return i < 7000 ? (i - 4600) * 0.045 : 2400 * 0.045 + (i < 7076 ? (i - 7000) * 0.0072173 : 76 * 0.0072173 + (i - 7076) * 0.045); };
        auto tick = [&](int i) { more_turn = static_cast<float>(spin(i)), frame(i), more_turn = 0; };
        auto walks_on = [&](int i) {
            TPlace(g_tsam.e, 500 + i * 0.02, 50, 10, static_cast<float>(i) * 0.005f + static_cast<float>(spin(i)));
            pose(start + i * f / 100);
        };
        auto throws = [&](double x, Thing* again = nullptr) {
            Thing* const thing = launch(g_tsam.e, again);
            Put(thing->e, 0x98, 0x8000003), TPlace(thing->e, x, 50, 12, 0);
            return thing;
        };
        auto taken = [&](Thing* thing) {
            if (thing->weak) thing->weak->target = nullptr, thing->weak = nullptr;
            Put(thing->e, 0x88, 0);
        };
        auto twice = [&] {
            Frame* const frames = g_items.ring;
            memcpy(static_cast<void*>(&frames[g_items.frames % kFrames]), &frames[(g_items.frames - 1) % kFrames], sizeof(Frame));
            ++g_items.frames;
            pose(g_echo.ring[(g_echo.ring_count - 1) % kRing].qpc);
        };
        auto worst = [&](Thing* thing, double from, double to, double step, double side, double shift, auto&& where) {
            double farthest = 0;
            for (int k = 0; from + k * step < to + 1e-9; ++k) {
                const double when = from + k * step;
                beside(when, side);
                const double d = away(thing, where(when) + shift, 50, 12);
                if (d > farthest) farthest = d;
            }
            return farthest;
        };
        auto more_of = [](double a, double b) { return a > b ? a : b; };
        auto held_mark = [&](const Thing* thing) {
            const Piece* const piece = PieceOf(thing);
            return piece ? g_mounted.held_at[piece - g_items.piece] : LONG64{-1};
        };

        Thing* const stone = throws(600);
        auto stone_x = [](double i) { return i <= 4601 ? 600.0 : i >= 4638 ? 748.0 : 600.0 + (i - 4601) * 4; };
        for (int i = 4600; i < 4670; ++i) TPlace(stone->e, stone_x(i), 50, 12, 0), tick(i);
        for (int k = 0; k < 5; ++k) beside(4600.5 + k * 0.05);
        const LONG64 mark_1 = held_mark(stone);
        const LONG flew_1 = g_items.flew;
        const double flight = worst(stone, 4601, 4638, 0.25, 1.5, 1.5, stone_x), landed = worst(stone, 4638, 4645, 0.25, 1.5, 1.5, stone_x);
        const bool held_in_flight = held_mark(stone) != mark_1;
        const LONG flights = g_items.flew - flew_1;
        if (!(flight < 0.01 && landed < 0.001 && !held_in_flight && flights == 37))
            printf("  loose, flies and lands: off by %.4f m in flight, %.4f m after landing; held back %d, slid as a flight over %ld pairs of moments (37)\n", flight, landed, held_in_flight, flights), fflush(stdout);
        Check(flight < 0.01 && landed < 0.001 && !held_in_flight && flights == 37,
              "loose: a thing that flies 4 m a moment, lands and then lies is on its way in every step, to a centimetre, from its first metre to its landing; it is never held back, and from the landing on it lies");
        const LONG placed_2 = g_items.in_world, from_him_2 = g_items.not_in_world;
        const LONG64 mark_2 = held_mark(stone);
        const double not_moving = worst(stone, 4650, 4656, 0.1, 1.5, 1.5, stone_x);
        const LONG placed_lying = g_items.in_world - placed_2, from_him_lying = g_items.not_in_world - from_him_2;
        const bool held_lying = held_mark(stone) != mark_2;
        if (!(not_moving < 0.001 && placed_lying == 61 && !from_him_lying && !held_lying))
            printf("  loose, lying: off by %.5f m at most in 61 steps; placed in the world %ld times, from where he stands %ld times, counted as held %d\n", not_moving, placed_lying, from_him_lying, held_lying), fflush(stdout);
        Check(not_moving < 0.001 && placed_lying == 61 && !from_him_lying && !held_lying,
              "loose: a thing lying 150 m away does not move by a millimetre on the copy, in any of 61 steps between and at seven moments, while he walks and turns 5 radians a second; every step placed it in the world and none was counted as a jump");
        beside(4660.3, 2.5);
        const double far_beside = away(stone, 749.5, 50, 12);
        beside(4661.7, 0.4);
        const double near_beside = away(stone, 749.5, 50, 12);
        beside(4662.2, -3);
        const double other_side = away(stone, 749.5, 50, 12);
        if (!(far_beside < 0.001 && near_beside < 0.001 && other_side < 0.001)) printf("  loose, one PC: off by %.5f m with him 2.5 m beside me, %.5f m with 0.4 m, %.5f m with 3 m on the other side\n", far_beside, near_beside, other_side), fflush(stdout);
        Check(far_beside < 0.001 && near_beside < 0.001 && other_side < 0.001,
              "loose: in the one-PC test the copy of the thing stays 1.5 m beside the real one, the shift of the step it was first shown loose in, to a millimetre, wherever the copy of him stands later");
        const uint64_t next_of_sam = Rd<uint64_t>(g_tsam.e, 0x90);
        Put(board->e, 0, U(g_img + kRideVtables[0])), Put(g_tsam.e, 0x80, U(board->e)), Put(g_tsam.e, 0x90, 0);
        bool rode = true;
        for (int i = 4670; i < 4700; ++i) {
            more_way = (i - 4669) * 0.25;
            for (Thing* under : {board, flag}) TPlace(under->e, 500 + i * 0.02 + more_way, 50, 9.9, static_cast<float>(i) * 0.005f + static_cast<float>(spin(i)));
            tick(i);
            rode = rode && g_items.my_ride == board->e;
        }
        more_way = 0;
        Put(g_tsam.e, 0x80, 0), Put(g_tsam.e, 0x90, next_of_sam), Put(board->e, 0, U(g_img + 0x3119BC8));
        const double while_driving = worst(stone, 4675, 4680, 0.1, 2.6, 1.5, stone_x);
        const bool on_his_ride = PieceOf(board) && PieceOf(board)->ride == 1 && PieceOf(board)->shown;
        if (!(rode && on_his_ride && while_driving < 0.001)) printf("  loose, driving: off by %.5f m; he rode in every frame %d, the copy shows his ride %d\n", while_driving, rode, on_his_ride), fflush(stdout);
        Check(rode && on_his_ride && while_driving < 0.001,
              "loose: while he drives a vehicle (25 m/s, turning) the thing that lies does not move by a millimetre, and it keeps its shift though the copy on his ride is shown farther beside me");
        for (int i = 4700; i < 4706; ++i) tick(i);
        twice();
        for (int i = 4706; i < 4711; ++i) tick(i);
        const LONG64 mark_3 = held_mark(stone);
        const double doubled = worst(stone, 4704, 4707, 0.25, 1.5, 1.5, stone_x);
        const bool held_doubled = held_mark(stone) != mark_3;
        tick(4715);
        for (int i = 4790; i <= 4800; ++i) tick(i);
        const double lost_lying = more_of(worst(stone, 4710, 4716, 0.5, 1.5, 1.5, stone_x), worst(stone, 4716, 4790, 9.25, 1.5, 1.5, stone_x));
        const bool held_lost_lying = held_mark(stone) != mark_3;
        PoseRecord* mislaid = nullptr;
        for (int i = 0; i < kRing; ++i)
            if (g_echo.ring[i].qpc == start + 4797 * f / 100) mislaid = &g_echo.ring[i];
        if (mislaid) mislaid->qpc += 1;
        const LONG placed_5 = g_items.in_world, from_him_5 = g_items.not_in_world;
        beside(4795.5);
        const double before_it = away(stone, 749.5, 50, 12);
        beside(4796.5);
        const double no_newer_pose = away(stone, 749.5, 50, 12);
        beside(4797.5);
        const double no_older_pose = away(stone, 749.5, 50, 12);
        beside(4798.5);
        const double after_it = away(stone, 749.5, 50, 12);
        const LONG placed_around = g_items.in_world - placed_5, from_him_around = g_items.not_in_world - from_him_5;
        if (mislaid) mislaid->qpc -= 1;
        if (!(mislaid && before_it < 0.001 && after_it < 0.001 && placed_around == 2 && from_him_around == 2 && no_newer_pose < 8 && no_older_pose < 8))
            printf("  loose, a pose mislaid %d: off by %.5f m before, %.2f m without the newer moment's pose, %.2f m without the older one's, %.5f m after; placed in the world %ld times, from where he stands %ld times\n",
                   mislaid != nullptr, before_it, no_newer_pose, no_older_pose, after_it, placed_around, from_him_around),
                fflush(stdout);
        Check(mislaid && before_it < 0.001 && after_it < 0.001 && placed_around == 2 && from_him_around == 2 && no_newer_pose < 8 && no_older_pose < 8,
              "loose: when his pose of one of the two moments is not in the ring, no pose of another moment is taken for it: in those steps the thing is placed from where he stands, as before run 34 (off by "
              "at most his turn of one moment), the log counts them, and with the next pair of moments it stands in the world again to a millimetre");
        const LONG placed_6 = g_items.in_world, from_him_6 = g_items.not_in_world;
        double shown_again = 0, poses_go_on = 0;
        for (double when : {4800.0, 4800.5, 4803.0, 4830.0}) beside(when), shown_again = more_of(shown_again, away(stone, 749.5, 50, 12));
        for (int i = 4801; i <= 4900; ++i) walks_on(i);
        for (double when : {4850.5, 4899.0}) beside(when), poses_go_on = more_of(poses_go_on, away(stone, 749.5, 50, 12));
        const LONG placed_again = g_items.in_world - placed_6, from_him_again = g_items.not_in_world - from_him_6;
        if (!(shown_again < 0.001 && poses_go_on < 0.001 && placed_again == 6 && !from_him_again))
            printf("  loose, the newest moment again and again: off by %.5f m, and %.5f m while his poses go on; placed in the world %ld times (6), from where he stands %ld times\n", shown_again, poses_go_on, placed_again, from_him_again),
                fflush(stdout);
        Check(shown_again < 0.001 && poses_go_on < 0.001 && placed_again == 6 && !from_him_again,
              "loose: the newest moment shown again and again while nothing new arrives: the thing stands where that moment has it, to a millimetre, and does not creep, also when his poses go on without his gear while he walks and turns on");
        for (int i = 4901; i <= 6900; ++i) walks_on(i);
        const LONG placed_7 = g_items.in_world, from_him_7 = g_items.not_in_world;
        beside(6899.5);
        const double ring_went_round = away(stone, 749.5, 50, 12);
        beside(6900.0);
        const double and_once_more = away(stone, 749.5, 50, 12);
        const LONG placed_round = g_items.in_world - placed_7, from_him_round = g_items.not_in_world - from_him_7;
        if (!(ring_went_round < 0.001 && and_once_more < 0.001 && !placed_round && from_him_round == 2))
            printf("  loose, his poses went round the ring: off by %.3f m, then %.3f m; placed in the world %ld times, his pose of that moment was not there %ld times (2)\n", ring_went_round, and_once_more, placed_round, from_him_round),
                fflush(stdout);
        Check(ring_went_round < 0.001 && and_once_more < 0.001 && !placed_round && from_him_round == 2,
              "loose: when his poses have gone round the ring since (2100 of them without his gear) his pose of the newest moment is gone: the thing still stands where it stood, to a millimetre, and is not "
              "swept along with him; the log counts those steps as without his pose");
        taken(stone);

        for (int i = 6901; i < 6905; ++i) tick(i);
        Thing* const stone2 = throws(640);
        auto stone2_x = [](double i) { return i <= 6906 ? 640.0 : i >= 6936 ? 760.0 : 640.0 + (i - 6906) * 4; };
        for (int i = 6905; i < 6951; ++i) TPlace(stone2->e, stone2_x(i), 50, 12, 0), tick(i);
        for (int k = 0; k < 5; ++k) beside(6905.5 + k * 0.05, 0);
        const double flight_2 = worst(stone2, 6906, 6936, 0.25, 0, 0, stone2_x), lying_2 = worst(stone2, 6938, 6944, 0.1, 0, 0, stone2_x);
        if (!(flight_2 < 0.01 && lying_2 < 0.001)) printf("  loose, two PCs: off by %.4f m in flight, %.5f m lying\n", flight_2, lying_2), fflush(stdout);
        Check(flight_2 < 0.01 && lying_2 < 0.001,
              "loose: with two PCs, where he is shown at his own place, the thing is where the real one is, with no shift: on its way to a centimetre while it flies, and to a millimetre in every step while it lies and he walks and turns");
        taken(stone2);

        for (int i = 6951; i < 6960; ++i) tick(i);
        Thing* const flash = throws(740);
        tick(6960);
        taken(flash);
        for (int i = 6961; i < 6966; ++i) tick(i);
        beside(6959.5);
        const bool too_early = PieceOf(flash) && PieceOf(flash)->shown;
        for (int k = 0; k < 5; ++k) beside(6960.02 + k * 0.03);
        const LONG placed_8 = g_items.in_world, from_him_8 = g_items.not_in_world;
        const double one_moment = worst(flash, 6960.2, 6960.95, 0.15, 1.5, 1.5, [](double) { return 740.0; });
        const LONG placed_once = g_items.in_world - placed_8, from_him_once = g_items.not_in_world - from_him_8;
        beside(6961.0);
        const bool gone_with_it = PieceOf(flash) && !PieceOf(flash)->shown;
        if (!(!too_early && one_moment < 0.001 && placed_once == 6 && !from_him_once && gone_with_it))
            printf("  loose, in one moment only: shown before it %d, off by %.5f m in 6 steps, placed in the world %ld times, from where he stands %ld times, gone after it %d\n", too_early, one_moment, placed_once, from_him_once,
                   gone_with_it),
                fflush(stdout);
        Check(!too_early && one_moment < 0.001 && placed_once == 6 && !from_him_once && gone_with_it,
              "loose: a thing that is in one moment only stands where it was then, to a millimetre, in every step until the next moment, while he turns, and is gone with that moment");

        for (int i = 6966; i < 6970; ++i) tick(i);
        Thing* const dart = throws(641);
        auto dart_x = [](double i) { return i <= 6971 ? 641.0 : 641.0 + (i - 6971) * 4; };
        for (int i : {6970, 6971, 6972, 6975, 6976}) TPlace(dart->e, dart_x(i), 50, 12, 0), tick(i);
        twice();
        for (int i : {6977, 6980, 6981}) TPlace(dart->e, dart_x(i), 50, 12, 0), tick(i);
        for (int k = 0; k < 5; ++k) beside(6970.5 + k * 0.05);
        const LONG64 mark_5 = held_mark(dart);
        const double over_gaps = more_of(worst(dart, 6971, 6975, 0.25, 1.5, 1.5, dart_x), worst(dart, 6977, 6981, 0.25, 1.5, 1.5, dart_x));
        const bool held_over_gaps = held_mark(dart) != mark_5;
        const double handed_twice = worst(dart, 6975, 6977, 0.25, 1.5, 1.5, dart_x);
        const bool held_handed_twice = held_mark(dart) != mark_5;
        if (!(over_gaps < 0.01 && lost_lying < 0.001 && !held_over_gaps && !held_lost_lying))
            printf("  loose, moments lost: off by %.4f m in flight over the gaps (held back %d), %.5f m lying (held %d)\n", over_gaps, held_over_gaps, lost_lying, held_lost_lying), fflush(stdout);
        Check(over_gaps < 0.01 && lost_lying < 0.001 && !held_over_gaps && !held_lost_lying,
              "loose: when the line loses moments (two in a row in a flight, twice; four, and then three quarters of a second of them, while it lies) a thing in flight still slides over the gap, by the pair of "
              "moments before it or the pair after it, also at the newest moment where no pair comes after; and one that lies does not move");
        const bool no_odd_speed = g_items.flew_fastest == g_items.flew_fastest && g_items.flew_fastest < 1000;
        if (!(doubled < 0.001 && handed_twice < 0.01 && !held_doubled && !held_handed_twice && no_odd_speed))
            printf("  loose, one moment twice: off by %.5f m lying (held %d), %.4f m in flight (held %d); the fastest flight in the log %.1f m/s\n", doubled, held_doubled, handed_twice, held_handed_twice, g_items.flew_fastest),
                fflush(stdout);
        Check(doubled < 0.001 && handed_twice < 0.01 && !held_doubled && !held_handed_twice && no_odd_speed,
              "loose: two moments with the same time (one handed over twice): a thing that lies stands, one in flight stays on its way, nothing is counted as a jump, and no speed is worked out over no time");
        taken(dart);

        for (int i = 6982; i < 6990; ++i) tick(i);
        Thing* const fresh = throws(642);
        tick(6990);
        const LONG placed_9 = g_items.in_world, from_him_9 = g_items.not_in_world;
        for (int k = 0; k < 5; ++k) beside(6990.0 + k * 0.2);
        const LONG placed_new = g_items.in_world - placed_9, from_him_new = g_items.not_in_world - from_him_9;
        const double as_new = away(fresh, 643.5, 50, 12);
        const bool held_as_new = held_mark(fresh) == start + 6991 * f / 100;
        TPlace(fresh->e, 646, 50, 12, 0), tick(6991);
        beside(6990.5);
        const double waits = away(fresh, 643.5, 50, 12);
        beside(6991.0);
        const double arrived = away(fresh, 647.5, 50, 12);
        const bool held_waiting = held_mark(fresh) == start + 6991 * f / 100;
        TPlace(fresh->e, 650, 50, 12, 0), tick(6992);
        beside(6990.5);
        const double slides_now = away(fresh, 645.5, 50, 12);
        if (!(as_new < 0.001 && placed_new >= 4 && !from_him_new && waits < 0.001 && arrived < 0.001 && !held_as_new && held_waiting && slides_now < 0.01))
            printf("  loose, at the newest moment: off by %.5f m as new (placed in the world %ld times, from where he stands %ld, held %d), %.5f m waiting, %.5f m at the next moment (counted as held %d), %.4f m once it is known to fly\n",
                   as_new, placed_new, from_him_new, held_as_new, waits, arrived, held_waiting, slides_now),
                fflush(stdout);
        Check(as_new < 0.001 && placed_new >= 4 && !from_him_new && waits < 0.001 && arrived < 0.001 && !held_as_new && held_waiting && slides_now < 0.01,
              "loose: a thing that is new in the newest moment stands where that moment has it; when the next moment has it 4 m on and nothing says yet that it flies, it waits there and is at the new place with "
              "that moment, which is counted as held; when a third moment shows the flight it slides");
        taken(fresh), tick(6993);

        {
            alignas(16) static BYTE cloud_recipe[0x180], parts_of[2][0x100];
            memset(cloud_recipe, 0, sizeof(cloud_recipe)), memset(parts_of, 0, sizeof(parts_of));
            Put(cloud_recipe, 0, U(g_img + kEffectType)), memcpy(cloud_recipe + 8, &one, 4), Put(cloud_recipe, 0x10, 0xEFF7A), Put(cloud_recipe, 0x18, 0x5EC1), Put(cloud_recipe, 0xA8, 1);
            StandIn(kMakeEffect, reinterpret_cast<const void*>(&EMake)), StandIn(kEndEffects, reinterpret_cast<const void*>(&EEnd)), StandIn(kMoveEffect, reinterpret_cast<const void*>(&EMove));
            StandIn(kRemovePart, reinterpret_cast<const void*>(&LRemove));
            const uint64_t keep_parts[4] = {Rd<uint64_t>(g_tsam.e, 0xA0), Rd<uint64_t>(g_tsam.e, 0xA8), Rd<uint64_t>(g_techo.e, 0xA0), Rd<uint64_t>(g_techo.e, 0xA8)};
            const int keep_made = g_e_made, keep_faded = g_e_faded, keep_removed = g_l_removed, deleted_before = g_e_deleted, nothing = 0;
            memcpy(g_tsam.e + 0xA0, &nothing, 4), Put(g_tsam.e, 0xA8, U(parts_of[0])), memcpy(g_techo.e + 0xA0, &nothing, 4), Put(g_techo.e, 0xA8, U(parts_of[1]));
            BYTE* const cloud = g_e_comp[9];
            memset(cloud, 0, sizeof(g_e_comp[9]));
            auto cloud_at = [&](float x, float y, float z) {
                const float there_now[16] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, x, y, z, 1};
                memcpy(cloud + 0xF0, there_now, 0x40);
            };
            for (int i = 7000; i < 7010; ++i) tick(i);
            EOnSam(9, cloud_recipe, 60), cloud[0x194] = 1, cloud_at(640.9f, 50, 11.5f);
            tick(7010);
            cloud_at(790, 50, 12);
            for (int i = 7011; i < 7031; ++i) tick(i);
            auto his_cloud = [&]() -> const BYTE* {
                for (const Effect& made : g_effects.effect)
                    if (made.used && made.source == cloud && made.his) return made.his;
                return nullptr;
            };
            auto cloud_off = [&] {
                const BYTE* const his = his_cloud();
                if (!his || his[0x194] != 1) return 99.0;
                const float* const w = reinterpret_cast<const float*>(his + 0xF0);
                return sqrt((w[12] - 791.5) * (w[12] - 791.5) + (w[13] - 50.0) * (w[13] - 50.0) + (w[14] - 12.0) * (w[14] - 12.0));
            };
            const int placed_0 = g_effects.placed, blind_0 = g_effects.placed_blind;
            beside(7010.5);
            const double at_first = cloud_off();
            beside(7011.5), beside(7014.2);
            const double a_little_later = cloud_off();
            EClear(), EffectsAgain(kSam);
            beside(7015.3);
            const double made_anew = cloud_off();
            const int placed_by_pose = g_effects.placed - placed_0, placed_blindly = g_effects.placed_blind - blind_0;
            Effect* told = nullptr;
            for (Effect& made : g_effects.effect)
                if (made.used && made.source == cloud) told = &made;
            const bool one_point = told && told->places == 1;
            const LONG64 told_at = one_point ? told->place[0].at : 0;
            if (one_point) told->place[0].at = start;
            EClear(), EffectsAgain(kSam);
            beside(7016.4);
            const double too_old = cloud_off();
            const int placed_by_pose_2 = g_effects.placed - placed_0 - placed_by_pose, placed_blindly_2 = g_effects.placed_blind - blind_0 - placed_blindly;
            if (one_point) told->place[0].at = told_at;
            if (!(one_point && placed_by_pose == 2 && !placed_blindly && !placed_by_pose_2 && placed_blindly_2 == 1 && too_old > 0.05 && too_old < 30))
                printf("  effects, the counts of a place in the world: one point %d; set by where he stood at its moment %d times (2), by where he is shown %d (0); with a moment older than his poses: %d (0) and %d (1), %.2f m off\n",
                       one_point, placed_by_pose, placed_blindly, placed_by_pose_2, placed_blindly_2, too_old),
                    fflush(stdout);
            Check(one_point && placed_by_pose == 2 && !placed_blindly && !placed_by_pose_2 && placed_blindly_2 == 1 && too_old > 0.05 && too_old < 30,
                  "effects: the cloud's place in the world was set twice, both times from where he stood at its moment, and counted so; when that moment is older than his poses reach back, no pose of another "
                  "moment is taken for it: it is set from where he is shown, as before run 34, and counted as that");
            if (!(at_first < 0.05 && a_little_later < 0.05 && made_anew < 0.05 && g_e_deleted == deleted_before && !g_items.effects_dead))
                printf("  effects, a blast cloud 150 m away while he turns 70 degrees a second: his is %.2f m from where the blast was in the first step, %.2f m a little later, %.2f m when it is made anew five moments later (faults %ld)\n",
                       at_first, a_little_later, made_anew, g_items.effects_dead),
                    fflush(stdout);
            Check(at_first < 0.05 && a_little_later < 0.05 && made_anew < 0.05 && g_e_deleted == deleted_before && !g_items.effects_dead,
                  "effects: a blast cloud that the game puts in the world 150 m away, right after its start, while he turns 70 degrees a second, is on the copy where the blast was, to 5 cm: in its first step, in the "
                  "steps after it, and when it is made anew for a new body five moments later");
            for (int i = 7031; i < 7061; ++i) {
                const float glow = 1.0f + static_cast<float>(i / 4 % 2);
                memcpy(cloud + 0x150, &glow, 4), tick(i);
            }
            const int points = told ? told->places : 0;
            static Effect whole;
            if (told) memcpy(static_cast<void*>(&whole), told, sizeof(whole));
            auto anew = [&](double when, int* by_pose, int* blindly) {
                const int before = g_effects.placed, before_blind = g_effects.placed_blind;
                EClear(), EffectsAgain(kSam), beside(when);
                *by_pose = g_effects.placed - before, *blindly = g_effects.placed_blind - before_blind;
                return cloud_off();
            };
            auto as_it_was = [&] { memcpy(told->place, whole.place, sizeof(whole.place)), told->places = whole.places; };
            int pose_a = 0, blind_a = 0, pose_b = 0, blind_b = 0, pose_c = 0, blind_c = 0, pose_d = 0, blind_d = 0;
            double many = 99, lost_pose = 99;
            if (points >= 8) {
                many = anew(7050.3, &pose_a, &blind_a);
                PoseRecord *at_it = nullptr, *one_before = nullptr;
                for (int i = 0; i < kRing; ++i) {
                    if (g_echo.ring[i].qpc == told->place[0].at) at_it = &g_echo.ring[i];
                    if (g_echo.ring[i].qpc == start + 7009 * f / 100) one_before = &g_echo.ring[i];
                }
                if (at_it && one_before) {
                    const PoseRecord kept = *at_it;
                    *at_it = *one_before, lost_pose = anew(7050.6, &pose_b, &blind_b), *at_it = kept;
                }
                memmove(static_cast<void*>(told->place), &told->place[points - 4], sizeof(told->place[0]) * 4), told->places = 4;
                anew(7059.5, &pose_c, &blind_c), as_it_was();
                for (int i = 0; i < kEffectPlaces; ++i) told->place[i] = whole.place[(points - 1) % kEffectPlaces], told->place[i].at = start + 7030 * f / 100 + i;
                told->places = kEffectPlaces + 5, anew(7059.7, &pose_d, &blind_d), as_it_was();
            }
            if (!(points >= 8 && many < 0.05 && pose_a == 1 && !blind_a && lost_pose < 0.05 && pose_b == 1 && !blind_b))
                printf("  effects, a flickering cloud: %d points; made anew %.2f m off (by his pose %d, blindly %d); its moment's pose lost: %.2f m off (%d, %d)\n", points, many, pose_a, blind_a, lost_pose, pose_b, blind_b), fflush(stdout);
            Check(points >= 8 && many < 0.05 && pose_a == 1 && !blind_a && lost_pose < 0.05 && pose_b == 1 && !blind_b,
                  "effects: a cloud whose light flickers has many points with the same place in the world: made anew, it is set from where he stood when the place was told, not when it was repeated, to 5 cm; "
                  "also when that one pose was lost and is mixed from its two neighbours");
            if (pose_c || blind_c != 1 || pose_d || blind_d != 1) printf("  effects, a path without its start: by his pose %d, blindly %d; a path that went round: %d, %d\n", pose_c, blind_c, pose_d, blind_d), fflush(stdout);
            Check(!pose_c && blind_c == 1 && !pose_d && blind_d == 1,
                  "effects: when the start of a path is not known (the other PC joined late, or it has gone round) nobody claims to know where he stood when the place was told: it is counted as set from where he is shown");
            for (int i = 0; i < kEffects; ++i)
                if (!g_my_effect[i].used) memset(static_cast<void*>(g_my_effect[i].place), 0x3F, sizeof(g_my_effect[i].place));
            LRemove(g_tsam.e, cloud, 0), EClear();
            memset(cloud, 0, sizeof(g_e_comp[9])), EOnSam(9, cloud_recipe, 61);
            for (int i = 7061; i < 7076; ++i) {
                if (i == 7069) cloud[0x194] = 1, cloud_at(790, 50, 12);
                tick(i);
            }
            auto his_late = [&]() -> const BYTE* {
                for (const Effect& made : g_effects.effect)
                    if (made.used && made.source == cloud && made.his && !made.stop) return made.his;
                return nullptr;
            };
            for (double when : {7063.5, 7065.5}) beside(when);
            const BYTE* const tied = his_late();
            const bool still_tied = tied && !tied[0x194];
            beside(7071.5);
            const BYTE* const placed_late = his_late();
            const float* const late_at = placed_late ? reinterpret_cast<const float*>(placed_late + 0xF0) : nullptr;
            const double late_off = placed_late && placed_late[0x194] ? hypot(late_at[12] - 791.5, late_at[13] - 50.0) : 99;
            if (!(still_tied && late_off < 0.05)) printf("  effects, in the world a moment after its start: tied before that %d, then %.2f m off\n", still_tied, late_off), fflush(stdout);
            Check(still_tied && late_off < 0.05,
                  "effects: one that is tied to him first and gets its place in the world a tenth of a second later is tied to the copy too until then (never at a place that was never told), and then in the world, to 5 cm");
            LRemove(g_tsam.e, cloud, 0), EClear(), ForgetEffects();
            memcpy(g_tsam.e + 0xA0, &keep_parts[0], 8), Put(g_tsam.e, 0xA8, keep_parts[1]), memcpy(g_techo.e + 0xA0, &keep_parts[2], 8), Put(g_techo.e, 0xA8, keep_parts[3]);
            g_e_made = keep_made, g_e_faded = keep_faded, g_l_removed = keep_removed;
        }

        Thing* const reused = throws(790);
        for (int i = 7076; i < 7084; ++i) TPlace(reused->e, 790, 50, 12, 0), tick(i);
        taken(reused);
        for (int i = 7084; i < 7086; ++i) tick(i);
        const Piece* const first_one = PieceOf(reused);
        throws(600, reused);
        for (int i = 7086; i < 7096; ++i) TPlace(reused->e, 600 + (i - 7086) * 4, 50, 12, 0), tick(i);
        double first_off = 0;
        for (int k = 0; k < 5; ++k) beside(7078.05 + k * 0.05);
        for (double when = 7078.3; when < 7082.9 && first_one; when += 0.1) {
            beside(when);
            const double to[3] = {791.5, 50, 12}, lies_off = first_one->entity && first_one->shown ? sqrt(Far2(reinterpret_cast<const double*>(first_one->place), to)) : 99;
            first_off = more_of(first_off, lies_off);
        }
        for (int k = 0; k < 5; ++k) beside(7087.05 + k * 0.05);
        double second_off = 99;
        for (const Piece& q : g_items.piece)
            if (q.used && q.source == reused->e && q.entity && q.shown) second_off = fabs(Rd<double>(q.place, 0) - 1.5 - 605);
        if (!(first_one && first_off < 0.001 && second_off < 0.01)) printf("  loose, a new one where the last stood in memory: the first is off by %.3f m at most, the second by %.3f m\n", first_one ? first_off : -1.0, second_off), fflush(stdout);
        Check(first_one && first_off < 0.001 && second_off < 0.01,
              "loose: when the game makes the next rocket where the last one stood in memory, the copy of the last one goes on lying where it lay, to a millimetre, while he turns 5 radians a second, and the next one flies its own way");
        taken(reused);
    }
    memcpy(&g_thrown.launch.call_original, &keep_launch, 8), g_echo.sam_entity = keep_sam;
    THang(gun, splinter), Put(splinter->e, 0x80, U(gun->e)), frame(7100);
    for (int i = 0; i < kRing; ++i) g_echo.ring[i].qpc = kept_time[i], memcpy(g_echo.ring[i].transform, kept_place[i], 0x40);
    g_echo.ring_count = keep_poses, memcpy(g_body.spot, keep_spot, 0x40);
    const bool held = splinter->weak != nullptr;
    int alive = 0;
    for (const Piece& q : g_items.piece) alive += q.entity != nullptr;
    const int before_all = g_t_removed;
    RemoveItems();
    Check(g_t_removed == before_all + alive && alive >= 6 && PiecesShown() == 0 && !PieceAnimated(g_t[10].model) && ItemsLeaving(), "removed: no piece is touched any more, and we wait until the game has destroyed them");
    ItemsClean(false), TidyIds(true);
    Check(held && !splinter->weak, "package: when the world goes nothing is followed any more");
    Check(PieceOf(pack) && Rd<int>(g_r[2], 8) == 2, "loading: what a piece of his was built from stays held while it still exists");
    TDestroy();
    ItemsClean(false);
    bool even = !ItemsLeaving() && g_items.frames == 0;
    for (int i = 0; i < 11; ++i) even = even && Rd<int>(g_r[i], 8) == 1;
    even = even && Rd<int>(g_t_fade, 8) == 1;
    Check(even, "then every model is given back exactly once");
    Check(g_t_wrong == 0, "no stand-in saw a wrong value");
    GearRehearsal();
    SwapRehearsal();
    MarkRehearsal();
    SensesRehearsal();
    LayersRehearsal();
    PaintRehearsal();
    SoundRehearsal();
    IdsRehearsal();
    GroundRehearsal();
    RideRehearsal();
    FxRehearsal();
    SyncRehearsal();
    ScannerRehearsal(g_img);
    WearRehearsal();
    WetRehearsal();
    Effects2Rehearsal();
    for (auto& q : fakes) StandIn(q.rva, q.fn);
    MountedRehearsal();
    ApartRehearsal();
    Check(g_ids.checked > 20 && g_ids.addresses == 0 && !g_ids.where, "ids: nothing the rehearsal recorded (sounds, steps, effects, frames) had an address in it");
    g_items.on = false;
    g_body.entity = nullptr, g_body.weak.target = nullptr;
}
