#ifndef GAME_LBSHADOW_H
#define GAME_LBSHADOW_H

/* lbshadow.c's per-shadow user data (pool lbShadow_alloc_data, 0x24 bytes, lbShadow_Init): lbShadow_Create creates a
 * gobj (kind 0x18) whose user data owns an HSD_Shadow cast by the owner's jobj; lbShadow_RenderAll renders every one
 * of them each frame from the scene's first shadow light ("cant fine shadow light!"). */

#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/shadow.h"
#include "sysdolphin/baselib/gobjtypes.h"

typedef struct LbShadow {
    /* 0x00 */ HSD_Shadow* shadow;
    /* 0x04 */ HSD_GObj* owner;          /* its jobj casts the shadow; the render gobj while it renders */
    /* 0x08 */ Vec3 pos;                 /* the projection centre (lbShadow_SetCenter) */
    /* 0x14 */ f32 size;                 /* half extent of the viewing rect */
    /* 0x18 */ u32 intensity;            /* HSD_Shadow.intensity (0x80 at create) */
    /* 0x1C */ void (*cb)(HSD_GObj* owner); /* called before the shadow renders */
    /* 0x20 */ u8 inactive : 1;          /* lbShadow_Deactivate sets it with HSD_ShadowSetActive(shadow, 0); skipped */
    u8 var_light_from_above : 1;        /* the shadow is cast from 100 straight above instead of along the scene light */
    u8 rest : 6;
} LbShadow; /* size 0x24 */

extern struct HSD_ObjAllocData lbShadow_alloc_data;

#ifdef __cplusplus
extern "C" {
#endif
struct HSD_JObj;
struct HSD_GObj;
struct Vec3;
void JObj_EnableShadow(struct HSD_JObj* p);
void lbShadow_Free(void* user_data);
struct HSD_GObj* lbShadow_Create(struct HSD_GObj* owner);
void lbShadow_Activate(struct HSD_GObj* p);
void lbShadow_Deactivate(struct HSD_GObj* p);
void lbShadow_SetCenter(struct HSD_GObj* p, struct Vec3* v, f32 size);
void lbShadow_SetLightFromAbove(struct HSD_GObj* p);

void lbShadow_Init(void);
void lbShadow_RenderAll(void);
#ifdef __cplusplus
}
#endif

#endif
