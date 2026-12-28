#pragma once

static int g_in_calls = 0;
static uint64_t g_in_with[3];
static uint64_t InLine(uint64_t a, uint64_t b, uint64_t c) { return ++g_in_calls, g_in_with[0] = a, g_in_with[1] = b, g_in_with[2] = c, 77; }

struct FakeDesk {
    double now = 100, refresh = 1.0 / 180, phase = 0.0013, key_at = 1e9, key_until = 1e9, front_from = -1e9, away_at = 1e9, line_at = 1e9, deaf_at = 1e9;
    double least = 0.0085, more = 0.006;
    std::vector<double> ready_at;
    double slow_until = 0;
    int skipped = 0;
    bool bad_order = false;
    double gone_at = 1e9;
    double stuck_at = 1e9;
    const char* refuse = nullptr;
    IntroState* s = nullptr;
    float loud = 1;
    bool no_card = false, card_breaks = false, by_card = false, flushed = false, always_yes = false, follows = false;
    int begun = 0, wide = 640, high = 360, drawn_wide = 640, drawn_high = 360, shown = 0, closed = 0, drawings = 0, opened = 0, readies = 0, shown_at_open = 0;
    double begun_at = 0, last_at = 0, held_from = 0;
    uint32_t dice = 7;
    std::vector<long long> lands;
    float last_seen = -1, least_seen = 2;
    LONG hold_at_close = -1, hold_waiting = 0;
    bool was = false, touched_already = false;
    HDC dc = nullptr;
    HBITMAP bmp = nullptr;
    ID2D1DCRenderTarget* rt = nullptr;
    const BYTE* px = nullptr;
    float Dice() { return dice = dice * 1664525u + 1013904223u, static_cast<float>(dice >> 16) / 65536; }
    double Now() { return now; }
    void Rest(double t) {
        if (t > 0) now += t + 0.002 * Dice();
    }
    double Refresh() { return refresh; }
    int Ahead() { return by_card ? 2 : 1; }
    bool Finished(int ahead) { return !by_card || (ahead < static_cast<int>(ready_at.size()) && now >= ready_at[ahead]); }
    void Skip() {
        if (ready_at.empty()) bad_order = true;
        else ready_at.erase(ready_at.begin()), ++skipped;
    }
    bool WaitRefresh() {
        if (now - 100 >= deaf_at) return always_yes;
        if (follows) return now += 0.0055 + 0.013 * Dice(), true;
        const double n = floor((now - phase) / (1.0 / 180) + 1e-6) + 1;
        return now = phase + n / 180 + 0.0002 * Dice(), true;
    }
    bool InFront() {
        if (s && now - 100 >= line_at && s->hold == 1) s->hold = 2;
        return now - 100 >= front_from && now - 100 < away_at;
    }
    bool AnyDown() { return now - 100 >= key_at && now - 100 < key_until; }
    bool Pressed() {
        const bool d = AnyDown(), hit = d && !was;
        return was = d, hit;
    }
    const char* Ready() {
        ++readies;
        if (InFront()) return nullptr;
        if (s && readies > 1) hold_waiting += s->hold, s->since = 0;
        return "the game is not in front";
    }
    const char* Open() {
        held_from = now, ++opened;
        if (now - 100 < front_from) return "the game is not in front";
        if (refuse) return refuse;
        HMODULE g = LoadLibraryW(L"gdi32.dll");
        BITMAPINFO b = {};
        b.bmiHeader.biSize = sizeof(b.bmiHeader), b.bmiHeader.biWidth = wide, b.bmiHeader.biHeight = -high, b.bmiHeader.biPlanes = 1, b.bmiHeader.biBitCount = 32;
        void* bits = nullptr;
        dc = reinterpret_cast<decltype(&CreateCompatibleDC)>(GetProcAddress(g, "CreateCompatibleDC"))(nullptr);
        bmp = reinterpret_cast<decltype(&CreateDIBSection)>(GetProcAddress(g, "CreateDIBSection"))(dc, &b, DIB_RGB_COLORS, &bits, nullptr, 0);
        reinterpret_cast<decltype(&SelectObject)>(GetProcAddress(g, "SelectObject"))(dc, bmp);
        px = static_cast<const BYTE*>(bits);
        return nullptr;
    }
    ID2D1RenderTarget* Drawer(intro::Strand& strand, bool with_card) {
        if (with_card && no_card) return nullptr;
        strand.Drop(), intro::Free(rt), by_card = with_card, flushed = false, ready_at.clear();
        if (with_card) least = 0.003, more = 0.004;
        const D2D1_RENDER_TARGET_PROPERTIES how = D2D1::RenderTargetProperties(D2D1_RENDER_TARGET_TYPE_SOFTWARE, D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_IGNORE), 96, 96);
        const RECT all = {0, 0, wide, high};
        return SUCCEEDED(strand.Factory()->CreateDCRenderTarget(&how, &rt)) && SUCCEEDED(rt->BindDC(dc, &all)) ? rt : nullptr;
    }
    void Drawn() {
        now += least + more * Dice(), ++drawings;
        if (begun && now - 100 > stuck_at) {
            stuck_at = 1e9;
            for (int i = 0; i < 5; ++i) now += 1, g_time_ahead += g_echo.freq, IntroStep();
        }
    }
    void Seen(float a) { last_seen = a, least_seen = a < least_seen ? a : least_seen; }
    bool Flush() {
        Drawn(), flushed = true;
        if (by_card) ready_at.push_back(now + (now - 100 < slow_until ? 0.004 + 0.016 * Dice() : 0.003)), bad_order = bad_order || ready_at.size() > 2;
        return true;
    }
    bool Show() {
        if (!flushed) Drawn();
        if (by_card && (ready_at.empty() || now < ready_at[0])) bad_order = true;
        if (by_card && !ready_at.empty()) ready_at.erase(ready_at.begin());
        flushed = by_card, ++shown;
        if (begun) lands.push_back(static_cast<long long>(ceil((now - phase) * 180 - 1e-6))), last_at = now;
        return !(by_card && (card_breaks || now - 100 >= gone_at));
    }
    double Begin() { return ++begun, shown_at_open = shown, begun_at = now += 0.25; }
    void Loud(float k) { loud = k; }
    void Close() { ++closed, hold_at_close = s ? s->hold : -1, intro::Free(rt); }
    int Stayed(int refreshes) const {
        int n = 0;
        for (size_t i = 1; i < lands.size(); ++i) n += lands[i] - lands[i - 1] == refreshes;
        return n;
    }
};
static int g_in_hidden = 0;
static void InHide(HWND) { ++g_in_hidden; }
static double InLight(const FakeDesk& d, int x0, int y0, int x1, int y1) {
    double sum = 0;
    for (int y = y0; y < y1; ++y)
        for (int x = x0; x < x1; ++x) sum += (d.px[(y * d.wide + x) * 4] + d.px[(y * d.wide + x) * 4 + 1] + d.px[(y * d.wide + x) * 4 + 2]) / 3.0;
    return sum / ((x1 - x0) * (y1 - y0));
}
static int g_in_window = 0;
static LRESULT CALLBACK InWindow(HWND, UINT, WPARAM, LPARAM) { return ++g_in_window, 55; }
static void IntroRehearsal(BYTE* img) {
    IntroState& s = g_intro;
    const bool in = s.on && Rd<BYTE>(img, kTitleLines[0]) == 0xE9 && Rd<int>(img, kTitleLines[0] + 1) != static_cast<int>(kTitleDoes[0] - kTitleLines[0] - 5);
    Check(in && !s.go && !s.hold, "intro: starting the mod puts the gates in; the tests get no window");
    bool pass = true, held = true;
    for (int i = 0; i < kTitleLineCount; ++i) {
        BYTE kept[14];
        memcpy(kept, img + kTitleDoes[i], 14);
        StandIn(kTitleDoes[i], reinterpret_cast<const void*>(&InLine));
        const auto line = reinterpret_cast<uint64_t (*)(uint64_t, uint64_t, uint64_t)>(img + kTitleLines[i]);
        g_in_calls = 0, s.hold = 0, s.touched = 0;
        pass = pass && !s.touched && line(11 + i, 22, 33) == 77 && g_in_calls == 1 && g_in_with[0] == 11u + i && g_in_with[1] == 22 && g_in_with[2] == 33 && !s.hold && s.touched == 1;
        s.hold = 1;
        held = held && line(1, 2, 3) == 0 && g_in_calls == 1 && s.hold == 2 && line(1, 2, 3) == 0 && g_in_calls == 1;
        s.hold = 0;
        PutBack(img + kTitleDoes[i], kept, 14);
    }
    Check(pass, "intro: without it all nine lines of the title menu do what they always do, with all they are given, and it is noted that the menu was used");
    Check(held, "intro: while it plays none of the nine does anything, and it hears that one was pressed");

    {
        const auto key = [](USHORT vk, bool up) { RAWINPUT r = {}; r.header.dwType = RIM_TYPEKEYBOARD, r.data.keyboard.VKey = vk, r.data.keyboard.Flags = up ? RI_KEY_BREAK : 0; return r; };
        const auto mouse = [](USHORT does) { RAWINPUT r = {}; r.header.dwType = RIM_TYPEMOUSE, r.data.mouse.usButtonFlags = does, r.data.mouse.lLastX = 5; return r; };
        const RAWINPUT space = key(VK_SPACE, false), space_up = key(VK_SPACE, true), shot = key(VK_SNAPSHOT, false), alt = key(VK_MENU, false), click = mouse(RI_MOUSE_BUTTON_1_DOWN), click_up = mouse(RI_MOUSE_BUTTON_1_UP), moved = mouse(0);
        s.hold = 0, s.playing = 1;
        const bool free = !IntroTakes(s, WM_INPUT, &space) && !IntroTakes(s, WM_LBUTTONDOWN, nullptr) && !IntroTakes(s, WM_MOUSEMOVE, nullptr) && !s.hold;
        s.hold = 1;
        const bool quiet = IntroTakes(s, WM_INPUT, &moved) && IntroTakes(s, WM_MOUSEMOVE, nullptr) && IntroTakes(s, WM_MOUSEWHEEL, nullptr) && s.hold == 1;
        const bool through = !IntroTakes(s, WM_INPUT, &space_up) && !IntroTakes(s, WM_INPUT, &click_up) && !IntroTakes(s, WM_KEYUP, nullptr) && !IntroTakes(s, WM_LBUTTONUP, nullptr) && !IntroTakes(s, WM_INPUT, &shot) &&
                             !IntroTakes(s, WM_INPUT, &alt) && !IntroTakes(s, WM_SYSKEYDOWN, nullptr) && !IntroTakes(s, WM_ACTIVATEAPP, nullptr) && !IntroTakes(s, WM_CLOSE, nullptr) && !IntroTakes(s, WM_SETFOCUS, nullptr) && s.hold == 1;
        const bool by_space = IntroTakes(s, WM_INPUT, &space) && s.hold == 2;
        s.hold = 1;
        const bool by_click = IntroTakes(s, WM_INPUT, &click) && s.hold == 2;
        s.hold = 1;
        const bool by_message = IntroTakes(s, WM_KEYDOWN, nullptr) && s.hold == 2;
        s.hold = 1, s.playing = 0;
        const bool early = IntroTakes(s, WM_INPUT, &space) && s.hold == 1;
        s.hold = 0;
        Check(free && quiet, "intro: the menu under it hears no mouse; without the intro the game hears everything");
        Check(by_space && by_click && by_message && early, "intro: Space, a click, any key ends it and the menu does not get it; not before its first picture");
        Check(through, "intro: what is let go, a screenshot, Alt, losing the front and closing the game go through");
        LoadLibraryW(L"user32.dll");
        void* const kept = s.keys.call_original;
        s.keys.call_original = reinterpret_cast<void*>(&InWindow);
        const auto window = reinterpret_cast<LRESULT(CALLBACK*)(HWND, UINT, WPARAM, LPARAM)>(img + kGameWindow);
        g_in_window = 0, s.playing = 1;
        const bool gets = window(reinterpret_cast<HWND>(1), WM_KEYDOWN, VK_SPACE, 7) == 55 && g_in_window == 1;
        s.hold = 1;
        const bool gets_not = window(reinterpret_cast<HWND>(1), WM_KEYDOWN, VK_SPACE, 7) == 0 && g_in_window == 1 && s.hold == 2 && window(reinterpret_cast<HWND>(1), WM_KEYUP, VK_SPACE, 7) == 55 && g_in_window == 2;
        s.hold = s.playing = 0, g_in_window = 0;
        InterlockedExchange64(&g_keys_held, Now());
        const bool joins = window(reinterpret_cast<HWND>(1), WM_KEYDOWN, 'W', 7) == 0 && !g_in_window && !s.hold && window(reinterpret_cast<HWND>(1), WM_KEYUP, 'W', 7) == 55 && g_in_window == 1;
        InterlockedExchange64(&g_keys_held, Now() - 2 * g_echo.freq);
        const bool forgotten = window(reinterpret_cast<HWND>(1), WM_KEYDOWN, 'W', 7) == 55;
        InterlockedExchange64(&g_keys_held, 0);
        Check(joins && forgotten, "join: while he still connects the game hears no key either, and hears them again a second after nobody asks for that any more");
        s.keys.call_original = kept, s.hold = 0, s.playing = 0;
        Check(gets && gets_not && !s.keys_dead, "intro: the same through the game's own window procedure");
    }

    CloseIntro();
    const int first = Rd<int>(img, kTitleLines[0] + 1);
    static NearPage page;
    page.mem = static_cast<BYTE*>(VirtualAlloc(nullptr, NearPage::kSize, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE)), page.used = 0;
    DWORD old;
    VirtualProtect(img + kTitleLines[5] + 1, 1, PAGE_EXECUTE_READWRITE, &old), img[kTitleLines[5] + 1] ^= 1;
    const bool refused = !PrepareIntro(page) && !s.on;
    OpenIntro(false);
    const bool out = Rd<int>(img, kTitleLines[0] + 1) == first && first == static_cast<int>(kTitleDoes[0] - kTitleLines[0] - 5);
    img[kTitleLines[5] + 1] ^= 1, VirtualProtect(img + kTitleLines[5] + 1, 1, old, &old);
    Check(refused && out, "intro: one line whose code differs, and there is no intro and no gate at all; closing puts the game's bytes back");
    VirtualFree(page.mem, 0, MEM_RELEASE);

    s = {};
    s.on = true, s.go = CreateEventW(nullptr, TRUE, FALSE, nullptr), s.hide = &InHide, s.window = reinterpret_cast<HWND>(1), g_in_hidden = 0;
    IntroNow();
    const bool begun = s.hold == 1 && WaitForSingleObject(s.go, 0) == WAIT_OBJECT_0;
    s.since -= 17 * g_echo.freq, IntroStep();
    const bool still = s.hold == 1 && !g_in_hidden;
    s.since -= 2 * g_echo.freq, IntroStep();
    const bool freed = !s.hold && g_in_hidden == 1;
    ResetEvent(s.go), IntroNow();
    Check(begun && still && freed && !s.hold && WaitForSingleObject(s.go, 0) != WAIT_OBJECT_0, "intro: it is asked for once in a session, and the menu is free after 18 seconds even if its thread hangs, and its window gone");
    s.hold = 1, s.since = s.alive = Now(), g_in_hidden = 0, IntroStep();
    const bool goes_on = s.hold == 1 && !g_in_hidden;
    s.alive -= 4 * g_echo.freq, IntroStep(), IntroStep();
    Check(goes_on && !s.hold && g_in_hidden == 1, "intro: a thread that makes no picture for three seconds: the menu is free and its window gone at once, nothing stays black for 18 seconds");
    {
        s.hold = 1, s.since = s.alive = Now(), s.step = CreateEventW(nullptr, FALSE, FALSE, nullptr);
        const auto takes = [] { const LONG64 from = Now(); return IntroStep(), static_cast<double>(Now() - from) * 1000 / static_cast<double>(g_echo.freq); };
        const double before = takes();
        s.playing = 1;
        const double silent = takes();
        SetEvent(s.step);
        const bool with_picture = takes() < 15 || (SetEvent(s.step), takes() < 15);
        s.hold = 0;
        const double after = takes();
        Check(before < 15 && silent > 15 && silent < 500 && with_picture && after < 15, "intro: while it plays the game makes one step for each of its pictures; without a picture it goes on after a moment, and before and after it is not slowed");
        CloseHandle(s.step);
    }
    CloseHandle(s.go), s = {}, g_song.stop = 0;

    {
        static BYTE dxgi[0x60];
        BYTE kept[8];
        memcpy(kept, img + kDxgi, 8);
        DWORD was;
        VirtualProtect(img + kDxgi, 8, PAGE_READWRITE, &was);
        const auto look = [&](const BYTE* o) { return Put(img, kDxgi, reinterpret_cast<uint64_t>(o)), LookAtGameScreen(); };
        const GameScreen none = look(nullptr), broken = look(reinterpret_cast<const BYTE*>(8)), other = look(dxgi);
        Put(dxgi, 0, reinterpret_cast<uint64_t>(img + kDxgiTable));
        const GameScreen older = look(dxgi);
        dxgi[0xA] = 1;
        const GameScreen flip = look(dxgi);
        dxgi[0xB] = 1;
        const GameScreen busy = look(dxgi);
        memcpy(img + kDxgi, kept, 8), VirtualProtect(img + kDxgi, 8, was, &was);
        Check(none.flip == -1 && broken.flip == -1 && other.flip == -1 && !older.flip && flip.flip == 1 && !flip.changing && busy.changing, "intro: it reads from the game whether its pictures are of the flip kind and whether it is changing the screen's mode; anything else there is 'not known'");
        const BYTE flips[] = {0x41, 0x88, 0x47, 0x0A}, changes[] = {0x41, 0xC6, 0x47, 0x0B, 0x01}, later[] = {0xC6, 0x47, 0x0B, 0x01};
        Check(!memcmp(img + 0xD46726, flips, 4) && !memcmp(img + 0xD46C7F, changes, 5) && !memcmp(img + 0xD47614, later, 4) && Rd<BYTE*>(img, kDxgiTable + 0x28) == img + 0xD47560, "intro: the game's code that writes those two bytes is the code that was read");
        Check(CanBeSeen(QUNS_RUNNING_D3D_FULL_SCREEN, 1) && !CanBeSeen(QUNS_RUNNING_D3D_FULL_SCREEN, 0) && !CanBeSeen(QUNS_RUNNING_D3D_FULL_SCREEN, -1) && CanBeSeen(QUNS_BUSY, -1) && CanBeSeen(QUNS_ACCEPTS_NOTIFICATIONS, 0),
              "intro: with 'Exclusive fullscreen' it plays when the game's pictures are of the flip kind, as they are with Direct3D 12; else it stays away as before");
    }

    static intro::Strand strand;
    Check(strand.Open(), "intro: its letters and shapes are made");
    const auto play = [&](FakeDesk& d) { return s = {}, s.hold = 1, s.touched = d.touched_already, s.since = s.alive = Now(), s.hide = &InHide, s.window = reinterpret_cast<HWND>(1), d.s = &s, PlayIntro(d, strand, s); };
    {
        FakeDesk d;
        const IntroRun r = play(d);
        const int n = static_cast<int>(d.lands.size()) - 1;
        printf("      drawn by the card: %d pictures in %.1f s; on the screen for 2 refreshes: %d, 3: %d, 4: %d, 5: %d\n", r.frames, r.seconds, d.Stayed(2), d.Stayed(3), d.Stayed(4), d.Stayed(5));
        Check(!strcmp(r.end, "played to its end") && r.seconds >= 13.35 && r.seconds < 13.6 && d.closed == 1 && d.hold_at_close == 1 && !s.hold && d.least_seen < 0.2f && d.begun == 1 && d.loud == 1,
              "intro: it plays to its end, fades into what is under it, and only then is the menu free");
        Check(r.frames >= 800 && r.frames <= 805 && d.Stayed(3) >= n - 1, "intro: 60 pictures a second, and each stays on the screen just as long as the one before");
        Check(r.by_card && r.beat && !r.lost && !r.late && fabs(r.length - 1.0 / 60) < 1e-6 && r.usual < 0.0172 && r.most < 0.0185 && r.longest < 0.0075 && d.shown_at_open > 0, "intro: the log's numbers say so too, and a first picture was there before the music began");
        Check(fabs(r.seconds - (d.last_at - d.begun_at) - 1.0 / 60) < 0.002, "intro: a picture shows the moment at which it is seen, so it stays with the music");
    }
    {
        FakeDesk d;
        d.slow_until = 1e9;
        const IntroRun r = play(d);
        printf("      on a card the game keeps busy: %d pictures; 2: %d, 3: %d, 4: %d, not finished in time %d\n", r.frames, d.Stayed(2), d.Stayed(3), d.Stayed(4), r.unready);
        Check(!d.bad_order && r.frames >= 800 && d.Stayed(3) >= r.frames - 4 && r.unready <= 3, "intro: on a card the game keeps busy pictures are drawn ahead, so each still comes at its moment (but for the first three, still black); one that is not finished is never shown");
    }
    {
        FakeDesk d;
        d.no_card = true;
        const IntroRun r = play(d);
        printf("      drawn by the processor: %d pictures; 2: %d, 3: %d, 4: %d, 5: %d\n", r.frames, d.Stayed(2), d.Stayed(3), d.Stayed(4), d.Stayed(5));
        Check(!strcmp(r.end, "played to its end") && !r.by_card && r.frames >= 800 && d.Stayed(3) >= static_cast<int>(d.lands.size()) - 2, "intro: where the card cannot draw it the processor does, just as evenly");
        FakeDesk e, f, g;
        e.deaf_at = 4, f.deaf_at = 4, f.always_yes = true, g.refresh = 0;
        const IntroRun a = play(e), b = play(f), c = play(g);
        Check(!strcmp(a.end, "played to its end") && a.lost && a.frames > 720 && !strcmp(b.end, "played to its end") && b.lost && b.frames > 720 && !strcmp(c.end, "played to its end") && !c.beat && c.frames > 780 && !s.hold,
              "intro: a screen whose refreshes cannot be waited for, or not any more: it goes on by the clock");
        FakeDesk h;
        h.card_breaks = true;
        const IntroRun k = play(h);
        Check(!strcmp(k.end, "played to its end") && !k.by_card && k.frames >= 800, "intro: a card that fails with the first picture: the processor draws");
        FakeDesk m, o;
        m.follows = true, o.refresh = 1.0 / 178;
        const IntroRun q = play(m), u = play(o);
        Check(q.lost && !strcmp(q.end, "played to its end") && q.frames > 780 && q.usual < 0.0195, "intro: a screen whose refreshes are not even (FreeSync): after a moment the clock's even row counts");
        Check(!u.lost && u.frames >= 800 && o.Stayed(3) >= u.frames - 5, "intro: a refresh rate that is only known as a whole number does no harm");
        printf("      FreeSync: %d pictures, 19 of 20 up to %.1f ms; a rate a little off: 2: %d, 3: %d, 4: %d\n", q.frames, q.usual * 1000, o.Stayed(2), o.Stayed(3), o.Stayed(4));
        printf("      without refreshes to wait for: %d, %d, %d pictures\n", a.frames, b.frames, c.frames);
    }
    {
        FakeDesk d;
        d.key_at = 2, d.key_until = 2.9;
        const IntroRun r = play(d);
        const double ended = r.seconds + d.begun_at - 100;
        Check(!strcmp(r.end, "skipped") && ended > 2.25 && ended < 2.4 && d.loud < 0.3f && !s.hold && d.now - 100 >= 2.9, "intro: a key ends it in a third of a second, the music with it, and the menu waits until that key is up again");
    }
    {
        FakeDesk d, e, f;
        d.key_at = -1, d.key_until = 1e8, d.was = true, d.away_at = 5;
        const IntroRun a = play(d);
        e.line_at = 3;
        const IntroRun b = play(e);
        f.refuse = "the game has the whole screen for itself (exclusive)";
        const IntroRun c = play(f);
        Check(!strcmp(a.end, "the game is not in front any more") && a.seconds >= 4.5 && a.seconds < 4.95 && !strcmp(b.end, "skipped") && b.seconds < 3.5 && !s.hold,
              "intro: it goes at once when the game is not in front; a pressed line of the menu (a pad) ends it too; a key that was down before does not");
        Check(c.end == f.refuse && !c.frames && f.closed == 1 && !f.begun && !s.hold, "intro: where its window cannot be seen there is none, no music either, and the menu is free");
    }
    {
        FakeDesk d, e, f;
        d.front_from = 20;
        const IntroRun a = play(d);
        Check(!strcmp(a.end, "played to its end") && a.frames >= 800 && !d.hold_waiting && d.held_from - 100 > 20.29 && d.held_from - 100 < 20.5 && a.waited > 20 && !s.hold, "intro: the game is not in front when its title opens: the menu is free meanwhile, and it plays when the game has been in front for a moment");
        Check(s.since && static_cast<double>(Now() - s.since) < 60.0 * static_cast<double>(g_echo.freq), "intro: its 18 seconds count from there");
        e.front_from = 20, e.touched_already = true;
        const IntroRun b = play(e);
        Check(!b.frames && !e.opened && !e.begun && !s.hold && !strcmp(b.end, "the menu was used before the game came to the front") && b.waited < 1, "intro: not when something in the menu was pressed meanwhile: it never comes over a menu that is in use");
        s = {}, s.touched = 1;
        const bool caught = !HoldMenu(s) && s.hold == 1;
        s = {}, s.on = true;
        Check(caught, "intro: a line pressed in the very moment it begins is noticed");
    }
    {
        FakeDesk d, e;
        d.stuck_at = 4;
        const LONG64 ahead = g_time_ahead;
        g_in_hidden = 0;
        const IntroRun a = play(d);
        g_time_ahead = ahead;
        Check(!strcmp(a.end, "it took too long") && g_in_hidden == 1 && d.now - 100 < 9.8 && !s.hold && d.closed == 1, "intro: a drawing that hangs: the game's own step frees the menu and takes the window away, and the thread ends it when it is back");
        e.gone_at = 4;
        const IntroRun b = play(e);
        Check(!strcmp(b.end, "a picture could not be shown") && b.seconds < 3.9 && e.closed == 1 && !s.hold, "intro: a card that is gone in the middle ends it at once");
        g_song.stop = 0, s = {};
    }
    {
        FakeDesk d;
        d.away_at = 0.1, play(d);
        ID2D1DCRenderTarget* rt = nullptr;
        const D2D1_RENDER_TARGET_PROPERTIES how = D2D1::RenderTargetProperties(D2D1_RENDER_TARGET_TYPE_SOFTWARE, D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_IGNORE), 96, 96);
        const RECT all = {0, 0, 640, 360};
        const bool ready = SUCCEEDED(strand.Factory()->CreateDCRenderTarget(&how, &rt)) && SUCCEEDED(rt->BindDC(d.dc, &all)) && strand.Use(rt);
        int wide = 640, high = 360;
        const auto at = [&](float t) { rt->BeginDraw(), rt->Clear(D2D1::ColorF(0, 1.0f)), strand.Draw(t, static_cast<float>(wide), static_cast<float>(high)); return SUCCEEDED(rt->EndDraw()); };
        double light = 0;
        bool drawn = ready, black = false, flash = false, name = false, small_print = false, full = true;
        if (ready) {
            drawn = at(0), black = InLight(d, 0, 0, 640, 360) < 0.5;
            drawn = at(6.05f) && drawn, light = InLight(d, 290, 190, 350, 220), flash = light > 120;
            drawn = at(5.8f) && drawn;
            const double before = InLight(d, 120, 150, 520, 182), under = InLight(d, 200, 331, 440, 337);
            drawn = at(10.8f) && drawn, name = InLight(d, 120, 150, 520, 182) > before + 9, small_print = InLight(d, 200, 331, 440, 337) > under + 1.5;
            const auto edge = [&](int w, int h) {
                memset(const_cast<BYTE*>(d.px), 0, 640 * 360 * 4);
                wide = w, high = h;
                const RECT part = {0, 0, w, h};
                drawn = SUCCEEDED(rt->BindDC(d.dc, &part)) && at(5) && drawn;
                const int sky = h * 6 / 10;
                return (std::min)((std::min)(InLight(d, 0, sky, 12, sky + 12), InLight(d, w - 12, sky, w, sky + 12)), InLight(d, w / 2 - 20, 0, w / 2 + 20, 6));
            };
            const double usual = edge(640, 360), wider = edge(640, 180), taller = edge(480, 360);
            full = usual > 3 && wider > 3 && taller > 3;
            printf("intro edges: %.1f, %.1f, %.1f\n", usual, wider, taller);
        }
        strand.Drop(), intro::Free(rt);
        Check(drawn && black && flash && name && small_print && full, "intro: black at first, light where the ropes meet, then the name and the small line; the picture reaches every edge of a usual, a wide and a tall screen");
    }
    {
        D2D1_RECT_F title, under;
        strand.NameAt(12, &title, &under);
        const float across = (title.left + title.right) / 2 - intro::kWide / 2, across_2 = (under.left + under.right) / 2 - intro::kWide / 2, down = (title.top + under.bottom) / 2 - intro::kHigh / 2;
        printf("intro: the name is off the middle by %.2f and %.2f across, %.1f up or down; its lower line ends at %.0f\n", across, across_2, down, under.bottom);
        Check(fabsf(across) < 0.1f && fabsf(across_2) < 0.1f && fabsf(down) < 3 && under.bottom < 628, "intro: both lines of the name stand in the middle of the screen, across and up and down, above the rope");
    }
    {
        float least = 9;
        for (float t = 0.1f; t < intro::kEnd + 1; t += 0.1f) least = (std::min)(least, (strand.RainGone(t) - strand.RainGone(t - 0.1f)) / 0.1f);
        const float slow = strand.RainGone(7.5f) - strand.RainGone(6.8f), late = strand.RainGone(13.3f) - strand.RainGone(12.6f);
        Check(least > 0.08f && slow < 0.25f && late > slow * 1.8f, "intro: the rain slows down when the ropes meet, comes back, and never stands still, up to the last picture");
    }
    {
        const SongCut c = SongInside();
        int top = 0, joined = 0;
        for (int i = 0; i < c.frames * 2; ++i) top = (std::max)(top, abs(c.at[i]));
        static int16_t a[kSongPiece * 2], b[kSongPiece * 2];
        const int middle = kSongRate * 6;
        if (c.frames > middle * 2) {
            SongPiece(c, middle, 1, 1, a), joined = !memcmp(a, c.at + middle * 2, sizeof(a));
            SongPiece(c, middle, 1, 0, b), joined = joined && b[1] && !b[kSongPiece * 2 - 1] && abs(b[kSongPiece]) <= abs(a[kSongPiece]) / 2 + 1;
            SongPiece(c, c.frames - 10, 1, 1, a), joined = joined && !a[20] && !a[kSongPiece * 2 - 1];
        }
        Check(c.frames == static_cast<int>(intro::kEnd * kSongRate + 0.5f) && top > 8000 && top < 32000 && joined, "intro: the music is in the file, as long as the picture, never too loud; it fades without a step and ends in silence");
    }
    strand.Close();
    s = {};
}
