#include "types.h"
#include "dolphin/mtxtypes.h"
#include "dolphin/mtx.h"
#include "sysdolphin/baselib/objalloc.h"
#include "game/lbarealight.h"
#include "game/lbvector.h"

LbAreaLight* lbarealight_CreateSphere(LbAreaLightSphereDesc* d) {
    LbAreaLightZone* e = HSD_ObjAlloc(&lbAreaLight_sphere_alloc_data);
    e->sphere.pos = d->pos;
    e->sphere.radius = d->radius;
    e->sphere.inner = d->inner;
    e->sphere.flag = d->flag;
    return lbarealight_Create(1, &d->base, e);
}

void lbarealight_FreeSphere(LbAreaLight* it) {
    HSD_ObjFree(&lbAreaLight_sphere_alloc_data, it->zone);
    lbarealight_Free(it);
}

void lbarealight_AddSphereLight(LbAreaLightUser* o, LbAreaLight* it) {
    LbAreaLightZone* e = it->zone;
    f32 d = PSVECDistance(&o->pos, &e->sphere.pos);
    f32 inner;
    f32 t;
    f32 diff;

    if (d < e->sphere.radius) {
        inner = e->sphere.inner * e->sphere.radius;
        diff = d - inner;
        if (diff <= 0.0f) {
            t = 1.0f;
        } else {
            t = 1.0f - diff / (e->sphere.radius - inner);
        }
        lbarealight_AddPosLight(o, it, e->sphere.flag, &e->sphere.pos, t);
    }
}

void lbarealight_AddPosLight(LbAreaLightUser* o, LbAreaLight* it, u8 flag, Vec3* pos, f32 t) {
    LbAreaLightList* l = &o->list;
    Vec3 v;

    if (flag) {
        lbarealight_AddUserLight(l, it, NULL, t);
        return;
    }
    v.x = pos->x - o->pos.x;
    v.y = pos->y - o->pos.y;
    v.z = pos->z - o->pos.z;
    if (0.0f != PSVECMag(&v)) {
        lbvector_NormalizeWithAxisFallback(&v, &v);
    } else {
        v.x = 0.0f;
        v.y = 0.0f;
        v.z = 0.0f;
    }
    lbarealight_AddUserLight(l, it, &v, t);
}

void lbarealight_GetPosParam(LbAreaLightUser* o, LbAreaLightEntry* e, u8 flag, LbAreaLightParam* out) {
    LbAreaLight* it = e->light;
    out->ambient = it->param.ambient;
    out->diffuse.color = it->param.diffuse.color;
    out->diffuse_a.color = it->param.diffuse_a.color;
    if (flag) {
        out->diffuse.pos = it->param.diffuse.pos;
        out->diffuse_a.pos = it->param.diffuse_a.pos;
    } else {
        out->diffuse.pos = e->v;
        out->diffuse_a.pos = e->v;
    }
}

void lbarealight_GetSphereParam(LbAreaLightUser* o, LbAreaLightEntry* e, LbAreaLightParam* out) {
    lbarealight_GetPosParam(o, e, e->light->zone->sphere.flag, out);
}

void lbarealight_GetSpherePos(LbAreaLight* it, Vec3* out) {
    *out = it->zone->sphere.pos;
}

void lbarealight_SetSpherePos(LbAreaLight* it, Vec3* in) {
    it->zone->sphere.pos = *in;
}

f32 lbarealight_GetSphereRadius(LbAreaLight* it) {
    return it->zone->sphere.radius;
}

void lbarealight_SetSphereRadius(LbAreaLight* it, f32 radius) {
    it->zone->sphere.radius = radius;
}
