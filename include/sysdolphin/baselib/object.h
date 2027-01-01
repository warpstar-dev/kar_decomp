#ifndef _KAR_HSD_OBJECT_H_
#define _KAR_HSD_OBJECT_H_

#include <sysdolphin/baselib/forward.h>
#include <sysdolphin/baselib/class.h>
#include <sysdolphin/baselib/debug.h>

#define HSD_OBJ_NOREF ((u16) -1)
#define HSD_OBJ(o) ((HSD_Obj*) (o))
#define HSD_OBJECT_INFO(o) (o.parent.parent)
#define HSD_OBJECT_METHOD(o) ((o)->parent.parent.class_info)
#define HSD_OBJECT_PARENT_INFO(o) ((o)->parent.parent.head.parent)

typedef enum HSD_Type {
    AOBJ_TYPE = 1,
    COBJ_TYPE,
    DOBJ_TYPE,
    FOBJ_TYPE,
    FOG_TYPE,
    JOBJ_TYPE,
    LOBJ_TYPE,
    MOBJ_TYPE,
    POBJ_TYPE,
    ROBJ_TYPE,
    TOBJ_TYPE,
    WOBJ_TYPE,
    RENDER_TYPE,
    CHAN_TYPE,
    TEVREG_TYPE,
    CBOBJ_TYPE,
    HSD_MAX_TYPE
} HSD_Type;

#define MASK_OF(type) (1 << ((type) - 1))

/* struct HSD_Obj: sysdolphin/baselib/hsdtypes.h */

typedef struct HSD_ObjInfo {
    HSD_ClassInfo parent;
} HSD_ObjInfo;

extern HSD_ObjInfo hsdObj; /* object.c's class info, the parent of the HSD object classes */

void ObjInfoInit(void);

/* object.h assert lines are the same in KAR (93 / 158). */
static inline bool ref_DEC(void* o)
{
    bool ret;
    if ((ret = (HSD_OBJ(o)->ref_count == HSD_OBJ_NOREF))) {
        return ret;
    }
    return HSD_OBJ(o)->ref_count-- == 0;
}

static inline void ref_INC(void* o)
{
    HSD_OBJ(o)->ref_count++;
    HSD_ASSERT(93, HSD_OBJ(o)->ref_count != HSD_OBJ_NOREF);
}

static inline int ref_CNT(void* o)
{
    if (HSD_OBJ(o)->ref_count == HSD_OBJ_NOREF) {
        return -1;
    } else {
        return HSD_OBJ(o)->ref_count;
    }
}

static inline int iref_CNT(void* o)
{
    return HSD_OBJ(o)->ref_count_individual;
}

static inline bool iref_DEC(void* o)
{
    bool ret;
    if ((ret = (HSD_OBJ(o)->ref_count_individual == 0))) {
        return ret;
    }
    HSD_OBJ(o)->ref_count_individual -= 1;
    return HSD_OBJ(o)->ref_count_individual == 0;
}

static inline void iref_INC(void* o)
{
    HSD_OBJ(o)->ref_count_individual++;
    HSD_ASSERT(158, HSD_OBJ(o)->ref_count_individual != 0);
}

#endif
