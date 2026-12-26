#pragma once
#include "setup_core.h"
#include <algorithm>

namespace setup {

enum class Mode { Checking, Main, Working, Result, Broken };
enum class Job { None, Install, Remove, GetLog };
enum Cmd { kNone = 0, kInstall, kRemove, kGetLog, kChoose, kAgain, kClose };
enum class Tone { Calm, Wait, Work, Good, Bad };

struct State {
    Mode mode = Mode::Checking;
    Job job = Job::None;
    Look look;
    bool chose_wrong = false;
    bool updating = false;
    int step = 0;
    wstring step_text;
    Outcome outcome;
    Part part = Part::Setup;
    bool asked_remove = false;
};
struct ButtonSpec {
    wstring label;
    int cmd = kNone;
};
struct View {
    wstring kicker, headline;
    vector<wstring> lines;
    vector<wstring> todo;
    wstring notice;
    vector<ButtonSpec> buttons;
    Tone tone = Tone::Calm;
    int lit = 0;
    int active = -1;
    int failed = -1;
    wstring step_text;
    wstring tag;
    wstring build;
    bool can_close = true;
    bool test = true;
};

inline bool SameWords(const View& a, const View& b) {
    if (a.headline != b.headline || a.kicker != b.kicker || a.lines != b.lines || a.todo != b.todo || a.notice != b.notice || a.buttons.size() != b.buttons.size()) return false;
    for (size_t i = 0; i < a.buttons.size(); ++i)
        if (a.buttons[i].label != b.buttons[i].label) return false;
    return true;
}
inline wstring Caps(wstring s) {
    if (!s.empty()) CharUpperBuffW(&s[0], static_cast<DWORD>(s.size()));
    return s;
}
inline bool OurMod(const Look& l) { return l.mod.state == ModState::Same || l.mod.state == ModState::Older || l.mod.state == ModState::Newer; }
inline bool UpdateWaits(const Look& l) { return l.mod.state == ModState::Older || (l.mod.state == ModState::Same && !l.coop_fits); }
inline int RestLit(const Look& l) {
    if (!l.game || !l.known || l.running) return 0;
    return (l.mod.state == ModState::Same && l.coop_fits) || l.mod.state == ModState::Newer ? 5 : 1;
}
static_assert(!ds2coop::kTestSavesAlone && !ds2coop::kTestSavesTogether, "the test build saves by itself now: these three lines and the first line of its log say it does not");
constexpr wchar_t kNoSaving[] = L"TEST BUILD: the game only saves when you press Disconnect in a multiplayer game. To play normally, open this file again and press REMOVE.";
constexpr wchar_t kNoSavingHere[] = L"TEST BUILD: the game only saves when you press Disconnect in a multiplayer game. To play normally, press REMOVE.";
constexpr wchar_t kNoSavingThere[] = L"TEST BUILD: the game only saves when you press Disconnect in a multiplayer game. To play normally, open uninstall.exe and press REMOVE.";
inline wstring NetworkNote(const Role& r) {
    if (r.address_changed) return L"This PC's home-network address has changed since this file was made. The other player's copy will not find this PC: a new file is needed.";
    if (!r.host && !r.same_network) return L"This PC does not seem to be on the host PC's home network. Both PCs must use the same router: no guest Wi-Fi, no VPN.";
    return L"";
}

inline View WholeView(const State& s, const Payload& p) {
    View v;
    const Look& l = s.look;
    v.build = Caps(Wide(p.build));
    v.tag = l.role.host ? L"HOST" : L"GUEST";
    const wstring game = L"DEATH STRANDING 2: ON THE BEACH";
    const wstring game_line = l.known ? game + L"  \x00B7  VERSION " + Wide(l.version) : game;
    const wstring made_for = Wide(ds2coop::kRealBuilds[sizeof(ds2coop::kRealBuilds) / sizeof(ds2coop::kRealBuilds[0]) - 1].version);
    const wstring saves_first = L"Your saves are copied to a safe place before anything else.";
    const wstring this_build = Wide(p.build);
    v.lit = RestLit(l);

    if (s.mode == Mode::Broken) {
        v.headline = L"THIS FILE IS DAMAGED", v.tone = Tone::Bad, v.lit = 0, v.tag.clear();
        v.lines = {L"It did not arrive complete, or something changed it on the way.", L"Nothing was changed on this PC. Ask PawelPL101 for the file again."};
        v.buttons = {{L"CLOSE", kClose}};
        return v;
    }
    if (s.mode == Mode::Checking) {
        v.kicker = L"ONE MOMENT", v.headline = L"LOOKING FOR THE GAME", v.tone = Tone::Wait, v.active = 0, v.lit = 0, v.tag.clear();
        return v;
    }
    if (s.mode == Mode::Working) {
        v.kicker = game_line, v.tone = Tone::Work, v.can_close = false;
        v.headline = s.job == Job::Remove ? L"REMOVING" : s.job == Job::GetLog ? L"GETTING THE LOG" : s.updating ? L"UPDATING" : L"INSTALLING";
        if (s.job == Job::Install) v.active = v.lit = std::max(s.step, 1), v.step_text = s.step_text;
        return v;
    }
    if (s.mode == Mode::Result) {
        const Outcome& o = s.outcome;
        v.headline = o.title, v.lines = o.lines;
        if (s.job == Job::Install && o.ok) {
            v.kicker = L"DONE", v.tone = Tone::Good, v.lit = 5;
            v.tag = o.role.host ? L"HOST" : L"GUEST";
            if (const wstring note = NetworkNote(o.role); !note.empty()) v.lines.push_back(note);
            v.todo = {L"In Steam, open the Steam menu and choose Go Offline.", L"Start the game and load your save.", L"If Windows asks whether the game may use the network: allow it."};
            v.notice = kNoSaving;
            v.buttons = {{L"CLOSE", kClose}};
        } else if (o.ok) {
            v.kicker = L"DONE";
            v.buttons = {{L"CLOSE", kClose}, {L"BACK", kAgain}};
        } else if (s.job == Job::GetLog && !l.logs) {
            v.buttons = {{L"BACK", kAgain}, {L"CLOSE", kClose}};
        } else {
            v.kicker = L"STOPPED", v.tone = Tone::Bad;
            if (s.job == Job::Install && o.step >= 0 && o.step <= 3) v.failed = o.step;
            v.buttons = {{L"TRY AGAIN", kAgain}, {L"CLOSE", kClose}};
        }
        return v;
    }
    if (!l.game) {
        v.kicker = L"STEAM", v.headline = L"GAME NOT FOUND", v.tone = Tone::Bad, v.failed = 0, v.tag.clear();
        v.lines = {game + L" was not found through Steam on this PC.",
                   s.chose_wrong ? L"DS2.exe is not in the folder you chose. Choose the game's own folder." : L"If it is installed, choose the folder that DS2.exe is in."};
        v.buttons = {{L"CHOOSE FOLDER", kChoose}};
        return v;
    }
    if (!l.known) {
        v.kicker = game, v.headline = L"ANOTHER GAME VERSION", v.tone = Tone::Bad, v.failed = 0;
        v.lines = {L"This mod build is for game version " + made_for + L". The game on this PC is another version, so nothing was changed.", L"Ask PawelPL101 for a new file."};
        if (OurMod(l)) {
            v.lines.push_back(L"The mod that is installed switches itself off in this game version.");
            v.buttons = {{L"REMOVE", kRemove}, {L"GET LOG", kGetLog}};
        } else {
            v.buttons = {{L"CLOSE", kClose}};
            if (l.logs) v.buttons.push_back({L"GET LOG", kGetLog});
        }
        return v;
    }
    v.kicker = game_line;
    if (l.mod.state == ModState::Foreign) {
        v.headline = L"ANOTHER MOD IS IN THE WAY", v.tone = Tone::Bad, v.failed = 2, v.lit = 1;
        v.lines = {L"The game folder already has a winhttp.dll, and it is not this mod's.", L"This installer never touches other mods' files, so nothing was changed."};
        v.buttons = {{L"CLOSE", kClose}};
        if (l.logs) v.buttons.push_back({L"GET LOG", kGetLog});
        return v;
    }
    if (l.mod.state == ModState::Unreadable) {
        v.headline = L"A FILE CANNOT BE READ", v.tone = Tone::Bad, v.failed = 2, v.lit = 1;
        v.lines = {L"The winhttp.dll in the game folder cannot be read right now.", L"Close the game and any mod tools, then try again."};
        v.buttons = {{L"TRY AGAIN", kAgain}, {L"CLOSE", kClose}};
        if (l.logs) v.buttons.push_back({L"GET LOG", kGetLog});
        return v;
    }
    if (l.running) {
        v.headline = L"CLOSE THE GAME FIRST", v.tone = Tone::Wait, v.active = 0;
        v.lines = {L"The game is running.", L"This window goes on by itself once the game is closed."};
        if (OurMod(l) || l.logs) v.buttons = {{L"GET LOG", kGetLog}};
        return v;
    }
    const wstring network = NetworkNote(l.role);
    switch (l.mod.state) {
        case ModState::Older:
            v.headline = L"UPDATE READY";
            v.lines = {l.mod.build.empty() ? L"An older build is installed. This file: " + this_build + L"." : L"Installed now: " + Wide(l.mod.build) + L". This file: " + this_build + L".", RoleLine(l.role), saves_first};
            v.buttons = {{L"UPDATE", kInstall}, {L"GET LOG", kGetLog}, {L"REMOVE", kRemove}};
            v.notice = kNoSavingHere;
            break;
        case ModState::Same:
            if (l.coop_fits) {
                v.headline = L"ALREADY INSTALLED", v.tone = Tone::Good;
                v.lines = {L"This build (" + this_build + L") is in the game folder.", RoleLine(l.role)};
                v.buttons = {{L"GET LOG", kGetLog}, {L"INSTALL AGAIN", kInstall}, {L"REMOVE", kRemove}};
            } else {
                v.headline = L"UPDATE READY";
                v.lines = {L"This build (" + this_build + L") is in the game folder.", L"Its settings for this PC are missing or old.", RoleLine(l.role), saves_first};
                v.buttons = {{L"UPDATE", kInstall}, {L"GET LOG", kGetLog}, {L"REMOVE", kRemove}};
            }
            v.notice = kNoSavingHere;
            break;
        case ModState::Newer:
            v.headline = L"A NEWER BUILD IS INSTALLED", v.tone = Tone::Good;
            v.lines = {L"Installed now: " + Wide(l.mod.build) + L". This file is the older build " + this_build + L".", L"Keep the newer one, unless you were told to go back."};
            v.buttons = {{L"GET LOG", kGetLog}, {L"INSTALL THIS OLDER BUILD", kInstall}, {L"REMOVE", kRemove}};
            v.notice = network;
            return v;
        default:
            v.headline = L"READY TO INSTALL";
            v.lines = {RoleLine(l.role), saves_first};
            v.buttons = {{L"INSTALL", kInstall}};
            if (l.logs) v.buttons.push_back({L"GET LOG", kGetLog});
            v.notice = kNoSaving;
            break;
    }
    if (!network.empty()) v.lines.push_back(network);
    return v;
}

inline View PartView(const State& s, const Payload& p) {
    View v = WholeView(s, p);
    if (s.mode == Mode::Broken || s.mode == Mode::Checking || s.mode == Mode::Working) return v;
    const Look& l = s.look;
    const Outcome& o = s.outcome;
    auto has = [&](int cmd) { return std::any_of(v.buttons.begin(), v.buttons.end(), [cmd](const ButtonSpec& b) { return b.cmd == cmd; }); };
    auto drop = [&](int cmd) { v.buttons.erase(std::remove_if(v.buttons.begin(), v.buttons.end(), [cmd](const ButtonSpec& b) { return b.cmd == cmd; }), v.buttons.end()); };
    const bool waits = l.known && l.running && l.mod.state != ModState::Foreign && l.mod.state != ModState::Unreadable;
    if (s.mode == Mode::Main && l.game) {
        const bool install_led = !v.buttons.empty() && v.buttons[0].cmd == kInstall;
        if (s.part == Part::Setup) {
            if (l.un_beside && !s.asked_remove) drop(kRemove);
            if (l.log_beside) drop(kGetLog);
            if (!install_led && !v.buttons.empty() && v.buttons[0].cmd == kInstall) v.buttons.insert(v.buttons.begin(), ButtonSpec{L"CLOSE", kClose});
        } else if (s.part == Part::Uninstall) {
            drop(kInstall), drop(kGetLog);
            if (l.mod.state == ModState::None) {
                v.kicker.clear(), v.headline = L"IT WAS NOT INSTALLED", v.tone = Tone::Calm, v.active = v.failed = -1;
                v.lines = {L"There was no mod file in the game folder."};
                v.todo.clear(), v.notice.clear(), v.buttons = {{L"CLOSE", kClose}};
            } else if (OurMod(l) && l.known && !l.running) {
                v.headline = L"READY TO REMOVE", v.tone = Tone::Calm, v.active = v.failed = -1;
                const wstring this_build = Wide(p.build);
                if (l.mod.state == ModState::Same) v.lines = {L"This build (" + this_build + L") is in the game folder."};
                else v.lines = {l.mod.build.empty() ? L"An older build is installed. This file: " + this_build + L"." : L"Installed now: " + Wide(l.mod.build) + L". This file: " + this_build + L"."};
                v.todo.clear();
                v.notice = l.mod.state == ModState::Newer ? L"" : kNoSavingHere;
                v.buttons = {{L"REMOVE", kRemove}, {L"CLOSE", kClose}};
            }
        } else {
            v.headline = L"GETTING THE LOG", v.tone = Tone::Work, v.active = v.failed = -1;
            v.lines.clear(), v.todo.clear(), v.notice.clear(), v.buttons.clear();
        }
        if (v.buttons.empty() && s.part != Part::GetLog && !waits) v.buttons = {{L"CLOSE", kClose}};
    }
    if (s.mode == Mode::Result) {
        if (s.part == Part::Uninstall && s.job == Job::Remove && o.ok) v.buttons = {{L"CLOSE", kClose}};
        if (s.part == Part::GetLog && s.job == Job::GetLog && (o.ok || !l.logs)) v.buttons = {{L"CLOSE", kClose}};
    }
    if (v.notice == kNoSaving || v.notice == kNoSavingHere) v.notice = has(kRemove) ? kNoSavingHere : l.un_beside ? kNoSavingThere : kNoSaving;
    return v;
}
inline View BuildView(const State& s, const Payload& p) {
    View v = PartView(s, p);
    if (!p.release) return v;
    v.test = false, v.tag.clear();
    if (v.notice == kNoSaving || v.notice == kNoSavingHere || v.notice == kNoSavingThere) v.notice = g_release_words && !g_release_together ? kReleaseSaving : L"";
    for (vector<wstring>* lines : {&v.lines, &v.todo}) {
        for (wstring& line : *lines)
            if (line == RoleLine(Role{true}) || line == RoleLine(Role{false})) line.clear();
        ReleaseLines(lines);
    }
    return v;
}

}
