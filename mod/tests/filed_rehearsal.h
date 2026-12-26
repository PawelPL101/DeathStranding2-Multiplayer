alignas(16) static BYTE g_pthing[160][0x40];
static BYTE* PThing(int i, uint32_t type = 0x1234590) {
    BYTE* t = g_pthing[i];
    memset(t, 0, 0x40);
    Put(t, 0, reinterpret_cast<uint64_t>(g_img + type)), Put(t, 8, 1), Put(t, 0x10, 0xB1ACE000u + static_cast<uint32_t>(i)), Put(t, 0x18, 7);
    return t;
}
static int HisTold(const Id& id, uint32_t file, uint32_t number) {
    Filings& p = g_his_filed;
    for (int i = 0; i < kFiled; ++i)
        if (!p.place[i].used) return p.place[i].id = id, p.place[i].file = file, p.place[i].number = number, FiledIn(&p, i), i;
    return -1;
}
static Coming* ComingFor(const BYTE* t) {
    for (Coming& x : g_files.coming)
        if (x.cover && x.id == IdOf(t)) return &x;
    return nullptr;
}
static double RefusedFor(const Id& id, Kind kind) {
    double left = 0;
    for (const RefusedId& r : g_load.refused)
        if (r.id == id && (r.kind == Kind::Any || r.kind == kind) && r.until > Clock()) left = max(left, static_cast<double>(r.until - Clock()) / static_cast<double>(g_echo.freq));
    return left;
}
static void FLoaded(uint32_t f, BYTE* gi) { Put(g_ftab + static_cast<size_t>(f) * 0x21, 8, reinterpret_cast<uint64_t>(gi)); }

static void KnownEmpty() { memset(static_cast<void*>(&g_known), 0, sizeof(g_known)); }
static void GivenBack(const BYTE* t) {
    for (IdEntry& en : g_ids.e)
        if (en.what == t) en.asked -= static_cast<LONG64>((kIdKeep + 1) * static_cast<double>(g_echo.freq));
    g_ids.tidied = 0, TidyIds(false);
}
static size_t PlacesRead(BYTE* buf, size_t room) {
    const HANDLE file = CreateFileW(g_places_path, GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    DWORD got = 0;
    if (file == INVALID_HANDLE_VALUE) return 0;
    ReadFile(file, buf, static_cast<DWORD>(room), &got, nullptr);
    CloseHandle(file);
    return got;
}
static void PlacesWrite(const BYTE* buf, size_t n) {
    const HANDLE file = CreateFileW(g_places_path, GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    DWORD put = 0;
    if (file == INVALID_HANDLE_VALUE) return;
    WriteFile(file, buf, static_cast<DWORD>(n), &put, nullptr);
    CloseHandle(file);
}
static void PlacesSeal(BYTE* buf, size_t body) {
    const uint64_t sum = PlacesSum(buf, body);
    memcpy(buf + body, &sum, 8);
}
static void PlacesAgain() {
    KnownEmpty();
    g_places_file = PlacesFile{};
    KeepPlaces(false);
}

static void FiledRehearsal(BYTE* img) {
    Files& w = g_files;
    Loader& l = g_load;
    const bool was_apart = g_apart;
    Filings* const was_mine = g_my_filed;
    const Id was_inner = g_linner;

    static Filings list;
    FiledEmpty(&list);
    Id same_head[3];
    int found = 0;
    for (uint64_t n = 1; found < 3 && n < 4000000; ++n)
        if (const Id id = {n, 9}; FiledHead(id) == 77) same_head[found++] = id;
    for (int i = 0; i < 3; ++i) list.place[10 + i].id = same_head[i], list.place[10 + i].file = 5 + static_cast<uint32_t>(i), FiledIn(&list, 10 + i);
    list.place[500].id = {0xABCDEF, 1}, FiledIn(&list, 500);
    const bool all_found = found == 3 && FiledSlot(list, same_head[0]) == 10 && FiledSlot(list, same_head[1]) == 11 && FiledSlot(list, same_head[2]) == 12 && FiledSlot(list, Id{0xABCDEF, 1}) == 500 &&
                           FiledSlot(list, Id{0xABCDEF, 2}) < 0;
    FiledOut(&list, 11);
    const bool middle = FiledSlot(list, same_head[1]) < 0 && FiledSlot(list, same_head[0]) == 10 && FiledSlot(list, same_head[2]) == 12 && !list.place[11].used;
    FiledOut(&list, 11), FiledIn(&list, 10);
    Check(all_found && middle && list.came == 4 && list.went == 1 && FiledSlot(list, same_head[0]) == 10, "places: each is found by its id, also three in one chain; one taken out of the middle leaves the others");
    list.place[12].id = {0x777, 3};
    FiledOut(&list, 12);
    list.place[12].id = same_head[1], FiledIn(&list, 12);
    int linked = 0;
    for (int h = 0; h < kFiledHeads; ++h)
        for (int s = list.head[h], guard = 0; s && guard <= kFiled; s = list.next[s - 1], ++guard) ++linked;
    Check(linked == 3 && FiledSlot(list, same_head[1]) == 12 && FiledSlot(list, same_head[2]) < 0 && FiledSlot(list, same_head[0]) == 10 && FiledSlot(list, Id{0x777, 3}) < 0,
          "places: an entry whose id was written over still leaves the chain it was put in, and the chains stay whole");

    static Tables tb;
    SetTables(&tb, Played());
    const Table& t13 = tb.table[13];
    FiledEmpty(&g_his_filed);
    BYTE* const e5 = t13.first + 5 * static_cast<size_t>(t13.stride);
    const Id told_id = {0x1D1D1D, 4};
    t13.begin(t13, e5);
    As<Filed>(e5).id = told_id, As<Filed>(e5).file = 4321, As<Filed>(e5).number = 17;
    Refuse(told_id, Kind::Any), Refuse(Id{0x1D1D1E, 4}, Kind::Any);
    const bool good = t13.good(t13, e5), refused_before = IsRefused(told_id, Kind::Any);
    t13.ready(t13, e5, 0);
    const Filed* got = HisFiled(told_id);
    const bool there = got && got->file == 4321 && got->number == 17 && !IsRefused(told_id, Kind::Any) && IsRefused(Id{0x1D1D1E, 4}, Kind::Any);
    t13.end(t13, e5);
    Check(tb.tables >= 19 && t13.slots == kFiled && t13.first == reinterpret_cast<BYTE*>(g_his_filed.place) && good && refused_before && there && !HisFiled(told_id),
          "places: one that comes over the line is found by its id at once, its thing is looked for again right away, and it goes when the other PC takes it back");
    Filed odd = {};
    const bool none_id = t13.good(t13, reinterpret_cast<BYTE*>(&odd));
    odd.id = told_id, odd.number = 1u << 24;
    const bool big_number = t13.good(t13, reinterpret_cast<BYTE*>(&odd));
    odd.number = (1u << 24) - 1, odd.file = 0xFFFFFFFFu;
    Check(!none_id && !big_number && t13.good(t13, reinterpret_cast<BYTE*>(&odd)), "places: one without an id or with a number no file has is not taken (the file is checked against the game's own count where it is used)");
    memset(static_cast<void*>(l.refused), 0, sizeof(l.refused));

    TidyIds(true);
    g_load = Loader{}, g_placer = Placer{}, g_files = Files{};
    g_pass_work = 2500;
    Put(g_lm, 0x578, reinterpret_cast<uint64_t>(g_fsys));
    SetGlobal(kStreamingManager, g_lm);
    LoadStep(true, nullptr);
    g_apart = true, g_my_filed = nullptr;
    FiledEmpty(&g_his_filed);
    int n = 0;
    BYTE *const r100 = PThing(n++), *const a = PThing(n++), *const b = PThing(n++);
    BYTE *const c = PThing(n++), *const r102 = PThing(n++);
    BYTE *const r103 = PThing(n++), *const d = PThing(n++);
    BYTE *const e = PThing(n++), *const f = PThing(n++), *const r106 = PThing(n++);
    BYTE *const r107 = PThing(n++), *const g = PThing(n++);
    BYTE *const r108 = PThing(n++), *const h = PThing(n++);
    BYTE *const r109 = PThing(n++), *const k = PThing(n++, kEffectType), *const m = PThing(n++);
    BYTE *const r110 = PThing(n++), *const nn = PThing(n++), *const x = PThing(n++);
    BYTE *const r111 = PThing(n++), *const o = PThing(n++);
    BYTE *const r112 = PThing(n++), *const p = PThing(n++);
    BYTE *const r113 = PThing(n++);
    BYTE *const q = PThing(n++), *const r114 = PThing(n++), *const q2 = PThing(n++);
    BYTE* const gi100 = FFile(100, {r100, a, b}, false, 0, 2 << 20);
    BYTE* const gi101 = FFile(101, {c}, false, -1, 1 << 20);
    BYTE* const gi102 = FFile(102, {r102}, false, 0, 3 << 20, {101});
    FFile(103, {r103, d}, true, 0, 1 << 20);
    FFile(104, {e}, true, -1, 1 << 20);
    FFile(105, {f}, false, -1, 1 << 20);
    FFile(106, {r106}, false, 0, 300ll << 20, {105});
    FFile(107, {r107, g}, false, 0, 1 << 20);
    FFile(108, {r108, h}, false, 0, 1 << 20);
    BYTE* const gi109 = FFile(109, {r109, k, m}, false, 0, 1 << 20);
    BYTE* const gi110 = FFile(110, {r110, nn}, false, 0, 1 << 20);
    FFile(111, {r111, o}, false, 0, 1 << 20);
    FFile(112, {r112, p}, false, 0, 1 << 20);
    BYTE* const gi114 = FFile(114, {r114, q}, false, 0, 1 << 20);
    LFileOf(r100, 2), LFileOf(r102, 1), LFileOf(r103, 1), LFileOf(r109, 1), LFileOf(r110, 1), LFileOf(r111, 1000), LFileOf(r112, 1000), LFileOf(r114, 1);
    for (int i = 0; i < 6 && w.parents.phase != 3; ++i) FilesStep(true);
    Check(w.parents.phase == 3 && !w.dead && !l.dead, "places: the fake game is up again, with the list of who needs whom");

    HisTold(IdOf(a), 100, 1);
    const int reg0 = g_lreg;
    const bool first = !Find(IdOf(a), Kind::Any) && w.asked == 1 && g_lreg == reg0 + 1 && ComingFor(a) && Count(a) == 1 && CoverOf(100) && CoverOf(100)->root == IdOf(r100) && w.own == 1;
    const bool once = !Find(IdOf(a), Kind::Any) && !Find(IdOf(a), Kind::Any) && g_lreg == reg0 + 1 && CoverOf(100)->users == 1;
    Check(first && once, "places: a thing of his that this PC has not loaded: the root that brings its file is asked for, once");
    FFrames(2);
    const bool root_here = CoverOf(100)->arrived && !Find(IdOf(a), Kind::Any) && ComingFor(a) && !RefusedFor(IdOf(a), Kind::Any);
    FLoaded(100, gi100);
    Put32(gi100, 0x20, 2);
    const bool half_made = !Find(IdOf(a), Kind::Any) && ComingFor(a);
    Put32(gi100, 0x20, 3);
    BYTE* const got_a = Find(IdOf(a), Kind::Any);
    const IdEntry ea = EntryOf(a);
    Check(root_here && half_made && got_a == a && ea.placed == 1 && ea.file == 100 && ea.number == 1 && ea.checked == 2 && ea.cover == 101 && Count(a) == 2 && w.from_place == 1 && !ComingFor(a),
          "places: when the root is here and the file is whole, file and number give the thing; it joins my table, held, with the root that keeps its file");
    Check(Find(IdOf(a), Kind::Any) == a && g_lreg == reg0 + 1 && CoverOf(100)->users == 1 && w.from_place == 1, "places: from then on it is found like any thing of my own");
    HisTold(IdOf(b), 100, 2);
    Check(Find(IdOf(b), Kind::Any) == b && g_lreg == reg0 + 1 && CoverOf(100)->users == 2 && EntryOf(b).cover == 101 && w.from_place == 2, "places: another thing in the same file comes at once, through the same request");

    const int resets = g_lreset;
    for (IdEntry& en : g_ids.e)
        if (en.what == a) en.asked -= static_cast<LONG64>((kIdKeep + 1) * static_cast<double>(g_echo.freq));
    g_ids.tidied = 0, TidyIds(false);
    const bool one_left = CoverOf(100) && CoverOf(100)->users == 1 && g_lreset == resets && Count(a) == 1;
    for (IdEntry& en : g_ids.e)
        if (en.what == b) en.asked -= static_cast<LONG64>((kIdKeep + 1) * static_cast<double>(g_echo.freq));
    g_ids.tidied = 0, TidyIds(false);
    Check(one_left && !CoverOf(100) && g_lreset == resets + 1 && Count(b) == 1, "places: the root is let go when my table gives back the last thing that needed it");

    HisTold(IdOf(c), 101, 0);
    const bool above = !Find(IdOf(c), Kind::Any) && CoverOf(102) && CoverOf(102)->root == IdOf(r102) && w.above == 1 && w.above_unloaded == 1 && !CoverOf(101);
    FFrames(1), FLoaded(101, gi101), FLoaded(102, gi102);
    Check(above && Find(IdOf(c), Kind::Any) == c && EntryOf(c).cover == 103, "places: a file without a root is brought by the smallest file that needs it");
    HisTold(IdOf(d), 103, 1);
    const LONG asked_d = w.asked;
    const bool not_bare = !Find(IdOf(d), Kind::Any) && w.asked == asked_d + 1 && Count(d) == 1 && ComingFor(d);
    FFrames(1);
    Check(not_bare && Find(IdOf(d), Kind::Any) == d && EntryOf(d).cover == 104 && Count(d) == 2,
          "places: a file that happens to be in memory is still held through a root of our own before its thing is taken (the game may unload what it loaded for itself)");

    const LONG asked0 = w.asked;
    const int reg1 = g_lreg;
    const Id out_a = {0xBAD0001, 7}, out_b = {0xBAD0002, 7};
    HisTold(out_a, 6000, 0), HisTold(out_b, 0xFFFFFFFFu, 3);
    const bool outside = !Find(out_a, Kind::Any) && !Find(out_b, Kind::Any) && w.bad_place == 2 && RefusedFor(out_a, Kind::Any) > 50 && RefusedFor(out_b, Kind::Any) > 50 && !w.dead && !l.dead;
    Check(outside && w.asked == asked0 && g_lreg == reg1, "places: a file number the game does not have is refused before anything looks at it");
    HisTold(IdOf(e), 104, 0), HisTold(IdOf(f), 105, 0), HisTold(IdOf(g), 107, 1);
    g_linner = IdOf(r107);
    const bool no_way = !Find(IdOf(e), Kind::Any) && w.none == 1 && !Find(IdOf(f), Kind::Any) && w.too_big == 1 && !Find(IdOf(g), Kind::Any) && w.none == 2;
    g_linner = was_inner;
    Check(no_way && w.asked == asked0 && g_lreg == reg1 && RefusedFor(IdOf(e), Kind::Any) > 50 && RefusedFor(IdOf(f), Kind::Any) > 50 && RefusedFor(IdOf(g), Kind::Any) > 50 && Count(e) == 1,
          "places: no root brings it, only one too big to load for him, or a root the game's files do not name: nothing is asked, and it is left out for a minute");

    HisTold(IdOf(h), 108, 1);
    const bool asked_h = !Find(IdOf(h), Kind::Any) && CoverOf(108) && ComingFor(h);
    CoverOf(108)->asked -= static_cast<LONG64>((kLoadWait + 1) * static_cast<double>(g_echo.freq));
    const int resets_h = g_lreset;
    FilesStep(true);
    const bool gave_up = CoverOf(108) && CoverOf(108)->failed && g_lreset == resets_h + 1;
    Check(asked_h && gave_up && !Find(IdOf(h), Kind::Any) && w.cover_failed == 1 && !ComingFor(h) && !CoverOf(108) && RefusedFor(IdOf(h), Kind::Any) > 50 && g_lreset == resets_h + 1,
          "places: a root that has not come after 15 s is given up the game's way, once, and the thing is left out for a minute");

    HisTold(IdOf(k), 109, 1), HisTold(IdOf(m), 109, 2);
    Find(IdOf(k), Kind::Effect);
    FFrames(1), FLoaded(109, gi109);
    const bool right_kind = Find(IdOf(k), Kind::Effect) == k && CoverOf(109)->users == 1;
    const LONG wrong0 = l.wrong_kind;
    const bool wrong_kind = !Find(IdOf(m), Kind::Effect) && l.wrong_kind == wrong0 + 1 && CoverOf(109)->users == 1 && Count(m) == 1 && RefusedFor(IdOf(m), Kind::Effect) > 50 && !RefusedFor(IdOf(m), Kind::Sound) &&
                            l.odd_type == 0x1234590 && l.odd_kind == Kind::Effect;
    const bool as_other = Find(IdOf(m), Kind::Sound) == m && CoverOf(109)->users == 2 && !Find(IdOf(m), Kind::Effect) && !Find(IdOf(m), Kind::Material);
    Check(right_kind && wrong_kind && as_other, "places: a thing that is not what the record says is not used as that, nothing stays held for the try, and its type is written down for the log");
    BYTE* const typed[5] = {PThing(100, kFadeType), PThing(101, kVariationType), PThing(102, kEffectType), PThing(103, kMaterialType), PThing(104, kMoveEffectType)};
    const Kind kinds[5] = {Kind::Fade, Kind::Variation, Kind::Effect, Kind::Material, Kind::MoveEffect};
    bool strict = true;
    for (int i = 0; i < 5; ++i)
        for (int j = 0; j < 5; ++j) strict = strict && KindFits(typed[i], kinds[j], IdOf(typed[i])) == (i == j);
    for (int i = 0; i < 5; ++i) strict = strict && KindFits(typed[i], Kind::Sound, IdOf(typed[i])) && KindFits(typed[i], Kind::Lamp, IdOf(typed[i])) && KindFits(typed[i], Kind::Any, IdOf(typed[i])) && !KindFits(typed[i], Kind::Any, IdOf(a));
    Check(strict, "places: a fade, a variation, an effect, a material and a trail are each only what the game's own things of that kind are (sounds and lamps have many types: no rule yet)");

    HisTold(IdOf(nn), 110, 5);
    Find(IdOf(nn), Kind::Any);
    FFrames(1), FLoaded(110, gi110);
    const bool waits = !Find(IdOf(nn), Kind::Any) && ComingFor(nn) && !RefusedFor(IdOf(nn), Kind::Any);
    ComingFor(nn)->asked -= static_cast<LONG64>((kLoadWait + 1) * static_cast<double>(g_echo.freq));
    const int resets_n = g_lreset;
    const bool not_there = !Find(IdOf(nn), Kind::Any) && w.not_there == 1 && !ComingFor(nn) && !CoverOf(110) && g_lreset == resets_n + 1 && RefusedFor(IdOf(nn), Kind::Any) > 50;
    HisTold(IdOf(x), 110, 1);
    Find(IdOf(x), Kind::Any);
    FFrames(1);
    const bool other_thing = CoverOf(110) && CoverOf(110)->arrived && !Find(IdOf(x), Kind::Any) && ComingFor(x) && Count(nn) == 1 && Count(x) == 1;
    ComingFor(x)->asked -= static_cast<LONG64>((kLoadWait + 1) * static_cast<double>(g_echo.freq));
    Check(waits && not_there && other_thing && !Find(IdOf(x), Kind::Any) && w.not_there == 2 && !CoverOf(110), "places: a number the file does not have, or another thing's place: waited for 15 s, then left out, and the root is let go");

    HisTold(IdOf(o), 111, 1), HisTold(IdOf(p), 112, 1);
    Find(IdOf(o), Kind::Any), Find(IdOf(p), Kind::Any);
    bool both_wait = ComingFor(o) && ComingFor(p) && CoverOf(111) && CoverOf(112);
    ComingFor(p)->last -= static_cast<LONG64>((kIdKeep + 1) * static_cast<double>(g_echo.freq));
    Find(IdOf(p), Kind::Any);
    ComingFor(o)->last -= static_cast<LONG64>((kIdKeep + 1) * static_cast<double>(g_echo.freq));
    const int resets_o = g_lreset;
    FilesStep(true);
    Check(both_wait && !ComingFor(o) && !CoverOf(111) && ComingFor(p) && CoverOf(112) && w.coming_dropped == 1 && g_lreset == resets_o + 1, "places: a thing nobody has asked for in 20 s is not waited for any more, and its root is let go");
    const int resets_w = g_lreset;
    LoadStep(false, nullptr), FilesStep(false);
    bool none_left = true;
    for (const Cover& cv : w.cover) none_left = none_left && !cv.file;
    for (const Coming& cm : w.coming) none_left = none_left && !cm.cover;
    const int resets_w2 = g_lreset;
    TidyIds(true);
    Check(none_left && g_lreset > resets_w && g_lreset == resets_w2 && !Find(IdOf(p), Kind::Any) && !w.coming[0].cover, "places: when the world goes, everything on its way is forgotten and every root let go, once; nothing is asked while it is away");
    LoadStep(true, nullptr);
    for (int i = 0; i < 6 && w.parents.phase != 3; ++i) FilesStep(true);

    static BYTE* big_list[70];
    big_list[0] = r113;
    for (int i = 1; i < 70; ++i) big_list[i] = PThing(40 + i);
    FFile(113, {r113}, false, 0, 1 << 20);
    Put32(g_fdata[g_nfdata - 1], 4, 70), Put32(g_fgi[g_nfdata - 1], 0x20, 70), Put32(g_fgi[g_nfdata - 1], 0x24, 70), Put(g_fgi[g_nfdata - 1], 0x28, reinterpret_cast<uint64_t>(big_list));
    w.memo[(113 * 0x9E3779B1u) >> 24] = {};
    for (int i = 1; i <= kComing + 1; ++i) HisTold(IdOf(big_list[i]), 113, static_cast<uint32_t>(i)), Find(IdOf(big_list[i]), Kind::Any);
    int waiting = 0;
    for (const Coming& cm : w.coming) waiting += cm.cover == 114;
    Check(waiting == kComing && w.coming_full == 1 && CoverOf(113) && CoverOf(113)->users == kComing && !ComingFor(big_list[kComing + 1]) && !RefusedFor(IdOf(big_list[kComing + 1]), Kind::Any),
          "places: with 64 things on their way the next one waits its turn, and holds nothing meanwhile");
    LoadStep(false, nullptr), FilesStep(false), TidyIds(true), LoadStep(true, nullptr);
    for (int i = 0; i < 6 && w.parents.phase != 3; ++i) FilesStep(true);

    memset(static_cast<void*>(l.refused), 0, sizeof(l.refused));
    g_linner = IdOf(q);
    const LONG reg2 = g_lreg;
    const bool soon = !Find(IdOf(q), Kind::Any) && l.no_place == 1 && RefusedFor(IdOf(q), Kind::Any) > 1.5 && RefusedFor(IdOf(q), Kind::Any) < 2.5 && !l.not_root;
    const LONG refusing0 = l.refusing;
    const bool quiet = !Find(IdOf(q), Kind::Any) && l.no_place == 1 && l.refusing == refusing0 + 1;
    int free_slot = 0;
    while (free_slot < kFiled - 1 && g_his_filed.place[free_slot].used) ++free_slot;
    BYTE* const slot_q = t13.first + static_cast<size_t>(free_slot) * static_cast<size_t>(t13.stride);
    t13.begin(t13, slot_q), As<Filed>(slot_q).id = IdOf(q), As<Filed>(slot_q).file = 114, As<Filed>(slot_q).number = 1, t13.ready(t13, slot_q, 0);
    const bool at_once = !RefusedFor(IdOf(q), Kind::Any) && !Find(IdOf(q), Kind::Any) && g_lreg == reg2 + 1 && ComingFor(q);
    FFrames(1), FLoaded(114, gi114);
    Check(soon && quiet && at_once && Find(IdOf(q), Kind::Any) == q, "places: a thing whose place has not come yet is asked about again 2 s later, and at once when its place comes");
    g_apart = false, g_linner = IdOf(q2);
    const bool alone = !Find(IdOf(q2), Kind::Any) && l.not_root == 1 && l.no_place == 1 && RefusedFor(IdOf(q2), Kind::Any) > 50;
    g_apart = true, g_linner = was_inner;
    Check(alone, "places: without a line nothing changes: a thing inside a file that this PC has not loaded is left out for a minute, as before");

    LoadStep(false, nullptr), FilesStep(false), TidyIds(true), LoadStep(true, nullptr);
    {
        memset(static_cast<void*>(l.refused), 0, sizeof(l.refused));
        BYTE *const r115 = PThing(n++), *const r116 = PThing(n++);
        FFile(115, {r115}, false, 0, 1 << 20);
        FFile(116, {r116}, false, 0, 300ll << 20);
        const LONG root_asked = l.asked;
        const int reg0b = g_lreg;
        const bool big = !Find(IdOf(r116), Kind::Any) && l.asked == root_asked && g_lreg == reg0b && RefusedFor(IdOf(r116), Kind::Any) > 50;
        const bool small_one = !Find(IdOf(r115), Kind::Any) && l.asked == root_asked + 1 && g_lreg == reg0b + 1 && RefusedFor(IdOf(r115), Kind::Any) == 0;
        FLoaded(116, gi100);
        memset(static_cast<void*>(l.refused), 0, sizeof(l.refused));
        const bool big_here = !Find(IdOf(r116), Kind::Any) && l.asked == root_asked + 2;
        FLoaded(116, nullptr);
        Check(big && small_one && big_here, "places: a root asked for by its id is not brought either when its file is bigger than what is ever loaded only for him");
        LoadStep(false, nullptr), FilesStep(false), TidyIds(true), LoadStep(true, nullptr);
    }
    InterlockedExchange(&w.dead, 1);
    const LONG asked_dead = w.asked, by_id = l.asked;
    memset(static_cast<void*>(l.refused), 0, sizeof(l.refused));
    g_linner = IdOf(a);
    const bool inner_off = !Find(IdOf(a), Kind::Any) && w.asked == asked_dead && !ComingFor(a) && l.asked == by_id;
    g_linner = was_inner;
    const bool root_off = HisTold(IdOf(r108), 108, 0) >= 0 && !Find(IdOf(r108), Kind::Any) && l.asked == by_id + 1 && w.asked == asked_dead && !ComingFor(r108);
    InterlockedExchange(&w.dead, 0);
    Check(inner_off && root_off && !l.dead && !g_placer.dead, "places: with the file part switched off nothing is asked for by place; a root is still asked for by its id, as before; nothing in this test has faulted");

    LoadStep(false, nullptr), FilesStep(false), TidyIds(true);
    g_load = Loader{}, g_placer = Placer{}, g_files = Files{};
    LoadStep(true, nullptr);
    for (int i = 0; i < 6 && w.parents.phase != 3; ++i) FilesStep(true);
    static Filings room;
    FiledEmpty(&room);
    BYTE* const loose = PThing(120);
    Name(d), Name(r103), Name(loose);
    for (int i = 0; i < 4; ++i) FilesStep(true);
    const IdEntry ed = EntryOf(d);
    TellFiled();
    const bool nothing = ed.placed == 1 && ed.file == 103 && ed.number == 1 && EntryOf(loose).placed == 2 && !room.told && room.stamp == -1;
    g_my_filed = &room;
    TellFiled();
    const int slot_d = FiledSlot(room, IdOf(d)), slot_r = FiledSlot(room, IdOf(r103));
    const bool told = slot_d >= 0 && room.place[slot_d].file == 103 && room.place[slot_d].number == 1 && slot_r >= 0 && room.place[slot_r].number == 0 && FiledSlot(room, IdOf(loose)) < 0 && room.told == 2;
    const uint32_t round = room.round;
    TellFiled(), TellFiled();
    Check(nothing && told && room.round == round && round == 1, "places: each thing I name is told with its file and number once its place is known; one in no file is not; nothing is gone through again without news");
    TidyIds(true);
    FLoaded(100, gi100), Name(a);
    for (int i = 0; i < 4; ++i) FilesStep(true);
    TellFiled();
    Check(EntryOf(a).placed == 1 && room.round == round + 1 && FiledSlot(room, IdOf(a)) >= 0 && FiledSlot(room, IdOf(d)) == slot_d && room.told == 3 && !room.went,
          "places: a place stays told after my table has given the thing back (the next time he uses it, the other PC knows where it is at once)");
    for (int i = 0; i < kFiled; ++i)
        if (!room.place[i].used) room.place[i].id = {0x5000000ull + static_cast<uint64_t>(i), 11}, room.place[i].file = 7, FiledIn(&room, i), room.seen[i] = room.round - 3;
    const int oldest = (slot_d + 700) % kFiled;
    room.seen[oldest] = room.round - 40;
    const Id pushed = room.place[oldest].id;
    room.seen[FiledSlot(room, IdOf(a))] = room.round - 90;
    FLoaded(101, gi101), FLoaded(102, gi102), Name(c);
    for (int i = 0; i < 4; ++i) FilesStep(true);
    TellFiled();
    const bool makes_room = EntryOf(c).placed == 1 && FiledSlot(room, IdOf(c)) == oldest && FiledSlot(room, pushed) < 0 && room.pushed_out == 1 && FiledSlot(room, IdOf(a)) >= 0 && FiledSlot(room, IdOf(d)) == slot_d && !room.no_room;
    for (int i = 0; i < kFiled; ++i) room.seen[i] = room.round + 1;
    FLoaded(109, gi109), Name(k);
    for (int i = 0; i < 4; ++i) FilesStep(true);
    TellFiled();
    Check(makes_room && EntryOf(k).placed == 1 && FiledSlot(room, IdOf(k)) < 0 && room.no_room == 1 && room.pushed_out == 1 && FiledSlot(room, IdOf(c)) == oldest,
          "places: with the list full the longest unused place makes room; one that my table holds now never does");

    LoadStep(false, nullptr), FilesStep(false), TidyIds(true);
    g_load = Loader{}, g_placer = Placer{}, g_files = Files{};
    KnownEmpty();
    LoadStep(true, nullptr);
    for (int i = 0; i < 6 && w.parents.phase != 3; ++i) FilesStep(true);
    FiledEmpty(&g_his_filed), FiledEmpty(&room);
    memset(static_cast<void*>(l.refused), 0, sizeof(l.refused));
    Name(d);
    FilesStep(true);
    const bool looks = g_placer.running && !EntryOf(d).placed;
    for (int i = 0; i < 4; ++i) FilesStep(true);
    const LONG passes1 = g_placer.passes;
    const bool found_d = EntryOf(d).placed == 1 && passes1 == 1 && !g_placer.running;
    GivenBack(d);
    const bool gone = !EntryOf(d).what;
    Name(d);
    FilesStep(true);
    const IdEntry d2 = EntryOf(d);
    TellFiled();
    Check(looks && found_d && gone && d2.placed == 1 && d2.file == 103 && d2.number == 1 && g_placer.passes == passes1 && !g_placer.running && g_placer.at_once == 1 && FiledSlot(room, IdOf(d)) >= 0,
          "first use: a thing my Sam has used before has its place again in the very step it is named, without a pass, and the other PC is told");
    KnownAdd(IdOf(k), 103, 1);
    Name(k);
    FilesStep(true);
    const bool not_believed = !EntryOf(k).placed && KnownSlot(IdOf(k)) < 0 && g_placer.known_wrong == 1;
    for (int i = 0; i < 4; ++i) FilesStep(true);
    const KnownPlace* const kp = KnownOf(IdOf(k));
    Check(not_believed && EntryOf(k).placed == 1 && EntryOf(k).file == 109 && EntryOf(k).number == 1 && kp && kp->file == 109 && kp->number == 1 && g_placer.passes == passes1 + 1,
          "first use: a known place that does not give back the thing is forgotten, and the pass finds the right one, which is kept");
    Put32(gi100, 0x20, 2);
    KnownAdd(IdOf(a), 100, 1), Name(a), FilesStep(true);
    const bool unsure = !EntryOf(a).placed && KnownSlot(IdOf(a)) >= 0 && g_placer.known_wrong == 1;
    for (int i = 0; i < 4; ++i) FilesStep(true);
    Put32(gi100, 0x20, 3);
    Check(unsure && EntryOf(a).placed == 1 && EntryOf(a).file == 100 && EntryOf(a).number == 1,
          "first use: while its file is not whole in memory a known place is neither believed nor forgotten, and the pass looks");

    GivenBack(d);
    const LONG no_place0 = l.no_place;
    const int reg3 = g_lreg;
    const bool by_own = !EntryOf(d).what && !Find(IdOf(d), Kind::Sound) && l.no_place == no_place0 && !RefusedFor(IdOf(d), Kind::Any) && ComingFor(d) && CoverOf(103) && g_lreg == reg3 + 1;
    FFrames(1);
    Check(by_own && Find(IdOf(d), Kind::Sound) == d && l.own_place == 1 && !HisFiled(IdOf(d)) && EntryOf(d).cover == 104,
          "first use: a thing of his that my own Sam has used before is brought by the place this PC knows itself, in the next step, before the other PC has told any place");
    KnownAdd(IdOf(nn), 110, 0);
    const bool tried = !Find(IdOf(nn), Kind::Any) && ComingFor(nn);
    FFrames(1);
    const bool dropped = !Find(IdOf(nn), Kind::Any) && !ComingFor(nn) && KnownSlot(IdOf(nn)) < 0 && w.own_wrong == 1 && !w.not_there && RefusedFor(IdOf(nn), Kind::Any) > 1.5 &&
                         RefusedFor(IdOf(nn), Kind::Any) < 2.5 && !CoverOf(110);
    const int told_nn = HisTold(IdOf(nn), 110, 1);
    Unrefuse(IdOf(nn));
    const bool anew = told_nn >= 0 && !Find(IdOf(nn), Kind::Any) && ComingFor(nn);
    FFrames(1);
    BYTE* const got_nn = Find(IdOf(nn), Kind::Any);
    const KnownPlace* const np = KnownOf(IdOf(nn));
    Check(tried && dropped && anew && got_nn == nn && np && np->file == 110 && np->number == 1 && l.own_place == 1,
          "first use: an old place of my own is dropped as soon as its file is whole and the thing is not there; the thing then waits for the other PC's word like one never seen, and his place is kept");
    KnownAdd(IdOf(o), 112, 1);
    const bool by_mine = !Find(IdOf(o), Kind::Any) && ComingFor(o) && ComingFor(o)->file == 112 && CoverOf(112);
    HisTold(IdOf(o), 111, 1);
    const int resets_e = g_lreset;
    const bool by_his = !Find(IdOf(o), Kind::Any) && ComingFor(o) && ComingFor(o)->file == 111 && CoverOf(111) && !CoverOf(112) && g_lreset == resets_e + 1 && w.replaced == 1;
    Check(by_mine && by_his, "first use: when the other PC tells another place than the one this PC had, his counts: the thing is asked for anew by it, and the first root is let go");

    {
        const bool fresh = !EntryOf(m).what && KnownSlot(IdOf(m)) < 0;
        Name(m);
        FilesStep(true);
        const bool looking = g_placer.running && !EntryOf(m).placed;
        GivenBack(m);
        for (int i = 0; i < 4; ++i) FilesStep(true);
        Check(fresh && looking && !g_placer.running && !EntryOf(m).what && KnownSlot(IdOf(m)) < 0,
              "first use: a pass keeps no place for a thing that my table gave back while it ran");
    }
    {
        BYTE** const list109 = Rd<BYTE**>(gi109, 0x28);
        BYTE* const unloaded = static_cast<BYTE*>(VirtualAlloc(nullptr, 4096, MEM_RESERVE, PAGE_NOACCESS));
        const LONG wrong_before = g_placer.known_wrong;
        KnownAdd(IdOf(m), 109, 1);
        list109[1] = unloaded;
        Name(m);
        FilesStep(true);
        const bool no_fault = !g_placer.dead && KnownSlot(IdOf(m)) < 0 && g_placer.known_wrong == wrong_before + 1 && !EntryOf(m).placed;
        InterlockedExchange(&g_placer.dead, 0);
        for (int i = 0; i < 4; ++i) FilesStep(true);
        list109[1] = k;
        if (unloaded) VirtualFree(unloaded, 0, MEM_RELEASE);
        const KnownPlace* const mp = KnownOf(IdOf(m));
        Check(unloaded && no_fault && EntryOf(m).placed == 1 && EntryOf(m).file == 109 && EntryOf(m).number == 2 && mp && mp->file == 109 && mp->number == 2,
              "first use: a known place is checked by the address alone, the thing there is never read (the game may have unloaded it); a wrong one is forgotten and the pass looks");
    }
    {
        GivenBack(q), Unrefuse(IdOf(q));
        if (const KnownPlace* const kq = KnownOf(IdOf(q))) KnownForget(IdOf(q), kq->file, kq->number);
        HisTold(IdOf(q), 114, 1);
        const bool asked = !EntryOf(q).what && !Find(IdOf(q), Kind::Any) && ComingFor(q) && ComingFor(q)->file == 114;
        FiledEmpty(&g_his_filed);
        KnownAdd(IdOf(q), 110, 1);
        FFrames(1);
        BYTE* const got_q = Find(IdOf(q), Kind::Any);
        if (!(asked && got_q == q && EntryOf(q).file == 114)) printf("      (asked %d, got %d, written down as file %u number %u)\n", asked, got_q == q, EntryOf(q).file, EntryOf(q).number);
        Check(asked && got_q == q && EntryOf(q).placed == 1 && EntryOf(q).file == 114 && EntryOf(q).number == 1,
              "first use: a thing of his is written down with the place it was read at, also when the call that took it came with another place");
    }
    {
        wchar_t where[MAX_PATH * 2] = L"", program[MAX_PATH * 2] = L"", tail[40] = L"", tight[8] = L"";
        const DWORD length = GetModuleFileNameW(nullptr, program, ARRAYSIZE(program));
        wchar_t* const slash = length && length < ARRAYSIZE(program) ? wcsrchr(program, L'\\') : nullptr;
        if (slash) slash[1] = 0;
        _snwprintf_s(tail, _TRUNCATE, L"ds2coop\\places-%08X.bin", GameStamp());
        const bool made = PlacesPath(where, ARRAYSIZE(where));
        const size_t dir = wcslen(program);
        Check(GameStamp() && slash && made && !wcsncmp(where, program, dir) && !wcscmp(where + dir, tail) && !wcsstr(where, L"..") && !PlacesPath(tight, ARRAYSIZE(tight)) &&
                  !PlacesPath(where, static_cast<DWORD>(wcslen(where) + 2)),
              "known places: the file's name is the program's folder, then ds2coop, then the game's stamp, and nothing else; without room for the whole name there is no file");
    }
    wchar_t temp_dir[MAX_PATH];
    const DWORD temp_n = GetTempPathW(MAX_PATH, temp_dir);
    const bool named = temp_n && temp_n < MAX_PATH && _snwprintf_s(g_places_path, _TRUNCATE, L"%sds2coop-places-test-%lu.bin", temp_dir, GetCurrentProcessId()) > 0;
    DeleteFileW(g_places_path);
    LoadStep(false, nullptr), FilesStep(false), TidyIds(true), LoadStep(true, nullptr);
    FiledEmpty(&g_his_filed);
    memset(static_cast<void*>(l.refused), 0, sizeof(l.refused));
    PlacesAgain();
    const bool none_yet = g_places_file.state == 1 && !g_known.count;
    const Id seven = {0x4444, 5};
    KnownAdd(IdOf(d), 103, 1), KnownAdd(IdOf(k), 109, 1), KnownAdd(IdOf(a), 100, 1), KnownAdd(seven, 7, 9);
    KeepPlaces(false);
    const bool not_while_playing = GetFileAttributesW(g_places_path) == INVALID_FILE_ATTRIBUTES && g_known.changed;
    KeepPlaces(true);
    const bool written = GetFileAttributesW(g_places_path) != INVALID_FILE_ATTRIBUTES && g_places_file.writes == 1 && !g_known.changed;
    KnownAdd(Id{0x4445, 5}, 7, 10);
    KeepPlaces(true);
    const bool not_yet_again = g_places_file.writes == 1 && g_known.changed;
    KnownForget(Id{0x4445, 5}, 7, 10);
    g_places_file.written -= static_cast<LONG64>((kPlacesEvery + 1) * static_cast<double>(g_echo.freq));
    KeepPlaces(true);
    Check(named && none_yet && not_while_playing && written && not_yet_again && g_places_file.writes == 2 && !g_known.changed && !g_places_file.write_failed && !g_places_file.dead,
          "known places: they are written to a file of the mod's own only in a pause, a menu or a loading screen, and at most every 30 s");
    PlacesAgain();
    const int slot_fd = KnownSlot(IdOf(d));
    const bool read_back = g_places_file.state == 2 && g_places_file.read == 4 && !g_places_file.refused && g_known.count == 4 && !g_known.changed && slot_fd >= 0 && g_known.place[slot_fd].file == 103 &&
                           g_known.place[slot_fd].number == 1 && !g_known.fresh[slot_fd];
    const LONG passes2 = g_placer.passes;
    Name(d), FilesStep(true);
    const bool named_at_once = EntryOf(d).placed == 1 && g_placer.passes == passes2 && !g_placer.running;
    const bool brought = !Find(IdOf(k), Kind::Effect) && ComingFor(k);
    FFrames(1);
    Check(read_back && named_at_once && brought && Find(IdOf(k), Kind::Effect) == k,
          "known places: at the next start they are read again; a thing used in an earlier session needs no pass on the PC that names it and no word from the other PC on the PC that plays it");
    static BYTE fbuf[sizeof(PlacesHead) + 8 * sizeof(KnownPlace) + 64];
    const size_t flen = PlacesRead(fbuf, sizeof(fbuf)), fbody = sizeof(PlacesHead) + 4 * sizeof(KnownPlace);
    const bool whole_file = flen == fbody + 8;
    PlacesHead head, other;
    memcpy(&head, fbuf, sizeof(head));
    fbuf[sizeof(PlacesHead) + 20] ^= 1, PlacesWrite(fbuf, flen), PlacesAgain();
    const bool torn = g_places_file.state == 3 && !g_known.count;
    fbuf[sizeof(PlacesHead) + 20] ^= 1;
    other = head, other.stamp ^= 0x10;
    memcpy(fbuf, &other, sizeof(other)), PlacesSeal(fbuf, fbody), PlacesWrite(fbuf, flen), PlacesAgain();
    const bool other_game = g_places_file.state == 3 && !g_known.count;
    other = head, other.count = 5;
    memcpy(fbuf, &other, sizeof(other)), PlacesSeal(fbuf, fbody), PlacesWrite(fbuf, flen), PlacesAgain();
    bool lying = g_places_file.state == 3 && !g_known.count;
    other = head, other.count = 0xFFFFFFFFu;
    memcpy(fbuf, &other, sizeof(other)), PlacesSeal(fbuf, fbody), PlacesWrite(fbuf, flen), PlacesAgain();
    lying = lying && g_places_file.state == 3 && !g_known.count;
    memcpy(fbuf, &head, sizeof(head));
    KnownPlace e0, e1, e3;
    memcpy(&e0, fbuf + sizeof(head), sizeof(e0)), memcpy(&e1, fbuf + sizeof(head) + sizeof(e0), sizeof(e1)), memcpy(&e3, fbuf + sizeof(head) + 3 * sizeof(e0), sizeof(e3));
    const Id far_file = e3.id;
    e0.number = 1u << 24, e1.id = {}, e3.file = 0xFFFFFFFFu;
    memcpy(fbuf + sizeof(head), &e0, sizeof(e0)), memcpy(fbuf + sizeof(head) + sizeof(e0), &e1, sizeof(e1)), memcpy(fbuf + sizeof(head) + 3 * sizeof(e0), &e3, sizeof(e3));
    PlacesSeal(fbuf, fbody), PlacesWrite(fbuf, flen), PlacesAgain();
    const bool sorted = g_places_file.state == 2 && g_known.count == 2 && g_places_file.read == 2 && g_places_file.refused == 2 && KnownSlot(far_file) >= 0;
    const LONG own_wrong0 = w.own_wrong;
    const bool outside_own = !Find(far_file, Kind::Any) && KnownSlot(far_file) < 0 && w.own_wrong == own_wrong0 + 1 && !w.bad_place && RefusedFor(far_file, Kind::Any) < 2.5 && !w.dead && !l.dead;
    Check(whole_file && torn && other_game && lying && sorted && outside_own,
          "known places: a file that is torn, of another version of the game or wrong about its own length is not taken at all; in a good one a place without an id or with a number no file has is left out, "
          "and a file number the game does not have is refused where it is used");
    wchar_t good_path[MAX_PATH * 2];
    memcpy(good_path, g_places_path, sizeof(good_path));
    _snwprintf_s(g_places_path, _TRUNCATE, L"%sds2coop-no-such-folder-%lu\\places.bin", temp_dir, GetCurrentProcessId());
    KnownAdd(Id{0x4446, 5}, 7, 11);
    g_places_file.written = 0;
    KeepPlaces(true), KeepPlaces(true);
    const bool failed_once = g_places_file.write_failed == 1 && g_known.changed && !g_places_file.dead && g_places_file.error;
    g_places_path[0] = 0;
    g_places_file = PlacesFile{};
    KeepPlaces(true), KnownAdd(Id{0x4447, 5}, 7, 12), KeepPlaces(true);
    Check(failed_once && g_places_file.state == 0 && !g_places_file.writes && !g_places_file.write_failed, "known places: a write that fails is told once and not tried again in every frame; with no file named nothing is read or written");
    wchar_t fresh_path[MAX_PATH * 2 + 8];
    _snwprintf_s(fresh_path, _TRUNCATE, L"%s.new", good_path);
    DeleteFileW(good_path), DeleteFileW(fresh_path);
    KnownEmpty();
    for (int i = 0; i < kKnown; ++i) KnownAdd(Id{0x6000000ull + static_cast<uint64_t>(i), 12}, 9, static_cast<uint32_t>(i), i >= 4);
    const bool full = g_known.count == kKnown && g_known.from_file == kKnown - 4;
    const Id extra = {0x7000001, 12};
    const bool room_made = KnownAdd(extra, 9, 5) && g_known.count == kKnown && g_known.pushed_out == 1 && KnownSlot(extra) >= 0;
    int still = 0;
    for (int i = 0; i < kKnown; ++i) still += KnownSlot(Id{0x6000000ull + static_cast<uint64_t>(i), 12}) >= 0;
    bool first_four = true;
    for (int i = 0; i < 4; ++i) first_four = first_four && KnownSlot(Id{0x6000000ull + static_cast<uint64_t>(i), 12}) >= 0;
    for (int i = 0; i < kKnown; ++i) g_known.fresh[i] = true;
    Check(full && room_made && still == kKnown - 1 && first_four && !KnownAdd(Id{0x7000002, 12}, 9, 6) && g_known.no_room == 1 && g_known.count == kKnown,
          "known places: with no room left, one that this session has not seen or used makes room, never one it has; every other place is still found");
    KnownEmpty();
    g_places_file = PlacesFile{};

    g_apart = was_apart, g_my_filed = was_mine, g_linner = was_inner;
    FiledEmpty(&g_his_filed);
    memset(static_cast<void*>(l.refused), 0, sizeof(l.refused));
    TidyIds(true), LoadStep(false, nullptr), FilesStep(false);
    for (uint32_t file : {100u, 101u, 102u, 109u, 110u, 114u}) FLoaded(file, nullptr);
    Put(g_lm, 0x578, reinterpret_cast<uint64_t>(g_ls));
    SetGlobal(kStreamingManager, nullptr);
    (void)img;
}
