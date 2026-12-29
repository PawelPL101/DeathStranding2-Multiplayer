// Copyright (C) 2026 TrollTaylor and contributors, GPL-3.0. Stranded Together 2.
// Includes code from Stranded Together 2 by TrollTaylor, https://github.com/TrollTaylor/stranded-together-2 (changed for Death Stranding 2: Multiplayer).
#pragma once
// One run from start to end: docs/testenv.md.
#include "places.hpp"

namespace te {

enum ExitCode { kPass = 0, kFail = 1, kRefused = 2, kStopped = 3, kNotPutBack = 4 };

// `stop`: a manual reset event that ends the run cleanly. `hurry`: the console is being closed, seconds are left.
int Run(const Places& p, const Scenario& s, HANDLE stop, const bool volatile& hurry);

} // namespace te
