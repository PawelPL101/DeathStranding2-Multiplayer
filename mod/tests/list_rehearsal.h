#include "../src/echo_tables.h"

struct LsSide {
    TableSet set = {};
    Tables tables;
    Courier courier;
};
static void LsMake(LsSide* s) {
    auto get = [](size_t n) { return VirtualAlloc(nullptr, n, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE); };
    s->set = {static_cast<Steps*>(get(sizeof(Steps))), static_cast<SoundNote*>(get(sizeof(SoundNote) * kNotes)), static_cast<Effect*>(get(sizeof(Effect) * kEffects)), static_cast<FxNote*>(get(sizeof(FxNote) * kFx)),
              static_cast<Piece*>(get(sizeof(Piece) * kPieces)), static_cast<Lights*>(get(sizeof(Lights))), static_cast<Looks*>(get(sizeof(Looks))), static_cast<Curtain*>(get(sizeof(Curtain) * kCurtains)), static_cast<Shell*>(get(sizeof(Shell) * kShells)), static_cast<Filings*>(get(sizeof(Filings)))};
    SetTables(&s->tables, s->set);
}
static float LsFloat() { return static_cast<float>(PkAny() % 2000) * 0.01f - 10; }
static void LsFloats(void* at, int n) {
    for (int i = 0; i < n; ++i) static_cast<float*>(at)[i] = LsFloat();
}
static Id LsId() { return {PkAny() | 0x100000000ull, PkAny() + 1ull}; }
static void LsLight(BYTE* light) {
    LsFloats(light, 4), light[0x10] = PkAny() & 1, memset(light + 0x11, 0, 3), LsFloats(light + 0x14, 1);
}
static uint64_t LsNumber() {
    const BYTE kinds[4] = {1, 3, 5, 6};
    return kinds[PkAny() & 3] | static_cast<uint64_t>(PkAny()) << 32;
}
static void LsStep(Steps& s, LONG64 now, int i) {
    Step& n = s.ring[s.written % kSteps];
    memset(static_cast<void*>(&n), 0, sizeof(n));
    n.qpc = now, n.kind = static_cast<BYTE>(1 + i % 6), n.foot = LsId(), n.ground = LsId(), n.key = PkAny(), n.fresh = i % 3 == 0;
    LsFloats(n.pos, 12), LsFloats(n.move, 4), n.kinds[3] = 7, n.force[2] = 9, n.marks[6] = 1;
    if (n.kind == kOneTime || n.kind == kLasting) {
        const uint32_t none = 0xFFFFFFFF;
        LsFloats(n.raw + 0x20, 16), memcpy(n.raw + 0xA0, &none, 4), n.raw[0x13] = 5;
    } else if (n.kind == kRipples) {
        const double d[6] = {1234.5, -77.25, 3, 1235.5, -77, 3.5};
        memcpy(n.raw, d, 48), LsFloats(n.raw + 0x30, 6);
        const float wide = fabsf(Rd<float>(n.raw, 0x40));
        memcpy(n.raw + 0x40, &wide, 4);
    }
    if (i % 5 == 0) {
        if (s.names < kNumberNames && i % 10 == 0) sprintf_s(s.name[s.names], "number_%d", s.names), ++s.names;
        n.numbers = s.names ? 2 : 0;
        for (int k = 0; k < n.numbers; ++k) n.name[k] = static_cast<BYTE>(s.names - 1 - (s.names > 1 ? k : 0)), n.value[k] = LsNumber();
    }
    ++s.written;
}
static void LsPath(BYTE* at, int floats) {
    for (int i = 0; i < 3; ++i) {
        const double d = LsFloat();
        memcpy(at + i * 8, &d, 8);
    }
    LsFloats(at + 24, floats);
}
static void LsLook(const TableSet& s, LONG64 now, int i) {
    if (!s.looks) return;
    Looks& g = *s.looks;
    if (i % 300 == 1) {
        Look& l = g.look;
        l = {}, l.suit = LsId(), l.unit = LsId(), l.type = static_cast<BYTE>(PkAny() % kModelTypes), l.style = static_cast<BYTE>(PkAny()), l.hidden = 5, l.booted = 1, l.known = true;
        for (BYTE& b : l.boots) b = static_cast<BYTE>(PkAny());
        LsFloats(l.worn, 11);
    }
    if (i % 10 == 1) g.look.colour = LsFloat();
    if (i % 40 == 1 && s.lamps->count < kLights) s.lamps->light[s.lamps->count++].recipe = LsId();
    if (i % 5 == 1) {
        Shade& n = g.shade[PkAny() % 300];
        if (n.used && PkAny() % 4 == 0) n.used = false;
        else if (n.used) LsFloats(n.value, 4);
        else n = {}, n.part = PkAny(), n.name = PkAny(), n.slot = static_cast<int>(PkAny() % 40), n.id = static_cast<int>(PkAny() % 1000), n.count = 1 + static_cast<int>(PkAny() % 4), LsFloats(n.value, 4), n.used = n.seen = true;
        Tint& t = g.tint[PkAny() % 20];
        if (t.used && PkAny() % 4 == 0) t.used = false;
        else if (!t.used) t = {}, t.slot = static_cast<int>(PkAny() % 9) - 1, t.id = static_cast<int>(PkAny() % 1000), t.lamp = static_cast<int>(PkAny() % kLights), t.used = true;
        else if (PkAny() % 2) t.bytes[PkAny() % 2] = static_cast<BYTE>(PkAny()), t.bytes[18] = static_cast<BYTE>(PkAny());
        else {
            const float c = LsFloat();
            memcpy(t.bytes + 2 + 4 * (PkAny() % 4), &c, 4);
        }
        Tone& m = g.tone[PkAny() % 12];
        if (!m.used) sprintf_s(m.name, "Sam_%d", static_cast<int>(&m - g.tone)), m.whole = static_cast<int>(&m - g.tone) % 2, m.used = true;
        const float f = LsFloat();
        memcpy(&m.value, &f, 4);
    }
    if (i % 200 == 1)
        for (int k = 0; k < kCurtains; ++k) {
            Curtain& c = s.curtains[k];
            if (c.state) continue;
            c.kind = LsId(), c.start = now, c.sheet = k % 2 ? PkAny() | 1 : 0, c.recipe = k % 2 ? Id{} : LsId(), c.in_world = k % 3 == 0;
            for (double& d : c.at) d = LsFloat();
            for (uint64_t& b : c.joint) b = PkAny();
            LsFloats(c.place, 16), LsFloats(c.world, 16), c.scanner = reinterpret_cast<BYTE*>(&c), c.state = 2;
            break;
        }
    if (i % 7 == 3)
        for (int k = 0; k < kShells; ++k) {
            Shell& c = s.shells[k];
            if (c.state) continue;
            c.start = now, c.kind = static_cast<int>(PkAny() % 11), c.played = false;
            LsFloats(c.number, 3), LsFloats(c.speed, 3), LsFloats(c.spin, 3);
            for (float& f : c.speed) f = fmodf(f, 90.0f);
            for (double& d : c.at) d = LsFloat();
            for (float& f : c.turn) f = static_cast<float>(PkAny() % 2000) / 1000.0f - 1.0f;
            c.state = 2;
            break;
        }
    for (int k = 0; k < kShells; ++k)
        if (s.shells[k].state == 2 && now - s.shells[k].start > 4 * g_echo.freq) s.shells[k].state = 0;
    for (int k = 0; k < kCurtains; ++k)
        if (s.curtains[k].state == 2 && now - s.curtains[k].start > 8 * g_echo.freq) s.curtains[k].state = 0;
}
static void LsLive(const TableSet& s, LONG64 now, int i, int* next_id) {
    const LONG64 second = g_echo.freq;
    LsLook(s, now, i);
    if (i % 25 < 2) LsStep(*s.steps, now, i);
    if (i % 400 < 30) LsStep(*s.steps, now + 10, i + 1), LsStep(*s.steps, now + 20, i + 2);
    if (i % 7 == 0)
        for (int k = 0; k < kNotes; ++k) {
            SoundNote& n = s.sounds[k];
            if (n.state) continue;
            n.sent.start = now, n.sent.stop = 0, n.sent.sound = LsId(), n.sent.loop = i % 5 == 0, n.sent.voice = i % 4 == 0, n.sent.who = static_cast<BYTE>(i % 3 * 2), n.sent.made = static_cast<BYTE>(i % 5 == 0 && i % 2), n.sent.thing = i % 7 * 1001, n.inst = &n, n.played = true, n.id = 5;
            Identity(n.sent.joint, LsFloat(), LsFloat(), 1), n.sent.shape[5] = static_cast<BYTE>(i);
            n.state = 2;
            break;
        }
    for (int k = 0; k < kNotes; ++k) {
        SoundNote& n = s.sounds[k];
        if (n.state == 2 && n.sent.loop && !n.sent.stop && now - n.sent.start > second) n.sent.stop = now;
        if (n.state == 2 && now - (n.sent.loop ? n.sent.stop ? n.sent.stop : now : n.sent.start) > 2 * second) n.state = 0;
    }
    if (i % 20 == 0)
        for (int k = 0; k < kEffects; ++k) {
            Effect& f = s.effects[k];
            if (f.used) continue;
            f.used = true, f.source = reinterpret_cast<BYTE*>(&f), f.id[0] = PkAny(), f.recipe = LsId(), f.slot = k % 3 - 1, f.wearer = k, f.start = now, f.joint[0] = PkAny(), f.in_world = k % 2;
            break;
        }
    for (int k = 0; k < kEffects; ++k) {
        Effect& f = s.effects[k];
        if (!f.used) continue;
        const bool lasting = k == 0;
        if (!f.stop && (lasting || k % 2)) {
            EffectPlace* p = f.places ? &f.place[(f.places - 1) % kEffectPlaces] : nullptr;
            if (!p || now - p->at > second / 35) p = &f.place[f.places++ % kEffectPlaces], p->at = now;
            LsFloats(p->place, 16), LsLight(p->light), LsPath(p->seen, 9), memset(p->seen + 60, 0, 4);
        } else if (!f.places) {
            EffectPlace& p = f.place[f.places++];
            p.at = now, LsFloats(p.place, 16), LsLight(p.light), LsPath(p.seen, 9), memset(p.seen + 60, 0, 4);
        }
        if (!lasting && !f.fade && now - f.start > second / 2) f.fade = now;
        if (!lasting && !f.stop && now - f.start > second) f.stop = now;
        if (f.stop && now - f.stop > 2 * second) memset(static_cast<void*>(&f), 0, offsetof(Effect, place));
    }
    if (i % 90 == 0)
        for (int k = 0; k < kFx; ++k) {
            FxNote& n = s.moves[k];
            if (n.state) continue;
            n.start = now, n.stop = 0, n.recipe = LsId(), n.seed[1] = PkAny(), n.order = 3, n.rate = 1, n.size = LsFloat(), n.colour = PkAny(), n.places = 0, n.state = 2;
            break;
        }
    for (int k = 0; k < kFx; ++k) {
        FxNote& n = s.moves[k];
        if (n.state != 2) continue;
        if (!n.stop) n.place[n.places % kFxPath].qpc = now, LsPath(n.place[n.places % kFxPath].at, 9), memset(n.place[n.places % kFxPath].at + 60, 0, 4), ++n.places;
        if (!n.stop && now - n.start > second) n.stop = now;
        if (n.stop && now - n.stop > 2 * second) n.state = 0;
    }
    if (s.filed) {
        Filings& p = *s.filed;
        const int at = static_cast<int>(PkAny() % kFiled);
        auto fill = [&](int slot) { p.place[slot].id = LsId(), p.place[slot].file = PkAny() % 80000, p.place[slot].number = PkAny() % 500, FiledIn(&p, slot); };
        auto used = [&]() {
            for (int k = 0; k < kFiled; ++k)
                if (p.place[(at + k) % kFiled].used) return (at + k) % kFiled;
            return -1;
        };
        if (i % 13 == 0 && !p.place[at].used) fill(at);
        if (i % 13 == 5 && !p.place[(at + 1) % kFiled].used) fill((at + 1) % kFiled);
        if (const int slot = i % 31 == 0 ? used() : -1; slot >= 0) FiledOut(&p, slot);
        if (const int slot = i % 47 == 0 ? used() : -1; slot >= 0) FiledOut(&p, slot), fill(slot);
    }
    if (Piece& q = s.pieces[i / 50 % 40]; i % 50 == 25 && q.used) q.loose = now, q.ride = i % 2, q.size[3] = static_cast<float>(i % 7);
    if (i % 50 == 0) {
        Piece& q = s.pieces[i / 50 % 40];
        const bool was = q.used;
        memset(static_cast<void*>(&q), 0, sizeof(q));
        if (!was || i % 100 == 0) q.used = true, q.source = reinterpret_cast<BYTE*>(&q), q.id = ++*next_id, q.model_res = LsId(), q.art_res = LsId(), q.variation[1] = LsId(), q.variations = 2, q.parts = 3, q.joints = 9;
    }
}
static bool g_ls_steps = true;
static LONG64 g_ls_slack = 0;
static const char* LsDiffer(const TableSet& a, const TableSet& b, LONG64 later) {
    auto same_time = [&](LONG64 x, LONG64 y) { return x ? _abs64(y - x - later) <= g_ls_slack : !y; };
    if (a.steps->names != b.steps->names || memcmp(a.steps->name, b.steps->name, sizeof(a.steps->name))) return "names";
    if (g_ls_steps && a.steps->written != b.steps->written) return "how many steps";
    for (int i = 0; g_ls_steps && i < kSteps; ++i) {
        Step x = a.steps->ring[i];
        const Step& y = b.steps->ring[i];
        if (!x.qpc) continue;
        if (!same_time(x.qpc, y.qpc)) return "when a step was";
        x.qpc = y.qpc;
        if (memcmp(&x, &y, sizeof(x))) return "a step";
    }
    for (int i = 0; i < kNotes; ++i) {
        const SoundNote &x = a.sounds[i], &y = b.sounds[i];
        if (x.state != y.state) return "which sounds";
        if (x.state != 2) continue;
        if (!same_time(x.sent.start, y.sent.start) || !same_time(x.sent.stop, y.sent.stop) || !(x.sent.sound == y.sent.sound) || x.sent.loop != y.sent.loop || x.sent.voice != y.sent.voice || x.sent.who != y.sent.who || x.sent.made != y.sent.made || x.sent.thing != y.sent.thing ||
            memcmp(x.sent.joint, y.sent.joint, 0x70)) return "a sound";
        if (y.played || y.inst || y.id != -1) return "a sound is not new there";
    }
    for (int i = 0; i < kEffects; ++i) {
        const Effect &x = a.effects[i], &y = b.effects[i];
        if (x.used != y.used) return "which effects";
        if (!x.used) continue;
        if (y.source || !(x.recipe == y.recipe) || x.slot != y.slot || x.wearer != y.wearer || !same_time(x.start, y.start) || !same_time(x.fade, y.fade) || !same_time(x.stop, y.stop) ||
            memcmp(x.joint, y.joint, 16) || x.in_world != y.in_world) return "an effect";
        for (int k = 1; k <= 16 && k <= x.places; ++k) {
            EffectPlace p = x.place[(x.places - k) % kEffectPlaces];
            if (k > y.places || !same_time(p.at, y.place[(y.places - k) % kEffectPlaces].at)) return "when an effect moved";
            p.at = y.place[(y.places - k) % kEffectPlaces].at;
            if (memcmp(&p, &y.place[(y.places - k) % kEffectPlaces], sizeof(p))) return "an effect's path";
        }
    }
    for (int i = 0; i < kFx; ++i) {
        const FxNote &x = a.moves[i], &y = b.moves[i];
        if ((x.state == 2) != (y.state == 2)) return "which trails";
        if (x.state != 2) continue;
        if (y.source || y.mine || !same_time(x.start, y.start) || !same_time(x.stop, y.stop) || memcmp(&x.recipe, &y.recipe, offsetof(FxNote, places) - offsetof(FxNote, recipe))) return "a trail";
        for (int k = 1; k <= 32 && k <= x.places; ++k) {
            auto p = x.place[(x.places - k) % kFxPath];
            if (k > y.places || !same_time(p.qpc, y.place[(y.places - k) % kFxPath].qpc)) return "when a trail moved";
            p.qpc = y.place[(y.places - k) % kFxPath].qpc;
            if (memcmp(&p, &y.place[(y.places - k) % kFxPath], sizeof(p))) return "a trail's path";
        }
    }
    for (int i = 0; i < kPieces; ++i) {
        const Piece &x = a.pieces[i], &y = b.pieces[i];
        if (x.used != y.used || (x.used && (y.source || !same_time(x.loose, y.loose) || memcmp(&x, &y, offsetof(Piece, loose)) || memcmp(&x.ride, &y.ride, 20)))) return "an item";
    }
    if (a.filed && b.filed) {
        int linked = 0, used = 0;
        for (int i = 0; i < kFiled; ++i) {
            const Filed &p = a.filed->place[i], &q = b.filed->place[i];
            if (p.used != q.used) return "which places in the files";
            if (!p.used) continue;
            ++used;
            if (!(p.id == q.id) || p.file != q.file || p.number != q.number) return "a place in the files";
            if (FiledSlot(*b.filed, p.id) != i) return "a place is not found by its id";
        }
        for (int h = 0; h < kFiledHeads; ++h) {
            int guard = 0;
            for (int s = b.filed->head[h]; s && guard <= kFiled; s = b.filed->next[s - 1], ++guard) ++linked;
        }
        if (linked != used) return "the places' chains";
    }
    if (!a.looks) return nullptr;
    if (a.lamps->count != b.lamps->count) return "how many lamps";
    for (int i = 0; i < a.lamps->count; ++i)
        if (!(a.lamps->light[i].recipe == b.lamps->light[i].recipe)) return "a lamp";
    const Looks &x = *a.looks, &y = *b.looks;
    if (x.look.known != y.look.known || (x.look.known && memcmp(&x.look, &y.look, offsetof(Look, known)))) return "his outfit";
    for (int i = 0; i < kShades; ++i)
        if (x.shade[i].used != y.shade[i].used || (x.shade[i].used && memcmp(&x.shade[i], &y.shade[i], offsetof(Shade, put)))) return "a shader number";
    for (int i = 0; i < kTints; ++i)
        if (x.tint[i].used != y.tint[i].used || (x.tint[i].used && memcmp(&x.tint[i], &y.tint[i], offsetof(Tint, used)))) return "a lamp's colour";
    for (int i = 0; i < kTones; ++i)
        if (x.tone[i].used != y.tone[i].used || (x.tone[i].used && memcmp(&x.tone[i], &y.tone[i], offsetof(Tone, used)))) return "a sound number";
    for (int i = 0; i < kCurtains; ++i) {
        const Curtain &p = a.curtains[i], &q = b.curtains[i];
        if ((p.state == 2) != (q.state == 2)) return "which scan walls";
        if (p.state != 2) continue;
        if (q.scanner || q.his || !same_time(p.start, q.start) || !(p.recipe == q.recipe) || !(p.kind == q.kind) || p.sheet != q.sheet || memcmp(p.at, q.at, 24) || memcmp(p.joint, q.joint, 16) ||
            memcmp(p.place, q.place, 0x40) || memcmp(p.world, q.world, 0x40) || p.in_world != q.in_world) return "a scan wall";
    }
    for (int i = 0; i < kShells; ++i) {
        const Shell &p = a.shells[i], &q = b.shells[i];
        if ((p.state == 2) != (q.state == 2)) return "which empty cases";
        if (p.state == 2 && (q.played || !same_time(p.start, q.start) || p.kind != q.kind || memcmp(p.number, q.number, 12) || memcmp(p.at, q.at, 24 + 60))) return "an empty case";
    }
    return nullptr;
}

static bool g_ls_refuse = false;
static void ListRehearsal() {
    const LONG64 freq = g_echo.freq, later = 987654320, again = 1500000;
    g_echo.freq = 10000000, g_pk_seed = 7;
    static LsSide me, him;
    LsMake(&me), LsMake(&him);
    struct Wire { LONG64 at; int bytes; bool back; BYTE data[1200]; };
    static Wire wire[256];
    constexpr int kPage = 4096;
    BYTE* const edge = static_cast<BYTE*>(VirtualAlloc(nullptr, kPage * 2, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
    DWORD old;
    VirtualProtect(edge + kPage, kPage, PAGE_NOACCESS, &old);
    auto at_edge = [&](const BYTE* d, int n) { return static_cast<BYTE*>(memcpy(edge + kPage - n, d, static_cast<size_t>(n))); };
    LONG64 now = 50000000;
    int step = 0, id = 100000, lost = 0, sent = 0;
    LONG64 total = 0;
    auto put = [&](Courier* c, bool back, int loss) {
        for (int k = 0; k < 8; ++k) {
            static BYTE d[1200];
            const int n = PutParcels(c, now, again, d, sizeof(d));
            if (n == 14 && k) break;
            ++sent, total += n;
            const int copies = static_cast<int>(PkAny() % 100) < loss ? (++lost, 0) : PkAny() % 10 == 0 ? 2 : 1;
            for (int m = 0; m < copies; ++m)
                for (Wire& w : wire)
                    if (!w.at) { w.at = now + 300000 + PkAny() % 400000, w.bytes = n, w.back = back, memcpy(w.data, d, static_cast<size_t>(n)); break; }
            if (n == 14) break;
        }
    };
    auto one = [&](bool live, int loss) {
        now += 166670, ++step;
        if (live) LsLive(me.set, now, step, &id);
        SendTables(&me.tables, &me.courier);
        put(&me.courier, false, loss), put(&him.courier, true, loss);
        bool good = true;
        for (Wire& w : wire) {
            if (!w.at || w.at > now) continue;
            good = GetParcels(w.back ? &me.courier : &him.courier, at_edge(w.data, w.bytes), w.bytes) == w.bytes && good;
            w.at = 0;
        }
        while (const Parcel* p = NextParcel(&him.courier)) good = TakeParcel(&him.tables, at_edge(p->data, p->bytes), p->bytes, later) && good, Opened(&him.courier);
        return good;
    };
    auto settle = [&] {
        bool good = true;
        for (int i = 0; i < 400 && (me.courier.oldest != me.courier.next || i < 10); ++i) good = one(false, 25) && good;
        return good && me.courier.oldest == me.courier.next;
    };
    ForgetTables(&me.tables, false), ForgetTables(&him.tables, true);
    bool good = true;
    for (int i = 0; i < 1200; ++i) good = one(true, 25) && good;
    good = settle() && good;
    const char* wrong = LsDiffer(me.set, him.set, later);
    printf("     (changes: %.1f KB a second of this made-up play)\n", static_cast<double>(me.tables.bytes) / 20480);
    printf("     (20 s over a line that loses 1 in 4: %s; %d of %d packets lost, %d parcels, %d sent again, %d came twice)\n", wrong ? wrong : "all the same", lost, sent, me.tables.parcels, me.courier.again, him.courier.twice);
    Check(good && !wrong, "list: sounds, steps, effects, trails and gear all arrive, once and in order, over a line that loses 1 in 4");
    Check(him.courier.twice > 20 && me.courier.again > 20 && lost > 100 && me.tables.begun == him.tables.begun && me.tables.ended == him.tables.ended && !him.tables.refused, "list: and each is told only once, though packets came doubled, late and swapped");
    const Effect &mine = me.set.effects[0], &his = him.set.effects[0];
    Check(mine.places > kEffectPlaces && mine.places == his.places, "list: a path longer than its room comes through");

    const LONG before = me.set.steps->written;
    for (int i = 0; i < 720; ++i) one(true, 100);
    const bool full = me.courier.next - me.courier.oldest == kParcels;
    good = true;
    for (int i = 0; i < 60; ++i) good = one(true, 25) && good;
    good = settle() && good, wrong = LsDiffer(me.set, him.set, later);
    Check(full && me.set.steps->written > before + 50, "list: with nothing arriving, the waiting list fills up and then stops");
    if (wrong) printf("     (%s)\n", wrong);
    Check(good && !wrong, "list: after 12 seconds without a line everything is the same again");

    const int parcels = me.tables.parcels;
    for (int i = 0; i < 30; ++i) one(false, 0);
    Check(me.tables.parcels == parcels, "list: where nothing is new, nothing is sent");

    static LsSide late;
    LsMake(&late);
    for (int i = 0; i < 40; ++i) LsLive(me.set, now += 166670, ++step, &id);
    ForgetTables(&me.tables, false), ForgetCourier(&me.courier);
    for (Wire& w : wire) w.at = 0;
    him.set = late.set, him.tables = late.tables, him.courier = late.courier;
    const LONG steps = me.set.steps->written;
    for (int i = 0; i < 120; ++i) one(true, 10);
    good = settle();
    const LONG fresh = me.set.steps->written - steps;
    bool same = him.set.steps->written == fresh && fresh > 0;
    for (LONG i = 0; i < fresh; ++i) {
        Step x = me.set.steps->ring[(steps + i) % kSteps];
        x.qpc += later;
        same = same && !memcmp(&x, &him.set.steps->ring[i], sizeof(x));
    }
    const Effect& joined = him.set.effects[0];
    Check(good && same && joined.used && joined.places < me.set.effects[0].places && joined.place[(joined.places - 1) % kEffectPlaces].at == me.set.effects[0].place[(me.set.effects[0].places - 1) % kEffectPlaces].at + later,
          "list: a PC that joins later gets what runs now and none of the old steps");
    Check(!memcmp(him.set.pieces[0].variation, me.set.pieces[0].variation, sizeof(Id) * 4) && him.set.steps->names == me.set.steps->names, "list: and all of his gear");

    int refused = 0, taken = 0;
    bool sane = true;
    int odd[kTables] = {};
    bool again_from_start = false;
    for (int round = 0; round < 3000; ++round) {
        LsLive(me.set, now += 166670, ++step, &id);
        SendTables(&me.tables, &me.courier);
        for (uint32_t n = me.courier.oldest; n != me.courier.next; ++n) {
            Parcel p = me.courier.out[n % kParcels];
            const int flips = static_cast<int>(PkAny() % 4);
            for (int k = 0; k < flips; ++k) p.data[PkAny() % static_cast<uint32_t>(p.bytes)] ^= static_cast<BYTE>(1 << PkAny() % 8);
            if (round % 50 == 0)
                for (int k = 0; k < p.bytes; ++k) p.data[k] = static_cast<BYTE>(PkAny());
            if (round % 11 == 0) p.bytes = 1 + static_cast<int>(PkAny() % static_cast<uint32_t>(p.bytes));
            TakeParcel(&him.tables, at_edge(p.data, p.bytes), p.bytes, later) ? ++taken : (++refused, again_from_start = true);
            if (again_from_start) break;
        }
        me.courier.oldest = me.courier.next;
        if (again_from_start) ForgetTables(&me.tables, false), ForgetTables(&him.tables, true), ForgetCourier(&me.courier), again_from_start = false;
        if (round % 10) continue;
        for (int i = 0; i < him.tables.tables; ++i) {
            const Table& t = him.tables.table[i];
            uint64_t key;
            for (int k = 0; k < t.slots; ++k) {
                const BYTE* e = t.first + static_cast<size_t>(k) * t.stride;
                if (i == 0 ? e[0] != 0 : i == 1 ? !reinterpret_cast<const Step*>(e)->played && reinterpret_cast<const Step*>(e)->qpc : t.live(t, e, k, &key) ) if (!t.good(t, e)) sane = false, ++odd[i];
            }
        }
    }
    printf("     (damaged: %d taken, %d refused; nonsense in table 0 to 12: %d %d %d %d %d %d %d %d %d %d %d %d %d)\n", taken, refused, odd[0], odd[1], odd[2], odd[3], odd[4], odd[5], odd[6], odd[7], odd[8], odd[9], odd[10], odd[11], odd[12]);
    static Shell odd_case;
    auto case_ok = [&] { return him.tables.table[12].good(him.tables.table[12], reinterpret_cast<const BYTE*>(&odd_case)); };
    odd_case.start = 5;
    bool cases_ok = case_ok();
    odd_case.kind = 99, cases_ok = cases_ok && !case_ok(), odd_case.kind = 0;
    odd_case.at[1] = 1e300, cases_ok = cases_ok && !case_ok(), odd_case.at[1] = 0;
    odd_case.speed[2] = NAN, cases_ok = cases_ok && !case_ok(), odd_case.speed[2] = 0;
    odd_case.turn[4] = 50, cases_ok = cases_ok && !case_ok(), odd_case.turn[4] = 0;
    Check(cases_ok && case_ok(), "list: an empty case with nonsense in it is not taken");
    Check(him.tables.tables == 14 && me.tables.bits[13] > 0 && him.set.filed->came > 20 && him.set.filed->went > 5,
          "list: all fourteen tables went through this (the places in the game's files too: told, taken back, a slot used again)");
    Check(sane && refused > 300 && taken > 300, "list: damaged and made-up changes never put nonsense into his tables");
    static BYTE junk[1200];
    bool held = true;
    static Courier lone;
    OpenCourier(&lone);
    for (int round = 0; round < 20000; ++round) {
        const int n = static_cast<int>(PkAny() % 1200);
        for (int k = 0; k < n; ++k) junk[k] = static_cast<BYTE>(PkAny());
        if (round % 2 && n > 14) junk[0] = 1, junk[1] = junk[2] = junk[3] = 0, junk[13] = 0;
        GetParcels(&lone, at_edge(junk, n), n);
        held = held && lone.oldest == 1 && lone.next == 1 && lone.open == 1;
    }
    Check(held && lone.bad > 1000, "list: made-up packets are refused and move nothing");

    static Courier from, to;
    static BYTE first[64], early[64];
    auto send = [&](BYTE* d, BYTE mark) {
        Parcel* p = NewParcel(&from);
        p->data[0] = mark, Post(&from, p, 1);
        return PutParcels(&from, ++now, 1000000, d, 64);
    };
    const int first_bytes = send(first, 1);
    GetParcels(&to, first, first_bytes), Opened(&to);
    static BYTE d[64];
    for (int i = 2; i < kParcels; ++i) {
        from.oldest = from.next;
        const int n = send(d, 2);
        GetParcels(&to, d, n), Opened(&to);
    }
    from.oldest = from.next;
    send(d, 3), from.oldest = from.next;
    const int early_bytes = send(early, 4);
    GetParcels(&to, early, early_bytes);
    const Parcel& waits = to.in[(to.open + 1) % kParcels];
    const bool here = waits.number == to.open + 1 && waits.data[0] == 4;
    to.twice = 0, GetParcels(&to, first, first_bytes);
    Check(here && waits.number == to.open + 1 && waits.data[0] == 4 && to.twice == 1, "list: a very late copy does not push out one that waits");

    static LsSide a1, b1;
    LsMake(&a1), LsMake(&b1);
    LsStep(*a1.set.steps, now, 1), SendTables(&a1.tables, &a1.courier);
    const Parcel& with = a1.courier.out[1];
    const bool once = TakeParcel(&b1.tables, with.data, with.bytes, later) && b1.set.steps->written == 1;
    b1.set.steps->ring[0].played = true;
    Check(once && !TakeParcel(&b1.tables, with.data, with.bytes, later) && b1.set.steps->written == 1 && b1.set.steps->ring[0].played, "list: a step is never taken twice");

    auto hand_made = [&](uint32_t table, uint32_t slot, uint64_t key, const BYTE* entry) {
        static BYTE b[kParcelBytes];
        static Change c;
        BitsOut o(b, sizeof(b));
        memset(static_cast<void*>(&c), 0, sizeof(c));
        c.what = kBegin, c.table = table, c.slot = slot, c.key = key, Gather(a1.tables.table[table], entry, c.word);
        uint32_t none = kNoMore;
        const bool made = PassChange(o, c, a1.tables, KnownTo);
        o.Bits(none, 2);
        return made && TakeParcel(&b1.tables, b, sizeof(b), later);
    };
    const BYTE* const any_step = reinterpret_cast<const BYTE*>(&a1.set.steps->ring[0]);
    const bool far_off = hand_made(1, 1, 1 + kSteps, any_step) || b1.set.steps->written != 1;
    Check(!far_off && hand_made(1, 1, 1, any_step) && b1.set.steps->written == 2, "list: a step with a wrong number at the right place is refused, the right one is not");
    char name[48] = "a name";
    bool room = true;
    for (uint32_t i = 0; i < kNumberNames; ++i) room = hand_made(0, i, i, reinterpret_cast<BYTE*>(name)) && room;
    Check(room && b1.set.steps->names == kNumberNames && !hand_made(0, 0, kNumberNames, reinterpret_cast<BYTE*>(name)) && b1.set.steps->names == kNumberNames, "list: one name more than there is room for is refused");

    auto size = [&](auto make) {
        const LONG64 was = a1.tables.bytes;
        make(), SendTables(&a1.tables, &a1.courier);
        return static_cast<int>(a1.tables.bytes - was);
    };
    const int step_bytes = size([&] { LsStep(*a1.set.steps, now, 0); }), block_bytes = size([&] { LsStep(*a1.set.steps, now, 3); });
    const int sound_bytes = size([&] {
        SoundNote& n = a1.set.sounds[0];
        n.sent.start = now, n.sent.sound = LsId(), Identity(n.sent.joint, 1, 2, 3), n.state = 2;
    });
    printf("     (bytes on the way: a step %d, a whole contact %d, a sound %d)\n", step_bytes, block_bytes, sound_bytes);
    Check(step_bytes < 250 && block_bytes < 300 && sound_bytes < 150, "list: a step, a contact and a sound are small");

    static Tables one_table;
    SetTables(&one_table, late.set);
    static Step s;
    auto block = [&](int at, BYTE v) {
        memset(static_cast<void*>(&s), 0, sizeof(s));
        const uint32_t none = 0xFFFFFFFF;
        s.kind = kOneTime, memcpy(s.raw + 0xA0, &none, 4);
        if (at >= 0) s.raw[at] = v;
        return one_table.table[1].good(one_table.table[1], reinterpret_cast<BYTE*>(&s));
    };
    Check(block(-1, 0) && !block(0, 1) && !block(0xF, 1) && !block(0x99, 1) && !block(0xB0, 8) && !block(0xBF, 8) && !block(0xC3, 8) && !block(0xCF, 1) && !block(0xD2, 1) && !block(0xD3, 1) && !block(0xDF, 1) && block(0x14, 3) &&
              block(0xD0, 1) && block(0xD1, 1) && !block(0xD0, 2) && !block(0xD1, 0x80),
          "list: a contact with something where the game looks for an address is refused; the two yes-or-no bytes of a bullet's hit may be 0 or 1 and nothing else");
    auto step_with = [&](BYTE kind, auto&& change) {
        memset(static_cast<void*>(&s), 0, sizeof(s));
        const uint32_t none = 0xFFFFFFFF;
        s.kind = kind;
        if (kind == kOneTime || kind == kLasting) memcpy(s.raw + 0xA0, &none, 4);
        change();
        return one_table.table[1].good(one_table.table[1], reinterpret_cast<BYTE*>(&s));
    };
    auto raw_at = [&](int at, float v) { memcpy(s.raw + at, &v, 4); };
    const bool step_sane = step_with(kStep, [&] { s.pos[0] = 99000, s.normal[2] = 1, s.dir[0] = -1, s.move[0] = 30; }) && step_with(kRipples, [&] { raw_at(0x40, 1.5f), raw_at(0x44, 0.8f); }) &&
                      step_with(kOneTime, [&] { raw_at(0x50, 5000), raw_at(0x20, 1); });
    const bool step_far_place = !step_with(kStep, [&] { s.pos[1] = 1e30f; }) && !step_with(kStep, [&] { s.pos[2] = -2e6f; });
    const bool step_long_way = !step_with(kStep, [&] { s.normal[0] = 1e30f; }) && !step_with(kSplash, [&] { s.dir[1] = 2e4f; }) && !step_with(kStep, [&] { s.move[3] = 1e30f; });
    const bool step_wild_ring = !step_with(kRipples, [&] { raw_at(0x40, 1e30f); }) && !step_with(kRipples, [&] { raw_at(0x40, -1); }) && !step_with(kRipples, [&] { raw_at(0x44, 1e30f); }) &&
                           !step_with(kRipples, [&] { raw_at(0x30, 1e30f); });
    const bool step_wild_block = !step_with(kOneTime, [&] { raw_at(0x50, 1e30f); }) && !step_with(kLasting, [&] { raw_at(0x24, -3e6f); });
    Check(step_sane && step_far_place && step_long_way && step_wild_ring && step_wild_block, "list: a contact whose place, direction or ring is not of this world is refused");
    {
        static SoundNote sn;
        auto sound_at = [&](float x, float y, float z) {
            memset(static_cast<void*>(&sn), 0, sizeof(sn));
            sn.sent.start = 5, sn.sent.sound = LsId();
            Identity(sn.sent.joint, x, y, z);
            return one_table.table[2].good(one_table.table[2], reinterpret_cast<BYTE*>(&sn));
        };
        Check(sound_at(0.5f, 0, 1) && sound_at(-300, 200, 40) && !sound_at(1e9f, 0, 0) && !sound_at(0, -700, 0) && !sound_at(400, 400, 0),
              "list: a sound note that sits farther from him than anything of his can be is refused");
    }
    {
        static Effect fx;
        static FxNote mv;
        const float wild = 1e30f, nan = NAN;
        const double way_off = 1e30;
        auto effect_with = [&](auto&& change) {
            memset(static_cast<void*>(&fx), 0, sizeof(fx));
            fx.recipe = LsId(), fx.slot = kSam, fx.start = 5, fx.places = 3;
            for (int i = 0; i < 3; ++i) fx.place[i].at = 100 + i;
            change();
            return one_table.table[3].good(one_table.table[3], reinterpret_cast<BYTE*>(&fx));
        };
        auto move_with = [&](auto&& change) {
            memset(static_cast<void*>(&mv), 0, sizeof(mv));
            mv.recipe = LsId(), mv.start = 5, mv.rate = 1, mv.size = 1, mv.places = 3;
            for (int i = 0; i < 3; ++i) mv.place[i].qpc = 100 + i;
            change();
            return one_table.table[4].good(one_table.table[4], reinterpret_cast<BYTE*>(&mv));
        };
        const bool fine = effect_with([] {}) && move_with([] {});
        const bool old_point = !effect_with([&] { memcpy(fx.place[0].place + 12, &nan, 4); }) && !effect_with([&] { memcpy(fx.place[1].seen, &way_off, 8); }) && !effect_with([&] { fx.place[0].light[0x10] = 7; }) &&
                               !move_with([&] { memcpy(mv.place[0].at, &way_off, 8); }) && !move_with([&] { memcpy(mv.place[1].at + 24, &nan, 4); });
        const bool beyond_kept = effect_with([&] { fx.places = 2, memcpy(fx.place[2].place, &nan, 4); });
        const bool wild_numbers = !move_with([&] { mv.rate = wild; }) && !move_with([&] { mv.size = -wild; }) && move_with([&] { mv.rate = 4, mv.size = 0.25f; });
        Check(fine && old_point && beyond_kept && wild_numbers, "list: an effect is refused when any kept point of its path is not of this world, or its rate or size is beyond any sense");
        static Tint lamp;
        auto tint_with = [&](float r, float strength) {
            lamp = {};
            lamp.slot = kSam, lamp.lamp = 0;
            const float c[4] = {r, 0.5f, 0.25f, strength};
            memcpy(lamp.bytes + 2, c, 16);
            return one_table.table[9].good(one_table.table[9], reinterpret_cast<BYTE*>(&lamp));
        };
        static Look look;
        auto look_with = [&](float colour) {
            memset(static_cast<void*>(&look), 0, sizeof(look));
            look.suit = LsId(), look.unit = LsId(), look.colour = colour;
            return one_table.table[7].good(one_table.table[7], reinterpret_cast<BYTE*>(&look));
        };
        static PackedMoment pm;
        auto words_with = [&](int word, float v) {
            memset(static_cast<void*>(&pm), 0, sizeof(pm));
            memcpy(&pm.word[word], &v, 4);
            return SaneWords(pm);
        };
        Check(tint_with(1, 800) && !tint_with(wild, 1) && !tint_with(1, nan) && look_with(0) && look_with(12) && !look_with(wild) && !look_with(nan) && words_with(13, 2.5f) && words_with(24, 29) &&
                  !words_with(13, wild) && !words_with(20, -wild) && !words_with(24, wild),
              "list: a lamp's colour, the outfit's colour number and a moment's glow values are refused when they are beyond any sense");
        const float slips[4][4] = {{0.5f, 1.03f, 0.09f, 0.345f}, {-0.5f, 1.03f, 0.13f, 0.345f}, {0.5f, 1.02f, 0.1f, 0.345f}, {0.0f, -1.13f, 0.12f, 0.405f}};
        static BYTE wheel[8];
        const MarkNote note_was = g_marks.note[0];
        int marks_taken = 0;
        for (const auto& w : slips)
            for (int boost = 0; boost < 2; ++boost) {
                MarkNote& m = g_marks.note[0];
                m.part = wheel, m.at = 1, m.boost = static_cast<BYTE>(boost), m.width = w[3], memcpy(m.place, w, 12);
                lamp = {}, lamp.slot = 0x21, lamp.id = 0xBD, lamp.lamp = 6, MarkBytes(wheel, lamp.bytes);
                marks_taken += one_table.table[9].good(one_table.table[9], reinterpret_cast<BYTE*>(&lamp));
            }
        MarkNote& back = g_marks.note[0];
        back.part = note_was.part, back.at = note_was.at, back.width = note_was.width, back.boost = note_was.boost, memcpy(back.place, note_was.place, 12);
        Check(marks_taken == 8, "list: what my wheels tell of a mark on the ground is taken by the other PC (the numbers of a bike from the run of 2026-12-22, with and without its boost)");
    }

    {
        static LsSide rv_from, rv_to;
        LsMake(&rv_from), LsMake(&rv_to);
        rv_to.tables.table[7].good = [](const Table&, const BYTE*) { return !g_ls_refuse; };
        auto rv_deliver = [&] {
            bool rv_taken = true;
            SendTables(&rv_from.tables, &rv_from.courier);
            for (uint32_t n = rv_from.courier.oldest; n != rv_from.courier.next; ++n) rv_taken = TakeParcel(&rv_to.tables, rv_from.courier.out[n % kParcels].data, rv_from.courier.out[n % kParcels].bytes, later) && rv_taken;
            rv_from.courier.oldest = rv_from.courier.next;
            return rv_taken;
        };
        Look& rv_sent = rv_from.set.looks->look;
        const Look& rv_got = rv_to.set.looks->look;
        rv_sent.suit = LsId(), rv_sent.unit = LsId(), rv_sent.colour = 2, rv_sent.known = true;
        g_ls_refuse = true;
        const bool rv_first = rv_deliver() && !rv_got.known && rv_to.tables.refused == 1;
        g_ls_refuse = false, rv_sent.colour = 3;
        const bool rv_second = rv_deliver() && rv_got.known && rv_got.colour == 3 && rv_to.tables.revived == 1;
        rv_sent.colour = 4;
        const bool rv_third = rv_deliver() && rv_got.known && rv_got.colour == 4 && rv_to.tables.revived == 1;
        g_ls_refuse = true, rv_sent.colour = 5;
        const bool rv_fourth = rv_deliver() && !rv_got.known && rv_to.tables.refused == 2;
        rv_sent.known = false;
        g_ls_refuse = false;
        const bool rv_ended = rv_deliver() && !rv_got.known;
        rv_sent.known = true, rv_sent.colour = 6;
        const bool rv_anew = rv_deliver() && rv_got.known && rv_got.colour == 6 && rv_to.tables.revived == 1;
        if (!(rv_first && rv_second && rv_third && rv_fourth && rv_ended && rv_anew)) printf("      (first %d, second %d, third %d, fourth %d, ended %d, anew %d; refused %d, revived %d)\n", rv_first, rv_second, rv_third, rv_fourth, rv_ended, rv_anew, rv_to.tables.refused, rv_to.tables.revived);
        Check(rv_first && rv_second && rv_third && rv_fourth && rv_ended && rv_anew, "list: an entry that made no sense once is taken up again by the next change that does");
    }

    LARGE_INTEGER a, b, f;
    QueryPerformanceFrequency(&f), QueryPerformanceCounter(&a);
    for (int i = 0; i < 2000; ++i) SendTables(&me.tables, &me.courier);
    QueryPerformanceCounter(&b);
    printf("     (looking through all tables with nothing new: %.1f us)\n", static_cast<double>(b.QuadPart - a.QuadPart) * 1e6 / static_cast<double>(f.QuadPart) / 2000);
    g_echo.freq = freq;
}
