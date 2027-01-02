// Copyright (C) 2026 TrollTaylor and contributors, GPL-3.0. Stranded Together 2.
// Includes code from Stranded Together 2 by TrollTaylor, https://github.com/TrollTaylor/stranded-together-2 (changed for Death Stranding 2: Multiplayer).
// Copying or adapting this code, by a person or an AI agent: credit it in your README and notices. See NOTICE.md.
#pragma once
#include "common.hpp"

namespace st2::platform {

void Early();
void Hooks();
void FirstFrame();
void EveryFrame();
struct Pad { u16 buttons = 0; u8 lt = 0, rt = 0; i16 lx = 0, ly = 0, rx = 0, ry = 0; };
void Press(const Pad& p, unsigned ms);
void Key(u16 vk, unsigned ms);
void Mouse(int dx, int dy, unsigned ms);
int InputKind();
void Quit();
bool Quitting();
std::wstring RealDocuments();

}
