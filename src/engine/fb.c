#include "fb.h"
#include <math.h>
#include <stdlib.h>
Pix fbT[TW*TH], fbB[BW*BH];
const Pix C_WHITE=RGB(255,255,255),C_BLACK=RGB(24,18,28),C_GOLD=RGB(255,200,60),
 C_RED=RGB(240,70,55),C_GREEN=RGB(80,230,100),C_BLUE=RGB(80,160,255),C_PURPLE=RGB(200,100,255),
 C_ORANGE=RGB(255,150,45),C_GRAY=RGB(196,182,158),C_DARK=RGB(30,24,20),C_PANEL=RGB(46,34,26),
 C_PANEL2=RGB(122,84,48),C_CYAN=RGB(95,235,235),C_PINK=RGB(255,160,200),C_TEAL=RGB(40,200,180);

Pix blend_over(Pix d,Pix c,int alpha){
 if(alpha<=0)return d;
 int da=(d>>24)&255;
 if(da==0)return (c&0xFFFFFFu)|((u32)(alpha>255?255:alpha)<<24);
 if(alpha>=255)return c;
 if(da==255){int ia=256-alpha;
  int r=((c&255)*alpha+(d&255)*ia)>>8;
  int g=(((c>>8)&255)*alpha+((d>>8)&255)*ia)>>8;
  int b=(((c>>16)&255)*alpha+((d>>16)&255)*ia)>>8;
  return (Pix)(r|(g<<8)|(b<<16)|(255u<<24));}
 int oa=alpha+da*(256-alpha)/256; if(oa<=0)return 0;
 int r=((c&255)*alpha+(d&255)*da*(256-alpha)/256)/oa;
 int g=(((c>>8)&255)*alpha+((d>>8)&255)*da*(256-alpha)/256)/oa;
 int b=(((c>>16)&255)*alpha+((d>>16)&255)*da*(256-alpha)/256)/oa;
 return (Pix)(r|(g<<8)|(b<<16)|((u32)oa<<24));}
void fb_clear(Pix *fb,int w,int h,Pix c){for(int i=0;i<w*h;i++)fb[i]=c;}
void fb_rect(Pix *fb,int W,int H,int x,int y,int w,int h,Pix c){
 int x0=clampi(x,0,W),y0=clampi(y,0,H),x1=clampi(x+w,0,W),y1=clampi(y+h,0,H);
 for(int j=y0;j<y1;j++){Pix*r=fb+j*W;for(int i=x0;i<x1;i++)r[i]=c;}}
void fb_rect_a(Pix *fb,int W,int H,int x,int y,int w,int h,Pix c,int alpha){
 int x0=clampi(x,0,W),y0=clampi(y,0,H),x1=clampi(x+w,0,W),y1=clampi(y+h,0,H);
 for(int j=y0;j<y1;j++)for(int i=x0;i<x1;i++)fb[j*W+i]=blend_over(fb[j*W+i],c,alpha);}
void fb_frame(Pix *fb,int W,int H,int x,int y,int w,int h,Pix c){
 fb_rect(fb,W,H,x,y,w,1,c);fb_rect(fb,W,H,x,y+h-1,w,1,c);
 fb_rect(fb,W,H,x,y,1,h,c);fb_rect(fb,W,H,x+w-1,y,1,h,c);}
/* Walnut panel, triple gold frame (parchment UI theme). */
void fb_panel(Pix *fb,int W,int H,int x,int y,int w,int h){
 fb_rect_a(fb,W,H,x+2,y+2,w,h,C_BLACK,110);
 fb_rect_a(fb,W,H,x,y,w,h,C_PANEL,240);
 fb_frame(fb,W,H,x,y,w,h,RGB(150,112,52));
 fb_frame(fb,W,H,x+1,y+1,w-2,h-2,RGB(220,178,92));
 fb_frame(fb,W,H,x+3,y+3,w-6,h-6,RGB(96,68,40));}
void fb_circle_a(Pix *fb,int W,int H,int cx,int cy,int r,Pix c,int alpha){
 for(int j=-r;j<=r;j++)for(int i=-r;i<=r;i++)if(i*i+j*j<=r*r){
  int x=cx+i,y=cy+j;if(x>=0&&x<W&&y>=0&&y<H)fb[y*W+x]=blend_over(fb[y*W+x],c,alpha);}}
void fb_ellipse_a(Pix *fb,int W,int H,int cx,int cy,int rx,int ry,Pix c,int alpha){
 for(int j=-ry;j<=ry;j++){int ww=rx*(ry?(int)sqrtf(1.0f-(float)j*j/(ry*ry)):1);
  for(int i=-ww;i<=ww;i++){int x=cx+i,y=cy+j;
   if(x>=0&&x<W&&y>=0&&y<H)fb[y*W+x]=blend_over(fb[y*W+x],c,alpha);}}}
void fb_line(Pix *fb,int W,int H,int x0,int y0,int x1,int y1,Pix c,int thick){
 int dx=abs(x1-x0),dy=abs(y1-y0),steps=dx>dy?dx:dy;if(steps<1)steps=1;
 for(int i=0;i<=steps;i++){int x=x0+(x1-x0)*i/steps,y=y0+(y1-y0)*i/steps;
  for(int a=0;a<thick;a++)for(int b=0;b<thick;b++){
   int px=x+a-thick/2,py=y+b-thick/2;
   if(px>=0&&px<W&&py>=0&&py<H)fb[py*W+px]=c;}}}
