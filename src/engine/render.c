/* Render implementation. GPU path proven in the old slice build:
 * RGBA8 textures tiled into PICA Morton order, linear filtering,
 * CPU-composed overlay texture re-uploaded per frame. Any GPU
 * failure leaves gpu_mode=0 and the software path renders the
 * identical scene (also used by host preview). */
#include "render.h"
#include "fb.h"
#include <3ds.h>
#ifndef HOST_PREVIEW
#include <citro2d.h>
#endif
#include <stdlib.h>
#include <string.h>

static int gpu_mode=0;
int render_gpu_active(void){return gpu_mode;}

/* ---- draw queue (GPU mode; CPU mode draws immediately) ---- */
#define MAX_SPRITES 128
#define MAX_BGS 8
#define MAX_CMDS 128
typedef struct{int kind;Spr *sp;int cx,base_y,target_h,flip;
 int rx,ry,alpha,blend;u32 tint;} DrawCmd; /* kind 0 sprite, 1 shadow */
static DrawCmd draw_q[MAX_CMDS]; static int draw_n=0;
static const Pix *bg_px[MAX_BGS]; static int bg_w[MAX_BGS],bg_h[MAX_BGS],bg_n=0;
static Spr *spr_reg[MAX_SPRITES]; static int spr_n=0;
static int frame_bg=-1,frame_cam=0,frame_bottom_bg=-1;

void render_register_bg(const Pix *px,int w,int h){
 if(bg_n<MAX_BGS){bg_px[bg_n]=px;bg_w[bg_n]=w;bg_h[bg_n]=h;bg_n++;}}
void render_register_sprite(Spr *sp){
 if(spr_n<MAX_SPRITES){sp->tex_id=spr_n;spr_reg[spr_n++]=sp;}}
static int bg_index(const Pix *px){
 for(int i=0;i<bg_n;i++)if(bg_px[i]==px)return i;
 return -1;}

void render_begin_frame(void){
 draw_n=0;frame_bg=-1;frame_bottom_bg=-1;
 if(gpu_mode){memset(fbT,0,sizeof(fbT));memset(fbB,0,sizeof(fbB));}}

/* ---- CPU drawing ---- */
static void cpu_bg(const Pix *px,int w,int h,int cam_x){
 if(!px)return;
 cam_x=clampi(cam_x,0,w>TW?w-TW:0);
 for(int y=0;y<TH&&y<h;y++)for(int x=0;x<TW&&x+cam_x<w;x++)
  fbT[y*TW+x]=px[y*w+x+cam_x];}
static void cpu_bottom_bg(const Pix *px,int w,int h){
 if(!px)return;
 for(int y=0;y<BH&&y<h;y++)for(int x=0;x<BW&&x<w;x++)
  fbB[y*BW+x]=px[y*w+x];}
static void cpu_sprite(Spr *sp,int cx,int base_y,int target_h,int flip,u32 tint,int blend,int alpha){
 if(!sp->px||sp->h<2||sp->w<2)return;
 int th=target_h<8?8:target_h;
 int tw=sp->w*th/sp->h; if(tw<8)tw=8;
 int x0=cx-tw/2,y0=base_y-th;
 for(int j=0;j<th;j++){int py=y0+j;if(py<0||py>=TH)continue;
  float sy=(j+0.5f)*sp->h/th-0.5f;int iy=(int)sy;float fy=sy-iy;
  if(iy<0){iy=0;fy=0;} if(iy>sp->h-2){iy=sp->h-2;fy=1;}
  for(int i=0;i<tw;i++){int px=x0+i;if(px<0||px>=TW)continue;
   float sx=(i+0.5f)*sp->w/tw-0.5f; if(flip)sx=sp->w-1-sx;
   int ix=(int)sx;float fx=sx-ix;
   if(ix<0){ix=0;fx=0;} if(ix>sp->w-2){ix=sp->w-2;fx=1;}
   int ix1=ix+1<sp->w?ix+1:sp->w-1,iy1=iy+1<sp->h?iy+1:sp->h-1;
   Pix c00=sp->px[iy*sp->w+ix],c10=sp->px[iy*sp->w+ix1];
   Pix c01=sp->px[iy1*sp->w+ix],c11=sp->px[iy1*sp->w+ix1];
   float w00=(1-fx)*(1-fy),w10=fx*(1-fy),w01=(1-fx)*fy,w11=fx*fy;
   float a=((c00>>24)&255)*w00+((c10>>24)&255)*w10+((c01>>24)&255)*w01+((c11>>24)&255)*w11;
   if(a<10)continue;
   float r=(c00&255)*w00+(c10&255)*w10+(c01&255)*w01+(c11&255)*w11;
   float g=((c00>>8)&255)*w00+((c10>>8)&255)*w10+((c01>>8)&255)*w01+((c11>>8)&255)*w11;
   float b=((c00>>16)&255)*w00+((c10>>16)&255)*w10+((c01>>16)&255)*w01+((c11>>16)&255)*w11;
   r+=( (tint&255)-r)*blend/255;g+=(((tint>>8)&255)-g)*blend/255;b+=(((tint>>16)&255)-b)*blend/255;
   int aa=(int)(a*alpha/255);if(aa<8)continue;
   Pix src=(Pix)((int)r|((int)g<<8)|((int)b<<16)|((u32)aa<<24));
   fbT[py*TW+px]=blend_over(fbT[py*TW+px],src,aa);}}}

void render_draw_bg(const Pix *px,int w,int h,int cam_x){
 if(gpu_mode){frame_bg=bg_index(px);frame_cam=cam_x;}
 else cpu_bg(px,w,h,cam_x);}
void render_draw_bottom_bg(const Pix *px,int w,int h){
 if(gpu_mode){frame_bottom_bg=bg_index(px);}
 else cpu_bottom_bg(px,w,h);}
void render_draw_sprite_ex(Spr *sp,int cx,int base_y,int target_h,int flip,u32 tint,int blend,int alpha){
 if(gpu_mode){if(draw_n<MAX_CMDS){DrawCmd*d=&draw_q[draw_n++];
   d->kind=0;d->sp=sp;d->cx=cx;d->base_y=base_y;d->target_h=target_h;d->flip=flip;
   d->tint=tint;d->blend=blend;d->alpha=alpha;}}
 else cpu_sprite(sp,cx,base_y,target_h,flip,tint,blend,alpha);}
void render_draw_sprite(Spr *sp,int cx,int base_y,int target_h,int flip){
 render_draw_sprite_ex(sp,cx,base_y,target_h,flip,0,0,255);}
void render_draw_shadow(int cx,int cy,int rx,int ry,int alpha){
 if(gpu_mode){if(draw_n<MAX_CMDS){DrawCmd*d=&draw_q[draw_n++];
   d->kind=1;d->sp=NULL;d->cx=cx;d->base_y=cy;d->rx=rx;d->ry=ry;d->alpha=alpha;}}
 else fb_ellipse_a(fbT,TW,TH,cx,cy,rx,ry,C_BLACK,alpha);}

/* ---- software present (CPU fallback + host + splash) ---- */
static void present_soft(void){
 u16 w,h;u8 *fb=gfxGetFramebuffer(GFX_TOP,GFX_LEFT,&w,&h);
 for(int y=0;y<TH;y++)for(int x=0;x<TW;x++){Pix c=fbT[y*TW+x];
  int idx=((x*240)+(239-y))*3;
  fb[idx]=(c>>16)&255;fb[idx+1]=(c>>8)&255;fb[idx+2]=c&255;}
 fb=gfxGetFramebuffer(GFX_BOTTOM,GFX_LEFT,&w,&h);
 for(int y=0;y<BH;y++)for(int x=0;x<BW;x++){Pix c=fbB[y*BW+x];
  int idx=((x*240)+(239-y))*3;
  fb[idx]=(c>>16)&255;fb[idx+1]=(c>>8)&255;fb[idx+2]=c&255;}
 gfxFlushBuffers();gfxSwapBuffers();}

#ifndef HOST_PREVIEW
/* ---- citro2d GPU present ---- */
typedef struct{C3D_Tex tex;Tex3DS_SubTexture sub;int w,h,tw,th,ok;} GTex;
static GTex g_bg[MAX_BGS],g_spr[MAX_SPRITES],g_over_t,g_over_b;
static C3D_RenderTarget *g_top=NULL,*g_bot=NULL;
static u8 *g_tile_buf=NULL;
static int pow2ge(int v){int p=8;while(p<v)p*=2;return p;}
/* Tile RGBA8888 into PICA Morton order, ABGR byte order, top row first. */
static const u8 morton_tab[64]={0,1,4,5,16,17,20,21,2,3,6,7,18,19,22,23,
 8,9,12,13,24,25,28,29,10,11,14,15,26,27,30,31,
 32,33,36,37,48,49,52,53,34,35,38,39,50,51,54,55,
 40,41,44,45,56,57,60,61,42,43,46,47,58,59,62,63};
static void tile_rgba(u8 *dst,int tw,int th,const Pix *src,int sw,int sh){
 int bw=tw>>3;(void)th;
 for(int by=0;by<sh;by+=8)for(int bx=0;bx<sw;bx+=8){
  int any=0;int ymax0=by+8<sh?by+8:sh,xmax0=bx+8<sw?bx+8:sw;
  for(int y=by;y<ymax0&&!any;y++)for(int x=bx;x<xmax0;x++)if(src[y*sw+x]){any=1;break;}
  u8 *blk=dst+((size_t)(by>>3)*bw+(bx>>3))*256;
  memset(blk,0,256);
  if(!any)continue;
  int ymax=by+8<sh?by+8:sh,xmax=bx+8<sw?bx+8:sw;
  for(int y=by;y<ymax;y++){const Pix *row=src+y*sw;
   for(int x=bx;x<xmax;x++){Pix c=row[x];if(!c)continue;
    u8 *d=blk+morton_tab[((y&7)<<3)|(x&7)]*4;
    d[0]=(c>>24)&255;d[1]=(c>>16)&255;d[2]=(c>>8)&255;d[3]=c&255;}}}}
static int make_gtex(GTex *g,const Pix *px,int w,int h){
 g->w=w;g->h=h;g->tw=pow2ge(w);g->th=pow2ge(h);g->ok=0;
 if(!px||w<=0||h<=0)return 0;
 if(!C3D_TexInit(&g->tex,(u16)g->tw,(u16)g->th,GPU_RGBA8))return 0;
 C3D_TexSetFilter(&g->tex,GPU_LINEAR,GPU_LINEAR);
 C3D_TexSetWrap(&g->tex,GPU_CLAMP_TO_EDGE,GPU_CLAMP_TO_EDGE);
 u8 *buf=linearAlloc((size_t)g->tw*g->th*4);
 if(!buf)return 0;
 tile_rgba(buf,g->tw,g->th,px,w,h);
 C3D_TexUpload(&g->tex,buf);
 linearFree(buf);
 g->sub=(Tex3DS_SubTexture){(u16)w,(u16)h,0.0f,1.0f,(float)w/g->tw,1.0f-(float)h/g->th};
 g->ok=1;return 1;}
static int make_overlay(GTex *g,int w,int h){
 g->w=w;g->h=h;g->tw=512;g->th=256;g->ok=0;
 if(!C3D_TexInit(&g->tex,512,256,GPU_RGBA8))return 0;
 C3D_TexSetFilter(&g->tex,GPU_LINEAR,GPU_LINEAR);
 C3D_TexSetWrap(&g->tex,GPU_CLAMP_TO_EDGE,GPU_CLAMP_TO_EDGE);
 g->sub=(Tex3DS_SubTexture){(u16)w,(u16)h,0,1,(float)w/512,1.0f-(float)h/256};
 g->ok=1;return 1;}
static void draw_gtex(GTex *g,float x,float y,float w,float h){
 if(!g->ok)return;
 C2D_Image img={&g->tex,&g->sub};
 C2D_DrawParams pr={{x,y,w,h},{0,0},0.0f,0.0f};
 C2D_DrawImage(img,&pr,NULL);}
static void upload_overlay(GTex *g,const Pix *fb,int w,int h){
 tile_rgba(g_tile_buf,g->tw,g->th,fb,w,h);
 C3D_TexUpload(&g->tex,g_tile_buf);}
static void gpu_present(void){
 C3D_FrameBegin(C3D_FRAME_SYNCDRAW);
 C2D_TargetClear(g_top,C2D_Color32(26,22,38,255));
 C2D_SceneBegin(g_top);
 if(frame_bg>=0&&g_bg[frame_bg].ok){
  GTex *bg=&g_bg[frame_bg];
  int sx=clampi(frame_cam,0,bg->w>TW?bg->w-TW:0);
  Tex3DS_SubTexture sub={(u16)TW,(u16)TH,(float)sx/bg->tw,1.0f,
   (float)(sx+TW)/bg->tw,1.0f-(float)TH/bg->th};
  C2D_Image img={&bg->tex,&sub};
  C2D_DrawParams pr={{0,0,TW,TH},{0,0},0.0f,0.0f};
  C2D_DrawImage(img,&pr,NULL);}
 for(int i=0;i<draw_n;i++){DrawCmd *d=&draw_q[i];
  if(d->kind==1){
   C2D_DrawEllipseSolid((float)(d->cx-d->rx),(float)(d->base_y-d->ry),0.0f,
    (float)(d->rx*2),(float)(d->ry*2),C2D_Color32(10,8,16,d->alpha));
  }else if(d->sp&&d->sp->tex_id>=0&&d->sp->tex_id<spr_n){
   GTex *g=&g_spr[d->sp->tex_id];if(!g->ok)continue;
   float dh=(float)d->target_h;if(dh<8)dh=8;
   float dw=(float)d->sp->w*d->target_h/d->sp->h;if(dw<8)dw=8;
   C2D_Image img={&g->tex,&g->sub};
   C2D_DrawParams pr={{d->flip?d->cx+dw/2:d->cx-dw/2,(float)d->base_y-dh,
    d->flip?-dw:dw,dh},{0,0},0.0f,0.0f};
   C2D_ImageTint tint;C2D_AlphaImageTint(&tint,1.0f);
   {u32 tc=C2D_Color32(d->tint&255,(d->tint>>8)&255,(d->tint>>16)&255,d->alpha);
    for(int k=0;k<4;k++){tint.corners[k].color=tc;tint.corners[k].blend=d->blend/255.0f;}}
   C2D_DrawImage(img,&pr,&tint);}}
 upload_overlay(&g_over_t,fbT,TW,TH);
 draw_gtex(&g_over_t,0,0,TW,TH);
 C2D_TargetClear(g_bot,C2D_Color32(26,22,38,255));
 C2D_SceneBegin(g_bot);
 if(frame_bottom_bg>=0)draw_gtex(&g_bg[frame_bottom_bg],0,0,BW,BH);
 upload_overlay(&g_over_b,fbB,BW,BH);
 draw_gtex(&g_over_b,0,0,BW,BH);
 C3D_FrameEnd(0);}
void render_init_gpu(void){
 gpu_mode=0;
 if(!C3D_Init(C3D_DEFAULT_CMDBUF_SIZE))return;
 if(!C2D_Init(4096)){C3D_Fini();return;}
 C2D_Prepare();
 g_top=C2D_CreateScreenTarget(GFX_TOP,GFX_LEFT);
 g_bot=C2D_CreateScreenTarget(GFX_BOTTOM,GFX_LEFT);
 g_tile_buf=linearAlloc(512*256*4);
 if(!g_top||!g_bot||!g_tile_buf)return;
 int ok=1;
 for(int i=0;i<bg_n;i++)ok&=make_gtex(&g_bg[i],bg_px[i],bg_w[i],bg_h[i]);
 for(int i=0;i<spr_n;i++)ok&=make_gtex(&g_spr[i],spr_reg[i]->px,spr_reg[i]->w,spr_reg[i]->h);
 ok&=make_overlay(&g_over_t,TW,TH);
 ok&=make_overlay(&g_over_b,BW,BH);
 if(ok)gpu_mode=1;}
void render_exit_gpu(void){
 if(!gpu_mode)return;
 C2D_Fini();C3D_Fini();gpu_mode=0;}
#else
void render_init_gpu(void){gpu_mode=0;}
void render_exit_gpu(void){}
#endif

void render_present(void){
#ifndef HOST_PREVIEW
 if(gpu_mode){gpu_present();return;}
#endif
 present_soft();
 if(!gpu_mode)gspWaitForVBlank();}
