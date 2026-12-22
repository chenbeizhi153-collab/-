/* Save/load: versioned binary + CRC32. Host writes ./save_v3.dat,
 * 3DS writes sdmc:/xiaoxiaoyingjie_v3.sav. Corrupt/old saves are
 * rejected whole, never partially applied. */
#include <stdio.h>
#include <string.h>
#include <time.h>
#include "game.h"

#ifdef HOST_PREVIEW
#define SAVE_PATH "save_v3.dat"
#else
#define SAVE_PATH "sdmc:/xiaoxiaoyingjie_v3.sav"
#endif
#define SAVE_VER 4

typedef struct{
 char magic[8];int ver;
 int level,exp,gold,hp,mp,hp_pot,mp_pot;
 Item equip[SLOT_N];int bag_n;Item bag[BAG_N];
 int mats[5];
 int skill_lv[SKILL_N],skill_points,manual[SKILL_N];
 int pet_id,boss_kills,manual_pity,pet_pity,boss_clears;
 int cls,town_id,field_id,dungeon_id;
 int dungeon_clears[DUNGEON_N];int sub_lv[3],sub_exp[3];
 int quest_stage,quest_count;
 int daily_kill,daily_dungeon,daily_gather,daily_craft,daily_claimed,daily_day;
 int kills_total,crafts_total,chest_open;
 u32 crc;
} SaveData;

static u32 crc32_of(const unsigned char *p,int n){
 u32 c=0xFFFFFFFFu;
 for(int i=0;i<n;i++){c^=p[i];
  for(int k=0;k<8;k++)c=(c>>1)^((c&1)?0xEDB88320u:0);}
 return c^0xFFFFFFFFu;}

int save_file_exists(void){
 FILE *f=fopen(SAVE_PATH,"rb");if(!f)return 0;fclose(f);return 1;}

/* Title-screen label only: which class/level 继续游戏 would load,
 * so an old 剑客 save is never mistaken for the class just picked. */
int save_peek(int *cls_out,int *lv_out){SaveData s;
 FILE *f=fopen(SAVE_PATH,"rb");if(!f)return 0;
 int n=(int)fread(&s,1,sizeof(s),f);fclose(f);
 if(n!=(int)sizeof(s))return 0;
 if(memcmp(s.magic,"XXYJV3",6)!=0||s.ver!=SAVE_VER)return 0;
 if(s.crc!=crc32_of((unsigned char*)&s,(int)sizeof(s)-4))return 0;
 if(cls_out)*cls_out=clampi(s.cls,0,3);
 if(lv_out)*lv_out=s.level;
 return 1;}

int save_game(void){Game*g=&g_game;SaveData s;memset(&s,0,sizeof(s));
 memcpy(s.magic,"XXYJV3\0\0",8);s.ver=SAVE_VER;
 s.level=g->level;s.exp=g->exp;s.gold=g->gold;s.hp=g->hp;s.mp=g->mp;
 s.hp_pot=g->hp_pot;s.mp_pot=g->mp_pot;
 memcpy(s.equip,g->equip,sizeof(s.equip));
 s.bag_n=clampi(g->bag_n,0,BAG_N);memcpy(s.bag,g->bag,sizeof(s.bag));
 memcpy(s.mats,g->mats,sizeof(s.mats));
 memcpy(s.skill_lv,g->skill_lv,sizeof(s.skill_lv));
 s.skill_points=g->skill_points;
 memcpy(s.manual,g->manual,sizeof(s.manual));
 s.cls=g->cls;s.town_id=g->town_id;s.field_id=g->field_id;s.dungeon_id=g->dungeon_id;
 memcpy(s.dungeon_clears,g->dungeon_clears,sizeof(s.dungeon_clears));
 memcpy(s.sub_lv,g->sub_lv,sizeof(s.sub_lv));memcpy(s.sub_exp,g->sub_exp,sizeof(s.sub_exp));
 s.pet_id=g->pet_id;s.boss_kills=g->boss_kills;
 s.manual_pity=g->manual_pity;s.pet_pity=g->pet_pity;
 s.boss_clears=g->boss_clears;
 s.quest_stage=g->quest_stage;s.quest_count=g->quest_count;
 s.daily_kill=g->daily_kill;s.daily_dungeon=g->daily_dungeon;
 s.daily_gather=g->daily_gather;s.daily_craft=g->daily_craft;
 s.daily_claimed=g->daily_claimed;s.daily_day=g->daily_day;
 s.kills_total=g->kills_total;s.crafts_total=g->crafts_total;
 s.chest_open=g->chest_open;
 s.crc=crc32_of((unsigned char*)&s,(int)sizeof(s)-4);
 FILE *f=fopen(SAVE_PATH,"wb");if(!f)return 0;
 int ok=fwrite(&s,1,sizeof(s),f)==sizeof(s);
 fclose(f);
 if(ok)g->save_exists=1;
 return ok;}

static int valid_item(const Item *it){
 return it->slot>=-1&&it->slot<SLOT_N&&it->cls>=-1&&it->cls<4&&
  it->quality>=0&&it->quality<QUAL_N&&it->enh>=0&&it->enh<=15&&
  it->req_lv>=0&&it->req_lv<=60&&it->atk>=-50&&it->atk<2000&&
  it->def>=-50&&it->def<2000&&it->hp>=-50&&it->hp<5000&&
  it->mp>=-50&&it->mp<2000&&it->crit>=-20&&it->crit<100;}

int load_game(void){Game*g=&g_game;SaveData s;
 FILE *f=fopen(SAVE_PATH,"rb");if(!f)return 0;
 int n=(int)fread(&s,1,sizeof(s),f);fclose(f);
 if(n!=(int)sizeof(s))return 0;
 if(memcmp(s.magic,"XXYJV3",6)!=0||s.ver!=SAVE_VER)return 0;
 if(s.crc!=crc32_of((unsigned char*)&s,(int)sizeof(s)-4))return 0;
 if(s.level<1||s.level>60||s.bag_n<0||s.bag_n>BAG_N)return 0;
 for(int i=0;i<SLOT_N;i++)
  if(!valid_item(&s.equip[i])||(s.equip[i].slot>=0&&s.equip[i].slot!=i))return 0;
 for(int i=0;i<s.bag_n;i++)if(!valid_item(&s.bag[i]))return 0;
 new_game_state(); /* sane defaults, then overlay save */
 g->level=s.level;g->exp=s.exp;g->gold=s.gold;
 g->hp_pot=s.hp_pot;g->mp_pot=s.mp_pot;
 memcpy(g->equip,s.equip,sizeof(g->equip));
 g->bag_n=s.bag_n;memcpy(g->bag,s.bag,sizeof(g->bag));
 memcpy(g->mats,s.mats,sizeof(g->mats));
 memcpy(g->skill_lv,s.skill_lv,sizeof(g->skill_lv));
 g->skill_points=s.skill_points;
 memcpy(g->manual,s.manual,sizeof(g->manual));
 g->cls=clampi(s.cls,0,3);g->town_id=clampi(s.town_id,0,2);g->field_id=clampi(s.field_id,0,5);g->dungeon_id=clampi(s.dungeon_id,0,5);
 memcpy(g->dungeon_clears,s.dungeon_clears,sizeof(g->dungeon_clears));
 memcpy(g->sub_lv,s.sub_lv,sizeof(g->sub_lv));memcpy(g->sub_exp,s.sub_exp,sizeof(g->sub_exp));
 g->pet_id=s.pet_id;g->boss_kills=s.boss_kills;
 g->manual_pity=s.manual_pity;g->pet_pity=s.pet_pity;
 g->boss_clears=s.boss_clears;
 g->quest_stage=s.quest_stage;g->quest_count=s.quest_count;
 g->daily_kill=s.daily_kill;g->daily_dungeon=s.daily_dungeon;
 g->daily_gather=s.daily_gather;g->daily_craft=s.daily_craft;
 g->daily_claimed=s.daily_claimed;g->daily_day=s.daily_day;
 g->kills_total=s.kills_total;g->crafts_total=s.crafts_total;
 g->chest_open=s.chest_open;
 /* sanitize counters a hand-edited (CRC-valid) save could break */
 g->exp=clampi(g->exp,0,exp_need(g->level)*2);
 g->gold=clampi(g->gold,0,9999999);
 g->hp_pot=clampi(g->hp_pot,0,999);g->mp_pot=clampi(g->mp_pot,0,999);
 for(int i=0;i<5;i++)g->mats[i]=clampi(g->mats[i],0,9999);
 for(int i=0;i<SKILL_N;i++){g->skill_lv[i]=clampi(g->skill_lv[i],0,5);
  g->manual[i]=clampi(g->manual[i],0,99);}
 g->skill_points=clampi(g->skill_points,0,999);
 g->pet_id=(g->pet_id>=-1&&g->pet_id<4)?g->pet_id:-1;
 g->boss_kills=clampi(g->boss_kills,0,99999);
 g->manual_pity=clampi(g->manual_pity,0,99);
 g->pet_pity=clampi(g->pet_pity,0,999);
 g->boss_clears=clampi(g->boss_clears,0,99999);
 g->quest_stage=clampi(g->quest_stage,0,15);
 g->quest_count=clampi(g->quest_count,0,99);
 g->daily_kill=clampi(g->daily_kill,0,999);
 g->daily_dungeon=clampi(g->daily_dungeon,0,99);
 g->daily_gather=clampi(g->daily_gather,0,999);
 g->daily_craft=clampi(g->daily_craft,0,99);
 g->daily_claimed=g->daily_claimed?1:0;
 g->kills_total=clampi(g->kills_total,0,999999);
 g->crafts_total=clampi(g->crafts_total,0,99999);
 for(int i=0;i<DUNGEON_N;i++)g->dungeon_clears[i]=clampi(g->dungeon_clears[i],0,9999);
 for(int i=0;i<3;i++){g->sub_lv[i]=clampi(g->sub_lv[i],0,99);
  g->sub_exp[i]=clampi(g->sub_exp[i],0,99999);}
 g->chest_open&=0x3F; /* per-field chest bitmask (old save 1 = field0) */
 /* daily reset by calendar day (host time; 3DS glue clock may
  * report epoch, in which case dailies simply do not reset) */
 int today=(int)(time(NULL)/86400);
 if(today>0&&g->daily_day!=0&&today!=g->daily_day){
  g->daily_kill=g->daily_dungeon=g->daily_gather=g->daily_craft=0;
  g->daily_claimed=0;}
 if(today>0)g->daily_day=today;
 /* migrate stored item names to current class-bound names
  * (old saves may carry pre-fix weapon names) */
 for(int i=0;i<SLOT_N;i++)if(g->equip[i].slot>=0)
  item_canonical_name(g->equip[i].cls,g->equip[i].slot,
   g->equip[i].quality,g->equip[i].name,sizeof(g->equip[i].name));
 for(int i=0;i<g->bag_n;i++)if(g->bag[i].slot>=0)
  item_canonical_name(g->bag[i].cls,g->bag[i].slot,
   g->bag[i].quality,g->bag[i].name,sizeof(g->bag[i].name));
 /* recompute max from level+equip+class, clamp hp/mp */
 recalc_max(0);
 g->hp=clampi(s.hp,1,g->hpmax);g->mp=clampi(s.mp,0,g->mpmax);
 return 1;}
