from t import *
from jitter import load
import sys
def boarded():
    if not rides("host")["in"].strip("0"): print("host on",bool(get_on("host",1)))
    print("home",home("host")); settle("host"); print("on the ground",rides("host",5)["near"][0]["at"])
    for i in range(4):
        beside("g1"); pad("g1",buttons="x",ms=200); time.sleep(4.5)
        if rides("g1")["in"].strip("0"): return True
    return False
def shots(n0,n,step=0.22,dense=None):
    out=[]
    for i in range(n):
        x="%s-%02d"%(n0,i)
        if dense: time.sleep(max(0,dense[0]+i*dense[1]-(time.perf_counter()-T0)))
        shot(x); out.append(x)
        if not dense: time.sleep(step)
    return out
if __name__=="__main__":
    how=sys.argv[1]; print("g1 in",boarded()); tag="%s%d"%(how,int(time.time())%100000)
    if how=="leap":
        threading.Thread(target=lambda: ask("host","pad - 0 0 0 0 0 1 9000"),daemon=True).start(); time.sleep(2.0)
        t0=time.perf_counter()*1000; globals().update(T0=t0/1000); ask("g1","pad x 0 0 0 0 0 0 1300"); names=shots(tag,16,dense=(2.2,0.2))
    else:
        t0=time.perf_counter()*1000; ask("g1","pad x 0 0 0 0 0 0 1300"); time.sleep(1.6); ask("host","pad - 0 0 0 0 0 1 5000"); names=shots(tag,16)
    json.dump({"t0":t0,"names":names,"who":"g1"},open("leap.json","w")); time.sleep(1); seatlog("g1",3)
    time.sleep(2); seatlog("g1",1); a=pos("g1"); pad("g1",ly=1,ms=2500); time.sleep(1); b=pos("g1"); print("walks after it: %.1f m"%math.dist(a[:3],b[:3])); shot(tag+"-after")
