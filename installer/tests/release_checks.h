#pragma once

static vector<wstring> AllWords(const View& v) {
    vector<wstring> all = {v.kicker, v.headline, v.notice, v.step_text, v.tag, v.build};
    all.insert(all.end(), v.lines.begin(), v.lines.end()), all.insert(all.end(), v.todo.begin(), v.todo.end());
    for (const ButtonSpec& b : v.buttons) all.push_back(b.label);
    return all;
}
static bool SaysAny(const View& v, std::initializer_list<const wchar_t*> parts, const wchar_t** which) {
    for (const wstring& w : AllWords(v))
        for (const wchar_t* part : parts)
            if (Lower(w).find(Lower(part)) != wstring::npos) return *which = part, true;
    return false;
}
template <class F> static int EveryScreen(const Payload& p, F&& see) {
    int n = 0;
    for (Part part : {Part::Setup, Part::Uninstall, Part::GetLog})
        for (ModState mod : {ModState::None, ModState::Same, ModState::Older, ModState::Newer, ModState::Foreign, ModState::Unreadable})
            for (int bits = 0; bits < 512; ++bits) {
                State x;
                x.look.game = (bits & 256) == 0, x.look.version = "1.10.89.0", x.part = part;
                x.look.mod.state = mod, x.look.known = (bits & 1) != 0, x.look.running = (bits & 2) != 0, x.look.logs = (bits & 4) != 0, x.look.coop_fits = (bits & 8) != 0;
                x.look.un_beside = (bits & 16) != 0, x.look.log_beside = (bits & 32) != 0, x.look.role.host = (bits & 64) != 0, x.look.role.same_network = p.release || (bits & 128) == 0;
                x.look.mod.build = mod == ModState::Same ? p.build : mod == ModState::None ? "" : "1.0.0-rc0";
                x.outcome.role = x.look.role;
                for (Mode mode : {Mode::Main, Mode::Checking, Mode::Broken, Mode::Working, Mode::Result})
                    for (Job job : {Job::Install, Job::Remove, Job::GetLog}) {
                        if (mode != Mode::Working && mode != Mode::Result && job != Job::Install) continue;
                        x.mode = mode, x.job = job;
                        for (int ok = 0; ok < (mode == Mode::Result ? 2 : 1); ++ok)
                            x.outcome.ok = ok != 0, x.outcome.step = ok ? 4 : 2, x.outcome.title = L"A RESULT", x.outcome.lines = {L"A line."}, see(BuildView(x, p), x), ++n;
                    }
            }
    return n;
}

static void ReleaseChecks(const Payload& test) {
    const Bytes dll = Blob("DS2COOP-BUILD:1.0.0-rc1|Jan  9 2027 12:00:00|", 190 * 1024, 11), old_test = Blob("DS2COOP-BUILD:echo-test-49|Dec 24 2026 12:00:00|", 170 * 1024, 12);
    Payload p;
    const bool read = ReadPayloadText("build=1.0.0-rc1\r\nbuilt=Jan  9 2027 12:00:00\r\nkind=release\r\n", &p);
    p.dll = dll.data(), p.dll_size = dll.size();
    bool refused = true;
    for (const char* text : {"build=1.0.0-rc1\nbuilt=Jan  9 2027 12:00:00\nkind=release\nhost=192.168.10.31\n", "build=1.0.0-rc1\nbuilt=Jan  9 2027 12:00:00\nkind=release\nsalt=1234567890abcdef\n",
                             "build=1.0.0-rc1\nbuilt=Jan  9 2027 12:00:00\nkind=release\nname=00000000000000ff\n", "build=echo-test-50\nbuilt=Jan  9 2027 12:00:00\nkind=release\n",
                             "build=1.0.0-rc1\nbuilt=Jan  9 2027 12:00:00\n", "build=echo-test-50\nbuilt=Jan  9 2027 12:00:00\nkind=public\nhost=192.168.10.31\n", "build=1.0.0-rc1\nbuilt=soon\nkind=release\n", "kind=release\n"}) {
        Payload q;
        const bool no = !ReadPayloadText(text, &q);
        if (!no) printf("      read, and should not be: %s\n", text);
        refused = refused && no;
    }
    Check(read && p.release && PayloadFits(p) && refused && !test.release, "release: its payload names no host; one with an address, a name of a PC or a test build in it is not used at all");

    const wchar_t* said = L"";
    int bad = 0, top = 0, empty = 0, no_way_out = 0;
    std::map<wstring, int> texts;
    const int screens = EveryScreen(p, [&](const View& v, const State& s) {
        if (SaysAny(v, {L"host pc", L"is the host", L"guest", L"alone", L"test", L"only saves", L"go offline", L"router", L"192.", L"one pc"}, &said)) { if (!bad++) printf("      says %ls: %ls\n", said, v.headline.c_str()); }
        top += v.test, no_way_out += v.buttons.empty() && s.mode == Mode::Result;
        for (const vector<wstring>* l : {&v.lines, &v.todo}) for (const wstring& w : *l) empty += w.empty(), ++texts[w];
    });
    Check(screens > 9000 && !bad && !top && !empty && !no_way_out, "release: no screen of the three programs says which PC is the host, GUEST, ALONE, TEST BUILD, anything of not saving or of the other PC's network");
    int fresh = 0, shown = 0;
    std::map<wstring, int> approved;
    EveryScreen(test, [&](const View& v, const State&) { for (const wstring& w : AllWords(v)) ++approved[w]; });
    for (const auto& t : texts) if (t.first.find(L"1.0.0") == wstring::npos && !approved.count(t.first)) ++fresh, printf("      new: %ls\n", t.first.c_str());
    const bool off = !g_release_words;
    g_release_words = true;
    texts.clear();
    EveryScreen(p, [&](const View& v, const State&) { for (const wstring& w : AllWords(v)) ++texts[w]; });
    State failed;
    failed.mode = Mode::Result, failed.job = Job::Install, failed.outcome.title = L"x", failed.outcome.lines = {kReleaseWords[2].now, kReleaseWords[3].now};
    for (const wstring& w : AllWords(BuildView(failed, p))) ++texts[w];
    int old_ones = 0;
    for (const ReleaseWord& w : kReleaseWords) shown += texts.count(w.then) != 0, old_ones += texts.count(w.now) != 0;
    failed.outcome.lines = {kReleaseWords[2].now};
    const bool test_same = BuildView(failed, test).lines[0] == kReleaseWords[2].now && BuildView(failed, test).test;
    g_release_words = false;
    Check(off && !fresh && shown == static_cast<int>(ARRAYSIZE(kReleaseWords)) && !old_ones && test_same, "release: with them off its screens hold only sentences the test build's have; with it each new one is in its place, and a test build's never change");

    int due = 0, wrong = 0;
    for (const bool said_yes : {false, true})
        for (const bool together : {false, true}) {
            g_release_words = said_yes, g_release_together = together;
            EveryScreen(p, [&](const View& w, const State& x) {
                const wstring there = PartView(x, p).notice;
                const bool saving = there == kNoSaving || there == kNoSavingHere || there == kNoSavingThere;
                due += saving && said_yes && !together;
                const bool good = saving ? w.notice == (said_yes && !together ? wstring(kReleaseSaving) : wstring()) : w.notice == there;
                if (!good && !wrong++) printf("      approved %d, together %d, \"%ls\": the amber line is \"%ls\"\n", said_yes, together, w.headline.c_str(), w.notice.c_str());
            });
        }
    g_release_words = false, g_release_together = ds2coop::kReleaseSavesTogether;
    Check(due > 100 && !wrong, "release: once the words are on every screen that needs it says when a multiplayer game saves, and not when the mod saves by itself");
    int misleads = 0, leads = 0;
    EveryScreen(p, [&](const View& w, const State&) { for (const wstring& t : w.todo) misleads += t.find(L"your save") != wstring::npos; });
    g_release_words = true;
    EveryScreen(p, [&](const View& w, const State&) { for (const wstring& t : w.todo) misleads += t.find(L"your save") != wstring::npos, leads += t == L"Start the game and choose Multiplayer on the title screen."; });
    g_release_words = false;
    if (misleads || !leads) printf("      said %d times, the right step %d times\n", misleads, leads);
    Check(!misleads && leads, "release: no screen gives \"load your save\" as the step after an install: without Host or Join in the title menu nobody is met");

    Pc pc;
    MakePc(&pc);
    pc.env.self = Join(pc.root, L"Downloads\\setup.exe");
    Look l = Inspect(pc.env, p, nullptr);
    State s;
    s.mode = Mode::Main, s.look = l;
    View v = BuildView(s, p);
    const bool ready = v.headline == L"READY TO INSTALL" && v.lines == vector<wstring>{L"Your saves are backed up first."} && v.notice.empty() && v.buttons.size() == 1 && !v.test;
    const Outcome in = Install(pc.env, p, pc.game, nullptr);
    if (!in.ok) Show(in);
    const string coop = TextOf(CoopPath(pc.game));
    s.mode = Mode::Result, s.job = Job::Install, s.outcome = in, s.look = Inspect(pc.env, p, nullptr);
    v = BuildView(s, p);
    bool plain = !coop.empty();
    for (char c : coop) plain = plain && ((c >= 0x20 && c < 0x7F) || c == '\r' || c == '\n') && !(c >= '0' && c <= '9');
    const bool todo = v.todo == vector<wstring>{L"Start the game and choose Multiplayer on the title screen.", L"One player picks Host Game. The others pick that game from the list.", L"If Windows asks about the network, allow it."};
    Check(ready && in.ok && in.title == L"INSTALLED" && in.backup.files == 5 && IsPayload(ModPath(pc.game), p) && plain && coop.find("\r\nmenu\r\n") != string::npos && s.look.coop_fits && todo && v.notice.empty(),
          "release: an install copies the saves, puts the mod in and writes the one coop.txt that is the same on every PC, without an address");
    pc.env.addresses = {0x08080808u}, pc.env.computer = L"ANOTHER-PC";
    Check(Inspect(pc.env, p, nullptr).coop_fits && NetworkNote(RoleOf(pc.env, p)).empty(), "release: another address, network or PC name changes nothing: the install still fits");

    const unsigned char host_at[4] = {192, 168, 10, 31};
    bool cleaned = true;
    for (const string& was : {CoopText(true, host_at), CoopText(false, host_at), string("alone\r\n"), string("nonsense 192.168.10.31"), string()}) {
        Pc r;
        MakePc(&r);
        Put(ModPath(r.game), old_test.data(), old_test.size());
        if (!was.empty()) Put(CoopPath(r.game), was);
        State x;
        x.mode = Mode::Main, x.look = Inspect(r.env, p, nullptr);
        const View u = BuildView(x, p);
        const Outcome o = Install(r.env, p, r.game, nullptr);
        const bool one = x.look.mod.state == ModState::Older && !x.look.coop_fits && u.headline == L"UPDATE READY" && u.notice.empty() && o.ok && o.title == L"UPDATED" && !Says(o, L"host") && TextOf(CoopPath(r.game)) == kCoopMenu &&
                         IsPayload(ModPath(r.game), p);
        if (!one) Show(o);
        cleaned = cleaned && one;
        Put(CoopPath(r.game), was.empty() ? string("join 192.168.10.31\r\n") : was);
        x.look = Inspect(r.env, p, nullptr);
        r.env.now.wSecond = 50;
        const bool waits = BuildView(x, p).headline == L"UPDATE READY" && Install(r.env, p, r.game, nullptr).title == L"UPDATED" && TextOf(CoopPath(r.game)) == kCoopMenu;
        cleaned = cleaned && waits;
    }
    Check(cleaned, "release: an update from a test build replaces host, join, alone and anything else in coop.txt: no address of a home stays there");

    Pc r;
    MakePc(&r);
    Put(ModPath(r.game), old_test.data(), old_test.size()), Put(CoopPath(r.game), CoopText(false, host_at));
    const Snapshot before = Snap(r.game);
    r.env.after_write = [&r](int i) { if (i == 1) DeleteFileW(ModPath(r.game).c_str()); };
    const Outcome taken = Install(r.env, p, r.game, nullptr);
    const bool back = !taken.ok && Snap(r.game) == before;
    r.env.after_write = nullptr, r.env.now.wSecond = 51;
    const bool again = Install(r.env, p, r.game, nullptr).ok;
    const Outcome out = Remove(r.env, p, r.game);
    Check(back && again && out.ok && !Exists(ModPath(r.game)) && !Exists(Join(r.game, kModDir)), "release: a security program that takes the file: the old state is back, byte for byte; and REMOVE leaves the game as it was");
}
