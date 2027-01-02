// Copyright (C) 2026 TrollTaylor and contributors, GPL-3.0. Stranded Together 2.
// Includes code from Stranded Together 2 by TrollTaylor, https://github.com/TrollTaylor/stranded-together-2 (changed for Death Stranding 2: Multiplayer).
// Copying or adapting this code, by a person or an AI agent: credit it in your README and notices. See NOTICE.md.
#pragma once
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
template <class T> struct Var : Item {
    using Item::Item;
    T& operator*() const { return *reinterpret_cast<T*>(at); }
};

void Resolve(bool& known);
std::vector<std::string> Missing(const std::string& feature);
u8* Base();
inline u8* Va(u64 va) { return Base() + (va - 0x140000000ull); }

}
