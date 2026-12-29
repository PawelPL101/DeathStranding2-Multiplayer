// Copyright (C) 2026 TrollTaylor and contributors, GPL-3.0. Stranded Together 2.
// Includes code from Stranded Together 2 by TrollTaylor, https://github.com/TrollTaylor/stranded-together-2 (changed for Death Stranding 2: Multiplayer).
#pragma once
// One hidden game: its process in a job of its own, its status.json and its control pipe.
#include <functional>
#include <map>

#include "json.hpp"
#include "util.hpp"

namespace te {

// A desktop of the user's window station that is never shown.
class Desktop {
public:
    explicit Desktop(const std::string& name);  // throws
    ~Desktop() { CloseDesktop(h_); }
    Desktop(const Desktop&) = delete;
    Desktop& operator=(const Desktop&) = delete;
    std::wstring path() const { return L"WinSta0\\" + name_; }
private:
    std::wstring name_;
    HDESK h_;
};

struct Launch {
    fs::path exe;
    std::wstring args;
    std::map<std::wstring, std::wstring> env;   // on top of our own
    std::wstring desktop;
    int leave_cpus = 0;
};

class Game {
public:
    enum class State { waiting, running, quit, killed, crashed, hung };
    std::string name;
    fs::path dir;                     // the instance folder
    std::string pipe;
    State state = State::waiting;
    DWORD exit_code = 0;
    bool leaving = false;             // told to quit: an exit is expected
    int starts = 0;
    bool ui_limits = true;            // false: Windows refused them, see Start

    Json status;                      // the last status.json
    ULONGLONG started = 0, updated = 0;  // GetTickCount64; updated: 0 = no status yet

    // over all starts
    std::size_t peak_ram = 0, peak_commit = 0;
    double fps_min = 0, fps_max = 0, fps_sum = 0;
    int fps_count = 0;

    void Start(const Launch& l);      // suspended into the job, then let go; throws
    void Kill();                      // the game and everything it started; returns when they are gone
    bool ended();                     // true once the process is gone; exit_code is set then
    void ReadStatus();
    void Measure();
    bool Owns(DWORD pid) const;
    DWORD pid() const { return pid_; }
    bool running() const { return state == State::running; }

    // One command, one line of answer. `idle` is called while waiting and returns false to give up.
    // Throws when there is no answer in time or it is not JSON.
    Json Send(const std::string& command, double timeout_s, const std::function<bool()>& idle);

    std::vector<std::string> LastLog(std::size_t lines) const;
    std::vector<std::string> LogErrors(std::size_t most) const;  // over all starts
    std::vector<fs::path> Dumps() const;

private:
    Handle job_, process_;
    DWORD pid_ = 0;
    std::int64_t status_time_ = 0;
};
const char* StateName(Game::State s);

} // namespace te
