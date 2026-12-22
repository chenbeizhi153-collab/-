#pragma once
/* Presentation: citro2d hardware GPU on 3DS, CPU fallback if GPU
 * init fails, software framebuffers in host preview. Game code
 * only calls this API and draws UI into fbT/fbB (fb.h).
 *
 * Frame contract:
 *   render_begin_frame()        -- clears overlays in GPU mode
 *   render_draw_bg(px,w,h,cam)  -- top background (400px window)
 *   render_draw_bottom_bg(...)  -- bottom background (320x240)
 *   render_draw_sprite(...)     -- feet-anchored, bilinear
 *   render_draw_shadow(...)
 *   ... UI into fbT/fbB ...
 *   render_present()
 * Backgrounds/sprites must be registered once after loading so the
 * GPU path can upload textures; registration is a no-op record in
 * CPU/host mode. */
#include "types.h"
#include "assets.h"
void render_init_gpu(void);   /* after assets loaded; safe to fail */
void render_exit_gpu(void);
int  render_gpu_active(void);
void render_register_bg(const Pix *px,int w,int h);
void render_register_sprite(Spr *sp);
void render_begin_frame(void);
void render_draw_bg(const Pix *px,int w,int h,int cam_x);
void render_draw_bottom_bg(const Pix *px,int w,int h);
void render_draw_sprite(Spr *sp,int cx,int base_y,int target_h,int flip);
void render_draw_shadow(int cx,int cy,int rx,int ry,int alpha);
/* tint: RGB packed r|g<<8|b<<16 mixed toward by blend 0..255
 * (citro2d tint semantics), alpha 0..255. Enemy variants, hit
 * flash (white, high blend), ghosts (color, low alpha). */
void render_draw_sprite_ex(Spr *sp,int cx,int base_y,int target_h,int flip,u32 tint,int blend,int alpha);
void render_present(void);
