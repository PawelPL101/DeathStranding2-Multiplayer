#pragma once

struct MnElement { BYTE b[0x200]; };
static MnElement g_mn_el[128];
static BYTE* g_mn_child[128][24];
static int g_mn_els = 0, g_mn_light = -1, g_mn_selects = 0;
static BYTE* g_mn_lit = nullptr;
static bool g_mn_lit_shown = true;
static BYTE* MnMake(BYTE* from, uint64_t, uint64_t, uint64_t) {
    const int me = g_mn_els++;
    BYTE* const e = g_mn_el[me].b;
    memset(e, 0, sizeof(MnElement)), memset(g_mn_child[me], 0, sizeof(g_mn_child[me]));
    Put(e, 0x58, reinterpret_cast<uint64_t>(from)), Put(e, 0x28, reinterpret_cast<uint64_t>(g_mn_child[me]));
    Put(e, 0x128, reinterpret_cast<uint64_t>(g_img + kNoText));
    const BYTE* const seen = Rd<const BYTE*>(from, 0x48);
    e[0xC0] = !(IsA(seen, kYesNoTable) && !seen[0x20]);
    if (IsA(from, kTextTable)) { const BYTE* w = Rd<const BYTE*>(from, 0x210); Put(e, 0x128, Rd<uint64_t>(w, 0x20)); return e; }
    const int n = Rd<int>(from, 0x210);
    for (int i = 0; i < n; ++i) g_mn_child[me][i] = MnMake(Rd<BYTE**>(from, 0x218)[i], 0, 0, 0);
    memcpy(e + 0x20, &n, 4), memcpy(e + 0x24, &n, 4);
    return e;
}
static int MnSelect(BYTE* list, BYTE* line, int) {
    ++g_mn_selects, g_mn_lit = line, g_mn_lit_shown = g_mn_lit_shown && line[0xC0];
    for (int i = 0; i < Rd<int>(list, 0x20); ++i)
        if (Rd<BYTE**>(list, 0x28)[i] == line) return i;
    return -1;
}
static void MnText(const BYTE** t, const char* s, int n) {
    BYTE* const r = static_cast<BYTE*>(calloc(1, static_cast<size_t>(n) + 32));
    const int users = 1000;
    memcpy(r, &users, 4), memcpy(r + 8, &n, 4), memcpy(r + 16, s, static_cast<size_t>(n)), *t = r + 16;
}
static const char* MnWord(const char* s) { const BYTE* t; return MnText(&t, s, static_cast<int>(strlen(s))), reinterpret_cast<const char*>(t); }

static BYTE g_mn_room[0x40000];
static size_t g_mn_used = 0;
static uint64_t g_mn_id = 0x1000;
static BYTE* MnThing(uint32_t table, size_t n, uint64_t id = 0) {
    BYTE* const o = g_mn_room + g_mn_used;
    g_mn_used += (n + 15) & ~static_cast<size_t>(15);
    memset(o, 0, n), Put(o, 0, reinterpret_cast<uint64_t>(g_img + table)), Put(o, 0x10, id ? id : ++g_mn_id);
    const int users = 1;
    return memcpy(o + 8, &users, 4), o;
}
static void MnList(BYTE* o, int at, std::initializer_list<BYTE*> what) {
    BYTE** const l = reinterpret_cast<BYTE**>(g_mn_room + g_mn_used);
    g_mn_used += (what.size() * 8 + 15) & ~static_cast<size_t>(15);
    int n = 0;
    for (BYTE* w : what) l[n++] = w;
    memcpy(o + at, &n, 4), memcpy(o + at + 4, &n, 4), Put(o, static_cast<size_t>(at) + 8, reinterpret_cast<uint64_t>(l));
}
static BYTE* g_mn_title_like = nullptr;
static BYTE* MnPress(int function, uint32_t calls) {
    BYTE *const press = MnThing(kPressTable, 0xD0), *const does = MnThing(kDoesTable, 0x40), *const record = MnThing(0x3400268, 0x60);
    const int kind = 2;
    memcpy(press + 0x60, &function, 4), Put(record, 0x30, reinterpret_cast<uint64_t>(g_img + calls)), memcpy(record + 0x50, &kind, 4);
    Put(does, 0x20, reinterpret_cast<uint64_t>(g_mn_title_like)), Put(does, 0x30, reinterpret_cast<uint64_t>(record)), MnList(press, 0x38, {does});
    return press;
}
static BYTE* MnLine(uint64_t id, const char* word, uint32_t calls) {
    BYTE *const line = MnThing(kLineTable, 0x250, id), *const text = MnThing(kTextTable, 0x250), *const holds = MnThing(kWordTable, 0x28), *const light = MnThing(kLineTable, 0x250);
    Put(holds, 0x20, reinterpret_cast<uint64_t>(MnWord(word))), Put(text, 0x210, reinterpret_cast<uint64_t>(holds));
    MnList(line, 0x210, {light, text}), MnList(line, 0x188, {MnPress(46, calls), MnPress(19, 0x14E6DC0), MnPress(16, calls)});
    return MnList(line, 0x198, {MnThing(0x34008F8, 0x68), MnThing(0x34008F8, 0x68)}), line;
}
static BYTE* MnTitleList() {
    static const char* const word[] = {"Continue", "New Game", "Load Game", "Recap", "Options", "Update", "PSN", "PSN link", "PSN overlay", "Quit"};
    BYTE* l[kGameLines];
    for (int i = 0; i < kGameLines; ++i) l[i] = MnLine(i == 1 ? kNewGameLine : i == 2 ? kLoadGameLine : 0, word[i], i == 1 ? kTitleLines[1] : i == 2 ? kTitleLines[2] : 0x14E6DC0);
    BYTE* const list = MnThing(kListTable, 0x2E0, kTitleList);
    return MnList(list, 0x210, {l[0], l[1], l[2], l[3], l[4], l[5], l[6], l[7], l[8], l[9]}), list;
}
static BYTE* MnMakeThroughTable(BYTE* from) { return reinterpret_cast<BYTE* (*)(BYTE*, uint64_t, uint64_t, uint64_t)>(Rd<void*>(g_img, kListTable + 0x30))(from, 5, 0, 0); }

static BYTE g_mn_self[0x160], g_mn_event[0xB0], g_mn_owner[0x50], g_mn_manager[0x140], g_mn_sounds[0x50];
static bool MnRun(const BYTE* line, int function) {
    const BYTE* const d = Rd<const BYTE*>(line, 0x58);
    for (int i = 0; i < CountAt(d, 0x188); ++i) {
        const BYTE* const press = ListAt(d, 0x188)[i];
        if (Rd<int>(press, 0x60) != function) continue;
        reinterpret_cast<void (*)(const BYTE*, BYTE*, void*, void*)>(g_img + 0x23262D0)(ListAt(press, 0x38)[0], g_mn_event, nullptr, nullptr);
        return true;
    }
    return false;
}
static const char* MnSays(const BYTE* text) { return Rd<const char*>(text, 0x128); }
static bool MnShown(std::initializer_list<const char*> want) {
    const char* const* w = want.begin();
    for (int i = 0; i < Rd<int>(g_mp.list, 0x20); ++i) {
        BYTE* const line = Rd<BYTE**>(g_mp.list, 0x28)[i];
        if (!line[0xC0]) continue;
        const BYTE* const text = TextOf(line);
        if (w == want.end() || !text || strcmp(MnSays(text), *w++)) return false;
    }
    return w == want.end();
}

static int g_mn_freed = 0, g_mn_let_go = 0;
static bool g_mn_frees = false;
static void MnFree(const BYTE*, BYTE*) { ++g_mn_freed; }
static void MnUseOnce(BYTE* o) {
    if (!o) return;
    ++g_mn_let_go, InterlockedIncrement(reinterpret_cast<volatile LONG*>(o + 8));
    reinterpret_cast<void (*)(BYTE*)>(g_img + 0x109D80)(o);
}
static void MnTitleCloses(const MpMade& m) {
    static const BYTE release[14] = {0x40, 0x53, 0x48, 0x83, 0xEC, 0x20, 0x48, 0x8B, 0xD9, 0xB8, 0xFF, 0xFF, 0xFF, 0xFF};
    BYTE code[3][14];
    memcpy(code[0], g_img + 0x104010, 14), memcpy(code[1], g_img + 0x103FB0, 14), memcpy(code[2], g_img + 0x109D80, 14);
    PutBack(g_img + 0x109D80, release, 14);
    StandIn(0x104010, reinterpret_cast<const void*>(&MnFree)), StandIn(0x103FB0, reinterpret_cast<const void*>(&MnFree));
    BYTE* const nobodys = MnThing(kWordTable, 0x28);
    memset(nobodys + 8, 0, 4), g_mn_freed = 0, MnUseOnce(nobodys);
    g_mn_frees = g_mn_freed == 1, g_mn_freed = g_mn_let_go = 0;
    for (BYTE* o : m.line) {
        MnUseOnce(o), MnUseOnce(Rd<BYTE*>(o, 0x48)), MnUseOnce(Rd<BYTE*>(o, 0x50));
        for (int i = 0; i < CountAt(o, 0x210); ++i) MnUseOnce(ListAt(o, 0x210)[i]);
        for (int i = 0; i < CountAt(o, 0x198); ++i) MnUseOnce(ListAt(o, 0x198)[i]);
        for (int i = 0; i < CountAt(o, 0x188); ++i) {
            BYTE* const press = ListAt(o, 0x188)[i];
            MnUseOnce(press);
            for (int k = 0; k < CountAt(press, 0x38); ++k) MnUseOnce(ListAt(press, 0x38)[k]);
        }
    }
    for (BYTE* o : m.text) MnUseOnce(Rd<BYTE*>(o, 0x210));
    PutBack(g_img + 0x104010, code[0], 14), PutBack(g_img + 0x103FB0, code[1], 14), PutBack(g_img + 0x109D80, code[2], 14);
}

static void OnlineMenuPart(BYTE* img);
static void SlGrey(BYTE* line, bool grey);
static void MenuRehearsal(BYTE* img) {
    const auto main_page = [](const char* first) { return MnShown({"Continue", "New Game", "Load Game", first, "Recap", "Options", "Update", "PSN overlay", "Quit"}); };
    BYTE make[14], text[14], select[14], manager[8], same[8], greys[14];
    g_mn_els = 0, memcpy(greys, img + kGreyElement, 14);
    memcpy(make, img + kMakeElement, 14), memcpy(text, img + kSetText, 14), memcpy(select, img + kSelectItem, 14), memcpy(manager, img + kMenuManager, 8);
    const bool intro_was = g_intro.on;
    const LONG hold_was = g_intro.hold;
    const LanPick lan_was = g_lan;
    g_intro.hold = 0, g_mp = {}, g_pause = {}, g_lan = {}, g_mn_used = 0;
    Put(g_mn_manager, 0xD0, reinterpret_cast<uint64_t>(g_mn_sounds)), SetGlobal(kMenuManager, g_mn_manager);

    OpenMultiplayer();
    BYTE *const slot = img + kListTable + 0x30, *const pause = img + kPauseTable + kTitleOpensAt * 8;
    const bool in = (Rd<BYTE*>(img, kTitleTable + 160) != img + kTitleStep) == g_steam_online && g_mp.on && g_lan.button && g_pause.on && Rd<void*>(slot, 0) == reinterpret_cast<void*>(&MpMakeHook) && Rd<void*>(pause, 0) == reinterpret_cast<void*>(&PauseOpensHook);
    CloseMultiplayer();
    const bool step_same = Rd<BYTE*>(img, kTitleTable + 160) == img + kTitleStep;
    const bool out = step_same && !g_mp.on && !g_lan.button && Rd<BYTE*>(slot, 0) == img + kMakeElement && Rd<BYTE*>(pause, 0) == img + kPauseOpens;
    bool off = true;
    for (uint32_t at : {0x2363E88u, 0x2304511u, 0x158CF06u, 0x22ED752u, 0x2326342u, 0x232634Bu}) {
        DWORD old;
        VirtualProtect(img + at, 1, PAGE_EXECUTE_READWRITE, &old), img[at] ^= 1;
        g_mp = {}, OpenMultiplayer(), off = off && !g_mp.on && !g_lan.button && Rd<BYTE*>(slot, 0) == img + kMakeElement;
        img[at] ^= 1, VirtualProtect(img + at, 1, old, &old);
    }
    Check(in && out && off, "menu: the button's two pointers go in and out again; one byte of the game that differs, and there is no button");

    g_mp = {}, g_pause = {}, OpenMultiplayer();
    StandIn(kMakeElement, reinterpret_cast<const void*>(&MnMake)), StandIn(kSetText, reinterpret_cast<const void*>(&MnText)), StandIn(kSelectItem, reinterpret_cast<const void*>(&MnSelect));
    StandIn(kGreyElement, reinterpret_cast<const void*>(&SlGrey));
    g_mn_title_like = MnThing(0x32C5568, 0xD8, 0x7171);
    BYTE* const list = MnTitleList();
    BYTE *const lines = Rd<BYTE*>(list, 0x218), *const new_game = ListAt(list, 0x210)[1];
    static BYTE before[0x250];
    memcpy(before, new_game, sizeof(before));
    memset(g_mn_self, 0, sizeof(g_mn_self)), Put(g_mn_self, 0x58, reinterpret_cast<uint64_t>(g_mn_title_like)), Put(g_mn_self, 0x140, 0x5050);
    Put(g_mn_event, 0xA0, reinterpret_cast<uint64_t>(g_mn_owner)), Put(g_mn_owner, 0x40, reinterpret_cast<uint64_t>(g_mn_self));

    BYTE* const made = MnMakeThroughTable(list);
    memcpy(before + 8, new_game + 8, 4);
    Check(g_mp.ready && made == g_mp.list && Rd<BYTE*>(list, 0x218) == lines && Rd<int>(list, 0x210) == kGameLines && Rd<int>(list, 0x214) == kGameLines && !memcmp(before, new_game, sizeof(before)) &&
              Rd<int>(new_game, 8) == 2,
          "menu: the title's list is made with ours in it, and the game's own description is as it was");
    for (int i : {6, 7}) g_mp.game[i][0xC0] = 0;
    Check(main_page("Multiplayer"), "menu: Multiplayer stands after Load Game; the other lines of ours do not show");
    bool own_ids = true;
    for (int i = 0; i < kOurLines; ++i)
        for (int k = 0; k < i; ++k) own_ids = own_ids && Rd<uint64_t>(g_mp.made[0].line[i], 0x10) != Rd<uint64_t>(g_mp.made[0].line[k], 0x10) && Rd<uint64_t>(g_mp.made[0].line[i], 0x10) != kNewGameLine;
    const BYTE* const grey = Rd<const BYTE*>(g_mp.made[0].line[kMpOnline], 0x50);
    Check(own_ids && grey && grey[0x20] && !Rd<uint64_t>(g_mp.made[0].line[kMpLan], 0x50), "menu: each line of ours has an id of its own; Online is grey, LAN is not");

    MnTitleCloses(g_mp.made[0]);
    if (g_mn_freed || !g_mn_frees) printf("  menu: let go %d, freed %d, notices a free %d\n", g_mn_let_go, g_mn_freed, g_mn_frees);
    Check(g_mn_frees && g_mn_let_go > 80 && !g_mn_freed, "menu: the title screen closes and lets go of all of ours: the game gives none of it back");
    g_mn_lit_shown = true;
    const bool pressed = MnRun(g_mp.line[kMpOpen], 46);
    const bool sub = MnShown({"LAN", "Online", "Back"}) && g_mn_lit == g_mp.line[kMpLan] && Rd<uint64_t>(g_mn_sounds, 0x40) == 0x5050 && g_mn_sounds[0x48] == 1;
    MnRun(g_mp.line[kMpOnline], 46);
    const bool nothing = MnShown({"LAN", "Online", "Back"});
    MnRun(g_mp.line[kMpLan], 16);
    const bool lan = MnShown({"Host", "Join", "Back"}) && g_mn_lit == g_mp.line[kMpHost];
    MnRun(g_mp.line[kMpJoin], 48);
    const bool up = MnShown({"LAN", "Online", "Back"});
    MnRun(g_mp.line[kMpBackA], 46);
    Check(pressed && sub && nothing && lan && up && main_page("Multiplayer") && g_mn_lit == g_mp.line[kMpOpen] && g_mn_lit_shown,
          "menu: Multiplayer opens LAN, Online, Back; LAN opens Host, Join, Back; Back and Esc go one page back; the light is always on a line that shows");
    Check(!MnRun(g_mp.line[kMpOpen], 48) && !g_mp.dead, "menu: Esc on the first page is the game's own affair");
    g_intro.hold = 1, g_intro.touched = 0, MnRun(g_mp.line[kMpOpen], 46);
    const bool held = main_page("Multiplayer") && g_intro.hold == 2 && g_intro.touched == 1;
    g_intro.hold = 0;
    Check(held, "menu: the key that ends the intro does not open Multiplayer; an intro still waiting for the game to come to the front hears that the menu was used");

    const bool two_was = g_two_pcs, apart_was = g_apart, title_was = g_echo.on_title;
    const int mode_was = g_show.mode;
    const int64_t lag_was = g_show.lag;
    g_net.started = false, g_two_pcs = false, g_pair = PairGlue{};
    const bool set = SetApart();
    LineStep(false, nullptr, true);
    const bool waits = set && g_two_pcs && g_pair.file == PairFile::Menu && !g_pair.open;
    MnRun(g_mp.line[kMpOpen], 46), MnRun(g_mp.line[kMpLan], 46), MnRun(g_mp.line[kMpHost], 46);
    Check(waits && g_lan.wants == PairRole::Host && main_page("Multiplayer: Host"), "menu: Host is chosen; the title's lines are back and the button says so");
    LineStep(false, nullptr, true);
    const bool hosts = g_pair.open && g_two_pcs && g_pair.wire.pair.role == PairRole::Host && g_lan.ours;
    MnRun(g_mp.line[kMpOpen], 46), MnRun(g_mp.line[kMpLan], 46), MnRun(g_mp.line[kMpHost], 46);
    LineStep(false, nullptr, true);
    Check(hosts && !g_pair.open && g_pair.file == PairFile::Menu && !g_lan.ours && main_page("Multiplayer"), "menu: Host opens the line at once; pressed again it is taken back and the line closes");
    OnlineMenuPart(img);

    static PrPc host;
    const uint16_t hp = PrFreePort();
    PrOpen(&host, PrPair(PairRole::Host, 1, hp, 0, 0), kModBuild, 0xA001);
    host.wire.line->me.game = g_echo.size;
    g_host_loads = 0;
    g_lan.wants = PairRole::Join, LfOpen(&g_lan.find, g_echo.size, kModBuild, {hp});
    for (int i = 0; i < 600 && !g_lan.made; ++i) LineStep(false, nullptr, true), Sleep(4);
    if (!g_lan.made) printf("      (wants %d, nets %d to port %d, asked %d, games %d fit %d, refused %u, unsent %u, home only %d, error %s, host state %d)\n", static_cast<int>(g_lan.wants), g_lan.find.nets, NetOrder(g_lan.find.to[0].sin_port), g_lan.find.asked != 0, g_lan.find.count, g_lan.find.games[0].fit, static_cast<unsigned>(g_lan.find.refused), static_cast<unsigned>(g_lan.find.unsent), g_lan.home_only, g_lan.find.error ? g_lan.find.error : "none", static_cast<int>(PrState(&host)));
    Check(g_lan.made && g_lan.pair.role == PairRole::Join && g_lan.pair.his_port == hp && g_lan.ours && g_lan.find.s == INVALID_SOCKET, "menu: Join finds the game at home, calls it, and stops looking");
    ClosePairWire(&host.wire), LeaveMenuLine();

    static PrPc holds;
    PrOpen(&holds, PrPair(PairRole::Host, 1, kHomePort, 0, 0), kModBuild, 0xA002);
    g_lan.wants = PairRole::Host, LineStep(false, nullptr, true);
    const bool port_no = !g_pair.open && g_pair.why && g_lan.ours;
    LineStep(true, g_tsam.e), LineStep(true, g_tsam.e);
    const bool port_waits = !g_pair.open && g_pair.why && g_lan.again > ToMicro(Now());
    g_lan.again = 1, LineStep(true, g_tsam.e);
    const bool still_taken = !g_pair.open && g_pair.why && g_lan.again > ToMicro(Now());
    ClosePairWire(&holds.wire), LineStep(true, g_tsam.e);
    const bool not_yet = !g_pair.open;
    g_lan.again = 1, LineStep(true, g_tsam.e);
    Check(port_no && port_waits && still_taken && not_yet && g_pair.open && !g_pair.why && g_pair.wire.pair.role == PairRole::Host, "menu: Host with the port taken by another program is tried again, also in a world, and opens once the port is free");
    LineStep(false, nullptr, true), g_lan.wants = PairRole::Alone, LineStep(false, nullptr, true);

    g_lan.wants = PairRole::Host, LineStep(false, nullptr, true);
    const bool again = g_pair.open;
    LineStep(true, g_tsam.e), LineStep(false, nullptr);
    const bool stays = g_pair.open && g_lan.ours;
    LineStep(false, nullptr, true);
    const auto left_it = [] { return !g_pair.open && !g_lan.ours && !g_lan.played && !g_lan.picked && g_lan.wants == PairRole::Alone; };
    const bool leaves = left_it() && g_lan.nobody;
    LineStep(false, nullptr, true), LineStep(true, g_tsam.e);
    const bool stays_out = !g_pair.open && !g_lan.asked && g_lan.wants == PairRole::Alone;
    LineStep(false, nullptr, true);
    g_lan.wants = PairRole::Host, LineStep(false, nullptr, true);
    const bool anew_line = g_pair.open && g_two_pcs && g_lan.ours && !g_lan.played && g_pair.wire.pair.role == PairRole::Host && g_lan.wants == PairRole::Host;
    LineStep(true, g_tsam.e);
    const bool next_too = g_pair.open && g_two_pcs;
    Check(again && stays && leaves && stays_out && anew_line && next_too, "menu: loading keeps the line; back on the title screen nothing stays chosen, and with Host chosen anew the next world is a multiplayer game again");
    LineStep(false, nullptr, true), g_lan.wants = PairRole::Host, LineStep(false, nullptr, true);
    const bool open_there = g_pair.open;
    g_lan.wants = PairRole::Alone, LineStep(false, nullptr, true);
    Check(open_there && !g_pair.open && !g_lan.ours && !g_lan.played, "menu: taken back there, the line closes");
    g_lan.nobody = false;
    const auto reads = [&] { LineStep(true, g_tsam.e); return g_pair.file; };
    const PairFile then = kIsRelease ? PairFile::Menu : PairFile::None;
    const bool alone = reads() == then && g_two_pcs == kIsRelease && g_net.started && reads() == then;
    LineStep(false, nullptr, true);
    g_lan.wants = PairRole::Host, LineStep(false, nullptr, true);
    Check(alone && g_pair.open && g_two_pcs, "menu: without a choice coop.txt decides as before; after that, Host works without a new start of the game");

    static BYTE panel[0x200];
    static BYTE* in_panel[1];
    const auto title_opens = [&](BYTE* l) { const int one = 1; in_panel[0] = l, memcpy(panel + 0x20, &one, 4), Put(panel, 0x28, reinterpret_cast<uint64_t>(in_panel)), Put(g_mn_self, 0xC8, reinterpret_cast<uint64_t>(panel)), MpTitleOpened(g_mn_self); };
    MpSay(g_mp);
    const bool said = !strcmp(MnSays(g_mp.text), "Multiplayer: Host");
    g_lan.played = true, title_opens(made);
    const bool kept = g_mp.ready && main_page("Multiplayer: Host");
    g_lan.played = false, g_lan.wants = PairRole::Join;
    BYTE* const second = MnMakeThroughTable(list);
    title_opens(second);
    for (int i : {6, 7}) g_mp.game[i][0xC0] = 0;
    const bool anew = g_mp.ready && g_mp.list == second && g_mp.mades == 1 && main_page("Multiplayer: Join");
    title_opens(nullptr);
    Check(said && kept && anew && !g_mp.ready && !g_mp.dead, "menu: after a game the button still says what was chosen, in a list the game kept or made anew; without the list nothing is touched");
    LeaveMenuLine(), g_lan.wants = PairRole::Alone;

    int refused = 0;
    for (int k = 0; k < 5; ++k) {
        BYTE* const odd = MnTitleList();
        BYTE* const line = ListAt(odd, 0x210)[1];
        if (k == 0) { const int nine = 9; memcpy(odd + 0x210, &nine, 4); }
        if (k == 1) Put(line, 0x10, 0x99);
        if (k == 2) Put(ListAt(ListAt(line, 0x188)[0], 0x38)[0], 0x30, 0);
        if (k == 3) Put(line, 0x48, reinterpret_cast<uint64_t>(line));
        if (k == 4) Put(ListAt(line, 0x210)[1], 0, reinterpret_cast<uint64_t>(img + kLineTable));
        if (k == 4) Put(ListAt(line, 0x210)[1], 0x210, 0);
        g_lan.button = true, g_mn_els = 0;
        BYTE* const e = MnMakeThroughTable(odd);
        refused += e && Rd<int>(e, 0x20) == Rd<int>(odd, 0x210) && !g_mp.ready && !g_lan.button && !g_mp.dead;
    }
    g_mn_els = 0;
    BYTE* const other = MnThing(kListTable, 0x2E0, 0x1234);
    MnList(other, 0x210, {MnLine(0, "One", 0x14E6DC0)});
    const bool passes = Rd<int>(MnMakeThroughTable(other), 0x20) == 1;
    Check(refused == 5 && passes, "menu: a title list built in another way gets no button and is made as it is; other lists of the game are left alone");

    g_mn_els = 0;
    BYTE *const p_list = MnThing(kListTable, 0x2E0, 0x2222), *const box = MnThing(0x317F2D8, 0x230);
    MnList(box, 0x210, {MnLine(0, "Save", kPauseSave), MnLine(0, "Load", kPauseLoad), MnLine(0, "Options", 0x14E6DC0), MnLine(0, "Return to Title Screen", kPauseTitle), MnLine(0, "Load Latest Save Data", 0x14E7160)}), MnList(p_list, 0x210, {box});
    BYTE* const p = MnMake(p_list, 0, 0, 0);
    BYTE** const line = Rd<BYTE**>(Rd<BYTE**>(p, 0x28)[0], 0x28);
    static BYTE pauses[0x100];
    Put(pauses, 0xB0, reinterpret_cast<uint64_t>(p));
    bool latest = true;
    const auto is = [&](bool save, bool load, const char* title) { return !!line[0][0xC0] == save && !!line[1][0xC0] == load && !!line[4][0xC0] == latest && line[2][0xC0] && line[3][0xC0] && !strcmp(MnSays(TextOf(line[3])), title) && !strcmp(MnSays(TextOf(line[2])), "Options"); };
    static int opened = 0;
    opened = 0;
    g_pause.original = reinterpret_cast<uint64_t>(+[](BYTE*, uint64_t a, uint64_t, uint64_t) -> uint64_t { return ++opened, a + 1; });
    const auto pause_opens = [&] { return reinterpret_cast<uint64_t (*)(BYTE*, uint64_t, uint64_t, uint64_t)>(Rd<void*>(pause, 0))(pauses, 41, 0, 0) == 42; };
    g_two_pcs = false;
    const bool alone_same = pause_opens() && is(true, true, "Return to Title Screen");
    g_two_pcs = true, g_pair.open = true;
    latest = false;
    const bool together = pause_opens() && is(false, false, "Disconnect") && pause_opens() && is(false, false, "Disconnect");
    g_pair.open = false, latest = true;
    const bool restored = pause_opens() && is(true, true, "Return to Title Screen");
    line[1][0xC0] = 0, g_pair.open = true;
    latest = false;
    const bool hid = pause_opens() && is(false, false, "Disconnect");
    g_pair.open = false, latest = true;
    const bool only_ours = pause_opens() && is(true, false, "Return to Title Screen");
    Check(alone_same && opened == 6 && !g_pause.dead, "pause menu: alone it is as the game made it, and the game's own function always runs first");
    Check(together && restored && hid && only_ours, "pause menu: with another PC, Save, Load and Load Latest Save Data are gone and return to title reads Disconnect; alone again all is as it was");
    line[1][0xC0] = 1, latest = false, g_lan.online_world = true;
    const bool chosen = pause_opens() && is(false, false, "Disconnect");
    g_lan.online_world = false, latest = true;
    Check(chosen && pause_opens() && is(true, true, "Return to Title Screen"), "pause menu: also in a world that began with a choice over Steam and has no line (yet)");

    g_pause.original = reinterpret_cast<uint64_t>(img + kPauseOpens);
    LeaveMenuLine(), CloseMultiplayer();
    PutBack(img + kGreyElement, greys, 14);
    PutBack(img + kMakeElement, make, 14), PutBack(img + kSetText, text, 14), PutBack(img + kSelectItem, select, 14), SetGlobal(kMenuManager, Rd<void*>(manager, 0));
    g_pair = PairGlue{}, g_net.started = false, SetTogether();
    g_two_pcs = two_was, g_apart = apart_was, g_show.mode = mode_was, g_show.lag = lag_was, g_echo.on_title = title_was;
    g_mp = {}, g_pause = {}, g_lan = lan_was, g_intro.on = intro_was, g_intro.hold = hold_was;
    (void)same;
}
