/* Scripted host run: real inputs for title/town walk,
 * then game_debug_scene staging for the 8 acceptance shots
 * (title/town/field/dungeon/boss/equip/skill/enhance).
 * Dumps PPM (400x480, both screens) to shots/. Run from root. */
#include <stdio.h>
#include <stdlib.h>
unsigned int host_down=0,host_held=0;
int host_touch_x=0,host_touch_y=0,host_selftest_fail=0;
int host_frames_left=100000;
unsigned char host_fb_top[400*240*3],host_fb_bottom[320*240*3];
static int frame_count=0;
void game_debug_scene(int which); /* town.c, HOST_PREVIEW only */
void game_debug_class_check(void);
int battle_selftest(void);int game_selftest(void);
/* keys: A1 B2 SELECT4 START8 RIGHT16 LEFT32 UP64 DOWN128
 *       R256 L512 X1024 Y2048 */
static const struct{int frame;const char *name;} shots[]={
 {34,"title"},{96,"town"},{150,"field"},{205,"dungeon"},
 {260,"boss"},{315,"equip"},{370,"skill"},{425,"enhance"},
 {470,"cls0_select"},{505,"cls1_select"},{540,"cls2_select"},
 {575,"cls3_select"},{610,"cls0_skill"},{645,"cls1_skill"},
 {680,"cls2_skill"},{715,"cls3_skill"},{750,"cls1_hub"},
 {785,"cls1_battle"},{820,"cls2_equip"},{855,"cls3_hub"},
 {890,"cls2_hub"},{925,"cls0_battle"},{960,"cls2_battle"},
 {995,"cls3_battle"},{1030,"worldmap"},{1065,"shop"},
 {1100,"bag"},{1135,"quest"},{1170,"dialogue"},
 {1205,"field_walk"},{1240,"settlement"},{1275,"anim_slash"},
 {1310,"anim_cast"},{1345,"anim_heal"},
 {1404,"boss_d0"},{1439,"boss_d1"},{1474,"boss_d2"},
 {1509,"boss_d3"},{1544,"boss_d4"},{1579,"boss_d5"},
 {1614,"field0"},{1649,"field1"},{1684,"field2"},
 {1719,"field3"},{1754,"field4"},{1789,"field5"},
 {1824,"town0"},{1859,"town1"},{1894,"town2"},
 {1929,"chibi_wave"},{1964,"wuzhang_charge"},
 {1999,"overwrite_confirm"},
 {2034,"layout_1"},{2069,"layout_2"},{2104,"layout_3"},
 {2139,"layout_boss_guard"},{2174,"layout_boss_2guard"},
 {2209,"layout_target"},{2244,"layout_4"}};
static void dump(const char *name){
 char path[128];snprintf(path,sizeof(path),"shots/host_%s.ppm",name);
 FILE *fp=fopen(path,"wb");if(!fp){perror(path);return;}
 fprintf(fp,"P6\n400 480\n255\n");
 for(int y=0;y<240;y++)for(int x=0;x<400;x++){int id=((x*240)+(239-y))*3;
  fputc(host_fb_top[id+2],fp);fputc(host_fb_top[id+1],fp);fputc(host_fb_top[id],fp);}
 for(int y=0;y<240;y++){
  for(int x=0;x<40;x++){fputc(20,fp);fputc(16,fp);fputc(28,fp);}
  for(int x=0;x<320;x++){int id=((x*240)+(239-y))*3;
   fputc(host_fb_bottom[id+2],fp);fputc(host_fb_bottom[id+1],fp);fputc(host_fb_bottom[id],fp);}
  for(int x=0;x<40;x++){fputc(20,fp);fputc(16,fp);fputc(28,fp);}}
 fclose(fp);printf("shot %s frame %d\n",name,frame_count);}
void gfxSwapBuffers(void){
 frame_count++;
 host_down=0;host_held=0;
 int f=frame_count;
 /* splash frames first (~14), then title */
 if(f==44)host_down=1;                  /* A: title -> class select */
 if(f==50)host_down=1;                  /* A: confirm 剑客 -> town hub */
 if(f>52&&f<92)host_held=16;            /* walk right in town */
 if(f==120)game_debug_scene(2);         /* field turn battle */
 if(f==176)game_debug_scene(3);         /* dungeon wave battle */
 if(f==232)game_debug_scene(4);         /* boss turn battle */
 if(f==288)game_debug_scene(5);         /* equip panel */
 if(f==344)game_debug_scene(6);         /* skill panel */
 if(f==398)game_debug_scene(7);         /* enhance panel */
 if(f==446)game_debug_scene(10);        /* 剑客 select */
 if(f==481)game_debug_scene(11);        /* 豪杰 select */
 if(f==516)game_debug_scene(12);        /* 阴阳师 select */
 if(f==551)game_debug_scene(13);        /* 仙术士 select */
 if(f==586)game_debug_scene(14);        /* 剑客 skills */
 if(f==621)game_debug_scene(15);        /* 豪杰 skills */
 if(f==656)game_debug_scene(16);        /* 阴阳师 skills */
 if(f==691)game_debug_scene(17);        /* 仙术士 skills */
 if(f==726)game_debug_scene(18);        /* 豪杰 hub */
 if(f==761)game_debug_scene(19);        /* 豪杰 battle */
 if(f==796)game_debug_scene(20);        /* 阴阳师 equip */
 if(f==831)game_debug_scene(21);        /* 仙术士 hub */
 if(f==866)game_debug_class_check();
 if(f==876)game_debug_scene(22);
 if(f==911)game_debug_scene(23);
 if(f==946)game_debug_scene(24);
 if(f==981)game_debug_scene(25);
 if(f==1016)game_debug_scene(26);
 if(f==1051)game_debug_scene(27);
 if(f==1086)game_debug_scene(28);
 if(f==1121)game_debug_scene(29);
 if(f==1156)game_debug_scene(30);
 if(f==1191)game_debug_scene(31);
 if(f==1226)game_debug_scene(32);
 if(f==1261)game_debug_scene(33);
 if(f==1296)game_debug_scene(34);
 if(f==1331)game_debug_scene(35);
 if(f>=1380&&f<2010&&(f-1380)%35==0)
  game_debug_scene(36+(f-1380)/35);
 if(f>=2005&&f<2250&&(f-2005)%35==0)
  game_debug_scene(54+(f-2005)/35); /* formation layout shots */
 if(f==2280){host_selftest_fail=game_selftest()+battle_selftest();
  printf("SELFTEST TOTAL %s\n",host_selftest_fail?"FAIL":"PASS");}
 for(unsigned i=0;i<sizeof(shots)/sizeof(shots[0]);i++)
  if(frame_count==shots[i].frame)dump(shots[i].name);
 if(frame_count>2300)host_frames_left=0;}
