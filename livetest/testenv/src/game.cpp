// Copyright (C) 2026 TrollTaylor and contributors, GPL-3.0. Stranded Together 2.
// Includes code from Stranded Together 2 by TrollTaylor, https://github.com/TrollTaylor/stranded-together-2 (changed for Death Stranding 2: Multiplayer).
#include "game.hpp"

#include <psapi.h>

#include <algorithm>
#include <stdexcept>

namespace te {

const char* StateName(Game::State s) {
    static const char* names[] = {"waiting", "running", "quit", "killed", "crashed", "hung"};
    return names[static_cast<int>(s)];
}

Desktop::Desktop(const std::string& name) : name_(Wide(name)), h_(CreateDesktopW(name_.c_str(), nullptr, nullptr, 0, GENERIC_ALL, nullptr)) {
    if (!h_) throw std::runtime_error("cannot make the hidden desktop: " + ErrorText());
}

namespace {

std::wstring Environment(const std::map<std::wstring, std::wstring>& extra) {
    struct Less { bool operator()(const std::wstring& a, const std::wstring& b) const { return _wcsicmp(a.c_str(), b.c_str()) < 0; } };
    std::map<std::wstring, std::wstring, Less> vars;
    wchar_t* env = GetEnvironmentStringsW();
    for (const wchar_t* p = env; *p; p += wcslen(p) + 1) {
        const std::wstring v = p;
        const auto eq = v.find(L'=', 1);
        if (eq != v.npos && _wcsnicmp(p, L"ST2_", 4) != 0) vars[v.substr(0, eq)] = v.substr(eq + 1);
    }
    FreeEnvironmentStringsW(env);
    for (const auto& [k, v] : extra) vars[k] = v;
    std::wstring block;
    for (const auto& [k, v] : vars) block += k + L"=" + v + L'\0';
    return block + L'\0';
}

void SetJobLimits(HANDLE job, int leave_cpus, bool ui) {
    JOBOBJECT_EXTENDED_LIMIT_INFORMATION lim{};
    auto& b = lim.BasicLimitInformation;
    b.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE | JOB_OBJECT_LIMIT_DIE_ON_UNHANDLED_EXCEPTION | JOB_OBJECT_LIMIT_PRIORITY_CLASS;
    b.PriorityClass = BELOW_NORMAL_PRIORITY_CLASS;
    DWORD_PTR mine = 0, all = 0;
    GetProcessAffinityMask(GetCurrentProcess(), &mine, &all);
    for (int i = 63, left = leave_cpus; i > 0 && left > 0; --i)
        if (all & (DWORD_PTR{1} << i) && all != (DWORD_PTR{1} << i)) all &= ~(DWORD_PTR{1} << i), --left;
    if (leave_cpus > 0 && all) b.LimitFlags |= JOB_OBJECT_LIMIT_AFFINITY, b.Affinity = all;
    if (!SetInformationJobObject(job, JobObjectExtendedLimitInformation, &lim, sizeof(lim))) throw std::runtime_error("cannot set up the job: " + ErrorText());
    JOBOBJECT_BASIC_UI_RESTRICTIONS r{};
    if (ui) r.UIRestrictionsClass = JOB_OBJECT_UILIMIT_DESKTOP | JOB_OBJECT_UILIMIT_DISPLAYSETTINGS | JOB_OBJECT_UILIMIT_SYSTEMPARAMETERS |
                                    JOB_OBJECT_UILIMIT_EXITWINDOWS | JOB_OBJECT_UILIMIT_READCLIPBOARD | JOB_OBJECT_UILIMIT_WRITECLIPBOARD;
    SetInformationJobObject(job, JobObjectBasicUIRestrictions, &r, sizeof(r));
}

}

void Game::Start(const Launch& l) {
    std::error_code ec;
    fs::remove(dir / "status.json", ec);
    if (starts > 0) fs::copy_file(dir / "st2.log", dir / ("st2.start" + std::to_string(starts) + ".log"), fs::copy_options::overwrite_existing, ec);
    status = Json();
    status_time_ = 0;
    updated = 0;
    leaving = false;

    std::wstring desktop = l.desktop, env = Environment(l.env);
    const std::wstring command = L"\"" + l.exe.native() + L"\"" + (l.args.empty() ? L"" : L" " + l.args);
    PROCESS_INFORMATION pi{};
    for (const bool ui : {true, false}) {
        job_ = Handle(CreateJobObjectW(nullptr, nullptr));
        SetJobLimits(job_, l.leave_cpus, ui);
        SIZE_T size = 0;
        InitializeProcThreadAttributeList(nullptr, 1, 0, &size);
        std::vector<char> buffer(size);
        STARTUPINFOEXW si{};
        si.StartupInfo.cb = sizeof(si);
        si.StartupInfo.lpDesktop = desktop.data();
        si.StartupInfo.dwFlags = STARTF_FORCEOFFFEEDBACK;
        si.lpAttributeList = reinterpret_cast<LPPROC_THREAD_ATTRIBUTE_LIST>(buffer.data());
        HANDLE job = job_;
        InitializeProcThreadAttributeList(si.lpAttributeList, 1, 0, &size);
        UpdateProcThreadAttribute(si.lpAttributeList, 0, PROC_THREAD_ATTRIBUTE_JOB_LIST, &job, sizeof(job), nullptr, nullptr);
        std::wstring line = command;
        const BOOL ok = CreateProcessW(l.exe.c_str(), line.data(), nullptr, nullptr, FALSE,
                                       CREATE_SUSPENDED | CREATE_UNICODE_ENVIRONMENT | CREATE_NEW_PROCESS_GROUP | EXTENDED_STARTUPINFO_PRESENT | CREATE_NO_WINDOW,
                                       env.data(), l.exe.parent_path().c_str(), &si.StartupInfo, &pi);
        const DWORD error = GetLastError();
        DeleteProcThreadAttributeList(si.lpAttributeList);
        ui_limits = ui;
        if (ok) break;
        if (!ui) throw std::runtime_error("cannot start " + Utf8(l.exe) + ": " + ErrorText(error));
    }
    process_ = Handle(pi.hProcess);
    pid_ = pi.dwProcessId;
    PROCESS_POWER_THROTTLING_STATE t{PROCESS_POWER_THROTTLING_CURRENT_VERSION, PROCESS_POWER_THROTTLING_EXECUTION_SPEED | PROCESS_POWER_THROTTLING_IGNORE_TIMER_RESOLUTION, 0};
    SetProcessInformation(process_, ProcessPowerThrottling, &t, sizeof(t));
    ResumeThread(pi.hThread);
    CloseHandle(pi.hThread);
    ++starts;
    state = State::running;
    started = GetTickCount64();
}

void Game::Kill() {
    if (!job_) return;
    Measure();
    TerminateJobObject(job_, 1);
    for (int i = 0; i < 200; ++i) {
        JOBOBJECT_BASIC_ACCOUNTING_INFORMATION a{};
        if (!QueryInformationJobObject(job_, JobObjectBasicAccountingInformation, &a, sizeof(a), nullptr) || !a.ActiveProcesses) break;
        Sleep(50);
    }
    WaitForSingleObject(process_, 5000);
    job_ = Handle();
    process_ = Handle();
    pid_ = 0;
}

bool Game::ended() {
    if (!process_ || WaitForSingleObject(process_, 0) == WAIT_TIMEOUT) return false;
    GetExitCodeProcess(process_, &exit_code);
    return true;
}

void Game::ReadStatus() {
    const fs::path file = dir / "status.json";
    const std::int64_t t = WriteTime(file);
    if (!t || t == status_time_) return;
    const auto text = ReadText(file);
    if (!text) return;
    try {
        status = Json::parse(*text);
    } catch (const std::exception&) {
        return;
    }
    status_time_ = t;
    updated = GetTickCount64();
    const Json &g = status["game_state"], &fps = g["fps"];
    if (g["phase"].s == "world" && fps.n > 0) {
        fps_min = fps_count ? std::min(fps_min, fps.n) : fps.n;
        fps_max = std::max(fps_max, fps.n);
        fps_sum += fps.n;
        ++fps_count;
    }
}

void Game::Measure() {
    PROCESS_MEMORY_COUNTERS m{};
    Handle other;
    if (const DWORD pid = static_cast<DWORD>(status["pid"].n); pid && pid != pid_ && Owns(pid)) other = Handle(OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid));
    if (!process_ || !GetProcessMemoryInfo(other ? other : process_, &m, sizeof(m))) return;
    peak_ram = std::max(peak_ram, m.PeakWorkingSetSize);
    peak_commit = std::max(peak_commit, m.PeakPagefileUsage);
}

bool Game::Owns(DWORD pid) const {
    if (!job_) return false;
    const Handle p = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
    BOOL in = FALSE;
    return p && IsProcessInJob(p, job_, &in) && in;
}

Json Game::Send(const std::string& command, double timeout_s, const std::function<bool()>& idle) {
    const std::wstring path = L"\\\\.\\pipe\\" + Wide(pipe);
    const ULONGLONG end = GetTickCount64() + static_cast<ULONGLONG>(timeout_s * 1000);
    const auto wait = [&](const char* what) {
        if (!idle()) throw std::runtime_error("the run is ending");
        if (GetTickCount64() > end) throw std::runtime_error(what);
    };
    Handle h;
    for (;;) {
        h = Handle(CreateFileW(path.c_str(), GENERIC_READ | GENERIC_WRITE, 0, nullptr, OPEN_EXISTING, FILE_FLAG_OVERLAPPED | SECURITY_SQOS_PRESENT | SECURITY_ANONYMOUS, nullptr));
        if (h) break;
        wait("no control pipe");
        Sleep(20);
    }
    const Handle event = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    const auto transfer = [&](bool write, char* data, DWORD size) {
        OVERLAPPED o{};
        o.hEvent = event;
        DWORD n = 0;
        if (!(write ? WriteFile(h, data, size, nullptr, &o) : ReadFile(h, data, size, nullptr, &o)) && GetLastError() != ERROR_IO_PENDING)
            throw std::runtime_error("the control pipe broke: " + ErrorText());
        try {
            while (WaitForSingleObject(event, 50) == WAIT_TIMEOUT) wait("no answer");
        } catch (...) {
            CancelIoEx(h, &o);
            GetOverlappedResult(h, &o, &n, TRUE);
            throw;
        }
        if (!GetOverlappedResult(h, &o, &n, FALSE)) throw std::runtime_error("the control pipe broke: " + ErrorText());
        return n;
    };
    std::string line = command + "\n", answer;
    transfer(true, line.data(), static_cast<DWORD>(line.size()));
    char buffer[4096];
    while (answer.find('\n') == answer.npos) answer.append(buffer, transfer(false, buffer, sizeof(buffer)));
    return Json::parse(answer.substr(0, answer.find('\n')));
}

std::vector<std::string> Game::LastLog(std::size_t lines) const {
    std::vector<std::string> l = Lines(ReadText(dir / "st2.log", 64 * 1024).value_or(""));
    if (l.size() > lines) l.erase(l.begin(), l.end() - static_cast<std::ptrdiff_t>(lines));
    return l;
}

std::vector<std::string> Game::LogErrors(std::size_t most) const {
    std::vector<std::string> out;
    for (int i = 1; i <= std::max(starts, 1); ++i) {
        const fs::path file = dir / (i < starts ? "st2.start" + std::to_string(i) + ".log" : "st2.log");
        for (const std::string& l : Lines(ReadText(file, 16 * 1024 * 1024).value_or(""))) {
            const std::string low = Lower(l);
            const bool is = low.find("[error") != low.npos || low.find("error:") != low.npos || l.find(" ERROR ") != l.npos;
            if (is && out.size() < most) out.push_back(l);
        }
    }
    return out;
}

std::vector<fs::path> Game::Dumps() const {
    std::vector<fs::path> out;
    std::error_code ec;
    for (fs::recursive_directory_iterator it(dir, ec), end; !ec && it != end; it.increment(ec))
        if (const std::string e = Lower(Utf8(it->path().extension())); e == ".dmp" || e == ".mdmp") out.push_back(it->path());
    return out;
}

}
