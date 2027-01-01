#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/grglobal.h"
#include "game/grwork.h"
#include "sysdolphin/baselib/debug.h"
#include "game/gryakuaudio.h"
#include "game/gryakubreakicicle.h"
#include "game/gryaku.h"
#include "sysdolphin/baselib/jobj.h"
#include "game/hitcoll.h"
#include "game/graudio.h"
#include "game/lbairride.h"
#include "game/grcoll.h"
#include "dolphin/mtxtypes.h"
#include "game/gryakurecoveryzone.h"
#include "game/gryakubreakcommon.h"
#include "game/mpcoll.h"
#include "game/gryakueffect.h"

/* grcoll.h: grcoll_FindJoint(coll, jobj); this caller also loads the yaku data into r5 */
typedef GrCollJoint* (*GrCollFindJoint3)(GrColl*, HSD_JObj*, GroundYakuData*);
/* the same for grcoll_SetJointColl(joint, flag) in restore */
typedef void (*GrCollJointFn3)(GrCollJoint*, s32, GroundYakuData*);

/* the kind's state rows and its GroundYakuFuncs (grYakuFuncTable[kind] points here) */
GroundYakuStateFuncs grYakuBreakIcicle_StateTable[] = {
    { { NULL, NULL, NULL, NULL } },
    { { NULL, NULL, NULL, NULL } },
    { { grYakuBreakIcicleBroken_Anim, NULL, NULL, NULL } },
    { { grYakuBreakIcicleRestore_Anim, NULL, NULL, NULL } },
};

/* kind 31 */
GroundYakuFuncs grYakuBreakIcicle_Funcs = { grYakuBreakIcicle_StateTable, grYakuBreakIcicle_CollFunc, NULL, NULL, NULL };

void grYakuBreakIcicle_Create(struct HSD_GObj* ground, s32 data_kind)
{
    grYakuBreakIcicle_Init(grYakuCreate(0x1F, data_kind), ground);
}

void grYakuBreakIcicle_Init(HSD_GObj* gobj, HSD_GObj* ground)
{
    GroundYaku* obj = gobj->user_data;
    GrGlobal* st = ground->user_data;
    GroundYakuData* desc = obj->data;
    GroundYakuBreakIcicleParam* in = desc->param.breakIcicle;

    obj->lc.breakIcicle.coll_joint = ((GrCollFindJoint3) grcoll_FindJoint)(&grGlobalP->coll, st->partsAll.parts[in->coll_part].jobj, desc);
    if (in->zone_joint != -1) {
        GrCollZone* zone = grcoll_FindZone(&grGlobalP->coll, st->partsAll.parts[in->zone_joint].jobj, 0);
        if (zone->voidPtr == NULL) {
            __assert("gryakubreakicicle.c", 0x54, "zone->voidPtr");
        }
        obj->lc.breakIcicle.contact_owner = zone->voidPtr;
    } else {
        obj->lc.breakIcicle.contact_owner = NULL;
    }
    obj->lc.breakIcicle.coll_joint->param = obj->gobj;
    obj->lc.breakIcicle.restore_delay = 0;
    obj->lc.breakIcicle.var_hit_once = 0;
    if (obj->data->fgm_param != NULL) {
        gryakuaudio_ConfigureFgmEmitterFromJoint(gobj, in->ef_part, 0);
    }
    grYakuBreakIcicleIdle_Enter(gobj);
}

void grYakuBreakIcicleIdle_Enter(HSD_GObj* gobj)
{
    GroundYaku* obj = gobj->user_data;
    GroundYakuBreakIcicleParam* in = obj->data->param.breakIcicle;
    obj->lc.breakIcicle.var_hit_once = 0;
    Gr_StateChange(obj, 0, -1, in->joint_index, 0, 0.0f, 0.0f, 0.0f);
    obj->damage_cb = grYakuBreakIcicle_DamageCb;
}

static inline void restore(HSD_GObj* gobj)
{
    GrGlobal* gp;
    GroundYaku* obj;
    GroundYakuData* desc;
    GroundYakuBreakIcicleParam* in;

    obj = gobj->user_data;
    gp = grGlobalP;
    desc = obj->data;
    in = desc->param.breakIcicle;

    ((GrCollJointFn3) grcoll_SetJointColl)(obj->lc.breakIcicle.coll_joint, 1, desc);
    HSD_JObjClearFlagsAll(gp->partsAll.parts[in->joint_index].jobj, 0x10);
    HurtData_EndIntangibility(obj->hit_coll);
    Gr_StateChange(obj, 3, in->restore_motion, in->joint_index, 0, 0.0f, 1.0f, 0.0f);
    if (obj->fgm.idDataNum > 0) {
        graudio_PlayFgmEntryId(&obj->fgm, 2);
    }
    obj->damage_cb = grYakuBreakIcicle_DamageCb;
}

void grYakuBreakIcicleBroken_Anim(HSD_GObj* gobj)
{
    GroundYaku* obj = gobj->user_data;

    if (obj->lc.breakIcicle.restore_delay > 0) {
        obj->lc.breakIcicle.restore_delay--;
    }
    if (obj->lc.breakIcicle.restore_delay <= 0 && obj->lc.breakIcicle.contact_owner != NULL && grYakuContactZone_IsTouched(obj->lc.breakIcicle.contact_owner) == 0) {
        restore(gobj);
    }
}

void grYakuBreakIcicleRestore_Anim(HSD_GObj* gobj)
{
    if (JObj_IsAnimPlaying(grGlobalP->partsAll.parts[((GroundYaku*)gobj->user_data)->data->param.breakIcicle->joint_index].jobj) == 0) {
        grYakuBreakIcicleIdle_Enter(gobj);
    }
}

#include "game/vecinline.h"

/* the icicle breaks: collision off, model hidden, the break effects sent along vel, the restore timer started */
static inline void Start(HSD_GObj* gobj, Vec3* vel, GrGlobal* g) {
    GroundYaku* gp = gobj->user_data;
    GroundYakuBreakIcicleParam* d = gp->data->param.breakIcicle;
    s32 i;

    grcoll_SetJointColl(gp->lc.breakIcicle.coll_joint, 0);
    HSD_JObjSetFlagsAll(g->partsAll.parts[d->joint_index].jobj, 0x10);
    HurtData_BeginIntangibility(gp->hit_coll);
    for (i = 0; i < d->efBreakNum; i++) {
        gryakueffect_RequestByEntryMode(gobj, &d->efBreak[i], d->ef_part, 0, 0, vel, 0);
    }
    gp->lc.breakIcicle.var_hit_once = 0;
    gp->lc.breakIcicle.restore_delay = d->restore_delay;
    if (gp->fgm.idDataNum > 0) {
        graudio_PlayFgmEntryId(&gp->fgm, 1);
    }
    Gr_StateChange(gp, 2, d->break_motion, d->joint_index, 0, 0.0f, 1.0f, 0.0f);
}

static inline void Wait(HSD_GObj* gobj) {
    GroundYaku* gp = gobj->user_data;
    GroundYakuBreakIcicleParam* d = gp->data->param.breakIcicle;

    gp->lc.breakIcicle.var_hit_once = 1;
    Gr_StateChange(gp, 1, d->hit_motion, d->joint_index, 0, 0.0f, 1.0f, 0.0f);
    if (gp->fgm.idDataNum > 0) {
        graudio_PlayFgmEntryId(&gp->fgm, 0);
    }
    gp->damage_cb = grYakuBreakIcicle_DamageCb;
}

s32 grYakuBreakIcicle_CollFunc(HSD_GObj* gobj, MpColl* mcp, GrColl* coll, s32 face, Vec3* pos) {
    GroundYaku* gp = gobj->user_data;
    GroundYakuBreakIcicleParam* d = gp->data->param.breakIcicle;
    GrGlobal* g;

    if (mpIsTouchingJoint(mcp, coll, gp->lc.breakIcicle.coll_joint)) {
        return 0;
    }
    if (gp->lc.breakIcicle.var_hit_once || gryakubreakcommon_TestDamageFalloffThreshold(d->falloff, mcp, coll, face, pos)) {
        g = grGlobalP;
        Start(gobj, &mcp->vel, g);
        return 1;
    }
    if (d->hit_motion != -1) {
        Wait(gobj);
    }
    return 0;
}

void grYakuBreakIcicle_DamageCb(HSD_GObj* gobj, HitDamage* damage)
{
    GrGlobal* g;

    switch (damage->kind) {
    case 0:
    case 1:
    case 2:
    case 3:
    case 6:
    case 7:
        if (lbEqZeroVec(damage->attack_vector)) {
            __assert("gryakubreakicicle.c", 0x14F, "!lbEqZeroVec(damage->attack_vector)");
        }
        g = grGlobalP;
        Start(gobj, &damage->attack_vector, g);
        break;
    }
}
