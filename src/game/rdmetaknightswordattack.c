#include "types.h"
#include "game/rider.h"
#include "game/flagbits.h"
#include "game/rdwork.h"
#include "game/efrequest.h"
#include "game/rdstate.h"

#define ASC(p, a, an) Rider_ActionStateChange(p, a, an, 0, 0.0f, 1.0f, 0.0f)

void rdMetaKnightSword_OnDamage(RdWork* p, struct HitDamage* damage) {
    p->kv.metaknight.attack_disabled = 1;
    p->ability_on_damage = 0;
}

void rdMetaKnightSword_OnInterrupt(RdWork* p) {
    p->kv.metaknight.attack_disabled = 1;
    p->ability_on_interrupt = 0;
}

void rdMetaKnight_ResetAttack(RdWork* p, s32 x) {
    p->kv.metaknight.attack_disabled = 0;
    p->kv.metaknight.cb_attack = rdMetaKnightSwordAttack1Start_CheckEnter;
    p->kv.metaknight.cb_tick = rdMetaKnightSword_Tick;
    p->kv.metaknight.cb_trigger = rdMetaKnightSword_Trigger;
    p->ability_on_interrupt = rdMetaKnightSword_OnInterrupt;
    p->ability_on_damage = rdMetaKnightSword_OnDamage;
    if (x != 0) {
        p->kv.metaknight.swing_cooldown = p->attr.metaknight->swing_cooldown;
    } else {
        p->kv.metaknight.swing_cooldown = 0;
    }
    rdMetaKnight_ActivateMotionCapsule(p, &p->attr.metaknight->sword_coll);
}

void fn_rdMetaKnightSwordAttack2_OnOverlap(struct RdWork* p) {
    rdMetaKnightSwordAttack2_Enter(p);
}

void rdMetaKnightSwordAttack1Start_Enter(RdWork* p) {
    if (p->button & 0x100) {
        p->kv.metaknight.swing_motion_ofs = 5;
    } else {
        p->kv.metaknight.swing_motion_ofs = 0;
    }
    ASC(p, 0x35, p->kv.metaknight.swing_motion_ofs + RDMETAKNIGHTMOTION_SWORDATTACK1START);
    p->attack_effect = 0;
    p->kv.metaknight.attack_disabled = 1;
}

void rdMetaKnightSwordAttack1Start_Anim(RdWork* p) {
    if (Rider_CheckAnimationEnd(p) != 0) {
        rdMetaKnightSwordAttack1_Enter(p);
    }
}

void rdMetaKnightSwordAttack1Start_Input(struct RdWork* p) {
    rdAttack_Input(p);
}

void rdMetaKnightSwordAttack1Start_Phys(struct RdWork* p) {
    rdAttack_Phys(p);
}

void rdMetaKnightSwordAttack1Start_Coll(struct RdWork* p) {
    rdAttack_Coll(p);
}

void rdMetaKnightSwordAttack1Start_PostColl(struct RdWork* p) {
    rdAttack_PostColl(p);
}

void rdMetaKnightSwordAttack1Start_Cam(struct RdWork* p) {
    rdAttack_Cam(p);
}

void rdMetaKnightSwordAttack1_Enter(RdWork* p) {
    ASC(p, 0x36, p->kv.metaknight.swing_motion_ofs + 0x71);
    p->pre_hitlag_cb = rdMetaKnightSwordAttack_PreHitlag;
    p->post_hitlag_cb = rdMetaKnightSwordAttack_PostHitlag;
    p->attack_effect = efRequest(p->gobj, EfKind_Swordattack1, p->ef_group[1], 0xC8, *(s32*)p->parts);
}

void rdMetaKnightSwordAttack1_Anim(RdWork* p) {
    if (Rider_CheckAnimationEnd(p) != 0) {
        rdMetaKnightSwordAttack1End_Enter(p);
    }
}

void rdMetaKnightSwordAttack1_Input(struct RdWork* p) {
    rdAttack_Input(p);
}

void rdMetaKnightSwordAttack1_Phys(struct RdWork* p) {
    rdAttack_Phys(p);
}

void rdMetaKnightSwordAttack1_Coll(struct RdWork* p) {
    rdAttack_Coll(p);
}

void rdMetaKnightSwordAttack1_PostColl(RdWork* p) {
    rdAttack_PostColl(p);
    Rider_StopAttackEffect(p);
}

void rdMetaKnightSwordAttack1_Cam(struct RdWork* p) {
    rdAttack_Cam(p);
}

void rdMetaKnightSwordAttack1End_Enter(RdWork* p) {
    ASC(p, 0x37, p->kv.metaknight.swing_motion_ofs + 0x72);
    p->kv.metaknight.swing_cooldown = 0;
    p->kv.metaknight.attack_disabled = 0;
    p->kv.metaknight.cb_attack = rdMetaKnightSwordAttack2_CheckEnter;
    rdMetaKnight_ActivateMotionCapsule(p, &p->attr.metaknight->sword_swing_coll);
    p->attack_effect = 0;
}

void rdMetaKnightSwordAttack1End_Anim(RdWork* p) {
    if (Rider_CheckAnimationEnd(p) != 0) {
        rdMetaKnight_DisableAttack(p);
        rdMetaKnight_EnterDefaultState(p);
        p->kv.metaknight.swing_cooldown = p->attr.metaknight->swing_cooldown;
    }
}

void rdMetaKnightSwordAttack1End_Input(struct RdWork* p) {
    rdAttack_Input(p);
}

void rdMetaKnightSwordAttack1End_Phys(struct RdWork* p) {
    rdAttack_Phys(p);
}

void rdMetaKnightSwordAttack1End_Coll(struct RdWork* p) {
    rdAttack_Coll(p);
}

void rdMetaKnightSwordAttack1End_PostColl(struct RdWork* p) {
    rdAttack_PostColl(p);
}

void rdMetaKnightSwordAttack1End_Cam(struct RdWork* p) {
    rdAttack_Cam(p);
}

void rdMetaKnightSwordAttack2_Enter(RdWork* p) {
    p->cmd_vars[1] = 0;
    ASC(p, 0x38, p->kv.metaknight.swing_motion_ofs + 0x73);
    p->kv.metaknight.attack_disabled = 1;
}

void rdMetaKnightSwordAttack2_Anim(RdWork* p) {
    if (p->cmd_vars[1] != 0) {
        p->attack_effect = efRequest(p->gobj, EfKind_Swordattack2, p->ef_group[1], 0xC8, *(s32*)p->parts);
        p->pre_hitlag_cb = rdMetaKnightSwordAttack_PreHitlag;
        p->post_hitlag_cb = rdMetaKnightSwordAttack_PostHitlag;
        p->cmd_vars[1] = 0;
    }
    if (Rider_CheckAnimationEnd(p) != 0) {
        rdMetaKnightSwordAttack2End_Enter(p);
    }
}

void rdMetaKnightSwordAttack2_Input(struct RdWork* p) {
    rdAttack_Input(p);
}

void rdMetaKnightSwordAttack2_Phys(struct RdWork* p) {
    rdAttack_Phys(p);
}

void rdMetaKnightSwordAttack2_Coll(struct RdWork* p) {
    rdAttack_Coll(p);
}

void rdMetaKnightSwordAttack2_PostColl(RdWork* p) {
    rdAttack_PostColl(p);
    Rider_StopAttackEffect(p);
}

void rdMetaKnightSwordAttack2_Cam(struct RdWork* p) {
    rdAttack_Cam(p);
}

void rdMetaKnightSwordAttack2End_Enter(RdWork* p) {
    p->cmd_vars[0] = 0;
    ASC(p, 0x39, p->kv.metaknight.swing_motion_ofs + 0x74);
    p->kv.metaknight.attack_disabled = 0;
    p->kv.metaknight.cb_attack = rdMetaKnightSwordAttack1Start_CheckEnter;
    p->kv.metaknight.cb_tick = rdMetaKnightSword_Tick;
    p->kv.metaknight.cb_trigger = rdMetaKnightSword_Trigger;
    p->ability_on_interrupt = rdMetaKnightSword_OnInterrupt;
    p->ability_on_damage = rdMetaKnightSword_OnDamage;
    p->kv.metaknight.swing_cooldown = 0;
    rdMetaKnight_ActivateMotionCapsule(p, &p->attr.metaknight->sword_coll);
    p->attack_effect = 0;
    p->kv.metaknight.attack_disabled = 1;
}

void rdMetaKnightSwordAttack2End_Anim(RdWork* p) {
    if (p->cmd_vars[0] != 0) {
        p->kv.metaknight.attack_disabled = 0;
        p->cmd_vars[0] = 0;
    }
    if (Rider_CheckAnimationEnd(p) != 0) {
        rdMetaKnight_DisableAttack(p);
        rdMetaKnight_EnterDefaultState(p);
        p->kv.metaknight.swing_cooldown = p->attr.metaknight->swing_cooldown;
    }
}

void rdMetaKnightSwordAttack2End_Input(struct RdWork* p) {
    rdAttack_Input(p);
}

void rdMetaKnightSwordAttack2End_Phys(struct RdWork* p) {
    rdAttack_Phys(p);
}

void rdMetaKnightSwordAttack2End_Coll(struct RdWork* p) {
    rdAttack_Coll(p);
}

void rdMetaKnightSwordAttack2End_PostColl(struct RdWork* p) {
    rdAttack_PostColl(p);
}

void rdMetaKnightSwordAttack2End_Cam(struct RdWork* p) {
    rdAttack_Cam(p);
}

void rdMetaKnightSwordAttack_PreHitlag(RdWork* p) {
    p->attack_effect_stop = 1;
}

void rdMetaKnightSwordAttack_PostHitlag(RdWork* p) {
    Rider_ReleaseEffectAnim(p->attack_effect);
}
