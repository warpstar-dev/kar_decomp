#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/grwork.h"
#include "game/gryaku.h"
#include "game/gryakueffect.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "game/graudio.h"
#include "game/grglobal.h"
#include "sysdolphin/baselib/debug.h"
#include "sysdolphin/baselib/jobj.h"
#include "game/hitcoll.h"
#include "game/grcoll.h"
#include "game/mpcoll.h"
#include "game/gryakubreakcommon.h"
#include "dolphin/mtxtypes.h"
#include "game/gryakuaudio.h"
#include "game/gryakubreakcoral.h"
#include "game/gryakulasergate.h"

void grYakuBreakCoral_Create(struct HSD_GObj* ground, s32 data_kind)
{
    grYakuBreakCoral_Init(grYakuCreate(Gr_YakuKind_BreakCoral, data_kind), ground);
}

void grYakuBreakCoral_Init(HSD_GObj* gobj, HSD_GObj* ground)
{
    GroundYaku* obj = gobj->user_data;
    GroundYakuBreakCoralParam* in = obj->data->param.breakCoral;

    obj->lc.breakCoral.coll_joint = grcoll_FindJoint(&grGlobalP->coll, ((GrGlobal*)ground->user_data)->partsAll.parts[in->coll_part].jobj);
    obj->lc.breakCoral.coll_joint->param = obj->gobj;
    obj->lc.breakCoral.var_hit_once = 0;
    obj->lc.breakCoral.remove_effect_id[0] = 0;
    obj->lc.breakCoral.remove_effect_id[1] = 0;
    obj->lc.breakCoral.remove_effect_id[2] = 0;
    if (obj->data->fgm_param != NULL) {
        gryakuaudio_ConfigureFgmEmitterFromJoint(gobj, in->joint_index, 0);
    }
    grYakuBreakCoralIdle_Enter(gobj);
}

/* the kind's state rows and its GroundYakuFuncs (grYakuFuncTable[kind] points here) */
GroundYakuStateFuncs grYakuBreakCoral_StateTable[] = {
    { { NULL, NULL, NULL, NULL } },
    { { NULL, NULL, NULL, NULL } },
    { { grYakuBreakCoralBroken_Anim, NULL, NULL, NULL } },
};

/* kind 24 */
GroundYakuFuncs grYakuBreakCoral_Funcs = { grYakuBreakCoral_StateTable, grYakuBreakCoral_CollFunc, NULL, NULL, NULL };

void grYakuBreakCoralIdle_Enter(HSD_GObj* gobj)
{
    GroundYaku* obj = gobj->user_data;
    Gr_StateChange(obj, 0, -1, obj->data->param.breakCoral->joint_index, 0, 0.0f, 0.0f, 0.0f);
    obj->damage_cb = grYakuBreakCoral_DamageCb;
}

void grYakuBreakCoralBroken_Anim(HSD_GObj* gobj)
{
    GroundYakuBreakCoralParam* in;
    s32 i;
    GroundYaku* obj = gobj->user_data;
    in = obj->data->param.breakCoral;

    for (i = 0; i < in->efBreakNum; i++) {
        if (obj->lc.breakCoral.remove_effect_id[i] != 0 && gryakueffect_IsEffectKeyActive(obj->lc.breakCoral.remove_effect_id[i]) == 0) {
            obj->lc.breakCoral.remove_effect_id[i] = 0;
        }
    }
    for (i = 0; i < in->efBreakNum; i++) {
        if (obj->lc.breakCoral.remove_effect_id[i] != 0) {
            break;
        }
    }
    if (i == in->efBreakNum) {
        if (obj->fgm.idData != NULL && obj->fgm.idData->queued) {
            graudio_StopActiveFgmSlot(&obj->fgm);
        }
        HSD_GObjFree(gobj);
    }
}

#define K0 0.0f

#define K1 1.0f

static inline void onHit(HSD_GObj* gobj, MpColl* mcp, Vec3* pos, s32 kind, GrGlobal* g)
{
    GroundYaku* dd;
    GroundYakuBreakCoralParam* param;
    s32 i;

    dd = gobj->user_data;
    param = dd->data->param.breakCoral;
    grcoll_SetJointColl(dd->lc.breakCoral.coll_joint, 0);
    if (param->hide_on_break != 0) {
        HSD_JObjSetFlagsAll(g->partsAll.parts[param->joint_index].jobj, 0x10);
    }
    HurtData_BeginIntangibility(dd->hit_coll);
    if (param->powerups != NULL) {
        gryakubreakcommon_SpawnItems(dd, param->powerups, &mcp->vel, dd->data->model_data != NULL);
    }
    if (param->efBreakNum > GrYakuBreakCoral_RemoveEffectIdNumMax) {
        __assert("gryakubreakcoral.c", 0xD7, "param->efBreakNum <= GrYakuBreakCoral_RemoveEffectIdNumMax");
    }
    for (i = 0; i < param->efBreakNum; i++) {
        dd->lc.breakCoral.remove_effect_id[i] = gryakueffect_RequestByEntryMode(gobj, &param->efBreak[i], param->ef_part, pos, &mcp->vel, &mcp->vel, 0);
    }
    if (dd->fgm.idDataNum > 0) {
        graudio_PlayFgmEntryId(&dd->fgm, 0);
    }
    if (kind != 5) {
        grYakuIncrementBreakNum(gobj, kind);
    }
    Gr_StateChange(dd, 2, param->break_motion, param->joint_index, 0, K0, K1, K0);
}

static inline void onMiss(HSD_GObj* gobj)
{
    GroundYaku* dd = gobj->user_data;
    GroundYakuBreakCoralParam* q = dd->data->param.breakCoral;

    Gr_StateChange(dd, 1, q->hit_motion, q->joint_index, 0, K0, K1, K0);
    dd->damage_cb = grYakuBreakCoral_DamageCb;
    dd->lc.breakCoral.var_hit_once = 1;
}

s32 grYakuBreakCoral_CollFunc(HSD_GObj* gobj, MpColl* mcp, GrColl* coll, s32 face, Vec3* pos)
{
    GroundYaku* data;
    GroundYakuBreakCoralParam* p;
    s32 kind;
    GrGlobal* g;

    data = gobj->user_data;
    p = data->data->param.breakCoral;
    if (mpIsTouchingJoint(mcp, coll, data->lc.breakCoral.coll_joint) != 0) {
        return 0;
    }
    if (data->lc.breakCoral.var_hit_once || gryakubreakcommon_TestDamageFalloffThreshold(p->falloff, mcp, coll, face, pos) != 0) {
        kind = gryakubreakcommon_ResolveBreakCreditPlayer(mcp);
        g = grGlobalP;
        onHit(gobj, mcp, pos, kind, g);
        return p->coll_result;
    }
    if (p->hit_motion != -1) {
        onMiss(gobj);
    }
    return 0;
}

static inline void spawn(HSD_GObj* gobj, GroundYaku* obj, GroundYakuBreakCoralParam* desc, Vec3* vel, Vec3* pos) {
    s32 i;
    for (i = 0; i < desc->efBreakNum; i++) {
        obj->lc.breakCoral.remove_effect_id[i] = gryakueffect_RequestByEntryMode(gobj, &desc->efBreak[i], desc->ef_part, vel, pos, pos, 0);
    }
}

void grYakuBreakCoral_DamageCb(HSD_GObj* gobj, HitDamage* ev) {
    Vec3 vel;
    GroundYakuBreakCoralParam* param;
    GrGlobal* gp;
    GroundYaku* obj;
    Vec3 pos;
    s32 mode;
    GroundYaku* data = gobj->user_data;

    switch (ev->kind) {
    case 0:
    case 1:
    case 2:
    case 3:
    case 4:
    case 6:
    case 7:
        gp = grGlobalP;
        vel = ev->log_pos;
        pos = ev->attack_vector;
        obj = gobj->user_data;
        mode = data->attacker_ply;
        param = obj->data->param.breakCoral;
        grcoll_SetJointColl(obj->lc.breakCoral.coll_joint, 0);
        if (param->hide_on_break != 0) {
            HSD_JObjSetFlagsAll(gp->partsAll.parts[param->joint_index].jobj, 0x10);
        }
        HurtData_BeginIntangibility(obj->hit_coll);
        if (param->powerups != NULL) {
            gryakubreakcommon_SpawnItems(obj, param->powerups, &pos, obj->data->model_data != NULL);
        }
        if (param->efBreakNum > GrYakuBreakCoral_RemoveEffectIdNumMax) {
            __assert("gryakubreakcoral.c", 0xD7, "param->efBreakNum <= GrYakuBreakCoral_RemoveEffectIdNumMax");
        }
        spawn(gobj, obj, param, &vel, &pos);
        if (obj->fgm.idDataNum > 0) {
            graudio_PlayFgmEntryId(&obj->fgm, 0);
        }
        if (mode != 5) {
            grYakuIncrementBreakNum(gobj, mode);
        }
        Gr_StateChange(obj, 2, param->break_motion, param->joint_index, 0, 0.0f, 1.0f, 0.0f);
        break;
    }
}

void grYakuBreakCoralGate_Create(HSD_GObj* ground, s32 data_kind)
{
    HSD_GObj* g = grYakuCreate(Gr_YakuKind_BreakCoralGate, data_kind);
    grYakuBreakCoral_Init(g, ground);
}

void grYakuBreakCoralStar_Create(HSD_GObj* ground, s32 data_kind)
{
    HSD_GObj* g = grYakuCreate(Gr_YakuKind_BreakCoralStar, data_kind);
    grYakuBreakCoral_Init(g, ground);
}

/* these descs follow the file's strings: defined after the functions */
/* kind 25 */
GroundYakuFuncs grYakuKind25_Funcs = { grYakuBreakCoral_StateTable, grYakuBreakCoral_CollFunc, NULL, NULL, NULL };

/* kind 26 */
GroundYakuFuncs grYakuKind26_Funcs = { grYakuBreakCoral_StateTable, grYakuBreakCoral_CollFunc, NULL, NULL, NULL };

/* kind 27 */
GroundYakuFuncs grYakuKind27_Funcs = { grYakuBreakCoral_StateTable, grYakuBreakCoral_CollFunc, NULL, NULL, NULL };

/* kind 28 */
GroundYakuFuncs grYakuBreakCoralGate_Funcs = { grYakuBreakCoral_StateTable, grYakuBreakCoral_CollFunc, NULL, NULL, NULL };

/* kind 29 */
GroundYakuFuncs grYakuBreakCoralStar_Funcs = { grYakuBreakCoral_StateTable, grYakuBreakCoral_CollFunc, NULL, NULL, NULL };
