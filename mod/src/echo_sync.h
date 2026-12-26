#pragma once
namespace ds2coop {
enum : int { kSyncOnce, kSyncLasting, kSyncEffect, kSyncMove, kSyncCase, kSyncContact, kSyncKinds };
enum : int { kWhyLate, kWhyNotHere, kWhyOver, kWhyMany, kSyncWhys };
struct SyncKind {
    LONG started = 0;
    LONG waited = 0;
    LONG slow = 0;
    LONG64 sum = 0, worst = 0;
    LONG never[kSyncWhys] = {};
};
constexpr int kSyncNamed = 30;
struct SyncSince {
    LONG64 since = 0, last = 0;
};
struct Sync {
    SyncKind kind[kSyncKinds];
    int named = 0;
    SyncSince since[kSyncKinds];
    LONG scaled_steps = 0, scaled_starts = 0;
    LONG64 scaled_time = 0, scale_read = 0;
    float least = 1, most = 1;
    bool scaled = false;
    volatile LONG blows = 0, blow_state = 0, blow_far = 0, blow_his = 0, blow_marked = 0;
};
inline Sync g_sync;
inline const char* const kSyncKindName[kSyncKinds] = {"one-shot sound", "lasting sound", "effect on him", "move effect", "empty case", "contact"};
inline const char* const kSyncWhyName[kSyncWhys] = {"too late", "not on this PC in time", "over before it could start", "too many at once"};
inline LONG64 SyncHere(SyncSince& s, bool can, LONG64 moment) {
    if (!can) return s.last = s.since = 0;
    if (!s.last || moment < s.last || moment - s.last > g_echo.freq / 4) s.since = moment;
    s.last = moment ? moment : 1;
    return s.since;
}
inline LONG64 SyncFrom(LONG64 start, LONG64 here) { return start > here ? start : here; }
inline double SyncMs(LONG64 ticks) { return 1000.0 * static_cast<double>(ticks) / static_cast<double>(g_echo.freq); }
inline void SyncCopy(char* out, const char* name) {
    int i = 0;
    __try {
        for (; name && i < 63 && name[i] >= 32 && name[i] < 127; ++i) out[i] = name[i];
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        i = 0;
    }
    out[i] = 0;
}
inline void SyncName(int kind, const char* what, const char* name, const Id& id, LONG64 after) {
    Sync& s = g_sync;
    if (kind == kSyncContact || s.named >= kSyncNamed) return;
    ++s.named;
    char safe[64];
    SyncCopy(safe, name);
    Event("sync: %s: %s %s%s%08X, %.0f ms after its moment%s", what, kSyncKindName[kind], safe, safe[0] ? " " : "", _byteswap_ulong(static_cast<uint32_t>(id.lo)), SyncMs(after),
          s.named == kSyncNamed ? " (the 30th: no more of these lines)" : "");
}
inline void SyncStarted(int kind, LONG64 moment, LONG64 start, bool waited, const char* name, const Id& id) {
    Sync& s = g_sync;
    SyncKind& k = s.kind[kind];
    const LONG64 after = moment > start ? moment - start : 0;
    ++k.started, k.sum += after;
    if (after > k.worst) k.worst = after;
    if (waited) ++k.waited;
    if (after > g_echo.freq / 4) ++k.slow;
    if (s.scaled) ++s.scaled_starts;
    if (waited || after > g_echo.freq / 10) SyncName(kind, waited ? "late, it was not on this PC yet" : "late", name, id, after);
}
inline void SyncNever(int kind, int why, LONG64 moment, LONG64 start, const char* name, const Id& id) {
    ++g_sync.kind[kind].never[why];
    char what[64];
    sprintf_s(what, "never started (%s)", kSyncWhyName[why]);
    SyncName(kind, what, name, id, moment > start ? moment - start : 0);
}
inline void SyncScale(float scale, bool running, LONG64 now) {
    Sync& s = g_sync;
    if (s.scaled && now > s.scale_read) s.scaled_time += now - s.scale_read;
    const bool odd = running && scale >= 0 && scale <= 3 && (scale < 0.98f || scale > 1.02f);
    if (odd) {
        ++s.scaled_steps;
        if (scale < s.least) s.least = scale;
        if (scale > s.most) s.most = scale;
    }
    s.scaled = odd, s.scale_read = now;
}
template <class F> inline void LogSync(F log) {
    const Sync& s = g_sync;
    char line[kSyncKinds][320];
    for (int i = 0; i < kSyncKinds; ++i) {
        const SyncKind& k = s.kind[i];
        const LONG never = k.never[0] + k.never[1] + k.never[2] + k.never[3];
        _snprintf_s(line[i], _TRUNCATE, "%s: started %ld (after their moment avg %.0f ms, worst %.0f ms; over 250 ms: %ld; had to be brought first: %ld), never %ld (too late %ld, not here in time %ld, already over %ld, too many %ld)",
                  kSyncKindName[i], k.started, k.started ? SyncMs(k.sum) / k.started : 0.0, SyncMs(k.worst), k.slow, k.waited, never, k.never[kWhyLate], k.never[kWhyNotHere], k.never[kWhyOver], k.never[kWhyMany]);
    }
    log("sync: %s | %s | %s", line[0], line[1], line[2]);
    log("sync: %s | %s | %s", line[3], line[4], line[5]);
    const LONG blows = s.blows, state = s.blow_state, far_off = s.blow_far, his = s.blow_his;
    log("sync: my game's time not at normal speed: %ld steps, %.1f s (least %.2f, most %.2f), his things started meanwhile %ld | blows of mine: %ld asked, %ld sent (%ld of them marked by the game as mine), left out: Sam not striking %ld, further than 3 m %ld, nearer to him %ld",
        s.scaled_steps, SyncMs(s.scaled_time) / 1000, s.least, s.most, s.scaled_starts, blows, blows - state - far_off - his, s.blow_marked, state, far_off, his);
}
}
