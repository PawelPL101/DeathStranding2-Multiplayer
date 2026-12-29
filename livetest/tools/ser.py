import json,csv,math,sys
d=json.load(open("pts.json"))
from jitter import read
L={g:read(d["run"]+"/"+g+"/ds2coop/frames.csv") for g in("host","g1")}
def loc(r,c):
    f=r[16:19]; q=[r[c+i]-r[4+i] for i in range(3)]; n=math.hypot(f[0],f[1]); fx,fy=f[0]/n,f[1]/n
    return (q[0]*fy-q[1]*fx, q[0]*fx+q[1]*fy, q[2])
def show(g,a,b,step=1):
    r=[x for x in L[g] if a<=x[0]<=b]
    for p,q in list(zip(r,r[1:]))[::step]:
        dt=(q[0]-p[0])/1e3; v=math.dist(p[4:7],q[4:7])/dt; w=math.dist(p[7:10],q[7:10])/dt if q[1] else 0
        m=loc(q,10); h=loc(q,13); o=[q[4+i]-q[7+i] for i in range(3)] if q[1] else (0,0,0); f=q[16:19]
        print("%s %7.0f dt %4.1f in %d truck %5.2f want %5.2f m/s | truck-want along %5.2f z %5.2f | me side %5.2f fwd %5.2f up %5.2f | he side %5.2f fwd %5.2f up %5.2f"%(g,q[0]-d["in"],dt*1e3,q[3],v,w,o[0]*f[0]+o[1]*f[1],o[2],*m,*h))
