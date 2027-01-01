#include "types.h"
#include "game/gryakuwhispywoods.h"
#include "game/gryaku.h"
#include "game/grwork.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/debug.h"
#include "game/grglobal.h"
#include "sysdolphin/baselib/random.h"
#include "game/grcoll.h"
#include "game/gryakuaudio.h"
#include "game/lbairride.h"
#include "game/graudio.h"
#include "game/gryakulib.h"
#include "game/gryakubreakcommon.h"
#include "game/cpdata.h"
#include "game/mpcoll.h"

/* the kind's state rows and its GroundYakuFuncs (grYakuFuncTable[kind] points here) */
GroundYakuStateFuncs grYakuWhispyWoods_StateTable[] = {
    { { grYakuWhispyWoodsIdle_Anim, NULL, NULL, NULL } },
    { { grYakuWhispyWoodsWaitEx_Anim, NULL, NULL, NULL } },
    { { grYakuWhispyWoodsDamage_Anim, NULL, NULL, NULL } },
    { { NULL, NULL, NULL, NULL } },
};

/* kind 69 */
GroundYakuFuncs grYakuWhispyWoods_Funcs = { grYakuWhispyWoods_StateTable, grYakuWhispyWoods_CollFunc, NULL, NULL, NULL };

void grYakuWhispyWoods_Create(struct HSD_GObj* ground, s32 data_kind) {
    grYakuWhispyWoods_Init(grYakuCreate(0x45, data_kind), ground);
}

void grYakuWhispyWoods_Init(HSD_GObj* gobj, HSD_GObj* ground) {
    GroundYaku* u = gobj->user_data;
    GroundYakuWhispyWoodsParam* param = u->data->param.whispyWoods;
    u->lc.whispyWoods.coll_joint = grcoll_FindJoint(&grGlobalP->coll, ((GrGlobal*)ground->user_data)->partsAll.parts[param->joint_index].jobj);
    u->lc.whispyWoods.coll_joint->param = u->gobj;
    if (!(param->edit->waitExMotionReqCountMax > param->edit->waitExMotionReqCountMin)) {
        __assert("gryakuwhispywoods.c", 0x61, "param->edit->waitExMotionReqCountMax > param->edit->waitExMotionReqCountMin");
    }
    u->lc.whispyWoods.hits_left = param->edit->hit_count;
    u->lc.whispyWoods.wait_timer = param->edit->waitExMotionReqCountMin + HSD_Randi(param->edit->waitExMotionReqCountMax - param->edit->waitExMotionReqCountMin + 1);
    if (u->data->fgm_param != 0) {
        gryakuaudio_ConfigureFgmEmitterFromJoint(gobj, param->joint_index, 0);
    }
    grYakuWhispyWoodsIdle_Enter(gobj);
}

void grYakuWhispyWoodsIdle_Enter(HSD_GObj* gobj) {
    GroundYaku* u = gobj->user_data;
    Gr_StateChange(u, 0, u->data->param.whispyWoods->idle_motion, u->data->param.whispyWoods->joint_index, 0, 0.0f, 1.0f, 0.0f);
}

static inline void startWaitExMotion(HSD_GObj* gobj) {
    GroundYaku* u = gobj->user_data;
    GroundYakuWhispyWoodsParam* d = u->data->param.whispyWoods;
    u->lc.whispyWoods.wait_timer = d->edit->waitExMotionReqCountMin + HSD_Randi(d->edit->waitExMotionReqCountMax - d->edit->waitExMotionReqCountMin + 1);
    Gr_StateChange(u, 1, d->wait_ex_motion, d->joint_index, 0, 0.0f, 1.0f, 0.0f);
}

void grYakuWhispyWoodsIdle_Anim(HSD_GObj* gobj) {
    struct HSD_JObj* jobj;
    GroundYaku* u = gobj->user_data;
    jobj = grGlobalP->partsAll.parts[u->data->param.whispyWoods->joint_index].jobj;
    if (JObj_IsAnimPlaying(jobj) == 0 && JObj_IsMatAnimPlaying(jobj) == 0) {
        u->lc.whispyWoods.wait_timer--;
        if (u->lc.whispyWoods.wait_timer <= 0) {
            startWaitExMotion(gobj);
        } else {
            grYakuWhispyWoodsIdle_Enter(gobj);
        }
    }
}

void grYakuWhispyWoodsWaitEx_Anim(HSD_GObj* gobj) {
    struct HSD_JObj* jobj = grGlobalP->partsAll.parts[((GroundYaku*) gobj->user_data)->data->param.whispyWoods->joint_index].jobj;
    if (JObj_IsAnimPlaying(jobj) == 0 && JObj_IsMatAnimPlaying(jobj) == 0) {
        grYakuWhispyWoodsIdle_Enter(gobj);
    }
}

void grYakuWhispyWoodsDamage_Anim(HSD_GObj* gobj) {
    struct HSD_JObj* jobj = grGlobalP->partsAll.parts[((GroundYaku*) gobj->user_data)->data->param.whispyWoods->joint_index].jobj;
    if (JObj_IsAnimPlaying(jobj) == 0 && JObj_IsMatAnimPlaying(jobj) == 0) {
        startWaitExMotion(gobj);
    }
}

#define whispyA whispyA_hitWhispy

#define whispyB whispyB_hitWhispy

static inline void whispyA(HSD_GObj* gobj) {
    GroundYaku* u = gobj->user_data;
    GroundYakuWhispyWoodsParam* d = u->data->param.whispyWoods;
    if (u->fgm.idDataNum > 1) {
        graudio_PlayFgmEntryId(&u->fgm, 1);
    }
    Gr_StateChange(u, 3, d->break_motion, d->joint_index, 0, 0.0f, 1.0f, 0.0f);
}

static inline void whispyB(HSD_GObj* gobj) {
    GroundYaku* u = gobj->user_data;
    GroundYakuWhispyWoodsParam* d = u->data->param.whispyWoods;
    if (u->fgm.idDataNum > 0) {
        graudio_PlayFgmEntryId(&u->fgm, 0);
    }
    Gr_StateChange(u, 2, d->damage_motion, d->joint_index, 0, 0.0f, 1.0f, 0.0f);
}

s32 grYakuWhispyWoods_CollFunc(HSD_GObj* gobj, MpColl* mcp, GrColl* coll, s32 face, Vec3* pos) {
    GroundYaku* u = gobj->user_data;
    s32 r = grYakuGetState(gobj);
    if (r == 0 || r == 1) {
        if (mpIsTouchingJoint(mcp, coll, u->lc.whispyWoods.coll_joint) != 0) {
            return 0;
        }
        u->lc.whispyWoods.hits_left--;
        if (u->lc.whispyWoods.hits_left <= 0) {
            cpCheerWhispyWoods(gryakubreakcommon_ResolveBreakCreditPlayer(mcp));
            whispyA(gobj);
        } else {
            whispyB(gobj);
        }
    }
    return 0;
}

