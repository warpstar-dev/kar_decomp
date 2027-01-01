#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/debug.h"
#include "game/gryaku.h"
#include "game/gryakueffect.h"
#include "game/grglobal.h"
#include "game/grwork.h"
#include "game/graudio.h"
#include "sysdolphin/baselib/memory.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/jobj.h"
#include "game/grcoll.h"
#include "game/grlib.h"
#include "game/lbaudio.h"
#include "game/gryakubreakcoll.h"
#include "game/gryakubreakcommon.h"
#include "game/mpcoll.h"
#include "game/gryakulasergate.h"

void* grYakuBreakColl_StateTable[8] = {
    NULL, NULL, NULL, NULL,
    (void*)grYakuBreakCollBroken_Anim, NULL, NULL, NULL,
};

static inline BOOL isValid(int h)
{
    return h != -1 ? TRUE : FALSE;
}

static void grYakuBreakColl_Free(HSD_GObj* gobj)
{
    GroundYaku* gyp = gobj->user_data;
    GroundYakuBreakCollParam* param = gyp->data->param.breakColl;
    s32 i;
    HSD_Free(gyp->lc.breakColl.coll_joints);
    if (gyp->lc.breakColl.fgm_handles != NULL) {
        for (i = 0; i < param->targetNum; i++) {
            if (isValid(gyp->lc.breakColl.fgm_handles[i])) {
                graudio_ReleaseEmitter(gyp->lc.breakColl.fgm_handles[i]);
                gyp->lc.breakColl.fgm_handles[i] = -1;
            }
        }
        HSD_Free(gyp->lc.breakColl.fgm_handles);
    }
}

/* Plain static: compiled here, so its assert strings take their pool slots ahead of the callers';
   auto-inlined into them, the out-of-line copy is stripped. */
static void playFgm(GroundYaku* gyp, s32 fgmId)
{
    if (!(gyp->fgm.idDataNum > 0)) {
        __assert("gryakubreakcoll.c", 0x6F, "0 <= fgmId && fgmId < gyp->fgm.idDataNum");
    }
    if (gyp->lc.breakColl.fgm_handles[fgmId] == -1) {
        GroundYakuData* data = gyp->data;
        GroundYakuBreakCollParam* param = data->param.breakColl;
        GrFgmParam* fgm = data->fgm_param;
        Vec3 pos;
        gyp->lc.breakColl.fgm_handles[fgmId] = graudio_AllocMapEmitter(1);
        grGetPartsTranslate(param->targets[fgmId].joint_index, &pos);
        graudio_ConfigureEmitterMode(fgm->mode, gyp->lc.breakColl.fgm_handles[fgmId], fgm->scale, &pos);
        lbaudio_UpdateEmitter(gyp->lc.breakColl.fgm_handles[fgmId]);
    }
    graudio_PlayFgm(gyp->fgm.idData->id, gyp->fgm.track, gyp->lc.breakColl.fgm_handles[fgmId], gyp->fgm.idData->queued, &gyp->fgm.handle);
}

void gryakubreakcoll_BreakTargetByIndex(HSD_GObj* gobj, s32 idx, struct Vec3* axis, s32 ply)
{
    GroundYaku* gyp = gobj->user_data;
    GrGlobal* gp = grGetGlobalP();
    GroundYakuBreakCollParam* param = gyp->data->param.breakColl;
    s32 j;
    if (grcoll_IsJointCollAll(gyp->lc.breakColl.coll_joints[idx], 1) != 0) {
        grcoll_SetJointColl(gyp->lc.breakColl.coll_joints[idx], 0);
        gyp->lc.breakColl.targets_left--;
        if (param->hide_joint != 0) {
            HSD_JObjSetFlagsAll(gp->partsAll.parts[param->targets[idx].joint_index].jobj, 0x10);
        }
        if (param->efBreakNum > 3) {
            __assert("gryakubreakcoll.c", 0xD0, "param->efBreakNum <= GrYakuBreakColl_RemoveEffectIdNumMax");
        }
        for (j = 0; j < param->efBreakNum; j++) {
            gyp->lc.breakColl.remove_effect_id[j] = gryakueffect_RequestByEntryMode(gobj, &param->effect_entries[j], param->targets[idx].effect_resource, 0, 0, axis, 0);
        }
        if (gyp->fgm.idDataNum > 0) {
            playFgm(gyp, idx);
        }
        if (ply != 5) {
            grYakuIncrementBreakNum(gobj, ply);
        }
        Gr_StateChange(gyp, 1, param->targets[idx].motion, param->targets[idx].joint_index, 0, 0.0f, 1.0f, 0.0f);
    }
}

void grYakuBreakCollBroken_Anim(HSD_GObj* gobj)
{
    s32 i;
    GroundYaku* gyp = gobj->user_data;
    GroundYakuBreakCollParam* param = gyp->data->param.breakColl;
    if (gyp->lc.breakColl.targets_left <= 0) {
        for (i = 0; i < param->efBreakNum; i++) {
            if (gyp->lc.breakColl.remove_effect_id[i] != 0 && gryakueffect_IsEffectKeyActive(gyp->lc.breakColl.remove_effect_id[i]) == 0) {
                gyp->lc.breakColl.remove_effect_id[i] = 0;
            }
        }
        for (i = 0; i < param->efBreakNum; i++) {
            if (gyp->lc.breakColl.remove_effect_id[i] != 0) {
                break;
            }
        }
        if (i == param->efBreakNum) {
            if (gyp->fgm.idData != NULL && gyp->fgm.idData->queued) {
                graudio_StopActiveFgmSlot(&gyp->fgm);
            }
            HSD_GObjFree(gobj);
        }
    }
    if (gyp->lc.breakColl.fgm_handles != NULL) {
        for (i = 0; i < param->targetNum; i++) {
            if (isValid(gyp->lc.breakColl.fgm_handles[i]) && lbaudio_CountGroupVoices(gyp->lc.breakColl.fgm_handles[i]) == 0) {
                graudio_ReleaseEmitter(gyp->lc.breakColl.fgm_handles[i]);
                gyp->lc.breakColl.fgm_handles[i] = -1;
            }
        }
    }
}

static s32 grYakuBreakColl_CollFunc(HSD_GObj* gobj, MpColl* mcp, GrColl* coll, s32 face, Vec3* pos)
{
    GroundYaku* gyp;
    GroundYakuBreakCollParam* param;
    GrCollJoint* id;
    s32 i;
    s32 idx;
    gyp = gobj->user_data;
    param = gyp->data->param.breakColl;
    id = coll->face[face].joint;
    if (mpIsTouchingJoint(mcp, coll, id) != 0) {
        return 0;
    }
    for (i = 0; i < param->targetNum; i++) {
        if (gyp->lc.breakColl.coll_joints[i] == id) {
            idx = i;
            break;
        }
    }
    if (i >= param->targetNum) {
        __assert("gryakubreakcoll.c", 0x13C, "i < param->targetNum");
    }
    if (gryakubreakcommon_TestDamageFalloffThreshold(param->damage_falloff, mcp, coll, face, pos) != 0) {
        face = gryakubreakcommon_ResolveBreakCreditPlayer(mcp);
        gryakubreakcoll_BreakTargetByIndex(gobj, idx, &mcp->vel, face);
        return 1;
    }
    return 0;
}

/* grYakuBreakCollCoral_Create / grYakuBreakCollTree_Create / grYakuBreakCollStone_Create: the create functions of kinds 0x21..0x23 (Gr_YakuKind_BreakCollCoral / Tree / Stone) */

static inline void initBreakColl(HSD_GObj* gobj, HSD_GObj* ground)
{
    GrGlobal* other = ground->user_data;
    GroundYaku* gyp = gobj->user_data;
    GroundYakuBreakCollParam* param = gyp->data->param.breakColl;
    s32 i;

    gyp->lc.breakColl.coll_joints = HSD_Alloc(param->targetNum * 4);
    gyp->lc.breakColl.targets_left = param->targetNum;
    for (i = 0; i < param->targetNum; i++) {
        gyp->lc.breakColl.coll_joints[i] = grcoll_FindJoint(&grGlobalP->coll, other->partsAll.parts[param->targets[i].collision_joint_index].jobj);
        gyp->lc.breakColl.coll_joints[i]->param = gyp->gobj;
    }
    gyp->lc.breakColl.remove_effect_id[0] = 0;
    gyp->lc.breakColl.remove_effect_id[1] = 0;
    gyp->lc.breakColl.remove_effect_id[2] = 0;
    if (gyp->data->fgm_param != NULL) {
        GroundYakuBreakCollParam* p = gyp->data->param.breakColl;
        s32 j;
        gyp->lc.breakColl.fgm_handles = HSD_Alloc(p->targetNum * 4);
        graudio_ReleaseFgmEmitter(&gyp->fgm);
        for (j = 0; j < p->targetNum; j++) {
            gyp->lc.breakColl.fgm_handles[j] = -1;
        }
    } else {
        gyp->lc.breakColl.fgm_handles = NULL;
    }
}

void grYakuBreakCollCoral_Create(HSD_GObj* ground, s32 link)
{
    HSD_GObj* gobj = grYakuCreate(Gr_YakuKind_BreakCollCoral, link);
    initBreakColl(gobj, ground);
    Gr_StateChange(gobj->user_data, 0, -1, -1, 0, 0.0f, 0.0f, 0.0f);
}

void grYakuBreakCollTree_Create(HSD_GObj* ground, s32 link)
{
    HSD_GObj* gobj = grYakuCreate(Gr_YakuKind_BreakCollTree, link);
    initBreakColl(gobj, ground);
    Gr_StateChange(gobj->user_data, 0, -1, -1, 0, 0.0f, 0.0f, 0.0f);
}

void grYakuBreakCollStone_Create(HSD_GObj* ground, s32 link)
{
    HSD_GObj* gobj = grYakuCreate(Gr_YakuKind_BreakCollStone, link);
    initBreakColl(gobj, ground);
    Gr_StateChange(gobj->user_data, 0, -1, -1, 0, 0.0f, 0.0f, 0.0f);
}

/* data tables (defined after the functions in the original file) */
void* grYakuBreakCollCoral_Funcs[5] = { grYakuBreakColl_StateTable, (void*)grYakuBreakColl_CollFunc, (void*)grYakuBreakColl_Free, NULL, NULL };
void* grYakuBreakCollTree_Funcs[5] = { grYakuBreakColl_StateTable, (void*)grYakuBreakColl_CollFunc, (void*)grYakuBreakColl_Free, NULL, NULL };
void* grYakuBreakCollStone_Funcs[5] = { grYakuBreakColl_StateTable, (void*)grYakuBreakColl_CollFunc, (void*)grYakuBreakColl_Free, NULL, NULL };
