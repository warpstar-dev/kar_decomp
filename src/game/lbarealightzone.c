#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/debug.h"
#include "sysdolphin/baselib/objalloc.h"
#include "game/lbarealight.h"
#include "game/lbarealightzone.h"

LbAreaLight* lbarealight_CreateZone(LbAreaLightDesc* zone_desc) {
    LbAreaLightZone* obj = HSD_ObjAlloc(&lbAreaLight_zone_alloc_data);
    if (zone_desc == NULL) {
        __assert("lbarealightzone.c", 0x19, "zone_desc");
    }
    obj->kind3.fade_dist = zone_desc->kind3.fade_dist;
    obj->kind3.pos = zone_desc->kind3.pos;
    obj->kind3.flag = zone_desc->kind3.flag;
    return lbarealight_Create(3, &zone_desc->base, obj);
}

void lbarealight_FreeZone(LbAreaLight* p) {
    HSD_ObjFree(&lbAreaLight_zone_alloc_data, p->zone);
    lbarealight_Free(p);
}

void lbarealight_GetZoneParam(LbAreaLightUser* a, LbAreaLightEntry* b, LbAreaLightParam* d) {
    lbarealight_GetPosParam(a, b, b->light->zone->kind3.flag, d);
}

void lbarealight_SetZonePos(LbAreaLight* p, Vec3* v) {
    p->zone->kind3.pos = *v;
}

void lbarealight_LerpZone(LbAreaLightDesc* a, LbAreaLightDesc* desc, LbAreaLight* c, f32 t) {
    LbAreaLightZone* obj = c->zone;
    lbarealight_Lerp(&a->base, &desc->base, c, t);
    obj->kind3.fade_dist = desc->kind3.fade_dist;
    obj->kind3.pos = desc->kind3.pos;
    obj->kind3.flag = desc->kind3.flag;
}
