#pragma once
#include <windows.h>
#include <stdint.h>
#include <string.h>

#include "more_players.h"

namespace ds2coop {

struct NearPage {
    BYTE* mem = nullptr;
    size_t used = 0;
    static constexpr size_t kSize = 0x8000;

    bool Allocate(const BYTE* image, size_t image_size) {
        const uintptr_t step = 0x10000;
        const uintptr_t first = (reinterpret_cast<uintptr_t>(image) + image_size + step) & ~(step - 1);
        const uintptr_t limit = reinterpret_cast<uintptr_t>(image) + 0x70000000;
        for (uintptr_t a = first; a < limit; a += step) {
            mem = static_cast<BYTE*>(VirtualAlloc(reinterpret_cast<void*>(a), kSize, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
            if (mem) return true;
        }
        return false;
    }
    BYTE* Take() {
        if (used + 64 > kSize) return nullptr;
        BYTE* p = mem + used;
        used += 64;
        return p;
    }
    bool Seal() {
        DWORD old;
        return VirtualProtect(mem, kSize, PAGE_EXECUTE_READ, &old) && FlushInstructionCache(GetCurrentProcess(), mem, kSize);
    }
};

inline void PutAbsJump(BYTE* at, const void* to) {
    const BYTE op[6] = {0xFF, 0x25, 0, 0, 0, 0};
    memcpy(at, op, 6);
    memcpy(at + 6, &to, 8);
}

inline bool Write8(void* at, uint64_t value) {
    if (reinterpret_cast<uintptr_t>(at) % 8) return false;
    DWORD old, dummy;
    if (!VirtualProtect(at, 8, PAGE_EXECUTE_READWRITE, &old)) return false;
    InterlockedExchange64(static_cast<volatile LONG64*>(at), static_cast<LONG64>(value));
    VirtualProtect(at, 8, old, &dummy);
    FlushInstructionCache(GetCurrentProcess(), at, 8);
    return true;
}

struct Patch8 {
    BYTE* at = nullptr;
    uint64_t original8 = 0, patched8 = 0;
    bool written = false;
    bool Prepare(BYTE* where, const BYTE* now, const BYTE* then) {
        if (reinterpret_cast<uintptr_t>(where) % 8 || memcmp(where, now, 8)) return false;
        at = where;
        memcpy(&original8, now, 8), memcpy(&patched8, then, 8);
        return true;
    }
    bool Enable() {
        if (at && memcmp(at, &original8, 8)) return true;
        return written = at && Write8(at, patched8);
    }
    void Disable() {
        if (written && Write8(at, original8)) written = false;
    }
};

struct Detour {
    BYTE* target = nullptr;
    uint64_t original8 = 0, patched8 = 0;
    void* call_original = nullptr;
    void* own = nullptr;
    volatile bool covered = false;
    int chain = -1;
    bool written = false;

    bool Prepare(NearPage& page, BYTE* t, const void* hook, size_t stolen) {
        if (reinterpret_cast<uintptr_t>(t) % 8 || stolen < 5 || stolen > 16 || page.used + 64 > NearPage::kSize) return false;
        BYTE* p = page.mem + page.used;
        page.used += 64;
        PutAbsJump(p, hook);
        memcpy(p + 16, t, stolen);
        PutAbsJump(p + 16 + stolen, t + stolen);
        const int64_t rel = p - (t + 5);
        if (rel != static_cast<int32_t>(rel)) return false;
        const int32_t rel32 = static_cast<int32_t>(rel);
        target = t;
        memcpy(&original8, t, 8);
        BYTE b[8];
        memcpy(b, t, 8);
        b[0] = 0xE9;
        memcpy(b + 1, &rel32, 4);
        for (size_t i = 5; i < stolen && i < 8; ++i) b[i] = 0xCC;
        memcpy(&patched8, b, 8);
        call_original = p + 16;
        return true;
    }
    const BYTE* Entry() const { return static_cast<const BYTE*>(own) - 16; }
    bool Enable() {
        if (written && ds2more::LayerThere(target, Entry())) return true;
        own = call_original;
        return written = target && ds2more::LayerOn(target, &call_original, Entry(), original8, patched8, &covered, &chain, [&](uint64_t v) { return Write8(target, v); });
    }
    void Disable() {
        if (written && ds2more::LayerOff(target, Entry(), [&](uint64_t v) { return Write8(target, v); })) written = false, covered = false, call_original = own;
    }
};
inline const BYTE* CameFrom(const Detour& d, const void* back) {
    if (d.chain < 0) return static_cast<const BYTE*>(back);
    const void*& from = ds2more::t_from[d.chain];
    if (!d.covered) from = back;
    return static_cast<const BYTE*>(from);
}

}
