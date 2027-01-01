#include "types.h"
#include "dolphin/mtxtypes.h"
#include "game/rdwork.h"
#include "game/cpdata.h"
#include "game/rider.h"
#include "game/plclearcheckerlib.h"
#include "game/rddata.h"
#include "game/rdstate.h"
#include "game/rdcommonstate.h"
#include "game/mpcoll.h"

void fn_Rider_CheerDamage(RdWork* d, s32 a) {
    cpCheerDamage(d->player, a);
}

s32 Rider_CheckToDieOnMachine(RdWork* o) {
    if (Rider_IsMachineKO(o)) {
        Rider_DieOnMachine(o);
        return 1;
    }
    return 0;
}

void Rider_AddDamage(RdWork* p, struct HitDamage* damage, f32 amount) {
    Vec3 v;
    p->damage = p->damage + amount;
    if (p->damage > 9999) {
        p->damage = 9999;
    }
    plRecordRiderDamage(p->player, p->damage, amount);
    rdCalcItemDropDir(damage, &p->forward, &v);
    Rider_DropPatchesByDamage(p, &p->center, &v, p->stats.a, amount);
}

void Rider_StartMachineDamage(RdWork* o) {
    Rider_RunDamageCallbacks(o, 0);
    cpCheerDamage(o->player, Rider_GetMachineDamageKind(o));
    Rider_EnterDamageState(o);
}

void Rider_RunDamageCallbacks(RdWork* p, struct HitDamage* damage) {
    RdDamageFn f;
    if ((f = p->state_on_damage) != NULL) {
        f(p, damage);
    }
    if ((f = p->ability_on_damage) != NULL) {
        f(p, damage);
    }
    if (p->kind == 0 && p->copy_kind != COPYKIND_NONE) {
        rdKirby_ReduceCopyTimerByDamage(p);
    }
}

void Rider_RunAbilityOnRecover(RdWork* p) {
    RdWorkFn f = p->ability_on_recover;
    if (f != NULL) {
        f(p);
    }
    p->ability_on_recover = NULL;
}

s32 Rider_CalcDamageTime(f32 x) {
    return x * stc_rdCommonParam->damage_timer_scale;
}

/* the damage states' motions: Rider_EnterDamageState picks [Rider_GetMachineDamageDir][Rider_GetMachineDamageLevel] */
s32 rdDamage_MotionTable[4][3] = {
    {RDMOTION_DAMAGEL1, RDMOTION_DAMAGEL2, RDMOTION_DAMAGEL3},
    {RDMOTION_DAMAGER1, RDMOTION_DAMAGER2, RDMOTION_DAMAGER3},
    {RDMOTION_DAMAGEF1, RDMOTION_DAMAGEF2, RDMOTION_DAMAGEF3},
    {RDMOTION_DAMAGEB1, RDMOTION_DAMAGEB2, RDMOTION_DAMAGEB3},
};
s32 rdDamageFire_MotionTable[4][3] = {
    {RDMOTION_DAMAGEFIREL1, RDMOTION_DAMAGEFIREL2, RDMOTION_DAMAGEFIREL3},
    {RDMOTION_DAMAGEFIRER1, RDMOTION_DAMAGEFIRER2, RDMOTION_DAMAGEFIRER3},
    {RDMOTION_DAMAGEFIREF1, RDMOTION_DAMAGEFIREF2, RDMOTION_DAMAGEFIREF3},
    {RDMOTION_DAMAGEFIREB1, RDMOTION_DAMAGEFIREB2, RDMOTION_DAMAGEFIREB3},
};
s32 rdDamageCutup_MotionTable[4][3] = {
    {RDMOTION_DAMAGECUTUPL1, RDMOTION_DAMAGECUTUPL2, RDMOTION_DAMAGECUTUPL3},
    {RDMOTION_DAMAGECUTUPR1, RDMOTION_DAMAGECUTUPR2, RDMOTION_DAMAGECUTUPR3},
    {RDMOTION_DAMAGECUTUPF1, RDMOTION_DAMAGECUTUPF2, RDMOTION_DAMAGECUTUPF3},
    {RDMOTION_DAMAGECUTUPB1, RDMOTION_DAMAGECUTUPB2, RDMOTION_DAMAGECUTUPB3},
};
s32 rdDamageSpin_MotionTable[3] = {RDMOTION_DAMAGESPIN1, RDMOTION_DAMAGESPIN2, RDMOTION_DAMAGESPIN3};

static void Rider_SelectDamageState(RdWork* o, s32* outType, s32* outId) {
    s32 kind;
    s32 n;
    if (Rider_IsDamageIce(o) && o->state == RDSTATE_DAMAGEICE) {
        *outType = RDSTATE_DAMAGEICE;
        *outId = o->motion_id;
        return;
    }
    kind = Rider_GetMachineDamageKind(o);
    n = Rider_GetMachineDamageAnim(o);
    switch (kind) {
    case 1:
        *outType = RDSTATE_DAMAGEFIRE;
        *outId = -1;
        break;
    case 3:
        *outType = RDSTATE_DAMAGECUTUP;
        *outId = -1;
        break;
    case 2:
        *outType = RDSTATE_DAMAGEELEC;
        *outId = n + 0x45;
        break;
    case 7:
        *outType = RDSTATE_DAMAGENUMB;
        *outId = n + 0x49;
        break;
    case 4:
        *outType = RDSTATE_DAMAGEICE;
        if (o->state == RDSTATE_DAMAGEICE) {
            *outId = o->motion_id;
        } else {
            *outId = n + 0x4D;
        }
        break;
    case 6:
        *outType = RDSTATE_DAMAGESPIN;
        *outId = -1;
        break;
    default:
        *outType = RDSTATE_DAMAGE;
        *outId = -1;
        break;
    }
}

void Rider_EnterDamageState(RdWork* p) {
    s32 a;
    s32 b;
    s32 st;
    s32 anim;
    s32 col;
    s32 row;
    s32 f1;
    s32 f2;

    if (Rider_GetMachineDamageKind(p) == 5) {
        if (Rider_CheckUnableAbility(p) == 0 && Rider_IsSleeping(p) == 0) {
            Rider_RunInterruptCallbacks(p);
            rdSleepStart_Enter(p);
            p->unable_ability = 1;
        }
        return;
    }
    p->cmd_vars[2] = 0;
    f1 = Rider_IsDamageIce(p);
    f2 = Rider_IsDamageSpin(p);
    Rider_SelectDamageState(p, &a, &b);
    anim = b;
    st = a;
    Rider_GetMachineDamageKind(p);
    p->mv.damage.xA38 = 0;
    col = Rider_GetMachineDamageLevel(p);
    row = Rider_GetMachineDamageDir(p);
    if (anim == -1) {
        anim = -1;
        switch (st) {
        case RDSTATE_DAMAGE:
            anim = rdDamage_MotionTable[row][col];
            break;
        case RDSTATE_DAMAGEFIRE:
            anim = rdDamageFire_MotionTable[row][col];
            break;
        case RDSTATE_DAMAGECUTUP:
            anim = rdDamageCutup_MotionTable[row][col];
            break;
        case RDSTATE_DAMAGESPIN:
            anim = rdDamageSpin_MotionTable[col];
            break;
        }
    }
    Rider_ActionStateChange(p, st, anim, 0, 0.0f, 1.0f, 0.0f);
    p->damaged = 1;
    p->unable_ability = 1;
    Rider_DamageStart(p);
    switch (p->state) {
    case RDSTATE_DAMAGEICE:
        if (f1) {
            rdDamageIce_Continue(p);
        } else {
            rdDamageIce_Start(p);
        }
        break;
    case RDSTATE_DAMAGESPIN:
        if (f2) {
            rdDamageSpin_Continue(p);
        } else {
            rdDamageSpin_Start(p);
        }
        break;
    }
}

void fn_Rider_UpdateCopyTimer(RdWork* obj) {
    Rider_TickCopyTimer(obj);
}

void rdDamage_Anim(RdWork* p) {
    RdWorkFn cb;
    if (Rider_IsMachineDamaged(p) == 0) {
        p->damaged = 0;
        Rider_DamageEnd(p);
        cb = p->ability_on_recover;
        if (cb != NULL) {
            cb(p);
        }
        p->ability_on_recover = NULL;
        Rider_EnterDefaultState(p);
    }
}

void rdDamage_Input(RdWork* p) {
    Rider_CopyInputToMachine(p);
}

void rdDamage_Phys(RdWork* p) {
    Rider_UpdateSpringNoInput(p);
}

void rdDamage_Coll(RdWork* p)
{
}

void rdDamage_PostColl(RdWork* p) {
    Rider_FollowMachine(p);
}

void rdDamage_Cam(RdWork* p) {
    Rider_UpdateCamFromMachine(p);
}

f32 Rider_GetDamageScale(RdWork* p) {
    return p->damage_scale;
}
