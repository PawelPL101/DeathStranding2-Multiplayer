import sys, struct, re, gdis as d
import struct as _s
_m = d.m; _pe = _s.unpack_from("<I", _m, 0x3C)[0]; _n = _s.unpack_from("<H", _m, _pe + 6)[0]; _o = _pe + 24 + _s.unpack_from("<H", _m, _pe + 20)[0]
secs = [(lambda vs, v, rs, p: (v, vs, p, rs))(*_s.unpack_from("<4I", _m, _o + 40 * i + 8)) for i in range(_n)]
B = 0x140000000; m = d.m[:]
def o2r(o): return next((o - p + v for v, vs, p, rs in secs if p <= o < p + rs), None)
def r2o(r): return next((r - v + p for v, vs, p, rs in secs if v <= r < v + max(vs, rs)), None)
def tables(name):
    o = m.find(b".?AV" + name.encode() + b"@@\0")
    if o < 0: return []
    td = o2r(o) - 0x10; out = []
    for x in re.finditer(re.escape(struct.pack("<I", td)), m):
        c = x.start() - 0xC
        if c < 0 or struct.unpack_from("<I", m, c)[0] != 1 or struct.unpack_from("<I", m, c + 0x14)[0] != (o2r(c) or 0): continue
        for y in re.finditer(re.escape(struct.pack("<Q", B + o2r(c))), m):
            vt = y.start() + 8; f = []
            while len(f) < 60:
                q = struct.unpack_from("<Q", m, vt + 8 * len(f))[0] - B
                if not d.va <= q < d.va + d.rs: break
                f.append(q)
            out.append((o2r(vt), struct.unpack_from("<I", m, c + 4)[0], f))
    return out
if __name__ == "__main__":
    for n in sys.argv[1:]:
        for vt, off, f in tables(n): print(n, "table %X (at +%X)" % (vt, off), " ".join("%X" % x for x in f))
