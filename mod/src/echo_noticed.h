#pragma once

namespace ds2coop {

constexpr uint32_t kMakeSight = 0x4F0800, kTakeMark = 0x4F0ED0, kAiOf = 0x2455D0, kSetSide = 0x12F7C0;
constexpr uint32_t kAimPlace = 0x18BCBF0, kAimSpeed = 0x18BCEC0, kAimWho = 0x18BD0E0;
constexpr uint32_t kLockIn = 0x2C173E8, kLockOut = 0x2C173F0;
constexpr uint32_t kSoundTable = 0x316A018, kSightTable = 0x3169FF0;
constexpr uint32_t kOnlyOne = 0x623F588;
constexpr uint64_t kHisSam = 0x0000000000D52C01;
constexpr int kMostMarks = 0x200;
constexpr uint32_t kNoiseOfType = 0xAC6C90;
constexpr uint32_t kNoiseTypes = 0x623EFF0;
constexpr BYTE kGunShot = 2, kRicochet = 3;
constexpr uint32_t kNewMemory = 0x1BE2F10;
constexpr uint32_t kSameMemory = 0x1BE2310;
constexpr uint32_t kMemoriesOf = 0x1BE3190;
constexpr float kStillSees = 1.0f;
constexpr double kNearerBy = 0.8;

struct NoiseTold {
    uint32_t count;
    uint32_t type;
    float at[3], loud;
};
struct NoticedSent {
    float seen, focus, size, loud;
    BYTE sight, sound;
    BYTE tells, spare;
    NoiseTold heard[2];
    int known;
};
struct Noticed {
    NoticedSent mine = {}, his = {};
    volatile LONG dead = 0, drop_dead = 0, hook_dead = 0, refused = 0;
    bool on = false, opened = false;
    BYTE *stimuli = nullptr, *sight = nullptr, *sound = nullptr;
    BYTE* volatile ai = nullptr;
    double last[3] = {};
    bool was = false;
    LONG64 moved = 0, noise_at[2] = {};
    Detour place, speed, who;
    int made = 0, taken = 0, lost = 0, full = 0, no_side = 0, no_kind = 0, sided = 0, noises[2] = {}, quiet[2] = {}, no_noise = 0;
    volatile LONG aimed = 0, aimed_last = 0;
    Detour noise, memory;
    bool noise_on = false, memory_on = false;
    SRWLOCK noise_lock = SRWLOCK_INIT;
    NoiseTold own[2] = {};
    BYTE* own_mark[2] = {};
    uint32_t loud_of[2] = {};
    float loud[2] = {};
    volatile LONG noise_dead = 0, memory_dead = 0;
    uint32_t heard_count[2] = {};
    bool heard_known = false;
    int no_list = 0, no_type = 0, no_sort = 0, lasts = 0;
    volatile LONG he_nearer = 0, sam_nearer = 0;
};
inline Noticed g_noticed;

struct NoticedIn {
    bool here;
    BYTE *him, *sam;
    const BYTE* part;
    double at[3];
    LONG64 now;
};

constexpr Field kNoticedSent[] = {{0, static_cast<int>(offsetof(NoticedSent, known)), false}};
inline bool GoodNoticed(const NoticedSent& s) {
    for (float v : {s.seen, s.focus, s.size, s.loud})
        if (!(v >= 0 && v <= 100)) return false;
    for (const NoiseTold& h : s.heard) {
        if (!(h.type < 32 && h.loud >= 0 && h.loud <= 100)) return false;
        for (float v : h.at)
            if (!(fabsf(v) <= 1e5f)) return false;
    }
    return s.sight < 2 && s.sound < 2 && s.tells < 2;
}
inline void SetNoticedTableAt(Tables* all, NoticedSent* row, Noticed* with) {
    if (!row || all->tables < 19 || all->tables > 20) return;
    if (all->tables == 19) {
        static BYTE nobody[8];
        Table& e = all->table[19];
        e.first = nobody, e.stride = 8, e.slots = 1, e.fields = 0;
        e.live = [](const Table&, const BYTE*, int, uint64_t* key) { return *key = 0, false; };
        e.begin = e.end = NothingToDo, e.good = [](const Table&, const BYTE*) { return false; }, e.ready = [](const Table&, BYTE*, uint64_t) {};
    }
    Table& t = all->table[20];
    all->tables = 21;
    t.first = reinterpret_cast<BYTE*>(row), t.stride = sizeof(NoticedSent), t.slots = 1, t.field = kNoticedSent, t.fields = 1, t.with = with;
    t.live = [](const Table&, const BYTE* e, int, uint64_t* key) { return *key = 1, As<NoticedSent>(e).known == 2; };
    t.begin = [](const Table&, BYTE* e) { As<NoticedSent>(e).known = 1; };
    t.good = [](const Table& tb, const BYTE* e) {
        const bool good = GoodNoticed(As<NoticedSent>(e));
        if (!good && tb.with) InterlockedIncrement(&static_cast<Noticed*>(tb.with)->refused);
        return good;
    };
    t.ready = [](const Table&, BYTE* e, uint64_t) { As<NoticedSent>(e).known = 2; };
    t.end = [](const Table&, BYTE* e) { As<NoticedSent>(e) = {}; };
}
inline void SetNoticedTable(Tables* all, const TableSet& in) {
    SetNoticedTableAt(all, in.shells == g_shots.his ? &g_noticed.his : g_net.mine.shells && in.shells == g_net.mine.shells ? &g_noticed.mine : nullptr, &g_noticed);
}

inline float Rounded(float v) { return v >= 0 && v <= 100 ? floorf(v * 32 + 0.5f) / 32 : 0; }
inline void TellMine(NoticedSent* row, const BYTE* part) {
    const BYTE *const sight = part ? Rd<const BYTE*>(part, 0x148) : nullptr, *const sound = part ? Rd<const BYTE*>(part, 0x180) : nullptr;
    NoticedSent s = {};
    if (sight) s.sight = 1, s.focus = Rounded(Rd<float>(sight, 0xB0)), s.seen = Rounded(Rd<float>(sight, 0xB4)), s.size = Rounded(Rd<float>(sight, 0xB8));
    if (sound) s.sound = 1, s.loud = Rounded(Rd<float>(sound, 0xA0));
    s.known = part ? 2 : 0;
    *row = s;
}

inline void NoteNoise(Noticed& n, uint32_t type, const double* at, uint64_t who, uint64_t me, BYTE* mark) {
    if (!mark || who != me || type >= 32) return;
    const int k = type == kRicochet;
    NoiseTold h = {0, type, {static_cast<float>(at[0]), static_cast<float>(at[1]), static_cast<float>(at[2])}, 1};
    AcquireSRWLockExclusive(&n.noise_lock);
    h.count = n.own[k].count + 1, n.own[k] = h, n.own_mark[k] = mark;
    ReleaseSRWLockExclusive(&n.noise_lock);
}
inline BYTE* NoiseHook(uint32_t type, const double* at, const uint64_t* who) {
    Noticed& n = g_noticed;
    BYTE* const mark = reinterpret_cast<BYTE* (*)(uint32_t, const double*, const uint64_t*)>(n.noise.call_original)(type, at, who);
    if (n.noise_dead || !g_two_pcs || !g_echo.sam_model) return mark;
    __try {
        if (const BYTE* const sam = static_cast<const BYTE*>(g_echo.sam_entity)) NoteNoise(n, type & 0xFF, at, *who, Rd<uint64_t>(sam, 0x320), mark);
    } __except (FeatureFault(GetExceptionInformation(), &n.noise_dead, "my noises are told")) {
    }
    return mark;
}
inline void TellNoises(Noticed& n, NoticedSent* row) {
    const BYTE* mark[2];
    AcquireSRWLockExclusive(&n.noise_lock);
    for (int k = 0; k < 2; ++k) row->heard[k] = n.own[k], mark[k] = n.own_mark[k];
    ReleaseSRWLockExclusive(&n.noise_lock);
    for (int k = 0; k < 2; ++k) {
        if (row->heard[k].count == n.loud_of[k] || !mark[k]) { row->heard[k].loud = row->heard[k].count ? n.loud[k] : 0; continue; }
        const float loud = Rd<float>(mark[k], 0xA0);
        n.loud_of[k] = row->heard[k].count, n.loud[k] = row->heard[k].loud = loud >= 0 && loud <= 100 ? loud : 1;
    }
    row->tells = n.noise_on && !n.noise_dead;
}

inline void GameLock(void* lock, bool in) { reinterpret_cast<void (*)(void*)>(Rd<void*>(g_echo.base, in ? kLockIn : kLockOut))(lock); }
struct GameMarks { uint32_t at, next, before; };
constexpr GameMarks kSights = {0, 0xD0, 0xC8}, kSounds = {0x1B020, 0xB0, 0xA8};
inline bool StillHis(BYTE* stimuli, const GameMarks& l, const BYTE* mark, const BYTE* ai) {
    if (!mark) return false;
    bool found = false;
    GameLock(stimuli + l.at, true);
    const BYTE* m = Rd<const BYTE*>(stimuli, l.at + 0x10);
    for (int i = 0; m && i < kMostMarks && !found; ++i, m = Rd<const BYTE*>(m, l.next)) found = m == mark;
    found = found && Rd<const BYTE*>(mark, 0x20) == ai && Rd<uint64_t>(mark, 0x98) == kHisSam;
    GameLock(stimuli + l.at, false);
    return found;
}
inline void ToTheEnd(BYTE* stimuli, const GameMarks& l, BYTE* mark) {
    GameLock(stimuli + l.at, true);
    BYTE *const next = Rd<BYTE*>(mark, l.next), *const before = Rd<BYTE*>(mark, l.before), *end = next;
    for (int i = 0; end && i < kMostMarks && Rd<BYTE*>(end, l.next); ++i) end = Rd<BYTE*>(end, l.next);
    if (end && !Rd<BYTE*>(end, l.next)) {
        memcpy(before ? before + l.next : stimuli + l.at + 0x10, &next, 8), memcpy(next + l.before, &before, 8);
        BYTE* const none = nullptr;
        memcpy(end + l.next, &mark, 8), memcpy(mark + l.before, &end, 8), memcpy(mark + l.next, &none, 8);
    }
    GameLock(stimuli + l.at, false);
}
inline void TakeOut(Noticed& n, const GameMarks& l, BYTE** mark) {
    if (!*mark) return;
    if (StillHis(n.stimuli, l, *mark, n.ai)) Call<void>(kTakeMark, n.stimuli, *mark), ++n.taken;
    else ++n.lost;
    *mark = nullptr;
}
inline void DropMarks(Noticed& n) {
    BYTE* const world = Global(kStimuli);
    if (world && world + 0xB8 == n.stimuli) TakeOut(n, kSights, &n.sight), TakeOut(n, kSounds, &n.sound);
    n.sight = n.sound = nullptr, n.stimuli = nullptr, n.ai = nullptr, n.moved = 0;
}
inline BYTE* KeepMark(Noticed& n, const GameMarks& l, BYTE** mark, bool want, const BYTE* sams, uint32_t table, const double* at) {
    if (*mark && !StillHis(n.stimuli, l, *mark, n.ai)) *mark = nullptr, ++n.lost;
    const BYTE* const sort = sams ? Rd<const BYTE*>(sams, 8) : nullptr;
    if (*mark && (!want || (sort && sort != Rd<const BYTE*>(*mark, 8)))) TakeOut(n, l, mark);
    if (!want || *mark) return *mark;
    if (!sort || Rd<const BYTE*>(sort, 0) != g_echo.base + table || Rd<float>(sort, 0x28) != -1) return ++n.no_kind, nullptr;
    alignas(16) const float still[4] = {};
    BYTE *const owner = n.ai, *const source = nullptr;
    BYTE* const made = l.at ? Call<BYTE*>(kNoise, n.stimuli, source, sort, at, owner) : Call<BYTE*>(kMakeSight, n.stimuli, source, sort, at, static_cast<const float*>(still), owner);
    if (!made) return ++n.full, nullptr;
    memcpy(made + 0x98, &kHisSam, 8);
    if (!l.at) ToTheEnd(n.stimuli, l, made);
    ++n.made;
    return *mark = made;
}
inline void NoticedStep(Noticed& n, const NoticedIn& in) {
    BYTE* const world = Global(kStimuli);
    if (!in.here || !world || !in.him || !in.part) return DropMarks(n);
    if (n.stimuli && n.stimuli != world + 0xB8) DropMarks(n);
    void* const side = Rd<void*>(in.sam, 0x198);
    if (!side) return ++n.no_side, DropMarks(n);
    BYTE* const ai = Call<BYTE*>(kAiOf, in.him);
    if (n.ai && n.ai != ai) DropMarks(n);
    if (!ai) return;
    if (Rd<void*>(in.him, 0x198) != side) Call<void>(kSetSide, in.him, side), ++n.sided;
    n.stimuli = world + 0xB8, n.ai = ai;
    const bool known = n.his.known == 2;
    const BYTE *const sams = Rd<const BYTE*>(in.part, 0x148), *const sams_sound = Rd<const BYTE*>(in.part, 0x180);
    double eye[3] = {in.at[0], in.at[1], in.at[2]};
    const double high = sams ? Rd<double>(sams, 0x38) - Rd<double>(in.sam, 0xF8) : 0;
    eye[2] += high > 0 && high < 2.5 ? high : 0;
    const double dt = n.moved && in.now > n.moved ? static_cast<double>(in.now - n.moved) / static_cast<double>(g_echo.freq) : 0;
    float speed[3] = {};
    for (int i = 0; i < 3 && dt > 0 && dt < 0.5; ++i) speed[i] = static_cast<float>((in.at[i] - n.last[i]) / dt);
    if (!(speed[0] * speed[0] + speed[1] * speed[1] + speed[2] * speed[2] < 60 * 60)) speed[0] = speed[1] = speed[2] = 0;
    memcpy(n.last, in.at, 24), n.was = true, n.moved = in.now;
    if (BYTE* const m = KeepMark(n, kSights, &n.sight, known && n.his.sight, sams, kSightTable, eye)) {
        memcpy(m + 0x28, eye, 24), memcpy(m + 0xA4, speed, 12);
        memcpy(m + 0xB0, &n.his.focus, 4), memcpy(m + 0xB4, &n.his.seen, 4), memcpy(m + 0xB8, &n.his.size, 4);
        if (sams) memcpy(m + 0xBC, sams + 0xBC, 4);
    }
    if (BYTE* const m = KeepMark(n, kSounds, &n.sound, known && n.his.sound, sams_sound, kSoundTable, in.at)) memcpy(m + 0x28, in.at, 24), memcpy(m + 0xA0, &n.his.loud, 4);
}
inline const BYTE* SortOfNoise(Noticed& n, BYTE type) {
    const BYTE *const list = Global(kNoiseTypes), *const first = list ? Rd<const BYTE*>(list, 0x28) : nullptr;
    const int count = first ? Rd<int>(list, 0x20) : 0;
    if (count <= 0 || count > 256) return ++n.no_list, nullptr;
    for (int i = 0; i < count; ++i) {
        const BYTE* const e = first + static_cast<size_t>(i) * 0x10;
        if (e[0] != type) continue;
        const BYTE* const sort = Rd<const BYTE*>(e, 8);
        if (!sort || Rd<const BYTE*>(sort, 0) != g_echo.base + kSoundTable) return ++n.no_sort, nullptr;
        const float ends = Rd<float>(sort, 0x28);
        return ends > 0 && ends <= 10 ? sort : (++n.lasts, nullptr);
    }
    return ++n.no_type, nullptr;
}
inline void HisNoise(Noticed& n, int kind, BYTE type, float loud, const double* at, LONG64 now) {
    const BYTE* const world = Global(kStimuli);
    if (!n.ai || !world || n.stimuli != world + 0xB8) return;
    if (n.noise_at[kind] && now - n.noise_at[kind] < g_echo.freq / 5) return void(++n.quiet[kind]);
    if (!SortOfNoise(n, type)) return void(++n.no_noise);
    BYTE* const made = Call<BYTE*>(kNoiseOfType, static_cast<uint32_t>(type), at, &kHisSam);
    if (!made) return void(++n.full);
    memcpy(made + 0xA0, &loud, 4);
    n.noise_at[kind] = now, ++n.noises[kind];
}
inline void HisNoise(Noticed& n, int kind, const double* at, LONG64 now) { HisNoise(n, kind, kind ? kRicochet : kGunShot, kind ? 0.5f : 1.0f, at, now); }
inline void HearNoises(Noticed& n, LONG64 now) {
    if (n.his.known != 2 || !n.his.tells) return void(n.heard_known = false);
    for (int k = 0; k < 2; ++k) {
        const NoiseTold& h = n.his.heard[k];
        const bool rang = n.heard_known && h.count != n.heard_count[k];
        n.heard_count[k] = h.count;
        const double at[3] = {h.at[0], h.at[1], h.at[2]};
        if (rang) HisNoise(n, k, static_cast<BYTE>(h.type), h.loud, at, now);
    }
    n.heard_known = true;
}
inline void HisNoise(int kind, const double* at) {
    if (g_noticed.on && g_noticed.ai && !g_noticed.his.tells) Guarded(&g_noticed.dead, "enemies notice him", [&] { HisNoise(g_noticed, kind, at, Clock()); });
}
inline void HeardShot(const double* at, const double* shift) {
    const double here[3] = {at[0] + shift[0], at[1] + shift[1], at[2] + shift[2]};
    HisNoise(0, here);
}
inline void HeardContact(const Step& s, const double* shift) {
    if (s.kind != kOneTime) return;
    const float* const p = reinterpret_cast<const float*>(s.raw + 0x50);
    const double here[3] = {p[0] + shift[0], p[1] + shift[1], p[2] + shift[2]};
    HisNoise(1, here);
}
inline void DropNoticed() {
    if (!g_noticed.ai) return;
    Guarded(&g_noticed.drop_dead, "enemies forget him", [] { DropMarks(g_noticed); });
    g_noticed.sight = g_noticed.sound = nullptr, g_noticed.ai = nullptr;
}
inline void NoticedStep(bool world) {
    Noticed& n = g_noticed;
    if (!n.on || !g_two_pcs) return;
    BYTE* const sam = static_cast<BYTE*>(g_echo.sam_entity);
    const bool calm = world && g_echo.sam_model && sam && !(g_echo.s.bits0 & kLeaveBits);
    Guarded(&n.dead, "enemies notice him", [&] {
        const BYTE* const part = calm ? static_cast<const BYTE*>(FindComponent(sam, kTypeHumanoidPart)) : nullptr;
        TellMine(&n.mine, part), TellNoises(n, &n.mine);
        NoticedIn in = {};
        in.here = calm && OwnsPeople() && g_pair.seen == LineState::Open && g_leave.phase == LeavePhase::Idle && g_body.entity && !g_body.leaving && g_body.suit && g_body.boots_in == 0 && BodyAlive();
        in.him = g_body.entity, in.sam = sam, in.part = part, in.now = Clock();
        memcpy(in.at, g_body.spot, 24);
        NoticedStep(n, in), HearNoises(n, in.now);
    });
    if (n.dead) DropNoticed();
}

inline const BYTE* AimAtHim(const BYTE* target, BYTE* own, bool place_too) {
    Noticed& n = g_noticed;
    __try {
        if (n.hook_dead || !target || Rd<uint64_t>(target, 0x20) != kHisSam || Rd<void*>(target, 0)) return target;
        BYTE* const ai = n.ai;
        if (!ai && (!place_too || !n.was)) return target;
        memcpy(own, target, 0x60);
        const int64_t none = -1;
        memcpy(own + 0x20, &none, 8);
        if (ai) memcpy(own, &ai, 8);
        else memset(own + 0x28, 0, 8), memcpy(own + 8, n.last, 24);
        InterlockedIncrement(ai ? &n.aimed : &n.aimed_last);
        return own;
    } __except (FeatureFault(GetExceptionInformation(), &n.hook_dead, "enemies aim at him")) {
        return target;
    }
}
inline uint64_t AimPlaceHook(const BYTE* target, void* out) {
    alignas(16) BYTE own[0x60];
    return reinterpret_cast<uint64_t (*)(const BYTE*, void*)>(g_noticed.place.call_original)(AimAtHim(target, own, true), out);
}
inline uint64_t AimSpeedHook(const BYTE* target, void* out) {
    alignas(16) BYTE own[0x60];
    return reinterpret_cast<uint64_t (*)(const BYTE*, void*)>(g_noticed.speed.call_original)(AimAtHim(target, own, true), out);
}
inline BYTE* AimWhoHook(const BYTE* target) {
    alignas(16) BYTE own[0x60];
    return reinterpret_cast<BYTE* (*)(const BYTE*)>(g_noticed.who.call_original)(AimAtHim(target, own, false));
}

inline bool PlaceOfHolder(const BYTE* store, double* at) {
    const BYTE* const agent = Rd<const BYTE*>(store - 0x260, 0x28);
    BYTE* const ai = agent ? Rd<BYTE*>(agent, 0xE10) : nullptr;
    if (!ai) return false;
    alignas(32) double room[12] = {};
    const double* const p = reinterpret_cast<const double* (*)(BYTE*, double*, int)>(Rd<void*>(Rd<const BYTE*>(ai, 0), 0xE8))(ai, room, 0);
    if (!p) return false;
    memcpy(at, p, 24);
    return true;
}
inline double MemoryFar2(const BYTE* memory, const double* from) {
    double d = 0;
    for (int i = 0; i < 3; ++i) d += (Rd<double>(memory, 0x28 + static_cast<size_t>(i) * 8) - from[i]) * (Rd<double>(memory, 0x28 + static_cast<size_t>(i) * 8) - from[i]);
    return d;
}
inline BYTE* KeepsOther(Noticed& n, BYTE* store, const BYTE* fresh) {
    if (Rd<int>(fresh, 0x20) != 1) return nullptr;
    const uint64_t who = Rd<uint64_t>(fresh, 0xB8);
    if (who >> 56 || !n.was) return nullptr;
    const BYTE* const list = Call<const BYTE*>(kMemoriesOf, store, 1);
    BYTE* const first = list ? Rd<BYTE*>(list, 8) : nullptr;
    for (int i = 0, count = first ? Rd<int>(list, 0) : 0; i < count && i < 64; ++i) {
        BYTE* const old = first + static_cast<size_t>(i) * 0xD0;
        if (!Call<bool>(kSameMemory, old, fresh)) continue;
        const uint64_t whose = Rd<uint64_t>(old, 0xB8);
        double me[3];
        if (whose >> 56 || (who == kHisSam) == (whose == kHisSam) || !(Rd<float>(old, 0x88) < kStillSees) || !PlaceOfHolder(store, me)) return nullptr;
        if (MemoryFar2(fresh, me) < MemoryFar2(old, me) * kNearerBy * kNearerBy) return nullptr;
        InterlockedIncrement(whose == kHisSam ? &n.he_nearer : &n.sam_nearer);
        return old;
    }
    return nullptr;
}
inline BYTE* MemoryHook(BYTE* store, BYTE* fresh) {
    Noticed& n = g_noticed;
    BYTE* old = nullptr;
    if (!n.memory_dead) __try {
            old = KeepsOther(n, store, fresh);
        } __except (FeatureFault(GetExceptionInformation(), &n.memory_dead, "enemies go for the nearer Sam")) {
            old = nullptr;
        }
    return old ? old : reinterpret_cast<BYTE* (*)(BYTE*, BYTE*)>(n.memory.call_original)(store, fresh);
}
inline uint64_t HisHitsAs() {
    const Noticed& n = g_noticed;
    return n.on && n.opened && !n.dead && !n.hook_dead && OwnsPeople() && (n.ai || n.was) ? kHisSam : 0;
}

inline void PrepareNoticed(NearPage& page) {
    static const struct { uint32_t at; BYTE n, bytes[16]; } known[] = {
        {kMakeSight, 15, {0x48, 0x89, 0x5C, 0x24, 0x10, 0x48, 0x89, 0x6C, 0x24, 0x18, 0x57, 0x41, 0x56, 0x41, 0x57}},
        {kNoise, 15, {0x48, 0x89, 0x5C, 0x24, 0x08, 0x48, 0x89, 0x6C, 0x24, 0x10, 0x48, 0x89, 0x74, 0x24, 0x18}},
        {kTakeMark, 14, {0x48, 0x89, 0x5C, 0x24, 0x08, 0x57, 0x48, 0x83, 0xEC, 0x20, 0x48, 0x8B, 0xD9, 0x48}},
        {kAiOf, 16, {0x48, 0x89, 0x5C, 0x24, 0x08, 0x57, 0x48, 0x83, 0xEC, 0x20, 0x48, 0x8D, 0x99, 0xA8, 0x02, 0x00}},
        {kSetSide, 13, {0x40, 0x53, 0x48, 0x83, 0xEC, 0x40, 0x48, 0x8B, 0x81, 0x98, 0x01, 0x00, 0x00}},
        {0x4F087B, 7, {0x48, 0x89, 0x83, 0xD0, 0x00, 0x00, 0x00}},
        {0x4EF8EC, 7, {0x48, 0x8B, 0x80, 0xB0, 0x00, 0x00, 0x00}},
        {0x7F147C, 7, {0x4C, 0x89, 0xB0, 0x98, 0x00, 0x00, 0x00}},
        {0x7F17D0, 7, {0x4C, 0x89, 0xB0, 0x98, 0x00, 0x00, 0x00}},
        {0x7F14DB, 5, {0xC5, 0xF8, 0x11, 0x43, 0x28}},
        {0x7F15A9, 12, {0x8B, 0x86, 0x34, 0x01, 0x00, 0x00, 0x89, 0x81, 0xB4, 0x00, 0x00, 0x00}},
        {0x7F17FB, 6, {0x89, 0x82, 0xA0, 0x00, 0x00, 0x00}},
        {0x1CBBB17, 3, {0x33, 0xD2, 0xE8}},
        {kAimPlace, 15, {0x48, 0x89, 0x5C, 0x24, 0x08, 0x48, 0x89, 0x74, 0x24, 0x10, 0x57, 0x48, 0x83, 0xEC, 0x60}},
        {kAimSpeed, 13, {0x48, 0x89, 0x5C, 0x24, 0x18, 0x56, 0x48, 0x83, 0xEC, 0x30, 0x48, 0x8B, 0xD9}},
        {kAimWho, 15, {0x40, 0x53, 0x48, 0x83, 0xEC, 0x20, 0x48, 0x8B, 0x01, 0x48, 0x8B, 0xD9, 0x48, 0x85, 0xC0}},
        {0x18BCC60, 5, {0x48, 0x83, 0x7B, 0x20, 0xFF}},
    };
    Noticed& n = g_noticed;
    bool same = true;
    for (const auto& k : known) same = same && !memcmp(g_echo.base + k.at, k.bytes, k.n);
    n.on = same && n.place.Prepare(page, g_echo.base + kAimPlace, reinterpret_cast<const void*>(&AimPlaceHook), 5) &&
           n.speed.Prepare(page, g_echo.base + kAimSpeed, reinterpret_cast<const void*>(&AimSpeedHook), 5) &&
           n.who.Prepare(page, g_echo.base + kAimWho, reinterpret_cast<const void*>(&AimWhoHook), 6);
    static const struct { uint32_t at; BYTE n, bytes[16]; bool noise; } more[] = {
        {kNoiseOfType, 13, {0x40, 0x55, 0x41, 0x56, 0x41, 0x57, 0x48, 0x83, 0xEC, 0x30, 0x4C, 0x8B, 0x0D}, true},
        {0xAC6CAC, 8, {0x49, 0x8B, 0x41, 0x28, 0x4D, 0x63, 0x49, 0x20}, true},
        {0xAC6CD9, 4, {0x48, 0x8B, 0x68, 0x08}, true},
        {kNewMemory, 16, {0x48, 0x8B, 0xC4, 0x48, 0x89, 0x58, 0x18, 0x55, 0x56, 0x57, 0x48, 0x83, 0xEC, 0x60, 0x8B, 0x5A}, false},
        {kSameMemory, 16, {0x48, 0x89, 0x5C, 0x24, 0x10, 0x48, 0x89, 0x74, 0x24, 0x18, 0x57, 0x48, 0x83, 0xEC, 0x20, 0x45}, false},
        {kMemoriesOf, 16, {0x48, 0x89, 0x5C, 0x24, 0x18, 0x48, 0x89, 0x74, 0x24, 0x20, 0x89, 0x54, 0x24, 0x10, 0x57, 0x48}, false},
        {0x18C5B12, 7, {0x49, 0x8D, 0x8F, 0x60, 0x02, 0x00, 0x00}, false},
        {0x18C62FA, 7, {0x48, 0x8D, 0x8E, 0x60, 0x02, 0x00, 0x00}, false},
        {0x18C9546, 7, {0x48, 0x8D, 0x8B, 0x60, 0x02, 0x00, 0x00}, false},
        {0x18C6259, 4, {0x48, 0x8B, 0x46, 0x28}, false},
        {0x18C62D4, 7, {0x48, 0x8B, 0x80, 0x10, 0x0E, 0x00, 0x00}, false},
        {0x1BE26A5, 6, {0xFF, 0x90, 0xE8, 0x00, 0x00, 0x00}, false},
        {0x1BE2669, 7, {0x48, 0x89, 0x91, 0xB8, 0x00, 0x00, 0x00}, false},
        {0x1BE290E, 8, {0xC5, 0xCA, 0x58, 0x81, 0x88, 0x00, 0x00, 0x00}, false},
    };
    bool noise = n.on, memory = n.on;
    for (const auto& k : more)
        if (memcmp(g_echo.base + k.at, k.bytes, k.n)) (k.noise ? noise : memory) = false;
    n.noise_on = noise && n.noise.Prepare(page, g_echo.base + kNoiseOfType, reinterpret_cast<const void*>(&NoiseHook), 6);
    n.memory_on = memory && n.memory.Prepare(page, g_echo.base + kNewMemory, reinterpret_cast<const void*>(&MemoryHook), 7);
}
inline void CloseNoticed() {
    if (g_noticed.opened) g_noticed.memory.Disable(), g_noticed.noise.Disable(), g_noticed.who.Disable(), g_noticed.speed.Disable(), g_noticed.place.Disable(), g_noticed.opened = false;
}
inline void OpenNoticed() {
    Noticed& n = g_noticed;
    if (!n.on) return;
    n.opened = true;
    if (!(n.place.Enable() && n.speed.Enable() && n.who.Enable())) return CloseNoticed(), void(n.on = n.noise_on = n.memory_on = false);
    n.noise_on = n.noise_on && n.noise.Enable(), n.memory_on = n.memory_on && n.memory.Enable();
}
inline bool SamHides() {
    BYTE* const players = Global(0x3093DF8);
    const uint64_t me = 0;
    const BYTE* const p = players ? reinterpret_cast<const BYTE* (*)(BYTE*, const uint64_t*)>(Rd<void*>(Rd<const BYTE*>(players, 0), 0))(players, &me) : nullptr;
    return p && ((Rd<uint32_t>(p, 0xC0) & 0x1000000) || ((Rd<uint32_t>(p, 0xB8) & 0x800) && !(p[0xBC] & 4) && !(Rd<uint32_t>(p, 0xC0) & 0x100000)));
}
inline void LogHeard() {
    const Noticed& n = g_noticed;
    double nearest = -1;
    int hides = -1;
    __try {
        for (const Person& p : g_people.mine) {
            if (p.state != 2 || !(p.kind >> 8) || !n.ai) continue;
            const double d = sqrt(PersonFar2(p.at, n.last));
            if (nearest < 0 || d < nearest) nearest = d;
        }
        if (n.ai) hides = SamHides();
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        hides = -1;
    }
    g_log_now("noticed, more: his noises told by his PC %s%s (shots %u, hits %u), mine told %u and %u | no noise because no list %d, no such type %d, wrong sort %d, lasts too long %d | "
              "an enemy who saw both%s: he was nearer %ld, I was nearer %ld | the nearest MULE, bandit or porter %.0f m from him | my Sam's state hides us both: %s",
              n.his.tells ? "yes" : "no", n.noise_dead ? " (MINE OFF AFTER A FAULT)" : n.noise_on ? "" : " (mine off)", n.his.heard[0].count, n.his.heard[1].count, n.own[0].count, n.own[1].count,
              n.no_list, n.no_type, n.no_sort, n.lasts, n.memory_dead ? " (OFF AFTER A FAULT)" : n.memory_on ? "" : " (OFF)", n.he_nearer, n.sam_nearer, nearest, hides < 0 ? "not known" : hides ? "YES" : "no");
}
inline void LogNoticed() {
    const Noticed& n = g_noticed;
    if (!g_log_now) return;
    LogHeard();
    const BYTE* const one = Global(kOnlyOne);
    int only = -1;
    __try {
        const int count = one ? Rd<int>(one, 0) : -1;
        const BYTE* const kinds = count > 0 && count < 256 ? Rd<const BYTE*>(one, 8) : nullptr;
        if (one) only = 0;
        for (int i = 0; kinds && i < count; ++i) only |= kinds[i] == 1;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        only = -1;
    }
    g_log_now("noticed%s%s%s: %s, he can be seen %s and heard %s now | marks made %d, taken out %d, lost %d, no room %d | his side set %d, Sam has none %d, no sort of mark %d | "
              "shots %d (too close together %d), hits %d (%d), no noise in the data %d | aimed at him %ld, at his last place %ld | his numbers: known %d, visible %.2f, loud %.2f, refused %ld | one memory for both of us: %s",
              n.on ? "" : " (OFF: the game's code differs)", n.dead ? " (OFF AFTER A FAULT)" : "", n.hook_dead ? " (AIMING OFF AFTER A FAULT)" : "", OwnsPeople() ? "this PC decides" : "the other PC decides",
              n.sight ? "yes" : "no", n.sound ? "yes" : "no", n.made, n.taken, n.lost, n.full, n.sided, n.no_side, n.no_kind, n.noises[0], n.quiet[0], n.noises[1], n.quiet[1], n.no_noise, n.aimed,
              n.aimed_last, n.his.known == 2, n.his.seen, n.his.loud, n.refused, only < 0 ? "not known" : only ? "YES" : "no");
}

}
