import sys; MYA=sys.argv[1:]; sys.argv=["x","-"]
from mem import Mem
import struct
def mechs(g,kinds=(33,34,35,36,37,38,43,49,29,51,53)):
    M=Mem(g); w=M.q(M.base+0x623DEB0); r=[]
    for k in kinds:
        t=w+0x20E0+k*0xE8; n,l=M.i(t+0xD8),M.q(t+0xE0)
        for i in range(max(0,min(n,3000))):
            e=M.q(l+i*8)
            if not e: continue
            d=M.rd(e,0x2A0)
            if d: r.append((k,struct.unpack_from("<Q",d,0x10)[0],struct.unpack_from("<Q",d,0x98)[0],struct.unpack_from("<3d",d,0xE8),d[0x288:0x298].hex(),e))
    return r
if __name__=="__main__":
    for g in (MYA or ("host","g1")):
        for k,i,f,at,gu,e in mechs(g): print(g,k,"id %x flags %x"%(i,f),[round(v,1) for v in at],gu)
