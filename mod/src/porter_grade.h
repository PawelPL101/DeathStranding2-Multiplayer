#pragma once

namespace ds2coop {

constexpr uint32_t kProfiles = 0x623E688;
constexpr uint32_t kMyProfile = 0xC60470;
constexpr uint32_t kProfileOf = 0xC3EE00;
constexpr uint32_t kProfileCopy = 0xC600D0;
constexpr uint32_t kBridgeFind = 0xC4CD30;
constexpr uint32_t kTagAsks = 0x1659D89, kStarsAsk = 0x165CC28, kGradeAsks = 0x15E1A43;
constexpr uint32_t kGradeTakes = 0x15E19FF, kWordsTake = 0x1472DD1, kStarsFind = 0x165CE7C;
constexpr uint32_t kMarksTake = 0x1659F14, kContractFind = 0x165AE6C, kLikesAsk = 0x165AF71, kFrameAsks = 0x165925B;
constexpr uint32_t kSignSet = 0x17E6E18, kSignAsks = 0x17E8307, kSignTakes = 0x17E8357, kSignFind = 0x17E8477;
constexpr uint32_t kMapAsks = 0x16C5B8E, kMapLevel = 0x1481614, kMapContract = 0x14816B6;
constexpr int kGradeTable = 59, kGradeNumbers = 7, kGradeMarks = 4, kGradeAgain = 2, kMarkMost = 1000000;
constexpr size_t kMarksAt[kGradeMarks] = {0x6C, 0x70, 0x74, 0x80};
constexpr size_t kProfileNumbers = 0x20, kProfileRoom = 0x100;
constexpr int kStrangerTable = 63, kStrangers = 128;
constexpr size_t kProfileTable = 0x138, kProfileRow = 0x50, kProfileLock = 0x168;
constexpr int kProfilesMost = 4096;
constexpr int64_t kGradeMost = 1000000000000000;

struct GradeRow {
    uint32_t state, spare;
    int64_t number[kGradeNumbers];
    int mark[kGradeMarks];
};
static_assert(sizeof(GradeRow) == 80);
struct StrangerRow {
    GradeRow grade;
    char name[kNameRoom];
};
struct GradeShown {
    int handle;
    int64_t number[kGradeNumbers];
    int mark[kGradeMarks];
    char steam[32];
};
struct GradeSeen { uint32_t back; volatile LONG his, not_his; };
struct Grades {
    GradeRow mine[1] = {}, his[1] = {};
    SRWLOCK lock = SRWLOCK_INIT;
    GradeShown shown = {}, stranger[kStrangers] = {};
    StrangerRow my_strangers[kStrangers] = {}, his_strangers[kStrangers] = {};
    int known[kStrangers] = {}, strangers = 0, not_known = 0, no_stranger_room = 0;
    unsigned turn = 0;
    Detour profile, copy, bridge;
    LONG64 asked = 0;
    bool on = false, no_room = false;
    volatile LONG dead = 0, refused = 0, stars = 0, texts = 0, marks = 0, linked = 0, not_linked = 0, no_steam = 0, sign_marks = 0;
    GradeSeen seen[6] = {{kSignSet, 0, 0}, {kSignAsks, 0, 0}, {kTagAsks, 0, 0}, {kStarsAsk, 0, 0}, {kMapAsks, 0, 0}, {kWordsTake, 0, 0}};
};
inline Grades g_grades;
inline thread_local int t_grade_given = 0;

inline bool GoodGrade(const GradeRow& r) {
    for (const int64_t v : r.number)
        if (v < 0 || v > kGradeMost) return false;
    for (const int v : r.mark)
        if (v < 0 || v > kMarkMost) return false;
    return true;
}
constexpr Field kGradeSent[] = {{offsetof(GradeRow, number), sizeof(GradeRow) - offsetof(GradeRow, number), false}};
inline void SetGradeTableAt(Tables* all, GradeRow* row, Grades* with) {
    if (!row || all->tables < 17 || all->tables > kGradeTable) return;
    FillTables(all, kGradeTable);
    Table& t = all->table[kGradeTable];
    all->tables = kGradeTable + 1;
    t.first = reinterpret_cast<BYTE*>(row), t.stride = sizeof(GradeRow), t.slots = 1, t.field = kGradeSent, t.fields = 1, t.with = with;
    t.live = [](const Table&, const BYTE* e, int, uint64_t* key) { return *key = 1, As<GradeRow>(e).state == 2; };
    t.begin = [](const Table&, BYTE* e) { As<GradeRow>(e).state = 1; };
    t.good = [](const Table& tb, const BYTE* e) {
        const bool good = GoodGrade(As<GradeRow>(e));
        if (!good && tb.with) InterlockedIncrement(&static_cast<Grades*>(tb.with)->refused);
        return good;
    };
    t.ready = [](const Table&, BYTE* e, uint64_t) { As<GradeRow>(e).state = 2; };
    t.end = [](const Table&, BYTE* e) { As<GradeRow>(e) = {}; };
}
constexpr Field kStrangerSent[] = {{offsetof(GradeRow, number), sizeof(StrangerRow) - offsetof(GradeRow, number), false}};
inline void SetStrangerTableAt(Tables* all, StrangerRow* rows, Grades* with) {
    if (!rows || all->tables < 17 || all->tables > kStrangerTable) return;
    FillTables(all, kStrangerTable);
    Table& t = all->table[kStrangerTable];
    all->tables = kStrangerTable + 1;
    t.first = reinterpret_cast<BYTE*>(rows), t.stride = sizeof(StrangerRow), t.slots = kStrangers, t.field = kStrangerSent, t.fields = 1, t.with = with;
    t.live = [](const Table&, const BYTE* e, int, uint64_t* key) { return *key = 1, As<StrangerRow>(e).grade.state == 2; };
    t.begin = [](const Table&, BYTE* e) { As<StrangerRow>(e).grade.state = 1; };
    t.good = [](const Table& tb, const BYTE* e) {
        const bool good = GoodGrade(As<StrangerRow>(e).grade) && GoodName(As<StrangerRow>(e).name);
        if (!good && tb.with) InterlockedIncrement(&static_cast<Grades*>(tb.with)->refused);
        return good;
    };
    t.ready = [](const Table&, BYTE* e, uint64_t) { As<StrangerRow>(e).grade.state = 2; };
    t.end = [](const Table&, BYTE* e) { As<StrangerRow>(e) = {}; };
}
inline void SetStrangerTable(Tables* all, const TableSet& in) {
    SetStrangerTableAt(all, in.shells == g_shots.his ? g_grades.his_strangers : g_net.mine.shells && in.shells == g_net.mine.shells ? g_grades.my_strangers : nullptr, &g_grades);
}
inline void SetGradeTable(Tables* all, const TableSet& in) {
    SetGradeTableAt(all, in.shells == g_shots.his ? g_grades.his : g_net.mine.shells && in.shells == g_net.mine.shells ? g_grades.mine : nullptr, &g_grades);
}

inline bool GradeOf(Grades& g, int handle, GradeShown* out) {
    if (!handle || !g.on || g.dead) return false;
    AcquireSRWLockShared(&g.lock);
    const GradeShown* its = g.shown.handle == handle ? &g.shown : nullptr;
    for (int i = 0; !its && g.strangers && i < kStrangers; ++i)
        if (g.stranger[i].handle == handle) its = &g.stranger[i];
    const bool his = its != nullptr;
    if (his) *out = *its;
    ReleaseSRWLockShared(&g.lock);
    return his;
}
inline void GradeAsked(Grades& g, uint32_t back, int handle, bool his) {
    for (GradeSeen& e : g.seen)
        if (e.back == back && (his || Ours(g_owners, handle))) InterlockedIncrement(his ? &e.his : &e.not_his);
}
inline bool GradeShows(uint32_t back, int handle) {
    if (back == kGradeAsks) {
        const int given = t_grade_given;
        t_grade_given = 0;
        return given && given == handle;
    }
    const bool shows = back == kTagAsks || back == kStarsAsk || back == kLikesAsk || back == kFrameAsks || back == kSignAsks;
    if (!shows && back != kSignSet && back != kMapAsks) return false;
    GradeShown s;
    const bool his = GradeOf(g_grades, handle, &s);
    GradeAsked(g_grades, back, handle, his);
    return his && shows;
}

inline bool ReadMyGrade(GradeRow* out) {
    BYTE* const all = Global(kProfiles);
    if (!all) return false;
    alignas(16) BYTE own[kProfileRoom];
    memset(own, 0xFF, sizeof(own));
    Call<void>(kMyProfile, all, own);
    GradeRow r = {2, 0, {}, {}};
    memcpy(r.number, own + kProfileNumbers, sizeof(r.number));
    for (int i = 0; i < kGradeMarks; ++i) memcpy(&r.mark[i], own + kMarksAt[i], 4);
    return GoodGrade(r) && (*out = r, true);
}
inline bool ReadStranger(int handle, GradeRow* out) {
    BYTE* const all = Global(kProfiles);
    if (!all) return false;
    auto* const lock = reinterpret_cast<SRWLOCK*>(all + kProfileLock);
    if (!TryAcquireSRWLockShared(lock)) return false;
    GradeRow r = {2, 0, {}, {}};
    bool found = false;
    __try {
        const BYTE* const row = Rd<const BYTE*>(all, kProfileTable);
        const int room = Rd<int>(all, kProfileTable + 0xC);
        for (int i = 0; row && i < room && i < kProfilesMost && !found; ++i) {
            const BYTE* const e = row + static_cast<size_t>(i) * kProfileRow;
            if (!Rd<int>(e, 0x48) || Rd<int>(e, 0x40) != handle) continue;
            const BYTE* const p = e[0] <= 1 ? Rd<const BYTE*>(e, 0x30) : nullptr;
            if (!p) break;
            memcpy(r.number, p + kProfileNumbers, sizeof(r.number));
            for (int k = 0; k < kGradeMarks; ++k) memcpy(&r.mark[k], p + kMarksAt[k], 4);
            found = true;
        }
    } __finally {
        ReleaseSRWLockShared(lock);
    }
    return found && GoodGrade(r) && (*out = r, true);
}
inline int RideOwners(int* out, int room);
inline void TellStrangers(Grades& g, const Owners& w) {
    bool here[kStrangers] = {};
    int none = 0, ride[32];
    const int rides = RideOwners(ride, static_cast<int>(ARRAYSIZE(ride)));
    const auto tell = [&](int builder) {
        if (!builder || Ours(w, builder)) return;
        int at = -1, free = -1;
        for (int i = 0; i < kStrangers && at < 0; ++i) {
            if (g.known[i] == builder) at = i;
            else if (!g.known[i] && free < 0) free = i;
        }
        if (at < 0 && free < 0) return void(++none);
        if (at < 0) g.known[at = free] = builder;
        here[at] = true;
    };
    for (const OwnerDone& d : w.done) tell(d.builder);
    for (int i = 0; i < rides; ++i) tell(ride[i]);
    g.no_stranger_room = none, g.not_known = 0;
    for (int i = 0; i < kStrangers; ++i) {
        if (!here[i]) g.known[i] = 0;
        StrangerRow r = {};
        if (here[i] && !(ReadStranger(g.known[i], &r.grade) && NameOfOwner(g.known[i], r.name))) r = {}, ++g.not_known;
        if (memcmp(&r, &g.my_strangers[i], sizeof(r))) g.my_strangers[i] = r;
    }
}
inline int CopyOwner(const Owners& w, const char* name) {
    BYTE* const t = Global(kAccounts);
    if (!t || !name) return 0;
    int found = 0;
    EnterCriticalSection(AccountLock(t));
    __try {
        for (int i = 0; i < kOurs && !found; ++i) {
            const int handle = w.ours[i];
            const BYTE* const p = AccountAt(t, handle);
            const char* const id = p && p[0x16] == kKindOwnName ? Rd<const char*>(p, 8) : nullptr;
            if (id && !strncmp(id, "n_", 2) && !strcmp(id + 2, name)) found = handle;
        }
    } __finally {
        LeaveCriticalSection(AccountLock(t));
    }
    return found;
}
inline uint64_t HisSteamId() {
    const PairWire& w = g_pair.wire;
    return w.pair.steam ? SteamAt(g_steam_wire, SteamSeatOf(w.peer.sin_addr.s_addr)) : 0;
}
struct GradeIn {
    bool tells;
    LONG64 now;
    const char* his_name;
    uint64_t his_steam;
};
inline void GradeStep(Grades& g, const Owners& w, const GradeIn& in) {
    if (!in.tells) {
        if (g.asked) memset(g.my_strangers, 0, sizeof(g.my_strangers)), memset(g.known, 0, sizeof(g.known));
        g.mine[0] = {}, g.asked = 0;
    }
    else if (!g.asked || in.now - g.asked > g_echo.freq * kGradeAgain) {
        g.asked = in.now;
        GradeRow r = {};
        ReadMyGrade(&r);
        if (memcmp(&r, &g.mine[0], sizeof(r))) g.mine[0] = r;
        TellStrangers(g, w);
    }
    const int turn = static_cast<int>(g.turn++ % kStrangers);
    const StrangerRow& h = g.his_strangers[turn];
    GradeShown its = {};
    if (in.his_name && h.grade.state == 2) its.handle = CopyOwner(w, h.name);
    if (its.handle) memcpy(its.number, h.grade.number, sizeof(its.number)), memcpy(its.mark, h.grade.mark, sizeof(its.mark));
    if (memcmp(&its, &g.stranger[turn], sizeof(its))) {
        AcquireSRWLockExclusive(&g.lock);
        g.strangers += (its.handle != 0) - (g.stranger[turn].handle != 0), g.stranger[turn] = its;
        ReleaseSRWLockExclusive(&g.lock);
    }
    GradeShown s = {};
    if (in.his_name && g.his[0].state == 2) s.handle = CopyOwner(w, in.his_name);
    if (s.handle) {
        memcpy(s.number, g.his[0].number, sizeof(s.number)), memcpy(s.mark, g.his[0].mark, sizeof(s.mark));
        if (in.his_steam) _snprintf_s(s.steam, _TRUNCATE, "steam_%llu", in.his_steam);
    }
    if (!memcmp(&s, &g.shown, sizeof(s))) return;
    AcquireSRWLockExclusive(&g.lock);
    g.shown = s;
    ReleaseSRWLockExclusive(&g.lock);
}
inline void GradeStep(bool ready) {
    Grades& g = g_grades;
    if (!g.on) return;
    GradeIn in = {};
    in.tells = ready && !g_echo.on_title, in.now = Clock();
    if (in.tells && g_names.his[0].state == 2) in.his_name = g_names.his[0].text;
    Guarded(&g.dead, "the porter grade of the other player", [&] {
        if (in.his_name) in.his_steam = HisSteamId();
        GradeStep(g, g_owners, in);
    });
}

inline BYTE* ProfileOfHook(BYTE* all, const int* account) {
    const uint32_t back = static_cast<uint32_t>(CameFrom(g_grades.profile, _ReturnAddress()) - g_echo.base);
    Grades& g = g_grades;
    if (back == kGradeTakes) {
        alignas(16) static thread_local BYTE entry[0x50], profile[kProfileRoom];
        t_grade_given = 0;
        __try {
            GradeShown s;
            const int handle = *account;
            const bool known = GradeOf(g, handle, &s);
            if (known || (g.on && !g.dead && Ours(g_owners, handle))) {
                const BYTE* const at = profile;
                memset(entry, 0, sizeof(entry)), memset(profile, 0xFF, sizeof(profile));
                entry[0] = 1, memcpy(entry + 0x30, &at, 8);
                if (known) memcpy(profile + kProfileNumbers, s.number, sizeof(s.number)), InterlockedIncrement(&g.stars);
                t_grade_given = handle;
                return entry;
            }
        } __except (FeatureFault(GetExceptionInformation(), &g.dead, "the star of the porter grade")) {
            t_grade_given = 0;
        }
    }
    return reinterpret_cast<BYTE* (*)(BYTE*, const int*)>(g.profile.call_original)(all, account);
}
inline uint8_t ProfileCopyHook(void* all, const int* account, BYTE* out, uint8_t quiet) {
    const uint32_t back = static_cast<uint32_t>(CameFrom(g_grades.copy, _ReturnAddress()) - g_echo.base);
    Grades& g = g_grades;
    const bool marks = back == kMarksTake || back == kSignTakes;
    if (back == kWordsTake || marks) {
        __try {
            GradeShown s;
            const bool his = GradeOf(g, *account, &s);
            GradeAsked(g, back, *account, his);
            if (his) {
                memcpy(out + kProfileNumbers, s.number, sizeof(s.number));
                if (marks)
                    for (int i = 0; i < kGradeMarks; ++i) memcpy(out + kMarksAt[i], &s.mark[i], 4);
                InterlockedIncrement(back == kSignTakes ? &g.sign_marks : marks ? &g.marks : &g.texts);
                return 0;
            }
        } __except (FeatureFault(GetExceptionInformation(), &g.dead, "the words of the porter grade")) {
        }
    }
    return reinterpret_cast<uint8_t (*)(void*, const int*, BYTE*, uint8_t)>(g.copy.call_original)(all, account, out, quiet);
}
inline int BridgeWith(const BYTE* list, const char* steam) {
    BYTE* const t = Global(kAccounts);
    if (!t || !*steam) return -1;
    const int count = Rd<int>(list, 0);
    const BYTE* const* const all = Rd<const BYTE* const*>(list, 8);
    int found = -1;
    EnterCriticalSection(AccountLock(t));
    __try {
        for (int i = 0; all && i < count && found < 0; ++i) {
            const BYTE* const p = all[i] ? AccountAt(t, Rd<int>(all[i], 0)) : nullptr;
            if (!p) continue;
            const char *const id = Rd<const char*>(p, 8), *const linked = Rd<const char*>(p, 0x20);
            if ((id && !strcmp(id, steam)) || (linked && !strcmp(linked, steam))) found = i;
        }
    } __finally {
        LeaveCriticalSection(AccountLock(t));
    }
    return found;
}
inline int BridgeFindHook(const BYTE* list, const int* account) {
    const uint32_t back = static_cast<uint32_t>(CameFrom(g_grades.bridge, _ReturnAddress()) - g_echo.base);
    Grades& g = g_grades;
    const bool level = back == kStarsFind || back == kSignFind || back == kMapLevel;
    if (level || back == kContractFind || back == kMapContract) {
        __try {
            GradeShown s;
            if (GradeOf(g, *account, &s)) {
                const int at = BridgeWith(list, s.steam);
                if (level) InterlockedIncrement(!*s.steam ? &g.no_steam : at < 0 ? &g.not_linked : &g.linked);
                return at;
            }
        } __except (FeatureFault(GetExceptionInformation(), &g.dead, "the stars of the connection level")) {
        }
    }
    return reinterpret_cast<int (*)(const BYTE*, const int*)>(g.bridge.call_original)(list, account);
}

inline void PrepareGrades(NearPage& page) {
    static const struct { uint32_t at; BYTE n, bytes[24]; } known[] = {
        {kProfileOf, 16, {0x40, 0x56, 0x41, 0x55, 0x41, 0x57, 0x48, 0x83, 0xEC, 0x40, 0x48, 0x8D, 0xB1, 0x38, 0x01, 0x00}},
        {kProfileCopy, 16, {0x48, 0x89, 0x6C, 0x24, 0x20, 0x48, 0x89, 0x4C, 0x24, 0x08, 0x56, 0x41, 0x56, 0x41, 0x57, 0x48}},
        {kBridgeFind, 16, {0x48, 0x89, 0x5C, 0x24, 0x10, 0x57, 0x48, 0x83, 0xEC, 0x20, 0x8B, 0x02, 0x48, 0x8B, 0xF9, 0x48}},
        {0xC60495, 4, {0x48, 0x8B, 0x4F, 0x30}}, {0xC6049E, 8, {0x48, 0x8B, 0x41, 0x20, 0x48, 0x89, 0x46, 0x20}}, {0xC604CE, 8, {0x48, 0x8B, 0x41, 0x50, 0x48, 0x89, 0x46, 0x50}},
        {0x1659D84, 7, {0xE8, 0x57, 0x85, 0x5F, 0xFF, 0x84, 0xC0}},
        {0x165CC23, 7, {0xE8, 0xB8, 0x56, 0x5F, 0xFF, 0x84, 0xC0}},
        {0x15E1A3E, 7, {0xE8, 0x9D, 0x08, 0x67, 0xFF, 0x84, 0xC0}},
        {0x15E19FA, 5, {0xE8, 0x01, 0xD4, 0x65, 0xFF}},
        {0x165CE77, 5, {0xE8, 0xB4, 0xFE, 0x5E, 0xFF}},
        {0x1472DCC, 9, {0xE8, 0xFF, 0xD2, 0x7E, 0xFF, 0x3C, 0x01, 0x76, 0x91}},
        {0x15E1A62, 4, {0x41, 0x0F, 0xB6, 0x0E}},
        {0x15E1AF2, 24, {0x49, 0x8B, 0x46, 0x30, 0x48, 0x85, 0xC0, 0x74, 0x38, 0x48, 0x8B, 0x48, 0x30, 0x48, 0x8B, 0x68, 0x20, 0x4C, 0x8B, 0x68, 0x28, 0x4C, 0x8B, 0x78}},
        {0x165CEA3, 4, {0x45, 0x03, 0x47, 0x14}},
        {0xC53A64, 4, {0x48, 0x8D, 0x4E, 0x20}},
        {0x165AF6C, 7, {0xE8, 0x6F, 0x73, 0x5F, 0xFF, 0x84, 0xC0}},
        {0x1659256, 7, {0xE8, 0x85, 0x90, 0x5F, 0xFF, 0x84, 0xC0}},
        {0x1659F0F, 8, {0xE8, 0xBC, 0x61, 0x60, 0xFF, 0x0F, 0xB6, 0xC8}},
        {0x165AE67, 7, {0xE8, 0xC4, 0x1E, 0x5F, 0xFF, 0x85, 0xC0}},
        {0x1659F35, 14, {0x8B, 0x45, 0xEC, 0x44, 0x8B, 0x6D, 0xF0, 0x44, 0x8B, 0x65, 0xF4, 0x89, 0x45, 0x78}},
        {0x165AE80, 4, {0x0F, 0xB6, 0x7F, 0x7C}},
        {0x17E8302, 7, {0xE8, 0xD9, 0x9F, 0x46, 0xFF, 0x84, 0xC0}},
        {0x17E8311, 4, {0x41, 0x80, 0xFE, 0x02}},
        {0x17E8334, 4, {0x48, 0x8D, 0x57, 0x2C}},
        {0x17E833C, 4, {0x4C, 0x8D, 0x45, 0xE0}},
        {0x17E8352, 8, {0xE8, 0x79, 0x7D, 0x47, 0xFF, 0x0F, 0xB6, 0xC8}},
        {0x17E842F, 10, {0x8B, 0x45, 0x50, 0x44, 0x8B, 0x7D, 0x4C, 0x8B, 0x75, 0x60}},
        {0x17E8472, 7, {0xE8, 0xB9, 0x48, 0x46, 0xFF, 0x85, 0xC0}},
        {0x17E84AC, 5, {0x45, 0x0F, 0xB6, 0x65, 0x7C}},
        {0x17E6E13, 7, {0xE8, 0xC8, 0xB4, 0x46, 0xFF, 0x84, 0xC0}},
        {0x148160F, 7, {0xE8, 0x1C, 0xB7, 0x7C, 0xFF, 0x85, 0xC0}},
        {0x14816B1, 7, {0xE8, 0x7A, 0xB6, 0x7C, 0xFF, 0x85, 0xC0}},
        {0x14816CA, 4, {0x0F, 0xB6, 0x40, 0x7C}},
        {0xC604EC, 6, {0x8B, 0x41, 0x6C, 0x89, 0x46, 0x6C}},
        {0xC3EE0A, 7, {0x48, 0x8D, 0xB1, 0x38, 0x01, 0x00, 0x00}},
        {0xC3EE1F, 4, {0x44, 0x8B, 0x46, 0x0C}},
        {0xC3EE2F, 18, {0x48, 0x8D, 0x0C, 0x80, 0x48, 0x8B, 0x06, 0x48, 0xC1, 0xE1, 0x04, 0x48, 0x03, 0xC1, 0x83, 0x78, 0x48, 0x00}},
        {0xC3EEC9, 3, {0x3B, 0x47, 0x40}},
        {0xC60131, 7, {0x48, 0x8D, 0x9E, 0x68, 0x01, 0x00, 0x00}},
        {0xC6021D, 13, {0x0F, 0xB6, 0x37, 0x40, 0x80, 0xFE, 0x01, 0x77, 0x13, 0x48, 0x8B, 0x57, 0x30}},
        {0xC6050A, 12, {0x8B, 0x81, 0x80, 0x00, 0x00, 0x00, 0x89, 0x86, 0x80, 0x00, 0x00, 0x00}},
    };
    Grades& g = g_grades;
    g.on = false;
    for (const auto& k : known)
        if (memcmp(g_echo.base + k.at, k.bytes, k.n)) return;
    const size_t used = page.used;
    g.on = g.profile.Prepare(page, g_echo.base + kProfileOf, reinterpret_cast<const void*>(&ProfileOfHook), 6) && g.copy.Prepare(page, g_echo.base + kProfileCopy, reinterpret_cast<const void*>(&ProfileCopyHook), 5) &&
           g.bridge.Prepare(page, g_echo.base + kBridgeFind, reinterpret_cast<const void*>(&BridgeFindHook), 5);
    if (!g.on) page.used = used, g.profile = {}, g.copy = {}, g.bridge = {};
}
inline void OpenGrades() {
    Grades& g = g_grades;
    if (!g.on || (g.profile.Enable() && g.copy.Enable() && g.bridge.Enable())) return;
    g.bridge.Disable(), g.copy.Disable(), g.profile.Disable(), g.on = false, g.no_room = true;
}
inline void LogGrades() {
    const Grades& g = g_grades;
    g_log_now("porter grade%s%s: mine told %s, his known %s, a building of his here %s, his number on Steam %s | the star was given his numbers %ld times, the words %ld times, the small marks %ld times in the tag and %ld times in the sign | connection level: found in my game's own list %ld times, not in it %ld times, no number on Steam to look for %ld times | refused %ld",
              g.on ? "" : g.no_room ? " (OFF, NO ROOM)" : " (OFF, DIFFERENT CODE)", g.dead ? " (OFF AFTER A FAULT)" : "", g.mine[0].state == 2 ? "yes" : "no", g.his[0].state == 2 ? "yes" : "no", g.shown.handle ? "yes" : "no", *g.shown.steam ? "known" : "not known",
              g.stars, g.texts, g.marks, g.sign_marks, g.linked, g.not_linked, g.no_steam, g.refused);
    int told = 0, heard = 0;
    for (int i = 0; i < kStrangers; ++i) told += g.my_strangers[i].grade.state == 2, heard += g.his_strangers[i].grade.state == 2;
    g_log_now("porter grade of others who built here: I told him %d (my game does not know %d, no room %d), he told me %d, of which a building stands here %d", told, g.not_known, g.no_stranger_room, heard, g.strangers);
    int by[4] = {};
    for (int i = 0; i < kBuilds; ++i) ++by[g_owners.copy[i].builder & 3];
    const GradeSeen* const e = g.seen;
    g_log_now("porter grade, where the game asked about a made-up player (his, with his numbers / any other or without numbers): the sign over a thing made ready %ld / %ld, the sign drawn %ld / %ld, the compass tag %ld / %ld, its small stars %ld / %ld, the map %ld / %ld, the words %ld / %ld | copies standing here: his account on them %d, another account %d, none %d",
              e[0].his, e[0].not_his, e[1].his, e[1].not_his, e[2].his, e[2].not_his, e[3].his, e[3].not_his, e[4].his, e[4].not_his, e[5].his, e[5].not_his, by[kBuilderHis], by[kBuilderOther], by[kBuilderNone]);
}

}
