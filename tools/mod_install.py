import argparse
import hashlib
import os
import re
import shutil
import subprocess
import sys
import winreg

ROOT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
BUILDS = {'release': os.path.join(ROOT, 'mod', 'build', 'release', 'winhttp.dll'),
          'test-unknown': os.path.join(ROOT, 'mod', 'build', 'test-unknown', 'winhttp.dll'),
          'test-echo': os.path.join(ROOT, 'mod', 'build', 'test-echo', 'winhttp.dll')}
MARKER = b'DS2COOP-PROXY-MARKER-1'
TEST_MARKER = b'TEST BUILD: pretending this game version is unknown.'
ECHO_MARKER = b'TEST BUILD: echo Sam.'
APP_ID = '3280350'


def steam_game_dir():
    with winreg.OpenKey(winreg.HKEY_CURRENT_USER, r'Software\Valve\Steam') as k:
        steam = winreg.QueryValueEx(k, 'SteamPath')[0]
    with open(os.path.join(steam, 'steamapps', 'libraryfolders.vdf'), encoding='utf-8') as f:
        vdf = f.read()
    owners = []
    for m in re.finditer(r'"path"\s+"([^"]+)"(.*?)"apps"\s*\{([^}]*)\}', vdf, re.S):
        if re.search(r'"%s"' % APP_ID, m.group(3)):
            owners.append(m.group(1).replace('\\\\', '\\'))
    owners = list(dict.fromkeys(os.path.normcase(os.path.normpath(o)) for o in owners))
    if len(owners) > 1:
        raise FileNotFoundError(f'more than one Steam library claims DS2: {owners}; pass --game-dir')
    for lib in owners:
        acf = os.path.join(lib, 'steamapps', f'appmanifest_{APP_ID}.acf')
        if os.path.exists(acf):
            with open(acf, encoding='utf-8') as f:
                m = re.search(r'"installdir"\s+"([^"]+)"', f.read())
            if m:
                return os.path.join(lib, 'steamapps', 'common', m.group(1))
    raise FileNotFoundError('DS2 (app 3280350) not found in Steam\'s library list; pass --game-dir')


def game_running():
    r = subprocess.run(['tasklist', '/FI', 'IMAGENAME eq DS2.exe', '/FO', 'CSV', '/NH'], capture_output=True)
    if r.returncode != 0:
        return None
    return b'"ds2.exe"' in r.stdout.lower()


def sha256(path):
    h = hashlib.sha256()
    with open(path, 'rb') as f:
        for chunk in iter(lambda: f.read(1 << 20), b''):
            h.update(chunk)
    return h.hexdigest().upper()


def describe(path):
    if not os.path.exists(path):
        return 'absent', None
    data = open(path, 'rb').read()
    if MARKER not in data:
        return 'FOREIGN (not ours, will not be touched)', None
    kind = ('ours, test-unknown build' if TEST_MARKER in data else
            'ours, ECHO TEST build (blocks all saving)' if ECHO_MARKER in data else 'ours, normal build')
    return kind, sha256(path)


def coop_note(game):
    path = os.path.join(game, 'ds2coop', 'coop.txt')
    if not os.path.exists(path):
        return 'coop.txt: not there. The mod runs the one-PC test (F5 adds a copy of your own Sam) and calls nobody.'
    try:
        said = [line.split() for line in open(path, encoding='ascii', errors='replace').read().splitlines()
                if line.strip() and not line.strip().startswith('#')]
    except OSError as e:
        return f'coop.txt: there, but it could not be read ({e.__class__.__name__}). The mod will say in its log how it reads it.'
    words = said[0] if len(said) == 1 else []
    role = words[0].lower() if words else ''
    named = len(words) == 2 and re.fullmatch(r'\d{1,3}(\.\d{1,3}){3}', words[1]) is not None
    if role == 'host' and len(words) == 1:
        what = 'host: this PC waits for the other PC (any PC of the home network)'
    elif role == 'host' and named:
        what = 'host: this PC waits for the other PC named in it'
    elif role == 'join' and named:
        what = 'join: this PC calls the PC named in it'
    else:
        what = 'not understood by this tool; the mod says in its log how it reads it'
    return (f'coop.txt: THERE ({what}). The mod runs in two-PC mode: no copy of your own Sam, F5 does nothing. '
            f'For the one-PC test delete {path}')


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('action', choices=['status', 'install', 'uninstall'])
    ap.add_argument('--test-unknown', action='store_true')
    ap.add_argument('--test-echo', action='store_true')
    ap.add_argument('--game-dir')
    args = ap.parse_args()

    game = args.game_dir or steam_game_dir()
    exe = os.path.join(game, 'DS2.exe')
    if not os.path.exists(exe):
        print(f'STOP: no DS2.exe in {game}')
        return 2
    dst = os.path.join(game, 'winhttp.dll')
    kind, digest = describe(dst)
    print(f'game folder: {game}')
    print(f'winhttp.dll there: {kind}' + (f' sha256 {digest[:16]}...' if digest else ''))

    print(coop_note(game))
    if args.action == 'status':
        log = os.path.join(game, 'ds2coop', 'ds2coop.log')
        if os.path.exists(log):
            print(f'--- {log}')
            print(open(log, encoding='utf-8', errors='replace').read().rstrip())
        return 0

    running = game_running()
    if running is None:
        print('STOP: could not tell whether DS2 is running. Nothing changed.')
        return 2
    if running:
        print('STOP: DS2 is running. Close the game first.')
        return 2
    if kind.startswith('FOREIGN'):
        print('STOP: that winhttp.dll belongs to something else. Nothing changed.')
        return 2

    tmp = dst + '.ds2coop-new'
    if args.action == 'uninstall':
        if os.path.exists(tmp) and MARKER in open(tmp, 'rb').read():
            os.remove(tmp)
            print(f'Removed leftover {tmp}')
        if kind == 'absent':
            print('Nothing to remove.')
            return 0
        os.remove(dst)
        print(f'Removed {dst}. The game is back to plain DS2. (Logs and a coop.txt, if there is one, are kept in {os.path.join(game, "ds2coop")})')
        return 0

    src = BUILDS['test-unknown' if args.test_unknown else 'test-echo' if args.test_echo else 'release']
    if not os.path.exists(src) or MARKER not in open(src, 'rb').read():
        print(f'STOP: build missing or not ours: {src}. Run mod\\build.bat first.')
        return 2
    if os.path.exists(tmp) and MARKER not in open(tmp, 'rb').read():
        print(f'STOP: {tmp} exists and is not ours. Nothing changed.')
        return 2
    try:
        shutil.copyfile(src, tmp)
        os.replace(tmp, dst)
    except OSError as e:
        if os.path.exists(tmp):
            os.remove(tmp)
        print(f'STOP: install failed ({e}). winhttp.dll there is now: {describe(dst)[0]}')
        return 2
    kind, digest = describe(dst)
    want = sha256(src)
    if digest != want:
        print(f'STOP: installed file does not match the build (now: {kind}). Run uninstall and try again.')
        return 2
    print(f'Installed {os.path.basename(os.path.dirname(src))} build -> {dst}')
    print(f'now: {kind}, sha256 {digest[:16]}... matches the build')
    return 0


if __name__ == '__main__':
    sys.exit(main())
