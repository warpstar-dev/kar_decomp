#include "types.h"
#include "game/itwork.h"
#include "game/simpleshadow.h"
#include "game/itdata.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "game/itmap.h"

void CityItem_CreateSimpleShadowGObj(ItWork* p) {
    p->shadow_gobj = SimpleShadow_CreateGObj(0);
    p->shadow_active = 1;
}

void Item_FreeShadow(ItWork* p) {
    if (p->shadow_gobj != NULL) {
        HSD_GObjFree(p->shadow_gobj);
        p->shadow_gobj = NULL;
    }
}

void CityItem_SetShadowUpdate(ItWork* p) {
    p->shadow_update = 1;
}

void Item_UpdateSimpleShadowRender(ItWork* p) {
    struct HSD_GObj* o = p->shadow_gobj;
    if (o != NULL) {
        if (p->shadow_active && p->in_view) {
            SimpleShadow_SetRenderEnable(o);
        } else {
            SimpleShadow_SetRenderDisable(o);
        }
    }
}

/* The simple item shadow (ItWork.shadow_gobj, a SimpleShadow volume; CityItem_CreateSimpleShadowGObj creates it): cast
 * down along gravity_dir, its extents shrink with the distance to the hit. */

static inline s32 updB2(ItWork* self)
{
    s32 r;
    if (self->no_shadow) {
        r = 0;
        self->shadow_active = r;
    } else {
        r = 1;
        self->shadow_active = r;
    }
    return r;
}

void CityItem_UpdateShadowSizeAndVis(ItWork* self)
{
    Vec3 pos;
    Vec3 b;
    Vec3 a;
    Vec3 sc;
    s32 t;
    f32 d;

    if (self->shadow_gobj == NULL) {
        return;
    }
    if (updB2(self) == 0) {
        return;
    }
    if (!self->shadow_update) {
        return;
    }
    if (self->coll_mode != 3) {
        t = Item_RaycastDown(self, &pos, 30.0f);
    } else {
        t = self->spawn_ray;
        pos = self->land_pos;
    }
    if (Item_IsFaceIdInvalid(t) == 0 && (d = Item_VecDistance(&self->pos, &pos)) < 30.0f) {
        itUpdateGravity(self);
        b = a = pos;
        b.x = b.x - 10.0f * self->gravity_dir.x;
        b.y = b.y - 10.0f * self->gravity_dir.y;
        a.x = 10.0f * self->gravity_dir.x + a.x;
        a.y = 10.0f * self->gravity_dir.y + a.y;
        a.z = 10.0f * self->gravity_dir.z + a.z;
        SimpleShadow_SetUp(self->shadow_gobj, &self->forward);
        SimpleShadow_SetEndpoints(self->shadow_gobj, &b, &a);
        if (self->kind_group == 0) {
            f32 v2 = itCommonParam->box_shadow_size * self->scale;
            sc.x = v2;
            sc.z = v2;
        } else {
            f32 v2 = itCommonParam->shadow_size * self->scale;
            sc.x = v2;
            sc.z = v2;
        }
        sc.x = sc.x * (1.0f - d / 30.0f);
        sc.y = 1.0f;
        sc.z = sc.z * (1.0f - d / 30.0f);
        SimpleShadow_SetExtents(self->shadow_gobj, &sc);
    } else {
        self->shadow_active = 0;
    }
    if (self->coll_mode == 0 && Item_IsSpawnRayOnMoveFace(self) == 0 && !self->var_keep_coll) {
        self->shadow_update = 0;
    }
}
