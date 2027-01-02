import sys; sys.path[:0]=["../suite"]
from checks import *
from core import ARGS

PLACES=dict(
    mechs_a=(-1086,1319,138,"four soldiers"), mechs_b=(451,825,158,"four soldiers"), mechs_c=(-690,984,137,"four soldiers"), mechs_d=(-867,2163,166,"four soldiers"),
    deng=(1546,1102,148,"a Deng and four soldiers; stand at 1500,1120,200"), dogs=(1651,-2581,160,"dogs"), dog2=(1152,-3392,108,"dogs"),
    bikes=(1375,1171,158,"bikes"), bike2=(3260,1211,167,"bikes"), border=(975,420,147,"border post of the save 'start': 4 soldiers, 3 dogs; go to 905,420,149 first"),
    south=(3406,-1560,105,"ten soldiers"), north=(2345,2450,153,"soldiers"), story=(1170,1690,124,"18 soldiers of the story rig"),
    mines=(2110,1400,110,"drilling mines"), mules=(-1040,660,None,"MULE camp with a truck and its crew"), bts=(126,1112,246,"floating BTs, in the rain only"), boss=(-776,1035,128,"boss place; stand at -690,960,143"))
KIND={1:"person",5:"catcher",6:"BT",29:"animal",30:"Higgs",33:"mech soldier",34:"Deng",35:"drone",36:"mech dog",37:"mech bike",38:"octopus",43:"hunter",49:"Neil",51:"mine",53:"samurai"}
TYPE={3:"porter",4:"warrior"}
STANDS={0x334E188:0x380,0x3364068:0x380,0x334EB60:0x380,0x3359930:0x380,0x335FD08:0x180,0x3363AC8:0x2D8,0x3364F10:None,0x33719F8:None}
STATE={1:"up",2:"stumbles",3:"dead",4:"lies",5:"taken"}; ALARM=("calm","wary","searches","alarm","fights")

def one(m,k,e):
    b=m.rd(e,0x340)
    if not b: return None
    fl,=struct.unpack_from("<Q",b,0x98); at=struct.unpack_from("<3d",b,0xE8); guid=b[0x288:0x298]
    if not all(abs(v)<1e5 for v in at): return None
    r=dict(k=k,at=at,guid=guid.hex() if any(guid) and guid!=b"\xff"*16 else "",id=struct.unpack_from("<Q",b,0x320)[0],fl=fl,state="?",alarm="",life="",what=KIND[k])
    n,a=struct.unpack_from("<i",b,0xA0)[0],struct.unpack_from("<Q",b,0xA8)[0]; parts=m.rd(a,8*n) if 0<n<400 else None
    for c in struct.unpack("<%dQ"%n,parts) if parts else ():
        v=m.q(c)-m.base
        if v in STANDS:
            if STANDS[v]: r["state"]=STATE.get(m.i(c+STANDS[v]),"?")
            al=m.i(c+0xF8); scene=m.i(c+0x68)
            if k==1:
                s=m.q(c+0x4E8); t=m.i(s+0x40) if s else -1; r["what"]=TYPE.get(t,"person %d"%t)
                if m.i(c+0x2DC)&0x80000: r["state"]+=", tied"
            if STANDS[v] not in (None,0x180) and 0<al<5: r["alarm"]=ALARM[al]
            if scene&0x14: r["state"]+=", held or off"
        elif "DamageComponent" in (m.cls(c) or "") and not r["life"]:
            g=m.q(c+0x168); h=m.rd(g+0x34,8) if g else None
            if h:
                now,most=struct.unpack("<2f",h)
                if 0<most<1e6: r["life"]="%d%%"%round(100*now/most); r["state"]=("dead" if now<=0 else "up") if r["state"]=="?" else r["state"]
    if fl>>8&1: r["state"]="dead"
    r["here"]="gone" if fl>>29&1 or fl>>31&1 or not fl>>28&1 else "put away" if fl>>9&1 else "there"
    return r
def enemies(g,at,metres,kinds):
    m=M(g); w=m.q(m.base+0x623DEB0); out=[]
    for k in kinds:
        t=w+0x20E0+k*0xE8; n,l=m.i(t+0xD8),m.q(t+0xE0); n=max(0,min(n,3000)); raw=m.rd(l,8*n) if n else None
        for e in struct.unpack("<%dQ"%n,raw) if raw else ():
            p=m.rd(e+0xE8,16) if e else None
            if not p or math.dist(struct.unpack("<2d",p),at[:2])>metres+60: continue
            r=one(m,k,e)
            if r and r["here"]!="gone": out.append(r)
    return out
def pairs(A,B):
    def by(rows):
        d={}
        for r in rows: d.setdefault((r["k"],r["guid"]),[]).append(r)
        return d
    a,b=by(A),by(B); done=[]; used=set()
    for key,x in a.items():
        y=b.get(key,[])
        if key[1] and len(x)==len(y)==1: done.append((x[0],y[0],"id")); used|={id(x[0]),id(y[0])}
    left=sorted(((math.dist(x["at"],y["at"]),i,j) for i,x in enumerate(A) if id(x) not in used for j,y in enumerate(B) if id(y) not in used and x["k"]==y["k"]),key=lambda v:v[0])
    for d,i,j in left:
        if d<=40 and id(A[i]) not in used and id(B[j]) not in used: done.append((A[i],B[j],"place")); used|={id(A[i]),id(B[j])}
    return done+[(x,None,"") for x in A if id(x) not in used]+[(None,y,"") for y in B if id(y) not in used]
SAME=lambda s: "down" if s.startswith(("lies","dead")) else "up" if s.startswith(("up","stumbles")) else s
def look(at,metres,kinds):
    rows=[]
    for x,y,how in pairs(*(enemies(g,at,metres,kinds) for g in G)):
        if min(dist(r["at"],(*at[:2],r["at"][2])) for r in (x,y) if r)>metres: continue
        bad=[]
        seen=[r is not None and r["here"]=="there" for r in (x,y)]
        if seen[0]!=seen[1]: bad.append("ONLY "+G[seen[1]])
        elif all(seen):
            if SAME(x["state"])!=SAME(y["state"]): bad.append("STATE")
            if math.dist(x["at"],y["at"])>5: bad.append("APART")
        rows.append((x,y,how,bad))
    return sorted(rows,key=lambda r:(not r[3],(r[0] or r[1])["k"],(r[0] or r[1])["guid"]))
say=lambda r: "%-34s"%"-" if r is None else "%-34s"%("%s%s %s %s"%(r["state"],", "+r["alarm"] if r["alarm"] else "",r["life"],"(put away)" if r["here"]=="put away" else ""))
def line(row):
    x,y,how,bad=row; r=x or y
    return "%-13s %-8s %-6s [%7.0f %7.0f %5.0f]  host %s g1 %s %7s  %s"%(r["what"],r["guid"][:8] or "no id",how,*r["at"],say(x),say(y),"%.1f m"%math.dist(x["at"],y["at"]) if x and y else "",", ".join(bad))
def table(at,metres,kinds,quiet=None):
    rows=look(at,metres,kinds); there=[sum(1 for r in rows if r[i] and r[i]["here"]=="there") for i in (0,1)]; bad=[r for r in rows if r[3]]
    sams={g:round(math.dist(pos(g)[:2],at[:2])) for g in G}
    now={((r[0] or r[1])["k"],(r[0] or r[1])["guid"],n if not (r[0] or r[1])["guid"] else 0):(tuple(r[3]),)+tuple(v and (v["state"],v["here"]) for v in r[:2]) for n,r in enumerate(rows)}
    if quiet!=now:
        print("\n%s  around %s, %d m | Sams from there: %s m | there: host %d, g1 %d; put away or gone at one of them only: %d; different: %d"%(time.strftime("%H:%M:%S"),[round(v) for v in at[:2]],metres,sams,*there,sum(1 for r in rows if "ONLY" in "".join(r[3])),len(bad)),flush=True)
        for r in rows: print(" ",line(r),flush=True)
        for i,g in enumerate(G):
            miss=[(r[0] or r[1]) for r in rows if "ONLY "+G[1-i] in r[3]]
            if miss: print("  MISSING at %s: %s"%(g,", ".join("%s %s"%(m["what"],[round(v) for v in m["at"]]) for m in miss)),flush=True)
    return now,len(bad)
if __name__=="__main__":
    a=list(ARGS); animals="all" in a; a=[x for x in a if x!="all"]; secs=0
    if "watch" in a: i=a.index("watch"); secs=float(a[i+1]); del a[i:i+2]
    if a[:1]==["places"]: [print("%-9s"%k,*v[:3],v[3]) for k,v in PLACES.items()]; sys.exit()
    if a and a[0] in PLACES: at=PLACES[a[0]]; print(a[0]+":",at[3])
    elif a and "," in a[0]: at=tuple(float(v) for v in a[0].split(","))
    else: at=pos(a[0] if a and a[0] in G else "host")
    metres=next((float(v) for v in a[1:]),150.); kinds=[k for k in KIND if k!=29 or animals]; t=time.time(); was,bad=table(at,metres,kinds)
    while time.time()-t<secs: time.sleep(2); was,bad=table(at,metres,kinds,was)
    sys.exit(bool(bad))
