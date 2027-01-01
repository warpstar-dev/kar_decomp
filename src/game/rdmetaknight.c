#include "types.h"
#include "game/rider.h"
#include "game/flagbits.h"
#include "game/rdwork.h"
#include "game/hitcoll.h"
#include "game/rdstate.h"

/* the rider kind's state table (RdWork.kind_states: rows for ids from state_base, 0x1D, on) and its RdKindDesc (rdKindDescTable[2]) */
RdStateRow rdMetaKnight_StateTable[] = {
    { RDMOTION_FLY1, 0, { rdMetaKnightReady_Anim, rdMetaKnightReady_Input, rdMetaKnightReady_Phys, rdMetaKnightReady_Coll, rdMetaKnightReady_PostColl, rdMetaKnightReady_Cam } },
    { RDMETAKNIGHTMOTION_PUSHSTART, 0, { rdMetaKnightReadyPushStart_Anim, rdMetaKnightReadyPushStart_Input, rdMetaKnightReadyPushStart_Phys, rdMetaKnightReadyPushStart_Coll, rdMetaKnightReadyPushStart_PostColl, rdMetaKnightReadyPushStart_Cam } },
    { RDMETAKNIGHTMOTION_PUSH, 0, { rdMetaKnightReadyPush_Anim, rdMetaKnightReadyPush_Input, rdMetaKnightReadyPush_Phys, rdMetaKnightReadyPush_Coll, rdMetaKnightReadyPush_PostColl, rdMetaKnightReadyPush_Cam } },
    { RDMETAKNIGHTMOTION_PUSHEND, 0, { rdMetaKnightReadyPushEnd_Anim, rdMetaKnightReadyPushEnd_Input, rdMetaKnightReadyPushEnd_Phys, rdMetaKnightReadyPushEnd_Coll, rdMetaKnightReadyPushEnd_PostColl, rdMetaKnightReadyPushEnd_Cam } },
    { RDMOTION_FLY1, 0, { rdMetaKnightRun_Anim, rdMetaKnightRun_Input, rdMetaKnightRun_Phys, rdMetaKnightRun_Coll, rdMetaKnightRun_PostColl, rdMetaKnightRun_Cam } },
    { RDMOTION_FLY1, 0, { rdMetaKnightFly_Anim, rdMetaKnightFly_Input, rdMetaKnightFly_Phys, rdMetaKnightFly_Coll, rdMetaKnightFly_PostColl, rdMetaKnightFly_Cam } },
    { RDMOTION_ACCELN, 0, { rdMetaKnightAccelN_Anim, rdMetaKnightAccelN_Input, rdMetaKnightAccelN_Phys, rdMetaKnightAccelN_Coll, rdMetaKnightAccelN_PostColl, rdMetaKnightAccelN_Cam } },
    { RDMOTION_ACCELNEND, 0, { rdMetaKnightAccelNEnd_Anim, rdMetaKnightAccelNEnd_Input, rdMetaKnightAccelNEnd_Phys, rdMetaKnightAccelNEnd_Coll, rdMetaKnightAccelNEnd_PostColl, rdMetaKnightAccelNEnd_Cam } },
    { RDMOTION_ACCELF, 0, { rdMetaKnightAccelF_Anim, rdMetaKnightAccelF_Input, rdMetaKnightAccelF_Phys, rdMetaKnightAccelF_Coll, rdMetaKnightAccelF_PostColl, rdMetaKnightAccelF_Cam } },
    { RDMOTION_ACCELFEND, 0, { rdMetaKnightAccelFEnd_Anim, rdMetaKnightAccelFEnd_Input, rdMetaKnightAccelFEnd_Phys, rdMetaKnightAccelFEnd_Coll, rdMetaKnightAccelFEnd_PostColl, rdMetaKnightAccelFEnd_Cam } },
    { RDMOTION_PITCHU, 0, { rdMetaKnightPitchUp_Anim, rdMetaKnightPitchUp_Input, rdMetaKnightPitchUp_Phys, rdMetaKnightPitchUp_Coll, rdMetaKnightPitchUp_PostColl, rdMetaKnightPitchUp_Cam } },
    { RDMOTION_PITCHD, 0, { rdMetaKnightPitchDown_Anim, rdMetaKnightPitchDown_Input, rdMetaKnightPitchDown_Phys, rdMetaKnightPitchDown_Coll, rdMetaKnightPitchDown_PostColl, rdMetaKnightPitchDown_Cam } },
    { RDMETAKNIGHTMOTION_PUSHSTART, 0, { rdMetaKnightPushStart_Anim, rdMetaKnightPushStart_Input, rdMetaKnightPushStart_Phys, rdMetaKnightPushStart_Coll, rdMetaKnightPushStart_PostColl, rdMetaKnightPushStart_Cam } },
    { RDMETAKNIGHTMOTION_PUSH, 0, { rdMetaKnightPush_Anim, rdMetaKnightPush_Input, rdMetaKnightPush_Phys, rdMetaKnightPush_Coll, rdMetaKnightPush_PostColl, rdMetaKnightPush_Cam } },
    { RDMETAKNIGHTMOTION_PUSHEND, 0, { rdMetaKnightPushEnd_Anim, rdMetaKnightPushEnd_Input, rdMetaKnightPushEnd_Phys, rdMetaKnightPushEnd_Coll, rdMetaKnightPushEnd_PostColl, rdMetaKnightPushEnd_Cam } },
    { RDMETAKNIGHTMOTION_PUSHFORWARD, 0, { rdMetaKnightPushForward_Anim, rdMetaKnightPushForward_Input, rdMetaKnightPushForward_Phys, rdMetaKnightPushForward_Coll, rdMetaKnightPushForward_PostColl, rdMetaKnightPushForward_Cam } },
    { RDMETAKNIGHTMOTION_QUICKSPINTURNL, 0, { rdMetaKnightQuickSpinTurn_Anim, rdMetaKnightQuickSpinTurn_Input, rdMetaKnightQuickSpinTurn_Phys, rdMetaKnightQuickSpinTurn_Coll, rdMetaKnightQuickSpinTurn_PostColl, rdMetaKnightQuickSpinTurn_Cam } },
    { RDMETAKNIGHTMOTION_SPINTURNL, 0x110, { rdMetaKnightSpinTurn_Anim, rdMetaKnightSpinTurn_Input, rdMetaKnightSpinTurn_Phys, rdMetaKnightSpinTurn_Coll, rdMetaKnightSpinTurn_PostColl, rdMetaKnightSpinTurn_Cam } },
    { RDMETAKNIGHTMOTION_SPINTURNLEND, 0, { rdMetaKnightSpinTurnEnd_Anim, rdMetaKnightSpinTurnEnd_Input, rdMetaKnightSpinTurnEnd_Phys, rdMetaKnightSpinTurnEnd_Coll, rdMetaKnightSpinTurnEnd_PostColl, rdMetaKnightSpinTurnEnd_Cam } },
    { RDMOTION_REBOUNDR1, 0, { rdMetaKnightRebound_Anim, rdMetaKnightRebound_Input, rdMetaKnightRebound_Phys, rdMetaKnightRebound_Coll, rdMetaKnightRebound_PostColl, rdMetaKnightRebound_Cam } },
    { RDMOTION_LANDING, 0, { rdMetaKnightLanding_Anim, rdMetaKnightLanding_Input, rdMetaKnightLanding_Phys, rdMetaKnightLanding_Coll, rdMetaKnightLanding_PostColl, rdMetaKnightLanding_Cam } },
    { RDMOTION_DROPS, 0, { rdMetaKnightDrop_Anim, rdMetaKnightDrop_Input, rdMetaKnightDrop_Phys, rdMetaKnightDrop_Coll, rdMetaKnightDrop_PostColl, rdMetaKnightDrop_Cam } },
    { RDMOTION_FALLDEATH, 0, { rdMetaKnightFallDeath_Anim, rdMetaKnightFallDeath_Input, rdMetaKnightFallDeath_Phys, rdMetaKnightFallDeath_Coll, rdMetaKnightFallDeath_PostColl, rdMetaKnightFallDeath_Cam } },
    { RDMOTION_REBIRTH, 0, { rdMetaKnightRebirth_Anim, rdMetaKnightRebirth_Input, rdMetaKnightRebirth_Phys, rdMetaKnightRebirth_Coll, rdMetaKnightRebirth_PostColl, rdMetaKnightRebirth_Cam } },
    { RDMETAKNIGHTMOTION_SWORDATTACK1START, 0, { rdMetaKnightSwordAttack1Start_Anim, rdMetaKnightSwordAttack1Start_Input, rdMetaKnightSwordAttack1Start_Phys, rdMetaKnightSwordAttack1Start_Coll, rdMetaKnightSwordAttack1Start_PostColl, rdMetaKnightSwordAttack1Start_Cam } },
    { RDMETAKNIGHTMOTION_SWORDATTACK1, 0x117, { rdMetaKnightSwordAttack1_Anim, rdMetaKnightSwordAttack1_Input, rdMetaKnightSwordAttack1_Phys, rdMetaKnightSwordAttack1_Coll, rdMetaKnightSwordAttack1_PostColl, rdMetaKnightSwordAttack1_Cam } },
    { RDMETAKNIGHTMOTION_SWORDATTACK1END, 0, { rdMetaKnightSwordAttack1End_Anim, rdMetaKnightSwordAttack1End_Input, rdMetaKnightSwordAttack1End_Phys, rdMetaKnightSwordAttack1End_Coll, rdMetaKnightSwordAttack1End_PostColl, rdMetaKnightSwordAttack1End_Cam } },
    { RDMETAKNIGHTMOTION_SWORDATTACK2, 0x118, { rdMetaKnightSwordAttack2_Anim, rdMetaKnightSwordAttack2_Input, rdMetaKnightSwordAttack2_Phys, rdMetaKnightSwordAttack2_Coll, rdMetaKnightSwordAttack2_PostColl, rdMetaKnightSwordAttack2_Cam } },
    { RDMETAKNIGHTMOTION_SWORDATTACK2END, 0, { rdMetaKnightSwordAttack2End_Anim, rdMetaKnightSwordAttack2End_Input, rdMetaKnightSwordAttack2End_Phys, rdMetaKnightSwordAttack2End_Coll, rdMetaKnightSwordAttack2End_PostColl, rdMetaKnightSwordAttack2End_Cam } },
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

RdKindDesc rdMetaKnight_KindDesc = {
    rdMetaKnight_StateTable,
    NULL, NULL, NULL, fn_rdMetaKnight_LoadModel,
    rdMetaKnight_CopyAttr, rdMetaKnight_ReloadParam, fn_rdMetaKnight_GX, NULL,
    rdMetaKnight_DebugDraw, rdMetaKnight_OnStateChange, rdMetaKnight_AnimThink, rdMetaKnight_Input,
    rdMetaKnight_Trigger, rdMetaKnight_Attack, rdMetaKnight_GetMotionId, rdMetaKnight_SetDisplayChannelVisible,
    rdMetaKnight_RestoreColAnim, fn_rdMetaKnight_BoardEnter, rdMetaKnightReady_Enter, rdMetaKnight_RaceStart,
    rdMetaKnightRun_Enter, rdMetaKnight_EnterDefaultState, rdMetaKnight_DamageStart, rdMetaKnight_DamageEnd,
    rdMetaKnightRebirth_Enter
};

void fn_rdMetaKnight_LoadModel(RdWork* p) {
    Rider_RequestDisplayGroup(p, 0, 0);
    Rider_RequestDisplayGroup(p, 1, 0);
    Rider_RequestDisplayGroup(p, 2, 0);
    RiderKirby_SetMaterialColor(p, 0, p->color);
    RiderKirby_SetMaterialColor(p, 1, 0);
    RiderKirby_SetMaterialColor(p, 2, 0);
    p->kv.metaknight.dobjs.list = 0;
    p->kv.metaknight.cb_tick = 0;
    p->kv.metaknight.cb_input = 0;
    p->kv.metaknight.cb_trigger = 0;
    p->kv.metaknight.cb_attack = 0;
    p->no_copy_pickup = 1;
    p->no_powerup_pickup = 1;
    p->no_copy_shuffle = 1;
    p->kv.metaknight.swing_enabled = 0;
    p->has_wings = 1;
}

/* copy the rider data's attribute block (0x44 bytes) into the HSD_ObjAlloc'd RdWork.attr */
void rdMetaKnight_CopyAttr(RdWork* p) {
    *p->attr.metaknight = *(RdMetaKnightAttr*)p->data->attr;
}

void rdMetaKnight_ReloadParam(struct RdWork* p)
{
}

void fn_rdMetaKnight_GX(RdWork* p, u32 pass, MtxPtr vmtx)
{
}

void rdMetaKnight_UpdateMotionCapsule(RdWork* p) {
    collision_UpdateMotionDescFromModel(&p->motion_capsule, p->base_scale);
}

void rdMetaKnight_OnStateChange(struct RdWork* p)
{
}

void rdMetaKnight_AnimThink(RdWork* p) {
    if (p->kv.metaknight.cb_tick != NULL) {
        p->kv.metaknight.cb_tick(p);
    }
}

void rdMetaKnight_Input(RdWork* p) {
    if (p->kv.metaknight.cb_input != NULL) {
        p->kv.metaknight.cb_input(p);
    }
}

void rdMetaKnight_Trigger(RdWork* p) {
    if (p->kv.metaknight.cb_trigger != NULL) {
        p->kv.metaknight.cb_trigger(p);
    }
    if (Rider_IsOnMachine(p) != 0) {
        if (rdMetaKnightFallDeath_CheckEnter(p) != 0) {
            return;
        }
    }
}

void rdMetaKnight_Attack(RdWork* p) {
    if (p->kv.metaknight.cb_attack != NULL) {
        p->kv.metaknight.cb_attack(p);
    }
}

s32 rdMetaKnight_DebugDraw(RdWork* p, s32 pass) {
    if (p->draw_switch.hit_coll && Rider_CanUseAbility(p) != 0 && !p->kv.metaknight.attack_disabled && p->kv.metaknight.swing_cooldown == 0 &&
        Hit_DrawCapsule(&p->motion_capsule, pass, p->base_scale) != 0) {
        return 1;
    }
    return 0;
}

s32 rdMetaKnight_GetMotionId(RdWork* p, s32 anim) {
    return anim;
}

void rdMetaKnight_SetDisplayChannelVisible(RdWork* p, s32 ch, s32 on) {
    if (p->kv.metaknight.dobjs.list != NULL) {
        if (on != 0) {
            Rider_HideDisplayGroupChannel(&p->model_groups, ch, &p->dobjs);
            Rider_ShowDisplayGroupChannel(&p->kv.metaknight.groups, ch, &p->kv.metaknight.dobjs);
        } else {
            Rider_HideDisplayGroupChannel(&p->kv.metaknight.groups, ch, &p->kv.metaknight.dobjs);
        }
    }
}

void rdMetaKnight_DamageStart(RdWork* obj) {
    RiderKirby_SetFaceTexture(obj, 1, 3);
}

void rdMetaKnight_DamageEnd(RdWork* obj) {
    RiderKirby_SetFaceTexture(obj, 1, 0);
}

void fn_rdMetaKnight_BoardEnter(RdWork* p, s32 kind) {
    rdBoardEnd_Enter(p);
}

void rdMetaKnight_EnterDefaultState(RdWork* o) {
    rdMetaKnight_ResetAttack(o, 0);
    if (rdMetaKnightPushStart_CheckEnter(o) != 0) {
        return;
    }
    if (rdMetaKnightFly_CheckEnter(o) != 0) {
        return;
    }
    rdMetaKnightRun_Enter(o);
}

BOOL rdMetaKnightPushStart_CheckEnterFromFly(RdWork* p) {
    rdMetaKnight_ResetAttack(p, 0);
    if (rdMetaKnightPushStart_CheckEnter(p) != 0) {
        return TRUE;
    }
    return FALSE;
}

void rdMetaKnight_RestoreColAnim(struct RdWork* p)
{
}
