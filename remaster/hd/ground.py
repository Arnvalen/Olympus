"""A small meadow assembled from tiles, original above and HD below: shows seams."""
import sys, random
from PIL import Image
from sg import Sg
from compare import hd, orig
G='game'; sg=Sg(G+'/DATA','Zeus_Terrain')
flat=[i for i in sg.used() if sg.group(i)=='Zeus_land1' and sg.recs[i]['iso'] and (sg.recs[i]['w'],sg.recs[i]['h'])==(58,30)]
trees=[i for i in sg.used() if sg.group(i)=='Zeus_Trees']
sel=flat[int(sys.argv[2]):int(sys.argv[3])]
out=[]
for k in (1,2):
    random.seed(3); im=Image.new('RGBA',(300*k,170*k),(0,0,0,255))
    for r in range(-1,14):
        for c in range(-1,7):
            i=random.choice(sel) if random.random()<.8 else random.choice(trees)
            s=orig(sg,i) if k==1 else hd(G,'Zeus_Terrain',i)
            x=(c*60+(r%2)*30-1)*k; y=(r*15+30)*k-s.height
            t=Image.new('RGBA',im.size); t.paste(s,(x,y)); im=Image.alpha_composite(im,t)
    out.append(im.resize((1200,680),Image.NEAREST))
f=Image.new('RGB',(1200,1370)); f.paste(out[0].convert('RGB'),(0,0)); f.paste(out[1].convert('RGB'),(0,690)); f.save(sys.argv[1])
print(len(flat),len(trees))
