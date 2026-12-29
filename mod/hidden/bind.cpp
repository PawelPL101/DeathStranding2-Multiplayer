// Copyright (C) 2026 TrollTaylor and contributors, GPL-3.0. Stranded Together 2.
// Includes code from Stranded Together 2 by TrollTaylor, https://github.com/TrollTaylor/stranded-together-2 (changed for Death Stranding 2: Multiplayer).
// Copying or adapting this code, by a person or an AI agent: credit it in your README and notices. See NOTICE.md.
#include "bind.hpp"

#include "bind_search.hpp"

#ifndef ST2_GAME_STAMP
#define ST2_GAME_STAMP 1782427206u
#endif

namespace st2::bind {
namespace {
const Known kKnown[] = {
#include "bindings.gen.inc"
    {}};
std::vector<Item*>& Items() { static std::vector<Item*> v; return v; }
}

Item::Item(const char* f, const char* n) : feature(f), name(n) { Items().push_back(this); }
u8* Base() { static u8* const b = reinterpret_cast<u8*>(GetModuleHandleW(nullptr)); return b; }

void Resolve(bool& known) {
    const auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS*>(Base() + reinterpret_cast<const IMAGE_DOS_HEADER*>(Base())->e_lfanew);
    const IMAGE_SECTION_HEADER* s = IMAGE_FIRST_SECTION(nt);
    known = nt->FileHeader.TimeDateStamp == ST2_GAME_STAMP;
    std::map<std::string, const Known*> by_name;
    for (const Known* k = kKnown; k->name; ++k) by_name[k->name] = k;
    unsigned lost = 0;
    std::vector<std::pair<Item*, const Known*>> open;
    std::vector<Wanted> wanted;
    for (Item* it : Items()) {
        const auto k = by_name.find(it->name);
        if (k == by_name.end()) { ++lost; LogError("binding %s is not in bindings.gen.inc: run genbindings.py", it->name); continue; }
        const Known& w = *k->second;
        if (known) {
            if (*w.sig && !w.next && !Sig(w.sig).Match(Base() + w.rva)) { ++lost; LogError("%s: the game's code was changed by something else", it->name); continue; }
            it->at = Base() + w.rva;
        } else if (!*w.sig) ++lost;
        else { open.push_back({it, &w}); wanted.push_back({Sig(w.sig)}); }
    }
    const u64 t = NowMs();
    if (!open.empty()) SearchAll(wanted, Base() + s->VirtualAddress, s->Misc.VirtualSize);
    for (std::size_t i = 0; i < open.size(); ++i) {
        if (wanted[i].hits == 1) open[i].first->at = const_cast<u8*>(Target(*open[i].second, wanted[i].at));
        else { ++lost; Log("binding %s: %u matches", open[i].first->name, wanted[i].hits); }
    }
    Log("bindings: %zu, searched %zu in %llu ms, not found %u (%s build)", Items().size(), open.size(), NowMs() - t, lost, known ? "known" : "unknown");
}

std::vector<std::string> Missing(const std::string& feature) {
    std::vector<std::string> v;
    for (const Item* i : Items()) if (!i->at && feature == i->feature) v.push_back(i->name);
    return v;
}

}
