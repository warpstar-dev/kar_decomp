#include "types.h"
#include "game/sfxid.h"
#include "dolphin/mtxtypes.h"
#include "game/wnlib.h"
#include "game/rider.h"
#include "game/efrequest.h"
#include "game/hitcoll.h"
#include "game/grlib.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "game/efdata.h"
#include "game/wnwork.h"

/* the kind's state rows and its WnKindDesc (wnKindDescTable[kind] points here) */
WnStateDesc wnFireBullet_StateTable[] = {
    { 0, 0x102, { wnFireBulletFall_Anim, wnFireBulletFall_Phys, wnFireBulletFall_Coll, wnFireBulletFall_PostColl } },
    { 1, 0x102, { wnFireBulletGround_Anim, wnFireBulletGround_Phys, wnFireBulletGround_Coll, wnFireBulletGround_PostColl } },
    { -1, 0, { wnFireBulletVanish_Anim, wnFireBulletVanish_Phys, wnFireBulletVanish_Coll, wnFireBulletVanish_PostColl } },
};

WnKindDesc wnFireBullet_KindDesc = {
    wnFireBullet_StateTable, NULL, wnFireBullet_Create, wnFireBullet_CopyAttr, wnFireBullet_ReloadParam, NULL, wnFireBulletFall_Enter, wnFireBullet_Hit, wnFireBullet_Expire,
};

void wnFireBullet_Create(WnWork* p) {
    p->kind_tail.fireBullet.power_ratio = RiderGObj_GetFirePowerRatio(p->owner);
    p->kind_tail.fireBullet.power = RiderGObj_GetFirePower(p->owner);
    wnPlaySFX(p, SFX_cp_fire_dasi, 1);
}

void wnFireBullet_CopyAttr(WnWork* p) {
    *p->params.fireBullet = *p->data->params.fireBullet;
}

void wnFireBullet_ReloadParam(WnWork* p) {
    *p->params.fireBullet = *p->data->params.fireBullet;
}

void wnFireBulletFall_Enter(WnWork* p) {
    wnSetState(p, 0, 0, 0.0f, 1.0f, 0.0f);
    p->damage_cb = wnFireBullet_OnDamage;
    efRequest(p->gobj, EfKind_Copyfireput, p->ef_group[0], 0xC8, p->joints[0]);
    p->vel = p->spawn_vel;
    if (RiderGObj_IsFirePowerMax(p->owner) != 0) {
        HurtData_BeginIntangibility(p->coll);
    }
}

void wnFireBulletFall_Anim(WnWork* p)
{
}

void wnFireBulletFall_Phys(WnWork* p) {
    Vec3 v;
    f32 s = grGetGravity(&p->pos, &v);
    f32 x = v.x * s;
    f32 y = v.y * s;
    f32 z = v.z * s;
    p->accel.x += x;
    p->accel.y += y;
    p->accel.z += z;
}

void wnFireBulletFall_Coll(WnWork* p) {
    Vec3 v;
    wnUpdateDefaultEnvColl(p);
    if (p->env_contact) {
        p->vel.x = p->vel.z = p->accel.x = p->accel.z = 0.0f;
        if (wnHasUnderContact(p) != 0) {
            wnGetUnderContactNormal(p, &v);
            wnSetOrientation(p, &p->forward, &v);
            wnPlaySFX(p, SFX_cp_fire_oki, 1);
            wnFireBulletGround_Enter(p);
        }
    }
}

void wnFireBulletFall_PostColl(WnWork* p)
{
}

static inline void scaleDamage(WnWork* p) {
    s32 i;
    for (i = 0; i < p->coll->nSlots; i++) {
        if (p->coll->slots[i].state != 0) {
            HitCapsule* e = &p->coll->slots[i];
            e->init.amount = p->params.fireBullet->damage_scale * (e->init.amount * p->kind_tail.fireBullet.power_ratio);
        }
    }
}

void wnFireBulletGround_Enter(WnWork* p) {
    p->lifetime = p->common.lifetime;
    p->scale = p->kind_tail.fireBullet.power;
    p->vel.x = p->vel.y = p->vel.z = p->accel.x = p->accel.y = p->accel.z = 0.0f;
    wnSetState(p, 1, 0, 0.0f, 1.0f, 0.0f);
    p->damage_cb = wnFireBullet_OnDamage;
    scaleDamage(p);
}

void wnFireBulletGround_Anim(WnWork* p)
{
}

void wnFireBulletGround_Phys(WnWork* p)
{
}

void wnFireBulletGround_Coll(WnWork* p)
{
}

void wnFireBulletGround_PostColl(WnWork* p)
{
}

s32 wnFireBullet_Hit(WnWork* p, HitDealt* hit) {
    if (p->state == 0) {
        wnFireBullet_Expire(p);
    }
    return 0;
}

/* the kind's damage hook (damage_cb, set by wnFireBulletFall_Enter / wnFireBulletGround_Enter) */
s32 wnFireBullet_OnDamage(WnWork* p, HitDamage* hit) {
    wnFireBullet_Expire(p);
    return 0;
}

void wnFireBullet_Expire(WnWork* p) {
    p->lifetime = 0;
    p->vel.x = p->vel.y = p->vel.z = p->accel.x = p->accel.y = p->accel.z = 0.0f;
    wnDestroyEfGroup(p);
    wnSetState(p, 2, 0, 0.0f, 1.0f, 0.0f);
    p->kind_tail.fireBullet.effect_key = efRequest(p->gobj, EfKind_CopyfireputEnd, p->ef_group[0], 0xC8, p->joints[0]);
}

void wnFireBulletVanish_Anim(WnWork* p) {
    if (efIsEffectKeyActive(p->kind_tail.fireBullet.effect_key) == 0) {
        HSD_GObjFree(p->gobj);
    }
}

void wnFireBulletVanish_Phys(WnWork* p)
{
}

void wnFireBulletVanish_Coll(WnWork* p)
{
}

void wnFireBulletVanish_PostColl(WnWork* p)
{
}
