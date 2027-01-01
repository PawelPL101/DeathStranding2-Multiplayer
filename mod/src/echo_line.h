#pragma once
#include "echo_tables.h"

namespace ds2coop {

constexpr int kPacketMost = 1200, kHeader = 51, kHelloBytes = 45, kPiece = 1100;
constexpr uint32_t kLineMagic = 0x32433244;
constexpr int64_t kSecond = 1000000;
constexpr int64_t kHelloEvery = kSecond / 4, kQuiet = kSecond / 20;
constexpr int64_t kSilence = 6 * kSecond;
constexpr int64_t kInTime = 20000;
constexpr int kAssembling = 8, kWaiting = 32, kBuckets = 16;

enum : BYTE { kData = 1, kHello, kBye, kWhoHosts, kIHost };
enum : BYTE { kHasPiece = 1, kHasParcels = 2 };
enum class LineState { Calling, Open, Closed };
enum : uint32_t {
    kWordHere = 1u << 16,
    kWordScene = 1u << 17,
    kWordMoving = 1u << 18,
    kWordStands = 1u << 19,
    kWordNoSteps = 1u << 20,
    kWordEarsShift = 21,
};
enum class LineEnd { None, Silent, Left, OtherGame, OtherMod, Nonsense };

inline uint64_t SipHash(uint64_t k0, uint64_t k1, const BYTE* p, size_t n) {
    uint64_t v0 = k0 ^ 0x736f6d6570736575ull, v1 = k1 ^ 0x646f72616e646f6dull, v2 = k0 ^ 0x6c7967656e657261ull, v3 = k1 ^ 0x7465646279746573ull;
    auto rounds = [&](int count) {
        while (count--) {
            v0 += v1, v1 = _rotl64(v1, 13) ^ v0, v0 = _rotl64(v0, 32);
            v2 += v3, v3 = _rotl64(v3, 16) ^ v2;
            v0 += v3, v3 = _rotl64(v3, 21) ^ v0;
            v2 += v1, v1 = _rotl64(v1, 17) ^ v2, v2 = _rotl64(v2, 32);
        }
    };
    const size_t whole = n / 8 * 8;
    for (size_t i = 0; i < whole; i += 8) {
        uint64_t m;
        memcpy(&m, p + i, 8);
        v3 ^= m, rounds(2), v0 ^= m;
    }
    uint64_t last = static_cast<uint64_t>(n) << 56;
    for (size_t i = whole; i < n; ++i) last |= static_cast<uint64_t>(p[i]) << (8 * (i - whole));
    v3 ^= last, rounds(2), v0 ^= last;
    v2 ^= 0xFF, rounds(4);
    return v0 ^ v1 ^ v2 ^ v3;
}

struct LineId {
    uint64_t game, mod;
    uint64_t mark;
};
struct Assembly {
    uint32_t number;
    int pieces, last_bytes;
    uint64_t got;
    BYTE data[kPackedMost];
};
struct Bucket {
    int64_t when, trip, later;
};
struct Line {
    LineId me = {};
    uint64_t his_mark = 0;
    LineState state = LineState::Calling;
    LineEnd end = LineEnd::None;
    void (*out)(void* with, const BYTE* packet, int bytes) = nullptr;
    void* with = nullptr;
    int64_t last_hello = 0, last_out = 0, last_in = 0, opened = 0;
    bool owes = false;
    uint32_t number = 0, round = 1;
    uint32_t my_word = 0;
    Packer packer;
    Tables mine;
    Courier courier;
    int64_t due = 0, weak_until = 0;
    uint32_t newest = 0, his_round = 1;
    uint64_t seen = 0;
    int64_t his_sent = 0, his_sent_at = 0;
    uint32_t his_word = 0, his_round_seen = 0;
    int64_t his_word_at = 0;
    Unpacker unpacker;
    Assembly* assembly = nullptr;
    Tables his;
    uint32_t waiting[kWaiting] = {};
    int64_t delay = kSecond / 10;
    uint32_t shown = 0;
    int64_t shown_time = 0;
    Bucket bucket[kBuckets] = {};
    int samples = 0;
    bool ready = false;
    double later = 0;
    int64_t steered = 0, trip = 0, worst_trip = 0, uneven = 0;
    int64_t counted_at = 0;
    uint32_t counted_from = 0, counted = 0;
    int loss = 0, his_loss = 0;
    int restarts = 0;
    int64_t restarts_from = 0;
    int packets_out = 0, packets_in = 0, refused = 0, twice = 0, moments_out = 0, moments_in = 0, skipped = 0, late = 0, off_time = 0, started_over = 0, asked_again = 0, own_hello = 0;
    int senseless = 0;
    int64_t senseless_from = 0;
    int asked_for_senseless = 0;
    bool start_over = false;
    LONG64 bytes_out = 0;
};

inline void FreshLine(Line* l) {
    static Line blank;
    auto wipe = [](auto* at, size_t n) { if (at) memset(static_cast<void*>(at), 0, n); };
    wipe(l->assembly, sizeof(Assembly) * kAssembling), wipe(l->packer.kept, sizeof(PackedMoment) * kMoments), wipe(l->unpacker.kept, sizeof(PackedMoment) * kMoments);
    blank.assembly = l->assembly, blank.packer.kept = l->packer.kept, blank.unpacker.kept = l->unpacker.kept, blank.courier.out = l->courier.out, blank.courier.in = l->courier.in;
    memcpy(blank.mine.told, l->mine.told, sizeof(blank.mine.told)), memcpy(blank.his.told, l->his.told, sizeof(blank.his.told));
    memcpy(static_cast<void*>(l), &blank, sizeof(blank));
    ForgetCourier(&l->courier);
}
inline bool OpenLine(Line* l, const LineId& me, const TableSet& recorded, const TableSet& played, int64_t now, void (*out)(void*, const BYTE*, int), void* with) {
    if (!me.mark || !out) return false;
    if (!l->assembly) l->assembly = static_cast<Assembly*>(VirtualAlloc(nullptr, sizeof(Assembly) * kAssembling, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
    if (!l->assembly) return false;
    l->me = me, l->out = out, l->with = with, l->last_hello = now - kHelloEvery, l->last_in = now;
    SetTables(&l->mine, recorded), SetTables(&l->his, played);
    if (!OpenTables(&l->mine) || !OpenTables(&l->his) || !OpenCourier(&l->courier)) return false;
    ForgetTables(&l->mine, false), ForgetTables(&l->his, true);
    return true;
}
inline void CloseLine(Line* l, LineEnd why) {
    if (l->state == LineState::Closed) return;
    l->state = LineState::Closed, l->end = why;
}

inline uint64_t CheckOf(BYTE* packet, int bytes, uint64_t from, uint64_t to) {
    memset(packet + 1, 0, 8);
    return SipHash(from, to, packet, static_cast<size_t>(bytes));
}
inline void SendPacket(Line* l, BYTE* packet, int bytes, int64_t now, uint64_t from, uint64_t to) {
    const uint64_t check = CheckOf(packet, bytes, from, to);
    memcpy(packet + 1, &check, 8);
    ++l->packets_out, l->bytes_out += bytes, l->last_out = now;
    l->out(l->with, packet, bytes);
}
inline void SendHello(Line* l, int64_t now) {
    BYTE p[kHelloBytes] = {kHello};
    memcpy(p + 9, &kLineMagic, 4), memcpy(p + 13, &l->me.game, 8), memcpy(p + 21, &l->me.mod, 8), memcpy(p + 29, &l->me.mark, 8), memcpy(p + 37, &l->his_mark, 8);
    l->last_hello = now;
    SendPacket(l, p, sizeof(p), now, kLineMagic, 0);
}
inline int HelloFit(const Line* l, const BYTE* packet, int bytes) {
    BYTE p[kHelloBytes];
    if (bytes != kHelloBytes || packet[0] != kHello) return 0;
    memcpy(p, packet, kHelloBytes);
    const uint64_t check = Rd<uint64_t>(p, 1);
    if (check != CheckOf(p, bytes, kLineMagic, 0) || Rd<uint32_t>(p, 9) != kLineMagic) return 0;
    const uint64_t mark = Rd<uint64_t>(p, 29);
    if (!mark || mark == l->me.mark) return 0;
    return Rd<uint64_t>(p, 13) != l->me.game ? 2 : Rd<uint64_t>(p, 21) != l->me.mod ? 3 : 1;
}
inline void LeaveLine(Line* l, int64_t now) {
    for (int i = 0; l->state == LineState::Open && i < 3; ++i) {
        BYTE p[16] = {kBye};
        SendPacket(l, p, sizeof(p), now, l->me.mark, l->his_mark);
    }
    CloseLine(l, LineEnd::Left);
}
inline bool SendData(Line* l, int64_t now, const BYTE* piece, int piece_bytes, uint32_t moment, int index, int pieces, bool anyway) {
    BYTE p[kPacketMost];
    int at = kHeader;
    BYTE flags = 0;
    if (piece) {
        const uint16_t n = static_cast<uint16_t>(piece_bytes);
        memcpy(p + at, &moment, 4), p[at + 4] = static_cast<BYTE>(index), p[at + 5] = static_cast<BYTE>(pieces), memcpy(p + at + 6, &n, 2), memcpy(p + at + 8, piece, n);
        at += 8 + n, flags |= kHasPiece;
    }
    const int64_t again = l->trip + l->trip / 4 + 40000;
    const int parcels = PutParcels(&l->courier, now, again, p + at, kPacketMost - at);
    if (!piece && parcels <= 14 && !anyway) return false;
    if (parcels) at += parcels, flags |= kHasParcels;
    const uint32_t number = ++l->number, held = static_cast<uint32_t>(now - l->his_sent_at), moments = l->unpacker.newest;
    p[0] = kData;
    memcpy(p + 9, &number, 4), memcpy(p + 13, &l->round, 4), memcpy(p + 17, &l->his_round, 4), memcpy(p + 21, &now, 8), memcpy(p + 29, &l->his_sent, 8), memcpy(p + 37, &held, 4), memcpy(p + 41, &moments, 4);
    p[45] = flags, p[46] = static_cast<BYTE>(l->loss);
    memcpy(p + 47, &l->my_word, 4);
    l->owes = false;
    SendPacket(l, p, at, now, l->me.mark, l->his_mark);
    return true;
}
struct NewMoment {
    const PoseRecord* pose;
    const Frame* frame;
    const GroundNote* ground;
    int64_t time;
};
inline void StepLine(Line* l, int64_t now, const NewMoment* moment) {
    if (l->state == LineState::Calling) {
        if (now - l->last_hello >= kHelloEvery) SendHello(l, now);
        return;
    }
    if (l->state != LineState::Open) return;
    if (now - l->last_in > kSilence) return CloseLine(l, LineEnd::Silent);
    const bool weak = now < l->weak_until, quiet = now - l->last_in > kSecond / 2;
    SendTables(&l->mine, &l->courier);
    bool sent = false;
    if (moment && now >= l->due) {
        static BYTE whole[kPackedMost];
        const bool alone = !l->packer.known || l->packer.next - l->packer.known >= kMoments;
        const int64_t gap = alone ? kSecond / (weak ? 4 : 10) : kSecond / (weak ? 30 : 60) - 600;
        l->due = now - l->due < gap ? l->due + gap : now + gap;
        const int bytes = Pack(&l->packer, *moment->pose, *moment->frame, *moment->ground, moment->time, whole, sizeof(whole));
        const int pieces = (bytes + kPiece - 1) / kPiece;
        for (int i = 0; i < pieces; ++i) sent = SendData(l, now, whole + i * kPiece, i + 1 < pieces ? kPiece : bytes - i * kPiece, l->packer.next - 1, i, pieces, true);
        l->moments_out += bytes != 0;
    }
    const int most = quiet ? now - l->last_out >= kSecond / 10 : weak ? 2 : 6;
    for (int i = 0; i < most && SendData(l, now, nullptr, 0, 0, 0, 0, false); ++i) sent = true;
    if (!sent && (now - l->last_out >= kQuiet || (l->owes && now - l->last_out >= kQuiet / 4))) SendData(l, now, nullptr, 0, 0, 0, 0, true);
}

inline void KeepLine(Line* l, int64_t now) {
    if (l->state == LineState::Calling && now - l->last_hello >= kHelloEvery) SendHello(l, now);
    if (l->state == LineState::Open && now - l->last_out >= kQuiet) SendData(l, now, nullptr, 0, 0, 0, 0, true);
}

inline bool MayAskAgain(const Line& l) { return l.state == LineState::Open && l.his_round_seen == l.his_round; }
inline void AskAgain(Line* l) {
    ++l->his_round, ++l->asked_again;
    ForgetTables(&l->his, true), ForgetTaken(&l->courier);
    if (l->unpacker.kept) memset(static_cast<void*>(l->unpacker.kept), 0, sizeof(PackedMoment) * kMoments);
    l->unpacker.newest = 0;
    memset(l->waiting, 0, sizeof(l->waiting));
    for (int i = 0; i < kAssembling; ++i) l->assembly[i].number = 0;
}
inline void StartOver(Line* l, int64_t now) {
    AskAgain(l), ++l->started_over;
    if (now - l->restarts_from > 60 * kSecond) l->restarts = 0, l->restarts_from = now;
    if (++l->restarts >= 10) CloseLine(l, LineEnd::Nonsense);
}
constexpr int kSenseless = 3;
inline bool Senseless(Line* l, int64_t now) {
    if (now - l->senseless_from > kSecond) l->senseless = 0, l->senseless_from = now;
    if (++l->senseless < kSenseless || !MayAskAgain(*l)) return false;
    return l->senseless = 0, true;
}
inline void SteerClock(Line* l, int64_t now, int64_t sent, int64_t echo, uint32_t held) {
    const int64_t trip = now - echo - held;
    if (!echo || trip < 0 || trip > 5 * kSecond) return;
    const int64_t later = ((echo - (sent - held)) + (now - sent)) / 2;
    Bucket& b = l->bucket[now / (kSecond / 2) % kBuckets];
    if (now - b.when >= kSecond / 2 || !b.when || trip < b.trip) b = {now / (kSecond / 2) * (kSecond / 2) + 1, trip, later};
    const Bucket* best = &b;
    for (const Bucket& one : l->bucket)
        if (one.when && now - one.when < kBuckets * kSecond / 2 && one.trip < best->trip) best = &one;
    ++l->samples;
    if (trip > l->worst_trip) l->worst_trip = trip;
    const int64_t off_by = trip > l->trip ? trip - l->trip : l->trip - trip;
    if (l->trip) l->uneven += ((off_by < kSecond / 4 ? off_by : kSecond / 4) - l->uneven) / 32;
    l->trip = l->trip ? l->trip + (trip - l->trip) / 16 : trip;
    if (trip > best->trip + 200000 && l->trip > best->trip + 150000) l->weak_until = now + 10 * kSecond;
    if (!l->ready) {
        if (l->samples >= 10 && now - l->opened >= 3 * kSecond / 10) l->ready = true, l->later = static_cast<double>(best->later);
    } else {
        const double dt = static_cast<double>(now - l->steered) / kSecond, off = static_cast<double>(best->later) - l->later;
        double by = off * (dt < 1 ? dt : 1) / 5;
        const double most = 20000 * (dt < 1 ? dt : 1);
        by = by > most ? most : by < -most ? -most : by;
        l->later += by;
    }
    l->steered = now;
}
inline void CountLoss(Line* l, int64_t now) {
    ++l->counted;
    if (!l->counted_at) l->counted_at = now, l->counted_from = l->newest, l->counted = 0;
    if (now - l->counted_at < kSecond) return;
    const uint32_t there = l->newest - l->counted_from;
    l->loss = there > l->counted && there ? static_cast<int>(100 - 100ull * l->counted / there) : 0;
    l->counted_at = now, l->counted_from = l->newest, l->counted = 0;
}
inline void TakeMoment(Line* l, const BYTE* whole, int bytes) {
    const PackedMoment* m = Unpack(&l->unpacker, whole, bytes);
    if (!m) return;
    ++l->moments_in;
    if (m->number <= l->shown) return void(++l->late);
    int place = 0;
    for (int i = 0; i < kWaiting; ++i) {
        if (!l->waiting[i]) { place = i; break; }
        if (l->waiting[i] < l->waiting[place]) place = i;
    }
    l->waiting[place] = m->number;
}
inline bool TakePiece(Line* l, const BYTE* p, int bytes, int* used) {
    if (bytes < 8) return false;
    const uint32_t number = Rd<uint32_t>(p, 0);
    const int index = p[4], pieces = p[5], n = Rd<uint16_t>(p, 6);
    const bool last = index + 1 == pieces;
    if (!number || !pieces || pieces > (kPackedMost + kPiece - 1) / kPiece || index >= pieces || !n || n > kPiece || (!last && n != kPiece) || index * kPiece + n > kPackedMost || 8 + n > bytes) return false;
    *used = 8 + n;
    if (pieces == 1) return TakeMoment(l, p + 8, n), true;
    Assembly& a = l->assembly[number % kAssembling];
    if (a.number > number) return true;
    if (a.number < number) a.number = number, a.pieces = pieces, a.got = 0, a.last_bytes = 0;
    if (a.pieces != pieces) return false;
    memcpy(a.data + index * kPiece, p + 8, static_cast<size_t>(n));
    a.got |= 1ull << index;
    if (last) a.last_bytes = n;
    if (a.got == (1ull << pieces) - 1) TakeMoment(l, a.data, (pieces - 1) * kPiece + a.last_bytes), a.got = 0;
    return true;
}
inline bool NewPacket(Line* l, uint32_t number) {
    if (!number) return false;
    if (number > l->newest) {
        const uint32_t by = number - l->newest;
        l->seen = by < 64 ? (l->seen << by) | 1ull << (by - 1) : by == 64 ? 1ull << 63 : 0;
        l->newest = number;
        return true;
    }
    const uint32_t back = l->newest - number;
    if (!back || back > 64 || (l->seen >> (back - 1) & 1)) return false;
    l->seen |= 1ull << (back - 1);
    return true;
}
inline void HearHello(Line* l, const BYTE* p, int64_t now) {
    if (Rd<uint32_t>(p, 9) != kLineMagic) return void(++l->refused);
    const uint64_t game = Rd<uint64_t>(p, 13), mod = Rd<uint64_t>(p, 21), mark = Rd<uint64_t>(p, 29), knows = Rd<uint64_t>(p, 37);
    if (!mark || mark == l->me.mark) return void((++l->refused, l->own_hello += mark == l->me.mark));
    const bool fits = game == l->me.game && mod == l->me.mod;
    if (l->state == LineState::Open && fits && mark != l->his_mark && now - l->last_in > kSecond) return CloseLine(l, LineEnd::Left);
    if (l->state == LineState::Closed && !fits && (l->end == LineEnd::OtherGame || l->end == LineEnd::OtherMod) && now - l->last_hello >= kHelloEvery) SendHello(l, now);
    if (l->state != LineState::Calling) return;
    l->last_in = now;
    if (!fits) return SendHello(l, now), CloseLine(l, game != l->me.game ? LineEnd::OtherGame : LineEnd::OtherMod);
    const bool fresh = l->his_mark != mark;
    l->his_mark = mark;
    if (knows == l->me.mark) l->state = LineState::Open, l->opened = now;
    else if (fresh) SendHello(l, now);
}
inline bool TakePacket(Line* l, const BYTE* packet, int bytes, int64_t now) {
    BYTE p[kPacketMost];
    if (bytes < 9 || bytes > kPacketMost) return ++l->refused, false;
    memcpy(p, packet, static_cast<size_t>(bytes));
    const BYTE kind = p[0];
    const uint64_t check = Rd<uint64_t>(p, 1);
    if (kind == kHello) {
        if (bytes != kHelloBytes || check != CheckOf(p, bytes, kLineMagic, 0)) return ++l->refused, false;
        return HearHello(l, p, now), true;
    }
    if (l->state == LineState::Closed || !l->his_mark || (kind == kData ? bytes < kHeader : kind != kBye || bytes != 16) || check != CheckOf(p, bytes, l->his_mark, l->me.mark)) return ++l->refused, false;
    if (kind == kBye) return l->last_in = now, CloseLine(l, LineEnd::Left), true;
    if (!NewPacket(l, Rd<uint32_t>(p, 9))) return ++l->twice, false;
    if (l->state == LineState::Calling) l->state = LineState::Open, l->opened = now;
    if (now - l->last_in > kSecond / 2) SendSoon(&l->courier);
    ++l->packets_in, l->last_in = now, l->owes = true;
    const uint32_t his_round = Rd<uint32_t>(p, 13), wants = Rd<uint32_t>(p, 17);
    const int64_t sent = Rd<int64_t>(p, 21);
    if (Rd<uint32_t>(p, 9) == l->newest) l->his_sent = sent, l->his_sent_at = now, l->his_word = Rd<uint32_t>(p, 47), l->his_word_at = now, l->his_round_seen = his_round;
    CountLoss(l, now), SteerClock(l, now, sent, Rd<int64_t>(p, 29), Rd<uint32_t>(p, 37));
    l->his_loss = p[46] > 100 ? 100 : p[46];
    if (l->his_loss >= 10) l->weak_until = now + 10 * kSecond;
    if (wants == l->round + 1) {
        l->round = wants, l->packer.known = 0;
        ForgetTables(&l->mine, false), ForgetSent(&l->courier);
    }
    const bool answers = wants == l->round, content = his_round == l->his_round;
    if (answers) Arrived(&l->packer, Rd<uint32_t>(p, 41));
    int at = kHeader;
    if (p[45] & kHasPiece) {
        int used = 0;
        if (bytes - at < 8) return ++l->refused, true;
        if (content) {
            const int senseless = l->unpacker.bad;
            if (!TakePiece(l, p + at, bytes - at, &used)) return ++l->refused, true;
            if (l->unpacker.bad != senseless && Senseless(l, now)) return l->start_over = true, true;
        } else {
            used = 8 + Rd<uint16_t>(p, at + 6);
            if (at + used > bytes) return ++l->refused, true;
        }
        at += used;
    }
    if (p[45] & kHasParcels) GetParcels(&l->courier, p + at, bytes - at, answers, content);
    return true;
}
#ifdef DS2COOP_HIDDEN
inline volatile size_t g_audit[4] = {};
#endif
constexpr int kParcelsAStep = 64;
template <class Show>
inline void ReadLine(Line* l, int64_t now, Show&& show) {
#ifdef DS2COOP_HIDDEN
    g_audit[0] = reinterpret_cast<size_t>(l->mine.after), g_audit[1] = reinterpret_cast<size_t>(l->his.after), g_audit[2] = reinterpret_cast<size_t>(&l->his.twice), g_audit[3] = reinterpret_cast<size_t>(&l->his.used);
#endif
    if (l->start_over) {
        l->start_over = false;
        if (MayAskAgain(*l)) ++l->asked_for_senseless, StartOver(l, now);
        return;
    }
    if (l->state != LineState::Open || !l->ready) return;
    const int64_t later = static_cast<int64_t>(l->later);
    for (int opened = 0; opened < kParcelsAStep; ++opened) {
        const Parcel* p = NextParcel(&l->courier);
        if (!p) break;
        for (int go = 0; go < (BrokenOnPurpose(kBreakTwice) ? 2 : 1); ++go) {
            if (p->number <= l->his.used) ++l->his.twice;
            l->his.used = p->number;
            if (!TakeParcel(&l->his, p->data, p->bytes, FromMicro(later))) return StartOver(l, now);
        }
        SumAfter(&l->his, p->number);
        Opened(&l->courier);
    }
    for (;;) {
        int first = -1;
        for (int i = 0; i < kWaiting; ++i)
            if (l->waiting[i] && (first < 0 || l->waiting[i] < l->waiting[first])) first = i;
        if (first < 0) return;
        const uint32_t number = l->waiting[first];
        if (l->shown && number != l->shown + 1 && l->shown_time > now - l->delay + kInTime) return;
        const PackedMoment& m = l->unpacker.kept[number % kMoments];
        const bool there = m.number == number;
        if (l->shown && number > l->shown + 1) l->skipped += static_cast<int>(number - l->shown - 1);
        l->shown = number, l->waiting[first] = 0;
        if (!there) { ++l->skipped; continue; }
        const int64_t when = m.time + later;
        if (when <= l->shown_time || when > now + kSecond / 4 || when < now - 5 * kSecond) { ++l->off_time; continue; }
        l->shown_time = when;
        show(m, when);
    }
}
}
