#pragma once

namespace ds2coop {

constexpr uint32_t kRelease = 0x109D80;
constexpr int kIds = 4096;
constexpr double kIdKeep = 20;

struct Id {
    uint64_t lo, hi;
};
inline bool operator==(const Id& a, const Id& b) { return a.lo == b.lo && a.hi == b.hi; }
inline bool None(const Id& i) { return !i.lo && !i.hi; }
inline Id IdOf(const BYTE* thing) { return thing ? Rd<Id>(thing, 0x10) : Id{}; }
inline uint32_t Short(const Id& i) { return _byteswap_ulong(static_cast<uint32_t>(i.lo)); }

enum class Kind : int { Any, Model, Art, Fade, Variation, Sound, Effect, MoveEffect, Lamp, Material, BodyVariant, Count };

struct IdEntry {
    Id id;
    BYTE* what;
    LONG64 asked;
    uint32_t file, number;
    uint32_t cover;
    uint8_t placed;
    uint8_t checked;
    bool learned;
};
struct Ids {
    volatile LONG lock = 0;
    int count = 0;
    LONG64 tidied = 0;
    int vanished = 0;
    IdEntry e[kIds] = {};
    volatile LONG fresh = 0;
    volatile LONG unplaced = 0;
    volatile LONG places_changed = 0;
    volatile LONG named = 0, nameless = 0, twins = 0, full = 0, found = 0, missing = 0, given_back = 0, checked = 0, addresses = 0;
    void* volatile where = nullptr;
    LONG where_at = 0;
    bool where_object = false;
    uint64_t where_points = 0;
};
inline Ids g_ids;

constexpr int kFiled = 2048, kFiledHeads = 2048;
struct Filed {
    Id id;
    uint32_t file, number;
    bool used;
};
struct Filings {
    Filed place[kFiled] = {};
    uint16_t head[kFiledHeads] = {}, next[kFiled] = {}, chain[kFiled] = {};
    uint32_t seen[kFiled] = {}, round = 0;
    LONG stamp = -1;
    int cursor = 0;
    LONG told = 0, no_room = 0, pushed_out = 0, came = 0, went = 0;
};
inline Filings g_his_filed;
inline Filings* g_my_filed = nullptr;

inline int FiledHead(const Id& id) { return static_cast<int>(((id.lo ^ (id.hi * 0x9E3779B97F4A7C15ull)) * 0xFF51AFD7ED558CCDull) >> 40) & (kFiledHeads - 1); }
inline void FiledIn(Filings* p, int slot) {
    Filed& q = p->place[slot];
    if (q.used) return;
    const int h = FiledHead(q.id);
    q.used = true, p->next[slot] = p->head[h], p->head[h] = static_cast<uint16_t>(slot + 1), p->chain[slot] = static_cast<uint16_t>(h + 1), ++p->came;
}
inline void FiledOut(Filings* p, int slot) {
    Filed& q = p->place[slot];
    if (!q.used) return;
    q.used = false, ++p->went;
    const int h = p->chain[slot] - 1;
    p->chain[slot] = 0;
    if (h < 0 || h >= kFiledHeads) return;
    int guard = 0;
    for (uint16_t* at = &p->head[h]; *at && guard < kFiled; at = &p->next[*at - 1], ++guard)
        if (*at == slot + 1) return void((*at = p->next[slot], p->next[slot] = 0));
}
inline int FiledSlot(const Filings& p, const Id& id) {
    int guard = 0;
    for (int s = p.head[FiledHead(id)]; s && guard < kFiled; s = p.next[s - 1], ++guard)
        if (p.place[s - 1].used && p.place[s - 1].id == id) return s - 1;
    return -1;
}
inline const Filed* HisFiled(const Id& id) {
    const int slot = FiledSlot(g_his_filed, id);
    return slot < 0 ? nullptr : &g_his_filed.place[slot];
}

constexpr int kKnown = 8192, kKnownHeads = 8192;
struct KnownPlace {
    Id id;
    uint32_t file, number;
};
static_assert(sizeof(KnownPlace) == 24, "the file of known places is written from these as they are");
struct Known {
    KnownPlace place[kKnown] = {};
    uint16_t head[kKnownHeads] = {}, next[kKnown] = {};
    bool fresh[kKnown] = {};
    int count = 0, cursor = 0;
    bool changed = false;
    LONG learned = 0, from_file = 0, forgotten = 0, pushed_out = 0, no_room = 0;
};
inline Known g_known;
inline int KnownHead(const Id& id) { return static_cast<int>(((id.lo ^ (id.hi * 0x9E3779B97F4A7C15ull)) * 0xFF51AFD7ED558CCDull) >> 40) & (kKnownHeads - 1); }
inline int KnownSlot(const Id& id) {
    const Known& k = g_known;
    int guard = 0;
    for (int s = k.head[KnownHead(id)]; s && guard < kKnown; s = k.next[s - 1], ++guard)
        if (k.place[s - 1].id == id) return s - 1;
    return -1;
}
inline const KnownPlace* KnownOf(const Id& id) {
    const int slot = None(id) ? -1 : KnownSlot(id);
    if (slot < 0) return nullptr;
    g_known.fresh[slot] = true;
    return &g_known.place[slot];
}
inline void KnownOut(int slot) {
    Known& k = g_known;
    int guard = 0;
    for (uint16_t* at = &k.head[KnownHead(k.place[slot].id)]; *at && guard < kKnown; at = &k.next[*at - 1], ++guard)
        if (*at == slot + 1) {
            *at = k.next[slot];
            break;
        }
    k.place[slot] = {}, k.next[slot] = 0, k.fresh[slot] = false, --k.count, k.changed = true;
}
inline bool KnownAdd(const Id& id, uint32_t file, uint32_t number, bool from_file = false) {
    Known& k = g_known;
    if (None(id) || number >= (1u << 24)) return false;
    int slot = KnownSlot(id);
    if (slot >= 0) {
        if (from_file) return false;
        KnownPlace& q = k.place[slot];
        if (q.file != file || q.number != number) q.file = file, q.number = number, k.changed = true;
        k.fresh[slot] = true;
        return true;
    }
    for (int tries = 0; tries < kKnown && slot < 0 && k.count < kKnown; ++tries, k.cursor = (k.cursor + 1) % kKnown)
        if (None(k.place[k.cursor].id)) slot = k.cursor;
    if (slot < 0) {
        for (int tries = 0; tries < kKnown && slot < 0; ++tries, k.cursor = (k.cursor + 1) % kKnown)
            if (!k.fresh[k.cursor]) slot = k.cursor;
        if (slot < 0) return ++k.no_room, false;
        KnownOut(slot), ++k.pushed_out;
    }
    const int h = KnownHead(id);
    k.place[slot].id = id, k.place[slot].file = file, k.place[slot].number = number;
    k.next[slot] = k.head[h], k.head[h] = static_cast<uint16_t>(slot + 1), k.fresh[slot] = !from_file, ++k.count;
    if (from_file) ++k.from_file;
    else ++k.learned, k.changed = true;
    return true;
}
inline void KnownForget(const Id& id, uint32_t file, uint32_t number) {
    const int slot = KnownSlot(id);
    if (slot >= 0 && g_known.place[slot].file == file && g_known.place[slot].number == number) KnownOut(slot), ++g_known.forgotten;
}

inline void Grab(volatile LONG* l) {
    while (InterlockedExchange(l, 1)) YieldProcessor();
    if (t_helds < 8) t_held[t_helds] = l;
    ++t_helds;
}
inline void Release(volatile LONG* l) {
    if (t_helds > 0 && --t_helds < 8) t_held[t_helds] = nullptr;
    InterlockedExchange(l, 0);
}
inline void Hold(BYTE* object) { InterlockedIncrement(reinterpret_cast<volatile LONG*>(object + 8)); }
inline void GiveBack(BYTE* object) { reinterpret_cast<void (*)(BYTE*)>(g_echo.base + kRelease)(object); }

inline bool g_any_things = false;
inline bool StillThere(const BYTE* thing, const Id& id) {
    if (g_any_things) return true;
    __try {
        const uint64_t type = Rd<uint64_t>(thing, 0), lo = reinterpret_cast<uint64_t>(g_echo.base);
        return type >= lo && type < lo + g_echo.size && Rd<uint64_t>(thing, 0x10) == id.lo && Rd<uint64_t>(thing, 0x18) == id.hi && Rd<int>(thing, 8) > 0;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}
inline IdEntry* IdSlot(const Id& id) {
    uint64_t h = (id.lo ^ (id.hi * 0x9E3779B97F4A7C15ull)) * 0xFF51AFD7ED558CCDull;
    for (int i = 0; i < kIds; ++i) {
        IdEntry& s = g_ids.e[(h + i) & (kIds - 1)];
        if (!s.what || s.id == id) return &s;
    }
    return nullptr;
}
inline Id Name(BYTE* thing) {
    Ids& t = g_ids;
    const Id id = IdOf(thing);
    if (None(id)) {
        if (thing) InterlockedIncrement(&t.nameless);
        return Id{};
    }
    bool known = true;
    Grab(&t.lock);
    IdEntry* s = t.count < kIds * 3 / 4 ? IdSlot(id) : nullptr;
    if (s && !s->what) *s = IdEntry{}, s->id = id, s->what = thing, ++t.count, known = false, Hold(thing);
    if (s) s->asked = Clock();
    const bool twin = s && s->what != thing;
    Release(&t.lock);
    if (!s) return InterlockedIncrement(&t.full), Id{};
    if (!known) InterlockedIncrement(&t.named), InterlockedExchange(&t.fresh, 1), InterlockedExchange(&t.unplaced, 1);
    if (twin) InterlockedIncrement(&t.twins);
    return id;
}
inline BYTE* InMyTable(const Id& id, bool* first, IdEntry* copy = nullptr) {
    Ids& t = g_ids;
    Grab(&t.lock);
    IdEntry* s = IdSlot(id);
    BYTE* what = s ? s->what : nullptr;
    if (what) {
        s->asked = Clock(), *first = !s->learned, s->learned = true;
        if (copy) *copy = *s;
    }
    Release(&t.lock);
    return what;
}
inline void StillUsed(const Id& id) {
    Grab(&g_ids.lock);
    if (IdEntry* s = IdSlot(id); s && s->what) s->asked = Clock();
    Release(&g_ids.lock);
}
inline BYTE* Find(const Id& id, Kind kind = Kind::Any);
inline void LoaderForget(const IdEntry& e);
inline void TidyIds(bool all) {
    Ids& t = g_ids;
    static IdEntry keep[kIds], drop[kIds];
    bool gone = false;
    if (t.count)
        for (const IdEntry& s : t.e) gone = gone || (s.what && !StillThere(s.what, s.id));
    if (!gone && (all ? !t.count : Clock() - t.tidied < g_echo.freq)) return;
    t.tidied = Clock();
    const LONG64 old = Clock() - static_cast<LONG64>(kIdKeep * static_cast<double>(g_echo.freq));
    int kept = 0, dropped = 0;
    Grab(&t.lock);
    for (IdEntry& s : t.e)
        if (s.what) (all || s.asked < old || !StillThere(s.what, s.id) ? drop[dropped++] : keep[kept++]) = s;
    if (dropped) {
        memset(static_cast<void*>(t.e), 0, sizeof(t.e));
        for (int i = 0; i < kept; ++i) *IdSlot(keep[i].id) = keep[i];
        t.count = kept;
    }
    Release(&t.lock);
    for (int i = 0; i < dropped; ++i) {
        LoaderForget(drop[i]);
        if (StillThere(drop[i].what, drop[i].id)) GiveBack(drop[i].what);
        else if (++t.vanished <= 40) Event("ids: %08X was taken away by the game although I held it (place %d: file %u, number %u)", Short(drop[i].id), drop[i].placed, drop[i].file, drop[i].number);
    }
    InterlockedAdd(&t.given_back, dropped);
}
struct PlacedId {
    Id id;
    uint32_t file, number;
};
inline void TellFiled() {
    Ids& t = g_ids;
    Filings* const p = g_my_filed;
    if (!p) return;
    const LONG stamp = t.places_changed;
    if (stamp == p->stamp) return;
    p->stamp = stamp, ++p->round;
    static PlacedId now[kIds];
    int n = 0;
    Grab(&t.lock);
    for (const IdEntry& e : t.e)
        if (e.what && e.placed == 1) now[n++] = {e.id, e.file, e.number};
    Release(&t.lock);
    static bool is_new[kIds];
    for (int i = 0; i < n; ++i) {
        const PlacedId& e = now[i];
        int slot = FiledSlot(*p, e.id);
        if (slot >= 0 && (p->place[slot].file != e.file || p->place[slot].number != e.number)) FiledOut(p, slot), slot = -1;
        if (slot >= 0) p->seen[slot] = p->round;
        is_new[i] = slot < 0;
    }
    for (int i = 0; i < n; ++i) {
        if (!is_new[i]) continue;
        const PlacedId& e = now[i];
        int slot = -1;
        for (int tries = 0; tries < kFiled && slot < 0; ++tries, p->cursor = (p->cursor + 1) % kFiled)
            if (!p->place[p->cursor].used) slot = p->cursor;
        if (slot < 0) {
            uint32_t oldest = 0;
            for (int k = 0; k < kFiled; ++k)
                if (const uint32_t age = p->round - p->seen[k]; age > oldest) oldest = age, slot = k;
            if (slot < 0) {
                ++p->no_room;
                continue;
            }
            FiledOut(p, slot), ++p->pushed_out;
        }
        p->place[slot].id = e.id, p->place[slot].file = e.file, p->place[slot].number = e.number, p->seen[slot] = p->round;
        FiledIn(p, slot), ++p->told;
    }
}

inline bool GameAddress(uint64_t v, uint64_t* points = nullptr, bool* object = nullptr) {
    const uint64_t lo = reinterpret_cast<uint64_t>(g_echo.base), hi = lo + g_echo.size;
    if (v >= lo && v < hi) {
        if (points) *points = v - lo;
        if (object) *object = false;
        return true;
    }
    if (v < 0x100000000ull || v >= 0x800000000000ull || (v & 7)) return false;
    MEMORY_BASIC_INFORMATION m;
    const DWORD readable = PAGE_READONLY | PAGE_READWRITE | PAGE_WRITECOPY | PAGE_EXECUTE_READ | PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY;
    if (!VirtualQuery(reinterpret_cast<const void*>(v), &m, sizeof(m)) || m.State != MEM_COMMIT || (m.Protect & PAGE_GUARD) || !(m.Protect & readable)) return false;
    const uint64_t type = *reinterpret_cast<const uint64_t*>(v);
    if (type < lo || type >= hi) return false;
    if (points) *points = type - lo;
    if (object) *object = true;
    return true;
}
inline int Addresses(const void* sent, size_t n, LONG* at = nullptr, uint64_t* points = nullptr, bool* object = nullptr) {
    int found = 0;
    for (size_t i = 0; i + 8 <= n; i += 8) {
        if (!GameAddress(Rd<uint64_t>(sent, i), found ? nullptr : points, found ? nullptr : object)) continue;
        if (!found++ && at) *at = static_cast<LONG>(i);
    }
    return found;
}
inline void CheckSent(const void* sent, size_t n, const char* what) {
    InterlockedIncrement(&g_ids.checked);
    LONG at = 0;
    uint64_t points = 0;
    bool object = false;
    const int found = Addresses(sent, n, &at, &points, &object);
    if (!found) return;
    InterlockedAdd(&g_ids.addresses, found);
    if (!InterlockedCompareExchangePointer(&g_ids.where, const_cast<char*>(what), nullptr)) g_ids.where_at = at, g_ids.where_points = points, g_ids.where_object = object;
}

}
