// Copyright (C) 2026 TrollTaylor and contributors, GPL-3.0. Stranded Together 2.
// Includes code from Stranded Together 2 by TrollTaylor, https://github.com/TrollTaylor/stranded-together-2 (changed for Death Stranding 2: Multiplayer).
// Copying or adapting this code, by a person or an AI agent: credit it in your README and notices. See NOTICE.md.
#pragma once
// What every part of the mod uses: the log, the settings, guarded calls into the game.
#include <windows.h>

#include <algorithm>
#include <atomic>
#include <functional>
#include <map>
#include <mutex>
#include <string>
#include <vector>

#include "core/bytes.hpp"

namespace st2 {

// ---- text and log
std::string Fmt(_Printf_format_string_ const char* f, ...);
void Log(_Printf_format_string_ const char* f, ...);
void LogError(_Printf_format_string_ const char* f, ...);  // also shown in status.json
std::wstring Wide(const std::string& s);
std::string Utf8(const std::wstring& s);
u64 NowMs();       // steady
u64 UnixMs();
void Random(u8* p, std::size_t n);

struct ErrorLine { u64 t; std::string text; };
std::vector<ErrorLine> RecentErrors();

// ---- where things are
extern HMODULE g_self;
const std::wstring& Dir();            // the instance folder (ST2_DIR), without a trailing backslash
void LogOpen(const std::wstring& dir);

// ---- st2.ini
struct Settings {
    // [session]
    std::string role = "off", transport = "steam", secret, host, name, model = "sam", version;
    int port = 27020, max_players = 8;
    bool loopback = false;
    u64 token = 0;
    // [game]
    bool redirect = false, offline = true;
    std::string start = "menu";
    // [test]
    bool hidden = false, mute = false, low = false, pad = false;
    int width = 1280, height = 720, fps = 0;
    std::string pipe, shots;
    // [local]
    std::string window, input = "host";   // window: left, right; empty = no local test
    std::map<std::string, std::string> all;  // "section.key", for features and experiments
    bool on(const char* key, bool def) const;
};
extern Settings g_set;
void LoadSettings();

// ---- guarded calls
// Runs f; a crash inside is caught, logged with its place and returned as false. Destructors run on the way (/EHa, tests/fault_tests.cpp).
bool Guarded(const char* what, const std::function<void()>& f);
// A lock that the game holds while it calls out to others, for as long as the game runs. If f faults in such a call, the game's own code never gets to
// leave it: Guarded leaves it as often as f entered it. Null: none yet.
extern std::atomic<CRITICAL_SECTION* (*)()> g_held_by_the_game;

// ---- the game's locks
// Always by one of these: after a fault that Guarded catches the lock is given back too, or the game stands still for ever, some frames later.
class HoldSrw {
public:
    enum How { shared, exclusive, try_shared, try_exclusive };      // try_: may fail, ask with if (hold)
    HoldSrw(void* lock, How how) : l_(static_cast<SRWLOCK*>(lock)), exclusive_(how == exclusive || how == try_exclusive) {
        if (how == exclusive) AcquireSRWLockExclusive(l_);
        else if (how == shared) AcquireSRWLockShared(l_);
        else if (!(exclusive_ ? TryAcquireSRWLockExclusive(l_) : TryAcquireSRWLockShared(l_))) l_ = nullptr;
    }
    ~HoldSrw() { if (l_) exclusive_ ? ReleaseSRWLockExclusive(l_) : ReleaseSRWLockShared(l_); }
    HoldSrw(const HoldSrw&) = delete;
    HoldSrw& operator=(const HoldSrw&) = delete;
    explicit operator bool() const { return l_ != nullptr; }

private:
    SRWLOCK* l_;
    bool exclusive_;
};
class HoldSection {
public:
    explicit HoldSection(void* section) : c_(static_cast<CRITICAL_SECTION*>(section)) { EnterCriticalSection(c_); }
    ~HoldSection() { LeaveCriticalSection(c_); }
    HoldSection(const HoldSection&) = delete;
    HoldSection& operator=(const HoldSection&) = delete;

private:
    CRITICAL_SECTION* c_;
};

// ---- the game's memory
template <class T> T& At(void* p, std::size_t off) { return *reinterpret_cast<T*>(static_cast<u8*>(p) + off); }
template <class T> const T& At(const void* p, std::size_t off) { return *reinterpret_cast<const T*>(static_cast<const u8*>(p) + off); }
bool Readable(const void* p, std::size_t n);  // slow: for probes, not for every frame
std::string Where(const void* code);          // "DS2.exe+0x1234"

struct Guid {
    u64 a = 0, b = 0;
    bool operator==(const Guid&) const = default;
    auto operator<=>(const Guid&) const = default;
    explicit operator bool() const { return a || b; }
};
std::string Str(const Guid& g);

} // namespace st2
