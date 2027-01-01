#include "types.h"
#include "game/sfxid.h"
#include "game/flagbits.h"
#include "game/rdwork.h"
#include "game/efrequest.h"
#include "game/rider.h"
#include "game/rdcommonstate.h"
#include "game/rddata.h"
#include "game/machine.h"
#include "game/mpcoll.h"

void rdDamageIce_Start(RdWork* p) {
    f32 v;
    HSD_JObj* jobj = p->parts[p->data->model->damage_ef_part].jobj;
    v = p->ice_ef_scale;
    p->mv.damage.effect = efRequest(p->gobj, EfKind_DamageFreeze, p->ef_group[0], 0xD5, jobj, &v);
    Rider_PlaySFX(p, SFX_hit_my_freeze, 1.0f);
    p->damage_ice = 1;
    p->show_keylever = 1;
    p->state_on_damage = rdDamageIce_OnDamage;
    p->state_on_interrupt = rdDamageIce_OnInterrupt;
}

void rdDamageIce_Continue(RdWork* p) {
    p->damage_ice = 1;
    p->show_keylever = 1;
    p->state_on_damage = rdDamageIce_OnDamage;
    p->state_on_interrupt = rdDamageIce_OnInterrupt;
}

void rdDamageIce_Anim(RdWork* p)
{
}

void rdDamageIce_Input(RdWork* p) {
    f32 x;
    f32 y;
    Rider_ApplyStickCurves(p, &x, &y);
    x *= stc_rdCommonParam->damage_ice_stick_scale;
    y *= stc_rdCommonParam->damage_ice_stick_scale;
    MachineGObj_SetInput(p->machine_gobj, y, x, 0);
    if (Rider_IsMachineDamaged(p) == 0 || (Rider_IsMachineDamaged(p) != 0 && Rider_GetMachineDamageKind(p) != 4)) {
        p->damaged = 0;
        rdDamageIce_Break(p);
    }
}

void rdDamageIce_Phys(RdWork* p) {
    Rider_UpdateSpringNoInput(p);
}

void rdDamageIce_Coll(RdWork* p)
{
}

void rdDamageIce_PostColl(RdWork* p) {
    Rider_FollowMachine(p);
}

void rdDamageIce_Cam(RdWork* p) {
    Rider_UpdateCamFromMachine(p);
}

void rdDamageIce_OnDamage(RdWork* p, struct HitDamage* damage) {
}

void rdDamageIce_OnInterrupt(RdWork* p) {
    if (p->mv.damage.effect != 0) {
        efDestroyByKey(p->mv.damage.effect);
        p->mv.damage.effect = 0;
    }
}

void rdDamageIce_Break(RdWork* p) {
    f32 v;
    HSD_JObj* jobj = p->parts[p->data->model->damage_ef_part].jobj;
    p->show_keylever = 0;
    rdDamageIce_OnInterrupt(p);
    Rider_DamageEnd(p);
    v = p->ice_ef_scale;
    efRequest(p->gobj, EfKind_DamageFreezeBreak, p->ef_group[0], 0xD5, jobj, &v);
    Rider_RunAbilityOnRecover(p);
    Rider_EnterDefaultState(p);
}
