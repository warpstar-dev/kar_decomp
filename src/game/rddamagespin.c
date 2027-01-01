#include "types.h"
#include "sysdolphin/baselib/random.h"
#include "game/flagbits.h"
#include "game/rdwork.h"
#include "game/efrequest.h"
#include "game/rider.h"
#include "game/rdcommonstate.h"
#include "game/mpcoll.h"

void rdDamageSpin_Start(RdWork* p) {
    f32 v;
    HSD_JObj* jobj = p->parts[p->data->model->damage_ef_part].jobj;
    v = p->spin_ef_scale;
    p->mv.damage.effect = efRequest(p->gobj, EfKind_DamageTornado, p->ef_group[0], 0xD5, jobj, &v);
    p->mv.damage.sfx_timer = 0;
    p->damage_spin = 1;
    p->state_on_damage = rdDamageSpin_OnDamage;
    p->state_on_interrupt = rdDamageSpin_OnInterrupt;
}

void rdDamageSpin_Continue(RdWork* p) {
    p->damage_spin = 1;
    p->state_on_damage = rdDamageSpin_OnDamage;
    p->state_on_interrupt = rdDamageSpin_OnInterrupt;
}

void fn_rdGetOffDamageSpin_PlayVoice(RdWork* p, s32* t) {
    s32 id = 0x2008E;
    id += HSD_Randi(2);
    Rider_StartStateSingleSFX(p, id, 1.0f);
    *t = 8;
}

void rdDamageSpin_Anim(RdWork* p) {
    if (Rider_IsMachineDamaged(p) == 0 || (Rider_IsMachineDamaged(p) != 0 && Rider_GetMachineDamageKind(p) != 6)) {
        p->damaged = 0;
        Rider_DamageEnd(p);
        rdDamageSpin_End(p);
        return;
    }
    if (p->mv.damage.sfx_timer == 0) {
        fn_rdGetOffDamageSpin_PlayVoice(p, (s32*)(&p->mv.damage.sfx_timer));
    }
    p->mv.damage.sfx_timer -= 1;
}

void rdDamageSpin_Input(RdWork* p) {
    Rider_CopyInputToMachine(p);
}

void rdDamageSpin_Phys(RdWork* p) {
    Rider_UpdateSpringNoInput(p);
}

void rdDamageSpin_Coll(RdWork* p)
{
}

void rdDamageSpin_PostColl(RdWork* p) {
    Rider_FollowMachine(p);
}

void rdDamageSpin_Cam(RdWork* p) {
    Rider_UpdateCamFromMachine(p);
}

void rdDamageSpin_OnDamage(RdWork* p, struct HitDamage* damage) {
    if (Rider_GetMachineDamageKind(p) != 6) {
        rdDamageSpin_OnInterrupt(p);
    }
}

void rdDamageSpin_OnInterrupt(RdWork* p) {
    if (p->mv.damage.effect != 0) {
        efDestroyByKey(p->mv.damage.effect);
        p->mv.damage.effect = 0;
    }
}

void rdDamageSpin_End(RdWork* p) {
    f32 v;
    HSD_JObj* jobj = p->parts[p->data->model->damage_ef_part].jobj;
    rdDamageSpin_OnInterrupt(p);
    v = p->spin_ef_scale;
    efRequest(p->gobj, EfKind_DamageTornadoEnd, p->ef_group[0], 0xD5, jobj, &v);
    Rider_RunAbilityOnRecover(p);
    Rider_EnterDefaultState(p);
}
