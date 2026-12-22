#pragma once
/* Bounded romfs asset loading. Format (assets/README.md):
 * u16le width, u16le height, then w*h RGBA8888 Pix, top row first.
 * Every load validates size before trusting it and substitutes a
 * visible procedural fallback on failure -- never a hang/crash. */
#include "types.h"
typedef struct{int w,h;Pix *px;int tex_id;} Spr; /* tex_id set by render */
int assets_load_file(const char *path,void **out,long max_size);
void assets_load_sprite(const char *path,Spr *sp);
/* Exact-size background; returns px pointer (header stripped) or a
 * fallback gradient of the requested size. Caller owns the buffer. */
Pix *assets_load_bg(const char *path,int w,int h,int seed);
void assets_free_sprite(Spr *sp);
/* Defensive manifest loaders: return 1 only if a real, valid file
 * was loaded (no fallback substituted). Parallel art drops can be
 * probed by name; missing art leaves sp zeroed / returns NULL. */
int assets_try_sprite(const char *path,Spr *sp);
Pix *assets_try_bg(const char *path,int *out_w,int *out_h);
