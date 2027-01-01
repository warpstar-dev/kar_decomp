#include "types.h"
#include "game/flagbits.h"
#include "game/rdwork.h"
#include "game/rider.h"
#include "game/hitcoll.h"
#include "game/machine.h"
#include "game/rdstate.h"

/* the rider kind's state table (RdWork.kind_states: rows for ids from state_base, 0x1D, on) and its RdKindDesc (rdKindDescTable[1]) */
RdStateRow rdDedede_StateTable[] = {
    { RDMOTION_RUN1, 0, { rdDededeReady_Anim, rdDededeReady_Input, rdDededeReady_Phys, rdDededeReady_Coll, rdDededeReady_PostColl, rdDededeReady_Cam } },
    { RDDEDEDEMOTION_PUSHSTART, 0, { rdDededeReadyPushStart_Anim, rdDededeReadyPushStart_Input, rdDededeReadyPushStart_Phys, rdDededeReadyPushStart_Coll, rdDededeReadyPushStart_PostColl, rdDededeReadyPushStart_Cam } },
    { RDDEDEDEMOTION_PUSH, 0, { rdDededeReadyPush_Anim, rdDededeReadyPush_Input, rdDededeReadyPush_Phys, rdDededeReadyPush_Coll, rdDededeReadyPush_PostColl, rdDededeReadyPush_Cam } },
    { RDDEDEDEMOTION_PUSHEND, 0, { rdDededeReadyPushEnd_Anim, rdDededeReadyPushEnd_Input, rdDededeReadyPushEnd_Phys, rdDededeReadyPushEnd_Coll, rdDededeReadyPushEnd_PostColl, rdDededeReadyPushEnd_Cam } },
    { RDMOTION_RUN1, 0, { rdDededeRun_Anim, rdDededeRun_Input, rdDededeRun_Phys, rdDededeRun_Coll, rdDededeRun_PostColl, rdDededeRun_Cam } },
    { RDDEDEDEMOTION_RUN2, 0, { rdDededeRun2_Anim, rdDededeRun2_Input, rdDededeRun2_Phys, rdDededeRun2_Coll, rdDededeRun2_PostColl, rdDededeRun2_Cam } },
    { RDMOTION_FLY1, 0, { rdDededeFly_Anim, rdDededeFly_Input, rdDededeFly_Phys, rdDededeFly_Coll, rdDededeFly_PostColl, rdDededeFly_Cam } },
    { RDMOTION_ACCELN, 0, { rdDededeAccelN_Anim, rdDededeAccelN_Input, rdDededeAccelN_Phys, rdDededeAccelN_Coll, rdDededeAccelN_PostColl, rdDededeAccelN_Cam } },
    { RDMOTION_ACCELNEND, 0, { rdDededeAccelNEnd_Anim, rdDededeAccelNEnd_Input, rdDededeAccelNEnd_Phys, rdDededeAccelNEnd_Coll, rdDededeAccelNEnd_PostColl, rdDededeAccelNEnd_Cam } },
    { RDMOTION_ACCELF, 0, { rdDededeAccelF_Anim, rdDededeAccelF_Input, rdDededeAccelF_Phys, rdDededeAccelF_Coll, rdDededeAccelF_PostColl, rdDededeAccelF_Cam } },
    { RDMOTION_ACCELFEND, 0, { rdDededeAccelFEnd_Anim, rdDededeAccelFEnd_Input, rdDededeAccelFEnd_Phys, rdDededeAccelFEnd_Coll, rdDededeAccelFEnd_PostColl, rdDededeAccelFEnd_Cam } },
    { RDDEDEDEMOTION_PUSHSTART, 0, { rdDededePushStart_Anim, rdDededePushStart_Input, rdDededePushStart_Phys, rdDededePushStart_Coll, rdDededePushStart_PostColl, rdDededePushStart_Cam } },
    { RDDEDEDEMOTION_PUSH, 0, { rdDededePush_Anim, rdDededePush_Input, rdDededePush_Phys, rdDededePush_Coll, rdDededePush_PostColl, rdDededePush_Cam } },
    { RDDEDEDEMOTION_PUSHEND, 0, { rdDededePushEnd_Anim, rdDededePushEnd_Input, rdDededePushEnd_Phys, rdDededePushEnd_Coll, rdDededePushEnd_PostColl, rdDededePushEnd_Cam } },
    { RDDEDEDEMOTION_PUSHFORWARD, 0, { rdDededePushForward_Anim, rdDededePushForward_Input, rdDededePushForward_Phys, rdDededePushForward_Coll, rdDededePushForward_PostColl, rdDededePushForward_Cam } },
    { RDDEDEDEMOTION_QUICKSPINTURNL, 0, { rdDededeQuickSpinTurn_Anim, rdDededeQuickSpinTurn_Input, rdDededeQuickSpinTurn_Phys, rdDededeQuickSpinTurn_Coll, rdDededeQuickSpinTurn_PostColl, rdDededeQuickSpinTurn_Cam } },
    { RDDEDEDEMOTION_SPINTURNL, 0x110, { rdDededeSpinTurn_Anim, rdDededeSpinTurn_Input, rdDededeSpinTurn_Phys, rdDededeSpinTurn_Coll, rdDededeSpinTurn_PostColl, rdDededeSpinTurn_Cam } },
    { RDDEDEDEMOTION_SPINTURNLEND, 0, { rdDededeSpinTurnEnd_Anim, rdDededeSpinTurnEnd_Input, rdDededeSpinTurnEnd_Phys, rdDededeSpinTurnEnd_Coll, rdDededeSpinTurnEnd_PostColl, rdDededeSpinTurnEnd_Cam } },
    { RDMOTION_REBOUNDR1, 0, { rdDededeRebound_Anim, rdDededeRebound_Input, rdDededeRebound_Phys, rdDededeRebound_Coll, rdDededeRebound_PostColl, rdDededeRebound_Cam } },
    { RDMOTION_LANDING, 0, { rdDededeLanding_Anim, rdDededeLanding_Input, rdDededeLanding_Phys, rdDededeLanding_Coll, rdDededeLanding_PostColl, rdDededeLanding_Cam } },
    { RDMOTION_DROPS, 0, { rdDededeDrop_Anim, rdDededeDrop_Input, rdDededeDrop_Phys, rdDededeDrop_Coll, rdDededeDrop_PostColl, rdDededeDrop_Cam } },
    { RDMOTION_FALLDEATH, 0, { rdDededeFallDeath_Anim, rdDededeFallDeath_Input, rdDededeFallDeath_Phys, rdDededeFallDeath_Coll, rdDededeFallDeath_PostColl, rdDededeFallDeath_Cam } },
    { RDMOTION_REBIRTH, 0, { rdDededeRebirth_Anim, rdDededeRebirth_Input, rdDededeRebirth_Phys, rdDededeRebirth_Coll, rdDededeRebirth_PostColl, rdDededeRebirth_Cam } },
    { RDDEDEDEMOTION_HAMMERATTACK1START, 0, { rdDededeHammerAttack1Start_Anim, rdDededeHammerAttack1Start_Input, rdDededeHammerAttack1Start_Phys, rdDededeHammerAttack1Start_Coll, rdDededeHammerAttack1Start_PostColl, rdDededeHammerAttack1Start_Cam } },
    { RDDEDEDEMOTION_HAMMERATTACK1, 0x119, { rdDededeHammerAttack1_Anim, rdDededeHammerAttack1_Input, rdDededeHammerAttack1_Phys, rdDededeHammerAttack1_Coll, rdDededeHammerAttack1_PostColl, rdDededeHammerAttack1_Cam } },
    { RDDEDEDEMOTION_HAMMERATTACK1END, 0, { rdDededeHammerAttack1End_Anim, rdDededeHammerAttack1End_Input, rdDededeHammerAttack1End_Phys, rdDededeHammerAttack1End_Coll, rdDededeHammerAttack1End_PostColl, rdDededeHammerAttack1End_Cam } },
    { RDDEDEDEMOTION_HAMMERATTACK2, 0x11A, { rdDededeHammerAttack2_Anim, rdDededeHammerAttack2_Input, rdDededeHammerAttack2_Phys, rdDededeHammerAttack2_Coll, rdDededeHammerAttack2_PostColl, rdDededeHammerAttack2_Cam } },
    { RDDEDEDEMOTION_HAMMERATTACK2END, 0, { rdDededeHammerAttack2End_Anim, rdDededeHammerAttack2End_Input, rdDededeHammerAttack2End_Phys, rdDededeHammerAttack2End_Coll, rdDededeHammerAttack2End_PostColl, rdDededeHammerAttack2End_Cam } },
    { 0, 0, { NULL, NULL, NULL, NULL, NULL, NULL } },
    { 0, 0, { NULL, NULL, NULL, NULL, NULL, NULL } },
    { 0, 0, { NULL, NULL, NULL, NULL, NULL, NULL } },
    { 0, 0, { NULL, NULL, NULL, NULL, NULL, NULL } },
    { 0, 0, { NULL, NULL, NULL, NULL, NULL, NULL } },
    { 0, 0, { NULL, NULL, NULL, NULL, NULL, NULL } },
    { 0, 0, { NULL, NULL, NULL, NULL, NULL, NULL } },
    { 0, 0, { NULL, NULL, NULL, NULL, NULL, NULL } },
    { 0, 0, { NULL, NULL, NULL, NULL, NULL, NULL } },
    { 0, 0, { NULL, NULL, NULL, NULL, NULL, NULL } },
    { 0, 0, { NULL, NULL, NULL, NULL, NULL, NULL } },
    { 0, 0, { NULL, NULL, NULL, NULL, NULL, NULL } },
    { 0, 0, { NULL, NULL, NULL, NULL, NULL, NULL } },
    { 0, 0, { NULL, NULL, NULL, NULL, NULL, NULL } },
    { 0, 0, { NULL, NULL, NULL, NULL, NULL, NULL } },
    { 0, 0, { NULL, NULL, NULL, NULL, NULL, NULL } },
    { 0, 0, { NULL, NULL, NULL, NULL, NULL, NULL } },
    { 0, 0, { NULL, NULL, NULL, NULL, NULL, NULL } },
    { 0, 0, { NULL, NULL, NULL, NULL, NULL, NULL } },
    { 0, 0, { NULL, NULL, NULL, NULL, NULL, NULL } },
    { 0, 0, { NULL, NULL, NULL, NULL, NULL, NULL } },
    { 0, 0, { NULL, NULL, NULL, NULL, NULL, NULL } },
    { 0, 0, { NULL, NULL, NULL, NULL, NULL, NULL } },
    { 0, 0, { NULL, NULL, NULL, NULL, NULL, NULL } },
    { 0, 0, { NULL, NULL, NULL, NULL, NULL, NULL } },
    { 0, 0, { NULL, NULL, NULL, NULL, NULL, NULL } },
    { 0, 0, { NULL, NULL, NULL, NULL, NULL, NULL } },
    { 0, 0, { NULL, NULL, NULL, NULL, NULL, NULL } },
    { 0, 0, { NULL, NULL, NULL, NULL, NULL, NULL } },
};

RdKindDesc rdDedede_KindDesc = {
    rdDedede_StateTable,
    NULL, NULL, rdDedede_Create, fn_rdDedede_LoadModel,
    rdDedede_CopyAttr, rdDedede_ReloadParam, fn_rdDedede_GX, NULL,
    rdDedede_DebugDraw, rdDedede_OnStateChange, rdDedede_AnimThink, rdDedede_Input,
    rdDedede_Trigger, rdDedede_Attack, rdDedede_GetMotionId, rdDedede_SetDisplayChannelVisible,
    rdDedede_RestoreColAnim, fn_rdDedede_BoardEnter, rdDededeReady_Enter, rdDedede_RaceStart,
    rdDededeRun_Enter, rdDedede_EnterDefaultState, rdDedede_DamageStart, rdDedede_DamageEnd,
    rdDededeRebirth_Enter
};

void rdDedede_Create(RdWork* p) {
    if (p->is_boss) {
        p->full_detail = 1;
    }
}

void fn_rdDedede_LoadModel(RdWork* p) {
    Rider_RequestDisplayGroup(p, 0, 0);
    Rider_RequestDisplayGroup(p, 1, 0);
    Rider_RequestDisplayGroup(p, 2, -1);
    RiderKirby_SetMaterialColor(p, 0, p->color);
    RiderKirby_SetMaterialColor(p, 1, 0);
    RiderKirby_SetMaterialColor(p, 2, 0);
    p->kv.dedede.dobjs.list = 0;
    p->kv.dedede.cb_tick = 0;
    p->kv.dedede.cb_input = 0;
    p->kv.dedede.cb_trigger = 0;
    p->kv.dedede.cb_attack = 0;
    p->no_copy_pickup = 1;
    p->no_powerup_pickup = 1;
    p->no_copy_shuffle = 1;
    p->kv.dedede.swing_enabled = 0;
    if (p->is_boss) {
        p->kv.dedede.swing_motion_ofs = 5;
    } else {
        p->kv.dedede.swing_motion_ofs = 0;
    }
}

/* copy the rider data's attribute block (0x48 bytes) into the HSD_ObjAlloc'd RdWork.attr */
void rdDedede_CopyAttr(RdWork* p) {
    *p->attr.dedede = *(RdDededeAttr*)p->data->attr;
}

void rdDedede_ReloadParam(RdWork* p)
{
}

void fn_rdDedede_GX(RdWork* p, u32 pass, MtxPtr vmtx)
{
}

void rdDedede_UpdateMotionCapsule(RdWork* p) {
    collision_UpdateMotionDescFromModel(&p->motion_capsule, p->base_scale);
}

void rdDedede_OnStateChange(RdWork* p)
{
}

void rdDedede_AnimThink(RdWork* p) {
    if (p->kv.dedede.cb_tick != NULL) {
        p->kv.dedede.cb_tick(p);
    }
}

void rdDedede_Input(RdWork* p) {
    if (p->kv.dedede.cb_input != NULL) {
        p->kv.dedede.cb_input(p);
    }
}

void rdDedede_Trigger(RdWork* p) {
    if (p->kv.dedede.cb_trigger != NULL) {
        p->kv.dedede.cb_trigger(p);
    }
    if (Rider_IsOnMachine(p) != 0) {
        if (rdDededeFallDeath_CheckEnter(p) != 0) {
            return;
        }
    }
}

void rdDedede_Attack(RdWork* p) {
    if (p->kv.dedede.cb_attack != NULL) {
        p->kv.dedede.cb_attack(p);
    }
}

s32 rdDedede_DebugDraw(RdWork* p, s32 pass) {
    if (p->draw_switch.hit_coll && Rider_CanUseAbility(p) != 0 && !p->kv.dedede.attack_disabled && p->kv.dedede.swing_cooldown == 0 &&
        Hit_DrawCapsule(&p->motion_capsule, pass, p->base_scale) != 0) {
        return 1;
    }
    return 0;
}

s32 rdDedede_GetMotionId(RdWork* p, s32 anim) {
    return anim;
}

void rdDedede_SetDisplayChannelVisible(RdWork* p, s32 ch, s32 on) {
    if (p->kv.dedede.dobjs.list != NULL) {
        if (on != 0) {
            Rider_HideDisplayGroupChannel(&p->model_groups, ch, &p->dobjs);
            Rider_ShowDisplayGroupChannel(&p->kv.dedede.groups, ch, &p->kv.dedede.dobjs);
        } else {
            Rider_HideDisplayGroupChannel(&p->kv.dedede.groups, ch, &p->kv.dedede.dobjs);
        }
    }
}

void rdDedede_DamageStart(RdWork* obj) {
    RiderKirby_SetFaceTexture(obj, 1, 3);
    rdDedede_UpdateLowHpColAnim(obj);
}

void rdDedede_DamageEnd(RdWork* obj) {
    RiderKirby_SetFaceTexture(obj, 1, 0);
}

void fn_rdDedede_BoardEnter(RdWork* p, s32 kind) {
    if (kind == 3) {
        rdBoardEnd_Enter(p);
    }
}

void rdDedede_EnterDefaultState(RdWork* p) {
    rdDedede_ResetAttack(p, 0);
    if (rdDededePushStart_CheckEnter(p) == 0) {
        rdDededeRun_Enter(p);
    }
}

void rdDedede_UpdateLowHpColAnim(RdWork* p) {
    f32 a;
    f32 b;
    if (p->is_boss && p->machine_gobj != NULL) {
        a = MachineGObj_GetHp(p->machine_gobj);
        b = MachineGObj_GetHpMax(p->machine_gobj);
        if (a <= b * p->attr.dedede->var_lower_hp_ratio) {
            Rider_ApplyColAnim(p, 0x2F, 0);
        } else if (a <= b * p->attr.dedede->var_low_hp_ratio) {
            Rider_ApplyColAnim(p, 0x2E, 0);
        }
    }
}

void rdDedede_RestoreColAnim(RdWork* p) {
    f32 a;
    f32 b;
    if (p->is_boss && p->machine_gobj != NULL) {
        a = MachineGObj_GetHp(p->machine_gobj);
        b = MachineGObj_GetHpMax(p->machine_gobj);
        if (a <= b * p->attr.dedede->var_lower_hp_ratio) {
            Rider_ApplyColAnim(p, 0x2F, 0);
        } else if (a <= b * p->attr.dedede->var_low_hp_ratio) {
            Rider_ApplyColAnim(p, 0x2E, 0);
        }
    }
}

void rdDedede_ResetFace(RdWork* p) {
    p->kv.dedede.face_timer = p->kv.dedede.face = 0;
    p->tex_locked = 0;
}

void rdDedede_UpdateFace(RdWork* p) {
    f32 v;
    f32 a;
    if (p->kv.dedede.face_timer != 0) {
        p->kv.dedede.face_timer -= 1;
    }
    if (p->kv.dedede.face_timer <= 0) {
        v = p->turn_blend;
        a = (v < 0.0f) ? -v : v;
        if (a > 0.5f) {
            if (v < 0.0) {
                if (p->kv.dedede.face != 3) {
                    p->kv.dedede.face_timer = 10;
                    p->kv.dedede.face = 3;
                    p->tex_locked = 0;
                    RiderKirby_SetFaceTexture(p, 1, 6);
                    p->tex_locked = 1;
                }
            } else {
                if (p->kv.dedede.face != 2) {
                    p->kv.dedede.face_timer = 10;
                    p->kv.dedede.face = 2;
                    p->tex_locked = 0;
                    RiderKirby_SetFaceTexture(p, 1, 5);
                    p->tex_locked = 1;
                }
            }
        } else {
            if (p->kv.dedede.face != 1) {
                p->kv.dedede.face_timer = 10;
                p->kv.dedede.face = 1;
                p->tex_locked = 0;
                RiderKirby_SetFaceTexture(p, 1, 0);
                p->tex_locked = 0;
            }
        }
    }
}
