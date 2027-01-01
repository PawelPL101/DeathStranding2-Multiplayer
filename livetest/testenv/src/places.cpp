// Copyright (C) 2026 TrollTaylor and contributors, GPL-3.0. Stranded Together 2.
// Includes code from Stranded Together 2 by TrollTaylor, https://github.com/TrollTaylor/stranded-together-2 (changed for Death Stranding 2: Multiplayer).
#include "places.hpp"

#include <shlobj.h>

#include <algorithm>
#include <stdexcept>

namespace te {
namespace {

struct Build { const char* version; std::uint64_t size; };
constexpr Build kBuilds[] = {{"1.10.89.0", 117851944}};

constexpr wchar_t kGameKey[] = L"Software\\KOJIMA PRODUCTIONS\\DEATH STRANDING 2 - ON THE BEACH";
constexpr double kCommitPerRam = 1.95;
constexpr char kAppId[] = "3280350";

std::wstring SteamText(const wchar_t* value) {
    wchar_t b[MAX_PATH] = {};
    DWORD n = sizeof(b);
    RegGetValueW(HKEY_CURRENT_USER, L"Software\\Valve\\Steam", value, RRF_RT_REG_SZ, nullptr, b, &n);
    return b;
}

DWORD SteamNumber(const wchar_t* value) {
    DWORD v = 0, n = sizeof(v);
    RegGetValueW(HKEY_CURRENT_USER, L"Software\\Valve\\Steam\\ActiveProcess", value, RRF_RT_REG_DWORD, nullptr, &v, &n);
    return v;
}

fs::path FindGame() {
    const fs::path steam = SteamText(L"SteamPath");
    std::vector<fs::path> libraries{steam};
    for (const std::string& l : Lines(ReadText(steam / "steamapps/libraryfolders.vdf").value_or(""))) {
        const auto at = l.find("\"path\"");
        const auto a = at == l.npos ? at : l.find('"', at + 6), b = l.rfind('"');
        if (a == l.npos || b <= a) continue;
        std::string path = l.substr(a + 1, b - a - 1);
        for (std::size_t i; (i = path.find("\\\\")) != path.npos;) path.erase(i, 1);
        libraries.push_back(Wide(path));
    }
    for (const auto& l : libraries)
        if (const fs::path d = l / "steamapps/common" / kGameFolder; fs::exists(d / "DS2.exe")) return d.lexically_normal().make_preferred();
    return {};
}

fs::path Newest(const fs::path& dir, const wchar_t* name) {
    fs::path best;
    std::error_code ec;
    for (fs::recursive_directory_iterator it(dir, ec), end; !ec && it != end; it.increment(ec))
        if (it->path().filename() == name && (best.empty() || WriteTime(it->path()) > WriteTime(best))) best = it->path();
    return best;
}

std::string FileVersion(const fs::path& p) {
    std::vector<char> b(GetFileVersionInfoSizeW(p.c_str(), nullptr));
    VS_FIXEDFILEINFO* v = nullptr;
    UINT n = 0;
    if (b.empty() || !GetFileVersionInfoW(p.c_str(), 0, static_cast<DWORD>(b.size()), b.data()) || !VerQueryValueW(b.data(), L"\\", reinterpret_cast<void**>(&v), &n)) return "unknown";
    return std::to_string(HIWORD(v->dwFileVersionMS)) + "." + std::to_string(LOWORD(v->dwFileVersionMS)) + "." + std::to_string(HIWORD(v->dwFileVersionLS)) + "." + std::to_string(LOWORD(v->dwFileVersionLS));
}

std::vector<fs::path> Watched(const Places& p) {
    std::vector<fs::path> out{p.saves()};
    if (p.real()) out.push_back(fs::path(SteamText(L"SteamPath")) / "userdata" / std::to_string(SteamNumber(L"ActiveUser")) / kAppId / "remote");
    return out;
}

template <class F> void EachFile(const Places& p, F&& f) {
    for (const auto& dir : Watched(p)) {
        std::error_code ec;
        for (fs::recursive_directory_iterator it(dir, ec), end; !ec && it != end; it.increment(ec)) {
            WIN32_FILE_ATTRIBUTE_DATA d;
            if (!GetFileAttributesExW(it->path().c_str(), GetFileExInfoStandard, &d) || d.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) continue;
            const std::string stamp = std::to_string(static_cast<std::uint64_t>(d.nFileSizeHigh) << 32 | d.nFileSizeLow) + " bytes " + std::to_string(WriteTime(it->path()));
            f(it->path(), stamp, d.dwFileAttributes);
        }
    }
}

void ReadKey(HKEY root, const std::wstring& path, Snapshot& out) {
    HKEY k;
    if (RegOpenKeyExW(root, path.c_str(), 0, KEY_READ, &k) != ERROR_SUCCESS) return;
    wchar_t name[512];
    std::string data(65536, 0);
    for (DWORD i = 0;; ++i) {
        DWORD n = 512, type = 0, size = static_cast<DWORD>(data.size());
        const LSTATUS r = RegEnumValueW(k, i, name, &n, nullptr, &type, reinterpret_cast<BYTE*>(data.data()), &size);
        if (r == ERROR_NO_MORE_ITEMS) break;
        if (r != ERROR_SUCCESS && r != ERROR_MORE_DATA) break;
        out["registry " + Utf8(path) + "\\" + Utf8(name)].hash = std::to_string(type) + " " + Sha256(std::string_view(data).substr(0, size));
    }
    for (DWORD i = 0, n = 512; RegEnumKeyExW(k, i, name, &n, nullptr, nullptr, nullptr, nullptr) == ERROR_SUCCESS; ++i, n = 512) ReadKey(root, path + L"\\" + name, out);
    RegCloseKey(k);
}

void ExportKey(const fs::path& to) {
    wchar_t system[MAX_PATH];
    GetSystemDirectoryW(system, MAX_PATH);
    const std::wstring exe = std::wstring(system) + L"\\reg.exe";
    std::wstring line = L"reg.exe export \"HKCU\\" + std::wstring(kGameKey) + L"\" \"" + to.native() + L"\" /y";
    STARTUPINFOW si{.cb = sizeof(si)};
    PROCESS_INFORMATION pi{};
    if (!CreateProcessW(exe.c_str(), line.data(), nullptr, nullptr, FALSE, CREATE_NO_WINDOW, nullptr, nullptr, &si, &pi)) return;
    const Handle process = pi.hProcess, thread = pi.hThread;
    WaitForSingleObject(process, 10000);
}

}

void Places::FillIn(const fs::path& bin) {
    const fs::path from = bin.empty() ? root / "build" : bin;
    dll = Newest(from, L"winhttp.dll");
    if (game_dir.empty()) game_dir = FindGame();
    if (documents.empty()) {
        wchar_t* d = nullptr;
        if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_Documents, KF_FLAG_DONT_VERIFY, nullptr, &d))) documents = d;
        CoTaskMemFree(d);
    }
}

std::string SteamId(const Places& p) {
    std::vector<std::string> ids;
    std::error_code ec;
    for (const auto& e : fs::directory_iterator(p.saves(), ec)) {
        const std::string n = Utf8(e.path().filename());
        if (e.is_directory(ec) && n.size() == 17 && n.find_first_not_of("0123456789") == n.npos) ids.push_back(n);
    }
    const std::string active = std::to_string(76561197960265728ull + SteamNumber(L"ActiveUser"));
    if (std::find(ids.begin(), ids.end(), active) != ids.end()) return active;
    return ids.size() == 1 ? ids[0] : "";
}

std::string WhyNot(const Places& p, const Scenario& s) {
    const fs::path exe = p.game_dir / p.exe;
    if (p.game_dir.empty() || !fs::exists(exe)) return "the game was not found";
    if (p.dll.empty()) return "winhttp.dll was not found: build the mod first, or name its folder with --bin";
    if (!FindProcesses(p.exe).empty()) return Utf8(p.exe) + " is running and is not ours: close the game first";
    if (p.real()) {
        const DWORD steam = SteamNumber(L"pid");
        const auto running = FindProcesses(L"steam.exe");
        if (std::find(running.begin(), running.end(), steam) == running.end() || !SteamNumber(L"ActiveUser")) return "Steam is not running, or nobody is signed in";
        const std::string version = FileVersion(exe);
        const bool known = std::any_of(std::begin(kBuilds), std::end(kBuilds), [&](const Build& b) { return version == b.version && fs::file_size(exe) == b.size; });
        if (!known && !p.any_build) return "the installed game (" + version + ", " + std::to_string(fs::file_size(exe)) + " bytes) is not the one the mod was made for; --any-build tries it";
    }
    if (SteamId(p).empty()) return "no save folder of a Steam account in " + Utf8(p.saves()) + ": start the game once normally";
    for (const GameDef& g : s.games) {
        if (!g.save.empty() && !fs::is_directory(p.root / "testenv-saves" / g.save)) return "there is no save testenv-saves/" + g.save;
        if (!g.ini.empty() && !fs::exists(g.ini)) return "there is no " + Utf8(g.ini);
    }
    MEMORYSTATUSEX m{.dwLength = sizeof(m)};
    GlobalMemoryStatusEx(&m);
    char text[200];
    const double gb = 1024.0 * 1024 * 1024, need = s.ram_gb * static_cast<double>(s.games.size());
    ULARGE_INTEGER room = {};
    GetDiskFreeSpaceExW(L"C:\\", &room, nullptr, nullptr);
    const double grows = std::clamp(static_cast<double>(room.QuadPart) / gb - 15, 0.0, 3.0);
    const double ram = static_cast<double>(m.ullAvailPhys) / gb, commit = static_cast<double>(m.ullAvailPageFile) / gb + grows;
    if (ram < need) return std::snprintf(text, sizeof(text), "not enough free memory: %.1f GB, %.1f needed for %zu game(s): close programs", ram, need, s.games.size()), text;
    if (commit < need * kCommitPerRam)
        return std::snprintf(text, sizeof(text), "not enough memory with the page file: %.1f GB left, %.1f needed for %zu game(s): close programs or enlarge the page file", commit, need * kCommitPerRam, s.games.size()), text;
    ULARGE_INTEGER disk{};
    GetDiskFreeSpaceExW(p.root.c_str(), &disk, nullptr, nullptr);
    if (static_cast<double>(disk.QuadPart) / gb < s.disk_gb)
        return std::snprintf(text, sizeof(text), "not enough free disk space: %.1f GB, %.1f needed (st2-testenv prune --keep 5)", static_cast<double>(disk.QuadPart) / gb, s.disk_gb), text;
    return {};
}

Snapshot TakeSnapshot(const Places& p) {
    Snapshot out;
    EachFile(p, [&](const fs::path& f, const std::string& stamp, DWORD attributes) {
        std::optional<std::string> text;
        if (!(attributes & FILE_ATTRIBUTE_RECALL_ON_DATA_ACCESS))
            for (int i = 0; i < 20 && !(text = ReadText(f)); ++i) Sleep(50);
        out[Utf8(f)] = {stamp, text ? Sha256(*text) : ""};
    });
    if (p.real()) ReadKey(HKEY_CURRENT_USER, kGameKey, out);
    return out;
}

Snapshot QuickSnapshot(const Places& p) {
    Snapshot out;
    EachFile(p, [&](const fs::path& f, const std::string& stamp, DWORD) { out[Utf8(f)].stamp = stamp; });
    return out;
}

std::vector<std::string> Changes(const Snapshot& before, const Snapshot& after) {
    std::vector<std::string> out;
    for (const auto& [k, v] : before) {
        const auto it = after.find(k);
        if (it == after.end()) out.push_back("gone: " + k);
        else if (v.hash.empty() || it->second.hash.empty() ? v.stamp != it->second.stamp : v.hash != it->second.hash) out.push_back("changed: " + k);
    }
    for (const auto& [k, v] : after) if (!before.contains(k)) out.push_back("new: " + k);
    return out;
}

void BackupSaves(const Places& p, const Snapshot& now) {
    std::string all;
    for (const auto& [k, v] : now) all += k + (v.hash.empty() ? v.stamp : v.hash) + "\n";
    const fs::path dir = p.local() / "saves-backup", to = dir / Sha256(all).substr(0, 16);
    const bool known = fs::exists(to);
    if (!known) {
        fs::path part = to;
        part += ".part";
        fs::remove_all(part);
        fs::create_directories(part);
        for (const auto& [name, print] : now) {
            const fs::path file = Wide(name), below = file.lexically_relative(p.saves());
            if (print.hash.empty() || below.empty() || *below.begin() == "..") continue;
            fs::create_directories((part / below).parent_path());
            fs::copy_file(file, part / below);
        }
        fs::rename(part, to);
    }
    if (p.real() && !fs::exists(to / "registry.reg")) ExportKey(to / "registry.reg");
    if (known) return;
    std::vector<fs::path> kept;
    for (const auto& e : fs::directory_iterator(dir)) kept.push_back(e.path());
    std::sort(kept.begin(), kept.end(), [](const fs::path& a, const fs::path& b) { return WriteTime(a) > WriteTime(b); });
    for (std::size_t i = 5; i < kept.size(); ++i) fs::remove_all(kept[i]);
}

}
