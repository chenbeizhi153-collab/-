#include "assets.h"
#include "fb.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Host preview reads the same romfs/ tree from the project root. */
static const char *host_path(const char *path){
#ifdef HOST_PREVIEW
 if(strncmp(path,"romfs:/",7)==0){
  static char buf[128];
  snprintf(buf,sizeof(buf),"romfs/%s",path+7);
  return buf;}
#endif
 return path;}

int assets_load_file(const char *path,void **out,long max_size){
 *out=NULL;
 if(!path||max_size<=0)return 0;
 FILE *f=fopen(host_path(path),"rb");if(!f)return 0;
 long cap=65536; if(cap>max_size)cap=max_size;
 unsigned char *buf=malloc(cap);
 if(!buf){fclose(f);return 0;}
 long total=0;
 for(;;){
  if(total==cap){
   if(cap>=max_size){
    unsigned char probe; size_t got=fread(&probe,1,1,f);
    if(got!=0){fclose(f);free(buf);return 0;} /* oversized: reject */
    break;
   }
   long ncap=(cap>max_size/2)?max_size:cap*2;
   unsigned char *nb=realloc(buf,ncap);
   if(!nb){fclose(f);free(buf);return 0;}
   buf=nb;cap=ncap;
  }
  long want=cap-total; if(want>16384)want=16384;
  size_t got=fread(buf+total,1,(size_t)want,f);
  if(got==0)break;
  total+=(long)got;
  if((long)got<want)break;
 }
 fclose(f);
 if(total<=0){free(buf);return 0;}
 *out=buf;return (int)total;}

static void fallback_sprite(Spr *sp,int seed){
 sp->w=96;sp->h=144;sp->px=malloc(96*144*4);
 if(!sp->px){sp->w=sp->h=0;return;}
 Pix body=seed%2?RGB(90,180,220):RGB(230,170,80);
 for(int y=0;y<144;y++)for(int x=0;x<96;x++){
  int dx=x-48,dy=y-36;Pix c=0;
  if(dx*dx+dy*dy<26*26)c=RGB(255,220,190);
  else if(y>=60&&x>=24&&x<72)c=body;
  else if(y>=116&&x>=28&&x<68)c=RGB(70,60,110);
  sp->px[y*96+x]=c;}}

void assets_load_sprite(const char *path,Spr *sp){
 sp->w=sp->h=0;sp->px=NULL;sp->tex_id=-1;
 void *buf=NULL;int n=assets_load_file(path,&buf,512*1024);
 if(!n||!buf||n<4){free(buf);fallback_sprite(sp,path?path[7]:0);return;}
 u16 *hd=(u16*)buf;int w=hd[0],h=hd[1];
 if(w<1||w>256||h<1||h>256){free(buf);fallback_sprite(sp,1);return;}
 if((long)n<4L+(long)w*(long)h*4L){free(buf);fallback_sprite(sp,1);return;}
 sp->px=malloc((size_t)w*h*4);
 if(!sp->px){free(buf);return;}
 sp->w=w;sp->h=h;memcpy(sp->px,(char*)buf+4,(size_t)w*h*4);free(buf);}

Pix *assets_load_bg(const char *path,int w,int h,int seed){
 void *buf=NULL;int n=assets_load_file(path,&buf,4L+(long)w*h*4);
 if(n==4+w*h*4&&buf){
  /* keep the allocation, expose pixels past the 4-byte header;
   * intentionally never freed (lifetime = process). */
  return (Pix*)((char*)buf+4);}
 free(buf);
 Pix *px=malloc((size_t)w*h*4);
 if(!px)return NULL;
 for(int y=0;y<h;y++){float t=h?(float)y/h:0;
  Pix c=seed?RGB((int)(60+40*t),(int)(40+30*t),(int)(90+40*t))
            :RGB((int)(70+60*t),(int)(120+50*t),(int)(170+40*t));
  for(int x=0;x<w;x++)px[y*w+x]=c;}
 return px;}

void assets_free_sprite(Spr *sp){free(sp->px);sp->px=NULL;sp->w=sp->h=0;}

int assets_try_sprite(const char *path,Spr *sp){
 sp->w=sp->h=0;sp->px=NULL;sp->tex_id=-1;
 void *buf=NULL;int n=assets_load_file(path,&buf,512*1024);
 if(!n||!buf||n<4){free(buf);return 0;}
 u16 *hd=(u16*)buf;int w=hd[0],h=hd[1];
 if(w<1||w>256||h<1||h>256||(long)n<4L+(long)w*(long)h*4L){free(buf);return 0;}
 sp->px=malloc((size_t)w*h*4);if(!sp->px){free(buf);return 0;}
 sp->w=w;sp->h=h;memcpy(sp->px,(char*)buf+4,(size_t)w*h*4);free(buf);return 1;}
Pix *assets_try_bg(const char *path,int *out_w,int *out_h){
 void *buf=NULL;int n=assets_load_file(path,&buf,4L+2048L*512L*4L);
 if(!n||!buf||n<4){free(buf);return NULL;}
 u16 *hd=(u16*)buf;int w=hd[0],h=hd[1];
 if(w<64||w>2048||h<64||h>512||n!=4+w*h*4){free(buf);return NULL;}
 *out_w=w;*out_h=h;return (Pix*)((char*)buf+4);}
