#pragma once
#include <string>
#include <vector>

namespace setup {

struct ReleaseWord {
    const wchar_t *now, *then;
};
inline bool g_release_words = false;
constexpr ReleaseWord kReleaseWords[] = {
    {L"Start the game and load your save.", L"Start the game and choose Multiplayer on the title screen."},
    {L"Ask PawelPL101 for a new file.", L"A new version of the mod is needed."},
    {L"Nothing was changed on this PC. Ask PawelPL101 for the file again.", L"Nothing was changed on this PC. Download it again."},
    {L"Do not switch your antivirus off. Tell PawelPL101 what it said.", L"Do not switch your antivirus off. Report what it said where you downloaded this file."},
    {L"Send that file to PawelPL101.", L"Add that file when you report a problem."},
};
constexpr wchar_t kReleaseSaving[] = L"After you choose Host or Join, the game only saves when you press Disconnect in a multiplayer game.";
inline bool g_release_together = ds2coop::kReleaseSavesTogether;
constexpr wchar_t kGoOffline[] = L"In Steam, open the Steam menu and choose Go Offline.";

inline void ReleaseLines(std::vector<std::wstring>* lines) {
    std::vector<std::wstring> out;
    for (std::wstring& line : *lines) {
        if (line.empty() || line == kGoOffline || (!g_release_words && line == kReleaseWords[0].now)) continue;
        for (const ReleaseWord& w : kReleaseWords)
            if (g_release_words && line == w.now) line = w.then;
        out.push_back(line);
    }
    lines->swap(out);
}

}
