#include "types.h"
#include "game/rdcommonstate.h"
#include "game/sfxid.h"
#include "game/flagbits.h"
#include "game/rdwork.h"
#include "game/efrequest.h"
#include "game/rddata.h"
#include "game/rider.h"
#include "game/hitcoll.h"

static inline void setcb(RdWork* p) {
    p->damage_ice = 1;
    p->show_keylever = 1;
    p->state_on_damage = rdGetOffDamageIce_OnDamage;
    p->state_on_interrupt = rdGetOffDamageIce_OnInterrupt;
}

void rdGetOffDamageIce_Start(RdWork* p, HitDamage* damage) {
    f32 v;
    HSD_JObj* jobj;
    f32 f;
    jobj = p->parts[p->data->model->damage_ef_part].jobj;
    f = stc_rdCommonParam->ice_mash_time * damage->taken;
    f *= Rider_GetDamageScale(p);
    Rider_StartMash(p, 0, 1, f);
    v = p->ice_ef_scale;
    p->mv.getoff_damage.effect = efRequest(p->gobj, EfKind_DamageFreeze, p->ef_group[0], 0xD5, jobj, &v);
    Rider_PlaySFX(p, SFX_hit_my_freeze, 1.0f);
    setcb(p);
}

void rdGetOffDamageIce_Continue(RdWork* p) {
    setcb(p);
}

void rdGetOffDamageIce_Anim(RdWork* p) {
    p->mash.timer -= stc_rdCommonParam->ice_mash_decay;
}

void rdGetOffDamageIce_Input(RdWork* p) {
    Rider_UpdateMash(p, stc_rdCommonParam->ice_mash_step);
    if (p->mash.timer <= 0.0f) {
        rdGetOffDamageIce_Break(p);
    }
}

void rdGetOffDamageIce_Phys(RdWork* p) {
    rdGetOffDamage_Phys(p);
}

void rdGetOffDamageIce_Coll(RdWork* p) {
    rdGetOffDamage_Coll(p);
}

void rdGetOffDamageIce_PostColl(RdWork* p)
{
}

void rdGetOffDamageIce_Cam(RdWork* p) {
    fn_rdGetOff_UpdateCam(p);
}

void rdGetOffDamageIce_OnDamage(RdWork* p, struct HitDamage* damage) {
    p->mash.timer -= stc_rdCommonParam->ice_mash_damage * damage->taken;
}

void rdGetOffDamageIce_OnInterrupt(RdWork* p) {
    if (p->mv.getoff_damage.effect != 0) {
        efDestroyByKey(p->mv.getoff_damage.effect);
        p->mv.getoff_damage.effect = 0;
    }
}

void rdGetOffDamageIce_Break(RdWork* p) {
    f32 v;
    HSD_JObj* jobj;
    jobj = p->parts[p->data->model->damage_ef_part].jobj;
    p->show_keylever = 0;
    rdGetOffDamageIce_OnInterrupt(p);
    Rider_DamageEnd(p);
    v = p->ice_ef_scale;
    efRequest(p->gobj, EfKind_DamageFreezeBreak, p->ef_group[0], 0xD5, jobj, &v);
    rdGetOffDamage_End(p);
}
