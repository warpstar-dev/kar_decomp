#ifndef _KAR_HSD_AOBJ_H_
#define _KAR_HSD_AOBJ_H_

#include <sysdolphin/baselib/forward.h>
#include <sysdolphin/baselib/debug.h>
#include <sysdolphin/baselib/fobj.h>
#include <sysdolphin/baselib/objalloc.h>
#include <sysdolphin/baselib/object.h>
#include <sysdolphin/baselib/hsdtypes.h>

#define AOBJ_REWINDED (1 << 26)
#define AOBJ_FIRST_PLAY (1 << 27)
#define AOBJ_NO_UPDATE (1 << 28)
#define AOBJ_LOOP (1 << 29)
#define AOBJ_NO_ANIM (1 << 30)

/* Same as Melee, 0x1C bytes. */
/* struct HSD_AObj: sysdolphin/baselib/hsdtypes.h */

struct HSD_AObjDesc {
    u32 flags;
    f32 end_frame;
    HSD_FObjDesc* fobjdesc;
    void* obj_id;
};

typedef struct HSD_AnimJoint {
    struct HSD_AnimJoint* child;
    struct HSD_AnimJoint* next;
    HSD_AObjDesc* aobjdesc;
    struct HSD_RObjAnimJoint* robj_anim;
    u32 flags;
} HSD_AnimJoint;

/* HSD_ForeachAnim's variadic argument, handed to the callback per arg_type (Melee aobj.h) */
typedef union _callbackArg {
    f32 f;
    u32 d;
    void* v;
} callbackArg;

#ifdef __cplusplus
extern "C" {
#endif

void HSD_AObjInitAllocData(void);
HSD_ObjAllocData* HSD_AObjGetAllocData(void);
u32 HSD_AObjGetFlags(HSD_AObj* aobj);
void HSD_AObjSetFlags(HSD_AObj* aobj, u32 flags);
void HSD_AObjClearFlags(HSD_AObj* aobj, u32 flags);
void HSD_AObjSetFObj(HSD_AObj* aobj, HSD_FObj* fobj);
void HSD_AObjInitEndCallBack(void);
void HSD_AObjInvokeCallBacks(void);
void HSD_AObjReqAnim(HSD_AObj* aobj, f32 frame);
void HSD_AObjStopAnim(HSD_AObj* aobj, void* obj, HSD_ObjUpdateFunc func);
void HSD_AObjInterpretAnim(HSD_AObj* aobj, void* obj,
                              HSD_ObjUpdateFunc update_func);
HSD_AObj* HSD_AObjLoadDesc(HSD_AObjDesc* aobjdesc);
void HSD_AObjRemove(HSD_AObj* aobj);
HSD_AObj* HSD_AObjAlloc(void);
void HSD_AObjFree(HSD_AObj* aobj);
void HSD_ForeachAnim(void* obj, u32 type, int mask, void* func, u32 arg_type, ...); /* aobj.c */
void HSD_AObjSetRate(HSD_AObj* aobj, f32 rate);
void HSD_AObjSetRewindFrame(HSD_AObj* aobj, f32 frame);
void HSD_AObjSetEndFrame(HSD_AObj* aobj, f32 frame);
void HSD_AObjSetCurrentFrame(HSD_AObj* aobj, f32 frame);
void _HSD_AObjForgetMemory(void);

#ifdef __cplusplus
}
#endif

static inline f32 HSD_AObjGetCurrFrame(HSD_AObj* aobj)
{
    HSD_ASSERT(0x95, aobj);
    return aobj->curr_frame;
}

static inline f32 HSD_AObjGetEndFrame(HSD_AObj* aobj)
{
    HSD_ASSERT(0xAB, aobj);
    return aobj->end_frame;
}

#endif
