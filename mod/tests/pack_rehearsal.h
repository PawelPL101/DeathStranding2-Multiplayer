#pragma once
#include "../src/echo_pack.h"

static uint32_t g_pk_seed = 1;
static uint32_t PkAny() {
    g_pk_seed = g_pk_seed * 1664525u + 1013904223u;
    return g_pk_seed >> 8;
}

struct PkOne {
    PoseRecord r;
    Frame f;
    GroundNote g;
};
static void PkMake(PkOne* o, int i, int gear) {
    memset(static_cast<void*>(o), 0, sizeof(*o));
    auto joint = [&](float* j, int n) {
        const float a = 0.4f * sinf(i * 0.11f + n), b = n % 3 ? 0 : 0.3f * cosf(i * 0.07f + n), len = 1.0003f / sqrtf(1 + a * a + b * b);
        j[0] = a * len, j[1] = b * len, j[2] = 0, j[3] = len, j[4] = 0.1f * n, j[5] = n % 7 ? 0 : 0.2f * sinf(i * 0.05f), j[6] = -1.5f;
        for (int k = 8; k < 12; ++k) j[k] = 1;
    };
    const double at[3] = {-1234.5678 + i * 0.037, 9876.54321, 150.25};
    const float c = cosf(i * 0.02f), s = sinf(i * 0.02f), rows[9] = {c, s, 0, -s, c, 0, 0, 0, 1};
    o->r.qpc = o->f.qpc = 10000000ll + i * 333333ll;
    memcpy(o->r.transform, at, 24), memcpy(o->r.transform + 24, rows, 36);
    for (int j = 0; j < kJoints; ++j) joint(reinterpret_cast<float*>(o->r.joints) + j * 12, j);
    Frame& f = o->f;
    f.lights = 1ull << (i / 20 % 60), f.parts.count = 164, f.parts.on[1] = 0xF0F0F0F0F0F0ull, f.parts.on[0] = static_cast<uint64_t>(i / 9);
    f.glow[2] = 1, f.glow[3] = 50 + static_cast<float>(i % 5), f.strips[7] = -0.25f, f.wet_seq = static_cast<uint32_t>(i / 12), f.wet_age = 0.5f, f.wet_kind = 7, f.wet_first = 1, f.pace = static_cast<uint16_t>(i % 7 ? 0 : 50 + i % 900), f.guitar = static_cast<BYTE>(i / 24 % 8);
    f.charger = {i / 30 % 2 ? 0x1122334455667788ull : 0, 0};
    for (int k = 0; k < gear; ++k) {
        ItemNow& t = f.item[f.items++];
        t.slot = (k * 37 + gear) % kPieces, t.id = 100000 + k, t.joint_at = f.joints, t.lights = static_cast<uint64_t>(k), t.parts.count = k;
        t.at[0] = 0.25 * k, t.at[2] = sin(i * 0.1), memcpy(t.turn, rows, 36);
        for (int n = 0; n < 1 + k % 9; ++n, ++f.joints) {
            float* j = f.joint + f.joints * 12;
            if (n % 3 == 1) memcpy(j, reinterpret_cast<float*>(o->r.joints) + (n + k) * 12, 48);
            else if (n % 3 == 2) memcpy(j, j - 24, 48);
            else joint(j, 100 + k);
        }
    }
    for (int k = 0; k < 2; ++k) {
        LayerNow& l = f.layer[f.layers++];
        l.slot = -1, l.order = k, l.joints = 5, l.joint_at = f.joints, l.model_res = {77, 88ull + static_cast<uint64_t>(k)};
        for (int n = 0; n < 5; ++n, ++f.joints) joint(f.joint + f.joints * 12, 300 + k * 10 + n);
    }
    f.faces = 1, f.face[0].slot = -1, f.face[0].count = 173, f.face[0].rest = 1;
    for (int k = 0; k < 173; ++k) f.face[0].value[k] = k % 11 ? 0 : sinf(i * 0.2f + k);
    o->g = {o->r.qpc, {0.125f, -0.3f}, {{0, 0, 1}, {0.1f, 0, 0.995f}}, {true, i % 8 != 0}, {0, 1}, i / 25 % 2 ? 14 : 1};
}
static const char* PkDiffer(const PkOne& a, const PkOne& b) {
    auto joint = [](const float* p, const float* q) {
        float lp = 0, lq = 0, d = 0;
        for (int k = 0; k < 4; ++k) lp += p[k] * p[k], lq += q[k] * q[k], d += p[k] * q[k];
        bool good = fabsf(lq - 1) < 1e-5f;
        for (int k = 0; k < 4; ++k) good = good && fabsf(p[k] / sqrtf(lp) - (d < 0 ? -q[k] : q[k])) < 4e-5f;
        for (int k = 4; k < 7; ++k) good = good && fabsf(p[k] - q[k]) < 1.0f / 16384 + 1e-5f;
        return good && !memcmp(p + 7, q + 7, 20);
    };
    auto parts = [](const PartList& p, const PartList& q) { return p.count != q.count || memcmp(p.on, q.on, 32); };
    const Frame &f = a.f, &g = b.f;
    if (a.r.qpc != b.r.qpc || f.qpc != g.qpc || b.g.qpc != a.r.qpc) return "time";
    for (int j = 0; j < kJoints; ++j)
        if (!joint(reinterpret_cast<const float*>(a.r.joints) + j * 12, reinterpret_cast<const float*>(b.r.joints) + j * 12)) return "body";
    for (int k = 0; k < 3; ++k)
        if (fabs(Rd<double>(a.r.transform, k * 8) - Rd<double>(b.r.transform, k * 8)) > 1.0 / 16384 + 1e-9) return "place";
    for (int k = 0; k < 9; ++k)
        if (fabsf(Rd<float>(a.r.transform, 24 + k * 4) - Rd<float>(b.r.transform, 24 + k * 4)) > 2e-4f) return "turn";
    if (f.items != g.items || f.joints != g.joints || f.layers != g.layers || f.faces != g.faces) return "counts";
    for (int j = 0; j < f.joints; ++j)
        if (!joint(f.joint + j * 12, g.joint + j * 12)) return "gear joints";
    if (f.lights != g.lights || parts(f.parts, g.parts) || memcmp(f.glow, g.glow, 16) || memcmp(f.strips, g.strips, 32) || !(f.charger == g.charger) || f.wet_seq != g.wet_seq ||
        f.wet_age != g.wet_age || f.wet_kind != g.wet_kind || f.wet_first != g.wet_first || f.pace != g.pace || f.guitar != g.guitar) return "lights and parts";
    if (memcmp(f.layer, g.layer, sizeof(LayerNow) * 2)) return "layers";
    for (int i = 0; i < f.items; ++i) {
        const ItemNow &p = f.item[i], &q = g.item[i];
        if (p.slot != q.slot || p.id != q.id || p.joint_at != q.joint_at || p.lights != q.lights || parts(p.parts, q.parts)) return "items";
        for (int k = 0; k < 3; ++k)
            if (fabs(p.at[k] - q.at[k]) > 1.0 / 16384 + 1e-9) return "where items hang";
        for (int k = 0; k < 9; ++k)
            if (fabsf(p.turn[k] - q.turn[k]) > 2e-4f) return "how items hang";
    }
    if (f.face[0].slot != g.face[0].slot || f.face[0].count != g.face[0].count || f.face[0].rest != g.face[0].rest) return "face";
    for (int k = 0; k < 173; ++k)
        if (fabsf(f.face[0].value[k] - g.face[0].value[k]) > 1.0f / 4096 + 1e-6f) return "face";
    for (int s = 0; s < 2; ++s) {
        if (a.g.known[s] != b.g.known[s] || a.g.kind[s] != b.g.kind[s]) return "ground";
        for (int k = 0; a.g.known[s] && k < 4; ++k)
            if (fabsf(k ? a.g.normal[s][k - 1] - b.g.normal[s][k - 1] : a.g.height[s] - b.g.height[s]) > 1.0f / 8192 + 1e-6f) return "ground";
    }
    return a.g.state != b.g.state ? "what he does" : nullptr;
}

static void PackRehearsal() {
    static PkOne a, b, keep[8];
    static Packer p;
    static Unpacker u;
    static BYTE wire[8][kPackedMost], junk[kPackedMost];
    int bytes[8] = {};
    auto pack = [&](const PkOne& o, BYTE* to) { return Pack(&p, o.r, o.f, o.g, o.r.qpc / 10, to, kPackedMost); };
    auto open = [&](const BYTE* from, int n) {
        const PackedMoment* m = Unpack(&u, from, n);
        if (m) memset(static_cast<void*>(&b), 0xEE, sizeof(b)), FromMoment(*m, &b.r, &b.f, &b.g, m->time * 10);
        return m;
    };
    auto tidy_time = [](PkOne& o) { o.r.qpc = o.f.qpc = o.g.qpc = o.r.qpc / 10 * 10; };
    const char* wrong = nullptr;
    PkMake(&a, 0, 6), tidy_time(a);
    const int whole = pack(a, wire[0]);
    const PackedMoment* m = open(wire[0], whole);
    wrong = m ? PkDiffer(a, b) : "nothing came";
    Check(!wrong && wire[0][4] == 0, "pack: the first moment stands alone and comes back as it was, to 0.06 mm and 0.005 degrees");
    Arrived(&p, 1);
    PkMake(&a, 1, 6), tidy_time(a);
    const int next = pack(a, wire[0]);
    m = open(wire[0], next), wrong = m ? PkDiffer(a, b) : "nothing came";
    if (wrong || next * 2 >= whole) printf("      pack: %s, %d bytes, then %d\n", wrong ? wrong : "right", whole, next);
    Check(!wrong && wire[0][4] == 1 && next * 2 < whole, "pack: the next one only says what changed (here every joint turns, in the game a third of them)");
    for (int i = 2; i < 4; ++i) Arrived(&p, p.next - 1), PkMake(&a, 2, 6), tidy_time(a), bytes[i] = pack(a, wire[i]), open(wire[i], bytes[i]);
    Check(bytes[3] > 0 && bytes[3] < 60, "pack: when nothing moves almost nothing is sent");

    int good = 0, bad = 0, held = 0, asked = 0;
    const int old = u.old;
    for (int i = 4; i < 402; ++i) {
        PkMake(&keep[i & 1], i, 3 + i / 40 % 5), tidy_time(keep[i & 1]);
        bytes[i & 1] = pack(keep[i & 1], wire[i & 1]);
        if (!(i & 1)) continue;
        for (int k = 1; k >= 0; --k) {
            if (PkAny() % 3 == 0) continue;
            ++asked;
            const PackedMoment* got = open(wire[k], bytes[k]);
            if (!got) { ++held; continue; }
            if (const char* d = PkDiffer(keep[k], b)) wrong = d, ++bad;
            else ++good;
            if (PkAny() % 4 == 0 && open(wire[k], bytes[k])) ++bad;
            if (PkAny() % 2) Arrived(&p, got->number);
        }
    }
    if (wrong || bad) printf("      pack: %s\n", wrong ? wrong : "played twice");
    Check(!wrong && !bad && !held && good == asked && good > 200 && u.old > old, "pack: lost, swapped, doubled packets and late answers: every one that arrives is right, and none is played twice");
    p.known = 1;
    PkMake(&a, 401, 4), tidy_time(a);
    const int alone = pack(a, wire[0]);
    Check(alone > 0 && wire[0][4] == 0 && open(wire[0], alone) && !PkDiffer(a, b), "pack: after a long silence a moment stands alone again");
    Arrived(&p, p.next + 5);
    Check(p.known == 1, "pack: an answer about one that was never sent is nothing");

    Arrived(&p, p.next - 1);
    PkMake(&a, 402, 7), tidy_time(a);
    const int n = pack(a, wire[0]);
    int taken = 0, refused = 0, senseless = 0;
    auto sane = [&](const PackedMoment* x) {
        bool ok = b.f.items >= 0 && b.f.items <= kPieces && b.f.joints >= 0 && b.f.joints <= kFrameJoints && b.f.faces >= 0 && b.f.faces <= kFaces && b.f.layers >= 0 && b.f.layers <= kLayers;
        for (int i = 0; ok && i < b.f.items; ++i) ok = b.f.item[i].slot >= 0 && b.f.item[i].slot < kPieces && b.f.item[i].joint_at >= 0 && b.f.item[i].joint_at <= b.f.joints && b.f.item[i].parts.count >= 0 && b.f.item[i].parts.count <= kMaxRecords;
        for (int i = 0; ok && i < b.f.layers; ++i) ok = b.f.layer[i].slot >= -1 && b.f.layer[i].slot < kPieces && b.f.layer[i].joints <= kLayerJoints && b.f.layer[i].joint_at + b.f.layer[i].joints <= b.f.joints;
        for (int i = 0; ok && i < b.f.faces; ++i) ok = b.f.face[i].slot >= -1 && b.f.face[i].slot < kPieces && b.f.face[i].count >= 0 && b.f.face[i].count <= kFaceValues;
        for (int i = 0; ok && i < b.f.joints * 12; ++i) ok = Finite(b.f.joint[i]);
        for (int i = 0; ok && i < kJoints * 12; ++i) ok = Finite(reinterpret_cast<const float*>(b.r.joints)[i]);
        for (int i = 0; ok && i < 4; ++i) ok = Finite(b.f.glow[i]) && Finite(b.f.strips[i]) && Finite(b.f.strips[4 + i]);
        return ok && Finite(b.f.wet_age) && x->number;
    };
    const uint32_t newest = u.newest;
    for (int i = 0; i < 6000; ++i) {
        const uint32_t number = Rd<uint32_t>(wire[0], 0);
        memcpy(junk, wire[0], n);
        int len = n;
        if (i % 3 == 0) len = 1 + static_cast<int>(PkAny() % static_cast<uint32_t>(n));
        else if (i % 3 == 1) for (int k = 0; k < 3; ++k) junk[5 + PkAny() % static_cast<uint32_t>(n - 5)] ^= 1 << PkAny() % 8;
        else for (int k = 5; k < n; ++k) junk[k] = static_cast<BYTE>(PkAny() >> 4);
        if (i % 7 == 0) junk[4] = 0;
        u.kept[number % kMoments].number = 0, u.newest = newest;
        const PackedMoment* x = open(junk, len);
        if (x) ++taken, senseless += !sane(x);
        else ++refused;
    }
    Check(!senseless && refused > 2000, "pack: 6000 damaged packets: refused, or what is left of them is within all limits");
    u.kept[Rd<uint32_t>(wire[0], 0) % kMoments].number = 0, u.newest = newest;
    Check(open(wire[0], n) && !PkDiffer(a, b), "pack: and the good one after them is right");

    static PackedMoment lie;
    auto believed = [&] {
        BitsOut s(junk, kPackedMost);
        return Pass(s, lie, NoMoment());
    };
    const PackedMoment& truth = u.kept[Rd<uint32_t>(wire[0], 0) % kMoments];
    lie = truth;
    const bool honest = believed();
    lie.word[13] = 0x7F800000;
    const bool endless = believed();
    lie = truth, lie.from[20] = 25;
    const bool ahead = believed();
    lie = truth, lie.word[2] = kMaxRecords + 1;
    const bool parts = believed();
    lie = truth, lie.joint[9].at[1] = kJointFar + 1;
    Check(honest && !endless && !ahead && !parts && !believed(), "pack: an endless number, a copy of a joint that is not there yet, too many parts and a joint 512 m off are refused");
    static Unpacker late;
    const PackedMoment* guess = Unpack(&late, wire[0], n);
    Check(wire[0][4] && !guess && late.no_base == 1 && !late.newest, "pack: what was made against a moment that never came is not guessed at");
    {
        static Packer far_p;
        static Unpacker far_u;
        static PkOne far_a;
        static BYTE far_w[3][kPackedMost];
        int far_n[3];
        for (int i = 0; i < 3; ++i) PkMake(&far_a, 700 + i, 6), tidy_time(far_a), far_n[i] = Pack(&far_p, far_a.r, far_a.f, far_a.g, far_a.r.qpc / 10, far_w[i], kPackedMost);
        const bool first_in = Unpack(&far_u, far_w[0], far_n[0]) != nullptr;
        const uint32_t ahead_number = 0xFFFFFF00u;
        memcpy(far_w[1], &ahead_number, 4);
        const int bad_before = far_u.bad;
        const bool far_refused = !Unpack(&far_u, far_w[1], far_n[1]) && far_u.bad == bad_before + 1 && far_u.newest == 1;
        const bool next_in = Unpack(&far_u, far_w[2], far_n[2]) != nullptr && far_u.newest == 3;
        if (!(first_in && far_refused && next_in)) printf("      (first %d, far refused %d, next %d, newest %u)\n", first_in, far_refused, next_in, far_u.newest);
        Check(first_in && far_w[1][4] == 0 && far_refused && next_in, "pack: a moment numbered far ahead of all that came is refused, and the real ones after it are still taken");
    }

    const float none = NAN;
    const uint32_t before = p.next;
    memcpy(reinterpret_cast<float*>(a.r.joints) + 12 * 5, &none, 4);
    const bool no_nan = !pack(a, wire[0]);
    PkMake(&a, 403, 7), a.f.joint[6] = 4000;
    const bool no_far = !pack(a, wire[0]);
    PkMake(&a, 403, 7), a.f.items = kPieces + 1;
    Check(no_nan && no_far && !pack(a, wire[0]) && p.next == before, "pack: a moment with a broken number, a joint 4 km off or too many items is not sent, and leaves no hole");
    PkMake(&a, 404, 7), tidy_time(a);
    a.f.joint[12 * 3 + 9] = 1.25f, reinterpret_cast<float*>(a.r.joints)[12 * 70 + 8] = 0.5f;
    const int odd = pack(a, wire[0]);
    Check(odd && open(wire[0], odd) && !PkDiffer(a, b), "pack: a stretched joint, never seen in the game, still comes through exactly");
    PkMake(&a, 406, 7), tidy_time(a);
    a.f.joint[12 * 3 + 9] = 1e30f;
    Check(!pack(a, wire[0]), "pack: a joint stretched beyond any sense is not sent (and the same rule turns it down when it comes)");
    BYTE little[40];
    PkMake(&a, 405, 7);
    Check(!Pack(&p, a.r, a.f, a.g, a.r.qpc / 10, little, sizeof(little)), "pack: no room is no packet");
}
