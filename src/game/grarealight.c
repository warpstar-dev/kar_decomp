#include "types.h"
#include "dolphin/mtxtypes.h"
#include "dolphin/gxcolor.h"
#include "game/lbkdtree.h"
#include "game/lbkdcoll.h"
#include "game/dbmap.h"
#include "game/grlib.h"
#include "game/grglobal.h"
#include "game/lbarealight.h"
#include "game/mpcoll.h"
#include "game/grcoll.h"
#include "game/grairglider.h"
#include "game/lbarealightzone.h"
#include "game/grfog.h"

static inline s32 inBox(Vec3* p, Vec3* c, Vec3* e)
{
    f32 d;
    d = p->x - c->x;
    if (d < 0.0f) {
        d = -d;
    }
    if (d <= 0.01f + e->x) {
        d = p->y - c->y;
        if (d < 0.0f) {
            d = -d;
        }
        if (d <= 0.01f + e->y) {
            d = p->z - c->z;
            if (d < 0.0f) {
                d = -d;
            }
            if (d <= 0.01f + e->z) {
                return 1;
            }
        }
    }
    return 0;
}
static inline Vec3* vpass(Vec3* v) { return v; }
static inline s32 check(GrGlobal* g, s32 id, Vec3* pos, f32* bestp)
{
    GrCollZone* o = &g->zone[id];
    s32 j;
    f32 f;
    if ((o->face[0].kind & 0x1ffffff) != 0x20 || !o->enabled) {
        return 0;
    }
    if (!o->light->enabled) {
        return 0;
    }
    if (!inBox(pos, &o->aabb.center, &o->aabb.extents)) {
        return 0;
    }
    for (j = 0; j < 6; j++) {
        f = mpcollreport_SignedPlaneDistance(pos, vpass(g->zone[id].face[j].vtx[0]), &g->zone[id].face[j].normal);
        if (f > 0.0f) {
            break;
        }
        if (g->zone[id].face[j].kind == 0x2000020 && f > *bestp) {
            *bestp = f;
        }
    }
    return j == 6;
}
static inline LbAreaLightZone* getZone(LbAreaLight* y) { return y->zone; }
static inline void hit(GrGlobal* g, s32 id, LbAreaLightUser* self, f32 best)
{
    LbAreaLight* y = g->zone[id].light;
    LbAreaLightZone* c = getZone(y);
    f32 d = c->kind3.fade_dist * grGetStageScale();
    f32 n = -best;
    lbarealight_AddPosLight(self, y, c->kind3.flag, &c->kind3.pos, n >= d ? 1.0f : n / d);
}

static inline LbKdtree* ggGrid(GrGlobal* g) { return g->tree; }
static inline LbKdColl* ggIt(GrGlobal* g) { return g->kdcoll; }

void grAreaLight_UserCallback(LbAreaLightUser* self) {
    GrGlobal* g = grGlobalP;
    LbKdtree* gr = ggGrid(g);
    LbKdColl* it = ggIt(g);
    Vec3* pos = &self->pos;
    MpCollAabb buf;
    s32 i;
    s32 k;
    f32 best;
    s32 ok;

    for (i = 0; i < g->coll.move_zone_num; i++) {
        s32 id = g->coll.moveZone[i] - g->zone;
        best = -3.4028235e38f;
        if (check(g, id, pos, &best)) {
            hit(g, id, self, best);
        }
    }
    mpBuildPointAabbCenterExtents(pos, &buf);
    fn_KdCollect_Start();
    lbKdCollCollectNodes(it, gr, &buf);
    fn_KdCollect_End();
    lbKdCollReset(it, gr);
    while ((k = lbKdCollGetNextObjId(it, gr, 1)) != -1) {
        best = -3.4028235e38f;
        if (check(g, k, pos, &best)) {
            hit(g, k, self, best);
        }
    }
}

void grAreaLight_Init(GrGlobal* obj) {
    LbAreaLightGlobalDesc desc;

    lbarealight_Init();
    lbarealight_SetCallback(grAreaLight_UserCallback);
    desc.prio = 0;
    desc.var_priority = 0x28;
    desc.flag = 3;
    grGetKirbyLightParam(&desc.param.ambient, &desc.param.diffuse.color, &desc.param.diffuse.pos);
    desc.param.diffuse_a.color.r = desc.param.diffuse_a.color.g = desc.param.diffuse_a.color.b = 0;
    desc.param.diffuse_a.color.a = 0xFF;
    desc.param.diffuse_a.pos.x = 0.0f;
    desc.param.diffuse_a.pos.y = 0.0f;
    desc.param.diffuse_a.pos.z = -1.0f;
    obj->area_light = lbarealight_CreateGlobal(&desc);
}

void fn_grAreaLight_Free(void) {
    lbarealight_FreeAll();
}

/* lbarealightzone.h declares the definition void (it ends in a tail call to lbarealight_Create, whose light stays in r3) */

void grAreaLight_CreateZone(GrColl* obj, s32 i) {
    GrCollZone* e = &obj->zone[i];
    e->light = lbarealight_CreateZone(e->lightDesc);
}

static inline BOOL isZero(Vec3* v) {
    if (v->x >= 9.99999975e-06f || v->x <= -9.99999975e-06f ||
        v->y >= 9.99999975e-06f || v->y <= -9.99999975e-06f ||
        v->z >= 9.99999975e-06f || v->z <= -9.99999975e-06f)
    {
        return FALSE;
    }
    return TRUE;
}

void grAreaLight_UpdateZone(GrColl* obj, s32 i) {
    Vec3 v;
    Vec3 v2;
    GXColor c1, c0;
    LbAreaLight* l;
    l = obj->zone[i].light;
    if (!(l->flag & 6)) {
        return;
    }
    grcoll_GetZoneAxisZ(obj, i, &v);
    if (isZero(&v)) {
        grGetKirbyLightParam(&c0, &c1, &v);
    } else {
        v.x *= -1.0f;
        v.y *= -1.0f;
        v.z *= -1.0f;
    }
    if (l->flag & 2) {
        lbarealight_SetDiffusePos(l, &v);
    }
    if (l->flag & 4) {
        lbarealight_SetDiffuseAPos(l, &v);
    }
    grcoll_GetZoneTranslate(obj, i, &v2);
    lbarealight_SetZonePos(l, &v2);
}

void grAreaLight_LerpGlobal(GrGlobal* gp, LbAreaLightGlobalDesc* a, LbAreaLightGlobalDesc* b, f32 t) {
    fn_lbarealight_LerpGlobal(a, b, gp->area_light, t);
}

/* coll is the stage's &GrGlobal.coll (gryakulighttunnel.c); zone i is a light zone, so its light is the LbAreaLight
 * grAreaLight_CreateZone stored there */
void grAreaLight_LerpZone(GrColl* coll, s32 i, struct LbAreaLightDesc* a, struct LbAreaLightDesc* b, f32 t) {
    GrCollZone* zone = &coll->zone[i];
    lbarealight_LerpZone(a, b, zone->light, t);
}
