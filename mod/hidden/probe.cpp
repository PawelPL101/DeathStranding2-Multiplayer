// Copyright (C) 2026 TrollTaylor and contributors, GPL-3.0. Stranded Together 2.
// Includes code from Stranded Together 2 by TrollTaylor, https://github.com/TrollTaylor/stranded-together-2 (changed for Death Stranding 2: Multiplayer).
// Copying or adapting this code, by a person or an AI agent: credit it in your README and notices. See NOTICE.md.
#include "probe.hpp"
#include <tlhelp32.h>

#include <MinHook.h>

#include "bind.hpp"
#include "feature.hpp"
#include "json.hpp"

namespace st2::probe {
namespace {
u64 Number(const std::string& s) {
    if (const std::size_t plus = s.rfind('+'); plus != s.npos && plus > 0) return Number(s.substr(0, plus)) + Number(s.substr(plus + 1));
    if (!s.empty() && s[0] == '@') {
        const u64 at = Number(s.substr(1));
        return Readable(reinterpret_cast<void*>(at), 8) ? *reinterpret_cast<u64*>(at) : 0;
    }
    const u64 v = s.starts_with("-") ? static_cast<u64>(std::strtoll(s.c_str(), nullptr, 0)) : std::strtoull(s.c_str(), nullptr, 0);
    return v >= 0x140000000 && v < 0x150000000 ? reinterpret_cast<u64>(bind::Va(v)) : v;
}
std::string Name(u64 v) {
    const u64 b = reinterpret_cast<u64>(bind::Base());
    return v >= b && v < b + 0x10000000 ? Fmt("%llx", v - b + 0x140000000) : Fmt("%llx", v);
}
std::string Hex(const u8* p, std::size_t n) { std::string s; for (std::size_t i = 0; i < n; ++i) s += Fmt("%02x", p[i]); return s; }

struct Frame { u64 shadow[4]; float xmm[4][4]; u64 rax, r11, r10, r9, r8, rdx, rcx, ret, home[4], stack[4]; };
struct Trace { u64 va; u8* target; std::atomic<u64> count{0}; u64 max = 0; std::string note; };
std::map<u64, std::unique_ptr<Trace>> g_traces;

void OnTrace(Trace* t, Frame* f) {
    const u64 n = ++t->count;
    if (n > t->max) return;
    Log("trace %llx #%llu from %s: %s %s %s %s | %g %g %g %g | %s %s %s %s", t->va, n, Name(f->ret).c_str(), Name(f->rcx).c_str(), Name(f->rdx).c_str(), Name(f->r8).c_str(),
        Name(f->r9).c_str(), f->xmm[0][0], f->xmm[1][0], f->xmm[2][0], f->xmm[3][0], Name(f->stack[0]).c_str(), Name(f->stack[1]).c_str(), Name(f->stack[2]).c_str(), Name(f->stack[3]).c_str());
}
bool Install(Trace& t) {
    static u8* page = static_cast<u8*>(VirtualAlloc(nullptr, 1 << 16, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE));
    static std::size_t used = 0;
    if (!page || used + 256 > 1 << 16) return false;
    Bytes c;
    const auto put = [&](std::initializer_list<int> b) { for (int x : b) c.push_back(static_cast<u8>(x)); };
    const auto imm = [&](u64 v) { for (int i = 0; i < 8; ++i) c.push_back(static_cast<u8>(v >> i * 8)); };
    put({0x51, 0x52, 0x41, 0x50, 0x41, 0x51, 0x41, 0x52, 0x41, 0x53, 0x50, 0x48, 0x83, 0xEC, 0x60});
    put({0x0F, 0x11, 0x44, 0x24, 0x20, 0x0F, 0x11, 0x4C, 0x24, 0x30, 0x0F, 0x11, 0x54, 0x24, 0x40, 0x0F, 0x11, 0x5C, 0x24, 0x50});
    put({0x48, 0xB9}); imm(reinterpret_cast<u64>(&t));
    put({0x48, 0x89, 0xE2, 0x48, 0xB8}); imm(reinterpret_cast<u64>(&OnTrace));
    put({0xFF, 0xD0});
    put({0x0F, 0x10, 0x44, 0x24, 0x20, 0x0F, 0x10, 0x4C, 0x24, 0x30, 0x0F, 0x10, 0x54, 0x24, 0x40, 0x0F, 0x10, 0x5C, 0x24, 0x50});
    put({0x48, 0x83, 0xC4, 0x60, 0x58, 0x41, 0x5B, 0x41, 0x5A, 0x41, 0x59, 0x41, 0x58, 0x5A, 0x59, 0xFF, 0x25, 0, 0, 0, 0});
    u8* stub = page + used;
    used += 256;
    void* original = nullptr;
    if (const MH_STATUS s = MH_CreateHook(t.target, stub, &original); s != MH_OK) { t.note = MH_StatusToString(s); return false; }
    imm(reinterpret_cast<u64>(original));
    std::memcpy(stub, c.data(), c.size());
    return MH_EnableHook(t.target) == MH_OK;
}
}

const std::vector<std::string> kHelp = {
    "read <addr> [n]", "follow <addr> <off>...", "write <addr> <hex>", "call <addr> [int args, f:1.5 for floats, s:text]...", "trace <addr> [max lines]", "untrace <addr>", "traces"};

struct Seen { u64 at[14]; int n; u32 thread; long count; double first, last; };
Seen g_seen[96]; volatile long g_seen_n = 0, g_seen_all = 0; SRWLOCK g_seen_lock = SRWLOCK_INIT; volatile u64 g_watched = 0;
LONG CALLBACK Watched(EXCEPTION_POINTERS* e) {
    if (e->ExceptionRecord->ExceptionCode != EXCEPTION_SINGLE_STEP || !(e->ContextRecord->Dr6 & 1)) return EXCEPTION_CONTINUE_SEARCH;
    if (g_watched) {
        Seen s{}; CONTEXT c = *e->ContextRecord;
        for (s.n = 0; s.n < 14 && c.Rip;) {
            s.at[s.n++] = c.Rip;
            DWORD64 base = 0; PRUNTIME_FUNCTION f = RtlLookupFunctionEntry(c.Rip, &base, nullptr);
            if (!f) { if (!c.Rsp) break; c.Rip = *reinterpret_cast<DWORD64*>(c.Rsp); c.Rsp += 8; }
            else { void* h; DWORD64 fr; RtlVirtualUnwind(UNW_FLAG_NHANDLER, base, c.Rip, f, &c, &h, &fr, nullptr); }
        }
        s.thread = GetCurrentThreadId(); s.first = s.last = NowMs(); s.count = 1;
        AcquireSRWLockExclusive(&g_seen_lock);
        ++g_seen_all;
        int i = 0;
        for (; i < g_seen_n; ++i) if (g_seen[i].n == s.n && !memcmp(g_seen[i].at, s.at, sizeof(s.at))) { ++g_seen[i].count; g_seen[i].last = s.last; break; }
        if (i == g_seen_n && i < 96) g_seen[i] = s, ++g_seen_n;
        ReleaseSRWLockExclusive(&g_seen_lock);
    }
    e->ContextRecord->Dr6 = 0;
    return EXCEPTION_CONTINUE_EXECUTION;
}
void WatchThreads(u64 at, u64 dr7) {
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD, 0); THREADENTRY32 t{sizeof(t)};
    for (BOOL ok = Thread32First(snap, &t); ok; ok = Thread32Next(snap, &t)) {
        if (t.th32OwnerProcessID != GetCurrentProcessId() || t.th32ThreadID == GetCurrentThreadId()) continue;
        HANDLE h = OpenThread(THREAD_ALL_ACCESS, FALSE, t.th32ThreadID); if (!h) continue;
        CONTEXT c{}; c.ContextFlags = CONTEXT_DEBUG_REGISTERS;
        if (SuspendThread(h) != DWORD(-1)) { if (GetThreadContext(h, &c)) { c.Dr0 = at; c.Dr7 = dr7; c.Dr6 = 0; c.ContextFlags = CONTEXT_DEBUG_REGISTERS; SetThreadContext(h, &c); } ResumeThread(h); }
        CloseHandle(h);
    }
    CloseHandle(snap);
}
std::string Watch(u64 at, int ms, bool reads, int len) {
    static void* veh = AddVectoredExceptionHandler(1, &Watched);
    g_seen_n = g_seen_all = 0; g_watched = at;
    WatchThreads(at, 1 | (u64(reads ? 3 : 1) << 16) | (u64(len == 8 ? 2 : len - 1) << 18));
    Sleep(ms);
    WatchThreads(0, 0); g_watched = 0; Sleep(50);
    const u64 base = reinterpret_cast<u64>(GetModuleHandleW(nullptr));
    std::string o = "\"all\":" + std::to_string(g_seen_all) + ",\"ways\":[";
    for (int i = 0; i < g_seen_n; ++i) {
        const Seen& s = g_seen[i]; std::string w;
        for (int k = 0; k < s.n; ++k) w += Fmt(k ? " %llx" : "%llx", s.at[k] - base);
        o += Fmt("%s{\"count\":%ld,\"thread\":%u,\"first\":%.3f,\"last\":%.3f,\"way\":\"", i ? "," : "", s.count, s.thread, s.first, s.last) + w + "\"}";
    }
    return Feature::Ok(o + "]");
}
bool Is(const std::string& c) { return c == "watch" || c == "read" || c == "follow" || c == "write" || c == "call" || c == "trace" || c == "untrace" || c == "traces"; }

std::string Run(const std::vector<std::string>& a) {
    const std::string& c = a[0];
    if (c == "traces") return Feature::Ok("\"traces\":" + JsonList(g_traces, [](const auto& t) { return Json().Str("at", Fmt("%llx", t.first)).Int("count", static_cast<i64>(t.second->count)).Object(); }));
    if (a.size() < 2) return Feature::Fail("which address?");
    u64 at = Number(a[1]);
    if (c == "follow") {
        std::string trail = Name(at);
        for (std::size_t i = 2; i < a.size(); ++i) {
            if (!Readable(reinterpret_cast<void*>(at), 8)) return Feature::Fail("unreadable: " + trail);
            at = *reinterpret_cast<u64*>(at) + Number(a[i]);
            trail += " > " + Name(at);
        }
        return Feature::Ok(Json().Str("at", Fmt("0x%llx", at)).Str("trail", trail).Fields());
    }
    if (c == "watch" && a.size() > 2) return Watch(at, std::stoi(a[2]), a.size() > 3 && a[3] == "rw", a.size() > 4 ? std::stoi(a[4]) : 8);
    if (c == "read") {
        const std::size_t n = a.size() > 2 ? static_cast<std::size_t>(Number(a[2])) : 64;
        if (n > 1 << 18 || !Readable(reinterpret_cast<void*>(at), n)) return Feature::Fail("unreadable");
        return Feature::Ok(Json().Str("at", Fmt("0x%llx", at)).Str("hex", Hex(reinterpret_cast<const u8*>(at), n)).Fields());
    }
    if (c == "write" && a.size() > 2) {
        Bytes b;
        for (std::size_t i = 0; i + 1 < a[2].size(); i += 2) b.push_back(static_cast<u8>(std::strtoul(a[2].substr(i, 2).c_str(), nullptr, 16)));
        if (!Readable(reinterpret_cast<void*>(at), b.size())) return Feature::Fail("unreadable");
        std::memcpy(reinterpret_cast<void*>(at), b.data(), b.size());
        return Feature::Ok();
    }
    if (c == "call") {
        static std::string text[10];
        u64 v[10]{};
        double f[4]{};
        for (std::size_t i = 2; i < a.size() && i < 12; ++i) {
            if (a[i].starts_with("f:")) { const float x = static_cast<float>(std::atof(a[i].c_str() + 2)); u32 bits; std::memcpy(&bits, &x, 4); v[i - 2] = bits; }
            else if (a[i].starts_with("s:")) { text[i - 2] = a[i].substr(2); v[i - 2] = reinterpret_cast<u64>(text[i - 2].c_str()); }
            else v[i - 2] = Number(a[i]);
        }
        for (int i = 0; i < 4; ++i) std::memcpy(&f[i], &v[i], 8);
        using Any = u64 (*)(...);
        u64 r = 0;
        const Any call = reinterpret_cast<Any>(at);
        const auto arg = [&](std::size_t i) { return i < 4 && i + 2 < a.size() && a[i + 2].starts_with("f:"); };
        if (arg(0) || arg(1) || arg(2) || arg(3)) r = call(f[0], f[1], f[2], f[3], v[4], v[5], v[6], v[7], v[8], v[9]);
        else r = call(v[0], v[1], v[2], v[3], v[4], v[5], v[6], v[7], v[8], v[9]);
        return Feature::Ok(Json().Str("rax", Name(r)).Fields());
    }
    if (c == "trace") {
        const u64 max = a.size() > 2 ? Number(a[2]) : 20;
        auto& t = g_traces[at];
        if (t) { t->max = t->count + max; MH_EnableHook(t->target); return Feature::Ok(); }
        t = std::make_unique<Trace>();
        t->va = at - reinterpret_cast<u64>(bind::Base()) + 0x140000000;
        t->target = reinterpret_cast<u8*>(at);
        t->max = max;
        if (!Install(*t)) { const std::string why = t->note; g_traces.erase(at); return Feature::Fail("no hook: " + why); }
        return Feature::Ok();
    }
    if (c == "untrace") {
        const auto it = g_traces.find(at);
        if (it == g_traces.end()) return Feature::Fail("not traced");
        MH_DisableHook(it->second->target);
        it->second->max = 0;
        return Feature::Ok();
    }
    return Feature::Fail("bad arguments");
}
}
