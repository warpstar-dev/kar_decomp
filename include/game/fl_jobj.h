#ifndef _GAME_FL_JOBJ_H_
#define _GAME_FL_JOBJ_H_

/*
 * FL helpers of the a2d layer (0x802889D0-0x802897A0, next to FL_Tree<Widget>): the a2d copies of the
 * JObj_SetAllAOBJ*ByFlags family (lbanim, 0x800550BC). Each walks every AObj under `obj` whose kind is
 * in `mask` (HSD_ForeachAnim(obj, 6, mask, ...)); 0x20000000 is the AObj loop flag.
 *
 *   FL_JObj_SetAllAObjRateByFlags       HSD_AObjSetRate(rate)
 *   FL_JObj_SetAllAObjFrameByFlags      HSD_AObjSetCurrentFrame(frame)
 *   FL_JObj_ReqAllAObjByFlags           HSD_AObjReqAnim(frame)
 *   FL_JObj_SetAllAObjLoopRangeByFlags  loop flag on, then rewind / end frames
 *   FL_JObj_SetAllAObjOnceRangeByFlags  loop flag off, then rewind / end frames
 *   FL_Lerp<T>                          a + (b - a) * t, spelled b * t + a * (1 - t)
 *
 * FL_JObj (vtable 804F4E38, see a2d_kirby.h): vt, jobj 0x04, desc 0x08 (joint root + anim tables).
 *   FL_JObj::FL_JObj(desc)                HSD_JObjLoadJoint(desc->joint) (__ct__7FL_JObjFPv: C++ units construct
 *                                         through the a2d_kirby.h class, the C definer and C users by that name)
 *   FL_JObj_AddAnimByIndex(self, i, req)  the i-th joint / material / shape anims of the desc tables,
 *                                         then HSD_JObjReqAnimAll when req
 *   FL_JObj_AddAnimByName(self, name, req)  the same, the anim set found by name (FL_GlobMatch)
 *   FL_GlobMatch(pattern, name)           wildcard match ("*GOAL0*"); nonzero on a match
 *   FL_JObj_FindJoint(self, name)         the joint whose desc name matches `name` (FL_GlobMatch), or the
 *                                         root jobj when name is NULL
 */

#include "types.h"
#include "game/lblight.h"

struct HSD_JObj;

#ifdef __cplusplus
/* FL_LObj (vtable __vt__7FL_LObj 804E08A4, RTTI; 0xC; dtor __dt__7FL_LObjFv): the a2d wrapper of an
 * HSD_LObj, loaded from a LightList (the Course ctor builds one per light of its scene archives). */
extern "C" {
#include "sysdolphin/baselib/object.h"
#include "sysdolphin/baselib/lobj.h"
struct HSD_LObj* HSD_LObjLoadDesc(struct HSD_LightDesc* ldesc);
}
static inline BOOL FL_ObjRefDec(HSD_Obj* o)
{
    u8 ret;
    if ((ret = (o->ref_count == HSD_OBJ_NOREF))) {
        return ret;
    }
    return o->ref_count-- == 0;
}
static inline void FL_ObjUnref(HSD_Obj* o)
{
    if (o != NULL) {
        if (FL_ObjRefDec(o)) {
            if (o != NULL) {
                o->parent.class_info->release((HSD_Class*) o);
                o->parent.class_info->destroy((HSD_Class*) o);
            }
        }
    }
}
class FL_LObj {
public:
    FL_LObj(LightList* d) { desc = d; lobj = HSD_LObjLoadDesc(desc->desc); }
    virtual ~FL_LObj()
    {
        HSD_LObjDeleteCurrentAll(0);
        if (lobj != NULL) {
            FL_ObjUnref(&lobj->parent);
        }
    }
    struct HSD_LObj* lobj;  /* 0x4 HSD_LObjLoadDesc(desc->desc) */
    LightList* desc;        /* 0x8 */
};
#endif

struct FL_JObj; /* the model: game/a2d_kirby.h */

#ifdef __cplusplus
extern "C" {
#endif
void FL_JObj_ReqAllAObjByFlags(void* jobj, u32 mask, f32 frame);
void FL_JObj_SetAllAObjOnceRangeByFlags(void* obj, u32 mask, f32 rewind, f32 end);
void FL_JObj_SetAllAObjLoopRangeByFlags(void* jobj, u32 mask, f32 rewind, f32 end);
void FL_JObj_SetAllAObjFrameByFlags(void* jobj, u32 mask, f32 frame);
void FL_JObj_SetAllAObjRateByFlags(void* jobj, u32 mask, f32 rate);
/* a name pattern looked up under one joint of the model */
char* FL_JObj_FindDObjNameUnder(struct FL_JObj* self, struct HSD_JObj* joint, char* name);
struct HSD_JObj* FL_JObj_FindJointUnder(struct FL_JObj* self, struct HSD_JObj* joint, char* name);
void* __ct__7FL_JObjFPv(void* self, void* desc);
/* the model argument. Two ctors (BGA000, BG1000's Kuzyuka) keep the model and another pointer in one variable, so their
 * files ask for void* */
#ifndef FL_JOBJ_SELF
#define FL_JOBJ_SELF struct FL_JObj
#endif
void FL_JObj_AddAnimByIndex(FL_JOBJ_SELF* self, s32 index, u8 req);
void FL_JObj_AddAnimByName(FL_JOBJ_SELF* self, const char* name, u8 req);
#ifdef __cplusplus
bool FL_GlobMatch(const char* pat, const char* str);
/* FALSE while an anim object of the tree still plays */
bool FL_JObj_IsAllAObjFinished(void* jobj);
#else
u8 FL_GlobMatch(const char* pat, const char* str);
#endif
struct HSD_JObj* FL_JObj_FindJoint(const FL_JOBJ_SELF* self, const char* name);
/* the FL_JObj_FindJoint walk: the joint desc tree `n` and its loaded HSD_JObj tree `j` in step */
struct HSD_Joint;
struct HSD_JObj* FL_JObj_FindByName(struct HSD_Joint* n, struct HSD_JObj* j, const char* name);

struct HSD_JObj;
struct HSD_JObj* FL_LoadJointIndirect(struct HSD_Joint* desc);

#ifdef __cplusplus
}
#endif

#ifdef __cplusplus
extern "C" {
#endif
void FL_DrawPerfMeter(void* self);
void FL_ReadVertexShort(f32* out, s32 n, s16* base, s32 idx, s32 shift);
void FL_ReadVertexUShort(f32* out, s32 n, u16* base, s32 idx, s32 shift);
void FL_ReadVertexUByte(f32* out, s32 n, u8* base, s32 idx, s32 shift);
void FL_ReadVertexByte(f32* out, s32 n, s8* base, s32 idx, s32 shift);
#ifdef __cplusplus
}
#endif

#endif

#if defined(__cplusplus) && !defined(_FL_LERP_)   /* a file whose C part comes first gets the template from its C++ part */
#define _FL_LERP_
extern "C++" {
/* a + (b - a) * t; its f32 instance stands in game/a2d_race2d.cpp */
template <class T>
T FL_Lerp(const T& a, const T& b, f32 t)
{
    return b * t + a * (1.0f - t);
}
}
#endif

