#ifndef _KAR_HSD_DOBJ_H_
#define _KAR_HSD_DOBJ_H_

/*
 * KAR dobj.h subset: the display-object class (lib/dobj.c). Names as in Melee's
 * sysdolphin/baselib/dobj.h; KAR's class info is 0x48 (DObjInfoInit), with `update` at 0x44
 * (DObjAnim passes it to HSD_AObjInterpretAnim). struct HSD_DObj: sysdolphin/baselib/hsdtypes.h.
 */

#include <sysdolphin/baselib/forward.h>
#include <sysdolphin/baselib/class.h>
#include <sysdolphin/baselib/hsdtypes.h>

struct HSD_MObjDesc;

typedef struct HSD_DObjDesc {
    /* 0x00 */ char* class_name;
    /* 0x04 */ struct HSD_DObjDesc* next;
    /* 0x08 */ struct HSD_MObjDesc* mobjdesc;
    /* 0x0C */ struct HSD_PObjDesc* pobjdesc;  /* HSD_PObjDesc list */
} HSD_DObjDesc;

/* 0x48 */
typedef struct HSD_DObjInfo {
    /* 0x00 */ HSD_ClassInfo parent;
    /* 0x3C */ void (*disp)(HSD_DObj* dobj, Mtx vmtx, Mtx pmtx, u32 rendermode);
    /* 0x40 */ int (*load)(HSD_DObj* dobj, HSD_DObjDesc* desc);
    /* 0x44 */ HSD_ObjUpdateFunc update; /* KAR */
} HSD_DObjInfo;

#define HSD_DOBJ_INFO(i) ((HSD_DObjInfo*) (i))
#define HSD_DOBJ_METHOD(o) HSD_DOBJ_INFO(HSD_CLASS_METHOD(o))

/* lib/dobj.c: the DObj class (fl_indirectload's indirect-texture DObj derives from it) */
extern HSD_DObjInfo hsdDObj;
#ifdef __cplusplus
extern "C" {
#endif
void HSD_DObjSetDefaultClass(HSD_ClassInfo* info);

u32 HSD_DObjGetFlags(HSD_DObj* dobj);

void HSD_DObjSetFlags(HSD_DObj* dobj, u32 flags);
void HSD_DObjClearFlags(HSD_DObj* dobj, u32 flags);

struct HSD_DObj;
void HSD_DObjRemoveAll(struct HSD_DObj* dobj);
struct HSD_DObj* HSD_DObjLoadDesc(struct HSD_DObjDesc* desc);

struct HSD_DObj;
struct HSD_DObjDesc;
struct HSD_MatAnim;
struct HSD_ShapeAnimDObj;
void HSD_DObjSetCurrent(struct HSD_DObj* dobj);
void HSD_DObjRemoveAnimAllByFlags(struct HSD_DObj* dobj, u32 flags);
void HSD_DObjAddAnimAll(struct HSD_DObj* dobj, struct HSD_MatAnim* matanim, struct HSD_ShapeAnimDObj* shapeanimdobj);
void HSD_DObjReqAnimAllByFlags(struct HSD_DObj* dobj, f32 startframe, u32 flags);
void HSD_DObjAnimAll(struct HSD_DObj* dobj);
void HSD_DObjResolveRefsAll(struct HSD_DObj* dobj, struct HSD_DObjDesc* desc);
void HSD_DObjDisp(HSD_DObj* dobj, Mtx vmtx, Mtx pmtx, u32 rendermode);

HSD_DObj* HSD_DObjAlloc(void);
void DObjInfoInit(void);

#ifndef __cplusplus /* C++: the conditional is a void* */
static inline HSD_DObj* HSD_DObjGetNext(HSD_DObj* dobj)
{
    return dobj ? dobj->next : NULL;
}

static inline HSD_MObj* HSD_DObjGetMObj(HSD_DObj* dobj)
{
    return dobj ? dobj->mobj : NULL;
}
#endif

#ifdef __cplusplus
}
#endif

#endif
