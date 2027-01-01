import sys, struct; sys.argv = ["x"]; sys.path[:0] = ["../suite"]
from mem import Mem; import facts2 as F
def runs(g):
    m = Mem(g); s = m.q(m.base + 0x623DF58); out = {}
    for at in (0xE0, 0xF0):
        e, n, cap = m.q(s + at), m.i(s + at + 8), m.i(s + at + 0xC); raw = m.rd(e, cap * 0x28) if e and 0 < cap < 1 << 20 else b""
        for i in range(len(raw) // 0x28):
            p, = struct.unpack_from("<Q", raw, i * 0x28); h, = struct.unpack_from("<I", raw, i * 0x28 + 0x20)
            if h and p: out[at, raw[i * 0x28 + 8:i * 0x28 + 24]] = p
    return m, out
if __name__ == "__main__":
    R = {g: runs(g) for g in ("host", "g1")}; print({g: len(r[1]) for g, r in R.items()})
    for a, b in (("host", "g1"), ("g1", "host")):
        m, r = R[a]; only = [k for k in r if k not in R[b][1]]; print("only at", a, len(only)); [print("   table %X" % at, F.guid(i), m.cls(r[at, i]), "+494 %r" % m.rd(r[at, i] + 0x494, 1)) for at, i in only[:40]]
