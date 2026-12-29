from t import *
from jitter import load
import json
from PIL import Image
d=json.load(open("leap.json")); D=os.path.join(run_dir(),"shots"); W=480; H=270; c=4
N=d["names"]; s=Image.new("RGB",(W*c,H*((len(N)+c-1)//c)))
o={"host":"g1","g1":"host"}[d["who"]]; g=sys.argv[1] if len(sys.argv)>1 else d["who"]
for i,n in enumerate(N):
    f=os.path.join(D,"%s-%s.png"%(n,g))
    if os.path.exists(f): s.paste(Image.open(f).convert("RGB").resize((W,H)).point(lambda v:min(255,int((v/255)**0.6*255))),(i%c*W,i//c*H))
out=os.path.join(run_dir(),"leap-%s.png"%g); s.save(out); print(out)
r=[x for x in load(d["who"]) if d["t0"]-300<x[0]<d["t0"]+6000]
for p,q in list(zip(r,r[1:]))[::4]:
    f=q[16:19]; al=lambda a,b:sum((a[i]-b[i])*f[i] for i in range(3))
    dt=(q[0]-p[0])/1000; me=q[10:13]; m0=p[10:13]; T=q[4:7]
    print("%5.0f in %d truck %.1f m/s | me %.1f m/s | me to truck fwd %.2f side %.2f up %.2f"%(q[0]-d["t0"],q[1],math.dist(T,p[4:7])/dt,math.dist(me,m0)/dt,al(me,T),(me[0]-T[0])*f[1]-(me[1]-T[1])*f[0],me[2]-T[2]))
