// Copyright (C) 2026 TrollTaylor and contributors, GPL-3.0. Stranded Together 2.
// Includes code from Stranded Together 2 by TrollTaylor, https://github.com/TrollTaylor/stranded-together-2 (changed for Death Stranding 2: Multiplayer).
#pragma once
#include <map>

#include "scenario.hpp"

namespace te {

inline constexpr wchar_t kGameFolder[] = L"DEATH STRANDING 2 - ON THE BEACH";

struct Places {
    fs::path root;
    fs::path dll;
    fs::path game_dir;
    std::wstring exe = L"DS2.exe";
    fs::path documents;
    std::string tag;
    bool any_build = false;

    bool real() const { return _wcsicmp(exe.c_str(), L"DS2.exe") == 0; }
    fs::path saves() const { return documents / kGameFolder; }
    fs::path runs() const { return root / "testenv-runs"; }
    fs::path local() const { return root / "testenv-local"; }
    std::wstring object(const wchar_t* what) const { return std::wstring(L"Local\\st2-testenv-") + what + (tag.empty() ? L"" : L"-" + Wide(tag)); }

    void FillIn(const fs::path& bin);
};

std::string SteamId(const Places& p);
std::string WhyNot(const Places& p, const Scenario& s);

struct Print { std::string stamp, hash; };
using Snapshot = std::map<std::string, Print>;
Snapshot TakeSnapshot(const Places& p);
Snapshot QuickSnapshot(const Places& p);
std::vector<std::string> Changes(const Snapshot& before, const Snapshot& after);
void BackupSaves(const Places& p, const Snapshot& now);

}
