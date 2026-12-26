#pragma once

static int g_rl_asked = 0, g_rl_down = 0;
static SHORT WINAPI RlKey(int key) {
    g_rl_asked += key == VK_F5 || key == VK_F6 || key == VK_F7 || key == VK_F9;
    return key == g_rl_down ? static_cast<SHORT>(0x8000) : 0;
}
static HWND WINAPI RlFront() { return reinterpret_cast<HWND>(1); }
static DWORD WINAPI RlWhose(HWND, DWORD* pid) { return *pid = GetCurrentProcessId(), 1; }
struct RlSwap {
    BYTE* at;
    BYTE was[14];
    RlSwap(const char* name, const void* fn) {
        at = reinterpret_cast<BYTE*>(GetProcAddress(LoadLibraryW(L"user32.dll"), name));
        BYTE jump[14] = {0xFF, 0x25, 0, 0, 0, 0};
        memcpy(jump + 6, &fn, 8), memcpy(was, at, 14), PutBack(at, jump, 14);
    }
    ~RlSwap() { PutBack(at, was, 14); }
};
static bool RlFile(const char* text) {
    wchar_t path[MAX_PATH * 2];
    if (!PairPath(path, ARRAYSIZE(path))) return false;
    DeleteFileW(path);
    if (!text) return GetFileAttributesW(path) == INVALID_FILE_ATTRIBUTES;
    wchar_t* const name = wcsrchr(path, L'\\');
    *name = 0, CreateDirectoryW(path, nullptr), *name = L'\\';
    FILE* f = nullptr;
    if (_wfopen_s(&f, path, L"wb") || !f) return false;
    fputs(text, f), fclose(f);
    return true;
}
static void RlFresh(bool button) {
    if (g_net.wire.thread) CloseWire(&g_net.wire);
    if (g_pair.open) ClosePairWire(&g_pair.wire);
    g_pair = PairGlue{}, g_net.started = false, g_net.alone_file = false, g_two_pcs = false;
    g_lan.button = button, g_lan.wants = PairRole::Alone, g_lan.made = g_lan.ours = g_lan.played = g_lan.asked = false;
    SetApart();
}

static void ReleaseRehearsal() {
    const auto lan_was = g_lan;
    const bool two_was = g_two_pcs, apart_was = g_apart;
    const int mode_was = g_show.mode;
    const int64_t lag_was = g_show.lag;
    const bool test_name = !strncmp(kEchoBuild, "echo-test-", 10) && strstr(kBuildTag, "DS2COOP-BUILD:echo-test-");
    const bool open_name = !strncmp(kEchoBuild, "1.0.0", 5) && strstr(kBuildTag, "DS2COOP-BUILD:1.0.0");
    Check(kIsRelease ? open_name && !strstr(kBuildTag, "test") : test_name, "kind: the build's name says which kind it is, and the installer finds the same name");

    const struct { const char* text; bool echo; } says[] = {{nullptr, true}, {"alone\r\n", true}, {"nonsense words\r\n", false}, {"menu\r\n", false}, {"host\r\n", false}, {"join 192.168.77.77\r\n", false}};
    bool right = true;
    for (bool button : {true, false})
        for (int i = 0; i < (kIsRelease ? 6 : 4) && right; ++i) {
            const bool made = RlFile(says[i].text);
            RlFresh(button);
            LineStep(false, nullptr, true);
            const bool title = !button || kIsRelease ? g_two_pcs == (kIsRelease || !says[i].echo) : g_two_pcs;
            LineStep(true, nullptr), LineStep(true, nullptr);
            const bool echo = g_net.wire.thread != nullptr && !g_two_pcs, nobody = !g_net.wire.thread && g_two_pcs && !g_pair.open;
            const bool menu = g_pair.file == PairFile::Menu;
            right = made && title && (kIsRelease ? nobody && menu : says[i].echo ? echo : nobody);
            if (!right) printf("      coop.txt %d, button %d: made %d, title %d, echo %d, nobody %d, file %d\n", i, button, made, title, echo, nobody, static_cast<int>(g_pair.file));
        }
    Check(right, kIsRelease ? "release: whatever coop.txt says, or without one, no line and no echo until Host or Join is chosen" : "test build: no coop.txt and alone are the one-PC echo as before, anything unclear is no line at all");
    RlFile(nullptr), RlFresh(false);
    g_two_pcs = two_was, g_apart = apart_was, g_show.mode = mode_was, g_show.lag = lag_was, g_lan = lan_was;

    {
        const RlSwap key("GetAsyncKeyState", reinterpret_cast<const void*>(&RlKey)), front("GetForegroundWindow", reinterpret_cast<const void*>(&RlFront)), whose("GetWindowThreadProcessId", reinterpret_cast<const void*>(&RlWhose));
        g_rl_down = VK_F5, g_rl_asked = 0;
        const bool pressed = Pressed(VK_F5) && !Pressed(VK_F5);
        g_rl_down = 0, Pressed(VK_F5), g_rl_asked = 0;
        const LONG faults = g_echo.s.faults;
        BodyTick(false, nullptr);
        if (g_rl_asked != (kIsRelease ? 0 : 4)) printf("      keys asked: %d\n", g_rl_asked);
        Check(pressed && g_echo.s.faults == faults && g_rl_asked == (kIsRelease ? 0 : 4), kIsRelease ? "release: a step of the game asks Windows for none of the test keys" : "test build: a step of the game asks for the four test keys");
    }

    char line[160] = "12:00:00  echo Sam: made THE ECHO, echo Sam";
    PlainLog(line);
    char none[] = "nothing of him", all[] = "echo Sam";
    PlainLog(none), PlainLog(all);
    Check(!strcmp(line, "12:00:00  his Sam: made HIS SAM, his Sam") && !strcmp(none, "nothing of him") && !strcmp(all, "his Sam"), "release: the log's writer takes the name from the tests out of a line, every time it stands there");
}
