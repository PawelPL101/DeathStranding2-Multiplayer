import sys; GA=sys.argv[1:]; sys.argv=["x","0"]
from t import *; from play import pad
import time,os
from PIL import Image
R="../testenv-runs/"+sorted(os.listdir("../testenv-runs"))[-1]+"/shots/"
B=GA[1].split(); T=float(GA[2]) if len(GA)>2 else 1.5; n=len(B); W=min(n,4)
o=Image.new("RGB",(400*W if n>1 else 800,227*((n+3)//4) if n>1 else 450))
for i,b in enumerate(B):
    if b!="-": pad(GA[0],buttons=b,ms=120)
    time.sleep(T); ask(GA[0],"shot C%d"%i); time.sleep(.7); s=ask(GA[0],"status")["game_state"]; print(i,b,s["phase"],s["area"],s["pos"],flush=True)
    im=Image.open(R+"C%d.png"%i).convert("RGB"); o.paste(im.resize((398,224) if n>1 else (798,449)),(i%4*400,i//4*227))
o.save(__import__("os").path.join(__import__("tempfile").gettempdir(), "state.png"))
