#pragma once

alignas(16) static BYTE g_sr_sam[0x300], g_sr_gun[0x300], g_sr_kid[3][0x300], g_sr_his[0x300], g_sr_bare[2][0x300];
alignas(16) static BYTE g_sr_tube[0x1790], g_sr_sub[0x40], g_sr_chain[5][0xD0], g_sr_recipe[2][0x140], g_sr_link[0x10], g_sr_held[0x40], g_sr_made_from[0x40];
static BYTE* g_sr_list[5][8];
static void SrList(BYTE* e, int which, std::initializer_list<BYTE*> parts) {
    int n = 0;
    for (BYTE* p : parts) g_sr_list[which][n++] = p;
    memcpy(e + 0xA0, &n, 4), Put(e, 0xA8, U(g_sr_list[which]));
}
static char g_sr_line[900];
static void SrHear(const char* fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    if (!strncmp(fmt, "streams", 7)) _vsnprintf_s(g_sr_line, sizeof(g_sr_line), _TRUNCATE, fmt, ap);
    va_end(ap);
}
static int SrSaid(LONG from, const char* part) {
    int n = 0;
    for (LONG i = from; i < g_events_written; ++i) n += strstr(g_events[i % kEvents], part) != nullptr;
    return n;
}

static int g_sr_added = 0, g_sr_refuse = 0, g_sr_wrong = 0, g_sr_drawn = 0;
static void SrAdd(BYTE* e, BYTE* res) {
    if (Rd<BYTE*>(res, 0) != g_img + kChainRecipe || e != g_sr_his) return void(++g_sr_wrong);
    if (g_sr_refuse) return void(--g_sr_refuse);
    BYTE* c = g_sr_chain[g_sr_added++ % 3];
    const int ten = 10, none = -1;
    memset(c, 0, 0xD0);
    Put(c, 0, U(g_img + kChainVtable)), Put(c, 0x30, U(res)), Put(c, 0x48, U(e)), memcpy(c + 0xC0, &none, 4), memcpy(c + 0xC4, &ten, 4);
    const int n = Rd<int>(e, 0xA0), more = n + 1;
    Put(Rd<BYTE*>(e, 0xA8), n * 8, U(c)), memcpy(e + 0xA0, &more, 4);
}
static void SrFrame(BYTE* e) {
    const int n = Rd<int>(e, 0xA0);
    BYTE** list = Rd<BYTE**>(e, 0xA8);
    for (int i = 0; i < n; ++i) {
        BYTE* c = list[i];
        if (Rd<BYTE*>(c, 0) != g_img + kChainVtable || !c[0xC9]) continue;
        g_sr_drawn += c[0xC8] && e == g_sr_his;
        c[0xCA] = c[0xC8], c[0xC8] = 0;
    }
}

static void StreamsRehearsal(BYTE* img) {
    g_img = img;
    Streams& s = g_streams;
    Piece* const keep_mine = g_my_piece;
    Stream* const keep_stream = g_my_stream;
    const bool keep_apart = g_apart;
    g_my_piece = g_items.piece, g_my_stream = s.his, g_apart = false;
    Piece &q = g_items.piece[kPieces - 1], &q2 = g_items.piece[kPieces - 2];
    static BYTE keep_q[sizeof(Piece)], keep_q2[sizeof(Piece)];
    memcpy(keep_q, &q, sizeof(Piece)), memcpy(keep_q2, &q2, sizeof(Piece));
    memset(static_cast<void*>(&q), 0, sizeof(Piece)), memset(static_cast<void*>(&q2), 0, sizeof(Piece));
    InterlockedExchange(&g_event_count, 0);

    Put(g_sr_gun, 0, U(img + kWeaponVtable)), Put(g_sr_gun, 0x98, 0x8000003), Put(g_sr_gun, 0x80, U(g_sr_sam)), Put(g_sr_sam, 0x88, U(g_sr_gun));
    for (BYTE* kid : {g_sr_kid[0], g_sr_kid[1], g_sr_kid[2]}) Put(kid, 0, U(img + 0x3119BC8)), Put(kid, 0x98, 0x8000003), Put(kid, 0x80, U(g_sr_gun));
    Put(g_sr_gun, 0x88, U(g_sr_kid[0])), Put(g_sr_kid[0], 0x90, U(g_sr_kid[1])), Put(g_sr_kid[1], 0x90, U(g_sr_kid[2]));
    Put(g_sr_made_from, 0x10, 0x11223344AABBCCDDull), Put(g_sr_held, 0x20, U(g_sr_made_from)), Put(g_sr_link, 0, U(g_sr_held)), Put(g_sr_link, 8, 0x80ull << 52);
    Put(g_sr_kid[0], 0x68, U(g_sr_link));
    const float number[2] = {0.25f, 1.5f};
    Put(g_sr_tube, 0, U(img + kTubeVtable)), g_sr_tube[0x1608] = 1, g_sr_tube[0x160A] = 1, memcpy(g_sr_tube + 0x16A8, &number[0], 4), memcpy(g_sr_tube + 0x1788, &number[1], 4);
    Put(g_sr_sub, 0, U(img + 0x3393460)), Put(g_sr_tube, 0x178, U(g_sr_sub));
    Put(g_sr_chain[4], 0, U(img + kChainVtable));
    SrList(g_sr_kid[0], 0, {g_sr_tube, g_sr_chain[4]});
    static Frame f;
    memset(static_cast<void*>(&f), 0, offsetof(Frame, joint));
    f.qpc = Clock(), f.items = 2, f.item[0].slot = kPieces - 1, f.item[0].id = 7, f.item[1].slot = kPieces - 2, f.item[1].id = 8;
    q.used = true, q.id = 7, q.source = g_sr_gun, q2.used = true, q2.id = 8, q2.source = g_sr_kid[1];

    {
        LONG said = g_events_written;
        s.unshowns = 0;
        RecordStreams(g_sr_sam, &f);
        Check(g_events_written == said + 3 && SrSaid(said, "object +3119BC8, model +0, drawn 1, made from DDCCBBAA, 2 parts: +3392BC8 +338D0C8") == 1 &&
                  SrSaid(said, "asked 1, was 0, armed 1, numbers 0.250 1.500, its first piece +3393460") == 1 && SrSaid(said, "made from 00000000, 0 parts") == 1,
              "streams: a thing on my weapon that the other PC is not shown is named in the log with what it is made of, and one he is shown is not");
        const bool named = g_events_written == said + 3;
        said = g_events_written, RecordStreams(g_sr_sam, &f), RecordStreams(g_sr_sam, &f);
        Check(named && g_events_written == said && s.unshowns == 2, "streams: each kind of them once, however long it hangs there");
        g_sr_tube[0x1608] = 0, RecordStreams(g_sr_sam, &f), RecordStreams(g_sr_sam, &f);
        const bool idle = g_events_written == said + 2 && SrSaid(said, "asked 0, was 0, armed 1") == 1 && s.unshowns == 3;
        g_sr_tube[0x1609] = 1, RecordStreams(g_sr_sam, &f), g_sr_tube[0x1609] = 0, g_sr_tube[0x1608] = 1, RecordStreams(g_sr_sam, &f);
        const bool same_again = g_events_written == said + 2;
        Put(g_sr_kid[2], 0x98, 0x8000001), RecordStreams(g_sr_sam, &f), RecordStreams(g_sr_sam, &f), Put(g_sr_kid[2], 0x98, 0x8000003);
        Check(named && idle && same_again && g_events_written == said + 3 && SrSaid(said, "drawn 0, made from 00000000, 0 parts") == 1 && s.unshowns == 4,
              "streams: such a thing is named once more when it is first seen pouring or not pouring, drawn or hidden");
        for (BYTE* e : {g_sr_bare[0], g_sr_bare[1]}) Put(e, 0, U(img + (e == g_sr_bare[0] ? kWeaponVtable : 0x33808D8))), Put(e, 0x98, 0x8000003);
        Put(g_sr_bare[0], 0x80, U(g_sr_sam)), Put(g_sr_bare[0], 0x88, U(g_sr_bare[1])), Put(g_sr_bare[1], 0x80, U(g_sr_bare[0])), Put(g_sr_gun, 0x90, U(g_sr_bare[0]));
        said = g_events_written, RecordStreams(g_sr_sam, &f), RecordStreams(g_sr_sam, &f);
        Check(named && g_events_written == said + 2 && SrSaid(said, "a weapon of mine that the other PC is not shown: object +33B1500") == 1 &&
                  SrSaid(said, "a thing on my weapon that the other PC is not shown: object +33808D8, model +0, drawn 1, made from 00000000, 0 parts") == 1,
              "streams: a weapon of mine that is itself not shown is named too, with what hangs on it");
        {
            static BYTE sr_model[0x20];
            Put(sr_model, 0, U(img + 0x3119BC8));
            Put(g_sr_bare[0], 0xC8, U(sr_model)), Put(g_sr_bare[0], 0x98, 0x8000001), s.unshowns = 0;
            said = g_events_written, RecordStreams(g_sr_sam, &f);
            const bool gear_passed = SrSaid(said, "a weapon of mine that the other PC is not shown") == 0 && SrSaid(said, "object +33808D8") == 1;
            Put(g_sr_bare[0], 0xC8, 0), s.unshowns = 0;
            said = g_events_written, RecordStreams(g_sr_sam, &f);
            Check(gear_passed && SrSaid(said, "a weapon of mine that the other PC is not shown: object +33B1500, model +0, drawn 0") == 1 && kUnshown >= 64,
                  "streams: a hidden weapon with a model (one that is put away) takes no place in the list of named kinds, what hangs on it is still named, and one without a model is named as before");
            Put(g_sr_bare[0], 0x98, 0x8000003), s.unshowns = 0;
        }
        Put(g_sr_gun, 0x90, 0), said = g_events_written;
        Put(g_sr_gun, 0, U(img + 0x3119BC8)), s.unshowns = 0, RecordStreams(g_sr_sam, &f), Put(g_sr_gun, 0, U(img + kWeaponVtable));
        Check(named && g_events_written == said && s.unshowns == 0, "streams: what hangs on a thing that is no weapon is not looked at");
        s.unshowns = kUnshown, RecordStreams(g_sr_sam, &f);
        Check(named && g_events_written == said && s.unshowns == kUnshown, "streams: when the list of named kinds is full, nothing more is named and nothing is written past it");
        s.unshowns = 0;
    }

    StandIn(kAddPart, reinterpret_cast<const void*>(&SrAdd));
    const LONG64 hz = g_echo.freq, tick = hz / 60;
    LONG64 now = Clock();
    BYTE *const mine = g_sr_chain[3], *const recipe = g_sr_recipe[0], *const no_flame = g_sr_recipe[1];
    const int one = 1;
    const float muzzle[3] = {0.1f, 0.9f, 0.2f}, forward[3] = {0, 1, 0};
    float turn = 0.5f;
    Put(recipe, 0, U(img + kChainRecipe)), memcpy(recipe + 8, &one, 4), Put(recipe, 0x10, 0x5EED0001F1A3E000ull), Put(recipe, 0x18, 0x77);
    Put(no_flame, 0, U(img + kChainVtable)), memcpy(no_flame + 8, &one, 4), Put(no_flame, 0x10, 0x5EED0002F1A3E000ull), Put(no_flame, 0x18, 0x78);
    memset(mine, 0, 0xD0), Put(mine, 0, U(img + kChainVtable)), Put(mine, 0x30, U(recipe)), mine[0xC9] = 1;
    SrList(g_sr_gun, 1, {mine}), SrList(g_sr_his, 2, {});
    Put(g_sr_his, 0, U(img + 0x3119BC8)), Put(g_sr_his, 0x98, 0x8000003);
    q.entity = g_sr_his, q.weak.target = g_sr_his + 0x20, q.shown = true, q.set = 1;
    auto near3 = [](const float* a, const float* b, float most) { return fabsf(a[0] - b[0]) < most && fabsf(a[1] - b[1]) < most && fabsf(a[2] - b[2]) < most; };
    auto used = [&] {
        int n = 0;
        for (const Stream& o : s.his) n += o.used;
        return n;
    };
    auto forget = [&] { memset(static_cast<void*>(s.his), 0, sizeof(s.his)); };
    auto fire = [&] {
        const double base[3] = {100, 50, 2};
        TPlace(g_sr_gun, base[0], base[1], base[2], turn);
        const float* r = reinterpret_cast<const float*>(g_sr_gun + 0x100);
        float p[4], w[4];
        for (int j = 0; j < 3; ++j) p[j] = static_cast<float>(base[j] + muzzle[0] * r[j] + muzzle[1] * r[3 + j] + muzzle[2] * r[6 + j]), w[j] = r[3 + j];
        p[3] = p[2], w[3] = w[2];
        memcpy(mine + 0x50, p, 16), memcpy(mine + 0x60, w, 16), mine[0xC8] = 1;
    };
    auto record = [&] { f.qpc = now, RecordStreams(g_sr_sam, &f); };
    auto frame = [&](bool firing, bool eaten_first) {
        now += tick;
        if (firing) fire();
        if (eaten_first) SrFrame(g_sr_gun);
        record();
        if (!eaten_first) SrFrame(g_sr_gun);
    };
    auto his_at = [&](double x, double y, double z, float a) {
        static BYTE at[0x300];
        TPlace(at, x, y, z, a), memcpy(q.place, at + 0xE8, 0x40);
    };
    auto show = [&](LONG64 t) { PlayStreams(t), SrFrame(g_sr_his); };
    auto burst = [&](int i, LONG64 from, LONG64 till) -> Stream& {
        Stream& n = s.his[i];
        memset(static_cast<void*>(&n), 0, sizeof(n));
        n.used = true, n.recipe = IdOf(recipe), n.slot = kPieces - 1, n.wearer = 7, n.from = from, n.till = till, n.way[1] = 1;
        memcpy(n.at, muzzle, 12);
        return n;
    };
    Check(s.flames, "flames: the game's code is as read (the part, its recipe, what its update eats, what the weapon writes)");
    forget();
    Stream& b = s.his[0];
    frame(true, false);
    const LONG64 began = now;
    const bool first = s.noted == 1 && b.used && b.running && b.from == now && b.till > now && b.slot == kPieces - 1 && b.wearer == 7 && b.recipe == IdOf(recipe) &&
                       near3(b.at, muzzle, 1e-3f) && near3(b.way, forward, 1e-3f);
    Check(first, "flames: when my flamethrower fires a burst is noted: on which item, made from what, and where the flame leaves the weapon, seen from the weapon");
    bool one_burst = true;
    for (int i = 0; i < 40; ++i) turn += 0.05f, frame(true, i % 2 == 0), one_burst = one_burst && s.noted == 1 && b.running && b.till > now && b.from == began && near3(b.at, muzzle, 0.04f);
    Check(first && one_burst && used() == 1, "flames: it stays one burst for as long as the trigger is held, whether the game has already eaten this frame's request or not, and however Sam turns");
    frame(false, true);
    const LONG64 ended = now;
    const bool over = !b.running && b.used && b.till == ended && s.noted == 1;
    frame(false, true), frame(false, false);
    now += hz / 2, frame(true, true);
    const bool again = s.noted == 2 && used() == 2 && s.his[1].running && s.his[1].from == now && b.till == ended;
    frame(false, true);
    Check(over && again && !s.his[1].running, "flames: letting go ends the burst at that moment, and pulling the trigger again is a new one");

    his_at(300, -20, 5, -1.1f);
    float want_p[3], want_w[3];
    {
        const float* r = reinterpret_cast<const float*>(q.place + 24);
        for (int j = 0; j < 3; ++j) want_p[j] = static_cast<float>(Rd<double>(q.place, j * 8) + muzzle[0] * r[j] + muzzle[1] * r[3 + j] + muzzle[2] * r[6 + j]), want_w[j] = r[3 + j];
    }
    show(began - tick);
    const bool not_yet = g_sr_added == 0 && g_sr_drawn == 0;
    PlayStreams(began + tick);
    BYTE* his = PartWith(g_sr_his, kChainVtable, recipe);
    const bool asked = his && g_sr_added == 1 && his[0xC9] == 1 && his[0xC8] == 1 && near3(reinterpret_cast<const float*>(his + 0x50), want_p, 1e-3f) && Rd<float>(his, 0x5C) == Rd<float>(his, 0x58) &&
                       near3(reinterpret_cast<const float*>(his + 0x60), want_w, 1e-3f) && Rd<float>(his, 0x6C) == Rd<float>(his, 0x68) && !Rd<void*>(his, 0x78) && !Rd<void*>(his, 0x80);
    SrFrame(g_sr_his);
    const bool eaten = his && !his[0xC8] && his[0xCA] && g_sr_drawn == 1;
    int steps = 0;
    for (LONG64 t = began + 2 * tick; t < ended; t += tick) show(t), ++steps;
    const bool every_step = g_sr_drawn == 1 + steps && g_sr_added == 1 && steps > 30;
    show(ended), show(ended + tick);
    Check(not_yet && asked, "flames: on his weapon the game's own part is added once and armed, and asked to draw at the muzzle of HIS weapon, the way it points; what it hits is told to nobody");
    Check(asked && eaten && every_step && g_sr_drawn == 1 + steps && his && !his[0xC8] && !his[0xCA],
          "flames: the game eats the request in every frame, so it is asked anew in every step for as long as his Sam fires in what is shown, and then no more");
    {
        const LONG taken = s.taken;
        forget(), burst(0, now, now + 100 * tick);
        PlayStreams(now + tick), PlayStreams(now + 2 * tick), PlayStreams(now + 3 * tick);
        const bool never = s.taken == taken;
        SrFrame(g_sr_his), show(now + 4 * tick), show(now + 5 * tick);
        Check(every_step && taken == steps && never && s.taken == taken + 2, "flames: the log counts how many of the requests the game's own update took, and none when that update never runs");
        show(now + 6 * tick), forget();
    }
    {
        forget(), burst(0, now, now + 100 * tick);
        LONG64 t = now;
        const int drawn = g_sr_drawn;
        const LONG hidden_before = s.hidden;
        q.shown = false, show(t += tick);
        const bool hidden = g_sr_drawn == drawn && s.hidden == hidden_before + 1;
        q.shown = true, show(t += tick);
        const bool back = g_sr_drawn == drawn + 1;
        q.id = 9, show(t += tick), q.id = 7;
        Check(hidden && back && g_sr_drawn == drawn + 1, "flames: while his weapon is not shown, or another item has its place, nothing is asked of the game; when it is shown again it burns again");
        q.weak.target = nullptr, show(t += tick);
        const bool gone = g_sr_drawn == drawn + 1 && g_sr_added == 1;
        SrList(g_sr_his, 2, {}), q.weak.target = g_sr_his + 0x20, show(t += tick);
        Check(hidden && back && gone && g_sr_added == 2 && g_sr_drawn == drawn + 2, "flames: when he goes the part goes with his weapon, and when he is back his new weapon gets it anew");
        const LONG64 bits = g_echo.s.bits0;
        g_his_stands = true, show(t += tick), g_his_stands = false;
        const bool his_pause = g_sr_drawn == drawn + 2;
        g_echo.s.bits0 |= kStandBits, show(t += tick), g_echo.s.bits0 = bits;
        const bool my_pause = g_sr_drawn == drawn + 2;
        show(t += tick);
        Check(his_pause && my_pause && g_sr_drawn == drawn + 3, "flames: in a pause of his game or of mine nothing is asked (a Sam who stands still does not go on burning), and afterwards it burns on");
    }
    {
        forget();
        for (int i = 0; i < kStreams; ++i) {
            Stream& n = burst(i, now - hz, now + hz);
            n.running = true, n.source = g_sr_sub, n.seen = now;
        }
        const LONG full = s.full, noted = s.noted;
        const LONG64 from = now - hz;
        frame(true, true);
        bool untouched = s.full == full + 1 && s.noted == noted && used() == kStreams;
        for (const Stream& o : s.his) untouched = untouched && o.from == from && o.recipe == IdOf(recipe) && !o.running && o.till == now;
        now += 7 * hz, frame(true, true);
        Check(untouched && s.noted == noted + 1 && used() == 1 && s.his[0].source == mine,
              "flames: when all places are taken a new burst is left out and counted and nothing is written over; a place is free again six seconds after its burst ended");
        frame(false, true);
    }
    {
        forget();
        frame(true, true);
        const LONG64 from = now;
        frame(false, true);
        Stream& g = s.his[0];
        const bool noted = g.used && !g.running && g.from == from && g.till == now && g.till > g.from;
        const int drawn = g_sr_drawn;
        show(from - tick);
        const bool before = g_sr_drawn == drawn;
        show(g.till + tick), show(g.till + 2 * tick);
        const bool once = g_sr_drawn == drawn + 1 && g.begun;
        g.begun = false, show(g.till + 2 * hz);
        Check(noted && before && once && g_sr_drawn == drawn + 1, "flames: a burst that began and ended between two of my steps is still drawn once, and one that was over long ago is not drawn late");
    }
    {
        forget();
        const LONG noted = s.noted;
        now += tick, fire(), record(), record();
        const bool recorded_once = s.noted == noted + 1 && used() == 1;
        burst(1, s.his[0].from, s.his[0].till);
        const int added = g_sr_added, drawn = g_sr_drawn;
        PlayStreams(s.his[0].from + 1), PlayStreams(s.his[0].from + 1), SrFrame(g_sr_his);
        Check(recorded_once && g_sr_added == added && g_sr_drawn == drawn + 1 && Rd<int>(g_sr_his, 0xA0) == 1,
              "flames: a frame recorded twice is one burst, and a burst named twice or shown twice in one step is still one part and one flame");
        SrFrame(g_sr_gun), frame(false, true), frame(false, true);
    }
    {
        his = PartWith(g_sr_his, kChainVtable, recipe);
        const LONG noted = s.noted;
        if (his) his[0xC8] = his[0xCA] = 1;
        now += tick, record();
        bool running = false;
        for (const Stream& o : s.his) running = running || (o.used && o.running);
        Check(his && s.noted == noted && !running, "flames: the part on HIS weapon is never taken for mine: only the items of my own Sam are looked at");
        if (his) his[0xC8] = his[0xCA] = 0;
    }
    {
        static Tables tb;
        SetTables(&tb, Played());
        const Table& t14 = tb.table[14];
        Stream good = burst(15, now, now + hz);
        s.his[15].used = false;
        const bool wired = tb.tables >= 19 && t14.first == reinterpret_cast<BYTE*>(s.his) && t14.slots == kStreams && t14.stride == static_cast<int>(sizeof(Stream)) &&
                           t14.good(t14, reinterpret_cast<const BYTE*>(&good));
        auto bad = [&](void (*change)(Stream&)) {
            Stream n = good;
            change(n);
            return wired && !t14.good(t14, reinterpret_cast<const BYTE*>(&n));
        };
        const bool refused = bad([](Stream& n) { n.recipe = {}; }) && bad([](Stream& n) { n.slot = kPieces; }) && bad([](Stream& n) { n.slot = -1; }) && bad([](Stream& n) { n.wearer = 0; }) &&
                             bad([](Stream& n) { n.from = 0; }) && bad([](Stream& n) { n.till = n.from - 1; }) && bad([](Stream& n) { n.till = 0; }) && bad([](Stream& n) { n.at[1] = nanf(""); }) &&
                             bad([](Stream& n) { n.at[0] = 500; }) && bad([](Stream& n) { n.way[1] = 0; }) && bad([](Stream& n) { n.way[2] = 40; }) && bad([](Stream& n) { n.way[0] = nanf(""); });
        Check(wired && refused, "flames: a burst from the other PC that makes no sense is refused: no recipe, no such item, no time, an end before its start, a place or a way beyond any sense");
        static LsSide from_pc, to_pc;
        static Stream sent[kStreams], got[kStreams];
        LsMake(&from_pc), LsMake(&to_pc);
        from_pc.set.streams = sent, to_pc.set.streams = got;
        SetTables(&from_pc.tables, from_pc.set), SetTables(&to_pc.tables, to_pc.set);
        const LONG64 later = 12345, close = hz / 100000 + 2;
        auto deliver = [&] {
            bool taken = true;
            SendTables(&from_pc.tables, &from_pc.courier);
            for (uint32_t n = from_pc.courier.oldest; n != from_pc.courier.next; ++n)
                taken = TakeParcel(&to_pc.tables, from_pc.courier.out[n % kParcels].data, from_pc.courier.out[n % kParcels].bytes, later) && taken;
            from_pc.courier.oldest = from_pc.courier.next;
            return taken;
        };
        sent[3] = good, sent[3].source = mine, sent[3].running = true, sent[3].seen = now, got[3].begun = true, got[3].source = mine;
        const bool there = deliver() && got[3].used && !got[3].source && !got[3].running && !got[3].begun && got[3].recipe == good.recipe && got[3].slot == good.slot && got[3].wearer == good.wearer &&
                           llabs(got[3].from - (good.from + later)) <= close && llabs(got[3].till - (good.till + later)) <= close && !memcmp(got[3].at, good.at, 24);
        got[3].begun = true, sent[3].till += hz;
        const bool longer = deliver() && got[3].used && got[3].begun && llabs(got[3].till - (sent[3].till + later)) <= close && llabs(got[3].from - (good.from + later)) <= close;
        sent[3].used = false;
        const bool taken_back = deliver() && !got[3].used;
        sent[3] = good, sent[3].slot = 4000;
        const int refused_before = to_pc.tables.refused;
        deliver();
        Check(there && longer && taken_back && !got[3].used && to_pc.tables.refused == refused_before + 1,
              "flames: a burst reaches the other PC with its times in that PC's clock, a later end follows without starting it anew, its end takes it away, and nonsense is not shown");
    }
    {
        forget(), SrList(g_sr_his, 2, {});
        Stream& w = burst(0, now, now + hz);
        const int added = g_sr_added;
        const LONG wrong = s.wrong_kind, unknown = s.unknown, refused = s.refused;
        w.recipe = Name(no_flame);
        show(now + tick), show(now + 2 * tick);
        const bool no_flame_left_out = s.wrong_kind == wrong + 1 && g_sr_added == added && g_sr_wrong == 0;
        BYTE* const manager = Global(kStreamingManager);
        SetGlobal(kStreamingManager, nullptr);
        w.recipe = Id{0x5EED0003F1A3E000ull, 0x79}, w.told = false;
        show(now + 3 * tick), show(now + 4 * tick);
        SetGlobal(kStreamingManager, manager);
        const bool stranger_left_out = s.unknown == unknown + 1 && g_sr_added == added;
        w.recipe = IdOf(recipe), w.told = false, g_sr_refuse = 100;
        for (int i = 0; i < 20; ++i) show(now + (5 + i) * tick);
        const bool gave_up = s.refused == refused + 6 && g_sr_refuse == 94 && g_sr_added == added;
        g_sr_refuse = 0, show(now + 26 * tick);
        Check(no_flame_left_out && stranger_left_out && gave_up && g_sr_added == added && g_sr_wrong == 0,
              "flames: a recipe that is no flame, one this PC does not have, and a part the game does not make: nothing is added, each is counted, and after six refusals it is not tried again");
        s.refused = refused;
        show(now + 27 * tick);
        const LONG64 ahead = g_time_ahead;
        forget(), g_time_ahead += 5 * hz, PlayStreams(now);
        const IdEntry* kept = IdSlot(IdOf(recipe));
        Check(g_sr_added == added + 1 && kept && kept->what == recipe && Clock() - kept->asked < hz,
              "flames: what the part on his weapon is made from stays asked for while the part is there (its file is not given back under it)");
        g_time_ahead = ahead;
    }
    {
        forget(), s.unshowns = 0, Put(g_sr_kid[0], 0xA8, 0x10);
        const LONG noted = s.noted;
        frame(true, true);
        const bool off = s.look_dead == 1 && !s.rec_dead && s.noted == noted + 1 && s.his[0].running;
        Put(g_sr_kid[0], 0xA8, U(g_sr_list[0]));
        const LONG said = g_events_written;
        frame(true, true), frame(false, true);
        Check(off && g_events_written == said && s.his[0].used && !s.his[0].running && s.noted == noted + 1,
              "streams: a fault while my weapons are looked through switches only that look off; my flames are told as before");
        s.look_dead = 0, s.unshowns = 0;
    }
    {
        forget(), burst(0, now, now + hz);
        Put(g_sr_his, 0xA8, 0x10);
        Guarded(&s.dead, "his flames", [&] { PlayStreams(now + tick); });
        const bool off = s.dead == 1;
        Put(g_sr_his, 0xA8, U(g_sr_list[2]));
        const int drawn = g_sr_drawn;
        Guarded(&s.dead, "his flames", [&] { PlayStreams(now + 2 * tick); }), SrFrame(g_sr_his);
        forget();
        const LONG noted = s.noted;
        frame(true, true);
        Check(off && g_sr_drawn == drawn && s.noted == noted + 1, "flames: a fault while his flame is asked for switches only his flames off; mine are still told");
        s.dead = 0, frame(false, true), forget();
    }

    {
        BYTE* const at = img + kChainUpdate + 0x12;
        const bool hooked = s.on && img[kMaserHit] == 0xE9;
        DWORD old = 0, unused = 0;
        VirtualProtect(at, 1, PAGE_EXECUTE_READWRITE, &old);
        *at ^= 1, PrepareStreams(g_echo.page);
        const bool off = !s.flames && s.on && img[kMaserHit] == 0xE9;
        const LONG noted = s.noted;
        const int added = g_sr_added, drawn = g_sr_drawn;
        forget(), SrList(g_sr_his, 2, {}), frame(true, true), frame(true, true);
        const bool nothing_told = s.noted == noted && used() == 0;
        burst(0, now, now + hz), show(now + tick), show(now + 2 * tick);
        const bool nothing_asked = g_sr_added == added && g_sr_drawn == drawn;
        *at ^= 1, PrepareStreams(g_echo.page);
        VirtualProtect(at, 1, old, &unused);
        show(now + 3 * tick), frame(false, true);
        Check(hooked && off && nothing_told && nothing_asked && s.flames && s.on && g_sr_added == added + 1 && g_sr_drawn == drawn + 1,
              "flames: in a game whose code is not as read they stay off, mine and his, without touching the maser's hook; with the code as read they work");
        forget();
    }
    {
        void (*const log_was)(const char*, ...) = g_log_now;
        char mine_said[160], his_said[260], rest[160];
        sprintf_s(mine_said, "streams: flames of mine noted %ld (steps without a free place %ld, without an id %ld, at no sane place %ld) |", s.noted, s.full, s.nameless, s.odd);
        sprintf_s(his_said, "| his: parts added %ld (the game made none %ld), steps asked to draw %ld (the game's update took %ld of them), steps his weapon was not shown %ld, not on this PC %ld, no flame %ld |",
                  s.added, s.refused, s.lit, s.taken, s.hidden, s.unknown, s.wrong_kind);
        sprintf_s(rest, "| unshown kinds of things on my weapons named above %d | ends of my maser's beam noted %ld", s.unshowns, s.hits);
        g_log_now = SrHear, LogStreams();
        const bool plain = strstr(g_sr_line, mine_said) == g_sr_line && strstr(g_sr_line, his_said) && strstr(g_sr_line, rest) && s.noted > 5 && s.added > 2 && s.lit > 40 && s.taken > 30 && s.hidden > 2;
        s.dead = s.hit_dead = s.look_dead = s.rec_dead = 1, LogStreams();
        const bool faults = strstr(g_sr_line, "streams (MINE OFF AFTER A FAULT): flames") == g_sr_line && strstr(g_sr_line, "no flame") && strstr(g_sr_line, " OFF AFTER A FAULT | unshown") &&
                            strstr(g_sr_line, "named above") && strstr(g_sr_line, " (OFF AFTER A FAULT) | ends") && strstr(g_sr_line, "beam noted OFF AFTER A FAULT ");
        s.dead = s.hit_dead = s.look_dead = s.rec_dead = 0;
        const bool flames = s.flames, on = s.on;
        s.flames = s.on = false, LogStreams(), s.flames = flames, s.on = on, g_log_now = log_was;
        Check(plain && faults && strstr(g_sr_line, "streams OFF (BYTES DIFFER): flames") == g_sr_line && strstr(g_sr_line, "beam noted OFF (BYTES DIFFER) "),
              "streams: the log's line has every count at its place, and says which part is off after a fault or because the game's bytes differ");
    }
    memcpy(static_cast<void*>(&q), keep_q, sizeof(Piece)), memcpy(static_cast<void*>(&q2), keep_q2, sizeof(Piece));
    g_my_piece = keep_mine, g_my_stream = keep_stream, g_apart = keep_apart;
}

static int g_sr_maser = 0;
static bool g_sr_as_bullet = false;
static void OMaser(BYTE*, void*) { ++g_sr_maser, g_sr_as_bullet = t_bullet, StartImpactHook(nullptr, g_w_data); }
static void MaserRehearsal(BYTE* d, BYTE* effect) {
    Streams& s = g_streams;
    const void *keep = s.hit.call_original, *fn = reinterpret_cast<const void*>(&OMaser);
    memcpy(&s.hit.call_original, &fn, 8);
    static BYTE part[0x900], gun[0x100], other[0x100], hit[0x60];
    const float far_off = 380.0f;
    BYTE keep_at[4];
    BYTE* const keep_who = g_w_who;
    memcpy(keep_at, d + 0x50, 4), memcpy(d + 0x50, &far_off, 4);
    g_w_who = effect;
    const bool listened = Listening();
    LONG count = g_steps.written;
    const LONG noted = s.hits;
    Put(gun, 0x80, 0), Put(part, 0x50, U(gun)), MaserHitHook(part, hit), Put(part, 0x50, 0), MaserHitHook(part, hit);
    Check(listened && g_sr_maser == 2 && g_steps.written == count && s.hits == noted && !t_bullet,
          "maser: where an enemy's beam ends, or the beam of a part without a weapon, nothing is taken; the game's own code runs all the same");
    Put(gun, 0x80, U(g_tsam.e)), Put(part, 0x50, U(gun)), MaserHitHook(part, hit);
    Check(g_sr_maser == 3 && g_steps.written == count + 1 && g_steps.ring[count % kSteps].kind == kOneTime && g_sr_as_bullet && !t_bullet && s.hits == noted + 1,
          "maser: where the beam of MY maser ends is told like a bullet's hit, once, 80 m away too, and only for the length of that call");
    {
        const LONG far_before = g_steps.far_shots;
        g_w_who = nullptr, count = g_steps.written, MaserHitHook(part, hit), g_w_who = effect;
        Check(g_steps.written == count + 1 && g_steps.far_shots == far_before + 1, "maser: an end that my own game shows nothing for (too far from my camera) is told all the same, once");
        count = g_steps.written, MaserHitHook(part, hit), MaserHitHook(part, hit);
        Check(g_steps.written == count + 2, "maser: two discharges in one step are two hits (the game asks once per discharge, 2022029)");
    }
    {
        Piece& q = g_items.piece[kPieces - 1];
        BYTE *const keep_entity = q.entity, *const keep_body = g_body.entity;
        q.entity = other, Put(part, 0x50, U(other)), count = g_steps.written, MaserHitHook(part, hit), q.entity = keep_entity;
        const bool piece = g_steps.written == count && !g_sr_as_bullet;
        g_body.entity = other, MaserHitHook(part, hit), g_body.entity = keep_body;
        Check(piece && g_steps.written == count && !g_sr_as_bullet, "maser: a weapon that is a piece of HIS, or his body itself, is not mine: nothing is told back");
        Put(part, 0x50, U(gun));
    }
    {
        const LONG was_off = g_echo.off;
        int calls = g_sr_maser;
        count = g_steps.written;
        InterlockedExchange(&g_echo.off, 1), MaserHitHook(part, hit), InterlockedExchange(&g_echo.off, was_off);
        Check(g_steps.written == count && g_sr_maser == calls + 1 && !g_sr_as_bullet, "maser: with the test switched off nothing is taken, and the game's code still runs");
        calls = g_sr_maser;
        MaserHitHook(reinterpret_cast<BYTE*>(0x10), hit);
        const bool off = s.hit_dead == 1 && g_sr_maser == calls + 1 && !t_bullet;
        MaserHitHook(part, hit);
        const bool stays_off = g_sr_maser == calls + 2 && g_steps.written == count && !g_sr_as_bullet;
        s.hit_dead = 0, MaserHitHook(part, hit);
        Check(off && stays_off && g_steps.written == count + 1, "maser: a fault while asking whose beam it is switches only this off; the game's own code still runs, then and after");
    }
    memcpy(d + 0x50, keep_at, 4), g_w_who = keep_who, memcpy(&s.hit.call_original, &keep, 8);
}
