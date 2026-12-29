from t import *
import json
def watch(g,a,ms=700,how="w",n=8):
    r=ask(g,"watch 0x%X %d %s %d"%(a,ms,how,n),ms/1000+15); print(g,"touched",r.get("all"),"times",r.get("error",""))
    for w in sorted(r.get("ways",[]),key=lambda w:-w["count"]): print("x%d thread %d last %.1f  %s"%(w["count"],w["thread"],w["last"],w["way"]))
if __name__=="__main__":
    def own():
        r=rides("host"); return next((c for c in r["near"] if c["v"][-8:]==r["in"][-8:]),None)
    if not own(): get_on("host",1)
    pad("host",rt=1,ms=2500,wait=3)
    h=own(); v=min((c for c in rides("g1",300)["near"] if c["type"]==1),key=lambda c:math.dist(c["at"],h["at"])); print(h["at"],v["at"])
    V=int(v["v"],16); HV=int(h["v"],16)
    pad("host",rt=0.6,ms=9000,wait=0.5)
    watch("g1",V+0xF0); watch("g1",V+0x788); print("host's own"); watch("host",HV+0xF0)
