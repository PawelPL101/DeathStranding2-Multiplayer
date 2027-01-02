// Copyright (C) 2026 TrollTaylor and contributors, GPL-3.0. Stranded Together 2.
// Includes code from Stranded Together 2 by TrollTaylor, https://github.com/TrollTaylor/stranded-together-2 (changed for Death Stranding 2: Multiplayer).
// Copying or adapting this code, by a person or an AI agent: credit it in your README and notices. See NOTICE.md.
#include "ear.hpp"
#include "platform.hpp"

#include <shlobj.h>
#include <xinput.h>

#include "hook.hpp"
#include "json.hpp"
#include "local_rules.hpp"

namespace st2::platform {
namespace {

bind::Var<void*> g_xinput_get{"platform", "XInputGetStatePtr"};
bind::Var<u8*> g_input{"platform", "InputPtr"};
bind::Fn<bool(void* window)> WindowIsActive{"platform", "GameWindowIsActive"};
bind::Fn<int(u64 output, float volume)> SetOutputVolume{"platform", "WwiseSetOutputVolume"};
bind::Fn<bool()> WwiseReady{"platform", "WwiseIsInitialized"};
bind::Var<u8*> g_profile{"platform", "PlayerProfilePtr"};
bind::Var<u8> g_first_chance{"platform", "ReportFirstChanceFlag"};
bind::Var<u8> g_quit{"platform", "AppQuitFlag"};
bind::Fn<void(u8* window, u8* settings, bool visible)> SetWindowState{"platform", "GameWindowUpdateState"};
bind::Fn<void(void* input, bool active)> InputSetActive{"platform", "NxInputSetActive"};
bind::Fn<void(void* input, bool active)> PollPads{"platform", "NxInputPollPads"};

constexpr char kKey[] = "Software\\KOJIMA PRODUCTIONS\\DEATH STRANDING 2 - ON THE BEACH";
constexpr wchar_t kGameFolder[] = L"\\DEATH STRANDING 2 - ON THE BEACH";
std::string g_key;
std::wstring g_documents, g_appdata, g_local;

void Refuse(const std::string& why) {
    LogError("the game is stopped before it changes anything: %s", why.c_str());
    if (FILE* f = _wfopen((Dir() + L"\\status.json").c_str(), L"wb")) {
        const std::string s = Json().Int("v", 1).Int("pid", GetCurrentProcessId()).Int("t", static_cast<long long>(UnixMs())).Str("role", g_set.role).Str("state", "failed").Str("reason", why)
            .Raw("errors", JsonList(RecentErrors(), [](const ErrorLine& e) { return Json().Int("t", static_cast<long long>(e.t)).Str("text", e.text).Object(); })).Object();
        fwrite(s.data(), 1, s.size(), f);
        fclose(f);
    }
    if (!g_set.hidden && g_set.window.empty()) MessageBoxW(nullptr, Wide("The game was stopped before it changed anything: " + why + ".").c_str(), L"Stranded Together 2", MB_ICONERROR);
    TerminateProcess(GetCurrentProcess(), 3);
}

decltype(&SHGetFolderPathW) o_folder;
HRESULT WINAPI Folder(HWND w, int csidl, HANDLE token, DWORD flags, LPWSTR path) {
    const int id = csidl & 0xFF;
    const std::wstring& to = id == CSIDL_PERSONAL ? g_documents : id == CSIDL_APPDATA ? g_appdata : g_local;
    if (id != CSIDL_PERSONAL && id != CSIDL_APPDATA && id != CSIDL_LOCAL_APPDATA) return o_folder(w, csidl, token, flags, path);
    wcscpy_s(path, MAX_PATH, to.c_str());
    Log("folder %d -> sandbox", id);
    return S_OK;
}
decltype(&SHGetKnownFolderPath) o_known;
HRESULT WINAPI KnownFolder(REFKNOWNFOLDERID id, DWORD flags, HANDLE token, PWSTR* path) {
    const std::wstring* to = id == FOLDERID_Documents ? &g_documents : id == FOLDERID_RoamingAppData ? &g_appdata : id == FOLDERID_LocalAppData ? &g_local : nullptr;
    if (!to) return o_known(id, flags, token, path);
    *path = static_cast<PWSTR>(CoTaskMemAlloc((to->size() + 1) * 2));
    if (!*path) return E_OUTOFMEMORY;
    std::memcpy(*path, to->c_str(), (to->size() + 1) * 2);
    return S_OK;
}
decltype(&CreateFileW) o_create;
std::wstring g_real_docs, g_real_appdata;
HANDLE WINAPI CreateFileGuard(LPCWSTR name, DWORD access, DWORD share, LPSECURITY_ATTRIBUTES sa, DWORD how, DWORD flags, HANDLE t) {
    if ((access & (GENERIC_WRITE | GENERIC_ALL | DELETE | FILE_WRITE_DATA | FILE_APPEND_DATA)) && name) {
        for (const std::wstring* r : {&g_real_docs, &g_real_appdata})
            if (!r->empty() && _wcsnicmp(name, r->c_str(), r->size()) == 0) {
                LogError("write outside the sandbox refused: %s", Utf8(name).c_str());
                SetLastError(ERROR_ACCESS_DENIED);
                return INVALID_HANDLE_VALUE;
            }
    }
    return o_create(name, access, share, sa, how, flags, t);
}

std::string MapKey(const char* sub) {
    const std::size_t n = sizeof kKey - 1;
    if (!sub || _strnicmp(sub, kKey, n) != 0) return sub ? sub : "";
    return g_key + (sub + n);
}
decltype(&RegOpenKeyExA) o_open;
LSTATUS WINAPI RegOpen(HKEY k, LPCSTR sub, DWORD opt, REGSAM sam, PHKEY out) { return o_open(k, MapKey(sub).c_str(), opt, sam, out); }
decltype(&RegCreateKeyExA) o_createkey;
LSTATUS WINAPI RegCreate(HKEY k, LPCSTR sub, DWORD r, LPSTR cls, DWORD opt, REGSAM sam, const LPSECURITY_ATTRIBUTES sa, PHKEY out, LPDWORD disp) {
    return o_createkey(k, MapKey(sub).c_str(), r, cls, opt, sam, sa, out, disp);
}
RECT Place() {
    MONITORINFO m{sizeof m};
    GetMonitorInfoW(MonitorFromPoint({}, MONITOR_DEFAULTTOPRIMARY), &m);
    return local::Half(m.rcWork, g_set.window == "right");
}
void PrivateGraphics() {
    u32 h = 2166136261u;
    for (wchar_t c : Dir()) h = (h ^ static_cast<u32>(towlower(c))) * 16777619u;
    g_key = Fmt("Software\\StrandedTogether2\\test-%08x", h);
    RegDeleteTreeA(HKEY_CURRENT_USER, g_key.c_str());
    HKEY to = nullptr;
    if (RegCreateKeyExA(HKEY_CURRENT_USER, g_key.c_str(), 0, nullptr, 0, KEY_ALL_ACCESS, nullptr, &to, nullptr) != ERROR_SUCCESS) { LogError("test settings key could not be made"); g_key.clear(); return; }
    RegCopyTreeA(HKEY_CURRENT_USER, kKey, to);
    const auto put = [&](const char* sub, const char* name, DWORD v) {
        HKEY k;
        if (RegCreateKeyExA(to, sub, 0, nullptr, 0, KEY_SET_VALUE, nullptr, &k, nullptr) != ERROR_SUCCESS) return;
        RegSetValueExA(k, name, 0, REG_DWORD, reinterpret_cast<const BYTE*>(&v), 4);
        RegCloseKey(k);
    };
    const RECT half = Place();
    const DWORD w = static_cast<DWORD>(g_set.window.empty() ? g_set.width : half.right - half.left), hgt = static_cast<DWORD>(g_set.window.empty() ? g_set.height : half.bottom - half.top);
    struct Value { const char* n; DWORD v; };
    const Value window[] = {{"Fullscreen", 0}, {"ExclusiveFullscreen", 0}, {"WindowLeft", 0}, {"WindowTop", 0}, {"WindowWidth", w}, {"WindowHeight", hgt},
        {"UserWindowWidth", w}, {"UserWindowHeight", hgt}, {"WindowMaximized", 0}};
    const Value low[] = {{"Version", 6}, {"VSync", 0}, {"DynamicResolutionTargetFPS", 0},
        {"LatencyReductionMode", 0}, {"FrameGen", 0}, {"TextureQuality", 0}, {"TextureFiltering", 0}, {"ShadowQuality", 0}, {"ShadowResolution", 0},
        {"DOFQuality", 0}, {"MotionBlurScale", 0}, {"AmbientOcclusionQuality", 0}, {"LevelOfDetail", 0}, {"ScreenSpaceReflections", 0}, {"AA", 0},
        {"ScreenSpaceShadows", 0}, {"Lighting", 0}, {"TranslucencyQuality", 0}, {"TerrainQuality", 0}, {"CloudsQuality", 0}, {"UpscaleMethod", 0},
        {"HDR", 0}, {"IncreasedMemoryStreamingCache", 0}};
    for (const Value& e : window) put("Graphics", e.n, e.v);
    if (g_set.low) for (const Value& e : low) put("Graphics", e.n, e.v);
    put("", "ShowLauncher", 0);
    put("", "FirstRun", 0);
    RegCloseKey(to);
    o_open = hook::Import(nullptr, "RegOpenKeyExA", &RegOpen);
    o_createkey = hook::Import(nullptr, "RegCreateKeyExA", &RegCreate);
    if (!o_open || !o_createkey) LogError("the game's registry calls were not found: its graphics settings are the user's own");
}

void* WINAPI NoConnect(void*, LPCWSTR host, WORD port, DWORD) {
    Log("offline: %s:%u refused", host ? Utf8(host).c_str() : "?", port);
    SetLastError(12029);
    return nullptr;
}
u64 NoCrashReporter() { return 0; }

using FindInterface = void* (*)(int user, const char* version);
FindInterface o_find;
bool CloudWrite(void*, const char* name, const void*, i32) { Log("cloud write of %s dropped", name ? name : "?"); return true; }
bool CloudDelete(void*, const char*) { return true; }
bool StatsKept(void*) { return true; }
bool TrophyKept(void*, const char* name) { Log("steam achievement %s kept back", name ? name : "?"); return true; }
u64 ScoreKept(void*) { return 0; }
void* Find(int user, const char* version) {
    void* p = o_find(user, version);
    if (p && version && std::strstr(version, "STEAMREMOTESTORAGE")) {
        static void* table[80];
        void**& vt = *static_cast<void***>(p);
        if (vt != table) {
            std::memcpy(table, vt, sizeof table);
            table[0] = reinterpret_cast<void*>(&CloudWrite);
            table[5] = reinterpret_cast<void*>(&CloudDelete);
            table[6] = reinterpret_cast<void*>(&CloudDelete);
            vt = table;
            Log("steam cloud: read only");
        }
    }
    if (p && version && std::strstr(version, "STEAMUSERSTATS")) {
        static void* table[80];
        void**& vt = *static_cast<void***>(p);
        if (vt != table) {
            std::memcpy(table, vt, sizeof table);
            for (int i : {3, 4, 5, 8, 10, 13, 21}) table[i] = reinterpret_cast<void*>(&StatsKept);
            table[7] = reinterpret_cast<void*>(&TrophyKept);
            table[31] = reinterpret_cast<void*>(&ScoreKept);
            vt = table;
            Log("steam achievements: none can go out, version %s", version);
        }
    }
    return p;
}

bool Active(void*) { return true; }
bool (*o_active)(void*);
BOOL WINAPI NoClip(const RECT*) { return TRUE; }
BOOL WINAPI NoCursorPos(int, int) { return TRUE; }
UINT WINAPI NoInput(UINT n, INPUT*, int) { return n; }
BOOL WINAPI NoForeground(HWND) { return TRUE; }
void LeaveTheMouse() {
    if (!hook::Import(nullptr, "ClipCursor", &NoClip) || !hook::Import(nullptr, "SetCursorPos", &NoCursorPos) || !hook::Import(nullptr, "SetPhysicalCursorPos", &NoCursorPos) ||
        !hook::Import(nullptr, "SendInput", &NoInput) || !hook::Import(nullptr, "SetForegroundWindow", &NoForeground)) LogError("this hidden game can still take the user's mouse");
}

bool Front() {
    DWORD pid = 0;
    GetWindowThreadProcessId(GetForegroundWindow(), &pid);
    return pid == GetCurrentProcessId();
}
std::mutex g_mouse_mutex;
local::MouseLock g_mouse;
decltype(&ClipCursor) o_clip;
decltype(&SetCursorPos) o_set, o_set_physical;
decltype(&GetPhysicalCursorPos) o_get;
decltype(&SendInput) o_send;
void Do(local::MouseLock::Do what) {
    if (what == local::MouseLock::Do::lock) o_clip(&g_mouse.wish());
    else if (what == local::MouseLock::Do::free) o_clip(nullptr);
}
BOOL WINAPI LocalClip(const RECT* r) { std::lock_guard l(g_mouse_mutex); Do(g_mouse.Asked(r, Front())); return TRUE; }
BOOL WINAPI LocalSet(int x, int y) { return Front() ? o_set(x, y) : TRUE; }
BOOL WINAPI LocalSetPhysical(int x, int y) { return Front() ? o_set_physical(x, y) : TRUE; }
UINT WINAPI LocalSend(UINT n, INPUT* in, int size) { return Front() ? o_send(n, in, size) : n; }
BOOL WINAPI LocalGet(LPPOINT p) {
    static POINT last{};
    std::lock_guard l(g_mouse_mutex);
    if (Front() && !o_get(&last)) return FALSE;
    *p = last;
    return TRUE;
}
void (*o_state)(u8*, u8*, bool);
void OnWindowState(u8* window, u8* settings, bool visible) {
    const RECT r = Place();
    At<u16>(settings, 0) = 0;
    At<POINT>(settings, 0x08) = {};
    At<SIZE>(settings, 0x18) = {r.right - r.left, r.bottom - r.top};
    At<u8>(settings, 0x20) = 0;
    o_state(window, settings, visible);
    const HWND h = At<HWND>(window, 0x10);
    SetWindowLongPtrW(h, GWL_STYLE, (GetWindowLongPtrW(h, GWL_STYLE) & WS_VISIBLE) | static_cast<LONG_PTR>(WS_POPUP | WS_CLIPCHILDREN | WS_SYSMENU | WS_MINIMIZEBOX));
    SetWindowPos(h, nullptr, r.left, r.top, r.right - r.left, r.bottom - r.top, SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED);
    RECT is{};
    GetWindowRect(h, &is);
    Log("local test: the window is at %ld,%ld, %ldx%ld", is.left, is.top, is.right - is.left, is.bottom - is.top);
}
void (*o_poll)(void*, bool);
void NoPads(void* input, bool active) { o_poll(input, active && g_set.pad); }
void LocalEarly() {
    if (const std::string why = local::Problem(g_set.window, g_set.input, g_set.redirect); !why.empty()) Refuse(why);
    if (CreateFileW((Dir() + L"\\local.lock").c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_FLAG_DELETE_ON_CLOSE, nullptr) == INVALID_HANDLE_VALUE) TerminateProcess(GetCurrentProcess(), 3);
    o_clip = hook::Import(nullptr, "ClipCursor", &LocalClip);
    o_set = hook::Import(nullptr, "SetCursorPos", &LocalSet);
    o_set_physical = hook::Import(nullptr, "SetPhysicalCursorPos", &LocalSetPhysical);
    o_get = hook::Import(nullptr, "GetPhysicalCursorPos", &LocalGet);
    o_send = hook::Import(nullptr, "SendInput", &LocalSend);
    if (!o_clip || !o_set || !o_set_physical || !o_get || !o_send) LogError("local test: the two games will fight for the mouse");
}
void LocalFrame() {
    static bool was = false;
    const bool front = Front();
    if (was && !front && g_input && *g_input) InputSetActive(*g_input, false);
    was = front;
    RECT now{};
    GetClipCursor(&now);
    std::lock_guard l(g_mouse_mutex);
    Do(g_mouse.Look(front, now));
}

std::mutex g_pad_mutex;
Pad g_pad;
u64 g_pad_until = 0;
DWORD g_pad_packet = 1;
DWORD WINAPI PadState(DWORD index, XINPUT_STATE* s) {
    if (index != 0) return ERROR_DEVICE_NOT_CONNECTED;
    std::lock_guard l(g_pad_mutex);
    if (g_pad_until && NowMs() >= g_pad_until) { g_pad = {}; g_pad_until = 0; ++g_pad_packet; }
    s->dwPacketNumber = g_pad_packet;
    s->Gamepad = {g_pad.buttons, g_pad.lt, g_pad.rt, g_pad.lx, g_pad.ly, g_pad.rx, g_pad.ry};
    return ERROR_SUCCESS;
}

void MakeDirs(const std::wstring& path) { SHCreateDirectoryExW(nullptr, path.c_str(), nullptr); }
void CopyProfile(const std::wstring& from, const std::wstring& to) {
    WIN32_FIND_DATAW d;
    const HANDLE h = FindFirstFileW((from + L"\\*").c_str(), &d);
    if (h == INVALID_HANDLE_VALUE) return;
    do {
        if (!(d.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) || wcslen(d.cFileName) != 17) continue;
        MakeDirs(to + L"\\" + d.cFileName);
        for (const wchar_t* name : {L"\\profile.dat", L"\\game_settings.cfg", L"\\bindings.cfg"}) {
            const std::wstring a = from + L"\\" + d.cFileName + name, b = to + L"\\" + d.cFileName + name;
            WIN32_FILE_ATTRIBUTE_DATA fa, fb;
            if (!GetFileAttributesExW(a.c_str(), GetFileExInfoStandard, &fa)) continue;
            if (GetFileAttributesExW(b.c_str(), GetFileExInfoStandard, &fb) && CompareFileTime(&fb.ftLastWriteTime, &fa.ftLastWriteTime) >= 0) continue;
            CopyFileW(a.c_str(), b.c_str(), FALSE);
        }
    } while (FindNextFileW(h, &d));
    FindClose(h);
}
std::wstring Real(int csidl) {
    wchar_t p[MAX_PATH]{};
    SHGetFolderPathW(nullptr, csidl, nullptr, 0, p);
    return p;
}
}

void Quit() { if (g_quit) *g_quit = 1; }
bool Quitting() { return g_quit && *g_quit; }
std::wstring RealDocuments() { return Real(CSIDL_PERSONAL) + kGameFolder; }

constexpr uintptr_t kRaw = 0x53540000;
struct RawOne { bool mouse; u16 vk, flags; LONG dx, dy; };
RawOne g_raw[256];
unsigned g_raw_n = 0;
bool g_keyboard = false;
struct Held { u16 vk; u64 until; };
Held g_held[8];
u64 g_mouse_until = 0;
LONG g_mouse_x = 0, g_mouse_y = 0;
decltype(&GetRawInputData) o_raw = nullptr;
UINT WINAPI RawData(HRAWINPUT h, UINT what, void* data, UINT* size, UINT header) {
    const uintptr_t id = reinterpret_cast<uintptr_t>(h);
    if (id < kRaw || id >= kRaw + 256) return o_raw(h, what, data, size, header);
    const RawOne r = g_raw[id - kRaw];
    static bool told = false;
    if (!told) told = true, Log("keys: the game asks what was pressed");
    RAWINPUT in{};
    in.header.dwType = r.mouse ? RIM_TYPEMOUSE : RIM_TYPEKEYBOARD;
    in.header.dwSize = sizeof(RAWINPUTHEADER) + (r.mouse ? sizeof(RAWMOUSE) : sizeof(RAWKEYBOARD));
    if (r.mouse) in.data.mouse.lLastX = r.dx, in.data.mouse.lLastY = r.dy;
    else {
        in.data.keyboard.VKey = r.vk, in.data.keyboard.Flags = r.flags, in.data.keyboard.MakeCode = static_cast<USHORT>(MapVirtualKeyW(r.vk, MAPVK_VK_TO_VSC));
        in.data.keyboard.Message = r.flags & RI_KEY_BREAK ? WM_KEYUP : WM_KEYDOWN;
    }
    const UINT need = what == RID_HEADER ? sizeof(RAWINPUTHEADER) : in.header.dwSize;
    if (!data) return *size = need, 0;
    if (*size < need) return *size = need, static_cast<UINT>(-1);
    memcpy(data, &in, need);
    return need;
}
void Post(const RawOne& r) {
    static HWND window = nullptr;
    if (!window) {
        struct Best { HWND w; LONG area; } best{};
        EnumDesktopWindows(GetThreadDesktop(GetCurrentThreadId()), [](HWND w, LPARAM p) -> BOOL {
            DWORD pid = 0;
            RECT r{};
            GetWindowThreadProcessId(w, &pid);
            Best& b = *reinterpret_cast<Best*>(p);
            wchar_t its[16]{};
            GetClassNameW(w, its, 16);
            if (pid == GetCurrentProcessId() && !wcscmp(its, L"GameNxApp") && GetClientRect(w, &r) && r.right * r.bottom > b.area) b = {w, r.right * r.bottom};
            return TRUE;
        }, reinterpret_cast<LPARAM>(&best));
        if (!best.w) return LogError("keys: no window of the game");
        window = best.w;
        wchar_t name[64]{};
        GetClassNameW(window, name, 64);
        Log("keys: to the window %ls, %ld points", name, best.area);
    }
    const unsigned n = g_raw_n++ & 255;
    g_raw[n] = r;
    PostMessageW(window, WM_INPUT, RIM_INPUT, static_cast<LPARAM>(kRaw + n));
    if (!r.mouse) {
        const LPARAM scan = static_cast<LPARAM>(MapVirtualKeyW(r.vk, MAPVK_VK_TO_VSC)) << 16 | 1;
        PostMessageW(window, r.flags & RI_KEY_BREAK ? WM_KEYUP : WM_KEYDOWN, r.vk, r.flags & RI_KEY_BREAK ? scan | 0xC0000000ll : scan);
    }
}
void KeysFrame() {
    std::lock_guard l(g_pad_mutex);
    const u64 now = NowMs();
    for (Held& k : g_held) {
        if (!k.vk) continue;
        if (k.vk & 0x8000) k.vk &= 0x7FFF, Post({false, k.vk, RI_KEY_MAKE, 0, 0});
        else if (now >= k.until) Post({false, k.vk, RI_KEY_BREAK, 0, 0}), k.vk = 0;
    }
    if (now < g_mouse_until) Post({true, 0, 0, g_mouse_x, g_mouse_y});
}

void Early() {
    hook::Import("crs-client.dll", "crs_start_handler", reinterpret_cast<void*>(&NoCrashReporter));
    if (g_set.hidden) LeaveTheMouse();
    if (!g_set.window.empty()) LocalEarly();
    if (g_set.role == "off" && !g_set.redirect) return;
    if (g_set.offline && !hook::Import("WINHTTP.dll", "WinHttpConnect", reinterpret_cast<void*>(&NoConnect))) LogError("the game's servers could not be blocked");
    if (g_set.redirect) {
        const auto other = g_set.all.find("game.sandbox");
        const std::wstring box = other != g_set.all.end() && !other->second.empty() ? Wide(other->second) : Dir() + L"\\sandbox";
        g_documents = box + L"\\Documents";
        g_appdata = box + L"\\AppData";
        g_local = box + L"\\LocalAppData";
        for (const std::wstring* d : {&g_documents, &g_appdata, &g_local}) MakeDirs(*d);
        g_real_docs = Real(CSIDL_PERSONAL) + kGameFolder;
        g_real_appdata = Real(CSIDL_APPDATA) + L"\\KOJIMA PRODUCTIONS";
        CopyProfile(g_real_docs, g_documents + kGameFolder);
        MakeDirs(g_local + kGameFolder);
        CopyFileW((Real(CSIDL_LOCAL_APPDATA) + kGameFolder + L"\\settings.ini").c_str(), (g_local + kGameFolder + L"\\settings.ini").c_str(), TRUE);
        o_folder = hook::Import("SHELL32.dll", "SHGetFolderPathW", &Folder);
        o_known = hook::Import("SHELL32.dll", "SHGetKnownFolderPath", &KnownFolder);
        o_create = hook::Import(nullptr, "CreateFileW", &CreateFileGuard);
        o_find = hook::Import("steam_api64.dll", "SteamInternal_FindOrCreateUserInterface", &Find);
        if (!o_folder || !o_known || !o_create || !o_find) {
            Refuse("your own saves could not be kept apart from this session");
        }
    }
    if (g_set.low || !g_set.window.empty()) PrivateGraphics();
    if (g_set.hidden && !(o_raw = hook::Import(nullptr, "GetRawInputData", &RawData))) LogError("keys: the game does not take them from here");
}

void Hooks() {
    if (g_set.window.empty()) return;
    hook::Install(SetWindowState, &OnWindowState, &o_state);
    if (g_set.input == "host") hook::Install(PollPads, &NoPads, &o_poll);
}

void FirstFrame() {
    if (g_first_chance && *g_first_chance) Log("note: the game reports handled faults");
    if (g_set.hidden || !g_set.window.empty()) hook::Install(WindowIsActive, &Active, &o_active);
    if (g_set.pad && g_xinput_get) *g_xinput_get = reinterpret_cast<void*>(&PadState);
}

void EveryFrame() {
    if (g_set.pad && g_xinput_get && *g_xinput_get != reinterpret_cast<void*>(&PadState)) *g_xinput_get = reinterpret_cast<void*>(&PadState);
    if (g_set.pad && !g_keyboard && g_input && *g_input && At<i32>(*g_input, 0x6A4) != 2) { At<i32>(*g_input, 0x6A0) = At<i32>(*g_input, 0x6A4) = 2; At<u8>(*g_input, 0x6A8) = 1; }
    if (g_keyboard && g_input && *g_input) {
        if (At<i32>(*g_input, 0x6A4) != 1) At<i32>(*g_input, 0x6A0) = At<i32>(*g_input, 0x6A4) = 1, At<u8>(*g_input, 0x6A8) = 1;
        KeysFrame();
    }
    if (g_profile && *g_profile) if (u8* options = At<u8*>(*g_profile, 0xA0)) options[0x7A] = 0;
    if (!g_set.window.empty()) LocalFrame();
    if (g_set.mute || !g_set.window.empty()) {
        static u64 again = 0;
        static float is = -1;
        const float want = ear::Open() ? 1.0f : g_set.mute || !Front() ? 0.0f : 1.0f;
        if (want != is || NowMs() > again) {
            again = NowMs() + 1000;
            Guarded("volume", [&] { if (WwiseReady()) { SetOutputVolume(0, want); is = want; } });
        }
    }
    if (g_set.fps > 0) {
        static u64 next = 0;
        LARGE_INTEGER f, c;
        QueryPerformanceFrequency(&f);
        QueryPerformanceCounter(&c);
        const u64 step = static_cast<u64>(f.QuadPart / g_set.fps), now = static_cast<u64>(c.QuadPart);
        if (next > now && next - now < static_cast<u64>(f.QuadPart)) {
            const DWORD ms = static_cast<DWORD>((next - now) * 1000 / static_cast<u64>(f.QuadPart));
            if (ms) Sleep(ms);
            next += step;
        } else next = now + step;
    }
}

void Key(u16 vk, unsigned ms) {
    std::lock_guard l(g_pad_mutex);
    g_keyboard = true;
    for (Held& k : g_held) if (!k.vk) { k = {static_cast<u16>(vk | 0x8000), NowMs() + ms}; return; }
}
void Mouse(int dx, int dy, unsigned ms) {
    std::lock_guard l(g_pad_mutex);
    g_keyboard = true, g_mouse_x = dx, g_mouse_y = dy, g_mouse_until = NowMs() + ms;
}
int InputKind() { return g_input && *g_input ? At<i32>(*g_input, 0x6A4) : -1; }

void Press(const Pad& p, unsigned ms) {
    std::lock_guard l(g_pad_mutex);
    g_keyboard = false;
    g_pad = p;
    g_pad_until = NowMs() + ms;
    ++g_pad_packet;
}

}
