// Copyright (C) 2026 TrollTaylor and contributors, GPL-3.0. Stranded Together 2.
// Includes code from Stranded Together 2 by TrollTaylor, https://github.com/TrollTaylor/stranded-together-2 (changed for Death Stranding 2: Multiplayer).
#pragma once
#include <map>
#include <string>
#include <vector>

#include "json.hpp"
#include "util.hpp"

namespace te {

struct Condition {
    std::string text, path, op, value;
    static Condition Parse(const std::string& text);
    bool Test(const Json& status, std::string* seen = nullptr) const;
};
std::vector<Json> Resolve(const Json& root, std::string_view path);

using IniValues = std::vector<std::pair<std::string, std::string>>;

struct GameDef {
    std::string name;
    fs::path ini;
    IniValues set;
    std::string save;
    std::string args;
    bool autostart = true;
    bool launcher = false;
};

struct Step {
    enum class Kind { wait, check, same, send, shot, sleep, kill, quit, start };
    Kind kind;
    std::string text;
    std::vector<std::string> games;
    std::vector<Condition> conditions;
    std::string argument;
    std::vector<std::pair<std::string, std::string>> values;
    double tolerance = 0;
    double seconds = 0;
};

struct Scenario {
    std::string name, text;
    std::vector<GameDef> games;
    std::vector<Step> steps;
    bool user_settings = false;
    double timeout = 1800, stagger = 15, start_timeout = 180, hang = 30, quit_timeout = 30;
    double ram_gb = 7.5, disk_gb = 5;
    int leave_cpus = 0;

    static Scenario Load(const fs::path& file);
    Step ParseStep(const std::string& json) const;
};

std::string IniGet(std::string_view ini, std::string_view section, std::string_view key);
void IniSet(std::string& ini, const std::string& section, const std::string& key, const std::string& value);
void IniDropSection(std::string& ini, const std::string& section);

struct IniFacts { std::string pipes, secret; fs::path shots; };
std::string BuildIni(const Scenario& s, std::size_t game, const IniFacts& facts, std::string* ignored = nullptr);

std::string ForceGameSettings(std::string text);

}
