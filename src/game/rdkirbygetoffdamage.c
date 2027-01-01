#include "types.h"
#include "sysdolphin/baselib/random.h"
#include "game/rider.h"
#include "game/rdwork.h"
#include "game/rdstate.h"
#include "game/hitcoll.h"

s32 Rider_GetDamageLevel(RdWork* p, f32 f) {
    RdKirbyAttr* d = p->attr.kirby;
    if (f < d->damage_level_frames[0]) return 0;
    if (f < d->damage_level_frames[1]) return 1;
    if (f < d->damage_level_frames[2]) return 2;
    return 3;
}

/* Kirby's walking damage motions for the GetOff_Damage / DamageFire / DamageCutup / DamageSpin states (k = 0xD..0x10):
 * the level-1 motion of each, + the mv.co.damage_level index */
s32 rdKirbyGetOffDamage_MotionTable[4] = {RDKIRBYMOTION_WKDAMAGE1, RDKIRBYMOTION_WKDAMAGEFIRE1, RDKIRBYMOTION_WKDAMAGECUTUP1,
                                          RDKIRBYMOTION_WKDAMAGESPIN1};

s32 rdKirbyGetOffDamage_SelectMotion(RdWork* p, s32 k) {
    s32 idx = (p->mv.co.damage_level);
    s32 r = rdKirbyGetOffDamage_MotionTable[0];
    if (Rider_IsDamageIce(p) != 0 && p->state == RDSTATE_GETOFFDAMAGEICE) {
        r = p->motion_id;
    } else {
        switch (k) {
        case RDSTATE_GETOFFDAMAGE:
            if (idx == 3) r = RDMOTION_GETOFFDAMAGEFLY;
            else r = rdKirbyGetOffDamage_MotionTable[0] + idx;
            break;
        case RDSTATE_GETOFFDAMAGEFIRE:
            if (idx == 3) r = RDMOTION_GETOFFDAMAGEFIREFLY;
            else r = rdKirbyGetOffDamage_MotionTable[1] + idx;
            break;
        case RDSTATE_GETOFFDAMAGECUTUP:
            if (idx == 3) r = RDMOTION_GETOFFDAMAGECUTUPFLY;
            else r = rdKirbyGetOffDamage_MotionTable[2] + idx;
            break;
        case RDSTATE_GETOFFDAMAGESPIN:
            if (idx == 3) r = RDMOTION_GETOFFDAMAGESPINFLY;
            else r = rdKirbyGetOffDamage_MotionTable[3] + idx;
            break;
        case RDSTATE_GETOFFDAMAGEICE:
            if (p->state == RDSTATE_GETOFFDAMAGEICE) r = p->motion_id;
            else r = HSD_Randi(4) + RDKIRBYMOTION_WKDAMAGEICE1;
            break;
        case RDSTATE_GETOFFDAMAGENUMB:
            r = HSD_Randi(4) + RDKIRBYMOTION_WKDAMAGENUMB1;
            break;
        case RDSTATE_GETOFFDAMAGEELEC:
            r = HSD_Randi(4) + RDKIRBYMOTION_WKDAMAGEELEC1;
            break;
        }
    }
    return r;
}

void rdKirbyGetOffDamage_Start(RdWork* p, HitDamage* damage) {
    s32 c;
    s32 a;
    s32 b;
    p->mv.co.damage_level = 0;
    if (damage->kind == 5) {
        if (Rider_CheckUnableAbility(p) == 0 && Rider_IsSleeping(p) == 0) {
            Rider_RunInterruptCallbacks(p);
            rdKirbyWkSleepStart_Enter(p);
            p->unable_ability = 1;
        }
    } else {
        p->cmd_vars[2] = 0;
        a = Rider_IsDamageIce(p);
        b = Rider_IsDamageSpin(p);
        c = rdGetOffDamage_SelectState(p, damage);
        rdKirbyGetOffDamage_SetDamage(p, damage);
        rdGetOffDamage_EnterState(p, c, rdKirbyGetOffDamage_SelectMotion(p, c));
        rdGetOffDamage_StartIceOrSpin(p, damage, a, b);
    }
}

void rdKirbyGetOffDamage_End(RdWork* p) {
    switch (p->mv.co.damage_level) {
    case 0:
    case 1:
        if (p->ground_or_air == 0) {
            if (Rider_IsInWater(p) != 0) {
                rdKirbyWaterWait_Start(p);
            } else {
                rdKirbyWait_Enter(p);
            }
        } else {
            rdKirbyFall_Start(p);
        }
        break;
    case 2:
        if (p->ground_or_air == 0) {
            rdGetOffDownWait_Enter(p);
        } else {
            Rider_DamageEnd(p);
            rdGetOffDamageFall_Start(p);
        }
        break;
    }
}
