import copy, ctypes, os, re, shutil, struct, subprocess, sys, time
import zlib
from ctypes import wintypes
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import setup_stamp

ROOT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
BUILD = os.path.join(ROOT, 'installer', 'build')
EXE = os.path.join(BUILD, 'setup_hooks.exe')
PAYLOAD = open(os.path.join(BUILD, 'payload.bin'), 'rb').read()
PROGRAM = open(EXE, 'rb').read() if os.path.exists(EXE) else b''
OLDER_PROGRAM = PROGRAM + b'an earlier build of this program'
SHOTS = os.path.join(BUILD, 'window-test')
GAME = 'DEATH STRANDING 2 - ON THE BEACH'
CLASS, REAL_CLASS = 'DS2CoopSetupTestWindow', 'DS2CoopSetupWindow'
LOG_CLASS = 'DS2CoopSetupTestLogWindow'
REAL_MARK = 'Local\\DS2CoopSetup.OneWindow'
user32 = ctypes.WinDLL('user32', use_last_error=True)
kernel32 = ctypes.WinDLL('kernel32', use_last_error=True)
user32.FindWindowW.restype = wintypes.HWND
user32.FindWindowW.argtypes = [wintypes.LPCWSTR, wintypes.LPCWSTR]
user32.PostMessageW.argtypes = [wintypes.HWND, wintypes.UINT, wintypes.WPARAM, wintypes.LPARAM]
user32.GetWindowTextW.argtypes = [wintypes.HWND, wintypes.LPWSTR, ctypes.c_int]
user32.GetClientRect.argtypes = [wintypes.HWND, ctypes.POINTER(wintypes.RECT)]
user32.GetDlgItem.argtypes, user32.GetDlgItem.restype = [wintypes.HWND, ctypes.c_int], wintypes.HWND
user32.FindWindowExW.argtypes, user32.FindWindowExW.restype = [wintypes.HWND, wintypes.HWND, wintypes.LPCWSTR, wintypes.LPCWSTR], wintypes.HWND
user32.IsWindow.argtypes = [wintypes.HWND]
user32.IsWindowVisible.argtypes = [wintypes.HWND]
user32.SendMessageTimeoutW.argtypes = [wintypes.HWND, wintypes.UINT, wintypes.WPARAM, wintypes.LPARAM, wintypes.UINT, wintypes.UINT, ctypes.POINTER(ctypes.c_size_t)]
user32.CreateDesktopW.restype = wintypes.HANDLE
user32.CreateDesktopW.argtypes = [wintypes.LPCWSTR, wintypes.LPCWSTR, ctypes.c_void_p, wintypes.DWORD, wintypes.DWORD, ctypes.c_void_p]
user32.CloseDesktop.argtypes = [wintypes.HANDLE]
user32.GetThreadDesktop.restype = wintypes.HANDLE
user32.GetUserObjectInformationW.argtypes = [wintypes.HANDLE, ctypes.c_int, ctypes.c_void_p, wintypes.DWORD, ctypes.POINTER(wintypes.DWORD)]
kernel32.WaitForSingleObject.argtypes = [wintypes.HANDLE, wintypes.DWORD]
kernel32.GetExitCodeProcess.argtypes = [wintypes.HANDLE, ctypes.POINTER(wintypes.DWORD)]
kernel32.CloseHandle.argtypes = [wintypes.HANDLE]
kernel32.OpenMutexW.restype = wintypes.HANDLE
kernel32.OpenMutexW.argtypes = [wintypes.DWORD, wintypes.BOOL, wintypes.LPCWSTR]
user32.GetWindowThreadProcessId.argtypes = [wintypes.HWND, ctypes.POINTER(wintypes.DWORD)]
WM_CLOSE, WM_KEYDOWN, WM_MOUSEMOVE, WM_LBUTTONDOWN, WM_LBUTTONUP, WM_APP = 0x10, 0x100, 0x200, 0x201, 0x202, 0x8000
VK_RETURN, VK_ESCAPE = 0x0D, 0x1B
CMD_INSTALL, CMD_REMOVE, CMD_GETLOG, CMD_CHOOSE, CMD_AGAIN, CMD_CLOSE = 1, 2, 3, 4, 5, 6
checks = failed = 0
pcs = asked = shots = 0
ALL_WORDS = []
ROOM = []
LEAST_ROOM = 12
ROW_END = []
RIGHT_EDGE = 920 - 48
STARTED = []


class STARTUPINFOW(ctypes.Structure):
    _fields_ = [('cb', wintypes.DWORD), ('lpReserved', wintypes.LPWSTR), ('lpDesktop', wintypes.LPWSTR), ('lpTitle', wintypes.LPWSTR),
                ('dwX', wintypes.DWORD), ('dwY', wintypes.DWORD), ('dwXSize', wintypes.DWORD), ('dwYSize', wintypes.DWORD),
                ('dwXCountChars', wintypes.DWORD), ('dwYCountChars', wintypes.DWORD), ('dwFillAttribute', wintypes.DWORD), ('dwFlags', wintypes.DWORD),
                ('wShowWindow', wintypes.WORD), ('cbReserved2', wintypes.WORD), ('lpReserved2', ctypes.c_void_p),
                ('hStdInput', wintypes.HANDLE), ('hStdOutput', wintypes.HANDLE), ('hStdError', wintypes.HANDLE)]


class PROCESS_INFORMATION(ctypes.Structure):
    _fields_ = [('hProcess', wintypes.HANDLE), ('hThread', wintypes.HANDLE), ('dwProcessId', wintypes.DWORD), ('dwThreadId', wintypes.DWORD)]


kernel32.CreateProcessW.argtypes = [wintypes.LPCWSTR, wintypes.LPWSTR, ctypes.c_void_p, ctypes.c_void_p, wintypes.BOOL, wintypes.DWORD, ctypes.c_void_p,
                                    wintypes.LPCWSTR, ctypes.POINTER(STARTUPINFOW), ctypes.POINTER(PROCESS_INFORMATION)]


def desktop_name():
    name, needed = ctypes.create_unicode_buffer(256), wintypes.DWORD()
    user32.GetUserObjectInformationW(user32.GetThreadDesktop(kernel32.GetCurrentThreadId()), 2, name, ctypes.sizeof(name), ctypes.byref(needed))
    return name.value


def on_own_desktop():
    name = 'ds2coop-window-test-%d' % os.getpid()
    desk = user32.CreateDesktopW(name, None, None, 0, 0x10000000, None)
    if not desk:
        sys.exit('Windows gave no desktop for the test windows (--visible runs them on the real screen).')
    out = os.path.join(os.environ['TEMP'], name + '.txt')
    open(out, 'w').close()
    start, made = STARTUPINFOW(), PROCESS_INFORMATION()
    start.cb, start.lpDesktop = ctypes.sizeof(start), 'WinSta0\\' + name
    line = ctypes.create_unicode_buffer(subprocess.list2cmdline([sys.executable, os.path.abspath(__file__), '--here', out]))
    if not kernel32.CreateProcessW(None, line, None, None, False, 0x08000000, None, None, ctypes.byref(start), ctypes.byref(made)):
        sys.exit('The test could not be started on its own desktop.')
    shown, done = 0, False
    while not done:
        done = kernel32.WaitForSingleObject(made.hProcess, 300) == 0
        text = open(out, encoding='utf-8', errors='replace').read()
        sys.stdout.write(text[shown:].encode('ascii', 'replace').decode())
        sys.stdout.flush()
        shown = len(text)
    code = wintypes.DWORD(1)
    kernel32.GetExitCodeProcess(made.hProcess, ctypes.byref(code))
    kernel32.CloseHandle(made.hProcess), kernel32.CloseHandle(made.hThread)
    user32.CloseDesktop(desk)
    os.remove(out)
    sys.exit(code.value)


def check(ok, what):
    global checks, failed
    checks += 1
    failed += not ok
    print(('ok    ' if ok else 'FAIL  ') + what)


def known_exe():
    numbers = re.search(r'\{(0x[0-9A-Fa-f]+), (0x[0-9A-Fa-f]+), (0x[0-9A-Fa-f]+), "', open(os.path.join(ROOT, 'mod', 'src', 'known_game.h')).read())
    stamp, size, entry = (int(x, 16) for x in numbers.groups())
    data = bytearray(8192)
    data[0:2] = b'MZ'
    struct.pack_into('<I', data, 0x3C, 0x100)
    data[0x100:0x104] = b'PE\0\0'
    struct.pack_into('<I', data, 0x100 + 8, stamp)
    struct.pack_into('<H', data, 0x100 + 24, 0x20B)
    struct.pack_into('<I', data, 0x100 + 24 + 16, entry)
    struct.pack_into('<I', data, 0x100 + 24 + 56, size)
    return bytes(data)


def put(path, data):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, 'wb') as f:
        f.write(data if isinstance(data, bytes) else data.encode())


def tree(folder):
    out = {}
    for base, _, files in os.walk(folder):
        for name in files:
            full = os.path.join(base, name)
            out[os.path.relpath(full, folder)] = open(full, 'rb').read()
    return out


def pixels(path, rows):
    data = open(path, 'rb').read()
    at, packed, width, kind = 8, b'', 0, 0
    while at + 8 <= len(data):
        size, name = struct.unpack('>I4s', data[at:at + 8])
        body = data[at + 8:at + 8 + size]
        if name == b'IHDR':
            width, _, depth, kind, _, _, lace = struct.unpack('>IIBBBBB', body)
            if depth != 8 or kind not in (2, 6) or lace:
                return []
        elif name == b'IDAT':
            packed += body
        at += size + 12
    step = 4 if kind == 6 else 3
    wide = width * step + 1
    raw = zlib.decompressobj().decompress(packed, rows * wide)
    out, before = [], bytearray(width * step)
    for y in range(min(rows, len(raw) // wide)):
        how, line = raw[y * wide], bytearray(raw[y * wide + 1:(y + 1) * wide])
        for i in range(len(line)):
            left, up, corner = line[i - step] if i >= step else 0, before[i], before[i - step] if i >= step else 0
            if how == 1:
                line[i] = (line[i] + left) & 255
            elif how == 2:
                line[i] = (line[i] + up) & 255
            elif how == 3:
                line[i] = (line[i] + (left + up) // 2) & 255
            elif how == 4:
                guess = left + up - corner
                a, b, c = abs(guess - left), abs(guess - up), abs(guess - corner)
                line[i] = (line[i] + (left if a <= b and a <= c else up if b <= c else corner)) & 255
        out.append([tuple(line[x * step:x * step + 3]) for x in range(width)])
        before = line
    return out


def mark(path):
    rows = pixels(path, 52)
    if len(rows) < 52 or len(rows[0]) != 920:
        return [], False, None, None
    bright = lambda x, y: max(rows[y][x])
    ground = max(bright(x, y) for x in range(40, 47) for y in range(28, 34))
    most = max(bright(x, y) for x in range(40, 88) for y in range(28, 50)) - ground
    if most < 60:
        return [], False, None, None
    point, drawn_at = ground + 0.8 * most, ground + 0.24 * most
    seen, points = set(), []
    for y in range(28, 50):
        for x in range(40, 88):
            if (x, y) in seen or bright(x, y) < point:
                continue
            todo, part = [(x, y)], []
            seen.add((x, y))
            while todo:
                cx, cy = todo.pop()
                part.append((cx, cy))
                for nx, ny in ((cx + 1, cy), (cx - 1, cy), (cx, cy + 1), (cx, cy - 1)):
                    if 40 <= nx < 88 and 28 <= ny < 50 and (nx, ny) not in seen and bright(nx, ny) >= point:
                        seen.add((nx, ny))
                        todo.append((nx, ny))
            red, blue = sum(rows[py][px][0] for px, py in part) / len(part), sum(rows[py][px][2] for px, py in part) / len(part)
            points.append((round(sum(px for px, _ in part) / len(part) + 0.5, 2), round(sum(py for _, py in part) / len(part) + 0.5, 2), 'amber' if blue < 0.7 * red else 'pale' if blue > 0.9 * red else 'other'))
    points.sort()
    drawn = [(x, y) for y in range(28, 50) for x in range(40, 88) if bright(x, y) >= drawn_at]
    box = (min(x for x, _ in drawn), min(y for _, y in drawn), max(x for x, _ in drawn), max(y for _, y in drawn)) if drawn else None
    joined = len(points) >= 2 and all(any(bright(x, y) >= drawn_at for y in range(28, 50)) for x in range(int(points[0][0]), int(points[-1][0]) + 1))
    words = next((x for x in range(88, 140) if any(bright(x, y) >= ground + 0.6 * most for y in range(28, 50))), None)
    return points, joined, box, words


FOREIGN = b'the uninstall.exe of some other program'
OUT_OF_ZIP = 'Run setup.exe outside of the %s folder.\n\nDrag it out first, for example to your Desktop, and open it there.'

class Pc:
    def __init__(self, top, host=False):
        global pcs
        pcs += 1
        self.root = os.path.join(top, 'pc%d' % pcs)
        self.game = os.path.join(self.root, 'Steam', 'steamapps', 'common', GAME)
        self.saves = os.path.join(self.root, 'Documents', GAME)
        self.desktop = os.path.join(self.root, 'Desktop')
        self.host = host
        self.archive = 'Temp1_DS2-Coop-Setup.zip'
        self.where = 'folder'
        self.proc = None
        steam = os.path.join(self.root, 'Steam')
        put(os.path.join(steam, 'steamapps', 'libraryfolders.vdf'), '"libraryfolders"\n{\n\t"0"\n\t{\n\t\t"path"\t\t"%s"\n\t}\n}\n' % steam.replace('\\', '\\\\'))
        put(os.path.join(steam, 'steamapps', 'appmanifest_3280350.acf'), '"AppState"\n{\n\t"installdir"\t\t"%s"\n}\n' % GAME)
        put(os.path.join(self.game, 'DS2.exe'), known_exe())
        put(os.path.join(self.saves, '7656119', 'profile.dat'), b'p' * 500)
        put(os.path.join(self.saves, '7656119', 'manualsave0', 'checkpoint.dat'), b's' * 400000)
        put(os.path.join(self.saves, '7656119', 'autosave0', 'checkpoint.dat'), b'a' * 90000)
        os.makedirs(self.desktop)

    def folder(self):
        if self.where == 'zip':
            return os.path.join(self.root, 'Temp', self.archive)
        return os.path.join(self.root, 'Downloads', 'DS2-Coop-Setup')

    def files(self):
        return sorted(n for n in os.listdir(self.folder()) if not self.holds(n, FOREIGN))

    def holds(self, name, data):
        path = os.path.join(self.folder(), name)
        return os.path.isfile(path) and open(path, 'rb').read() == data

    def env(self):
        address = getattr(self, 'start_with_address', 'C0A80A1F' if self.host else 'C0A80A14')
        other = {'DS2COOP_SETUP_TEST_BUILD': self.build} if getattr(self, 'build', None) else {}
        return dict(os.environ, DS2COOP_SETUP_TEST_ROOT=self.root, DS2COOP_SETUP_TEST_ADDRESS=address, DS2COOP_SETUP_TEST_NAME=getattr(self, 'name', 'SOME-PC'), **other)

    def start(self, name='setup.exe'):
        self.path = os.path.join(self.folder(), name)
        if not os.path.exists(self.path):
            put(self.path, PROGRAM)
        if self.where == 'taken':
            put(os.path.join(self.folder(), 'uninstall.exe'), FOREIGN)
        self.proc = subprocess.Popen([self.path], env=self.env())
        STARTED.append(self.proc)
        end = time.time() + 15
        self.hwnd = None
        while time.time() < end and not self.hwnd:
            for cls in (CLASS, LOG_CLASS):
                found, owner = user32.FindWindowW(cls, None), wintypes.DWORD(0)
                if found and user32.GetWindowThreadProcessId(found, ctypes.byref(owner)) and owner.value == self.proc.pid:
                    self.hwnd = found
            time.sleep(0.05)
        return bool(self.hwnd)

    def box(self, seconds=15):
        self.boxed, end = None, time.time() + seconds
        put(os.path.join(self.folder(), 'setup.exe'), PROGRAM)
        self.proc = subprocess.Popen([os.path.join(self.folder(), 'setup.exe')], env=self.env())
        STARTED.append(self.proc)
        while time.time() < end and self.proc.poll() is None:
            found, owner = user32.FindWindowW('#32770', 'Death Stranding 2: Multiplayer Setup'), wintypes.DWORD(0)
            if found and user32.GetWindowThreadProcessId(found, ctypes.byref(owner)) and owner.value == self.proc.pid:
                text, words = ctypes.create_unicode_buffer(600), user32.GetDlgItem(found, 0xFFFF)
                user32.SendMessageTimeoutW(words, 0x000D, 600, ctypes.addressof(text), 2, 2000, ctypes.byref(ctypes.c_size_t()))
                if text.value:
                    self.boxed = found
                    return text.value
            time.sleep(0.05)
        return None

    def again(self, name=None):
        path = os.path.join(self.folder(), name) if name else self.path
        return subprocess.run([path], env=self.env(), timeout=20).returncode if os.path.isfile(path) else None

    def title(self):
        text = ctypes.create_unicode_buffer(300)
        user32.GetWindowTextW(self.hwnd, text, 300)
        return text.value.replace('Death Stranding 2: Multiplayer Setup - ', '')

    def wait(self, headline, seconds=20):
        end = time.time() + seconds
        while time.time() < end:
            if self.title() == headline:
                return True
            time.sleep(0.05)
        print('      (the window says: %s)' % self.title())
        return False

    def picture(self, name, settle=1.4):
        global shots
        time.sleep(settle)
        shots += 1
        user32.PostMessageW(self.hwnd, WM_APP + 77, shots, 0)
        made = os.path.join(self.root, 'shot-%02d.png' % shots)
        end = time.time() + 10
        while time.time() < end and not (os.path.exists(made) and os.path.getsize(made) > 1000):
            time.sleep(0.05)
        time.sleep(0.2)
        if os.path.exists(made):
            shutil.copyfile(made, os.path.join(SHOTS, name + '.png'))
        return os.path.exists(made)

    def words(self):
        global asked
        asked += 1
        user32.PostMessageW(self.hwnd, WM_APP + 79, asked, 0)
        made = os.path.join(self.root, 'words-%02d.txt' % asked)
        end = time.time() + 10
        while time.time() < end and not os.path.exists(made):
            time.sleep(0.05)
        time.sleep(0.1)
        text = open(made, 'rb').read().decode('utf-8') if os.path.exists(made) else ''
        ALL_WORDS.append(text)
        answer = ctypes.c_size_t(0)
        if text and user32.SendMessageTimeoutW(self.hwnd, WM_APP + 81, 0, 0, 2, 3000, ctypes.byref(answer)):
            ROOM.append((answer.value - 1000, (text.split('\n') + ['', ''])[1]))
        if text and '[' in text:
            ROW_END.append((self.row_end(), (text.split('\n') + ['', ''])[1]))
        return text

    def row_end(self):
        answer = ctypes.c_size_t(0)
        return answer.value if user32.SendMessageTimeoutW(self.hwnd, WM_APP + 82, 0, 0, 2, 3000, ctypes.byref(answer)) else -1

    def click_main_button(self):
        rect = wintypes.RECT()
        user32.GetClientRect(self.hwnd, ctypes.byref(rect))
        scale = rect.right / 920.0
        at = int(146 * scale) | int(567 * scale) << 16
        for message in (WM_MOUSEMOVE, WM_LBUTTONDOWN, WM_LBUTTONUP):
            user32.PostMessageW(self.hwnd, message, 1 if message == WM_LBUTTONDOWN else 0, at)
            time.sleep(0.12)

    def click_at(self, x, y, times=1, gap=0.03):
        rect = wintypes.RECT()
        user32.GetClientRect(self.hwnd, ctypes.byref(rect))
        scale = rect.right / 920.0
        at = int(x * scale) | int(y * scale) << 16
        user32.PostMessageW(self.hwnd, WM_MOUSEMOVE, 0, at)
        time.sleep(0.05)
        for _ in range(times):
            user32.PostMessageW(self.hwnd, WM_LBUTTONDOWN, 1, at)
            time.sleep(gap)
            user32.PostMessageW(self.hwnd, WM_LBUTTONUP, 0, at)
            time.sleep(gap)

    def mouse(self, x, y, message):
        rect = wintypes.RECT()
        user32.GetClientRect(self.hwnd, ctypes.byref(rect))
        scale = rect.right / 920.0
        user32.PostMessageW(self.hwnd, message, 1 if message == WM_LBUTTONDOWN else 0, int(x * scale) | int(y * scale) << 16)

    def key(self, vk):
        user32.PostMessageW(self.hwnd, WM_KEYDOWN, vk, 0)

    def settle(self):
        time.sleep(0.7)

    def command(self, cmd):
        user32.PostMessageW(self.hwnd, WM_APP + 78, cmd, 0)

    def count(self, what):
        answer = ctypes.c_size_t(0)
        return answer.value if user32.SendMessageTimeoutW(self.hwnd, WM_APP + 80, what, 0, 2, 3000, ctypes.byref(answer)) else -1

    def close(self):
        user32.PostMessageW(self.hwnd, WM_CLOSE, 0, 0)
        try:
            return self.proc.wait(10)
        except subprocess.TimeoutExpired:
            self.proc.kill()
            return None

    def mod(self):
        path = os.path.join(self.game, 'winhttp.dll')
        return open(path, 'rb').read() if os.path.exists(path) else None

    def coop(self):
        path = os.path.join(self.game, 'ds2coop', 'coop.txt')
        return open(path, 'rb').read().decode() if os.path.exists(path) else None

    def backups(self):
        folder = os.path.join(self.root, 'Documents', 'DS2 Co-op - save backups')
        return sorted(os.listdir(folder)) if os.path.isdir(folder) else []


def main():
    if not os.path.exists(EXE):
        sys.exit('Build it first: python tools/make_setup.py --test')
    if os.path.exists(setup_stamp.passed_note()):
        os.remove(setup_stamp.passed_note())
    started_on = setup_stamp.source_hash()
    if not setup_stamp.built_fits():
        sys.exit('The test window program was not built from the installer source as it is now. First: python tools/make_setup.py --test')
    top = os.path.join(os.environ['TEMP'], 'ds2coop-setup-window', str(os.getpid()))
    shutil.rmtree(top, ignore_errors=True)
    os.makedirs(top)
    shutil.rmtree(SHOTS, ignore_errors=True)
    os.makedirs(SHOTS)
    older = b'MZ' + b'\0' * 2000 + b'DS2COOP-PROXY-MARKER-1\0' + b'x' * 3000 + b'DS2COOP-BUILD:echo-test-31|Dec 20 2026 02:10:00|\0' + b'y' * 5000
    quiet = 0x08000000
    if 'setup_hooks.exe' in subprocess.run(['tasklist', '/FI', 'IMAGENAME eq setup_hooks.exe', '/FO', 'CSV', '/NH'], capture_output=True, text=True, creationflags=quiet).stdout:
        subprocess.run(['taskkill', '/F', '/IM', 'setup_hooks.exe'], capture_output=True, creationflags=quiet)
        time.sleep(0.5)
    subprocess.run(['powershell', '-NoProfile', '-Command', "Get-CimInstance Win32_Process | Where-Object { $_.ExecutablePath -like '*\\ds2coop-setup-window\\*' } | "
                    "ForEach-Object { Stop-Process -Id $_.ProcessId -Force }"], capture_output=True, creationflags=quiet)
    if '--here' in sys.argv:
        check(desktop_name().startswith('ds2coop-window-test-'), 'the windows of this test open on a desktop of their own, not on the screen in use')

    check(subprocess.run([EXE], env={k: v for k, v in os.environ.items() if not k.startswith('DS2COOP_SETUP_TEST')}).returncode == 2 and not user32.FindWindowW(CLASS, None),
          'the test program does nothing at all without its made-up PC')

    for archive, kind in (('Temp1_DS2-Coop-Setup.zip', '.zip'), ('3f2a_DS2-Coop-Setup.rar.7c1', '.rar'), ('7zO4F1', 'compressed')):
        z = Pc(top)
        z.where, z.archive = 'zip', archive
        whole = tree(z.root)
        said = z.box()
        check(said == OUT_OF_ZIP % kind and not user32.FindWindowW(CLASS, None), '%s: opened inside it a message box says so, and there is no installer (it says: %s)' % (archive, said))
        if z.boxed:
            user32.PostMessageW(user32.FindWindowExW(z.boxed, None, 'Button', None), 0x00F5, 0, 0)
        try:
            ended = z.proc.wait(10)
        except subprocess.TimeoutExpired:
            z.proc.kill()
            ended = None
        now = tree(z.root)
        check(bool(z.boxed) and ended == 0 and all(n.endswith('setup.exe') for n in now if n not in whole) and all(now.get(n) == whole[n] for n in whole), '%s: OK ends it, and nothing on the PC was changed' % archive)

    a = Pc(top)
    a.where = 'taken'
    saves_before = tree(a.saves)
    check(a.start() and a.wait('READY TO INSTALL'), 'guest: the window opens, finds the game and says READY TO INSTALL')
    check(a.picture('01-guest-ready'), 'guest: a picture of the window can be taken')
    real_mark = kernel32.OpenMutexW(0x00100000, False, REAL_MARK)
    real_window = user32.FindWindowW(REAL_CLASS, None)
    check(not real_mark and not real_window, "the open test window is not taken for the real installer: it holds neither its one-window mark nor its window class (if the real installer is open right now, close it and run again)")
    if real_mark:
        kernel32.CloseHandle(real_mark)
    said = a.words()
    check('This PC joins the host PC.' in said and '[INSTALL]' in said and '[GET LOG]' not in said and 'GUEST' in said and 'VERSION 1.10.89.0' in said and 'home network' not in said
          and said.count('[') == 1 and 'LONE' not in said,
          'guest: it says that this PC joins, and offers INSTALL and nothing else')
    check('TEST BUILD: the game only saves when you press Disconnect in a multiplayer game.' in said and 'press REMOVE' in said, 'guest: before the click it already says when the test build saves, and how to end that')
    check(a.again() == 0 and user32.IsWindow(a.hwnd), 'guest: the file opened a second time only brings the first window forward')
    a.click_main_button()
    working = a.wait('INSTALLING', 5)
    user32.PostMessageW(a.hwnd, WM_CLOSE, 0, 0)
    a.key(VK_ESCAPE)
    time.sleep(0.4)
    check(working and user32.IsWindow(a.hwnd) and a.proc.poll() is None, 'guest: a click on INSTALL starts it; while it works the window cannot be closed')
    a.picture('02-guest-working', 0.6)
    check(a.wait('INSTALLED'), 'guest: it ends with INSTALLED')
    a.picture('03-guest-installed')
    said = a.words()
    check('Go Offline' in said and 'only saves when you press Disconnect in a multiplayer game' in said and 'Your saves were copied first (3 files).' in said and '[CLOSE]' in said and 'home network' not in said,
          'guest: the last screen says what to do next, that the test build does not save, and that the saves were copied')
    backups = a.backups()
    check(a.mod() == PAYLOAD and 'join 192.168.10.31' in (a.coop() or '') and len(backups) == 1 and tree(os.path.join(a.root, 'Documents', 'DS2 Co-op - save backups', backups[0], GAME)) == saves_before
          and tree(a.saves) == saves_before, 'guest: the mod is in byte for byte, coop.txt joins the host, the saves were copied exactly and are untouched')
    check(a.files() == ['setup.exe'] and a.holds('setup.exe', PROGRAM) and 'uninstall.exe' not in said and 'open this file again and press REMOVE' in said,
          'guest: beside another uninstall.exe the file keeps its name and makes no copy; its last screen says to open this file again and press REMOVE')
    a.key(VK_RETURN)
    check(a.proc.wait(10) == 0, 'guest: Enter on CLOSE ends the program')

    put(os.path.join(a.game, 'ds2coop', 'ds2coop.log'), 'the newest log\r\n')
    put(os.path.join(a.game, 'ds2coop', 'ds2coop.prev.log'), 'the one before\r\n')
    check(a.start() and a.wait('ALREADY INSTALLED'), 'guest: opened again it says ALREADY INSTALLED')
    a.picture('04-guest-already')
    a.key(VK_RETURN)
    check(a.wait('THE LOG IS ON YOUR DESKTOP'), 'guest: Enter fetches the log')
    a.picture('05-guest-log')
    logs = [n for n in os.listdir(a.desktop) if n.startswith('Death Stranding 2 Multiplayer log ') and n.endswith('.txt')]
    text = open(os.path.join(a.desktop, logs[0]), 'rb').read().decode() if logs else ''
    check(len(logs) == 1 and 0 <= text.find('the newest log') < text.find('the one before'), 'guest: one text file on the Desktop, the newest log first')
    copies = len(a.backups())
    a.click_at(285, 567, times=2)
    time.sleep(1.5)
    check(a.title() == 'ALREADY INSTALLED' and len(a.backups()) == copies and a.mod() == PAYLOAD,
          'guest: a double-click on BACK leads back and presses nothing on the screen that appears (the window says: %s)' % a.title())
    a.settle()
    a.key(VK_RETURN)
    a.wait('THE LOG IS ON YOUR DESKTOP')
    a.settle()
    a.click_at(285, 567)
    end = time.time() + 10
    while a.title() != 'ALREADY INSTALLED' and time.time() < end:
        time.sleep(0.01)
    shown = time.time()
    time.sleep(0.25)
    a.mouse(285, 567, WM_LBUTTONDOWN)
    time.sleep(max(0.0, shown + 0.75 - time.time()))
    a.mouse(285, 567, WM_LBUTTONUP)
    time.sleep(1.5)
    check(a.title() == 'ALREADY INSTALLED' and len(a.backups()) == copies and a.mod() == PAYLOAD,
          'guest: a slow double-click (pressed on the young screen, let go after the half second) presses nothing either (the window says: %s)' % a.title())
    a.wait('ALREADY INSTALLED', 12)
    put(os.path.join(a.root, 'game-is-running'), 'x')
    check(a.wait('CLOSE THE GAME FIRST', 6), 'guest: when the game is started meanwhile, the window says to close it')
    a.picture('06-guest-game-runs')
    a.command(CMD_REMOVE), a.command(CMD_INSTALL)
    time.sleep(0.8)
    check(a.mod() == PAYLOAD and a.title() == 'CLOSE THE GAME FIRST', 'guest: nothing can be removed or installed while the game runs')
    os.remove(os.path.join(a.root, 'game-is-running'))
    check(a.wait('ALREADY INSTALLED', 6), 'guest: it goes on by itself once the game is closed')
    a.command(CMD_REMOVE)
    check(a.wait('REMOVED'), 'guest: REMOVE ends with REMOVED')
    a.picture('07-guest-removed')
    check(a.mod() is None and a.coop() is None and os.path.exists(os.path.join(a.game, 'ds2coop', 'ds2coop.log')) and tree(a.saves) == saves_before and len(a.backups()) == 1,
          'guest: the mod file and coop.txt are gone, the logs stay, saves and their copy are untouched')
    a.click_at(285, 567)
    said = a.words() if a.wait('READY TO INSTALL') else ''
    check('[INSTALL]' in said and '[GET LOG]' in said, 'guest: back on the first screen after REMOVE, the logs that stayed can still be fetched (GET LOG stands next to INSTALL)')
    a.settle()
    a.click_at(300, 567)
    logs = [n for n in os.listdir(a.desktop) if n.startswith('Death Stranding 2 Multiplayer log ') and n.endswith('.txt')] if a.wait('THE LOG IS ON YOUR DESKTOP') else []
    check(len(logs) == 3 and a.mod() is None, 'guest: ... and a click on it fetches them, with the mod not installed')
    check(a.close() == 0, 'guest: the close message ends the program')

    b = Pc(top, host=True)
    put(os.path.join(b.game, 'winhttp.dll'), older)
    put(os.path.join(b.game, 'ds2coop', 'coop.txt'), 'join 192.168.10.99\r\n')
    check(b.start() and b.wait('UPDATE READY'), 'host: over an older build the window says UPDATE READY')
    b.picture('08-host-update-ready')
    said = b.words()
    check('Installed now: echo-test-31.' in said and 'This PC is the host' in said and 'HOST' in said and '[UPDATE]' in said and '[GET LOG]' in said and '[REMOVE]' in said and 'only saves when you press Disconnect in a multiplayer game' in said,
          'host: it names both builds, says HOST, offers UPDATE, GET LOG and REMOVE, and says that the test build does not save')
    b.key(VK_RETURN)
    check(b.wait('UPDATING', 5) and b.wait('UPDATED'), 'host: Enter updates')
    b.picture('09-host-updated')
    check(b.mod() == PAYLOAD and (b.coop() or '').endswith('\r\nhost\r\n') and len(b.backups()) == 1, 'host: the new mod is in, coop.txt says host, the saves were copied')
    check(b.files() == ['get-log.exe', 'uninstall.exe'] and 'This file is now uninstall.exe, and get-log.exe is beside it.' in b.words(), 'host: after the update the file is uninstall.exe, with get-log.exe beside it, and the window says so')
    check(b.close() == 0, 'host: closes')

    j = Pc(top)
    j.where = 'taken'
    put(os.path.join(j.game, 'winhttp.dll'), PAYLOAD)
    put(os.path.join(j.game, 'ds2coop', 'coop.txt'), '# an older note\r\njoin 192.168.10.99\r\n')
    said = j.words() if j.start() and j.wait('UPDATE READY') else ''
    check('Its settings for this PC are missing or old.' in said and 0 <= said.find('[UPDATE]') < said.find('[GET LOG]') and 'ALREADY INSTALLED' not in said,
          'old settings: the same mod file with a coop.txt that does not fit is not called installed; UPDATE is the main button (the window says: %s)' % j.title())
    j.picture('13-settings-old')
    j.key(VK_RETURN)
    check(j.wait('UPDATING', 5) and j.wait('UPDATED') and 'join 192.168.10.31' in (j.coop() or '') and '192.168.10.99' not in (j.coop() or '') and j.mod() == PAYLOAD, 'old settings: Enter updates, and coop.txt names the host of this file')
    check(j.close() == 0, 'old settings: closes')
    said = j.words() if j.start() and j.wait('ALREADY INSTALLED') else ''
    check('only saves when you press Disconnect in a multiplayer game' in said and 'press REMOVE' in said and '[REMOVE]' in said, 'old settings: opened again it says ALREADY INSTALLED, and when the game saves until REMOVE')
    check(j.close() == 0, 'old settings: closes again')

    c = Pc(top, host=True)
    put(os.path.join(c.game, 'winhttp.dll'), older)
    put(os.path.join(c.game, 'ds2coop', 'coop.txt'), 'host\r\n')
    put(os.path.join(c.root, 'antivirus-takes-it'), 'x')
    game_before = tree(c.game)
    check(c.start() and c.wait('UPDATE READY'), 'antivirus: the window opens')
    c.settle()
    c.key(VK_RETURN)
    check(c.wait('NOTHING WAS INSTALLED'), 'antivirus: the file is taken a moment after it was written: NOTHING WAS INSTALLED')
    c.picture('10-antivirus')
    said = c.words()
    check('security program' in said and 'Do not switch your antivirus off' in said and 'put back as it was' in said and '[TRY AGAIN]' in said, 'antivirus: it says what happened, not to switch the antivirus off, and that all is as before')
    check(tree(c.game) == game_before, 'antivirus: the game folder is exactly as it was before')
    check(c.files() == ['setup.exe'], 'antivirus: an install that did not finish leaves the file its name')
    os.remove(os.path.join(c.root, 'antivirus-takes-it'))
    c.key(VK_RETURN), time.sleep(0.03), c.key(VK_RETURN)
    time.sleep(1.5)
    check(c.title() == 'UPDATE READY' and c.mod() == older, 'antivirus: Enter twice on TRY AGAIN leads back and starts nothing on the screen that appears (the window says: %s)' % c.title())
    c.wait('UPDATE READY', 12) or c.wait('UPDATED', 12)
    c.settle()
    c.key(VK_RETURN)
    check(c.wait('UPDATED') and c.mod() == PAYLOAD and c.files() == ['get-log.exe', 'uninstall.exe'], 'antivirus: without it the update goes through, and then the file is uninstall.exe')
    check(c.close() == 0, 'antivirus: closes')

    d = Pc(top)
    put(os.path.join(d.game, 'winhttp.dll'), b'another mod' * 4000)
    check(d.start() and d.wait('ANOTHER MOD IS IN THE WAY'), "another mod's winhttp.dll: said so")
    d.picture('11-other-mod')
    d.command(CMD_INSTALL), d.command(CMD_REMOVE)
    time.sleep(0.8)
    check(d.mod() == b'another mod' * 4000 and d.backups() == [], "another mod's winhttp.dll: never touched, whatever is asked")
    check(d.close() == 0, 'another mod: closes')

    e = Pc(top)
    exe = bytearray(known_exe())
    struct.pack_into('<I', exe, 0x100 + 8, 12345)
    put(os.path.join(e.game, 'DS2.exe'), bytes(exe))
    check(e.start() and e.wait('ANOTHER GAME VERSION'), 'another game version: said so')
    e.command(CMD_INSTALL)
    time.sleep(0.6)
    check(e.mod() is None and e.backups() == [], 'another game version: nothing is installed')
    check(e.close() == 0, 'another game version: closes')

    f = Pc(top)
    shutil.rmtree(os.path.join(f.root, 'Steam'))
    check(f.start() and f.wait('GAME NOT FOUND'), 'no game: said so')
    f.picture('12-no-game')
    check(f.close() == 0, 'no game: closes')

    k = Pc(top)
    opened = k.start()
    for _ in range(200):
        user32.PostMessageW(k.hwnd, WM_KEYDOWN, 0x7C, 0)
        time.sleep(0.015)
    k.wait('READY TO INSTALL')
    end = time.time() + 3
    while time.time() < end and k.count(0) < 200:
        time.sleep(0.05)
    arrived = k.count(0)
    check(opened and arrived == 200, 'keys: 200 key presses were sent while the window opened and changed its screen, and 200 reached it (%d did)' % arrived)
    print('      (the window has drawn itself %d times so far)' % k.count(1))
    check(k.close() == 0, 'keys: closes')

    s = Pc(top)
    put(os.path.join(s.root, 'slow-look'), b'')
    opened = s.start()
    time.sleep(0.4)
    seen = bool(user32.IsWindowVisible(s.hwnd))
    user32.PostMessageW(s.hwnd, WM_CLOSE, 0, 0)
    time.sleep(0.3)
    hidden = not user32.IsWindowVisible(s.hwnd)
    try:
        code = s.proc.wait(8)
    except subprocess.TimeoutExpired:
        s.proc.kill()
        code = None
    check(opened and seen and hidden and code == 0 and s.mod() is None and s.backups() == [], 'slow first look: closing takes the window away at once, the program ends by itself, nothing was changed')
    s2 = Pc(top)
    put(os.path.join(s2.root, 'slow-look'), b'')
    opened = s2.start()
    time.sleep(0.3)
    user32.PostMessageW(s2.hwnd, WM_CLOSE, 0, 0)
    time.sleep(0.3)
    hidden = not user32.IsWindowVisible(s2.hwnd)
    again = s2.again()
    back = bool(user32.IsWindowVisible(s2.hwnd))
    stays = s2.wait('READY TO INSTALL', 8) and bool(user32.IsWindowVisible(s2.hwnd)) and s2.proc.poll() is None
    time.sleep(1.0)
    stays = stays and bool(user32.IsWindow(s2.hwnd)) and s2.proc.poll() is None
    check(opened and hidden and again == 0 and back and stays, 'slow first look: closed and opened again before the look is over: the window comes back and stays (hidden %d, back %d, stays %d)' % (hidden, back, stays))
    if s2.proc.poll() is None:
        check(s2.close() == 0, 'slow first look, opened again: closes')

    g = Pc(top)
    g.start_with_address = 'C0A80214'
    check(g.start() and g.wait('READY TO INSTALL') and 'does not seem to be on the host PC' in g.words(), 'another network: the window says that both PCs must be on the same one')
    check(g.close() == 0, 'another network: closes')
    h = Pc(top)
    h.start_with_address, h.name = 'C0A80A77', 'the-host-pc'
    said = h.words() if h.start() and h.wait('READY TO INSTALL') else ''
    check('This PC is the host' in said and 'address has changed since this file was made' in said, 'host with a new address: it still knows itself by its name and says that a new file is needed')
    put(os.path.join(h.root, 'addresses-now'), 'C0A80A1F')
    end, gone = time.time() + 8, False
    while time.time() < end and not gone:
        time.sleep(0.5)
        gone = 'address has changed' not in h.words()
    check(gone, 'host with a new address: when the address the file names is there after all, the note goes away by itself')
    check(h.close() == 0, 'host with a new address: closes')
    h2 = Pc(top)
    h2.start_with_address, h2.name = 'C0A80A77', 'the-host-pc'
    opened = h2.start('setup (1).exe') and h2.wait('READY TO INSTALL')
    h2.settle()
    put(os.path.join(h2.root, 'addresses-now'), 'C0A80A1F')
    h2.command(CMD_INSTALL)
    said = h2.words() if h2.wait('INSTALLED') else ''
    check(opened and 'This PC is the host' in said and 'address has changed' not in said, 'host: the addresses are read again when INSTALL is pressed, so the last screen says nothing that is no longer true')
    check(h2.files() == ['get-log.exe', 'uninstall.exe'], 'host: a file with a name of its own ("setup (1).exe") is setup too, and after the install it is uninstall.exe')
    check(h2.close() == 0, 'host, addresses read again: closes')
    h3 = Pc(top)
    h3.start_with_address, h3.name = 'C0A80A77', 'the-host-pc'
    opened = h3.start() and h3.wait('READY TO INSTALL')
    h3.settle()
    h3.click_main_button()
    said = h3.words() if h3.wait('INSTALLED') else ''
    h3.picture('20-setup-installed-most-words')
    said = h3.words()
    check(opened and 'address has changed since this file was made' in said and 'This file is now uninstall.exe, and get-log.exe is beside it.' in said and 'Your saves were copied first' in said
          and 'To play normally, open uninstall.exe and press REMOVE.' in said and ROOM and ROOM[-1][0] >= LEAST_ROOM,
          'most words: the last screen of the host whose address changed holds them all above the strand (room left: %s)' % (ROOM[-1][0] if ROOM else 'not told'))
    check(h3.close() == 0, 'most words: closes')

    t = Pc(top)
    saves_t = tree(t.saves)
    said = t.words() if t.start() and t.wait('READY TO INSTALL') else ''
    check(t.files() == ['setup.exe'] and '[INSTALL]' in said and said.count('[') == 1 and 'open this file again and press REMOVE' in said,
          'three programs: setup.exe on a PC without the mod offers INSTALL and nothing else')
    t.settle()
    t.click_main_button()
    said = t.words() if t.wait('INSTALLED') else ''
    t.picture('14-setup-installed')
    check(t.files() == ['get-log.exe', 'uninstall.exe'] and t.holds('uninstall.exe', PROGRAM) and t.holds('get-log.exe', PROGRAM) and t.proc.poll() is None and t.mod() == PAYLOAD,
          'three programs: after INSTALLED the running setup.exe is uninstall.exe and get-log.exe stands beside it, both the file that was started, byte for byte (in the folder: %s)' % ', '.join(t.files()))
    check('This file is now uninstall.exe, and get-log.exe is beside it.' in said and 'To play normally, open uninstall.exe and press REMOVE.' in said and '[CLOSE]' in said and said.count('[') == 1 and 'Go Offline' in said,
          'three programs: the last screen says what became of the file, and names uninstall.exe for normal play')
    check(t.again('uninstall.exe') == 0 and user32.IsWindow(t.hwnd) and t.title() == 'INSTALLED', 'three programs: uninstall.exe opened while that window is still open only brings it forward')
    t.key(VK_RETURN)
    check(t.proc.wait(10) == 0, 'three programs: Enter on CLOSE ends the program')
    put(os.path.join(t.game, 'ds2coop', 'ds2coop.log'), 'the newest log\r\n')
    said = t.words() if t.start('uninstall.exe') and t.wait('READY TO REMOVE') else ''
    t.picture('15-uninstall-ready')
    check('is in the game folder.' in said and 0 <= said.find('[REMOVE]') < said.find('[CLOSE]') and said.count('[') == 2 and 'To play normally, press REMOVE.' in said and 'GUEST' in said,
          'three programs: uninstall.exe says READY TO REMOVE, which build is in the game folder and that the test build does not save; it offers REMOVE and CLOSE and nothing else')
    log = copy.copy(t)
    opened = log.start('get-log.exe')
    check(opened and log.hwnd != t.hwnd and log.wait('THE LOG IS ON YOUR DESKTOP') and user32.IsWindow(t.hwnd), 'three programs: get-log.exe opens next to the open uninstall.exe and fetches the log by itself, no button pressed')
    said = log.words()
    log.picture('16-get-log')
    logs = [n for n in os.listdir(t.desktop) if n.startswith('Death Stranding 2 Multiplayer log ') and n.endswith('.txt')]
    check(len(logs) == 1 and 'the newest log' in open(os.path.join(t.desktop, logs[0]), 'rb').read().decode() and 'Send that file to PawelPL101.' in said and '[CLOSE]' in said and said.count('[') == 1,
          'three programs: one text file on the Desktop; the screen names it and has CLOSE and nothing else')
    check(log.again() == 0 and user32.IsWindow(log.hwnd) and len([n for n in os.listdir(t.desktop) if n.startswith('Death Stranding 2 Multiplayer log ')]) == 1, 'three programs: get-log.exe opened a second time only brings its window forward (no second file)')
    check(log.close() == 0, 'three programs: get-log.exe closes')
    t.command(CMD_INSTALL), t.command(CMD_GETLOG)
    time.sleep(0.8)
    check(t.title() == 'READY TO REMOVE' and len(t.backups()) == 1 and len([n for n in os.listdir(t.desktop) if n.startswith('Death Stranding 2 Multiplayer log ')]) == 1, 'three programs: uninstall.exe installs nothing and fetches no log, whatever is asked')
    t.key(VK_RETURN)
    said = t.words() if t.wait('REMOVED') else ''
    t.picture('17-uninstall-removed')
    check(t.files() == ['setup.exe'] and t.holds('setup.exe', PROGRAM) and t.proc.poll() is None and t.mod() is None and t.coop() is None and os.path.exists(os.path.join(t.game, 'ds2coop', 'ds2coop.log')) and tree(t.saves) == saves_t,
          'three programs: Enter removes; the running uninstall.exe is setup.exe again and get-log.exe is gone; the logs stay, the saves are untouched (in the folder: %s)' % ', '.join(t.files()))
    check('This file is setup.exe again, and get-log.exe was taken away.' in said and "The mod's logs stay in the game folder" in said and '[BACK]' in said, 'three programs: the window says what became of the two files')
    t.click_at(285, 567)
    said = t.words() if t.wait('READY TO INSTALL') else ''
    check('[INSTALL]' in said and '[GET LOG]' in said and '[REMOVE]' not in said, 'three programs: BACK shows setup.exe as it is again: INSTALL, and GET LOG for the logs that stayed')
    check(t.close() == 0, 'three programs: closes')

    u = Pc(top, host=True)
    put(os.path.join(u.game, 'winhttp.dll'), older)
    put(os.path.join(u.game, 'ds2coop', 'coop.txt'), 'host\r\n')
    put(os.path.join(u.folder(), 'uninstall.exe'), OLDER_PROGRAM), put(os.path.join(u.folder(), 'get-log.exe'), OLDER_PROGRAM)
    said = u.words() if u.start() and u.wait('UPDATE READY') else ''
    u.picture('18-setup-update-beside')
    check('[UPDATE]' in said and said.count('[') == 1 and 'To play normally, open uninstall.exe and press REMOVE.' in said, 'update next to the older two: setup.exe offers UPDATE and nothing else, and names uninstall.exe for normal play')
    came_forward = u.again('uninstall.exe') == 0
    seen = ''
    for _ in range(30):
        seen = u.words()
        if '[REMOVE]' in seen:
            break
        time.sleep(0.1)
    check(came_forward and u.title() == 'UPDATE READY' and '[UPDATE]' in seen and '[REMOVE]' in seen and seen.count('[') == 2 and 'To play normally, press REMOVE.' in seen and u.mod() == older,
          'update next to the older two: uninstall.exe opened while setup.exe stands open changes nothing by itself, and the open window then offers REMOVE too (it said: %s)' % ' '.join(re.findall(r'\[[^\]]*\]', seen)))
    u.settle()
    u.key(VK_RETURN)
    check(u.wait('UPDATING', 5) and u.wait('UPDATED') and u.files() == ['get-log.exe', 'uninstall.exe'] and u.holds('uninstall.exe', PROGRAM) and u.holds('get-log.exe', PROGRAM) and u.mod() == PAYLOAD,
          'update next to the older two: after it the folder holds the new uninstall.exe and get-log.exe, and nothing else (in the folder: %s)' % ', '.join(u.files()))
    check(u.close() == 0, 'update next to the older two: closes')

    v = Pc(top)
    other_program = b'MZ' + b'another program ' * 3000
    put(os.path.join(v.folder(), 'uninstall.exe'), other_program)
    opened = v.start() and v.wait('READY TO INSTALL')
    v.settle()
    v.click_main_button()
    said = v.words() if v.wait('INSTALLED') else ''
    check(opened and v.files() == ['setup.exe', 'uninstall.exe'] and v.holds('uninstall.exe', other_program) and v.holds('setup.exe', PROGRAM) and 'uninstall.exe' not in said and 'open this file again and press REMOVE' in said,
          "another program's uninstall.exe: never replaced; setup.exe keeps its name, makes no copy, and says to open this file again")
    check(v.close() == 0, "another program's uninstall.exe: closes after the install")
    said = v.words() if v.start() and v.wait('ALREADY INSTALLED') else ''
    check('[REMOVE]' in said and '[GET LOG]' in said and 'To play normally, press REMOVE.' in said, "another program's uninstall.exe: opened again, setup.exe still removes and fetches the log itself")
    check(v.close() == 0, "another program's uninstall.exe: closes again")

    w = Pc(top)
    put(os.path.join(w.folder(), 'Uninstall (2).exe'), PROGRAM), put(os.path.join(w.folder(), 'get-log.exe'), PROGRAM)
    game_before = tree(w.game)
    said = w.words() if w.start('Uninstall (2).exe') and w.wait('IT WAS NOT INSTALLED') else ''
    w.picture('19-uninstall-nothing')
    check('There was no mod file in the game folder.' in said and 'This file is setup.exe again, and get-log.exe was taken away.' in said and w.files() == ['setup.exe'] and w.holds('setup.exe', PROGRAM) and tree(w.game) == game_before
          and w.backups() == [], 'mod already gone: uninstall.exe says IT WAS NOT INSTALLED by itself, is setup.exe again, and has touched nothing in the game folder')
    w.click_at(285, 567)
    check(w.wait('READY TO INSTALL') and w.close() == 0, 'mod already gone: BACK shows READY TO INSTALL; closes')

    x = Pc(top)
    put(os.path.join(x.game, 'winhttp.dll'), PAYLOAD)
    put(os.path.join(x.game, 'ds2coop', 'coop.txt'), 'join 192.168.10.31\r\n')
    put(os.path.join(x.folder(), 'uninstall.exe'), PROGRAM), put(os.path.join(x.folder(), 'get-log.exe'), PROGRAM), put(os.path.join(x.folder(), 'setup.exe'), OLDER_PROGRAM)
    opened = x.start('uninstall.exe') and x.wait('READY TO REMOVE')
    x.settle()
    x.key(VK_RETURN)
    said = x.words() if x.wait('REMOVED') else ''
    check(opened and x.mod() is None and x.files() == ['get-log.exe', 'setup.exe', 'uninstall.exe'] and x.holds('setup.exe', OLDER_PROGRAM) and x.holds('get-log.exe', PROGRAM) and 'setup.exe' not in said and '[CLOSE]' in said
          and said.count('[') == 1, 'setup.exe already there: the mod is removed, no file is replaced or taken away, and the window says nothing about names (in the folder: %s)' % ', '.join(x.files()))
    check(x.close() == 0, 'setup.exe already there: closes')

    y = Pc(top)
    said = y.words() if y.start('get-log.exe') and y.wait('THERE IS NO LOG YET') else ''
    check('Start the game once, then come back.' in said and '[CLOSE]' in said and said.count('[') == 1 and os.listdir(y.desktop) == [] and y.files() == ['get-log.exe'], 'no log yet: get-log.exe says so, writes nothing, and keeps its name')
    check(y.close() == 0, 'no log yet: closes')
    y2 = Pc(top)
    shutil.rmtree(os.path.join(y2.root, 'Steam'))
    said = y2.words() if y2.start('get-log.exe') and y2.wait('GAME NOT FOUND') else ''
    check('[CHOOSE FOLDER]' in said and said.count('[') == 1, 'no game: get-log.exe says so and lets the folder be chosen')
    check(y2.close() == 0, 'no game, get-log.exe: closes')
    al = Pc(top)
    put(os.path.join(al.game, 'winhttp.dll'), PAYLOAD)
    put(os.path.join(al.game, 'ds2coop', 'coop.txt'), '# DS2 co-op test build. Written by the installer: the one line below says what this PC does.\r\nalone\r\n')
    said = al.words() if al.start() and al.wait('UPDATE READY') else ''
    al.picture('21-one-pc-is-gone')
    points, joined, box, words_at = mark(os.path.join(SHOTS, '21-one-pc-is-gone.png'))
    xs, ys = [point[0] for point in points], [point[1] for point in points]
    four = len(points) == 4 and [point[2] for point in points] == ['pale', 'pale', 'pale', 'amber']
    even = four and all(abs(xs[i + 1] - xs[i] - (xs[3] - xs[0]) / 3) <= 0.8 for i in range(3))
    hangs = four and abs(ys[0] - ys[3]) <= 0.8 and abs(ys[1] - ys[2]) <= 0.8 and all(1.5 <= ys[i] - (ys[0] + ys[3]) / 2 <= 6 for i in (1, 2))
    check(four and even and hangs and joined, 'the mark: four points on one hanging strand, three pale and the last one amber (in the picture: %s; a strand joins them: %s)' % (points, joined))
    check(four and abs(xs[0] - 51) <= 0.8 and abs(xs[3] - 75) <= 0.8 and abs(ys[0] - 38) <= 0.8 and abs(ys[3] - 38) <= 0.8 and box and box[0] >= 48 and box[2] <= 77 and box[1] >= 35 and box[3] <= 42 and words_at == 93,
          'the mark: it stands where the old one stood and is no larger (its first and last point at 51 and 75 across, 38 down; all of it within 48..77 across and 35..42 down), '
          'and the words beside it begin where they did, at 93 (in the picture: box %s, words at %s)' % (box, words_at))
    al.settle()
    al.key(VK_RETURN)
    after = al.words() if al.wait('UPDATED') else ''
    check('Its settings for this PC are missing or old.' in said and 'This PC joins the host PC.' in said and 'LONE' not in said and 'lone' not in said and 'lone' not in after and 'join 192.168.10.31' in (al.coop() or ''),
          'one PC: an install that was made for one PC says that its settings are old, and UPDATE makes it one for two PCs (the window says: %s)' % al.title())
    check(al.close() == 0, 'one PC: closes')
    wide = max(ROW_END) if ROW_END else (-1, 'no screen told it')
    check(len(ROW_END) >= 20 and min(ROW_END)[0] > 0 and wide[0] <= RIGHT_EDGE, "no screen's row of buttons ran out of the window (the longest ends at %d of %d, on %s; %d screens asked)" % (wide[0], RIGHT_EDGE, wide[1], len(ROW_END)))
    tight = min(ROOM) if ROOM else (-1, 'no screen told it')
    check(len(ROOM) >= 20 and tight[0] >= LEAST_ROOM, "no screen's words came nearer to the strand than %d (the nearest: %d, on %s; %d screens asked)" % (LEAST_ROOM, tight[0], tight[1], len(ROOM)))
    everything = '\n'.join(ALL_WORDS)
    check(len(ALL_WORDS) >= 6 and not re.search(r'\d+\.\d+\.\d+\.\d+', everything.replace('1.10.89.0', '')), 'no screen ever showed an address')

    shutil.rmtree(top, ignore_errors=True)
    if not failed and setup_stamp.source_hash() == started_on and setup_stamp.built_fits():
        setup_stamp.write_passed(started_on, checks)
    elif not failed:
        print('NOTE: the installer source was changed while this test ran: this pass is not written down. Build and run it again.')
    print('%s | %d checks, %d failed' % ('FAILED' if failed else 'ALL OK', checks, failed))
    return 1 if failed else 0


if __name__ == '__main__':
    if '--here' in sys.argv:
        sys.stdout = sys.stderr = open(sys.argv[sys.argv.index('--here') + 1], 'w', encoding='utf-8', buffering=1)
    elif '--visible' not in sys.argv:
        on_own_desktop()
    code = 1
    try:
        code = main()
    finally:
        for proc in STARTED:
            if proc.poll() is None:
                proc.kill()
    sys.exit(code)
