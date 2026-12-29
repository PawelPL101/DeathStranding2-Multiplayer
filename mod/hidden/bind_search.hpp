// Copyright (C) 2026 TrollTaylor and contributors, GPL-3.0. Stranded Together 2.
// Includes code from Stranded Together 2 by TrollTaylor, https://github.com/TrollTaylor/stranded-together-2 (changed for Death Stranding 2: Multiplayer).
// Copying or adapting this code, by a person or an AI agent: credit it in your README and notices. See NOTICE.md.
#pragma once
// Finds signatures ("48 8B ?? ?? 05") in a piece of code, all of them in one pass on the calling thread. This runs while Windows still sets the process
// up (DllMain): a second thread would not start before that is done, and waiting for one would stop the game for ever.
#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

namespace st2::bind {

struct Sig {
    std::vector<std::uint8_t> bytes, mask;
    explicit Sig(const char* s) {
        for (; *s; s += s[2] ? 3 : 2) {
            const bool wild = *s == '?';
            bytes.push_back(wild ? 0 : static_cast<std::uint8_t>(std::strtoul(std::string(s, 2).c_str(), nullptr, 16)));
            mask.push_back(wild ? 0 : 0xFF);
        }
    }
    bool Match(const std::uint8_t* p) const {
        for (std::size_t i = 0; i < bytes.size(); ++i) if ((p[i] & mask[i]) != bytes[i]) return false;
        return true;
    }
};
// A line of bindings.gen.inc. next: the signature is of an instruction that names the thing, with 4 bytes at disp, counted from next.
// align: the game rounds what it names down to this, for the thing lies somewhere in a larger buffer.
struct Known { const char* name = nullptr; std::uint32_t rva = 0; const char* sig = ""; std::uint32_t disp = 0, next = 0, align = 0; };
inline const std::uint8_t* Target(const Known& k, const std::uint8_t* at) {
    if (k.next) {
        std::int32_t d;
        std::memcpy(&d, at + k.disp, 4);
        at += k.next + static_cast<std::ptrdiff_t>(d);
    }
    return k.align ? reinterpret_cast<const std::uint8_t*>(reinterpret_cast<std::uintptr_t>(at) & ~static_cast<std::uintptr_t>(k.align - 1)) : at;
}
struct Wanted {
    Sig sig;
    const std::uint8_t* at = nullptr;      // the first place
    unsigned hits = 0;                     // 2: more than one
};

// Each signature is looked for by four of its bytes that stand together, the four that are rarest in the code.
inline void SearchAll(std::vector<Wanted>& wanted, const std::uint8_t* text, std::size_t size) {
    const auto key = [](const std::uint8_t* p) { std::uint32_t v; std::memcpy(&v, p, 4); return v * 2654435761u >> 16; };
    struct Entry { Wanted* w; std::size_t off; };
    std::vector<std::uint32_t> common(65536);
    for (std::size_t i = 0; i + 4 <= size; i += 7) ++common[key(text + i)];
    std::vector<std::vector<Entry>> table(65536);
    std::vector<std::uint8_t> any(65536);
    const auto hit = [&](Wanted& w, const std::uint8_t* p) { if (w.hits < 2 && w.sig.Match(p) && ++w.hits == 1) w.at = p; };
    for (Wanted& w : wanted) {
        const std::size_t n = w.sig.bytes.size();
        std::size_t best = n;
        for (std::size_t i = 0; i + 4 <= n; ++i) {
            if (std::count(w.sig.mask.begin() + static_cast<std::ptrdiff_t>(i), w.sig.mask.begin() + static_cast<std::ptrdiff_t>(i) + 4, 0xFF) != 4) continue;
            if (best == n || common[key(&w.sig.bytes[i])] < common[key(&w.sig.bytes[best])]) best = i;
        }
        if (best < n) { const auto k = key(&w.sig.bytes[best]); table[k].push_back({&w, best}); any[k] = 1; }
        else for (std::size_t i = 0; n && i + n <= size && w.hits < 2; ++i) hit(w, text + i);      // no four together: the slow way
    }
    for (std::size_t i = 0; i + 4 <= size; ++i) {
        const auto k = key(text + i);
        if (!any[k]) continue;
        for (const Entry& e : table[k]) if (i >= e.off && i - e.off + e.w->sig.bytes.size() <= size) hit(*e.w, text + i - e.off);
    }
}

} // namespace st2::bind
