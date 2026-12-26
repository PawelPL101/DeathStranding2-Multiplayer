#pragma once
#include "setup_core.h"
#include <winsock2.h>
#include <ws2ipdef.h>
#include <iphlpapi.h>
#include <shlobj.h>
#include <tlhelp32.h>

namespace setup {

inline wstring RegText(HKEY root, const wchar_t* key, const wchar_t* value, DWORD view) {
    wchar_t text[1024];
    DWORD bytes = sizeof(text);
    if (RegGetValueW(root, key, value, RRF_RT_REG_SZ | view, nullptr, text, &bytes) != ERROR_SUCCESS) return L"";
    return text;
}
inline wstring KnownFolder(REFKNOWNFOLDERID id) {
    PWSTR path = nullptr;
    wstring s;
    if (SUCCEEDED(SHGetKnownFolderPath(id, 0, nullptr, &path)) && path) s = path;
    CoTaskMemFree(path);
    return s;
}
inline vector<uint32_t> OwnAddresses() {
    vector<uint32_t> out;
    Bytes buffer;
    ULONG size = 32 * 1024, result = ERROR_BUFFER_OVERFLOW;
    for (int i = 0; i < 4 && result == ERROR_BUFFER_OVERFLOW; ++i) {
        buffer.resize(size);
        result = GetAdaptersAddresses(AF_INET, GAA_FLAG_SKIP_ANYCAST | GAA_FLAG_SKIP_MULTICAST | GAA_FLAG_SKIP_DNS_SERVER | GAA_FLAG_SKIP_FRIENDLY_NAME, nullptr,
                                      reinterpret_cast<IP_ADAPTER_ADDRESSES*>(buffer.data()), &size);
    }
    if (result != NO_ERROR) return out;
    for (const IP_ADAPTER_ADDRESSES* a = reinterpret_cast<const IP_ADAPTER_ADDRESSES*>(buffer.data()); a; a = a->Next) {
        if (a->OperStatus != IfOperStatusUp || a->IfType == IF_TYPE_SOFTWARE_LOOPBACK) continue;
        for (const IP_ADAPTER_UNICAST_ADDRESS* u = a->FirstUnicastAddress; u; u = u->Next) {
            if (!u->Address.lpSockaddr || u->Address.lpSockaddr->sa_family != AF_INET) continue;
            const BYTE* b = reinterpret_cast<const BYTE*>(&reinterpret_cast<const sockaddr_in*>(u->Address.lpSockaddr)->sin_addr);
            out.push_back(static_cast<uint32_t>(b[0]) << 24 | static_cast<uint32_t>(b[1]) << 16 | static_cast<uint32_t>(b[2]) << 8 | b[3]);
        }
    }
    return out;
}
inline bool GameRuns() {
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap == INVALID_HANDLE_VALUE) return false;
    PROCESSENTRY32W p = {};
    p.dwSize = sizeof(p);
    bool runs = false;
    for (BOOL more = Process32FirstW(snap, &p); more && !runs; more = Process32NextW(snap, &p)) runs = !_wcsicmp(p.szExeFile, kGameExe);
    CloseHandle(snap);
    return runs;
}
inline wstring LongPath(const wstring& path) {
    vector<wchar_t> text(32768);
    const DWORD n = GetLongPathNameW(path.c_str(), text.data(), static_cast<DWORD>(text.size()));
    return n && n < text.size() ? wstring(text.data(), n) : path;
}
inline wstring OwnFile() {
    vector<wchar_t> text(32768);
    const DWORD n = GetModuleFileNameW(nullptr, text.data(), static_cast<DWORD>(text.size()));
    return n && n < text.size() ? LongPath(wstring(text.data(), n)) : L"";
}
inline Env RealEnv() {
    Env e;
    e.self = OwnFile();
    wchar_t temp[MAX_PATH + 2];
    if (const DWORD n = GetTempPathW(MAX_PATH + 2, temp); n && n < MAX_PATH + 2) e.temp = LongPath(temp);
    for (const wstring& s : {RegText(HKEY_CURRENT_USER, L"Software\\Valve\\Steam", L"SteamPath", 0), RegText(HKEY_LOCAL_MACHINE, L"SOFTWARE\\Valve\\Steam", L"InstallPath", RRF_SUBKEY_WOW6432KEY),
                             RegText(HKEY_LOCAL_MACHINE, L"SOFTWARE\\Valve\\Steam", L"InstallPath", RRF_SUBKEY_WOW6464KEY)})
        if (!s.empty()) e.steam.push_back(s);
    e.documents = KnownFolder(FOLDERID_Documents);
    wchar_t profile[MAX_PATH];
    if (const DWORD n = GetEnvironmentVariableW(L"USERPROFILE", profile, MAX_PATH); n && n < MAX_PATH) e.user_documents = Join(profile, L"Documents");
    e.desktop = KnownFolder(FOLDERID_Desktop);
    e.read_addresses = &OwnAddresses;
    e.addresses = OwnAddresses();
    wchar_t name[MAX_COMPUTERNAME_LENGTH + 1];
    DWORD room = ARRAYSIZE(name);
    if (GetComputerNameW(name, &room)) e.computer = name;
    GetLocalTime(&e.now);
    e.game_runs = &GameRuns;
    e.wait = [](DWORD ms) { Sleep(ms); };
    return e;
}

inline bool ReadPayloadText(const string& text, Payload* p) {
    auto value = [&](const char* key) {
        const string start = string(key) + "=";
        size_t at = 0;
        while (at < text.size()) {
            size_t end = text.find('\n', at);
            if (end == string::npos) end = text.size();
            if (!text.compare(at, start.size(), start)) {
                string v = text.substr(at + start.size(), end - at - start.size());
                while (!v.empty() && (v.back() == '\r' || v.back() == ' ')) v.pop_back();
                return v;
            }
            at = end + 1;
        }
        return string();
    };
    p->build = value("build"), p->built = value("built");
    p->release = value("kind") == "release";
    if (p->release ? !p->build.compare(0, 9, "echo-test") : !value("kind").empty()) return false;
    if (p->release) return value("host").empty() && value("salt").empty() && value("name").empty() && !p->build.empty() && BuiltNumber(p->built) != 0;
    unsigned a = 256, b = 256, c = 256, d = 256;
    char rest = 0;
    if (sscanf_s(value("host").c_str(), "%u.%u.%u.%u%c", &a, &b, &c, &d, &rest, 1) != 4 || a > 255 || b > 255 || c > 255 || d > 255) return false;
    p->host[0] = static_cast<BYTE>(a), p->host[1] = static_cast<BYTE>(b), p->host[2] = static_cast<BYTE>(c), p->host[3] = static_cast<BYTE>(d);
    p->name_salt = strtoull(value("salt").c_str(), nullptr, 16), p->name_hash = strtoull(value("name").c_str(), nullptr, 16);
    return !p->build.empty() && BuiltNumber(p->built) != 0;
}
inline bool PayloadFits(const Payload& p) {
    string build, built;
    return p.dll && p.dll_size > 1024 && FindBytes(p.dll, p.dll_size, kMarker) != static_cast<size_t>(-1) && ReadTag(p.dll, p.dll_size, &build, &built) && build == p.build && built == p.built;
}
inline bool LoadPayload(Payload* p) {
    auto resource = [](int id, const BYTE** data, size_t* size) {
        HRSRC found = FindResourceW(nullptr, MAKEINTRESOURCEW(id), RT_RCDATA);
        HGLOBAL loaded = found ? LoadResource(nullptr, found) : nullptr;
        *data = loaded ? static_cast<const BYTE*>(LockResource(loaded)) : nullptr;
        *size = found ? SizeofResource(nullptr, found) : 0;
        return *data && *size;
    };
    const BYTE* text = nullptr;
    size_t text_size = 0;
    if (!resource(101, &p->dll, &p->dll_size) || !resource(102, &text, &text_size)) return false;
    return ReadPayloadText(string(reinterpret_cast<const char*>(text), text_size), p) && PayloadFits(*p);
}

}
