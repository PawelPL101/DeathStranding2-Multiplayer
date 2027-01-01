#pragma once

constexpr int kVyMen = 24, kVyBits = 512;
struct VyGame {
    alignas(16) BYTE man[kVyMen][0x400], gun[kVyMen][0x400], low[kVyMen][0x600], bullet[kVyMen][0x300];
    Person people[kPeople];
    Volleys mod;
};
static VyGame g_vy_host, g_vy_guest, *g_vy;
alignas(16) static BYTE g_vy_bit[kVyBits][0x400], g_vy_recipe[4][0x180], g_vy_sound[4][0x200], g_vy_sam[2][0x400], g_vy_him[2][0x400], g_vy_scene[0x100], g_vy_audio[0x100], g_vy_inst[0x200], g_vy_manager[0x100], g_vy_model[0x400], g_vy_co[0x200];
static uint64_t g_vy_table[0x40], g_vy_box[4][8], g_vy_handle[4][2];
static int g_vy_bits, g_vy_alive, g_vy_cut, g_vy_faded, g_vy_heard, g_vy_moves, g_vy_released;
static double g_vy_heard_at[3], g_vy_first[3], g_vy_last[3];
static BYTE* g_vy_heard_what;
static LONG64 g_vy_heard_when, g_vy_made_when;
static BYTE* VyEntity(void*, const uint64_t* id) {
    for (int i = 0; i < kVyMen; ++i)
        if (Rd<uint64_t>(g_vy->man[i], 0x320) == *id) return g_vy->man[i];
    return nullptr;
}
static void* VyPart(void* parts, const void* type) {
    const int i = static_cast<int>((static_cast<BYTE*>(parts) - g_vy->man[0]) / 0x400);
    return i >= 0 && i < kVyMen && type == g_echo.base + kTypeNpcLow ? g_vy->low[i] : nullptr;
}
static BYTE* VyMake(BYTE* recipe, const BYTE* at) {
    BYTE* const p = g_vy_bit[g_vy_bits++ % kVyBits];
    memset(p, 0, 0x400), HtPut(p, 0x298, recipe), HtPut(p, 0x290, static_cast<BYTE*>(g_vy_manager)), HtPut(p, 8, 1), HtPut(p, 0x3B0, 1.0f), HtPut(p, 0x2AC, 1.0f), memcpy(p + 0x20, at, 0x40);
    ++g_vy_alive, g_vy_made_when = Clock();
    if (recipe == g_vy_recipe[0]) memcpy(g_vy_first, at, 24), memcpy(g_vy_last, at, 24);
    return p;
}
static void VyMove(BYTE* p, const BYTE* at) {
    memcpy(p + 0x20, at, 0x40), ++g_vy_moves;
    if (Rd<BYTE*>(p, 0x298) == g_vy_recipe[0]) memcpy(g_vy_last, at, 24);
}
static void VyNothing() {}
static void VyRelease(BYTE* p) { InterlockedDecrement(reinterpret_cast<volatile LONG*>(p + 8)), ++g_vy_released; }
static void VyFade(BYTE*, BYTE* p) { ++g_vy_faded, --g_vy_alive, p[0x31A] = 1; }
static void VyCut(BYTE* p, uint8_t) { ++g_vy_cut, --g_vy_alive, p[0x245] = 1; }
static BYTE* VySoundAt(BYTE* sound, const double* at) { return g_vy_heard_what = sound, memcpy(g_vy_heard_at, at, 24), g_vy_inst; }
static void VySounds(BYTE*) { ++g_vy_heard, g_vy_heard_when = Clock(); }
static void VyTrail(BYTE* bullet, uint8_t, uint8_t) {
    BYTE* const p = VyMake(g_vy_recipe[0], bullet + 0x40);
    HtPut(bullet, 0x220, p);
}
static uint64_t VyMoveFx(BYTE*, void*, void*, void*) { return 5; }
static void VyPlay(BYTE*, BYTE*) {}
static void VyWorldAt(BYTE* p, double x, double y, double z) {
    const float turn[9] = {1, 0, 0, 0, 1, 0, 0, 0, 1};
    HtPut(p, 0, x), HtPut(p, 8, y), HtPut(p, 16, z), memcpy(p + 24, turn, 36);
}

static void VolleyRehearsal(BYTE* img) {
    const struct { uint32_t at; const void* fn; } stand[] = {
        {kEntityOfId, reinterpret_cast<const void*>(&VyEntity)}, {kFindComponent, reinterpret_cast<const void*>(&VyPart)}, {kAddParticles, reinterpret_cast<const void*>(&VyNothing)},
        {kStartParticles, reinterpret_cast<const void*>(&VyNothing)}, {kPlaceParticles, reinterpret_cast<const void*>(&VyMove)}, {kFadeParticles, reinterpret_cast<const void*>(&VyFade)},
        {kCutParticles, reinterpret_cast<const void*>(&VyCut)}, {kRelease, reinterpret_cast<const void*>(&VyRelease)}, {kPassBySound, reinterpret_cast<const void*>(&VySoundAt)}, {kHandSound, reinterpret_cast<const void*>(&VyNothing)}};
    constexpr int kStands = static_cast<int>(ARRAYSIZE(stand));
    static BYTE code[kStands][14];
    for (int i = 0; i < kStands; ++i) memcpy(code[i], img + stand[i].at, 14), StandIn(stand[i].at, stand[i].fn);
    const uint32_t globals[] = {kParticleManager, kScene, kSoundSystem, kAreaCoordinator, kWeaponSettings};
    void* global_was[5];
    for (int i = 0; i < 5; ++i) global_was[i] = Global(globals[i]);
    const auto s_was = g_echo.s;
    const bool two_was = g_two_pcs, open_was = g_pair.open, stands_was = g_his_stands, calm_was = g_load.calm;
    const auto seen_was = g_pair.seen;
    const auto role_was = g_pair.wire.pair.role;
    const auto gone_was = g_pair.gone;
    const auto phase_was = g_leave.phase;
    const auto leaving_was = g_body.leaving;
    void *const model_was = g_echo.sam_model, *const sam_was = g_echo.sam_entity, *const body_was = g_body.entity;
    const Line* const line_was = g_net.play;
    const LONG net_dead = g_net.dead, elsewhere_was = g_guest_elsewhere, deaf_was = g_ears.deaf;
    const bool voices_was = g_voices.on;
    BYTE spot_was[sizeof(g_body.spot)];
    memcpy(spot_was, g_body.spot, sizeof(spot_was));
    static People people_was;
    static Lead lead_was;
    people_was = g_people, lead_was = g_lead;
    void *const make_was = g_fx.make.call_original, *const trail_was = g_hits_of.trail.call_original, *const a_was = g_fx.a.call_original, *const play_was = g_ears.play.call_original;
    g_fx.make.call_original = reinterpret_cast<void*>(&VyMake), g_hits_of.trail.call_original = reinterpret_cast<void*>(&VyTrail), g_fx.a.call_original = reinterpret_cast<void*>(&VyMoveFx), g_ears.play.call_original = reinterpret_cast<void*>(&VyPlay);

    static Line line;
    line = {}, line.state = LineState::Open, line.ready = true, g_vy_co[0xA8] = 1, g_vy_audio[0x20] = 1;
    SetGlobal(kParticleManager, g_vy_manager), SetGlobal(kScene, g_vy_scene), SetGlobal(kSoundSystem, g_vy_audio), SetGlobal(kAreaCoordinator, g_vy_co), SetGlobal(kWeaponSettings, nullptr);
    g_vy_table[0x50 / 8] = U(reinterpret_cast<const void*>(&VyNothing)), g_vy_table[0x90 / 8] = U(reinterpret_cast<const void*>(&VySounds));
    HtPut(g_vy_scene, 0, static_cast<void*>(g_vy_table)), HtPut(g_vy_inst, 0, static_cast<void*>(g_vy_table));
    static const char* const names[4] = {"sd_sfx_wpn_e_asr_fire", "sd_sfx_wp_reload_lever", "sd_sfx_wpn_e_sniper_shot", "sd_sfx_cloth_fire"};
    for (int i = 0; i < 4; ++i) {
        HtPut(g_vy_recipe[i], 0, img + kMoveEffectType), HtPut(g_vy_recipe[i], 8, 1), HtPut(g_vy_recipe[i], 0x10, 0x70113000ull + static_cast<unsigned>(i)), HtPut(g_vy_recipe[i], 0x18, 0x7011ull);
        HtPut(g_vy_sound[i], 0, img + kGraphSound), HtPut(g_vy_sound[i], 8, 1), HtPut(g_vy_sound[i], 0x10, 0x70114000ull + static_cast<unsigned>(i)), HtPut(g_vy_sound[i], 0x18, 0x7012ull);
        HtPut(g_vy_sound[i], 0xB0, names[i]), HtPut(g_vy_sound[i], 0xC0, 200.0f), HtPut(g_vy_sound[i], 0x64, 1.0f);
        g_vy_box[i][4] = U(g_vy_sound[i]), g_vy_handle[i][0] = U(g_vy_box[i]), g_vy_handle[i][1] = 1ull << 59;
    }
    const auto id_of = [](bool host, int i) { return 1ull << 56 | (host ? 100ull : 900ull) + static_cast<unsigned>(i); };
    const auto fresh = [&] {
        memset(static_cast<void*>(&g_vy_host), 0, sizeof(VyGame)), memset(static_cast<void*>(&g_vy_guest), 0, sizeof(VyGame));
        memset(static_cast<void*>(&g_lead), 0, sizeof(g_lead));
        g_lead.skewed = true;
        for (VyGame* g : {&g_vy_host, &g_vy_guest})
            for (int i = 0; i < kVyMen; ++i) {
                const bool host = g == &g_vy_host;
                VyWorldAt(g->man[i] + 0xE8, 1000 + i * 3, 50, 10), HtPut(g->man[i], 0x320, id_of(host, i));
                VyWorldAt(g->gun[i] + 0xE8, 1000.6 + i * 3, 50, 11.4), HtPut(g->gun[i], 0x80, static_cast<BYTE*>(g->man[i])), HtPut(g->gun[i], 0x320, 33ull << 56 | static_cast<unsigned>(i));
                HtPut(g->low[i], 0, img + kBanditLowVtable), HtPut(g->low[i], 0x2D8, 1);
                Person& p = g->people[host ? i : kVyMen - i];
                p.id = id_of(host, i), p.state = 2, p.spot.lo = 0x5000u + static_cast<unsigned>(i), p.spot.hi = 9, p.name = 0xAB00u + static_cast<unsigned>(i), p.kind = 0x101, p.area = 200;
                p.at[0] = 1000.0f + i * 3, p.at[1] = 50, p.at[2] = 10;
                if (!host) g_lead.led[i].id = p.id, g_lead.led[i].led = true, g_lead.led[i].lag = 0.2;
            }
        for (int i = 0; i < 2; ++i) VyWorldAt(g_vy_sam[i] + 0xE8, 1010, i ? 60 : 40, 10), VyWorldAt(g_vy_him[i] + 0xE8, 1010, i ? 40 : 60, 10);
        g_vy_alive = g_vy_cut = g_vy_faded = g_vy_heard = g_vy_moves = 0, g_vy_heard_when = g_vy_made_when = 0;
    };
    const auto on = [&](bool host) {
        VyGame& g = host ? g_vy_host : g_vy_guest;
        g_vy = &g;
        g_echo.s.bits0 = 0, g_two_pcs = true, g_pair.open = true, g_pair.seen = LineState::Open, g_pair.wire.pair.role = host ? PairRole::Host : PairRole::Join, g_pair.gone = Gone::No, g_leave.phase = LeavePhase::Idle;
        g_body.leaving = false, g_his_stands = false, g_echo.sam_model = g_vy_model, g_echo.sam_entity = g_vy_sam[host ? 0 : 1], g_body.entity = g_vy_him[host ? 0 : 1], g_net.play = &line, g_net.dead = 0, g_guest_elsewhere = 0;
        memcpy(g_body.spot, g_vy_him[host ? 0 : 1] + 0xE8, 0x40 < sizeof(g_body.spot) ? 0x40 : sizeof(g_body.spot));
        memcpy(static_cast<void*>(g_people.mine), g.people, sizeof(g.people)), memcpy(static_cast<void*>(g_people.his), host ? g_vy_guest.people : g_vy_host.people, sizeof(g.people));
        g_load.calm = false, g_ears.deaf = 0, g_voices.on = true;
        memcpy(static_cast<void*>(&g_volleys), &g.mod, sizeof(Volleys));
    };
    const auto off = [&] { memcpy(static_cast<void*>(&g_vy->mod), &g_volleys, sizeof(Volleys)); };
    static Tables out, in;
    static Courier way, back;
    bool wired = true, sound = true, blocked = false, world[2] = {true, true};
    int lose = 4;
    const auto wire = [&] {
        out = {}, in = {}, SetVolleyTableAt(&out, g_volleys.mine, &g_volleys), SetVolleyTableAt(&in, g_volleys.his, &g_volleys);
        wired = OpenTables(&out) && OpenTables(&in) && out.tables == kVolleyTable + 1 && OpenCourier(&way) && OpenCourier(&back) && wired;
        ForgetCourier(&way), ForgetCourier(&back);
    };
    bool goes_round = false;
    double worst = 0;
    const auto step = [&] {
        g_time_ahead += g_echo.freq / 60;
        const LONG64 now = Now();
        BYTE packet[4096];
        on(true);
        for (int i = 0; i < kVyMen; ++i)
            if (BYTE* const p = Rd<BYTE*>(g_vy_host.bullet[i], 0x220)) {
                HtPut(p, 0x20, Rd<double>(p, 0x20) + 5);
                if (Rd<double>(p, 0x20) >= Rd<double>(g_vy_host.bullet[i], 0x40) + 20) p[0x245] = 1, VyRelease(p), --g_vy_alive, HtPut(g_vy_host.bullet[i], 0x220, static_cast<BYTE*>(nullptr));
            }
        VolleyStep(world[0]);
        if (!blocked) SendTables(&out, &way);
        const int n = PutParcels(&way, now, g_echo.freq / 20, packet, sizeof(packet));
        off(), on(false);
        if (!blocked && PkAny() % 100 >= static_cast<unsigned>(lose * 25 / 4)) sound = GetParcels(&back, packet, n, false, true) >= 0 && sound;
        while (const Parcel* q = NextParcel(&back)) sound = TakeParcel(&in, q->data, q->bytes, 0) && sound, Opened(&back);
        const int a = PutParcels(&back, now, g_echo.freq / 20, packet, sizeof(packet));
        if (!blocked) GetParcels(&way, packet, a, true, false);
        HtPut(g_vy_sound[0], 0x74, static_cast<BYTE>(goes_round));
        const LONG64 t = Now();
        VolleyStep(world[1]), HtPut(g_vy_sound[0], 0x74, static_cast<BYTE>(0));
        const double took = static_cast<double>(Now() - t) / static_cast<double>(g_echo.freq);
        worst = took > worst ? took : worst;
        off();
    };
    const auto run = [&](int steps) { for (int i = 0; i < steps; ++i) step(); };
    const auto fire = [&](int i, int what = 7, int noise = 0, BYTE* shooter = nullptr, bool hangs = true) {
        on(true);
        VyGame& g = g_vy_host;
        if (!shooter) shooter = g.man[i];
        BYTE *const b = g.bullet[i], *const by = hangs ? g.gun[i] : g_vy_recipe[3]  ;
        alignas(16) BYTE muzzle[0x40] = {};
        VyWorldAt(muzzle, 1001 + i * 3, 50, 11.5);
        if (what & 4) {
            alignas(16) static BYTE wrapper[0x140], rep[0x40], comp[0x60], inst[0x200], thing[0x400];
            memset(thing, 0, sizeof(thing)), memcpy(thing + 0xE8, muzzle, 0x40);
            HtPut(rep, 0x20, static_cast<BYTE*>(comp)), HtPut(comp, 0x48, hangs ? by : thing), HtPut(wrapper, 8, static_cast<BYTE*>(inst)), HtPut(wrapper, 0x40, 0x31u), HtPut(inst, 0x178, static_cast<void*>(g_vy_handle[noise]));
            PlaySoundHook(wrapper, rep);
        }
        if (what & 1) {
            if (Rd<BYTE*>(b, 0x220)) --g_vy_alive;
            memcpy(b + 0x40, muzzle, 0x40), HtPut(b, 8, shooter + 0x20), HtPut(b, 0x220, static_cast<BYTE*>(nullptr)), BulletTrailHook(b, 3, 0);
        }
        if (what & 2) {
            static BYTE rep[0x200], actor[0x100], thing[0x400];
            HtPut(rep, 0x180, VyMake(g_vy_recipe[1], muzzle)), --g_vy_alive, HtPut(rep, 0x10, static_cast<BYTE*>(actor)), HtPut(actor, 0x78, hangs ? by : static_cast<BYTE*>(thing));
            MoveFxHook<0>(rep, nullptr, nullptr, nullptr);
        }
        off();
    };
    const Volleys &hh = g_vy_host.mod, &gh = g_vy_guest.mod;
    const auto no = [&](VolleyNo w) { return gh.no[static_cast<int>(w)]; };

    fresh(), wire(), lose = 0, run(3);
    const LONG64 fired = Clock() + g_echo.freq / 60;
    fire(4);
    const LONG hurts = g_hurt.written;
    const int noises = g_noticed.noises[0] + g_noticed.noises[1];
    run(8);
    const bool early = gh.lines == 0 && gh.dues == 1;
    int most_alive = 0;
    for (int i = 0; i < 60; ++i) step(), most_alive = g_vy_alive > most_alive ? g_vy_alive : most_alive;
    const double after = static_cast<double>(g_vy_heard_when - fired) / static_cast<double>(g_echo.freq);
    if (!(gh.lines == 1 && gh.flashes == 1 && gh.shots == 1)) printf("      volley: told %d flash %d sound %d nobody %d | lines %d flashes %d sounds %d silent %d, not here %d down %d elsewhere %d late %d files %d room %d, refused %ld, dead %ld %ld, dues %d\n", hh.told, hh.with_flash, hh.with_sound, hh.nobody,
                                                                       gh.lines, gh.flashes, gh.shots, gh.silent, no(VolleyNo::NotHere), no(VolleyNo::Down), no(VolleyNo::Elsewhere), no(VolleyNo::Late), no(VolleyNo::Files), no(VolleyNo::Room), gh.refused, hh.dead, gh.dead, gh.dues);
    Check(wired && hh.told == 1 && gh.lines == 1 && gh.flashes == 1 && gh.shots == 1 && g_vy_heard == 1, "volley: an enemy's shot on the host's PC is seen and heard on the guest's: one line, one flash, one sound");
    Check(early && after > 0.17 && after < 0.26, "volley: in the moment in which that enemy is shown there, not before it");
    Check(g_vy_heard_what == g_vy_sound[0] && fabs(g_vy_heard_at[0] - 1013) < 0.01 && fabs(g_vy_first[0] - 1013) < 0.01 && fabs(g_vy_first[2] - 11.5) < 0.01 && fabs(g_vy_last[0] - 1033) < 0.01, "volley: with the sound of his weapon, from his muzzle to where the bullet hit");
    Check(!g_vy_alive && g_vy_cut == 1 && g_vy_faded == 1 && most_alive == 2, "volley: the line ends at the hit and the flash dies out, nothing of it stays");
    Check(g_hurt.written == hurts && g_noticed.noises[0] + g_noticed.noises[1] == noises && !gh.told && !gh.written, "volley: what is shown there is no attack, makes no noise for enemies, and is not told back");

    fresh(), wire(), run(3);
    fire(2, 1), fire(2, 4, 1), run(40);
    const bool lever = gh.lines == 1 && !gh.shots;
    fire(3, 4), fire(3, 2), run(40);
    const bool no_bullet = gh.lines == 1 && !gh.flashes && !gh.shots && hh.alone == 2;
    fire(5, 7, 2, nullptr, false), run(40);
    Check(lever && no_bullet && gh.lines == 2 && gh.shots == 1 && gh.flashes == 1 && hh.by_place == 2 && g_vy_heard_what == g_vy_sound[2], "volley: a lever is no shot, a flash without a bullet none either; a gun that hangs on nobody is known by its place");
    fire(6, 1, 0, g_vy_sam[0]), run(40);
    Check(hh.told == 2 && gh.lines == 2, "volley: Sam's own bullet does not come this way");
    for (FxNote& n : g_fx.note) n.state = 0, n.source = nullptr;
    HtPut(g_vy_sound[0], 0x74, static_cast<BYTE>(1)), fire(7), HtPut(g_vy_sound[0], 0x74, static_cast<BYTE>(0)), run(40);
    const bool round = gh.lines == 3 && gh.shots == 1;
    goes_round = true, fire(8), run(40), goes_round = false;
    Check(round && gh.lines == 4 && gh.shots == 1 && gh.silent == 1, "volley: a sound that goes round is never told, and never begun on the other PC either: none that does not end");

    fresh(), wire(), lose = 4, run(3), worst = 0;
    int fired_shots = 0, most = 0;
    const LONG64 began = Now();
    for (int s = 0; s < 300; ++s) {
        for (int i = 0; i < 20; ++i)
            if ((s + i * 5) % 12 == 0) fire(i), ++fired_shots;
        step(), most = g_vy_alive > most ? g_vy_alive : most;
    }
    const double allowed = kVolleyRate * (static_cast<double>(Now() - began) / static_cast<double>(g_echo.freq) + 1.0 / 3) + 20;
    run(120);
    printf("      volley: 20 enemies, %d shots in 5 s: told %d, lines %d, flashes %d, sounds %d (silent %d), late %d, no room %d, lost %ld; most alive %d; the longest step there %.2f ms\n", fired_shots, hh.told, gh.lines, gh.flashes, gh.shots, gh.silent, no(VolleyNo::Late),
           no(VolleyNo::Room), hh.lost, most, worst * 1000);
    Check(sound && gh.lines > hh.told * 8 / 10 && hh.told > 350 && hh.told < allowed && hh.told + hh.held == fired_shots && gh.shots > 180 && gh.shots < 330 && most < 2 * kVolleyLines + 24 && worst < 0.004, "volley: twenty enemies who fire all the time stay within what is allowed in a second, also when packets are lost");
    Check(!g_vy_alive && !gh.dues && !hh.lost, "volley: ... and afterwards nothing of it is left");
    int held = 0;
    for (const VolleyOpen& o : hh.open) held += o.used;
    for (const Volley& e : hh.mine) held += e.key != 0;
    Check(!held, "volley: ... on the host's PC neither");

    lose = 0, fresh(), wire(), run(3);
    g_vy_guest.people[kVyMen - 4] = {}, fire(4), run(40);
    const bool not_here = !gh.lines && !g_vy_heard && no(VolleyNo::NotHere) == 1;
    HtPut(g_vy_guest.low[5], 0x2D8, 4), g_lead.led[5].led = false, fire(5), run(40);
    const bool down = !gh.lines && no(VolleyNo::Down) == 1;
    g_lead.led[6].led = false, fire(6), run(40);
    const bool stands = gh.lines == 1 && gh.not_led == 1;
    g_lead.led[7].led = false, HtPut(g_vy_guest.man[7], 0xF0, 90.0), fire(7), run(40);
    Check(not_here && down && stands && gh.lines == 1 && no(VolleyNo::Elsewhere) == 1, "volley: nobody fires who is not there, who lies there already, or who stands somewhere else there");
    fire(8), run(6), HtPut(g_vy_guest.low[8], 0x2D8, 3), run(40);
    Check(gh.lines == 1 && no(VolleyNo::Down) == 2, "volley: he dies there in the same moment: his last shot is left out");
    fire(9), run(3), g_vy_host.people[9] = {}, HtPut(g_vy_host.low[9], 0x2D8, 3), run(40);
    Check(no(VolleyNo::NotHere) + gh.lines + hh.nobody >= 3 && !g_vy_alive && !gh.dead && !hh.dead, "volley: he is gone on the host's PC before it is told: no fault");

    fresh(), wire(), run(3), blocked = true, fire(1), run(33), blocked = false, run(60);
    printf("      volley: after the stop: lines %d, heard %d, late %d, told %d, held %d, open %d\n", gh.lines, static_cast<int>(g_vy_heard), no(VolleyNo::Late), hh.told, hh.held, g_vy_alive);
    Check(!gh.lines && !g_vy_heard && no(VolleyNo::Late) == 1, "volley: after a stop of the line an old shot is not made up for");
    fire(2), run(14);
    const bool flies = g_vy_alive > 0;
    world[1] = false, run(1);
    const bool ended = !g_vy_alive || (g_vy_faded + g_vy_cut >= 2);
    fire(3), run(30), world[1] = true;
    Check(flies && ended && gh.lines == 1 && !gh.dues, "volley: his world goes away in the middle of it: what was there dies out in the same step");
    run(60), fire(4), run(4), fire(5), world[0] = false, run(1);
    held = 0;
    for (const VolleyAsk& q : hh.ask) held += q.ready != 0;
    for (const VolleyOpen& o : hh.open) held += o.used;
    for (const Volley& e : hh.mine) held += e.key != 0;
    const LONG deaf = hh.written;
    fire(5);
    Check(!held && !hh.watch && hh.written == deaf, "volley: the host's world goes away, or the other one has left: nothing is held, and nothing is noted any more");
    world[0] = true, run(3), fire(6), run(50);
    Check(gh.lines >= 2, "volley: and it goes on when they are back");

    {
        const int lines = gh.lines;
        fire(7), run(16), ForgetTables(&out, false), ForgetTables(&in, true), ForgetCourier(&way), ForgetCourier(&back), run(60);
        Check(gh.lines == lines + 1, "volley: a new meeting tells it again, and it is not shown twice");
        Volley e = {};
        for (const Volley& h : hh.mine) e = h.key ? h : e;
        fire(8), run(5);
        for (const Volley& h : hh.mine) e = h.key ? h : e;
        int passed = 0;
        const auto bad = [&](auto change) { Volley x = e; change(x), passed += GoodVolley(x); };
        bad([](Volley& x) { x.name = 0; }), bad([](Volley& x) { x.slot = 200; }), bad([](Volley& x) { x.parts = 6; }), bad([](Volley& x) { x.parts |= 8; }), bad([](Volley& x) { x.over = 2; }), bad([](Volley& x) { x.at[0] = 200000000; });
        bad([](Volley& x) { x.to[1] += 5000000; }), bad([](Volley& x) { x.flown = NAN; }), bad([](Volley& x) { x.flown = -1; }), bad([](Volley& x) { x.size = NAN; }), bad([](Volley& x) { x.rate = INFINITY; }), bad([](Volley& x) { x.line = {}; }), bad([](Volley& x) { x.sound = {}; }), bad([](Volley& x) { x.when = 0; });
        Check(GoodVolley(e) && !passed, "volley: a shot with a number that makes no sense is refused");
        run(60), on(false);
        Volley strange = e;
        strange.key = 77, strange.when = Clock(), strange.line.lo = 0xDEAD, strange.flash = {}, strange.sound = {}, strange.parts = kVolleyLine;
        g_volleys.inbox[g_volleys.waiting++] = strange, off(), run(40);
        Check(no(VolleyNo::Files) == 1 && !gh.dead, "volley: a line this PC has no file for is left out");
        on(true), HtPut(g_vy_host.bullet[1], 8, reinterpret_cast<BYTE*>(0x1234)), HtPut(g_vy_host.bullet[1], 0x220, static_cast<BYTE*>(nullptr));
        VyWorldAt(g_vy_host.bullet[1] + 0x40, 1, 2, 3), BulletTrailHook(g_vy_host.bullet[1], 3, 0);
        const bool out_now = g_volleys.dead == 0 ? false : true;
        off(), run(3);
        Check((out_now || g_hits_of.dead) && Rd<BYTE*>(g_vy_host.bullet[1], 0x220), "volley: after a fault of its own the game's bullet flies on as ever, and only this part stops");
    }

    g_hits_of.dead = 0, g_vy = nullptr;
    memset(static_cast<void*>(&g_volleys), 0, sizeof(g_volleys));
    g_fx.make.call_original = make_was, g_hits_of.trail.call_original = trail_was, g_fx.a.call_original = a_was, g_ears.play.call_original = play_was;
    g_people = people_was, g_lead = lead_was, memcpy(g_body.spot, spot_was, sizeof(spot_was));
    TidyIds(true);
    for (int i = 0; i < kStands; ++i) PutBack(img + stand[i].at, code[i], 14);
    for (int i = 0; i < 5; ++i) SetGlobal(globals[i], global_was[i]);
    g_echo.s = s_was, g_two_pcs = two_was, g_pair.open = open_was, g_pair.seen = seen_was, g_pair.wire.pair.role = role_was, g_pair.gone = gone_was, g_leave.phase = phase_was, g_body.leaving = leaving_was, g_his_stands = stands_was;
    g_echo.sam_model = static_cast<BYTE*>(model_was), g_echo.sam_entity = static_cast<BYTE*>(sam_was), g_body.entity = static_cast<BYTE*>(body_was), g_net.play = line_was ? const_cast<Line*>(line_was) : nullptr, g_net.dead = net_dead, g_guest_elsewhere = elsewhere_was;
    g_load.calm = calm_was, g_ears.deaf = deaf_was, g_voices.on = voices_was;
}
