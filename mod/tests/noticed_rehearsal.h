#pragma once

struct NtWorld {
    BYTE manager[0xF0B00];
    BYTE sam[0x400], him[0x400], sam_ai[0x50], his_ai[0x50], part[0x270], player[0x600], players[0x80], rules[0x178];
    BYTE sight_kind[0x60], step_kind[0x60], shot_kind[0x60], hit_kind[0x60], quiet_kind[0x60], side[0x40];
    BYTE sorts[0x30], sort[4][0x10];
    BYTE* list[1];
};
alignas(16) static NtWorld g_nt;
static BYTE* NtStimuli() { return g_nt.manager + 0xB8; }
static void NtF(BYTE* p, uint32_t at, float v) { memcpy(p + at, &v, 4); }
static void NtP(BYTE* p, uint32_t at, const void* v) { Put(p, at, reinterpret_cast<uint64_t>(v)); }
static void NtList(uint32_t at, uint32_t stride, uint32_t before, uint32_t next, uint32_t table) {
    BYTE* const l = NtStimuli() + at;
    BYTE* last = nullptr;
    for (int i = 511; i >= 0; --i) {
        BYTE* const m = l + 0x18 + static_cast<size_t>(i) * stride;
        NtP(m, 0, g_img + table), NtP(m, next, last);
        if (last) NtP(last, before, m);
        last = m;
    }
    NtP(l, 8, last);
}
static void NtEntity(BYTE* e, BYTE* ai, double x, double z, uint64_t id) {
    NtP(e, 0, g_img + 0x324EF08), NtP(e, 0x190, ai), PutD(e, 0xE8, x), PutD(e, 0xF0, 50), PutD(e, 0xF8, z), Put(e, 0x320, id);
    InitializeCriticalSection(reinterpret_cast<CRITICAL_SECTION*>(e + 0x2A8));
    NtP(ai, 0, g_img + 0x3168608), NtP(ai, 0x10, e);
}
static void NtFresh() {
    NtWorld& w = g_nt;
    memset(static_cast<void*>(&w), 0, sizeof(w));
    for (uint32_t snapshot : {0u, 0x58D00u}) NtList(snapshot, 0xD8, 0xC8, 0xD0, 0x316A1F0), NtList(snapshot + 0x1B020, 0xB8, 0xA8, 0xB0, 0x316A170);
    NtEntity(w.sam, w.sam_ai, 1000, 10, 0), NtEntity(w.him, w.his_ai, 1030, 12, ~0ull);
    NtP(w.sam, 0x198, w.side);
    NtP(w.sight_kind, 0, g_img + kSightTable), NtF(w.sight_kind, 0x28, -1), NtF(w.sight_kind, 0x20, 1);
    NtP(w.step_kind, 0, g_img + kSoundTable), NtF(w.step_kind, 0x28, -1);
    NtP(w.shot_kind, 0, g_img + kSoundTable), NtF(w.shot_kind, 0x28, 0.5f);
    for (BYTE* k : {w.hit_kind, w.quiet_kind}) memcpy(k, w.shot_kind, sizeof(w.shot_kind));
    NtP(w.manager, 0x68, w.rules);
    const struct { BYTE type; BYTE* kind; } sorts[4] = {{4, w.step_kind}, {3, w.hit_kind}, {2, w.shot_kind}, {7, w.quiet_kind}};
    for (int i = 0; i < 4; ++i) w.sort[i][0] = sorts[i].type, NtP(w.sort[i], 8, sorts[i].kind);
    const int four = 4;
    memcpy(w.sorts + 0x20, &four, 4), NtP(w.sorts, 0x28, w.sort);
    w.list[0] = w.player;
    const int one = 1;
    memcpy(w.players + 0x38, &one, 4), NtP(w.players, 0x40, w.list);
    NtP(w.player, 0, g_img + 0x3191B68), NtP(w.player, 0x48, w.sam), Put(w.player, 0x298, 0);
    PutD(w.player, 0x2A0, 1000), PutD(w.player, 0x2A8, 50), PutD(w.player, 0x2B0, 10), NtP(w.player, 0x318, w.sam);
    SetGlobal(kStimuli, w.manager), SetGlobal(0x623DF40, w.players), SetGlobal(kNoiseTypes, w.sorts);
}
static int NtHis() {
    int n = 0, k = 0;
    for (const BYTE* m = Rd<const BYTE*>(NtStimuli() + kSounds.at, 0x10); m && k < 2000; m = Rd<const BYTE*>(m, kSounds.next), ++k) n += Rd<uint64_t>(m, 0x98) == kHisSam;
    return n;
}
struct NtMind {
    alignas(16) BYTE agent[0x400], body[0xE20], ai[0x50], entity[0x400], memory[8][0xD0];
    struct { int count, room; BYTE* first; } list;
};
alignas(16) static NtMind g_nm;
static void* NtMemories(BYTE* store, int kind) { return store == g_nm.agent + 0x260 && kind == 1 ? &g_nm.list : nullptr; }
static int g_nm_ran = 0;
static BYTE* NtRemember(BYTE*, BYTE* fresh) {
    ++g_nm_ran;
    for (int i = 0; i < g_nm.list.count; ++i)
        if (Call<bool>(kSameMemory, static_cast<BYTE*>(g_nm.memory[i]), fresh)) return Call<void*>(0x1BE2420, static_cast<BYTE*>(g_nm.memory[i]), fresh), g_nm.memory[i];
    return memcpy(g_nm.memory[g_nm.list.count], fresh, 0xD0), g_nm.memory[g_nm.list.count++];
}
static BYTE* NtSees(uint64_t who, double x, int kind = 1) {
    alignas(16) static BYTE m[0xD0];
    memset(m, 0, sizeof(m)), Put(m, 0x10, ~0ull), memcpy(m + 0x20, &kind, 4), PutD(m, 0x28, x), PutD(m, 0x30, 50), PutD(m, 0x38, 12), NtF(m, 0x90, 10), Put(m, 0xB8, who), m[0xC8] = 1;
    return MemoryHook(g_nm.agent + 0x260, m);
}
static void NtOlder(float seconds) {
    for (int i = 0; i < g_nm.list.count; ++i) NtF(g_nm.memory[i], 0x88, Rd<float>(g_nm.memory[i], 0x88) + seconds);
}
static int NtCount(const GameMarks& l, const BYTE* ai, BYTE** last = nullptr, uint32_t lists = 0) {
    int n = 0;
    for (BYTE* m = Rd<BYTE*>(NtStimuli() + lists, l.at + 0x10); m && n < 2000; m = Rd<BYTE*>(m, l.next)) {
        n += !ai || Rd<const BYTE*>(m, 0x20) == ai;
        if (last) *last = m;
    }
    return n;
}
static void NtSams() {
    const float still[4] = {};
    BYTE* const a = Call<BYTE*>(kMakeSight, NtStimuli(), g_nt.sam_ai, g_nt.sight_kind, g_nt.sam + 0xE8, still, g_nt.sam_ai);
    BYTE* const b = Call<BYTE*>(kNoise, NtStimuli(), g_nt.sam_ai, g_nt.step_kind, g_nt.sam + 0xE8, g_nt.sam_ai);
    if (!a || !b) return;
    Put(a, 0x98, 0), Put(b, 0x98, 0), PutD(a, 0x38, 11.5), NtF(a, 0xB4, 1.5f), NtF(a, 0xB8, 1), NtF(a, 0xBC, 0.1f), NtF(b, 0xA0, 0.7f);
    NtP(g_nt.part, 0x148, a), NtP(g_nt.part, 0x180, b);
}
static void NtAiStep(float dt = 1.0f / 60) {
    double t = Rd<double>(g_nt.manager, 0xEDED8) + dt;
    memcpy(g_nt.manager + 0xEDED8, &t, 8);
    SetGlobal(0x6281668, nullptr), memcpy(g_img + 0x6281668, &dt, 4);
    Call<void>(0x4EF5F0, NtStimuli()), Call<void>(0x4F0020, NtStimuli());
}
static bool NtNear(const BYTE* m, uint32_t at, double x, double y, double z) {
    return m && fabs(Rd<double>(m, at) - x) < 1e-6 && fabs(Rd<double>(m, at + 8) - y) < 1e-6 && fabs(Rd<double>(m, at + 16) - z) < 1e-6;
}
static void NtTake(BYTE* m) { if (m) Call<void>(kTakeMark, NtStimuli(), m); }
template <class T> static T NtAt(const BYTE* m, uint32_t at) { return m ? Rd<T>(m, at) : T{}; }
static void* NtFind(BYTE* parts, const void* type) {
    const volatile uint64_t many = Rd<uint64_t>(parts, 0x10), kinds = Rd<uint64_t>(parts, 0x18);
    (void)many, (void)kinds;
    return parts == g_nt.sam + 0xA0 && type == g_echo.base + kTypeHumanoidPart ? g_nt.part : nullptr;
}

static void NoticedRehearsal(BYTE* img) {
    Check(g_noticed.on, "noticed: the game's code is as it was read, and the three hooks are ready");
    {
        NearPage page;
        const bool room = page.Allocate(g_echo.base, 0xA300000);
        for (Detour* d : {&g_noticed.place, &g_noticed.speed, &g_noticed.who, &g_noticed.noise, &g_noticed.memory}) d->Disable();
        const Noticed kept = g_noticed;
        PrepareNoticed(page);
        bool off = room && g_noticed.on;
        for (uint32_t at : {0x4F0805u, 0x4F0ED6u, 0x2455DCu, 0x12F7C9u, 0x4F087Du, 0x4EF8EFu, 0x7F147Fu, 0x7F17D3u, 0x7F14DFu, 0x7F15ABu, 0x7F17FDu, 0x1CBBB18u, 0x18BCC63u}) {
            DWORD old;
            VirtualProtect(img + at, 1, PAGE_EXECUTE_READWRITE, &old), img[at] ^= 1;
            page.used = 0, PrepareNoticed(page), off = off && !g_noticed.on;
            img[at] ^= 1, VirtualProtect(img + at, 1, old, &old);
        }
        bool apart = true;
        for (uint32_t at : {kNoiseOfType + 1, 0xAC6CAEu, 0xAC6CDBu, kNewMemory + 9, kSameMemory + 2, kMemoriesOf + 2, 0x18C5B15u, 0x18C62FDu, 0x18C9549u, 0x18C625Bu, 0x18C62D7u, 0x1BE26A7u, 0x1BE266Bu, 0x1BE2912u}) {
            DWORD old;
            VirtualProtect(img + at, 1, PAGE_EXECUTE_READWRITE, &old), img[at] ^= 1;
            page.used = 0, PrepareNoticed(page), apart = apart && g_noticed.on && g_noticed.noise_on == (at >= 0x1000000) && g_noticed.memory_on == (at < 0x1000000);
            if (!apart) printf("      (%X: on %d, noises %d, memory %d)\n", at, g_noticed.on, g_noticed.noise_on, g_noticed.memory_on);
            img[at] ^= 1, VirtualProtect(img + at, 1, old, &old);
        }
        g_noticed = kept;
        Check(off, "noticed: one byte that differs, and only this part stays off");
        Check(apart && g_noticed.noise_on && g_noticed.memory_on, "noticed: his noises, and who of us two an enemy goes for, have a switch of their own each");
    }
    const struct { uint32_t at; const void* fn; } locks[] = {{0x2C173C0, reinterpret_cast<const void*>(&TryAcquireSRWLockExclusive)}, {0x2C173E8, reinterpret_cast<const void*>(&AcquireSRWLockExclusive)},
                                                            {0x2C173F0, reinterpret_cast<const void*>(&ReleaseSRWLockExclusive)}, {0x2C17410, reinterpret_cast<const void*>(&TryEnterCriticalSection)},
                                                            {0x2C173F8, reinterpret_cast<const void*>(&EnterCriticalSection)}, {0x2C173A8, reinterpret_cast<const void*>(&LeaveCriticalSection)},
                                                            {0x2C16B48, reinterpret_cast<const void*>(static_cast<void* (*)(void*, const void*, size_t)>(&memmove))}};
    BYTE kept_locks[7][8], kept[6][8], find[14], tell[14];
    const uint32_t globals[6] = {kStimuli, 0x623DF40, 0x6281668, kOnlyOne, kNpcManager, kNoiseTypes};
    for (int i = 0; i < 7; ++i) memcpy(kept_locks[i], img + locks[i].at, 8), SetGlobal(locks[i].at, locks[i].fn);
    for (int i = 0; i < 6; ++i) memcpy(kept[i], img + globals[i], 8);
    memcpy(find, img + kFindComponent, 14), memcpy(tell, img + 0x1618C0, 14);
    StandIn(0x1618C0, reinterpret_cast<const void*>(+[](void*, void*, void*, int) {}));

    static Noticed n;
    NoticedIn in = {};
    const auto fresh = [&] {
        NtFresh(), NtSams();
        n.~Noticed(), new (&n) Noticed();
        n.on = true, n.his = {1.25f, 0, 1, 0.5f, 1, 1, 0, 0, {}, 2};
        in = {true, g_nt.him, g_nt.sam, g_nt.part, {1030, 50, 12}, 5000 * g_echo.freq};
    };
    const auto step = [&](double x) { in.at[0] = x, in.now += g_echo.freq / 60, NoticedStep(n, in), NtAiStep(); };

    fresh();
    step(1030), step(1030.05), step(1030.1);
    BYTE* last = nullptr;
    const bool one = NtCount(kSights, g_nt.his_ai) == 1 && NtCount(kSounds, g_nt.his_ai) == 1 && NtCount(kSights, nullptr) == 2 && NtCount(kSounds, nullptr) == 2;
    NtCount(kSights, nullptr, &last);
    const BYTE* const m = n.sight;
    Check(one && m && n.sound && n.made == 2, "noticed: he has exactly one sight mark and one lasting sound mark, however often the step runs");
    Check(m && Rd<uint64_t>(m, 0x98) == kHisSam && Rd<uint64_t>(n.sound, 0x98) == kHisSam && kHisSam >> 56 == 0 && kHisSam && Rd<BYTE*>(m, 0x20) == g_nt.his_ai && !Rd<BYTE*>(m, 0x18),
          "noticed: the owner is the AI part of his own body, with the id of a player that is not Sam's");
    Check(m && NtNear(m, 0x28, 1030.1, 50, 13.5) && NtNear(m, 0x58, 1030.1, 50, 13.5) && NtNear(n.sound, 0x58, 1030.1, 50, 12) && fabsf(Rd<float>(m, 0xA4) - 3) < 0.01f,
          "noticed: both follow his body, the sight mark as high on him as the game puts it on Sam, with his speed");
    Check(m && Rd<float>(m, 0xB4) == 1.25f && Rd<float>(m, 0xB8) == 1 && Rd<float>(m, 0xBC) == 0.1f && Rd<float>(n.sound, 0xA0) == 0.5f, "noticed: how visible and how loud he is are the numbers of his own PC");
    Check((Rd<uint64_t>(g_nt.him, 0x98) & 0x800) && Rd<void*>(g_nt.him, 0x198) == g_nt.side && n.sided == 1, "noticed: his body is known to the AI as used and has Sam's side, set once");
    {
        const BYTE* first = Rd<const BYTE*>(NtStimuli() + 0x58D00, 0x10);
        const BYTE* second = first ? Rd<const BYTE*>(first, 0xD0) : nullptr;
        const bool order = second && NtAt<uint64_t>(first, 0x98) == kHisSam && Rd<uint64_t>(second, 0x98) == 0;
        NtSams();
        NtAiStep();
        const BYTE* again = Rd<const BYTE*>(NtStimuli() + 0x58D00, 0x10);
        Check(last == m && order && again && Rd<uint64_t>(again, 0x98) == kHisSam,
              "noticed: the senses meet his mark before the real Sam's, also after Sam's was made anew, so the real Sam is never the one that is overwritten");
    }
    bool all_gone = true, came_back = true;
    for (int way = 0; way < 6; ++way) {
        fresh(), step(1030);
        const bool there = n.sight && n.sound;
        BYTE* const him = in.him;
        const BYTE* const part = in.part;
        if (way == 0) in.here = false;
        if (way == 1) in.him = nullptr;
        if (way == 2) in.part = nullptr;
        if (way == 3) n.his.sight = n.his.sound = 0;
        if (way == 4) n.his.known = 0;
        if (way == 5) NtP(g_nt.sam, 0x198, nullptr);
        step(1031);
        all_gone = all_gone && there && !n.sight && !n.sound && !NtCount(kSights, g_nt.his_ai) && !NtCount(kSounds, g_nt.his_ai) && NtCount(kSights, nullptr) == 1 && NtCount(kSounds, nullptr) == 1 && n.taken == 2;
        in.here = true, in.him = him, in.part = part, n.his.sight = n.his.sound = 1, n.his.known = 2, NtP(g_nt.sam, 0x198, g_nt.side);
        step(1031), step(1032);
        came_back = came_back && NtCount(kSights, g_nt.his_ai) == 1 && NtCount(kSounds, g_nt.his_ai) == 1 && n.lost == 0;
    }
    Check(all_gone, "noticed: hidden, gone, no Sam, not shown by his own game, nothing heard of him, or no side: both marks are taken out and Sam's stay");
    Check(came_back, "noticed: and when he is there again he has one of each again");
    fresh(), step(1030);
    {
        BYTE* const was = n.sight;
        NtTake(was);
        const float still[4] = {};
        BYTE* const other = Call<BYTE*>(kMakeSight, NtStimuli(), g_nt.sam_ai, g_nt.sight_kind, g_nt.sam + 0xE8, still, g_nt.sam_ai);
        const bool same_place = other == was;
        in.here = false, step(1030);
        Check(same_place && n.lost == 1 && n.taken == 1 && NtCount(kSights, g_nt.sam_ai) == 2, "noticed: a place in the game's list that is somebody else's by now is left alone");
        fresh(), step(1030), NtTake(n.sight), step(1031);
        Check(n.lost == 1 && NtCount(kSights, g_nt.his_ai) == 1 && NtNear(n.sight, 0x28, 1031, 50, 13.5), "noticed: a mark the game took away is made anew");
    }
    fresh();
    {
        const float still[4] = {};
        while (Call<BYTE*>(kMakeSight, NtStimuli(), g_nt.sam_ai, g_nt.sight_kind, g_nt.sam + 0xE8, still, g_nt.sam_ai)) {}
        step(1030), step(1030);
        const bool full = !n.sight && n.sound && n.full == 2 && NtCount(kSights, nullptr) == 512;
        fresh(), NtF(g_nt.sight_kind, 0x28, 2), step(1030);
        const bool ends = !n.sight && n.no_kind == 1;
        fresh(), step(1030);
        static BYTE other[0x60];
        memcpy(other, g_nt.sight_kind, sizeof(other)), NtP(Rd<BYTE*>(g_nt.part, 0x148), 8, other), step(1030);
        const bool sort = n.sight && Rd<BYTE*>(n.sight, 8) == other && NtCount(kSights, g_nt.his_ai) == 1 && n.taken == 1;
        Check(full && ends && sort, "noticed: with the game's list full, or with a sort of mark that could not be taken out, there is none; when Sam's sort changes his does too");
    }
    fresh(), step(1030);
    {
        const double at[3] = {1031, 50, 13};
        HisNoise(n, 0, at, in.now), HisNoise(n, 0, at, in.now + g_echo.freq / 100), HisNoise(n, 1, at, in.now);
        BYTE* const noise = Rd<BYTE*>(NtStimuli(), kSounds.at + 0x10);
        const bool made = NtHis() == 3 && NtCount(kSounds, g_nt.his_ai) == 1 && n.noises[0] == 1 && n.quiet[0] == 1 && n.noises[1] == 1 && NtAt<uint64_t>(noise, 0x98) == kHisSam && NtNear(noise, 0x28, 1031, 50, 13) &&
                          NtAt<float>(noise, 0xA0) == 0.5f && NtAt<float>(NtAt<BYTE*>(noise, kSounds.next), 0xA0) == 1;
        DropMarks(n);
        const int left = NtHis();
        BYTE* gone[1] = {g_nt.him};
        struct { BYTE** first; int count, room; } removed = {gone, 1, 1};
        Call<void>(0x4F49F0, NtStimuli() + kSounds.at, &removed);
        const bool nameless = left == 2 && !NtCount(kSounds, g_nt.his_ai) && NtCount(kSounds, nullptr) == 3 && !NtAt<void*>(noise, 0x20);
        for (int i = 0; i < 60; ++i) NtAiStep();
        Check(made, "noticed: a shot and a hit of his are one noise each, at their place, and not more than five a second");
        Check(nameless && NtCount(kSounds, nullptr) == 1, "noticed: a noise may outlive him: nothing in it leads to his body, and it ends by itself");
        fresh(), step(1030), NtF(g_nt.shot_kind, 0x28, -1), HisNoise(n, 0, at, in.now), NtF(g_nt.shot_kind, 0x28, 0.5f), NtP(g_nt.sort[2], 8, g_nt.sight_kind), HisNoise(n, 0, at, in.now);
        g_nt.sort[2][0] = 9, HisNoise(n, 0, at, in.now), SetGlobal(kNoiseTypes, nullptr), HisNoise(n, 0, at, in.now);
        Check(n.no_noise == 4 && n.lasts == 1 && n.no_sort == 1 && n.no_type == 1 && n.no_list == 1 && !n.noises[0] && NtHis() == 1, "noticed: without the right data, or with a noise that would never end, there is none, and the log can say why");
    }

    fresh();
    {
        const Noticed was = g_noticed;
        void* const sam_was = g_echo.sam_entity;
        void* const model_was = g_echo.sam_model;
        const bool two = g_two_pcs, in_place = g_noticed.noise.Enable();
        g_two_pcs = true, g_echo.sam_entity = decltype(g_echo.sam_entity)(g_nt.sam), g_echo.sam_model = g_nt.sam;
        memset(static_cast<void*>(g_noticed.own), 0, sizeof(g_noticed.own)), g_noticed.noise_on = true;
        const double gun[3] = {1002, 50, 13}, wall[3] = {1044, 51, 14};
        const uint64_t me = 0, enemy = 1ull << 56 | 5;
        const auto fires = [&](int type, const double* at, const uint64_t& who) { return Call<BYTE*>(kNoiseOfType, type, at, &who); };
        NoticedSent row = {};
        fires(2, gun, enemy), fires(3, wall, enemy), fires(2, gun, kHisSam), fires(9, gun, me);
        TellNoises(g_noticed, &row);
        const bool not_mine = in_place && row.tells && !row.heard[0].count && !row.heard[1].count;
        BYTE* const shot = fires(7, gun, me);
        if (shot) NtF(shot, 0xA0, 0.25f);
        fires(3, wall, me);
        TellNoises(g_noticed, &row);
        const NoiseTold &a = row.heard[0], &b = row.heard[1];
        Check(not_mine && a.count == 1 && a.type == 7 && a.at[0] == 1002 && a.at[2] == 13 && a.loud == 0.25f && b.count == 1 && b.type == 3 && b.at[0] == 1044,
              "noticed: the noises my game makes for my Sam are noted for the other PC: what sort, where and how loud; an enemy's, his and one that makes no noise are not");
        if (shot) NtF(shot, 0xA0, 0.75f);
        TellNoises(g_noticed, &row);
        const bool stays = row.heard[0].loud == 0.25f && row.heard[0].count == 1;
        g_echo.sam_entity = decltype(g_echo.sam_entity)(reinterpret_cast<BYTE*>(0x10)), g_echo.sam_model = nullptr;
        const bool next_world = fires(2, gun, me) != nullptr && !g_noticed.noise_dead;
        Check(next_world, "noticed: while the next world loads a noise is not looked up with the Sam of the last one");
        g_echo.sam_model = g_nt.sam;
        const bool works = fires(2, gun, me) != nullptr;
        Check(stays && works && g_noticed.noise_dead == 1 && !g_noticed.dead, "noticed: a fault while mine are noted leaves the game's noise as it is, and only that goes off");
        g_noticed.noise.Disable();
        g_noticed = was, g_echo.sam_entity = decltype(g_echo.sam_entity)(sam_was), g_echo.sam_model = model_was, g_two_pcs = two;

        fresh(), row.known = 2, row.sight = row.sound = 1, row.seen = 1, row.size = 1, n.his = row;
        step(1030), HearNoises(n, in.now);
        const bool first = NtHis() == 1;
        ++n.his.heard[0].count, step(1030), HearNoises(n, in.now);
        const BYTE* const his_shot = Rd<const BYTE*>(NtStimuli(), kSounds.at + 0x10);
        const bool heard = NtHis() == 2 && NtAt<BYTE*>(his_shot, 8) == g_nt.quiet_kind && NtNear(his_shot, 0x28, 1002, 50, 13) && NtAt<float>(his_shot, 0xA0) == 0.25f;
        step(1030), HearNoises(n, in.now);
        Check(first && heard && NtHis() == 2 && n.noises[0] == 1, "noticed: a shot of his makes here the noise his game made, a quiet gun a quiet one, once each; what he shot before we met is not heard");
        n.his.known = 0, HearNoises(n, in.now), n.his.known = 2, n.his.heard[0].count += 5, in.now += g_echo.freq, HearNoises(n, in.now);
        Check(n.noises[0] == 1, "noticed: what he shot while nothing was heard of him is not made up for");
    }

    fresh(), step(1030);
    {
        static BYTE one_only[0x30], kinds[2] = {5, 1};
        BYTE of[14];
        const int two_kinds = 2;
        const uint64_t me = 0;
        const Noticed was = g_noticed;
        void* const way_was = g_noticed.memory.call_original;
        memcpy(of, img + kMemoriesOf, 14);
        StandIn(kMemoriesOf, reinterpret_cast<const void*>(&NtMemories));
        g_noticed.memory.call_original = reinterpret_cast<void*>(&NtRemember), g_noticed.was = true;
        const auto enemy = [&](double x, int only) {
            memset(static_cast<void*>(&g_nm), 0, sizeof(g_nm));
            g_nm.list.first = g_nm.memory[0], g_nm.list.room = 8;
            NtEntity(g_nm.entity, g_nm.ai, x, 12, 1ull << 56 | 9), NtP(g_nm.agent, 0x28, g_nm.body), NtP(g_nm.body, 0xE10, g_nm.ai);
            memcpy(one_only, &only, 4), NtP(one_only, 8, kinds), SetGlobal(kOnlyOne, one_only);
        };
        const auto goes_for = [] { return g_nm.list.count ? Rd<uint64_t>(g_nm.memory[0], 0xB8) : ~0ull; };
        bool right = true;
        for (double x : {1031.0, 1029.0, 1001.0, 999.0})
            for (bool sam_last : {true, false}) {
                enemy(x, two_kinds);
                for (int s = 0; s < 5; ++s) NtSees(sam_last ? kHisSam : me, sam_last ? 1030 : 1000), NtSees(sam_last ? me : kHisSam, sam_last ? 1000 : 1030), NtOlder(0.1f);
                right = right && g_nm.list.count == 1 && goes_for() == (x > 1015 ? kHisSam : me);
            }
        Check(right && g_noticed.he_nearer > 0 && g_noticed.sam_nearer > 0, "noticed: an enemy who sees both Sams goes for the nearer one, whichever of them he looked at last");
        enemy(1031, two_kinds), NtSees(kHisSam, 1030), NtOlder(0.9f), NtSees(me, 1000);
        const bool still = goes_for() == kHisSam;
        NtOlder(0.2f), NtSees(me, 1000);
        Check(still && goes_for() == me, "noticed: when he has not seen the nearer one for a second he goes for the other");
        enemy(1015, two_kinds), NtSees(kHisSam, 1030);
        bool calm = true;
        for (int s = 0; s < 6; ++s) NtSees(me, 1000 + (s & 1)), calm = calm && goes_for() == kHisSam, NtSees(kHisSam, 1030), NtOlder(0.1f);
        Check(calm, "noticed: with both about as far he does not change his mind at every step");
        enemy(1031, two_kinds), NtSees(kHisSam, 1030), NtSees(me, 1000, 0x34);
        const bool other_kind = g_nm.list.count == 2;
        enemy(1031, 1), NtSees(kHisSam, 1030), NtSees(me, 1000);
        const bool two_memories = g_nm.list.count == 2;
        enemy(1031, two_kinds), NtSees(kHisSam, 1030), NtSees(1ull << 56 | 7, 1000);
        Check(other_kind && two_memories && goes_for() == (1ull << 56 | 7), "noticed: other memories, a world where there is room for both, and anybody who is no player: all as the game does it");
        enemy(1031, two_kinds), NtSees(kHisSam, 1030), NtP(g_nm.agent, 0x28, nullptr);
        const int ran = g_nm_ran;
        NtSees(me, 1000);
        const bool no_place = g_nm_ran == ran + 1 && !g_noticed.memory_dead;
        NtP(g_nm.agent, 0x28, reinterpret_cast<const void*>(0x10)), NtSees(kHisSam, 1030);
        Check(no_place && g_nm_ran == ran + 2 && g_noticed.memory_dead == 1 && !g_noticed.dead, "noticed: without the enemy's place, or after a fault, the game does what it always did, and only that goes off");
        g_noticed = was, g_noticed.memory.call_original = way_was;
        PutBack(img + kMemoriesOf, of, 14);
    }

    fresh(), step(1030);
    {
        const bool was_on = g_noticed.on, opened = g_noticed.place.Enable() && g_noticed.speed.Enable() && g_noticed.who.Enable();
        g_noticed.ai = g_nt.his_ai;
        alignas(16) BYTE target[0x60] = {};
        const auto aim = [&](uint64_t id, double* at) { Put(target, 0x20, id), at[0] = at[1] = at[2] = 0; return static_cast<BYTE>(Call<uint64_t>(kAimPlace, target, at)); };
        double real[3], his[3], later[3];
        alignas(16) float speed[4] = {9, 9, 9, 9};
        const bool r = aim(0, real), real_who = Call<BYTE*>(kAimWho, target) == g_nt.sam_ai;
        const bool h = aim(kHisSam, his), his_who = Call<BYTE*>(kAimWho, target) == g_nt.his_ai;
        const bool moves = static_cast<BYTE>(Call<uint64_t>(kAimSpeed, target, speed)) != 0;
        Check(opened && r && fabs(real[0] - 1000) < 1e-6 && real_who, "noticed: an enemy that aims at the real Sam still does");
        Check(h && fabs(his[0] - 1030) < 1 && his_who && moves && Rd<uint64_t>(target, 0x20) == kHisSam && !Rd<void*>(target, 0) && g_noticed.aimed == 3,
              "noticed: an enemy that aims at the other Sam aims at his body (place, speed, line of fire), and its own target is not changed");
        g_noticed.ai = nullptr, g_noticed.was = true, g_noticed.last[0] = 1077, g_noticed.last[1] = 50, g_noticed.last[2] = 12;
        const bool l = aim(kHisSam, later);
        Check(l && later[0] == 1077 && later[2] == 12 && Call<BYTE*>(kAimWho, target) == g_nt.sam_ai && g_noticed.aimed_last == 1, "noticed: when he has gone, at the last place he had, never at the real Sam");
        g_noticed.ai = g_nt.his_ai, NtP(target, 0, g_nt.sam_ai);
        double direct[3];
        Check(aim(kHisSam, direct) && fabs(direct[0] - 1000) < 1 && g_noticed.aimed == 3, "noticed: a target that already is somebody is left as it is");
        g_noticed.who.Disable(), g_noticed.speed.Disable(), g_noticed.place.Disable();
        g_noticed.ai = nullptr, g_noticed.was = false, g_noticed.aimed = g_noticed.aimed_last = 0, g_noticed.on = was_on;
    }

    fresh();
    {
        NoticedSent mine = {}, none = {1, 1, 1, 1, 1, 1, 0, 0, {}, 2};
        TellMine(&mine, g_nt.part), TellMine(&none, nullptr);
        const bool told = mine.known == 2 && mine.sight && mine.sound && mine.seen == 1.5f && mine.size == 1 && fabsf(mine.loud - 0.7f) < 0.02f && !none.known && !none.sight;
        NtP(g_nt.part, 0x148, nullptr), TellMine(&mine, g_nt.part);
        Check(told && !mine.sight && mine.sound && mine.known == 2, "noticed: the other PC is told what my game keeps for me, and that it hides me");
        static Tables out, back_in;
        static Courier way, back;
        static Noticed me, he;
        static BYTE empty[8];
        for (Table* t : {out.table, back_in.table})
            for (int k = 0; k < 19; ++k) t[k].first = empty, t[k].stride = 8, t[k].slots = 1, t[k].live = [](const Table&, const BYTE*, int, uint64_t* key) { return *key = 0, false; };
        out.tables = back_in.tables = 19;
        SetNoticedTableAt(&out, &me.mine, &me), SetNoticedTableAt(&back_in, &he.his, &he);
        const bool wired = OpenTables(&out) && OpenTables(&back_in) && out.tables == 21 && back_in.tables == 21;
        OpenCourier(&way), OpenCourier(&back);
        LONG64 now = 4000 * g_echo.freq;
        bool sound = true;
        const auto run = [&](int steps) {
            for (int s = 0; s < steps; ++s) {
                now += g_echo.freq / 60;
                SendTables(&out, &way);
                static BYTE packet[4096];
                const int bytes = PutParcels(&way, now, g_echo.freq / 10, packet, sizeof(packet));
                if (PkAny() % 4) sound = GetParcels(&back, packet, bytes, false, true) >= 0 && sound;
                while (const Parcel* q = NextParcel(&back)) sound = TakeParcel(&back_in, q->data, q->bytes, 0) && sound, Opened(&back);
                const int a = PutParcels(&back, now, g_echo.freq / 10, packet, sizeof(packet));
                GetParcels(&way, packet, a, true, false);
            }
        };
        me.mine = {1.5f, 0, 1, 0.75f, 1, 1, 1, 0, {{3, 2, {1002, 50, 13}, 0.25f}}, 2}, run(60);
        const bool came = he.his.known == 2 && he.his.tells && he.his.heard[0].count == 3 && he.his.heard[0].at[0] == 1002 && he.his.seen == 1.5f && he.his.loud == 0.75f && he.his.sight == 1;
        me.mine.loud = 0.25f, me.mine.sight = 0, run(60);
        const bool changed = he.his.known == 2 && he.his.loud == 0.25f && !he.his.sight;
        me.mine = {}, run(60);
        Check(wired && sound && came && changed && !he.his.known, "noticed: his numbers come over list 20, change and go, over a line that loses one packet in four");
        bool odd = true;
        for (int k = 0; k < 9; ++k) {
            NoticedSent bad = {1, 1, 1, 1, 1, 1, 0, 0, {}, 1};
            if (k == 0) bad.seen = NAN;
            if (k == 1) bad.loud = -1;
            if (k == 2) bad.size = 1e30f;
            if (k == 3) bad.sight = 2;
            if (k == 4) bad.sound = 200;
            if (k == 5) bad.heard[1].type = 99;
            if (k == 6) bad.heard[0].at[1] = NAN;
            if (k == 7) bad.heard[0].loud = -2;
            if (k == 8) bad.tells = 7;
            odd = odd && !back_in.table[20].good(back_in.table[20], reinterpret_cast<const BYTE*>(&bad));
        }
        Check(odd && he.refused == 9, "noticed: numbers that make no sense are refused and counted");
    }

    {
        const bool two = g_two_pcs, open = g_pair.open, leaving = g_body.leaving;
        const LineState seen = g_pair.seen;
        const PairRole role = g_pair.wire.pair.role;
        const LeavePhase phase = g_leave.phase;
        void* const sam = g_echo.sam_entity;
        void* const model = g_echo.sam_model;
        BYTE* const entity = g_body.entity;
        const auto suit = g_body.suit;
        const int boots = g_body.boots_in;
        const auto bits = g_echo.s.bits0;
        const auto weak = g_body.weak;
        BYTE spot[24];
        memcpy(spot, g_body.spot, 24);
        const Noticed kept_n = g_noticed;
        StandIn(kFindComponent, reinterpret_cast<const void*>(&NtFind));
        const auto set = [&] {
            fresh();
            const Noticed& k = kept_n;
            g_noticed = k, g_noticed.on = true, g_noticed.dead = g_noticed.drop_dead = 0, g_noticed.his = n.his, g_noticed.sight = g_noticed.sound = nullptr, g_noticed.stimuli = nullptr, g_noticed.ai = nullptr;
            g_two_pcs = true, g_pair.open = true, g_pair.seen = LineState::Open, g_pair.wire.pair.role = PairRole::Host, g_leave.phase = LeavePhase::Idle, g_body.leaving = false;
            g_echo.sam_entity = decltype(g_echo.sam_entity)(g_nt.sam), g_echo.sam_model = g_nt.sam, g_body.entity = g_nt.him, g_body.suit = decltype(g_body.suit)(g_nt.side), g_body.boots_in = 0, g_echo.s.bits0 = 0;
            g_body.weak.target = decltype(g_body.weak.target)(g_nt.him + 0x20);
            const double at[3] = {1030, 50, 12};
            memcpy(g_body.spot, at, 24);
        };
        const auto marks = [] { return NtCount(kSights, g_nt.his_ai) + NtCount(kSounds, g_nt.his_ai); };
        set(), NoticedStep(true);
        const bool there = marks() == 2 && g_noticed.mine.known == 2;
        bool none = true;
        for (int way = 0; way < 9; ++way) {
            set(), NoticedStep(true);
            const int before = marks();
            if (way == 0) g_leave.phase = LeavePhase::Clear;
            if (way == 1) g_pair.wire.pair.role = PairRole::Join;
            if (way == 2) g_pair.seen = LineState::Closed;
            if (way == 3) g_echo.s.bits0 = kLeaveBits;
            if (way == 4) g_body.leaving = true;
            if (way == 5) g_body.suit = {};
            if (way == 6) g_body.boots_in = 3;
            if (way == 7) DropNoticed();
            if (way != 7) NoticedStep(way != 8);
            const bool fine = before == 2 && marks() == 0;
            if (!fine) printf("  noticed way %d: before %d after %d\n", way, before, marks());
            none = none && fine;
        }
        Check(there && none, "noticed: leaving, the title, a scene, the line gone, the other PC deciding, not dressed yet, or his body going: no mark of him is left");
        {
            static BYTE body_was[sizeof(g_body)];
            set(), NoticedStep(true), memcpy(body_was, static_cast<void*>(&g_body), sizeof(g_body));
            const int before = marks();
            g_body.weak.target = nullptr;
            RemoveBody("a test"), memcpy(static_cast<void*>(&g_body), body_was, sizeof(g_body));
            Check(before == 2 && marks() == 0 && !g_noticed.ai, "noticed: when his body is removed his marks go with it, in the same step");
        }
        {
            void* const gone = VirtualAlloc(nullptr, 0x1000, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
            VirtualFree(gone, 0, MEM_RELEASE);
            set(), g_body.entity = nullptr, g_echo.sam_entity = gone, g_echo.sam_model = nullptr, NoticedStep(true);
            const bool loads = gone && !g_noticed.dead && !g_noticed.mine.known && marks() == 0;
            g_body.entity = g_nt.him, g_echo.sam_entity = decltype(g_echo.sam_entity)(g_nt.sam), g_echo.sam_model = g_nt.sam, NoticedStep(true);
            Check(loads && marks() == 2 && g_noticed.mine.known == 2, "noticed: in the second world of a session the Sam of the first is not asked for anything, and with the new one it goes on");
        }
        set(), g_two_pcs = false, NoticedStep(true);
        Check(marks() == 0 && !Rd<void*>(g_nt.him, 0x198), "noticed: in the one-PC test nothing of the game is changed");
        set(), NoticedStep(true), g_pair.seen = LineState::Open;
        Step hit = {};
        hit.kind = kOneTime;
        const float at_hit[3] = {1040, 50, 12};
        memcpy(hit.raw + 0x50, at_hit, 12);
        const double shift[3] = {1, 0, 0}, gun[3] = {1030, 50, 13};
        HeardContact(hit, shift), HeardShot(gun, shift);
        const BYTE* const shot = Rd<const BYTE*>(NtStimuli(), kSounds.at + 0x10);
        const bool heard = NtHis() == 3 && NtNear(shot, 0x28, 1031, 50, 13) && NtNear(NtAt<const BYTE*>(shot, kSounds.next), 0x28, 1041, 50, 12);
        hit.kind = kStep, g_noticed.noise_at[1] = 0, HeardContact(hit, shift);
        Check(heard && NtHis() == 3, "noticed: his shots and what he hits are heard where they are; his steps are in the lasting mark");
        hit.kind = kOneTime, g_noticed.his.tells = 1, g_noticed.noise_at[0] = g_noticed.noise_at[1] = 0, HeardContact(hit, shift), HeardShot(gun, shift);
        Check(NtHis() == 3, "noticed: when his PC tells his noises itself, his empty cases and contacts make no second one");
        const NoiseTold bang = {1, 2, {1031, 50, 13}, 1};
        g_noticed.his.heard[0] = bang, NoticedStep(true), g_noticed.his.heard[0].count = 2, NoticedStep(true);
        const bool rang = NtHis() == 4;
        g_pair.wire.pair.role = PairRole::Join, g_noticed.his.heard[0].count = 3, g_noticed.noise_at[0] = 0, NoticedStep(true);
        const bool not_there = NtHis() == 3;
        g_noticed.opened = true;
        const bool his_hits = !HisHitsAs();
        g_pair.wire.pair.role = PairRole::Host;
        const bool alarms = HisHitsAs() == kHisSam;
        g_noticed.hook_dead = 1;
        const bool no_aim = !HisHitsAs();
        g_noticed.hook_dead = 0, g_noticed.dead = 1;
        Check(rang && not_there, "noticed: what his PC tells is heard with the next step, but only on the PC that decides for the enemies");
        Check(his_hits && alarms && no_aim && !HisHitsAs(), "noticed: his hits are remembered as his only where enemies can also aim at him");
        set(), NoticedStep(true);
        NtP(g_nt.part, 0x148, reinterpret_cast<const void*>(0x10));
        NoticedStep(true);
        Check(g_noticed.dead && marks() == 0 && !g_noticed.sight, "noticed: a fault switches only this part off, and his marks are taken out all the same");
        g_noticed = kept_n;
        g_two_pcs = two, g_pair.open = open, g_pair.seen = seen, g_pair.wire.pair.role = role, g_leave.phase = phase, g_echo.sam_entity = decltype(g_echo.sam_entity)(sam), g_echo.sam_model = model;
        g_body.entity = entity, g_body.suit = suit, g_body.boots_in = boots, g_body.leaving = leaving, g_echo.s.bits0 = bits, g_body.weak = weak;
        memcpy(g_body.spot, spot, 24);
        PutBack(img + kFindComponent, find, 14);
        g_echo.off = false;
    }
    {
        static char text[2000], before[2000];
        const auto was = g_log_now;
        g_log_now = [](const char* f, ...) { memcpy(before, text, sizeof(text)); va_list a; va_start(a, f), _vsnprintf_s(text, sizeof(text), _TRUNCATE, f, a), va_end(a); };
        static BYTE one_only[0x30], kinds[2] = {5, 1};
        const int two_kinds = 2;
        memcpy(one_only, &two_kinds, 4), NtP(one_only, 8, kinds), SetGlobal(kOnlyOne, one_only);
        LogNoticed();
        const bool yes = strstr(text, "one memory for both of us: YES") && strlen(text) < 900 && strstr(before, "noticed, more: his noises") && strlen(before) < 900;
        kinds[1] = 2, LogNoticed();
        const bool no = strstr(text, "one memory for both of us: no") != nullptr;
        g_log_now = was;
        Check(yes && no, "noticed: the log says in one line what was made, and whether the enemy can remember both of us");
    }
    PutBack(img + 0x1618C0, tell, 14);
    for (int i = 0; i < 7; ++i) { void* p; memcpy(&p, kept_locks[i], 8), SetGlobal(locks[i].at, p); }
    for (int i = 0; i < 6; ++i) { void* p; memcpy(&p, kept[i], 8), SetGlobal(globals[i], p); }
}
