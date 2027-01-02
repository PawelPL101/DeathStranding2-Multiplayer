import sys; MYA=sys.argv[1:]; sys.argv=["x","host","none"]
from mech import *
from mechlist import mechs
from mechlow import lows
from mechsee import table
from play import _scratch
def rax(g,line):
    r=ask(g,line); return int(r.get("rax","0"),16) if r.get("ok") else 0
def post_facts(g,kinds=(33,34,36,37)):
    M=Mem(g); o={}; s=_scratch(g)+0x180; seen={}
    for m in mechs(g,kinds):
        c=lows(M,m[5]); i=M.q(c+0x88)
        if i in (0,(1<<64)-1): print("no post",m[4]); continue
        if i not in seen:
            ask(g,"write 0x%x %s"%(s,struct.pack("<Q",i).hex())); e=rax(g,"call 0x1401783C0 0 0x%x 0 0 0"%s); part=rax(g,"call 0x14011FFA0 0x%x 0x%x 0 0 0"%(e+0xA0,M.base+0x4475510)) if e else 0
            loc=M.q(part+0x1440) if part else 0; f=M.q(loc+0x1F0) if loc else 0; seen[i]=(f,M.rd(f+0x10,16).hex() if f else None)
        o.setdefault(seen[i][1],[seen[i][0]]).append([round(v) for v in m[3]])
    return o
def value(g,f):
    M=Mem(g); return rax(g,"call 0x140182510 0x%x 0x%x 0x%x 0 0"%(M.q(M.base+0x62473C8),M.base+0x33FC0A8,f))&255
if __name__=="__main__":
    for g in ("host","g1"):
        M=Mem(g)
        for k,v in post_facts(g).items():
            print(g,k,"is",value(g,v[0]) if v[0] else None,"mechs",len(v)-1,v[1],flush=True)
            if MYA and k: ask(g,"call 0x14229C080 0x%x 0x%x 0x%x %s 0"%(M.q(M.base+0x62473C8),M.base+0x33FC0A8,v[0]+0x10,MYA[0]))
    if MYA:
        for i in range(4): time.sleep(2.5); print("t",i); table()
