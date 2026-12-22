#pragma once
/* Shared scalar/pixel types for the v2 engine.
 * Pix is RGBA8888 packed r | g<<8 | b<<16 | a<<24 everywhere:
 * romfs .bin assets, CPU framebuffers and GPU texture upload all
 * use this one layout (see assets/README.md). */
#include <stdint.h>
typedef uint8_t u8; typedef uint16_t u16; typedef uint32_t u32;
typedef int16_t s16; typedef int32_t s32;
typedef u32 Pix;
#define RGB(r,g,b) (Pix)((u32)(r)|((u32)(g)<<8)|((u32)(b)<<16)|(255u<<24))
#define RGBA(r,g,b,a) (Pix)((u32)(r)|((u32)(g)<<8)|((u32)(b)<<16)|((u32)(a)<<24))
static inline int clampi(int v,int a,int b){return v<a?a:(v>b?b:v);}
