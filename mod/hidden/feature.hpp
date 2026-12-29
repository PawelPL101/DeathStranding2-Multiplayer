// Copyright (C) 2026 TrollTaylor and contributors, GPL-3.0. Stranded Together 2.
// Includes code from Stranded Together 2 by TrollTaylor, https://github.com/TrollTaylor/stranded-together-2 (changed for Death Stranding 2: Multiplayer).
#pragma once
#include "common.hpp"
#include "json.hpp"
namespace st2 {
enum class Phase : u8 { boot, title, loading, world, cutscene, room, dead, count };
inline constexpr const char* kPhaseNames[] = {"boot", "title", "loading", "world", "cutscene", "room", "dead"};
struct World {
    bool in = false, changed = false;
    u16 area = 0;
    u32 serial = 0;
    u8* player = nullptr;
    u8* entity = nullptr;
    double pos[3]{};
    u64 bits[2]{};
    Phase phase = Phase::boot;
    bool bit(unsigned n) const { return bits[n >> 6] >> (n & 63) & 1; }
};
extern World g_world;
struct Feature {
    static std::string Fail(const std::string& why) { return Json().Bool("ok", false).Str("error", why).Object(); }
    static std::string Ok(const std::string& fields = "") { return "{\"ok\":true" + (fields.empty() ? "" : "," + fields) + "}"; }
};
}
