#pragma once

constexpr int kProps = 48, kPropJoints = 200, kPropCovers = 12, kPropsThere = 2048, kPropsMade = 8;
constexpr double kPropGone = 30, kPropNear = 9, kPropLook = 0.4, kPropLongest = 20, kPropSame = 0.8, kPropMadeNear = 5;
struct Prop {
    WeakPtr weak;
    BYTE* e;
    uint64_t rest;
    double at[3];
    bool seen, moves;
    bool made;
    LONG64 loose;
};
struct PropsMine {
    Prop is[kProps] = {};
    int count = 0;
    bool open = false;
    LONG64 looked = 0, ended = 0;
    volatile LONG dead = 0;
    LONG times = 0, moved = 0, unseen = 0, made = 0;
    uint64_t there[kPropsThere] = {};
    int there_n = 0;
    LONG64 made_looked = 0;
};
struct PropCover {
    WeakPtr weak;
    int slot, id;
};
struct PropCovers {
    PropCover is[kPropCovers] = {};
    int asked[kPieces] = {};
    volatile LONG dead = 0;
    LONG hidden = 0, back = 0;
};
inline PropsMine g_props;
inline PropCovers g_covers;
inline bool g_he_uses = false;

inline uint64_t PropRest(BYTE* m) {
    const BYTE* const pose = PoseOf(m);
    const int n = JointCount(pose);
    uint64_t h = 1469598103934665603ull;
    if (n > 0) {
        const float* const j = Rd<const float*>(pose, 0x30);
        for (int i = 0; i < n * 12; ++i) h = (h ^ static_cast<uint64_t>(static_cast<int64_t>(floorf(j[i] * 200 + 0.5f)))) * 1099511628211ull;
    }
    return h;
}
inline bool PropSeen(const BYTE* e) { return (Rd<uint64_t>(e, 0x98) & 6) == 2; }
inline bool PropGone(const BYTE* e) { return !InWorld(e) || (Rd<uint64_t>(e, 0x98) >> 29 & 1); }
template <class F> inline bool OneThing(BYTE* e, F& each) {
    __try {
        return Rd<BYTE*>(e, 0) != g_echo.base + kItemVtables[0] || each(e);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return true;
    }
}
template <class F> inline void EachThing(F each) {
    const BYTE* const all = Global(kEntityManager);
    const BYTE* const list = all ? Rd<const BYTE*>(all, 0x398) : nullptr;
    const int n = list ? Rd<int>(all, 0x3A4) : 0;
    for (int i = 0; i < n && n <= 0x40000; ++i) {
        const uint64_t* const row = reinterpret_cast<const uint64_t*>(list + static_cast<size_t>(i) * 0x20);
        const uintptr_t at = row[2];
        if ((row[0] || row[1]) && at > 0x10000 && at < 0x7FFFFFFFFFFFull && at % 8 == 0 && !OneThing(reinterpret_cast<BYTE*>(at), each)) return;
    }
}
inline bool PropIsPiece(const BYTE* e) {
    for (const Piece& q : g_items.piece)
        if (q.entity == e) return true;
    return e == g_body.entity;
}
inline void PropsBegin(PropsMine& s, const BYTE* sam) {
    for (Prop& p : s.is)
        if (p.e) SetWeak(&p.weak, nullptr), p.e = nullptr;
    s.count = 0, s.there_n = 0, ++s.times;
    EachThing([&](BYTE* e) {
        if (Rd<BYTE*>(e, 0x80) || PropGone(e) || !(Far2(reinterpret_cast<const double*>(e + 0xE8), reinterpret_cast<const double*>(sam + 0xE8)) < kPropNear * kPropNear)) return true;
        if (s.there_n < kPropsThere) s.there[s.there_n++] = Rd<uint64_t>(e, 0x10);
        if (s.count >= kProps - kPropsMade) return true;
        BYTE* const m = ModelOf(e);
        const int joints = m ? JointCount(PoseOf(m)) : 0;
        if (joints < 1 || joints > kPropJoints || PropIsPiece(e)) return true;
        for (int i = 0; i < s.count; ++i)
            if (s.is[i].e == e) return true;
        Prop& p = s.is[s.count++];
        SetWeak(&p.weak, e), p.e = e, p.rest = PropRest(m), p.seen = PropSeen(e), p.moves = p.made = false, p.loose = 0;
        memcpy(p.at, e + 0xE8, 24);
        return true;
    });
    Event("terminal: %d things of the level with joints stand around my Sam", s.count);
}
inline bool IsHolo(BYTE* e);
inline void PropsOfScene(PropsMine& s, const BYTE* sam, LONG64 now) {
    if (s.there_n >= kPropsThere || now - s.made_looked < g_echo.freq / 10) return;
    s.made_looked = now;
    EachThing([&](BYTE* e) {
        if (Rd<BYTE*>(e, 0x80) || PropGone(e) || !PropSeen(e) || !(Far2(reinterpret_cast<const double*>(e + 0xE8), reinterpret_cast<const double*>(sam + 0xE8)) < kPropMadeNear * kPropMadeNear)) return true;
        const uint64_t id = Rd<uint64_t>(e, 0x10);
        for (int i = 0; i < s.there_n; ++i)
            if (s.there[i] == id) return true;
        s.there[s.there_n++] = id;
        BYTE* const m = ModelOf(e);
        const int joints = m ? JointCount(PoseOf(m)) : 0;
        if (joints < 1 || joints > kPropJoints || PropIsPiece(e) || ds2more::LooseOfAnother(kSeat - 1, e) || s.count >= kProps) return s.there_n < kPropsThere;
        Prop& p = s.is[s.count++];
        SetWeak(&p.weak, e), p.e = e, p.rest = 0, p.seen = p.moves = p.made = true, p.loose = now;
        memcpy(p.at, e + 0xE8, 24);
        if (++s.made <= 24) Event("terminal: the scene has made a thing with %d joints, %.1f m from my Sam", joints, sqrt(Far2(p.at, reinterpret_cast<const double*>(sam + 0xE8))));
        return s.there_n < kPropsThere;
    });
}
inline void RecordProps(Frame* f, BYTE* sam, int* left) {
    PropsMine& s = g_props;
    if (!g_two_pcs || s.dead) return;
    BYTE* const ridden = g_items.my_ride;
    Guarded(&s.dead, "what a terminal moves", [&] {
        const LONG64 now = f->qpc, bits = g_echo.s.bits0;
        const bool at = (bits & 1) || ds2more::g_alights || (s.open && (bits & (1ll << 6 | 1ll << 7)));
        if (at && !s.open && (!s.count || now - s.ended > g_echo.freq)) PropsBegin(s, sam);
        if (s.open && !at) s.ended = now;
        s.open = at;
        if (!at && s.count && now - s.ended > static_cast<LONG64>(kPropLongest * g_echo.freq)) s.count = 0;
        if (at && s.open && (bits >> 6 & 1)) PropsOfScene(s, sam, now);
        bool any = at;
        for (int i = 0; i < s.count; ++i) {
            Prop& p = s.is[i];
            BYTE* const e = p.weak.target ? p.weak.target - 0x20 : nullptr;
            BYTE* const m = e && !PropGone(e) ? ModelOf(e) : nullptr;
            if (!m || Rd<BYTE*>(e, 0x80)) continue;
            if (!(Far2(reinterpret_cast<const double*>(e + 0xE8), reinterpret_cast<const double*>(sam + 0xE8)) < kPropGone * kPropGone)) continue;
            const bool seen = PropSeen(e), differs = p.made || seen != p.seen || PropRest(m) != p.rest || !(Far2(reinterpret_cast<const double*>(e + 0xE8), p.at) < 1e-4);
            if (differs && !p.moves) {
                p.moves = true, p.loose = now, ++s.moved;
                if (s.moved <= 24) Event("terminal: a thing with %d joints moves for me: %.1f %.1f %.1f from my Sam%s", JointCount(PoseOf(m)), Rd<double>(e, 0xE8) - Rd<double>(sam, 0xE8),
                                         Rd<double>(e, 0xF0) - Rd<double>(sam, 0xF0), Rd<double>(e, 0xF8) - Rd<double>(sam, 0xF8), seen ? "" : ", not to be seen");
            }
            if (!differs && !at) p.moves = false;
            if (!p.moves) continue;
            any = true;
            if (!seen) continue;
            g_items.prop = e, g_items.my_ride = e;
            const int own = RecordItem(f, sam, e, nullptr, p.loose);
            if (own == kNobody) ++s.unseen;
            else {
                int& mark = g_my_piece[own].mark;
                if (IsHolo(e)) mark = (mark < 0 ? 0 : mark) | kHoloMark;
                WalkLoose(f, sam, e, own, nullptr, 1, left, p.loose);
            }
            g_items.prop = nullptr, g_items.my_ride = ridden;
        }
        if (!any) s.count = 0;
    });
    g_items.prop = nullptr, g_items.my_ride = ridden;
}
inline void CoverEnds(PropCover& c) {
    BYTE* const e = c.weak.target ? c.weak.target - 0x20 : nullptr;
    if (e && !PropGone(e)) reinterpret_cast<void (*)(void*, uint8_t)>(g_echo.base + kShowEntity)(e, 1), ++g_covers.back;
    SetWeak(&c.weak, nullptr), c.slot = -1, c.id = 0;
}
inline void WearHolo();
inline void CoverProps() {
    PropCovers& s = g_covers;
    WearHolo();
    for (int i = 0; i < kPieces && i < ds2more::kLoosePieces; ++i) ds2more::g_loose_piece[kSeat - 1][i] = g_items.piece[i].entity;
    if (s.dead) return;
    Guarded(&s.dead, "the level's own lift", [&] {
        for (PropCover& c : s.is) {
            if (!c.id) continue;
            const Piece& q = g_items.piece[c.slot];
            if (!c.weak.target || !q.entity || q.id != c.id || !q.drawn) CoverEnds(c);
        }
        for (int i = 0; g_he_uses && i < kPieces; ++i) {
            const Piece& q = g_items.piece[i];
            if (!q.entity || !q.drawn || !q.loose || !q.joints || s.asked[i] == q.id) continue;
            s.asked[i] = q.id;
            PropCover* open = nullptr;
            for (PropCover& c : s.is)
                if (!c.id) open = &c;
            if (!open) return;
            EachThing([&](BYTE* e) {
                if (Rd<BYTE*>(e, 0x80) || PropGone(e) || !PropSeen(e) || !(Far2(reinterpret_cast<const double*>(e + 0xE8), reinterpret_cast<const double*>(q.place)) < kPropSame * kPropSame) || PropIsPiece(e)) return true;
                BYTE* const m = ModelOf(e);
                if (!m || !(IdOf(Rd<BYTE*>(m, 0x30)) == q.model_res)) return true;
                SetWeak(&open->weak, e), open->slot = i, open->id = q.id;
                reinterpret_cast<void (*)(void*, uint8_t)>(g_echo.base + kShowEntity)(e, 0);
                if (++s.hidden <= 24) Event("terminal: his %d-jointed thing stands for my level's own one here", q.joints);
                return false;
            });
        }
    });
}
constexpr uint32_t kTypeLayers = 0x41F6BE0, kLayersOf = 0x2C62B0, kLayerSwitch = 0x2BC6F0;
constexpr uint32_t kGlitter = 0x59C395FE;
constexpr uint64_t kGlitters = 1ull << 29;
inline uint64_t DrawnLayers(BYTE* e) {
    const BYTE* const part = DrawnPart(e);
    return part ? Rd<uint64_t>(part, 0x58) : 0;
}
inline bool IsHolo(BYTE* e) { return e && (DrawnLayers(e) & kGlitters); }
inline void SwitchHolo(BYTE* e, bool on) {
    const uint64_t has = DrawnLayers(e);
    if (!has || ((has & kGlitters) != 0) == on || !ModelOf(e)) return;
    if (BYTE* const part = Call<BYTE*>(kLayersOf, e)) Call<void>(kLayerSwitch, part, &kGlitter, -1, static_cast<uint8_t>(on));
}
inline void WearHolo() {
    static volatile LONG dead = 0;
    static LONG step = 0;
    ++step;
    if (dead) return;
    Guarded(&dead, "the hologram's look", [&] {
        for (int i = 0; i < kPieces; ++i) {
            Piece& q = g_items.piece[i];
            if (!q.entity || !q.loose || q.mark < 0 || q.joints < 40 || !PieceAlive(q)) continue;
            const bool on = (q.mark & kHoloMark) != 0;
            const int want = q.mark & ~kHoloMark;
            SwitchHolo(q.entity, on);
            for (BYTE* c = Rd<BYTE*>(q.entity, 0x88); c; c = Rd<BYTE*>(c, 0x90)) {
                SwitchHolo(c, on);
                if (const int has = DrawnMark(c); has >= 0 && has != want) Call<void>(kMarkDrawn, DrawList(c), want);
            }
        }
    });
}
inline void ForgetProps() {
    PropsMine& s = g_props;
    for (Prop& p : s.is)
        if (p.e) SetWeak(&p.weak, nullptr), p.e = nullptr;
    s.count = 0, s.open = false;
}
inline void UncoverProps() {
    for (PropCover& c : g_covers.is)
        if (c.id) CoverEnds(c);
}
inline void LogProps() {
    if (g_log_now) g_log_now("moved by a terminal%s: looked around %ld times, moved for me %ld, made by a scene %ld, not recorded %ld steps | his in place of the level's own %ld, given back %ld%s", g_props.dead ? " (OFF AFTER A FAULT)" : "",
                             g_props.times, g_props.moved, g_props.made, g_props.unseen, g_covers.hidden, g_covers.back, g_covers.dead ? " (OFF AFTER A FAULT)" : "");
}
