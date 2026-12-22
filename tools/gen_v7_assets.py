#!/usr/bin/env python3
"""v7 variety assets: 6 distinct bosses, 8 new minions,
per-town/per-field/per-dungeon painted backgrounds.
Sources in assets/src_v7/ (magenta sprite sheets + stacked
panoramas). Sprites are cut by connected components so weapons
that cross cell boundaries stay with their owner."""
import glob, os, struct
import numpy as np
from PIL import Image, ImageEnhance, ImageFilter
from scipy import ndimage

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SRC = os.path.join(ROOT, "assets", "src_v7")
ROM = os.path.join(ROOT, "romfs")

def find(pat):
    g = sorted(glob.glob(os.path.join(SRC, pat)))
    assert g, pat
    return g[0]

def save_bin(img, name):
    img = img.convert("RGBA"); w, h = img.size
    open(os.path.join(ROM, name), "wb").write(
        struct.pack("<HH", w, h) + img.tobytes())
    print(name, w, h)

def key_magenta(im):
    a = np.asarray(im.convert("RGB")).astype(np.int32)
    corners = np.concatenate([a[:24, :24].reshape(-1, 3), a[:24, -24:].reshape(-1, 3),
                              a[-24:, :24].reshape(-1, 3), a[-24:, -24:].reshape(-1, 3)])
    bgc = np.median(corners, axis=0)
    dist = np.sqrt(((a - bgc) ** 2).sum(axis=2))
    alpha = np.clip((dist - 42) / 85.0, 0, 1)
    r, g, b = a[..., 0], a[..., 1], a[..., 2]
    excess = np.minimum(r, b) - g
    spill = (excess > 32) & (r > 90) & (b > 90)
    r = np.where(spill, r - (excess * 0.75).astype(np.int32), r)
    b = np.where(spill, b - (excess * 0.75).astype(np.int32), b)
    rgba = np.dstack([np.clip(r, 0, 255), g, np.clip(b, 0, 255),
                      (alpha * 255)]).astype(np.uint8)
    rgba[alpha == 0] = 0
    return rgba

def components(rgba, n, rows=1, erode=7):
    """Return n sprite crops: largest components, small wisps
    (ghost flames etc.) assigned to the nearest owner."""
    mask = rgba[..., 3] > 40
    # erode first: crossing weapons/capes touch neighbours and
    # would merge two characters into one component. Seeds are
    # the n largest eroded cores; every original pixel then goes
    # to its nearest seed (Voronoi), splitting touches midway
    # and keeping detached wisps/flames with their owner.
    eroded = ndimage.binary_erosion(mask, iterations=erode)
    elab, ecnt = ndimage.label(eroded, structure=np.ones((3, 3)))
    esizes = ndimage.sum(eroded, elab, range(1, ecnt + 1))
    owners = list(np.argsort(esizes)[::-1][:n])  # label-1 indices
    seed = np.zeros_like(elab)
    for o in owners:
        seed[elab == o + 1] = o + 1
    _, inds = ndimage.distance_transform_edt(
        seed == 0, return_indices=True)
    lab = seed[tuple(inds)]
    lab[~mask] = 0
    assign = {o: [o] for o in owners}
    # sort owners left-to-right (per row for grids)
    if rows == 1:
        owners = sorted(owners, key=lambda o: ndimage.center_of_mass(
            mask, lab, o + 1)[1])
    else:
        cs = {o: ndimage.center_of_mass(mask, lab, o + 1) for o in owners}
        owners = sorted(owners, key=lambda o: (cs[o][0] > rgba.shape[0] / 2,
                                               cs[o][1]))
    out = []
    for o in owners:
        m = np.isin(lab, [i + 1 for i in assign[o]])
        ys, xs = np.where(m)
        y0, y1, x0, x1 = ys.min(), ys.max() + 1, xs.min(), xs.max() + 1
        crop = rgba[y0:y1, x0:x1].copy()
        crop[~m[y0:y1, x0:x1]] = 0
        # drop tiny fragments (neighbour weapon tips that the
        # Voronoi split assigned here); keep real flame wisps
        cm = crop[..., 3] > 40
        clab, ccnt = ndimage.label(cm, structure=np.ones((3, 3)))
        if ccnt > 1:
            cs = ndimage.sum(cm, clab, range(1, ccnt + 1))
            keep = np.isin(clab, [i + 1 for i in range(ccnt)
                                  if cs[i] >= cs.max() * 0.012])
            crop[~keep] = 0
            ys, xs = np.where(keep)
            crop = crop[ys.min():ys.max() + 1, xs.min():xs.max() + 1]
        out.append(Image.fromarray(crop, "RGBA"))
        print(" comp", o, crop.shape[1], crop.shape[0])
    return out

def fit(cell, target_h, max_w):
    scale = min(target_h / cell.height, max_w / cell.width)
    cell = cell.resize((max(1, int(cell.width * scale)),
                        max(1, int(cell.height * scale))), Image.LANCZOS)
    return cell.filter(ImageFilter.UnsharpMask(2, 62, 2))

# --- 6 bosses: 黄巾渠帅 华雄 夏侯惇 周瑜幻影 夏侯渊 司马懿幻影 ---
boss = key_magenta(Image.open(find("*68bc2be1*")))
for i, cell in enumerate(components(boss, 6, erode=16)):
    if i in (0, 2):
        # neighbour weapon-tip fragments ride along in these
        # two crops; keep only the largest component
        a = np.asarray(cell).copy()
        m = a[..., 3] > 40
        lab, cnt = ndimage.label(m, structure=np.ones((3, 3)))
        sizes = ndimage.sum(m, lab, range(1, cnt + 1))
        a[lab != int(np.argmax(sizes)) + 1] = 0
        ys, xs = np.where(a[..., 3] > 0)
        cell = Image.fromarray(
            a[ys.min():ys.max() + 1, xs.min():xs.max() + 1], "RGBA")
    save_bin(fit(cell, 200, 224), f"v7_boss{i}.bin")

# --- 8 minions: 刀客 水贼 火弓手 盾甲兵 狼 机关兽 战魂 蛇妖 ---
mini = key_magenta(Image.open(find("*c752511f*")))
for i, cell in enumerate(components(mini, 8, rows=2)):
    save_bin(fit(cell, 184, 216), f"v7_enemy{i}.bin")

# --- backgrounds: stacked panoramas ---
def strip_bg(stack_path, idx, out_w, name, xfrac=0.5):
    stack = Image.open(stack_path).convert("RGB")
    W, H = stack.size
    strip = stack.crop((0, H * idx // 6 + 5, W, H * (idx + 1) // 6 - 5))
    cw = int(strip.height * out_w / 240)
    x = int((strip.width - cw) * xfrac)
    x = max(0, min(strip.width - cw, x))
    im = strip.crop((x, 0, x + cw, strip.height)).resize(
        (out_w, 240), Image.LANCZOS)
    im = ImageEnhance.Color(im).enhance(1.05)
    im = ImageEnhance.Sharpness(im).enhance(1.2)
    save_bin(im, name)

# sheet A: 虎牢关 长坂坡 赤壁水寨 定军山 五丈原 锦官原野(field)
A = find("*d026cef2*")
for i, (name, xf) in enumerate([
        ("bg_dun1.bin", 0.85), ("bg_dun2.bin", 0.5), ("bg_dun3.bin", 0.5),
        ("bg_dun4.bin", 0.65), ("bg_dun5.bin", 0.6)]):
    strip_bg(A, i, 1024, name, xf)
strip_bg(A, 5, 1024, "bg_field3.bin", 0.5)   # 锦官原野
# sheet B: 成都 建业 嵩山麓 蜀道 江东水泽 赤壁江岸
B = find("*764cb07a*")
strip_bg(B, 0, 1024, "bg_town1.bin", 0.45)   # 成都
strip_bg(B, 1, 1024, "bg_town2.bin", 0.55)   # 建业
strip_bg(B, 2, 1024, "bg_field1.bin", 0.5)   # 嵩山麓
strip_bg(B, 3, 1024, "bg_field2.bin", 0.25)  # 蜀道
strip_bg(B, 4, 1024, "bg_field4.bin", 0.5)   # 江东水泽
strip_bg(B, 5, 1024, "bg_field5.bin", 0.45)  # 赤壁江岸
# field0 洛水原野: restore the v5 panorama under its own name
# (v7 field naming overwrote the old bg_field5.bin slot)
v5 = sorted(glob.glob(os.path.join(ROOT, "assets", "src_v5", "*6bc61779*")))[0]
stack = Image.open(v5).convert("RGB"); W, H = stack.size
strip = stack.crop((0, H // 3 + 8, W, 2 * H // 3 - 8))
cw = int(strip.height * 1024 / 240); x = (strip.width - cw) // 2
im = strip.crop((x, 0, x + cw, strip.height)).resize((1024, 240), Image.LANCZOS)
im = ImageEnhance.Sharpness(ImageEnhance.Color(im).enhance(1.06)).enhance(1.25)
save_bin(im, "bg_field0.bin")
print("done")
