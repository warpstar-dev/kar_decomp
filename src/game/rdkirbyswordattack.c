#include "types.h"
#include "game/rider.h"
#include "game/rdwork.h"
#include "game/efrequest.h"

void rdKirbyCopySword_ResetAttack(RdWork* p, s32 a) {
    p->ability.sword.attack_disabled = 0;
    p->kv.kirby.cb_ability_attack = rdKirbySwordAttack1Start_CheckEnter;
    if (a != 0) {
        p->ability.sword.swing_cooldown = p->attr.kirby->sword_cooldown;
    } else {
        p->ability.sword.swing_cooldown = 0;
    }
    Rider_ActivateMotionCapsule(p, &p->attr.kirby->sword_coll);
}

void rdKirbySword_EnterNextAttack(RdWork* p) {
    switch (p->state) {
    case 0x55:
        rdKirbySwordAttack2_Enter(p);
        break;
    case 0x56:
        break;
    case 0x57:
        rdKirbySwordAttack3_Enter(p);
        break;
    }
}

void rdKirbySwordAttack1Start_Enter(RdWork* p) {
    Rider_ActionStateChange(p, 0x53, -1, 0, 0.0f, 1.0f, 0.0f);
    p->attack_effect = 0;
    p->ability.sword.attack_disabled = 1;
}

void rdKirbySwordAttack1Start_Anim(RdWork* p) {
    if (Rider_CheckAnimationEnd(p) != 0) {
        rdKirbySwordAttack1_Enter(p);
    }
}

void rdKirbySwordAttack1Start_Input(RdWork* p) {
    rdAttack_Input(p);
}

void rdKirbySwordAttack1Start_Phys(RdWork* p) {
    rdAttack_Phys(p);
}

void rdKirbySwordAttack1Start_Coll(RdWork* p) {
    rdAttack_Coll(p);
}

void rdKirbySwordAttack1Start_PostColl(RdWork* p) {
    rdAttack_PostColl(p);
}

void rdKirbySwordAttack1Start_Cam(RdWork* p) {
    rdAttack_Cam(p);
}

void rdKirbySwordAttack1_Enter(RdWork* p) {
    Rider_ActionStateChange(p, 0x54, -1, 0, 0.0f, 1.0f, 0.0f);
    p->pre_hitlag_cb = rdKirbySwordAttack_PreHitlag;
    p->post_hitlag_cb = rdKirbySwordAttack_PostHitlag;
    p->attack_effect = efRequest(p->gobj, EfKind_Swordattack1, p->ef_group[1], 0xC8, *(s32*)p->parts);
}

void rdKirbySwordAttack1_Anim(RdWork* p) {
    if (Rider_CheckAnimationEnd(p) != 0) {
        rdKirbySwordAttack1End_Enter(p);
    }
}

void rdKirbySwordAttack1_Input(RdWork* p) {
    rdAttack_Input(p);
}

void rdKirbySwordAttack1_Phys(RdWork* p) {
    rdAttack_Phys(p);
}

void rdKirbySwordAttack1_Coll(RdWork* p) {
    rdAttack_Coll(p);
}

void rdKirbySwordAttack1_PostColl(RdWork* p) {
    rdAttack_PostColl(p);
    Rider_StopAttackEffect(p);
}

void rdKirbySwordAttack1_Cam(RdWork* p) {
    rdAttack_Cam(p);
}

void rdKirbySwordAttack1End_Enter(RdWork* p) {
    Rider_ActionStateChange(p, 0x55, -1, 0, 0.0f, 1.0f, 0.0f);
    p->ability.sword.swing_cooldown = 0;
    p->ability.sword.attack_disabled = 0;
    p->kv.kirby.cb_ability_attack = rdKirbySword_CheckNextAttack;
    Rider_ActivateMotionCapsule(p, &p->attr.kirby->sword_swing_coll);
    p->attack_effect = 0;
}

void rdKirbySwordAttack1End_Anim(RdWork* p) {
    if (Rider_CheckAnimationEnd(p) != 0) {
        p->ability.sword.attack_disabled = 0;
        p->kv.kirby.cb_ability_attack = rdKirbySwordAttack1Start_CheckEnter;
        p->ability.sword.swing_cooldown = p->attr.kirby->sword_cooldown;
        Rider_ActivateMotionCapsule(p, &p->attr.kirby->sword_coll);
        rdKirby_EnterDefaultState(p);
    }
}

void rdKirbySwordAttack1End_Input(RdWork* p) {
    rdAttack_Input(p);
}

void rdKirbySwordAttack1End_Phys(RdWork* p) {
    rdAttack_Phys(p);
}

void rdKirbySwordAttack1End_Coll(RdWork* p) {
    rdAttack_Coll(p);
}

void rdKirbySwordAttack1End_PostColl(RdWork* p) {
    rdAttack_PostColl(p);
}

void rdKirbySwordAttack1End_Cam(RdWork* p) {
    rdAttack_Cam(p);
}

void rdKirbySwordAttack2_Enter(RdWork* p) {
    Rider_ActionStateChange(p, 0x56, -1, 0, 0.0f, 1.0f, 0.0f);
    p->pre_hitlag_cb = rdKirbySwordAttack_PreHitlag;
    p->post_hitlag_cb = rdKirbySwordAttack_PostHitlag;
    p->attack_effect = efRequest(p->gobj, EfKind_Swordattack2, p->ef_group[1], 0xC8, *(s32*)p->parts);
    p->ability.sword.attack_disabled = 1;
}

void rdKirbySwordAttack2_Anim(RdWork* p) {
    if (Rider_CheckAnimationEnd(p) != 0) {
        rdKirbySwordAttack2End_Enter(p);
    }
}

void rdKirbySwordAttack2_Input(RdWork* p) {
    rdAttack_Input(p);
}

void rdKirbySwordAttack2_Phys(RdWork* p) {
    rdAttack_Phys(p);
}

void rdKirbySwordAttack2_Coll(RdWork* p) {
    rdAttack_Coll(p);
}

void rdKirbySwordAttack2_PostColl(RdWork* p) {
    rdAttack_PostColl(p);
    Rider_StopAttackEffect(p);
}

void rdKirbySwordAttack2_Cam(RdWork* p) {
    rdAttack_Cam(p);
}

void rdKirbySwordAttack2End_Enter(RdWork* p) {
    Rider_ActionStateChange(p, 0x57, -1, 0, 0.0f, 1.0f, 0.0f);
    p->ability.sword.swing_cooldown = 0;
    p->ability.sword.attack_disabled = 0;
    p->kv.kirby.cb_ability_attack = rdKirbySword_CheckNextAttack;
    Rider_ActivateMotionCapsule(p, &p->attr.kirby->sword_swing_coll);
    p->attack_effect = 0;
}

void rdKirbySwordAttack2End_Anim(RdWork* p) {
    if (Rider_CheckAnimationEnd(p) != 0) {
        p->ability.sword.attack_disabled = 0;
        p->kv.kirby.cb_ability_attack = rdKirbySwordAttack1Start_CheckEnter;
        p->ability.sword.swing_cooldown = p->attr.kirby->sword_cooldown;
        Rider_ActivateMotionCapsule(p, &p->attr.kirby->sword_coll);
        rdKirby_EnterDefaultState(p);
    }
}

void rdKirbySwordAttack2End_Input(RdWork* p) {
    rdAttack_Input(p);
}

void rdKirbySwordAttack2End_Phys(RdWork* p) {
    rdAttack_Phys(p);
}

void rdKirbySwordAttack2End_Coll(RdWork* p) {
    rdAttack_Coll(p);
}

void rdKirbySwordAttack2End_PostColl(RdWork* p) {
    rdAttack_PostColl(p);
}

void rdKirbySwordAttack2End_Cam(RdWork* p) {
    rdAttack_Cam(p);
}

void rdKirbySwordAttack3_Enter(RdWork* p) {
    Rider_ActionStateChange(p, 0x58, -1, 0, 0.0f, 1.0f, 0.0f);
    p->pre_hitlag_cb = rdKirbySwordAttack_PreHitlag;
    p->post_hitlag_cb = rdKirbySwordAttack_PostHitlag;
    p->attack_effect = efRequest(p->gobj, EfKind_Swordattack3, p->ef_group[1], 0xC8, *(s32*)p->parts);
    p->ability.sword.attack_disabled = 1;
}

void rdKirbySwordAttack3_Anim(RdWork* p) {
    if (Rider_CheckAnimationEnd(p) != 0) {
        rdKirbySwordAttack3End_Enter(p);
    }
}

void rdKirbySwordAttack3_Input(RdWork* p) {
    rdAttack_Input(p);
}

void rdKirbySwordAttack3_Phys(RdWork* p) {
    rdAttack_Phys(p);
}

void rdKirbySwordAttack3_Coll(RdWork* p) {
    rdAttack_Coll(p);
}

void rdKirbySwordAttack3_PostColl(RdWork* p) {
    rdAttack_PostColl(p);
    Rider_StopAttackEffect(p);
}

void rdKirbySwordAttack3_Cam(RdWork* p) {
    rdAttack_Cam(p);
}

void rdKirbySwordAttack3End_Enter(RdWork* p) {
    p->cmd_vars[0] = 0;
    Rider_ActionStateChange(p, 0x59, -1, 0, 0.0f, 1.0f, 0.0f);
    p->ability.sword.attack_disabled = 0;
    p->kv.kirby.cb_ability_attack = rdKirbySwordAttack1Start_CheckEnter;
    p->ability.sword.swing_cooldown = 0;
    Rider_ActivateMotionCapsule(p, &p->attr.kirby->sword_coll);
    p->ability.sword.attack_disabled = 1;
}

void rdKirbySwordAttack3End_Anim(RdWork* p) {
    if (p->cmd_vars[0] != 0) {
        p->ability.sword.attack_disabled = 0;
        p->cmd_vars[0] = 0;
    }
    if (Rider_CheckAnimationEnd(p) != 0) {
        p->ability.sword.attack_disabled = 0;
        p->kv.kirby.cb_ability_attack = rdKirbySwordAttack1Start_CheckEnter;
        p->ability.sword.swing_cooldown = p->attr.kirby->sword_cooldown;
        Rider_ActivateMotionCapsule(p, &p->attr.kirby->sword_coll);
        rdKirby_EnterDefaultState(p);
    }
}

void rdKirbySwordAttack3End_Input(RdWork* p) {
    rdAttack_Input(p);
}

void rdKirbySwordAttack3End_Phys(RdWork* p) {
    rdAttack_Phys(p);
}

void rdKirbySwordAttack3End_Coll(RdWork* p) {
    rdAttack_Coll(p);
}

void rdKirbySwordAttack3End_PostColl(RdWork* p) {
    rdAttack_PostColl(p);
}

void rdKirbySwordAttack3End_Cam(RdWork* p) {
    rdAttack_Cam(p);
}

void rdKirbySwordAttack_PreHitlag(RdWork* p) {
    p->attack_effect_stop = 1;
}

void rdKirbySwordAttack_PostHitlag(RdWork* p) {
    Rider_ReleaseEffectAnim(p->attack_effect);
}
