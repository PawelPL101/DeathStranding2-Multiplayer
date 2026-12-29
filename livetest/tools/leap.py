from t import *
from jitter import load
import sys
who=sys.argv[1] if len(sys.argv)>1 else "host"; type_=int(sys.argv[2]) if len(sys.argv)>2 else 1
for g in ("host","g1"):
    if g!=who and rides(g)["in"].strip("0"): pad(g,buttons="x",ms=1300); time.sleep(4)
if not rides(who)["in"].strip("0"): print("on",bool(get_on(who,type_)))
print("home",home(who) if who=="host" else home("host")); time.sleep(1)
drv="host"
threading.Thread(target=lambda: pad(who,rt=1,ms=5200),daemon=True).start(); time.sleep(3.2)
t0=time.perf_counter()*1000
threading.Thread(target=lambda: ask(who,"pad x 0 0 0 0 0 1 1300"),daemon=True).start()
tag="leap%d"%(int(time.time())%100000); names=[]
for i in range(16):
    n="%s-%02d"%(tag,i); shot(n); names.append(n); time.sleep(0.22)
time.sleep(1); r=[x for x in load(who) if t0-200<x[0]<t0+6000]
json.dump({"t0":t0,"names":names,"who":who},open("leap.json","w"))
print(len(r),"frames; in" ,[round(x[0]-t0) for x,y in zip(r[1:],r) if (x[1]!=y[1])])
s=status=ask(who,"status"); print(s["game_state"])
