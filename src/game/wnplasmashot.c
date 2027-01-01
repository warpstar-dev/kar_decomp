#include "types.h"
#include "dolphin/mtxtypes.h"
#include "game/wnlib.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/random.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/jobj.h"
#include "game/efrequest.h"
#include "game/hitcoll.h"
#include "game/efdata.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/wnwork.h"
#include "game/emwork.h"
#include "game/rider.h"

/* the kind's state rows and its WnKindDesc (wnKindDescTable[kind] points here) */
WnStateDesc wnPlasmaShot_StateTable[] = {
    { 0, 0x109, { wnPlasmaShotFly_Anim, wnPlasmaShotFly_Phys, wnPlasmaShotFly_Coll, wnPlasmaShotFly_PostColl } },
    { 1, 0, { wnPlasmaShotVanish_Anim, wnPlasmaShotVanish_Phys, wnPlasmaShotVanish_Coll, wnPlasmaShotVanish_PostColl } },
};

WnKindDesc wnPlasmaShot_KindDesc = {
    wnPlasmaShot_StateTable, NULL, wnPlasmaShot_Create, wnPlasmaShot_CopyAttr, wnPlasmaShot_ReloadParam, wnPlasmaShot_Free, wnPlasmaShot_Enter, wnPlasmaShot_Hit, wnPlasmaShot_Expire,
};

void wnPlasmaShot_Create(WnWork* p)
{
}

void wnPlasmaShot_CopyAttr(WnWork* p) {
    *p->params.k5 = *p->data->params.k5;
}

void wnPlasmaShot_ReloadParam(WnWork* p) {
    *p->params.k5 = *p->data->params.k5;
}

static inline f32 rpm(void) { return 2.0f * (HSD_Randf() - 0.5f); }

void wnPlasmaShot_Enter(WnWork* p) {
    f32 s;
    Vec3 t;
    HSD_JObj* jobj;
    f32 r;
    wnSetState(p, 0, 0, 0.0f, 1.0f, 0.0f);
    s = p->params.k5->speed;
    t.x = p->forward.x * s;
    t.y = p->forward.y * s;
    t.z = p->forward.z * s;
    p->vel.x = p->spawn_vel.x + t.x;
    p->vel.y = p->spawn_vel.y + t.y;
    p->vel.z = p->spawn_vel.z + t.z;
    p->accel.x = p->accel.y = p->accel.z = 0.0f;
    r = 0.017453292f * (90.0f * rpm());
    jobj = p->joints[1];
    HSD_JObjSetRotationZ(jobj, r);
    p->kind_tail.k5.effect_key = 0;
}

void wnPlasmaShotFly_Anim(WnWork* p)
{
}

void wnPlasmaShotFly_Phys(WnWork* p)
{
}

void wnPlasmaShotFly_Coll(WnWork* p) {
    Vec3 v;
    wnUpdateEnvColl(p);
    if (p->env_contact && wnHasWallContact(p) != 0) {
        v.x = v.y = v.z = 0.0f;
        fn_wnPlasmaShot_RequestBrokenEffect(p, &v);
        wnPlasmaShotVanish_Enter(p);
    }
}

void wnPlasmaShotFly_PostColl(WnWork* p)
{
}

void wnPlasmaShotVanish_Enter(WnWork* p) {
    wnSetState(p, 1, 0, 0.0f, 1.0f, 0.0f);
    p->lifetime = 0;
    wnStopSFX(p);
    wnClearAccelVel(p);
    p->model_hidden = 1;
    clobject_DisableAllHitSlots(p->coll);
    p->kind_tail.k5.effect_key = efRequest(p->gobj, EfKind_P_enemy_EmyBreakAll, p->ef_group[0], 0xCB, p->joints[0]);
}

void wnPlasmaShotVanish_Anim(WnWork* p) {
    if (efIsEffectKeyActive(p->kind_tail.k5.effect_key) == 0) {
        HSD_GObjFree(p->gobj);
    }
}

void wnPlasmaShotVanish_Phys(WnWork* p)
{
}

void wnPlasmaShotVanish_Coll(WnWork* p)
{
}

void wnPlasmaShotVanish_PostColl(WnWork* p)
{
}

void wnPlasmaShot_Free(WnWork* p)
{
}

void fn_wnPlasmaShot_RequestBrokenEffect(WnWork* p, Vec3* v)
{
}

s32 wnPlasmaShot_Hit(WnWork* p, HitDealt* hit) {
    Vec3 v;
    HSD_GObj* o = hit->victim;
    switch (HSD_GObjGetId(o)) {
    case 0x11:
        RiderGObj_GetMachinePosDelta(o, &v);
        break;
    case 0x15:
        Enemy_GetVel(o, &v);
        break;
    }
    wnSetState(p, 1, 0, 0.0f, 1.0f, 0.0f);
    p->lifetime = 0;
    wnStopSFX(p);
    wnClearAccelVel(p);
    p->model_hidden = 1;
    clobject_DisableAllHitSlots(p->coll);
    p->kind_tail.k5.effect_key = efRequest(p->gobj, EfKind_P_enemy_EmyBreakAll, p->ef_group[0], 0xCB, p->joints[0]);
    return 0;
}

void wnPlasmaShot_Expire(WnWork* p) {
    HSD_GObjFree(p->gobj);
}
