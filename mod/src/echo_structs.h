#pragma once

namespace ds2coop {

constexpr uint32_t kSamBody = 0xDA1260;

struct Spot {
    const char* name;
    uint32_t at;
    BYTE was[8];
    uint32_t call;
    bool rel_only;
    uint32_t back;
    Patch8 patch;
    bool ready = false;
};
struct Structs {
    Spot aim = {"parts that turn to the player", 0x12CFE48, {0x00, 0x00, 0x48, 0x8B, 0x05, 0xEF, 0xE0, 0xF6}, 2, false, 0x12CFE4F};
    Spot welcome = {"welcome holograms", 0x1B19070, {0x00, 0x48, 0x8B, 0x05, 0xC8, 0x4E, 0x72, 0x04}, 1, false, 0x1B19076};
    Spot welcome_turn = {"welcome holograms turn", 0x1B17DE8, {0x00, 0x00, 0xE8, 0x71, 0x94, 0x28, 0xFF, 0xC5}, 3, true, 0x1B17DEF};
    Spot zip = {"zipline heads", 0x12D6650, {0x0C, 0xAC, 0xAC, 0xFF, 0xC5, 0xFB, 0x10, 0xBB}, 0, true, 0x12D6654};
    Spot greet = {"welcome greetings", 0x1B19308, {0xB4, 0x03, 0x00, 0x00, 0x0F, 0xB6, 0x43, 0x58}, 0, true, 0x1B1930C};
    volatile LONG aim_dead = 0, welcome_dead = 0, zip_dead = 0, greet_dead = 0;
    volatile LONG greet_asked = 0, greet_his = 0, greet_him = 0, greet_him_after_sam = 0, greet_held_him = 0, greet_held_sam = 0, greet_shown = 0, reply_held = 0,
                  greet_sam_after_him = 0;
    volatile LONG aim_asked = 0, aim_on = 0, aim_his = 0;
    volatile LONG welcome_asked = 0, welcome_his = 0, welcome_for_buildings = 0, welcome_turned = 0, welcome_turned_his = 0;
    volatile LONG zip_asked = 0, zip_his = 0;
};
inline Structs g_structs;
inline thread_local double t_aim[3], t_welcome[3], t_welcome_turn[3], t_zip[3];
inline thread_local const BYTE* t_greet_for = nullptr;

inline bool StructsCanAsk() { return g_places.there && !g_echo.off; }

inline bool Upright(const float* turn) {
    for (int i = 0; i < 3; ++i) {
        const float* r = turn + 3 * i;
        const float l = r[0] * r[0] + r[1] * r[1] + r[2] * r[2];
        if (!(l > 0.9f && l < 1.1f)) return false;
    }
    return true;
}
inline const double* NearerPoint(BYTE* comp, const double* sam, const double* point, double* mine, volatile LONG* his, volatile LONG* dead, const char* what) {
    if (!StructsCanAsk() || *dead || !comp || reinterpret_cast<uintptr_t>(sam) < 0x10000) return point;
    __try {
        const BYTE* e = Rd<const BYTE*>(comp, 0x48);
        HimThere him;
        if (!e || !WhereIsHe(him)) return point;
        double middle[3], off[3], local[3];
        memcpy(middle, e + 0xE8, 24);
        for (int i = 0; i < 3; ++i) off[i] = point[i] - sam[i];
        const float* turn = reinterpret_cast<const float*>(reinterpret_cast<const BYTE*>(sam) + 0x18);
        if (Upright(turn) && Upright(him.turn)) {
            for (int i = 0; i < 3; ++i) local[i] = off[0] * turn[3 * i] + off[1] * turn[3 * i + 1] + off[2] * turn[3 * i + 2];
            for (int j = 0; j < 3; ++j) off[j] = local[0] * him.turn[j] + local[1] * him.turn[3 + j] + local[2] * him.turn[6 + j];
        }
        for (int i = 0; i < 3; ++i) mine[i] = him.at[i] + off[i];
        if (!(Apart2(mine, middle) < Apart2(point, middle))) return point;
        InterlockedIncrement(his);
        return mine;
    } __except (FeatureFault(GetExceptionInformation(), dead, what)) {
    }
    return point;
}
inline const double* Nobody(uintptr_t at) { return reinterpret_cast<const double*>(at); }

inline const double* AimSearchHook(BYTE* comp) {
    Structs& s = g_structs;
    InterlockedIncrement(&s.aim_asked);
    const double* volatile answer = Nobody(0x3C0);
    __try {
        const double* sam = Call<const double*>(kSamPlace);
        answer = sam;
        const bool aiming = comp && comp[0xB2];
        if (aiming) InterlockedIncrement(&s.aim_on);
        static volatile LONG not_aiming = 0;
        return NearerPoint(comp, sam, sam, t_aim, aiming ? &s.aim_his : &not_aiming, &s.aim_dead, "parts turn to him");
    } __except (FeatureFault(GetExceptionInformation(), &s.aim_dead, "parts turn to him")) {
    }
    return answer;
}
inline void HoldReply(BYTE* comp);
inline const double* WelcomeSearchHook(BYTE* comp) {
    Structs& s = g_structs;
    InterlockedIncrement(&s.welcome_asked);
    t_greet_for = nullptr;
    HoldReply(comp);
    const double* volatile answer = Nobody(0x2E8);
    __try {
        const double* sam = Call<const double*>(kSamPlace);
        if (reinterpret_cast<uintptr_t>(sam) < 0x10000) return answer;
        const double* point = reinterpret_cast<const double*>(reinterpret_cast<const BYTE*>(sam) - 0x650 + 0x578);
        answer = point;
        if (comp && Rd<BYTE*>(comp, 0x30) && Rd<BYTE>(Rd<BYTE*>(comp, 0x30), 0x38)) InterlockedIncrement(&s.welcome_for_buildings);
        const double* r = NearerPoint(comp, sam, point, t_welcome, &s.welcome_his, &s.welcome_dead, "welcome holograms see him");
        if (r == t_welcome) t_greet_for = comp;
        return r;
    } __except (FeatureFault(GetExceptionInformation(), &s.welcome_dead, "welcome holograms see him")) {
    }
    return answer;
}
inline BYTE* WelcomeTurnHook(BYTE* comp) {
    Structs& s = g_structs;
    InterlockedIncrement(&s.welcome_turned);
    BYTE* volatile answer = nullptr;
    __try {
        BYTE* body = Call<BYTE*>(kSamBody);
        answer = body;
        if (!body) return body;
        const double* point = reinterpret_cast<const double*>(body + 0x2E8);
        const double* r = NearerPoint(comp, reinterpret_cast<const double*>(body + 0x3C0), point, t_welcome_turn, &s.welcome_turned_his, &s.welcome_dead, "welcome holograms turn to him");
        return r == point ? body : reinterpret_cast<BYTE*>(const_cast<double*>(r)) - 0x2E8;
    } __except (FeatureFault(GetExceptionInformation(), &s.welcome_dead, "welcome holograms turn to him")) {
    }
    return answer;
}
constexpr uint32_t kGreet = 0x1B196C0;
constexpr uint32_t kVoiceGate = 0x623F520, kVoiceGateBy = 0x623F518;
constexpr uint32_t kGreetNear = 0x3461AA0, kGreetFar = 0x3461FAC;
constexpr LONG64 kSamGreeted = 0x400, kHisGreeted = 0x100000000LL, kWaving = 0x40, kNoGreeting = 0x2, kSomeoneNear = 0x8;
constexpr LONG kJustSpoke = 0x40400000;
inline BYTE* volatile g_his_voice_by = nullptr;
inline BYTE* volatile g_his_line_at = nullptr;
inline BYTE* MayTake(BYTE* comp) { return reinterpret_cast<BYTE*>(reinterpret_cast<uintptr_t>(comp) | 1); }
inline float VoiceGate() { return *reinterpret_cast<const volatile float*>(g_echo.base + kVoiceGate); }
inline const BYTE* VoiceGateBy() { return *reinterpret_cast<const BYTE* const volatile*>(g_echo.base + kVoiceGateBy); }
inline bool StateQuiet() {
    const BYTE* st = Global(kGameState);
    if (!st) return true;
    constexpr uint64_t kQuiet = (1ull << 7) | (1ull << 10) | (1ull << 14) | (1ull << 15) | (1ull << 18) | (1ull << 54);
    return (Rd<uint64_t>(st, 0x160) & kQuiet) || (Rd<BYTE>(st, 0x168) & 0x80);
}
inline bool HisVoiceHolds() {
    const BYTE* by = reinterpret_cast<const BYTE*>(reinterpret_cast<uintptr_t>(g_his_voice_by) & ~uintptr_t{1});
    return VoiceGate() != 0 && by && VoiceGateBy() == by;
}
inline bool SamWaits() { return HisVoiceHolds() && !StateQuiet(); }
inline void ForgetHisVoiceWhenFree() {
    BYTE* const by = g_his_voice_by;
    if (by && !(reinterpret_cast<uintptr_t>(by) & 1) && VoiceGate() == 0)
        InterlockedCompareExchangePointer(reinterpret_cast<void* volatile*>(&g_his_voice_by), nullptr, by);
}
inline bool GameWouldGreet(const BYTE* comp, float flat) {
    const BYTE* res = Rd<BYTE*>(comp, 0x30);
    if (!res || Rd<uint32_t>(comp, 0x60) != 1 || !(flat >= *reinterpret_cast<const float*>(g_echo.base + kGreetNear))) return false;
    const float most = *reinterpret_cast<const float*>(g_echo.base + kGreetFar), own = Rd<float>(res, 0x20);
    return (most < own ? most : own) >= flat && Rd<float>(comp, 0xCC) == 0.0f;
}
inline void GreetHook(BYTE* comp, float apart, float flat) {
    Structs& s = g_structs;
    InterlockedIncrement(&s.greet_asked);
    const bool his = comp && t_greet_for == comp;
    t_greet_for = nullptr;
    if (!comp || s.greet_dead) return Call<void>(kGreet, comp, apart, flat);
    volatile LONG64* const flags = reinterpret_cast<volatile LONG64*>(comp + 0x58);
    volatile LONG* const spoke = reinterpret_cast<volatile LONG*>(comp + 0xD0);
    LONG64 sam = 0, had = 0;
    LONG spoke_was = 0;
    bool free = false, may_speak = false, watch_sam = false;
    int how = 0;
    __try {
        ForgetHisVoiceWhenFree();
        free = VoiceGate() == 0;
        const LONG64 f = *flags;
        const bool reads = !(f & (kWaving | kSomeoneNear | kNoGreeting)) && Rd<float>(comp, 0xC0) == 0.0f && (Rd<uint32_t>(comp, 0x60) & ~2u) != 0;
        const BYTE* res = Rd<BYTE*>(comp, 0x30);
        const bool marked = (f & (his ? kHisGreeted : kSamGreeted)) != 0, every_time = res && Rd<BYTE>(res, 0x3B);
        how = !reads ? 0 : !marked && !every_time && (his ? StateQuiet() || !free : SamWaits()) ? 2 : his ? 1 : 0;
        may_speak = how == 1 && free && (!marked || every_time);
        watch_sam = !how && reads && !his && !marked && !every_time && (f & kHisGreeted);
        if (may_speak) spoke_was = *spoke;
        if (how) {
            LONG64 was = f, got;
            while ((got = InterlockedCompareExchange64(flags, (was & ~kSamGreeted) | (how == 2 || (was & kHisGreeted) ? kSamGreeted : 0), was)) != was) was = got;
            sam = was & kSamGreeted, had = was & kHisGreeted;
        }
        if (may_speak)
            InterlockedCompareExchangePointer(reinterpret_cast<void* volatile*>(&g_his_voice_by), MayTake(comp), nullptr);
    } __except (FeatureFault(GetExceptionInformation(), &s.greet_dead, "welcome holograms greet him")) {
        how = -1;
    }
    Call<void>(kGreet, comp, apart, flat);
    if (how < 0 || (!how && !watch_sam)) return;
    __try {
        const bool took = free && VoiceGate() != 0 && VoiceGateBy() == comp;
        if (!how) {
            if (took && InterlockedIncrement(&s.greet_sam_after_him) <= 6) Event("structures: a welcome hologram greeted Sam after him");
            return;
        }
        LONG64 was = *flags, got;
        const auto mine = [&](LONG64 w) { return how == 1 && !had && (w & kSamGreeted) && took ? kHisGreeted : had; };
        while ((got = InterlockedCompareExchange64(flags, (was & ~(kSamGreeted | kHisGreeted)) | sam | mine(was), was)) != was) was = got;
        if (may_speak) {
            if (took) {
                InterlockedExchangePointer(reinterpret_cast<void* volatile*>(&g_his_voice_by), comp);
                InterlockedExchangePointer(reinterpret_cast<void* volatile*>(&g_his_line_at), comp);
                InterlockedCompareExchange(spoke, spoke_was, kJustSpoke);
                HoldReply(comp);
            } else {
                InterlockedCompareExchangePointer(reinterpret_cast<void* volatile*>(&g_his_voice_by), nullptr, MayTake(comp));
            }
        }
        if (!(was & kWaving)) return;
        const bool greeted = how == 1 && !had && (was & kSamGreeted);
        if (how == 2 || (greeted && !took)) {
            if (how != 2 || GameWouldGreet(comp, flat)) InterlockedIncrement(his ? &s.greet_held_him : &s.greet_held_sam);
            return;
        }
        InterlockedIncrement(&s.greet_his);
        if (greeted) {
            InterlockedIncrement(&s.greet_him);
            if (sam) InterlockedIncrement(&s.greet_him_after_sam);
            if (InterlockedIncrement(&s.greet_shown) <= 6)
                Event("structures: a welcome hologram greeted him%s", sam ? " (Sam's greeting there was used before)" : " (before Sam)");
        }
    } __except (FeatureFault(GetExceptionInformation(), &s.greet_dead, "welcome holograms greet him")) {
    }
}
constexpr LONG kReplyDue = 0x3F000000, kReplySoon = 0x3EFFFFFF;
constexpr LONG64 kReplyHeld = 0x4;
inline void HoldReply(BYTE* comp) {
    Structs& s = g_structs;
    if (!comp || !s.greet.ready || s.greet_dead) return;
    __try {
        ForgetHisVoiceWhenFree();
        volatile LONG* const due = reinterpret_cast<volatile LONG*>(comp + 0xC8);
        const bool voice_free = VoiceGate() == 0;
        if (g_his_line_at == comp && (voice_free || VoiceGateBy() != comp) &&
            InterlockedCompareExchangePointer(reinterpret_cast<void* volatile*>(&g_his_line_at), nullptr, comp) == comp) {
            const LONG was = *due;
            if (voice_free && was >= 0 && was <= kReplyDue) InterlockedCompareExchange(due, 0, was);
        }
        const LONG64 f = Rd<LONG64>(comp, 0x58);
        if (*due != kReplyDue || (f & kReplyHeld) || !SamWaits() || InterlockedCompareExchange(due, kReplySoon, kReplyDue) != kReplyDue) return;
        if (Rd<uint32_t>(comp, 0x60) && !(f & kSomeoneNear) && InterlockedIncrement(&s.reply_held) == 1)
            Event("structures: a welcome hologram's reply to Sam's call-out waited for his greeting");
    } __except (FeatureFault(GetExceptionInformation(), &s.greet_dead, "welcome holograms wait to reply")) {
    }
}
inline BYTE* ZiplineHeadHook(BYTE* comp) {
    Structs& s = g_structs;
    InterlockedIncrement(&s.zip_asked);
    BYTE* volatile answer = nullptr;
    __try {
        const double* sam = Call<const double*>(kSamPlace);
        answer = reinterpret_cast<BYTE*>(const_cast<double*>(sam)) - 0x3C0;
        return reinterpret_cast<BYTE*>(const_cast<double*>(NearerPoint(comp, sam, sam, t_zip, &s.zip_his, &s.zip_dead, "zipline heads turn to him"))) - 0x3C0;
    } __except (FeatureFault(GetExceptionInformation(), &s.zip_dead, "zipline heads turn to him")) {
    }
    return answer;
}

inline bool PutStub(BYTE* at, const BYTE* code, size_t n, int hook_at, const void* hook, int back_at = -1, const void* back = nullptr) {
    if (!at || n > 64) return false;
    memcpy(at, code, n);
    memcpy(at + hook_at, &hook, 8);
    if (back_at >= 0) memcpy(at + back_at, &back, 8);
    return true;
}
inline bool Aim(Spot& s, BYTE* stub) {
    BYTE* b = g_echo.base;
    const int64_t rel = stub - (b + s.back);
    if (!stub || rel != static_cast<int32_t>(rel)) return false;
    const int32_t r = static_cast<int32_t>(rel);
    BYTE now[8];
    memcpy(now, s.was, 8);
    if (s.rel_only) memcpy(now + s.call, &r, 4);
    else now[s.call] = 0xE8, memcpy(now + s.call + 1, &r, 4);
    return s.ready = s.patch.Prepare(b + s.at, s.was, now);
}
inline bool Around(uint32_t at, std::initializer_list<BYTE> bytes) {
    size_t i = 0;
    for (BYTE x : bytes)
        if (g_echo.base[at + i++] != x) return false;
    return true;
}

inline bool PrepareStructs(NearPage& page) {
    Structs& s = g_structs;
    BYTE* b = g_echo.base;
    const BYTE sam[] = {0x48, 0x8B, 0x0D, 0x89, 0xCC, 0x49, 0x05, 0x48}, body[] = {0x48, 0x8B, 0x0D, 0xD9, 0xCC, 0x49, 0x05, 0x48};
    if (memcmp(b + kSamPlace, sam, 8) || memcmp(b + kSamBody, body, 8)) return true;
    auto same = [&](Spot& p) { return !memcmp(b + p.at, p.was, 8); };
    const BYTE search[] = {0x48, 0x83, 0xEC, 0x28,
                           0x48, 0x8B, 0xCB,
                           0xFF, 0x15, 0x12, 0x00, 0x00, 0x00,
                           0x48, 0x83, 0xC4, 0x30,
                           0xFF, 0x25, 0x00, 0x00, 0x00, 0x00,
                           0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
    if (same(s.aim) && Around(0x12CFE51, {0x48, 0x85, 0xC0, 0x74, 0x30}) && Around(0x12CFE86, {0xB8, 0xC0, 0x03, 0x00, 0x00, 0x80, 0xBB, 0xB2, 0x00, 0x00, 0x00, 0x00}) &&
        Around(0x12CFFAA, {0x48, 0x85, 0xC0, 0x0F, 0x84, 0xD3, 0xFE, 0xFF, 0xFF, 0x48, 0x05, 0x50, 0x06, 0x00, 0x00, 0xE9, 0xCD, 0xFE, 0xFF, 0xFF})) {
        BYTE* st = page.Take();
        if (!PutStub(st, search, sizeof(search), 31, reinterpret_cast<const void*>(&AimSearchHook), 23, b + 0x12CFE8B) || !Aim(s.aim, st)) return false;
    }
    if (same(s.welcome) && Around(0x1B190A6, {0xB8, 0xE8, 0x02, 0x00, 0x00, 0xC5, 0x78, 0x10, 0x08, 0x48, 0x8B, 0x7B, 0x48, 0xC5, 0x7B, 0x10, 0x50, 0x10}) &&
        Around(0x1B1913A, {0x48, 0x85, 0xC0, 0x0F, 0x84, 0x63, 0xFF, 0xFF, 0xFF, 0x48, 0x05, 0x78, 0x05, 0x00, 0x00, 0xE9, 0x5D, 0xFF, 0xFF, 0xFF}) && Around(0x1B19033, {0x48, 0x8B, 0xD9})) {
        BYTE* st = page.Take();
        if (!PutStub(st, search, sizeof(search), 31, reinterpret_cast<const void*>(&WelcomeSearchHook), 23, b + 0x1B190AB) || !Aim(s.welcome, st)) return false;
    }
    if (same(s.welcome_turn) && Around(0x1B17D7F, {0x48, 0x8B, 0xD9}) && Around(0x1B17DEF, {0xC5, 0xFB, 0x10, 0x80, 0xF8, 0x02, 0x00, 0x00, 0xC5, 0xF8, 0x10, 0xA0, 0xE8, 0x02, 0x00, 0x00})) {
        const BYTE code[] = {0x48, 0x8B, 0xCB,
                             0xFF, 0x25, 0x00, 0x00, 0x00, 0x00,
                             0, 0, 0, 0, 0, 0, 0, 0};
        BYTE* st = page.Take();
        if (!PutStub(st, code, sizeof(code), 9, reinterpret_cast<const void*>(&WelcomeTurnHook)) || !Aim(s.welcome_turn, st)) return false;
    }
    if (s.welcome.ready && same(s.greet) && Around(0x1B192FB, {0xC4, 0xC1, 0x78, 0x28, 0xD0, 0xC5, 0xF8, 0x28, 0xCF, 0x48, 0x8B, 0xCB, 0xE8}) &&
        Around(0x1B196C0, {0x4C, 0x8B, 0xDC, 0x57, 0x48, 0x81, 0xEC, 0x90, 0x00, 0x00, 0x00, 0x0F, 0xB6, 0x41, 0x58, 0x48, 0x8B, 0xF9, 0xC4, 0xC1, 0x78, 0x29, 0x73,
                           0xE8, 0xC0, 0xE8, 0x06, 0xC4, 0x41, 0x78, 0x29, 0x43, 0xC8, 0xC5, 0x78, 0x28, 0xC2, 0xC5, 0xF8, 0x28, 0xF1, 0xA8, 0x01, 0x0F, 0x85, 0x15,
                           0x03, 0x00, 0x00}) &&
        Around(0x1B19723, {0xC5, 0xFA, 0x10, 0x87, 0xC0, 0x00, 0x00, 0x00, 0xC5, 0xF8, 0x29, 0x7C, 0x24, 0x70, 0xC5, 0xC0, 0x57, 0xFF, 0xC5, 0xF8, 0x2E, 0xC7, 0x0F,
                           0x8A, 0xB9, 0x02, 0x00, 0x00, 0x0F, 0x85, 0xB3, 0x02, 0x00, 0x00}) &&
        Around(0x1B19745, {0x4C, 0x8B, 0x5F, 0x58, 0x41, 0x0F, 0xB6, 0xC3, 0xC0, 0xE8, 0x03, 0xA8, 0x01, 0x0F, 0x85, 0xA0, 0x02, 0x00, 0x00, 0xF7, 0x47, 0x60, 0xFD,
                           0xFF, 0xFF, 0xFF, 0x0F, 0x84, 0x93, 0x02, 0x00, 0x00}) &&
        Around(0x1B199A4, {0x83, 0x7F, 0x60, 0x01, 0x75, 0x4E, 0xC5, 0x78, 0x2F, 0x05, 0xEE, 0x80, 0x94, 0x01, 0x72, 0x44, 0x48, 0x8B, 0x47, 0x30, 0xC5, 0xFA, 0x10,
                           0x05, 0xEC, 0x85, 0x94, 0x01, 0xC5, 0xFA, 0x5D, 0x40, 0x20, 0xC4, 0xC1, 0x78, 0x2F, 0xC0, 0x72, 0x2C, 0xC5, 0xFA, 0x10, 0x87, 0xCC, 0x00,
                           0x00, 0x00, 0xC5, 0xF8, 0x2E, 0xC7, 0x7A, 0x1E, 0x75, 0x1C}) &&
        Around(0x3461AA0, {0x00, 0x00, 0x40, 0x40}) && Around(0x3461FAC, {0x00, 0x00, 0x0C, 0x42}) &&
        Around(0x1B1A60A, {0xC7, 0x83, 0xD0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x40, 0x40}) && Around(0x1B1A721, {0xC7, 0x83, 0xD0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x40, 0x40}) &&
        Around(0x1B18580, {0xC5, 0xFA, 0x10, 0x86, 0xD0, 0x00, 0x00, 0x00, 0xC4, 0xC1, 0x78, 0x2E, 0xC0, 0x7A, 0x7D, 0x75, 0x7B}) &&
        Around(0x1B1BA26, {0x0F, 0xB6, 0x41, 0x58, 0xC0, 0xE8, 0x03, 0xA8, 0x01, 0x75, 0x1E, 0xC5, 0xFA, 0x10, 0x89, 0xD0, 0x00, 0x00, 0x00, 0xC5, 0xF8, 0x57, 0xC0,
                           0xC5, 0xF8, 0x2E, 0xC8, 0x7A, 0x0C, 0x75, 0x0A, 0xC7, 0x81, 0xC8, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}) &&
        Around(0x1B19B53, {0x48, 0x8B, 0x0E, 0x0F, 0xB6, 0xC1, 0xC0, 0xE8, 0x03, 0xA8, 0x01, 0x74, 0x23, 0x83, 0x7F, 0x60, 0x00, 0x74, 0x18, 0x48, 0x83, 0xE1, 0xEF,
                           0xC7, 0x47, 0x64, 0x00, 0x00, 0x00, 0x00, 0x48, 0x89, 0x0E, 0xC7, 0x87, 0xC8, 0x00, 0x00, 0x00, 0x00, 0x00, 0xC8, 0x42}) &&
        Around(0x1B19BFC, {0x0F, 0xB6, 0x47, 0x58, 0x48, 0x8B, 0x9C, 0x24, 0x88, 0x00, 0x00, 0x00, 0xC0, 0xE8, 0x02, 0xA8, 0x01, 0x0F, 0x85, 0x90, 0x00, 0x00, 0x00}) &&
        Around(0x1B1996E, {0x48, 0x8B, 0x4F, 0x58, 0x48, 0x81, 0xE1, 0xFF, 0xFC, 0xFF, 0xFF, 0xC7, 0x87, 0xD4, 0x00, 0x00, 0x00, 0xFF, 0xFF, 0xFF, 0xFF, 0x0F, 0xB6, 0xC1,
                           0x48, 0x89, 0x4F, 0x58, 0xD0, 0xE8, 0xA8, 0x01, 0x74, 0x0B, 0x48, 0x0F, 0xBA, 0xE9, 0x07, 0x48, 0x89, 0x4F, 0x58, 0xEB, 0x5D, 0x48, 0xC1, 0xE9,
                           0x0A, 0xF6, 0xC1, 0x01, 0x75, 0x54}) &&
        Around(0x1B199DC, {0x33, 0xD2, 0x48, 0x8B, 0xCF, 0xE8, 0x6A, 0x0A, 0x00, 0x00, 0x48, 0x8B, 0x47, 0x30, 0x80, 0x78, 0x3B, 0x00, 0x75, 0x08, 0x48, 0x81, 0x4F, 0x58,
                           0x00, 0x04, 0x00, 0x00}) &&
        Around(0x1B19C13, {0xC5, 0xFA, 0x10, 0x87, 0xC8, 0x00, 0x00, 0x00, 0xC5, 0xFA, 0x10, 0x35, 0x41, 0x75, 0x94, 0x01, 0xC5, 0xF8, 0x2E, 0xC6, 0x7A, 0x5C,
                           0x75, 0x5A, 0x83, 0x7F, 0x60, 0x00, 0x74, 0x54, 0xB2, 0x01, 0x48, 0x8B, 0xCF, 0xE8, 0x15, 0x08, 0x00, 0x00, 0x48, 0x81, 0x4F, 0x58,
                           0x00, 0x04, 0x00, 0x00, 0xC7, 0x87, 0xC8, 0x00, 0x00, 0x00, 0x00, 0x00, 0xC8, 0x42}) &&
        Around(0x1B19C85, {0xC5, 0xFA, 0x10, 0x87, 0xC8, 0x00, 0x00, 0x00, 0xC5, 0xF8, 0x2F, 0xF0, 0x76, 0x10, 0xC5, 0xFA, 0x58, 0xC7, 0xC5, 0xCA, 0x5D, 0xC0,
                           0xC5, 0xFA, 0x11, 0x87, 0xC8, 0x00, 0x00, 0x00}) &&
        Around(0x1B1B8BF, {0xE8, 0x4C, 0xD7, 0xFF, 0xFF, 0xC5, 0xFA, 0x10, 0x4B, 0x1C, 0x48, 0x8B, 0xCF, 0xE8, 0x4F, 0xE1, 0xFF, 0xFF}) &&
        Around(0x1B19A44, {0xC5, 0xF8, 0x28, 0xF9}) && Around(0x3461164, {0x00, 0x00, 0x00, 0x3F}) &&
        Around(0x1B17530, {0x33, 0xD2, 0x48, 0x8D, 0x05, 0x67, 0xEA, 0x84, 0x01, 0x48, 0x89, 0x51, 0x10, 0x48, 0x89, 0x51, 0x18, 0x48, 0x89, 0x51, 0x28, 0x48, 0x89, 0x51,
                           0x30, 0x89, 0x51, 0x50, 0x48, 0x89, 0x91, 0x98, 0x00, 0x00, 0x00, 0x48, 0x89, 0x91, 0xA0, 0x00, 0x00, 0x00, 0x48, 0x89, 0x01, 0x48, 0x8D, 0x05,
                           0xAC, 0xEA, 0x84, 0x01, 0x48, 0x89, 0x41, 0x20, 0x48, 0x8D, 0x81, 0xD8, 0x00, 0x00, 0x00, 0x48, 0x89, 0x51, 0x08, 0x89, 0x51, 0x38, 0x48, 0x89,
                           0x51, 0x40, 0x48, 0x89, 0x51, 0x48, 0x48, 0x89, 0x51, 0x58}) &&
        Around(0x1B1A460, {0x48, 0x8B, 0x0D, 0x59, 0x40, 0x72, 0x04, 0x48, 0x8B, 0x81, 0x60, 0x01, 0x00, 0x00, 0x84, 0xC0, 0x0F, 0x88, 0xCD, 0x02, 0x00, 0x00,
                           0x48, 0x0F, 0xBA, 0xE0, 0x0A, 0x0F, 0x82, 0xC2, 0x02, 0x00, 0x00, 0x48, 0x0F, 0xBA, 0xE0, 0x0F, 0x0F, 0x82, 0xB7, 0x02, 0x00, 0x00,
                           0x48, 0x0F, 0xBA, 0xE0, 0x0E, 0x0F, 0x82, 0xAC, 0x02, 0x00, 0x00, 0x48, 0x0F, 0xBA, 0xE0, 0x12, 0x0F, 0x82, 0xA1, 0x02, 0x00, 0x00,
                           0xF6, 0x81, 0x68, 0x01, 0x00, 0x00, 0x80, 0x0F, 0x85, 0x94, 0x02, 0x00, 0x00, 0x48, 0x0F, 0xBA, 0xE0, 0x36, 0x0F, 0x82, 0x89, 0x02,
                           0x00, 0x00}) &&
        Around(0x1B1A4D8, {0xC5, 0xFA, 0x10, 0x05, 0x40, 0x50, 0x72, 0x04, 0xC5, 0xF0, 0x57, 0xC9, 0xC5, 0xF8, 0x2E, 0xC1, 0x0F, 0x8A, 0x48, 0x02, 0x00, 0x00, 0x0F,
                           0x85, 0x42, 0x02, 0x00, 0x00, 0xC5, 0xFA, 0x10, 0x05, 0xA4, 0x75, 0x94, 0x01, 0x48, 0x8D, 0x0D, 0x9D, 0x50, 0x8A, 0x04, 0x48, 0x89,
                           0x1D, 0x0E, 0x50, 0x72, 0x04, 0xC5, 0xFA, 0x11, 0x05, 0x0E, 0x50, 0x72, 0x04})) {
        const BYTE code[] = {0xFF, 0x25, 0x00, 0x00, 0x00, 0x00,
                             0, 0, 0, 0, 0, 0, 0, 0};
        BYTE* st = page.Take();
        if (!PutStub(st, code, sizeof(code), 6, reinterpret_cast<const void*>(&GreetHook)) || !Aim(s.greet, st)) return false;
    }
    if (same(s.zip) && Around(0x12D6646, {0xC5, 0xF8, 0x29, 0xB4, 0x24, 0xA0, 0x00, 0x00, 0x00, 0xE8}) && Around(0x12D6580, {0x48, 0x8B, 0xD9}) &&
        Around(0x12D666C, {0xC5, 0xFB, 0x10, 0x80, 0xD0, 0x03, 0x00, 0x00, 0xC5, 0xF8, 0x10, 0xA8, 0xC0, 0x03, 0x00, 0x00})) {
        const BYTE code[] = {0x41, 0x50, 0x41, 0x51, 0x41, 0x52, 0x41, 0x53,
                             0x48, 0x83, 0xEC, 0x28,
                             0x48, 0x8B, 0xCB,
                             0xFF, 0x15, 0x0D, 0x00, 0x00, 0x00,
                             0x48, 0x83, 0xC4, 0x28,
                             0x41, 0x5B, 0x41, 0x5A, 0x41, 0x59, 0x41, 0x58,
                             0xC3,
                             0, 0, 0, 0, 0, 0, 0, 0};
        BYTE* st = page.Take();
        if (!PutStub(st, code, sizeof(code), 34, reinterpret_cast<const void*>(&ZiplineHeadHook)) || !Aim(s.zip, st)) return false;
    }
    return true;
}
constexpr int kStructSpots = 5;
inline Spot* StructSpots(int i) {
    Structs& s = g_structs;
    Spot* all[] = {&s.aim, &s.welcome, &s.welcome_turn, &s.zip, &s.greet};
    return i >= 0 && i < kStructSpots ? all[i] : nullptr;
}
inline bool OpenStructs() {
    g_his_voice_by = nullptr, g_his_line_at = nullptr;
    for (int i = 0; i < kStructSpots; ++i)
        if (Spot* p = StructSpots(i); p->ready && !p->patch.Enable()) return false;
    return true;
}
inline void CloseStructs() {
    for (int i = kStructSpots - 1; i >= 0; --i) StructSpots(i)->patch.Disable();
}
inline const char* SpotState(const Spot& p, LONG dead) { return !p.ready ? " OFF (BYTES DIFFER)" : dead ? " OFF AFTER A FAULT" : ""; }
inline const char* GreetState(const Structs& s) { return !s.greet.ready && !s.welcome.ready ? " OFF (WITH WELCOME HOLOGRAMS)" : SpotState(s.greet, s.greet_dead); }
inline void LogStructs() {
    const Structs& s = g_structs;
    if (!g_log_now) return;
    g_log_now("structures: parts turning to the player%s: asked %ld, turning %ld, to him %ld | "
              "welcome holograms%s: asked %ld (on buildings %ld), to him %ld, body turned %ld%s (to him %ld)",
              SpotState(s.aim, s.aim_dead), s.aim_asked, s.aim_on, s.aim_his,
              SpotState(s.welcome, s.welcome_dead), s.welcome_asked, s.welcome_for_buildings, s.welcome_his, s.welcome_turned, SpotState(s.welcome_turn, s.welcome_dead), s.welcome_turned_his);
    g_log_now("structures 2: zipline heads%s: asked %ld, to him %ld | generator lights for his line %ld | welcome greetings%s: asked %ld, his waves %ld, "
              "he was greeted %ld (where Sam's was used before %ld), Sam greeted after him %ld, greetings held (voice busy or game quiet): his %ld, Sam's %ld, "
              "updates a reply to Sam waited for his greeting %ld",
              SpotState(s.zip, s.zip_dead), s.zip_asked, s.zip_his, g_places.blinks, GreetState(s), s.greet_asked, s.greet_his, s.greet_him,
              s.greet_him_after_sam, s.greet_sam_after_him, s.greet_held_him, s.greet_held_sam, s.reply_held);
}

}
