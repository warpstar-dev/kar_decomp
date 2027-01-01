#include "types.h"
#include "game/gryaku.h"
#include "game/gryakueffect.h"
#include "game/gryakubreakhouse.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/grglobal.h"
#include "game/grwork.h"
#include "game/grcoll.h"
#include "game/gryakuaudio.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/debug.h"
#include "game/graudio.h"
#include "sysdolphin/baselib/jobj.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "game/mpcoll.h"
#include "game/gryakubreakcommon.h"
#include "game/gryakulasergate.h"

/* the kind's state rows and its GroundYakuFuncs (grYakuFuncTable[kind] points here) */
GroundYakuStateFuncs grYakuBreakHouse_StateTable[] = {
    { { grYakuBreakHouseIdle_Anim, NULL, NULL, NULL } },
    { { grYakuBreakHouseBroken_Anim, NULL, NULL, NULL } },
};

/* kind 22 */
GroundYakuFuncs grYakuBreakHouse_Funcs = { grYakuBreakHouse_StateTable, grYakuBreakHouse_CollFunc, NULL, NULL, NULL };

void grYakuBreakHouse_Create(struct HSD_GObj* gobj, s32 data_kind) {
    grYakuBreakHouse_Init(grYakuCreate(0x16, data_kind), gobj);
}

void grYakuBreakHouse_Init(HSD_GObj* gobj, HSD_GObj* ground) {
    GroundYaku* u = gobj->user_data;
    GrGlobal* o = (GrGlobal*)ground->user_data;
    GroundYakuBreakHouseParam* d = u->data->param.breakHouse;

    u->lc.breakHouse.coll_joint = grcoll_FindJoint(&grGlobalP->coll, o->partsAll.parts[d->joint_index].jobj);
    u->lc.breakHouse.coll_joint->param = u->gobj;
    u->lc.breakHouse.gauge = *d->gauge;
    u->lc.breakHouse.damage_stage = 0;
    u->lc.breakHouse.hit_ef_cooldown = 0;
    u->lc.breakHouse.removeEffectId[0] = 0;
    u->lc.breakHouse.removeEffectId[1] = 0;
    u->lc.breakHouse.removeEffectId[2] = 0;
    if (u->data->fgm_param != NULL) {
        gryakuaudio_ConfigureFgmEmitterFromJoint(gobj, d->joint_index, 0);
    }
    grYakuBreakHouseIdle_Enter(gobj);
}

/* gryakubreakhouse.c (kinds 22/23) */

void grYakuBreakHouseIdle_Enter(HSD_GObj* gobj) {
    GroundYaku* u = gobj->user_data;
    GroundYakuBreakHouseParam* d = u->data->param.breakHouse;
    Gr_StateChange(u, 0, d->motion, d->joint_index, 0, (f32)u->lc.breakHouse.damage_stage, 0.0f,
                  0.0f);
}

void grYakuBreakHouseIdle_Anim(HSD_GObj* gobj) {
    GroundYaku* u = gobj->user_data;
    if (u->lc.breakHouse.hit_ef_cooldown > 0) {
        u->lc.breakHouse.hit_ef_cooldown--;
    }
}

void grYakuBreakHouseBroken_Anim(HSD_GObj* gobj) {
    GroundYaku* u = gobj->user_data;
    GroundYakuBreakHouseParam* d = u->data->param.breakHouse;
    s32 i;

    for (i = 0; i < d->efBreakNum; i++) {
        if (u->lc.breakHouse.removeEffectId[i] != 0 && !gryakueffect_IsEffectKeyActive(u->lc.breakHouse.removeEffectId[i])) {
            u->lc.breakHouse.removeEffectId[i] = 0;
        }
    }
    for (i = 0; i < d->efBreakNum; i++) {
        if (u->lc.breakHouse.removeEffectId[i] != 0) {
            break;
        }
    }
    if (i == d->efBreakNum) {
        if (u->fgm.idData != NULL && u->fgm.idData[1].queued) {
            graudio_StopActiveFgmSlot(&u->fgm);
        }
        HSD_GObjFree(gobj);
    }
}

static void breakHouse(HSD_GObj* gobj, MpColl* mcp, Vec3* pos, Vec3* v, s32 kind, GrGlobal* g)
{
    GroundYaku* data;
    GroundYakuBreakHouseParam* param;
    s32 i;
    data = gobj->user_data;
    param = data->data->param.breakHouse;
    grcoll_SetJointColl(data->lc.breakHouse.coll_joint, 0);
    if (param->hide_on_break != 0) {
        HSD_JObjSetFlagsAll(g->partsAll.parts[param->joint_index].jobj, 0x10);
    }
    if (param->powerups != NULL) {
        gryakubreakcommon_SpawnItems(data, param->powerups, &mcp->vel, data->data->model_data != NULL);
    }
    if (param->efBreakNum > GrYakuBreakHouse_RemoveEffectIdNumMax) {
        __assert("gryakubreakhouse.c", 0x8F, "param->efBreakNum <= GrYakuBreakHouse_RemoveEffectIdNumMax");
    }
    for (i = 0; i < param->efBreakNum; i++) {
        data->lc.breakHouse.removeEffectId[i] = gryakueffect_RequestByEntryMode(gobj, &param->efBreak[i], param->joint_index, pos, v, &mcp->vel, 0);
    }
    if (data->fgm.idDataNum > 0) {
        graudio_PlayFgmEntryId(&data->fgm, 1);
    }
    if (kind != 5) {
        grYakuIncrementBreakNum(gobj, kind);
    }
    Gr_StateChange(data, 1, param->motion, param->joint_index, 0, (f32)param->stage_num - 1.0f, 0.0f, 0.0f);
}

static inline void playHitEffect(HSD_GObj* gobj, MpColl* mcp, Vec3* pos, Vec3* v)
{
    GroundYaku* data = gobj->user_data;
    GroundYakuBreakHouseParam* desc = data->data->param.breakHouse;
    s32 i;
    if (data->lc.breakHouse.hit_ef_cooldown == 0) {
        for (i = 0; i < desc->hit_ef_num; i++) {
            gryakueffect_RequestByEntryMode(gobj, &desc->hit_ef[i], desc->joint_index, pos, v, &mcp->vel, 0);
        }
        if (data->fgm.idDataNum > 0) {
            graudio_PlayFgmEntryId(&data->fgm, 0);
        }
        data->lc.breakHouse.hit_ef_cooldown = desc->hit_ef_cooldown;
    }
}

s32 grYakuBreakHouse_CollFunc(HSD_GObj* gobj, MpColl* mcp, GrColl* coll, s32 face, Vec3* pos)
{
    GrGlobal* g;
    GroundYaku* data = gobj->user_data;
    GroundYakuBreakHouseParam* desc = data->data->param.breakHouse;
    Vec3 v;
    s32 kind;
    f32 f;
    if (mpIsTouchingJoint(mcp, coll, data->lc.breakHouse.coll_joint) != 0) {
        return 0;
    }
    grCollGetFaceInvNormal(coll, face, &v);
    if (gryakubreakcommon_ApplyDamageFalloffToBreakGauge(desc->gauge, mcp, coll, face, pos, &data->lc.breakHouse.gauge) != 0) {
        kind = gryakubreakcommon_ResolveBreakCreditPlayer(mcp);
        g = grGlobalP;
        breakHouse(gobj, mcp, pos, &v, kind, g);
        return desc->coll_result;
    }
    if (data->lc.breakHouse.damage_stage < desc->stage_num - 1) {
        f = data->lc.breakHouse.gauge / *desc->gauge;
        if (f <= desc->stage_thresholds[data->lc.breakHouse.damage_stage + 1]) {
            data->lc.breakHouse.damage_stage++;
            while (f <= desc->stage_thresholds[data->lc.breakHouse.damage_stage + 1]) {
                data->lc.breakHouse.damage_stage++;
            }
            grYakuBreakHouseIdle_Enter(gobj);
        }
    }
    playHitEffect(gobj, mcp, pos, &v);
    return 0;
}

/* kind 23: grYakuBreakHouse_Init's init inline, then grYakuBreakHouseIdle_Enter's idle motion */

void fn_grYakuBreakHouse_CreateColosseum(HSD_GObj* ground, s32 data_kind) {
    GrGlobal* o;
    GroundYakuBreakHouseParam* d;
    GroundYaku* u;
    HSD_GObj* gobj = grYakuCreate(0x17, data_kind);
    o = ground->user_data;
    u = gobj->user_data;
    d = u->data->param.breakHouse;

    u->lc.breakHouse.coll_joint = grcoll_FindJoint(&grGlobalP->coll, o->partsAll.parts[d->joint_index].jobj);
    u->lc.breakHouse.coll_joint->param = u->gobj;
    u->lc.breakHouse.gauge = *d->gauge;
    u->lc.breakHouse.damage_stage = 0;
    u->lc.breakHouse.hit_ef_cooldown = 0;
    u->lc.breakHouse.removeEffectId[0] = 0;
    u->lc.breakHouse.removeEffectId[1] = 0;
    u->lc.breakHouse.removeEffectId[2] = 0;
    if (u->data->fgm_param != NULL) {
        gryakuaudio_ConfigureFgmEmitterFromJoint(gobj, d->joint_index, 0);
    }
    grYakuBreakHouseIdle_Enter(gobj);
}

/* these descs follow the file's strings: defined after the functions */
/* kind 23 */
GroundYakuFuncs var_grYakuBreakHouseColosseum_Funcs = { grYakuBreakHouse_StateTable, grYakuBreakHouse_CollFunc, NULL, NULL, NULL };
