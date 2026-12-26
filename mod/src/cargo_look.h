#pragma once

constexpr uint32_t kCargoManager = 0x623EA48;
constexpr uint32_t kTypeBaggagePart = 0x436C9F0;
constexpr uint32_t kBaggageHelper = 0x327C858;
constexpr int kPlaceBytes = 0x160, kPlacesMost = 0x8000;
constexpr int kCargoNoted = 256, kCargoSpare = 8, kCargoKinds = 48;

struct CargoNote {
    BYTE* body;
    double far2;
    const BYTE* piece;
    uint64_t id;
};
struct CargoLook {
    CargoNote note[kCargoNoted] = {};
    int notes = 0;
    BYTE* in[kPieces] = {};
    int ins = 0;
    int left = 0;
    BYTE* now = nullptr;
    int on_him = 0, on_ride = 0, shown = 0, no_room = 0, left_out = 0, unseen = 0;
    int most = 0, most_no_room = 0, kinds = 0;
    uint32_t kind[kCargoKinds] = {};
    LONG64 cost = 0, worst = 0, steps = 0;
    volatile LONG dead = 0;
};
inline CargoLook g_cargo_look;

inline void RecordLayer(Frame* f, BYTE* c, int slot);

inline const BYTE* PieceOfBody(BYTE* e) {
    const BYTE* const helper = Rd<const BYTE*>(e, 0x190);
    if (!helper || Rd<const BYTE*>(helper, 0) != g_echo.base + kBaggageHelper) return nullptr;
    const BYTE *const part = static_cast<const BYTE*>(FindComponent(e, kTypeBaggagePart)), *const piece = part ? Rd<const BYTE*>(part, 0x50) : nullptr;
    const BYTE *const manager = Rd<const BYTE*>(g_echo.base, kCargoManager), *const first = manager ? Rd<const BYTE*>(manager, 0x38) : nullptr;
    if (!piece || !first || piece < first) return nullptr;
    const size_t off = static_cast<size_t>(piece - first);
    if (off % kPlaceBytes || off / kPlaceBytes >= static_cast<size_t>(Rd<int>(manager, 0x30))) return nullptr;
    return Rd<const BYTE*>(piece, 0xF8) == e + 0x20 ? piece : nullptr;
}
inline bool CargoSlot(BYTE type) { return type <= 1 || (type >= 4 && type <= 9) || type == 64; }

inline bool NoteCargo(const BYTE* sam, BYTE* item) {
    CargoLook& s = g_cargo_look;
    bool is = false;
    Guarded(&s.dead, "cargo on his back", [&] {
        const BYTE* const piece = PieceOfBody(item);
        const BYTE *const slot = piece ? Rd<const BYTE*>(piece, 0x98) : nullptr, *const what = piece ? Rd<const BYTE*>(piece, 0x38) : nullptr;
        if (!slot || !what || !CargoSlot(slot[0])) return;
        is = true;
        if (what[0x49] == 6 || what[0x7C]) return void(++s.left_out);
        const BYTE* const carrier = Rd<const BYTE*>(slot, 8);
        const bool ride = carrier && carrier[0x10] >= 4 && carrier[0x10] <= 6;
        ++(ride ? s.on_ride : s.on_him);
        const uint32_t hash = Rd<uint32_t>(what, 0x44);
        int k = 0;
        while (k < s.kinds && s.kind[k] != hash) ++k;
        if (k == s.kinds && k < kCargoKinds) s.kind[s.kinds++] = hash;
        if (s.notes == kCargoNoted) return void(++s.no_room);
        double d[3];
        for (int i = 0; i < 3; ++i) d[i] = Rd<double>(item, 0xE8 + i * 8) - Rd<double>(sam, 0xE8 + i * 8);
        d[2] -= 1.2;
        double far2 = d[0] * d[0] + d[1] * d[1] + d[2] * d[2];
        for (int i = 0; i < s.ins; ++i)
            if (s.in[i] == item) far2 *= 0.7;
        s.note[s.notes++] = {item, far2, piece, Rd<uint64_t>(piece, 0x18)};
    });
    return is;
}
inline void CargoBegins() {
    CargoLook& s = g_cargo_look;
    s.notes = s.on_him = s.on_ride = s.shown = s.no_room = s.left_out = s.unseen = 0, s.left = 2000;
}
inline void RecordCargo(Frame* f, BYTE* sam) {
    CargoLook& s = g_cargo_look;
    if (!s.notes && !s.ins) return;
    const LONG64 t0 = Now();
    s.ins = 0;
    Guarded(&s.dead, "cargo on his back", [&] {
        for (int i = 1; i < s.notes; ++i) {
            const CargoNote n = s.note[i];
            int k = i;
            for (; k > 0 && s.note[k - 1].far2 > n.far2; --k) s.note[k] = s.note[k - 1];
            s.note[k] = n;
        }
        for (int i = 0; i < s.notes; ++i) {
            BYTE* const e = s.note[i].body;
            BYTE* const m = ModelOf(e);
            if (f->items >= kPieces - kCargoSpare || f->joints + (m ? JointCount(PoseOf(m)) : 0) > kFrameJoints) {
                ++s.no_room;
                continue;
            }
            s.now = e;
            const int own = RecordItem(f, sam, e, nullptr, 0);
            if (own == kNobody) {
                ++s.unseen;
                continue;
            }
            s.in[s.ins++] = e, ++s.shown;
            int left = 16;
            for (BYTE* c = Rd<BYTE*>(e, 0x88); c && left-- > 0; c = Rd<BYTE*>(c, 0x90))
                if (Rd<BYTE*>(c, 0) == g_echo.base + kCoverVtable) RecordLayer(f, c, own);
        }
    });
    s.now = nullptr;
    const int all = s.on_him + s.on_ride;
    s.most = all > s.most ? all : s.most, s.most_no_room = s.no_room > s.most_no_room ? s.no_room : s.most_no_room;
    const LONG64 took = Now() - t0;
    s.cost += took, s.worst = took > s.worst ? took : s.worst, ++s.steps;
}
inline void LogCargoLook() {
    const CargoLook& s = g_cargo_look;
    const double us = 1e6 / static_cast<double>(g_echo.freq);
    g_log_now("cargo look: on his back %d, on his vehicle %d (shown %d, no room %d, body bags and animals left out %d, not to be seen %d; most ever %d, without room %d), kinds seen %d%s, cost %.0f us on average, %.0f at worst%s", s.on_him,
              s.on_ride, s.shown, s.no_room, s.left_out, s.unseen, s.most, s.most_no_room, s.kinds, s.kinds == kCargoKinds ? " or more" : "", s.steps ? static_cast<double>(s.cost) * us / static_cast<double>(s.steps) : 0.0,
              static_cast<double>(s.worst) * us, s.dead ? " | OFF AFTER A FAULT" : "");
}
