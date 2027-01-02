import sys; ARGV=sys.argv[1:]; sys.argv=["x"]
from t import *
from mem import Mem
import re, statistics, collections
def _equip():
    s=open(os.path.join(os.path.dirname(os.path.abspath(__file__)),"gren.py"),encoding="utf-8").read(); return 'def equip'+s.split('def equip')[1].split('if __name__')[0]
exec(_equip())
SHOT=re.compile(r"^sd_sfx_(weapon_|wp\w*_(fire|shot))|^sd_sfx_wpn\w*(shot|fire)",re.I); STEP=re.compile(r"_fs_|footstep",re.I); SCAN=re.compile(r"sonar|_odr_sam|scan",re.I)
OPEN=(-330.0,-700.0,235.0)
CAMP=(-370.0,-590.0,225.0)
TAKES={0:"metres",0xD:"fade",0xF:"near",0x10:"far",0x11:"far-near",0x12:"fade2"}
def ok(x): return x==x and abs(x)<1e7
def fade(d,near,far,ex,size):
    near+=size; far+=size
    if far<near: return 1.0
    if d>=far: return 0.0
    if d<near or far==near: return 1.0
    return max(0.0,min(1.0,(1-(d-near)/(far-near))**ex))
class Ears(threading.Thread):
    def __init__(s,g): super().__init__(daemon=True); s.g=g; s.m=Mem(g); s.all={}; s.res={}; s.off=False; s.looks=0; s.most=0; s.cut=threading.Lock()
    def resource(s,h):
        m=s.m; box=m.q(h); st=m.q(h+8)
        if not box or not st>>59&1: return None
        r=m.q(box+0x20)
        if not r: return None
        if r not in s.res:
            b=m.rd(r,0xD0+4*0x13)
            if not b: return None
            n=m.q(r+0xB0); t=None
            for size in (96,48,16):
                t=t or (m.rd(n,size) if n else None)
            s.res[r]=dict(r=r,name=(t or b"?").split(b"\0")[0].decode("latin1"),near=struct.unpack_from("<f",b,0x64)[0],far=struct.unpack_from("<f",b,0xC0)[0],other=b[0x75],
                          takes=[w for k,w in TAKES.items() if struct.unpack_from("<i",b,0xD0+4*k)[0]!=-1])
        return s.res[r]
    def look(s):
        m=s.m; v=m.q(m.base+0xA1AE7B0+0x47C8); n=m.i(v+0x28) if v else 0; a=m.rd(m.q(v+0x30),8*n) if 0<n<4096 else None
        if not a: return
        s.looks+=1; s.most=max(s.most,n); t=time.time()
        for p in struct.unpack("<%dQ"%n,a):
            b=m.rd(p,0x1D8) if p>0x10000 else None
            if not b: continue
            h,t1=struct.unpack_from("<Q",b,0x178)[0],struct.unpack_from("<Q",b,0x1D0)[0]; key=(p,h,t1); e=s.all.get(key)
            if e is None:
                r=s.resource(h) if h else None
                if not r: continue
                f=struct.unpack_from("<H",b,0x60)[0]
                e=dict(r,t0=t,flags=f,world=bool((f&1 and not f&2) or f&4),shape=f>>9&3,rows=[],places=[])
                with s.cut: s.all[key]=e
            x=lambda o: struct.unpack_from("<f",b,o)[0]
            e["place"]=struct.unpack_from("<3d",b,0xB0); e["size"],e["n"],e["f"],e["ex"]=x(0xE8),x(0x10C),x(0x110),x(0x120)
            row=(t,x(0x78),x(0x68),x(0x124),x(0x1A8),struct.unpack_from("<I",b,0x180)[0])
            if all(ok(c) for c in row[1:5]): e["rows"].append(row); del e["rows"][400:]
    def run(s):
        while not s.off: s.look(); time.sleep(.004)
    def since(s,t0,t1=None):
        with s.cut: l=list(s.all.values())
        return [e for e in l if e["t0"]>=t0 and (t1 is None or e["t0"]<t1) and e["rows"]]
def typical(e):
    r=e["rows"]; mid=lambda k: statistics.median(x[k] for x in r); d,f68,own,f1a8=mid(1),mid(2),mid(3),mid(4); eng=bool(r[len(r)//2][5]>>5&1)
    f=(f1a8 if e["other"] else f68) if e["world"] else 1.0
    return dict(d=d,fade=f,own=own,engine=eng,who="flat" if not e["world"] else "engine" if eng else "its program" if e["takes"] else "nobody",loud=(f if eng else 1.0)*own)
def agree(ears):
    good=bad=0
    for e in ears.since(0):
        if not e["world"] or e["shape"] or e["other"] or not e["rows"]: continue
        t,d,f68,*_=e["rows"][-1]
        if d<=0 or not (0<=e["n"]<1e6 and 0<e["f"]<1e7): continue
        if abs(fade(d,e["n"],e["f"],e["ex"],e["size"])-f68)<.05: good+=1
        else: bad+=1
    print("%s: looked %d times, at most %d sounds at once, %d kinds. The fade by the formula and by the game agree for %d sounds, not for %d"%(ears.g,ears.looks,ears.most,len(ears.res),good,bad))
    if not ears.looks: print("  THE LIST WAS NEVER READ: the numbers below mean nothing"); return False
    if good<10 or bad>good/4: print("  TOO FEW OR TOO MANY DIFFERENT: do not trust the numbers below before the offsets are checked"); return False
    return True
HEAD="%-50s %4s %7s %14s %5s %-12s %6s %6s %6s %s"%("sound","n","metres","near..far","exp","who fades","fade","own","LOUD","its program takes")
def line(name,l):
    T=[typical(e) for e in l]; med=lambda k: statistics.median(x[k] for x in T); e=l[0]; who=collections.Counter(x["who"] for x in T).most_common(1)[0][0]
    return "%-50s %4d %7.1f %6.0f..%-6.0f %5.2f %-12s %6.2f %6.2f %6.2f %s"%(name[:50],len(l),med("d"),e["n"],e["f"],e["ex"],who,med("fade"),med("own"),med("loud"),",".join(e["takes"]) or "-")
def table(title,l,bins):
    print("\n== "+title); print(HEAD); by=collections.defaultdict(list)
    for e in l:
        d=typical(e)["d"]; by[e["name"],next((i for i,b in enumerate(bins) if d<b),len(bins))].append(e)
    for (n,_),x in sorted(by.items()): print(line(n,x))
    if not by: print("   nothing heard")
def shield(g):
    m=Mem(g); s=m.q(m.base+0x623E9C8); n=m.i(s+0x2264F8) if s else 1
    if n<=0: ask(g,"write 0x%x %s"%(s+0x2264F8,struct.pack("<i",1).hex()))
def fire(g): pad(g,lt=1,ms=2200,wait=False); time.sleep(1.0); pad(g,lt=1,rt=1,ms=200); time.sleep(.3); pad(g,ms=60)
def near_me(g,l,m=5.0): p=pos(g)[:3]; return [e for e in l if math.dist(e["place"],p)<m]
def gun(g,ears,slots=(2,1,3,0,4,5,6,7)):
    for i in slots:
        a=math.radians(45*i); equip(g,math.sin(a),math.cos(a),0); time.sleep(1); t0=time.time(); fire(g); time.sleep(.8)
        n={e["name"] for e in near_me(g,ears.since(t0)) if SHOT.search(e["name"])}
        if n: print("%s: slot %d fires: %s"%(g,i,sorted(n))); return i
    return None
def ground(g,x,y,z):
    h=ask(g,"probe %f %f %f %f"%(x,y,z+40,z-40)).get("hits") or []; return h[0][2] if h else z
def listen(*games):
    E={g:Ears(g) for g in games}; [e.start() for e in E.values()]; time.sleep(1.5); return E

def base(secs=25,camp=CAMP,g="host"):
    E=listen(g)[g]; shield(g); print("walked to the camp:",teleport(g,*camp)); time.sleep(6)
    if gun(g,E) is None: print("no gun in the weapon wheel: the camp is woken by standing there")
    else: [fire(g) for _ in range(2)]
    T0=time.time(); time.sleep(secs); others=lambda t0: [e for e in E.since(t0) if e["world"] and math.dist(e["place"],pos(g)[:3])>6]; c=camp
    for d in (10,20,30,45,60,90,120):
        if state(g)["phase"]!="world": print("he is not in the world any more:",state(g)["phase"]); break
        l=[e for e in others(time.time()-40) if SHOT.search(e["name"]) or STEP.search(e["name"])]
        if l: c=l[-1]["place"]
        put(g,c[0]-d,c[1],c[2]+1.5,0); t0=time.time(); time.sleep(secs); l=others(t0)
        print("put %d m off: shots of others %d, steps %d"%(d,sum(bool(SHOT.search(e["name"])) for e in l),sum(bool(STEP.search(e["name"])) for e in l)),flush=True)
    E.off=True; agree(E); l=others(T0); B=(5,10,15,20,30,45,60,90,120,200)
    table("the game's own: SHOTS of others",[e for e in l if SHOT.search(e["name"])],B); table("the game's own: STEPS of others",[e for e in l if STEP.search(e["name"])],B)
    table("the game's own: everything else of others, one line each",[e for e in l if not SHOT.search(e["name"]) and not STEP.search(e["name"])],())

def him(metres=(3,10,15,30,60)):
    A,W="host","g1"; E=listen(A,W); x,y,z=OPEN; put(A,x,y,z,math.pi/2); put(W,x,y-3,z,math.pi/2); time.sleep(6)
    if gun(A,E[A]) is None: print("NO GUN FOUND: only the scan is measured")
    out=[]
    for d in metres:
        put(A,x,y,z,math.pi/2); gz=ground(W,x,y-d,z); put(W,x,y-d,gz+.3,math.pi/2); time.sleep(3); real=math.dist(pos(A)[:3],pos(W)[:3])
        for what,do in (("idle",lambda:None),("scan",lambda:pad(A,buttons="lb",ms=80)),("shot",lambda:fire(A))):
            t0=time.time(); do(); time.sleep(4.5); mine=near_me(A,E[A].since(t0,t0+3)); h=ask(W,"status").get("his"); his=[e for e in E[W].since(t0,t0+4) if h and math.dist(e["place"],h[:3])<5]
            out.append((d,real,what,mine,his))
    for e in E.values(): e.off=True
    for e in E.values(): agree(e)
    idle={e["name"] for _,_,w,m,h in out if w=="idle" for e in m+h}
    print("\n== his shot and scan. 'there': his own game. 'here': the guest's, sounds within 5 m of his picture. Names also heard while nobody did anything are left out, except shots and scans"); print("%-5s %-6s %-5s "%("m","real","what")+HEAD)
    for d,real,w,m,h in out:
        if w=="idle": continue
        for side,l in (("there",m),("here",h)):
            by=collections.defaultdict(list)
            for e in l:
                if e["name"] not in idle or SHOT.search(e["name"]) or SCAN.search(e["name"]): by[e["name"]].append(e)
            for n,x in sorted(by.items()): print("%-5g %-6.1f %-5s "%(d,real,w)+line(n,x)+"  ["+side+"]")
            if not by: print("%-5g %-6.1f %-5s nothing  [%s]"%(d,real,w,side))
if __name__=="__main__":
    what=ARGV[0] if ARGV else ""; n=[float(a) for a in ARGV[1:]]
    if what=="base": base(*( [n[0]] if n else [] ),**({"camp":tuple(n[1:4])} if len(n)>3 else {}))
    elif what=="him": him(*([tuple(n)] if n else []))
    else: print("measure_fade.py base [secs] [x y z] | him [metres ...]")
