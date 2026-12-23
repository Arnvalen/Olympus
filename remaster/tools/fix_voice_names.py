"""Copies in game/Audio/Voice/Campaign get the same ASCII names as the .pak files."""
import os,glob
A='game/Audio/Voice/Campaign/'; n=0
for f in os.listdir(A):
    g=''.join(c if ord(c)<128 else '_' for c in f)
    if g!=f and not os.path.exists(A+g): os.rename(A+f,A+g); n+=1
print('renamed',n)
v=os.listdir(A)
for p in sorted(glob.glob('game/Adventures/**/*.pak',recursive=True)):
    b=os.path.basename(p)[:-4]
    if b[0].islower(): continue
    k=sum(x.startswith(b+'_') for x in v); d=len(glob.glob(glob.escape(os.path.dirname(p))+'/*.mp3')) if os.path.dirname(p)[-10:]!='Adventures' else 0
    print(f'{b:42} voices {k} local {d}')
print(sorted({x.split("_")[0] for x in v if x[0]=='C' and x[1].isdigit()}))
