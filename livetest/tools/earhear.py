import sys, os, json, glob, math, time
import numpy as np
from t import *
class Ear:
    def __init__(s,g): s.g=g
    def start(s,wait=12):
        a=ask(s.g,"ear on"); t=time.time()
        while not ask(s.g,"ear look").get("open"):
            if time.time()-t>wait: raise SystemExit("no ear: %s"%ask(s.g,"ear look"))
            time.sleep(.3)
        ask(s.g,"ear on"); s.t0=time.time(); return s
    def stop(s,name=None):
        a=ask(s.g,"ear off"); R=sorted(glob.glob("../testenv-runs/2*"))[-1]; p=[x for x in glob.glob(R+"/**/ear.raw",recursive=True) if (os.sep+s.g+os.sep) in x or "shots" in x]; p=max(p,key=os.path.getmtime)
        x=np.fromfile(p,dtype="<f4" if a["bits"]==32 else "<i2").astype(np.float64); n=a["channels"]; x=x[:len(x)//n*n].reshape(-1,n); s.rate=a["rate"]; s.x=x; s.info=a
        k=s.rate//50; m=len(x)//k; e=(x[:m*k]**2).reshape(m,k,n).mean(1).sum(1); return 10*np.log10(e+1e-12)
if __name__=="__main__":
    g=sys.argv[1]; e=Ear(g).start(); time.sleep(float(sys.argv[2])); d=e.stop(); print(e.info); print("seconds",len(d)/50,"loudest %.1f dB, middle %.1f, quietest %.1f"%(d.max(),np.median(d),d.min())); print([round(float(d[i:i+25].max())) for i in range(0,len(d),25)])
