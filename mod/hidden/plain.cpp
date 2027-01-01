#include <windows.h>
#include "hidden.h"
#include "../src/winhttp_exports.inc"
BOOL APIENTRY DllMain(HMODULE, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH && ds2coop::HiddenStart()) ds2coop::HiddenFrames();
    return TRUE;
}
