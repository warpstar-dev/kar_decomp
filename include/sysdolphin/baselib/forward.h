#ifndef _KAR_HSD_FORWARD_H_
#define _KAR_HSD_FORWARD_H_

/*
 * KAR (GKYE01) sysdolphin base types, derived from the Melee decomp headers
 * (src/sysdolphin/baselib). KAR's HSD is a newer revision; layout differences
 * are documented in docs/idioms/hsd-kar-layouts.md and marked "KAR:" below.
 *
 * Function names follow config/GKYE01/symbols.txt (fn_ prefix). These headers
 * are opt-in: existing one-function units keep their local declarations.
 */

#include "types.h"

#ifndef __cplusplus
#ifndef bool
typedef int bool;
#define true 1
#define false 0
#endif
#endif

#include "dolphin/mtxtypes.h"
#include "dolphin/gxcolor.h"

typedef struct HSD_AObj HSD_AObj;
typedef struct HSD_AObjDesc HSD_AObjDesc;
typedef struct HSD_FObj HSD_FObj;
typedef struct HSD_FObjDesc HSD_FObjDesc;
typedef struct HSD_Obj HSD_Obj;
typedef struct HSD_JObj HSD_JObj;
typedef struct HSD_DObj HSD_DObj;
typedef struct HSD_MObj HSD_MObj;
typedef struct HSD_PObj HSD_PObj;
typedef struct HSD_TObj HSD_TObj;
typedef struct HSD_LObj HSD_LObj;
typedef struct HSD_CObj HSD_CObj;
typedef struct HSD_RObj HSD_RObj;
typedef struct HSD_WObj HSD_WObj;
typedef struct HSD_Spline HSD_Spline;
typedef struct HSD_SList HSD_SList;

/* 12-byte animation value passed to update callbacks (Melee layout). */
typedef union HSD_ObjData {
    f32 fv;
    s32 iv;
    struct {
        f32 x, y, z;
    } p;
} HSD_ObjData;

typedef void (*HSD_ObjUpdateFunc)(void* obj, int type, HSD_ObjData* val);

#endif
