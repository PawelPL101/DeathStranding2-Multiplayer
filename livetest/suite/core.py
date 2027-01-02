import glob, json, math, os, re, struct, sys, threading, time, traceback
HERE = os.path.dirname(os.path.abspath(__file__)); TOOLS = os.path.join(HERE, "..", "tools")
sys.path.insert(0, TOOLS); os.chdir(TOOLS); ARGS = sys.argv[1:]; sys.argv = ["x"]
from t import *
from play import Gone
from mem import Mem
import modvar
G = ("host", "g1")
BREAKS = ("none SeatGuard SeatOff HisSide Disconnect Clock Twins TwinSound Spot LandInside MenuHold Stays Beside Twice Sum RoomScene GoesHome OwnWay RideTaken TabStands MenuGear HostFacts FactSave Marks RideLikes HostScenes RideTwin RoomHour OwnScenes MechCamps DeadStay BrokenKept Reinforce ShortLevel").split()

class Never(Exception): "what the check needs did not come about: it says nothing about the mod"
class Red(Exception): "the mod did it wrong"
def need(ok, why):
    if not ok: raise Never(why)
    return ok
def must(ok, why):
    if not ok: raise Red(why)
    return ok

CHECKS = []
def check(covers, breaks=(), known=None, rig="two"):
    def put(f): CHECKS.append(dict(name=f.__name__, f=f, covers=covers, breaks=(breaks,) if isinstance(breaks, str) else tuple(breaks), rig=rig, known=known)); return f
    return put

_mem, _var = {}, {}
_asked = {}
def M(g):
    if g in _mem and time.time() - _asked.get(g, 0) < .5: return _mem[g]
    pid = ask(g, "status")["pid"]; _asked[g] = time.time()
    if g not in _mem or _mem[g].pid != pid: _mem[g] = Mem(g); _var.clear()
    return _mem[g]
def var(g, name):
    m = M(g)
    if (g, name) not in _var: _var[g, name] = need(modvar.rva(name) and modvar.addr(m, name), "the build has no " + name)
    return _var[g, name]
def f32(g, a): b = M(g).rd(a, 4); return struct.unpack("<f", b)[0] if b else None
def f64(g, a, n=1): b = M(g).rd(a, 8 * n); return struct.unpack("<%dd" % n, b) if b else None
def poke(g, a, b): return ask(g, "write 0x%x %s" % (a, b.hex()))
_broken_now = ["none"]
def broken(which, games=G):
    _broken_now[0] = which
    for g in games: poke(g, var(g, "ds2coop::g_broken"), struct.pack("<i", BREAKS.index(which)))
def log(g):
    with open(os.path.join(run_dir(), g, "ds2coop", "ds2coop.log"), encoding="utf-8", errors="replace") as f: return f.read().splitlines()
def since(g, n, word): return [l for l in log(g)[n:] if word in l and " | " not in l]
def dist(a, b): return math.dist(a[:3], b[:3])

class Watch(threading.Thread):
    def __init__(s): super().__init__(daemon=True); s.rows = []; s.gone = {}; s.off = False
    def run(s):
        while not s.off:
            r = {"t": time.time()}
            for g in G:
                try:
                    a = ask(g, "status", 2.0); r[g] = a; s.gone.pop(g, None)
                except (Gone, SystemExit, KeyError, ValueError) as x: s.gone.setdefault(g, (time.time(), repr(x)))
            s.rows.append(r); time.sleep(.1)
    def part(s, t0, t1=None): return [r for r in s.rows if r["t"] >= t0 and (t1 is None or r["t"] <= t1)]
W = Watch()

def here(g): a = ask(g, "status"); return a["state"] == "up" and a["game_state"]["phase"] == "world" and a["game_state"]["in"] and a.get("his")
def both_in(secs=40):
    need(until(lambda: all(here(g) for g in G), secs), "not both games are in the world")
VANILLA = json.load(open(os.path.join(HERE, "vanilla.json"), encoding="utf-8"))
MENUS = {"Esc": (27, "PauseMenu"), "TAB": (9, "b5")}
def key(g, vk, ms=120, w=2.5): ask(g, "type %d %d" % (vk, ms)); time.sleep(ms / 1000 + w)
def menu_open(g): b = state(g)["bits"]; return [n for n, (vk, bit) in MENUS.items() if bit in b]
def close_menus(g):
    for i in range(4):
        o = menu_open(g)
        if not o: return
        key(g, MENUS[o[0]][0], w=1.5)
    need(not menu_open(g), "%s: a menu stays open before the check: %s" % (g, state(g)["bits"]))
def awake(g):
    for b in (None, "x", "a", "b"):
        if b: pad(g, buttons=b, ms=200); time.sleep(3.5)
        for way in (dict(ly=.6), dict(ly=-.6), dict(lx=.6)):
            a = pos(g); pad(g, ms=900, **way); time.sleep(.4)
            if dist(a, pos(g)) > .5: return
    raise Never("%s does not wake up or cannot walk: %s" % (g, state(g)["bits"]))
def fresh():
    for g in G:
        if phase(g) == "room": sys.modules["checks"].out_of_room(g); put(g, -450 + 4 * G.index(g), -955, 207)
    if not until(lambda: all(alive(g) and here(g) for g in G), 40): back(*G)
    both_in(); broken("none")
    for g in G:
        close_menus(g); pad(g, ms=60)
        if not rides(g)["in"].strip("0"): awake(g)
        if rides(g)["in"].strip("0"):
            ask(g, "call 0x140D9B7C0"); need(until(lambda: not rides(g)["in"].strip("0"), 10), g + " does not get off before the check")

def phase(g):
    try: return ask(g, "status", 3.0)["game_state"]["phase"]
    except Gone: return "gone"
def disconnects(who):
    for b in ("start", "left", "up", "a", "up", "up", "a", "left", "a"): pad(who, buttons=b, ms=130); time.sleep(3 if b == "start" else 1.4)
def ends(who, way):
    if way == "killed": need(run_step({"kill": who}), "the game of %s could not be ended" % who)
    else: disconnects(who)
def started(g):
    need(run_step({"start": g}), "%s could not be started again" % g); _mem.pop(g, None); [_var.pop(k) for k in list(_var) if k[0] == g]
    if _broken_now[0] == "none": return
    need(until(lambda: phase(g) not in ("gone", None), 60, .2), "%s does not answer after its start" % g); was = _broken_now[0]; broken(was, (g,)); need(M(g).i(var(g, "ds2coop::g_broken")) == BREAKS.index(was), "%s: the break did not stay" % g)
def back(*who):
    for g in who:
        if phase(g) != "gone": need(run_step({"kill": g}), "the game of %s could not be ended" % g)
    time.sleep(2); t = time.time()
    for n, g in enumerate(sorted(who, key=G.index)):
        if n: time.sleep(5)
        started(g)
    late = [g for g in G if g not in who]
    def both():
        for g in G:
            if phase(g) == "room": sys.modules["checks"].out_of_room(g); put(g, -450 + 4 * G.index(g), -955, 207)
        for g in list(late):
            if phase(g) == "title": late.remove(g); need(run_step({"kill": g}), "the game of %s could not be ended" % g); time.sleep(2); started(g)
        return all(here(g) for g in G)
    need(until(both, 150, .2), "not both in the world 150 s after: %s" % {g: phase(g) for g in G}); return time.time() - t
def rig_now():
    runs = sorted(x for x in os.listdir(os.path.join(HERE, "..", "testenv-runs")) if x[:1].isdigit()); return "story" if runs and runs[-1].endswith("-story") else "two"
def run(names=None, brk=None):
    res = {}; rig = rig_now(); other = [c["name"] for c in CHECKS if c["rig"] != rig and (not names or c["name"] in names)]
    if other: print("not in this run, they need the other saves (%s): %s" % ("two" if rig == "story" else "story", ", ".join(other)), flush=True)
    for c in CHECKS:
        if names and c["name"] not in names: continue
        if c["rig"] != rig: res[c["name"]] = ("never ran", "needs the other saves: " + c["rig"], 0); continue
        t0 = time.time(); why = ""
        if c["known"]: res[c["name"]] = ("never ran", "KNOWN BROKEN: " + c["known"], 0); print("%-9s %-28s %5.0f s  %s" % ("never ran", c["name"], 0, res[c["name"]][1][:330]), flush=True); continue
        try:
            fresh()
            if brk: broken(brk)
            why = c["f"]() or ""; st = "passed"
        except Red as x: st, why = "failed", str(x)
        except (Never, Gone) as x: st, why = "never ran", "%s: %s" % (type(x).__name__, x)
        except Exception as x: st, why = "never ran", "the check itself broke: " + traceback.format_exc().strip().splitlines()[-1] + " " + str([(os.path.basename(f.filename), f.lineno) for f in traceback.extract_tb(x.__traceback__)][-2:])
        away = [g for g in G if not alive(g) or phase(g) == "title"]
        if away and st != "passed" and "crashed" not in why:
            try: back(*away)
            except BaseException as x: why += " | and it could not be set up again: %s" % x
        dead = [g for g in G if not alive(g)]
        if dead: st, why = "failed", "%s crashed or hangs | %s" % (", ".join(dead), why)
        res[c["name"]] = (st, why, time.time() - t0); print("%-9s %-28s %5.0f s  %s" % (st, c["name"], time.time() - t0, why[:330]), flush=True)
        if dead: break
    for c in CHECKS:
        if (not names or c["name"] in names) and c["name"] not in res: res[c["name"]] = ("never ran", "the run ended before it", 0)
    try: broken("none")
    except BaseException: pass
    return res
def alive(g):
    try: return bool(ask(g, "status", 8.0))
    except BaseException: return False

def main():
    global _one; import msvcrt; _one = open(os.path.join(HERE, "..", "build", "suite.lock"), "w")
    try: msvcrt.locking(_one.fileno(), msvcrt.LK_NBLCK, 1)
    except OSError: print("a suite runs already"); os._exit(2)
    t0 = time.time(); W.start(); names = [a for a in ARGS if not a.startswith("-")]
    if "--prove" in ARGS:
        rows = []
        for b in BREAKS[1:]:
            cs = [c["name"] for c in CHECKS if b in c["breaks"] and (not names or b in names or c["name"] in names)]
            if names and not cs: continue
            if not cs: rows.append((b, "-", "NO CHECK COVERS IT")); continue
            print("== broken on purpose: " + b, flush=True); r = run(cs, b)
            rows += [(b, n, {"failed": "red, as it must", "passed": "STAYS GREEN: worthless", "never ran": "never ran"}[r[n][0]]) for n in cs]
        print("\n%-12s %-28s %s" % ("broken", "check", "")); [print("%-12s %-28s %s" % x) for x in rows]
        json.dump(rows, open(os.path.join(HERE, "..", "build", "prove.json"), "w"), indent=1); W.off = True; return
    r = run(names); W.off = True; n = {k: [x for x in r if r[x][0] == k] for k in ("passed", "failed", "never ran")}
    print("\nPASSED %d | FAILED %d | NEVER RAN %d | %.0f min" % (len(n["passed"]), len(n["failed"]), len(n["never ran"]), (time.time() - t0) / 60))
    for k in ("failed", "never ran"): [print("  %-9s %s: %s" % (k, x, r[x][1][:300])) for x in n[k]]
    json.dump(r, open(os.path.join(HERE, "..", "build", "suite.json"), "w"), indent=1); os._exit(0 if len(n["passed"]) == len(r) else 1)
