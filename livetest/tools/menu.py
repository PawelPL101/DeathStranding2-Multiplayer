import sys; sys.argv=["x","0"]
from frames import *
from play import pad
from PIL import Image
import os
R="../testenv-runs/"+sorted(os.listdir("../testenv-runs"))[-1]+"/shots/"
o=Image.new("RGB",(1600,900))
for i,(b,ms) in enumerate((("back",120),("back",900),("start",120),("start",1200))):
    pad("host",buttons=b,ms=ms); time.sleep(1.6); ask("host","shot M%d"%i); time.sleep(.7)
    print(b,ms,ask("host","status")["game_state"]["bits"],flush=True)
    for _ in range(3):
        if ask("host","status")["game_state"]["phase"]=="world" and i==9: break
        pad("host",buttons="b",ms=100); time.sleep(.7)
    o.paste(Image.open(R+"M%d.png"%i).convert("RGB").resize((798,448)),(i%2*800,i//2*450))
o.save(__import__("os").path.join(__import__("tempfile").gettempdir(), "state.png"))
