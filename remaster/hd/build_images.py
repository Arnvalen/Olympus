"""2x versions of the full-screen pictures (menus, loading screens, world maps).

    python hd/build_images.py --game game
Writes DATA_HD/images/<name>.jpg (existing ones are kept); the engine falls back to DATA/<name>.jpg.
"""
import argparse, os, sys
import numpy as np, torch, torch.nn.functional as F
from PIL import Image
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import upscale as U

HERE = os.path.dirname(os.path.abspath(__file__))
PREFIXES = ("zeus_fe_", "zeus_load", "zeus_mapofgreece", "zeus_defeat", "zeus_victory",
            "poseidon_fe_", "poseidon_load", "poseidon_map")
TILE, EDGE = 256, 16

@torch.inference_mode()
def upscale(model, im, mix):
    a = np.asarray(im.convert("RGB")).astype(np.float32) / 255
    x = torch.from_numpy(a).to(U.DEV).permute(2, 0, 1)[None]
    H, W = x.shape[2:]
    p = F.pad(x, (EDGE,) * 4, mode="reflect")
    out = torch.zeros(1, 3, 2 * H, 2 * W, device=U.DEV)
    for t in range(0, H, TILE):
        for l in range(0, W, TILE):
            h, w = min(TILE, H - t), min(TILE, W - l)
            c = p[:, :, t:t + h + 2 * EDGE, l:l + w + 2 * EDGE]
            y = F.avg_pool2d(model(c.half() if U.DEV == "cuda" else c).float(), 2)
            out[:, :, 2 * t:2 * (t + h), 2 * l:2 * (l + w)] = y[:, :, 2 * EDGE:2 * (EDGE + h), 2 * EDGE:2 * (EDGE + w)]
    if mix < 1: out = mix * out + (1 - mix) * F.interpolate(x, scale_factor=2, mode="bicubic", align_corners=False)
    return Image.fromarray((out[0].clamp(0, 1) * 255).round().byte().permute(1, 2, 0).cpu().numpy())

def main():
    a = argparse.ArgumentParser(); a.add_argument("--game", required=True)
    a.add_argument("--model", default=os.path.join(HERE, "..", "models", "remacri.pth")); a = a.parse_args()
    src, dst = os.path.join(a.game, "DATA"), os.path.join(a.game, "DATA_HD", "images")
    os.makedirs(dst, exist_ok=True); model = U.load_model(a.model); n = 0
    for f in sorted(os.listdir(src)):
        stem, ext = os.path.splitext(f)
        if ext.lower() != ".jpg" or not stem.lower().startswith(PREFIXES): continue
        out = os.path.join(dst, stem + ".jpg")
        if os.path.exists(out): continue
        # the soft glow along the coasts of the maps must not turn into drawn lines
        mix = 0.5 if "map" in stem.lower() else 1.0
        upscale(model, Image.open(os.path.join(src, f)), mix).save(out, quality=95, subsampling=0); n += 1
    print(n, "images")

if __name__ == "__main__": main()
