#include "types.h"
#include "game/flagbits.h"
#include "game/rdwork.h"
#include "game/efrequest.h"
#include "game/rider.h"
#include "game/rdcommonstate.h"
#include "game/hitcoll.h"

void rdGetOffDamageSpin_Start(RdWork* p) {
    f32 v;
    HSD_JObj* jobj = p->parts[p->data->model->damage_ef_part].jobj;
    v = p->spin_ef_scale;
    p->mv.getoff_damage.effect = efRequest(p->gobj, EfKind_DamageTornado, p->ef_group[0], 0xD5, jobj, &v);
    p->mv.getoff_damage.sfx_timer = 0;
    p->damage_spin = 1;
    p->state_on_damage = rdGetOffDamageSpin_OnDamage;
    p->state_on_interrupt = rdGetOffDamageSpin_OnInterrupt;
}

void rdGetOffDamageSpin_Continue(RdWork* p) {
    p->damage_spin = 1;
    p->state_on_damage = rdGetOffDamageSpin_OnDamage;
    p->state_on_interrupt = rdGetOffDamageSpin_OnInterrupt;
}

void rdGetOffDamageSpin_Anim(RdWork* p) {
    rdGetOffDamage_UpdateTimer(p, 1);
    if (p->mv.getoff_damage.damage_level == 3) {
        if (Rider_CheckAnimationEnd(p) != 0) {
            p->damaged = 0;
            p->mv.getoff_damage.damage_timer = 0;
            rdGetOffDamageSpin_End(p);
        }
    } else if (!p->damaged && Rider_CheckAnimationEnd(p) != 0) {
        rdGetOffDamageSpin_End(p);
        return;
    }
    if (p->mv.getoff_damage.sfx_timer == 0) {
        fn_rdGetOffDamageSpin_PlayVoice(p, &p->mv.getoff_damage.sfx_timer);
    }
    p->mv.getoff_damage.sfx_timer -= 1;
}

void rdGetOffDamageSpin_Input(RdWork* p)
{
}

void rdGetOffDamageSpin_Phys(RdWork* p) {
    rdGetOffDamage_Phys(p);
}

void rdGetOffDamageSpin_Coll(RdWork* p) {
    s32 old = p->state;
    rdGetOffDamage_Coll(p);
    if (old != p->state) {
        rdGetOffDamageSpin_RemoveEffect(p);
    }
}

void rdGetOffDamageSpin_PostColl(RdWork* p)
{
}

void rdGetOffDamageSpin_Cam(RdWork* p) {
    fn_rdGetOff_UpdateCam(p);
}

void rdGetOffDamageSpin_OnDamage(RdWork* p, struct HitDamage* damage) {
    if (damage->kind != 6) {
        rdGetOffDamageSpin_OnInterrupt(p);
    }
}

void rdGetOffDamageSpin_OnInterrupt(RdWork* p) {
    rdGetOffDamageSpin_RemoveEffect(p);
}

void rdGetOffDamageSpin_RemoveEffect(RdWork* p) {
    if (p->mv.getoff_damage.effect != 0) {
        efDestroyByKey(p->mv.getoff_damage.effect);
        p->mv.getoff_damage.effect = 0;
    }
}

void rdGetOffDamageSpin_End(RdWork* p) {
    f32 v;
    HSD_JObj* jobj = p->parts[p->data->model->damage_ef_part].jobj;
    if (p->mv.getoff_damage.effect != 0) {
        efDestroyByKey(p->mv.getoff_damage.effect);
        p->mv.getoff_damage.effect = 0;
    }
    v = p->spin_ef_scale;
    efRequest(p->gobj, EfKind_DamageTornadoEnd, p->ef_group[0], 0xD5, jobj, &v);
    rdGetOffDamage_End(p);
}
