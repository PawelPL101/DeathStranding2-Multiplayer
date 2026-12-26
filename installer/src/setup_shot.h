#pragma once
#include "setup_ui.h"
#include <wincodec.h>

namespace setup {

inline bool SavePicture(Painter& paint, IWICImagingFactory* wic, const View& v, const Anim& a, double now, float scale, const wstring& path) {
    const UINT w = static_cast<UINT>(kW * scale + 0.5f), h = static_cast<UINT>(kH * scale + 0.5f);
    IWICBitmap* bitmap = nullptr;
    if (FAILED(wic->CreateBitmap(w, h, GUID_WICPixelFormat32bppPBGRA, WICBitmapCacheOnLoad, &bitmap))) return false;
    ID2D1RenderTarget* rt = nullptr;
    HRESULT hr = paint.d2d->CreateWicBitmapRenderTarget(
        bitmap, D2D1::RenderTargetProperties(D2D1_RENDER_TARGET_TYPE_SOFTWARE, D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED), 96 * scale, 96 * scale), &rt);
    if (SUCCEEDED(hr)) hr = paint.Use(rt) ? S_OK : E_FAIL;
    if (SUCCEEDED(hr)) {
        rt->BeginDraw();
        rt->Clear(D2D1::ColorF(0, 1.0f));
        paint.Paint(v, a, now);
        hr = rt->EndDraw();
    }
    paint.Drop();
    Release(rt);
    IWICStream* stream = nullptr;
    IWICBitmapEncoder* encoder = nullptr;
    IWICBitmapFrameEncode* frame = nullptr;
    WICPixelFormatGUID pixels = GUID_WICPixelFormat32bppBGRA;
    if (SUCCEEDED(hr)) hr = wic->CreateStream(&stream);
    if (SUCCEEDED(hr)) hr = stream->InitializeFromFilename(path.c_str(), GENERIC_WRITE);
    if (SUCCEEDED(hr)) hr = wic->CreateEncoder(GUID_ContainerFormatPng, nullptr, &encoder);
    if (SUCCEEDED(hr)) hr = encoder->Initialize(stream, WICBitmapEncoderNoCache);
    if (SUCCEEDED(hr)) hr = encoder->CreateNewFrame(&frame, nullptr);
    if (SUCCEEDED(hr)) hr = frame->Initialize(nullptr);
    if (SUCCEEDED(hr)) hr = frame->SetSize(w, h);
    if (SUCCEEDED(hr)) hr = frame->SetPixelFormat(&pixels);
    if (SUCCEEDED(hr)) hr = frame->WriteSource(bitmap, nullptr);
    if (SUCCEEDED(hr)) hr = frame->Commit();
    if (SUCCEEDED(hr)) hr = encoder->Commit();
    Release(frame), Release(encoder), Release(stream), Release(bitmap);
    return SUCCEEDED(hr);
}

}
