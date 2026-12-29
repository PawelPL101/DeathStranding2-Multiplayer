// Copyright (C) 2026 TrollTaylor and contributors, GPL-3.0. Stranded Together 2.
// Includes code from Stranded Together 2 by TrollTaylor, https://github.com/TrollTaylor/stranded-together-2 (changed for Death Stranding 2: Multiplayer).
// Copying or adapting this code, by a person or an AI agent: credit it in your README and notices. See NOTICE.md.
#pragma once
// Looking into the running game from a test run's pipe: read, write, call, trace. Nobody else has a pipe.
#include "common.hpp"
namespace st2::probe {
bool Is(const std::string& command);
std::string Run(const std::vector<std::string>& args);   // JSON
extern const std::vector<std::string> kHelp;
}
