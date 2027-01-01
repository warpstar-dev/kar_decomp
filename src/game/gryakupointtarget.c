#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/grglobal.h"
#include "game/grwork.h"
#include "game/grcoll.h"
#include "game/gryaku.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "game/gryakuanim.h"
#include "game/lbairride.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "game/gryakulib.h"
#include "game/gryakubreakhpcoll.h"
#include "sysdolphin/baselib/jobj.h"

/* the kind's state rows and its GroundYakuFuncs (grYakuFuncTable[kind] points here) */
GroundYakuStateFuncs var_grYakuPointTarget_StateTable[] = {
    { { NULL, NULL, NULL, NULL } },
    { { NULL, NULL, NULL, NULL } },
    { { NULL, NULL, NULL, NULL } },
};

/* kind 63 */
GroundYakuFuncs var_grYakuPointTarget_Funcs = { var_grYakuPointTarget_StateTable, NULL, NULL, grYakuPointTarget_OnAdhere, grYakuPointTarget_GetPointCb };

struct HSD_GObj* grYakuPointTarget_Create(struct HSD_GObj* ground, s32 data_kind, s32 joint, s32 point)
{
    HSD_GObj* gobj = gryaku_CreateYakuAtPart(0x3F, data_kind, joint);
    grYakuPointTarget_Init(gobj, ground, joint, point);
    return gobj;
}

void grYakuPointTarget_Init(HSD_GObj* gobj, HSD_GObj* ground, s32 joint, s32 point)
{
    GrGlobal* gp = ground->user_data;
    GroundYaku* gyp = gobj->user_data;
    grYakuSetForceVisible(gyp);
    gyp->lc.pointPanel.coll_joint = grcoll_FindJoint(&grGlobalP->coll, gp->partsAll.parts[joint].jobj);
    gyp->lc.pointPanel.coll_joint->type = 6;
    gyp->lc.pointPanel.coll_joint->param = gyp->gobj;
    gyp->lc.pointPanel.point = point;
    grYakuPointTargetIdle_Enter(gobj);
}

void grYakuPointTargetIdle_Enter(HSD_GObj* gobj)
{
    GroundYaku* data = gobj->user_data;
    GroundYakuKind63Param* desc = data->data->param.kind63;
    Gr_StateChange(data, 0, 0, -1, 0, 0.0f, 1.0f, 0.0f);
    gryakuanim_SetPartAnimRate(data, desc->joint_index, desc->anim_rate);
}

/* state change that keeps the animation frame of the trunk joint */
static inline void whispySetState(HSD_GObj* gobj, s32 state, s32 anim, s32 idx, s32 flags)
{
    GroundYakuKind63Param* param;
    GroundYaku* gyp;
    f32 frame;

    gyp = gobj->user_data;
    frame = gryakuanim_GetPartCurrFrame(gyp, gyp->data->param.kind63->joint_index);
    Gr_StateChange(gyp, state, anim, idx, flags, 0.0f, 1.0f, 0.0f);
    param = gyp->data->param.kind63;
    gryaku_PlayAnimEntry(gyp->gobj, 2, param->joint_index, 0, 1, 0.0f, frame);
    gryakuanim_StepJobjSlotAnim(gyp->gobj, param->joint_index);
}
/* ... and back in range: clears the report word */
static inline void whispySetStateIn(HSD_GObj* gobj, s32 state, s32 anim, s32 idx, s32 flags)
{
    GroundYakuKind63Param* param;
    GroundYaku* gyp;
    f32 frame;

    gyp = gobj->user_data;
    frame = gryakuanim_GetPartCurrFrame(gyp, gyp->data->param.kind63->joint_index);
    Gr_StateChange(gyp, state, anim, idx, flags, 0.0f, 1.0f, 0.0f);
    param = gyp->data->param.kind63;
    gryaku_PlayAnimEntry(gyp->gobj, 2, param->joint_index, 0, 1, 0.0f, frame);
    gryakuanim_StepJobjSlotAnim(gyp->gobj, param->joint_index);
    gyp->lc.pointPanel.point = 0;
}
static inline BOOL whispyOutside(GroundYaku* gyp, Vec3* pos)
{
    f32 (*mtx)[4] = HSD_JObjGetMtxPtr(gyp->partsAll.parts[gyp->data->param.kind63->height_part].jobj);
    Vec3 wp;
    JObj_GetWorldPosition(gyp->lc.pointPanel.coll_joint->jobj, NULL, &wp);
    return __fabs(pos->y - wp.y) > mtx[1][1];
}
void grYakuPointTarget_OnAdhere(HSD_GObj* gobj, s32 face, s32 arg)
{
    GroundYaku* gyp = gobj->user_data;

    switch (gyp->state) {
    case 0:
        if (whispyOutside(gyp, (Vec3*)arg)) {
            whispySetState(gobj, 1, -1, -1, 4);
        } else {
            whispySetStateIn(gobj, 2, 1, -1, 0);
        }
        break;
    case 1:
        if (!whispyOutside(gyp, (Vec3*)arg)) {
            whispySetStateIn(gobj, 2, 1, -1, 0);
        }
        break;
    }
}

s32 grYakuPointTarget_GetPointCb(HSD_GObj* gobj, s32 arg1, Vec3* pos)
{
    GroundYaku* gyp = gobj->user_data;
    f32 (*mtx)[4] = HSD_JObjGetMtxPtr(gyp->partsAll.parts[gyp->data->param.kind63->height_part].jobj);
    Vec3 wp;
    JObj_GetWorldPosition(gyp->lc.pointPanel.coll_joint->jobj, NULL, &wp);
    if (__fabs(pos->y - wp.y) > mtx[1][1]) {
        return 0;
    }
    return gyp->lc.pointPanel.point;
}

s32 grYakuPointTarget_GetPoint(HSD_GObj* gobj)
{
    return ((GroundYaku*)gobj->user_data)->lc.pointPanel.point;
}

void grYakuPointTarget_GetPos(HSD_GObj* gobj, Vec3* pos)
{
    JObj_GetWorldPosition(((GroundYaku*)gobj->user_data)->lc.common.zone->jobj, NULL, pos);
}
