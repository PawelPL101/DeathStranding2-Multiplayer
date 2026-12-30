#pragma once

constexpr int kGhRoom = 0x800;
struct GhWorld {
    BYTE accounts[0x1D4200], profiles[0x200], profile[0x100], bridges[0x100], record[3][0x100], entry[0x50], real[0x100];
    BYTE hud[0x800], info[0x200], texts[0x200], row[0x40], widget[0x100];
    BYTE part[0x110][kGhRoom], sign[0x500], screen[0x100], set[0x300], place[0x100], box[0x80], size[0x40];
    BYTE* list[3];
    BYTE *writer[0x10], *star_of;
    int star_for;
    void* nothing[0x40];
    int handle, copies, asked, keys, ticks, icon;
    int64_t graded[5], liked;
    float level, bar;
    const BYTE* level_of;
};
static GhWorld* g_gh = nullptr;
static BYTE* GhText(const char* s, int n) {
    BYTE* const t = OwText(s, n);
    const int many = 1000000, no_hash = -1;
    return memcpy(t - 16, &many, 4), memcpy(t - 12, &no_hash, 4), t;
}
static void GhSetText(BYTE** t, const char* s, int n) { *t = GhText(s, n); }
static void GhSame(BYTE** to, BYTE* const* from) { *to = *from; }
static int GhNumber(char* out, const char*, int v) { return sprintf_s(out, 32, "%d", v); }
static BYTE** GhProfileText(BYTE** out, const int*, int) { return *out = GhText("total", 5), out; }
static void GhQuiet() {}
static void GhPartText(BYTE* part, BYTE* const* t, int) { memcpy(part + 0x360, t, 8); }
static void GhNameText(BYTE** out) { *out = GhText("a name", 6); }
static void GhFillIn(BYTE** t, int place, const BYTE* arg) {
    char s[32];
    if (!place && arg[8] && !strcmp(reinterpret_cast<const char*>(*t), "x{0}")) *t = GhText(s, sprintf_s(s, "x%d", Rd<int>(arg, 0)));
}
static void GhBigStar(BYTE* star, const int* account) { g_gh->star_of = star, g_gh->star_for = *account; }
static int* GhWhose(void*, int* out, uint32_t) { return *out = g_gh->handle, out; }
static int GhFirst(void*, const uint32_t*) { return 0; }
static BYTE* GhProfile(BYTE*, const int*) { return ++g_gh->asked, g_gh->entry; }
static uint8_t GhCopy(void*, const int*, BYTE*, uint8_t) { return ++g_gh->copies, static_cast<uint8_t>(4); }
static int GhNone(const BYTE*, const int*) { return -1; }
static int GhGrade(const int64_t* v) { return memcpy(g_gh->graded, v, 40), 7; }
static BYTE** GhGradeText(BYTE** out, int grade) {
    char s[16];
    return *out = GhText(s, sprintf_s(s, "grade %d", grade)), out;
}
static void GhTotal(const int64_t* v, BYTE** out) { g_gh->liked = *v, *out = GhText("likes", 5); }
static float GhLevel(const BYTE* r) { return g_gh->level_of = r, g_gh->level; }
static void GhBar(void*, float v) { g_gh->bar = v; }

static void GhKeyText(void*, const BYTE* key, BYTE** out) { g_gh->keys |= 1 << *key, *out = GhText("key", 3); }
static void GhStarTick(BYTE*) { ++g_gh->ticks; }
static BYTE* GhBox(BYTE*) { return g_gh->box; }
static void* GhIcon(int id) { return g_gh->icon = id, nullptr; }

static void GradeRehearsal(BYTE* img) {
    Grades& g = g_grades;
    Check(g.on && g.profile.written && g.copy.written && g.bridge.written && img[kProfileOf] == 0xE9 && img[kProfileCopy] == 0xE9 && img[kBridgeFind] == 0xE9, "grade: the game's code is as it was read, and the three hooks are in");
    {
        static NearPage page;
        const Detour keep[3] = {g.profile, g.copy, g.bridge};
        g.profile.Disable(), g.copy.Disable(), g.bridge.Disable();
        bool off = page.Allocate(img, 0x1000);
        PrepareGrades(page), off = off && g.on;
        for (uint32_t at : {kProfileOf + 12, kProfileCopy + 9, kBridgeFind + 11, 0xC60496u, 0xC604A0u, 0xC604D0u, 0xC3EE0Du, 0xC3EE22u, 0xC3EE40u, 0xC3EECBu, 0xC60134u, 0xC60229u, 0x1659D85u, 0x165CC24u, 0x15E1A3Fu, 0x15E19FBu, 0x165CE78u, 0x1472DD2u, 0x165AF6Du, 0x1659257u, 0x1659F10u, 0x165AE68u, 0x1659F3Cu, 0x165AE83u, 0xC604EEu, 0xC60512u, 0x15E1A64u, 0x15E1B00u, 0x165CEA6u, 0xC53A67u, 0x17E8303u, 0x17E8308u, 0x17E8314u, 0x17E8337u, 0x17E833Fu, 0x17E8353u, 0x17E8359u, 0x17E8431u, 0x17E8438u, 0x17E8473u, 0x17E84B0u, 0x17E6E14u, 0x1481610u, 0x14816B2u, 0x14816CDu}) {
            BYTE turned = static_cast<BYTE>(img[at] ^ 1);
            PutBack(img + at, &turned, 1);
            page.used = 0, PrepareGrades(page), off = off && !g.on && !page.used;
            turned ^= 1, PutBack(img + at, &turned, 1);
        }
        g.profile = keep[0], g.copy = keep[1], g.bridge = keep[2], g.on = true, OpenGrades();
        Check(off && g.on && img[kProfileOf] == 0xE9 && g_owners.on, "grade: one byte that differs, and only this part stays off");
    }
    static GhWorld* const w = static_cast<GhWorld*>(VirtualAlloc(nullptr, sizeof(GhWorld), MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
    g_gh = w;
    const struct { uint32_t at; const void* fn; } stands[] = {
        {kSetText, reinterpret_cast<const void*>(&GhSetText)}, {kFreeText, reinterpret_cast<const void*>(&OwFreeText)}, {0xA3A20, reinterpret_cast<const void*>(&GhSame)}, {0xA3940, reinterpret_cast<const void*>(&GhSame)},
        {0xEC930, reinterpret_cast<const void*>(&GhNumber)}, {0x147FEF0, reinterpret_cast<const void*>(&GhProfileText)}, {0x787E80, reinterpret_cast<const void*>(&GhPartText)}, {0x1472FB0, reinterpret_cast<const void*>(&GhQuiet)}, {0xA42C0, reinterpret_cast<const void*>(&GhNameText)}, {0x147FF90, reinterpret_cast<const void*>(&GhNameText)},
        {0x147A960, reinterpret_cast<const void*>(&GhFillIn)}, {0x15E1560, reinterpret_cast<const void*>(&GhBigStar)}, {0x15E1640, reinterpret_cast<const void*>(&GhQuiet)}, {0x783E30, reinterpret_cast<const void*>(&GhQuiet)}, {0x788C50, reinterpret_cast<const void*>(&GhQuiet)},
        {0x788A10, reinterpret_cast<const void*>(&GhQuiet)}, {0x16529B0, reinterpret_cast<const void*>(&GhBar)}, {0xC4D7C0, reinterpret_cast<const void*>(&GhLevel)}, {0x1473090, reinterpret_cast<const void*>(&GhWhose)},
        {0x1C2240, reinterpret_cast<const void*>(&GhFirst)}, {0x1487B20, reinterpret_cast<const void*>(&GhGrade)}, {0x14878D0, reinterpret_cast<const void*>(&GhGradeText)}, {0x14791A0, reinterpret_cast<const void*>(&GhTotal)},
        {0x102870, reinterpret_cast<const void*>(&GhKeyText)}, {0x15E16C0, reinterpret_cast<const void*>(&GhStarTick)}, {0x1482640, reinterpret_cast<const void*>(&GhIcon)}, {0xC51CC0, reinterpret_cast<const void*>(&GhQuiet)}};
    constexpr int kStands = ARRAYSIZE(stands);
    BYTE keep[kStands][14];
    for (int i = 0; i < kStands; ++i) memcpy(keep[i], img + stands[i].at, 14), StandIn(stands[i].at, stands[i].fn);
    const struct { uint32_t at; const void* to; } globals[] = {
        {0x2C173C0, reinterpret_cast<const void*>(&TryAcquireSRWLockExclusive)}, {0x2C173E8, reinterpret_cast<const void*>(&AcquireSRWLockShared)}, {0x2C173F0, reinterpret_cast<const void*>(&ReleaseSRWLockShared)},
        {0x2C17410, reinterpret_cast<const void*>(&TryEnterCriticalSection)}, {0x2C173F8, reinterpret_cast<const void*>(&EnterCriticalSection)}, {0x2C173A8, reinterpret_cast<const void*>(&LeaveCriticalSection)},
        {0x2C17958, reinterpret_cast<const void*>(&strncmp)}, {0x2C16B60, reinterpret_cast<const void*>(&memcmp)}, {kAccounts, w->accounts}, {kProfiles, w->profiles}, {0x623E678, w->bridges}, {0x623EBF8, w->texts}, {0x62473E0, nullptr}, {0x62473D8, w->writer},
        {0x63B9F08, img + kNoText}, {0x623E4D8, nullptr}, {0x623F9A0, nullptr}, {0x623F9A8, reinterpret_cast<const void*>(0x7FFFFFFFFFFFll)}};
    constexpr int kGlobals = ARRAYSIZE(globals);
    BYTE kept[kGlobals][8];
    for (int i = 0; i < kGlobals; ++i) memcpy(kept[i], img + globals[i].at, 8), SetGlobal(globals[i].at, globals[i].to);
    void* const original[3] = {g.profile.call_original, g.copy.call_original, g.bridge.call_original};
    g.profile.call_original = reinterpret_cast<void*>(&GhProfile), g.copy.call_original = reinterpret_cast<void*>(&GhCopy), g.bridge.call_original = reinterpret_cast<void*>(&GhNone);
    const int ours_was[2] = {g_owners.ours[0], g_owners.ours[1]};

    const uint64_t his_number = 76561190000001234ull;
    InitializeCriticalSection(AccountLock(w->accounts));
    const auto account = [&](int i, const char* id, const char* linked, BYTE kind) {
        BYTE* const p = w->accounts + i * 0x68;
        const int handle = static_cast<int>(0x80000000u | 3u << 14 | static_cast<uint32_t>(i)), users = 1000000;
        memcpy(p, &handle, 4), Put(p, 8, U(GhText(id, static_cast<int>(strlen(id))))), memcpy(p + 0x10, &users, 4), p[0x16] = kind;
        Put(p, 0x20, U(linked ? GhText(linked, static_cast<int>(strlen(linked))) : img + kNoText));
        return handle;
    };
    const int his = account(1, "n_Host_Two", nullptr, 7), third = account(2, "n_Somebody", nullptr, 7), real = account(3, "zygo_77", "steam_76561190000001234", 1), other = account(4, "zygo_78", "steam_7656119000000123", 1);
    g_owners.ours[0] = third, g_owners.ours[1] = his;
    const int friends[3] = {other, 0, real}, counts[3] = {5, 0, 30}, points[3] = {11, 0, 420}, more = 12, count = 3;
    for (int i = 0; i < 3; ++i) {
        w->list[i] = friends[i] ? w->record[i] : nullptr;
        memcpy(w->record[i], &friends[i], 4), memcpy(w->record[i] + 0x14, &counts[i], 4), memcpy(w->record[i] + 0x18, &points[i], 4), memcpy(w->record[i] + 0x74, &more, 4);
    }
    w->record[2][0x7C] = 2, w->record[0][0x7C] = 0xFD;
    memcpy(w->bridges + 0x70, &count, 4), Put(w->bridges, 0x78, U(w->list));
    const int64_t mine[kGradeNumbers] = {101, 202, 303, 404, 505, 6000, 700}, theirs[kGradeNumbers] = {11, 22, 33, 44, 55, 1000, 234};
    const int my_marks[kGradeMarks] = {71, 72, 73, 74}, his_marks[kGradeMarks] = {40, 30, 20, 10};
    Put(w->profiles, 0x30, U(w->profile)), memcpy(w->profile + 0x20, mine, sizeof(mine));
    memcpy(w->profile + 0x6C, my_marks, 12), memcpy(w->profile + 0x80, &my_marks[3], 4);
    w->entry[0] = 1, Put(w->entry, 0x30, U(w->real));
    const int64_t reals[5] = {1, 2, 3, 4, 5};
    memcpy(w->real + 0x20, reals, sizeof(reals));
    Put(w->texts, 0xA0, U(w->texts));
    const int one = 1;
    Put(w->texts, 0x28, U(w->row)), memcpy(w->texts + 0x34, &one, 4), memcpy(w->row + 8, &one, 4);
    for (void*& f : w->nothing) f = reinterpret_cast<void*>(&GhQuiet);
    w->writer[0] = reinterpret_cast<BYTE*>(w->nothing);

    BYTE* const code = static_cast<BYTE*>(VirtualAlloc(nullptr, 0x1000, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE));
    BYTE enter[] = {0x57, 0x48, 0x81, 0xEC, 0x20, 0x01, 0, 0, 0x48, 0x8B, 0xF9, 0xC5, 0xF8, 0x29, 0xB4, 0x24, 0xE0, 0, 0, 0, 0xFF, 0x25, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
    Put(enter, 26, U(img + 0x15E18E5)), memcpy(code, enter, sizeof(enter));
    BYTE drawing[2];
    static const BYTE skips[2] = {0x90, 0xE9};
    memcpy(drawing, img + 0x15E1C19, 2);
    const bool as_read = drawing[0] == 0x0F && drawing[1] == 0x84 && img[0x15E18E5] == 0x80 && img[0x15E18E6] == 0x7F;
    PutBack(img + 0x15E1C19, skips, 2);
    const auto star = [&](int handle) {
        w->handle = handle, memset(w->widget, 0, sizeof(w->widget)), w->profiles[0x150] = w->profiles[0x151] = 0, w->asked = 0;
        reinterpret_cast<void (*)(BYTE*)>(code)(w->widget);
    };
    const auto star_is = [&](int64_t a, int64_t b, int64_t c, int64_t d, int64_t e) {
        const int64_t v[5] = {a, b, c, d, e};
        return !memcmp(w->widget + 0x70, v, sizeof(v));
    };
    const auto quiet = [&] { return !w->profiles[0x150] && !w->profiles[0x151]; };
    const auto words = [&](int handle, BYTE key) -> const char* {
        BYTE* out = nullptr;
        memcpy(w->row + 4, &handle, 4), memset(w->graded, 0, sizeof(w->graded)), w->liked = -5, w->copies = 0;
        reinterpret_cast<BYTE** (*)(BYTE*, BYTE**, uint32_t, BYTE)>(img + 0x1472CB0)(w->texts, &out, 1, key);
        return reinterpret_cast<const char*>(out);
    };
    BYTE* const before = GhText("before", 6);
    const auto parts = [&](int handle, uint32_t draw) {
        for (int i = 0; i < 0x100; ++i) {
            BYTE* const p = w->part[i];
            memset(p, 0, kGhRoom), Put(p, 0, U(w->nothing)), Put(p, 0x120, U(w->part[0x100])), Put(p, 0x360, U(before)), Put(w->hud, static_cast<size_t>(i) * 8, U(p));
        }
        memset(w->info, 0, sizeof(w->info)), memcpy(w->info + 0xB4, &handle, 4), w->bar = -9, w->level_of = nullptr, w->star_for = 0, w->star_of = nullptr, w->copies = 0, w->asked = 0;
        const int liked = 77;
        memcpy(w->info + 0xBC, &liked, 4), Put(w->hud, 0x7A8, 0);
        reinterpret_cast<void (*)(BYTE*, BYTE*)>(img + draw)(w->hud, w->info);
    };
    const auto small_stars = [&](int handle) { parts(handle, 0x165CBC0); };
    const auto shown = [&](uint32_t part) { return w->part[part / 8][0x15E] == 1; };
    const auto says = [&](uint32_t part, const char* text) { return !strcmp(Rd<const char*>(w->part[part / 8], 0x360), text); };

    LONG64 now = 100 * g_echo.freq;
    GradeIn in = {};
    in.now = now;
    GradeStep(g, g_owners, in);
    const bool none = !g.mine[0].state && !g.shown.handle;
    star(his), Check(as_read && none && star_is(-1, -1, -1, -1, -1) && quiet() && !w->asked, "grade: nothing came from him: the star stays empty, and the game is not told to ask its service");
    words(his, 3);
    const bool no_words = !w->graded[0] && w->copies == 1;
    small_stars(his), Check(no_words && !shown(0x580) && !shown(0x5E8) && !w->level_of, "grade: nothing came from him: no words and no small stars either");

    in.tells = true, GradeStep(g, g_owners, in);
    const bool told = g.mine[0].state == 2 && !memcmp(g.mine[0].number, mine, sizeof(mine)) && !memcmp(g.mine[0].mark, my_marks, sizeof(my_marks));
    int64_t other_likes = 9999;
    memcpy(w->profile + 0x48, &other_likes, 8), in.now += g_echo.freq, GradeStep(g, g_owners, in);
    const bool waits = g.mine[0].number[5] == 6000;
    in.now += 2 * g_echo.freq, GradeStep(g, g_owners, in);
    Check(told && waits && g.mine[0].number[5] == 9999, "grade: this PC tells its own seven numbers and four counts as the game keeps them, and looks again every two seconds");
    Put(w->profiles, 0x30, 0), in.now += 3 * g_echo.freq, GradeStep(g, g_owners, in);
    const bool unknown = !g.mine[0].state;
    Put(w->profiles, 0x30, U(w->profile)), other_likes = -1, memcpy(w->profile + 0x48, &other_likes, 8), in.now += 3 * g_echo.freq, GradeStep(g, g_owners, in);
    Check(unknown && !g.mine[0].state, "grade: while the game does not know its own numbers nothing is told");
    memcpy(w->profile + 0x20, mine, sizeof(mine)), in.now += 3 * g_echo.freq, GradeStep(g, g_owners, in);

    static Tables out_t, in_t;
    static BYTE empty[8];
    static Courier way, back;
    static Grades far_side;
    for (Tables* t : {&out_t, &in_t}) {
        for (int k = 0; k < 17; ++k) t->table[k].first = empty, t->table[k].stride = 8, t->table[k].slots = 1, t->table[k].live = [](const Table&, const BYTE*, int, uint64_t* key) { return *key = 0, false; };
        t->tables = 17;
    }
    SetGradeTableAt(&out_t, far_side.mine, &far_side), SetGradeTableAt(&in_t, g.his, &g);
    bool sound = out_t.tables == kGradeTable + 1 && in_t.tables == kGradeTable + 1 && OpenTables(&out_t) && OpenTables(&in_t) && OpenCourier(&way) && OpenCourier(&back);
    const auto cross = [&] {
        for (int i = 0; i < 30; ++i) {
            now += g_echo.freq / 60, SendTables(&out_t, &way);
            static BYTE packet[4096];
            const int n = PutParcels(&way, now, g_echo.freq / 10, packet, sizeof(packet));
            if (i % 3) sound = GetParcels(&back, packet, n, false, true) >= 0 && sound;
            while (const Parcel* p = NextParcel(&back)) sound = TakeParcel(&in_t, p->data, p->bytes, 0) && sound, Opened(&back);
            const int a = PutParcels(&back, now, g_echo.freq / 10, packet, sizeof(packet));
            GetParcels(&way, packet, a, true, false);
        }
    };
    far_side.mine[0].state = 2, memcpy(far_side.mine[0].number, theirs, sizeof(theirs)), memcpy(far_side.mine[0].mark, his_marks, sizeof(his_marks)), cross();
    const bool came = g.his[0].state == 2 && !memcmp(g.his[0].number, theirs, sizeof(theirs)) && !memcmp(g.his[0].mark, his_marks, sizeof(his_marks));
    GradeStep(g, g_owners, in);
    const bool nameless = !g.shown.handle;
    in.his_name = "Host_Two", GradeStep(g, g_owners, in);
    Check(sound && came && nameless && g.shown.handle == his && !*g.shown.steam, "grade: his numbers cross the line and belong to the buildings with his name");

    star(his);
    const bool his_star = star_is(55, 11, 22, 33, 44) && quiet() && !w->asked && !w->widget[0x6D];
    star(third);
    const bool third_star = star_is(-1, -1, -1, -1, -1) && quiet() && !w->asked;
    star(real);
    const bool real_star = star_is(5, 1, 2, 3, 4) && w->asked == 1;
    star(1);
    Check(his_star, "grade: the game's own star gets his five numbers in their places, and never asks its profiles or its service for him");
    Check(third_star && real_star && star_is(505, 101, 202, 303, 404), "grade: a third player's building stays without a star; a real online player and I get what the game has");
    const auto made_up = [&](uint32_t at, int handle) {
        BYTE jump[] = {0x48, 0x83, 0xEC, 0x28, 0x48, 0xB8, 0, 0, 0, 0, 0, 0, 0, 0, 0xFF, 0xE0}, was[5];
        static const BYTE home[5] = {0x48, 0x83, 0xC4, 0x28, 0xC3};
        Put(jump, 6, U(img + at - 5)), memcpy(code + 0x100, jump, sizeof(jump)), memcpy(was, img + at, 5), PutBack(img + at, home, 5);
        const bool yes = reinterpret_cast<uint8_t (*)(BYTE*)>(code + 0x100)(w->accounts + (handle & 0x3FFF) * 0x68 + 8) != 0;
        return PutBack(img + at, was, 5), yes;
    };
    Check(!made_up(kTagAsks, his) && !made_up(kStarsAsk, his) && made_up(kTagAsks, third) && made_up(kStarsAsk, third) && !made_up(kTagAsks, real) && !made_up(kFrameAsks, his) && made_up(kFrameAsks, third) && !made_up(kFrameAsks, real), "grade: the tag and its frame takes the layout of a real player for his buildings alone");
    const bool lone = made_up(kGradeAsks, his);
    t_grade_given = third;
    Check(lone && made_up(kGradeAsks, his) && !t_grade_given && made_up(0x1E1719E, his) && made_up(0x1E174EF, his) && made_up(0xC4838F, his) && made_up(0xC522C0, his), "grade: without the mod's own row in its hand the star keeps him a made-up player, and so does everybody else who asks, above all who asks the service");

    const char* const grade_words = words(his, 3);
    const int64_t order[5] = {55, 11, 22, 33, 44};
    const bool grade_said = !strcmp(grade_words, "grade 7") && !memcmp(w->graded, order, sizeof(order)) && !w->copies;
    words(his, 1);
    const bool likes_said = w->liked == 1234 && !w->copies;
    words(third, 3);
    Check(grade_said && likes_said && w->copies == 1 && !w->graded[0], "grade: the game's own words count his grade and all his likes from his numbers; for a third player they stay as they were");

    w->level = 3.5f, small_stars(his);
    Check(shown(0x580) && shown(0x5A8) && says(0x5C0, "-") && says(0x5D0, "-") && !shown(0x5E8) && w->bar == -9 && !w->level_of, "stars: his number on Steam is not known: no small stars, only the game's own dash");
    in.his_steam = his_number + 1, GradeStep(g, g_owners, in), small_stars(his);
    Check(!strcmp(g.shown.steam, "steam_76561190000001235") && !shown(0x5E8) && says(0x5C0, "-") && !w->level_of, "stars: he is not in my game's own list: no small stars, only the game's own dash");
    in.his_steam = his_number, GradeStep(g, g_owners, in), small_stars(his);
    Check(shown(0x5E8) && w->level_of == w->record[2] && fabs(w->bar - 0.7f) < 0.001f && says(0x5C0, "42") && says(0x5D0, "420"), "stars: he is in my game's own list: his row and nobody else's gives the level");
    small_stars(third);
    Check(!shown(0x580) && !shown(0x5E8) && !w->level_of, "stars: a third player's building gets none");
    Put(w->accounts + 3 * 0x68, 8, U(GhText("steam_76561190000001234", 23))), Put(w->accounts + 3 * 0x68, 0x20, 0), small_stars(his);
    const bool direct = w->level_of == w->record[2];
    const int gone = 0;
    memcpy(w->accounts + 3 * 0x68, &gone, 4), small_stars(his);
    Check(direct && !shown(0x5E8), "stars: a row whose account is his Steam account itself counts too, one whose account is gone does not");
    account(3, "zygo_77", "steam_76561190000001234", 1);
    bool untouched = true;
    for (int i = 0; i < 3; ++i) untouched = untouched && Rd<int>(w->record[i], 0x14) == counts[i] && Rd<int>(w->record[i], 0x18) == points[i] && Rd<int>(w->record[i], 0x74) == more;
    Check(untouched && Rd<int>(w->bridges, 0x70) == count, "stars: my game's own list is only read");

    const auto whole_tag = [&](int handle) { parts(handle, 0x1659D00); };
    const auto marks_are = [&](bool top, bool any, bool low, bool middle, bool high) { return shown(0x380) == (top || any) && shown(0x3A0) == top && shown(0x3E0) == top && shown(0x3D8) == any && shown(0x388) == low && shown(0x390) == middle && shown(0x398) == high; };
    const auto he_did = [&](int a, int b, int c, int d) {
        const int v[kGradeMarks] = {a, b, c, d};
        memcpy(g.his[0].mark, v, sizeof(v)), GradeStep(g, g_owners, in), whole_tag(his);
    };
    whole_tag(his);
    const bool his_tag = shown(0x368) && !shown(0x360) && !shown(0x370) && w->star_of == w->hud + 0x3E8 && w->star_for == his && w->hud[0x7AE] == 1 && !w->copies && !w->asked && quiet();
    Check(his_tag && marks_are(true, false, false, false, false) && says(0x3E0, "x10"), "tag: the game's whole name tag, run for his building: the layout of an online player, his big star, and his own count at the highest mark");
    he_did(40, 30, 20, 0);
    bool each = marks_are(false, true, false, false, true) && says(0x3D8, "x20");
    he_did(40, 30, 0, 0), each = each && marks_are(false, true, false, true, false) && says(0x3D8, "x30");
    he_did(40, 0, 0, 0), each = each && marks_are(false, true, true, false, false) && says(0x3D8, "x40");
    Check(each, "tag: without the highest mark the next one he has is shown, each with its own count");
    he_did(0, 0, 0, 0), Check(shown(0x368) && marks_are(false, false, false, false, false), "tag: he has none of them: none is shown");
    he_did(40, 30, 20, 10);
    const bool contract = shown(0x3A8);
    w->record[2][0x7C] = 0xFD, whole_tag(his);
    const bool no_contract = !shown(0x3A8);
    w->record[2][0x7C] = 2, in.his_steam = his_number + 1, GradeStep(g, g_owners, in), whole_tag(his);
    Check(contract && no_contract && !shown(0x3A8) && shown(0x3E0), "tag: the contract mark is what my game's own list says of him, and is not there when he is not in the list");
    in.his_steam = his_number, GradeStep(g, g_owners, in);
    whole_tag(third);
    const bool third_tag = !shown(0x368) && marks_are(false, false, false, false, false) && !shown(0x3A8) && w->copies == 1;
    whole_tag(real);
    Check(third_tag && shown(0x368) && marks_are(false, false, false, false, false) && w->copies == 1, "tag: a third player's building keeps the plain layout without marks, and a real online player is left to the game");
    const auto likes_box = [&](int handle, bool online) { return parts(handle, 0x165AF10), shown(0x4A8) && shown(0x4C0) == online && shown(0x4B0) == !online && says(online ? 0x4C8 : 0x4B8, "77") && says(online ? 0x4B8 : 0x4C8, "before"); };
    const bool box = likes_box(his, true);
    Check(box && likes_box(real, true) && likes_box(third, false) && likes_box(1, false), "tag: his building has the likes box of an online player with the building's own likes in it; a third player's and mine have the plain one");

    void* boxes[2] = {reinterpret_cast<void*>(&GhBox), reinterpret_cast<void*>(&GhBox)};
    const int wide = 100;
    Put(w->screen, 0xE8, U(w->set)), Put(w->box, 0x20, U(w->size)), memcpy(w->size + 0x2C, &wide, 4);
    const auto draw_sign = [&] { reinterpret_cast<void (*)(BYTE*, BYTE*, float)>(img + 0x17E8130)(w->screen, w->sign, 0.016f); };
    const auto sign = [&](int handle) {
        memset(w->sign, 0, sizeof(w->sign)), memcpy(w->sign + 0x2C, &handle, 4), w->sign[0x31] = 1, Put(w->sign, 0xB8, U(w->place));
        for (int at = 0x2D8; at <= 0x428; at += 8) {
            BYTE* const p = w->part[at / 8];
            memset(p, 0, kGhRoom), Put(p, 0, U(w->nothing)), Put(p, 0x120, U(w->part[0x100])), Put(p, 0x360, U(before)), p[0x15E] = 1;
            if (at < 0x310 || at >= 0x3C0) Put(w->sign, at, U(p));
        }
        Put(w->part[0x100], 0xB0, U(boxes));
        w->star_of = nullptr, w->star_for = w->copies = w->asked = w->keys = w->ticks = 0, w->level_of = nullptr, draw_sign();
    };
    const auto lit = [&](uint32_t part) { return w->part[part / 8][0x15E] == 1; };
    const auto online = [&] { return lit(0x2E8) && !lit(0x2E0) && lit(0x2F0) && lit(0x300) && !lit(0x2F8) && lit(0x410) && !lit(0x400); };
    const auto level_is = [&](float left) { return lit(0x420) && fabs(Rd<float>(w->part[0x428 / 8], 0x1A0) - left) < 0.01f; };
    const auto signs_are = [&](uint32_t mark, const char* text) {
        bool as = lit(0x3C8) == (mark != 0);
        for (uint32_t at : {0x3D0u, 0x3D8u, 0x3E0u, 0x3E8u}) as = as && lit(at) == (at == mark);
        return as && (!mark || says(mark == 0x3E8 ? 0x3F8 : 0x3F0, text)) && lit(0x3F8) == (mark == 0x3E8);
    };
    w->record[2][0x7C] = 2, sign(his);
    Check(online() && w->star_of == w->sign + 0x310 && w->star_for == his && lit(0x308), "sign: the game's own sign over a building, run whole for his: the layout of a real player, his grade, his likes and his big star");
    Check((w->keys & 0xA) == 0xA && signs_are(0x3E8, "x10") && !w->copies && !w->asked && quiet(), "sign: his own count at the highest mark, both words are asked for, and nobody asks the game's profiles for him");
    Check(level_is(15) && lit(0x3C0) && w->level_of == w->record[2], "sign: the connection level and the contract are those of his row in my game's own list");
    const int stars_before = g.sign_marks;
    w->sign[0x31] = 0;
    for (int i = 0; i < 100; ++i) draw_sign();
    Check(w->sign[0x430] == 1 && w->ticks == 100 && g.sign_marks == stars_before && signs_are(0x3E8, "x10"), "sign: it is made once and then only its star runs on, not all of it in every frame");
    const auto he_has = [&](int a, int b, int c, int d) {
        const int v[kGradeMarks] = {a, b, c, d};
        memcpy(g.his[0].mark, v, sizeof(v)), GradeStep(g, g_owners, in), sign(his);
    };
    he_has(40, 30, 20, 0);
    bool each_sign = signs_are(0x3E0, "x20");
    he_has(40, 30, 0, 0), each_sign = each_sign && signs_are(0x3D8, "x30");
    he_has(40, 0, 0, 0), each_sign = each_sign && signs_are(0x3D0, "x40");
    he_has(0, 0, 0, 0), each_sign = each_sign && signs_are(0, "");
    he_has(40, 30, 20, 10), Check(each_sign, "sign: without the highest mark the next one he has, each with its own count, and none when he has none");
    const LONG no_steam = g.no_steam;
    in.his_steam = 0, GradeStep(g, g_owners, in), sign(his);
    const bool lan = online() && level_is(50) && !lit(0x3C0) && !w->level_of && g.no_steam == no_steam + 1 && signs_are(0x3E8, "x10") && w->star_for == his;
    in.his_steam = his_number + 1, GradeStep(g, g_owners, in), sign(his);
    const bool stranger = online() && level_is(50) && !lit(0x3C0) && !w->level_of;
    Check(lan && stranger, "sign: over a home network, or when he is not in the list, the level is the empty one the game has for a stranger, no contract, and all the rest is there");
    const auto map_level = [&](int handle) { return reinterpret_cast<float (*)(const int*)>(img + 0x14815D0)(&handle); };
    const auto map_contract = [&](int handle) { return w->icon = 0, reinterpret_cast<void* (*)(const int*)>(img + 0x1481670)(&handle), w->icon; };
    const bool map_none = map_level(his) == 0 && map_contract(his) == 0xF3;
    in.his_steam = his_number, GradeStep(g, g_owners, in);
    Check(map_none && map_level(his) == 3.5f && map_contract(his) == 0xF1 && map_level(third) == 0 && map_contract(third) == 0xF3, "map: the level and the contract of his row there too, and nothing without it or for a third player");
    const LONG third_was = g.seen[1].not_his, his_was = g.seen[1].his, set_was = g.seen[0].his, words_was = g.seen[5].not_his;
    sign(third);
    const bool third_sign = lit(0x2E0) && !lit(0x2E8) && !lit(0x2F0) && !lit(0x410) && !w->star_of && !lit(0x308) && signs_are(0, "") && w->copies == 1 && w->sign[0x430] == 1;
    sign(real);
    Check(third_sign && online() && w->copies == 1 && w->star_for == real, "sign: a third player's building keeps the plain sign, and a real online player is left to the game");
    sign(his), words(third, 3);
    const bool still = made_up(kSignSet, his) && !made_up(kMapAsks, his);
    Check(still && g.seen[1].not_his == third_was + 1 && g.seen[1].his == his_was + 1 && g.seen[0].his == set_was + 1 && g.seen[5].not_his == words_was + 1, "grade: each place that asks is counted, his apart from the others, and counting changes no answer");

    {
        const auto steam_was = g_pair.wire.pair.steam;
        const auto peer_was = g_pair.wire.peer;
        const uint64_t seat_was = g_steam_wire.seat[1].id;
        g_steam_wire.seat[1].id = his_number, g_pair.wire.peer.sin_addr.s_addr = SteamLabel(1), g_pair.wire.pair.steam = nullptr;
        const bool home = !HisSteamId();
        g_pair.wire.pair.steam = &g_steam_wire;
        const bool seat = HisSteamId() == his_number;
        g_pair.wire.peer.sin_addr.s_addr = 0x0100007F;
        Check(home && seat && !HisSteamId(), "stars: his number on Steam is the one the line goes to, and over a home network there is none");
        g_pair.wire.pair.steam = steam_was, g_pair.wire.peer = peer_was, g_steam_wire.seat[1].id = seat_was;
    }

    far_side.mine[0].number[0] = 12, cross(), GradeStep(g, g_owners, in), star(his);
    const bool changed = star_is(55, 12, 22, 33, 44);
    const LONG refused = g.refused;
    far_side.mine[0].number[1] = -7, cross();
    const bool bad = g.refused > refused;
    GradeRow r = {2, 0, {}, {}};
    bool good = GoodGrade(r);
    for (int& v : r.mark) v = kMarkMost, good = good && GoodGrade(r), v = kMarkMost + 1, good = good && !GoodGrade(r), v = -1, good = good && !GoodGrade(r), v = 0;
    for (int i = 0; i < kGradeNumbers; ++i) {
        r.number[i] = kGradeMost, good = good && GoodGrade(r), r.number[i] = kGradeMost + 1, good = good && !GoodGrade(r), r.number[i] = -1, good = good && !GoodGrade(r), r.number[i] = 0;
    }
    Check(changed && bad && good, "grade: a change comes through, and a number that makes no sense is refused");
    g.his[0] = {2, 0, {}, {}}, memcpy(g.his[0].number, theirs, sizeof(theirs)), GradeStep(g, g_owners, in);

    static char said[4000];
    static size_t longest = 0;
    const auto log_was = g_log_now;
    said[0] = 0, g_log_now = [](const char* f, ...) { const size_t n = strlen(said); va_list v; va_start(v, f), _vsnprintf_s(said + n, sizeof(said) - n, _TRUNCATE, f, v), va_end(v), longest = strlen(said) - n > longest ? strlen(said) - n : longest; };
    LogGrades(), g_log_now = log_was;
    Check(strlen(said) > 100 && longest < 850 && strstr(said, "the sign drawn") && !strstr(said, "OFF") && !strstr(said, "Host_Two") && !strstr(said, "7656") && !strstr(said, "steam_"), "grade: the log says how often, and never a name or an account");
    printf("  %s\n", said);

    {
        static BYTE rows[16 * 0x50], known[2][0x100];
        static Owners w2;
        const int64_t first[kGradeNumbers] = {956, 312, 312, 32, 5, 6, 1346}, second[kGradeNumbers] = {1, 2, 3, 4, 5, 6, 7};
        const int marks[kGradeMarks] = {9, 8, 7, 6}, cap = 16, used = 1;
        const auto row = [&](int at, int account_of, BYTE state, const BYTE* profile) { BYTE* const e = rows + at * 0x50; memset(e, 0, 0x50), e[0] = state, Put(e, 0x30, U(profile)), memcpy(e + 0x40, &account_of, 4), memcpy(e + 0x48, &used, 4); };
        for (int i = 0; i < 2; ++i) memcpy(known[i] + 0x20, i ? second : first, sizeof(first)), memcpy(known[i] + 0x6C, marks, 12), memcpy(known[i] + 0x80, &marks[3], 4);
        const auto called = [&](int i, const char* name) { Put(w->accounts + i * 0x68, 0x28, U(GhText(name, static_cast<int>(strlen(name))))); };
        Put(w->profiles, kProfileTable, U(rows)), memcpy(w->profiles + kProfileTable + 0xC, &cap, 4);
        const int first_one = account(5, "steam_1", nullptr, 1), second_one = account(6, "steam_2", nullptr, 1), dark = account(7, "steam_3", nullptr, 1), mods = account(8, "n_Copy", nullptr, 7);
        called(5, "Somebody"), called(6, "Else"), called(7, "Dark"), called(8, "Copy");
        row(3, first_one, 0, known[0]), row(9, second_one, 1, known[1]), row(11, dark, 5, known[1]), row(12, mods, 0, known[1]);
        w2.ours[0] = mods;
        const int builders[] = {first_one, first_one, 0, second_one, dark, mods, first_one};
        for (int i = 0; i < 7; ++i) w2.done[i * 3].builder = builders[i];
        w->copies = 0, TellStrangers(far_side, w2);
        int told_rows = 0;
        for (const StrangerRow& told_one : far_side.my_strangers) told_rows += told_one.grade.state == 2;
        const StrangerRow &a = far_side.my_strangers[0], &b = far_side.my_strangers[1];
        Check(told_rows == 2 && !strcmp(a.name, "Somebody") && !memcmp(a.grade.number, first, sizeof(first)) && !memcmp(a.grade.mark, marks, sizeof(marks)) && !strcmp(b.name, "Else") && b.grade.number[6] == 7 && far_side.not_known == 1 && quiet() && !w->copies,
              "strangers: who else has built here is told once each with the grade my game knows; one it does not know is left out, and the service is not asked");
        static Tables tell, play;
        static Courier there, home;
        for (Tables* t : {&tell, &play}) {
            for (int k = 0; k < 17; ++k) t->table[k] = out_t.table[k];
            t->tables = 17;
        }
        SetStrangerTableAt(&tell, far_side.my_strangers, &far_side), SetStrangerTableAt(&play, g.his_strangers, &g);
        bool open = play.tables == kStrangerTable + 1 && OpenTables(&tell) && OpenTables(&play) && OpenCourier(&there) && OpenCourier(&home);
        const auto over = [&] {
            for (int i = 0; i < 40; ++i) {
                now += g_echo.freq / 60, SendTables(&tell, &there);
                static BYTE packet[4096];
                const int n = PutParcels(&there, now, g_echo.freq / 10, packet, sizeof(packet));
                if (i % 3) open = GetParcels(&home, packet, n, false, true) >= 0 && open;
                while (const Parcel* p = NextParcel(&home)) open = TakeParcel(&play, p->data, p->bytes, 0) && open, Opened(&home);
                GetParcels(&there, packet, PutParcels(&home, now, g_echo.freq / 10, packet, sizeof(packet)), true, false);
            }
        };
        over();
        const auto look = [&] { for (int i = 0; i < kStrangers; ++i) GradeStep(g, g_owners, in); };
        in.his_name = "Host_Two", look();
        GradeShown s;
        const bool here = GradeOf(g, third, &s) && s.number[6] == 1346 && s.mark[3] == 6 && !*s.steam && g.strangers == 1;
        star(third);
        Check(open && here && star_is(first[4], first[0], first[1], first[2], first[3]) && quiet(), "strangers: it crosses the line and belongs to the buildings with that name here: the same star as on his PC");
        const bool own_one = GradeOf(g, his, &s) && s.number[6] == 234;
        Check(own_one && !GradeOf(g, real, &s), "strangers: the other player keeps his own, and an account of my own game is left alone");
        const int64_t higher = 5000;
        memcpy(known[0] + 0x50, &higher, 8), TellStrangers(far_side, w2), over(), look();
        const bool follows = GradeOf(g, third, &s) && s.number[6] == 5000;
        for (OwnerDone& x : w2.done) x.builder = 0;
        TellStrangers(far_side, w2), over(), look();
        Check(follows && !GradeOf(g, third, &s) && !g.strangers, "strangers: a new number follows, and when nothing of his stands there any more it is gone");
        StrangerRow odd_name = {};
        odd_name.grade.state = 2, strcpy_s(odd_name.name, "<Mark>");
        far_side.my_strangers[4] = odd_name, over();
        const bool name_refused = g.his_strangers[4].grade.state != 2;
        const LONG turned_down = g.refused;
        Check(name_refused && turned_down > 0, "strangers: a name that makes no sense is refused");
        g.refused = 0;
        for (int i = 0; i < 200; ++i) w2.done[i].builder = static_cast<int>(0x80000000u | 9u << 14 | static_cast<uint32_t>(i + 20));
        TellStrangers(far_side, w2);
        Check(far_side.no_stranger_room == 200 - kStrangers && far_side.not_known == kStrangers, "strangers: more than there is room for are counted");
        memset(w->profiles + kProfileTable, 0, 0x10), memset(g.his_strangers, 0, sizeof(g.his_strangers)), look();
    }

    in.his_name = nullptr, GradeStep(g, g_owners, in), star(his);
    const bool left = !g.shown.handle && star_is(-1, -1, -1, -1, -1) && quiet() && !w->asked && made_up(kTagAsks, his);
    in.his_name = "Host_Two", g.his[0] = {}, GradeStep(g, g_owners, in);
    Check(left && !g.shown.handle, "grade: when he is gone, or his numbers are, the tag is as before");
    g.his[0] = {2, 0, {}, {}}, memcpy(g.his[0].number, theirs, sizeof(theirs)), GradeStep(g, g_owners, in);

    BYTE list[8];
    memcpy(list, w->bridges + 0x78, 8), Put(w->bridges, 0x78, 0x10), small_stars(his), memcpy(w->bridges + 0x78, list, 8);
    const bool fell = g.dead && !shown(0x5E8);
    star(his);
    const bool plain = star_is(0, 0, 0, 0, 0) && w->asked == 1 && quiet() && made_up(kTagAsks, his);
    const bool free = TryEnterCriticalSection(AccountLock(w->accounts)) != 0;
    if (free) LeaveCriticalSection(AccountLock(w->accounts));
    Check(fell && plain && free && !g_owners.dead && !g_owners.hook_dead, "grade: after a fault only this is off, and the tag is as before");

    g.dead = 0, g.mine[0] = {}, g.his[0] = {}, g.shown = {}, g.asked = 0, g.refused = 0, t_grade_given = 0;
    for (GradeSeen& e : g.seen) e.his = e.not_his = 0;
    PutBack(img + 0x15E1C19, drawing, 2), VirtualFree(code, 0, MEM_RELEASE);
    g_owners.ours[0] = ours_was[0], g_owners.ours[1] = ours_was[1];
    g.profile.call_original = original[0], g.copy.call_original = original[1], g.bridge.call_original = original[2];
    for (int i = 0; i < kStands; ++i) PutBack(img + stands[i].at, keep[i], 14);
    for (int i = 0; i < kGlobals; ++i) SetGlobal(globals[i].at, Rd<void*>(kept[i], 0));
    DeleteCriticalSection(AccountLock(w->accounts));
}
