from ppl import *
import math, glob, os, time, struct, play
from PIL import Image
P = (-441.29, -1123.10, 195.35)
def face(g, x, y, z):
    a = math.atan2(P[1] - y, P[0] - x); put(g, x, y, z, a, exact=True)
def buttons(g):
    s = play._ptr(g, play._ptr(g, 0x14A1DED00) + 0x18); b = bytes.fromhex(ask(g, "read %d %d" % (s + 0x28, 0xB8 * 5))["hex"])
    return [hex(struct.unpack_from("i", b, i * 0xB8 + 4)[0]) for i in range(5) if b[i * 0xB8 + 0x8C]]
def sheet(names, out=__import__("os").path.join(__import__("tempfile").gettempdir(), "zoom.png"), w=800):
    time.sleep(1.2); r = max(glob.glob("../testenv-runs/*two"), key=os.path.getmtime) + "/shots/"; h = w * 9 // 16
    o = Image.new("RGB", (w * 2, h * len(names)))
    for i, n in enumerate(names):
        for k, g in enumerate(("host", "g1")):
            try: o.paste(Image.open(r + n + "-" + g + ".png").convert("RGB").resize((w, h)), (k * w, i * h))
            except Exception as x: print(n, g, x)
    o.save(out)
def wake():
    for g in ("host", "g1"):
        if buttons(g) == ["0x3c"]: pad(g, buttons="x", ms=200)
    time.sleep(4)
    for g in ("host", "g1"): pad(g, buttons="rb", ms=200)
    time.sleep(3)
if __name__ == "__main__":
    wake()
    face("host", P[0], P[1] + 1.0, P[2] + .4); face("g1", P[0] + 6, P[1] + 6, P[2] + .4); time.sleep(3)
    print("host", pos("host"), buttons("host"), "g1", pos("g1"), buttons("g1")); shot("b1")
    for d in ((0, -1.5), (0, 3), (-3, 0), (3, 0)):
        face("host", P[0] + d[0], P[1] + d[1], P[2] + .4); time.sleep(1.6); print(d, pos("host"), buttons("host"))
    shot("b2"); sheet(["b1", "b2"])
