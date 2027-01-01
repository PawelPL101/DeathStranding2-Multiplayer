#pragma once
#include <windows.h>
#include <cstdint>
#include <cstdio>
#include <cwchar>
#include <functional>
#include <string>
#include <vector>
#include "../../mod/src/known_game.h"
#include "../../mod/src/release_kind.h"
#include "../../mod/src/same_copies.h"
#include "coop_text.h"
#include "release_words.h"

namespace setup {

using std::string;
using std::vector;
using std::wstring;
typedef vector<BYTE> Bytes;

constexpr wchar_t kGameFolder[] = L"DEATH STRANDING 2 - ON THE BEACH";
constexpr wchar_t kGameExe[] = L"DS2.exe";
constexpr wchar_t kModFile[] = L"winhttp.dll";
constexpr wchar_t kModDir[] = DS2COOP_FOLDER;
constexpr wchar_t kCoopFile[] = DS2COOP_PAIR_FILE;
constexpr wchar_t kBackupsDir[] = L"DS2 Co-op - save backups";
constexpr wchar_t kCopyDone[] = L"copy complete.txt";
constexpr char kMarker[] = "DS2COOP-PROXY-MARKER-1";
constexpr char kTagStart[] = "DS2COOP-BUILD:";
constexpr wchar_t kSteamApp[] = L"3280350";
constexpr const wchar_t* kLogs[] = {L"ds2coop.log", L"ds2coop.prev.log", L"ds2coop.prev2.log", L"ds2coop.prev3.log", L"ds2coop.prev4.log", L"ds2coop.prev5.log"};

inline string CoopText(bool host, const unsigned char* abcd) {
    char text[200];
    return string(text, static_cast<size_t>(CoopTextInto(host, abcd, text, sizeof(text))));
}

struct Payload {
    const BYTE* dll = nullptr;
    size_t dll_size = 0;
    string build, built;
    BYTE host[4] = {};
    bool release = false;
    uint64_t name_salt = 0, name_hash = 0;
};
struct Env {
    vector<wstring> steam;
    wstring documents;
    wstring user_documents;
    wstring desktop;
    vector<uint32_t> addresses;
    std::function<vector<uint32_t>()> read_addresses;
    wstring computer;
    SYSTEMTIME now = {};
    std::function<bool()> game_runs;
    std::function<void(DWORD)> wait;
    std::function<void(int)> after_write;
    std::function<uint64_t(const wstring&)> free_space;
    std::function<void(const wstring&)> copied;
    wstring self;
    wstring temp;
};
typedef std::function<void(int step, const wstring& text)> Progress;

inline wstring Join(const wstring& a, const wstring& b) {
    if (a.empty()) return b;
    return a.back() == L'\\' || a.back() == L'/' ? a + b : a + L'\\' + b;
}
inline bool Exists(const wstring& p) { return GetFileAttributesW(p.c_str()) != INVALID_FILE_ATTRIBUTES; }
inline bool IsDir(const wstring& p) {
    const DWORD a = GetFileAttributesW(p.c_str());
    return a != INVALID_FILE_ATTRIBUTES && (a & FILE_ATTRIBUTE_DIRECTORY);
}
inline bool IsFile(const wstring& p) {
    const DWORD a = GetFileAttributesW(p.c_str());
    return a != INVALID_FILE_ATTRIBUTES && !(a & FILE_ATTRIBUTE_DIRECTORY);
}
inline wstring Wide(const string& utf8) {
    if (utf8.empty()) return L"";
    const int n = MultiByteToWideChar(CP_UTF8, 0, utf8.data(), static_cast<int>(utf8.size()), nullptr, 0);
    wstring w(static_cast<size_t>(n > 0 ? n : 0), L'\0');
    if (n > 0) MultiByteToWideChar(CP_UTF8, 0, utf8.data(), static_cast<int>(utf8.size()), &w[0], n);
    return w;
}
inline wstring Lower(wstring s) {
    if (!s.empty()) CharLowerBuffW(&s[0], static_cast<DWORD>(s.size()));
    return s;
}
inline wstring Why(DWORD error) {
    switch (error) {
        case ERROR_ACCESS_DENIED: return L"Windows did not allow it (no permission for that folder, or a security program stopped it)";
        case ERROR_SHARING_VIOLATION:
        case ERROR_LOCK_VIOLATION:
        case ERROR_USER_MAPPED_FILE: return L"the file is in use by another program";
        case ERROR_DISK_FULL:
        case ERROR_HANDLE_DISK_FULL: return L"the disk is full";
        case ERROR_FILE_NOT_FOUND:
        case ERROR_PATH_NOT_FOUND: return L"the folder or file is not there any more";
        case ERROR_WRITE_PROTECT: return L"the disk is write-protected";
        case ERROR_NOT_READY: return L"the drive is not ready";
        case ERROR_VIRUS_INFECTED:
        case ERROR_VIRUS_DELETED: return L"a security program blocked the file";
        case ERROR_CLOUD_FILE_PROVIDER_NOT_RUNNING:
        case ERROR_CLOUD_FILE_PROVIDER_TERMINATED:
        case ERROR_CLOUD_FILE_NETWORK_UNAVAILABLE:
        case ERROR_CLOUD_FILE_UNSUCCESSFUL:
        case ERROR_CLOUD_FILE_AUTHENTICATION_FAILED:
        case ERROR_CLOUD_FILE_INSUFFICIENT_RESOURCES:
        case ERROR_CLOUD_FILE_VALIDATION_FAILED:
        case ERROR_CLOUD_FILE_ACCESS_DENIED:
        case ERROR_CLOUD_FILE_REQUEST_ABORTED:
        case ERROR_CLOUD_FILE_REQUEST_CANCELED:
        case ERROR_CLOUD_FILE_REQUEST_TIMEOUT: return L"the file is kept online by OneDrive (or a program like it) and could not be fetched; this PC must be online for that";
        default: {
            wchar_t text[64];
            swprintf_s(text, L"Windows error %lu", error);
            return text;
        }
    }
}
inline wstring WhyMaking(DWORD error, const wstring& folder) {
    if ((error == ERROR_FILE_NOT_FOUND || error == ERROR_PATH_NOT_FOUND) && IsDir(folder)) return Why(ERROR_ACCESS_DENIED);
    return Why(error);
}
inline bool ReadWhole(const wstring& path, Bytes* out, uint64_t most = 256ull << 20) {
    out->clear();
    HANDLE h = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) return false;
    LARGE_INTEGER size = {};
    bool ok = GetFileSizeEx(h, &size) && static_cast<uint64_t>(size.QuadPart) <= most;
    if (ok) {
        out->resize(static_cast<size_t>(size.QuadPart));
        size_t at = 0;
        while (ok && at < out->size()) {
            DWORD got = 0;
            const DWORD want = static_cast<DWORD>(out->size() - at > (1u << 20) ? (1u << 20) : out->size() - at);
            ok = ReadFile(h, out->data() + at, want, &got, nullptr) && got > 0;
            at += got;
        }
    }
    const DWORD error = GetLastError();
    CloseHandle(h);
    SetLastError(error);
    if (!ok) out->clear();
    return ok;
}
inline void (*g_written_beside)(const wstring& fresh) = nullptr;
inline bool WriteWhole(const wstring& path, const BYTE* data, size_t n) {
    const wstring fresh = path + L".new";
    HANDLE h = CreateFileW(fresh.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) return false;
    bool ok = true;
    size_t at = 0;
    while (ok && at < n) {
        DWORD put = 0;
        const DWORD want = static_cast<DWORD>(n - at > (1u << 20) ? (1u << 20) : n - at);
        ok = WriteFile(h, data + at, want, &put, nullptr) && put > 0;
        at += put;
    }
    ok = ok && FlushFileBuffers(h);
    DWORD error = GetLastError();
    CloseHandle(h);
    if (ok) {
        if (g_written_beside) g_written_beside(fresh);
        const DWORD attr = GetFileAttributesW(path.c_str());
        if (attr != INVALID_FILE_ATTRIBUTES && (attr & FILE_ATTRIBUTE_READONLY)) SetFileAttributesW(path.c_str(), attr & ~static_cast<DWORD>(FILE_ATTRIBUTE_READONLY));
        for (int tries = 0;; ++tries) {
            ok = MoveFileExW(fresh.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != 0;
            if (ok) break;
            error = GetLastError();
            if (tries >= 5 || (error != ERROR_ACCESS_DENIED && error != ERROR_SHARING_VIOLATION && error != ERROR_LOCK_VIOLATION)) break;
            Sleep(200);
        }
    }
    if (!ok) DeleteFileW(fresh.c_str());
    SetLastError(error);
    return ok;
}
inline bool Gone(const wstring& path) {
    const DWORD attr = GetFileAttributesW(path.c_str());
    if (attr == INVALID_FILE_ATTRIBUTES) return true;
    if (attr & FILE_ATTRIBUTE_DIRECTORY) return false;
    if (attr & FILE_ATTRIBUTE_READONLY) SetFileAttributesW(path.c_str(), attr & ~static_cast<DWORD>(FILE_ATTRIBUTE_READONLY));
    return DeleteFileW(path.c_str()) != 0;
}
inline size_t FindBytes(const BYTE* hay, size_t n, const char* needle, size_t from = 0) {
    const size_t m = strlen(needle);
    if (!m || n < m) return static_cast<size_t>(-1);
    for (size_t i = from; i + m <= n; ++i)
        if (hay[i] == static_cast<BYTE>(needle[0]) && !memcmp(hay + i, needle, m)) return i;
    return static_cast<size_t>(-1);
}

inline vector<wstring> VdfValues(const string& text, const char* key) {
    vector<wstring> found;
    const string quoted = string("\"") + key + "\"";
    for (size_t at = 0; (at = text.find(quoted, at)) != string::npos;) {
        at += quoted.size();
        size_t open = at;
        while (open < text.size() && (text[open] == ' ' || text[open] == '\t')) ++open;
        if (open >= text.size() || text[open] != '"') continue;
        string value;
        size_t i = open + 1;
        for (; i < text.size() && text[i] != '"' && text[i] != '\n'; ++i) {
            if (text[i] == '\\' && i + 1 < text.size()) ++i;
            value += text[i];
        }
        if (i < text.size() && text[i] == '"' && !value.empty()) found.push_back(Wide(value));
        at = i;
    }
    return found;
}
inline string TextOf(const wstring& path) {
    Bytes b;
    if (!ReadWhole(path, &b, 8u << 20)) return "";
    return string(reinterpret_cast<const char*>(b.data()), b.size());
}
inline bool GameIn(const wstring& folder) { return IsFile(Join(folder, kGameExe)); }
inline bool FindGame(const Env& e, wstring* dir) {
    vector<wstring> libraries;
    auto add = [&](wstring lib) {
        for (wchar_t& c : lib)
            if (c == L'/') c = L'\\';
        while (lib.size() > 3 && lib.back() == L'\\') lib.pop_back();
        for (const wstring& have : libraries)
            if (Lower(have) == Lower(lib)) return;
        if (!lib.empty()) libraries.push_back(lib);
    };
    for (const wstring& root : e.steam) {
        add(root);
        for (const wchar_t* list : {L"steamapps\\libraryfolders.vdf", L"config\\libraryfolders.vdf"})
            for (const wstring& path : VdfValues(TextOf(Join(root, list)), "path")) add(path);
    }
    for (const wstring& lib : libraries) {
        if (!IsDir(lib)) continue;
        const wstring apps = Join(lib, L"steamapps");
        vector<wstring> names = VdfValues(TextOf(Join(apps, wstring(L"appmanifest_") + kSteamApp + L".acf")), "installdir");
        names.push_back(kGameFolder);
        for (const wstring& name : names) {
            if (name.find_first_of(L"\\/:") != wstring::npos || name == L"." || name == L"..") continue;
            const wstring folder = Join(Join(apps, L"common"), name);
            if (GameIn(folder)) return *dir = folder, true;
        }
    }
    return false;
}

struct ExeFacts {
    bool ok = false;
    DWORD stamp = 0, image_size = 0, entry = 0;
};
inline ExeFacts ReadExe(const wstring& path) {
    ExeFacts f;
    HANDLE h = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) return f;
    BYTE head[4096];
    DWORD got = 0;
    if (ReadFile(h, head, sizeof(head), &got, nullptr) && got >= sizeof(IMAGE_DOS_HEADER)) {
        IMAGE_DOS_HEADER dos;
        memcpy(&dos, head, sizeof(dos));
        if (dos.e_magic == IMAGE_DOS_SIGNATURE && dos.e_lfanew > 0 && static_cast<size_t>(dos.e_lfanew) + sizeof(IMAGE_NT_HEADERS64) <= got) {
            IMAGE_NT_HEADERS64 nt;
            memcpy(&nt, head + dos.e_lfanew, sizeof(nt));
            if (nt.Signature == IMAGE_NT_SIGNATURE && nt.OptionalHeader.Magic == IMAGE_NT_OPTIONAL_HDR64_MAGIC)
                f.ok = true, f.stamp = nt.FileHeader.TimeDateStamp, f.image_size = nt.OptionalHeader.SizeOfImage, f.entry = nt.OptionalHeader.AddressOfEntryPoint;
        }
    }
    CloseHandle(h);
    return f;
}
inline const ds2coop::KnownBuild* KnownGame(const ExeFacts& f) {
    if (!f.ok) return nullptr;
    for (const ds2coop::KnownBuild& k : ds2coop::kRealBuilds)
        if (k.stamp == f.stamp && k.image_size == f.image_size && k.entry_rva == f.entry) return &k;
    return nullptr;
}
inline uint64_t BuiltNumber(const string& built) {
    static const char* const months[] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};
    char name[4] = {};
    int day = 0, year = 0, h = 0, m = 0, s = 0;
    if (sscanf_s(built.c_str(), "%3s %d %d %d:%d:%d", name, static_cast<unsigned>(sizeof(name)), &day, &year, &h, &m, &s) != 6) return 0;
    for (int i = 0; i < 12; ++i)
        if (!strcmp(name, months[i]))
            return ((((static_cast<uint64_t>(year) * 100 + static_cast<uint64_t>(i + 1)) * 100 + static_cast<uint64_t>(day)) * 100 + static_cast<uint64_t>(h)) * 100 + static_cast<uint64_t>(m)) * 100 + static_cast<uint64_t>(s);
    return 0;
}
enum class ModState { None, Same, Older, Newer, Foreign, Unreadable };
struct ModFacts {
    ModState state = ModState::None;
    string build, built;
};
inline bool ReadTag(const BYTE* data, size_t n, string* build, string* built) {
    const size_t at = FindBytes(data, n, kTagStart);
    if (at == static_cast<size_t>(-1)) return false;
    string part[2];
    size_t i = at + strlen(kTagStart);
    for (int k = 0; k < 2; ++k, ++i) {
        for (; i < n && data[i] != '|'; ++i) {
            if (data[i] < 0x20 || data[i] > 0x7E || part[k].size() >= 48) return false;
            part[k] += static_cast<char>(data[i]);
        }
        if (i >= n || part[k].empty()) return false;
    }
    return *build = part[0], *built = part[1], true;
}
inline ModFacts ReadMod(const wstring& game, const Payload& p) {
    ModFacts m;
    const wstring path = Join(game, kModFile);
    if (!Exists(path)) return m;
    Bytes b;
    if (!IsFile(path) || !ReadWhole(path, &b, 128u << 20)) return m.state = ModState::Unreadable, m;
    if (FindBytes(b.data(), b.size(), kMarker) == static_cast<size_t>(-1)) return m.state = ModState::Foreign, m;
    ReadTag(b.data(), b.size(), &m.build, &m.built);
    if (b.size() == p.dll_size && !memcmp(b.data(), p.dll, p.dll_size)) return m.state = ModState::Same, m;
    const uint64_t mine = BuiltNumber(p.built), theirs = BuiltNumber(m.built);
    m.state = mine && theirs > mine ? ModState::Newer : ModState::Older;
    return m;
}

inline uint64_t NameHash(uint64_t salt, const wstring& name) {
    uint64_t h = 1469598103934665603ull ^ salt;
    for (wchar_t c : name) {
        if (c >= L'a' && c <= L'z') c = static_cast<wchar_t>(c - 32);
        h = (h ^ static_cast<uint64_t>(c & 0xFF)) * 1099511628211ull;
        h = (h ^ static_cast<uint64_t>(c >> 8)) * 1099511628211ull;
    }
    return h ? h : 1;
}
struct Role {
    bool host = false;
    bool address_changed = false;
    bool same_network = true;
};
inline Role RoleOf(const Env& e, const Payload& p) {
    Role r;
    if (p.release) return r;
    const uint32_t host = static_cast<uint32_t>(p.host[0]) << 24 | static_cast<uint32_t>(p.host[1]) << 16 | static_cast<uint32_t>(p.host[2]) << 8 | p.host[3];
    bool has = false, beside = false;
    for (uint32_t a : e.addresses) has = has || a == host, beside = beside || ((a ^ host) & 0xFFFFFF00u) == 0;
    const bool named = p.name_hash && NameHash(p.name_salt, e.computer) == p.name_hash;
    r.host = has || named;
    r.address_changed = named && !has;
    r.same_network = beside || e.addresses.empty();
    return r;
}

inline string CoopFor(const Payload& p, const Role& r) { return p.release ? string(kCoopMenu) : CoopText(r.host, p.host); }

constexpr wchar_t kSetupName[] = L"setup.exe", kUninstallName[] = L"uninstall.exe", kGetLogName[] = L"get-log.exe";
constexpr char kProgramMark[] = "DS2COOP-SETUP-PROGRAM-1";
enum class Part { Setup, Uninstall, GetLog };
inline wstring NameOf(const wstring& path) {
    const size_t slash = path.find_last_of(L"\\/");
    return slash == wstring::npos ? path : path.substr(slash + 1);
}
inline wstring FolderOf(const wstring& path) {
    const size_t slash = path.find_last_of(L"\\/");
    return slash == wstring::npos ? L"" : path.substr(0, slash);
}
inline Part PartOf(const wstring& self) {
    const wstring name = Lower(NameOf(self));
    if (!name.compare(0, 9, L"uninstall")) return Part::Uninstall;
    if (!name.compare(0, 7, L"get-log")) return Part::GetLog;
    return Part::Setup;
}
inline bool Inside(const wstring& folder, const wstring& path) {
    wstring in = Lower(folder), what = Lower(path);
    for (wstring* s : {&in, &what})
        for (wchar_t& c : *s)
            if (c == L'/') c = L'\\';
    while (!in.empty() && in.back() == L'\\') in.pop_back();
    return !in.empty() && what.size() > in.size() + 1 && !what.compare(0, in.size(), in) && what[in.size()] == L'\\';
}
inline bool OurProgram(const wstring& path) {
    Bytes b;
    return IsFile(path) && ReadWhole(path, &b, 256u << 20) && FindBytes(b.data(), b.size(), kProgramMark) != static_cast<size_t>(-1);
}

struct Look {
    bool game = false;
    wstring dir;
    bool known = false;
    string version;
    bool running = false;
    ModFacts mod;
    bool logs = false;
    bool coop_fits = false;
    bool un_beside = false;
    bool log_beside = false;
    Role role;
};
inline bool ModIsOurs(ModState s) { return s == ModState::Same || s == ModState::Older || s == ModState::Newer; }
inline Look Inspect(const Env& e, const Payload& p, const wstring* chosen) {
    Look l;
    l.role = RoleOf(e, p);
    if (!e.self.empty()) {
        l.un_beside = PartOf(e.self) == Part::Uninstall || OurProgram(Join(FolderOf(e.self), kUninstallName));
        l.log_beside = PartOf(e.self) == Part::GetLog || OurProgram(Join(FolderOf(e.self), kGetLogName));
    }
    if (chosen && GameIn(*chosen)) l.game = true, l.dir = *chosen;
    else l.game = FindGame(e, &l.dir);
    if (!l.game) return l;
    if (const ds2coop::KnownBuild* k = KnownGame(ReadExe(Join(l.dir, kGameExe)))) l.known = true, l.version = k->version;
    l.running = e.game_runs && e.game_runs();
    l.mod = ReadMod(l.dir, p);
    l.coop_fits = TextOf(Join(Join(l.dir, kModDir), kCoopFile)) == CoopFor(p, l.role);
    for (const wchar_t* name : kLogs) l.logs = l.logs || IsFile(Join(Join(l.dir, kModDir), name));
    return l;
}

struct Backup {
    bool ok = false;
    bool none = false;
    wstring dir;
    int files = 0;
    uint64_t bytes = 0;
    int links = 0;
    int shared = 0;
    wstring problem;
};
struct Tree {
    vector<wstring> dirs, files;
    uint64_t bytes = 0;
    int links = 0;
    bool whole = true;
};
inline uint64_t FreeSpace(const Env& e, const wstring& folder) {
    if (e.free_space) return e.free_space(folder);
    ULARGE_INTEGER room = {};
    return GetDiskFreeSpaceExW(folder.c_str(), &room, nullptr, nullptr) ? room.QuadPart : ~0ull;
}
inline bool IsLink(DWORD attributes, DWORD kind) { return (attributes & FILE_ATTRIBUTE_REPARSE_POINT) && IsReparseTagNameSurrogate(kind); }
inline wstring Megabytes(uint64_t bytes) { return std::to_wstring((bytes + (1u << 20) - 1) >> 20) + L" MB"; }
inline void ListTree(const wstring& root, const wstring& inside, Tree* t, int depth = 0) {
    if (depth > 24) return void(t->whole = false);
    WIN32_FIND_DATAW d;
    HANDLE h = FindFirstFileW(Join(Join(root, inside), L"*").c_str(), &d);
    if (h == INVALID_HANDLE_VALUE) return void(t->whole = t->whole && GetLastError() == ERROR_FILE_NOT_FOUND);
    do {
        if (!wcscmp(d.cFileName, L".") || !wcscmp(d.cFileName, L"..")) continue;
        const wstring rel = inside.empty() ? wstring(d.cFileName) : inside + L"\\" + d.cFileName;
        if (IsLink(d.dwFileAttributes, d.dwReserved0)) ++t->links;
        else if (d.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) t->dirs.push_back(rel), ListTree(root, rel, t, depth + 1);
        else t->files.push_back(rel), t->bytes += static_cast<uint64_t>(d.nFileSizeHigh) << 32 | d.nFileSizeLow;
    } while (FindNextFileW(h, &d));
    t->whole = t->whole && GetLastError() == ERROR_NO_MORE_FILES;
    FindClose(h);
}
inline bool SameFiles(const wstring& a, const wstring& b) {
    HANDLE f = CreateFileW(a.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_FLAG_SEQUENTIAL_SCAN, nullptr);
    HANDLE g = CreateFileW(b.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_FLAG_SEQUENTIAL_SCAN, nullptr);
    bool same = f != INVALID_HANDLE_VALUE && g != INVALID_HANDLE_VALUE;
    static thread_local BYTE one[1 << 16], two[1 << 16];
    while (same) {
        DWORD n = 0, m = 0;
        same = ReadFile(f, one, sizeof(one), &n, nullptr) && ReadFile(g, two, sizeof(two), &m, nullptr) && n == m && !memcmp(one, two, n);
        if (!n) break;
    }
    if (f != INVALID_HANDLE_VALUE) CloseHandle(f);
    if (g != INVALID_HANDLE_VALUE) CloseHandle(g);
    return same;
}
inline void Unmake(const wstring& root, const Tree& made) {
    for (const wstring& f : made.files) Gone(Join(root, f));
    for (size_t i = made.dirs.size(); i-- > 0;) RemoveDirectoryW(Join(root, made.dirs[i]).c_str());
    RemoveDirectoryW(root.c_str());
}
inline wstring Stamp(const SYSTEMTIME& t, bool for_folder) {
    wchar_t text[40];
    swprintf_s(text, for_folder ? L"%04u-%02u-%02u_%02u%02u%02u" : L"%04u-%02u-%02u %02u%02u", t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond);
    return text;
}
inline Backup BackUpSaves(const Env& e, const Progress& say) {
    Backup b;
    vector<wstring> from;
    for (const wstring& docs : {e.documents, e.user_documents}) {
        if (docs.empty()) continue;
        const wstring saves = Join(docs, kGameFolder);
        bool have = false;
        for (const wstring& f : from) have = have || Lower(f) == Lower(saves);
        if (!have && IsDir(saves)) from.push_back(saves);
    }
    if (from.empty()) return b.ok = b.none = true, b;
    const wstring home = Join(e.documents.empty() ? e.user_documents : e.documents, kBackupsDir);
    wstring to = Join(home, Stamp(e.now, true));
    for (int n = 2; Exists(to) && n < 100; ++n) to = Join(home, Stamp(e.now, true) + L"-" + std::to_wstring(n));
    const wstring& documents = e.documents.empty() ? e.user_documents : e.documents;
    if (!CreateDirectoryW(home.c_str(), nullptr) && GetLastError() != ERROR_ALREADY_EXISTS) {
        const DWORD why = GetLastError();
        return b.problem = L"The folder for the copies could not be made: " + WhyMaking(why, documents) + L".", b;
    }
    if (!CreateDirectoryW(to.c_str(), nullptr)) {
        const DWORD why = GetLastError();
        return b.problem = L"The folder for the copies could not be made: " + WhyMaking(why, home) + L".", b;
    }
    for (size_t i = 0; i < from.size(); ++i) {
        Tree t, made;
        ListTree(from[i], L"", &t);
        const wstring target = Join(to, i ? wstring(kGameFolder) + L" (" + std::to_wstring(i + 1) + L")" : wstring(kGameFolder));
        auto fail = [&](const wstring& why) {
            Unmake(target, made);
            if (!i) RemoveDirectoryW(to.c_str());
            b.problem = why;
            return b;
        };
        if (!t.whole) return fail(L"The save folder could not be read completely.");
        if (t.files.empty() && t.links) return fail(L"The save folder could not be read completely.");
        if (FreeSpace(e, to) < t.bytes + (64ull << 20))
            return fail(L"There is not enough room on the disk for a copy of your saves (" + Megabytes(t.bytes) + L" are needed, and a little to spare).");
        if (!CreateDirectoryW(target.c_str(), nullptr)) {
            const DWORD why = GetLastError();
            return fail(L"The folder for the copies could not be made: " + WhyMaking(why, to) + L".");
        }
        for (const wstring& d : t.dirs) {
            if (!CreateDirectoryW(Join(target, d).c_str(), nullptr)) {
                const DWORD why = GetLastError();
                return fail(L"The folder for the copies could not be made: " + WhyMaking(why, target) + L".");
            }
            made.dirs.push_back(d);
        }
        for (const wstring& f : t.files) {
            made.files.push_back(f);
            if (!CopyFileW(Join(from[i], f).c_str(), Join(target, f).c_str(), TRUE)) {
                const DWORD why = GetLastError();
                return fail(L"A save file could not be copied: " + (Exists(Join(from[i], f)) ? WhyMaking(why, target) : Why(why)) + L".");
            }
            if (e.copied) e.copied(Join(target, f));
            ++b.files;
            if (say && b.files % 8 == 0) say(1, L"Copying your saves: " + std::to_wstring(b.files) + L" files");
        }
        for (const wstring& f : t.files) {
            if (!SameFiles(Join(from[i], f), Join(target, f))) return fail(L"A copied save file is not the same as the original (did the game or Steam change it just now?).");
            WIN32_FILE_ATTRIBUTE_DATA info;
            if (GetFileAttributesExW(Join(target, f).c_str(), GetFileExInfoStandard, &info)) b.bytes += static_cast<uint64_t>(info.nFileSizeHigh) << 32 | info.nFileSizeLow;
        }
        b.links += t.links;
    }
    const string done = b.links ? "A copy of the saves: " + std::to_string(b.files) + " files, each compared with its original byte for byte. NOT in it: what lies behind " +
                                      std::to_string(b.links) + (b.links == 1 ? " link" : " links") + " to other folders inside the save folder (links are not followed).\r\n"
                                : "A complete copy of the saves: " + std::to_string(b.files) + " files, each compared with its original byte for byte.\r\n";
    WriteWhole(Join(to, kCopyDone), reinterpret_cast<const BYTE*>(done.data()), done.size());
    b.ok = true, b.dir = to;
    b.shared = ds2coop::ShareWithBefore(home, to).files;
    return b;
}

struct Outcome {
    bool ok = false;
    int step = -1;
    wstring title;
    vector<wstring> lines;
    Backup backup;
    Role role;
    wstring file;
    wstring self;
};
struct Before {
    bool dir = false, dll = false, coop = false;
    Bytes dll_bytes, coop_bytes;
};
inline wstring ModPath(const wstring& game) { return Join(game, kModFile); }
inline wstring CoopPath(const wstring& game) { return Join(Join(game, kModDir), kCoopFile); }
inline bool Holds(const wstring& path, const Bytes& want) {
    Bytes b;
    return ReadWhole(path, &b, 128u << 20) && b == want;
}
inline bool PutBack(const wstring& game, const Before& was) {
    bool ok = true;
    ok = (was.dll ? Holds(ModPath(game), was.dll_bytes) || WriteWhole(ModPath(game), was.dll_bytes.data(), was.dll_bytes.size()) : Gone(ModPath(game))) && ok;
    ok = (was.coop ? Holds(CoopPath(game), was.coop_bytes) || WriteWhole(CoopPath(game), was.coop_bytes.data(), was.coop_bytes.size()) : Gone(CoopPath(game))) && ok;
    if (!was.dir) RemoveDirectoryW(Join(game, kModDir).c_str());
    return ok;
}
inline bool IsPayload(const wstring& path, const Payload& p) {
    Bytes b;
    return ReadWhole(path, &b, 128u << 20) && b.size() == p.dll_size && !memcmp(b.data(), p.dll, p.dll_size);
}
inline Outcome Fail(Outcome o, const wstring& title, std::initializer_list<wstring> lines) {
    o.ok = false, o.title = title, o.lines.assign(lines);
    return o;
}
inline wstring RoleLine(const Role&) { return L"Any player can host or join: you choose in the game, under Multiplayer."; }

inline wstring OutOfZip(const Env& e) {
    if (PartOf(e.self) != Part::Setup || !Inside(e.temp, e.self)) return L"";
    const wstring in = Lower(FolderOf(e.self).substr(e.temp.size()));
    wstring kind = L"compressed";
    for (const wchar_t* k : {L".zip", L".rar", L".7z", L".tar"})
        for (size_t at = in.find(k), n = wcslen(k); at != wstring::npos; at = in.find(k, at + 1))
            if (at + n == in.size() || wcschr(L".\\/", in[at + n])) kind = k;
    return L"Run setup.exe outside of the " + kind + L" folder.\n\nDrag it out first, for example to your Desktop, and open it there.";
}

constexpr wchar_t kNowUninstall[] = L"This file is now uninstall.exe, and get-log.exe is beside it.";
constexpr wchar_t kSetupAgain[] = L"This file is setup.exe again.", kSetupAgainLogGone[] = L"This file is setup.exe again, and get-log.exe was taken away.";
struct Turn {
    bool done = false;
    bool log = false;
    wstring self;
};
inline bool SameBytes(const wstring& a, const wstring& b) {
    Bytes one, two;
    return ReadWhole(a, &one, 256u << 20) && ReadWhole(b, &two, 256u << 20) && one == two;
}
inline void Writable(const wstring& path) {
    const DWORD attr = GetFileAttributesW(path.c_str());
    if (attr != INVALID_FILE_ATTRIBUTES && (attr & FILE_ATTRIBUTE_READONLY)) SetFileAttributesW(path.c_str(), attr & ~static_cast<DWORD>(FILE_ATTRIBUTE_READONLY));
}
inline bool Busy(DWORD error) { return error == ERROR_ACCESS_DENIED || error == ERROR_SHARING_VIOLATION || error == ERROR_LOCK_VIOLATION; }
inline bool MoveOver(const wstring& from, const wstring& to) {
    for (int tries = 0;; ++tries) {
        if (MoveFileExW(from.c_str(), to.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) return true;
        const DWORD error = GetLastError();
        if (tries >= 5 || !Busy(error)) return SetLastError(error), false;
        Sleep(200);
    }
}
inline Turn BecomeUninstall(const Env& e) {
    Turn t;
    if (e.self.empty() || PartOf(e.self) != Part::Setup || !IsFile(e.self) || Inside(e.temp, e.self)) return t;
    const wstring folder = FolderOf(e.self), un = Join(folder, kUninstallName), log = Join(folder, kGetLogName), fresh = log + L".new";
    if ((Exists(un) && !OurProgram(un)) || (Exists(log) && !OurProgram(log)) || (Exists(fresh) && !OurProgram(fresh))) return t;
    const bool had_log = Exists(log);
    if (!had_log || !SameBytes(e.self, log)) {
        Writable(fresh);
        bool made = CopyFileW(e.self.c_str(), fresh.c_str(), FALSE) && SameBytes(e.self, fresh);
        if (made) {
            if (had_log) Writable(log);
            made = MoveOver(fresh, log);
            if (!made && had_log && Busy(GetLastError())) made = OurProgram(log);
        }
        Gone(fresh);
        if (!made) return t;
    }
    if (Exists(un)) Writable(un);
    if (!MoveOver(e.self, un)) {
        if (!had_log) Gone(log);
        return t;
    }
    t.done = true, t.log = true, t.self = un;
    return t;
}
inline Turn BecomeSetup(const Env& e) {
    Turn t;
    if (e.self.empty() || PartOf(e.self) != Part::Uninstall || !IsFile(e.self)) return t;
    const wstring folder = FolderOf(e.self), setup = Join(folder, kSetupName), log = Join(folder, kGetLogName);
    if (Exists(setup) || !MoveFileExW(e.self.c_str(), setup.c_str(), MOVEFILE_WRITE_THROUGH)) return t;
    t.done = true, t.self = setup;
    t.log = OurProgram(log) && Gone(log);
    return t;
}

inline Outcome Install(const Env& e, const Payload& p, const wstring& game, const Progress& say) {
    Outcome o;
    o.role = RoleOf(e, p);
    o.step = 0;
    const wchar_t* const nothing = L"NOTHING WAS INSTALLED";
    if (say) say(0, L"Checking the game");
    if (!GameIn(game)) return Fail(o, nothing, {L"The game folder is not there any more."});
    if (!KnownGame(ReadExe(Join(game, kGameExe)))) return Fail(o, nothing, {L"This is another version of the game than this mod build was made for.", L"Nothing was changed."});
    if (e.game_runs && e.game_runs()) return Fail(o, nothing, {L"The game is running. Close it, then try again.", L"Nothing was changed."});
    const ModFacts mod = ReadMod(game, p);
    if (mod.state == ModState::Foreign) return Fail(o, nothing, {L"The game folder already has a winhttp.dll from another mod.", L"This installer never touches other mods' files. Nothing was changed."});
    if (mod.state == ModState::Unreadable) return Fail(o, nothing, {L"The winhttp.dll in the game folder could not be read: " + Why(GetLastError()) + L".", L"Nothing was changed."});

    o.step = 1;
    if (say) say(1, L"Copying your saves to a safe place");
    o.backup = BackUpSaves(e, say);
    if (!o.backup.ok) return Fail(o, nothing, {L"Your saves could not be copied to a safe place first, so the mod was not put in.", o.backup.problem, L"Nothing in the game folder was changed."});

    o.step = 2;
    if (say) say(2, L"Putting the mod in");
    Before was;
    was.dir = IsDir(Join(game, kModDir));
    was.dll = mod.state != ModState::None;
    if (was.dll && !ReadWhole(ModPath(game), &was.dll_bytes, 128u << 20)) return Fail(o, nothing, {L"The mod file that is installed now could not be read: " + Why(GetLastError()) + L".", L"Nothing was changed."});
    was.coop = IsFile(CoopPath(game));
    if (was.coop && !ReadWhole(CoopPath(game), &was.coop_bytes, 1u << 20)) return Fail(o, nothing, {L"The mod's settings file could not be read: " + Why(GetLastError()) + L".", L"Nothing was changed."});
    auto undo = [&](const wstring& what, const wstring& why) {
        const bool back = PutBack(game, was);
        return Fail(o, nothing, {what + (why.empty() ? L"" : L": " + why) + L".",
                                 back ? L"Everything in the game folder was put back as it was." : L"Putting things back failed too: look into the game folder for winhttp.dll and the ds2coop folder."});
    };
    if (!CreateDirectoryW(Join(game, kModDir).c_str(), nullptr) && GetLastError() != ERROR_ALREADY_EXISTS) {
        const DWORD why = GetLastError();
        return undo(L"The mod's folder could not be made in the game folder", WhyMaking(why, game));
    }
    const string coop = CoopFor(p, o.role);
    const bool coop_fit = was.coop && was.coop_bytes.size() == coop.size() && !memcmp(was.coop_bytes.data(), coop.data(), coop.size());
    if (!WriteWhole(CoopPath(game), reinterpret_cast<const BYTE*>(coop.data()), coop.size())) {
        const DWORD why = GetLastError();
        return undo(L"The mod's settings file could not be written", WhyMaking(why, Join(game, kModDir)));
    }
    if (!WriteWhole(ModPath(game), p.dll, p.dll_size)) {
        const DWORD why = GetLastError();
        return undo(L"The mod file could not be written into the game folder", WhyMaking(why, game));
    }

    o.step = 3;
    if (say) say(3, L"Making sure Windows keeps the file");
    for (int i = 0; i < 3; ++i) {
        if (i && e.wait) e.wait(i == 1 ? 1500 : 2500);
        if (e.after_write) e.after_write(i);
        if (!IsPayload(ModPath(game), p)) {
            const bool back = PutBack(game, was);
            return Fail(o, nothing, {L"The mod file was gone or changed right after it was written. A security program on this PC has probably taken it.",
                                     L"Do not switch your antivirus off. Send what it said to contact.pawelpl101@gmail.com.",
                                     back ? L"Everything in the game folder was put back as it was." : L"Putting things back failed too: look into the game folder for winhttp.dll and the ds2coop folder."});
        }
    }
    o.ok = true, o.step = 4;
    o.title = mod.state == ModState::Older || (mod.state == ModState::Same && !coop_fit) ? L"UPDATED" : mod.state == ModState::Same ? L"INSTALLED AGAIN" : L"INSTALLED";
    if (!p.release) o.lines.push_back(RoleLine(o.role));
    if (mod.state == ModState::Newer) o.lines.push_back(L"The build that was installed before was a newer one than this file's.");
    if (o.backup.none) o.lines.push_back(L"No saves were found on this PC, so there was nothing to copy.");
    else o.lines.push_back(L"Your saves were copied first (" + std::to_wstring(o.backup.files) + L" files). The copy is in Documents, in \"" + kBackupsDir + L"\".");
    if (o.backup.links) o.lines.push_back(L"Links to other folders inside the saves were not copied.");
    if (const Turn turn = BecomeUninstall(e); turn.done) o.self = turn.self, o.lines.push_back(kNowUninstall);
    return o;
}

inline Outcome Remove(const Env& e, const Payload& p, const wstring& game) {
    Outcome o;
    const wchar_t* const nothing = L"NOTHING WAS REMOVED";
    if (!IsDir(game)) return Fail(o, nothing, {L"The game folder is not there any more."});
    if (e.game_runs && e.game_runs()) return Fail(o, nothing, {L"The game is running. Close it, then try again."});
    const ModFacts mod = ReadMod(game, p);
    if (mod.state == ModState::Foreign || mod.state == ModState::Unreadable)
        return Fail(o, nothing, {L"The winhttp.dll in the game folder is not this mod's (or cannot be read).", L"This installer never touches other mods' files."});
    if (mod.state != ModState::None && !Gone(ModPath(game))) return Fail(o, nothing, {L"The mod file could not be taken out: " + Why(GetLastError()) + L".", L"The mod is still installed."});
    const bool coop = Gone(CoopPath(game));
    Gone(CoopPath(game) + L".new"), Gone(ModPath(game) + L".new");
    RemoveDirectoryW(Join(game, kModDir).c_str());
    o.ok = true, o.title = mod.state == ModState::None ? L"IT WAS NOT INSTALLED" : L"REMOVED";
    o.lines.push_back(mod.state == ModState::None ? L"There was no mod file in the game folder." : L"The game is as it was before the mod.");
    if (!coop) o.lines.push_back(L"The mod's settings file could not be taken out (it does nothing without the mod).");
    o.lines.push_back(L"Your saves and their copies were not touched.");
    if (IsDir(Join(game, kModDir))) o.lines.push_back(L"The mod's logs stay in the game folder (ds2coop).");
    if (const Turn turn = BecomeSetup(e); turn.done) o.self = turn.self, o.lines.push_back(turn.log ? kSetupAgainLogGone : kSetupAgain);
    return o;
}

inline Outcome NothingToRemove(const Env& e) {
    Outcome o;
    o.ok = true, o.title = L"IT WAS NOT INSTALLED";
    o.lines.push_back(L"There was no mod file in the game folder.");
    if (const Turn turn = BecomeSetup(e); turn.done) o.self = turn.self, o.lines.push_back(turn.log ? kSetupAgainLogGone : kSetupAgain);
    return o;
}

enum class LogRead { No, Whole, Cut, TooLong };
inline LogRead ReadLog(const wstring& path, size_t room, bool may_cut, string* out) {
    out->clear();
    HANDLE h = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING, FILE_FLAG_SEQUENTIAL_SCAN, nullptr);
    if (h == INVALID_HANDLE_VALUE) return LogRead::No;
    LARGE_INTEGER whole = {};
    const uint64_t size = GetFileSizeEx(h, &whole) && whole.QuadPart > 0 ? static_cast<uint64_t>(whole.QuadPart) : 0;
    auto read = [&](uint64_t from, uint64_t n, string* to) {
        LARGE_INTEGER at;
        at.QuadPart = static_cast<LONGLONG>(from);
        if (!SetFilePointerEx(h, at, nullptr, FILE_BEGIN)) return false;
        const size_t start = to->size();
        to->resize(start + static_cast<size_t>(n));
        size_t have = 0;
        while (have < n) {
            DWORD got = 0;
            const DWORD want = static_cast<DWORD>(n - have > (1u << 20) ? (1u << 20) : n - have);
            if (!ReadFile(h, &(*to)[start + have], want, &got, nullptr) || !got) break;
            have += got;
        }
        to->resize(start + have);
        return have == n;
    };
    LogRead result = LogRead::No;
    if (!size) {
    } else if (size <= room) {
        if (read(0, size, out)) result = LogRead::Whole;
    } else if (!may_cut || room < (64u << 10)) {
        result = LogRead::TooLong;
    } else {
        const size_t head_room = room / 8, fault_room = room / 32, tail_room = room - head_room - fault_room - 512;
        string head, tail, faults, line;
        uint64_t more_faults = 0;
        bool ok = read(0, head_room, &head) && read(size - tail_room, tail_room, &tail);
        if (const size_t last = head.rfind('\n'); last != string::npos) head.resize(last + 1);
        const size_t first = tail.find('\n');
        const size_t cut = first == string::npos ? 0 : first + 1;
        const uint64_t middle_from = head.size(), middle_to = size - tail_room + cut;
        tail.erase(0, cut);
        for (uint64_t at = middle_from; ok && at < middle_to;) {
            string piece;
            const uint64_t n = middle_to - at > (1u << 20) ? (1u << 20) : middle_to - at;
            ok = read(at, n, &piece);
            at += n;
            for (size_t i = 0; i < piece.size();) {
                const size_t end = piece.find('\n', i);
                if (end == string::npos) {
                    if (line.size() < 4096) line.append(piece, i, string::npos);
                    break;
                }
                if (line.size() < 4096) line.append(piece, i, end + 1 - i);
                if (line.find("  FAULT ") != string::npos) {
                    if (line.size() <= 4096 && faults.size() + line.size() <= fault_room) faults += line;
                    else ++more_faults;
                }
                line.clear();
                i = end + 1;
            }
        }
        if (ok) {
            *out = head + "===== left out here: " + std::to_string((middle_to - middle_from + (1u << 20) - 1) >> 20) + " MB from the middle of this log (the game ran for a long time). Every line of it that names a FAULT follows. =====\r\n" + faults;
            if (more_faults) *out += "===== " + std::to_string(more_faults) + " more such lines did not fit. =====\r\n";
            *out += "===== the log goes on here, to its end =====\r\n" + tail;
            result = LogRead::Cut;
        }
    }
    CloseHandle(h);
    if (result != LogRead::Whole && result != LogRead::Cut) out->clear();
    return result;
}
inline Outcome GetLog(const Env& e, const wstring& game) {
    Outcome o;
    constexpr size_t kMost = 8u << 20;
    string all;
    int found = 0;
    for (size_t i = 0; i < sizeof(kLogs) / sizeof(kLogs[0]); ++i) {
        string text;
        const LogRead got = ReadLog(Join(Join(game, kModDir), kLogs[i]), kMost > all.size() ? kMost - all.size() : 0, !found, &text);
        if (got == LogRead::TooLong) break;
        if (got == LogRead::No) continue;
        all += "===== ";
        for (const wchar_t* c = kLogs[i]; *c; ++c) all += static_cast<char>(*c);
        all += i ? " (an earlier start of the game) =====\r\n" : " (the newest) =====\r\n";
        all += text + "\r\n";
        ++found;
    }
    if (!found) return Fail(o, L"THERE IS NO LOG YET", {L"The mod writes its log when the game runs with it.", L"Start the game once, then come back."});
    if (e.desktop.empty() || !IsDir(e.desktop)) return Fail(o, L"NO LOG WAS MADE", {L"The Desktop folder was not found on this PC."});
    wstring path = Join(e.desktop, L"Death Stranding 2 Multiplayer log " + Stamp(e.now, false) + L".txt");
    for (int n = 2; Exists(path) && n < 100; ++n) path = Join(e.desktop, L"Death Stranding 2 Multiplayer log " + Stamp(e.now, false) + L" (" + std::to_wstring(n) + L").txt");
    if (!WriteWhole(path, reinterpret_cast<const BYTE*>(all.data()), all.size())) {
        const DWORD why = GetLastError();
        return Fail(o, L"NO LOG WAS MADE", {L"The file could not be written on the Desktop: " + WhyMaking(why, e.desktop) + L"."});
    }
    o.ok = true, o.title = L"THE LOG IS ON YOUR DESKTOP", o.file = path;
    const size_t slash = path.find_last_of(L'\\');
    o.lines.push_back(path.substr(slash == wstring::npos ? 0 : slash + 1));
    o.lines.push_back(L"Need help? Send that file to contact.pawelpl101@gmail.com.");
    return o;
}

}
