#pragma once
#include <d2d1_1.h>
#include <d3d11.h>
#include <dcomp.h>
#include <dxgi1_3.h>

namespace ds2coop {

struct IntroCard {
    static constexpr int kSheets = 3;
    struct Sheet {
        IDXGISwapChain1* chain = nullptr;
        ID2D1Bitmap1* picture = nullptr;
        ID3D11Query* done = nullptr;
    } sheet[kSheets];
    int drawing = 0, showing = 0;
    IDXGIOutput* screen = nullptr;
    IDXGIAdapter1* card = nullptr;
    ID3D11Device* device = nullptr;
    ID3D11DeviceContext* context = nullptr;
    ID2D1Device* drawer = nullptr;
    ID2D1DeviceContext* draw = nullptr;
    IDCompositionDevice* laid = nullptr;
    IDCompositionTarget* place = nullptr;
    IDCompositionVisual* visual = nullptr;
    IDCompositionEffectGroup* breath = nullptr;
    const char* failed = "";
    HRESULT why = S_OK;

    template <class F> static F* From(const wchar_t* library, F*, const char* name) {
        const HMODULE m = LoadLibraryExW(library, nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
        return m ? reinterpret_cast<F*>(GetProcAddress(m, name)) : nullptr;
    }
    bool Ok(HRESULT h, const char* what) {
        if (FAILED(h)) failed = what, why = h;
        return SUCCEEDED(h);
    }
    bool FindScreen(HMONITOR wanted) {
        const auto make = From(L"dxgi.dll", static_cast<decltype(&::CreateDXGIFactory1)>(nullptr), "CreateDXGIFactory1");
        IDXGIFactory1* all = nullptr;
        if (!make || !Ok(make(__uuidof(IDXGIFactory1), reinterpret_cast<void**>(&all)), "no list of cards")) return false;
        for (UINT i = 0; !screen && all->EnumAdapters1(i, &card) == S_OK; ++i) {
            for (UINT k = 0; !screen && card->EnumOutputs(k, &screen) == S_OK; ++k) {
                DXGI_OUTPUT_DESC d = {};
                if (FAILED(screen->GetDesc(&d)) || d.Monitor != wanted) intro::Free(screen);
            }
            if (!screen) intro::Free(card);
        }
        all->Release();
        return screen != nullptr;
    }
    bool WaitRefresh() { return screen && SUCCEEDED(screen->WaitForVBlank()); }
    bool Make(HWND window, ID2D1Factory* factory, int wide, int high) {
        failed = "a part of Windows is missing", why = S_OK;
        const auto make = From(L"d3d11.dll", static_cast<decltype(&::D3D11CreateDevice)>(nullptr), "D3D11CreateDevice");
        const auto lay = From(L"dcomp.dll", static_cast<decltype(&::DCompositionCreateDevice)>(nullptr), "DCompositionCreateDevice");
        if (!make || !lay || !card) return false;
        IDXGIDevice1* dx = nullptr;
        IDXGIFactory2* maker = nullptr;
        ID2D1Factory1* newer = nullptr;
        DXGI_SWAP_CHAIN_DESC1 d = {};
        d.Width = static_cast<UINT>(wide), d.Height = static_cast<UINT>(high), d.Format = DXGI_FORMAT_B8G8R8A8_UNORM, d.SampleDesc.Count = 1, d.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
        d.BufferCount = 2, d.Scaling = DXGI_SCALING_STRETCH, d.SwapEffect = DXGI_SWAP_EFFECT_FLIP_SEQUENTIAL, d.AlphaMode = DXGI_ALPHA_MODE_IGNORE;
        const D2D1_BITMAP_PROPERTIES1 how = D2D1::BitmapProperties1(D2D1_BITMAP_OPTIONS_TARGET | D2D1_BITMAP_OPTIONS_CANNOT_DRAW, D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_IGNORE), 96, 96);
        bool made = Ok(make(card, D3D_DRIVER_TYPE_UNKNOWN, nullptr, D3D11_CREATE_DEVICE_BGRA_SUPPORT, nullptr, 0, D3D11_SDK_VERSION, &device, nullptr, &context), "no device") &&
                          Ok(device->QueryInterface(__uuidof(IDXGIDevice1), reinterpret_cast<void**>(&dx)), "no DXGI device") &&
                          Ok(card->GetParent(__uuidof(IDXGIFactory2), reinterpret_cast<void**>(&maker)), "no maker of chains") &&
                          Ok(factory->QueryInterface(__uuidof(ID2D1Factory1), reinterpret_cast<void**>(&newer)), "an old Direct2D") && Ok(newer->CreateDevice(dx, &drawer), "no drawing device") &&
                          Ok(drawer->CreateDeviceContext(D2D1_DEVICE_CONTEXT_OPTIONS_NONE, &draw), "no drawing context") &&
                          Ok(lay(dx, __uuidof(IDCompositionDevice), reinterpret_cast<void**>(&laid)), "no composition") && Ok(laid->CreateTargetForHwnd(window, TRUE, &place), "no place in the window") &&
                          Ok(laid->CreateVisual(&visual), "no layer") && Ok(place->SetRoot(visual), "the window takes no layer");
        const D3D11_QUERY_DESC asks = {D3D11_QUERY_EVENT, 0};
        for (Sheet& s : sheet) {
            IDXGISurface* buffer = nullptr;
            made = made && Ok(maker->CreateSwapChainForComposition(device, &d, nullptr, &s.chain), "no sheet") && Ok(s.chain->GetBuffer(0, __uuidof(IDXGISurface), reinterpret_cast<void**>(&buffer)), "no picture") &&
                   Ok(draw->CreateBitmapFromDxgiSurface(buffer, &how, &s.picture), "no picture to draw on") && Ok(device->CreateQuery(&asks, &s.done), "it cannot be asked whether a picture is finished");
            intro::Free(buffer);
        }
        intro::Free(newer), intro::Free(maker), intro::Free(dx);
        if (made) draw->SetTarget(sheet[0].picture), failed = "", drawing = showing = 0, KeepAwake();
        return made;
    }
    void KeepAwake() {
        IDCompositionAnimation* a = nullptr;
        if (FAILED(laid->CreateAnimation(&a))) return;
        if (SUCCEEDED(a->AddSinusoidal(0, 0.998f, 0.0015f, 1, 0)) && SUCCEEDED(laid->CreateEffectGroup(&breath)) && SUCCEEDED(breath->SetOpacity(a))) visual->SetEffect(breath);
        a->Release();
    }
    bool Flush() {
        Sheet& s = sheet[drawing];
        if (!Ok(s.chain->Present(0, 0), "a picture could not be handed over")) return false;
        context->End(s.done), context->Flush();
        draw->SetTarget(sheet[drawing = (drawing + 1) % kSheets].picture);
        return true;
    }
    bool Finished(int ahead) {
        BOOL yes = FALSE;
        return context->GetData(sheet[(showing + ahead) % kSheets].done, &yes, sizeof(yes), D3D11_ASYNC_GETDATA_DONOTFLUSH) == S_OK;
    }
    void Skip() { showing = (showing + 1) % kSheets; }
    bool Put() {
        const bool good = Ok(visual->SetContent(sheet[showing].chain), "the layer takes no picture") && Ok(laid->Commit(), "the window did not take the picture");
        return Skip(), good;
    }
    void DropDrawing() {
        if (draw) draw->SetTarget(nullptr);
        if (place) place->SetRoot(nullptr), laid->Commit();
        intro::Free(breath), intro::Free(visual), intro::Free(place), intro::Free(laid);
        for (Sheet& s : sheet) intro::Free(s.picture), intro::Free(s.done), intro::Free(s.chain);
        intro::Free(draw), intro::Free(drawer);
        if (context) context->ClearState(), context->Flush();
        intro::Free(context), intro::Free(device);
    }
    void Drop() { DropDrawing(), intro::Free(screen), intro::Free(card); }
};

}
