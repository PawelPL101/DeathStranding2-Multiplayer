"""Packs the built mod into the one-file installer and builds it. The one file goes by three names (setup.exe, uninstall.exe, get-log.exe: see
installer/src/setup_core.h); it leaves this PC as setup.exe inside DS2-Coop-Setup.zip.

  python tools/make_setup.py --test            a file for the end-to-end test (made-up host PC); builds the test window program too
  python tools/make_setup.py --home            the file for the home test: this PC is the host (its home-network address goes into the file)
  python tools/make_setup.py --home --desktop  ... and a copy of the zip on the Desktop

  python tools/make_setup.py --public          the file for everybody, into dist/public (tools/public_setup.py): no host, no address, never on the Desktop

  ... --no-defender                            with --home or --public: goes on although Windows Defender could not be asked (said in what is printed)
  ... --untested                               with --home: packs a mod whose tests have not passed; it is said in what is printed
  ... --no-window-test                         with --home: for a quick look at the mod when the installer's own source is unchanged

The file is checked after it is built: what it carries is the mod that was built, it asks for no admin rights, it uses exactly the parts of
Windows it is built with (none of them a network part), it holds no folder path, user name or PC name, and Windows Defender is asked about it.
An older file never stands in for a new one: the old files go first; the mod file must be the one built from the source as it is now, with its
tests passed on it (tools/mod_check.py writes that down); --home builds nothing unless the window test has passed on this very source, run in
the test program built from it; and nothing is copied out for the home test unless Defender answered that the file and the zip are clean.
The home address is never printed. dist/ and installer/build/ are not in git: they hold the built mod and that address."""
import hashlib, os, re, secrets, shutil, subprocess, sys, tempfile, zipfile
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import mod_check, setup_stamp

ROOT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
INST = os.path.join(ROOT, 'installer')
BUILD = os.path.join(INST, 'build')
DIST = os.path.join(ROOT, 'dist')
MOD = os.path.join(ROOT, 'mod', 'build', 'test-echo', 'winhttp.dll')
MARKER = b'DS2COOP-PROXY-MARKER-1'
TAG = re.compile(rb'DS2COOP-BUILD:([\x20-\x7b\x7d\x7e]{1,48})\|([\x20-\x7b\x7d\x7e]{1,48})\|')
USES = {'d2d1.dll': {'#1'}, 'dwrite.dll': {'DWriteCreateFactory'}, 'iphlpapi.dll': {'GetAdaptersAddresses'}, 'shell32.dll': {'SHGetKnownFolderPath'},
        'ole32.dll': {'CoInitializeEx', 'CoUninitialize', 'CoCreateInstance', 'CoTaskMemFree'}, 'advapi32.dll': {'RegGetValueW'}, 'gdi32.dll': {'GetStockObject'},
        'dwmapi.dll': {'DwmSetWindowAttribute'}, 'user32.dll': None, 'kernel32.dll': None}
DEFENDER = os.path.join(os.environ.get('ProgramFiles', 'C:\\Program Files'), 'Windows Defender', 'MpCmdRun.exe')
NO_SUCH_CALLS = ('CreateProcess', 'ShellExecute', 'WinExec', 'OpenProcess', 'WriteProcessMemory', 'ReadProcessMemory', 'CreateRemoteThread', 'VirtualAllocEx',
                 'VirtualProtectEx', 'QueueUserAPC', 'SetThreadContext', 'DebugActiveProcess', 'SetWindowsHookEx', 'RegSet', 'RegCreate', 'RegDelete', 'RegSave',
                 'RegRestore', 'AdjustTokenPrivileges', 'CreateService', 'OpenSCManager', 'StartService', 'InternetOpen', 'URLDownload', 'WSAStartup',
                 'GetAsyncKeyState', 'SendInput', 'keybd_event', 'mouse_event', 'SetClipboardData', 'GetClipboardData', 'CryptEncrypt', 'CryptDecrypt',
                 'DeviceIoControl', 'MiniDumpWriteDump', 'SystemParametersInfo', 'SHFileOperation', 'ExitWindows', 'InitiateSystemShutdown')
M64 = (1 << 64) - 1
SHIPS_AS = 'setup.exe'
CREDITS_AS = 'credits.txt'
README_AS = 'README.txt'
CREDITS = '''Death Stranding 2: Multiplayer
Source code: https://github.com/PawelPL101/DeathStranding2-Multiplayer

Includes code from Stranded Together 2 by TrollTaylor, https://github.com/TrollTaylor/stranded-together-2
Copyright (C) 2026 TrollTaylor and contributors, GPL-3.0, changed.

Includes code from Wilder Together by VectorMan896, https://github.com/VectorMan896/wilder-together
Copyright (C) 2026 VectorMan896 and contributors, GPL-3.0, changed.

GPL-3.0: https://www.gnu.org/licenses/gpl-3.0.html
'''.replace('\n', '\r\n')
PROGRAM_MARK = b'DS2COOP-SETUP-PROGRAM-1'


def names_agree(source=None):
    text = open(os.path.join(INST, 'src', 'setup_core.h'), encoding='utf-8').read() if source is None else source
    names = re.search(r'kSetupName\[\] = L"([^"]+)", kUninstallName\[\] = L"([^"]+)", kGetLogName\[\] = L"([^"]+)"', text)
    mark = re.search(r'kProgramMark\[\] = "([^"]+)"', text)
    if not names or not mark:
        sys.exit('installer/src/setup_core.h does not say the three names of the program or its mark. Nothing was built.')
    if names.group(1) != SHIPS_AS or names.groups()[1:] != ALSO_NAMED or len({n.lower() for n in names.groups()}) != 3:
        sys.exit('The program calls itself %s; this tool ships it as %s. Nothing was built.' % (', '.join(names.groups()), SHIPS_AS))
    if mark.group(1).encode() != PROGRAM_MARK:
        sys.exit('The program\'s mark is not the one this tool looks for in the finished file. Nothing was built.')
    return names.groups()


ALSO_NAMED = ('uninstall.exe', 'get-log.exe')


def clear_old(dist):
    for old in ('DS2-Coop-Setup.exe', 'DS2-Coop-Setup.zip', SHIPS_AS) + ALSO_NAMED:
        path = os.path.join(dist, old)
        if not os.path.isfile(path):
            continue
        try:
            if old in ALSO_NAMED:
                with open(path, 'rb') as f:
                    if PROGRAM_MARK not in f.read():
                        continue
            os.remove(path)
        except OSError:
            sys.exit('%s could not be taken away. If it is open, close it and run this again. Nothing was built.' % path)


def make_zip(exe, made_zip):
    data = open(exe, 'rb').read()
    if os.path.exists(made_zip):
        os.remove(made_zip)
    with zipfile.ZipFile(made_zip, 'w', zipfile.ZIP_DEFLATED, compresslevel=9) as z:
        z.write(exe, SHIPS_AS)
        z.writestr(README_AS, open(os.path.join(INST, 'README.txt'), 'rb').read())
        z.writestr(CREDITS_AS, CREDITS)
    with zipfile.ZipFile(made_zip) as z:
        if z.namelist() != [SHIPS_AS, README_AS, CREDITS_AS] or z.read(SHIPS_AS) != data:
            sys.exit('The zip does not hold the file as it was built.')
    return open(made_zip, 'rb').read()


def name_hash(salt, name):
    h = (1469598103934665603 ^ salt) & M64
    for ch in name:
        c = ord(ch)
        if 97 <= c <= 122:
            c -= 32
        h = ((h ^ (c & 0xFF)) * 1099511628211) & M64
        h = ((h ^ (c >> 8)) * 1099511628211) & M64
    return h or 1


def home_address():
    out = subprocess.check_output(['powershell', '-NoProfile', '-Command',
                                   "(Get-NetIPConfiguration | Where-Object { $_.IPv4DefaultGateway -ne $null -and $_.NetAdapter.Status -eq 'Up' } | ForEach-Object { $_.IPv4Address.IPAddress }) -join ','"], text=True).strip()
    found = [a for a in out.split(',') if a]
    if len(found) != 1:
        sys.exit('This PC has %d adapters with a gateway: the home address is not clear. Nothing was built.' % len(found))
    a = [int(x) for x in found[0].split('.')]
    home = a[0] == 10 or (a[0] == 192 and a[1] == 168) or (a[0] == 172 and 16 <= a[1] <= 31)
    if not home:
        sys.exit('The address of this PC is not a home-network address. Nothing was built.')
    return found[0]


def run(cmd, cwd=None, quiet=True):
    r = subprocess.run(cmd, cwd=cwd, capture_output=True, text=True, errors='replace', shell=isinstance(cmd, str))
    text = '\n'.join(l for l in (r.stdout + r.stderr).splitlines() if 'vswhere' not in l and 'operable program' not in l)
    if r.returncode:
        sys.exit('FAILED: %s\n%s' % (cmd, text))
    return text


def both(text):
    return (text.encode('ascii', 'ignore'), text.encode('utf-16-le'))


def nothing_personal(data, where):
    plain = data.lower()

    def places(form):
        found, at = [], plain.find(form)
        while at >= 0:
            found.append(at)
            at = plain.find(form, at + 1)
        return found

    for what, text in (('the project folder', ROOT), ('a user folder', '\\Users\\'), ('the Windows user name', os.environ.get('USERNAME', '')),
                       ('the name of this PC', os.environ.get('COMPUTERNAME', '')), ('the test switches', 'DS2COOP_SETUP_TEST'), ('the test window', 'DS2CoopSetupTest')):
        if len(text) < 4:
            continue
        for form, author in zip(both(text.lower()), both('pawelpl101')):
            inside = places(author)
            if any(not any(a <= at and at + len(form) <= a + len(author) for a in inside) for at in places(form)):
                sys.exit('%s holds %s: it must not leave this PC like that. Nothing was packed.' % (where, what))


def source_is_plain():
    for name in sorted(os.listdir(os.path.join(INST, 'src'))):
        text = open(os.path.join(INST, 'src', name), encoding='utf-8').read()
        if re.search(r'GetProcAddress|LoadLibrary|GetModuleHandle', text):
            sys.exit('installer/src/%s looks a function up by its name: the checks of the finished file would not see what it calls.' % name)
        for asked in re.findall(r'CoCreateInstance\((\w+)', text):
            if asked not in ('CLSID_FileOpenDialog', 'CLSID_WICImagingFactory'):
                sys.exit('installer/src/%s asks Windows for %s: not one of the two parts it is known to ask for.' % (name, asked))


def defender(path, what, ask=subprocess.run):
    if not os.path.exists(DEFENDER):
        print('Windows Defender was NOT asked about %s (MpCmdRun.exe is not on this PC)' % what)
        return None
    r = ask([DEFENDER, '-Scan', '-ScanType', '3', '-File', path, '-DisableRemediation'], capture_output=True, text=True, errors='replace')
    said = r.stdout + r.stderr
    if r.returncode == 0 and 'no threats' in said.lower():
        print('Windows Defender found nothing in %s' % what)
        return True
    if r.returncode == 2 and 'threat' in said.lower() and 'no threats' not in said.lower():
        sys.exit('Windows Defender reports a threat in %s. Nothing leaves this PC.\n%s' % (what, said.strip()[-600:]))
    print('Windows Defender could NOT be asked about %s (it answered %d: %s)' % (what, r.returncode, ' '.join(said.split())[-160:]))
    return None


def must_be_clean(answer, what, args):
    if answer is True:
        return
    if '--no-defender' in args:
        print('GOING ON WITHOUT Windows Defender\'s answer about %s (--no-defender)' % what)
        return
    sys.exit('Windows Defender did not say that %s is clean. Nothing was copied out. (Try again in a minute; --no-defender goes on without its answer.)' % what)


def tested_mod():
    count = mod_check.passed()
    if not count:
        sys.exit('The mod file is not the one built from the mod source as it is now, or its tests have not passed on it. First: python tools/mod_check.py. Nothing was packed.')
    return count


def check_imports(imports):
    per, library = {}, None
    for line in imports.splitlines():
        word = line.strip()
        if word.lower().endswith('.dll') and ' ' not in word:
            library = word.lower()
            per[library] = set()
        elif library and re.match(r'^\s+[0-9A-Fa-f]+\s+[A-Za-z_]\w*\s*$', line):
            per[library].add(line.split()[1])
        elif library and re.match(r'^\s+Ordinal\s+\d+\s*$', line):
            per[library].add('#' + line.split()[1])
    used = sorted(per)
    if used != sorted(USES):
        sys.exit('The file does not use exactly the parts of Windows it is built with: %s (expected %s)' % (used, sorted(USES)))
    for library, allowed in USES.items():
        if allowed is not None and per[library] != allowed:
            sys.exit('From %s the file takes %s; only %s is expected.' % (library, sorted(per[library]), sorted(allowed)))
    calls = sorted(c for library in per for c in per[library])
    bad_calls = [c for c in calls if c.startswith(NO_SUCH_CALLS) or (c.startswith('#') and c != '#1')]
    if len(calls) < 100 or bad_calls:
        sys.exit('The file calls functions of Windows it must not call, or they could not be listed: %s' % (bad_calls or 'no list'))
    return used, calls


def make_part(what, made):
    out = os.path.join(BUILD, made)
    if os.path.exists(out):
        os.remove(out)
    run(['cmd', '/c', '.\\build.bat', what], cwd=INST)
    if not os.path.exists(out):
        sys.exit('FAILED: build.bat %s made no %s' % (what, made))
    return out


def logs_agree(dll):
    fake = os.path.join(ROOT, 'mod', 'build', 'fake', 'DS2.exe')
    if not os.path.exists(fake):
        sys.exit('The pretend game is not built (mod\\build.bat makes it).')
    with tempfile.TemporaryDirectory(prefix='ds2coop-logs-') as top:
        game, desk = os.path.join(top, 'game'), os.path.join(top, 'Desktop')
        os.makedirs(game), os.makedirs(desk)
        shutil.copyfile(fake, os.path.join(game, 'DS2.exe'))
        with open(os.path.join(game, 'winhttp.dll'), 'wb') as f:
            f.write(dll)
        for _ in range(7):
            if subprocess.run([os.path.join(game, 'DS2.exe')], cwd=game, capture_output=True, timeout=120).returncode:
                sys.exit('The pretend game did not run with the built mod.')
        said = run([os.path.join(BUILD, 'setup_test.exe'), '--getlog', game, desk]).strip()
        made = [n for n in os.listdir(desk) if n.startswith('Death Stranding 2 Multiplayer log ')]
        text = open(os.path.join(desk, made[0]), 'rb').read() if len(made) == 1 else b''
        if said != 'log 1, parts 4' or text.count(b'loaded (' + MARKER + b')') != 4:
            sys.exit('The installer does not find the logs this mod writes (%s).' % said)
    print('the logs this mod writes (7 starts of the pretend game) are the ones Get log fetches: 4 of 4')


def main():
    args = sys.argv[1:]
    if '--public' in args:
        import public_setup
        return public_setup.main(sys.modules[__name__], args)
    test, home, desktop = '--test' in args, '--home' in args, '--desktop' in args
    if test == home:
        sys.exit(__doc__)
    desk_zip = None
    if home:
        clear_old(DIST)
        folder = subprocess.check_output(['powershell', '-NoProfile', '-Command', "[Environment]::GetFolderPath('Desktop')"], text=True).strip()
        desk_zip = os.path.join(folder, 'DS2-Coop-Setup.zip')
        if desktop and os.path.exists(desk_zip):
            os.remove(desk_zip)
        elif os.path.exists(desk_zip):
            print('NOTE: the DS2-Coop-Setup.zip on the Desktop is an OLDER file and stays as it is (--desktop replaces it)')
    else:
        setup_stamp.forget()
    if not os.path.exists(MOD):
        sys.exit('The mod is not built: ' + MOD)
    untested = home and '--untested' in args
    tests = None if untested else tested_mod()
    source_is_plain()
    names = names_agree()
    dll = open(MOD, 'rb').read()
    nothing_personal(dll, 'The mod file')
    tags = TAG.findall(dll)
    if MARKER not in dll or len({t[0] for t in tags}) != 1:
        sys.exit('The built mod file carries no marker or no build tag: it is not packed.')
    build, built = tags[0][0].decode(), tags[0][1].decode()
    number = re.search(r'(\d+)$', build)
    version = (0, 3, int(number.group(1)) if number else 0, 0)

    if test:
        host, computer, salt = '192.168.10.31', 'THE-HOST-PC', 0x1234567890ABCDEF
    else:
        host, computer, salt = home_address(), os.environ['COMPUTERNAME'], secrets.randbits(64) or 1
    os.makedirs(BUILD, exist_ok=True)
    with open(os.path.join(BUILD, 'payload.bin'), 'wb') as f:
        f.write(dll)
    with open(os.path.join(BUILD, 'payload.txt'), 'w', newline='\r\n') as f:
        f.write('build=%s\nbuilt=%s\nhost=%s\nsalt=%016x\nname=%016x\n' % (build, built, host, salt, name_hash(salt, computer)))
    with open(os.path.join(BUILD, 'version.h'), 'w') as f:
        f.write('#define SETUP_VERSION_COMMAS %d,%d,%d,%d\n#define SETUP_VERSION_TEXT "%d.%d.%d.%d"\n#define SETUP_BUILD_NAME "%s"\n' % (version + version + (build,)))

    if untested:
        print('NOTE: mod %s, built %s, %d bytes: ITS TESTS HAVE NOT PASSED (--untested)' % (build, built, len(dll)))
    else:
        print('mod: %s, built %s, %d bytes; it is the file built from the source as it is now, and its %d checks passed on it' % (build, built, len(dll), tests))
    source = setup_stamp.source_hash()
    make_part('test', 'setup_test.exe')
    print(run([os.path.join(BUILD, 'setup_test.exe')]).splitlines()[-1])
    if home:
        said = run([os.path.join(BUILD, 'setup_test.exe'), '--payload', os.path.join(BUILD, 'payload.txt'), os.path.join(BUILD, 'payload.bin')]).strip()
        print('this PC and the packed file:', said)
        if said != 'payload fits, host 1, named 1, address changed 0':
            sys.exit('This PC does not know itself as the host with this file. Nothing was built.')
        window = setup_stamp.passed()
        if not window and '--no-window-test' in args:
            print('NOTE: the installer window was NOT tested with this mod (--no-window-test)')
        elif not window:
            sys.exit('The window test has not passed on this source and this mod (python tools/make_setup.py --test, then python tools/test_setup_window.py). Nothing was built.')
        else:
            print('the window test passed on this very source, in the test program built from it: %d checks' % window)
    logs_agree(dll)
    if test:
        make_part('hooks', 'setup_hooks.exe')
        if setup_stamp.source_hash() != source:
            sys.exit('The installer source was changed while it was being built. Nothing counts: run this again.')
        setup_stamp.write_built(source)
        print('test window program built')
    exe = make_part('exe', 'DS2-Coop-Setup.exe')
    data = open(exe, 'rb').read()
    if setup_stamp.source_hash() != source or (not untested and mod_check.passed() != tests) or open(MOD, 'rb').read() != dll:
        sys.exit('The installer source or the mod was changed while the file was being built. Nothing counts: run this again.')

    used, calls = check_imports(run(['cmd', '/c', '.\\build.bat', 'imports'], cwd=INST))
    nothing_personal(data, 'The finished file')
    if dll not in data:
        sys.exit('The file does not carry the built mod byte for byte.')
    if open(os.path.join(BUILD, 'payload.txt'), 'rb').read() not in data:
        sys.exit('The file does not carry the note that was written for it (which build, which PC is the host).')
    if b'level="asInvoker"' not in data or b'requireAdministrator' in data:
        sys.exit('The file would ask for admin rights.')
    if PROGRAM_MARK not in data or PROGRAM_MARK in dll:
        sys.exit('The file does not carry the mark by which it knows its own uninstall.exe and get-log.exe (or the mod file carries it too).')
    print('one program under three names: %s; it leaves this PC as %s' % (', '.join(names), SHIPS_AS))
    print('uses of Windows:', ', '.join(used))
    print('%d functions of Windows are taken from exactly these %d libraries; by its list of them and by its source the file starts no program, reaches into no other program, writes no registry and uses no internet' % (len(calls), len(used)))
    print('carries the built mod byte for byte; asks for no admin rights; holds no folder path, user name or PC name; %d bytes' % len(data))
    clean = defender(exe, 'the finished file')

    if test:
        return
    must_be_clean(clean, 'the finished file', args)
    made_zip = os.path.join(BUILD, 'DS2-Coop-Setup.zip')
    zipped = make_zip(exe, made_zip)
    must_be_clean(defender(made_zip, 'the zip'), 'the zip', args)
    if open(made_zip, 'rb').read() != zipped:
        sys.exit('The zip was changed while it was being looked at. Nothing was copied out.')
    os.makedirs(DIST, exist_ok=True)
    out_exe, out_zip = os.path.join(DIST, SHIPS_AS), os.path.join(DIST, 'DS2-Coop-Setup.zip')
    shutil.copyfile(exe, out_exe), shutil.copyfile(made_zip, out_zip)
    if open(out_exe, 'rb').read() != data or open(out_zip, 'rb').read() != zipped:
        sys.exit('The copies in dist are not the files that were made.')
    print('exe sha256:', hashlib.sha256(data).hexdigest().upper())
    print('zip sha256:', hashlib.sha256(zipped).hexdigest().upper())
    print('zip:', out_zip, len(zipped), 'bytes')
    if desktop:
        shutil.copyfile(out_zip, desk_zip)
        if open(desk_zip, 'rb').read() != zipped:
            sys.exit('The copy on the Desktop is not the zip that was made.')
        print('on the Desktop:', desk_zip)


if __name__ == '__main__':
    main()
