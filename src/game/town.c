/* Exploration: 洛阳 town / 洛水原野 field / 黄巾寨 dungeon gate.
 * Pure turn-based design: walk left/right, talk to NPCs, gather,
 * open chests, and touch a wandering enemy marker to enter the
 * turn-based battle (battle.c). Enemies never attack here and
 * the hero has no field attacks -- every fight is 回合指令. */
#include <3ds.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
#include "game.h"
#include "../engine/fb.h"
#include "../engine/text.h"
#include "../engine/render.h"
#include "../engine/audio.h"

static int world_w(void){Game*g=&g_game;
 return g->scene==SCENE_TOWN?g_assets.w_town:
        g->scene==SCENE_FIELD?g_assets.w_field:g_assets.w_dungeon;}

/* ---------- fx helpers (shared with battle.c) ---------- */
void burst(float x,float y,int n,Pix col,float spd){Game*g=&g_game;
 for(int i=0;i<n;i++){if(g->part_n>=220)break;
  float a=rnd(628)/100.0f,s=spd*(0.3f+rnd(70)/100.0f);
  Part*p=&g->parts[g->part_n++];
  p->x=x;p->y=y;p->vx=cosf(a)*s;p->vy=sinf(a)*s-0.7f;
  p->life=p->max=20+rnd(24);p->col=col;p->size=1+rnd(3);}}
void add_float(float x,float y,const char *txt,Pix col,int big){Game*g=&g_game;
 if(g->float_n>=28)return;Floater*f=&g->floats[g->float_n++];
 f->x=x;f->y=y;f->life=58;snprintf(f->txt,sizeof(f->txt),"%s",txt);
 f->col=col;f->big=big;}
void add_ring(float x,float y,Pix col){Game*g=&g_game;
 if(g->ring_n>=10)return;Ring*r=&g->rings[g->ring_n++];
 r->x=x;r->y=y;r->life=r->max=24;r->r=6;r->col=col;}

/* ---------- enemy markers (encounter triggers) ---------- */
static const char *marker_names[5]=
 {"黄巾流民","黄巾弓手","游荡狐","黄巾石傀","黄巾渠帅"};
static void spawn_marker(int type,float x){Game*g=&g_game;
 if(g->marker_n>=ENEMY_N)return;Marker*m=&g->markers[g->marker_n++];
 m->type=type;m->x=x;m->dir=-1;m->t=rnd(120);}

void enter_scene(Scene s,float x){Game*g=&g_game;
 g->scene=s;g->px=x;g->marker_n=0;
 g->dlg_npc=-1;g->panel=0;g->tab=0;g->settlement=0;
 g->wave=0;g->boss_spawned=0;g->part_n=g->float_n=g->ring_n=g->bolt_n=0;
 g->cam_f=clampi((int)x-200,0,world_w()>TW?world_w()-TW:0);
 g->pet_x=x-40;g->pet_y=GROUND_Y-46;
 if(s==SCENE_FIELD){
  spawn_marker(0,430);spawn_marker(2,630);spawn_marker(1,810);
  spawn_marker(0,960);spawn_marker(3,1090);
  toast("洛水原野:走近敌人进入回合战斗");}
 if(s==SCENE_TOWN){
  if(g->hp<g->hpmax/2)g->hp=g->hpmax/2;
  save_game();}
 music_play(s==SCENE_TOWN?MUS_TOWN:MUS_FIELD);}
void start_dungeon(void){Game*g=&g_game;
 enter_scene(SCENE_DUNGEON,90);
 g->hp=g->hpmax;g->mp=g->mpmax;
 toast("黄巾寨:两波守军之后决战渠帅");
 battle_start(1,0);}

/* ---------- NPC dialogue ---------- */
#define NPC_N 6
static const float npc_pos[NPC_N]={330,480,620,190,760,95};
static const char *npc_names[NPC_N]=
 {"洛阳令","商人·阿福","铁匠·阿绣","药师·青囊","城门守卫","少女·小桃"};
static const char *dlg_lines[NPC_N][3]={
 {"黄巾贼盘踞洛水之畔,商路断绝。","先去原野探探虚实,再拔掉黄巾寨。","事成之后,洛阳必有重谢。"},
 {"客官好眼光!装备药水强化石应有尽有。","打到的装备也能卖给我,价钱公道。","注意:别家职业的装备你可穿不上。"},
 {"剑客的剑,就该越磨越利。","强化 +5 蓝光,+10 紫光,+15 金翅。","材料齐了还能打造新装备。"},
 {"原野上有灵木药草,采集能做药材。","回合战斗先看敌情,防御能回法力。","一人进寨,药水与铁壁剑幕备好。"},
 {"黄巾寨就在原野东头。","渠帅会召唤小弟,狂暴时雷符连发。","蓄力回合记得防御或用铁壁剑幕。"},
 {"听说渠帅身上有高级技能秘籍呢!","还有元神……低概率才会现身哦。","剑客加油,我等你凯旋!"}};
static const char *menu_opts[NPC_N][4]={
 {"交谈/复命","查看任务","离开",NULL},
 {"商店(购买/出售)","离开",NULL,NULL},
 {"强化装备","打造装备","离开",NULL},
 {"购买药水","采集指引","离开",NULL},
 {"黄巾寨情报","前往洛水原野","离开",NULL},
 {"聊聊秘籍元神","离开",NULL,NULL}};
static int menu_count(int npc){int n=0;while(n<4&&menu_opts[npc][n])n++;return n;}

static void npc_menu_action(int npc,int sel){Game*g=&g_game;
 const char *opt=menu_opts[npc][sel];
 if(strcmp(opt,"离开")==0){g->dlg_npc=-1;g->dlg_menu=0;return;}
 if(strcmp(opt,"商店(购买/出售)")==0||strcmp(opt,"购买药水")==0){
  g->panel=4;g->shop_tab=0;g->sel=0;g->panel_from_npc=1;g->dlg_menu=0;return;}
 if(strcmp(opt,"强化装备")==0){g->panel=6;g->sel=0;g->panel_from_npc=1;g->dlg_menu=0;return;}
 if(strcmp(opt,"打造装备")==0){g->panel=5;g->panel_from_npc=1;g->dlg_menu=0;return;}
 if(strcmp(opt,"查看任务")==0){g->panel=7;g->tab=4;g->panel_from_npc=1;g->dlg_menu=0;return;}
 if(strcmp(opt,"交谈/复命")==0){
  if(g->quest_stage==0){g->quest_stage=1;g->quest_count=0;
   toast("接取主线:去洛水原野击败敌人 0/5");save_game();}
  else if(g->quest_stage==4){g->quest_stage=5;
   g->gold+=800;g->skill_points+=2;gain_exp(500);
   toast("主线完成!金币+800 技能点+2");save_game();}
  else toast("当前任务:%s",quest_desc());
  g->dlg_npc=-1;g->dlg_menu=0;return;}
 if(strcmp(opt,"采集指引")==0){toast("原野发光的草木处按 A 采集");g->dlg_npc=-1;g->dlg_menu=0;return;}
 if(strcmp(opt,"黄巾寨情报")==0){
  toast("渠帅:召唤援军·蓄力雷符·狂暴,防御可减伤回蓝");
  g->dlg_npc=-1;g->dlg_menu=0;return;}
 if(strcmp(opt,"前往洛水原野")==0){g->dlg_npc=-1;g->dlg_menu=0;enter_scene(SCENE_FIELD,80);return;}
 if(strcmp(opt,"聊聊秘籍元神")==0){toast("秘籍5%·元神2%(Boss),都有保底计数");g->dlg_npc=-1;g->dlg_menu=0;return;}
 g->dlg_npc=-1;g->dlg_menu=0;}

static int dialogue_update(const Input *in){Game*g=&g_game;
 if(g->dlg_npc<0)return 0;
 if(in->down&KEY_TOUCH){
  if(in->touch_x>=292&&in->touch_y<30){
   if(g->dlg_menu){g->dlg_menu=0;g->dlg_page=2;}
   else g->dlg_npc=-1;return 1;}}
 if(!g->dlg_menu){
  if(in->down&KEY_B){g->dlg_npc=-1;return 1;}
  if(in->down&KEY_A){g->dlg_page++;
   if(g->dlg_page>=3){g->dlg_menu=1;g->sel=0;}}
  return 1;}
 int n=menu_count(g->dlg_npc);
 if(in->down&KEY_B){g->dlg_menu=0;g->dlg_page=2;return 1;}
 if(in->down&KEY_UP)g->sel=(g->sel+n-1)%n;
 if(in->down&KEY_DOWN)g->sel=(g->sel+1)%n;
 if(in->down&KEY_A)npc_menu_action(g->dlg_npc,g->sel);
 return 1;}

/* ---------- interact points ---------- */
static int near_interact(float *out_x){Game*g=&g_game;
 if(g->scene==SCENE_TOWN){
  for(int i=0;i<NPC_N;i++)if(fabsf(g->px-npc_pos[i])<48){*out_x=npc_pos[i];return 10+i;}
  if(g->px<76){*out_x=48;return 1;} /* west gate -> field */
 }else if(g->scene==SCENE_FIELD){
  if(g->px<76){*out_x=48;return 2;}
  if(g->px>world_w()-84){*out_x=world_w()-56;return 3;}
  static const float gx[3]={270,570,890};
  for(int i=0;i<3;i++)if(fabsf(g->px-gx[i])<42&&g->gather_t[i]<=0){*out_x=gx[i];return 20+i;}
  if(!g->chest_open&&fabsf(g->px-1045)<44){*out_x=1045;return 30;}
 }
 return 0;}

static void do_interact(int what){Game*g=&g_game;
 if(what>=10&&what<20){g->dlg_npc=what-10;g->dlg_page=0;g->dlg_menu=0;g->moving=0;return;}
 if(what==1){enter_scene(SCENE_FIELD,80);return;}
 if(what==3){start_dungeon();return;}
 if(what==2){enter_scene(SCENE_TOWN,110);return;}
 if(what>=20&&what<23){int i=what-20;g->gather_t[i]=1800;
  int mi=i==1?1:0;g->mats[mi]+=2;
  char buf[48];snprintf(buf,sizeof(buf),"采集 %s +2",MAT_NAMES[mi]);
  add_float(g->px,GROUND_Y-92,buf,C_TEAL,0);
  burst(g->px,GROUND_Y-26,24,C_GREEN,2.2f);sfx_play(SFX_PICKUP);
  quest_on_gather();return;}
 if(what==30){g->chest_open=1;g->gold+=500;g->mats[3]+=2;g->mats[4]+=2;
  toast("河心洲宝箱:金币+500 玉石+2 强化石+2");
  burst(g->px,GROUND_Y-44,48,C_GOLD,3.4f);sfx_play(SFX_COIN);save_game();return;}}

/* ---------- update: walk + interact + encounter ---------- */
static void update_world(const Input *in){Game*g=&g_game;
 if(g->toast_t>0)g->toast_t--;
 if(g->loot_t>0)g->loot_t--;
 for(int i=0;i<3;i++)if(g->gather_t[i]>0)g->gather_t[i]--;
 if(g->settlement){
  if(in->down&KEY_A){g->settlement=0;enter_scene(SCENE_TOWN,200);}
  return;}
 float ix=0;int what=near_interact(&ix);
 if((in->down&KEY_A)&&what){do_interact(what);return;}
 int want=0;
 if(in->held&KEY_LEFT)want=-1;
 if(in->held&KEY_RIGHT)want=1;
 if(in->circle_x<-40)want=-1;
 if(in->circle_x>40)want=1;
 g->moving=want!=0;
 if(want){g->facing=want;g->px+=want*2.9f;g->walk_dist+=2.9f;}
 g->px=clampi((int)g->px,30,world_w()-30);
 /* wandering markers: touch = turn-based battle */
 for(int i=0;i<g->marker_n;i++){Marker*m=&g->markers[i];
  m->t++;if(m->t%170==0)m->dir=-m->dir;
  m->x+=m->dir*0.32f;
  if(m->x<70)m->dir=1;if(m->x>world_w()-70)m->dir=-1;
  if(fabsf(m->x-g->px)<36){
   int type=m->type;
   /* push hero back so fleeing does not instantly re-trigger */
   g->px=m->x+(g->px<m->x?-52:52);
   battle_start(0,type);return;}}
 if(g->scene==SCENE_FIELD&&g->marker_n<5){
  if(++g->field_respawn_t>420){g->field_respawn_t=0;
   spawn_marker(rnd(3),g->px<600?980:320);}}
 /* pet follows */
 if(g->pet_id>=0){
  float tx=g->px-g->facing*42,ty=GROUND_Y-48+((g->frame/16)%2?3:-3);
  g->pet_x+=(tx-g->pet_x)*0.09f;g->pet_y+=(ty-g->pet_y)*0.09f;}
 /* fx */
 for(int i=g->part_n-1;i>=0;i--){Part*p=&g->parts[i];
  p->x+=p->vx;p->y+=p->vy;p->vy+=0.05f;
  if(--p->life<=0)g->parts[i]=g->parts[--g->part_n];}
 for(int i=g->float_n-1;i>=0;i--){g->floats[i].y-=0.72f;
  if(--g->floats[i].life<=0)g->floats[i]=g->floats[--g->float_n];}
 for(int i=g->ring_n-1;i>=0;i--){g->rings[i].r+=3;
  if(--g->rings[i].life<=0)g->rings[i]=g->rings[--g->ring_n];}
 if(g->shake>0)g->shake--;
 /* ambient petals / embers / fireflies */
 if(g->frame%8==0&&g->part_n<205){Part*p=&g->parts[g->part_n++];
  p->x=g->cam_x+rnd(TW);p->y=-4;p->vx=-0.32f;p->vy=0.6f;
  p->life=p->max=180;p->size=2;
  p->col=g->scene==SCENE_TOWN?C_PINK:(g->scene==SCENE_FIELD?C_GOLD:C_ORANGE);}
 float tgt=g->px-200+g->facing*16;
 int maxcam=world_w()>TW?world_w()-TW:0;
 if(tgt<0)tgt=0;if(tgt>maxcam)tgt=maxcam;
 g->cam_f+=(tgt-g->cam_f)*0.16f;
 if(fabsf(tgt-g->cam_f)<0.5f)g->cam_f=tgt;
 g->cam_x=(int)(g->cam_f+0.5f);
}

/* ---------- draw ---------- */
static Spr *marker_spr(int type){
 switch(type){
 case 0:return &g_assets.soldier;
 case 1:return &g_assets.archer;
 case 2:return &g_assets.fox;
 case 3:return &g_assets.golem;
 default:return &g_assets.boss;}}

void world_update_draw(const Input *in){Game*g=&g_game;
 if(g->battle){battle_update_draw(in);return;}
 if(g->panel)panels_update(in);
 else if(g->dlg_npc>=0)dialogue_update(in);
 else if(!panels_update(in))update_world(in);
 Pix*bg=g->scene==SCENE_TOWN?g_assets.bg_town:
        g->scene==SCENE_FIELD?g_assets.bg_field:g_assets.bg_dungeon;
 int cam=clampi(g->cam_x,0,world_w()>TW?world_w()-TW:0);
 render_draw_bg(bg,world_w(),240,cam);
 if(g->scene==SCENE_TOWN)draw_petals(g->frame,cam);
 float ix=0;int what=near_interact(&ix);
 /* gate signs */
 struct{float x;const char*n;Pix c;} signs[3];int sign_n=0;
 if(g->scene==SCENE_TOWN)signs[sign_n++]=(typeof(signs[0])){48,"西门·洛水原野",C_TEAL};
 if(g->scene==SCENE_FIELD){
  signs[sign_n++]=(typeof(signs[0])){48,"回洛阳",C_TEAL};
  signs[sign_n++]=(typeof(signs[0])){(float)world_w()-56,"黄巾寨入口",C_RED};}
 for(int i=0;i<sign_n;i++){int sx=(int)signs[i].x-cam;
  if(sx<-70||sx>TW+70)continue;
  fb_rect_a(fbT,TW,TH,sx-3,GROUND_Y-56,6,56,RGB(90,64,40),255);
  draw_name_pill(sx,GROUND_Y-80,signs[i].n,signs[i].c);
  fb_circle_a(fbT,TW,TH,sx,GROUND_Y-62,5+((g->frame/8)%3),signs[i].c,200);}
 if(g->scene==SCENE_FIELD){
  static const float gx[3]={270,570,890};
  for(int i=0;i<3;i++){int sx=(int)gx[i]-cam;
   if(sx<-40||sx>TW+40||g->gather_t[i]>0)continue;
   for(int k=0;k<5;k++)fb_line(fbT,TW,TH,sx,GROUND_Y,sx-12+k*6,
    GROUND_Y-22-((g->frame+k*7)%6),C_GREEN,2);
   fb_circle_a(fbT,TW,TH,sx,GROUND_Y-26,4,C_GOLD,180+((g->frame*6)%70));}
  if(!g->chest_open){int sx=1045-cam;
   if(sx>-50&&sx<TW+50){
    fb_rect(fbT,TW,TH,sx-19,GROUND_Y-21,38,21,RGB(120,76,36));
    fb_frame(fbT,TW,TH,sx-19,GROUND_Y-21,38,21,C_GOLD);
    fb_circle_a(fbT,TW,TH,sx,GROUND_Y-11,5,C_GOLD,255);
    draw_name_pill(sx,GROUND_Y-48,"河心洲宝箱",C_GOLD);}}}
 /* NPCs: only the nearest name pill shows (no overlap clutter) */
 if(g->scene==SCENE_TOWN){
  int nearest=-1;float nd=1e9f;
  for(int i=0;i<NPC_N;i++){float d=fabsf(g->px-npc_pos[i]);
   if(d<nd){nd=d;nearest=i;}}
  for(int i=0;i<NPC_N;i++){int sx=(int)npc_pos[i]-cam;
   if(sx<-70||sx>TW+70)continue;
   render_draw_shadow(sx,GROUND_Y+3,20,4,115);
   int bob=(g->frame/18+i)%2?0:-1;
   render_draw_sprite(&g_assets.npc5[i],sx,GROUND_Y+bob,72,
    npc_pos[i]>g->px);
   if(i==nearest&&nd<190)draw_name_pill(sx,GROUND_Y-92,npc_names[i],C_WHITE);
   if(what==10+i&&g->dlg_npc<0&&g->frame%60<46)
    draw_name_pill(sx,GROUND_Y-112,"A 对话",C_GOLD);}}
 /* enemy markers with encounter ring */
 for(int i=0;i<g->marker_n;i++){Marker*m=&g->markers[i];
  int sx=(int)m->x-cam;if(sx<-80||sx>TW+80)continue;
  int h=m->type==4?96:(m->type==3?82:(m->type==2?46:66));
  render_draw_shadow(sx,GROUND_Y+3,h/3,5,120);
  fb_ellipse_a(fbT,TW,TH,sx,GROUND_Y+2,26+((g->frame/10)%3)*2,6,C_RED,90);
  render_draw_sprite(marker_spr(m->type),sx,
   GROUND_Y+((g->frame/16+i)%2?0:-1),h,m->dir<0);
  if(fabsf(m->x-g->px)<170)
   draw_name_pill(sx,GROUND_Y-h-22,marker_names[m->type],
    m->type>=3?C_RED:C_WHITE);}
 /* pet */
 if(g->pet_id>=0&&g_assets.pet_ok){
  int sx=(int)g->pet_x-cam;
  render_draw_shadow(sx,GROUND_Y+3,15,4,105);
  render_draw_sprite(&g_assets.pet,sx,(int)g->pet_y+22,44,g->facing<0);}
 /* hero: idle / two walk poses, same painted character */
 int px=(int)g->px-cam;
 render_draw_shadow(px,GROUND_Y+3,22,5,130);
 int enh=g->equip[0].enh;
 if(enh>=15){for(int i=0;i<10;i++){float a=i*0.628f+g->frame*0.02f;
   fb_line(fbT,TW,TH,px,GROUND_Y-38,px+(int)(cosf(a)*42),
    GROUND_Y-38+(int)(sinf(a)*32),C_GOLD,2);}}
 else if(enh>=10)fb_circle_a(fbT,TW,TH,px,GROUND_Y-36,38,C_PURPLE,58);
 else if(enh>=5)fb_circle_a(fbT,TW,TH,px,GROUND_Y-36,34,C_BLUE,52);
 Spr*hero=&g_assets.hero[g->moving?1+((int)(g->walk_dist/14)%2):0];
 render_draw_sprite(hero,px,GROUND_Y,HERO_H,g->facing<0);
 /* fx */
 for(int i=0;i<g->ring_n;i++){Ring*r=&g->rings[i];
  fb_ellipse_a(fbT,TW,TH,(int)r->x-cam,(int)r->y,r->r,r->r/4+2,r->col,
   r->life*7>180?180:r->life*7);}
 for(int i=0;i<g->part_n;i++){Part*p=&g->parts[i];
  int sx=(int)p->x-cam;if(sx<0||sx>=TW)continue;
  fb_circle_a(fbT,TW,TH,sx,(int)p->y,p->size,p->col,
   p->life*255/p->max>230?230:p->life*255/p->max);}
 for(int i=0;i<g->float_n;i++){Floater*f=&g->floats[i];
  if(f->big)text_big(fbT,TW,TH,(int)f->x-cam,(int)f->y,f->txt,f->col,2);
  else text_center(fbT,TW,TH,(int)f->x-cam,(int)f->y,f->txt,f->col);}
 const char *label=g->scene==SCENE_TOWN?"洛阳":
  (g->scene==SCENE_FIELD?"洛水原野":"黄巾寨");
 draw_name_pill(44,54,label,C_GOLD);
 if(what&&g->dlg_npc<0&&!g->panel&&g->frame%60<46){
  const char *hint=(what>=20&&what<23)?"A 采集":
   (what==30?"A 开宝箱":(what>=10?"A 对话":"A 进入"));
  if(what<10||what>=20)draw_name_pill(px,GROUND_Y-98,hint,C_GOLD);}
 /* dialogue box: parchment + ink */
 if(g->dlg_npc>=0&&!g->panel){int i=g->dlg_npc;
  fb_panel(fbT,TW,TH,24,156,352,76);
  draw_name_pill(78,164,npc_names[i],C_GOLD);
  if(!g->dlg_menu){
   text_shadow(fbT,TW,TH,40,188,dlg_lines[i][clampi(g->dlg_page,0,2)],C_WHITE);
   text_shadow(fbT,TW,TH,282,214,"A 继续  B 返回",C_GRAY);
  }else{
   int n=menu_count(i);
   for(int k=0;k<n;k++){int y=186+k*15;
    if(k==g->sel){fb_rect_a(fbT,TW,TH,36,y-2,170,15,C_PANEL2,235);
     fb_frame(fbT,TW,TH,36,y-2,170,15,C_GOLD);}
    text_shadow(fbT,TW,TH,44,y,menu_opts[i][k],k==g->sel?C_GOLD:C_WHITE);}
   text_shadow(fbT,TW,TH,246,214,"↑↓选择 A确认 B返回",C_GRAY);}}
 /* settlement */
 if(g->settlement){
  fb_rect_a(fbT,TW,TH,0,0,TW,TH,C_DARK,125);
  fb_panel(fbT,TW,TH,84,42,232,146);
  text_big(fbT,TW,TH,200,54,"黄巾寨通关!",C_GOLD,2);
  char buf[80];
  snprintf(buf,sizeof(buf),"评级 %s  战斗受击 %d 次",
   g->settlement==1?"S":(g->settlement==2?"A":"B"),g->dungeon_hits);
  text_center(fbT,TW,TH,200,96,buf,C_WHITE);
  snprintf(buf,sizeof(buf),"Boss击杀 %d · 元神%s",g->boss_kills,
   g->pet_id>=0?"已获得":"未获得");
  text_center(fbT,TW,TH,200,116,buf,C_TEAL);
  text_center(fbT,TW,TH,200,136,"秘籍与元神保底进度见任务页",C_PURPLE);
  if(g->frame%60<44)text_center(fbT,TW,TH,200,160,"按 A 回洛阳",C_GOLD);}
 hud_draw_top();
}

#ifdef HOST_PREVIEW
void game_debug_scene(int which){Game*g=&g_game;
 g->panel=0;g->tab=0;g->dlg_npc=-1;g->settlement=0;g->toast_t=0;g->battle=0;
 switch(which){
 case 1:enter_scene(SCENE_TOWN,430);g->facing=1;break;
 case 2:enter_scene(SCENE_FIELD,520);g->pet_id=0;battle_debug(0);break;
 case 3:enter_scene(SCENE_DUNGEON,90);g->wave=1;battle_debug(1);break;
 case 4:enter_scene(SCENE_DUNGEON,90);g->pet_id=0;battle_debug(2);break;
 case 5:enter_scene(SCENE_TOWN,430);g->tab=1;g->panel=1;g->sel=0;break;
 case 6:enter_scene(SCENE_TOWN,430);g->tab=2;g->panel=2;g->sel=6;
  g->manual[6]=1;break;
 case 7:enter_scene(SCENE_TOWN,430);g->panel=6;g->sel=0;
  g->equip[0].enh=10;break;
 default:g->scene=SCENE_TITLE;break;}}
#endif
