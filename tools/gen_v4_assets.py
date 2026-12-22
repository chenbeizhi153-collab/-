#!/usr/bin/env python3
"""v4 assets: new painted backgrounds, character cutouts, icon sheet -> romfs bins."""
import os, struct
import numpy as np
from PIL import Image, ImageEnhance, ImageFilter
ROOT=os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SRC=os.path.join(ROOT,"assets","src_v4"); ROM=os.path.join(ROOT,"romfs")
os.makedirs(ROM,exist_ok=True)
def save_bin(img,name):
    img=img.convert("RGBA"); w,h=img.size
    open(os.path.join(ROM,name),"wb").write(struct.pack("<HH",w,h)+img.tobytes())
    print(name,w,h)
def bg_img(im,out,out_w=800):
    W,H=im.size; aspect=out_w/240
    if W/H>aspect:
        cw=int(H*aspect); x=(W-cw)//2; im=im.crop((x,0,x+cw,H))
    else:
        ch=int(W/aspect); im=im.crop((0,H-ch,W,H))
    im=im.resize((out_w,240),Image.LANCZOS)
    im=ImageEnhance.Color(im).enhance(1.05)
    im=im.filter(ImageFilter.UnsharpMask(2,60,2))
    save_bin(im,out)
# backgrounds
stack=Image.open(os.path.join(SRC,"backgrounds_town_field_stacked.webp")).convert("RGB")
W,H=stack.size
bg_img(stack.crop((0,0,W,H//2)),"bg_town4.bin")
bg_img(stack.crop((0,H//2,W,H)),"bg_field4.bin")
bg_img(Image.open(os.path.join(SRC,"background_burning_stronghold.webp")).convert("RGB"),"bg_battle4.bin")
def key_magenta(im):
    a=np.asarray(im.convert("RGB")).astype(np.int32)
    # sample bg color from corners
    corners=np.concatenate([a[:20,:20].reshape(-1,3),a[:20,-20:].reshape(-1,3),a[-20:,:20].reshape(-1,3)])
    bgc=np.median(corners,axis=0)
    dist=np.sqrt(((a-bgc)**2).sum(axis=2))
    alpha=np.clip((dist-40)/80.0,0,1)
    r,g,b=a[...,0],a[...,1],a[...,2]
    excess=np.minimum(r,b)-g
    spill=(excess>35)&(r>90)&(b>90)
    r=np.where(spill,r-(excess*0.7).astype(np.int32),r)
    b=np.where(spill,b-(excess*0.7).astype(np.int32),b)
    rgba=np.dstack([np.clip(r,0,255),g,np.clip(b,0,255),(alpha*255)]).astype(np.uint8)
    rgba[alpha==0]=0
    return Image.fromarray(rgba,"RGBA")
# characters: 5 figures across
sheet=key_magenta(Image.open(os.path.join(SRC,"characters_sheet_magenta.webp")))
W,H=sheet.size
names=["v4_hero","v4_pet","v4_soldier","v4_archer","v4_boss"]
# find column segments by alpha projection
segs=[(0,465),(430,725),(720,1075),(1070,1385),(1380,2048)]
print("char segments",segs)
for i,(x0,x1) in enumerate(segs[:5]):
    cell=sheet.crop((max(0,x0-8),0,min(W,x1+8),H))
    bbox=cell.getbbox()
    if bbox: cell=cell.crop(bbox)
    target_h=200 if i!=1 else 110
    scale=min(target_h/cell.height,240/cell.width)
    cell=cell.resize((max(1,int(cell.width*scale)),max(1,int(cell.height*scale))),Image.LANCZOS)
    cell=cell.filter(ImageFilter.UnsharpMask(2,55,2))
    save_bin(cell,f"{names[i]}.bin")
# icons 7x3
icons=key_magenta(Image.open(os.path.join(SRC,"icons_sheet_magenta_7x3.webp")))
W,H=icons.size; idx=0
for r in range(3):
    for c in range(7):
        cell=icons.crop((c*W//7,r*H//3,(c+1)*W//7,(r+1)*H//3))
        bbox=cell.getbbox()
        if bbox: cell=cell.crop(bbox)
        # center square crop
        s=min(cell.width,cell.height)
        cell=cell.crop(((cell.width-s)//2,(cell.height-s)//2,(cell.width+s)//2,(cell.height+s)//2))
        cell=cell.resize((64,64),Image.LANCZOS)
        save_bin(cell,f"icon_v4_{idx}.bin"); idx+=1
print("done",idx)
