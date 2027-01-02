import sys; A=sys.argv[1] if len(sys.argv)>1 else "host"; W="g1" if A=="host" else "host"; ONLY=sys.argv[2:]; sys.argv=["x"]
from board71 import *
import inspect
exec('def equip'+open('gren.py').read().split('def equip')[1].split('if __name__')[0])
import re
def twins(g):
    f=os.path.join(run_dir(),g,"ds2coop","ds2coop.log"); L=[l for l in open(f,encoding="utf-8",errors="replace") if "[link" not in l and "heard twice" in l]
    return {(a.strip(),c):int(b) for a,b,c in re.findall(r"\| (\S+) x(\d+) (\S+(?: body)?\+\S+(?: body)?)",L[-1] if L else "")}
def step(name,do):
    if ONLY and name not in ONLY: return
    time.sleep(5.2); b={g:twins(g) for g in (A,W)}
    try: do()
    except Exception as e: print(name,"FAILED",e); return
    time.sleep(5.4); 
    for g in (A,W):
        n=twins(g); d={k:n[k]-b[g].get(k,0) for k in n if n[k]>b[g].get(k,0)}
        print("%-9s %-4s"%(name,g)," | ".join("%s %s x%d"%(k[0].replace("sd_sfx_",""),k[1],v) for k,v in sorted(d.items(),key=lambda x:-x[1])[:9]) or "-",flush=True)
def beside_():
    p=pos(A); put(W,p[0]+2.6,p[1]+1.5,p[2]+.4); time.sleep(1.5)
def jump():
    for i in range(3): pad(A,0,1,300,buttons="a"); time.sleep(1.6)
def scan(): pad(A,buttons="lb",ms=80); time.sleep(5)
def walk(): pad(A,0,1,1500); time.sleep(.3); pad(A,0,-1,1500)
def crouch(): pad(A,buttons="rb",ms=100); time.sleep(1.2); pad(A,buttons="rb",ms=100)
def strand(): equip(A,-.85,-.5,0); pad(A,lt=1,ms=1200); time.sleep(.5); pad(A,buttons="right",ms=100)
def car():
    get_on(A,1); time.sleep(4); ask(A,"pad - 0 0 0 0 0 1 2500"); time.sleep(2.6); pad(A,lt=1,ms=1500); time.sleep(1); 
def carout(): pad(A,buttons="x",ms=1400); time.sleep(5)
if __name__=="__main__":
    for g in (A,W):
        if rides(g)["in"].strip("0"): getoff(g)
    beside_()
    for n,f in (("stand",lambda:time.sleep(3)),("walk",walk),("jump",jump),("crouch",crouch),("scan",scan),("strand",strand)): step(n,f)
    step("car",car); step("carout",carout)
