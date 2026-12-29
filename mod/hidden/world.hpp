// Copyright (C) 2026 TrollTaylor and contributors, GPL-3.0. Stranded Together 2.
// Includes code from Stranded Together 2 by TrollTaylor, https://github.com/TrollTaylor/stranded-together-2 (changed for Death Stranding 2: Multiplayer).
// Copying or adapting this code, by a person or an AI agent: credit it in your README and notices. See NOTICE.md.
#pragma once
// What the game is doing now, and the few engine calls every feature needs.
#include "bind.hpp"
#include "feature.hpp"

namespace st2::game {

extern bind::Var<u8*> GameModule;
extern bind::Var<u8*> GameState;       // DSGameState*
extern bind::Var<u8*> RenderConfig;
void Observe();                         // once a frame: fills g_world
bool LoadBusy();                        // a load is running or about to
int StateId();                          // GameModule's state: 1 Loading, 3 SyncingObjects, 4 PreGame, 5 InGame; 0 none
bool SaveEntryOpen();                   // a save or load is being worked on
extern const char* const kBitNames[128];

} // namespace st2::game
namespace st2 { inline u64 g_scene_over = 0; }      // when a scene that others saw too was over here: it leaves everybody at the same spot. Game thread
