#pragma once
#include <windows.h>
#include <d2d1_1.h>
#include <dwrite.h>
#include <algorithm>
#include <cmath>
#include <vector>

namespace ds2coop::intro {

constexpr float kWide = 1920, kHigh = 1080, kPi = 3.14159265f;
constexpr float kMeet = 5.96f;
constexpr float kFadeFrom = 11.1f, kEnd = 13.4f;
constexpr float kThrow = 4.35f;
constexpr wchar_t kTitle[] = L"DEATH STRANDING 2", kUnder[] = L"MULTIPLAYER";
constexpr wchar_t kFanMade[] = L"FAN-MADE  \u00B7  NOT AFFILIATED WITH KOJIMA PRODUCTIONS OR SONY";

constexpr float kTitleFoot = 542, kUnderFoot = 618;

template <class T> inline void Free(T*& p) {
    if (p) p->Release();
    p = nullptr;
}
inline float Clamp(float x, float a = 0, float b = 1) { return x < a ? a : x > b ? b : x; }
inline float Lerp(float a, float b, float u) { return a + (b - a) * u; }
inline float Smooth(float x) { return x = Clamp(x), x * x * (3 - 2 * x); }
inline float Push(float t) { return 1 + 0.08f * Smooth(t / 14); }
inline float Span(float t, float a, float b) { return Clamp((t - a) / (b - a)); }
inline float Out2(float x) { return 1.15f * x - 0.15f * x * x; }
inline float Out3(float x) { return 1 - powf(1 - Clamp(x), 3); }
inline float Rnd(uint32_t i, uint32_t s) {
    uint32_t x = (i + 1) * 0x9E3779B1u ^ (s + 1) * 0x85EBCA77u;
    x ^= x >> 15, x *= 0x2C1B3C6Du, x ^= x >> 12, x *= 0x297A2D39u, x ^= x >> 15;
    return static_cast<float>(x) / 4294967296.0f;
}
inline float RainSpeed(float t) { return t < kMeet ? 1 : Lerp(1, 0.13f, Smooth((t - kMeet) / 0.8f)) + 0.5f * Smooth((t - kMeet - 1.6f) / 5); }

inline D2D1::Matrix3x2F Turn(float a) { return D2D1::Matrix3x2F(cosf(a), sinf(a), -sinf(a), cosf(a), 0, 0); }
using Pt = D2D1_POINT_2F;
inline Pt P(float x, float y) { return D2D1::Point2F(x, y); }
inline D2D1_COLOR_F Rgb(UINT32 colour, float alpha = 1) { return D2D1::ColorF(colour, Clamp(alpha)); }

class Strand {
   public:
    bool Open() {
        HMODULE d = LoadLibraryExW(L"d2d1.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32), w = LoadLibraryExW(L"dwrite.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
        if (!d || !w) return false;
        const auto make = reinterpret_cast<HRESULT(WINAPI*)(D2D1_FACTORY_TYPE, REFIID, const D2D1_FACTORY_OPTIONS*, void**)>(GetProcAddress(d, "D2D1CreateFactory"));
        const auto write = reinterpret_cast<HRESULT(WINAPI*)(DWRITE_FACTORY_TYPE, REFIID, IUnknown**)>(GetProcAddress(w, "DWriteCreateFactory"));
        if (!make || !write || FAILED(make(D2D1_FACTORY_TYPE_SINGLE_THREADED, __uuidof(ID2D1Factory), nullptr, reinterpret_cast<void**>(&d2d_)))) return false;
        IDWriteFactory* dw = nullptr;
        if (FAILED(write(DWRITE_FACTORY_TYPE_ISOLATED, __uuidof(IDWriteFactory), reinterpret_cast<IUnknown**>(&dw)))) return false;
        const bool letters = Word(dw, kTitle, 92, 27, 300, title_) && Word(dw, kUnder, 34, 30, 400, under_) && Word(dw, kFanMade, 17, 3.2f, 400, fan_);
        dw->Release();
        if (!letters || FAILED(d2d_->CreateStrokeStyle(D2D1::StrokeStyleProperties(D2D1_CAP_STYLE_ROUND, D2D1_CAP_STYLE_ROUND, D2D1_CAP_STYLE_ROUND, D2D1_LINE_JOIN_ROUND), nullptr, 0, &round_))) return false;
        rain_.assign(1, 0.0f);
        for (int i = 1; i < static_cast<int>((kEnd + 2) * 120); ++i) rain_.push_back(rain_.back() + RainSpeed((static_cast<float>(i) - 0.5f) / 120) / 120);
        return true;
    }
    ID2D1Factory* Factory() const { return d2d_; }
    void Close() {
        Drop();
        for (Letter& l : title_) Free(l.shape);
        for (Letter& l : under_) Free(l.shape);
        for (Letter& l : fan_) Free(l.shape);
        title_.clear(), under_.clear(), fan_.clear(), Free(round_), Free(d2d_);
    }
    void Drop() {
        for (auto& s : sky_) Free(s);
        for (auto& g : glow_) Free(g);
        Free(edge_), Free(grain_), Free(ink_), Free(far_more_), Free(far_), Free(veil_), Free(more_), rt_ = nullptr;
    }
    bool Use(ID2D1RenderTarget* rt) {
        Drop();
        rt_ = rt;
        if (FAILED(rt->QueryInterface(__uuidof(ID2D1DeviceContext), reinterpret_cast<void**>(&more_)))) more_ = nullptr;
        if (FAILED(rt->CreateSolidColorBrush(Rgb(0xFFFFFF), &ink_))) return false;
        const D2D1_GRADIENT_STOP night[] = {{0, Rgb(0x030509)}, {0.6f, Rgb(0x0A111B)}, {1, Rgb(0x101A26)}};
        ID2D1GradientStopCollection* stops = nullptr;
        if (FAILED(rt->CreateGradientStopCollection(night, 3, &stops))) return false;
        bool ok = SUCCEEDED(rt->CreateLinearGradientBrush(D2D1::LinearGradientBrushProperties(P(0, 0), P(0, kHigh)), stops, &sky_[0]));
        Free(stops);
        for (int i = 0; ok && i < 2; ++i) {
            const UINT32 c = i ? 0xFFBE6E : 0x96BEEB;
            const D2D1_GRADIENT_STOP soft[] = {{0, Rgb(c, 1)}, {0.18f, Rgb(c, 0.42f)}, {0.5f, Rgb(c, 0.1f)}, {1, Rgb(c, 0)}};
            if (!(ok = SUCCEEDED(rt->CreateGradientStopCollection(soft, 4, &stops)))) break;
            ok = SUCCEEDED(rt->CreateRadialGradientBrush(D2D1::RadialGradientBrushProperties(P(0, 0), P(0, 0), 1, 1), stops, &glow_[i]));
            Free(stops);
        }
        const D2D1_GRADIENT_STOP dark[] = {{0, Rgb(0, 0)}, {380 / 1180.0f, Rgb(0, 0)}, {1, Rgb(0, 0.6f)}};
        if (!ok || FAILED(rt->CreateGradientStopCollection(dark, 3, &stops))) return false;
        ok = SUCCEEDED(rt->CreateRadialGradientBrush(D2D1::RadialGradientBrushProperties(P(kWide / 2, kHigh / 2), P(0, 0), 1180, 1180), stops, &edge_));
        Free(stops);
        static_assert(sizeof(UINT32) == 4);
        std::vector<UINT32> px(65536);
        for (UINT32 i = 0; i < 65536; ++i) {
            const UINT32 v = static_cast<UINT32>(Rnd(i, 77) * 5);
            px[i] = 5u << 24 | v << 16 | v << 8 | v;
        }
        ID2D1Bitmap* bmp = nullptr;
        if (!ok || FAILED(rt->CreateBitmap(D2D1::SizeU(256, 256), px.data(), 1024, D2D1::BitmapProperties(D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED)), &bmp))) return false;
        ok = SUCCEEDED(rt->CreateBitmapBrush(bmp, D2D1::BitmapBrushProperties(D2D1_EXTEND_MODE_WRAP, D2D1_EXTEND_MODE_WRAP, D2D1_BITMAP_INTERPOLATION_MODE_NEAREST_NEIGHBOR), &grain_));
        bmp->Release();
        return ok;
    }

    float RainGone(float t) const { return RainTime(t); }
    void NameAt(float t, D2D1_RECT_F* title, D2D1_RECT_F* under) const {
        const float push = Push(t);
        const auto on = [&](const std::vector<Letter>& line, float foot) {
            const D2D1_RECT_F r = Seen(line);
            return D2D1::RectF(kWide / 2 + (r.left - kWide / 2) * push, 640 + (r.top + foot - 640) * push, kWide / 2 + (r.right - kWide / 2) * push, 640 + (r.bottom + foot - 640) * push);
        };
        *title = on(title_, kTitleFoot), *under = on(under_, kUnderFoot);
    }

    void Draw(float t, float wide, float high) {
        const float k = (std::min)(wide / kWide, high / kHigh), left = (wide / k - kWide) / 2, top = (high / k - kHigh) / 2;
        const D2D1::Matrix3x2F base = D2D1::Matrix3x2F::Translation(left, top) * D2D1::Matrix3x2F::Scale(k, k);
        view_ = D2D1::RectF(-left, -top, kWide + left, kHigh + top);
        const float view_wide = view_.right - view_.left, view_high = view_.bottom - view_.top;
        const float d = t - kMeet;
        const bool after = d > 0;
        const float push = Push(t);
        const D2D1::Matrix3x2F scene = D2D1::Matrix3x2F::Scale(push, push, P(kWide / 2, 640));
        world_ = scene * base;
        rt_->SetTransform(world_);
        const float lit = after ? 0.3f + 0.5f * expf(-1.1f * d) : 0;
        const auto far_light = [&] {
            rt_->FillRectangle(view_, sky_[0]);
            Glow(kCold, kWide / 2, 720, 1250 + left, 330, 0.16f + 0.12f * Smooth(t / 3) + 0.25f * lit);
            Glow(kWarm, kWide / 2, 660, 900, 420, 0.36f * lit);
        };
        ID2D1Bitmap* far_away = nullptr;
        if (Far(wide, high)) {
            ID2D1RenderTarget* const whole = rt_;
            ID2D1DeviceContext* const more = more_;
            rt_ = far_, more_ = far_more_;
            rt_->BeginDraw();
            rt_->SetTransform(world_ * D2D1::Matrix3x2F::Scale(0.25f, 0.25f));
            far_light();
            const bool drawn = SUCCEEDED(rt_->EndDraw());
            rt_ = whole, more_ = more;
            if (drawn) far_->GetBitmap(&far_away);
        }
        if (far_away) {
            rt_->SetTransform(D2D1::Matrix3x2F::Identity());
            rt_->DrawBitmap(far_away, D2D1::RectF(0, 0, far_->GetSize().width * 4, far_->GetSize().height * 4), 1, D2D1_BITMAP_INTERPOLATION_MODE_LINEAR);
            rt_->SetTransform(world_), far_away->Release();
        } else {
            far_light();
        }
        Ridge(690, 120, 1.7f, 0x0C1521, t * 6), Ridge(752, 86, 4.1f, 0x080F18, t * 11);
        Glow(kCold, kWide / 2, 790, 1300 + left, 90, 0.16f);
        Ridge(812, 34, 2.6f, 0x04080D, t * 16);
        const float ring = after ? 1500 * Out3(d / 2.6f) : -999;
        Rain(t, d, ring);

        const auto gone = [](float at) { return 400 * Out2(Smooth(Span(at, -2.2f, 4.4f))); };
        const float way = gone(t), speed = (gone(t + 0.02f) - gone(t - 0.02f)) / 0.04f, moving = Smooth(speed / 55), step = (way - gone(4.4f)) / kStride;
        const float arm = Smooth(Span(t, 3.9f, 4.9f)), hit = after ? Smooth(Span(d, 0.3f, 1.0f)) * (0.35f + 0.65f * expf(-0.8f * (std::max)(0.0f, d - 1))) : 0;
        const float xl = -70 + way, xr = kWide - xl;
        const Pt a = Walker(xl, 822, 2.05f, 1, step + 0.02f, moving, arm, hit), b = Walker(xr, 822, 2.05f, -1, step + 0.33f, moving, arm, hit);
        Box(view_.left, 821, view_wide, view_.bottom - 821, 0x020406, 1);
        for (uint32_t i = 0; i < 46; ++i) {
            const float x = view_.left + view_wide * Rnd(i, 51), y = 832 + 190 * Rnd(i, 52) * Rnd(i, 53), c = (std::max)(0.0f, 1 - fabsf(x - kWide / 2) / 1000);
            Box(x, y, 40 + 150 * Rnd(i, 54), 1.4f, lit > 0.05f ? 0xFFCD96 : 0x96B9DC, (0.05f + 0.3f * lit * c) * (0.6f + 0.4f * sinf(t * 3 + static_cast<float>(i))));
        }
        const D2D1_RECT_F ground = D2D1::RectF(view_.left, 822, view_.right, view_.bottom);
        if (after) rt_->PushAxisAlignedClip(ground, D2D1_ANTIALIAS_MODE_ALIASED), Glow(kWarm, kWide / 2, 872, 640, 26, 0.3f * lit), Glow(kWarm, kWide / 2, 872, 70, 110, 0.34f * lit), Glow(kCold, kWide / 2, 830, 700, 170, 0.2f * lit), rt_->PopAxisAlignedClip();
        Glow(kWarm, a.x, a.y, 60, 60, 0.6f * arm), Glow(kWarm, b.x, b.y, 60, 60, 0.6f * arm);
        if (t > kThrow && !after) Thrown(t, a, b);
        if (after) Tied(d, a, b);

        rt_->SetTransform(base);
        Fans(0.5f * Smooth((d - 3.2f) / 1.4f));
        const float flash = after ? 0.09f * expf(-3.2f * d) : 0;
        if (flash > 0.01f) Box(view_.left, view_.top, view_wide, view_high, 0xFFF0DC, flash);
        rt_->SetTransform(D2D1::Matrix3x2F::Identity());
        ID2D1Bitmap* veil = nullptr;
        if (Veil(wide, high, base) && SUCCEEDED(veil_->GetBitmap(&veil))) rt_->DrawBitmap(veil, D2D1::RectF(0, 0, wide, high), 1, D2D1_BITMAP_INTERPOLATION_MODE_NEAREST_NEIGHBOR), veil->Release();
        Box(0, 0, wide, high, 0, 1 - Smooth(t));
    }

   private:
    enum { kCold = 0, kWarm = 1 };
    struct Letter {
        ID2D1PathGeometry* shape = nullptr;
        float x = 0, wide = 0;
    };

    static D2D1_RECT_F Seen(const std::vector<Letter>& line) {
        D2D1_RECT_F all = {9999, 9999, -9999, -9999};
        for (const Letter& l : line) {
            D2D1_RECT_F one;
            if (!l.shape || FAILED(l.shape->GetBounds(nullptr, &one))) continue;
            all = {(std::min)(all.left, l.x + one.left), (std::min)(all.top, one.top), (std::max)(all.right, l.x + one.right), (std::max)(all.bottom, one.bottom)};
        }
        return all;
    }
    bool Word(IDWriteFactory* dw, const wchar_t* text, float size, float gap, int weight, std::vector<Letter>& to) {
        IDWriteFontCollection* all = nullptr;
        IDWriteFontFace* face = nullptr;
        if (FAILED(dw->GetSystemFontCollection(&all))) return false;
        for (const wchar_t* name : {L"Segoe UI", L"Bahnschrift", L"Arial"}) {
            UINT32 at = 0;
            BOOL there = FALSE;
            IDWriteFontFamily* family = nullptr;
            IDWriteFont* font = nullptr;
            if (SUCCEEDED(all->FindFamilyName(name, &at, &there)) && there && SUCCEEDED(all->GetFontFamily(at, &family)) &&
                SUCCEEDED(family->GetFirstMatchingFont(static_cast<DWRITE_FONT_WEIGHT>(weight), DWRITE_FONT_STRETCH_NORMAL, DWRITE_FONT_STYLE_NORMAL, &font)))
                font->CreateFontFace(&face);
            Free(font), Free(family);
            if (face) break;
        }
        all->Release();
        if (!face) return false;
        DWRITE_FONT_METRICS m;
        face->GetMetrics(&m);
        const float unit = size / static_cast<float>(m.designUnitsPerEm);
        float x = 0;
        bool ok = true;
        for (const wchar_t* c = text; ok && *c; ++c) {
            const UINT32 code = *c;
            UINT16 glyph = 0;
            DWRITE_GLYPH_METRICS g = {};
            ok = SUCCEEDED(face->GetGlyphIndices(&code, 1, &glyph)) && SUCCEEDED(face->GetDesignGlyphMetrics(&glyph, 1, &g));
            Letter l;
            l.x = x, l.wide = *c == L' ' && size > 100 ? size * 0.3f : static_cast<float>(g.advanceWidth) * unit;
            x += l.wide + gap;
            if (ok && *c != L' ') {
                ID2D1GeometrySink* sink = nullptr;
                ok = SUCCEEDED(d2d_->CreatePathGeometry(&l.shape)) && SUCCEEDED(l.shape->Open(&sink));
                if (sink) ok = SUCCEEDED(face->GetGlyphRunOutline(size, &glyph, nullptr, nullptr, 1, FALSE, FALSE, sink)) && SUCCEEDED(sink->Close()) && ok, sink->Release();
            }
            to.push_back(l);
        }
        face->Release();
        const D2D1_RECT_F seen = Seen(to);
        for (Letter& l : to) l.x += (kWide - seen.left - seen.right) / 2;
        return ok;
    }
    bool Veil(float wide, float high, const D2D1::Matrix3x2F& base) {
        if (veil_ && veil_->GetSize().width == wide && veil_->GetSize().height == high) return true;
        Free(veil_);
        if (FAILED(rt_->CreateCompatibleRenderTarget(D2D1::SizeF(wide, high), &veil_))) return veil_ = nullptr, false;
        edge_->SetRadiusX(1180 * (view_.right - view_.left) / kWide), edge_->SetRadiusY(1180 * (view_.bottom - view_.top) / kHigh * 0.72f);
        veil_->BeginDraw();
        veil_->Clear(Rgb(0, 0));
        veil_->SetTransform(base);
        veil_->FillRectangle(view_, edge_);
        veil_->SetTransform(D2D1::Matrix3x2F::Identity());
        veil_->FillRectangle(D2D1::RectF(0, 0, wide, high), grain_);
        if (SUCCEEDED(veil_->EndDraw())) return true;
        Free(veil_);
        return false;
    }
    bool Far(float wide, float high) {
        const D2D1_SIZE_F size = D2D1::SizeF(ceilf(wide / 4), ceilf(high / 4));
        if (far_ && far_->GetSize().width == size.width && far_->GetSize().height == size.height) return true;
        Free(far_more_), Free(far_);
        if (FAILED(rt_->CreateCompatibleRenderTarget(size, &far_))) return far_ = nullptr, false;
        if (FAILED(far_->QueryInterface(__uuidof(ID2D1DeviceContext), reinterpret_cast<void**>(&far_more_)))) far_more_ = nullptr;
        return true;
    }
    float RainTime(float t) const {
        const float x = Clamp(t * 120, 0, static_cast<float>(rain_.size() - 2));
        const size_t i = static_cast<size_t>(x);
        return Lerp(rain_[i], rain_[i + 1], x - static_cast<float>(i));
    }
    void Add(bool on) {
        if (more_) more_->SetPrimitiveBlend(on ? D2D1_PRIMITIVE_BLEND_ADD : D2D1_PRIMITIVE_BLEND_SOURCE_OVER);
    }
    void Glow(int which, float x, float y, float rx, float ry, float a) {
        if (a <= 0.003f) return;
        glow_[which]->SetCenter(P(x, y)), glow_[which]->SetRadiusX(rx), glow_[which]->SetRadiusY(ry), glow_[which]->SetOpacity(Clamp(a));
        Add(true);
        rt_->FillRectangle(D2D1::RectF(x - rx, y - ry, x + rx, y + ry), glow_[which]);
        Add(false);
    }
    void Box(float x, float y, float w, float h, UINT32 colour, float a) {
        if (a <= 0.002f) return;
        ink_->SetColor(Rgb(colour, a));
        rt_->FillRectangle(D2D1::RectF(x, y, x + w, y + h), ink_);
    }
    void Dot(float x, float y, float r, UINT32 colour, float a = 1) {
        ink_->SetColor(Rgb(colour, a));
        rt_->FillEllipse(D2D1::Ellipse(P(x, y), r, r), ink_);
    }
    ID2D1PathGeometry* Path(const Pt* p, size_t n, bool closed) {
        ID2D1PathGeometry* path = nullptr;
        ID2D1GeometrySink* sink = nullptr;
        if (n < 2 || FAILED(d2d_->CreatePathGeometry(&path))) return nullptr;
        if (FAILED(path->Open(&sink))) return path->Release(), nullptr;
        sink->BeginFigure(p[0], closed ? D2D1_FIGURE_BEGIN_FILLED : D2D1_FIGURE_BEGIN_HOLLOW);
        sink->AddLines(p + 1, static_cast<UINT32>(n - 1));
        sink->EndFigure(closed ? D2D1_FIGURE_END_CLOSED : D2D1_FIGURE_END_OPEN);
        sink->Close(), sink->Release();
        return path;
    }
    void Ridge(float base, float amp, float seed, UINT32 colour, float shift) {
        std::vector<Pt> p = {P(view_.left - 20, view_.bottom)};
        for (float x = view_.left - 20; x <= view_.right + 20; x += 6) {
            const float k = (x + shift) / 1000;
            p.push_back(P(x, base - amp * (0.5f * sinf(k * 2.1f + seed) + 0.28f * sinf(k * 5.3f + seed * 2.7f) + 0.13f * sinf(k * 12.7f + seed * 1.3f) + 0.06f * sinf(k * 31 + seed))));
        }
        p.push_back(P(view_.right + 20, view_.bottom));
        if (ID2D1PathGeometry* g = Path(p.data(), p.size(), true)) ink_->SetColor(Rgb(colour)), rt_->FillGeometry(g, ink_), g->Release();
    }
    void Rain(float t, float d, float ring) {
        static constexpr int kDrops[3] = {260, 200, 110};
        static constexpr float kFall[3] = {900, 1350, 2100}, kThick[3] = {1, 1.3f, 2}, kSeen[3] = {0.16f, 0.24f, 0.2f};
        const float across = view_.right - view_.left + 280, down = view_.bottom - view_.top + 220, more = across * down / (2200.0f * 1300);
        const float past = RainTime(t), now = (RainTime(t + 0.01f) - RainTime((std::max)(0.0f, t - 0.01f))) / 0.02f;
        for (int layer = 0; layer < 3; ++layer)
            for (int i = 0; i < (std::min)(static_cast<int>(static_cast<float>(kDrops[layer]) * more), 1000); ++i) {
                const uint32_t id = static_cast<uint32_t>(i + layer * 1000);
                const float vy = kFall[layer] * (0.85f + 0.3f * Rnd(id, 1)), len = 7 + kFall[layer] * 0.03f * now;
                float y = fmodf(Rnd(id, 3) * down + vy * past, down) + view_.top - 110, x = view_.left - 150 + across * Rnd(id, 2) - (y - view_.top) * 0.07f;
                const float q = hypotf(x - kWide / 2, y - 640), near_ring = d > 0 ? 1 - fabsf(q - ring) / 170 : 0;
                if (near_ring > 0 && q > 1) {
                    x += (x - kWide / 2) / q * 22 * near_ring, y += (y - 640) / q * 22 * near_ring;
                    ink_->SetColor(Rgb(0xFFD7A5, 0.4f * near_ring * expf(-0.9f * d)));
                } else {
                    ink_->SetColor(Rgb(0xAFC8E4, kSeen[layer] * Smooth(t / 1.2f)));
                }
                rt_->DrawLine(P(x, y), P(x + len * 0.07f, y - len), ink_, kThick[layer]);
            }
    }
    static Pt Knee(Pt a, Pt b, float l1, float l2, float bend) {
        const float dx = b.x - a.x, dy = b.y - a.y, full = (std::max)(0.01f, hypotf(dx, dy)), d = (std::min)(full, l1 + l2 - 0.01f), n = (l1 * l1 - l2 * l2 + d * d) / (2 * d);
        const float h = sqrtf((std::max)(0.0f, l1 * l1 - n * n)), ux = dx / full, uy = dy / full;
        return P(a.x + ux * n - uy * h * bend, a.y + uy * n + ux * h * bend);
    }
    struct Leg {
        float x, y, tip;
    };
    static Leg Foot(float p, float moving) {
        p -= floorf(p);
        const auto bump = [](float x, float a, float top, float b) { return Smooth(Span(x, a, top)) * (1 - Smooth(Span(x, top, b))); };
        Leg l = {};
        if (p < 0.6f) l.x = Lerp(kStep, -kStep, p / 0.6f);
        else {
            const float u = (p - 0.6f) / 0.4f, u2 = u * u, u3 = u2 * u, slope = -2 * kStep / 0.6f * 0.4f;
            l.x = (2 * u3 - 3 * u2 + 1) * -kStep + (u3 - 2 * u2 + u) * slope + (-2 * u3 + 3 * u2) * kStep + (u3 - u2) * slope;
            const float lift = sinf(kPi * powf(u, 0.85f));
            l.y = -7 * lift * lift;
        }
        l.tip = 0.75f * bump(p, 0.36f, 0.62f, 0.86f) - 0.28f * bump(p, 0.84f, 0.97f, 1.0f) - 0.28f * (1 - Smooth(p / 0.09f)) * (p < 0.09f ? 1.0f : 0.0f);
        l.y -= 7 * sinf((std::max)(0.0f, l.tip)) * (p < 0.6f ? 1 : 1 - Smooth((p - 0.6f) / 0.3f));
        l.x *= moving, l.y *= moving, l.tip *= moving;
        return l;
    }
    static UINT32 Between(UINT32 a, UINT32 b, float k) {
        const auto one = [&](int at) { return static_cast<UINT32>(Lerp(static_cast<float>(a >> at & 255), static_cast<float>(b >> at & 255), Clamp(k))) << at; };
        return one(16) | one(8) | one(0);
    }
    Pt Walker(float x, float ground, float s, float dir, float phase, float moving, float arm, float lit) {
        const float bob = moving * 1.1f * cosf((phase - 0.05f) * 4 * kPi) - 1.2f * (1 - moving), lean = 4.5f + 3 * moving + 0.6f * moving * sinf((phase - 0.05f) * 4 * kPi);
        const float swing = 8 * moving * sinf(phase * 2 * kPi + 0.6f), hem = 1.6f * moving * sinf(phase * 2 * kPi - 0.4f);
        const Pt hip = P(0, -48.6f + bob), sh = P(lean, -81 + bob);
        Leg fa = Foot(phase, moving), fb = Foot(phase + 0.5f, moving);
        fa.x += 5 * (1 - moving), fb.x -= 6 * (1 - moving);
        const float leg = Lerp(23.5f, 24.4f, moving);
        const Pt aa = P(fa.x, fa.y - 3.5f), ab = P(fb.x, fb.y - 3.5f), ka = Knee(hip, aa, leg, leg, -1), kb = Knee(hip, ab, leg, leg, -1);
        const Pt hand = P(Lerp(7 + swing, 37, arm), Lerp(-49 + bob, -78, arm)), el = Knee(sh, hand, 18.5f, 18.5f, 1);
        const D2D1::Matrix3x2F at = D2D1::Matrix3x2F(dir * s, 0, 0, s, x, ground) * world_;
        const auto draw = [&](ID2D1Brush* with, float grow) {
            const auto line = [&](float w, Pt a, Pt b) { rt_->DrawLine(a, b, with, w + grow, round_); };
            const auto foot = [&](const Leg& l, Pt ankle) {
                const float c = cosf(l.tip), n = sinf(l.tip);
                line(4.6f, P(ankle.x - 0.5f, ankle.y + 1), P(ankle.x - 0.5f + 7 * c, ankle.y + 1 + 7 * n));
            };
            rt_->SetTransform(at);
            line(7.4f, hip, kb), line(6.2f, kb, ab), foot(fb, ab);
            line(7.8f, hip, ka), line(6.4f, ka, aa), foot(fa, aa);
            line(15, P(hip.x, hip.y - 1), P(sh.x - 1, sh.y + 3));
            const Pt coat[] = {P(-8.5f - hem, -39 + bob), P(8.5f - hem * 0.4f, -39.5f + bob), P(sh.x + 6, sh.y + 0.5f), P(sh.x - 7, sh.y + 0.5f)};
            if (ID2D1PathGeometry* g = Path(coat, 4, true)) rt_->DrawGeometry(g, with, 5 + grow, round_), rt_->FillGeometry(g, with), g->Release();
            line(5.6f, sh, el), line(5, el, hand);
            line(7, P(sh.x, sh.y - 1), P(sh.x + 3, sh.y - 9));
            const auto turned = [&](float turn, float to_x, float to_y) {
                rt_->SetTransform(Turn(turn) * D2D1::Matrix3x2F::Translation(to_x, to_y) * at);
                with->SetTransform(D2D1::Matrix3x2F::Translation(-to_x, -to_y) * Turn(-turn));
            };
            turned(0.2f, sh.x + 4, sh.y - 12);
            rt_->FillEllipse(D2D1::Ellipse(P(0, 0), 7.4f + grow / 2, 8.6f + grow / 2), with);
            turned(0.1f, sh.x - 8, sh.y + 2);
            for (const D2D1_RECT_F& b : {D2D1::RectF(-17, -4, -2, 28), D2D1::RectF(-19, -18, -1, -3), D2D1::RectF(-15.5f, -28, -2, -17)}) {
                const float r = 2.2f + grow / 2;
                rt_->FillRoundedRectangle(D2D1::RoundedRect(D2D1::RectF(b.left - grow / 2, b.top - grow / 2, b.right + grow / 2, b.bottom + grow / 2), r, r), with);
            }
            with->SetTransform(D2D1::Matrix3x2F::Identity());
        };
        ID2D1LinearGradientBrush* edge = nullptr;
        ID2D1GradientStopCollection* stops = nullptr;
        const UINT32 night = 0x0C1420, light = Between(0x8FB0D4, 0xFFCF94, Smooth(lit * 2.2f));
        const D2D1_GRADIENT_STOP across[] = {{0, Rgb(Between(night, light, 0.18f))}, {0.45f, Rgb(Between(night, light, 0.34f))}, {1, Rgb(Between(night, light, 0.72f + 0.28f * Clamp(lit)))}};
        if (SUCCEEDED(rt_->CreateGradientStopCollection(across, 3, &stops)) &&
            SUCCEEDED(rt_->CreateLinearGradientBrush(D2D1::LinearGradientBrushProperties(P(-24, 0), P(20, 0)), stops, &edge))) {
            static constexpr float kSoft[2][2] = {{2.8f, 0.20f}, {1.2f, 0.92f}};
            for (const auto& k : kSoft) {
                rt_->SetTransform(world_);
                ID2D1Layer* layer = nullptr;
                if (FAILED(rt_->CreateLayer(nullptr, &layer))) break;
                rt_->PushLayer(D2D1::LayerParameters(D2D1::RectF(x - 100, ground - 250, x + 100, ground + 12), nullptr, D2D1_ANTIALIAS_MODE_PER_PRIMITIVE, D2D1::Matrix3x2F::Identity(), k[1]), layer);
                draw(edge, k[0]);
                rt_->PopLayer();
                layer->Release();
            }
        }
        Free(edge), Free(stops);
        ink_->SetColor(Rgb(0x020406));
        draw(ink_, 0);
        rt_->SetTransform(world_);
        return P(x + dir * s * hand.x, ground + s * hand.y);
    }
    void Rope(const std::vector<Pt>& p) {
        ID2D1PathGeometry* g = Path(p.data(), p.size(), false);
        if (!g) return;
        Add(true);
        for (float w = 26; w > 3.5f; w *= 0.84f) ink_->SetColor(Rgb(0xF2B25C, 0.1f / sqrtf(w))), rt_->DrawGeometry(g, ink_, w, round_);
        Add(false);
        ink_->SetColor(Rgb(0xFFE8C8, 0.95f)), rt_->DrawGeometry(g, ink_, 2.1f, round_);
        g->Release();
    }
    void Thrown(float t, Pt a, Pt b) {
        const float cx = (a.x + b.x) / 2, cy = (a.y + b.y) / 2 + kSag, e = 1 - powf(1 - Span(t, kThrow, kMeet), 1.8f);
        for (const Pt h : {a, b}) {
            const float tx = Lerp(h.x, cx, e), ty = Lerp(h.y, cy, e) - 210 * sinf(kPi * e);
            std::vector<Pt> p;
            for (int i = 0; i <= 44; ++i) {
                const float v = static_cast<float>(i) / 44, slack = (4 * (v / 2) * (1 - v / 2) - v) * kSag * e;
                const float wig = 26 * (1 - e) * sinf(v * 13 - t * 21) * sinf(kPi * v), wrap = -70 * sinf(kPi * e) * sinf(kPi * v);
                p.push_back(P(Lerp(h.x, tx, v), Lerp(h.y, ty, v) + slack + wig + wrap));
            }
            Rope(p), Glow(kWarm, tx, ty, 95, 95, 0.9f), Dot(tx, ty, 3.6f, 0xFFFFFF);
        }
    }
    void Tied(float d, Pt a, Pt b) {
        const float sag = Lerp(kSag, 10, 1 - expf(-3.2f * d) * cosf(7 * d)), swing = 15 * expf(-1.3f * d);
        const auto rope_y = [&](float u) { return Lerp(a.y, b.y, u) + sag * 4 * u * (1 - u) + swing * sinf(3 * kPi * u) * sinf(17 * d) + 0.3f * swing * sinf(8 * kPi * u) * sinf(31 * d); };
        std::vector<Pt> p;
        for (int i = 0; i <= 120; ++i) p.push_back(P(Lerp(a.x, b.x, static_cast<float>(i) / 120), rope_y(static_cast<float>(i) / 120)));
        Rope(p);
        static constexpr float kRuns[3][2] = {{0, 0.6f}, {2.2f, 1.3f}, {4.2f, 1.5f}};
        for (const auto& r : kRuns)
            for (const float side : {-1.0f, 1.0f}) {
                const float q = (d - r[0]) / r[1];
                if (q <= 0 || q >= 1) continue;
                const float run = Lerp(q, Smooth(q), 0.6f), u = 0.5f + side * 0.5f * run, x = Lerp(a.x, b.x, u), y = rope_y(u);
                const float shine = Smooth(q / 0.22f) * (1 - Smooth((q - 0.5f) / 0.5f));
                Glow(kWarm, x, y, 150 - 50 * q, 34 - 10 * q, 0.85f * shine), Dot(x, y, 2.8f * shine, 0xFFF6E6, shine);
            }
        const float kx = kWide / 2, ky = rope_y(0.5f);
        Glow(kWarm, kx, ky, 90, 90, 0.75f), Glow(kWarm, kx, ky, 1500, 60, 0.9f * expf(-2.2f * d)), Glow(kCold, kx, ky, 700, 700, 0.8f * expf(-2.4f * d));
        Dot(kx, ky, 4.2f, 0xFFF3E0);
        for (uint32_t i = 0; i < 34; ++i) {
            const float life = 1.2f + 2.2f * Rnd(i, 63);
            if (d > life) continue;
            const float an = 2 * kPi * Rnd(i, 61), r = Rnd(i, 62), speed = 60 + 300 * r * r, e = (1 - expf(-1.5f * d)) / 1.5f;
            Box(kx + cosf(an) * speed * e * 2, ky + sinf(an) * speed * e * 1.1f + 14 * d * d, 2, 2, 0xFFD6A0, 0.8f * (1 - d / life));
        }
        Name(d);
    }
    void Name(float d) { Line(title_, d, kTitleFoot, 1.15f), Line(under_, d, kUnderFoot, 2.1f), rt_->SetTransform(world_); }
    void Line(const std::vector<Letter>& line, float d, float foot, float from) {
        for (const Letter& l : line) {
            if (!l.shape) continue;
            const float late = from + fabsf(l.x + l.wide / 2 - kWide / 2) / kWide * 1.6f, u = Smooth((d - late) / 1.9f), white = Smooth((d - late - 0.7f) / 1.8f);
            if (u <= 0) continue;
            const UINT32 colour = static_cast<UINT32>(Lerp(255, 236, white)) << 16 | static_cast<UINT32>(Lerp(206, 240, white)) << 8 | static_cast<UINT32>(Lerp(150, 246, white));
            rt_->SetTransform(D2D1::Matrix3x2F::Translation(l.x, foot + 10 * (1 - Out3((d - late) / 2.6f))) * world_);
            ink_->SetColor(Rgb(colour, 0.95f * u)), rt_->FillGeometry(l.shape, ink_);
        }
    }
    void Fans(float a) {
        if (a <= 0.002f) return;
        D2D1_MATRIX_3X2_F base;
        rt_->GetTransform(&base);
        ink_->SetColor(Rgb(0xE9EEF5, a));
        for (const Letter& l : fan_)
            if (l.shape) rt_->SetTransform(D2D1::Matrix3x2F::Translation(l.x, 1010) * *D2D1::Matrix3x2F::ReinterpretBaseType(&base)), rt_->FillGeometry(l.shape, ink_);
        rt_->SetTransform(base);
    }

    static constexpr float kSag = 96, kStep = 17, kStride = 2 * kStep * 2.05f / 0.6f;
    ID2D1Factory* d2d_ = nullptr;
    ID2D1StrokeStyle* round_ = nullptr;
    ID2D1RenderTarget* rt_ = nullptr;
    ID2D1DeviceContext *more_ = nullptr, *far_more_ = nullptr;
    ID2D1BitmapRenderTarget *far_ = nullptr, *veil_ = nullptr;
    ID2D1LinearGradientBrush* sky_[1] = {};
    ID2D1RadialGradientBrush *glow_[2] = {}, *edge_ = nullptr;
    ID2D1BitmapBrush* grain_ = nullptr;
    ID2D1SolidColorBrush* ink_ = nullptr;
    std::vector<Letter> title_, under_, fan_;
    D2D1_RECT_F view_ = {0, 0, kWide, kHigh};
    std::vector<float> rain_;
    D2D1::Matrix3x2F world_ = D2D1::Matrix3x2F::Identity();
};

}
