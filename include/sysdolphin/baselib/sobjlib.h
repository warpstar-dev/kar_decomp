#ifndef _SYSDOLPHIN_BASELIB_SOBJLIB_H_
#define _SYSDOLPHIN_BASELIB_SOBJLIB_H_

/* HSD sobjlib.c (src/lib/sobjlib.c; Melee src/sysdolphin/baselib/sobjlib.h). */

#include "types.h"
#include "sysdolphin/baselib/gobj.h"

/* HSD_SObj (Melee sobjlib.h): the sprite object, 0x9C (sobj_alloc_data's size); KAR only links the list free / init
 * functions, so the members past gobj stay a byte run */
typedef struct HSD_SObj HSD_SObj;
struct HSD_SObj {
    /* 0x00 */ u32 x0;
    /* 0x04 */ HSD_SObj* next;
    /* 0x08 */ HSD_SObj* prev;
    /* 0x0C */ struct HSD_GObj* gobj;
    /* 0x10 */ u8 pad10[0x9C - 0x10];
};

#ifdef __cplusplus
extern "C" {
#endif

void HSD_SObjLib_Init(void);
void HSD_SObjLib_FreeAll(HSD_SObj* sobj);

extern GObjFuncs var_sobjGObjFuncs;
extern u8 var_sobjGObjKind; /* the object kind GObj_AddFuncTable gives var_sobjGObjFuncs; HSD_GObj.obj_kind of a sprite object */

#ifdef __cplusplus
}
#endif

#endif
