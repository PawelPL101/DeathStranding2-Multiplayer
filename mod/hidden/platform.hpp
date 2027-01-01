// Copyright (C) 2026 TrollTaylor and contributors, GPL-3.0. Stranded Together 2.
// Includes code from Stranded Together 2 by TrollTaylor, https://github.com/TrollTaylor/stranded-together-2 (changed for Death Stranding 2: Multiplayer).
// Copying or adapting this code, by a person or an AI agent: credit it in your README and notices. See NOTICE.md.
#pragma once
// The process around the game: where it keeps its files, what it may contact, how a hidden test game behaves.
#include "common.hpp"

namespace st2::platform {

// From DllMain, before any of the game's code: import patches only.
void Early();
// From DllMain too, when the game's functions are known.
void Hooks();
// On the main thread at the first frame: hooks and settings that need the game to be up.
void FirstFrame();
void EveryFrame();
// The scripted pad (test.pad): buttons are XINPUT_GAMEPAD bits; held for ms, then released.
struct Pad { u16 buttons = 0; u8 lt = 0, rt = 0; i16 lx = 0, ly = 0, rx = 0, ry = 0; };
void Press(const Pad& p, unsigned ms);
void Key(u16 vk, unsigned ms);  // keyboard and mouse, for this hidden window alone; the next Press goes back to the pad
void Mouse(int dx, int dy, unsigned ms);  // so far in every frame
int InputKind();                 // what the game thinks is in his hands
void Quit();                    // the way the game's own menu leaves
bool Quitting();                       // the game ends after this frame
std::wstring RealDocuments();   // the user's own save folder root, for copying from (never written)

} // namespace st2::platform
