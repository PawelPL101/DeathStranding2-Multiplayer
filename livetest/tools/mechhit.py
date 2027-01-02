import sys; MYQ=sys.argv[1:]; sys.argv=["x","host","none"]
from mechwake import *
from hold import hold
import play
B0=0x140000000
MM={g:Mem(g) for g in ("host","g1")}
def harm(M,e):
    c=M.q(e+0xA8)
    for j in range(M.i(e+0xA0)):
        p=M.q(c+8*j)
        if "DamageComponent" in (M.cls(p) or ""): return p
def info(g,k):
    for m in mechs(g,(33,34,36,37)):
        if m[4]==k:
            p=harm(MM[g],m[5]); l=MM[g].q(p+0x168) if p else 0; L=struct.unpack("<2f",MM[g].rd(l+0x34,8)) if l else (0,0)
            return round(L[0]),round(L[1]),"st%d"%MM[g].i(lows(MM[g],m[5])+0x380),m
def entity(g):
    M=MM[g]; w=M.q(M.base+0x623DEB0); t=w+0x20E0; return M.q(M.q(t+0xE0))
ATT=[0x26C]
def pick(g):
    M=MM[g]; o=[]
    for n in range(1,0x337):
        a=rax(g,"call 0x141FBE9C0 0 %d 0 0 0"%n)
        if a:
            d=struct.unpack("<2f",M.rd(a+0x38,8))
            if d[0]>=100: o.append((hex(n),d))
    return o
def hit(g,k,a):
    M=MM[g]; i=info(g,k); r=play._scratch(g)+0x400; r+=-r%32
    ask(g,"call 0x%x 0x%x"%(B0+0xBAFA10,r)); ask(g,"write 0x%x %s"%(r,struct.pack("<f",a).hex())); ask(g,"write 0x%x %s"%(r+0x20,struct.pack("<3d",*i[3][3]).hex())); ask(g,"write 0x%x 01"%(r+0xFA)); me=M.q(M.q(M.q(M.base+0x623DF40)+0x40)); body=entity(g); ask(g,"write 0x%x %s"%(r+0xA8,struct.pack("<H",ATT[0]).hex())); ask(g,"write 0x%x %s"%(r+0xB0,struct.pack("<QQ",M.q(body+0x320),body+0x20).hex()))
    print(g,"hits",k[:4],"for",a,ask(g,"call 0x%x 0x%x 0x%x"%(B0+0x18B5C30,harm(M,i[3][5])+0x60,r)).get("ok"),flush=True)
def show(k): print("   ",k[:4]," host",info("host",k)[:3]," guest",info("g1",k)[:3],"apart %.2f"%math.dist(info("host",k)[3][3],info("g1",k)[3][3]),flush=True)
if __name__=="__main__":
    x,y=(float(MYQ[0]),float(MYQ[1])) if len(MYQ)>2 else (905,420)
    print(hold({"host":(x,y,149),"g1":(x+3,y,149)},9),flush=True); time.sleep(3)
    for g in MM:
        MM[g]=Mem(g)
        for k,v in post_facts(g).items():
            if k: ask(g,"call 0x14229C080 0x%x 0x%x 0x%x 0 0"%(MM[g].q(MM[g].base+0x62473C8),MM[g].base+0x33FC0A8,v[0]+0x10))
    time.sleep(9)
    if "pick" in MYQ: print(pick("g1")[:60])
    print("me",[(hex(MM[g].q(entity(g)+0x320)),MM[g].cls(entity(g))) for g in MM])
    near=sorted((m for m in mechs("host",(33,36)) if m[3][0]<1050),key=lambda m:m[0]); dog=[m[4] for m in near if m[0]==36]; sol=[m[4] for m in near if m[0]==33]; print("dogs",len(dog),"soldiers",len(sol))
    for k in (dog[0],sol[0]):
        show(k); L=info("host",k)[1]
        hit("g1",k,L*.2); time.sleep(2); show(k); hit("host",k,L*.1); time.sleep(2); show(k)
        hit("g1",k,L*2); 
        for i in range(4): time.sleep(1.2); show(k)
