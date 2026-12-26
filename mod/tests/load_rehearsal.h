#pragma warning(push)
#pragma warning(disable : 4324)
struct alignas(16) LLink {
    BYTE head[0x10];
    Id id;
    BYTE* thing;
    int users, loads;
    int frames;
    bool wanted;
};
#pragma warning(pop)
struct LFile {
    Id id;
    BYTE* thing;
    int delay;
};
alignas(16) static BYTE g_lm[0x600], g_ls[0x100], g_lholders[400][0x10];
static LLink g_llinks[256];
static LFile g_lfiles[64];
static BYTE* g_lloaded[256];
static int g_nholders = 0, g_nlinks = 0, g_nfiles = 0, g_nloaded = 0, g_lreg = 0, g_lwant = 0, g_lreset = 0, g_lfind = 0;
static bool g_lpath_ok = true, g_llook_only = true, g_lout_null = true, g_lcrash = false;

static LLink* LLinkOf(const Id& id, bool make) {
    for (int i = 0; i < g_nlinks; ++i)
        if (g_llinks[i].users && g_llinks[i].id == id) return &g_llinks[i];
    if (!make) return nullptr;
    for (int i = 0; i < g_nlinks; ++i)
        if (!g_llinks[i].users) return memset(&g_llinks[i], 0, sizeof(LLink)), g_llinks[i].id = id, &g_llinks[i];
    LLink* k = &g_llinks[g_nlinks++];
    memset(k, 0, sizeof(LLink)), k->id = id;
    return k;
}
static void LRegister(BYTE* m, void** ref, const GamePath* p, const Id* id) {
    ++g_lreg;
    g_lpath_ok = g_lpath_ok && m == g_lm && p->text == reinterpret_cast<const char*>(g_img + kEmptyString) && p->hash == 0xFFFFFFFFu;
    if (!*ref) *ref = g_lholders[g_nholders++];
    LLink* k = LLinkOf(*id, true);
    ++k->users;
    Put(*ref, 0, reinterpret_cast<uint64_t>(k));
}
static void LWant(BYTE* m, void** ref, uint8_t want) {
    ++g_lwant;
    LLink* k = *ref ? Rd<LLink*>(*ref, 0) : nullptr;
    if (m != g_lm || !k) return void(g_lpath_ok = false);
    k->wanted = want != 0;
    for (int i = 0; want && i < g_nfiles; ++i)
        if (g_lfiles[i].id == k->id) k->frames = g_lfiles[i].delay;
}
static void LReset(void** ref) {
    ++g_lreset;
    LLink* k = *ref ? Rd<LLink*>(*ref, 0) : nullptr;
    if (!k) return;
    k->wanted = false;
    if (--k->users == 0 && k->thing) FakeLetGo(k->thing), k->thing = nullptr;
    Put(*ref, 0, 0);
}
static uint8_t LFindLoaded(BYTE* sys, void*, const Id* id, uint8_t look, BYTE** out) {
    ++g_lfind;
    if (g_lcrash) return *reinterpret_cast<volatile uint8_t*>(static_cast<uintptr_t>(0x10));
    g_llook_only = g_llook_only && look == 1 && sys == g_ls;
    g_lout_null = g_lout_null && !*out;
    for (int i = 0; i < g_nloaded; ++i)
        if (g_lloaded[i] && IdOf(g_lloaded[i]) == *id) return Hold(g_lloaded[i]), *out = g_lloaded[i], uint8_t{1};
    return 0;
}
alignas(16) static BYTE g_lgraph[0x140];
static Id g_linner = {};
static int g_lroots = 0;
static BYTE* (*g_lroot_file)(const Id&) = nullptr;
static uint8_t LFindRoot(BYTE* map, const Id* id, BYTE** file) {
    ++g_lroots;
    if (!map || *file || *id == g_linner) return 0;
    BYTE* const known = g_lroot_file ? g_lroot_file(*id) : nullptr;
    return *file = known ? known : g_lgraph, uint8_t{1};
}
static void LStream() {
    for (int i = 0; i < g_nlinks; ++i) {
        LLink& k = g_llinks[i];
        if (!k.users || !k.wanted || k.thing || --k.frames > 0) continue;
        for (int f = 0; f < g_nfiles; ++f)
            if (g_lfiles[f].id == k.id) k.thing = g_lfiles[f].thing, Hold(k.thing), g_lloaded[g_nloaded++] = k.thing;
    }
}
alignas(16) static BYTE g_lthing[24][0x40];
static BYTE* LThing(int i, uint32_t type) {
    BYTE* t = g_lthing[i];
    memset(t, 0, 0x40);
    Put(t, 0, reinterpret_cast<uint64_t>(g_img + type)), Put(t, 8, 1), Put(t, 0x10, 0x5EED0000u + i), Put(t, 0x18, 0x2);
    return t;
}
static void LFileOf(BYTE* thing, int delay) { g_lfiles[g_nfiles++] = {IdOf(thing), thing, delay}; }
static int Count(const BYTE* t) { return Rd<int>(t, 8); }
static LoadSlot* SlotOf(const Id& id) {
    for (LoadSlot& s : g_load.slot)
        if (s.asked && s.id == id) return &s;
    return nullptr;
}
static void Frames(int n) {
    for (int i = 0; i < n; ++i) LStream(), LoadStep(true, nullptr);
}
alignas(16) static BYTE g_lsam[0x100], g_lpart[0x80], g_lres[0x80], g_ldefs[3 * 0x20];
static void* LFindPart(BYTE* list, const BYTE* type) { return list == g_lsam + 0xA0 && type == g_img + kTypeStreamingControl ? g_lpart : nullptr; }

static void LoadRehearsal(BYTE* img) {
    Loader& l = g_load;
    Check(!l.dead, "loader: the game's bytes for finding and loading by id are where we expect them");
    const struct { uint32_t at; } spots[] = {{kWantRef + 20}, {kFindLoaded + 28}, {0xE7AA9C + 3}, {kManagerVtable + 0x40}, {0x26F6E10 + 24}, {kFindRoot + 25}, {0xB45278 + 4}};
    bool caught = true;
    for (auto& s : spots) {
        DWORD was;
        VirtualProtect(img + s.at, 1, PAGE_EXECUTE_READWRITE, &was);
        img[s.at] ^= 1;
        InterlockedExchange(&l.dead, 0), CheckLoader();
        caught = caught && l.dead;
        img[s.at] ^= 1;
        VirtualProtect(img + s.at, 1, was, &was);
    }
    InterlockedExchange(&l.dead, 0), CheckLoader();
    Check(caught && !l.dead, "loader: one different byte in a function, the manager's place or its table switches only the loader off");

    static struct { Id id; BYTE* file; uint32_t hash, pad; } place[8];
    alignas(16) static BYTE graph[0x140], sys[0x100], man[0x600];
    const struct { void* at; int count, room; } map = {place, 1, 8};
    const Id there = {0x1111222233334444ull, 0x5555666677778888ull};
    const uint32_t mixed = static_cast<uint32_t>(_mm_crc32_u64(_mm_crc32_u64(0, there.lo), there.hi)) | 0x80000000u;
    place[mixed & 7] = {there, graph, mixed, 0};
    memcpy(graph + 0x120, &map, sizeof(map)), Put(graph, 0, reinterpret_cast<uint64_t>(img + kGraphVtable));
    Put(sys, 0xC8, reinterpret_cast<uint64_t>(graph)), Put(man, 0x578, reinterpret_cast<uint64_t>(sys));
    const bool named = CanAsk(man, there), other = CanAsk(man, Id{there.lo, there.hi + 1}) || CanAsk(man, Id{});
    place[mixed & 7].file = nullptr;
    const bool no_file = CanAsk(man, there);
    Check(named && !other && !no_file, "loader: the game's own lookup says which ids its files name");

    StandIn(kRelease, reinterpret_cast<const void*>(&FakeLetGo));
    TidyIds(true);
    LoadStep(false, nullptr);
    g_load = Loader{};
    LoadStep(true, nullptr);
    Check(!Find(Id{0x5EEDBAD, 2}, Kind::Sound) && l.not_ready == 1 && !l.asked, "loader: before the game has made its streaming manager nothing is asked");
    StandIn(kRegisterRef, reinterpret_cast<const void*>(&LRegister)), StandIn(kWantRef, reinterpret_cast<const void*>(&LWant));
    StandIn(kResetRef, reinterpret_cast<const void*>(&LReset)), StandIn(kFindLoaded, reinterpret_cast<const void*>(&LFindLoaded));
    Put(g_lm, 0, reinterpret_cast<uint64_t>(img + kManagerVtable)), Put(g_lm, 0x578, reinterpret_cast<uint64_t>(g_ls)), Put(g_ls, 0, reinterpret_cast<uint64_t>(img + kSystemVtable));
    Put(g_lgraph, 0, reinterpret_cast<uint64_t>(img + kGraphVtable));
    StandIn(kFindRoot, reinterpret_cast<const void*>(&LFindRoot));
    SetGlobal(kStreamingManager, g_lm);
    LoadStep(true, nullptr);
    g_linner = {0x5EEDC0DE, 2};
    const bool no_map = !Find(Id{0x5EEDC0DF, 2}, Kind::Effect) && !g_lreg && !g_lroots && l.not_root == 1;
    Put(g_ls, 0xC8, reinterpret_cast<uint64_t>(g_lgraph));
    const bool inner = !Find(g_linner, Kind::Effect) && !Find(g_linner, Kind::Effect) && l.not_root == 2 && g_lroots == 1;
    Check(no_map && inner && !g_lreg && !g_lwant && !l.asked && !SlotOf(g_linner), "loader: what the game's files do not name is never asked for (that was the crash of launch 25)");
    g_load = Loader{}, g_lfind = 0;
    LoadStep(true, nullptr);
    Check(l.calm && !Find(Id{}, Kind::Sound) && !g_lfind && !g_lreg, "loader: no id, no question");

    BYTE* const a = LThing(0, 0x1234560);
    g_lloaded[g_nloaded++] = a;
    BYTE* got = Find(IdOf(a), Kind::Sound);
    const int finds = g_lfind;
    Check(got == a && Count(a) == 2 && l.from_game == 1 && g_llook_only && g_lout_null && !g_lreg, "loader: a thing the game has loaded is found in its table by id, held once by my table");
    Check(Find(IdOf(a), Kind::Sound) == a && g_lfind == finds && Count(a) == 2, "loader: then my table has it; the game is not asked again");
    BYTE* const a2 = LThing(1, 0x1234570);
    g_lloaded[g_nloaded++] = a2;
    Find(IdOf(a2), Kind::Sound);
    Check(l.kind[static_cast<int>(Kind::Sound)].first == 0x1234560 && l.kind[static_cast<int>(Kind::Sound)].others == 1, "loader: the type of each kind is written down for the log");

    BYTE* const e = LThing(6, kEffectType);
    LFileOf(e, 3);
    const int holders = g_nholders;
    Check(!Find(IdOf(e), Kind::Effect) && l.asked == 1 && g_lreg == 1 && g_lwant == 1 && g_lpath_ok && SlotOf(IdOf(e)), "loader: a thing this PC has not loaded is asked for by its id alone (empty path)");
    Check(!Find(IdOf(e), Kind::Effect) && g_lreg == 1 && g_lwant == 1, "loader: asked once; while it is on its way it is not asked again");
    Frames(2);
    Check(!Find(IdOf(e), Kind::Effect) && !l.arrived, "loader: until it arrives the record does without it");
    Frames(1);
    Check(l.arrived == 1 && Find(IdOf(e), Kind::Effect) == e && Count(e) == 3 && SlotOf(IdOf(e))->arrived, "loader: when it has arrived it is in my table, held by the game's link and by my table");

    const Id never = {0x5EED00FF, 2};
    Find(never, Kind::Effect);
    LoadSlot* s = SlotOf(never);
    s->asked -= static_cast<LONG64>((kLoadWait - 1) * static_cast<double>(g_echo.freq));
    Frames(1);
    const bool waiting = SlotOf(never) && !l.gave_up;
    s->asked -= static_cast<LONG64>(2 * static_cast<double>(g_echo.freq));
    const int resets = g_lreset, regs = g_lreg;
    Frames(1);
    Check(waiting && l.gave_up == 1 && !SlotOf(never) && g_lreset == resets + 1 && !LLinkOf(never, false), "loader: what has not come after 15 s is given up and let go the game's way");
    Check(!Find(never, Kind::Effect) && g_lreg == regs && l.refusing == 1, "loader: what was given up is not asked for again for a while");

    BYTE* const g = LThing(7, 0x1234560);
    LFileOf(g, 1);
    Find(IdOf(g), Kind::Model);
    Frames(1);
    BYTE* const h = LThing(8, kModelResourceVtable);
    g_lloaded[g_nloaded++] = h;
    Check(l.wrong_kind == 1 && !SlotOf(IdOf(g)) && !Find(IdOf(g), Kind::Model) && !Find(IdOf(h), Kind::Art) && l.wrong_kind == 2 && Count(h) == 1 && Count(g) == 1,
          "loader: a thing of another kind (a sound where a model belongs) is never used, and nothing of it is held");
    Check(Find(IdOf(h), Kind::Model) == h, "loader: the same thing asked for as what it is (here: a model) is found");

    const int asked = l.asked, waited = l.waited;
    for (int i = 0; i < 9; ++i) Find(Id{0x5EED1000u + i, 2}, Kind::Sound);
    Check(l.asked == asked + 8 && l.waited == waited + 1, "loader: at most 8 things are on their way at the same time; the others wait");
    const int before = g_lreset, finds2 = g_lfind, regs2 = g_lreg;
    LoadStep(false, nullptr);
    bool none = true;
    for (int i = 0; i < 9; ++i) none = none && !SlotOf(Id{0x5EED1000u + i, 2});
    Check(none && g_lreset == before + 9 && SlotOf(IdOf(e)) == nullptr, "loader: when the world goes away every request is let go (also what had arrived)");
    Check(!Find(Id{0x5EED2000u, 2}, Kind::Sound) && g_lfind == finds2 && g_lreg == regs2, "loader: while not calm nothing is looked up or asked");
    {
        LoadStep(true, nullptr);
        const int asked_before = l.asked;
        for (int i = 0; i < 3; ++i) Find(Id{0x5EED3000u + i, 2}, Kind::Sound);
        const bool asked3 = l.asked == asked_before + 3;
        InterlockedExchange(&l.dead, 1);
        const int resets_dead = g_lreset;
        LoadStep(true, nullptr);
        const bool kept_while_calm = g_lreset == resets_dead;
        LoadStep(false, nullptr);
        bool none_held = true;
        for (int i = 0; i < 3; ++i) none_held = none_held && !SlotOf(Id{0x5EED3000u + i, 2});
        const bool gave_back = g_lreset == resets_dead + 3 && !l.give_back_dead;
        InterlockedExchange(&l.dead, 0);
        if (!(asked3 && kept_while_calm && none_held && gave_back)) printf("      (asked %d, kept %d, none held %d, resets %d of %d)\n", asked3, kept_while_calm, none_held, g_lreset - resets_dead, 3);
        Check(asked3 && kept_while_calm && none_held && gave_back, "loader: switched off after a fault, it still gives back what it holds when the world goes");
        LoadStep(false, nullptr);
    }
    LoadStep(true, nullptr);

    TidyIds(true);
    Check(Count(e) == 1 && Count(a) == 1, "loader: what was loaded or found is given back exactly once");
    BYTE* const k = LThing(9, kEffectType);
    LFileOf(k, 1);
    const int made = g_nholders;
    Find(IdOf(k), Kind::Effect), Frames(1);
    Check(Find(IdOf(k), Kind::Effect) == k && Count(k) == 3 && g_nholders == made && holders == 0, "loader: the game's holders are used again, as the game's own parts do");
    for (IdEntry& en : g_ids.e) en.asked -= static_cast<LONG64>((kIdKeep + 1) * static_cast<double>(g_echo.freq));
    const int resets2 = g_lreset;
    g_ids.tidied = 0, TidyIds(false);
    Check(Count(k) == 1 && !SlotOf(IdOf(k)) && g_lreset == resets2 + 1, "loader: when my table gives a loaded thing back after 20 s, its request is let go too");

    BYTE *const suit = LThing(10, kBodyVariantVtable), *const naked = LThing(11, kBodyVariantVtable), *const jacket = LThing(12, kBodyVariantVtable);
    void* refs[3] = {};
    const GamePath path = {reinterpret_cast<const char*>(img + kEmptyString), 0xFFFFFFFFu, 0};
    BYTE* vs[3] = {suit, naked, jacket};
    const BYTE types[3] = {0, 5, 6};
    for (int i = 0; i < 3; ++i) {
        LRegister(g_lm, &refs[i], &path, reinterpret_cast<const Id*>(vs[i] + 0x10));
        Put(g_ldefs + i * 0x20, 0x18, reinterpret_cast<uint64_t>(refs[i]));
        g_ldefs[i * 0x20 + 8] = types[i];
    }
    LLinkOf(IdOf(suit), false)->thing = suit, Hold(suit), g_lloaded[g_nloaded++] = suit;
    LFileOf(naked, 2), LFileOf(jacket, 2);
    Put(g_lpart, 0x30, reinterpret_cast<uint64_t>(g_lres)), Put(g_lres, 0x20, 3), Put(g_lres, 0x28, reinterpret_cast<uint64_t>(g_ldefs));
    BYTE saved[14];
    memcpy(saved, img + kFindComponent, 14);
    StandIn(kFindComponent, reinterpret_cast<const void*>(&LFindPart));
    LoadStep(true, g_lsam);
    Check(!l.census, "loader: the census waits for a minute of calm");
    l.calm_since -= static_cast<LONG64>((kCensusAfter + 1) * static_cast<double>(g_echo.freq));
    g_two_pcs = true;
    const int reg_pair = g_lreg;
    LoadStep(true, g_lsam), LStream(), LoadStep(true, g_lsam);
    const bool counted_only = l.census && l.variants == 3 && l.variants_loaded == 1 && None(l.test) && l.test_state == 0 && g_lreg == reg_pair && Count(naked) == 1;
    g_two_pcs = false;
    Check(counted_only, "loader: with another PC on the line the census only counts; nothing is loaded as a test");
    l.census = false, l.variants = l.variants_loaded = 0;
    LoadStep(true, g_lsam);
    Check(l.census && l.variants == 3 && l.variants_loaded == 1 && l.test == IdOf(naked) && l.test_type == 5 && l.test_state == 1, "loader: census: 3 body variants, 1 loaded; the first one not loaded is the test");
    for (int i = 0; i < 4; ++i) LStream(), LoadStep(true, g_lsam);
    Check(l.test_state == 2 && Count(naked) == 3 && Count(jacket) == 1, "loader: the test load arrives; nothing else is loaded");
    DWORD was;
    VirtualProtect(img + kFindComponent, 14, PAGE_EXECUTE_READWRITE, &was), memcpy(img + kFindComponent, saved, 14), VirtualProtect(img + kFindComponent, 14, was, &was);

    BYTE* const m = LThing(13, 0x1234560);
    Name(m);
    g_lcrash = true;
    Check(!Find(Id{0x5EED3000u, 2}, Kind::Sound) && l.dead && Find(IdOf(m), Kind::Sound) == m, "loader: after a fault only the loader is off; what my table has is still found");
    g_lcrash = false;
    InterlockedExchange(&l.dead, 0);
    TidyIds(true);
    LoadStep(false, nullptr);
    SetGlobal(kStreamingManager, nullptr);
}
