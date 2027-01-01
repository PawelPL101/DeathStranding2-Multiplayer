import sys; A=sys.argv[1:]; sys.argv=["x","on"]; sys.path[:0]=["../suite"]
from core import *; import sceneruns as R, facts2 as F
def scene(g,name):
    m,r=R.runs(g); return m,next(p for (t,i),p in r.items() if t==0xE0 and F.guid(i).startswith(name))
def say(g,name,v,which=0x408):
    m,p=scene(g,name); return ask(g,"call 0x14029A940 0x%x 0x%x 0 %d 0"%(p+0x78,m.q(p+which),v))
def runs(g,name): m,p=scene(g,name); return m.rd(p+0x494,1)[0],m.rd(p+0x418,4).hex()
if __name__=="__main__": print(say(A[0],A[1],int(A[2]=="on"))); time.sleep(4); print(runs(A[0],A[1]))
