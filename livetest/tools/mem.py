import ctypes, struct, numpy as np
from ctypes import wintypes as w
from ppl import ask
k = ctypes.WinDLL("kernel32", use_last_error=True); k.OpenProcess.restype = w.HANDLE
k.ReadProcessMemory.argtypes = [w.HANDLE, ctypes.c_void_p, ctypes.c_void_p, ctypes.c_size_t, ctypes.POINTER(ctypes.c_size_t)]
B = 0x140000000
class Mem:
    def __init__(s, who):
        s.pid = int(ask(who, "status")["pid"]); s.h = k.OpenProcess(0x410, False, s.pid); s.names = {}
        ps = ctypes.WinDLL("psapi"); m = (ctypes.c_void_p * 1)(); n = w.DWORD(); ps.EnumProcessModules.argtypes = [w.HANDLE, ctypes.c_void_p, w.DWORD, ctypes.c_void_p]
        ps.EnumProcessModules(s.h, m, 8, ctypes.byref(n)); s.base = m[0]
    def rd(s, a, n):
        b = ctypes.create_string_buffer(n); g = ctypes.c_size_t()
        return b.raw if a and k.ReadProcessMemory(s.h, a, b, n, ctypes.byref(g)) and g.value == n else None
    def q(s, a):
        b = s.rd(a, 8); return struct.unpack("<Q", b)[0] if b else 0
    def i(s, a):
        b = s.rd(a, 4); return struct.unpack("<i", b)[0] if b else 0
    def cls(s, o):
        v = s.q(o); 
        if v not in s.names:
            n = "?"
            c = s.q(v - 8); d = s.rd(c, 24) if c else None
            if d:
                t = s.rd(s.base + struct.unpack("<I", d[12:16])[0] + 16, 80); n = t.split(b"\0")[0].decode("latin1") if t else "?"
            s.names[v] = n + " %X" % (v - s.base)
        return s.names[v]
    def things(s, at, m):
        e = s.q(s.base + 0x623DEB0); t = s.q(e + 0x398); n = s.i(e + 0x3A4); b = s.rd(t, n * 0x20); out = {}
        if not b: return out
        a = np.frombuffer(b, dtype="<u8").reshape(-1, 4)
        for r in a:
            p = int(r[2])
            if p < 0x10000 or not (r[0] or r[1]): continue
            d = s.rd(p, 0x130)
            if not d: continue
            x = struct.unpack_from("<3d", d, 0xE8)
            if not all(abs(u - v) <= m for u, v in zip(x, at)): continue
            out["%016x%016x" % (int(r[0]), int(r[1]))] = (p, s.cls(p), tuple(round(v, 3) for v in x), "%x" % struct.unpack_from("<Q", d, 0x98)[0], d[0x100:0x124])
        return out
