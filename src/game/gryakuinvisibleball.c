#include "types.h"
#include "game/gryakuinvisibleball.h"
#include "game/gryaku.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/debug.h"
#include "game/grglobal.h"
#include "game/grswitch.h"
#include "game/grwork.h"
#include "game/grcoll.h"
#include "game/gryakuaudio.h"
#include "sysdolphin/baselib/jobj.h"
#include "game/plclearcheckerlib.h"
#include "game/gryakurecoveryzone.h"
#include "game/machine.h"
#include "game/grrangespline.h"
#include "game/gryakueffect.h"

/* the kind's state rows and its GroundYakuFuncs (grYakuFuncTable[kind] points here) */
GroundYakuStateFuncs grYakuInvisibleBall_StateTable[] = {
    { { NULL, NULL, NULL, NULL } },
    { { gryakuinvisibleball_UpdateRestoreWhenZoneClear, NULL, NULL, NULL } },
    { { NULL, NULL, NULL, NULL } },
};

/* kind 43 */
GroundYakuFuncs grYakuInvisibleBall_Funcs = { grYakuInvisibleBall_StateTable, NULL, NULL, NULL, NULL };

void grYakuInvisibleBall_Create(struct HSD_GObj* ground, s32 data_kind) {
    grYakuInvisibleBall_Init(grYakuCreate(0x2B, data_kind), ground);
}

void grYakuInvisibleBall_Init(HSD_GObj* gobj, HSD_GObj* ground) {
    GrGlobal* o;
    GroundYaku* u;
    GroundYakuInvisibleBallParam* d;
    GrColl* pool;
    s32 i;
    o = ground->user_data;
    u = gobj->user_data;
    pool = &grGlobalP->coll;
    d = u->data->param.invisibleBall;
    u->lc.invisibleBall.coll_joint = grcoll_FindJoint(pool, o->partsAll.parts[d->coll_part].jobj);
    u->lc.invisibleBall.var_visible_coll_joint = grcoll_FindJoint(pool, o->partsAll.parts[d->var_visible_coll_part].jobj);
    if (d->zone_joint != -1) {
        GrCollZone* zone = grcoll_FindZone(pool, o->partsAll.parts[d->zone_joint].jobj, 0);
        if (zone->voidPtr == NULL) {
            __assert("gryakuinvisibleball.c", 0x5B, "zone->voidPtr");
        }
        u->lc.invisibleBall.zone = zone->voidPtr;
    } else {
        u->lc.invisibleBall.zone = 0;
    }
    u->lc.invisibleBall.timer = 0;
    for (i = 0; i < d->switchZoneNum; i++) {
        grSetSwitchZoneGObj(o, gobj, d->switchZone[i]);
    }
    if (u->data->fgm_param != NULL) {
        gryakuaudio_ConfigureFgmEmitterFromJoint(gobj, d->joint_index, 0);
    }
    gryakuinvisibleball_StartVisibleIdleState(gobj);
}

void gryakuinvisibleball_StartVisibleIdleState(HSD_GObj* gobj) {
    GrGlobal* glb;
    GroundYaku* g;
    GroundYakuInvisibleBallParam* r;
    g = gobj->user_data;
    glb = grGetGlobalP();
    r = g->data->param.invisibleBall;
    HSD_JObjClearFlagsAll(glb->partsAll.parts[r->joint_index].jobj, 0x10);
    grcoll_SetJointColl(g->lc.invisibleBall.coll_joint, 0);
    grcoll_SetJointColl(g->lc.invisibleBall.var_visible_coll_joint, 1);
    if (r->range_spline != -1) {
        grrangespline_SetSplineEnabled(glb, r->range_spline, 0);
    }
    Gr_StateChange(g, 0, -1, r->joint_index, 0, 0.0f, 0.0f, 0.0f);
}

#define doBreak doBreak_800FCA70

static inline void doBreak(HSD_GObj* gobj)
{
    GroundYaku* u;
    GrGlobal* g;
    GroundYakuInvisibleBallParam* d;
    s32 i;
    u = gobj->user_data;
    g = grGlobalP;
    d = u->data->param.invisibleBall;
    HSD_JObjClearFlagsAll(g->partsAll.parts[d->joint_index].jobj, 0x10);
    grcoll_SetJointColl(u->lc.invisibleBall.coll_joint, 0);
    grcoll_SetJointColl(u->lc.invisibleBall.var_visible_coll_joint, 1);
    if (d->range_spline != -1) {
        grrangespline_SetSplineEnabled(g, d->range_spline, 0);
    }
    for (i = 0; i < d->effectNum; i++) {
        gryakueffect_RequestByEntryMode(gobj, &d->effects[i], d->joint_index, 0, 0, 0, 0);
    }
    if (u->fgm.idDataNum > 1) {
        graudio_PlayFgmEntryId(&u->fgm, 1);
    }
    Gr_StateChange(u, 2, -1, d->joint_index, 0, 0.0f, 0.0f, 0.0f);
}

void gryakuinvisibleball_UpdateRestoreWhenZoneClear(HSD_GObj* gobj) {
    GroundYaku* u = gobj->user_data;
    if (u->lc.invisibleBall.timer > 0) {
        u->lc.invisibleBall.timer--;
    }
    if (u->lc.invisibleBall.timer <= 0 && u->lc.invisibleBall.zone != NULL && grYakuContactZone_IsTouched(u->lc.invisibleBall.zone) == 0) {
        doBreak(gobj);
    }
}

#define doRestore doRestore_800FCBB4

static inline void doRestore(HSD_GObj* gobj)
{
    GroundYaku* u;
    GrGlobal* g;
    GroundYakuInvisibleBallParam* d;
    s32 i;
    u = gobj->user_data;
    g = grGlobalP;
    d = u->data->param.invisibleBall;
    HSD_JObjSetFlagsAll(g->partsAll.parts[d->joint_index].jobj, 0x10);
    grcoll_SetJointColl(u->lc.invisibleBall.coll_joint, 1);
    grcoll_SetJointColl(u->lc.invisibleBall.var_visible_coll_joint, 0);
    if (d->range_spline != -1) {
        grrangespline_SetSplineEnabled(g, d->range_spline, 1);
    }
    for (i = 0; i < d->effectNum; i++) {
        gryakueffect_RequestByEntryMode(gobj, &d->effects[i], d->joint_index, 0, 0, 0, 0);
    }
    if (u->fgm.idDataNum > 0) {
        graudio_PlayFgmEntryId(&u->fgm, 0);
    }
    u->lc.invisibleBall.timer = d->var_restore_timer;
    Gr_StateChange(u, 1, -1, d->joint_index, 0, 0.0f, 0.0f, 0.0f);
}

void grYakuInvisibleBall_Trigger(HSD_GObj* gobj, struct HSD_GObj* other) {
    switch (((GroundYaku*) gobj->user_data)->state) {
    case 0:
    case 2:
        if (Machine_IsMachineGObj(other)) {
            plIncrementInvisibleBallNum(MachineGObj_GetRiderPly(other));
        }
        doRestore(gobj);
        break;
    }
}

s32 fn_gryakuinvisibleball_IsVisibleOrRestoreState(HSD_GObj* gobj) {
    switch (((GroundYaku*) gobj->user_data)->state) {
    case 0:
    case 2:
        return 1;
    }
    return 0;
}
