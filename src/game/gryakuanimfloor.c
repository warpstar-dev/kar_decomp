#include "types.h"
#include "game/gryakuanimfloor.h"
#include "game/gryaku.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/debug.h"
#include "game/grglobal.h"
#include "game/grwork.h"
#include "game/grcoll.h"
#include "game/gryakuaudio.h"
#include "game/graudio.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "game/lbairride.h"
#include "game/gryakurecoveryzone.h"

void grYakuAnimFloor_Create(void* gobj, s32 data_kind) {
    grYakuAnimFloor_Init(grYakuCreate(0x36, data_kind), gobj);
}

/* gryakuanimfloor.c kind 54 init */

/* the kind's state rows and its GroundYakuFuncs (grYakuFuncTable[kind] points here) */
GroundYakuStateFuncs grYakuAnimFloor_StateTable[] = {
    { { grYakuAnimFloorIdle_Anim, NULL, NULL, NULL } },
    { { fn_grYakuAnimFloorMove_Anim, NULL, NULL, NULL } },
    { { fn_grYakuAnimFloorHold_Anim, NULL, NULL, NULL } },
    { { grYakuAnimFloorReturn_Anim, NULL, NULL, NULL } },
};

/* kind 54 */
GroundYakuFuncs grYakuAnimFloor_Funcs = { grYakuAnimFloor_StateTable, NULL, NULL, NULL, NULL };

void grYakuAnimFloor_Init(HSD_GObj* gobj, HSD_GObj* ground) {
    GroundYaku* u = gobj->user_data;
    GrGlobal* o = (GrGlobal*)ground->user_data;
    GroundYakuAnimFloorParam* d = u->data->param.animFloor;
    GrCollZone* zone;

    u->lc.animFloor.coll_joint = grcoll_FindJoint(&grGlobalP->coll, o->partsAll.parts[d->joint_index].jobj);
    u->lc.animFloor.coll_joint->param = u->gobj;
    if (d->zone_joint != -1) {
        zone = grcoll_FindZone(&grGlobalP->coll, o->partsAll.parts[d->zone_joint].jobj, 0);
        if (zone->voidPtr == NULL) {
            __assert("gryakuanimfloor.c", 0x50, "zone->voidPtr");
        }
        u->lc.animFloor.contact_owner = zone->voidPtr;
    } else {
        u->lc.animFloor.contact_owner = NULL;
    }
    u->lc.animFloor.trigger = 0;
    if (u->data->fgm_param != NULL) {
        gryakuaudio_ConfigureFgmEmitterFromJoint(gobj, d->joint_index, 0);
    }
    grYakuAnimFloorIdle_Enter(gobj);
}

void grYakuAnimFloorIdle_Enter(HSD_GObj* gobj) {
    GroundYaku* u = gobj->user_data;
    GroundYakuAnimFloorParam* d = u->data->param.animFloor;

    if (u->fgm.idDataNum > 0) {
        graudio_StopActiveFgmSlot(&u->fgm);
    }
    Gr_StateChange(u, 0, d->motions, d->joint_index, 0, 0.0f, 0.0f, 0.0f);
}

void grYakuAnimFloorIdle_Anim(HSD_GObj* gobj)
{
    GroundYakuAnimFloorParam* in;
    HSD_AObj* aobj;
    GroundYaku* obj = gobj->user_data;
    GroundYaku* o2;
    f32 f;

    if (obj->lc.animFloor.trigger) {
        GrGlobal* gp = grGlobalP;
        in = obj->data->param.animFloor;
        if (obj->state == 0) {
            f = 0.0f;
        } else {
            aobj = gp->partsAll.parts[in->joint_index].jobj->aobj;
            if (aobj == NULL) {
                __assert("gryakuanimfloor.c", 0x8D, "aobj");
            }
            if (obj->state == 2) {
                f = aobj->curr_frame;
            } else {
                f = aobj->end_frame - aobj->curr_frame;
                f = f < 0.0f ? 0.0f : f;
            }
        }
        if (obj->fgm.idDataNum > 0) {
            graudio_PlayFgmEntryId(&obj->fgm, 0);
        }
        Gr_StateChange(obj, 1, in->motions, in->joint_index, 0, f, in->var_rate, 0.0f);
    }
    o2 = gobj->user_data;
    in = o2->data->param.animFloor;
    o2->lc.animFloor.trigger = 0;
    if (o2->data->fgm_param != NULL) {
        gryakuaudio_ConfigureFgmEmitterFromJoint(gobj, in->joint_index, 0);
    }
}

#define startLoop startLoop_80102F5C

static inline void startLoop(HSD_GObj* gobj)
{
    HSD_AObj* aobj;
    GroundYaku* obj = gobj->user_data;
    GroundYakuAnimFloorParam* in = obj->data->param.animFloor;
    f32 f;
    f32 d;
    aobj = grGlobalP->partsAll.parts[in->joint_index].jobj->aobj;
    if (aobj == NULL) {
        __assert("gryakuanimfloor.c", 0xD3, "aobj");
    }
    d = aobj->end_frame - aobj->curr_frame;
    f = 0.0f;
    if (d < f) {
        f = 0.0f;
    } else {
        f = d;
    }
    if (obj->fgm.idDataNum > 0) {
        graudio_StopActiveFgmSlot(&obj->fgm);
    }
    Gr_StateChange(obj, 3, in->var_return_motion, in->joint_index, 0, f, in->var_return_rate, 0.0f);
}

static inline void startOnce(HSD_GObj* gobj)
{
    GroundYaku* obj;
    GroundYakuAnimFloorParam* in;
    HSD_AObj* aobj;
    f32 f;
    obj = gobj->user_data;
    in = obj->data->param.animFloor;
    aobj = grGlobalP->partsAll.parts[in->joint_index].jobj->aobj;
    if (aobj == NULL) {
        __assert("gryakuanimfloor.c", 0xB5, "aobj");
    }
    f = aobj->curr_frame;
    if (obj->fgm.idDataNum > 0) {
        graudio_StopActiveFgmSlot(&obj->fgm);
    }
    Gr_StateChange(obj, 2, in->motions, in->joint_index, 0, f, 0.0f, 0.0f);
}

void fn_grYakuAnimFloorMove_Anim(HSD_GObj* gobj)
{
    GroundYaku* obj = gobj->user_data;
    GrGlobal* gp = grGlobalP;
    GroundYakuAnimFloorParam* in = obj->data->param.animFloor;
    GroundYaku* o2;

    if (!obj->lc.animFloor.trigger) {
        if (obj->lc.animFloor.contact_owner != NULL) {
            if (grYakuContactZone_IsTouched(obj->lc.animFloor.contact_owner) == 0) {
                startLoop(gobj);
            } else {
                startOnce(gobj);
            }
        } else {
            startLoop(gobj);
        }
    }
    if (JObj_IsAnimPlaying(gp->partsAll.parts[in->joint_index].jobj) == 0 && obj->fgm.idDataNum > 0) {
        graudio_StopActiveFgmSlot(&obj->fgm);
    }
    o2 = gobj->user_data;
    in = o2->data->param.animFloor;
    o2->lc.animFloor.trigger = 0;
    if (o2->data->fgm_param != NULL) {
        gryakuaudio_ConfigureFgmEmitterFromJoint(gobj, in->joint_index, 0);
    }
}

#undef startLoop

static inline void startLoop(HSD_GObj* gobj)
{
    GroundYaku* obj;
    GroundYakuAnimFloorParam* in;
    HSD_AObj* aobj;
    f32 f;
    f32 d;
    obj = gobj->user_data;
    in = obj->data->param.animFloor;
    aobj = grGlobalP->partsAll.parts[in->joint_index].jobj->aobj;
    if (aobj == NULL) {
        __assert("gryakuanimfloor.c", 0xD3, "aobj");
    }
    d = aobj->end_frame - aobj->curr_frame;
    f = 0.0f;
    if (d < f) {
        f = 0.0f;
    } else {
        f = d;
    }
    if (obj->fgm.idDataNum > 0) {
        graudio_StopActiveFgmSlot(&obj->fgm);
    }
    Gr_StateChange(obj, 3, in->var_return_motion, in->joint_index, 0, f, in->var_return_rate, 0.0f);
}

static inline void startMain(HSD_GObj* gobj)
{
    HSD_AObj* a;
    GroundYakuAnimFloorParam* in;
    GroundYaku* obj = gobj->user_data;
    GrGlobal* gp = grGlobalP;
    f32 f;

    in = obj->data->param.animFloor;
    if (obj->state == 0) {
        f = 0.0f;
    } else {
        a = gp->partsAll.parts[in->joint_index].jobj->aobj;
        if (a == NULL) {
            __assert("gryakuanimfloor.c", 0x8D, "aobj");
        }
        if (obj->state == 2) {
            f = a->curr_frame;
        } else {
            f32 d = a->end_frame - a->curr_frame;
            f = 0.0f;
            if (d < f) {
                f = 0.0f;
            } else {
                f = d;
            }
        }
    }
    if (obj->fgm.idDataNum > 0) {
        graudio_PlayFgmEntryId(&obj->fgm, 0);
    }
    Gr_StateChange(obj, 1, in->motions, in->joint_index, 0, f, in->var_rate, 0.0f);
}

static inline void finish(HSD_GObj* gobj)
{
    GroundYaku* o2 = gobj->user_data;
    GroundYakuAnimFloorParam* in = o2->data->param.animFloor;
    o2->lc.animFloor.trigger = 0;
    if (o2->data->fgm_param != NULL) {
        gryakuaudio_ConfigureFgmEmitterFromJoint(gobj, in->joint_index, 0);
    }
}

void fn_grYakuAnimFloorHold_Anim(HSD_GObj* gobj)
{
    if (((GroundYaku*)gobj->user_data)->lc.animFloor.trigger) {
        startMain(gobj);
    } else if (((GroundYaku*)gobj->user_data)->lc.animFloor.contact_owner != NULL) {
        if (grYakuContactZone_IsTouched(((GroundYaku*)gobj->user_data)->lc.animFloor.contact_owner) == 0) {
            startLoop(gobj);
        }
    } else {
        startLoop(gobj);
    }
    finish(gobj);
}

void grYakuAnimFloorReturn_Anim(HSD_GObj* gobj)
{
    HSD_AObj* a;
    GrGlobal* gp = grGlobalP;
    GroundYaku* obj = gobj->user_data;
    f32 f;
    GroundYakuAnimFloorParam* in = obj->data->param.animFloor;

    if (obj->lc.animFloor.trigger) {
        if (obj->state == 0) {
            f = 0.0f;
        } else {
            a = gp->partsAll.parts[in->joint_index].jobj->aobj;
            if (a == NULL) {
                __assert("gryakuanimfloor.c", 0x8D, "aobj");
            }
            if (obj->state == 2) {
                f = a->curr_frame;
            } else {
                f = a->end_frame - a->curr_frame;
                f = f < 0.0f ? 0.0f : f;
            }
        }
        if (obj->fgm.idDataNum > 0) {
            graudio_PlayFgmEntryId(&obj->fgm, 0);
        }
        Gr_StateChange(obj, 1, in->motions, in->joint_index, 0, f, in->var_rate, 0.0f);
    }
    if (JObj_IsAnimPlaying(gp->partsAll.parts[in->joint_index].jobj) == 0) {
        grYakuAnimFloorIdle_Enter(gobj);
    }
    finish(gobj);
}

void gryakuanimfloor_SetExternalTriggerFlag(HSD_GObj* gobj)
{
    if (gobj != NULL) {
        ((GroundYaku*)gobj->user_data)->lc.animFloor.trigger = 1;
    }
}
