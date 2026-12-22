/* HUD (top) + bottom tabs/panels: 地图/装备/技能/背包/任务 tabs,
 * shop/craft/enhance panels from NPCs. Solo protagonist: every
 * panel is the 剑客's own (12 sword skills, own gear/bag); the
 * 元神 pet is shown as an assist, never a second party member.
 * Every panel has a visible B 返回 button (key + touch). Item
 * icons are drawn per slot/quality; battle/HUD menu commands use
 * the polished v4 icons (icon_v4_N.bin, procedural fallback). */
#include <3ds.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
#include "game.h"
#include "../engine/fb.h"
#include "../engine/text.h"
#include "../engine/render.h"
#include "../engine/audio.h"

static const Pix QUAL_COL[QUAL_N]={
 (Pix)0xFFC8C8C8u,(Pix)0xFF50E650u,(Pix)0xFFFFA050u,
 (Pix)0xFFFF64C8u,(Pix)0xFF28A0FFu,(Pix)0xFF3C3CFFu};
static const char *TAB_NAMES[5]={"地图","装备","技能","背包","任务"};

static void bar(Pix*fb,int W,int H,int x,int y,int w,int h,int v,int mx,Pix c){
 fb_rect(fb,W,H,x,y,w,h,RGB(18,16,30));
 fb_frame(fb,W,H,x,y,w,h,RGB(120,105,80));
 int fw=mx>0?clampi(v,0,mx)*(w-2)/mx:0;
 if(fw>0){fb_rect(fb,W,H,x+1,y+1,fw,h-2,c);
  fb_rect_a(fb,W,H,x+1,y+1,fw,(h-2)/2,C_WHITE,70);}}

/* ---- v4 polished menu icons (romfs:/icon_v4_N.bin) ----
 * Loaded lazily on first menu draw so main.c asset loading and
 * the CIA build need no change when art lands; each file is the
 * standard RGBA bin (u16le w,h + RGBA8888). A missing file keeps
 * icons_v4_ok[idx]=0 and draw_cmd_icon() paints a procedural
 * glyph in the same framed slot, so menus never show blanks. */
static int icons_v4_tried=0;
static void icons_v4_load(void){
 if(icons_v4_tried)return;
 icons_v4_tried=1;
 for(int i=0;i<ICON_V4_N;i++){char path[40];
  snprintf(path,sizeof(path),"romfs:/icon_v4_%d.bin",i);
  g_assets.icons_v4_ok[i]=
   assets_try_sprite(path,&g_assets.icons_v4[i]);}}

/* Nearest-neighbour blit of a sprite into a square slot. */
static void blit_icon(Pix*fb,int W,int H,int x,int y,int size,const Spr*ic){
 if(!ic||!ic->px||ic->w<1||ic->h<1||size<1)return;
 for(int j=0;j<size;j++)for(int i=0;i<size;i++){
  int px=x+i,py=y+j;if(px<0||px>=W||py<0||py>=H)continue;
  Pix col=ic->px[(j*ic->h/size)*ic->w+(i*ic->w/size)];
  fb[py*W+px]=blend_over(fb[py*W+px],col,(col>>24)&255);}}

/* Procedural stand-in glyphs, grouped by icon_v4 index meaning. */
static void cmd_icon_fallback(Pix*fb,int W,int H,int x,int y,int s,int idx){
 int cx=x+s/2,cy=y+s/2;
 switch(idx){
 case 0:case 15: /* swords */
  fb_line(fb,W,H,cx-s/4,cy+s/4,cx+s/4,cy-s/3,RGB(225,235,250),3);
  fb_line(fb,W,H,cx+s/4,cy+s/4,cx-s/4,cy-s/3,C_CYAN,2);
  fb_line(fb,W,H,cx-s/4,cy+s/6,cx-s/8,cy+s/3,C_GOLD,3);
  fb_line(fb,W,H,cx+s/4,cy+s/6,cx+s/8,cy+s/3,C_GOLD,3);break;
 case 11:case 12:{ /* potion flask */
  Pix c=idx==11?C_RED:C_BLUE;
  fb_rect(fb,W,H,cx-2,cy-s/3,4,s/6,C_GOLD);
  fb_circle_a(fb,W,H,cx,cy+s/8,s/4,c,255);
  fb_circle_a(fb,W,H,cx-s/8,cy,s/10,C_WHITE,220);}break;
 case 13:case 10: /* shield / dome */
  fb_circle_a(fb,W,H,cx,cy-s/8,s/4,C_GOLD,255);
  fb_rect(fb,W,H,cx-s/4,cy-s/8,s/2,s/4,RGB(70,90,150));
  fb_line(fb,W,H,cx,cy+s/3,cx-s/4,cy+s/8,C_GOLD,3);
  fb_line(fb,W,H,cx,cy+s/3,cx+s/4,cy+s/8,C_GOLD,3);
  fb_circle_a(fb,W,H,cx,cy,3,C_CYAN,255);break;
 case 14:case 18: /* winged boot: flee / speed */
  fb_line(fb,W,H,cx-s/3,cy-s/4,cx-s/12,cy-s/12,C_WHITE,3);
  fb_line(fb,W,H,cx-s/3,cy-s/12,cx-s/12,cy,C_WHITE,3);
  fb_rect(fb,W,H,cx-s/12,cy-s/6,s/5,s/3,RGB(150,100,60));
  fb_rect(fb,W,H,cx-s/12,cy+s/12,s/3,s/6,RGB(110,72,40));break;
 case 5: /* heal cross */
  fb_circle_a(fb,W,H,cx,cy,s/3,RGB(40,110,60),255);
  fb_rect(fb,W,H,cx-2,cy-s/4,4,s/2,C_WHITE);
  fb_rect(fb,W,H,cx-s/4,cy-2,s/2,4,C_WHITE);break;
 case 2: /* lightning */
  fb_line(fb,W,H,cx+s/8,cy-s/3,cx-s/6,cy,C_CYAN,3);
  fb_line(fb,W,H,cx-s/6,cy,cx+s/12,cy,C_WHITE,3);
  fb_line(fb,W,H,cx+s/12,cy,cx-s/8,cy+s/3,C_CYAN,3);break;
 case 4:case 7: /* fire / meteor */
  fb_circle_a(fb,W,H,cx,cy+s/8,s/4,C_ORANGE,255);
  fb_circle_a(fb,W,H,cx,cy,s/7,C_GOLD,255);
  fb_line(fb,W,H,cx-s/3,cy-s/3,cx-s/8,cy-s/8,C_ORANGE,2);break;
 case 8: /* wings */
  for(int k=0;k<3;k++){
   fb_line(fb,W,H,cx,cy+s/4,cx-s/3,cy-s/4+k*4,C_WHITE,3);
   fb_line(fb,W,H,cx,cy+s/4,cx+s/3,cy-s/4+k*4,C_GOLD,3);}break;
 case 1:case 9: /* wind / sword swirl */
  for(int a=0;a<3;a++)for(int i=0;i<=6;i++){float t=-1.1f+i*0.36f;
   fb_circle_a(fb,W,H,cx+(int)(cosf(t)*(s/3-a*3)),
    cy+(int)(sinf(t)*(s/3-a*3)),2,C_TEAL,230);}
  fb_line(fb,W,H,cx-s/4,cy+s/4,cx+s/4,cy-s/4,C_WHITE,2);break;
 default: /* crystal / gear gem */
  fb_circle_a(fb,W,H,cx,cy,s/4,C_CYAN,255);
  fb_circle_a(fb,W,H,cx-s/10,cy-s/10,s/10,C_WHITE,255);
  fb_frame(fb,W,H,cx-s/4,cy-s/4,s/2,s/2,C_GOLD);break;}}

void draw_cmd_icon(int on_bottom,int x,int y,int size,int idx,int highlighted){
 Pix*fb=on_bottom?fbB:fbT;int W=on_bottom?BW:TW,H=on_bottom?BH:TH;
 icons_v4_load();
 /* soft shadow + dark slot so the baked icon frame sits polished */
 fb_rect_a(fb,W,H,x+2,y+2,size,size,C_BLACK,120);
 fb_rect(fb,W,H,x,y,size,size,RGB(22,20,40));
 if(idx>=0&&idx<ICON_V4_N&&g_assets.icons_v4_ok[idx])
  blit_icon(fb,W,H,x+1,y+1,size-2,&g_assets.icons_v4[idx]);
 else cmd_icon_fallback(fb,W,H,x,y,size,idx);
 fb_frame(fb,W,H,x,y,size,size,highlighted?C_GOLD:RGB(120,105,80));
 if(highlighted)fb_frame(fb,W,H,x-1,y-1,size+2,size+2,C_GOLD);}

/* 12 skill icons per class (icon_v4 indices). Each row matches
 * that class's SKILLS_ALL tree; non-剑客 rows avoid sword glyphs
 * (0/9/15) so 豪杰/阴阳师/仙术士 never show sword skill icons.
 * 剑客： 疾风1 破军15 回风9 剑气3 铁壁10 凌波14 雷霆2 万剑7 苍龙4 不灭5 斩天0 剑神8
 * 豪杰： 开山4 裂地7 旋风1 崩山3 不动13 狂战14 天崩2 盘古7 刑天4 不屈5 开天0→4 战神8
 * 阴阳： 风刃1 火羽4 旋风1→9? use 6 冰霜3 结界10 太极6 雷阵2 天火7 朱雀4 调和5 灭世2 天师8
 * 仙术： 圣光5 雷光2 甘霖1 冰封3 回春5 仙风14 雷霆2 陨星7 灵鹤8 甘霖5 神雷2 羽化8 */
static const int SKILL_ICON_V4[4][SKILL_N]={
 {1,15,9,3,10,14,2,7,4,5,0,8},
 {4,7,1,3,13,14,2,7,4,5,4,8},
 {1,4,6,3,10,6,2,7,4,5,2,8},
 {5,2,1,3,5,14,2,7,8,5,2,8}};

/* Unique procedural icon: silhouette per slot, frame/gem per
 * quality, pips = quality tier. Weapon shape varies by class. */
void draw_icon(int on_bottom,int x,int y,int size,const Item *it){
 Pix*fb=on_bottom?fbB:fbT;int W=on_bottom?BW:TW,H=on_bottom?BH:TH;
 fb_rect(fb,W,H,x,y,size,size,RGB(24,28,52));
 if(!it||it->slot<0){fb_frame(fb,W,H,x,y,size,size,RGB(120,105,80));return;}
 Pix qc=QUAL_COL[it->quality];
 /* weapon slot icon is bound to the ITEM's class （斧/羽扇/法杖
  * never render as a sword); other slots share armour icons */
 if(it->slot==0&&it->cls>=0&&g_assets.weapon_icon_ok[it->cls])
  blit_icon(fb,W,H,x,y,size,&g_assets.weapon_icon[it->cls]);
 else if(g_assets.equip_icon_ok)
  blit_icon(fb,W,H,x,y,size,&g_assets.equip_icon[it->slot]);
 fb_frame(fb,W,H,x,y,size,size,qc);
 if(it->quality>=3)fb_frame(fb,W,H,x+1,y+1,size-2,size-2,qc);
 if(it->enh>=10&&size>=28&&(g_game.frame/12)%2==0)
  fb_frame(fb,W,H,x-1,y-1,size+2,size+2,it->enh>=15?C_GOLD:C_PURPLE);
 /* quality pips along the bottom edge */
 if(size>=20)for(int q=0;q<=it->quality;q++)
  fb_circle_a(fb,W,H,x+5+q*6,y+size-5,2,qc,255);
 if(it->enh>0&&size>=28){char b[8];snprintf(b,sizeof(b),"+%d",it->enh);
  fb_rect_a(fb,W,H,x+size-text_width(b,1)-4,y+1,text_width(b,1)+3,13,C_DARK,200);
  text_draw(fb,W,H,x+size-text_width(b,1)-2,y+2,b,C_GOLD,1);}}

void draw_weapon_icon(int on_bottom,int x,int y,int size,int cls,int highlighted){
 Pix*fb=on_bottom?fbB:fbT;int W=on_bottom?BW:TW,H=on_bottom?BH:TH;
 cls=clampi(cls,0,3);
 fb_rect_a(fb,W,H,x+2,y+2,size,size,C_BLACK,120);
 fb_rect(fb,W,H,x,y,size,size,RGB(22,20,40));
 if(g_assets.weapon_icon_ok[cls])
  blit_icon(fb,W,H,x+1,y+1,size-2,&g_assets.weapon_icon[cls]);
 else cmd_icon_fallback(fb,W,H,x,y,size,0);
 fb_frame(fb,W,H,x,y,size,size,highlighted?C_GOLD:RGB(120,105,80));
 if(highlighted)fb_frame(fb,W,H,x-1,y-1,size+2,size+2,C_GOLD);}

void draw_skill_icon(int on_bottom,int x,int y,int size,int idx,int learned){
 Pix*fb=on_bottom?fbB:fbT;
 idx=clampi(idx,0,SKILL_N-1);
 draw_cmd_icon(on_bottom,x,y,size,
  SKILL_ICON_V4[clampi(g_game.cls,0,3)][idx],0);
 if(skill_def(idx)->adv)fb_circle_a(fb,on_bottom?BW:TW,on_bottom?BH:TH,
  x+size-4,y+4,3,C_GOLD,255);
 if(!learned)fb_rect_a(fb,on_bottom?BW:TW,on_bottom?BH:TH,
  x,y,size,size,C_BLACK,150);
}

void draw_back_btn_top(void){
 fb_rect_a(fbT,TW,TH,332,6,62,20,C_DARK,200);
 fb_frame(fbT,TW,TH,332,6,62,20,C_GOLD);
 text_center(fbT,TW,TH,363,10,"B 返回",C_GOLD);}

/* ---------------- top HUD ---------------- */
void hud_draw_top(void){Game*g=&g_game;char buf[96];
 if(g->scene==SCENE_TITLE||g->battle)return;
 /* compact portrait card, top-left only -- no field skill bar,
  * fighting happens on the battle command screen. */
 fb_rect_a(fbT,TW,TH,6,6,158,48,C_DARK,185);
 fb_frame(fbT,TW,TH,6,6,158,48,RGB(220,178,92));
 if(g_assets.portrait_ok[g->cls])blit_icon(fbT,TW,TH,10,10,40,&g_assets.portrait[g->cls]);
 else{fb_rect(fbT,TW,TH,10,10,40,40,RGB(40,60,90));
  text_big(fbT,TW,TH,30,18,g->cls==0?"剑":g->cls==1?"斧":g->cls==2?"扇":"杖",C_GOLD,2);}
 fb_frame(fbT,TW,TH,10,10,40,40,C_GOLD);
 snprintf(buf,sizeof(buf),"%s Lv.%d",CLS_NAMES[g->cls],g->level);
 text_shadow(fbT,TW,TH,56,9,buf,C_WHITE);
 bar(fbT,TW,TH,56,24,102,9,g->hp,g->hpmax,RGB(80,220,95));
 snprintf(buf,sizeof(buf),"%d/%d",g->hp,g->hpmax);
 text_draw(fbT,TW,TH,88,24,buf,C_WHITE,1);
 bar(fbT,TW,TH,56,36,102,8,g->mp,g->mpmax,RGB(80,150,255));
 bar(fbT,TW,TH,56,46,102,4,g->exp,exp_need(g->level),C_GOLD);
 snprintf(buf,sizeof(buf),"金币 %d  药x%d 蓝x%d",g->gold,g->hp_pot,g->mp_pot);
 fb_rect_a(fbT,TW,TH,6,57,text_width(buf,1)+14,17,C_DARK,175);
 fb_frame(fbT,TW,TH,6,57,text_width(buf,1)+14,17,RGB(150,112,52));
 text_shadow(fbT,TW,TH,13,59,buf,C_GOLD);
 if(g->scene!=SCENE_DUNGEON&&!g->panel&&g->dlg_npc<0){
  fb_rect_a(fbT,TW,TH,256,6,138,35,C_DARK,170);
  fb_frame(fbT,TW,TH,256,6,138,35,RGB(150,112,52));
  text_shadow(fbT,TW,TH,263,9,quest_title(),C_GOLD);
  text_shadow(fbT,TW,TH,263,24,quest_desc(),C_WHITE);}
 if(g->toast_t>0){
  int tw=text_width(g->toast,1);
  if(tw<=352){int w=tw+22;
   fb_rect_a(fbT,TW,TH,200-w/2,84,w,20,C_DARK,210);
   fb_frame(fbT,TW,TH,200-w/2,84,w,20,C_GOLD);
   text_center(fbT,TW,TH,200,88,g->toast,C_WHITE);}
  else{/* long toast: split at a UTF-8 boundary into two lines */
   char l1[64],l2[64];int bi=0,chars=0;
   const unsigned char *q=(const unsigned char*)g->toast;
   while(*q&&chars<26){int len=(*q<0x80)?1:((*q&0xE0)==0xC0?2:3);
    for(int k=0;k<len&&bi<60;k++)l1[bi++]=q[k];q+=len;chars++;}
   l1[bi]=0;snprintf(l2,sizeof(l2),"%s",(const char*)q);
   fb_rect_a(fbT,TW,TH,24,80,352,36,C_DARK,215);
   fb_frame(fbT,TW,TH,24,80,352,36,C_GOLD);
   text_center(fbT,TW,TH,200,84,l1,C_WHITE);
   text_center(fbT,TW,TH,200,100,l2,C_GOLD);}}
 if(g->loot_t>0&&g->loot.slot>=0){
  fb_panel(fbT,TW,TH,248,112,146,54);
  draw_icon(0,255,120,38,&g->loot);
  text_shadow(fbT,TW,TH,299,118,"获得装备",C_GOLD);
  text_shadow(fbT,TW,TH,299,134,g->loot.name,QUAL_COL[g->loot.quality]);
  char rs[40];int ok=can_equip(&g->loot,rs,sizeof(rs));
  text_shadow(fbT,TW,TH,299,150,ok?"背包中可装备":rs,ok?C_GREEN:C_RED);}
 if(g->panel||g->dlg_npc>=0)draw_back_btn_top();
}

/* ---------------- bottom panels ---------------- */
static Item shop_stock[6];static int shop_ready=0;
static int shop_cls=-1,shop_lv=-1;
static void shop_gen(void){shop_ready=1;
 shop_cls=g_game.cls;shop_lv=g_game.level;
 shop_stock[0]=make_item(g_game.cls,0,1,g_game.level);
 shop_stock[1]=make_item(g_game.cls,2,2,g_game.level+4);
 shop_stock[2]=make_item(g_game.cls,7,1,g_game.level);
 shop_stock[3]=make_item((g_game.cls+1)%4,0,2,g_game.level); /* restriction demo */
 shop_stock[4]=make_item(g_game.cls,1,2,g_game.level+4);
 shop_stock[5]=make_item(g_game.cls,4,1,g_game.level);}
static int shop_price(int i){int pr=260+shop_stock[i].quality*420;
 if(g_game.town_id==2)pr=pr*9/10; /* 建业商贸:购物-10% */
 return pr;}
static int sell_price(const Item*it){int pr=40+item_power(it)*2+it->enh*60;
 if(g_game.town_id==2)pr=pr*5/4; /* 建业商贸:出售+25% */
 return pr;}

static void panel_header(const char *title){
 fb_rect_a(fbB,BW,BH,4,28,BW-8,BH-32,C_PANEL,238);
 fb_frame(fbB,BW,BH,4,28,BW-8,BH-32,RGB(150,112,52));
 text_shadow(fbB,BW,BH,12,34,title,C_GOLD);
 /* visible back button */
 fb_rect(fbB,BW,BH,258,32,52,20,RGB(92,64,38));
 fb_frame(fbB,BW,BH,258,32,52,20,C_GOLD);
 text_center(fbB,BW,BH,284,36,"B 返回",C_GOLD);}

static void stat_lines(int x,int y,const Item*it,const Item*cur){
 char buf[64];
 struct{const char*n;int v,cv;} rows[5]={
  {"攻击",it->atk,cur?cur->atk:0},{"防御",it->def,cur?cur->def:0},
  {"生命",it->hp,cur?cur->hp:0},{"法力",it->mp,cur?cur->mp:0},
  {"暴击",it->crit,cur?cur->crit:0}};
 for(int i=0;i<5;i++){int yy=y+i*16;
  snprintf(buf,sizeof(buf),"%s %d",rows[i].n,rows[i].v);
  text_shadow(fbB,BW,BH,x,yy,buf,C_WHITE);
  if(cur){int d=rows[i].v-rows[i].cv;
   snprintf(buf,sizeof(buf),"%s%d",d>=0?"+":"",d);
   text_shadow(fbB,BW,BH,x+74,yy,buf,d>0?C_GREEN:(d<0?C_RED:C_GRAY));}}}

static void draw_equip_panel(void){Game*g=&g_game;char buf[80];
 {char hd[64];snprintf(hd,sizeof(hd),"%s装备 · A 强化选中件",CLS_NAMES[g->cls]);panel_header(hd);}
 for(int i=0;i<SLOT_N;i++){int y=56+i*20;Item*it=&g->equip[i];
  if(i==g->sel){fb_rect_a(fbB,BW,BH,8,y-2,150,19,C_PANEL2,220);
   fb_frame(fbB,BW,BH,8,y-2,150,19,C_GOLD);}
  draw_icon(1,12,y,17,it);
  snprintf(buf,sizeof(buf),"%s %s",SLOT_NAMES[i],it->name);
  text_shadow(fbB,BW,BH,36,y+2,buf,QUAL_COL[it->quality]);}
 Item*it=&g->equip[clampi(g->sel,0,SLOT_N-1)];
 fb_panel(fbB,BW,BH,166,58,146,150);
 draw_icon(1,176,66,40,it);
 text_shadow(fbB,BW,BH,222,66,it->name,QUAL_COL[it->quality]);
 snprintf(buf,sizeof(buf),"%s · %s",QUAL_NAMES[it->quality],SLOT_NAMES[it->slot]);
 text_shadow(fbB,BW,BH,222,82,buf,C_GRAY);
 snprintf(buf,sizeof(buf),"+%d 战力%d",it->enh,item_power(it));
 text_shadow(fbB,BW,BH,222,98,buf,C_GOLD);
 stat_lines(178,120,it,NULL);
 snprintf(buf,sizeof(buf),"攻击 %d 防御 %d 暴击 %d%%",patk(),pdef(),pcrit());
 text_shadow(fbB,BW,BH,12,212,buf,C_TEAL);
 snprintf(buf,sizeof(buf),"史诗套装 %d/8 (4件攻+10%% 6件防+8) · %s",
  set_bonus_count(),player_title());
 text_shadow(fbB,BW,BH,12,226,buf,set_bonus_count()>=4?C_GOLD:C_GRAY);}

static void draw_bag_panel(void){Game*g=&g_game;char buf[80];
 panel_header("背包 · A装备 X分解 Y排序");
 if(g->bag_n==0){text_center(fbB,BW,BH,160,110,"背包空空,去野外打装备吧",C_GRAY);return;}
 int start=clampi(g->sel-3,0,g->bag_n>7?g->bag_n-7:0);
 for(int r=0;r<7&&start+r<g->bag_n;r++){int i=start+r,y=58+r*22;Item*it=&g->bag[i];
  if(i==g->sel){fb_rect_a(fbB,BW,BH,8,y-2,150,21,C_PANEL2,220);
   fb_frame(fbB,BW,BH,8,y-2,150,21,C_GOLD);}
  draw_icon(1,12,y,18,it);
  text_shadow(fbB,BW,BH,36,y+2,it->name,QUAL_COL[it->quality]);}
 Item*it=&g->bag[clampi(g->sel,0,g->bag_n-1)];
 Item*cur=&g->equip[it->slot];
 fb_panel(fbB,BW,BH,166,58,146,162);
 draw_icon(1,176,66,36,it);
 text_shadow(fbB,BW,BH,218,66,it->name,QUAL_COL[it->quality]);
 snprintf(buf,sizeof(buf),"%s Lv.%d %s",SLOT_NAMES[it->slot],it->req_lv,
  it->cls>=0?CLS_NAMES[it->cls]:"通用");
 text_shadow(fbB,BW,BH,218,82,buf,C_GRAY);
 char rs[48];int ok=can_equip(it,rs,sizeof(rs));
 text_shadow(fbB,BW,BH,176,104,rs,ok?C_GREEN:C_RED);
 stat_lines(178,122,it,cur);
 snprintf(buf,sizeof(buf),"战力 %d (当前 %d)",item_power(it),item_power(cur));
 text_shadow(fbB,BW,BH,176,204,buf,C_GOLD);}

static void wrap_text(int x,int y,int maxw,const char *s,Pix col){
 /* UTF-8 aware wrap at ~maxw px, 15px line height */
 char line[96];int li=0,lw=0,yy=y;
 const unsigned char *p=(const unsigned char*)s;
 while(*p){int len=(*p<0x80)?1:((*p&0xE0)==0xC0?2:3);
  int cw=len==1?7:13;
  if(lw+cw>maxw){line[li]=0;text_shadow(fbB,BW,BH,x,yy,line,col);
   yy+=15;li=0;lw=0;}
  for(int k=0;k<len&&li<90;k++)line[li++]=p[k];
  lw+=cw;p+=len;}
 if(li){line[li]=0;text_shadow(fbB,BW,BH,x,yy,line,col);}}
static void draw_skill_panel(void){Game*g=&g_game;char buf[96];
 {char hd[64];snprintf(hd,sizeof(hd),"%s技能(12式) · A 学习/升级",CLS_NAMES[g->cls]);
  panel_header(hd);}
 snprintf(buf,sizeof(buf),"技能点 %d",g->skill_points);
 text_shadow(fbB,BW,BH,196,34,buf,C_TEAL);
 for(int i=0;i<SKILL_N;i++){int x=8+(i%2)*97,y=56+(i/2)*25;
  if(i==g->sel){fb_rect_a(fbB,BW,BH,x-3,y-2,95,24,C_PANEL2,230);
   fb_frame(fbB,BW,BH,x-3,y-2,95,24,C_GOLD);}
  draw_skill_icon(1,x,y,21,i,g->skill_lv[i]>0);
  text_shadow(fbB,BW,BH,x+24,y,skill_def(i)->name,
   g->skill_lv[i]>0?C_WHITE:C_GRAY);
  snprintf(buf,sizeof(buf),"Lv.%d",g->skill_lv[i]);
  text_shadow(fbB,BW,BH,x+24,y+12,buf,C_GOLD);}
 int i=clampi(g->sel,0,SKILL_N-1);const SkillDef*s=skill_def(i);
 fb_panel(fbB,BW,BH,202,58,110,136);
 draw_skill_icon(1,210,64,34,i,g->skill_lv[i]>0);
 text_shadow(fbB,BW,BH,248,64,s->name,C_WHITE);
 snprintf(buf,sizeof(buf),"%s系 Lv.%d",s->branch==0?"基础":(s->branch==1?"绝技":"心法"),g->skill_lv[i]);
 text_shadow(fbB,BW,BH,248,80,buf,C_GRAY);
 wrap_text(210,102,94,s->desc,C_WHITE);
 snprintf(buf,sizeof(buf),"法力 %d",s->mp);
 text_shadow(fbB,BW,BH,210,140,buf,C_TEAL);
 if(s->adv)snprintf(buf,sizeof(buf),"高级:需Lv.%d+秘籍(有%d)",s->req_lv,g->manual[i]);
 else snprintf(buf,sizeof(buf),"基础:需Lv.%d+技能点1",s->req_lv);
 wrap_text(210,156,94,buf,s->adv?C_PURPLE:C_GREEN);
 text_shadow(fbB,BW,BH,210,186,g->skill_lv[i]>0?"战斗中可用":"尚未学习",C_GOLD);
 text_shadow(fbB,BW,BH,12,208,"秘籍:Boss低概率掉落,高级技能需研习",C_GRAY);
 text_shadow(fbB,BW,BH,12,222,"战斗:攻击/技能/道具/防御/逃跑",C_TEAL);}

static void draw_shop_panel(void){Game*g=&g_game;char buf[96];
 /* stock is class-bound: regenerate when class/level changed
  * (a stale cache used to sell the previous class's weapons) */
 if(!shop_ready||shop_cls!=g->cls||shop_lv!=g->level)shop_gen();
 panel_header(g->shop_tab==0?"商店 · 购买(←→切换出售)":"商店 · 出售(←→切换购买)");
 snprintf(buf,sizeof(buf),"金币 %d",g->gold);
 text_shadow(fbB,BW,BH,190,34,buf,C_GOLD);
 if(g->shop_tab==0){
  static const char *goods[4]={"生命药水","法力药水","强化石","铁矿"};
  static const int prices[4]={50,40,120,60};
  for(int i=0;i<10;i++){int y=56+i*17;
   if(i==g->sel){fb_rect_a(fbB,BW,BH,8,y-2,220,16,C_PANEL2,220);
    fb_frame(fbB,BW,BH,8,y-2,220,16,C_GOLD);}
   if(i<4){static const int goods_icon[4]=
     {ICON_V4_HP_POT,ICON_V4_MP_POT,6,3};
    draw_cmd_icon(1,14,y-1,15,goods_icon[i],i==g->sel);
    snprintf(buf,sizeof(buf),"%s",goods[i]);
    text_shadow(fbB,BW,BH,36,y,buf,C_WHITE);
    snprintf(buf,sizeof(buf),"%d 金",prices[i]);
    text_shadow(fbB,BW,BH,180,y,buf,C_GOLD);}
   else{Item*it=&shop_stock[i-4];draw_icon(1,14,y-1,15,it);
    char rs[40];int ok=can_equip(it,rs,sizeof(rs));
    text_shadow(fbB,BW,BH,34,y,it->name,QUAL_COL[it->quality]);
    if(!ok)text_shadow(fbB,BW,BH,120,y,rs,C_RED);
    else{int d=item_power(it)-item_power(&g->equip[it->slot]);
     snprintf(buf,sizeof(buf),"战力%s%d",d>=0?"+":"",d);
     text_shadow(fbB,BW,BH,168,y,buf,d>0?C_GREEN:(d<0?C_RED:C_GRAY));}
    snprintf(buf,sizeof(buf),"%d 金",shop_price(i-4));
    text_shadow(fbB,BW,BH,260,y,buf,C_GOLD);}}
 }else{
  if(g->bag_n==0)text_center(fbB,BW,BH,160,110,"没有可出售的装备",C_GRAY);
  int start=clampi(g->sel-4,0,g->bag_n>9?g->bag_n-9:0);
  for(int r=0;r<9&&start+r<g->bag_n;r++){int i=start+r,y=56+r*18;Item*it=&g->bag[i];
   if(i==g->sel){fb_rect_a(fbB,BW,BH,8,y-2,250,17,C_PANEL2,220);
    fb_frame(fbB,BW,BH,8,y-2,250,17,C_GOLD);}
   draw_icon(1,14,y,15,it);
   text_shadow(fbB,BW,BH,34,y,it->name,QUAL_COL[it->quality]);
   snprintf(buf,sizeof(buf),"%d 金",sell_price(it));
   text_shadow(fbB,BW,BH,250,y,buf,C_GOLD);}}
 text_shadow(fbB,BW,BH,12,224,"A 确认交易 · B 返回对话",C_TEAL);}

static void craft_cost(int tier,int slot,int need[5]){
 for(int i=0;i<5;i++)need[i]=0;
 need[0]=2+tier*2;need[1]=1+tier;need[2]=tier;
 if(tier>=2)need[3]=tier-1;
 if(slot==0)need[0]+=2;}
static void draw_craft_panel(void){Game*g=&g_game;char buf[96];
 panel_header("打造 · ←→部位 ↑↓品质 A 打造");
 int slot=g->craft_slot,tier=g->craft_tier; /* tier=quality 1..3 */
 u32 keep_rng=g->rng; /* preview must not churn the game RNG */
 Item preview=make_item(g->cls,slot,tier,99);g->rng=keep_rng;
 fb_panel(fbB,BW,BH,16,64,150,110);
 draw_icon(1,66,76,52,&preview);
 text_center(fbB,BW,BH,91,136,preview.name,QUAL_COL[tier]);
 snprintf(buf,sizeof(buf),"%s · %s · Lv.%d",SLOT_NAMES[slot],QUAL_NAMES[tier],preview.req_lv);
 text_center(fbB,BW,BH,91,154,buf,C_GRAY);
 int need[5];craft_cost(tier,slot,need);
 text_shadow(fbB,BW,BH,182,64,"所需材料",C_GOLD);
 int ok=1;
 for(int i=0;i<5;i++)if(need[i]>0){int y=84+i*18;
  snprintf(buf,sizeof(buf),"%s %d/%d",MAT_NAMES[i],g->mats[i],need[i]);
  int has=g->mats[i]>=need[i];if(!has)ok=0;
  text_shadow(fbB,BW,BH,182,y,buf,has?C_GREEN:C_RED);}
 int gold_cost=150+tier*250;if(g->town_id==1)gold_cost=gold_cost*3/4;
 snprintf(buf,sizeof(buf),"金币 %d/%d%s",g->gold,gold_cost,g->town_id==1?"(成都-25%)":"");
 text_shadow(fbB,BW,BH,182,178,buf,g->gold>=gold_cost?C_GREEN:C_RED);
 if(g->gold<gold_cost)ok=0;
 text_center(fbB,BW,BH,160,206,ok?"材料齐全,按 A 打造":"材料不足,去原野采集/打怪",ok?C_TEAL:C_RED);
 snprintf(buf,sizeof(buf),"材料:铁矿%d 灵木%d 兽皮%d 玉石%d 强化石%d",
  g->mats[0],g->mats[1],g->mats[2],g->mats[3],g->mats[4]);
 text_center(fbB,BW,BH,160,224,buf,C_GRAY);}

static int enh_rate(int enh){return enh<4?100:(enh<7?85:(enh<10?60:(enh<13?45:35)));}
static int enh_cost(int enh){int c=100+enh*70;
 if(g_game.town_id==0)c=c*4/5; /* 洛阳强化之都:-20% */
 return c;}
static void draw_enhance_panel(void){Game*g=&g_game;char buf[96];
 panel_header("强化 · A 强化(失败降1级,3连败保底)");
 static int fail_streak=0;(void)fail_streak;
 for(int i=0;i<SLOT_N;i++){int y=56+i*20;Item*it=&g->equip[i];
  if(i==g->sel){fb_rect_a(fbB,BW,BH,8,y-2,150,19,C_PANEL2,220);
   fb_frame(fbB,BW,BH,8,y-2,150,21,C_GOLD);}
  draw_icon(1,12,y,18,it);
  snprintf(buf,sizeof(buf),"%s +%d",it->name,it->enh);
  text_shadow(fbB,BW,BH,36,y+2,buf,QUAL_COL[it->quality]);}
 Item*it=&g->equip[clampi(g->sel,0,SLOT_N-1)];
 fb_panel(fbB,BW,BH,166,58,146,158);
 /* glow preview tiers */
 int gx=239,gy=104;
 if(it->enh>=15){for(int i=0;i<12;i++){float a=i*0.52f;
   fb_line(fbB,BW,BH,gx,gy,gx+(int)(cosf(a)*44),gy+(int)(sinf(a)*34),C_GOLD,2);}}
 else if(it->enh>=10)fb_circle_a(fbB,BW,BH,gx,gy,38,C_PURPLE,90);
 else if(it->enh>=5)fb_circle_a(fbB,BW,BH,gx,gy,34,C_BLUE,90);
 draw_icon(1,gx-24,gy-24,48,it);
 text_center(fbB,BW,BH,gx,gy+30,it->name,QUAL_COL[it->quality]);
 snprintf(buf,sizeof(buf),"+%d→+%d 成功%d%%",it->enh,
  it->enh<15?it->enh+1:15,it->enh>=15?0:enh_rate(it->enh));
 text_center(fbB,BW,BH,gx,gy+48,buf,C_GOLD);
 snprintf(buf,sizeof(buf),"%d金+强化石(有%d)",enh_cost(it->enh),g->mats[4]);
 text_center(fbB,BW,BH,gx,gy+66,buf,C_WHITE);
 text_center(fbB,BW,BH,gx,gy+84,
  it->enh>=15?"金光翅膀已觉醒":(it->enh>=10?"紫光残影":(it->enh>=5?"蓝光环绕":"+5蓝光 +10紫光 +15金翅")),C_TEAL);
 snprintf(buf,sizeof(buf),"金币 %d",g->gold);
 text_shadow(fbB,BW,BH,12,224,buf,C_GOLD);}

static void draw_quest_panel(void){Game*g=&g_game;char buf[110];
 panel_header("任务 · A 领取日常奖励 START 存档");
 fb_panel(fbB,BW,BH,12,58,296,52);
 text_shadow(fbB,BW,BH,22,64,quest_title(),C_GOLD);
 text_shadow(fbB,BW,BH,22,82,quest_desc(),C_WHITE);
 text_shadow(fbB,BW,BH,22,98,"奖励:金币/经验/技能点,三城六副本推进",C_GRAY);
 struct{const char*n;int v,need;} d[4]={
  {"日常·击败敌人",g->daily_kill,10},{"日常·通关副本",g->daily_dungeon,1},
  {"日常·采集材料",g->daily_gather,3},{"日常·打造装备",g->daily_craft,1}};
 for(int i=0;i<4;i++){int y=116+i*19;int done=d[i].v>=d[i].need;
  snprintf(buf,sizeof(buf),"%s %d/%d %s",d[i].n,
   d[i].v>d[i].need?d[i].need:d[i].v,d[i].need,done?"完成":"");
  text_shadow(fbB,BW,BH,22,y,buf,done?C_GREEN:C_WHITE);}
 snprintf(buf,sizeof(buf),g->daily_claimed?"今日日常奖励已领取":"完成任意日常后按 A 领取:金币300+强化石2");
 text_shadow(fbB,BW,BH,22,194,buf,C_TEAL);
 snprintf(buf,sizeof(buf),"元神:%s  秘籍保底 %d/10  元神保底 %d/50",
  g->pet_id>=0?pet_name(g->pet_id):"未获得(低概率掉落)",g->manual_pity,g->pet_pity);
 text_shadow(fbB,BW,BH,22,208,buf,C_PURPLE);
 {int clears=0;for(int i=0;i<DUNGEON_N;i++)clears+=g->dungeon_clears[i];
  snprintf(buf,sizeof(buf),"称号:%s 击杀%d 打造%d 副本通关%d Boss%d",
   player_title(),g->kills_total,g->crafts_total,clears,g->boss_kills);
  text_shadow(fbB,BW,BH,22,222,buf,C_GOLD);}}

static void draw_map_tab(void){Game*g=&g_game;char buf[110];
 fb_rect_a(fbB,BW,BH,4,28,BW-8,BH-32,C_PANEL,232);
 fb_frame(fbB,BW,BH,4,28,BW-8,BH-32,RGB(150,112,52));
 const char *where=loc_name();
 snprintf(buf,sizeof(buf),"%s · %s Lv.%d",where,CLS_NAMES[g->cls],g->level);
 text_shadow(fbB,BW,BH,12,36,buf,C_GOLD);
 /* route map: painted scene thumbnails, town - field - dungeon */
 {Pix*bgs[3]={g_assets.bg_town,g_assets.bg_field,g_assets.bg_dungeon};
  int bws[3]={g_assets.w_town,g_assets.w_field,g_assets.w_dungeon};
  for(int i=0;i<3;i++){int x=14+i*102;
   if(!bgs[i]||bws[i]<92){fb_rect(fbB,BW,BH,x,52,92,44,C_PANEL2);}
   else for(int j=0;j<44;j++)for(int k=0;k<92;k++){
    int sx=(bws[i]>400?(bws[i]-400)/2:0)+k*(bws[i]>400?400:bws[i])/92;
    int sy=j*240/44;if(sx>=bws[i])sx=bws[i]-1;
    fbB[(52+j)*BW+x+k]=bgs[i][sy*bws[i]+sx];}
   fb_frame(fbB,BW,BH,x,52,92,44,(int)g->scene==i+1?C_GOLD:RGB(150,112,52));}}
 fb_line(fbB,BW,BH,40,116,280,116,C_PANEL2,4);
 const char *nodes[3]={TOWNS[g->town_id].name,FIELDS[g->field_id].name,DUNGEONS[g->dungeon_id].name};
 for(int i=0;i<3;i++){int x=40+i*120;
  int here=(int)g->scene==i+1;
  fb_circle_a(fbB,BW,BH,x,116,here?10:7,here?C_GOLD:C_TEAL,255);
  fb_circle_a(fbB,BW,BH,x,116,4,C_DARK,255);
  text_center(fbB,BW,BH,x,130,nodes[i],here?C_GOLD:C_WHITE);}
 int ww=g->scene==SCENE_TOWN?g_assets.w_town:(g->scene==SCENE_FIELD?g_assets.w_field:g_assets.w_dungeon);
 int mx=40+((int)g->scene-1)*120-40+(ww>0?(int)(g->px*80/ww):0);
 fb_circle_a(fbB,BW,BH,clampi(mx,16,304),104,4,C_RED,255);
 fb_panel(fbB,BW,BH,12,146,296,24);
 text_shadow(fbB,BW,BH,22,151,quest_title(),C_GOLD);
 text_shadow(fbB,BW,BH,150,151,quest_desc(),C_WHITE);
 if(g_assets.portrait_ok[g->cls])blit_icon(fbB,BW,BH,18,174,32,&g_assets.portrait[g->cls]);
 fb_frame(fbB,BW,BH,18,174,32,32,C_GOLD);
 snprintf(buf,sizeof(buf),"攻击%d 防御%d 暴击%d%%",patk(),pdef(),pcrit());
 text_shadow(fbB,BW,BH,58,176,buf,C_TEAL);
 snprintf(buf,sizeof(buf),"金币%d 技能点%d 元神%s",g->gold,
  g->skill_points,g->pet_id>=0?"助战中":"未获得");
 text_shadow(fbB,BW,BH,58,192,buf,C_WHITE);
 text_center(fbB,BW,BH,186,214,"SELECT 世界地图旅行 · A互动",C_GOLD);
 text_center(fbB,BW,BH,186,228,"START面板 L/R切页签",C_GRAY);}

void hud_draw_bottom(const Input *in){Game*g=&g_game;(void)in;
 if(g->battle){battle_draw_bottom();return;}
 render_draw_bottom_bg(g_assets.bg_bottom,320,240);
 if(g->scene==SCENE_TITLE){
  if(g->title_mode){int sel=clampi(g->title_sel,0,3);char buf[110];
   fb_panel(fbB,BW,BH,16,24,288,196);
   draw_weapon_icon(1,28,36,52,sel,1);
   snprintf(buf,sizeof(buf),"%s · 武器%s",CLS_NAMES[sel],cls_weapon_name(sel));
   text_shadow(fbB,BW,BH,92,40,buf,C_GOLD);
   text_shadow(fbB,BW,BH,92,58,cls_role_desc(sel),C_WHITE);
   snprintf(buf,sizeof(buf),"普攻:%s(回法力)",cls_attack_verb(sel));
   text_shadow(fbB,BW,BH,92,76,buf,C_TEAL);
   text_shadow(fbB,BW,BH,28,100,"12式技能:",C_GOLD);
   for(int i=0;i<SKILL_N;i++){
    int x=28+(i%2)*142,y=118+(i/2)*16;
    snprintf(buf,sizeof(buf),"%s%s",skill_def_cls(sel,i)->name,
     skill_def_cls(sel,i)->adv?"(秘籍)":"");
    text_shadow(fbB,BW,BH,x,y,buf,
     skill_def_cls(sel,i)->adv?C_PURPLE:C_WHITE);}
   return;}
  fb_panel(fbB,BW,BH,16,30,288,120);
  text_center(fbB,BW,BH,160,48,"三城 · 六野外 · 六副本",C_GOLD);
  text_center(fbB,BW,BH,160,72,"四职业:剑客长剑 豪杰斧 阴阳师羽扇 仙术士法杖",C_WHITE);
  {char buf[96];int sc=0,sl=0;
   if(g->save_exists&&save_peek(&sc,&sl))
    snprintf(buf,sizeof(buf),"A 继续(%s Lv.%d) · X 新游戏选职业",CLS_NAMES[sc],sl);
   else snprintf(buf,sizeof(buf),"按 A 选择职业开始新游戏");
   text_center(fbB,BW,BH,160,96,buf,C_TEAL);}
  text_center(fbB,BW,BH,160,120,"秘籍与元神:Boss 低概率掉落",C_PURPLE);
  fb_panel(fbB,BW,BH,16,168,288,52);
  text_center(fbB,BW,BH,160,180,"主城点击菜单前往各处,不用走路",C_WHITE);
  text_center(fbB,BW,BH,160,200,"战斗中下屏下达回合指令",C_WHITE);
  return;}
 /* tabs */
 for(int i=0;i<5;i++){int x=i*64;
  int active=(g->tab==i);
  fb_rect_a(fbB,BW,BH,x,0,64,28,active?C_PANEL2:C_DARK,active?245:205);
  fb_frame(fbB,BW,BH,x,0,64,28,active?C_GOLD:C_PANEL2);
  text_center(fbB,BW,BH,x+32,8,TAB_NAMES[i],active?C_GOLD:C_WHITE);}
 if(g->scene==SCENE_TOWN&&g->panel==0&&g->dlg_npc<0){hub_draw_bottom();return;}
 switch(g->panel){
 case 8:{char buf[96];panel_header("世界地图 · ↑↓选择 A旅行 B返回");
  const LocDef *lists[3]={TOWNS,FIELDS,DUNGEONS};
  const char *kinds[3]={"城镇","野外","副本"};int counts[3]={TOWN_N,FIELD_N,DUNGEON_N};
  int idx=0;for(int k=0;k<3;k++)for(int i=0;i<counts[k];i++,idx++){
   int col=k,row=i;int x=10+col*102,y=62+row*24;
   if(idx==g->sel){fb_rect_a(fbB,BW,BH,x-2,y-2,98,21,C_PANEL2,240);
    fb_frame(fbB,BW,BH,x-2,y-2,98,21,C_GOLD);}
   snprintf(buf,sizeof(buf),"%s Lv.%d",lists[k][i].name,lists[k][i].req_lv);
   text_shadow(fbB,BW,BH,x,y,buf,g->level>=lists[k][i].req_lv?(idx==g->sel?C_GOLD:C_WHITE):C_GRAY);
   if(k==2&&g->dungeon_clears[i]>0){snprintf(buf,sizeof(buf),"通关x%d",g->dungeon_clears[i]);
    text_shadow(fbB,BW,BH,x,y+11,buf,C_TEAL);}}
  for(int k=0;k<3;k++)text_center(fbB,BW,BH,58+k*102,44,kinds[k],C_TEAL);
  {int id=g->sel;const LocDef *sel_def=id<3?&TOWNS[id]:
    (id<9?&FIELDS[id-3]:&DUNGEONS[id-9]);
   snprintf(buf,sizeof(buf),"%s · %s%s",sel_def->name,sel_def->desc,
    g->level<sel_def->req_lv?" (等级不足)":"");
   text_center(fbB,BW,BH,160,202,buf,
    g->level<sel_def->req_lv?C_RED:C_TEAL);}
  snprintf(buf,sizeof(buf),"副职 采药Lv.%d 采矿Lv.%d 打造Lv.%d",
   g->sub_lv[0]+1,g->sub_lv[1]+1,g->sub_lv[2]+1);
  text_center(fbB,BW,BH,160,218,buf,C_PURPLE);
  break;}
 case 1:draw_equip_panel();break;
 case 2:draw_skill_panel();break;
 case 3:draw_bag_panel();break;
 case 4:draw_shop_panel();break;
 case 5:draw_craft_panel();break;
 case 6:draw_enhance_panel();break;
 case 7:draw_quest_panel();break;
 default:draw_map_tab();break;}
}

/* ---------------- panel input ---------------- */
static int enh_fail_streak=0;
static void close_panel(void){Game*g=&g_game;
 if(g->panel_from_npc&&g->dlg_npc>=0){g->panel=0;g->dlg_menu=1;}
 else{g->panel=0;g->tab=0;}
 g->panel_from_npc=0;}

static void learn_skill(int i){Game*g=&g_game;const SkillDef*s=skill_def(i);
 if(g->skill_lv[i]>=5){toast("《%s》已满级",s->name);return;}
 if(g->level<s->req_lv){toast("需要 Lv.%d 才能学习《%s》",s->req_lv,s->name);return;}
 if(s->adv){
  if(g->manual[i]<=0){toast("需要《%s秘籍》,副本Boss低概率掉落",s->name);return;}
  g->manual[i]--;
 }else{
  if(g->skill_points<=0){toast("技能点不足,升级获得");return;}
  g->skill_points--;}
 g->skill_lv[i]++;
 toast("《%s》提升到 Lv.%d",s->name,g->skill_lv[i]);
 save_game();}

int panels_update(const Input *in){Game*g=&g_game;
 u32 down=in->down;
 /* touch tabs + back button */
 if(down&KEY_TOUCH){
  int tx=in->touch_x,ty=in->touch_y;
  if(ty<28&&g->panel<4){int t=clampi(tx/64,0,4);
   g->tab=t;g->sel=0;g->panel=(t==0?0:(t==4?7:t));return 1;}
  if(g->panel&&tx>=258&&ty>=32&&ty<52){close_panel();return 1;}
  /* tap a list row to select, tap it again to confirm (A) */
  if(g->panel>=1&&g->panel<=7&&ty>=54){
   int tap=-1;
   if(g->panel==1||g->panel==6){int r=(ty-54)/20;if(r>=0&&r<SLOT_N)tap=r;}
   else if(g->panel==2){int c=tx<102?0:1,r=(ty-54)/25;
    if(r>=0&&r<6&&tx<200)tap=r*2+c;}
   else if(g->panel==3){int start=clampi(g->sel-3,0,g->bag_n>7?g->bag_n-7:0);
    int r=(ty-56)/22;if(r>=0&&start+r<g->bag_n)tap=start+r;}
   else if(g->panel==4&&g->shop_tab==0){int r=(ty-54)/17;if(r>=0&&r<10)tap=r;}
   else if(g->panel==4){int start=clampi(g->sel-4,0,g->bag_n>9?g->bag_n-9:0);
    int r=(ty-54)/18;if(r>=0&&start+r<g->bag_n)tap=start+r;}
   else if(g->panel==7)tap=0;
   if(tap>=0){
    if(tap!=g->sel){g->sel=tap;sfx_play(SFX_UI);return 1;}
    down|=KEY_A;}}}
 if(g->panel==0){
  if(down&KEY_SELECT){g->panel=8;g->sel=0;return 1;}
  if(down&KEY_START){g->tab=1;g->panel=1;g->sel=0;return 1;}
  return 0;}
 if(g->panel==8){
  if(down&KEY_B){g->panel=0;return 1;}
  /* visual columns: 城镇(0-2) 野外(3-8) 副本(9-14) */
  static const int col0[3]={0,3,9},col_n[3]={3,6,6};
  int col=g->sel<3?0:(g->sel<9?1:2),row=g->sel-col0[col];
  if(down&KEY_TOUCH){int tx=in->touch_x,ty=in->touch_y;
   int c=(tx-8)/102,r=(ty-60)/24;
   if(c>=0&&c<3&&r>=0&&r<col_n[c]){
    int id=col0[c]+r;
    if(id==g->sel){g->panel=0;
     if(id<3)travel_to(0,id);else if(id<9)travel_to(1,id-3);
     else travel_to(2,id-9);}
    else g->sel=id;}
   return 1;}
  if(down&KEY_UP)row=(row+col_n[col]-1)%col_n[col];
  if(down&KEY_DOWN)row=(row+1)%col_n[col];
  if(down&KEY_LEFT){col=(col+2)%3;if(row>=col_n[col])row=col_n[col]-1;}
  if(down&KEY_RIGHT){col=(col+1)%3;if(row>=col_n[col])row=col_n[col]-1;}
  g->sel=col0[col]+row;
  if(down&KEY_A){int id=g->sel;g->panel=0;
   if(id<3)travel_to(0,id);else if(id<9)travel_to(1,id-3);else travel_to(2,id-9);}
  return 1;}
 /* panel open: world pauses */
 if(down&KEY_B){close_panel();return 1;}
 /* tab switching for tab panels */
 if(g->panel<=3||g->panel==7){
  if(down&KEY_L||down&KEY_R){
   int t=g->tab+(down&KEY_R?1:-1);t=(t+5)%5;
   g->tab=t;g->sel=0;g->panel=(t==0?0:(t==4?7:t));return 1;}}
 int maxsel=0;
 switch(g->panel){
 case 1:maxsel=SLOT_N;break;
 case 2:maxsel=SKILL_N;break;
 case 3:maxsel=g->bag_n;break;
 case 4:maxsel=g->shop_tab==0?10:g->bag_n;break;
 case 6:maxsel=SLOT_N;break;
 default:maxsel=1;break;}
 if(g->panel==2){
  if(down&KEY_LEFT&&g->sel>0)g->sel--;
  if(down&KEY_RIGHT&&g->sel<SKILL_N-1)g->sel++;
  if(down&KEY_UP&&g->sel>=2)g->sel-=2;
  if(down&KEY_DOWN&&g->sel<SKILL_N-2)g->sel+=2;
 }else if(g->panel==5){
  if(down&KEY_LEFT)g->craft_slot=(g->craft_slot+SLOT_N-1)%SLOT_N;
  if(down&KEY_RIGHT)g->craft_slot=(g->craft_slot+1)%SLOT_N;
  if(down&KEY_UP)g->craft_tier=clampi(g->craft_tier+1,1,3);
  if(down&KEY_DOWN)g->craft_tier=clampi(g->craft_tier-1,1,3);
 }else if(g->panel==4){
  if(down&KEY_LEFT||down&KEY_RIGHT){g->shop_tab^=1;g->sel=0;}
  if(down&KEY_UP&&g->sel>0)g->sel--;
  if(down&KEY_DOWN&&g->sel<maxsel-1)g->sel++;
 }else{
  if(down&KEY_UP&&g->sel>0)g->sel--;
  if(down&KEY_DOWN&&g->sel<maxsel-1)g->sel++;}
 if(maxsel>0)g->sel=clampi(g->sel,0,maxsel-1);
 if(g->panel==3&&(down&KEY_X)&&g->bag_n>0){
  /* 分解回收: closes the material loop for spare gear */
  Item *it=&g->bag[clampi(g->sel,0,g->bag_n-1)];
  int stones=it->quality/2+it->enh/3;
  int mat=it->slot==0?0:(it->slot<=3?2:1);
  int mat_n=1+it->quality;
  char nm[32];snprintf(nm,sizeof(nm),"%s",it->name);
  g->mats[4]+=stones;g->mats[mat]+=mat_n;
  g->bag[g->sel]=g->bag[--g->bag_n];
  if(g->sel>=g->bag_n&&g->sel>0)g->sel--;
  toast("分解%s:%s+%d 强化石+%d",nm,MAT_NAMES[mat],mat_n,stones);
  sfx_play(SFX_ENHANCE);save_game();return 1;}
 if(g->panel==3&&(down&KEY_Y)&&g->bag_n>1){
  for(int i=0;i<g->bag_n;i++)for(int j=i+1;j<g->bag_n;j++)
   if(item_power(&g->bag[j])>item_power(&g->bag[i])){
    Item t=g->bag[i];g->bag[i]=g->bag[j];g->bag[j]=t;}
  g->sel=0;toast("背包已按战力排序");sfx_play(SFX_UI);return 1;}
 if(!(down&KEY_A)&&!(down&KEY_START))return 1;
 /* A / START actions */
 switch(g->panel){
 case 1: /* equip -> enhance selected */
  if(down&KEY_A){g->panel=6;toast("强化:%s",g->equip[g->sel].name);}
  break;
 case 2:
  if(down&KEY_A)learn_skill(g->sel);
  break;
 case 3: /* bag -> equip with shared check */
  if((down&KEY_A)&&g->bag_n>0){Item*it=&g->bag[g->sel];
   char rs[48];
   if(!can_equip(it,rs,sizeof(rs))){toast("%s",rs);}
   else{Item old=g->equip[it->slot];g->equip[it->slot]=*it;
    if(old.slot>=0)g->bag[g->sel]=old;
    else{g->bag[g->sel]=g->bag[--g->bag_n];}
    toast("已装备 %s",g->equip[it->slot].name);sfx_play(SFX_UI);save_game();}}
  break;
 case 4: /* shop */
  if(down&KEY_A){
   if(g->shop_tab==0){
    static const int prices[4]={50,40,120,60};
    if(g->sel<4){if(g->gold<prices[g->sel])toast("金币不足");
     else{g->gold-=prices[g->sel];
      if(g->sel==0)g->hp_pot++;else if(g->sel==1)g->mp_pot++;
      else if(g->sel==2)g->mats[4]++;else g->mats[0]++;
      toast("购买成功");}}
    else{Item*it=&shop_stock[g->sel-4];char rs[48];
     if(!can_equip(it,rs,sizeof(rs)))toast("%s,无法购买穿戴",rs);
     else if(g->gold<shop_price(g->sel-4))toast("金币不足");
     else if(g->bag_n>=BAG_N)toast("背包已满");
     else{g->gold-=shop_price(g->sel-4);g->bag[g->bag_n++]=*it;
      toast("购入 %s,去背包装备",it->name);shop_ready=0;}}}
   else if(g->bag_n>0){Item*it=&g->bag[g->sel];
    g->gold+=sell_price(it);toast("出售 %s",it->name);
    g->bag[g->sel]=g->bag[--g->bag_n];
    if(g->sel>=g->bag_n&&g->sel>0)g->sel--;}
   save_game();}
  break;
 case 5: /* craft */
  if(down&KEY_A){int need[5];craft_cost(g->craft_tier,g->craft_slot,need);
   int gold_cost=150+g->craft_tier*250;if(g->town_id==1)gold_cost=gold_cost*3/4;
   int ok=g->gold>=gold_cost;
   for(int i=0;i<5;i++)if(g->mats[i]<need[i])ok=0;
   if(!ok)toast("材料或金币不足");
   else if(g->bag_n>=BAG_N)toast("背包已满");
   else{g->gold-=gold_cost;
    for(int i=0;i<5;i++)g->mats[i]-=need[i];
    Item it=make_item(g->cls,g->craft_slot,g->craft_tier,99);
    g->bag[g->bag_n++]=it;g->crafts_total++;quest_on_craft();
    toast("打造成功:%s!",it.name);sfx_play(SFX_ENHANCE);save_game();}}
  break;
 case 6: /* enhance */
  if(down&KEY_A){Item*it=&g->equip[g->sel];
   if(it->enh>=15)toast("已强化到 +15 满级");
   else if(g->mats[4]<=0)toast("强化石不足,商店或 Boss 掉落");
   else if(g->gold<enh_cost(it->enh))toast("金币不足");
   else{g->gold-=enh_cost(it->enh);g->mats[4]--;
    int rate=enh_fail_streak>=3?100:enh_rate(it->enh);
    if(rnd(100)<rate){it->enh++;enh_fail_streak=0;
     sfx_play(SFX_ENHANCE);toast("强化成功!%s +%d%s",it->name,it->enh,
      it->enh==5?" 蓝光觉醒":(it->enh==10?" 紫光残影":(it->enh==15?" 金光翅膀":"")));
     burst(g->px,GROUND_Y-46,36,C_GOLD,2.6f);}
    else{enh_fail_streak++;if(it->enh>0)it->enh--;
     toast("强化失败,降至 +%d(连败%d/3保底)",it->enh,enh_fail_streak);}
    save_game();}}
  break;
 case 7: /* quest */
  if(down&KEY_START){if(save_game())toast("存档已保存");}
  else if(down&KEY_A){
   int done=(g->daily_kill>=10)+(g->daily_dungeon>=1)+
            (g->daily_gather>=3)+(g->daily_craft>=1);
   if(g->daily_claimed)toast("今日日常奖励已领取");
   else if(done==0)toast("先完成任意一项日常");
   else{g->daily_claimed=1;g->gold+=300*done;g->mats[4]+=2;
    gain_exp(150*done);toast("日常奖励:金币+%d 强化石+2",300*done);
    save_game();}}
  break;
 }
 return 1;}
