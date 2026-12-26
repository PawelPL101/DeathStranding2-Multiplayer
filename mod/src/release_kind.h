#pragma once
#include <string.h>

namespace ds2coop {

#ifdef DS2COOP_RELEASE
constexpr bool kIsRelease = true;
#define DS2COOP_ECHO_BUILD "1.0.0-rc1"
#else
constexpr bool kIsRelease = false;
#endif

constexpr bool kReleaseSavesAlone = false;
constexpr bool kReleaseSavesTogether = false;
constexpr bool kTestSavesAlone = false;
constexpr bool kTestSavesTogether = false;
constexpr bool kSavesAlone = kIsRelease ? kReleaseSavesAlone : kTestSavesAlone;
constexpr bool kSavesTogether = kIsRelease ? kReleaseSavesTogether : kTestSavesTogether;

inline void PlainLog(char* line) {
    static const struct { const char *was, *now; } words[] = {{"echo Sam", "his Sam"}, {"THE ECHO", "HIS SAM"},
                                                           {"calls the PC named in coop.txt", "calls the game it has found"}, {"does its coop.txt name this PC", "was Host or Join chosen there"},
                                                           {"the address in coop.txt is this PC itself", "this PC has found itself"}};
    for (const auto& w : words)
        for (char* at = line; (at = strstr(at, w.was)) != nullptr;) {
            const size_t was = strlen(w.was), now = strlen(w.now);
            memcpy(at, w.now, now), memmove(at + now, at + was, strlen(at + was) + 1);
            at += now;
        }
}

}
