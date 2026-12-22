/* 《小小英杰》回合制战斗: solo 剑客 (+ 元神 pet assist) vs 敌群.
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
typedef struct{int type,hp,maxhp,atk,spd,lv,flash,dead_t,charging;} BE;
typedef struct{int actor; /*0 hero 1 pet 2+i enemy*/
 int cmd; /*0 atk 1 skill 2 item 3 defend 4 flee*/ int skill,target,spd;} Act;
static BE be[BE_MAX];static int be_n;
static Act queue[8];static int q_n,q_i;
static int phase; /*0 intro 1 cmd 2 target 3 skillmenu 4 itemmenu 5 exec 6 win 7 lose 8 flee*/
static int sel,tgt_sel,anim_t,msg_t,round_no,shake_b;
static char msg[96];
static Act hero_cmd;
static int hero_def,boss_phase,summoned,buff_turns,def_bonus,hero_pose_t,hero_hurt_t;
static const char *be_names[5]={"黄巾流民","黄巾弓手","游荡狐","黄巾石傀","黄巾渠帅"};
static const char *cmd_names[5]={"攻击","技能","道具","防御","逃跑"};
static const int cmd_icons[5]={ICON_V4_ATTACK,ICON_V4_SKILL,
 ICON_V4_ITEM,ICON_V4_DEFEND,ICON_V4_FLEE};

int battle_active(void){return g_game.battle;}
static void set_msg(const char *s){snprintf(msg,sizeof(msg),"%s",s);msg_t=115;}
static int alive_enemies(void){int n=0;for(int i=0;i<be_n;i++)if(be[i].hp>0)n++;return n;}
static int first_alive(void){for(int i=0;i<be_n;i++)if(be[i].hp>0)return i;return 0;}
static int skill_aoe(int idx){return idx==2||idx==3||idx==6||idx==7;}
static int skill_self(int idx){return idx==4||idx==5||idx==9||idx==11;}

static void add_be(int type,int lvbonus){
 if(be_n>=BE_MAX)return;BE*e=&be[be_n++];memset(e,0,sizeof(*e));
 int lv=g_game.level+lvbonus;e->type=type;e->lv=lv;
 /* Solo tuning: 1-3 enemies, ordinary fight 2-4 rounds,
  * boss ~10-13 rounds with skills + 元神. */
 switch(type){
 case 0:e->maxhp=e->hp=165+lv*14;e->atk=20+lv;e->spd=42;break;
 case 1:e->maxhp=e->hp=140+lv*12;e->atk=19+lv;e->spd=55;break;
 case 2:e->maxhp=e->hp=125+lv*11;e->atk=18+lv;e->spd=68;break;
 case 3:e->maxhp=e->hp=470+lv*36;e->atk=28+lv;e->spd=30;break;
 default:e->maxhp=e->hp=1350+lv*85;e->atk=34+lv;e->spd=50;break;}}

void battle_start(int kind,int marker_type){
 Game*g=&g_game;g->battle=1;g->battle_kind=kind;be_n=0;round_no=1;
 hero_def=0;boss_phase=0;summoned=0;q_n=q_i=0;
 buff_turns=0;def_bonus=0;hero_pose_t=0;hero_hurt_t=0;
 if(kind==2){add_be(4,4);add_be(0,1);}
 else if(kind==1){
  if(g->wave<=1){add_be(0,0);add_be(0,0);add_be(2,0);}
  else{add_be(1,1);add_be(0,1);add_be(3,2);}}
 else{add_be(marker_type,0);
  if(rnd(100)<55)add_be(rnd(3),0);
  if(rnd(100)<20)add_be(rnd(3),0);}
 phase=0;anim_t=50;sel=0;
 g->part_n=g->float_n=g->ring_n=g->bolt_n=0;
 music_play(kind==2?MUS_BOSS:MUS_FIELD);
 if(kind==2)sfx_play(SFX_BOSS);
 set_msg(kind==2?"黄巾渠帅拦住去路!":"遭遇黄巾贼众!");}

static void end_battle(int result){ /*0 win 1 flee 2 lose*/
 Game*g=&g_game;g->battle=0;g->part_n=g->float_n=0;
 if(result==2){int loss=g->gold/20;g->gold-=loss;
  g->hp=g->hpmax/2;g->mp=g->mpmax;
  toast("力竭倒下……被送回洛阳,金币 -%d",loss);
  enter_scene(SCENE_TOWN,200);save_game();return;}
 if(result==1){toast("成功撤退");return;}
 if(g->battle_kind==1){
  if(g->wave>=2){g->wave=3;g->boss_spawned=1;
   toast("寨门洞开,渠帅就在前方!");battle_start(2,4);return;}
  g->wave=2;toast("第一波肃清,第二波守军杀到!");battle_start(1,0);return;}
 if(g->battle_kind==2){
  g->boss_clears++;g->daily_dungeon++;
  if(g->quest_stage==3){g->quest_stage=4;g->quest_count=0;}
  int rating=g->dungeon_hits<=3?0:(g->dungeon_hits<=8?1:2);
  g->settlement=rating+1;music_play(MUS_TOWN);save_game();return;}
 g->marker_n=0;save_game();}

static void rewards(void){
 Game*g=&g_game;int expv=0,gold=0;
 for(int i=0;i<be_n;i++){BE*e=&be[i];
  expv+=e->type==4?900:(e->type==3?260:70+rnd(40));
  gold+=e->type==4?600+rnd(300):(e->type==3?120+rnd(80):24+rnd(36));
  g->kills_total++;quest_on_kill(e->type==4);
  if(e->type==4||rnd(100)<46){int mi=e->type==2?2:(e->type==1?1:0);g->mats[mi]++;}
  if(e->type==4||e->type==3||rnd(100)<38){
   Item it=gen_drop(e->type==4,e->type==3);
   if(g->bag_n<BAG_N){g->bag[g->bag_n++]=it;g->loot=it;g->loot_t=300;}}
  if(e->type==4){g->mats[4]+=2;g->mats[3]++;g->boss_kills++;
   g->manual_pity++;g->pet_pity++;
   if(g->boss_clears==0||rnd(100)<5||g->manual_pity>=10){
    int adv[6]={6,7,8,9,10,11};int mi=adv[rnd(6)];
    g->manual[mi]++;g->manual_pity=0;
    toast("稀有掉落!《%s秘籍》去技能面板研习",SKILLS[mi].name);}}
  if(g->pet_id<0&&(rnd(1000)<(e->type==4?20:5)||(e->type==4&&g->pet_pity>=50))){
   static const char *pn[4]={"灵狐元神","小青龙元神","熊猫元神","灵鹤元神"};
   g->pet_id=rnd(4);g->pet_pity=0;
   toast("元神降临!获得%s,将跟随助战",pn[g->pet_id]);}}
 g->gold+=gold;gain_exp(expv);
 char buf[96];snprintf(buf,sizeof(buf),"胜利!经验+%d 金币+%d",expv,gold);
 set_msg(buf);sfx_play(SFX_LEVEL);}

static int enemy_x(int i){return 298-(i%2)*56-(i/2)*10;}
static int enemy_y(int i){return 206+(i%2)*12;}
static void hurt_enemy(int i,int dmg,int crit,Pix col){
 if(i<0||i>=be_n||be[i].hp<=0)return;BE*e=&be[i];
 e->hp-=dmg;e->flash=8;shake_b=crit?6:3;
 char buf[28];snprintf(buf,sizeof(buf),crit?"暴击 %d":"%d",dmg);
 add_float(enemy_x(i),enemy_y(i)-104,buf,crit?C_ORANGE:C_WHITE,crit);
 burst(enemy_x(i),enemy_y(i)-52,crit?36:22,col,3.2f);
 sfx_play_rate(crit?SFX_CRIT:SFX_HIT,100+rnd(20));
 if(e->hp<=0){e->hp=0;e->dead_t=1;add_ring(enemy_x(i),enemy_y(i),C_GOLD);}}
/* Enemy damage vs the solo hero: atk scaled, defence shaves a
 * quarter -- ordinary enemies land ~15-20, boss ~35-50. */
static void hurt_hero(int raw){Game*g=&g_game;
 int dmg=raw*13/10-pdef()/4;
 if(hero_def)dmg=dmg*35/100;
 if(dmg<3)dmg=3;
 g->hp-=dmg;g->dungeon_hits++;hero_hurt_t=16;
 g->mp=clampi(g->mp+4,0,g->mpmax); /* 受击回蓝 */
 char b[24];snprintf(b,sizeof(b),"-%d",dmg);
 add_float(92,64,b,C_RED,0);burst(92,132,18,C_RED,2.6f);
 shake_b=5;sfx_play(SFX_HURT);}

static int hero_damage(int power_pct){
 int base=patk()*power_pct/100;
 if(buff_turns>0)base=base*135/100;
 if(def_bonus){base=base*125/100;}
 return base;}

static void exec_act(Act*a){
 Game*g=&g_game;char buf[96];
 if(a->actor==0){
  if(a->cmd==3){hero_def=1;def_bonus=1;
   g->mp=clampi(g->mp+20,0,g->mpmax);
   set_msg("剑客凝神防御,法力回复,下招更强");return;}
  if(a->cmd==4){if(g->battle_kind==2){set_msg("渠帅封死了退路!");return;}
   if(rnd(100)<85){phase=8;anim_t=40;set_msg("成功撤退!");}
   else set_msg("撤退失败!");return;}
  if(a->cmd==2){if(a->skill==0&&g->hp_pot>0){g->hp_pot--;
     int h=g->hpmax*45/100;g->hp=clampi(g->hp+h,0,g->hpmax);
     snprintf(buf,sizeof(buf),"剑客使用回血药 +%d",h);set_msg(buf);
     burst(92,124,26,C_GREEN,2.2f);sfx_play(SFX_HEAL);}
    else if(g->mp_pot>0){g->mp_pot--;g->mp=clampi(g->mp+g->mpmax/2,0,g->mpmax);
     set_msg("剑客使用回蓝药");burst(92,124,22,C_BLUE,2.2f);sfx_play(SFX_HEAL);}
    else set_msg("药水不足!");return;}
  int idx=a->cmd==1?a->skill:-1;
  hero_pose_t=30;
  if(idx<0){ /* normal attack: modest damage, refunds MP */
   set_msg("剑客挥剑斩击!");
   int crit=rnd(100)<pcrit();
   int dmg=hero_damage(115)+rnd(16);
   hurt_enemy(a->target,crit?dmg*3/2:dmg,crit,C_CYAN);
   g->mp=clampi(g->mp+12,0,g->mpmax);
   def_bonus=0;sfx_play(SFX_ATK);return;}
  const SkillDef*s=&SKILLS[idx];
  if(g->mp<s->mp){set_msg("法力不足!");return;}
  g->mp-=s->mp;
  if(idx==4){hero_def=1;int h=g->hpmax*22/100;
   g->hp=clampi(g->hp+h,0,g->hpmax);
   snprintf(buf,sizeof(buf),"铁壁剑幕!回复%d并减伤",h);set_msg(buf);
   burst(92,116,30,C_GREEN,2.4f);add_ring(92,208,C_CYAN);
   sfx_play(SFX_HEAL);return;}
  if(idx==5||idx==11){buff_turns=2;
   if(idx==11)g->hp=clampi(g->hp+g->hpmax*15/100,0,g->hpmax);
   set_msg(idx==11?"剑神降临!攻击大涨":"凌波步!攻击提升");
   burst(92,124,34,C_GOLD,3.0f);sfx_play(SFX_CAST);return;}
  if(idx==9){int h=g->hpmax*40/100;g->hp=clampi(g->hp+h,0,g->hpmax);
   buff_turns=2;
   snprintf(buf,sizeof(buf),"不灭剑心!回复%d",h);set_msg(buf);
   burst(92,114,36,C_GREEN,2.6f);add_ring(92,208,C_GREEN);
   sfx_play(SFX_HEAL);return;}
  snprintf(buf,sizeof(buf),"剑客施展《%s》!",s->name);set_msg(buf);
  Pix col=idx==6?C_PURPLE:(idx>=8?C_GOLD:C_CYAN);
  int power=s->power+g->skill_lv[idx]*10;
  if(skill_aoe(idx)){
   int base=hero_damage(power*70/100); /* AoE pays 70% each */
   for(int i=0;i<be_n;i++)if(be[i].hp>0){
    int crit=rnd(100)<pcrit();
    hurt_enemy(i,(base+rnd(18))*(crit?3:2)/2,crit,col);}
   if(idx==6)for(int i=0;i<be_n;i++)if(be[i].hp>0&&g->bolt_n<10){
    Bolt*b=&g->bolts[g->bolt_n++];b->x=enemy_x(i);b->life=16;b->col=C_PURPLE;}
   shake_b=7;
  }else{
   int crit=rnd(100)<pcrit();
   int dmg=hero_damage(power)+rnd(18);
   hurt_enemy(a->target,crit?dmg*3/2:dmg,crit,col);}
  def_bonus=0;
  sfx_play(SFX_CAST);return;}
 if(a->actor==1){ /* 元神 assist */
  if(g->pet_id<0)return;
  int t=first_alive();set_msg("元神助战!");
  hurt_enemy(t,patk()*3/5+36+rnd(20),rnd(100)<15,C_GOLD);
  if(g->hp<g->hpmax*45/100&&rnd(100)<55){
   int h=g->hpmax*12/100;g->hp=clampi(g->hp+h,0,g->hpmax);
   add_float(92,54,"元神治疗",C_GREEN,0);
   burst(92,116,22,C_GREEN,2.0f);sfx_play(SFX_HEAL);}
  return;}
 int i=a->actor-2;if(i<0||i>=be_n||be[i].hp<=0)return;BE*e=&be[i];
 if(e->type==4){
  int hp_pct=e->hp*100/e->maxhp;
  if(e->charging){e->charging=0;
   set_msg("渠帅雷符爆发!");
   for(int k=0;k<3&&g->bolt_n<10;k++){
    Bolt*b=&g->bolts[g->bolt_n++];b->x=62+k*32;b->life=15;b->col=C_PURPLE;}
   hurt_hero(e->atk*17/10);shake_b=9;sfx_play(SFX_THUNDER);return;}
  if(hp_pct<60&&boss_phase==0){boss_phase=1;
   if(!summoned&&be_n<BE_MAX){summoned=1;add_be(0,1);
    set_msg("渠帅召唤黄巾小弟!");sfx_play(SFX_BOSS);return;}}
  if(hp_pct<30&&boss_phase<2){boss_phase=2;
   set_msg("渠帅狂暴!攻击大涨!");shake_b=8;
   hurt_hero(e->atk*14/10);sfx_play(SFX_THUNDER);return;}
  int roll=rnd(100);
  if(roll<26){e->charging=1;
   set_msg("渠帅蓄力雷符……下回合爆发,注意防御!");
   burst(enemy_x(i),enemy_y(i)-90,26,C_PURPLE,2.4f);
   sfx_play(SFX_CAST);return;}
  if(roll<52){set_msg("渠帅砸地重击!");shake_b=9;
   hurt_hero(e->atk*13/10);
   burst(92,204,36,C_ORANGE,3.4f);sfx_play(SFX_BOSS);return;}}
 if(e->type==1&&rnd(100)<40){
  snprintf(buf,sizeof(buf),"%s放冷箭!",be_names[e->type]);
  set_msg(buf);hurt_hero(e->atk*11/10);return;}
 if(e->type==3&&rnd(100)<35){set_msg("石傀重拳砸地!");shake_b=7;
  hurt_hero(e->atk*12/10);return;}
 snprintf(buf,sizeof(buf),"%s发起攻击!",be_names[e->type]);set_msg(buf);
 hurt_hero(e->atk+rnd(8));}

/* Speed order: 元神 64, hero 58, enemies by spd + 0..9.
 * A defend/铁壁剑幕 stance applies from execution start. */
static void start_exec(void){
 q_n=0;
 queue[q_n]=(Act){0,hero_cmd.cmd,hero_cmd.skill,hero_cmd.target,58};q_n++;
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
  if(in->down&KEY_A){sfx_play(SFX_UI);
   int idx=list[clampi(sel,0,n-1)];
   hero_cmd.skill=idx;
   if(skill_aoe(idx)||skill_self(idx)){
    hero_cmd.target=first_alive();start_exec();}
   else{phase=2;tgt_sel=first_alive();}}
  return;}
 if(phase==4){
  if(in->down&KEY_UP||in->down&KEY_DOWN)sel^=1;
  if(in->down&KEY_B){phase=1;sel=2;return;}
  if(in->down&KEY_A){sfx_play(SFX_UI);hero_cmd.skill=sel;start_exec();}
  return;}
 if(phase==2){
  if(in->down&KEY_LEFT||in->down&KEY_UP){
   do{tgt_sel=(tgt_sel+be_n-1)%be_n;}while(be[tgt_sel].hp<=0);}
  if(in->down&KEY_RIGHT||in->down&KEY_DOWN){
   do{tgt_sel=(tgt_sel+1)%be_n;}while(be[tgt_sel].hp<=0);}
  if(in->down&KEY_B){phase=1;sel=hero_cmd.cmd==1?1:0;return;}
  if(in->down&KEY_A){hero_cmd.target=tgt_sel;sfx_play(SFX_UI);start_exec();}
  return;}}

static Spr *enemy_spr(int type){
 switch(type){
 case 0:return &g_assets.soldier;
 case 1:return &g_assets.archer;
 case 2:return &g_assets.fox;
 case 3:return &g_assets.golem;
 default:return &g_assets.boss;}}
static int enemy_h(int type){
 return type==4?144:(type==3?116:(type==2?62:94));}

void battle_update_draw(const Input *in){
 Game*g=&g_game;
 if(msg_t>0)msg_t--;
 if(shake_b>0)shake_b--;
 if(hero_pose_t>0)hero_pose_t--;
 if(hero_hurt_t>0)hero_hurt_t--;
 for(int i=0;i<be_n;i++){if(be[i].flash>0)be[i].flash--;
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
 if(g->frame%9==0&&g->part_n<200){Part*p=&g->parts[g->part_n++];
  p->x=rnd(TW);p->y=TH;p->vx=0.2f;p->vy=-0.7f;p->life=p->max=90;
  p->size=1;p->col=C_ORANGE;}
 if(phase==0){if(--anim_t<=0){phase=1;sel=0;}}
 else if(phase>=1&&phase<=4)cmd_input(in);
 else if(phase==5){
  if(--anim_t<=0){
   if(alive_enemies()==0){rewards();phase=6;anim_t=95;}
   else if(g->hp<=0){phase=7;anim_t=85;set_msg("剑客倒下了……");}
   else if(q_i>=q_n){round_no++;sel=0;phase=1;
    if(buff_turns>0)buff_turns--;
    g->mp=clampi(g->mp+8,0,g->mpmax);
    char buf[48];snprintf(buf,sizeof(buf),"第 %d 回合",round_no);set_msg(buf);}
   else{exec_act(&queue[q_i++]);anim_t=50;}}}
 else if(phase==6){if(--anim_t<=0||(in->down&KEY_A))end_battle(0);}
 else if(phase==7){if(--anim_t<=0)end_battle(2);}
 else if(phase==8){if(--anim_t<=0)end_battle(1);}
 /* ---- draw top ---- */
 Pix*bbg=g->battle_kind==0?g_assets.bg_field:g_assets.bg_battle;
 int bw=g->battle_kind==0?g_assets.w_field:g_assets.w_battle;
 int shx=shake_b?(rnd(shake_b*2+1)-shake_b):0;
 render_draw_bg(bbg,bw,240,
  clampi((bw-TW)/2+shx,0,bw>TW?bw-TW:0));
 int bob=(g->frame/16)%2?0:-2;
 render_draw_shadow(92,212,38,7,135);
 if(g->equip[0].enh>=10)fb_circle_a(fbT,TW,TH,92,148,56,
  g->equip[0].enh>=15?C_GOLD:C_PURPLE,50);
 else if(g->equip[0].enh>=5)fb_circle_a(fbT,TW,TH,92,148,50,C_BLUE,44);
 if(hero_def)fb_circle_a(fbT,TW,TH,92,148,60,C_CYAN,42);
 if(buff_turns>0)fb_circle_a(fbT,TW,TH,92,148,64,C_GOLD,34);
 Spr*hero=&g_assets.hero[0];
 if(hero_hurt_t>6)hero=&g_assets.hero[5];
 else if(hero_pose_t>12)
  hero=&g_assets.hero[(hero_cmd.cmd==1&&hero_cmd.skill>=0&&
   !skill_aoe(hero_cmd.skill)&&hero_cmd.skill!=0&&hero_cmd.skill!=1)?4:3];
 render_draw_sprite_ex(hero,92,210+bob,134,0,0,0,g->hp>0?255:90);
 draw_name_pill(92,64,"剑客",C_GOLD);
 if(buff_turns>0){char b[24];snprintf(b,sizeof(b),"攻击提升 %d回合",buff_turns);
  draw_name_pill(92,44,b,C_GOLD);}
 if(g->pet_id>=0&&g_assets.pet_ok){
  render_draw_shadow(154,224,17,4,110);
  render_draw_sprite(&g_assets.pet,154,222+bob,50,0);
  draw_name_pill(154,160,"元神",C_GOLD);}
 for(int i=0;i<be_n;i++){BE*e=&be[i];
  int ex=enemy_x(i),ey=enemy_y(i),h=enemy_h(e->type);
  if(e->hp<=0&&e->dead_t>34)continue;
  render_draw_shadow(ex,ey+3,h/3,6,130);
  u32 tint=0;int blend=0,alpha=255;
  if(e->flash>0){tint=0xFFFFFF;blend=205;}
  if(e->hp<=0)alpha=255-e->dead_t*7;
  if(e->charging){tint=0xC864FF;blend=70;}
  render_draw_sprite_ex(enemy_spr(e->type),ex,
   ey+((g->frame/14+i)%2?0:-2),h,0,tint,blend,alpha<0?0:alpha);
  if(e->hp>0){
   draw_name_pill(ex,ey-h-26-(i%2)*18,be_names[e->type],e->type==4?C_RED:C_WHITE);
   int w=e->type==4?82:54;
   fb_rect(fbT,TW,TH,ex-w/2,ey-h-13,w,6,RGB(20,16,28));
   fb_rect(fbT,TW,TH,ex-w/2+1,ey-h-12,(w-2)*e->hp/e->maxhp,4,
    e->type==4?C_RED:C_GREEN);
   if(e->charging)text_big(fbT,TW,TH,ex,ey-h-52,"蓄力!",C_PURPLE,2);
   if(phase==2&&tgt_sel==i){
    int pu=4+((g->frame/6)%4);
    fb_frame(fbT,TW,TH,ex-32-pu,ey-h-6,64+pu*2,h+12,C_GOLD);
    text_big(fbT,TW,TH,ex,ey-h-50,"▼",C_GOLD,2);}}}
 for(int i=0;i<g->bolt_n;i++){Bolt*b=&g->bolts[i];
  for(int y=6;y<200;y+=9){int off=((y*37+g->frame*61)%17)-8;
   fb_line(fbT,TW,TH,(int)b->x+off,y,(int)b->x-off,y+9,b->col,3);}
  fb_ellipse_a(fbT,TW,TH,(int)b->x,206,36,8,b->col,110);}
 for(int i=0;i<g->ring_n;i++){Ring*r=&g->rings[i];
  fb_ellipse_a(fbT,TW,TH,(int)r->x,(int)r->y,r->r,r->r/4+2,r->col,160);}
 for(int i=0;i<g->part_n;i++){Part*p=&g->parts[i];
  fb_circle_a(fbT,TW,TH,(int)p->x,(int)p->y,p->size,p->col,210);}
 for(int i=0;i<g->float_n;i++){Floater*f=&g->floats[i];
  if(f->big)text_big(fbT,TW,TH,(int)f->x,(int)f->y,f->txt,f->col,2);
  else text_center(fbT,TW,TH,(int)f->x,(int)f->y,f->txt,f->col);}
 /* round banner + action order preview */
 fb_rect_a(fbT,TW,TH,96,4,208,19,C_DARK,185);
 fb_frame(fbT,TW,TH,96,4,208,19,RGB(220,178,92));
 char buf[110];
 const char *order=g->pet_id>=0?"元神→剑客→敌":"剑客→敌";
 snprintf(buf,sizeof(buf),"回合 %d · %s · %s",round_no,
  phase==1?"剑客指令":phase==2?"选择目标":
  phase==3?"选择技能":phase==4?"选择道具":"行动中",order);
 text_center(fbT,TW,TH,200,8,buf,C_GOLD);
 if(msg_t>0){int w=text_width(msg,1)+24;if(w>360)w=360;
  fb_rect_a(fbT,TW,TH,200-w/2,27,w,20,C_DARK,195);
  fb_frame(fbT,TW,TH,200-w/2,27,w,20,C_GOLD);
  text_center(fbT,TW,TH,200,31,msg,C_WHITE);}
 if(phase==0)text_big(fbT,TW,TH,200,96,
  g->battle_kind==2?"黄巾渠帅":"遭遇战!",C_RED,3);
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
 draw_cmd_icon(1,16,15,34,15,0);
 snprintf(buf,sizeof(buf),"剑客 Lv.%d",g->level);
 text_shadow(fbB,BW,BH,58,13,buf,C_GOLD);
 snprintf(buf,sizeof(buf),"HP %d/%d",g->hp,g->hpmax);
 text_shadow(fbB,BW,BH,132,13,buf,C_WHITE);
 bar2(58,29,136,g->hp,g->hpmax,RGB(80,220,95));
 snprintf(buf,sizeof(buf),"MP %d/%d",g->mp,g->mpmax);
 text_shadow(fbB,BW,BH,58,42,buf,C_WHITE);
 snprintf(buf,sizeof(buf),"药x%d 蓝x%d",g->hp_pot,g->mp_pot);
 text_shadow(fbB,BW,BH,142,42,buf,C_TEAL);
 bar2(58,57,136,g->mp,g->mpmax,RGB(80,150,255));
 fb_panel(fbB,BW,BH,216,8,94,64);
 draw_cmd_icon(1,224,14,32,ICON_V4_PET,g->pet_id>=0);
 if(g->pet_id<0)fb_rect_a(fbB,BW,BH,224,14,32,32,C_BLACK,150);
 text_shadow(fbB,BW,BH,264,16,"元神",C_GOLD);
 text_shadow(fbB,BW,BH,224,52,
  g->pet_id>=0?"自动助战":"未获得",g->pet_id>=0?C_TEAL:C_GRAY);
 fb_panel(fbB,BW,BH,10,82,300,150);
 if(phase==1){
  static const char *cmd_desc[5][2]={
   {"挥剑斩击,回法力12","单体115%"},
   {"施展已学剑技","12式剑技"},
   {"使用药水回复","回血与回蓝"},
   {"减伤65%回法力20","下招伤害+25%"},
   {"85%成功撤退","渠帅战不可逃"}};
  text_shadow(fbB,BW,BH,22,90,"剑客的指令",C_GOLD);
  for(int i=0;i<5;i++){int y=108+i*23;
   if(i==sel){fb_rect_a(fbB,BW,BH,18,y,148,21,C_PANEL2,240);
    fb_frame(fbB,BW,BH,18,y,148,21,C_GOLD);}
   draw_cmd_icon(1,23,y+1,19,cmd_icons[i],i==sel);
   text_shadow(fbB,BW,BH,50,y+4,cmd_names[i],i==sel?C_GOLD:C_WHITE);}
  fb_frame(fbB,BW,BH,178,102,124,120,RGB(150,112,52));
  draw_cmd_icon(1,217,108,46,cmd_icons[sel],1);
  text_center(fbB,BW,BH,240,160,cmd_names[sel],C_GOLD);
  if(sel==2){
   snprintf(buf,sizeof(buf),"回血药 x%d",g->hp_pot);
   text_center(fbB,BW,BH,240,178,buf,C_WHITE);
   snprintf(buf,sizeof(buf),"回蓝药 x%d",g->mp_pot);
   text_center(fbB,BW,BH,240,194,buf,C_WHITE);}
  else{
   text_center(fbB,BW,BH,240,178,cmd_desc[sel][0],C_WHITE);
   text_center(fbB,BW,BH,240,194,cmd_desc[sel][1],C_GRAY);}
  text_center(fbB,BW,BH,240,212,"↑↓选择 A确认",C_GRAY);}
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
   snprintf(buf,sizeof(buf),"%s Lv.%d 法力%d",SKILLS[idx].name,
    g->skill_lv[idx],SKILLS[idx].mp);
   text_shadow(fbB,BW,BH,46,y+3,buf,
    g->mp>=SKILLS[idx].mp?(i==sel?C_GOLD:C_WHITE):C_GRAY);
   text_shadow(fbB,BW,BH,190,y+3,SKILLS[idx].desc,C_GRAY);}
  if(n>0){int idx=list[clampi(sel,0,n-1)];
   if(SKILLS[idx].power>0){
    int est=hero_damage(skill_aoe(idx)?
     (SKILLS[idx].power+g->skill_lv[idx]*10)*70/100:
     SKILLS[idx].power+g->skill_lv[idx]*10);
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
  text_shadow(fbB,BW,BH,22,196,"铁壁剑幕也可回复生命",C_TEAL);
  text_shadow(fbB,BW,BH,22,214,"药水在商店购买",C_GRAY);}
 else if(phase==2){
  text_shadow(fbB,BW,BH,22,90,"选择攻击目标",C_GOLD);
  if(hero_cmd.cmd==1&&hero_cmd.skill>=0)
   draw_skill_icon(1,22,112,32,hero_cmd.skill,1);
  else draw_cmd_icon(1,22,112,32,ICON_V4_ATTACK,1);
  text_shadow(fbB,BW,BH,64,118,"←→切换  A确认  B返回",C_WHITE);
  snprintf(buf,sizeof(buf),"目标:%s HP %d/%d",be_names[be[tgt_sel].type],
   be[tgt_sel].hp,be[tgt_sel].maxhp);
  text_shadow(fbB,BW,BH,64,146,buf,C_RED);
  int est=hero_cmd.cmd==1&&hero_cmd.skill>=0?
   hero_damage(SKILLS[hero_cmd.skill].power+
    g->skill_lv[hero_cmd.skill]*10):hero_damage(115);
  snprintf(buf,sizeof(buf),"预估伤害约 %d",est);
  text_shadow(fbB,BW,BH,64,168,buf,C_TEAL);}
 else{
  text_center(fbB,BW,BH,160,128,msg,C_WHITE);
  if(phase==6)text_center(fbB,BW,BH,160,166,"按 A 继续",C_GOLD);}}

#ifdef HOST_PREVIEW
void battle_debug(int which){
 if(which==1){g_game.wave=1;battle_start(1,0);}
 else if(which==2){g_game.wave=3;battle_start(2,4);
  be[0].hp=be[0].maxhp*55/100;}
 else battle_start(0,0);
 phase=1;sel=1;}
#endif
