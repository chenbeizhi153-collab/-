/* 《小小英杰》v2 M0 entry: splash -> defensive asset load -> loop.
 * Art is generated in parallel into romfs/; every optional asset
 * is probed by manifest name and falls back gracefully:
 *   town.bin / field.bin / dungeon.bin (+aliases), bottom.bin,
 *   hero0-11 walk, hero12-23 attack, hero24-29 idle, npc0-7,
 *   enemy0-5/mob0-5, boss.bin, pet.bin/yuanshen.bin.
 * Missing field/dungeon art gets a painted procedural scene so
 * the slice is always playable; real art replaces it by name. */
/* 《小小英杰》v3 回合制版 entry: splash -> asset load -> loop.
 * Art: v5 painted set (sunset panoramas, hero 6 poses, 6 NPCs,
 * fox/golem, equipment icons, parchment bottom UI) + v4 battle
 * cast (soldier/archer/boss/元神 pet) and menu icons. */
#include <3ds.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "game.h"
#include "../engine/fb.h"
#include "../engine/text.h"
#include "../engine/render.h"
#include "../engine/audio.h"

GameAssets g_assets;
Game g_game;

static void splash(const char *step,int pct){
 for(int y=0;y<TH;y++){float t=y/(float)TH;
  Pix c=RGB((int)(38+30*t),(int)(54+40*t),(int)(110+60*t));
  for(int x=0;x<TW;x++)fbT[y*TW+x]=c;}
 for(int i=0;i<40;i++)fb_circle_a(fbT,TW,TH,(i*97)%400,(i*53)%170,1,C_WHITE,150);
 text_big(fbT,TW,TH,200,56,"小小英杰",RGB(255,215,90),4);
 fb_line(fbT,TW,TH,120,104,280,104,C_GOLD,2);
 text_center(fbT,TW,TH,200,116,"洛阳 · 洛水原野 · 黄巾寨",C_WHITE);
 fb_panel(fbT,TW,TH,110,160,180,16);
 fb_rect(fbT,TW,TH,114,164,172*pct/100,8,C_TEAL);
 text_center(fbT,TW,TH,200,188,step,C_WHITE);
 for(int y=0;y<BH;y++){float t=y/(float)BH;
  Pix c=RGB((int)(30+24*t),(int)(26+20*t),(int)(58+30*t));
  for(int x=0;x<BW;x++)fbB[y*BW+x]=c;}
 text_center(fbB,BW,BH,160,104,"正在进入洛阳",C_GOLD);
 text_center(fbB,BW,BH,160,126,step,C_WHITE);
 render_present();}

/* ---- procedural fallback scenes (only if art bin absent) ---- */
static Pix *paint_field(int w){
 Pix *px=malloc((size_t)w*240*4);if(!px)return NULL;
 for(int y=0;y<240;y++){float t=y/240.0f;
  Pix c=y<150?RGB((int)(120+70*t),(int)(185+30*t),(int)(235-40*t))
             :RGB((int)(86-30*t),(int)(160-40*t),(int)(70-20*t));
  for(int x=0;x<w;x++)px[y*w+x]=c;}
 fb_circle_a(px,w,240,w-220,44,26,RGB(255,236,170),255);
 fb_circle_a(px,w,240,w-220,44,40,RGB(255,236,170),70);
 for(int i=0;i<9;i++){int cx=60+i*150,cy=34+(i*29)%36;
  fb_ellipse_a(px,w,240,cx,cy,44,13,C_WHITE,190);
  fb_ellipse_a(px,w,240,cx+30,cy+5,34,10,C_WHITE,170);}
 for(int i=0;i<7;i++){int bx=i*190-40;
  for(int y=0;y<86;y++){int half=100-y;
   fb_rect(px,w,240,bx+100-half,150-y,half*2,1,
    RGB(96+y/2,128+y/3,150+y/3));}}
 for(int i=0;i<6;i++){int bx=40+i*220;
  fb_ellipse_a(px,w,240,bx,178,150,52,RGB(74,140,84),255);}
 fb_rect(px,w,240,0,196,w,44,RGB(92,158,76));
 fb_rect(px,w,240,0,196,w,5,RGB(126,196,96));
 for(int x=0;x<w;x+=7)
  fb_ellipse_a(px,w,240,x,224+((x*13)%9)-4,26,6,RGB(92,178,225),215);
 for(int x=0;x<w;x+=11)fb_circle_a(px,w,240,x,220+((x*29)%13),2,C_WHITE,150);
 fb_rect(px,w,240,0,202,w,7,RGB(196,170,122));
 for(int i=0;i<260;i++){int x=(i*173)%w,y=206+(i*37)%30;
  fb_circle_a(px,w,240,x,y,2,i%3?C_PINK:C_GOLD,220);}
 for(int i=0;i<11;i++){int x=70+i*112+(i*31)%40;
  fb_rect(px,w,240,x-4,150,8,52,RGB(96,66,42));
  fb_circle_a(px,w,240,x,132,30,RGB(58,128,66),255);
  fb_circle_a(px,w,240,x-20,146,21,RGB(74,148,78),255);
  fb_circle_a(px,w,240,x+20,146,21,RGB(66,138,72),255);
  for(int k=0;k<7;k++)fb_circle_a(px,w,240,x-20+(k*37)%42,118+(k*23)%34,3,C_PINK,230);}
 int zx=w-190;
 fb_rect(px,w,240,zx,138,150,64,RGB(84,62,48));
 for(int x=zx;x<zx+150;x+=12)fb_rect(px,w,240,x,124,7,18,RGB(70,50,38));
 fb_rect(px,w,240,zx+58,102,34,40,RGB(96,70,50));
 fb_line(px,w,240,zx+48,104,zx+75,84,RGB(60,44,36),5);
 fb_line(px,w,240,zx+102,104,zx+75,84,RGB(60,44,36),5);
 fb_rect(px,w,240,zx+68,88,14,20,RGB(240,200,40));
 return px;}

static Pix *paint_dungeon(int w){
 Pix *px=malloc((size_t)w*240*4);if(!px)return NULL;
 for(int y=0;y<240;y++){float t=y/240.0f;
  Pix c=y<150?RGB((int)(52+40*t),(int)(44+26*t),(int)(86+30*t))
             :RGB((int)(74-16*t),(int)(58-12*t),(int)(44-8*t));
  for(int x=0;x<w;x++)px[y*w+x]=c;}
 fb_circle_a(px,w,240,150,42,22,RGB(240,232,200),255);
 fb_circle_a(px,w,240,150,42,36,RGB(240,232,200),60);
 for(int i=0;i<90;i++)fb_circle_a(px,w,240,(i*137)%w,(i*53)%110,1,C_WHITE,180);
 for(int i=0;i<6;i++){int bx=i*190-30;
  fb_ellipse_a(px,w,240,bx,176,150,58,RGB(44,48,66),255);}
 for(int x=0;x<w;x+=14){
  fb_rect(px,w,240,x,104+((x*7)%9),11,98,RGB(104,76,50));
  fb_line(px,w,240,x,106+((x*7)%9),x+5,92+((x*7)%9),RGB(88,62,40),4);}
 fb_rect(px,w,240,0,132,w,7,RGB(80,56,36));
 fb_rect(px,w,240,0,168,w,7,RGB(80,56,36));
 for(int i=0;i<5;i++){int x=110+i*200;
  for(int y=0;y<56;y++){int half=52-y*52/56;
   fb_rect(px,w,240,x-half,202-y,half*2,1,RGB(150,118,78));}
  fb_rect(px,w,240,x-11,168,22,34,RGB(52,38,30));
  fb_line(px,w,240,x,146,x,124,RGB(70,50,36),3);
  fb_rect(px,w,240,x,124,26,15,RGB(240,200,40));}
 fb_rect(px,w,240,0,200,w,40,RGB(96,74,52));
 fb_rect(px,w,240,0,200,w,5,RGB(126,98,66));
 for(int i=0;i<180;i++)fb_circle_a(px,w,240,(i*167)%w,206+(i*31)%30,2,
  RGB(70,54,40),220);
 for(int i=0;i<7;i++){int x=70+i*140;
  fb_rect(px,w,240,x-2,162,5,42,RGB(80,56,36));
  fb_circle_a(px,w,240,x,154,17,C_ORANGE,80);
  fb_circle_a(px,w,240,x,154,8,C_ORANGE,255);
  fb_circle_a(px,w,240,x,150,4,C_GOLD,255);}
 for(int i=0;i<4;i++){int x=180+i*240;
  fb_rect(px,w,240,x,96,30,52,RGB(238,196,44));
  fb_frame(px,w,240,x,96,30,52,RGB(150,104,28));}
 return px;}

static Pix *load_bg_any(const char *const *names,int n,int *out_w,
                        Pix *(*paint)(int),int paint_w){
 for(int i=0;i<n;i++){int w=0,h=0;
  Pix *px=assets_try_bg(names[i],&w,&h);
  if(px&&h>=200){*out_w=w;return px;}}
 *out_w=paint_w;return paint(paint_w);}

void game_load_assets(void (*progress)(const char *step,int pct)){
 char path[64];
 progress("读取三城六野外六副本",26);
 /* one painted background per location; missing files fall
  * back to the procedural scene for that slot only */
 {static const char *town_bg[TOWN_N]=
   {"romfs:/bg_town5.bin","romfs:/bg_town1.bin","romfs:/bg_town2.bin"};
  static const char *field_bg[FIELD_N]=
   {"romfs:/bg_field0.bin","romfs:/bg_field1.bin","romfs:/bg_field2.bin",
    "romfs:/bg_field3.bin","romfs:/bg_field4.bin","romfs:/bg_field5.bin"};
  static const char *dun_bg[DUNGEON_N]=
   {"romfs:/bg_battle5.bin","romfs:/bg_dun1.bin","romfs:/bg_dun2.bin",
    "romfs:/bg_dun3.bin","romfs:/bg_dun4.bin","romfs:/bg_dun5.bin"};
  for(int i=0;i<TOWN_N;i++){const char *n[]={town_bg[i]};
   g_assets.bg_towns[i]=load_bg_any(n,1,&g_assets.w_towns[i],paint_field,1024);}
  for(int i=0;i<FIELD_N;i++){const char *n[]={field_bg[i]};
   g_assets.bg_fields[i]=load_bg_any(n,1,&g_assets.w_fields[i],paint_field,1024);}
  for(int i=0;i<DUNGEON_N;i++){const char *n[]={dun_bg[i]};
   g_assets.bg_duns[i]=load_bg_any(n,1,&g_assets.w_duns[i],paint_dungeon,1024);}}
 {int w=0,h=0;Pix*px=assets_try_bg("romfs:/bottom5.bin",&w,&h);
  g_assets.bg_bottom=(px&&w==320&&h==240)?px:
   assets_load_bg("romfs:/bottom5.bin",320,240,1);}
 progress("读取四职业主角",60);
 /* per-class identity: hero poses + portrait + weapon icon.
  * cls0 剑客 keeps the v5 filenames; cls1-3 are clsN_*.bin. */
 for(int c=0;c<4;c++){
  g_assets.hero_ok[c]=1;
  for(int i=0;i<6;i++){
   if(c==0)snprintf(path,sizeof(path),"romfs:/v5_hero%d.bin",i);
   else snprintf(path,sizeof(path),"romfs:/cls%d_hero%d.bin",c,i);
   if(!assets_try_sprite(path,&g_assets.hero[c][i]))g_assets.hero_ok[c]=0;}
  if(c==0)snprintf(path,sizeof(path),"romfs:/v5_portrait.bin");
  else snprintf(path,sizeof(path),"romfs:/cls%d_portrait.bin",c);
  g_assets.portrait_ok[c]=assets_try_sprite(path,&g_assets.portrait[c]);
  if(c==0)snprintf(path,sizeof(path),"romfs:/v5_equip0.bin");
  else snprintf(path,sizeof(path),"romfs:/cls%d_weapon.bin",c);
  g_assets.weapon_icon_ok[c]=assets_try_sprite(path,&g_assets.weapon_icon[c]);}
 g_assets.npc5_ok=1;
 for(int i=0;i<6;i++){snprintf(path,sizeof(path),"romfs:/v5_npc%d.bin",i);
  if(!assets_try_sprite(path,&g_assets.npc5[i]))g_assets.npc5_ok=0;}
 g_assets.fox_ok=assets_try_sprite("romfs:/v5_fox.bin",&g_assets.fox);
 g_assets.golem_ok=assets_try_sprite("romfs:/v5_golem.bin",&g_assets.golem);
 progress("读取战斗人物",74);
 g_assets.cast_ok=
  assets_try_sprite("romfs:/v4_soldier.bin",&g_assets.soldier)&&
  assets_try_sprite("romfs:/v4_archer.bin",&g_assets.archer)&&
  assets_try_sprite("romfs:/v4_boss.bin",&g_assets.boss);
 g_assets.pet_ok=assets_try_sprite("romfs:/v4_pet.bin",&g_assets.pet);
 progress("读取敌人与首领",80);
 for(int i=0;i<8;i++){snprintf(path,sizeof(path),"romfs:/v7_enemy%d.bin",i);
  g_assets.enemy_v7_ok[i]=assets_try_sprite(path,&g_assets.enemy_v7[i]);}
 for(int i=0;i<DUNGEON_N;i++){snprintf(path,sizeof(path),"romfs:/v7_boss%d.bin",i);
  g_assets.boss_v7_ok[i]=assets_try_sprite(path,&g_assets.boss_v7[i]);}
 progress("读取装备图标",84);
 g_assets.equip_icon_ok=1;
 for(int i=0;i<SLOT_N;i++){
  snprintf(path,sizeof(path),"romfs:/v5_equip%d.bin",i);
  if(!assets_try_sprite(path,&g_assets.equip_icon[i]))g_assets.equip_icon_ok=0;}
 progress("注册纹理",92);
 for(int i=0;i<TOWN_N;i++)
  render_register_bg(g_assets.bg_towns[i],g_assets.w_towns[i],240);
 for(int i=0;i<FIELD_N;i++)
  render_register_bg(g_assets.bg_fields[i],g_assets.w_fields[i],240);
 for(int i=0;i<DUNGEON_N;i++)
  render_register_bg(g_assets.bg_duns[i],g_assets.w_duns[i],240);
 render_register_bg(g_assets.bg_bottom,320,240);
 for(int c=0;c<4;c++)for(int i=0;i<6;i++)
  if(g_assets.hero[c][i].px)render_register_sprite(&g_assets.hero[c][i]);
 for(int i=0;i<6;i++)if(g_assets.npc5[i].px)render_register_sprite(&g_assets.npc5[i]);
 if(g_assets.fox.px)render_register_sprite(&g_assets.fox);
 if(g_assets.golem.px)render_register_sprite(&g_assets.golem);
 if(g_assets.soldier.px)render_register_sprite(&g_assets.soldier);
 if(g_assets.archer.px)render_register_sprite(&g_assets.archer);
 if(g_assets.boss.px)render_register_sprite(&g_assets.boss);
 if(g_assets.pet.px)render_register_sprite(&g_assets.pet);
 for(int i=0;i<8;i++)if(g_assets.enemy_v7[i].px)
  render_register_sprite(&g_assets.enemy_v7[i]);
 for(int i=0;i<DUNGEON_N;i++)if(g_assets.boss_v7[i].px)
  render_register_sprite(&g_assets.boss_v7[i]);
 /* portrait/equip/menu icons are CPU-blitted into the overlay */
}

int main(void){
 gfxInitDefault();
 text_init();
 memset(&g_game,0,sizeof(g_game));
 memset(&g_assets,0,sizeof(g_assets));
 g_game.rng=0x9E3779B9u;
 new_game_state();
 g_game.scene=SCENE_TITLE;
 g_game.save_exists=save_file_exists();
 splash("启动画面",8);splash("启动画面",8);
 Result romfs_rc=romfsInit();
 splash(romfs_rc==0?"读取素材":"素材读取失败，使用备用画面",20);
 game_load_assets(splash);
 audio_init();
 music_play(MUS_TOWN_ID(g_game.town_id));
 splash("进入洛阳",100);
 render_init_gpu();
 while(aptMainLoop()){
  Input in;input_poll(&in);
  g_game.frame++;
  g_game.rng^=(u32)g_game.frame*2654435761u;
  render_begin_frame();
  if(g_game.scene==SCENE_TITLE)title_update_draw(&in);
  else world_update_draw(&in);
  hud_draw_bottom(&in);
  audio_update();
  render_present();
 }
 audio_exit();
 render_exit_gpu();
 gfxExit();
#ifdef HOST_PREVIEW
 return host_selftest_fail?1:0;
#else
 return 0;
#endif
}
