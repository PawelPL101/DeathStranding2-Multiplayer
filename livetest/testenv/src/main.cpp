// Copyright (C) 2026 TrollTaylor and contributors, GPL-3.0. Stranded Together 2.
// Includes code from Stranded Together 2 by TrollTaylor, https://github.com/TrollTaylor/stranded-together-2 (changed for Death Stranding 2: Multiplayer).
#include <algorithm>
#include <stdexcept>

#include "journal.hpp"
#include "run.hpp"

using namespace te;

namespace {

constexpr char kHelp[] =
    "st2-testenv: runs the game hidden, with its own saves, and puts everything back\n\n"
    "  run <scenario>       a file, or a name in testenv/scenarios\n"
    "  check <scenario>     is the scenario right, and could it run now? changes nothing\n"
    "  list                 the runs so far\n"
    "  show <id>            what came out of a run (or: show last)\n"
    "  stop [<id>]          ends the run that is going on, cleanly; with an id only that one\n"
    "  restore              puts the game folder back after a crash or a power cut\n"
    "  prune --keep <n>     deletes all but the newest n runs\n\n"
    "Options: --bin <folder with winhttp.dll> (default: the newest below build/)\n"
    "         --ini <game>=<st2.ini>   this game gets a ready st2.ini, as the launcher wrote it\n"
    "         --any-build              also with a game version the mod was not made for\n"
    "         --game-dir, --game-exe, --documents, --root, --tag   for tests with a fake game\n\n"
    "Exit codes: 0 pass, 1 fail, 2 could not start, 3 stopped, 4 something was not put back or the user's saves changed\n";

HANDLE g_stop, g_done;
volatile bool g_hurry;

BOOL WINAPI OnConsole(DWORD what) {
    if (what != CTRL_C_EVENT && what != CTRL_BREAK_EVENT) g_hurry = true;
    SetEvent(g_stop);
    if (g_hurry) WaitForSingleObject(g_done, 10000);
    return TRUE;
}

struct Args {
    std::string command, target;
    std::vector<std::pair<std::string, fs::path>> inis;
    fs::path bin;
    int keep = -1;
    Places places;
};

Args Read(int argc, wchar_t** argv) {
    Args a;
    for (int i = 1; i < argc; ++i) {
        const std::wstring k = argv[i];
        const auto value = [&]() -> std::wstring {
            if (++i >= argc) throw std::runtime_error("a value is missing after " + Utf8(k));
            return argv[i];
        };
        if (k == L"--bin") a.bin = fs::absolute(value());
        else if (k == L"--game-dir") a.places.game_dir = fs::absolute(value());
        else if (k == L"--game-exe") a.places.exe = value();
        else if (k == L"--documents") a.places.documents = fs::absolute(value());
        else if (k == L"--root") a.places.root = fs::absolute(value());
        else if (k == L"--tag") a.places.tag = Utf8(value());
        else if (k == L"--any-build") a.places.any_build = true;
        else if (k == L"--keep") {
            const std::wstring v = value();
            if (v.empty() || v.size() > 6 || v.find_first_not_of(L"0123456789") != v.npos) throw std::runtime_error("--keep needs a number, not \"" + Utf8(v) + "\"");
            a.keep = _wtoi(v.c_str());
        }
        else if (k == L"--ini") {
            const std::wstring v = value();
            const auto eq = v.find(L'=');
            if (eq == v.npos) throw std::runtime_error("--ini <game>=<file> was expected");
            a.inis.emplace_back(Utf8(v.substr(0, eq)), fs::absolute(v.substr(eq + 1)));
        } else if (k.starts_with(L"--")) throw std::runtime_error("unknown option " + Utf8(k));
        else if (a.command.empty()) a.command = Utf8(k);
        else if (a.target.empty()) a.target = Utf8(k);
        else throw std::runtime_error("too much: " + Utf8(k));
    }
    if (a.places.real() && (!a.places.tag.empty() || !a.places.documents.empty()))
        throw std::runtime_error("--tag and --documents are for a fake game (--game-exe): with the real one they would switch off what protects the user's saves");
    if (a.places.root.empty()) {
        wchar_t me[MAX_PATH * 4];
        GetModuleFileNameW(nullptr, me, MAX_PATH * 4);
        for (fs::path d = fs::path(me).parent_path(); a.places.root.empty(); d = d.parent_path()) {
            if (fs::exists(d / "testenv/scenarios")) a.places.root = d;
            else if (d == d.parent_path()) throw std::runtime_error("the repository was not found above this program: name it with --root");
        }
    }
    return a;
}

Scenario LoadScenario(const Args& a) {
    fs::path f = Wide(a.target);
    if (a.target.empty()) throw std::runtime_error("which scenario?");
    if (!fs::is_regular_file(f)) f = a.places.root / "testenv/scenarios" / f.replace_extension(L".json");
    Scenario s = Scenario::Load(fs::absolute(f));
    for (const auto& [game, ini] : a.inis) {
        const auto g = std::find_if(s.games.begin(), s.games.end(), [&](const GameDef& d) { return d.name == game; });
        if (g == s.games.end()) throw std::runtime_error("the scenario has no game \"" + game + "\"");
        g->ini = ini;
    }
    return s;
}

std::vector<fs::path> RunFolders(const Places& p) {
    std::vector<fs::path> out;
    std::error_code ec;
    for (const auto& e : fs::directory_iterator(p.runs(), ec)) if (fs::exists(e.path() / "run.json")) out.push_back(e.path());
    std::sort(out.begin(), out.end());
    return out;
}

Json ReadJson(const fs::path& f) {
    try { return Json::parse(ReadText(f).value_or("null")); } catch (const std::exception&) { return {}; }
}

void ListRuns(const Places& p) {
    for (const fs::path& d : RunFolders(p)) {
        const Json r = ReadJson(d / "result.json");
        std::printf("%-8s %6s s  %s  %s\n", r ? r["verdict"].s.c_str() : "no end", r ? r["duration_s"].text().c_str() : "-", Utf8(d.filename()).c_str(), r["reason"].s.c_str());
    }
}

int ShowRun(const Places& p, const std::string& id) {
    const auto all = RunFolders(p);
    const auto it = id == "last" && !all.empty() ? all.end() - 1 : std::find_if(all.begin(), all.end(), [&](const fs::path& d) { return Utf8(d.filename()) == id; });
    if (it == all.end()) throw std::runtime_error("there is no run " + id);
    const Json r = ReadJson(*it / "result.json");
    std::printf("%s\n%s\n", Utf8(*it).c_str(), r ? (r["verdict"].s + ": " + r["reason"].s).c_str() : "no result: still running, or its supervisor was killed");
    for (const std::string& l : Lines(ReadText(*it / "steps.jsonl").value_or(""))) {
        Json s;
        try { s = Json::parse(l); } catch (const std::exception&) { continue; }
        std::printf("  %s %6s s  %s [%s] %s\n", s["ok"].b ? "ok    " : "FAILED", s["took_s"].text().c_str(), s["step"].s.c_str(), s["game"].s.c_str(), s["note"].s.c_str());
    }
    if (r) std::printf("%s\n%s\n", r["games"].dump(1).c_str(), r["safety"].dump(1).c_str());
    return 0;
}

int Command(const Args& a) {
    const Places& p = a.places;
    if (a.command == "list") return ListRuns(p), 0;
    if (a.command == "show") return ShowRun(p, a.target);
    if (a.command == "check") {
        const Scenario s = LoadScenario(a);
        const std::string why = WhyNot(p, s);
        std::printf("%s: %zu game(s), %zu steps. %s\n", s.name.c_str(), s.games.size(), s.steps.size(), why.empty() ? "It can run now." : ("It cannot run now: " + why).c_str());
        std::printf("Game: %s\nMod: %s\n%zu files and settings of the user's are compared before and after a run\n", Utf8(p.game_dir / p.exe).c_str(), Utf8(p.dll).c_str(), TakeSnapshot(p).size());
        return why.empty() ? 0 : kRefused;
    }

    const std::wstring stop_name = p.object(L"stop");
    if (a.command == "stop") {
        const Handle stop = OpenEventW(EVENT_MODIFY_STATE, FALSE, stop_name.c_str());
        if (!stop) return std::printf("nothing is running\n"), 0;
        std::string id = "a run that is just starting";
        if (const auto all = RunFolders(p); !all.empty() && !fs::exists(all.back() / "result.json")) id = Utf8(all.back().filename());
        if (!a.target.empty() && a.target != id) return std::printf("not stopped: the run going on is %s\n", id.c_str()), kRefused;
        const Handle run = OpenMutexW(SYNCHRONIZE, FALSE, p.object(L"run").c_str());
        SetEvent(stop);
        const DWORD r = run ? WaitForSingleObject(run, 90000) : WAIT_OBJECT_0;
        if (r == WAIT_TIMEOUT) return std::printf("%s was asked to stop, but it still runs\n", id.c_str()), 1;
        if (run) ReleaseMutex(run);
        return std::printf("stopped %s\n", id.c_str()), 0;
    }

    const Handle mutex = CreateMutexW(nullptr, FALSE, p.object(L"run").c_str());
    const DWORD got = mutex ? WaitForSingleObject(mutex, 0) : WAIT_FAILED;
    if (got != WAIT_OBJECT_0 && got != WAIT_ABANDONED) return std::printf("another run is going on (st2-testenv list, st2-testenv stop)\n"), kRefused;
    int code = 0;
    if (a.command == "run") {
        const Scenario s = LoadScenario(a);
        g_stop = CreateEventW(nullptr, TRUE, FALSE, stop_name.c_str());
        g_done = CreateEventW(nullptr, TRUE, FALSE, nullptr);
        SetConsoleCtrlHandler(OnConsole, TRUE);
        SetThreadExecutionState(ES_CONTINUOUS | ES_SYSTEM_REQUIRED);
        code = Run(p, s, g_stop, g_hurry);
        SetEvent(g_done);
    } else if (a.command == "restore") {
        if (!FindProcesses(p.exe).empty()) return std::printf("%s is running: close it first\n", Utf8(p.exe).c_str()), kRefused;
        const Restored r = Journal(p.local()).Restore();
        std::printf("%s\n", r.note.empty() ? "nothing to put back" : r.note.c_str());
        code = r.ok ? 0 : kNotPutBack;
    } else if (a.command == "prune") {
        if (a.keep < 0) throw std::runtime_error("prune --keep <n>");
        const auto all = RunFolders(p);
        for (std::size_t i = 0; i + static_cast<std::size_t>(a.keep) < all.size(); ++i) {
            std::error_code ec;
            fs::remove_all(all[i], ec);
            std::printf("%s %s\n", ec ? "could not delete" : "deleted", Utf8(all[i].filename()).c_str());
        }
    } else throw std::runtime_error("unknown command " + a.command);
    ReleaseMutex(mutex);
    return code;
}

}

int wmain(int argc, wchar_t** argv) {
    try {
        Args a = Read(argc, argv);
        if (a.command.empty() || a.command == "help") return std::printf("%s", kHelp), 0;
        a.places.FillIn(a.bin);
        return Command(a);
    } catch (const std::exception& e) {
        std::printf("%s\n", e.what());
        return kRefused;
    }
}
