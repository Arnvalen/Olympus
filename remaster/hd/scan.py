import sys, os, time, collections
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from sg import Sg
D = sys.argv[1]; tot = px = bad = 0
for f in sorted(os.listdir(D)):
    if f.lower().endswith(".sg3"):
        s = Sg(D, f[:-4]); u = s.used(); b = 0
        for i in u:
            if s.decode(i) is None: b += 1
        p = sum(s.recs[i]["w"] * s.recs[i]["h"] for i in u)
        tot += len(u); px += p; bad += b
        print(f"{f:32}{len(u):6} sprites {p/1e6:7.1f} MP  undecodable {b}")
print("TOTAL", tot, "sprites", round(px / 1e6), "MP, undecodable", bad)
