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

const LocDef TOWNS[TOWN_N]={{"洛阳",1,"秘籍与强化之都"},{"成都",12,"打造采集之城"},{"建业",24,"商贸水乡之城"}};
const LocDef FIELDS[FIELD_N]={{"洛水原野",1,"黄巾流民出没"},{"嵩山麓",8,"山贼与石傀"},{"蜀道",16,"险道伏兵"},{"锦官原野",20,"蜀中精怪"},{"江东水泽",28,"水贼与灵狐"},{"赤壁江岸",36,"江岸战魂"}};
const LocDef DUNGEONS[DUNGEON_N]={{"黄巾寨",10,"两波守军+渠帅"},{"虎牢关",18,"雄关守将"},{"长坂坡",26,"长坂追兵"},{"赤壁水寨",34,"水寨火攻"},{"定军山",42,"山地伏击"},{"五丈原",50,"星落五丈原"}};
const char *BOSS_NAMES[DUNGEON_N]={"黄巾渠帅","华雄","夏侯惇","周瑜幻影","夏侯渊","司马懿幻影"};
const char *SUBJOB_NAMES[3]={"采药","采矿","打造"};
const char *loc_name(void){Game*g=&g_game;
 return g->scene==SCENE_TOWN?TOWNS[clampi(g->town_id,0,2)].name:
  g->scene==SCENE_FIELD?FIELDS[clampi(g->field_id,0,5)].name:
  DUNGEONS[clampi(g->dungeon_id,0,5)].name;}
void subjob_gain(int job,int v){Game*g=&g_game;if(job<0||job>2)return;
 g->sub_exp[job]+=v;while(g->sub_exp[job]>=20+g->sub_lv[job]*15){
  g->sub_exp[job]-=20+g->sub_lv[job]*15;g->sub_lv[job]++;
  toast("副职%s提升到 Lv.%d",SUBJOB_NAMES[job],g->sub_lv[job]+1);}}
const SkillDef *skill_def_cls(int cls,int idx){
 return &SKILLS_ALL[clampi(cls,0,3)][clampi(idx,0,SKILL_N-1)];}
const SkillDef *skill_def(int idx){return skill_def_cls(g_game.cls,idx);}
/* The one place class identity becomes pixels: every screen draws
 * hero_spr(pose), never a fixed class sprite. */
Spr *hero_spr(int pose){
 return &g_assets.hero[clampi(g_game.cls,0,3)][clampi(pose,0,5)];}
static const char *CLS_WEAPON[4]={"长剑","大斧","羽扇","法杖"};
static const char *CLS_ATK_VERB[4]=
 {"挥动长剑斩击","抡起大斧劈砍","羽扇挥出风刃","法杖射出圣光"};
static const char *CLS_ROLE[4]=
 {"剑气纵横·均衡输出","血厚攻高·开山裂地","风火雷阵·全体法术","圣光甘霖·治疗续航"};
const char *cls_weapon_name(int cls){return CLS_WEAPON[clampi(cls,0,3)];}
const char *cls_attack_verb(int cls){return CLS_ATK_VERB[clampi(cls,0,3)];}
const char *cls_role_desc(int cls){return CLS_ROLE[clampi(cls,0,3)];}
/* 4 classes x 12 skills: 6 basic (points) + 6 advanced (秘籍).
 * Indices 4/9 heal, 5/11 buff, 2/3/6/7 AoE for every class. */
const SkillDef SKILLS_ALL[4][SKILL_N]={
 {{"疾风斩","单体130%剑气",0,1,130,8,0},{"破军突","单体160%突进斩",0,3,160,12,0},
  {"回风剑","全体110%旋身剑舞",0,5,110,16,0},{"剑气纵横","全体130%剑气波",1,7,130,20,0},
  {"铁壁剑幕","回22%生命+减伤",2,9,0,18,0},{"凌波步","攻击+35%持续2回合",0,10,0,14,0},
  {"雷霆剑诀","全体170%雷霆轰击",1,12,170,30,1},{"万剑归宗","全体200%剑雨",1,14,200,40,1},
  {"苍龙破","单体280%苍龙剑气",1,16,280,42,1},{"不灭剑心","回40%生命+攻击提升",2,18,0,40,1},
  {"斩天拔剑","单体340%毁灭一剑",1,20,340,52,1},{"剑神降临","回15%+攻击大涨2回合",2,22,0,64,1}},
 {{"开山劈","单体140%斧劈",0,1,140,8,0},{"裂地击","单体165%震地",0,3,165,12,0},
  {"旋风斧","全体115%旋风",0,5,115,16,0},{"崩山式","全体135%崩山",1,7,135,20,0},
  {"不动如山","回22%生命+减伤",2,9,0,18,0},{"狂战怒吼","攻击+35%持续2回合",0,10,0,14,0},
  {"天崩地裂","全体175%地裂",1,12,175,30,1},{"盘古开天","全体205%开天斧",1,14,205,40,1},
  {"刑天舞干戚","单体290%战神斧",1,16,290,42,1},{"不屈战魂","回40%生命+攻击提升",2,18,0,40,1},
  {"开天一斧","单体350%毁灭斧",1,20,350,52,1},{"战神附体","回15%+攻击大涨2回合",2,22,0,64,1}},
 {{"风刃扇","单体130%风刃",0,1,130,8,0},{"火羽扇","单体160%火羽",0,3,160,12,0},
  {"旋风阵","全体115%旋风阵",0,5,115,16,0},{"冰霜阵","全体135%冰霜",1,7,135,20,0},
  {"阴阳结界","回22%生命+减伤",2,9,0,18,0},{"太极步","攻击+35%持续2回合",0,10,0,14,0},
  {"雷霆阵","全体175%雷阵",1,12,175,30,1},{"八卦天火","全体205%天火",1,14,205,40,1},
  {"朱雀焚天","单体285%朱雀火",1,16,285,42,1},{"阴阳调和","回40%生命+攻击提升",2,18,0,40,1},
  {"太极灭世","单体345%太极图",1,20,345,52,1},{"天师降临","回15%+攻击大涨2回合",2,22,0,64,1}},
 {{"圣光弹","单体130%圣光",0,1,130,8,0},{"雷光杖","单体160%雷光",0,3,160,12,0},
  {"甘霖术","全体110%甘霖",0,5,110,16,0},{"冰封千里","全体135%冰封",1,7,135,20,0},
  {"回春术","回25%生命+减伤",2,9,0,18,0},{"仙风云体","攻击+35%持续2回合",0,10,0,14,0},
  {"雷霆万钧","全体175%天雷",1,12,175,30,1},{"陨星天降","全体205%陨星",1,14,205,40,1},
  {"灵鹤破空","单体285%灵鹤",1,16,285,42,1},{"天降甘霖","回45%生命+攻击提升",2,18,0,40,1},
  {"太虚神雷","单体345%神雷",1,20,345,52,1},{"羽化登仙","回15%+攻击大涨2回合",2,22,0,64,1}}};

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
int set_bonus_count(void){int n=0;Game*g=&g_game;
 for(int i=0;i<SLOT_N;i++)if(g->equip[i].slot>=0&&g->equip[i].quality>=3)n++;
 return n;}
int patk(void){Game*g=&g_game;
 int a=12+g->level*2+equip_sum(0)+(g->cls==1?4:(g->cls>0?2:0));
 if(set_bonus_count()>=4)a+=a/10; /* 史诗套装4件:攻击+10% */
 return a;}
int pdef(void){int d=6+g_game.level+equip_sum(1);
 if(set_bonus_count()>=6)d+=8; /* 史诗套装6件:防御+8 */
 return d;}
static const char *PET_NAMES[4]={"灵狐元神","小青龙元神","熊猫元神","灵鹤元神"};
const char *pet_name(int id){return PET_NAMES[clampi(id,0,3)];}
const char *player_title(void){Game*g=&g_game;int clears=0;
 for(int i=0;i<DUNGEON_N;i++)clears+=g->dungeon_clears[i];
 if(clears>=12||g->level>=50)return "天下英杰";
 if(clears>=6)return "副本征服者";
 if(clears>=3)return "黄巾克星";
 if(g->kills_total>=100)return "百战之士";
 if(g->crafts_total>=10)return "巧手匠人";
 if(g->pet_id>=0)return "元神眷顾者";
 return "初出茅庐";}
int pcrit(void){int c=5+equip_sum(4)+(g_game.cls==2?4:0);return c>60?60:c;}
void recalc_max(int heal_full){Game*g=&g_game;
 int oh=g->hpmax,om=g->mpmax;
 g->hpmax=220+g->level*24+equip_sum(2)+(g->cls==1?70:0);
 g->mpmax=80+g->level*8+equip_sum(3)+(g->cls==2?30:(g->cls==3?45:0));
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
 {"铁长剑","青锋长剑","寒霜长剑","紫电长剑","苍龙长剑","轩辕长剑"},
 {"布巾","铁盔","银羽盔","紫金冠","龙鳞盔","天罡冠"},
 {"布衣","皮甲","锁子甲","紫绶战袍","苍龙战甲","轩辕战袍"},
 {"布裤","皮护腿","铁护腿","紫纹护腿","龙鳞护腿","天罡护腿"},
 {"草鞋","疾风靴","踏云靴","紫电靴","苍龙靴","凌霄靴"},
 {"布护腕","铁护腕","银丝护腕","紫金护腕","龙鳞护腕","天罡护腕"},
 {"木牌项链","玉坠","寒玉项链","紫晶项链","苍龙之心","轩辕玉佩"},
 {"铜戒指","银戒指","碧玉戒","紫晶戒","苍龙戒","轩辕戒"}};
static const char *other_weapon[3][QUAL_N]={
 {"铁斧","开山斧","裂地斧","紫电斧","盘古斧","开天斧"},
 {"纸羽扇","白羽扇","朱雀羽扇","紫霞羽扇","凤凰羽扇","太极羽扇"},
 {"木法杖","灵木法杖","寒玉法杖","紫霞法杖","星河法杖","太虚法杖"}};

void item_canonical_name(int cls,int slot,int quality,char *buf,int buf_sz){
 quality=clampi(quality,0,QUAL_N-1);slot=clampi(slot,0,SLOT_N-1);
 cls=clampi(cls,0,3);
 if(slot==0&&cls>0)snprintf(buf,buf_sz,"%s",other_weapon[cls-1][quality]);
 else if(cls>0&&slot<6)snprintf(buf,buf_sz,"%s%s",CLS_NAMES[cls],sword_names[slot][quality]);
 else snprintf(buf,buf_sz,"%s",sword_names[slot][quality]);}

Item make_item(int cls,int slot,int quality,int lv){
 Item it;memset(&it,0,sizeof(it));
 quality=clampi(quality,0,QUAL_N-1);slot=clampi(slot,0,SLOT_N-1);
 it.slot=(s16)slot;it.cls=(s16)cls;it.quality=(s16)quality;
 it.req_lv=(s16)(quality==0?1:quality*4);
 if(it.req_lv>lv&&lv>0)it.req_lv=(s16)lv; /* drops stay wearable-ish */
 it.icon=(s16)(slot*QUAL_N+quality+(cls>0&&slot==0?48:0));
 item_canonical_name(cls,slot,quality,it.name,sizeof(it.name));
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
 if(it->cls>=0&&it->cls!=g_game.cls){
  if(reason)snprintf(reason,reason_sz,"%s专用,%s不可装备",CLS_NAMES[it->cls],CLS_NAMES[g_game.cls]);
  return 0;}
 if(g_game.level<it->req_lv){
  if(reason)snprintf(reason,reason_sz,"需要 Lv.%d",it->req_lv);
  return 0;}
 if(reason)snprintf(reason,reason_sz,"可装备");
 return 1;}

Item gen_drop(int boss,int elite){
 int cls=(rnd(100)<88)?g_game.cls:rnd(4);       /* solo: mostly own class */
 int slot=rnd(SLOT_N);
 int q;
 if(boss)q=rnd(100)<18?4:3;            /* 史诗为主,小概率传说 */
 else if(elite)q=rnd(100)<30?2:1;
 else{int r=rnd(100);q=r<46?0:(r<82?1:(r<97?2:3));}
 return make_item(cls,slot,q,g_game.level+2);}

int item_power(const Item *it){
 if(!it||it->slot<0)return 0;
 return it->atk*3+it->def*2+it->hp/4+it->mp/3+it->crit*4+it->enh*9;}

/* ---- main quest chapters (10+ chapters across 3 towns) ---- */
static const char *quest_titles[]={
 "第一章·洛水初鸣","第一章·洛水初鸣","第一章·洛水初鸣","第一章·黄巾之患",
 "第二章·凯旋洛阳","第三章·嵩山风云","第三章·虎牢关","第四章·入蜀之路",
 "第四章·蜀道采集","第五章·长坂坡","第六章·江东建业","第七章·江东水泽",
 "第八章·赤壁水寨","第九章·定军山","第十章·五丈原","终章·天下太平"};
static const char *quest_descs[]={
 "与洛阳令对话","去洛水原野击败敌人","在原野采集材料","进入黄巾寨击败渠帅",
 "回洛阳向洛阳令复命","去嵩山麓击败敌人","挑战虎牢关华雄","与成都令对话",
 "在蜀道采集材料","挑战长坂坡夏侯惇","与建业令对话","去江东水泽击败敌人",
 "挑战赤壁水寨","挑战定军山","挑战五丈原司马懿幻影","自由探索三城六副本"};
const char *quest_title(void){return quest_titles[clampi(g_game.quest_stage,0,15)];}
const char *quest_desc(void){
 static char buf[96];Game*g=&g_game;int st=clampi(g->quest_stage,0,15);
 if(st==1||st==5||st==11)snprintf(buf,sizeof(buf),"%s %d/5",quest_descs[st],g->quest_count);
 else if(st==2||st==8)snprintf(buf,sizeof(buf),"%s %d/3",quest_descs[st],g->quest_count);
 else snprintf(buf,sizeof(buf),"%s",quest_descs[st]);
 return buf;}
static void quest_advance(const char *msg){Game*g=&g_game;
 g->quest_stage++;g->quest_count=0;g->gold+=250;gain_exp(220);
 toast("%s 金币+250",msg);save_game();}
void quest_on_kill(int boss){Game*g=&g_game;g->daily_kill++;
 if(boss)return;
 if(g->quest_stage==1||g->quest_stage==5||g->quest_stage==11){
  if(++g->quest_count>=5)quest_advance("主线推进!");}}
void quest_on_gather(void){Game*g=&g_game;g->daily_gather++;
 if(g->quest_stage==2||g->quest_stage==8){
  if(++g->quest_count>=3)quest_advance("采集完成,主线推进!");}}
void quest_on_craft(void){g_game.daily_craft++;subjob_gain(2,6);}
void quest_on_dungeon_clear(int id){Game*g=&g_game;
 int need=(g->quest_stage==3&&id==0)||(g->quest_stage==6&&id==1)||
  (g->quest_stage==9&&id==2)||(g->quest_stage==12&&id==3)||
  (g->quest_stage==13&&id==4)||(g->quest_stage==14&&id==5);
 if(need)quest_advance("副本通关,主线推进!");}
void quest_on_talk(void){Game*g=&g_game;
 if(g->quest_stage==0)quest_advance("接取主线!");
 else if(g->quest_stage==4)quest_advance("成都已解锁,世界地图前往!");
 else if(g->quest_stage==7)quest_advance("入蜀成功!");
 else if(g->quest_stage==10)quest_advance("建业已解锁!");
 else toast("当前任务:%s",quest_desc());}

/* ---- new game: Lv.10 solo protagonist of the chosen class ----
 * cls is fixed BEFORE gear/bag/skills are generated, so weapon,
 * armour names, the 12-skill tree and stats all belong to that
 * class from the first frame. (Previously new_game_state() built
 * a full 剑客 first and patched items afterwards, while every
 * screen still drew the 剑客 sprite/portrait/sword icon -- the
 * "选豪杰变剑客" bug.) No starting pet: 元神 is a low-rate drop. */
static void init_state(int cls){Game*g=&g_game;
 Scene keep_scene=g->scene;int keep_frame=g->frame;u32 keep_rng=g->rng;
 int keep_save=g->save_exists;
 memset(g,0,sizeof(*g));
 g->scene=keep_scene;g->frame=keep_frame;g->rng=keep_rng?keep_rng:0x1234567u;
 g->save_exists=keep_save;
 g->cls=clampi(cls,0,3);
 g->level=10;g->exp=120;g->gold=1500;g->hp_pot=8;g->mp_pot=5;
 g->facing=1;g->px=200;
 g->pet_id=-1; /* no starting pet: low-rate drop only */
 g->battle_marker=-1;g->battle_elite=0;g->dlg_t=0;
 g->dlg_npc=-1;g->tab=0;g->panel=0;g->sel=0;g->hub_sel=0;
 for(int i=0;i<SLOT_N;i++){
  g->equip[i]=make_item(g->cls,i,i==0?2:1,g->level);
  g->equip[i].enh=(s16)(i==0?5:(i==2?3:1));}
 /* bag: spare gear for this class only (equipment wall demo is
  * the shop's other-class weapon, which can_equip() refuses) */
 g->bag[g->bag_n++]=make_item(g->cls,0,3,14);
 g->bag[g->bag_n++]=make_item(g->cls,2,2,10);
 g->bag[g->bag_n++]=make_item(g->cls,6,2,10);
 g->bag[g->bag_n++]=make_item(g->cls,7,2,10);
 g->bag[g->bag_n++]=make_item(g->cls,4,4,20); /* 传说靴,等级不足演示 */
 g->mats[0]=6;g->mats[1]=5;g->mats[2]=4;g->mats[3]=2;g->mats[4]=8;
 g->skill_lv[0]=2;g->skill_lv[1]=1;g->skill_lv[2]=1;
 g->skill_lv[4]=1; /* 回复技能: solo heal, learned from the start */
 g->skill_points=4;
 g->quest_stage=0;g->quest_count=0;
 recalc_max(1);
}
void new_game_state(void){init_state(0);}
void new_game_class(int cls){init_state(cls);}
