#pragma once
#include <windows.h>

namespace ds2coop {

struct KnownBuild {
    DWORD stamp;
    DWORD image_size;
    DWORD entry_rva;
    const char* version;
};

constexpr KnownBuild kRealBuilds[] = {
    {0x6A3DAE46, 0x0B292000, 0x00CE10A0, "1.10.89.0"},
};
static_assert(sizeof(kRealBuilds) == sizeof(KnownBuild), "one mod file fits one DS2.exe only");

}
