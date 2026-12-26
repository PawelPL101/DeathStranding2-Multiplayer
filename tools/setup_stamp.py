import hashlib, os

ROOT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))


def build_dir(root=ROOT):
    return os.path.join(root, 'installer', 'build')


def built_note(root=ROOT):
    return os.path.join(build_dir(root), 'window-test-built.txt')


def passed_note(root=ROOT):
    return os.path.join(build_dir(root), 'window-test-passed.txt')


def test_program(root=ROOT):
    return os.path.join(build_dir(root), 'setup_hooks.exe')


def source_hash(root=ROOT):
    files = [os.path.join(root, 'installer', 'build.bat'), os.path.join(root, 'mod', 'src', 'known_game.h'), os.path.join(root, 'mod', 'src', 'release_kind.h'), os.path.join(build_dir(root), 'payload.bin'),
             os.path.join(root, 'tools', 'test_setup_window.py'), os.path.join(root, 'tools', 'setup_stamp.py')]
    for folder in ('src', 'res', 'tests'):
        top = os.path.join(root, 'installer', folder)
        files += [os.path.join(top, name) for name in sorted(os.listdir(top))]
    h = hashlib.sha256()
    for path in files:
        data = open(path, 'rb').read()
        h.update(os.path.relpath(path, root).replace('\\', '/').encode() + b'\0' + str(len(data)).encode() + b'\0' + data)
    return h.hexdigest()


def file_sha(path):
    return hashlib.sha256(open(path, 'rb').read()).hexdigest() if os.path.isfile(path) else ''


def note(path):
    if not os.path.isfile(path):
        return {}
    return dict(line.split(' ', 1) for line in open(path).read().splitlines() if ' ' in line)


def forget(root=ROOT):
    for path in (built_note(root), passed_note(root)):
        if os.path.exists(path):
            os.remove(path)


def write_built(source, root=ROOT):
    with open(built_note(root), 'w') as f:
        f.write('source %s\nprogram %s\n' % (source, file_sha(test_program(root))))


def built_fits(root=ROOT):
    said = note(built_note(root))
    return bool(said) and said.get('source') == source_hash(root) and said.get('program') == file_sha(test_program(root)) != ''


def write_passed(source, checks, root=ROOT):
    with open(passed_note(root), 'w') as f:
        f.write('source %s\nprogram %s\nchecks %d\n' % (source, file_sha(test_program(root)), checks))


def passed(root=ROOT):
    said = note(passed_note(root))
    fits = said and built_fits(root) and said.get('source') == source_hash(root) and said.get('program') == file_sha(test_program(root))
    return int(said['checks']) if fits and said.get('checks', '').isdigit() else 0
