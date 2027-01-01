import mmap,struct,capstone
_f=open(__import__("os").environ.get("DS2_EXE","C:/Program Files (x86)/Steam/steamapps/common/DEATH STRANDING 2 - ON THE BEACH/DS2.exe"),"rb"); m=mmap.mmap(_f.fileno(),0,access=mmap.ACCESS_READ)
pe=struct.unpack_from("<I",m,0x3c)[0]; oh=struct.unpack_from("<H",m,pe+20)[0]; va,rs,ra=struct.unpack_from("<III",m,pe+24+oh+12)
md=capstone.Cs(capstone.CS_ARCH_X86,capstone.CS_MODE_64)
def dis(a,n=60):
    print("-----",hex(a))
    for k,i in enumerate(md.disasm(m[ra+a-va:ra+a-va+n*8],a)):
        print("%x %s %s"%(i.address,i.mnemonic,i.op_str))
        if k>=n or i.mnemonic=="int3": break
_t = m[ra:ra+rs]
def callers(x):
    r = []
    for op in (b"\xe8", b"\xe9"):
        i = _t.find(op)
        while i >= 0:
            if i + 5 <= len(_t) and va + i + 5 + struct.unpack_from("<i", _t, i + 1)[0] == x: r.append(va + i)
            i = _t.find(op, i + 1)
    return r
def start(a):
    while not (_t[a - va - 1] == 0xCC and _t[a - va - 2] == 0xCC): a -= 1
    return a
def refs(x):
    r = []
    for i in range(0, 0): pass
    import numpy as np
    b = np.frombuffer(_t, np.uint8); d = (b[:-3].astype(np.int64) | b[1:-2].astype(np.int64) << 8 | b[2:-1].astype(np.int64) << 16 | b[3:].astype(np.int64) << 24); d = np.where(d >= 1 << 31, d - (1 << 32), d)
    return [int(k) + va for k in np.nonzero(d + np.arange(len(d)) + va + 4 == x)[0]]
def show(a, b):
    for i in md.disasm(m[ra+a-va:ra+b-va], a): print("%x %s %s" % (i.address, i.mnemonic, i.op_str))
