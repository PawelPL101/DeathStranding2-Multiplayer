#pragma once
#include "setup_view.h"
#include <d2d1.h>
#include <d2d1helper.h>
#include <dwrite_1.h>
#include <algorithm>
#include <cmath>
#include <map>

namespace setup {

template <class T>
void Release(T*& p) {
    if (p) p->Release(), p = nullptr;
}

constexpr float kW = 920, kH = 660;
constexpr UINT32 kInk = 0xE9EEF5, kAmber = 0xF2B25C, kWarm = 0xFFEACB, kRed = 0xFF5B3A, kBlue = 0x5FA8E0;
constexpr float kPi = 3.14159265f;
constexpr float kLeft = 48, kTextWidth = 632;
constexpr float kStrandY = kH - 204, kStrandX0 = 62, kStrandX1 = kW - 62;
constexpr float kWordsClear = 16;
constexpr float kButtonTop = kH - 116, kButtonBottom = kH - 70;
constexpr int kMaxButtons = 6;

enum Style { kHead, kKicker, kBody, kSmall, kButton, kStyles };
struct StyleSpec {
    float size;
    DWRITE_FONT_WEIGHT weight;
    float track;
};
constexpr StyleSpec kStyle[kStyles] = {
    {40.0f, DWRITE_FONT_WEIGHT_LIGHT, 3.0f},
    {12.0f, DWRITE_FONT_WEIGHT_SEMI_BOLD, 3.2f},
    {15.5f, DWRITE_FONT_WEIGHT_SEMI_LIGHT, 0.25f},
    {11.0f, DWRITE_FONT_WEIGHT_NORMAL, 2.4f},
    {13.5f, DWRITE_FONT_WEIGHT_SEMI_BOLD, 3.6f},
};

inline float Clamp01(float x) { return x < 0 ? 0 : x > 1 ? 1 : x; }
inline float Out(float x) {
    x = 1 - Clamp01(x);
    return 1 - x * x * x;
}
inline float Smooth(float x) {
    x = Clamp01(x);
    return x * x * (3 - 2 * x);
}
inline UINT32 Mix(UINT32 a, UINT32 b, float k) {
    k = Clamp01(k);
    UINT32 out = 0;
    for (int shift = 0; shift <= 16; shift += 8) {
        const float x = static_cast<float>(a >> shift & 255), y = static_cast<float>(b >> shift & 255);
        out |= static_cast<UINT32>(x + (y - x) * k + 0.5f) << shift;
    }
    return out;
}
inline float Rnd(uint32_t i, uint32_t salt) {
    uint32_t x = (i + 1) * 0x9E3779B1u ^ (salt + 1) * 0x85EBCA77u;
    x ^= x >> 15, x *= 0x2C1B3C6Du, x ^= x >> 12, x *= 0x297A2D39u, x ^= x >> 15;
    return static_cast<float>(x & 0xFFFFFF) / 16777216.0f;
}

struct Anim {
    double start = 0;
    double view_at = 0;
    double step_at = 0;
    int step_seen = -2;
    float lit = 0;
    float pluck[5] = {};
    double pluck_at[5] = {-100, -100, -100, -100, -100};
    double full_at = -100;
    double fail_at = -100;
    float turn = 0, spin = 1;
    float closed = 0, warm = 0;
    float hover[kMaxButtons] = {}, press[kMaxButtons] = {};
    float close_hover = 0;
    int hot = -1, down = -1;
    int focus = -1;
};
inline void Pluck(Anim& a, int stretch, float how, double now) {
    if (stretch < 0 || stretch > 4) return;
    a.pluck[stretch] = how, a.pluck_at[stretch] = now;
}
inline void Advance(const View& v, Anim& a, double now, float dt) {
    if (v.active != a.step_seen) a.step_seen = v.active, a.step_at = now;
    float target = static_cast<float>(v.lit);
    if (v.tone == Tone::Work && v.active >= 0) target = static_cast<float>(v.active) + 0.12f + 0.74f * (1 - expf(-static_cast<float>(now - a.step_at) / 2.4f));
    const float before = a.lit;
    a.lit += (target - a.lit) * (1 - expf(-dt * (target < a.lit ? 4.5f : 3.4f)));
    if (fabsf(target - a.lit) < 0.003f) a.lit = target;
    for (int k = 1; k <= 5; ++k)
        if (before < static_cast<float>(k) - 0.02f && a.lit >= static_cast<float>(k) - 0.02f) {
            Pluck(a, k - 1, 4.0f, now), Pluck(a, k, 6.5f, now);
            if (k == 5) a.full_at = now;
        }
    const float spin = v.tone == Tone::Work ? 3.4f : v.tone == Tone::Wait ? 1.7f : v.tone == Tone::Bad ? 0.1f : v.tone == Tone::Good ? 0.45f : 1.0f;
    a.spin += (spin - a.spin) * (1 - expf(-dt * 2.4f)), a.turn = fmodf(a.turn + dt * a.spin * 20, 3600.0f);
    a.closed += ((v.lit >= 5 ? 1.0f : 0.0f) - a.closed) * (1 - expf(-dt * 2.0f));
    a.warm += ((v.tone == Tone::Good || v.tone == Tone::Bad ? 1.0f : v.tone == Tone::Work ? 0.4f : 0.0f) - a.warm) * (1 - expf(-dt * 3.0f));
    const float quick = 1 - expf(-dt * 16);
    for (int i = 0; i < kMaxButtons; ++i) a.hover[i] += ((a.hot == i || a.focus == i ? 1.0f : 0.0f) - a.hover[i]) * quick, a.press[i] += ((a.down == i && a.hot == i ? 1.0f : 0.0f) - a.press[i]) * quick;
    a.close_hover += ((a.hot == -2 ? 1.0f : 0.0f) - a.close_hover) * quick;
}
inline void Changed(const View& v, Anim& a, double now) {
    a.view_at = now, a.focus = -1;
    if (v.failed >= 0) a.fail_at = now, Pluck(a, v.failed, 7.0f, now), Pluck(a, v.failed + 1, 4.0f, now);
}

class Painter {
   public:
    ID2D1Factory* d2d = nullptr;
    IDWriteFactory* dw = nullptr;
    IDWriteTextFormat* format[kStyles] = {};
    ID2D1StrokeStyle* round = nullptr;
    ID2D1RenderTarget* rt = nullptr;
    ID2D1SolidColorBrush* ink = nullptr;
    ID2D1LinearGradientBrush* sky = nullptr;
    ID2D1RadialGradientBrush* glow[4] = {};
    ID2D1RadialGradientBrush* shade = nullptr;
    std::map<wstring, IDWriteTextLayout*> layouts;

    bool Start() {
        if (FAILED(D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED, &d2d))) return false;
        if (FAILED(DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED, __uuidof(IDWriteFactory), reinterpret_cast<IUnknown**>(&dw)))) return false;
        for (int i = 0; i < kStyles; ++i) {
            if (FAILED(dw->CreateTextFormat(L"Bahnschrift", nullptr, kStyle[i].weight, DWRITE_FONT_STYLE_NORMAL, DWRITE_FONT_STRETCH_NORMAL, kStyle[i].size, L"en-us", &format[i]))) return false;
            format[i]->SetWordWrapping(DWRITE_WORD_WRAPPING_WRAP);
        }
        return SUCCEEDED(d2d->CreateStrokeStyle(D2D1::StrokeStyleProperties(D2D1_CAP_STYLE_ROUND, D2D1_CAP_STYLE_ROUND, D2D1_CAP_STYLE_ROUND, D2D1_LINE_JOIN_ROUND), nullptr, 0, &round));
    }
    void Drop() {
        Release(ink), Release(sky), Release(shade);
        for (ID2D1RadialGradientBrush*& g : glow) Release(g);
        rt = nullptr;
    }
    void End() {
        Drop();
        for (auto& l : layouts) l.second->Release();
        layouts.clear();
        for (IDWriteTextFormat*& f : format) Release(f);
        Release(round), Release(dw), Release(d2d);
    }
    bool Use(ID2D1RenderTarget* target) {
        Drop();
        rt = target;
        rt->SetTextAntialiasMode(D2D1_TEXT_ANTIALIAS_MODE_GRAYSCALE);
        if (FAILED(rt->CreateSolidColorBrush(D2D1::ColorF(kInk), &ink))) return false;
        ID2D1GradientStopCollection* stops = nullptr;
        const D2D1_GRADIENT_STOP night[3] = {{0.0f, D2D1::ColorF(0x04060A)}, {0.62f, D2D1::ColorF(0x090E16)}, {1.0f, D2D1::ColorF(0x0E151F)}};
        if (FAILED(rt->CreateGradientStopCollection(night, 3, &stops))) return false;
        HRESULT hr = rt->CreateLinearGradientBrush(D2D1::LinearGradientBrushProperties(D2D1::Point2F(0, 0), D2D1::Point2F(0, kH)), stops, &sky);
        Release(stops);
        const UINT32 colours[4] = {kInk, kAmber, kRed, kBlue};
        for (int i = 0; i < 4 && SUCCEEDED(hr); ++i) {
            const D2D1_GRADIENT_STOP soft[4] = {{0.0f, D2D1::ColorF(colours[i], 1.0f)}, {0.25f, D2D1::ColorF(colours[i], 0.42f)}, {0.6f, D2D1::ColorF(colours[i], 0.10f)}, {1.0f, D2D1::ColorF(colours[i], 0.0f)}};
            if (FAILED(hr = rt->CreateGradientStopCollection(soft, 4, &stops))) break;
            hr = rt->CreateRadialGradientBrush(D2D1::RadialGradientBrushProperties(D2D1::Point2F(0, 0), D2D1::Point2F(0, 0), 1, 1), stops, &glow[i]);
            Release(stops);
        }
        if (FAILED(hr)) return false;
        const D2D1_GRADIENT_STOP dark[3] = {{0.0f, D2D1::ColorF(0, 0.0f)}, {0.55f, D2D1::ColorF(0, 0.0f)}, {1.0f, D2D1::ColorF(0, 0.66f)}};
        if (FAILED(rt->CreateGradientStopCollection(dark, 3, &stops))) return false;
        hr = rt->CreateRadialGradientBrush(D2D1::RadialGradientBrushProperties(D2D1::Point2F(kW / 2, kH / 2), D2D1::Point2F(0, 0), kW * 0.78f, kH * 0.92f), stops, &shade);
        Release(stops);
        return SUCCEEDED(hr);
    }

    void Fill(float l, float t, float r, float b, UINT32 colour, float alpha) {
        if (alpha <= 0.002f) return;
        ink->SetColor(D2D1::ColorF(colour, alpha));
        rt->FillRectangle(D2D1::RectF(l, t, r, b), ink);
    }
    void Line(float x0, float y0, float x1, float y1, UINT32 colour, float alpha, float width) {
        if (alpha <= 0.002f) return;
        ink->SetColor(D2D1::ColorF(colour, alpha));
        rt->DrawLine(D2D1::Point2F(x0, y0), D2D1::Point2F(x1, y1), ink, width, round);
    }
    void Dot(float x, float y, float r, UINT32 colour, float alpha) {
        if (alpha <= 0.002f) return;
        ink->SetColor(D2D1::ColorF(colour, alpha));
        rt->FillEllipse(D2D1::Ellipse(D2D1::Point2F(x, y), r, r), ink);
    }
    void Ring(float x, float y, float r, UINT32 colour, float alpha, float width) {
        if (alpha <= 0.002f) return;
        ink->SetColor(D2D1::ColorF(colour, alpha));
        rt->DrawEllipse(D2D1::Ellipse(D2D1::Point2F(x, y), r, r), ink, width);
    }
    void Glow(int which, float x, float y, float rx, float ry, float alpha) {
        if (alpha <= 0.002f) return;
        glow[which]->SetCenter(D2D1::Point2F(x, y));
        glow[which]->SetRadiusX(rx), glow[which]->SetRadiusY(ry);
        glow[which]->SetOpacity(alpha);
        rt->FillEllipse(D2D1::Ellipse(D2D1::Point2F(x, y), rx, ry), glow[which]);
    }
    IDWriteTextLayout* Layout(Style s, const wstring& text, float width) {
        wchar_t head[40];
        swprintf_s(head, L"%d|%d|", static_cast<int>(s), static_cast<int>(width));
        const wstring key = head + text;
        const auto found = layouts.find(key);
        if (found != layouts.end()) return found->second;
        if (layouts.size() > 400) {
            for (auto& l : layouts) l.second->Release();
            layouts.clear();
        }
        IDWriteTextLayout* made = nullptr;
        if (FAILED(dw->CreateTextLayout(text.c_str(), static_cast<UINT32>(text.size()), format[s], width, 600, &made))) return nullptr;
        IDWriteTextLayout1* spaced = nullptr;
        if (SUCCEEDED(made->QueryInterface(__uuidof(IDWriteTextLayout1), reinterpret_cast<void**>(&spaced)))) {
            spaced->SetCharacterSpacing(0, kStyle[s].track, 0, DWRITE_TEXT_RANGE{0, static_cast<UINT32>(text.size())});
            spaced->Release();
        }
        return layouts[key] = made;
    }
    D2D1_SIZE_F Measure(Style s, const wstring& text, float width = 4000) {
        DWRITE_TEXT_METRICS m = {};
        if (IDWriteTextLayout* l = Layout(s, text, width)) l->GetMetrics(&m);
        return D2D1::SizeF(m.widthIncludingTrailingWhitespace - kStyle[s].track, m.height);
    }
    float Text(Style s, const wstring& text, float x, float y, UINT32 colour, float alpha, float width = 4000, int align = 0) {
        IDWriteTextLayout* l = Layout(s, text, width);
        if (!l) return 0;
        DWRITE_TEXT_METRICS m = {};
        l->GetMetrics(&m);
        if (alpha > 0.003f) {
            const float w = m.widthIncludingTrailingWhitespace - kStyle[s].track;
            ink->SetColor(D2D1::ColorF(colour, alpha));
            rt->DrawTextLayout(D2D1::Point2F(align == 1 ? x - w / 2 : align == 2 ? x - w : x, y), l, ink, D2D1_DRAW_TEXT_OPTIONS_NONE);
        }
        return m.height;
    }

    vector<D2D1_RECT_F> ButtonRects(const View& v) {
        vector<D2D1_RECT_F> rects;
        float x = kLeft;
        for (size_t i = 0; i < v.buttons.size() && i < kMaxButtons; ++i) {
            const float w = Measure(kButton, v.buttons[i].label).width;
            const float wide = i ? w + 30 : std::max(196.0f, w + 78);
            rects.push_back(D2D1::RectF(x, kButtonTop, x + wide, kButtonBottom));
            x += wide + (i ? 6.0f : 26.0f);
        }
        return rects;
    }
    static D2D1_RECT_F CloseRect() { return D2D1::RectF(kW - 72, 22, kW - 40, 54); }
    int Hit(const View& v, float x, float y) {
        const D2D1_RECT_F c = CloseRect();
        if (v.can_close && x >= c.left && x < c.right && y >= c.top && y < c.bottom) return -2;
        const vector<D2D1_RECT_F> rects = ButtonRects(v);
        for (size_t i = 0; i < rects.size(); ++i)
            if (x >= rects[i].left && x < rects[i].right && y >= rects[i].top && y < rects[i].bottom) return static_cast<int>(i);
        return -1;
    }

    D2D1_POINT_2F At(const Anim& a, float s, float t) const {
        s = std::min(std::max(s, 0.0f), 5.0f);
        const int stretch = std::min(static_cast<int>(s), 4);
        const float f = s - static_cast<float>(stretch), hang = sinf(kPi * f);
        float y = kStrandY + 5.0f * hang;
        y += 0.9f * hang * sinf(t * 1.1f + static_cast<float>(stretch) * 1.9f);
        const float age = t - static_cast<float>(a.pluck_at[stretch] - a.start);
        if (age >= 0 && age < 4)
            y += a.pluck[stretch] * expf(-age * 2.3f) * (hang * cosf(age * 20) + 0.35f * sinf(2 * kPi * f) * cosf(age * 40));
        return D2D1::Point2F(kStrandX0 + (kStrandX1 - kStrandX0) * s / 5, y);
    }
    ID2D1PathGeometry* Part(const Anim& a, float from, float to, float t) const {
        if (to - from < 0.004f) return nullptr;
        ID2D1PathGeometry* path = nullptr;
        ID2D1GeometrySink* sink = nullptr;
        if (FAILED(d2d->CreatePathGeometry(&path))) return nullptr;
        if (FAILED(path->Open(&sink))) return path->Release(), nullptr;
        sink->BeginFigure(At(a, from, t), D2D1_FIGURE_BEGIN_HOLLOW);
        const int n = std::max(2, static_cast<int>((to - from) * 28));
        for (int i = 1; i <= n; ++i) sink->AddLine(At(a, from + (to - from) * static_cast<float>(i) / static_cast<float>(n), t));
        sink->EndFigure(D2D1_FIGURE_END_OPEN);
        sink->Close(), sink->Release();
        return path;
    }
    void Stroke(ID2D1Geometry* g, UINT32 colour, float alpha, float width) {
        ink->SetColor(D2D1::ColorF(colour, alpha));
        rt->DrawGeometry(g, ink, width, round);
    }

    void Arc(float cx, float cy, float r, float from, float sweep, UINT32 colour, float alpha, float width) {
        if (alpha <= 0.002f || sweep < 0.5f) return;
        ID2D1PathGeometry* path = nullptr;
        ID2D1GeometrySink* sink = nullptr;
        if (FAILED(d2d->CreatePathGeometry(&path))) return;
        if (SUCCEEDED(path->Open(&sink))) {
            const int n = std::max(2, static_cast<int>(sweep / 3));
            for (int i = 0; i <= n; ++i) {
                const float angle = (from + sweep * static_cast<float>(i) / static_cast<float>(n)) * kPi / 180;
                const D2D1_POINT_2F p = D2D1::Point2F(cx + r * cosf(angle), cy + r * sinf(angle));
                if (i) sink->AddLine(p);
                else sink->BeginFigure(p, D2D1_FIGURE_BEGIN_HOLLOW);
            }
            sink->EndFigure(D2D1_FIGURE_END_OPEN);
            sink->Close(), sink->Release();
            Stroke(path, colour, alpha, width);
        }
        path->Release();
    }
    void Dial(const View& v, const Anim& a, float t) {
        const float cx = kW - 128, cy = 204, in = Out((t - 0.5f) / 1.5f);
        const UINT32 tint = Mix(kInk, v.tone == Tone::Bad ? kRed : kAmber, a.warm);
        Ring(cx, cy, 50, kInk, 0.09f * in, 1.0f);
        for (int i = 0; i < 72; ++i) {
            const float angle = (static_cast<float>(i) * 5 + a.turn * 0.3f) * kPi / 180, c = cosf(angle), s = sinf(angle);
            const bool longer = i % 6 == 0;
            Line(cx + 62 * c, cy + 62 * s, cx + (longer ? 70.0f : 65.5f) * c, cy + (longer ? 70.0f : 65.5f) * s, kInk, (longer ? 0.30f : 0.15f) * in, 1.0f);
        }
        const float sweep = 250 + 110 * Smooth(a.closed), from = -a.turn;
        Arc(cx, cy, 81, from, sweep, tint, (0.22f + 0.5f * a.warm) * in, 1.3f);
        if (a.closed < 0.98f) {
            const float angle = (from + sweep) * kPi / 180;
            Glow(v.tone == Tone::Bad ? 2 : 1, cx + 81 * cosf(angle), cy + 81 * sinf(angle), 12, 12, 0.5f * in), Dot(cx + 81 * cosf(angle), cy + 81 * sinf(angle), 2.2f, Mix(kWarm, kRed, v.tone == Tone::Bad ? a.warm : 0.0f), in);
        }
        for (int k = 0; k < 3; ++k) Arc(cx, cy, 95, a.turn * 1.7f + static_cast<float>(k) * 120, 26, kInk, 0.17f * in, 1.0f);
        Line(cx - 5, cy, cx + 5, cy, tint, 0.34f * in, 1.0f), Line(cx, cy - 5, cx, cy + 5, tint, 0.34f * in, 1.0f);
        Glow(v.tone == Tone::Bad ? 2 : 1, cx, cy, 70, 70, 0.10f * a.warm * in);
    }

    void Back(float t) {
        rt->FillRectangle(D2D1::RectF(0, 0, kW, kH), sky);
        Glow(3, kW * 0.86f, -60, 620, 470, 0.20f);
        Glow(1, 10, kH + 80, 560, 330, 0.085f);
        for (uint32_t i = 0; i < 9; ++i) {
            const float x = kW * (0.50f + 0.47f * Rnd(i, 1)), length = kH * (0.22f + 0.46f * Rnd(i, 2));
            const float sway = sinf(t * (0.22f + 0.2f * Rnd(i, 3)) + 6.283f * Rnd(i, 4)) * (5 + 9 * Rnd(i, 5)), alpha = 0.035f + 0.05f * Rnd(i, 6);
            float px = x, py = 0;
            for (int k = 1; k <= 10; ++k) {
                const float u = static_cast<float>(k) / 10, nx = x + sway * u * u, ny = length * u;
                Line(px, py, nx, ny, kInk, alpha * (1 - 0.85f * u), 1.0f);
                px = nx, py = ny;
            }
        }
        for (uint32_t i = 0; i < 120; ++i) {
            const float speed = 5 + 20 * Rnd(i, 11), life = (kH + 60) / speed;
            const float u = fmodf(t / life + Rnd(i, 12), 1.0f);
            const float y = kH + 30 - u * (kH + 60);
            const float x = kW * Rnd(i, 13) + sinf(t * (0.2f + 0.5f * Rnd(i, 14)) + 6.283f * Rnd(i, 15)) * (6 + 14 * Rnd(i, 16));
            const float size = Rnd(i, 17), r = 0.45f + 1.25f * size * size;
            const float alpha = (0.08f + 0.42f * Rnd(i, 18)) * Smooth(u / 0.12f) * Smooth((1 - u) / 0.3f) * (0.75f + 0.25f * sinf(t * 1.7f + static_cast<float>(i)));
            const bool gold = Rnd(i, 19) < 0.32f;
            Dot(x, y, r, gold ? kAmber : kInk, alpha);
            if (i % 15 == 0) Glow(gold ? 1 : 0, x, y, r * 7, r * 7, alpha * 0.32f);
        }
        const uint32_t flick = static_cast<uint32_t>(t * 10) % 4;
        for (uint32_t i = 0; i < 700; ++i) {
            const float x = floorf(kW * Rnd(i, 31 + flick)), y = floorf(kH * Rnd(i, 41 + flick));
            Fill(x, y, x + 1, y + 1, kInk, 0.03f);
        }
    }
    void Top(const View& v, const Anim& a, float t) {
        const float in = Out(t / 0.7f), y = 38;
        float px = kLeft + 3, py = y;
        for (int k = 1; k <= 12; ++k) {
            const float u = static_cast<float>(k) / 12, nx = kLeft + 3 + 24 * u, ny = y + 3.1f * sinf(kPi * u);
            Line(px, py, nx, ny, kWarm, 0.55f * in, 1.0f);
            px = nx, py = ny;
        }
        for (int k = 0; k < 4; ++k) {
            const float u = static_cast<float>(k) / 3;
            Dot(kLeft + 3 + 24 * u, y + 3.1f * sinf(kPi * u), k < 3 ? 2.3f : 2.6f, k < 3 ? kInk : kAmber, 0.95f * in);
        }
        const float w = Measure(kKicker, L"DEATH STRANDING 2: MULTIPLAYER").width;
        Text(kKicker, L"DEATH STRANDING 2: MULTIPLAYER", kLeft + 44, y - 8, kInk, 0.95f * in);
        if (v.test) Line(kLeft + 44 + w + 14, y - 5, kLeft + 44 + w + 14, y + 5, kInk, 0.3f * in, 1.0f);
        if (v.test) Text(kKicker, L"TEST BUILD", kLeft + 44 + w + 28, y - 8, kAmber, 0.95f * in);
        Line(kLeft, 66, kLeft + (kW - 2 * kLeft) * Out(t / 1.0f), 66, kInk, 0.13f, 1.0f);
        const D2D1_RECT_F c = CloseRect();
        const float cx = (c.left + c.right) / 2, cy = (c.top + c.bottom) / 2, h = a.close_hover, alpha = v.can_close ? (0.5f + 0.5f * h) * in : 0.14f;
        Ring(cx, cy, 13, kInk, 0.28f * h, 1.0f);
        Line(cx - 5.5f, cy - 5.5f, cx + 5.5f, cy + 5.5f, kInk, alpha, 1.3f), Line(cx + 5.5f, cy - 5.5f, cx - 5.5f, cy + 5.5f, kInk, alpha, 1.3f);
    }
    float words_end = 0;
    void Words(const View& v, float vt) {
        int n = 0;
        const auto in = [&] { return Out((vt - 0.05f * static_cast<float>(n++)) / 0.4f); };
        float e = in(), y = 92;
        if (!v.kicker.empty()) Text(kSmall, v.kicker, kLeft, y + (1 - e) * 8, kInk, 0.52f * e);
        e = in(), y = 110;
        const UINT32 accent = v.tone == Tone::Bad ? kRed : kAmber;
        y += Text(kHead, v.headline, kLeft - 2, y + (1 - e) * 10, v.tone == Tone::Bad ? kRed : kInk, e, kW - 2 * kLeft) + 8;
        Fill(kLeft, y, kLeft + 44 * e, y + 2, accent, 0.95f * e);
        y += 22;
        float fit = 1;
        {
            float words = 0, gaps = 0;
            for (const wstring& line : v.lines) words += Measure(kBody, line, kTextWidth).height, gaps += 7;
            if (!v.todo.empty()) gaps += 8;
            for (const wstring& line : v.todo) words += Measure(kBody, line, kTextWidth - 38).height, gaps += 7;
            if (!v.notice.empty()) words += Measure(kBody, v.notice, kTextWidth - 16).height, gaps += 10;
            else if (gaps > 0) gaps -= 7;
            const float room = kStrandY - kWordsClear - y;
            if (gaps > 0 && words + gaps > room) fit = std::max(0.25f, (room - words) / gaps);
        }
        for (const wstring& line : v.lines) {
            e = in();
            y += Text(kBody, line, kLeft, y + (1 - e) * 8, kInk, 0.88f * e, kTextWidth) + 7 * fit;
        }
        if (!v.todo.empty()) y += 8 * fit;
        for (size_t i = 0; i < v.todo.size(); ++i) {
            e = in();
            wchar_t number[8];
            swprintf_s(number, L"%02d", static_cast<int>(i + 1));
            Text(kKicker, number, kLeft, y + 3 + (1 - e) * 8, kAmber, 0.95f * e);
            y += Text(kBody, v.todo[i], kLeft + 38, y + (1 - e) * 8, kInk, 0.92f * e, kTextWidth - 38) + 7 * fit;
        }
        if (!v.notice.empty()) {
            y += 10 * fit, e = in();
            const float h = Measure(kBody, v.notice, kTextWidth - 16).height;
            Fill(kLeft, y + 2, kLeft + 2, y + h - 1, kAmber, 0.95f * e);
            Text(kBody, v.notice, kLeft + 16, y + (1 - e) * 8, kAmber, 0.96f * e, kTextWidth - 16);
            y += h;
        } else if (!v.lines.empty() || !v.todo.empty()) {
            y -= 7 * fit;
        }
        words_end = y;
    }
    void Strand(const View& v, const Anim& a, float t) {
        const float grown = Out((t - 0.3f) / 1.2f) * 5;
        const float lit = std::min(a.lit, grown);
        const bool bad = v.tone == Tone::Bad;
        if (ID2D1PathGeometry* whole = Part(a, 0, grown, t)) Stroke(whole, kInk, 0.22f, 1.2f), whole->Release();
        if (ID2D1PathGeometry* part = Part(a, 0, lit, t)) {
            Stroke(part, kAmber, 0.05f, 12.0f), Stroke(part, kAmber, 0.09f, 7.0f), Stroke(part, kAmber, 0.24f, 3.4f), Stroke(part, kWarm, 0.96f, 1.6f);
            part->Release();
        }
        if (lit > 0.03f && lit < 4.97f && fabsf(static_cast<float>(v.lit) - a.lit) > 0.004f) {
            const D2D1_POINT_2F p = At(a, lit, t);
            Glow(1, p.x, p.y, 18, 18, 0.6f), Dot(p.x, p.y, 2.3f, kWarm, 1.0f);
        }
        const float since_full = t - static_cast<float>(a.full_at - a.start);
        if (a.lit > 4.99f && grown > 4.99f && since_full > 1.2f) {
            const float u = fmodf(since_full - 1.2f, 4.2f) / 1.7f;
            if (u < 1) {
                const D2D1_POINT_2F p = At(a, 5 * Smooth(u), t);
                const float shine = sinf(kPi * u);
                Glow(0, p.x, p.y, 24, 24, 0.5f * shine), Dot(p.x, p.y, 2.4f, 0xFFFFFF, shine);
            }
        }
        const D2D1_POINT_2F home = At(a, 0, t);
        const float in = Out((t - 0.2f) / 0.6f);
        Glow(0, home.x, home.y, 20, 20, 0.30f * in), Dot(home.x, home.y, 5.2f, kInk, in);
        Text(kSmall, L"THIS PC", home.x - 6, home.y + 17, kInk, 0.72f * in);
        if (!v.tag.empty()) Text(kSmall, v.tag, home.x - 6, home.y + 33, kAmber, 0.95f * in);
        static const wchar_t* const names[4] = {L"GAME", L"SAVES", L"MOD", L"CHECK"};
        for (int k = 0; k < 4; ++k) {
            const float place = static_cast<float>(k + 1);
            if (grown < place) continue;
            const D2D1_POINT_2F p = At(a, place, t);
            const bool is_lit = lit >= place - 0.02f, failed = v.failed == k, active = v.active == k && !failed;
            float label = 0.42f;
            UINT32 colour = kInk;
            Dot(p.x, p.y, 6.4f, 0x0A0F17, 1.0f);
            if (failed) {
                const float since = t - static_cast<float>(a.fail_at - a.start), beat = 0.75f + 0.25f * sinf(t * 2.6f);
                Glow(2, p.x, p.y, 26, 26, 0.5f * beat), Ring(p.x, p.y, 7.5f, kRed, 0.95f, 1.5f);
                Line(p.x - 3, p.y - 3, p.x + 3, p.y + 3, kRed, 1.0f, 1.5f), Line(p.x + 3, p.y - 3, p.x - 3, p.y + 3, kRed, 1.0f, 1.5f);
                if (since >= 0 && since < 0.9f) Ring(p.x, p.y, 8 + 38 * Out(since / 0.9f), kRed, 0.6f * (1 - since / 0.9f), 1.2f);
                label = 1.0f, colour = kRed;
            } else if (is_lit) {
                Glow(1, p.x, p.y, 20, 20, 0.42f), Dot(p.x, p.y, 4.6f, kWarm, 1.0f);
                label = 0.92f;
            } else {
                Ring(p.x, p.y, 4.6f, kInk, 0.45f, 1.2f);
            }
            if (active) {
                const float beat = fmodf(t, 1.25f) / 1.25f;
                Ring(p.x, p.y, 6 + 15 * Out(beat), bad ? kRed : kAmber, 0.7f * (1 - beat), 1.3f);
                label = 1.0f, colour = kAmber;
            }
            Text(kSmall, names[k], p.x, p.y + 17, colour, label * in, 4000, 1);
        }
        if (grown >= 4.99f) {
            const D2D1_POINT_2F end = At(a, 5, t);
            const bool there = a.lit > 4.98f;
            Dot(end.x, end.y, 7.0f, 0x0A0F17, 1.0f);
            if (there) {
                Glow(1, end.x, end.y, 30, 30, 0.55f), Dot(end.x, end.y, 5.6f, kWarm, 1.0f);
                if (since_full >= 0 && since_full < 1.1f) Ring(end.x, end.y, 7 + 46 * Out(since_full / 1.1f), kAmber, 0.7f * (1 - since_full / 1.1f), 1.3f);
            } else {
                Ring(end.x, end.y, 5.4f, kInk, 0.5f, 1.2f);
            }
            Text(kSmall, L"READY", end.x + 6, end.y + 17, there ? kAmber : kInk, there ? 1.0f : 0.42f, 4000, 2);
        }
        if (!v.step_text.empty()) Text(kBody, v.step_text, kLeft, kStrandY + 60, kInk, 0.8f);
    }
    void Buttons(const View& v, const Anim& a, float t, float vt) {
        const vector<D2D1_RECT_F> rects = ButtonRects(v);
        const float in = Out((vt - 0.25f) / 0.4f);
        for (size_t i = 0; i < rects.size(); ++i) {
            const D2D1_RECT_F r = rects[i];
            const float h = a.hover[i], p = a.press[i], middle = (r.top + r.bottom) / 2;
            const float text_h = Measure(kButton, v.buttons[i].label).height;
            if (!i) {
                const float cut = 11;
                ID2D1PathGeometry* shape = nullptr;
                ID2D1GeometrySink* sink = nullptr;
                if (SUCCEEDED(d2d->CreatePathGeometry(&shape)) && SUCCEEDED(shape->Open(&sink))) {
                    const D2D1_POINT_2F corners[5] = {{r.right, r.top}, {r.right, r.bottom - cut}, {r.right - cut, r.bottom}, {r.left, r.bottom}, {r.left, r.top + cut}};
                    sink->BeginFigure(D2D1::Point2F(r.left + cut, r.top), D2D1_FIGURE_BEGIN_FILLED);
                    sink->AddLines(corners, 5);
                    sink->EndFigure(D2D1_FIGURE_END_CLOSED);
                    sink->Close(), sink->Release();
                    ink->SetColor(D2D1::ColorF(kAmber, (0.10f + 0.15f * h + 0.16f * p) * in));
                    rt->FillGeometry(shape, ink);
                    Stroke(shape, kAmber, (0.72f + 0.28f * h) * in, 1.2f);
                }
                Release(shape);
                if (h > 0.01f) {
                    const float run = fmodf(t * 0.75f, 1.0f), x = r.left + cut + (r.right - r.left - cut - 46) * Smooth(run);
                    Line(x, r.top, x + 46, r.top, kWarm, 0.9f * h * sinf(kPi * run), 1.6f);
                }
                Text(kButton, v.buttons[i].label, (r.left + r.right) / 2, middle - text_h / 2 + p, kInk, in, 4000, 1);
            } else {
                const float w = Measure(kButton, v.buttons[i].label).width, x = r.left + 15;
                Text(kButton, v.buttons[i].label, x, middle - text_h / 2 + p, kInk, (0.58f + 0.42f * h) * in);
                Line(x, middle + text_h / 2 + 3, x + w * h, middle + text_h / 2 + 3, kAmber, 0.95f * h, 1.2f);
            }
            if (a.focus == static_cast<int>(i)) {
                Line(r.left - 4, r.top - 4, r.left + 6, r.top - 4, kInk, 0.8f, 1.0f), Line(r.left - 4, r.top - 4, r.left - 4, r.top + 6, kInk, 0.8f, 1.0f);
                Line(r.right + 4, r.bottom + 4, r.right - 6, r.bottom + 4, kInk, 0.8f, 1.0f), Line(r.right + 4, r.bottom + 4, r.right + 4, r.bottom - 6, kInk, 0.8f, 1.0f);
            }
        }
    }
    void Bottom(const View& v) {
        const float y = kH - 36;
        const float w = Measure(kSmall, L"MADE BY PAWELPL101").width;
        Text(kSmall, L"MADE BY PAWELPL101", kLeft, y, kInk, 0.6f);
        Text(kSmall, L"FAN-MADE  \x00B7  NOT AFFILIATED WITH KOJIMA PRODUCTIONS OR SONY", kLeft + w + 22, y, kInk, 0.27f);
        if (!v.build.empty()) Text(kSmall, v.build, kW - kLeft, y, kInk, 0.42f, 4000, 2);
    }
    void Edge(float t) {
        rt->FillRectangle(D2D1::RectF(0, 0, kW, kH), shade);
        const float m = 15, arm = 13, alpha = 0.34f;
        const float xs[2] = {m, kW - m}, ys[2] = {m, kH - m};
        for (int i = 0; i < 2; ++i)
            for (int k = 0; k < 2; ++k) {
                Line(xs[i], ys[k], xs[i] + (i ? -arm : arm), ys[k], kInk, alpha, 1.0f);
                Line(xs[i], ys[k], xs[i], ys[k] + (k ? -arm : arm), kInk, alpha, 1.0f);
            }
        ink->SetColor(D2D1::ColorF(kInk, 0.09f));
        rt->DrawRectangle(D2D1::RectF(0.5f, 0.5f, kW - 0.5f, kH - 0.5f), ink, 1.0f);
        const float dark = 1 - Clamp01(t / 0.55f);
        Fill(0, 0, kW, kH, 0x000000, dark * dark);
    }
    void Paint(const View& v, const Anim& a, double now) {
        const float t = static_cast<float>(now - a.start), vt = static_cast<float>(now - a.view_at);
        Back(t), Dial(v, a, t), Top(v, a, t), Words(v, vt), Strand(v, a, t), Buttons(v, a, t, vt), Bottom(v), Edge(t);
    }
};

}
