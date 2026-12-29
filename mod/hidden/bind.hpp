// Copyright (C) 2026 TrollTaylor and contributors, GPL-3.0. Stranded Together 2.
// Includes code from Stranded Together 2 by TrollTaylor, https://github.com/TrollTaylor/stranded-together-2 (changed for Death Stranding 2: Multiplayer).
// Copying or adapting this code, by a person or an AI agent: credit it in your README and notices. See NOTICE.md.
#pragma once
// The game's functions and globals by name. Declared where they are used:
//     bind::Fn<bool(void* game, u8 group)> Pause{"platform", "GameModulePause"};
//     bind::Var<void*> GameModule{"platform", "GameModulePtr"};
// tools/re/genbindings.py finds these lines and writes the signatures (bindings.gen.inc).
#include "common.hpp"

namespace st2::bind {

struct Item {
    const char *feature, *name;
    u8* at = nullptr;
    Item(const char* feature, const char* name);
    Item(const Item&) = delete;
    explicit operator bool() const { return at != nullptr; }
};

template <class F> struct Fn;
template <class R, class... A> struct Fn<R(A...)> : Item {
    using Ptr = R (*)(A...);
    using Item::Item;
    R operator()(A... a) const { return reinterpret_cast<Ptr>(at)(a...); }
    Ptr ptr() const { return reinterpret_cast<Ptr>(at); }
};
// A global variable of the game. *X reads it, X.at is its address.
template <class T> struct Var : Item {
    using Item::Item;
    T& operator*() const { return *reinterpret_cast<T*>(at); }
};

// Finds everything. known = the exe is the build that was analysed (then nothing is searched).
void Resolve(bool& known);
std::vector<std::string> Missing(const std::string& feature);
u8* Base();
inline u8* Va(u64 va) { return Base() + (va - 0x140000000ull); }  // for probes only

} // namespace st2::bind
