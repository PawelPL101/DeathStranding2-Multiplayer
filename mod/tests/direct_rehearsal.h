#pragma once

static void* g_d_table[0x120 / 8];
static BYTE g_d_handle[4][0x10], g_d_box[4][0x30];
static BYTE *g_d_next = nullptr, *g_d_last = nullptr;
static double g_d_at[3];
static bool g_d_break = false;
static void DStart(BYTE* inst) { inst[0x180] |= 4, X(t_for_him ? "start-his " : "start "); }
static void DStop(BYTE* inst, int mode) { StopSoundHookA(inst, mode); }
static void DStopped(void*, int) { X("stop "); }
static void DOver(void*, void*) {}
static BYTE* DMake(BYTE* sound, const BYTE* place) {
    BYTE* const inst = g_d_next;
    if (!inst) return X("make-none "), nullptr;
    int which = 0;
    for (int i = 1; i < 4; ++i)
        if (Rd<BYTE*>(g_d_box[i], 0x20) == sound) which = i;
    const float full = 1;
    memset(inst, 0, 0x200);
    Put(inst, 0, U(g_d_table)), Put(inst, 0x178, U(g_d_handle[which])), inst[0x60] = 1, memcpy(inst + 0x124, &full, 4), memcpy(inst + 0x20, place, 24);
    memcpy(g_d_at, place, 24), g_d_last = inst;
    return X(which ? "make " : "make-WRONG "), inst;
}
static void DMove(BYTE* inst, const BYTE* place) {
    if (g_d_break) memcpy(inst, static_cast<const BYTE*>(nullptr) + 8, 8);
    memcpy(inst + 0x20, place, 24), memcpy(g_d_at, place, 24), X(inst == g_d_last ? "move " : "move-WRONG ");
}
static void DFree(BYTE* inst) {
    const int number = Rd<int>(inst, 0x134);
    const BYTE *const handle = Rd<const BYTE*>(inst, 0x178), *const held = handle ? Rd<const BYTE*>(handle, 0) : nullptr, *const sound = held ? Rd<const BYTE*>(held, 0x20) : nullptr;
    if (sound && !number ? sound[0x74] != 0 : number == 2) inst[0x180] &= 0xFB, reinterpret_cast<void (*)(BYTE*, int)>(Rd<void*>(Rd<BYTE*>(inst, 0), 0x110))(inst, 0);
    X(Global(kSoundSystem) && Global(kSoundSystem)[0x20] ? "free " : "free-LOST ");
}
static BYTE* DFrom(uint32_t back, BYTE* sound, const BYTE* place) {
    static BYTE* enter = static_cast<BYTE*>(VirtualAlloc(nullptr, 0x100, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE));
    const void* hook = reinterpret_cast<const void*>(&SoundAtHook);
    const BYTE call[] = {0xFF, 0xD0, 0x48, 0x83, 0xC4, 0x28, 0xC3};
    BYTE in[] = {0x48, 0x83, 0xEC, 0x28, 0x48, 0xB8, 0, 0, 0, 0, 0, 0, 0, 0, 0xFF, 0x25, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
    BYTE* const spot = g_img + back - 2;
    BYTE was[sizeof(call)];
    memcpy(was, spot, sizeof(was));
    memcpy(in + 6, &hook, 8), memcpy(in + 20, &spot, 8), memcpy(enter, in, sizeof(in)), PutBack(spot, call, sizeof(call));
    BYTE* const got = reinterpret_cast<BYTE* (*)(BYTE*, const BYTE*)>(enter)(sound, place);
    PutBack(spot, was, sizeof(was));
    return got;
}

static void* DFollowInit(BYTE* comp, void*, void*, void*) {
    BYTE* const made = DMake(Rd<BYTE*>(Rd<BYTE*>(comp, 0x30), 0x20), Rd<BYTE*>(comp, 0x48) + 0xE8);
    Put(comp, 0x50, U(made));
    DStart(made);
    return nullptr;
}
static int g_d_longest = 0, g_d_said = 0;
static void DLong(const char* fmt, ...) {
    va_list a;
    va_start(a, fmt);
    const int n = _vscprintf(fmt, a);
    va_end(a);
    if (n > g_d_longest) g_d_longest = n;
    ++g_d_said;
}
static void DirectRehearsal() {
    Direct& d = g_direct;
    Voices& v = g_voices;
    static BYTE system[0x40], comp[2][0x100], wrap[0x110], rep[0x40], spart[0x60], kept[4][0x5800], code[2][14], piece_was[sizeof(Piece)];
    static BYTE mine[4][0x200], his[8][0x200], old_inst[0x200];
    Thing *const tgun = &g_t[68], *const tother = &g_t[69], *const tshell = &g_t[70], *const tcopy = &g_t[71];
    BYTE *const gun = tgun->e, *const other = tother->e, *const shell = tshell->e, *const copy = tcopy->e;
    Thing* const things[4] = {tgun, tother, tshell, tcopy};
    for (int i = 0; i < 4; ++i) memcpy(kept[i], things[i]->e, sizeof(kept[i])), memset(things[i]->e, 0, 0x1000), things[i]->weak = nullptr;
    memcpy(code[0], g_img + kMoveSound, 14), memcpy(code[1], g_img + kFreeSoundAt, 14);
    StandIn(kMoveSound, reinterpret_cast<const void*>(&DMove)), StandIn(kFreeSoundAt, reinterpret_cast<const void*>(&DFree));
    auto put = [](Detour& to, const void* f) { memcpy(&to.call_original, &f, 8); };
    const void *keep_make = d.make.call_original, *keep_stop = g_ears.stop_a.call_original, *keep_over = g_ears.over.call_original, *keep_play = g_ears.play.call_original;
    put(d.make, reinterpret_cast<const void*>(&DMake)), put(g_ears.stop_a, reinterpret_cast<const void*>(&DStopped)), put(g_ears.over, reinterpret_cast<const void*>(&DOver));
    put(g_ears.play, reinterpret_cast<const void*>(&SOriginal));
    Put(g_d_table, 0x90, U(reinterpret_cast<const void*>(&DStart))), Put(g_d_table, 0x110, U(reinterpret_cast<const void*>(&DStop)));
    system[0x20] = 1, SetGlobal(kSoundSystem, system);
    Put(comp[0], 0x40, 1), Put(comp[1], 0x40, 1), Put(g_tsam.e, 0x2008, U(comp[0])), Put(g_techo.e, 0x2008, U(comp[1]));
    static const char n_flame[] = "sd_sfx_test_flame_lp", n_rod[] = "sd_sfx_mule_rod_throw_fly_lp", n_beep[] = "sd_hud_test_beep", n_step[] = "sd_sfx_test_step";
    Put(Res(10), 0xB0, U(n_flame)), Put(Res(11), 0xB0, U(n_rod)), Put(Res(12), 0xB0, U(n_beep)), Put(Res(1), 0xB0, U(n_step));
    for (int i = 1; i < 4; ++i) Put(g_d_handle[i], 0, U(g_d_box[i])), Put(g_d_handle[i], 8, 1ull << 59), Put(g_d_box[i], 0x20, U(Res(9 + i)));
    TPlace(g_tsam.e, 500, 50, 10, 0), TPlace(gun, 500.4, 50.2, 11.1, 0), TPlace(other, 500.4, 50.2, 11.1, 0), TPlace(shell, 503, 50, 10.5, 0);
    for (BYTE* e : {gun, other, shell, copy}) Put(e, 0, U(g_img + 0x3200000));
    Put(gun, 0x80, U(g_tsam.e));
    const float straight[9] = {1, 0, 0, 0, 1, 0, 0, 0, 1};
    memcpy(g_body.spot + 24, straight, 36);
    auto* const sam_was = g_echo.sam_entity;
    g_echo.sam_entity = g_tsam.e, g_ears.deaf = 0, g_show = Show{};
    g_show.at[0] = 498.5, g_show.at[1] = 50, g_show.at[2] = 10;
    const bool ready = g_body.entity == g_techo.e && HisSounds() == comp[1] && !v.dead && !v.rec_dead;
    if (!ready) printf("      direct: the pretend world is not as the checks need it\n");
    auto tick = [&] { DirectSounds(g_tsam.e); };
    auto play = [&] { g_show.event = Clock(), PlaySounds(g_tsam.e); };
    auto loops = [&] {
        int c = 0;
        for (const SoundNote& n : v.note) c += n.state == 2 && n.sent.loop;
        return c;
    };
    auto running = [&](const void* inst) -> SoundNote* {
        for (SoundNote& n : v.note)
            if (n.state == 2 && n.sent.loop && n.inst == inst && !n.sent.stop) return &n;
        return nullptr;
    };
    auto entries = [&] {
        int c = 0;
        for (const DirectLoop& l : d.mine) c += l.state == 2;
        return c;
    };
    auto near_to = [](const double* a, double x, double y, double z) { return fabs(a[0] - x) < 1e-3 && fabs(a[1] - y) < 1e-3 && fabs(a[2] - z) < 1e-3; };
    auto loud = [](const BYTE* inst) { return Rd<float>(inst, 0x124); };
    g_x[0] = 0;

    const LONG seen0 = d.seen;
    g_d_next = mine[0];
    BYTE* const got = DFrom(0x201139C, Res(10), gun + 0xE8);
    tick();
    Check(ready && d.on && got == mine[0] && d.seen == seen0 + 1 && entries() == 1 && !loops() && !(mine[0][0x180] & 4),
          "direct: the running sound my flamethrower makes at its own place (AC6F80 called at 2011397 with [part+50]+E8, when the weapon is set up, NOT started) is kept in mind, and he is told nothing yet");
    const int told0 = d.told;
    DStart(mine[0]);
    tick();
    SoundNote* const told = running(mine[0]);
    const float* const told_at = told ? reinterpret_cast<const float*>(told->sent.joint + 16 + 48) : nullptr;
    Check(told && loops() == 1 && told->sent.made == 1 && !told->sent.who && !told->sent.thing && told->sent.sound == IdOf(Res(10)) && fabsf(told_at[0] - 0.4f) < 1e-3f &&
              fabsf(told_at[1] - 0.2f) < 1e-3f && fabsf(told_at[2] - 1.1f) < 1e-3f && !Addresses(&told->sent, sizeof(told->sent)),
          "direct: in the step in which it sounds (instance +180, mask 4) he is told a lasting sound at my gun's place seen from me, marked 'made at a place', with no address in it");
    tick(), tick();
    Check(loops() == 1 && d.told == told0 + 1, "direct: and only once while it runs");
    mine[0][0x180] &= 0xFB;
    DStop(mine[0], 0);
    const bool at_once = told && told->sent.stop != 0;
    tick();
    const bool still_known = entries() == 1 && !running(mine[0]);
    DStart(mine[0]), tick();
    Check(at_once && still_known && running(mine[0]) && loops() == 2,
          "direct: stopped through the instance's own stop (+110, a function the mod listens to) its end is told at that moment; fired again, he is told again");
    SoundNote* const first = running(mine[0]);
    mine[0][0x180] &= 0xFB, DStop(mine[0], 0), DStart(mine[0]);
    tick();
    SoundNote* const second = running(mine[0]);
    Check(first && first->sent.stop && second && second != first, "direct: stopped and fired again inside one step: the old note is over and a new one is told, he is not left silent while my flame burns");
    const bool had = running(mine[0]) != nullptr;
    SoundOverHook(nullptr, mine[0]);
    tick();
    const bool gone = !entries() && !running(mine[0]);
    mine[0][0x180] |= 4, tick();
    Check(had && gone && !running(mine[0]) && !entries(),
          "direct: when the game gives the instance back (AC71C0 -> 269A460, 'sound over') nothing of it is kept: the next sound in that memory is not taken for my gun's");
    {
        const int before = loops();
        g_d_next = mine[0], DFrom(0x201139C, Res(10), gun + 0xE8), DStart(mine[0]), mine[0][0x180] &= 0xFB, DStop(mine[0], 0);
        tick();
        const bool nothing = loops() == before && entries() == 1;
        g_d_next = mine[1], DFrom(0x1FFECB9, Res(10), gun + 0xE8), DStart(mine[1]), tick();
        const bool one = running(mine[1]) != nullptr;
        const LONG again0 = d.again;
        g_d_next = mine[1], DFrom(0x20203DB, Res(10), other + 0xE8), DStart(mine[1]), tick();
        Check(nothing && one && !running(mine[1]) && entries() == 2 && d.again == again0 + 1,
              "direct: the same address handed out again by AC6F80, now for somebody else's gun: the old sound is over for him, and the new one is not told");
        SoundOverHook(nullptr, mine[0]), SoundOverHook(nullptr, mine[1]), tick();
    }
    {
        const bool clean = !entries();
        Put(other, 0x80, U(g_techo.e));
        g_d_next = mine[1], DFrom(0x2001C2C, Res(10), other + 0xE8), DStart(mine[1]), tick(), tick();
        const bool not_his = entries() == 1 && !running(mine[1]);
        Put(other, 0x80, 0), SoundOverHook(nullptr, mine[1]), tick();
        g_d_next = mine[2], DFrom(0x20142C3, Res(10), gun + 0xE8), DStart(mine[2]), tick();
        const bool ran = running(mine[2]) != nullptr && tgun->weak != nullptr;
        if (tgun->weak) tgun->weak->target = nullptr, tgun->weak = nullptr;
        tick();
        Check(clean && not_his && ran && !running(mine[2]) && !entries(),
              "direct: the gun of his copy makes the same call and nothing is told; my gun destroyed while its sound runs: the note ends and its place in the table is free");
    }
    DWORD old_protect;
    static BYTE* const pages = static_cast<BYTE*>(VirtualAlloc(nullptr, 0x2000, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
    VirtualProtect(pages, 0x1000, PAGE_NOACCESS, &old_protect);
    BYTE* const on_stack = pages + 0x1010;
    {
        PutD(on_stack, 0, 500), PutD(on_stack, 8, 50), PutD(on_stack, 16, 10);
        const int before = entries();
        const LONG elsewhere0 = d.elsewhere;
        static BYTE no_mover[0x600];
        Put(no_mover, 0, U(g_img + 0x3200000)), Put(no_mover, 0x48, U(gun)), Put(no_mover, 0x428, U(gun));
        g_d_next = mine[3];
        BYTE* const from_mover = DFrom(0x1F9FF40, Res(10), no_mover + 0x448);
        DStart(mine[3]), tick();
        const bool counted = from_mover == mine[3] && d.other[0] == 1 && strstr(d.other_name[0], "sd_sfx_test_flame") && entries() == before && !running(mine[3]);
        g_d_next = mine[3];
        const bool mods_own = SoundAtHook(Res(10), on_stack) == mine[3] && d.elsewhere == elsewhere0 + 1 && entries() == before;
        Check(counted && mods_own && !d.dead,
              "direct: at the missile mover's call (1F9FF3B) something that is no missile mover is not kept, only counted with the sound's name for the log; a call from anywhere else: nothing behind the place is read, no fault");
        const bool ms_on_was = d.missile_on;
        const LONG ms_fault0 = d.missile_fault;
        g_d_next = mine[3];
        const bool ms_unreadable = DFrom(0x1F9FF40, Res(10), on_stack) == mine[3] && !d.missile_on && d.missile_fault == ms_fault0 + 1 && d.other[0] == 2 && entries() == before;
        g_d_next = mine[3];
        const bool ms_off_now = DFrom(0x1F9FF40, Res(10), on_stack) == mine[3] && d.missile_fault == ms_fault0 + 1 && d.other[0] == 3;
        Check(ms_on_was && ms_unreadable && ms_off_now && !d.dead,
              "missile: a place at the missile mover's call with nothing readable before it: no fault reaches the game, only this call is switched off and counted from then on; every other sound made at a place stays on");
        d.missile_on = ms_on_was, d.missile_fault = ms_fault0, g_x[0] = 0;
    }
    {
        const int kept_back0 = d.kept_back, before = loops();
        g_d_next = mine[3], DFrom(0x2013D9B, Res(12), gun + 0xE8), DStart(mine[3]), tick(), tick(), tick();
        const bool silent = loops() == before && d.kept_back == kept_back0 + 1 && entries() == 1;
        SoundOverHook(nullptr, mine[3]), tick();
        for (DirectLoop& l : d.mine)
            if (!l.state) l.state = 2, l.over = 0, l.inst = old_inst, l.owner.target = nullptr;
        const LONG full0 = d.full;
        g_d_next = mine[3];
        const bool refused = DFrom(0x201139C, Res(10), gun + 0xE8) == mine[3] && d.full == full0 + 1;
        tick();
        Check(silent && refused && !entries() && !d.dead, "direct: a sound that is for my ears only by its name is never told; with the table full one more is counted, and the game still gets its instance");
    }
    {
        g_d_next = mine[0], DFrom(0x1FF6F60, Res(10), gun + 0xE8), DStart(mine[0]), tick();
        const bool ran = running(mine[0]) != nullptr;
        DirectSounds(nullptr);
        const bool ended = !running(mine[0]) && entries() == 1;
        tick();
        Check(ran && ended && running(mine[0]), "direct: no Sam or a played scene: what was told ends; afterwards it still runs, and he is told again");
    }
    {
        const LONG kept0 = v.kept;
        WeakPtr* const watch = tgun->weak;
        BYTE* const target_was = watch ? watch->target : nullptr;
        if (watch) watch->target = pages + 0x820;
        tick();
        const bool off = watch && d.dead == 1 && !running(mine[0]);
        if (watch) watch->target = target_was;
        Put(spart, 0x48, U(g_tsam.e)), Put(rep, 0x20, U(spart)), memset(wrap, 0, sizeof(wrap)), Put(old_inst, 0x178, U(g_d_handle[1])), Put(wrap, 8, U(old_inst));
        const uint32_t once = 0x3B;
        memcpy(wrap + 0x40, &once, 4), g_s_next = mine[3];
        PlaySoundHook(wrap, rep);
        g_d_next = mine[1];
        const bool passes = DFrom(0x201139C, Res(10), gun + 0xE8) == mine[1];
        Check(off && v.kept == kept0 + 1 && passes && !v.rec_dead && !g_ears.deaf,
              "direct: a fault while following switches only this off: what was told ends, my other sounds are still noted, and the game still gets its instance");
        d.dead = 0, d.dead_told = false;
        SoundOverHook(nullptr, mine[0]), tick();
        for (SoundNote& n : v.note)
            if (n.state == 2 && !n.sent.loop) n.played = true;
    }

    const int started0 = d.started, given0 = d.given_back;
    g_d_next = mine[0], DFrom(0x201139C, Res(10), gun + 0xE8), DStart(mine[0]), tick();
    g_x[0] = 0, g_d_next = his[0];
    play();
    SoundNote* const runs = running(mine[0]);
    Check(runs && Xs("make start-his ") && near_to(g_d_at, 498.9, 50.2, 11.1) && runs->id == kDirectId && d.started == started0 + 1 && InHis(his[0]) && loud(his[0]) == 1.0f,
          "direct: he plays it the game's own way: made with AC6F80 at his gun's place, started through the instance's own start as a sound of his, followed like every sound of his");
    g_show.at[0] = 460.0;
    play();
    const float soft = loud(his[0]);
    Check(Xs("move ") && near_to(g_d_at, 460.4, 50.2, 11.1) && soft > 0.19f && soft < 0.21f,
          "direct: while it runs it is moved to where his gun is in every step (270FF00, as the game does at 2011E94), and it is softer with the distance");
    g_show.at[0] = 498.5, play(), g_x[0] = 0;
    mine[0][0x180] &= 0xFB, DStop(mine[0], 0), g_x[0] = 0;
    play();
    const bool given = Xs("stop free ") && d.given_back == given0 + 1 && !InHis(his[0]) && runs && runs->id == -1;
    play(), play();
    Check(given && Xs(""), "direct: when my sound ends, his is given back the game's own way (AC71C0, which stops it first), once");
    {
        DStart(mine[0]), tick(), g_x[0] = 0, g_d_next = his[1];
        play();
        const bool began = Xs("make start-his ");
        const int left0 = v.left_range;
        g_show.at[0] = 400.0, play();
        const bool left = Xs("stop free ") && v.left_range == left0 + 1;
        g_show.at[0] = 498.5, g_d_next = his[2], play();
        const bool back = Xs("make start-his ");
        Put(g_techo.e, 0x2008, 0);
        DropHisLoops();
        const bool dropped = Xs("stop free ");
        Put(g_techo.e, 0x2008, U(comp[1]));
        g_d_next = his[3], play();
        const bool anew = Xs("make start-his ");
        system[0x20] = 0, Put(g_techo.e, 0x2008, 0), DropHisLoops();
        const bool waits = Xs("");
        system[0x20] = 1, Put(g_techo.e, 0x2008, U(comp[1])), tick();
        Check(began && left && back && dropped && anew && waits && Xs("stop free "),
              "direct: out of hearing it is given back and made anew when he is back; removed with him although his sound part is gone; while the game's sound system stands still it waits, and is given back when it runs");
    }
    {
        g_d_next = his[4], play();
        const bool began = Xs("make start-his ");
        const int lost0 = d.lost, full0 = d.his_full;
        SoundOverHook(nullptr, his[4]);
        play();
        mine[0][0x180] &= 0xFB, DStop(mine[0], 0), g_x[0] = 0, play();
        const bool untouched = Xs("") && d.lost == lost0 + 1;
        for (HisDirect& h : d.his)
            if (!h.state) h.state = 1, h.inst = old_inst, h.over = 0;
        DStart(mine[0]), tick(), g_x[0] = 0, g_d_next = his[5], play(), play();
        const bool no_room = Xs("") && d.his_full == full0 + 1;
        for (HisDirect& h : d.his)
            if (h.inst == old_inst) h.state = 0, h.inst = nullptr;
        mine[0][0x180] &= 0xFB, DStop(mine[0], 0), DStart(mine[0]), tick(), g_x[0] = 0, g_d_next = his[5], play();
        const bool again = Xs("make start-his ");
        g_d_break = true, play(), g_d_break = false, tick();
        const bool hushed = d.play_dead == 1 && loud(his[5]) == 0.0f && !InHis(his[5]);
        g_x[0] = 0;
        const uint32_t short_one = 0x3B;
        const float unit[16] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1};
        Put(g_d_handle[0], 0, U(g_d_box[0])), Put(g_d_handle[0], 8, 1ull << 59), Put(g_d_box[0], 0x20, U(Res(1)));
        Put(spart, 0x48, U(g_tsam.e)), memset(wrap, 0, sizeof(wrap)), Put(old_inst, 0x178, U(g_d_handle[0])), Put(wrap, 8, U(old_inst));
        memcpy(wrap + 0x40, &short_one, 4), memcpy(wrap + 0x80, unit, 64), g_s_next = mine[3];
        PlaySoundHook(wrap, rep), play();
        Check(began && untouched && no_room && again && hushed && strstr(g_x, "step ") && !v.dead,
              "direct: one the game ended by itself is never touched again; no room for one more is counted; a fault in the game's own call switches only these off, what sounds is turned down to nothing, his other sounds go on");
        d.play_dead = 0, d.hushed = false, g_x[0] = 0;
        for (HisDirect& h : d.his) h = {};
        mine[0][0x180] &= 0xFB, DStop(mine[0], 0), SoundOverHook(nullptr, mine[0]), tick(), play(), g_x[0] = 0;
        for (SoundNote& n : v.note)
            if (n.state == 2) n.played = true, n.id = -1;
    }
    {
        static Tables direct_tables;
        SetTables(&direct_tables, Played());
        static SoundNote probe;
        probe.sent.start = 5, probe.sent.sound = IdOf(Res(10)), Identity(probe.sent.joint, 0, 0, 0), probe.sent.loop = true, probe.sent.made = 1, probe.sent.thing = 7;
        auto fits = [&] { return direct_tables.table[2].good(direct_tables.table[2], reinterpret_cast<const BYTE*>(&probe)); };
        const bool plain = fits();
        probe.sent.voice = kGroan;
        const bool groan_fits = fits();
        probe.sent.voice = kGroan + 1;
        const bool no_such_voice = fits();
        probe.sent.voice = 0;
        Check(groan_fits && !no_such_voice, "groans: the mark for a groan arrives, an unknown mark is refused");
        probe.sent.made = 2;
        const bool odd_mark = fits();
        probe.sent.made = 1, probe.sent.thing = -3;
        const bool below = fits();
        probe.sent.thing = 0, probe.sent.loop = false;
        const bool short_one = fits();
        probe.sent.made = 0, probe.sent.thing = 9;
        const bool short_of_thing = fits();
        bool carried = false;
        for (int i = 0; i < direct_tables.table[2].fields; ++i) {
            const Field& f = direct_tables.table[2].field[i];
            carried = carried || (f.at <= kSentAt + static_cast<int>(offsetof(SoundSent, thing)) && f.at + f.bytes >= kSentAt + static_cast<int>(offsetof(SoundSent, thing)) + 4 &&
                                  f.at <= kSentAt + static_cast<int>(offsetof(SoundSent, made)));
        }
        Check(plain && !odd_mark && !below && !short_one && short_of_thing && carried,
              "direct: the other PC may say 'made at a place' of a lasting sound and name a thing; another mark, a thing below zero or a short sound 'made at a place' is refused with its note");
    }

    Put(shell, 0, U(g_img + kThrownVtable));
    const bool not_yet_mine = WhoseSound(shell) == -1;
    Put(shell, 0x358, U(other + 0x20));
    const bool anothers = WhoseSound(shell) == -1;
    Put(shell, 0x358, U(g_tsam.e + 0x20));
    const LONG by0 = g_by_thrower;
    Check(not_yet_mine && anothers && g_thrower_known && !IsMyThrown(shell) && WhoseSound(shell) == 1 && g_by_thrower == by0 + 1,
          "thrown: a thing is mine from the moment it is launched: the game writes who threw it into the thing (+358: the thrower + 20h, 1FF18F6-1FF1947) before it sets it up, long before the recorder sees it");
    Piece& q = g_items.piece[kPieces - 1];
    auto shown_now = [] { const Frame* const f = NewestFrame(); return f ? f->qpc : LONG64{0}; };
    memcpy(piece_was, &q, sizeof(Piece));
    auto part_starts = [&](BYTE* owner, int sound, uint32_t flags, BYTE* made) {
        const float unit[16] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1};
        memset(wrap, 0, sizeof(wrap)), memset(made, 0, 0x200);
        Put(spart, 0x48, U(owner)), Put(rep, 0x20, U(spart)), Put(old_inst, 0x178, U(g_d_handle[sound])), Put(wrap, 8, U(old_inst));
        memcpy(wrap + 0x40, &flags, 4), memcpy(wrap + 0x80, unit, 64);
        const float full = 1;
        Put(made, 0, U(g_d_table)), Put(made, 0x178, U(g_d_handle[sound])), made[0x60] = 1, memcpy(made + 0x124, &full, 4);
        g_s_next = made;
        PlaySoundHook(wrap, rep);
        made[0x180] |= 4;
    };
    {
        g_d_next = mine[1], DFrom(0x201139C, Res(10), gun + 0xE8), DStart(mine[1]), tick();
        const bool ran = running(mine[1]) != nullptr;
        SoundOverHook(nullptr, mine[1]);
        part_starts(g_tsam.e, 1, 0x1B, mine[1]);
        SoundNote* const sams = running(mine[1]);
        tick(), tick();
        Check(ran && sams && !sams->sent.made && running(mine[1]) == sams && !entries(),
              "direct: my gun's instance is given back and its memory goes to a lasting sound of Sam's own sound part before the next step: that one is not ended in my gun's place");
        mine[1][0x180] &= 0xFB, DStop(mine[1], 0), g_x[0] = 0;
    }
    {
        const auto sam_before = g_echo.sam_entity;
        g_echo.sam_entity = nullptr;
        g_d_next = mine[1];
        const bool handed = DFrom(0x201139C, Res(10), gun + 0xE8) == mine[1];
        g_echo.sam_entity = sam_before;
        DStart(mine[1]), RideSounds(g_tsam.e);
        Check(handed && entries() == 1 && running(mine[1]),
              "direct: a weapon set up before the mod has found Sam (a save loaded with it on his back) is kept in mind all the same, and he is told when it fires, in the step of my lasting sounds");
        mine[1][0x180] &= 0xFB, DStop(mine[1], 0), tick();
        Id id_was;
        memcpy(&id_was, Res(10) + 0x10, sizeof(id_was)), memset(Res(10) + 0x10, 0, sizeof(id_was));
        const int unnamed0 = d.unnamed, loops0 = loops();
        DStart(mine[1]), tick(), tick(), tick();
        const bool once = d.unnamed == unnamed0 + 1 && loops() == loops0 && entries() == 1;
        memcpy(Res(10) + 0x10, &id_was, sizeof(id_was));
        Check(once, "direct: a sound without an id cannot be named to him: that is counted once, and not asked again in every step");
        mine[1][0x180] &= 0xFB, DStop(mine[1], 0), SoundOverHook(nullptr, mine[1]), tick(), g_x[0] = 0;
    }
    {
        const int before = loops(), waited0 = d.waited;
        part_starts(shell, 2, 0x1D, mine[2]);
        tick();
        const bool waits = loops() == before && entries() == 1 && d.waited == waited0 + 1;
        q.used = true, q.seen = shown_now(), q.source = shell, q.id = 4242;
        tick();
        SoundNote* const flies = running(mine[2]);
        const float* const from = flies ? reinterpret_cast<const float*>(flies->sent.joint + 16 + 48) : nullptr;
        Check(waits && flies && loops() == before + 1 && flies->sent.thing == 4242 && !flies->sent.made && flies->sent.who == 4 && flies->sent.sound == IdOf(Res(11)) && fabsf(from[0] - 3.0f) < 1e-3f &&
                  fabsf(from[2] - 0.5f) < 1e-3f,
              "thrown: the flight loop its own sound part starts in the set-up is told him as soon as the recorder has shown the thing, with the thing's number; an enemy's name on the sound of my own rod does not keep it back");
        mine[2][0x180] &= 0xFB, DStop(mine[2], 0), g_x[0] = 0;
        SoundOverHook(nullptr, mine[2]), tick();
        q.used = false, q.source = nullptr, q.id = 0;
        part_starts(shell, 1, 0x1D, mine[2]);
        tick(), tick();
        const bool held_back = !running(mine[2]);
        for (DirectLoop& l : d.mine)
            if (l.state == 2 && l.inst == mine[2]) l.since -= g_echo.freq;
        tick();
        SoundNote* const plain = running(mine[2]);
        Check(held_back && plain && !plain->sent.thing, "thrown: when the recorder does not show the thing within half a second the loop is told without it: it then sits where the thing was launched, as before");
        mine[2][0x180] &= 0xFB, DStop(mine[2], 0), SoundOverHook(nullptr, mine[2]), tick(), g_x[0] = 0;
        for (SoundNote& n : v.note)
            if (n.state == 2) n.played = true, n.id = -1;
    }
    {
        q.used = true, q.seen = shown_now(), q.source = shell, q.id = 4242, q.entity = copy, q.weak.target = copy + 0x20, q.set = 1;
        PutD(q.place, 0, 520), PutD(q.place, 8, 50), PutD(q.place, 16, 12);
        const int with0 = d.with_thing, own0 = v.own_place;
        const LONG faded0 = v.own_faded;
        g_d_next = mine[2], DFrom(0x1FEB0D6, Res(11), shell + 0xE8), DStart(mine[2]), tick();
        SoundNote* const flies = running(mine[2]);
        const bool named = flies && flies->sent.thing == 4242 && flies->sent.made == 1;
        g_x[0] = 0, g_d_next = his[6];
        play();
        const float there = loud(his[6]);
        const bool at_copy = Xs("make start-his ") && near_to(g_d_at, 520, 50, 12) && d.with_thing == with0 + 1 && there > 0.76f && there < 0.81f && v.own_place == own0 + 1 && v.own_faded == faded0 + 1;
        PutD(q.place, 0, 505), PutD(q.place, 16, 10);
        play();
        const bool moved = Xs("move ") && near_to(g_d_at, 505, 50, 10);
        play();
        Check(named && at_copy && moved && Xs("move ") && loud(his[6]) == 1.0f,
              "thrown: on his PC the sound is made at the shown copy of the thing and goes with it in every step, and how loud it is follows how far that copy is from me, not how far he is");
        q.set = 0, play();
        const bool stays = Xs("move ") && near_to(g_d_at, 505, 50, 10) && loud(his[6]) == 1.0f;
        g_show.at[0] += 2, play();
        Check(stays && Xs("move ") && near_to(g_d_at, 505, 50, 10),
              "thrown: when the copy of the thing is gone before the sound's end is told, the sound stays where the copy last was: it does not jump to where the thing was launched, and it does not walk with him");
        g_show.at[0] -= 2;
        if (flies && flies->id >= kDirectId) StopDirect(flies->id), flies->id = -1, --v.running;
        g_x[0] = 0, g_d_next = his[7], play();
        const bool at_note = Xs("make start-his ") && near_to(g_d_at, 498.5 + 3, 50, 10.5);
        play();
        const bool waits_there = Xs("move ") && near_to(g_d_at, 498.5 + 3, 50, 10.5);
        q.set = 1, play();
        Check(at_note && waits_there && Xs("move ") && near_to(g_d_at, 505, 50, 10),
              "thrown: while the copy of the thing is not shown yet the sound sits where the note says, seen from him, and it goes to the copy as soon as that is shown");
        mine[2][0x180] &= 0xFB, DStop(mine[2], 0), g_x[0] = 0, play();
        const bool over = Xs("stop free ");
        const int refused0 = v.refused;
        const bool crosses = MayCopy(Res(11), 1, shell) && !MayCopy(Res(11), 1, g_tsam.e) && !MayCopy(Res(12), 1, shell);
        part_starts(shell, 2, 0x3D, mine[3]);
        SoundNote* shot = nullptr;
        for (SoundNote& n : v.note)
            if (n.state == 2 && !n.sent.loop && !n.played) shot = &n;
        const bool carries = shot && shot->sent.thing == 4242 && !shot->sent.made;
        const int onces0 = g_s_onces;
        g_x[0] = 0, play();
        const bool plays = g_s_onces == onces0 + 1 && v.refused == refused0;
        if (shot) shot->played = false, shot->sent.thing = 0, shot->sent.start = Clock();
        play();
        Check(over && crosses && carries && plays && v.refused == refused0 + 1,
              "thrown: a sound with an enemy's name crosses and is played when it is of a thing I threw (my own rod), and only then; a short sound of the thing names it too");
        g_x[0] = 0;
        {
            static Tables sr_tables;
            SetTables(&sr_tables, Played());
            auto sr_fits = [&](const SoundNote& n) { return sr_tables.table[2].good(sr_tables.table[2], reinterpret_cast<const BYTE*>(&n)); };
            auto sr_all_played = [&] {
                for (SoundNote& n : v.note)
                    if (n.state == 2) n.played = true, n.id = -1;
            };
            auto sr_fresh = [&]() -> SoundNote* {
                SoundNote* sr_found = nullptr;
                int c = 0;
                for (SoundNote& n : v.note)
                    if (n.state == 2 && !n.sent.loop && !n.played) sr_found = &n, ++c;
                return c == 1 ? sr_found : nullptr;
            };
            auto sr_half = [&] {
                int c = 0;
                for (SoundNote& n : v.note) c += n.state == 1;
                return c;
            };
            auto sr_ends = [&] { mine[2][0x180] &= 0xFB, DStop(mine[2], 0), SoundOverHook(nullptr, mine[2]), tick(), g_x[0] = 0; };
            q.used = true, q.seen = shown_now(), q.source = shell, q.id = 4242;
            TPlace(shell, 800, 50, 10.5, 0), sr_all_played();
            part_starts(shell, 1, 0x3D, mine[3]);
            const bool sr_near_sent = sr_fresh() && sr_fits(*sr_fresh());
            const LONG sr_far0 = v.thing_far;
            TPlace(shell, 1100, 50, 10.5, 0), sr_all_played();
            part_starts(shell, 1, 0x3D, mine[3]);
            const bool sr_far_short = !sr_fresh() && v.thing_far == sr_far0 + 1 && !sr_half();
            part_starts(shell, 1, 0x1D, mine[2]);
            tick(), tick();
            const bool sr_far_lasting = !running(mine[2]) && v.thing_far == sr_far0 + 2;
            TPlace(shell, 800, 50, 10.5, 0), tick();
            SoundNote* const sr_nearer = running(mine[2]);
            Check(sr_near_sent && sr_far_short && sr_far_lasting && sr_nearer && sr_fits(*sr_nearer) && !sr_half(),
                  "thrown: a sound of a thing I threw that lies farther from me than the recorder follows it is not sent (he would refuse it); it is counted once, and a lasting one is told when I come nearer");
            sr_ends();
            TPlace(shell, 503, 50, 10.5, 0);
            q.used = false, q.source = nullptr, q.id = 0;
            sr_all_played();
            const LONG sr_bare0 = v.thing_unnumbered;
            const int sr_refused1 = v.refused, sr_unknown1 = v.unknown;
            part_starts(shell, 2, 0x3D, mine[3]);
            const bool sr_not_written = !sr_fresh() && v.thing_unnumbered == sr_bare0 + 1 && !sr_half();
            g_x[0] = 0, play();
            const bool sr_nothing_refused = v.refused == sr_refused1 && v.unknown == sr_unknown1;
            part_starts(shell, 2, 0x1D, mine[2]);
            tick(), tick();
            for (DirectLoop& l : d.mine)
                if (l.state == 2 && l.inst == mine[2]) l.since -= g_echo.freq;
            tick(), tick();
            const bool sr_kept_back = !running(mine[2]) && v.thing_unnumbered == sr_bare0 + 2;
            q.used = true, q.seen = shown_now(), q.source = shell, q.id = 4242;
            tick();
            SoundNote* const sr_late = running(mine[2]);
            Check(sr_not_written && sr_nothing_refused && sr_kept_back && sr_late && sr_late->sent.thing == 4242,
                  "thrown: a sound with an enemy's name of a thing I threw that has no number is not sent (he could not tell whose it is); a lasting one is told as soon as the thing has its number");
            sr_ends();
        }
    }
    {
        static BYTE mover[0x600];
        static const char n_missile[] = "sd_sfx_wpn_missile_launcher_missile_lp_b";
        const float ms_carries = 300;
        float ms_carried = 0;
        memcpy(&ms_carried, Res(11) + 0xC0, 4), memcpy(Res(11) + 0xC0, &ms_carries, 4), Put(Res(11), 0xB0, U(n_missile));
        Put(mover, 0, U(g_img + kMissileMover)), Put(mover, 0x48, U(shell)), Put(mover, 0x428, U(shell));
        TPlace(shell, 503, 50, 10.5, 0), PutD(mover, 0x448, 503), PutD(mover, 0x450, 50), PutD(mover, 0x458, 10.5);
        q.used = true, q.seen = shown_now(), q.source = shell, q.id = 4242, q.entity = copy, q.weak.target = copy + 0x20, q.set = 1;
        PutD(q.place, 0, 505), PutD(q.place, 8, 50), PutD(q.place, 16, 10);
        for (SoundNote& n : v.note)
            if (n.state == 2) n.played = true, n.id = -1;
        auto ms_fire = [&](BYTE* ms_inst) {
            g_d_next = ms_inst;
            BYTE* const ms_got = DFrom(0x1F9FF40, Res(11), mover + 0x448);
            Put(mover, 0x570, U(ms_got));
            if (ms_got) DStart(ms_got);
            return ms_got;
        };
        auto ms_bursts = [&] {
            BYTE* const ms_sounds = Rd<BYTE*>(mover, 0x570);
            if (ms_sounds && (ms_sounds[0x180] & 4)) ms_sounds[0x180] &= 0xFB, DStop(ms_sounds, 0);
        };
        Check(d.missile_on, "missile: the game's code is as read: the mover's update hands AC6F80 its own place (mover+448), reads its thing from mover+428, keeps the sound at mover+570 and ends it through the instance's own stop");
        const int ms_loops0 = loops(), ms_entries0 = entries();
        const LONG ms_other0 = d.other[0], ms_missiles0 = d.missiles;
        const bool ms_made = ms_fire(mine[2]) == mine[2];
        tick();
        SoundNote* const ms_flies = running(mine[2]);
        const float* const ms_from = ms_flies ? reinterpret_cast<const float*>(ms_flies->sent.joint + 16 + 48) : nullptr;
        Check(ms_made && ms_flies && loops() == ms_loops0 + 1 && entries() == ms_entries0 + 1 && d.other[0] == ms_other0 && d.missiles == ms_missiles0 + 1 && ms_flies->sent.made == 1 &&
                  ms_flies->sent.thing == 4242 && ms_flies->sent.sound == IdOf(Res(11)) && fabsf(ms_from[0] - 3.0f) < 1e-3f && fabsf(ms_from[2] - 0.5f) < 1e-3f && !Addresses(&ms_flies->sent, sizeof(ms_flies->sent)),
              "missile: the flight sound of a rocket I fired (1F9FF3B: made by the rocket's missile mover at mover+448; the rocket is [mover+428], and the game wrote me into it as its thrower) "
              "is told him as a lasting sound with the rocket's number, at the rocket's place seen from me, with no address in it");
        g_x[0] = 0, g_d_next = his[0], play();
        const bool ms_with = Xs("make start-his ") && near_to(g_d_at, 505, 50, 10);
        PutD(q.place, 0, 620), play();
        const bool ms_moved = Xs("move ") && near_to(g_d_at, 620, 50, 10);
        play();
        const bool ms_heard = Xs("move ") && loud(his[0]) == 1.0f;
        PutD(q.place, 0, 780), play(), play();
        const float ms_soft = loud(his[0]);
        const bool ms_fades = Xs("move move ") && ms_soft > 0.03f && ms_soft < 0.12f;
        const int ms_left0 = v.left_range;
        PutD(q.place, 0, 810), play();
        const bool ms_left = Xs("stop free ") && v.left_range == ms_left0 + 1;
        PutD(q.place, 0, 620), g_d_next = his[1], play();
        const bool ms_back = Xs("make start-his ") && near_to(g_d_at, 620, 50, 10);
        Check(ms_with && ms_moved && ms_heard && ms_fades && ms_left && ms_back,
              "missile: on his PC the flight sound is made at the shown copy of the rocket and flies with it; 120 m from me it is heard as loud as the game makes it (the game lets it carry 300 m, "
              "it was cut at 60 m), near the end of that reach it is soft, beyond it it is given back, and made anew when the rocket is back in hearing");
        ms_bursts();
        const bool ms_end_told = ms_flies && ms_flies->sent.stop != 0;
        g_x[0] = 0, play();
        const bool ms_ended = Xs("stop free ") && ms_flies && ms_flies->id == -1 && !InHis(his[1]);
        play(), play();
        const bool ms_once = Xs("");
        SoundOverHook(nullptr, mine[2]), tick();
        const bool ms_clean = entries() == ms_entries0;
        ms_fire(mine[3]), tick();
        SoundNote* const ms_next = running(mine[3]);
        g_x[0] = 0, g_d_next = his[2], play();
        const bool ms_runs = ms_next && Xs("make start-his ");
        if (tshell->weak) tshell->weak->target = nullptr, tshell->weak = nullptr;
        tick();
        const bool ms_gone = ms_next && ms_next->sent.stop != 0 && !running(mine[3]) && entries() == ms_entries0;
        play();
        Check(ms_end_told && ms_ended && ms_once && ms_clean && ms_runs && ms_gone && Xs("stop free "),
              "missile: it ENDS on his PC: when my rocket bursts (1F9F542: the mark at +180 off, the instance's own stop) the end is told at that moment and his sound is given back, once; "
              "a rocket that is destroyed while its sound still runs ends it too");
        const int ms_unshown0 = d.missile_unshown, ms_told0 = d.missile_told, ms_loops_n = loops();
        q.used = false, q.source = nullptr, q.id = 0;
        ms_fire(mine[3]), tick(), tick();
        for (DirectLoop& l : d.mine)
            if (l.state == 2 && l.inst == mine[3]) l.since -= g_echo.freq;
        tick(), tick();
        const bool ms_waits = !running(mine[3]) && loops() == ms_loops_n && d.missile_told == ms_told0;
        q.used = true, q.seen = shown_now(), q.source = shell, q.id = 4242;
        tick();
        SoundNote* const ms_shown = running(mine[3]);
        g_x[0] = 0, g_d_next = his[3], play();
        const bool ms_numbered = ms_shown && ms_shown->sent.thing == 4242 && d.missile_told == ms_told0 + 1 && Xs("make start-his ");
        q.used = false, q.source = nullptr, q.id = 0;
        tick();
        const bool ms_dropped = ms_shown && ms_shown->sent.stop != 0 && d.missile_unshown == ms_unshown0 + 1;
        play();
        const bool ms_dropped_his = Xs("stop free ");
        tick(), tick(), play();
        const bool ms_quiet = !running(mine[3]) && d.missile_unshown == ms_unshown0 + 1 && Xs("");
        q.used = true, q.seen = shown_now(), q.source = shell, q.id = 4242;
        tick();
        g_d_next = his[4], play();
        const bool ms_again = running(mine[3]) && running(mine[3])->sent.thing == 4242 && d.missile_told == ms_told0 + 2 && Xs("make start-his ");
        Check(ms_waits && ms_numbered && ms_dropped && ms_dropped_his && ms_quiet && ms_again,
              "missile: the flight sound flies with the shown rocket or it is not told: with no number (the recorder does not show the rocket) it waits, however long; "
              "when the recorder shows the rocket no more while the game still lets it sound, the end is told and his sound is given back; shown again, it is told again");
        {
            const auto keep_framed = *g_my_framed;
            Frame& newest = (*g_my_frames)[*g_my_framed % kFrames];
            const LONG64 keep_qpc = newest.qpc, keep_seen = q.seen, moment = Clock();
            Piece& last_one = g_items.piece[kPieces - 2];
            static Piece keep_piece_2;
            memcpy(static_cast<void*>(&keep_piece_2), &last_one, sizeof(Piece));
            newest.qpc = moment, ++*g_my_framed;
            last_one.used = true, last_one.source = shell, last_one.id = 4141, last_one.seen = moment - g_echo.freq, q.seen = moment;
            const int next_ones = ThingOf(shell);
            q.used = false;
            const int not_yet = ThingOf(shell);
            q.used = true, q.seen = moment + 5;
            const int while_recording = ThingOf(shell);
            memcpy(static_cast<void*>(&last_one), &keep_piece_2, sizeof(Piece));
            *g_my_framed = keep_framed, newest.qpc = keep_qpc, q.seen = keep_seen;
            if (!(next_ones == 4242 && !not_yet && while_recording == 4242)) printf("      (a new rocket where the last one stood: number %d, before its first frame %d, while a frame is made %d)\n", next_ones, not_yet, while_recording);
            Check(next_ones == 4242 && !not_yet && while_recording == 4242,
                  "missile: a rocket made where the last one stood in memory has its own number, not the one of the rocket that is gone; before the recorder has shown it, it has none, and its sound waits");
        }
        const int ms_long0 = d.missile_long;
        for (DirectLoop& l : d.mine)
            if (l.state == 2 && l.inst == mine[3]) l.told_at -= 29 * g_echo.freq;
        tick();
        SoundNote* const ms_old = running(mine[3]);
        for (DirectLoop& l : d.mine)
            if (l.state == 2 && l.inst == mine[3]) l.told_at -= 2 * g_echo.freq;
        tick();
        const bool ms_capped = ms_old && ms_old->sent.stop != 0 && d.missile_long == ms_long0 + 1 && (mine[3][0x180] & 4);
        play();
        const bool ms_capped_his = Xs("stop free ");
        tick(), tick(), play();
        Check(ms_capped && ms_capped_his && !running(mine[3]) && d.missile_long == ms_long0 + 1 && d.missile_told == ms_told0 + 2 && Xs(""),
              "missile: no flight sound is told for longer than 30 s: after 29 s it still runs, after 31 s its end is told whatever the game says, his sound is given back, and it is not told again");
        ms_bursts(), SoundOverHook(nullptr, mine[3]), tick(), g_x[0] = 0;
        const int ms_loops1 = loops();
        const LONG ms_other1 = d.other[0];
        Put(shell, 0x358, U(other + 0x20));
        ms_fire(mine[3]), tick(), tick();
        const bool ms_anothers = !running(mine[3]) && loops() == ms_loops1 && entries() == ms_entries0 + 1 && d.other[0] == ms_other1;
        Put(shell, 0x358, U(g_tsam.e + 0x20));
        ms_bursts(), SoundOverHook(nullptr, mine[3]), tick();
        Put(mover, 0x428, U(other)), ms_fire(mine[3]);
        Put(mover, 0x428, 0), ms_fire(mine[3]);
        Put(mover, 0x428, U(shell)), Put(shell, 0, U(g_img + 0x3200000)), ms_fire(mine[3]);
        Put(shell, 0, U(g_img + kThrownVtable));
        tick();
        Check(ms_anothers && d.other[0] == ms_other1 + 3 && entries() == ms_entries0 && !running(mine[3]) && !d.dead,
              "missile: somebody else's rocket is kept in mind and never told; a mover whose thing is not its own entity, is missing or is nothing thrown is not kept, only counted with the others for the log");
        ms_bursts(), SoundOverHook(nullptr, mine[3]), tick();
        memcpy(Res(11) + 0xC0, &ms_carried, 4), Put(Res(11), 0xB0, U(n_rod)), g_x[0] = 0;
        for (SoundNote& n : v.note)
            if (n.state == 2) n.played = true, n.id = -1;
    }
    {
        static BYTE fcomp[0x60], frecipe[0x30];
        const void* const keep_follow = d.follow.call_original;
        put(d.follow, reinterpret_cast<const void*>(&DFollowInit));
        Put(frecipe, 0x20, U(Res(11))), Put(fcomp, 0x30, U(frecipe));
        const int entries0 = entries();
        const LONG following0 = d.following;
        Put(fcomp, 0x48, U(other));
        g_d_next = mine[3], g_x[0] = 0;
        FollowSoundHook(fcomp, nullptr, nullptr, nullptr);
        const bool passed_on = Xs("make start ") && Rd<BYTE*>(fcomp, 0x50) == mine[3];
        tick();
        const bool not_anothers = !running(mine[3]) && entries() == entries0 + 1;
        mine[3][0x180] &= 0xFB, DStop(mine[3], 0), SoundOverHook(nullptr, mine[3]), tick();
        Put(fcomp, 0x48, U(shell));
        g_d_next = mine[3], g_x[0] = 0;
        FollowSoundHook(fcomp, nullptr, nullptr, nullptr);
        tick();
        SoundNote* const beeps = running(mine[3]);
        const bool told_it = beeps && beeps->sent.made == 1 && beeps->sent.thing == 4242 && d.following == following0 + 2;
        mine[3][0x180] &= 0xFB, DStop(mine[3], 0);
        const bool ended_at_once = beeps && beeps->sent.stop != 0;
        SoundOverHook(nullptr, mine[3]), tick();
        Check(d.follow_on && passed_on && not_anothers && told_it && ended_at_once && entries() == entries0,
              "thrown: the 'following sound' part of a thing I threw (1CF4C30: it makes its sound itself with 2696990, places it at its thing [+48]+E8, starts it at once and keeps it at +50) "
              "is told him with the thing's number; the same part on somebody else's thing is not told; its end (1CF4B90: mark off, +110) is told at that moment");
        put(d.follow, keep_follow), g_x[0] = 0;
    }
    {
        g_s_lines = 0;
        LogDirect(SHear);
        Check(SSaid("sounds made at a place") == 1 && SSaid("1F9FF3B") == 2 && SSaid("sd_sfx_test_flame_lp") == 1 && SSaid("OFF") == 0 && SSaid("mine by who threw it") == 1 && g_s_lines == 3,
              "direct: the log says what was kept in mind, told, played and given back, how often a thing was mine by who threw it, and in a line of its own which weapon code made a sound without saying whose (with the sound's name)");
        char ms_line[160];
        sprintf_s(ms_line, "kept in mind %ld, told him %d, ended by the mod: the recorder showed the missile no more %d, after 30 s %d", d.missiles, d.missile_told, d.missile_unshown, d.missile_long);
        Check(SSaid("flight sounds of missiles") == 1 && SSaid(ms_line) == 1 && d.missiles >= 4 && d.missile_told >= 4 && d.missile_unshown == 1 && d.missile_long == 1,
              "missile: the log has a line for the flight sounds of missiles: how many were kept in mind and told, and how many the mod ended itself (the recorder showed the missile no more, after 30 s)");
        const bool ms_on_was = d.missile_on;
        d.missile_on = false, g_s_lines = 0;
        LogDirect(SHear);
        d.missile_on = ms_on_was;
        Check(SSaid("flight sounds of missiles OFF") == 1, "missile: when the game's bytes around that call differ, or reading a mover failed, the log's line says that these are off (they are counted and not sent, as before)");
        static BYTE d_was[sizeof(Direct)];
        memcpy(d_was, &d, sizeof(d));
        d.seen = d.full = d.again = d.elsewhere = d.following = d.missiles = d.missile_fault = d.dead = d.play_dead = 2000000000, d.follow_on = false, d.missile_on = false;
        d.told = d.ended = d.reused = d.kept_back = d.waited = d.unnamed = d.started = d.with_thing = d.given_back = d.lost = d.his_full = d.no_sound = 2000000000;
        d.missile_told = d.missile_unshown = d.missile_long = 2000000000;
        for (size_t i = 0; i < ARRAYSIZE(kOtherSites); ++i) d.other[i] = 2000000000, memset(d.other_name[i], 'x', 47);
        const LONG by_was = g_by_thrower;
        g_by_thrower = 2000000000, g_d_longest = g_d_said = 0;
        LogDirect(DLong);
        memcpy(&d, d_was, sizeof(d)), g_by_thrower = by_was;
        Check(g_d_said == 3 && g_d_longest > 600 && g_d_longest < 1024, "direct: with every counter as large as it gets and all 14 calls seen with the longest names, no log line is longer than 1024");
    }

    SoundOverHook(nullptr, mine[2]), SoundOverHook(nullptr, mine[3]), tick();
    for (SoundNote& n : v.note)
        if (n.state == 2) n.id = -1;
    CleanSounds(false), TidyIds(true);
    bool even = !entries();
    for (int i = 10; i < 13; ++i) even = even && Rd<int>(Res(i), 8) == 1;
    for (const HisDirect& h : d.his) even = even && !h.state;
    Check(even && Rd<int>(Res(1), 8) == 1 && !d.dead && !d.play_dead, "direct: at the end nothing is held: every sound and every instance was given back exactly once");
    memcpy(&q, piece_was, sizeof(Piece));
    for (int i = 0; i < 4; ++i) memcpy(things[i]->e, kept[i], sizeof(kept[i])), things[i]->weak = nullptr;
    Put(Res(10), 0xB0, 0), Put(Res(11), 0xB0, 0), Put(Res(12), 0xB0, 0), Put(Res(1), 0xB0, 0), memset(g_body.spot + 24, 0, 36);
    put(d.make, keep_make), put(g_ears.stop_a, keep_stop), put(g_ears.over, keep_over), put(g_ears.play, keep_play);
    PutBack(g_img + kMoveSound, code[0], 14), PutBack(g_img + kFreeSoundAt, code[1], 14);
    VirtualProtect(pages, 0x1000, PAGE_READWRITE, &old_protect);
    g_echo.sam_entity = sam_was, g_x[0] = 0;
    SetGlobal(kSoundSystem, nullptr);
}
