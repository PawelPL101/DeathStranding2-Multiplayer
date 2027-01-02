#pragma once

static char g_x[400];
static void X(const char* c) { strncat_s(g_x, c, _TRUNCATE); }
static bool Xs(const char* want) {
    const bool same = !strcmp(g_x, want);
    if (!same) printf("      wanted [%s] got [%s]\n", want, g_x);
    return g_x[0] = 0, same;
}
static BYTE* Res(int i) {
    alignas(16) static BYTE r[24][0x140];
    const int one = 1;
    const uint32_t type = i == 5 || i == 6 ? kMaterialType : i == 7 ? kMoveEffectType : 0x3100000;
    if (Rd<int>(r[i], 8) == 0) Put(r[i], 0, U(g_img + type)), memcpy(r[i] + 8, &one, 4), Put(r[i], 0x10, 0x5E5E0000u + i), Put(r[i], 0x18, 0x1D);
    return r[i];
}
static void XRelease(BYTE* r) { g_t_wrong += Rd<int>(r, 8) < 1, InterlockedDecrement(reinterpret_cast<volatile LONG*>(r + 8)); }

static void LayersRehearsal() {
    static Thing mine[3], his[3];
    static BYTE res[3][0x80], mc[2][0x2EB0];
    Put(g_tsam.e, 0x88, 0), Put(g_techo.e, 0x88, 0);
    for (int i = 0; i < 3; ++i)
        for (Thing* t : {&mine[i], &his[i]}) {
            const int joints = i == 2 ? 120 : 14, parts = 1;
            memcpy(res[i] + 0x60, &parts, 4), memcpy(res[i] + 0x64, &joints, 4), Put(res[i], 0x10, 0x400D0 + i), Put(res[i], 0x18, 0x400D);
            Put(t->e, 0, U(g_img + kCoverVtable)), Put(t->e, 0x98, 0x8000003);
            TModel(t, res[i]);
            for (int j = 0; j < joints; ++j) t->joint[j * 12 + 3] = 1, t->joint[j * 12 + 4] = t == &mine[i] ? 10.0f + i : 0.0f;
            THang(t == &mine[i] ? &g_tsam : &g_techo, t);
        }
    for (int i = 0; i < 2; ++i) Put(mc[i], 0, U(g_img + kModelControlVtable));
    Put(g_tsam.e, 0x5720, U(mc[0])), Put(g_techo.e, 0x7D0, U(mc[1]));
    const float glow[4] = {0.1f, 0.4f, 0.9f, 2.5f}, slow = 3;
    memcpy(mc[0] + 0x2BC0, glow, 16), memcpy(mc[1] + 0x2BE4, &slow, 4);
    const float strips[4] = {0.01f, 0.25f, 1.0f, 200.0f}, power = 0.5f, lit[3] = {1.0f, 0.25f, 0.75f};
    memcpy(mc[0] + 0x2B40, strips, 16), memcpy(mc[0] + 0x2B50, &power, 4), memcpy(mc[0] + 0x2BA0, lit, 12), memcpy(mc[1] + 0x2B74, &slow, 4);
    g_items.frames = 0, g_items.on = true;
    g_echo.sam_entity = g_tsam.e;
    const LONG64 t = Clock(), f = g_echo.freq;
    for (int i = 0; i < 10; ++i) {
        for (int j = 0; j < 14; ++j) mine[1].joint[j * 12 + 5] = i * 0.1f;
        RecordItems(g_tsam.e, nullptr, t + i * f / 100);
    }
    Check(g_items.ring[9].layers == 2, "hood: two loose layers recorded; the big face layer follows the face by itself");
    alignas(16) BYTE at[0x40] = {};
    PlayItems(t + 45 * f / 1000, 0, 0, at);
    const bool ran = PieceAnimated(his[1].model) && PieceAnimated(his[0].model);
    Check(ran && fabsf(his[1].joint[3 * 12 + 5] - 0.45f) < 1e-4f && his[1].joint[3 * 12 + 4] == 11 && his[0].joint[4] == 10 && his[2].joint[4] == 0, "hood: his hood is exactly as far up as mine was");
    Check(fabsf(mine[1].joint[3 * 12 + 5] - 0.9f) < 1e-5f && !PieceAnimated(mine[1].model), "hood: mine is never touched");
    Check(!memcmp(mc[1] + 0x2BB0, glow, 16) && Rd<float>(mc[1], 0x2BE4) == 0, "glow: the strips on his suit go to my colour, at once");
    Check(!memcmp(mc[1] + 0x2B30, strips, 16) && Rd<float>(mc[1], 0x2B74) == 0 && Rd<float>(mc[1], 0x2B50) == 0.5f && !memcmp(mc[1] + 0x2BA0, lit, 12), "glow: and those of his skeleton, with the same power");
    g_items.layers = 0;
    Put(g_tsam.e, 0x88, 0), Put(g_techo.e, 0x88, 0);
    g_items.frames = 0;
}

static bool g_paint_ready = false;
static bool PReady(BYTE*) { return g_paint_ready; }
static void PCopy(BYTE* from, BYTE* to) { X(Rd<BYTE*>(g_tsam.e, 0x2000) == from && to == g_techo.e ? "copy " : "copy-WRONG "); }
static BYTE g_paint_picture[2][0x100];
static void PSteps(int n, LONG64 newest) {
    for (int i = 0; i < n; ++i) g_paint.last[0] = g_paint.last[1] = 0, PlayPaint(g_tsam.e, newest);
}
static void PAdd(BYTE* e, BYTE* recipe) {
    static BYTE own[0x100];
    X(e == g_techo.e && recipe == Res(0) ? "add " : "add-WRONG ");
    Put(own, 0x30, U(recipe)), Put(own, 0x40, U(g_paint_picture[0])), own[0x50] = 1;
    Put(e, 0x2000, U(own));
}
static void PaintRehearsal() {
    static BYTE mine[0x100];
    StandIn(kAddPart, reinterpret_cast<const void*>(&PAdd)), StandIn(kPaintReady, reinterpret_cast<const void*>(&PReady)), StandIn(kCopyPaint, reinterpret_cast<const void*>(&PCopy));
    const int sizes[4] = {512, 512, 1024, 512};
    memcpy(g_paint_picture[0] + 0x98, sizes, 8), memcpy(g_paint_picture[1] + 0x98, sizes + 2, 8);
    Put(mine, 0x30, U(Res(0))), Put(mine, 0x40, U(g_paint_picture[0])), mine[0x50] = 1;
    Put(g_tsam.e, 0x2000, U(mine));
    g_x[0] = 0;
    PSteps(1, 1);
    Check(Xs("add "), "dirt: he gets the same dirt part as Sam first");
    PSteps(3, 1);
    Check(Xs(""), "dirt: nothing is copied before the game says both are ready");
    g_paint_ready = true;
    PSteps(2, 1);
    Check(Xs("copy copy "), "dirt: then from Sam to him");
    for (int i = 0; i < 50; ++i) PlayPaint(g_tsam.e, 1);
    Check(strlen(g_x) <= 10, "dirt: at most 60 pictures a second, however fast the game runs");
    g_x[0] = 0;
    Put(mine, 0x40, U(g_paint_picture[1])), PSteps(3, 1), Put(mine, 0x40, U(g_paint_picture[0]));
    Check(Xs("") && g_paint.odd == 3, "dirt: a picture of another size is counted and named, not copied");
    static Thing feet[2], doll[2], cloth[2];
    static BYTE equip[0x100], part[6][0x100], res[2][0x80], fade[0x40];
    const void* copy = reinterpret_cast<const void*>(+[](BYTE* from, BYTE* to) {
        X(from == part[0] && to == feet[1].e ? "boots " : from == part[2] && to == doll[1].e ? "doll " : from == part[4] && to == cloth[1].e ? "clothes " : Rd<BYTE*>(g_tsam.e, 0x2000) == from && to == g_techo.e ? "body " : "copy-WRONG ");
    });
    const void* add = reinterpret_cast<const void*>(+[](BYTE* e, BYTE* recipe) {
        X(e == cloth[1].e && recipe == Res(5) ? "hides " : "add-WRONG ");
        Put(e, 0x2010, U(fade));
    });
    StandIn(kCopyPaint, copy), StandIn(kAddPart, add);
    Thing* all[6] = {&feet[0], &feet[1], &doll[0], &doll[1], &cloth[0], &cloth[1]};
    for (int i = 0; i < 6; ++i) Put(part[i], 0x30, U(Res(0))), Put(part[i], 0x40, U(g_paint_picture[0])), part[i][0x50] = 1, Put(all[i]->e, 0x2000, U(part[i]));
    for (int i = 0; i < 2; ++i) {
        Put(cloth[i].e, 0, U(g_img + kCoverVtable)), TModel(&cloth[i], res[0]);
        THang(&doll[i], &cloth[i]);
    }
    Put(fade, 0x30, U(Res(5))), Put(cloth[0].e, 0x2010, U(fade));
    Put(equip, 0xF8, U(feet[0].e + 0x20)), Put(g_tsam.e, 0x2020, U(equip));
    const Gear boots = g_body.boots;
    g_body.boots.entity = feet[1].e, g_body.boots.weak.target = feet[1].e + 0x20;
    Piece& q = g_items.piece[kPieces - 1];
    const bool was_used = q.used;
    q.used = q.shown = true, q.seen = 77, q.source = doll[0].e, q.entity = doll[1].e, q.weak.target = doll[1].e + 0x20;
    g_paint.next[0] = g_paint.next[1] = 0;
    PSteps(2, 77);
    Check(!was_used && Xs("body hides doll boots clothes "), "dirt: his boots, Dollman and Dollman's clothes get mine too; the clothes hide with him");
    static Thing extra;
    Put(extra.e, 0, U(g_img + kCoverVtable)), TModel(&extra, res[1]);
    Put(extra.e, 0x90, Rd<uint64_t>(doll[0].e, 0x88)), Put(doll[0].e, 0x88, U(extra.e));
    g_paint.next[0] = g_paint.next[1] = 0;
    PSteps(2, 77);
    Check(Xs("body doll boots clothes ") && g_paint.lone == 1 && g_paint.layers == 1, "dirt: a layer he lacks is counted, the others still get theirs");
    q.used = q.shown = false, q.source = q.entity = nullptr, q.weak.target = nullptr, q.seen = 0;
    g_body.boots = boots;
    Put(g_tsam.e, 0x2020, 0);
    StandIn(kAddPart, reinterpret_cast<const void*>(&PAdd)), StandIn(kCopyPaint, reinterpret_cast<const void*>(&PCopy));
}

static BYTE *g_s_wrap, *g_s_next;
static int g_s_loops = 0, g_s_numbers = 0;
static float g_s_x = 0;
static bool g_s_shot = false;
static void SOriginal(BYTE* wrap, BYTE*) { Put(wrap, 8, U(g_s_next)), g_s_shot = t_his_shot; }
struct SKept {
    int kind;
    BYTE *comp, *sound;
    uint32_t flags;
    int id;
    BYTE joint[0x50], shape[0x20];
};
static SKept g_s_kept[256];
static int g_s_kepts = 0, g_s_onces = 0;
static uint32_t g_s_flags = 0;
static void SKeep(int kind, BYTE* comp, BYTE* sound, uint32_t flags, int id, const BYTE* joint, const BYTE* shape) {
    if (g_s_kepts >= static_cast<int>(ARRAYSIZE(g_s_kept))) g_s_kepts = 0;
    SKept& k = g_s_kept[g_s_kepts++];
    k = {};
    k.kind = kind, k.comp = comp, k.sound = sound, k.flags = flags, k.id = id;
    if (joint) memcpy(k.joint, joint, 0x50);
    if (shape) memcpy(k.shape, shape, 0x20);
}
static void SOnce(BYTE* comp, BYTE* sound, uint32_t flags, const BYTE* joint, const BYTE* shape) {
    flags &= ~kOfMod;
    g_s_x = Rd<float>(joint, 0x10 + 48), g_s_flags = flags, ++g_s_onces;
    SKeep(0, comp, sound, flags, -1, joint, shape);
    const bool unit = Rd<float>(joint, 0x10) == 1 && Rd<float>(joint, 0x10 + 60) == 1;
    X(comp == Rd<BYTE*>(g_techo.e, 0x2008) && (flags & ~6u) == 0x11 && unit && shape ? (sound == Res(1) ? "step " : sound == Res(2) ? "buckle " : sound == Res(4) ? "grunt " : "once-WRONG ") : "once-WRONG ");
}
static int SMake(BYTE* comp, BYTE* sound, const BYTE* joint, const BYTE* shape, uint32_t flags) {
    flags &= ~kOfMod;
    SKeep(1, comp, sound, flags, g_s_loops, joint, shape);
    return X(sound == Res(3) && (flags & ~6u) == 0x11 ? "loop " : "loop-WRONG "), g_s_loops++;
}
static void SStart(BYTE* comp, int id) { SKeep(2, comp, nullptr, 0, id, nullptr, nullptr), X(id == g_s_loops - 1 ? "start " : "start-WRONG "); }
static char g_s_said[8][700];
static int g_s_lines = 0;
static void SHear(const char* fmt, ...) {
    va_list a;
    va_start(a, fmt);
    if (g_s_lines < 8) _vsnprintf_s(g_s_said[g_s_lines++], sizeof(g_s_said[0]), _TRUNCATE, fmt, a);
    va_end(a);
}
static int SSaid(const char* text) {
    int n = 0;
    for (int i = 0; i < g_s_lines; ++i) n += strstr(g_s_said[i], text) != nullptr;
    return n;
}
static void SStop(BYTE*, int id) { X(id == g_s_loops - 1 ? "stop " : "stop-WRONG "); }
static void SNumber(BYTE* e, const char* name, float v) { g_s_numbers += e == g_techo.e && !strcmp(name, "Speed") && v == 1.25f ? 1 : 1000; }
static void IdsRehearsal() {
    BYTE saved[14];
    memcpy(saved, g_img + kRelease, 14);
    StandIn(kRelease, reinterpret_cast<const void*>(&XRelease));
    Ids& t = g_ids;
    TidyIds(true);
    const LONG named = t.named, nameless = t.nameless, twins = t.twins, missing = t.missing, back = t.given_back;
    BYTE* const a = Res(20);
    alignas(16) static BYTE twin[0x40], blank[0x40], many[kIds][0x20];
    memcpy(twin, a, 0x40);
    const Id id = Name(a), again = Name(a);
    Check(!None(id) && id == again && id == IdOf(a) && Rd<int>(a, 8) == 2 && t.named == named + 1 && Find(id) == a, "ids: a thing is named by its own id, held once, and found again");
    Check(None(Name(blank)) && None(Name(nullptr)) && t.nameless == nameless + 1 && !Rd<int>(blank, 8), "ids: one without an id cannot be named");
    Check(Name(twin) == id && Find(id) == a && Rd<int>(twin, 8) == 1 && t.twins == twins + 1, "ids: the same id loaded twice: the first is kept, the other is not held");
    Id other = id;
    other.hi ^= 1;
    Check(!Find(other) && t.missing == missing + 1, "ids: an id this PC does not have finds nothing");
    for (IdEntry& e : t.e) e.asked -= static_cast<LONG64>((kIdKeep + 1) * static_cast<double>(g_echo.freq));
    t.tidied = 0, TidyIds(false);
    Check(Rd<int>(a, 8) == 1 && !Find(id) && t.given_back == back + 1 && !t.count, "ids: what nobody asked for in a while is given back, exactly once");
    Name(a), t.tidied = 0, TidyIds(false);
    Check(Find(id) == a && Rd<int>(a, 8) == 2, "ids: what was asked for lately stays");
    for (int i = 0; i < kIds; ++i) Put(many[i], 0x10, 0x3A000000u + i), Put(many[i], 0x18, 7), Name(many[i]);
    Check(t.full > 0 && t.count == kIds * 3 / 4 && Find(id) == a, "ids: a full table refuses more, and nothing breaks");
    TidyIds(true);
    bool given = Rd<int>(a, 8) == 1 && !t.count;
    for (int i = 0; i < kIds; ++i) given = given && !Rd<int>(many[i], 8);
    Check(given, "ids: when the world goes, everything is given back exactly once");
    static uint64_t pointing[4];
    pointing[1] = U(a);
    Check(!Addresses(pointing, 8) && Addresses(pointing, sizeof(pointing)) == 1, "ids: an address in what would be sent is found");
    const float plain[2] = {1.0f, 0.0f};
    Check(!Addresses(plain, 8), "ids: a 1.0 next to a 0.0 is not taken for an address");
    alignas(8) static uint64_t used[2] = {0x3F800000, 0}, seen[2];
    seen[0] = U(used), seen[1] = U(g_img + 0x1234);
    Check(!Addresses(seen, 8) && Addresses(seen + 1, 8) == 1, "ids: only what points at the game's code or at one of its objects counts");
    const LONG alarms = g_ids.addresses, checks = g_ids.checked;
    const bool quiet = !g_ids.where;
    CheckSent(plain, 8, "plain"), CheckSent(pointing, sizeof(pointing), "an object"), CheckSent(seen, sizeof(seen), "code");
    Check(quiet && g_ids.checked == checks + 3 && g_ids.addresses == alarms + 2 && g_ids.where && !strcmp(static_cast<const char*>(g_ids.where), "an object") && g_ids.where_at == 8 && g_ids.where_object &&
              g_ids.where_points == Rd<uint64_t>(a, 0) - U(g_img),
          "ids: the alarm says in what the first address was, how far in, and what it pointed at");
    g_ids.where = nullptr, g_ids.where_at = 0, g_ids.where_points = 0, g_ids.where_object = false;
    static uint64_t both[4];
    both[1] = U(g_img + 0x1234), both[3] = U(a);
    CheckSent(both, sizeof(both), "code");
    Check(g_ids.addresses == alarms + 4 && g_ids.where_at == 8 && !g_ids.where_object && g_ids.where_points == 0x1234, "ids: ... also when it pointed into the game itself, and of two it is the first");
    g_ids.addresses = alarms, g_ids.checked = checks, g_ids.where = nullptr, g_ids.where_at = 0, g_ids.where_points = 0, g_ids.where_object = false;
    DWORD was;
    VirtualProtect(g_img + kRelease, 14, PAGE_EXECUTE_READWRITE, &was), memcpy(g_img + kRelease, saved, 14), VirtualProtect(g_img + kRelease, 14, was, &was);
}
#include "direct_rehearsal.h"
static float g_heard_at;
static float HeardInStep(BYTE* i, float body = 1) {
    const void *works_out = reinterpret_cast<const void*>(+[](BYTE* x, float) { g_heard_at = Rd<float>(x, 0x124); }), *const keep = g_loudness.hook.call_original;
    memcpy(&g_loudness.hook.call_original, &works_out, 8), memcpy(i + 0x124, &body, 4), g_heard_at = -1;
    LevelHook(i, 0.016f);
    return memcpy(&g_loudness.hook.call_original, &keep, 8), g_heard_at;
}
static void SoundRehearsal() {
    StandIn(kPlayOnce, reinterpret_cast<const void*>(&SOnce)), StandIn(kMakeLoop, reinterpret_cast<const void*>(&SMake)), StandIn(kStartLoop, reinterpret_cast<const void*>(&SStart));
    StandIn(kStopLoop, reinterpret_cast<const void*>(&SStop)), StandIn(kSoundNumber, reinterpret_cast<const void*>(&SNumber)), StandIn(kRelease, reinterpret_cast<const void*>(&XRelease));
    const void *fake = reinterpret_cast<const void*>(&SOriginal), *keep = g_ears.play.call_original;
    memcpy(&g_ears.play.call_original, &fake, 8);
    static BYTE system[0x40], comp[2][0x100], numbers[0x40], wrap[0x110], rep[0x40], part[0x60], inst[3][0x200], handle[4][0x10], box[4][0x30], pack[0x100];
    system[0x20] = 1;
    SetGlobal(kSoundSystem, system);
    const int one = 1;
    const float speed = 1.25f;
    Put(comp[0], 0x40, 1), Put(comp[1], 0x40, 1), Put(g_tsam.e, 0x2008, U(comp[0])), Put(g_techo.e, 0x2008, U(comp[1]));
    memcpy(comp[0] + 0x70, &one, 4), Put(comp[0], 0x78, U(numbers)), Put(numbers, 0, U(g_img + kRttiFloat)), memcpy(numbers + 8, &speed, 4), Put(numbers, 0x18, U("Speed"));
    for (int i = 1; i < 4; ++i) Put(handle[i], 0, U(box[i])), Put(handle[i], 8, 1ull << 59), Put(box[i], 0x20, U(Res(i)));
    Put(rep, 0x20, U(part));
    TPlace(g_tsam.e, 500, 50, 10, 0), TPlace(pack, 499.7, 50, 11.3, 0), Put(pack, 0x80, U(g_tsam.e));
    g_echo.sam_entity = g_tsam.e, g_ears.deaf = 0, g_show = Show{};
    g_show.at[0] = 498.5, g_show.at[1] = 50, g_show.at[2] = 10;
    const float unit[16] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0.5f, 0, 0, 1};
    static const char n_step[] = "sd_sfx_test_step", n_buckle[] = "sd_sfx_test_buckle", n_hum[] = "sd_sfx_test_hum";
    Put(Res(1), 0xB0, U(n_step)), Put(Res(2), 0xB0, U(n_buckle)), Put(Res(3), 0xB0, U(n_hum));
    const float straight[9] = {1, 0, 0, 0, 1, 0, 0, 0, 1};
    memcpy(g_body.spot + 24, straight, 36);
    auto play = [&](const BYTE* owner, int sound, uint32_t flags, BYTE* made) {
        Put(part, 0x48, U(owner)), Put(inst[2], 0x178, U(handle[sound])), Put(wrap, 8, U(inst[2])), memcpy(wrap + 0x40, &flags, 4), memcpy(wrap + 0x80, unit, 64);
        g_s_next = made;
        PlaySoundHook(wrap, rep);
    };
    auto step = [&](LONG64 event) { g_show.event = event, PlaySounds(g_tsam.e); };
    g_x[0] = 0;
    play(g_tsam.e, 1, 0x3B, inst[0]);
    const LONG64 heard = Clock();
    Check(Rd<int>(Res(1), 8) == 2 && g_voices.kept == 1, "sounds: a step of mine is kept for him, and its sound is held");
    step(heard - g_echo.freq / 10);
    Check(Xs("") && g_s_numbers == 1, "sounds: not before its moment; my speed and load are passed on");
    step(heard);
    Check(Xs("step ") && g_s_x == 0.5f, "sounds: played at him, on the same joint");
    step(heard), step(heard + 10);
    Check(Xs(""), "sounds: and only once");
    {
        const int late = g_voices.late;
        const LONG never_before = g_sync.kind[kSyncOnce].never[kWhyLate];
        play(g_tsam.e, 1, 0x3B, inst[0]);
        const LONG64 then = Clock();
        step(then - g_echo.freq / 10);
        const bool not_yet = Xs("") && g_voices.late == late;
        step(then + g_echo.freq / 2), step(then + g_echo.freq / 2), step(then);
        Check(not_yet && Xs("") && g_voices.late == late + 1, "sounds: one that comes more than a quarter second late is left out, and counted once");
        Check(g_sync.kind[kSyncOnce].never[kWhyLate] == never_before + 1, "sync: a one-shot sound that was left out as too late is counted as never started, once");
    }
    bool clean = true;
    for (const SoundNote& n : g_voices.note) clean = clean && (n.state != 2 || (!Addresses(&n.sent, sizeof(n.sent)) && n.sent.sound == IdOf(Res(1))));
    Check(clean, "sounds: what would be sent names the sound by its id, with no address in it");
    play(g_tsam.e, 1, 0x3B, inst[0]);
    const LONG64 again = Clock();
    TidyIds(true), step(again);
    Check(Xs("") && g_voices.unknown == 1 && Rd<int>(Res(1), 8) == 1, "sounds: one this PC does not have is left out, and nothing stays held for it");
    auto retire = [&] {
        for (SoundNote& n : g_voices.note)
            if (n.state == 2 && !n.sent.loop) n.played = true;
    };
    retire();
    {
        play(g_tsam.e, 1, 0x3B, inst[0]);
        const LONG64 late = Clock();
        const int unknown = g_voices.unknown;
        TidyIds(true), step(late), step(late + 10);
        const bool waited = Xs("") && g_voices.unknown == unknown + 1;
        Name(Res(1)), step(late + g_echo.freq / 8);
        const bool came = Xs("step ");
        step(late + g_echo.freq / 8 + 10);
        Check(waited && came && Xs(""), "sounds: one that arrives on this PC within a quarter second of its moment is still played, once (and counted as missing once)");
        play(g_tsam.e, 1, 0x3B, inst[0]);
        const LONG64 never = Clock();
        TidyIds(true), step(never), Name(Res(1)), step(never + g_echo.freq / 2);
        Check(Xs(""), "sounds: later than that it is left out: better nothing than a sound long after its moment");
        retire();
    }
    {
        const LONG checked = g_ids.checked;
        play(g_tsam.e, 1, 0x3B, inst[0]);
        const bool at_writing = g_ids.checked == checked + 1;
        step(Clock());
        Check(at_writing && g_ids.checked == checked + 1 && Xs("step "), "sounds: what I send is checked for addresses where it is written, not on the PC that plays it");
    }
    play(pack, 2, 0x3D, inst[0]);
    step(Clock());
    Check(Xs("buckle ") && fabsf(g_s_x + 0.3f) < 1e-4f, "sounds: a buckle of the backpack sounds at his back");
    const LONG kept_so_far = g_voices.kept;
    play(g_tsam.e, 1, 0x3A, inst[0]);
    Check(g_voices.kept == kept_so_far, "sounds: one without a place in the world is left out");
    play(g_techo.e, 1, 0x3B, inst[0]);
    Check(g_voices.kept == kept_so_far, "sounds: his own are never copied again");
    Res(3)[0x78] = 3, Res(3)[0x79] = 1, Res(1)[0x79] = 1;
    play(g_tsam.e, 3, 0x1B, inst[1]);
    const LONG64 began = Clock();
    step(began), step(began);
    Check(Xs("loop start ") && g_voices.running == 1, "sounds: a lasting sound starts once");
    Check(Res(3)[0x79] == 1 && Res(1)[0x79] == 1, "sounds: the game's own limits are never changed");
    Check(!ForMyEarsOnly("sd_sfx_veh_antigravity_unit") && ForMyEarsOnly("sd_sfx_veh_bike_ev_battery_charge_lp") && ForMyEarsOnly("sd_sfx_veh_bike_ev_battery_warning_yellow") && !ForMyEarsOnly("sd_sfx_veh_impact_water_slide_lp"),
          "sounds: his bike's own jump unit is heard, and the bike in the water; its battery only tells the driver");
    Check(ForMyEarsOnly("sd_vibration_sam_strap_grab_l") && !ForMyEarsOnly("sd_sfx_skeleton_speed"), "sounds: what shakes my controller is not for him");
    Check(ForMyEarsOnly("sd_sfx_sam_battery_recharge_full") && ForMyEarsOnly("sd_sfx_hud_hologram_weapon_resrict_on") && ForMyEarsOnly("sd_sfx_sam_mvmt_jump_mute_ui"),
          "sounds: my battery, my screen and what mutes my menu are not for him");
    bool once = true, both = true;
    for (const char* n : {"sd_sfx_sam_jump_crystal_lp", "sd_sfx_jump_whoosh_sam", "sd_sfx_sam_mvmt_jump_double_whoosh", "sd_sfx_sam_mvmt_jump_whoosh", "sd_sfx_p_ads_throwing_power_rate_lp"}) once = once && ForMyEarsOnly(n);
    for (const char* n : {"sd_sfx_sam_mvmt_jump_rustle", "sd_sfx_baggage_mvmt_jump", "sd_sfx_mvmt_body_land_strong", "sd_sfx_mvmt_melee_whoosh_punch", "sd_sfx_sam_mod_movement_long_heavy"}) both = both && !ForMyEarsOnly(n);
    Check(once, "sounds: the boost of a double jump or a ramp is heard once, only from me");
    Check(both, "sounds: his clothes, his cargo, his landing and his punches are still heard");
    StopSoundHookB(inst[0], 0);
    step(Clock());
    Check(Xs(""), "sounds: another one ends: his goes on");
    const void *none = reinterpret_cast<const void*>(+[](void*, int) {}), *keep_stop = g_ears.stop_b.call_original;
    memcpy(&g_ears.stop_b.call_original, &none, 8);
    StopSoundHookB(inst[1], 0);
    step(Clock() + 10);
    Check(Xs("stop ") && g_voices.running == 0, "sounds: mine ends, so does his");
    {
        const int before = g_voices.unknown;
        play(g_tsam.e, 3, 0x1B, inst[1]);
        TidyIds(true), step(Clock());
        const bool waits = Xs("") && g_voices.unknown == before;
        Name(Res(3)), step(Clock());
        Check(waits && Xs("loop start ") && g_voices.running == 1, "sounds: a lasting one that is still being loaded starts as soon as it is there");
        StopSoundHookB(inst[1], 0), step(Clock() + 10);
        Check(Xs("stop "), "sounds: and ends with mine");
        play(g_tsam.e, 3, 0x1B, inst[1]);
        TidyIds(true), step(Clock() + 60 * g_echo.freq), step(Clock() + 61 * g_echo.freq);
        const bool patient = Xs("") && g_voices.unknown == before;
        Name(Res(3)), step(Clock() + 62 * g_echo.freq);
        Check(patient && Xs("loop start ") && g_voices.running == 1, "sounds: a lasting one that began long before this PC could have it is waited for all the same, and starts when it is there");
        StopSoundHookB(inst[1], 0), step(Clock() + 63 * g_echo.freq);
        const bool ended = Xs("stop ");
        play(g_tsam.e, 3, 0x1B, inst[1]);
        TidyIds(true), step(Clock());
        const LONG64 jump = static_cast<LONG64>((kLoadWait + 1) * static_cast<double>(g_echo.freq));
        g_echo.stood_still -= jump;
        step(Clock());
        const bool gave_up = Xs("") && g_voices.unknown == before + 1;
        Name(Res(3)), step(Clock());
        Check(ended && gave_up && Xs(""), "sounds: one that never comes is given up 15 s after this PC first looked for it, and not started late");
        g_echo.stood_still += jump, g_voices.last = 0, g_voices.budget = 10;
        StopSoundHookB(inst[1], 0), step(Clock() + 10);
    }
    {
        g_x[0] = 0;
        const LONG once_before = g_sync.kind[kSyncOnce].started, lasting_before = g_sync.kind[kSyncLasting].started;
        play(g_tsam.e, 1, 0x3B, inst[0]);
        const LONG64 soon = Clock();
        TidyIds(true);
        const LONG missing = g_ids.missing;
        step(soon - g_echo.freq / 10);
        const bool asked_early = Xs("") && g_ids.missing == missing + 1;
        Name(Res(1)), step(soon);
        const bool on_time = Xs("step ");
        play(g_tsam.e, 3, 0x1B, inst[1]);
        const LONG64 later = Clock();
        TidyIds(true);
        const LONG missing2 = g_ids.missing;
        step(later - g_echo.freq / 10);
        const bool loop_asked = Xs("") && g_ids.missing == missing2 + 1;
        Name(Res(3)), step(later);
        Check(asked_early && on_time && loop_asked && Xs("loop start ") && g_voices.running == 1, "sounds: one that is not due yet is asked for already, so that it is here at its moment");
        Check(g_sync.kind[kSyncOnce].started == once_before + 1 && g_sync.kind[kSyncLasting].started == lasting_before + 1 && g_sync.kind[kSyncOnce].worst < g_echo.freq / 4,
              "sync: a one-shot and a lasting sound that start at their moment are each counted once");
        StopSoundHookB(inst[1], 0), step(Clock() + 10);
        g_x[0] = 0;
        retire();
    }
    play(g_tsam.e, 3, 0x1B, inst[1]);
    step(Clock());
    g_x[0] = 0;
    StopLoops();
    Check(Xs("stop ") && g_voices.running == 0, "sounds: before he is removed all his sounds are stopped");
    {
        step(Clock());
        const bool runs = Xs("loop start ") && g_voices.running == 1 && BodyAlive();
        BYTE* const alive_mark = g_body.weak.target;
        g_body.weak.target = nullptr;
        const bool dead = !BodyAlive() && !HisSounds();
        step(Clock()), StopLoops();
        const bool untouched = Xs("") && g_voices.running == 0;
        bool forgotten = true;
        for (const SoundNote& n : g_voices.note) forgotten = forgotten && (n.state != 2 || n.id < 0);
        g_body.weak.target = alive_mark;
        step(Clock());
        Check(runs && dead && untouched && forgotten && Xs("loop start ") && g_voices.running == 1,
              "sounds: when the game has destroyed his body nothing is stopped on what is left of it, and his lasting sounds start again with his next body");
        g_x[0] = 0, StopLoops(), g_x[0] = 0;
    }
    g_show.at[0] = 485;
    KeepVoice(Res(4));
    step(Clock());
    Check(Xs("loop start grunt "), "grunts: played at his mouth");
    g_voices.budget = 1000, step(Clock());
    for (int i = 0; i < 40; ++i) KeepVoice(Res(4));
    const int capped = g_voices.capped, grunted = g_voices.grunts;
    step(Clock());
    const bool handful = g_voices.grunts == grunted + 20 && g_voices.capped == capped;
    step(Clock() + g_echo.freq / 2);
    g_x[0] = 0;
    Check(handful && g_voices.grunts == grunted + 20 && g_voices.capped == capped + 20, "sounds: never more than a handful at once: the rest waits, and is counted as too many when its quarter second is over");
    StopLoops();
    g_x[0] = 0;
    g_voices.running = kMaxLoops;
    play(g_tsam.e, 3, 0x1B, inst[2]);
    const int waited = g_voices.waited;
    step(Clock()), step(Clock());
    const bool waits = !strstr(g_x, "loop") && g_voices.waited > waited;
    const int wait_count = g_voices.waited;
    step(Clock());
    const bool counted_once = g_voices.waited == wait_count;
    g_voices.running = 0, step(Clock());
    Check(waits && counted_once && strstr(g_x, "loop start"), "sounds: no room for a lasting one is counted once, and it plays when there is");
    StopSoundHookB(inst[2], 0), StopLoops(), g_x[0] = 0;
    g_show.at[0] = 490.5, g_voices.budget = 10;
    const int close = g_voices.close, grunts = g_voices.grunts;
    KeepVoice(Res(4)), step(Clock());
    Check(g_voices.close == close + 1 && g_voices.grunts == grunts && !strstr(g_x, "grunt"), "grunts: nearer than 10 m his grunts and breathing are not heard");
    {
        const LONG kept_before = g_voices.kept;
        InterlockedExchange(&g_voices.dead, 1);
        KeepVoice(Res(4));
        const bool still_kept = g_voices.kept == kept_before + 1;
        InterlockedExchange(&g_voices.dead, 0), InterlockedExchange(&g_voices.rec_dead, 1);
        KeepVoice(Res(4));
        const bool not_kept = g_voices.kept == kept_before + 1;
        InterlockedExchange(&g_voices.rec_dead, 0);
        Check(still_kept && not_kept, "sounds: a fault while his are played does not stop mine being noted for him; a fault while noting mine does");
        for (SoundNote& n : g_voices.note)
            if (n.state == 2 && !n.sent.loop) n.played = true;
    }
    {
        g_show.at[0] = 470, g_voices.budget = 10;
        const int state = g_ears.state;
        const LONG hushed = g_ears.asleep;
        g_ears.state = kResting, g_x[0] = 0;
        KeepVoice(Res(4)), step(Clock());
        const bool quiet = !strstr(g_x, "grunt") && g_ears.asleep == hushed + 1;
        g_ears.state = 1;
        KeepVoice(Res(4)), step(Clock());
        Check(quiet && strstr(g_x, "grunt") && g_ears.asleep == hushed + 1, "grunts: while I rest or sleep I do not hear his breathing; awake I do, from beyond 10 m");
        g_ears.state = state, g_show.at[0] = 490.5;
    }
    {
        static BYTE groan_talk[0x60], groan_msg[0xA0], groan_said[5][0x60], groan_list[0x18];
        const int groan_state = g_ears.state;
        const LONG groans_were = g_voices.groans;
        g_ears.state = 1, g_voices.groans = 0;
        auto heard_from = [&](double at, int which) {
            g_show.at[0] = at, g_voices.budget = 10, g_x[0] = 0;
            const int one = 1;
            memset(groan_said, 0, sizeof(groan_said)), Put(groan_talk, 0x48, U(g_tsam.e));
            groan_said[0][0x35] = 1, groan_said[1][0x34] = 1, groan_said[2][0x33] = groan_said[2][0x30] = 1, Put(groan_said[4], 0x48, U(groan_msg));
            groan_said[which][0x10] = static_cast<BYTE>(0x71 + which), Put(groan_said[which], 0x38, U(Res(4))), Put(groan_list, 0, U(groan_said[which]));
            memcpy(groan_msg + 0x80, &one, 4), Put(groan_msg, 0x88, U(groan_list));
            NoteTalk(groan_talk, groan_msg), step(Clock());
            const bool grunt = strstr(g_x, "grunt") != nullptr;
            for (SoundNote& n : g_voices.note)
                if (n.state == 2 && !n.sent.loop) n.played = true;
            return g_x[0] = 0, grunt;
        };
        const bool growl_far = heard_from(470, 1), shout_far = heard_from(470, 2), words_far = heard_from(470, 4), none_known = g_voices.groans == 0;
        const bool breath_far = heard_from(470, 0), known = g_voices.groans == 1, breath_near = heard_from(486, 0);
        const bool once_known = g_voices.groans == 1 && Reach(Res(4)) == kGroanFar;
        g_voices.groans = 0;
        const bool plain_far = heard_from(470, 3), plain_near = heard_from(486, 3);
        Check(!plain_far && plain_near && g_voices.groans == 1, "groans: a groan without words that the game does not mark as breathing is treated the same");
        Check(growl_far && shout_far && words_far && none_known, "groans: what he says, shouts or growls is heard from 30 m away as before");
        Check(!breath_far && known && breath_near && once_known, "groans: his breathing is not heard from 30 m away, softly from 14 m, and is remembered as breathing once");
        const char* const name_was = Rd<const char*>(Res(3), 0xB0);
        const float carry_was = Rd<float>(Res(3), 0xC0), far_carry = 100000;
        memcpy(Res(3) + 0xC0, &far_carry, 4);
        auto reach_of = [&](const char* n) { return Put(Res(3), 0xB0, U(n)), Reach(Res(3)); };
        const bool jump = reach_of("sam_2521") == 20;
        const bool words = reach_of("sam_1000") == 150 && reach_of("sam_2500") == 150 && reach_of("sq60_005000") == 150 && reach_of("sd_sfx_mvmt_body_land_strong") == 60 && reach_of("sd_sfx_sam_mvmt_tired_lp_01") == 60;
        Put(Res(3), 0xB0, U(name_was)), memcpy(Res(3) + 0xC0, &carry_was, 4);
        Check(jump, "groans: the groan of each jump carries 20 m, however far the game's own number goes");
        Check(words, "groans: his words, his calls, his panting and his landing carry as far as before");
        Check(VoiceKind("sam_2521") == kGroan && VoiceKind("sam_1000") == kSpeech && VoiceKind("sd_sfx_mvmt_body_land_strong") == 0, "groans: a groan, a spoken line and a plain sound are told apart");
        for (int i = 0; i < 600; ++i) KnowGroan(Id{0x9000ull + i, 7});
        Check(KnownGroan(Id{0x9000ull + 599, 7}) && !KnownGroan(Id{0x9000ull + 1, 7}) && !KnownGroan(Id{}), "groans: the list of known ones never overflows: the oldest makes room");
        g_voices.groans = groans_were, g_ears.state = groan_state, g_show.at[0] = 490.5;
    }
    g_x[0] = 0, StopLoops(), g_x[0] = 0;
    const int played = g_voices.played, far_off = g_voices.far_off;
    g_voices.budget = 10;
    g_show.at[0] = 410;
    play(g_tsam.e, 1, 0x3B, inst[0]);
    step(Clock());
    g_x[0] = 0;
    StopLoops();
    Check(Xs("") && g_voices.played == played && g_voices.far_off == far_off + 1, "range: 90 m away nothing of him is heard, and nothing of his is even started");
    Check(Loudness(1.5f, 60) == 1 && Loudness(15, 60) == 1 && Loudness(37.5f, 60) == 0.25f && Loudness(60, 60) == 0 && Loudness(900, 60) == 0, "range: full near me, softer on the way, silent at the end");
    float carries = 1000, whisper = 20;
    memcpy(Res(3) + 0xC0, &carries, 4), memcpy(Res(2) + 0xC0, &whisper, 4);
    Check(Reach(Res(3)) == 60 && Reach(Res(2)) == 20 && Reach(Res(1)) == 60, "range: one that carries a kilometre is cut to 60 m, a quiet one keeps its own");
    static const char crystal[] = "sd_sfx_item_pick_up_chiral_crystal", gear[] = "sd_sfx_item_put_away";
    Put(Res(3), 0xB0, U(crystal));
    const bool small_far = Reach(Res(3)) == 12 && Loudness(49, Reach(Res(3))) == 0 && Loudness(3, Reach(Res(3))) == 1;
    Put(Res(3), 0xB0, U(gear));
    Check(small_far && Reach(Res(3)) == 60, "range: an item picked up is heard from close by only, other sounds as before");
    Put(Res(3), 0xB0, U(n_hum));
    auto sounding = [&](BYTE* i, int sound, uint16_t bits, uint64_t began_at) {
        const float full = 1;
        Put(i, 0x178, U(handle[sound])), memcpy(i + 0x60, &bits, 2), memcpy(i + 0x124, &full, 4), Put(i, 0x1D0, began_at);
    };
    auto later = [&](BYTE* fresh_inst) {
        int count_made = 0;
        for (int ki = 0; ki < g_s_kepts; ++ki) {
            const SKept* kept_call = &g_s_kept[ki];
            if (kept_call->kind == 1) continue;
            const bool short_one = kept_call->kind == 0;
            for (int kj = 0; !short_one && kj < g_s_kepts; ++kj)
                if (g_s_kept[kj].kind == 1 && g_s_kept[kj].id == kept_call->id) kept_call = &g_s_kept[kj];
            if (kept_call->kind == 2) continue;
            static BYTE lw[0x110];
            memset(lw, 0, sizeof(lw));
            const uint32_t given = short_one ? kept_call->flags | 0x20 : kept_call->flags;
            const uint16_t by_bits = static_cast<uint16_t>((given & 1) | (given & 2) << 3 | (given & 4) << 3);
            memcpy(lw + 0x20, kept_call->shape, 0x14), memcpy(lw + 0x40, &given, 4), memcpy(lw + 0x70, kept_call->joint, 0x50), Put(lw, 8, U(fresh_inst));
            memcpy(fresh_inst + 0x60, &by_bits, 2);
            Put(part, 0x48, U(g_techo.e)), g_s_next = fresh_inst;
            PlaySoundHook(lw, rep);
            ++count_made;
        }
        g_s_kepts = 0;
        return count_made;
    };
    static BYTE run[5][0x200];
    sounding(run[0], 3, 0x01, 1), sounding(run[1], 3, 0x11, 2);
    g_voices.away = 37.5f;
    FadeHis(run[0], true, nullptr, false), FadeHis(run[1], true, nullptr, false);
    Check(Rd<float>(run[0], 0x124) == 0.25f && Rd<float>(run[1], 0x124) == 1, "range: his lasting sound is softer, mine is never touched");
    g_voices.away = 3;
    FadeLoops();
    Check(Rd<float>(run[0], 0x124) == 1, "range: and loud again when he is near");
    ForgetHis(run[0]);
    g_voices.away = 50;
    FadeLoops();
    Check(Rd<float>(run[0], 0x124) == 1, "range: a sound that ended is never written to again");
    static const char gun[] = "sd_sfx_weapon_lmg_single_shot", lever[] = "sd_sfx_wp_reload_lever";
    const uint64_t was_named = Rd<uint64_t>(Res(1), 0xB0);
    uint32_t says[2];
    const char* const names[2] = {gun, lever};
    g_show.at[0] = 498.5, g_voices.budget = 10;
    for (int i = 0; i < 2; ++i) {
        Put(Res(1), 0xB0, U(names[i])), g_x[0] = 0, g_s_flags = 0;
        play(pack, 1, 0x3B, inst[0]), step(Clock());
        says[i] = strstr(g_x, "step ") && !strstr(g_x, "WRONG") ? g_s_flags : 0;
    }
    if (says[0] != 0x13 || says[1] != 0x13) printf("  shots: %X %X\n", says[0], says[1]);
    Check(says[0] == 0x13 && says[1] == 0x13, "shots: my shot is played at him as a player's, and so is what else my gun does when my game made it as a player's: nothing is guessed from the name");
    StopLoops(), g_x[0] = 0;
    Put(Res(1), 0xB0, was_named);
    static BYTE fired[0x200];
    sounding(fired, 3, 0x11, 1);
    g_voices.away = 37.5f;
    play(g_techo.e, 3, 0x33, fired);
    Check(g_s_shot && !t_his_shot && IsHis(fired) && Rd<float>(fired, 0x124) == 0.25f, "shots: it counts as his and gets softer with the distance");
    ForgetHis(fired);
    Check(!IsHis(fired), "shots: when it ends nothing is remembered");
    play(g_techo.e, 3, 0x33, fired), sounding(fired, 3, 0x11, 1), play(g_tsam.e, 3, 0x3A, fired);
    Check(!g_s_shot && !IsHis(fired) && Rd<float>(fired, 0x124) == 1, "shots: a shot of mine in the same place of memory is mine again");
    {
        const bool on_was = g_loudness.on;
        g_loudness.on = true;
        static BYTE short_one[0x200], my_one[0x200], placed[0x200];
        sounding(short_one, 3, 0x11, 1), sounding(my_one, 3, 0x11, 2), sounding(placed, 3, 0x01, 3);
        g_voices.away = 37.5f;
        play(g_techo.e, 3, 0x33, short_one);
        const bool softer = HeardInStep(short_one, 1) == 0.25f && HeardInStep(short_one, 1) == 0.25f, mine_full = HeardInStep(my_one, 1) == 1, unseen = HeardInStep(short_one, 0) == 0;
        g_voices.away = 3, FadeLoops();
        const bool near_him = HeardInStep(short_one, 1) == 1;
        g_voices.away = 90, FadeLoops();
        const bool far_off_him = HeardInStep(short_one, 1) == 0;
        if (!softer || !mine_full || !unseen || !near_him || !far_off_him) printf("      (softer %d, mine %d, hidden %d, near %d, far %d)\n", softer, mine_full, unseen, near_him, far_off_him);
        Check(softer && mine_full && unseen && near_him && far_off_him, "loudness: the game sets a sound of his body back to full in every step, and it is heard as soft as he is far all the same; mine is not touched, and a hidden body stays silent");
        g_voices.away = 37.5f, FadeHis(placed, true, nullptr, false);
        const bool as_before = Rd<float>(placed, 0x124) == 0.25f && HeardInStep(placed, 0.25f) == 0.25f && HeardInStep(placed, 0.5f) == 0.5f;
        ForgetHis(short_one), ForgetHis(placed);
        Check(as_before && HeardInStep(short_one, 1) == 1, "loudness: a sound of his that no body plays is left as it is there, and one that has ended is never touched again");
        Hush(my_one), Hush(my_one);
        const bool silent = Hushed(my_one) && HeardInStep(my_one, 1) == 0 && HeardInStep(short_one, 1) == 1;
        ForgetHis(my_one);
        Check(silent && !Hushed(my_one) && HeardInStep(my_one, 1) == 1, "loudness: one that is to be silent is silent in every step, only that one, and not what comes after it in the same place");
        g_loudness.on = false, g_voices.away = 37.5f, sounding(short_one, 3, 0x11, 1), play(g_techo.e, 3, 0x33, short_one);
        const bool fallback = Rd<float>(short_one, 0x124) == 0.25f && HeardInStep(short_one, 1) == 1;
        g_voices.away = 3, FadeLoops();
        Check(fallback && Rd<float>(short_one, 0x124) == 1, "loudness: where the game's code differs his sounds are turned down as they were until then");
        ForgetHis(short_one), g_loudness.on = on_was;
        static NearPage level_page;
        const bool room = level_page.Allocate(g_img, 0x10000000);
        g_loudness.hook.Disable();
        const HowLoud was = g_loudness;
        bool off = room;
        for (const uint32_t at : {kLevel, 0x2693F1Du, 0x26940F7u, 0x1EF473u}) {
            const BYTE byte = g_img[at], other = static_cast<BYTE>(byte ^ 1);
            PutBack(g_img + at, &other, 1), level_page.used = 0, g_loudness.ready = false, PrepareLevel(level_page), off = off && !g_loudness.ready, PutBack(g_img + at, &byte, 1);
        }
        level_page.used = 0, g_loudness.hook = {}, PrepareLevel(level_page);
        const bool as_read = g_loudness.ready;
        memcpy(static_cast<void*>(&g_loudness), &was, sizeof(was));
        if (on_was) g_loudness.hook.Enable();
        Check(off && as_read, "loudness: the game's code is as it was read; one byte that differs, and only this part stays off");
    }
    g_voices.away = 50;
    memset(Res(3) + 0xC0, 0, 4), memset(Res(2) + 0xC0, 0, 4);
    static BYTE* playing[4];
    const int places = 4;
    const void *asks = reinterpret_cast<const void*>(+[](BYTE*, BYTE**) -> uint8_t { return 77; }), *keep_limit = g_ears.limit.call_original;
    memcpy(&g_ears.limit.call_original, &asks, 8);
    for (BYTE*& p : playing) p = reinterpret_cast<BYTE*>(-1);
    const uint64_t keep_list[2] = {Rd<uint64_t>(Res(3), 0xA0), Rd<uint64_t>(Res(3), 0xA8)};
    Put(Res(3), 0xA0, U(playing)), memcpy(Res(3) + 0xAC, &places, 4);
    auto ask = [&](int i, BYTE** out) { return *out = nullptr, SoundLimitHook(run[i], out); };
    auto ask_his = [&](int i, BYTE** out) {
        t_for_him = true;
        const uint8_t a = ask(i, out);
        t_for_him = false;
        return a;
    };
    BYTE* stop = nullptr;
    sounding(run[2], 3, 0x11, 5), sounding(run[3], 3, 0x01, 6), sounding(run[4], 3, 0x01, 7);
    playing[1] = run[1];
    Check(ask(2, &stop) == 77 && !stop, "limits: only mine: the game decides alone, so my own sounds are never doubled");
    Check(ask_his(3, &stop) == 0 && !stop, "limits: his first one may play next to mine");
    t_his_shot = true;
    const bool shot_is_his = ask(2, &stop) == 0 && !stop;
    t_his_shot = false;
    Check(shot_is_his, "limits: a shot of his never uses up the place of mine");
    playing[2] = run[3], FadeHis(run[3], true, nullptr, false);
    Check(ask_his(4, &stop) == 1 && !stop, "limits: his second one is refused (the game's rule for this sound)");
    Check(ask(2, &stop) == 1 && !stop, "limits: my second one is refused as well, as without him");
    Res(3)[0x78] = 1;
    Check(ask(2, &stop) == 0 && stop == run[1], "limits: where the oldest has to stop, mine stops mine");
    Check(ask_his(4, &stop) == 0 && stop == run[3], "limits: and his stops his");
    Res(3)[0x78] = 2;
    const uint16_t softer = 9;
    memcpy(run[3] + 0x62, &softer, 2);
    Check(ask_his(4, &stop) == 0 && stop == run[3] && ask(2, &stop) == 1 && !stop, "limits: where the softest has to stop, the same");
    {
        static BYTE bike[2][0x200];
        sounding(bike[0], 3, 0x01, 3), sounding(bike[1], 3, 0x01, 9);
        for (BYTE*& p : playing) p = reinterpret_cast<BYTE*>(-1);
        playing[0] = bike[0], Res(3)[0x78] = 1;
        const bool his_beside_mine = ask_his(4, &stop) == 0 && !stop;
        playing[1] = run[3];
        *(&stop) = nullptr;
        const bool mine_stops_mine = SoundLimitHook(bike[1], &stop) == 0 && stop == bike[0];
        Check(his_beside_mine && mine_stops_mine, "limits: my own vehicle's sound is mine although it looks like his: his engine starts next to it, and my next one stops only mine");
        for (BYTE*& p : playing) p = reinterpret_cast<BYTE*>(-1);
    }
    ForgetHis(run[3]);
    memcpy(&g_ears.limit.call_original, &keep_limit, 8);
    Put(Res(3), 0xA0, keep_list[0]), Put(Res(3), 0xA8, keep_list[1]);

    {
        retire(), StopLoops(), g_x[0] = 0, g_voices.budget = 10, g_show.at[0] = 498.5;
        Res(3)[0x74] = 1;
        const LONG open = g_voices.running;
        play(g_tsam.e, 3, 0x3B, inst[1]);
        const LONG64 strum = Clock();
        step(strum);
        const bool as_lasting = Xs("loop start ") && g_voices.running == open + 1;
        Stopped(inst[1]);
        step(Clock());
        const bool ended = Xs("stop ") && g_voices.running == open;
        if (!as_lasting || !ended) printf("  guitar: %d %d, %s\n", as_lasting, ended, g_x);
        Check(as_lasting && ended, "guitar: a sound that goes round is told as a lasting one, also when it is marked play once, and his ends with mine");
        Res(3)[0x74] = 0, g_x[0] = 0, g_voices.budget = 10;
        play(g_tsam.e, 1, 0x3B, inst[1]);
        step(Clock());
        Check(Xs("step ") && g_voices.running == open, "guitar: one that is marked play once and does not go round is played once, as before");
        retire(), StopLoops(), g_x[0] = 0;
    }
    {
        static BYTE slow[2][0x200];
        const float one_and_a_half = 1.5f, crawl = 0.05f, usual = 1, still = 0;
        const auto mine = [](float p) { memcpy(g_img + kSoundPace, &p, 4); };
        const auto speed_of = [&](int i) { return Rd<float>(slow[i], 0x198); };
        Res(3)[0x77] = 1;
        mine(crawl);
        const uint16_t said = PaceNow();
        mine(usual);
        const uint16_t said_usual = PaceNow();
        mine(still);
        Check(said == 50 && said_usual == 0 && PaceNow() == 0 && PaceOf(50) == crawl && PaceOf(0) == 1 && PaceOf(1) == 1, "slow motion: what is told of my time: its pace, and nothing at normal speed or in a pause");
        mine(usual), g_pace.his = crawl;
        for (int i = 0; i < 2; ++i) sounding(slow[i], 3, i ? 0x11 : 0x01, 1), memcpy(slow[i] + 0x198, &one_and_a_half, 4);
        FadeHis(slow[0], true, nullptr, false), FadeHis(slow[1], true, nullptr, false);
        const bool at_birth = fabsf(speed_of(0) - 0.075f) < 1e-5f;
        Check(at_birth && speed_of(1) == 1.5f, "slow motion: he is slow and I am not: his sound is slow from its first moment, mine is not touched");
        FadeLoops(), FadeLoops();
        const bool steady = fabsf(speed_of(0) - 0.075f) < 1e-5f;
        g_pace.his = 1, mine(crawl), FadeLoops();
        const bool other_way = fabsf(speed_of(0) - 30) < 1e-3f;
        mine(usual), FadeLoops();
        Check(steady && other_way && speed_of(0) == 1.5f, "slow motion: I am slow and he is not: his sound runs as always; and afterwards it has its own speed again, exactly");
        const float faster = 2;
        g_pace.his = 0.5f, FadeLoops();
        memcpy(slow[0] + 0x198, &faster, 4), FadeLoops();
        const bool taken = speed_of(0) == 1;
        mine(still), FadeLoops();
        const bool paused = speed_of(0) == 1;
        mine(usual), g_pace.his = 1, FadeLoops();
        Check(taken && paused && speed_of(0) == 2, "slow motion: a new speed the game gives his sound counts, and in a pause nothing is changed");
        ForgetHis(slow[0]), g_pace.his = crawl, FadeLoops();
        Check(speed_of(0) == 2, "slow motion: a sound that ended is never written to again");
        Res(3)[0x77] = 0;
        FadeHis(slow[0], true, nullptr, false), FadeLoops();
        Check(speed_of(0) == 2, "slow motion: a sound that does not go with the time (music, voices in the ear) keeps its speed");
        ForgetHis(slow[0]);
        static float ran;
        const void *runs = reinterpret_cast<const void*>(+[](BYTE*, void*) { ran = Rd<float>(g_img, kGraphPace); }), *keep_run = g_pace.run.call_original;
        memcpy(&g_pace.run.call_original, &runs, 8);
        const float clock_now = 0.25f;
        memcpy(g_img + kGraphPace, &clock_now, 4), mine(clock_now), g_pace.his = 1;
        Res(3)[0x77] = 1, FadeHis(slow[0], true, nullptr, false);
        const auto graph = [&](BYTE* i, bool in_its_step) {
            memcpy(g_img + kGraphPace, &clock_now, 4);
            if (in_its_step) PaceGraph(i);
            else RunGraphHook(i, nullptr);
            return Rd<float>(g_img, kGraphPace);
        };
        const bool his_ran = graph(slow[0], true) == 1, elsewhere = graph(slow[0], false) == clock_now && ran == clock_now, mine_ran = graph(slow[1], true) == clock_now;
        Res(3)[0x77] = 0, ForgetHis(slow[0]), FadeHis(slow[0], true, nullptr, false);
        Check(his_ran && elsewhere && mine_ran && graph(slow[0], true) == clock_now, "slow motion: a sound with a clock of its own takes its step at his pace; mine, one that does not go with the time, and other questions stay as the game says");
        memcpy(&g_pace.run.call_original, &keep_run, 8);
        ForgetHis(slow[0]), mine(usual), memcpy(g_img + kGraphPace, &usual, 4);
        {
            static Frame* const ring = g_items.ring;
            const LONG64 keep_frames = g_items.frames, t = Clock();
            if (ring) {
                static Frame was[3];
                memcpy(was, ring, sizeof(was));
                for (int i = 0; i < 3; ++i) ring[i].qpc = t + i * 1000, ring[i].pace = static_cast<uint16_t>(i == 1 ? 50 : 0), ring[i].guitar = static_cast<BYTE>(i == 1 ? 3 : 0);
                g_items.frames = 3;
                step(t + 1200);
                const float shown = g_pace.his;
                const LONG on = g_guitar.his;
                const double away_now = g_show.at[0];
                g_show.at[0] = 400, step(t + 1200);
                const LONG far_away = g_guitar.his;
                g_show.at[0] = away_now, step(t + 2000);
                Check(on == 3 && !far_away && !g_guitar.his, "guitar: his switches are those of the moment that is shown, and off when he is out of hearing");
                Check(shown == crawl && g_pace.his == 1, "slow motion: his pace is the one of the moment that is shown");
                memcpy(ring, was, sizeof(was)), g_items.frames = keep_frames;
            } else Check(false, "slow motion: his pace is the one of the moment that is shown");
        }
        g_pace.his = 1, g_x[0] = 0;
    }
    retire(), StopLoops(), g_x[0] = 0, g_voices.budget = 10, g_show.at[0] = 498.5;
    for (SoundNote& n : g_voices.note)
        if (n.state == 2 && n.sent.loop) n.played = true;
    {
        bool ears = true, world = true, kept_back = true, voice = true;
        for (const char* n : {"sd_ui_unselectable", "sd_ui_photomode_camera_move_lp", "sd_sfx_vh_jump_crystal_lp", "sd_sfx_veh_jump_crystal_st", "sd_sfx_jump_whoosh_bike",
                              "sd_sfx_wpn_equip_first_time_cage_break_stinger", "sd_sfx_rod_ads_in", "sd_sfx_rod_ads_out", "sd_sfx_slow_motion_knockout_takedown"})
            ears = ears && ForMyEarsOnly(n) && !MayCross(n);
        for (const char* n : {"sd_sfx_veh_bike_ev_sam_jump_off", "sd_sfx_vh_e_motorcycle_lp", "sd_sfx_veh_antigravity_unit", "sd_sfx_wpn_p_asr_multi_G1_shot", "se_sfx_gadget_combat_glove_punch_fx",
                              "sd_sfx_baggage_mvmt_jump", "sd_sfx_wpn_p_rod_ads_grab", "sd_sfx_mvmt_body_land_strong"})
            world = world && !ForMyEarsOnly(n) && MayCross(n);
        Check(ears, "leaks: the screen's beeps, a ramp's boost under a vehicle, a first-time jingle, aiming and slow motion are for the ears of the one who does it");
        Check(world, "leaks: his bike's own jump unit and engine, his shots, his glove, his cargo and his landing are still heard");
        for (const char* n : {"", "sd_common_silence", "sd_env_wind_gust", "3119BC8", "sd_sfx_bandit_mvmt_idle_a_01", "sd_sfx_mule_bush_rustling", "sd_sfx_odr_bandit_mvmt_knockout"})
            kept_back = kept_back && !MayCross(n);
        for (const char* n : {"sam_2521", "sq60_005000", "sd_sfx_item_pick_up_chlorobiosis_vox_only", "sd_sfx_sam_mvmt_tired_lp_01", "sd_sfx_sam_idle_rest_sleep_st"}) voice = voice && MayCross(n) && VoiceLike(n);
        Check(kept_back, "leaks: a sound without a name, one of no known family, and the sounds of enemies that are not in his world are not told");
        Check(voice && !VoiceLike("sd_sfx_sam_mvmt_idle_drink_gulp_water") && !VoiceLike("sd_sfx_mvmt_body_land_strong") && !VoiceLike("sd_sfx_sam_mod_movement_long_heavy"),
              "leaks: Sam's voice and breath that the game plays as plain sounds count as voice; drinking, landing and cloth do not");
    }
    {
        static const char beep[] = "sd_ui_unselectable";
        const LONG kept = g_voices.kept;
        Put(Res(2), 0xB0, U(beep));
        play(g_tsam.e, 2, 0x3B, inst[0]);
        Put(Res(2), 0xB0, 0);
        play(g_tsam.e, 2, 0x3B, inst[0]);
        Put(Res(2), 0xB0, U(n_buckle));
        Check(g_voices.kept == kept, "leaks: a menu beep and a nameless sound of Sam are not noted for him");
        play(pack, 2, 0x3D, inst[0]);
        Put(Res(2), 0xB0, U(beep));
        const int refused = g_voices.refused;
        step(Clock());
        Put(Res(2), 0xB0, U(n_buckle));
        Check(Xs("") && g_voices.refused == refused + 1, "leaks: the PC that plays asks the same of whatever arrives: a menu beep is not played, and counted");
        retire();
    }
    {
        g_x[0] = 0, g_show.at[0] = 410;
        play(g_tsam.e, 3, 0x1B, inst[1]);
        step(Clock()), step(Clock());
        const bool silent_far = Xs("") && g_voices.running == 0;
        g_show.at[0] = 470, step(Clock());
        const bool starts = Xs("loop start ") && g_voices.running == 1;
        g_show.at[0] = 437, step(Clock());
        const bool holds = Xs("") && g_voices.running == 1;
        g_show.at[0] = 410, step(Clock());
        const bool ends = Xs("stop ") && g_voices.running == 0;
        g_show.at[0] = 437, step(Clock());
        const bool not_yet = Xs("");
        g_show.at[0] = 470, step(Clock());
        const bool once_more = Xs("loop start ") && g_voices.running == 1;
        Check(silent_far && starts && holds && ends && not_yet && once_more, "range: a lasting sound of his is not started out of hearing, ends when he leaves it and starts again when he is back");
        StopSoundHookB(inst[1], 0), step(Clock() + 10);
        Check(Xs("stop ") && g_voices.running == 0, "range: and it still ends for good when his ends");
    }
    {
        static BYTE made[0x200];
        g_show.at[0] = 498.5, step(Clock());
        sounding(made, 3, 0x01, 1);
        play(g_techo.e, 3, 0x31, made);
        const bool near_full = Rd<float>(made, 0x124) == 1;
        g_show.at[0] = 410, step(Clock());
        Check(near_full && HeardInStep(made) == 0, "range: a sound on his body with the one-shot mark is followed too: begun next to me, silent when he is 90 m away");
        ForgetHis(made), g_x[0] = 0;
    }
    {
        static BYTE early[0x200];
        g_voices.away = 0, g_voices.on = false;
        step(Clock());
        sounding(early, 3, 0x01, 1);
        play(g_techo.e, 3, 0x31, early);
        g_voices.on = true;
        Check(Rd<float>(early, 0x124) == 0, "range: how far he is is known before anything of his can be played: a sound the game makes on his new body 90 m away is silent");
        ForgetHis(early);
    }
    {
        retire(), g_x[0] = 0, g_show.at[0] = 470, g_voices.budget = 10;
        play(g_tsam.e, 3, 0x1B, inst[1]);
        step(Clock());
        const bool runs = Xs("loop start ");
        play(g_tsam.e, 1, 0x3B, inst[0]);
        InterlockedExchange(&g_ears.deaf, 1);
        step(Clock());
        const bool stopped = Xs("stop ") && g_voices.running == 0;
        step(Clock());
        const bool quiet = Xs("");
        InterlockedExchange(&g_ears.deaf, 0);
        Check(runs && stopped && quiet, "faults: once the listener is off, his lasting sounds are stopped and nothing more of his is played");
        {
            const auto fault = [] {
                __try {
                    *reinterpret_cast<volatile int*>(8) = 1;
                } __except (ListenFault(GetExceptionInformation(), 3)) {
                }
            };
            g_ears.faults = 0;
            fault();
            HisEars told;
            for (int i = 0; i < 7; ++i) TakeEars(told, 100u | kWordHere | EarsWord(i * (kSecond / 2)));
            const uint32_t at = told.value[3] | told.value[4] << 8 | told.value[5] << 16 | static_cast<uint32_t>(told.value[6]) << 24;
            const bool lives = Listening() && g_ears.faults == 1 && told.known == 0xFE && (told.value[1] & kEarsListen) && !(told.value[1] & kEarsDeaf) && told.value[2] == 1 &&
                               at == static_cast<uint32_t>(g_ears.fault_at) && at && (told.value[7] & 0x7F) == 3;
            const bool where = ((100u | kWordHere | EarsWord(0)) & 0x1FFFFF) == (100u | kWordHere);
            step(Clock()), g_x[0] = 0;
            const int noted = g_ears.written;
            play(g_tsam.e, 1, 0x3B, inst[0]);
            const bool hears = g_ears.written > noted;
            for (int i = 1; i < kMostListenFaults; ++i) fault();
            const bool ends = g_ears.deaf && !Listening();
            g_ears.faults = 0, g_ears.fault_place = 0, g_ears.fault_code = 0, g_ears.fault_at = 0, g_ears.deaf = 0;
            Check(lives && where && hears && ends, "faults: one fault in the listener costs one sound, the other PC learns where it was, and only two hundred switch it off");
            step(Clock()), g_x[0] = 0;
        }
        retire(), StopSoundHookB(inst[1], 0), step(Clock() + 10), g_x[0] = 0;
        static BYTE left[0x200];
        g_show.at[0] = 498.5, step(Clock());
        sounding(left, 3, 0x01, 1);
        play(g_techo.e, 3, 0x11, left);
        HushHis();
        Check(Rd<float>(left, 0x124) == 0, "faults: after a fault in his sounds, what still sounds of him is turned down to nothing");
        ForgetHis(left), step(Clock()), g_x[0] = 0;
    }
    {
        static const char effort[] = "sam_2521", tired[] = "sd_sfx_sam_mvmt_tired_lp_01";
        retire(), g_x[0] = 0, g_voices.budget = 10, g_show.at[0] = 490.5;
        const int near_before = g_voices.close;
        Put(Res(1), 0xB0, U(effort));
        play(g_tsam.e, 1, 0x3B, inst[0]), step(Clock());
        const bool hushed = Xs("") && g_voices.close == near_before + 1;
        Put(Res(3), 0xB0, U(tired));
        play(g_tsam.e, 3, 0x1B, inst[1]), step(Clock());
        const bool no_breath = Xs("");
        g_show.at[0] = 485, step(Clock());
        const bool breath = Xs("loop start ");
        const int state = g_ears.state;
        g_ears.state = kResting, step(Clock());
        const bool rest = Xs("stop ");
        g_ears.state = state, step(Clock());
        const bool back = Xs("loop start ");
        Put(Res(1), 0xB0, U(n_step)), Put(Res(3), 0xB0, U(n_hum));
        {
            g_show.at[0] = 490.5, step(Clock());
            const bool near_stop = Xs("stop ");
            g_show.at[0] = 489.5, step(Clock());
            const bool not_at_once = Xs("");
            g_show.at[0] = 490.5, step(Clock()), g_show.at[0] = 489.5, step(Clock());
            const bool calm_edge = Xs("");
            g_show.at[0] = 487, step(Clock());
            Check(near_stop && not_at_once && calm_edge && Xs("loop start "),
                  "grunts: his breath is not started and stopped again and again while we walk about 10 m apart: quiet nearer than 10 m, back from 12 m on");
        }
        Check(hushed && no_breath && breath && rest && back, "grunts: his voice and breath played as plain sounds keep to the same rules: not nearer than 10 m, not while I rest, and back afterwards");
        StopSoundHookB(inst[1], 0), step(Clock() + 10), retire(), g_x[0] = 0;
    }
    {
        g_show.at[0] = 470;
        play(g_tsam.e, 3, 0x1B, inst[1]), step(Clock());
        const bool runs = Xs("loop start ");
        SoundNote* his = nullptr;
        for (SoundNote& n : g_voices.note)
            if (n.state == 2 && n.id >= 0) his = &n;
        system[0x20] = 0;
        if (his) EndHisNote(*his);
        const bool not_yet = Xs("");
        system[0x20] = 1;
        step(Clock());
        Check(runs && his && not_yet && Xs("stop ") && g_voices.running == 0, "sounds: a lasting sound that ends while nothing can be played here is stopped as soon as it can be");
        StopSoundHookB(inst[1], 0), g_x[0] = 0;
    }
    {
        g_show.at[0] = 470;
        play(g_tsam.e, 3, 0x1B, inst[1]), step(Clock());
        const bool runs = Xs("loop start ");
        SoundNote* his = nullptr;
        for (SoundNote& n : g_voices.note)
            if (n.state == 2 && n.id >= 0) his = &n;
        system[0x20] = 0;
        if (his) EndHisNote(*his);
        const bool kept_in_mind = g_voices.pendings == 1 && Xs("");
        DropHisLoops();
        system[0x20] = 1;
        step(Clock());
        Check(runs && his && kept_in_mind && Xs("") && !g_voices.pendings, "sounds: a lasting sound that was to be stopped later is forgotten when his body is removed: nothing of it is asked of the next body");
        StopSoundHookB(inst[1], 0), g_x[0] = 0;
    }
    {
        const LONG started = g_sync.kind[kSyncLasting].started, slow = g_sync.kind[kSyncLasting].slow;
        auto never = [] {
            LONG sum = 0;
            for (LONG n : g_sync.kind[kSyncLasting].never) sum += n;
            return sum;
        };
        const LONG never_before = never();
        auto newest = [&](LONG64 from) {
            SoundNote* found = nullptr;
            for (SoundNote& n : g_voices.note)
                if (n.state == 2 && n.sent.loop && n.sent.start >= from) found = &n;
            return found;
        };
        g_show.at[0] = 300;
        LONG64 from = Clock();
        play(g_tsam.e, 3, 0x1B, inst[1]);
        SoundNote* const engine = newest(from);
        if (engine) engine->sent.start -= g_echo.freq;
        step(Clock());
        const bool silent = Xs("");
        g_show.at[0] = 470;
        step(Clock());
        const bool runs = Xs("loop start ") && g_sync.kind[kSyncLasting].started == started + 1;
        const bool not_late = g_sync.kind[kSyncLasting].slow == slow;
        StopSoundHookB(inst[1], 0), step(Clock() + 10);
        const bool ended = Xs("stop ");
        g_show.at[0] = 300;
        from = Clock();
        play(g_tsam.e, 3, 0x1B, inst[1]);
        SoundNote* const short_one = newest(from);
        StopSoundHookB(inst[1], 0);
        if (short_one) short_one->sent.start -= 2 * g_echo.freq, short_one->sent.stop -= g_echo.freq;
        step(Clock());
        g_show.at[0] = 470;
        step(Clock());
        Check(engine && short_one && silent && runs && ended && not_late && Xs("") && never() == never_before && g_sync.kind[kSyncLasting].started == started + 1,
              "sync: a lasting sound that was running before he came into hearing is not counted as late, and one that was over before he came near not as never started");
        g_show.at[0] = 498.5, g_x[0] = 0;
    }
    {
        void* was_open[ARRAYSIZE(g_ears.open)];
        for (size_t i = 0; i < ARRAYSIZE(g_ears.open); ++i) was_open[i] = g_ears.open[i], g_ears.open[i] = reinterpret_cast<void*>(0x1000 + i * 8);
        const LONG kept = g_voices.kept, lost = g_ears.lost;
        play(g_tsam.e, 3, 0x1B, inst[1]);
        Check(g_voices.kept == kept && g_ears.lost == lost + 1, "sounds: a lasting sound of mine that cannot be followed is not told to him (counted), so nothing of mine can go on for ever at his");
        for (size_t i = 0; i < ARRAYSIZE(g_ears.open); ++i) g_ears.open[i] = was_open[i];
        retire(), StopLoops(), g_x[0] = 0;
    }
    {
        static BYTE thing[0x100];
        g_voices.budget = 10;
        Put(thing, 0x80, U(g_tsam.e));
        TPlace(thing, 420, 50, 10, 0);
        g_show.at[0] = 470;
        const int far_before = g_voices.far_off;
        play(thing, 2, 0x3D, inst[0]), step(Clock());
        const bool behind_him = Xs("") && g_voices.far_off == far_before + 1;
        TPlace(thing, 565, 50, 10, 0);
        g_show.at[0] = 430;
        play(thing, 2, 0x3D, inst[0]), step(Clock());
        Check(behind_him && Xs("buckle "), "range: a sound of his that sits far from him goes by its own place: silent 110 m away behind him, heard when it bursts next to me while he is out of range");
        g_show.at[0] = 498.5, retire(), g_x[0] = 0;
    }
    {
        static BYTE ground[0x100], hit[0x200];
        TPlace(ground, 300, 50, 10, 0);
        g_show.at[0] = 410, step(Clock());
        sounding(hit, 3, 0x01, 1);
        t_his_contact = true;
        play(ground, 3, 0x31, hit);
        t_his_contact = false;
        Check(Rd<float>(hit, 0x124) == 0, "range: the sound of his step or his bullet's hit, 90 m away, is silent like everything of his");
        static BYTE grenade[0x100], burst[0x200], hiss[0x200];
        retire(), g_voices.budget = 10, g_x[0] = 0, g_s_kepts = 0;
        const int own_before = g_voices.own_place;
        const LONG faded_before = g_voices.own_faded;
        Put(grenade, 0x80, U(g_tsam.e)), TPlace(grenade, 585, 50, 10, 0);
        play(grenade, 2, 0x3D, inst[0]), step(Clock());
        const bool only_kept = Xs("buckle ") && g_s_kepts == 1 && !t_for_him;
        sounding(burst, 2, 0, 1);
        const int made_later = later(burst);
        const bool loud_here = HeardInStep(burst) == 1;
        step(Clock());
        Check(only_kept && made_later == 1 && loud_here && HeardInStep(burst) == 1,
              "range: a sound of his at a place of its own next to me is at full loudness, and stays so, although he is 90 m away and the game makes the sound only after the mod's call has returned");
        play(grenade, 3, 0x1D, inst[1]), step(Clock());
        const bool loop_kept = Xs("loop start ") && g_s_kepts == 2;
        sounding(hiss, 3, 0, 1);
        const int started_later = later(hiss);
        const bool full_at_5 = HeardInStep(hiss) == 1;
        g_show.at[0] = 380, step(Clock());
        const float at_35 = HeardInStep(hiss);
        Check(loop_kept && started_later == 1 && full_at_5 && fabsf(at_35 - Loudness(35, 60)) < 1e-4f && at_35 > 0.25f,
              "range: a lasting sound of his at a place of its own is turned down in every step by how far that place is from me, not by how far he is");
        Check(g_voices.own_place == own_before + 2 && g_voices.own_faded == faded_before + 2,
              "range: the log can prove it in one run: as many sounds were turned down by a place of their own as were started at one");
        StopSoundHookB(inst[1], 0), step(Clock() + 10), g_x[0] = 0;
        {
            const int lr_left0 = g_voices.left_range;
            memcpy(Res(3) + 0xC0, &carries, 4);
            ForgetHis(hiss), g_show.at[0] = 410, g_s_kepts = 0;
            play(grenade, 3, 0x1D, inst[1]), step(Clock());
            const bool lr_kept = Xs("loop start ");
            sounding(hiss, 3, 0, 1);
            const bool lr_full = later(hiss) == 1 && HeardInStep(hiss) == 1;
            g_show.at[0] = 215, step(Clock());
            const bool lr_far_full = Xs("") && HeardInStep(hiss) == 1;
            g_show.at[0] = 65, step(Clock());
            const float lr_at_350 = HeardInStep(hiss);
            const bool lr_soft = Xs("") && fabsf(lr_at_350 - 0.25f) < 1e-3f;
            g_show.at[0] = -5, step(Clock());
            Check(lr_kept && lr_full && lr_far_full && lr_soft && Xs("stop ") && g_voices.left_range == lr_left0 + 1,
                  "range: a lasting sound of his at a place of its own that the game lets carry a kilometre runs up to 400 m from me: as the game makes it at 200 m, a quarter at 350 m, ended at 420 m");
            StopSoundHookB(inst[1], 0), step(Clock() + 10), g_x[0] = 0;
            memset(Res(3) + 0xC0, 0, 4), g_show.at[0] = 380;
        }
        alignas(16) BYTE odd_place[0x50];
        Identity(odd_place, INFINITY, 0, 0);
        const float by_him = SoundAway(g_tsam.e, odd_place);
        Identity(odd_place, NAN, 60, 0);
        Check(by_him == -1 && SoundAway(g_tsam.e, odd_place) == -1, "range: a place that is not a number is never measured: such a sound goes by how far he is");
        ForgetHis(hiss);
        ForgetHis(burst);
        ForgetHis(hit), g_show.at[0] = 498.5, step(Clock()), g_x[0] = 0;
    }
    {
        static BYTE bl_rocket[0x400], bl_boom[0x200];
        const float bl_blast = 250, bl_everywhere = 200000;
        float bl_was[3];
        memcpy(&bl_was[0], Res(1) + 0xC0, 4), memcpy(&bl_was[1], Res(2) + 0xC0, 4), memcpy(&bl_was[2], Res(4) + 0xC0, 4);
        memcpy(Res(2) + 0xC0, &bl_blast, 4);
        const int bl_state = g_ears.state;
        g_ears.state = 1;
        retire(), g_voices.budget = 10, g_x[0] = 0, g_s_kepts = 0;
        Put(bl_rocket, 0, U(g_img + kThrownVtable)), Put(bl_rocket, 0x358, U(g_tsam.e + 0x20));
        g_show.at[0] = 498.5;
        auto bl_bursts = [&](double bl_x) {
            TPlace(bl_rocket, bl_x, 50, 10, 0);
            ForgetHis(bl_boom), g_s_kepts = 0, g_voices.budget = 10;
            play(bl_rocket, 2, 0x3D, inst[0]), step(Clock());
            sounding(bl_boom, 2, 0, 1);
            return later(bl_boom) == 1 ? Rd<float>(bl_boom, 0x124) : -1.0f;
        };
        const int bl_far0 = g_voices.far_off, bl_own0 = g_voices.own_place, bl_far_heard0 = g_voices.far_heard;
        const float bl_at_120 = bl_bursts(621.5);
        const bool bl_played = Xs("buckle ") && g_voices.far_off == bl_far0 && g_voices.own_place == bl_own0 + 1;
        Check(WhoseSound(bl_rocket) == 1 && bl_played && bl_at_120 == 1.0f,
              "range: the blast of what he fired, 120 m from me, is played and as loud as the game makes it: the game lets that sound carry 250 m (it was cut at 60 m, like his steps)");
        const float bl_at_240 = bl_bursts(741.5);
        const bool bl_soft = Xs("buckle ") && bl_at_240 > 0.01f && bl_at_240 < 0.1f;
        const float bl_at_260 = bl_bursts(761.5);
        const bool bl_silent = Xs("") && bl_at_260 == -1.0f && g_voices.far_off == bl_far0 + 1;
        memcpy(Res(2) + 0xC0, &bl_everywhere, 4);
        const float bl_at_390 = bl_bursts(891.5);
        const bool bl_bound = Xs("buckle ") && bl_at_390 > 0.0f && bl_at_390 < 0.05f;
        g_show.at[0] = 518.5;
        const float bl_at_410 = bl_bursts(891.5);
        Check(bl_soft && bl_silent && bl_bound && Xs("") && bl_at_410 == -1.0f && g_voices.far_off == bl_far0 + 2,
              "range: near the end of its reach (240 of 250 m) a blast is soft, beyond it (260 m) it is not started; one the game says carries 200000 m is heard up to 400 m and no farther");
        g_s_lines = 0;
        LogSounds(SHear);
        char bl_line[64];
        sprintf_s(bl_line, "(farther than 60 m from me: %d)", bl_far_heard0 + 3);
        Check(SSaid(bl_line) == 1, "log: the line 'his sounds, more' says how many of his sounds at a place of their own were started farther than 60 m from me (one run shows that his blasts are heard)");
        memcpy(Res(1) + 0xC0, &bl_everywhere, 4), memcpy(Res(4) + 0xC0, &bl_everywhere, 4);
        retire(), g_voices.budget = 10, g_x[0] = 0, g_s_kepts = 0;
        const int bl_far1 = g_voices.far_off;
        g_show.at[0] = 410;
        play(g_tsam.e, 1, 0x3B, inst[0]), step(Clock());
        const bool bl_body_cut = Xs("") && g_voices.far_off == bl_far1 + 1;
        KeepVoice(Res(4)), step(Clock());
        const bool bl_voice_cut = Xs("") && g_voices.far_off == bl_far1 + 2;
        g_show.at[0] = 455, g_s_kepts = 0;
        play(g_tsam.e, 1, 0x3B, inst[0]), step(Clock());
        ForgetHis(bl_boom), sounding(bl_boom, 1, 0, 1);
        const bool bl_body_soft = Xs("step ") && later(bl_boom) == 1 && fabsf(Rd<float>(bl_boom, 0x124) - Loudness(45, 60)) < 1e-4f && Loudness(45, 60) < 0.12f;
        static const char bl_breath[] = "sd_sfx_sam_mvmt_tired_test";
        Put(Res(2), 0xB0, U(bl_breath));
        g_show.at[0] = 478.5;
        const float bl_breath_at = bl_bursts(621.5);
        const bool bl_breath_cut = Xs("") && bl_breath_at == -1.0f && g_voices.far_off == bl_far1 + 3;
        const float bl_breath_40 = bl_bursts(561.5);
        const bool bl_breath_soft = Xs("buckle ") && fabsf(bl_breath_40 - Loudness(40, 60)) < 1e-4f && Loudness(40, 60) < 0.2f;
        static BYTE bl_line_res[0x100];
        static const char bl_said[] = "sam_1000", bl_scene[] = "sq60_005100", bl_other[] = "sam_foley";
        memcpy(bl_line_res + 0xC0, &bl_everywhere, 4);
        const auto bl_reach = [&](const char* name) { return Put(bl_line_res, 0xB0, U(name)), Reach(bl_line_res); };
        Check(bl_reach(bl_said) == 150 && bl_reach(bl_scene) == 150 && bl_reach(bl_other) == 60 && bl_reach(bl_breath) == 60, "range: what he says in words is heard as far as 150 m, his breath and everything else on him 60 m");
        Put(Res(2), 0xB0, U(n_buckle));
        Check(bl_body_cut && bl_voice_cut && bl_body_soft && bl_breath_cut,
              "range: his voice, his breath and what his body does keep the 60 m although the game says they carry 200000 m: silent 90 m away, turned down at 45 m; a breath that claims a place of its own far from him too");
        memset(Res(2) + 0xC0, 0, 4);
        const float bl_bare_40 = bl_bursts(561.5), bl_bare_70 = bl_bursts(591.5);
        Check(bl_breath_soft && Xs("buckle ") && fabsf(bl_bare_40 - Loudness(40, 60)) < 1e-4f && bl_bare_70 == -1.0f,
              "range: inside the 60 m they keep, his breath at a place of its own and a sound the game gives no reach are turned down as they always were (a fifth at 40 m), not as a blast is");
        memcpy(Res(1) + 0xC0, &bl_was[0], 4), memcpy(Res(2) + 0xC0, &bl_was[1], 4), memcpy(Res(4) + 0xC0, &bl_was[2], 4);
        g_ears.state = bl_state;
        ForgetHis(bl_boom), retire(), g_show.at[0] = 498.5, step(Clock()), g_x[0] = 0;
    }
    {
        retire(), g_voices.budget = 10, g_x[0] = 0, g_show.at[0] = 498.5, step(Clock());
        const uint32_t my_flags[3] = {0x3B, 0x3D, 0x31};
        BYTE who_sent[3] = {9, 9, 9};
        uint32_t who_played[3] = {};
        for (int w = 0; w < 3; ++w) {
            play(w == 1 ? pack : g_tsam.e, 2, my_flags[w], inst[0]);
            for (const SoundNote& n : g_voices.note)
                if (n.state == 2 && !n.sent.loop && !n.played) who_sent[w] = n.sent.who;
            g_s_flags = 0, step(Clock());
            who_played[w] = Xs("buckle ") ? g_s_flags : 0;
        }
        Check(who_sent[0] == 2 && who_sent[1] == 4 && who_sent[2] == 0 && who_played[0] == 0x13 && who_played[1] == 0x15 && who_played[2] == 0x11,
              "who: who made a sound of mine is sent as my game said it (a player, a thing of a player); his copy is started with these marks and never as 'the player at this PC'");
        static BYTE his_blast[0x200], my_blast[0x200], his_next[0x200];
        const LONG odd_before = g_voices.odd;
        g_show.at[0] = 462.5, step(Clock());
        g_s_kepts = 0;
        play(pack, 2, 0x3D, inst[0]), step(Clock());
        sounding(his_blast, 2, 0, 1);
        const int blasts = later(his_blast);
        sounding(my_blast, 2, 0x21, 1), sounding(his_next, 2, 0x21, 2);
        const bool marked = blasts == 1 && Rd<uint16_t>(his_blast, 0x60) == 0x21 && IsHis(his_blast) && InHis(his_blast) && !IsHis(my_blast) && !InHis(my_blast);
        Check(marked && Rd<float>(his_blast, 0x124) == 0.25f && g_voices.odd == odd_before,
              "who: a sound of his that says 'a thing of a player' is his all the same: softer with the distance and in the list of his; my own that looks the same is not");
        {
            const void *asks_game = reinterpret_cast<const void*>(+[](BYTE*, BYTE**) -> uint8_t { return 77; }), *limit_was = g_ears.limit.call_original;
            memcpy(&g_ears.limit.call_original, &asks_game, 8);
            static BYTE* sounding_now[2];
            const int two = 2;
            const uint64_t list_was[2] = {Rd<uint64_t>(Res(2), 0xA0), Rd<uint64_t>(Res(2), 0xA8)};
            const BYTE mode_was = Res(2)[0x78], most_was = Res(2)[0x79];
            Res(2)[0x78] = 3, Res(2)[0x79] = 1;
            sounding_now[0] = his_blast, sounding_now[1] = reinterpret_cast<BYTE*>(-1);
            Put(Res(2), 0xA0, U(sounding_now)), memcpy(Res(2) + 0xAC, &two, 4);
            BYTE* to_stop = nullptr;
            const bool mine_beside_his = SoundLimitHook(my_blast, &to_stop) == 0 && !to_stop;
            sounding_now[1] = my_blast;
            t_for_him = true;
            const bool his_second_refused = SoundLimitHook(his_next, &to_stop) == 1 && !to_stop;
            t_for_him = false;
            Check(mine_beside_his && his_second_refused, "who: the limits count his marked sound as his: my blast starts next to it, and his second one is refused by the game's rule for his own");
            memcpy(&g_ears.limit.call_original, &limit_was, 8);
            Put(Res(2), 0xA0, list_was[0]), Put(Res(2), 0xA8, list_was[1]), Res(2)[0x78] = mode_was, Res(2)[0x79] = most_was;
        }
        ForgetHis(his_blast);
        Check(!IsHis(his_blast) && !InHis(his_blast), "who: when it ends nothing is remembered: the next sound in that place of memory is not taken for his");
        {
            static BYTE unlisted[0x200];
            BYTE* listed[ARRAYSIZE(g_his_shot)];
            for (size_t m = 0; m < ARRAYSIZE(g_his_shot); ++m) listed[m] = g_his_shot[m], g_his_shot[m] = reinterpret_cast<BYTE*>(0x2000 + m * 8);
            const LONG full_before = g_ears.marks_full;
            g_s_kepts = 0, g_voices.budget = 10;
            play(pack, 2, 0x3D, inst[0]), step(Clock());
            sounding(unlisted, 2, 0, 1), later(unlisted);
            for (size_t m = 0; m < ARRAYSIZE(g_his_shot); ++m) g_his_shot[m] = listed[m];
            Check(g_ears.marks_full == full_before + 1 && Rd<float>(unlisted, 0x124) == 1 && g_voices.odd == odd_before + 1 && !InHis(unlisted),
                  "who: when the list of his marked sounds is full that is counted, and the sound is left as the game made it");
            ForgetHis(unlisted);
        }
        {
            static Tables who_tables;
            SetTables(&who_tables, Played());
            static SoundNote probe;
            probe.sent.start = 5, probe.sent.sound = IdOf(Res(1)), Identity(probe.sent.joint, 0, 0, 0);
            int taken = 0, refused_who = 0;
            for (int w = 0; w < 256; ++w) {
                probe.sent.who = static_cast<BYTE>(w);
                const bool fits = who_tables.table[2].good(who_tables.table[2], reinterpret_cast<const BYTE*>(&probe));
                taken += fits, refused_who += !fits && w != 0 && w != 2 && w != 4 && w != 6;
            }
            Check(taken == 4 && refused_who == 252, "who: the other PC may say 'a player', 'a thing of a player', both or neither; anything else, 'the player at this PC' first of all, is refused with its note");
        }
        {
            static BYTE bike[0x200], engine[0x200], engine_wrap[0x110];
            TPlace(bike, 500, 50, 10, 0);
            const uint32_t engine_flags = 0x15;
            memcpy(engine_wrap + 0x40, &engine_flags, 4), Put(engine, 0x178, U(handle[3]));
            BYTE* const rode = g_items.my_ride;
            KeepRideLoop(engine, bike, bike, Res(3), engine_wrap);
            g_items.my_ride = bike, RideSounds(g_tsam.e);
            int engine_who = -1;
            for (SoundNote& n : g_voices.note)
                if (n.state == 2 && n.inst == engine) engine_who = n.sent.who, n.played = true;
            g_items.my_ride = rode, RideSounds(g_tsam.e), ForgetRideLoop(engine);
            Check(engine_who == 4, "who: a lasting sound of what I ride keeps the mark my game gave it when it was made");
        }
        g_show.at[0] = 498.5, retire(), step(Clock()), g_x[0] = 0;
    }
    {
        retire(), g_x[0] = 0, g_show.at[0] = 498.5;
        const LONG64 clock_was = g_echo.stood_still;
        g_voices.budget = 1000, step(Clock());
        const int onces = g_s_onces, capped_before = g_voices.capped, late_before = g_voices.late;
        const LONG no_room = g_voices.full;
        for (int tick = 0; tick < 140; ++tick) {
            g_echo.stood_still -= g_echo.freq / 60;
            if (tick < 120 && tick % 6 != 5) play(g_tsam.e, 1, 0x3B, inst[0]);
            step(Clock());
        }
        Check(g_s_onces == onces + 100 && g_voices.capped == capped_before && g_voices.late == late_before && g_voices.full == no_room,
              "sounds: 50 one-shot sounds a second for two seconds (a gun on full auto with his steps and cases) are all played: none is dropped for being too many");
        retire(), g_voices.budget = 1000, step(Clock());
        const int onces2 = g_s_onces, capped2 = g_voices.capped, held2 = g_voices.held, late2 = g_voices.late;
        const LONG many2 = g_sync.kind[kSyncOnce].never[kWhyMany], never_late2 = g_sync.kind[kSyncOnce].never[kWhyLate];
        for (int k = 0; k < 30; ++k) play(g_tsam.e, 1, 0x3B, inst[0]);
        const LONG64 moment = Clock();
        step(moment);
        const bool first_step = g_s_onces == onces2 + 20 && g_voices.held == held2 + 10 && g_voices.capped == capped2;
        g_echo.stood_still -= g_echo.freq * 7 / 120;
        step(moment + g_echo.freq * 7 / 120);
        const bool next_step = g_s_onces == onces2 + 23 && g_voices.held == held2 + 10 && g_voices.capped == capped2;
        step(moment + g_echo.freq / 2), step(moment + g_echo.freq / 2);
        if (!first_step || !next_step) printf("  budget: played %d waited %d dropped %d\n", g_s_onces - onces2, g_voices.held - held2, g_voices.capped - capped2);
        Check(first_step && next_step && g_s_onces == onces2 + 23 && g_voices.capped == capped2 + 7 && g_voices.late == late2 && g_sync.kind[kSyncOnce].never[kWhyMany] == many2 + 7 &&
                  g_sync.kind[kSyncOnce].never[kWhyLate] == never_late2,
              "sounds: more one-shots at one moment than there is room for wait for the next steps inside their quarter second; what is left then is counted as too many, once, and not as late");
        g_echo.stood_still = clock_was, g_voices.last = 0, g_voices.budget = 10, retire(), g_x[0] = 0;
    }
    {
        static const char far_gun[] = "sd_sfx_wpn_test_far_shot";
        const float carries_from = 7.5f, carries_to = 350;
        const uint32_t new_kind = 0x5EED0001;
        const uint64_t name_was = Rd<uint64_t>(Res(2), 0xB0);
        Put(Res(2), 0xB0, U(far_gun)), memcpy(Res(2) + 0x64, &carries_from, 4), memcpy(Res(2) + 0xC0, &carries_to, 4), memcpy(Res(2) + 0xB8, &new_kind, 4);
        for (Heard& q : g_ears.queue) q.ready = 0;
        g_ears.read = g_ears.written;
        void (*const log_was)(const char*, ...) = g_log_now;
        g_s_lines = 0, g_event_count = 0, g_log_now = SHear;
        play(pack, 2, 0x3D, inst[0]);
        SortSounds();
        g_log_now = log_was;
        Check(SSaid("sd_sfx_wpn_test_far_shot") == 1 && SSaid("carries 7.5 to 350 m by the game's own numbers") == 1,
              "log: the line for a new kind of sound says how far it carries by the game's own numbers");
        Put(Res(2), 0xB0, name_was), memset(Res(2) + 0x64, 0, 4), memset(Res(2) + 0xC0, 0, 4), memset(Res(2) + 0xB8, 0, 4);
        retire(), g_x[0] = 0;
    }
    CleanSounds(false), TidyIds(true);
    bool even = true;
    for (int i = 1; i < 5; ++i) even = even && Rd<int>(Res(i), 8) == 1;
    for (SoundNote& n : g_voices.note) even = even && n.state == 0;
    Check(even, "sounds: loading: everything is given back exactly once");
    Res(3)[0x78] = Res(3)[0x79] = Res(1)[0x79] = 0;
    Put(Res(1), 0xB0, 0), Put(Res(2), 0xB0, 0), Put(Res(3), 0xB0, 0), memset(g_body.spot + 24, 0, 36);
    g_x[0] = 0;
    memcpy(&g_ears.play.call_original, &keep, 8);
    memcpy(&g_ears.stop_b.call_original, &keep_stop, 8);
    SetGlobal(kSoundSystem, nullptr);
    DirectRehearsal();
}

static float g_w_x = 0, g_w_speed = 0;
static BYTE g_w_inst[2][0x300];
static int g_w_made = 0;
static void WPlace(const float* pos, const float*, const float*, void*, int, BYTE* d) { g_w_x = pos[0], memcpy(d + 0x50, pos, 12); }
static void* WStart(void*, const BYTE* d) { return g_w_speed = Rd<float>(d, 0x70), X(Rd<uint32_t>(d, 0x94) ? "start-WRONG " : "start "), g_w_inst[g_w_made++ % 2]; }
static void WMove(void*, BYTE* i, const BYTE* d) { g_w_speed = Rd<float>(d, 0x70), X(i == g_w_inst[(g_w_made + 1) % 2] ? "feed " : "feed-WRONG "); }
static void WStop(BYTE* i, uint8_t soft) { X(i == g_w_inst[(g_w_made + 1) % 2] && !soft ? "end " : "end-WRONG "); }
static int g_w_sum = 0;
static void WText(const BYTE** t, const char* s, int n) { X(*t == g_img + kNoText && n == static_cast<int>(strlen(s)) ? "name " : "name-WRONG "), *t = reinterpret_cast<const BYTE*>(s); }
static void WAdd(BYTE* list, const BYTE* one) {
    const char* name = Rd<const char*>(one, 0);
    if (one[8] != 1 || one[9] || one[10] || one[11]) X("number-WRONG ");
    g_w_sum += Rd<int>(one, 12) * (!strcmp(name, "Skeleton") ? 100 : !strcmp(name, "Shoe") ? 1 : 10000);
    const int n = Rd<int>(list, 0) + 1;
    memcpy(list, &n, 4);
}
static void WFreeText(const BYTE** t) { *t = nullptr, X("free "); }
static void WFreeList(BYTE* list) { X(Rd<int>(list, 0) == 2 ? "list " : "list-WRONG "); }
static int g_w_rings = 0;
static double g_w_ring[6];
static float g_w_matrix[16];
static BYTE* g_w_who = nullptr;
static const BYTE* g_w_data = nullptr;
static void* g_w_got = nullptr;
static void* OStart(void*, const BYTE*) { return g_w_who; }
static void OFeed(void*, const BYTE*) {}
static uint64_t OWater(void*, BYTE*, void*, void*, uint64_t, uint64_t) {
    const double at[3] = {300.5, 5, 1}, to[3] = {300.75, 5, 1};
    alignas(16) const float way[4] = {1, 0, 0, 0};
    g_w_got = StartImpactHook(nullptr, g_w_data);
    FeedImpactHook(g_w_got, g_w_data);
    RippleHook(nullptr, at, to, way, 0.4f, 0.7f);
    return 5;
}
static void OMoves(BYTE*, float) { StartImpactHook(nullptr, g_w_data); }
static void ORing(BYTE*, const double*, const double*, const float*, float, float) {}
static bool WGaps(const BYTE* d) { return Rd<uint32_t>(d, 0x1C) || Rd<uint32_t>(d, 0x94) || d[0xAB] || d[0xAF] || Rd<uint32_t>(d, 0xD4) || Rd<uint64_t>(d, 0xD8); }
static BYTE* g_w_ground;
static void* WStartLate(void*, const BYTE* d) { return X(Rd<BYTE*>(d, 0) == Res(5) && Rd<BYTE*>(d, 8) == g_w_ground ? "start-late " : "start-WRONG "), g_w_inst[g_w_made++ % 2]; }
static char g_sy_said[48][420];
static int g_sy_lines;
static void SyHear(const char* fmt, ...) {
    va_list a;
    va_start(a, fmt);
    if (g_sy_lines < 48) vsprintf_s(g_sy_said[g_sy_lines++], fmt, a);
    va_end(a);
}
static int SySaid(const char* part) {
    int n = 0;
    for (int i = 0; i < g_sy_lines; ++i) n += strstr(g_sy_said[i], part) != nullptr;
    return n;
}
static bool g_sy_bad;
static void SyBad(const wchar_t*, const wchar_t*, const wchar_t*, unsigned, uintptr_t) { g_sy_bad = true; }
static void SyncRehearsal() {
    void (*const log_was)(const char*, ...) = g_log_now;
    static Sync keep;
    keep = g_sync, g_sync = Sync{};
    g_sy_lines = 0, g_log_now = SyHear;
    const LONG64 f = g_echo.freq, t = 1000 * f;
    const Id a = {0x44332211, 7};
    SyncStarted(kSyncOnce, t + f / 100, t, false, "sd_sfx_on_time", a);
    SyncStarted(kSyncOnce, t + f / 2, t, true, "sd_sfx_glove_punch", a);
    SyncStarted(kSyncOnce, t - 5, t, false, nullptr, a);
    const SyncKind& once = g_sync.kind[kSyncOnce];
    Check(once.started == 3 && once.waited == 1 && once.slow == 1 && once.worst == f / 2 && once.sum == f / 100 + f / 2 && g_sy_lines == 1 &&
              SySaid("sync: late, it was not on this PC yet: one-shot sound sd_sfx_glove_punch 11223344, 500 ms after its moment") == 1,
          "sync: what starts is counted with how long after its moment; one that had to be brought first is named in the log");
    SyncStarted(kSyncLasting, t + f / 5, t, false, reinterpret_cast<const char*>(static_cast<uintptr_t>(0x10)), a);
    Check(g_sync.kind[kSyncLasting].started == 1 && g_sy_lines == 2 && SySaid("sync: late: lasting sound 11223344, 200 ms after its moment") == 1,
          "sync: one more than a tenth of a second late is named too; a name that cannot be read gives a line without it, no fault");
    SyncNever(kSyncLasting, kWhyOver, t + f, t, "sd_loop", a), SyncNever(kSyncMove, kWhyLate, t + f, t, nullptr, a), SyncNever(kSyncContact, kWhyNotHere, t, t, nullptr, a);
    Check(g_sync.kind[kSyncLasting].never[kWhyOver] == 1 && g_sync.kind[kSyncMove].never[kWhyLate] == 1 && g_sync.kind[kSyncContact].never[kWhyNotHere] == 1 && g_sy_lines == 4 &&
              SySaid("sync: never started (over before it could start): lasting sound sd_loop 11223344") == 1 && SySaid("sync: never started (too late): move effect 11223344") == 1,
          "sync: what never starts is counted by its reason and named; contacts are only counted");
    for (int i = 0; i < 40; ++i) SyncNever(kSyncCase, kWhyLate, t + f, t, nullptr, a);
    Check(g_sy_lines == kSyncNamed && g_sync.named == kSyncNamed && g_sync.kind[kSyncCase].never[kWhyLate] == 40 && SySaid("no more of these lines") == 1,
          "sync: only the first 30 get a line of their own; all are counted");
    SyncScale(1.0f, true, t), SyncScale(0.3f, true, t + f), SyncScale(0.3f, true, t + 2 * f);
    SyncStarted(kSyncMove, t, t, false, nullptr, a);
    SyncScale(1.0f, true, t + 3 * f), SyncScale(0.2f, false, t + 4 * f), SyncScale(7.0f, true, t + 5 * f);
    Check(g_sync.scaled_steps == 2 && g_sync.scaled_time == 2 * f && g_sync.least == 0.3f && g_sync.most == 1.0f && g_sync.scaled_starts == 1 && !g_sync.scaled,
          "sync: steps and seconds in which my game's time does not run at normal speed are counted, with what started of his meanwhile; not a pause, not a number that makes no sense");
    InterlockedExchange(&g_sync.blows, 9), InterlockedExchange(&g_sync.blow_state, 4), InterlockedExchange(&g_sync.blow_far, 2), InterlockedExchange(&g_sync.blow_his, 1), InterlockedExchange(&g_sync.blow_marked, 1);
    static char out[4][1200];
    int lines = 0;
    LogSync([&](const char* text, auto... x) {
        if (lines < 4) _snprintf_s(out[lines++], _TRUNCATE, text, x...);
    });
    Check(lines == 3 && strstr(out[0], "sync: one-shot sound: started 3 (after their moment avg 170 ms, worst 500 ms; over 250 ms: 1; had to be brought first: 1), never 0 (") &&
              strstr(out[0], " | lasting sound: started 1 (after their moment avg 200 ms, worst 200 ms; over 250 ms: 0; had to be brought first: 0), never 1 (too late 0, not here in time 0, already over 1, too many 0) | effect on him: started 0") &&
              strstr(out[1], "sync: move effect: started 1 ") && strstr(out[1], "empty case: started 0 (after their moment avg 0 ms, worst 0 ms; over 250 ms: 0; had to be brought first: 0), never 40 (too late 40,") &&
              strstr(out[1], "contact: started 0") && strstr(out[1], "never 1 (too late 0, not here in time 1,") &&
              strstr(out[2], "2 steps, 2.0 s (least 0.30, most 1.00), his things started meanwhile 1 | blows of mine: 9 asked, 2 sent (1 of them marked by the game as mine), left out: Sam not striking 4, further than 3 m 2, nearer to him 1"),
          "sync: the three lines of the log say it all, kind by kind");
    {
        SyncSince st;
        const LONG64 h0 = SyncHere(st, true, t), h1 = SyncHere(st, true, t + f / 100);
        SyncHere(st, false, t + f / 50);
        const LONG64 h2 = SyncHere(st, true, t + f / 2), h3 = SyncHere(st, true, t + f / 2 + f / 100);
        const LONG64 h4 = SyncHere(st, true, t + 2 * f);
        Check(h0 == t && h1 == t && h2 == t + f / 2 && h3 == h2 && h4 == t + 2 * f && SyncFrom(t - f, h2) == h2 && SyncFrom(t + f, h2) == t + f,
              "sync: what was running before his things could be played here (he was away or hidden, a game stood still) counts from that moment, not from its own start");
    }
    {
        for (SyncKind& k : g_sync.kind) {
            k.started = k.waited = k.slow = LONG_MAX, k.sum = k.worst = LLONG_MAX / 2;
            for (LONG& n : k.never) n = LONG_MAX / 4;
        }
        g_sy_bad = false;
        const _invalid_parameter_handler before = _set_thread_local_invalid_parameter_handler(&SyBad);
        lines = 0;
        LogSync([&](const char* text, auto... x) {
            if (lines < 4) _snprintf_s(out[lines++], _TRUNCATE, text, x...);
        });
        _set_thread_local_invalid_parameter_handler(before);
        Check(!g_sy_bad && lines == 3 && strstr(out[0], "sync: one-shot sound: started 2147483647 ") && strstr(out[1], "contact: started 2147483647 "),
              "sync: numbers as large as they can get do not break a line of the log");
    }
    g_log_now = log_was, g_sync = keep;
}
static void* WStartWhole(void*, const BYTE* d) { return memcpy(g_w_matrix, d + 0x20, 64), g_w_speed = Rd<float>(d, 0x70), X(Rd<BYTE*>(d, 0) != Res(5) || Rd<BYTE*>(d, 8) != Res(6) || Rd<void*>(d, 0x98) || Rd<int>(d, 0xA0) != -1 || Rd<uint64_t>(d, 0xB0) || d[0xD0] || WGaps(d) ? "start-WRONG " : "start "), g_w_inst[g_w_made++ % 2]; }
static float g_w_away = -2;
static void* WStartAway(void* manager, const BYTE* d) { return g_w_away = t_sound_away, WStartWhole(manager, d); }
static void WRing(BYTE* system, const double* from, const double* to, const float* way, float radius, float strength) {
    X(system == g_em && way[0] == 1 && radius == 0.4f && strength == 0.7f ? "ring " : "ring-WRONG ");
    memcpy(g_w_ring, from, 24), memcpy(g_w_ring + 3, to, 24), ++g_w_rings;
}
static BYTE* WSystem(BYTE* systems) { return systems && Rd<BYTE*>(systems, 0x928) == systems ? g_em : nullptr; }
static const BYTE* OOnThing(BYTE*, BYTE* out, int) {
    const double at[3] = {300, 5, 1};
    const float turn[9] = {0, 1, 0, -1, 0, 0, 0, 0, 1};
    return memcpy(out, at, 24), memcpy(out + 24, turn, 36), out;
}
static void HitsRehearsal(BYTE* d, BYTE* effect);
static void StrikesRehearsal(BYTE* d, BYTE* effect);
static void MaserRehearsal(BYTE* d, BYTE* effect);
static void BodyContactsRehearsal() {
    const void *keep_start = g_echo.start_impact.call_original, *keep_feed = g_echo.feed_impact.call_original, *keep_water = g_steps.water.call_original, *keep_moves = g_steps.moves.call_original, *keep_ring = g_steps.ripple.call_original;
    auto set = [](Detour& d, const void* f) { memcpy(&d.call_original, &f, 8); };
    set(g_echo.start_impact, reinterpret_cast<const void*>(&OStart)), set(g_echo.feed_impact, reinterpret_cast<const void*>(&OFeed)), set(g_steps.water, reinterpret_cast<const void*>(&OWater));
    set(g_steps.moves, reinterpret_cast<const void*>(&OMoves)), set(g_steps.ripple, reinterpret_cast<const void*>(&ORing));
    StandIn(kStartImpact, reinterpret_cast<const void*>(&WStartWhole)), StandIn(kWaterSystem, reinterpret_cast<const void*>(&WSystem)), StandIn(kRipple, reinterpret_cast<const void*>(&WRing));
    static BYTE d[0xE0], world[0x930], effect[2][0x300];
    Put(world, 0x928, U(g_w_inst[0])), SetGlobal(kWaterWorld, world);
    auto* const sam = g_echo.sam_entity;
    static Stats was;
    was = g_echo.s;
    g_echo.sam_entity = g_tsam.e, g_echo.s.x = 300, g_echo.s.y = 5, g_echo.s.z = 1;
    const int none = -1;
    const float at[16] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 300.5f, 5, 1, 1}, fast = 2.5f;
    Put(d, 0, U(Res(5))), Put(d, 8, U(Res(6))), memcpy(d + 0x20, at, 64), memcpy(d + 0x70, &fast, 4), memcpy(d + 0xA0, &none, 4), d[0xD0] = 1, Put(d, 0xB0, 7);
    const uint64_t code = U(g_img + 0x1238);
    const uint32_t half = static_cast<uint32_t>(code >> 32);
    memcpy(d + 0x1C, &half, 4), memcpy(d + 0x90, &code, 8), memset(d + 0xAB, 0x7F, 5), memcpy(d + 0xD4, &half, 4), memcpy(d + 0xD8, &code, 8);
    g_w_data = d, g_w_who = effect[0];
    memset(g_w_inst[0], 0, 0x300), memset(g_w_inst[1], 0, 0x300), Put(world, 0x928, U(world));
    g_x[0] = 0;
    ForgetSteps();
    const LONG before = g_steps.written;
    WaterOfMovesHook(nullptr, g_t[39].e, nullptr, nullptr, 0, 0);
    Check(g_steps.written == before, "water: what somebody else's animation makes is not taken");
    RippleHook(nullptr, g_w_ring, g_w_ring, at, 1, 1);
    Check(g_steps.written == before, "water: a ring of somebody else is not taken");
    Check(WaterOfMovesHook(nullptr, g_tsam.e, nullptr, nullptr, 0, 0) == 5 && g_w_got == effect[0] && g_steps.written == before + 2 && !t_mine, "water: what Sam's animations make is taken: one contact and one ring");
    bool bare = false;
    for (LONG i = before; i < before + 2; ++i) {
        const Step& s = g_steps.ring[i % kSteps];
        if (s.kind == kLasting || s.kind == kOneTime) bare = !Addresses(&s, sizeof(Step)) && GoodStep(g_steps, s) && Rd<uint32_t>(s.raw, 0x90) == static_cast<uint32_t>(code);
    }
    Check(bare, "contacts: what the game's memory held between a block's values does not go along, the values do");
    g_show.event = Clock(), g_w_made = 0;
    const LONG contacts_before = g_sync.kind[kSyncContact].started;
    RunSteps(true);
    Check(Xs("start ring ") && g_w_matrix[12] == 299.0f && g_w_matrix[0] == 1 && g_w_speed == 2.5f && g_w_ring[0] == 299.0 && g_w_ring[3] == 299.25, "water: both again where he is, marked as nobody's");
    Check(g_sync.kind[kSyncContact].started == contacts_before + 2, "sync: his contacts that are given to the game are counted");
    {
        const LONG first = g_steps.written, capped = g_steps.capped;
        const Step a_ring = g_steps.ring[(before + 1) % kSteps].kind == kRipples ? g_steps.ring[(before + 1) % kSteps] : g_steps.ring[before % kSteps];
        const LONG64 t = Clock();
        for (int i = 0; i < 300; ++i) {
            Step& s = g_steps.ring[(first + i) % kSteps];
            s = a_ring, s.qpc = t, s.played = false;
        }
        g_steps.written = first + 300, g_steps.budget = 64, g_steps.ran = t, g_show.event = t, g_w_rings = 0;
        RunSteps(true);
        const int rings = g_w_rings;
        const bool few = a_ring.kind == kRipples && rings >= 32 && rings <= 66 && g_steps.capped - capped == 300 - rings;
        RunSteps(true);
        Check(few && g_w_rings == rings, "contacts: more at once than he could ever make are not all given to the game, and none of them is played later");
        g_steps.budget = 64, g_x[0] = 0, g_steps.written = first;
    }
    Check(g_w_inst[0][0x241] == 0, "water: a lasting one stays open");
    Sleep(40);
    FeedImpactHook(effect[0], d);
    Check(g_steps.written == before + 2, "water: data outside Sam's animation is not taken");
    t_mine = true, FeedImpactHook(effect[0], d), FeedImpactHook(effect[0], d), t_mine = false;
    Check(g_steps.written == before + 3, "water: data comes every frame; 30 a second are kept");
    g_show.event = Clock();
    RunSteps(true);
    Check(Xs("feed ") && g_w_speed == 2.5f, "water: then it is fed, not started again");
    WaterOfMovesHook(nullptr, g_tsam.e, nullptr, nullptr, 0, 0), g_show.event = Clock(), RunSteps(true);
    Check(Xs("end start ring "), "water: the next splash at the same place in memory is a new one");
    Sleep(170);
    g_show.event = Clock(), RunSteps(true);
    Check(Xs("end "), "water: and ends when mine ended");

    static BYTE rep[0x40], actor[0x80];
    Put(rep, 0x10, U(actor)), Put(actor, 0x78, U(g_tsam.e));
    static const void* thing_table[2] = {nullptr, reinterpret_cast<const void*>(&OOnThing)};
    static BYTE thing[8];
    const float local[16] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0.5f, 0, 0.25f, 1};
    Put(thing, 0, U(thing_table)), Put(d, 0x98, U(thing)), memcpy(d + 0xA0, &none, 4), memcpy(d + 0x20, local, 64), g_w_who = effect[1];
    ContactOfMovesHook(rep, 0.01f);
    g_show.event = Clock(), g_w_made = 0, RunSteps(true);
    Check(Xs("start ") && g_w_matrix[12] == 298.5f && g_w_matrix[13] == 5.5f && g_w_matrix[14] == 1.25f && g_w_matrix[1] == 1 && g_w_matrix[4] == -1, "contacts: one that is tied to a moving thing gets its place in the world");
    Put(d, 0x98, 0), memcpy(d + 0x20, at, 64);
    Sleep(170), g_show.event = Clock(), RunSteps(true);
    Check(Xs("end "), "contacts: and ends too");
    {
        const double my_x = g_echo.s.x;
        StandIn(kStartImpact, reinterpret_cast<const void*>(&WStartAway));
        ContactOfMovesHook(rep, 0.01f);
        g_echo.s.x += 30;
        g_w_away = -2, g_show.event = Clock(), g_x[0] = 0;
        RunSteps(true);
        const double me[3] = {g_echo.s.x, g_echo.s.y, g_echo.s.z};
        const float expected = static_cast<float>(sqrt(Away(g_w_matrix + 12, me)));
        const bool made = strstr(g_x, "start") != nullptr;
        g_echo.s.x = my_x;
        StandIn(kStartImpact, reinterpret_cast<const void*>(&WStartWhole));
        if (!(made && expected > 20 && fabsf(g_w_away - expected) < 0.01f)) printf("      (made %d, the game was told %.2f m, the contact is %.2f m from me)\n", made, g_w_away, expected);
        Check(made && expected > 20 && fabsf(g_w_away - expected) < 0.01f && t_sound_away < 0,
              "contacts: the sound of his contact goes by how far the contact is from me, not by how far he is; nothing of that is left for the next sound");
        Sleep(170), g_show.event = Clock(), RunSteps(true), g_x[0] = 0;
    }
    {
        const auto keep_bits = g_echo.s.bits0;
        const LONG skipped = g_steps.skipped, made = g_steps.written;
        ContactOfMovesHook(rep, 0.01f);
        g_echo.s.bits0 |= kStandBits;
        g_show.event = Clock(), g_x[0] = 0;
        RunSteps(true);
        const bool not_made = Xs("") && g_steps.written > made && g_steps.skipped > skipped;
        g_echo.s.bits0 &= ~kStandBits;
        g_show.event = Clock(), RunSteps(true);
        const bool not_later = Xs("");
        g_echo.s.bits0 = keep_bits;
        Sleep(170), g_show.event = Clock(), RunSteps(true), g_x[0] = 0;
        Check(not_made && not_later, "contacts: while my own game stands still his contacts are not made here, and not afterwards either");
    }
    {
        static BYTE ground[0x140];
        const int one = 1;
        Put(ground, 0, U(g_img + kMaterialType)), memcpy(ground + 8, &one, 4), Put(ground, 0x10, 0x5E5E00F0u), Put(ground, 0x18, 0x1D);
        g_w_ground = ground;
        StandIn(kStartImpact, reinterpret_cast<const void*>(&WStartLate));
        const LONG unknown = g_steps.unknown, late = g_steps.came_late, brought = g_sync.kind[kSyncContact].waited, lost_before = g_sync.kind[kSyncContact].never[kWhyNotHere];
        ContactOfMovesHook(rep, 0.01f);
        Step& told = g_steps.ring[(g_steps.written - 1) % kSteps];
        told.ground = IdOf(ground);
        g_show.event = Clock(), g_x[0] = 0;
        RunSteps(true);
        const bool waits = Xs("") && !told.played && g_steps.unknown == unknown + 1;
        g_show.event = Clock(), RunSteps(true);
        const bool once = Xs("") && !told.played && g_steps.unknown == unknown + 1 && g_steps.came_late == late;
        Name(ground);
        g_show.event = Clock(), RunSteps(true);
        const bool then = Xs("start-late ") && told.played && g_steps.unknown == unknown + 1 && g_steps.came_late == late + 1;
        g_show.event = Clock(), RunSteps(true);
        const bool not_twice = !strstr(g_x, "start") && g_steps.came_late == late + 1;
        g_x[0] = 0;
        Sleep(170), g_show.event = Clock(), RunSteps(true), g_x[0] = 0;
        StandIn(kStartImpact, reinterpret_cast<const void*>(&WStartWhole));
        Check(waits && once && then && not_twice, "contacts: one whose ground is not on this PC yet is tried again in the next steps and played when it has come; the log counts it once, and that it came");
        const Id never = {0x5E5E00F1u, 0x1D};
        ContactOfMovesHook(rep, 0.01f);
        Step& lost = g_steps.ring[(g_steps.written - 1) % kSteps];
        lost.ground = never;
        g_show.event = Clock(), RunSteps(true);
        const bool asked = Xs("") && !lost.played && g_steps.unknown == unknown + 2;
        g_show.event = Clock() + g_echo.freq / 2, RunSteps(true);
        Check(asked && Xs("") && g_steps.unknown == unknown + 2 && g_steps.came_late == late + 1, "contacts: one whose ground never comes is not played late, and counts as lost");
        Check(g_sync.kind[kSyncContact].waited == brought + 1 && g_sync.kind[kSyncContact].never[kWhyNotHere] == lost_before + 1,
              "sync: a contact that had to wait for its ground is counted as brought first, one whose ground never came as never started");
        {
            const LONG late_before = g_steps.came_late;
            ContactOfMovesHook(rep, 0.01f);
            Step& hidden = g_steps.ring[(g_steps.written - 1) % kSteps];
            hidden.ground = never;
            g_show.event = Clock(), g_x[0] = 0;
            RunSteps(true);
            const bool waited = !hidden.played;
            g_show.event = Clock(), RunSteps(false);
            Check(waited && hidden.played && Xs("") && g_steps.came_late == late_before, "contacts: one that waited for its ground and is then let go unplayed is not counted as played late");
        }
        lost.played = true, g_show.event = Clock();
    }

    static BYTE part[0x60], drawn[0x200];
    Put(drawn, 0x20, U(part)), Put(part, 0x40, U(drawn)), Put(drawn, 0x198, U(effect[0]));
    LONG count = g_steps.written;
    Put(g_tsam.e, 0x2028, U(part)), WatchContacts(g_tsam.e);
    FeedImpactHook(effect[1], d);
    Check(g_steps.written == count, "feet in water: somebody else's is not taken");
    Sleep(40), FeedImpactHook(effect[0], d);
    Check(g_steps.written == count + 1, "feet in water: Sam's is");
    WatchContacts(nullptr), Sleep(40), FeedImpactHook(effect[0], d);
    Check(g_steps.written == count + 1 && !g_steps.own[1], "feet in water: not while loading");
    {
        WatchContacts(g_tsam.e);
        InterlockedExchange(&g_steps.dead, 1);
        Sleep(40), FeedImpactHook(effect[0], d);
        const bool still_noted = g_steps.written == count + 2;
        InterlockedExchange(&g_steps.dead, 0), InterlockedExchange(&g_steps.rec_dead, 1);
        Sleep(40), FeedImpactHook(effect[0], d);
        const bool not_noted = g_steps.written == count + 2;
        InterlockedExchange(&g_steps.rec_dead, 0);
        WatchContacts(nullptr);
        Check(still_noted && not_noted, "contacts: a fault while his are played does not stop mine being noted for him; a fault while noting mine does");
        g_steps.written = count + 1;
    }
    Put(g_tsam.e, 0x2028, 0);

    count = g_steps.written;
    const uint64_t left_behind = reinterpret_cast<uint64_t>(g_echo.base) + 0x143;
    Put(d, 0xD8, left_behind);
    RecordWhole(d, kOneTime, nullptr);
    Put(d, 0xD8, 0);
    const Step& landed = g_steps.ring[count % kSteps];
    Check(g_steps.written == count + 1 && landed.foot == IdOf(Res(5)) && landed.ground == IdOf(Res(6)) && !Addresses(&landed, sizeof(Step)), "landing: what happens at Sam is taken, by ids and with no address in it");
    Step& old = g_steps.ring[g_steps.written % kSteps];
    memset(old.raw, 0xAB, sizeof(old.raw)), Put(old.raw, 0xD8, left_behind);
    RecordStep(d, kStep, nullptr);
    Check(g_steps.written == count + 2 && old.raw[0] == 0 && !Addresses(&old, sizeof(Step)), "steps: a new step carries nothing an older note left in its place");
    count = g_steps.written - 1;
    static BYTE no_id[0x40];
    const LONG nameless = g_steps.nameless;
    Put(no_id, 8, 1), Put(d, 0, U(no_id)), RecordWhole(d, kOneTime, nullptr), Put(d, 0, U(Res(5)));
    Check(g_steps.written == count + 1 && g_steps.nameless == nameless + 1, "landing: a material without an id is left out");
    const float near_him = 299.0f, far_off = 303.0f;
    memcpy(d + 0x50, &near_him, 4), RecordWhole(d, kOneTime, nullptr), memcpy(d + 0x50, &far_off, 4), RecordWhole(d, kOneTime, nullptr);
    Check(g_steps.written == count + 1 && g_body.entity, "landing: what happens at him, or three metres away, is not (no echo of the echo)");
    {
        BYTE* const his_body = g_body.entity;
        g_body.entity = nullptr;
        memcpy(d + 0x50, &near_him, 4), RecordWhole(d, kOneTime, nullptr);
        const bool mine_again = g_steps.written == count + 2;
        memcpy(d + 0x50, &far_off, 4), RecordWhole(d, kOneTime, nullptr);
        g_body.entity = his_body;
        Check(mine_again && g_steps.written == count + 2, "landing: while he is not there, what happens near me is mine, also where he was last shown; three metres away still not");
    }
    HitsRehearsal(d, effect[1]);
    StrikesRehearsal(d, effect[1]);
    MaserRehearsal(d, effect[1]);
    ForgetSteps(), DropWades();
    Check(!g_steps.dead, "contacts: no fault");
    {
        static Tables tb;
        SetTables(&tb, Played());
        g_steps.missed[0] = 1, g_steps.missed[7] = 8;
        tb.table[1].empty(tb.table[1]);
        Check(!g_steps.written && !g_steps.missed[0] && !g_steps.missed[7], "contacts: when the other PC's list starts over, no old mark 'it waited for its ground' is left for the new contacts");
    }
    g_echo.s = was, g_echo.sam_entity = sam, SetGlobal(kWaterWorld, nullptr);
    set(g_echo.start_impact, keep_start), set(g_echo.feed_impact, keep_feed), set(g_steps.water, keep_water), set(g_steps.moves, keep_moves), set(g_steps.ripple, keep_ring);
}
static void GroundRehearsal() {
    StandIn(kSetText, reinterpret_cast<const void*>(&WText)), StandIn(kAddNumber, reinterpret_cast<const void*>(&WAdd));
    StandIn(kFreeText, reinterpret_cast<const void*>(&WFreeText)), StandIn(kFreeNumbers, reinterpret_cast<const void*>(&WFreeList));
    StandIn(kPlaceImpact, reinterpret_cast<const void*>(&WPlace)), StandIn(kStartImpact, reinterpret_cast<const void*>(&WStart));
    StandIn(kMoveImpact, reinterpret_cast<const void*>(&WMove)), StandIn(kStopImpact, reinterpret_cast<const void*>(&WStop));
    static BYTE d[0xE0], sam_effect[8];
    Put(d, 0, U(Res(5))), Put(d, 8, U(Res(6)));
    const float fast = 2.5f;
    const uint32_t left = 0x7FF6;
    memcpy(d + 0x70, &fast, 4), memcpy(d + 0x94, &left, 4);
    ForgetSteps();
    const LONG64 f = g_echo.freq, now = Clock();
    for (int i = 0; i < 200; ++i) {
        PoseRecord& r = g_echo.ring[i];
        r.qpc = now - f + i * f / 100;
        PutD(r.transform, 0, 300), PutD(r.transform, 8, 5), PutD(r.transform, 16, 1);
    }
    g_echo.ring_count = 200;
    g_show = Show{}, g_show.at[0] = 298.5, g_show.at[1] = 5, g_show.at[2] = 1;
    t_step = Step{}, t_step.pos[0] = 300.2f;
    g_x[0] = 0;
    RecordStep(d, kSplash, nullptr);
    g_show.event = Clock();
    RunSteps(true);
    Check(Xs("start ") && fabsf(g_w_x - 298.7f) < 1e-3f && g_w_speed == 2.5f && g_w_inst[0][2] == 1 && g_w_inst[0][0x241] == 1, "splash: the same hit on the water, where he is");
    static BYTE list[0x30];
    const int three = 3, shoe = 7, skeleton = 2;
    Put(list, 0, U("Shoe")), memcpy(list + 12, &shoe, 4), Put(list, 16, U("Skeleton")), memcpy(list + 28, &skeleton, 4), Put(list, 32, U("Text")), memcpy(list + 44, &shoe, 4);
    list[8] = list[24] = 1, list[40] = 4, memset(list + 9, 0xEE, 3), memset(list + 25, 0xEE, 3), memset(list + 41, 0xEE, 3);
    memcpy(d + 0xC0, &three, 4), Put(d, 0xC8, U(list));
    const LONG odd_before = g_steps.odd_numbers;
    RecordStep(d, kStep, nullptr);
    memset(list, 0, sizeof(list)), memset(d + 0xC0, 0, 16);
    g_show.event = Clock();
    g_w_made = 0;
    RunSteps(true);
    Check(Xs("name free name free start list ") && g_w_sum == 207 && g_steps.names == 2, "steps: shoe and running skeleton go with the step, kept as my own copy, and are given back");
    Check(g_steps.odd_numbers == odd_before + 1 && g_steps.odd_kind == 4, "steps: a number of a kind the game does not read stays here, and is counted");
    g_w_made = 1;
    RecordStep(d, kWade, sam_effect);
    RecordStep(d, kWade, sam_effect);
    Check(g_steps.wades == 1, "wading: data comes every frame; 20 a second are kept");
    g_show.event = Clock();
    RunSteps(true);
    Check(Xs("start ") && !g_w_inst[1][2] && !g_w_inst[1][0x241], "wading: one lasting effect is started");
    Sleep(60);
    const float slow = 0.5f;
    memcpy(d + 0x70, &slow, 4);
    RecordStep(d, kWade, sam_effect);
    g_show.event = Clock();
    RunSteps(true);
    Check(Xs("feed ") && g_w_speed == 0.5f, "wading: and fed with how he moves");
    Sleep(40);
    const LONG first = g_steps.written;
    t_step.pos[0] = 300.2f, RecordStep(d, kWade, sam_effect);
    Sleep(40);
    t_step.pos[0] = 300.8f, RecordStep(d, kWade, sam_effect);
    const LONG64 t0 = g_steps.ring[first % kSteps].qpc, t1 = g_steps.ring[(first + 1) % kSteps].qpc;
    bool glides = g_steps.written == first + 2;
    for (int i = 1; i <= 3; ++i) g_show.event = t0 + (t1 - t0) * i / 4, RunSteps(true), glides = glides && Xs("feed ") && fabsf(g_w_x - (298.7f + 0.15f * static_cast<float>(i))) < 2e-3f;
    Check(glides, "wading: it glides from one note to the next, one move in every step");
    g_steps.ring[(first + 1) % kSteps].fresh = true, g_show.event = t0 + (t1 - t0) / 2, RunSteps(true);
    Check(Xs("feed ") && fabsf(g_w_x - 298.7f) < 2e-3f, "wading: but not to one that begins anew");
    g_steps.ring[(first + 1) % kSteps].fresh = false, g_steps.ring[first % kSteps].qpc += 1, RunSteps(true);
    Check(Xs(""), "wading: a note that was written over is not read");
    g_steps.ring[first % kSteps].qpc -= 1, RunSteps(false);
    Check(Xs(""), "wading: and nothing moves while he is not shown");
    g_show.event = Clock(), RunSteps(true);
    Check(Xs("feed ") && fabsf(g_w_x - 299.3f) < 2e-3f, "wading: when the next note is due it is there, again with one move");
    t_step.pos[0] = 300.2f;
    Sleep(170);
    g_show.event = Clock();
    RunSteps(true);
    Check(Xs("end ") && g_w_inst[1][0x241] == 1 && !g_steps.wade[0].mine, "wading: Sam left the water: it ends and is given back");
    BodyContactsRehearsal();
}

static void ShotsRehearsal();
static BYTE g_f_mine[0x400], g_f_system[0x400];
static double g_f_x = 0;
static int g_x_case = 0;
static BYTE* FMake(BYTE* recipe, const BYTE* at) {
    memset(g_f_mine, 0, sizeof(g_f_mine));
    return X(recipe == Res(7) ? "make " : "make-WRONG "), g_f_x = Rd<double>(at, 0), g_f_mine;
}
static void FAdd(void* m, BYTE* p) { X(m == g_em && p == g_f_mine && Rd<int>(p, 8) == 1 ? "add " : "add-WRONG "); }
static void FStart(BYTE* p) { X(p == g_f_mine ? "start " : "start-WRONG "); }
static void FPlace(BYTE* p, const BYTE* at) { X(p == g_f_mine ? "place " : "place-WRONG "), g_f_x = Rd<double>(at, 0); }
static void FFade(void* m, BYTE* p) { X(m == g_em && p == g_f_mine ? "fade " : "fade-WRONG "); }
static void FScene(BYTE*, BYTE* node) { X(node == g_f_mine + 0x60 ? "scene " : "scene-WRONG "); }
static BYTE g_s_fx[0x400], g_s_cases[0x8A0];
static int g_s_made = 0;
static BYTE* ShMake(BYTE* recipe, const BYTE* at) {
    if (g_s_made++) return FMake(recipe, at);
    const int one = 1;
    memset(g_s_fx, 0, sizeof(g_s_fx)), Put(g_s_fx, 0x298, U(recipe)), memcpy(g_s_fx + 8, &one, 4), memcpy(g_s_fx + 0x20, at, 0x40);
    return g_s_fx;
}
static const BYTE* g_s_at = nullptr;
static void ShBurst(BYTE*, void*, int, void*) {
    if (BYTE* p = MakeParticlesHook(Res(7), g_s_at)) p[0x2B0] = 55, p[0x31A] = 1;
}
static uint64_t ShKeeps(BYTE*, float f, void*, void*) { return MakeParticlesHook(Res(7), g_s_at) && f == 2.5f ? 9 : 0; }
static void ShCase(BYTE* part, int a, uint8_t b, float*) {
    const int n = Rd<int>(g_s_cases, 0x880), more = n + 1;
    BYTE* o = g_s_cases + 0x80 + n * 0x80;
    memset(o, 0x7E, 0x80);
    const float f[3] = {10, -1, 0.5f}, turn[9] = {1, 0, 0, 0, 1, 0, 0, 0, 1}, speed[4] = {1, 2, 3, 3}, spin[4] = {4, 5, 6, 6};
    const double at[3] = {Rd<double>(Rd<BYTE*>(part, 0x50), 0xE8) + 0.25, 5, 1};
    memcpy(o, &a, 4), memcpy(o + 8, f, 12), memcpy(o + 0x18, at, 24), memcpy(o + 0x30, turn, 36), memcpy(o + 0x60, speed, 16), memcpy(o + 0x70, spin, 16);
    memcpy(g_s_cases + 0x880, &more, 4), g_x_case += b;
}
static void ShotsRehearsal() {
    Shots& s = g_shots;
    BYTE *gun = g_t[38].e, *other = g_t[39].e;
    const uint64_t keep_parent = Rd<uint64_t>(gun, 0x80), keep_other = Rd<uint64_t>(other, 0x80);
    BYTE keep_at[24], keep_far[24], keep_sam[24];
    memcpy(keep_sam, g_tsam.e + 0xE8, 24), memcpy(keep_at, gun + 0xE8, 24), memcpy(keep_far, other + 0xE8, 24);
    Put(gun, 0x80, U(g_tsam.e)), Put(other, 0x80, 0);
    const double here[3] = {300.5, 5, 1};
    memcpy(gun + 0xE8, here, 24), memcpy(other + 0xE8, here, 24), memcpy(g_tsam.e + 0xE8, here, 24);
    const void *make = reinterpret_cast<const void*>(&ShMake), *keep_make = g_fx.make.call_original;
    memcpy(&g_fx.make.call_original, &make, 8);
    alignas(16) BYTE at[0x40] = {};
    memcpy(at, here, 24), g_s_at = at;
    auto put = [](Detour& d, const void* f) { memcpy(&d.call_original, &f, 8); };
    put(s.hit, reinterpret_cast<const void*>(&ShBurst)), put(s.glow[0], reinterpret_cast<const void*>(&ShKeeps)), put(s.shell, reinterpret_cast<const void*>(&ShCase));
    auto step = [&] { g_show.event = Clock() - 1, RunShots(true, false, false), RunFx(true); };
    g_x[0] = 0, g_s_made = 0;
    HitHook(other, nullptr, 0, nullptr);
    Check(!g_fx.note[0].state && !t_fx_mine, "shots: what somebody else's catcher hits is not his");
    g_s_made = 0;
    HitHook(gun, nullptr, 0, nullptr);
    Check(g_fx.note[0].state == 3 && !t_fx_mine && Rd<int>(g_s_fx, 8) == 2, "shots: the hit of my catcher is noted");
    FollowFx(), Sleep(3);
    step();
    Check(Xs("make add place start scene fade ") && fabs(g_f_x - 299.0) < 1e-3 && g_f_mine[0x2B0] == 55 && Rd<int>(g_s_fx, 8) == 1, "shots: a burst that was over at once still shows at him, once, and dies out as the game's does");
    step();
    Check(Xs(""), "shots: and not a second time");
    ForgetFx();
    g_s_made = 0, HitHook(gun, nullptr, 0, nullptr);
    const bool waits = g_fx.note[0].state == 3;
    ForgetFx();
    Check(waits && !g_fx.note[0].state && Rd<int>(g_s_fx, 8) == 1, "shots: one that still waits is given back as well");
    static BYTE part[0x100];
    Put(part, 0x50, U(gun)), g_s_made = 0;
    const bool told = GlowHook<0>(part, 2.5f, nullptr, nullptr) == 9;
    step();
    Check(told && !t_fx_weapon && s.lasting[0].state == 2 && !g_fx.note[0].state && Xs(""), "shots: the glow of my flame is known, and not shown before it lands");
    const uint32_t shown = 0x100;
    const int life = 5, none = 0;
    memcpy(g_s_fx + 0x170, &life, 4), step();
    Check(!g_fx.note[0].state, "shots: one that lives but is hidden is not noted");
    memcpy(g_s_fx + 0x8C, &shown, 4);
    step(), Sleep(3), step();
    Check(g_fx.note[0].state == 2 && Xs("make add place start scene place "), "shots: it lands: his glows");
    memcpy(g_s_fx + 0x170, &none, 4);
    step(), Sleep(3), step();
    Check(Xs("place fade ") || Xs("fade "), "shots: it stops: his goes out");
    memcpy(g_s_fx + 0x170, &life, 4), Put(gun, 0x80, 0), ForgetFx(), g_x[0] = 0;
    step();
    Check(!g_fx.note[0].state && Xs(""), "shots: a weapon that is not mine any more does not glow at him");
    Put(gun, 0x80, U(g_tsam.e));
    RunShots(false, true, false);
    Check(s.lasting[0].state == 2 && !g_fx.note[0].state, "shots: a cutscene: nothing is noted, the weapon is still known after it");
    const int gone = 1;
    memcpy(g_s_fx + 8, &gone, 4), memset(g_s_fx + 0x170, 0, 4);
    step();
    Check(!s.lasting[0].state && !s.lasting[0].p, "shots: a weapon that is put away is forgotten");
    RunShots(false, true, true), ForgetFx();
    const LONG cases_before = g_sync.kind[kSyncCase].started;
    const int kinds = 11, none_yet = 0;
    for (int i = 0; i < kinds; ++i) Put(g_s_cases, 0x18 + i * 8, U(Res(7)));
    memcpy(g_s_cases + 0x70, &kinds, 4), memcpy(g_s_cases + 0x880, &none_yet, 4);
    SetGlobal(kCases, g_s_cases);
    Put(part, 0x50, U(other)), ShellHook(part, 2, 1, nullptr);
    Check(s.noted == 0 && Rd<int>(g_s_cases, 0x880) == 1, "cases: those of other guns are left alone");
    const double away[3] = {320, 5, 1};
    memcpy(other + 0xE8, away, 24), ShellHook(part, 2, 1, nullptr), memcpy(g_s_cases + 0x880, &gone, 4);
    Put(part, 0x50, U(gun)), ShellHook(part, 3, 1, nullptr);
    const Shell& mine = s.his[0];
    Check(s.noted == 1 && mine.state == 2 && mine.kind == 3 && mine.at[0] == 300.75 && mine.spin[2] == 6 && !Addresses(&mine.start, sizeof(Shell) - offsetof(Shell, start)), "cases: the one of my gun is noted, with no address in it");
    memcpy(g_s_cases + 0x880, &none_yet, 4);
    Sleep(3), step();
    const BYTE* o = g_s_cases + 0x80;
    Check(s.thrown == 1 && Rd<int>(g_s_cases, 0x880) == 1 && !Rd<uint16_t>(g_s_cases, 0x890) && Rd<int>(o, 0) == 3 && Rd<float>(o, 8) == 10 && fabs(Rd<double>(o, 0x18) - 299.25) < 1e-3 && Rd<float>(o, 0x30) == 1 &&
              Rd<float>(o, 0x68) == 3 && Rd<float>(o, 0x74) == 5 && !Rd<uint32_t>(o, 0x14), "cases: the game is asked for the same one at his gun, once");
    Check(g_sync.kind[kSyncCase].started == cases_before + 1, "sync: his empty case that is thrown out is counted");
    step();
    Check(Rd<int>(g_s_cases, 0x880) == 1 && g_x_case == 3, "cases: not twice, and mine falls as always");
    const LONG noted = s.noted;
    const uint64_t first = Rd<uint64_t>(g_s_cases, 0x98);
    memcpy(g_s_cases + 0x98, away, 8), NoteShell(gun), memcpy(g_s_cases + 0x98, &first, 8);
    Check(s.noted == noted, "cases: one that fell somewhere else is not taken for my gun's");
    const int full = kCaseOrders, few = 3;
    Shell bad = mine;
    memcpy(g_s_cases + 0x70, &few, 4), PlayShell(bad, bad.start), memcpy(g_s_cases + 0x70, &kinds, 4);
    const bool not_here = s.unknown == 1 && s.thrown == 1;
    s.unknown = 0;
    bad.state = 2, bad.kind = 11, PlayShell(bad, bad.start);
    const bool no_such = s.unknown == 1;
    bad.kind = 3, memcpy(g_s_cases + 0x880, &full, 4), PlayShell(bad, bad.start);
    const bool no_room = Rd<int>(g_s_cases, 0x880) == kCaseOrders && s.thrown == 1 && !Rd<uint16_t>(g_s_cases, 0x890);
    memcpy(g_s_cases + 0x880, &none_yet, 4), bad.at[0] += 100, PlayShell(bad, bad.start);
    Check(not_here && no_such && no_room && s.far_off == 1 && s.thrown == 1, "cases: a kind the game does not have, a full list and one far away are left out");
    {
        const auto keep_bits = g_echo.s.bits0;
        const LONG noted_before = s.noted;
        const int thrown = s.thrown;
        ShellHook(part, 3, 1, nullptr), memcpy(g_s_cases + 0x880, &none_yet, 4);
        g_echo.s.bits0 |= kStandBits;
        Sleep(3), step();
        const bool held = s.noted == noted_before + 1 && s.thrown == thrown && Rd<int>(g_s_cases, 0x880) == 0;
        g_echo.s.bits0 &= ~kStandBits;
        step();
        const bool not_later = s.thrown == thrown && Rd<int>(g_s_cases, 0x880) == 0;
        g_echo.s.bits0 = keep_bits, g_x[0] = 0;
        Check(held && not_later, "cases: while my own game stands still his empty case is not thrown out here, and not afterwards either");
    }
    {
        RunShots(false, true, true);
        const LONG noted_before = s.noted, full_before = s.full;
        for (int i = 0; i < 100; ++i) memcpy(g_s_cases + 0x880, &none_yet, 4), ShellHook(part, 3, 1, nullptr);
        Check(s.noted == noted_before + 100 && s.full == full_before, "cases: a hundred in a row (full auto for some seconds) all have room");
        RunShots(false, true, true), memcpy(g_s_cases + 0x880, &none_yet, 4), g_x[0] = 0;
    }
    static BYTE rope[0x400], bullet[0x600];
    const uint64_t sam_id = Rd<uint64_t>(g_tsam.e, 0x320);
    Put(g_tsam.e, 0x320, 0x1234567890), Put(rope, 0x3F0, 0x1234567890);
    const bool rope_mine = AskMine<RopeIsMine>(rope);
    Put(rope, 0x3F0, 0x99);
    const bool rope_not = !AskMine<RopeIsMine>(rope);
    Put(g_tsam.e, 0x320, sam_id);
    Put(bullet, 8, U(g_tsam.e) + 0x20);
    const bool line_mine = AskMine<BulletIsMine>(bullet + 0x4C8);
    Put(bullet, 8, U(g_t[39].e) + 0x20);
    Check(rope_mine && rope_not && line_mine && !AskMine<BulletIsMine>(bullet + 0x4C8), "shots: the rope and the long line are taken from Sam's own only");
    RunShots(false, true, true);
    Check(!s.his[0].state, "cases: forgotten when the world goes away");
    SetGlobal(kCases, nullptr), memcpy(&g_fx.make.call_original, &keep_make, 8);
    Put(gun, 0x80, keep_parent), Put(other, 0x80, keep_other), memcpy(gun + 0xE8, keep_at, 24), memcpy(other + 0xE8, keep_far, 24), memcpy(g_tsam.e + 0xE8, keep_sam, 24);
    g_x[0] = 0;
    Check(!s.dead && !g_fx.dead && g_fx.running == 0, "shots: nothing had a fault");
}
static void FxRehearsal() {
    StandIn(kAddParticles, reinterpret_cast<const void*>(&FAdd)), StandIn(kStartParticles, reinterpret_cast<const void*>(&FStart));
    StandIn(kPlaceParticles, reinterpret_cast<const void*>(&FPlace)), StandIn(kFadeParticles, reinterpret_cast<const void*>(&FFade));
    const void *make = reinterpret_cast<const void*>(&FMake), *keep = g_fx.make.call_original;
    memcpy(&g_fx.make.call_original, &make, 8);
    static BYTE scene[8], table[0x60], rep[0x200], actor[0x100];
    const void* add = reinterpret_cast<const void*>(&FScene);
    Put(scene, 0, U(table)), Put(table, 0x50, U(add));
    SetGlobal(kScene, scene), SetGlobal(kParticleManager, g_em);
    const int two = 2;
    memcpy(g_f_system + 8, &two, 4), Put(g_f_system, 0x298, U(Res(7))), PutD(g_f_system, 0x20, 300.4), g_f_system[0x2B0] = 77;
    Put(rep, 0x180, U(g_f_system)), Put(rep, 0x10, U(actor)), Put(actor, 0x78, U(g_t[39].e));
    g_x[0] = 0;
    NoteFx(rep);
    Check(g_fx.noted == 0, "moves: somebody else's effect is not noted");
    Put(actor, 0x78, U(g_tsam.e));
    NoteFx(rep);
    Check(g_fx.noted == 1 && Rd<int>(g_f_system, 8) == 3 && Rd<int>(Res(7), 8) == 2, "moves: the dust of Sam's slide is noted and held");
    const LONG moves_before = g_sync.kind[kSyncMove].started, moves_never = g_sync.kind[kSyncMove].never[kWhyLate];
    auto step = [&] { g_show.event = Clock() - 1, RunFx(true); };
    step();
    Check(Xs("make add place start scene place ") && fabs(g_f_x - 298.9) < 1e-3 && g_f_mine[0x2B0] == 77, "moves: the same effect at him, in the game's order, with the same seed");
    const FxNote& noted = g_fx.note[0];
    Check(noted.recipe == IdOf(Res(7)) && !Addresses(&noted.start, sizeof(FxNote) - offsetof(FxNote, start)), "moves: what would be sent names the recipe by its id, with no address in it");
    FxNote& stranger = g_fx.note[1];
    memcpy(static_cast<void*>(&stranger), &noted, sizeof(FxNote)), stranger.source = stranger.mine = nullptr, stranger.played = false, stranger.recipe = {0xBAD0BAD, 0xBAD};
    const int unknown = g_fx.unknown;
    step();
    Check(Xs("place ") && g_fx.unknown == unknown + 1 && stranger.state == 0, "moves: one whose recipe this PC does not have is left out");
    PutD(g_f_system, 0x20, 301.0);
    Sleep(20);
    step();
    Sleep(20);
    step();
    Check(Xs("place place ") && fabs(g_f_x - 299.5) < 1e-3, "moves: it moves like mine");
    {
        const LONG64 keep_still = g_echo.stood_still;
        auto known = [](const Id& id) {
            bool first = false;
            return InMyTable(id, &first) != nullptr;
        };
        bool kept = known(IdOf(Res(7)));
        for (int s = 0; s < 30; ++s) {
            g_echo.stood_still -= g_echo.freq;
            step();
            g_ids.tidied = 0, TidyIds(false);
        }
        kept = kept && known(IdOf(Res(7))) && g_fx.note[0].mine;
        g_echo.stood_still = keep_still;
        step();
        g_x[0] = 0;
        Check(kept, "moves: what a trail of his that still runs is made from stays asked for (its file is not given back under it after 20 s)");
    }
    {
        DropFx();
        const bool faded = !g_fx.note[0].mine && g_fx.running == 0;
        g_x[0] = 0;
        step();
        const bool again = g_fx.note[0].mine && strstr(g_x, "make") && g_fx.running == 1;
        g_show.event = Clock() - 1, RunFx(false);
        const bool waits = !g_fx.note[0].mine;
        step();
        const bool back = g_fx.note[0].mine != nullptr;
        g_x[0] = 0;
        Check(faded && again && waits && back, "moves: a trail of his that still runs comes back with him after he was taken out for a moment");
    }
    {
        const auto keep_bits = g_echo.s.bits0;
        g_echo.s.bits0 &= ~kStandBits;
        g_his_stands = true, g_x[0] = 0;
        step();
        const bool out = !g_fx.note[0].mine && g_fx.running == 0 && Xs("fade ");
        step();
        const bool waits = !g_fx.note[0].mine && Xs("");
        g_his_stands = false;
        step();
        const bool back = g_fx.note[0].mine && strstr(g_x, "make") && g_fx.running == 1;
        g_x[0] = 0;
        Check(out && waits && back, "moves: while the other PC's game stands still (a pause) a trail of his that still runs dies out here, and it is back when his game runs again");
        g_echo.s.bits0 |= kStandBits;
        step();
        const bool mine_out = !g_fx.note[0].mine && Xs("fade ");
        step();
        const bool mine_waits = !g_fx.note[0].mine && Xs("");
        g_echo.s.bits0 &= ~kStandBits;
        step();
        const bool mine_back = g_fx.note[0].mine != nullptr;
        g_echo.s.bits0 = keep_bits, g_x[0] = 0;
        Check(mine_out && mine_waits && mine_back, "moves: while my own game stands still nothing of his starts here, and what still runs is back afterwards");
        Check(g_sync.kind[kSyncMove].started == moves_before + 1 && g_sync.kind[kSyncMove].never[kWhyLate] == moves_never,
              "sync: a trail of his is counted when it first starts, not each time it comes back after he was hidden or a game was paused");
        {
            const LONG slow = g_sync.kind[kSyncMove].slow;
            FxNote& n0 = g_fx.note[0];
            const LONG64 began = n0.start;
            g_show.event = Clock() - 1, RunFx(false);
            n0.begun = false, n0.start = began - 2 * g_echo.freq;
            step();
            const bool shown_again = n0.mine != nullptr;
            n0.start = began, g_x[0] = 0;
            Check(shown_again && g_sync.kind[kSyncMove].started == moves_before + 2 && g_sync.kind[kSyncMove].slow == slow,
                  "sync: a trail that was already running when he came to be shown is not counted as late");
        }
    }
    g_f_system[0x31A] = 1;
    step();
    Sleep(5);
    step();
    Check(Xs("place fade "), "moves: mine fades, so does his");
    Check(Rd<int>(g_f_system, 8) == 2 && Rd<int>(g_f_mine, 8) == 0, "moves: both are let go");
    {
        static FxNote shape;
        memcpy(static_cast<void*>(&shape), &g_fx.note[0], sizeof(FxNote));
        shape.source = shape.mine = nullptr, shape.played = false, shape.stop = Clock() + 60 * g_echo.freq, shape.state = 2;
        const Id real_recipe = shape.recipe;
        FxNote& late_fx = g_fx.note[2];
        memcpy(static_cast<void*>(&late_fx), &shape, sizeof(FxNote)), late_fx.recipe = {0xBAD1BAD, 0xBAD};
        const int unknown2 = g_fx.unknown;
        step(), step();
        const bool fx_waits = !late_fx.mine && !late_fx.played && late_fx.state == 2 && g_fx.unknown == unknown2 + 1;
        late_fx.recipe = real_recipe;
        step();
        const bool fx_started = late_fx.mine && late_fx.played;
        if (!(fx_waits && fx_started)) printf("      (waits %d [mine %d played %d state %ld unknown +%d], started %d)\n", fx_waits, late_fx.mine != nullptr, late_fx.played, late_fx.state, g_fx.unknown - unknown2, fx_started);
        Check(real_recipe == IdOf(Res(7)) && fx_waits && fx_started, "moves: one whose recipe is not here yet is asked for again and starts when it is (counted as unknown once)");
        FreeFx(&late_fx);
        for (int i = 0; i < 10; ++i) memcpy(static_cast<void*>(&g_fx.note[3 + i]), &shape, sizeof(FxNote));
        step();
        int first_step = 0, second_step = 0;
        for (int i = 0; i < 10; ++i) first_step += g_fx.note[3 + i].mine != nullptr;
        step();
        for (int i = 0; i < 10; ++i) second_step += g_fx.note[3 + i].mine != nullptr;
        if (!(first_step == kFxAStep && second_step == 10)) printf("      (first step %d, second %d)\n", first_step, second_step);
        Check(first_step == kFxAStep && second_step == 10, "moves: at most 8 new ones of his start in one step, the others in the next");
        const int one_user = 1;
        for (int i = 0; i < 10; ++i) memcpy(g_f_mine + 8, &one_user, 4), FreeFx(&g_fx.note[3 + i]);
        memset(g_f_mine, 0, sizeof(g_f_mine)), g_x[0] = 0;
    }
    ForgetFx(), TidyIds(true);
    Check(Rd<int>(Res(7), 8) == 1 && g_fx.running == 0 && g_fx.note[0].state == 0, "moves: and the recipe is given back");
    ShotsRehearsal();
    memcpy(&g_fx.make.call_original, &keep, 8);
    g_echo.sam_entity = nullptr, g_echo.ring_count = 0, g_show = Show{};
    SetGlobal(kScene, nullptr), SetGlobal(kParticleManager, nullptr);
    Check(g_t_wrong == 0 && !g_voices.dead && !g_fx.dead && !g_paint.dead && !g_steps.dead && !g_ears.deaf && !g_items.layers_dead && !g_items.lights_dead && !g_items.effects_dead, "no new part had a fault");
}
