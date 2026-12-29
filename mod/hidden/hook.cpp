// Copyright (C) 2026 TrollTaylor and contributors, GPL-3.0. Stranded Together 2.
// Includes code from Stranded Together 2 by TrollTaylor, https://github.com/TrollTaylor/stranded-together-2 (changed for Death Stranding 2: Multiplayer).
// Copying or adapting this code, by a person or an AI agent: credit it in your README and notices. See NOTICE.md.
#include "hook.hpp"

#include <MinHook.h>

namespace st2::hook {

bool Install(const bind::Item& t, void* detour, void** original) {
    static const MH_STATUS init = MH_Initialize();
    if (init != MH_OK) { LogError("hooks: MinHook does not start: %s", MH_StatusToString(init)); return false; }
    if (!t.at) { LogError("hook %s: not found", t.name); return false; }
    MH_STATUS s = MH_CreateHook(t.at, detour, original);
    if (s == MH_OK) s = MH_EnableHook(t.at);
    if (s != MH_OK) { LogError("hook %s: %s", t.name, MH_StatusToString(s)); return false; }
    return true;
}

void* Import(const char* dll, const char* name, void* replacement) {
    u8* base = bind::Base();
    const auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS*>(base + reinterpret_cast<const IMAGE_DOS_HEADER*>(base)->e_lfanew);
    const auto& d = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
    if (!d.Size) return nullptr;
    for (const auto* i = reinterpret_cast<const IMAGE_IMPORT_DESCRIPTOR*>(base + d.VirtualAddress); i->Name; ++i) {
        if (dll && _stricmp(reinterpret_cast<const char*>(base + i->Name), dll) != 0) continue;
        const auto* names = reinterpret_cast<const IMAGE_THUNK_DATA*>(base + i->OriginalFirstThunk);
        auto* slots = reinterpret_cast<IMAGE_THUNK_DATA*>(base + i->FirstThunk);
        for (; names->u1.AddressOfData; ++names, ++slots) {
            if (IMAGE_SNAP_BY_ORDINAL(names->u1.Ordinal)) continue;
            if (std::strcmp(reinterpret_cast<const IMAGE_IMPORT_BY_NAME*>(base + names->u1.AddressOfData)->Name, name) != 0) continue;
            void* old = reinterpret_cast<void*>(slots->u1.Function);
            DWORD prot;
            if (!VirtualProtect(slots, sizeof *slots, PAGE_READWRITE, &prot)) return nullptr;
            slots->u1.Function = reinterpret_cast<ULONGLONG>(replacement);
            VirtualProtect(slots, sizeof *slots, prot, &prot);
            return old;
        }
    }
    return nullptr;
}

}
