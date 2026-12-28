#pragma once

namespace ds2coop {

constexpr wchar_t kJoinBig[] = L"STILL CONNECTING", kJoinSmall[] = L"You can't do anything until you're in. This can take up to a minute.";
constexpr double kJoinAsked = 1, kJoinScreenMost = 70;
constexpr BYTE kJoinDark = 225;
struct JoinScreen {
    volatile LONG64 asked = 0;
    volatile LONG64 until = 0;
    const wchar_t *volatile big = kJoinBig, *volatile small_ = kJoinSmall;
    volatile LONG runs = 0, dead = 0, shown = 0, not_seen = 0, no_window = 0;
};
inline JoinScreen g_join_screen, g_left_screen;
inline bool JoinScreenAsked(const JoinScreen& s, LONG64 now) { return now < s.until || (s.asked && now - s.asked < static_cast<LONG64>(kJoinAsked * static_cast<double>(g_echo.freq))); }

inline void DrawJoinScreen(const wchar_t* big, const wchar_t* small_, HMODULE user, HMODULE gdi, HDC dc, int wide, int high) {
#define DS2_FN(module, name) IntroDesk::Fn(module, static_cast<decltype(&::name)>(nullptr), #name)
    RECT all = {0, 0, wide, high};
    DS2_FN(user, FillRect)(dc, &all, static_cast<HBRUSH>(DS2_FN(gdi, GetStockObject)(BLACK_BRUSH)));
    DS2_FN(gdi, SetBkMode)(dc, TRANSPARENT);
    const auto line = [&](const wchar_t* text, int size, int weight, COLORREF colour, int middle) {
        const HFONT font = DS2_FN(gdi, CreateFontW)(-size, 0, 0, 0, weight, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Segoe UI");
        const HGDIOBJ before = DS2_FN(gdi, SelectObject)(dc, font);
        DS2_FN(gdi, SetTextColor)(dc, colour);
        RECT at = {0, middle - size, wide, middle + size};
        DS2_FN(user, DrawTextW)(dc, text, -1, &at, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
        DS2_FN(gdi, SelectObject)(dc, before), DS2_FN(gdi, DeleteObject)(font);
    };
    line(big, high / 9, FW_BOLD, RGB(255, 255, 255), high * 45 / 100);
    line(small_, high / 32, FW_NORMAL, RGB(200, 200, 200), high * 57 / 100);
}
inline void RunJoinScreen(JoinScreen& s) {
    const HMODULE user = LoadLibraryExW(L"user32.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32), gdi = LoadLibraryExW(L"gdi32.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32),
                  shell = LoadLibraryExW(L"shell32.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
    if (!user || !gdi) return void(InterlockedIncrement(&s.no_window));
    if (const auto dpi = DS2_FN(user, SetThreadDpiAwarenessContext)) dpi(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    HWND window = nullptr;
    RECT was = {};
    bool counted = false;
    const LONG64 from = Now();
    while (JoinScreenAsked(s, Now()) && Now() - from < static_cast<LONG64>(kJoinScreenMost * static_cast<double>(g_echo.freq))) {
        DWORD pid = 0;
        const HWND game = DS2_FN(user, GetForegroundWindow)();
        if (game) DS2_FN(user, GetWindowThreadProcessId)(game, &pid);
        RECT r = {};
        POINT at = {};
        const bool front = game && game != window && pid == GetCurrentProcessId() && DS2_FN(user, GetClientRect)(game, &r) && DS2_FN(user, ClientToScreen)(game, &at) && r.right >= 640 && r.bottom >= 360;
        QUERY_USER_NOTIFICATION_STATE how = QUNS_NOT_PRESENT;
        if (shell) DS2_FN(shell, SHQueryUserNotificationState)(&how);
        const bool can = front && CanBeSeen(how, LookAtGameScreen().flip);
        if (front && !can && !counted) counted = true, InterlockedIncrement(&s.not_seen);
        const RECT now = {at.x, at.y, at.x + r.right, at.y + r.bottom};
        if (window && (!can || memcmp(&now, &was, sizeof(now)))) DS2_FN(user, DestroyWindow)(window), window = nullptr;
        if (can && !window) {
            WNDCLASSEXW c = {sizeof(c)};
            c.lpfnWndProc = DS2_FN(user, DefWindowProcW), c.hInstance = GetModuleHandleW(nullptr), c.lpszClassName = L"ds2coop.joining";
            c.hbrBackground = static_cast<HBRUSH>(DS2_FN(gdi, GetStockObject)(BLACK_BRUSH));
            DS2_FN(user, RegisterClassExW)(&c);
            window = DS2_FN(user, CreateWindowExW)(WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW | WS_EX_TOPMOST, c.lpszClassName, L"", WS_POPUP, now.left, now.top, r.right, r.bottom, nullptr, nullptr,
                                                   c.hInstance, nullptr);
            if (!window) { InterlockedIncrement(&s.no_window); break; }
            was = now;
            DS2_FN(user, SetLayeredWindowAttributes)(window, 0, kJoinDark, LWA_ALPHA), DS2_FN(user, ShowWindow)(window, SW_SHOWNOACTIVATE);
            if (const HDC dc = DS2_FN(user, GetDC)(window)) DrawJoinScreen(s.big, s.small_, user, gdi, dc, r.right, r.bottom), DS2_FN(user, ReleaseDC)(window, dc);
            InterlockedIncrement(&s.shown);
        } else if (window) {
            DS2_FN(user, SetWindowPos)(window, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_NOOWNERZORDER | SWP_NOSENDCHANGING);
        }
        MSG m;
        while (DS2_FN(user, PeekMessageW)(&m, nullptr, 0, 0, PM_REMOVE)) DS2_FN(user, DispatchMessageW)(&m);
        Sleep(50);
    }
    if (window) DS2_FN(user, DestroyWindow)(window);
#undef DS2_FN
}
inline DWORD WINAPI JoinScreenThread(void* which) {
    JoinScreen& s = *static_cast<JoinScreen*>(which);
    Guarded(&s.dead, "a message over the whole screen", [&] { RunJoinScreen(s); });
    InterlockedExchange(&s.runs, 0);
    return 0;
}
inline void RunScreen(JoinScreen& s) {
    if (s.dead || InterlockedCompareExchange(&s.runs, 1, 0)) return;
    const HANDLE t = CreateThread(nullptr, 0, &JoinScreenThread, &s, 0, nullptr);
    if (t) CloseHandle(t);
    else InterlockedExchange(&s.dead, 1), InterlockedExchange(&s.runs, 0);
}
inline void ShowJoinScreen(bool on) {
    JoinScreen& s = g_join_screen;
    InterlockedExchange64(&g_keys_held, on ? Now() : 0);
    InterlockedExchange64(&s.asked, on ? Now() : 0);
    if (on) RunScreen(s);
}

}
