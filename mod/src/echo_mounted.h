#pragma once

constexpr uint32_t kSetOwner = 0x1DE4850;
constexpr uint32_t kOwnerWord = 0x338;
constexpr uint32_t kEquipmentEntity = 0x3398CA0;
constexpr uint32_t kOutlineVtable = 0x32834F0, kTypeOutline = 0x437CFD0;
constexpr uint32_t kAttachmentVtable = 0x33B12E0, kTypeAttachment = 0x44BFC60;
constexpr uint32_t kNpcSightVtable = 0x333C528, kTypeNpcSight = 0x443FCD0;
constexpr uint32_t kBreaks = 0x2025680;
constexpr uint32_t kLetFall = 0x1CBE860;
constexpr uint32_t kLetGoBreak = 0x2025BB3, kLetGoCage[2] = {0x113A333, 0x113A557}, kLetGoMagazine = 0x1FA8148, kLetGoCase = 0x1FB2B15, kLetGoThrown = 0x1FDA8C8;
constexpr int kLetGoNotes = 8, kLaserEvery = 16;

struct LetGoNote {
    WeakPtr weak;
    volatile LONG state;
    LONG64 at;
};
struct Mounted {
    BYTE* volatile my_mount = nullptr;
    bool sits_as_read = false;
    volatile LONG mount_dead = 0;
    LONG sat = 0, mount_left_out = 0, hung_other = 0;
    const BYTE* other = nullptr;
    BYTE* volatile outline = nullptr;
    LONG64 outline_seen = 0;
    bool outline_as_read = false;
    volatile LONG outline_dead = 0;
    LONG outlines = 0, outline_parts = 0;
    LONG64 held_at[kPieces] = {};
    volatile LONG held = 0, held_short = 0, held_slow = 0;
    float held_most = 0;
    Detour breaks, let_go;
    bool on = false;
    LetGoNote note[kLetGoNotes] = {};
    volatile LONG parts_dead = 0;
    volatile LONG my_breaks = 0, other_breaks = 0, noted = 0, full = 0, by_cage = 0, by_magazine = 0, by_case = 0, by_thrown = 0, by_other = 0, not_mine = 0;
    LONG followed = 0, gone = 0, never_in = 0;
    volatile LONG cage_hung = 0, cage_plain = 0;
    bool lasers_as_read = false;
    volatile LONG laser_dead = 0;
    LONG looks = 0, weapons = 0, with_part = 0, with_beam = 0, beam_on = 0, npc_sight = 0;
    bool beam_was_on = false, npc_told = false, beam_told = false;
};
inline Mounted g_mounted;

inline int RecordItem(Frame* f, BYTE* sam, BYTE* item, BYTE* shoes, LONG64 loose);
inline void Walk(Frame* f, BYTE* sam, BYTE* parent, int slot, BYTE* shoes, int depth, int* left);
inline void FollowPiece(BYTE* item, LONG64 now, LONG64 loose);
inline bool Listening();

inline int WhoseMounted(const BYTE* e) { return !e ? 0 : e == g_mounted.my_mount ? 1 : e == g_mounted.outline ? -1 : 0; }

inline BYTE* PartOfKind(const BYTE* e, uint32_t vtable) {
    const int n = Rd<int>(e, 0xA0);
    BYTE** c = Rd<BYTE**>(e, 0xA8);
    for (int i = 0; c && i < n && i < 256; ++i)
        if (c[i] && Rd<BYTE*>(c[i], 0) == g_echo.base + vtable) return c[i];
    return nullptr;
}
inline bool IsOutline(const BYTE* sam, BYTE* item, LONG64 stamp) {
    if (g_mounted.outline_dead || !g_mounted.outline_as_read) return false;
    bool is = false;
    __try {
        const BYTE* up = Rd<const BYTE*>(item, 0x80);
        if (up == sam && PartOfKind(item, kOutlineVtable)) {
            if (g_mounted.outline != item && g_mounted.outlines++ < 4)
                Event("mounted: the placing outline of a structure tool hangs on Sam (object %X, %s): left out, it is for the one who places",
                      static_cast<uint32_t>(Rd<BYTE*>(item, 0) - g_echo.base), (Rd<uint64_t>(item, 0x98) & 6) == 2 ? "shown" : "hidden");
            g_mounted.outline = item, g_mounted.outline_seen = stamp;
            is = true;
        } else if (const BYTE* const known = g_mounted.outline; known && g_mounted.outline_seen == stamp && up && up != sam) {
            for (int i = 0; up && i < 6 && !is; ++i, up = Rd<const BYTE*>(up, 0x80)) is = up == known;
            if (is) ++g_mounted.outline_parts;
        }
    } __except (FeatureFault(GetExceptionInformation(), &g_mounted.outline_dead, "placing outline")) {
        is = false, g_mounted.outline = nullptr;
    }
    return is;
}
inline void PlaceHeld(int slot, double far2, LONG64 from, LONG64 to) {
    if (slot < 0 || slot >= kPieces || g_mounted.held_at[slot] == to) return;
    g_mounted.held_at[slot] = to;
    InterlockedIncrement(&g_mounted.held);
    if (far2 < 0.25) InterlockedIncrement(&g_mounted.held_short);
    if (to - from > g_echo.freq / 25) InterlockedIncrement(&g_mounted.held_slow);
    const float metres = far2 == far2 && far2 < 1e6 ? static_cast<float>(sqrt(far2)) : 0;
    if (metres > g_mounted.held_most) g_mounted.held_most = metres;
}
inline thread_local bool t_my_break = false;
inline uint64_t BreaksHook(BYTE* part, uint64_t a, uint64_t b, uint64_t c) {
    const bool was = t_my_break;
    __try {
        BYTE* const weapon = part && Listening() && !g_mounted.parts_dead ? Rd<BYTE*>(part, 0x50) : nullptr;
        const int who = weapon ? WhoseSound(weapon) : -1;
        t_my_break = who == 0 || who == 1;
        if (weapon) InterlockedIncrement(t_my_break ? &g_mounted.my_breaks : &g_mounted.other_breaks);
    } __except (FeatureFault(GetExceptionInformation(), &g_mounted.parts_dead, "parts that break off")) {
        t_my_break = false;
    }
    const uint64_t r = reinterpret_cast<uint64_t (*)(BYTE*, uint64_t, uint64_t, uint64_t)>(g_mounted.breaks.call_original)(part, a, b, c);
    t_my_break = was;
    return r;
}
inline void NoteLetGo(BYTE* e) {
    for (LetGoNote& n : g_mounted.note) {
        if (n.state || InterlockedCompareExchange(&n.state, 1, 0)) continue;
        SetWeak(&n.weak, e);
        n.at = Clock();
        InterlockedExchange(&n.state, 2);
        return void(InterlockedIncrement(&g_mounted.noted));
    }
    InterlockedIncrement(&g_mounted.full);
}
inline uint64_t LetGoHook(BYTE* e, uint64_t a, uint64_t b, uint64_t c) {
    const uint32_t back = static_cast<uint32_t>(CameFrom(g_mounted.let_go, _ReturnAddress()) - g_echo.base);
    const uint64_t r = reinterpret_cast<uint64_t (*)(BYTE*, uint64_t, uint64_t, uint64_t)>(g_mounted.let_go.call_original)(e, a, b, c);
    if (!e || g_echo.off || g_mounted.parts_dead) return r;
    if (back != kLetGoBreak) {
        const bool cage = back == kLetGoCage[0] || back == kLetGoCage[1];
        InterlockedIncrement(cage ? &g_mounted.by_cage : back == kLetGoMagazine ? &g_mounted.by_magazine : back == kLetGoCase ? &g_mounted.by_case :
                             back == kLetGoThrown ? &g_mounted.by_thrown : &g_mounted.by_other);
        if (cage) __try {
                if (Rd<BYTE*>(e, 0x80)) InterlockedIncrement(&g_mounted.cage_hung);
                if (!Rd<BYTE*>(e, 0xD8)) InterlockedIncrement(&g_mounted.cage_plain);
            } __except (EXCEPTION_EXECUTE_HANDLER) {
            }
        return r;
    }
    if (!t_my_break) return InterlockedIncrement(&g_mounted.not_mine), r;
    __try {
        NoteLetGo(e);
    } __except (FeatureFault(GetExceptionInformation(), &g_mounted.parts_dead, "parts that break off")) {
    }
    return r;
}
inline void TakeLetGo(const BYTE* sam, LONG64 now) {
    Guarded(&g_mounted.parts_dead, "parts that break off", [&] {
        for (LetGoNote& n : g_mounted.note) {
            if (n.state != 2) continue;
            BYTE* const e = n.weak.target ? n.weak.target - 0x20 : nullptr;
            const bool in_world = e && InWorld(e);
            if (e && !in_world && Clock() - n.at < g_echo.freq / 2) continue;
            if (!e) ++g_mounted.gone;
            else if (!in_world) ++g_mounted.never_in;
            else {
                double far2 = 0;
                for (int i = 0; i < 3; ++i) far2 += (Rd<double>(e, 0xE8 + i * 8) - Rd<double>(sam, 0xE8 + i * 8)) * (Rd<double>(e, 0xE8 + i * 8) - Rd<double>(sam, 0xE8 + i * 8));
                if (g_mounted.followed++ < 8)
                    Event("mounted: a part broke off my melee weapon (object %X, model %X, %s, %s) and is followed where it falls, %.1f m from Sam",
                          static_cast<uint32_t>(Rd<BYTE*>(e, 0) - g_echo.base), Rd<BYTE*>(e, 0xC8) ? static_cast<uint32_t>(Rd<BYTE*>(Rd<BYTE*>(e, 0xC8), 0) - g_echo.base) : 0,
                          Rd<BYTE*>(e, 0xD8) ? "with a parts list" : "no parts list", Rd<BYTE*>(e, 0x80) ? "hangs on something" : "hangs on nothing", sqrt(far2));
                FollowPiece(e, 0, now);
            }
            SetWeak(&n.weak, nullptr);
            InterlockedExchange(&n.state, 0);
        }
    });
}
inline void WatchLasers(BYTE* sam) {
    if (g_mounted.laser_dead || !g_mounted.lasers_as_read || g_mounted.looks++ % kLaserEvery) return;
    Guarded(&g_mounted.laser_dead, "laser sight watch", [&] {
        bool lit = false;
        auto look = [&](BYTE* weapon) {
            ++g_mounted.weapons;
            const BYTE* const part = PartOfKind(weapon, kAttachmentVtable);
            const BYTE* const beam = part ? Rd<const BYTE*>(part, 0x68) : nullptr;
            g_mounted.with_part += part != nullptr, g_mounted.with_beam += beam != nullptr;
            lit = lit || (beam && part[0x74]);
            if (beam && !g_mounted.beam_told) g_mounted.beam_told = true, Event("mounted: a weapon of Sam has a laser sight (object %X): its beam is not copied yet", static_cast<uint32_t>(Rd<BYTE*>(weapon, 0) - g_echo.base));
            if (PartOfKind(weapon, kNpcSightVtable)) {
                ++g_mounted.npc_sight;
                if (!g_mounted.npc_told) g_mounted.npc_told = true, Event("mounted: a weapon of Sam has the laser sight part of an enemy's gun: its beam is not copied yet");
            }
        };
        int most = 64;
        for (BYTE* c = Rd<BYTE*>(sam, 0x88); c && most-- > 0; c = Rd<BYTE*>(c, 0x90))
            if (Rd<BYTE*>(c, 0) == g_echo.base + kWeaponEntity) look(c);
        if (BYTE* const mount = g_mounted.my_mount) look(mount);
        if (lit && !g_mounted.beam_was_on && g_mounted.beam_on++ < 6) Event("mounted: the laser sight of a weapon of Sam went on: the other player sees no beam");
        g_mounted.beam_was_on = lit;
    });
}
inline void RecordMounted(Frame* f, BYTE* sam, BYTE* parent, int* left) {
    if (g_mounted.outline && g_mounted.outline_seen != f->qpc) g_mounted.outline = nullptr;
    TakeLetGo(sam, f->qpc);
    BYTE* mount = nullptr;
    const int items = f->items, joints = f->joints, faces = f->faces, layers = f->layers;
    if (!parent) g_mounted.other = nullptr;
    if (parent && g_mounted.sits_as_read && !g_mounted.mount_dead) {
        Guarded(&g_mounted.mount_dead, "what he sits at", [&] {
            const BYTE* const kind = Rd<BYTE*>(parent, 0);
            if ((kind != g_echo.base + kWeaponEntity && kind != g_echo.base + kEquipmentEntity) || Rd<BYTE*>(parent, kOwnerWord) != sam + 0x20) {
                if (IsRide(parent) || parent == g_mounted.other) return;
                if (g_mounted.hung_other++ < 4)
                    Event("mounted: Sam hangs on a thing that is neither a vehicle nor a weapon or device he owns (object %X): nothing of it is copied", static_cast<uint32_t>(kind - g_echo.base));
                return void(g_mounted.other = parent);
            }
            mount = parent;
            const int own = RecordItem(f, sam, parent, nullptr, 0);
            if (own != kNobody) Walk(f, sam, parent, own, nullptr, 1, left);
            else if (parent != g_mounted.my_mount) ++g_mounted.mount_left_out;
        });
        if (g_mounted.mount_dead) mount = nullptr, f->items = items, f->joints = joints, f->faces = faces, f->layers = layers;
    }
    if (mount && mount != g_mounted.my_mount && g_mounted.sat++ < 8)
        Event("mounted: Sam sits at a weapon (object %X, %d things of it are copied): its sounds, flash and cases are his now", static_cast<uint32_t>(Rd<BYTE*>(mount, 0) - g_echo.base), f->items - items);
    g_mounted.my_mount = mount;
    WatchLasers(sam);
}
inline void ForgetMounted() {
    g_mounted.my_mount = g_mounted.outline = nullptr, g_mounted.other = nullptr;
    for (LetGoNote& n : g_mounted.note)
        if (n.state == 2) SetWeak(&n.weak, nullptr), InterlockedExchange(&n.state, 0);
}
inline void LogMounted() {
    if (!g_log_now) return;
    const Mounted& m = g_mounted;
    g_log_now("mounted: sat down at a weapon%s %ld times (sits at one now: %s; not copied %ld; hung on something else %ld times) | placing outlines%s left out %ld, things on them %ld | "
              "pieces that jumped instead of sliding %ld (under half a metre %ld, moments more than 40 ms apart %ld, farthest %.2f m) | "
              "loose things placed in the world in %ld steps (Sam's pose of that moment was not there in %ld), slid over 3 m or more because they flew %ld times (fastest %.0f m/s)",
              !m.sits_as_read ? " OFF (BYTES DIFFER)" : m.mount_dead ? " OFF AFTER A FAULT" : "", m.sat, m.my_mount ? "yes" : "no", m.mount_left_out, m.hung_other,
              !m.outline_as_read ? " OFF (BYTES DIFFER)" : m.outline_dead ? " OFF AFTER A FAULT" : "", m.outlines, m.outline_parts, m.held, m.held_short, m.held_slow, m.held_most,
              g_items.in_world, g_items.not_in_world, g_items.flew, g_items.flew_fastest);
    g_log_now("mounted 2: parts off a melee weapon%s: breaks of mine %ld, of others %ld | noted %ld, followed %ld, gone before a frame %ld, never in the world %ld, no room %ld, "
              "not mine %ld | let go elsewhere: weapon cage %ld (still hanging on something %ld, without a parts list %ld), magazines %ld, empty cases %ld, thrown %ld, other %ld | "
              "laser sights%s: weapons looked at %ld, with a lamp and sight part %ld, with a beam %ld, beam went on %ld, enemy-style sight %ld",
              !m.on ? " OFF (BYTES DIFFER)" : m.parts_dead ? " OFF AFTER A FAULT" : "", m.my_breaks, m.other_breaks, m.noted, m.followed, m.gone, m.never_in, m.full, m.not_mine, m.by_cage,
              m.cage_hung, m.cage_plain, m.by_magazine, m.by_case, m.by_thrown, m.by_other, !m.lasers_as_read ? " OFF (BYTES DIFFER)" : m.laser_dead ? " OFF AFTER A FAULT" : "", m.weapons, m.with_part, m.with_beam,
              m.beam_on, m.npc_sight);
}
inline bool TableIsOf(uint32_t vtable, uint32_t type) {
    const BYTE* const first = Rd<const BYTE*>(g_echo.base, vtable);
    const BYTE lea[] = {0x48, 0x8D, 0x05};
    return first > g_echo.base && first - g_echo.base < 0x3000000 && !memcmp(first, lea, 3) && first[7] == 0xC3 && first + 7 + Rd<int32_t>(first, 3) == g_echo.base + type;
}
inline bool CallGoesTo(uint32_t at, uint32_t to) { return g_echo.base[at] == 0xE8 && at + 5 + Rd<int32_t>(g_echo.base, at + 1) == to; }
inline bool PrepareMounted(NearPage& page) {
    BYTE* b = g_echo.base;
    const BYTE owner[] = {0x48, 0x8D, 0x6A, 0x20}, word[] = {0x48, 0x8D, 0xB9, 0x38, 0x03, 0x00, 0x00}, sets[] = {0xFF, 0x90, 0xB8, 0x00, 0x00, 0x00};
    g_mounted.sits_as_read = Rd<BYTE*>(b, kWeaponEntity + 0xB8) == b + kSetOwner && Rd<BYTE*>(b, kEquipmentEntity + 0xB8) == b + kSetOwner && !memcmp(b + kSetOwner + 0x21, owner, sizeof(owner)) && !memcmp(b + kSetOwner + 0x28, word, sizeof(word)) &&
                             !memcmp(b + 0xF542F6, sets, sizeof(sets)) && CallGoesTo(0xF5443B, kSetParent) && CallGoesTo(0xF544A6, kSetParent);
    const BYTE type[] = {0x48, 0x8D, 0x15};
    g_mounted.outline_as_read = TableIsOf(kOutlineVtable, kTypeOutline) && CallGoesTo(0x12DF34E, kSetParent) && !memcmp(b + 0x12DF35A, type, sizeof(type)) &&
                                0x12DF361u + Rd<int32_t>(b, 0x12DF35D) == kTypeOutline;
    const BYTE beam[] = {0x4C, 0x8B, 0x4B, 0x68}, lit[] = {0x44, 0x38, 0x73, 0x74};
    g_mounted.lasers_as_read = TableIsOf(kAttachmentVtable, kTypeAttachment) && TableIsOf(kNpcSightVtable, kTypeNpcSight) && !memcmp(b + 0x1FA6157, beam, sizeof(beam)) &&
                               !memcmp(b + 0x1FA61B2, lit, sizeof(lit));
    const BYTE breaks[] = {0x4C, 0x8B, 0xDC, 0x53, 0x56, 0x57, 0x48, 0x81, 0xEC, 0xE0, 0x01, 0x00, 0x00}, weapon[] = {0x48, 0x8D, 0x71, 0x50};
    const BYTE lets_go[] = {0x40, 0x53, 0x48, 0x83, 0xEC, 0x20, 0x48, 0x8B, 0xD9, 0x48, 0x8B, 0x89, 0xC0, 0x00, 0x00, 0x00};
    if (memcmp(b + kBreaks, breaks, sizeof(breaks)) || memcmp(b + 0x20256A3, weapon, sizeof(weapon)) || memcmp(b + kLetFall, lets_go, sizeof(lets_go)) || !CallGoesTo(kLetGoBreak - 5, kLetFall)) return true;
    g_mounted.on = g_mounted.breaks.Prepare(page, b + kBreaks, reinterpret_cast<const void*>(&BreaksHook), 6) &&
                   g_mounted.let_go.Prepare(page, b + kLetFall, reinterpret_cast<const void*>(&LetGoHook), 6);
    return true;
}
inline bool OpenMounted() { return !g_mounted.on || (g_mounted.breaks.Enable() && g_mounted.let_go.Enable()); }
inline void CloseMounted() {
    if (g_mounted.on) g_mounted.let_go.Disable(), g_mounted.breaks.Disable();
}
