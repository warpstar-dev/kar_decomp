#ifndef _KAR_HSD_ROBJ_H_
#define _KAR_HSD_ROBJ_H_

#include <sysdolphin/baselib/forward.h>
#include <sysdolphin/baselib/objalloc.h>

#define ROBJ_TYPE_MASK 0x70000000
#define REFTYPE_EXP 0x00000000
#define REFTYPE_JOBJ 0x10000000
#define REFTYPE_LIMIT 0x20000000
#define REFTYPE_BYTECODE 0x30000000
#define REFTYPE_IKHINT 0x40000000

struct HSD_Joint;

typedef struct HSD_Rvalue {
    struct HSD_Rvalue* next;
    u32 flags;
    HSD_JObj* jobj;
} HSD_Rvalue;

typedef struct HSD_RvalueList {
    u32 flags;
    struct HSD_Joint* joint;
} HSD_RvalueList;

typedef struct HSD_IKHint {
    f32 bone_length;
    f32 rotate_x;
} HSD_IKHint;

typedef struct HSD_Exp {
    union {
        f32 (*func)(void*);
        u8* bytecode;
    } expr;
    HSD_Rvalue* rvalue;
    u32 nb_args;
    u8 is_bytecode;
} HSD_Exp;

typedef struct HSD_ExpDesc {
    f32 (*func)(void*);
    HSD_RvalueList* rvalue;
} HSD_ExpDesc;

typedef struct HSD_ByteCodeExpDesc {
    u8* bytecode;
    HSD_RvalueList* rvalue;
} HSD_ByteCodeExpDesc;

/* Same as Melee. */
struct HSD_RObj {
    struct HSD_RObj* next;
    u32 flags;
    union {
        HSD_JObj* jobj;
        HSD_Exp exp;
        f32 limit;
        HSD_IKHint ik_hint;
    } u;
    HSD_AObj* aobj;
};

typedef struct HSD_RObjDesc {
    struct HSD_RObjDesc* next;
    u32 flags;
    union {
        u32 i;
        HSD_ExpDesc* exp;
        HSD_ByteCodeExpDesc* bcexp;
        HSD_IKHint* ik_hint;
        struct HSD_Joint* joint;
        f32 limit;
    } u;
} HSD_RObjDesc;

typedef struct HSD_RObjAnimJoint {
    struct HSD_RObjAnimJoint* next;
    HSD_AObjDesc* aobjdesc;
} HSD_RObjAnimJoint;

#ifdef __cplusplus
extern "C" {
#endif
void _HSD_RObjForgetMemory(void);
void HSD_RObjInitAllocData(void);
HSD_ObjAllocData* HSD_RObjGetAllocData(void);
HSD_ObjAllocData* HSD_RvalueObjGetAllocData(void);
HSD_RObj* HSD_RObjAlloc(void);
void HSD_RObjFree(HSD_RObj* robj);
void HSD_RObjSetFlags(HSD_RObj* robj, u32 flags);
HSD_RObj* HSD_RObjGetByType(HSD_RObj* robj, u32 type, u32 subtype);
void HSD_RObjAnimAll(HSD_RObj* robj);
void HSD_RObjRemoveAnimAllByFlags(HSD_RObj* robj, u32 flags);
void HSD_RObjReqAnimAllByFlags(HSD_RObj* robj, f32 startframe, u32 flags);
void HSD_RObjReqAnimAll(HSD_RObj* robj, f32 startframe);
void HSD_RObjAddAnimAll(HSD_RObj* robj, HSD_RObjAnimJoint* anim);
void HSD_RObjRemove(HSD_RObj* robj);
void HSD_RObjRemoveAll(HSD_RObj* robj);
void HSD_RObjResolveRefsAll(HSD_RObj* robj, HSD_RObjDesc* desc);
HSD_RObj* HSD_RObjLoadDesc(HSD_RObjDesc* robjdesc);
void HSD_RObjSetConstraintObj(HSD_RObj* robj, void* jobj);
void HSD_RObjUpdateAll(HSD_RObj* robj, void* obj, HSD_ObjUpdateFunc update_func);
int HSD_RObjGetGlobalPosition(HSD_RObj* robj, int type, Vec3* p);
void HSD_RvalueRemoveAll(HSD_Rvalue* rvalue);
void HSD_RvalueResolveRefsAll(HSD_Rvalue* rvalue, HSD_RvalueList* list);
void expEvaluate(HSD_Exp* exp, u32 type, void* obj, HSD_ObjUpdateFunc update_func);
#ifdef __cplusplus
}
#endif

static inline bool RObjHasFlags(HSD_RObj* robj)
{
    if ((robj->flags & ROBJ_TYPE_MASK) == 0) {
        return true;
    }
    return false;
}

static inline bool RObjHasFlags2(HSD_RObj* robj)
{
    if ((robj->flags & 0x80000000) != 0) {
        return true;
    }
    return false;
}

static inline bool RObjHasLimitReftype(HSD_RObj* robj)
{
    if ((robj->flags & ROBJ_TYPE_MASK) == REFTYPE_LIMIT) {
        return true;
    }
    return false;
}


#endif
