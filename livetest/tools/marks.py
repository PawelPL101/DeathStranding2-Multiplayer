import sys, struct; ARGS = sys.argv[1:]; sys.argv = ["x"]
from t import *
from mem import Mem
_m = {}
def own(g):
    m = Mem(g); a = m.q(m.base + 0x623E638); p = m.q(a + 0x7620); raw = m.rd(p, 100 * 0x70); out = []
    for i in range(100):
        r = raw[i * 0x70:(i + 1) * 0x70]
        if r[0x30] & 1: out.append(dict(slot=i, set="ABCDE"[r[0x60]] if r[0x60] < 5 else r[0x60], point=r[0x61], number=r[0x62], at=[round(v, 1) for v in struct.unpack_from("<3f", r, 0x10)], area=struct.unpack_from("<H", r, 0x2A)[0], waits=r[0x41], bits="%x" % struct.unpack_from("<I", r, 0x2C)[0], raw=r.hex()))
    return out
if __name__ == "__main__":
    for g in (ARGS or ("host", "g1")):
        l = own(g); print(g, len(l), "markers"); [print("  ", {k: v for k, v in x.items() if k != "raw"}) for x in l]
