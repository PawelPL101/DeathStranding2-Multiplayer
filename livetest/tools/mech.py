import sys; WH=(sys.argv+["a"])[1]; sys.argv=["x","host","none"]
import struct,uuid,time,math
from tour import *
from mem import Mem
CAMPS=dict(a=((-1086,1319,138),(-1086,1290,150),"de2b6c75372c4c869f975402260b01dd"),b=((451,825,158),(430,800,170),"f84a3111c4e34573b0674f3808c927b3"),c=((-690,984,137),(-690,955,150),"3851a11a1055449fbc15740607c1eedd"),
 d=((-867,2163,166),(-867,2130,180),"5b515a35c95949eb812b409bc6c75e61"),deng=((1546,1102,148),(1500,1110,160),"c8abd344a2d449d28d3cd5d47cc4c96b"),dogs=((1651,-2581,160),(1620,-2581,175),"66e230eaf48c487a8e8601930a10e20d"),dog2=((1152,-3392,108),(1120,-3392,120),"44c6f57043e44e26b5503be244f065ce"))
B0=0x140000000
KIND={0x334E188:"soldier",0x3364068:"dog",0x334EB60:"bike",0x3359930:"deng",0x335FD08:"drone",0x3364F10:"human",0x33719F8:"neil",0x3363AC8:"bandit"}
def fact_at(M,guid):
    g=bytes.fromhex(guid); forms=(g,uuid.UUID(guid).bytes_le); m=M.q(M.base+0x623F130); n=M.i(m+0x128); a=M.q(m+0x130); done=set(); level=[]
    size=0x1e0
    for i in range(max(0,min(n,400))): level.append(a+size*i)
    for depth in range(5):
        nxt=[]
        for p in level:
            if p in done: continue
            done.add(p); d=M.rd(p,0x200)
            if not d: continue
            if d[0x10:0x20] in forms: return p
            for o in range(0,len(d)-8,8):
                q=struct.unpack_from("<Q",d,o)[0]
                if 1<<32<q<1<<47 and q%8==0: nxt.append(q)
        level=nxt[:60000]
    return 0
def wake(g,guid,on=0):
    M=Mem(g); f=fact_at(M,guid)
    if not f: return None
    ask(g,"call 0x%x 0x%x 0x%x 0x%x %d 0"%(B0+0x148D40,M.q(M.base+0x62473C8),f+0x10,f,on)); return hex(f)
from ppl import people
def seen(g):
    M=Mem(g); o={}
    for p in people(g,300):
        low=p["low"]; low=int(low,16) if isinstance(low,str) else low
        p["what"]=KIND.get(M.q(low)-M.base,"%X"%(M.q(low)-M.base)) if low else "?"
        o[p["spot"]]=p
    return o
def both(show=True):
    a,b=seen("host"),seen("g1"); r=[]
    for k in a:
        if k in b:
            x,y=a[k],b[k]; r.append((x["what"],round(math.dist([x[c] for c in "xyz"],[y[c] for c in "xyz"]),2),x["state"],y["state"],x["leads"],y["leads"],round(x["life"] or 0),round(y["life"] or 0)))
    if show:
        print("host sees",len(a),"g1 sees",len(b),"the same",len(r))
        for l in r[:30]: print("  %-8s apart %.2f stands %s/%s led %s/%s life %s/%s"%l)
    return r
if __name__=="__main__":
    camp,stand,guid=CAMPS[WH]
    for k,g in enumerate(("g1","host")): put(g,stand[0]+k*2,stand[1],camp[2]+35)
    time.sleep(14)
    print([pos(g)[:3] for g in ('host','g1')])
    M=Mem('host'); m=M.q(M.base+0x623F130); print('camps',M.i(m+0x128),[[round(v) for v in struct.unpack('<3d',M.rd(M.q(m+0x130)+0x1e0*i+0x10,24))] for i in range(4)])
    for g in ("host","g1"): print(g,"camp's fact",wake(g,guid),flush=True)
    time.sleep(6)
    for x in ("host","g1"): ask(x,"shot mech_%s_%s"%(WH,x))
    for i in range(4): both(); time.sleep(3)
