import os, sys, tempfile, zipfile
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import make_setup as m
import mod_check, setup_stamp

checks = failed = 0


def check(ok, what):
    global checks, failed
    checks += 1
    failed += not ok
    print(('ok    ' if ok else 'FAIL  ') + what)


def stops(call, *args):
    try:
        call(*args)
    except SystemExit as e:
        return bool(str(e))
    return False


def put(path, data):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, 'wb') as f:
        f.write(data)


real = m.run(['cmd', '/c', '.\\build.bat', 'imports'], cwd=m.INST)
used, calls = m.check_imports(real)
check(len(used) == 10 and len(calls) > 100, 'imports: the built installer passes (%d libraries, %d functions)' % (len(used), len(calls)))
one_more = real.replace('GetAdaptersAddresses', 'GetAdaptersAddresses\n                 2B IcmpSendEcho', 1)
check(one_more != real and stops(m.check_imports, one_more), "imports: one more function of the address list's library (one that could send a packet) stops it")
check(stops(m.check_imports, real.replace('RegGetValueW', 'RegGetValueW\n                 2B RegOpenKeyExW', 1)), "imports: one more function of the registry's library stops it")
check(stops(m.check_imports, real + '\n    ws2_32.dll\n                 1 WSAStartup\n'), 'imports: a network library stops it')
by_number = real.replace('GetMonitorInfoW', 'GetMonitorInfoW\n                      Ordinal   123', 1)
check(by_number != real and stops(m.check_imports, by_number), 'imports: a function taken by its number (its name would not be seen) stops it')
starts = real.replace('GetProcessHeap', 'GetProcessHeap\n                 9 CreateProcessW', 1)
check(starts != real and stops(m.check_imports, starts), 'imports: a function that starts a program stops it')
check(stops(m.check_imports, ''), 'imports: no list at all stops it')

exe = open(os.path.join(m.BUILD, 'DS2-Coop-Setup.exe'), 'rb').read()
m.nothing_personal(exe, 'the built installer')
check(True, 'nothing personal: the built installer passes')
for what, text in (('a path under a user folder', 'C:\\Users\\somebody\\project\\winhttp.pdb'), ('the project folder', m.ROOT + '\\mod\\build'),
                   ('the name of this PC', os.environ['COMPUTERNAME']), ('the Windows user name', os.environ['USERNAME'] + '-PC'), ('a test switch', 'DS2COOP_SETUP_TEST_ROOT')):
    for form, kind in zip(m.both(text), ('plain', 'two-byte')):
        check(stops(m.nothing_personal, exe + b'\0' + form + b'\0', 'x'), 'nothing personal: %s in the file (%s text) stops it' % (what, kind))
check(not stops(m.nothing_personal, exe + b'PawelPL101 PAWELPL101' + 'PawelPL101 PAWELPL101'.encode('utf-16-le'), 'x'), "nothing personal: the author's name, which is in the file on purpose (also in capitals), does not")

m.source_is_plain()
check(True, 'source: the installer source looks no function up by name and asks Windows only for the two parts it is known to ask for')

core = open(os.path.join(m.INST, 'src', 'setup_core.h'), encoding='utf-8').read()
check(m.names_agree() == ('setup.exe', 'uninstall.exe', 'get-log.exe') and m.SHIPS_AS == 'setup.exe',
      'names: the program knows itself as setup.exe, uninstall.exe and get-log.exe, and the tool ships it under the first of them')
check(stops(m.names_agree, core.replace('L"setup.exe"', 'L"install.exe"', 1)), 'names: a program that calls its setup file by another name than the tool ships it under stops the tool')
check(stops(m.names_agree, core.replace('L"get-log.exe"', 'L"uninstall.exe"', 1)), 'names: two of the three under one name stops it')
check(stops(m.names_agree, core.replace('DS2COOP-SETUP-PROGRAM-1', 'DS2COOP-SETUP-PROGRAM-2')), 'names: a program with another mark than the tool looks for stops it')
check(stops(m.names_agree, ''), 'names: source that does not say the names at all stops it')
check(m.PROGRAM_MARK in exe and m.PROGRAM_MARK in open(os.path.join(m.BUILD, 'setup_hooks.exe'), 'rb').read() and m.PROGRAM_MARK not in open(os.path.join(m.BUILD, 'payload.bin'), 'rb').read(),
      'names: the built installer and the test window program carry the mark by which the program knows its own uninstall.exe and get-log.exe (the mod file does not)')
with tempfile.TemporaryDirectory(prefix='ds2coop-zip-') as top:
    built, made = os.path.join(top, 'DS2-Coop-Setup.exe'), os.path.join(top, 'DS2-Coop-Setup.zip')
    put(built, b'MZ a made-up installer' * 500), put(made, b'an older zip')
    zipped = m.make_zip(built, made)
    with zipfile.ZipFile(made) as z:
        check(z.namelist() == ['setup.exe', 'README.txt', 'credits.txt'] and b'TrollTaylor' in z.read('credits.txt') and b'VectorMan896' in z.read('credits.txt') and z.read('setup.exe') == open(built, 'rb').read() and zipped == open(made, 'rb').read(),
              'zip: it holds the program under the name setup.exe, byte for byte, whatever the built file is called, and the credits; an older zip does not stay')

with tempfile.TemporaryDirectory(prefix='ds2coop-dist-') as top:
    ours, another = b'MZ ' + m.PROGRAM_MARK + b' a made-up installer', b'MZ a program of somebody else'
    for name in ('DS2-Coop-Setup.exe', 'DS2-Coop-Setup.zip', 'setup.exe', 'uninstall.exe', 'get-log.exe'):
        put(os.path.join(top, name), ours)
    put(os.path.join(top, 'notes.txt'), b'x')
    try:
        m.clear_old(top)
    except OSError:
        pass
    check(os.listdir(top) == ['notes.txt'],
          'dist: the earlier files go, also this program under its two other names (tried out in dist it renames itself): no older program stays there to be given away')
    put(os.path.join(top, 'uninstall.exe'), another), put(os.path.join(top, 'get-log.exe'), another)
    m.clear_old(top)
    check(sorted(os.listdir(top)) == ['get-log.exe', 'notes.txt', 'uninstall.exe'], "dist: an uninstall.exe or get-log.exe without the program's mark is not this tool's file and stays")
    put(os.path.join(top, 'setup.exe'), ours)
    with open(os.path.join(top, 'setup.exe'), 'rb'):
        try:
            said = stops(m.clear_old, top)
        except OSError:
            said = False
    check(said, 'dist: a file that cannot be taken away (it is open) stops the tool with a sentence that says which file, not with an error of Python')
with tempfile.TemporaryDirectory(prefix='ds2coop-notes-') as top:
    mod = os.path.join(top, 'mod')
    source_file, test_file, dll = os.path.join(mod, 'src', 'a.h'), os.path.join(mod, 'tests', 't.cpp'), mod_check.dll_path(mod)
    put(os.path.join(mod, 'build.bat'), b'cl a.h\r\n'), put(source_file, b'int a = 1;\n'), put(os.path.join(mod, 'src', 'b.cpp'), b'int b = 2;\n')
    put(test_file, b'int t = 3;\n'), put(dll, b'MZ the built mod')

    def note_both():
        mod_check.write_built(mod_check.source_hash(mod), mod)
        mod_check.write_passed(mod_check.source_hash(mod), mod_check.tests_hash(mod), 7, mod)

    def changed(path, data, built_too):
        was = open(path, 'rb').read() if os.path.exists(path) else None
        put(path, data)
        gone = mod_check.passed(mod) == 0 and mod_check.built_fits(mod) == (not built_too)
        os.remove(path) if was is None else put(path, was)
        return gone and mod_check.passed(mod) == 7

    check(mod_check.passed(mod) == 0 and not mod_check.built_fits(mod), 'mod notes: without the notes nothing counts')
    note_both()
    check(mod_check.passed(mod) == 7 and mod_check.built_fits(mod), 'mod notes: written for the source, the tests and the mod file as they are, they count')
    check(changed(source_file, b'int a = 2;\n', True), 'mod notes: one byte of a source file changed (same length): the mod file no longer counts as built from it')
    check(changed(os.path.join(mod, 'src', 'new.h'), b'', True), 'mod notes: a new, empty source file: the same')
    check(changed(os.path.join(mod, 'build.bat'), b'cl a.h /O1\r\n', True), 'mod notes: the build script changed: the same')
    check(changed(test_file, b'int t = 4;\n', False), 'mod notes: a test changed: the pass no longer counts (the mod file still fits its source)')
    check(changed(dll, b'MZ another mod file', True), 'mod notes: another mod file in its place (built later, or put there): nothing counts')
    os.rename(source_file, source_file + '.x'), os.rename(source_file + '.x', os.path.join(mod, 'src', 'c.h'))
    renamed = mod_check.passed(mod) == 0
    os.rename(os.path.join(mod, 'src', 'c.h'), source_file)
    check(renamed and mod_check.passed(mod) == 7, 'mod notes: a source file under another name: nothing counts')
    put(mod_check.built_note(mod), b'')
    check(mod_check.passed(mod) == 0, 'mod notes: a half-written note of what was built: nothing counts')
    note_both()
    os.remove(mod_check.built_note(mod))
    check(mod_check.passed(mod) == 0, 'mod notes: a pass without the note of what was built: nothing counts')
    note_both()
    mod_check.write_passed('0' * 64, mod_check.tests_hash(mod), 7, mod)
    check(mod_check.passed(mod) == 0, 'mod notes: a pass that stands for other source: nothing counts')
    keep, mod_check.passed = mod_check.passed, lambda: 0
    refused = stops(m.tested_mod)
    mod_check.passed = lambda: 12
    check(refused and m.tested_mod() == 12, 'mod notes: the tool that packs the mod stops when they do not fit, and goes on when they do')
    mod_check.passed = keep
    check(mod_check.passed() >= 1000, "mod notes: this project's mod file is the one built from its source as it is now, and its tests passed on it (%d checks)" % mod_check.passed())

    root = os.path.join(top, 'project')
    window_source, payload, program = os.path.join(root, 'installer', 'src', 'x.h'), os.path.join(root, 'installer', 'build', 'payload.bin'), setup_stamp.test_program(root)
    for path, data in ((os.path.join(root, 'installer', 'build.bat'), b'cl x.h\r\n'), (window_source, b'int x = 1;\n'), (os.path.join(root, 'installer', 'res', 'r.rc'), b'1 ICON\n'),
                       (os.path.join(root, 'installer', 'tests', 't.cpp'), b'int t;\n'), (payload, b'MZ the mod'), (program, b'MZ the test window program'),
                       (os.path.join(root, 'mod', 'src', 'known_game.h'), b'// 1.10\n'), (os.path.join(root, 'mod', 'src', 'release_kind.h'), b'// saves\n'), (os.path.join(root, 'tools', 'test_setup_window.py'), b'# test\n'),
                       (os.path.join(root, 'tools', 'setup_stamp.py'), b'# stamp\n')):
        put(path, data)

    def window_both():
        setup_stamp.write_built(setup_stamp.source_hash(root), root)
        setup_stamp.write_passed(setup_stamp.source_hash(root), 63, root)

    def window_changed(path, data):
        was = open(path, 'rb').read()
        put(path, data)
        gone = setup_stamp.passed(root) == 0 and not setup_stamp.built_fits(root)
        put(path, was)
        return gone and setup_stamp.passed(root) == 63

    check(setup_stamp.passed(root) == 0 and not setup_stamp.built_fits(root), 'window notes: without the notes nothing counts')
    window_both()
    check(setup_stamp.passed(root) == 63 and setup_stamp.built_fits(root), 'window notes: written for the source and the test program as they are, they count')
    check(window_changed(window_source, b'int x = 2;\n'), 'window notes: the installer source changed after the test program was built: the test may not start, and its pass does not count')
    check(window_changed(os.path.join(root, 'mod', 'src', 'release_kind.h'), b'// saves alone\n'), 'window notes: what the mod saves, which the screens go by, changed: the same')
    check(window_changed(payload, b'MZ another'), 'window notes: another mod in the installer: the same')
    check(window_changed(program, b'MZ a test program built later'), 'window notes: another test program in its place: a pass never stands for a program that did not run')
    check(window_changed(os.path.join(root, 'tools', 'test_setup_window.py'), b'# fewer checks\n'), 'window notes: the window test itself changed: the same')
    setup_stamp.write_passed('0' * 64, 63, root)
    check(setup_stamp.passed(root) == 0, 'window notes: a pass that stands for other source does not count')
    window_both()
    setup_stamp.forget(root)
    check(not os.path.exists(setup_stamp.built_note(root)) and not os.path.exists(setup_stamp.passed_note(root)) and setup_stamp.passed(root) == 0, 'window notes: before the test program is built anew, both notes go')
    check(setup_stamp.passed() > 0, "window notes: this project's window test passed on the source as it is now, in the test program built from it (%d checks)" % setup_stamp.passed())


class Answer:
    def __init__(self, code, said):
        self.returncode, self.stdout, self.stderr = code, said, ''


clean = os.path.join(m.BUILD, 'setup_test.exe')
there = os.path.exists(m.DEFENDER)
if there:
    check(m.defender(clean, 'x', lambda *a, **k: Answer(0, 'Scan starting...\nScan finished.\nScanning x found no threats.\n')) is True, 'Defender: "found no threats" with its code for that is a clean answer')
    check(stops(m.defender, clean, 'x', lambda *a, **k: Answer(2, 'Scan finished.\nScanning x found 1 threats.\nThreat information\n')), 'Defender: a threat stops the tool')
    check(m.defender(clean, 'x', lambda *a, **k: Answer(2, 'CmdTool: Failed with hr = 0x80508023. Check C:\\x\\MpCmdRun.log for more information\n')) is None, 'Defender: a scan that failed is not a clean answer')
    check(m.defender(clean, 'x', lambda *a, **k: Answer(0, '')) is None, 'Defender: its code alone, without its words, is not a clean answer')
    check(m.defender(clean, 'a file that is clean') is True, 'Defender: asked for real about a clean file of this project, it says that it found nothing')
keep, m.DEFENDER = m.DEFENDER, os.path.join(m.BUILD, 'no such program.exe')
check(m.defender(clean, 'a file, with Defender not there') is None, 'Defender: without Defender on the PC it is said that it was not asked')
m.DEFENDER = keep
check(stops(m.must_be_clean, None, 'x', ['--home']) and not stops(m.must_be_clean, True, 'x', ['--home']) and not stops(m.must_be_clean, None, 'x', ['--home', '--no-defender']),
      "Defender: for a file that leaves this PC only its clean answer goes on, or the switch that says so on purpose")

print('%s | %d checks, %d failed' % ('FAILED' if failed else 'ALL OK', checks, failed))
sys.exit(1 if failed else 0)
