"""Ground diamonds of every iso sprite: outline must equal the original's; rim colour must not stand out."""
import sys, collections, numpy as np
from sg import Sg; from compare import hd; from upscale import near2
G='game'
for n in sys.argv[1:]:
    s=Sg(G+'/DATA',n); D=collections.defaultdict(lambda:[0,0,0.,0.,None])
    for i in s.used():
        r=s.recs[i]
        if not r['iso']: continue
        t=max(1,(r['w']+2)//60); y=r['h']-30*t
        o,sh,_=s.decode(i); o[sh]=(0,0,0,96); O=near2(o)[2*y:].astype(int); a=np.asarray(hd(G,n,i)).astype(int)[2*y:]
        if 'levation' in s.group(i): continue
        H,W=a.shape[:2]; Y,X=np.mgrid[0:H,0:W]
        # lower rim: last opaque texels of the diamond, below the middle
        m=O[...,3]>0; low=np.zeros_like(m); low[:-2]=m[:-2]&~m[2:]; low[-2:]=m[-2:]; low[:H//2]=False
        k=(s.group(i),t,'flat' if y==0 else 'tall'); e=D[k]; e[0]+=1
        e[1]+=int((a[...,3]!=O[...,3])[H//2:].any())
        d=np.abs(a[...,:3]-O[...,:3]).max(2)
        v=d[low].mean() if low.any() else 0; e[2]+=v; e[3]+=d[m&~low].mean()
        if e[4] is None or v>e[4][0]: e[4]=(round(float(v),1),i)
    for k,e in sorted(D.items()): print(n,k,'n',e[0],'lower outline changed',e[1],'rim diff %.1f inside %.1f'%(e[2]/e[0],e[3]/e[0]),'worst',e[4])
