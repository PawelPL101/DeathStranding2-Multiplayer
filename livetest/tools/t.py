import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from play import *
from play import _ptr
def shot(name, games=("host", "g1")):
    return [ask(g, "shot %s-%s" % (name, g)).get("path") for g in games]
def rides(g, m=60):
    r = ask(g, "rides %d" % m)
    return r if r.get("ok") else plain_rides(g, m)
def plain_rides(g, far):
    from mem import Mem
    m = _plain.setdefault(g, Mem(g)); sam = _sam(m); M = m.q(m.base + 0x623FA20); near = []; at = pos(g)
    for i in range(min(m.i(M + 0x7950), 114)):
        v = m.q(M + 0x30 + i * 0x110 + 0xA0)
        if not v: continue
        p = struct.unpack("<3d", m.rd(v + 0xE8, 24))
        if math.dist(p, at[:3]) < far: near.append({"v": "%016X" % v, "type": m.i(v + 0x490), "at": list(p), "b8": "%016X" % (m.q(v + 0x5B8) or 0), "c0": "%016X" % (m.q(v + 0x5C0) or 0)})
    return {"ok": True, "in": "%016X" % (m.q(sam + 0x80) or 0), "near": near}
_plain = {}
def _sam(m):
    l = m.q(m.base + 0x623DF40); a = m.q(l + 0x40)
    for i in range(min(m.i(l + 0x38), 8)):
        p = m.q(a + 8 * i)
        if p and m.i(p + 0x70) == 0: return m.q(p + 0x48)
def show(g, m=60):
    r = rides(g, m)
    print(g, "in", r["in"][-8:], [(v["v"][-8:], v["type"], v["at"], "drv", v["b8"][-8:], "ctl", v["c0"][-8:], v["4e8"], v["4f4"]) for v in r["near"]])
def sheet(names, out, games=("host", "g1"), size=(640, 360)):
    from PIL import Image
    d = os.path.join(run_dir(), "shots"); time.sleep(1.0)
    s = Image.new("RGB", (size[0] * len(games), size[1] * len(names)))
    for y, n in enumerate(names):
        for x, g in enumerate(games):
            f = os.path.join(d, "%s-%s.png" % (n, g))
            if os.path.exists(f): s.paste(Image.open(f).convert("RGB").resize(size), (x * size[0], y * size[1]))
    s.save(out); print(out)
def near(g, type, m=80): return next((x for x in rides(g, m)["near"] if x["type"] == type), None)
def get_on(g, type, tries=6, r=2.2):
    for i in range(tries):
        v = near(g, type, 200)
        if not v: return None
        at = v["at"]; dx, dy = ((-r, 0), (r, 0), (0, r), (0, -r))[i % 4]
        put(g, at[0] + dx, at[1] + dy, at[2] + 0.5, math.atan2(-dy, -dx)); time.sleep(1.5)
        pad(g, buttons="x", ms=200); time.sleep(3.0)
        if rides(g)["in"][-8:] == v["v"][-8:]: return v
        if rides(g)["in"].strip("0"): pad(g, buttons="x", ms=900); time.sleep(2)
    return False
def off(g): pad(g, buttons="x", ms=900); time.sleep(2.5); return not rides(g)["in"].strip("0")
import threading
def track(g, seconds, out):
    end = time.time() + seconds
    while time.time() < end:
        s = ask(g, "status"); out.append((time.time(), s["game_state"]["pos"], s.get("his"), s["game_state"]["frame_max_ms"]))
def spread(pairs):
    d = [[a[i] - b[i] for i in range(3)] for a, b in pairs]
    j = [math.dist(x, y) for x, y in zip(d, d[1:])]
    l = [math.hypot(*x) for x in d]
    return "distance %.2f..%.2f m, jumps: most %.2f, mean %.3f (%d samples)" % (min(l), max(l), max(j), sum(j) / len(j), len(d))
def beside(g, sx=-2.3, sf=0.6):
    o = "host" if g == "g1" else "g1"
    r = rides(o, 5); v = next(x for x in r["near"] if x["v"][-8:] == r["in"][-8:]); at = v["at"]
    m = struct.unpack("9f", bytes.fromhex(ask(o, "read 0x%x 36" % (int(v["v"], 16) + 0x100))["hex"]))
    x, y = at[0] + m[0] * sx + m[3] * sf, at[1] + m[1] * sx + m[4] * sf
    put(g, x, y, at[2] + 0.4, math.atan2(at[1] - y, at[0] - x)); time.sleep(1.8)
def seatlog(g, n=2):
    import glob
    f = os.path.join(run_dir(), g, "ds2coop", "ds2coop.log")
    for l in [x for x in open(f, encoding="utf-8", errors="replace") if "second seat:" in x or "a real one here" in x or "FAULT" in x][-n:]: print(g, l[24:430].rstrip())

import math
def ahead(d,side=0,g="host"):
    r=rides(g,5); v=next(x for x in r["near"] if x["v"][-8:]==r["in"][-8:]); at=v["at"]
    m=struct.unpack("9f",bytes.fromhex(ask(g,"read 0x%x 36"%(int(v["v"],16)+0x100))["hex"]))
    return at,(at[0]+m[3]*d+m[0]*side,at[1]+m[4]*d+m[1]*side,at[2]+0.8+m[5]*d),math.atan2(-m[4],-m[3])
def lastlog(g,word,n=1):
    import glob,os,re
    run=max(glob.glob("../testenv-runs/*"),key=os.path.getmtime)
    l=[x for x in open(run+"/%s/ds2coop/ds2coop.log"%g,encoding="utf-8",errors="replace") if word in x][-n:]
    for x in l: print(g,re.sub(r"\b(\d{1,3}\.){3}\d{1,3}\b","<ip>",x.strip())[:420])
def settle(g="host"):
    pad(g,rt=1.0,ms=250); pad(g,lt=1.0,ms=900); time.sleep(2.5)
def home(g="host", at=(-426.6,-962.0,204.0), f=(0.114,0.9935), v=None):
    r=rides(g,300); v=v or next((x for x in r["near"] if x["v"][-8:]==r["in"][-8:]),None) or near(g,1,300); V=int(v["v"],16)
    b=struct.pack("<3d9fI",*at, f[1],-f[0],0, f[0],f[1],0, 0,0,1, 0)
    ask(g,"write 0x%X %s"%(V+0x7C0,b.hex())); x=int.from_bytes(bytes.fromhex(ask(g,"read 0x%X 4"%(V+0x4F4))["hex"]),"little")|0x10
    ask(g,"write 0x%X %s"%(V+0x4F4,x.to_bytes(4,"little").hex())); time.sleep(2.5); return next(c for c in rides(g,300)["near"] if c["v"]==v["v"])["at"]
