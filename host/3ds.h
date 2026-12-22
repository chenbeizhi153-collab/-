#pragma once
/* Host-preview shim for the libctru surface the v2 engine uses.
 * Lets the exact game/engine sources run on the desktop and dump
 * screenshots (host/host.c scripts the input). Not shipped in CIA. */
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
typedef int32_t Result;
#define KEY_A (1<<0)
#define KEY_B (1<<1)
#define KEY_SELECT (1<<2)
#define KEY_START (1<<3)
#define KEY_RIGHT (1<<4)
#define KEY_LEFT (1<<5)
#define KEY_UP (1<<6)
#define KEY_DOWN (1<<7)
#define KEY_R (1<<8)
#define KEY_L (1<<9)
#define KEY_X (1<<10)
#define KEY_Y (1<<11)
#define KEY_ZL (1<<14)
#define KEY_ZR (1<<15)
#define KEY_TOUCH (1<<20)
typedef struct{short dx,dy;}circlePosition;
typedef struct{short px,py;}touchPosition;
extern unsigned int host_down,host_held;
extern int host_touch_x,host_touch_y;
extern int host_frames_left;
static inline void gfxInitDefault(void){}
static inline void gfxExit(void){}
static inline int romfsInit(void){return 0;}
static inline int aptMainLoop(void){return host_frames_left-->0;}
static inline void hidScanInput(void){}
static inline unsigned int hidKeysDown(void){return host_down;}
static inline unsigned int hidKeysHeld(void){return host_held;}
static inline void hidCircleRead(circlePosition *p){p->dx=p->dy=0;}
static inline void hidTouchRead(touchPosition *p){p->px=(short)host_touch_x;p->py=(short)host_touch_y;}
static inline void gspWaitForVBlank(void){}
extern unsigned char host_fb_top[400*240*3],host_fb_bottom[320*240*3];
#define GFX_TOP 0
#define GFX_BOTTOM 1
#define GFX_LEFT 0
static inline unsigned char *gfxGetFramebuffer(int s,int a,uint16_t *w,uint16_t *h){
 *w=240;*h=s?320:400;(void)a;return s?host_fb_bottom:host_fb_top;}
static inline void gfxFlushBuffers(void){}
void gfxSwapBuffers(void); /* host/host.c */
