#pragma once

static BYTE g_r_ride[0x200];
static float g_r_last = 0;
static void RNumber(BYTE*, const char*, float v) { g_r_last = v; }
static int g_r_over = 0;
static void OOver(void*, void*) { ++g_r_over; }
static void OBullet(BYTE*) { StartImpactHook(nullptr, g_w_data); }
static void OBeam(BYTE*, void*) { StartImpactHook(nullptr, g_w_data), FeedImpactHook(g_w_who, g_w_data); }

static void HitsRehearsal(BYTE* d, BYTE* effect) {
    const void *keep = g_hits_of.bullet.call_original, *keep_beam = g_hits_of.beam[0].call_original;
    const void *bullet_fn = reinterpret_cast<const void*>(&OBullet), *beam_fn = reinterpret_cast<const void*>(&OBeam);
    memcpy(&g_hits_of.bullet.call_original, &bullet_fn, 8), memcpy(&g_hits_of.beam[0].call_original, &beam_fn, 8);
    static BYTE bullet[0x240], other[0x100], part[0x60], gun[0x100];
    const float far_off = 380.0f, close = 300.5f, wall = 301.9f, high = 1.2f;
    const bool listened = Listening();
    LONG count = g_steps.written;
    g_w_who = effect;
    memcpy(d + 0x50, &far_off, 4);
    Put(bullet, 8, U(other) + 0x20), BulletHitsHook(bullet), Put(bullet, 8, 0), BulletHitsHook(bullet);
    Check(listened && g_steps.written == count, "bullets: what an enemy's bullet or nobody's hits is not taken");
    Put(bullet, 8, U(g_tsam.e) + 0x20), BulletHitsHook(bullet);
    Check(g_steps.written == count + 1 && !t_bullet && g_steps.ring[count % kSteps].kind == kOneTime, "bullets: what Sam's bullet hits 80 m away is, once");
    {
        const LONG far_before = g_steps.far_shots;
        g_w_who = nullptr, count = g_steps.written, BulletHitsHook(bullet), g_w_who = effect;
        Check(g_steps.written == count + 1 && g_steps.ring[count % kSteps].kind == kOneTime && g_steps.far_shots == far_before + 1 && !t_bullet,
              "bullets: a hit of Sam's bullet that my own game shows nothing for is told all the same, once");
        g_w_who = nullptr, count = g_steps.written;
        Put(bullet, 8, U(other) + 0x20), BulletHitsHook(bullet), Put(bullet, 8, U(g_tsam.e) + 0x20), g_w_who = effect;
        Check(g_steps.written == count && g_steps.far_shots == far_before + 1, "bullets: and an enemy's that shows nothing is still not taken");
    }
    auto* const no_ride = g_items.my_ride;
    Put(bullet, 8, U(g_r_ride) + 0x20), count = g_steps.written, BulletHitsHook(bullet);
    const bool parked_gun = g_steps.written == count;
    g_items.my_ride = g_r_ride, BulletHitsHook(bullet), g_items.my_ride = no_ride;
    Check(parked_gun && g_steps.written == count + 1, "bullets: those of a gun on what I ride are mine, those of any other vehicle not");
    const bool was_on = g_hits_of.on;
    const double* const wet = reinterpret_cast<const double*>(bullet + 0x170);
    g_hits_of.on = true, Put(bullet, 8, U(g_tsam.e) + 0x20);
    const bool ring_mine = RingOfMyBullet(g_img + kBulletRing, wet), elsewhere = RingOfMyBullet(g_img + kBulletRing + 1, wet);
    Put(bullet, 8, U(other) + 0x20);
    Check(ring_mine && !elsewhere && !RingOfMyBullet(g_img + kBulletRing, wet), "bullets: the ring Sam's bullet makes on water is taken, an enemy's is not");
    g_hits_of.on = was_on;
    count = g_steps.written;

    const float one[9] = {1, 0, 0, 0, 1, 0, 0, 0, 1}, least[3] = {-1, -1, 0}, most[3] = {1, 1, 1};
    PutD(g_r_ride + 0xE8, 0, 300), PutD(g_r_ride + 0xE8, 8, 5), PutD(g_r_ride + 0xE8, 16, 1);
    memcpy(g_r_ride + 0x100, one, 36), memcpy(g_r_ride + 0x170, least, 12), memcpy(g_r_ride + 0x180, most, 12);
    memcpy(d + 0x50, &close, 4);
    RecordWheel(d, kWheelStarted[0], effect);
    Check(g_steps.written == count && !OwnContact(effect), "wheels: no ride, no wheel of mine");
    g_items.my_ride = g_r_ride;
    memcpy(d + 0x50, &wall, 4), RecordWheel(d, kWheelStarted[0], effect);
    Check(g_steps.written == count + 1 && OwnContact(effect), "wheels: just under the edge of my ride counts");
    for (void* volatile& w : g_steps.wheel) w = nullptr;
    const float away = 305.0f;
    memcpy(d + 0x50, &away, 4), RecordWheel(d, kWheelStarted[0], effect);
    Check(g_steps.written == count + 1 && !OwnContact(effect), "wheels: another vehicle five metres away does not");
    count = g_steps.written, memcpy(d + 0x50, &close, 4);
    Sleep(40), RecordWheel(d, kWheelStarted[1], effect), FeedImpactHook(effect, d), Sleep(40), FeedImpactHook(effect, d);
    Check(g_steps.written == count + 2 && g_steps.ring[count % kSteps].kind == kLasting && g_steps.ring[count % kSteps].fresh && g_steps.ring[(count + 1) % kSteps].key == g_steps.ring[count % kSteps].key,
          "wheels: a lasting one is started once and then fed");
    count = g_steps.written;
    RecordWheel(d, kWheelStarted[2], effect);
    Check(g_steps.written == count + 1 && g_steps.ring[count % kSteps].kind == kOneTime, "wheels: the others end by themselves");
    Sleep(40), StartImpactHook(nullptr, d), count = g_steps.written, FeedImpactHook(effect, d);
    Check(!OwnContact(effect) && g_steps.written == count, "wheels: the same place in memory used for something else is not mine any more");
    g_items.my_ride = nullptr;

    const int state = g_ears.state;
    const double shown = g_show.at[0];
    const LONG blows = g_sync.blows, blow_state = g_sync.blow_state, blow_far = g_sync.blow_far, blow_his = g_sync.blow_his;
    g_show.at[0] = 320, count = g_steps.written, g_ears.state = 1, RecordBlow(d);
    Check(g_steps.written == count, "blows: somebody else's, while Sam does nothing, are not taken");
    g_ears.state = kFastAttack, memcpy(d + 0x58, &high, 4), RecordBlow(d);
    Check(g_steps.written == count + 1, "blows: Sam's are");
    memcpy(d + 0x50, &away, 4), RecordBlow(d);
    Check(g_steps.written == count + 1, "blows: not five metres away");
    {
        const float at_me = 300.0f;
        BYTE* const his_body = g_body.entity;
        static BYTE some_body[8];
        const double me_was = g_echo.s.x;
        memcpy(d + 0x50, &at_me, 4), g_echo.s.x = 301.5, g_show.at[0] = 300.2, g_body.entity = some_body, RecordBlow(d);
        const bool his = g_steps.written == count + 1;
        g_body.entity = nullptr, RecordBlow(d);
        Check(his && g_steps.written == count + 2, "blows: one nearer to him than to me is his; while he is not there it is mine");
        g_body.entity = his_body, g_echo.s.x = me_was;
    }
    Check(g_sync.blows == blows + 5 && g_sync.blow_state == blow_state + 1 && g_sync.blow_far == blow_far + 1 && g_sync.blow_his == blow_his + 1,
          "sync: every blow that asks is counted, and why one was not sent: Sam not striking, too far, nearer to him");
    g_ears.state = state, g_show.at[0] = shown;

    Put(gun, 0x80, U(g_tsam.e)), Put(part, 0x48, U(other)), count = g_steps.written, BeamHook<0>(part, nullptr);
    Check(g_steps.written == count, "beams: somebody else's are not taken");
    Sleep(40), Put(part, 0x48, U(gun)), BeamHook<0>(part, nullptr);
    Check(g_steps.written == count + 1 && !t_mine && g_steps.ring[count % kSteps].kind == kLasting, "beams: the spot Sam's beam burns is a lasting one");
    {
        Sleep(40), count = g_steps.written;
        t_mine = true, RouteContact(0x1FF5568, d, effect), t_mine = false;
        const Step& spot = g_steps.ring[count % kSteps];
        const bool taken = g_steps.written == count + 1 && spot.kind == kLasting && spot.fresh;
        count = g_steps.written;
        RouteContact(0x1FF5568, d, effect);
        Check(taken && g_steps.written == count, "beams: the start of the spot my single-shot beam burns is taken as mine, fresh; the same call for somebody else's beam is not");
    }
    memcpy(&g_hits_of.bullet.call_original, &keep, 8), memcpy(&g_hits_of.beam[0].call_original, &keep_beam, 8);
}

static BYTE g_m_line[2][0x4240], g_m_part[2][0x60];
static void OFeedMarks(void*, void*, BYTE*, void*) {}
static void MarksRehearsal() {
    static BYTE mine[0x200], his[0x200], list[2][0x80], up[0x100];
    auto near_to = [](const BYTE* at, float x, float y, float z) { return fabsf(Rd<float>(at, 0) - x) < 0.011f && fabsf(Rd<float>(at, 4) - y) < 0.011f && fabsf(Rd<float>(at, 8) - z) < 0.011f; };
    const void *keep = g_marks.feed.call_original, *fn = reinterpret_cast<const void*>(&OFeedMarks);
    const uint64_t keep_up = Rd<uint64_t>(g_img, kWorldUp);
    const float one[9] = {1, 0, 0, 0, 1, 0, 0, 0, 1}, quarter[9] = {0, 1, 0, -1, 0, 0, 0, 0, 1}, two = 2, width = 0.25f, at[3] = {300, 7, 0.5f};
    memcpy(&g_marks.feed.call_original, &fn, 8), Put(g_img + kWorldUp, 0, U(up)), memcpy(up + 0xE8, &two, 4);
    BYTE* const ride[2] = {mine, his};
    const int parts = 1;
    for (int i = 0; i < 2; ++i) {
        Put(ride[i], 0xA8, U(list[i])), Put(list[i], 0, U(g_m_part[i])), memcpy(ride[i] + 0xA0, &parts, 4);
        Put(g_m_part[i], 0, U(g_img + kMarkVtable)), Put(g_m_part[i], 0x30, U(Res(9))), Put(g_m_part[i], 0x50, U(g_m_line[i]));
        PutD(ride[i] + 0xE8, 0, i ? 310 : 300), PutD(ride[i] + 0xE8, 8, 5), PutD(ride[i] + 0xE8, 16, 1);
        memcpy(ride[i] + 0x100, i ? one : quarter, 36);
    }
    memcpy(g_m_line[0] + kMarkAt, at, 12), memcpy(g_m_line[0] + kMarkWidth, &width, 4), g_m_line[0][kMarkOn] = 1;
    BYTE out[20];
    FeedMarksHook(nullptr, nullptr, mine, nullptr);
    Check(!MarkIsOn(g_m_part[0]), "tire marks: a vehicle I do not ride is not mine");
    g_items.my_ride = mine, FeedMarksHook(nullptr, nullptr, mine, nullptr), MarkBytes(g_m_part[0], out);
    Check(MarkIsOn(g_m_part[0]) && near_to(out + kMarkNumbers, 2, 0, -0.5f) && Rd<float>(out, kMarkNumbers + 12) == width, "tire marks: where my wheel slips, seen from my vehicle");
    DrawMark(his, g_m_part[1], nullptr);
    Check(!g_m_line[1][kMarkOn] && near_to(g_m_line[1] + kMarkOwner, 310, 5, 1), "tire marks: none while his wheel does not slip, but the line knows where he is");
    DrawMark(his, g_m_part[1], out);
    Check(g_m_line[1][kMarkOn] && near_to(g_m_line[1] + kMarkAt, 312, 5, 0.5f) && near_to(g_m_line[1] + kMarkUp, 0, 0, 1) && Rd<float>(g_m_line[1], kMarkWidth) == width && !g_m_line[1][kMarkBoost],
          "tire marks: his is under the same wheel of his own vehicle");
    const Lights lights = g_lights;
    const bool apart = g_apart;
    g_lights.count = 0, g_apart = false;
    const uint64_t bits = RecordLights(mine);
    g_m_line[1][kMarkOn] = 0, PlayLights(his, bits, mine, 0, 0);
    const bool drawn = g_m_line[1][kMarkOn] != 0;
    g_m_line[1][kMarkOn] = 0, PlayLights(his, 0, mine, 0, 0);
    Check(bits == 1 && drawn && !g_m_line[1][kMarkOn] && Rd<uint64_t>(g_m_part[1], 0x50) == U(g_m_line[1]), "tire marks: on and off like a lamp, and their pointer stays as it is");
    Sleep(120);
    Check(!MarkIsOn(g_m_part[0]) && RecordLights(mine) == 0, "tire marks: over when the wheel grips again");
    FeedMarksHook(nullptr, nullptr, mine, nullptr);
    const bool riding = RecordLights(mine) == 1;
    g_items.my_ride = nullptr;
    Check(riding && MarkIsOn(g_m_part[0]) && RecordLights(mine) == 0, "tire marks: none of a vehicle that only stands there");
    static Looks tints;
    memcpy(static_cast<void*>(&tints), &g_my_looks, sizeof(Looks));
    for (Tint& t : g_my_looks.tint) t = {};
    const LONG64 slipped = Clock(), sec = g_echo.freq;
    ReadTints(mine, 3, 0, 1), DropTints(slipped);
    auto still = [&](LONG64 at) { g_my_looks.tint[0].seen = false, DropTints(at); return g_my_looks.tint[0].used; };
    const bool first = g_my_looks.tint[0].used && g_my_looks.tint[0].slot == 3 && !memcmp(g_my_looks.tint[0].bytes, out, 20);
    const bool later = still(slipped + sec / 10) && still(slipped + 3 * sec);
    static Looks came;
    memcpy(static_cast<void*>(&came), &g_looks, sizeof(Looks));
    for (Tint& t : g_looks.tint) t = {};
    g_looks.tint[0] = g_my_looks.tint[0], g_apart = true, g_m_line[1][kMarkOn] = 0;
    PlayLights(his, 1, nullptr, 3, 0);
    Check(first && later && g_m_line[1][kMarkOn] && near_to(g_m_line[1] + kMarkAt, 312, 5, 0.5f), "tire marks: where my wheel slipped is still known when he shows it 3 s later");
    Check(!still(slipped + 5 * sec), "tire marks: and is forgotten after that");
    g_m_line[1][kMarkOn] = 0;
    memcpy(static_cast<void*>(&g_looks), &came, sizeof(Looks)), memcpy(static_cast<void*>(&g_my_looks), &tints, sizeof(Looks));
    const float bad[] = {INFINITY, 500.0f, -1.0f};
    for (int i = 0; i < 3; ++i) {
        BYTE wrong[20];
        memcpy(wrong, out, 20), memcpy(wrong + kMarkNumbers + (i == 2 ? 12 : 0), &bad[i], 4), DrawMark(his, g_m_part[1], wrong);
    }
    Check(!g_m_line[1][kMarkOn], "tire marks: wrong numbers draw nothing");
    g_lights = lights, g_apart = apart;
    for (MarkNote& m : g_marks.note) m.part = nullptr, m.at = 0;
    memcpy(&g_marks.feed.call_original, &keep, 8), Put(g_img + kWorldUp, 0, keep_up);
}

static void RideRehearsal() {
    MarksRehearsal();
    auto* const sam = g_echo.sam_entity;
    g_echo.sam_entity = g_tsam.e;
    static BYTE wrap[0x110], rep[0x40], comp[0x60], inst[2][0x200], handle[0x10], box[0x30], res[0x100], bike[0x200];
    const void* const vt = g_echo.base + kRideVtables[1];
    const float one[9] = {1, 0, 0, 0, 1, 0, 0, 0, 1};
    Put(bike, 0, U(vt)), memcpy(bike + 0x100, one, 36), memcpy(g_tsam.e + 0x100, one, 36);
    for (int i = 0; i < 3; ++i) PutD(bike + 0xE8, i * 8, Rd<double>(g_tsam.e + 0xE8, i * 8) + (i == 1 ? 2 : 0));
    memset(g_ride_loop, 0, sizeof(g_ride_loop));
    KeepRideLoop(inst[0], bike, bike, Res(5), wrap);
    auto mine = [&](void* at) {
        int n = 0;
        for (int i = 0; i < kNotes; ++i) n += g_my_note[i].state == 2 && g_my_note[i].inst == at && g_my_note[i].sent.loop && !g_my_note[i].sent.stop;
        return n;
    };
    RideSounds(g_tsam.e);
    Check(g_ride_loop[0].inst == inst[0] && !mine(inst[0]), "ride sounds: a vehicle I do not ride is only kept in mind");
    g_items.my_ride = bike, RideSounds(g_tsam.e), RideSounds(g_tsam.e);
    const SoundNote* note = nullptr;
    for (int i = 0; i < kNotes; ++i)
        if (g_my_note[i].state == 2 && g_my_note[i].inst == inst[0]) note = &g_my_note[i];
    Check(mine(inst[0]) == 1 && note && note->sent.sound == IdOf(Res(5)) && fabsf(Rd<float>(note->sent.joint, 16 + 52) - 2) < 1e-3f, "ride sounds: when I sit on it, the engine that already runs is his, once, from where the ride is");
    KeepRideLoop(inst[1], bike, bike, Res(6), wrap), RideSounds(g_tsam.e);
    Check(mine(inst[1]) == 1, "ride sounds: what starts while I ride too");
    const void *keep_over = g_ears.over.call_original, *over_fn = reinterpret_cast<const void*>(&OOver);
    memcpy(&g_ears.over.call_original, &over_fn, 8);
    SoundOverHook(bike, inst[1]), RideSounds(g_tsam.e);
    Check(!mine(inst[1]) && mine(inst[0]) == 1 && g_r_over == 1, "ride sounds: one that ends by itself ends for him too");
    KeepRideLoop(inst[0], bike, bike, Res(6), wrap);
    const bool old_over = !mine(inst[0]);
    RideSounds(g_tsam.e);
    Check(old_over && mine(inst[0]) == 1, "ride sounds: a new one at the same place in memory ends the old one");
    const int reused = g_voices.reused;
    Put(inst[0], 0x178, 77), RideSounds(g_tsam.e);
    Check(!mine(inst[0]) && g_voices.reused == reused + 1 && !g_ride_loop[0].inst, "ride sounds: one that ended without a word is seen at its place in memory");
    Put(inst[0], 0x178, 0), KeepRideLoop(inst[0], bike, bike, Res(5), wrap), RideSounds(g_tsam.e);
    memcpy(&g_ears.over.call_original, &keep_over, 8);
    g_items.my_ride = nullptr, RideSounds(g_tsam.e);
    Check(!mine(inst[0]) && g_ride_loop[0].inst == inst[0], "ride sounds: when I get off they stop for him, though the engine may run on");
    static BYTE eng_sound[0x10], eng_box[0x30];
    auto held = [](int i) { bool first = false; IdEntry e = {}; return InMyTable(IdOf(Res(i)), &first, &e) == Res(i); };
    auto age = [](double s) {
        for (IdEntry& e : g_ids.e) if (e.what) e.asked = Clock() - static_cast<LONG64>(s * g_echo.freq);
        g_ids.tidied = 0, TidyIds(false);
    };
    Put(eng_sound, 0, U(eng_box)), Put(eng_sound, 8, 1ull << 59), Put(eng_box, 0x20, U(Res(5))), Put(inst[0], 0x178, U(eng_sound));
    KeepRideLoop(inst[0], bike, bike, Res(5), wrap);
    age(kIdKeep + 1);
    const bool gone = !held(5);
    g_items.my_ride = bike, RideSounds(g_tsam.e);
    Check(gone && held(5) && mine(inst[0]) == 1, "ride sounds: an engine that ran long before I got on is still found for him");
    for (int i = 0; i < kNotes; ++i)
        if (g_my_note[i].state == 2 && g_my_note[i].sent.stop) g_my_note[i].state = 0;
    for (IdEntry& e : g_ids.e) if (e.what) e.asked = Clock() - static_cast<LONG64>((kIdKeep - 0.5) * g_echo.freq);
    HoldLasting(Clock() + 3 * g_echo.freq);
    bool fresh = false;
    for (const IdEntry& e : g_ids.e) fresh = fresh || (e.what == Res(5) && Clock() - e.asked < g_echo.freq);
    Check(fresh, "ride sounds: and it is held for as long as it lasts");
    Put(eng_box, 0x20, U(Res(6))), NameAgain(g_ride_loop[0]);
    Check(!held(6) || IdOf(Res(6)) == IdOf(Res(5)), "ride sounds: another sound at that place is not taken for it");
    g_items.my_ride = bike, RideSounds(g_tsam.e), RideSounds(nullptr);
    Check(!g_ride_loop[0].noted, "ride sounds: a new world starts with none");
    for (int i = 0; i < kNotes; ++i)
        if (g_my_note[i].inst == inst[0] || g_my_note[i].inst == inst[1]) g_my_note[i].state = 0, g_my_note[i].inst = nullptr;
    static BYTE wheel[0x100];
    Put(wheel, 0x80, U(bike));
    const uint64_t keep_parent = Rd<uint64_t>(g_tsam.e, 0x80);
    Put(g_tsam.e, 0x80, U(bike));
    Check(RideUnder(wheel) == bike && RideUnder(bike) == bike && !RideUnder(g_tsam.e) && WhoseSound(bike) == 1 && WhoseSound(g_tsam.e) == 0, "ride sounds: the wheel is the ride's, Sam is not");
    Put(g_tsam.e, 0x80, keep_parent), g_items.my_ride = nullptr;
    Check(WhoseSound(bike) == -1, "ride sounds: a bike nobody rides is nobody's");
    g_items.left_ride = bike, g_items.left_at = Clock() - g_echo.freq;
    static BYTE once[0x110], lasting[0x110], of_bike[0x60], its_rep[0x40], clicks[0x200], its_sound[0x10], its_box[0x30];
    Put(its_rep, 0x20, U(of_bike)), Put(of_bike, 0x48, U(bike)), Put(once, 0x40, 0x31), Put(lasting, 0x40, 0x11);
    const bool seat = JustLeft(bike) && !JustLeft(wheel) && !JustLeft(nullptr) && WhoseNow(bike, once) == 1 && WhoseNow(bike, lasting) == -1;
    Put(its_sound, 0, U(its_box)), Put(its_sound, 8, 1ull << 59), Put(its_box, 0x20, U(Res(1))), Put(clicks, 0x178, U(its_sound)), Put(once, 8, U(clicks));
    static const char click[] = "sd_sfx_test_click";
    const uint64_t click_named = Rd<uint64_t>(Res(1), 0xB0);
    Put(Res(1), 0xB0, U(click));
    const bool through = NoteSound(once, its_rep) != nullptr;
    g_items.left_at = Clock() - 3 * g_echo.freq;
    Check(seat && through && !NoteSound(once, its_rep) && !JustLeft(bike), "ride sounds: what it does in the two seconds after he got off is still heard at him");
    Put(Res(1), 0xB0, click_named);
    g_items.left_ride = nullptr;
    memset(g_ride_loop, 0, sizeof(g_ride_loop));

    static Looks keep;
    keep = g_looks;
    for (Tone& t : g_looks.tone) t.used = false;
    Tone& t = g_looks.tone[0];
    t = {}, strcpy_s(t.name, "SdParamNewVehicleRPM"), t.used = true;
    const LONG64 f = g_echo.freq, now = Clock(), event = g_show.event;
    StandIn(kSoundNumber, reinterpret_cast<const void*>(&RNumber));
    BYTE* const body = static_cast<BYTE*>(g_body.entity);
    g_body.entity = g_tsam.e;
    auto shown = [&](LONG64 at) { return g_show.event = at, g_x[0] = 0, WearTones(), g_r_last; };
    const float rpm[3] = {10, 20, 30};
    for (int i = 0; i < 3; ++i) memcpy(&t.value, &rpm[i], 4), t.at = now + i * f, g_show.event = now - f, WearTones();
    const float first = shown(now + f / 10), second = shown(now + f + f / 10), third = shown(now + 2 * f + f / 10);
    Check(first == 10 && second == 20 && third == 30, "sound numbers: the engine's speed is heard at its own moment, not when it arrives");
    Check(shown(now + f + f / 2) == 20 && shown(now + 2 * f + f / 2) == 30 && shown(now + 60 * f) == 30, "sound numbers: the last one stays, however long he stands still");
    const float zero = 0;
    for (int i = 0; i < 100; ++i) {
        const float v = i < 99 ? 8000.0f + i * 100 : zero;
        memcpy(&t.value, &v, 4), t.at = now + 70 * f + i * f / 15, shown(t.at - 3 * f);
    }
    const bool late = fabsf(shown(now + 70 * f + 97 * f / 15 - 2 * f) - (8000 + 67 * 100)) < 101;
    Check(late && shown(now + 70 * f + 99 * f / 15) == 0 && shown(now + 200 * f) == 0, "sound numbers: after a drive the engine of his vehicle stands still like mine");
    g_body.entity = body, g_show.event = event, g_looks = keep;
    g_echo.sam_entity = sam;
}
static char g_nm_said[400][420];
static volatile LONG g_nm_lines = 0;
static void NmHear(const char* fmt, ...) {
    const LONG i = InterlockedIncrement(&g_nm_lines) - 1;
    va_list ap;
    va_start(ap, fmt);
    if (i < 400) _vsnprintf_s(g_nm_said[i], sizeof(g_nm_said[0]), _TRUNCATE, fmt, ap);
    va_end(ap);
}
static int NmSaid(const char* part) {
    int n = 0;
    for (int i = 0; i < 400 && i < g_nm_lines; ++i) n += strstr(g_nm_said[i], part) != nullptr;
    return n;
}
static void LastRehearsal() {
    {
        const LONG64 hour = 3600 * g_echo.freq;
        int64_t happened = ToMicro(5 * g_echo.freq), never = 0, lately = ToMicro(hour);
        TimeIn(&happened, -hour), TimeIn(&never, -hour), TimeIn(&lately, -hour / 2);
        if (!(happened == 1 && never == 0 && llabs(lately - hour / 2) < g_echo.freq / 1000)) printf("      (times %lld %lld %lld)\n", static_cast<long long>(happened), static_cast<long long>(never), static_cast<long long>(lately));
        Check(happened == 1 && never == 0 && llabs(lately - hour / 2) < g_echo.freq / 1000, "line: a time of his from before my PC was switched on is taken as long ago, not refused");
    }
    void (*const log_was)(const char*, ...) = g_log_now;
    g_log_now = NmHear;
    Sleep(1100);
    Event("before the flood");
    while (GetTickCount64() % 1000 > 100) Sleep(10);
    g_nm_lines = 0;
    for (int i = 0; i < 1000; ++i) Event("flood %d", i);
    Event("FAULT %08lX at DS2.exe+%llX in: %s. %s", 0xC0000005ul, 0x123ull, "a test", "Only this is switched off.");
    const LONG during = g_nm_lines;
    const bool fault_kept = NmSaid("FAULT C0000005") == 1;
    Sleep(1100);
    Event("after the flood");
    Check(during < 320 && during >= 100 && fault_kept && NmSaid("after the flood") == 1 && NmSaid("were left out") == 1,
          "log: a flood of lines is cut off after a hundred or so in a second, a fault is always written, and the log says how many lines were left out");
    Sleep(1100);
    g_nm_lines = 0;
    int kept = 0;
    char name[40];
    for (int i = 0; i < 2000; ++i) sprintf_s(name, "S_test_%d", i), kept += KeptName(name) != nullptr;
    const char* again = KeptName("S_test_3");
    Check(kept >= 600 && kept < 2000 && again && !strcmp(again, "S_test_3") && NmSaid("sound numbers") == 1, "sound numbers: more names than can be kept are not kept, and the log says so once");
    g_log_now = log_was;
}
