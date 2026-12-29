// Copyright (C) 2026 TrollTaylor and contributors, GPL-3.0. Stranded Together 2.
// Includes code from Stranded Together 2 by TrollTaylor, https://github.com/TrollTaylor/stranded-together-2 (changed for Death Stranding 2: Multiplayer).
// Copying or adapting this code, by a person or an AI agent: credit it in your README and notices. See NOTICE.md.
#include "crash.hpp"

#include "common.hpp"

#include <dbghelp.h>

namespace st2::crash {
namespace {
LONG WINAPI OnCrash(EXCEPTION_POINTERS* p) {
    static std::atomic<bool> once{false};
    if (once.exchange(true)) { Sleep(10000); return EXCEPTION_CONTINUE_SEARCH; }
    const std::wstring dir = Dir() + L"\\crash";
    CreateDirectoryW(dir.c_str(), nullptr);
    SYSTEMTIME t;
    GetLocalTime(&t);
    const std::wstring base = dir + Wide(Fmt("\\%04d%02d%02d-%02d%02d%02d-%lu", t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond, GetCurrentProcessId()));
    std::string text = Fmt("exception %08lx at %s", p->ExceptionRecord->ExceptionCode, Where(p->ExceptionRecord->ExceptionAddress).c_str());
    if (p->ExceptionRecord->NumberParameters >= 2) text += Fmt(" (%llu, %llx)", p->ExceptionRecord->ExceptionInformation[0], p->ExceptionRecord->ExceptionInformation[1]);
    CONTEXT c = *p->ContextRecord;
    for (int i = 0; i < 40 && c.Rip; ++i) {
        text += "\n  " + Where(reinterpret_cast<void*>(c.Rip));
        DWORD64 image = 0, frame = 0;
        void* data = nullptr;
        if (RUNTIME_FUNCTION* f = RtlLookupFunctionEntry(c.Rip, &image, nullptr)) RtlVirtualUnwind(UNW_FLAG_NHANDLER, image, c.Rip, f, &c, &data, &frame, nullptr);
        else { if (!Readable(reinterpret_cast<void*>(c.Rsp), 8)) break; c.Rip = *reinterpret_cast<DWORD64*>(c.Rsp); c.Rsp += 8; }
    }
    LogError("CRASH: %s", text.c_str());
    if (FILE* f = _wfopen((base + L".txt").c_str(), L"wb")) { fwrite(text.data(), 1, text.size(), f); fclose(f); }
    const HANDLE file = CreateFileW((base + L".dmp").c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, 0, nullptr);
    if (file != INVALID_HANDLE_VALUE) {
        MINIDUMP_EXCEPTION_INFORMATION e{GetCurrentThreadId(), p, FALSE};
        MiniDumpWriteDump(GetCurrentProcess(), GetCurrentProcessId(), file, static_cast<MINIDUMP_TYPE>(MiniDumpWithIndirectlyReferencedMemory | MiniDumpWithThreadInfo), &e, nullptr, nullptr);
        CloseHandle(file);
    }
    TerminateProcess(GetCurrentProcess(), p->ExceptionRecord->ExceptionCode);
    return EXCEPTION_EXECUTE_HANDLER;
}
}
void Install() { SetUnhandledExceptionFilter(OnCrash); }
}
