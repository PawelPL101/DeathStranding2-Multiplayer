#include "../src/echo_line.h"

struct LnNet {
    const char* name;
    int way, jitter, loss, twice, damaged, cut, delay;
};
struct LnPacket { int64_t at; int bytes; BYTE data[kPacketMost]; };
struct LnPc {
    Line* line;
    TableSet mine, his;
    LnPacket* wire;
    LnPc* other;
    const LnNet* net;
    int64_t clock, next_step;
    double speed;
    int step, item_id, gear;
    bool alive, plays;
    int shown;
    const char* wrong;
    int64_t last_when, worst_turned;
    int steps, starved;
    PackedMoment* sent;
};
constexpr int kLnWire = 4096;
static int64_t g_ln_now;
static int g_ln_spoil = 0;
static int64_t LnClock(const LnPc& p, int64_t t) { return p.clock + static_cast<int64_t>(static_cast<double>(t) * p.speed); }
static void LnOut(void* with, const BYTE* packet, int bytes) {
    LnPc& from = *static_cast<LnPc*>(with);
    LnPc& to = *from.other;
    const LnNet& n = *from.net;
    auto chance = [](int percent) { return static_cast<int>(PkAny() % 1000) < percent * 10; };
    if (chance(n.loss)) return;
    for (int copies = chance(n.twice) ? 2 : 1; copies--;)
        for (int i = 0; i < kLnWire; ++i) {
            LnPacket& w = to.wire[i];
            if (w.at) continue;
            w.at = g_ln_now + n.way * 1000 + (n.jitter ? PkAny() % static_cast<uint32_t>(n.jitter * 1000) : 0), w.bytes = bytes;
            memcpy(w.data, packet, static_cast<size_t>(bytes));
            if (chance(n.damaged)) w.data[PkAny() % static_cast<uint32_t>(bytes)] ^= static_cast<BYTE>(1 << PkAny() % 8);
            if (chance(n.cut)) w.bytes = static_cast<int>(PkAny() % static_cast<uint32_t>(bytes));
            break;
        }
}
static TableSet LnTables() {
    static LsSide any;
    LsMake(&any);
    return any.set;
}
static void LnMeet(LnPc* a, LnPc* b, const LnNet* net, uint64_t seed) {
    LnPc* const pc[2] = {a, b};
    for (int i = 0; i < 2; ++i) {
        LnPc& p = *pc[i];
        auto get = [](size_t n) { return VirtualAlloc(nullptr, n, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE); };
        if (!p.line) p.line = static_cast<Line*>(get(sizeof(Line))), p.wire = static_cast<LnPacket*>(get(sizeof(LnPacket) * kLnWire)), p.sent = static_cast<PackedMoment*>(get(sizeof(PackedMoment) * kMoments)), p.mine = LnTables(), p.his = LnTables();
        for (int k = 0; k < kLnWire; ++k) p.wire[k].at = 0;
        Line fresh;
        fresh.assembly = p.line->assembly, fresh.packer.kept = p.line->packer.kept, fresh.unpacker.kept = p.line->unpacker.kept, fresh.courier.out = p.line->courier.out, fresh.courier.in = p.line->courier.in;
        memcpy(fresh.mine.told, p.line->mine.told, sizeof(fresh.mine.told)), memcpy(fresh.his.told, p.line->his.told, sizeof(fresh.his.told));
        if (fresh.assembly) memset(static_cast<void*>(fresh.assembly), 0, sizeof(Assembly) * kAssembling);
        if (fresh.packer.kept) memset(static_cast<void*>(fresh.packer.kept), 0, sizeof(PackedMoment) * kMoments);
        if (fresh.unpacker.kept) memset(static_cast<void*>(fresh.unpacker.kept), 0, sizeof(PackedMoment) * kMoments);
        ForgetCourier(&fresh.courier);
        memcpy(static_cast<void*>(p.line), &fresh, sizeof(fresh));
        p.other = pc[!i], p.net = net, p.clock = i ? 9123456789ll : 77000000ll, p.speed = i ? 1.0001 : 1.0, p.next_step = g_ln_now + 1000 + i * 7000, p.gear = 4 + i * 3, p.alive = p.plays = true;
        p.shown = 0, p.wrong = nullptr, p.last_when = p.worst_turned = 0, p.item_id = 100000 * (i + 1);
        p.steps = p.starved = 0;
        memset(static_cast<void*>(p.mine.steps), 0, sizeof(Steps)), memset(static_cast<void*>(p.mine.sounds), 0, sizeof(SoundNote) * kNotes), memset(static_cast<void*>(p.mine.effects), 0, sizeof(Effect) * kEffects);
        memset(static_cast<void*>(p.mine.moves), 0, sizeof(FxNote) * kFx), memset(static_cast<void*>(p.mine.pieces), 0, sizeof(Piece) * kPieces);
        p.line->delay = net->delay * 1000;
        const LineId id = {0x1108900, 0x26, seed * 2 + 1 + static_cast<uint64_t>(i)};
        OpenLine(p.line, id, p.mine, p.his, LnClock(p, g_ln_now), LnOut, &p);
    }
}
static int64_t LnTruth(const LnPc& p) {
    return LnClock(p, g_ln_now) - LnClock(*p.other, g_ln_now);
}
static void LnShow(LnPc& p, const PackedMoment& m, int64_t when) {
    const PackedMoment& was = p.other->sent[m.number % kMoments];
    ++p.shown;
    if (when <= p.last_when) p.wrong = "not in order";
    p.last_when = when;
    if (was.number != m.number) return;
    if (was.time != m.time || was.items != m.items || was.joints != m.joints || memcmp(was.at, m.at, sizeof(m.at)) || memcmp(was.word, m.word, sizeof(m.word)) ||
        memcmp(was.joint, m.joint, sizeof(m.joint[0]) * static_cast<size_t>(kJoints + m.joints))) p.wrong = "another moment";
    const int64_t off = _abs64(when - m.time - LnTruth(p));
    if (off > p.worst_turned) p.worst_turned = off;
}
static LONG64 g_ln_ticks = 0, g_ln_steps = 0;
struct LnTime {
    LONG64 from = Ticks();
    ~LnTime() { g_ln_ticks += Ticks() - from; }
    static LONG64 Ticks() {
        LARGE_INTEGER t;
        QueryPerformanceCounter(&t);
        return t.QuadPart;
    }
};
static void LnRun(LnPc* a, LnPc* b, int ms) {
    static PkOne one;
    for (const int64_t end = g_ln_now + ms * 1000ll; g_ln_now < end; g_ln_now += 500)
        for (LnPc* p : {a, b}) {
            const int64_t now = LnClock(*p, g_ln_now);
            for (int i = 0; i < kLnWire; ++i) {
                LnPacket& w = p->wire[i];
                if (!w.at || w.at > g_ln_now) continue;
                const LnTime time;
                if (p->alive) TakePacket(p->line, w.data, w.bytes, now);
                w.at = 0;
            }
            if (g_ln_now < p->next_step) continue;
            p->next_step += 16667;
            if (!p->alive) continue;
            {
                const LnTime time;
                ReadLine(p->line, now, [&](const PackedMoment& m, int64_t when) { LnShow(*p, m, when); });
            }
            ++g_ln_steps;
            if (p->line->ready && p->shown > 30) ++p->steps, p->starved += p->last_when < now - p->line->delay;
            ++p->step;
            if (p->plays) LsLive(p->mine, now * 10, p->step, &p->item_id);
            PkMake(&one, p->step, p->gear + p->step / 100 % 3);
            const NewMoment moment = {&one.r, &one.f, &one.g, now};
            const uint32_t next = p->line->packer.next;
            {
                const LnTime time;
                StepLine(p->line, now, p->plays ? &moment : nullptr);
            }
            if (p->line->packer.next != next) memcpy(static_cast<void*>(&p->sent[next % kMoments]), &p->line->packer.kept[next % kMoments], sizeof(PackedMoment));
        }
}
static const char* LnSame(LnPc& a, LnPc& b) {
    a.plays = b.plays = false;
    for (int i = 0; i < 100 && (a.line->courier.oldest != a.line->courier.next || b.line->courier.oldest != b.line->courier.next || i < 4); ++i) LnRun(&a, &b, 100);
    const char* wrong = a.wrong ? a.wrong : b.wrong;
    if (!wrong) wrong = LsDiffer(a.mine, b.his, LnTruth(b) * 10);
    if (!wrong) wrong = LsDiffer(b.mine, a.his, LnTruth(a) * 10);
    a.plays = b.plays = true;
    return wrong;
}

static void LineRehearsal() {
    const LONG64 freq = g_echo.freq;
    g_echo.freq = 10000000, g_pk_seed = 11, g_ln_now = 1000000;
    BYTE key[16], text[15];
    for (int i = 0; i < 16; ++i) key[i] = static_cast<BYTE>(i);
    memcpy(text, key, 15);
    Check(SipHash(Rd<uint64_t>(key, 0), Rd<uint64_t>(key, 8), text, 15) == 0xa129ca6149be45e5ull, "line: the check gives the number in its inventors' paper");

    static LnPc a, b;
    const LnNet nets[] = {{"at home", 1, 1, 0, 0, 0, 0, 50}, {"good internet", 20, 8, 1, 0, 0, 0, 100}, {"poor internet", 60, 40, 5, 2, 0, 0, 180}, {"awful internet", 100, 100, 20, 5, 2, 2, 350}};
    uint64_t seed = 100;
    for (const LnNet& net : nets) {
        const bool awful = net.loss >= 20;
        g_ls_slack = (net.jitter * 1000 + 3000) * 10;
        LnMeet(&a, &b, &net, ++seed);
        LnRun(&a, &b, 15000);
        const bool open = a.line->state == LineState::Open && b.line->state == LineState::Open;
        const int steps = b.steps, starved = b.starved, packets = b.line->packets_in, shown = b.shown, skipped = b.line->skipped;
        const double rate = static_cast<double>(a.line->bytes_out) / 15 / 1024;
        const int64_t off = _abs64(static_cast<int64_t>(b.line->later) - LnTruth(b));
        const char* wrong = LnSame(a, b);
        printf("     (%s: %.0f KB/s, %d packets, %d moments shown, %d missing; shown %d ms late, in %d of %d steps the next one was not there; clock off %.1f ms; refused %d, started over %d; %s)\n", net.name, rate, packets, shown, skipped, net.delay, starved, steps,
               static_cast<double>(off) / 1000, b.line->refused, b.line->started_over, wrong ? wrong : "all the same");
        char what[160];
        sprintf_s(what, "line: %s: both find each other, and all sounds, steps, effects and gear arrive both ways", net.name);
        Check(open && !wrong && !a.line->started_over && !b.line->started_over, what);
        sprintf_s(what, "line: %s: his moments come whole and in order, and the clocks agree", net.name);
        int all_shown = shown, all_steps = steps, all_starved = starved, runs = 1;
        int64_t all_off = off;
        static LnPc c, d;
        const uint32_t dice = g_pk_seed;
        for (; awful && runs < 8; ++runs) {
            LnMeet(&c, &d, &net, 1000 + static_cast<uint64_t>(runs)), LnRun(&c, &d, 15000);
            all_shown += d.shown, all_steps += d.steps, all_starved += d.starved, all_off += _abs64(static_cast<int64_t>(d.line->later) - LnTruth(d));
        }
        if (awful) printf("     (%s, %d runs: %d shown, %d steps, %d of them waited, clock off %.1f ms on average)\n", net.name, runs, all_shown / runs, all_steps / runs, all_starved / runs, static_cast<double>(all_off) / runs / 1000);
        g_pk_seed = dice;
        Check(all_shown > (awful ? 250 : 400) * runs && all_off < (net.jitter * 500 + 1500) * runs && all_steps > 700 * runs && all_starved * (awful ? 50 : 200) <= all_steps, what);
        if (awful) Check(b.line->refused > 10 && b.line->twice > 10, "line: damaged, cut and doubled packets were really there");
        if (!net.loss) Check(skipped < 5 && rate < 110, "line: at home nothing is missing");
    }

    const LnNet &good = nets[1], dead = {"dead", 0, 0, 100, 0, 0, 0, 100};
    g_ls_slack = 11000 * 10;
    LnMeet(&a, &b, &good, ++seed);
    LnRun(&a, &b, 3000);
    a.net = b.net = &dead, LnRun(&a, &b, 5000);
    const int before = b.shown;
    a.net = b.net = &good, LnRun(&a, &b, 1000);
    const bool back = b.shown > before + 20;
    LnRun(&a, &b, 1000);
    const char* wrong = LnSame(a, b);
    if (wrong) printf("     (%s)\n", wrong);
    Check(back && !wrong && a.line->state == LineState::Open, "line: 5 seconds without a line: a second later he moves again, and nothing was lost");
    a.net = b.net = &dead, LnRun(&a, &b, 5500);
    const bool waits = a.line->state == LineState::Open;
    LnRun(&a, &b, 1500);
    Check(waits && a.line->end == LineEnd::Silent && b.line->end == LineEnd::Silent, "line: after 6 seconds of silence both know that it is lost");

    LnMeet(&a, &b, &good, ++seed);
    LnRun(&a, &b, 1000), a.plays = b.plays = false, LnRun(&a, &b, 3000);
    const int out = a.line->packets_out;
    LnRun(&a, &b, 12000);
    Check(a.line->state == LineState::Open && a.line->packets_out - out < 12 * 90, "line: in a menu it stays open with next to nothing on it");
    LeaveLine(a.line, LnClock(a, g_ln_now)), LnRun(&a, &b, 200);
    Check(b.line->end == LineEnd::Left && a.line->state == LineState::Closed, "line: when one leaves, the other one knows why");

    for (int k = 0; k < 2; ++k) {
        LnMeet(&a, &b, &good, ++seed);
        ++(k ? b.line->me.mod : b.line->me.game);
        LnRun(&a, &b, 3000);
        const LineEnd want = k ? LineEnd::OtherMod : LineEnd::OtherGame;
        Check(a.line->end == want && b.line->end == want && !a.line->packets_in && !b.line->packets_in, k ? "line: another mod version: both are told, and nothing else is sent" : "line: another game version: both are told, and nothing else is sent");
    }

    LnMeet(&a, &b, &good, ++seed);
    LnRun(&a, &b, 1000);
    static LnPacket kept[64];
    int have = 0;
    for (int i = 0; i < kLnWire && have < 64; ++i)
        if (b.wire[i].at && b.wire[i].data[0] == kData) kept[have++] = b.wire[i];
    LnRun(&a, &b, 1000);
    const int in = b.line->packets_in;
    bool none = have > 0;
    const int64_t now = LnClock(b, g_ln_now);
    for (int i = 0; i < have; ++i) none = !TakePacket(b.line, kept[i].data, kept[i].bytes, now) && !TakePacket(a.line, kept[i].data, kept[i].bytes, LnClock(a, g_ln_now)) && none;
    for (int i = 0; i < 20000; ++i) {
        BYTE junk[kPacketMost];
        const int n = static_cast<int>(PkAny() % kPacketMost);
        for (int k = 0; k < n; ++k) junk[k] = static_cast<BYTE>(PkAny());
        junk[0] = static_cast<BYTE>(1 + i % 4);
        none = !TakePacket(b.line, junk, n, now) && none;
    }
    Check(none && b.line->packets_in == in && b.line->state == LineState::Open, "line: old packets, ones sent back to their maker and made-up ones are dropped");
    Line stranger;
    stranger.me = {0x1108900, 0x26, 4242}, stranger.his_mark = 777, stranger.out = [](void*, const BYTE* p, int n) { TakePacket(b.line, p, n, LnClock(b, g_ln_now)); };
    SendHello(&stranger, 1);
    Check(b.line->state == LineState::Open && b.line->his_mark == a.line->me.mark, "line: a stranger's hello changes nothing while they play");

    LnMeet(&a, &b, &good, ++seed);
    LnRun(&a, &b, 1000);
    a.line->my_word = 0x10000 | 77;
    LnRun(&a, &b, 300);
    static LnPacket late;
    late.at = 0;
    for (int i = 0; i < kLnWire && !late.at; ++i)
        if (b.wire[i].at && b.wire[i].data[0] == kData) late = b.wire[i], b.wire[i].at = 0;
    a.line->my_word = 0x30000 | 78;
    LnRun(&a, &b, 400);
    const bool newest_word = b.line->his_word == (0x30000u | 78) && b.line->his_word_at > LnClock(b, g_ln_now) - 200000;
    const int64_t word_at = b.line->his_word_at;
    const bool late_taken = late.at && TakePacket(b.line, late.data, late.bytes, LnClock(b, g_ln_now));
    Check(newest_word && late_taken && b.line->his_word == (0x30000u | 78) && b.line->his_word_at == word_at, "line: where the other one is comes with every packet, and a packet that came late does not turn it back");
    static Line self;
    self = Line{}, self.me = a.line->me, self.out = [](void*, const BYTE* p, int n) { TakePacket(a.line, p, n, LnClock(a, g_ln_now)); };
    const int refused_before = a.line->refused;
    SendHello(&self, 1);
    Check(a.line->own_hello == 1 && a.line->refused == refused_before + 1 && a.line->state == LineState::Open && a.line->his_mark == b.line->me.mark,
          "line: my own hello that comes back (the address I call is this PC) is counted, and changes nothing");
    static Line again;
    again = Line{}, again.me = {0x1108900, 0x26, 9999}, again.out = [](void*, const BYTE* p, int n) { TakePacket(b.line, p, n, LnClock(b, g_ln_now)); };
    SendHello(&again, 1);
    const bool playing = b.line->state == LineState::Open;
    a.alive = false, LnRun(&a, &b, 1500);
    const bool waits_for_him = b.line->state == LineState::Open;
    again.me.mod = 0x27, SendHello(&again, 2);
    const bool other_build = b.line->state == LineState::Open;
    again.me.mod = 0x26, SendHello(&again, 3);
    Check(playing && waits_for_him && other_build && b.line->state == LineState::Closed && b.line->end == LineEnd::Left,
          "line: his game was started again: its hello ends the old line after a second of silence (not while he still talks), so the next meeting can begin at once");
    a.alive = true;

    LnMeet(&a, &b, &good, ++seed);
    LnRun(&a, &b, 2000);
    auto hand_made = [&](auto what) {
        BYTE c[kPacketMost] = {kData};
        const uint32_t number = b.line->number += 1, moments = b.line->unpacker.newest;
        const int64_t t = LnClock(b, g_ln_now);
        memcpy(c + 9, &number, 4), memcpy(c + 13, &b.line->round, 4), memcpy(c + 17, &b.line->his_round, 4), memcpy(c + 21, &t, 8), memcpy(c + 41, &moments, 4);
        const int n = what(c);
        const uint64_t check = CheckOf(c, n, b.line->me.mark, a.line->me.mark);
        memcpy(c + 1, &check, 8);
        TakePacket(a.line, c, n, LnClock(a, g_ln_now));
    };
    auto piece = [&](BYTE index, BYTE pieces, uint16_t says, int really) {
        const int refused = a.line->refused;
        const uint32_t number = b.line->packer.next + 3;
        hand_made([&](BYTE* c) {
            c[45] = kHasPiece, memcpy(c + kHeader, &number, 4), c[kHeader + 4] = index, c[kHeader + 5] = pieces, memcpy(c + kHeader + 6, &says, 2);
            return kHeader + 8 + really;
        });
        return a.line->refused == refused + 1 && a.line->assembly[number % kAssembling].number != number;
    };
    Check(piece(0, 2, kPiece, 100) && piece(0, 70, kPiece, kPiece) && piece(200, 201, kPiece, kPiece) && piece(36, 37, 1000, 1000) && piece(3, 3, 50, 50) && piece(0, 2, 50, 50) && piece(0, 0, 50, 50) && piece(1, 2, 0, 0) && !piece(1, 2, 50, 50),
          "line: a piece that is longer than its packet, or of a moment with too many, is refused");
    const uint32_t was_round = a.line->round;
    hand_made([&](BYTE* c) { const uint32_t far_on = was_round + 5; memcpy(c + 17, &far_on, 4); return kHeader; });
    Check(a.line->round == was_round, "line: he can ask to start over once at a time only");
    static LnPacket old_one;
    for (int i = 0; i < kLnWire; ++i)
        if (a.wire[i].at && a.wire[i].data[0] == kData && a.wire[i].data[45] & kHasParcels) { old_one = a.wire[i], a.wire[i].at = 0; break; }
    StartOver(b.line, LnClock(b, g_ln_now)), LnRun(&a, &b, 100);
    a.line->packer.known = 0;
    const uint32_t oldest = a.line->courier.oldest, next = a.line->courier.next;
    const bool taken = old_one.at && TakePacket(a.line, old_one.data, old_one.bytes, LnClock(a, g_ln_now));
    Check(taken && a.line->round == was_round + 1 && !a.line->packer.known && a.line->courier.oldest == oldest && a.line->courier.next == next, "line: a late answer from before starting over counts for nothing");

    LnRun(&a, &b, 500);
    old_one.at = 0;
    for (int tries = 0; tries < 2000 && !old_one.at; ++tries) {
        for (int i = 0; i < kLnWire; ++i) {
            const LnPacket& w = b.wire[i];
            if (!w.at || w.data[0] != kData || !(w.data[45] & kHasParcels)) continue;
            const int parcels = kHeader + (w.data[45] & kHasPiece ? 8 + Rd<uint16_t>(w.data, kHeader + 6) : 0);
            if (Rd<uint16_t>(w.data, parcels + 12)) { old_one = w, b.wire[i].at = 0; break; }
        }
        if (!old_one.at) LnRun(&a, &b, 1);
    }
    StartOver(b.line, LnClock(b, g_ln_now));
    bool clean = old_one.at && TakePacket(b.line, old_one.data, old_one.bytes, LnClock(b, g_ln_now));
    for (int i = 0; i < kParcels; ++i) clean = clean && !b.line->courier.in[i].number;
    Check(clean, "line: after starting over nothing from before is read");
    const int moves = b.shown;
    LnRun(&a, &b, 250);
    Check(b.shown > moves + 3, "line: and he moves again a quarter of a second later");

    LnMeet(&a, &b, &good, ++seed);
    LnRun(&a, &b, 1000), b.net = &dead, LnRun(&a, &b, 1500);
    static BYTE whole[kPackedMost];
    static PkOne one;
    Packer alone;
    PkMake(&one, 5, a.gear + 2);
    const int size = Pack(&alone, one.r, one.f, one.g, 5, whole, sizeof(whole));
    const LONG64 was_out = a.line->bytes_out;
    const int was_moments = a.line->moments_out;
    LnRun(&a, &b, 2000);
    printf("     (without answers: %.0f KB/s, %d moments of at most %d bytes a second)\n", static_cast<double>(a.line->bytes_out - was_out) / 2048, (a.line->moments_out - was_moments) / 2, size);
    Check(a.line->moments_out - was_moments > 10 && a.line->moments_out - was_moments < 24 && a.line->bytes_out - was_out < 24ll * size + 60000, "line: without answers it sends whole moments, but only a few a second");

    {
        LnMeet(&a, &b, &good, ++seed);
        g_ln_spoil = 0;
        LnRun(&a, &b, 1000);
        static int cut_left;
        static int cut_direct, asked_right_after;
        static uint32_t round_right_after;
        cut_direct = 0;
        const auto cut = [](void* with, const BYTE* p, int n) {
            BYTE c[kPacketMost];
            memcpy(c, p, static_cast<size_t>(n));
            if (cut_left && c[0] == kData && (c[45] & kHasPiece) && c[kHeader + 5] == 1) {
                const Line& l = *static_cast<LnPc*>(with)->line;
                const uint16_t four = 4;
                memcpy(c + kHeader + 6, &four, 2), c[45] = kHasPiece, n = kHeader + 12, --cut_left;
                const uint64_t check = CheckOf(c, n, l.me.mark, l.his_mark);
                memcpy(c + 1, &check, 8);
                if (cut_direct) {
                    LnPc& to = *static_cast<LnPc*>(with)->other;
                    TakePacket(to.line, c, n, LnClock(to, g_ln_now));
                    if (!cut_left) asked_right_after = to.line->asked_again, round_right_after = to.line->his_round;
                    return;
                }
            }
            LnOut(with, c, n);
        };
        a.line->out = cut;
        int asked = b.line->asked_again, bad = b.line->unpacker.bad, was = b.shown;
        a.net = b.net = &nets[0];
        cut_left = 1, LnRun(&a, &b, 400);
        Check(!cut_left && b.line->unpacker.bad == bad + 1 && b.line->asked_again == asked && b.shown > was + 15, "line: one moment that makes no sense is passed over, and nothing is asked again");
        LnRun(&a, &b, 1000);
        asked = b.line->asked_again, bad = b.line->unpacker.bad;
        cut_left = 3, LnRun(&a, &b, 150);
        const bool asked_once = !cut_left && b.line->unpacker.bad == bad + 3 && b.line->asked_again == asked + 1 && b.line->started_over && b.line->state == LineState::Open;
        was = b.shown, LnRun(&a, &b, 400);
        printf("     (three senseless moments: %d left to spoil, %d seen as bad, asked again %d time(s), started over %d, state %d; then %d shown; rounds %d and %d)\n", cut_left, b.line->unpacker.bad - bad, b.line->asked_again - asked,
               b.line->started_over, static_cast<int>(b.line->state), b.shown - was, a.line->round, b.line->his_round);
        Check(asked_once && b.line->asked_again == asked + 1 && b.shown > was + 10 && a.line->round == b.line->his_round,
              "line: three moments in a second that make no sense: he is asked for everything again, once, and moves on");
        LnRun(&a, &b, 1500);
        asked = b.line->asked_again;
        const uint32_t round_was = b.line->his_round;
        const int for_that = b.line->asked_for_senseless;
        cut_direct = 1, asked_right_after = -1, round_right_after = 0, cut_left = 3, LnRun(&a, &b, 150);
        Check(!cut_left && asked_right_after == asked && round_right_after == round_was && b.line->asked_again == asked + 1 && b.line->asked_for_senseless == for_that + 1,
              "line: the thread that takes the packets only notes it; he is asked in the game's own step, and that is counted for the log");
        cut_direct = 0, a.line->out = LnOut;
    }
    LnMeet(&a, &b, &good, ++seed);
    g_ln_spoil = 0;
    LnRun(&a, &b, 1000);
    a.line->out = [](void* with, const BYTE* p, int n) {
        BYTE c[kPacketMost];
        memcpy(c, p, static_cast<size_t>(n));
        if (g_ln_spoil && c[0] == kData && PkAny() % 100 < static_cast<uint32_t>(g_ln_spoil)) {
            const Line& l = *static_cast<LnPc*>(with)->line;
            const int from = PkAny() % 2 ? kHeader : n - (n - kHeader < 60 ? n - kHeader : 60);
            for (int k = 1 + static_cast<int>(PkAny() % 6); k--;) c[from + static_cast<int>(PkAny() % static_cast<uint32_t>(n - from))] ^= static_cast<BYTE>(1 << PkAny() % 8);
            const uint64_t check = CheckOf(c, n, l.me.mark, l.his_mark);
            memcpy(c + 1, &check, 8);
        }
        LnOut(with, c, n);
    };
    int overs = 0;
    bool ended = false, healed = true;
    for (int round = 0; round < 12; ++round) {
        g_ln_spoil = 30, LnRun(&a, &b, 300);
        g_ln_spoil = 0, LnRun(&a, &b, 1200);
        overs = b.line->started_over, ended = ended || b.line->state == LineState::Closed;
        b.line->restarts = 0;
        const int was = b.shown;
        LnRun(&a, &b, 300);
        healed = healed && b.shown > was + 10;
    }
    StartOver(b.line, LnClock(b, g_ln_now)), LnRun(&a, &b, 1000);
    g_ls_steps = false, a.wrong = b.wrong = nullptr;
    wrong = LnSame(a, b), g_ls_steps = true;
    printf("     (nonsense with a right check: started over %d times, refused: moments %d, parcels %d, packets %d; %s)\n", overs, b.line->unpacker.bad, b.line->courier.bad, b.line->refused, wrong ? wrong : "all the same again");
    if (!healed || ended) printf("     (healed %d, ended %d, round %u of %u, known %u, next %u, base missing %d)\n", healed, ended, b.line->his_round, a.line->round, a.line->packer.known, a.line->packer.next, b.line->unpacker.no_base);
    Check(overs > 3 && !ended && healed && !wrong && a.line->round == b.line->his_round, "line: nonsense from a broken mod: both start over, and he moves on");
    g_ln_spoil = 100, LnRun(&a, &b, 20000);
    Check(b.line->end == LineEnd::Nonsense, "line: if it never gets better, the line is closed");
    LARGE_INTEGER hz;
    QueryPerformanceFrequency(&hz);
    const double cost = static_cast<double>(g_ln_ticks) * 1e6 / static_cast<double>(hz.QuadPart) / static_cast<double>(g_ln_steps);
    printf("     (cost of all of it in one step of the game: %.0f us)\n", cost);
    Check(cost < 400, "line: it costs next to nothing");
    {
        static Line piled;
        piled = Line{};
        piled.state = LineState::Open, piled.ready = true, piled.out = [](void*, const BYTE*, int) {};
        const bool room = OpenCourier(&piled.courier);
        const int many = 200;
        for (int i = 0; room && i < many; ++i) {
            Parcel& p = piled.courier.in[(piled.courier.open + static_cast<uint32_t>(i)) % kParcels];
            p.number = piled.courier.open + static_cast<uint32_t>(i), p.bytes = 1, p.data[0] = 0;
        }
        const uint32_t first = piled.courier.open;
        int steps = 0;
        uint32_t most = 0;
        for (; room && steps < 20 && piled.courier.open != first + many; ++steps) {
            const uint32_t open_was = piled.courier.open;
            ReadLine(&piled, 1000, [](const PackedMoment&, int64_t) {});
            most = piled.courier.open - open_was > most ? piled.courier.open - open_was : most;
        }
        Check(room && piled.courier.open == first + many && most == static_cast<uint32_t>(kParcelsAStep) && steps == (many + kParcelsAStep - 1) / kParcelsAStep && piled.state == LineState::Open,
              "line: parcels that piled up are opened a limited number per step, and all of them in the end");
    }
    g_ls_slack = 0, g_echo.freq = freq;
}
