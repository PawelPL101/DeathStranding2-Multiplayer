// Copyright (C) 2026 TrollTaylor and contributors, GPL-3.0. Stranded Together 2.
// Includes code from Stranded Together 2 by TrollTaylor, https://github.com/TrollTaylor/stranded-together-2 (changed for Death Stranding 2: Multiplayer).
// Copying or adapting this code, by a person or an AI agent: credit it in your README and notices. See NOTICE.md.
#pragma once
#include "bind.hpp"

namespace st2::hook {

bool Install(const bind::Item& target, void* detour, void** original);
template <class R, class... A> bool Install(const bind::Fn<R(A...)>& target, R (*detour)(A...), R (**original)(A...)) {
    return Install(static_cast<const bind::Item&>(target), reinterpret_cast<void*>(detour), reinterpret_cast<void**>(original));
}
void* Import(const char* dll, const char* name, void* replacement);
template <class F> F Import(const char* dll, const char* name, F replacement) {
    return reinterpret_cast<F>(Import(dll, name, reinterpret_cast<void*>(replacement)));
}

}
