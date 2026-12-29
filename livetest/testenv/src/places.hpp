// Copyright (C) 2026 TrollTaylor and contributors, GPL-3.0. Stranded Together 2.
// Includes code from Stranded Together 2 by TrollTaylor, https://github.com/TrollTaylor/stranded-together-2 (changed for Death Stranding 2: Multiplayer).
#pragma once
// Where things are on this PC, whether a run may start, and what must be the same after it.
#include <map>

#include "scenario.hpp"

namespace te {

inline constexpr wchar_t kGameFolder[] = L"DEATH STRANDING 2 - ON THE BEACH";

struct Places {
    fs::path root;                     // the repository
    fs::path dll;                      // winhttp.dll to test: the whole mod
    fs::path game_dir;
    std::wstring exe = L"DS2.exe";
    fs::path documents;                // the user's Documents
    std::string tag;                   // tests only: own mutex and stop event
    bool any_build = false;

    bool real() const { return _wcsicmp(exe.c_str(), L"DS2.exe") == 0; }
    fs::path saves() const { return documents / kGameFolder; }
    fs::path runs() const { return root / "testenv-runs"; }
    fs::path local() const { return root / "testenv-local"; }
    std::wstring object(const wchar_t* what) const { return std::wstring(L"Local\\st2-testenv-") + what + (tag.empty() ? L"" : L"-" + Wide(tag)); }

    void FillIn(const fs::path& bin);  // finds what was not given
};

std::string SteamId(const Places& p);  // the user's folder name below saves(); empty: none
// Why the scenario cannot run now, in a sentence for the user; empty: it can. Changes nothing.
std::string WhyNot(const Places& p, const Scenario& s);

struct Print { std::string stamp, hash; };  // size and time; hash of the contents, empty if they were not read
using Snapshot = std::map<std::string, Print>;
// Contents of everything of the user's that a game could change: saves, Steam Cloud copy, registry key. Read only.
Snapshot TakeSnapshot(const Places& p);
// Sizes and times of the same files: cheap enough for every second.
Snapshot QuickSnapshot(const Places& p);
std::vector<std::string> Changes(const Snapshot& before, const Snapshot& after);
// A copy of the saves and of the registry key in testenv-local/saves-backup/<hash>, one per state, the newest 5.
void BackupSaves(const Places& p, const Snapshot& now);

} // namespace te
