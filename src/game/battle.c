/* 《小小英杰》回合制战斗: solo protagonist of chosen class
 * （剑客/豪杰/阴阳师/仙术士， sprite+weapon+skills bound to cls)
 * + 元神 pet assist vs 敌群.
 * One command per round from the bottom screen
 * (攻击/技能/道具/防御/逃跑), then actions execute by speed:
 * 元神, hero, enemies. Balance (DeepSeek review adopted):
 * enemy damage must actually threaten the solo hero, AoE pays
 * 70% per target, normal attack refunds MP, defend is a real
 * stance (65% reduction + MP + next-skill bonus), boss telegraphs
 * a charged 雷符 one round ahead so 防御/铁壁剑幕 matter. */
#include <3ds.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
#include "game.h"
#include "../engine/fb.h"
#include "../engine/text.h"
#include "../engine/render.h"
#include "../engine/audio.h"

#define BE_MAX 4
typedef struct{int def,boss,hp,maxhp,atk,spd,lv,flash,dead_t,charging,elite,kx,vuln,shield,aux;} BE;
typedef struct{int actor; /*0 hero 1 pet 2+i enemy*/
 int cmd; /*0 atk 1 skill 2 item 3 defend 4 flee*/ int skill,target,spd;} Act;
static BE be[BE_MAX];static int be_n;
static Act queue[8];static int q_n,q_i;
static int phase; /*0 intro 1 cmd 2 target 3 skillmenu 4 itemmenu 5 exec 6 win 7 lose 8 flee*/
static int sel,tgt_sel,anim_t,msg_t,round_no,shake_b;
static char msg[96];
static Act hero_cmd;
static int hero_def,boss_phase,summoned,buff_turns,def_bonus,hero_pose_t,hero_hurt_t;
static int hero_dot_t,hero_dot_dmg,hero_dot_kind; /* 3毒 4燃 */
static int boss_cd,boss_used; /* per-dungeon boss skill pacing */
static int hero_slow; /* 水贼拖拽: hero acts late next round */
/* actor animation: who is lunging/casting right now, and how.
 * kind 0 slash 1 cast 2 heal/buff 3 defend/item 4 enemy 5 pet */
static int anim_actor,anim_kind,anim_t2,anim_tx,anim_ty,anim_col_i,anim_fx,anim_fy,anim_spec;
static int revenge; /* defeat buff: +15% damage next battle */
static void set_anim(int actor,int kind,int tx,int col_i){
 anim_actor=actor;anim_kind=kind;anim_t2=34;anim_tx=tx;anim_ty=150;
 anim_fy=140;anim_col_i=col_i;}
static Pix anim_col(void){switch(anim_col_i){
 case 1:return C_PURPLE;case 2:return C_GOLD;case 3:return C_GREEN;
 case 4:return C_ORANGE;case 5:return C_RED;case 6:return C_BLUE;
 case 7:return C_TEAL;default:return C_CYAN;}}
/* skill element colour per class: 雷紫 火橙 冰青 剑气金 圣光白金 */
static const int SKILL_COL[4][SKILL_N]={
 {0,2,7,2,3,7,1,2,2,3,2,2},
 {4,4,7,4,3,5,4,2,5,3,2,2},
 {7,4,7,0,6,2,1,4,4,3,1,2},
 {2,1,3,0,3,7,1,4,7,3,1,2}};
static const char *be_prefix[6]={"黄巾","虎牢","长坂","赤壁","定军","五丈原"};
static const char *field_prefix_b[6]={"黄巾","嵩山","蜀道","锦官","江东","赤壁"};
static char be_name_buf[40];
static const char *be_name_e(const BE *e){
 if(e->boss)return BOSS_NAMES[g_game.dungeon_id];
 int def=clampi(e->def,0,ENEMY_DEF_N-1);
 if(def==2||def==8||def==10||def==11)return ENEMY_DEFS[def].name;
 snprintf(be_name_buf,sizeof(be_name_buf),"%s%s",
  g_game.battle_kind==0?field_prefix_b[g_game.field_id]
                       :be_prefix[g_game.dungeon_id],
  ENEMY_DEFS[def].name);
 return be_name_buf;}
static const char *be_label(int i){static char lb[48];
 if(be[i].elite){snprintf(lb,sizeof(lb),"精英·%s",be_name_e(&be[i]));return lb;}
 return be_name_e(&be[i]);}
static const char *cmd_names[5]={"攻击","技能","道具","防御","逃跑"};
static const int cmd_icons[5]={ICON_V4_ATTACK,ICON_V4_SKILL,
 ICON_V4_ITEM,ICON_V4_DEFEND,ICON_V4_FLEE};

int battle_active(void){return g_game.battle;}
static void set_msg(const char *s){snprintf(msg,sizeof(msg),"%s",s);msg_t=115;}
static int alive_enemies(void){int n=0;for(int i=0;i<be_n;i++)if(be[i].hp>0)n++;return n;}
static int first_alive(void){for(int i=0;i<be_n;i++)if(be[i].hp>0)return i;return 0;}
static int skill_aoe(int idx){return idx==2||idx==3||idx==6||idx==7;}
static int skill_self(int idx){return idx==4||idx==5||idx==9||idx==11;}

static void add_be(int def,int lvbonus){ /* def -1 = dungeon boss */
 if(be_n>=BE_MAX)return;BE*e=&be[be_n++];memset(e,0,sizeof(*e));
 int loc=g_game.battle_kind==0?FIELDS[g_game.field_id].req_lv:DUNGEONS[g_game.dungeon_id].req_lv;
 int lv=(loc>g_game.level?loc:g_game.level)+lvbonus;e->lv=lv;
 if(def<0){e->boss=1;e->def=BOSS_GUARD[g_game.dungeon_id];
  e->maxhp=e->hp=1750+lv*105;e->atk=38+lv;e->spd=50;
  if(g_game.dungeon_id==1)e->shield=2; /* 华雄重甲格挡 */
  return;}
 e->def=clampi(def,0,ENEMY_DEF_N-1);
 const EnemyDef*d=&ENEMY_DEFS[e->def];
 int base_hp,base_atk;
 switch(d->arch){case 1:base_hp=170+lv*15;base_atk=23+lv;break;
  case 2:base_hp=150+lv*14;base_atk=22+lv;break;
  case 3:base_hp=200+lv*17;base_atk=24+lv;break;
  default:base_hp=200+lv*17;base_atk=24+lv;break;}
 e->maxhp=e->hp=base_hp*d->hp_pct/100;
 e->atk=base_atk*d->atk_pct/100;e->spd=d->spd;
 if(d->spec==6)e->shield=1; /* 盾甲兵:格挡首击 */ }

void battle_start(int kind,int marker_type){
 Game*g=&g_game;g->battle=1;g->battle_kind=kind;be_n=0;round_no=1;
 hero_def=0;boss_phase=0;summoned=0;q_n=q_i=0;
 hero_dot_t=0;boss_cd=0;boss_used=0;anim_spec=0;hero_slow=0;
 buff_turns=0;def_bonus=0;hero_pose_t=0;hero_hurt_t=0;anim_t2=0;anim_actor=-9;
 if(kind==2){add_be(-1,4);add_be(BOSS_GUARD[g->dungeon_id],1);}
 else if(kind==1){
  int w=g->wave<=1?0:1;
  for(int i=0;i<3;i++)add_be(DUNGEON_WAVES[g->dungeon_id][w][i],w+i/2);}
 else{add_be(marker_type,0);
  if(g->battle_elite&&be_n>0){be[0].elite=1;
   be[0].maxhp=be[0].hp=be[0].hp*9/5;be[0].atk+=6;be[0].spd+=8;}
  if(rnd(100)<55)add_be(FIELD_ENEMIES[g->field_id][rnd(4)],0);
  if(rnd(100)<20)add_be(FIELD_ENEMIES[g->field_id][rnd(4)],0);}
 phase=0;anim_t=50;sel=0;
 g->part_n=g->float_n=g->ring_n=g->bolt_n=0;
 music_play(kind==0?MUS_FIELD:MUS_DUN_ID(g->dungeon_id)); /* dungeon wave+boss: per-dungeon track */
 if(kind==2)sfx_play(SFX_BOSS);
 {char mb[80];
  if(kind==2)snprintf(mb,sizeof(mb),"%s拦住去路!",BOSS_NAMES[g->dungeon_id]);
  else if(kind==0&&g->battle_elite)snprintf(mb,sizeof(mb),"精英敌人出现!掉落更丰厚");
  else snprintf(mb,sizeof(mb),"遭遇敌人!");
  set_msg(mb);}}

static void end_battle(int result){ /*0 win 1 flee 2 lose*/
 Game*g=&g_game;g->battle=0;g->part_n=g->float_n=0;
 /* field marker bookkeeping: a win removes ONLY the encountered
  * marker (the field used to be wiped clean); fleeing puts it on
  * cooldown so it cannot instantly re-trigger. */
 if(g->battle_kind==0&&g->battle_marker>=0&&g->battle_marker<g->marker_n){
  if(result==0)g->markers[g->battle_marker]=g->markers[--g->marker_n];
  else if(result==1)g->markers[g->battle_marker].cool=360;}
 g->battle_marker=-1;g->battle_elite=0;
 if(result==2){revenge=1;int loss=g->gold/20;g->gold-=loss;
  g->hp=g->hpmax/2;g->mp=g->mpmax;
  toast("力竭倒下……回%s休整,复仇之心:下战伤害+15%%",TOWNS[g->town_id].name);(void)loss;
  enter_scene(SCENE_TOWN,200);save_game();return;}
 if(result==1){toast("成功撤退");return;}
 revenge=0; /* victory spends the revenge buff */
 if(g->battle_kind==1){
  if(g->wave>=2){g->wave=3;g->boss_spawned=1;
   toast("副本深处,%s就在前方!",BOSS_NAMES[g->dungeon_id]);battle_start(2,4);return;}
  g->wave=2;toast("第一波肃清,第二波守军杀到!");battle_start(1,0);return;}
 if(g->battle_kind==2){
  g->boss_clears++;g->dungeon_clears[g->dungeon_id]++;g->daily_dungeon++;quest_on_dungeon_clear(g->dungeon_id);
  
  int rating=g->dungeon_hits<=3?0:(g->dungeon_hits<=8?1:2);
  g->settlement=rating+1;music_play(MUS_TOWN_ID(g->town_id));save_game();return;}
 save_game();}

static void rewards(void){
 Game*g=&g_game;int expv=0,gold=0;
 int first_clear=g->battle_kind==2&&g->dungeon_clears[g->dungeon_id]==0;
 for(int i=0;i<be_n;i++){BE*e=&be[i];
  int tank=ENEMY_DEFS[clampi(e->def,0,ENEMY_DEF_N-1)].arch==3;
  expv+=e->boss?900:(tank?260:70+rnd(40));
  gold+=e->boss?600+rnd(300):(tank?120+rnd(80):24+rnd(36));
  g->kills_total++;quest_on_kill(e->boss);
  if(e->boss||rnd(100)<46){
   int mi=(e->def==2||e->def==8||e->def==11)?2:
          (e->def==1||e->def==6||e->def==10)?1:0;
   g->mats[mi]++;}
  if(e->boss||tank||e->elite||rnd(100)<38){
   Item it=gen_drop(e->boss,tank||e->elite);
   if(g->bag_n<BAG_N){g->bag[g->bag_n++]=it;g->loot=it;g->loot_t=300;}}
  if(e->boss){g->mats[4]+=2;g->mats[3]++;g->boss_kills++;
   g->manual_pity++;g->pet_pity++;
   if(first_clear){gold+=800;g->mats[4]+=3;g->mats[3]+=2;
    toast("首通%s!额外金币800 强化石+3 玉石+2",DUNGEONS[g->dungeon_id].name);}
   if(g->boss_clears==0||rnd(100)<5||g->manual_pity>=10){
    int adv[6]={6,7,8,9,10,11};int mi=adv[rnd(6)];
    g->manual[mi]++;g->manual_pity=0;
    toast("稀有掉落!《%s秘籍》去技能面板研习",skill_def(mi)->name);}}
  if(g->pet_id<0&&(rnd(1000)<(e->boss?20:5)||(e->boss&&g->pet_pity>=50))){
   g->pet_id=rnd(4);g->pet_pity=0;
   toast("元神降临!获得%s,将跟随助战",pet_name(g->pet_id));}}
 g->gold+=gold;gain_exp(expv);
 char buf[96];snprintf(buf,sizeof(buf),"胜利!经验+%d 金币+%d",expv,gold);
 set_msg(buf);sfx_play(SFX_LEVEL);}

/* ---- enemy formation layout ----
 * Sprites are tight-cropped and near-square (aspect 0.85-1.31:
 * wolf 216x165, boss0 224x191), so the old 56px x-spacing put
 * 92px-wide bodies 36px into each other (82px for the 3rd
 * enemy, ~75px boss vs guard). Each composition now gets
 * explicit feet-anchored slots inside the enemy zone x[190,396]
 * (hero cx92 / pet cx154 stay clear), staggered in depth rows:
 * back row smaller with higher feet, front row bigger and lower,
 * drawn back-to-front. Draw height is width-capped by aspect
 * (h=min(base,h_cap,max_w*sp.h/sp.w)) so a wide sprite shrinks
 * instead of invading its neighbour's slot. Layout keys off
 * be_n, not the alive count, so survivors never jump sideways
 * when a neighbour dies. See docs/deepseek-layout-fix.md. */
typedef struct{int cx,feet,max_w,h_cap;} Slot;
static Spr *enemy_spr_e(const BE *e){
 if(e->boss&&g_assets.boss_v7_ok[g_game.dungeon_id])
  return &g_assets.boss_v7[g_game.dungeon_id];
 if(e->boss)return &g_assets.boss;
 return enemy_def_spr(e->def);}
static int enemy_base_h(const BE *e){
 return e->boss?146:ENEMY_DEFS[clampi(e->def,0,ENEMY_DEF_N-1)].h;}
static int boss_index(void){
 for(int i=0;i<be_n;i++)if(be[i].boss)return i;return -1;}
static Slot enemy_slot(int i){
 int bi=boss_index();
 if(bi>=0){
  if(i==bi){ /* boss looms back-right, guards front row */
   if(be_n<=1)return (Slot){306,212,162,146};
   if(be_n==2)return (Slot){322,206,140,136};
   if(be_n==3)return (Slot){322,198,136,128};
   return (Slot){326,194,128,122};}
  int gi=i-(i>bi?1:0); /* guard ordinal */
  if(be_n<=2)return (Slot){230,228,76,88};
  if(be_n==3)return gi==0?(Slot){230,226,74,84}:(Slot){306,234,74,80};
  {static const Slot g4[3]={{224,232,58,70},{282,236,58,66},
    {340,232,58,70}};
   return g4[clampi(gi,0,2)];}}
 switch(be_n){
 case 1:return (Slot){298,214,106,120};
 case 2: /* front-left (first target) + back-right */
  return i==0?(Slot){237,224,90,96}:(Slot){325,202,90,94};
 case 3: /* front centre + back pair */
  return i==0?(Slot){288,230,92,94}:
   i==1?(Slot){246,190,80,84}:(Slot){350,190,80,84};
 default:{static const Slot s4[4]={{232,232,82,88},{336,232,82,88},
   {258,186,76,80},{346,186,76,80}}; /* front pair + back pair */
  return s4[clampi(i,0,3)];}}}
static int enemy_x(int i){return enemy_slot(i).cx;}
static int enemy_y(int i){return enemy_slot(i).feet;} /* feet */
static int enemy_draw_h(int i){Slot sl=enemy_slot(i);
 Spr *sp=enemy_spr_e(&be[i]);int h=enemy_base_h(&be[i]);
 if(h>sl.h_cap)h=sl.h_cap;
 if(sp&&sp->w>0){int hw=sl.max_w*sp->h/sp->w;if(h>hw)h=hw;}
 return h<24?24:h;}
static int enemy_draw_w(int i){Spr *sp=enemy_spr_e(&be[i]);
 int h=enemy_draw_h(i);
 return (sp&&sp->h>0)?h*sp->w/sp->h:h;}
static int enemy_top(int i){return enemy_y(i)-enemy_draw_h(i);}
static int enemy_mid_y(int i){return enemy_y(i)-enemy_draw_h(i)/2;}
static void hurt_enemy(int i,int dmg,int crit,Pix col){
 if(i<0||i>=be_n||be[i].hp<=0)return;BE*e=&be[i];
 if(e->vuln>0)dmg=dmg*115/100; /* 破防: takes +15% */
 if(e->shield>0&&dmg>20){e->shield--;dmg/=2;
  add_float(enemy_x(i),enemy_top(i)-44,"格挡!",C_CYAN,0);
  add_ring(enemy_x(i),enemy_mid_y(i),C_CYAN);}
 e->hp-=dmg;e->flash=8;e->kx=crit?12:7;shake_b=crit?6:3;
 char buf[28];snprintf(buf,sizeof(buf),crit?"暴击 %d":"%d",dmg);
 add_float(enemy_x(i),enemy_top(i)-(crit?48:40),buf,
  crit?C_ORANGE:C_WHITE,crit);
 burst(enemy_x(i),enemy_mid_y(i),crit?36:22,col,3.2f);
 sfx_play_rate(crit?SFX_CRIT:SFX_HIT,100+rnd(20));
 if(e->hp<=0){e->hp=0;e->dead_t=1;add_ring(enemy_x(i),enemy_y(i),C_GOLD);
  burst(enemy_x(i),enemy_mid_y(i),e->boss?70:34,
   e->boss?C_GOLD:C_CYAN,3.6f); /* soul burst on kill */}}
/* Enemy damage vs the solo hero: atk scaled, defence shaves a
 * quarter -- ordinary enemies land ~15-20, boss ~35-50. */
static void hurt_hero(int raw){Game*g=&g_game;
 int dmg=raw*13/10-pdef()/4;
 int floor_dmg=raw*35/100; /* defence can never nullify a hit */
 if(dmg<floor_dmg)dmg=floor_dmg;
 if(hero_def)dmg=dmg*30/100; /* defend: 70% reduction */
 if(dmg<3)dmg=3;
 g->hp-=dmg;g->dungeon_hits++;hero_hurt_t=16;
 g->mp=clampi(g->mp+4,0,g->mpmax); /* 受击回蓝 */
 char b[24];snprintf(b,sizeof(b),"-%d",dmg);
 add_float(92,64,b,C_RED,0);burst(92,132,18,C_RED,2.6f);
 shake_b=5;sfx_play(SFX_HURT);}

static int hero_damage(int power_pct){
 int base=patk()*power_pct/100;
 if(revenge)base=base*115/100;
 if(buff_turns>0)base=base*135/100;
 if(def_bonus){base=base*125/100;}
 return base;}

static void exec_act(Act*a){
 Game*g=&g_game;char buf[96];
 if(a->actor==0){
  if(a->cmd==3){hero_def=1;def_bonus=1;set_anim(0,3,92,0);
   g->mp=clampi(g->mp+20,0,g->mpmax);
   {char mb[64];snprintf(mb,sizeof(mb),"%s凝神防御,法力回复",CLS_NAMES[g->cls]);set_msg(mb);}return;}
  if(a->cmd==4){def_bonus=0;
   if(g->battle_kind==2){set_msg("Boss封死了退路!");return;}
   if(rnd(100)<85){phase=8;anim_t=40;set_msg("成功撤退!");}
   else set_msg("撤退失败!");return;}
  if(a->cmd==2){def_bonus=0;set_anim(0,3,92,3);
   /* the chosen potion only: running out of 回血药 must not
    * silently drink a 回蓝药 instead */
   if(a->skill==0){
     if(g->hp_pot<=0){set_msg("回血药不足!");return;}
     g->hp_pot--;int h=g->hpmax*45/100;
     if(hero_dot_t>0&&hero_dot_kind==3)h=h*70/100; /* 中毒减疗 */
     g->hp=clampi(g->hp+h,0,g->hpmax);
     snprintf(buf,sizeof(buf),"%s使用回血药 +%d",CLS_NAMES[g->cls],h);set_msg(buf);
     burst(92,124,26,C_GREEN,2.2f);add_ring(92,208,C_GREEN);sfx_play(SFX_HEAL);}
    else{
     if(g->mp_pot<=0){set_msg("回蓝药不足!");return;}
     g->mp_pot--;g->mp=clampi(g->mp+g->mpmax/2,0,g->mpmax);
     {char mb[48];snprintf(mb,sizeof(mb),"%s使用回蓝药",CLS_NAMES[g->cls]);set_msg(mb);}
     burst(92,124,22,C_BLUE,2.2f);add_ring(92,208,C_BLUE);sfx_play(SFX_HEAL);}
    return;}
  int idx=a->cmd==1?a->skill:-1;
  hero_pose_t=30;
  /* target died earlier this round (e.g. 元神 finished it):
   * retarget instead of wasting the hero's whole turn */
  if(a->target<0||a->target>=be_n||be[a->target].hp<=0)
   a->target=first_alive();
  if(idx<0){ /* normal attack: modest damage, refunds MP */
   {char mb[80];snprintf(mb,sizeof(mb),"%s%s普攻!",CLS_NAMES[g->cls],
     cls_attack_verb(g->cls));set_msg(mb);}
   set_anim(0,0,enemy_x(a->target),0);anim_ty=enemy_mid_y(a->target);
   int crit=rnd(100)<pcrit();
   int dmg=hero_damage(115)+rnd(16);
   hurt_enemy(a->target,crit?dmg*3/2:dmg,crit,C_CYAN);
   g->mp=clampi(g->mp+8,0,g->mpmax);
   def_bonus=0;sfx_play(SFX_ATK);return;}
  const SkillDef*s=skill_def(idx);
  if(g->mp<s->mp){set_msg("法力不足!");return;}
  g->mp-=s->mp;
  if(idx==4){hero_def=1;def_bonus=0;set_anim(0,2,92,3);
   int pct=(g->cls==3?25:22)+(g->skill_lv[4]-1)*3;
   int h=g->hpmax*pct/100;
   if(hero_dot_t>0&&hero_dot_kind==3)h=h*70/100;
   g->hp=clampi(g->hp+h,0,g->hpmax);
   snprintf(buf,sizeof(buf),"%s!回复%d并减伤",s->name,h);set_msg(buf);
   burst(92,116,30,C_GREEN,2.4f);add_ring(92,208,C_CYAN);
   sfx_play(SFX_HEAL);return;}
  if(idx==5||idx==11){buff_turns=2;def_bonus=0;set_anim(0,2,92,2);
   if(idx==11)g->hp=clampi(g->hp+g->hpmax*15/100,0,g->hpmax);
   {char mb[64];snprintf(mb,sizeof(mb),"%s!攻击提升",s->name);set_msg(mb);}
   burst(92,124,34,C_GOLD,3.0f);sfx_play(SFX_CAST);return;}
  if(idx==9){def_bonus=0;set_anim(0,2,92,3);
   int pct=(g->cls==3?45:40)+(g->skill_lv[9]-1)*3;
   int h=g->hpmax*pct/100;
   if(hero_dot_t>0&&hero_dot_kind==3)h=h*70/100;
   g->hp=clampi(g->hp+h,0,g->hpmax);
   buff_turns=2;
   snprintf(buf,sizeof(buf),"%s!回复%d",s->name,h);set_msg(buf);
   burst(92,114,36,C_GREEN,2.6f);add_ring(92,208,C_GREEN);
   sfx_play(SFX_HEAL);return;}
  snprintf(buf,sizeof(buf),"%s施展《%s》!",CLS_NAMES[g->cls],s->name);set_msg(buf);
  int col_i=SKILL_COL[clampi(g->cls,0,3)][idx];
  Pix col=col_i==1?C_PURPLE:(col_i==2?C_GOLD:(col_i==4?C_ORANGE:
   (col_i==5?C_RED:(col_i==3?C_GREEN:(col_i==7?C_TEAL:C_CYAN)))));
  set_anim(0,skill_aoe(idx)?1:0,
   skill_aoe(idx)?293:enemy_x(a->target),col_i);
  anim_ty=skill_aoe(idx)?168:enemy_mid_y(a->target);
  int power=s->power+g->skill_lv[idx]*10;
  if(skill_aoe(idx)){
   int base=hero_damage(power*60/100); /* AoE pays 60% each */
   int hits=0;
   for(int i=0;i<be_n;i++)if(be[i].hp>0){hits++;
    int crit=rnd(100)<pcrit();
    hurt_enemy(i,(base+rnd(18))*(crit?3:2)/2,crit,col);}
   if(hits>=3){g->mp=clampi(g->mp+10,0,g->mpmax);
    add_float(92,54,"群攻返蓝",C_BLUE,0);}
   /* skyfall fx per element: 雷紫/火橙/冰青/剑气金 */
   Pix sky=col;
   for(int i=0;i<be_n;i++)if(be[i].hp>0){
    if(g->bolt_n<10){Bolt*b=&g->bolts[g->bolt_n++];
     b->x=enemy_x(i);b->life=16;b->col=sky;}
    add_ring(enemy_x(i),enemy_y(i),sky);}
   shake_b=7;
  }else{
   int crit=rnd(100)<pcrit();
   int dmg=hero_damage(power)+rnd(18);
   hurt_enemy(a->target,crit?dmg*3/2:dmg,crit,col);
   if((idx==1||idx==8||idx==10)&&be[a->target].hp>0){
    be[a->target].vuln=2;
    add_float(enemy_x(a->target),enemy_top(a->target)-44,"破防!",C_ORANGE,0);}}
  def_bonus=0;
  sfx_play(SFX_CAST);return;}
 if(a->actor==1){ /* 元神 assist: each type fights differently */
  if(g->pet_id<0)return;
  int t=first_alive();set_anim(1,5,enemy_x(t),2);
  char mb[64];snprintf(mb,sizeof(mb),"%s助战!",pet_name(g->pet_id));set_msg(mb);
  int dmg=patk()*3/4+36+rnd(20);
  if(g->pet_id==0){int crit=rnd(100)<45; /* 灵狐:高暴击,暴击返蓝 */
   hurt_enemy(t,crit?dmg*13/10:dmg,crit,C_GOLD);
   if(crit)g->mp=clampi(g->mp+5,0,g->mpmax);}
  else if(g->pet_id==1){hurt_enemy(t,dmg,rnd(100)<15,C_CYAN);
   for(int i=0;i<be_n;i++)if(i!=t&&be[i].hp>0)
    hurt_enemy(i,dmg/2,0,C_CYAN);}                      /* 青龙:溅射全体 */
  else hurt_enemy(t,dmg,rnd(100)<15,C_GOLD);
  if(g->pet_id==3){g->mp=clampi(g->mp+18,0,g->mpmax);  /* 灵鹤:回法力 */
   add_float(92,54,"灵鹤回蓝",C_BLUE,0);}
  int heal_ch=g->pet_id==2?85:55,heal_pct=g->pet_id==2?18:12;
  if(g->hp<g->hpmax*45/100&&rnd(100)<heal_ch){          /* 熊猫:强治疗 */
   int h=g->hpmax*heal_pct/100;g->hp=clampi(g->hp+h,0,g->hpmax);
   add_float(92,54,"元神治疗",C_GREEN,0);
   burst(92,116,22,C_GREEN,2.0f);sfx_play(SFX_HEAL);}
  return;}
 int i=a->actor-2;if(i<0||i>=be_n||be[i].hp<=0)return;BE*e=&be[i];
 set_anim(a->actor,4,92,5);anim_fx=enemy_x(i);anim_fy=enemy_mid_y(i);
 anim_spec=e->boss?0:ENEMY_DEFS[clampi(e->def,0,ENEMY_DEF_N-1)].spec;
 if(e->boss){
  int hp_pct=e->hp*100/e->maxhp;
  if(boss_cd>0)boss_cd--;
  if(e->charging){e->charging=0;
   set_msg("Boss绝技爆发!");
   for(int k=0;k<3&&g->bolt_n<10;k++){
    Bolt*b=&g->bolts[g->bolt_n++];b->x=62+k*32;b->life=15;b->col=C_PURPLE;}
   hurt_hero(e->atk*17/10);shake_b=9;sfx_play(SFX_THUNDER);return;}
  if(hp_pct<60&&boss_phase==0){boss_phase=1;
   if(!summoned&&be_n<BE_MAX){summoned=1;
    add_be(BOSS_GUARD[g->dungeon_id],1);
    snprintf(buf,sizeof(buf),"%s召唤援军!",BOSS_NAMES[g->dungeon_id]);
    set_msg(buf);sfx_play(SFX_BOSS);return;}}
  int rage_at=g->dungeon_id==5?40:35; /* 五丈原司马懿更早狂暴 */
  if(hp_pct<rage_at&&boss_phase<2){boss_phase=2;
   set_msg("Boss狂暴!攻击大涨!");shake_b=8;
   burst(enemy_x(i),enemy_mid_y(i),50,C_RED,3.4f);
   hurt_hero(e->atk*14/10);sfx_play(SFX_THUNDER);return;}
  int roll=rnd(100);
  if(roll<24){e->charging=1;
   set_msg("Boss蓄力绝技……下回合爆发,注意防御!");
   burst(enemy_x(i),enemy_top(i)+16,26,C_PURPLE,2.4f);
   sfx_play(SFX_CAST);return;}
  /* per-dungeon signature skill, paced by boss_cd */
  if(boss_cd==0&&roll>=52&&roll<78){
   boss_cd=3;shake_b=7;
   switch(g->dungeon_id){
   case 0:set_msg("黄巾渠帅挥旗号令,黄巾军势压来!");
    burst(92,170,36,C_GOLD,3.0f);hurt_hero(e->atk*12/10);break;
   case 1:set_msg("华雄横扫千军!");
    if(e->shield==0)e->shield=1; /* refresh only when broken */
    burst(92,190,40,C_ORANGE,3.4f);
    hurt_hero(e->atk*135/100);break;
   case 2:
    if(hp_pct<55&&!boss_used){boss_used=1;
     int h=e->maxhp*12/100;e->hp=clampi(e->hp+h,0,e->maxhp);e->atk+=8;
     e->vuln=3; /* tradeoff: enraged but exposed （破防） */
     set_msg("夏侯惇拔矢啖睛!回血加攻但破防!");
     burst(enemy_x(i),enemy_mid_y(i),44,C_RED,3.0f);}
    else{set_msg("夏侯惇独眼突刺!");hurt_hero(e->atk*13/10);}
    break;
   case 3:set_msg("周瑜幻影引燃战船,火焰灼烧!");
    hero_dot_t=3;hero_dot_kind=4;hero_dot_dmg=e->atk/4+4;
    burst(92,150,44,C_ORANGE,3.2f);hurt_hero(e->atk);break;
   case 4:set_msg("夏侯渊连珠三箭!");
    hurt_hero(e->atk*45/100);hurt_hero(e->atk*45/100);
    hurt_hero(e->atk*45/100);break;
   default:set_msg("司马懿幻影蚀心咒!法力被吸走");
    g->mp=clampi(g->mp-30,0,g->mpmax);
    hero_dot_t=3;hero_dot_kind=3;hero_dot_dmg=e->atk/4+4;
    burst(92,140,36,C_PURPLE,2.8f);hurt_hero(e->atk*9/10);break;}
   sfx_play(SFX_CAST);return;}
  if(roll<52){set_msg("Boss砸地重击!");shake_b=9;
   hurt_hero(e->atk*13/10);
   burst(92,204,36,C_ORANGE,3.4f);sfx_play(SFX_BOSS);return;}}
 /* minion specials: each enemy type fights its own way */
 {int spec=ENEMY_DEFS[clampi(e->def,0,ENEMY_DEF_N-1)].spec;
  if(spec==7&&e->aux<2&&e->hp<e->maxhp*55/100&&rnd(100)<45){e->aux++;
   int h=e->maxhp*9/100;e->hp=clampi(e->hp+h,0,e->maxhp);
   snprintf(buf,sizeof(buf),"%s自我修复 +%d",be_name_e(e),h);
   set_msg(buf);burst(enemy_x(i),enemy_mid_y(i),24,C_TEAL,2.0f);
   sfx_play(SFX_HEAL);return;}
  if(rnd(100)<42)switch(spec){
   case 1:snprintf(buf,sizeof(buf),"%s放冷箭!",be_name_e(e));
    set_msg(buf);hurt_hero(e->atk*11/10);return;
   case 2:snprintf(buf,sizeof(buf),"%s重拳砸地!",be_name_e(e));
    set_msg(buf);shake_b=7;hurt_hero(e->atk*12/10);
    burst(92,204,30,C_ORANGE,3.0f);return;
   case 3:snprintf(buf,sizeof(buf),"%s毒刃命中,中毒!",be_name_e(e));
    set_msg(buf);hero_dot_t=3;hero_dot_kind=3;
    hero_dot_dmg=e->atk/4+3;hurt_hero(e->atk*9/10);return;
   case 4:snprintf(buf,sizeof(buf),"%s火箭点燃,灼烧!",be_name_e(e));
    set_msg(buf);hero_dot_t=3;hero_dot_kind=4;
    hero_dot_dmg=e->atk/4+3;hurt_hero(e->atk*9/10);
    burst(92,150,28,C_ORANGE,2.8f);return;
   case 5:snprintf(buf,sizeof(buf),"%s吸走法力!",be_name_e(e));
    set_msg(buf);g->mp=clampi(g->mp-14,0,g->mpmax);
    hurt_hero(e->atk*9/10);return;
   case 8:{int before=g->hp;hurt_hero(e->atk);
    int leech=(before-g->hp)/3;
    e->hp=clampi(e->hp+leech,0,e->maxhp);
    snprintf(buf,sizeof(buf),"%s吸血回复!",be_name_e(e));
    set_msg(buf);return;}
   case 9:snprintf(buf,sizeof(buf),"%s拖拽迟缓!下回合后手",be_name_e(e));
    set_msg(buf);hero_slow=1;hurt_hero(e->atk*9/10);return;
   case 11:if(g->hp<g->hpmax*40/100){
     snprintf(buf,sizeof(buf),"%s扑咬弱点!",be_name_e(e));
     set_msg(buf);shake_b=6;hurt_hero(e->atk*13/10);return;}
    break;
   default:break;}
  if(spec==10){ /* 刀客蓄力斩: telegraphed, defend against it */
   if(e->charging){e->charging=0;
    snprintf(buf,sizeof(buf),"%s蓄力斩爆发!",be_name_e(e));
    set_msg(buf);shake_b=7;hurt_hero(e->atk*15/10);
    burst(92,180,34,C_CYAN,3.2f);return;}
   if(rnd(100)<38){e->charging=1;
    snprintf(buf,sizeof(buf),"%s蓄力……下回合重斩,注意防御!",be_name_e(e));
    set_msg(buf);burst(enemy_x(i),enemy_mid_y(i),20,C_CYAN,2.2f);
    return;}}}
 snprintf(buf,sizeof(buf),"%s发起攻击!",be_name_e(e));set_msg(buf);
 hurt_hero(e->atk+rnd(8));}

/* Speed order: 元神 64, hero 58, enemies by spd + 0..9.
 * A defend/铁壁剑幕 stance applies from execution start. */
static void start_exec(void){
 q_n=0;
 queue[q_n]=(Act){0,hero_cmd.cmd,hero_cmd.skill,hero_cmd.target,
  hero_slow?38:58};q_n++;hero_slow=0;
 if(g_game.pet_id>=0)queue[q_n++]=(Act){1,0,0,0,64};
 for(int i=0;i<be_n;i++)if(be[i].hp>0)
  queue[q_n++]=(Act){2+i,0,0,0,be[i].spd+rnd(10)};
 for(int a=0;a<q_n;a++)for(int b=a+1;b<q_n;b++)
  if(queue[b].spd>queue[a].spd){Act t=queue[a];queue[a]=queue[b];queue[b]=t;}
 q_i=0;phase=5;anim_t=24;
 hero_def=(hero_cmd.cmd==3||(hero_cmd.cmd==1&&hero_cmd.skill==4));}

static int learned_skills(int *out){int n=0;
 for(int i=0;i<SKILL_N;i++)if(g_game.skill_lv[i]>0)out[n++]=i;return n;}

static void cmd_input(const Input *in){
 /* touch commands mirror the bottom-screen rows exactly:
  * tap a row to select it, tap the selected row again to confirm */
 Input fake;
 if(in->down&KEY_TOUCH){
  int tx=in->touch_x,ty=in->touch_y,tap=-1;
  if(phase==1&&tx>=14&&tx<172&&ty>=106&&ty<106+5*23)tap=(ty-106)/23;
  else if(phase==3){int list[SKILL_N];int n=learned_skills(list);
   int start=clampi(sel-2,0,n>6?n-6:0);
   if(tx>=14&&tx<306&&ty>=106&&ty<106+6*19){
    int i=start+(ty-106)/19;if(i<n)tap=i;}}
  else if(phase==4&&tx>=14&&tx<286&&ty>=110&&ty<110+2*36)tap=(ty-110)/36;
  if(tap>=0){
   if(tap!=sel){sel=tap;sfx_play(SFX_UI);return;}
   fake=*in;fake.down|=KEY_A;in=&fake;}
  else if(phase==2&&ty>=82){
   if(tx<100){do{tgt_sel=(tgt_sel+be_n-1)%be_n;}while(be[tgt_sel].hp<=0);return;}
   if(tx>220){do{tgt_sel=(tgt_sel+1)%be_n;}while(be[tgt_sel].hp<=0);return;}
   fake=*in;fake.down|=KEY_A;in=&fake;}
  else if(phase>1&&ty<82){int was=phase;phase=1;
   sel=was==3?1:(was==4?2:0);return;}}
 if(phase==1){
  if(in->down&KEY_UP)sel=(sel+4)%5;
  if(in->down&KEY_DOWN)sel=(sel+1)%5;
  if(in->down&KEY_A){sfx_play(SFX_UI);
   hero_cmd.actor=0;hero_cmd.skill=-1;hero_cmd.target=first_alive();
   if(sel==0){hero_cmd.cmd=0;phase=2;tgt_sel=first_alive();}
   else if(sel==1){hero_cmd.cmd=1;phase=3;sel=0;}
   else if(sel==2){hero_cmd.cmd=2;phase=4;sel=0;}
   else if(sel==3){hero_cmd.cmd=3;start_exec();}
   else{hero_cmd.cmd=4;start_exec();}}
  return;}
 if(phase==3){
  int list[SKILL_N];int n=learned_skills(list);
  if(n==0){phase=1;sel=0;return;}
  if(in->down&KEY_UP)sel=(sel+n-1)%n;
  if(in->down&KEY_DOWN)sel=(sel+1)%n;
  if(in->down&KEY_B){phase=1;sel=1;return;}
  if(in->down&KEY_A){
   int idx=list[clampi(sel,0,n-1)];
   if(g_game.mp<skill_def(idx)->mp){
    char mb[64];snprintf(mb,sizeof(mb),"法力不足!《%s》需要%d",
     skill_def(idx)->name,skill_def(idx)->mp);set_msg(mb);
    sfx_play(SFX_HURT);return;}
   sfx_play(SFX_UI);hero_cmd.skill=idx;
   if(skill_aoe(idx)||skill_self(idx)){
    hero_cmd.target=first_alive();start_exec();}
   else{phase=2;tgt_sel=first_alive();}}
  return;}
 if(phase==4){
  if(in->down&KEY_UP||in->down&KEY_DOWN)sel^=1;
  if(in->down&KEY_B){phase=1;sel=2;return;}
  if(in->down&KEY_A){
   if(sel==0&&g_game.hp_pot<=0){set_msg("回血药不足!");sfx_play(SFX_HURT);return;}
   if(sel==1&&g_game.mp_pot<=0){set_msg("回蓝药不足!");sfx_play(SFX_HURT);return;}
   sfx_play(SFX_UI);hero_cmd.skill=sel;start_exec();}
  return;}
 if(phase==2){
  if(in->down&KEY_LEFT||in->down&KEY_UP){
   do{tgt_sel=(tgt_sel+be_n-1)%be_n;}while(be[tgt_sel].hp<=0);}
  if(in->down&KEY_RIGHT||in->down&KEY_DOWN){
   do{tgt_sel=(tgt_sel+1)%be_n;}while(be[tgt_sel].hp<=0);}
  if(in->down&KEY_B){phase=1;sel=hero_cmd.cmd==1?1:0;return;}
  if(in->down&KEY_A){hero_cmd.target=tgt_sel;sfx_play(SFX_UI);start_exec();}
  return;}}

void battle_update_draw(const Input *in){
 Game*g=&g_game;
 if(msg_t>0)msg_t--;
 if(shake_b>0)shake_b--;
 if(hero_pose_t>0)hero_pose_t--;
 if(hero_hurt_t>0)hero_hurt_t--;
 if(anim_t2>0)anim_t2--;
 for(int i=0;i<be_n;i++){if(be[i].flash>0)be[i].flash--;
  if(be[i].kx>0)be[i].kx--;
  /* boss charging: purple motes spiral inward as a telegraph */
  if(be[i].charging&&g->frame%3==0&&g->part_n<210){
   Part*pp=&g->parts[g->part_n++];float a=g->frame*0.35f;
   int mr=enemy_draw_w(i)/2+6;
   pp->x=enemy_x(i)+cosf(a)*mr;pp->y=enemy_mid_y(i)+sinf(a)*30;
   pp->vx=-cosf(a)*1.6f;pp->vy=-sinf(a)*1.2f;
   pp->life=pp->max=26;pp->size=2;pp->col=C_PURPLE;}
  if(be[i].dead_t>0&&be[i].dead_t<40)be[i].dead_t++;}
 for(int i=g->part_n-1;i>=0;i--){Part*p=&g->parts[i];
  p->x+=p->vx;p->y+=p->vy;p->vy+=0.06f;
  if(--p->life<=0)g->parts[i]=g->parts[--g->part_n];}
 for(int i=g->float_n-1;i>=0;i--){g->floats[i].y-=0.8f;
  if(--g->floats[i].life<=0)g->floats[i]=g->floats[--g->float_n];}
 for(int i=g->ring_n-1;i>=0;i--){g->rings[i].r+=3;
  if(--g->rings[i].life<=0)g->rings[i]=g->rings[--g->ring_n];}
 for(int i=g->bolt_n-1;i>=0;i--)
  if(--g->bolts[i].life<=0)g->bolts[i]=g->bolts[--g->bolt_n];
 if(g->frame%7==0&&g->part_n<200){Part*p=&g->parts[g->part_n++];
  int loc=g->battle_kind==0?g->field_id:g->dungeon_id;
  Pix ac=C_ORANGE;float vy=-0.7f;
  if(g->battle_kind==0){ /* field weather */
   if(loc==4){ac=C_TEAL;vy=1.1f;}        /* 江东水泽细雨 */
   else if(loc==3)ac=C_GREEN;            /* 锦官竹叶 */
   else if(loc==0)ac=C_PINK;}            /* 洛水花瓣 */
  else{ if(loc==5){ac=C_CYAN;vy=0.35f;}  /* 五丈原星尘 */
   else if(loc==4)ac=C_TEAL;             /* 定军山雾气 */
   else if(loc==1)ac=C_GOLD;}            /* 虎牢尘沙 */
  p->x=rnd(TW);p->y=vy>0?-4:TH;p->vx=0.2f;p->vy=vy;
  p->life=p->max=90;p->size=1;p->col=ac;}
 if(phase==0){if(--anim_t<=0){phase=1;sel=0;}}
 else if(phase>=1&&phase<=4)cmd_input(in);
 else if(phase==5){
  if(--anim_t<=0){
   if(alive_enemies()==0){rewards();phase=6;anim_t=95;}
   else if(g->hp<=0){phase=7;anim_t=85;{char mb[48];snprintf(mb,sizeof(mb),"%s倒下了……",CLS_NAMES[g->cls]);set_msg(mb);}}
   else if(q_i>=q_n){
    if(hero_dot_t>0&&g->hp>0){hero_dot_t--;
     int dd=hero_def?hero_dot_dmg/2:hero_dot_dmg;
     g->hp-=dd;char db[40];
     snprintf(db,sizeof(db),"%s -%d",hero_dot_kind==4?"灼烧":"中毒",dd);
     add_float(92,64,db,hero_dot_kind==4?C_ORANGE:C_GREEN,0);
     burst(92,140,16,hero_dot_kind==4?C_ORANGE:C_GREEN,2.0f);
     if(g->hp<=0){phase=7;anim_t=85;set_msg("毒火攻心,倒下了……");}}
    if(phase==5){round_no++;sel=0;phase=1;
    if(buff_turns>0)buff_turns--;
    for(int i=0;i<be_n;i++)if(be[i].vuln>0)be[i].vuln--;
    g->mp=clampi(g->mp+5,0,g->mpmax);
    char buf[48];snprintf(buf,sizeof(buf),"第 %d 回合",round_no);set_msg(buf);}}
   else{exec_act(&queue[q_i++]);anim_t=50;}}}
 else if(phase==6){
  if(g->frame%4==0&&g->part_n<205){Part*pp=&g->parts[g->part_n++];
   pp->x=rnd(TW);pp->y=-4;pp->vx=(rnd(40)-20)/40.0f;pp->vy=0.9f;
   pp->life=pp->max=110;pp->size=2;
   pp->col=(g->frame/4)%3==0?C_GOLD:((g->frame/4)%3==1?C_PINK:C_TEAL);}
  if(--anim_t<=0||(in->down&KEY_A))end_battle(0);}
 else if(phase==7){if(--anim_t<=0)end_battle(2);}
 else if(phase==8){if(--anim_t<=0)end_battle(1);}
 /* ---- draw top ---- */
 int bw=1024;Pix*bbg=cur_bg(&bw);
 int shx=shake_b?(rnd(shake_b*2+1)-shake_b):0;
 render_draw_bg(bbg,bw,240,312+shx); /* logical centre */
 int bob=(g->frame/16)%2?0:-2;
 /* animation offsets: lunge / cast-rise / hurt knockback */
 float aprog=anim_t2>0?sinf(3.14159f*(34-anim_t2)/34.0f):0;
 int hero_dx=0,hero_dy=0;
 if(anim_actor==0&&anim_kind==0)hero_dx=(int)(54*aprog);
 else if(anim_actor==0&&anim_kind==1)hero_dy=(int)(-9*aprog);
 else if(anim_actor==0&&anim_kind==2)hero_dy=(int)(-5*aprog);
 if(hero_hurt_t>0)hero_dx-=(hero_hurt_t>8?10:hero_hurt_t);
 int hero_x=92+hero_dx;
 render_draw_shadow(92,212,38,7,135);
 if(g->equip[0].enh>=10)fb_circle_a(fbT,TW,TH,hero_x,148+hero_dy,56,
  g->equip[0].enh>=15?C_GOLD:C_PURPLE,50);
 else if(g->equip[0].enh>=5)fb_circle_a(fbT,TW,TH,hero_x,148+hero_dy,50,C_BLUE,44);
 if(hero_def){fb_circle_a(fbT,TW,TH,hero_x,148+hero_dy,60,C_CYAN,42);
  for(int k=0;k<9;k++){float a=-1.2f+k*0.3f;
   fb_line(fbT,TW,TH,hero_x+34,148+hero_dy,
    hero_x+34+(int)(cosf(a)*10),148+hero_dy+(int)(sinf(a)*52),C_CYAN,2);}}
 if(buff_turns>0)fb_circle_a(fbT,TW,TH,hero_x,148+hero_dy,64,C_GOLD,34);
 Spr*hero=hero_spr(0);
 if(hero_hurt_t>6)hero=hero_spr(5);
 else if(hero_pose_t>12)
  hero=hero_spr((hero_cmd.cmd==1&&hero_cmd.skill>=0&&
   !skill_aoe(hero_cmd.skill)&&hero_cmd.skill!=0&&hero_cmd.skill!=1)?4:3);
 render_draw_sprite_ex(hero,hero_x,210+bob+hero_dy,134,0,0,0,g->hp>0?255:90);
 draw_name_pill(92,64,CLS_NAMES[g->cls],C_GOLD);
 if(buff_turns>0){char b[24];snprintf(b,sizeof(b),"攻击提升 %d回合",buff_turns);
  draw_name_pill(92,44,b,C_GOLD);}
 if(hero_slow)draw_name_pill(92,102,"迟缓",C_TEAL);
 if(hero_dot_t>0){char b[24];
  snprintf(b,sizeof(b),"%s %d回合",hero_dot_kind==4?"灼烧":"中毒",hero_dot_t);
  draw_name_pill(92,84,b,hero_dot_kind==4?C_ORANGE:C_GREEN);}
 if(g->pet_id>=0&&g_assets.pet_ok){
  int pet_x=154,pet_dy=0;
  if(anim_actor==1){pet_x=154+(int)((anim_tx-52-154)*aprog);
   pet_dy=(int)(-26*aprog);}
  render_draw_shadow(pet_x,224,17,4,110);
  render_draw_sprite(&g_assets.pet,pet_x,222+bob+pet_dy,50,0);
  draw_name_pill(154,160,pet_name(g->pet_id),C_GOLD);}
 /* enemies back-to-front by feet y (depth rows), then a UI
  * pass so name pill / hp bar / target frame are never hidden
  * behind a front-row body. Pill+bar sit above the sprite top,
  * bar width <= sprite width, frame wraps the sprite bbox. */
 {int order[BE_MAX];for(int i=0;i<be_n;i++)order[i]=i;
  for(int a=0;a<be_n;a++)for(int b=a+1;b<be_n;b++)
   if(enemy_y(order[b])<enemy_y(order[a])){
    int t=order[a];order[a]=order[b];order[b]=t;}
  for(int pass=0;pass<2;pass++)
  for(int oi=0;oi<be_n;oi++){int i=order[oi];BE*e=&be[i];
   Slot sl=enemy_slot(i);
   int ex=sl.cx+e->kx,ey=sl.feet,h=enemy_draw_h(i),w=enemy_draw_w(i);
   if(e->hp<=0&&e->dead_t>34)continue;
   if(pass==0){
    int ranged=!e->boss&&
     ENEMY_DEFS[clampi(e->def,0,ENEMY_DEF_N-1)].arch==1;
    if(anim_actor==2+i&&anim_kind==4&&!ranged)ex-=(int)(38*aprog);
    if(e->boss&&e->hp>0){ /* boss aura, colour per dungeon */
     Pix ac=boss_phase>=2?C_RED:(g->dungeon_id==3?C_ORANGE:
      (g->dungeon_id>=5?C_PURPLE:(g->dungeon_id==2?C_GOLD:C_RED)));
     int pu=3+((g->frame/8)%3);
     fb_ellipse_a(fbT,TW,TH,ex,ey+2,w*42/100+pu,10,ac,90);
     fb_circle_a(fbT,TW,TH,ex,ey-h/2,h/2+6,ac,34);}
    if(e->elite&&e->hp>0)
     fb_circle_a(fbT,TW,TH,ex,ey-h/2,h/2+6,C_GOLD,36);
    render_draw_shadow(ex,ey+3,w*30/100,6,130); /* 0.6W wide */
    u32 tint=0;int blend=0,alpha=255;
    if(e->flash>0){tint=0xFFFFFF;blend=205;}
    if(e->hp<=0)alpha=255-e->dead_t*7;
    if(e->charging){tint=0xC864FF;blend=70;}
    /* idle motion per kind: ghosts hover, beasts crouch-breathe,
     * humanoids bob; death sinks while fading */
    int idle_y=((g->frame/14+i)%2?0:-2);
    if(e->def==10||(e->boss&&g->dungeon_id>=3))
     idle_y=-6+((g->frame/10+i)%3)*2;
    if(e->hp<=0)idle_y+=e->dead_t/3;
    render_draw_sprite_ex(enemy_spr_e(e),ex,ey+idle_y,h,0,
     tint,blend,alpha<0?0:alpha);
    if(e->shield>0&&e->hp>0)
     fb_circle_a(fbT,TW,TH,ex-w/4,ey-h/2,clampi(w/3,16,26),C_CYAN,44);
    continue;}
   if(e->hp<=0)continue;
   int cx=sl.cx,top=ey-h; /* UI anchors ignore lunge/knockback */
   if(e->charging){char cb[56];
    snprintf(cb,sizeof(cb),"蓄力!%s",be_label(i));
    draw_name_pill(cx,top-28,cb,C_PURPLE);}
   else draw_name_pill(cx,top-28,be_label(i),
    e->boss?C_RED:(e->elite?C_GOLD:C_WHITE));
   int bw2=clampi(w-6,36,e->boss?96:64);
   int bx=clampi(cx-bw2/2,186,396-bw2);
   fb_rect(fbT,TW,TH,bx,top-12,bw2,6,RGB(20,16,28));
   fb_rect(fbT,TW,TH,bx+1,top-11,(bw2-2)*e->hp/e->maxhp,4,
    e->boss?C_RED:C_GREEN);
   {char hb[24];snprintf(hb,sizeof(hb),"%d",e->hp);
    text_center(fbT,TW,TH,cx+1,top-4,hb,C_BLACK);
    text_center(fbT,TW,TH,cx,top-5,hb,C_WHITE);}
   if(e->charging){
    int est=e->atk*17/10*13/10-pdef()/4;if(est<10)est=10;
    char ib[48];snprintf(ib,sizeof(ib),"下回合重击约%d,防御!",est);
    draw_name_pill(176,48,ib,C_RED);}
   if(e->vuln>0)draw_name_pill(cx,ey+12<220?ey+12:220,"破防",C_ORANGE);
   if(phase==2&&tgt_sel==i){
    int pu=3+((g->frame/6)%4);
    int fx=cx-w/2-4-pu,fw=w+8+pu*2;
    if(fx<186){fw-=186-fx;fx=186;}
    if(fx+fw>396)fw=396-fx;
    fb_frame(fbT,TW,TH,fx,top-4,fw,h+10,C_GOLD);
    int ay=top-52;if(ay<48)ay=48;
    text_big(fbT,TW,TH,cx,ay,"▼",C_GOLD,2);}}}
 for(int i=0;i<g->bolt_n;i++){Bolt*b=&g->bolts[i];
  for(int y=6;y<200;y+=9){int off=((y*37+g->frame*61)%17)-8;
   fb_line(fbT,TW,TH,(int)b->x+off,y,(int)b->x-off,y+9,b->col,3);}
  fb_ellipse_a(fbT,TW,TH,(int)b->x,206,36,8,b->col,110);}
 /* slash arc / cast projectile / heal sparkles */
 if(anim_t2>6&&anim_t2<30){
  float t=(30-anim_t2)/24.0f;
  if(anim_actor==0&&anim_kind==0){
   for(int k=0;k<3;k++)for(int j=0;j<10;j++){
    float a=-1.5f+t*2.6f+j*0.05f;int rr=44-k*7;
    fb_circle_a(fbT,TW,TH,anim_tx-16+(int)(cosf(a)*rr),
     anim_ty+(int)(sinf(a)*rr),3-k,anim_col(),230-k*50);}}
  else if(anim_actor==0&&anim_kind==1){
   int ox=92+(int)((anim_tx-92)*t),
    oy=128+(int)((anim_ty-128)*t)-(int)(sinf(t*3.14159f)*36);
   fb_circle_a(fbT,TW,TH,ox,oy,11,anim_col(),90);
   fb_circle_a(fbT,TW,TH,ox,oy,6,C_WHITE,240);
   for(int k=1;k<5;k++)fb_circle_a(fbT,TW,TH,
    92+(int)((anim_tx-92)*(t-k*0.05f)),oy+k*3,3,anim_col(),150-k*28);}
  else if(anim_actor>=2&&anim_kind==4&&anim_spec!=0){
   /* ranged/spec attack travels from enemy to hero */
   Pix pc=anim_spec==4?C_ORANGE:(anim_spec==3?C_GREEN:
    (anim_spec==5?C_PURPLE:C_GOLD));
   int ox=anim_fx+(int)((92-anim_fx)*t);
   int oy=anim_fy+(int)((140-anim_fy)*t)-(int)(sinf(t*3.14159f)*22);
   if(anim_spec==1||anim_spec==4)
    fb_line(fbT,TW,TH,ox+16,oy-4,ox-10,oy+3,pc,3);
   fb_circle_a(fbT,TW,TH,ox,oy,anim_spec==1?4:7,pc,200);
   for(int k=1;k<4;k++)fb_circle_a(fbT,TW,TH,
    anim_fx+(int)((92-anim_fx)*(t-k*0.06f)),oy+k*2,3,pc,140-k*30);}
  else if(anim_actor==0&&anim_kind==2){
   for(int k=0;k<8;k++){float a=k*0.785f+g->frame*0.06f;
    fb_circle_a(fbT,TW,TH,92+(int)(cosf(a)*40),
     150+(int)(sinf(a)*46)-((g->frame+k*9)%18),2,anim_col(),220);}}}
 for(int i=0;i<g->ring_n;i++){Ring*r=&g->rings[i];
  fb_ellipse_a(fbT,TW,TH,(int)r->x,(int)r->y,r->r,r->r/4+2,r->col,160);}
 for(int i=0;i<g->part_n;i++){Part*p=&g->parts[i];
  fb_circle_a(fbT,TW,TH,(int)p->x,(int)p->y,p->size,p->col,210);}
 for(int i=0;i<g->float_n;i++){Floater*f=&g->floats[i];
  if(f->big){text_big(fbT,TW,TH,(int)f->x+2,(int)f->y+2,f->txt,C_BLACK,2);
   text_big(fbT,TW,TH,(int)f->x,(int)f->y,f->txt,f->col,2);}
  else{text_center(fbT,TW,TH,(int)f->x+1,(int)f->y+1,f->txt,C_BLACK);
   text_center(fbT,TW,TH,(int)f->x,(int)f->y,f->txt,f->col);}}
 if(g->hp>0&&g->hp<g->hpmax/4&&(g->frame/18)%2==0){
  fb_frame(fbT,TW,TH,0,0,TW,TH,C_RED);fb_frame(fbT,TW,TH,1,1,TW-2,TH-2,C_RED);
  draw_name_pill(92,84,"生命危急!",C_RED);}
 /* round banner + action order preview */
 fb_rect_a(fbT,TW,TH,96,4,208,19,C_DARK,185);
 fb_frame(fbT,TW,TH,96,4,208,19,RGB(220,178,92));
 char buf[110];
 const char *order=g->pet_id>=0?"元神→主角→敌":"主角→敌";
 snprintf(buf,sizeof(buf),"回合 %d · %s · %s",round_no,
  phase==1?"主角指令":phase==2?"选择目标":
  phase==3?"选择技能":phase==4?"选择道具":"行动中",order);
 text_center(fbT,TW,TH,200,8,buf,C_GOLD);
 if(msg_t>0){int w=text_width(msg,1)+24;if(w>360)w=360;
  fb_rect_a(fbT,TW,TH,200-w/2,27,w,20,C_DARK,195);
  fb_frame(fbT,TW,TH,200-w/2,27,w,20,C_GOLD);
  text_center(fbT,TW,TH,200,31,msg,C_WHITE);}
 if(phase==0){if(g->battle_kind==2){
   fb_rect_a(fbT,TW,TH,0,0,TW,34,C_BLACK,150);
   fb_rect_a(fbT,TW,TH,0,TH-34,TW,34,C_BLACK,150);}
  text_big(fbT,TW,TH,200,96,
   g->battle_kind==2?BOSS_NAMES[g->dungeon_id]:"遭遇战!",C_RED,3);}
}

static void bar2(int x,int y,int w,int v,int mx,Pix c){
 fb_rect(fbB,BW,BH,x,y,w,9,RGB(24,20,16));
 fb_rect(fbB,BW,BH,x+1,y+1,(w-2)*clampi(v,0,mx)/(mx?mx:1),7,c);
 fb_frame(fbB,BW,BH,x,y,w,9,RGB(150,112,52));}

void battle_draw_bottom(void){
 Game*g=&g_game;
 render_draw_bottom_bg(g_assets.bg_bottom,320,240);
 char buf[110];
 fb_panel(fbB,BW,BH,10,8,198,64);
 draw_weapon_icon(1,16,15,34,g->cls,0);
 snprintf(buf,sizeof(buf),"%s Lv.%d",CLS_NAMES[g->cls],g->level);
 text_shadow(fbB,BW,BH,58,13,buf,C_GOLD);
 snprintf(buf,sizeof(buf),"HP %d/%d",g->hp,g->hpmax);
 text_shadow(fbB,BW,BH,132,13,buf,C_WHITE);
 bar2(58,29,136,g->hp,g->hpmax,g->hp<g->hpmax/4?C_RED:RGB(80,220,95));
 snprintf(buf,sizeof(buf),"MP %d/%d",g->mp,g->mpmax);
 text_shadow(fbB,BW,BH,58,42,buf,C_WHITE);
 snprintf(buf,sizeof(buf),"药x%d 蓝x%d",g->hp_pot,g->mp_pot);
 text_shadow(fbB,BW,BH,142,42,buf,C_TEAL);
 bar2(58,57,136,g->mp,g->mpmax,RGB(80,150,255));
 fb_panel(fbB,BW,BH,216,8,94,64);
 draw_cmd_icon(1,224,14,32,ICON_V4_PET,g->pet_id>=0);
 if(g->pet_id<0)fb_rect_a(fbB,BW,BH,224,14,32,32,C_BLACK,150);
 text_shadow(fbB,BW,BH,264,16,"元神",C_GOLD);
 if(g->pet_id>=0){text_shadow(fbB,BW,BH,224,36,pet_name(g->pet_id),C_WHITE);
  static const char *pet_desc[4]={"高暴击助战","溅射全体","强治疗助战","回法力助战"};
  text_shadow(fbB,BW,BH,224,52,pet_desc[g->pet_id],C_TEAL);}
 else text_shadow(fbB,BW,BH,224,52,"未获得",C_GRAY);
 fb_panel(fbB,BW,BH,10,82,300,150);
 if(phase==1){
  static const char *cmd_desc[5][2]={
   {"普攻回法力8","单体115%"},
   {"施展已学技能","12式技能"},
   {"使用药水回复","回血与回蓝"},
   {"减伤70%回法力20","下招伤害+25%"},
   {"85%成功撤退","渠帅战不可逃"}};
  {char mb[48];snprintf(mb,sizeof(mb),"%s的指令",CLS_NAMES[g->cls]);text_shadow(fbB,BW,BH,22,90,mb,C_GOLD);}
  for(int i=0;i<5;i++){int y=108+i*23;
   if(i==sel){fb_rect_a(fbB,BW,BH,18,y,148,21,C_PANEL2,240);
    fb_frame(fbB,BW,BH,18,y,148,21,C_GOLD);}
   if(i==0)draw_weapon_icon(1,23,y+1,19,g->cls,i==sel);
   else draw_cmd_icon(1,23,y+1,19,cmd_icons[i],i==sel);
   text_shadow(fbB,BW,BH,50,y+4,cmd_names[i],i==sel?C_GOLD:C_WHITE);}
  fb_frame(fbB,BW,BH,178,102,124,120,RGB(150,112,52));
  if(sel==0)draw_weapon_icon(1,217,108,46,g->cls,1);
  else draw_cmd_icon(1,217,108,46,cmd_icons[sel],1);
  text_center(fbB,BW,BH,240,160,cmd_names[sel],C_GOLD);
  if(sel==2){
   snprintf(buf,sizeof(buf),"回血药 x%d",g->hp_pot);
   text_center(fbB,BW,BH,240,178,buf,C_WHITE);
   snprintf(buf,sizeof(buf),"回蓝药 x%d",g->mp_pot);
   text_center(fbB,BW,BH,240,194,buf,C_WHITE);}
  else{
   text_center(fbB,BW,BH,240,178,
    sel==0?cls_attack_verb(g->cls):cmd_desc[sel][0],C_WHITE);
   text_center(fbB,BW,BH,240,194,cmd_desc[sel][1],C_GRAY);}
  text_center(fbB,BW,BH,240,212,"↑↓/点击选择 A确认",C_GRAY);}
 else if(phase==3){
  int list[SKILL_N];int n=learned_skills(list);
  text_shadow(fbB,BW,BH,22,90,"选择技能  B返回",C_GOLD);
  snprintf(buf,sizeof(buf),"已学 %d/12",n);
  text_shadow(fbB,BW,BH,252,90,buf,C_TEAL);
  int start=clampi(sel-2,0,n>6?n-6:0);
  for(int r=0;r<6&&start+r<n;r++){int i=start+r,idx=list[i];
   int y=108+r*19;
   if(i==sel){fb_rect_a(fbB,BW,BH,18,y,284,18,C_PANEL2,240);
    fb_frame(fbB,BW,BH,18,y,284,18,C_GOLD);}
   draw_skill_icon(1,23,y+1,16,idx,1);
   snprintf(buf,sizeof(buf),"%s Lv.%d 法力%d",skill_def(idx)->name,
    g->skill_lv[idx],skill_def(idx)->mp);
   text_shadow(fbB,BW,BH,46,y+3,buf,
    g->mp>=skill_def(idx)->mp?(i==sel?C_GOLD:C_WHITE):C_GRAY);
   text_shadow(fbB,BW,BH,190,y+3,
    g->mp>=skill_def(idx)->mp?skill_def(idx)->desc:"法力不足!",
    g->mp>=skill_def(idx)->mp?C_GRAY:C_RED);}
  if(n>0){int idx=list[clampi(sel,0,n-1)];
   if(skill_def(idx)->power>0){
    int est=hero_damage(skill_aoe(idx)?
     (skill_def(idx)->power+g->skill_lv[idx]*10)*60/100:
     skill_def(idx)->power+g->skill_lv[idx]*10);
    snprintf(buf,sizeof(buf),"预估伤害约 %d%s",est,
     skill_aoe(idx)?" (全体)":"");
    text_shadow(fbB,BW,BH,22,216,buf,C_TEAL);}}}
 else if(phase==4){
  text_shadow(fbB,BW,BH,22,90,"选择道具  B返回",C_GOLD);
  for(int i=0;i<2;i++){int y=112+i*36;
   if(i==sel){fb_rect_a(fbB,BW,BH,18,y,264,30,C_PANEL2,240);
    fb_frame(fbB,BW,BH,18,y,264,30,C_GOLD);}
   draw_cmd_icon(1,26,y+4,22,i==0?ICON_V4_HP_POT:ICON_V4_MP_POT,i==sel);
   if(i==0)snprintf(buf,sizeof(buf),"回血药 x%d  回复生命45%%",g->hp_pot);
   else snprintf(buf,sizeof(buf),"回蓝药 x%d  回复法力50%%",g->mp_pot);
   text_shadow(fbB,BW,BH,56,y+8,buf,i==sel?C_GOLD:C_WHITE);}
  text_shadow(fbB,BW,BH,22,196,"回复技能也可治疗",C_TEAL);
  text_shadow(fbB,BW,BH,22,214,"药水在商店购买",C_GRAY);}
 else if(phase==2){
  text_shadow(fbB,BW,BH,22,90,"选择攻击目标",C_GOLD);
  if(hero_cmd.cmd==1&&hero_cmd.skill>=0)
   draw_skill_icon(1,22,112,32,hero_cmd.skill,1);
  else draw_weapon_icon(1,22,112,32,g->cls,1);
  text_shadow(fbB,BW,BH,64,118,"←→/点击两侧切换 A确认",C_WHITE);
  snprintf(buf,sizeof(buf),"目标:%s HP %d/%d",be_label(tgt_sel),
   be[tgt_sel].hp,be[tgt_sel].maxhp);
  text_shadow(fbB,BW,BH,64,146,buf,C_RED);
  int est=hero_cmd.cmd==1&&hero_cmd.skill>=0?
   hero_damage(skill_def(hero_cmd.skill)->power+
    g->skill_lv[hero_cmd.skill]*10):hero_damage(115);
  snprintf(buf,sizeof(buf),"预估伤害约 %d",est);
  text_shadow(fbB,BW,BH,64,168,buf,C_TEAL);}
 else{
  text_center(fbB,BW,BH,160,96,msg,C_WHITE);
  for(int i=0;i<be_n;i++){int y=118+i*24;
   text_shadow(fbB,BW,BH,24,y,be_label(i),
    be[i].hp>0?(be[i].boss?C_RED:C_WHITE):C_GRAY);
   bar2(150,y+2,110,be[i].hp,be[i].maxhp,
    be[i].boss?C_RED:C_GREEN);
   snprintf(buf,sizeof(buf),"%d/%d",be[i].hp,be[i].maxhp);
   text_shadow(fbB,BW,BH,266,y,buf,C_GRAY);}
  snprintf(buf,sizeof(buf),"%s%s%s",hero_def?"防御姿态 ":"",
   buff_turns>0?"攻击提升 ":"",def_bonus?"下招+25%":"");
  if(buf[0])text_center(fbB,BW,BH,160,218,buf,C_TEAL);
  if(phase==6)text_center(fbB,BW,BH,160,218,"按 A 继续",C_GOLD);}}

#ifdef HOST_PREVIEW
void battle_debug(int which){
 if(which==1){g_game.wave=1;battle_start(1,0);}
 else if(which==2){g_game.wave=3;battle_start(2,4);
  be[0].hp=be[0].maxhp*55/100;}
 else battle_start(0,0);
 phase=1;sel=1;}
#endif

#ifdef HOST_PREVIEW
/* Formation layout shots: 0=1 enemy 1=2 2=3 3=boss+guard
 * 4=boss+2 guards (summon) 5=target select on 3 6=4 max.
 * Widest sprites on purpose. */
void battle_debug_layout(int which){
 g_game.pet_id=0;
 if(which==3||which==4){g_game.dungeon_id=0;battle_start(2,4);
  if(which==4){add_be(BOSS_GUARD[0],1);summoned=1;}
  be[0].hp=be[0].maxhp*7/10;
  for(int i=1;i<be_n;i++)be[i].hp=be[i].maxhp*4/5;}
 else{battle_start(0,9);
  static const int defs[4]={9,11,8,7};
  int n=which==0?1:which==1?2:which==6?4:3;
  while(be_n<n)add_be(defs[be_n],0);
  be_n=n;
  for(int i=0;i<be_n;i++){be[i].def=defs[i];be[i].boss=0;
   be[i].elite=0;be[i].flash=be[i].kx=be[i].charging=0;
   be[i].hp=be[i].maxhp*(85-i*15)/100;}}
 phase=1;sel=0;msg_t=0;
 if(which==5){phase=2;tgt_sel=2;hero_cmd.cmd=0;hero_cmd.skill=-1;}}
/* Staged animation shots: execute one hero action, freeze mid-anim. */
void battle_debug_charge(void){if(be_n>0)be[0].charging=1;}
void battle_debug_anim(int which){
 g_game.pet_id=-1;battle_start(0,0);
 hero_cmd.actor=0;hero_cmd.target=first_alive();
 if(which==10){hero_cmd.cmd=0;hero_cmd.skill=-1;}
 else if(which==11){hero_cmd.cmd=1;hero_cmd.skill=6;
  g_game.skill_lv[6]=1;g_game.mp=g_game.mpmax;}
 else{hero_cmd.cmd=1;hero_cmd.skill=4;g_game.hp=g_game.hpmax/2;}
 start_exec();
 while(q_i<q_n){Act a=queue[q_i++];exec_act(&a);if(a.actor==0)break;}
 phase=5;anim_t=999;anim_t2=31;hero_pose_t=20;}
/* Host simulation: every class fights field + boss battles with a
 * simple policy, plus unit checks for the fixed bugs. Returns
 * the number of failed checks. */
int battle_selftest(void){
 int fail=0;
 #define CHECK(cond,name) do{printf("SELFTEST %s %s\n",(cond)?"ok":"FAIL",name);\
  if(!(cond))fail++;}while(0)
 for(int c=0;c<4;c++){
  new_game_class(c);g_game.pet_id=0;
  battle_start(0,0);int rounds=0;
  while(alive_enemies()>0&&g_game.hp>0&&rounds<40){
   hero_cmd.actor=0;hero_cmd.target=first_alive();
   if(g_game.hp<g_game.hpmax/3&&g_game.skill_lv[4]>0){
    hero_cmd.cmd=1;hero_cmd.skill=4;}
   else if(g_game.mp>=skill_def(0)->mp){hero_cmd.cmd=1;hero_cmd.skill=0;}
   else{hero_cmd.cmd=0;hero_cmd.skill=-1;}
   start_exec();while(q_i<q_n)exec_act(&queue[q_i++]);rounds++;}
  char nm[64];snprintf(nm,sizeof(nm),"cls%d field battle ends r=%d hp=%d",
   c,rounds,g_game.hp);
  CHECK(alive_enemies()==0||g_game.hp<=0,nm);
  /* boss: geared-up hero must be able to win with heals/potions */
  new_game_class(c);g_game.level=16;g_game.pet_id=2;
  for(int i=0;i<SLOT_N;i++){g_game.equip[i]=make_item(c,i,3,16);
   g_game.equip[i].enh=8;}
  g_game.skill_lv[6]=1;g_game.skill_lv[8]=1;recalc_max(1);
  g_game.dungeon_id=0;battle_start(2,4);rounds=0;
  while(alive_enemies()>0&&g_game.hp>0&&rounds<60){
   hero_cmd.actor=0;hero_cmd.target=0;
   if(be[0].charging){hero_cmd.cmd=3;hero_cmd.skill=-1;}
   else if(g_game.hp<g_game.hpmax*35/100&&g_game.hp_pot>0){
    hero_cmd.cmd=2;hero_cmd.skill=0;}
   else if(g_game.mp>=skill_def(8)->mp&&be[0].hp>0){
    hero_cmd.cmd=1;hero_cmd.skill=8;}
   else if(g_game.mp>=skill_def(0)->mp){hero_cmd.cmd=1;hero_cmd.skill=0;}
   else{hero_cmd.cmd=0;hero_cmd.skill=-1;}
   start_exec();while(q_i<q_n)exec_act(&queue[q_i++]);rounds++;}
  snprintf(nm,sizeof(nm),"cls%d boss winnable r=%d hp=%d/%d",
   c,rounds,g_game.hp,g_game.hpmax);
  CHECK(alive_enemies()==0,nm);}
 /* retarget: dead target must not waste the turn */
 new_game_class(0);g_game.pet_id=-1;battle_start(0,0);
 be_n=2;be[1]=be[0];be[0].hp=0;int hp1=be[1].hp;
 {Act a={0,0,-1,0,58};exec_act(&a);}
 CHECK(be[1].hp<hp1,"retarget dead enemy");
 /* potion: empty hp potion must not drink mp potion */
 new_game_class(0);battle_start(0,0);
 g_game.hp_pot=0;g_game.mp_pot=2;
 {Act a={0,2,0,0,58};exec_act(&a);}
 CHECK(g_game.mp_pot==2,"no wrong-potion drink");
 /* heal % matches description per class */
 new_game_class(3);battle_start(0,0);g_game.hp=100;
 {Act a={0,1,4,0,58};exec_act(&a);}
 CHECK(g_game.hp==100+g_game.hpmax*25/100,"cls3 heal 25%");
 new_game_class(0);battle_start(0,0);g_game.hp=100;
 {Act a={0,1,4,0,58};exec_act(&a);}
 CHECK(g_game.hp==100+g_game.hpmax*22/100,"cls0 heal 22%");
 /* defend stance really reduces */
 new_game_class(0);battle_start(0,0);g_game.hp=1000;hero_def=0;
 hurt_hero(100);int open_dmg=1000-g_game.hp;
 g_game.hp=1000;hero_def=1;hurt_hero(100);int def_dmg=1000-g_game.hp;
 CHECK(def_dmg<open_dmg/2,"defend reduces >50%");
 /* AoE hits everyone, pet types differ */
 new_game_class(2);g_game.skill_lv[2]=1;battle_start(0,0);
 be_n=3;be[1]=be[0];be[2]=be[0];
 int h0=be[0].hp,h1=be[1].hp,h2=be[2].hp;
 {Act a={0,1,2,0,58};exec_act(&a);}
 CHECK(be[0].hp<h0&&be[1].hp<h1&&be[2].hp<h2,"aoe hits all");
 g_game.pet_id=1;be_n=2;be[0].hp=be[1].hp=500;
 {Act a={1,0,0,0,64};exec_act(&a);}
 CHECK(be[1].hp<500,"qinglong pet splash");
 g_game.pet_id=3;g_game.mp=0;be[0].hp=500;
 {Act a={1,0,0,0,64};exec_act(&a);}
 CHECK(g_game.mp>=18,"linghe pet mp restore");
 /* elite scaling */
 new_game_class(0);g_game.battle_elite=1;battle_start(0,0);
 CHECK(be[0].elite==1&&be[0].maxhp>300,"elite scaled");
 g_game.battle_elite=0;
 /* variety: art present, backgrounds distinct per location */
 {int art=1;for(int i=0;i<8;i++)if(!g_assets.enemy_v7_ok[i])art=0;
  for(int i=0;i<DUNGEON_N;i++)if(!g_assets.boss_v7_ok[i])art=0;
  CHECK(art,"12 enemies + 6 boss sprites present");
  int distinct=1;
  for(int i=0;i<TOWN_N;i++)for(int j=i+1;j<TOWN_N;j++)
   if(g_assets.bg_towns[i]==g_assets.bg_towns[j])distinct=0;
  for(int i=0;i<FIELD_N;i++)for(int j=i+1;j<FIELD_N;j++)
   if(g_assets.bg_fields[i]==g_assets.bg_fields[j])distinct=0;
  for(int i=0;i<DUNGEON_N;i++)for(int j=i+1;j<DUNGEON_N;j++)
   if(g_assets.bg_duns[i]==g_assets.bg_duns[j])distinct=0;
  CHECK(distinct,"3 town + 6 field + 6 dungeon bgs distinct");}
 /* every dungeon wave/boss uses valid defs, boss sprite own */
 {int ok=1;Spr *seen[DUNGEON_N];
  for(int d=0;d<DUNGEON_N;d++){
   new_game_class(0);g_game.level=60;g_game.dungeon_id=d;
   g_game.wave=1;battle_start(1,0);
   for(int i=0;i<be_n;i++)if(be[i].def<0||be[i].def>=ENEMY_DEF_N)ok=0;
   g_game.wave=2;battle_start(1,0);
   for(int i=0;i<be_n;i++)if(be[i].def<0||be[i].def>=ENEMY_DEF_N)ok=0;
   battle_start(2,0);
   if(!be[0].boss)ok=0;seen[d]=enemy_spr_e(&be[0]);}
  for(int i=0;i<DUNGEON_N;i++)for(int j=i+1;j<DUNGEON_N;j++)
   if(seen[i]==seen[j])ok=0;
  CHECK(ok,"dungeon waves valid, 6 distinct boss sprites");}
 /* shield block + poison special */
 new_game_class(0);g_game.level=30;recalc_max(1);battle_start(0,7);
 be_n=1;be[0].hp=be[0].maxhp=10000;int sh_hp=be[0].hp;
 hurt_enemy(0,200,0,C_WHITE);
 CHECK(be[0].shield==0&&sh_hp-be[0].hp==100,"shield blocks first hit half");
 new_game_class(0);g_game.level=30;recalc_max(1);
 g_game.field_id=4;battle_start(0,11);be_n=1;hero_dot_t=0;
 for(int t=0;t<40&&hero_dot_t==0;t++){
  g_game.hp=g_game.hpmax;Act a={2,0,0,0,50};exec_act(&a);}
 CHECK(hero_dot_t>0&&hero_dot_kind==3,"snake poison applies DoT");
 /* boss signature: Xiahou Yuan triple arrow fires */
 new_game_class(0);g_game.level=50;recalc_max(1);g_game.dungeon_id=4;
 battle_start(2,0);be_n=1;int sig=0;
 for(int t=0;t<60&&!sig;t++){
  g_game.hp=g_game.hpmax;be[0].hp=be[0].maxhp;be[0].charging=0;
  boss_phase=2;boss_cd=0;Act a={2,0,0,0,50};exec_act(&a);
  if(strstr(msg,"连珠"))sig=1;}
 CHECK(sig,"boss signature skill fires");
 /* formation layout: every slot inside the enemy zone
  * (left>=190 clears pet, right<=396, top>=50 clears banner),
  * width cap honoured, same-row neighbours do not overlap */
 {int ok=1;
  for(int comp=0;comp<7;comp++){battle_debug_layout(comp);
   for(int i=0;i<be_n;i++){Slot sl=enemy_slot(i);
    int w=enemy_draw_w(i),h=enemy_draw_h(i);
    printf("LAYOUT comp%d i%d cx%d feet%d w%d h%d "
     "box[%d,%d]x[%d,%d]\n",comp,i,sl.cx,sl.feet,w,h,
     sl.cx-w/2,sl.cx+w/2,sl.feet-h,sl.feet);
    if(sl.cx-w/2<190||sl.cx+w/2>396||sl.feet-h<50||w>sl.max_w+1)
     ok=0;}
   for(int i=0;i<be_n;i++)for(int j=i+1;j<be_n;j++){
    int dy=enemy_y(i)-enemy_y(j);if(dy<0)dy=-dy;
    if(dy>=10)continue; /* different depth rows may layer */
    int l1=enemy_x(i)-enemy_draw_w(i)/2,r1=enemy_x(i)+enemy_draw_w(i)/2;
    int l2=enemy_x(j)-enemy_draw_w(j)/2,r2=enemy_x(j)+enemy_draw_w(j)/2;
    int ov=(r1<r2?r1:r2)-(l1>l2?l1:l2);
    if(ov>4)ok=0;}}
  CHECK(ok,"formation slots in zone, same-row no overlap");}
 printf("SELFTEST battle %s (%d fails)\n",fail?"FAIL":"PASS",fail);
 return fail;
 #undef CHECK
}
#endif
