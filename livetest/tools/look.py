from t import *
import sys
from PIL import Image
g,out,ks=sys.argv[1],sys.argv[2],sys.argv[3:]; tag="l%d"%(int(time.time())%100000)
for i,k in enumerate(ks):
    d={}
    for p in k.split():
        a,b=p.split("="); d[a]=b if a=="buttons" else float(b)
    w=d.pop("wait",1.2); d["ms"]=int(d.get("ms",100))
    if len(d)>1: pad(g,**d)
    time.sleep(w); ask(g,"shot %s-%d"%(tag,i))
time.sleep(1); W,H=640,360; s=Image.new("RGB",(W*2,H*((len(ks)+1)//2)))
for i in range(len(ks)): s.paste(Image.open(os.path.join(run_dir(),"shots","%s-%d.png"%(tag,i))).convert("RGB").resize((W,H)),(i%2*W,i//2*H))
s.save(out); print(ask(g,"status")["game_state"]["phase"])
