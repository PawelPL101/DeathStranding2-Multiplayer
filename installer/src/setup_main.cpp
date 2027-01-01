#include "setup_env.h"
#include "setup_ui.h"
#include <objbase.h>
#include <shobjidl.h>
#include <dwmapi.h>
#include <windowsx.h>
#if defined(SETUP_PREVIEW) || defined(SETUP_TEST_HOOKS)
#include "setup_shot.h"
#endif

using namespace setup;

#ifndef SETUP_PREVIEW
static double Now() {
    static const double per_tick = [] {
        LARGE_INTEGER f;
        QueryPerformanceFrequency(&f);
        return 1.0 / static_cast<double>(f.QuadPart);
    }();
    LARGE_INTEGER c;
    QueryPerformanceCounter(&c);
    return static_cast<double>(c.QuadPart) * per_tick;
}
#endif

#ifdef SETUP_PREVIEW
struct Beat {
    double at;
    State state;
    int hot = -1;
};
static IWICImagingFactory* g_wic = nullptr;
static void Play(Painter& paint, const Payload& p, const vector<Beat>& beats, double until, double frames_from, double fps, float scale, const wstring& name) {
    Anim a;
    View view;
    size_t next = 0;
    int frame = 0;
    const double tick = 1.0 / 120;
    double shot_at = frames_from;
    for (double now = 0; now <= until + 1e-9; now += tick) {
        while (next < beats.size() && beats[next].at <= now) {
            const View fresh = BuildView(beats[next].state, p);
            const bool changed = !next || !SameWords(fresh, view);
            view = fresh;
            if (changed) Changed(view, a, now);
            a.hot = beats[next].hot;
            ++next;
        }
        Advance(view, a, now, static_cast<float>(tick));
        if (fps > 0 ? now + 1e-9 >= shot_at : now + tick > until) {
            wchar_t number[16] = L"";
            if (fps > 0) swprintf_s(number, L"-%04d", frame++), shot_at += 1.0 / fps;
            if (!SavePicture(paint, g_wic, view, a, now, scale, name + number + L".png")) wprintf(L"could not save %ls\n", name.c_str());
        }
    }
}
int wmain(int argc, wchar_t** argv) {
    if (argc < 2) return wprintf(L"usage: setup_preview <folder> [clip]\n"), 1;
    const wstring out = argv[1];
    const bool clip = argc > 2 && !wcscmp(argv[2], L"clip");
    CreateDirectoryW(out.c_str(), nullptr);
    if (FAILED(CoInitializeEx(nullptr, COINIT_MULTITHREADED))) return 1;
    if (FAILED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&g_wic)))) return 1;
    Painter paint;
    if (!paint.Start()) return wprintf(L"no drawing\n"), 1;
    Payload p;
    p.build = "echo-test-33", p.built = "Dec 22 2026 02:02:34";
    const bool everybody = argc > 2 && !wcscmp(argv[2], L"release");
    if (everybody) p.release = true, p.build = "1.0.0-rc1", g_release_words = argc > 3;

    Look ready;
    ready.game = ready.known = true, ready.version = "1.10.89.0";
    State checking, main;
    main.mode = Mode::Main, main.look = ready;
    auto with = [&](const std::function<void(State&)>& change) {
        State s = main;
        change(s);
        return s;
    };
    const State host_update = with([](State& s) { s.look.role.host = true, s.look.mod.state = ModState::Older, s.look.mod.build = "echo-test-30", s.look.logs = true; });
    auto working = [&](int step, const wchar_t* text) {
        State s = host_update;
        s.mode = Mode::Working, s.job = Job::Install, s.updating = true, s.step = step, s.step_text = text;
        return s;
    };
    State done = host_update;
    done.mode = Mode::Result, done.job = Job::Install;
    done.outcome.ok = true, done.outcome.step = 4, done.outcome.title = L"UPDATED", done.outcome.role.host = true;
    done.outcome.lines = {L"Any player can host or join: you choose in the game, under Multiplayer.", L"Your saves were copied first (95 files). The copy is in Documents, in \"DS2 Co-op - save backups\"."};

    if (clip) {
        const vector<Beat> run = {{0, checking}, {1.3, host_update}, {3.7, host_update, 0}, {4.5, working(0, L"Checking the game")}, {4.7, working(1, L"Copying your saves to a safe place")},
                                  {5.6, working(1, L"Copying your saves: 64 files")}, {6.3, working(2, L"Putting the mod in")}, {6.6, working(3, L"Making sure Windows keeps the file")}, {10.6, done}, {13.2, done, 0}};
        Play(paint, p, run, 16.0, 0, 30, 1.0f, Join(out, L"f"));
        wprintf(L"clip frames written\n");
        return 0;
    }
    struct Still {
        const wchar_t* name;
        vector<Beat> beats;
        double at;
    };
    State failed = host_update;
    failed.mode = Mode::Result, failed.job = Job::Install, failed.outcome.step = 3, failed.outcome.title = L"NOTHING WAS INSTALLED";
    failed.outcome.lines = {L"The mod file was gone or changed right after it was written. A security program on this PC has probably taken it.", L"Do not switch your antivirus off. Send what it said to contact.pawelpl101@gmail.com.",
                            L"Everything in the game folder was put back as it was."};
    State removed = main;
    removed.mode = Mode::Result, removed.job = Job::Remove, removed.outcome.ok = true, removed.outcome.title = L"REMOVED";
    removed.outcome.lines = {L"The game is as it was before the mod.", L"Your saves and their copies were not touched.", L"The mod's logs stay in the game folder (ds2coop)."};
    State logged = with([](State& s) { s.look.mod.state = ModState::Same, s.look.coop_fits = true, s.look.mod.build = "echo-test-33", s.look.logs = true; });
    logged.mode = Mode::Result, logged.job = Job::GetLog, logged.outcome.ok = true, logged.outcome.title = L"THE LOG IS ON YOUR DESKTOP";
    logged.outcome.lines = {L"Death Stranding 2 Multiplayer log 2026-12-22 0130.txt", L"Need help? Send that file to contact.pawelpl101@gmail.com."};
    State guest_done = main;
    guest_done.mode = Mode::Result, guest_done.job = Job::Install, guest_done.outcome.ok = true, guest_done.outcome.step = 4, guest_done.outcome.title = L"INSTALLED";
    guest_done.outcome.lines = {L"Any player can host or join: you choose in the game, under Multiplayer.", L"Your saves were copied first (41 files). The copy is in Documents, in \"DS2 Co-op - save backups\"."};
    State broken;
    broken.mode = Mode::Broken;
    State turned = guest_done;
    turned.part = Part::Uninstall, turned.look.un_beside = turned.look.log_beside = true, turned.outcome.lines.push_back(kNowUninstall);
    State turned_most = done;
    turned_most.part = Part::Uninstall, turned_most.look.un_beside = turned_most.look.log_beside = true, turned_most.outcome.role.address_changed = true, turned_most.outcome.lines.push_back(kNowUninstall);
    const State un_ready = with([](State& s) { s.part = Part::Uninstall, s.look.un_beside = s.look.log_beside = true, s.look.mod.state = ModState::Same, s.look.coop_fits = true, s.look.mod.build = "echo-test-33", s.look.logs = true; });
    const State un_other = with([](State& s) { s.part = Part::Uninstall, s.look.un_beside = s.look.log_beside = true, s.look.role.host = true, s.look.mod.state = ModState::Older, s.look.mod.build = "echo-test-32", s.look.logs = true; });
    State un_removed = removed;
    un_removed.outcome.lines.push_back(kSetupAgainLogGone);
    State un_nothing = main;
    un_nothing.mode = Mode::Result, un_nothing.job = Job::Remove, un_nothing.outcome.ok = true, un_nothing.outcome.title = L"IT WAS NOT INSTALLED";
    un_nothing.outcome.lines = {L"There was no mod file in the game folder.", kSetupAgainLogGone};
    const State beside_update = with([](State& s) { s.look.role.host = true, s.look.mod.state = ModState::Older, s.look.mod.build = "echo-test-30", s.look.logs = true, s.look.un_beside = s.look.log_beside = true; });
    const State beside_same = with([](State& s) { s.look.mod.state = ModState::Same, s.look.coop_fits = true, s.look.mod.build = "echo-test-33", s.look.logs = true, s.look.un_beside = s.look.log_beside = true; });
    State log_done = logged;
    log_done.part = Part::GetLog, log_done.look.log_beside = true;
    State log_works = log_done;
    log_works.mode = Mode::Working;
    const vector<Still> stills = {
        {L"01-checking", {{0, checking}}, 0.75},
        {L"02-ready-guest", {{0, checking}, {1.2, main}}, 3.4},
        {L"03-update-host", {{0, checking}, {1.2, host_update}}, 3.4},
        {L"04-update-host-hover", {{0, checking}, {1.2, host_update}, {3.0, host_update, 0}}, 3.62},
        {L"05-working-saves", {{0, checking}, {1.2, host_update}, {3.0, working(0, L"Checking the game")}, {3.2, working(1, L"Copying your saves: 64 files")}}, 4.1},
        {L"06-working-check", {{0, checking}, {1.2, host_update}, {3.0, working(0, L"")}, {3.2, working(1, L"")}, {4.4, working(2, L"")}, {4.6, working(3, L"Making sure Windows keeps the file")}}, 6.3},
        {L"07-done-host", {{0, checking}, {1.2, host_update}, {3.0, working(3, L"")}, {5.0, done}}, 7.4},
        {L"08-done-guest", {{0, checking}, {1.2, main}, {3.0, guest_done}}, 6.0},
        {L"09-same", {{0, checking}, {1.2, with([](State& s) { s.look.role.host = true, s.look.mod.state = ModState::Same, s.look.coop_fits = true, s.look.mod.build = "echo-test-33", s.look.logs = true; })}, {3.0, with([](State& s) { s.look.role.host = true, s.look.mod.state = ModState::Same, s.look.coop_fits = true, s.look.mod.build = "echo-test-33", s.look.logs = true; }), 2}}, 3.6},
        {L"10-newer", {{0, checking}, {1.2, with([](State& s) { s.look.mod.state = ModState::Newer, s.look.mod.build = "echo-test-34", s.look.logs = true; })}}, 3.4},
        {L"11-running", {{0, checking}, {1.2, with([](State& s) { s.look.running = true, s.look.mod.state = ModState::Older, s.look.logs = true; })}}, 3.5},
        {L"12-not-found", {{0, checking}, {1.2, with([](State& s) { s.look = Look(); })}}, 3.4},
        {L"13-other-version", {{0, checking}, {1.2, with([](State& s) { s.look.known = false, s.look.version.clear(); })}}, 3.4},
        {L"14-other-mod", {{0, checking}, {1.2, with([](State& s) { s.look.mod.state = ModState::Foreign; })}}, 3.4},
        {L"15-failed", {{0, checking}, {1.2, host_update}, {3.0, working(3, L"Making sure Windows keeps the file")}, {5.0, failed}}, 6.2},
        {L"16-removed", {{0, checking}, {1.2, main}, {2.6, removed}}, 4.4},
        {L"17-log", {{0, checking}, {1.2, logged}}, 3.4},
        {L"18-damaged", {{0, broken}}, 2.4},
        {L"19-other-network", {{0, checking}, {1.2, with([](State& s) { s.look.role.same_network = false; })}}, 3.4},
        {L"20-address-changed", {{0, checking}, {1.2, with([](State& s) { s.look.role.host = s.look.role.address_changed = true; })}}, 3.4},
        {L"21-settings-old", {{0, checking}, {1.2, with([](State& s) { s.look.mod.state = ModState::Same, s.look.coop_fits = false, s.look.mod.build = "echo-test-33", s.look.logs = true; })}}, 3.4},
        {L"22-ready-with-logs", {{0, checking}, {1.2, with([](State& s) { s.look.logs = true; })}}, 3.4},
        {L"23-update-other-network", {{0, checking}, {1.2, with([](State& s) { s.look.mod.state = ModState::Older, s.look.mod.build = "echo-test-32", s.look.logs = true, s.look.role.same_network = false; })}}, 3.4},
        {L"24-other-mod-with-logs", {{0, checking}, {1.2, with([](State& s) { s.look.mod.state = ModState::Foreign, s.look.logs = true; })}}, 3.4},
        {L"25-done-address-changed", {{0, checking}, {1.2, host_update}, {3.0, [&] { State s = done; s.outcome.role.address_changed = true; return s; }()}}, 6.0},
        {L"26-setup-done-now-uninstall", {{0, checking}, {1.2, main}, {3.0, turned}}, 6.0},
        {L"27-setup-done-now-uninstall-most-text", {{0, checking}, {1.2, host_update}, {3.0, turned_most}}, 6.0},
        {L"28-uninstall-ready", {{0, checking}, {1.2, un_ready}}, 3.4},
        {L"29-uninstall-ready-other-build", {{0, checking}, {1.2, un_other}}, 3.4},
        {L"30-uninstall-removed", {{0, checking}, {1.2, un_ready}, {2.6, un_removed}}, 4.4},
        {L"31-uninstall-nothing-there", {{0, checking}, {1.2, un_nothing}}, 3.4},
        {L"32-setup-update-beside-the-other-two", {{0, checking}, {1.2, beside_update}}, 3.4},
        {L"33-setup-same-beside-the-other-two", {{0, checking}, {1.2, beside_same}}, 3.4},
        {L"34-get-log-working", {{0, checking}, {1.2, log_works}}, 2.2},
        {L"35-get-log-done", {{0, checking}, {1.2, log_works}, {2.4, log_done}}, 4.4},
    };
    float least = kH;
    const wchar_t* nearest = L"";
    for (const Still& s : stills)
        if (argc < 3 || everybody || wcsstr(s.name, argv[2])) {
            Play(paint, p, s.beats, s.at, 0, 0, argc > 3 && !everybody ? 2.0f : 1.0f, Join(out, s.name));
            if (kStrandY - paint.words_end < least) least = kStrandY - paint.words_end, nearest = s.name;
        }
    wprintf(L"the words come nearest to the strand in %ls: %.1f above it\n", nearest, least);
    wprintf(L"%d pictures written\n", static_cast<int>(stills.size()));
    paint.End();
    return 0;
}

#else
#ifdef SETUP_TEST_HOOKS
constexpr wchar_t kClass[] = L"DS2CoopSetupTestWindow", kOneWindow[] = L"Local\\DS2CoopSetupTest.OneWindow";
constexpr wchar_t kLogClass[] = L"DS2CoopSetupTestLogWindow", kOneLogWindow[] = L"Local\\DS2CoopSetupTest.OneLogWindow";
#else
constexpr wchar_t kClass[] = L"DS2CoopSetupWindow", kOneWindow[] = L"Local\\DS2CoopSetup.OneWindow";
constexpr wchar_t kLogClass[] = L"DS2CoopSetupLogWindow", kOneLogWindow[] = L"Local\\DS2CoopSetup.OneLogWindow";
#endif
constexpr UINT kMsgChecked = WM_APP + 1, kMsgStep = WM_APP + 2, kMsgDone = WM_APP + 3;
constexpr UINT kMsgAskedRemove = WM_APP + 4;
#ifdef SETUP_TEST_HOOKS
constexpr UINT kMsgShot = WM_APP + 77, kMsgCmd = WM_APP + 78, kMsgWords = WM_APP + 79, kMsgCount = WM_APP + 80, kMsgRoom = WM_APP + 81;
constexpr UINT kMsgButtons = WM_APP + 82;
static LRESULT g_keys = 0, g_frames = 0;
#endif

struct App {
    HWND hwnd = nullptr;
    Painter paint;
    ID2D1HwndRenderTarget* target = nullptr;
    float scale = 1;
    Env env;
    Payload payload;
    State state;
    View view;
    Anim anim;
    wstring chosen;
    bool has_chosen = false;
    bool busy = false;
    double began = 0;
    bool waiting = false;
    double show_at = 0;
    Look waiting_look;
    Outcome waiting_outcome;
    double last_frame = 0, last_poll = 0;
    bool tracking = false;
    bool leaving = false;
};
static App* g_app = nullptr;

struct Task {
    HWND hwnd;
    Env env;
    const Payload* payload;
    Job job;
    wstring game;
    bool has_game;
};
static DWORD WINAPI Work(void* param) {
    Task* task = static_cast<Task*>(param);
    const HWND hwnd = task->hwnd;
#ifdef SETUP_TEST_HOOKS
    wchar_t test_root[MAX_PATH];
    if (task->job == Job::None && GetEnvironmentVariableW(L"DS2COOP_SETUP_TEST_ROOT", test_root, MAX_PATH) && IsFile(Join(test_root, L"slow-look"))) Sleep(1500);
#endif
    if (task->job == Job::None) {
        PostMessageW(hwnd, kMsgChecked, 0, reinterpret_cast<LPARAM>(new Look(Inspect(task->env, *task->payload, task->has_game ? &task->game : nullptr))));
    } else {
        Outcome* o = new Outcome;
        if (task->job == Job::Install) *o = Install(task->env, *task->payload, task->game, [hwnd](int step, const wstring& text) { PostMessageW(hwnd, kMsgStep, static_cast<WPARAM>(step), reinterpret_cast<LPARAM>(new wstring(text))); });
        else if (task->job == Job::Remove) *o = Remove(task->env, *task->payload, task->game);
        else *o = GetLog(task->env, task->game);
        PostMessageW(hwnd, kMsgDone, 0, reinterpret_cast<LPARAM>(o));
    }
    delete task;
    return 0;
}
static void Start(App& app, Job job) {
    if (job != Job::None && app.env.read_addresses) app.env.addresses = app.env.read_addresses();
    Task* task = new Task{app.hwnd, app.env, &app.payload, job, job == Job::None ? app.chosen : app.state.look.dir, job == Job::None ? app.has_chosen : true};
    GetLocalTime(&task->env.now);
    app.busy = true, app.began = Now();
    HANDLE thread = CreateThread(nullptr, 0, &Work, task, 0, nullptr);
    if (thread) CloseHandle(thread);
    else Work(task);
}
static void Show(App& app) {
    const View fresh = BuildView(app.state, app.payload);
    const bool changed = !SameWords(fresh, app.view);
    app.view = fresh;
    if (changed) {
        Changed(app.view, app.anim, Now());
        SetWindowTextW(app.hwnd, (L"Death Stranding 2: Multiplayer Setup - " + app.view.headline).c_str());
        POINT at;
        if (GetCursorPos(&at) && ScreenToClient(app.hwnd, &at)) app.anim.hot = app.paint.Hit(app.view, static_cast<float>(at.x) / app.scale, static_cast<float>(at.y) / app.scale);
        app.anim.down = -1;
    }
}
static void Renamed(App& app, const Outcome& outcome) {
    if (!outcome.self.empty()) app.env.self = outcome.self, app.state.part = PartOf(app.env.self);
}
static void Begin(App& app, Job job) {
    app.state.updating = UpdateWaits(app.state.look);
    app.state.job = job;
    app.state.mode = Mode::Working, app.state.step = 0, app.state.step_text.clear();
    Show(app);
    Start(app, app.state.job);
}
static void Arrived(App& app) {
    if (app.state.mode != Mode::Main || !app.state.look.game || app.busy) return;
    if (app.state.part == Part::GetLog) {
        Begin(app, Job::GetLog);
    } else if (app.state.part == Part::Uninstall && app.state.look.mod.state == ModState::None) {
        app.state.job = Job::Remove, app.state.outcome = NothingToRemove(app.env), app.state.mode = Mode::Result;
        Renamed(app, app.state.outcome);
        app.state.look = Inspect(app.env, app.payload, app.has_chosen ? &app.chosen : nullptr);
    }
}
static void LookAgain(App& app) {
    if (app.env.read_addresses) app.env.addresses = app.env.read_addresses();
    app.state.look = Inspect(app.env, app.payload, app.has_chosen ? &app.chosen : nullptr);
    app.state.mode = Mode::Main, app.state.job = Job::None;
    Arrived(app);
    Show(app);
}
static bool ChooseFolder(HWND owner, wstring* folder) {
    IFileOpenDialog* dialog = nullptr;
    if (FAILED(CoCreateInstance(CLSID_FileOpenDialog, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&dialog)))) return false;
    DWORD options = 0;
    dialog->GetOptions(&options);
    dialog->SetOptions(options | FOS_PICKFOLDERS | FOS_FORCEFILESYSTEM | FOS_PATHMUSTEXIST);
    dialog->SetTitle(L"Choose the folder that DS2.exe is in");
    bool chosen = false;
    IShellItem* item = nullptr;
    if (SUCCEEDED(dialog->Show(owner)) && SUCCEEDED(dialog->GetResult(&item))) {
        PWSTR path = nullptr;
        if (SUCCEEDED(item->GetDisplayName(SIGDN_FILESYSPATH, &path)) && path) *folder = path, chosen = true;
        CoTaskMemFree(path);
        item->Release();
    }
    dialog->Release();
    return chosen;
}
static bool Settled(const App& app) { return Now() - app.anim.view_at >= 0.5; }
static void Do(App& app, int cmd) {
    if (app.busy || app.waiting) return;
    bool offered = false;
    for (const ButtonSpec& b : app.view.buttons) offered = offered || b.cmd == cmd;
    if (!offered) return;
    switch (cmd) {
        case kInstall:
        case kRemove:
        case kGetLog:
            if (app.state.mode != Mode::Main || !app.state.look.game) return;
            app.state.updating = UpdateWaits(app.state.look);
            app.state.job = cmd == kInstall ? Job::Install : cmd == kRemove ? Job::Remove : Job::GetLog;
            app.state.mode = Mode::Working, app.state.step = 0, app.state.step_text.clear();
            Show(app);
            Start(app, app.state.job);
            break;
        case kChoose: {
            wstring folder;
            if (!ChooseFolder(app.hwnd, &folder)) return;
            app.chosen = folder, app.has_chosen = true;
            app.state.chose_wrong = !GameIn(folder);
            LookAgain(app);
            break;
        }
        case kAgain:
            if (app.state.mode != Mode::Broken) LookAgain(app);
            break;
        case kClose:
            PostMessageW(app.hwnd, WM_CLOSE, 0, 0);
            break;
    }
}
static bool MakeTarget(App& app) {
    RECT client;
    GetClientRect(app.hwnd, &client);
    D2D1_RENDER_TARGET_TYPE how = D2D1_RENDER_TARGET_TYPE_SOFTWARE;
#ifdef SETUP_TEST_HOOKS
    wchar_t card[4];
    if (GetEnvironmentVariableW(L"DS2COOP_SETUP_TEST_CARD", card, 4)) how = D2D1_RENDER_TARGET_TYPE_DEFAULT;
#endif
    const D2D1_RENDER_TARGET_PROPERTIES props = D2D1::RenderTargetProperties(how, D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_IGNORE), 96 * app.scale, 96 * app.scale);
    if (FAILED(app.paint.d2d->CreateHwndRenderTarget(props, D2D1::HwndRenderTargetProperties(app.hwnd, D2D1::SizeU(static_cast<UINT32>(client.right), static_cast<UINT32>(client.bottom))), &app.target))) return false;
    if (app.paint.Use(app.target)) return true;
    app.paint.Drop();
    Release(app.target);
    return false;
}
static void Tick(App& app) {
    const double now = Now();
    const float dt = static_cast<float>(std::min(0.1, now - app.last_frame));
    app.last_frame = now;
    if (app.waiting && now >= app.show_at) {
        app.waiting = false;
        if (app.state.mode == Mode::Checking) app.state.look = app.waiting_look, app.state.mode = Mode::Main, Arrived(app);
        else app.state.outcome = app.waiting_outcome, app.state.mode = Mode::Result, Renamed(app, app.waiting_outcome), app.state.look = Inspect(app.env, app.payload, app.has_chosen ? &app.chosen : nullptr);
        Show(app);
    }
    if (app.state.mode == Mode::Main && !app.busy && now - app.last_poll > 1.0) {
        app.last_poll = now;
        if (app.state.look.game && app.env.game_runs && app.env.game_runs() != app.state.look.running) LookAgain(app);
        else if (!NetworkNote(app.state.look.role).empty() && app.env.read_addresses && app.env.read_addresses() != app.env.addresses) LookAgain(app);
    }
    Advance(app.view, app.anim, now, dt);
}
static void Draw(App& app) {
    if (IsIconic(app.hwnd)) return;
    if (!app.target && !MakeTarget(app)) return;
    if (app.target->CheckWindowState() & D2D1_WINDOW_STATE_OCCLUDED) return;
    app.target->BeginDraw();
    app.target->SetTransform(D2D1::Matrix3x2F::Identity());
    app.paint.Paint(app.view, app.anim, app.last_frame);
    if (app.target->EndDraw() == D2DERR_RECREATE_TARGET) app.paint.Drop(), Release(app.target);
#ifdef SETUP_TEST_HOOKS
    ++g_frames;
#endif
}
static void Place(App& app, const RECT* suggested) {
    HMONITOR monitor = MonitorFromWindow(app.hwnd, MONITOR_DEFAULTTONEAREST);
    MONITORINFO info = {sizeof(info)};
    GetMonitorInfoW(monitor, &info);
    const float room_w = static_cast<float>(info.rcWork.right - info.rcWork.left), room_h = static_cast<float>(info.rcWork.bottom - info.rcWork.top);
    app.scale = std::min({static_cast<float>(GetDpiForWindow(app.hwnd)) / 96.0f, room_w * 0.97f / kW, room_h * 0.97f / kH});
    const int w = static_cast<int>(kW * app.scale + 0.5f), h = static_cast<int>(kH * app.scale + 0.5f);
    int x = info.rcWork.left + (static_cast<int>(room_w) - w) / 2, y = info.rcWork.top + (static_cast<int>(room_h) - h) / 2;
    if (suggested) x = suggested->left, y = suggested->top;
    SetWindowPos(app.hwnd, nullptr, x, y, w, h, SWP_NOZORDER | SWP_NOACTIVATE);
    app.paint.Drop();
    Release(app.target);
}
static LRESULT CALLBACK Proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    App& app = *g_app;
    switch (msg) {
        case WM_TIMER:
            Tick(app);
            InvalidateRect(hwnd, nullptr, FALSE);
            return 0;
        case WM_PAINT:
            Draw(app);
            ValidateRect(hwnd, nullptr);
            return 0;
        case WM_ERASEBKGND:
            return 1;
        case WM_SIZE:
            if (app.target) app.target->Resize(D2D1::SizeU(LOWORD(lp), HIWORD(lp)));
            return 0;
        case WM_DPICHANGED:
            Place(app, reinterpret_cast<const RECT*>(lp));
            return 0;
        case WM_DISPLAYCHANGE:
            InvalidateRect(hwnd, nullptr, FALSE);
            return 0;
        case WM_MOUSEMOVE: {
            app.anim.hot = app.paint.Hit(app.view, static_cast<float>(GET_X_LPARAM(lp)) / app.scale, static_cast<float>(GET_Y_LPARAM(lp)) / app.scale);
            if (!app.tracking) {
                TRACKMOUSEEVENT track = {sizeof(track), TME_LEAVE, hwnd, 0};
                app.tracking = TrackMouseEvent(&track) != 0;
            }
            return 0;
        }
        case WM_MOUSELEAVE:
            app.tracking = false, app.anim.hot = -1;
            return 0;
        case WM_SETCURSOR:
            if (LOWORD(lp) == HTCLIENT) return SetCursor(LoadCursorW(nullptr, app.anim.hot != -1 ? IDC_HAND : IDC_ARROW)), TRUE;
            break;
        case WM_LBUTTONDOWN: {
            const int hit = app.paint.Hit(app.view, static_cast<float>(GET_X_LPARAM(lp)) / app.scale, static_cast<float>(GET_Y_LPARAM(lp)) / app.scale);
            app.anim.focus = -1;
            if (hit == -1) return ReleaseCapture(), SendMessageW(hwnd, WM_NCLBUTTONDOWN, HTCAPTION, 0), 0;
            if (hit >= 0 && !Settled(app)) return 0;
            app.anim.down = app.anim.hot = hit;
            SetCapture(hwnd);
            return 0;
        }
        case WM_LBUTTONUP: {
            const int hit = app.paint.Hit(app.view, static_cast<float>(GET_X_LPARAM(lp)) / app.scale, static_cast<float>(GET_Y_LPARAM(lp)) / app.scale), down = app.anim.down;
            app.anim.down = -1;
            ReleaseCapture();
            if (down != hit || hit == -1) return 0;
            if (hit == -2) PostMessageW(hwnd, WM_CLOSE, 0, 0);
            else if (static_cast<size_t>(hit) < app.view.buttons.size() && Settled(app)) Do(app, app.view.buttons[static_cast<size_t>(hit)].cmd);
            return 0;
        }
        case WM_CAPTURECHANGED:
            app.anim.down = -1;
            return 0;
        case WM_KEYDOWN: {
#ifdef SETUP_TEST_HOOKS
            ++g_keys;
#endif
            const int count = static_cast<int>(std::min<size_t>(app.view.buttons.size(), kMaxButtons));
            if (wp == VK_ESCAPE) PostMessageW(hwnd, WM_CLOSE, 0, 0);
            else if (wp == VK_TAB && count) app.anim.focus = (app.anim.focus + (GetKeyState(VK_SHIFT) < 0 ? count - 1 : 1) + (app.anim.focus < 0 && GetKeyState(VK_SHIFT) < 0 ? 1 : 0)) % count;
            else if ((wp == VK_RETURN || wp == VK_SPACE) && count && !(lp & (1 << 30)) && Settled(app)) Do(app, app.view.buttons[static_cast<size_t>(app.anim.focus >= 0 && app.anim.focus < count ? app.anim.focus : 0)].cmd);
            return 0;
        }
        case WM_SHOWWINDOW:
            if (wp) app.leaving = false;
            break;
        case WM_ACTIVATEAPP:
            if (wp && app.state.mode == Mode::Main && !app.busy && !app.waiting && app.hwnd) LookAgain(app);
            return 0;
        case kMsgAskedRemove:
            if (app.state.part == Part::Setup && app.state.mode == Mode::Main && !app.busy && !app.waiting && app.hwnd && !app.state.asked_remove) {
                app.state.asked_remove = true;
                LookAgain(app);
            }
            return 0;
        case kMsgChecked: {
            Look* look = reinterpret_cast<Look*>(lp);
            app.busy = false, app.waiting = true, app.waiting_look = *look, app.show_at = app.began + 1.25;
            delete look;
            if (app.leaving) DestroyWindow(hwnd);
            return 0;
        }
        case kMsgStep: {
            wstring* text = reinterpret_cast<wstring*>(lp);
            if (app.state.mode == Mode::Working) app.state.step = static_cast<int>(wp), app.state.step_text = *text, Show(app);
            delete text;
            return 0;
        }
        case kMsgDone: {
            Outcome* outcome = reinterpret_cast<Outcome*>(lp);
            app.busy = false, app.waiting = true, app.waiting_outcome = *outcome, app.show_at = std::max(Now() + 0.35, app.began + 1.0);
            delete outcome;
            return 0;
        }
#ifdef SETUP_TEST_HOOKS
        case kMsgShot: {
            IWICImagingFactory* wic = nullptr;
            wchar_t root[MAX_PATH], name[64];
            if (GetEnvironmentVariableW(L"DS2COOP_SETUP_TEST_ROOT", root, MAX_PATH) && SUCCEEDED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&wic)))) {
                swprintf_s(name, L"shot-%02d.png", static_cast<int>(wp));
                SavePicture(app.paint, wic, app.view, app.anim, app.last_frame, 1.0f, Join(root, name));
                wic->Release();
                Release(app.target);
            }
            return 0;
        }
        case kMsgCmd:
            Do(app, static_cast<int>(wp));
            return 0;
        case kMsgCount:
            return wp ? g_frames : g_keys;
        case kMsgRoom:
            return 1000 + static_cast<LRESULT>(std::floor(kStrandY - app.paint.words_end));
        case kMsgButtons: {
            const vector<D2D1_RECT_F> row = app.paint.ButtonRects(app.view);
            return row.empty() ? 0 : static_cast<LRESULT>(std::ceil(row.back().right));
        }
        case kMsgWords: {
            wchar_t root[MAX_PATH];
            if (!GetEnvironmentVariableW(L"DS2COOP_SETUP_TEST_ROOT", root, MAX_PATH)) return 0;
            wstring all = app.view.kicker + L"\n" + app.view.headline + L"\n";
            for (const wstring& line : app.view.lines) all += line + L"\n";
            for (const wstring& line : app.view.todo) all += line + L"\n";
            all += app.view.notice + L"\n" + app.view.step_text + L"\n" + app.view.tag + L"\n";
            for (const ButtonSpec& b : app.view.buttons) all += L"[" + b.label + L"]\n";
            char utf8[8192];
            const int n = WideCharToMultiByte(CP_UTF8, 0, all.c_str(), static_cast<int>(all.size()), utf8, sizeof(utf8), nullptr, nullptr);
            wchar_t name[40];
            swprintf_s(name, L"words-%02d.txt", static_cast<int>(wp));
            WriteWhole(Join(root, name), reinterpret_cast<const BYTE*>(utf8), static_cast<size_t>(n > 0 ? n : 0));
            return 0;
        }
#endif
        case WM_CLOSE:
            if (app.busy && app.state.mode == Mode::Checking) return app.leaving = true, ShowWindow(hwnd, SW_HIDE), 0;
            if (app.view.can_close && !app.busy) DestroyWindow(hwnd);
            return 0;
        case WM_DESTROY:
            KillTimer(hwnd, 1);
            PostQuitMessage(0);
            return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

int APIENTRY wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int) {
    SetErrorMode(SEM_FAILCRITICALERRORS);
#ifdef SETUP_TEST_HOOKS
    wchar_t root[MAX_PATH], text[64];
    if (!GetEnvironmentVariableW(L"DS2COOP_SETUP_TEST_ROOT", root, MAX_PATH)) return 2;
#endif
    const bool for_log = PartOf(OwnFile()) == Part::GetLog;
    const wchar_t* const window_class = for_log ? kLogClass : kClass;
    HANDLE once = CreateMutexW(nullptr, TRUE, for_log ? kOneLogWindow : kOneWindow);
    if (once && GetLastError() == ERROR_ALREADY_EXISTS) {
        if (HWND other = FindWindowW(window_class, nullptr)) {
            ShowWindow(other, SW_RESTORE), SetForegroundWindow(other);
            if (PartOf(OwnFile()) == Part::Uninstall) PostMessageW(other, kMsgAskedRemove, 0, 0);
        }
        return 0;
    }
    if (FAILED(CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE))) return 1;
    App app;
    g_app = &app;
    const bool whole = LoadPayload(&app.payload);
    app.env = RealEnv();
#ifdef SETUP_TEST_HOOKS
    {
        const wstring r = root;
        app.env.steam = {Join(r, L"Steam")}, app.env.documents = app.env.user_documents = Join(r, L"Documents"), app.env.desktop = Join(r, L"Desktop");
        app.env.temp = Join(r, L"Temp");
        if (!Inside(r, app.env.self)) app.env.self.clear();
        app.env.addresses.clear();
        if (GetEnvironmentVariableW(L"DS2COOP_SETUP_TEST_ADDRESS", text, 64)) app.env.addresses.push_back(wcstoul(text, nullptr, 16));
        app.env.read_addresses = [r, at_start = app.env.addresses] {
            const string now = TextOf(Join(r, L"addresses-now"));
            return now.empty() ? at_start : vector<uint32_t>{strtoul(now.c_str(), nullptr, 16)};
        };
        app.env.computer = GetEnvironmentVariableW(L"DS2COOP_SETUP_TEST_NAME", text, 64) ? text : L"A-TEST-PC";
        char build_name[64];
        if (GetEnvironmentVariableA("DS2COOP_SETUP_TEST_BUILD", build_name, sizeof(build_name))) app.payload.build = build_name;
        app.env.game_runs = [r] { return IsFile(Join(r, L"game-is-running")); };
        app.env.after_write = [r](int i) {
            if (i == 1 && IsFile(Join(r, L"antivirus-takes-it"))) DeleteFileW(Join(r, L"Steam\\steamapps\\common\\DEATH STRANDING 2 - ON THE BEACH\\winhttp.dll").c_str());
        };
    }
#endif
    if (const wstring out = OutOfZip(app.env); !out.empty()) return MessageBoxW(nullptr, out.c_str(), L"Death Stranding 2: Multiplayer Setup", MB_OK | MB_ICONWARNING | MB_SETFOREGROUND), 0;
    if (!app.paint.Start()) return MessageBoxW(nullptr, L"This PC's Windows cannot draw the installer's window (Direct2D is missing).", L"Death Stranding 2: Multiplayer Setup", MB_OK | MB_ICONWARNING), 1;
    WNDCLASSEXW cls = {sizeof(cls)};
    cls.lpfnWndProc = &Proc, cls.hInstance = instance, cls.lpszClassName = window_class;
    cls.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    cls.hIcon = cls.hIconSm = LoadIconW(instance, MAKEINTRESOURCEW(1));
    cls.hbrBackground = static_cast<HBRUSH>(GetStockObject(BLACK_BRUSH));
    if (!RegisterClassExW(&cls)) return 1;
    POINT mouse = {};
    GetCursorPos(&mouse);
    MONITORINFO info = {sizeof(info)};
    GetMonitorInfoW(MonitorFromPoint(mouse, MONITOR_DEFAULTTOPRIMARY), &info);
    app.hwnd = CreateWindowExW(WS_EX_APPWINDOW, window_class, L"Death Stranding 2: Multiplayer Setup", WS_POPUP | WS_SYSMENU | WS_MINIMIZEBOX, info.rcWork.left + 40, info.rcWork.top + 40, static_cast<int>(kW), static_cast<int>(kH), nullptr, nullptr, instance, nullptr);
    if (!app.hwnd) return 1;
    Place(app, nullptr);
    const DWORD rounded = 2;
    DwmSetWindowAttribute(app.hwnd, 33, &rounded, sizeof(rounded));
    app.anim.start = app.anim.view_at = app.last_frame = Now();
    app.state.part = PartOf(app.env.self);
    if (whole) app.state.mode = Mode::Checking;
    else app.state.mode = Mode::Broken;
    app.view = BuildView(app.state, app.payload);
    Changed(app.view, app.anim, app.anim.start);
    SetWindowTextW(app.hwnd, (L"Death Stranding 2: Multiplayer Setup - " + app.view.headline).c_str());
    if (whole) Start(app, Job::None);
    SetTimer(app.hwnd, 1, 15, nullptr);
#ifdef SETUP_TEST_HOOKS
    ShowWindow(app.hwnd, SW_SHOWNOACTIVATE);
#else
    ShowWindow(app.hwnd, SW_SHOWNORMAL);
    SetForegroundWindow(app.hwnd);
#endif
    MSG msg;
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) TranslateMessage(&msg), DispatchMessageW(&msg);
    app.paint.Drop();
    Release(app.target);
    app.paint.End();
    CoUninitialize();
    if (once) CloseHandle(once);
    return 0;
}
#endif
