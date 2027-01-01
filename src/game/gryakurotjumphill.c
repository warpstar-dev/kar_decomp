#include "types.h"
#include "game/gryaku.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/debug.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "game/grglobal.h"
#include "game/grwork.h"
#include "game/grcoll.h"
#include "game/gryakuaudio.h"
#include "game/graudio.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/memory.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/gryakurecoveryzone.h"
#include "game/ground.h"
#include "msl/math_inline.h"
#include "sysdolphin/baselib/jobj.h"
#include "game/gryakuinvisibleball.h"

/* the kind's state rows and its GroundYakuFuncs (grYakuFuncTable[kind] points here) */
GroundYakuStateFuncs grYakuRotJumpHill_StateTable[] = {
    { { grYakuRotJumpHillIdle_Anim, NULL, NULL, NULL } },
    { { grYakuRotJumpHillReady_Anim, NULL, NULL, NULL } },
    { { grYakuRotJumpHillRaise_Anim, NULL, NULL, NULL } },
    { { grYakuRotJumpHillUp_Anim, NULL, NULL, NULL } },
    { { grYakuRotJumpHillLower_Anim, NULL, NULL, NULL } },
};

/* kind 41 */
GroundYakuFuncs grYakuRotJumpHill_Funcs = { grYakuRotJumpHill_StateTable, NULL, NULL, NULL, NULL };

GroundYakuStateFuncs grYakuRotJumpHillCtrl_StateTable[] = {
    { { grYakuRotJumpHillCtrlIdle_Anim, NULL, NULL, NULL } },
};

/* kind 42 */
GroundYakuFuncs grYakuRotJumpHillCtrl_Funcs = { grYakuRotJumpHillCtrl_StateTable, NULL, gryakurotjumphill_FreeTargets, NULL, NULL };

void grYakuRotJumpHill_Create(struct HSD_GObj* ground, s32 data_kind, s32 flag) {
    grYakuRotJumpHill_Init(grYakuCreate(0x29, data_kind), ground, flag);
}

void grYakuRotJumpHill_Init(HSD_GObj* gobj, HSD_GObj* ground, s32 flag) {
    GroundYaku* u = gobj->user_data;
    GrGlobal* o = ground->user_data;
    GroundYakuRotJumpHillKind41Param* d = u->data->param.rotJumpHillKind41;
    HSD_JObj* jobj = o->partsAll.parts[d->joint_index].jobj;
    HSD_JObjSetRotationX(jobj, HSD_JObjGetRotationX(jobj) + 0.017453292f * d->motion_param->down_angle);
    u->lc.rotJumpHillKind41.coll_joint = grcoll_FindJoint(&grGlobalP->coll, jobj);
    u->lc.rotJumpHillKind41.target_rot = 0.0f;
    u->lc.rotJumpHillKind41.timer = 0;
    u->lc.rotJumpHillKind41.var_auto_cycle = flag;
    u->lc.rotJumpHillKind41.var_raise_request = 0;
    if (u->data->fgm_param != NULL) {
        gryakuaudio_ConfigureFgmEmitterFromJoint(gobj, d->joint_index, 0);
    }
    grYakuRotJumpHillIdle_Enter(gobj);
}

void grYakuRotJumpHillIdle_Enter(HSD_GObj* gobj) {
    GroundYaku* u = gobj->user_data;
    GroundYakuRotJumpHillKind41Param* d = u->data->param.rotJumpHillKind41;
    u->lc.rotJumpHillKind41.timer = d->motion_param->wait_timer;
    grcoll_SetJointColl(u->lc.rotJumpHillKind41.coll_joint, 0);
    Gr_StateChange(u, 0, d->motion, d->motion_joint_index, 0, 0.0f, 0.0f, 0.0f);
}

static inline void reset(HSD_GObj* gobj) {
    GroundYaku* u = gobj->user_data;
    GroundYakuRotJumpHillKind41Param* d = u->data->param.rotJumpHillKind41;
    u->lc.rotJumpHillKind41.timer = d->motion_param->ready_timer;
    u->lc.rotJumpHillKind41.var_raise_request = 0;
    if (u->fgm.idDataNum > 0) {
        graudio_PlayFgmEntryId(&u->fgm, 0);
    }
    Gr_StateChange(u, 1, d->motion, d->motion_joint_index, 0, 0.0f, 1.0f, 0.0f);
}

void grYakuRotJumpHillIdle_Anim(HSD_GObj* gobj) {
    GroundYaku* u = gobj->user_data;
    if (u->lc.rotJumpHillKind41.timer > 0) {
        u->lc.rotJumpHillKind41.timer--;
    }
    if ((u->lc.rotJumpHillKind41.var_auto_cycle && u->lc.rotJumpHillKind41.timer <= 0) || u->lc.rotJumpHillKind41.var_raise_request) {
        reset(gobj);
    }
}

static inline void start(HSD_GObj* gobj) {
    HSD_JObj* jobj;
    GroundYaku* u;
    GroundYakuRotJumpHillKind41Param* d;
    f32 speed;
    u = gobj->user_data;
    d = u->data->param.rotJumpHillKind41;
    jobj = grGlobalP->partsAll.parts[d->joint_index].jobj;
    speed = 0.01745329238474369 * fabs(d->motion_param->up_speed);
    u->lc.rotJumpHillKind41.target_rot = 0.017453292f * d->motion_param->up_angle;
    u->lc.rotJumpHillKind41.rot_step = (u->lc.rotJumpHillKind41.target_rot - HSD_JObjGetRotationX(jobj) >= 0.0f) ? speed : -speed;
    u->lc.rotJumpHillKind41.timer = 0;
    grcoll_SetJointColl(u->lc.rotJumpHillKind41.coll_joint, 1);
    Gr_StateChange(u, 2, d->motion, d->motion_joint_index, 4, 0.0f, 1.0f, 0.0f);
}

void grYakuRotJumpHillReady_Anim(HSD_GObj* gobj) {
    GroundYaku* u = gobj->user_data;
    if (u->lc.rotJumpHillKind41.timer > 0) {
        u->lc.rotJumpHillKind41.timer--;
        if (u->lc.rotJumpHillKind41.timer <= 0) {
            start(gobj);
        }
    }
}

static inline HSD_JObj* getJObj(s32 i)
{
    return grGlobalP->partsAll.parts[i].jobj;
}

static inline void arrive(HSD_GObj* gobj)
{
    GroundYaku* u = gobj->user_data;
    GroundYakuRotJumpHillKind41Param* d = u->data->param.rotJumpHillKind41;
    u->lc.rotJumpHillKind41.timer = d->motion_param->up_timer;
    Gr_StateChange(u, 3, d->motion, d->motion_joint_index, 4, 0.0f, 1.0f, 0.0f);
}

void grYakuRotJumpHillRaise_Anim(HSD_GObj* gobj)
{
    GroundYaku* u = gobj->user_data;
    GroundYakuRotJumpHillKind41Param* d = u->data->param.rotJumpHillKind41;
    HSD_JObj* jobj = getJObj(d->joint_index);
    f32 new_var;
    f32 y;
    f32 cur;

    cur = HSD_JObjGetRotationX(jobj);
    y = u->lc.rotJumpHillKind41.target_rot;
    new_var = y;
    new_var = new_var - cur;
    if (__fabsf(new_var) <= __fabsf(0.017453292f * d->motion_param->up_speed)) {
        HSD_JObjSetRotationX(jobj, y);
        arrive(gobj);
    } else {
        y = u->lc.rotJumpHillKind41.rot_step;
        HSD_JObjAddRotationX(jobj, y);
    }
}

#define start start_1
static inline void start(HSD_GObj* gobj) {
    HSD_JObj* jobj;
    GroundYaku* u;
    GroundYakuRotJumpHillKind41Param* d;
    f32 speed;
    u = gobj->user_data;
    d = u->data->param.rotJumpHillKind41;
    jobj = grGlobalP->partsAll.parts[d->joint_index].jobj;
    speed = 0.01745329238474369 * fabs(d->motion_param->down_speed);
    u->lc.rotJumpHillKind41.target_rot = 0.017453292f * d->motion_param->down_angle;
    u->lc.rotJumpHillKind41.rot_step = (u->lc.rotJumpHillKind41.target_rot - HSD_JObjGetRotationX(jobj) >= 0.0f) ? speed : -speed;
    u->lc.rotJumpHillKind41.timer = 0;
    if (d->return_motion != -1) {
        Gr_StateChange(u, 4, d->return_motion, d->motion_joint_index, 0, 0.0f, 1.0f, 0.0f);
    } else {
        Gr_StateChange(u, 4, d->motion, d->motion_joint_index, 4, 0.0f, 1.0f, 0.0f);
    }
}

void grYakuRotJumpHillUp_Anim(HSD_GObj* gobj) {
    GroundYaku* u = gobj->user_data;
    if (u->lc.rotJumpHillKind41.timer > 0) {
        u->lc.rotJumpHillKind41.timer--;
        if (u->lc.rotJumpHillKind41.timer <= 0) {
            start(gobj);
        }
    }
}

#define K_SCALE 0.017453292f

#define K_ZERO 0.0f

static inline HSD_JObj* getJ(s32 i)
{
    return grGlobalP->partsAll.parts[i].jobj;
}

static inline void finish(HSD_GObj* gobj)
{
    GroundYaku* d = gobj->user_data;
    GroundYakuRotJumpHillKind41Param* p = d->data->param.rotJumpHillKind41;

    d->lc.rotJumpHillKind41.timer = p->motion_param->wait_timer;
    grcoll_SetJointColl(d->lc.rotJumpHillKind41.coll_joint, 0);
    Gr_StateChange(d, 0, p->motion, p->motion_joint_index, 0, K_ZERO, K_ZERO, K_ZERO);
}

void grYakuRotJumpHillLower_Anim(HSD_GObj* gobj)
{
    GroundYaku* d;
    GroundYakuRotJumpHillKind41Param* p;
    HSD_JObj* jobj;
    f32 target;
    f32 diff;

    d = gobj->user_data;
    p = d->data->param.rotJumpHillKind41;
    jobj = getJ(p->joint_index);
    diff = (target = d->lc.rotJumpHillKind41.target_rot) - HSD_JObjGetRotationX(jobj);
    if (__fabs(diff) <= __fabs(K_SCALE * p->motion_param->down_speed)) {
        HSD_JObjSetRotationX(jobj, target);
        finish(gobj);
    } else {
        HSD_JObjAddRotationX(jobj, d->lc.rotJumpHillKind41.rot_step);
    }
}

void grYakuRotJumpHillCtrl_Create(struct HSD_GObj* ground, s32 data_kind) {
    grYakuRotJumpHillCtrl_Init(grYakuCreate(0x2A, data_kind), ground);
}

/* gryakurotjumphill.c kind 42 init */

void grYakuRotJumpHillCtrl_Init(HSD_GObj* gobj, HSD_GObj* ground) {
    GroundYaku* u = gobj->user_data;
    GroundYakuRotJumpHillKind42Param* d = u->data->param.rotJumpHillKind42;
    s32 i;
    u->lc.rotJumpHillKind42.targets = HSD_Alloc(d->targetNum * 4);
    for (i = 0; i < d->targetNum; i++) {
        u->lc.rotJumpHillKind42.targets[i] = grGetYakuGObj(d->target[i]);
    }
    u->lc.rotJumpHillKind42.timer = 0;
    u->lc.rotJumpHillKind42.next_trigger = 0;
    u->lc.rotJumpHillKind42.var_running = 0;
    fn_grYakuRotJumpHillCtrlIdle_Enter(gobj);
}

/* gryakurotjumphill.c kind 42: frees the target list */
void gryakurotjumphill_FreeTargets(HSD_GObj* gobj) {
    HSD_Free(((GroundYaku*) gobj->user_data)->lc.rotJumpHillKind42.targets);
}

void fn_grYakuRotJumpHillCtrlIdle_Enter(HSD_GObj* gobj) {
    GroundYaku* u = gobj->user_data;
    u->lc.rotJumpHillKind42.timer = u->data->param.rotJumpHillKind42->first_delay;
    Gr_StateChange(u, 0, -1, -1, 0, 0.0f, 0.0f, 0.0f);
}

static inline void step(GroundYaku* u, GroundYakuRotJumpHillKind42Param* param)
{
    s32 refId = param->trigger_seq[u->lc.rotJumpHillKind42.next_trigger].refId;
    BOOL ok = FALSE;
    if (refId >= 0 && refId < param->targetNum) {
        ok = TRUE;
    }
    if (!ok) {
        __assert("gryakurotjumphill.c", 0x1B5, "0 <= refId && refId < param->targetNum");
    }
    ((GroundYaku*)u->lc.rotJumpHillKind42.targets[refId]->user_data)->lc.rotJumpHillKind41.var_raise_request = 1;
    u->lc.rotJumpHillKind42.timer = param->trigger_seq[u->lc.rotJumpHillKind42.next_trigger].time;
    u->lc.rotJumpHillKind42.next_trigger++;
    if (u->lc.rotJumpHillKind42.next_trigger >= param->trigger_seq_num) {
        u->lc.rotJumpHillKind42.next_trigger = 0;
    }
}

void grYakuRotJumpHillCtrlIdle_Anim(HSD_GObj* gobj) {
    GroundYaku* u = gobj->user_data;
    GroundYakuRotJumpHillKind42Param* d = u->data->param.rotJumpHillKind42;
    u->lc.rotJumpHillKind42.timer--;
    if (u->lc.rotJumpHillKind42.var_running) {
        while (u->lc.rotJumpHillKind42.timer <= 0) {
            step(u, d);
        }
    } else if (u->lc.rotJumpHillKind42.timer <= 0) {
        u->lc.rotJumpHillKind42.var_running = 1;
        do {
            step(u, d);
        } while (u->lc.rotJumpHillKind42.timer <= 0);
    }
}
