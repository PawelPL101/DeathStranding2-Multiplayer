// Copyright (C) 2026 TrollTaylor and contributors, GPL-3.0. Stranded Together 2.
// Includes code from Stranded Together 2 by TrollTaylor, https://github.com/TrollTaylor/stranded-together-2 (changed for Death Stranding 2: Multiplayer).
#pragma once
// What a scenario file says (docs/testenv.md), conditions on status.json, and the st2.ini of each game.
#include <map>
#include <string>
#include <vector>

#include "json.hpp"
#include "util.hpp"

namespace te {

// "<path> <op> <value>". Path: dotted keys, a number for an element of a list, * for every element, # for how many there are.
// Ops: == != < <= > >= has exists missing. A path that is not there makes everything false except "missing".
struct Condition {
    std::string text, path, op, value;
    static Condition Parse(const std::string& text);          // throws
    bool Test(const Json& status, std::string* seen = nullptr) const;  // seen: the value found, for messages
};
std::vector<Json> Resolve(const Json& root, std::string_view path);

using IniValues = std::vector<std::pair<std::string, std::string>>;  // "section.key", value

struct GameDef {
    std::string name;
    fs::path ini;            // a ready st2.ini, used as it is; empty: built from the values
    IniValues set;           // common values first, then the game's own
    std::string save;        // a folder in testenv-saves; empty: none
    std::string args;        // added to the command line
    bool autostart = true;
    bool launcher = false;   // started by the launcher's own code (launch.cpp), as a player who joins; needs `ini`
};

struct Step {
    enum class Kind { wait, check, same, send, shot, sleep, kill, quit, start };
    Kind kind;
    std::string text;                       // what is shown and written down
    std::vector<std::string> games;         // empty: all that run
    std::vector<Condition> conditions;      // wait, check; send: what the answer must fulfil
    std::string argument;                   // send: the command; shot: the name
    std::vector<std::pair<std::string, std::string>> values;  // same: game, path
    double tolerance = 0;
    double seconds = 0;                     // sleep: how long; else the timeout
};

struct Scenario {
    std::string name, text;
    std::vector<GameDef> games;
    std::vector<Step> steps;
    bool user_settings = false;             // copy the user's game_settings.cfg and bindings.cfg
    double timeout = 1800, stagger = 15, start_timeout = 180, hang = 30, quit_timeout = 30;
    double ram_gb = 7.5, disk_gb = 5;       // free memory per game (seen: 7 to 8.4 GB in the world), free disk for the run
    int leave_cpus = 0;                     // logical processors the games may not use

    static Scenario Load(const fs::path& file);  // throws; unknown keys are errors
    Step ParseStep(const std::string& json) const;  // one more step for these games; throws
};

// st2.ini
std::string IniGet(std::string_view ini, std::string_view section, std::string_view key);
void IniSet(std::string& ini, const std::string& section, const std::string& key, const std::string& value);
void IniDropSection(std::string& ini, const std::string& section);

struct IniFacts { std::string pipes, secret; fs::path shots; };  // pipes: what the names of the control pipes start with
// The text of a game's st2.ini. With a ready file only [test] and [game] redirect are changed; `ignored` names what was not used.
std::string BuildIni(const Scenario& s, std::size_t game, const IniFacts& facts, std::string* ignored = nullptr);

// game_settings.cfg with the options that a hidden run needs switched off. `text` may be empty.
std::string ForceGameSettings(std::string text);

} // namespace te
