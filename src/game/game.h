#pragma once
/* 《小小英杰》v3 回合制版 state.
 * Single protagonist of the chosen class （剑客/豪杰/阴阳师/仙术士）:
 * sprite, portrait, weapon, 12 skills and equipment are ALL bound
 * to g.cls through hero_spr()/skill_def()/make_item(); no screen
 * may hard-code the 剑客 identity. The protagonist alone gives
 * one command per round
 * (攻击/技能/道具/防御/逃跑); the 元神 pet is the only companion
 * and assists automatically. Exploration is walk + interact +
 * touch-an-enemy-to-enter-turn-battle. There is NO real-time
 * combat anywhere: no jump/dodge/combo/skill-bar mechanics.
 * Equipment (8 slots, class+level locked, enhance/craft/shop)
 * and 元神 systems are preserved in full. */
#include "../engine/types.h"
#include "../engine/assets.h"
#include "../engine/input.h"

#define GROUND_Y 208
#define HERO_H 78        /* town/field protagonist height, px */

typedef enum{SCENE_TITLE=0,SCENE_TOWN=1,SCENE_FIELD=2,SCENE_DUNGEON=3} Scene;

#define SLOT_N 8         /* 武器 头盔 胸甲 护腿 战靴 护腕 项链 戒指 */
#define BAG_N 32
#define QUAL_N 6         /* 白 绿 蓝 紫 橙 红 */
typedef struct{
 char name[28];
 s16 slot,cls,quality,enh,req_lv,icon;
 s16 atk,def,hp,mp,crit;
} Item; /* cls: 0剑客 1豪杰 2阴阳师 3仙术士 -1通用; slot -1 empty */

#define SKILL_N 12
typedef struct{
 const char *name;const char *desc;
 int branch,req_lv,power,mp,adv; /* power = % of 攻击; adv needs 秘籍 */
} SkillDef;
extern const SkillDef SKILLS_ALL[4][SKILL_N];
const SkillDef *skill_def(int idx);
const SkillDef *skill_def_cls(int cls,int idx);
Spr *hero_spr(int pose);              /* current class pose sprite */
const char *cls_weapon_name(int cls); /* 长剑/大斧/羽扇/法杖 */
const char *cls_attack_verb(int cls); /* 普攻文案 per class */
const char *cls_role_desc(int cls);   /* 选角定位一句话 */
void item_canonical_name(int cls,int slot,int quality,char *buf,int buf_sz);
void recalc_max(int heal_full);
typedef struct{const char *name;int req_lv;const char *desc;} LocDef;
#define TOWN_N 3
#define FIELD_N 6
#define DUNGEON_N 6
extern const LocDef TOWNS[TOWN_N],FIELDS[FIELD_N],DUNGEONS[DUNGEON_N];
extern const char *BOSS_NAMES[DUNGEON_N];
extern const char *SUBJOB_NAMES[3];
const char *loc_name(void);
Pix *cur_bg(int *w_out); /* background of current scene/location */
Spr *enemy_def_spr(int def);
extern const char *SLOT_NAMES[SLOT_N];
extern const char *CLS_NAMES[4];
extern const char *QUAL_NAMES[QUAL_N];
extern const char *MAT_NAMES[5];

/* Exploration enemy marker: wandering sprite; touching it opens
 * the turn-based battle. It never attacks in the field.
 * type = ENEMY_DEFS index (12 distinct enemies). */
#define ENEMY_N 10
typedef struct{int type;float x;int dir,t,elite,cool;} Marker;

/* Enemy variety: every field/dungeon fields its own mix.
 * spr: 0 soldier 1 archer 2 fox 3 golem 4..11 v7_enemy0..7
 * arch: 0 melee 1 ranged 2 fast 3 tank
 * spec: 0 none 1 cold-arrow 2 heavy-slam 3 poison 4 burn
 *       5 drain-MP 6 shield-block 7 self-repair 8 lifesteal
 *       9 drag-slow 10 charge-slash 11 pounce-low-hp */
#define ENEMY_DEF_N 12
typedef struct{const char *name;int spr,arch,spec;
 int hp_pct,atk_pct,spd,h;} EnemyDef;
extern const EnemyDef ENEMY_DEFS[ENEMY_DEF_N];
extern const int FIELD_ENEMIES[FIELD_N][5];
extern const int DUNGEON_WAVES[DUNGEON_N][2][3];
extern const int BOSS_GUARD[DUNGEON_N];

typedef struct{float x,y,vx,vy;int life,max,size;Pix col;} Part;
typedef struct{float x,y;int life;char txt[44];Pix col;int big;} Floater;
typedef struct{float x,y;int life,max,r;Pix col;} Ring;
typedef struct{float x;int life;Pix col;} Bolt;

#define ICON_V4_N 21
#define ICON_V4_ATTACK 0
#define ICON_V4_SKILL 6
#define ICON_V4_ITEM 11
#define ICON_V4_DEFEND 13
#define ICON_V4_FLEE 14
#define ICON_V4_HP_POT 11
#define ICON_V4_MP_POT 12
#define ICON_V4_PET 8

typedef struct{
 /* painted background per location: 3 towns / 6 fields /
  * 6 dungeons, no location reuses another's scenery */
 Pix *bg_towns[TOWN_N],*bg_fields[FIELD_N],*bg_duns[DUNGEON_N];
 int w_towns[TOWN_N],w_fields[FIELD_N],w_duns[DUNGEON_N];
 Pix *bg_bottom;
 /* per-class painted hero poses: 0待机 1/2行走 3攻击 4施法 5受击
  * hero[cls][pose]; cls 0剑客长剑 1豪杰斧 2阴阳师羽扇 3仙术士法杖 */
 Spr hero[4][6];int hero_ok[4];
 Spr portrait[4];int portrait_ok[4];
 Spr weapon_icon[4];int weapon_icon_ok[4]; /* 出门武器图标 per class */
 Spr npc5[6];int npc5_ok;          /* 洛阳令/商人/铁匠/药师/守卫/小桃 */
 Spr fox,golem;int fox_ok,golem_ok;
 Spr equip_icon[SLOT_N];int equip_icon_ok;
 /* v4 painted battle cast: soldier/archer/boss/pet */
 Spr soldier,archer,boss,pet;int cast_ok,pet_ok;
 Spr enemy_v7[8];int enemy_v7_ok[8];   /* 刀客水贼火弓盾甲狼机关战魂蛇妖 */
 Spr boss_v7[DUNGEON_N];int boss_v7_ok[DUNGEON_N]; /* one per dungeon */
 Spr icons_v4[ICON_V4_N];int icons_v4_ok[ICON_V4_N];
} GameAssets;

typedef struct{
 Scene scene;int frame;u32 rng;
 float px;int facing,moving;float walk_dist; /* exploration only */
 int cls,town_id,field_id,dungeon_id;
 int dungeon_clears[DUNGEON_N];
 int sub_lv[3],sub_exp[3];
 int level,exp,gold,hp,hpmax,mp,mpmax,hp_pot,mp_pot;
 int shake;
 int cam_x;float cam_f;
 Item equip[SLOT_N];Item bag[BAG_N];int bag_n;
 int mats[5];
 int skill_lv[SKILL_N],skill_points,manual[SKILL_N];
 int pet_id;float pet_x,pet_y;
 int boss_kills,manual_pity,pet_pity,boss_clears;
 int quest_stage,quest_count;
 int daily_kill,daily_dungeon,daily_gather,daily_craft,daily_claimed,daily_day;
 int kills_total,crafts_total;
 Marker markers[ENEMY_N];int marker_n;
 Part parts[220];int part_n;
 Floater floats[28];int float_n;
 Ring rings[10];int ring_n;
 Bolt bolts[10];int bolt_n;
 int wave,boss_spawned,dungeon_hits,settlement;
 int field_respawn_t,gather_t[3],chest_open;
 int tab;              /* bottom 0地图 1装备 2技能 3背包 4任务 */
 int panel;            /* 0 none 1equip 2skill 3bag 4shop 5craft 6enhance 7quest */
 int panel_from_npc,sel,shop_tab,craft_slot,craft_tier;
 int dlg_npc,dlg_page,dlg_menu,dlg_t; /* dlg_t: typewriter timer */
 char toast[96];int toast_t;
 Item loot;int loot_t;
 int save_exists,title_sel,title_mode;
 int hub_sel;          /* main-city hub menu cursor (town, no walk) */
 int battle;int battle_kind; /*0 field 1 dungeon wave 2 boss*/
 int battle_marker; /* field marker index that triggered battle, -1 none */
 int battle_elite;  /* triggering marker was elite */
} Game;

extern GameAssets g_assets;
extern Game g_game;

/* data.c */
int rnd(int n);
int patk(void);int pdef(void);int pcrit(void);
int exp_need(int lv);
int can_equip(const Item *it,char *reason,int reason_sz);
Item make_item(int cls,int slot,int quality,int lv);
Item gen_drop(int boss,int elite);
int item_power(const Item *it);
void new_game_state(void);
void new_game_class(int cls);
void subjob_gain(int job,int v);
void travel_to(int kind,int id);
void gain_exp(int v);
void toast(const char *fmt,...);
const char *pet_name(int id); /* 元神 display name by type */
const char *player_title(void); /* derived称号 from progress */
int set_bonus_count(void); /* equipped 史诗+ pieces (set bonus) */
const char *quest_title(void);
const char *quest_desc(void);
void quest_on_kill(int boss);
void quest_on_gather(void);
void quest_on_craft(void);
void quest_on_dungeon_clear(int id);
void quest_on_talk(void);

/* town.c exploration (walk / interact / encounter) */
void world_update_draw(const Input *in);
void enter_scene(Scene s,float x);
void start_dungeon(void);
void burst(float x,float y,int n,Pix col,float spd);
void add_float(float x,float y,const char *txt,Pix col,int big);
void add_ring(float x,float y,Pix col);
#ifdef HOST_PREVIEW
void game_debug_scene(int which);
void game_debug_class_check(void);
#endif

/* battle.c turn-based */
void battle_start(int kind,int marker_type);
int battle_active(void);
void battle_update_draw(const Input *in);
void battle_draw_bottom(void);
void battle_debug(int which);
#ifdef HOST_PREVIEW
int battle_selftest(void); /* returns failure count */
void battle_debug_anim(int which);
void battle_debug_layout(int which);
void battle_debug_charge(void);
int game_selftest(void);
extern int host_selftest_fail;
#endif
/* hud.c */
void hud_draw_top(void);
void hud_draw_bottom(const Input *in);
int panels_update(const Input *in);
void draw_icon(int on_bottom,int x,int y,int size,const Item *it);
void draw_skill_icon(int on_bottom,int x,int y,int size,int idx,int learned);
void draw_cmd_icon(int on_bottom,int x,int y,int size,int idx,int highlighted);
void draw_weapon_icon(int on_bottom,int x,int y,int size,int cls,int highlighted);
void hub_draw_bottom(void); /* town.c main-city click hub (bottom) */
void draw_back_btn_top(void);

/* title.c */
void title_update_draw(const Input *in);
void draw_name_pill(int cx,int y,const char *txt,Pix col);
void draw_petals(int frame,int cam_x);

/* save.c */
int save_game(void);
int load_game(void);
int save_file_exists(void);
int save_peek(int *cls_out,int *lv_out); /* title 继续游戏 label */

/* main.c */
void game_load_assets(void (*progress)(const char *step,int pct));
