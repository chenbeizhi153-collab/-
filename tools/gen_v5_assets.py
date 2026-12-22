#!/usr/bin/env python3
"""v5 turn-based overhaul assets: new painted sheets -> romfs bins.
Hero 6 poses / 6 NPC + fox + golem / 3 sunset panoramas /
8 equipment icons / procedural parchment bottom-screen UI.
Magenta keying with despill; column-projection segmentation."""
import glob, os, random, struct
import numpy as np
from PIL import Image, ImageDraw, ImageEnhance, ImageFilter
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SRC = os.path.join(ROOT, "assets", "src_v5"); ROM = os.path.join(ROOT, "romfs")

def find(pat):
    g = sorted(glob.glob(os.path.join(SRC, pat)))
    assert g, pat
    return g[0]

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
    """Boundaries at column-alpha valleys near equal divisions."""
    a = np.asarray(sheet)[..., 3]
    col = (a > 24).sum(axis=0).astype(float)
    col = np.convolve(col, np.ones(9)/9, mode="same")
    W = sheet.width; bounds = [0]
    for i in range(1, n):
        c = i * W // n
        lo, hi = max(1, c-110), min(W-1, c+110)
        bounds.append(lo + int(np.argmin(col[lo:hi])))
    bounds.append(W)
    print("bounds", bounds)
    out = []
    for i in range(n):
        cell = sheet.crop((bounds[i], 0, bounds[i+1], sheet.height))
        bb = cell.getbbox()
        out.append(cell.crop(bb) if bb else cell)
        print("cell", i, out[-1].size)
    return out

def fit(cell, target_h, max_w=250):
    scale = min(target_h / cell.height, max_w / cell.width)
    cell = cell.resize((max(1,int(cell.width*scale)), max(1,int(cell.height*scale))),
                       Image.LANCZOS)
    return cell.filter(ImageFilter.UnsharpMask(2, 62, 2))

# --- hero poses: idle walk1 walk2 attack cast hurt ---
hero = key_magenta(Image.open(find("*dca9f920*")))
for i, cell in enumerate(segments(hero, 6)):
    save_bin(fit(cell, 216), f"v5_hero{i}.bin")
# portrait crop from idle (head/shoulders) for HUD
idle = segments(hero, 6)[0]
pw = int(idle.width * 0.62)
port = idle.crop((int(idle.width*0.30), 0, int(idle.width*0.30)+pw, pw))
save_bin(port.resize((96, 96), Image.LANCZOS).filter(ImageFilter.UnsharpMask(2,60,2)),
         "v5_portrait.bin")

# --- NPCs + fox + golem ---
cast = key_magenta(Image.open(find("*1d4ec724*")))
cells = segments(cast, 8)
for i in range(6):
    save_bin(fit(cells[i], 200), f"v5_npc{i}.bin")
save_bin(fit(cells[6], 150), "v5_fox.bin")
save_bin(fit(cells[7], 216), "v5_golem.bin")

# --- backgrounds: 3 stacked panoramas -> 1024x240 ---
stack = Image.open(find("*6bc61779*")).convert("RGB")
W, H = stack.size
for i, name in enumerate(["bg_town5.bin", "bg_field5.bin", "bg_battle5.bin"]):
    strip = stack.crop((0, H*i//3 + 8, W, H*(i+1)//3 - 8))
    # crop to 1024/240 aspect keeping centre (gate/bridge/fortress)
    cw = int(strip.height * 1024 / 240)
    x = (strip.width - cw) // 2
    im = strip.crop((x, 0, x+cw, strip.height)).resize((1024, 240), Image.LANCZOS)
    im = ImageEnhance.Color(im).enhance(1.06)
    im = ImageEnhance.Sharpness(im).enhance(1.25)
    save_bin(im, name)

# --- equipment icons 4x2 ---
icons = key_magenta(Image.open(find("*d1ac1d90*")))
W, H = icons.size; idx = 0
for r in range(2):
    for c in range(4):
        cell = icons.crop((c*W//4, r*H//2, (c+1)*W//4, (r+1)*H//2))
        bb = cell.getbbox()
        if bb: cell = cell.crop(bb)
        s = min(cell.width, cell.height)
        cell = cell.crop(((cell.width-s)//2, (cell.height-s)//2,
                          (cell.width+s)//2, (cell.height+s)//2))
        save_bin(cell.resize((96, 96), Image.LANCZOS)
                 .filter(ImageFilter.UnsharpMask(2, 55, 2)), f"v5_equip{idx}.bin")
        idx += 1

# --- parchment bottom-screen background (DeepSeek palette) ---
random.seed(7)
W, H = 320, 240
im = Image.new("RGB", (W, H), (244, 232, 204))
d = ImageDraw.Draw(im, "RGBA")
for y in range(H):  # gentle vertical tone
    t = y / H
    d.line([(0, y), (W, y)], fill=(int(246-16*t), int(234-18*t), int(208-26*t)))
for _ in range(2600):  # paper fibres
    x, y = random.randrange(W), random.randrange(H)
    ln = random.randrange(2, 7); ang = random.choice([0, 1, -1])
    col = (226, 210, 178, 90) if random.random() < 0.6 else (252, 244, 224, 110)
    d.line([(x, y), (x+ln, y+ang)], fill=col)
for _ in range(26):  # faint cloud-scroll arcs
    x, y = random.randrange(W), random.randrange(H); r = random.randrange(9, 26)
    d.arc([x-r, y-r//2, x+r, y+r//2], 200, 340, fill=(196, 168, 118, 70), width=1)
# gold triple frame + corner ornaments
for i, col in enumerate([(150,112,52), (220,178,92), (252,238,190)]):
    d.rectangle([2+i, 2+i, W-3-i, H-3-i], outline=col)
for cx, cy in [(10,10), (W-11,10), (10,H-11), (W-11,H-11)]:
    d.ellipse([cx-4, cy-4, cx+4, cy+4], outline=(150,112,52), width=2)
    d.ellipse([cx-1, cy-1, cx+1, cy+1], fill=(176,58,44))
# vermilion seal, bottom-right
d.rectangle([W-34, H-34, W-10, H-10], fill=(176,58,44), outline=(252,238,190), width=2)
d.rectangle([W-29, H-29, W-15, H-15], outline=(252,238,190), width=1)
save_bin(im, "bottom5.bin")
print("done")
