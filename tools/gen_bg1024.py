#!/usr/bin/env python3
"""Regenerate all 15 location backgrounds at 1024x240.

Same strip logic / crop centres as gen_v7_assets.py (v7 stacked
panoramas) and gen_v5_assets.py (v5 stacked panorama for
town5/field0/battle5), but out_w=1024 for every location so the
1024-wide logical world pans 1:1 over real painted pixels instead
of stretching a 512-wide strip. Loader: assets_try_bg accepts up
to 2048x512; GPU texture is 1024x256 RGBA8 (pow2 height).

Only backgrounds are touched; sprites are not regenerated.
"""
import glob, os, struct
from PIL import Image, ImageEnhance

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ROM = os.path.join(ROOT, "romfs")
OUT_W, OUT_H = 1024, 240


def find(src_dir, pat):
    g = sorted(glob.glob(os.path.join(ROOT, "assets", src_dir, pat)))
    assert g, (src_dir, pat)
    return g[0]


def save_bin(img, name):
    img = img.convert("RGBA")
    w, h = img.size
    assert (w, h) == (OUT_W, OUT_H), (name, w, h)
    with open(os.path.join(ROM, name), "wb") as f:
        f.write(struct.pack("<HH", w, h) + img.tobytes())
    print(name, w, h, 4 + w * h * 4)


def strip_bg(stack_path, idx, n_strips, name, xfrac=0.5, margin=5):
    """Cut strip idx of n_strips, crop to OUT_W/OUT_H aspect at
    xfrac across the leftover width, resize to 1024x240."""
    stack = Image.open(stack_path).convert("RGB")
    W, H = stack.size
    strip = stack.crop((0, H * idx // n_strips + margin,
                        W, H * (idx + 1) // n_strips - margin))
    cw = int(strip.height * OUT_W / OUT_H)
    assert cw <= strip.width, (name, cw, strip.width)
    x = int((strip.width - cw) * xfrac)
    x = max(0, min(strip.width - cw, x))
    im = strip.crop((x, 0, x + cw, strip.height)).resize(
        (OUT_W, OUT_H), Image.LANCZOS)
    im = ImageEnhance.Color(im).enhance(1.05)
    im = ImageEnhance.Sharpness(im).enhance(1.2)
    save_bin(im, name)


# v7 sheet A: 虎牢关 长坂坡 赤壁水寨 定军山 五丈原 锦官原野
A = find("src_v7", "*d026cef2*")
for i, (name, xf) in enumerate([
        ("bg_dun1.bin", 0.85), ("bg_dun2.bin", 0.5), ("bg_dun3.bin", 0.5),
        ("bg_dun4.bin", 0.65), ("bg_dun5.bin", 0.6)]):
    strip_bg(A, i, 6, name, xf)
strip_bg(A, 5, 6, "bg_field3.bin", 0.5)    # 锦官原野

# v7 sheet B: 成都 建业 嵩山麓 蜀道 江东水泽 赤壁江岸
B = find("src_v7", "*764cb07a*")
strip_bg(B, 0, 6, "bg_town1.bin", 0.45)    # 成都 (town1)
strip_bg(B, 1, 6, "bg_town2.bin", 0.55)    # 建业 (town2)
strip_bg(B, 2, 6, "bg_field1.bin", 0.5)    # 嵩山麓
strip_bg(B, 3, 6, "bg_field2.bin", 0.25)   # 蜀道
strip_bg(B, 4, 6, "bg_field4.bin", 0.5)    # 江东水泽
strip_bg(B, 5, 6, "bg_field5.bin", 0.45)   # 赤壁江岸

# v5 sheet (3 strips): 洛阳(town5) 洛水原野(field0) 黄巾寨(battle5)
V5 = find("src_v5", "*6bc61779*")
strip_bg(V5, 0, 3, "bg_town5.bin", 0.5, margin=8)
strip_bg(V5, 1, 3, "bg_field0.bin", 0.5, margin=8)
strip_bg(V5, 2, 3, "bg_battle5.bin", 0.5, margin=8)
print("done: 15 backgrounds at 1024x240")
