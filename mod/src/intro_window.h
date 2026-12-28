#pragma once
#include "intro_draw.h"
#include "intro_card.h"
#include "intro_song.h"

namespace ds2coop {

constexpr uint32_t kTitleLines[] = {0x14E6F20, 0x14E6F10, 0x14E6F00, 0x14E6EF0, 0x14E6EE0, 0x14E6ED0,
                                    0x14E6EC0, 0x14E6DE0, 0x14E6DD0};
constexpr uint32_t kTitleDoes[] = {0x14DDD60, 0x14DE120, 0x14DE300, 0x14DE4D0, 0x14DE7A0, 0x14DE610, 0x14DE860, 0x14DF840, 0x14DF140};
constexpr int kTitleLineCount = 9;
constexpr double kIntroLimit = 16, kIntroStuck = 3;
constexpr uint32_t kDxgi = 0xA1BB598, kDxgiTable = 0x3229CA8;
static_assert(ARRAYSIZE(kTitleLines) == kTitleLineCount && ARRAYSIZE(kTitleDoes) == kTitleLineCount, "one function for each line");

struct IntroState {
    volatile LONG hold = 0;
    volatile LONG touched = 0;
    volatile LONG dead = 0, asked = 0;
    bool on = false;
    volatile LONG64 since = 0, alive = 0;
    HWND volatile window = nullptr;
    void (*hide)(HWND) = nullptr;
    HANDLE step = nullptr;
    volatile LONG playing = 0;
    HANDLE go = nullptr;
    Patch8 lines[kTitleLineCount];
    Detour keys;
    volatile LONG taken = 0, presses = 0, keys_dead = 0;
};
inline IntroState g_intro;
static_assert(offsetof(IntroState, touched) == offsetof(IntroState, hold) + 4, "the gates write it as hold + 4");

struct IntroClock {
    float from = intro::kFadeFrom, takes = intro::kEnd - intro::kFadeFrom;
    bool skipped = false;
};
inline float IntroSeen(IntroClock& c, float t, bool skip) {
    if (skip && !c.skipped && t < c.from) c.skipped = true, c.from = t, c.takes = 0.3f;
    return 1 - intro::Smooth((t - c.from) / c.takes);
}

struct GameScreen {
    int flip = -1;
    bool changing = false;
};
inline GameScreen LookAtGameScreen() {
    GameScreen g;
    __try {
        const BYTE* const o = Rd<const BYTE*>(g_echo.base, kDxgi);
        if (o && Rd<const BYTE*>(o, 0) == g_echo.base + kDxgiTable) g.flip = Rd<BYTE>(o, 0xA) == 1, g.changing = Rd<BYTE>(o, 0xB) != 0;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        g = {};
    }
    return g;
}
inline bool CanBeSeen(int windows_says, int flip) { return windows_says != QUNS_RUNNING_D3D_FULL_SCREEN || flip == 1; }

inline int RefreshesEach(double refresh, bool by_card) {
    const double n = 1 / (60 * refresh);
    return (std::max)(1, static_cast<int>(by_card ? floor(n + 0.05) : ceil(n - 0.05)));
}
struct IntroBeat {
    double refresh = 0, length = 1.0 / 60, next = 0;
    bool lost = false;
    int uneven = 0;
    void Lose() { refresh = 0, length = 1.0 / 60, lost = true; }
    template <class Desk> void Start(Desk& desk, bool by_card) {
        refresh = desk.Refresh();
        if (refresh > 0) length = RefreshesEach(refresh, by_card) * refresh;
        next = desk.Now() + length;
    }
    double Coming(double now) {
        const double step = refresh > 0 ? refresh : length;
        if (now > next) next += ceil((now - next) / step) * step;
        return next;
    }
    template <class Desk> void Wait(Desk& desk) {
        const double from = desk.Now();
        bool waited = false;
        for (int n = 0; refresh > 0 && desk.Now() < next - (waited ? refresh * 0.3 : 0); ++n) {
            waited = true;
            if (n > length / refresh + 4 || !desk.WaitRefresh() || desk.Now() - from > length + 0.1) Lose();
        }
        if (refresh <= 0) desk.Rest(next - desk.Now());
        const double now = desk.Now(), off = now - next;
        if (refresh <= 0) next = off > length ? now : next;
        else if (waited && fabs(off) >= refresh * 0.3) next += off, uneven += 3;
        else if (waited) next += off * 0.1, refresh += off * 0.0025 * refresh / length, length += off * 0.0025, uneven -= uneven > 0;
        else next += floor(off / refresh) * refresh;
        next += length;
        if (uneven > 30) uneven = 0, Lose();
    }
};

struct IntroDesk {
    static constexpr int kMostPixels = 2560 * 1600;
    HWND window = nullptr, game = nullptr;
    HDC screen = nullptr, dc = nullptr;
    HBITMAP picture = nullptr;
    HGDIOBJ before = nullptr;
    int x = 0, y = 0, wide = 0, high = 0;
    int drawn_wide = 0, drawn_high = 0;
    bool was_down[256] = {}, by_card = false, had_place = false;
    int alpha = -1, windows_says = 0, lifted = 0;
    GameScreen screen_kind;
    double refresh = 0, on_top = 0;
    HANDLE timer = nullptr;
    ID2D1DCRenderTarget* plain = nullptr;
    IntroCard card;
    HMODULE user = nullptr, gdi = nullptr, shell = nullptr;

    template <class F> static F* Fn(HMODULE m, F*, const char* name) { return reinterpret_cast<F*>(GetProcAddress(m, name)); }
#define DS2_FN(module, name) Fn(module, static_cast<decltype(&::name)>(nullptr), #name)
    double Now() { return static_cast<double>(ds2coop::Now()) / static_cast<double>(g_echo.freq); }
    void Rest(double seconds) {
        if (seconds <= 0) return;
        if (!timer) timer = CreateWaitableTimerExW(nullptr, nullptr, CREATE_WAITABLE_TIMER_HIGH_RESOLUTION, TIMER_ALL_ACCESS);
        LARGE_INTEGER in;
        in.QuadPart = -static_cast<LONGLONG>(seconds * 1e7);
        if (timer && SetWaitableTimer(timer, &in, 0, nullptr, nullptr, FALSE)) WaitForSingleObject(timer, static_cast<DWORD>(seconds * 1000) + 100);
        else Sleep((std::max)(1ul, static_cast<DWORD>(seconds * 1000)));
    }
    bool InFront() {
        DWORD pid = 0;
        const HWND w = DS2_FN(user, GetForegroundWindow)();
        if (w) DS2_FN(user, GetWindowThreadProcessId)(w, &pid);
        return w && pid == GetCurrentProcessId() && (!game || w == game);
    }
    const char* Ready() {
        if (!user) {
            user = LoadLibraryExW(L"user32.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32), gdi = LoadLibraryExW(L"gdi32.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
            shell = LoadLibraryExW(L"shell32.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
            const auto dpi = user ? DS2_FN(user, SetThreadDpiAwarenessContext) : nullptr;
            if (dpi) dpi(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
        }
        if (!user || !gdi) return "Windows' own libraries are missing";
        game = nullptr;
        if (!InFront()) return had_place = false, "the game is not in front";
        game = DS2_FN(user, GetForegroundWindow)();
        RECT r = {};
        POINT at = {};
        if (!game || DS2_FN(user, IsIconic)(game) || !DS2_FN(user, GetClientRect)(game, &r) || !DS2_FN(user, ClientToScreen)(game, &at) || r.right < 640 || r.bottom < 360)
            return had_place = false, "the game's window has no size";
        const bool same = !had_place || (at.x == x && at.y == y && r.right == wide && r.bottom == high);
        x = at.x, y = at.y, wide = r.right, high = r.bottom, had_place = true;
        screen_kind = LookAtGameScreen();
        return !same || screen_kind.changing ? "the game is changing its window" : nullptr;
    }
    const char* Open() {
        QUERY_USER_NOTIFICATION_STATE how = QUNS_NOT_PRESENT;
        if (shell && SUCCEEDED(DS2_FN(shell, SHQueryUserNotificationState)(&how))) windows_says = how;
        if (!CanBeSeen(windows_says, screen_kind.flip)) return "the game has the whole screen for itself (exclusive)";
        WNDCLASSEXW c = {sizeof(c)};
        c.lpfnWndProc = DS2_FN(user, DefWindowProcW), c.hInstance = GetModuleHandleW(nullptr), c.lpszClassName = L"ds2coop.intro";
        c.hbrBackground = static_cast<HBRUSH>(DS2_FN(gdi, GetStockObject)(BLACK_BRUSH));
        DS2_FN(user, RegisterClassExW)(&c);
        window = DS2_FN(user, CreateWindowExW)(WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW | WS_EX_TOPMOST, c.lpszClassName, L"", WS_POPUP, x, y, wide, high, nullptr,
                                               nullptr, c.hInstance, nullptr);
        if (!window) return "no window";
        for (int k = 1; k < 255; ++k) was_down[k] = Down(k);
        Seen(1);
        g_intro.hide = &Hide, g_intro.window = window;
        DS2_FN(user, ShowWindow)(window, SW_SHOWNOACTIVATE);
        Talk();
        return nullptr;
    }
    static void Hide(HWND w) {
        const HMODULE u = GetModuleHandleW(L"user32.dll");
        if (u && w) DS2_FN(u, SetLayeredWindowAttributes)(w, 0, 0, LWA_ALPHA);
    }
    ID2D1RenderTarget* Drawer(intro::Strand& strand, bool with_card) {
        by_card = with_card, drawn_wide = wide, drawn_high = high;
        if (with_card) {
            if (!card.screen) card.FindScreen(DS2_FN(user, MonitorFromWindow)(game, MONITOR_DEFAULTTONEAREST));
            return card.Make(window, strand.Factory(), wide, high) ? card.draw : nullptr;
        }
        strand.Drop(), card.DropDrawing();
        if (static_cast<long long>(wide) * high > kMostPixels) drawn_wide = (wide + 1) / 2, drawn_high = (high + 1) / 2;
        BITMAPINFO b = {};
        b.bmiHeader.biSize = sizeof(b.bmiHeader), b.bmiHeader.biWidth = drawn_wide, b.bmiHeader.biHeight = -drawn_high, b.bmiHeader.biPlanes = 1, b.bmiHeader.biBitCount = 32;
        void* px = nullptr;
        screen = DS2_FN(user, GetDC)(window), dc = screen ? DS2_FN(gdi, CreateCompatibleDC)(screen) : nullptr;
        picture = dc ? DS2_FN(gdi, CreateDIBSection)(dc, &b, DIB_RGB_COLORS, &px, nullptr, 0) : nullptr;
        if (!picture) return nullptr;
        before = DS2_FN(gdi, SelectObject)(dc, picture);
        const D2D1_RENDER_TARGET_PROPERTIES how = D2D1::RenderTargetProperties(D2D1_RENDER_TARGET_TYPE_SOFTWARE, D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_IGNORE), 96, 96);
        const RECT all = {0, 0, drawn_wide, drawn_high};
        return SUCCEEDED(strand.Factory()->CreateDCRenderTarget(&how, &plain)) && SUCCEEDED(plain->BindDC(dc, &all)) ? plain : nullptr;
    }
    double Refresh() {
        MONITORINFOEXW m = {};
        m.cbSize = sizeof(m);
        DEVMODEW mode = {};
        mode.dmSize = sizeof(mode);
        const bool known = card.screen && DS2_FN(user, GetMonitorInfoW)(DS2_FN(user, MonitorFromWindow)(game, MONITOR_DEFAULTTONEAREST), &m) &&
                           DS2_FN(user, EnumDisplaySettingsW)(m.szDevice, ENUM_CURRENT_SETTINGS, &mode) && mode.dmDisplayFrequency >= 24;
        return refresh = known ? 1.0 / mode.dmDisplayFrequency : 0;
    }
    bool WaitRefresh() { return card.WaitRefresh(); }
    bool Down(int key) { return (DS2_FN(user, GetAsyncKeyState)(key) & 0x8000) != 0; }
    bool Pressed() {
        bool hit = false;
        for (int k = 1; k < 255; ++k) {
            if (k == VK_SNAPSHOT || (k >= VK_BROWSER_BACK && k <= VK_LAUNCH_APP2)) continue;
            const bool down = Down(k);
            hit = hit || (down && !was_down[k]), was_down[k] = down;
        }
        return hit;
    }
    bool AnyDown() {
        for (int k = 1; k < 255; ++k)
            if (Down(k)) return true;
        return false;
    }
    void Seen(float a) {
        const int now = static_cast<int>(a * 255 + 0.5f);
        if (now != alpha) alpha = now, DS2_FN(user, SetLayeredWindowAttributes)(window, 0, static_cast<BYTE>(now), LWA_ALPHA);
    }
    int Ahead() { return by_card ? IntroCard::kSheets - 1 : 1; }
    bool Flush() { return by_card ? card.Flush() : DS2_FN(gdi, GdiFlush)() != 0; }
    bool Finished(int ahead) { return !by_card || card.Finished(ahead); }
    void Skip() { card.Skip(); }
    bool Show() {
        bool good = true;
        if (by_card) good = card.Put();
        else if (drawn_wide == wide && drawn_high == high) DS2_FN(gdi, BitBlt)(screen, 0, 0, wide, high, dc, 0, 0, SRCCOPY);
        else DS2_FN(gdi, SetStretchBltMode)(screen, COLORONCOLOR), DS2_FN(gdi, StretchBlt)(screen, 0, 0, drawn_wide * 2, drawn_high * 2, dc, 0, 0, drawn_wide, drawn_high, SRCCOPY);
        if (Now() - on_top > 0.5 && (on_top = Now(), !Above()))
            ++lifted, DS2_FN(user, SetWindowPos)(window, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_NOOWNERZORDER | SWP_NOSENDCHANGING);
        Talk();
        return good;
    }
    bool Above() {
        const auto next = DS2_FN(user, GetWindow);
        HWND w = next(window, GW_HWNDNEXT);
        for (int i = 0; w && w != game && i < 1000; ++i) w = next(w, GW_HWNDNEXT);
        return w == game;
    }
    void Talk() {
        MSG m;
        while (DS2_FN(user, PeekMessageW)(&m, nullptr, 0, 0, PM_REMOVE)) DS2_FN(user, DispatchMessageW)(&m);
    }
    double Begin() {
        g_song.Begin();
        for (const double from = Now(); g_song.Playing() && Now() - from < 0.5; Sleep(1))
            if (g_song.Heard() > 0) return Now() - g_song.Heard();
        return Now();
    }
    void Loud(float k) { g_song.Loud(k); }
    void Close() {
        g_intro.window = nullptr;
        if (window) DS2_FN(user, ShowWindow)(window, SW_HIDE);
        card.Drop(), intro::Free(plain);
        if (picture) DS2_FN(gdi, SelectObject)(dc, before), DS2_FN(gdi, DeleteObject)(picture);
        if (dc) DS2_FN(gdi, DeleteDC)(dc);
        if (screen) DS2_FN(user, ReleaseDC)(window, screen);
        if (window) DS2_FN(user, DestroyWindow)(window);
        window = nullptr, screen = dc = nullptr, picture = nullptr;
        g_song.End();
    }
#undef DS2_FN
};

struct IntroRun {
    const char* end = "";
    int frames = 0, late = 0, unready = 0;
    double seconds = 0, longest = 0, waited = 0, length = 0;
    double usual = 0, most = 0;
    bool by_card = false, beat = false, lost = false;
};
inline bool HoldMenu(IntroState& s) {
    InterlockedExchange64(&s.since, Now()), InterlockedExchange64(&s.alive, Now());
    InterlockedExchange(&s.hold, 1);
    return !s.touched;
}
template <class Desk> inline IntroRun PlayIntro(Desk& desk, intro::Strand& strand, IntroState& s) {
    IntroRun run;
    run.end = desk.Ready();
    if (run.end) {
        InterlockedExchange(&s.hold, 0);
        const double from = desk.Now();
        for (double since = -1;;) {
            if (s.touched) return run.waited = desk.Now() - from, run.end = "the menu was used before the game came to the front", run;
            const bool good = !desk.Ready();
            const double now = desk.Now();
            if (!good) since = -1;
            else if (since < 0) since = now;
            else if (now - since >= 0.3) break;
            desk.Rest(0.05);
        }
        run.end = nullptr, run.waited = desk.Now() - from;
        if (!HoldMenu(s)) run.end = "the menu was used before it began";
    }
    if (!run.end) run.end = desk.Open();
    ID2D1RenderTarget* rt = nullptr;
    const auto draw = [&](double t) {
        rt->BeginDraw();
        rt->SetTransform(D2D1::Matrix3x2F::Identity());
        rt->Clear(D2D1::ColorF(0, 1.0f));
        strand.Draw(static_cast<float>(t), static_cast<float>(desk.drawn_wide), static_cast<float>(desk.drawn_high));
        return SUCCEEDED(rt->EndDraw());
    };
    const auto ready = [&](bool with_card) {
        rt = desk.Drawer(strand, with_card);
        if (!rt || !strand.Use(rt)) return false;
        const double warm[] = {0.5, 5.0, 6.3, 9.0, 11.0, 0.0};
        for (int i = 0; i < 6; ++i) {
            if (!draw(warm[i]) || !desk.Flush()) return false;
            if (i < 5) desk.Skip();
            InterlockedExchange64(&s.alive, Now());
        }
        for (const double from = desk.Now(); !desk.Finished(0) && desk.Now() - from < 1;) desk.Rest(0.001);
        return desk.Show();
    };
    if (!run.end) {
        run.by_card = ready(true);
        if (!run.by_card && !ready(false)) run.end = "nothing to draw with";
    }
    if (!run.end) {
        IntroClock clock;
        IntroBeat beat;
        static float between[2400];
        double start = 0, last = 0, moment[8] = {};
        int have = 0;
        const auto forget = [&] { std::copy(moment + 1, moment + have, moment), --have; };
        beat.Start(desk, run.by_card);
        run.length = beat.length, run.beat = beat.refresh > 0;
        start = desk.Begin();
        for (;;) {
            const double at = beat.Coming(desk.Now());
            if (!desk.InFront()) { run.end = "the game is not in front any more"; break; }
            const bool pressed = desk.Pressed();
            const float seen = IntroSeen(clock, static_cast<float>(at - start), pressed || s.hold == 2);
            run.seconds = at - start;
            if (clock.skipped) desk.Loud(seen);
            if (seen <= 0) { run.end = clock.skipped ? "skipped" : "played to its end"; break; }
            if (run.seconds > kIntroLimit || !s.hold) { run.end = "it took too long"; break; }
            bool good = true;
            for (bool first = true; good && have < desk.Ahead() && (first || desk.Now() < at - beat.length * 0.5); first = false) {
                const double from = desk.Now(), when = have ? moment[have - 1] + beat.length : at;
                good = draw(when - start) && desk.Flush();
                moment[have++] = when, run.longest = (std::max)(run.longest, desk.Now() - from);
            }
            if (!good) { run.end = "a picture could not be drawn"; break; }
            beat.Wait(desk);
            while (have > 1 && moment[1] < at + beat.length * 0.5 && desk.Finished(1)) forget(), desk.Skip();
            if (!desk.Finished(0)) { ++run.unready; continue; }
            desk.Seen(seen);
            const double now = desk.Now();
            forget();
            if (!desk.Show()) { run.end = "a picture could not be shown"; break; }
            if (last > 0 && run.frames <= static_cast<int>(ARRAYSIZE(between))) between[run.frames - 1] = static_cast<float>(now - last), run.late += now - last > run.length * 1.5;
            last = now, ++run.frames;
            InterlockedExchange64(&s.alive, Now());
            InterlockedExchange(&s.playing, 1);
            if (s.step) SetEvent(s.step);
        }
        InterlockedExchange(&s.playing, 0);
        if (s.step) SetEvent(s.step);
        run.lost = beat.lost;
        const int n = (std::min)(run.frames - 1, static_cast<int>(ARRAYSIZE(between)));
        if (n > 0) std::sort(between, between + n), run.usual = between[n * 19 / 20], run.most = between[n - 1];
    }
    strand.Drop(), desk.Close();
    if (s.hold) {
        for (double from = desk.Now(); desk.AnyDown() && desk.Now() - from < 1;) desk.Rest(0.01);
        desk.Rest(0.1);
    }
    InterlockedExchange(&s.hold, 0);
    return run;
}

inline DWORD WINAPI IntroThread(void*) {
    static intro::Strand strand;
    IntroState& s = g_intro;
    Guarded(&s.dead, "the intro", [&] {
        const bool ready = strand.Open();
        WaitForSingleObject(s.go, INFINITE);
        IntroRun run;
        run.end = "its shapes could not be made";
        IntroDesk desk;
        if (ready) run = PlayIntro(desk, strand, s);
        strand.Close();
        Event("intro: %s; %d pictures in %.1f s, the longest took %.0f ms, %d x %d, music %s", run.end, run.frames, run.seconds, run.longest * 1000, desk.wide, desk.high, g_song.heard > 0 ? "played" : "did not play");
        Event("intro, more: drawn by %s%s%s (%08lX) at %d x %d | the screen refreshes every %.3f ms%s, a picture should stay %.2f ms; from one to the next: 19 of 20 up to %.1f ms, the longest %.1f ms, %d stayed too long, %d times none was finished in time",
              run.by_card ? "the card" : run.frames ? "the processor" : "nobody", *desk.card.failed ? ", the card: " : "", desk.card.failed, desk.card.why, desk.drawn_wide, desk.drawn_high, desk.refresh * 1000,
              run.lost ? " (then it was not heard any more)" : run.beat ? "" : " (not waited for)", run.length * 1000, run.usual * 1000, run.most * 1000, run.late, run.unready);
        Event("intro, the screen: Windows says %d (3: the screen is the game's alone), the game's pictures are of the flip kind: %d (-1: not known) | waited %.1f s for the game to come to the front | the game had come over the intro's window %d times | kept from the menu: %ld, presses %ld",
              desk.windows_says, desk.screen_kind.flip, run.waited, desk.lifted, s.taken, s.presses);
    });
    InterlockedExchange(&s.playing, 0);
    g_song.End();
    InterlockedExchange(&s.hold, 0);
    return 0;
}
inline void IntroNow() {
    IntroState& s = g_intro;
    if (!s.on || s.dead || !s.go || InterlockedExchange(&s.asked, 1)) return;
    HoldMenu(s);
    SetEvent(s.go);
}
inline void IntroStep() {
    IntroState& s = g_intro;
    if (!s.hold) return;
    const double now = static_cast<double>(Now()), second = static_cast<double>(g_echo.freq);
    if (now - static_cast<double>(s.since) <= (kIntroLimit + 2) * second && now - static_cast<double>(s.alive) <= kIntroStuck * second) {
        if (s.playing && s.step) WaitForSingleObject(s.step, 25);
        return;
    }
    InterlockedExchange(&s.hold, 0);
    if (s.hide && s.window) s.hide(s.window);
    InterlockedExchange(&g_song.stop, 1);
}

constexpr uint32_t kGameWindow = 0xD30890;
enum class IntroKey : int { Pass, Take, Press };
inline IntroKey IntroHears(UINT m, const RAWINPUT* raw) {
    const auto left_alone = [](UINT k) { return k == VK_SNAPSHOT || k == VK_MENU || k == VK_LMENU || k == VK_RMENU || k == VK_LWIN || k == VK_RWIN || (k >= VK_BROWSER_BACK && k <= VK_LAUNCH_APP2); };
    switch (m) {
        case WM_KEYDOWN: case WM_LBUTTONDOWN: case WM_RBUTTONDOWN: case WM_MBUTTONDOWN: case WM_XBUTTONDOWN:
        case WM_LBUTTONDBLCLK: case WM_RBUTTONDBLCLK: case WM_MBUTTONDBLCLK: case WM_XBUTTONDBLCLK: return IntroKey::Press;
        case WM_CHAR: case WM_MOUSEMOVE: case WM_MOUSEWHEEL: case WM_MOUSEHWHEEL: return IntroKey::Take;
        case WM_INPUT: break;
        default: return IntroKey::Pass;
    }
    if (!raw) return IntroKey::Take;
    if (raw->header.dwType == RIM_TYPEKEYBOARD) return (raw->data.keyboard.Flags & RI_KEY_BREAK) || left_alone(raw->data.keyboard.VKey) ? IntroKey::Pass : IntroKey::Press;
    if (raw->header.dwType != RIM_TYPEMOUSE) return IntroKey::Pass;
    constexpr USHORT down = RI_MOUSE_BUTTON_1_DOWN | RI_MOUSE_BUTTON_2_DOWN | RI_MOUSE_BUTTON_3_DOWN | RI_MOUSE_BUTTON_4_DOWN | RI_MOUSE_BUTTON_5_DOWN;
    constexpr USHORT up = RI_MOUSE_BUTTON_1_UP | RI_MOUSE_BUTTON_2_UP | RI_MOUSE_BUTTON_3_UP | RI_MOUSE_BUTTON_4_UP | RI_MOUSE_BUTTON_5_UP;
    const USHORT does = raw->data.mouse.usButtonFlags;
    return does & down ? IntroKey::Press : does & up ? IntroKey::Pass : IntroKey::Take;
}
inline volatile LONG64 g_keys_held = 0;
inline bool KeysHeld() { return g_keys_held && Now() - g_keys_held < g_echo.freq; }
inline bool IntroTakes(IntroState& s, UINT m, const RAWINPUT* raw) {
    if (!s.hold && !KeysHeld()) return false;
    const IntroKey k = IntroHears(m, raw);
    if (k == IntroKey::Pass) return false;
    InterlockedIncrement(&s.taken);
    if (k == IntroKey::Press && s.playing) InterlockedIncrement(&s.presses), InterlockedCompareExchange(&s.hold, 2, 1);
    return true;
}
inline LRESULT CALLBACK GameWindowHook(HWND w, UINT m, WPARAM a, LPARAM b) {
    IntroState& s = g_intro;
    if ((s.hold || KeysHeld()) && !s.keys_dead) {
        bool takes = false;
        const HMODULE user = GetModuleHandleW(L"user32.dll");
        Guarded(&s.keys_dead, "the keys while the intro plays", [&] {
            RAWINPUT raw = {};
            UINT size = sizeof(raw);
            const bool read = m == WM_INPUT && user && IntroDesk::Fn(user, static_cast<decltype(&::GetRawInputData)>(nullptr), "GetRawInputData")(reinterpret_cast<HRAWINPUT>(b), RID_INPUT, &raw, &size, sizeof(RAWINPUTHEADER)) != static_cast<UINT>(-1);
            takes = user && (m != WM_INPUT || read) && IntroTakes(s, m, read ? &raw : nullptr);
        });
        if (takes) return m == WM_INPUT ? IntroDesk::Fn(user, static_cast<decltype(&::DefWindowProcW)>(nullptr), "DefWindowProcW")(w, m, a, b) : 0;
    }
    return reinterpret_cast<LRESULT(CALLBACK*)(HWND, UINT, WPARAM, LPARAM)>(s.keys.call_original)(w, m, a, b);
}

inline void PutGate(BYTE* p, const volatile LONG* hold, const BYTE* does) {
    const BYTE ask[] = {0xF0, 0x83, 0x48, 0x04, 0x01, 0x83, 0x38, 0x00, 0x75, 0x0E}, held[] = {0xC7, 0x00, 0x02, 0x00, 0x00, 0x00, 0x33, 0xC0, 0xC3};
    p[0] = 0x48, p[1] = 0xB8, memcpy(p + 2, &hold, 8);
    memcpy(p + 10, ask, 10), PutAbsJump(p + 20, does), memcpy(p + 34, held, 9);
}
inline bool PrepareIntro(NearPage& page) {
    IntroState& s = g_intro;
    s.on = false;
    for (int i = 0; i < kTitleLineCount; ++i) {
        BYTE* const at = g_echo.base + kTitleLines[i];
        BYTE now[8] = {0xE9, 0, 0, 0, 0, 0xCC, 0xCC, 0xCC}, then[8] = {0xE9, 0, 0, 0, 0, 0xCC, 0xCC, 0xCC};
        BYTE* const gate = page.Take();
        if (!gate) return false;
        PutGate(gate, &s.hold, g_echo.base + kTitleDoes[i]);
        const int32_t to = static_cast<int32_t>(kTitleDoes[i]) - static_cast<int32_t>(kTitleLines[i]) - 5, ours = static_cast<int32_t>(gate - at) - 5;
        memcpy(now + 1, &to, 4), memcpy(then + 1, &ours, 4);
        if (!s.lines[i].Prepare(at, now, then)) return false;
    }
    static const BYTE window[] = {0x40, 0x53, 0x55, 0x56, 0x57, 0x41, 0x54, 0x41, 0x56, 0x41, 0x57, 0x48, 0x83, 0xEC, 0x60}, given[] = {0x48, 0x8D, 0x05, 0x46, 0x11, 0x00, 0x00};
    if (memcmp(g_echo.base + kGameWindow, window, sizeof(window)) || memcmp(g_echo.base + 0xD2F743, given, sizeof(given)) ||
        !s.keys.Prepare(page, g_echo.base + kGameWindow, reinterpret_cast<const void*>(&GameWindowHook), 11)) return false;
    return s.on = true;
}
inline void CloseIntro() {
    for (Patch8& l : g_intro.lines) l.Disable();
    g_intro.keys.Disable();
    g_intro.on = false, InterlockedExchange(&g_intro.hold, 0);
}
inline void OpenIntro(bool play) {
    IntroState& s = g_intro;
    if (!s.on || !g_title.on) return CloseIntro();
    for (Patch8& l : s.lines)
        if (!l.Enable()) return CloseIntro();
    if (!s.keys.Enable()) return CloseIntro();
    if (!play) return;
    s.go = CreateEventW(nullptr, TRUE, FALSE, nullptr), s.step = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    const HANDLE t = s.go ? CreateThread(nullptr, 0, &IntroThread, nullptr, 0, nullptr) : nullptr;
    if (!t) return CloseIntro();
    CloseHandle(t);
}

}
