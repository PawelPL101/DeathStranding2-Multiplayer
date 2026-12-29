#include <windows.h>
#include <stdarg.h>
#include <stdio.h>
#include "known_game.h"
#ifdef DS2COOP_HIDDEN
#include "../hidden/hidden.h"
#define GetModuleFileNameW ds2coop::HiddenFileName
#endif

#include "winhttp_exports.inc"

#ifdef DS2COOP_ECHO_TEST
#include "echo_test.h"
#ifdef DS2COOP_HIDDEN
#include "../hidden/hidden_mod.h"
#endif
#endif

bool Link2Prepares(BYTE* base, size_t size);
bool Link2Opens(BYTE* base);
bool Link3Prepares(BYTE* base, size_t size);
bool Link3Opens(BYTE* base);

namespace {

constexpr char kMarker[] = "DS2COOP-PROXY-MARKER-1";
constexpr char kModBuild[] = "phase1-0.1.0";
using ds2coop::KnownBuild;
using ds2coop::kRealBuilds;

#ifndef DS2COOP_PRETEND_UNKNOWN
constexpr bool kPretendUnknown = false;
constexpr auto& kKnownBuilds = kRealBuilds;
#else
constexpr bool kPretendUnknown = true;
constexpr KnownBuild kKnownBuilds[] = {
    {0x6A3DAE46 ^ 0x1, 0x0B292000, 0x00CE10A0, "1.10.89.0 (altered for the unknown-version test)"},
};
#endif

HMODULE g_self = nullptr;
HANDLE g_log = INVALID_HANDLE_VALUE;
bool g_active = false;

bool EndsWithNoCase(const wchar_t* s, const wchar_t* tail) {
    size_t n = wcslen(s), m = wcslen(tail);
    return n >= m && _wcsicmp(s + n - m, tail) == 0 && (n == m || s[n - m - 1] == L'\\' || s[n - m - 1] == L'/');
}

bool HostIsDs2() {
    wchar_t path[MAX_PATH * 2];
    DWORD n = GetModuleFileNameW(nullptr, path, ARRAYSIZE(path));
    return n > 0 && n < ARRAYSIZE(path) && EndsWithNoCase(path, L"DS2.exe");
}

void Log(const char* fmt, ...) {
    if (g_log == INVALID_HANDLE_VALUE) return;
    char buf[1024];
    SYSTEMTIME t;
    GetLocalTime(&t);
    int n = _snprintf_s(buf, sizeof(buf), _TRUNCATE, "%04u-%02u-%02u %02u:%02u:%02u.%03u  ", t.wYear, t.wMonth, t.wDay,
                        t.wHour, t.wMinute, t.wSecond, t.wMilliseconds);
    if (n < 0) n = 0;
#ifdef DS2COOP_RELEASE
    const int head = n;
#endif
    va_list ap;
    va_start(ap, fmt);
    int m = _vsnprintf_s(buf + n, sizeof(buf) - n - 2, _TRUNCATE, fmt, ap);
    va_end(ap);
    n = (m < 0) ? (int)strlen(buf) : n + m;
#ifdef DS2COOP_RELEASE
    ds2coop::PlainLog(buf);
    n = ds2coop::ShortLog(ds2coop::g_short_log, buf + head, static_cast<int>(sizeof(buf)) - head - 2, head + 2);
    if (!n) return;
    n += head;
#endif
    buf[n++] = '\r';
    buf[n++] = '\n';
    DWORD written = 0;
    WriteFile(g_log, buf, (DWORD)n, &written, nullptr);
}

bool GameDir(wchar_t* out, size_t cap) {
    DWORD n = GetModuleFileNameW(nullptr, out, (DWORD)cap);
    if (n == 0 || n >= cap) return false;
    wchar_t* slash = wcsrchr(out, L'\\');
    if (!slash) return false;
    slash[1] = L'\0';
    return true;
}

void OpenLog() {
    wchar_t dir[MAX_PATH * 2];
    if (!GameDir(dir, ARRAYSIZE(dir))) return;
    wchar_t mod_dir[MAX_PATH * 2], log_path[MAX_PATH * 2], prev_path[MAX_PATH * 2];
    if (_snwprintf_s(mod_dir, _TRUNCATE, L"%sds2coop", dir) < 0) return;
    if (_snwprintf_s(log_path, _TRUNCATE, L"%s\\ds2coop.log", mod_dir) < 0) return;
    if (_snwprintf_s(prev_path, _TRUNCATE, L"%s\\ds2coop.prev.log", mod_dir) < 0) return;
    CreateDirectoryW(mod_dir, nullptr);
    wchar_t older[MAX_PATH * 2], newer[MAX_PATH * 2];
    for (int i = 5; i >= 2; --i) {
        if (_snwprintf_s(older, _TRUNCATE, L"%s\\ds2coop.prev%d.log", mod_dir, i) < 0) return;
        if (i > 2 ? _snwprintf_s(newer, _TRUNCATE, L"%s\\ds2coop.prev%d.log", mod_dir, i - 1) < 0 : wcscpy_s(newer, prev_path) != 0) return;
        MoveFileExW(newer, older, MOVEFILE_REPLACE_EXISTING);
    }
    MoveFileExW(log_path, prev_path, MOVEFILE_REPLACE_EXISTING);
    g_log = CreateFileW(log_path, GENERIC_WRITE, FILE_SHARE_READ, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
}

void Utf8(const wchar_t* w, char* out, int cap) {
    if (WideCharToMultiByte(CP_UTF8, 0, w, -1, out, cap, nullptr, nullptr) <= 0) strcpy_s(out, cap, "?");
}

struct ExeInfo {
    bool ok;
    DWORD stamp, image_size, entry_rva;
};

ExeInfo ReadExeInfo() {
    ExeInfo info = {};
    const BYTE* base = reinterpret_cast<const BYTE*>(GetModuleHandleW(nullptr));
    if (!base) return info;
    auto dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(base);
    if (dos->e_magic != IMAGE_DOS_SIGNATURE || dos->e_lfanew <= 0 || dos->e_lfanew > 0x1000) return info;
    auto nt = reinterpret_cast<const IMAGE_NT_HEADERS64*>(base + dos->e_lfanew);
    if (nt->Signature != IMAGE_NT_SIGNATURE || nt->OptionalHeader.Magic != IMAGE_NT_OPTIONAL_HDR64_MAGIC) return info;
    info.ok = true;
    info.stamp = nt->FileHeader.TimeDateStamp;
    info.image_size = nt->OptionalHeader.SizeOfImage;
    info.entry_rva = nt->OptionalHeader.AddressOfEntryPoint;
    return info;
}

const KnownBuild* MatchKnown(const ExeInfo& e) {
    if (!e.ok) return nullptr;
    for (const KnownBuild& k : kKnownBuilds) {
        if (k.stamp == e.stamp && k.image_size == e.image_size && k.entry_rva == e.entry_rva) return &k;
    }
    return nullptr;
}

void Run() {
    OpenLog();
    wchar_t exe[MAX_PATH * 2] = L"?", self[MAX_PATH * 2] = L"?";
    GetModuleFileNameW(nullptr, exe, ARRAYSIZE(exe));
    GetModuleFileNameW(g_self, self, ARRAYSIZE(self));
    char exe8[MAX_PATH * 6], self8[MAX_PATH * 6];
    Utf8(exe, exe8, sizeof(exe8));
    Utf8(self, self8, sizeof(self8));
    Log("ds2coop %s loaded (%s). pid %lu", kModBuild, kMarker, GetCurrentProcessId());
    auto name_of = [](const char* path) {
        const char* slash = strrchr(path, '\\');
        return slash ? slash + 1 : path;
    };
    Log("game exe: %s", name_of(exe8));
    Log("mod dll:  %s", name_of(self8));
    if (kPretendUnknown) Log("TEST BUILD: pretending this game version is unknown.");

    ExeInfo e = ReadExeInfo();
    const KnownBuild* k = MatchKnown(e);
    if (!e.ok) {
        Log("Could not read DS2.exe's header. Mod switched off: no hooks, no writes. Plain DS2.");
    } else if (!k) {
        Log("UNKNOWN game version (PE stamp 0x%08lX, image size 0x%08lX, entry 0x%08lX).", e.stamp, e.image_size,
            e.entry_rva);
        Log("Mod switched off: no hooks, no writes. Plain DS2 until the mod is updated.");
    } else {
        g_active = true;
        Log("Game version %s (PE stamp 0x%08lX, image size 0x%08lX, entry 0x%08lX): known.", k->version, e.stamp,
            e.image_size, e.entry_rva);
#ifdef DS2COOP_ECHO_TEST
#ifndef DS2COOP_RELEASE
        Log("TEST BUILD: echo Sam.");
#endif
        ds2more::g_table.log = &Log;
        ds2coop::EchoLogLoop(&Log);
#else
        Log("Mod active. Phase 1: nothing hooked, nothing written to game memory. Worker thread ends now.");
#endif
    }
    if (g_log != INVALID_HANDLE_VALUE) {
        CloseHandle(g_log);
        g_log = INVALID_HANDLE_VALUE;
    }
}

#ifdef DS2COOP_ECHO_TEST
void InstallAll(BYTE* base, size_t size) {
    const bool two = Link2Prepares(base, size), three = Link3Prepares(base, size);
    if (!ds2coop::InstallEcho(base, size)) return;
    if (two) Link2Opens(base);
    if (three) Link3Opens(base);
#ifdef DS2COOP_HIDDEN
    ds2coop::HiddenFrames();
#endif
}
#endif

DWORD WINAPI Worker(LPVOID) {
    __try {
        Run();
    } __except (EXCEPTION_EXECUTE_HANDLER) {
    }
    return 0;
}

}

BOOL APIENTRY DllMain(HMODULE module, DWORD reason, [[maybe_unused]] LPVOID ends) {
#ifdef DS2COOP_ECHO_TEST
    if (reason == DLL_PROCESS_DETACH && ends) {
        ds2coop::PairLeavesAtTheEnd();
        for (const ds2more::Seat& s : ds2more::g_table.seat)
            if (s.leaves) s.leaves();
    }
#endif
    if (reason == DLL_PROCESS_ATTACH) {
        g_self = module;
#ifdef DS2COOP_HIDDEN
        if (!ds2coop::HiddenStart()) return TRUE;
        ds2coop::HiddenGives({&ds2coop::HiddenChoose, &ds2coop::HiddenTell, &ds2coop::HiddenCommand});
#endif
        if (HostIsDs2()) {
#ifdef DS2COOP_ECHO_TEST
            const ExeInfo e = ReadExeInfo();
            if (MatchKnown(e)) ds2coop::g_want_apart = true, ds2coop::g_want_places = true, InstallAll(reinterpret_cast<BYTE*>(GetModuleHandleW(nullptr)), e.image_size);
#endif
            HANDLE t = CreateThread(nullptr, 0, Worker, nullptr, 0, nullptr);
            if (t) CloseHandle(t);
        }
    }
    return TRUE;
}
