#pragma once

namespace ds2coop {

constexpr uint32_t kFileTable = 0x150290;
constexpr uint32_t kFileCount = 0x150288;
constexpr int kFileEntry = 0x21;
constexpr int kPlaceBatch = 128, kPlaceSet = 256, kPassWork = 100000, kParentStep = 8000;
constexpr double kPassUs = 200.0;
constexpr int kCovers = 128, kCoversAtOnce = 8, kCoverDepth = 4, kCoverLook = 512, kCoverCache = 256;
constexpr int64_t kCoverMax = 256ll << 20;

struct Placer {
    volatile LONG dead = 0;
    bool running = false;
    uint32_t next = 0;
    int next_obj = 0;
    int n = 0;
    BYTE* what[kPlaceBatch] = {};
    Id id[kPlaceBatch] = {};
    uint32_t file[kPlaceBatch] = {}, number[kPlaceBatch] = {};
    bool found[kPlaceBatch] = {};
    int16_t set[kPlaceSet] = {};
    LONG passes = 0, placed = 0, placeless = 0;
    uint32_t first_type = 0;
    Id first_placeless = {};
    LONG64 pass_from = 0;
    int pass_frames = 0, steps = 0;
    LONG cut_by_time = 0;
    LONG at_once = 0, known_wrong = 0;
    double slowest_pass = 0, most_us = 0;
};
inline int g_pass_work = kPassWork;
inline double g_pass_us = kPassUs;
struct Parents {
    int phase = 0;
    uint32_t next = 0, n = 0, total = 0;
    uint32_t *start = nullptr, *fill = nullptr, *list = nullptr;
};
struct Cover {
    uint32_t file;
    Id root;
    void* ref;
    LONG64 asked;
    bool arrived, failed;
    int users;
};
struct CoverPick {
    uint32_t file;
    Id root;
    int depth;
    int64_t size;
    bool loaded;
};
struct CoverMemo {
    uint32_t file;
    int result;
    CoverPick pick;
};
struct Coming {
    Id id;
    uint32_t file, number, cover;
    LONG64 asked, last;
};
constexpr int kComing = 64;
struct Files {
    volatile LONG dead = 0;
    Parents parents;
    Cover cover[kCovers] = {};
    CoverMemo memo[kCoverCache] = {};
    Coming coming[kComing] = {};
    LONG from_place = 0, bad_place = 0, not_there = 0, coming_full = 0, coming_dropped = 0;
    volatile LONG give_back_dead = 0;
    LONG own = 0, above = 0, above_unloaded = 0, none = 0, too_big = 0, cut = 0, asked = 0, arrived = 0, gave_up = 0, no_room = 0, waited = 0, let_go = 0;
    LONG same = 0, another = 0, absent = 0, cover_failed = 0;
    LONG own_wrong = 0, replaced = 0;
    Id first_absent = {};
    int deepest = 0, most = 0;
    int64_t biggest = 0;
    double slowest = 0;
};
inline Placer g_placer;
inline Files g_files;

inline bool FilesKnown() {
    const BYTE* b = g_echo.base;
    static const struct {
        uint32_t at;
        BYTE bytes[44];
        int n;
    } spots[] = {
        {0x26F69E5, {0x49, 0x8B, 0x95, 0x90, 0x02, 0x15, 0x00, 0x49, 0x8D, 0x8D, 0x88, 0x02, 0x15, 0x00}, 14},
        {0x26F6A20, {0x49, 0x63, 0x02, 0x4C, 0x6B, 0xC8, 0x21, 0x4D, 0x03, 0x8D, 0x90, 0x02, 0x15, 0x00, 0x4D, 0x89, 0x11, 0x49, 0x63, 0x52, 0x10}, 21},
        {0x26F6A4C, {0x41, 0x81, 0x7A, 0x14, 0xFF, 0xFF, 0xFF, 0x7F}, 8},
        {0x26F6A65, {0xC4, 0xC1, 0x78, 0x11, 0x41, 0x11}, 6},
        {0x26F8C00, {0x49, 0x8B, 0x00, 0x48, 0x63, 0x08, 0x49, 0x8B, 0x40, 0x08, 0x49, 0x83, 0xC0, 0x70, 0x48, 0x6B, 0xD1, 0x21, 0x49, 0x8B, 0x8F, 0x90, 0x02, 0x15, 0x00,
                      0x48, 0x89, 0x44, 0x0A, 0x08},
         30},
        {0x26F890D, {0x8B, 0x42, 0x04, 0xC1, 0xE0, 0x03}, 6},
        {0x26F8924, {0x8B, 0x42, 0x04, 0x49, 0x8B, 0x4F, 0x08, 0x89, 0x41, 0x24, 0x4C, 0x89, 0x41, 0x28, 0x89, 0x79, 0x20}, 17},
        {0x26F8858, {0x49, 0x8B, 0x95, 0xC8, 0x00, 0x00, 0x00, 0x49, 0x8B, 0x07, 0x48, 0x2B, 0x82, 0xD8, 0x00, 0x00, 0x00}, 17},
        {0x26F8F76, {0x49, 0x8B, 0x14, 0x24, 0x4C, 0x8B, 0x85, 0xC8, 0x00, 0x00, 0x00, 0x44, 0x8B, 0x4A, 0x1C, 0x49, 0x8B, 0x80, 0x08, 0x01, 0x00, 0x00, 0x48, 0x63, 0x52, 0x18,
                      0x48, 0x8D, 0x3C, 0x90},
         30},
        {0x26F85D0, {0x4D, 0x8B, 0x85, 0xC8, 0x00, 0x00, 0x00, 0x48, 0x8B, 0x08, 0x41, 0x8B, 0x80, 0xF0, 0x00, 0x00, 0x00, 0x48, 0x63, 0x51, 0x18, 0x2B, 0xC2, 0x48, 0x8B, 0xFA,
                      0x48, 0xC1, 0xE7, 0x04, 0x49, 0x03, 0xB8, 0xF8, 0x00, 0x00, 0x00, 0x81, 0x79, 0x1C, 0xFF, 0xFF, 0xFF, 0x7F},
         44},
    };
    for (const auto& s : spots)
        if (memcmp(b + s.at, s.bytes, s.n)) return false;
    return true;
}
inline void CheckFiles() {
    if (!FilesKnown()) InterlockedExchange(&g_files.dead, 1), InterlockedExchange(&g_placer.dead, 1), Event("files: the game's bytes differ, things are named by their id only (as in step 1)");
}

inline BYTE* FileSystem() {
    BYTE* m = LoadManager();
    BYTE* s = m ? Rd<BYTE*>(m, 0x578) : nullptr;
    BYTE* g = s ? Rd<BYTE*>(s, 0xC8) : nullptr;
    return g && Rd<BYTE*>(g, 0) == g_echo.base + kGraphVtable && Rd<BYTE*>(s, kFileTable) && Rd<int>(s, kFileCount) > 0 ? s : nullptr;
}
inline uint32_t FileCount(BYTE* s) { return static_cast<uint32_t>(Rd<int>(s, kFileCount)); }
inline BYTE* FileEntry(BYTE* s, uint32_t f) { return Rd<BYTE*>(s, kFileTable) + static_cast<size_t>(f) * kFileEntry; }
inline BYTE** ObjectsOf(BYTE* entry, int* made, int* all) {
    BYTE* const data = Rd<BYTE*>(entry, 0);
    BYTE* const file = Rd<BYTE*>(entry, 8);
    if (!data || !file) return nullptr;
    *made = Rd<int>(file, 0x20), *all = Rd<int>(file, 0x24);
    if (*all != Rd<int>(data, 4) || *made < 0 || *made > *all) return nullptr;
    return Rd<BYTE**>(file, 0x28);
}
inline BYTE* AtPlace(BYTE* s, uint32_t file, uint32_t number, const Id& id) {
    if (file >= FileCount(s)) return nullptr;
    int made = 0, all = 0;
    BYTE** const list = ObjectsOf(FileEntry(s, file), &made, &all);
    if (!list || made != all || number >= static_cast<uint32_t>(made)) return nullptr;
    BYTE* const t = list[number];
    return t && IdOf(t) == id ? t : nullptr;
}

inline int PlaceHolds(BYTE* s, uint32_t file, uint32_t number, const Id& id) {
    if (file >= FileCount(s)) return -1;
    int made = 0, all = 0;
    BYTE** const list = ObjectsOf(FileEntry(s, file), &made, &all);
    if (!list || made != all) return 0;
    if (number >= static_cast<uint32_t>(made)) return -1;
    BYTE* const t = list[number];
    return t && IdOf(t) == id ? 1 : -1;
}
inline int PlaceIs(BYTE* s, uint32_t file, uint32_t number, const BYTE* what) {
    if (file >= FileCount(s)) return -1;
    int made = 0, all = 0;
    BYTE** const list = ObjectsOf(FileEntry(s, file), &made, &all);
    if (!list || made != all) return 0;
    if (number >= static_cast<uint32_t>(made)) return -1;
    return list[number] == what ? 1 : -1;
}
inline int PlaceHash(const BYTE* p) { return static_cast<int>((reinterpret_cast<uint64_t>(p) >> 4) * 0x9E3779B97F4A7C15ull >> 56) & (kPlaceSet - 1); }
constexpr uint32_t kDirRoom = 1u << 21, kDirFull = kDirRoom / 4 * 3, kDirFiles = 8192;
struct DirEntry {
    uint64_t at, where;
};
struct Directory {
    DirEntry* entry = nullptr;
    BYTE** seen = nullptr;
    uint32_t files = 0, used = 0, next = 0, busy = 0;
    int number = 0;
    uint16_t round = 1;
    LONG found = 0, missed = 0, entered = 0, rounds = 0;
    bool none = false;
};
inline Directory g_dir;
inline uint32_t DirHash(const BYTE* p) { return static_cast<uint32_t>((reinterpret_cast<uint64_t>(p) >> 4) * 0x9E3779B97F4A7C15ull >> 43); }
inline void DirEnter(Directory& d, const BYTE* o, uint32_t file, uint32_t number) {
    const uint64_t at = reinterpret_cast<uint64_t>(o);
    uint32_t h = DirHash(o);
    while (static_cast<uint16_t>(d.entry[h].where >> 48) == d.round && d.entry[h].at != at) h = (h + 1) & (kDirRoom - 1);
    if (static_cast<uint16_t>(d.entry[h].where >> 48) != d.round) ++d.used;
    d.entry[h] = {at, static_cast<uint64_t>(d.round) << 48 | static_cast<uint64_t>(file) << 24 | number};
}
inline bool DirFind(BYTE* s, const BYTE* what, uint32_t* file, uint32_t* number) {
    Directory& d = g_dir;
    if (!d.entry) return false;
    for (uint32_t h = DirHash(what); static_cast<uint16_t>(d.entry[h].where >> 48) == d.round; h = (h + 1) & (kDirRoom - 1))
        if (d.entry[h].at == reinterpret_cast<uint64_t>(what)) {
            *file = static_cast<uint32_t>(d.entry[h].where >> 24 & 0xFFFFFF), *number = static_cast<uint32_t>(d.entry[h].where & 0xFFFFFF);
            return PlaceIs(s, *file, *number, what) == 1;
        }
    return false;
}
inline void DirStep(BYTE* s) {
    Directory& d = g_dir;
    const uint32_t count = FileCount(s);
    if (d.none || !count || count >= 0xFFFFFF) return;
    if (!d.entry) {
        d.entry = static_cast<DirEntry*>(VirtualAlloc(nullptr, kDirRoom * sizeof(DirEntry), MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
        d.seen = static_cast<BYTE**>(VirtualAlloc(nullptr, count * sizeof(BYTE*), MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
        d.files = count;
        if (!d.entry || !d.seen) return void(d.none = true);
    }
    if (count != d.files) return;
    if (d.used >= kDirFull) {
        d.round = d.round == 0xFFFF ? 1 : static_cast<uint16_t>(d.round + 1), d.used = 0, d.busy = 0, d.next = 0, ++d.rounds;
        memset(d.seen, 0, count * sizeof(BYTE*));
    }
    const LONG64 t0 = Now(), budget = static_cast<LONG64>(g_pass_us * static_cast<double>(g_echo.freq) / 1e6);
    for (uint32_t looked = 0; looked < kDirFiles; ++looked) {
        const uint32_t f = d.next;
        int made = 0, all = 0;
        BYTE** const list = ObjectsOf(FileEntry(s, f), &made, &all);
        BYTE* const mark = reinterpret_cast<BYTE*>(list);
        if (list && made == all && d.seen[f] != mark) {
            if (d.busy != f + 1) d.busy = f + 1, d.number = 0;
            while (d.number < made && d.used < kDirFull) {
                const int stop = d.number + 64 < made ? d.number + 64 : made;
                for (; d.number < stop; ++d.number)
                    if (list[d.number]) DirEnter(d, list[d.number], f, static_cast<uint32_t>(d.number));
                if (Now() - t0 >= budget) break;
            }
            if (d.number < made) return;
            d.seen[f] = mark, d.busy = 0, ++d.entered;
        } else if (!list) {
            d.seen[f] = nullptr;
        }
        d.next = f + 1 < count ? f + 1 : 0;
        if ((looked & 255) == 255 && Now() - t0 >= budget) return;
    }
}
inline void PlaceKnown(BYTE* s) {
    Placer& p = g_placer;
    static Id ids[kIds];
    static BYTE* what[kIds];
    int n = 0;
    Grab(&g_ids.lock);
    for (const IdEntry& e : g_ids.e)
        if (e.what && !e.placed) ids[n] = e.id, what[n] = e.what, ++n;
    Release(&g_ids.lock);
    for (int i = 0; i < n; ++i) {
        const KnownPlace* const k = KnownOf(ids[i]);
        uint32_t file = k ? k->file : 0, number = k ? k->number : 0;
        const int holds = k ? PlaceIs(s, file, number, what[i]) : 0;
        if (holds < 0) KnownForget(ids[i], file, number), ++p.known_wrong;
        if (holds <= 0) {
            if (!DirFind(s, what[i], &file, &number)) {
                ++g_dir.missed;
                continue;
            }
            ++g_dir.found;
        }
        Grab(&g_ids.lock);
        IdEntry* const e = IdSlot(ids[i]);
        const bool mine = e && e->what == what[i] && !e->placed;
        if (mine) e->placed = 1, e->file = file, e->number = number;
        Release(&g_ids.lock);
        if (mine) ++p.at_once, InterlockedIncrement(&g_ids.places_changed);
        if (mine && holds <= 0) KnownAdd(ids[i], file, number);
    }
}
inline void PlaceStep() {
    Placer& p = g_placer;
    BYTE* const s = FileSystem();
    if (!s) return;
    DirStep(s);
    if (InterlockedExchange(&g_ids.unplaced, 0)) PlaceKnown(s);
    const LONG64 t0 = Clock();
    if (!p.running) {
        if (!InterlockedExchange(&g_ids.fresh, 0)) return;
        p.n = 0;
        Grab(&g_ids.lock);
        for (const IdEntry& e : g_ids.e) {
            if (!e.what || e.placed) continue;
            if (p.n == kPlaceBatch) {
                InterlockedExchange(&g_ids.fresh, 1);
                break;
            }
            p.what[p.n] = e.what, p.id[p.n] = e.id, p.found[p.n] = false, ++p.n;
        }
        Release(&g_ids.lock);
        if (!p.n) return;
        memset(p.set, 0, sizeof(p.set));
        for (int k = 0; k < p.n; ++k) {
            int h = PlaceHash(p.what[k]);
            while (p.set[h]) h = (h + 1) & (kPlaceSet - 1);
            p.set[h] = static_cast<int16_t>(k + 1);
        }
        p.running = true, p.next = 0, p.next_obj = 0, p.pass_from = t0, p.pass_frames = 0;
    }
    const uint32_t count = FileCount(s);
    const LONG64 budget = static_cast<LONG64>(g_pass_us * static_cast<double>(g_echo.freq) / 1e6);
    uint32_t f = p.next;
    int j = p.next_obj, steps = 0, look = 64;
    while (f < count && steps < g_pass_work) {
        if (steps >= look) {
            if (Now() - t0 >= budget) {
                ++p.cut_by_time;
                break;
            }
            look = steps + 64;
        }
        int made = 0, all = 0;
        BYTE** const list = ObjectsOf(FileEntry(s, f), &made, &all);
        const int limit = (look < g_pass_work ? look : g_pass_work) - steps;
        int k = 0;
        for (; list && j < made && k < limit; ++j, ++k) {
            BYTE* const o = list[j];
            for (int h = PlaceHash(o); p.set[h]; h = (h + 1) & (kPlaceSet - 1)) {
                const int w = p.set[h] - 1;
                if (p.what[w] == o && !p.found[w]) p.found[w] = true, p.file[w] = f, p.number[w] = static_cast<uint32_t>(j);
            }
        }
        steps += k;
        if (!list || j >= made) ++f, j = 0, ++steps;
    }
    p.next = f, p.next_obj = j, p.steps = steps, ++p.pass_frames;
    if (p.next >= count) {
        Grab(&g_ids.lock);
        for (int k = 0; k < p.n; ++k) {
            IdEntry* const e = IdSlot(p.id[k]);
            if (!e || e->what != p.what[k]) {
                p.found[k] = false;
                continue;
            }
            if (e->placed) continue;
            if (p.found[k]) {
                e->placed = 1, e->file = p.file[k], e->number = p.number[k], ++p.placed;
                InterlockedIncrement(&g_ids.places_changed);
            } else {
                e->placed = 2;
                if (!p.placeless++) p.first_placeless = p.id[k];
            }
        }
        Release(&g_ids.lock);
        for (int k = 0; k < p.n; ++k)
            if (p.found[k]) KnownAdd(p.id[k], p.file[k], p.number[k]);
        p.running = false, ++p.passes;
        const double ms = static_cast<double>(Clock() - p.pass_from) * 1000.0 / static_cast<double>(g_echo.freq);
        if (ms > p.slowest_pass) p.slowest_pass = ms;
    }
    const double us = static_cast<double>(Clock() - t0) * 1e6 / static_cast<double>(g_echo.freq);
    if (us > p.most_us) p.most_us = us;
}

inline void ParentStep(BYTE* s) {
    Parents& r = g_files.parents;
    if (r.phase == 3 || r.phase < 0) return;
    if (r.phase == 0) {
        r.n = FileCount(s);
        r.start = static_cast<uint32_t*>(VirtualAlloc(nullptr, (r.n + 2) * sizeof(uint32_t) * 2, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
        if (!r.start) return void(r.phase = -1);
        r.fill = r.start + r.n + 2, r.phase = 1, r.next = 0;
        return;
    }
    const uint32_t end = r.next + kParentStep < r.n ? r.next + kParentStep : r.n;
    for (uint32_t f = r.next; f < end; ++f) {
        BYTE* const e = FileEntry(s, f);
        const uint32_t* const needs = Rd<const uint32_t*>(e, 0x11);
        const int k = Rd<int>(e, 0x19);
        for (int i = 0; needs && i < k; ++i)
            if (needs[i] < r.n) {
                if (r.phase == 1) ++r.start[needs[i] + 1];
                else r.list[r.fill[needs[i]]++] = f;
            }
    }
    r.next = end;
    if (r.next < r.n) return;
    if (r.phase == 1) {
        for (uint32_t i = 0; i < r.n; ++i) r.start[i + 1] += r.start[i];
        r.total = r.start[r.n];
        r.list = static_cast<uint32_t*>(VirtualAlloc(nullptr, (r.total + 1) * sizeof(uint32_t), MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
        if (!r.list) return void(r.phase = -1);
        memcpy(r.fill, r.start, r.n * sizeof(uint32_t));
        r.phase = 2, r.next = 0;
    } else {
        r.phase = 3;
    }
}
inline bool RootOf(BYTE* s, uint32_t f, Id* root) {
    BYTE* const graph = Rd<BYTE*>(s, 0xC8);
    BYTE* const data = Rd<BYTE*>(FileEntry(s, f), 0);
    if (!data) return false;
    const uint32_t total = Rd<uint32_t>(graph, 0xF0), first = Rd<uint32_t>(data, 0x18);
    uint32_t n = Rd<uint32_t>(data, 0x1C);
    if (n == 0x7FFFFFFF) n = total > first ? total - first : 0;
    if (!n || first >= total) return false;
    *root = Rd<Id>(Rd<BYTE*>(graph, 0xF8), static_cast<size_t>(first) * 16);
    return !None(*root);
}
inline int PickCover(BYTE* s, uint32_t f, CoverPick* out) {
    Files& w = g_files;
    CoverMemo& m = w.memo[(f * 0x9E3779B1u) >> 24];
    if (m.file == f + 1) return *out = m.pick, m.result;
    Id root;
    BYTE* const e = FileEntry(s, f);
    if (RootOf(s, f, &root)) {
        *out = {f, root, 0, Rd<int64_t>(Rd<BYTE*>(e, 0), 8), Rd<BYTE*>(e, 8) != nullptr};
        m = {f + 1, 1, *out};
        return 1;
    }
    const Parents& r = w.parents;
    if (r.phase != 3) return 0;
    static uint32_t look[kCoverLook];
    int n = 0, from = 0;
    look[n++] = f;
    bool have_loaded = false, have_any = false, full = false;
    CoverPick best_loaded = {}, best_any = {};
    for (int depth = 1; depth <= kCoverDepth && from < n && !full; ++depth) {
        const int level_end = n;
        for (; from < level_end && !full; ++from) {
            if (look[from] >= r.n) continue;
            for (uint32_t i = r.start[look[from]]; i < r.start[look[from] + 1] && !full; ++i) {
                const uint32_t q = r.list[i];
                bool seen = false;
                for (int j = 0; j < n && !seen; ++j) seen = look[j] == q;
                if (seen) continue;
                if (n == kCoverLook) {
                    full = true, ++w.cut;
                    break;
                }
                look[n++] = q;
                Id qr;
                if (!RootOf(s, q, &qr)) continue;
                BYTE* const qe = FileEntry(s, q);
                const CoverPick c = {q, qr, depth, Rd<int64_t>(Rd<BYTE*>(qe, 0), 8), Rd<BYTE*>(qe, 8) != nullptr};
                if (c.loaded && (!have_loaded || c.size < best_loaded.size)) best_loaded = c, have_loaded = true;
                if (!c.loaded && (!have_any || c.size < best_any.size)) best_any = c, have_any = true;
            }
        }
    }
    const int result = have_loaded || have_any ? 1 : -1;
    *out = have_loaded ? best_loaded : best_any;
    m = {f + 1, result, *out};
    return result;
}

inline Cover* CoverOf(uint32_t file) {
    if (file == 0xFFFFFFFFu) return nullptr;
    for (Cover& c : g_files.cover)
        if (c.file == file + 1) return &c;
    return nullptr;
}
inline void LetCoverGo(Cover& c) {
    if (c.ref && c.asked) reinterpret_cast<void (*)(void**)>(g_echo.base + kResetRef)(&c.ref);
    c.file = 0, c.root = {}, c.asked = 0, c.arrived = c.failed = false, c.users = 0;
    ++g_files.let_go;
}
inline Cover* Pin(BYTE* manager, const CoverPick& p) {
    Files& w = g_files;
    if (Cover* c = CoverOf(p.file)) return ++c->users, c;
    int asking = 0, in_use = 0;
    Cover* open = nullptr;
    for (Cover& c : w.cover) {
        if (c.file && !c.arrived && !c.failed) ++asking;
        if (c.file) ++in_use;
        else if (!open) open = &c;
    }
    if (!open) return ++w.no_room, nullptr;
    if (asking >= kCoversAtOnce) return ++w.waited, nullptr;
    const GamePath path = {reinterpret_cast<const char*>(g_echo.base + kEmptyString), 0xFFFFFFFFu, 0};
    open->file = p.file + 1, open->root = p.root, open->asked = Clock(), open->arrived = open->failed = false, open->users = 1;
    reinterpret_cast<void (*)(BYTE*, void**, const GamePath*, const Id*)>(g_echo.base + kRegisterRef)(manager, &open->ref, &path, &open->root);
    reinterpret_cast<void (*)(BYTE*, void**, uint8_t)>(g_echo.base + kWantRef)(manager, &open->ref, 1);
    ++w.asked;
    if (in_use + 1 > w.most) w.most = in_use + 1;
    return open;
}
inline void Unpin(uint32_t cover) {
    if (!cover) return;
    Guarded(&g_files.dead, "files", [&] {
        Cover* c = CoverOf(cover - 1);
        if (c && --c->users <= 0) LetCoverGo(*c);
    });
}
inline void SetChecked(const Id& id, uint8_t checked, uint32_t cover) {
    Grab(&g_ids.lock);
    if (IdEntry* e = IdSlot(id); e && e->what) e->checked = checked, e->cover = cover;
    Release(&g_ids.lock);
}
inline void LookAtFile(const Id& id, BYTE* mine, const IdEntry& e) {
    Files& w = g_files;
    if (!e.placed) return;
    if (e.placed == 2) return SetChecked(id, 2, 0);
    BYTE* const s = FileSystem();
    BYTE* const manager = LoadManager();
    if (!s || !manager) return;
    if (!e.checked) {
        CoverPick p;
        const int r = PickCover(s, e.file, &p);
        if (!r) return;
        if (r < 0) return ++w.none, SetChecked(id, 2, 0);
        if (!p.loaded && p.size > kCoverMax) return ++w.too_big, SetChecked(id, 2, 0);
        if (!CanAsk(manager, p.root)) return ++w.none, SetChecked(id, 2, 0);
        Cover* const c = Pin(manager, p);
        if (!c) return;
        ++(p.depth ? w.above : w.own);
        if (p.depth && !p.loaded) ++w.above_unloaded;
        if (p.depth > w.deepest) w.deepest = p.depth;
        if (p.size > w.biggest) w.biggest = p.size;
        return SetChecked(id, 1, p.file + 1);
    }
    Cover* const c = CoverOf(e.cover - 1);
    if (!c || c->failed) return ++w.cover_failed, SetChecked(id, 2, e.cover);
    if (!c->arrived) return;
    BYTE* const t = AtPlace(s, e.file, e.number, id);
    if (t == mine) ++w.same;
    else if (t) ++w.another;
    else if (!w.absent++) w.first_absent = id;
    SetChecked(id, 2, e.cover);
}
inline void FileLook(const Id& id, BYTE* mine, const IdEntry& e) {
    Guarded(&g_files.dead, "files", [&] { LookAtFile(id, mine, e); });
}

inline BYTE* TakePlaced(BYTE* t, const Id& id, Kind kind, const Filed& place, uint32_t cover) {
    if (!KindFits(t, kind, id)) return ++g_load.wrong_kind, Refuse(id, kind), Unpin(cover), nullptr;
    Learn(t, kind);
    bool first = false, kept = false;
    BYTE* const in = None(Name(t)) ? nullptr : InMyTable(id, &first);
    Grab(&g_ids.lock);
    if (IdEntry* e = in ? IdSlot(id) : nullptr; e && e->what == in && !e->cover) {
        if (!e->placed) e->placed = 1, e->file = place.file, e->number = place.number;
        e->checked = 2, e->cover = cover, kept = true;
    }
    Release(&g_ids.lock);
    if (!kept) Unpin(cover);
    if (in) ++g_files.from_place;
    return in;
}
inline bool PlacesWork() { return !g_files.dead && FileSystem(); }
inline bool RootTooBig(BYTE* manager, const Id& id) {
    BYTE* const s = PlacesWork() ? FileSystem() : nullptr;
    BYTE* const graph = s && Rd<BYTE*>(manager, 0x578) == s ? Rd<BYTE*>(s, 0xC8) : nullptr;
    BYTE* file = nullptr;
    if (!graph || !reinterpret_cast<uint8_t (*)(BYTE*, const Id*, BYTE**)>(g_echo.base + kFindRoot)(graph + 0x120, &id, &file) || !file) return false;
    const uint32_t f = Rd<uint32_t>(file, 0);
    if (f >= FileCount(s)) return false;
    BYTE* const e = FileEntry(s, f);
    BYTE* const data = Rd<BYTE*>(e, 0);
    return data && !Rd<BYTE*>(e, 8) && Rd<int64_t>(data, 8) > kCoverMax;
}
inline BYTE* FromPlace(BYTE* manager, const Id& id, Kind kind, const Filed& place, bool own) {
    Files& w = g_files;
    BYTE* const s = FileSystem();
    if (!s || w.dead) return nullptr;
    Coming *mine = nullptr, *open = nullptr;
    for (Coming& x : w.coming) {
        if (x.cover && x.id == id) mine = &x;
        else if (!x.cover && !open) open = &x;
    }
    const LONG64 now = Clock();
    if (mine && !own && (mine->file != place.file || mine->number != place.number)) {
        const uint32_t cover = mine->cover;
        *mine = {}, ++w.replaced, Unpin(cover);
        open = mine, mine = nullptr;
    }
    if (!mine) {
        if (place.file >= FileCount(s)) {
            if (own) return KnownForget(id, place.file, place.number), ++w.own_wrong, Refuse(id, Kind::Any, kPlaceWait), nullptr;
            return ++w.bad_place, Refuse(id, Kind::Any), nullptr;
        }
        CoverPick pick;
        const int found = PickCover(s, place.file, &pick);
        if (!found) return nullptr;
        const bool too_big = found > 0 && !pick.loaded && pick.size > kCoverMax;
        if (found < 0 || too_big || !CanAsk(manager, pick.root)) return ++(too_big ? w.too_big : w.none), Refuse(id, Kind::Any), nullptr;
        if (!open) return ++w.coming_full, nullptr;
        if (!Pin(manager, pick)) return nullptr;
        ++(pick.depth ? w.above : w.own);
        if (pick.depth && !pick.loaded) ++w.above_unloaded;
        if (pick.depth > w.deepest) w.deepest = pick.depth;
        if (pick.size > w.biggest) w.biggest = pick.size;
        *open = {id, place.file, place.number, pick.file + 1, now, now};
        mine = open;
    }
    mine->last = now;
    const uint32_t cover = mine->cover;
    Cover* const c = CoverOf(cover - 1);
    if (!c || c->failed) return *mine = {}, ++w.cover_failed, Unpin(cover), Refuse(id, Kind::Any), nullptr;
    if (!c->arrived) return nullptr;
    BYTE* const t = AtPlace(s, mine->file, mine->number, id);
    const uint32_t file = mine->file, number = mine->number;
    if (!t) {
        const bool old = own && PlaceHolds(s, file, number, id) < 0;
        if (!old && now - mine->asked < static_cast<LONG64>(kLoadWait * static_cast<double>(g_echo.freq))) return nullptr;
        *mine = {}, Unpin(cover), KnownForget(id, file, number);
        if (old) return ++w.own_wrong, Refuse(id, Kind::Any, kPlaceWait), nullptr;
        return ++w.not_there, Refuse(id, Kind::Any), nullptr;
    }
    *mine = {};
    Filed at = place;
    at.file = file, at.number = number;
    BYTE* const in = TakePlaced(t, id, kind, at, cover);
    if (in) KnownAdd(id, file, number);
    return in;
}

constexpr uint32_t kPlacesMark = 0x50324344, kPlacesFormat = 1;
constexpr double kPlacesEvery = 30;
struct PlacesHead {
    uint32_t mark, format, stamp, image, count, zero;
};
inline bool g_want_places = false;
inline wchar_t g_places_path[MAX_PATH * 2] = L"";
struct PlacesFile {
    volatile LONG dead = 0;
    bool opened = false;
    int state = 0;
    LONG64 written = 0;
    LONG read = 0, refused = 0, writes = 0, write_failed = 0;
    DWORD error = 0;
};
inline PlacesFile g_places_file;
inline uint32_t GameStamp() {
    const BYTE* const b = g_echo.base;
    if (!b || Rd<uint16_t>(b, 0) != IMAGE_DOS_SIGNATURE) return 0;
    const uint32_t at = Rd<uint32_t>(b, 0x3C);
    return at && at <= 0x1000 && Rd<uint32_t>(b, at) == IMAGE_NT_SIGNATURE ? Rd<uint32_t>(b, at + 8) : 0;
}
inline uint64_t PlacesSum(const BYTE* p, size_t n) {
    uint64_t h = 14695981039346656037ull;
    for (size_t i = 0; i < n; ++i) h = (h ^ p[i]) * 1099511628211ull;
    return h;
}
constexpr size_t kPlacesRoom = sizeof(PlacesHead) + kKnown * sizeof(KnownPlace) + 8;
inline bool PlacesPath(wchar_t* path, DWORD room) {
    wchar_t name[40];
    const uint32_t stamp = GameStamp();
    const DWORD n = GetModuleFileNameW(nullptr, path, room);
    wchar_t* const slash = n && n < room ? wcsrchr(path, L'\\') : nullptr;
    if (!stamp || !slash || _snwprintf_s(name, _TRUNCATE, L"ds2coop\\places-%08X.bin", stamp) < 0) return false;
    const size_t len = wcslen(name) + 1;
    if (static_cast<size_t>(path + room - (slash + 1)) < len + 4) return false;
    memcpy(slash + 1, name, len * sizeof(wchar_t));
    return true;
}
inline void LoadPlaces() {
    PlacesFile& f = g_places_file;
    f.state = 1;
    const HANDLE file = CreateFileW(g_places_path, GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE) return;
    static BYTE buf[kPlacesRoom + 1];
    DWORD got = 0;
    const BOOL ok = ReadFile(file, buf, sizeof(buf), &got, nullptr);
    CloseHandle(file);
    f.state = 3;
    PlacesHead h;
    if (!ok || got < sizeof(h) + 8) return;
    memcpy(&h, buf, sizeof(h));
    if (h.mark != kPlacesMark || h.format != kPlacesFormat || !h.stamp || h.stamp != GameStamp() || h.image != static_cast<uint32_t>(g_echo.size) || h.count > kKnown) return;
    const size_t body = sizeof(h) + static_cast<size_t>(h.count) * sizeof(KnownPlace);
    uint64_t sum = 0;
    if (got != body + 8) return;
    memcpy(&sum, buf + body, 8);
    if (sum != PlacesSum(buf, body)) return;
    f.state = 2;
    for (uint32_t i = 0; i < h.count; ++i) {
        KnownPlace q;
        memcpy(&q, buf + sizeof(h) + static_cast<size_t>(i) * sizeof(q), sizeof(q));
        ++(KnownAdd(q.id, q.file, q.number, true) ? f.read : f.refused);
    }
}
inline bool SavePlaces() {
    PlacesFile& f = g_places_file;
    const Known& k = g_known;
    static BYTE buf[kPlacesRoom];
    PlacesHead h = {kPlacesMark, kPlacesFormat, GameStamp(), static_cast<uint32_t>(g_echo.size), 0, 0};
    size_t at = sizeof(h);
    for (int i = 0; i < kKnown; ++i)
        if (!None(k.place[i].id)) memcpy(buf + at, &k.place[i], sizeof(KnownPlace)), at += sizeof(KnownPlace), ++h.count;
    memcpy(buf, &h, sizeof(h));
    const uint64_t sum = PlacesSum(buf, at);
    memcpy(buf + at, &sum, 8), at += 8;
    wchar_t fresh[MAX_PATH * 2 + 8];
    if (!h.stamp || _snwprintf_s(fresh, _TRUNCATE, L"%s.new", g_places_path) < 0) return f.error = ERROR_BAD_PATHNAME, false;
    const HANDLE file = CreateFileW(fresh, GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE) return f.error = GetLastError(), false;
    DWORD put = 0;
    const bool ok = WriteFile(file, buf, static_cast<DWORD>(at), &put, nullptr) && put == at;
    if (!ok) f.error = GetLastError();
    CloseHandle(file);
    if (ok && MoveFileExW(fresh, g_places_path, MOVEFILE_REPLACE_EXISTING)) return true;
    if (ok) f.error = GetLastError();
    DeleteFileW(fresh);
    return false;
}
inline void KeepPlaces(bool quiet) {
    PlacesFile& f = g_places_file;
    Guarded(&f.dead, "the file of known places", [&] {
        if (!f.opened) {
            f.opened = true;
            if (g_want_places && !g_places_path[0] && !PlacesPath(g_places_path, ARRAYSIZE(g_places_path))) g_places_path[0] = 0;
            if (g_places_path[0]) LoadPlaces();
            return;
        }
        if (kSeat > 1 || !quiet || !g_known.changed || !g_places_path[0]) return;
        const LONG64 now = Now();
        if (f.written && now - f.written < static_cast<LONG64>(kPlacesEvery * static_cast<double>(g_echo.freq))) return;
        f.written = now ? now : 1;
        if (SavePlaces()) ++f.writes, g_known.changed = false;
        else if (!f.write_failed++) Event("known places: the file could not be written (Windows error %lu); they are kept for this session only", f.error);
    });
}

inline void FilesStep(bool calm) {
    Files& w = g_files;
    if (!w.dead) Guarded(&w.dead, "files", [&] {
        const LONG64 now = Clock(), wait = static_cast<LONG64>(kLoadWait * static_cast<double>(g_echo.freq));
        if (!calm) memset(static_cast<void*>(w.memo), 0, sizeof(w.memo));
        for (Coming& x : w.coming) {
            if (!x.cover || (calm && now - x.last < static_cast<LONG64>(kIdKeep * static_cast<double>(g_echo.freq)))) continue;
            const uint32_t cover = x.cover;
            x = {}, ++w.coming_dropped;
            if (calm) Unpin(cover);
        }
        for (Cover& c : w.cover) {
            if (!c.file) continue;
            if (!calm) {
                LetCoverGo(c);
                continue;
            }
            if (c.arrived || c.failed) continue;
            BYTE* const link = c.ref ? Rd<BYTE*>(c.ref, 0) : nullptr;
            if (link && Rd<BYTE*>(link, 0x20)) {
                c.arrived = true, ++w.arrived;
                const double ms = static_cast<double>(now - c.asked) * 1000.0 / static_cast<double>(g_echo.freq);
                if (ms > w.slowest) w.slowest = ms;
            } else if (now - c.asked > wait) {
                reinterpret_cast<void (*)(void**)>(g_echo.base + kResetRef)(&c.ref);
                c.failed = true, c.asked = 0, ++w.gave_up;
            }
        }
        if (BYTE* s = calm ? FileSystem() : nullptr) ParentStep(s);
    });
    else if (!calm) Guarded(&w.give_back_dead, "files, giving back", [&] {
        for (Coming& x : w.coming) x = {};
        for (Cover& c : w.cover)
            if (c.file) LetCoverGo(c);
    });
    if (calm && !g_placer.dead) Guarded(&g_placer.dead, "places in files", [] { PlaceStep(); });
}

}
