import sys; MYA=sys.argv[1:]; sys.argv=["x","host","none"]
from mech import *
from mechlist import mechs
from mechlow import lows
def table(kinds=(33,34,36,37),near=200):
    MM={g:Mem(g) for g in ("host","g1")}; me=pos("host"); R={}
    for g in MM:
        for m in mechs(g,kinds):
            if math.dist(m[3],me[:3])>near: continue
            c=lows(MM[g],m[5]); R.setdefault(m[4],{})[g]=(m,MM[g].i(c+0x380),MM[g].i(c+0x68),c)
    P={g:{p["low"]:p for p in people(g,400)} for g in MM}
    for k,v in R.items():
        l=[k[:8]]
        for g in ("host","g1"):
            if g not in v: l.append(g+" -"); continue
            m,s,f,c=v[g]; p=next((x for q,x in P[g].items() if (int(q,16) if isinstance(q,str) else q)==c),None)
            l.append("%s k%d st%d fl%x %s %s"%(g,m[0],s,f,[round(x,1) for x in m[3]],"led%s known%s life%s"%(p["leads"],p["known"],p["life"]) if p else "asleep"))
        if len(v)==2: l.append("APART %.2f"%math.dist(v["host"][0][3],v["g1"][0][3]))
        print("  "," | ".join(l),flush=True)
if __name__=="__main__":
    for i in range(int(MYA[0]) if MYA else 1): print("t",i); table(); time.sleep(3)
