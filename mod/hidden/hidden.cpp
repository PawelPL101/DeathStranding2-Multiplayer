// Copyright (C) 2026 TrollTaylor and contributors, GPL-3.0. Stranded Together 2.
// Includes code from Stranded Together 2 by TrollTaylor, https://github.com/TrollTaylor/stranded-together-2 (changed for Death Stranding 2: Multiplayer).
#include <algorithm>
#include <condition_variable>
#include <deque>
#include <sstream>
#include <thread>

#include "ear.hpp"
#include "crash.hpp"
#include "feature.hpp"
#include "hidden.h"
#include "hook.hpp"
#include "platform.hpp"
#include "probe.hpp"
#include "shot.hpp"
#include "world.hpp"
#include <winsock2.h>
#include "../src/bad_on_purpose.h"
#include <sddl.h>

namespace st2 {
namespace {
bind::Fn<void(void* app)> MainUpdate{"boot", "MainUpdate"};
bind::Fn<void(void* menu)> TitleShowSelectList{"title", "TitleShowSelectList"};
bind::Fn<void(void* menu)> TitleContinue{"title", "TitleContinue"};
bind::Fn<void(void* splash, u8 step)> SplashStep{"title", "SplashStep"};
bind::Fn<void(void* splash)> SplashSkip{"title", "SplashSkip"};
decltype(MainUpdate)::Ptr o_update;
decltype(TitleShowSelectList)::Ptr o_show;
decltype(SplashStep)::Ptr o_step;
void *g_splash = nullptr, *g_menu = nullptr;
u64 g_shown = 0;
bool g_started = false;
ds2coop::HiddenMod g_mod{};
std::atomic<u64> g_key_until[256];

void OnShow(void* menu) {
    if (!g_menu) Log("title: the menu is there");
    g_menu = menu;
    g_shown = NowMs();
    o_show(menu);
}
void OnStep(void* splash, u8 step) {
    o_step(splash, step);
    g_splash = step >= 4 && step < 9 ? splash : nullptr;
}
bool Loaded() { u8* gm = *game::GameModule; return At<i32>(gm, 0x4CC) == 0 && At<u8>(gm, 0xB88); }
void Title() {
    if (g_world.phase != Phase::title) { g_menu = nullptr; return; }
    if (g_splash && Loaded()) {
        void* s = g_splash;
        g_splash = nullptr;
        Log("title: the logos are skipped");
        At<u8>(s, 0x128) = 1;
        SplashSkip(s);
    }
    if (g_started || g_set.start == "menu" || !g_menu || NowMs() - g_shown < 1500 || !Loaded()) return;
    if (g_set.role != "off" && !(g_mod.choose && g_mod.choose(g_set.role == "host"))) return;
    g_started = true;
    if (g_set.start == "new") {
        Log("title: %s, a new game", g_set.role.c_str());
        reinterpret_cast<void (*)(void*)>(reinterpret_cast<u8*>(GetModuleHandleW(nullptr)) + 0x14DE120)(g_menu);
        return;
    }
    Log("title: %s, continue", g_set.role.c_str());
    TitleContinue(g_menu);
}

double g_fps = 0, g_long = 0, g_longest = 0;
unsigned g_n = 0;
u64 g_from = 0;
std::string Status() {
    std::vector<std::string> bits;
    for (unsigned i = 0; i < 128; ++i) if (g_world.bit(i)) bits.push_back(game::kBitNames[i] ? game::kBitNames[i] : "b" + std::to_string(i));
    Json g;
    g.Str("phase", kPhaseNames[static_cast<int>(g_world.phase)]).Int("area", g_world.area).Raw("pos", Fmt("[%.2f,%.2f,%.2f]", g_world.pos[0], g_world.pos[1], g_world.pos[2]));
    g.Raw("bits", JsonList(bits, Quote)).Num("fps", g_fps, 1).Num("frame_max_ms", g_long, 1).Bool("in", g_world.in).Int("serial", g_world.serial);
    static char mod[16384];
    int n = 0;
    Guarded("the mod's state", [&] { n = g_mod.tell ? g_mod.tell(mod, sizeof mod) : 0; });
    return "{" + Json().Int("v", 1).Int("pid", GetCurrentProcessId()).Str("build", "hidden").Int("t", static_cast<long long>(UnixMs())).Fields() + (n > 0 ? "," + std::string(mod, static_cast<std::size_t>(n)) : "") +
           ",\"game_state\":" + g.Object() + ",\"errors\":" + JsonList(RecentErrors(), [](const ErrorLine& e) { return Json().Int("t", static_cast<long long>(e.t)).Str("text", e.text).Object(); }) + "}";
}
void StatusFrame() {
    const u64 now = NowMs();
    static u64 last = 0;
    if (last) g_longest = std::max(g_longest, static_cast<double>(now - last));
    last = now;
    ++g_n;
    if (now - g_from < 1000) return;
    g_fps = g_n * 1000.0 / static_cast<double>(std::max<u64>(now - g_from, 1));
    g_long = g_longest;
    g_longest = 0, g_n = 0, g_from = now;
    const std::wstring path = Dir() + L"\\status.json", tmp = path + L".tmp";
    const std::string s = Status();
    if (FILE* f = _wfopen(tmp.c_str(), L"wb")) {
        fwrite(s.data(), 1, s.size(), f);
        fclose(f);
        MoveFileExW(tmp.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING);
    }
}

struct Job { std::string line, answer; bool done = false; };
std::mutex g_mutex;
std::condition_variable g_cv;
std::deque<std::shared_ptr<Job>> g_jobs;
std::string Ask(const std::string& line) {
    if (line == "ping") return Feature::Ok(Json().Str("phase", kPhaseNames[static_cast<int>(g_world.phase)]).Fields());
    if (line.rfind("watch ", 0) == 0) { std::vector<std::string> w; std::stringstream t(line); for (std::string x; t >> x;) w.push_back(x); return probe::Run(w); }
    auto j = std::make_shared<Job>();
    j->line = line;
    std::unique_lock l(g_mutex);
    g_jobs.push_back(j);
    if (!g_cv.wait_for(l, std::chrono::seconds(20), [&] { return j->done; })) { j->line.clear(); return Feature::Fail("the game's thread does not answer"); }
    return j->answer;
}
void Serve(HANDLE h) {
    std::string in;
    char b[4096];
    DWORD n = 0;
    while (ReadFile(h, b, sizeof b, &n, nullptr) && n) {
        in.append(b, n);
        if (in.size() > 1 << 20) break;
        for (std::size_t e; (e = in.find('\n')) != in.npos;) {
            std::string line = in.substr(0, e);
            in.erase(0, e + 1);
            while (!line.empty() && line.back() == '\r') line.pop_back();
            const std::string a = Ask(line) + "\n";
            DWORD w = 0;
            if (!WriteFile(h, a.data(), static_cast<DWORD>(a.size()), &w, nullptr)) return;
        }
    }
}
void Listen() {
    const std::wstring name = L"\\\\.\\pipe\\" + Wide(g_set.pipe);
    SECURITY_ATTRIBUTES sa{sizeof sa, nullptr, FALSE};
    ConvertStringSecurityDescriptorToSecurityDescriptorW(L"D:P(A;;GA;;;OW)(A;;GA;;;SY)", SDDL_REVISION_1, &sa.lpSecurityDescriptor, nullptr);
    for (;;) {
        const HANDLE h = CreateNamedPipeW(name.c_str(), PIPE_ACCESS_DUPLEX, PIPE_TYPE_BYTE | PIPE_WAIT | PIPE_REJECT_REMOTE_CLIENTS, 8, 1 << 16, 1 << 16, 0, &sa);
        if (h == INVALID_HANDLE_VALUE && GetLastError() == ERROR_PIPE_BUSY) { Sleep(20); continue; }
        if (h == INVALID_HANDLE_VALUE) { LogError("control pipe: error %lu", GetLastError()); return; }
        if (!ConnectNamedPipe(h, nullptr) && GetLastError() != ERROR_PIPE_CONNECTED) { CloseHandle(h); continue; }
        std::thread([h] { Serve(h); FlushFileBuffers(h); DisconnectNamedPipe(h); CloseHandle(h); }).detach();
    }
}
u16 Buttons(const std::string& s) {
    static const struct { const char* name; u16 bit; } names[] = {{"up", 1}, {"down", 2}, {"left", 4}, {"right", 8}, {"start", 0x10}, {"back", 0x20},
        {"l3", 0x40}, {"r3", 0x80}, {"lb", 0x100}, {"rb", 0x200}, {"a", 0x1000}, {"b", 0x2000}, {"x", 0x4000}, {"y", 0x8000}};
    u16 v = 0;
    std::stringstream t(s);
    for (std::string one; std::getline(t, one, '+');) for (const auto& n : names) if (one == n.name) v |= n.bit;
    return v;
}
std::string Run(const std::string& line) {
    std::vector<std::string> a;
    std::stringstream s(line);
    for (std::string w; s >> w;) a.push_back(w);
    if (a.empty()) return Feature::Fail("empty");
    const std::string& c = a[0];
    const auto number = [](const std::string& t) { return static_cast<unsigned>(std::strtoul(t.c_str(), nullptr, 0)); };
    if (c == "status") return Status();
    if (c == "bad") {
        int v[5] = {};
        for (size_t i = 1; i < a.size() && i < 6; ++i) v[i - 1] = std::atoi(a[i].c_str());
        ds2bad::Set(v[0], v[1], v[2], v[3], v[4]);
        Log("note: line made bad: %d ms, uneven %d, loss %d%%, spike %d ms every %d s (sent so far %ld, lost %ld)", v[0], v[1], v[2], v[3], v[4], ds2bad::g_sent, ds2bad::g_lost);
        return Feature::Ok();
    }
    if (c == "log") { Log("note: %s", line.size() > 4 ? line.substr(4).c_str() : ""); return Feature::Ok(); }
    if (c == "pad") {
        platform::Pad p;
        unsigned ms = 100;
        if (a.size() == 3) { p.buttons = Buttons(a[1]); ms = number(a[2]); }
        else if (a.size() == 9) {
            p.buttons = Buttons(a[1]);
            const auto stick = [](const std::string& v) { return static_cast<i16>(std::clamp(std::atof(v.c_str()), -1.0, 1.0) * 32767); };
            p.lx = stick(a[2]); p.ly = stick(a[3]); p.rx = stick(a[4]); p.ry = stick(a[5]);
            p.lt = static_cast<u8>(std::clamp(std::atof(a[6].c_str()), 0.0, 1.0) * 255);
            p.rt = static_cast<u8>(std::clamp(std::atof(a[7].c_str()), 0.0, 1.0) * 255);
            ms = number(a[8]);
        } else return Feature::Fail("pad <a+b+..> <ms>  or  pad <buttons> <lx> <ly> <rx> <ry> <lt> <rt> <ms>");
        platform::Press(p, ms);
        return Feature::Ok();
    }
    if (c == "type" && a.size() == 3) { platform::Key(static_cast<u16>(number(a[1])), number(a[2])); return Feature::Ok(); }
    if (c == "mouse" && a.size() == 4) { platform::Mouse(std::atoi(a[1].c_str()), std::atoi(a[2].c_str()), number(a[3])); return Feature::Ok(); }
    if (c == "inputkind") return "{\"ok\":true,\"kind\":" + std::to_string(platform::InputKind()) + "}";
    if (c == "key" && a.size() == 3) { g_key_until[number(a[1]) & 255] = NowMs() + number(a[2]); return Feature::Ok(); }
    if (c == "shot") {
        const std::wstring dir = g_set.shots.empty() ? Dir() + L"\\shots" : Wide(g_set.shots);
        CreateDirectoryW(dir.c_str(), nullptr);
        std::string name = a.size() > 1 ? a[1] : "shot";
        for (char& ch : name) if (!isalnum(static_cast<unsigned char>(ch)) && ch != '-' && ch != '_') ch = '_';
        const std::wstring path = dir + L"\\" + Wide(name) + L".png";
        shot::Take(path);
        return Feature::Ok(Json().Str("path", Utf8(path)).Fields());
    }
    if (c == "ear") {
        const std::wstring dir = g_set.shots.empty() ? Dir() + L"\\shots" : Wide(g_set.shots);
        return ear::Command(a.size() > 1 ? a[1] : "look", dir + L"\\ear.raw");
    }
    if (c == "start") { g_set.start = "continue"; g_started = false; return Feature::Ok(); }
    if (c == "quit") { platform::Quit(); return Feature::Ok(); }
    if (probe::Is(c)) return probe::Run(a);
    static char out[65536];
    if (g_mod.command && g_mod.command(line.c_str(), out, sizeof out)) return out;
    return Feature::Fail("unknown command");
}
void PipeFrame() {
    std::vector<std::shared_ptr<Job>> v;
    { std::lock_guard l(g_mutex); v.assign(g_jobs.begin(), g_jobs.end()); g_jobs.clear(); }
    for (auto& j : v) {
        std::string answer = Feature::Fail("fault");
        if (!j->line.empty()) Guarded("command", [&] { answer = Run(j->line); });
        { std::lock_guard l(g_mutex); j->answer = answer; j->done = true; }
        g_cv.notify_all();
    }
}

void OnUpdate(void* app) {
    if (!platform::Quitting()) {
        static bool first = true;
        if (first) first = false, crash::Install(), platform::FirstFrame();
        platform::EveryFrame();
        Guarded("observe", game::Observe);
        Guarded("title", Title);
        PipeFrame();
    }
    o_update(app);
    if (!platform::Quitting()) Guarded("status", StatusFrame);
}
}
}

namespace ds2coop {
using namespace st2;
bool HiddenStart() {
    wchar_t dir[1024]{};
    const DWORD n = GetEnvironmentVariableW(L"ST2_DIR", dir, ARRAYSIZE(dir));
    if (!n || n >= ARRAYSIZE(dir)) return false;
    LogOpen(dir);
    LoadSettings();
    g_set.redirect = true;
    if (!g_set.hidden) return LogError("not a hidden run"), TerminateProcess(GetCurrentProcess(), 3), false;
    CreateDirectoryW((Dir() + L"\\ds2coop").c_str(), nullptr);
    Log("hidden test game, pid %lu, role %s, start %s", GetCurrentProcessId(), g_set.role.c_str(), g_set.start.c_str());
    platform::Early();
    bool known = false;
    bind::Resolve(known);
    for (const char* f : {"boot", "platform", "title", "shot"})
        for (const std::string& m : bind::Missing(f)) LogError("%s: %s was not found", f, m.c_str());
    if (!bind::Missing("boot").empty() || !bind::Missing("platform").empty()) TerminateProcess(GetCurrentProcess(), 3);
    hook::Install(TitleShowSelectList, &OnShow, &o_show);
    hook::Install(SplashStep, &OnStep, &o_step);
    shot::Setup();
    std::thread(Listen).detach();
    return true;
}
void HiddenFrames() { hook::Install(MainUpdate, &OnUpdate, &o_update); }
void HiddenGives(const HiddenMod& mod) { g_mod = mod; }
DWORD WINAPI HiddenFileName(HMODULE module, LPWSTR out, DWORD room) {
    if (module || Dir().empty()) return GetModuleFileNameW(module, out, room);
    const std::wstring path = Dir() + L"\\DS2.exe";
    if (path.size() >= room) return room;
    wcscpy_s(out, room, path.c_str());
    return static_cast<DWORD>(path.size());
}
bool HiddenDocuments(wchar_t* out) { return !wcscpy_s(out, MAX_PATH, (Dir() + L"\\sandbox\\Documents").c_str()); }
SHORT WINAPI HiddenKey(int key) { return key >= 0 && key < 256 && NowMs() < g_key_until[key] ? static_cast<SHORT>(0x8000) : 0; }
HWND WINAPI HiddenFront() {
    static HWND window = nullptr;
    if (!window) EnumThreadWindows(GetCurrentThreadId(), [](HWND w, LPARAM p) -> BOOL { *reinterpret_cast<HWND*>(p) = w; return FALSE; }, reinterpret_cast<LPARAM>(&window));
    return window;
}
}
