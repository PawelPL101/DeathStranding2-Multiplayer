// Copyright (C) 2026 TrollTaylor and contributors, GPL-3.0. Stranded Together 2.
// Includes code from Stranded Together 2 by TrollTaylor, https://github.com/TrollTaylor/stranded-together-2 (changed for Death Stranding 2: Multiplayer).
#include "util.hpp"

#include <bcrypt.h>
#include <tlhelp32.h>

#include <chrono>
#include <cstdarg>
#include <stdexcept>

namespace te {

std::string Utf8(std::wstring_view w) {
    std::string s(static_cast<std::size_t>(WideCharToMultiByte(CP_UTF8, 0, w.data(), static_cast<int>(w.size()), nullptr, 0, nullptr, nullptr)), 0);
    WideCharToMultiByte(CP_UTF8, 0, w.data(), static_cast<int>(w.size()), s.data(), static_cast<int>(s.size()), nullptr, nullptr);
    return s;
}

std::wstring Wide(std::string_view s) {
    std::wstring w(static_cast<std::size_t>(MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), nullptr, 0)), 0);
    MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), w.data(), static_cast<int>(w.size()));
    return w;
}

std::string Lower(std::string s) {
    for (char& c : s) if (c >= 'A' && c <= 'Z') c += 32;
    return s;
}

std::string_view Trim(std::string_view s) {
    const auto a = s.find_first_not_of(" \t\r\n"), b = s.find_last_not_of(" \t\r\n");
    return a == s.npos ? std::string_view() : s.substr(a, b - a + 1);
}

std::vector<std::string> Lines(std::string_view text) {
    std::vector<std::string> out;
    while (!text.empty()) {
        const auto e = text.find('\n');
        std::string_view line = text.substr(0, e);
        if (!line.empty() && line.back() == '\r') line.remove_suffix(1);
        out.emplace_back(line);
        if (e == text.npos) break;
        text.remove_prefix(e + 1);
    }
    return out;
}

bool SameText(std::string_view a, std::string_view b) { return Lower(std::string(a)) == Lower(std::string(b)); }

std::string ErrorText(DWORD error) {
    wchar_t* m = nullptr;
    const DWORD n = FormatMessageW(FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS, nullptr, error,
                                   0, reinterpret_cast<wchar_t*>(&m), 0, nullptr);
    std::string s(Trim(Utf8(std::wstring_view(m ? m : L"", n))));
    LocalFree(m);
    return s + " (" + std::to_string(error) + ")";
}

std::int64_t NowMs() {
    return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now().time_since_epoch()).count();
}

std::string Stamp() {
    SYSTEMTIME t;
    GetLocalTime(&t);
    char b[32];
    std::snprintf(b, sizeof(b), "%04u%02u%02u-%02u%02u%02u", t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond);
    return b;
}

std::string RandomText(std::size_t chars) {
    std::string s(chars, 0);
    BCryptGenRandom(nullptr, reinterpret_cast<PUCHAR>(s.data()), static_cast<ULONG>(chars), BCRYPT_USE_SYSTEM_PREFERRED_RNG);
    for (char& c : s) c = "0123456789ABCDEFGHJKMNPQRSTVWXYZ"[c & 31];
    return s;
}

std::optional<std::string> ReadText(const fs::path& p, std::size_t last_bytes) {
    const Handle f = CreateFileW(p.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING, 0, nullptr);
    LARGE_INTEGER size;
    if (!f || !GetFileSizeEx(f, &size)) return std::nullopt;
    if (static_cast<std::uint64_t>(size.QuadPart) > last_bytes) {
        SetFilePointerEx(f, {.QuadPart = size.QuadPart - static_cast<LONGLONG>(last_bytes)}, nullptr, FILE_BEGIN);
        size.QuadPart = static_cast<LONGLONG>(last_bytes);
    }
    std::string s(static_cast<std::size_t>(size.QuadPart), 0);
    std::size_t have = 0;
    DWORD got = 0;
    while (have < s.size()) {
        if (!ReadFile(f, s.data() + have, static_cast<DWORD>(std::min<std::size_t>(s.size() - have, 1 << 24)), &got, nullptr)) return std::nullopt;
        if (!got) break;
        have += got;
    }
    s.resize(have);
    return s;
}

void WriteFlushed(const fs::path& p, std::string_view data) {
    const Handle f = CreateFileW(p.c_str(), GENERIC_WRITE, FILE_SHARE_READ, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    DWORD n = 0;
    if (!f || !WriteFile(f, data.data(), static_cast<DWORD>(data.size()), &n, nullptr) || n != data.size() || !FlushFileBuffers(f))
        throw std::runtime_error("cannot write " + Utf8(p) + ": " + ErrorText());
}

void WriteAtomic(const fs::path& p, std::string_view data) {
    fs::path tmp = p;
    tmp += L".st2tmp";
    WriteFlushed(tmp, data);
    if (!MoveFileExW(tmp.c_str(), p.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
        const std::string why = ErrorText();
        DeleteFileW(tmp.c_str());
        throw std::runtime_error("cannot replace " + Utf8(p) + ": " + why);
    }
}

std::string Sha256(std::string_view data) {
    unsigned char h[32];
    BCryptHash(BCRYPT_SHA256_ALG_HANDLE, nullptr, 0, reinterpret_cast<PUCHAR>(const_cast<char*>(data.data())), static_cast<ULONG>(data.size()), h, sizeof(h));
    std::string out;
    for (const unsigned char c : h) out += "0123456789abcdef"[c >> 4], out += "0123456789abcdef"[c & 15];
    return out;
}

std::string FileHash(const fs::path& p) {
    if (!fs::exists(p)) return {};
    const auto data = ReadText(p);
    if (!data) throw std::runtime_error("cannot read " + Utf8(p) + ": " + ErrorText());
    return Sha256(*data);
}

std::int64_t WriteTime(const fs::path& p) {
    WIN32_FILE_ATTRIBUTE_DATA d;
    if (!GetFileAttributesExW(p.c_str(), GetFileExInfoStandard, &d)) return 0;
    return static_cast<std::int64_t>(d.ftLastWriteTime.dwHighDateTime) << 32 | d.ftLastWriteTime.dwLowDateTime;
}

std::vector<DWORD> FindProcesses(const std::wstring& exe_name) {
    std::vector<DWORD> out;
    const Handle snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    PROCESSENTRY32W e{.dwSize = sizeof(e)};
    for (BOOL ok = Process32FirstW(snap, &e); ok; ok = Process32NextW(snap, &e))
        if (_wcsicmp(e.szExeFile, exe_name.c_str()) == 0) out.push_back(e.th32ProcessID);
    return out;
}

static Handle g_log;

void SayTo(const fs::path& log) {
    g_log = Handle(CreateFileW(log.c_str(), FILE_APPEND_DATA, FILE_SHARE_READ | FILE_SHARE_DELETE, nullptr, OPEN_ALWAYS, 0, nullptr));
}

void Say(const char* format, ...) {
    char msg[4000];
    va_list ap;
    va_start(ap, format);
    std::vsnprintf(msg, sizeof(msg), format, ap);
    va_end(ap);
    SYSTEMTIME t;
    GetLocalTime(&t);
    char line[4100];
    const int n = std::snprintf(line, sizeof(line), "%02u:%02u:%02u.%03u %s\n", t.wHour, t.wMinute, t.wSecond, t.wMilliseconds, msg);
    DWORD w;
    if (g_log) WriteFile(g_log, line, static_cast<DWORD>(n), &w, nullptr);
    std::fwrite(line, 1, static_cast<std::size_t>(n), stdout);
    std::fflush(stdout);
}

}
