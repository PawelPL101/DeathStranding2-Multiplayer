# Copyright (C) 2026 TrollTaylor and contributors, GPL-3.0. Stranded Together 2.
# Includes code from Stranded Together 2 by TrollTaylor, https://github.com/TrollTaylor/stranded-together-2 (changed for Death Stranding 2: Multiplayer).
import ctypes, functools, json, math, os, struct, time

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
RUNS = os.path.join(ROOT, "testenv-runs")


class Gone(Exception):
    """The game does not answer: it is not running (any more)."""


_pipes = {}


def ask(g, line, patience=6.0):
    end = time.time() + patience
    while True:
        try:
            if g not in _pipes:
                _pipes[g] = next(p for p in os.listdir(r"\\.\pipe") if p.startswith("st2-") and p.endswith("-" + g))
            with open(r"\\.\pipe\%s" % _pipes[g], "r+b", buffering=0) as f:
                f.write((line + "\n").encode())
                b = b""
                while not b.endswith(b"\n"):
                    c = f.read(65536)
                    if not c:
                        raise OSError("the pipe broke")
                    b += c
            return json.loads(b.decode("utf-8", "replace"))
        except (OSError, StopIteration):
            _pipes.pop(g, None)
            if os.path.exists(os.path.join(run_dir(), "result.json")):
                raise SystemExit("the run is over")
            if time.time() > end:
                raise Gone(g)
            time.sleep(0.03)


@functools.cache
def run_dir():
    return os.path.join(RUNS, max(d for d in os.listdir(RUNS) if d[:2] == "20"))


def run_step(step):
    d = run_dir()
    f = os.path.join(d, "next-step.json")
    with open(f + ".tmp", "w", encoding="utf-8") as o:
        json.dump(step, o)
    os.replace(f + ".tmp", f)
    while os.path.exists(f):
        time.sleep(0.05)
    with open(os.path.join(d, "steps.jsonl"), encoding="utf-8") as o:
        return json.loads(o.read().splitlines()[-1])["ok"]


def until(f, seconds=30, every=0.25):
    end = time.time() + seconds
    while True:
        try:
            v = f()
            if v:
                return v
        except (Gone, KeyError, TypeError, StopIteration):
            pass
        if time.time() > end:
            return None
        time.sleep(every)


def state(g):
    return ask(g, "status")["game_state"]


def pos(g):
    return state(g)["pos"]


def in_world(g):
    s = ask(g, "status")
    return s["state"] == "up" and s["game_state"]["phase"] == "world" and s["game_state"]["in"] and s["game_state"]["in_session"]


def pad(g, lx=0.0, ly=0.0, ms=200, buttons="-", rx=0.0, ry=0.0, lt=0.0, rt=0.0, wait=True):
    ask(g, "pad %s %.3f %.3f %.3f %.3f %g %g %d" % (buttons, lx, ly, rx, ry, lt, rt, ms))
    if wait:
        time.sleep(ms / 1000 + 0.1)


def walk_to(g, x, y, stop=1.5, seconds=30):
    end = time.time() + seconds
    yaw = None
    while time.time() < end:
        p = pos(g)
        d = math.hypot(x - p[0], y - p[1])
        if d <= stop:
            return True
        w = 0.0 if yaw is None else math.atan2(y - p[1], x - p[0]) - yaw
        sx, sy = -math.sin(w), math.cos(w)
        ms = int(min(1500, max(180, (d - stop) / 3.5 * 1000)))
        pad(g, sx, sy, ms)
        time.sleep(0.25)
        q = pos(g)
        if math.hypot(q[0] - p[0], q[1] - p[1]) > 0.25:
            yaw = math.atan2(q[1] - p[1], q[0] - p[0]) - math.atan2(-sx, sy)
        else:
            pad(g, 0.9, -0.4, 500)
            yaw = None
    return False


_memory = {}


def _scratch(g):
    pid = ask(g, "status")["pid"]
    if (g, pid) not in _memory:
        k = ctypes.WinDLL("kernel32")
        k.GetModuleHandleW.restype = k.GetProcAddress.restype = ctypes.c_void_p
        k.GetProcAddress.argtypes = [ctypes.c_void_p, ctypes.c_char_p]
        f = k.GetProcAddress(k.GetModuleHandleW("kernel32.dll"), b"VirtualAlloc")
        _memory[g, pid] = int(ask(g, "call 0x%x 0 4096 0x3000 4" % f)["rax"], 16)
    return _memory[g, pid]


def _ptr(g, at):
    return int.from_bytes(bytes.fromhex(ask(g, "read %d 8" % at)["hex"]), "little")


def put(g, x, y, z, yaw=None, exact=False):
    if "TerminalOperation" in str(ask(g,"status")["game_state"].get("bits")): raise SystemExit("%s is at a terminal, not moved"%g)
    """This player to a place at once, onto the ground there; exact: into the air. Far jumps end in a hole in the world: use teleport()."""
    m = _scratch(g)
    player = _ptr(g, _ptr(g, _ptr(g, 0x14623DF40) + 0x40))
    c, s = (math.cos(yaw), math.sin(yaw)) if yaw is not None else (0.0, 1.0)
    ask(g, "write 0x%x %s" % (m, (struct.pack("3d9f", x, y, z, s, -c, 0, c, s, 0, 0, 0, 1) + bytes(4)).hex()))
    return ask(g, "call 0x140752560 %d 0x%x %d 0 0" % (player, m, 0 if exact else 2)).get("ok", False)


def in_seam(g):
    s = state(g)
    return s["phase"] == "dead" and "KnotSpace" in s["bits"]


def repatriate(g, seconds=90):
    def back():
        if in_seam(g):
            pad(g, buttons="x", ms=3000)
        return in_world(g)
    return until(back, seconds, 0.5) is not None


def teleport(g, x, y, z, yaw=None):
    for _ in range(200):
        p = pos(g)
        d = math.hypot(x - p[0], y - p[1])
        if d < 3:
            return True
        n = max(1, math.ceil(d / 40))
        put(g, p[0] + (x - p[0]) / n, p[1] + (y - p[1]) / n, z + 2 if n == 1 else max(z, p[2]) + (8 if n == 2 else 30), yaw)
        time.sleep(1.2 if n > 1 else 1.5)
        if math.dist(pos(g), p) < 1:
            return False
    return False


def vehicle(g, key=None, within=30):
    v = [x for x in ask(g, "vehicles near 40").get("near", []) if x["m"] <= within]
    return next((x for x in v if key is None or x.get("key") == key), None)


def seated(g):
    return "seat" in ask(g, "vehicles state")


def get_on(g, key, tries=6):
    for i in range(tries):
        v = vehicle(g, key, 200)
        if not v:
            return False
        r = 2.1 if v["kind"] == "truck" else 1.3
        dx, dy = ((-r, 0), (r, 0), (0, r), (0, -r))[i % 4]
        put(g, v["x"] + dx, v["y"] + dy, v["z"] + 0.5, math.atan2(-dy, -dx))
        time.sleep(1.2)
        pad(g, buttons="x", ms=200)
        if until(lambda: seated(g), 3, 0.2):
            return True
        pad(g, buttons="b", ms=200)
        time.sleep(1.5)
    return False


def get_off(g):
    pad(g, ms=900, buttons="x")
    return bool(until(lambda: not seated(g), 5))
