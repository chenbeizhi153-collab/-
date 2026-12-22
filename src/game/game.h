#pragma once
/* 《小小英杰》v3 回合制版 state.
 * Single protagonist: the 剑客 alone gives one command per round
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
extern const SkillDef SKILLS[SKILL_N];
extern const char *SLOT_NAMES[SLOT_N];
extern const char *CLS_NAMES[4];
extern const char *QUAL_NAMES[QUAL_N];
extern const char *MAT_NAMES[5];

/* Exploration enemy marker: wandering sprite; touching it opens
 * the turn-based battle. It never attacks in the field. */
#define ENEMY_N 10
typedef struct{int type;float x;int dir,t;} Marker;
/* type: 0黄巾流民 1黄巾弓手 2游荡狐 3黄巾石傀 4黄巾渠帅 */

typedef struct{float x,y,vx,vy;int life,max,size;Pix col;} Part;
typedef struct{float x,y;int life;char txt[28];Pix col;int big;} Floater;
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
 Pix *bg_town,*bg_field,*bg_dungeon,*bg_bottom,*bg_battle;
 int w_town,w_field,w_dungeon,w_battle;
 /* v5 painted hero poses: 0待机 1/2行走 3攻击 4施法 5受击 */
 Spr hero[6];int hero_ok;
 Spr portrait;int portrait_ok;
 Spr npc5[6];int npc5_ok;          /* 洛阳令/商人/铁匠/药师/守卫/小桃 */
 Spr fox,golem;int fox_ok,golem_ok;
 Spr equip_icon[SLOT_N];int equip_icon_ok;
 /* v4 painted battle cast: soldier/archer/boss/pet */
 Spr soldier,archer,boss,pet;int cast_ok,pet_ok;
 Spr icons_v4[ICON_V4_N];int icons_v4_ok[ICON_V4_N];
} GameAssets;

typedef struct{
 Scene scene;int frame;u32 rng;
 float px;int facing,moving;float walk_dist; /* exploration only */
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
 int dlg_npc,dlg_page,dlg_menu;
 char toast[96];int toast_t;
 Item loot;int loot_t;
 int save_exists,title_sel;
 int battle;int battle_kind; /*0 field 1 dungeon wave 2 boss*/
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
void gain_exp(int v);
void toast(const char *fmt,...);
const char *quest_title(void);
const char *quest_desc(void);
void quest_on_kill(int boss);
void quest_on_gather(void);
void quest_on_craft(void);

/* town.c exploration (walk / interact / encounter) */
void world_update_draw(const Input *in);
void enter_scene(Scene s,float x);
void start_dungeon(void);
void burst(float x,float y,int n,Pix col,float spd);
void add_float(float x,float y,const char *txt,Pix col,int big);
void add_ring(float x,float y,Pix col);
#ifdef HOST_PREVIEW
void game_debug_scene(int which);
#endif

/* battle.c turn-based */
void battle_start(int kind,int marker_type);
int battle_active(void);
void battle_update_draw(const Input *in);
void battle_draw_bottom(void);
void battle_debug(int which);
/* hud.c */
void hud_draw_top(void);
void hud_draw_bottom(const Input *in);
int panels_update(const Input *in);
void draw_icon(int on_bottom,int x,int y,int size,const Item *it);
void draw_skill_icon(int on_bottom,int x,int y,int size,int idx,int learned);
void draw_cmd_icon(int on_bottom,int x,int y,int size,int idx,int highlighted);
void draw_back_btn_top(void);

/* title.c */
void title_update_draw(const Input *in);
void draw_name_pill(int cx,int y,const char *txt,Pix col);
void draw_petals(int frame,int cam_x);

/* save.c */
int save_game(void);
int load_game(void);
int save_file_exists(void);

/* main.c */
void game_load_assets(void (*progress)(const char *step,int pct));
