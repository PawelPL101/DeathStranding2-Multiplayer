#pragma once
#include <bcrypt.h>

namespace ds2coop {

inline bool CleanName(char* out, const char* in);

constexpr int kGameFriends = 1, kGamePublic = 2, kGamePrivate = 3;
constexpr int kPassMost = 12, kPassLeast = 3, kCodeLetters = 8;
constexpr char kCodeOf[] = "23456789ABCDEFGHJKLMNPQRSTUVWXYZ";
constexpr ULONG kSlowRounds = 60000;
constexpr int kTriesFree = 5, kTriesRoom = 64;
constexpr int64_t kTriesPause = 60 * kSecond, kTriesPauseMost = 3600 * kSecond;
constexpr int kBlockedMost = 64, kRecentMost = 12;

struct HostRules {
    int kind = kGameFriends;
    char password[kPassMost + 1] = {};
    char code[kCodeLetters + 1] = {};
};
inline bool SameRules(const HostRules& a, const HostRules& b) { return a.kind == b.kind && !strcmp(a.password, b.password) && !strcmp(a.code, b.code); }

struct Crypt {
    decltype(&::BCryptGenRandom) random = nullptr;
    decltype(&::BCryptOpenAlgorithmProvider) open = nullptr;
    decltype(&::BCryptDeriveKeyPBKDF2) slow = nullptr;
    decltype(&::BCryptHash) hash = nullptr;
    BCRYPT_ALG_HANDLE plain = nullptr, keyed = nullptr;
    bool tried = false;
};
inline Crypt g_crypt;
inline bool CryptReady() {
    Crypt& c = g_crypt;
    if (!c.tried) {
        c.tried = true;
        const HMODULE lib = LoadLibraryExW(L"bcrypt.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
        const auto get = [&](auto* to, const char* name) { *to = lib ? reinterpret_cast<std::remove_reference_t<decltype(*to)>>(GetProcAddress(lib, name)) : nullptr; };
        get(&c.random, "BCryptGenRandom"), get(&c.open, "BCryptOpenAlgorithmProvider"), get(&c.slow, "BCryptDeriveKeyPBKDF2"), get(&c.hash, "BCryptHash");
        if (c.open && (c.open(&c.plain, BCRYPT_SHA256_ALGORITHM, nullptr, 0) || c.open(&c.keyed, BCRYPT_SHA256_ALGORITHM, nullptr, BCRYPT_ALG_HANDLE_HMAC_FLAG))) c.plain = c.keyed = nullptr;
    }
    return c.random && c.slow && c.hash && c.plain && c.keyed;
}
inline bool RandomBytes(void* out, ULONG n) { return CryptReady() && !g_crypt.random(nullptr, static_cast<PUCHAR>(out), n, BCRYPT_USE_SYSTEM_PREFERRED_RNG); }
inline bool HashOf(const void* data, ULONG n, BYTE (&out)[32]) { return CryptReady() && !g_crypt.hash(g_crypt.plain, nullptr, 0, static_cast<PUCHAR>(const_cast<void*>(data)), n, out, 32); }
inline bool SlowKey(const char* secret, const BYTE (&salt)[16], BYTE (&key)[32]) {
    return CryptReady() && !g_crypt.slow(g_crypt.keyed, reinterpret_cast<PUCHAR>(const_cast<char*>(secret)), static_cast<ULONG>(strlen(secret)), const_cast<PUCHAR>(salt), 16, kSlowRounds, key, 32, 0);
}
inline bool ProofOf(const BYTE (&key)[32], uint64_t lobby, uint64_t who, BYTE (&out)[32]) {
    BYTE text[24] = {'d', 's', '2', 'c', 'o', 'o', 'p', 1};
    memcpy(text + 8, &lobby, 8), memcpy(text + 16, &who, 8);
    return CryptReady() && !g_crypt.hash(g_crypt.keyed, const_cast<PUCHAR>(key), 32, text, sizeof(text), out, 32);
}
inline bool SameBytes(const BYTE* a, const BYTE* b, int n) {
    volatile BYTE odd = 0;
    for (int i = 0; i < n; ++i) odd = static_cast<BYTE>(odd | (a[i] ^ b[i]));
    return !odd;
}
inline void HexOf(const BYTE* from, int n, char* out) {
    for (int i = 0; i < n; ++i) sprintf_s(out + 2 * i, 3, "%02X", from[i]);
}
inline bool FromHex(const char* text, BYTE* out, int n) {
    if (!text || strnlen(text, static_cast<size_t>(2 * n) + 1) != static_cast<size_t>(2 * n)) return false;
    for (int i = 0; i < 2 * n; ++i) {
        const char c = text[i];
        const int d = c >= '0' && c <= '9' ? c - '0' : c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1;
        if (d < 0) return false;
        out[i / 2] = static_cast<BYTE>(i % 2 ? out[i / 2] | d : d << 4);
    }
    return true;
}
inline uint64_t MarkOf(uint64_t who, uint64_t with) {
    uint64_t in[2] = {who, with}, mark = 0;
    BYTE h[32];
    if (!who || !HashOf(in, sizeof(in), h)) return 0;
    return memcpy(&mark, h, 8), mark ? mark : 1;
}

inline bool NewCode(char (&out)[kCodeLetters + 1]) {
    BYTE r[kCodeLetters];
    if (!RandomBytes(r, sizeof(r))) return out[0] = 0, false;
    for (int i = 0; i < kCodeLetters; ++i) out[i] = kCodeOf[r[i] & 31];
    return out[kCodeLetters] = 0, true;
}
inline bool GoodCode(const char* code) {
    if (strnlen(code, kCodeLetters + 1) != kCodeLetters) return false;
    for (int i = 0; i < kCodeLetters; ++i)
        if (!strchr(kCodeOf, code[i])) return false;
    return true;
}
inline bool GoodPass(const char* p) {
    const size_t n = strnlen(p, kPassMost + 1);
    if (n < kPassLeast || n > kPassMost) return false;
    for (size_t i = 0; i < n; ++i)
        if (!((p[i] >= 'A' && p[i] <= 'Z') || (p[i] >= '0' && p[i] <= '9'))) return false;
    return true;
}
inline bool CodeMark(const char* code, char (&out)[33]) {
    static const BYTE salt[16] = {'d', 's', '2', 'c', 'o', 'o', 'p', ' ', 'c', 'o', 'd', 'e', ' ', '1', 0, 0};
    BYTE key[32];
    out[0] = 0;
    if (!GoodCode(code) || !SlowKey(code, salt, key)) return false;
    return HexOf(key, 16, out), true;
}

struct Tries {
    struct One { uint64_t who; int wrong; int64_t until, last; } one[kTriesRoom] = {};
    int paused = 0;
};
inline Tries::One* TriesOf(Tries& t, uint64_t who, bool make) {
    Tries::One* old = t.one;
    for (auto& o : t.one) {
        if (o.who == who) return &o;
        if (!o.who ? old->who != 0 : old->who && o.last < old->last) old = &o;
    }
    return make ? (*old = {who, 0, 0, 0}, old) : nullptr;
}
inline bool TriesWait(Tries& t, uint64_t who, int64_t now) {
    const Tries::One* const o = TriesOf(t, who, false);
    return o && now < o->until;
}
inline void TriedWrong(Tries& t, uint64_t who, int64_t now) {
    Tries::One& o = *TriesOf(t, who, true);
    o.last = now;
    if (++o.wrong < kTriesFree) return;
    int64_t pause = kTriesPause;
    for (int i = kTriesFree; i < o.wrong && pause < kTriesPauseMost; ++i) pause *= 2;
    o.until = now + (pause < kTriesPauseMost ? pause : kTriesPauseMost), ++t.paused;
}
inline void TriedRight(Tries& t, uint64_t who) {
    if (Tries::One* const o = TriesOf(t, who, false)) *o = {};
}

enum DoorSays { kDoorNothing = 0, kDoorSeat2 = 2, kDoorSeat4 = 4, kDoorAsksPass = 5, kDoorWrong = 6, kDoorPause = 7, kDoorFull = 8, kDoorBlocked = 9, kDoorFriends = 10, kDoorMost = 10 };
constexpr int kDoorRoom = 12;
struct DoorLine { uint64_t mark; int says; uint32_t of; };
inline void DoorText(const DoorLine* line, int n, char* out, size_t room) {
    out[0] = 0;
    for (int i = 0, at = 0; i < n && i < kDoorRoom; ++i) at += sprintf_s(out + at, room - static_cast<size_t>(at), "%016llX:%X:%08X;", line[i].mark, line[i].says, line[i].of);
}
inline bool DoorFor(const char* text, uint64_t mark, DoorLine* out) {
    constexpr size_t kOne = 16 + 1 + 1 + 1 + 8 + 1;
    const size_t n = text ? strnlen(text, kOne * kDoorRoom + 1) : 0;
    if (!mark || n % kOne || n > kOne * kDoorRoom) return false;
    for (size_t at = 0; at < n; at += kOne) {
        char m[17] = {}, w[3] = {'0'}, o[9] = {};
        memcpy(m, text + at, 16), w[1] = text[at + 17], memcpy(o, text + at + 19, 8);
        BYTE mb[8], wb[1], ob[4];
        if (text[at + 16] != ':' || text[at + 18] != ':' || text[at + 27] != ';' || !FromHex(m, mb, 8) || !FromHex(w, wb, 1) || !FromHex(o, ob, 4)) return false;
        uint64_t is = 0;
        uint32_t of = 0;
        for (const BYTE b : mb) is = is << 8 | b;
        for (const BYTE b : ob) of = of << 8 | b;
        if (is == mark && wb[0] >= kDoorSeat2 && wb[0] <= kDoorMost) return *out = {is, wb[0], of}, true;
    }
    return false;
}

struct SteamMan { uint64_t who; char name[64]; };
struct OnlineFile {
    bool read = false, changed = false;
    HostRules rules;
    bool show_full = false, show_locked = true, show_ahead = false;
    SteamMan blocked[kBlockedMost] = {}, recent[kRecentMost] = {};
    int blocks = 0, recents = 0;
};
inline OnlineFile g_online_file;
inline bool OnlinePath(const wchar_t* name, wchar_t* path, DWORD room) {
    const DWORD n = GetModuleFileNameW(nullptr, path, room);
    wchar_t* const slash = n && n + 60 < room ? wcsrchr(path, L'\\') : nullptr;
    if (!slash) return false;
    _snwprintf_s(slash + 1, room - static_cast<size_t>(slash + 1 - path), _TRUNCATE, L"ds2coop\\%s", name);
    return true;
}
inline bool KnownLine(const char* line, SteamMan* k) {
    char* end = nullptr;
    k->who = _strtoui64(line, &end, 16);
    if (end == line || *end != ' ' || !k->who) return false;
    char name[sizeof(k->name)] = {};
    _snprintf_s(name, _TRUNCATE, "%.*s", static_cast<int>(strcspn(end + 1, "\r\n")), end + 1);
    return CleanName(k->name, name);
}
inline void ReadOnline(OnlineFile& f, const wchar_t* rules, const wchar_t* blocked) {
    f.read = true;
    char line[256];
    FILE* in = nullptr;
    if (!_wfopen_s(&in, rules, L"r") && in) {
        while (fgets(line, sizeof(line), in)) {
            line[strcspn(line, "\r\n")] = 0;
            char* const eq = strchr(line, '=');
            SteamMan k;
            if (!eq) continue;
            *eq = 0;
            const char* const v = eq + 1;
            if (!strcmp(line, "kind") && v[0] >= '1' && v[0] <= '3' && !v[1]) f.rules.kind = v[0] - '0';
            else if (!strcmp(line, "password") && GoodPass(v)) strcpy_s(f.rules.password, v);
            else if (!strcmp(line, "code") && GoodCode(v)) strcpy_s(f.rules.code, v);
            else if (!strcmp(line, "full")) f.show_full = v[0] == '1';
            else if (!strcmp(line, "locked")) f.show_locked = v[0] == '1';
            else if (!strcmp(line, "ahead")) f.show_ahead = v[0] == '1';
            else if (!strcmp(line, "recent") && f.recents < kRecentMost && KnownLine(v, &k)) f.recent[f.recents++] = k;
        }
        fclose(in);
    }
    if (!_wfopen_s(&in, blocked, L"r") && in) {
        while (fgets(line, sizeof(line), in))
            if (f.blocks < kBlockedMost && KnownLine(line, &f.blocked[f.blocks])) ++f.blocks;
        fclose(in);
    }
}
inline bool WriteOnline(OnlineFile& f, const wchar_t* rules, const wchar_t* blocked) {
    f.changed = false;
    FILE* out = nullptr;
    if (_wfopen_s(&out, rules, L"w") || !out) return false;
    fprintf(out, "kind=%d\npassword=%s\ncode=%s\nfull=%d\nlocked=%d\nahead=%d\n", f.rules.kind, f.rules.password, f.rules.code, f.show_full, f.show_locked, f.show_ahead);
    for (int i = 0; i < f.recents; ++i) fprintf(out, "recent=%llX %s\n", f.recent[i].who, f.recent[i].name);
    bool good = !ferror(out);
    good = !fclose(out) && good;
    if (_wfopen_s(&out, blocked, L"w") || !out) return false;
    for (int i = 0; i < f.blocks; ++i) fprintf(out, "%llX %s\n", f.blocked[i].who, f.blocked[i].name);
    good = !ferror(out) && good;
    return !fclose(out) && good;
}
inline bool IsBlocked(const OnlineFile& f, uint64_t who) {
    for (int i = 0; i < f.blocks; ++i)
        if (f.blocked[i].who == who) return true;
    return false;
}
inline bool BlockMan(OnlineFile& f, uint64_t who, const char* name) {
    if (!who || IsBlocked(f, who) || f.blocks == kBlockedMost) return false;
    SteamMan& k = f.blocked[f.blocks];
    k.who = who;
    if (!CleanName(k.name, name)) strcpy_s(k.name, "?");
    return ++f.blocks, f.changed = true;
}
inline void Unblock(OnlineFile& f, uint64_t who) {
    int kept = 0;
    for (int i = 0; i < f.blocks; ++i)
        if (f.blocked[i].who != who) f.blocked[kept++] = f.blocked[i];
    f.changed = f.changed || kept != f.blocks, f.blocks = kept;
}
inline void WasIn(OnlineFile& f, uint64_t host, const char* name) {
    if (!host) return;
    SteamMan k = {host, {}};
    if (!CleanName(k.name, name)) return;
    if (f.recents && f.recent[0].who == host && !strcmp(f.recent[0].name, k.name)) return;
    int n = 0;
    SteamMan was[kRecentMost];
    memcpy(was, f.recent, sizeof(was));
    f.recent[n++] = k;
    for (int i = 0; i < f.recents && n < kRecentMost; ++i)
        if (was[i].who != host) f.recent[n++] = was[i];
    f.recents = n, f.changed = true;
}

}
