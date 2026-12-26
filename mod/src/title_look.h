#pragma once
#include <stdio.h>

namespace ds2coop {

constexpr uint32_t kTitleTable = 0x32C6028, kTitleOpens = 0x14DD170;
constexpr int kTitleOpensAt = 19;
constexpr int kTitleResource = 0x58;
constexpr int kLookMost = 250000, kLookDeep = 40, kLookSeen = 16384;

struct TitleLook {
    FILE* out = nullptr;
    int lines = 0, objects = 0, cut = 0;
    const BYTE** seen = nullptr;
};
struct TitleState {
    uint64_t original = 0;
    volatile LONG dead = 0, opened = 0;
    bool on = false, done = false;
    int lines = 0, objects = 0, cut = 0;
};
inline TitleState g_title;

enum : BYTE { kAtom = 0, kPointer = 1, kList = 2, kChoice = 3, kClass = 4, kFlags = 5 };
inline BYTE KindOf(const BYTE* type) { return type[4]; }
inline const char* NameOf(const BYTE* type) {
    const int at = KindOf(type) == kClass ? 0x40 : KindOf(type) == kPointer || KindOf(type) == kList ? 0x18 : 0x10;
    const char* name = Rd<const char*>(type, at);
    return name ? name : "?";
}
inline int SizeOf(const BYTE* type) {
    switch (KindOf(type)) {
        case kPointer: return !strncmp(NameOf(type), "UUIDRef", 7) ? 16 : 8;
        case kList: return 16;
        case kClass: return Rd<int>(type, 0x10);
        default: return type[6];
    }
}
inline const BYTE* DescriptionOf(const BYTE* object) { return reinterpret_cast<const BYTE* (*)(const BYTE*)>(Rd<void*>(Rd<const BYTE*>(object, 0), 0))(object); }
inline void LookLine(TitleLook& t, int deep, const char* fmt, ...) {
    if (t.lines >= kLookMost) return void(++t.cut);
    ++t.lines;
    fprintf(t.out, "%*s", deep * 2, "");
    va_list a;
    va_start(a, fmt);
    vfprintf(t.out, fmt, a);
    va_end(a);
    fputc('\n', t.out);
}
inline bool FirstLook(TitleLook& t, const BYTE* object) {
    size_t at = (reinterpret_cast<uint64_t>(object) >> 4) * 0x9E3779B97F4A7C15ull >> 50;
    for (int i = 0; i < kLookSeen; ++i, at = (at + 1) % kLookSeen) {
        if (t.seen[at] == object) return false;
        if (!t.seen[at]) return t.seen[at] = object, true;
    }
    return false;
}
inline bool OnlyNamed(const char* type) { return !strncmp(type, "Font", 4) || !strncmp(type, "LocalizedFont", 13) || !strcmp(type, "Typeface") || !strcmp(type, "UITexture"); }
inline void LookObject(TitleLook& t, int deep, const char* field, const BYTE* object);
inline void LookFields(TitleLook& t, int deep, const BYTE* type, const BYTE* at);
inline void LookValue(TitleLook& t, int deep, const char* field, const BYTE* type, const BYTE* at) {
    const char* const name = NameOf(type);
    switch (KindOf(type)) {
        case kPointer: {
            if (!strncmp(name, "UUIDRef", 7)) {
                const Id id = Rd<Id>(at, 0);
                if (!None(id)) LookLine(t, deep, "%s -> id %016llX%016llX (%s)", field, id.lo, id.hi, name);
                return;
            }
            const BYTE* const to = Rd<const BYTE*>(at, 0);
            if (!to) return;
            if (!strncmp(name, "Ref_", 4)) return LookObject(t, deep, field, to);
            if (!strncmp(name, "cptr_", 5)) return LookLine(t, deep, "%s -> %p (%s)", field, to, name);
            return LookLine(t, deep, "%s = %p (%s)", field, to, name);
        }
        case kList: {
            const int n = Rd<int>(at, 0);
            const BYTE* const first = Rd<const BYTE*>(at, 8);
            const BYTE* const item = Rd<const BYTE*>(type, 8);
            if (strncmp(name, "Array_", 6) || n <= 0 || !first || !item) return n ? LookLine(t, deep, "%s: %d (%s)", field, n, name) : void();
            LookLine(t, deep, "%s: %d of %s", field, n, NameOf(item));
            char number[96];
            for (int i = 0; i < n && i < 400; ++i) _snprintf_s(number, _TRUNCATE, "%s[%d]", field, i), LookValue(t, deep + 1, number, item, first + static_cast<size_t>(i) * SizeOf(item));
            return;
        }
        case kClass:
            if (!strcmp(name, "GGUUID")) return;
            LookLine(t, deep, "%s: %s", field, name);
            return LookFields(t, deep + 1, type, at);
        default: break;
    }
    if (!strcmp(name, "String")) {
        const char* s = Rd<const char*>(at, 0);
        if (s && *s) LookLine(t, deep, "%s = \"%.200s\"", field, s);
        return;
    }
    if (!strcmp(name, "float")) {
        const float v = Rd<float>(at, 0);
        if (v != 0) LookLine(t, deep, "%s = %g", field, v);
        return;
    }
    uint64_t v = 0;
    const int size = SizeOf(type);
    memcpy(&v, at, size > 0 && size <= 8 ? size : 8);
    if (v) LookLine(t, deep, "%s = %lld (%s)", field, size == 4 ? static_cast<int>(v) : static_cast<int64_t>(v), name);
}
inline void LookFields(TitleLook& t, int deep, const BYTE* type, const BYTE* at) {
    if (deep > kLookDeep) return void(++t.cut);
    const BYTE* const bases = Rd<const BYTE*>(type, 0x58);
    for (int i = 0; bases && i < type[6]; ++i) LookFields(t, deep, Rd<const BYTE*>(bases, static_cast<size_t>(i) * 16), at + Rd<uint32_t>(bases, static_cast<size_t>(i) * 16 + 8));
    const BYTE* const fields = Rd<const BYTE*>(type, 0x60);
    for (int i = 0; fields && i < type[0xA]; ++i) {
        const BYTE* const f = fields + static_cast<size_t>(i) * 0x38;
        const BYTE* const kind = Rd<const BYTE*>(f, 0);
        if (kind) LookValue(t, deep, Rd<const char*>(f, 0x10), kind, at + Rd<uint16_t>(f, 8));
    }
}
inline void LookObject(TitleLook& t, int deep, const char* field, const BYTE* object) {
    const BYTE* const type = DescriptionOf(object);
    const Id id = IdOf(object);
    const bool first = FirstLook(t, object);
    LookLine(t, deep, "%s: %s at %p, table %X, id %016llX%016llX%s", field, NameOf(type), object, static_cast<uint32_t>(Rd<const BYTE*>(object, 0) - g_echo.base), id.lo, id.hi, first ? "" : " (seen above)");
    if (first) ++t.objects;
    if (first && !OnlyNamed(NameOf(type))) LookFields(t, deep + 1, type, object);
}
inline bool WriteTitleLook(TitleState& s, const BYTE* resource, FILE* out) {
    static const BYTE* seen[kLookSeen];
    memset(seen, 0, sizeof(seen));
    TitleLook t;
    t.out = out, t.seen = seen;
    LookObject(t, 0, "the title menu", resource);
    s.lines = t.lines, s.objects = t.objects, s.cut = t.cut;
    return t.objects > 0;
}
inline void TitleOpened(BYTE* self) {
    InterlockedIncrement(&g_title.opened);
    if (g_title.done) return;
    g_title.done = true;
    Guarded(&g_title.dead, "a look at the title menu", [&] {
        wchar_t path[MAX_PATH * 2];
        const DWORD n = GetModuleFileNameW(nullptr, path, ARRAYSIZE(path));
        wchar_t* const slash = n && n < ARRAYSIZE(path) - 40 ? wcsrchr(path, L'\\') : nullptr;
        const BYTE* const resource = Rd<const BYTE*>(self, kTitleResource);
        if (!slash || !resource) return Event("title menu: opened, but there is nothing to look at");
        wcscpy_s(slash + 1, 40, L"ds2coop\\title-menu.txt");
        FILE* out = nullptr;
        if (_wfopen_s(&out, path, L"w") || !out) return Event("title menu: opened; title-menu.txt could not be made");
        const LONG64 from = Clock();
        __try {
            WriteTitleLook(g_title, resource, out);
        } __finally {
            fclose(out);
        }
        Event("title menu: opened; %d objects written in %d lines, cut %d, %.0f ms (title-menu.txt)", g_title.objects, g_title.lines, g_title.cut, static_cast<double>(Clock() - from) * 1000 / static_cast<double>(g_echo.freq));
    });
}
inline void IntroNow();
inline bool MpTitleOpened(BYTE* title);
inline uint64_t TitleOpensHook(BYTE* self, uint64_t a, uint64_t b, uint64_t c) {
    IntroNow();
    const uint64_t r = reinterpret_cast<uint64_t (*)(BYTE*, uint64_t, uint64_t, uint64_t)>(g_title.original)(self, a, b, c);
#ifndef DS2COOP_RELEASE
    if (!MpTitleOpened(self)) TitleOpened(self);
#else
    if (!MpTitleOpened(self)) InterlockedIncrement(&g_title.opened), Event("title menu: opened without the Multiplayer line");
#endif
    return r;
}
inline void OpenTitleLook() {
    BYTE* const b = g_echo.base;
    static const BYTE opens[] = {0x48, 0x8B, 0x79, 0x58};
    BYTE* const slot = b + kTitleTable + kTitleOpensAt * 8;
    if (Rd<BYTE*>(slot, 0) != b + kTitleOpens || memcmp(b + 0x14DD184, opens, sizeof(opens))) return Event("title menu: the game's code differs, it is not looked at");
    g_title.original = Rd<uint64_t>(slot, 0);
    g_title.on = Write8(slot, reinterpret_cast<uint64_t>(&TitleOpensHook));
}
inline void CloseTitleLook() {
    if (g_title.on && Write8(g_echo.base + kTitleTable + kTitleOpensAt * 8, g_title.original)) g_title.on = false;
}

}
