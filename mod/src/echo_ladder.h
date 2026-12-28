#pragma once

constexpr uint32_t kLadderList = 0x623EAD8;
constexpr int kOnLadder = 24;
constexpr int kLadderNotes = 64;
struct LadderNote {
    const BYTE* thing;
    LONG64 frame;
    uint64_t name;
};
struct Ladders {
    bool as_read = false;
    volatile LONG dead = 0;
    LadderNote note[kLadderNotes] = {};
    const BYTE* now = nullptr;
    LONG left_out = 0, looked = 0;
};
inline Ladders g_ladders;
inline int SamStateNow();
inline const BYTE* LadderNamed(const BYTE* all, uint64_t name, const BYTE* thing) {
    const BYTE* const o = Rd<const BYTE*>(all, static_cast<size_t>(name >> 41 & 0x7FFF) * 8);
    return o && Rd<uint64_t>(o, 0x68) == name && o[0x28] == 0xA && Rd<const BYTE*>(o, 0x38) == thing + 0x20 ? o : nullptr;
}
inline bool IsLadderHeClimbs(const BYTE* thing, LONG64 frame) {
    Ladders& s = g_ladders;
    if (!s.as_read || s.dead) return false;
    bool is = false;
    Guarded(&s.dead, "the ladder he climbs", [&] {
        BYTE* const m = Rd<BYTE*>(g_echo.base, kLadderList);
        if (!m) return;
        LadderNote *n = nullptr, *oldest = &s.note[0];
        for (LadderNote& x : s.note) {
            if (x.thing == thing) n = &x;
            if (x.frame < oldest->frame) oldest = &x;
        }
        const bool fresh = n && frame - n->frame <= 1 && frame >= n->frame;
        if (fresh && !n->name) return void(n->frame = frame);
        auto* const lock = reinterpret_cast<SRWLOCK*>(m + 0x60);
        AcquireSRWLockShared(lock);
        __try {
            const BYTE *const names = Rd<const BYTE*>(m, 0x38), *const all = Rd<const BYTE*>(m, 0x48), *o = nullptr;
            if (!n) n = oldest;
            if (!fresh) *n = {thing, frame, 0}, ++s.looked;
            if (names && all && n->name) o = LadderNamed(all, n->name, thing);
            for (int i = 0, count = Rd<int>(m, 0x30); names && all && !fresh && !o && i < count && i < 0x8000; ++i) {
                const uint64_t name = Rd<uint64_t>(names, static_cast<size_t>(i) * 8);
                if ((o = LadderNamed(all, name, thing)) != nullptr) n->name = name;
            }
            n->frame = frame;
            is = o && !o[0x4F4] && !o[0x4F5] && (o[0x4FC] || SamStateNow() == kOnLadder);
        } __finally {
            ReleaseSRWLockShared(lock);
        }
    });
    if (is && s.now != thing && s.left_out++ < 8) Event("ladder: my Sam climbs one that stands: it is not copied as a thing of his");
    if (is) s.now = thing;
    return is;
}
inline void PrepareLadders() {
    const BYTE thing[] = {0x48, 0x8B, 0x49, 0x38}, entity[] = {0x48, 0x8D, 0x41, 0xE0}, rests[] = {0xC6, 0x87, 0xFC, 0x04, 0x00, 0x00, 0x01};
    const BYTE* const b = g_echo.base;
    g_ladders.as_read = !memcmp(b + 0x1286694, thing, sizeof(thing)) && !memcmp(b + 0x128669E, entity, sizeof(entity)) && !memcmp(b + 0x12F26DA, rests, sizeof(rests));
    if (!g_ladders.as_read) Event("ladder: the game's code differs: a ladder he climbs may be seen twice");
}
inline void LogLadders() {
    const Ladders& s = g_ladders;
    if (g_log_now) g_log_now("ladder I climb%s: left out of my things %ld times, looked up %ld times", !s.as_read ? " (OFF, DIFFERENT CODE)" : s.dead ? " (OFF AFTER A FAULT)" : "", s.left_out, s.looked);
}
