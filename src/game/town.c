/* Main city = click hub (menu navigation, NO walking): bottom
 * screen lists NPCs / gate / world map, ↑↓+A or touch to enter.
 * Field = walk left/right, gather, open chests, touch a wandering
 * enemy marker to enter turn-based battle (battle.c). Enemies
 * never attack in the field; every fight is 回合指令. */
#include <3ds.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
#include "game.h"
#include "../engine/fb.h"
#include "../engine/text.h"
#include "../engine/render.h"
#include "../engine/audio.h"

static int world_w(void){return 1024;} /* logical world width;
 * narrower painted bgs map the camera proportionally (render.c) */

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
static const char *field_prefix[FIELD_N]=
 {"黄巾","嵩山","蜀道","锦官","江东","赤壁"};
/* ambient particle colour per location: petals/leaves/embers/
 * rain/stardust -- scenery moves differently in each place */
static Pix ambient_col(void){Game*g=&g_game;
 if(g->scene==SCENE_TOWN)
  return g->town_id==0?C_PINK:(g->town_id==1?C_GREEN:C_TEAL);
 if(g->scene==SCENE_FIELD)switch(g->field_id){
  case 3:return C_GREEN;case 4:return C_TEAL;
  case 5:return C_ORANGE;default:return C_GOLD;}
 switch(g->dungeon_id){case 3:return C_ORANGE;
  case 5:return C_CYAN;case 2:return C_ORANGE;
  default:return C_GOLD;}}
static void spawn_marker(int type,float x){Game*g=&g_game;
 if(g->marker_n>=ENEMY_N)return;Marker*m=&g->markers[g->marker_n++];
 m->type=type;m->x=x;m->dir=-1;m->t=rnd(120);m->elite=0;m->cool=0;}

void enter_scene(Scene s,float x){Game*g=&g_game;
 g->scene=s;g->px=x;g->marker_n=0;
 g->dlg_npc=-1;g->panel=0;g->tab=0;g->settlement=0;
 g->wave=0;g->boss_spawned=0;g->part_n=g->float_n=g->ring_n=g->bolt_n=0;
 g->cam_f=clampi((int)x-200,0,world_w()>TW?world_w()-TW:0);
 g->pet_x=x-40;g->pet_y=GROUND_Y-46;
 if(s==SCENE_FIELD){
  static const float mx[5]={430,630,810,960,1090};
  for(int i=0;i<5;i++)spawn_marker(FIELD_ENEMIES[g->field_id][i],mx[i]);
  g->markers[4].elite=1; /* elite guardian by the chest */
  toast("%s:走近敌人进入回合战斗",FIELDS[g->field_id].name);}
 if(s==SCENE_TOWN){
  if(g->hp<g->hpmax/2)g->hp=g->hpmax/2;
  g->px=512;g->cam_f=312;g->cam_x=312;g->moving=0;g->hub_sel=0;
  g->pet_x=462;g->pet_y=GROUND_Y-46;
  save_game();}
 music_play(s==SCENE_TOWN?MUS_TOWN_ID(g->town_id)
  :s==SCENE_DUNGEON?MUS_DUN_ID(g->dungeon_id):MUS_FIELD);}
void start_dungeon(void){Game*g=&g_game;
 if(g->level<DUNGEONS[g->dungeon_id].req_lv){
  toast("%s需要 Lv.%d",DUNGEONS[g->dungeon_id].name,DUNGEONS[g->dungeon_id].req_lv);return;}
 enter_scene(SCENE_DUNGEON,90);
 g->hp=g->hpmax;g->mp=g->mpmax;
 toast("%s:两波守军之后决战%s",DUNGEONS[g->dungeon_id].name,BOSS_NAMES[g->dungeon_id]);
 battle_start(1,0);}
void travel_to(int kind,int id){Game*g=&g_game;
 if(kind==0){if(g->level<TOWNS[id].req_lv){toast("%s需要 Lv.%d",TOWNS[id].name,TOWNS[id].req_lv);return;}
  g->town_id=id;enter_scene(SCENE_TOWN,180);}
 else if(kind==1){if(g->level<FIELDS[id].req_lv){toast("%s需要 Lv.%d",FIELDS[id].name,FIELDS[id].req_lv);return;}
  g->field_id=id;g->dungeon_id=id;enter_scene(SCENE_FIELD,80);}
 else{if(g->level<DUNGEONS[id].req_lv){toast("%s需要 Lv.%d",DUNGEONS[id].name,DUNGEONS[id].req_lv);return;}
  g->dungeon_id=id;start_dungeon();}}

/* ---------- NPC dialogue ---------- */
#define NPC_N 6
static const char *npc_names[NPC_N]=
 {"洛阳令","商人·阿福","铁匠·阿绣","药师·青囊","城门守卫","少女·小桃"};
static const char *dlg_lines[NPC_N][3]={
 {"黄巾贼盘踞洛水之畔,商路断绝。","先去原野探探虚实,再拔掉黄巾寨。","事成之后,洛阳必有重谢。"},
 {"客官好眼光!装备药水强化石应有尽有。","打到的装备也能卖给我,价钱公道。","注意:别家职业的装备你可穿不上。"},
 {"你的武器,就该越磨越利。","强化 +5 蓝光,+10 紫光,+15 金翅。","材料齐了还能打造新装备。"},
 {"原野上有灵木药草,采集能做药材。","回合战斗先看敌情,防御能回法力。","一人进寨,药水与回复技能备好。"},
 {"黄巾寨就在原野东头。","渠帅会召唤小弟,狂暴时雷符连发。","蓄力回合记得防御或用回复技能。"},
 {"听说渠帅身上有高级技能秘籍呢!","还有元神……低概率才会现身哦。","加油,我等你凯旋!"}};
static const char *lord_lines[TOWN_N][3]={
 {"黄巾贼盘踞洛水之畔,商路断绝。","先去原野探探虚实,再拔掉黄巾寨。","事成之后,洛阳必有重谢。"},
 {"成都天府之国,蜀道却被贼人占了。","采集打造补齐装备,再战长坂坡。","本城打造工费最便宜,别错过。"},
 {"建业临江,水贼与幻影搅得不安宁。","江东水泽练兵,赤壁水寨决战。","本城商贸发达,卖装备价更高。"}};
static const char *menu_opts[NPC_N][4]={
 {"交谈/复命","查看任务","离开",NULL},
 {"商店(购买/出售)","离开",NULL,NULL},
 {"强化装备","打造装备","离开",NULL},
 {"购买药水","采集指引","离开",NULL},
 {"黄巾寨情报","前往野外","离开",NULL},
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
quest_on_talk();
  g->dlg_npc=-1;g->dlg_menu=0;return;}
 if(strcmp(opt,"采集指引")==0){toast("原野发光的草木处按 A 采集");g->dlg_npc=-1;g->dlg_menu=0;return;}
 if(strcmp(opt,"黄巾寨情报")==0){
  toast("%s:%s召唤援军·蓄力·狂暴,防御可减伤回蓝",
   DUNGEONS[g->town_id*2].name,BOSS_NAMES[g->town_id*2]);
  g->dlg_npc=-1;g->dlg_menu=0;return;}
 if(strcmp(opt,"前往野外")==0){g->dlg_npc=-1;g->dlg_menu=0;g->field_id=g->town_id*2;enter_scene(SCENE_FIELD,80);return;}
 if(strcmp(opt,"聊聊秘籍元神")==0){toast("秘籍5%·元神2%(Boss),都有保底计数");g->dlg_npc=-1;g->dlg_menu=0;return;}
 g->dlg_npc=-1;g->dlg_menu=0;}

static int dialogue_update(const Input *in){Game*g=&g_game;
 if(g->dlg_npc<0)return 0;
 g->dlg_t++;
 int tap_adv=0,tap_back=0;
 if(in->down&KEY_TOUCH){
  if(in->touch_x>=292&&in->touch_y<30)tap_back=1;
  else if(g->dlg_menu&&in->touch_y>=120)tap_adv=1;
  else if(g->dlg_menu){g->sel=(g->sel+1)%menu_count(g->dlg_npc);return 1;}
  else tap_adv=1;}
 if(!g->dlg_menu){
  if((in->down&KEY_B)||tap_back){g->dlg_npc=-1;return 1;}
  if((in->down&KEY_A)||tap_adv){
   /* first tap completes the typewriter line, second advances */
   if(g->dlg_t<40){g->dlg_t=99;return 1;}
   g->dlg_page++;g->dlg_t=0;
   if(g->dlg_page>=3){g->dlg_menu=1;g->sel=0;}}
  return 1;}
 int n=menu_count(g->dlg_npc);
 if((in->down&KEY_B)||tap_back){g->dlg_menu=0;g->dlg_page=2;g->dlg_t=99;return 1;}
 if(in->down&KEY_UP)g->sel=(g->sel+n-1)%n;
 if(in->down&KEY_DOWN)g->sel=(g->sel+1)%n;
 if((in->down&KEY_A)||tap_adv)npc_menu_action(g->dlg_npc,g->sel);
 return 1;}

/* ---------- interact points ---------- */
static int near_interact(float *out_x){Game*g=&g_game;
 if(g->scene==SCENE_FIELD){
  if(g->px<76){*out_x=48;return 2;}
  if(g->px>world_w()-84){*out_x=world_w()-56;return 3;}
  static const float gx[3]={270,570,890};
  for(int i=0;i<3;i++)if(fabsf(g->px-gx[i])<42&&g->gather_t[i]<=0){*out_x=gx[i];return 20+i;}
  if(!(g->chest_open&(1<<g->field_id))&&fabsf(g->px-1045)<44){*out_x=1045;return 30;}
 }
 return 0;}

static void do_interact(int what){Game*g=&g_game;
 if(what>=10&&what<20){g->dlg_npc=what-10;g->dlg_page=0;g->dlg_menu=0;g->dlg_t=0;g->moving=0;return;}
 if(what==1){g->field_id=g->town_id*2;enter_scene(SCENE_FIELD,80);return;}
 if(what==3){g->dungeon_id=g->field_id;start_dungeon();return;}
 if(what==2){enter_scene(SCENE_TOWN,110);return;}
 if(what>=20&&what<23){int i=what-20;g->gather_t[i]=1800;
  /* point types match sub-jobs: 药草灵木(采药) 矿脉铁矿(采矿) 兽迹兽皮 */
  static const int gather_mat[3]={1,0,2};
  static const int gather_job[3]={0,1,0};
  int mi=gather_mat[i],job=gather_job[i];
  int y=2+g->sub_lv[job]/3+g->field_id/2;g->mats[mi]+=y;subjob_gain(job,5);
  char buf[64];snprintf(buf,sizeof(buf),"采集 %s +%d",MAT_NAMES[mi],y);
  if(rnd(100)<18){g->mats[4]++;
   snprintf(buf,sizeof(buf),"采集 %s +%d 强化石+1",MAT_NAMES[mi],y);}
  add_float(g->px,GROUND_Y-92,buf,C_TEAL,0);
  burst(g->px,GROUND_Y-26,24,C_GREEN,2.2f);sfx_play(SFX_PICKUP);
  quest_on_gather();return;}
 if(what==30){g->chest_open|=(1<<g->field_id);
  int gold=500+g->field_id*250;g->gold+=gold;g->mats[3]+=2;g->mats[4]+=2;
  toast("%s宝箱:金币+%d 玉石+2 强化石+2",FIELDS[g->field_id].name,gold);
  burst(g->px,GROUND_Y-44,48,C_GOLD,3.4f);sfx_play(SFX_COIN);save_game();return;}}

/* ---------- main-city click hub (no movement in town) ---------- */
#define HUB_N 8
#define HUB_Y0 64
#define HUB_RH 19
static const char *hub_desc[HUB_N]=
 {"主线任务","商店买卖","强化·打造","药水补给","情报·野外","秘籍·元神","去野外打怪","三城六副本"};
static const int hub_icon[HUB_N]={6,11,16,5,13,8,14,3};
static const char *hub_label(int i){
 Game*g=&g_game;
 if(i==0)return g->town_id==0?"洛阳令":g->town_id==1?"成都令":"建业令";
 if(i<6)return npc_names[i];
 return i==6?"城门·前往野外":"世界地图";}
static void hub_activate(int i){Game*g=&g_game;
 sfx_play(SFX_UI);
 if(i<6){g->dlg_npc=i;g->dlg_page=0;g->dlg_menu=0;g->dlg_t=0;g->moving=0;}
 else if(i==6){g->field_id=g->town_id*2;enter_scene(SCENE_FIELD,80);}
 else{g->panel=8;g->sel=0;}}
static void hub_update(const Input *in){Game*g=&g_game;
 if(in->down&KEY_UP)g->hub_sel=(g->hub_sel+HUB_N-1)%HUB_N;
 if(in->down&KEY_DOWN)g->hub_sel=(g->hub_sel+1)%HUB_N;
 if(in->down&KEY_TOUCH){
  int tx=in->touch_x,ty=in->touch_y;
  if(tx>=14&&tx<306&&ty>=HUB_Y0-3&&ty<HUB_Y0+HUB_N*HUB_RH){
   int i=(ty-(HUB_Y0-3))/HUB_RH;
   if(i>=0&&i<HUB_N){g->hub_sel=i;hub_activate(i);return;}}}
 if(in->down&KEY_A)hub_activate(g->hub_sel);}
void hub_draw_bottom(void){Game*g=&g_game;char buf[110];
 fb_rect_a(fbB,BW,BH,4,28,BW-8,BH-32,C_PANEL,238);
 fb_frame(fbB,BW,BH,4,28,BW-8,BH-32,RGB(150,112,52));
 snprintf(buf,sizeof(buf),"%s主城 · %s Lv.%d",TOWNS[g->town_id].name,
  CLS_NAMES[g->cls],g->level);
 text_shadow(fbB,BW,BH,12,36,buf,C_GOLD);
 text_shadow(fbB,BW,BH,214,36,"点击/↑↓ A进入",C_TEAL);
 snprintf(buf,sizeof(buf),"%s:%s",quest_title(),quest_desc());
 text_shadow(fbB,BW,BH,12,50,buf,C_WHITE);
 for(int i=0;i<HUB_N;i++){int y=HUB_Y0+i*HUB_RH;
  if(i==g->hub_sel){fb_rect_a(fbB,BW,BH,14,y-3,292,HUB_RH-1,C_PANEL2,240);
   fb_frame(fbB,BW,BH,14,y-3,292,HUB_RH-1,C_GOLD);}
  draw_cmd_icon(1,20,y-1,16,hub_icon[i],i==g->hub_sel);
  text_shadow(fbB,BW,BH,44,y+1,hub_label(i),i==g->hub_sel?C_GOLD:C_WHITE);
  text_shadow(fbB,BW,BH,196,y+1,hub_desc[i],C_GRAY);}
 static const char *town_bonus[TOWN_N]=
  {"洛阳特色:强化费用-20%","成都特色:打造工费-25%","建业特色:出售+25% 购物-10%"};
 text_center(fbB,BW,BH,160,220,town_bonus[g->town_id],C_TEAL);}

/* ---------- update: hub (town) / walk+encounter (field) ---------- */
static void update_world(const Input *in){Game*g=&g_game;
 if(g->toast_t>0)g->toast_t--;
 if(g->loot_t>0)g->loot_t--;
 for(int i=0;i<3;i++)if(g->gather_t[i]>0)g->gather_t[i]--;
 if(g->settlement){
  if(in->down&KEY_A){g->settlement=0;enter_scene(SCENE_TOWN,200);}
  return;}
 if(g->scene==SCENE_TOWN){ /* hub: menu only, hero never walks */
  g->moving=0;g->px=512;g->cam_x=312;g->cam_f=312;
  hub_update(in);
  if(g->pet_id>=0){g->pet_x+=(462-g->pet_x)*0.09f;
   g->pet_y+=((GROUND_Y-48+((g->frame/16)%2?3:-3))-g->pet_y)*0.09f;}
  for(int i=g->part_n-1;i>=0;i--){Part*p=&g->parts[i];
   p->x+=p->vx;p->y+=p->vy;p->vy+=0.05f;
   if(--p->life<=0)g->parts[i]=g->parts[--g->part_n];}
  for(int i=g->float_n-1;i>=0;i--){g->floats[i].y-=0.72f;
   if(--g->floats[i].life<=0)g->floats[i]=g->floats[--g->float_n];}
  if(g->shake>0)g->shake--;
  if(g->frame%8==0&&g->part_n<205){Part*p=&g->parts[g->part_n++];
   p->x=g->cam_x+rnd(TW);p->y=-4;p->vx=-0.32f;p->vy=0.6f;
   p->life=p->max=180;p->size=2;p->col=ambient_col();}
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
  m->t++;if(m->cool>0)m->cool--;
  if(m->t%170==0)m->dir=-m->dir;
  m->x+=m->dir*(m->elite?0.2f:0.32f);
  if(m->x<70)m->dir=1;if(m->x>world_w()-70)m->dir=-1;
  if(m->cool<=0&&fabsf(m->x-g->px)<36){
   int type=m->type;
   g->battle_marker=i;g->battle_elite=m->elite;
   /* push hero back so fleeing does not instantly re-trigger */
   g->px=m->x+(g->px<m->x?-52:52);
   battle_start(0,type);return;}}
 if(g->scene==SCENE_FIELD&&g->marker_n<5){
  if(++g->field_respawn_t>420){g->field_respawn_t=0;
   spawn_marker(FIELD_ENEMIES[g->field_id][rnd(4)],
    g->px<600?980:320);
   if(rnd(100)<16&&g->marker_n>0)g->markers[g->marker_n-1].elite=1;}}
 /* pet follows */
 if(g->pet_id>=0){
  float tx=g->px-g->facing*42,ty=GROUND_Y-48+((g->frame/16)%2?3:-3);
  g->pet_x+=(tx-g->pet_x)*0.09f;g->pet_y+=(ty-g->pet_y)*0.09f;}
 if(g->moving&&g->frame%6==0&&g->part_n<210){Part*p=&g->parts[g->part_n++];
  p->x=g->px-g->facing*10;p->y=GROUND_Y-2;p->vx=-g->facing*0.5f;p->vy=-0.4f;
  p->life=p->max=26;p->size=2;p->col=RGB(210,190,150);}
 if(g->pet_id>=0&&g->frame%10==0&&g->part_n<210){Part*p=&g->parts[g->part_n++];
  p->x=g->pet_x;p->y=g->pet_y+16;p->vx=0;p->vy=0.3f;
  p->life=p->max=34;p->size=1;p->col=C_GOLD;}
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
  p->col=ambient_col();}
 float tgt=g->px-200+g->facing*16;
 int maxcam=world_w()>TW?world_w()-TW:0;
 if(tgt<0)tgt=0;if(tgt>maxcam)tgt=maxcam;
 g->cam_f+=(tgt-g->cam_f)*0.16f;
 if(fabsf(tgt-g->cam_f)<0.5f)g->cam_f=tgt;
 g->cam_x=(int)(g->cam_f+0.5f);
}

/* ---------- draw ---------- */
static Spr *marker_spr(int type){return enemy_def_spr(type);}

void world_update_draw(const Input *in){Game*g=&g_game;
 if(g->battle){battle_update_draw(in);return;}
 if(g->panel)panels_update(in);
 else if(g->dlg_npc>=0)dialogue_update(in);
 else if(!panels_update(in))update_world(in);
 int bgw=1024;Pix*bg=cur_bg(&bgw);
 int cam=clampi(g->cam_x,0,world_w()>TW?world_w()-TW:0);
 render_draw_bg(bg,bgw,240,cam);
 if(g->scene==SCENE_TOWN)draw_petals(g->frame,cam);
 float ix=0;int what=near_interact(&ix);
 /* gate signs */
 struct{float x;const char*n;Pix c;} signs[3];int sign_n=0;
 if(g->scene==SCENE_FIELD){
  signs[sign_n++]=(typeof(signs[0])){48,"回城镇",C_TEAL};
  signs[sign_n++]=(typeof(signs[0])){(float)world_w()-56,"副本入口",C_RED};}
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
  if(!(g->chest_open&(1<<g->field_id))){int sx=1045-cam;
   if(sx>-50&&sx<TW+50){
    fb_rect(fbT,TW,TH,sx-19,GROUND_Y-21,38,21,RGB(120,76,36));
    fb_frame(fbT,TW,TH,sx-19,GROUND_Y-21,38,21,C_GOLD);
    fb_circle_a(fbT,TW,TH,sx,GROUND_Y-11,5,C_GOLD,255);
    draw_name_pill(sx,GROUND_Y-48,"野外宝箱",C_GOLD);}}}
 /* hub backdrop: NPCs flank the hero; hub cursor highlights one */
 if(g->scene==SCENE_TOWN){
  static const int slot_x[NPC_N]={34,82,130,270,318,366};
  for(int i=0;i<NPC_N;i++){int sx=slot_x[i];
   int on=(g->hub_sel==i&&g->dlg_npc<0&&!g->panel);
   render_draw_shadow(sx,GROUND_Y+3,20,4,115);
   if(on)fb_ellipse_a(fbT,TW,TH,sx,GROUND_Y+2,26+((g->frame/10)%3)*2,6,C_GOLD,120);
   int bob=(g->frame/18+i)%2?0:-1;
   render_draw_sprite(&g_assets.npc5[i],sx,GROUND_Y+bob,on?76:72,sx>200);
   if(on){draw_name_pill(sx,GROUND_Y-96,hub_label(i),C_GOLD);
    for(int k=0;k<4;k++){float a=g->frame*0.08f+k*1.57f;
     fb_circle_a(fbT,TW,TH,sx+(int)(cosf(a)*30),
      GROUND_Y-42+(int)(sinf(a)*34),2,C_GOLD,220);}}}}
 /* enemy markers with encounter ring */
 for(int i=0;i<g->marker_n;i++){Marker*m=&g->markers[i];
  int sx=(int)m->x-cam;if(sx<-80||sx>TW+80)continue;
  int h=ENEMY_DEFS[clampi(m->type,0,ENEMY_DEF_N-1)].h*7/10;
  render_draw_shadow(sx,GROUND_Y+3,h/3,5,120);
  fb_ellipse_a(fbT,TW,TH,sx,GROUND_Y+2,26+((g->frame/10)%3)*2,6,
   m->elite?C_GOLD:C_RED,m->elite?150:90);
  if(m->elite)fb_circle_a(fbT,TW,TH,sx,GROUND_Y-h/2,h/2+6,C_GOLD,30);
  render_draw_sprite(marker_spr(m->type),sx,
   GROUND_Y+((g->frame/16+i)%2?0:-1),h,m->dir<0);
  if(fabsf(m->x-g->px)<170){
   char nb[48];int def=clampi(m->type,0,ENEMY_DEF_N-1);
   if(def==2||def==8||def==10||def==11)
    snprintf(nb,sizeof(nb),"%s%s",m->elite?"精英·":"",ENEMY_DEFS[def].name);
   else snprintf(nb,sizeof(nb),"%s%s%s",m->elite?"精英·":"",
    field_prefix[g->field_id],ENEMY_DEFS[def].name);
   draw_name_pill(sx,GROUND_Y-h-22,nb,
    m->elite?C_GOLD:(ENEMY_DEFS[def].arch==3?C_RED:C_WHITE));}}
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
 Spr*hero=hero_spr(g->moving?1+((int)(g->walk_dist/14)%2):0);
 int idle_bob=g->moving?0:((g->frame/22)%2?-1:0);
 render_draw_sprite(hero,px,GROUND_Y+idle_bob,HERO_H,g->facing<0);
 if(g->scene==SCENE_TOWN)draw_name_pill(px,GROUND_Y-96,CLS_NAMES[g->cls],C_GOLD);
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
const char *label=loc_name();
 draw_name_pill(44,54,label,C_GOLD);
 if(what&&g->dlg_npc<0&&!g->panel&&g->frame%60<46){
  const char *hint=(what>=20&&what<23)?"A 采集":
   (what==30?"A 开宝箱":(what>=10?"A 对话":"A 进入"));
  if(what<10||what>=20)draw_name_pill(px,GROUND_Y-98,hint,C_GOLD);}
 /* dialogue box: parchment + ink */
 if(g->dlg_npc>=0&&!g->panel){int i=g->dlg_npc;
  fb_panel(fbT,TW,TH,24,156,352,76);
  draw_name_pill(78,164,i==0?(g->town_id==0?"洛阳令":g->town_id==1?"成都令":"建业令"):npc_names[i],C_GOLD);
  if(!g->dlg_menu){
   const char *line=i==0?lord_lines[g->town_id][clampi(g->dlg_page,0,2)]
                        :dlg_lines[i][clampi(g->dlg_page,0,2)];
   /* typewriter reveal, UTF-8 safe */
   char shown[96];int chars=g->dlg_t/2,bi=0;
   for(const unsigned char *q=(const unsigned char*)line;*q&&chars>0;){
    int len=(*q<0x80)?1:((*q&0xE0)==0xC0?2:3);
    for(int k=0;k<len&&bi<92;k++)shown[bi++]=q[k];
    q+=len;chars--;}
   shown[bi]=0;
   text_shadow(fbT,TW,TH,40,188,shown,C_WHITE);
   text_shadow(fbT,TW,TH,238,214,"A/点击下屏继续 B返回",C_GRAY);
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
  {char tb[48];snprintf(tb,sizeof(tb),"%s通关!",DUNGEONS[g->dungeon_id].name);text_big(fbT,TW,TH,200,54,tb,C_GOLD,2);}
  char buf[80];
  snprintf(buf,sizeof(buf),"评级 %s  战斗受击 %d 次",
   g->settlement==1?"S":(g->settlement==2?"A":"B"),g->dungeon_hits);
  text_center(fbT,TW,TH,200,96,buf,C_WHITE);
  snprintf(buf,sizeof(buf),"Boss击杀 %d · 元神%s",g->boss_kills,
   g->pet_id>=0?"已获得":"未获得");
  text_center(fbT,TW,TH,200,116,buf,C_TEAL);
  text_center(fbT,TW,TH,200,136,"秘籍与元神保底进度见任务页",C_PURPLE);
  {char rb[48];snprintf(rb,sizeof(rb),"按 A 回%s",TOWNS[g->town_id].name);
   if(g->frame%60<44)text_center(fbT,TW,TH,200,160,rb,C_GOLD);}}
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
 case 10:case 11:case 12:case 13: /* title class select per class */
  g->scene=SCENE_TITLE;g->title_mode=1;g->title_sel=which-10;break;
 case 14:case 15:case 16:case 17: /* skill panel per class */
  new_game_class(which-14);enter_scene(SCENE_TOWN,200);
  g->tab=2;g->panel=2;g->sel=6;g->manual[6]=1;g->toast_t=0;break;
 case 18:new_game_class(1);enter_scene(SCENE_TOWN,200);
  g->hub_sel=2;g->toast_t=0;break; /* 豪杰 hub */
 case 19:new_game_class(1);enter_scene(SCENE_FIELD,520);
  g->toast_t=0;battle_debug(0);break; /* 豪杰 battle */
 case 20:new_game_class(2);enter_scene(SCENE_TOWN,200);
  g->tab=1;g->panel=1;g->sel=0;g->toast_t=0;break; /* 阴阳师 equip */
 case 21:new_game_class(3);enter_scene(SCENE_TOWN,200);
  g->hub_sel=0;g->toast_t=0;break; /* 仙术士 hub */
 case 22:new_game_class(2);enter_scene(SCENE_TOWN,200);
  g->hub_sel=1;g->toast_t=0;break; /* 阴阳师 hub */
 case 23:new_game_class(0);enter_scene(SCENE_FIELD,520);
  g->toast_t=0;battle_debug(0);break; /* 剑客 battle */
 case 24:new_game_class(2);enter_scene(SCENE_FIELD,520);
  g->pet_id=1;g->toast_t=0;battle_debug(0);break; /* 阴阳师 battle */
 case 25:new_game_class(3);enter_scene(SCENE_FIELD,520);
  g->pet_id=3;g->toast_t=0;battle_debug(0);break; /* 仙术士 battle */
 case 26:new_game_class(1);enter_scene(SCENE_TOWN,200);
  g->level=26;g->panel=8;g->sel=11;g->toast_t=0;break; /* world map */
 case 27:new_game_class(3);enter_scene(SCENE_TOWN,200);
  g->panel=4;g->shop_tab=0;g->sel=4;g->dlg_npc=1;g->toast_t=0;break; /* shop */
 case 28:new_game_class(1);enter_scene(SCENE_TOWN,200);
  g->tab=3;g->panel=3;g->sel=0;g->toast_t=0;break; /* bag */
 case 29:new_game_class(2);enter_scene(SCENE_TOWN,200);
  g->tab=4;g->panel=7;g->pet_id=0;g->daily_kill=10;g->toast_t=0;break; /* quest */
 case 30:new_game_class(0);enter_scene(SCENE_TOWN,200);
  g->dlg_npc=0;g->dlg_page=0;g->dlg_menu=0;g->dlg_t=99;g->toast_t=0;break;
 case 31:new_game_class(1);enter_scene(SCENE_FIELD,360);
  g->pet_id=2;g->toast_t=0;break; /* field walk + elite golem ahead */
 case 32:new_game_class(0);enter_scene(SCENE_DUNGEON,90);
  g->settlement=1;g->dungeon_hits=2;g->boss_kills=1;g->pet_id=0;
  g->toast_t=0;break; /* settlement */
 case 33:new_game_class(1);enter_scene(SCENE_FIELD,520);
  g->toast_t=0;battle_debug_anim(10);break; /* 豪杰 slash anim */
 case 34:new_game_class(2);enter_scene(SCENE_FIELD,520);
  g->toast_t=0;battle_debug_anim(11);break; /* 阴阳师 AoE cast */
 case 35:new_game_class(3);enter_scene(SCENE_FIELD,520);
  g->toast_t=0;battle_debug_anim(12);break; /* 仙术士 heal */
 case 36:case 37:case 38:case 39:case 40:case 41: /* boss per dungeon */
  {int d=which-36;new_game_class(d%4);g->level=18+d*7;recalc_max(1);
   g->dungeon_id=d;g->pet_id=d%4;enter_scene(SCENE_DUNGEON,90);
   g->toast_t=0;battle_debug(2);break;}
 case 42:case 43:case 44:case 45:case 46:case 47: /* field per location */
  {int f=which-42;new_game_class(f%4);g->level=18+f*6;recalc_max(1);
   g->field_id=f;g->dungeon_id=f;g->pet_id=f%4;
   enter_scene(SCENE_FIELD,520);g->toast_t=0;break;}
 case 48:case 49:case 50: /* town hub per city */
  {int t=which-48;new_game_class(t%4);g->level=26;recalc_max(1);
   g->town_id=t;enter_scene(SCENE_TOWN,200);g->toast_t=0;break;}
 case 51:new_game_class(2);g->level=36;recalc_max(1);g->dungeon_id=3;
  g->pet_id=1;enter_scene(SCENE_DUNGEON,90);g->wave=2;g->toast_t=0;
  battle_start(1,0);break; /* 赤壁水寨第二波 */
 case 52:new_game_class(3);g->level=52;recalc_max(1);g->dungeon_id=5;
  g->pet_id=3;enter_scene(SCENE_DUNGEON,90);g->toast_t=0;
  battle_debug(2);battle_debug_charge();break;
 case 53:g->scene=SCENE_TITLE;g->title_mode=2;g->title_sel=1;
  g->save_exists=1;break; /* overwrite confirmation */
 case 54:case 55:case 56:case 57:case 58:case 59:case 60:
  {int n=which-54;new_game_class(0);g->level=20;recalc_max(1);
   g->field_id=3;g->dungeon_id=0;
   enter_scene(n==3||n==4?SCENE_DUNGEON:SCENE_FIELD,520);
   g->toast_t=0;battle_debug_layout(n);break;} /* formation layout */
 default:g->scene=SCENE_TITLE;break;}}
void game_debug_class_check(void){
 for(int c=0;c<4;c++){new_game_class(c);Game*g=&g_game;
  Item other=make_item((c+1)%4,0,2,99);char rs[64];
  int own_ok=can_equip(&g->equip[0],rs,sizeof(rs));
  int other_ok=can_equip(&other,rs,sizeof(rs));
  printf("CLASSCHECK cls=%d %s weapon=%s skill0=%s skill4=%s skill11=%s "
   "own_equip=%d other_equip=%d(%s) hero_ok=%d portrait_ok=%d weapon_icon_ok=%d "
   "hpmax=%d mpmax=%d patk=%d\n",
   c,CLS_NAMES[c],g->equip[0].name,skill_def(0)->name,skill_def(4)->name,
   skill_def(11)->name,own_ok,other_ok,rs,g_assets.hero_ok[c],
   g_assets.portrait_ok[c],g_assets.weapon_icon_ok[c],
   g->hpmax,g->mpmax,patk());}
 new_game_class(0);}
#endif

#ifdef HOST_PREVIEW
/* Host simulation: class identity, equipment wall, save roundtrip,
 * travel gates, chest bitmask, set bonus. Returns failure count. */
int game_selftest(void){
 int fail=0;Game*g=&g_game;
 #define CHECK(cond,name) do{printf("SELFTEST %s %s\n",(cond)?"ok":"FAIL",name);\
  if(!(cond))fail++;}while(0)
 static const char *weapon_kw[4]={"长剑","斧","羽扇","法杖"};
 for(int c=0;c<4;c++){
  new_game_class(c);char nm[80],rs[64];
  snprintf(nm,sizeof(nm),"cls%d weapon %s",c,g->equip[0].name);
  CHECK(strstr(g->equip[0].name,weapon_kw[c])!=NULL,nm);
  g->level=60; /* isolate class wall from level wall */
  int wall=1,names_ok=1;
  for(int slot=0;slot<SLOT_N;slot++)for(int q=0;q<QUAL_N;q++){
   Item own=make_item(c,slot,q,60),other=make_item((c+1)%4,slot,q,60);
   if(!can_equip(&own,rs,sizeof(rs)))wall=0;
   if(can_equip(&other,rs,sizeof(rs)))wall=0;
   if(slot==0&&!strstr(own.name,weapon_kw[c]))names_ok=0;}
  snprintf(nm,sizeof(nm),"cls%d equip wall all slots/qualities",c);
  CHECK(wall,nm);
  snprintf(nm,sizeof(nm),"cls%d weapon names all qualities",c);
  CHECK(names_ok,nm);
  int skills_ok=1;
  for(int i=0;i<SKILL_N;i++)for(int j=i+1;j<SKILL_N;j++)
   if(strcmp(skill_def_cls(c,i)->name,skill_def_cls(c,j)->name)==0)
    skills_ok=0;
  snprintf(nm,sizeof(nm),"cls%d 12 distinct skills, heal learned",c);
  CHECK(skills_ok&&g->skill_lv[0]>0&&g->skill_lv[4]>0,nm);
  CHECK(g_assets.hero_ok[c]&&g_assets.portrait_ok[c]&&
   g_assets.weapon_icon_ok[c],"class art present");}
 /* save roundtrip preserves identity + progress */
 new_game_class(2);g->level=21;g->gold=4321;g->pet_id=2;
 g->quest_stage=6;g->chest_open=(1<<0)|(1<<3);g->town_id=1;
 g->dungeon_clears[0]=3;g->skill_lv[6]=2;
 CHECK(save_game(),"save writes");
 new_game_class(0);
 CHECK(load_game()&&g->cls==2&&g->level==21&&g->gold==4321&&
  g->pet_id==2&&g->quest_stage==6&&g->chest_open==9&&
  g->dungeon_clears[0]==3&&g->skill_lv[6]==2,"save roundtrip");
 /* travel gates */
 new_game_class(0);enter_scene(SCENE_TOWN,200);
 travel_to(0,1);CHECK(g->town_id==0,"town gate Lv12 blocks Lv10");
 travel_to(2,5);CHECK(g->scene==SCENE_TOWN,"dungeon gate Lv50 blocks");
 g->level=30;travel_to(0,2);
 CHECK(g->town_id==2&&g->scene==SCENE_TOWN,"travel Jianye at Lv30");
 /* set bonus */
 new_game_class(0);
 for(int i=0;i<4;i++)g->equip[i]=make_item(0,i,3,60);
 CHECK(set_bonus_count()>=4,"set bonus count");
 /* quest chain sanity: talk advances stage 0 */
 new_game_class(0);quest_on_talk();
 CHECK(g->quest_stage==1,"quest talk advance");
 /* class selection: existing save needs overwrite confirm */
 new_game_class(0);g->scene=SCENE_TITLE;g->save_exists=1;
 g->title_mode=1;g->title_sel=1;
 {Input in;memset(&in,0,sizeof(in));in.down=KEY_A;
  title_update_draw(&in);
  CHECK(g->title_mode==2&&g->cls==0,"class pick asks overwrite first");
  in.down=KEY_B;title_update_draw(&in);
  CHECK(g->title_mode==1&&g->cls==0,"overwrite cancel keeps save");
  in.down=KEY_A;title_update_draw(&in);
  in.down=KEY_A;title_update_draw(&in);
  CHECK(g->cls==1&&g->scene==SCENE_TOWN,"overwrite confirm starts cls1");}
 printf("SELFTEST game %s (%d fails)\n",fail?"FAIL":"PASS",fail);
 return fail;
 #undef CHECK
}
#endif
