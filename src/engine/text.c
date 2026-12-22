#include "text.h"
#include "fb.h"
#include <stddef.h>
static int fontHash[2048];
void text_init(void){for(int i=0;i<2048;i++)fontHash[i]=-1;
 for(int i=0;i<FONT_N;i++){u32 h=(font_cps[i]*2654435761u)>>21;
  while(fontHash[h]!=-1)h=(h+1)&2047;
  fontHash[h]=i;}}
static const u16* glyph(u32 cp){u32 h=(cp*2654435761u)>>21;
 while(fontHash[h]!=-1){int i=fontHash[h];if(font_cps[i]==cp)return font_bits[i];h=(h+1)&2047;}
 return NULL;}
static u32 utf8_next(const char **sp){const unsigned char*s=(const unsigned char*)*sp;u32 c=*s;
 if(c<0x80){*sp+=1;return c;}
 if((c&0xE0)==0xC0){c=((c&0x1F)<<6)|(s[1]&0x3F);*sp+=2;return c;}
 if((c&0xF0)==0xE0){c=((c&0x0F)<<12)|((s[1]&0x3F)<<6)|(s[2]&0x3F);*sp+=3;return c;}
 c=((c&0x07)<<18)|((s[1]&0x3F)<<12)|((s[2]&0x3F)<<6)|(s[3]&0x3F);*sp+=4;return c;}
int text_width(const char *s,int sc){int w=0;while(*s){u32 c=utf8_next(&s);w+=(c<0x80?7:13)*sc;}return w;}
void text_draw(Pix *fb,int W,int H,int x,int y,const char *s,Pix col,int sc){
 while(*s){u32 c=utf8_next(&s);const u16*g=glyph(c);int adv=(c<0x80?7:13)*sc;
  if(g){int gw=c<0x80?6:12;
   for(int r=0;r<12;r++){u16 bits=g[r];if(!bits)continue;
    for(int i=0;i<gw;i++)if(bits&(1<<(11-i)))
     for(int dy=0;dy<sc;dy++)for(int dx=0;dx<sc;dx++){
      int px=x+i*sc+dx,py=y+r*sc+dy;
      if(px>=0&&px<W&&py>=0&&py<H)fb[py*W+px]=col;}}}
  x+=adv;}}
void text_shadow(Pix *fb,int W,int H,int x,int y,const char *s,Pix col){
 text_draw(fb,W,H,x+1,y+1,s,C_BLACK,1);text_draw(fb,W,H,x,y,s,col,1);}
void text_center(Pix *fb,int W,int H,int cx,int y,const char *s,Pix col){
 text_shadow(fb,W,H,cx-text_width(s,1)/2,y,s,col);}
void text_big(Pix *fb,int W,int H,int cx,int y,const char *s,Pix col,int sc){
 text_draw(fb,W,H,cx-text_width(s,sc)/2+sc,y+sc,s,C_BLACK,sc);
 text_draw(fb,W,H,cx-text_width(s,sc)/2,y,s,col,sc);}
