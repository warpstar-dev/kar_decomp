#include "types.h"
#include "game/gryaku.h"
#include "game/gryakuinvisibleball.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/grglobal.h"
#include "game/grwork.h"
#include "game/grcoll.h"
#include "game/gryakuaudio.h"
#include "game/grrangespline.h"
#include "sysdolphin/baselib/jobj.h"
#include "dolphin/mtxtypes.h"
#include "game/graudio.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "game/efrequest.h"
#include "game/mpcoll.h"
#include "game/grcommon.h"
#include <sysdolphin/baselib/jobj.h>
#include "game/grnullpos.h"

void grYakuBreakDoor_Create(struct HSD_GObj* ground, s32 data_kind) {
    grYakuBreakDoor_Init(grYakuCreate(0x15, data_kind), ground);
}

void grYakuBreakDoor_Init(HSD_GObj* gobj, HSD_GObj* ground) {
    GrGlobal* o;
    GroundYaku* u;
    GroundYakuKind21Param* d;
    u = gobj->user_data;
    o = ground->user_data;
    d = u->data->param.kind21;
    u->lc.kind21.coll_joint = grcoll_FindJoint(&grGlobalP->coll, o->partsAll.parts[d->joint_index].jobj);
    u->lc.kind21.coll_joint->param = u->gobj;
    u->lc.kind21.gauge = d->start_value;
    u->lc.kind21.damage_stage = 0;
    u->lc.kind21.hit_fgm_cooldown = 0;
    if (d->range_spl != -1) {
        grrangespline_SetSplineEnabled(o, d->range_spl, 0);
    }
    if (u->data->fgm_param != NULL) {
        gryakuaudio_ConfigureFgmEmitterFromJoint(gobj, d->joint_index, 0);
    }
    grYakuBreakDoorIdle_Enter(gobj);
}

/* the kind's state rows and its GroundYakuFuncs (grYakuFuncTable[kind] points here) */
GroundYakuStateFuncs var_grYakuBreakDoor_StateTable[] = {
    { { grYakuBreakDoorIdle_Anim, NULL, NULL, NULL } },
    { { fn_grYakuBreakDoorBroken_Anim, NULL, NULL, NULL } },
};

/* kind 21 */
GroundYakuFuncs var_grYakuBreakDoor_Funcs = { var_grYakuBreakDoor_StateTable, grYakuBreakDoor_CollFunc, NULL, NULL, NULL };

void grYakuBreakDoorIdle_Enter(HSD_GObj* gobj) {
    GroundYaku* u = gobj->user_data;
    Gr_StateChange(u, 0, u->data->param.kind21->motion, u->data->param.kind21->joint_index, 0, u->lc.kind21.damage_stage, 0.0f, 0.0f);
}

void grYakuBreakDoorIdle_Anim(HSD_GObj* gobj) {
    GroundYaku* u = gobj->user_data;
    if (u->lc.kind21.hit_fgm_cooldown > 0) {
        u->lc.kind21.hit_fgm_cooldown--;
    }
}

void fn_grYakuBreakDoorBroken_Anim(HSD_GObj* gobj) {
    GroundYaku* u = gobj->user_data;
    if (u->lc.kind21.hit_fgm_cooldown > 0) {
        u->lc.kind21.hit_fgm_cooldown--;
    }
}

/* The block's break: collision off, the last damage motion. A plain static shared with brk
 * (grYakuBreakDoor_CollFunc's break); compiled here, so its 1.0f is pooled ahead of grYakuBreakDoor_CollFunc's
 * 0.017453292f. */
static void onBreak(GroundYaku* u, GroundYakuKind21Param* d)
{
    grcoll_SetJointColl(u->lc.kind21.coll_joint, 0);
    Gr_StateChange(u, 1, d->motion, d->joint_index, 0, (f32)d->damage_stage_num - 1.0f, 0.0f, 0.0f);
}

static inline void brk(HSD_GObj* gobj, MpColl* o, Vec3* vel)
{
    GrGlobal* g;
    GroundYaku* u;
    GroundYakuKind21Param* d;
    u = gobj->user_data;
    g = grGlobalP;
    d = u->data->param.kind21;
    onBreak(u, d);
    if (d->hide_on_break != 0) {
        HSD_JObjSetFlagsAll(g->partsAll.parts[d->joint_index].jobj, 0x10);
    }
    if (d->range_spl != -1) {
        grrangespline_SetSplineEnabled(g, d->range_spl, 1);
    }
    fn_grYakuBreakDoor_SpawnBreakEffect(gobj, vel);
    o->break_speed_loss = d->break_speed_loss * (1.0f - -u->lc.kind21.gauge / d->var_break_speed_loss_range);
    if (o->break_speed_loss < 0.0f) {
        o->break_speed_loss = 0.0f;
    }
    if (u->fgm.idDataNum > 0) {
        graudio_PlayFgmEntryId(&u->fgm, 1);
    }
    o->var_broke_yaku = 1;
}

s32 grYakuBreakDoor_CollFunc(HSD_GObj* gobj, MpColl* o, GrColl* p, s32 i, Vec3* pos)
{
    GroundYaku* u;
    GroundYakuKind21Param* d;
    f32 scale;
    Vec3* vel;
    f32 r;
    f32 loss;
    u = gobj->user_data;
    d = u->data->param.kind21;
    scale = o->weight;
    vel = &o->vel;
    if (mpIsTouchingJoint(o, p, u->lc.kind21.coll_joint)) {
        return 0;
    }
    r = grGetImpactSpeed(0.017453292f * grDataCommon->impactAngle, vel, p, i, pos);
    loss = scale * (r * r);
    u->lc.kind21.gauge -= loss;
    if (u->lc.kind21.gauge <= 0.0f) {
        brk(gobj, o, vel);
        return 1;
    }
    if (u->lc.kind21.damage_stage < d->damage_stage_num - 1) {
        f32 t = u->lc.kind21.gauge / d->start_value;
        if (t <= d->motion_thresholds[u->lc.kind21.damage_stage + 1]) {
            u->lc.kind21.damage_stage++;
            while (t <= d->motion_thresholds[u->lc.kind21.damage_stage + 1]) {
                u->lc.kind21.damage_stage++;
            }
            grYakuBreakDoorIdle_Enter(gobj);
        }
        if (u->lc.kind21.hit_fgm_cooldown == 0) {
            if (u->fgm.idDataNum > 0) {
                graudio_PlayFgmEntryId(&u->fgm, 0);
            }
            u->lc.kind21.hit_fgm_cooldown = d->hit_fgm_cooldown;
        }
    }
    return 0;
}

void fn_grYakuBreakDoor_SpawnBreakEffect(HSD_GObj* gobj, void* arg)
{
    Quaternion rot;
    Vec3 trans;
    Vec3 a;
    Vec3 b;
    HSD_JObj* jobj;
    GroundYaku* u;
    u = gobj->user_data;
    jobj = grGlobalP->partsAll.parts[u->data->param.invisibleBall->joint_index].jobj;
    HSD_JObjGetTranslation(jobj, &trans);
    HSD_JObjGetRotation(jobj, &rot);
    grCalcAxesFromRotation(&rot, &a, &b);
    efRequest(gobj, EfKind_CheckBreakdoor, u->ef_group, 0x6E, &trans, &b, &a, arg);
}
