#ifndef _KAR_HSD_GOBJTYPES_H_
#define _KAR_HSD_GOBJTYPES_H_

/*
 * KAR (GKYE01) HSD_GObj layout, type-only (see hsdtypes.h for the policy).
 * Same layout and names as Melee's sysdolphin/baselib/gobj.h; game units
 * include this instead of a local `GObj { u8 pad0[0x28]; ... }` view, and
 * baselib/gobj.h includes it for the full API.
 *
 * hsd_obj is the object the GObj renders (an HSD_JObj for almost every game
 * object; GET_JOBJ is Melee's accessor). user_data is the per-kind work block
 * (rider, item, menu panel, ...); units cast it to their own struct.
 */

#include "types.h"

typedef struct HSD_GObj HSD_GObj;

struct HSD_GObj {
    /* 0x00 */ u16 classifier;
    /* 0x02 */ u8 p_link;
    /* 0x03 */ u8 gx_link;
    /* 0x04 */ u8 p_priority;
    /* 0x05 */ u8 render_priority;
    /* 0x06 */ u8 obj_kind;
    /* 0x07 */ u8 user_data_kind;
    /* 0x08 */ struct HSD_GObj* next;
    /* 0x0C */ struct HSD_GObj* prev;
    /* 0x10 */ struct HSD_GObj* next_gx;
    /* 0x14 */ struct HSD_GObj* prev_gx;
    /* 0x18 */ struct HSD_GObjProc* proc;
    /* 0x1C */ void (*render_cb)(struct HSD_GObj* gobj, u32 pass);
    /* 0x20 */ u64 gxlink_prios;
    /* 0x28 */ void* hsd_obj;
    /* 0x2C */ void* user_data;
    /* 0x30 */ void (*user_data_remove_func)(void* data);
    /* 0x34 */ void* x34_unk;
};

#define GET_JOBJ(gobj) ((struct HSD_JObj*) (gobj)->hsd_obj)

#endif
