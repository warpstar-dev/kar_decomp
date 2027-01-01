#ifndef _SYSDOLPHIN_BASELIB_HSD_3915_H_
#define _SYSDOLPHIN_BASELIB_HSD_3915_H_

/* HSD debug-draw helpers (src/lib/hsd_3915.c; Melee src/sysdolphin/baselib/hsd_3915.h): rectangle, debug-font glyphs,
 * lines. */

#include "types.h"
#include "dolphin/gxcolor.h"

struct DispGradient;

/* one pixel writer of DrawGlyphXFBField's table */
typedef void (*GlyphFn)(u8* dst, s32 flags, s32 unused1, s32 unused2, const u8* src);

typedef struct GlyphEntry {
    /* 0x00 */ u8 yuv[4]; /* the Y, Cb, Cr bytes the callback writes */
    /* 0x04 */ GlyphFn callback;
} GlyphEntry;

#ifdef __cplusplus
extern "C" {
#endif

void DrawRectangle(GXColor color, f32 x, f32 y, f32 w, f32 h);
f32 DrawASCII(int chr, GXColor color, f32 x, f32 y);
void DrawSetup(f32 f1, f32 f2, u8 mode);
s32 DrawString(char* str, GXColor color, f32 x, f32 y);
void DrawGradientLine(struct DispGradient* entries, f32 x, f32 y, f32 ex, f32 ey); /* sysdolphin/baselib/hsd_3924.h */
void DrawTickLine(GXColor color, f32 x1, f32 y1, f32 x2, f32 y2, f32 count);
void WriteGlyphPixelYUV(u8* dst, s32 flag, s32 unused0, s32 unused1, const u8* src);
void DrawGlyphXFB(void* bitmap, s32 x, s32 y, void* dst, s32 w, s32 h, s32 stride, struct GlyphEntry* tbl);
void DrawGlyphXFBField(void* bitmap, s32 x, s32 y, s32 parity, void* dst, s32 w, s32 h, s32 stride,
                          struct GlyphEntry* tbl); /* tbl: the four pixel writers (hsd_3915.c), NULL for the default ones */

#ifdef __cplusplus
}
#endif

#endif
