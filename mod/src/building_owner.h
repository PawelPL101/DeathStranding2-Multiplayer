#pragma once

namespace ds2coop {

constexpr uint32_t kAccounts = 0x623E670;
constexpr uint32_t kAccountMake = 0xC50F80;
constexpr uint32_t kAccountGive = 0xC53AA0;
constexpr uint32_t kAccountDrop = 0xC53BF0;
constexpr uint32_t kAccountsOut = 0xC52910;
constexpr uint32_t kLikes = 0x623F9B8;
constexpr uint32_t kLikesTotal = 0x1E13B50;
constexpr uint32_t kLikesOut = 0x1E1B6F0;
constexpr uint32_t kUsage = 0xB59310;
constexpr uint32_t kLikeLine = 0x1632B40;
constexpr uint32_t kLikeNotNow = 0x1E15280;
constexpr int kOwnerTable = 28, kMostLikes = 999999999, kOurs = 1024, kKindOwnName = 7, kKindNotSaved = 2;
constexpr int kOwnerWait = 4, kOwnerLook = 5, kOwnerLines = 60;
constexpr uint32_t kSetFinished = 0x4E8, kSetLikes = 0x728;
enum OwnerLack : BYTE { kNoName = 1, kNoBuilder = 2, kLikesNever = 4, kLikesNoPlace = 8, kNotFinished = 16, kLooked = 0x80 };
enum OwnerBuilder : BYTE { kBuilderNone = 1, kBuilderHis = 2, kBuilderOther = 3 };
constexpr size_t kLikeList = 0x2C0;

struct BuildOwner {
    BYTE state;
    uint32_t number;
    uint32_t run;
    uint32_t whose;
    int hand, use;
    int likes;
    char name[kNameRoom];
};
struct OwnerCopy { uint32_t number; LONG64 asked; int hand, use, place; bool named, again; BYTE lacks, builder; };
struct OwnerDone { uint32_t number, run; int hand, use, all, place, entry, shown, builder; };
struct OwnerWait { uint32_t number; int hand, use; BYTE type; };
struct LikesNow { int hand, use, total; BYTE type; bool there; };
struct Owners {
    BuildOwner mine[kBuilds * 2] = {}, his[kBuilds * 2] = {};
    OwnerCopy copy[kBuilds] = {};
    OwnerDone done[kBuilds] = {};
    OwnerWait wait[kBuilds] = {};
    Detour usage, accounts, likes;
    volatile int ours[kOurs] = {};
    LONG64 shown_at = 0;
    bool on = false;
    volatile LONG dead = 0, hook_dead = 0, refused = 0, not_told = 0, accounts_kept = 0, likes_kept = 0, not_kept = 0;
    unsigned turn = 0;
    uint32_t runs = 0;
    int named = 0, nameless = 0, no_account = 0, again = 0, no_entry = 0, third = 0, got_third = 0, gave_hand = 0, gave_use = 0, got_hand = 0, got_use = 0, shown = 0, no_line = 0, lines = 0;
};
inline Owners g_owners;
}
#include "shared_likes.h"
namespace ds2coop {

inline bool GoodOwner(const BuildOwner& e, bool copy) {
    const auto much = [](int v) { return v >= 0 && v <= kMostLikes; };
    if (e.number < kFirstNumber || e.number > 0x7FFFFFFF || e.whose > 2 || !much(e.hand) || !much(e.use) || !much(e.likes) || (copy && (!e.run || e.whose))) return false;
    if (e.whose == 2) return GoodName(e.name);
    for (const char c : e.name)
        if (c) return false;
    return true;
}
constexpr Field kOwnerSent[] = {{offsetof(BuildOwner, number), sizeof(BuildOwner) - offsetof(BuildOwner, number), false}};
inline void SetOwnerTableAt(Tables* all, BuildOwner* owners, Owners* with) {
    if (!owners || all->tables < 17 || all->tables > kOwnerTable) return;
    FillTables(all, kOwnerTable);
    Table& t = all->table[kOwnerTable];
    all->tables = kOwnerTable + 1;
    t.first = reinterpret_cast<BYTE*>(owners), t.stride = sizeof(BuildOwner), t.slots = kBuilds * 2, t.field = kOwnerSent, t.fields = 1, t.with = with;
    t.live = [](const Table&, const BYTE* e, int, uint64_t* key) { return *key = As<BuildOwner>(e).number | 1ull << 63, As<BuildOwner>(e).state == 2; };
    t.begin = [](const Table&, BYTE* e) { As<BuildOwner>(e).state = 0; };
    t.good = [](const Table& tb, const BYTE* e) {
        const bool good = GoodOwner(As<BuildOwner>(e), (e - tb.first) / tb.stride >= kBuilds);
        if (!good) InterlockedIncrement(&static_cast<Owners*>(tb.with)->refused);
        return good;
    };
    t.ready = [](const Table&, BYTE* e, uint64_t) { As<BuildOwner>(e).state = 2; };
    t.end = [](const Table&, BYTE* e) { As<BuildOwner>(e) = {}; };
}
inline void SetOwnerTable(Tables* all, const TableSet& in) {
    SetOwnerTableAt(all, in.shells == g_shots.his ? g_owners.his : g_net.mine.shells && in.shells == g_net.mine.shells ? g_owners.mine : nullptr, &g_owners);
}

inline CRITICAL_SECTION* AccountLock(BYTE* t) { return reinterpret_cast<CRITICAL_SECTION*>(t + 0x1D4008); }
inline BYTE* AccountAt(BYTE* t, int handle) {
    if (!t || handle >= 0) return nullptr;
    const uint32_t h = static_cast<uint32_t>(handle);
    BYTE* const p = t + static_cast<size_t>(h >> 30 & 1 ? 0x4000 + (h & 0x7FF) : h & 0x3FFF) * 0x68;
    return Rd<int>(p, 0) == handle ? p : nullptr;
}
inline bool Ours(const Owners& w, int handle) {
    if (!handle) return false;
    for (const volatile int& o : w.ours)
        if (o == handle) return true;
    return false;
}
inline bool NameOfOwner(int handle, char* out) {
    BYTE* const t = Global(kAccounts);
    if (!t) return false;
    bool some = false;
    EnterCriticalSection(AccountLock(t));
    __try {
        const BYTE* const p = AccountAt(t, handle);
        some = p && CleanName(out, Rd<const char*>(p, 0x28));
    } __finally {
        LeaveCriticalSection(AccountLock(t));
    }
    return some;
}
inline int AccountFor(Owners& w, const char* name) {
    BYTE* const t = Global(kAccounts);
    if (!t) return 0;
    char id[kNameRoom + 2];
    _snprintf_s(id, _TRUNCATE, "n_%s", name);
    BYTE* text = g_echo.base + kNoText;
    Call<void>(kSetText, &text, static_cast<const char*>(id), static_cast<int>(strlen(id)));
    int handle = 0;
    EnterCriticalSection(AccountLock(t));
    __try {
        Call<void>(kAccountMake, nullptr, &handle, &text, nullptr);
        const BYTE* const p = AccountAt(t, handle);
        bool good = p && p[0x16] == kKindOwnName;
        if (good && !Ours(w, handle) && Rd<int>(p, 0x10) == 1) {
            volatile int* free = nullptr;
            for (volatile int& o : w.ours)
                if (!o || !AccountAt(t, o)) { free = &o; break; }
            if (free) *free = handle;
            good = free != nullptr;
        }
        if (!good && handle) Call<void>(kAccountDrop, &handle), handle = 0;
    } __finally {
        LeaveCriticalSection(AccountLock(t));
    }
    Call<void>(kFreeText, &text);
    return handle;
}

inline BYTE* LikeEntry(BYTE* list, int number, int* place) {
    const int count = Rd<int>(list, 0);
    BYTE* const* const all = Rd<BYTE* const*>(list, 8);
    if (all && *place >= 0 && *place < count && all[*place] && Rd<int>(all[*place], 0) == number) return all[*place];
    for (int i = 0; all && i < count; ++i)
        if (all[i] && Rd<int>(all[i], 0) == number) return *place = i, all[i];
    return nullptr;
}
inline LikesNow ReadLikes(const Owners& w, int number, int* place, bool take) {
    LikesNow l = {};
    BYTE* const holder = Global(kLikes);
    if (!holder || !number || !Rd<BYTE*>(holder, 0)) return l;
    auto* const lock = reinterpret_cast<SRWLOCK*>(holder + 0x10);
    if (!TryAcquireSRWLockExclusive(lock)) return l;
    __try {
        BYTE *const list = Rd<BYTE*>(holder, 0), *const e = LikeEntry(list, number, place);
        if (e && !(take && (!Ours(w, Rd<int>(e, 4)) || Rd<int>(list, 0x48) == number || Rd<int>(list, 0x4C) == number))) {
            l.total = Rd<int>(e, 8), l.hand = Rd<int>(e, 0xC), l.use = Rd<int>(e, 0x10), l.type = e[0x64], l.there = true;
            if (take) memset(e + 0xC, 0, 8);
        }
    } __finally {
        ReleaseSRWLockExclusive(lock);
    }
    return l;
}
inline int LikesCut(int64_t v) { return static_cast<int>(v < 0 ? 0 : v > kMostLikes ? kMostLikes : v); }

}
#include "porter_grade.h"
namespace ds2coop {

inline uint32_t LineOfLikes(BYTE type, bool use) {
    static const struct { BYTE type; uint32_t hand, use; } lines[] = {
        {1, 0x69B77A03, 0x60A78CC0}, {4, 0x1105A1CF, 0x13DAB346}, {5, 0x2F3B5199, 0x72E1C3B1}, {6, 0x349F83A8, 0x46066B28}, {7, 0x099AB671, 0x1903EB89}, {8, 0x3D7D1EE8, 0x2DE44310},
        {9, 0x5C466E1F, 0x019CFC37}, {0xA, 0x5DA2B919, 0x47E2BC2E}, {0xB, 0x25E20956, 0x00782B31}, {0xC, 0x7B035EF1, 0x52025E53}, {0xD, 0x68A1C686, 0x357B54AE}, {0xE, 0x0968DDF2, 0x54402459},
        {0xF, 0x730514B7, 0x25306817}, {0x14, 0x52F035D0, 0x60D53A04}, {0x18, 0x3A22DC56, 0x0233B3FA}, {0x19, 0x2A45BDBE, 0x1254D212},
        {0x28, 0x4C0483FE, 0x3E9D6B7E}, {0x29, 0x6AA56416, 0x4CF6E87D}, {0x2F, 0x4754B86B, 0x5512B74F},
    };
    for (const auto& l : lines)
        if (l.type == type) return use ? l.use : l.hand;
    return 0x60D53A04;
}
struct FeedPart { int number, spare; BYTE kind, spares[7]; BYTE* text; };
inline bool ShowLike(const char* name, uint32_t id, int amount) {
    BYTE* const holder = Rd<BYTE*>(g_echo.base, kFeedHolder);
    BYTE* const feed = holder ? Rd<BYTE*>(holder, 0x10) : nullptr;
    const BYTE* const lines = feed ? Rd<const BYTE*>(feed, 0x28) : nullptr;
    if (!lines) return false;
    BYTE* line = nullptr;
    BYTE* const* const all = Rd<BYTE* const*>(lines, 0x28);
    for (int i = 0; all && i < Rd<int>(lines, 0x20) && !line; ++i)
        if (all[i] && Rd<uint32_t>(all[i], 0x20) == id) line = all[i];
    if (!line) return false;
    BYTE* const no_text = g_echo.base + kNoText;
    FeedPart part[4] = {{0, 0, 6, {}, no_text}, {amount, 0, 1, {}, no_text}, {0, 0, 6, {}, no_text}, {0, 0, 0, {}, no_text}};
    Call<void>(kSetText, &part[0].text, name, static_cast<int>(strlen(name)));
    Call<void>(kLikeLine, feed, line, static_cast<BYTE>(0), &part[0], &part[1], &part[2], &part[3]);
    Call<void>(kFreeText, &part[0].text);
    return true;
}
}
#include "like_popup.h"
namespace ds2coop {

inline void ShowLikes(Owners& w, LONG64 now) {
    if (g_names.his[0].state != 2 || now - w.shown_at < g_echo.freq) return;
    for (OwnerWait& e : w.wait) {
        if (!e.hand && !e.use) continue;
        if (Call<bool>(kLikeNotNow)) return;
        const bool use = !e.hand;
        ShowPopup(LineOfLikes(e.type, use), use ? e.use : e.hand);
        ShowLike(g_names.his[0].text, LineOfLikes(e.type, use), use ? e.use : e.hand) ? ++w.shown : ++w.no_line;
        (use ? e.use : e.hand) = 0, w.shown_at = now;
        return;
    }
}

inline bool OwnersReady() { return g_two_pcs && g_owners.on && !g_owners.dead && !g_owners.hook_dead; }
inline const char* OwnerName(const Owners& w, int i, uint32_t number) {
    const BuildOwner& s = w.his[i];
    if (s.state != 2 || s.number != number || !s.whose) return nullptr;
    if (s.whose == 2) return s.name;
    return g_names.his[0].state == 2 ? g_names.his[0].text : nullptr;
}
inline bool OwnerMay(const Builds& b, const Build& e, const BuildIn& in) {
    if (&b != &g_builds || in.aside || !OwnersReady()) return true;
    const int i = static_cast<int>(&e - b.his);
    OwnerCopy& c = g_owners.copy[i];
    if (c.number != e.number) c = {}, c.number = e.number, c.asked = in.now;
    return OwnerName(g_owners, i, e.number) || in.now - c.asked > g_echo.freq * kOwnerWait;
}
inline void OwnerIn(const Build& e, BYTE* d, const BuildIn& in) {
    const ptrdiff_t i = &e - g_builds.his;
    if (i < 0 || i >= kBuilds || in.aside || !OwnersReady()) return;
    Guarded(&g_owners.dead, "whose a building is", [&] {
        Owners& w = g_owners;
        OwnerCopy& c = w.copy[i];
        const char* const name = OwnerName(w, static_cast<int>(i), e.number);
        c.named = false;
        if (!name) return void(++w.nameless);
        int handle = Rd<int>(d, 0xE8) ? 0 : AccountFor(w, name);
        if (!handle) return void(++w.no_account);
        Call<void>(kAccountGive, d + 0xE8, &handle), Call<void>(kAccountDrop, &handle);
        c.named = true, c.again = false, ++w.named;
    });
}
inline void LikesOfOthers(const Owners& w, OwnerDone& d, int entry, int all) {
    if (d.entry == entry && d.shown == all) return;
    if (d.shown && d.entry != entry) ds2likes::Tell(Global(kLikes), &w, d.entry, 0);
    d.entry = entry, d.shown = entry ? all : 0;
    ds2likes::Tell(Global(kLikes), &w, entry, all);
}
inline void OwnerOfMine(Owners& w, const Build& b, int i, BYTE* m) {
    BuildOwner& e = w.mine[i];
    if (b.state != 2) return void((e.state = 0, w.done[i].builder = 0, LikesOfOthers(w, w.done[i], 0, 0)));
    const BYTE* const o = Call<BYTE*>(kBuildFind, m, static_cast<int>(b.number));
    if (!o) return;
    const bool own = o[0x30] == 1;
    OwnerDone& d = w.done[i];
    if (d.number != b.number) LikesOfOthers(w, d, 0, 0), d = {}, d.number = b.number;
    const int entry = Rd<int>(o, 0x244);
    const LikesNow l = ReadLikes(w, entry, &d.place, false);
    d.builder = o[0x30] == 2 ? Rd<int>(o, 0x1E4) : 0;
    const BuildOwner& ask = w.his[kBuilds + i];
    if (l.there && ask.state == 2 && ask.number == b.number) {
        if (d.run != ask.run) d.run = ask.run, d.hand = d.use = 0;
        const int hand = ask.hand - d.hand, use = ask.use - d.use;
        if (hand >= 0 && use >= 0 && (hand || use)) {
            if (own) {
                OwnerWait& s = w.wait[i];
                if (s.number != b.number) s = {}, s.number = b.number;
                s.type = l.type, s.hand = LikesCut(int64_t{s.hand} + hand), s.use = LikesCut(int64_t{s.use} + use);
                w.got_hand += hand, w.got_use += use;
            } else {
                w.got_third += hand + use;
            }
            d.hand = ask.hand, d.use = ask.use, d.all = LikesCut(int64_t{d.all} + hand + use);
        }
    }
    if (l.there) LikesOfOthers(w, d, entry, d.all);
    BuildOwner n = {};
    n.state = 2, n.number = b.number, n.run = d.run, n.hand = d.hand, n.use = d.use, n.whose = own ? 1 : o[0x30] == 2 && NameOfOwner(Rd<int>(o, 0x1E4), n.name) ? 2 : 0;
    n.likes = l.there ? LikesCut(int64_t{l.total} + l.hand + l.use + ds2likes::Told(Global(kLikes), nullptr, entry)) : e.number == b.number ? e.likes : 0;
    if (memcmp(&n.number, &e.number, sizeof(n) - offsetof(BuildOwner, number)) || e.state != 2) e = n;
}
inline void OwnerLook(Owners& w, OwnerCopy& c, const Build& e, const BYTE* m, const BYTE* o, const BuildIn& in) {
    if (!o || o[0x3CC] || !Rd<void*>(o, 0x38) || in.now - e.at < g_echo.freq * kOwnerLook) return;
    const BYTE* const s = StandingSettings(m, o[0x28], o[0x29]);
    if (!s) return;
    const int level = o[0x3F5], finished = Rd<int>(s, kSetFinished);
    BYTE lacks = kLooked;
    if (!c.named) lacks |= kNoName;
    else if (!Rd<int>(o, 0x1E4)) lacks |= kNoBuilder;
    if (s[kSetLikes] == 0xFF) lacks |= kLikesNever;
    else if (!Rd<int>(o, 0x244)) lacks |= kLikesNoPlace;
    if (level < finished) lacks |= kNotFinished;
    if (lacks == c.lacks) return;
    const BYTE likes = kLikesNever | kLikesNoPlace;
    w.no_entry += (lacks & likes) && !(c.lacks & likes);
    const bool say = (lacks | c.lacks) & ~(kLooked | kLikesNever);
    c.lacks = lacks;
    if (!say || !g_log_now || w.lines >= kOwnerLines) return;
    ++w.lines;
    g_log_now("his building %u, kind %X, %d s after it was made here:%s%s%s%s%s%s | level %d, finished from %d, being built %d, sort of like %X", e.number, o[0x28], BuildMs(in.now - e.at) / 1000, lacks == kLooked ? " nothing missing any more" : "",
              lacks & kNoName ? " no name was put on," : "", lacks & kNoBuilder ? " the game has no builder on it," : "", lacks & kLikesNever ? " the game gives this kind no likes," : "", lacks & kLikesNoPlace ? " no place for likes," : "",
              lacks & kNotFinished ? " not finished for the game," : "", level, finished, o[0x3B7], s[kSetLikes]);
}
inline void OwnerOfHis(Owners& w, Builds& b, int i, BYTE* m, const BuildIn& in) {
    BuildOwner& a = w.mine[kBuilds + i];
    Build& e = b.his[i];
    OwnerCopy& c = w.copy[i];
    if (e.state != 2) return void((a.state = 0, c = {}));
    if (a.state != 2 || a.number != e.number) {
        a = {}, a.number = e.number, a.run = static_cast<uint32_t>(in.now / (g_echo.freq / 1000 + 1)) + ++w.runs, a.run += !a.run, a.state = 2;
        c.hand = c.use = 0;
    }
    c.builder = 0;
    if (!e.number_here || !e.stood) return;
    const BYTE* const o = Call<BYTE*>(kBuildFind, m, e.number_here);
    const int builder = o ? Rd<int>(o, 0x1E4) : 0;
    c.builder = !builder ? kBuilderNone : builder == g_grades.shown.handle ? kBuilderHis : kBuilderOther;
    OwnerLook(w, c, e, m, o, in);
    if (!c.named) {
        if (c.number == e.number && !c.again && OwnerName(w, i, e.number)) BuildAgain(b, e, true, in), c.again = !e.number_here, w.again += c.again;
        return;
    }
    const int entry = o ? Rd<int>(o, 0x244) : 0;
    const LikesNow l = ReadLikes(w, entry, &c.place, true);
    const BuildOwner& s = w.his[i];
    c.hand = LikesCut(int64_t{c.hand} + l.hand), c.use = LikesCut(int64_t{c.use} + l.use);
    if (!l.there || s.state != 2 || s.number != e.number) return;
    if (s.whose == 1) w.gave_hand += c.hand - a.hand, w.gave_use += c.use - a.use;
    else w.third += c.hand - a.hand + c.use - a.use;
    a.hand = c.hand, a.use = c.use;
    const bool heard = s.run == a.run;
    const int want = LikesCut(int64_t{s.likes} + c.hand + c.use - (heard ? int64_t{s.hand} + s.use : 0));
    if (want != l.total) Call<void>(kLikesTotal, nullptr, entry, want);
}
inline void OwnerStep(Owners& w, Builds& b, const BuildIn& in) {
    BYTE* const m = Global(kBuildings);
    if (!in.world || !m || m != b.manager) return;
    ++w.turn;
    for (int i = 0, room = 8; in.tells && room && i < kBuilds; ++i)
        if (b.mine[i].state == 2 && (w.mine[i].state != 2 || w.mine[i].number != b.mine[i].number)) --room, OwnerOfMine(w, b.mine[i], i, m);
    for (int i = static_cast<int>(w.turn % 32); i < kBuilds; i += 32) {
        if (in.tells) OwnerOfMine(w, b.mine[i], i, m);
        OwnerOfHis(w, b, i, m, in);
    }
    ShowLikes(w, in.now);
}
inline void OwnerStep(bool world) {
    GradeStep(OwnersReady());
    if (g_echo.on_title) {
        for (volatile int& o : g_owners.ours) o = 0;
        ds2likes::Forget(&g_owners);
        for (OwnerDone& d : g_owners.done) d.all = d.entry = d.shown = d.builder = 0;
        g_popup.given = 0;
        return;
    }
    if (!OwnersReady() || !g_builds.on || g_builds.dead) return;
    const BuildIn in = BuildInNow(world);
    Guarded(&g_owners.dead, "names and likes of the shared buildings", [&] { if (!g_owners.dead) OwnerStep(g_owners, g_builds, in); });
}

inline uint64_t UsageHook(const BYTE* info, uint64_t what, void* c, uint64_t d, uint64_t e, uint64_t f) {
    bool kept = false;
    __try {
        kept = info && info[0x16C] == 2 && MadeForHim(g_builds, Rd<int>(info, 0x160));
    } __except (FeatureFault(GetExceptionInformation(), &g_owners.hook_dead, "the record of a building's use")) {
        kept = true;
    }
    if (kept) return InterlockedIncrement(&g_owners.not_told), 0;
    return reinterpret_cast<uint64_t (*)(const BYTE*, uint64_t, void*, uint64_t, uint64_t, uint64_t)>(g_owners.usage.call_original)(info, what, c, d, e, f);
}
inline void AccountsOutHook(void* a, BYTE* stream) {
    static BYTE* hid[kOurs];
    int n = 0;
    BYTE* const t = Global(kAccounts);
    if (t) EnterCriticalSection(AccountLock(t));
    __try {
        __try {
            for (int k = 0; t && k < kOurs; ++k) {
                BYTE* const p = AccountAt(t, g_owners.ours[k]);
                if (p && p[0x16] == kKindOwnName) hid[n++] = p, p[0x16] = kKindNotSaved;
            }
        } __except (FeatureFault(GetExceptionInformation(), &g_owners.hook_dead, "the accounts in a save")) {
        }
        reinterpret_cast<void (*)(void*, BYTE*)>(g_owners.accounts.call_original)(a, stream);
    } __finally {
        for (int k = 0; k < n; ++k) hid[k][0x16] = kKindOwnName;
        g_owners.accounts_kept = n;
        if (t) LeaveCriticalSection(AccountLock(t));
    }
}
inline bool OursNow(int handle) {
    if (!Ours(g_owners, handle)) return false;
    BYTE* const t = Global(kAccounts);
    if (!t) return false;
    EnterCriticalSection(AccountLock(t));
    const BYTE* const p = AccountAt(t, handle);
    const bool ours = p && p[0x16] == kKindOwnName;
    LeaveCriticalSection(AccountLock(t));
    return ours;
}
inline int SameLikesOpen(BYTE* list);
inline void SameLikesShut();
inline BYTE** LikesLeft(const BYTE* list, BYTE* own) {
    const int count = Rd<int>(list, 0);
    BYTE* const* const all = Rd<BYTE* const*>(list, 8);
    int n = 0;
    BYTE** left = nullptr;
    for (int i = 0; all && i < count; ++i) {
        if (all[i] && OursNow(Rd<int>(all[i], 4))) {
            if (left) continue;
            left = static_cast<BYTE**>(HeapAlloc(GetProcessHeap(), 0, static_cast<size_t>(count) * 8));
            if (!left) return InterlockedIncrement(&g_owners.not_kept), nullptr;
            memcpy(left, all, static_cast<size_t>(i) * 8), n = i;
        } else if (left) {
            left[n++] = all[i];
        }
    }
    if (left) memcpy(own, list, kLikeList), memcpy(own, &n, 4), memcpy(own + 8, &left, 8), g_owners.likes_kept = count - n;
    return left;
}
inline void LikesOutHook(BYTE* list, BYTE* stream) {
    alignas(16) BYTE own[kLikeList];
    BYTE** left = nullptr;
    __try {
        left = LikesLeft(list, own);
    } __except (FeatureFault(GetExceptionInformation(), &g_owners.hook_dead, "the likes in a save")) {
        left = nullptr;
    }
    SameLikesOpen(list);
    __try {
        reinterpret_cast<void (*)(BYTE*, BYTE*)>(g_owners.likes.call_original)(left ? own : list, stream);
    } __finally {
        SameLikesShut();
    }
    if (left) list[0x2BD] = own[0x2BD], HeapFree(GetProcessHeap(), 0, left);
}
inline void PrepareOwners(NearPage& page) {
    g_popup.on = PopupKnown();
    static const struct { uint32_t at; BYTE n, bytes[16]; } known[] = {
        {0xB59310, 16, {0x48, 0x89, 0x6C, 0x24, 0x18, 0x48, 0x89, 0x74, 0x24, 0x20, 0x57, 0x48, 0x83, 0xEC, 0x50, 0x48}},
        {0x12DF841, 10, {0x41, 0x8B, 0x46, 0x70, 0x89, 0x86, 0x60, 0x01, 0x00, 0x00}},
        {0x12DF86B, 11, {0x41, 0x0F, 0xB6, 0x46, 0x30, 0x88, 0x86, 0x6C, 0x01, 0x00, 0x00}},
        {0xC52910, 16, {0x48, 0x89, 0x4C, 0x24, 0x08, 0x41, 0x56, 0x48, 0x83, 0xEC, 0x70, 0x48, 0x89, 0x5C, 0x24, 0x68}},
        {0xC529DC, 8, {0x0F, 0xB6, 0x45, 0x16, 0x2C, 0x02, 0x3C, 0x02}},
        {0x1E1B6F0, 16, {0x48, 0x8B, 0xC4, 0x55, 0x41, 0x55, 0x48, 0x83, 0xEC, 0x68, 0x48, 0x89, 0x58, 0x10, 0x48, 0x89}},
        {0x1E1B9A1, 8, {0x41, 0xC6, 0x87, 0xBD, 0x02, 0x00, 0x00, 0x01}},
        {0xC50F80, 16, {0x4C, 0x89, 0x4C, 0x24, 0x20, 0x48, 0x89, 0x4C, 0x24, 0x08, 0x53, 0x56, 0x57, 0x41, 0x55, 0x41}},
        {0xC50B1B, 2, {0xB0, 0x07}},
        {0xC5419A, 9, {0x48, 0x8B, 0x5F, 0x08, 0xBA, 0x5F, 0x00, 0x00, 0x00}},
        {0xC53AA0, 16, {0x48, 0x89, 0x5C, 0x24, 0x08, 0x57, 0x48, 0x83, 0xEC, 0x20, 0x8B, 0x02, 0x48, 0x8B, 0xFA, 0x48}},
        {0xC53BF0, 16, {0x41, 0x56, 0x48, 0x83, 0xEC, 0x20, 0x83, 0x39, 0x00, 0x4C, 0x8B, 0xF1, 0x0F, 0x8D, 0xE5, 0x00}},
        {0x127B4D9, 7, {0x49, 0x8D, 0x95, 0xE8, 0x00, 0x00, 0x00}},
        {0x127D691, 5, {0x83, 0x7C, 0x24, 0x58, 0x00}},
        {0x127D73A, 7, {0x41, 0x89, 0xBE, 0x44, 0x02, 0x00, 0x00}},
        {0x1E174E7, 3, {0x48, 0x8B, 0xC8}}, {0x1E174EF, 4, {0x84, 0xC0, 0x0F, 0x85}},
        {0xC522E0, 16, {0x40, 0x53, 0x48, 0x83, 0xEC, 0x20, 0x48, 0x8B, 0xD9, 0x48, 0x8B, 0x09, 0x83, 0x79, 0xF8, 0x02}},
        {0x1E16BE9, 2, {0x3C, 0x02}},
        {0xC51D36, 4, {0x80, 0x79, 0x16, 0x06}},
        {0x1E17652, 9, {0x8B, 0x43, 0x10, 0x03, 0x43, 0x0C, 0x01, 0x43, 0x08}},
        {0x1E13B50, 16, {0x48, 0x89, 0x5C, 0x24, 0x08, 0x48, 0x89, 0x6C, 0x24, 0x10, 0x48, 0x89, 0x74, 0x24, 0x18, 0x57}},
        {0x1632B40, 16, {0x44, 0x88, 0x44, 0x24, 0x18, 0x48, 0x89, 0x4C, 0x24, 0x08, 0x55, 0x53, 0x56, 0x57, 0x41, 0x56}},
        {0x1E1B484, 4, {0x44, 0x39, 0x4A, 0x20}},
        {0x1E193C4, 14, {0xC7, 0x44, 0x24, 0x60, 0xE8, 0x1E, 0x7D, 0x3D, 0x41, 0xBC, 0x10, 0x43, 0xE4, 0x2D}},
        {0x1E15280, 6, {0x40, 0x53, 0x48, 0x83, 0xEC, 0x20}}, {0x1E15377, 2, {0x32, 0xC0}}, {0x1E1537F, 2, {0xB0, 0x01}},
    };
    Owners& w = g_owners;
    w.on = g_grades.on = false;
    for (const auto& k : known)
        if (memcmp(g_echo.base + k.at, k.bytes, k.n)) return;
    const size_t used = page.used;
    w.on = w.usage.Prepare(page, g_echo.base + kUsage, reinterpret_cast<const void*>(&UsageHook), 15) && w.accounts.Prepare(page, g_echo.base + kAccountsOut, reinterpret_cast<const void*>(&AccountsOutHook), 7) &&
           w.likes.Prepare(page, g_echo.base + kLikesOut, reinterpret_cast<const void*>(&LikesOutHook), 6);
    if (!w.on) page.used = used, w.usage = {}, w.accounts = {}, w.likes = {};
    else PrepareGrades(page), PrepareLikesShown(page);
}
inline void OpenOwners() {
    Owners& w = g_owners;
    if (!w.on) return;
    if (w.usage.Enable() && w.accounts.Enable() && w.likes.Enable()) return OpenLikesShown(), OpenGrades();
    w.likes.Disable(), w.accounts.Disable(), w.usage.Disable(), w.on = g_grades.on = g_likes_shown.on = false;
}
inline void LogOwnerKinds() {
    const Owners& w = g_owners;
    int n[64][6] = {};
    for (int i = 0; i < kBuilds; ++i) {
        const Build& e = g_builds.his[i];
        const OwnerCopy& c = w.copy[i];
        if (e.state != 2 || !e.number_here || !(c.lacks & kLooked) || e.record[0] >= 64) continue;
        int* const k = n[e.record[0]];
        ++k[0];
        for (int b = 0; b < 5; ++b) k[b + 1] += c.lacks >> b & 1;
    }
    for (int k = 0; k < 64; ++k)
        if (n[k][1] || n[k][2] || n[k][3] || n[k][4] || n[k][5])
            g_log_now("whose the buildings are, kind %X: looked at %d | no name was put on %d, the game has no builder on it %d, the game gives this kind no likes %d, no place for likes %d, not finished for the game %d", k, n[k][0], n[k][1], n[k][2], n[k][3], n[k][4], n[k][5]);
}
inline void LogOwners() {
    const Owners& w = g_owners;
    if (!g_log_now || !g_two_pcs) return;
    int told[3] = {}, heard[3] = {}, entries = 0, waiting = 0;
    for (int i = 0; i < kBuilds; ++i) {
        if (w.mine[i].state == 2) ++told[w.mine[i].whose];
        if (w.his[i].state == 2) ++heard[w.his[i].whose];
        entries += w.copy[i].named, waiting += w.wait[i].hand || w.wait[i].use;
    }
    g_log_now("whose the buildings are%s%s: told him: mine %d, of others %d, not known %d | he told: his %d, of others %d, not known %d | copies here with a name %d (put on %d, made again for it %d; without one: not known in time %d, no account %d, no place for likes %d)",
              w.on ? "" : " (OFF, DIFFERENT CODE)", w.dead || w.hook_dead ? " (OFF AFTER A FAULT)" : "", told[1], told[2], told[0], heard[1], heard[2], heard[0], entries, w.named, w.again, w.nameless, w.no_account, w.no_entry);
    LogOwnerKinds();
    LogPopup();
    LogLikesShown();
    g_log_now("likes: I gave him %d by button, %d by use, on buildings of others %d (shown to him, told nobody else) | he gave me %d by button, %d by use, buildings of others here %d: lines shown %d, waiting %d, no such line %d | kept from the game's service: records of use %ld | last save: accounts left out %ld, likes left out %ld, could not %ld | refused %ld",
              w.gave_hand, w.gave_use, w.third, w.got_hand, w.got_use, w.got_third, w.shown, waiting, w.no_line, w.not_told, w.accounts_kept, w.likes_kept, w.not_kept, w.refused);
    LogGrades();
}

}
