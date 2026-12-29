from t import *
from jitter import load
import sys
def on_it(g): r=rides(g,300); return next((x for x in r["near"] if x["v"][-8:]==r["in"][-8:]),None)
def mine(g,kind):
    for x in rides(g,99999)["near"]:
        owner=int(ask(g,"read 0x%x 1"%(int(x["v"],16)+0x498))["hex"],16)
        if x["type"]==kind and owner!=4: return x,owner
    return None,0
def fetch(g,at,v):
    try: home(g,at=at,v=v)
    except StopIteration: pass
def ready(g,kind,at):
    v,owner=mine(g,kind)
    if not v: print("made",ask(g,"make %d %g %g %g"%(kind,at[0]+3,at[1],at[2]+.5))); time.sleep(6); v,owner=mine(g,kind)
    if owner==3: ask(g,"write 0x%x 01000000"%(int(v["v"],16)+0x498))
    k=0
    for x in rides(g,300)["near"]:
        if x["v"]!=v["v"] and math.dist(x["at"][:2],at[:2])<30: k+=1; home(g,at=(at[0]-40,at[1]-12*k,at[2]+3),v=x)
    fetch(g,at,v); time.sleep(2)
def start(g,at):
    for lower in (0,.5,.9,1.1):
        z=at[2]-lower; home(g,at=(at[0],at[1],z),v=on_it(g)); pad(g,rt=1.0,ms=250); pad(g,lt=1.0,ms=700); time.sleep(1.5)
        if abs(on_it(g)["at"][2]-z)>.05: return True
    return False
def jumps(rows,c=4):
    o=[]
    for a,b,d in zip(rows,rows[1:],rows[2:]):
        t1,t2=b[0]-a[0],d[0]-b[0]; o.append(100*math.dist([b[c+i]+(b[c+i]-a[c+i])*t2/t1 for i in range(3)],d[c:c+3]))
    return sorted(o)
def way(rows): return sum(math.dist(a[4:7],b[4:7]) for a,b in zip(rows,rows[1:]))
def tell(name,j,m): print("NOT DRIVEN: " if m<10 else "","%-22s %4d m, %4d frames | off the straight line: mean %.2f  95%% %.1f  largest %.1f cm"%(name,m,len(j),sum(j)/len(j),j[int(.95*len(j))],j[-1]) if j else name+" no frames")
def drive(who,other,kind,owner,at=(-426.6,-962.0,204.0),legs=((0,1.0,7),(.3,.8,8),(-.3,.8,8),(0,1.0,7))):
    ready(owner,kind,at); print(who,"on",bool(get_on(who,kind,r=1.2 if kind!=1 else 2.2)))
    if not on_it(who): return
    every={who:[],other:[]}; ways={who:0,other:0}
    for steer,gas,s in legs:
        put(other,at[0]+7,at[1]+12,at[2]+1.5,2.5)
        if not start(who,at): print("it hangs in the air")
        ask(who,"write 0x%x %s"%(int(on_it(who)["v"],16)+0x968,struct.pack("<f",float(1000)).hex()))
        t0=time.perf_counter()*1000; ask(who,"pad - %g 0 0 0 0 %g %d"%(steer,gas,int(s*1000))); time.sleep(s+3); t1=time.perf_counter()*1000
        for g in every:
            r=[r for r in load(g) if t0<r[0]<t1]; j=jumps(r); every[g]+=j; m=way(r); ways[g]+=m; tell("steer %+.1f, on %s"%(steer,g),j,m)
    for g in every: tell("ALL, on "+g+(" (drives)" if g==who else ""),sorted(every[g]),ways[g])
if __name__=="__main__":
    a=sys.argv[1:]+[""]*3; who=a[1] or "host"; other="g1" if who=="host" else "host"
    drive(who,other,int(a[0] or 2),a[2] or who); lastlog(other,"a real one here")
