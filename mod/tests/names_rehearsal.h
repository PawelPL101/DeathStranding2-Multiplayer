#pragma once

static BYTE g_nm_feed[0x1000], g_nm_holder[0x20], g_nm_time[0x100];
static char g_nm_text[8][160];
static int g_nm_made = 0, g_nm_freed = 0, g_nm_asked = 0;
static const char* g_nm_steam = nullptr;
static void NmText(const BYTE** t, const char* s, int n) {
    static BYTE room[8][176];
    BYTE* const r = room[g_nm_made++ % 8];
    const int users = 1;
    memset(r, 0, 176), memcpy(r, &users, 4), memcpy(r + 8, &n, 4), memcpy(r + 16, s, static_cast<size_t>(n)), *t = r + 16;
}
static const char* NmQueued(int i) { return Rd<const char*>(g_nm_feed + 0x30 + i * 40, 0); }

static void NamesRehearsal(BYTE* img) {
    PrepareNames();
    bool on = g_names.on, off = true;
    for (uint32_t at : {0x14CB334u, 0x14CB344u, 0x14CB3AAu, 0x1633625u, 0x14CB378u, 0x14CB3A3u, 0x1633642u, 0x1633657u, 0x163366Du, 0x163538Au}) {
        DWORD old;
        VirtualProtect(img + at, 1, PAGE_EXECUTE_READWRITE, &old), img[at] ^= 1;
        PrepareNames(), off = off && !g_names.on;
        img[at] ^= 1, VirtualProtect(img + at, 1, old, &old);
    }
    PrepareNames();
    Check(on && off && g_names.on, "names: the game's code is as it was read; one byte that differs, and only this part stays off");

    char t[kNameRoom];
    const auto is = [&](const char* in, const char* want) { const bool some = CleanName(t, in); return some == (*want != 0) && !strcmp(t, want) && (!*want || GoodName(t)); };
    Check(is("Sam", "Sam") && is("<b>Sam</b>", "bSam/b") && is("Pawe\xC5\x82 \xE5\xB1\xB1 \xF0\x9F\x98\x80", "Pawe\xC5\x82 \xE5\xB1\xB1 \xF0\x9F\x98\x80") && is("a\tb\nc", "abc") && is("\xFF\xC3Sam\xE5\xB1", "Sam") && is("", "") && is(nullptr, "") &&
              is("<>", "") && is("   ", "") && is("100%s", "100%s"),
          "names: letters of any language stay; marks the feed would read, and bytes that are no text, go");
    char longest[200];
    for (int i = 0; i < 40; ++i) memcpy(longest + i * 4, "\xF0\x9F\x98\x80", 4);
    longest[160] = 0;
    const bool cut = CleanName(t, longest) && strlen(t) == 60 && GoodName(t);
    char bad[4][kNameRoom] = {"<i>", "a\x01", "", "ok"};
    bad[3][40] = 'x';
    char endless[kNameRoom];
    memset(endless, 'a', sizeof(endless));
    Check(cut && !GoodName(bad[0]) && !GoodName(bad[1]) && !GoodName(bad[2]) && !GoodName(bad[3]) && !GoodName(endless), "names: a long one is cut between two letters; one from the line that is not clean is refused");

    const struct { uint32_t at; const void* fn; } locks[] = {{0x2C173C0, reinterpret_cast<const void*>(&TryAcquireSRWLockExclusive)}, {0x2C173E8, reinterpret_cast<const void*>(&AcquireSRWLockExclusive)},
                                                            {0x2C173F0, reinterpret_cast<const void*>(&ReleaseSRWLockExclusive)}};
    BYTE kept_locks[3][8], holder[8], clock[8], make[14], drop[14];
    memcpy(holder, img + kFeedHolder, 8), memcpy(clock, img + 0x623E338, 8), memcpy(make, img + kSetText, 14), memcpy(drop, img + kFreeText, 14);
    for (int i = 0; i < 3; ++i) memcpy(kept_locks[i], img + locks[i].at, 8), SetGlobal(locks[i].at, locks[i].fn);
    StandIn(kSetText, reinterpret_cast<const void*>(&NmText)), StandIn(kFreeText, reinterpret_cast<const void*>(+[](const BYTE**) { ++g_nm_freed; }));
    memset(g_nm_feed, 0, sizeof(g_nm_feed));
    for (int i = 0; i < 100; ++i) Put(g_nm_feed, 0x30 + i * 40, reinterpret_cast<uint64_t>(img + kNoText));
    Put(g_nm_holder, 0x10, reinterpret_cast<uint64_t>(g_nm_feed));
    const double seconds = 12.5;
    memcpy(g_nm_time + 0xD8, &seconds, 8);
    SetGlobal(0x623E338, g_nm_time), SetGlobal(kFeedHolder, nullptr);

    static Names me, he;
    static Tables out, in;
    static Courier way, back;
    static BYTE empty[8];
    for (int k = 0; k < 18; ++k)
        for (Table* x : {&out.table[k], &in.table[k]}) x->first = empty, x->stride = 8, x->slots = 1, x->live = [](const Table&, const BYTE*, int, uint64_t* key) { return *key = 0, false; };
    out.tables = in.tables = 18;
    SetNameTableAt(&out, he.mine, &he), SetNameTableAt(&in, me.his, &me);
    const bool wired = OpenTables(&out) && OpenTables(&in) && out.tables == 19 && in.tables == 19;
    OpenCourier(&way), OpenCourier(&back);
    he.steam = [] { return ++g_nm_asked, g_nm_steam; };
    me.steam = [] { return "Me"; };
    LONG64 now = 3000 * g_echo.freq;
    NamesIn w = {true, true, true, true, now};
    bool sound = true, he_is_in = false;
    const auto run = [&](int steps) {
        for (int s = 0; s < steps; ++s) {
            w.now = now += g_echo.freq / 60;
            NamesStep(he, {false, true, true, he_is_in, now}), NamesStep(me, w);
            SendTables(&out, &way);
            static BYTE packet[4096];
            const int n = PutParcels(&way, now, g_echo.freq / 10, packet, sizeof(packet));
            if (PkAny() % 4) sound = GetParcels(&back, packet, n, false, true) >= 0 && sound;
            while (const Parcel* q = NextParcel(&back)) sound = TakeParcel(&in, q->data, q->bytes, 0) && sound, Opened(&back);
            const int a = PutParcels(&back, now, g_echo.freq / 10, packet, sizeof(packet));
            GetParcels(&way, packet, a, true, false);
        }
    };
    const auto looks = [&](int i, BYTE colour, BYTE sound) {
        const BYTE* const e = g_nm_feed + 0x30 + i * 40;
        return e[0x10] == colour && !e[0x11] && e[0x12] == sound && !e[0x13] && Rd<int>(e, 0x1C) == 1 && !Rd<int>(e, 0x20) && Rd<float>(e, 0x14) == 12.5f && Rd<int>(e, 0xC) == i && !Rd<int>(e, 8);
    };
    const auto queued = [&] { return Rd<int>(g_nm_feed, 0x30 + 0xFA0); };
    run(180);
    Check(wired && sound && g_nm_asked == 3 && he.mine[0].state != 2 && me.mine[0].state == 2 && !me.said, "names: while Steam gives none it is asked once a second, and nothing is said");
    g_nm_steam = "Lou<3";
    run(120);
    const bool came = me.his[0].state == 2 && !strcmp(me.his[0].text, "Lou3");
    Check(came && !me.said && !queued(), "names: his name comes over a line that loses one packet in four; while the game has no feed yet the line waits");
    SetGlobal(kFeedHolder, g_nm_holder);
    w.world = false, run(30);
    const bool quiet = !queued();
    w.world = true, w.in = false, run(60);
    const bool mine_first = !queued();
    w.in = true, run(300);
    const bool coming = queued() == 1 && !strcmp(NmQueued(0), "Lou3 is connecting") && !me.said;
    he_is_in = true, run(300);
    const bool came_in = queued() == 2 && !strcmp(NmQueued(1), "Lou3 has connected");
    Check(mine_first && coming && came_in, "names: he is connecting until he is really in, then he has connected, each once; one who comes in himself reads neither");
    memset(g_nm_feed + 0x30, 0, 0xFA8), me.said = false, me.shown = 0;
    for (int i = 0; i < 100; ++i) Put(g_nm_feed, 0x30 + i * 40, reinterpret_cast<uint64_t>(img + kNoText));
    g_nm_made = g_nm_freed = 0;
    run(300);
    const float at = Rd<float>(g_nm_feed, 0x30 + 0x14);
    Check(quiet && queued() == 1 && !strcmp(NmQueued(0), "Lou3 has connected") && at == 12.5f && me.shown == 1 && g_nm_made == g_nm_freed, "names: once I am in the world the game's own feed gets the line, one time");
    w.open = false, run(5);
    const bool gone = queued() == 2 && !strcmp(NmQueued(1), "Lou3 has disconnected");
    run(300), w.open = true, run(60);
    const auto count = [&](const char* what) { int n = 0; for (int i = 0; i < 100; ++i) n += !strcmp(NmQueued(i), what); return n; };
    Check(gone && queued() == 3 && count("Lou3 has connected") == 2 && count("Lou3 has disconnected") == 1, "names: he left: it is said once, with his name; he came again: that too");
    w.world = false, w.open = false, run(60), me.his[0] = {};
    const bool waits = queued() == 3;
    w.world = true, run(60);
    const bool late = queued() == 4 && count("Lou3 has disconnected") == 2;
    run(120);
    Check(waits && late && queued() == 4, "names: he left while my game loads: said when I am back, although his name is gone with the line");
    Check(looks(0, 5, 3) && looks(1, 2, 6) && looks(2, 5, 3) && looks(3, 2, 6), "names: who came is said in the game's friendly colour with its friendly sound, who left in the warning's red with another sound");
    const bool warned = ShowWarning("Look out") && ShowInFeed("Hello") && queued() == 6;
    Check(warned && looks(4, 2, 5) && !strcmp(NmQueued(4), "Look out") && looks(5, 0, 12) && g_nm_made == g_nm_freed, "names: a warning is red and has a sound of its own; any other line is as before");
    SetGlobal(kFeedHolder, nullptr);
    const bool none = !ShowWarning("Look out") && queued() == 6;
    SetGlobal(kFeedHolder, g_nm_holder);
    Check(none, "names: while the game has no feed a warning is not shown and can be tried again");
    Check(!Rd<uint64_t>(g_nm_feed, 0xFD8), "names: the feed's lock is free afterwards");

    {
        static Names host;
        host = {};
        const int before = queued();
        NamesIn h = {true, true, true, true, now};
        const auto steps = [&](int n) { while (n--) h.now += g_echo.freq / 60, NamesStep(host, h); };
        host.steam = [] { return "Host"; };
        steps(150);
        const bool patient = queued() == before;
        steps(60);
        const bool nameless = queued() == before + 1 && !strcmp(NmQueued(before), "A player is connecting");
        host.his[0].state = 2, strcpy_s(host.his[0].text, "Lou"), steps(60);
        const bool once = queued() == before + 1;
        h.open = false, steps(60);
        Check(patient && nameless && once && queued() == before + 2 && !strcmp(NmQueued(before + 1), "Lou has disconnected"), "names: without a name for three seconds it is a player; he gives up while he connects: that is said too");
    }
    PutBack(img + kSetText, make, 14), PutBack(img + kFreeText, drop, 14);
    for (int i = 0; i < 3; ++i) SetGlobal(locks[i].at, Rd<void*>(kept_locks[i], 0));
    SetGlobal(0x623E338, Rd<void*>(clock, 0)), SetGlobal(kFeedHolder, Rd<void*>(holder, 0));
    g_names = {}, PrepareNames();
    const bool title_was = g_echo.on_title;
    g_names.mine[0].state = 2, strcpy_s(g_names.mine[0].text, "Lou"), g_names.said = true, g_echo.on_title = true, NamesStep(false);
    Check(g_names.on && !g_names.mine[0].state && !g_names.said, "names: on the title screen mine is not told, so nobody reads that I have connected before I am in the world");
    g_echo.on_title = title_was, g_names = {}, PrepareNames();
}
