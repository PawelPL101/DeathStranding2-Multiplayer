// Copyright (C) 2026 TrollTaylor and contributors, GPL-3.0. Stranded Together 2.
// Includes code from Stranded Together 2 by TrollTaylor, https://github.com/TrollTaylor/stranded-together-2 (changed for Death Stranding 2: Multiplayer).
// Copying or adapting this code, by a person or an AI agent: credit it in your README and notices. See NOTICE.md.
#include "common.hpp"

#include <bcrypt.h>

#include <cstdarg>
#include <cstdio>
#include <deque>

namespace st2 {

HMODULE g_self = nullptr;
Settings g_set;

namespace {
std::mutex g_log_mutex;
FILE* g_log = nullptr;
std::wstring g_dir;
std::deque<ErrorLine> g_errors;

std::string VFmt(const char* f, va_list a) {
    char b[1024];
    va_list c;
    va_copy(c, a);
    const int n = vsnprintf(b, sizeof b, f, a);
    std::string s;
    if (n < static_cast<int>(sizeof b)) s.assign(b, n > 0 ? static_cast<std::size_t>(n) : 0);
    else { s.resize(static_cast<std::size_t>(n)); vsnprintf(s.data(), s.size() + 1, f, c); }
    va_end(c);
    return s;
}
void Line(const char* mark, const std::string& s) {
    SYSTEMTIME t;
    GetLocalTime(&t);
    std::lock_guard l(g_log_mutex);
    if (!g_log) return;
    fprintf(g_log, "%02d:%02d:%02d.%03d %5lu %s%s\n", t.wHour, t.wMinute, t.wSecond, t.wMilliseconds, GetCurrentThreadId(), mark, s.c_str());
    fflush(g_log);
}
}

std::string Fmt(const char* f, ...) { va_list a; va_start(a, f); std::string s = VFmt(f, a); va_end(a); return s; }
void Log(const char* f, ...) { va_list a; va_start(a, f); const std::string s = VFmt(f, a); va_end(a); Line("", s); }
void LogError(const char* f, ...) {
    va_list a;
    va_start(a, f);
    const std::string s = VFmt(f, a);
    va_end(a);
    Line("ERROR ", s);
    std::lock_guard l(g_log_mutex);
    g_errors.push_back({UnixMs(), s});
    if (g_errors.size() > 20) g_errors.pop_front();
}
std::vector<ErrorLine> RecentErrors() { std::lock_guard l(g_log_mutex); return {g_errors.begin(), g_errors.end()}; }

std::wstring Wide(const std::string& s) {
    std::wstring w(static_cast<std::size_t>(MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), nullptr, 0)), 0);
    MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), w.data(), static_cast<int>(w.size()));
    return w;
}
std::string Utf8(const std::wstring& w) {
    std::string s(static_cast<std::size_t>(WideCharToMultiByte(CP_UTF8, 0, w.data(), static_cast<int>(w.size()), nullptr, 0, nullptr, nullptr)), 0);
    WideCharToMultiByte(CP_UTF8, 0, w.data(), static_cast<int>(w.size()), s.data(), static_cast<int>(s.size()), nullptr, nullptr);
    return s;
}
u64 NowMs() {
    static const u64 freq = [] { LARGE_INTEGER f; QueryPerformanceFrequency(&f); return static_cast<u64>(f.QuadPart); }();
    LARGE_INTEGER c;
    QueryPerformanceCounter(&c);
    const u64 t = static_cast<u64>(c.QuadPart);
    return t / freq * 1000 + t % freq * 1000 / freq;
}
u64 UnixMs() {
    FILETIME f;
    GetSystemTimePreciseAsFileTime(&f);
    return ((static_cast<u64>(f.dwHighDateTime) << 32 | f.dwLowDateTime) - 116444736000000000ull) / 10000;
}
void Random(u8* p, std::size_t n) { BCryptGenRandom(nullptr, p, static_cast<ULONG>(n), BCRYPT_USE_SYSTEM_PREFERRED_RNG); }

const std::wstring& Dir() { return g_dir; }
void LogOpen(const std::wstring& dir) {
    g_dir = dir;
    while (!g_dir.empty() && g_dir.back() == L'\\') g_dir.pop_back();
    CreateDirectoryW(g_dir.c_str(), nullptr);
    const std::wstring path = g_dir + L"\\st2.log";
    MoveFileExW(path.c_str(), (g_dir + L"\\st2.prev.log").c_str(), MOVEFILE_REPLACE_EXISTING);
    g_log = _wfsopen(path.c_str(), L"wb", _SH_DENYWR);
}

bool Settings::on(const char* key, bool def) const {
    const auto it = all.find(key);
    return it == all.end() || it->second.empty() ? def : it->second != "0";
}
void LoadSettings() {
    FILE* f = _wfsopen((Dir() + L"\\st2.ini").c_str(), L"rb", _SH_DENYNO);
    if (!f) { Log("no st2.ini: the mod stays off"); return; }
    std::string section, line;
    const auto trim = [](std::string s) {
        while (!s.empty() && static_cast<unsigned char>(s.back()) <= ' ') s.pop_back();
        std::size_t i = 0;
        while (i < s.size() && static_cast<unsigned char>(s[i]) <= ' ') ++i;
        return s.substr(i);
    };
    for (int c = 0; c != EOF;) {
        c = fgetc(f);
        if (c != '\n' && c != EOF) { line += static_cast<char>(c); continue; }
        if (line.starts_with("\xEF\xBB\xBF")) line.erase(0, 3);
        if (const std::size_t semi = line.find(" ;"); semi != line.npos) line.resize(semi);
        line = trim(line);
        if (line.size() > 2 && line.front() == '[' && line.back() == ']') section = line.substr(1, line.size() - 2);
        else if (const std::size_t eq = line.find('='); eq != line.npos && line[0] != ';') g_set.all[section + "." + trim(line.substr(0, eq))] = trim(line.substr(eq + 1));
        line.clear();
    }
    fclose(f);
    Settings& s = g_set;
    const auto text = [&](const char* k, std::string& v) { if (const auto it = s.all.find(k); it != s.all.end() && !it->second.empty()) v = it->second; };
    const auto num = [&](const char* k, int& v) { std::string t; text(k, t); if (!t.empty()) v = std::atoi(t.c_str()); };
    text("session.role", s.role); text("session.transport", s.transport); text("session.secret", s.secret); text("session.host", s.host);
    text("session.name", s.name); text("session.model", s.model); text("session.version", s.version);
    num("session.port", s.port); num("session.max_players", s.max_players);
    s.loopback = s.on("session.loopback", false);
    std::string token;
    text("session.token", token);
    s.token = std::strtoull(token.c_str(), nullptr, 10);
    s.redirect = s.on("game.redirect", false) || s.role == "guest";
    s.offline = s.on("game.offline", true);
    text("game.start", s.start);
    s.hidden = s.on("test.hidden", false); s.mute = s.on("test.mute", false); s.low = s.on("test.low", false); s.pad = s.on("test.pad", false);
    num("test.width", s.width); num("test.height", s.height); num("test.fps", s.fps);
    text("test.pipe", s.pipe); text("test.shots", s.shots);
    text("local.window", s.window); text("local.input", s.input);
}

std::string Where(const void* code) {
    HMODULE m = nullptr;
    wchar_t name[MAX_PATH]{};
    if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, static_cast<LPCWSTR>(code), &m)) return Fmt("%p", code);
    GetModuleFileNameW(m, name, MAX_PATH);
    const wchar_t* slash = wcsrchr(name, L'\\');
    return Utf8(slash ? slash + 1 : name) + Fmt("+0x%llx", static_cast<unsigned long long>(static_cast<const u8*>(code) - reinterpret_cast<const u8*>(m)));
}
namespace {
int Note(EXCEPTION_POINTERS* p, std::string& out) {
    const EXCEPTION_RECORD& r = *p->ExceptionRecord;
    if (r.ExceptionCode == EXCEPTION_STACK_OVERFLOW) return EXCEPTION_CONTINUE_SEARCH;
    out = Fmt("%08lx at %s", r.ExceptionCode, Where(r.ExceptionAddress).c_str());
    if (r.ExceptionCode == EXCEPTION_ACCESS_VIOLATION && r.NumberParameters >= 2) out += Fmt(" %s %llx", r.ExceptionInformation[0] ? "writing" : "reading", r.ExceptionInformation[1]);
    return EXCEPTION_EXECUTE_HANDLER;
}
bool Raw(void (*f)(const void*), const void* p, std::string& out) {
    __try { f(p); return true; } __except (Note(GetExceptionInformation(), out)) { return false; }
}
int Holds(const CRITICAL_SECTION* c) { return c && c->OwningThread == reinterpret_cast<HANDLE>(static_cast<ULONG_PTR>(GetCurrentThreadId())) ? c->RecursionCount : 0; }
}
std::atomic<CRITICAL_SECTION* (*)()> g_held_by_the_game{nullptr};
bool Guarded(const char* what, const std::function<void()>& f) {
    std::string fault;
    const auto held = g_held_by_the_game.load();
    const int before = held ? Holds(held()) : 0;
    if (Raw([](const void* p) { (*static_cast<const std::function<void()>*>(p))(); }, &f, fault)) return true;
    if (CRITICAL_SECTION* c = held ? held() : nullptr) while (Holds(c) > before) LeaveCriticalSection(c);
    LogError("%s: fault %s", what, fault.c_str());
    return false;
}

bool Readable(const void* p, std::size_t n) {
    const u8* a = static_cast<const u8*>(p);
    const u8* end = a + n;
    while (a < end) {
        MEMORY_BASIC_INFORMATION m;
        if (!VirtualQuery(a, &m, sizeof m) || m.State != MEM_COMMIT || (m.Protect & (PAGE_NOACCESS | PAGE_GUARD))) return false;
        a = static_cast<const u8*>(m.BaseAddress) + m.RegionSize;
    }
    return true;
}
std::string Str(const Guid& g) {
    const u8* b = reinterpret_cast<const u8*>(&g);
    std::string s;
    for (int i = 0; i < 16; ++i) s += Fmt("%02x", b[i]);
    return s;
}

}
