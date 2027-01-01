#pragma once

struct PnLink { BYTE head[0x10]; Id id; BYTE* thing; int users, wants; };
static_assert(sizeof(PnLink) == 0x30, "as 26D9990 makes it");
static PnLink g_pn_link[4];
static uint64_t* g_pn_holder[256];
static int g_pn_holders, g_pn_asked, g_pn_wrong;
static bool g_pn_ready_seen;
alignas(16) static BYTE g_pn_manager[0x600], g_pn_system[0x100], g_pn_graph[0x140], g_pn_thing[2][0x40];
constexpr uint32_t kPnStands[] = {kRegisterRef, kWantRef, 0x26D9FC0, kDropRef, kResetRef, kFindRoot};
static BYTE g_pn_game[ARRAYSIZE(kPnStands)][14];

static PnLink* PnLinkOf(const uint64_t* h) { return h ? reinterpret_cast<PnLink*>(h[0]) : nullptr; }
static int PnFlag(const uint64_t* h) { return static_cast<int8_t>(static_cast<BYTE>(h[1] >> 52)); }
static void PnSet(uint64_t* h, int flag) { h[1] = (h[1] & 0x800FFFFFFFFFFFFFull) | (static_cast<uint64_t>(static_cast<BYTE>(flag)) << 52); }
static void PnOn(void** ref, const Id& id) {
    if (!*ref) *ref = g_pn_holder[g_pn_holders++ % 256] = static_cast<uint64_t*>(calloc(1, 0x10));
    PnLink* to = nullptr;
    for (PnLink& l : g_pn_link) if (l.users && l.id == id) to = &l;
    for (PnLink& l : g_pn_link) if (!to && !l.users) to = &l, *to = {}, to->id = id;
    uint64_t* const h = static_cast<uint64_t*>(*ref);
    if (!to || h[0]) return void(++g_pn_wrong);
    const GamePath by_id = {reinterpret_cast<const char*>(g_img + kEmptyString), 0xFFFFFFFFu, 0};
    memcpy(to->head, &by_id, sizeof(by_id)), ++to->users, h[0] = reinterpret_cast<uint64_t>(to), h[1] = (h[1] & 0xFFF0000000000000ull) | reinterpret_cast<uint64_t>(g_pn_manager);
}
static void PnRegister(BYTE* m, void** ref, const GamePath* path, const Id* id) {
    g_pn_wrong += m != g_pn_manager || path->text != reinterpret_cast<const char*>(g_img + kEmptyString) || path->hash != 0xFFFFFFFFu;
    ++g_pn_asked, PnOn(ref, *id);
}
static void PnWant(BYTE* m, void** ref, uint8_t want) {
    uint64_t* const h = static_cast<uint64_t*>(*ref);
    PnLink* const l = PnLinkOf(h);
    if (m != g_pn_manager) ++g_pn_wrong;
    if (!l || (PnFlag(h) != 0) == (want != 0)) return;
    if (want) return void(l->wants ? (++l->wants, PnSet(h, -1)) : PnSet(h, 1));
    if (PnFlag(h) < 0 && !--l->wants) l->thing = nullptr;
    PnSet(h, 0);
}
static void PnCopies(BYTE* m, void** ref, BYTE* thing, PnLink* from, uint8_t) {
    if (m != g_pn_manager || from->thing != thing) ++g_pn_wrong;
    PnOn(ref, from->id), PnWant(m, ref, 1);
}
static void PnDrop(BYTE*, void** ref) {
    uint64_t* const h = static_cast<uint64_t*>(*ref);
    PnLink* const l = PnLinkOf(h);
    if (!l) return void(++g_pn_wrong);
    h[0] = 0;
    if (!--l->users) *l = {};
}
static void PnArrives() {
    for (int i = 0; i < g_pn_holders && i < 256; ++i) {
        PnLink* const l = PnLinkOf(g_pn_holder[i]);
        if (!l || PnFlag(g_pn_holder[i]) != 1) continue;
        for (int k = 0; k < 2; ++k) if (kPictureOf[k].id == l->id) l->thing = g_pn_thing[k], ++l->wants, PnSet(g_pn_holder[i], -1);
    }
}
static int PnUsers(int k) { for (const PnLink& l : g_pn_link) if (l.users && l.id == kPictureOf[k].id) return l.users; return 0; }

static MsrNode* PnDetail() { return MsrFind(g_msr_config, 0x02A2749E); }
static const char* PnAbout() { return MsrText(PnDetail(), 0x68F3268F); }
static bool PnPanel(const char* heading, const char* about) { return !strcmp(MsrText(PnDetail(), 0x1B192E51), heading) && !strcmp(PnAbout(), about); }
static int PnSees() {
    const int frame = MsrYes(PnDetail(), 0x1C2B591C), shows = MsrYes(PnDetail(), 0x1546236F);
    if (frame != shows) return -3;
    if (frame != 1) return -1;
    MsrNode* const n = MsrFind(PnDetail(), 0x012C8795);
    const PnLink* const l = n && n->kind == 6 ? PnLinkOf(Rd<uint64_t*>(n->value, 0)) : nullptr;
    return !l || !l->thing ? -2 : l->thing == g_pn_thing[0] ? 0 : l->thing == g_pn_thing[1] ? 1 : 2;
}
static const PnLink* PnInPage() {
    MsrNode* const n = MsrFind(PnDetail(), 0x012C8795);
    return n && n->kind == 6 ? PnLinkOf(Rd<uint64_t*>(n->value, 0)) : nullptr;
}

static void PanelKeeps(BYTE* img) {
    for (int i = 0; i < static_cast<int>(ARRAYSIZE(kPnStands)); ++i) memcpy(g_pn_game[i], img + kPnStands[i], 14);
    PanelPictures& p = g_pictures;
    Check(p.on == kRegionPictures && p.ready == kRegionPictures, "pictures: they are looked at in the game's code only when they are switched on");
    p = {}, p.on = true, PreparePictures();
    g_pn_ready_seen = p.ready;
    int refused = 0;
    constexpr uint32_t bytes[] = {kMscSetPicture + 15, kCopyRef + 15, 0x160C9FD + 3, 0x160C99E + 3, 0x160CC92 + 3, 0x1489CF6 + 3, kWantRef + 20, kRegisterRef + 7, kResetRef + 9};
    for (const uint32_t at : bytes) {
        DWORD old;
        VirtualProtect(img + at, 1, PAGE_EXECUTE_READWRITE, &old), img[at] ^= 1;
        p = {}, p.on = true, PreparePictures(), refused += !p.ready;
        img[at] ^= 1, VirtualProtect(img + at, 1, old, &old);
    }
    p = {}, p.on = false, PreparePictures();
    Check(g_pn_ready_seen && refused == static_cast<int>(ARRAYSIZE(bytes)) && !p.ready, "pictures: the game's bytes are where they were read; one that differs keeps the pictures out, and only them");
    p = {}, PreparePictures();
}

static void PanelInGame(Line& line) {
    alignas(8) static BYTE where[0x100];
    void* const where_was = Global(kAreaCoordinator);
    const auto model_was = g_echo.sam_model;
    const LONG64 bits_was = g_echo.s.bits0;
    const auto at = [&](uint16_t area) { memcpy(where + 0x50, &area, 2), where[0xA8] = 1; };
    SetGlobal(kAreaCoordinator, where), at(100), g_echo.s.bits0 = 0, g_echo.sam_model = g_echo.sam_model ? g_echo.sam_model : g_img;
    const auto shows = [&](int place) { PlayersStep(true), MsrTab(1), MsrFrame(), MsrTab(0), MsrFrame(), MsrMove(place), MsrFrame(); };
    const int64_t out = line.bytes_out;
    shows(0);
    const bool mine = PnPanel("Sam", "Host: Sam\nPlayers: 2 / 4\nMexico");
    shows(1);
    const bool his = PnPanel("Lou", "Host: Sam\nPlayers: 2 / 4\nMexico");
    at(200), shows(0);
    const bool moved = PnPanel("Sam", "Host: Sam\nPlayers: 2 / 4\nAustralia");
    if (!mine || !his || !moved) printf("      (%s)\n", PnAbout());
    at(600), shows(0);
    const bool other = PnPanel("Sam", "Host: Sam\nPlayers: 2 / 4");
    at(100), PlayersStep(false), MsrFrame();
    const bool no_world = PnPanel("Sam", "Host: Sam\nPlayers: 2 / 4");
    Check(mine && his && moved && other && no_world && line.bytes_out == out, "panel: in the pause menu every player's line shows whose game it is, how many play and the region; nothing is sent for it");
    line.state = LineState::Calling, shows(0);
    const bool alone = PnPanel("Sam", "Host: Sam\nPlayers: 1 / 4\nMexico");
    line.state = LineState::Open;
    const PlayerName me = g_names.mine[0];
    g_names.mine[0] = {}, shows(0);
    const bool nameless = PnPanel("Lou", "Players: 2 / 4\nMexico");
    g_names.mine[0] = me, PlayersStep(true), MsrTab(1), MsrFrame(), MsrTab(0), MsrFrame();
    PgPress("Lou"), MsrFrame();
    const bool ask = MsrSays(0, {"=Lou", "Back", "Kick"}) && PnPanel("Back", "");
    MsrMove(2), MsrFrame();
    const bool ask_too = PnPanel("Kick", "");
    PgPress("Back"), MsrFrame();
    Check(alone && nameless && ask && ask_too, "panel: a host alone is one player; without a name there is no line for it; Back and Kick have nothing beside them");
    g_pair.wire.pair.role = PairRole::Join, line.his_word = 200u | kWordHere, line.his_word_at = ToMicro(Now()), shows(0);
    const bool guest = PnPanel("Sam", "Host: Lou\nPlayers: 2 / 4\nAustralia");
    line.his_word_at = ToMicro(Now()) - 3 * kSecond, shows(0);
    const bool stale = PnPanel("Sam", "Host: Lou\nPlayers: 2 / 4");
    int unknown = 0;
    for (const uint32_t word : {200u, 200u | kWordHere | kWordMoving, 200u | kWordHere | kWordNoSteps, 0xFFFFu | kWordHere, 700u | kWordHere})
        line.his_word = word, line.his_word_at = ToMicro(Now()), shows(0), unknown += PnPanel("Sam", "Host: Lou\nPlayers: 2 / 4");
    line.state = LineState::Calling, shows(0);
    const bool gone = PnPanel("Sam", "");
    if (!guest || !stale || unknown != 5 || !gone) printf("      (guest %d stale %d unknown %d gone %d: %s)\n", guest, stale, unknown, gone, PnAbout());
    Check(guest && stale && unknown == 5 && gone, "panel: a guest sees the host's name and the host's region, no region while it is not known, and nothing once the host is gone");
    line.state = LineState::Open, line.his_word = 0, line.his_word_at = 0, g_pair.wire.pair.role = PairRole::Host;
    SetGlobal(kAreaCoordinator, where_was), g_echo.sam_model = model_was, g_echo.s.bits0 = bits_was, PlayersStep(true), MsrMove(0), MsrFrame();
}

static void PanelNames() {
    static PrPc host;
    static LanFind find;
    InterlockedExchange(&g_host_loads, 0);
    const uint16_t hp = PrFreePort();
    g_lan_names = {}, strcpy_s(g_lan_names.mine, "Lou"), g_lan_names.about = {200, 1, 2};
    const bool up = PrOpen(&host, PrPair(PairRole::Host, 1, hp, 0, 0), 31, 0x9201) && LfOpen(&find, 0x1108900, 31, {hp});
    const auto run = [&](auto&& done) {
        for (int i = 0; i < 700 && !done(); ++i) FindStep(&find, ToMicro(Now())), LanAsksNames(&find, ToMicro(Now())), PrRun({&host}, 4, [] { return false; });
        return done();
    };
    const auto told = [&](uint16_t region) { return find.count == 1 && !strcmp(find.games[0].name, "Lou") && find.games[0].about.region == region && find.games[0].about.players == 1 && find.games[0].about.most == 2; };
    const bool first = up && run([&] { return told(200); });
    const LONG answers = g_lan_names.told;
    const ULONGLONG until = GetTickCount64() + 1500;
    run([&] { return GetTickCount64() > until; });
    const LONG more = g_lan_names.told - answers;
    AcquireSRWLockExclusive(&host.wire.lock), g_lan_names.about = {100, 1, 2}, ReleaseSRWLockExclusive(&host.wire.lock);
    find.games[0].asked -= 3 * kSecond, g_lan_names.asks = 0;
    const bool again = run([&] { return told(100); });
    if (!first || !again) printf("      (up %d first %d more %ld again %d: region %d, %d of %d)\n", up, first, more, again, find.games[0].about.region, find.games[0].about.players, find.games[0].about.most);
    Check(first && again && !more, "panel: a host's answer carries his region and how many play, and he is asked again every 3 s while the list is open");

    BYTE q[256];
    sockaddr_in from = {};
    const uint32_t a = PrAddress(1);
    from.sin_family = AF_INET, from.sin_port = NetOrder(hp), memcpy(&from.sin_addr, &a, 4);
    char name[kNameRoom] = "Lou";
    const auto answer = [&](GameAbout about) {
        find.games[0].name[0] = 0, find.games[0].about = {};
        NamePacket(q, kMyName, 0x1108900, 31, 0x9201, find.mark, name, &about);
        return LanTakesName(&find, q, kNameBytes, from) && find.games[0].name[0];
    };
    const bool sound = answer({200, 1, 2}) && told(200) && answer({100, 1, 2}) && told(100) && answer({100, 3, 4}) && find.games[0].about.players == 3;
    const bool no_region = answer({600, 1, 2}) && told(0) && answer({0xFFFF, 1, 2}) && told(0) && answer({0, 1, 2}) && told(0);
    const LONG refused = g_lan_names.refused;
    int no = 0;
    for (const GameAbout bad : {GameAbout{200, 0, 2}, GameAbout{200, 3, 2}, GameAbout{200, 1, 0}, GameAbout{200, 1, 5}, GameAbout{200, 255, 255}, GameAbout{200, 5, 5}}) no += !answer(bad) && !find.games[0].about.most;
    Check(sound && no_region && no == 6 && g_lan_names.refused == refused + 6, "panel: an answer whose numbers make no sense is refused whole; a region without a name is taken as not known");
    const auto found = [&](uint64_t mark) { FindPacket(q, kIHost, 0x1108900, 31, mark, find.mark), TakeGame(&find, q, kHelloBytes, from, ToMicro(Now())); };
    answer({200, 1, 2}), find.games[0].asked = 77, found(0x9201);
    const bool kept = told(200) && find.games[0].asked == 77;
    found(0x9299);
    const bool anew = !find.games[0].name[0] && !find.games[0].about.most && !find.games[0].about.region && !find.games[0].asked;
    found(0x9201);
    Check(kept && anew && find.count == 1, "panel: what a host has told stays while he is found again, and goes when it is another host's game at that address");
    const auto old_one = [&](BYTE kind, uint64_t mark, uint64_t to) {
        FindPacket(q, kind, 0x1108900, 31, mark, to), memcpy(q + kHelloBytes, name, kNameRoom);
        const uint64_t zero = 0, check = (memcpy(q + 1, &zero, 8), CheckOf(q, 109, kLineMagic, 0));
        memcpy(q + 1, &check, 8);
    };
    find.games[0].name[0] = 0, find.games[0].about = {}, old_one(kMyName, 0x9201, find.mark);
    const int games = find.count;
    if (!LanTakesName(&find, q, 109, from)) TakeGame(&find, q, 109, from, ToMicro(Now()));
    const bool not_taken = !find.games[0].name[0] && !find.games[0].about.most && find.count == games;
    old_one(kWhoseGame, find.mark, 0x9201), from.sin_port = NetOrder(PrFreePort());
    AcquireSRWLockExclusive(&host.wire.lock);
    const LONG before = g_lan_names.told;
    const int64_t then = ToMicro(Now()) + 10 * kSecond;
    PairTakes(&host.wire, q, 109, from, then);
    const bool not_told = g_lan_names.told == before;
    static BYTE went[256];
    static int went_n;
    went_n = 0;
    const auto out_was = host.wire.f.out;
    host.wire.f.out = [](SOCKET, const char* p, int n, int, const sockaddr*, int) -> int { return memcpy(went, p, static_cast<size_t>(n)), went_n = n; };
    g_lan_names.answered = 0;
    NamePacket(q, kWhoseGame, 0x1108900, 31, find.mark, 0x9201, nullptr), host.wire.last_step = then, PairTakes(&host.wire, q, kNameBytes, from, then);
    GameAbout steps = {}, stands = {};
    const bool same_size = went_n == kNameBytes && kNameBytes == 113;
    memcpy(&steps, went + 109, 4), g_lan_names.answered = 0, host.wire.last_step = then - kSecond, PairTakes(&host.wire, q, kNameBytes, from, then), memcpy(&stands, went + 109, 4);
    host.wire.f.out = out_was;
    ReleaseSRWLockExclusive(&host.wire.lock);
    Check(not_taken && not_told && same_size, "panel: the answer and the question of an older build are left unread; both are 113 bytes now, the answer no longer than the question");
    Check(steps.region == 100 && steps.players == 1 && stands.region == 0 && stands.players == 1, "panel: a host whose game takes no steps tells no region");
    ClosePairWire(&host.wire), CloseFind(&find);

    static Line line;
    Line* const play_was = g_net.play;
    const bool two_was = g_two_pcs;
    const PairGlue pair_was = g_pair;
    FreshLine(&line), g_net.play = &line, g_two_pcs = true, g_pair = PairGlue{}, InitializeSRWLock(&g_pair.wire.lock), g_pair.open = true, g_pair.wire.pair.role = PairRole::Host, g_pair.wire.s = INVALID_SOCKET, g_pair.wire.line = &line;
    g_lan_names = {}, strcpy_s(g_lan_names.mine, "Lou");
    const auto ready = [&](uint32_t word) { g_pair.word = word, LanNameStep(Clock()); return g_lan_names.about; };
    const GameAbout menu = ready(100), mexico = ready(100 | kWordHere), australia = ready(200 | kWordHere | kWordStands), other = ready(800 | kWordHere);
    line.state = LineState::Open;
    const GameAbout both = ready(200 | kWordHere);
    Check(!menu.region && menu.players == 1 && menu.most == kPlayersMost && mexico.region == 100 && australia.region == 200 && !other.region && both.players == 2, "panel: the host tells a region only when he is in a world of Mexico or Australia, and counts the one who is with him");
    g_pair = pair_was, g_net.play = play_was, g_two_pcs = two_was, g_lan_names = {};
}

static void PanelRehearsal(BYTE* img) {
    char text[sizeof(MscRow::about)];
    const auto says = [&](const char* host, GameAbout a, const char* want) { return AboutText(text, host, a), !strcmp(text, want); };
    char longest[kNameRoom];
    memset(longest, 'W', sizeof(longest)), longest[kNameRoom - 1] = 0;
    const bool words = says("Lou", {100, 1, 4}, "Host: Lou\nPlayers: 1 / 4\nMexico") && says("Lou", {200, 2, 4}, "Host: Lou\nPlayers: 2 / 4\nAustralia") && says("Lou", {}, "Host: Lou") && says("", {200, 1, 4}, "Players: 1 / 4\nAustralia") && says(nullptr, {}, "") && says("Lou", {700, 1, 4}, "Host: Lou\nPlayers: 1 / 4");
    AboutText(text, longest, {200, 4, 4});
    Check(words && strstr(text, longest) && strstr(text, "\nPlayers: 4 / 4\nAustralia"), "panel: the text has a line for each thing that is known and none for the rest, also with the longest name");
    PanelNames();

    const auto fill = [](std::initializer_list<LanGame> games) {
        LanLocked([&](LanPage& p) { p.count = 0; for (const LanGame& g : games) p.seen[p.count++] = g; });
    };
    const auto open = [&] { g_msc.dead = 0, MnRun(g_mp.line[kMpOpen], 46), MsrFrame(); return g_msc.ours && g_msc.now == &kLanSource; };
    const auto lit = [](int place) { MsrMove(place), MsrFrame(); };
    const LanGame anna = {PrAddress(1), 1, 1, 1, 0, 1, "Anna", {100, 1, 4}}, ben = {PrAddress(2), 1, 2, 1, 0, 2, "Ben", {200, 1, 4}}, eve = {PrAddress(3), 1, 3, 1, 0, 3, "Eve", {0, 1, 4}},
                  old = {PrAddress(4), 7, 4, 3, 0, 4, "", {}}, quiet = {PrAddress(5), 7, 5, 1, 0, 5, "", {}};
    g_pictures = {}, g_pictures.on = false;
    BYTE keep[ARRAYSIZE(kPnStands)][14];
    for (int i = 0; i < static_cast<int>(ARRAYSIZE(kPnStands)); ++i) memcpy(keep[i], img + kPnStands[i], 14), PutBack(img + kPnStands[i], g_pn_game[i], 14);
    void* const manager_was = Rd<void*>(img, kStreamingManager);
    StandIn(kRegisterRef, MsrFn(&PnRegister)), StandIn(kWantRef, MsrFn(&PnWant)), StandIn(0x26D9FC0, MsrFn(&PnCopies)), StandIn(kDropRef, MsrFn(&PnDrop));
    static struct { Id id; BYTE* file; uint32_t hash, pad; } place[64];
    int room = 8;
    const auto mixed = [](const Id& id) { return static_cast<uint32_t>(_mm_crc32_u64(_mm_crc32_u64(0, id.lo), id.hi)) | 0x80000000u; };
    while (room < 64 && ((mixed(kPictureOf[0].id) ^ mixed(kPictureOf[1].id)) & (room - 1)) == 0) room *= 2;
    const auto in_files = [&](int k, bool is) { const uint32_t h = mixed(kPictureOf[k].id); place[h & (room - 1)] = {kPictureOf[k].id, is ? g_pn_graph : nullptr, h, 0}; };
    memset(place, 0, sizeof(place)), in_files(0, true), in_files(1, true);
    const struct { void* at; int count, room; } map = {place, 2, room};
    memcpy(g_pn_graph + 0x120, &map, sizeof(map)), Put(g_pn_graph, 0, reinterpret_cast<uint64_t>(img + kGraphVtable));
    Put(g_pn_system, 0, reinterpret_cast<uint64_t>(img + kSystemVtable)), Put(g_pn_system, 0xC8, reinterpret_cast<uint64_t>(g_pn_graph));
    Put(g_pn_manager, 0, reinterpret_cast<uint64_t>(img + kManagerVtable)), Put(g_pn_manager, 0x578, reinterpret_cast<uint64_t>(g_pn_system));
    const auto things = [&](uint32_t type) { for (int k = 0; k < 2; ++k) Put(g_pn_thing[k], 0, reinterpret_cast<uint64_t>(img + type)), memcpy(g_pn_thing[k] + 0x10, &kPictureOf[k].id, 16); };
    things(kUITexture), SetGlobal(kStreamingManager, g_pn_manager), g_pn_asked = g_pn_wrong = g_pn_holders = 0, memset(g_pn_link, 0, sizeof(g_pn_link));
    PanelPictures& p = g_pictures;
    const auto step = [] { PictureStep(), MsrFrame(); };
    const auto close = [] { MsrDo(0x160EBA0), PictureStep(); };

    fill({anna, ben, eve, old, quiet});
    const bool opened = open();
    lit(3);
    const bool a_game = PnPanel("Anna", "Host: Anna\nPlayers: 1 / 4\nMexico");
    lit(4);
    const bool b_game = PnPanel("Ben", "Host: Ben\nPlayers: 1 / 4\nAustralia");
    lit(5);
    const bool e_game = PnPanel("Eve", "Host: Eve\nPlayers: 1 / 4");
    if (!a_game || !b_game || !e_game) printf("      (opened %d: %s | %s)\n", opened, MsrText(PnDetail(), 0x1B192E51), PnAbout());
    Check(opened && a_game && b_game && e_game, "panel: a found game shows its name as the heading, and below it host, players and the region when it is known");
    int empty = 0;
    for (const int at : {0, 1, 2, 6, 7}) { lit(at); const bool e = !strcmp(PnAbout(), at == 1 ? kAboutHost : "") && PnSees() == -1; empty += e; if (!e) printf("      (line %d says %s, sees %d)\n", at, PnAbout(), PnSees()); }
    fill({}), MsrTab(1), MsrFrame(), MsrTab(0), MsrFrame(), lit(3);
    if (empty != 5 || strcmp(PnAbout(), kAboutLooking)) printf("      (empty %d, then %s, sees %d)\n", empty, PnAbout(), PnSees());
    Check(empty == 5 && !strcmp(PnAbout(), kAboutLooking) && PnSees() == -1, "panel: Host and the note say what they are for; the bar, a game of another version and one that has told nothing have no text; none has a frame");

    const auto gray = [] { MsrNode* const l = MsrLine(0, 3); return l && !strcmp(MsrText(l, 0x00E1229D), "Anna") && MsrYes(l, 0x6AFFC61C) == 0; };
    fill({anna, ben}), MsrTab(1), MsrFrame(), MsrTab(0), MsrFrame(), lit(3);
    const bool was_said = !gray() && PnPanel("Anna", "Host: Anna\nPlayers: 1 / 4\nMexico");
    fill({ben}), MsrFrame();
    const bool unsaid = gray() && PnPanel("Anna", "") && PnSees() == -1;
    fill({}), MsrFrame();
    const bool still = gray() && PnPanel("Anna", "");
    fill({ben, anna}), MsrFrame();
    const bool back = !gray() && PnPanel("Anna", "Host: Anna\nPlayers: 1 / 4\nMexico");
    if (!was_said || !unsaid || !still || !back) printf("      (said %d, unsaid %d, still %d, back %d: %s)\n", was_said, unsaid, still, back, PnAbout());
    Check(was_said && unsaid && still && back, "panel: a game that goes away while the light is on it turns grey and its text goes; when it is back, so is the text");

    fill({anna, ben, eve}), MsrFrame();
    MsrNode* const never = MsrFind(PnDetail(), 0x012C8795);
    for (int i = 0; i < 4; ++i) lit(3 + i % 2), step(), PnArrives();
    const bool unwanted = !p.need;
    p.need = 3, step(), PnArrives(), step();
    const bool off = !g_pn_asked && unwanted && p.need == 3 && !p.asks && !p.puts && !p.of[0].ref && !p.of[1].ref && MsrFind(PnDetail(), 0x012C8795) == never && PnSees() == -1;
    close(), MsrRealOpens(1), MsrFrame(), MsrLeave(g_msr_control);
    Check(off && !g_pn_asked && !p.outs, "pictures: while they are switched off nothing is asked for, nothing is put into the page and no frame shows");

    p = {}, p.on = true, p.ready = g_pn_ready_seen;
    open(), lit(0), step();
    const bool host_line = !g_pn_asked && PnSees() == -1;
    lit(3);
    const bool not_by_the_page = !g_pn_asked;
    PictureStep();
    const bool asked = g_pn_asked == 1 && PnUsers(0) == 1 && !PnUsers(1);
    bool waits = true;
    for (int i = 0; i < 5; ++i) step(), waits = waits && PnSees() == -1 && g_pn_asked == 1;
    const bool text_there = PnPanel("Anna", "Host: Anna\nPlayers: 1 / 4\nMexico");
    PnArrives(), step();
    const bool mexico = PnSees() == 0 && PnUsers(0) == 2;
    for (int i = 0; i < 50; ++i) step();
    const bool steady = PnSees() == 0 && PnUsers(0) == 2 && g_pn_asked == 1 && !g_pn_wrong;
    if (!asked || !waits || !mexico || !steady) printf("      (asked %d: %d, waits %d, sees %d, users %d, wrong %d, ready %d)\n", asked, g_pn_asked, waits, PnSees(), PnUsers(0), g_pn_wrong, p.ready);
    Check(host_line && not_by_the_page && asked && waits && text_there && mexico && steady, "pictures: a game in Mexico: its picture is asked for once on the main thread, there is no frame until it is there, then it shows and nothing is asked or held twice");
    lit(0);
    const bool host_none = PnSees() == -1 && !*PnAbout();
    lit(4);
    const bool not_the_old = PnSees() == -1;
    PictureStep(), PnArrives(), step();
    const bool australia = PnSees() == 1;
    lit(5);
    const bool none = PnSees() == -1;
    lit(3);
    Check(host_none && not_the_old && australia && none && PnSees() == 0 && g_pn_asked == 2, "pictures: each game has the picture of its own region, a line without a region has none, and one that is there comes back at once");

    fill({ben, eve}), MsrFrame();
    const bool gone = gray() && !*PnAbout() && PnSees() == -1;
    for (int i = 0; i < 3; ++i) step();
    const bool stays_gone = PnSees() == -1;
    fill({anna, ben, eve}), step();
    Check(gone && stays_gone && !gray() && PnSees() == 0 && g_pn_asked == 2 && !g_pn_wrong, "pictures: a game that goes away while the light is on it takes its picture and the frame with it, and both are back with the game");

    AcquireSRWLockExclusive(&p.lock), MsrFrame();
    const bool drawn_on = PnSees() == 0;
    lit(4);
    const bool no_wrong_one = PnSees() == -1;
    ReleaseSRWLockExclusive(&p.lock), lit(4);
    const bool after = PnSees() == 1;
    MsrDo(0x160EBA0), AcquireSRWLockShared(&p.lock), PictureStep();
    const bool later = PnUsers(0) >= 1 && p.of[0].asked;
    ReleaseSRWLockShared(&p.lock), PictureStep();
    Check(drawn_on && no_wrong_one && after && later && !p.of[0].asked && !p.of[1].asked, "pictures: a thread that finds the other one busy goes on, and does it a frame later");

    const bool only_the_page = PnUsers(0) + PnUsers(1) == 1;
    const int asked_then = g_pn_asked;
    PictureStep(), PictureStep();
    MsrRealOpens(1), MsrDraw();
    const bool all_gone = !PnUsers(0) && !PnUsers(1) && !PnInPage() && g_pn_asked == asked_then;
    uint32_t number = 0x012C8795;
    void* his_ref = nullptr;
    PnOn(&his_ref, {5, 6});
    Call<BYTE>(0x1489CD0, g_msr_data + 0x20, PnDetail(), &number, &his_ref);
    MsrFrame(), MsrFrame();
    const bool his_stays = PnInPage() && PnInPage()->id == Id{5, 6};
    MsrLeave(g_msr_control), open(), lit(0), step(), close(), MsrRealOpens(1), MsrFrame();
    const bool still_his = PnInPage() && PnInPage()->id == Id{5, 6};
    MsrLeave(g_msr_control);
    if (!only_the_page || !all_gone || !his_stays || !still_his) printf("      (page %d gone %d his %d still %d; users %d %d)\n", only_the_page, all_gone, his_stays, still_his, PnUsers(0), PnUsers(1));
    Check(only_the_page && all_gone && his_stays && still_his && !g_pn_wrong, "pictures: closed, ours are let go at once and the page's copy before his Options is filled; a picture of his own there is never touched");

    g_pn_asked = 0, open(), lit(3), step(), PnArrives(), step();
    const bool anew = PnSees() == 0;
    close(), MsrRealOpens(1), MsrDraw(), MsrLeave(g_msr_control);
    Check(anew && !PnUsers(0) && g_pn_asked == 1, "pictures: opened again it shows again, and again nothing stays behind");

    open(), lit(3), step(), PnArrives(), step();
    const bool ours_there = PnSees() == 0;
    MsrDo(0x160EBA0), Call<BYTE>(0x1489CD0, g_msr_data + 0x20, PnDetail(), &number, &his_ref), MscPictureOut(g_msr_data);
    const bool untouched = PnInPage() && PnInPage()->id == Id{5, 6} && p.in < 0;
    PictureStep(), MsrRealOpens(1), MsrDraw(), MsrLeave(g_msr_control);
    Check(ours_there && untouched && !PnUsers(0) && !g_pn_wrong, "pictures: what the game has put in the place of ours by then stays there");

    const auto anew_on = [&] { p = {}, p.on = true, p.ready = g_pn_ready_seen, g_pn_asked = 0; };
    anew_on(), open(), lit(3), step(), p.of[0].asked -= 16 * g_echo.freq, step();
    const bool gave_up = !PnUsers(0) && p.of[0].none && p.gave_up == 1;
    for (int i = 0; i < 5; ++i) step();
    const bool once = g_pn_asked == 1 && PnSees() == -1;
    close(), open(), lit(3), step(), PnArrives(), step();
    const bool next_time = PnSees() == 0;
    close(), MsrRealOpens(1), MsrDraw(), MsrLeave(g_msr_control);
    Check(gave_up && once && next_time, "pictures: one that does not come in 15 s is given up until the page is opened again");
    anew_on(), things(kModelResourceVtable), open(), lit(3), step(), PnArrives(), step(), step();
    const bool no_picture = PnSees() == -1 && !PnUsers(0) && g_pn_asked == 1 && p.of[0].none;
    close(), things(kUITexture), in_files(0, false), anew_on(), open(), lit(3), step(), step();
    const bool not_named = !g_pn_asked && PnSees() == -1;
    close(), in_files(0, true), anew_on(), SetGlobal(kStreamingManager, nullptr), open(), lit(3), step(), step();
    const bool no_manager = !g_pn_asked && PnSees() == -1 && !p.dead;
    SetGlobal(kStreamingManager, g_pn_manager), step(), PnArrives(), step();
    const bool then_there = PnSees() == 0;
    close(), MsrRealOpens(1), MsrDraw(), MsrLeave(g_msr_control);
    Check(no_picture && not_named && no_manager && then_there, "pictures: a thing that is no picture is not shown; an id the game's files do not name is never asked for; without the game's loader nothing is asked until it is there");
    anew_on(), open(), lit(3), step(), PnArrives(), step();
    const bool there = PnSees() == 0;
    lit(0);
    void* const ref_was = p.of[0].ref;
    p.of[0].ref = reinterpret_cast<void*>(8), lit(3);
    const bool as_before = p.dead && !g_msc.dead && g_msc.ours && PnSees() == -1 && PnPanel("Anna", "Host: Anna\nPlayers: 1 / 4\nMexico");
    p.of[0].ref = ref_was;
    for (int i = 0; i < 3; ++i) step();
    const bool given_back = !p.of[0].asked && PnUsers(0) <= 1 && PnSees() == -1 && g_msc.ours;
    close(), MsrRealOpens(1), MsrDraw();
    const bool page_too = !PnUsers(0) && !PnInPage();
    MsrLeave(g_msr_control);
    anew_on(), open(), lit(3), things(kUITexture), place[mixed(kPictureOf[0].id) & (room - 1)].file = g_pn_graph, Put(g_pn_system, 0xC8, 8), step(), step();
    const bool step_too = p.dead && !g_msc.dead && PnSees() == -1 && g_msc.ours && !g_pn_asked;
    Put(g_pn_system, 0xC8, reinterpret_cast<uint64_t>(g_pn_graph)), close();
    if (!there || !as_before || !given_back || !page_too || !step_too) printf("      (there %d before %d back %d page %d step %d)\n", there, as_before, given_back, page_too, step_too);
    Check(there && as_before && given_back && page_too && step_too, "pictures: an error in them switches off only them: the page stays with its text and no frame, and what was held is given back");
    anew_on(), open(), lit(3), step(), PnArrives(), step();
    const bool shown = PnSees() == 0;
    g_msr_real_writes = 0, InterlockedExchange(&g_msc.dead, 1), MscOurs(), PictureStep(), MsrDraw();
    const bool clean = !PnUsers(0) && !PnInPage() && g_msr_real_writes == 1 && !g_msc.ours;
    g_msc.dead = 0, MsrLeave(g_msr_control), PictureStep();
    Check(shown && clean, "pictures: after an error of the page his Options is filled with nothing of ours left in it");
    Check(!g_pn_wrong, "pictures: the game's loader was never given anything it does not take");

    p = {}, PreparePictures(), fill({}), SetGlobal(kStreamingManager, manager_was);
    for (int i = 0; i < static_cast<int>(ARRAYSIZE(kPnStands)); ++i) PutBack(img + kPnStands[i], keep[i], 14);
}
