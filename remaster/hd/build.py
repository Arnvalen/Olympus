"""Build DATA_HD/*.hdp from the player's own DATA folder.

    python hd/build.py --game game [--only SprMain,Zeus_Terrain]
Finished packs are skipped, so an interrupted build can simply be restarted.
"""
import argparse, io, os, struct, sys, time
from concurrent.futures import ThreadPoolExecutor
import numpy as np
from PIL import Image
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from sg import Sg
import upscale as U

HERE = os.path.dirname(os.path.abspath(__file__))
# fonts are vector in the engine
SKIP = {"zeus_fonts"}
SKIP_GROUPS = {"zeus_radar", "zeus_system"}  # one to ten pixel dots
STATIC = {"zeus_general", "zeus_terrain", "poseidon_loaded", "zeus_interface", "zeus_unloaded", "poseidon_unloaded"}  # no walk cycles: full model

def wanted(sg, i):
    g, r = sg.group(i).lower(), sg.recs[i]
    # window backgrounds are 16 px tiles shown 1:1: HD adds nothing but a visible grid
    return g not in SKIP_GROUPS and not (g == "zeus_paneling" and r["w"] == r["h"] == 16)

def mix_for(name): return 1.0 if name.lower() in STATIC or "sanctuary" in name.lower() \
    or "stat" in name.lower() or "god" in name.lower() else 0.7

def png(a):
    b = io.BytesIO(); Image.fromarray(a).save(b, "PNG", compress_level=3); return b.getvalue()

def sprites(sg, ids, model, pool, budget=600_000):
    """yield (record, 2x RGBA). Sprites are padded to 16 px steps and batched by size."""
    mix = mix_for(sg.name)
    size = lambda i: ((sg.recs[i]["h"] + 2 * U.PAD + 15) // 16 * 16, (sg.recs[i]["w"] + 2 * U.PAD + 15) // 16 * 16)
    order = sorted(ids, key=size)
    def prep(i):
        p = U.prepare(sg, i)
        if p is None: return None
        H, W = size(i); h, w = p["rgb"].shape[:2]
        p["rgb"] = np.pad(p["rgb"], ((0, H - h), (0, W - w), (0, 0)), mode="edge")
        return p
    k = 0
    while k < len(order):
        H, W = size(order[k]); n = max(1, budget // (H * W)); e = k
        while e < len(order) and e - k < n and size(order[e]) == (H, W): e += 1
        items = [p for p in pool.map(prep, order[k:e]) if p]
        if items: yield from zip([p["i"] for p in items], U.run(model, items, mix))
        k = e

def main():
    a = argparse.ArgumentParser()
    a.add_argument("--game", required=True); a.add_argument("--only")
    a.add_argument("--model", default=os.path.join(HERE, "..", "models", "remacri.pth"))
    a = a.parse_args()
    data, out = os.path.join(a.game, "DATA"), os.path.join(a.game, "DATA_HD")
    os.makedirs(out, exist_ok=True)
    only = {x.lower() for x in a.only.split(",")} if a.only else None
    model, t0 = U.load_model(a.model), time.time()
    names = sorted(f[:-4] for f in os.listdir(data) if f.lower().endswith(".sg3"))
    with ThreadPoolExecutor(8) as pool:
        for name in names:
            if only is not None and name.lower() not in only or only is None and name.lower() in SKIP: continue
            dst = os.path.join(out, name + ".hdp")
            if os.path.exists(dst) and only is None: continue
            sg = Sg(data, name); ids = [i for i in sg.used() if wanted(sg, i)] if sg.pix else []; t = time.time()
            if not ids: continue
            idx, n = [(0, 0)] * len(sg.recs), 0
            pos = 16 + 8 * len(idx)
            with open(dst + ".tmp", "wb") as f:
                f.seek(pos); todo = []
                def flush():
                    nonlocal pos, n
                    for i, b in zip([x[0] for x in todo], pool.map(png, [x[1] for x in todo])):
                        f.write(b); idx[i] = (pos, len(b)); pos += len(b); n += 1
                    todo.clear()
                for s in sprites(sg, ids, model, pool):
                    todo.append(s)
                    if len(todo) >= 256: flush()
                flush()
                f.seek(0); f.write(b"ZHDP" + struct.pack("<III", 1, 2, len(idx)))
                f.write(b"".join(struct.pack("<II", *e) for e in idx))
            os.replace(dst + ".tmp", dst)
            print(f"{name:28}{n:6}/{len(ids):<6} {pos/1e6:7.1f} MB {time.time()-t:6.1f}s  total {time.time()-t0:5.0f}s", flush=True)

if __name__ == "__main__": main()
