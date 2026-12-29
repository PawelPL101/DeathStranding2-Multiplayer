// Copyright (C) 2026 TrollTaylor and contributors, GPL-3.0. Stranded Together 2.
// Includes code from Stranded Together 2 by TrollTaylor, https://github.com/TrollTaylor/stranded-together-2 (changed for Death Stranding 2: Multiplayer).
#include "run.hpp"

#include <dbghelp.h>

#include <algorithm>
#include <cmath>
#include <fstream>
#include <memory>
#include <set>
#include <stdexcept>

#include "game.hpp"
#include "journal.hpp"

namespace te {
namespace {

std::string Hex(DWORD v) {
    char b[16];
    std::snprintf(b, sizeof(b), "0x%08lX", v);
    return b;
}
double Round1(double v) { return std::round(v * 10) / 10; }
Json List(const std::vector<std::string>& v) {
    Json j = Json::Array();
    for (const auto& s : v) j.push(s);
    return j;
}

class Runner {
public:
    Runner(const Places& p, const Scenario& s, HANDLE stop, const bool volatile& hurry) : p_(p), s_(s), stop_(stop), hurry_(hurry), journal_(p.local()) {}

    int Go() {
        started_ = NowMs();
        id_ = Stamp() + "-" + s_.name;
        for (int i = 2; fs::exists(p_.runs() / id_); ++i) id_ = Stamp() + "-" + s_.name + "-" + std::to_string(i);
        dir_ = p_.runs() / id_;
        fs::create_directories(dir_ / "shots");
        SayTo(dir_ / "supervisor.log");
        Say("run %s: %s", id_.c_str(), Utf8(dir_).c_str());
        WriteAsked();
        try {
            if (journal_.open() && FindProcesses(p_.exe).empty()) {
                const Restored r = journal_.Restore();
                Say("an earlier run did not end cleanly: %s", r.note.c_str());
                if (!r.ok) throw std::runtime_error("an earlier run could not be put back: " + r.note);
            }
            if (const std::string why = WhyNot(p_, s_); !why.empty()) End("refused", why);
            else Play();
        } catch (const std::exception& e) {
            End("fail", e.what());
        }
        return Finish();
    }

private:
    const Places& p_;
    const Scenario& s_;
    HANDLE stop_;
    const bool volatile& hurry_;
    Journal journal_;
    std::string id_, verdict_, reason_;
    fs::path dir_;
    std::int64_t started_ = 0;
    std::unique_ptr<Desktop> desktop_;
    std::vector<std::unique_ptr<Game>> games_;
    Json steps_ = Json::Array();
    Snapshot before_, quick_;
    bool snapshot_ = false, foreign_ = false, emergency_ = false;
    ULONGLONG deadline_ = 0, next_check_ = 0, acted_ = 0;

    void End(const std::string& verdict, const std::string& reason) {
        if (!verdict_.empty()) return;
        verdict_ = verdict;
        reason_ = reason;
        Say("%s: %s", verdict.c_str(), reason.c_str());
    }

    void WriteAsked() {
        Json j = Json::Object(), games = Json::Array(), steps = Json::Array();
        for (const auto& g : s_.games) games.push(g.name);
        for (const auto& st : s_.steps) steps.push(st.text);
        j.set("id", id_).set("scenario", s_.name).set("text", s_.text).set("started", started_).set("pid", GetCurrentProcessId()).set("games", games)
            .set("players", s_.games.size()).set("steps_total", s_.steps.size()).set("steps", steps).set("timeout", s_.timeout)
            .set("game_exe", Utf8(p_.game_dir / p_.exe)).set("winhttp.dll", Utf8(p_.dll)).set("winhttp.dll_sha256", FileHash(p_.dll));
        WriteAtomic(dir_ / "run.json", j.dump(1));
    }

    void PrepareGame(std::size_t i, const IniFacts& facts, const std::string& steam_id) {
        const GameDef& def = s_.games[i];
        auto g = std::make_unique<Game>();
        g->name = def.name;
        g->dir = dir_ / def.name;
        g->pipe = facts.pipes + def.name;
        const fs::path user = g->dir / "sandbox/Documents" / kGameFolder / steam_id;
        fs::create_directories(user);
        fs::create_directories(g->dir / "sandbox/AppData");
        if (!def.save.empty()) fs::copy(p_.root / "testenv-saves" / def.save, user, fs::copy_options::recursive);
        if (s_.user_settings)
            for (const char* f : {"game_settings.cfg", "bindings.cfg"})
                if (const auto text = ReadText(p_.saves() / steam_id / f)) WriteFlushed(user / f, *text);
        WriteFlushed(user / "game_settings.cfg", ForceGameSettings(ReadText(user / "game_settings.cfg").value_or("")));
        std::string ignored;
        const std::string ini = BuildIni(s_, i, facts, &ignored);
        WriteFlushed(g->dir / "st2.ini", ini);
        if (!ignored.empty()) Say("%s has a ready st2.ini, so these values are not used: %s", def.name.c_str(), ignored.c_str());
        if (IniGet(ini, "game", "offline") != "1") Say("note: %s runs with offline=%s", def.name.c_str(), IniGet(ini, "game", "offline").c_str());
        games_.push_back(std::move(g));
    }

    void StartGame(Game& g) {
        const auto& def = *std::find_if(s_.games.begin(), s_.games.end(), [&](const GameDef& d) { return d.name == g.name; });
        Launch l;
        l.exe = p_.game_dir / p_.exe;
        l.args = L"-nolauncher -noStreamline" + (def.args.empty() ? L"" : L" " + Wide(def.args));
        l.env = {{L"ST2_DIR", g.dir.native()}, {L"SteamAppId", L"3280350"}, {L"SteamGameId", L"3280350"}};
        l.desktop = desktop_->path();
        l.leave_cpus = s_.leave_cpus;
        if (def.launcher) {
            wchar_t own[32768];
            GetModuleFileNameW(nullptr, own, 32768);
            l.args = L"\"" + (dir_ / "bin").native() + L"\" \"" + g.dir.native() + L"\" \"" + l.exe.native() + L"\" \"" + p_.documents.native() + L"\"";
            l.exe = fs::path(own).parent_path() / "st2-launch.exe";
            l.env.clear();
        }
        g.Start(l);
        Say("%s started, process %lu%s", g.name.c_str(), g.pid(), g.ui_limits ? "" : " (Windows allowed no limits on clipboard and display settings)");
    }

    void Play() {
        before_ = TakeSnapshot(p_);
        quick_ = QuickSnapshot(p_);
        snapshot_ = true;
        BackupSaves(p_, before_);
        fs::create_directories(dir_ / "bin");
        fs::copy_file(p_.dll, dir_ / "bin/winhttp.dll");
        const std::string own = "st2-" + std::to_string(GetCurrentProcessId()) + "-";
        const IniFacts facts{own, RandomText(20), dir_ / "shots"};
        const std::string steam_id = SteamId(p_);
        for (std::size_t i = 0; i < s_.games.size(); ++i) PrepareGame(i, facts, steam_id);
        desktop_ = std::make_unique<Desktop>(own + "desktop");
        journal_.Install(p_.dll, p_.game_dir, id_);
        deadline_ = GetTickCount64() + static_cast<ULONGLONG>(s_.timeout * 1000);

        bool first = true;
        for (std::size_t i = 0; i < games_.size(); ++i) {
            if (!s_.games[i].autostart) continue;
            if (!first && !Wait(s_.stagger)) return;
            first = false;
            StartGame(*games_[i]);
        }
        for (std::size_t i = 0; i < s_.steps.size(); ++i) {
            const Step& st = s_.steps[i];
            const ULONGLONG t0 = GetTickCount64();
            std::string note, names;
            bool ok = false;
            try {
                std::vector<Game*> on = Targets(st);
                for (const Game* g : on) names += (names.empty() ? "" : ",") + g->name;
                ok = Do(st, on, note);
            } catch (const std::exception& e) {
                note = e.what();
                Wait(2);
            }
            if (!ok && !verdict_.empty()) note = reason_ + (note.empty() ? "" : " (" + note + ")");
            WriteStep(i + 1, st.text, names, ok, note, static_cast<double>(GetTickCount64() - t0) / 1000);
            if (!ok) return End("fail", "step " + std::to_string(i + 1) + " (" + st.text + "): " + note);
            if (!Tick()) return;
        }
        End("pass", "all " + std::to_string(s_.steps.size()) + " steps");
    }

    void WriteStep(std::size_t n, const std::string& text, const std::string& game, bool ok, const std::string& note, double took) {
        Json j = Json::Object();
        j.set("t", NowMs()).set("n", n).set("step", text).set("game", game).set("ok", ok).set("note", note).set("took_s", Round1(took));
        std::ofstream(dir_ / "steps.jsonl", std::ios::app | std::ios::binary) << j.dump() << "\n";
        steps_.push(j);
        Say("%zu/%zu %s %s%s%s%s (%.1f s)", n, s_.steps.size(), ok ? "ok" : "FAILED", text.c_str(), game.empty() ? "" : (" [" + game + "]").c_str(), note.empty() ? "" : ": ", note.c_str(), took);
    }

    bool Tick() {
        if (!verdict_.empty()) return false;
        const ULONGLONG now = GetTickCount64();
        if (WaitForSingleObject(stop_, 0) == WAIT_OBJECT_0) return End("stopped", "asked to stop"), false;
        if (now > deadline_) return End("fail", "the scenario took longer than " + Json(s_.timeout).text() + " s"), false;
        for (const auto& g : games_) {
            if (!g->running()) continue;
            g->ReadStatus();
            if (g->ended()) {
                Ended(*g);
                if (g->state == Game::State::crashed) return End("fail", g->name + How(*g)), false;
                continue;
            }
            const double quiet = static_cast<double>(now - std::min(now, g->updated ? g->updated : g->started)) / 1000;
            if (!g->leaving && quiet > (g->updated ? s_.hang : s_.start_timeout)) {
                g->state = Game::State::hung;
                SaveHungDump(*g);
                return End("fail", g->name + (g->updated ? " hangs: no new status.json for " : " never wrote a status.json in ") + std::to_string(static_cast<int>(quiet)) + " s"), false;
            }
        }
        if (now >= next_check_) {
            next_check_ = now + 1000;
            for (const auto& g : games_) if (g->running()) g->Measure();
            Safety();
        }
        return verdict_.empty();
    }

    static bool IsCrash(DWORD code) { return code >= 0x80000000; }
    static std::string How(const Game& g) {
        return IsCrash(g.exit_code) ? " crashed (" + Hex(g.exit_code) + ")" : " ended by itself (exit code " + std::to_string(g.exit_code) + ")";
    }
    void Ended(Game& g) {
        g.state = g.leaving && !IsCrash(g.exit_code) ? Game::State::quit : Game::State::crashed;
        Say("%s%s", g.name.c_str(), g.state == Game::State::quit ? " has quit" : How(g).c_str());
        g.Kill();
    }

    void SaveHungDump(const Game& g) {
        const HMODULE lib = LoadLibraryExW(L"dbghelp.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
        const auto write = reinterpret_cast<decltype(&MiniDumpWriteDump)>(lib ? GetProcAddress(lib, "MiniDumpWriteDump") : nullptr);
        const Handle process = OpenProcess(PROCESS_QUERY_INFORMATION | PROCESS_VM_READ | PROCESS_DUP_HANDLE, FALSE, g.pid());
        fs::create_directories(g.dir / "crash");
        const Handle file = CreateFileW((g.dir / "crash/hung.dmp").c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, 0, nullptr);
        if (!write || !process || !file || !write(process, g.pid(), file, MiniDumpWithThreadInfo, nullptr, nullptr, nullptr)) Say("no dump of the hung game: %s", ErrorText().c_str());
    }

    void Safety() {
        const auto stop = [&](const std::string& why) {
            emergency_ = true;
            if (verdict_ == "pass") verdict_.clear();
            if (!verdict_.empty()) Say("%s", why.c_str());
            End("fail", why);
        };
        const auto ours = [&](DWORD pid) { return std::any_of(games_.begin(), games_.end(), [&](const auto& g) { return g->Owns(pid); }); };
        if (const auto c = Changes(quick_, QuickSnapshot(p_)); !c.empty()) return stop("YOUR REAL SAVES were touched, all games are ended: " + c[0]);
        std::set<DWORD> pids;
        EnumWindows([](HWND w, LPARAM out) -> BOOL {
            DWORD pid = 0;
            GetWindowThreadProcessId(w, &pid);
            reinterpret_cast<std::set<DWORD>*>(out)->insert(pid);
            return TRUE;
        }, reinterpret_cast<LPARAM>(&pids));
        for (const DWORD pid : pids) if (ours(pid)) {
            struct Seek { DWORD pid; std::string found; } seek{pid, {}};
            EnumWindows([](HWND w, LPARAM out) -> BOOL {
                auto& s = *reinterpret_cast<Seek*>(out);
                DWORD of = 0;
                GetWindowThreadProcessId(w, &of);
                if (of != s.pid) return TRUE;
                char cls[128]{}, title[128]{};
                GetClassNameA(w, cls, sizeof cls);
                GetWindowTextA(w, title, sizeof title);
                s.found += std::string(s.found.empty() ? "" : ", ") + cls + " \"" + title + "\"" + (IsWindowVisible(w) ? " (visible)" : " (not visible)");
                return TRUE;
            }, reinterpret_cast<LPARAM>(&seek));
            Say("process %lu: %s", pid, seek.found.empty() ? "the window is gone again" : seek.found.c_str());
            return stop("a game opened a window on your desktop, all games are ended");
        }
        const auto all = FindProcesses(p_.exe);
        const bool foreign = std::any_of(all.begin(), all.end(), [&](DWORD pid) { return !ours(pid); });
        if (foreign && foreign_) return stop("a " + Utf8(p_.exe) + " that is not ours was started (by you or by Steam)");
        foreign_ = foreign;
    }

    bool Wait(double seconds) {
        const ULONGLONG end = GetTickCount64() + static_cast<ULONGLONG>(seconds * 1000);
        while (GetTickCount64() < end) {
            if (!Tick()) return false;
            Sleep(20);
        }
        return Tick();
    }

    template <class F> bool Until(double seconds, F&& f) {
        const ULONGLONG end = GetTickCount64() + static_cast<ULONGLONG>(seconds * 1000);
        for (;;) {
            if (!Tick()) return false;
            if (f()) return true;
            if (GetTickCount64() > end) return false;
            Sleep(20);
        }
    }

    Game& Find(const std::string& name) {
        return **std::find_if(games_.begin(), games_.end(), [&](const auto& g) { return g->name == name; });
    }

    std::vector<Game*> Targets(const Step& st) {
        std::vector<Game*> out;
        for (const auto& [name, path] : st.values) out.push_back(&Find(name));
        for (const auto& name : st.games) out.push_back(&Find(name));
        if (out.empty() && st.kind != Step::Kind::sleep)
            for (const auto& g : games_) if (g->running() != (st.kind == Step::Kind::start)) out.push_back(g.get());
        if (st.kind == Step::Kind::sleep) return out;
        if (out.empty()) throw std::runtime_error("no game to do this with");
        for (const Game* g : out)
            if (g->running() == (st.kind == Step::Kind::start)) throw std::runtime_error(g->name + (g->running() ? " is running already" : " is not running"));
        return out;
    }

    void Asked() {
        const fs::path file = dir_ / "next-step.json";
        std::error_code e;
        if (!fs::exists(file, e)) return;
        const ULONGLONG t0 = GetTickCount64();
        std::string note, names, text = "asked for";
        bool ok = false;
        try {
            const Step st = s_.ParseStep(ReadText(file).value_or(""));
            text = st.text;
            const std::vector<Game*> on = Targets(st);
            for (const Game* g : on) names += (names.empty() ? "" : ",") + g->name;
            ok = Do(st, on, note);
        } catch (const std::exception& x) {
            note = x.what();
        }
        WriteStep(steps_.a.size() + 1, text, names, ok, note, static_cast<double>(GetTickCount64() - t0) / 1000);
        fs::remove(file, e);
    }

    void Acted() {
        for (const auto& g : games_) if (g->running()) g->ReadStatus();
        acted_ = GetTickCount64();
    }
    bool Fresh(const Game& g) const { return g.updated > acted_; }

    bool Do(const Step& st, const std::vector<Game*>& on, std::string& note) {
        using K = Step::Kind;
        switch (st.kind) {
        case K::sleep: {
            const ULONGLONG end = GetTickCount64() + static_cast<ULONGLONG>(st.seconds * 1000);
            while (GetTickCount64() < end) {
                if (!Tick()) return false;
                Asked();
                Sleep(20);
            }
            return Tick();
        }
        case K::wait:
        case K::check: {
            const bool wait = st.kind == K::wait;
            if (!wait) Acted();
            bool all = false;
            Until(st.seconds, [&] {
                note.clear();
                bool fresh = true;
                for (const Game* g : on) {
                    if (!Fresh(*g)) { fresh = false; note = g->name + ": no new status.json"; continue; }
                    for (const Condition& c : st.conditions)
                        if (std::string seen; !c.Test(g->status, &seen)) note += (note.empty() ? "" : "; ") + g->name + ": " + c.path + " is " + seen;
                }
                all = fresh && note.empty();
                return all || (!wait && fresh);
            });
            return all;
        }
        case K::same: {
            return Until(st.seconds, [&] {
                std::vector<std::string> shown;
                std::vector<Json> values;
                for (std::size_t i = 0; i < on.size(); ++i) {
                    const auto v = Resolve(on[i]->status, st.values.empty() ? st.argument : st.values[i].second);
                    values.push_back(v.size() == 1 && Fresh(*on[i]) ? v[0] : Json());
                    shown.push_back(on[i]->name + " " + (values.back() ? values.back().text() : "nothing"));
                }
                note.clear();
                for (const auto& t : shown) note += (note.empty() ? "" : ", ") + t;
                return std::all_of(values.begin(), values.end(), [&](const Json& v) { return Near(values[0], v, st.tolerance); });
            });
        }
        case K::send:
            for (Game* g : on) {
                g->leaving = g->leaving || st.argument == "quit";
                const Json answer = g->Send(st.argument, st.seconds, [&] { return Tick(); });
                note += (note.empty() ? "" : "; ") + (on.size() > 1 ? g->name + ": " : "") + answer.dump();
                for (const Condition& c : st.conditions)
                    if (!c.Test(answer)) return note += " (" + c.text + " expected)", false;
            }
            return Acted(), true;
        case K::shot:
            for (Game* g : on) {
                if (const std::string why = Shot(*g, st.argument, st.seconds, [&] { return Tick(); }); !why.empty()) return note = g->name + ": " + why, false;
            }
            return true;
        case K::kill:
            for (Game* g : on) g->Kill(), g->state = Game::State::killed;
            return Acted(), true;
        case K::quit:
            for (Game* g : on) {
                g->leaving = true;
                try { g->Send("quit", st.seconds, [&] { return Tick(); }); } catch (const std::exception& e) { note = e.what(); }
            }
            if (!Until(st.seconds, [&] { return std::none_of(on.begin(), on.end(), [](const Game* g) { return g->running(); }); })) return note = "still running" + (note.empty() ? "" : " (" + note + ")"), false;
            note.clear();
            return Acted(), true;
        case K::start:
            for (std::size_t i = 0; i < on.size(); ++i) {
                if (i && !Wait(s_.stagger)) return false;
                StartGame(*on[i]);
            }
            return Acted(), true;
        }
        return false;
    }

    static bool Near(const Json& a, const Json& b, double tolerance) {
        if (!a || a.type != b.type) return false;
        if (a.is(Json::Type::number)) return std::abs(a.n - b.n) <= tolerance;
        if (!a.is(Json::Type::array)) return a.dump() == b.dump();
        if (a.a.size() != b.a.size()) return false;
        for (std::size_t i = 0; i < a.a.size(); ++i) if (!Near(a.a[i], b.a[i], tolerance)) return false;
        return true;
    }

    template <class F> std::string Shot(Game& g, const std::string& name, double seconds, F&& idle) {
        const std::string file = name + "-" + g.name;
        const ULONGLONG end = GetTickCount64() + static_cast<ULONGLONG>(seconds * 1000);
        for (const char* type : {".png", ".jpg"}) DeleteFileW((dir_ / "shots" / (file + type)).c_str());
        const Json answer = g.Send("shot " + file, seconds, idle);
        if (!answer["ok"].b) return "no picture: " + answer.dump();
        do {
            for (const auto& e : fs::directory_iterator(dir_ / "shots"))
                if (e.path().stem() == Wide(file) && e.file_size() > 0) return {};
            Sleep(20);
        } while (idle() && GetTickCount64() < end);
        return "the picture " + file + " did not appear";
    }

    int Finish() {
        const auto patient = [&] {
            if (snapshot_ && GetTickCount64() >= next_check_) next_check_ = GetTickCount64() + 1000, Safety();
            return !hurry_ && !emergency_;
        };
        if (verdict_ == "fail" && patient())
            for (const auto& g : games_)
                if (g->running() && g->updated) try { Shot(*g, "end", 5, patient); } catch (const std::exception&) {}
        for (const auto& g : games_)
            if (g->running() && patient()) {
                g->leaving = true;
                try { g->Send("quit", 5, patient); } catch (const std::exception&) { g->leaving = g->updated > 0; }
            }
        const ULONGLONG end = GetTickCount64() + static_cast<ULONGLONG>(s_.quit_timeout * 1000);
        const auto leaving = [&] { return std::any_of(games_.begin(), games_.end(), [](const auto& g) { return g->running() && g->leaving; }); };
        while (patient() && leaving() && GetTickCount64() < end) {
            for (const auto& g : games_) if (g->running() && g->ended()) Ended(*g);
            Sleep(20);
        }
        for (const auto& g : games_) {
            if (g->running() && g->ended()) Ended(*g);
            if (g->running()) {
                Say("%s did not quit and was ended", g->name.c_str());
                g->state = Game::State::killed;
            }
            if (g->state == Game::State::crashed && verdict_ == "pass") verdict_ = "fail", reason_ = g->name + How(*g) + " while quitting";
            g->Kill();
        }
        desktop_.reset();

        Json safety = Json::Object();
        const Restored back = journal_.Restore();
        if (!back.note.empty()) Say("%s%s", back.ok ? "" : "NOT PUT BACK (try: st2-testenv restore): ", back.note.c_str());
        std::vector<std::string> changed;
        if (snapshot_) changed = Changes(before_, TakeSnapshot(p_));
        for (const auto& c : changed) Say("WARNING: YOUR OWN SAVES OR SETTINGS CHANGED DURING THE RUN: %s", c.c_str());
        if (!changed.empty()) Say("the copy from before the run is in %s", Utf8(p_.local() / "saves-backup").c_str());
        safety.set("put_back", back.ok).set("note", back.note).set("saves_changed", List(changed));
        const bool clean = back.ok && changed.empty();
        if (!clean && verdict_ == "pass") verdict_ = "fail", reason_ = back.ok ? "the user's own saves or settings changed" : back.note;

        Json games = Json::Object();
        for (const auto& g : games_) games.set(g->name, Report(*g));
        const std::int64_t now = NowMs();
        Json r = Json::Object();
        r.set("id", id_).set("scenario", s_.name).set("verdict", verdict_).set("reason", reason_).set("started", started_).set("ended", now)
            .set("duration_s", Round1(static_cast<double>(now - started_) / 1000)).set("steps_total", s_.steps.size()).set("steps", steps_).set("games", games).set("safety", safety);
        WriteAtomic(dir_ / "result.json", r.dump(1));
        Say("%s: %s", verdict_.c_str(), reason_.c_str());
        if (!clean) return kNotPutBack;
        return verdict_ == "pass" ? kPass : verdict_ == "refused" ? kRefused : verdict_ == "stopped" ? kStopped : kFail;
    }

    Json Report(const Game& g) const {
        Json j = Json::Object();
        j.set("state", StateName(g.state)).set("exit_code", g.state == Game::State::quit || g.state == Game::State::crashed ? Json(Hex(g.exit_code)) : Json());
        j.set("starts", g.starts).set("peak_ram_mb", g.peak_ram >> 20).set("peak_commit_mb", g.peak_commit >> 20);
        if (g.fps_count) j.set("fps", Json::Object().set("min", Round1(g.fps_min)).set("max", Round1(g.fps_max)).set("average", Round1(g.fps_sum / g.fps_count)));
        Json dumps = Json::Array();
        for (const auto& d : g.Dumps()) dumps.push(Utf8(d.lexically_relative(dir_).generic_wstring()));
        j.set("crash_dumps", dumps).set("build", g.status["build"]).set("errors", g.status["errors"] ? g.status["errors"] : Json::Array()).set("log_errors", List(g.LogErrors(50)));
        if (verdict_ != "pass") {
            const auto last = g.LastLog(25);
            j.set("last_log", List(last));
            if (g.state == Game::State::crashed || g.state == Game::State::hung) {
                Say("the last lines of %s:", g.name.c_str());
                for (const auto& l : last) Say("  %s", l.c_str());
            }
        }
        return j;
    }
};

}

int Run(const Places& p, const Scenario& s, HANDLE stop, const bool volatile& hurry) { return Runner(p, s, stop, hurry).Go(); }

}
