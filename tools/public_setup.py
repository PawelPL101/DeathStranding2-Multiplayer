import hashlib, os, re, shutil, subprocess, sys

NAME = re.compile(r'(\d+)\.(\d+)\.(\d+)(?:-rc(\d+))?')
HOME = re.compile(r'(?<![\d.])(?:192\.168|10\.\d{1,3}|172\.(?:1[6-9]|2\d|3[01]))\.\d{1,3}\.\d{1,3}(?![\d.])')
KEPT = ('payload.bin', 'payload.txt', 'version.h', 'DS2-Coop-Setup.exe')


def only_public(args):
    other = [a for a in args if a not in ('--public', '--no-defender')]
    if other:
        sys.exit('--public goes with nothing but --no-defender (not with %s). It never writes to the Desktop. Nothing was built.' % ', '.join(other))


def saving_is_in(kind_source):
    said = re.findall(r'^constexpr bool kReleaseSavesAlone = (true|false);', kind_source, re.M)
    if said != ['true']:
        sys.exit('The release still blocks saving for somebody who plays alone (kReleaseSavesAlone in mod/src/release_kind.h). It must not be given to anybody. Nothing was built.')


def words_are_in(words_source):
    said = re.findall(r'^inline bool g_release_words = (true|false);', words_source, re.M)
    if said != ['true']:
        sys.exit('The sentences of the installer for everybody are not approved (g_release_words in installer/src/release_words.h). Without them nobody is told to choose Host or Join, or when a multiplayer game saves. Nothing was built.')


def version_of(build):
    m = NAME.fullmatch(build)
    if not m:
        sys.exit('The mod file is called "%s": that is no name of a version for everybody (1.0.0, 1.0.0-rc1). Nothing was packed.' % build)
    numbers = [int(m.group(i)) for i in (1, 2, 3)] + [int(m.group(4)) if m.group(4) else 1000]
    if max(numbers) > 65535:
        sys.exit('The numbers of "%s" are too large. Nothing was packed.' % build)
    return tuple(numbers)


def payload_text(build, built):
    return 'build=%s\r\nbuilt=%s\r\nkind=release\r\n' % (build, built)


def version_text(build):
    n = version_of(build)
    return '#define SETUP_VERSION_COMMAS %d,%d,%d,%d\n#define SETUP_VERSION_TEXT "%d.%d.%d.%d"\n#define SETUP_BUILD_NAME "%s"\n#define SETUP_RELEASE 1\n' % (n + n + (build,))


def own_addresses(ask=subprocess.check_output):
    said = ask(['powershell', '-NoProfile', '-Command', '(Get-NetIPAddress -AddressFamily IPv4 | ForEach-Object { $_.IPAddress }) -join [char]44'], text=True)
    found = [a for a in said.strip().split(',') if re.fullmatch(r'\d+(\.\d+){3}', a) and not a.startswith('127.')]
    if not found:
        sys.exit('The addresses of this PC could not be read, so the file could not be searched for them. Nothing was packed.')
    return found


def no_address(data, own, where):
    for text in (data.decode('latin-1'), data[::2].decode('latin-1'), data[1::2].decode('latin-1')):
        if HOME.search(text) or any(re.search(r'(?<![\d.])%s(?![\d.])' % re.escape(a), text) for a in own):
            sys.exit('%s holds a network address: it must not leave this PC like that. Nothing was packed.' % where)
    if re.search(rb'(?m)^(host|salt|name)=', data):
        sys.exit('%s names a host PC: it is not a file for everybody. Nothing was packed.' % where)


def looked_at(m, data, dll, note, own):
    m.nothing_personal(data, 'The finished file')
    no_address(data, own, 'The finished file')
    if dll not in data or note not in data:
        sys.exit('The file does not carry the built mod and its note byte for byte.')
    if '(test build)'.encode('utf-16-le') in data:
        sys.exit('The details of the file still call it a test build (installer/res/setup.rc).')
    if b'level="asInvoker"' not in data or b'requireAdministrator' in data:
        sys.exit('The file would ask for admin rights.')
    if m.PROGRAM_MARK not in data or m.PROGRAM_MARK in dll:
        sys.exit('The file does not carry the mark by which it knows its own uninstall.exe and get-log.exe (or the mod file carries it too).')


def main(m, args):
    only_public(args)
    out = os.path.join(m.DIST, 'public')
    m.clear_old(out)
    mod = m.mod_check.coop_path(os.path.join(m.ROOT, 'mod'))
    if not os.path.isfile(mod):
        sys.exit('The version for everybody is not built: python tools/mod_check.py. Nothing was packed.')
    saving_is_in(open(os.path.join(m.ROOT, 'mod', 'src', 'release_kind.h'), encoding='utf-8').read())
    words_are_in(open(os.path.join(m.ROOT, 'installer', 'src', 'release_words.h'), encoding='utf-8').read())
    tests = m.tested_mod()
    window = m.setup_stamp.passed()
    if not window:
        sys.exit('The window test has not passed on this source and this mod (python tools/make_setup.py --test, then python tools/test_setup_window.py). Nothing was built.')
    m.source_is_plain()
    names = m.names_agree()
    dll = open(mod, 'rb').read()
    tags = m.TAG.findall(dll)
    if m.MARKER not in dll or len({t[0] for t in tags}) != 1:
        sys.exit('The built mod file carries no marker or no build tag: it is not packed.')
    build, built = tags[0][0].decode(), tags[0][1].decode()
    version = version_text(build)
    own = own_addresses()
    m.nothing_personal(dll, 'The mod file'), no_address(dll, own, 'The mod file')
    left = m.mod_check.test_words(mod)
    if left:
        sys.exit('The mod file still holds %d texts of the tests. Nothing was packed.' % len(left))
    print('mod: %s, built %s, %d bytes; its %d checks passed on it; the window test passed on this installer source: %d checks' % (build, built, len(dll), tests, window))

    os.makedirs(m.BUILD, exist_ok=True)
    kept = {n: open(os.path.join(m.BUILD, n), 'rb').read() if os.path.isfile(os.path.join(m.BUILD, n)) else None for n in KEPT}
    made_zip = os.path.join(m.BUILD, 'DS2-Coop-Setup-public.zip')
    try:
        note = payload_text(build, built).encode()
        for name, data in (('payload.bin', dll), ('payload.txt', note), ('version.h', version.encode())):
            with open(os.path.join(m.BUILD, name), 'wb') as f:
                f.write(data)
        source = m.setup_stamp.source_hash()
        tester = m.make_part('test', 'setup_test.exe')
        print(m.run([tester]).splitlines()[-1])
        said = m.run([tester, '--payload', os.path.join(m.BUILD, 'payload.txt'), os.path.join(m.BUILD, 'payload.bin')]).strip()
        if said != 'payload fits, for everybody':
            sys.exit('The installer does not read this payload as the version for everybody (%s). Nothing was built.' % said)
        m.logs_agree(dll)
        exe = m.make_part('exe', 'DS2-Coop-Setup.exe')
        data = open(exe, 'rb').read()
        if m.setup_stamp.source_hash() != source or m.mod_check.passed() != tests or open(mod, 'rb').read() != dll:
            sys.exit('The installer source or the mod was changed while the file was being built. Nothing counts: run this again.')
        used, calls = m.check_imports(m.run(['cmd', '/c', '.\\build.bat', 'imports'], cwd=m.INST))
        looked_at(m, data, dll, note, own)
        print('one program under three names: %s; %d functions of Windows from exactly %d libraries; no address, no host, no folder path, no name of a user or PC; %d bytes' % (', '.join(names), len(calls), len(used), len(data)))
        m.must_be_clean(m.defender(exe, 'the finished file'), 'the finished file', args)
        zipped = m.make_zip(exe, made_zip)
        m.must_be_clean(m.defender(made_zip, 'the zip'), 'the zip', args)
        if open(made_zip, 'rb').read() != zipped or open(exe, 'rb').read() != data:
            sys.exit('The file or the zip was changed while it was being looked at. Nothing was copied out.')
        os.makedirs(out, exist_ok=True)
        out_exe, out_zip = os.path.join(out, m.SHIPS_AS), os.path.join(out, 'DS2-Coop-Setup.zip')
        shutil.copyfile(exe, out_exe), shutil.copyfile(made_zip, out_zip)
        if open(out_exe, 'rb').read() != data or open(out_zip, 'rb').read() != zipped:
            m.clear_old(out)
            sys.exit('The copies in dist/public are not the files that were made.')
        print('exe sha256:', hashlib.sha256(data).hexdigest().upper())
        print('zip sha256:', hashlib.sha256(zipped).hexdigest().upper())
        print('zip:', out_zip, len(zipped), 'bytes')
    finally:
        for name, data in kept.items():
            path = os.path.join(m.BUILD, name)
            if data is None:
                if os.path.exists(path):
                    os.remove(path)
            else:
                with open(path, 'wb') as f:
                    f.write(data)
        if os.path.exists(made_zip):
            os.remove(made_zip)
