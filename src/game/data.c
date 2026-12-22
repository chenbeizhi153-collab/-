/* Data tables + progression rules: 12 sword skills, equipment
 * generation with one shared can_equip() check (drop/shop/craft/
 * wear all route here), quests, leveling. */
#include <stdio.h>
#include <string.h>
#include <stdarg.h>
#include "game.h"

int rnd(int n){Game*g=&g_game;g->rng=g->rng*1664525u+1013904223u;
 return n>0?(int)((g->rng>>16)%(u32)n):0;}

const char *SLOT_NAMES[SLOT_N]={"武器","头盔","胸甲","护腿","战靴","护腕","项链","戒指"};
const char *CLS_NAMES[4]={"剑客","豪杰","阴阳师","仙术士"};
const char *QUAL_NAMES[QUAL_N]={"普通","精良","稀有","史诗","传说","秘宝"};
const char *MAT_NAMES[5]={"铁矿","灵木","兽皮","玉石","强化石"};

/* The protagonist's 12 sword skills, all turn-based commands.
 * power = % of 攻击 (群攻 skills pay 70% per target in battle).
 * 凌波步/剑神降临 are 2-round buffs; 铁壁剑幕/不灭剑心 heal. */
const SkillDef SKILLS[SKILL_N]={
 {"疾风斩","单体130%剑气",0,1,130,8,0},
 {"破军突","单体160%突进斩",0,3,160,12,0},
 {"回风剑","全体110%旋身剑舞",0,5,110,16,0},
 {"剑气纵横","全体130%剑气波",1,7,130,20,0},
 {"铁壁剑幕","回22%生命+本回合减伤70%",2,9,0,18,0},
 {"凌波步","攻击+35%持续2回合",0,10,0,14,0},
 {"雷霆剑诀","全体170%雷霆轰击",1,12,170,30,1},
 {"万剑归宗","全体200%剑雨",1,14,200,40,1},
 {"苍龙破","单体280%苍龙剑气",1,16,280,42,1},
 {"不灭剑心","回40%生命+攻击提升",2,18,0,40,1},
 {"斩天拔剑","单体340%毁灭一剑",1,20,340,52,1},
 {"剑神降临","回15%+攻击大涨2回合",2,22,0,64,1},
};

void toast(const char *fmt,...){
 va_list ap;va_start(ap,fmt);
 vsnprintf(g_game.toast,sizeof(g_game.toast),fmt,ap);va_end(ap);
 g_game.toast_t=210;}

int exp_need(int lv){return 160+lv*lv*14;}

static int equip_sum(int which){int s=0;Game*g=&g_game;
 for(int i=0;i<SLOT_N;i++){Item*it=&g->equip[i];if(it->slot<0)continue;
  if(which==0)s+=it->atk+(it->slot==0?it->enh*2:0);
  else if(which==1)s+=it->def+((it->slot>=1&&it->slot<=5)?it->enh:0);
  else if(which==2)s+=it->hp+it->enh*3;
  else if(which==3)s+=it->mp+it->enh;
  else s+=it->crit;}
 return s;}
int patk(void){Game*g=&g_game;
 int a=12+g->level*2+equip_sum(0);
 return a;}
int pdef(void){return 6+g_game.level+equip_sum(1);}
int pcrit(void){int c=5+equip_sum(4);return c>60?60:c;}
static void recalc_max(int heal_full){Game*g=&g_game;
 int oh=g->hpmax,om=g->mpmax;
 g->hpmax=220+g->level*24+equip_sum(2);
 g->mpmax=80+g->level*8+equip_sum(3);
 if(heal_full){g->hp=g->hpmax;g->mp=g->mpmax;}
 else{if(g->hpmax>oh)g->hp+=g->hpmax-oh;
      if(g->mpmax>om)g->mp+=g->mpmax-om;
      if(g->hp>g->hpmax)g->hp=g->hpmax;
      if(g->mp>g->mpmax)g->mp=g->mpmax;}}

void gain_exp(int v){Game*g=&g_game;g->exp+=v;
 while(g->exp>=exp_need(g->level)){g->exp-=exp_need(g->level);g->level++;
  g->skill_points+=2;recalc_max(1);
  toast("升级到 Lv.%d!技能点 +2",g->level);
  add_float(g->px,GROUND_Y-96,"升级!",(Pix)0xFF3CC8FFu,1);
  burst(g->px,GROUND_Y-40,42,(Pix)0xFF3CC8FFu,3.0f);
  add_ring(g->px,GROUND_Y-4,(Pix)0xFF3CC8FFu);}}

/* ---- equipment generation: unique name+icon per slot/quality ---- */
static const char *sword_names[SLOT_N][QUAL_N]={
 {"铁剑","青锋剑","寒霜剑","紫电剑","苍龙剑","轩辕剑"},
 {"布巾","铁盔","银羽盔","紫金冠","龙鳞盔","天罡冠"},
 {"布衣","皮甲","锁子甲","紫绶战袍","苍龙战甲","轩辕战袍"},
 {"布裤","皮护腿","铁护腿","紫纹护腿","龙鳞护腿","天罡护腿"},
 {"草鞋","疾风靴","踏云靴","紫电靴","苍龙靴","凌霄靴"},
 {"布护腕","铁护腕","银丝护腕","紫金护腕","龙鳞护腕","天罡护腕"},
 {"木牌项链","玉坠","寒玉项链","紫晶项链","苍龙之心","轩辕玉佩"},
 {"铜戒指","银戒指","碧玉戒","紫晶戒","苍龙戒","轩辕戒"}};
static const char *other_weapon[3][QUAL_N]={
 {"铁斧","开山斧","裂地斧","紫电斧","盘古斧","开天斧"},
 {"纸扇","羽扇","朱雀扇","紫霞扇","凤凰扇","太极扇"},
 {"木杖","灵木杖","寒玉杖","紫霞杖","星河杖","太虚杖"}};

Item make_item(int cls,int slot,int quality,int lv){
 Item it;memset(&it,0,sizeof(it));
 quality=clampi(quality,0,QUAL_N-1);slot=clampi(slot,0,SLOT_N-1);
 it.slot=(s16)slot;it.cls=(s16)cls;it.quality=(s16)quality;
 it.req_lv=(s16)(quality==0?1:quality*4);
 if(it.req_lv>lv&&lv>0)it.req_lv=(s16)lv; /* drops stay wearable-ish */
 it.icon=(s16)(slot*QUAL_N+quality+(cls>0&&slot==0?48:0));
 if(slot==0&&cls>0)snprintf(it.name,sizeof(it.name),"%s",other_weapon[cls-1][quality]);
 else if(cls>0&&slot<6)snprintf(it.name,sizeof(it.name),"%s%s",CLS_NAMES[cls],sword_names[slot][quality]);
 else snprintf(it.name,sizeof(it.name),"%s",sword_names[slot][quality]);
 int q=quality;
 static const int base_atk[SLOT_N]={14,0,1,0,0,2,3,4};
 static const int base_def[SLOT_N]={0,3,7,5,3,2,1,1};
 it.atk=(s16)(base_atk[slot]+(slot==0?q*q*3+q*4:q*2)+rnd(3));
 it.def=(s16)(base_def[slot]+q*3+rnd(3));
 it.hp=(s16)(8+q*15+rnd(10));
 it.mp=(s16)(4+q*9+rnd(6));
 it.crit=(s16)(q+rnd(2));
 return it;}

/* One shared restriction check for drop/shop/craft/wear. */
int can_equip(const Item *it,char *reason,int reason_sz){
 if(!it||it->slot<0){if(reason)snprintf(reason,reason_sz,"空物品");return 0;}
 if(it->cls>=0&&it->cls!=0){ /* player is 剑客 (cls 0) */
  if(reason)snprintf(reason,reason_sz,"%s专用,剑客不可装备",CLS_NAMES[it->cls]);
  return 0;}
 if(g_game.level<it->req_lv){
  if(reason)snprintf(reason,reason_sz,"需要 Lv.%d",it->req_lv);
  return 0;}
 if(reason)snprintf(reason,reason_sz,"可装备");
 return 1;}

Item gen_drop(int boss,int elite){
 int cls=(rnd(100)<90)?0:rnd(4);       /* solo: mostly own class */
 int slot=rnd(SLOT_N);
 int q;
 if(boss)q=rnd(100)<18?4:3;            /* 史诗为主,小概率传说 */
 else if(elite)q=rnd(100)<30?2:1;
 else{int r=rnd(100);q=r<46?0:(r<82?1:(r<97?2:3));}
 return make_item(cls,slot,q,g_game.level+2);}

int item_power(const Item *it){
 if(!it||it->slot<0)return 0;
 return it->atk*3+it->def*2+it->hp/4+it->mp/3+it->crit*4+it->enh*9;}

/* ---- main quest chain ---- */
static const char *quest_titles[]={
 "主线·洛水初鸣","主线·洛水初鸣","主线·黄巾之患","主线·黄巾之患",
 "主线·凯旋洛阳","主线·完成"};
static const char *quest_descs[]={
 "与洛阳令对话",
 "去洛水原野击败黄巾流民 0/5",
 "采集灵木药草 0/3 后回城",
 "进入黄巾寨,击败黄巾渠帅",
 "回洛阳向洛阳令复命",
 "黄巾之患已平,自由探索"};
const char *quest_title(void){return quest_titles[clampi(g_game.quest_stage,0,5)];}
const char *quest_desc(void){
 static char buf[96];Game*g=&g_game;
 if(g->quest_stage==1)snprintf(buf,sizeof(buf),"去洛水原野击败敌人 %d/5",g->quest_count);
 else if(g->quest_stage==2)snprintf(buf,sizeof(buf),"在原野采集材料 %d/3",g->quest_count);
 else snprintf(buf,sizeof(buf),"%s",quest_descs[clampi(g->quest_stage,0,5)]);
 return buf;}

void quest_on_kill(int boss){Game*g=&g_game;
 g->daily_kill++;
 if(g->quest_stage==1&&!boss){g->quest_count++;
  if(g->quest_count>=5){g->quest_stage=2;g->quest_count=0;
   g->gold+=200;gain_exp(180);
   toast("任务完成:金币+200,采集材料 0/3");}}}
void quest_on_gather(void){Game*g=&g_game;
 g->daily_gather++;
 if(g->quest_stage==2){g->quest_count++;
  if(g->quest_count>=3){g->quest_stage=3;g->quest_count=0;
   g->gold+=200;gain_exp(180);
   toast("任务完成:前往原野东侧黄巾寨!");}}}
void quest_on_craft(void){g_game.daily_craft++;}

/* ---- new game: Lv.10 solo swordman, no pet yet ----
 * Extra potions and pre-learned 铁壁剑幕 (heal+defend, slotted
 * on R) replace the old second hero's healing output. */
void new_game_state(void){Game*g=&g_game;
 Scene keep_scene=g->scene;int keep_frame=g->frame;u32 keep_rng=g->rng;
 int keep_save=g->save_exists;
 memset(g,0,sizeof(*g));
 g->scene=keep_scene;g->frame=keep_frame;g->rng=keep_rng?keep_rng:0x1234567u;
 g->save_exists=keep_save;
 g->level=10;g->exp=120;g->gold=1500;g->hp_pot=8;g->mp_pot=5;
 g->facing=1;g->px=200;
 g->pet_id=-1; /* no starting pet: low-rate drop only */
 g->dlg_npc=-1;g->tab=0;g->panel=0;g->sel=0;
 for(int i=0;i<SLOT_N;i++){
  g->equip[i]=make_item(0,i,i==0?2:1,g->level);
  g->equip[i].enh=(s16)(i==0?5:(i==2?3:1));}
 /* bag: spare sword gear for the one protagonist */
 g->bag[g->bag_n++]=make_item(0,0,3,14);
 g->bag[g->bag_n++]=make_item(0,2,2,10);
 g->bag[g->bag_n++]=make_item(0,6,2,10);
 g->bag[g->bag_n++]=make_item(0,7,2,10);
 g->bag[g->bag_n++]=make_item(0,4,4,20); /* 传说靴,等级不足演示 */
 g->mats[0]=6;g->mats[1]=5;g->mats[2]=4;g->mats[3]=2;g->mats[4]=8;
 g->skill_lv[0]=2;g->skill_lv[1]=1;g->skill_lv[2]=1;
 g->skill_lv[4]=1; /* 铁壁剑幕: solo heal, learned from the start */
 g->skill_points=4;
 g->quest_stage=0;g->quest_count=0;
 recalc_max(1);
}
