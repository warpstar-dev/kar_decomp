#include "types.h"
#include "dolphin/os/OSError.h"
#include "dolphin/mtxtypes.h"
#include "dolphin/mtx.h"
#include "sysdolphin/baselib/objalloctypes.h"
#include "sysdolphin/baselib/memory.h"
#include "sysdolphin/baselib/objalloc.h"
#include "sysdolphin/baselib/debug.h"
#include "game/lbarealight.h"
#include "game/lbvector.h"

LbAreaLightRoot* lbAreaLightRoot;

HSD_ObjAllocData lbAreaLight_alloc_data;
HSD_ObjAllocData lbAreaLight_sphere_alloc_data;
HSD_ObjAllocData lbAreaLight_line_alloc_data;
HSD_ObjAllocData lbAreaLight_zone_alloc_data;
HSD_ObjAllocData lbAreaLightUser_alloc_data;

void lbarealight_Init(void) {
    LbAreaLightRoot* h;

    HSD_ObjAllocInit(&lbAreaLight_alloc_data, 0x3C, 4);
    HSD_ObjAllocInit(&lbAreaLight_sphere_alloc_data, 0x3C, 4);
    HSD_ObjAllocInit(&lbAreaLight_line_alloc_data, 0x48, 4);
    HSD_ObjAllocInit(&lbAreaLight_zone_alloc_data, 0x38, 4);
    HSD_ObjAllocInit(&lbAreaLightUser_alloc_data, 0x104, 4);
    h = HSD_Alloc(8);
    h->list = NULL;
    h->cb = NULL;
    lbAreaLightRoot = h;
    lbarealight_InitUser();
}

void lbarealight_SetCallback(void (*cb)(LbAreaLightUser*)) {
    lbAreaLightRoot->cb = cb;
}

void lbarealight_FreeAll(void) {
    LbAreaLight* it;
    LbAreaLight* cur;

    it = lbAreaLightRoot->list;
    while (it != NULL) {
        cur = it;
        it = it->next;
        lbAreaLightTypeFuncTable[cur->type].destroy(cur);
    }
    HSD_Free(lbAreaLightRoot);
}

LbAreaLight* lbarealight_Create(s32 type, LbAreaLightGlobalDesc* desc, LbAreaLightZone* zone) {
    LbAreaLight* it = HSD_ObjAlloc(&lbAreaLight_alloc_data);
    it->next = lbAreaLightRoot->list;
    lbAreaLightRoot->list = it;
    it->type = type;
    it->prio = desc->prio;
    it->var_priority = desc->var_priority;
    it->flag = desc->flag;
    it->param = desc->param;
    lbarealight_NormalizeParam(&it->param);
    it->zone = zone;
    it->enabled = 1;
    return it;
}

/* the per-type functions, indexed by LbAreaLight.type (1: sphere, 2: line, 3: zone).  lbarealight.c's .data
 * starts here (0x8049AC60): lbarealight_Lerp addressed its assert strings from this table's base. */
LbAreaLightTypeFuncs lbAreaLightTypeFuncTable[4] = {
    { lbarealight_AddGlobalLight, lbarealight_FreeGlobal, lbarealight_GetGlobalParam },
    { lbarealight_AddSphereLight, lbarealight_FreeSphere, lbarealight_GetSphereParam },
    { lbarealight_AddLineLight, lbarealight_FreeLine, lbarealight_GetLineParam },
    { NULL, lbarealight_FreeZone, lbarealight_GetZoneParam },
};

void lbarealight_Free(LbAreaLight* item) {
    LbAreaLightRoot* h = lbAreaLightRoot;
    LbAreaLight* it;

    if (h->list == item) {
        h->list = item->next;
    } else {
        for (it = h->list; it != NULL; it = it->next) {
            if (it->next == item) {
                it->next = item->next;
                goto done;
            }
        }
        OSReport("not find Free!! alp = %x\n", item);
        __assert("lbarealight.c", 0x98, "0");
    }
done:
    HSD_ObjFree(&lbAreaLight_alloc_data, item);
}

void lbarealight_NormalizeParam(LbAreaLightParam* p) {
    if (0.0f != PSVECMag(&p->diffuse.pos)) {
        lbvector_NormalizeWithAxisFallback(&p->diffuse.pos, &p->diffuse.pos);
    } else {
        p->diffuse.pos.x = 0.0f;
        p->diffuse.pos.y = 0.0f;
        p->diffuse.pos.z = 0.0f;
    }
    if (0.0f != PSVECMag(&p->diffuse_a.pos)) {
        lbvector_NormalizeWithAxisFallback(&p->diffuse_a.pos, &p->diffuse_a.pos);
    } else {
        p->diffuse_a.pos.x = 0.0f;
        p->diffuse_a.pos.y = 0.0f;
        p->diffuse_a.pos.z = 0.0f;
    }
}

void lbarealight_SetDiffusePos(LbAreaLight* p, Vec3* src) {
    Vec3* v;

    p->param.diffuse.pos = *src;
    v = &p->param.diffuse.pos;
    if (0.0f != PSVECMag(v)) {
        lbvector_NormalizeWithAxisFallback(v, v);
    } else {
        p->param.diffuse.pos.x = 0.0f;
        p->param.diffuse.pos.y = 0.0f;
        p->param.diffuse.pos.z = 0.0f;
    }
    v = &p->param.diffuse_a.pos;
    if (0.0f != PSVECMag(v)) {
        lbvector_NormalizeWithAxisFallback(v, v);
    } else {
        p->param.diffuse_a.pos.x = 0.0f;
        p->param.diffuse_a.pos.y = 0.0f;
        p->param.diffuse_a.pos.z = 0.0f;
    }
}

void lbarealight_SetDiffuseAPos(LbAreaLight* p, Vec3* src) {
    Vec3* v;

    p->param.diffuse_a.pos = *src;
    v = &p->param.diffuse.pos;
    if (0.0f != PSVECMag(v)) {
        lbvector_NormalizeWithAxisFallback(v, v);
    } else {
        p->param.diffuse.pos.x = 0.0f;
        p->param.diffuse.pos.y = 0.0f;
        p->param.diffuse.pos.z = 0.0f;
    }
    v = &p->param.diffuse_a.pos;
    if (0.0f != PSVECMag(v)) {
        lbvector_NormalizeWithAxisFallback(v, v);
    } else {
        p->param.diffuse_a.pos.x = 0.0f;
        p->param.diffuse_a.pos.y = 0.0f;
        p->param.diffuse_a.pos.z = 0.0f;
    }
}

void lbarealight_Lerp(LbAreaLightGlobalDesc* l0, LbAreaLightGlobalDesc* l1, LbAreaLight* it, f32 t) {
    s32 ok;

    ok = 0;
    if ((l0->flag & LbALFlag_Ambient) && (l0->flag & LbALFlag_Diffuse)) {
        ok = 1;
    }
    if (!ok) {
        __assert("lbarealight.c", 0x103, "l0->flag & LbALFlag_Ambient && l0->flag & LbALFlag_Diffuse");
    }
    ok = 0;
    if ((l1->flag & LbALFlag_Ambient) && (l1->flag & LbALFlag_Diffuse)) {
        ok = 1;
    }
    if (!ok) {
        __assert("lbarealight.c", 0x104, "l1->flag & LbALFlag_Ambient && l1->flag & LbALFlag_Diffuse");
    }
    it->param = l1->param;
    it->flag = l1->flag;
    if (1.0f != t) {
        GXColor_Lerp(&l0->param.ambient, &it->param.ambient, &it->param.ambient, t);
        GXColor_Lerp(&l0->param.diffuse.color, &it->param.diffuse.color, &it->param.diffuse.color, t);
        lbvector_Lerp(&l0->param.diffuse.pos, &it->param.diffuse.pos, &it->param.diffuse.pos, t);
        if (l1->flag & 4) {
            it->param.diffuse_a.color.a = it->param.diffuse_a.color.a * t;
        }
    }
}

void lbarealight_SetTypeEnabled(s32 type, u8 flag) {
    LbAreaLight* it;
    for (it = lbAreaLightRoot->list; it != NULL; it = it->next) {
        if (it->type == type) {
            it->enabled = flag;
        }
    }
}
