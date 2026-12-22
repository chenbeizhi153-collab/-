#pragma once
/* CPU framebuffers + 2D drawing primitives.
 * Top screen 400x240, bottom 320x240 (3DS native).
 * In GPU mode these buffers are the UI/effects overlay composited
 * over citro2d textured backgrounds/sprites; in CPU fallback and
 * host preview they hold the whole scene. render.c owns present. */
#include "types.h"
#define TW 400
#define TH 240
#define BW 320
#define BH 240
extern Pix fbT[TW*TH], fbB[BW*BH];

extern const Pix C_WHITE,C_BLACK,C_GOLD,C_RED,C_GREEN,C_BLUE,C_PURPLE,
  C_ORANGE,C_GRAY,C_DARK,C_PANEL,C_PANEL2,C_CYAN,C_PINK,C_TEAL;

Pix blend_over(Pix dst,Pix src,int alpha); /* src-over, alpha 0..256 */
void fb_clear(Pix *fb,int w,int h,Pix c);
void fb_rect(Pix *fb,int W,int H,int x,int y,int w,int h,Pix c);
void fb_rect_a(Pix *fb,int W,int H,int x,int y,int w,int h,Pix c,int alpha);
void fb_frame(Pix *fb,int W,int H,int x,int y,int w,int h,Pix c);
void fb_panel(Pix *fb,int W,int H,int x,int y,int w,int h);
void fb_circle_a(Pix *fb,int W,int H,int cx,int cy,int r,Pix c,int alpha);
void fb_ellipse_a(Pix *fb,int W,int H,int cx,int cy,int rx,int ry,Pix c,int alpha);
void fb_line(Pix *fb,int W,int H,int x0,int y0,int x1,int y1,Pix c,int thick);
