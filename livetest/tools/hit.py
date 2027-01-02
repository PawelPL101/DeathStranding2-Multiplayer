import sys; H=sys.argv[1:]; sys.argv=["x","0"]
from ep import *; import play
def bodies(M,k):
    w=M.q(M.base+0x623DEB0); t=w+0x20E0+k*0xE8; n=M.i(t+0xD8); a=M.q(t+0xE0); return [e for e in (M.q(a+8*i) for i in range(min(n,40))) if e and M.q(e+0x320)>>56==k]
def harm(M,e):
    c=M.q(e+0xA8)
    for j in range(M.i(e+0xA0)):
        p=M.q(c+8*j)
        if "DamageComponent" in (M.cls(p) or ""): return p
def life(M,e):
    p=harm(M,e); l=M.q(p+0x168) if p else 0
    return struct.unpack("<2f",M.rd(l+0x34,8)) if l else None
def hit(g,k,amount,by=None,sort=None):
    M=Mem(g); 
    for e in bodies(M,k):
        L=life(M,e)
        if not L or L[0]<=0: continue
        r=play._scratch(g)+0x400; r+=-r%32; ask(g,"call 0x%x 0x%x"%(B+0xBAFA10,r)); ask(g,"write 0x%x %s"%(r,struct.pack("<f",amount).hex())); ask(g,"write 0x%x %s"%(r+0x20,M.rd(e+0xE8,24).hex())); ask(g,"write 0x%x 01"%(r+0xFA))
        if by is not None: ask(g,"write 0x%x %s"%(r+0xB0,struct.pack("<Q",by).hex()))
        if sort is not None: ask(g,"write 0x%x %s"%(r+0xA8,struct.pack("<H",sort).hex()))
        ask(g,"call 0x%x 0x%x 0x%x"%(B+0x18B5C30,harm(M,e)+0x60,r)); return L
if __name__=="__main__" and H:
    k=int(H[1]); show=lambda t: print(t,{g:[(life(Mem(g),e),[round(v,1) for v in struct.unpack("<3d",Mem(g).rd(e+0xE8,24))],"dead" if Mem(g).q(e+0x98)>>8&1 else "") for e in bodies(Mem(g),k)] for g in ("host","g1")},flush=True)
    show("before"); print(hit(H[0],k,float(H[2]))); time.sleep(1.2); show("after ")
