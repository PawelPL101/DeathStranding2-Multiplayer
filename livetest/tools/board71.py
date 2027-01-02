import sys; sys.argv=["x"]
from t import *
from ride2 import *
from mem import Mem
import struct
def cam(m):
    l=m.q(m.base+0x623DF40); n=m.i(l+0x38); a=m.q(l+0x40)
    for i in range(min(n,8)):
        p=m.q(a+8*i)
        if p and m.i(p+0x70)==0: return p
    return 0
def xyz(m,e): 
    b=m.rd(e+0xE8,24); return struct.unpack("<3d",b) if b else None
def view(m):
    p=cam(m); n=m.i(p+0xF0); return m.q(m.q(p+0xF8)+0x80*(n-1))-0x20 if n>0 else 0
def track(g,secs):
    m=Mem(g); t0=time.time(); o=[]
    while time.time()-t0<secs:
        e=view(m); c=xyz(m,e) if e else None; s=pos(g)[:3]
        if c: o.append((round(time.time()-t0,2),round(math.dist(c,s),2),[round(a-b,1) for a,b in zip(c,s)],round(s[0],1),round(s[1],1)))
        time.sleep(.06)
    return o
def getoff(g):
    pad(g,buttons="x",ms=1400); time.sleep(5)
if __name__=="__main__":
    for g in ("g1","host"):
        if rides(g)["in"].strip("0"): getoff(g)
    print("host drives:"); H=[]; th=threading.Thread(target=lambda:H.extend(track("host",9)),daemon=True); th.start(); print(bool(get_on("host",1))); th.join()
    print(" ".join("%.1f:%.1f"%(a,b) for a,b,*_ in H[::3]))
    settle("host"); beside("g1"); G=[]; th=threading.Thread(target=lambda:G.extend(track("g1",7)),daemon=True); th.start(); time.sleep(.6); pad("g1",buttons="x",ms=200); th.join(); print("g1 in",rides("g1")["in"])
    print(" ".join("%.1f:%.1f"%(a,b) for a,b,*_ in G[::2]))
