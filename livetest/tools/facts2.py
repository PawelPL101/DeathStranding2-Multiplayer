import sys, struct; sys.path.insert(0, "."); WHO = sys.argv[1:]; sys.argv = ["x"]
from mem import Mem
def u32(m, a): b = m.rd(a, 4); return struct.unpack("<I", b)[0] if b else 0
def contexts(m):
    db = m.q(m.base + 0x62473C8); e, cap = m.q(db + 0x10), 0
    n, cap = u32(m, db + 0x18), u32(m, db + 0x1C); raw = m.rd(e, cap * 0x20); out = {}
    for i in range(cap):
        r = raw[i * 0x20:i * 0x20 + 0x20]; p, h = struct.unpack_from("<Q", r, 16)[0], struct.unpack_from("<I", r, 24)[0]
        if h and p: out[r[:16]] = p
    return out, n
def table(m, c, at, size, val, flags, fmt):
    e, n, cap = m.q(c + at + 8), u32(m, c + at + 0x10), u32(m, c + at + 0x14); out = {}
    if not e or not cap or cap > 1 << 20: return out
    raw = m.rd(e, cap * size)
    for i in range(cap):
        r = raw[i * size:(i + 1) * size]
        if struct.unpack_from("<I", r, size - 4)[0]: out[r[:16]] = (struct.unpack_from(fmt, r, val)[0], r[flags])
    return out
def bools(m, c): return table(m, c, 0x48, 0x18, 0x10, 0x11, "<B")
def ints(m, c): return table(m, c, 0x18, 0x1C, 0x10, 0x14, "<i")
def guid(b): return "%08X" % struct.unpack("<I", b[:4])[0] + b[4:8].hex()
if __name__ == "__main__":
    M = {g: Mem(g) for g in ("host", "g1")}; glob = {g: M[g].rd(M[g].base + 0x33FC0A8, 16) for g in M}; C = {}
    for g, m in M.items(): C[g], n = contexts(m); print(g, "contexts", len(C[g]), "of", n, "| everybody's:", glob[g] in C[g])
    B = {g: bools(M[g], C[g][glob[g]]) for g in M}; I = {g: ints(M[g], C[g][glob[g]]) for g in M}
    for w, T in (("yes/no", B), ("numbers", I)):
        h, k = T["host"], T["g1"]; print(w, "host", len(h), "guest", len(k), "| kept in the save", sum(x[1] & 1 for x in h.values()), "| on only at the host", sum(1 for i, x in h.items() if x[0] and not k.get(i, (0,))[0]), "| only at the guest", sum(1 for i, x in k.items() if x[0] and not h.get(i, (0,))[0]))
