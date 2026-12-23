"""Side by side: original (nearest 4x) | HD (nearest 2x) on a neutral ground."""
import sys, os, struct, io
import numpy as np
from PIL import Image
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from sg import Sg
def hd(game, name, i):
    with open(f"{game}/DATA_HD/{name}.hdp", "rb") as f:
        f.seek(16 + 8 * i); o, n = struct.unpack("<II", f.read(8)); f.seek(o)
        return Image.open(io.BytesIO(f.read(n))).convert("RGBA")
def orig(sg, i):
    a, sh, _ = sg.decode(i); a[sh] = (0, 0, 0, 96); return Image.fromarray(a)
if __name__ == "__main__":
    game, name, out = sys.argv[1:4]; ids = [int(x) for x in sys.argv[4:]]
    sg = Sg(game + "/DATA", name); rows = []
    for i in ids:
        a = orig(sg, i); b = hd(game, name, i); W, H = a.width * 4, a.height * 4
        im = Image.new("RGBA", (2 * W + 24, H + 8), (118, 128, 84, 255))
        for k, s in enumerate((a, b)):
            s = s.resize((W, H), Image.NEAREST); im.alpha_composite(s, (k * (W + 16) + 4, 4))
        rows.append(im)
    W = max(r.width for r in rows); im = Image.new("RGB", (W, sum(r.height for r in rows)), (40, 40, 40)); y = 0
    for r in rows: im.paste(r.convert("RGB"), (0, y)); y += r.height
    im.save(out); print(out, im.size)
