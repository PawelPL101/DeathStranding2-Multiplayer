#pragma once
#include <stdio.h>

#define DS2COOP_FOLDER L"ds2coop"
#define DS2COOP_PAIR_FILE L"coop.txt"

namespace setup {

inline int CoopTextInto(bool host, const unsigned char* abcd, char* out, size_t room) {
    const char* const note = "# Death Stranding 2: Multiplayer. Written by the installer: the one line below says what this PC does.\r\n";
    const int n = host ? snprintf(out, room, "%shost\r\n", note) : snprintf(out, room, "%sjoin %u.%u.%u.%u\r\n", note, abcd[0], abcd[1], abcd[2], abcd[3]);
    return n > 0 && static_cast<size_t>(n) < room ? n : 0;
}
constexpr char kCoopMenu[] = "# Written by the installer: the one line below says what this PC does.\r\nmenu\r\n";

}
