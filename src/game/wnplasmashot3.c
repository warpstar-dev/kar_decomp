#include "types.h"
#include "dolphin/mtxtypes.h"
#include "game/wnlib.h"
#include "game/lbvector.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "game/wnwork.h"
#include "game/hitcoll.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/emwork.h"
#include "game/rider.h"

/* the kind's state rows and its WnKindDesc (wnKindDescTable[kind] points here) */
WnStateDesc wnPlasmaShot3_StateTable[] = {
    { 0, 0x109, { wnPlasmaShot3Fly_Anim, wnPlasmaShot3Fly_Phys, wnPlasmaShot3Fly_Coll, wnPlasmaShot3Fly_PostColl } },
};

WnKindDesc wnPlasmaShot3_KindDesc = {
    wnPlasmaShot3_StateTable, NULL, wnPlasmaShot3_Create, wnPlasmaShot3_CopyAttr, wnPlasmaShot3_ReloadParam, wnPlasmaShot3_Free, wnPlasmaShot3_Enter, wnPlasmaShot3_Hit, wnPlasmaShot3_Expire,
};

void wnPlasmaShot3_Create(WnWork* p)
{
}

void wnPlasmaShot3_CopyAttr(WnWork* p) {
    *p->params.plasmaShot3 = *p->data->params.plasmaShot3;
}

void wnPlasmaShot3_ReloadParam(WnWork* p) {
    *p->params.plasmaShot3 = *p->data->params.plasmaShot3;
}

void wnPlasmaShot3_Enter(WnWork* p) {
    f32 s;
    Vec3 t;
    wnSetState(p, 0, 0, 0.0f, 1.0f, 0.0f);
    s = p->params.plasmaShot3->speed;
    t.x = p->forward.x * s;
    t.y = p->forward.y * s;
    t.z = p->forward.z * s;
    p->vel.x = p->spawn_vel.x + t.x;
    p->vel.y = p->spawn_vel.y + t.y;
    p->vel.z = p->spawn_vel.z + t.z;
    p->accel.x = p->accel.y = p->accel.z = 0.0f;
}

void wnPlasmaShot3Fly_Anim(WnWork* p)
{
}

void wnPlasmaShot3Fly_Phys(WnWork* p)
{
}

void wnPlasmaShot3Fly_Coll(WnWork* p) {
    Vec3 t;
    Vec3 v;
    s32 done;
    wnUpdateEnvColl(p);
    if (p->env_contact) {
        done = 0;
        if (wnHasUnderContact(p) == 0) {
            done = 1;
        } else {
            wnGetUnderContactNormal(p, &t);
            if (lbvector_AngleBetween(&p->vel, &t) >= 0.017453292f * p->params.plasmaShot3->contact_angle) {
                done = 1;
            }
        }
        if (done) {
            v.x = v.y = v.z = 0.0f;
            fn_wnPlasmaShot3_RequestBrokenEffect(p, &v);
            HSD_GObjFree(p->gobj);
        }
    }
}

void wnPlasmaShot3Fly_PostColl(WnWork* p)
{
}

void wnPlasmaShot3_Free(WnWork* p)
{
}

void fn_wnPlasmaShot3_RequestBrokenEffect(WnWork* p, Vec3* v)
{
}

s32 wnPlasmaShot3_Hit(WnWork* p, HitDealt* hit) {
    Vec3 v;
    HSD_GObj* e = hit->victim;
    switch (HSD_GObjGetId(e)) {
    case 0x11:
        RiderGObj_GetMachinePosDelta(e, &v);
        break;
    case 0x15:
        Enemy_GetVel(e, &v);
        break;
    }
    return 0;
}

void wnPlasmaShot3_Expire(WnWork* p) {
    HSD_GObjFree(p->gobj);
}
