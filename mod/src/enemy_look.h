#pragma once

namespace ds2coop {

constexpr uint32_t kTypeHumanoidPart = 0x429B0F0, kTypeIndividualPart = 0x42A1160;
constexpr double kEnemyLook = 60;

struct EnemyLook {
    volatile LONG dead = 0;
    bool on = false, rules = false, him = false, bandit = false;
    LONG64 at = 0;
    int objects = 0, lines = 0, cut = 0;
};
inline EnemyLook g_enemy_look;

inline const BYTE* PartResource(const BYTE* part) { return part ? Rd<const BYTE*>(part, 0x30) : nullptr; }
inline bool IsType(const BYTE* object, const char* name) { return object && !strcmp(NameOf(DescriptionOf(object)), name); }
inline int OwnerType(const BYTE* entity) { return static_cast<int>(Rd<int64_t>(entity, 0x320) >> 56); }

inline void WriteRules(TitleLook& t, const BYTE* manager_resource, const BYTE* sam, const BYTE* sam_part) {
    LookLine(t, 0, "Sam: owner type %d", OwnerType(sam));
    const BYTE* const mark = sam_part ? Rd<const BYTE*>(sam_part, 0x148) : nullptr;
    if (mark) {
        LookLine(t, 0, "Sam's sight mark: owner type %d, 24 numbers from +90:", static_cast<int>(Rd<int64_t>(mark, 0x98) >> 56));
        for (int i = 0x90; i < 0xC0; i += 4) LookLine(t, 1, "+%X: %08X %g", i, Rd<uint32_t>(mark, static_cast<uint32_t>(i)), static_cast<double>(Rd<float>(mark, static_cast<uint32_t>(i))));
        if (const BYTE* kind = Rd<const BYTE*>(mark, 8)) LookObject(t, 1, "what kind of sight", kind);
    }
    if (const BYTE* list = Rd<const BYTE*>(manager_resource, 0x130)) LookObject(t, 0, "memories", list);
}
inline void WriteBandit(TitleLook& t, const BYTE* body, const BYTE* part) {
    LookLine(t, 0, "a bandit: owner type %d", OwnerType(body));
    const BYTE* const own = PartResource(part);
    const BYTE* const brain = own ? Rd<const BYTE*>(own, 0x28) : nullptr;
    if (!brain) return LookLine(t, 1, "no brain described");
    LookLine(t, 1, "brain: %s", NameOf(DescriptionOf(brain)));
    if (const BYTE* p = Rd<const BYTE*>(brain, 0x40)) LookObject(t, 1, "perception", p);
    if (const BYTE* s = Rd<const BYTE*>(brain, 0x78)) LookObject(t, 1, "sensing", s);
}
template <class F> inline bool EnemyFile(EnemyLook& e, const wchar_t* mode, const char* what, F&& write) {
    wchar_t path[MAX_PATH * 2];
    const DWORD n = GetModuleFileNameW(nullptr, path, ARRAYSIZE(path));
    wchar_t* const slash = n && n < ARRAYSIZE(path) - 40 ? wcsrchr(path, L'\\') : nullptr;
    FILE* out = nullptr;
    if (!slash) return false;
    wcscpy_s(slash + 1, 40, L"ds2coop\\enemies.txt");
    if (_wfopen_s(&out, path, mode) || !out) return Event("enemies: enemies.txt could not be made"), false;
    static const BYTE* seen[kLookSeen];
    memset(seen, 0, sizeof(seen));
    TitleLook t;
    t.out = out, t.seen = seen;
    __try {
        write(t);
    } __finally {
        fclose(out);
    }
    e.objects += t.objects, e.lines += t.lines, e.cut += t.cut;
    Event("enemies: %s written (%d objects, %d lines, cut %d; enemies.txt)", what, t.objects, t.lines, t.cut);
    return true;
}
inline void EnemyLookStep(EnemyLook& e, BYTE* sam, BYTE* him) {
    const BYTE* const world = Global(kStimuli);
    const BYTE* const rules = world ? Rd<const BYTE*>(world, 0x68) : nullptr;
    if (!e.rules && IsType(rules, "AIManagerResourceGame")) {
        const BYTE* const part = static_cast<const BYTE*>(FindComponent(sam, kTypeHumanoidPart));
        e.rules = true;
        EnemyFile(e, L"w", "the rules", [&](TitleLook& t) { WriteRules(t, rules, sam, part); });
        return;
    }
    if (e.rules && !e.him && him) e.him = true, Event("enemies: the other Sam's owner type is %d", OwnerType(him));
    if (!e.rules || e.bandit) return;
    for (const Person& p : g_people.mine) {
        if (p.state != 2 || !p.here || (p.kind & 0xFF) != 1) continue;
        BYTE* const body = Call<BYTE*>(kEntityOfId, nullptr, &p.id);
        if (!body) continue;
        double from[3];
        memcpy(from, sam + 0xE8, sizeof(from));
        if (!(PersonFar2(p.at, from) < kEnemyLook * kEnemyLook)) continue;
        const BYTE* const part = static_cast<const BYTE*>(FindComponent(body, kTypeIndividualPart));
        if (!part) continue;
        e.bandit = true;
        EnemyFile(e, L"a", "a bandit's senses", [&](TitleLook& t) { WriteBandit(t, body, part); });
        return;
    }
}
inline void EnemyLookStep(bool world) {
    EnemyLook& e = g_enemy_look;
    if (!e.on || !world || !g_echo.sam_model || !g_echo.sam_entity || (g_echo.s.bits0 & kLeaveBits) || (e.rules && e.him && e.bandit)) return;
    const LONG64 now = Clock();
    if (now - e.at < g_echo.freq) return;
    e.at = now;
    Guarded(&e.dead, "a look at how enemies notice", [&] { EnemyLookStep(e, static_cast<BYTE*>(g_echo.sam_entity), g_body.leaving ? nullptr : g_body.entity); });
}
inline void PrepareEnemyLook() {
    static const struct { uint32_t at; BYTE n, bytes[14]; } known[] = {
        {0x4F9590, 11, {0x48, 0x8B, 0x05, 0x79, 0x4A, 0xD4, 0x05, 0x48, 0x8B, 0x48, 0x68}},
        {0x7F13CF, 7, {0x48, 0x8B, 0x96, 0x48, 0x01, 0x00, 0x00}},
        {0x4F09CC, 14, {0x48, 0x8B, 0x8F, 0x20, 0x03, 0x00, 0x00, 0x49, 0x89, 0x88, 0x98, 0x00, 0x00, 0x00}},
    };
    bool same = true;
    for (const auto& k : known) same = same && !memcmp(g_echo.base + k.at, k.bytes, k.n);
    g_enemy_look.on = same;
}

}
