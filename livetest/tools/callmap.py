import sys; sys.path.insert(0,'.')
import gdis as d, numpy as np, bisect
t=np.frombuffer(d.m[d.ra:d.ra+d.rs],dtype=np.uint8)
n=len(t)-5; op=(t[:n]==0xE8)|(t[:n]==0xE9); i=np.nonzero(op)[0]
rel=(t[i+1].astype(np.int64)|(t[i+2].astype(np.int64)<<8)|(t[i+3].astype(np.int64)<<16)|(t[i+4].astype(np.int64)<<24)); rel=np.where(rel>=2**31,rel-2**32,rel)
to=i+d.va+5+rel; fr=i+d.va
def into(a,b,out=True):
    k=(to>=a)&(to<b)&((fr<a)|(fr>=b) if out else True); return [(hex(x),hex(y)) for x,y in zip(fr[k],to[k])]
import json
for a,b in ((0x1D35000,0x1D39C00),(0x1D62F00,0x1D6A600)): print(hex(a),into(a,b)[:40])
k=(fr>=0xC05000)&(fr<0xC10000)&((to<0xC05000)|(to>=0xC10000)); import collections
c=collections.Counter(to[k].tolist()); print('manager calls out',[(hex(a),n) for a,n in c.most_common(90)])
