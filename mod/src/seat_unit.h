#pragma once
#ifdef DS2COOP_HIDDEN
#include "../hidden/hidden.h"
#define GetModuleFileNameW HiddenFileName
#endif
#include <windows.h>
#include <stdarg.h>
#include <stdio.h>

#if DS2COOP_SEAT == 2
#define DS2COOP_SEAT_SPACE ds2coop_link2
#define DS2COOP_SEAT_PREPARES Link2Prepares
#define DS2COOP_SEAT_OPENS Link2Opens
#else
#define DS2COOP_SEAT_SPACE ds2coop_link3
#define DS2COOP_SEAT_PREPARES Link3Prepares
#define DS2COOP_SEAT_OPENS Link3Opens
#endif

#ifdef DS2COOP_HIDDEN
namespace DS2COOP_SEAT_SPACE {
using namespace ds2coop;
}
#endif
#define ds2coop DS2COOP_SEAT_SPACE

#include "known_game.h"
#include "echo_test.h"

bool DS2COOP_SEAT_PREPARES(BYTE* base, size_t size) { return ds2coop::SeatPrepares(base, size); }
bool DS2COOP_SEAT_OPENS(BYTE* base) { return ds2coop::SeatOpens(base); }
