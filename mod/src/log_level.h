#pragma once
#include "known_game.h"

namespace ds2coop {

constexpr LONG64 kLogMost = 2ll << 20;
constexpr LONG64 kLogEnd = kLogMost + (kLogMost >> 1);
constexpr int kOffNotes = 64;

struct LogRule {
    const char* start;
    bool last;
};
constexpr LogRule kLogKept[] = {
    {"ds2coop ", true}, {"game exe: ", true}, {"UNKNOWN game version", true}, {"Could not read DS2.exe's header", true}, {"Mod switched off", true}, {"Game version ", true},
    {"FAULT ", true},
    {"SAVE BLOCKED", false}, {"first time the game asked whether it may save", false}, {"disconnect: ", true}, {"save guard: ", false},
    {"save: ", true}, {"saves: ", true},
    {"line: over", true}, {"line: open with", false}, {"line: a PC at home calls", false}, {"line: calling for", false}, {"line: that is normal", false}, {"line: my own hello", false},
    {"pair: no other PC until", false}, {"pair: this PC ", false}, {"pair: his body could not be made", false}, {"pair: %s", false},
    {"multiplayer: this PC leaves", true}, {"multiplayer: ", false}, {"title menu: opened without", false}, {"intro: ", false}, {"log: ", false}, {"minute: ", false},
};
constexpr const char* kLogOff[] = {"code differs", "bytes differ", "hooks could not be written", "no room for its hooks", "could not be added to the line"};

struct ShortLogState {
    SRWLOCK lock = SRWLOCK_INIT;
    LONG64 bytes = 0;
    bool full = false;
    uint32_t off[kOffNotes] = {};
    int offs = 0;
};
inline ShortLogState g_short_log;

inline void NoAddress(char* line) {
    for (char* at = line; *at;) {
        if (*at < '0' || *at > '9') { ++at; continue; }
        size_t n = strspn(at, "0123456789.");
        while (at[n - 1] == '.') --n;
        int dots = 0;
        bool known = false;
        for (size_t i = 0; i < n; ++i) dots += at[i] == '.';
        for (const KnownBuild& k : kRealBuilds) known = known || (n <= strlen(k.version) && !strncmp(at, k.version, n) && (!k.version[n] || k.version[n] == ' '));
        if (dots >= 3 && n >= 7 && !known) memcpy(at, "x.x.x.x", 7), memmove(at + 7, at + n, strlen(at + n) + 1), n = 7;
        at += n;
    }
}
inline const LogRule* RuleFor(const char* text) {
    static const LogRule yes = {"", false};
    if (strstr(text, " | ")) return nullptr;
    const size_t name = strlen(kEchoBuild);
    if (!strncmp(text, kEchoBuild, name) && !strncmp(text + name, " (built ", 8)) return &kLogKept[0];
    for (const LogRule& r : kLogKept) {
        if (!strcmp(r.start, "pair: %s")) {
            for (int g = 0; !strncmp(text, "pair: ", 6) && g <= static_cast<int>(Gone::NoLook); ++g)
                if (!strcmp(text + 6, GoneText(static_cast<Gone>(g)))) return &r;
        } else if (!strncmp(text, r.start, strlen(r.start))) return &r;
    }
    for (const char* part : kLogOff)
        if (!strstr(text, "OFF") && strstr(text, part)) return &yes;
    return nullptr;
}
inline int OffNotes(ShortLogState& s, char* text, int room) {
    char out[400] = "off: ";
    int used = 5;
    size_t head = strcspn(text, ":|,;(");
    if (const char* const first = strstr(text, " OFF"); first && static_cast<size_t>(first - text) < head) head = static_cast<size_t>(first - text);
    for (char* at = text; (at = strstr(at, "OFF")) != nullptr; at += 3) {
        if ((at > text && at[-1] >= 'A' && at[-1] <= 'Z') || (at[3] >= 'A' && at[3] <= 'Z')) continue;
        const char *from = at, *to = at;
        while (from > text && !strchr("|,:;", from[-1])) --from;
        int open = 0;
        for (const char* c = from; c < at; ++c) open += *c == '(' ? 1 : *c == ')' && open ? -1 : 0;
        for (; *to; ++to) {
            if (*to == '(') ++open;
            else if (*to == ')' && --open <= 0) { ++to; break; }
            else if (!open && strchr("|,:;", *to)) break;
        }
        char one[200];
        int n = 0;
        const auto add = [&](const char* a, const char* b) {
            for (; a < b && n < 190; ++a) {
                const bool digit = *a >= '0' && *a <= '9', part = strchr(".-+", *a) && a[1] >= '0' && a[1] <= '9';
                if (!digit && !part && !(*a == ' ' && (!n || one[n - 1] == ' '))) one[n++] = *a;
            }
            while (n && one[n - 1] == ' ') --n;
        };
        if (from != text) {
            add(text, text + head);
            if (n) one[n++] = ',', one[n++] = ' ';
        }
        add(from, to), one[n] = 0;
        uint32_t mark = 2166136261u;
        for (int i = 0; i < n; ++i) mark = (mark ^ static_cast<BYTE>(one[i])) * 16777619u;
        bool told = s.offs == kOffNotes;
        for (int i = 0; i < s.offs; ++i) told = told || s.off[i] == mark;
        if (told || used + n + 2 >= static_cast<int>(sizeof(out)) || used + n + 2 >= room) continue;
        s.off[s.offs++] = mark;
        if (used > 5) out[used++] = ';', out[used++] = ' ';
        memcpy(out + used, one, static_cast<size_t>(n)), used += n;
    }
    if (used == 5) return 0;
    out[used] = 0, memcpy(text, out, static_cast<size_t>(used) + 1);
    return used;
}
inline int ShortLog(ShortLogState& s, char* text, int room, int more) {
    NoAddress(text);
    AcquireSRWLockExclusive(&s.lock);
    int n = 0;
    const LogRule* const rule = RuleFor(text);
    if (rule) n = static_cast<int>(strlen(text));
    else n = OffNotes(s, text, room);
    if (n && s.bytes + n + more > (rule && rule->last ? kLogEnd : kLogMost)) {
        n = 0;
        if (!s.full && s.bytes <= kLogMost) s.full = true, n = _snprintf_s(text, static_cast<size_t>(room), _TRUNCATE, "log: it is full (%lld MB). From here on only faults and how things end", kLogMost >> 20);
    }
    if (n) s.bytes += n + more;
    ReleaseSRWLockExclusive(&s.lock);
    return n;
}

struct MinuteClock {
    LONG64 since = 0, ticks = 0, worst = 0;
};
inline MinuteClock g_log_clock;
inline const char* SamText(uint32_t word) {
    return !(word & kWordHere) ? "not in the world" : word & kWordNoSteps ? "loading" : word & kWordScene ? "in a scene" : word & kWordMoving ? "changing region" : word & kWordStands ? "paused" : "playing";
}
template <class F> inline void LogMinute(MinuteClock& c, F log, LONG64 now, LONG64 ticks, LONG64 worst) {
    if (worst > c.worst) c.worst = worst;
    if (!c.since) return void((c.since = now, c.ticks = ticks));
    if (now - c.since < 59 * g_echo.freq) return;
    const double s = static_cast<double>(now - c.since) / static_cast<double>(g_echo.freq), fps = static_cast<double>(ticks - c.ticks) / s, ms = static_cast<double>(c.worst) * 1000 / static_cast<double>(g_echo.freq);
    c.since = now, c.ticks = ticks, c.worst = 0;
    const PairGlue& g = g_pair;
    const Line* const l = g_net.play;
    if (g_echo.off) return log("minute: %.1f fps, longest step %.0f ms; the mod is switched off after a fault", fps, ms);
    if (!g_two_pcs || (!g.open && g_lan.wants == PairRole::Alone)) return log("minute: %.1f fps, longest step %.0f ms; no other PC", fps, ms);
    if (!g.open || !l) return log("minute: %.1f fps, longest step %.0f ms; no line: %s", fps, ms, g_lan.wants == PairRole::Join && !g_lan.made ? "no game was found yet" : g.why ? g.why : "not started yet");
    log("minute: %.1f fps, longest step %.0f ms; this PC is the %s, line %s, %s; I am %s, he is %s; loss %d%% (his %d%%), there and back %.1f ms, meetings %d", fps, ms, g.wire.pair.role == PairRole::Host ? "host" : "guest",
        l->state == LineState::Open ? "open" : l->state == LineState::Calling ? "calling" : WhyClosed(l->end), GoneText(g.gone), SamText(g.word), l->state == LineState::Open ? SamText(l->his_word) : "not known",
        l->loss, l->his_loss, static_cast<double>(l->trip) / 1000, g_net.meetings);
}

}
