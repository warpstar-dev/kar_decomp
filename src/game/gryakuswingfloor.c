#include "types.h"
#include "game/gryaku.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/grglobal.h"
#include "game/grwork.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "game/gryakuaudio.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "game/graudio.h"
#include "dolphin/mtxtypes.h"
#include "game/lbvector.h"
#include "sysdolphin/baselib/mtx.h"
#include "game/gryakuanimfloor.h"
#include "game/gryakubreakcoral.h"
#include "game/grcoll.h"
#include "game/vecinline.h"
#include "sysdolphin/baselib/jobj.h"

void grYakuSwingFloor_Create(void* ground, s32 data_kind)
{
    grYakuSwingFloor_Init(grYakuCreate(0x37, data_kind), ground);
}

/* the kind's state rows and its GroundYakuFuncs (grYakuFuncTable[kind] points here) */
GroundYakuStateFuncs var_grYakuSwingFloor_StateTable[] = {
    { { grYakuSwingFloorIdle_Anim, NULL, NULL, NULL } },
};

/* kind 55 */
GroundYakuFuncs var_grYakuSwingFloor_Funcs = { var_grYakuSwingFloor_StateTable, NULL, NULL, NULL, NULL };

void grYakuSwingFloor_Init(HSD_GObj* gobj, HSD_GObj* ground)
{
    HSD_JObj* ent;
    GroundYaku* obj;
    GroundYakuData* desc;
    GroundYakuAnimFloorKind55Param* in;
    f32 s;

    obj = gobj->user_data;
    desc = obj->data;
    in = desc->param.animFloorKind55;
    ent = ((GrGlobal*)ground->user_data)->partsAll.parts[in->joint_index].jobj;

    obj->lc.animFloorKind55.coll_joint = grcoll_FindJoint(&grGlobalP->coll, ent);
    obj->lc.animFloorKind55.coll_joint->param = obj->gobj;
    obj->lc.animFloorKind55.rest_rot = HSD_JObjGetRotationX(ent);
    obj->lc.animFloorKind55.push = 0.0f;
    obj->lc.animFloorKind55.speed = 0.0f;
    obj->lc.animFloorKind55.armed = 1;
    s = in->length;
    obj->lc.animFloorKind55.inertia = s * (in->mass * s) / (12.0f);
    if (obj->data->fgm_param != NULL) {
        gryakuaudio_ConfigureFgmEmitterFromJoint(gobj, in->joint_index, 0);
    }
    grYakuSwingFloorIdle_Enter(gobj);
}

void grYakuSwingFloorIdle_Enter(HSD_GObj* gobj)
{
    GroundYaku* obj = gobj->user_data;
    GroundYakuAnimFloorKind55Param* in = obj->data->param.animFloorKind55;
    Gr_StateChange(obj, 0, in->motion, in->joint_index, 0, 0.0f, 1.0f, 0.0f);
}

void grYakuSwingFloorIdle_Anim(HSD_GObj* gobj)
{
    HSD_JObj* jobj;
    GroundYaku* obj;
    GroundYakuAnimFloorKind55Param* in;
    f32 max;
    f32 cur;

    obj = gobj->user_data;
    in = obj->data->param.animFloorKind55;
    jobj = grGlobalP->partsAll.parts[in->joint_index].jobj;
    max = (0.017453292f) * in->swing_limit;
    cur = HSD_JObjGetRotationX(jobj) - obj->lc.animFloorKind55.rest_rot;

    obj->lc.animFloorKind55.speed *= in->damping;
    obj->lc.animFloorKind55.speed += -(cur * in->stiffness - obj->lc.animFloorKind55.push) / obj->lc.animFloorKind55.inertia;
    if (!lbEqZero(obj->lc.animFloorKind55.speed)) {
        if (!lbEqZero(obj->lc.animFloorKind55.push) && obj->lc.animFloorKind55.armed && obj->fgm.idDataNum > 0) {
            graudio_PlayFgmEntryId(&obj->fgm, 0);
            obj->lc.animFloorKind55.armed = 0;
        }
        cur += obj->lc.animFloorKind55.speed;
        if (cur > max) {
            cur = max;
            obj->lc.animFloorKind55.speed = 0.0f;
        } else if (cur < -max) {
            cur = -max;
            obj->lc.animFloorKind55.speed = 0.0f;
        }
        HSD_JObjSetRotationX(jobj, cur + obj->lc.animFloorKind55.rest_rot);
    } else if (lbEqZero(obj->lc.animFloorKind55.push)) {
        f32 lim = (0.017453292f) * in->rest_range;
        if (-lim < cur && cur < lim) {
            obj->lc.animFloorKind55.armed = 1;
        }
    }
    obj->lc.animFloorKind55.push = 0.0f;
    grYakuSwingFloorIdle_Enter(gobj);
}

void grYakuSwingFloor_AddPush(HSD_GObj* gobj, Vec3* pos, Vec3* dir)
{
    GroundYaku* gp;
    MtxPtr m;
    HSD_JObj* jobj;
    f64 a;
    f32 d;
    Vec3 v;
    Vec3 t;
    Vec3 w;

    gp = gobj->user_data;
    jobj = grGlobalP->partsAll.parts[gp->data->param.animFloorKind55->joint_index].jobj;
    m = HSD_JObjGetMtxPtr(jobj);
    v.x = m[0][1];
    v.y = m[1][1];
    v.z = m[2][1];
    lbvector_NormalizeWithAxisFallback(&v, &v);
    d = v.x * dir->x + v.y * dir->y + v.z * dir->z;
    if (d < (0.0f)) {
        a = __fabs(d);
        HSD_MtxGetTranslate(m, &t);
        w.x = m[0][2];
        w.y = m[1][2];
        w.z = m[2][2];
        lbvector_NormalizeWithAxisFallback(&w, &w);
        {
            Vec3 dd;
            f32 dot;
            dd.x = pos->x - t.x;
            dd.y = pos->y - t.y;
            dd.z = pos->z - t.z;
            dot = dd.x * w.x + dd.y * w.y + dd.z * w.z;
            gp->lc.animFloorKind55.push += dot * (f32)a;
        }
    }
}

