#include "ear.hpp"
#include "common.hpp"
#include "MinHook.h"
#include <audioclient.h>
#include <mmdeviceapi.h>
#include <atomic>
#include <cstring>
#include <thread>
namespace st2::ear {
namespace {
using GetFn = HRESULT(STDMETHODCALLTYPE*)(IAudioRenderClient*, UINT32, BYTE**);
using GiveFn = HRESULT(STDMETHODCALLTYPE*)(IAudioRenderClient*, UINT32, DWORD);
GetFn o_get = nullptr;
GiveFn o_give = nullptr;
thread_local struct { IAudioRenderClient* who = nullptr; BYTE* at = nullptr; } t_got;
std::atomic<int> g_state{0};
std::atomic<bool> g_on{false};
std::atomic<long> g_gives{0}, g_lost{0};
std::atomic<size_t> g_used{0};
WAVEFORMATEX g_form{};
constexpr size_t kRoom = size_t(160) << 20;
BYTE* g_kept = nullptr;

HRESULT STDMETHODCALLTYPE Get(IAudioRenderClient* c, UINT32 n, BYTE** at) {
    const HRESULT r = o_get(c, n, at);
    t_got.who = c, t_got.at = SUCCEEDED(r) && at ? *at : nullptr;
    return r;
}
HRESULT STDMETHODCALLTYPE Give(IAudioRenderClient* c, UINT32 n, DWORD flags) {
    if (t_got.who == c && t_got.at && n) {
        const size_t size = size_t(n) * g_form.nBlockAlign;
        if (g_on && g_kept && !(flags & AUDCLNT_BUFFERFLAGS_SILENT)) {
            const size_t at = g_used.fetch_add(size);
            if (at + size <= kRoom) memcpy(g_kept + at, t_got.at, size);
            else ++g_lost;
        } else if (g_on && g_kept) {
            const size_t at = g_used.fetch_add(size);
            if (at + size <= kRoom) memset(g_kept + at, 0, size);
        }
        memset(t_got.at, 0, size), t_got.at = nullptr, ++g_gives;
        flags |= AUDCLNT_BUFFERFLAGS_SILENT;
    } else if (n) flags |= AUDCLNT_BUFFERFLAGS_SILENT;
    return o_give(c, n, flags);
}
bool Set() {
    if (FAILED(CoInitializeEx(nullptr, COINIT_MULTITHREADED))) return false;
    IMMDeviceEnumerator* all = nullptr;
    IMMDevice* card = nullptr;
    IAudioClient* line = nullptr;
    IAudioRenderClient* out = nullptr;
    WAVEFORMATEX* form = nullptr;
    bool ok = SUCCEEDED(CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL, IID_PPV_ARGS(&all))) && SUCCEEDED(all->GetDefaultAudioEndpoint(eRender, eConsole, &card)) &&
              SUCCEEDED(card->Activate(__uuidof(IAudioClient), CLSCTX_ALL, nullptr, reinterpret_cast<void**>(&line))) && SUCCEEDED(line->GetMixFormat(&form)) &&
              SUCCEEDED(line->Initialize(AUDCLNT_SHAREMODE_SHARED, 0, 1000000, 0, form, nullptr)) && SUCCEEDED(line->GetService(IID_PPV_ARGS(&out)));
    if (ok) {
        g_form = *form;
        void** const table = *reinterpret_cast<void***>(out);
        g_kept = static_cast<BYTE*>(VirtualAlloc(nullptr, kRoom, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
        MH_Initialize();
        ok = g_kept && MH_CreateHook(table[3], reinterpret_cast<void*>(&Get), reinterpret_cast<void**>(&o_get)) == MH_OK && MH_CreateHook(table[4], reinterpret_cast<void*>(&Give), reinterpret_cast<void**>(&o_give)) == MH_OK &&
             MH_EnableHook(table[3]) == MH_OK && MH_EnableHook(table[4]) == MH_OK;
    }
    if (out) out->Release();
    if (line) line->Release();
    if (card) card->Release();
    if (all) all->Release();
    return ok;
}
}
bool Open() { return g_on && g_state == 2 && g_gives > 50; }
std::string Command(const std::string& what, const std::wstring& path) {
    if (what == "on") {
        int none = 0;
        if (g_state.compare_exchange_strong(none, 1)) std::thread([] { g_state = Set() ? 2 : -1; }).detach();
        g_used = 0, g_lost = 0, g_on = true;
    } else if (what == "off" && g_on) {
        g_on = false;
        Sleep(30);
        const size_t size = (std::min)(g_used.load(), kRoom);
        const HANDLE f = path.empty() ? INVALID_HANDLE_VALUE : CreateFileW(path.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, 0, nullptr);
        DWORD n = 0;
        if (f != INVALID_HANDLE_VALUE) WriteFile(f, g_kept, static_cast<DWORD>(size), &n, nullptr), CloseHandle(f);
    }
    return "{\"ok\":true,\"state\":" + std::to_string(g_state) + ",\"open\":" + (Open() ? "true" : "false") + ",\"blocks\":" + std::to_string(g_gives) + ",\"bytes\":" + std::to_string(g_used) + ",\"lost\":" + std::to_string(g_lost) +
           ",\"rate\":" + std::to_string(g_form.nSamplesPerSec) + ",\"channels\":" + std::to_string(g_form.nChannels) + ",\"bits\":" + std::to_string(g_form.wBitsPerSample) + "}";
}
}
