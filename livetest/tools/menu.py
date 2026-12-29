from t import *
import sys
from PIL import Image
def go(g,out,keys):
    tag="u%d"%(int(time.time())%100000); names=[]
    for i,k in enumerate(keys):
        if k.startswith("wait:"): time.sleep(float(k[5:]))
        else: pad(g,buttons=k,ms=80); time.sleep(.8)
        n="%s-%02d-%s"%(tag,i,g); ask(g,"shot "+n); names.append(n)
    time.sleep(1); W,H,c=960,540,2; s=Image.new("RGB",(W*c,H*((len(names)+c-1)//c)))
    for i,n in enumerate(names):
        f=os.path.join(run_dir(),"shots",n+".png")
        if os.path.exists(f): s.paste(Image.open(f).convert("RGB").resize((W,H)),(i%c*W,i//c*H))
    s.save(out)
if __name__=="__main__": go(sys.argv[1],sys.argv[2],sys.argv[3:])
