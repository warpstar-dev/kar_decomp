#include "types.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/wobj.h"
#include "sysdolphin/baselib/robj.h"
#include "sysdolphin/baselib/debug.h"
#include "sysdolphin/baselib/objalloc.h"
#include "msl/string.h"
#include "msl/math.h"
#include "sysdolphin/baselib/fobj.h"
#include "sysdolphin/baselib/jobj.h"
#include "sysdolphin/baselib/id.h"
#include "sysdolphin/baselib/aobj.h"
#include "sysdolphin/baselib/fog.h"

HSD_ObjAllocData aobj_alloc_data; 
static s32 AObjEndedCount;
static s32 AObjActiveCount;
static HSD_SList* endcallback_list;

void HSD_AObjInitAllocData(void)
{
    HSD_ObjAllocInit(&aobj_alloc_data, sizeof(HSD_AObj), 4);
}

HSD_ObjAllocData* HSD_AObjGetAllocData(void)
{
    return &aobj_alloc_data;
}

u32 HSD_AObjGetFlags(HSD_AObj* aobj)
{
    return aobj ? aobj->flags : 0;
}

void HSD_AObjSetFlags(HSD_AObj* aobj, u32 flags)
{
    if (aobj) {
        flags &= 0x30000000;
        aobj->flags |= flags;
    }
}

void HSD_AObjClearFlags(HSD_AObj* aobj, u32 flags)
{
    if (aobj) {
        flags &= 0x30000000;
        aobj->flags &= ~flags;
    }
}

void HSD_AObjSetFObj(HSD_AObj* aobj, HSD_FObj* fobj)
{
    if (!aobj) {
        return;
    }

    if (aobj->fobj) {
        HSD_FObjRemoveAll(aobj->fobj);
    }
    aobj->fobj = fobj;
}

void HSD_AObjInitEndCallBack(void)
{
    AObjEndedCount = 0;
    AObjActiveCount = 0;
}

void HSD_AObjInvokeCallBacks(void)
{
    HSD_SList* list;

    if (AObjEndedCount != 0 && AObjActiveCount == 0) {
        list = endcallback_list;
        while (list) {
            void (*func)(void) = list->data;
            (*func)();
            list = list->next;
        }
    }
}

void HSD_AObjReqAnim(HSD_AObj* aobj, f32 frame)
{
    u32 flags;

    if (!aobj) {
        return;
    }

    aobj->curr_frame = frame;

    flags = aobj->flags & ~0x40000000;
    aobj->flags = flags | 0x08000000;

    HSD_FObjReqAnimAll(aobj->fobj, frame);
}

void HSD_AObjStopAnim(HSD_AObj* aobj, void* obj, HSD_ObjUpdateFunc func)
{
    if (!aobj) {
        return;
    }

    HSD_FObjStopAnimAll(aobj->fobj, obj, func, aobj->framerate);
    aobj->flags |= 0x40000000;
}

void HSD_AObjInterpretAnim(HSD_AObj* aobj, void* obj,
                           HSD_ObjUpdateFunc update_func)
{
    f32 rate = 0;

    if (!aobj || aobj->flags & 0x40000000) {
        return;
    }

    if (aobj->flags & 0x08000000) {
        aobj->flags &= 0xF7FFFFFF;
        rate = 0.0f;
    } else {
        rate = aobj->framerate;
        aobj->curr_frame += aobj->framerate;
    }

    if ((aobj->flags & 0x20000000) && aobj->end_frame <= aobj->curr_frame) {
        if (aobj->rewind_frame < aobj->end_frame) {
            HSD_FObjStopAnimAll(aobj->fobj, obj, update_func, rate);
            aobj->curr_frame = aobj->rewind_frame + fmod(aobj->curr_frame - aobj->rewind_frame, aobj->end_frame - aobj->rewind_frame);
            HSD_FObjReqAnimAll(aobj->fobj, aobj->curr_frame);
        } else {
            aobj->curr_frame = aobj->end_frame;
        }
        rate = 0.0f;
        aobj->flags |= 0x04000000;
    } else {
        aobj->flags &= 0xFBFFFFFF;
    }

    if (aobj->flags & 0x10000000) {
        HSD_FObjInterpretAnimAll(aobj->fobj, obj, NULL, rate);
    } else {
        HSD_FObjInterpretAnimAll(aobj->fobj, obj, update_func, rate);
    }

    if (!(aobj->flags & 0x20000000) && aobj->end_frame <= aobj->curr_frame) {
        HSD_AObjStopAnim(aobj, obj, update_func);
    }

    if (aobj->flags & 0x40000000) {
        AObjEndedCount += 1;
    } else {
        AObjActiveCount += 1;
    }
}

HSD_AObj* HSD_AObjLoadDesc(HSD_AObjDesc* aobjdesc)
{
    HSD_FObj* fobj;
    u32 id;
    HSD_JObj* jobj;
    HSD_AObj* aobj;

    if (aobjdesc != NULL) {
        aobj = HSD_AObjAlloc();
        HSD_AObjSetFlags(aobj, aobjdesc->flags);
        HSD_AObjSetRewindFrame(aobj, 0.0f);
        HSD_AObjSetEndFrame(aobj, aobjdesc->end_frame);
        fobj = HSD_FObjLoadDesc(aobjdesc->fobjdesc);
        HSD_AObjSetFObj(aobj, fobj);
        id = (u32) aobjdesc->obj_id;
        if (id != 0U) {
            jobj = HSD_IDGetDataFromTable(0, id, 0);
            if (jobj != NULL) {
                HSD_JObjRef(jobj);
            } else {
                jobj = HSD_JObjLoadJoint(aobjdesc->obj_id);
            }
            if (aobj != NULL) {
                if (aobj->hsd_obj != NULL) {
                    HSD_JObjUnref((HSD_JObj*) aobj->hsd_obj);
                }
                aobj->hsd_obj = &jobj->object;
            }
        }
        return aobj;
    }
    return NULL;
}

void HSD_AObjRemove(HSD_AObj* aobj)
{
    if (!aobj) {
        return;
    }

    if (aobj) {
        if (aobj->fobj) {
            HSD_FObjRemoveAll(aobj->fobj);
        }
        aobj->fobj = NULL;
    }

    if (aobj) {
        if (aobj->hsd_obj != NULL) {
            HSD_JObjUnref((HSD_JObj*) aobj->hsd_obj);
        }
        aobj->hsd_obj = NULL;
    }
    HSD_AObjFree(aobj);
}

HSD_AObj* HSD_AObjAlloc(void)
{
    HSD_AObj* new = HSD_ObjAlloc(&aobj_alloc_data);
    if (new == NULL) {
        __assert("aobj.c", 0x1e9, "new");
    }

    memset(new, 0, sizeof(HSD_AObj));
    new->flags = 0x40000000;
    new->framerate = 1.0f;
    return new;
}

void HSD_AObjFree(HSD_AObj* aobj)
{
    if (!aobj) {
        return;
    }

    HSD_ObjFree(&aobj_alloc_data, aobj);
}

static inline void callbackForeachFunc(HSD_AObj* aobj, void* obj, u32 type,
                                void* func, u32 arg_type,
                                callbackArg* arg)
{
    switch (arg_type) {
    case 0:
        (*(void (*)(HSD_AObj*)) func)(aobj);
        return;
    case 1:
        (*(void (*)(HSD_AObj*, f32)) func)(aobj, arg->f);
        return;
    case 2:
        (*(void (*)(HSD_AObj*, void*)) func)(aobj, arg->v);
        return;
    case 3:
        (*(void (*)(HSD_AObj*, u32)) func)(aobj, arg->d);
        return;
    case 4:
        (*(void (*)(HSD_AObj*, void*)) func)(aobj, obj);
        return;
    case 8:
        (*(void (*)(HSD_AObj*, void*, u32)) func)(aobj, obj, type);
        return;
    case 5:
        (*(void (*)(HSD_AObj*, void*, f32)) func)(aobj, obj, arg->f);
        return;
    case 6:
        (*(void (*)(HSD_AObj*, void*, void*)) func)(aobj, obj, arg->v);
        return;
    case 7:
        (*(void (*)(HSD_AObj*, void*, u32)) func)(aobj, obj, arg->d);
        return;
    case 9:
        (*(void (*)(HSD_AObj*, void*, u32, f32)) func)(aobj, obj, type, arg->f);
        return;
    case 10:
        (*(void (*)(HSD_AObj*, void*, u32, void*)) func)(aobj, obj, type, arg->v);
        return;
    case 11:
        (*(void (*)(HSD_AObj*, void*, u32, u32)) func)(aobj, obj, type, arg->d);
        return;
    }
}

static inline void FogForeachAnim(HSD_Fog* fog, int mask, void* func, u32 arg_type, callbackArg* arg)
{
    if (mask & 0x10 && fog != NULL && fog->aobj != NULL) {
        callbackForeachFunc(fog->aobj, fog, 5, func, arg_type, arg);
    }
}

static inline void TObjForeachAnim(HSD_TObj* tobj, int mask, void* func, u32 arg_type, callbackArg* arg)
{
    for (; tobj != NULL; tobj = tobj->next) {
        if (mask & 0x400 && tobj->aobj != NULL) {
            callbackForeachFunc(tobj->aobj, tobj, 11, func, arg_type, arg);
        }
    }
}

static inline void RObjForeachAnim(HSD_RObj* robj, int mask, void* func, u32 arg_type, callbackArg* arg)
{
    for (; robj != NULL; robj = robj->next) {
        if (mask & 0x200 && robj->aobj != NULL) {
            callbackForeachFunc(robj->aobj, robj, 10, func, arg_type, arg);
        }
    }
}

static inline void WObjForeachAnim(HSD_WObj* wobj, int mask, void* func, u32 arg_type, callbackArg* arg)
{
    if (wobj == NULL) {
        return;
    }
    if (mask & 0x800 && wobj->aobj != NULL) {
        callbackForeachFunc(wobj->aobj, wobj, 12, func, arg_type, arg);
    }
    RObjForeachAnim(wobj->robj, mask, func, arg_type, arg);
}

static inline void PObjForeachAnim(HSD_PObj* pobj, int mask, void* func, u32 arg_type, callbackArg* arg)
{
    for (; pobj != NULL; pobj = pobj->next) {
        if (mask & 0x100 && pobj->aobj != NULL) {
            callbackForeachFunc(pobj->aobj, pobj, 9, func, arg_type, arg);
        }
    }
}

static inline void MObjForeachAnim(HSD_MObj* mobj, int mask, void* func, u32 arg_type, callbackArg* arg)
{
    if (mobj == NULL) {
        return;
    }
    if (mask & 0x80 && mobj->aobj != NULL) {
        callbackForeachFunc(mobj->aobj, mobj, 8, func, arg_type, arg);
    }
    TObjForeachAnim(mobj->tobj, mask, func, arg_type, arg);
}

static void CObjForeachAnim(HSD_CObj* cobj, int mask, void* func, u32 arg_type, callbackArg* arg)
{
    if (cobj == NULL) {
        return;
    }

    if (mask & 2 && cobj->aobj != NULL) {
        callbackForeachFunc(cobj->aobj, cobj, 2, func, arg_type, arg);
    }
    WObjForeachAnim(cobj->eyepos, mask, func, arg_type, arg);
    WObjForeachAnim(cobj->interest, mask, func, arg_type, arg);
}

static void LObjForeachAnim(HSD_LObj* lobj, int mask, void* func, u32 arg_type, callbackArg* arg)
{
    for (; lobj != NULL; lobj = lobj->next) {
        if (mask & 0x40 && lobj->aobj != NULL) {
            callbackForeachFunc(lobj->aobj, lobj, 7, func, arg_type, arg);
        }
        WObjForeachAnim(lobj->position, mask, func, arg_type, arg);
        WObjForeachAnim(lobj->interest, mask, func, arg_type, arg);
    }
}

static void DObjForeachAnim(HSD_DObj* dobj, int mask, void* func, u32 arg_type, callbackArg* arg)
{
    for (; dobj != NULL; dobj = dobj->next) {
        if (mask & 4 && dobj->aobj != NULL) {
            callbackForeachFunc(dobj->aobj, dobj, 3, func, arg_type, arg);
        }
        MObjForeachAnim(dobj->mobj, mask, func, arg_type, arg);
        PObjForeachAnim(dobj->pobj, mask, func, arg_type, arg);
    }
}

static void JObjForeachAnim(HSD_JObj* obj, int mask, void* func, u32 arg_type, callbackArg* arg)
{
    if (obj == NULL) {
        __assert("aobj.c", 0x2cb, "obj");
    }

    if (mask & 0x20 && obj->aobj != NULL) {
        callbackForeachFunc(obj->aobj, obj, 6, func, arg_type, arg);
    }
    if (obj->flags & 0x4020 ? FALSE : TRUE) {
        DObjForeachAnim(obj->u.dobj, mask, func, arg_type, arg);
    }
    RObjForeachAnim(obj->robj, mask, func, arg_type, arg);
    if (!(obj->flags & 0x1000)) {
        for (obj = obj->child; obj != NULL; obj = obj->next) {
            JObjForeachAnim(obj, mask, func, arg_type, arg);
        }
    }
}

#include "msl/stdarg.h"

void HSD_ForeachAnim(void* obj, u32 type, int mask, void* func, u32 arg_type, ...)
{
    va_list ap;
    callbackArg arg;

    if (obj == NULL) {
        return;
    }

    va_start(ap, arg_type);
    switch (arg_type) {
    case 0:
    case 4:
    case 8:
        break;
    case 1:
    case 5:
    case 9:
        arg.f = va_arg(ap, f64);
        break;
    case 2:
    case 6:
    case 10:
        arg.v = va_arg(ap, void*);
        break;
    case 3:
    case 7:
    case 11:
        arg.d = va_arg(ap, u32);
        break;
    default:
        HSD_Panic("aobj.c", 0x33a, "unexpected argument format.\n");
        break;
    }

    switch (type) {
    case 6:
        JObjForeachAnim(obj, mask, func, arg_type, &arg);
        break;
    case 3:
        DObjForeachAnim(obj, mask, func, arg_type, &arg);
        break;
    case 8:
        MObjForeachAnim(obj, mask, func, arg_type, &arg);
        break;
    case 9:
        PObjForeachAnim(obj, mask, func, arg_type, &arg);
        break;
    case 11:
        TObjForeachAnim(obj, mask, func, arg_type, &arg);
        break;
    case 7:
        LObjForeachAnim(obj, mask, func, arg_type, &arg);
        break;
    case 2:
        CObjForeachAnim(obj, mask, func, arg_type, &arg);
        break;
    case 10:
        RObjForeachAnim(obj, mask, func, arg_type, &arg);
        break;
    case 12:
        WObjForeachAnim(obj, mask, func, arg_type, &arg);
        break;
    case 5:
        FogForeachAnim(obj, mask, func, arg_type, &arg);
        break;
    default:
        HSD_Panic("aobj.c", 0x35e, "unexpected type of object.\n");
        break;
    }
    va_end(ap);
}

void HSD_AObjSetRate(HSD_AObj* aobj, f32 rate)
{
    if (aobj) {
        aobj->framerate = rate;
    }
}

void HSD_AObjSetRewindFrame(HSD_AObj* aobj, f32 frame)
{
    if (aobj) {
        aobj->rewind_frame = frame;
    }
}

void HSD_AObjSetEndFrame(HSD_AObj* aobj, f32 frame)
{
    if (aobj) {
        aobj->end_frame = frame;
    }
}

void HSD_AObjSetCurrentFrame(HSD_AObj* aobj, f32 frame)
{
    if (aobj == NULL) {
        return;
    }
    if (!(aobj->flags & 0x40000000)) {
        HSD_AObjReqAnim(aobj, frame);
    }
}

void _HSD_AObjForgetMemory(void)
{
    endcallback_list = NULL;
}

