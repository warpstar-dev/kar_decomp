#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/gryaku.h"
#include "game/gryakubreakfloor.h"
#include "sysdolphin/baselib/debug.h"
#include "game/grglobal.h"
#include "game/grwork.h"
#include "game/grcoll.h"
#include "game/gryakuaudio.h"
#include "game/lbairride.h"
#include "sysdolphin/baselib/jobj.h"
#include "game/gryakurecoveryzone.h"
#include "game/gryakueffect.h"
#include "game/gryakubreakcommon.h"
#include "game/gryakulasergate.h"

void grYakuBreakFloor_Create(HSD_GObj* ground, s32 data_kind)
{
    grYakuBreakFloor_Init(grYakuCreate(0x20, data_kind), ground);
}

/* the kind's state rows and its GroundYakuFuncs (grYakuFuncTable[kind] points here) */
GroundYakuStateFuncs grYakuBreakFloor_StateTable[] = {
    { { NULL, NULL, NULL, NULL } },
    { { grYakuBreakFloorCrack_Anim, NULL, NULL, NULL } },
    { { grYakuBreakFloorBroken_Anim, NULL, NULL, NULL } },
    { { grYakuBreakFloorRestore_Anim, NULL, NULL, NULL } },
};

/* kind 32 */
GroundYakuFuncs grYakuBreakFloor_Funcs = { grYakuBreakFloor_StateTable, grYakuBreakFloor_CollFunc, NULL, NULL, NULL };

static inline void* getVoidPtr(GrCollZone* zone)
{
    if (zone->voidPtr == NULL) {
        __assert("gryakubreakfloor.c", 0x51, "zone->voidPtr");
    }
    return zone->voidPtr;
}

void grYakuBreakFloor_Init(HSD_GObj* gobj, HSD_GObj* ground)
{
    GroundYaku* data = gobj->user_data;
    GrGlobal* other = ground->user_data;
    GroundYakuBreakFloorParam* desc = data->data->param.breakFloor;
    data->lc.breakFloor.coll_joint = grcoll_FindJoint(&grGlobalP->coll, other->partsAll.parts[desc->joint_index].jobj);
    if (desc->zone_joint != -1) {
        data->lc.breakFloor.contact_owner = getVoidPtr(grcoll_FindZone(&grGlobalP->coll, other->partsAll.parts[desc->zone_joint].jobj, 0));
    } else {
        data->lc.breakFloor.contact_owner = NULL;
    }
    data->lc.breakFloor.coll_joint->param = data->gobj;
    data->lc.breakFloor.timer = 0;
    data->lc.breakFloor.currentAnim = 0;
    data->lc.breakFloor.break_ply = 5;
    if (data->data->fgm_param != NULL) {
        gryakuaudio_ConfigureFgmEmitterFromJoint(gobj, desc->joint_index, 0);
    }
    grYakuBreakFloorIdle_Enter(gobj);
}

/* gryakubreakfloor.c kind 32 */

static inline void requestBreakEffect(HSD_GObj* gobj, GroundYakuBreakFloorParam* desc, s32 i)
{
    gryakueffect_RequestByEntryMode(gobj, &desc->break_ef[i], desc->joint_index, 0, 0, 0, 0);
}

static inline void startBreak(HSD_GObj* gobj, GrGlobal** pg)
{
    GroundYaku* data;
    GroundYakuBreakFloorParam* desc;
    s32 i;
    data = gobj->user_data;
    desc = data->data->param.breakFloor;
    *pg = grGlobalP;
    grcoll_SetJointColl(data->lc.breakFloor.coll_joint, 0);
    {
        s32 k = desc->joint_index;
        HSD_JObjSetFlagsAll((*pg)->partsAll.parts[k].jobj, 0x10);
    }
    data->lc.breakFloor.timer = desc->wpp->restore_delay;
    for (i = 0; i < desc->break_ef_num; i++) {
        requestBreakEffect(gobj, desc, i);
    }
    if (data->fgm.idDataNum > 0) {
        graudio_PlayFgmEntryId(&data->fgm, 1);
    }
    if (data->lc.breakFloor.break_ply != 5) {
        grYakuIncrementBreakNum(gobj, data->lc.breakFloor.break_ply);
    }
    Gr_StateChange(data, 2, desc->break_motion, desc->joint_index, 0, 0.0f, 1.0f, 0.0f);
}

static inline void startCrack(HSD_GObj* gobj)
{
    GroundYaku* gyp = gobj->user_data;
    GroundYakuBreakFloorParam* param = gyp->data->param.breakFloor;
    s32 i;
    s32 ok;
    ok = 1 <= gyp->lc.breakFloor.currentAnim && gyp->lc.breakFloor.currentAnim <= param->wpp->crackStateNum;
    if (!ok) {
        __assert("gryakubreakfloor.c", 0x8E, "gyp->lc.breakFloor.currentAnim >= 1 && gyp->lc.breakFloor.currentAnim <= param->wpp->crackStateNum");
    }
    gyp->lc.breakFloor.timer = param->wpp->durations[gyp->lc.breakFloor.currentAnim - 1];
    for (i = 0; i < param->crack_ef_num; i++) {
        gryakueffect_RequestByEntryMode(gobj, &param->crack_ef[i], param->joint_index, 0, 0, 0, 0);
    }
    if (gyp->fgm.idDataNum > 0) {
        graudio_PlayFgmEntryId(&gyp->fgm, 0);
    }
    Gr_StateChange(gyp, 1, param->motions, param->joint_index, 0, (f32)gyp->lc.breakFloor.currentAnim, 0.0f, 0.0f);
}

/* back to the idle motion (grYakuBreakFloorIdle_Enter, and grYakuBreakFloorRestore_Anim once the break motion ends) */
static inline void restart(HSD_GObj* gobj)
{
    GroundYaku* u = gobj->user_data;
    GroundYakuBreakFloorParam* d = u->data->param.breakFloor;
    u->lc.breakFloor.currentAnim = 0;
    Gr_StateChange(u, 0, d->motions, d->joint_index, 0, (f32)u->lc.breakFloor.currentAnim,
                  0.0f, 0.0f);
}

void grYakuBreakFloorIdle_Enter(HSD_GObj* gobj) {
    restart(gobj);
}

void grYakuBreakFloorCrack_Anim(HSD_GObj* gobj)
{
    GroundYaku* data = gobj->user_data;
    data->lc.breakFloor.timer--;
    if (data->lc.breakFloor.timer <= 0) {
        grYakuBreakFloor_Advance(gobj);
    }
}

static inline void inl(HSD_GObj* gobj)
{
    GrGlobal* g = grGlobalP;
    GroundYaku* data = gobj->user_data;
    GroundYakuBreakFloorParam* desc = data->data->param.breakFloor;
    grcoll_SetJointColl(data->lc.breakFloor.coll_joint, 1);
    HSD_JObjClearFlagsAll(g->partsAll.parts[desc->joint_index].jobj, 0x10);
    if (data->fgm.idDataNum > 0) {
        graudio_PlayFgmEntryId(&data->fgm, 2);
    }
    data->lc.breakFloor.timer = 0;
    data->lc.breakFloor.currentAnim = 0;
    data->lc.breakFloor.break_ply = 5;
    Gr_StateChange(data, 3, desc->restore_motion, desc->joint_index, 0, 0.0f, 1.0f, 0.0f);
}

void grYakuBreakFloorBroken_Anim(HSD_GObj* gobj)
{
    GroundYaku* data = gobj->user_data;
    data->lc.breakFloor.timer--;
    if (data->lc.breakFloor.timer <= 0 && data->lc.breakFloor.contact_owner != NULL && grYakuContactZone_IsTouched(data->lc.breakFloor.contact_owner) == 0) {
        inl(gobj);
    }
}

void grYakuBreakFloorRestore_Anim(HSD_GObj* gobj) {
    GroundYaku* u = gobj->user_data;
    GroundYakuBreakFloorParam* d = u->data->param.breakFloor;
    struct HSD_JObj* e = grGlobalP->partsAll.parts[d->joint_index].jobj;
    if (JObj_IsAnimPlaying(e) == 0 && JObj_IsMatAnimPlaying(e) == 0) {
        restart(gobj);
    }
}

s32 grYakuBreakFloor_CollFunc(HSD_GObj* gobj, struct MpColl* mcp, GrColl* coll, s32 face, Vec3* pos)
{
    GroundYaku* data = gobj->user_data;
    if (mpIsTouchingJoint(mcp, coll, data->lc.breakFloor.coll_joint) != 0) {
        return 0;
    }
    if (data->state == 0) {
        grYakuBreakFloor_Advance(gobj);
        data->lc.breakFloor.break_ply = gryakubreakcommon_ResolveBreakCreditPlayer(mcp);
    }
    return 0;
}

void grYakuBreakFloor_Advance(HSD_GObj* gobj)
{
    GrGlobal* g;
    GroundYaku* data = gobj->user_data;
    GroundYakuBreakFloorParam* desc = data->data->param.breakFloor;
    data->lc.breakFloor.currentAnim++;
    if (data->lc.breakFloor.currentAnim > desc->wpp->crackStateNum) {
        startBreak(gobj, &g);
    } else {
        startCrack(gobj);
    }
}
