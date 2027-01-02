import sys; MYA=sys.argv[1:]; sys.argv=["x","-"]
from mem import Mem
from mechlist import mechs
import struct
LOW={0x334E188,0x3364068,0x334EB60,0x3359930}
def lows(M,e):
    d=M.rd(e+0xA0,0x20); n,a=None,None; r=[]
    for o in range(0,0x20,8):
        q=struct.unpack_from("<Q",d,o)[0]
        if 1<<32<q<1<<47:
            x=M.rd(q,0x400) or M.rd(q,0x100)
            if not x: continue
            for k in range(0,len(x)-7,8):
                c=struct.unpack_from("<Q",x,k)[0]
                if 1<<32<c<1<<47 and c%8==0 and M.q(c)-M.base in LOW: return c
    return None
if __name__=="__main__":
    M=Mem("host"); T=M.base+0x312C500
    for m in mechs("host",(33,36)):
        c=lows(M,m[5]); out=[]
        if c:
            d=M.rd(c,0x3A0)
            for o in range(0,0x60,8):
                q=struct.unpack_from("<Q",d,o)[0]
                x=M.rd(q,0x80) if 1<<32<q<1<<47 else None
                if x:
                    for k in range(0,0x80,8):
                        f=struct.unpack_from("<Q",x,k)[0]
                        if 1<<32<f<1<<47 and M.q(f)==T: out.append((hex(o),hex(k),M.rd(f+0x10,16).hex(),M.rd(f+0x28,1)[0]))
            print(m[0],"%x"%m[1],[round(v) for v in m[3]],"flags %x"%M.i(c+0x68),"state",M.i(c+0x380),out)
        else: print("no low",m[0])
