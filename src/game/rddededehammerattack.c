#include "types.h"
#include "game/rider.h"
#include "game/rdwork.h"
#include "game/efrequest.h"
#include "game/rdstate.h"

void rdDededeHammer_OnDamage(RdWork* p, struct HitDamage* damage) {
    p->kv.dedede.attack_disabled = 1;
    Rider_RequestDisplayGroup(p, 2, -1);
    Rider_ApplyDisplayGroup(p, 2);
    p->ability_on_damage = 0;
}

void rdDededeHammer_OnInterrupt(RdWork* p) {
    p->kv.dedede.attack_disabled = 1;
    Rider_RequestDisplayGroup(p, 2, -1);
    Rider_ApplyDisplayGroup(p, 2);
    p->ability_on_interrupt = 0;
}

void rdDedede_ResetAttack(RdWork* p, s32 f) {
    p->kv.dedede.attack_disabled = 0;
    p->kv.dedede.cb_attack = rdDededeHammerAttack1Start_CheckEnter;
    p->kv.dedede.cb_tick = rdDededeHammer_Tick;
    p->kv.dedede.cb_trigger = rdDededeHammer_Trigger;
    p->ability_on_interrupt = rdDededeHammer_OnInterrupt;
    p->ability_on_damage = rdDededeHammer_OnDamage;
    if (f != 0) {
        p->kv.dedede.swing_cooldown = p->attr.dedede->swing_cooldown;
    } else {
        p->kv.dedede.swing_cooldown = 0;
    }
    rdDedede_ActivateMotionCapsule(p, &p->attr.dedede->hammer_coll);
}

void fn_rdDededeHammerAttack2_OnOverlap(struct RdWork* p) {
    rdDededeHammerAttack2_Enter(p);
}

void rdDededeHammerAttack1Start_Enter(RdWork* p) {
    Rider_RequestDisplayGroup(p, 2, 0);
    Rider_ApplyDisplayGroup(p, 2);
    Rider_ActionStateChange(p, 0x34, p->kv.dedede.swing_motion_ofs + RDDEDEDEMOTION_HAMMERATTACK1START, 0, 0.0f, 1.0f, 0.0f);
    p->attack_effect = 0;
    p->kv.dedede.attack_disabled = 1;
}

void rdDededeHammerAttack1Start_Anim(RdWork* p) {
    if (Rider_CheckAnimationEnd(p) != 0) {
        rdDededeHammerAttack1_Enter(p);
    }
}

void rdDededeHammerAttack1Start_Input(RdWork* p) {
    rdAttack_Input(p);
}

void rdDededeHammerAttack1Start_Phys(RdWork* p) {
    rdAttack_Phys(p);
}

void rdDededeHammerAttack1Start_Coll(RdWork* p) {
    rdAttack_Coll(p);
}

void rdDededeHammerAttack1Start_PostColl(RdWork* p) {
    rdAttack_PostColl(p);
}

void rdDededeHammerAttack1Start_Cam(RdWork* p) {
    rdAttack_Cam(p);
}

void rdDededeHammerAttack1_Enter(RdWork* p) {
    f32 f;
    Rider_ActionStateChange(p, 0x35, p->kv.dedede.swing_motion_ofs + RDDEDEDEMOTION_HAMMERATTACK1, 0, 0.0f, 1.0f, 0.0f);
    p->pre_hitlag_cb = rdDededeHammerAttack_PreHitlag;
    p->post_hitlag_cb = rdDededeHammerAttack_PostHitlag;
    f = p->base_scale * p->model_scale;
    p->attack_effect = efRequest(p->gobj, EfKind_Dededehammer, p->ef_group[1], 0xD6, p->parts[0].jobj, 1, &f);
}

void rdDededeHammerAttack1_Anim(RdWork* p) {
    if (Rider_CheckAnimationEnd(p) != 0) {
        rdDededeHammerAttack1End_Enter(p);
    }
}

void rdDededeHammerAttack1_Input(RdWork* p) {
    rdAttack_Input(p);
}

void rdDededeHammerAttack1_Phys(RdWork* p) {
    rdAttack_Phys(p);
}

void rdDededeHammerAttack1_Coll(RdWork* p) {
    rdAttack_Coll(p);
}

void rdDededeHammerAttack1_PostColl(RdWork* p) {
    rdAttack_PostColl(p);
    Rider_StopAttackEffect(p);
}

void rdDededeHammerAttack1_Cam(RdWork* p) {
    rdAttack_Cam(p);
}

void rdDededeHammerAttack1End_Enter(RdWork* p) {
    Rider_ActionStateChange(p, 0x36, p->kv.dedede.swing_motion_ofs + RDDEDEDEMOTION_HAMMERATTACK1END, 0, 0.0f, 1.0f, 0.0f);
    p->kv.dedede.swing_cooldown = 0;
    p->kv.dedede.attack_disabled = 0;
    p->kv.dedede.cb_attack = rdDededeHammerAttack2_CheckEnter;
    rdDedede_ActivateMotionCapsule(p, &p->attr.dedede->hammer_swing_coll);
    p->attack_effect = 0;
}

void rdDededeHammerAttack1End_Anim(RdWork* p) {
    if (Rider_CheckAnimationEnd(p) != 0) {
        fn_rdDedede_DisableAttack(p);
        rdDedede_EnterDefaultState(p);
        p->kv.dedede.swing_cooldown = p->attr.dedede->swing_cooldown;
    }
}

void rdDededeHammerAttack1End_Input(RdWork* p) {
    rdAttack_Input(p);
}

void rdDededeHammerAttack1End_Phys(RdWork* p) {
    rdAttack_Phys(p);
}

void rdDededeHammerAttack1End_Coll(RdWork* p) {
    rdAttack_Coll(p);
}

void rdDededeHammerAttack1End_PostColl(RdWork* p) {
    rdAttack_PostColl(p);
}

void rdDededeHammerAttack1End_Cam(RdWork* p) {
    rdAttack_Cam(p);
}

void rdDededeHammerAttack2_Enter(RdWork* p) {
    p->cmd_vars[1] = 0;
    Rider_ActionStateChange(p, 0x37, p->kv.dedede.swing_motion_ofs + RDDEDEDEMOTION_HAMMERATTACK2, 0, 0.0f, 1.0f, 0.0f);
    p->kv.dedede.attack_disabled = 1;
}

void rdDededeHammerAttack2_Anim(RdWork* p) {
    f32 f;
    if (p->cmd_vars[1] != 0) {
        p->pre_hitlag_cb = rdDededeHammerAttack_PreHitlag;
        p->post_hitlag_cb = rdDededeHammerAttack_PostHitlag;
        f = p->base_scale * p->model_scale;
        p->attack_effect = efRequest(p->gobj, EfKind_Dededehammer, p->ef_group[1], 0xD6, p->parts[0].jobj, 3, &f);
        p->cmd_vars[1] = 0;
    }
    if (Rider_CheckAnimationEnd(p) != 0) {
        rdDededeHammerAttack2End_Enter(p);
    }
}

void rdDededeHammerAttack2_Input(RdWork* p) {
    rdAttack_Input(p);
}

void rdDededeHammerAttack2_Phys(RdWork* p) {
    rdAttack_Phys(p);
}

void rdDededeHammerAttack2_Coll(RdWork* p) {
    rdAttack_Coll(p);
}

void rdDededeHammerAttack2_PostColl(RdWork* p) {
    rdAttack_PostColl(p);
    Rider_StopAttackEffect(p);
}

void rdDededeHammerAttack2_Cam(RdWork* p) {
    rdAttack_Cam(p);
}

void rdDededeHammerAttack2End_Enter(RdWork* p) {
    p->cmd_vars[0] = 0;
    Rider_ActionStateChange(p, 0x38, p->kv.dedede.swing_motion_ofs + RDDEDEDEMOTION_HAMMERATTACK2END, 0, 0.0f, 1.0f, 0.0f);
    rdDedede_ResetAttack(p, 0);
    p->attack_effect = 0;
    p->kv.dedede.attack_disabled = 1;
}

void rdDededeHammerAttack2End_Anim(RdWork* p) {
    if (p->cmd_vars[0] != 0) {
        p->kv.dedede.attack_disabled = 0;
        p->cmd_vars[0] = 0;
    }
    if (Rider_CheckAnimationEnd(p) != 0) {
        fn_rdDedede_DisableAttack(p);
        rdDedede_EnterDefaultState(p);
        p->kv.dedede.swing_cooldown = p->attr.dedede->swing_cooldown;
    }
}

void rdDededeHammerAttack2End_Input(struct RdWork* p) {
    rdAttack_Input(p);
}

void rdDededeHammerAttack2End_Phys(struct RdWork* p) {
    rdAttack_Phys(p);
}

void rdDededeHammerAttack2End_Coll(struct RdWork* p) {
    rdAttack_Coll(p);
}

void rdDededeHammerAttack2End_PostColl(struct RdWork* p) {
    rdAttack_PostColl(p);
}

void rdDededeHammerAttack2End_Cam(struct RdWork* p) {
    rdAttack_Cam(p);
}

void rdDededeHammerAttack_PreHitlag(RdWork* p) {
    p->attack_effect_stop = 1;
}

void rdDededeHammerAttack_PostHitlag(RdWork* p) {
    Rider_ReleaseEffectAnim(p->attack_effect);
}
