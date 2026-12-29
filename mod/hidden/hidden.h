// Copyright (C) 2026 TrollTaylor and contributors, GPL-3.0. Stranded Together 2.
// Includes code from Stranded Together 2 by TrollTaylor, https://github.com/TrollTaylor/stranded-together-2 (changed for Death Stranding 2: Multiplayer).
#pragma once
#include <windows.h>

namespace ds2coop {
struct HiddenMod {
    bool (*choose)(bool host);
    int (*tell)(char* json, int room);
    bool (*command)(const char* line, char* json, int room);
};
bool HiddenStart();
void HiddenFrames();
void HiddenGives(const HiddenMod& mod);
DWORD WINAPI HiddenFileName(HMODULE module, LPWSTR out, DWORD room);
bool HiddenDocuments(wchar_t* out);
SHORT WINAPI HiddenKey(int key);
HWND WINAPI HiddenFront();
}
