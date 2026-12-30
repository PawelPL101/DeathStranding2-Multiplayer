#pragma once

namespace ds2coop {

constexpr uint32_t kBuildings = 0x623EAD8;
constexpr uint32_t kBuildEnter = 0x1263280;
constexpr uint32_t kBuildRead = 0x125DFE0;
constexpr uint32_t kBuildFind = 0x12699D0;
constexpr uint32_t kBuildRemove = 0x12D9C80;
constexpr uint32_t kBuildDrop = 0xAFB7E0;
constexpr int kBuildVersion = 0x134FFED;
constexpr int kBuildBytes = 0x190, kBuilds = 512, kBuildsGone = 512, kBuildLimit = 3518;
constexpr uint32_t kFirstNumber = 0x2AF8;
constexpr int kBuildWrong = 5, kBuildAgain = 6;
constexpr double kAside = 6;
constexpr BYTE kLadder = 0xA, kAnchor = 0xB, kFenceKind = 0x15;
constexpr double kBuildStill = 0.3;
constexpr double kBuildMoved = 0.2;
constexpr double kBuildSettles = 15;
constexpr int kTellMost = 8;
constexpr int kYoung = 10, kEyes = 4;
constexpr int kNewLines = 60;
constexpr int kNewAtOnce = 4;
constexpr uint64_t kBuildKinds = 1ull << 2 | 1ull << 3 | 1ull << 4 | 1ull << 6 | 1ull << 7 | 1ull << 0xA | 1ull << 0xB | 1ull << 0xC | 1ull << 0xF | 1ull << 0x10 | kKindsMore;
constexpr uint64_t kBuildTwoEnds = 1ull << 0xB;

struct Build {
    BYTE state;
    bool stood;
    bool never = false;
    BYTE tries;
    BYTE again;
    LONG64 wrong;
    int number_here;
    LONG64 at;
    LONG64 still = 0;
    bool rest = false;
    BYTE near_was = 0;
    BYTE made_at[60] = {};
    uint32_t number;
    BYTE record[kBuildBytes];
};
struct BuildGone {
    int number; LONG64 at; int tries;
    const Build* until = nullptr; uint32_t of = 0;
};
struct Builds {
    Build mine[kBuilds] = {}, his[kBuilds] = {};
    BuildGone gone[kBuildsGone] = {};
    BYTE* found[kBuildLimit] = {};
    const BYTE* manager = nullptr;
    int given = 0, first_new = 0;
    LONG64 looked = 0;
    volatile LONG dead = 0;
    bool on = false;
    int told = 0, no_room = 0, other_kind = 0, odd = 0, ended = 0, made = 0, stood = 0, not_made = 0, removed = 0, stuck = 0, lost = 0, relevelled = 0, dressed = 0, given_up = 0, worlds = 0, mine_now = 0;
    unsigned turn = 0;
    volatile LONG refused = 0;
    LONG64 looked_new = 0, new_until = 0, made_last = 0;
    int numbers = 0, new_from = 0x7FFFFFFF, lines = 0, may_tell = 0;
    int moved = 0, not_still = 0, folded = 0, replaced = 0, blinks = 0, naps = 0, slowest_told = 0, slowest_stood = 0;
};
inline Builds g_builds;

inline bool RopeLed(const BYTE* b);
inline bool RopeBusy(const BYTE* b);
struct BuildIn {
    bool world, tells, all, plays, aside;
    LONG64 now;
};
inline bool StandingAlso(const BYTE* o);
inline int StandingPick(Builds& b, BYTE* m, int n);
inline void StandingRecord(BYTE* record);
inline bool StandingMay(Builds& b, BYTE* m, const Build& e, const BuildIn& in);
inline void StandingLeft(int number);
inline bool StandingGoes(int number);
inline bool StandingAlone();
inline void StandingWaits(Builds& b, BYTE* m, LONG64 now);
inline void StandingStep(const SkyIn& line, const BuildIn& in);
inline void LogStanding();
inline bool OwnerMay(const Builds& b, const Build& e, const BuildIn& in);
inline void OwnerIn(const Build& e, BYTE* d, const BuildIn& in);

inline bool BuildKind(BYTE kind) { return kind < 64 && (kBuildKinds >> kind & 1); }
inline bool GoodBuild(const Build& b) {
    const BYTE* const r = b.record;
    double at[3];
    float turn[9], life;
    memcpy(at, r + 0x10, 24), memcpy(turn, r + 0x28, 36), memcpy(&life, r + 0x68, 4);
    if (b.number < kFirstNumber || b.number > 0x7FFFFFFF || Rd<uint32_t>(r, 0xC) != b.number || !BuildKind(r[0]) || r[1] > 9 || r[2] != 1 || Rd<uint16_t>(r, 6) < 100 || Rd<uint16_t>(r, 6) > 999) return false;
    for (double v : at)
        if (!(fabs(v) < 1e5)) return false;
    for (int i = 0; i < 9; i += 3) {
        const float d = turn[i] * turn[i] + turn[i + 1] * turn[i + 1] + turn[i + 2] * turn[i + 2];
        if (!(d > 0.98f && d < 1.02f)) return false;
    }
    if (!GoodKind(r)) return false;
    return life >= 0 && life < 1e7f;
}
inline void BuildEnds(Builds& b, Build& e) {
    if (e.number_here) {
        BuildGone* free = nullptr;
        for (BuildGone& g : b.gone)
            if (!g.number) { free = &g; break; }
        free ? (void)(*free = {e.number_here, 0, 0}) : (void)++b.stuck;
        if (!free) StandingLeft(e.number_here);
    }
    e = {};
}
inline double BuildOff(const BYTE* a, const BYTE* b) {
    double p[3], q[3], most = 0;
    float s[9], t[9];
    memcpy(p, a, 24), memcpy(q, b, 24), memcpy(s, a + 24, 36), memcpy(t, b + 24, 36);
    for (int i = 0; i < 9; i += 3) {
        const double x = s[i] - t[i], y = s[i + 1] - t[i + 1], z = s[i + 2] - t[i + 2], d = sqrt(x * x + y * y + z * z);
        most = d > most ? d : most;
    }
    const double x = p[0] - q[0], y = p[1] - q[1], z = p[2] - q[2];
    return sqrt(x * x + y * y + z * z) + 3 * most;
}
inline int BuildMs(LONG64 ticks) { return static_cast<int>(ticks * 1000 / g_echo.freq); }

constexpr Field kBuildSent[] = {{offsetof(Build, number), 4 + kBuildBytes, false}};
inline void SetBuildTableAt(Tables* all, Build* builds, Builds* with) {
    if (!builds || all->tables != 16) return;
    Table& t = all->table[16];
    all->tables = 17;
    t.first = reinterpret_cast<BYTE*>(builds), t.stride = sizeof(Build), t.slots = kBuilds, t.field = kBuildSent, t.fields = 1, t.with = with;
    t.live = [](const Table&, const BYTE* e, int, uint64_t* key) {
        const Build& x = As<Build>(e);
        return *key = static_cast<uint64_t>(x.number) | 1ull << 63, x.state == 2;
    };
    t.begin = [](const Table&, BYTE* e) { As<Build>(e).state = 1, As<Build>(e).stood = false, As<Build>(e).tries = As<Build>(e).again = 0, As<Build>(e).wrong = 0, As<Build>(e).number_here = 0, As<Build>(e).still = 0, As<Build>(e).near_was = 0; };
    t.good = [](const Table& tb, const BYTE* e) {
        const bool good = GoodBuild(As<Build>(e));
        if (!good && tb.with) InterlockedIncrement(&static_cast<Builds*>(tb.with)->refused);
        return good;
    };
    t.ready = [](const Table&, BYTE* e, uint64_t) { As<Build>(e).state = 2; };
    t.end = [](const Table& tb, BYTE* e) { tb.with ? BuildEnds(*static_cast<Builds*>(tb.with), As<Build>(e)) : (void)(As<Build>(e) = {}); };
}
inline void SetBuildTable(Tables* all, const TableSet& in) {
    SetBuildTableAt(all, in.shells == g_shots.his ? g_builds.his : g_net.mine.shells && in.shells == g_net.mine.shells ? g_builds.mine : nullptr, &g_builds);
}

inline int FindBuilt(Builds& b, BYTE* m, bool pick = true) {
    int n = 0;
    auto* lock = reinterpret_cast<SRWLOCK*>(m + 0x60);
    AcquireSRWLockShared(lock);
    __try {
        const int count = Rd<int>(m, 0x30);
        const BYTE *names = Rd<const BYTE*>(m, 0x38), *all = Rd<const BYTE*>(m, 0x48);
        for (int i = 0; names && all && i < count && i < kBuildLimit; ++i) {
            const uint64_t name = Rd<uint64_t>(names, static_cast<size_t>(i) * 8);
            BYTE* const o = Rd<BYTE*>(all, static_cast<size_t>(name >> 41 & 0x7FFF) * 8);
            if (o && Rd<uint64_t>(o, 0x68) == name && StandingAlso(o)) b.found[n++] = o;
            if (o && Rd<uint64_t>(o, 0x68) == name && o[0x30] == 1 && !o[0x3CC] && Rd<uint32_t>(o, 0x70) >= kFirstNumber) b.found[n++] = o;
        }
    } __finally {
        ReleaseSRWLockShared(lock);
    }
    if (pick) n = StandingPick(b, m, n);
    return n;
}
inline void ReadBuild(BYTE* o, BYTE* record) {
    struct { int count, room; void* list; } pictures = {};
    memset(record, 0, kBuildBytes);
    reinterpret_cast<void (*)(BYTE*, BYTE*, void*)>(Rd<void*>(Rd<BYTE*>(o, 0), 0x118))(o, record, &pictures);
    Call<void>(kBuildDrop, static_cast<void*>(&pictures));
}
inline bool BuildReady(Build& e, const BYTE* o, const BuildIn& in) {
    const BYTE* const r = e.record;
    if (r[0] == kLadder) {
        if (!e.still || BuildOff(r + 0x10, e.made_at) > 0.05) e.still = in.now, memcpy(e.made_at, r + 0x10, sizeof(e.made_at));
        return e.rest = r[0x132] != 0, e.rest || in.now - e.still >= static_cast<LONG64>(kBuildStill * g_echo.freq);
    }
    e.rest = true;
    return r[0] == kAnchor ? r[0x165] && r[0x164] : r[0] != kFenceKind && (!o[0x3B7] || FreshNow(o));
}
inline bool BuildFolds(const BYTE* o) { return o[0x28] == kLadder && (o[0x4F4] || o[0x4F5]); }
constexpr uint32_t kDressSet = 0x1283D00;
constexpr int kDressSlots = 7, kDressColour = 3;
constexpr struct { BYTE flag, bit, id; } kDress[kDressSlots] = {{5, 0x40, 0xC0}, {5, 0x20, 0xBC}, {0xB6, 4, 0xC4}, {0xB6, 8, 0xC8}, {0xB6, 0x80, 0xCC}, {0xB7, 1, 0xD0}, {0, 0, 0}};
inline bool DressOff(const BYTE* record, const BYTE* o, int slot) {
    if (!kDress[slot].bit) return false;
    const BYTE* const at = o + 0x2F8 + slot * 8;
    const bool his = (record[kDress[slot].flag] & kDress[slot].bit) != 0;
    return his != (at[0] != 0) || (his && Rd<uint32_t>(record, kDress[slot].id) != Rd<uint32_t>(at, 4));
}
inline bool DressOff(const BYTE* record, const BYTE* o) {
    for (int i = 0; i < kDressSlots; ++i)
        if (DressOff(record, o, i)) return true;
    return false;
}
inline void DressBuild(Builds& b, const Build& e, BYTE* o) {
    for (int i = 0; i < kDressSlots; ++i) {
        if (!DressOff(e.record, o, i)) continue;
        const bool on = (e.record[kDress[i].flag] & kDress[i].bit) != 0;
        const uint32_t id = Rd<uint32_t>(e.record, kDress[i].id);
        uint64_t before = 0;
        if (on && i == kDressColour) {
            Call<void>(kDressSet, o, id, i, true, &before);
        } else {
            if (on) memcpy(o + 0x2FC + i * 8, &id, 4);
            o[0x2F8 + i * 8] = on, o[0x3FA] |= static_cast<BYTE>(1 << i);
        }
        if (++b.dressed <= 40 && g_log_now) g_log_now("his building %u, kind %X: slot %d of its customization is now %s", e.number, o[0x28], i, on ? "his choice" : "empty");
    }
}
inline Build* TellBuild(Builds& b, BYTE* o, const BuildIn& in) {
    const uint32_t number = Rd<uint32_t>(o, 0x70);
    if (KindOff(o[0x28])) return ++b.other_kind, nullptr;
    if (!BuildKind(o[0x28]) || (in.aside && (kBuildTwoEnds >> o[0x28] & 1))) return ++b.other_kind, nullptr;
    Build *e = nullptr, *free = nullptr;
    for (Build& x : b.mine) {
        if (x.state && x.number == number) { e = &x; break; }
        if (!x.state && !free) free = &x;
    }
    if (BuildFolds(o)) return b.folded += e != nullptr, nullptr;
    if (!e) {
        if (!free) return ++b.no_room, nullptr;
        *(e = free) = {}, e->number = number, e->at = in.now, e->state = 1;
    }
    const bool told = e->state == 2, level = told && e->record[1] != o[0x3F5], over = told && ((FreshMarked(e->record) && !FreshNow(o)) || DressOff(e->record, o));
    if (RopeLed(o)) return e;
    if (told && !level && !over && e->rest) return e;
    if (!Rd<void*>(o, 0x38)) return e;
    Build x = *e;
    ReadBuild(o, x.record);
    KindTell(b, x.record);
    StandingRecord(x.record);
    FreshTell(x.record, o);
    if (!GoodBuild(x)) {
        if (!told) e->at = in.now;
        return ++b.odd, e;
    }
    const bool ready = BuildReady(x, o, in);
    e->rest = x.rest, e->still = x.still, memcpy(e->made_at, x.made_at, sizeof(x.made_at));
    const int waited = BuildMs(in.now - e->at);
    const bool fresh = o[0x30] == 1 && number >= static_cast<uint32_t>(b.new_from), say = fresh && g_log_now && b.lines < kNewLines;
    if (told && !level && !over) {
        const double off = BuildOff(x.record + 0x10, e->record + 0x10);
        if (!e->rest && waited > kBuildSettles * 1000) e->rest = true;
        if (e->rest && say) ++b.lines, g_log_now("my building %u, kind %X: at rest %d ms after it was first seen, %.2f m from where it was told", number, o[0x28], waited, off);
        if (!e->rest || off <= kBuildMoved) return e;
        ++b.moved;
    } else if ((!ready && waited < 1000) || (!told && b.may_tell <= 0)) {
        return e;
    } else if (!told && fresh) {
        b.not_still += !ready, b.slowest_told = waited > b.slowest_told ? waited : b.slowest_told;
        if (say) ++b.lines, g_log_now("my building %u, kind %X: told %d ms after it was first seen, %s%s", number, o[0x28], waited, ready ? "ready" : "NOT ready, but a second is over", e->rest ? "" : ", not at rest yet");
    }
    memcpy(e->record, x.record, sizeof(e->record));
    b.may_tell -= !told, g_fresh.told += !told && FreshMarked(e->record);
    return e->state = 2, ++b.told, e;
}
inline void TellBuilds(Builds& b, BYTE* m, const BuildIn& in) {
    const int n = FindBuilt(b, m);
    bool still[kBuilds] = {};
    b.other_kind = b.no_room = 0, b.may_tell = kTellMost;
    for (int i = 0; i < n; ++i) {
        BYTE* const o = b.found[i];
        if (!in.all && Rd<uint32_t>(o, 0x70) < static_cast<uint32_t>(b.first_new)) continue;
        if (const Build* const e = TellBuild(b, o, in)) still[e - b.mine] = true;
    }
    b.mine_now = 0;
    for (int i = 0; i < kBuilds; ++i) {
        if (b.mine[i].state && !still[i]) b.mine[i] = {}, ++b.ended;
        b.mine_now += b.mine[i].state == 2;
    }
}
inline void TellNew(Builds& b, BYTE* m, const BuildIn& in) {
    if (const int given = Rd<int>(m, 0xB0); given != b.numbers) {
        if (in.now >= b.new_until) b.new_from = b.numbers + static_cast<int>(kFirstNumber);
        b.numbers = given, b.new_until = in.now + g_echo.freq * 2;
    }
    bool young = in.now < b.new_until;
    for (const Build& e : b.mine) young = young || (e.state && (e.state == 1 || !e.rest) && e.number >= static_cast<uint32_t>(b.new_from));
    if (!young || StandingAlone()) return;
    const int n = FindBuilt(b, m, false), other = b.other_kind, room = b.no_room, folded = b.folded;
    int news = 0;
    b.may_tell = kNewAtOnce;
    for (int i = 0; i < n; ++i) {
        const uint32_t number = Rd<uint32_t>(b.found[i], 0x70);
        if (b.found[i][0x30] != 1 || number < static_cast<uint32_t>(b.new_from)) continue;
        bool done = false;
        for (const Build& e : b.mine) done = done || (e.state == 2 && e.rest && e.number == number);
        if (!done) b.found[news++] = b.found[i];
    }
    for (int i = 0; i < news && news <= kNewAtOnce; ++i) TellBuild(b, b.found[i], in);
    b.other_kind = other, b.no_room = room, b.folded = folded;
}
inline bool MakeBuild(Build& e, BYTE* m, const BuildIn& in) {
    alignas(16) BYTE r[kBuildBytes];
    memcpy(r, e.record, sizeof(r));
    const int number = static_cast<int>(InterlockedExchangeAdd(reinterpret_cast<volatile LONG*>(m + 0xB0), 1)) + static_cast<int>(kFirstNumber);
    const uint64_t none = ~0ull;
    int version = kBuildVersion;
    r[2] = 2, memcpy(r + 0xC, &number, 4);
    r[5] |= 0x80;
    memset(r + 0x58, 0, 16);
    memcpy(r + 0x50, &none, 8);
    memset(r + 0xA0, 0, 4);
    if (in.aside) {
        const double x = Rd<double>(r, 0x10) + kAside;
        memcpy(r + 0x10, &x, 8);
    }
    KindFix(r);
    BYTE* const d = Call<BYTE*>(kBuildRead, nullptr, static_cast<BYTE*>(r), nullptr, &version);
    if (!d) return false;
    GuardToo(number);
    d[0x94] = FreshMarked(e.record) && !e.again && FreshSoon(g_fresh, number, in.now);
    OwnerIn(e, d, in);
    memcpy(e.made_at, e.record + 0x10, sizeof(e.made_at)), e.near_was = 0;
    Call<void>(kBuildEnter, m, d);
    return e.number_here = number, e.at = in.now, true;
}
inline void BuildAgain(Builds& b, Build& e, bool there, const BuildIn& in) {
    if (in.now - e.at > g_echo.freq * 60) e.again = 0;
    if (e.again >= kBuildAgain) return void((b.given_up += e.again == kBuildAgain, e.again = kBuildAgain + 1));
    const Build was = e;
    if (there) {
        BuildEnds(b, e), e = was;
        for (BuildGone& g : b.gone)
            if (g.number == e.number_here && !g.tries) g.until = &e, g.of = e.number, ++b.replaced;
    }
    e.number_here = 0, e.stood = false, e.tries = 0, e.wrong = 0, ++e.again;
}
inline void BuildStood(Builds& b, const Build& e, const BuildIn& in) {
    const bool alone = in.now - b.made_last > g_echo.freq / 2;
    const int all = BuildMs(in.now - e.still), made = BuildMs(in.now - e.at);
    b.made_last = in.now;
    if (!alone || e.again) return;
    b.slowest_stood = all > b.slowest_stood ? all : b.slowest_stood;
    if (g_log_now && b.lines < kNewLines) ++b.lines, g_log_now("his building %u, kind %X: stands here %d ms after it was told, %d ms after the game was given it", e.number, e.record[0], all, made);
}
inline void BuildLook(Builds& b, Build& e, const BYTE* o, const BuildIn& in) {
    const BYTE is = static_cast<BYTE>((o[0x34] & 0x3F) | (Rd<void*>(o, 0x38) ? 0x80 : 0) | (Rd<void*>(o, 0x38) && o[0x34] == 3 ? 0x40 : e.near_was & 0x40));
    if (is & 0x40 && !(e.near_was & 0x40) && in.now - e.at < g_echo.freq * kYoung) BuildStood(b, e, in);
    if (e.near_was & 0x80 && !(is & 0x80)) ++b.blinks;
    if ((e.near_was & 0x3F) == 3 && (is & 0x3F) != 3) ++b.naps;
    e.near_was = is;
}
inline void PlayBuilds(Builds& b, BYTE* m, const BuildIn& in) {
    int room = 2, eyes = kEyes;
    ++b.turn;
    for (Build& e : b.his) {
        if (e.state != 2) continue;
        if (!e.number_here) {
            if (!e.still) e.still = in.now;
            if (e.tries >= 3 || !room) continue;
            if (!OwnerMay(b, e, in)) continue;
            if (!StandingMay(b, m, e, in)) continue;
            --room, ++e.tries;
            KindBegins(b, m, e);
            MakeBuild(e, m, in) ? ++b.made : ++b.not_made;
            KindEnds(b, e);
        } else if (!e.stood && Call<BYTE*>(kBuildFind, m, e.number_here)) {
            e.stood = true, ++b.stood;
        } else if (e.stood && eyes && in.now - e.at < g_echo.freq * kYoung && (static_cast<unsigned>(&e - b.his) + b.turn) % 32) {
            --eyes;
            if (const BYTE* const o = Call<BYTE*>(kBuildFind, m, e.number_here)) BuildLook(b, e, o, in);
        } else if (e.stood && (static_cast<unsigned>(&e - b.his) + b.turn) % 32 == 0) {
            const BYTE* const o = Call<BYTE*>(kBuildFind, m, e.number_here);
            if (!o && e.never) {
                e.wrong = 0;
            } else if (!o) {
                BuildAgain(b, e, false, in), b.lost += !e.number_here;
            } else if (BuildLook(b, e, o, in); o[0x3CC] || !Rd<void*>(o, 0x38)) {
                e.wrong = 0;
            } else if (BuildOff(e.made_at, e.record + 0x10) > kBuildMoved) {
                BuildAgain(b, e, true, in);
            } else if (o[0x3F5] == e.record[1]) {
                e.wrong = 0, DressBuild(b, e, const_cast<BYTE*>(o));
            } else if (!e.wrong) {
                e.wrong = in.now;
            } else if (in.now - e.wrong > g_echo.freq * kBuildWrong) {
                BuildAgain(b, e, true, in), b.relevelled += !e.number_here;
            }
        }
    }
}
inline bool BuildWaits(BuildGone& g, BYTE* m, const BuildIn& in) {
    if (!g.until) return false;
    const Build& e = *g.until;
    if (e.state == 2 && e.number == g.of && !e.never) {
        const BYTE* const o = e.number_here ? Call<BYTE*>(kBuildFind, m, e.number_here) : nullptr;
        if (!o || !Rd<void*>(o, 0x38)) return true;
        const BYTE* const old = Call<BYTE*>(kBuildFind, m, g.number);
        if (old && old[0x34] == 3 && o[0x34] != 3 && in.now - e.at < g_echo.freq * 10) return true;
    }
    return g.until = nullptr, false;
}
inline void RemoveBuilds(Builds& b, BYTE* m, const BuildIn& in) {
    int room = 2;
    for (BuildGone& g : b.gone) {
        if (!g.number || !room || (g.at && in.now - g.at < g_echo.freq * 5) || BuildWaits(g, m, in)) continue;
        BYTE* const o = Call<BYTE*>(kBuildFind, m, g.number);
        if (RopeBusy(o)) continue;
        if (!o && (g.at || g.tries)) { g = {}, ++b.removed; continue; }
        if (g.tries >= 12) StandingLeft(g.number);
        if (g.tries >= 12) { g = {}, ++b.stuck; continue; }
        if (!o) StandingLeft(g.number);
        ++g.tries, g.at = in.now, --room;
        if (o && Rd<void*>(o, 0x38)) Call<void>(kBuildRemove, g.number);
    }
}
inline void BuildStep(Builds& b, const BuildIn& in) {
    BYTE* const m = Global(kBuildings);
    if (!in.world || !m) return;
    const int given = Rd<int>(m, 0xB0);
    if (m != b.manager || given < b.given) {
        b.numbers = given, b.new_until = 0, b.new_from = 0x7FFFFFFF;
        ++b.worlds, b.manager = m, b.first_new = given + static_cast<int>(kFirstNumber), b.looked = 0;
        KindWorld(b);
        for (Build& e : b.mine) e = {};
        for (BuildGone& g : b.gone) g = {};
        for (Build& e : b.his) e.number_here = 0, e.tries = e.again = 0, e.wrong = 0, e.still = 0, e.stood = e.never = false;
    }
    if (in.tells && in.now - b.looked >= g_echo.freq / 2) b.looked = b.looked_new = in.now, TellBuilds(b, m, in);
    else if (in.tells && in.now - b.looked_new >= g_echo.freq / 10) b.looked_new = in.now, TellNew(b, m, in);
    RemoveBuilds(b, m, in);
    if (in.plays) PlayBuilds(b, m, in);
    StandingWaits(b, m, in.now);
    b.given = Rd<int>(m, 0xB0);
}
inline BuildIn BuildInNow(bool world) {
    BuildIn in = {};
    const SkyIn line = SkyInNow(world && g_echo.sam_model);
    in.world = line.world && !(g_echo.s.bits0 & kLeaveBits) && g_leave.phase == LeavePhase::Idle, in.now = Clock();
    in.tells = g_two_pcs || g_apart, in.all = g_two_pcs && !line.guest, in.plays = g_two_pcs ? line.open : g_apart && g_body.entity && !g_body.leaving, in.aside = !g_two_pcs;
    StandingStep(line, in);
    return in;
}
inline void BuildStep(bool world) {
    if (!g_builds.on) return;
    const BuildIn in = BuildInNow(world);
    Guarded(&g_builds.dead, "shared buildings", [&] { if (!g_builds.dead) BuildStep(g_builds, in); });
}
inline void PrepareBuilds() {
    static const struct { uint32_t at; BYTE n, bytes[16]; } known[] = {
        {0x1263280, 16, {0x40, 0x56, 0x48, 0x83, 0xEC, 0x20, 0x48, 0x89, 0x6C, 0x24, 0x38, 0x48, 0x8D, 0x71, 0x60, 0x48}},
        {0x12632F5, 4, {0x48, 0x89, 0x3C, 0xC8}},
        {0x125DFE0, 16, {0x48, 0x89, 0x5C, 0x24, 0x10, 0x48, 0x89, 0x74, 0x24, 0x18, 0x57, 0x41, 0x56, 0x41, 0x57, 0x48}},
        {0x125DFF3, 3, {0x0F, 0xB6, 0x02}},
        {0x12D852E, 6, {0x8B, 0x47, 0x0C, 0x89, 0x43, 0x6C}},
        {0x12D8534, 7, {0x0F, 0xB6, 0x47, 0x02, 0x88, 0x43, 0x68}},
        {0x12D8542, 8, {0x0F, 0xB7, 0x47, 0x06, 0x66, 0x89, 0x43, 0x72}},
        {0x12D8496, 11, {0x48, 0xC7, 0x86, 0x20, 0x03, 0x00, 0x00, 0xFF, 0xFF, 0xFF, 0xFF}},
        {0x12699D0, 14, {0x48, 0x89, 0x74, 0x24, 0x18, 0x57, 0x48, 0x83, 0xEC, 0x20, 0x8B, 0xFA, 0x48, 0x8B}},
        {0x12D9C80, 16, {0x40, 0x53, 0x48, 0x83, 0xEC, 0x40, 0x8B, 0xD1, 0x8B, 0xD9, 0xE8, 0xF1, 0xF8, 0xF8, 0xFF, 0x48}},
        {0x12D8FC4, 9, {0xF0, 0x41, 0x0F, 0xC1, 0x82, 0xB0, 0x00, 0x00, 0x00}},
        {0x12D8FCD, 5, {0x05, 0xF8, 0x2A, 0x00, 0x00}},
        {0x125CAB5, 6, {0xFF, 0x90, 0x18, 0x01, 0x00, 0x00}},
        {0x125CA82, 6, {0x41, 0xB8, 0x90, 0x01, 0x00, 0x00}},
        {0xAFB7E0, 12, {0x40, 0x56, 0x48, 0x83, 0xEC, 0x20, 0x8B, 0x01, 0x48, 0x8B, 0x71, 0x08}},
        {0x127FEFF, 4, {0x0F, 0xB6, 0x41, 0x28}},
        {0x127FF0B, 6, {0x8B, 0x41, 0x70, 0x89, 0x42, 0x0C}},
        {0x127FF1B, 7, {0x0F, 0xB6, 0x41, 0x30, 0x88, 0x42, 0x02}},
        {0x127FF11, 10, {0x0F, 0xB6, 0x81, 0xF5, 0x03, 0x00, 0x00, 0x88, 0x42, 0x01}},
    };
    bool same = true;
    for (const auto& k : known) same = same && !memcmp(g_echo.base + k.at, k.bytes, k.n);
    g_builds.on = same;
    PrepareKinds();
}
inline void LogBuilds() {
    const Builds& b = g_builds;
    if (g_log_now)
        g_log_now("buildings%s%s: mine told %d (now %d), of a kind not sent yet %d, no room %d, made no sense %d, taken down %d | his made %d, stand %d, could not be made %d, removed %d, would not go %d, refused %ld | gone here and made again %d, level wrong and made again %d, given up %d | worlds %d", b.on ? "" : " (OFF, DIFFERENT CODE)",
                  b.dead ? " (OFF AFTER A FAULT)" : "", b.told, b.mine_now, b.other_kind, b.no_room, b.odd, b.ended, b.made, b.stood, b.not_made, b.removed, b.stuck, b.refused, b.lost, b.relevelled, b.given_up, b.worlds);
    if (g_log_now)
        g_log_now("buildings, when: mine told after at most %d ms, not ready after a second %d, moved after that and told again %d, folded up by themselves %d | his stood after at most %d ms, made again in their place %d, their thing gone and back %d, asleep %d",
                  b.slowest_told, b.not_still, b.moved, b.folded, b.slowest_stood, b.replaced, b.blinks, b.naps);
    LogKinds();
    LogStanding();
}

}
