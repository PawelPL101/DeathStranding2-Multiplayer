# Copyright (C) 2026 TrollTaylor and contributors, GPL-3.0. Stranded Together 2.
# Includes code from Stranded Together 2 by TrollTaylor, https://github.com/TrollTaylor/stranded-together-2 (changed for Death Stranding 2: Multiplayer).
import json, os, sys, time
args = sys.argv[1:]
game = None
if args and args[0] == "-g":
    game = args[1]; args = args[2:]
runs = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "testenv-runs")
def step(json_text):
    run = os.path.join(runs, max(d for d in os.listdir(runs) if d[:2] == "20")); f = os.path.join(run, "next-step.json")
    with open(f + ".tmp", "w", encoding="utf-8") as o: o.write(json_text)
    os.replace(f + ".tmp", f)
    while os.path.exists(f): time.sleep(0.05)
    return open(os.path.join(run, "steps.jsonl"), encoding="utf-8").read().splitlines()[-1]
if args and all(a.startswith("run ") for a in args):
    for a in args: print(step(a[4:]))
    sys.exit()
pipes = [p for p in os.listdir(r"\\.\pipe") if p.startswith("st2-") and (game is None or p.endswith("-" + game))]
if not pipes:
    sys.exit("no game is running")
def ask(line):
    for _ in range(50):
        try:
            with open(r"\\.\pipe\%s" % pipes[0], "r+b", buffering=0) as f:
                f.write((line + "\n").encode())
                b = b""
                while not b.endswith(b"\n"):
                    c = f.read(65536)
                    if not c: break
                    b += c
                return b.decode("utf-8", "replace").strip()
        except OSError:
            time.sleep(0.1)
    return "no answer"
for a in args:
    if a.startswith("sleep "):
        time.sleep(float(a[6:])); continue
    if a.startswith("until "):
        w = a.split(); path, value = w[1].split("="); end = time.time() + (float(w[2]) if len(w) > 2 else 60); t = time.time()
        while True:
            v = json.loads(ask("status"))
            for k in path.split("."): v = v.get(k) if isinstance(v, dict) else None
            if str(v).lower() == value.lower(): print("%s after %.1f s" % (w[1], time.time() - t)); break
            if time.time() > end: print("TIMEOUT: %s is %s" % (path, v)); sys.exit(1)
            time.sleep(0.25)
        continue
    r = ask(a)
    if a == "status":
        s = json.loads(r); r = json.dumps({k: s[k] for k in ("state", "why", "apart", "his", "rides", "people", "game_state", "errors") if k in s})
    print(r)
