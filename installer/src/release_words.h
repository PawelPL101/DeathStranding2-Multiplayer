#pragma once
#include <string>
#include <vector>

namespace setup {

struct ReleaseWord {
    const wchar_t *now, *then;
};
inline bool g_release_words = true;
constexpr ReleaseWord kReleaseWords[] = {
    {L"A newer version of the mod is needed.", L"A newer version of the mod is needed."},
    {L"Please download it again.", L"Please download it again."},
    {L"Do not switch your antivirus off. Send what it said to contact.pawelpl101@gmail.com.", L"Do not switch your antivirus off. Send what it said to contact.pawelpl101@gmail.com."},
    {L"Need help? Send that file to contact.pawelpl101@gmail.com.", L"Need help? Send that file to contact.pawelpl101@gmail.com."},
};
constexpr wchar_t kReleaseSaving[] = L"After you choose Host or Join, the game only saves when you press Disconnect in a multiplayer game.";
inline bool g_release_together = ds2coop::kReleaseSavesTogether;

inline void ReleaseLines(std::vector<std::wstring>* lines) {
    std::vector<std::wstring> out;
    for (std::wstring& line : *lines) {
        if (line.empty()) continue;
        for (const ReleaseWord& w : kReleaseWords)
            if (g_release_words && line == w.now) line = w.then;
        out.push_back(line);
    }
    lines->swap(out);
}

}
