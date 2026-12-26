#pragma once

alignas(16) static BYTE g_p2[64][0x400];
static int g_p2_made = 0, g_p2_his = 0, g_p2_faded = 0;
static bool g_p2_game = false;
static BYTE* g_p2_last_his = nullptr;
static BYTE* P2Make(BYTE* recipe, const BYTE* at) {
    BYTE* p = g_p2[g_p2_made++ % 64];
    memset(p, 0, sizeof(g_p2[0]));
    const uint32_t shown = 0x3C3300;
    Put(p, 0x298, U(recipe)), memcpy(p + 0x8C, &shown, 4), memcpy(p + 0x20, at, 0x40);
    p[0x244] = 0, p[0x245] = 1;
    Hold(recipe);
    if (!g_p2_game) ++g_p2_his, g_p2_last_his = p;
    return p;
}
static void P2Add(void*, BYTE* p) { Hold(p); }
static void P2Start(BYTE* p) {
    const uint64_t life = 0x7FFFFFFF;
    p[0x244] = 1, p[0x245] = 0, memcpy(p + 0x170, &life, 8);
}
static void P2Place(BYTE* p, const BYTE* at) { memcpy(p + 0x20, at, 0x40); }
static void P2Fade(void*, BYTE* p) { p[0x3F0] = 1, ++g_p2_faded; }
static void P2Scene(BYTE*, BYTE*) {}
static bool P2Lives(const BYTE* p) { return Rd<int>(p, 0x210) > 0 || Rd<int>(p, 0x220) > 0 || Rd<int>(p, 0x170) > 0; }

struct ThrownFx {
    alignas(16) BYTE comp[0x70], res[0x60];
    BYTE *recipe[4], *system[4];
};
static void TfStart(ThrownFx* c, BYTE* thing, int recipes, bool flying, bool after_blast) {
    memset(c->comp, 0, sizeof(c->comp)), memset(c->res, 0, sizeof(c->res));
    Put(c->comp, 0, U(g_img + 0x33C80B0)), Put(c->comp, 0x30, U(c->res)), Put(c->comp, 0x48, U(thing)), Put(c->comp, 0x58, U(c->system));
    memcpy(c->res + 0x20, &recipes, 4), Put(c->res, 0x28, U(c->recipe)), c->res[0x50] = flying, c->res[0x51] = after_blast;
    c->comp[0x38] = 1;
    for (int i = 0; i < recipes; ++i) {
        g_p2_game = true;
        BYTE* const p = MakeParticlesHook(c->recipe[i], thing + 0xE8);
        g_p2_game = false;
        P2Add(g_em, p), P2Start(p), Hold(p);
        c->system[i] = p;
        const int more = i + 1;
        memcpy(c->comp + 0x50, &more, 4);
    }
}
static void TfUpdate(ThrownFx* c) {
    const BYTE* const thing = Rd<BYTE*>(c->comp, 0x48);
    if (!thing || Rd<BYTE*>(thing, 0) != g_img + kThrownVtable) return;
    const int state = Rd<int>(thing, 0x558);
    const bool on = (c->res[0x50] && state == 0) || (c->res[0x51] && state == 1);
    for (int i = 0; i < Rd<int>(c->comp, 0x50); ++i) {
        BYTE* const p = c->system[i];
        if (on && !P2Lives(p)) P2Start(p);
        if (!on && P2Lives(p)) p[0x245] = 1;
    }
}
static void TfEnd(ThrownFx* c) {
    for (int i = 0; i < Rd<int>(c->comp, 0x50); ++i) c->system[i][0x245] = 1;
}
static void E2Destroy(BYTE* e) {
    for (Follow& w : g_follow)
        if (w.weak.target == e + 0x20) w.weak.target = nullptr;
    for (Lasting& l : g_shots.lasting)
        if (l.weapon.target == e + 0x20) l.weapon.target = nullptr;
    for (ThrownNote& n : g_thrown.note)
        if (n.weak.target == e + 0x20) n.weak.target = nullptr;
    if (Thing* t = TOf(e)) t->weak = nullptr;
}
static int E2Notes(const Id& recipe, bool running) {
    int n = 0;
    for (int i = 0; i < kFx; ++i) n += g_my_fx[i].state >= 2 && g_my_fx[i].recipe == recipe && (!running || !g_my_fx[i].stop);
    return n;
}

static char g_e2_said[48][1100];
static int g_e2_lines = 0;
static void E2Hear(const char* fmt, ...) {
    va_list a;
    va_start(a, fmt);
    if (g_e2_lines < 48) _vsnprintf_s(g_e2_said[g_e2_lines++], sizeof(g_e2_said[0]), _TRUNCATE, fmt, a);
    va_end(a);
}
static int E2Said(const char* part) {
    int n = 0;
    for (int i = 0; i < g_e2_lines; ++i) n += strstr(g_e2_said[i], part) != nullptr;
    return n;
}
template <class F> static const char* E2Tells(F tell, const char* words) {
    void (*const log_was)(const char*, ...) = g_log_now;
    g_e2_lines = 0, g_log_now = E2Hear, tell(), g_log_now = log_was;
    for (int i = 0; i < g_e2_lines; ++i)
        if (const char* at = strstr(g_e2_said[i], words)) return at;
    return nullptr;
}
static bool E2Thrown(int* n) {
    const char* const at = E2Tells(LogMoreEffects, "things I threw ");
    return at && sscanf_s(at, "things I threw %d: with an effect part of their own %d (a particle system in it %d), with ordinary effects on them %d, the same on a thing he does not show %d", n, n + 1, n + 2,
                          n + 3, n + 4) == 5;
}

static BYTE *g_g2_recipe = nullptr, *g_g2_made[3];
static const BYTE* g_g2_at = nullptr;
static uint64_t G2Keeps(BYTE*, float, void*, void*) {
    for (BYTE*& p : g_g2_made) {
        g_p2_game = true;
        p = MakeParticlesHook(g_g2_recipe, g_g2_at);
        g_p2_game = false;
        Hold(p), P2Add(g_em, p);
    }
    return 9;
}
static void GlowPlaces(BYTE* recipe, const BYTE* at, int first) {
    static BYTE part[8][0x100];
    static BYTE* all[8][3];
    Shots& s = g_shots;
    const void *const keep_glow = s.glow[0].call_original, *const glow_fn = reinterpret_cast<const void*>(&G2Keeps);
    memcpy(&s.glow[0].call_original, &glow_fn, 8);
    g_g2_recipe = recipe, g_g2_at = at;
    auto step = [&] { g_show.event = Clock() - 1, RunShots(true, false, false), RunFx(true); };
    auto weapon = [&](int i, BYTE* owner) {
        Thing& t = g_t[first + i];
        memset(static_cast<void*>(&t), 0, sizeof(t));
        Put(t.e, 0, U(g_img + kWeaponEntity)), Put(t.e, 0x80, U(owner)), Put(part[i], 0x50, U(t.e));
        const bool told = GlowHook<0>(part[i], 2.5f, nullptr, nullptr) == 9;
        memcpy(all[i], g_g2_made, sizeof(all[i]));
        return told;
    };
    const LONG cases_full = s.full, glows = s.glows, glows_full = s.glow_full;
    const int his = g_p2_his;
    bool told = true;
    for (int i = 0; i < 6; ++i) told = weapon(i, nullptr) && told;
    told = weapon(6, g_tsam.e) && told;
    int known = 0;
    for (BYTE* p : all[6]) known += LastingOf(p) == 1;
    Check(told && !t_fx_weapon && known == 3 && s.glow_full == glows_full && s.full == cases_full,
          "glow places: six flamethrowers of others are in the world with three glows each: the three of Sam's own are still known");
    P2Start(all[6][0]), P2Start(all[0][0]);
    step(), Sleep(3), step();
    Check(E2Notes(IdOf(recipe), true) == 1 && g_p2_his == his + 1 && s.glows == glows + 1, "glow places: when Sam's burns it burns at him; one that burns on somebody else's weapon does not");
    for (Lasting& l : s.lasting)
        if (!l.state) l.state = 1;
    weapon(7, g_tsam.e);
    Check(s.glow_full == glows_full + 3 && s.full == cases_full, "glow places: when every place is taken that is counted, and not among the empty cases");
    for (Lasting& l : s.lasting)
        if (l.state == 1) l.state = 0;
    void (*const log_was)(const char*, ...) = g_log_now;
    char want[80];
    _snprintf_s(want, _TRUNCATE, "| no room %ld, for a glow %ld", s.full, s.glow_full);
    g_e2_lines = 0, g_log_now = E2Hear, LogShots(), g_log_now = log_was;
    Check(E2Said("shots") == 1 && E2Said(want) == 1, "glow places: the log tells the two apart");
    P2Fade(g_em, all[6][0]), memset(all[6][0] + 0x170, 0, 8);
    int held = 0;
    for (int i = 0; i < 8; ++i) {
        for (BYTE* p : all[i]) XRelease(p);
        E2Destroy(g_t[first + i].e);
    }
    step(), step();
    for (int i = 0; i < 8; ++i)
        for (BYTE* p : all[i]) held += Rd<int>(p, 8) != 1 || LastingOf(p) == 1;
    Check(held == 0, "glow places: when the weapons are gone every glow is given back, each once");
    memcpy(&s.glow[0].call_original, &keep_glow, 8);
}

static void ThrownPartsRehearsal() {
    static BYTE recipe[3][0x140], how[0x100], scene[8], table[0x60];
    static ThrownFx cloud, smoke, cloud2, others, late, broken;
    static BYTE* parts[9][2];
    const int one = 1;
    for (int i = 0; i < 3; ++i) memset(recipe[i], 0, sizeof(recipe[i])), Put(recipe[i], 0, U(g_img + kMoveEffectType)), memcpy(recipe[i] + 8, &one, 4), Put(recipe[i], 0x10, 0x7F2A0000u + i), Put(recipe[i], 0x18, 0x7F2A);
    const Id cloud_id = IdOf(recipe[0]), smoke_id = IdOf(recipe[1]);
    auto* const keep_sam = g_echo.sam_entity;
    BYTE *const keep_scene = Global(kScene), *const keep_manager = Global(kParticleManager);
    const void *const keep_make = g_fx.make.call_original, *const keep_launch = g_thrown.launch.call_original;
    const void *const make_fn = reinterpret_cast<const void*>(&P2Make), *const launch_fn = reinterpret_cast<const void*>(&TLaunch), *const scene_fn = reinterpret_cast<const void*>(&P2Scene);
    const uint64_t keep_children = Rd<uint64_t>(g_tsam.e, 0x88), keep_parent = Rd<uint64_t>(g_tsam.e, 0x80);
    const Show keep_show = g_show;
    const int keep_tn = g_tn;
    const auto keep_frames = *g_my_framed;
    const auto keep_bits = g_echo.s.bits0;
    StandIn(kAddParticles, reinterpret_cast<const void*>(&P2Add)), StandIn(kStartParticles, reinterpret_cast<const void*>(&P2Start));
    StandIn(kPlaceParticles, reinterpret_cast<const void*>(&P2Place)), StandIn(kFadeParticles, reinterpret_cast<const void*>(&P2Fade));
    StandIn(kRelease, reinterpret_cast<const void*>(&XRelease)), StandIn(kSetWeak, reinterpret_cast<const void*>(&TWeak));
    memcpy(&g_fx.make.call_original, &make_fn, 8), memcpy(&g_thrown.launch.call_original, &launch_fn, 8);
    Put(scene, 0, U(table)), Put(table, 0x50, U(scene_fn)), SetGlobal(kScene, scene), SetGlobal(kParticleManager, g_em);
    g_echo.sam_entity = g_tsam.e, Put(g_tsam.e, 0x88, 0), Put(g_tsam.e, 0x80, 0);
    g_show = Show{}, g_show.mode = kPartner, g_show.push[0] = 2;
    g_echo.s.bits0 &= ~kStandBits;
    ForgetFx(), RunShots(false, true, true), ForgetFollowed();
    *g_my_framed = 0;
    g_p2_made = g_p2_his = g_p2_faded = 0;
    Check(g_tn + 9 <= static_cast<int>(ARRAYSIZE(g_t)), "thrown part: the pretend game has room for nine more things");
    const double sx = Rd<double>(g_tsam.e, 0xE8), sy = Rd<double>(g_tsam.e, 0xF0), sz = Rd<double>(g_tsam.e, 0xF8);
    int thing_no = 0;
    auto launch = [&](const void* by, double x) {
        Thing* t = &g_t[g_tn++];
        memset(static_cast<void*>(t), 0, sizeof(*t));
        Put(t->e, 0, U(g_img + kThrownVtable)), TPlace(t->e, x, sy, sz + 1, 0);
        Put(t->e, 0xA8, U(parts[thing_no++]));
        g_t_launched = t->e, Put(how, 0x20, U(by));
        g_t_wrong += LaunchHook(how) != t->e;
        return t;
    };
    auto add = [&](Thing* t, ThrownFx* c, BYTE* of, bool flying, bool after_blast) {
        c->recipe[0] = of, TfStart(c, t->e, 1, flying, after_blast);
        const int n = Rd<int>(t->e, 0xA0), more = n + 1;
        Put(Rd<BYTE*>(t->e, 0xA8), n * 8, U(c->comp)), memcpy(t->e + 0xA0, &more, 4);
    };
    ThrownFx* live[4] = {};
    auto tick = [&](bool shown) {
        for (ThrownFx* c : live)
            if (c) TfUpdate(c);
        Sleep(4);
        RecordItems(g_tsam.e, nullptr, Clock());
        g_show.event = Clock() - 1;
        RunShots(shown, false, false), RunFx(shown);
    };
    const LONG faults = g_shots.dead + g_fx.dead + g_thrown.dead + g_effects.thrown_dead;
    int threw_first[5] = {};
    const bool threw_said = E2Thrown(threw_first);

    Thing* const bomb = launch(g_tsam.e, sx + 1);
    add(bomb, &cloud, recipe[0], false, true), live[0] = &cloud;
    Put(bomb->e, 0x98, 0x8000003);
    BYTE* const mist = cloud.system[0];
    const bool started_by_the_game = P2Lives(mist) && !mist[0x245] && Rd<int>(mist, 8) == 2;
    tick(true), tick(true);
    Check(started_by_the_game && mist[0x245] == 1 && IsMyThrown(bomb->e) && LastingOf(mist) == 1 && E2Notes(cloud_id, false) == 0 && g_p2_his == 0,
          "thrown part: a cloud that is only for the blast is known while the thing flies, and nothing of it shows at him");
    memset(mist + 0x170, 0, 8);
    Put(bomb->e, 0x558, 1);
    tick(true);
    const bool noted_at_blast = E2Notes(cloud_id, true) == 1;
    Sleep(3), tick(true);
    Check(noted_at_blast && !mist[0x245] && P2Lives(mist), "thrown part: the cloud after the blast is noted for him when it begins, by its recipe's id");
    const BYTE* const his_cloud = g_p2_last_his;
    Check(g_p2_his == 1 && his_cloud && Rd<BYTE*>(his_cloud, 0x298) == recipe[0] && fabs(Rd<double>(his_cloud, 0x20) - (sx + 1 + 2)) < 1e-6 && P2Lives(his_cloud),
          "thrown part: and the same cloud runs at him, at the thing's place");
    const int known = g_effects.thrown_fx;
    NoteThrownParts(bomb->e), NoteThrownParts(bomb->e);
    int places = 0;
    for (const Lasting& l : g_shots.lasting) places += l.state == 2 && l.p == mist;
    Check(known == 1 && g_effects.thrown_fx == 1 && places == 1, "thrown part: looked at twice in one step, a system is still known once");
    tick(false);
    const bool went = g_p2_faded == 1 && E2Notes(cloud_id, true) == 1;
    tick(true), Sleep(3), tick(true);
    Check(went && g_p2_his == 2, "thrown part: while he is not shown his cloud dies out, and it comes back with him for as long as mine runs");
    g_echo.s.bits0 |= kStandBits;
    tick(true);
    const bool held = g_p2_faded == 2;
    g_echo.s.bits0 &= ~kStandBits;
    tick(true), Sleep(3), tick(true);
    Check(held && g_p2_his == 3, "thrown part: the same while my game stands still");
    TfEnd(&cloud), live[0] = nullptr;
    tick(true), Sleep(3), tick(true);
    Check(g_p2_faded == 3 && E2Notes(cloud_id, true) == 0 && E2Notes(cloud_id, false) == 1, "thrown part: when mine is told to stop, his dies out");
    E2Destroy(bomb->e);
    tick(true);
    Check(LastingOf(mist) == 0 && !IsMyThrown(bomb->e) && Rd<int>(mist, 8) == 2, "thrown part: when the thing is gone its systems are given back, each once");

    Thing* const rocket = launch(g_tsam.e, sx + 1.5);
    add(rocket, &smoke, recipe[1], true, false), add(rocket, &cloud2, recipe[0], false, true), live[0] = &smoke, live[1] = &cloud2;
    Put(rocket->e, 0x98, 0x8000003);
    const int his_before = g_p2_his, faded_before = g_p2_faded;
    tick(true), Sleep(3), tick(true);
    const bool smokes = E2Notes(smoke_id, true) == 1 && E2Notes(cloud_id, true) == 0 && g_p2_his == his_before + 1 && g_p2_last_his && Rd<BYTE*>(g_p2_last_his, 0x298) == recipe[1];
    Check(smokes, "thrown part: the smoke of a flying thing is noted and runs at him");
    TPlace(rocket->e, sx + 6.5, sy, sz + 1, 0), memcpy(smoke.system[0] + 0x20, rocket->e + 0xE8, 0x40);
    const BYTE* const his_smoke = g_p2_last_his;
    Sleep(40), tick(true), Sleep(40), tick(true);
    Check(his_smoke && fabs(Rd<double>(his_smoke, 0x20) - (sx + 6.5 + 2)) < 1e-6, "thrown part: wherever the game has mine, his is there too");
    memset(cloud2.system[0] + 0x170, 0, 8), Put(rocket->e, 0x558, 1);
    tick(true), Sleep(3), tick(true);
    Check(E2Notes(smoke_id, true) == 0 && E2Notes(cloud_id, true) == 1 && g_p2_faded == faded_before + 1 && g_p2_his == his_before + 2 && g_p2_last_his && Rd<BYTE*>(g_p2_last_his, 0x298) == recipe[0],
          "thrown part: at the blast his smoke dies out and his cloud begins");
    TfEnd(&smoke), TfEnd(&cloud2), live[0] = live[1] = nullptr, E2Destroy(rocket->e);
    tick(true), tick(true);

    Thing* const enemys = launch(g_t[39].e, sx + 1);
    add(enemys, &others, recipe[1], true, false), live[0] = &others;
    Put(enemys->e, 0x98, 0x8000003);
    const int his_then = g_p2_his;
    tick(true), Sleep(3), tick(true);
    Check(!IsMyThrown(enemys->e) && LastingOf(others.system[0]) == 0 && E2Notes(smoke_id, true) == 0 && g_p2_his == his_then, "thrown part: what somebody else throws is not followed and shows nothing at him");
    TfEnd(&others), live[0] = nullptr;

    Thing* const waiting = launch(g_tsam.e, sx + 1);
    add(waiting, &late, recipe[1], true, false), live[0] = &late;
    Put(waiting->e, 0x98, 0x8000003);
    for (Lasting& l : g_shots.lasting)
        if (!l.state) l.state = 1;
    const LONG full_before = g_shots.full;
    tick(true), tick(true);
    const bool waits = g_effects.thrown_waits >= 2 && LastingOf(late.system[0]) == -1 && E2Notes(smoke_id, true) == 0 && g_shots.full == full_before;
    for (Lasting& l : g_shots.lasting)
        if (l.state == 1) l.state = 0;
    tick(true);
    Check(waits && LastingOf(late.system[0]) == 1 && E2Notes(smoke_id, true) == 1, "thrown part: without a free place it waits and is counted, and it is noted as soon as there is one");
    TfEnd(&late), live[0] = nullptr, E2Destroy(waiting->e);
    tick(true), tick(true);

    Thing* const dud = launch(g_tsam.e, sx + 1);
    add(dud, &late, recipe[1], true, false);
    const int knew = g_effects.thrown_fx;
    TfEnd(&late), E2Destroy(dud->e);
    tick(true), tick(true);
    Check(g_effects.thrown_fx == knew && !IsMyThrown(dud->e) && E2Notes(smoke_id, true) == 0, "thrown part: a thing that is gone before the first look leaves nothing behind");

    Thing* const odd = launch(g_tsam.e, sx + 1);
    add(odd, &broken, recipe[1], true, false);
    Put(odd->e, 0x98, 0x8000003), Put(broken.comp, 0x58, 0x10);
    const auto frames = *g_my_framed;
    tick(true);
    const bool off = g_effects.thrown_dead == 1 && *g_my_framed == frames + 1 && IsMyThrown(odd->e);
    tick(true);
    Check(off && *g_my_framed == frames + 2 && !g_items.effects_dead && !g_shots.dead && !g_fx.dead, "thrown part: a fault switches only this off; my things are recorded and his are played as before");
    g_effects.thrown_dead = 0, Put(broken.comp, 0x58, U(broken.system));
    TfEnd(&broken), E2Destroy(odd->e), E2Destroy(enemys->e);
    tick(true);
    Check(g_shots.dead + g_fx.dead + g_thrown.dead + g_effects.thrown_dead == faults && g_t_wrong == 0, "thrown part: nothing else had a fault");

    {
        Thing* const strange = launch(g_tsam.e, sx + 1);
        add(strange, &broken, recipe[1], true, false);
        Put(strange->e, 0x98, 0x8000003);
        alignas(16) static BYTE no_system[0x400], no_recipe[0x40];
        memset(no_system, 0, sizeof(no_system)), memset(no_recipe, 0, sizeof(no_recipe));
        Put(no_recipe, 0, U(g_img + kEffectType)), Put(no_system, 0x298, U(no_recipe));
        BYTE* const real = broken.system[0];
        const int knew_before = g_effects.thrown_fx;
        broken.system[0] = no_system;
        tick(true), tick(true);
        const bool untouched = g_effects.thrown_fx == knew_before && Rd<int>(no_system, 8) == 0 && LastingOf(no_system) == 0 && !g_effects.thrown_dead && g_effects.thrown_odd == 2;
        broken.system[0] = real;
        tick(true);
        Check(untouched && g_effects.thrown_fx == knew_before + 1, "thrown part: something in the part's list that is no particle system is not touched");
        TfEnd(&broken), E2Destroy(strange->e);
        tick(true), tick(true);
    }

    Thing* const unfollowed = launch(g_tsam.e, sx + 1);
    add(unfollowed, &late, recipe[1], true, false);
    Put(unfollowed->e, 0x98, 0x8000003);
    const int noted_before = g_effects.thrown_fx;
    g_shots.dead = 1;
    tick(true), tick(true);
    const bool none = g_effects.thrown_fx == noted_before && Rd<int>(late.system[0], 8) == 2;
    g_shots.dead = 0;
    tick(true);
    Check(none && g_effects.thrown_fx == noted_before + 1 && Rd<int>(late.system[0], 8) >= 3, "thrown part: while the glows are off after a fault none is noted and held; when they are on it is");
    TfEnd(&late), E2Destroy(unfollowed->e);
    tick(true), tick(true);

    {
        int now_threw[5] = {}, then_threw[5] = {};
        const bool says = threw_said && E2Thrown(now_threw);
        const bool earlier = says && now_threw[1] - threw_first[1] >= 3 && now_threw[2] - threw_first[2] >= 3 && now_threw[2] <= now_threw[1] && now_threw[0] - threw_first[0] >= now_threw[1] - threw_first[1] &&
                             now_threw[3] == threw_first[3] && now_threw[4] == threw_first[4];
        Thing* const missile = launch(g_tsam.e, sx + 1);
        alignas(16) static BYTE flame[0x80];
        memset(flame, 0, sizeof(flame)), Put(flame, 0, U(g_img + kEffectVtable));
        Put(Rd<BYTE*>(missile->e, 0xA8), 0, U(flame)), memcpy(missile->e + 0xA0, &one, 4);
        Put(missile->e, 0x98, 0x8000003);
        tick(true), tick(true);
        const bool this_one = E2Thrown(then_threw) && then_threw[0] == now_threw[0] + 1 && then_threw[1] == now_threw[1] && then_threw[2] == now_threw[2] && then_threw[3] == now_threw[3] &&
                              then_threw[4] == now_threw[4] + 1;
        if (!earlier || !this_one)
            printf("  thrown part 8: said %d %d | first %d %d %d %d %d | before the missile %d %d %d %d %d | after it %d %d %d %d %d\n", threw_said, says, threw_first[0], threw_first[1], threw_first[2], threw_first[3],
                   threw_first[4], now_threw[0], now_threw[1], now_threw[2], now_threw[3], now_threw[4], then_threw[0], then_threw[1], then_threw[2], then_threw[3], then_threw[4]),
                fflush(stdout);
        Check(earlier && this_one, "thrown part: the log says what the things he threw carried: such a part, a particle system in it, or ordinary effects instead; each thing once");
        E2Destroy(missile->e);
        tick(true), tick(true);
    }

    alignas(16) static BYTE flame_at[0x40];
    memcpy(flame_at, g_tsam.e + 0xE8, 0x40);
    GlowPlaces(recipe[2], flame_at, keep_tn);

    ForgetFx(), RunShots(false, true, true), ForgetFollowed();
    int held_now = 0;
    for (const Lasting& l : g_shots.lasting) held_now += l.state != 0;
    Check(held_now == 0 && g_fx.running == 0, "thrown part: when the world goes nothing is held any more");
    TidyIds(true);
    memset(static_cast<void*>(g_fx.maker), 0, sizeof(g_fx.maker));
    StandIn(kAddParticles, reinterpret_cast<const void*>(&FAdd)), StandIn(kStartParticles, reinterpret_cast<const void*>(&FStart));
    StandIn(kPlaceParticles, reinterpret_cast<const void*>(&FPlace)), StandIn(kFadeParticles, reinterpret_cast<const void*>(&FFade));
    memcpy(&g_fx.make.call_original, &keep_make, 8), memcpy(&g_thrown.launch.call_original, &keep_launch, 8);
    SetGlobal(kScene, keep_scene), SetGlobal(kParticleManager, keep_manager);
    g_echo.sam_entity = keep_sam, Put(g_tsam.e, 0x88, keep_children), Put(g_tsam.e, 0x80, keep_parent);
    g_show = keep_show, g_tn = keep_tn, g_echo.s.bits0 = keep_bits, g_x[0] = 0, *g_my_framed = keep_frames;
}

enum : BYTE { kD2Start = 1, kD2Stop, kD2End };
struct Drawn2 {
    alignas(16) BYTE comp[0x200], drawn[0x280];
    BYTE todo[8];
    int todos;
    bool used;
};
static Drawn2 g_d2[32];
static int g_d2_made = 0, g_d2_stops = 0, g_d2_starts = 0, g_d2_ends = 0;
static Drawn2* D2Of(const BYTE* comp) {
    for (Drawn2& d : g_d2)
        if (d.used && d.comp == comp) return &d;
    return nullptr;
}
static BYTE* D2System(const BYTE* comp) {
    Drawn2* const d = comp ? D2Of(comp) : nullptr;
    return d ? Rd<BYTE*>(d->drawn, 0x1D8) : nullptr;
}
static void D2Queue(const BYTE* comp, BYTE what) {
    if (Drawn2* const d = D2Of(comp); d && d->todos < 8) d->todo[d->todos++] = what;
}
static void D2Particles(Drawn2& d) {
    if (BYTE* const particles = Rd<BYTE*>(Rd<BYTE*>(d.comp, 0x30), 0xA8)) {
        g_p2_game = true;
        BYTE* const p = MakeParticlesHook(particles, d.drawn + 0x40);
        g_p2_game = false;
        Hold(p), Put(d.drawn, 0x1D8, U(p)), P2Add(g_em, p);
        p[0x244] = 0, p[0x245] = 1;
    }
    d.todo[d.todos++] = kD2Start;
}
static BYTE* D2Make(BYTE* e, BYTE* res) {
    Drawn2& d = g_d2[g_d2_made % 32];
    memset(static_cast<void*>(&d), 0, sizeof(d));
    d.used = true;
    BYTE* const c = d.comp;
    const float one = 1.0f;
    ENew(c, 0xAB);
    Put(c, 0, U(g_img + kEffectVtable)), Put(c, 0x10, 0xD200 + g_d2_made++), Put(c, 0x30, U(res)), Put(c, 0x48, U(e)), Put(c, 0x40, U(d.drawn));
    memcpy(c + 0x52, res + 0x60, 16), c[0x50] = res[0x7C] || res[0x7D];
    for (int i = 0; i < 4; ++i) memcpy(c + 0x140 + i * 4, &one, 4);
    memcpy(c + 0x1A0, &one, 4), memcpy(c + 0x1A4, &one, 4);
    Put(d.drawn, 0x20, U(c));
    D2Particles(d);
    if (e == g_techo.e) ECount(c, 1);
    const int n = Rd<int>(e, 0xA0), more = n + 1;
    Put(Rd<BYTE*>(e, 0xA8), n * 8, U(c)), memcpy(e + 0xA0, &more, 4);
    return c;
}
static void D2Frame() {
    for (Drawn2& d : g_d2) {
        if (!d.used) continue;
        BYTE* p = Rd<BYTE*>(d.drawn, 0x1D8);
        for (int i = 0; i < d.todos; ++i) {
            if (d.todo[i] == kD2Start && p) P2Start(p);
            if (d.todo[i] == kD2Stop && p) p[0x245] = 1;
            if (d.todo[i] == kD2End && p) P2Fade(g_em, p), XRelease(p), Put(d.drawn, 0x1D8, 0), p = nullptr;
        }
        d.todos = 0;
        if (!p) continue;
        if (d.comp[0x1AA])
            for (int i = 0; i < 4; ++i) {
                const float v = Rd<float>(d.comp, 0x140 + (i < 3 ? 2 - i : 3) * 4) * 255.0f;
                p[0x310 + i] = v >= 0 && v < 255 ? static_cast<BYTE>(v) : 255;
            }
        if (d.comp[0x1AB]) memcpy(p + 0x3B0, d.comp + 0x1A0, 4);
        if (d.comp[0x1AC]) memcpy(p + 0x2AC, d.comp + 0x1A4, 4);
    }
}
static void D2Stop(BYTE* comp) { ++g_d2_stops, D2Queue(comp, kD2Stop); }
static void D2Start(BYTE* comp) { ++g_d2_starts, D2Queue(comp, kD2Start); }
static void D2End(BYTE* slots, uint8_t slot, uint8_t now) {
    if (slot || now || Rd<int>(slots, 8) != 1) ++g_t_wrong;
    BYTE* const c = Rd<BYTE**>(slots, 0x10)[0];
    c[0x50] = 1, ++g_d2_ends, D2Queue(c, kD2End);
}
static Effect* E2Entry(const BYTE* my_comp) {
    for (Effect& e : g_effects.effect)
        if (e.used && e.source == my_comp) return &e;
    return nullptr;
}
static BYTE* E2His(const BYTE* my_comp) {
    Effect* const e = E2Entry(my_comp);
    return e ? e->his : nullptr;
}

static void EmittingRehearsal() {
    alignas(16) static BYTE res[2][0x180], particles[2][0x140], list[2][0x100], scene[8], table[0x60];
    const int none = 0, one = 1;
    for (int i = 0; i < 2; ++i) {
        memset(res[i], 0, sizeof(res[i])), memset(particles[i], 0, sizeof(particles[i]));
        Put(res[i], 0, U(g_img + kEffectType)), memcpy(res[i] + 8, &one, 4), Put(res[i], 0x10, 0xE2F00 + i), Put(res[i], 0x18, 0x5EC2);
        Put(particles[i], 0, U(g_img + kMoveEffectType)), memcpy(particles[i] + 8, &one, 4), Put(particles[i], 0x10, 0xE2A00 + i), Put(particles[i], 0x18, 0x5EC2);
        Put(res[i], 0xA8, U(particles[i]));
    }
    res[0][0x7C] = 1;
    BYTE *const keep_body = g_body.entity, *const keep_mark = g_body.weak.target, *const keep_scene = Global(kScene), *const keep_manager = Global(kParticleManager);
    const void *const keep_make = g_fx.make.call_original, *const make_fn = reinterpret_cast<const void*>(&P2Make), *const scene_fn = reinterpret_cast<const void*>(&P2Scene);
    const uint64_t keep_lists[4] = {Rd<uint64_t>(g_tsam.e, 0xA0), Rd<uint64_t>(g_tsam.e, 0xA8), Rd<uint64_t>(g_techo.e, 0xA0), Rd<uint64_t>(g_techo.e, 0xA8)};
    StandIn(kMakeEffect, reinterpret_cast<const void*>(&D2Make)), StandIn(kEndEffects, reinterpret_cast<const void*>(&D2End)), StandIn(kMoveEffect, reinterpret_cast<const void*>(&EMove));
    StandIn(kStopEmitting, reinterpret_cast<const void*>(&D2Stop)), StandIn(kStartEmitting, reinterpret_cast<const void*>(&D2Start));
    StandIn(kRemovePart, reinterpret_cast<const void*>(&LRemove)), StandIn(kRelease, reinterpret_cast<const void*>(&XRelease));
    memcpy(&g_fx.make.call_original, &make_fn, 8);
    Put(scene, 0, U(table)), Put(table, 0x50, U(scene_fn)), SetGlobal(kScene, scene), SetGlobal(kParticleManager, g_em);
    memcpy(g_tsam.e + 0xA0, &none, 4), Put(g_tsam.e, 0xA8, U(list[0])), memcpy(g_techo.e + 0xA0, &none, 4), Put(g_techo.e, 0xA8, U(list[1]));
    g_body.entity = g_techo.e, g_body.weak.target = g_techo.e + 0x20;
    ForgetEffects();
    memset(static_cast<void*>(g_d2), 0, sizeof(g_d2)), g_d2_made = g_d2_stops = g_d2_starts = g_d2_ends = 0;
    static Frame f;
    f.items = 0;
    const LONG64 s = g_echo.freq, t0 = 2000 * s;
    auto record = [&](double at) { f.qpc = t0 + static_cast<LONG64>(at * static_cast<double>(s)), RecordEffects(g_tsam.e, &f); };
    const bool in[kPieces] = {};
    auto play = [&](double at) { PlayEffects(t0 + static_cast<LONG64>(at * static_cast<double>(s)), in); };
    auto emits = [](const BYTE* comp) { const BYTE* const p = D2System(comp); return p && p[0x244] && !p[0x245]; };
    const LONG faults = g_items.effects_dead + g_effects.emit_dead;

    BYTE* const swing = D2Make(g_tsam.e, res[0]);
    record(0);
    play(0.02);
    D2Frame(), record(0.05);
    play(0.06), D2Frame();
    BYTE* const his_swing = E2His(swing);
    Check(his_swing && g_d2_stops == 0 && emits(his_swing) && emits(swing), "emitting: an effect that is made but not started yet is not taken for one that was told to stop");
    D2Queue(swing, kD2Stop), D2Frame();
    record(1.0), record(1.05);
    play(0.9);
    const bool not_before = g_d2_stops == 0;
    play(1.02), D2Frame();
    Check(not_before && g_d2_stops == 1 && his_swing && !emits(his_swing) && EOnHim(res[0]) == 1 && g_d2_ends == 0,
          "emitting: one that ends by itself and is told to stop emitting stops at him at that moment, and dies out by itself like mine");
    play(1.5), play(2.0);
    Check(g_d2_stops == 1 && g_d2_starts == 0, "emitting: he is told once");
    LRemove(g_tsam.e, swing, 0);
    record(3.0), play(3.05);
    Check(g_d2_ends == 1, "emitting: when my part is gone his is ended as before");

    BYTE* const glow = D2Make(g_tsam.e, res[1]);
    D2Frame(), record(10), play(10.02), D2Frame();
    BYTE* const his_glow = E2His(glow);
    D2Queue(glow, kD2Stop), D2Frame(), record(11), play(11.02), D2Frame();
    const bool stopped = g_d2_stops == 2 && his_glow && !emits(his_glow);
    D2Queue(glow, kD2Start), D2Frame(), record(12), play(12.02), D2Frame();
    Check(stopped && g_d2_starts == 1 && emits(his_glow), "emitting: one that lasts stops at him with mine, and emits again when mine is started again");
    D2Queue(glow, kD2Stop), D2Queue(glow, kD2Start), D2Frame(), record(12.5), play(12.52);
    Check(g_d2_stops == 2 && g_d2_starts == 1, "emitting: off and on again between two looks: he is told nothing");

    D2Queue(glow, kD2Stop), D2Frame(), record(13), play(13.02), D2Frame();
    const bool again = g_d2_stops == 3;
    EClear(), EffectsAgain(kSam);
    record(13.5), play(13.52), D2Frame();
    BYTE* const his_glow2 = E2His(glow);
    Check(again && his_glow2 && his_glow2 != his_glow && g_d2_stops == 4 && !emits(his_glow2), "emitting: a new body's copy of an effect that is stopped on me is stopped as well");

    BYTE* const blink = D2Make(g_tsam.e, res[1]);
    D2Frame(), D2Queue(blink, kD2Stop), D2Frame();
    record(15), play(15.02), D2Frame();
    Check(E2His(blink) && g_d2_stops == 5 && !emits(E2His(blink)), "emitting: one that was started and stopped before my first look is made at him and stopped at once");

    BYTE* const charge = D2Make(g_tsam.e, res[0]);
    D2Frame(), record(20), play(20.02), D2Frame();
    const int ends_before = g_d2_ends, stops_before = g_d2_stops, starts_before = g_d2_starts;
    const bool charging = E2His(charge) && emits(E2His(charge));
    D2Queue(charge, kD2End), D2Frame();
    record(21), record(21.05), play(21.06), D2Frame();
    Check(charging && g_d2_stops == stops_before + 1 && !emits(E2His(charge)) && g_d2_ends == ends_before && g_effects.ended_early == 1,
          "emitting: one whose particles the game has taken away stops emitting at him at that moment, not when its part leaves");
    play(21.5);
    Check(g_d2_stops == stops_before + 1 && g_d2_ends == ends_before, "emitting: and he is told once");
    D2Particles(*D2Of(charge)), D2Frame();
    record(22), play(22.02), D2Frame();
    Check(g_d2_starts == starts_before + 1 && emits(E2His(charge)) && g_effects.ended_early == 1, "emitting: when the game gives mine new particles, his emits again");
    LRemove(g_tsam.e, charge, 0);
    record(23), play(23.05);
    Check(g_d2_ends == ends_before + 1, "emitting: and when my part leaves his is ended as ever");

    BYTE *const tar = D2Make(g_tsam.e, res[0]), *const burst = D2Make(g_tsam.e, res[0]);
    D2Frame(), record(23.5), play(23.52), D2Frame(), record(27.9), play(27.92);
    const bool both_run = E2His(tar) && E2His(burst) && EOnHim(res[0]) == 2;
    if (both_run) LRemove(g_techo.e, E2His(tar), 0), LRemove(g_techo.e, E2His(burst), 0);
    record(28), play(28.02);
    const bool gone = !E2His(tar) && !E2His(burst);
    LRemove(g_tsam.e, burst, 0), record(28.2), play(28.3);
    const bool waits = EOnHim(res[0]) == 0;
    record(28.6), play(28.62), D2Frame(), record(28.7), play(28.72), D2Frame();
    Check(both_run && gone && waits && EOnHim(res[0]) == 1 && E2His(tar) && emits(E2His(tar)), "effects: one that went away on him while mine runs on (he was out of sight) is made again, one that is over on me too is not");
    D2Queue(tar, kD2Stop), D2Frame(), record(28.75), play(28.77), D2Frame();
    if (E2His(tar)) LRemove(g_techo.e, E2His(tar), 0);
    record(28.8), play(28.82), record(29.4), play(29.42);
    Check(EOnHim(res[0]) == 0, "effects: one that emits no more on me is not made again");
    LRemove(g_tsam.e, tar, 0), record(29.5), play(29.52);

    static Effect bad;
    const Effect* const sent = E2Entry(glow);
    if (sent) memcpy(static_cast<void*>(&bad), sent, sizeof(Effect)), bad.place[static_cast<unsigned>(bad.places - 1) % kEffectPlaces].off = 2;
    Check(sent && GoodEffect(*sent) && sent->place[static_cast<unsigned>(sent->places - 1) % kEffectPlaces].off == 1 && !GoodEffect(bad), "emitting: the other PC's word for it is 0 or 1, anything else is refused");

    BYTE* const odd = D2Make(g_tsam.e, res[1]);
    D2Frame(), Put(D2Of(odd)->drawn, 0x1D8, 0x10);
    record(30), record(30.1);
    Check(g_effects.emit_dead == 1 && !g_items.effects_dead && E2Entry(odd) && !E2Entry(odd)->stop && !E2Entry(odd)->fade && sent && sent->place[static_cast<unsigned>(sent->places - 1) % kEffectPlaces].off == 1, "emitting: a fault while reading an effect's particles switches only that off; the effect itself is still copied");
    g_effects.emit_dead = 0, Put(D2Of(odd)->drawn, 0x1D8, 0);
    Check(g_items.effects_dead + g_effects.emit_dead == faults && g_t_wrong == 0, "emitting: nothing else had a fault");

    {
        BYTE* const surge = D2Make(g_tsam.e, res[1]);
        D2Frame(), record(40), play(40.02), D2Frame();
        BYTE* const his_surge = E2His(surge);
        const BYTE *const his_p = D2System(his_surge), *const my_p = D2System(surge);
        Check(his_surge && his_p && my_p && !his_surge[0x1AA] && !his_surge[0x1AB] && !his_surge[0x1AC] && Rd<float>(his_surge, 0x1A0) == 1.0f && Rd<float>(his_p, 0x3B0) == 0,
              "programs: an effect on which no program set anything is left as the game made it");
        const float big = 3.0f, slow = 0.25f, red[4] = {1, 0.5f, 0, 0.75f}, broken = nanf("");
        const int programmed = g_effects.programmed;
        memcpy(surge + 0x1A0, &big, 4), surge[0x1AB] = 1;
        D2Frame(), record(41), play(41.02), D2Frame();
        Check(his_p && my_p && Rd<float>(my_p, 0x3B0) == 3.0f && Rd<float>(his_p, 0x3B0) == 3.0f && !his_surge[0x1AA] && !his_surge[0x1AC] && g_effects.programmed == programmed + 1,
              "programs: a size a program sets on mine is on his particles a step later, and nothing else of his is touched");
        memcpy(surge + 0x140, red, 16), surge[0x1AA] = 1, memcpy(surge + 0x1A4, &slow, 4), surge[0x1AC] = 1;
        D2Frame(), record(42), play(42.02), D2Frame();
        Check(his_p && my_p && Rd<uint32_t>(my_p, 0x310) && !memcmp(his_p + 0x310, my_p + 0x310, 4) && Rd<float>(his_p, 0x2AC) == 0.25f && g_effects.programmed == programmed + 1,
              "programs: its colour and its emit rate too");
        EClear(), EffectsAgain(kSam);
        record(42.5), play(42.52), play(42.54), D2Frame();
        BYTE* const his_again = E2His(surge);
        const BYTE* const p_again = D2System(his_again);
        Check(his_again && his_again != his_surge && p_again && my_p && Rd<float>(p_again, 0x3B0) == 3.0f && Rd<float>(p_again, 0x2AC) == 0.25f && !memcmp(p_again + 0x310, my_p + 0x310, 4),
              "programs: a new body's copy has them from its first frame");
        memcpy(surge + 0x1A0, &broken, 4);
        record(43), play(43.02);
        const Effect* const told = E2Entry(surge);
        static Effect odd_rate, odd_switch;
        if (told) memcpy(static_cast<void*>(&odd_rate), told, sizeof(Effect)), memcpy(static_cast<void*>(&odd_switch), told, sizeof(Effect)), odd_rate.rate = broken, odd_switch.set[1] = 2;
        Check(told && told->size == 3.0f && GoodEffect(*told) && g_effects.odd_numbers == 1, "programs: a size that is no number is not passed on (counted): the other PC keeps the last one and still takes the effect");
        Check(told && !GoodEffect(odd_rate) && !GoodEffect(odd_switch), "programs: what the other PC sends has to be numbers, and its switches 0 or 1");
        memcpy(surge + 0x1A0, &big, 4);

        alignas(16) static BYTE drawn_only[0x180], with_programs[0x180];
        memset(drawn_only, 0, sizeof(drawn_only)), memset(with_programs, 0, sizeof(with_programs));
        Put(drawn_only, 0, U(g_img + kEffectType)), memcpy(drawn_only + 8, &one, 4), Put(drawn_only, 0x10, 0xE2F10), Put(drawn_only, 0x18, 0x5EC2);
        Put(drawn_only, 0x150, U(list[0])), Put(drawn_only, 0x140, U(list[0]));
        Put(with_programs, 0, U(g_img + kEffectType)), memcpy(with_programs + 8, &one, 4), Put(with_programs, 0x10, 0xE2F11), Put(with_programs, 0x18, 0x5EC2);
        Put(with_programs, 0xA8, U(particles[1])), Put(with_programs, 0x148, U(list[0])), Put(with_programs, 0x150, U(list[0]));
        const LONG written = g_events_written;
        g_event_count = 0;
        auto said = [&](const char* a, const char* b) {
            int n = 0;
            for (LONG i = written; i < g_events_written; ++i) n += strstr(g_events[i % kEvents], a) && strstr(g_events[i % kEvents], b);
            return n;
        };
        const int skips = g_effects.skips;
        BYTE* const ghost = D2Make(g_tsam.e, drawn_only);
        D2Frame(), record(50), record(50.1), play(50.12);
        char kind[24];
        _snprintf_s(kind, _TRUNCATE, "effects: %08X on my", _byteswap_ulong(0xE2F10u));
        Check(!E2Entry(ghost) && g_effects.skips == skips + 1 && said(kind, "body is not copied: it has no particles, light or ripples, but an effect graph, a start program") == 1,
              "programs: an effect that only a program draws is not copied, and the log says so once for its kind, with what its recipe has");
        BYTE* const both = D2Make(g_tsam.e, with_programs);
        D2Frame(), record(51), play(51.02), D2Frame();
        _snprintf_s(kind, _TRUNCATE, "effects: first %08X", _byteswap_ulong(0xE2F11u));
        Check(E2His(both) && D2System(E2His(both)) && !Rd<void*>(Rd<BYTE*>(E2His(both), 0x30), 0x150) && said(kind, "on his body (cleaned, it had: an end program, an effect graph)") == 1,
              "programs: one with particles and programs is copied without the programs, and the log's first line of its kind says which it had");
        LRemove(g_tsam.e, ghost, 0), LRemove(g_tsam.e, both, 0), LRemove(g_tsam.e, surge, 0);
        record(52), play(52.02);
    }

    {
        static Effect noted[kEffects];
        memset(static_cast<void*>(noted), 0, sizeof(noted));
        Effect* const my = g_my_effect;
        const bool was_apart = g_apart, was_two = g_two_pcs;
        memcpy(g_tsam.e + 0xA0, &none, 4);
        g_my_effect = noted, g_apart = true, g_two_pcs = true;
        const int no_room = g_effects.no_room;
        BYTE* shot = nullptr;
        for (int i = 0; i < 200; ++i) {
            if (shot) LRemove(g_tsam.e, shot, 0);
            shot = D2Make(g_tsam.e, res[0]);
            record(100 + i * 0.04);
        }
        Check(g_effects.no_room == no_room, "places: 25 short effects a second for 8 s with two PCs: every one finds a place");
        LRemove(g_tsam.e, shot, 0);
        auto full = [&](double ended_ago, bool two_pcs) {
            const double now = 200;
            for (Effect& o : noted) o = {}, o.used = true, o.start = t0 + static_cast<LONG64>((now - ended_ago - 1) * static_cast<double>(s)), o.stop = t0 + static_cast<LONG64>((now - ended_ago) * static_cast<double>(s));
            g_apart = true, g_two_pcs = two_pcs;
            const int before = g_effects.no_room;
            BYTE* const one_more = D2Make(g_tsam.e, res[0]);
            record(now);
            LRemove(g_tsam.e, one_more, 0);
            return g_effects.no_room == before;
        };
        const bool tail_kept = !full(2.0, true), freed = full(3.0, true), one_pc_keeps = !full(3.0, false), one_pc_frees = full(7.0, false);
        Check(tail_kept && freed, "places: with two PCs a place is not taken back while his copy may still die out (2 s), and is after 2.5 s");
        Check(one_pc_keeps && one_pc_frees, "places: in the one-PC test, where the copy shows up to 3 s later, it stays 6 s as before");
        {
            memset(static_cast<void*>(noted), 0, sizeof(noted));
            g_two_pcs = true;
            BYTE* const old_one = D2Make(g_tsam.e, res[1]);
            const float quarter = 0.25f;
            memcpy(old_one + 0x1A0, &quarter, 4), old_one[0x1AB] = 1;
            D2Frame(), record(300), D2Frame(), record(300.1);
            Effect* const row = &noted[0];
            const bool was_noted = row->used && row->source == old_one && row->had_particles && row->was_on && row->set[1] == 1 && row->size == 0.25f && row->places >= 1 && !row->stop;
            LRemove(g_tsam.e, old_one, 0);
            ForgetMyEffects();
            BYTE* const new_one = D2Make(g_tsam.e, res[0]);
            record(310);
            Check(was_noted && row->used && row->source == new_one && !row->set[0] && !row->set[1] && !row->set[2] && row->places == 1 && !row->place[0].off && !row->was_on,
                  "places: a place given back at a cutscene and taken again starts empty: nothing of the effect before it goes to him with the new one");
            LRemove(g_tsam.e, new_one, 0);
            memset(static_cast<void*>(noted), 0, sizeof(noted));
            BYTE* const ended = D2Make(g_tsam.e, res[0]);
            D2Frame(), record(320), LRemove(g_tsam.e, ended, 0), record(320.1);
            const bool end_noted = noted[0].used && noted[0].stop != 0;
            ForgetMyEffects();
            BYTE* const next_one = D2Make(g_tsam.e, res[0]);
            D2Frame(), record(330), record(330.04), record(330.08);
            int rows = 0;
            for (Effect& o : noted) rows += o.used && o.source == next_one;
            Check(end_noted && rows == 1, "places: and it is found there again in every later frame, in one place and not in a new one each frame");
            LRemove(g_tsam.e, next_one, 0);
        }
        g_my_effect = my, g_apart = was_apart, g_two_pcs = was_two;
    }

    EClear(), memcpy(g_tsam.e + 0xA0, &none, 4);
    ForgetEffects(), TidyIds(true);
    memset(static_cast<void*>(g_fx.maker), 0, sizeof(g_fx.maker));
    StandIn(kMakeEffect, reinterpret_cast<const void*>(&ScMake)), StandIn(kEndEffects, reinterpret_cast<const void*>(&EEnd)), StandIn(kMoveEffect, reinterpret_cast<const void*>(&ScMove));
    memcpy(&g_fx.make.call_original, &keep_make, 8), SetGlobal(kScene, keep_scene), SetGlobal(kParticleManager, keep_manager);
    memcpy(g_tsam.e + 0xA0, &keep_lists[0], 8), Put(g_tsam.e, 0xA8, keep_lists[1]), memcpy(g_techo.e + 0xA0, &keep_lists[2], 8), Put(g_techo.e, 0xA8, keep_lists[3]);
    g_body.entity = keep_body, g_body.weak.target = keep_mark, g_x[0] = 0;
}

static void ShadesRehearsal() {
    static Thing thing[3];
    static Looks keep_looks;
    static Frame f;
    const uint32_t kinds[3] = {kItemVtables[1], kItemVtables[2], kItemVtables[0]};
    const int slot[3] = {5, 6, 7}, one = 1;
    Piece keep_piece[3];
    memcpy(static_cast<void*>(&keep_looks), &g_my_looks, sizeof(Looks));
    StandIn(kFindComponent, reinterpret_cast<const void*>(&TFind));
    ForgetMyLooks();
    for (Shade& s : g_my_looks.shade) s = {};
    f = {}, f.items = 3;
    for (int i = 0; i < 3; ++i) {
        Thing& t = thing[i];
        memset(static_cast<void*>(&t), 0, sizeof(t));
        Put(t.e, 0, U(g_img + kinds[i])), Put(t.store, 0x58, U(t.look)), memcpy(t.store + 0x50, &one, 4), Put(t.e, 0x2B8, U(t.store));
        Put(t.look, 8, 0x32D5AE44), t.look[0x1C] = 1;
        keep_piece[i] = g_my_piece[slot[i]];
        g_my_piece[slot[i]] = {}, g_my_piece[slot[i]].used = true, g_my_piece[slot[i]].id = 70 + i, g_my_piece[slot[i]].source = t.e;
        f.item[i].slot = slot[i], f.item[i].id = 70 + i;
    }
    auto noted = [&](int i) {
        for (const Shade& s : g_my_looks.shade)
            if (s.used && s.slot == slot[i] && s.id == 70 + i) return s.value[0];
        return -1.0f;
    };
    auto set = [&](float v) {
        for (Thing& t : thing) memcpy(t.look + 0xC, &v, 4);
    };
    const LONG faults = g_items.effects_dead + g_items.marks_dead;
    int seen[3] = {};
    for (int step = 0; step < 16; ++step) {
        const float v = static_cast<float>(step + 1) / 16;
        set(v), RecordLooks(g_tsam.e, &f);
        for (int i = 0; i < 3; ++i) seen[i] += noted(i) == v;
    }
    Check(seen[0] == 16, "shades: a weapon's shader number that the game writes anew in every frame is read in every step");
    Check(seen[1] == 16, "shades: the same on equipment that is no weapon (a barrel goes on cooling after it is put away)");
    Check(seen[2] >= 2 && seen[2] <= 3, "shades: a thing that is neither still has its turn every 8th step");
    set(0);
    do RecordLooks(g_tsam.e, &f);
    while ((g_my_looks.step + slot[0]) % 8);
    bool flash = false;
    for (int step = 0; step < 3; ++step) set(1), RecordLooks(g_tsam.e, &f), flash = flash || noted(0) == 1;
    set(0), RecordLooks(g_tsam.e, &f);
    Check(flash && noted(0) == 0, "shades: a flash of three frames between two turns is seen, and its end too");
    const LONG64 hash = g_my_looks.hash[slot[0] + 1];
    RecordLooks(g_tsam.e, &f), RecordLooks(g_tsam.e, &f);
    Check(g_my_looks.hash[slot[0] + 1] == hash && noted(0) == 0 && g_items.effects_dead + g_items.marks_dead == faults, "shades: while nothing changes nothing is noted anew, and nothing had a fault");
    for (int i = 0; i < 3; ++i) g_my_piece[slot[i]] = keep_piece[i];
    memcpy(static_cast<void*>(&g_my_looks), &keep_looks, sizeof(Looks));
}

static void CrossRehearsal() {
    struct Side {
        TableSet set;
        Tables tables;
        Courier courier;
    };
    static Side me, him;
    auto get = [](size_t n) { return VirtualAlloc(nullptr, n, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE); };
    for (Side* s : {&me, &him}) {
        s->set = {static_cast<Steps*>(get(sizeof(Steps))),   static_cast<SoundNote*>(get(sizeof(SoundNote) * kNotes)), static_cast<Effect*>(get(sizeof(Effect) * kEffects)),
                  static_cast<FxNote*>(get(sizeof(FxNote) * kFx)), static_cast<Piece*>(get(sizeof(Piece) * kPieces)),   static_cast<Lights*>(get(sizeof(Lights))),
                  static_cast<Looks*>(get(sizeof(Looks))),   static_cast<Curtain*>(get(sizeof(Curtain) * kCurtains)),  static_cast<Shell*>(get(sizeof(Shell) * kShells)),
                  static_cast<Filings*>(get(sizeof(Filings)))};
        SetTables(&s->tables, s->set);
    }
    ForgetTables(&me.tables, false), ForgetTables(&him.tables, true);
    LONG64 now = 5 * g_echo.freq;
    auto cross = [&] {
        bool good = true;
        static BYTE d[1200];
        for (int round = 0; round < 6; ++round) {
            now += g_echo.freq / 60;
            SendTables(&me.tables, &me.courier);
            for (Side* from : {&me, &him})
                for (int k = 0; k < 8; ++k) {
                    const int n = PutParcels(&from->courier, now, g_echo.freq / 8, d, sizeof(d));
                    if (n < 14) break;
                    good = GetParcels(from == &me ? &him.courier : &me.courier, d, n) == n && good;
                    if (n == 14) break;
                }
            while (const Parcel* p = NextParcel(&him.courier)) good = TakeParcel(&him.tables, p->data, p->bytes, 0) && good, Opened(&him.courier);
        }
        return good;
    };
    Effect &mine = me.set.effects[3], &his = him.set.effects[3];
    const float red[4] = {1, 0.5f, 0, 0.75f};
    mine.used = true, mine.source = reinterpret_cast<BYTE*>(&mine), mine.id[0] = 5, mine.recipe = {0x100000E2F00ull, 0x5EC2}, mine.slot = kSam, mine.start = now;
    mine.places = 2, mine.place[0].at = now, mine.place[1].at = now + g_echo.freq / 30, mine.place[1].off = 1;
    memcpy(mine.tint, red, 16), mine.size = 3, mine.rate = 0.25f, mine.set[0] = mine.set[1] = mine.set[2] = 1;
    const bool sent = cross();
    Check(sent && his.used && his.places == 2 && !his.place[0].off && his.place[1].off == 1 && !his.his_off, "over the line: 'told to stop emitting' arrives with the point of the path it belongs to");
    Check(sent && his.used && !memcmp(his.tint, red, 16) && his.size == 3 && his.rate == 0.25f && his.set[0] == 1 && his.set[1] == 1 && his.set[2] == 1, "over the line: what a program set on an effect arrives");
    mine.place[1].off = 0, mine.size = 2;
    const bool again = cross();
    Check(again && his.places == 2 && !his.place[1].off && his.size == 2 && his.rate == 0.25f, "over the line: and so does every change of them");
    const LONG refused = him.tables.refused;
    mine.set[2] = 2, mine.rate = 9;
    cross();
    Check(him.tables.refused > refused && !his.used && !his.his, "over the line: nonsense about them is refused: that effect is not shown at him (so my side never passes on what is no number)");
    for (Side* s : {&me, &him})
        for (void* at : {static_cast<void*>(s->set.steps), static_cast<void*>(s->set.sounds), static_cast<void*>(s->set.effects), static_cast<void*>(s->set.moves), static_cast<void*>(s->set.pieces),
                         static_cast<void*>(s->set.lamps), static_cast<void*>(s->set.looks), static_cast<void*>(s->set.curtains), static_cast<void*>(s->set.shells), static_cast<void*>(s->set.filed)})
            VirtualFree(at, 0, MEM_RELEASE);
}

static void ParticleKindsRehearsal() {
    alignas(16) static BYTE recipe[30][0x20];
    alignas(16) BYTE near_me[0x40] = {}, near_him[0x40] = {};
    static Fx::Maker keep[kMakers];
    memcpy(static_cast<void*>(keep), g_fx.maker, sizeof(keep)), memset(static_cast<void*>(g_fx.maker), 0, sizeof(g_fx.maker));
    auto* const keep_sam = g_echo.sam_entity;
    BYTE* const keep_body = g_body.entity;
    double keep_at[3];
    memcpy(keep_at, g_show.at, 24);
    g_echo.sam_entity = g_tsam.e, g_body.entity = g_techo.e;
    memcpy(near_me, g_tsam.e + 0xE8, 24);
    for (int i = 0; i < 3; ++i) g_show.at[i] = Rd<double>(g_tsam.e, 0xE8 + i * 8) + (i ? 0 : 50);
    memcpy(near_him, g_show.at, 24);
    for (int i = 0; i < 30; ++i) memset(recipe[i], 0, sizeof(recipe[i])), Put(recipe[i], 0x10, _byteswap_ulong(0xAB000001u + static_cast<uint32_t>(i)));
    for (int twice = 0; twice < 2; ++twice)
        for (int i = 0; i < 30; ++i) NoteMaker(0x123450, recipe[i], near_me);
    static char line[1024];
    int in_line = 0;
    const int kinds = MissingOnHim(line, sizeof(line));
    for (int i = 0; i < 30; ++i) {
        char kind[16];
        _snprintf_s(kind, _TRUNCATE, " %08X ", 0xAB000001u + static_cast<uint32_t>(i));
        in_line += strstr(line, kind) != nullptr;
    }
    void (*const log_was)(const char*, ...) = g_log_now;
    g_e2_lines = 0, g_log_now = E2Hear;
    TellMissingOnHim();
    int each = 0;
    for (int i = 0; i < 30; ++i) {
        char kind[64];
        _snprintf_s(kind, _TRUNCATE, "effects: particles %08X only on me so far (x2, made by the call at 123450)", 0xAB000001u + static_cast<uint32_t>(i));
        each += E2Said(kind) == 1;
    }
    Check(kinds == 30 && in_line == 24 && g_e2_lines == 30 && each == 30, "particle kinds: the one line names 24 of 30 kinds; each kind is also said once on a line of its own");
    TellMissingOnHim();
    NoteMaker(0x123450, recipe[7], near_me), TellMissingOnHim();
    Check(g_e2_lines == 30, "particle kinds: and not again while nothing is new");
    NoteMaker(0x123450, recipe[7], near_him);
    TellMissingOnHim(), TellMissingOnHim();
    Check(g_e2_lines == 31 && E2Said("effects: particles AB000008 show on him too now") == 1, "particle kinds: one that shows on him after all is taken back, once");
    g_log_now = nullptr, TellMissingOnHim();
    g_log_now = log_was;
    memcpy(static_cast<void*>(g_fx.maker), keep, sizeof(keep));
    g_echo.sam_entity = keep_sam, g_body.entity = keep_body, memcpy(g_show.at, keep_at, 24);
}

static void EffectsLogRehearsal() {
    void (*const log_was)(const char*, ...) = g_log_now;
    Effects& g = g_effects;
    const int keep[10] = {g.stopped, g.started, g.ended_early, g.programmed, g.odd_numbers, g.skips, g.more_skipped, g.thrown_fx, g.thrown_waits, g.thrown_odd};
    const LONG keep_dead[2] = {g.emit_dead, g.thrown_dead};
    const int keep_placed[2] = {g.placed, g.placed_blind};
    g.placed = 12, g.placed_blind = 3;
    g_effects.stopped = 5, g_effects.started = 2, g_effects.ended_early = 1, g_effects.programmed = 3, g_effects.odd_numbers = 4, g_effects.skips = 6, g_effects.more_skipped = 0;
    g_effects.thrown_fx = 7, g_effects.thrown_waits = 8, g_effects.thrown_odd = 11, g_effects.emit_dead = 0, g_effects.thrown_dead = 0;
    g_e2_lines = 0, g_log_now = E2Hear, LogMoreEffects();
    const bool plain = g_e2_lines == 1 && strlen(g_e2_said[0]) < 1000 &&
                       E2Said("effects, more: made again after he was out of sight 1 | told to stop emitting 5, to emit again 2, mine whose particles the game took away 1 | a program set colour, size or rate on 3 of mine (no number in 4 steps) | "
                              "kinds only a program draws, not copied 6 | particles of thrown things: followed 7, steps without a place 8, looks at something that is no particle system 11") == 1;
    const bool world = g_e2_lines == 1 && E2Said(" | placed in the world 12 times by where he stood at that moment, 3 times by where he is shown (his pose of that moment was not there)") == 1;
    g_effects.emit_dead = 1, g_effects.thrown_dead = 1, g_effects.more_skipped = 9;
    g_e2_lines = 0, LogMoreEffects();
    const bool faults = g_e2_lines == 1 && E2Said("took away 1 (OFF AFTER A FAULT) | ") == 1 && E2Said("not copied 6 (and more) | ") == 1 && E2Said("no particle system 11 (OFF AFTER A FAULT)") == 1;
    g_log_now = nullptr, LogMoreEffects();
    g_log_now = log_was;
    g.stopped = keep[0], g.started = keep[1], g.ended_early = keep[2], g.programmed = keep[3], g.odd_numbers = keep[4], g.skips = keep[5], g.more_skipped = keep[6], g.thrown_fx = keep[7], g.thrown_waits = keep[8], g.thrown_odd = keep[9];
    g.emit_dead = keep_dead[0], g.thrown_dead = keep_dead[1], g.placed = keep_placed[0], g.placed_blind = keep_placed[1];
    Check(plain && faults, "the log: one line says what was stopped, set by a program, left out and followed, and which of it is off after a fault");
    Check(world, "the log: the same line says how often an effect's place in the world was set from where he stood at that moment, and how often from where he is shown because that pose was not there");
}

static void Effects2Rehearsal() {
    ThrownPartsRehearsal();
    EmittingRehearsal();
    ShadesRehearsal();
    CrossRehearsal();
    ParticleKindsRehearsal();
    EffectsLogRehearsal();
}
