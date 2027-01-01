#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/grglobal.h"
#include "game/grwork.h"
#include "game/grcoll.h"
#include "game/gryakubreakrock.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/debug.h"
#include "game/lbairride.h"
#include "game/graudio.h"
#include "game/gryaku.h"
#include "game/gryakueffect.h"
#include "game/hitcoll.h"
#include "game/gryakuanim.h"
#include "sysdolphin/baselib/jobj.h"
#include "sysdolphin/baselib/aobj.h"
#include "game/gryakuaudio.h"
#include "game/gryakubreakcommon.h"
#include "game/gryakulasergate.h"
#include "game/gryakucommon.h"
#include "game/greventgenerator.h"
#include "game/gryakulib.h"
#include "game/vecinline.h"
#include "game/gryakubreakhouse.h"

HSD_GObj* grYakuBreakRock_Create(struct EvState* ev, s32 data_kind, s32 b) {

    HSD_GObj* gobj = gryaku_CreateYakuFromStaticData(0x28, data_kind);
    grYakuBreakRock_Init(gobj, ev, b);
    return gobj;
}

/* gryakubreakrock.c kind 40 init */

void grYakuBreakRock_Init(HSD_GObj* gobj, struct EvState* ev, s32 b) {
    GroundYaku* u = gobj->user_data;
    u->lc.breakRock.coll_joint = grcoll_FindJoint(&u->coll, u->partsAll.parts[u->data->param.breakRock->anim_joint].jobj);
    u->lc.breakRock.coll_joint->param = u->gobj;
    grYakuBreakRock_Reset(gobj, ev, b);
}

/* gryakubreakrock.c kind 40: the event rock the riders break */

/* the kind's state rows and its GroundYakuFuncs (grYakuFuncTable[kind] points here) */
GroundYakuStateFuncs grYakuBreakRock_StateTable[] = {
    { { fn_grYakuBreakRockDelay_Anim, NULL, NULL, NULL } },
    { { grYakuBreakRockRise_Anim, NULL, NULL, NULL } },
    { { grYakuBreakRockStand_Anim, NULL, NULL, NULL } },
    { { grYakuBreakRockPrefall_Anim, NULL, NULL, NULL } },
    { { grYakuBreakRockBroken_Anim, NULL, NULL, NULL } },
    { { grYakuBreakRockFall_Anim, NULL, NULL, NULL } },
    { { NULL, NULL, NULL, NULL } },
};

/* kind 40 */
GroundYakuFuncs grYakuBreakRock_Funcs = { grYakuBreakRock_StateTable, grYakuBreakRock_CollFunc, NULL, NULL, NULL };

void grYakuBreakRock_Reset(HSD_GObj* gobj, struct EvState* ev, s32 b) {
    GroundYaku* u = gobj->user_data;
    GroundYakuBreakRockParam* d = u->data->param.breakRock;

    grcoll_SetJointColl(u->lc.breakRock.coll_joint, 0);
    HSD_JObjSetFlagsAll(u->partsAll.parts[d->joint_index].jobj, 0x10);
    HurtData_BeginIntangibility(u->hit_coll);
    gryakucommon_SyncJobjToEventposMatrix(gobj, b, d->gauge->snap_to_ground, 10.0f, d->gauge->scale);
    u->lc.breakRock.timer = d->start_delay;
    u->lc.breakRock.event_rock = ev;
    u->lc.breakRock.gauge = d->gauge->start_value;
    u->lc.breakRock.damage_stage = 0;
    u->lc.breakRock.removeEffectId[0] = 0;
    u->lc.breakRock.removeEffectId[1] = 0;
    u->lc.breakRock.removeEffectId[2] = 0;
    if (u->data->fgm_param != NULL) {
        gryakuaudio_ConfigureFgmEmitterFromJoint(gobj, d->joint_index, 1);
    }
    Gr_StateChange(u, 0, d->rise_motion, -1, 0, 0.0f, 0.0f, 0.0f);
}

void grYakuBreakRock_StartPrefall(HSD_GObj* gobj) {
    GroundYaku* u = gobj->user_data;
    GroundYakuBreakRockParam* d = u->data->param.breakRock;
    f32 f = gryakuanim_GetJobjAobjValue(u->lc.breakRock.coll_joint->jobj, grYakuBreakRock_GetAObjFrame);

    Gr_StateChange(u, 3, d->stand_motion, -1, 4, 0.0f, 1.0f, 0.0f);
    gryaku_PlayAnimEntry(gobj, d->stand_anim, d->anim_joint, 1, 0, d->gauge->prefall_rate, f);
    gryakuanim_StepJobjSlotAnim(gobj, d->anim_joint);
    grYakuBreakRock_StartDamageStageAnim(gobj);
    u->damage_cb = grYakuBreakRock_DamageCb;
}

f32 grYakuBreakRock_GetAObjFrame(HSD_AObj* aobj) {
    return HSD_AObjGetCurrFrame(aobj);
}

void grYakuBreakRock_StartFall(HSD_GObj* gobj) {
    GroundYaku* u = gobj->user_data;
    GroundYakuBreakRockParam* d = u->data->param.breakRock;

    HurtData_BeginIntangibility(u->hit_coll);
    if (u->fgm.idDataNum > 3) {
        graudio_PlayFgmEntryId(&u->fgm, 3);
    }
    u->lc.breakRock.timer = d->fall_coll_frames;
    Gr_StateChange(u, 5, d->fall_motion, -1, 0, 0.0f, 1.0f, 0.0f);
    grYakuBreakRock_StartDamageStageAnim(gobj);
}

static inline void recover(HSD_GObj* gobj) {
    GroundYaku* u = gobj->user_data;
    GroundYakuBreakRockParam* d = u->data->param.breakRock;

    grcoll_SetJointColl(u->lc.breakRock.coll_joint, 1);
    HSD_JObjClearFlagsAll(u->partsAll.parts[d->joint_index].jobj, 0x10);
    u->lc.breakRock.timer = 0;
    if (u->fgm.idDataNum > 0) {
        graudio_PlayFgmEntryId(&u->fgm, 0);
    }
    Gr_StateChange(u, 1, d->rise_motion, -1, 0, 0.0f, 1.0f, 0.0f);
    grYakuBreakRock_StartDamageStageAnim(gobj);
}

void fn_grYakuBreakRockDelay_Anim(HSD_GObj* gobj) {
    GroundYaku* u = gobj->user_data;
    if (u->lc.breakRock.timer > 0) {
        u->lc.breakRock.timer--;
        if (u->lc.breakRock.timer <= 0) {
            recover(gobj);
        }
    }
}

static inline void go(HSD_GObj* gobj) {
    GroundYaku* u = gobj->user_data;
    GroundYakuBreakRockParam* d = u->data->param.breakRock;

    HurtData_EndIntangibility(u->hit_coll);
    Gr_StateChange(u, 2, d->stand_motion, -1, 0, 0.0f, 1.0f, 0.0f);
    gryaku_PlayAnimEntry(gobj, d->stand_anim, d->anim_joint, 1, 0, 1.0f, 0.0f);
    gryakuanim_StepJobjSlotAnim(gobj, d->anim_joint);
    grYakuBreakRock_StartDamageStageAnim(gobj);
    u->damage_cb = grYakuBreakRock_DamageCb;
}

void grYakuBreakRockRise_Anim(HSD_GObj* gobj) {
    GroundYaku* u = gobj->user_data;
    if (!JObj_IsAnimPlaying(u->partsAll.parts[u->data->param.breakRock->joint_index].jobj)) {
        go(gobj);
    }
}

void grYakuBreakRockStand_Anim(HSD_GObj* gobj) {
    GroundYaku* u = gobj->user_data;
    if (u->lc.breakRock.timer > 0) {
        u->lc.breakRock.timer--;
        if (u->lc.breakRock.timer <= 0) {
            HurtData_EndIntangibility(u->hit_coll);
        }
    }
}

void grYakuBreakRockPrefall_Anim(HSD_GObj* gobj) {
    GroundYaku* u = gobj->user_data;
    if (u->lc.breakRock.timer > 0) {
        u->lc.breakRock.timer--;
        if (u->lc.breakRock.timer <= 0) {
            HurtData_EndIntangibility(u->hit_coll);
        }
    }
}

static inline void stop(HSD_GObj* gobj) {
    GroundYaku* u = gobj->user_data;
    GroundYakuBreakRockParam* d = u->data->param.breakRock;

    grcoll_SetJointColl(u->lc.breakRock.coll_joint, 0);
    Gr_StateChange(u, 6, d->rise_motion, -1, 0, 0.0f, 0.0f, 0.0f);
    u->lc.breakRock.event_rock = NULL;
    u->lc.breakRock.timer = 0;
    grYakuBreakRock_StartDamageStageAnim(gobj);
}

void grYakuBreakRockBroken_Anim(HSD_GObj* gobj) {
    GroundYaku* u = gobj->user_data;
    GroundYakuBreakRockParam* d = u->data->param.breakRock;
    s32 i;

    for (i = 0; i < d->efBreakNum; i++) {
        if (u->lc.breakRock.removeEffectId[i] != 0 && !gryakueffect_IsEffectKeyActive(u->lc.breakRock.removeEffectId[i])) {
            u->lc.breakRock.removeEffectId[i] = 0;
        }
    }
    for (i = 0; i < d->efBreakNum; i++) {
        if (u->lc.breakRock.removeEffectId[i] != 0) {
            break;
        }
    }
    if (i == d->efBreakNum) {
        if (u->fgm.idData != NULL && u->fgm.idData[2].queued) {
            graudio_StopActiveFgmSlot(&u->fgm);
        }
        stop(gobj);
    }
}

void grYakuBreakRockFall_Anim(HSD_GObj* gobj) {
    GroundYaku* u = gobj->user_data;
    GroundYakuBreakRockParam* d = u->data->param.breakRock;

    if (u->lc.breakRock.timer > 0) {
        u->lc.breakRock.timer--;
        if (u->lc.breakRock.timer <= 0) {
            grcoll_SetJointColl(u->lc.breakRock.coll_joint, 0);
        }
    }
    if (!JObj_IsAnimPlaying(u->partsAll.parts[d->joint_index].jobj)) {
        stop(gobj);
    }
}

s32 grYakuBreakRock_CollFunc(HSD_GObj* gobj, struct MpColl* mcp, struct GrColl* coll, s32 face, Vec3* pos) {
    return 0;
}

/* a real function (its assert line 0x13F precedes line 0x2AE among the strings); its one call is inlined and the linker
 * strips the body */
static void breakStar(HSD_GObj* gobj, Vec3* dir, Vec3* pos, s32 kind) {

    GroundYaku* u = gobj->user_data;
    GroundYakuBreakRockParam* param = u->data->param.breakRock;
    s32 i;

    grcoll_SetJointColl(u->lc.breakRock.coll_joint, 0);
    HSD_JObjSetFlagsAll(u->partsAll.parts[param->joint_index].jobj, 0x10);
    HurtData_BeginIntangibility(u->hit_coll);
    if (param->powerups != NULL) {
        gryakubreakcommon_SpawnItems(u, param->powerups, pos, u->data->model_data != NULL);
    }
    if (param->efBreakNum > GrYakuBreakRock_RemoveEffectIdNumMax) {
        __assert("gryakubreakrock.c", 0x13F, "param->efBreakNum <= GrYakuBreakRock_RemoveEffectIdNumMax");
    }
    for (i = 0; i < param->efBreakNum; i++) {
        u->lc.breakRock.removeEffectId[i] = gryakueffect_RequestByEntryMode(gobj, &param->efBreak[i], param->joint_index, dir, pos, pos, 1);
    }
    if (u->fgm.idDataNum > 2) {
        graudio_PlayFgmEntryId(&u->fgm, 2);
    }
    Gr_StateChange(u, 4, param->stand_motion, -1, 0, 0.0f, 0.0f, 0.0f);
    if (kind != 5) {
        grYakuIncrementBreakNum(gobj, kind);
    }
    fn_grEventRock_NotifyBroken(u->lc.breakRock.event_rock);
}

void grYakuBreakRock_DamageCb(HSD_GObj* gobj, HitDamage* hit) {
    GroundYaku* u = gobj->user_data;
    GroundYakuBreakRockParam* d = u->data->param.breakRock;
    Vec3 dir;
    Vec3 attackVector;
    s32 i;

    switch (hit->kind) {
    case 0:
    case 1:
    case 2:
    case 3:
    case 4:
    case 6:
    case 7:
        dir = hit->log_pos;
        attackVector = hit->attack_vector;
        if (lbEqZeroVec(attackVector)) {
            __assert("gryakubreakrock.c", 0x2AE, "!lbEqZeroVec(attackVector)");
        }
        if (d->gauge->intangible_frames > 0) {
            HurtData_BeginIntangibility(u->hit_coll);
            u->lc.breakRock.timer = d->gauge->intangible_frames;
        }
        for (i = 0; i < d->efHitNum; i++) {
            gryakueffect_RequestByEntryMode(gobj, &d->efHit[i], d->joint_index, &dir, &attackVector, &attackVector, 1);
        }
        u->lc.breakRock.gauge -= hit->taken;
        if (u->lc.breakRock.gauge <= 0.0f) {
            breakStar(gobj, &dir, &attackVector, u->attacker_ply);
        } else {
            grYakuBreakRock_UpdateDamageStage(gobj);
            if (u->fgm.idDataNum > 0) {
                graudio_PlayFgmEntryId(&u->fgm, 1);
            }
        }
        break;
    }
}

void grYakuBreakRock_UpdateDamageStage(HSD_GObj* gobj) {
    s32 i;
    GroundYaku* u;
    GroundYakuBreakRockParam* d;
    f32 f;

    u = gobj->user_data;
    i = u->lc.breakRock.damage_stage;
    d = u->data->param.breakRock;

    if (i < d->damage_stage_num - 1) {
        f = u->lc.breakRock.gauge / d->gauge->start_value;
        if (f <= d->stage_thresholds[i + 1]) {
            u->lc.breakRock.damage_stage = i + 1;
            while (f <= d->stage_thresholds[u->lc.breakRock.damage_stage + 1]) {
                u->lc.breakRock.damage_stage++;
            }
            grYakuBreakRock_StartDamageStageAnim(gobj);
        }
    }
}

void grYakuBreakRock_StartDamageStageAnim(HSD_GObj* gobj) {
    GroundYaku* u = gobj->user_data;
    GroundYakuBreakRockParam* d = u->data->param.breakRock;

    gryakuanim_StartDobjAnimForEntry(u, d->anim_joint, d->stage_dobj_anim, 0, u->lc.breakRock.damage_stage, 0.0f);
    gryakuanim_StepPartTexAnim(u, d->anim_joint);
}

s32 grYakuBreakRock_FindActivePos(Vec3* out) {
    HSD_GObj* n = plinklow_gobjs[8];

    while (n != NULL) {
        if (grYakuGetKind(n) == 0x28) {
            break;
        }
        n = n->prev;
    }
    if (n != NULL) {
        switch (grYakuGetState(n)) {
        case 1:
        case 2:
        case 3:
        case 5:
            gryakulib_GetModelRootPosition(n, out);
            return 1;
        case 4:
        default:
            return 0;
        }
    }
    return 0;
}
