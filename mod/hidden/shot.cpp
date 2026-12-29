// Copyright (C) 2026 TrollTaylor and contributors, GPL-3.0. Stranded Together 2.
// Includes code from Stranded Together 2 by TrollTaylor, https://github.com/TrollTaylor/stranded-together-2 (changed for Death Stranding 2: Multiplayer).
// Copying or adapting this code, by a person or an AI agent: credit it in your README and notices. See NOTICE.md.
#include "shot.hpp"

#include <d3d12.h>
#include <dxgi1_4.h>
#include <wincodec.h>
#include <wrl/client.h>

#include <cmath>
#include <deque>
#include <thread>

#include "hook.hpp"

using Microsoft::WRL::ComPtr;

namespace st2::shot {
namespace {
bind::Fn<u64(u8* dxgi, void* frame)> DxgiPresent{"shot", "DxgiPresent"};
decltype(DxgiPresent)::Ptr o_present;
std::mutex g_mutex;
std::deque<std::wstring> g_wanted;
std::atomic<int> g_done{0};

bool WritePng(const std::wstring& path, UINT w, UINT h, std::vector<u8>& bgr) {
    const bool com = SUCCEEDED(CoInitializeEx(nullptr, COINIT_MULTITHREADED));
    bool ok = false;
    {
        ComPtr<IWICImagingFactory> f;
        ComPtr<IWICStream> s;
        ComPtr<IWICBitmapEncoder> e;
        ComPtr<IWICBitmapFrameEncode> fr;
        WICPixelFormatGUID fmt = GUID_WICPixelFormat24bppBGR;
        ok = SUCCEEDED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&f))) && SUCCEEDED(f->CreateStream(&s)) &&
             SUCCEEDED(s->InitializeFromFilename(path.c_str(), GENERIC_WRITE)) && SUCCEEDED(f->CreateEncoder(GUID_ContainerFormatPng, nullptr, &e)) &&
             SUCCEEDED(e->Initialize(s.Get(), WICBitmapEncoderNoCache)) && SUCCEEDED(e->CreateNewFrame(&fr, nullptr)) && SUCCEEDED(fr->Initialize(nullptr)) &&
             SUCCEEDED(fr->SetSize(w, h)) && SUCCEEDED(fr->SetPixelFormat(&fmt)) && SUCCEEDED(fr->WritePixels(h, w * 3, static_cast<UINT>(bgr.size()), bgr.data())) &&
             SUCCEEDED(fr->Commit()) && SUCCEEDED(e->Commit());
    }
    if (com) CoUninitialize();
    return ok;
}
float Half(u16 h) {
    const int e = h >> 10 & 31, m = h & 1023;
    const float v = e == 0 ? std::ldexp(static_cast<float>(m), -24) : std::ldexp(static_cast<float>(m + 1024), e - 25);
    return h & 0x8000 ? -v : v;
}
const char* Read(IDXGISwapChain* chain, const std::wstring& path) {
    ComPtr<IDXGISwapChain3> sc;
    ComPtr<ID3D12CommandQueue> queue;
    ComPtr<ID3D12Device> dev;
    ComPtr<ID3D12Resource> buffer, back;
    if (FAILED(chain->QueryInterface(IID_PPV_ARGS(&sc)))) return "no swapchain3";
    if (FAILED(sc->GetDevice(IID_PPV_ARGS(&dev)))) return "no device";
    const D3D12_COMMAND_QUEUE_DESC qd{D3D12_COMMAND_LIST_TYPE_DIRECT};
    if (FAILED(dev->CreateCommandQueue(&qd, IID_PPV_ARGS(&queue)))) return "no queue";
    if (FAILED(sc->GetBuffer(sc->GetCurrentBackBufferIndex(), IID_PPV_ARGS(&buffer)))) return "no buffer";
    const D3D12_RESOURCE_DESC d = buffer->GetDesc();
    D3D12_PLACED_SUBRESOURCE_FOOTPRINT fp{};
    UINT64 total = 0;
    dev->GetCopyableFootprints(&d, 0, 1, 0, &fp, nullptr, nullptr, &total);
    D3D12_HEAP_PROPERTIES heap{D3D12_HEAP_TYPE_READBACK};
    D3D12_RESOURCE_DESC rd{};
    rd.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
    rd.Width = total; rd.Height = 1; rd.DepthOrArraySize = 1; rd.MipLevels = 1; rd.SampleDesc.Count = 1; rd.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
    if (FAILED(dev->CreateCommittedResource(&heap, D3D12_HEAP_FLAG_NONE, &rd, D3D12_RESOURCE_STATE_COPY_DEST, nullptr, IID_PPV_ARGS(&back)))) return "no readback buffer";
    ComPtr<ID3D12CommandAllocator> al;
    ComPtr<ID3D12GraphicsCommandList> cl;
    ComPtr<ID3D12Fence> fence;
    if (FAILED(dev->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&al))) ||
        FAILED(dev->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, al.Get(), nullptr, IID_PPV_ARGS(&cl))) || FAILED(dev->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&fence)))) return "no command list";
    D3D12_RESOURCE_BARRIER b{};
    b.Transition = {buffer.Get(), 0, D3D12_RESOURCE_STATE_PRESENT, D3D12_RESOURCE_STATE_COPY_SOURCE};
    cl->ResourceBarrier(1, &b);
    D3D12_TEXTURE_COPY_LOCATION to{back.Get(), D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT}, from{buffer.Get(), D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX};
    to.PlacedFootprint = fp;
    cl->CopyTextureRegion(&to, 0, 0, 0, &from, nullptr);
    std::swap(b.Transition.StateBefore, b.Transition.StateAfter);
    cl->ResourceBarrier(1, &b);
    if (FAILED(cl->Close())) return "command list refused";
    Sleep(60);
    ID3D12CommandList* lists[] = {cl.Get()};
    queue->ExecuteCommandLists(1, lists);
    if (FAILED(queue->Signal(fence.Get(), 1))) return "no signal";
    const HANDLE ev = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    fence->SetEventOnCompletion(1, ev);
    const DWORD waited = WaitForSingleObject(ev, 2000);
    CloseHandle(ev);
    if (waited != WAIT_OBJECT_0) { back.Detach(); al.Detach(); cl.Detach(); queue.Detach(); return "the GPU does not answer"; }
    u8* p = nullptr;
    if (FAILED(back->Map(0, nullptr, reinterpret_cast<void**>(&p)))) return "no map";
    const UINT w = static_cast<UINT>(d.Width), h = d.Height;
    std::vector<u8> out(static_cast<std::size_t>(w) * h * 3);
    for (UINT y = 0; y < h; ++y) {
        const u8* s = p + fp.Offset + static_cast<std::size_t>(y) * fp.Footprint.RowPitch;
        u8* o = &out[static_cast<std::size_t>(y) * w * 3];
        for (UINT x = 0; x < w; ++x, o += 3) {
            switch (d.Format) {
                case DXGI_FORMAT_R10G10B10A2_UNORM: { u32 v; std::memcpy(&v, s + x * 4, 4); o[2] = static_cast<u8>(v >> 2); o[1] = static_cast<u8>(v >> 12); o[0] = static_cast<u8>(v >> 22); break; }
                case DXGI_FORMAT_B8G8R8A8_UNORM: case DXGI_FORMAT_B8G8R8A8_UNORM_SRGB: case DXGI_FORMAT_B8G8R8A8_TYPELESS: std::memcpy(o, s + x * 4, 3); break;
                case DXGI_FORMAT_R16G16B16A16_FLOAT:
                    for (int c = 0; c < 3; ++c) { u16 v; std::memcpy(&v, s + x * 8 + c * 2, 2); o[2 - c] = static_cast<u8>(std::pow(std::min(std::max(Half(v), 0.0f), 1.0f), 1 / 2.2f) * 255); }
                    break;
                default: o[0] = s[x * 4 + 2]; o[1] = s[x * 4 + 1]; o[2] = s[x * 4]; break;
            }
        }
    }
    back->Unmap(0, nullptr);
    std::thread([path, w, h, out = std::move(out)]() mutable {
        if (WritePng(path + L".tmp", w, h, out) && MoveFileExW((path + L".tmp").c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING)) ++g_done;
        else LogError("picture not written: %s", Utf8(path).c_str());
    }).detach();
    return nullptr;
}
u64 OnPresent(u8* dxgi, void* frame) {
    std::wstring path;
    {
        std::lock_guard l(g_mutex);
        if (!g_wanted.empty()) { path = g_wanted.front(); g_wanted.pop_front(); }
    }
    if (!path.empty()) {
        Guarded("shot", [&] {
            auto* chain = At<IDXGISwapChain*>(dxgi, 0x48);
            const char* error = chain ? Read(chain, path) : "no swapchain";
            if (error) LogError("picture: %s", error);
        });
    }
    return o_present(dxgi, frame);
}
}
bool Setup() { return hook::Install(DxgiPresent, &OnPresent, &o_present); }
void Take(const std::wstring& path) { std::lock_guard l(g_mutex); if (g_wanted.size() < 8) g_wanted.push_back(path); }
int Done() { return g_done; }
}
