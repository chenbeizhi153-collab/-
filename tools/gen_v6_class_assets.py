#!/usr/bin/env python3
"""v6 class-identity assets: per-class hero poses/portrait/weapon icon.

Root-cause fix for "selecting 豪杰 becomes 剑客": until now every
class shared the single v5 swordswoman sprite set, portrait and
sword equipment icon. This slices the three new class sheets
（豪杰斧/阴阳师羽扇/仙术士法杖） into romfs/cls{1,2,3}_hero{0..5}.bin
+ clsN_portrait.bin + clsN_weapon.bin, and re-slices the 剑客 sheet
at the same 128px height (battle shows 134px, town 78px) so all
24 hero textures stay small enough for 3DS VRAM.
Poses: 0 idle 1/2 walk 3 attack 4 cast 5 hurt (same as v5)."""
import glob, os, struct
import numpy as np
from PIL import Image, ImageFilter
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ROM = os.path.join(ROOT, "romfs")

def save_bin(img, name):
    img = img.convert("RGBA"); w, h = img.size
    open(os.path.join(ROM, name), "wb").write(struct.pack("<HH", w, h) + img.tobytes())
    print(name, w, h)

def key_magenta(im):
    a = np.asarray(im.convert("RGB")).astype(np.int32)
    corners = np.concatenate([a[:24,:24].reshape(-1,3), a[:24,-24:].reshape(-1,3),
                              a[-24:,:24].reshape(-1,3), a[-24:,-24:].reshape(-1,3)])
    bgc = np.median(corners, axis=0)
    dist = np.sqrt(((a - bgc) ** 2).sum(axis=2))
    alpha = np.clip((dist - 42) / 85.0, 0, 1)
    r, g, b = a[...,0], a[...,1], a[...,2]
    excess = np.minimum(r, b) - g
    spill = (excess > 32) & (r > 90) & (b > 90)
    r = np.where(spill, r - (excess * 0.75).astype(np.int32), r)
    b = np.where(spill, b - (excess * 0.75).astype(np.int32), b)
    rgba = np.dstack([np.clip(r,0,255), g, np.clip(b,0,255), (alpha*255)]).astype(np.uint8)
    rgba[alpha == 0] = 0
    return Image.fromarray(rgba, "RGBA")

def segments(sheet, n):
    a = np.asarray(sheet)[..., 3]
    col = (a > 24).sum(axis=0).astype(float)
    col = np.convolve(col, np.ones(9)/9, mode="same")
    W = sheet.width; bounds = [0]
    for i in range(1, n):
        c = i * W // n
        lo, hi = max(1, c-110), min(W-1, c+110)
        bounds.append(lo + int(np.argmin(col[lo:hi])))
    bounds.append(W)
    out = []
    for i in range(n):
        cell = sheet.crop((bounds[i], 0, bounds[i+1], sheet.height))
        bb = cell.getbbox()
        out.append(cell.crop(bb) if bb else cell)
    return out

def fit(cell, target_h=128, max_w=150):
    scale = min(target_h / cell.height, max_w / cell.width)
    cell = cell.resize((max(1,int(cell.width*scale)), max(1,int(cell.height*scale))),
                       Image.LANCZOS)
    return cell.filter(ImageFilter.UnsharpMask(2, 62, 2))

def portrait(idle_cell):
    # head/shoulders crop: top square, centred on the head mass
    a = np.asarray(idle_cell)[..., 3]
    top = a[: idle_cell.height // 3, :]
    cols = np.where(top.sum(axis=0) > 0)[0]
    cx = int(cols.mean()) if len(cols) else idle_cell.width // 2
    s = int(idle_cell.height * 0.46)
    x0 = max(0, min(idle_cell.width - s, cx - s // 2))
    port = idle_cell.crop((x0, 0, x0 + s, s))
    return port.resize((96, 96), Image.LANCZOS).filter(ImageFilter.UnsharpMask(2, 60, 2))

SHEETS = {  # cls -> (dir, glob)  0剑客 1豪杰 2阴阳师 3仙术士
    0: ("assets/src_v5", "*dca9f920*"),
    1: ("assets/src_v6", "*ff09d311*"),   # 豪杰 battle axe
    2: ("assets/src_v6", "*5eaa4bf0*"),   # 阴阳师 feather fan
    3: ("assets/src_v6", "*612abae7*"),   # 仙术士 staff
}
for cls, (d, pat) in SHEETS.items():
    path = sorted(glob.glob(os.path.join(ROOT, d, pat)))[0]
    cells = segments(key_magenta(Image.open(path)), 6)
    assert len(cells) == 6
    for i, cell in enumerate(cells):
        name = f"v5_hero{i}.bin" if cls == 0 else f"cls{cls}_hero{i}.bin"
        save_bin(fit(cell), name)
    pname = "v5_portrait.bin" if cls == 0 else f"cls{cls}_portrait.bin"
    save_bin(portrait(cells[0]), pname)

# weapon icons: axe / feather fan / staff panels -> 96x96
icons = Image.open(sorted(glob.glob(os.path.join(
    ROOT, "assets/src_v6", "*e0232dcd*")))[0]).convert("RGB")
W, H = icons.size
for i in range(3):
    cell = icons.crop((i * W // 3, 0, (i + 1) * W // 3, H))
    # trim magenta border: find non-magenta bbox
    a = np.asarray(cell).astype(np.int32)
    mask = ~((a[...,0] > 180) & (a[...,1] < 90) & (a[...,2] > 180))
    ys, xs = np.where(mask)
    inset = max(4, cell.width // 60)
    cell = cell.crop((xs.min() + inset, ys.min() + inset, xs.max() + 1 - inset, ys.max() + 1 - inset))
    s = min(cell.width, cell.height)
    cell = cell.crop(((cell.width - s)//2, (cell.height - s)//2,
                      (cell.width + s)//2, (cell.height + s)//2))
    save_bin(cell.resize((96, 96), Image.LANCZOS)
             .filter(ImageFilter.UnsharpMask(2, 55, 2)), f"cls{i+1}_weapon.bin")
print("done")
