#ifndef GAME_LBBGFLASH_H
#define GAME_LBBGFLASH_H

/* lbbgflash.c: the background flash, a coloured rectangle over the screen that a colour script (lbcolanim.h) drives. */

#include "types.h"
#include "dolphin/gxcolor.h"
#include "game/lbcolanim.h"

struct HSD_CObj;
struct HSD_ObjAllocData;
typedef struct HSD_GObj HSD_GObj;

/* the screen rect lbBgFlashDraw fills (x0 = left, x1 = right, y0 = top, y1 = bottom); copied as one block from
 * LbBgFlashDesc.rect into LbBgFlash.rect by lbBgFlashCreate (a struct copy: lwz / stw pairs) */
typedef struct LbBgFlashRect {
    f32 left;
    f32 right;
    f32 top;
    f32 bottom;
} LbBgFlashRect;

/* lbBgFlashCreate's argument as its callers build it (cmlib.c cmApplyFlash, mnlib.c mnCreateResultFog /
 * mnCreateResultm2dFog / mnCreateResultCtFog): cobj is the camera's CObj (LbBgFlash.cobj, drawn only under that CObj),
 * rect the rect lbBgFlashGX passes to lbBgFlashDraw, render_priority -> LbBgFlash.render_priority (lbBgFlashGX draws
 * only while the current camera GObj has that render_priority), color_scale -> LbBgFlash.color_scale (lbBgFlashProc
 * scales the colour's r/g/b by it). The rect is a struct, so it is copied as a block. */
typedef struct LbBgFlashDesc {
    /* 0x00 */ struct HSD_CObj* cobj;
    /* 0x04 */ LbBgFlashRect rect;
    /* 0x14 */ s32 render_priority;
    /* 0x18 */ f32 color_scale;
} LbBgFlashDesc;

/* the bg flash object: the user data lbBgFlashCreate allocates from lbBgFlash_alloc_data (freed by lbBgFlashFree). Its
 * proc lbBgFlashProc runs the colour script (colanim, lbBgFlashColAnimData: lbBgFlashApply starts one, lbBgFlashReset
 * resets it) and derives color from the script's first colour; lbBgFlashGX draws rect in that colour. */
typedef struct LbBgFlash {
    /* 0x00 */ u8 alpha;                /* 0xFF: 0xFF at create: scales the drawn alpha */
    /* 0x01 */ u8 var_hidden : 1;       /* 1 from lbBgFlashCreate and while no script runs; lbBgFlashGX draws only when it is clear */
    u8 x1_rest : 7;
    u8 pad2[2];
    /* 0x04 */ f32 color_scale;    /* LbBgFlashDesc.color_scale: scales color's r / g / b (lbBgFlashProc) */
    /* 0x08 */ f32 scale_x;             /* the rectangle's scale */
    /* 0x0C */ f32 scale_y;             /* 1.0f from lbBgFlashCreate; lbBgFlashDraw's sy */
    /* 0x10 */ LbBgFlashRect rect;
    /* 0x20 */ Script2 colanim;
    /* 0xCC */ GXColor color;      /* lbBgFlashDraw's colour */
    /* 0xD0 */ struct HSD_CObj* cobj; /* LbBgFlashDesc.cobj */
    /* 0xD4 */ s32 render_priority; /* LbBgFlashDesc.render_priority */
} LbBgFlash; /* size 0xD8 */

void lbBgFlashInit(void); /* the pool and the colour scripts (LbBgFlash.dat) */
void lbBgFlashFree(void* obj);
void lbBgFlashGX(HSD_GObj* gobj, u32 pass);
void lbBgFlashProc(HSD_GObj* gobj);
void lbBgFlashDraw(LbBgFlashRect* rect, struct GXColor* c, f32 sx, f32 sy);
struct HSD_GObj* lbBgFlashCreate(LbBgFlashDesc* desc);
void lbBgFlashReset(HSD_GObj* gobj);                    /* lbcolanim_Reset on the flash's colanim */
s32 lbBgFlashApply(HSD_GObj* gobj, s32 idx, s32 life);  /* lbcolanim_Apply(colanim, lbBgFlashColAnimData, idx, life) */
void lbBgFlashUpdateColAnim(HSD_GObj* gobj);                    /* runs the colanim (lbcolanim_Think), resetting it when it ends */

extern struct HSD_ObjAllocData lbBgFlash_alloc_data; /* the LbBgFlash pool (lbBgFlashInit) */

#ifdef __cplusplus
extern "C" {
#endif
struct Script2;
struct HSD_GObj;
void fn_lbBgFlashColAnimCallback(void* owner, struct Script2* s, u32 op); /* the background flash's lbcolanim_Think callback (no extra opcodes) */
void fn_lbBgFlashDestroy(struct HSD_GObj* gobj);
#ifdef __cplusplus
}
#endif

#endif
