#ifndef GAME_LBFADE_H
#define GAME_LBFADE_H

/* lbfade.c's screen fades. lbfade_CreateGObj creates one gobj per fade (classifier 7, p_link 0x1D,
 * HSD_GObjPLinkHead[0x1D]) whose user data is an LbFadeData from lbFade_AllocData (0x60 bytes, 0x20 at most). lbfade_GX
 * draws it while the current camera's render priority is `link` (and its cobj is `cobj` when set); lbfade_Init /
 * lbfade_SetGXLink create the default fade camera of that priority (lbfade_LoadCObj). Ids
 * 1..LbFadeId_FixId_Max-1 are the fixed fades of lbFadeData (their own camera link and viewport). */

#include "types.h"
#include "dolphin/gxcolor.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"

typedef struct LbFadeData {
    /* 0x00 */ s32 id;
    /* 0x04 */ s32 link;            /* the render priority of the camera it draws with (0x15 at create) */
    /* 0x08 */ HSD_CObj* cobj;      /* NULL: any camera of that priority (lbfade_SetCObj) */
    /* 0x0C */ u32 pass;            /* the render pass it draws in (2 at create, lbfade_SetPass) */
    /* 0x10 */ HSD_RectF32 rect;    /* the viewport the 640x480 screen maps to */
    /* 0x20 */ u8 var_hidden : 1;   /* set at create: not drawn until a ramp starts */
    u8 mode : 7;
    /* 0x21 */ u8 finished : 1;     /* the fade is finished (lbfade_IsFinished) */
    u8 pad21 : 7;
    /* 0x22 */ GXColor color;
    u8 pad26[0x28 - 0x26];
    /* 0x28 */ GXColor from;
    /* 0x2C */ u8 target[4];
    /* 0x30 */ f32 cur[4];
    /* 0x40 */ f32 rate[4];
    /* modes 3 / 4 (lbfade_GX, lbfade_Proc): a block wipe that fills (3) or clears (4) the screen in black
     * rows top to bottom, its cursor advancing wipeStepX across a row, then wipeStepY down */
    /* 0x50 */ u8 wipe;             /* the wipe pattern (only 0 is handled) */
    u8 wipeStepX;
    u8 wipeStepY;                   /* also the row height */
    u8 pad53;
    s32 wipeX;                      /* the cursor in the current row */
    s32 wipeY;                      /* the current row's top */
    s32 wipeSpeed;                  /* cursor steps per frame */
} LbFadeData; /* size 0x60 */

/* lbFadeData: a fixed fade's camera link and viewport */
typedef struct LbFadeFixData {
    s32 id;
    s32 link;
    HSD_RectF32 rect;
} LbFadeFixData;

void lbfade_StepColor(LbFadeData* fade);
void lbfade_Draw(HSD_RectF32* rect, s32 x, s32 y, s32 w, s32 h, u8 r, u8 g, u8 b, u8 a);
void lbfade_GX(HSD_GObj* gobj, u32 pass);
void lbfade_Proc(HSD_GObj* gobj);
void lbfade_FreeUserData(void* obj);
HSD_GObj* lbfade_CreateGObj(s32 id, u8 link);
void lbfade_Init(void);
s32 lbfade_Create(u8 link);
void lbfade_Destroy(s32 id);
void lbfade_SetCObj(s32 id, HSD_CObj* cobj);
void lbfade_SetGXLink(s32 id, s32 link);
void lbfade_SetPass(s32 id, u32 pass);
void lbfade_FadeOutToBlack(s32 id, s32 frames);
void lbfade_FadeInFromBlack(s32 id, s32 frames);
void lbfade_FadeOutToWhite(s32 id, s32 frames);
void lbfade_FadeInFromWhite(s32 id, s32 frames);
void lbfade_StartColorRamp(s32 id, GXColor* from, GXColor* to, s32 frames);
s32 lbfade_GetCurrentColor(s32 id, GXColor* out);
s32 lbfade_IsFinished(s32 id);
HSD_CObj* lbfade_LoadCObj(void);

f32 lbEaseOut(f32 x);

#endif
