#pragma once

namespace ds2coop {

constexpr int kParcelBytes = 1000, kParcels = 512;
constexpr int kTables = 64, kEntryWords = 128, kElementWords = 40, kMostSlots = 2048;

inline int64_t ToMicro(LONG64 t) { return t / g_echo.freq * 1000000 + t % g_echo.freq * 1000000 / g_echo.freq; }
inline LONG64 FromMicro(int64_t us) { return us / 1000000 * g_echo.freq + us % 1000000 * g_echo.freq / 1000000; }

struct Parcel {
    uint32_t number;
    int bytes;
    bool has;
    LONG64 sent;
    int tries;
    BYTE data[kParcelBytes];
};
struct Courier {
    Parcel *out = nullptr, *in = nullptr;
    uint32_t oldest = 1, next = 1;
    uint32_t open = 1;
    int again = 0, twice = 0, bad = 0;
};
inline bool OpenCourier(Courier* c) {
    auto* both = c->out ? c->out : static_cast<Parcel*>(VirtualAlloc(nullptr, sizeof(Parcel) * kParcels * 2, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
    c->out = both, c->in = both ? both + kParcels : nullptr;
    return both != nullptr;
}
inline void ForgetSent(Courier* c) {
    if (c->out) memset(static_cast<void*>(c->out), 0, sizeof(Parcel) * kParcels);
    c->oldest = c->next = 1;
}
inline void ForgetTaken(Courier* c) {
    if (c->in) memset(static_cast<void*>(c->in), 0, sizeof(Parcel) * kParcels);
    c->open = 1;
}
inline void ForgetCourier(Courier* c) { ForgetSent(c), ForgetTaken(c); }
inline Parcel* NewParcel(Courier* c) {
    if (!OpenCourier(c) || c->next - c->oldest >= kParcels) return nullptr;
    return &c->out[c->next % kParcels];
}
inline void Post(Courier* c, Parcel* p, int bytes) { p->bytes = bytes, p->has = false, p->sent = 0, p->tries = 0, p->number = c->next++; }

inline int PutParcels(Courier* c, LONG64 now, LONG64 again, BYTE* to, int room) {
    if (room < 14 || !OpenCourier(c)) return 0;
    uint64_t ahead = 0;
    for (uint32_t i = 0; i < 64; ++i) ahead |= static_cast<uint64_t>(c->in[(c->open + 1 + i) % kParcels].number == c->open + 1 + i) << i;
    memcpy(to, &c->open, 4), memcpy(to + 4, &ahead, 8);
    int at = 12;
    for (uint32_t n = c->oldest; n != c->next; ++n) {
        Parcel& p = c->out[n % kParcels];
        if (p.has || (p.sent && now - p.sent < (again << (p.tries < 3 ? 0 : p.tries < 5 ? p.tries - 2 : 3)))) continue;
        if (at + 6 + p.bytes + 2 > room) break;
        const uint16_t bytes = static_cast<uint16_t>(p.bytes);
        memcpy(to + at, &bytes, 2), memcpy(to + at + 2, &n, 4), memcpy(to + at + 6, p.data, bytes);
        at += 6 + bytes, c->again += p.sent != 0, p.sent = now, ++p.tries;
    }
    memset(to + at, 0, 2);
    return at + 2;
}
inline int GetParcels(Courier* c, const BYTE* from, int bytes, bool answers = true, bool parcels = true) {
    if (bytes < 14 || !OpenCourier(c)) return 0;
    int end = 12;
    for (;;) {
        if (end + 2 > bytes) return ++c->bad, 0;
        const int n = Rd<uint16_t>(from, end);
        end += 2;
        if (!n) break;
        if (n > kParcelBytes || end + 4 + n > bytes) return ++c->bad, 0;
        end += 4 + n;
    }
    const uint32_t had = Rd<uint32_t>(from, 0);
    if (answers && had - c->oldest > c->next - c->oldest && static_cast<int32_t>(had - c->oldest) > 0) return ++c->bad, 0;
    if (answers && static_cast<int32_t>(had - c->oldest) >= 0) {
        c->oldest = had;
        const uint64_t ahead = Rd<uint64_t>(from, 4);
        for (uint32_t i = 0; i < 64; ++i)
            if ((ahead >> i & 1) && static_cast<int32_t>(c->next - (had + 1 + i)) > 0) c->out[(had + 1 + i) % kParcels].has = true;
    }
    if (!parcels) return end;
    for (int at = 12; const int n = Rd<uint16_t>(from, at); at += 6 + n) {
        const uint32_t number = Rd<uint32_t>(from, at + 2);
        Parcel& p = c->in[number % kParcels];
        if (number - c->open >= kParcels || p.number == number) { ++c->twice; continue; }
        p.bytes = n, memcpy(p.data, from + at + 6, static_cast<size_t>(n)), p.number = number;
    }
    return end;
}
inline void SendSoon(Courier* c) {
    for (uint32_t n = c->oldest; n != c->next; ++n) c->out[n % kParcels].sent = 0, c->out[n % kParcels].tries = 0;
}
inline const Parcel* NextParcel(Courier* c) { return c->in && c->in[c->open % kParcels].number == c->open ? &c->in[c->open % kParcels] : nullptr; }
inline void Opened(Courier* c) { c->in[c->open % kParcels].number = 0, ++c->open; }

struct Field {
    int at, bytes;
    bool time;
};
struct Table {
    BYTE* first;
    int stride, slots;
    const Field* field;
    int fields;
    int path_at, path_each, path_room, count_at;
    bool log;
    bool whole;
    void* with;
    bool (*live)(const Table& t, const BYTE* e, int slot, uint64_t* key);
    LONG (*newest)(const Table& t);
    void (*begin)(const Table& t, BYTE* e);
    bool (*good)(const Table& t, const BYTE* e);
    void (*ready)(const Table& t, BYTE* e, uint64_t key);
    void (*end)(const Table& t, BYTE* e);
    void (*empty)(const Table& t);
};
struct Told {
    uint64_t key;
    bool on;
    bool refused;
    uint32_t word[kEntryWords];
    int count;
    int from;
    uint32_t last[kElementWords];
};
struct Odd {
    BYTE table, what;
    uint32_t slot, count;
    int words, more;
    uint32_t word[kEntryWords], element[kElementWords];
};
struct Tables {
    Table table[kTables] = {};
    int tables = 0;
    Told* told[kTables] = {};
    uint32_t here[kTables] = {};
    uint32_t next[kTables] = {};
    int begun = 0, changed = 0, ended = 0, elements = 0, refused = 0, skipped = 0, parcels = 0;
    int revived = 0;
    int odd_in[kTables] = {}, odds = 0;
    Odd odd[12] = {};
    LONG64 bytes = 0, bits[kTables] = {};
    struct After { uint32_t number, sum; } after[256] = {};
    uint32_t sum = 0, used = 0;
    int twice = 0;
};
inline bool OpenTables(Tables* t) {
    for (int i = 0; i < t->tables; ++i) {
        const Table& a = t->table[i];
        int words = 0;
        for (int k = 0; k < a.fields; ++k) words += (a.field[k].bytes + 3) / 4;
        if (words > kEntryWords || a.path_each > kElementWords * 4 || a.path_each % 4 || a.slots > kMostSlots) return false;
        if (!t->told[i]) t->told[i] = static_cast<Told*>(VirtualAlloc(nullptr, sizeof(Told) * static_cast<size_t>(a.slots), MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
        if (!t->told[i]) return false;
    }
    return true;
}
inline int WordsOf(const Table& t) {
    int n = 0;
    for (int k = 0; k < t.fields; ++k) n += (t.field[k].bytes + 3) / 4;
    return n;
}
inline void TimeOut(void* at) {
    LONG64 v;
    memcpy(&v, at, 8);
    const int64_t us = ToMicro(v);
    memcpy(at, &us, 8);
}
inline void TimeIn(void* at, LONG64 later) {
    int64_t us;
    memcpy(&us, at, 8);
    LONG64 v = us ? FromMicro(us) + later : 0;
    if (us && v < 1) v = 1;
    memcpy(at, &v, 8);
}
inline void Gather(const Table& t, const BYTE* e, uint32_t* out) {
    for (int k = 0; k < t.fields; ++k) {
        const int n = (t.field[k].bytes + 3) / 4;
        out[n - 1] = 0;
        memcpy(out, e + t.field[k].at, static_cast<size_t>(t.field[k].bytes));
        if (t.field[k].time) TimeOut(out);
        out += n;
    }
}
inline void Scatter(const Table& t, const uint32_t* in, BYTE* e, LONG64 later) {
    for (int k = 0; k < t.fields; ++k) {
        uint32_t v[kEntryWords];
        const int n = (t.field[k].bytes + 3) / 4;
        memcpy(v, in, static_cast<size_t>(n) * 4);
        if (t.field[k].time) TimeIn(v, later);
        memcpy(e + t.field[k].at, v, static_cast<size_t>(t.field[k].bytes));
        in += n;
    }
}

enum : uint32_t { kNoMore, kBegin, kChange, kEnd };
struct Change {
    uint32_t what, table, slot;
    uint64_t key;
    uint32_t word[kEntryWords];
    int count, fresh, from;
    uint32_t element[4][kElementWords];
};
template <class S> bool PassChange(S& s, Change& c, const Tables& all, const Told* (*known)(const Tables&, const Change&)) {
    s.Bits(c.what, 2);
    if (!S::writes) c.count = c.fresh = c.from = 0;
    if (s.bad || c.what == kNoMore) return !s.bad;
    s.Bits(c.table, 6), s.Bits(c.slot, 11);
    if (s.bad || c.table >= static_cast<uint32_t>(all.tables) || c.slot >= static_cast<uint32_t>(all.table[c.table].slots)) return s.bad = true, false;
    const Table& t = all.table[c.table];
    if (c.what == kBegin) {
        uint32_t half[2] = {static_cast<uint32_t>(c.key), static_cast<uint32_t>(c.key >> 32)};
        s.Bits(half[0], 32), s.Bits(half[1], 32);
        c.key = static_cast<uint64_t>(half[1]) << 32 | half[0];
    }
    if (c.what == kEnd) return !s.bad;
    static const Told nothing = {};
    const Told* was = c.what == kBegin ? &nothing : known(all, c);
    if (!was->on && c.what == kChange) return s.bad = true, false;
    Words(s, c.word, was->word, WordsOf(t));
    if (t.path_room) {
        Small(s, c.fresh, 3);
        int32_t now = c.count, old = was->count;
        Close(s, &now, &old, 1, 5);
        if (!S::writes) c.count = now;
        if (s.bad || c.fresh > 4 || c.count < was->count || c.count - was->count > c.fresh || c.fresh > c.count || (c.fresh && c.count - c.fresh < was->count - 1)) return s.bad = true, false;
        for (int i = 0; i < c.fresh; ++i) Words(s, c.element[i], i ? c.element[i - 1] : was->last, t.path_each / 4);
    }
    return !s.bad;
}
inline const Told* KnownTo(const Tables& all, const Change& c) { return &all.told[c.table][c.slot]; }

inline bool NewsOf(const Tables& all, int table, int slot, Change* c) {
    const Table& t = all.table[table];
    const BYTE* e = t.first + static_cast<size_t>(slot) * t.stride;
    const Told& was = all.told[table][slot];
    c->table = static_cast<uint32_t>(table), c->slot = static_cast<uint32_t>(slot), c->fresh = c->count = c->from = 0;
    uint64_t key = 0, again = 0;
    const bool live = t.live(t, e, slot, &key);
    if (was.on && (!live || key != was.key)) return c->what = kEnd, true;
    if (!live) return false;
    c->what = was.on ? kChange : kBegin, c->key = key;
    Gather(t, e, c->word);
    bool news = !was.on || memcmp(c->word, was.word, static_cast<size_t>(WordsOf(t)) * 4);
    if (t.path_room) {
        const int have = Rd<int>(e, t.count_at);
        int had = was.on ? was.from + was.count : 0;
        c->from = was.on ? was.from : 0;
        if (have - had > t.path_room / 2) c->from += have - t.path_room / 8 - had, had = have - t.path_room / 8;
        auto element = [&](int i, uint32_t* out) { memcpy(out, e + t.path_at + static_cast<size_t>(i % t.path_room) * t.path_each, static_cast<size_t>(t.path_each)), TimeOut(out); };
        int from = had;
        if (was.on && was.count && had == was.from + was.count && had <= have) {
            element(had - 1, c->element[0]);
            if (memcmp(c->element[0], was.last, static_cast<size_t>(t.path_each))) from = had - 1;
        }
        const int to = have - from > 4 ? from + 4 : have < had ? had : have;
        c->fresh = to - from, c->count = to - c->from;
        for (int i = 0; i < c->fresh; ++i) element(from + i, c->element[i]);
        news = news || c->fresh;
    }
    return news && t.live(t, e, slot, &again) && again == key;
}
inline uint32_t SumOf(const Tables& all, const Change& c) {
    const Told& t = all.told[c.table][c.slot];
    if (!t.on) return 0;
    uint32_t h = 2166136261u ^ (c.table << 16 | c.slot);
    auto add = [&](uint32_t w) { h = (h ^ w) * 16777619u, h ^= h >> 15; };
    add(static_cast<uint32_t>(t.key)), add(static_cast<uint32_t>(t.key >> 32)), add(static_cast<uint32_t>(t.count));
    for (int i = 0, n = WordsOf(all.table[c.table]); i < n; ++i) add(t.word[i]);
    return h;
}
inline void SumAfter(Tables* all, uint32_t number) { all->after[number % 256] = {number, all->sum}; }
inline void Learnt(Tables* all, const Change& c);
inline void Learn(Tables* all, const Change& c) { all->sum ^= SumOf(*all, c), Learnt(all, c), all->sum ^= SumOf(*all, c); }
inline void Learnt(Tables* all, const Change& c) {
    Told& was = all->told[c.table][c.slot];
    if (c.what == kEnd) return void(was.on = false);
    const Table& t = all->table[c.table];
    if (c.what == kBegin) memset(static_cast<void*>(&was), 0, sizeof(was)), was.on = true, was.key = c.key;
    memcpy(was.word, c.word, static_cast<size_t>(WordsOf(t)) * 4);
    was.count = c.count, was.from = c.from;
    if (c.fresh) memcpy(was.last, c.element[c.fresh - 1], static_cast<size_t>(t.path_each));
}
inline void SendTables(Tables* all, Courier* to) {
    if (!OpenTables(all)) return;
    static Change c;
    Parcel* p = nullptr;
    BYTE nothing[1];
    BitsOut s(nothing, 1);
    auto close = [&] {
        if (!p) return;
        uint32_t none = kNoMore;
        s.room = kParcelBytes * 8, s.Bits(none, 2);
        const int bytes = (s.at + 7) / 8;
        Post(to, p, bytes), SumAfter(all, p->number), ++all->parcels, all->bytes += bytes, p = nullptr;
    };
    auto tell = [&]() -> bool {
        for (int go = 0; go < 2; ++go) {
            if (!p) {
                p = NewParcel(to);
                if (!p) return false;
                s = BitsOut(p->data, kParcelBytes), s.room -= 2;
            }
            const int before = s.at;
            BitsOut tried = s;
            if (PassChange(tried, c, *all, KnownTo)) return all->bits[c.table] += tried.at - before, s = tried, Learn(all, c), true;
            for (int bit = before; bit < s.room; ++bit) p->data[bit >> 3] &= static_cast<BYTE>(~(1 << (bit & 7)));
            if (!before) return ++all->refused, true;
            close();
        }
        return true;
    };
    uint32_t newest[kTables] = {};
    for (int i = 0; i < all->tables; ++i)
        if (all->table[i].log) newest[i] = static_cast<uint32_t>(all->table[i].newest(all->table[i]));
    MemoryBarrier();
    for (int i = 0; i < all->tables; ++i) {
        const Table& t = all->table[i];
        if (t.log) {
            const uint32_t have = newest[i], room = static_cast<uint32_t>(t.slots);
            if (!t.whole && have - all->here[i] > room - 8) all->skipped += static_cast<int>(have - all->here[i]), all->here[i] = have;
            for (; all->here[i] != have; ++all->here[i], ++all->next[i]) {
                const BYTE* e = t.first + static_cast<size_t>(all->here[i] % room) * t.stride;
                c.what = kBegin, c.table = static_cast<uint32_t>(i), c.slot = all->next[i] % room, c.key = all->next[i], c.count = c.fresh = c.from = 0;
                Gather(t, e, c.word);
                if (!tell()) return close();
                ++all->begun;
            }
            continue;
        }
        for (int slot = 0; slot < t.slots; ++slot)
            for (int more = 0; more < 40 && NewsOf(*all, i, slot, &c); ++more) {
                if (!tell()) return close();
                ++(c.what == kBegin ? all->begun : c.what == kEnd ? all->ended : all->changed), all->elements += c.fresh;
            }
    }
    close();
}
inline bool TakeParcel(Tables* all, const BYTE* data, int bytes, LONG64 later) {
    if (!OpenTables(all)) return false;
    static Change c;
    BitsIn s(data, bytes);
    for (;;) {
        if (!PassChange(s, c, *all, KnownTo)) return ++all->refused, false;
        if (c.what == kNoMore) return true;
        if (const Table& t = all->table[c.table]; t.log) {
            if (c.what != kBegin || (t.whole && c.key >= static_cast<uint64_t>(t.slots)) || c.key != all->next[c.table] || c.slot != all->next[c.table] % static_cast<uint32_t>(t.slots)) return ++all->refused, false;
            ++all->next[c.table];
        }
        const Table& t = all->table[c.table];
        BYTE* e = t.first + static_cast<size_t>(c.slot) * t.stride;
        const bool known = all->told[c.table][c.slot].on;
        if (c.what == kEnd) {
            if (known) t.end(t, e), ++all->ended;
            if (!BrokenOnPurpose(kBreakSum)) Learn(all, c);
            continue;
        }
        if (c.what == kBegin) {
            if (known && !t.log) t.end(t, e);
            t.begin(t, e);
        }
        Learn(all, c);
        Scatter(t, c.word, e, later);
        for (int i = 0; i < c.fresh; ++i) {
            BYTE* to = e + t.path_at + static_cast<size_t>((c.count - c.fresh + i) % t.path_room) * t.path_each;
            memcpy(to, c.element[i], static_cast<size_t>(t.path_each)), TimeIn(to, later);
        }
        if (t.path_room) memcpy(e + t.count_at, &c.count, 4);
        if (!t.good(t, e)) {
            ++all->refused, ++all->odd_in[c.table];
            if (all->odds < static_cast<int>(ARRAYSIZE(all->odd))) {
                Odd& o = all->odd[all->odds++];
                o.table = static_cast<BYTE>(c.table), o.what = static_cast<BYTE>(c.what), o.slot = c.slot, o.count = c.count, o.words = WordsOf(t), o.more = c.fresh ? t.path_each / 4 : 0;
                memcpy(o.word, c.word, static_cast<size_t>(o.words) * 4);
                if (c.fresh) memcpy(o.element, c.element[c.fresh - 1], static_cast<size_t>(o.more) * 4);
            }
            t.end(t, e);
            if (t.log) t.ready(t, e, c.key);
            else if (!t.path_room) all->told[c.table][c.slot].refused = true;
            continue;
        }
        if (c.what == kBegin) t.ready(t, e, c.key), ++all->begun;
        else ++all->changed;
        if (Told& was = all->told[c.table][c.slot]; c.what != kBegin && was.refused) was.refused = false, t.ready(t, e, was.key), ++all->revived;
        all->elements += c.fresh;
    }
}
inline void ForgetTables(Tables* all, bool playing) {
    all->sum = all->used = 0, memset(all->after, 0, sizeof(all->after));
    for (int i = 0; i < all->tables; ++i) {
        const Table& t = all->table[i];
        for (int k = 0; all->told[i] && k < t.slots; ++k) {
            if (playing && !t.log && all->told[i][k].on) t.end(t, t.first + static_cast<size_t>(k) * t.stride);
            all->told[i][k].on = false;
        }
        all->next[i] = 0;
        if (t.log && playing) t.empty(t);
        if (t.log && !playing) all->here[i] = t.whole ? 0 : static_cast<uint32_t>(t.newest(t));
    }
}
}
