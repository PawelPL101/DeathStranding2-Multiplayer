import hashlib, os, re, subprocess, sys, time

ROOT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
MOD = os.path.join(ROOT, 'mod')


def tree_hash(mod, parts):
    files = []
    for part in parts:
        path = os.path.join(mod, part)
        files += [os.path.join(path, name) for name in sorted(os.listdir(path))] if os.path.isdir(path) else [path]
    h = hashlib.sha256()
    for path in files:
        data = open(path, 'rb').read()
        h.update(os.path.relpath(path, mod).replace('\\', '/').encode() + b'\0' + str(len(data)).encode() + b'\0' + data)
    return h.hexdigest()


def source_hash(mod=MOD):
    return tree_hash(mod, ('build.bat', 'src'))


def tests_hash(mod=MOD):
    return tree_hash(mod, ('tests',))


def dll_path(mod=MOD):
    return os.path.join(mod, 'build', 'test-echo', 'winhttp.dll')


def coop_path(mod=MOD):
    return os.path.join(mod, 'build', 'release-coop', 'winhttp.dll')


TEST_WORDS = (r'echo-test', r'\bF[5679]\b', r'one-PC', r'test build', r'(says|plays) alone', r'copy of my own Sam', r'test switched', r'brother', r'enemies\.txt', r'title-menu\.txt',
              r'both ends on this PC')


def test_words(path):
    import struct
    b = open(path, 'rb').read()
    pe = struct.unpack_from('<I', b, 0x3C)[0]
    first = pe + 24 + struct.unpack_from('<H', b, pe + 20)[0]
    found = []
    for i in range(struct.unpack_from('<H', b, pe + 6)[0]):
        name, _, _, size, start = struct.unpack_from('<8sIIII', b, first + i * 40)
        if name.rstrip(b'\0') not in (b'.rdata', b'.data'):
            continue
        part = b[start:start + size]
        texts = [m.group().decode() for m in re.finditer(rb'[\x20-\x7E\r\n\t]{6,}', part)] + [m.group()[::2].decode() for m in re.finditer(rb'(?:[\x20-\x7E]\0){6,}', part)]
        found += [t for t in texts if any(re.search(w, t, re.I) for w in TEST_WORDS)]
    return found


LITERAL = r'"(?:[^"\\\n]|\\.)*"'


def log_texts(src):
    found = []
    for name in sorted(os.listdir(src)):
        if name.endswith(('.h', '.cpp')):
            code = open(os.path.join(src, name), encoding='utf-8', errors='replace').read()
            for m in re.finditer(r'\b(?:Event|Log|log|g_log_now)\((?:\w+ \? )?((?:%s\s*)+)(?::\s*(%s))?' % (LITERAL, LITERAL), code):
                found += [(name, ''.join(x[1:-1] for x in re.findall(LITERAL, part))) for part in m.groups() if part]
    return found


PLACE = re.compile(r'%-?\d*\.\d+l?f,? %-?\d*\.\d+l?f|(region|facility|area) %')


def short_log_faults(src):
    rules = open(os.path.join(src, 'log_level.h'), encoding='utf-8').read()
    table = re.search(r'kLogKept\[\] = \{(.*?)\n\};', rules, re.S)
    parts = re.search(r'kLogOff\[\] = \{(.*?)\};', rules, re.S)
    if not table or not parts:
        return ['log_level.h does not say its rules in a form this tool reads']
    starts, later = [], set()
    for line in table.group(1).splitlines():
        code, _, remark = line.partition('//')
        names = re.findall(r'\{"([^"]*)", (?:true|false)\}', code)
        starts += names
        later |= set(names) if 'not in this source yet' in remark else set()
    off = re.findall(r'"([^"]*)"', parts.group(1))
    wrong, used = [], set()
    for name, text in log_texts(src):
        plain = text.replace('echo Sam', 'his Sam').replace('THE ECHO', 'HIS SAM')
        first = [] if ' | ' in plain else [s for s in starts if (plain == s if '%' in s else plain.startswith(s))][:1]
        kept = first or (' | ' not in plain and 'OFF' not in plain and any(o in plain for o in off))
        used |= set(first)
        if kept and PLACE.search(plain):
            wrong.append('the short log would write a place: %s: %s' % (name, text[:140]))
    wrong += ['the short log has a rule for "%s", and no log text begins so any more' % s for s in starts if s not in used and s not in later]
    return wrong


def writes_short(mod=MOD):
    import shutil, tempfile
    said = {}
    for kind, dll in (('test', dll_path(mod)), ('release', coop_path(mod))):
        with tempfile.TemporaryDirectory(prefix='ds2coop-short-') as top:
            shutil.copyfile(os.path.join(mod, 'build', 'fake', 'DS2.exe'), os.path.join(top, 'DS2.exe')), shutil.copyfile(dll, os.path.join(top, 'winhttp.dll'))
            ended = subprocess.run([os.path.join(top, 'DS2.exe')], cwd=top, capture_output=True, timeout=120).returncode
            log = os.path.join(top, 'ds2coop', 'ds2coop.log')
            said[kind] = open(log, encoding='utf-8').read() if not ended and os.path.isfile(log) else ''
    everywhere = all(all(w in text for w in ('ds2coop phase', 'game exe: DS2.exe', 'UNKNOWN game version', 'Mod switched off')) for text in said.values())
    return everywhere and 'mod dll:' in said['test'] and 'mod dll:' not in said['release'] and '\n\n' not in said['release']


def file_sha(path):
    return hashlib.sha256(open(path, 'rb').read()).hexdigest() if os.path.isfile(path) else ''


def note(path):
    if not os.path.isfile(path):
        return {}
    return dict(line.split(' ', 1) for line in open(path).read().splitlines() if ' ' in line)


def built_note(mod=MOD):
    return os.path.join(mod, 'build', 'built-from.txt')


def passed_note(mod=MOD):
    return os.path.join(mod, 'build', 'tests-passed.txt')


def write_built(source, mod=MOD):
    with open(built_note(mod), 'w') as f:
        f.write('source %s\ndll %s\ncoop %s\n' % (source, file_sha(dll_path(mod)), file_sha(coop_path(mod))))


def built_fits(mod=MOD):
    said = note(built_note(mod))
    return bool(said) and said.get('coop', '') == file_sha(coop_path(mod)) and said.get('source') == source_hash(mod) and said.get('dll') == file_sha(dll_path(mod)) != ''


def write_passed(source, tests, checks, mod=MOD):
    with open(passed_note(mod), 'w') as f:
        f.write('source %s\ntests %s\ndll %s\nchecks %d\ncoop %s\n' % (source, tests, file_sha(dll_path(mod)), checks, file_sha(coop_path(mod))))


def passed(mod=MOD):
    said, built = note(passed_note(mod)), note(built_note(mod))
    fits = (said and built_fits(mod) and said.get('source') == source_hash(mod) and said.get('tests') == tests_hash(mod) and said.get('coop', '') == file_sha(coop_path(mod)) and
            said.get('dll') == file_sha(dll_path(mod)) == built.get('dll'))
    return int(said.get('checks', '0')) if fits and said.get('checks', '').isdigit() else 0


def compiler():
    where = os.path.join(os.environ['ProgramFiles(x86)'], 'Microsoft Visual Studio', 'Installer', 'vswhere.exe')
    vs = subprocess.check_output([where, '-latest', '-products', '*', '-requires', 'Microsoft.VisualStudio.Component.VC.Tools.x86.x64', '-property', 'installationPath'], text=True).strip()
    if not vs:
        sys.exit('No Visual Studio C++ tools found.')
    said = subprocess.check_output('cmd /c ""%s\\VC\\Auxiliary\\Build\\vcvars64.bat" >nul && set"' % vs, text=True, stderr=subprocess.DEVNULL)
    return dict(line.split('=', 1) for line in said.splitlines() if '=' in line)


def build_lines(mod=MOD):
    text = open(os.path.join(mod, 'build.bat')).read()
    flags = dict(re.findall(r'set "(CFLAGS|LFLAGS)=(.*)"', text))
    lines = []
    for line in text.splitlines():
        if not line.startswith('cl '):
            continue
        line = line.split(' || ')[0]
        for name, value in flags.items():
            line = line.replace('%' + name + '%', value)
        made = re.search(r'/Fe:(\S+)', line)
        if '%' in line or not made:
            sys.exit('mod/build.bat has a compiler line this tool cannot read: ' + line[:120])
        lines.append((line, made.group(1)))
    return lines


def build(lines, mod=MOD):
    env = compiler()
    for folder in ('release', 'test-unknown', 'test-echo', 'obj', 'obj/echo', 'obj/coop', 'fake', 'release-coop', 'release-test'):
        os.makedirs(os.path.join(mod, 'build', folder), exist_ok=True)
    for _, made in lines:
        if os.path.exists(os.path.join(mod, made)):
            os.remove(os.path.join(mod, made))
    running = [subprocess.Popen('cmd /c ' + line, cwd=mod, env=env, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, errors='replace') for line, _ in lines]
    said = [p.communicate()[0] for p in running]
    for (line, made), p, text in zip(lines, running, said):
        if p.returncode or not os.path.isfile(os.path.join(mod, made)):
            for _, other in lines:
                if os.path.exists(os.path.join(mod, other)):
                    os.remove(os.path.join(mod, other))
            sys.exit('FAILED to build %s\n%s' % (made, '\n'.join(l for l in text.splitlines() if 'error' in l or 'warning' in l)[:3000] or text[-1500:]))


def game_file(args):
    if '--game' in args:
        return args[args.index('--game') + 1]
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
    import mod_install
    return os.path.join(mod_install.steam_game_dir(), 'DS2.exe')


def main():
    args = sys.argv[1:]
    game = game_file(args)
    if not os.path.isfile(game):
        sys.exit('The real DS2.exe was not found (%s): the tests need it. Nothing was built.' % game)
    t0 = time.time()
    for old in (passed_note(),):
        if os.path.exists(old):
            os.remove(old)
    source, tests = source_hash(), tests_hash()
    lines = build_lines()
    is_test = lambda made: os.path.basename(made).lower() == 'hook_test.exe'
    whole = '--again' in args or not built_fits() or not all(os.path.isfile(os.path.join(MOD, made)) for _, made in lines)
    if whole:
        if os.path.exists(built_note()):
            os.remove(built_note())
        build(lines)
        fake = os.path.join(MOD, 'build', 'fake')
        with open(os.path.join(fake, 'DS2.exe'), 'rb') as a, open(os.path.join(fake, 'other.exe'), 'wb') as b:
            b.write(a.read())
        if source_hash() != source:
            sys.exit('The mod source was changed while it was being built. Nothing counts: run this again.')
        write_built(source)
    else:
        build([l for l in lines if is_test(l[1])])
    t1 = time.time()
    was = file_sha(dll_path())
    r = subprocess.run([os.path.join(MOD, 'build', 'fake', 'hook_test.exe'), game], cwd=ROOT, capture_output=True, text=True, errors='replace')
    said = (r.stdout + r.stderr).splitlines()
    c = subprocess.run([os.path.join(MOD, 'build', 'release-test', 'hook_test.exe'), game], cwd=ROOT, capture_output=True, text=True, errors='replace')
    coop = (c.stdout + c.stderr).splitlines()
    coop.append('%s  release: its own tests ran to the end (exit %d, last line: %s)' % ('ok  ' if c.returncode == 0 and coop and coop[-1].strip() == 'ALL OK' else 'FAIL', c.returncode, coop[-1].strip() if coop else 'none'))
    left, there = test_words(coop_path()), test_words(dll_path())
    coop += ['      ' + t[:200].replace('\n', ' ') for t in left[:20]]
    coop.append('%s  release: the finished file holds no text of the tests (%d found)' % ('FAIL' if left else 'ok  ', len(left)))
    coop.append("%s  release: the same search finds them in the test build's file (%d), so it is not blind" % ('ok  ' if len(there) >= 10 else 'FAIL', len(there)))
    wrong = short_log_faults(os.path.join(MOD, 'src'))
    coop += ['      ' + w for w in wrong[:20]]
    coop.append('%s  release: no log text that the short log keeps holds a place, and every rule of it still fits a text (%d wrong)' % ('FAIL' if wrong else 'ok  ', len(wrong)))
    coop.append('%s  release: the finished file writes the short log in the pretend game, and the test build the long one' % ('ok  ' if writes_short() else 'FAIL'))
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
    import check_hooks
    told = []
    clean = check_hooks.check(game, os.path.join(MOD, 'src'), told.append)
    coop += ['      ' + w for w in told[:20]]
    coop.append('%s  hooks: the bytes each one moves can be moved (%s)' % ('ok  ' if clean else 'FAIL', told[-1] if told else 'nothing said'))
    coop.append('%s  hooks: the same look finds places of the game that can not' % ('ok  ' if check_hooks.finds_bad(game) else 'FAIL'))
    said = ['---- the version for everybody (build/release-test, build/release-coop)'] + [('release | ' + x if x.strip() == 'ALL OK' else x) for x in coop] + ['---- the test build'] + said
    with open(os.path.join(MOD, 'build', 'tests.log'), 'w', errors='replace') as f:
        f.write('\n'.join(said) + '\n')
    count = sum(line.startswith('ok') for line in said)
    bad = [line for line in said if line.startswith(('FAIL', 'NOT'))]
    fine = r.returncode == 0 and bool(said) and said[-1].strip() == 'ALL OK' and not bad and count > 0
    if bad and said[-1].strip() == 'ALL OK':
        said.append('%d FAILED in the version for everybody' % len(bad))
    print('%s %.0f s | tests %.0f s | exit %d | %s | %d checks' % ('mod built anew' if whole else 'mod file kept, test program built anew', t1 - t0, time.time() - t1,
                                                              r.returncode, said[-1].strip() if said else 'no output', count))
    for at, line in enumerate(said):
        if line.startswith(('FAIL', 'NOT')):
            print(line[:240])
            for more in said[at - 1:at] if at and said[at - 1].startswith('      ') else []:
                print(more[:240])
    if not fine:
        sys.exit(1)
    if (source_hash(), tests_hash(), file_sha(dll_path())) != (source, tests, was) or not built_fits():
        sys.exit('The source, the tests or the mod file changed while the tests ran. Nothing counts: run this again.')
    write_passed(source, tests, count)
    print('mod file sha256 %s; its tests passed on the source as it is now' % was.upper()[:16])


if __name__ == '__main__':
    main()
