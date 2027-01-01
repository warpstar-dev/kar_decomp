#ifndef SYSDOLPHIN_BASELIB_FOG_H
#define SYSDOLPHIN_BASELIB_FOG_H

/*
 * sysdolphin fog.c (HSD_Fog / HSD_FogAdj), named as Melee's fog.h. KAR layouts differ from Melee:
 * HSD_FogAdj carries a flags word at 0x8 (HSD_FogAdjGetFlags reads it; bits 1/2/4 pick the given center / width / mtx
 * in HSD_FogSet), so center/width/mtx sit 4 bytes later, and HSD_FogAdjDesc starts with the same flags;
 * HSD_Fog has an end scale at 0x20 (HSD_FogInit sets 1.0, HSD_FogSet multiplies the end distance);
 * HSD_FogInfo carries the update callback at 0x3C (FogInfoInit). Sizes from FogInfoInit/FogAdjInfoInit.
 */

#include "types.h"
#include "dolphin/gxcolor.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/forward.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/object.h"

typedef struct HSD_FogAdj {
    /* 0x00 */ HSD_Obj parent;
    /* 0x08 */ u32 flags; /* KAR */
    /* 0x0C */ s16 center;
    /* 0x0E */ u16 width;
    /* 0x10 */ Mtx44 mtx;
    /* 0x50 */ HSD_AObj* aobj;
} HSD_FogAdj; /* 0x54 */

typedef struct HSD_Fog {
    /* 0x00 */ HSD_Obj parent;
    /* 0x08 */ u32 type;
    /* 0x0C */ HSD_FogAdj* fog_adj;
    /* 0x10 */ f32 start;
    /* 0x14 */ f32 end;
    /* 0x18 */ GXColor color;
    /* 0x1C */ HSD_AObj* aobj;
    /* 0x20 */ f32 end_scale; /* KAR */
} HSD_Fog; /* 0x24 */

typedef struct HSD_FogAdjDesc {
    /* 0x00 */ u32 flags; /* KAR */
    /* 0x04 */ u16 center;
    /* 0x06 */ u16 width;
    /* 0x08 */ Mtx44 mtx;
} HSD_FogAdjDesc;

typedef struct HSD_FogDesc {
    /* 0x00 */ u32 type;
    /* 0x04 */ HSD_FogAdjDesc* fogadjdesc;
    /* 0x08 */ f32 start;
    /* 0x0C */ f32 end;
    /* 0x10 */ GXColor color;
} HSD_FogDesc;

typedef struct HSD_FogInfo {
    /* 0x00 */ HSD_ObjInfo parent;
    /* 0x3C */ HSD_ObjUpdateFunc update; /* KAR */
} HSD_FogInfo; /* 0x40 */

typedef struct HSD_FogAdjInfo {
    /* 0x00 */ HSD_ObjInfo parent;
} HSD_FogAdjInfo; /* 0x3C */

extern HSD_FogInfo hsdFog;
extern HSD_FogAdjInfo hsdFogAdj;

void fog_SetCurrent(HSD_Fog* fog);
HSD_Fog* fog_GetCurrent(void);
void HSD_FogSet(HSD_Fog* fog);
HSD_Fog* HSD_FogLoadDesc(HSD_FogDesc* desc);
void HSD_FogInit(HSD_Fog* fog, HSD_FogDesc* desc);
GXColor HSD_FogGetColor(HSD_Fog* fog);
HSD_FogAdj* HSD_FogAdjLoadDesc(HSD_FogAdjDesc* desc);
void HSD_FogAdjInit(HSD_FogAdj* adj, HSD_FogAdjDesc* desc);
u32 HSD_FogAdjGetFlags(HSD_FogAdj* adj);
void FogUpdateFunc(HSD_Fog* fog, u32 type, HSD_ObjData* val);

#ifndef __cplusplus /* C++: the conditional is a void* */
static inline HSD_FogAdj* HSD_FogGetAdj(HSD_Fog* fog)
{
    return fog ? fog->fog_adj : NULL;
}
#endif

#endif
