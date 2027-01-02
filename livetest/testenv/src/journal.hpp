// Copyright (C) 2026 TrollTaylor and contributors, GPL-3.0. Stranded Together 2.
// Includes code from Stranded Together 2 by TrollTaylor, https://github.com/TrollTaylor/stranded-together-2 (changed for Death Stranding 2: Multiplayer).
#pragma once
#include "util.hpp"

namespace te {

struct Restored {
    bool ok = true;
    std::string note;
};

class Journal {
public:
    explicit Journal(fs::path dir) : dir_(std::move(dir)) {}
    bool open() const { return fs::exists(dir_ / "journal.json"); }
    void Install(const fs::path& dll, const fs::path& game_dir, const std::string& run_id);
    Restored Restore();
private:
    fs::path dir_;
};

}
