#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/gryaku.h"
#include "game/gryakulasergate.h"
#include "game/grglobal.h"
#include "game/grwork.h"
#include "game/grcoll.h"
#include "game/gryakuaudio.h"
#include "sysdolphin/baselib/random.h"
#include "game/graudio.h"
#include "game/lbairride.h"
#include "game/gryakulib.h"

/* the kind's state rows and its GroundYakuFuncs (grYakuFuncTable[kind] points here) */
GroundYakuStateFuncs var_grYakuTimedGate_StateTable[] = {
    { { grYakuTimedGateWait_Anim, NULL, NULL, NULL } },
    { { grYakuTimedGateOpen_Anim, NULL, NULL, NULL } },
};

/* kind 56 */
GroundYakuFuncs var_grYakuTimedGate_Funcs = { var_grYakuTimedGate_StateTable, grYakuTimedGate_CollFunc, NULL, NULL, NULL };

void grYakuTimedGate_Create(HSD_GObj* ground, s32 data_kind)
{
    grYakuTimedGate_Init(grYakuCreate(0x38, data_kind), ground);
}

void grYakuTimedGate_Init(HSD_GObj* gobj, HSD_GObj* ground)
{
    GroundYaku* data = gobj->user_data;
    GroundYakuLaserGateKind56Param* desc = data->data->param.laserGateKind56;
    data->lc.laserGateKind56.coll_joint = grcoll_FindJoint(&grGlobalP->coll,
                             ((GrGlobal*)ground->user_data)->partsAll.parts[desc->coll_part].jobj);
    data->lc.laserGateKind56.coll_joint->param = data->gobj;
    if (data->data->fgm_param != NULL) {
        gryakuaudio_ConfigureFgmEmitterFromJoint(gobj, desc->joint_index, 0);
    }
    data->lc.laserGateKind56.var_open_delay = 0;
    grYakuTimedGateWait_Enter(gobj);
}

void grYakuTimedGateWait_Enter(HSD_GObj* gobj)
{
    GroundYaku* data = gobj->user_data;
    GroundYakuLaserGateKind56Param* desc = data->data->param.laserGateKind56;
    s32 range;
    grcoll_SetJointForcedReflect(data->lc.laserGateKind56.coll_joint, 0);
    data->lc.laserGateKind56.var_open_delay = desc->var_open_delay;
    range = desc->var_open_delay_max - desc->var_open_delay;
    if (range > 0) {
        data->lc.laserGateKind56.var_open_delay += HSD_Randi(range);
    }
    Gr_StateChange(data, 0, -1, desc->joint_index, 0, 0.0f, 0.0f, 0.0f);
}

static inline GrFgmAll* getFgmAll(GrGlobal* gp)
{
    return &gp->fgmAll;
}

static inline void enterOpen(HSD_GObj* gobj)
{
    GrGlobal* g = grGlobalP;
    GroundYaku* d = gobj->user_data;
    GroundYakuLaserGateKind56Param* desc = d->data->param.laserGateKind56;
    grcoll_SetJointForcedReflect(d->lc.laserGateKind56.coll_joint, 1);
    if (desc->var_open_fgm != -1) {
        graudio_PlayFgmEntryId(&getFgmAll(g)->mapFgm[desc->var_open_fgm], 0);
    }
    Gr_StateChange(d, 1, desc->var_open_motion, desc->joint_index, 0, 0.0f, 1.0f, 0.0f);
}

void grYakuTimedGateWait_Anim(HSD_GObj* gobj)
{
    GroundYaku* data = gobj->user_data;
    data->lc.laserGateKind56.var_open_delay--;
    if (data->lc.laserGateKind56.var_open_delay <= 0) {
        enterOpen(gobj);
    }
}

void grYakuTimedGateOpen_Anim(HSD_GObj* gobj)
{
    GroundYaku* data = gobj->user_data;
    if (JObj_IsAnimPlaying(grGlobalP->partsAll.parts[data->data->param.laserGateKind56->joint_index].jobj) == 0) {
        grYakuTimedGateWait_Enter(gobj);
    }
}

s32 grYakuTimedGate_CollFunc(HSD_GObj* gobj, struct MpColl* mcp, struct GrColl* coll, s32 face, Vec3* pos)
{
    GroundYaku* data = gobj->user_data;
    if (mpIsTouchingJoint(mcp, coll, data->lc.laserGateKind56.coll_joint) != 0) {
        return 0;
    }
    if (data->data->fgm_param != NULL && grYakuGetState(gobj) == 1) {
        GrFgmParam* s = data->data->fgm_param;
        graudio_ConfigureEmitterMode(s->mode, data->fgm.emitter, s->scale, pos);
        graudio_PlayFgmEntryId(&data->fgm, 0);
    }
    return 0;
}
