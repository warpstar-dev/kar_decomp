#include "types.h"
#include "dolphin/mtxtypes.h"
#include "dolphin/mtx.h"
#include "sysdolphin/baselib/objalloc.h"
#include "game/lbarealight.h"
#include "game/lbarealightzone.h"

LbAreaLight* lbarealight_CreateLine(LbAreaLightDesc* d) {
    LbAreaLightZone* e = HSD_ObjAlloc(&lbAreaLight_line_alloc_data);
    e->line.a = d->line.a;
    e->line.b = d->line.b;
    e->line.radius = d->line.radius;
    e->line.inner = d->line.inner;
    e->line.flag = d->line.flag;
    return lbarealight_Create(2, &d->base, e);
}

void lbarealight_FreeLine(LbAreaLight* it) {
    HSD_ObjFree(&lbAreaLight_line_alloc_data, it->zone);
    lbarealight_Free(it);
}

/* A zero-length zone line (squared length below 1e-5). A plain static, compiled ahead of lbarealight_AddLineLight,
 * so its 1e-5f is pooled before the if-arm's 0.0f (as in the DOL); auto-inlined, the copy stripped by mwld. */
static BOOL isDegenerate(f32 len2) {
    return len2 < 1e-5f;
}

void lbarealight_AddLineLight(LbAreaLightUser* o, LbAreaLight* h)
{
    LbAreaLightZone* s = h->zone;
    Vec3 d;
    Vec3 p;
    f32 len2;
    f32 t;
    f32 dist;
    Vec3 proj;

    d.x = s->line.b.x - s->line.a.x;
    d.y = s->line.b.y - s->line.a.y;
    d.z = s->line.b.z - s->line.a.z;
    p.x = o->pos.x - s->line.a.x;
    p.y = o->pos.y - s->line.a.y;
    p.z = o->pos.z - s->line.a.z;
    len2 = d.x * d.x + d.y * d.y + d.z * d.z;
    if (isDegenerate(len2)) {
        t = 0.0f;
    } else {
        t = (d.x * p.x + d.y * p.y + d.z * p.z) / len2;
    }
    proj.x = d.x * t + s->line.a.x;
    proj.y = d.y * t + s->line.a.y;
    proj.z = d.z * t + s->line.a.z;
    dist = PSVECDistance(&o->pos, &proj);
    if (0.0f <= t && t <= 1.0f && dist < s->line.radius) {
        f32 k = s->line.inner * s->line.radius;
        f32 w = dist - k;
        lbarealight_AddPosLight(o, h, s->line.flag, &proj, (w <= 0.0f) ? 1.0f : 1.0f - w / (s->line.radius - k));
    }
}

void lbarealight_GetLineParam(LbAreaLightUser* o, LbAreaLightEntry* e, LbAreaLightParam* out) {
    lbarealight_GetPosParam(o, e, e->light->zone->line.flag, out);
}

void lbarealight_GetLinePos(LbAreaLight* it, Vec3* a, Vec3* b) {
    LbAreaLightZone* e = it->zone;
    *a = e->line.a;
    *b = e->line.b;
}

void lbarealight_SetLinePos(LbAreaLight* it, Vec3* a, Vec3* b) {
    LbAreaLightZone* e = it->zone;
    e->line.a = *a;
    e->line.b = *b;
}

f32 lbarealight_GetLineRadius(LbAreaLight* it) {
    return it->zone->line.radius;
}

void lbarealight_SetLineRadius(LbAreaLight* it, f32 radius) {
    it->zone->line.radius = radius;
}
