#pragma once

constexpr int kLnSystems = 768;
static BYTE g_ln_sys[kLnSystems][0x400];
static bool g_ln_used[kLnSystems], g_ln_shown[kLnSystems], g_ln_dying[kLnSystems];
static BYTE g_ln_manager[0x40], g_ln_scene[8], g_ln_scene_table[0x80];
static BYTE* g_ln_listed[kLnSystems];
static int g_ln_list_n = 0;
static int g_ln_made = 0, g_ln_started = 0, g_ln_placed = 0, g_ln_faded = 0, g_ln_cut = 0, g_ln_removed = 0, g_ln_off_list = 0, g_ln_freed = 0, g_ln_bad = 0;
static BYTE* g_ln_last = nullptr;
static double g_ln_made_x = 0;
static bool g_ln_busy = false;
static BYTE *g_ln_to_add[8], *g_ln_to_go[8];
static int g_ln_to_add_n = 0, g_ln_to_go_n = 0;
static BYTE g_ln_recipe[2][0x140];
static BYTE g_ln_sam[0x200], g_ln_him[0x200], g_ln_other[0x200];

static int LnIndex(const BYTE* p) { return static_cast<int>((p - g_ln_sys[0]) / 0x400); }
static bool LnIsSystem(const BYTE* p) { return reinterpret_cast<uintptr_t>(p) >= reinterpret_cast<uintptr_t>(g_ln_sys[0]) && reinterpret_cast<uintptr_t>(p) < reinterpret_cast<uintptr_t>(g_ln_sys[0]) + sizeof(g_ln_sys); }
static bool LnListed(const BYTE* p) {
    for (int i = 0; i < g_ln_list_n; ++i)
        if (g_ln_listed[i] == p) return true;
    return false;
}
static double LnX(const BYTE* at) { return Rd<double>(at, 0); }
static void LnTransform(BYTE* at, double x) {
    const float rows[9] = {1, 0, 0, 0, 1, 0, 0, 0, 1};
    memset(at, 0, 0x40), PutD(at, 0, x), PutD(at, 8, 5), PutD(at, 16, 1), memcpy(at + 24, rows, 36);
}
static void LnRelease(BYTE* r) {
    const LONG left = InterlockedDecrement(reinterpret_cast<volatile LONG*>(r + 8));
    g_ln_bad += left < 0;
    if (!LnIsSystem(r) || left > 0) return;
    g_ln_bad += LnListed(r) || !g_ln_used[LnIndex(r)];
    g_ln_used[LnIndex(r)] = g_ln_shown[LnIndex(r)] = g_ln_dying[LnIndex(r)] = false, ++g_ln_freed;
    LnRelease(Rd<BYTE*>(r, 0x298));
}
static BYTE* LnMake(BYTE* recipe, const BYTE* at) {
    for (int i = 0; i < kLnSystems; ++i) {
        if (g_ln_used[i]) continue;
        BYTE* p = g_ln_sys[i];
        const float one = 1;
        g_ln_used[i] = true, memset(p, 0, 0x400);
        const uint32_t colour = 0xFFA0B0C0;
        memcpy(p + 0x20, at, 0x40), Put(p, 0x298, U(recipe)), Hold(recipe), p[0x318] = 1, memcpy(p + 0x2AC, &one, 4), memcpy(p + 0x3B0, &one, 4), memcpy(p + 0x310, &colour, 4);
        return ++g_ln_made, g_ln_made_x = Rd<double>(at, 0), g_ln_last = p;
    }
    return ++g_ln_bad, nullptr;
}
static void LnAdd(BYTE* m, BYTE* p) {
    g_ln_bad += m != g_ln_manager || LnListed(p);
    if (g_ln_busy) return void((Hold(p), g_ln_to_add[g_ln_to_add_n++] = p));
    Put(p, 0x290, U(m)), Hold(p), g_ln_listed[g_ln_list_n++] = p;
}
static void LnRemove(BYTE* m, BYTE* p) {
    g_ln_bad += m != g_ln_manager;
    if (g_ln_busy) return void((Hold(p), g_ln_to_go[g_ln_to_go_n++] = p));
    int at = -1;
    for (int i = 0; i < g_ln_list_n; ++i)
        if (g_ln_listed[i] == p) at = i;
    if (at < 0) return void(++g_ln_off_list);
    g_ln_listed[at] = g_ln_listed[--g_ln_list_n], Put(p, 0x290, 0), ++g_ln_removed, LnRelease(p);
}
static void LnSceneIn(BYTE* scene, BYTE* node) { g_ln_bad += scene != g_ln_scene || !LnIsSystem(node - 0x60), g_ln_shown[LnIndex(node - 0x60)] = true; }
static void LnSceneOut(BYTE* scene, BYTE* node) { g_ln_bad += scene != g_ln_scene || !LnIsSystem(node - 0x60), g_ln_shown[LnIndex(node - 0x60)] = false; }
static void LnStart(BYTE* p) { g_ln_bad += !LnIsSystem(p), ++g_ln_started; }
static void LnPlace(BYTE* p, const BYTE* at) { g_ln_bad += !LnIsSystem(p), memcpy(p + 0x20, at, 0x40), ++g_ln_placed; }
static void LnFade(BYTE* m, BYTE* p) {
    g_ln_bad += m != g_ln_manager || !LnIsSystem(p);
    ++g_ln_faded, p[0x31A] = 1;
    if (Rd<int>(p, 0x240) <= 0 && (!Rd<BYTE*>(p, 0x298)[0x20] || p[0x245])) return LnSceneOut(g_ln_scene, p + 0x60), LnRemove(m, p);
    g_ln_dying[LnIndex(p)] = true;
}
static void LnCut(BYTE* p, uint8_t fade) {
    g_ln_bad += !LnIsSystem(p);
    ++g_ln_cut, p[0x245] = 1;
    if (fade) return LnFade(Rd<BYTE*>(p, 0x290), p);
    const uint32_t flags = Rd<uint32_t>(p, 0x8C) & ~0x100u;
    memcpy(p + 0x8C, &flags, 4);
    if (g_ln_shown[LnIndex(p)]) LnSceneOut(g_ln_scene, p + 0x60);
    LnRemove(g_ln_manager, p);
}
static void LnDieOut() {
    for (int i = 0; i < kLnSystems; ++i)
        if (g_ln_used[i] && g_ln_dying[i]) g_ln_dying[i] = false, g_ln_sys[i][0x245] = 1, LnSceneOut(g_ln_scene, g_ln_sys[i] + 0x60), LnRemove(g_ln_manager, g_ln_sys[i]);
}
static void LnBusyOver() {
    g_ln_busy = false;
    for (int i = 0; i < g_ln_to_add_n; ++i) LnAdd(g_ln_manager, g_ln_to_add[i]), LnRelease(g_ln_to_add[i]);
    for (int i = 0; i < g_ln_to_go_n; ++i) LnRemove(g_ln_manager, g_ln_to_go[i]), LnRelease(g_ln_to_go[i]);
    g_ln_to_add_n = g_ln_to_go_n = 0;
}
static volatile int* g_ln_nowhere = nullptr;
static void LnFaulty(BYTE*, uint8_t) { *g_ln_nowhere = 1; }
static int LnAlive() {
    int n = 0;
    for (bool u : g_ln_used) n += u;
    return n;
}

static BYTE g_ln_bullet[16][0x240];
static int g_ln_bullets = 0;
static BYTE* LnNewBullet(BYTE* shooter, float x) {
    BYTE* b = g_ln_bullet[g_ln_bullets++ % 16];
    const float at[3] = {x, 5, 1};
    memset(b, 0, 0x240), Put(b, 8, shooter ? U(shooter + 0x20) : 0), b[0x100] = 0x80, memcpy(b + 0x140, at, 12), memcpy(b + 0x130, at, 12);
    return b;
}
static void LnSizeOf(const BYTE* b, BYTE* line) {
    const float flown = Rd<float>(b, 0x16C), size = flown < 10 ? flown / 10 : 1, alpha = flown < 4 ? flown / 4 : 1;
    const uint32_t colour = (Rd<uint32_t>(line, 0x310) & 0xFFFFFF) | (static_cast<uint32_t>(alpha * 255.0f) << 24);
    memcpy(line + 0x3B0, &size, 4), memcpy(line + 0x310, &colour, 4);
}
static void LnBulletEnd(BYTE* b) {
    if (BYTE* line = Rd<BYTE*>(b, 0x220)) LnCut(line, 0), LnRelease(line), Put(b, 0x220, 0);
    if (BYTE* second = Rd<BYTE*>(b, 0x228)) second[0x245] = 1, LnFade(Rd<BYTE*>(second, 0x290), second), LnRelease(second), Put(b, 0x228, 0);
}
static void LnBulletTrail(BYTE* b, uint8_t kind, uint8_t second) {
    LnBulletEnd(b);
    if (Rd<uint64_t>(b, 0) || static_cast<signed char>(b[0x100]) >= 0 || kind == 0x45) return;
    alignas(16) BYTE at[0x40];
    LnTransform(at, Rd<float>(b, 0x140));
    for (int i = 0; i < (second ? 2 : 1); ++i) {
        BYTE* p = MakeParticlesHook(g_ln_recipe[i], at);
        if (!p) return;
        LnAdd(g_ln_manager, p), LnSceneIn(g_ln_scene, p + 0x60), LnStart(p), Hold(p), Put(b, i ? 0x228 : 0x220, U(p));
        if (!i) LnSizeOf(b, p);
    }
}
static void LnBulletMove(BYTE* b, float x) {
    const float flown = Rd<float>(b, 0x16C) + (x - Rd<float>(b, 0x140));
    memcpy(b + 0x130, b + 0x140, 12), memcpy(b + 0x140, &x, 4), memcpy(b + 0x16C, &flown, 4);
    if (BYTE* line = Rd<BYTE*>(b, 0x220)) LnTransform(line + 0x20, x), LnSizeOf(b, line);
}

static BYTE g_ln_thrown[0xC00], g_ln_ammo[0x300];
static int g_ln_thrown_calls = 0;
static BYTE* LnNewThrown(BYTE* who, uint8_t line, uint8_t more) {
    memset(g_ln_thrown, 0, sizeof(g_ln_thrown)), memset(g_ln_ammo, 0x45, sizeof(g_ln_ammo));
    Put(g_ln_thrown, 0x358, who ? U(who + 0x20) : 0), Put(g_ln_thrown, 0x4F0, U(g_ln_ammo)), g_ln_thrown[0xB15] = 1, PutD(g_ln_thrown, 0xE8, 100);
    g_ln_ammo[0x2C4] = line, g_ln_ammo[0x2C6] = more;
    return g_ln_thrown;
}
static uint64_t LnThrownLines(BYTE* t, void*, void*, void*) {
    ++g_ln_thrown_calls;
    if (t != g_ln_thrown) return 7;
    const BYTE* ammo = Rd<BYTE*>(t, 0x4F0);
    alignas(16) BYTE at[0x40];
    LnTransform(at, Rd<double>(t, 0xE8));
    for (int i = 0; i < 2; ++i) {
        if (ammo[(t[0xB15] ? 0x2C4 : 0x2C8) + i * 2] == 0x45) continue;
        BYTE* p = MakeParticlesHook(g_ln_recipe[i], at);
        if (!p) continue;
        LnAdd(g_ln_manager, p), LnSceneIn(g_ln_scene, p + 0x60), LnStart(p), Hold(p), Put(t, i ? 0xB78 : 0xB70, U(p));
    }
    return 7;
}
static void LnThrownMove(BYTE* t, double x) {
    PutD(t, 0xE8, x);
    for (int at : {0xB70, 0xB78})
        if (BYTE* p = Rd<BYTE*>(t, static_cast<size_t>(at))) LnTransform(p + 0x20, x);
}
static void LnThrownEnd(BYTE* t) {
    for (int at : {0xB70, 0xB78})
        if (BYTE* p = Rd<BYTE*>(t, static_cast<size_t>(at))) p[0x245] = 1, LnFade(Rd<BYTE*>(p, 0x290), p), LnRelease(p), Put(t, static_cast<size_t>(at), 0);
}

static BYTE g_ln_player[0x200], g_ln_players[0x60], g_ln_cam[0x200], g_ln_weapons[0x80], g_ln_config[0x600], g_ln_audio[0x40], g_ln_pass_sound[0x40], g_ln_inst[0x40], g_ln_inst_table[0xA0];
static BYTE* g_ln_player_list[1] = {g_ln_player};
static int g_ln_whizz = 0, g_ln_whizz_started = 0, g_ln_whizz_handed = 0;
static double g_ln_whizz_at[3];
static bool g_ln_whizz_faults = false;
static BYTE* LnCamera(BYTE* player) { return g_ln_bad += player != g_ln_player, g_ln_cam; }
static BYTE* LnPassSound(BYTE* sound, const double* at) {
    if (g_ln_whizz_faults) *g_ln_nowhere = 1;
    return g_ln_bad += sound != g_ln_pass_sound, memcpy(g_ln_whizz_at, at, 24), ++g_ln_whizz, g_ln_inst;
}
static void LnPassStart(BYTE* inst) { g_ln_bad += inst != g_ln_inst, ++g_ln_whizz_started; }
static void LnPassHand(BYTE* audio, BYTE** inst) { g_ln_bad += audio != g_ln_audio || *inst != g_ln_inst || g_ln_whizz_started != g_ln_whizz, ++g_ln_whizz_handed; }

static char g_ln_log[1200];
static void LnLog(const char* fmt, ...) {
    va_list a;
    va_start(a, fmt);
    _vsnprintf_s(g_ln_log, _TRUNCATE, fmt, a);
    va_end(a);
}
static FxNote* LnNoteOf(const BYTE* system) {
    for (FxNote& n : g_fx.note)
        if (n.state >= 2 && system && n.source == system) return &n;
    return nullptr;
}
static double LnLastX(const FxNote* n) { return n && n->places ? LnX(n->place[(n->places - 1) % kFxPath].at) : -1; }

struct LnStood { uint32_t rva; BYTE was[14]; };
static LnStood g_ln_stood[24];
static int g_ln_stood_n = 0;
static void LnStandIn(uint32_t rva, const void* fn) {
    LnStood& s = g_ln_stood[g_ln_stood_n++];
    s.rva = rva, memcpy(s.was, g_img + rva, 14), StandIn(rva, fn);
}

static double g_ln_step_x = -1;
static int g_ln_step_places = 0;
static void LnStepPlace(BYTE*, const BYTE* at) { g_ln_step_x = Rd<double>(at, 0), ++g_ln_step_places; }
static void LnStepFade(BYTE*, BYTE*) {}
template <class Pose>
static void LinesInStep(Pose&& his_pose) {
    BYTE was_place[14], was_fade[14];
    memcpy(was_place, g_img + kPlaceParticles, 14), memcpy(was_fade, g_img + kFadeParticles, 14);
    StandIn(kPlaceParticles, reinterpret_cast<const void*>(&LnStepPlace)), StandIn(kFadeParticles, reinterpret_cast<const void*>(&LnStepFade));
    static BYTE system[0x400];
    const int held = 2;
    memset(system, 0, sizeof(system)), memcpy(system + 8, &held, 4);
    FxNote& n = g_fx.note[kFx - 1];
    const bool was_free = n.state == 0;
    const LONG64 f = g_echo.freq;
    memset(static_cast<void*>(&n), 0, sizeof(n));
    n.start = Clock() - f, n.rate = n.size = 1, n.recipe = {0x11E57E57, 0x11E5}, n.mine = system, n.played = n.begun = true, n.places = 2;
    n.place[0].qpc = n.start, n.place[1].qpc = n.start + 100 * f;
    LnTransform(n.place[0].at, 0), LnTransform(n.place[1].at, 100000);
    ++g_fx.running, n.state = 2;
    double shown_at[2] = {-1, -1}, due_at[2] = {-2, -2};
    for (int i = 0; i < 2; ++i) {
        Sleep(30);
        his_pose(205.5);
        BodyStep(true, g_sam, false, false, false, false);
        alignas(32) BYTE due[0x40];
        shown_at[i] = g_ln_step_x, due_at[i] = FxPlace(n, g_show.event, due) ? LnX(due) : -2;
    }
    const bool in_time = n.mine == system && g_ln_step_places >= 2 && shown_at[0] == due_at[0] && shown_at[1] == due_at[1] && due_at[1] - due_at[0] > 10;
    if (!in_time) printf("      (placed %d times; shown at %.2f and %.2f, due at %.2f and %.2f; still his %d)\n", g_ln_step_places, shown_at[0], shown_at[1], due_at[0], due_at[1], n.mine == system);
    Check(was_free && in_time, "lines: in the mod's step his trail is where it was at the moment chosen in this step, not at the one of the step before");
    if (n.mine) --g_fx.running;
    n.mine = nullptr, n.recipe = {}, n.state = 0;
    PutBack(g_img + kPlaceParticles, was_place, 14), PutBack(g_img + kFadeParticles, was_fade, 14);
}

static void LinesRehearsal(BYTE* img) {
    g_img = img;
    BYTE* const keep_base = g_echo.base;
    const auto keep_sam = g_echo.sam_entity;
    const auto keep_body = g_body.entity;
    const Show keep_show = g_show;
    void *const keep_scene = Global(kScene), *const keep_manager = Global(kParticleManager);
    const void *const keep_make = g_fx.make.call_original, *const keep_trail = g_hits_of.trail.call_original;
    const LONG keep_off = g_echo.off;
    const bool keep_two = g_two_pcs;
    g_echo.base = img, g_echo.off = 0, g_two_pcs = false;
    LnStandIn(kAddParticles, reinterpret_cast<const void*>(&LnAdd)), LnStandIn(kStartParticles, reinterpret_cast<const void*>(&LnStart));
    LnStandIn(kPlaceParticles, reinterpret_cast<const void*>(&LnPlace)), LnStandIn(kFadeParticles, reinterpret_cast<const void*>(&LnFade));
    LnStandIn(kRelease, reinterpret_cast<const void*>(&LnRelease)), LnStandIn(0xAC6DE0, reinterpret_cast<const void*>(&LnCut));
    const void *make = reinterpret_cast<const void*>(&LnMake), *trail = reinterpret_cast<const void*>(&LnBulletTrail);
    memcpy(&g_fx.make.call_original, &make, 8), memcpy(&g_hits_of.trail.call_original, &trail, 8);
    const void *scene_in = reinterpret_cast<const void*>(&LnSceneIn), *scene_out = reinterpret_cast<const void*>(&LnSceneOut);
    Put(g_ln_scene, 0, U(g_ln_scene_table)), Put(g_ln_scene_table, 0x50, U(scene_in)), Put(g_ln_scene_table, 0x58, U(scene_out));
    SetGlobal(kScene, g_ln_scene), SetGlobal(kParticleManager, g_ln_manager);
    void *const keep_players = Global(kPlayerList), *const keep_weapons = Global(0x623FA50), *const keep_audio = Global(kSoundSystem);
    const int one_player = 1;
    const float near_enough = 4;
    const void* pass_start = reinterpret_cast<const void*>(&LnPassStart);
    memcpy(g_ln_players + 0x38, &one_player, 4), Put(g_ln_players, 0x40, U(g_ln_player_list)), Put(g_ln_player, 0x48, U(g_ln_sam));
    Put(g_ln_weapons, 0x18, U(g_ln_config)), memcpy(g_ln_config + 0x520, &near_enough, 4), Put(g_ln_config, 0x560, U(g_ln_pass_sound));
    g_ln_audio[0x20] = 1, Put(g_ln_inst, 0, U(g_ln_inst_table)), Put(g_ln_inst_table, 0x90, U(pass_start));
    PutD(g_ln_cam, 0xE8, 120), PutD(g_ln_cam, 0xF0, 5000), PutD(g_ln_cam, 0xF8, 1);
    SetGlobal(kPlayerList, g_ln_players), SetGlobal(0x623FA50, g_ln_weapons), SetGlobal(kSoundSystem, g_ln_audio);
    LnStandIn(0x254B00, reinterpret_cast<const void*>(&LnCamera)), LnStandIn(0xAC6F80, reinterpret_cast<const void*>(&LnPassSound)), LnStandIn(0x2697600, reinterpret_cast<const void*>(&LnPassHand));
    for (int i = 0; i < 2; ++i) {
        const int one = 1;
        memset(g_ln_recipe[i], 0, sizeof(g_ln_recipe[i]));
        Put(g_ln_recipe[i], 0, U(img + kMoveEffectType)), memcpy(g_ln_recipe[i] + 8, &one, 4), Put(g_ln_recipe[i], 0x10, 0x11E50000u + static_cast<unsigned>(i)), Put(g_ln_recipe[i], 0x18, 0x11E5);
    }
    PutD(g_ln_sam, 0xE8, 100), PutD(g_ln_him, 0xE8, 400), PutD(g_ln_other, 0xE8, 100);
    g_echo.sam_entity = g_ln_sam, g_body.entity = g_ln_him;
    g_show = Show{}, g_show.mode = kPartner;
    const LONG64 f = g_echo.freq;
    LONG64 lag = 0;
    auto ms = [&](int n) { return f * n / 1000; };
    auto tick = [&](int n) { g_time_ahead += ms(n); };
    auto step = [&] { tick(16), g_show.event = Clock() - 1 - lag, RunFx(true); };
    auto show = [&](LONG64 moment) { g_show.event = moment, RunFx(true); };
    Check(f > 0 && !g_fx.dead && !g_hits_of.dead && Listening() && TimeRuns() && g_fx.running == 0, "lines: the pretend game stands");
    Check(g_fx.cut_on && !g_fx.cut_dead, "lines: the game's code for taking a bullet's line away is as read");
    Check(g_fx.pass_on && !g_fx.pass_dead, "passing bullets: the game's code for the sound of a bullet that passes the camera is as read");

    {
        BYTE* b = LnNewBullet(g_ln_sam, 100);
        const LONG noted = g_fx.noted;
        const int made = g_ln_made;
        BulletTrailHook(b, 3, 0);
        FxNote* n = LnNoteOf(Rd<BYTE*>(b, 0x220));
        LnBulletMove(b, 130), LnBulletEnd(b);
        step();
        const bool whole = n && n->places == 2 && LnX(n->place[0].at) == 100 && LnLastX(n) == 130 && n->stop && !n->source;
        if (!(whole && g_ln_made == made + 2)) printf("      (noted %ld, places %d, first %.1f, last %.1f, made %d)\n", g_fx.noted - noted, n ? n->places : -1, n && n->places ? LnX(n->place[0].at) : -1, LnLastX(n), g_ln_made - made);
        Check(g_fx.noted == noted + 1 && whole && g_ln_made == made + 2, "lines: a bullet's line that was over before my step came has the muzzle and the hit, and he gets one too");
        const LONG mine = g_fx.noted;
        for (BYTE* who : {g_ln_other, g_ln_him, static_cast<BYTE*>(nullptr)}) {
            BYTE* o = LnNewBullet(who, 100);
            BulletTrailHook(o, 3, 1);
            const bool game_has_them = Rd<BYTE*>(o, 0x220) && Rd<BYTE*>(o, 0x228);
            LnBulletEnd(o);
            g_ln_bad += !game_has_them;
        }
        step();
        Check(g_fx.noted == mine && g_ln_bad == 0, "lines: the line of a bullet that somebody else fired, or he, is the game's alone");
    }
    {
        BYTE* b = LnNewBullet(g_ln_sam, 100);
        BulletTrailHook(b, 3, 0);
        FxNote* n = LnNoteOf(Rd<BYTE*>(b, 0x220));
        lag = ms(2000);
        for (int i = 1; i <= 3; ++i) LnBulletMove(b, 100.0f + 10.0f * static_cast<float>(i)), step();
        const int every = n ? n->places : -1;
        LnBulletMove(b, 140), LnBulletEnd(b);
        step();
        if (!(every == 4 && LnLastX(n) == 140)) printf("      (places after three steps %d, last place %.1f)\n", every, LnLastX(n));
        Check(every == 4 && n && n->places == 5 && LnLastX(n) == 140 && n->stop == n->place[4].qpc, "lines: its place is noted at the launch, in every step, and once more where it ended");
        const int made = g_ln_made;
        show(n->place[1].qpc);
        const BYTE* his = n->mine;
        const double first = his ? LnX(his + 0x20) : -1;
        show(n->place[3].qpc);
        const double then = n->mine ? LnX(n->mine + 0x20) : -1;
        show((n->place[3].qpc + n->place[4].qpc) / 2);
        const double between = n->mine ? LnX(n->mine + 0x20) : -1;
        show(n->stop);
        if (!(first == 110 && then == 130)) printf("      (his line at %.2f, then %.2f, then %.2f)\n", first, then, between);
        Check(g_ln_made == made + 1 && his && n->mine == nullptr && first == 110 && then == 130 && between > 134.9 && between < 135.1, "lines: his line flies the same way: at each moment it is where mine was");
        lag = 0;
    }
    {
        BYTE* b = LnNewBullet(g_ln_sam, 100);
        const LONG noted = g_fx.noted;
        BulletTrailHook(b, 3, 0);
        FxNote* one = LnNoteOf(Rd<BYTE*>(b, 0x220));
        LnBulletMove(b, 104);
        BulletTrailHook(b, 3, 0);
        FxNote* two = LnNoteOf(Rd<BYTE*>(b, 0x220));
        lag = ms(2000), step();
        const bool both = g_fx.noted == noted + 2 && one && two && one != two && one->stop && !one->source && LnX(one->place[0].at) == 100 && LnLastX(one) == 104 && !two->stop && two->source && LnX(two->place[0].at) == 104;
        LnBulletEnd(b), step(), lag = 0;
        Check(both && two->stop && !two->source, "lines: a line the game makes anew in the same step is a second line, and the first one is over where it was");
    }

    static Tables tables;
    SetTables(&tables, Played());
    const Table& moves = tables.table[4];
    {
        BYTE* b = LnNewBullet(g_ln_sam, 100);
        BulletTrailHook(b, 3, 0);
        FxNote* n = LnNoteOf(Rd<BYTE*>(b, 0x220));
        lag = ms(2000);
        for (int i = 1; i <= 3; ++i) LnBulletMove(b, 100.0f + 2.0f * static_cast<float>(i)), step();
        auto size = [&] { return n->mine ? Rd<float>(n->mine, 0x3B0) : -1.0f; };
        auto shows = [&] { return n->mine ? static_cast<int>(Rd<uint32_t>(n->mine, 0x310) >> 24) : -1; };
        show(n->start);
        const float size0 = size();
        const int shows0 = shows();
        show(n->place[1].qpc);
        const float size1 = size();
        const int shows1 = shows();
        show((n->place[1].qpc + n->place[2].qpc) / 2);
        const float size_between = size();
        const int shows_between = shows();
        show(n->place[3].qpc);
        const float size3 = size();
        const bool hue = n->mine && (Rd<uint32_t>(n->mine, 0x310) & 0xFFFFFF) == 0xA0B0C0;
        LnBulletEnd(b), step(), show(n->stop), lag = 0;
        const bool as_then = size0 == 0 && shows0 == 0 && size1 == 0.2f && shows1 == 127 && size_between > 0.29f && size_between < 0.31f && shows_between > 185 && shows_between < 197 && size3 == 0.6f && hue;
        if (!as_then) printf("      (size %.2f %.2f %.2f %.2f, shows %d %d %d)\n", size0, size1, size_between, size3, shows0, shows1, shows_between);
        Check(as_then && !n->mine, "lines: his line is as big, and shows as much, as mine did at that moment (not as mine does now)");
        static FxNote odd;
        auto good = [&](float size_there, int place) {
            memset(static_cast<void*>(&odd), 0, sizeof(odd));
            odd.recipe = IdOf(g_ln_recipe[0]), odd.start = 5, odd.rate = odd.size = 1, odd.places = 3;
            for (int i = 0; i < 3; ++i) odd.place[i].qpc = 100 + i;
            if (sizeof(odd.place[0]) > 0x48) memcpy(reinterpret_cast<BYTE*>(&odd.place[place]) + 0x48, &size_there, 4);
            return moves.good(moves, reinterpret_cast<BYTE*>(&odd));
        };
        Check(good(0.5f, 0) && good(1, 2) && !good(NAN, 0) && !good(1e9f, 1) && !good(-1e9f, 2), "lines: a size for a place that is no number, or far too big, is refused");
    }

    auto in_the_air = [](BYTE* p, int particles) { memcpy(p + 0x240, &particles, 4); };
    {
        BYTE* b = LnNewBullet(g_ln_sam, 100);
        BulletTrailHook(b, 3, 1);
        FxNote *n = LnNoteOf(Rd<BYTE*>(b, 0x220)), *n2 = LnNoteOf(Rd<BYTE*>(b, 0x228));
        lag = ms(40);
        for (int i = 1; i <= 6; ++i) LnBulletMove(b, 100.0f + 10.0f * static_cast<float>(i)), step();
        BYTE *his = n->mine, *his2 = n2->mine;
        const bool both_run = his && his2 && LnListed(his) && LnListed(his2);
        if (his) in_the_air(his, 7);
        if (his2) in_the_air(his2, 7);
        const int cuts = g_ln_cut, fades = g_ln_faded;
        LnBulletEnd(b);
        for (int i = 0; i < 6; ++i) step();
        const bool gone = his && !n->mine && !LnListed(his) && !g_ln_shown[LnIndex(his)] && !g_ln_dying[LnIndex(his)] && !g_ln_used[LnIndex(his)];
        const bool dies = his2 && !n2->mine && LnListed(his2) && g_ln_dying[LnIndex(his2)];
        if (!(both_run && gone && dies)) printf("      (both ran %d; his first line gone at once %d, his second dies out %d; cuts %d, fades %d)\n", both_run, gone, dies, g_ln_cut - cuts, g_ln_faded - fades);
        Check(both_run && gone && dies && g_ln_cut == cuts + 2 && g_ln_faded == fades + 2, "lines: at the hit his bullet's line is taken away at once, by the game's own call, as mine was; a second line dies out as mine does");
        LnDieOut(), lag = 0;
    }
    {
        BYTE* b = LnNewBullet(g_ln_sam, 100);
        BulletTrailHook(b, 3, 0);
        FxNote* n = LnNoteOf(Rd<BYTE*>(b, 0x220));
        LnBulletMove(b, 3 + 100), LnBulletEnd(b);
        const int cuts = g_ln_cut, fades = g_ln_faded;
        lag = ms(2000), step(), lag = 0;
        show(n->stop);
        BYTE* his = n->mine;
        const bool there = his && g_ln_made_x == 100 && LnX(his + 0x20) == 103 && Rd<float>(his, 0x3B0) == 0.3f && LnListed(his) && g_ln_shown[LnIndex(his)];
        if (his) in_the_air(his, 3);
        show(n->stop + ms(16));
        const bool gone = his && !n->mine && !LnListed(his) && !g_ln_used[LnIndex(his)] && g_ln_cut == cuts + 1 && g_ln_faded == fades;
        if (!(there && gone)) printf("      (there for a step %d: made at %.1f, now at %.1f; then gone %d: cuts %d, fades %d)\n", there, g_ln_made_x, his && g_ln_used[LnIndex(his)] ? LnX(his + 0x20) : -1, gone, g_ln_cut - cuts, g_ln_faded - fades);
        Check(there && gone, "lines: a line that was over before his step came is made at the muzzle, moved to the hit, shown for one step and then taken away");
    }
    {
        bool died_out = true;
        for (int why = 0; why < 2; ++why) {
            BYTE* b = LnNewBullet(g_ln_sam, 100);
            BulletTrailHook(b, 3, 0);
            FxNote* n = LnNoteOf(Rd<BYTE*>(b, 0x220));
            LnBulletMove(b, 110), step();
            BYTE* his = n->mine;
            if (his) in_the_air(his, 4);
            const int cuts = g_ln_cut;
            LnBulletEnd(b);
            g_his_stands = why == 1;
            tick(16), g_show.event = Clock() - 1, RunFx(why != 0);
            g_his_stands = false;
            died_out = died_out && his && !n->mine && g_ln_dying[LnIndex(his)] && g_ln_cut == cuts + 1 && !n->played;
            step();
            LnDieOut();
        }
        Check(died_out, "lines: when he is not shown, or his game stands still, at the end of a line, it dies out and nothing is taken out of the game's list by the mod");
    }
    {
        g_ln_busy = true;
        BYTE* b = LnNewBullet(g_ln_sam, 100);
        BulletTrailHook(b, 3, 0);
        FxNote* n = LnNoteOf(Rd<BYTE*>(b, 0x220));
        LnBulletMove(b, 110), step();
        const BYTE* his = n->mine;
        const bool waits = his && !Rd<BYTE*>(his, 0x290) && !LnListed(his);
        const int cuts = g_ln_cut;
        LnBulletEnd(b), step(), step();
        const bool no_call = g_ln_cut == cuts + 1 && !n->mine;
        LnBusyOver();
        Check(waits && no_call && g_ln_off_list == 0 && !g_ln_used[LnIndex(his)], "lines: a line of his that the game has not put in its list yet is not taken out of it: it ends the old way, and nothing is left");
    }
    {
        static FxNote odd;
        auto good = [&](int line, int cut) {
            memset(static_cast<void*>(&odd), 0, sizeof(odd));
            odd.recipe = IdOf(g_ln_recipe[0]), odd.start = 5, odd.rate = odd.size = 1, odd.line = static_cast<BYTE>(line), (&odd.line)[1] = static_cast<BYTE>(cut);
            return moves.good(moves, reinterpret_cast<BYTE*>(&odd));
        };
        Check(good(0, 0) && good(1, 1) && !good(7, 0) && !good(1, 7), "lines: 'a bullet's line' and 'taken away at once' are yes or no: anything else from the other PC is refused");
    }

    {
        auto a_line_ends = [&](BYTE** his) {
            BYTE* b = LnNewBullet(g_ln_sam, 100);
            BulletTrailHook(b, 3, 0);
            FxNote* n = LnNoteOf(Rd<BYTE*>(b, 0x220));
            LnBulletMove(b, 110), step();
            *his = n->mine;
            if (*his) in_the_air(*his, 2);
            LnBulletEnd(b), step(), step();
            return *his && !n->mine;
        };
        BYTE* his = nullptr;
        const int not_cut = g_fx.cut_not, cuts = g_fx.cuts;
        g_fx.cut_on = false;
        const bool old_way = a_line_ends(&his) && g_ln_dying[LnIndex(his)] && g_fx.cut_not == not_cut + 1;
        g_fx.cut_on = true;
        const bool new_way = a_line_ends(&his) && !g_ln_used[LnIndex(his)] && g_fx.cuts == cuts + 1;
        Check(old_way && new_way, "lines: when the game's bytes for it differ his lines die out as before; counted either way");
        StandIn(0xAC6DE0, reinterpret_cast<const void*>(&LnFaulty));
        const int running = g_fx.running;
        const bool faulted = a_line_ends(&his) && g_fx.cut_dead && !g_fx.dead && g_fx.running == running;
        BYTE* lost = his;
        StandIn(0xAC6DE0, reinterpret_cast<const void*>(&LnCut));
        const bool after = a_line_ends(&his) && g_ln_dying[LnIndex(his)] && g_fx.cuts == cuts + 1;
        Check(faulted && after, "lines: a fault in the game's call switches off only that: the next line of his dies out as before, the rest goes on");
        g_fx.cut_dead = 0, LnCut(lost, 0), LnRelease(lost), LnDieOut();
    }

    {
        auto fire = [&](int steps, int every, int bullets, uint8_t second) {
            static BYTE* flying[16];
            static int since[16];
            for (int i = 0; i < 16; ++i) flying[i] = nullptr;
            for (int s = 0; s < steps; ++s) {
                for (int i = 0; i < 16; ++i)
                    if (flying[i] && ++since[i] > 6) LnBulletEnd(flying[i]), flying[i] = nullptr;
                    else if (flying[i]) LnBulletMove(flying[i], Rd<float>(flying[i], 0x140) + 5);
                for (int k = 0; s % every == 0 && k < bullets; ++k)
                    for (int i = 0; i < 16; ++i)
                        if (!flying[i]) {
                            flying[i] = g_ln_bullet[i], since[i] = 0;
                            const float at[3] = {100, 5, 1};
                            memset(flying[i], 0, 0x240), Put(flying[i], 8, U(g_ln_sam + 0x20)), flying[i][0x100] = 0x80, memcpy(flying[i] + 0x140, at, 12);
                            BulletTrailHook(flying[i], 3, second);
                            break;
                        }
                step(), LnDieOut();
            }
            for (int i = 0; i < 16; ++i)
                if (flying[i]) LnBulletEnd(flying[i]);
            step(), step(), LnDieOut();
        };
        const LONG full = g_fx.full, noted = g_fx.noted;
        fire(312, 20, 12, 0);
        const LONG lost_one_pc = g_fx.full - full, noted_one_pc = g_fx.noted - noted;
        g_two_pcs = true;
        fire(312, 3, 2, 1);
        g_two_pcs = false;
        const LONG lost_two_pcs = g_fx.full - full - lost_one_pc, noted_two_pcs = g_fx.noted - noted - noted_one_pc;
        if (lost_one_pc || lost_two_pcs) printf("      (no room for %ld of %ld lines of the shotgun, and for %ld of %ld on two PCs)\n", lost_one_pc, noted_one_pc + lost_one_pc, lost_two_pcs, noted_two_pcs + lost_two_pcs);
        Check(lost_one_pc == 0 && noted_one_pc == 192 && lost_two_pcs == 0 && noted_two_pcs == 416, "lines: there is room for every line of a shotgun (36 a second) and of a fast gun on two PCs (80 a second)");
    }

    const void *lines = reinterpret_cast<const void*>(&LnThrownLines), *const keep_lines = g_fx.thrown.call_original;
    memcpy(&g_fx.thrown.call_original, &lines, 8);
    auto set_up = [&](BYTE* thrown) { return ThrownLinesHook(thrown, nullptr, nullptr, nullptr); };
    Check(g_fx.thrown_on && !g_fx.thrown_dead, "thrown lines: the game's code for the lines of a thrown thing is as read");
    {
        const LONG noted = g_fx.noted;
        const int made = g_ln_made;
        BYTE* t = LnNewThrown(g_ln_sam, 36, 37);
        const bool passed_on = set_up(t) == 7;
        FxNote *one = LnNoteOf(Rd<BYTE*>(t, 0xB70)), *two = LnNoteOf(Rd<BYTE*>(t, 0xB78));
        const bool both = passed_on && g_fx.noted == noted + 2 && one && two && one != two && one->recipe == IdOf(g_ln_recipe[0]) && two->recipe == IdOf(g_ln_recipe[1]) && !one->line && !two->line && !t_fx_mine;
        if (!both) printf("      (noted %ld of 2)\n", g_fx.noted - noted);
        Check(both, "thrown lines: the two lines the game hangs on a thing Sam throws or launches are noted, each with its recipe");
        if (both) {
            lag = ms(40);
            for (int i = 1; i <= 12; ++i) LnThrownMove(t, 100 + 2 * i), step();
            BYTE *his = one->mine, *his2 = two->mine;
            const bool fly = g_ln_made == made + 4 && his && his2 && LnX(one->place[0].at) == 100 && LnLastX(one) > 110 && LnX(his + 0x20) > 110 && LnX(his + 0x20) < 124 && LnX(his2 + 0x20) == LnX(his + 0x20);
            if (his) in_the_air(his, 5);
            if (his2) in_the_air(his2, 5);
            const int cuts = g_ln_cut;
            LnThrownMove(t, 130), LnThrownEnd(t);
            for (int i = 0; i < 5; ++i) step();
            const bool end = LnLastX(one) == 130 && LnLastX(two) == 130 && one->stop && two->stop && !one->cut && !two->cut && !one->mine && !two->mine && g_ln_cut == cuts && his && his2 && g_ln_dying[LnIndex(his)] && g_ln_dying[LnIndex(his2)];
            if (!(fly && end)) printf("      (fly %d, end %d: last place %.1f, his at %.1f)\n", fly, end, LnLastX(one), his ? LnX(his + 0x20) : -1);
            Check(fly && end, "thrown lines: his fly with the thing, as mine do, and die out where the game ends mine");
            LnDieOut(), lag = 0;
        }
    }
    {
        const LONG noted = g_fx.noted;
        for (BYTE* who : {g_ln_other, g_ln_him, static_cast<BYTE*>(nullptr)}) {
            BYTE* t = LnNewThrown(who, 36, 37);
            set_up(t);
            g_ln_bad += !Rd<BYTE*>(t, 0xB70) || !Rd<BYTE*>(t, 0xB78);
            LnThrownEnd(t);
        }
        const bool others = g_fx.noted == noted;
        BYTE* t = LnNewThrown(g_ln_sam, 0x45, 0x45);
        set_up(t);
        const bool no_line = g_fx.noted == noted && !Rd<BYTE*>(t, 0xB70);
        BYTE* const keep_ride = g_items.my_ride;
        g_items.my_ride = g_ln_other;
        t = LnNewThrown(g_ln_other, 36, 0x45);
        set_up(t);
        const bool ride = g_fx.noted == noted + 1 && LnNoteOf(Rd<BYTE*>(t, 0xB70));
        g_items.my_ride = keep_ride;
        LnThrownEnd(t), step(), step();
        Check(others && no_line && ride && !t_fx_mine, "thrown lines: only the lines of what Sam threw, or my ride launched, are his");
        BYTE* const unreadable = static_cast<BYTE*>(VirtualAlloc(nullptr, 4096, MEM_RESERVE, PAGE_NOACCESS));
        const int calls = g_ln_thrown_calls;
        const LONG before = g_fx.noted;
        const bool passed_on = set_up(unreadable) == 7 && g_ln_thrown_calls == calls + 1 && g_fx.thrown_dead && !g_fx.dead && !t_fx_mine;
        t = LnNewThrown(g_ln_sam, 36, 0x45);
        set_up(t);
        const bool off = g_fx.noted == before && Rd<BYTE*>(t, 0xB70);
        LnThrownEnd(t);
        Check(passed_on && off, "thrown lines: a fault there switches off only the lines of thrown things; the game's own call is passed on");
        g_fx.thrown_dead = 0, VirtualFree(unreadable, 0, MEM_RELEASE);
    }
    memcpy(&g_fx.thrown.call_original, &keep_lines, 8);

    {
        auto bullets_pass = [&](int bullets, uint8_t second, bool shown) {
            BYTE* b[2] = {};
            const int before = g_ln_whizz;
            lag = ms(40);
            for (int k = 0; k < bullets; ++k) b[k] = LnNewBullet(g_ln_sam, 100), BulletTrailHook(b[k], 3, second);
            for (int i = 1; i <= 10; ++i) {
                for (int k = 0; k < bullets; ++k)
                    if (i <= 6) LnBulletMove(b[k], 100.0f + 10.0f * static_cast<float>(i));
                    else if (i == 8) LnBulletEnd(b[k]);
                tick(16), g_show.event = Clock() - 1 - lag, RunFx(shown);
            }
            for (int i = 0; i < 4; ++i) step();
            LnDieOut(), lag = 0;
            return g_ln_whizz - before;
        };
        const int far_off = bullets_pass(1, 0, true);
        PutD(g_ln_cam, 0xF0, 7);
        const int one = bullets_pass(1, 0, true);
        const bool at_camera = g_ln_whizz_at[0] == 120 && g_ln_whizz_at[1] == 7 && g_ln_whizz_at[2] == 1;
        if (!(one >= 1 && one <= 2 && at_camera)) printf("      (sounds: far off %d, passing %d, at %.1f %.1f %.1f; started %d, handed over %d of %d)\n", far_off, one, g_ln_whizz_at[0], g_ln_whizz_at[1], g_ln_whizz_at[2], g_ln_whizz_started, g_ln_whizz_handed, g_ln_whizz);
        Check(far_off == 0 && one >= 1 && one <= 2 && at_camera && g_ln_whizz_started == g_ln_whizz && g_ln_whizz_handed == g_ln_whizz,
              "passing bullets: a bullet of his that passes my camera makes the game's sound there, started and handed over as the game does; one far off makes none");
        const int with_second_line = bullets_pass(1, 1, true), two_at_once = bullets_pass(2, 0, true);
        if (!(with_second_line == one && two_at_once == one)) printf("      (one bullet %d; with a second line %d; two bullets side by side %d)\n", one, with_second_line, two_at_once);
        Check(one > 0 && with_second_line == one && two_at_once == one, "passing bullets: only a bullet's own line counts, and there is one sound a step at most");
        const int not_shown = bullets_pass(1, 0, false);
        g_his_stands = true;
        const int his_game_stands = bullets_pass(1, 0, true);
        g_his_stands = false;
        const bool sounds_on = g_voices.on;
        g_voices.on = false;
        const int sounds_off = bullets_pass(1, 0, true);
        g_voices.on = sounds_on, g_voices.dead = 1;
        const int sounds_dead = bullets_pass(1, 0, true);
        g_voices.dead = 0;
        const int again = bullets_pass(1, 0, true);
        if (not_shown || his_game_stands || sounds_off || sounds_dead || again != one) printf("      (not shown %d, his game stands still %d, his sounds off %d, his sounds dead %d; then again %d)\n", not_shown, his_game_stands, sounds_off, sounds_dead, again);
        Check(one > 0 && !not_shown && !his_game_stands && !sounds_off && !sounds_dead && again == one, "passing bullets: no sound while he is not shown, a game stands still, or his sounds are off or dead; and none is made up for later");
        const int passed = g_fx.passed, silent = g_fx.pass_silent;
        Put(g_ln_config, 0x560, 0);
        const int no_sound = bullets_pass(1, 0, true);
        Put(g_ln_config, 0x560, U(g_ln_pass_sound));
        const bool counted = !no_sound && g_fx.passed == passed && g_fx.pass_silent == silent + one;
        g_fx.pass_on = false;
        const int bytes_differ = bullets_pass(1, 0, true);
        g_fx.pass_on = true, tick(400);
        const int passed_then = g_fx.passed;
        const bool counted_too = bullets_pass(1, 0, true) == one && g_fx.passed == passed_then + one && passed_then == passed;
        if (!(counted && !bytes_differ && counted_too)) printf("      (no sound: calls %d, counted silent %d of %d; bytes differ: %d; then counted %d)\n", no_sound, g_fx.pass_silent - silent, one, bytes_differ, g_fx.passed - passed);
        Check(counted && !bytes_differ && counted_too, "passing bullets: counted, also when the game has no sound for it; off when the game's bytes differ");
        g_ln_whizz_faults = true;
        const LONG noted = g_fx.noted;
        const int played = g_fx.played;
        const int at_fault = bullets_pass(1, 0, true);
        g_ln_whizz_faults = false;
        const bool only_that = !at_fault && g_fx.pass_dead && !g_fx.dead && g_fx.noted == noted + 1 && g_fx.played == played + 1;
        Check(only_that && bullets_pass(1, 0, true) == 0, "passing bullets: a fault in the game's sound call switches off only this sound; his lines go on");
        g_fx.pass_dead = 0, tick(400);
        BYTE* b = LnNewBullet(g_ln_sam, 100);
        BulletTrailHook(b, 3, 0);
        FxNote* n = LnNoteOf(Rd<BYTE*>(b, 0x220));
        lag = ms(2000);
        for (int i = 1; i <= 3; ++i) LnBulletMove(b, 100.0f + 10.0f * static_cast<float>(i)), step();
        const int before = g_ln_whizz;
        LnBulletEnd(b), step();
        show(n->stop + ms(330)), lag = 0;
        Check(g_ln_whizz == before && n->heard, "passing bullets: what comes later than a quarter of a second is not sounded");
        static Fx::Maker keep_makers[kMakers];
        memcpy(static_cast<void*>(keep_makers), g_fx.maker, sizeof(keep_makers)), memset(static_cast<void*>(g_fx.maker), 0, sizeof(g_fx.maker));
        const BYTE* const line_made_from = Find(n->recipe, Kind::MoveEffect);
        const LONG line_kind = line_made_from ? static_cast<LONG>(_byteswap_ulong(Rd<uint32_t>(line_made_from, 0x10))) : 0;
        g_fx.maker[0].kind = 0x7777, g_fx.maker[0].on_me = 5, g_fx.maker[1].kind = line_kind, g_fx.maker[1].on_me = 5;
        const int shown_before = g_fx.played;
        bullets_pass(1, 0, true);
        static char only_me[1024];
        const int still_missing = MissingOnHim(only_me, sizeof(only_me));
        const LONG shown_on_him = g_fx.maker[1].on_him;
        if (!(line_kind && g_fx.played > shown_before && shown_on_him == g_fx.played - shown_before && still_missing == 1)) printf("      (kind %08lX, shown %d times, counted on him %ld, missing %d:%s)\n", line_kind, g_fx.played - shown_before, shown_on_him, still_missing, only_me);
        Check(line_kind && g_fx.played > shown_before && shown_on_him == g_fx.played - shown_before && still_missing == 1, "particle kinds: what the mod itself starts for him counts as shown on him, and is not in the log's list of kinds that show only on me");
        memcpy(static_cast<void*>(g_fx.maker), keep_makers, sizeof(keep_makers));
        PutD(g_ln_cam, 0xF0, 5000);
    }

    {
        BYTE* b = LnNewBullet(g_ln_sam, 100);
        BulletTrailHook(b, 3, 0);
        FxNote* n = LnNoteOf(Rd<BYTE*>(b, 0x220));
        LnBulletMove(b, 110), step();
        const int made = g_ln_made;
        const bool ran = n->mine != nullptr;
        const int running = g_fx.running;
        LnBulletMove(b, 120), tick(16), g_show.event = Clock() - 1, RunFx(false);
        const bool went = ran && !n->mine && !n->played && g_ln_made == made && g_fx.running == 0 && running >= 1;
        LnBulletMove(b, 130), step();
        const bool back = n->mine && g_ln_made == made + 1 && g_ln_made_x == 100 && LnX(n->mine + 0x20) > 120;
        const double back_at = n->mine ? LnX(n->mine + 0x20) : -1;
        LnBulletEnd(b), step(), step();
        if (!(went && back && !n->mine)) printf("      (ran %d, went %d [played %d, made %d], back %d [made %d at %.1f, now at %.1f], still his %d)\n", ran, went, n->played, g_ln_made - made, back, g_ln_made - made, g_ln_made_x, back_at, n->mine != nullptr);
        Check(went && back && !n->mine, "lines: when he goes his line dies out, and when he is back while mine still flies it is drawn again");
    }
    {
        const LONG full = g_fx.full, noted = g_fx.noted;
        BYTE* mine[8];
        for (BYTE*& m : mine) m = LnNewBullet(g_ln_sam, 100);
        for (int i = 0; i < 40; ++i)
            for (BYTE* m : mine) BulletTrailHook(m, 3, 0);
        const LONG lost = g_fx.full - full, kept = g_fx.noted - noted;
        bool game_has_all = true;
        for (BYTE* m : mine) game_has_all = game_has_all && Rd<BYTE*>(m, 0x220), LnBulletEnd(m);
        lag = ms(2000), step(), tick(4100), step(), lag = 0;
        BYTE* b = LnNewBullet(g_ln_sam, 100);
        const LONG then = g_fx.noted;
        BulletTrailHook(b, 3, 0);
        const bool room_again = g_fx.noted == then + 1 && g_fx.full == full + lost;
        LnBulletEnd(b), step(), step();
        if (!(lost > 0 && kept + lost <= 320 && game_has_all && room_again)) printf("      (kept %ld, no room for %ld of 320; room again %d)\n", kept, lost, room_again);
        Check(lost > 0 && kept > 0 && kept <= kFx && kept + lost <= 320 && game_has_all && room_again && !g_fx.dead, "lines: with no room left a line is counted and left to the game alone; four seconds on there is room again");
    }
    {
        BYTE* const unreadable = static_cast<BYTE*>(VirtualAlloc(nullptr, 4096, MEM_RESERVE, PAGE_NOACCESS));
        BYTE* b = LnNewBullet(g_ln_sam, 100);
        b[0] = 1;
        const void* odd = reinterpret_cast<const void*>(+[](BYTE* bullet, uint8_t, uint8_t) { Put(bullet, 0x220, U(bullet) ? Rd<uint64_t>(bullet, 0x230) : 0); });
        Put(b, 0x230, U(unreadable));
        memcpy(&g_hits_of.trail.call_original, &odd, 8);
        BulletTrailHook(b, 3, 0);
        memcpy(&g_hits_of.trail.call_original, &trail, 8);
        Check(g_fx.dead && !g_hits_of.dead && Rd<BYTE*>(b, 0x220) == unreadable, "lines: a fault while a bullet's line is noted switches off the trails only, after the game's own function has run");
        g_fx.dead = 0, Put(b, 0x220, 0), VirtualFree(unreadable, 0, MEM_RELEASE);
    }
    {
        const auto keep_log = g_log_now;
        char want[3][80];
        _snprintf_s(want[0], _TRUNCATE, "taken away at once %d, died out instead %d", g_fx.cuts, g_fx.cut_not);
        _snprintf_s(want[1], _TRUNCATE, "set-ups %ld", g_fx.thrown_mine);
        _snprintf_s(want[2], _TRUNCATE, "heard %d, no sound from the game %d", g_fx.passed, g_fx.pass_silent);
        g_ln_log[0] = 0, g_log_now = &LnLog, LogLines(), g_log_now = keep_log;
        const bool said = strstr(g_ln_log, want[0]) && strstr(g_ln_log, want[1]) && strstr(g_ln_log, want[2]) && !strstr(g_ln_log, "OFF") && strlen(g_ln_log) < 1000;
        g_fx.cut_on = false, g_fx.pass_dead = 1;
        g_log_now = &LnLog, LogLines(), g_log_now = keep_log;
        g_fx.cut_on = true, g_fx.pass_dead = 0;
        Check(said && g_fx.cuts > 0 && g_fx.thrown_mine > 0 && g_fx.passed > 0 && strstr(g_ln_log, "lines OFF (BYTES DIFFER)") && strstr(g_ln_log, "camera OFF AFTER A FAULT"), "lines: the log says how many lines were taken away, how many thrown things had lines and how many bullets were heard, and what is off");
    }

    LnDieOut();
    ForgetFx(), TidyIds(true);
    const int left = LnAlive();
    if (left || g_ln_bad || g_ln_off_list || g_ln_list_n) printf("      (systems left %d, wrong %d, off the list %d, still listed %d)\n", left, g_ln_bad, g_ln_off_list, g_ln_list_n);
    Check(left == 0 && g_ln_list_n == 0 && g_fx.running == 0 && Rd<int>(g_ln_recipe[0], 8) == 1 && Rd<int>(g_ln_recipe[1], 8) == 1, "lines: every system and every recipe is given back exactly once");
    Check(g_ln_bad == 0 && g_ln_off_list == 0 && !g_fx.dead && !g_hits_of.dead && !g_fx.cut_dead && !g_fx.thrown_dead && !g_fx.pass_dead && !g_voices.dead, "lines: no stand-in saw a wrong value, nothing was taken out of the game's list twice, and nothing had a fault");
    while (g_ln_stood_n) {
        const LnStood& s = g_ln_stood[--g_ln_stood_n];
        PutBack(g_img + s.rva, s.was, 14);
    }
    memcpy(&g_fx.make.call_original, &keep_make, 8), memcpy(&g_hits_of.trail.call_original, &keep_trail, 8);
    SetGlobal(kScene, keep_scene), SetGlobal(kParticleManager, keep_manager);
    SetGlobal(kPlayerList, keep_players), SetGlobal(0x623FA50, keep_weapons), SetGlobal(kSoundSystem, keep_audio);
    g_echo.base = keep_base, g_echo.sam_entity = keep_sam, g_body.entity = keep_body, g_show = keep_show, g_echo.off = keep_off, g_two_pcs = keep_two;
}
