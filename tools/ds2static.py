import bisect
import struct
import sys

import capstone

DEFAULT_EXE = r'C:\Program Files (x86)\Steam\steamapps\common\DEATH STRANDING 2 - ON THE BEACH\DS2.exe'
KNOWN_STAMP = 0x6A3DAE46


class Image:
    def __init__(self, path=DEFAULT_EXE, check_version=True):
        with open(path, 'rb') as f:
            self.b = f.read()
        b = self.b
        pe = struct.unpack_from('<I', b, 0x3C)[0]
        self.stamp = struct.unpack_from('<I', b, pe + 8)[0]
        if check_version and self.stamp != KNOWN_STAMP:
            sys.exit(f'Unknown DS2.exe (PE stamp {self.stamp:#x}); refusing.')
        opt = pe + 24
        osz = struct.unpack_from('<H', b, pe + 20)[0]
        self.base = struct.unpack_from('<Q', b, opt + 24)[0]
        n = struct.unpack_from('<H', b, pe + 6)[0]
        self.secs = []
        for i in range(n):
            name, vs, va, rs, ra = struct.unpack_from('<8sIIII', b, opt + osz + i * 40)
            self.secs.append((name.rstrip(b'\0').decode(), va, vs, ra, rs))
        exc_rva, exc_size = struct.unpack_from('<II', b, opt + 112 + 3 * 8)
        o = self.off(exc_rva)
        rf = [struct.unpack_from('<III', b, o + i * 12) for i in range(exc_size // 12)]
        rf.sort()
        self.fbeg = [r[0] for r in rf]
        self.fend = [r[1] for r in rf]
        self.funwind = [r[2] for r in rf]
        self.md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_64)
        self.md.detail = False

    def off(self, rva):
        for _, va, vs, ra, rs in self.secs:
            if va <= rva < va + max(vs, rs):
                return rva - va + ra if rva - va < rs else None
        return None

    def section(self, rva):
        for name, va, vs, ra, rs in self.secs:
            if va <= rva < va + vs:
                return name
        return None

    def func_at(self, rva):
        i = bisect.bisect_right(self.fbeg, rva) - 1
        if i >= 0 and self.fbeg[i] <= rva < self.fend[i]:
            return self.fbeg[i], self.fend[i]
        return None

    def cstr(self, rva, limit=256):
        o = self.off(rva)
        if o is None:
            return None
        e = self.b.find(b'\0', o, o + limit)
        if e <= o:
            return None
        s = self.b[o:e]
        return s.decode('latin-1') if all(32 <= c < 127 for c in s) else None

    def disasm(self, beg, end):
        o = self.off(beg)
        return self.md.disasm(self.b[o:o + (end - beg)], self.base + beg)

    def rip_targets(self, ins):
        s = ins.op_str
        if 'rip' in s:
            import re
            m = re.search(r'\[rip ([+-]) (0x[0-9a-f]+|\d+)\]', s)
            if m:
                d = int(m.group(2), 0) * (1 if m.group(1) == '+' else -1)
                return ins.address + ins.size + d - self.base
        if ins.mnemonic in ('call', 'jmp') and s.startswith('0x'):
            return int(s, 16) - self.base
        return None
