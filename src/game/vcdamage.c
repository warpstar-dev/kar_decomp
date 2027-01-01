#include "types.h"
#include "dolphin/mtxtypes.h"
#include "dolphin/mtx.h"
#include "game/vcdata.h"
#include "game/vcwork.h"
#include "game/plclearcheckerlib.h"
#include "game/machine.h"
#include "game/gmglobal.h"

s32 vcIsHPLow(VcWork* p) {
    if (p->hp < stc_vcCommonParam->low_hp_ratio * p->param.hp_max) {
        return 1;
    }
    return 0;
}

void Machine_GiveDamage(VcWork* p, f32 f, HitDamage* damage) {
    p->dmg_accumulator += f;
    if (p->dmg_accumulator > 9999.0f) {
        p->dmg_accumulator = 9999.0f;
    }
    if (gmIsDamageEnabled() != 0) {
        p->hp -= f;
        if (p->hp <= 0.0f) {
            p->hp = 0.0f;
            plRecordKO(vcGetRiderPly(p), &p->atk_rec, p->kind, p->machine_kind);
        }
        if (vcIsHPLow(p)) {
            vcApplyColAnim(p, 0x30, 0);
        }
    }
    vcDropPatches(p, damage, p->stats.a, f);
}

void vcUpdateHeal(VcWork* p) {
    f32 d;
    s32 low;
    if (p->heal_pending > 0.0f) {
        if (p->heal_pending >= 1.0f) {
            d = 1.0f;
            p->heal_pending = p->heal_pending - 1.0f;
        } else {
            d = p->heal_pending;
            p->heal_pending = 0.0f;
        }
        if (p->dmg_accumulator > 0.0f) {
            p->dmg_accumulator = p->dmg_accumulator - d;
            if (p->dmg_accumulator < 0.0f) {
                p->dmg_accumulator = 0.0f;
            }
        }
        if (gmIsDamageEnabled() != 0) {
            low = vcIsHPLow(p);
            p->hp += d;
            if (p->hp >= p->param.hp_max) {
                p->hp = p->param.hp_max;
                p->heal_pending = 0.0f;
            }
            if (low && !vcIsHPLow(p)) {
                vcEndColAnim(p, 0x30);
            }
        }
    }
    if (p->heal_frames != 0) {
        p->heal_frames = p->heal_frames - 1;
        if (p->heal_frames == 0) {
            vcEndColAnim(p, 5);
            vcStopRumble(p, 0x1A);
        }
    }
}

void vcStartHeal(VcWork* p, f32 f, s32 b) {
    s32 n;
    s32 m;
    f32 r;
    p->heal_pending = p->heal_pending + f;
    if (gmIsDamageEnabled() != 0) {
        r = p->param.hp_max - p->hp;
        if (r < f) {
            f = r;
        }
    }
    m = stc_vcCommonParam->heal_frames_min;
    if (f < m) {
        n = m;
    } else {
        n = f;
    }
    if (p->heal_frames == 0) {
        vcApplyColAnim(p, 5, 0);
        if (b == 1) {
            vcStartRumble(p, 0x1A, -2);
        }
    }
    if (n > p->heal_frames) {
        p->heal_frames = n;
    }
}

void vcStartFullHeal(VcWork* p) {
    s32 n;
    f32 r;
    f32 f = 9999.0f;
    p->heal_pending = p->heal_pending + f;
    if (gmIsDamageEnabled() != 0) {
        r = p->param.hp_max - p->hp;
        if (r < 9999.0f) {
            f = r;
        }
    }
    n = (f < stc_vcCommonParam->heal_frames_min) ? stc_vcCommonParam->heal_frames_min : (s32)f;
    if (p->heal_frames == 0) {
        vcApplyColAnim(p, 5, 0);
    }
    if (n > p->heal_frames) {
        p->heal_frames = n;
    }
}

void vcSetDamage(VcWork* p, HitDamage* damage, s32 lvl, f32 scale) {
    Vec3 d;
    Vec3 v;
    s32 eff;
    s32 kind;
    s32 n;
    s32 dir;
    s32 lv;
    s32 a;
    f32 s;
    p->damage.taken = damage->taken;
    kind = damage->kind;
    p->damage.kind = kind;
    n = damage->amount * stc_vcCommonParam->damage_frames_scale;
    if (n == 0) {
        n = 1;
    }
    p->damage.frames = (f32)n * scale;
    if (lvl == -1) {
        if ((f32)n < stc_vcCommonParam->damage_level_frames[0]) {
            lvl = 0;
        } else if ((f32)n < stc_vcCommonParam->damage_level_frames[1]) {
            lvl = 1;
        } else {
            lvl = 2;
        }
        p->damage.level = lvl;
    } else {
        p->damage.level = lvl;
    }
    d = damage->attack_vector;
    s = p->forward.x * d.x + p->forward.y * d.y + p->forward.z * d.z;
    if (s > 0.5f) {
        dir = 3;
    } else if (s < -0.5f) {
        dir = 2;
    } else if (p->side.x * d.x + p->side.y * d.y + p->side.z * d.z > 0.0f) {
        dir = 1;
    } else {
        dir = 0;
    }
    p->damage.dir = dir;
    p->hit_stun = 1;
    lv = p->damage.level;
    if (damage->taken) {
        switch (kind) {
        case 1:
            a = lv + 8;
            break;
        case 2:
            a = lv + 0xB;
            break;
        case 4:
            goto skip;
        default:
            a = 4;
            break;
        }
        vcApplyColAnim(p, a, 0);
    }
skip:
    if (damage->taken) {
        eff = 0;
        switch (kind) {
        case 1:
            eff = 8;
            break;
        case 2:
            eff = 9;
            break;
        case 4:
            eff = 0xA;
            break;
        }
        if (eff != 0 && p->rider_gobj != NULL) {
            vcApplyCamFlash(p, eff, 0, 0, vcGetRiderPly(p));
        }
    }
    v = damage->knockback_dir;
    s = damage->amount * p->param.knockback_scale;
    p->knockback_vel.x = v.x * s;
    p->knockback_vel.y = v.y * s;
    p->knockback_vel.z = v.z * s;
    vcGiveIntangibility(p, stc_vcCommonParam->damage_intangible_frames[p->damage.level]);
}

/* the damage reactions by HitDamage.kind (vcActionDamage_Enter .. vcActionDamageNumb_Enter) */
void (*vcActionDamage_EnterTable[10])(VcWork* p, HitDamage* q) = {
    vcActionDamage_Enter,
    vcActionDamageFire_Enter,
    vcActionDamageElec_Enter,
    vcActionDamageCutup_Enter,
    vcActionDamageIce_Enter,
    vcActionDamageSleep_Enter,
    vcActionDamageSpin_Enter,
    vcActionDamageNumb_Enter,
    NULL,
    NULL,
};

static void vcEnterDamage(VcWork* p, HitDamage* q) {
    s32 flag;
    if (p->damaged && p->damage.kind == 4) {
        flag = 1;
    } else {
        flag = 0;
    }
    vcApplyHitSpeedLoss(p);
    vcSetDamage(p, q, -1, 1.0f);
    if (flag) {
        vcReduceIceTimer(p, q);
    } else {
        vcActionDamage_EnterTable[p->damage.kind](p, q);
    }
    p->damaged = 1;
    p->damage.react = 1;
    p->no_trail |= 2;
    p->no_body_attack |= 2;
    p->no_machine_bump |= 2;
}

#pragma push
#pragma dont_inline on

void vcInterruptByDamage(VcWork* p, HitDamage* damage) {
    vcRunInterruptCallbacks(p);
    vcEnterDamage(p, damage);
}

#pragma pop

void vcApplyHitSpeedLoss(VcWork* p) {
    f32 lim;
    f32 mag;
    f32 s;
    lim = p->param.hit_speed_loss;
    lim *= p->param.defense;
    lim *= p->damage_brake_scale;
    mag = PSVECMag(&p->vel);
    if (mag < lim) {
        p->vel.x = p->vel.y = p->vel.z = 0.0f;
    } else if (mag > 1e-05f) {
        s = -lim / mag;
        p->vel.x = p->vel.x * s + p->vel.x;
        p->vel.y = p->vel.y * s + p->vel.y;
        p->vel.z = p->vel.z * s + p->vel.z;
    }
}

void vcActionDamage_UpdateHitStun(VcWork* p) {
    if (p->damage.frames != 0) {
        p->damage.frames--;
    }
    if (p->hit_stun && p->damage.frames == 0) {
        p->hit_stun = 0;
    }
    if (!p->hit_stun && p->motion2.ended) {
        vcResetAction(p);
    }
}

void vcApplyDamageBrake(VcWork* p) {
    vcApplyBrake(p, p->damage_brake_scale * (p->param.damage_brake * p->param.defense));
}
