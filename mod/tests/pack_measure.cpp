#include <stdio.h>
#include "../src/echo_test.h"
#include "../src/echo_pack.h"
#include <stdlib.h>
#include <vector>
#include <algorithm>
using namespace ds2coop;
struct One { PoseRecord r; Frame f; };
static double Turned(const float* a, const float* b) {
    double d = 0, la = 0, lb = 0;
    for (int i = 0; i < 4; ++i) d += static_cast<double>(a[i]) * b[i], la += static_cast<double>(a[i]) * a[i], lb += static_cast<double>(b[i]) * b[i];
    double s = 0;
    const double sign = d < 0 ? -1 : 1;
    for (int i = 0; i < 4; ++i) { const double v = a[i] / sqrt(la) - sign * b[i] / sqrt(lb); s += v * v; }
    return 2 * 2 * asin((std::min)(1.0, sqrt(s) / 2)) * 57.29577951;
}
struct Worst { double turn = 0, place = 0, world = 0, face = 0, stand = 0; int differ = 0; };
static void Compare(const One& a, const PoseRecord& r, const Frame& f, Worst* w) {
    auto joint = [&](const float* p, const float* q) {
        w->turn = (std::max)(w->turn, Turned(p, q));
        for (int k = 4; k < 7; ++k) w->place = (std::max)(w->place, fabs(static_cast<double>(p[k]) - q[k]));
        w->differ += memcmp(p + 7, q + 7, 20) != 0;
    };
    for (int j = 0; j < kJoints; ++j) joint(reinterpret_cast<const float*>(a.r.joints) + j * 12, reinterpret_cast<const float*>(r.joints) + j * 12);
    w->differ += a.f.joints != f.joints || a.f.items != f.items || a.f.layers != f.layers || a.f.faces != f.faces;
    for (int j = 0; j < a.f.joints && j < f.joints; ++j) joint(a.f.joint + j * 12, f.joint + j * 12);
    double p[3], q[3];
    memcpy(p, a.r.transform, 24), memcpy(q, r.transform, 24);
    for (int k = 0; k < 3; ++k) w->world = (std::max)(w->world, fabs(p[k] - q[k]));
    for (int k = 0; k < 9; ++k) w->stand = (std::max)(w->stand, fabs(static_cast<double>(reinterpret_cast<const float*>(a.r.transform + 24)[k]) - reinterpret_cast<const float*>(r.transform + 24)[k]));
    w->differ += a.f.lights != f.lights || memcmp(&a.f.parts, &f.parts, 36) || memcmp(a.f.glow, f.glow, 16) || memcmp(a.f.strips, f.strips, 32) || !(a.f.charger == f.charger) ||
                 a.f.wet_seq != f.wet_seq || a.f.wet_age != f.wet_age || a.f.wet_kind != f.wet_kind || a.f.wet_first != f.wet_first;
    for (int i = 0; i < f.layers; ++i) w->differ += a.f.layer[i].slot != f.layer[i].slot || a.f.layer[i].joint_at != f.layer[i].joint_at || !(a.f.layer[i].model_res == f.layer[i].model_res);
    for (int i = 0; i < f.items; ++i) {
        const ItemNow &x = a.f.item[i], &y = f.item[i];
        w->differ += x.slot != y.slot || x.id != y.id || x.joint_at != y.joint_at || x.lights != y.lights || memcmp(&x.parts, &y.parts, 36);
        for (int k = 0; k < 3; ++k) w->place = (std::max)(w->place, fabs(x.at[k] - y.at[k]));
        for (int k = 0; k < 9; ++k) w->stand = (std::max)(w->stand, fabs(static_cast<double>(x.turn[k]) - y.turn[k]));
    }
    for (int i = 0; i < f.faces; ++i) {
        w->differ += a.f.face[i].slot != f.face[i].slot || a.f.face[i].count != f.face[i].count || a.f.face[i].rest != f.face[i].rest;
        for (int k = 0; k < f.face[i].count; ++k) w->face = (std::max)(w->face, fabs(static_cast<double>(a.f.face[i].value[k]) - f.face[i].value[k]));
    }
}
int main(int argc, char** argv) {
    FILE* h = argc > 1 ? fopen(argv[1], "rb") : nullptr;
    if (!h) return printf("no file\n"), 1;
    static std::vector<One> all;
    int head[2];
    while (fread(head, 4, 2, h) == 2) {
        all.emplace_back();
        One& o = all.back();
        if (fread(&o.r, sizeof(PoseRecord), 1, h) != 1 || fread(&o.f, offsetof(Frame, joint), 1, h) != 1 || fread(o.f.joint, 48, head[1], h) != static_cast<size_t>(head[1])) break;
    }
    fclose(h);
    const double secs = static_cast<double>(all.back().r.qpc - all[0].r.qpc) / 1e7;
    printf("%d moments, %.1f s, %.0f a second, raw %.0f KB/s\n", static_cast<int>(all.size()), secs, all.size() / secs, all.size() / secs * (sizeof(PoseRecord) + offsetof(Frame, joint) + all[0].f.joints * 48) / 1024);
    static One back;
    static GroundNote g, g2;
    for (int hz : {20, 30, 60})
        for (int late : {1, 3, 6}) {
            static Packer p; static Unpacker u;
            p.next = 1, p.known = 0, p.refused = 0, u.newest = 0;
            for (int i = 0; p.kept && i < kMoments; ++i) p.kept[i].number = 0, u.kept[i].number = 0;
            static BYTE buf[kPackedMost];
            std::vector<int> size;
            Worst w;
            LONG64 due = 0, tp = 0, tu = 0;
            int lost = 0, first = 0;
            for (size_t i = 0; i < all.size(); ++i) {
                const One& o = all[i];
                if (o.r.qpc < due) continue;
                due = (due ? due : o.r.qpc) + 10000000 / hz;
                if (due < o.r.qpc - 10000000 / hz) due = o.r.qpc;
                g.state = 1, g.known[0] = g.known[1] = true;
                for (int s = 0; s < 2; ++s) g.height[s] = 0.1f * sinf(i * 0.05f + s), g.normal[s][0] = 0.1f * sinf(i * 0.03f), g.normal[s][1] = 0.05f, g.normal[s][2] = 0.99f;
                LARGE_INTEGER a, b, c;
                QueryPerformanceCounter(&a);
                const int n = Pack(&p, o.r, o.f, g, o.r.qpc / 10, buf, sizeof(buf));
                QueryPerformanceCounter(&b);
                const PackedMoment* m = n ? Unpack(&u, buf, n) : nullptr;
                if (m) FromMoment(*m, &back.r, &back.f, &g2, m->time * 10);
                QueryPerformanceCounter(&c);
                tp += b.QuadPart - a.QuadPart, tu += c.QuadPart - b.QuadPart;
                if (!m) { ++lost; continue; }
                Compare(o, back.r, back.f, &w);
                if (buf[4]) size.push_back(n); else first = n;
                if (m->number >= static_cast<uint32_t>(late)) Arrived(&p, m->number - late + 1);
            }
            double sum = 0;
            for (int n : size) sum += n;
            std::sort(size.begin(), size.end());
            const double n = static_cast<double>(size.size());
            printf("%2d a second, answer %d late: %.0f bytes (99%% under %d, most %d, first %d) = %.1f KB/s | lost %d | turn %.4f deg, place %.3f mm, world %.3f mm, face %.5f, axes %.6f, differ %d | %.0f us + %.0f us\n", hz, late, sum / n,
                   size[static_cast<size_t>(n * 0.99)], size.back(), first, sum / n * hz / 1024, lost, w.turn, w.place * 1000, w.world * 1000, w.face, w.stand, w.differ, tp / n / 10, tu / n / 10);
        }
    for (int hz : {20, 30, 60}) {
        std::vector<double> turn, place;
        size_t from = 0;
        for (size_t i = 1; i < all.size(); ++i) {
            if (all[i].r.qpc - all[from].r.qpc < 10000000 / hz - 20000) continue;
            for (size_t k = from + 1; k < i; ++k) {
                const float w = static_cast<float>(static_cast<double>(all[k].r.qpc - all[from].r.qpc) / static_cast<double>(all[i].r.qpc - all[from].r.qpc));
                float mix[kJoints * 12];
                MixJoints(reinterpret_cast<const float*>(all[from].r.joints), reinterpret_cast<const float*>(all[i].r.joints), w, mix, kJoints);
                double t = 0, p = 0;
                for (int j = 0; j < 76; ++j) t = (std::max)(t, Turned(mix + j * 12, reinterpret_cast<const float*>(all[k].r.joints) + j * 12));
                double a[3], b[3], c[3];
                memcpy(a, all[from].r.transform, 24), memcpy(b, all[i].r.transform, 24), memcpy(c, all[k].r.transform, 24);
                for (int q = 0; q < 3; ++q) p = (std::max)(p, fabs(a[q] * (1 - w) + b[q] * w - c[q]));
                turn.push_back(t), place.push_back(p);
            }
            from = i;
        }
        if (turn.empty()) { printf("%d a second: every recorded moment is sent\n", hz); continue; }
        std::sort(turn.begin(), turn.end()), std::sort(place.begin(), place.end());
        auto at = [](const std::vector<double>& v, double q) { return v[static_cast<size_t>((v.size() - 1) * q)]; };
        printf("%d a second, in between (%d moments): the worst joint is off by %.2f deg usually, %.2f in 1 of 100, %.2f at most | his place %.2f mm usually, %.1f, %.1f\n", hz, static_cast<int>(turn.size()), at(turn, .5), at(turn, .99), turn.back(),
               at(place, .5) * 1000, at(place, .99) * 1000, place.back() * 1000);
    }
    return 0;
}
