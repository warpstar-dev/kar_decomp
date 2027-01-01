#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/gryaku.h"
#include "game/gryakupushoutwall.h"
#include "game/grwork.h"
#include "sysdolphin/baselib/debug.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/lbairride.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "game/gryakuaudio.h"
#include "game/graudio.h"
#include "game/grglobal.h"
#include "game/grswitch.h"
#include "game/gryakulib.h"
#include "game/ground.h"
#include "game/gryakulighttunnel.h"

void grYakuPushOutWall_Create(HSD_GObj* ground, s32 data_kind) {
    grYakuPushOutWall_Init(grYakuCreate(0x31, data_kind), ground);
}

void grYakuPushOutWall_Init(HSD_GObj* gobj, HSD_GObj* ground) {
    GroundYaku* u = gobj->user_data;
    u->lc.pushOutWall.next_wall = NULL;
    u->lc.pushOutWall.wait = 0;
    u->lc.pushOutWall.next_delay = 0;
    u->lc.pushOutWall.var_push_request = 0;
    grYakuPushOutWallIdle_Enter(gobj);
}

/* the kind's state rows and its GroundYakuFuncs (grYakuFuncTable[kind] points here) */
GroundYakuStateFuncs grYakuPushOutWall_StateTable[] = {
    { { grYakuPushOutWallWait_Anim, NULL, NULL, NULL } },
    { { grYakuPushOutWallReturn_Anim, NULL, NULL, NULL } },
    { { grYakuPushOutWallIdle_Anim, NULL, NULL, NULL } },
    { { grYakuPushOutWallPush_Anim, NULL, NULL, NULL } },
};

/* kind 49 */
GroundYakuFuncs grYakuPushOutWall_Funcs = { grYakuPushOutWall_StateTable, NULL, NULL, NULL, NULL };

GroundYakuStateFuncs grYakuPushOutWallCtrl_StateTable[] = {
    { { grYakuPushOutWallCtrl_Anim, NULL, NULL, NULL } },
};

/* kind 50 */
GroundYakuFuncs grYakuPushOutWallCtrl_Funcs = { grYakuPushOutWallCtrl_StateTable, NULL, NULL, NULL, NULL };

void grYakuPushOutWallIdle_Enter(HSD_GObj* gobj) {
    GroundYaku* u = gobj->user_data;
    Gr_StateChange(u, 2, -1, u->data->param.pushOutWall->joint_index, 0, 0.0f, 0.0f, 0.0f);
}

/* a real function (its assert line 0xA6 heads the strings, before the ground.h inline's); every call is inlined and the
 * linker strips the body */
static HSD_AObj* getParams(GrGlobal* g, s32 idx) {
    HSD_AObj* aobj = g->partsAll.parts[idx].jobj->aobj;
    if (aobj == NULL) {
        __assert("gryakupushoutwall.c", 0xA6, "aobj");
    }
    return aobj;
}

static inline void setAnim3(HSD_GObj* gobj) {
    GroundYaku* u = gobj->user_data;
    GrGlobal* g = grGlobalP;
    GroundYakuPushOutWallParam* d = u->data->param.pushOutWall;
    f32 f;
    if (u->state == 2) {
        f = 0.0f;
    } else {
        HSD_AObj* p = getParams(g, d->joint_index);
        f = p->end_frame - p->curr_frame < 0.0f ? 0.0f : p->end_frame - p->curr_frame;
    }
    u->lc.pushOutWall.next_delay = d->next_delay;
    Gr_StateChange(u, 3, d->var_push_motion, d->joint_index, 0, f, d->params->var_push_rate, 0.0f);
}

static inline void setAnim1(HSD_GObj* gobj) {
    GroundYaku* u = gobj->user_data;
    GroundYakuPushOutWallParam* d = u->data->param.pushOutWall;
    Gr_StateChange(u, 1, d->var_return_motion, d->joint_index, 0, 0.0f, d->params->var_return_rate, 0.0f);
}

void grYakuPushOutWallWait_Anim(HSD_GObj* gobj) {
    GroundYaku* u = gobj->user_data;
    s32 idx = u->data->param.pushOutWall->next_wall;
    if (idx >= 0 && u->lc.pushOutWall.next_wall == NULL) {
        u->lc.pushOutWall.next_wall = grGetYakuGObj(idx);
    }
    if (u->lc.pushOutWall.next_delay > 0) {
        u->lc.pushOutWall.next_delay--;
        if (u->lc.pushOutWall.next_delay <= 0 && u->lc.pushOutWall.next_wall != NULL) {
            grYakuPushOutWall_Trigger(u->lc.pushOutWall.next_wall);
        }
    }
    if (u->lc.pushOutWall.var_push_request) {
        u->lc.pushOutWall.var_push_request = 0;
        setAnim3(gobj);
    }
    u->lc.pushOutWall.wait--;
    if (u->lc.pushOutWall.wait <= 0) {
        setAnim1(gobj);
    }
}

void grYakuPushOutWallReturn_Anim(HSD_GObj* gobj) {
    GrGlobal* g = grGlobalP;
    GroundYaku* u = gobj->user_data;
    GroundYakuPushOutWallParam* d = u->data->param.pushOutWall;
    s32 idx = d->next_wall;
    if (idx >= 0 && u->lc.pushOutWall.next_wall == NULL) {
        u->lc.pushOutWall.next_wall = grGetYakuGObj(idx);
    }
    if (u->lc.pushOutWall.next_delay > 0) {
        u->lc.pushOutWall.next_delay--;
        if (u->lc.pushOutWall.next_delay <= 0 && u->lc.pushOutWall.next_wall != NULL) {
            grYakuPushOutWall_Trigger(u->lc.pushOutWall.next_wall);
        }
    }
    if (u->lc.pushOutWall.var_push_request) {
        u->lc.pushOutWall.var_push_request = 0;
        setAnim3(gobj);
    }
    if (JObj_IsAnimPlaying(g->partsAll.parts[d->joint_index].jobj) == 0) {
        grYakuPushOutWallIdle_Enter(gobj);
    }
}

static inline HSD_GObj* getGObjU(GroundYaku* u) { return grGetYakuGObj(u->data->param.pushOutWall->next_wall); }

static inline void setAnim0(HSD_GObj* gobj) {
    GroundYaku* u = gobj->user_data;
    GroundYakuPushOutWallParam* d = u->data->param.pushOutWall;
    u->lc.pushOutWall.wait = d->params->wait;
    Gr_StateChange(u, 0, -1, d->joint_index, 0, 0.0f, 0.0f, 0.0f);
}

static inline void upd(HSD_GObj* gobj) {
    GroundYaku* u = gobj->user_data;
    s32 idx = u->data->param.pushOutWall->next_wall;
    if (idx >= 0 && u->lc.pushOutWall.next_wall == NULL) {
        u->lc.pushOutWall.next_wall = getGObjU(u);
    }
    if (u->lc.pushOutWall.next_delay > 0) {
        u->lc.pushOutWall.next_delay--;
        if (u->lc.pushOutWall.next_delay <= 0 && u->lc.pushOutWall.next_wall != NULL) {
            grYakuPushOutWall_Trigger(u->lc.pushOutWall.next_wall);
        }
    }
    if (u->lc.pushOutWall.var_push_request) {
        u->lc.pushOutWall.var_push_request = 0;
        setAnim3(gobj);
    }
}

void grYakuPushOutWallIdle_Anim(HSD_GObj* gobj) {
    upd(gobj);
}

void grYakuPushOutWallPush_Anim(HSD_GObj* gobj) {
    GrGlobal* g = grGlobalP;
    GroundYaku* u = gobj->user_data;
    GroundYakuPushOutWallParam* d = u->data->param.pushOutWall;
    s32 idx = d->next_wall;
    if (idx >= 0 && u->lc.pushOutWall.next_wall == NULL) {
        u->lc.pushOutWall.next_wall = grGetYakuGObj(idx);
    }
    if (u->lc.pushOutWall.next_delay > 0) {
        u->lc.pushOutWall.next_delay--;
        if (u->lc.pushOutWall.next_delay <= 0 && u->lc.pushOutWall.next_wall != NULL) {
            grYakuPushOutWall_Trigger(u->lc.pushOutWall.next_wall);
        }
    }
    if (u->lc.pushOutWall.var_push_request) {
        u->lc.pushOutWall.var_push_request = 0;
        setAnim3(gobj);
    }
    if (JObj_IsAnimPlaying(g->partsAll.parts[d->joint_index].jobj) == 0) {
        setAnim0(gobj);
    }
}

void grYakuPushOutWall_Trigger(HSD_GObj* gobj) {
    GroundYaku* u = gobj->user_data;
    switch (u->state) {
    case 0:
        break;
    case 1:
    case 2:
        u->lc.pushOutWall.var_push_request = 1;
        break;
    case 3:
        break;
    }
}

void grYakuPushOutWallCtrl_Create(HSD_GObj* ground, s32 data_kind) {
    grYakuPushOutWallCtrl_Init(grYakuCreate(0x32, data_kind), ground);
}

void grYakuPushOutWallCtrl_Init(HSD_GObj* gobj, HSD_GObj* ground)
{
    GroundYaku* d;
    GrGlobal* od;
    GroundYakuPushOutWallCtrlParam* param;
    s32 i;
    s32 ok;

    d = gobj->user_data;

    od = ground->user_data;
    param = d->data->param.pushOutWallCtrl;
    for (i = 0; i < param->switchZoneNum; i++) {
        grSetSwitchZoneGObj(od, gobj, param->switchZone[i]);
    }
    ok = param->targetNum > 0 && param->targetNum <= GrYakuPushOutWallCtrl_GObjNumMax;
    if (!ok) {
        __assert("gryakupushoutwall.c", 0x196, "0 < param->targetNum && param->targetNum <= GrYakuPushOutWallCtrl_GObjNumMax");
    }
    for (i = 0; i < param->targetNum; i++) {
        d->lc.pushOutWallCtrl.target[i] = grGetYakuGObj(param->target[i]);
    }
    ok = param->endTargetNum > 0 && param->endTargetNum <= GrYakuPushOutWallCtrl_GObjNumMax;
    if (!ok) {
        __assert("gryakupushoutwall.c", 0x19C, "0 < param->endTargetNum && param->endTargetNum <= GrYakuPushOutWallCtrl_GObjNumMax");
    }
    for (i = 0; i < param->endTargetNum; i++) {
        d->lc.pushOutWallCtrl.endTarget[i] = grGetYakuGObj(param->endTarget[i]);
    }
    if (d->data->fgm_param != NULL) {
        gryakuaudio_ConfigureFgmEmitterFromJoint(gobj, -1, 0);
    }
    d->lc.pushOutWallCtrl.target_state = grYakuGetState(d->lc.pushOutWallCtrl.target[0]);
    d->lc.pushOutWallCtrl.prev_target_state = d->lc.pushOutWallCtrl.target_state;
    grYakuPushOutWallCtrl_Enter(gobj);
}

void grYakuPushOutWallCtrl_Enter(HSD_GObj* gobj) {
    Gr_StateChange(gobj->user_data, 0, -1, -1, 0, 0.0f, 0.0f, 0.0f);
}

void grYakuPushOutWallCtrl_Anim(HSD_GObj* gobj) {
    GroundYaku* u = gobj->user_data;
    GroundYakuPushOutWallCtrlParam* d = u->data->param.pushOutWallCtrl;
    s32 i;
    s32 r;
    u->lc.pushOutWallCtrl.prev_target_state = u->lc.pushOutWallCtrl.target_state;
    u->lc.pushOutWallCtrl.target_state = grYakuGetState(u->lc.pushOutWallCtrl.target[0]);
    if (u->lc.pushOutWallCtrl.target_state == 1 && u->lc.pushOutWallCtrl.prev_target_state == 0 && u->fgm.idDataNum > 0) {
        graudio_StopActiveFgmSlot(&u->fgm);
        graudio_PlayFgmEntryId(&u->fgm, 1);
    }
    for (i = 0; i < d->endTargetNum; i++) {
        r = grYakuGetState(u->lc.pushOutWallCtrl.endTarget[i]);
        if (r == 1 || r == 3) {
            break;
        }
    }
    if (i == d->endTargetNum && u->lc.pushOutWallCtrl.target_state != 1 && u->lc.pushOutWallCtrl.target_state != 3 && u->fgm.idDataNum > 0) {
        graudio_StopActiveFgmSlot(&u->fgm);
    }
}

void grYakuPushOutWallCtrl_Trigger(HSD_GObj* gobj) {
    s32 i;
    f32 f;
    GroundYakuPushOutWallParam* d;
    HSD_AObj* aobj;
    GrGlobal* g;
    GroundYaku* p;
    GroundYaku* u = gobj->user_data;
    GroundYaku* c;
    GroundYakuPushOutWallCtrlParam* h;

    i = 0;
    p = u;
    h = u->data->param.pushOutWallCtrl;
    for (; i < h->targetNum; i++) {
        c = p->lc.pushOutWallCtrl.target[0]->user_data;
        switch (c->state) {
        case 0:
        case 3:
            break;
        case 1:
        case 2:
            d = c->data->param.pushOutWall;
            g = grGlobalP;
            if (c->state == 2) {
                f = 0.0f;
            } else {
                aobj = g->partsAll.parts[d->joint_index].jobj->aobj;
                if (aobj == NULL) {
                    __assert("gryakupushoutwall.c", 0xA6, "aobj");
                }
                f = aobj->end_frame - aobj->curr_frame;
                f = (f < 0.0f) ? 0.0f : f;
            }
            c->lc.pushOutWall.next_delay = d->next_delay;
            Gr_StateChange(c, 3, d->var_push_motion, d->joint_index, 0, f, d->params->var_push_rate, 0.0f);
            break;
        }
        p = (GroundYaku*)((u8*)p + 4); /* the next lc.pushOutWallCtrl.target entry (typed target[i] colours u/p differently) */
    }
    if (u->fgm.idDataNum > 0) {
        graudio_StopActiveFgmSlot(&u->fgm);
        graudio_PlayFgmEntryId(&u->fgm, 0);
    }
}

/* gryakupushoutwall.c kind 50 (the wall controller): any wall still moving (state 1 or 2)? */
static inline s32 isActive(GroundYaku* wall) {
    switch (wall->state) {
    case 1:
    case 2:
        return 1;
    default:
        return 0;
    }
}

s32 fn_grYakuPushOutWallCtrl_IsActive(HSD_GObj* gobj) {
    GroundYaku* gyp = gobj->user_data;
    s32 i;
    for (i = 0; i < gyp->data->param.pushOutWallCtrl->targetNum; i++) {
        if (isActive(gyp->lc.pushOutWallCtrl.target[i]->user_data)) {
            return 1;
        }
    }
    return 0;
}
