#pragma once

namespace ds2coop {

constexpr int kModelTypes = 9, kShades = 1024, kTints = 96, kTones = 96, kLookValues = 48;
constexpr uint32_t kMainUnit = 0x28;
constexpr uint32_t kUnitTable = 0x38;
constexpr struct { int at, bytes; bool number; } kWorn[] = {{0x2E40, 24, true}, {0x2E60, 4, true}, {0x2E6C, 8, true}, {0x2E90, 8, true}, {0x2E89, 3, false}, {0x2E8D, 1, false}};

struct Look {
    Id suit, unit;
    float colour;
    BYTE type, style, hair, skeleton, skeleton_on, hidden, booted, pad;
    BYTE boots[32];
    BYTE worn[kLookValues];
    bool known;
};
struct Shade { uint32_t part, name; int slot, id, count; float value[4], put[4]; bool used, seen, worn; };
struct Tint { int slot, id, lamp; BYTE bytes[20]; bool used, seen; LONG64 last; };
struct Tone { char name[40]; int whole; uint32_t value; bool used; LONG64 at; struct { LONG64 at; uint32_t value; } due[64]; LONG64 last; int came; const char* kept; bool asked; };
struct Looks {
    Look look = {};
    Shade shade[kShades] = {};
    Tint tint[kTints] = {};
    Tone tone[kTones] = {};
    LONG64 hash[kPieces + 1] = {};
    int step = 0;
    LONG no_room = 0, nameless = 0;
};
inline Looks g_looks;
inline Looks g_my_looks;

inline bool BodyNumber(uint32_t name) {
    for (uint32_t k : {0x32D5AE44u, 0x30702E08u, 0x6458942Du, 0x54E8F071u, 0x71017BBAu, 0x139C256Du})
        if (k == name) return true;
    return false;
}
inline bool ReadBody(BYTE* sam, Look* l) {
    const BYTE* mc = ModelControl(sam, 0x5720);
    *l = {};
    if (!mc) return false;
    memcpy(&l->colour, mc + 0x2E20, 4);
    l->type = mc[0x50], l->style = mc[0x2E08], l->hair = mc[0x2E30], l->skeleton = mc[0x2DE8], l->skeleton_on = mc[0x2DF8];
    for (int i = 0; i < 4; ++i) l->hidden |= static_cast<BYTE>((mc[0x5E0 + i * 8] & 1) << i);
    if (const BYTE* boots = SamBootsState(sam, nullptr)) l->booted = 1, memcpy(l->boots, boots, 32);
    int at = 0;
    for (const auto& f : kWorn) memcpy(l->worn + at, mc + f.at, f.bytes), at += f.bytes;
    return l->known = true;
}

inline void ReadLook(BYTE* sam) {
    Look now;
    const BYTE* mc = ModelControl(sam, 0x5720);
    BYTE *art = SamSuit(sam), *table = mc ? Rd<BYTE*>(mc, 0x2E18) : nullptr;
    if (!art || !table || !ReadBody(sam, &now)) return;
    BYTE* const unit = table - kUnitTable;
    now.suit = Name(art);
    now.unit = Rd<BYTE*>(unit, kMainUnit) == art ? Name(unit) : Id{};
    if (None(now.suit) || None(now.unit)) return void(++g_my_looks.nameless);
    CheckSent(&now, offsetof(Look, known), "his look");
    g_my_looks.look = now;
}
inline void ReadShades(BYTE* e, int slot, int id) {
    Looks& g = g_my_looks;
    const BYTE* list;
    int count;
    const LONG64 hash = static_cast<LONG64>(LookOf(e, &list, &count) ^ static_cast<uint64_t>(id) * 0x9E3779B97F4A7C15ull);
    if (hash == g.hash[slot + 1]) return;
    g.hash[slot + 1] = hash;
    for (Shade& s : g.shade) s.seen = false;
    for (int i = 0; i < count; ++i) {
        const BYTE* v = list + i * 0x28;
        const uint32_t part = Rd<uint32_t>(v, 0), name = Rd<uint32_t>(v, 8);
        const int n = v[0x1C];
        float value[4];
        memcpy(value, v + 0xC, 16);
        if (n < 1 || n > 4 || !Finite(value[0]) || !Finite(value[1]) || !Finite(value[2]) || !Finite(value[3])) continue;
        if (slot == kSam && !BodyNumber(name)) continue;
        Shade *it = nullptr, *open = nullptr;
        for (Shade& s : g.shade) {
            if (!s.used) open = open ? open : &s;
            else if (s.slot == slot && s.id == id && s.part == part && s.name == name) { it = &s; break; }
        }
        if (!it && !open) { ++g.no_room; continue; }
        if (!it) it = open, *it = {}, it->part = part, it->name = name, it->slot = slot, it->id = id;
        it->count = n, memcpy(it->value, value, 16), it->used = it->seen = true;
    }
    for (Shade& s : g.shade)
        if (s.used && s.slot == slot && !s.seen) s.used = false;
}
inline void ReadTints(BYTE* e, int slot, int id, uint64_t bits) {
    for (int k = 0; k < g_my_lights->count; ++k) {
        BYTE* const part = bits >> k & 1 ? LampWith(e, g_my_lights->light[k].recipe) : nullptr;
        if (!part) continue;
        Tint *it = nullptr, *open = nullptr;
        for (Tint& t : g_my_looks.tint) {
            if (!t.used) open = open ? open : &t;
            else if (t.slot == slot && t.id == id && t.lamp == k) { it = &t; break; }
        }
        if (!it && !open) { ++g_my_looks.no_room; continue; }
        if (!it) it = open, *it = {}, it->slot = slot, it->id = id, it->lamp = k;
        if (IsMark(part)) MarkBytes(part, it->bytes);
        else memcpy(it->bytes, part + 0x54, 2), memcpy(it->bytes + 2, part + 0x60, 0x11);
        it->used = it->seen = true;
    }
}
inline bool InHand(BYTE* e) {
    const BYTE* own = Rd<BYTE*>(e, 0) == g_echo.base + kWeaponEntity ? static_cast<const BYTE*>(FindComponent(e, kTypeSounds)) : nullptr;
    const BYTE* list = own ? Rd<const BYTE*>(own, 0x78) : nullptr;
    for (int i = 0, n = list ? Rd<int>(own, 0x70) : 0; i < n && i < 64; ++i)
        if (const char* name = Rd<const char*>(list + i * 0x20, 0x18); name && !strcmp(name, "SdParamWeaponAttackerID")) return Rd<int>(list + i * 0x20, 8) != 0;
    return false;
}
inline void ReadTones(BYTE* sam) {
    const BYTE* own = static_cast<const BYTE*>(FindComponent(sam, kTypeSounds));
    const int n = own ? Rd<int>(own, 0x70) : 0;
    const BYTE* list = own ? Rd<const BYTE*>(own, 0x78) : nullptr;
    for (int i = 0; list && i < n && i < 64; ++i) {
        const BYTE* v = list + i * 0x20;
        const char* name = Rd<const char*>(v, 0x18);
        if (!name || name[0] != 'S' || strnlen(name, sizeof(Tone::name)) >= sizeof(Tone::name)) continue;
        const bool whole = Rd<BYTE*>(v, 0) != g_echo.base + kRttiFloat;
        if (!whole && !Finite(Rd<float>(v, 8))) continue;
        Tone *it = nullptr, *open = nullptr;
        for (Tone& t : g_my_looks.tone) {
            if (!t.used) open = open ? open : &t;
            else if (!strcmp(t.name, name)) { it = &t; break; }
        }
        if (!it && !open) { ++g_my_looks.no_room; continue; }
        if (!it) it = open, *it = {}, strcpy_s(it->name, name);
        uint32_t value = Rd<uint32_t>(v, 8);
        if (!strcmp(name, "SdParamVehicleMyVehicle")) value = 0;
        if (it->used && it->value == value && it->whole == static_cast<int>(whole)) continue;
        if (it->used && !whole) {
            const float was = Rd<float>(reinterpret_cast<const BYTE*>(&it->value), 0), now = Rd<float>(v, 8);
            if (fabsf(now - was) < 0.01f * fabsf(was) && fabsf(now) > 1e-4f) continue;
        }
        it->whole = whole, it->value = value, it->at = Clock(), it->used = true;
    }
}
inline void DropTints(LONG64 now) {
    for (Tint& t : g_my_looks.tint)
        if (t.seen) t.last = now;
        else if (t.used && now - t.last > 4 * g_echo.freq) t.used = false;
}
inline void RecordLooks(BYTE* sam, const Frame* f) {
    Looks& g = g_my_looks;
    ReadLook(sam);
    ++g.step;
    if (g.step % 4 == 0) ReadTones(sam);
    if (g.step % 4 == 2 && g_items.my_ride) ReadTones(g_items.my_ride);
    if (g.step % 10 == 0) ReadShades(sam, kSam, 0);
    for (Tint& t : g.tint) t.seen = false;
    ReadTints(sam, kSam, 0, f->lights);
    for (int k = 0; k < f->items; ++k) {
        const ItemNow& n = f->item[k];
        Piece& q = g_my_piece[n.slot];
        const BYTE* const kind = q.source ? Rd<BYTE*>(q.source, 0) : nullptr;
        if (q.look && (g.step + n.slot) % 8 && (kind == g_echo.base + kItemVtables[1] || kind == g_echo.base + kItemVtables[2])) ReadShades(q.source, n.slot, n.id);
        if ((g.step + n.slot) % 8 == 0 || !q.look) {
            q.look = 1, ReadShades(q.source, n.slot, n.id);
            Guarded(&g_items.marks_dead, "drawing marks", [&] { if (const int mark = DrawnMark(q.source); mark >= 0) q.mark = mark | (q.loose && IsHolo(q.source) ? kHoloMark : 0); });
        }
        ReadTints(q.source, n.slot, n.id, n.lights);
        if (g.step % 4 == 1 && q.source && InHand(q.source)) ReadTones(q.source);
    }
    DropTints(Clock());
    for (Shade& s : g.shade)
        if (s.used && s.slot != kSam && (!g_my_piece[s.slot].used || g_my_piece[s.slot].id != s.id)) s.used = false;
}
inline void ForgetMyLooks() {
    for (Shade& s : g_my_looks.shade) s.used = false;
    for (Tint& t : g_my_looks.tint) t.used = false;
    for (Tone& t : g_my_looks.tone) t.used = false;
    memset(g_my_looks.hash, 0, sizeof(g_my_looks.hash));
    g_my_looks.look.known = false;
}

inline BYTE* g_unit_kind = nullptr;
inline BYTE* HisSuit(BYTE** table) {
    const Look& l = g_looks.look;
    if (!g_unit_kind && g_echo.sam_entity) {
        const BYTE* mc = ModelControl(static_cast<BYTE*>(g_echo.sam_entity), 0x5720);
        BYTE* const mine = mc ? Rd<BYTE*>(mc, 0x2E18) : nullptr;
        if (mine) g_unit_kind = Rd<BYTE*>(mine - kUnitTable, 0);
    }
    if (!l.known || !g_unit_kind) return nullptr;
    BYTE *art = Find(l.suit, Kind::Art), *unit = Find(l.unit, Kind::Any);
    if (!art || !unit || Rd<BYTE*>(unit, 0) != g_unit_kind || Rd<BYTE*>(unit, kMainUnit) != art) return nullptr;
    *table = unit + kUnitTable;
    return art;
}
struct Want {
    Look look;
    BYTE *suit, *table;
};
inline Want g_want = {};
inline void Wanted(BYTE* sam) {
    Want& w = g_want;
    w.suit = w.table = nullptr;
    if (g_apart) {
        w.look = g_looks.look;
        w.suit = HisSuit(&w.table);
        return;
    }
    if (!sam || !ReadBody(sam, &w.look)) return void(w.look.known = false);
    w.suit = SamSuit(sam), w.table = Rd<BYTE*>(ModelControl(sam, 0x5720), 0x2E18);
}
inline BYTE* HisPart(int slot, int id) {
    if (slot == kSam) return g_body.suit ? g_body.entity : nullptr;
    Piece& q = g_items.piece[slot];
    return q.used && q.id == id && q.runs > 0 && PieceAlive(q) ? q.entity : nullptr;
}
inline bool HasShade(BYTE* e, const Shade& s) {
    const BYTE* list;
    int count;
    LookOf(e, &list, &count);
    for (int i = 0; i < count; ++i)
        if (const BYTE* v = list + i * 0x28; !memcmp(v, &s.part, 4) && !memcmp(v + 8, &s.name, 4) && !memcmp(v + 0xC, s.value, static_cast<size_t>(s.count) * 4)) return true;
    return false;
}
inline void SetShade(BYTE* e, const Shade& s) {
    alignas(16) float value[4];
    memcpy(value, s.value, 16);
    if (BYTE* art = ArtOf(e)) Call<bool>(kSetShaderValue, art, &s.name, static_cast<const float*>(value), s.count, &s.part);
}
inline const BYTE* TintFor(int slot, int id, int lamp) {
    for (const Tint& t : g_looks.tint)
        if (t.used && t.slot == slot && t.id == id && t.lamp == lamp) return t.bytes;
    return nullptr;
}
inline const char* KeptName(const char* name) {
    static char kept[kTones * 8][sizeof(Tone::name)] = {};
    static bool full_told = false;
    for (auto& k : kept) {
        if (!k[0]) strcpy_s(k, name);
        if (!strcmp(k, name)) return k;
    }
    if (!full_told) full_told = true, Event("sound numbers: more than %d different names have come: new ones are not set until the game is started anew", static_cast<int>(ARRAYSIZE(kept)));
    return nullptr;
}
inline void WearTones() {
    for (Tone& t : g_looks.tone) {
        if (t.used && !t.asked) t.asked = true, t.kept = KeptName(t.name);
        const char* name = t.used ? t.kept : nullptr;
        if (!name) continue;
        const int room = ARRAYSIZE(t.due);
        if (t.at != t.last || !t.came) t.due[t.came % room] = {t.at, t.value}, t.last = t.at, ++t.came;
        int i = t.came - 1;
        while (i > 0 && i > t.came - room && t.due[i % room].at > g_show.event) --i;
        const uint32_t bits = t.due[i % room].value;
        float value;
        memcpy(&value, &bits, 4);
        if (t.whole) Call<void>(kSoundInt, static_cast<BYTE*>(g_body.entity), name, static_cast<int>(bits));
        else reinterpret_cast<void (*)(BYTE*, const char*, float)>(g_echo.base + kSoundNumber)(g_body.entity, name, value);
    }
}
inline void WearShades() {
    bool anew[kPieces] = {};
    for (int i = 0; i < kPieces; ++i) {
        Piece& q = g_items.piece[i];
        BYTE* e = q.entity && !q.look ? HisPart(i, q.id) : nullptr;
        if (e) anew[i] = true, q.look = 1;
        if (q.entity && q.mark >= 0 && (g_looks.step + i) % 8 == 0 && HisPart(i, q.id))
            Guarded(&g_items.marks_dead, "drawing marks", [&] {
                const int has = DrawnMark(q.entity);
                if (const int want = q.mark & ~kHoloMark; has >= 0 && has != want) Call<void>(kMarkDrawn, DrawList(q.entity), want), ++g_items.marks;
            });
    }
    const bool body = ++g_looks.step % 10 == 0;
    for (Shade& s : g_looks.shade) {
        if (!s.used || (s.worn && !memcmp(s.put, s.value, 16) && !(s.slot == kSam ? body : anew[s.slot]))) continue;
        BYTE* e = HisPart(s.slot, s.id);
        if (!e) continue;
        if (s.slot != kSam || !HasShade(e, s)) SetShade(e, s), ++(s.slot == kSam ? g_body.numbers : g_items.look_sets);
        s.worn = true, memcpy(s.put, s.value, 16);
    }
}
}
