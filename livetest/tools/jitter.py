from t import *
import csv,statistics as st,sys
def read(path):
    o=[]
    for r in csv.reader(open(path)):
        try: v=[float(x) for x in r]
        except ValueError: continue
        if len(v)==24: o.append(v)
    return o
def load(g): return read(os.path.join(run_dir(),g,"ds2coop","frames.csv"))
def rough(rows,c):
    o=[]
    for a,b,d in zip(rows,rows[1:],rows[2:]):
        t1,t2=(b[0]-a[0])/1e3,(d[0]-b[0])/1e3
        if .003<t1<.2 and .003<t2<.2: o.append(math.dist([(b[c+i]-a[c+i])/t1 for i in range(3)],[(d[c+i]-b[c+i])/t2 for i in range(3)]))
    return "mean %.2f  95%% %.2f  most %.2f"%(st.mean(o),sorted(o)[int(len(o)*.95)],max(o)) if o else "-"
def rel(rows,c,k):
    d=[[r[c+i]-r[k+i] for i in range(3)] for r in rows]; j=[100*math.dist(a,b) for a,b in zip(d,d[1:])]
    return "mean %.2f  most %.1f cm"%(st.mean(j),max(j)) if j else "-"
def tell(g,rows,name):
    if len(rows)<20: return print(g,name,"too few",len(rows))
    dt=[b[0]-a[0] for a,b in zip(rows,rows[1:])]
    print(g,name,"frames",len(rows),"%.1f ms (most %.0f)"%(st.mean(dt),max(dt)))
    print("   truck jerk ",rough(rows,4)); 
    if rows[0][1]: print("   wanted jerk",rough(rows,7)); print("   truck against wanted",rel(rows,4,7),"| off at most %.2f m"%max(math.dist(r[4:7],r[7:10]) for r in rows))
    print("   my Sam against truck",rel(rows,10,4),"| his Sam against truck",rel(rows,13,4))
def now(g): return load(g)[-1][0]
if __name__=="__main__":
    ok=bool(get_on("host",1)); print("host on",ok); pad("host",rt=.75,ms=3000); time.sleep(6)
    T={}
    def part(name,f): 
        time.sleep(.3); T[name]=[time.perf_counter()*1000]; f(); T[name].append(time.perf_counter()*1000)
    beside("g1"); time.sleep(1)
    part("stands",lambda: time.sleep(3))
    part("gets in",lambda:(pad("g1",buttons="x",ms=200),time.sleep(4)))
    part("sits, stands",lambda: time.sleep(3)); print("g1 in",rides("g1",5)["in"])
    part("rides",lambda:(pad("host",rt=.75,ms=6000),time.sleep(.5)))
    part("gets out",lambda:(ask("host","pad - 0 0 0 0 1 0 1200"),time.sleep(1.5),ask("g1","pad x 0 0 0 0 0 0 1200"),time.sleep(6)))
    part("alone",lambda:(ask("host","pad - 0 0 0 0 0 0.75 4000"),time.sleep(4.5)))
    time.sleep(2); lastlog("g1","a real one here")
