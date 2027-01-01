#ifndef SYSDOLPHIN_BASELIB_WOBJ_H
#define SYSDOLPHIN_BASELIB_WOBJ_H

/*
 * HSD_WObj: a world-space point object (a camera's eye position / interest), sysdolphin wobj.c
 * (HSD_WObjInit/LoadDesc/SetPosition[XYZ]/GetPosition/AddAnim/InterpretAnim). Layout from the
 * lib units' own views: flags at 0x8 (SetPosition sets 2 and clears 1; GetPosition
 * re-derives pos while 1 is set), pos at 0xC, the AObj/RObj
 * animation state at 0x18/0x1C.
 */

#include "types.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/object.h"

struct HSD_WObj {
    /* 0x00 */ HSD_Obj parent;
    /* 0x08 */ u32 flags;
    /* 0x0C */ Vec3 pos;
    /* 0x18 */ HSD_AObj* aobj;
    /* 0x1C */ struct HSD_RObj* robj;  /* HSD_RObj list */
};

typedef struct HSD_WObjDesc {
    /* 0x00 */ char* class_name;
    /* 0x04 */ Vec3 pos;
    /* 0x10 */ struct HSD_RObjDesc* robjdesc;
} HSD_WObjDesc; /* KAR: 0x14 bytes, no Melee `next` (sislib.c / lbfade.c / hsd_3982.c descs sit 0x14 apart) */

typedef struct HSD_WObjAnim {
    /* 0x0 */ struct HSD_AObjDesc* aobjdesc;
    /* 0x4 */ struct HSD_RObjAnimJoint* robjanim;
} HSD_WObjAnim;

/* Class info as in Melee's wobj.h, plus KAR's update callback at 0x40 (WObjInfoInit stores WObjUpdateFunc
 * there and HSD_WObjInterpretAnim passes it to HSD_AObjInterpretAnim; same as HSD_CObjInfo). */
typedef struct HSD_WObjInfo {
    /* 0x00 */ HSD_ObjInfo parent;
    /* 0x3C */ int (*load)(HSD_WObj* wobj, HSD_WObjDesc* desc);
    /* 0x40 */ HSD_ObjUpdateFunc update; /* KAR */
} HSD_WObjInfo;

extern HSD_WObjInfo hsdWObj;

#define HSD_WOBJ_INFO(i) ((HSD_WObjInfo*) (i))
#define HSD_WOBJ_METHOD(o) HSD_WOBJ_INFO(HSD_CLASS_METHOD(o))

void HSD_WObjSetDefaultClass(HSD_ClassInfo* info);

static inline void HSD_WObjUnref(HSD_WObj* wobj)
{
    if (wobj == NULL) {
        return;
    }

    if (ref_DEC(wobj) != 0) {
        if (wobj != NULL) {
            HSD_OBJECT_METHOD(wobj)->release((HSD_Class*) wobj);
            HSD_OBJECT_METHOD(wobj)->destroy((HSD_Class*) wobj);
        }
    }
}

static inline void HSD_WObjClearFlags(HSD_WObj* wobj, u32 flags)
{
    wobj->flags &= ~flags;
}

struct HSD_WObj;
struct HSD_WObjAnim;
struct HSD_WObjDesc;
struct Vec3;
void HSD_WObjReqAnim(struct HSD_WObj* wobj, f32 frame);
void HSD_WObjAddAnim(struct HSD_WObj* wobj, struct HSD_WObjAnim* anim);
void HSD_WObjInterpretAnim(struct HSD_WObj* wobj);
struct HSD_WObj* HSD_WObjLoadDesc(struct HSD_WObjDesc* desc);
void HSD_WObjSetPosition(struct HSD_WObj* wobj, struct Vec3* pos);
void HSD_WObjSetPositionX(HSD_WObj* wobj, f32 val);
void HSD_WObjSetPositionY(HSD_WObj* wobj, f32 val);
void HSD_WObjGetPosition(struct HSD_WObj* wobj, struct Vec3* vec);
void HSD_WObjSetPositionZ(HSD_WObj* wobj, f32 val);
struct HSD_WObj* HSD_WObjAlloc(void);

struct HSD_WObj;
struct HSD_WObjDesc;
void HSD_WObjInit(struct HSD_WObj* wobj, struct HSD_WObjDesc* desc);

#endif
