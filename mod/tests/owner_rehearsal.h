#pragma once

struct OwWorld {
    BdWorld w;
    BYTE holder[0x400], list[0x300], entry[256][0xC0];
    BYTE* entries[256];
    uint64_t queue[64];
    BYTE accounts[0x1D4200];
    BYTE feed[0x1000], feed_holder[0x100], lines[0x40], line[24][0x80], popup[0x1240], rule[0x40];
    BYTE* all_lines[24];
    int next, given;
    int asked, sent, used, lines_wrong;
    char shown[64][96];
    int shows;
    char saved[64][96];
    int saves, saved_likes, saved_mod;
    bool busy;
};
static OwWorld* g_ow = nullptr;
static int g_ow_texts = 0;
static BYTE* OwText(const char* s, int n) {
    static BYTE room[4096][120];
    BYTE* const r = room[g_ow_texts++ % 4096];
    const int users = 1;
    memset(r, 0, 120), memcpy(r, &users, 4), memcpy(r + 8, &n, 4), memcpy(r + 16, s, static_cast<size_t>(n));
    return r + 16;
}
static void OwSetText(BYTE** t, const char* s, int n) { *t = OwText(s, n); }
static void OwFreeText(BYTE** t) { *t = nullptr; }
static BYTE* OwPlace(int handle) { return handle < 0 ? g_ow->accounts + static_cast<size_t>(handle & 0x3FFF) * 0x68 : nullptr; }
static int* OwMake(void*, int* out, BYTE* const* text, void*) {
    BYTE *place = nullptr, *const t = g_ow->accounts;
    for (int i = 0; i < 600 && !place; ++i)
        if (Rd<int>(t, i * 0x68u) && !strcmp(Rd<const char*>(t, i * 0x68u + 8), reinterpret_cast<const char*>(*text))) place = t + i * 0x68;
    if (!place) {
        const char kind = reinterpret_cast<char (*)(BYTE* const*)>(g_img + 0xC50A10)(text);
        for (int i = 1; i < 600 && !place; ++i)
            if (!Rd<int>(t, i * 0x68u)) place = t + i * 0x68;
        if (!place || !kind) return *out = 0, out;
        const int handle = static_cast<int>(0x80000000u | static_cast<uint32_t>(++g_ow->given) << 14 | static_cast<uint32_t>((place - t) / 0x68));
        memset(place, 0, 0x68), memcpy(place, &handle, 4), Put(place, 8, reinterpret_cast<uint64_t>(OwText(reinterpret_cast<const char*>(*text), Rd<int>(*text - 8, 0))));
        place[0x16] = static_cast<BYTE>(kind);
        const char* const after = strchr(reinterpret_cast<const char*>(*text), '_') + 1;
        if (kind == 7) Put(place, 0x28, reinterpret_cast<uint64_t>(OwText(after, static_cast<int>(strlen(after)))));
        else Put(place, 0x28, reinterpret_cast<uint64_t>(g_img + kNoText)), ++g_ow->asked;
    }
    const int users = Rd<int>(place, 0x10) + 1;
    return memcpy(place + 0x10, &users, 4), *out = Rd<int>(place, 0), out;
}
static void OwDrop(int* h) {
    if (BYTE* const p = OwPlace(*h)) {
        const int users = Rd<int>(p, 0x10) - 1;
        g_ow->w.wrong += Rd<int>(p, 0) != *h || users < 0;
        memcpy(p + 0x10, &users, 4);
        if (users <= 0) memset(p, 0, 0x68);
    }
    *h = 0;
}
static void OwGive(int* to, const int* from) {
    if (*to) OwDrop(to);
    if (BYTE* const p = OwPlace(*from)) {
        const int users = Rd<int>(p, 0x10) + 1;
        memcpy(p + 0x10, &users, 4);
    }
    *to = *from;
}
static void OwEntry(BYTE* o, int handle) {
    OwGive(reinterpret_cast<int*>(o + 0x1E4), &handle), memset(o + 0x244, 0, 4);
    if (!handle) return;
    OwWorld& g = *g_ow;
    const int number = ++g.next, count = Rd<int>(g.list, 0) + 1;
    BYTE* const e = g.entry[number % 256];
    memset(e, 0, 0xC0), memcpy(e, &number, 4), e[0x64] = 8, Put(e, 0x58, reinterpret_cast<uint64_t>(g_img + kNoText));
    int held = 0;
    OwGive(&held, &handle), memcpy(e + 4, &held, 4);
    g.entries[count - 1] = e, memcpy(g.list, &count, 4), memcpy(o + 0x244, &number, 4);
}
static void OwRemove(int number) {
    BYTE* const o = BdFind(g_ow->w.m, number);
    if (o && Rd<void*>(o, 0x38)) {
        OwWorld& g = *g_ow;
        int n = 0;
        for (int i = 0; i < Rd<int>(g.list, 0); ++i) {
            if (Rd<int>(g.entries[i], 0) == Rd<int>(o, 0x244)) OwDrop(reinterpret_cast<int*>(g.entries[i] + 4));
            else g.entries[n++] = g.entries[i];
        }
        memcpy(g.list, &n, 4), OwDrop(reinterpret_cast<int*>(o + 0x1E4));
    }
    BdRemove(number);
}
static uint64_t OwUsage(const BYTE*, uint64_t, void*, uint64_t, uint64_t, uint64_t) { return ++g_ow->used, 0; }
static void OwSent() { ++g_ow->sent; }
static bool OwBusy() { return g_ow->busy; }
static void OwLine(BYTE* feed, BYTE* line, BYTE, const FeedPart* a, const FeedPart* b, const FeedPart* c, const FeedPart* d) {
    OwWorld& g = *g_ow;
    g.lines_wrong += feed != g.feed || a->kind != 6 || b->kind != 1 || c->kind != 6 || d->kind != 0 || *b->text || *c->text || *d->text;
    if (g.shows < 64) sprintf_s(g.shown[g.shows++], "%08X %s %d", Rd<uint32_t>(line, 0x20), reinterpret_cast<const char*>(a->text), b->number);
}
static void OwAccountsOut(void*, BYTE*) {
    for (int i = 0; i < 600; ++i) {
        const BYTE* const p = g_ow->accounts + i * 0x68;
        if (Rd<int>(p, 0) && static_cast<BYTE>(p[0x16] - 2) > 2 && g_ow->saves < 64) strcpy_s(g_ow->saved[g_ow->saves++], Rd<const char*>(p, 8));
    }
}
static int g_ow_wrote[64], g_ow_wrote_n;
static void* g_ow_how = nullptr;
static void OwLikesOut(BYTE* list, BYTE*) {
    g_ow_wrote_n = 0;
    for (int i = 0; i < Rd<int>(list, 0) && i < 64; ++i) g_ow_wrote[g_ow_wrote_n++] = Rd<int>(Rd<BYTE* const*>(list, 8)[i], 4);
    BYTE* const* const all = Rd<BYTE* const*>(list, 8);
    for (int i = 0; i < Rd<int>(list, 0); ++i) {
        const BYTE* const p = OwPlace(Rd<int>(all[i], 4));
        ++g_ow->saved_likes, g_ow->saved_mod += p && !strncmp(Rd<const char*>(p, 8), "n_", 2);
    }
    list[0x2BD] = 1;
}

static void OwnersRehearsal(BYTE* img) {
    Check(g_owners.on, "owners: the game's code is as it was read");
    {
        static NearPage page;
        Detour keep[3] = {g_owners.usage, g_owners.accounts, g_owners.likes}, grades[3] = {g_grades.profile, g_grades.copy, g_grades.bridge}, window = g_likes_shown.copy;
        g_grades.profile.Disable(), g_grades.copy.Disable(), g_grades.bridge.Disable();
        g_likes_shown.copy.Disable(), g_owners.usage.Disable(), g_owners.accounts.Disable(), g_owners.likes.Disable(), g_cargo_owner.name.Disable(), g_happens.line.Disable();
        bool off = page.Allocate(img, 0x1000);
        PrepareOwners(page), off = off && g_owners.on && g_grades.on;
        for (uint32_t at : {0xB59318u, 0x12DF848u, 0x12DF872u, 0xC52918u, 0xC529E1u, 0x1E1B6F8u, 0x1E1B9A4u, 0xC50F88u, 0xC50B1Cu, 0xC5419Fu, 0xC53AA8u, 0xC53BF8u, 0x127B4DCu, 0x127D694u, 0x127D73Du, 0x1E174F0u, 0xC522E8u, 0x1E16BEAu,
                            0xC51D39u, 0x1E17654u, 0x1E13B58u, 0x1632B48u, 0x1E1B487u, 0x1E193C9u, 0x1E15284u, 0x1E15378u, 0x1E15380u}) {
            DWORD old;
            VirtualProtect(img + at, 1, PAGE_EXECUTE_READWRITE, &old), img[at] ^= 1;
            page.used = 0, PrepareOwners(page), off = off && !g_owners.on && !g_grades.on && !page.used;
            img[at] ^= 1, VirtualProtect(img + at, 1, old, &old);
        }
        const bool shown_on = g_likes_shown.on;
        bool windows = true;
        for (uint32_t at : {0x1E134C4u, 0x1E134D7u, 0x1E134DEu, 0x1E13506u, 0x1E1354Cu, 0x1E13573u, 0x1E1357Bu, 0x1E13582u, 0x1E13589u, kLikeShows[0] - 5, kLikeShows[7] - 4, kLikeShows[17] - 1}) {
            DWORD old;
            VirtualProtect(img + at, 1, PAGE_EXECUTE_READWRITE, &old), img[at] ^= 1;
            page.used = 0, PrepareOwners(page), windows = windows && g_owners.on && g_grades.on && !g_likes_shown.on;
            img[at] ^= 1, VirtualProtect(img + at, 1, old, &old);
        }
        page.used = 0, PrepareOwners(page);
        Check(shown_on && windows && g_likes_shown.on, "likes: one byte that differs, and only the shared number in the windows stays off");
        g_likes_shown.copy = window;
        g_owners.usage = keep[0], g_owners.accounts = keep[1], g_owners.likes = keep[2], g_owners.on = true;
        g_grades.profile = grades[0], g_grades.copy = grades[1], g_grades.bridge = grades[2], g_grades.on = true, OpenOwners(), OpenCargoOwner(), g_happens.line.Enable();
        Check(off && g_owners.on, "owners: one byte that differs, and only this part stays off");
    }
    const uint32_t stands[] = {0xA19D0, 0xA2E20, kBuildFind, kBuildRemove, kBuildDrop, 0x2206B30, kSetText, kFreeText, kAccountMake, kAccountGive, kAccountDrop, 0xC4D8A0, 0x13A9110, kLikeNotNow, kLikeLine};
    const void* const with[] = {reinterpret_cast<const void*>(&BdRoom),    reinterpret_cast<const void*>(&BdGrow),     reinterpret_cast<const void*>(&BdFind), reinterpret_cast<const void*>(&OwRemove), reinterpret_cast<const void*>(&BdDrop),
                                reinterpret_cast<const void*>(&BdListOf),  reinterpret_cast<const void*>(&OwSetText),  reinterpret_cast<const void*>(&OwFreeText), reinterpret_cast<const void*>(&OwMake), reinterpret_cast<const void*>(&OwGive),
                                reinterpret_cast<const void*>(&OwDrop),    reinterpret_cast<const void*>(&OwSent),     reinterpret_cast<const void*>(&OwSent), reinterpret_cast<const void*>(&OwBusy), reinterpret_cast<const void*>(&OwLine)};
    constexpr int kStands = 15;
    BYTE keep[kStands][14];
    for (int i = 0; i < kStands; ++i) memcpy(keep[i], img + stands[i], 14), StandIn(stands[i], with[i]);
    static BYTE clock[0x100], day[0x40];
    const struct { uint32_t at; const void* fn; } globals[] = {
        {0x2C173C0, reinterpret_cast<const void*>(&TryAcquireSRWLockExclusive)}, {0x2C173E8, reinterpret_cast<const void*>(&AcquireSRWLockExclusive)}, {0x2C173F0, reinterpret_cast<const void*>(&ReleaseSRWLockExclusive)},
        {0x2C17410, reinterpret_cast<const void*>(&TryEnterCriticalSection)},    {0x2C173F8, reinterpret_cast<const void*>(&EnterCriticalSection)},    {0x2C173A8, reinterpret_cast<const void*>(&LeaveCriticalSection)},
        {0x2C17958, reinterpret_cast<const void*>(&strncmp)}, {0x623E338, clock}, {0x623E6A0, day}, {0x6281F70, nullptr}, {kBuildings, nullptr}, {kAccounts, nullptr}, {kLikes, nullptr}, {kFeedHolder, nullptr}, {kLikesLeast, nullptr}, {kLikesMost, reinterpret_cast<const void*>(uint64_t{999999999})}};
    constexpr int kGlobals = 16;
    BYTE kept[kGlobals][8];
    for (int i = 0; i < kGlobals; ++i) memcpy(kept[i], img + globals[i].at, 8), SetGlobal(globals[i].at, globals[i].fn);
    Owners& go = g_owners;
    void* const kept_original[3] = {go.usage.call_original, go.accounts.call_original, go.likes.call_original};
    go.usage.call_original = reinterpret_cast<void*>(&OwUsage), go.accounts.call_original = reinterpret_cast<void*>(&OwAccountsOut), go.likes.call_original = reinterpret_cast<void*>(&OwLikesOut);
    const bool two_was = g_two_pcs;
    const Standing standing_was = g_standing;
    const PlayerName name_was = g_names.his[0];
    void* const record_was = g_bd_table[0x118 / 8];
    g_two_pcs = true, g_standing = {}, g_bd_table[0x118 / 8] = reinterpret_cast<void*>(&BdRecord);

    static OwWorld host, guest;
    static Builds hb;
    static Owners ho;
    Builds& gb = g_builds;
    static Tables out[2], in[2];
    static Courier way[2], back[2];
    static BYTE empty[8];
    const Popups popup_was = g_popup;
    g_popup = {}, g_popup.on = true;
    g_bd_used = 0;
    for (OwWorld* g : {&host, &guest}) {
        memset(static_cast<void*>(g), 0, sizeof(*g)), BdFresh(g->w, g == &host ? 40 : 900);
        InitializeCriticalSection(AccountLock(g->accounts));
        const int room = 64, lines = 24, me = 1;
        Put(g->holder, 0, reinterpret_cast<uint64_t>(g->list)), Put(g->list, 8, reinterpret_cast<uint64_t>(g->entries)), Put(g->list, 0x78, reinterpret_cast<uint64_t>(g->queue)), memcpy(g->list + 0x74, &room, 4);
        Put(g->list, 0x98, reinterpret_cast<uint64_t>(img + kNoText)), memcpy(g->accounts + 0x1D4080, &me, 4), Put(g->accounts, 0x1D4088, reinterpret_cast<uint64_t>(img + kNoText));
        Put(g->feed_holder, 0x10, reinterpret_cast<uint64_t>(g->feed)), Put(g->feed, 0x28, reinterpret_cast<uint64_t>(g->lines)), Put(g->lines, 0x28, reinterpret_cast<uint64_t>(g->all_lines)), memcpy(g->lines + 0x20, &lines, 4);
        for (int i = 0; i < lines; ++i) {
            const uint32_t id = i == 9 ? 0x3D7D1EE8 : i == 17 ? 0x2DE44310 : static_cast<uint32_t>(i + 1);
            g->all_lines[i] = g->line[i], memcpy(g->line[i] + 0x20, &id, 4);
        }
        g->next = g == &host ? 100 : 5000;
        Put(g->feed_holder, 0xA8, reinterpret_cast<uint64_t>(g->popup)), Put(g->holder, 0x18, reinterpret_cast<uint64_t>(g->rule)), Put(g->holder, 0x20, 300), Put(g->holder, 0x28, 40);
    }
    for (Build& b : gb.his) b = {};
    for (Build& b : gb.mine) b = {};
    LONG64 now = 20000 * g_echo.freq;
    bool open = true, sound = true, server = true, names = true;
    const auto wire = [&](Tables& t, Build* b, Builds* bw, BuildOwner* w, Owners* ww) {
        for (int k = 0; k < 16; ++k) t.table[k].first = empty, t.table[k].stride = 8, t.table[k].slots = 1, t.table[k].live = [](const Table&, const BYTE*, int, uint64_t* key) { return *key = 0, false; };
        t.tables = 16, SetBuildTableAt(&t, b, bw), SetOwnerTableAt(&t, w, ww);
        return OpenTables(&t);
    };
    bool lists = wire(out[0], hb.mine, &hb, ho.mine, &ho);
    lists = wire(in[0], gb.his, &gb, go.his, &go) && lists, lists = wire(out[1], gb.mine, &gb, go.mine, &go) && lists, lists = wire(in[1], hb.his, &hb, ho.his, &ho) && lists;
    Check(lists && in[0].tables == 29, "owners: the list has its number");
    for (int i = 0; i < 2; ++i) OpenCourier(&way[i]), OpenCourier(&back[i]);
    const auto at_home = [&](OwWorld& g) { g_ow = &g, g_bd = &g.w, SetGlobal(kBuildings, g.w.m), SetGlobal(kAccounts, g.accounts), SetGlobal(kLikes, g.holder), SetGlobal(kFeedHolder, g.feed_holder); };
    const auto one = [&](OwWorld& g, Builds& b, Owners& w, bool hosts) {
        at_home(g);
        g_names.his[0].state = names ? 2 : 0, memset(g_names.his[0].text, 0, kNameRoom), strcpy_s(g_names.his[0].text, hosts ? "Guest One" : "Host_Two");
        g_standing.tells = hosts, g_standing.open = open, g_standing.known = hosts, g_standing.area = 200, g_standing.at[0] = 1000, g_standing.at[1] = 200, g_standing.at[2] = 30;
        BuildIn n = {};
        n.world = true, n.tells = true, n.all = hosts, n.plays = open, n.now = now;
        BuildStep(b, n), OwnerStep(w, b, n);
        const int fresh = Rd<int>(g.w.m, 0x370), before = g.w.count;
        int who[64];
        for (int i = 0; i < fresh; ++i) {
            const BYTE* const d = g.w.queue[i];
            who[i] = Rd<int>(d, 0xE8), server = server && d[0x68] == 2 && !Rd<uint64_t>(d, 0x74) && !Rd<uint64_t>(d, 0x7C) && !Rd<int>(Rd<const BYTE*>(d, 0xF0) - 8, 0);
        }
        BdGame(g.w);
        for (int i = 0; i < fresh; ++i) OwEntry(g.w.object[before + i], who[i]), OwDrop(&who[i]);
        for (int i = 0; i < g.w.count; ++i) g.w.wrong += g.w.all[i] && g.w.all[i][0x30] == 1 && !Rd<int>(g.w.all[i], 0x244);
    };
    const auto run = [&](int steps) {
        for (int s = 0; s < steps; ++s) {
            now += g_echo.freq / 60;
            one(host, hb, ho, true), one(guest, gb, go, false);
            for (int i = 0; i < 2 && open; ++i) {
                SendTables(&out[i], &way[i]);
                static BYTE packet[4096];
                const int n = PutParcels(&way[i], now, g_echo.freq / 10, packet, sizeof(packet));
                if (PkAny() % 4) sound = GetParcels(&back[i], packet, n, false, true) >= 0 && sound;
                while (const Parcel* p = NextParcel(&back[i])) sound = TakeParcel(&in[i], p->data, p->bytes, 0) && sound, Opened(&back[i]);
                const int a = PutParcels(&back[i], now, g_echo.freq / 10, packet, sizeof(packet));
                GetParcels(&way[i], packet, a, true, false);
            }
        }
    };
    const auto build = [&](OwWorld& g, double x) { return at_home(g), BdAdd(g.w, 3, 1, BdNumber(g.w), x), OwEntry(g.w.object[g.w.count - 1], 1), g.w.object[g.w.count - 1]; };
    const auto online = [&](OwWorld& g, double x, const char* id, const char* name) {
        at_home(g);
        BYTE *o = BdAdd(g.w, 3, 2, BdNumber(g.w), x), *text = OwText(id, static_cast<int>(strlen(id)));
        int h = 0;
        OwMake(nullptr, &h, &text, nullptr), OwEntry(o, h);
        if (name) Put(OwPlace(h), 0x28, reinterpret_cast<uint64_t>(OwText(name, static_cast<int>(strlen(name)))));
        return OwDrop(&h), o;
    };
    const auto at_x = [](OwWorld& g, double x, int owner) -> BYTE* {
        for (int i = 0; i < g.w.count; ++i)
            if (g.w.all[i] && g.w.all[i][0x30] == owner && fabs(Rd<double>(g.w.all[i], 0x130) - x) < 0.001) return g.w.all[i];
        return nullptr;
    };
    const auto name_of = [&](OwWorld& g, const BYTE* o) -> const char* {
        at_home(g);
        const BYTE* const p = o ? OwPlace(Rd<int>(o, 0x1E4)) : nullptr;
        return p ? Rd<const char*>(p, 0x28) : "";
    };
    const auto entry_of = [&](OwWorld& g, const BYTE* o) -> BYTE* { int at = 0; return at_home(g), o && Rd<int>(o, 0x244) ? LikeEntry(g.list, Rd<int>(o, 0x244), &at) : nullptr; };
    const auto count_of = [&](OwWorld& g, const BYTE* o) { const BYTE* const e = entry_of(g, o); return e ? Rd<int>(e, 8) + Rd<int>(e, 0xC) + Rd<int>(e, 0x10) : -1; };
    const auto let_go = [&](OwWorld& g) {
        reinterpret_cast<void (*)(BYTE*, int)>(img + 0x1E17050)(g.list, Rd<int>(g.list, 0x48));
        const int none = 0;
        for (int i = 0; i < Rd<int>(g.list, 0x70); ++i) reinterpret_cast<void (*)(BYTE*, uint64_t*)>(img + 0x1E17430)(g.list, &g.queue[i]);
        memcpy(g.list + 0x70, &none, 4), memcpy(g.list + 0x4C, &none, 4);
    };
    const auto use = [&](OwWorld& g, const BYTE* o) {
        static BYTE info[0x230];
        at_home(g), memcpy(info + 0x160, o + 0x70, 4), info[0x16C] = o[0x30];
        reinterpret_cast<uint64_t (*)(const BYTE*, uint64_t, void*, uint64_t, uint64_t, uint64_t)>(img + kUsage)(info, 7, nullptr, 0, 0, 0);
    };
    const auto press = [&](OwWorld& g, const BYTE* o, int n, bool by_use, bool ends = true) {
        const int entry = o ? Rd<int>(o, 0x244) : 0;
        at_home(g);
        int at = 0;
        BYTE* const e = entry ? LikeEntry(g.list, entry, &at) : nullptr;
        if (e) e[0xB8] &= ~0x18;
        const bool took = entry && reinterpret_cast<bool (*)(void*, int, int, BYTE, void*, BYTE, BYTE, BYTE)>(img + 0x1E13AB0)(nullptr, entry, n, by_use, nullptr, 0, 0, 0);
        if (ends) let_go(g);
        return took;
    };
    const auto handles = [&](OwWorld& g) { int n = 0; for (int i = 0; i < 600; ++i) n += Rd<int>(g.accounts, i * 0x68u) != 0; return n; };

    {
        run(40);
        int late = 0, told = 0;
        for (int k = 0; k < 5; ++k) {
            build(host, 700 + k * 10), run(7 * k);
            for (int s = 0; s < 150; ++s) {
                run(1);
                for (int i = 0; i < kBuilds; ++i)
                    if (hb.mine[i].state == 2 && (ho.mine[i].state != 2 || ho.mine[i].number != hb.mine[i].number)) ++late;
            }
        }
        for (const Build& b : hb.mine) told += b.state == 2;
        Check(told == 5 && !late, "owners: whose a new building is goes out together with it, not up to half a second later");
        for (int i = 0; i < host.w.count; ++i)
            if (host.w.all[i] && host.w.all[i][0x30] == 1 && Rd<double>(host.w.all[i], 0xF0) < 900) host.w.all[i] = nullptr;
        run(900);
    }
    BYTE* h = build(host, 1000);
    build(host, 1010);
    const int seven = 7;
    memcpy(entry_of(host, h) + 8, &seven, 4);
    run(300);
    BYTE* g = at_x(guest, 1000, 2);
    Check(sound && g && at_x(guest, 1010, 2) && !strcmp(name_of(guest, g), "Host_Two") && !strcmp(name_of(guest, at_x(guest, 1010, 2)), "Host_Two"), "owners: what the other player has built carries his name here");
    Check(count_of(guest, g) == 7 && count_of(guest, at_x(guest, 1010, 2)) == 0, "owners: and has as many likes as the real one");
    Check(!guest.asked && server, "owners: the service is not asked who that is, and what makes the building names no online player and no online building");
    const bool took = press(guest, g, 5, false), used_up = press(guest, g, 2, true);
    if (g) use(guest, g);
    run(200);
    Check(took && used_up && count_of(guest, g) == 14, "owners: he likes it by button and by use: the game takes both, and the copy counts them once");
    Check(host.shows == 2 && !strcmp(host.shown[0], "3D7D1EE8 Guest One 5") && !strcmp(host.shown[1], "2DE44310 Guest One 2") && !host.lines_wrong, "owners: who built it sees both, once each, with the name and the number, in the game's own lines");
    Check(count_of(host, h) == 7 && Rd<int>(entry_of(host, h), 8) == 7, "owners: the number on the real one, which the game may give to the service, is not touched");
    Check(g && !guest.sent && !guest.used && !guest.asked && !host.sent && !host.used, "owners: neither the likes nor the use leave for the game's service, on either PC");
    {
        const BYTE *const a = host.popup + 0x28, *const b = a + 0x90;
        const bool both = Rd<int>(host.popup, 0x1228) == 2 && Rd<int64_t>(a, 0) == 340 && Rd<int64_t>(a, 8) == 5 && Rd<uint32_t>(a, 0x1C) == 0x3D7D1EE8 && Rd<int64_t>(b, 0) == 345 && Rd<int64_t>(b, 8) == 2 && Rd<uint32_t>(b, 0x1C) == 0x2DE44310;
        Check(both && g_popup.shown == 2 && !Rd<int>(guest.popup, 0x1228), "owners: and each opens the game's pop-up for likes on the PC of who built it, not on the other");
        Check(Rd<int64_t>(host.holder, 0x20) == 300 && Rd<int64_t>(host.holder, 0x28) == 40 && Rd<int64_t>(guest.holder, 0x20) == 300 && Rd<int64_t>(guest.holder, 0x28) == 40, "owners: the real likes of neither player change");
    }
    if (g) use(guest, build(guest, 1300));
    Check(guest.used == 1, "owners: the use of what he has built himself is still recorded");
    press(guest, g, 3, false, false), run(150);
    const int held = entry_of(guest, g) ? Rd<int>(entry_of(guest, g), 0xC) : 0;
    at_home(guest), let_go(guest), run(150);
    Check(held == 3 && count_of(guest, g) == 17 && host.shows == 3 && !strcmp(host.shown[2], "3D7D1EE8 Guest One 3"), "owners: a like that is still being pressed is told when it is done");
    host.busy = true, press(guest, g, 1, false), press(guest, at_x(guest, 1010, 2), 4, false), run(300);
    const bool waits = host.shows == 3 && g_popup.shown == 3;
    host.busy = false, run(20);
    const bool one_by_one = host.shows == 4;
    run(120);
    Check(waits && one_by_one && host.shows == 5 && g_popup.shown == 5, "owners: in a cutscene the likes wait, and are shown afterwards, one after the other");

    BYTE *third = online(host, 1100, "steam_111", "<i>Porter A"), *late = online(host, 1120, "psn_222", nullptr);
    run(500);
    BYTE *t = at_x(guest, 1100, 2), *l = at_x(guest, 1120, 2);
    Check(t && !strcmp(name_of(guest, t), "iPorter A") && !guest.asked, "owners: a building of a third player carries his name too, without what the feed would read as a mark, and the service is not asked");
    Check(l && !*name_of(guest, l), "owners: one whose name the host does not know himself is put there without a name after a moment");
    at_home(host), Put(OwPlace(Rd<int>(late, 0x1E4)), 0x28, reinterpret_cast<uint64_t>(OwText("Late B", 6)));
    run(700);
    int copies = 0;
    for (int i = 0; i < guest.w.count; ++i) copies += guest.w.all[i] && fabs(Rd<double>(guest.w.all[i], 0x130) - 1120) < 0.001;
    Check(!strcmp(name_of(guest, at_x(guest, 1120, 2)), "Late B") && copies == 1 && go.again == 1, "owners: when the name comes later the building gets it, once");
    {
        run(400);
        const int before = go.no_entry;
        const auto lacks = [&](double x) {
            const BYTE* const o = at_x(guest, x, 2);
            for (int i = 0; o && i < kBuilds; ++i)
                if (gb.his[i].state == 2 && gb.his[i].number_here == Rd<int>(o, 0x70)) return static_cast<int>(go.copy[i].lacks);
            return -1;
        };
        const bool whole = lacks(1000) == kLooked && lacks(1100) == kLooked && lacks(1120) == kLooked && before == 1;
        BYTE* const o = at_x(guest, 1010, 2);
        const int place = Rd<int>(o, 0x244), builder = Rd<int>(o, 0x1E4), none = 0, three = 3;
        memcpy(o + 0x244, &none, 4), run(900);
        const bool once = lacks(1010) == (kLooked | kLikesNoPlace) && go.no_entry == before + 1;
        g_bd_kind_more[kSetLikes] = 0xFF, run(100);
        const bool never = lacks(1010) == (kLooked | kLikesNever) && lacks(1000) == (kLooked | kLikesNever);
        const auto whose = [&](double x) {
            const BYTE* const p = at_x(guest, x, 2);
            for (int i = 0; p && i < kBuilds; ++i)
                if (gb.his[i].state == 2 && gb.his[i].number_here == Rd<int>(p, 0x70)) return static_cast<int>(go.copy[i].builder);
            return -1;
        };
        const int shown_was = g_grades.shown.handle;
        g_grades.shown.handle = builder, run(100);
        const bool told_apart = whose(1010) == kBuilderHis && whose(1100) == kBuilderOther;
        g_bd_kind_more[kSetLikes] = 0, memcpy(o + 0x244, &place, 4), memcpy(o + 0x1E4, &none, 4), run(100);
        const bool nobody = lacks(1010) == (kLooked | kNoBuilder), no_one = whose(1010) == kBuilderNone;
        g_grades.shown.handle = shown_was;
        memcpy(o + 0x1E4, &builder, 4), memcpy(g_bd_kind_more + kSetFinished, &three, 4), run(100);
        const bool unfinished = lacks(1010) == (kLooked | kNotFinished);
        static char lines[4000];
        const auto was = g_log_now;
        lines[0] = 0, g_log_now = [](const char* f, ...) { const size_t n = strlen(lines); va_list v; va_start(v, f), _vsnprintf_s(lines + n, sizeof(lines) - n, _TRUNCATE, f, v), va_end(v), strcat_s(lines, "\n"); };
        LogOwnerKinds(), memcpy(g_bd_kind_more + kSetFinished, &none, 4), run(100), g_log_now = was;
        const bool by_kind = strstr(lines, "kind 3: looked at 4 |") && strstr(lines, "not finished for the game 4") && strstr(lines, "nothing missing any more") && !strstr(lines, "Host_Two") && !strstr(lines, "Porter");
        if (!by_kind) printf("  owners, by kind:\n%s", lines);
        if (!whole || !once) printf("  owners: whole %d, once %d, counted before %d, after %d, lacks %X %X %X\n", whole, once, before, go.no_entry, lacks(1000), lacks(1100), lacks(1120));
        Check(whole && once, "owners: a copy without a place for likes is counted once, not at every look");
        Check(never && nobody && unfinished && lacks(1010) == kLooked, "owners: what a copy lacks is told apart: the kind gets no likes, no place, no builder, not finished");
        Check(told_apart && no_one, "owners: whose account is on a copy is told apart for the log: his, another one, none");
        Check(by_kind, "owners: the log says it by kind, and never a name");
        BYTE* const slow = online(host, 1140, "psn_333", nullptr);
        run(500);
        Build* e = nullptr;
        for (Build& b : gb.his)
            if (b.state == 2 && b.number == Rd<uint32_t>(slow, 0x70)) e = &b;
        const int again = go.again;
        if (e) e->again = kBuildAgain;
        at_home(host), Put(OwPlace(Rd<int>(slow, 0x1E4)), 0x28, reinterpret_cast<uint64_t>(OwText("Slow C", 6)));
        run(200);
        const bool refused = e && e->number_here && !*name_of(guest, at_x(guest, 1140, 2)) && go.again == again;
        if (e) e->at -= 61 * g_echo.freq;
        run(400);
        Check(refused && !strcmp(name_of(guest, at_x(guest, 1140, 2)), "Slow C") && go.again == again + 1, "owners: when it cannot be made again right then, the name is not given up: it comes later");
        Build* first = nullptr;
        for (Build& b : gb.his)
            if (b.state == 2 && b.number_here == Rd<int>(at_x(guest, 1000, 2), 0x70)) first = &b;
        bool lost = first != nullptr, back_again = lost;
        for (int i = 0; first && i < 2; ++i) {
            BuildIn n = {};
            n.world = n.tells = n.plays = true, n.now = now;
            names = false, at_home(guest), first->again = 0, BuildAgain(gb, *first, true, n), run(300);
            lost = lost && at_x(guest, 1000, 2) && !*name_of(guest, at_x(guest, 1000, 2));
            names = true, run(400);
            back_again = back_again && !strcmp(name_of(guest, at_x(guest, 1000, 2)), "Host_Two");
        }
        Check(lost && back_again && go.again == again + 3, "owners: a copy that loses its name twice gets it back twice");
    }
    const int shows = host.shows;
    t = at_x(guest, 1100, 2);
    const bool liked = press(guest, t, 6, false);
    if (t) use(guest, t);
    run(200);
    int over_the_line = 0;
    for (int i = 0; i < kBuilds; ++i)
        if (ho.his[kBuilds + i].state == 2 && ho.his[kBuilds + i].number == Rd<uint32_t>(third, 0x70)) over_the_line += 1 + ho.his[kBuilds + i].hand + ho.his[kBuilds + i].use;
    Check(over_the_line == 7 && liked && count_of(guest, t) == 6 && host.shows == shows && !guest.sent && guest.used == 1 && !host.sent && count_of(host, third) == 0, "owners: a like for a third player's building is told to the other PC and to nobody else: no line, no pop-up, and the real number there stays as it was");
    {
        const auto more = [&](OwWorld& world, const Owners* line, const BYTE* o) { return ds2likes::Told(world.holder, line, Rd<int>(o, 0x244)); };
        const auto shown = [&](OwWorld& world, const Owners* line, const BYTE* o) { return count_of(world, o) + more(world, line, o); };
        Check(shown(host, &ho, third) == 6 && shown(host, &ho, h) == count_of(guest, at_x(guest, 1000, 2)) && more(host, &ho, h) == 11, "likes: the windows of both show one number, on what he has built and on what a third player has built");
        const int sent = host.sent, theirs_sent = guest.sent;
        press(host, third, 2, false), run(200);
        Check(host.sent == sent + 1 && guest.sent == theirs_sent, "likes: his own like for a real online building goes out once, by the game itself as ever; the likes of the other player never do");
        host.sent = sent;
        Check(shown(host, &ho, third) == 8 && count_of(guest, t) == 8 && more(host, &ho, third) == 6, "likes: when both like it, each like counts once on both sides");
        BYTE* const hers = build(guest, 1050);
        run(500);
        BYTE* const copy = at_x(host, 1050, 2);
        at_home(host);
        BYTE* his_text = OwText("n_Guest One", 11);
        int his_handle = 0;
        OwMake(nullptr, &his_handle, &his_text, nullptr), ho.ours[kOurs - 1] = his_handle, OwEntry(copy, his_handle), OwDrop(&his_handle);
        for (int i = 0; i < kBuilds; ++i) ho.copy[i].named = ho.copy[i].named || (hb.his[i].state == 2 && hb.his[i].number_here == Rd<int>(copy, 0x70));
        run(100);
        const int entry = Rd<int>(hers, 0x244);
        press(host, copy, 3, false), run(200);
        static BYTE seen[0xC0];
        void* const copy_was = g_likes_shown.copy.call_original;
        g_likes_shown.copy.call_original = reinterpret_cast<void*>(static_cast<uint8_t (*)(void*, int, BYTE*)>([](void* how, int number, BYTE* to) -> uint8_t {
            int at = 0;
            const BYTE* const e = LikeEntry(g_ow->list, number, &at);
            g_ow_how = how;
            return e ? memcpy(to, e, 0xC0), static_cast<uint8_t>(1) : static_cast<uint8_t>(0);
        }));
        at_home(guest);
        const auto ask = [&](void* how) { memset(seen, 0, sizeof(seen)); return reinterpret_cast<uint8_t (*)(void*, int, BYTE*)>(img + kLikeCopy)(how, entry, seen) ? Rd<int>(seen, 8) + Rd<int>(seen, 0xC) + Rd<int>(seen, 0x10) : -1; };
        const int other = ask(nullptr);
        const bool passed = g_ow_how == nullptr;
        const int window = ask(reinterpret_cast<void*>(kLikeShown));
        Check(copy && count_of(host, copy) == 3 && count_of(guest, hers) == 0 && other == 0 && passed && window == 3, "likes: the game's own code goes on getting the real number, only a window gets the shared one");
        BYTE* const code = static_cast<BYTE*>(VirtualAlloc(nullptr, 0x100, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE));
        bool every = true;
        for (const uint32_t back_at : kLikeShows) {
            BYTE enter[18] = {0x48, 0x83, 0xEC, 0x28, 0xFF, 0x25, 0, 0, 0, 0}, was[5];
            static const BYTE leave[5] = {0x48, 0x83, 0xC4, 0x28, 0xC3};
            Put(enter, 10, reinterpret_cast<uint64_t>(img + back_at - 5)), memcpy(code, enter, sizeof(enter));
            memcpy(was, img + back_at, 5), PutBack(img + back_at, leave, 5);
            memset(seen, 0, sizeof(seen));
            every = reinterpret_cast<uint8_t (*)(void*, int, BYTE*)>(code)(nullptr, entry, seen) && Rd<int>(seen, 8) == 3 && g_ow_how == reinterpret_cast<void*>(kLikeShown) && every;
            PutBack(img + back_at, was, 5);
        }
        VirtualFree(code, 0, MEM_RELEASE);
        Check(every, "likes: each of the eighteen places where a window asks gets the shared number");
        const int most = kMostLikes;
        BYTE* const real = entry_of(guest, hers);
        memcpy(real + 8, &most, 4);
        const bool full = ask(reinterpret_cast<void*>(kLikeShown)) == kMostLikes;
        memset(real + 8, 0, 4);
        Owners* const third_line = &ho;
        ds2likes::Tell(guest.holder, third_line, entry, 4);
        const bool three = ds2likes::Told(guest.holder, nullptr, entry) == 7 && ask(reinterpret_cast<void*>(kLikeShown)) == 3 && ds2likes::Told(host.holder, nullptr, entry) == 0;
        run(100);
        const bool passes_on = count_of(host, copy) == 7;
        ds2likes::Tell(guest.holder, third_line, entry, 0), run(100);
        Check(full && three && passes_on && count_of(host, copy) == 3, "likes: with a third player his likes are told on to the second, and are gone when he is taken away; no number runs over");
        const bool title_was = g_echo.on_title;
        int kept_ours[kOurs];
        for (int i = 0; i < kOurs; ++i) kept_ours[i] = go.ours[i];
        g_echo.on_title = true, OwnerStep(false), g_echo.on_title = title_was;
        const bool forgotten = !ds2likes::Told(guest.holder, nullptr, entry);
        for (int i = 0; i < kOurs; ++i) go.ours[i] = kept_ours[i];
        run(100);
        Check(forgotten && count_of(host, copy) == 0 && !more(guest, &go, hers), "likes: after the title screen the shared likes are gone, on both sides alike");
        press(host, copy, 2, false), run(200);
        const bool counts = count_of(host, copy) == 2 && more(guest, &go, hers) == 2;
        BYTE* const extra = online(host, 1150, "steam_777", "Porter D");
        run(500);
        press(guest, at_x(guest, 1150, 2), 5, false), run(200);
        const int number = Rd<int>(extra, 0x244), had = ds2likes::Told(host.holder, &ho, number);
        at_home(host), OwRemove(Rd<int>(extra, 0x70)), run(200);
        Check(counts && had == 5 && !ds2likes::Told(host.holder, &ho, number), "likes: new ones count again, and a building that is taken down leaves nothing behind");
        g_likes_shown.copy.call_original = copy_was;
        for (int i = 0; i < ds2likes::kShared; ++i) ds2likes::Tell(guest.holder, &seen, i + 1, 1);
        const LONG no_room = ds2likes::g_shared.full;
        ds2likes::Tell(guest.holder, &seen, 99999, 1);
        const bool stops = ds2likes::g_shared.full == no_room + 1 && ds2likes::g_shared.rows == ds2likes::kShared;
        ds2likes::Forget(&seen);
        Check(stops && more(guest, &go, hers) == 2, "likes: a full list is counted, and forgetting one line leaves the others");
        at_home(guest), OwRemove(Rd<int>(hers, 0x70)), run(400);
    }

    at_home(guest);
    const auto save = [&](OwWorld& g) {
        at_home(g), g.saves = g.saved_likes = g.saved_mod = 0, g.list[0x2BD] = 0;
        reinterpret_cast<void (*)(void*, BYTE*)>(img + kAccountsOut)(g.accounts, nullptr), reinterpret_cast<void (*)(BYTE*, BYTE*)>(img + kLikesOut)(g.list, nullptr);
    };
    char known[] = "zygo_9";
    BYTE* text = OwText(known, 6);
    int own = 0;
    OwMake(nullptr, &own, &text, nullptr), guest.asked = 0;
    BYTE* text2 = OwText("n_Somebody", 10);
    int other = 0;
    OwMake(nullptr, &other, &text2, nullptr);
    const int in_list = Rd<int>(guest.list, 0), accounts = handles(guest);
    save(guest);
    Check(in_list > 3 && guest.saves == 2 && !strcmp(guest.saved[0], "zygo_9") + !strcmp(guest.saved[1], "zygo_9") == 1 && !strcmp(guest.saved[0], "n_Somebody") + !strcmp(guest.saved[1], "n_Somebody") == 1,
          "owners: a save gets the accounts the game had itself, and none of the names the mod brought");
    Check(guest.saved_likes == 1 && !guest.saved_mod && guest.list[0x2BD] && Rd<int>(guest.list, 0) == in_list && handles(guest) == accounts && !strcmp(name_of(guest, at_x(guest, 1000, 2)), "Host_Two"),
          "owners: nor their likes; and afterwards all is as it was");
    {
        int k = 0;
        while (k < kOurs && go.ours[k]) ++k;
        go.ours[k] = own;
        BYTE* const mine = Rd<BYTE* const*>(guest.list, 8)[0];
        const int was = Rd<int>(mine, 4);
        memcpy(mine + 4, &own, 4);
        save(guest);
        const bool his_own = guest.saved_likes >= 1 && go.likes_kept == in_list - guest.saved_likes;
        bool written = false;
        for (int i = 0; i < g_ow_wrote_n; ++i) written = written || g_ow_wrote[i] == own;
        memcpy(mine + 4, &was, 4), go.ours[k] = 0;
        Check(his_own && written, "owners: a number the mod had in an earlier world and the game has given to somebody else since: his likes are saved");
        int kept_ours[kOurs];
        for (int i = 0; i < kOurs; ++i) kept_ours[i] = go.ours[i];
        go.ours[k] = 0x1234;
        const bool title_was = g_echo.on_title;
        g_echo.on_title = true, OwnerStep(false);
        const bool none_left = !go.ours[k] && !go.ours[0];
        g_echo.on_title = title_was;
        for (int i = 0; i < kOurs; ++i) go.ours[i] = kept_ours[i];
        Check(none_left, "owners: on the title screen no number counts as the mod's any more");
    }

    const int before = count_of(guest, at_x(guest, 1000, 2)), lines = host.shows;
    for (int i = 0; i < 2; ++i) ForgetTables(&in[i], true), ForgetTables(&out[i], false), ForgetCourier(&way[i]), ForgetCourier(&back[i]);
    open = false, run(900);
    Check(!at_x(guest, 1000, 2) && handles(guest) == 2 && Rd<int>(guest.list, 0) == 1, "owners: he goes: his buildings go, and with them every name and every entry the mod brought");
    open = true, run(400);
    g = at_x(guest, 1000, 2);
    Check(g && !strcmp(name_of(guest, g), "Host_Two") && count_of(guest, g) == before && host.shows == lines, "owners: he comes back: his name is there again, the likes of before are still counted, and none is shown twice");
    press(guest, g, 9, false), run(200);
    Check(count_of(guest, g) == before + 9 && host.shows == lines + 1, "owners: and a new like reaches him");
    host.all_lines[9] = host.line[0], press(guest, g, 1, false), run(200), host.all_lines[9] = host.line[9];
    Check(host.shows == lines + 1 && ho.no_line == 1, "owners: a line this game does not have is left out and counted");

    BuildIn alone = {};
    alone.world = alone.tells = alone.plays = alone.aside = true, alone.now = now;
    BYTE d[0x100] = {};
    at_home(guest), OwnerIn(gb.his[0], d, alone);
    const bool aside = !Rd<int>(d, 0xE8) && OwnerMay(gb, gb.his[0], alone);
    g_two_pcs = false, alone.aside = false, OwnerIn(gb.his[0], d, alone);
    Check(aside && !Rd<int>(d, 0xE8), "owners: in the test with one PC a building is as it was before");
    g_two_pcs = true, g_owners.hook_dead = 1, OwnerIn(gb.his[0], d, alone);
    Check(!Rd<int>(d, 0xE8), "owners: when a guard of the save or of the service is off, no name is given any more");
    g_owners.hook_dead = 0;
    press(guest, g, 2, false);
    static HANDLE locked, done;
    static SRWLOCK* lock;
    locked = CreateEventW(nullptr, FALSE, FALSE, nullptr), done = CreateEventW(nullptr, FALSE, FALSE, nullptr), lock = reinterpret_cast<SRWLOCK*>(guest.holder + 0x10);
    const HANDLE game = CreateThread(nullptr, 0, [](void*) -> DWORD { return AcquireSRWLockExclusive(lock), SetEvent(locked), WaitForSingleObject(done, 3000), ReleaseSRWLockExclusive(lock), 0; }, nullptr, 0, nullptr);
    WaitForSingleObject(locked, 3000);
    BuildIn n = {};
    n.world = n.tells = n.plays = true, n.now = now;
    const LONG64 from = Now();
    at_home(guest);
    for (int i = 0; i < 64; ++i) OwnerStep(go, gb, n);
    const bool at_once = Now() - from < g_echo.freq;
    SetEvent(done), WaitForSingleObject(game, 5000), CloseHandle(game), CloseHandle(locked), CloseHandle(done);
    const int still = Rd<int>(entry_of(guest, g), 0xC);
    run(200);
    Check(at_once && still == 2 && !Rd<int>(entry_of(guest, g), 0xC) && host.shows == lines + 2, "owners: while the game works on its likes nothing waits; they are taken the next time");
    BuildOwner e = {};
    e.number = 20000, e.whose = 2, strcpy_s(e.name, "Sam");
    BuildOwner c = {};
    c.number = 20000, c.run = 3, c.hand = 5;
    const bool good = GoodOwner(e, false) && GoodOwner(c, true) && !GoodOwner(e, true) && !GoodOwner({}, false);
    int through = 0;
    const auto bad = [&](const BuildOwner& from, bool copy, auto change) { BuildOwner x = from; change(x), through += GoodOwner(x, copy); };
    bad(e, false, [](BuildOwner& x) { x.number = 5; }), bad(e, false, [](BuildOwner& x) { x.whose = 3; }), bad(e, false, [](BuildOwner& x) { x.whose = 1; }), bad(e, false, [](BuildOwner& x) { x.likes = -1; });
    bad(e, false, [](BuildOwner& x) { x.likes = kMostLikes + 1; }), bad(e, false, [](BuildOwner& x) { x.name[0] = '<'; }), bad(e, false, [](BuildOwner& x) { memset(x.name, 'a', kNameRoom); }), bad(e, false, [](BuildOwner& x) { memset(x.name, 0, kNameRoom); });
    bad(c, true, [](BuildOwner& x) { x.run = 0; }), bad(c, true, [](BuildOwner& x) { x.hand = -5; }), bad(c, true, [](BuildOwner& x) { x.use = INT_MIN; });
    Check(good && !through, "owners: a number, a name or an amount that makes no sense is refused");
    static char said[4000];
    const auto log_was = g_log_now;
    said[0] = 0, g_log_now = [](const char* f, ...) { const size_t n = strlen(said); va_list v; va_start(v, f), _vsnprintf_s(said + n, sizeof(said) - n, _TRUNCATE, f, v), va_end(v), strcat_s(said, "\n"); };
    LogOwners(), g_log_now = log_was;
    bool quiet = strlen(said) > 100 && !strstr(said, "OFF");
    for (const char* one_name : {"Host_Two", "Guest One", "Porter", "Late B", "steam_", "psn_", "n_"}) quiet = quiet && !strstr(said, one_name);
    Check(quiet, "owners: the log says how many, and never a name");
    if (guest.w.wrong || host.w.wrong || go.refused || ho.refused || go.dead || go.hook_dead) printf("  owners: wrong %d %d, refused %ld %ld, dead %ld %ld\n", guest.w.wrong, host.w.wrong, go.refused, ho.refused, go.dead, go.hook_dead);
    Check(sound && !guest.w.wrong && !host.w.wrong && !go.refused && !ho.refused && !go.dead && !go.hook_dead && !guest.sent && !host.sent && !guest.asked, "owners: at the end every account is held as often as it is used, nothing was sent and nothing asked");
    printf("  owners: %d bytes an entry; log of %d letters:\n%s", static_cast<int>(sizeof(BuildOwner) - offsetof(BuildOwner, number)), static_cast<int>(strlen(said)), said);

    static BYTE broken[0x40];
    Put(broken, 0, 0x10), at_home(guest), SetGlobal(kLikes, broken);
    Guarded(&go.dead, "owners: a fault on purpose", [&] { for (int i = 0; i < 64; ++i) OwnerStep(go, gb, n); });
    const bool fell = go.dead && !OwnersReady() && TryAcquireSRWLockExclusive(reinterpret_cast<SRWLOCK*>(broken + 0x10));
    g = at_x(guest, 1000, 2);
    const int recorded = guest.used;
    use(guest, g), save(guest);
    Check(fell && guest.used == recorded && guest.saves == 2 && !guest.saved_mod && OwnerMay(gb, gb.his[0], n), "owners: after a fault only this is off, buildings still come, and no name of the mod gets into a save or to the service");
    go.dead = 0;

    go.usage.call_original = kept_original[0], go.accounts.call_original = kept_original[1], go.likes.call_original = kept_original[2];
    for (int i = 0; i < kStands; ++i) PutBack(img + stands[i], keep[i], 14);
    for (int i = 0; i < kGlobals; ++i) SetGlobal(globals[i].at, Rd<void*>(kept[i], 0));
    for (Build& b : gb.mine) b = {};
    for (Build& b : gb.his) b = {};
    for (BuildGone& b : gb.gone) b = {};
    for (BuildOwner& b : go.mine) b = {};
    for (BuildOwner& b : go.his) b = {};
    for (OwnerCopy& b : go.copy) b = {};
    for (volatile int& b : go.ours) b = 0;
    ds2likes::Forget(&g_owners), ds2likes::Forget(&ho);
    for (OwnerDone& b : go.done) b = {};
    g_popup = popup_was, gb.manager = nullptr, g_two_pcs = two_was, g_standing = standing_was, g_names.his[0] = name_was, g_bd_table[0x118 / 8] = record_was;
}
