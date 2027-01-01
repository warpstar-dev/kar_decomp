#include "types.h"
#include "game/gryaku.h"
#include "game/gryakupillar.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/grwork.h"
#include "sysdolphin/baselib/debug.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/jobj.h"
#include "game/grglobal.h"
#include "game/gryakuaudio.h"
#include "game/lbairride.h"
#include "game/grcoll.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/random.h"
#include "game/grswitch.h"
#include "game/gryakulib.h"
#include "game/gmglobal.h"
#include "game/ground.h"
#include "game/machine.h"

void grYakuPillar_Create(struct HSD_GObj* gobj, s32 data_kind) {
    grYakuPillar_Init(grYakuCreate(Gr_YakuKind_Pillar, data_kind), gobj);
}

void grYakuPillar_Init(HSD_GObj* gobj, HSD_GObj* ground) {
    GroundYaku* u = gobj->user_data;
    GrGlobal* o = ground->user_data;
    GroundYakuPillarParam* d = u->data->param.pillar;

    u->lc.pillar.coll_joint = grcoll_FindJoint(&grGlobalP->coll, o->partsAll.parts[d->coll_part].jobj);
    u->lc.pillar.jobj = o->partsAll.parts[d->move_part].jobj;
    u->lc.pillar.raised_y = HSD_JObjGetTranslationY(u->lc.pillar.jobj);
    u->lc.pillar.speed = d->rise_height / d->rise_frames;
    u->lc.pillar.timer = 0;
    u->lc.pillar.delay = 0;
    u->lc.pillar.triggered = 0;
    u->lc.pillar.coll_on = 1;
    u->lc.pillar.raised = 1;
    if (u->data->fgm_param != NULL) {
        gryakuaudio_ConfigureFgmEmitterFromJoint(gobj, d->joint_index, 0);
    }
    grYakuPillarIdle_Enter(gobj);
}

/* the kind's state rows and its GroundYakuFuncs (grYakuFuncTable[kind] points here) */
GroundYakuStateFuncs grYakuPillar_StateTable[] = {
    { { grYakuPillarIdle_Anim, NULL, NULL, NULL } },
    { { fn_grYakuPillarRiseStart_Anim, NULL, NULL, NULL } },
    { { grYakuPillarRise_Anim, NULL, NULL, NULL } },
    { { grYakuPillarReturn_Anim, NULL, NULL, NULL } },
};

/* kind 52 */
GroundYakuFuncs grYakuPillar_Funcs = { grYakuPillar_StateTable, NULL, NULL, NULL, NULL };

GroundYakuStateFuncs grYakuPillarCtrl_StateTable[] = {
    { { NULL, NULL, NULL, NULL } },
};

/* kind 53 */
GroundYakuFuncs grYakuPillarCtrl_Funcs = { grYakuPillarCtrl_StateTable, NULL, NULL, NULL, NULL };

void grYakuPillarIdle_Enter(HSD_GObj* gobj) {
    GroundYaku* u = gobj->user_data;
    GroundYakuPillarParam* d = u->data->param.pillar;

    if (u->lc.pillar.raised) {
        u->lc.pillar.raised = 0;
        HSD_JObjSetTranslateY(u->lc.pillar.jobj, u->lc.pillar.raised_y - d->rise_height);
    }
    u->lc.pillar.triggered = 0;
    Gr_StateChange(u, 0, -1, d->joint_index, 0, 0.0f, 0.0f, 0.0f);
}

static inline void next(HSD_GObj* gobj) {
    GroundYaku* u = gobj->user_data;
    GroundYakuPillarParam* d = u->data->param.pillar;
    u->lc.pillar.timer = d->coll_off_delay;
    Gr_StateChange(u, 1, d->var_open_motion, d->joint_index, 0, 0.0f, 1.0f, 0.0f);
}

void grYakuPillarIdle_Anim(HSD_GObj* gobj) {
    GroundYaku* u = gobj->user_data;
    if (u->lc.pillar.triggered) {
        u->lc.pillar.delay--;
        if (u->lc.pillar.delay <= 0) {
            next(gobj);
        }
    }
}

static inline void reset(HSD_GObj* gobj) {
    GroundYaku* u = gobj->user_data;
    GroundYakuPillarParam* d = u->data->param.pillar;
    u->lc.pillar.timer = 0;
    if (u->fgm.idDataNum > 0) {
        graudio_PlayFgmEntryId(&u->fgm, 0);
    }
    Gr_StateChange(u, 2, -1, d->joint_index, 0, 0.0f, 0.0f, 0.0f);
}

void fn_grYakuPillarRiseStart_Anim(HSD_GObj* gobj) {
    GroundYaku* u = gobj->user_data;
    if (!JObj_IsAnimPlaying(grGlobalP->partsAll.parts[u->data->param.pillar->joint_index].jobj)) {
        reset(gobj);
        return;
    }
    u->lc.pillar.timer--;
    if (u->lc.pillar.coll_on && u->lc.pillar.timer <= 0) {
        u->lc.pillar.coll_on = 0;
        grcoll_SetJointColl(u->lc.pillar.coll_joint, u->lc.pillar.coll_on);
    }
}

static inline void finish(HSD_GObj* gobj) {
    GroundYaku* u = gobj->user_data;
    GroundYakuPillarParam* d = u->data->param.pillar;
    u->lc.pillar.coll_on = 1;
    grcoll_SetJointColl(u->lc.pillar.coll_joint, u->lc.pillar.coll_on);
    u->lc.pillar.raised = 0;
    HSD_JObjSetTranslateY(u->lc.pillar.jobj, u->lc.pillar.raised_y - d->rise_height);
    Gr_StateChange(u, 3, d->var_return_motion, d->joint_index, 0, 0.0f, 1.0f, 0.0f);
}

void grYakuPillarRise_Anim(HSD_GObj* gobj) {
    GroundYaku* u = gobj->user_data;
    GroundYakuPillarParam* d = u->data->param.pillar;
    u->lc.pillar.timer++;
    if (u->lc.pillar.timer <= d->rise_frames) {
        HSD_JObjAddTranslationY(u->lc.pillar.jobj, u->lc.pillar.speed);
    } else if (!u->lc.pillar.raised) {
        HSD_JObjSetTranslateY(u->lc.pillar.jobj, u->lc.pillar.raised_y);
        u->lc.pillar.raised = 1;
    }
    if (u->lc.pillar.timer >= d->var_up_frames) {
        finish(gobj);
    }
}

void grYakuPillarReturn_Anim(HSD_GObj* gobj) {
    if (!JObj_IsAnimPlaying(grGlobalP->partsAll.parts[((GroundYaku*)gobj->user_data)->data->param.pillar->joint_index].jobj)) {
        grYakuPillarIdle_Enter(gobj);
    }
}

void grYakuPillarCtrl_Create(struct HSD_GObj* gobj, s32 data_kind) {
    grYakuPillarCtrl_Init(grYakuCreate(Gr_YakuKind_PillarCtrl, data_kind), gobj);
}

/* a real function (its assert line 0x145 comes second among the strings); its one call is inlined and the linker strips the
 * body */
static void fn_gryakupillar_Trigger(HSD_GObj* gobj, s32 delay) {
    GroundYaku* gyp = gobj->user_data;
    if (gyp->kind != Gr_YakuKind_Pillar) {
        __assert("gryakupillar.c", 0x145, "gyp->kind == Gr_YakuKind_Pillar");
    }
    if (!gyp->lc.pillar.triggered) {
        gyp->lc.pillar.delay = delay;
        gyp->lc.pillar.triggered = 1;
        if (gyp->lc.pillar.delay <= 0) {
            next(gobj);
        }
    }
}

void grYakuPillarCtrl_Init(HSD_GObj* gobj, HSD_GObj* ground) {
    GroundYaku* u = gobj->user_data;
    GrGlobal* o = ground->user_data;
    GroundYakuPillarCtrlParam* param = u->data->param.pillarCtrl;
    s32 i;

    for (i = 0; i < param->switchZoneNum; i++) {
        grSetSwitchZoneGObj(o, gobj, param->switchZone[i]);
    }
    if (param->targetNum > GrYakuPillarCtrl_GObjNumMax) {
        __assert("gryakupillar.c", 0x179, "param->targetNum <= GrYakuPillarCtrl_GObjNumMax");
    }
    for (i = 0; i < GrYakuPillarCtrl_GObjNumMax; i++) {
        u->lc.pillarCtrl.gobj[i] = NULL;
        if (i < param->targetNum) {
            u->lc.pillarCtrl.gobj[i] = grGetYakuGObj(param->target[i]);
        }
    }
    grYakuPillarCtrl_Enter(gobj);
}

void grYakuPillarCtrl_Enter(HSD_GObj* gobj) {
    Gr_StateChange(gobj->user_data, 0, -1, -1, 0, 0.0f, 0.0f, 0.0f);
}

void grYakuPillarCtrl_Trigger(HSD_GObj* gobj, struct HSD_GObj* vcGObj) {
    GroundYaku* gyp = gobj->user_data;
    GroundYakuPillarCtrlParam* param;
    s8 ranking;
    u32 mask;
    s32 i;

    if (gyp->kind != Gr_YakuKind_PillarCtrl) {
        __assert("gryakupillar.c", 0x1AB, "gyp->kind == Gr_YakuKind_PillarCtrl");
    }
    if (vcGObj == NULL) {
        __assert("gryakupillar.c", 0x1AC, "vcGObj != NULL");
    }
    param = gyp->data->param.pillarCtrl;
    ranking = gmGetRaceRank(MachineGObj_GetRiderPly(vcGObj));
    if (ranking >= param->fallPillarNumTableSize) {
        __assert("gryakupillar.c", 0x1B8, "ranking < param->fallPillarNumTableSize");
    }
    mask = gryakulib_RandomChooseKOfNMask(param->targetNum, param->fallPillarNumTable[ranking]);
    for (i = 0; i < param->targetNum; i++) {
        if (mask & 1) {
            fn_gryakupillar_Trigger(
gyp->lc.pillarCtrl.gobj[i], HSD_Randi(param->delay_range));
        }
        mask >>= 1;
    }
}
