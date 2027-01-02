// Copyright (C) 2026 TrollTaylor and contributors, GPL-3.0. Stranded Together 2.
// Includes code from Stranded Together 2 by TrollTaylor, https://github.com/TrollTaylor/stranded-together-2 (changed for Death Stranding 2: Multiplayer).
#pragma once
#include <functional>
#include <map>

#include "json.hpp"
#include "util.hpp"

namespace te {

class Desktop {
public:
    explicit Desktop(const std::string& name);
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
    std::map<std::wstring, std::wstring> env;
    std::wstring desktop;
    int leave_cpus = 0;
};

class Game {
public:
    enum class State { waiting, running, quit, killed, crashed, hung };
    std::string name;
    fs::path dir;
    std::string pipe;
    State state = State::waiting;
    DWORD exit_code = 0;
    bool leaving = false;
    int starts = 0;
    bool ui_limits = true;

    Json status;
    ULONGLONG started = 0, updated = 0;

    std::size_t peak_ram = 0, peak_commit = 0;
    double fps_min = 0, fps_max = 0, fps_sum = 0;
    int fps_count = 0;

    void Start(const Launch& l);
    void Kill();
    bool ended();
    void ReadStatus();
    void Measure();
    bool Owns(DWORD pid) const;
    DWORD pid() const { return pid_; }
    bool running() const { return state == State::running; }

    Json Send(const std::string& command, double timeout_s, const std::function<bool()>& idle);

    std::vector<std::string> LastLog(std::size_t lines) const;
    std::vector<std::string> LogErrors(std::size_t most) const;
    std::vector<fs::path> Dumps() const;

private:
    Handle job_, process_;
    DWORD pid_ = 0;
    std::int64_t status_time_ = 0;
};
const char* StateName(Game::State s);

}
