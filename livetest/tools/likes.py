import sys, struct; A = sys.argv[1:]; sys.argv = ["x"]
from t import *
from mem import Mem
def table(g):
    m = Mem(g); L = m.q(m.base + 0x623F9B8); t = m.q(L); n = m.i(t); p = m.q(t + 8); ps = struct.unpack("<%dQ" % n, m.rd(p, 8 * n)) if 0 < n < 20000 else (); out = []
    for a in ps:
        r = m.rd(a, 0xC0) if a else None
        if not r: continue
        u = lambda o, f="<i": struct.unpack_from(f, r, o)[0]
        out.append(dict(id=u(0), user=u(4), total=u(8), given=u(0xC), c10=u(0x10), at=struct.unpack_from("<3d", r, 0x18), name=u(0x58, "<Q"), type=r[0x64], entity=u(0xA8, "<Q"), flags=u(0xB8)))
    return out
def vehicles(g):
    import modvar; m = Mem(g); me = ask(g, "status"); out = []
    for x in m.things(me["pos"][:3] if "pos" in me else None, 120).values():
        k = m.i(x[0] + 0x498)
        if "Vehicle" in str(x[1]) or "Truck" in str(x[1]) or "Bike" in str(x[1]): out.append((hex(x[0]), x[1], "kind", k, "type", m.i(x[0] + 0x490), [round(v, 1) for v in x[2][:3]], x[3]))
    return out
if __name__ == "__main__":
    for g in (A or ("host", "g1")):
        t = table(g); from collections import Counter; print(g, len(t), "records, by type", sorted(Counter(r["type"] for r in t).items()))
        p = ask(g, "status"); p = p.get("pos") or p["game_state"].get("pos")
        for r in sorted(t, key=lambda r: math.dist(r["at"], p[:3]))[:10]: print("   %4.0f m" % math.dist(r["at"], p[:3]), {k: (hex(v) if k in ("name", "entity", "flags") else v) for k, v in r.items() if k != "at"})
