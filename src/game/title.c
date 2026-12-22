/* Title: slow sunset 洛阳 pan + class selection.
 * Class cards draw each class's OWN sprite/weapon/skills
 * (hero[cls], cls_weapon_name, skill_def_cls) so what you pick
 * is exactly what you play: 剑客长剑/豪杰斧/阴阳师羽扇/仙术士法杖. */
#include <3ds.h>
#include <stdio.h>
#include "game.h"
#include "../engine/fb.h"
#include "../engine/text.h"
#include "../engine/render.h"

void draw_name_pill(int cx,int y,const char *txt,Pix col){
 int w=text_width(txt,1)+16;
 fb_rect_a(fbT,TW,TH,cx-w/2,y-2,w,17,C_DARK,185);
 fb_frame(fbT,TW,TH,cx-w/2,y-2,w,17,C_PANEL2);
 text_center(fbT,TW,TH,cx,y+1,txt,col);}

void draw_petals(int frame,int cam_x){
 for(int i=0;i<22;i++){
  int x=(i*73+frame/2+((i*31)%17))%430-15-cam_x/8;
  int y=(i*47+frame/3)%230;
  if(x<-4||x>=TW)continue;
  fb_circle_a(fbT,TW,TH,x,y,2,C_PINK,150);}}

void title_update_draw(const Input *in){
 Game *g=&g_game;
 int maxcam=g_assets.w_town>TW?g_assets.w_town-TW:0;
 int cam=maxcam?(g->frame/2)%(maxcam+1):0;
 render_draw_bg(g_assets.bg_town,g_assets.w_town,240,cam);
 fb_rect_a(fbT,TW,TH,0,0,TW,TH,C_DARK,66);
 draw_petals(g->frame,0);
 text_big(fbT,TW,TH,200,16,"小小英杰",RGB(255,215,90),4);
 fb_line(fbT,TW,TH,110,66,290,66,C_GOLD,2);
 fb_circle_a(fbT,TW,TH,200,66,4,C_RED,255);
 if(!g->title_mode){
  draw_name_pill(200,76,"三城 · 六野外 · 六副本",C_WHITE);
  /* four class idle sprites stand together on the title */
  for(int i=0;i<4;i++){int x=92+i*72;
   render_draw_shadow(x,GROUND_Y+3,24,6,130);
   render_draw_sprite(&g_assets.hero[i][0],x,GROUND_Y,84,0);
   draw_name_pill(x,GROUND_Y-102,CLS_NAMES[i],C_WHITE);}
  if(g->frame%60<44){
   char buf[96];int sc=0,sl=0;
   if(g->save_exists&&save_peek(&sc,&sl))
    snprintf(buf,sizeof(buf),"A 继续游戏(%s Lv.%d) · X 新游戏选职业",
     CLS_NAMES[sc],sl);
   else snprintf(buf,sizeof(buf),"按 A 选择职业开始游戏");
   draw_name_pill(200,218,buf,C_GOLD);}
 }else{
  int sel=clampi(g->title_sel,0,3);
  draw_name_pill(200,76,"选择职业:←→/点击两侧切换 A/点中间确认",C_GOLD);
  for(int i=0;i<4;i++){int x=56+i*96;
   int on=i==sel;
   fb_rect_a(fbT,TW,TH,x-44,96,88,104,C_DARK,on?238:158);
   fb_frame(fbT,TW,TH,x-44,96,88,104,on?C_GOLD:C_PANEL2);
   if(on)fb_frame(fbT,TW,TH,x-45,95,90,106,C_GOLD);
   text_center(fbT,TW,TH,x,100,CLS_NAMES[i],on?C_GOLD:C_WHITE);
   render_draw_shadow(x,176,20,5,120);
   render_draw_sprite(&g_assets.hero[i][0],x,174,on?62:54,0);
   char wb[40];snprintf(wb,sizeof(wb),"武器·%s",cls_weapon_name(i));
   text_center(fbT,TW,TH,x,180,wb,C_TEAL);}
  /* selected class detail: role + first/heal/ultimate skills */
  char buf[128];
  snprintf(buf,sizeof(buf),"%s · %s · 普攻:%s",CLS_NAMES[sel],
   cls_role_desc(sel),cls_attack_verb(sel));
  draw_name_pill(200,204,buf,C_WHITE);
  snprintf(buf,sizeof(buf),"12技能:%s / %s / %s …",skill_def_cls(sel,0)->name,
   skill_def_cls(sel,4)->name,skill_def_cls(sel,11)->name);
  draw_name_pill(200,222,buf,C_PURPLE);
 }
 if(g->title_mode){
  if(in->down&KEY_LEFT)g->title_sel=(g->title_sel+3)%4;
  if(in->down&KEY_RIGHT)g->title_sel=(g->title_sel+1)%4;
  if(in->down&KEY_TOUCH){ /* bottom screen: sides switch, centre confirms */
   if(in->touch_x<100)g->title_sel=(g->title_sel+3)%4;
   else if(in->touch_x>220)g->title_sel=(g->title_sel+1)%4;
   else{ /* centre tap = confirm */
    new_game_class(g->title_sel);g->title_mode=0;save_game();
    char buf[96];
    snprintf(buf,sizeof(buf),"新游戏:%s Lv.10 · %s出门,前往洛阳令处",
     CLS_NAMES[g->cls],g->equip[0].name);
    toast("%s",buf);enter_scene(SCENE_TOWN,200);return;}}
  if(in->down&KEY_B){g->title_mode=0;return;}
  if(in->down&KEY_A){new_game_class(g->title_sel);g->title_mode=0;save_game();
   char buf[96];
   snprintf(buf,sizeof(buf),"新游戏:%s Lv.10 · %s出门,前往洛阳令处",
    CLS_NAMES[g->cls],g->equip[0].name);
   toast("%s",buf);
   enter_scene(SCENE_TOWN,200);}
  return;}
 if(in->down&KEY_A){
  if(g->save_exists&&load_game()){
   char buf[80];
   snprintf(buf,sizeof(buf),"已读取存档:%s Lv.%d,欢迎回来",
    CLS_NAMES[g->cls],g->level);
   toast("%s",buf);}
  else{g->title_mode=1;g->title_sel=0;return;}
  enter_scene(SCENE_TOWN,200);}
 else if(in->down&KEY_X){g->title_mode=1;g->title_sel=0;}}
