import sys; GA=sys.argv[1:]; sys.argv=["x","0"]
from t import *; from mem import Mem
import struct
B=0x140000000
def sysm(M): return M.q(M.q(M.base+0x623EB30)+0x10)
def infos(M,main=True):
    s=sysm(M); out=[]
    for c,a in ((0x38,0x40),):
        n=M.i(s+c); p=M.q(s+a)
        for i in range(min(n,4000)):
            x=M.q(p+8*i)
            if x<1<<16: continue
            d=M.rd(x,0x60); k=struct.unpack_from("<Q",d,0x28)[0]
            if main and (k>>32&0x3F)!=1: continue
            out.append(dict(at=x,id=k,run=struct.unpack_from("<H",d,0x22)[0]&255,open=d[0x20],started=struct.unpack_from("<H",d,0x30)[0],won=struct.unpack_from("<H",d,0x32)[0]))
    return sorted(out,key=lambda o:o["id"])
def find(M,k): return next(o for o in infos(M,False) if o["id"]==k)
def steps(M,o):
    r=M.q(o["at"]+0x18); n=M.i(r+0x18); a=M.q(r+0x20); on={M.q(M.q(M.q(r+0x30)+8*i)+0x10) for i in range(M.i(r+0x28))}; out=[]
    for i in range(min(n,200)):
        x=M.q(M.q(a+8*i)+0x10); out.append(dict(at=x,guid=M.rd(x+0x10,16).hex(),order=M.i(x+0x28),parent=M.q(x+0x30),first=M.rd(x+0xAA,1)[0],on=x in on))
    return sorted(out,key=lambda s:s["order"])
def start(g,M,o): return ask(g,"call 0x%x 0x%x 0x%x 0"%(B+0x13EF7D0,sysm(M)+0x210,o["at"])).get("rax")
def done(g,M,o): return ask(g,"call 0x%x 0x%x 0x%x 0"%(B+0x13EFC00,sysm(M)+0x210,o["at"])).get("rax")
def step(g,M,s,on): return ask(g,"call 0x%x 0x%x 0x%x %d"%(B+0x13BDAD0,M.q(M.base+0x623EB40),s["at"],on)).get("rax")
if __name__=="__main__":
    g=GA[0]; M=Mem(g); w=GA[1]
    if w=="list":
        for o in infos(M): print("%016X run %02X open %d started %d won %d"%(o["id"],o["run"],o["open"],o["started"],o["won"]))
    else:
        o=find(M,int(GA[2],16))
        if w=="steps":
            for i,s in enumerate(steps(M,o)): print(i,s["order"],s["guid"][:8],"first" if s["first"] else "","ON" if s["on"] else "","under %s"%(M.rd(s["parent"]+0x10,4).hex() if s["parent"] else "-"))
        if w=="start": print(start(g,M,o))
        if w=="done": print(done(g,M,o))
        if w=="step": print(step(g,M,steps(M,o)[int(GA[3])],GA[4]=="on"))
