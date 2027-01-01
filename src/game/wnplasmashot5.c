#include "types.h"
#include "game/lbarealight.h"
#include "dolphin/mtxtypes.h"
#include "game/wnlib.h"
#include "game/wnwork.h"
#include "game/hitcoll.h"
#include "game/efrequest.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/lbairride.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "game/lbvector.h"
#include "sysdolphin/baselib/jobj.h"
#include "game/cpdata.h"
#include "game/rider.h"
#include "game/emwork.h"

/* the kind's state rows and its WnKindDesc (wnKindDescTable[kind] points here) */
WnStateDesc wnPlasmaShot5_StateTable[] = {
    { 0, 0x109, { wnPlasmaShot5Fly_Anim, wnPlasmaShot5Fly_Phys, wnPlasmaShot5Fly_Coll, wnPlasmaShot5Fly_PostColl } },
    { 1, 0x109, { wnPlasmaShot5Vanish_Anim, wnPlasmaShot5Vanish_Phys, wnPlasmaShot5Vanish_Coll, wnPlasmaShot5Vanish_PostColl } },
};

WnKindDesc wnPlasmaShot5_KindDesc = {
    wnPlasmaShot5_StateTable, NULL, wnPlasmaShot5_Create, wnPlasmaShot5_CopyAttr, wnPlasmaShot5_ReloadParam, wnPlasmaShot5_Free, wnPlasmaShot5_Enter, wnPlasmaShot5_Hit, wnPlasmaShot5_Expire,
};

void wnPlasmaShot5_Create(WnWork* p) {
    p->guided = wnAllocGuided(p->owner, &p->params.plasmaShot5->guided);
    p->kind_tail.plasmaShot5.light = lbarealight_CreateSphere(&p->params.plasmaShot5->light);
    if (p->kind_tail.plasmaShot5.light != NULL) {
        lbarealight_SetSpherePos(p->kind_tail.plasmaShot5.light, &p->pos);
    }
}

void wnPlasmaShot5_CopyAttr(WnWork* p) {
    *p->params.plasmaShot5 = *p->data->params.plasmaShot5;
}

void wnPlasmaShot5_ReloadParam(WnWork* p) {
    *p->params.plasmaShot5 = *p->data->params.plasmaShot5;
}

void wnPlasmaShot5_Enter(WnWork* p) {
    cpCheerPlasmaShot(RiderGObj_GetPly(p->owner));
    wnSetState(p, 0, 0, 0.0f, 1.0f, 0.0f);
    p->kind_tail.plasmaShot5.timer = p->params.plasmaShot5->grow_time;
    p->kind_tail.plasmaShot5.scale = p->params.plasmaShot5->scale_min;
    p->kind_tail.plasmaShot5.scale_step = (p->params.plasmaShot5->scale_max - p->params.plasmaShot5->scale_min) / (f32)p->kind_tail.plasmaShot5.timer;
    p->scale = p->kind_tail.plasmaShot5.scale;
}

void wnPlasmaShot5Fly_Anim(WnWork* p) {
    if (p->kind_tail.plasmaShot5.timer != 0) {
        p->kind_tail.plasmaShot5.timer = p->kind_tail.plasmaShot5.timer - 1;
        p->kind_tail.plasmaShot5.scale = p->kind_tail.plasmaShot5.scale + p->kind_tail.plasmaShot5.scale_step;
        p->scale = p->kind_tail.plasmaShot5.scale;
    }
}

void wnPlasmaShot5Fly_Phys(WnWork* p) {
    WnPlasmaShot5Params* q;
    wnUpdateGuided(p);
    q = p->params.plasmaShot5;
    wnTurnTowardTarget(p, q->turn_max, q->speed);
}

void wnPlasmaShot5Fly_Coll(WnWork* p) {
    Vec3 v;
    s32 r;
    wnUpdateUnderEnvColl(p);
    if (p->env_contact) {
        r = 0;
        if (wnHasUnderContact(p) == 0) {
            r = 1;
        } else {
            wnGetUnderContactNormal(p, &v);
            if (lbvector_AngleBetween(&p->vel, &v) >= 0.017453292f * p->params.plasmaShot5->contact_angle) {
                r = 1;
            }
        }
        if (r != 0) {
            wnPlasmaShot5_Expire(p);
        }
    }
}

void wnPlasmaShot5Fly_PostColl(WnWork* p) {
    if (p->kind_tail.plasmaShot5.light != NULL) {
        lbarealight_SetSpherePos(p->kind_tail.plasmaShot5.light, &p->pos);
    }
}

void wnPlasmaShot5_Expire(WnWork* p) {
    wnSetState(p, 1, 0, 0.0f, 1.0f,
                0.0f);
    p->kind_tail.plasmaShot5.timer = p->params.plasmaShot5->shrink_time;
    p->kind_tail.plasmaShot5.scale = HSD_JObjGetScaleX(p->joints[1]);
    p->kind_tail.plasmaShot5.scale_step = (p->kind_tail.plasmaShot5.scale - p->params.plasmaShot5->scale_min)
                          / (f32) p->kind_tail.plasmaShot5.timer;
    p->kind_tail.plasmaShot5.damage = (f32)p->coll->slots->init.damage;
    p->kind_tail.plasmaShot5.damage_step = p->kind_tail.plasmaShot5.damage / (f32) p->kind_tail.plasmaShot5.timer;
}

void wnPlasmaShot5Vanish_Anim(WnWork* p) {
    p->kind_tail.plasmaShot5.timer = p->kind_tail.plasmaShot5.timer - 1;
    if (p->kind_tail.plasmaShot5.timer > 0) {
        p->kind_tail.plasmaShot5.damage = p->kind_tail.plasmaShot5.damage - p->kind_tail.plasmaShot5.damage_step;
        p->coll->slots->init.damage = p->kind_tail.plasmaShot5.damage;
        p->kind_tail.plasmaShot5.scale = p->kind_tail.plasmaShot5.scale - p->kind_tail.plasmaShot5.scale_step;
        p->scale = p->kind_tail.plasmaShot5.scale;
    } else {
        fn_wnPlasmaShot5_RequestBrokenEffect(p, &p->pos_delta);
        if (p->kind_tail.plasmaShot5.light != NULL) {
            lbarealight_FreeSphere(p->kind_tail.plasmaShot5.light);
        }
        HSD_GObjFree(p->gobj);
    }
}

void wnPlasmaShot5Vanish_Phys(WnWork* p) {
    WnPlasmaShot5Params* q;
    wnUpdateGuided(p);
    q = p->params.plasmaShot5;
    wnTurnTowardTarget(p, q->turn_max, q->speed);
}

void wnPlasmaShot5Vanish_Coll(WnWork* p) {
    wnUpdateDefaultEnvColl(p);
}

void wnPlasmaShot5Vanish_PostColl(WnWork* p)
{
}

void wnPlasmaShot5_Free(WnWork* p) {
    wnFreeGuided(p->guided);
}

void fn_wnPlasmaShot5_RequestBrokenEffect(WnWork* p, Vec3* v)
{
}

s32 wnPlasmaShot5_Hit(WnWork* p, HitDealt* hit) {
    Vec3 buf;
    Vec3 pos;
    f32 scale;
    s32 is_hit;
    HSD_GObj* obj;
    s32 kind;

    is_hit = 0;
    obj = hit->victim;
    kind = HSD_GObjGetId(obj);
    if (kind == 0x11) {
        RiderGObj_GetMachinePosDelta(obj, &buf);
        is_hit = 1;
    } else if (kind == 0x10) {
        is_hit = 1;
    } else if (kind == 0x15) {
        Enemy_GetVel(obj, &buf);
    }
    if (is_hit == 1 && p->state != 1 && p->lifetime != 0) {
        p->lifetime >>= 1;
        if (p->lifetime == 0) {
            wnSetState(p, 1, 0, 0.0f, 1.0f, 0.0f);
            p->kind_tail.plasmaShot5.timer = p->params.plasmaShot5->shrink_time;
            p->kind_tail.plasmaShot5.scale = HSD_JObjGetScaleX(p->joints[1]);
            p->kind_tail.plasmaShot5.scale_step = (p->kind_tail.plasmaShot5.scale - p->params.plasmaShot5->scale_min) / (f32)p->kind_tail.plasmaShot5.timer;
            p->kind_tail.plasmaShot5.damage = (f32)p->coll->slots->init.damage;
            p->kind_tail.plasmaShot5.damage_step = p->kind_tail.plasmaShot5.damage / (f32)p->kind_tail.plasmaShot5.timer;
        }
    }
    JObj_GetWorldPosition(obj->hsd_obj, NULL, &pos);
    scale = 1.0f;
    efRequest(NULL, EfKind_Bombonebreak, 0, 0x66, &pos, &scale);
    return 0;
}
