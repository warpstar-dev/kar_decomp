#include "types.h"
#include "sysdolphin/baselib/aobj.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/grglobal.h"
#include "game/grwork.h"
#include "game/grcoll.h"
#include "game/gryakuaudio.h"
#include "game/gryakurecoveryzone.h"
#include "game/gryaku.h"
#include "game/gryakueffect.h"
#include "game/graudio.h"
#include "sysdolphin/baselib/debug.h"
#include "game/lbairride.h"
#include "game/gryakuanim.h"
#include "game/gryakulib.h"
#include "game/plclearcheckerlib.h"
#include "sysdolphin/baselib/gobj.h"
#include "dolphin/mtxtypes.h"
#include "dolphin/mtx.h"
#include "game/gryakucommon.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "msl/float.h"

void gryakurecoveryzone_CreateEventRecoveryzoneYaku(struct EvState* ev, s32 data_kind, s32 arg, f32 f) {
    gryakurecoveryzone_InitEventRecoveryzoneYaku(gryaku_CreateYakuFromStaticData(Gr_YakuKind_RecoveryZone, data_kind), arg, f);
}

/* gryakurecoveryzone.c kind 20, the event yaku's init (gryakurecoveryzone_CreateEventRecoveryzoneYaku creates it) */

void gryakurecoveryzone_InitEventRecoveryzoneYaku(HSD_GObj* gobj, s32 arg, f32 f) {
    GroundYaku* u = gobj->user_data;
    GroundYakuRecoveryZoneParam* d = u->data->param.recoveryZone;
    u->lc.recoveryZone.zone = grcoll_FindZone(&u->coll, u->partsAll.parts[d->zone_joint].jobj, 0);
    u->lc.recoveryZone.zone->voidPtr = u->gobj;
    gryakucommon_SyncJobjToEventposMatrix(gobj, arg, d->timing->snap_to_ground, 10.0f, f);
    u->lc.recoveryZone.recover_left = d->timing->recover_total;
    u->lc.recoveryZone.stage_linked = 0;
    u->lc.recoveryZone.efLoopKey[0] = 0;
    u->lc.recoveryZone.efLoopKey[1] = 0;
    u->lc.recoveryZone.efLoopKey[2] = 0;
    if (u->data->fgm_param != NULL) {
        gryakuaudio_ConfigureFgmEmitterFromJoint(gobj, d->joint_index, 1);
    }
    grYakuRecoveryZoneAppear_Enter(gobj);
}

/* the kind's state rows and its GroundYakuFuncs (grYakuFuncTable[kind] points here) */
GroundYakuStateFuncs grYakuRecoveryZone_StateTable[] = {
    { { grYakuRecoveryZoneAppear_Anim, NULL, NULL, NULL } },
    { { NULL, NULL, NULL, NULL } },
    { { fn_grYakuRecoveryZoneUsed_Anim, NULL, NULL, NULL } },
    { { NULL, NULL, NULL, NULL } },
};

/* kind 20 */
GroundYakuFuncs grYakuRecoveryZone_Funcs = { grYakuRecoveryZone_StateTable, NULL, NULL, NULL, NULL };

void grYakuRecoveryZoneAppear_Enter(HSD_GObj* gobj) {
    GroundYaku* u = gobj->user_data;
    GroundYakuRecoveryZoneParam* d = u->data->param.recoveryZone;
    if (u->fgm.idDataNum > 0) {
        graudio_PlayFgmEntryId(&u->fgm, 0);
    }
    Gr_StateChange(u, 0, d->var_appear_motion, -1, 0, 0.0f, 1.0f, 0.0f);
}

f32 HSD_AObjGetEndFrame(HSD_AObj* p);

static inline void* getAnimJObj(GroundYaku* u, GroundYakuRecoveryZoneParam* d) { return u->partsAll.parts[d->anim_joint].jobj; }

/* Plain static: compiled here, so its "0" takes the first .sdata slot ahead of HSD_AObjGetEndFrame's
   strings; auto-inlined into grYakuRecoveryZoneAppear_Anim, the out-of-line copy is stripped. */
static void update(HSD_GObj* gobj) {
    void* jobj;
    GroundYaku* u;
    GroundYakuRecoveryZoneParam* d;
    u = gobj->user_data;
    d = u->data->param.recoveryZone;
    jobj = getAnimJObj(u, d);
    if (grYakuGetState(gobj) == 0) {
        Gr_StateChange(u, 1, d->recover_motion, -1, 0, 0.0f, 1.0f, 0.0f);
        gryaku_PlayAnimEntry(gobj, d->anim_entry, d->anim_joint, 0, 0, 0.0f, 0.0f);
        gryakuanim_StepJobjSlotAnim(gobj, d->anim_joint);
        u->lc.recoveryZone.var_anim_end_frame = gryakuanim_GetJobjAobjValue(jobj, HSD_AObjGetEndFrame);
        gryakuanim_StartDobjAnimForEntry(u, d->anim_joint, d->dobj_anim, 1, 0.0f, d->timing->var_dobj_anim_rate);
        gryakuanim_StepPartTexAnim(u, d->anim_joint);
    } else {
        f32 f;
        if (gryakuanim_GetTexAnimFrame(jobj, &f) == 0) {
            __assert("gryakurecoveryzone.c", 0xBC, "0");
        }
        gryaku_PlayAnimEntry(gobj, d->anim_entry, d->anim_joint, 0, 0, 0.0f,
                    u->lc.recoveryZone.var_anim_end_frame * (1.0f - u->lc.recoveryZone.recover_left / d->timing->recover_total));
        gryakuanim_StepJobjSlotAnim(gobj, d->anim_joint);
        gryakuanim_StartDobjAnimForEntry(u, d->anim_joint, d->dobj_anim, 1, f,
                    (1.0f - u->lc.recoveryZone.recover_left / d->timing->recover_total) * (d->timing->var_dobj_anim_rate_end - d->timing->var_dobj_anim_rate) + d->timing->var_dobj_anim_rate);
        gryakuanim_StepPartTexAnim(u, d->anim_joint);
    }
}

void grYakuRecoveryZoneAppear_Anim(HSD_GObj* gobj) {
    GroundYaku* u = gobj->user_data;
    GroundYakuRecoveryZoneParam* param = u->data->param.recoveryZone;
    s32 i;
    if (JObj_IsAnimPlaying(u->partsAll.parts[param->joint_index].jobj) == 0) {
        if (param->efLoopNum > 3) {
            __assert("gryakurecoveryzone.c", 0x12E, "param->efLoopNum <= GrYakuRecoveryZone_EfLoopNumMax");
        }
        for (i = 0; i < param->efLoopNum; i++) {
            u->lc.recoveryZone.efLoopKey[i] = gryakueffect_RequestByEntryMode(gobj, &param->efLoop[i], param->joint_index, 0, 0, 0, 1);
        }
        update(gobj);
    }
}

static inline void start(HSD_GObj* gobj) {
    GroundYaku* u = gobj->user_data;
    GroundYakuRecoveryZoneParam* d = u->data->param.recoveryZone;
    gryakuanim_ApplyZoneEnabledState(u, 0);
    Gr_StateChange(u, 3, d->var_disabled_motion, -1, 4, 0.0f, 1.0f, 0.0f);
}

void fn_grYakuRecoveryZoneUsed_Anim(HSD_GObj* gobj) {
    GroundYaku* u;
    GroundYakuRecoveryZoneParam* d;
    s32 i;
    u = gobj->user_data;
    d = u->data->param.recoveryZone;
    if (JObj_IsAnimPlaying(u->partsAll.parts[d->joint_index].jobj) == 0) {
        for (i = 0; i < d->var_efDisableNum; i++) {
            gryakueffect_RequestByEntryMode(gobj, &d->var_efDisable[i], d->joint_index, 0, 0, 0, 1);
        }
        start(gobj);
    }
}

static inline void reset(HSD_GObj* gobj, s32 ply)
{
    GroundYaku* u = gobj->user_data;
    GroundYakuRecoveryZoneParam* d = u->data->param.recoveryZone;
    s32 i;
    u->lc.recoveryZone.recover_left = 0.0f;
    for (i = 0; i < 3; i++) {
        if (u->lc.recoveryZone.efLoopKey[i] != 0) {
            fn_gryakueffect_DestroyEffectByKey(u->lc.recoveryZone.efLoopKey[i]);
            u->lc.recoveryZone.efLoopKey[i] = 0;
        }
    }
    if (u->fgm.idDataNum > 1) {
        graudio_PlayFgmEntryId(&u->fgm, 1);
    }
    plSetUsedRecoveryZone(ply);
    Gr_StateChange(u, 2, d->var_disabled_motion, -1, 0, 0.0f, 1.0f, 0.0f);
}

static f32 gryakurecoveryzone_ConsumeRecovery(HSD_GObj* gobj, s32 ply, f32 dmg)
{
    GroundYaku* u = gobj->user_data;
    GroundYakuRecoveryZoneParam* d0 = u->data->param.recoveryZone;
    f32 max;
    f32 ret;

    if (dmg > 0.0f) {
        max = d0->timing->var_recover_max;
        dmg = dmg < max ? dmg : max;
        ret = dmg;
        if (u->lc.recoveryZone.recover_left > dmg) {
            u->lc.recoveryZone.recover_left -= dmg;
            if (u->lc.recoveryZone.stage_linked) {
                grYakuRecoveryZoneReady_Enter(gobj);
            } else {
                update(gobj);
            }
        } else {
            ret = u->lc.recoveryZone.recover_left;
            if (u->lc.recoveryZone.stage_linked) {
                fn_grYakuRecoveryZoneUsed_Enter(gobj);
            } else {
                reset(gobj, ply);
            }
        }
        return ret;
    }
    return 0.0f;
}

static inline HSD_GObj* getZoneGObj(s32 idx) {
    return grGlobalP->coll.zone[idx].voidPtr;
}

static inline s32 getKind(HSD_GObj* gobj) {
    if (grYakuGetKind(gobj) != Gr_YakuKind_RecoveryZone) {
        __assert("gryakurecoveryzone.c", 0x19D, "grYakuGetKind(gobj) == Gr_YakuKind_RecoveryZone");
    }
    return grYakuGetState(gobj);
}

inline int isValid(HSD_GObj* g) { return g != NULL; }

f32 grYakuRecoveryZone_TryRecover(s32 idx, s32 ply, f32 delta) {
    HSD_GObj* new_var2;
    HSD_GObj* new_var;
    HSD_GObj* gobj = getZoneGObj(idx);
    if (isValid(gobj)) {
        new_var = (gobj = gobj);
        switch (getKind(new_var)) {
        case 1:
            return gryakurecoveryzone_ConsumeRecovery(new_var2 = new_var, ply, delta);
        default:
            return 0.0f;
        }
    }
    return 0.0f;
}

void gryakurecoveryzone_CreateStageLinkedRecoveryzoneYaku(struct HSD_GObj* ground, s32 data_kind) {
    gryakurecoveryzone_InitStageLinkedRecoveryzoneYaku(grYakuCreate(Gr_YakuKind_RecoveryZone, data_kind), ground);
}

void gryakurecoveryzone_InitStageLinkedRecoveryzoneYaku(HSD_GObj* gobj, HSD_GObj* ground) {
    GroundYaku* u = gobj->user_data;
    GrGlobal* o = ground->user_data;
    GroundYakuRecoveryZoneParam* d = u->data->param.recoveryZone;
    u->lc.recoveryZone.zone = grcoll_FindZone(&grGlobalP->coll, o->partsAll.parts[d->joint_index].jobj, 0);
    u->lc.recoveryZone.zone->voidPtr = u->gobj;
    u->lc.recoveryZone.recover_left = d->timing->recover_total;
    u->lc.recoveryZone.stage_linked = 1;
    grYakuRecoveryZoneReady_Enter(gobj);
}

void grYakuRecoveryZoneReady_Enter(HSD_GObj* gobj) {
    GroundYaku* u = gobj->user_data;
    Gr_StateChange(u, 1, -1, u->data->param.recoveryZone->joint_index, 0, 0.0f, 0.0f, 0.0f);
}

void fn_grYakuRecoveryZoneUsed_Enter(HSD_GObj* gobj) {
    GroundYaku* u = gobj->user_data;
    GroundYakuRecoveryZoneParam* d = u->data->param.recoveryZone;
    u->lc.recoveryZone.recover_left = 0.0f;
    Gr_StateChange(u, 2, -1, d->joint_index, 0, 0.0f, 0.0f, 0.0f);
}

s32 fn_gryakurecoveryzone_FindNearestActiveRecoveryzonePos(Vec3* pos, Vec3* out) {
    f32 best = FLT_MAX;
    HSD_GObj* gobj;
    for (gobj = plinklow_gobjs[8]; gobj != NULL; gobj = gobj->prev) {
        if (grYakuGetKind(gobj) == Gr_YakuKind_RecoveryZone) {
            switch (grYakuGetState(gobj)) {
            case 0:
            case 1: {
                Vec3 v;
                f32 dist;
                gryakulib_GetModelRootPosition(gobj, &v);
                dist = PSVECDistance(pos, &v);
                if (dist < best) {
                    best = dist;
                    *out = v;
                }
                break;
            }
            }
        }
    }
    {
        s32 r;
        if (best < FLT_MAX) {
            r = 1;
        } else {
            r = 0;
        }
        return r;
    }
}
