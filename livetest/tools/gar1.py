from lift1 import *
S = (-307.21, -984.26, 201.12)
def near(g, m): return ask(g, "doors %d" % m).get("near", [])
def pics(names, g, cols=3, out="zoom.png", w=640):
    time.sleep(1.2); r = max(glob.glob("../testenv-runs/*two"), key=os.path.getmtime) + "/shots/"; h = w * 9 // 16
    o = Image.new("RGB", (w * cols, h * ((len(names) + cols - 1) // cols)))
    for i, n in enumerate(names):
        try: o.paste(Image.open(r + n + "-" + g + ".png").convert("RGB").resize((w, h)), (i % cols * w, i // cols * h))
        except Exception as x: print(n, x)
    o.save("" + out)
if __name__ == "__main__":
    wake(); put("host", S[0], S[1], S[2] + .4, 0, exact=True); time.sleep(5); print("host", pos("host"), buttons("host"))
    ns = []
    for i in range(6): ask("host", "shot G%d-host" % i); ns.append("G%d" % i); pad("host", rx=.8, ms=600); time.sleep(1)
    for n in sorted(near("host", 45), key=lambda n: n[2]): print(n[0], n[2], n[4], n[5], n[6], n[7], n[8], [round(a - b, 1) for a, b in zip(n[9:12], S)], n[12])
    print(ask("host", "doors 9")["plates"]); pics(ns, "host")
