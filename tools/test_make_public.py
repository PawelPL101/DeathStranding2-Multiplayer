import contextlib, io, os, re, sys, tempfile, zipfile
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import make_setup as m, public_setup as pub

checks = failed = 0
OWN = '203.0.113.77'
REAL_ROOT = m.ROOT


def check(ok, what):
    global checks, failed
    checks, failed = checks + 1, failed + (not ok)
    print(('ok    ' if ok else 'FAIL  ') + what)


def wide(text):
    return text.encode('utf-16-le')


class Pc:
    def __init__(self, top, build='1.0.0-rc1'):
        self.top, self.args, self.answers, self.calls = top, ['--public'], [True, True], []
        self.dll = b'MZ mod ' + m.MARKER + b'\0DS2COOP-BUILD:%s|Jan  9 2027 12:00:00|\0' % build.encode() + bytes(range(256)) * 40
        self.words, self.test_alone = 'true', 'false'
        self.alone, self.tests, self.window, self.left, self.said, self.extra, self.level, self.after_exe = 'true', 4800, 60, [], 'payload fits, for everybody', b'', b'asInvoker', None
        self.old = {'payload.bin': b'the test build', 'payload.txt': b'build=echo-test-1\r\nhost=192.168.10.31\r\n', 'version.h': b'old', 'DS2-Coop-Setup.exe': b'old exe'}
        for folder in ('mod/src', 'mod/build/release-coop', 'installer/build', 'installer/src', 'dist/public'):
            os.makedirs(os.path.join(top, folder))
        for name, data in self.old.items():
            self.put('installer/build/' + name, data)
        self.put('dist/setup.exe', b'the file for the two PCs'), self.put('dist/public/setup.exe', b'an older one')
        self.put('installer/src/a.h', b'int a;\n')

    def put(self, name, data):
        with open(os.path.join(self.top, name), 'wb') as f:
            f.write(data)

    def get(self, name):
        path = os.path.join(self.top, name)
        return open(path, 'rb').read() if os.path.isfile(path) else None

    def make_part(self, what, made):
        path = os.path.join(m.BUILD, made)
        payload = self.get('installer/build/payload.txt')
        self.calls.append((what, payload, self.get('installer/build/version.h')))
        with open(path, 'wb') as f:
            f.write(b'MZ setup level="' + self.level + b'" ' + m.PROGRAM_MARK + self.get('installer/build/payload.bin') + payload + self.extra if what == 'exe' else b'tester')
        if what == 'exe' and self.after_exe:
            self.after_exe()
        return path

    def go(self):
        self.put('mod/src/release_kind.h', b'// kReleaseSavesAlone = true\nconstexpr bool kReleaseSavesAlone = %s;\nconstexpr bool kTestSavesAlone = %s;\n' % (self.alone.encode(), self.test_alone.encode()))
        self.put('installer/src/release_words.h', b'// g_release_words = true\ninline bool g_release_words = %s;\n' % self.words.encode())
        if self.dll is not None:
            self.put('mod/build/release-coop/winhttp.dll', self.dll)
        imports = lambda cmd, cwd=None, quiet=True: self.said + '\n' if '--payload' in cmd else 'ALL OK\n'
        puts = {(m, 'ROOT'): self.top, (m, 'INST'): os.path.join(self.top, 'installer'), (m, 'BUILD'): os.path.join(self.top, 'installer', 'build'), (m, 'DIST'): os.path.join(self.top, 'dist'),
                (m, 'run'): imports, (m, 'make_part'): self.make_part, (m, 'logs_agree'): lambda dll: None, (m, 'names_agree'): lambda: ('setup.exe', 'uninstall.exe', 'get-log.exe'),
                (m, 'check_imports'): lambda text: (['kernel32.dll'], ['CreateFileW']), (m, 'defender'): lambda path, what: self.answers.pop(0),
                (m.mod_check, 'passed'): lambda: self.tests, (m.mod_check, 'test_words'): lambda path: self.left, (m.setup_stamp, 'passed'): lambda: self.window,
                (m.setup_stamp, 'source_hash'): lambda: 'same', (pub, 'own_addresses'): lambda: [OWN]}
        was = {k: getattr(*k) for k in puts}
        argv, out, said = sys.argv, io.StringIO(), ''
        try:
            for k, v in puts.items():
                setattr(*k, v)
            sys.argv = ['make_setup.py'] + self.args
            with contextlib.redirect_stdout(out):
                m.main()
        except SystemExit as e:
            said = str(e.code)
        finally:
            sys.argv = argv
            for k, v in was.items():
                setattr(*k, v)
        return said, out.getvalue()

    def as_before(self):
        return all(self.get('installer/build/' + n) == d for n, d in self.old.items()) and self.get('dist/setup.exe') == b'the file for the two PCs' and self.get('installer/build/DS2-Coop-Setup-public.zip') is None


def one(change=None, **more):
    with tempfile.TemporaryDirectory(prefix='ds2coop-public-') as top:
        pc = Pc(top, **more)
        if change:
            change(pc)
        said, out = pc.go()
        return pc, said, out, pc.as_before(), sorted(os.listdir(os.path.join(top, 'dist', 'public'))), pc.get('dist/public/setup.exe'), pc.get('dist/public/DS2-Coop-Setup.zip')


pc, said, out, before, files, exe, zipped = one()
note = b'build=1.0.0-rc1\r\nbuilt=Jan  9 2027 12:00:00\r\nkind=release\r\n'
check(not said and files == ['DS2-Coop-Setup.zip', 'setup.exe'] and pc.dll in exe and note in exe, 'with everything in order the file and its zip are in dist/public, with the version for everybody in it')
check(zipped is not None and zipfile.ZipFile(io.BytesIO(zipped)).namelist() == ['setup.exe', 'README.txt', 'credits.txt'] and zipfile.ZipFile(io.BytesIO(zipped)).read('setup.exe') == exe, 'the zip holds exactly that file and the credits')
check(all(p == note and b'SETUP_RELEASE 1' in v and b'"1.0.0.1"' in v for _, p, v in pc.calls) and len(pc.calls) == 2, 'its payload names no host, no salt and no PC, and its version number is the one of its name')
check(before, 'what the test build left in installer/build and in dist is byte for byte as before')
check(OWN not in out and '192.168' not in out and len(re.findall(r'sha256: [0-9A-F]{64}', out)) == 2, 'what it prints holds no address; it prints the two check sums')


def stops(what, word, change=None, **more):
    pc, said, out, before, files, exe, zipped = one(change, **more)
    ok = word in said and before and not files and OWN not in said + out
    if not ok:
        print('      said "%s", as before %s, files %s' % (said[:200], before, files))
    check(ok, 'stops, puts everything back and leaves no file: ' + what)


def put(**values):
    return lambda pc: [setattr(pc, k, v) for k, v in values.items()]


stops('the release still blocks saving for somebody who plays alone', 'blocks saving', put(alone='false'))
stops('nothing says whether saving is in', 'blocks saving', put(alone='maybe'))
stops('only the test build saves for somebody alone', 'blocks saving', put(alone='false', test_alone='true'))
stops('the words of its installer are not approved', 'not approved', put(words='false'))
stops('nothing says whether the words are approved', 'not approved', put(words='maybe'))
stops('the version for everybody is not built', 'is not built', put(dll=None))
stops('the tests have not passed on this mod file', 'tests have not passed', put(tests=0))
stops('the window test has not passed on this installer', 'window test has not passed', put(window=0))
stops('it is a test build', 'no name of a version for everybody', build='echo-test-49')
stops('a name that is no version', 'no name of a version for everybody', build='1.0')
stops('a number that Windows cannot show', 'too large', build='1.70000.0')
stops('a text of the tests is in the mod file', 'texts of the tests', put(left=['Ctrl+Shift+F9']))
stops('no build tag in the mod file', 'no build tag', put(dll=b'MZ ' + m.MARKER))
stops('the installer reads the payload as something else', 'does not read this payload', put(said='payload fits, host 1, named 1, address changed 0'))
for form, how in ((str.encode, 'as plain text'), (wide, 'as Windows text'), (lambda t: b'x' + wide(t), 'as Windows text at an odd place')):
    stops('an address of this PC in the mod file, ' + how, 'network address', lambda pc, f=form: setattr(pc, 'dll', pc.dll + b' ' + f(' ' + OWN + ' ')))
    stops('an address of a home in the finished file, ' + how, 'network address', put(extra=form(' 192.168.10.31 ')))
stops('a host in the finished file', 'names a host PC', put(extra=b'\nhost=somebody\n'))
stops('a folder path of this PC in the finished file', 'must not leave this PC', put(extra=b' C:\\Users\\somebody\\x '))
stops('its details call it a test build', 'still call it a test build', put(extra=wide('Setup (test build)')))
stops('it would ask for admin rights', 'admin rights', put(level=b'requireAdministrator'))
stops('Defender did not answer about the file', 'did not say', put(answers=[None, True]))
stops('Defender did not answer about the zip', 'did not say', put(answers=[True, None]))
stops('the mod changed while it was being built', 'changed while', lambda pc: setattr(pc, 'after_exe', lambda: pc.put('mod/build/release-coop/winhttp.dll', b'another')))
for more in ('--test', '--home', '--desktop', '--dekstop'):
    pc, said, out, before, files, exe, zipped = one(put(args=['--public', more]))
    check('goes with nothing but' in said and before and exe == b'an older one' and not pc.calls, 'stops before anything is touched: --public together with ' + more)

pc, said, out, before, files, exe, zipped = one(put(answers=[None, None], args=['--public', '--no-defender']))
check(not said and before and len(files) == 2 and out.count('GOING ON WITHOUT') == 2, '--no-defender goes on, and says so')
pc, said, out, before, files, exe, zipped = one(build='1.0.0')
check(not said and pub.version_of('1.0.0') == (1, 0, 0, 1000) > pub.version_of('1.0.0-rc9') == (1, 0, 0, 9) and pub.version_of('1.0.1-rc1') > pub.version_of('1.0.0'), 'the finished version is newer for Windows than each of its candidates, and older than the next')
ok = True
for text in ('1.10.89.0', '110.0.0.1', '10.0.0.1234', '8.8.8.8', '1.0.0.1000', '172.32.0.1', '2203.0.113.77', '203.0.113.771'):
    try:
        pub.no_address(b'x ' + text.encode() + b' x', [OWN], 'x')
    except SystemExit:
        ok = False
        print('      taken for an address: ' + text)
check(ok, 'the version of the game and other numbers with dots are not taken for a home address')
stopped = 0
for answer in ('', '127.0.0.1\r\n', 'nonsense'):
    try:
        pub.own_addresses(lambda *a, **k: answer)
    except SystemExit as e:
        stopped += 'could not be read' in str(e.code)
check(stopped == 3 and pub.own_addresses(lambda *a, **k: '127.0.0.1,198.51.100.4,%s\r\n' % OWN) == ['198.51.100.4', OWN], 'when this PC\'s addresses cannot be read it stops: not looked for is not clean')
root = REAL_ROOT
kind = open(os.path.join(root, 'mod', 'src', 'release_kind.h'), encoding='utf-8').read()
words = open(os.path.join(root, 'installer', 'src', 'release_words.h'), encoding='utf-8').read()
check(len(re.findall(r'^inline bool g_release_words = (?:true|false);', words, re.M)) == 1, 'the real release_words.h says whether the words are approved, in the form this tool reads')
check(len(re.findall(r'^constexpr bool kReleaseSavesAlone = (?:true|false);', kind, re.M)) == 1, 'the real release_kind.h says whether saving is in, in the form this tool reads')
check('#ifdef SETUP_RELEASE' in open(os.path.join(root, 'installer', 'res', 'setup.rc'), encoding='utf-8').read(), 'the real setup.rc knows the version for everybody')
print('%s | %d checks, %d failed' % ('FAILED' if failed else 'ALL OK', checks, failed))
sys.exit(1 if failed else 0)
