#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/debug.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/memory.h"
#include "game/grglobal.h"
#include "game/grcoursespline.h"
#include "game/granim.h"
#include "game/gryakuanim.h"
#include "game/grwork.h"
#include "game/graudio.h"
#include "game/gryaku.h"
#include "game/grcoll.h"
#include "game/grrangespline.h"
#include "game/gryakuinvisibleball.h"
#include "game/lbairride.h"
#include "game/gryakugondola.h"
#include "game/gryakuaudio.h"
#include "game/grswitch.h"
#include "game/ground.h"
#include "game/gryakurisingcube.h"

/* The rising cube */

void grYakuRisingCubeRise_Anim(HSD_GObj* gobj);
void grYakuRisingCubeLower_Anim(HSD_GObj* gobj);
void grYakuRisingCube_Free(HSD_GObj* gobj);
void grYakuRisingCubeCtrl_Anim(HSD_GObj* gobj);
void grYakuRisingCubeIdle_Enter(HSD_GObj* gobj);
void grYakuRisingCubeRise_Enter(HSD_GObj* gobj);
void grYakuRisingCubePeak_Enter(HSD_GObj* gobj);
void grYakuRisingCubeLower_Enter(HSD_GObj* gobj);

GroundYakuStateFuncs grYakuRisingCube_StateTable[] = {
    { { NULL, NULL, NULL, NULL } },
    { { grYakuRisingCubeRise_Anim, NULL, NULL, NULL } },
    { { NULL, NULL, NULL, NULL } },
    { { grYakuRisingCubeLower_Anim, NULL, NULL, NULL } },
};

GroundYakuFuncs grYakuRisingCube_Funcs = { grYakuRisingCube_StateTable, NULL, grYakuRisingCube_Free, NULL, NULL };

GroundYakuStateFuncs grYakuRisingCubeCtrl_StateTable[] = {
    { { grYakuRisingCubeCtrl_Anim, NULL, NULL, NULL } },
};

GroundYakuFuncs grYakuRisingCubeCtrl_Funcs = { grYakuRisingCubeCtrl_StateTable, NULL, NULL, NULL, NULL };

/* [var_init_kind]: the state a cube starts in */
void (*var_grYakuRisingCubeInitFuncs[])(HSD_GObj*) = {
    grYakuRisingCubeIdle_Enter,
    grYakuRisingCubeRise_Enter,
    grYakuRisingCubePeak_Enter,
    grYakuRisingCubeLower_Enter,
};

void grYakuRisingCube_Create(struct HSD_GObj* ground, s32 data_kind) {
    grYakuRisingCube_Init(grYakuCreate(0x2C, data_kind), ground);
}

void grYakuRisingCube_Init(HSD_GObj* gobj, HSD_GObj* ground) {
    GrGlobal* o;
    GroundYaku* u;
    GroundYakuRisingCubeParam* d;
    s32 i;
    o = ground->user_data;
    u = gobj->user_data;
    d = u->data->param.risingCube;
    u->lc.risingCube.coll_joints = HSD_Alloc(d->partNum * 4);
    for (i = 0; i < d->partNum; i++) {
        u->lc.risingCube.coll_joints[i] = grcoll_FindJoint(&grGlobalP->coll, o->partsAll.parts[d->parts[i].joint_index].jobj);
    }
    u->lc.risingCube.frame = 0;
    for (i = 0; i < d->switchZoneNum; i++) {
        grSetSwitchZoneGObj(o, gobj, d->switchZone[i]);
    }
    if (u->data->fgm_param != NULL) {
        gryakuaudio_ConfigureFgmEmitterFromJoint(gobj, d->joint_index, 0);
    }
    var_grYakuRisingCubeInitFuncs[d->var_init_kind](gobj);
}

void grYakuRisingCube_Free(HSD_GObj* gobj) {
    HSD_Free(((GroundYaku*) gobj->user_data)->lc.risingCube.coll_joints);
}

void grYakuRisingCubeIdle_Enter(HSD_GObj* gobj) {
    f32 frame;
    GroundYaku* u;
    GroundYakuRisingCubeParam* d;
    s32 i;
    GrGlobal* g;
    u = gobj->user_data;
    g = grGlobalP;
    d = u->data->param.risingCube;
    for (i = 0; i < d->partNum; i++) {
        if (d->parts[i].switch_coll != 0) {
            grcoll_SetJointColl(u->lc.risingCube.coll_joints[i], 0);
        }
    }
    if (d->down_spline != -1 && d->up_spline != -1) {
        grcoursespline_SetSplineEnabled(g, d->down_spline, 1);
        grcoursespline_SetSplineEnabled(g, d->up_spline, 0);
    }
    if (d->down_range_spline != -1 && d->up_range_spline != -1) {
        grrangespline_SetSplineEnabled(g, d->down_range_spline, 1);
        grrangespline_SetSplineEnabled(g, d->up_range_spline, 0);
    }
    graudio_StopActiveFgmSlot(&u->fgm);
    if (d->anim_index != -1) {
        if (!gryakuanim_GetTexAnimFrame(g->partsAll.parts[d->joint_index].jobj, &frame)) {
            frame = 0.0f;
        }
    }
    Gr_StateChange(u, 0, -1, d->joint_index, 0, 0.0f, 0.0f, 0.0f);
    if (d->anim_index != -1) {
        granim_StartPartTexAnim(d->joint_index, d->anim_index, 1, frame, 1.0f);
        granim_StepPartTexAnim(d->joint_index);
    }
}

static inline f32 getRemain(HSD_AObj* aobj)
{
    if (aobj == NULL) {
        __assert("gryakurisingcube.c", 0xEB, "aobj");
    }
    return aobj->end_frame - aobj->curr_frame < 0.0f ? 0.0f : aobj->end_frame - aobj->curr_frame;
}

static inline f32 getStart(GrGlobal* g, GroundYakuRisingCubeParam* d) {
    return getRemain(g->partsAll.parts[d->joint_index].jobj->aobj);
}

void grYakuRisingCubeRise_Enter(HSD_GObj* gobj) {
    f32 frame;
    f32 start;
    GrGlobal* g;
    GroundYaku* u;
    GroundYakuRisingCubeParam* d;
    g = grGlobalP;
    u = gobj->user_data;
    d = u->data->param.risingCube;
    if (u->state == 0) {
        start = 0.0f;
    } else {
        start = getStart(g, d);
    }
    if (d->down_spline != -1 && d->up_spline != -1) {
        grcoursespline_SetSplineEnabled(g, d->down_spline, 0);
        grcoursespline_SetSplineEnabled(g, d->up_spline, 1);
    }
    if (d->down_range_spline != -1 && d->up_range_spline != -1) {
        grrangespline_SetSplineEnabled(g, d->down_range_spline, 0);
        grrangespline_SetSplineEnabled(g, d->up_range_spline, 1);
    }
    u->lc.risingCube.frame = 0;
    gryakurisingcube_SetIndexedCollisionTargets(gobj, u->lc.risingCube.frame, 1);
    if (u->fgm.idDataNum > 0) {
        graudio_PlayFgmEntryId(&u->fgm, 0);
    }
    if (d->anim_index != -1) {
        if (!gryakuanim_GetTexAnimFrame(g->partsAll.parts[d->joint_index].jobj, &frame)) {
            frame = 0.0f;
        }
    }
    Gr_StateChange(u, 1, d->rise_motion, d->joint_index, 0, start, 1.0f, 0.0f);
    if (d->anim_index != -1) {
        granim_StartPartTexAnim(d->joint_index, d->anim_index, 1, frame, 1.0f);
        granim_StepPartTexAnim(d->joint_index);
    }
}

void grYakuRisingCubePeak_Enter(HSD_GObj* gobj) {
    f32 frame;
    GrGlobal* g;
    GroundYaku* u;
    GroundYakuRisingCubeParam* d;
    u = gobj->user_data;
    g = grGlobalP;
    d = u->data->param.risingCube;
    if (d->down_spline != -1 && d->up_spline != -1) {
        grcoursespline_SetSplineEnabled(g, d->down_spline, 0);
        grcoursespline_SetSplineEnabled(g, d->up_spline, 1);
    }
    if (d->down_range_spline != -1 && d->up_range_spline != -1) {
        grrangespline_SetSplineEnabled(g, d->down_range_spline, 0);
        grrangespline_SetSplineEnabled(g, d->up_range_spline, 1);
    }
    if (d->anim_index != -1) {
        if (!gryakuanim_GetTexAnimFrame(g->partsAll.parts[d->joint_index].jobj, &frame)) {
            frame = 0.0f;
        }
    }
    Gr_StateChange(u, 2, d->peak_motion, d->joint_index, 0, 0.0f, 1.0f, 0.0f);
    if (d->anim_index != -1) {
        granim_StartPartTexAnim(d->joint_index, d->anim_index, 1, frame, 1.0f);
        granim_StepPartTexAnim(d->joint_index);
    }
}

void grYakuRisingCubeLower_Enter(HSD_GObj* gobj)
{
    GrGlobal* g;
    HSD_AObj* aobj;
    GroundYaku* d;
    GroundYakuRisingCubeParam* info;
    f32 v;
    f32 tmp;

    d = gobj->user_data;
    g = grGlobalP;
    info = d->data->param.risingCube;

    if (d->state == 2) {
        v = 0.0f;
    } else {
        aobj = g->partsAll.parts[info->joint_index].jobj->aobj;
        if (aobj == NULL) {
            __assert("gryakurisingcube.c", 0x150, "aobj");
        }
        v = aobj->end_frame - aobj->curr_frame < 0.0f ? 0.0f : aobj->end_frame - aobj->curr_frame;
    }
    if (d->fgm.idDataNum > 1) {
        graudio_PlayFgmEntryId(&d->fgm, 1);
    }
    d->lc.risingCube.frame = 0;
    if (info->anim_index != -1) {
        if (gryakuanim_GetTexAnimFrame(g->partsAll.parts[info->joint_index].jobj, &tmp) == 0) {
            tmp = 0.0f;
        }
    }
    Gr_StateChange(d, 3, info->lower_motion, info->joint_index, 0, v, 1.0f, 0.0f);
    if (info->anim_index != -1) {
        granim_StartPartTexAnim(info->joint_index, info->anim_index, 1, tmp, 1.0f);
        granim_StepPartTexAnim(info->joint_index);
    }
}

void grYakuRisingCubeRise_Anim(HSD_GObj* gobj) {
    GroundYaku* u;
    GrGlobal* g;
    GroundYakuRisingCubeParam* d;
    u = gobj->user_data;
    g = grGlobalP;
    d = u->data->param.risingCube;
    u->lc.risingCube.frame++;
    gryakurisingcube_SetIndexedCollisionTargets(gobj, u->lc.risingCube.frame, 1);
    if (!JObj_IsAnimPlaying(g->partsAll.parts[d->joint_index].jobj)) {
        graudio_StopActiveFgmSlot(&u->fgm);
        grYakuRisingCubePeak_Enter(gobj);
    }
}

void grYakuRisingCubeLower_Anim(HSD_GObj* gobj)
{
    GroundYaku* gp;
    GroundYakuRisingCubeParam* prm;
    GrGlobal* g;

    g = grGetGlobalP();
    gp = gobj->user_data;
    prm = gp->data->param.risingCube;
    gp->lc.risingCube.frame++;
    gryakurisingcube_SetIndexedCollisionTargets(gobj, gp->lc.risingCube.frame, 0);
    if (JObj_IsAnimPlaying(g->partsAll.parts[prm->joint_index].jobj) == 0) {
        grYakuRisingCubeIdle_Enter(gobj);
    }
}

void gryakurisingcube_SetIndexedCollisionTargets(HSD_GObj* gobj, s32 frame, s32 on) {
    GroundYaku* u;
    GroundYakuRisingCubeParam* d;
    s32 i;
    s32 v;
    u = gobj->user_data;
    d = u->data->param.risingCube;
    for (i = 0; i < d->partNum; i++) {
        if (on) {
            v = d->parts[i].rise_frame;
        } else {
            v = d->parts[i].lower_frame;
        }
        if (d->parts[i].switch_coll != 0 && frame == v) {
            grcoll_SetJointColl(u->lc.risingCube.coll_joints[i], on);
        }
    }
}

/* risingCubeEnd is grYakuRisingCubeLower_Enter once more, for grYakuRisingCube_Trigger and grYakuRisingCube_Advance:
 * written as a copy because a call to the function itself compiles to other registers there. */

static inline f32 getRemainEnd(HSD_AObj* t)
{
    if (t == NULL) {
        __assert("gryakurisingcube.c", 0x150, "aobj");
    }
    return t->end_frame - t->curr_frame < 0.0f ? 0.0f : t->end_frame - t->curr_frame;
}

static inline void risingCubeEnd(HSD_GObj* gobj, GrGlobal* g)
{
    GroundYaku* d;
    GroundYakuRisingCubeParam* info;
    f32 v;
    f32 tmp;

    d = gobj->user_data;
    info = d->data->param.risingCube;

    if (d->state == 2) {
        v = 0.0f;
    } else {
        v = getRemainEnd(g->partsAll.parts[info->joint_index].jobj->aobj);
    }
    if (d->fgm.idDataNum > 1) {
        graudio_PlayFgmEntryId(&d->fgm, 1);
    }
    d->lc.risingCube.frame = 0;
    if (info->anim_index != -1) {
        if (gryakuanim_GetTexAnimFrame(g->partsAll.parts[info->joint_index].jobj, &tmp) == 0) {
            tmp = 0.0f;
        }
    }
    Gr_StateChange(d, 3, info->lower_motion, info->joint_index, 0, v, 1.0f, 0.0f);
    if (info->anim_index != -1) {
        granim_StartPartTexAnim(info->joint_index, info->anim_index, 1, tmp, 1.0f);
        granim_StepPartTexAnim(info->joint_index);
    }
}

void grYakuRisingCube_Trigger(HSD_GObj* gobj) {
    GrGlobal* g;
    GroundYaku* u = gobj->user_data;

    switch (u->state) {
    case 0:
    case 3:
        grYakuRisingCubeRise_Enter(gobj);
        break;
    case 1:
    case 2:
        g = grGlobalP;
        risingCubeEnd(gobj, g);
        break;
    }
}

s32 grYakuRisingCube_Advance(HSD_GObj* gobj) {
    GrGlobal* g;
    GroundYaku* u = gobj->user_data;
    switch (u->state) {
    case 0:
        grYakuRisingCubeRise_Enter(gobj);
        return 1;
    case 2:
        g = grGlobalP;
        risingCubeEnd(gobj, g);
        return 3;
    }
    return -1;
}

s32 grYakuRisingCube_IsUp(HSD_GObj* gobj) {
    switch (((GroundYaku*) gobj->user_data)->state) {
    case 1:
    case 2:
        return 1;
    }
    return 0;
}

void grYakuRisingCubeCtrl_Create(struct HSD_GObj* ground, s32 data_kind) {
    grYakuRisingCubeCtrl_Init(grYakuCreate(0x2D, data_kind), ground);
}

void grYakuRisingCubeCtrl_Init(HSD_GObj* gobj, HSD_GObj* ground) {
    GrGlobal* o;
    GroundYaku* u;
    GroundYakuRisingCubeCtrlParam* param;
    s32 i;
    u = gobj->user_data;
    o = ground->user_data;
    param = u->data->param.risingCubeCtrl;
    if (param->upTargetNum > GrYakuRisingCubeCtrl_GObjNumMax) {
        __assert("gryakurisingcube.c", 0x23E, "param->upTargetNum <= GrYakuRisingCubeCtrl_GObjNumMax");
    }
    if (param->downTargetNum > GrYakuRisingCubeCtrl_GObjNumMax) {
        __assert("gryakurisingcube.c", 0x23F, "param->downTargetNum <= GrYakuRisingCubeCtrl_GObjNumMax");
    }
    for (i = 0; i < GrYakuRisingCubeCtrl_GObjNumMax; i++) {
        u->lc.risingCubeCtrl.upTarget[i] = NULL;
        if (i < param->upTargetNum) {
            u->lc.risingCubeCtrl.upTarget[i] = grGetYakuGObj(param->upTarget[i]);
        }
    }
    for (i = 0; i < GrYakuRisingCubeCtrl_GObjNumMax; i++) {
        u->lc.risingCubeCtrl.downTarget[i] = NULL;
        if (i < param->downTargetNum) {
            u->lc.risingCubeCtrl.downTarget[i] = grGetYakuGObj(param->downTarget[i]);
        }
    }
    u->lc.risingCubeCtrl.up_fgm = 0;
    u->lc.risingCubeCtrl.up_fgm_num = 0;
    u->lc.risingCubeCtrl.down_fgm = 0;
    u->lc.risingCubeCtrl.down_fgm_num = 0;
    u->lc.risingCubeCtrl.frame = 0;
    for (i = 0; i < param->switchZoneNum; i++) {
        grSetSwitchZoneGObj(o, gobj, param->switchZone[i]);
    }
    if (u->data->fgm_param != NULL) {
        gryakuaudio_ConfigureFgmEmitterFromJoint(gobj, -1, 0);
    }
    grYakuRisingCubeCtrl_Enter(gobj);
}

void grYakuRisingCubeCtrl_Enter(HSD_GObj* gobj) {
    Gr_StateChange(gobj->user_data, 0, -1, -1, 0, 0.0f, 0.0f, 0.0f);
}

void grYakuRisingCubeCtrl_Anim(HSD_GObj* gobj) {
    GroundYaku* u = gobj->user_data;
    if (u->lc.risingCubeCtrl.frame < 600) {
        u->lc.risingCubeCtrl.frame++;
    }
    grYakuRisingCubeCtrl_PlayFgm(gobj);
}

void grYakuRisingCubeCtrl_PlayFgm(HSD_GObj* gobj) {
    GroundYaku* u = gobj->user_data;
    s32 i;
    if (u->lc.risingCubeCtrl.up_fgm != NULL) {
        for (i = 0; i < u->lc.risingCubeCtrl.up_fgm_num; i++) {
            if (u->lc.risingCubeCtrl.frame == u->lc.risingCubeCtrl.up_fgm[i].frame) {
                graudio_PlayFgmEntryId(&u->fgm, u->lc.risingCubeCtrl.up_fgm[i].id);
            }
        }
    }
    if (u->lc.risingCubeCtrl.down_fgm != NULL) {
        for (i = 0; i < u->lc.risingCubeCtrl.down_fgm_num; i++) {
            if (u->lc.risingCubeCtrl.frame == u->lc.risingCubeCtrl.down_fgm[i].frame) {
                graudio_PlayFgmEntryId(&u->fgm, u->lc.risingCubeCtrl.down_fgm[i].id);
            }
        }
    }
}

void grYakuRisingCubeCtrl_Trigger(HSD_GObj* gobj) {
    GroundYaku* u = gobj->user_data;
    GroundYakuRisingCubeCtrlParam* d = u->data->param.risingCubeCtrl;
    s32 i;
    for (i = 0; i < d->upTargetNum; i++) {
        switch (grYakuRisingCube_Advance(u->lc.risingCubeCtrl.upTarget[i])) {
        case 1:
            if (u->lc.risingCubeCtrl.up_fgm != d->up_fgm) {
                u->lc.risingCubeCtrl.up_fgm = d->up_fgm;
                u->lc.risingCubeCtrl.up_fgm_num = d->up_fgm_num;
            }
            break;
        case 3:
            if (u->lc.risingCubeCtrl.up_fgm != d->up_lower_fgm) {
                u->lc.risingCubeCtrl.up_fgm = d->up_lower_fgm;
                u->lc.risingCubeCtrl.up_fgm_num = d->up_lower_fgm_num;
            }
            break;
        default:
            u->lc.risingCubeCtrl.up_fgm = NULL;
            u->lc.risingCubeCtrl.up_fgm_num = 0;
            break;
        }
    }
    for (i = 0; i < d->downTargetNum; i++) {
        s32 r = grYakuRisingCube_Advance(u->lc.risingCubeCtrl.downTarget[i]);
        if (u->lc.risingCubeCtrl.down_fgm == NULL) {
            switch (r) {
            case 1:
                if (u->lc.risingCubeCtrl.down_fgm != d->down_fgm) {
                    u->lc.risingCubeCtrl.down_fgm = d->down_fgm;
                    u->lc.risingCubeCtrl.down_fgm_num = d->down_fgm_num;
                }
                break;
            case 3:
                if (u->lc.risingCubeCtrl.down_fgm = d->down_lower_fgm) {
                    u->lc.risingCubeCtrl.down_fgm = d->down_lower_fgm;
                    u->lc.risingCubeCtrl.down_fgm_num = d->down_lower_fgm_num;
                }
                break;
            default:
                u->lc.risingCubeCtrl.down_fgm = NULL;
                u->lc.risingCubeCtrl.down_fgm_num = 0;
                break;
            }
        }
    }
    u->lc.risingCubeCtrl.frame = 0;
    grYakuRisingCubeCtrl_PlayFgm(gobj);
}

s32 grYakuRisingCubeCtrl_IsUp(HSD_GObj* gobj) {
    GroundYaku* u = gobj->user_data;
    GroundYakuRisingCubeCtrlParam* d = u->data->param.risingCubeCtrl;
    s32 count = 0;
    s32 i;
    for (i = 0; i < d->upTargetNum; i++) {
        if (grYakuRisingCube_IsUp(u->lc.risingCubeCtrl.upTarget[i])) {
            count++;
        } else {
            count--;
        }
    }
    for (i = 0; i < d->downTargetNum; i++) {
        if (grYakuRisingCube_IsUp(u->lc.risingCubeCtrl.downTarget[i])) {
            count++;
        } else {
            count--;
        }
    }
    return count > 0;
}
