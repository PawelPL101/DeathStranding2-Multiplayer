#include "../src/setup_env.h"
#include "../src/setup_view.h"
#include <map>

using namespace setup;

static int g_checks = 0, g_failed = 0;
static void Check(bool ok, const char* what) {
    ++g_checks;
    if (!ok) ++g_failed;
    printf("%s  %s\n", ok ? "ok  " : "FAIL", what);
}
static wstring g_root;
static void MakeDirs(const wstring& path) {
    for (size_t i = 3; i <= path.size(); ++i)
        if (i == path.size() || path[i] == L'\\') CreateDirectoryW(path.substr(0, i).c_str(), nullptr);
}
static void Put(const wstring& path, const void* data, size_t n) {
    MakeDirs(path.substr(0, path.find_last_of(L'\\')));
    HANDLE h = CreateFileW(path.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    DWORD put = 0;
    if (h != INVALID_HANDLE_VALUE) WriteFile(h, data, static_cast<DWORD>(n), &put, nullptr), CloseHandle(h);
}
static void Put(const wstring& path, const string& text) { Put(path, text.data(), text.size()); }
static void RemoveTree(const wstring& dir) {
    if (dir.size() < g_root.size() || dir.compare(0, g_root.size(), g_root)) return;
    WIN32_FIND_DATAW d;
    HANDLE h = FindFirstFileW(Join(dir, L"*").c_str(), &d);
    if (h != INVALID_HANDLE_VALUE) {
        do {
            if (!wcscmp(d.cFileName, L".") || !wcscmp(d.cFileName, L"..")) continue;
            const wstring p = Join(dir, d.cFileName);
            if (d.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) RemoveDirectoryW(p.c_str());
            else if (d.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) RemoveTree(p);
            else SetFileAttributesW(p.c_str(), FILE_ATTRIBUTE_NORMAL), DeleteFileW(p.c_str());
        } while (FindNextFileW(h, &d));
        FindClose(h);
    }
    RemoveDirectoryW(dir.c_str());
}
typedef std::map<wstring, Bytes> Snapshot;
static Snapshot Snap(const wstring& root) {
    Snapshot s;
    Tree t;
    ListTree(root, L"", &t);
    for (const wstring& d : t.dirs) s[d + L"\\"] = {};
    for (const wstring& f : t.files) ReadWhole(Join(root, f), &s[f]);
    return s;
}
static Bytes Blob(const char* tag, size_t size, BYTE seed) {
    Bytes b(size);
    for (size_t i = 0; i < size; ++i) b[i] = static_cast<BYTE>(seed + i * 7 + (i >> 8));
    b[0] = 'M', b[1] = 'Z';
    memcpy(b.data() + 4000, kMarker, strlen(kMarker) + 1);
    if (tag) memcpy(b.data() + 9000, tag, strlen(tag) + 1);
    return b;
}
static Bytes FakeExe(bool right) {
    Bytes b(8192);
    IMAGE_DOS_HEADER dos = {};
    dos.e_magic = IMAGE_DOS_SIGNATURE, dos.e_lfanew = 0x100;
    IMAGE_NT_HEADERS64 nt = {};
    nt.Signature = IMAGE_NT_SIGNATURE, nt.OptionalHeader.Magic = IMAGE_NT_OPTIONAL_HDR64_MAGIC;
    nt.FileHeader.TimeDateStamp = ds2coop::kRealBuilds[0].stamp + (right ? 0 : 1);
    nt.OptionalHeader.SizeOfImage = ds2coop::kRealBuilds[0].image_size, nt.OptionalHeader.AddressOfEntryPoint = ds2coop::kRealBuilds[0].entry_rva;
    memcpy(b.data(), &dos, sizeof(dos)), memcpy(b.data() + 0x100, &nt, sizeof(nt));
    return b;
}
struct Pc {
    wstring root, steam, game, docs, saves, desktop;
    Env env;
    bool running = false;
    int waited = 0;
};
static int g_pcs = 0;
static void MakePc(Pc* pc, bool with_saves = true, const wchar_t* spelled = L"") {
    pc->root = Join(g_root, L"pc" + std::to_wstring(++g_pcs) + spelled);
    pc->steam = Join(pc->root, L"Program Files (x86)\\Steam");
    const wstring lib = Join(pc->root, L"Games Library");
    pc->game = Join(lib, wstring(L"steamapps\\common\\") + kGameFolder);
    pc->docs = Join(pc->root, L"Users\\someone\\Documents");
    pc->saves = Join(pc->docs, kGameFolder);
    pc->desktop = Join(pc->root, L"Users\\someone\\Desktop");
    auto doubled = [](const wstring& p) {
        string s;
        for (wchar_t c : p) {
            char utf8[8];
            const int n = WideCharToMultiByte(CP_UTF8, 0, &c, 1, utf8, sizeof(utf8), nullptr, nullptr);
            s += c == L'\\' ? string("\\\\") : string(utf8, static_cast<size_t>(n > 0 ? n : 0));
        }
        return s;
    };
    Put(Join(pc->steam, L"steamapps\\libraryfolders.vdf"), "\"libraryfolders\"\n{\n\t\"0\"\n\t{\n\t\t\"path\"\t\t\"" + doubled(pc->steam) + "\"\n\t\t\"apps\"\n\t\t{\n\t\t\t\"228980\"\t\t\"1\"\n\t\t}\n\t}\n" +
                                                               "\t\"1\"\n\t{\n\t\t\"path\"\t\t\"B:\\\\A Drive That Is Not There\"\n\t}\n\t\"2\"\n\t{\n\t\t\"path\"\t\t\"" + doubled(lib) + "\"\n\t}\n}\n");
    Put(Join(lib, wstring(L"steamapps\\appmanifest_") + kSteamApp + L".acf"), "\"AppState\"\n{\n\t\"appid\"\t\t\"3280350\"\n\t\"installdir\"\t\t\"DEATH STRANDING 2 - ON THE BEACH\"\n}\n");
    const Bytes exe = FakeExe(true);
    Put(Join(pc->game, kGameExe), exe.data(), exe.size());
    Put(Join(pc->game, L"some game file.bin"), "game data");
    MakeDirs(pc->desktop), MakeDirs(pc->docs);
    if (with_saves) {
        Put(Join(pc->saves, L"76561190000000000\\profile.dat"), string(300, 'p'));
        Put(Join(pc->saves, L"76561190000000000\\manualsave0\\checkpoint.dat"), string(300 * 1024, 's'));
        Put(Join(pc->saves, L"76561190000000000\\manualsave0\\empty.dat"), "");
        Put(Join(pc->saves, L"76561190000000000\\autosave1\\checkpoint.dat"), string(70000, 'a'));
        Put(Join(pc->saves, L"game_settings.cfg"), "settings");
    }
    pc->env.steam = {pc->steam};
    pc->env.documents = pc->docs, pc->env.user_documents = pc->docs, pc->env.desktop = pc->desktop;
    pc->env.addresses = {0xC0A80A14u};
    pc->env.computer = L"SOME-PC";
    pc->env.now = {2026, 12, 2, 22, 1, 30, 45, 0};
    pc->env.game_runs = [pc] { return pc->running; };
    pc->env.wait = [pc](DWORD) { ++pc->waited; };
}
static bool Says(const Outcome& o, const wchar_t* part) {
    if (o.title.find(part) != wstring::npos) return true;
    for (const wstring& l : o.lines)
        if (l.find(part) != wstring::npos) return true;
    return false;
}
static bool PlainWords(const Outcome& o) {
    if (Says(o, L"192.168") || Says(o, L"10.20") || o.title.empty() || o.lines.empty()) return false;
    for (const wstring& l : o.lines)
        if (l.empty()) return false;
    return true;
}
static void Show(const Outcome& o) {
    printf("      [%ls]", o.title.c_str());
    for (const wstring& l : o.lines) printf(" | %ls", l.c_str());
    printf("\n");
}
struct Running {
    HANDLE map = nullptr;
    explicit Running(const wstring& path) {
        HANDLE h = CreateFileW(path.c_str(), GENERIC_READ | GENERIC_EXECUTE, FILE_SHARE_READ | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING, 0, nullptr);
        if (h == INVALID_HANDLE_VALUE) return;
        map = CreateFileMappingW(h, nullptr, PAGE_READONLY | SEC_IMAGE, 0, 0, nullptr);
        CloseHandle(h);
    }
    ~Running() {
        if (map) CloseHandle(map);
    }
};

#include "release_checks.h"

int wmain(int argc, wchar_t** argv) {
    SetErrorMode(SEM_FAILCRITICALERRORS);
    if (argc == 4 && !wcscmp(argv[1], L"--payload")) {
        Bytes text, dll;
        Payload packed;
        if (!ReadWhole(argv[2], &text, 1u << 20) || !ReadWhole(argv[3], &dll, 128u << 20)) return printf("the files cannot be read\n"), 1;
        packed.dll = dll.data(), packed.dll_size = dll.size();
        if (!ReadPayloadText(string(reinterpret_cast<const char*>(text.data()), text.size()), &packed) || !PayloadFits(packed)) return printf("the payload does not fit\n"), 1;
        if (packed.release) return printf("payload fits, for everybody\n"), 0;
        const Env real = RealEnv();
        const Role role = RoleOf(real, packed);
        printf("payload fits, host %d, named %d, address changed %d\n", role.host, packed.name_hash && NameHash(packed.name_salt, real.computer) == packed.name_hash, role.address_changed);
        return 0;
    }
    if (argc == 4 && !wcscmp(argv[1], L"--getlog")) {
        Env e;
        e.desktop = argv[3];
        GetLocalTime(&e.now);
        const Outcome o = GetLog(e, argv[2]);
        Bytes text;
        int parts = 0;
        if (o.ok && ReadWhole(o.file, &text, 64u << 20)) {
            const string all(reinterpret_cast<const char*>(text.data()), text.size());
            for (size_t at = all.find("===== ds2coop"); at != string::npos; at = all.find("===== ds2coop", at + 1)) ++parts;
        }
        printf("log %d, parts %d\n", o.ok, parts);
        return o.ok ? 0 : 1;
    }
    wchar_t temp[MAX_PATH];
    GetTempPathW(MAX_PATH, temp);
    g_root = Join(temp, L"ds2coop-setup-test");
    CreateDirectoryW(g_root.c_str(), nullptr);
    g_root = Join(g_root, std::to_wstring(GetCurrentProcessId()));
    CreateDirectoryW(g_root.c_str(), nullptr);

    const Bytes now_dll = Blob("DS2COOP-BUILD:echo-test-32|Dec 21 2026 23:15:59|", 200 * 1024, 1);
    const Bytes old_dll = Blob("DS2COOP-BUILD:echo-test-31|Dec 20 2026 02:10:00|", 180 * 1024, 2);
    const Bytes oldest_dll = Blob(nullptr, 150 * 1024, 3);
    const Bytes newer_dll = Blob("DS2COOP-BUILD:echo-test-33|Jan  2 2027 08:00:00|", 210 * 1024, 4);
    Bytes foreign_dll(50 * 1024, 0x5A);
    Payload p;
    p.dll = now_dll.data(), p.dll_size = now_dll.size(), p.build = "echo-test-32", p.built = "Dec 21 2026 23:15:59";
    p.host[0] = 192, p.host[1] = 168, p.host[2] = 10, p.host[3] = 31;
    p.name_salt = 0x1234567890ABCDEFull, p.name_hash = NameHash(p.name_salt, L"The-Host-PC");

    Check(BuiltNumber("Dec  1 2026 00:00:00") && BuiltNumber("Dec  1 2026 00:00:00") < BuiltNumber("Dec 21 2026 23:15:59") && BuiltNumber("Dec 21 2026 23:15:59") < BuiltNumber("Jan  2 2027 08:00:00") &&
              !BuiltNumber("yesterday") && !BuiltNumber(""),
          "build times: later is larger, also over a new year; nonsense is 0");
    string tag_build, tag_built;
    Check(ReadTag(now_dll.data(), now_dll.size(), &tag_build, &tag_built) && tag_build == "echo-test-32" && tag_built == "Dec 21 2026 23:15:59" && !ReadTag(oldest_dll.data(), oldest_dll.size(), &tag_build, &tag_built),
          "tag: name and build time are read out of a mod file; an old build has none");
    {
        const Bytes odd = Blob("DS2COOP-BUILD:echo\x01test|Dec 21 2026 23:15:59|", 16384, 5);
        const Bytes endless = Blob("DS2COOP-BUILD:a-name-that-goes-on-and-on-and-on-and-on-and-on-and-on-and-on|Dec 21 2026 23:15:59|", 16384, 6);
        const Bytes cut = Blob("DS2COOP-BUILD:echo-test-32|Dec 21", 16384, 7);
        string b1 = "kept", b2 = "kept";
        Check(!ReadTag(odd.data(), odd.size(), &b1, &b2) && !ReadTag(endless.data(), endless.size(), &b1, &b2) && !ReadTag(cut.data(), cut.size(), &b1, &b2) && b1 == "kept" && b2 == "kept",
              "tag: bytes that are no plain text, a name that never ends or a tag cut short are no tag (nothing of them reaches the screen)");
    }
    {
        Payload q;
        const bool good = ReadPayloadText("build=echo-test-32\r\nbuilt=Dec 21 2026 23:15:59\r\nhost=192.168.10.31\r\nsalt=1234567890abcdef\r\nname=00000000000000ff\r\n", &q) && q.build == "echo-test-32" &&
                          q.host[0] == 192 && q.host[3] == 31 && q.name_salt == 0x1234567890ABCDEFull && q.name_hash == 0xFF;
        Payload bad;
        const bool no_host = !ReadPayloadText("build=a\nbuilt=Dec 21 2026 23:15:59\nhost=192.168.10\n", &bad), big = !ReadPayloadText("build=a\nbuilt=Dec 21 2026 23:15:59\nhost=192.168.10.300\n", &bad),
                   tail = !ReadPayloadText("build=a\nbuilt=Dec 21 2026 23:15:59\nhost=192.168.10.3x\n", &bad), no_time = !ReadPayloadText("build=a\nbuilt=soon\nhost=192.168.10.3\n", &bad);
        Payload fits = p, lies = p;
        lies.build = "echo-test-99";
        Check(good && no_host && big && tail && no_time && PayloadFits(fits) && !PayloadFits(lies), "payload: its few lines are read; a wrong address or time is refused; a file that carries another build than it says is not used");
    }
    Check(Why(ERROR_CLOUD_FILE_NETWORK_UNAVAILABLE).find(L"OneDrive") != wstring::npos && Why(ERROR_CLOUD_FILE_PROVIDER_NOT_RUNNING).find(L"OneDrive") != wstring::npos && Why(ERROR_CLOUD_FILE_REQUEST_TIMEOUT).find(L"online") != wstring::npos &&
              Why(4321) == L"Windows error 4321" && Why(ERROR_ACCESS_DENIED).find(L"security program") != wstring::npos,
          "problems: a save that OneDrive keeps online and cannot fetch is told in words; a number is shown only when Windows gave no known reason");
    Check(NameHash(1, L"my-pc") == NameHash(1, L"MY-PC") && NameHash(1, L"MY-PC") != NameHash(2, L"MY-PC") && NameHash(1, L"MY-PC") != NameHash(1, L"MY-PD"), "host PC: its name counts whatever the capitals, and only with the file's own salt");
    {
        const unsigned char abcd[4] = {192, 168, 10, 31};
        const string join = CoopText(false, abcd), host = CoopText(true, abcd);
        bool plain = true;
        for (char c : join + host) plain = plain && ((c >= 0x20 && c < 0x7F) || c == '\r' || c == '\n');
        Check(plain && join.find("\r\njoin 192.168.10.31\r\n") != string::npos && host.find("\r\nhost\r\n") != string::npos && host.find("192") == string::npos && join[0] == '#',
              "coop.txt: plain text, a note line and one line that says host, or join and the host's address");
    }

    Check(IsLink(FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT, IO_REPARSE_TAG_MOUNT_POINT) && IsLink(FILE_ATTRIBUTE_REPARSE_POINT, IO_REPARSE_TAG_SYMLINK) &&
              !IsLink(FILE_ATTRIBUTE_REPARSE_POINT | FILE_ATTRIBUTE_ARCHIVE, IO_REPARSE_TAG_CLOUD) && !IsLink(FILE_ATTRIBUTE_REPARSE_POINT | FILE_ATTRIBUTE_ARCHIVE, IO_REPARSE_TAG_CLOUD_6) &&
              !IsLink(FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT, IO_REPARSE_TAG_CLOUD_7) && !IsLink(FILE_ATTRIBUTE_REPARSE_POINT, IO_REPARSE_TAG_WOF) && !IsLink(FILE_ATTRIBUTE_REPARSE_POINT, IO_REPARSE_TAG_DEDUP) &&
              !IsLink(FILE_ATTRIBUTE_DIRECTORY, IO_REPARSE_TAG_MOUNT_POINT) && !IsLink(FILE_ATTRIBUTE_ARCHIVE, 0),
          "links: a junction and a symbolic link are links; what OneDrive keeps, a compressed file and a deduplicated one carry the same mark of Windows and are no links (they are copied like any file)");

    Pc a;
    MakePc(&a);
    wstring found;
    const bool through_library = FindGame(a.env, &found) && Lower(found) == Lower(a.game);
    Env no_steam = a.env;
    no_steam.steam.clear();
    wstring none;
    const bool without = !FindGame(no_steam, &none);
    Env gone_steam = a.env;
    gone_steam.steam = {Join(a.root, L"no such folder")};
    Check(through_library && without && !FindGame(gone_steam, &none), "game: found in a second Steam library, past a library on a drive that is not there; no Steam, no game");
    {
        Pc m;
        MakePc(&m);
        const wstring lib = Join(m.root, L"Games Library");
        const wstring moved = Join(lib, L"steamapps\\common\\DS2 somewhere else");
        MoveFileW(m.game.c_str(), moved.c_str());
        Put(Join(lib, wstring(L"steamapps\\appmanifest_") + kSteamApp + L".acf"), "\"AppState\"\n{\n\t\"installdir\"\t\t\"DS2 somewhere else\"\n}\n");
        wstring where;
        const bool by_manifest = FindGame(m.env, &where) && Lower(where) == Lower(moved);
        const Bytes stray = FakeExe(true);
        Put(Join(lib, L"elsewhere\\DS2.exe"), stray.data(), stray.size());
        Put(Join(lib, wstring(L"steamapps\\appmanifest_") + kSteamApp + L".acf"), "\"AppState\"\n{\n\t\"installdir\"\t\t\"..\\\\..\\\\elsewhere\"\n}\n");
        const bool leads_there = GameIn(Join(lib, L"steamapps\\common\\..\\..\\elsewhere"));
        Check(by_manifest && leads_there && !FindGame(m.env, &where), "game: the folder name comes from Steam's own note for the game, and only a plain folder name is taken from it");
    }

    Look look = Inspect(a.env, p, nullptr);
    Check(look.game && look.known && look.version == "1.10.89.0" && !look.running && look.mod.state == ModState::None && !look.logs && !look.role.host && look.role.same_network && !look.role.address_changed,
          "look: the game, its version, no mod yet; this PC is not the host and is on the host's network");
    {
        Env host = a.env;
        host.addresses = {0x0A000005u, 0xC0A80A1Fu};
        const Role by_address = RoleOf(host, p);
        Env renamed = a.env;
        renamed.computer = L"the-host-pc";
        const Role by_name = RoleOf(renamed, p);
        Env away = a.env;
        away.addresses = {0xC0A80214u};
        const Role other_net = RoleOf(away, p);
        Check(by_address.host && !by_address.address_changed && by_name.host && by_name.address_changed && !other_net.host && !other_net.same_network,
              "host PC: known by its address, or by its name when the address has changed (and that is said); a PC on another network is told so");
    }
    {
        const wstring elsewhere = Join(a.root, L"a folder the user chose");
        const Bytes exe = FakeExe(true);
        Put(Join(elsewhere, kGameExe), exe.data(), exe.size());
        const Look chosen = Inspect(no_steam, p, &elsewhere);
        const wstring wrong = Join(a.root, L"Users");
        Check(chosen.game && chosen.known && Lower(chosen.dir) == Lower(elsewhere) && !Inspect(no_steam, p, &wrong).game, "look: a folder the user chose counts when DS2.exe is in it, and only then");
    }

    const Snapshot saves_before = Snap(a.saves), game_before = Snap(a.game);
    vector<int> steps;
    Outcome o = Install(a.env, p, a.game, [&](int step, const wstring&) { if (steps.empty() || steps.back() != step) steps.push_back(step); });
    Bytes got;
    const unsigned char host_abcd[4] = {192, 168, 10, 31};
    const bool dll_in = ReadWhole(ModPath(a.game), &got) && got == now_dll;
    const bool coop_in = TextOf(CoopPath(a.game)) == CoopText(false, host_abcd);
    const wstring backup = Join(Join(a.docs, kBackupsDir), L"2026-12-22_013045");
    if (!(o.ok && o.title == L"INSTALLED")) Show(o);
    Check(o.ok && o.title == L"INSTALLED" && dll_in && coop_in && steps == vector<int>({0, 1, 2, 3}) && a.waited == 2, "install: the mod file and coop.txt are in, the steps are told in order, the file is looked at again twice a little later");
    Check(o.backup.ok && !o.backup.none && o.backup.files == 5 && Lower(o.backup.dir) == Lower(backup) && Snap(Join(backup, kGameFolder)) == saves_before && Snap(a.saves) == saves_before,
          "install: every save file was copied first, byte for byte, and the saves themselves are untouched");
    Check(PlainWords(o) && Says(o, L"joins the host") && Says(o, L"5 files") && !Exists(ModPath(a.game) + L".new") && !Exists(CoopPath(a.game) + L".new"), "install: said in plain sentences, no address in them, nothing left lying around");
    Check(TextOf(Join(backup, kCopyDone)).find("5 files") != string::npos && Snap(backup).size() == saves_before.size() + 2, "install: the copy of the saves holds a note that it is complete, and nothing else beside the saves");
    {
        Pc s;
        MakePc(&s);
        const wstring note = Join(Join(Join(s.docs, kBackupsDir), L"2026-12-22_013045"), kCopyDone);
        int copied = 0;
        bool early = false;
        s.env.copied = [&](const wstring&) { ++copied, early = early || Exists(note); };
        const Outcome yes = Install(s.env, p, s.game, nullptr);
        Check(yes.ok && copied == 5 && !early && IsFile(note), "saves: the note that a copy is complete is written last, after every file was compared (a copy cut off half-way has none)");
    }
    look = Inspect(a.env, p, nullptr);
    Check(look.mod.state == ModState::Same && look.mod.build == "echo-test-32" && look.coop_fits, "look: afterwards it is known as this very build, and its coop.txt as the one this PC needs");
    {
        auto stale = [&](const char* coop, bool host, const char* what) {
            Pc u;
            MakePc(&u);
            if (host) u.env.addresses = {0xC0A80A1Fu};
            Put(ModPath(u.game), now_dll.data(), now_dll.size());
            if (coop) Put(CoopPath(u.game), coop);
            const Look before = Inspect(u.env, p, nullptr);
            const Outcome done = Install(u.env, p, u.game, nullptr);
            const Look after = Inspect(u.env, p, nullptr);
            const bool fine = before.mod.state == ModState::Same && !before.coop_fits && done.ok && done.title == L"UPDATED" && TextOf(CoopPath(u.game)) == CoopText(host, host_abcd) && after.mod.state == ModState::Same && after.coop_fits;
            if (!fine) Show(done), printf("      (before: state %d, fits %d; after: fits %d)\n", static_cast<int>(before.mod.state), before.coop_fits, after.coop_fits);
            Check(fine, what);
        };
        stale("# an older note\r\njoin 192.168.10.99\r\n", false, "coop.txt: this very build is in, but its coop.txt names another address: that is seen, and installing sets it right (UPDATED)");
        stale(nullptr, false, "coop.txt: this very build is in and there is no coop.txt at all: seen, and set right");
        stale("# DS2 co-op test build. Written by the installer: the one line below says what this PC does.\r\njoin 192.168.10.31\r\n", true, "coop.txt: it says join, and this PC is the host: seen, and set right");
        string one_digit = CoopText(false, host_abcd);
        one_digit[one_digit.rfind('1')] = '2';
        stale(one_digit.c_str(), false, "coop.txt: as long as the right one, one digit of the address different: seen, and set right (UPDATED, not INSTALLED AGAIN)");
    }
    {
        Pc w;
        MakePc(&w);
        const wstring not_there = Join(w.root, L"no such folder");
        const wstring allowed = Why(ERROR_ACCESS_DENIED);
        Check(WhyMaking(ERROR_FILE_NOT_FOUND, w.game) == allowed && WhyMaking(ERROR_PATH_NOT_FOUND, w.game) == allowed && allowed.find(L"security program") != wstring::npos &&
                  WhyMaking(ERROR_PATH_NOT_FOUND, not_there) == Why(ERROR_PATH_NOT_FOUND) && WhyMaking(ERROR_DISK_FULL, w.game) == Why(ERROR_DISK_FULL) && WhyMaking(ERROR_SHARING_VIOLATION, w.game) == Why(ERROR_SHARING_VIOLATION),
              "reasons: \"not found\" for something this program is itself making, in a folder that is there, is told as what it is (Windows or a security program did not allow it); a folder that is really gone stays that");
        const wstring target = Join(w.game, L"held for a moment.bin");
        Put(target, "the old one");
        struct Hold {
            wstring path;
            HANDLE open = INVALID_HANDLE_VALUE, ready = nullptr;
            static DWORD WINAPI Run(void* p) {
                Hold* h = static_cast<Hold*>(p);
                h->open = CreateFileW(h->path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
                SetEvent(h->ready);
                Sleep(450);
                CloseHandle(h->open);
                return 0;
            }
        } hold;
        hold.path = target, hold.ready = CreateEventW(nullptr, TRUE, FALSE, nullptr);
        HANDLE thread = CreateThread(nullptr, 0, Hold::Run, &hold, 0, nullptr);
        WaitForSingleObject(hold.ready, 5000);
        const bool held = hold.open != INVALID_HANDLE_VALUE;
        const ULONGLONG t0 = GetTickCount64();
        const bool written = WriteWhole(target, reinterpret_cast<const BYTE*>("the new one"), 11);
        const DWORD why = GetLastError();
        const ULONGLONG took = GetTickCount64() - t0;
        WaitForSingleObject(thread, 5000), CloseHandle(thread), CloseHandle(hold.ready);
        if (!(held && written)) printf("      (held %d, written %d, error %lu, after %llu ms)\n", held, written, why, took);
        Check(held && written && TextOf(target) == "the new one" && !Exists(target + L".new"), "write: a file that another program holds for a moment (a scanner looking at it) is waited for, not given up at once");
        HANDLE for_good = CreateFileW(target.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
        const ULONGLONG t1 = GetTickCount64();
        const bool not_written = !WriteWhole(target, reinterpret_cast<const BYTE*>("never"), 5);
        const ULONGLONG gave_up = GetTickCount64() - t1;
        CloseHandle(for_good);
        Check(not_written && gave_up < 4000 && TextOf(target) == "the new one" && !Exists(target + L".new"), "write: one that is held for good is given up after a short while, the old file untouched and nothing left lying beside it");
        {
            struct Scan {
                static DWORD WINAPI Run(void* held) {
                    Sleep(450);
                    CloseHandle(static_cast<HANDLE>(held));
                    return 0;
                }
            };
            static HANDLE scanned = INVALID_HANDLE_VALUE, scanner = nullptr;
            g_written_beside = [](const wstring& fresh) {
                scanned = CreateFileW(fresh.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
                scanner = CreateThread(nullptr, 0, Scan::Run, scanned, 0, nullptr);
            };
            const bool written_then = WriteWhole(target, reinterpret_cast<const BYTE*>("a third one"), 11);
            const DWORD why_then = GetLastError();
            g_written_beside = nullptr;
            const bool was_held = scanned != INVALID_HANDLE_VALUE && scanner;
            if (scanner) WaitForSingleObject(scanner, 5000), CloseHandle(scanner);
            if (!(was_held && written_then)) printf("      (held %d, written %d, error %lu)\n", was_held, written_then, why_then);
            Check(was_held && written_then && TextOf(target) == "a third one" && !Exists(target + L".new"), "write: the new file itself, held by a scanner right after it was written, is waited for too");
        }
        auto taken = [&](bool update, const char* what) {
            Pc q;
            MakePc(&q);
            if (update) Put(ModPath(q.game), old_dll.data(), old_dll.size()), Put(CoopPath(q.game), "join 192.168.10.99\r\n"), Put(Join(q.game, L"ds2coop\\ds2coop.log"), "a log");
            const Snapshot game_was = Snap(q.game);
            g_written_beside = [](const wstring& fresh) {
                if (Lower(fresh).find(L"winhttp.dll.new") != wstring::npos) DeleteFileW(fresh.c_str());
            };
            const Outcome no = Install(q.env, p, q.game, nullptr);
            g_written_beside = nullptr;
            const bool fine = !no.ok && Says(no, L"The mod file could not be written into the game folder") && Says(no, L"a security program stopped it") && !Says(no, L"not there any more") &&
                              Says(no, L"put back as it was") && PlainWords(no) && Snap(q.game) == game_was;
            if (!fine) Show(no);
            Check(fine, what);
        };
        taken(false, "install: the new mod file is taken away before it can be put in its place: said as what it is (a security program), nothing is left in the game folder");
        taken(true, "update: the same over an older build: the old mod file, its settings and its log are all still there, byte for byte");
    }

    a.env.now.wSecond = 46;
    Put(Join(a.game, L"ds2coop\\ds2coop.log"), "the log of the last start\r\n");
    o = Install(a.env, p, a.game, nullptr);
    Check(o.ok && o.title == L"INSTALLED AGAIN" && IsDir(backup) && IsDir(Join(Join(a.docs, kBackupsDir), L"2026-12-22_013046")) && TextOf(Join(a.game, L"ds2coop\\ds2coop.log")) == "the log of the last start\r\n",
          "again: installed again; the first copy of the saves is kept and a second one is made; the log stays");
    o = Install(a.env, p, a.game, nullptr);
    Check(o.ok && IsDir(Join(Join(a.docs, kBackupsDir), L"2026-12-22_013046-2")), "again: two installs within one second do not share a folder for the copies");
    auto update_from = [&](const Bytes& installed, const char* coop, ModState want_state, const wchar_t* want_title, const char* what) {
        Pc u;
        MakePc(&u);
        u.env.addresses = {0xC0A80A1Fu};
        Put(ModPath(u.game), installed.data(), installed.size());
        SetFileAttributesW(ModPath(u.game).c_str(), FILE_ATTRIBUTE_READONLY);
        if (coop) Put(CoopPath(u.game), coop);
        Put(Join(u.game, L"ds2coop\\ds2coop.prev.log"), "an older log");
        const Look before = Inspect(u.env, p, nullptr);
        const Outcome done = Install(u.env, p, u.game, nullptr);
        Bytes in;
        const bool fine = before.mod.state == want_state && before.logs && done.ok && done.title == want_title && ReadWhole(ModPath(u.game), &in) && in == now_dll && TextOf(CoopPath(u.game)) == CoopText(true, host_abcd) &&
                          TextOf(Join(u.game, L"ds2coop\\ds2coop.prev.log")) == "an older log" && Says(done, L"host") && PlainWords(done) && Inspect(u.env, p, nullptr).mod.state == ModState::Same;
        if (!fine) Show(done);
        Check(fine, what);
    };
    update_from(old_dll, "join 192.168.10.99\r\n", ModState::Older, L"UPDATED", "update: over an older build (read-only file, another coop.txt): the new mod is in, coop.txt says what this PC is now, logs stay");
    update_from(oldest_dll, nullptr, ModState::Older, L"UPDATED", "update: over a build from before the tag (as on the host PC today)");
    update_from(newer_dll, "host\r\n", ModState::Newer, L"INSTALLED", "a newer build is installed: it is told apart, and this file's build can still be put in on purpose");

    auto refused = [&](const char* what, const wchar_t* says, const std::function<void(Pc&)>& prepare) {
        Pc r;
        MakePc(&r);
        prepare(r);
        const Snapshot game_was = Snap(r.game), docs_was = Snap(r.docs);
        const Outcome no = Install(r.env, p, r.game, nullptr);
        const bool fine = !no.ok && no.title == L"NOTHING WAS INSTALLED" && Says(no, says) && PlainWords(no) && Snap(r.game) == game_was && Snap(r.docs) == docs_was;
        if (!fine) Show(no);
        Check(fine, what);
    };
    refused("stop: another mod's winhttp.dll is never touched, and no copy of the saves is even started", L"another mod", [&](Pc& r) { Put(ModPath(r.game), foreign_dll.data(), foreign_dll.size()); });
    refused("stop: the game is running", L"is running", [&](Pc& r) { r.running = true; });
    refused("stop: another version of the game", L"another version", [&](Pc& r) { const Bytes exe = FakeExe(false); Put(Join(r.game, kGameExe), exe.data(), exe.size()); });
    refused("stop: the game folder is gone since the window opened", L"not there any more", [&](Pc& r) { DeleteFileW(Join(r.game, kGameExe).c_str()); });
    {
        Pc r;
        MakePc(&r);
        MakeDirs(Join(r.game, L"winhttp.dll"));
        const Outcome no = Install(r.env, p, r.game, nullptr);
        Check(!no.ok && IsDir(Join(r.game, L"winhttp.dll")) && !Exists(Join(r.docs, kBackupsDir)), "stop: a winhttp.dll that cannot be read is left alone");
    }

    {
        Pc s;
        MakePc(&s);
        const Snapshot game_was = Snap(s.game);
        HANDLE held = CreateFileW(Join(s.saves, L"76561190000000000\\autosave1\\checkpoint.dat").c_str(), GENERIC_READ | GENERIC_WRITE, 0, nullptr, OPEN_EXISTING, 0, nullptr);
        const Outcome no = Install(s.env, p, s.game, nullptr);
        CloseHandle(held);
        Tree left;
        ListTree(Join(s.docs, kBackupsDir), L"", &left);
        const bool fine = held != INVALID_HANDLE_VALUE && !no.ok && Says(no, L"could not be copied") && Says(no, L"in use by another program") && PlainWords(no) && Snap(s.game) == game_was && left.files.empty() && left.dirs.empty();
        if (!fine) Show(no);
        Check(fine, "saves: one save file is held by another program: nothing is installed, and the half copy is taken away again");
        const Outcome yes = Install(s.env, p, s.game, nullptr);
        Check(yes.ok && yes.backup.files == 5, "saves: ... and when it is free again the install goes through");
    }
    {
        Pc s;
        MakePc(&s);
        const Snapshot game_was = Snap(s.game), saves_were = Snap(s.saves);
        s.env.copied = [](const wstring& copy) {
            if (copy.find(L"autosave1") == wstring::npos) return;
            HANDLE h = CreateFileW(copy.c_str(), GENERIC_READ | GENERIC_WRITE, 0, nullptr, OPEN_EXISTING, 0, nullptr);
            DWORD n = 0;
            SetFilePointer(h, 40000, nullptr, FILE_BEGIN), WriteFile(h, "X", 1, &n, nullptr), CloseHandle(h);
        };
        const Outcome no = Install(s.env, p, s.game, nullptr);
        Tree left;
        ListTree(Join(s.docs, kBackupsDir), L"", &left);
        const bool fine = !no.ok && no.step == 1 && Says(no, L"not the same as the original") && PlainWords(no) && Snap(s.game) == game_was && Snap(s.saves) == saves_were && left.files.empty() && left.dirs.empty();
        if (!fine) Show(no);
        Check(fine, "saves: a copy that differs from its original by one byte: noticed, nothing is installed, the bad copy is taken away");
    }
    {
        Pc s;
        MakePc(&s);
        const Snapshot game_was = Snap(s.game);
        uint64_t asked_for = 0;
        s.env.free_space = [&](const wstring&) { return ++asked_for, 20ull << 20; };
        const Outcome no = Install(s.env, p, s.game, nullptr);
        Tree left;
        ListTree(Join(s.docs, kBackupsDir), L"", &left);
        const bool fine = asked_for && !no.ok && no.step == 1 && Says(no, L"not enough room on the disk") && Says(no, L"1 MB") && PlainWords(no) && Snap(s.game) == game_was && left.files.empty() && left.dirs.empty();
        if (!fine) Show(no);
        Check(fine, "saves: a disk without room for the copy: said before a single byte is copied, nothing is installed, nothing is left behind");
    }
    {
        Pc s;
        MakePc(&s, false);
        const Outcome yes = Install(s.env, p, s.game, nullptr);
        Check(yes.ok && yes.backup.none && Says(yes, L"No saves were found") && !Exists(Join(s.docs, kBackupsDir)), "saves: none on this PC: said in so many words, and no empty folder is made");
    }
    {
        Pc s;
        MakePc(&s);
        const wstring outside = Join(s.root, L"somewhere else");
        Put(Join(outside, L"not a save.txt"), "this must not be copied");
        const wstring link = Join(s.saves, L"a link");
        const wstring command = L"cmd /c mklink /J \"" + link + L"\" \"" + outside + L"\" >nul 2>nul";
        _wsystem(command.c_str());
        const Outcome yes = Install(s.env, p, s.game, nullptr);
        const bool linked = (GetFileAttributesW(link.c_str()) & FILE_ATTRIBUTE_REPARSE_POINT) != 0 && GetFileAttributesW(link.c_str()) != INVALID_FILE_ATTRIBUTES;
        const bool fine = linked && yes.ok && yes.backup.files == 5 && yes.backup.links == 1 && Says(yes, L"Links to other folders") && !Exists(Join(Join(yes.backup.dir, kGameFolder), L"a link"));
        if (!fine) Show(yes), printf("      (the link was made: %d)\n", linked);
        Check(fine, "saves: a link to another folder inside the saves is not followed and not copied, and that is said");
        const string note = TextOf(Join(yes.backup.dir, kCopyDone));
        if (note.find("complete") != string::npos || note.find("NOT in it") == string::npos) printf("      (the note: %s)\n", note.c_str());
        Check(linked && note.find("5 files") != string::npos && note.find("complete") == string::npos && note.find("NOT in it") != string::npos && note.find("1 link") != string::npos,
              "saves: ... and the note in that copy does not call it complete: it says what is not in it");
    }
    {
        Pc s;
        MakePc(&s, false);
        const wstring outside = Join(s.root, L"saves kept elsewhere");
        Put(Join(outside, L"profile.dat"), "a save that lies behind a link");
        MakeDirs(s.saves);
        const wstring link = Join(s.saves, L"76561190000000000");
        const wstring command = L"cmd /c mklink /J \"" + link + L"\" \"" + outside + L"\" >nul 2>nul";
        _wsystem(command.c_str());
        const bool linked = GetFileAttributesW(link.c_str()) != INVALID_FILE_ATTRIBUTES && (GetFileAttributesW(link.c_str()) & FILE_ATTRIBUTE_REPARSE_POINT) != 0;
        const Snapshot game_was = Snap(s.game);
        const Outcome no = Install(s.env, p, s.game, nullptr);
        Tree left;
        ListTree(Join(s.docs, kBackupsDir), L"", &left);
        const bool fine = linked && !no.ok && no.step == 1 && Says(no, L"could not be read completely") && PlainWords(no) && Snap(s.game) == game_was && left.files.empty() && left.dirs.empty();
        if (!fine) Show(no), printf("      (the link was made: %d)\n", linked);
        Check(fine, "saves: all of them lie behind a link, so not one file could be copied: that is never called a copy, and nothing is installed");
    }
    {
        Pc s;
        MakePc(&s);
        s.env.documents = Join(s.root, L"OneDrive\\Documents"), s.env.user_documents = s.docs;
        MakeDirs(s.env.documents);
        const Outcome yes = Install(s.env, p, s.game, nullptr);
        Check(yes.ok && yes.backup.files == 5 && Lower(yes.backup.dir).find(Lower(Join(s.env.documents, kBackupsDir))) == 0, "saves: found in the plain Documents folder too when Windows uses another one");
    }

    {
        Pc s;
        MakePc(&s, true, L" Pawe\x0142 \x017B\x00F3\x0142\x0107 \x30B2\x30FC\x30E0");
        s.env.addresses = {0xC0A80A1Fu};
        Put(Join(s.game, L"ds2coop\\ds2coop.log"), "a log\r\n");
        const Look seen = Inspect(s.env, p, nullptr);
        const Outcome yes = Install(s.env, p, s.game, nullptr);
        const Outcome log = GetLog(s.env, s.game);
        const Outcome gone = Remove(s.env, p, s.game);
        const bool fine = seen.game && seen.known && Lower(seen.dir) == Lower(s.game) && yes.ok && yes.backup.files == 5 && Snap(Join(yes.backup.dir, kGameFolder)) == Snap(s.saves) && log.ok && IsFile(log.file) && gone.ok &&
                          !Exists(ModPath(s.game));
        if (!fine) Show(yes), Show(log), Show(gone);
        Check(fine, "names: a PC whose folders have Polish and Japanese letters in their names: found, installed, saves copied, log fetched, removed");
    }

    auto half_way = [&](const char* what, const wchar_t* says, bool update, const std::function<void(Pc&)>& prepare) {
        Pc h;
        MakePc(&h);
        if (update) Put(ModPath(h.game), old_dll.data(), old_dll.size()), Put(CoopPath(h.game), "host\r\n"), Put(Join(h.game, L"ds2coop\\ds2coop.log"), "log");
        prepare(h);
        const Snapshot game_was = Snap(h.game);
        const Outcome no = Install(h.env, p, h.game, nullptr);
        const bool fine = !no.ok && no.title == L"NOTHING WAS INSTALLED" && Says(no, says) && Says(no, L"put back as it was") && PlainWords(no) && Snap(h.game) == game_was;
        if (!fine) Show(no);
        Check(fine, what);
    };
    half_way("half-way: a security program takes the new file a moment later (first install): told, and the game folder is as before", L"security program", false,
             [&](Pc& h) { h.env.after_write = [&h](int i) { if (i == 1) DeleteFileW(ModPath(h.game).c_str()); }; });
    half_way("half-way: the same during an update: the old build and its coop.txt are back", L"antivirus", true,
             [&](Pc& h) { h.env.after_write = [&h](int i) { if (i == 2) DeleteFileW(ModPath(h.game).c_str()); }; });
    half_way("half-way: the file is changed instead of taken (first install)", L"gone or changed", false,
             [&](Pc& h) { h.env.after_write = [&h](int i) { if (i == 1) Put(ModPath(h.game), "not the mod"); }; });
    half_way("half-way: the mod file cannot be written (first install): coop.txt and the folder are taken away again", L"could not be written", false, [&](Pc& h) { MakeDirs(ModPath(h.game) + L".new"); });
    half_way("half-way: the mod file cannot be written during an update", L"could not be written", true, [&](Pc& h) { MakeDirs(ModPath(h.game) + L".new"); });
    half_way("half-way: coop.txt cannot be written during an update", L"settings file could not be written", true, [&](Pc& h) { MakeDirs(CoopPath(h.game) + L".new"); });

    {
        const Snapshot docs_was = Snap(a.docs);
        a.running = true;
        const Outcome no = Remove(a.env, p, a.game);
        a.running = false;
        const bool refused_running = !no.ok && Says(no, L"is running") && IsFile(ModPath(a.game));
        SetFileAttributesW(ModPath(a.game).c_str(), FILE_ATTRIBUTE_READONLY);
        const Outcome yes = Remove(a.env, p, a.game);
        Snapshot game_now = Snap(a.game);
        const bool only_log_left = game_now.size() == game_before.size() + 2 && game_now.count(L"ds2coop\\") && game_now.count(L"ds2coop\\ds2coop.log");
        if (!(yes.ok && yes.title == L"REMOVED")) Show(yes);
        Check(refused_running && yes.ok && yes.title == L"REMOVED" && only_log_left && Snap(a.docs) == docs_was && Says(yes, L"logs stay") && Says(yes, L"not touched") && PlainWords(yes),
              "remove: not while the game runs; then the mod file and coop.txt are gone, the log stays and that is said, saves and their copies are untouched");
        const Outcome twice = Remove(a.env, p, a.game);
        Check(twice.ok && twice.title == L"IT WAS NOT INSTALLED" && Inspect(a.env, p, nullptr).mod.state == ModState::None, "remove: a second time says it was not installed");
        Pc f;
        MakePc(&f);
        Put(ModPath(f.game), foreign_dll.data(), foreign_dll.size());
        const Outcome other = Remove(f.env, p, f.game);
        Bytes still;
        Check(!other.ok && ReadWhole(ModPath(f.game), &still) && still == foreign_dll && Says(other, L"never touches other mods"), "remove: another mod's winhttp.dll is never taken out");
    }

    {
        Pc g;
        MakePc(&g);
        const Outcome nothing = GetLog(g.env, g.game);
        Put(Join(g.game, L"ds2coop\\ds2coop.log"), "NEWEST\r\n");
        Put(Join(g.game, L"ds2coop\\ds2coop.prev.log"), "BEFORE\r\n");
        Put(Join(g.game, L"ds2coop\\ds2coop.prev3.log"), "LONG AGO\r\n");
        HANDLE open = CreateFileW(Join(g.game, L"ds2coop\\ds2coop.log").c_str(), GENERIC_WRITE, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
        g.running = true;
        const Outcome one = GetLog(g.env, g.game);
        const Outcome two = GetLog(g.env, g.game);
        CloseHandle(open);
        const string text = TextOf(Join(g.desktop, L"Death Stranding 2 Multiplayer log 2026-12-22 0130.txt"));
        const size_t n = text.find("NEWEST"), b = text.find("BEFORE"), l = text.find("LONG AGO");
        const bool fine = !nothing.ok && nothing.title == L"THERE IS NO LOG YET" && one.ok && one.title == L"THE LOG IS ON YOUR DESKTOP" && Says(one, L"Death Stranding 2 Multiplayer log 2026-12-22 0130.txt") && n != string::npos && b != string::npos &&
                          l != string::npos && n < b && b < l && two.ok && IsFile(Join(g.desktop, L"Death Stranding 2 Multiplayer log 2026-12-22 0130 (2).txt")) && PlainWords(one) && PlainWords(nothing);
        if (!fine) Show(nothing), Show(one), Show(two);
        Check(fine, "log: none yet is said; then one text file on the Desktop with the newest log first, also while the game runs; a second one gets its own name");
        auto count = [](const Bytes& in, const char* what) {
            int n = 0;
            for (size_t at = FindBytes(in.data(), in.size(), what); at != static_cast<size_t>(-1); at = FindBytes(in.data(), in.size(), what, at + 1)) ++n;
            return n;
        };
        const string status = "2026-12-22 01:41:08.798  fps 60.0 worst 20.0 ms | his walls 3 OFF AFTER A FAULT | and so on, as the mod writes it every five seconds for as long as the game is open\r\n";
        const string first_line = "2026-12-22 01:41:03.792  ds2coop phase1-0.1.0 loaded (DS2COOP-PROXY-MARKER-1). pid 1\r\n", second_line = "2026-12-22 01:41:03.792  THE START\r\n",
                     fault_line = "2026-12-22 02:11:08.798  FAULT C0000005 at DS2.exe+1234 in: somewhere. Test switched off; saving stays blocked.\r\n", last_line = "2026-12-22 03:41:08.798  THE END\r\n";
        auto session = [&](size_t size, size_t fault_at) {
            string s = first_line + second_line;
            s.reserve(size + 4096);
            while (s.size() < fault_at) s += status;
            s += fault_line;
            while (s.size() < size) s += status;
            return s + last_line;
        };
        Put(Join(g.game, L"ds2coop\\ds2coop.log"), session(11u << 20, 4u << 20));
        Put(Join(g.game, L"ds2coop\\ds2coop.prev.log"), string(3u << 20, 'y'));
        g.env.now.wMinute = 31;
        const Outcome big = GetLog(g.env, g.game);
        Bytes file;
        ReadWhole(big.file, &file);
        bool whole_lines = !file.empty();
        string between;
        for (size_t at = 0, part = 0; at < file.size();) {
            size_t end = at;
            while (end < file.size() && file[end] != '\n') ++end;
            const string line(reinterpret_cast<const char*>(file.data()) + at, (end < file.size() ? end + 1 : end) - at);
            const bool heading = !line.compare(0, 5, "=====") && line.size() > 12 && !line.compare(line.size() - 7, 7, "=====\r\n");
            whole_lines = whole_lines && (heading || line == "\r\n" || line == status || line == first_line || line == second_line || line == fault_line || line == last_line);
            if (heading && line.find("left out here") != string::npos) part = 1;
            else if (heading && line.find("the log goes on here") != string::npos) part = 2;
            else if (part == 1) between += line;
            at = end + 1;
        }
        const size_t start = FindBytes(file.data(), file.size(), "THE START"), fault = FindBytes(file.data(), file.size(), "  FAULT C0000005 at DS2.exe+1234"), left_out = FindBytes(file.data(), file.size(), "left out"),
                     the_end = FindBytes(file.data(), file.size(), "THE END"), absent = static_cast<size_t>(-1);
        const bool long_fine = big.ok && file.size() <= (8u << 20) + 600 && file.size() > (7u << 20) && start != absent && left_out != absent && fault != absent && the_end != absent && start < left_out && left_out < fault && fault < the_end &&
                               count(file, "  FAULT ") == 1 && whole_lines && between == fault_line && count(file, "yyyy") == 0;
        if (!long_fine) printf("      (ok %d, %zu bytes, start %d, left out %d, fault lines %d, end %d, whole lines %d)\n", big.ok, file.size(), start != absent, left_out != absent, count(file, "  FAULT "), the_end != absent, whole_lines);
        Check(long_fine, "log: of a long session the start, the FAULT lines from the middle (and nothing else of it) and the end are kept, in whole lines; the file still goes through a chat program, and older logs are left out then");
        Put(Join(g.game, L"ds2coop\\ds2coop.log"), session(70u << 20, 30u << 20));
        g.env.now.wMinute = 32;
        const Outcome huge = GetLog(g.env, g.game);
        ReadWhole(huge.file, &file);
        Check(huge.ok && file.size() <= (8u << 20) + 600 && count(file, "THE START") == 1 && count(file, "  FAULT ") == 1 && count(file, "THE END") == 1 && count(file, "ds2coop.log (the newest)") == 1,
              "log: the log of a game that was left open all day (70 MB) is read in the same way, not skipped");
        {
            Put(Join(g.game, L"ds2coop\\ds2coop.log"), "NEWEST\r\n");
            Put(Join(g.game, L"ds2coop\\ds2coop.prev.log"), "BEFORE\r\n");
            HANDLE locked = CreateFileW(Join(g.game, L"ds2coop\\ds2coop.log").c_str(), GENERIC_READ, 0, nullptr, OPEN_EXISTING, 0, nullptr);
            g.env.now.wMinute = 33;
            const Outcome rest = GetLog(g.env, g.game);
            CloseHandle(locked);
            ReadWhole(rest.file, &file);
            Check(locked != INVALID_HANDLE_VALUE && rest.ok && count(file, "BEFORE") == 1 && count(file, "(the newest)") == 0 && count(file, "ds2coop.prev.log (an earlier start of the game)") == 1,
                  "log: when the newest log cannot be read right now, the one before it is not called the newest");
        }
        Env no_desktop = g.env;
        no_desktop.desktop = Join(g.root, L"no desktop here");
        const Outcome nowhere = GetLog(no_desktop, g.game);
        Check(!nowhere.ok && Says(nowhere, L"The Desktop folder was not found") && !Exists(no_desktop.desktop), "log: no Desktop folder: said, nothing is written elsewhere");
    }

    {
        auto says = [](const View& v, const wchar_t* part) {
            bool found = v.headline.find(part) != wstring::npos || v.notice.find(part) != wstring::npos;
            for (const wstring& l : v.lines) found = found || l.find(part) != wstring::npos;
            for (const wstring& l : v.todo) found = found || l.find(part) != wstring::npos;
            return found;
        };
        auto buttons = [](const View& v) {
            wstring all;
            for (const ButtonSpec& b : v.buttons) all += L"[" + b.label + L"]";
            return all;
        };
        const wchar_t* const no_saving = L"TEST BUILD: the game only saves when you press Disconnect in a multiplayer game.";
        State s;
        s.mode = Mode::Main, s.look.game = s.look.known = true, s.look.version = "1.10.89.0";
        const View ready = BuildView(s, p);
        s.look.logs = true;
        const View ready_logs = BuildView(s, p);
        Check(ready.headline == L"READY TO INSTALL" && ready.notice.find(no_saving) == 0 && ready.notice.find(L"press REMOVE") != wstring::npos && buttons(ready) == L"[INSTALL]" && buttons(ready_logs) == L"[INSTALL][GET LOG]" &&
                  ready_logs.buttons[1].cmd == kGetLog,
              "window: before the first click it already says that the test build does not save; logs left from before (after REMOVE) can still be fetched");
        auto has_remove = [&](const View& v) { return buttons(v).find(L"[REMOVE]") != wstring::npos; };
        auto open_again = [](const View& v) { return v.notice.find(L"open this file again") != wstring::npos; };
        s.look.mod.state = ModState::Older, s.look.mod.build = "echo-test-31";
        const View update = BuildView(s, p);
        Check(update.headline == L"UPDATE READY" && update.notice.find(no_saving) == 0 && buttons(update) == L"[UPDATE][GET LOG][REMOVE]" && update.buttons[0].cmd == kInstall, "window: UPDATE READY says the same before the click");
        s.look.mod.state = ModState::Same, s.look.mod.build = "echo-test-32", s.look.coop_fits = true;
        const View same = BuildView(s, p);
        Check(same.headline == L"ALREADY INSTALLED" && same.notice.find(no_saving) == 0 && same.notice.find(L"press REMOVE") != wstring::npos && buttons(same) == L"[GET LOG][INSTALL AGAIN][REMOVE]" && same.lit == 5,
              "window: ALREADY INSTALLED says that the game does not save and that REMOVE ends it (the screen somebody sees who opens the file again later)");
        s.look.coop_fits = false;
        const View stale = BuildView(s, p);
        Check(stale.headline == L"UPDATE READY" && stale.buttons.size() == 3 && stale.buttons[0].label == L"UPDATE" && stale.buttons[0].cmd == kInstall && says(stale, L"settings for this PC") && stale.lit == 1 && stale.tone != Tone::Good &&
                  stale.notice.find(no_saving) == 0,
              "window: this build with a coop.txt that does not fit is not called installed: the main button sets it right, and the strand is not lit to the end");
        State job = s;
        job.mode = Mode::Working, job.job = Job::Install, job.updating = UpdateWaits(s.look);
        Check(BuildView(job, p).headline == L"UPDATING", "window: ... and what the UPDATE button starts is called UPDATING");
        s.look.coop_fits = true, s.look.mod.state = ModState::Newer, s.look.mod.build = "echo-test-34";
        const View newer = BuildView(s, p);
        Check(newer.headline == L"A NEWER BUILD IS INSTALLED" && newer.notice.empty() && buttons(newer) == L"[GET LOG][INSTALL THIS OLDER BUILD][REMOVE]", "window: of a newer build nothing is claimed (it may save)");
        s.look.mod.state = ModState::None, s.look.logs = false, s.look.role.host = s.look.role.address_changed = true;
        const View moved = BuildView(s, p);
        s.look.role = Role(), s.look.role.same_network = false;
        const View away = BuildView(s, p);
        Check(says(moved, L"address has changed since this file was made") && moved.notice.find(no_saving) == 0 && says(away, L"does not seem to be on the host PC") && away.notice.find(no_saving) == 0,
              "window: a note about the home network is still said, next to the note that the game does not save");
        s.look.role = Role(), s.look.logs = true, s.look.mod.state = ModState::Foreign;
        const View foreign = BuildView(s, p);
        s.look.mod.state = ModState::Unreadable;
        const View unreadable = BuildView(s, p);
        s.look.mod.state = ModState::None, s.look.known = false;
        const View other_version = BuildView(s, p);
        s.look.known = true, s.look.running = true;
        const View runs = BuildView(s, p);
        Check(buttons(foreign) == L"[CLOSE][GET LOG]" && buttons(unreadable) == L"[TRY AGAIN][CLOSE][GET LOG]" && buttons(other_version) == L"[CLOSE][GET LOG]" && buttons(runs) == L"[GET LOG]",
              "window: wherever logs lie in the game folder they can be fetched, also when the mod itself is not installed (any more)");
        bool no_address = true;
        for (const View* v : {&ready, &ready_logs, &update, &same, &stale, &newer, &moved, &away, &foreign, &unreadable, &other_version, &runs})
            no_address = no_address && !says(*v, L"192.168") && !says(*v, L"10.31");
        Check(no_address, "window: none of these screens holds an address");
        bool wording = open_again(ready) && open_again(ready_logs) && !open_again(update) && !open_again(same) && !open_again(stale);
        for (const View* v : {&ready, &ready_logs, &update, &same, &stale, &newer, &moved, &away, &foreign, &unreadable, &other_version, &runs})
            wording = wording && (v->notice.find(L"press REMOVE") == wstring::npos || open_again(*v) || has_remove(*v));
        State installed = s;
        installed.mode = Mode::Result, installed.job = Job::Install, installed.outcome.ok = true, installed.outcome.title = L"INSTALLED";
        const View done_view = BuildView(installed, p);
        Check(wording && open_again(done_view) && !has_remove(done_view) && done_view.notice.find(no_saving) == 0,
              "window: \"press REMOVE\" alone is only said on a screen that has the REMOVE button; the others say to open this file again first");
    }

    {
        wchar_t own[MAX_PATH];
        GetModuleFileNameW(nullptr, own, MAX_PATH);
        Bytes program;
        ReadWhole(own, &program, 64u << 20);
        Bytes older_program = program;
        for (char c : string("an earlier build of it")) older_program.push_back(static_cast<BYTE>(c));
        const Bytes foreign_program(30000, 0x51);
        int folders = 0;
        auto folder = [&](const wchar_t* what) {
            const wstring f = Join(g_root, L"three" + std::to_wstring(++folders) + what);
            MakeDirs(f);
            return f;
        };
        auto put = [](const wstring& path, const Bytes& b) { Put(path, b.data(), b.size()); };
        auto holds = [](const wstring& path, const Bytes& b) {
            Bytes have;
            return ReadWhole(path, &have, 64u << 20) && have == b;
        };
        auto names = [](const wstring& f) {
            wstring all;
            for (const auto& entry : Snap(f)) all += entry.first + L"|";
            return all;
        };
        auto with_self = [&](Pc* pc, const wstring& f, const wchar_t* name) {
            MakePc(pc);
            pc->env.self = Join(f, name), pc->env.temp = Join(pc->root, L"Temp");
            MakeDirs(pc->env.temp);
        };
        auto installed = [&](const Pc& pc, const Bytes& dll) {
            const unsigned char abcd[4] = {192, 168, 10, 31};
            Put(ModPath(pc.game), dll.data(), dll.size());
            Put(CoopPath(pc.game), CoopText(false, abcd));
        };
        const wchar_t* const now_uninstall = L"This file is now uninstall.exe, and get-log.exe is beside it.";
        const wchar_t* const setup_again = L"This file is setup.exe again.";
        const wchar_t* const setup_again_log = L"This file is setup.exe again, and get-log.exe was taken away.";

        Check(PartOf(L"C:\\x\\setup.exe") == Part::Setup && PartOf(L"C:\\x\\Uninstall.EXE") == Part::Uninstall && PartOf(L"C:\\x\\uninstall (2).exe") == Part::Uninstall && PartOf(L"C:\\x\\GET-LOG.exe") == Part::GetLog &&
                  PartOf(L"C:\\x\\get-log - Copy.exe") == Part::GetLog && PartOf(L"C:\\x\\setup (1).exe") == Part::Setup && PartOf(L"C:\\x\\DS2-Coop-Setup.exe") == Part::Setup && PartOf(L"C:\\uninstall\\my mod.exe") == Part::Setup &&
                  PartOf(L"C:\\get-log\\setup.exe") == Part::Setup && PartOf(L"uninstall.exe") == Part::Uninstall && PartOf(L"") == Part::Setup,
              "three names: what the program is goes by its own file's name, whatever the capitals; a copy's name (\"uninstall (2)\") still counts; any other name is setup, and a folder's name decides nothing");
        {
            const wstring f = folder(L" whose");
            put(Join(f, L"ours.exe"), program), put(Join(f, L"older.exe"), older_program), put(Join(f, L"other.exe"), foreign_program), put(Join(f, L"mod.dll"), now_dll);
            MakeDirs(Join(f, L"a folder.exe"));
            Check(program.size() > 100000 && OurProgram(Join(f, L"ours.exe")) && OurProgram(Join(f, L"older.exe")) && !OurProgram(Join(f, L"other.exe")) && !OurProgram(Join(f, L"mod.dll")) && !OurProgram(Join(f, L"a folder.exe")) &&
                      !OurProgram(Join(f, L"nothing.exe")),
                  "three names: a file counts as this mod's program only by the program's own mark (this build and an earlier one carry it; another program's file, the mod file itself, a folder and nothing do not)");
        }
        Check(Inside(L"C:\\Temp", L"C:\\Temp\\Temp1_x.zip\\setup.exe") && Inside(L"C:\\Temp\\", L"c:\\temp\\setup.exe") && !Inside(L"C:\\Temp", L"C:\\Temp files\\setup.exe") && !Inside(L"C:\\Temp", L"C:\\Temp") &&
                  !Inside(L"", L"C:\\x\\setup.exe") && !Inside(L"C:\\Temp", L""),
              "three names: \"inside the temp folder\" goes by whole folder names, whatever the capitals (a folder whose name only begins the same is not inside; no temp folder known: nothing is inside)");
        {
            const wstring f = folder(L" windows"), first = Join(f, L"first.exe"), second = Join(f, L"second.exe"), third = Join(f, L"third.exe"), other = Join(f, L"other.exe");
            put(first, program), put(other, foreign_program);
            Running held(first);
            const bool copied = CopyFileW(first.c_str(), third.c_str(), TRUE) != 0 && holds(third, program);
            const bool renamed = MoveFileExW(first.c_str(), second.c_str(), 0) != 0 && IsFile(second) && !Exists(first);
            const bool not_deleted = !DeleteFileW(second.c_str()) && GetLastError() == ERROR_ACCESS_DENIED && IsFile(second);
            const bool not_replaced = !MoveFileExW(other.c_str(), second.c_str(), MOVEFILE_REPLACE_EXISTING) && IsFile(other) && holds(second, program);
            Check(held.map && copied && renamed && not_deleted && not_replaced,
                  "Windows: a file it holds as a running program can be copied and renamed, but not deleted and not replaced (the checks below hold their program files in this way)");
        }
        {
            Pc t;
            const wstring f = folder(L" fresh");
            with_self(&t, f, L"setup.exe");
            put(t.env.self, program);
            Running runs(t.env.self);
            const Outcome in = Install(t.env, p, t.game, nullptr);
            const bool turned = in.ok && names(f) == L"get-log.exe|uninstall.exe|" && holds(Join(f, L"uninstall.exe"), program) && holds(Join(f, L"get-log.exe"), program) && Lower(in.self) == Lower(Join(f, L"uninstall.exe"));
            if (!turned) Show(in), printf("      (in the folder: %ls)\n", names(f).c_str());
            Check(runs.map && turned && Says(in, now_uninstall) && PlainWords(in),
                  "three names: after a finished install the running setup.exe is uninstall.exe, and get-log.exe stands beside it as a copy of it, byte for byte; the last screen says so");
            if (!in.self.empty()) t.env.self = in.self;
            const Look there = Inspect(t.env, p, nullptr);
            Check(PartOf(t.env.self) == Part::Uninstall && there.un_beside && there.log_beside && there.mod.state == ModState::Same && there.coop_fits, "three names: opened again it knows itself as the uninstaller, and that get-log.exe stands beside it");
            Put(Join(t.game, L"ds2coop\\ds2coop.log"), "a log\r\n");
            const Snapshot docs_was = Snap(t.docs);
            const Outcome out = Remove(t.env, p, t.game);
            const bool back = out.ok && out.title == L"REMOVED" && names(f) == L"setup.exe|" && holds(Join(f, L"setup.exe"), program) && Lower(out.self) == Lower(Join(f, L"setup.exe"));
            if (!back) Show(out), printf("      (in the folder: %ls)\n", names(f).c_str());
            Check(back && Says(out, setup_again_log) && Says(out, L"logs stay") && Snap(t.docs) == docs_was && PlainWords(out),
                  "three names: after a finished removal the running uninstall.exe is setup.exe again and get-log.exe is taken away; the logs, the saves and their copies stay");
            if (!out.self.empty()) t.env.self = out.self;
            State after;
            after.mode = Mode::Main, after.look = Inspect(t.env, p, nullptr), after.part = PartOf(t.env.self);
            const View again = BuildView(after, p);
            Check(after.part == Part::Setup && !after.look.un_beside && !after.look.log_beside && after.look.logs && again.headline == L"READY TO INSTALL" && again.buttons.size() == 2 && again.buttons[0].cmd == kInstall &&
                      again.buttons[1].cmd == kGetLog,
                  "three names: ... and setup.exe, alone again, still fetches the logs that stayed (GET LOG stands next to INSTALL, as decided on 2026-12-22)");
        }
        {
            Pc z;
            MakePc(&z);
            z.env.temp = Join(z.root, L"Temp");
            const wstring f = Join(z.env.temp, L"Temp1_DS2-Coop-Setup.zip");
            z.env.self = Join(f, L"setup.exe");
            put(z.env.self, program);
            Running runs(z.env.self);
            const auto says = [&](const wstring& in_temp, const wstring& self) { Env e = z.env; e.temp = in_temp, e.self = self; return OutOfZip(e); };
            const auto kind = [&](const wchar_t* k) { return wstring(L"Run setup.exe outside of the ") + k + L" folder.\n\nDrag it out first, for example to your Desktop, and open it there."; };
            const wstring tmp = z.env.temp;
            const struct { const wchar_t *folder, *kind; } from[] = {
                {L"Temp1_DS2-Coop-Setup.zip", L".zip"}, {L"3f2a_DS2-Coop-Setup.zip.7c1", L".zip"}, {L"Temp1_DS2-COOP-SETUP.RAR", L".rar"}, {L"3f2a_DS2-Coop-Setup.rar.7c1", L".rar"}, {L"3f2a_DS2-Coop-Setup.7z.7c1", L".7z"},
                {L"3f2a_DS2-Coop-Setup.tar.gz.7c1", L".tar"}, {L"7zO4F1", L"compressed"}, {L"Rar$EXa1234.5678", L"compressed"}, {L"my.zipper", L"compressed"}, {L"Temp1_DS2-Coop-Setup.zip\\inner", L".zip"}};
            int right = 0;
            for (const auto& one : from) right += says(tmp, Join(Join(tmp, one.folder), L"setup.exe")) == kind(one.kind);
            Check(right == 10 && says(tmp + L"\\", Join(tmp, L"Temp1_a.rar\\setup.exe")) == kind(L".rar"), "zip: opened inside a .zip, .rar, .7z or .tar it says so by that name; out of 7-Zip or WinRAR, which do not tell the kind, \"compressed\"");
            Check(says(tmp, Join(z.root, L"Desktop\\setup.exe")).empty() && says(tmp, Join(z.root, L"a.zip\\setup.exe")).empty() && says(tmp, Join(tmp, L"Temp1_a.zip\\get-log.exe")).empty() && says(L"", Join(tmp, L"Temp1_a.zip\\setup.exe")).empty(),
                  "zip: anywhere else, and for the other two programs, it says nothing of the kind");
            const Outcome in = Install(z.env, p, z.game, nullptr);
            State opened;
            opened.mode = Mode::Main, opened.look = Inspect(z.env, p, nullptr), opened.part = PartOf(z.env.self);
            const View again = BuildView(opened, p);
            State done = opened;
            done.mode = Mode::Result, done.job = Job::Install, done.outcome = in;
            Check(in.ok && in.title == L"INSTALLED" && names(f) == L"setup.exe|" && in.self.empty() && !Says(in, L"uninstall.exe") && BuildView(done, p).notice == kNoSaving && again.headline == L"ALREADY INSTALLED" &&
                      again.buttons.size() == 3 && again.buttons[0].cmd == kGetLog && again.buttons[2].cmd == kRemove && again.notice == kNoSavingHere,
                  "three names: in the temp folder nothing is renamed and no copy is made; the file stays the one that does everything, and says \"open this file again and press REMOVE\", which is then true");
        }
        {
            Pc x;
            const wstring f = folder(L" failed");
            with_self(&x, f, L"setup.exe");
            put(x.env.self, program);
            Put(ModPath(x.game), foreign_dll.data(), foreign_dll.size());
            const Outcome no = Install(x.env, p, x.game, nullptr);
            Check(!no.ok && names(f) == L"setup.exe|" && no.self.empty() && !Says(no, L"uninstall.exe"), "three names: an install that did not finish changes no file name");
        }
        for (int way = 0; way < 4; ++way) {
            Pc x;
            const wstring f = folder(L" in the way");
            with_self(&x, f, L"setup.exe");
            put(x.env.self, program);
            if (way == 0) put(Join(f, L"uninstall.exe"), foreign_program);
            if (way == 1) put(Join(f, L"get-log.exe"), foreign_program);
            if (way == 2) MakeDirs(Join(f, L"get-log.exe"));
            if (way == 3) put(Join(f, L"get-log.exe.new"), foreign_program);
            const Snapshot was = Snap(f);
            Running runs(x.env.self);
            const Outcome in = Install(x.env, p, x.game, nullptr);
            const Look look_now = Inspect(x.env, p, nullptr);
            Check(in.ok && Snap(f) == was && in.self.empty() && !Says(in, L"uninstall.exe") && !look_now.un_beside && !look_now.log_beside,
                  way == 0 ? "three names: another program's uninstall.exe in the folder is never replaced: nothing is renamed or copied, the folder is exactly as it was"
                           : way == 1 ? "three names: another program's get-log.exe in the folder: the same"
                           : way == 2 ? "three names: a folder of that name: the same" : "three names: another program's file under the name the copy is made under first: the same");
        }
        {
            Pc u;
            const wstring f = folder(L" update");
            with_self(&u, f, L"setup.exe");
            put(u.env.self, program), put(Join(f, L"uninstall.exe"), older_program), put(Join(f, L"get-log.exe"), older_program);
            SetFileAttributesW(Join(f, L"uninstall.exe").c_str(), FILE_ATTRIBUTE_READONLY), SetFileAttributesW(Join(f, L"get-log.exe").c_str(), FILE_ATTRIBUTE_READONLY);
            installed(u, old_dll);
            const Look before = Inspect(u.env, p, nullptr);
            Running runs(u.env.self);
            const Outcome up = Install(u.env, p, u.game, nullptr);
            if (!up.ok) Show(up);
            Check(before.un_beside && before.log_beside && before.mod.state == ModState::Older && up.ok && up.title == L"UPDATED" && names(f) == L"get-log.exe|uninstall.exe|" && holds(Join(f, L"uninstall.exe"), program) &&
                      holds(Join(f, L"get-log.exe"), program) && Says(up, now_uninstall),
                  "three names: an update next to the older uninstall.exe and get-log.exe replaces the two (they are this mod's own): the folder holds the new uninstall.exe and get-log.exe");
        }
        {
            Pc u;
            const wstring f = folder(L" log open");
            with_self(&u, f, L"setup.exe");
            put(u.env.self, program), put(Join(f, L"get-log.exe"), older_program);
            Running open_log(Join(f, L"get-log.exe")), runs(u.env.self);
            const Outcome in = Install(u.env, p, u.game, nullptr);
            Check(open_log.map && in.ok && names(f) == L"get-log.exe|uninstall.exe|" && holds(Join(f, L"get-log.exe"), older_program) && holds(Join(f, L"uninstall.exe"), program) && Says(in, now_uninstall),
                  "three names: a get-log.exe of this mod that is open right now is left as it is; setup.exe still becomes uninstall.exe, and nothing is left lying around");
        }
        {
            Pc u;
            const wstring f = folder(L" name taken");
            with_self(&u, f, L"setup.exe");
            put(u.env.self, program), put(Join(f, L"uninstall.exe"), older_program);
            Running other(Join(f, L"uninstall.exe")), runs(u.env.self);
            const Snapshot was = Snap(f);
            const Outcome in = Install(u.env, p, u.game, nullptr);
            Check(other.map && in.ok && Snap(f) == was && in.self.empty() && !Says(in, L"uninstall.exe"),
                  "three names: when the file cannot take its new name after the copy was made, the copy is taken away again: all or nothing, the folder is exactly as it was");
        }
        {
            Pc b;
            const wstring f = folder(L" setup there");
            with_self(&b, f, L"uninstall.exe");
            put(b.env.self, program), put(Join(f, L"get-log.exe"), program), put(Join(f, L"setup.exe"), older_program);
            installed(b, now_dll);
            Running runs(b.env.self);
            const Snapshot was = Snap(f);
            const Outcome out = Remove(b.env, p, b.game);
            Check(out.ok && out.title == L"REMOVED" && Snap(f) == was && out.self.empty() && !Says(out, L"setup.exe"), "three names: going back never replaces a setup.exe that is there: uninstall.exe keeps its name, and nothing is taken away");
        }
        {
            Pc b, c;
            const wstring f = folder(L" other log"), f2 = folder(L" log open");
            with_self(&b, f, L"uninstall.exe"), with_self(&c, f2, L"Uninstall (2).exe");
            put(b.env.self, program), put(Join(f, L"get-log.exe"), foreign_program), put(c.env.self, program), put(Join(f2, L"get-log.exe"), program);
            installed(b, now_dll), installed(c, old_dll);
            Running runs(b.env.self), runs2(c.env.self), open_log(Join(f2, L"get-log.exe"));
            const Outcome out = Remove(b.env, p, b.game), out2 = Remove(c.env, p, c.game);
            Check(out.ok && names(f) == L"get-log.exe|setup.exe|" && holds(Join(f, L"get-log.exe"), foreign_program) && holds(Join(f, L"setup.exe"), program) && Says(out, setup_again) && !Says(out, L"taken away") && out2.ok &&
                      names(f2) == L"get-log.exe|setup.exe|" && holds(Join(f2, L"setup.exe"), program) && Says(out2, setup_again) && !Says(out2, L"taken away"),
                  "three names: going back, another program's get-log.exe is never taken away, and one that is open right now stays; the line then says only that this file is setup.exe again");
        }
        {
            Pc b, c;
            const wstring f = folder(L" not removed"), f2 = folder(L" alone");
            with_self(&b, f, L"uninstall.exe"), with_self(&c, f2, L"setup.exe");
            put(b.env.self, program), put(Join(f, L"get-log.exe"), program), put(c.env.self, program);
            installed(b, now_dll), installed(c, now_dll);
            b.running = true;
            const Outcome no = Remove(b.env, p, b.game), alone = Remove(c.env, p, c.game);
            Check(!no.ok && names(f) == L"get-log.exe|uninstall.exe|" && no.self.empty() && alone.ok && alone.title == L"REMOVED" && names(f2) == L"setup.exe|" && alone.self.empty() && !Says(alone, L"setup.exe"),
                  "three names: a removal that did not finish changes no file name; a setup.exe that removes keeps its name and says nothing about names");
        }
        {
            Pc n, plain_pc;
            const wstring f = folder(L" nothing to remove");
            with_self(&n, f, L"uninstall.exe");
            MakePc(&plain_pc);
            put(n.env.self, program), put(Join(f, L"get-log.exe"), program);
            Put(CoopPath(n.game), "left from before\r\n");
            const Snapshot game_was = Snap(n.game);
            Running runs(n.env.self);
            const Outcome said = NothingToRemove(n.env), pressed = Remove(plain_pc.env, p, plain_pc.game);
            Check(said.ok && !said.title.empty() && said.title == pressed.title && said.lines.size() == 2 && said.lines[0] == pressed.lines[0] && said.lines[1] == setup_again_log && names(f) == L"setup.exe|" &&
                      Lower(said.self) == Lower(Join(f, L"setup.exe")) && Snap(n.game) == game_was && PlainWords(said),
                  "three names: uninstall.exe opened without the mod there says IT WAS NOT INSTALLED in the words REMOVE uses, becomes setup.exe again, and touches nothing in the game folder");
        }
        {
            Pc b;
            const wstring f = folder(L" beside");
            with_self(&b, f, L"setup.exe");
            put(b.env.self, program), put(Join(f, L"uninstall.exe"), older_program), put(Join(f, L"get-log.exe"), foreign_program);
            const Look mixed = Inspect(b.env, p, nullptr);
            b.env.self = Join(f, L"get-log (1).exe");
            const Look as_log = Inspect(b.env, p, nullptr);
            b.env.self.clear();
            const Look unknown = Inspect(b.env, p, nullptr);
            Check(mixed.un_beside && !mixed.log_beside && as_log.log_beside && as_log.un_beside && !unknown.un_beside && !unknown.log_beside,
                  "three names: an uninstall.exe or get-log.exe beside this file counts only when it is this mod's; the program itself counts as its own; with its own place unknown nothing counts");
        }

        {
            auto says = [](const View& v, const wchar_t* part) {
                bool found = v.headline.find(part) != wstring::npos || v.notice.find(part) != wstring::npos;
                for (const wstring& l : v.lines) found = found || l.find(part) != wstring::npos;
                for (const wstring& l : v.todo) found = found || l.find(part) != wstring::npos;
                return found;
            };
            auto buttons = [](const View& v) {
                wstring all;
                for (const ButtonSpec& b : v.buttons) all += L"[" + b.label + L"]";
                return all;
            };
            State s;
            s.mode = Mode::Main, s.look.game = s.look.known = true, s.look.version = "1.10.89.0", s.look.logs = true;
            auto view = [&](Part part, ModState mod, bool un, bool log) {
                State x = s;
                x.part = part, x.look.mod.state = mod, x.look.un_beside = un, x.look.log_beside = log, x.look.coop_fits = mod == ModState::Same;
                x.look.mod.build = mod == ModState::Older ? "echo-test-31" : mod == ModState::Same ? "echo-test-32" : mod == ModState::Newer ? "echo-test-34" : "";
                return BuildView(x, p);
            };
            const wchar_t* const there = L"TEST BUILD: the game only saves when you press Disconnect in a multiplayer game. To play normally, open uninstall.exe and press REMOVE.";
            const ModState no_mod = ModState::None, same = ModState::Same, older = ModState::Older, newer = ModState::Newer;

            const View s_ready = view(Part::Setup, no_mod, true, true), s_update = view(Part::Setup, older, true, true), s_same = view(Part::Setup, same, true, true), s_newer = view(Part::Setup, newer, true, true);
            Check(buttons(s_ready) == L"[INSTALL]" && buttons(s_update) == L"[UPDATE]" && buttons(s_same) == L"[CLOSE][INSTALL AGAIN]" && buttons(s_newer) == L"[CLOSE][INSTALL THIS OLDER BUILD]" && s_same.buttons[0].cmd == kClose &&
                      s_update.buttons[0].cmd == kInstall && s_update.headline == L"UPDATE READY" && s_same.headline == L"ALREADY INSTALLED",
                  "setup.exe: with uninstall.exe and get-log.exe beside it, it offers its install button and nothing else; where that button was not the main one, CLOSE stands first");
            Check(s_ready.notice == there && s_update.notice == there && s_same.notice == there && s_newer.notice.empty(), "setup.exe: ... and the amber line names uninstall.exe, because REMOVE is not on the screen");
            const View a_ready = view(Part::Setup, no_mod, false, false), a_update = view(Part::Setup, older, false, false), a_same = view(Part::Setup, same, false, false), a_newer = view(Part::Setup, newer, false, false);
            Check(buttons(a_ready) == L"[INSTALL][GET LOG]" && a_ready.notice == kNoSaving && buttons(a_update) == L"[UPDATE][GET LOG][REMOVE]" && a_update.notice == kNoSavingHere && buttons(a_same) == L"[GET LOG][INSTALL AGAIN][REMOVE]" &&
                      a_same.notice == kNoSavingHere && buttons(a_newer) == L"[GET LOG][INSTALL THIS OLDER BUILD][REMOVE]",
                  "setup.exe: alone in its folder (out of the zip, a second copy) it still does everything, exactly as before");
            const View only_un = view(Part::Setup, same, true, false), only_log = view(Part::Setup, same, false, true);
            Check(buttons(only_un) == L"[GET LOG][INSTALL AGAIN]" && only_un.notice == there && buttons(only_log) == L"[CLOSE][INSTALL AGAIN][REMOVE]" && only_log.notice == kNoSavingHere,
                  "setup.exe: what is missing beside it, it still does itself (REMOVE without an uninstall.exe, GET LOG without a get-log.exe)");
            {
                State x = s;
                x.look.un_beside = x.look.log_beside = true, x.look.mod.state = older;
                x.look.known = false;
                const View other_version = BuildView(x, p);
                x.look.known = true, x.look.running = true;
                const View runs = BuildView(x, p);
                x.look.running = false, x.look.mod.state = ModState::Foreign;
                const View foreign = BuildView(x, p);
                x.look.mod.state = ModState::Unreadable;
                const View unreadable = BuildView(x, p);
                Check(buttons(other_version) == L"[CLOSE]" && other_version.headline == L"ANOTHER GAME VERSION" && buttons(runs).empty() && runs.headline == L"CLOSE THE GAME FIRST" && buttons(foreign) == L"[CLOSE]" &&
                          buttons(unreadable) == L"[TRY AGAIN][CLOSE]",
                      "setup.exe: with the other two beside it, the screens that offer no install keep a way out (CLOSE), and no REMOVE or GET LOG");
            }
            {
                State d = s;
                d.mode = Mode::Result, d.job = Job::Install, d.outcome.ok = true, d.outcome.title = L"INSTALLED", d.look.mod.state = same, d.look.coop_fits = true;
                const View done_alone = BuildView(d, p);
                d.part = Part::Uninstall, d.look.un_beside = d.look.log_beside = true;
                const View done_turned = BuildView(d, p);
                Check(buttons(done_turned) == L"[CLOSE]" && done_turned.notice == there && done_turned.todo.size() == 3 && done_turned.headline == L"INSTALLED" && buttons(done_alone) == L"[CLOSE]" && done_alone.notice == kNoSaving,
                      "setup.exe: the last screen of an install names uninstall.exe when the file has become it, and says \"open this file again\" when it has not");
            }

            const View u_same = view(Part::Uninstall, same, true, true), u_older = view(Part::Uninstall, older, true, true), u_newer = view(Part::Uninstall, newer, true, true);
            State untagged = s;
            untagged.part = Part::Uninstall, untagged.look.un_beside = true, untagged.look.mod.state = older;
            const View u_untagged = BuildView(untagged, p);
            Check(u_same.headline == L"READY TO REMOVE" && buttons(u_same) == L"[REMOVE][CLOSE]" && u_same.buttons[0].cmd == kRemove && u_same.buttons[1].cmd == kClose && u_same.notice == kNoSavingHere && u_same.tone != Tone::Bad &&
                      u_same.lines.size() == 1 && u_same.lines[0] == L"This build (echo-test-32) is in the game folder." && u_same.todo.empty(),
                  "uninstall.exe: with this build installed it says READY TO REMOVE, which build is in the game folder, and that REMOVE brings normal play back; REMOVE is the main button, CLOSE the other");
            Check(u_older.headline == L"READY TO REMOVE" && u_older.lines.size() == 1 && u_older.lines[0] == L"Installed now: echo-test-31. This file: echo-test-32." && u_older.notice == kNoSavingHere && u_newer.headline == L"READY TO REMOVE" &&
                      u_newer.lines.size() == 1 && u_newer.lines[0] == L"Installed now: echo-test-34. This file: echo-test-32." && u_newer.notice.empty() && buttons(u_newer) == L"[REMOVE][CLOSE]" &&
                      u_untagged.lines.size() == 1 && u_untagged.lines[0] == L"An older build is installed. This file: echo-test-32.",
                  "uninstall.exe: another build of this mod is removed just the same, and both builds are named; of a newer build nothing is claimed about saving");
            {
                State x = s;
                x.part = Part::Uninstall, x.look.un_beside = x.look.log_beside = true, x.look.mod.state = same, x.look.coop_fits = true;
                x.look.known = false;
                const View other_version = BuildView(x, p);
                x.look.known = true, x.look.running = true;
                const View runs = BuildView(x, p);
                x.look.running = false, x.look.mod.state = ModState::Foreign;
                const View foreign = BuildView(x, p);
                x.look.mod.state = ModState::Unreadable;
                const View unreadable = BuildView(x, p);
                x.look.mod.state = no_mod;
                const View nothing = BuildView(x, p);
                x.look = Look();
                const View no_game = BuildView(x, p);
                Check(buttons(other_version) == L"[REMOVE]" && other_version.headline == L"ANOTHER GAME VERSION" && buttons(runs).empty() && runs.headline == L"CLOSE THE GAME FIRST" && buttons(foreign) == L"[CLOSE]" &&
                          foreign.headline == L"ANOTHER MOD IS IN THE WAY" && buttons(unreadable) == L"[TRY AGAIN][CLOSE]" && buttons(no_game) == L"[CHOOSE FOLDER]" && nothing.headline == L"IT WAS NOT INSTALLED" &&
                          buttons(nothing) == L"[CLOSE]" && nothing.notice.empty(),
                      "uninstall.exe: its other screens are the known ones, with REMOVE where the mod can be removed and never more than that");
                State r = s;
                r.part = Part::Uninstall, r.look.un_beside = true, r.mode = Mode::Result, r.job = Job::Remove, r.outcome.ok = true, r.outcome.title = L"REMOVED";
                const View kept_name = BuildView(r, p);
                r.part = Part::Setup, r.look.un_beside = false;
                const View turned_back = BuildView(r, p);
                r.part = Part::Uninstall, r.look.un_beside = true, r.outcome.ok = false, r.outcome.title = L"NOTHING WAS REMOVED";
                const View failed_view = BuildView(r, p);
                Check(buttons(kept_name) == L"[CLOSE]" && buttons(turned_back) == L"[CLOSE][BACK]" && buttons(failed_view) == L"[TRY AGAIN][CLOSE]",
                      "uninstall.exe: after REMOVED, BACK is there when the file is setup.exe again (it leads to READY TO INSTALL); a file that kept its name has only CLOSE; a failure has TRY AGAIN");
            }
            {
                State g = s;
                g.part = Part::GetLog, g.look.log_beside = true, g.look.mod.state = same, g.look.coop_fits = true;
                const View starts = BuildView(g, p);
                g.mode = Mode::Result, g.job = Job::GetLog, g.outcome.ok = true, g.outcome.title = L"THE LOG IS ON YOUR DESKTOP";
                const View got_it = BuildView(g, p);
                g.outcome.ok = false, g.outcome.title = L"NO LOG WAS MADE";
                const View not_made = BuildView(g, p);
                g.look.logs = false, g.outcome.title = L"THERE IS NO LOG YET";
                const View none_yet = BuildView(g, p);
                g.mode = Mode::Main, g.look = Look();
                const View no_game = BuildView(g, p);
                Check(starts.headline == L"GETTING THE LOG" && buttons(starts).empty() && starts.notice.empty() && buttons(got_it) == L"[CLOSE]" && buttons(not_made) == L"[TRY AGAIN][CLOSE]" && buttons(none_yet) == L"[CLOSE]" &&
                          buttons(no_game) == L"[CHOOSE FOLDER]",
                      "get-log.exe: it has no button to press for the log (opening it is asking for it); its results have CLOSE, a failure TRY AGAIN, and a game that is not found can be pointed at");
            }
            bool only_its_own = true, wording = true, way_out = true, no_address = true;
            int seen = 0;
            for (Part part : {Part::Setup, Part::Uninstall, Part::GetLog})
                for (ModState mod : {no_mod, same, older, newer, ModState::Foreign, ModState::Unreadable})
                    for (int bits = 0; bits < 64; ++bits, ++seen) {
                        State x = s;
                        x.part = part, x.look.mod.state = mod, x.look.known = (bits & 1) != 0, x.look.running = (bits & 2) != 0, x.look.logs = (bits & 4) != 0, x.look.coop_fits = (bits & 8) != 0;
                        x.look.un_beside = (bits & 16) != 0 || part == Part::Uninstall, x.look.log_beside = (bits & 32) != 0 || part == Part::GetLog;
                        const View v = BuildView(x, p);
                        bool has_remove = false;
                        for (const ButtonSpec& b : v.buttons) {
                            has_remove = has_remove || b.cmd == kRemove;
                            if (part == Part::Uninstall && (b.cmd == kInstall || b.cmd == kGetLog)) only_its_own = false;
                            if (part == Part::GetLog && (b.cmd == kInstall || b.cmd == kRemove || b.cmd == kGetLog)) only_its_own = false;
                            if (part == Part::Setup && ((b.cmd == kRemove && x.look.un_beside) || (b.cmd == kGetLog && x.look.log_beside))) only_its_own = false;
                        }
                        wording = wording && (v.notice != kNoSavingHere || has_remove) && (v.notice != kNoSavingThere || (!has_remove && x.look.un_beside)) && (v.notice != kNoSaving || (!has_remove && !x.look.un_beside));
                        way_out = way_out && !v.headline.empty() && v.can_close;
                        no_address = no_address && !says(v, L"192.168") && !says(v, L"10.31");
                    }
            Check(seen == 3 * 6 * 64 && only_its_own,
                  "all three: in every state of the PC, uninstall.exe never shows an install or GET LOG button, get-log.exe no button of the other two, and setup.exe neither REMOVE nor GET LOG when their own program stands beside it");
            Check(wording && way_out && no_address,
                  "all three: \"press REMOVE\" alone only where REMOVE is on that screen, \"open uninstall.exe\" only where that file is beside it, \"open this file again\" otherwise; every screen can be closed and none holds an address");
            {
                State x = s;
                x.part = Part::Setup, x.look.un_beside = x.look.log_beside = true, x.look.mod.state = older;
                const View before = BuildView(x, p);
                x.asked_remove = true;
                const View asked = BuildView(x, p);
                x.look.mod.state = no_mod;
                const View nothing_in = BuildView(x, p);
                x.look.mod.state = older, x.part = Part::GetLog;
                const View log_part = BuildView(x, p);
                Check(buttons(before) == L"[UPDATE]" && before.notice == there && buttons(asked) == L"[UPDATE][REMOVE]" && asked.notice == kNoSavingHere &&
                          buttons(nothing_in).find(L"[REMOVE]") == wstring::npos && buttons(log_part).find(L"[REMOVE]") == wstring::npos,
                      "setup.exe: once uninstall.exe was opened while its window stood open, the window offers REMOVE itself and says \"press REMOVE\"; never where no mod is in, never in get-log.exe");
            }
        }
    }

    {
        auto of_alone = [](const View& v) {
            for (const wchar_t* part : {L"ALONE", L"Alone", L"ONE PC", L"one PC"}) {
                if (v.headline.find(part) != wstring::npos || v.notice.find(part) != wstring::npos || v.kicker.find(part) != wstring::npos) return true;
                for (const wstring& l : v.lines) if (l.find(part) != wstring::npos) return true;
                for (const wstring& l : v.todo) if (l.find(part) != wstring::npos) return true;
                for (const ButtonSpec& b : v.buttons) if (b.label.find(part) != wstring::npos) return true;
            }
            return false;
        };
        int screens = 0, spoke = 0;
        for (Part part : {Part::Setup, Part::Uninstall, Part::GetLog})
            for (ModState mod : {ModState::None, ModState::Same, ModState::Older, ModState::Newer, ModState::Foreign, ModState::Unreadable})
                for (int bits = 0; bits < 64; ++bits) {
                    State x;
                    x.mode = Mode::Main, x.look.game = true, x.look.version = "1.10.89.0";
                    x.part = part, x.look.mod.state = mod, x.look.known = (bits & 1) != 0, x.look.running = (bits & 2) != 0, x.look.logs = (bits & 4) != 0, x.look.coop_fits = (bits & 8) != 0;
                    x.look.un_beside = (bits & 16) != 0 || part == Part::Uninstall, x.look.log_beside = (bits & 32) != 0 || part == Part::GetLog, x.look.role.host = (bits & 4) != 0;
                    ++screens, spoke += of_alone(BuildView(x, p));
                }
        Check(screens == 3 * 6 * 64 && !spoke, "one PC: no screen of the three programs offers an install for one PC or speaks of it, in no state of the PC");
        const unsigned char host_at[4] = {192, 168, 10, 31};
        Pc r;
        MakePc(&r);
        const Outcome first = Install(r.env, p, r.game, nullptr);
        Put(CoopPath(r.game), string("# DS2 co-op test build. Written by the installer: the one line below says what this PC does.\r\nalone\r\n"));
        const Look old_one = Inspect(r.env, p, nullptr);
        State shown;
        shown.mode = Mode::Main, shown.look = old_one;
        const View t = BuildView(shown, p);
        r.env.now.wSecond = 46;
        const Outcome again = Install(r.env, p, r.game, nullptr);
        Check(first.ok && old_one.mod.state == ModState::Same && !old_one.coop_fits && t.headline == L"UPDATE READY" && t.tag == L"GUEST" && !of_alone(t) && again.ok && again.title == L"UPDATED" &&
                  TextOf(CoopPath(r.game)) == CoopText(false, host_at),
              "one PC: an install that was made for one PC says that its settings are old, and UPDATE makes it one for two PCs");
    }

    ReleaseChecks(p);

    {
        wchar_t self[MAX_PATH];
        GetModuleFileNameW(nullptr, self, MAX_PATH);
        wstring here = self;
        here = here.substr(0, here.find_last_of(L'\\'));
        Bytes real_dll;
        const bool have = ReadWhole(Join(here, L"..\\..\\mod\\build\\test-echo\\winhttp.dll"), &real_dll, 128u << 20);
        Env real = RealEnv();
        if (!have) {
            printf("note  this PC: the built mod file is not there (mod\\build\\test-echo\\winhttp.dll); the real-PC checks are skipped\n");
        } else {
            Payload rp;
            rp.dll = real_dll.data(), rp.dll_size = real_dll.size();
            const bool tagged = ReadTag(real_dll.data(), real_dll.size(), &rp.build, &rp.built) && FindBytes(real_dll.data(), real_dll.size(), kMarker) != static_cast<size_t>(-1) && BuiltNumber(rp.built) != 0;
            printf("      the built mod file says: %s, built %s\n", rp.build.c_str(), rp.built.c_str());
            Check(tagged && PayloadFits(rp), "this PC: the mod file the build makes carries the marker and a tag the installer can read");
            uint32_t mine = 0;
            for (uint32_t ad : real.addresses)
                if (!mine && ((ad >> 24) == 10 || (ad >> 16) == 0xC0A8 || ((ad >> 24) == 172 && (ad >> 16 & 0xF0) == 16))) mine = ad;
            rp.host[0] = static_cast<BYTE>(mine >> 24), rp.host[1] = static_cast<BYTE>(mine >> 16), rp.host[2] = static_cast<BYTE>(mine >> 8), rp.host[3] = static_cast<BYTE>(mine);
            rp.name_salt = 77, rp.name_hash = NameHash(77, real.computer);
            const Look l = Inspect(real, rp, nullptr);
            const wchar_t* const states[] = {L"none", L"this very build", L"an older build", L"a newer build", L"ANOTHER MOD'S FILE", L"unreadable"};
            printf("      this PC: Steam folders %d, addresses %d, game %s, version %s, running %d, mod: %ls%s%s, logs %d, host %d\n", static_cast<int>(real.steam.size()), static_cast<int>(real.addresses.size()),
                   l.game ? "found" : "NOT FOUND", l.known ? l.version.c_str() : "not the one this build is for", l.running, states[static_cast<int>(l.mod.state)], l.mod.build.empty() ? "" : " ", l.mod.build.c_str(), l.logs, l.role.host);
            Check(!real.steam.empty() && !real.documents.empty() && !real.desktop.empty() && !real.computer.empty() && mine != 0, "this PC: Steam, Documents, Desktop, its name and a home-network address are found");
            Check(l.game && l.known && l.role.host && !l.role.address_changed, "this PC: the real game is found through Steam, it is the version this build is for, and this PC knows itself as the host");
            rp.host[3] = static_cast<BYTE>(rp.host[3] ^ 1);
            const Role changed = RoleOf(real, rp);
            Check(changed.host && changed.address_changed, "this PC: with another address than the file's it still knows itself by its name, and says the address changed");
            Tree saves;
            ListTree(Join(real.documents, kGameFolder), L"", &saves);
            Tree saves2;
            ListTree(Join(real.user_documents, kGameFolder), L"", &saves2);
            printf("      this PC: save files seen %d (Documents) / %d (user folder), links %d\n", static_cast<int>(saves.files.size()), static_cast<int>(saves2.files.size()), saves.links + saves2.links);
        }
    }

    RemoveTree(g_root);
    printf("%s | %d checks, %d failed\n", g_failed ? "FAILED" : "ALL OK", g_checks, g_failed);
    return g_failed ? 1 : 0;
}
