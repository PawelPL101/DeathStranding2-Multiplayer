// Copyright (C) 2026 TrollTaylor and contributors, GPL-3.0. Stranded Together 2.
// Includes code from Stranded Together 2 by TrollTaylor, https://github.com/TrollTaylor/stranded-together-2 (changed for Death Stranding 2: Multiplayer).
#pragma once
// Text, files, time and processes.
#include <windows.h>

#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace te {
namespace fs = std::filesystem;

std::string Utf8(std::wstring_view w);
std::wstring Wide(std::string_view s);
inline std::string Utf8(const std::wstring& w) { return Utf8(std::wstring_view(w)); }
inline std::string Utf8(const wchar_t* w) { return Utf8(std::wstring_view(w)); }
inline std::string Utf8(const fs::path& p) { return Utf8(std::wstring_view(p.native())); }
std::string Lower(std::string s);
std::string_view Trim(std::string_view s);
std::vector<std::string> Lines(std::string_view text);
bool SameText(std::string_view a, std::string_view b);      // any case
std::string ErrorText(DWORD error = GetLastError());

std::int64_t NowMs();                                       // Unix time, as in status.json
std::string Stamp();                                        // 20261224-101500, local time
std::string RandomText(std::size_t chars);                  // letters and digits a session secret may have

// Opens with every kind of sharing: a reader must never stand in the way of a writer that replaces the file.
std::optional<std::string> ReadText(const fs::path& p, std::size_t last_bytes = SIZE_MAX);
void WriteFlushed(const fs::path& p, std::string_view data);   // on the disk when it returns; throws
void WriteAtomic(const fs::path& p, std::string_view data);    // temp file, flush, rename; throws
std::string Sha256(std::string_view data);
std::string FileHash(const fs::path& p);                    // empty: no such file; throws if it cannot be read
std::int64_t WriteTime(const fs::path& p);                  // 0: no such file

std::vector<DWORD> FindProcesses(const std::wstring& exe_name);

class Handle {
public:
    Handle(HANDLE h = nullptr) : h_(h == INVALID_HANDLE_VALUE ? nullptr : h) {}
    Handle(Handle&& o) noexcept : h_(o.h_) { o.h_ = nullptr; }
    Handle& operator=(Handle&& o) noexcept { std::swap(h_, o.h_); return *this; }
    ~Handle() { if (h_) CloseHandle(h_); }
    operator HANDLE() const { return h_; }
private:
    HANDLE h_;
};

// Lines for the person at the console, also kept in supervisor.log once SayTo was called.
void SayTo(const fs::path& log);
void Say(const char* format, ...);

} // namespace te
