static BYTE g_k_flag = 0;
static int g_k_calls = 0;
static uint64_t OTouch(BYTE*, void*, void*, void*) { return g_k_flag = t_strike, ++g_k_calls, StartImpactHook(nullptr, g_w_data), 7; }
static uint64_t OBlast(BYTE*, void*, void*, void*) { return g_k_flag = t_strike, ++g_k_calls, StartImpactHook(nullptr, g_w_data), StartImpactHook(nullptr, g_w_data), 0; }
static uint64_t OQuiet(BYTE*, void*, void*, void*) { return g_k_flag = t_strike, ++g_k_calls, 9; }

static void StrikesRehearsal(BYTE* d, BYTE* effect) {
    Strikes& k = g_strikes;
    Detour* const all[6] = {&k.touch[0], &k.touch[1], &k.touch[2], &k.weapon[0], &k.weapon[1], &k.blast};
    const void *keep[6], *touch_fn = reinterpret_cast<const void*>(&OTouch), *blast_fn = reinterpret_cast<const void*>(&OBlast);
    for (int i = 0; i < 6; ++i) memcpy(&keep[i], &all[i]->call_original, 8), memcpy(&all[i]->call_original, i == 5 ? &blast_fn : &touch_fn, 8);
    const void *keep_bullet = g_hits_of.bullet.call_original, *bullet_fn = reinterpret_cast<const void*>(&OBullet);
    memcpy(&g_hits_of.bullet.call_original, &bullet_fn, 8);
    const bool was_on = k.on;
    auto* const keep_sam = g_echo.sam_entity;
    auto* const keep_ride = g_items.my_ride;
    auto* const keep_body = g_body.entity;
    const int state = g_ears.state;
    const double shown = g_show.at[0], my_x = g_echo.s.x;
    const float far_off = 380.0f, at_me = 300.0f;
    const LONG64 sec = g_echo.freq;
    g_echo.sam_entity = g_tsam.e, k.on = true, g_k_calls = 0;
    g_w_data = d, g_w_who = effect;
    memcpy(d + 0x50, &far_off, 4);
    auto old_spots = [&] {
        for (ThrownSpot& s : g_thrown.spot)
            if (s.when) s.when -= 3 * sec;
    };
    ForgetThrown();

    static BYTE thing[0x480], enemys[0x480], nobodys[0x480], rope[0x480], piece[0x480], part[0x80], other[0x100], his_body[0x100];
    Put(thing, 0, U(g_img + kThrownVtable)), Put(thing, 0x358, U(g_tsam.e) + 0x20);
    Put(enemys, 0, U(g_img + kThrownVtable)), Put(enemys, 0x358, U(other) + 0x20);
    Put(nobodys, 0, U(g_img + kThrownVtable));
    Put(rope, 0, U(g_img + kBolaVtable)), Put(rope, 0x358, U(g_tsam.e) + 0x20);
    for (BYTE* e : {thing, enemys, nobodys, rope}) PutD(e, 0xE8, 700), PutD(e, 0xF0, 50), PutD(e, 0xF8, 12);
    LONG count = g_steps.written;
    const LONG told = g_steps.strikes[kStrikeThrown];
    Put(part, 0x50, U(thing));
    const uint64_t back = ThrownTouchesHook<0>(part, nullptr, nullptr, nullptr);
    Check(back == 7 && g_k_flag == kStrikeThrown && !t_strike && g_steps.written == count + 1 && g_steps.ring[count % kSteps].kind == kOneTime && g_steps.strikes[kStrikeThrown] == told + 1,
          "thrown: what a thing Sam threw touches is told once, 80 m away too, and before the mod has looked at the thing even once");
    {
        count = g_steps.written;
        const LONG not_mine = g_steps.not_my_strikes[kStrikeThrown];
        Put(part, 0x50, U(enemys)), ThrownTouchesHook<0>(part, nullptr, nullptr, nullptr);
        const bool flagged = g_k_flag == (kStrikeThrown | kStrikeNotMine);
        Put(part, 0x50, U(nobodys)), ThrownTouchesHook<0>(part, nullptr, nullptr, nullptr);
        Put(part, 0x50, U(rope)), ThrownTouchesHook<0>(part, nullptr, nullptr, nullptr);
        Put(part, 0x50, 0), ThrownTouchesHook<0>(part, nullptr, nullptr, nullptr);
        Check(flagged && g_steps.written == count && g_steps.not_my_strikes[kStrikeThrown] == not_mine + 4 && g_k_calls == 5 && !t_strike,
              "thrown: what an enemy's thing touches, one with nobody behind it, or a part without a thing, is left alone; the game's own function runs every time");
        Put(enemys, 0x358, U(g_r_ride) + 0x20), Put(part, 0x50, U(enemys)), ThrownTouchesHook<0>(part, nullptr, nullptr, nullptr);
        const bool parked = g_steps.written == count;
        g_items.my_ride = g_r_ride, ThrownTouchesHook<0>(part, nullptr, nullptr, nullptr), g_items.my_ride = keep_ride;
        Check(parked && g_steps.written == count + 1, "thrown: what is launched from what I ride is mine, from any other vehicle not");
        Put(enemys, 0x358, U(other) + 0x20);
        count = g_steps.written, Put(part, 0x50, U(thing));
        ThrownTouchesHook<1>(part, nullptr, nullptr, nullptr), ThrownTouchesHook<2>(part, nullptr, nullptr, nullptr);
        Check(g_steps.written == count + 2 && !t_strike, "thrown: the same for the boomerang, thrown Dollman and the catapult shell, which have functions of their own");
        const LONG far_before = g_steps.far_strikes;
        g_w_who = nullptr, count = g_steps.written, ThrownTouchesHook<0>(part, nullptr, nullptr, nullptr);
        const bool told_far = g_steps.written == count + 1 && g_steps.far_strikes == far_before + 1 && g_steps.ring[count % kSteps].kind == kOneTime;
        Put(part, 0x50, U(enemys)), ThrownTouchesHook<0>(part, nullptr, nullptr, nullptr), g_w_who = effect;
        Check(told_far && g_steps.written == count + 1 && g_steps.far_strikes == far_before + 1, "thrown: a touch my own game shows nothing for is told all the same; an enemy's is not");
        count = g_steps.written, StartImpactHook(nullptr, d);
        Check(g_steps.written == count, "thrown: a contact that starts after the thing's function has ended is nobody's again");
    }

    static BYTE weapon[0x200], not_his[0x200], wpart[0x80], two[0x80];
    {
        Put(weapon, 0x80, U(g_tsam.e)), Put(not_his, 0x80, U(other));
        Put(wpart, 0x50, U(weapon)), Put(two, 0x60, U(wpart));
        count = g_steps.written;
        const LONG hits = g_steps.strikes[kStrikeWeapon], not_hits = g_steps.not_my_strikes[kStrikeWeapon];
        WeaponHitsHook<0>(wpart, nullptr, nullptr, nullptr);
        const bool one = g_k_flag == kStrikeWeapon && g_steps.written == count + 1 && g_steps.ring[count % kSteps].kind == kOneTime;
        WeaponHitsHook<1>(two, nullptr, nullptr, nullptr);
        const bool both = g_steps.written == count + 2;
        Put(wpart, 0x50, U(not_his)), WeaponHitsHook<0>(wpart, nullptr, nullptr, nullptr), WeaponHitsHook<1>(two, nullptr, nullptr, nullptr);
        Put(two, 0x60, 0), WeaponHitsHook<1>(two, nullptr, nullptr, nullptr);
        Check(one && both && g_steps.written == count + 2 && g_steps.strikes[kStrikeWeapon] == hits + 2 && g_steps.not_my_strikes[kStrikeWeapon] == not_hits + 3 && !t_strike,
              "weapons: what the weapon in Sam's hand hits is told once, a double weapon's too; what an enemy's weapon hits is not");
        g_body.entity = his_body, Put(not_his, 0x80, U(his_body)), Put(wpart, 0x50, U(not_his)), WeaponHitsHook<0>(wpart, nullptr, nullptr, nullptr), g_body.entity = keep_body;
        Check(g_steps.written == count + 2, "weapons: what hangs on HIS body is his, never mine");
    }

    static BYTE blast[0x800];
    {
        PutD(blast, 0xE8, 704), PutD(blast, 0xF0, 50), PutD(blast, 0xF8, 12);
        const LONG puffs = g_steps.strikes[kStrikeBlast], not_puffs = g_steps.not_my_strikes[kStrikeBlast];
        count = g_steps.written, BlastDustHook(blast, nullptr, nullptr, nullptr);
        const bool where_it_touched = g_k_flag == kStrikeBlast && g_steps.written == count + 2 && g_steps.ring[count % kSteps].kind == kOneTime && g_steps.strikes[kStrikeBlast] == puffs + 2;
        old_spots(), BlastDustHook(blast, nullptr, nullptr, nullptr);
        Check(where_it_touched && g_k_flag == (kStrikeBlast | kStrikeNotMine) && g_steps.written == count + 2 && g_steps.not_my_strikes[kStrikeBlast] == not_puffs + 2 && !t_strike,
              "blasts: the dust at each point of a blast where a thing of mine has just touched something is told, though the mod never saw that thing fly; three seconds later a blast there is not mine");
        count = g_steps.written, Fly(thing, 1), BlastDustHook(blast, nullptr, nullptr, nullptr);
        const bool at_it = g_steps.written == count + 2;
        PutD(blast, 0xE8, 707), BlastDustHook(blast, nullptr, nullptr, nullptr), PutD(blast, 0xE8, 704);
        const bool not_far = g_steps.written == count + 2;
        EndFlights(2), BlastDustHook(blast, nullptr, nullptr, nullptr);
        const bool just_gone = g_steps.written == count + 4;
        old_spots(), BlastDustHook(blast, nullptr, nullptr, nullptr);
        Check(at_it && not_far && just_gone && g_steps.written == count + 4,
              "blasts: also where a thing of mine flies, and for two seconds where one has just ended (the thing is often gone before its blast is drawn); not seven metres from it, not later");
        g_w_who = nullptr, Fly(thing, 3), count = g_steps.written, BlastDustHook(blast, nullptr, nullptr, nullptr), g_w_who = effect;
        Check(g_steps.written == count + 2, "blasts: dust my own game does not draw is told all the same");
    }
    {
        const double wet[3] = {703, 50, 12}, dry[3] = {760, 50, 12};
        const LONG rings = g_steps.thrown_rings;
        const bool mine = RingIsMine(g_img + kThrownRing, wet), elsewhere = RingIsMine(g_img + kThrownRing + 1, wet), not_there = RingIsMine(g_img + kThrownRing, dry);
        EndFlights(4), old_spots();
        Check(mine && !elsewhere && !not_there && g_steps.thrown_rings == rings + 1 && !RingIsMine(g_img + kThrownRing, wet),
              "thrown: the ring a thing of mine or its blast makes on water is taken; a ring elsewhere, from another place in the game, or once my thing is long gone, is not");
    }

    {
        const LONG marked = g_sync.blow_marked, asked = g_sync.blows;
        memcpy(d + 0x50, &at_me, 4), g_echo.s.x = 301.5, g_show.at[0] = 300.2, g_body.entity = his_body, g_ears.state = 1;
        count = g_steps.written, d[0xD2] = 1, RecordBlow(d);
        const bool by_mark = g_steps.written == count + 1 && g_sync.blow_marked == marked + 1 && !g_steps.ring[count % kSteps].raw[0xD2];
        d[0xD2] = 0, RecordBlow(d);
        Check(by_mark && g_steps.written == count + 1 && g_sync.blow_marked == marked + 1 && g_sync.blows == asked + 2,
              "blows: one the game itself marks as struck by the player at this PC is mine, whatever Sam is doing and however near he stands; the mark is not sent; without it the old rule decides");
        g_body.entity = keep_body, g_ears.state = state, g_show.at[0] = shown, g_echo.s.x = my_x;
        memcpy(d + 0x50, &far_off, 4);
    }

    static BYTE bullet[0x240];
    Put(bullet, 8, U(g_tsam.e) + 0x20);
    {
        d[0xD0] = 1, d[0xD1] = 1, d[0xD2] = 1, d[0xD3] = 1, count = g_steps.written, BulletHitsHook(bullet);
        const Step shot = g_steps.ring[count % kSteps];
        const bool kept = g_steps.written == count + 1 && shot.raw[0xD0] == 1 && shot.raw[0xD1] == 1 && !shot.raw[0xD2] && !shot.raw[0xD3] && GoodBlock(shot);
        d[0xD0] = 7, d[0xD1] = 0, count = g_steps.written, BulletHitsHook(bullet);
        const bool plain = g_steps.ring[count % kSteps].raw[0xD0] == 1 && !g_steps.ring[count % kSteps].raw[0xD1];
        d[0xD0] = 1, d[0xD1] = 1, count = g_steps.written, Put(part, 0x50, U(thing)), ThrownTouchesHook<0>(part, nullptr, nullptr, nullptr);
        const bool others_say_nothing = g_steps.written == count + 1 && !g_steps.ring[count % kSteps].raw[0xD0] && !g_steps.ring[count % kSteps].raw[0xD1];
        Step bad = shot;
        bad.raw[0xD0] = 2;
        const bool no_two = !GoodBlock(bad);
        bad = shot, bad.raw[0xD2] = 1;
        const bool no_this_pc = !GoodBlock(bad);
        bad = shot, bad.raw[0xD3] = 1;
        const bool no_d3 = !GoodBlock(bad);
        bad = shot, bad.raw[0xCF] = 1;
        const bool no_address = !GoodBlock(bad);
        static BYTE given[0x100];
        const double no_shift[3] = {};
        FillContact(shot, no_shift, given, Res(5), Res(6));
        Check(kept && plain && others_say_nothing && no_two && no_this_pc && no_d3 && no_address && given[0xD0] == 1 && given[0xD1] == 1 && !given[0xD2] && !given[0xD3],
              "bullets: a hit says 'a player's bullet' on the other PC too, as a plain yes or no, and never 'the player at this PC'; other contacts say neither; anything else in those bytes is refused");
        memset(d + 0xD0, 0, 4);
    }

    {
        const float runs = 12.5f, over = 0.0f, gone = -1.0f, broken = NAN;
        memcpy(thing + 0x440, &runs, 4), memcpy(rope + 0x440, &runs, 4), memcpy(piece + 0x440, &runs, 4);
        const bool young = !LainTooLong(thing, 29 * sec) && !LainTooLong(piece, 29 * sec);
        const bool counting = !LainTooLong(thing, 31 * sec) && !LainTooLong(thing, 299 * sec) && LainTooLong(thing, 301 * sec);
        memcpy(thing + 0x440, &over, 4);
        const bool ended = LainTooLong(thing, 31 * sec);
        memcpy(thing + 0x440, &gone, 4);
        const bool never = LainTooLong(thing, 31 * sec);
        memcpy(thing + 0x440, &broken, 4);
        Check(young && counting && ended && never && LainTooLong(thing, 31 * sec) && LainTooLong(piece, 31 * sec) && LainTooLong(rope, 31 * sec),
              "thrown: one that still counts down its own time is followed past 30 seconds, five minutes at most; one whose time is up or that has none, a rope, any other loose piece: 30 seconds as before");
        memcpy(thing + 0x440, &over, 4);
    }
    {
        static BYTE many[kThrown + 1][0x480];
        ForgetThrown();
        const LONG unflown = g_thrown.unflown;
        for (int i = 0; i <= kThrown; ++i) PutD(many[i], 0xE8, 900 + i), Fly(many[i], 9);
        const bool counted = g_thrown.unflown == unflown + 1 && IsMyThrown(many[0]) && !IsMyThrown(many[kThrown]);
        Fly(many[0], 10);
        Put(many[kThrown], 0, U(g_img + kThrownVtable)), Put(many[kThrown], 0x358, U(g_tsam.e) + 0x20);
        Put(part, 0x50, U(many[kThrown])), count = g_steps.written, ThrownTouchesHook<0>(part, nullptr, nullptr, nullptr);
        Check(counted && g_thrown.unflown == unflown + 1 && g_steps.written == count + 1,
              "thrown: a 25th thing of mine in the air is counted, and what it touches is told all the same, because the thing itself says who threw it");
        ForgetThrown();
    }
    {
        static char line[4][1536];
        static int lines;
        void (*const log_was)(const char*, ...) = g_log_now;
        auto hear = [](const char* fmt, ...) {
            va_list a;
            va_start(a, fmt);
            if (lines < 4) vsnprintf(line[lines], sizeof(line[0]), fmt, a);
            ++lines;
            va_end(a);
        };
        auto said = [&](const char* what) -> const char* {
            lines = 0, memset(line, 0, sizeof(line)), g_log_now = hear, LogStrikes(), g_log_now = log_was;
            for (int i = 0; i < 4; ++i)
                if (const char* at = strstr(line[i], what)) return at;
            return nullptr;
        };
        auto ran = [&](long* n) {
            const char* const at = said("ran by the game: ");
            return at && sscanf_s(at, "ran by the game: touch of a thrown thing %ld, of a boomerang or thrown Dollman %ld, of a catapult shell %ld, kept hits of a melee weapon %ld, of a double weapon %ld, dust of a blast of the engine's own kind %ld",
                                  n, n + 1, n + 2, n + 3, n + 4, n + 5) == 6;
        };
        long before[6] = {}, after[6] = {};
        const void* const quiet_fn = reinterpret_cast<const void*>(&OQuiet);
        const bool says = ran(before);
        const LONG told_before = g_steps.strikes[kStrikeThrown];
        memcpy(&k.touch[0].call_original, &quiet_fn, 8);
        Put(part, 0x50, U(thing)), count = g_steps.written;
        const uint64_t gave = ThrownTouchesHook<0>(part, nullptr, nullptr, nullptr);
        Put(part, 0x50, U(enemys)), ThrownTouchesHook<0>(part, nullptr, nullptr, nullptr);
        memcpy(&k.touch[0].call_original, &touch_fn, 8);
        ForgetThrown();
        ThrownTouchesHook<1>(part, nullptr, nullptr, nullptr), WeaponHitsHook<1>(two, nullptr, nullptr, nullptr), BlastDustHook(blast, nullptr, nullptr, nullptr);
        g_echo.off = true, ThrownTouchesHook<2>(part, nullptr, nullptr, nullptr), g_echo.off = false;
        const bool says_again = ran(after);
        Check(says && says_again && gave == 9 && after[0] == before[0] + 2 && after[1] == before[1] + 1 && after[2] == before[2] + 1 && after[3] == before[3] && after[4] == before[4] + 1 &&
                  after[5] == before[5] + 1 && g_steps.written == count && g_steps.strikes[kStrikeThrown] == told_before && !t_strike,
              "strikes: the log says how often the game ran each of the six wrapped functions: also one that starts no contact, one for a thing that is not mine, and while the mod is off; nothing is told for those");
    }
    {
        const LONG fault_code = g_fault_code;
        const LONG64 fault_rva = g_fault_rva;
        int calls = g_k_calls;
        Put(part, 0x50, U(thing)), count = g_steps.written;
        g_echo.off = true, ThrownTouchesHook<0>(part, nullptr, nullptr, nullptr), WeaponHitsHook<0>(wpart, nullptr, nullptr, nullptr), BlastDustHook(blast, nullptr, nullptr, nullptr), g_echo.off = false;
        const bool off = g_steps.written == count && g_k_calls == calls + 3 && !g_k_flag;
        calls = g_k_calls;
        ThrownTouchesHook<0>(reinterpret_cast<BYTE*>(8), nullptr, nullptr, nullptr);
        const bool fault = k.dead == 1 && g_k_calls == calls + 1 && g_steps.written == count && !t_strike;
        ThrownTouchesHook<0>(part, nullptr, nullptr, nullptr), WeaponHitsHook<1>(two, nullptr, nullptr, nullptr);
        const bool stays_off = g_steps.written == count && g_k_calls == calls + 3;
        BulletHitsHook(bullet);
        Check(off && fault && stays_off && g_steps.written == count + 1 && !g_steps.rec_dead,
              "strikes: while the mod is off nothing is told; a fault inside switches only this off: the game's own functions still run and bullets are still told");
        InterlockedExchange(&k.dead, 0);
        g_fault_code = fault_code, g_fault_rva = fault_rva;
    }

    ForgetThrown();
    for (int i = 0; i < 6; ++i) memcpy(&all[i]->call_original, &keep[i], 8);
    memcpy(&g_hits_of.bullet.call_original, &keep_bullet, 8);
    g_echo.sam_entity = keep_sam, k.on = was_on, g_items.my_ride = keep_ride, g_body.entity = keep_body;
}
