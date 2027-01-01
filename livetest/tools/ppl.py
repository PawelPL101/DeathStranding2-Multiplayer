from t import *
import sys, collections
def people(g, m=3000): return [dict(zip("id file spot kind type x y z state aside known other leads low life mind".split(), x)) for x in ask(g, "people %g" % m).get("near", [])]
def groups(ps, r=150):
    out = []
    for p in ps:
        for q in out:
            if abs(q[0]["x"]-p["x"]) < r and abs(q[0]["y"]-p["y"]) < r: q.append(p); break
        else: out.append([p])
    return out
if __name__ == "__main__":
    m = float(sys.argv[1]) if len(sys.argv) > 1 else 3000
    for g in ("host", "g1"):
        print(g, [round(v) for v in pos(g)[:3]])
        for q in groups([p for p in people(g, m) if p["kind"] == 1]):
            print("  type", q[0]["type"], "at %5.0f %5.0f %4.0f" % (q[0]["x"], q[0]["y"], q[0]["z"]), "all", len(q), "there", sum(not p["aside"] for p in q), "aside", sum(p["aside"] for p in q), "files", len({p["file"] for p in q}))
