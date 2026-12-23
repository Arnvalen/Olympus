"""2x HD version of SG sprites: same drawing, four times the pixels.

Colour comes from the Remacri ESRGAN model (4x, reduced to 2x). The outline
does not: it is derived from the original's own mask, so sprites keep their
exact footprint and ground tiles still fit together.
The per-sprite rules (shadow split, colour bleed, blending the
model with bicubic for animated figures) follow OpenZeus' docs/play/hires.md (MIT).
"""
import numpy as np, torch, torch.nn.functional as F
from PIL import Image

SHADOW = 96          # alpha Olympus gives the original's pure-red shadow
PAD = 8
GROUND_MIX = 0.45
DEV = "cuda" if torch.cuda.is_available() else "cpu"

def load_model(path):
    from spandrel import ModelLoader
    m = ModelLoader().load_from_file(path).eval().to(DEV)
    return m.half() if DEV == "cuda" else m

def bleed(rgb, ok, n):
    """Extend the colour of `ok` pixels n rings outwards (float32 HxWx3)."""
    rgb, ok = rgb.copy(), ok.copy()
    for _ in range(n):
        if ok.all(): break
        s, c = np.zeros_like(rgb), np.zeros(ok.shape, np.float32)
        p = np.pad(np.where(ok[..., None], rgb, 0), ((1, 1), (1, 1), (0, 0)))
        q = np.pad(ok, 1).astype(np.float32)
        h, w = ok.shape
        for dy in (0, 1, 2):
            for dx in (0, 1, 2):
                s += p[dy:dy + h, dx:dx + w]; c += q[dy:dy + h, dx:dx + w]
        new = ~ok & (c > 0)
        rgb[new] = s[new] / c[new][:, None]
        ok |= new
    if ok.any() and not ok.all(): rgb[~ok] = rgb[ok].mean(0)
    return rgb

def epx(a):
    """Scale2x on a label map: smooth diagonals, no new values."""
    p = np.pad(a, 1, mode="edge")
    U, D, L, R = p[:-2, 1:-1], p[2:, 1:-1], p[1:-1, :-2], p[1:-1, 2:]
    o = near2(a)
    ok = (U != D) & (L != R)
    o[0::2, 0::2] = np.where(ok & (L == U), L, a)
    o[0::2, 1::2] = np.where(ok & (U == R), R, a)
    o[1::2, 0::2] = np.where(ok & (L == D), L, a)
    o[1::2, 1::2] = np.where(ok & (D == R), R, a)
    return o

def near2(a): return a.repeat(2, 0).repeat(2, 1)

def is_flat(rec):
    return rec["iso"] and rec["h"] == 30 * max(1, (rec["w"] + 2) // 60)

def ground_rim(lab, r):
    """2x mask of the outermost pixels of the ground diamond, where neighbouring tiles meet"""
    h, w = lab.shape
    p = np.pad(lab > 0, ((0, 1), (1, 1)))
    rim = (lab > 0) & ~(p[1:, 1:-1] & p[:-1, :-2] & p[:-1, 2:])
    top = h - 30 * max(1, (w + 2) // 60)
    if is_flat(r): rim |= (lab > 0) & ~np.pad(lab > 0, ((1, 0), (0, 0)))[:-1]
    else: rim[:top + (h - top) // 2] = False      # the upper edge belongs to the drawing
    return near2(rim)

GREEN_KEY = ("elevation", "interface_new_parts", "mapeditor", "worldside")

def prepare(sg, i):
    """-> dict with the padded colour input for the model and the 2x alpha"""
    d = sg.decode(i)
    if d is None: return None
    rgba, sh, mask = d
    r = sg.recs[i]; h, w = sh.shape
    if any(k in sg.group(i).lower() for k in GREEN_KEY):  # see applyInterfaceGreenMask
        c = rgba.astype(int); R, G, B = c[..., 0], c[..., 1], c[..., 2]
        key = (G >= 180) & (R <= 40) & (B <= 80) & (G > 4 * R) & (G > 3 * B)
        rgba[key] = 0
    body = (rgba[..., 3] > 0) & ~sh
    if mask:
        a2 = np.asarray(Image.fromarray(rgba[..., 3]).resize((2 * w, 2 * h), Image.BICUBIC))
    else:
        lab = np.where(sh, SHADOW, rgba[..., 3]).astype(np.uint8)
        a2 = epx(lab)
        if r["iso"]:                       # keep the ground diamond pixel exact
            y = h - 30 * max(1, (w + 2) // 60)
            a2[2 * y:] = near2(lab)[2 * y:]
    rgb = np.pad(rgba[..., :3], ((PAD, PAD), (PAD, PAD), (0, 0))).astype(np.float32)
    ok = np.pad(body, PAD)
    flat = is_flat(r) and not mask
    empty = not body.any()
    return dict(i=i, w=w, h=h, a2=a2, empty=empty, mask=mask, flat=flat, rim=ground_rim(lab, r) if r["iso"] and not mask else None, src=rgba[..., :3],
                rgb=rgb if empty else bleed(rgb, ok, PAD + 2))

@torch.inference_mode()
def run(model, items, mix):
    """Batch of same-size `prepare` results -> list of 2x RGBA arrays"""
    x = torch.from_numpy(np.stack([p["rgb"] for p in items])).to(DEV).permute(0, 3, 1, 2) / 255
    y = model(x.half() if DEV == "cuda" else x).float()
    y = F.avg_pool2d(y, 2)
    # bare ground is noise the model would comb into strands: keep it closer to the original
    m = torch.tensor([min(mix, GROUND_MIX) if p["flat"] else mix for p in items], device=DEV).view(-1, 1, 1, 1)
    if (m < 1).any():
        y = m * y + (1 - m) * F.interpolate(x.float(), scale_factor=2, mode="bicubic", align_corners=False)
    # stay inside the original's local colour range: no invented highlights
    hi = F.max_pool2d(x.float(), 3, 1, 1); lo = -F.max_pool2d(-x.float(), 3, 1, 1)
    up = lambda t: F.interpolate(t, scale_factor=2, mode="nearest")
    y = torch.minimum(torch.maximum(y, up(lo) - .04), up(hi) + .04).clamp(0, 1)
    y = (y * 255).round().byte().permute(0, 2, 3, 1).cpu().numpy()
    out = []
    for p, im in zip(items, y):
        c = im[2 * PAD:2 * (PAD + p["h"]), 2 * PAD:2 * (PAD + p["w"])].copy()
        o = np.dstack([c, p["a2"]])
        if p["empty"]: o[..., :3] = 0
        elif p["rim"] is not None:                # no seam the original does not have
            o[p["rim"], :3] = (o[p["rim"], :3].astype(int) + 3 * near2(p["src"])[p["rim"]].astype(int) + 2) // 4
        if not p["mask"]: o[p["a2"] == SHADOW] = (0, 0, 0, SHADOW)
        o[p["a2"] == 0] = 0
        out.append(o)
    return out
