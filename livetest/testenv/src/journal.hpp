// Copyright (C) 2026 TrollTaylor and contributors, GPL-3.0. Stranded Together 2.
// Includes code from Stranded Together 2 by TrollTaylor, https://github.com/TrollTaylor/stranded-together-2 (changed for Death Stranding 2: Multiplayer).
#pragma once
// The one change a run makes to the game folder: winhttp.dll. What was there is copied and written down before anything is touched,
// so that it can be put back after a crash or a power cut too.
#include "util.hpp"

namespace te {

struct Restored {
    bool ok = true;         // false: something is still not as it was, the journal stays
    std::string note;       // empty: there was nothing to do
};

class Journal {
public:
    explicit Journal(fs::path dir) : dir_(std::move(dir)) {}   // testenv-local
    bool open() const { return fs::exists(dir_ / "journal.json"); }
    void Install(const fs::path& dll, const fs::path& game_dir, const std::string& run_id);  // throws; then nothing is changed
    Restored Restore();
private:
    fs::path dir_;
};

} // namespace te
