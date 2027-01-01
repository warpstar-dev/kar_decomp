#include "types.h"
#include "dolphin/mtxtypes.h"
#include "game/wnlib.h"
#include "game/wnwork.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/efrequest.h"
#include "dolphin/mtx.h"
#include "game/lbvector.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "game/efdata.h"
#include "game/rider.h"
#include "game/vecinline.h"

/* the kind's state rows and its WnKindDesc (wnKindDescTable[kind] points here) */
WnStateDesc wnFire_StateTable[] = {
    { 0, 0x101, { fn_wnFireBurn_Anim, fn_wnFireBurn_Phys, fn_wnFireBurn_Coll, fn_wnFireBurn_PostColl } },
    { 1, 0, { wnFireVanish_Anim, wnFireVanish_Phys, wnFireVanish_Coll, wnFireVanish_PostColl } },
    { 2, 0, { fn_wnFireDamage_Anim, fn_wnFireDamage_Phys, fn_wnFireDamage_Coll, wnFireDamage_PostColl } },
};

WnKindDesc wnFire_KindDesc = {
    wnFire_StateTable, NULL, NULL, wnFire_CopyAttr, wnFire_ReloadParam, NULL, wnFire_Enter, NULL, wnFire_Expire,
};

void wnFire_CopyAttr(WnWork* p) {
    *p->params.fire = *p->data->params.fire;
}

void wnFire_ReloadParam(WnWork* p) {
    *p->params.fire = *p->data->params.fire;
}

void wnFire_NewAttackSerial(WnWork* p) {
    WeaponGObj_NewAttackSerial(p->gobj);
}

void wnFire_OnOwnerRecover(HSD_GObj* gobj) {
    fn_wnFire_Resume(gobj->user_data);
}

void fn_wnFire_Resume(WnWork* p) {
    wnSetState(p, 0, 0, 0.0f, 1.0f, 0.0f);
    p->think = wnFire_NewAttackSerial;
}

void wnFire_Enter(WnWork* p) {
    wnSetState(p, 0, 0, 0.0f, 1.0f, 0.0f);
    p->think = wnFire_NewAttackSerial;
    efRequest(p->gobj, EfKind_Copyfire3, p->ef_group[0], 0xC8, p->joints[0]);
}

void fn_wnFireBurn_Anim(WnWork* p)
{
}

void fn_wnFireBurn_Phys(WnWork* p)
{
}

void fn_wnFireBurn_Coll(WnWork* p)
{
}

void fn_wnFireBurn_PostColl(WnWork* p) {
    Vec3 a;
    Vec3 b;
    f32 len;
    f32 d;
    p->scale = RiderGObj_GetFireChargeScale(p->owner);
    RiderGObj_GetCenter(p->owner, &p->pos);
    RiderGObj_GetMachinePosDelta(p->owner, &a);
    len = PSVECMag(&a);
    if (len >= p->params.fire->min_move) {
        vecScale(&p->forward, &a, 1.0f / len);
    }
    Rider_GetUp(p->owner, &b);
    d = vlInner(&p->forward, &b);
    d = (d < 0.0f) ? -d : d;
    if (1.0f - d < 0.00001f) {
        lbvector_GetNonParallel(&p->forward, (Vec3*)&b);
    }
    wnSetOrientation(p, &p->forward, &b);
}

void wnFire_Expire(WnWork* p) {
    wnDestroyEfGroup(p);
    wnSetState(p, 1, 0, 0.0f, 1.0f, 0.0f);
    p->kind_tail.fire.effect_key = efRequest(p->gobj, EfKind_Copyfire3End, p->ef_group[0], 0xC8, p->joints[0]);
}

void wnFireVanish_Anim(WnWork* p) {
    if (efIsEffectKeyActive(p->kind_tail.fire.effect_key) == 0) {
        HSD_GObjFree(p->gobj);
    }
}

void wnFireVanish_Phys(WnWork* p)
{
}

void wnFireVanish_Coll(WnWork* p)
{
}

void wnFireVanish_PostColl(WnWork* p) {
    Vec3 b;
    Vec3 a;
    f32 len;
    f32 inv;
    f32 d;
    p->scale = RiderGObj_GetFireChargeScale(p->owner);
    RiderGObj_GetCenter(p->owner, &p->pos);
    RiderGObj_GetMachinePosDelta(p->owner, &a);
    len = PSVECMag(&a);
    if (len >= p->params.fire->min_move) {
        inv = 1.0f / len;
        p->forward.x = a.x * inv;
        p->forward.y = a.y * inv;
        p->forward.z = a.z * inv;
    }
    Rider_GetUp(p->owner, &b);
    d = vlInner(&p->forward, &b);
    d = (d < 0.0f) ? -d : d;
    if (1.0f - d < 0.00001f) {
        lbvector_GetNonParallel(&p->forward, (Vec3*)&b);
    }
    wnSetOrientation(p, &p->forward, &b);
}

void wnFire_OnOwnerDamage(HSD_GObj* g) {
    WnWork* p = g->user_data;
    if (p->state != 2) {
        wnFireDamage_Enter(p);
    }
}

void wnFireDamage_Enter(WnWork* p) {
    wnSetState(p, 2, 0, 0.0f, 1.0f, 0.0f);
}

void fn_wnFireDamage_Anim(WnWork* p)
{
}

void fn_wnFireDamage_Phys(WnWork* p)
{
}

void fn_wnFireDamage_Coll(WnWork* p)
{
}

void wnFireDamage_PostColl(WnWork* p) {
    Vec3 b;
    Vec3 a;
    f32 len;
    f32 inv;
    f32 d;
    p->scale = RiderGObj_GetFireChargeScale(p->owner);
    RiderGObj_GetCenter(p->owner, &p->pos);
    RiderGObj_GetMachinePosDelta(p->owner, &a);
    len = PSVECMag(&a);
    if (len >= p->params.fire->min_move) {
        inv = 1.0f / len;
        p->forward.x = a.x * inv;
        p->forward.y = a.y * inv;
        p->forward.z = a.z * inv;
    }
    Rider_GetUp(p->owner, &b);
    d = vlInner(&p->forward, &b);
    d = (d < 0.0f) ? -d : d;
    if (1.0f - d < 0.00001f) {
        lbvector_GetNonParallel(&p->forward, (Vec3*)&b);
    }
    wnSetOrientation(p, &p->forward, &b);
}

