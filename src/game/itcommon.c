#include "types.h"
#include "dolphin/mtxtypes.h"
#include "msl/string.h"
#include "msl/math_ppc.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include <sysdolphin/baselib/jobj.h>
#include "sysdolphin/baselib/jobj.h"
#include "sysdolphin/baselib/random.h"
#include "sysdolphin/baselib/dobj.h"
#include "sysdolphin/baselib/mobj.h"
#include "sysdolphin/baselib/objalloc.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/itwork.h"
#include "game/lbvector.h"
#include "game/lbairride.h"
#include "game/itdata.h"
#include "game/grboxgenerator.h"
#include "game/hitcoll.h"
#include "game/clobject.h"

void Item_ClearMotionAccelAndVelocity(ItWork* p) {
    p->vel.x = p->vel.y = p->vel.z = p->accel.x = p->accel.y = p->accel.z = 0.0f;
}

void CityItem_InitForwardAndUp(ItWork* p, Vec3* forward, Vec3* up) {
    Vec3 tmp;
    lbvector_NormalizeWithAxisFallback(up, &p->up);
    lbvector_CrossNormalize(&p->up, forward, &tmp);
    lbvector_CrossNormalize(&tmp, &p->up, &p->forward);
}

void CityItem_UpdatePosition(ItWork* p) {
    JObj_SetOrientationMtx(GET_JOBJ(p->gobj), &p->forward, &p->up, &p->pos, p->scale * p->attr.scale);
}

void Item_ClampFallSpeed(ItWork* p, f32 max_fall) {
    max_fall = -max_fall;
    if (p->vel.y < max_fall) {
        p->vel.y = max_fall;
    }
}

void Item_RotateOrientationAxes(ItWork* p, s32 mode, f32 ang) {
    Vec3 tmp;
    Vec3 a;
    Vec3 b;
    Vec3 c;
    Vec3 d;
    if (mode == 0) {
        tmp = p->up;
        lbvector_CrossNormalize(&p->up, &p->forward, &a);
        lbvector_RotateAboutAxis(&tmp, &a, ang);
        lbvector_NormalizeWithAxisFallback(&tmp, &p->up);
        lbvector_CrossNormalize(&p->up, &p->forward, &b);
        lbvector_CrossNormalize(&b, &p->up, &p->forward);
    } else if (mode == 1) {
        tmp = p->forward;
        lbvector_RotateAboutAxis(&tmp, &p->up, ang);
        lbvector_NormalizeWithAxisFallback(&p->up, &p->up);
        lbvector_CrossNormalize(&p->up, &tmp, &c);
        lbvector_CrossNormalize(&c, &p->up, &p->forward);
    } else if (mode == 2) {
        tmp = p->up;
        lbvector_RotateAboutAxis(&tmp, &p->forward, ang);
        lbvector_NormalizeWithAxisFallback(&tmp, &p->up);
        lbvector_CrossNormalize(&p->up, &p->forward, &d);
        lbvector_CrossNormalize(&d, &p->up, &p->forward);
    }
    JObj_SetOrientationMtx(GET_JOBJ(p->gobj), &p->forward, &p->up, &p->pos, p->scale * p->attr.scale);
}

static inline f32 my_fabs(f32 x)
{
    if (x < 0.0f) {
        return -x;
    }
    return x;
}

s32 Item_SetJObjOrientation(ItWork* p, HSD_JObj* j, Vec3* a, Vec3* b) {
    Vec3 v;
    Vec3 tmp;
    s32 r = 1;
    f32 scale = p->scale * p->attr.scale;
    f32 fa = my_fabs(a->y);
    f32 fb = my_fabs(b->y);
    if (fb == fa) {
        r = 0;
    } else {
        lbvector_CrossNormalize(a, b, &tmp);
        HSD_JObjGetTranslation(j, &v);
        v.x *= scale;
        v.y *= scale;
        v.z *= scale;
        v.x = p->pos.x + v.x;
        v.y = p->pos.y + v.y;
        v.z = p->pos.z + v.z;
        v.x = p->vel.x + v.x;
        v.y = p->vel.y + v.y;
        v.z = p->vel.z + v.z;
        JObj_SetOrientationMtx(j, b, a, &v, scale);
    }
    return r;
}

void Item_ClearJObjMtxFlags(ItWork* unused, HSD_JObj* jobj) {
    HSD_JObjClearMtxFlags(jobj);
}

/* r with a random sign (Box_SpawnItems's yaw spread). A plain static, compiled here, so its -1.0f is pooled ahead of
 * sqrtf's 0.5 / 3.0 (as in the DOL); auto-inlined, the copy stripped by mwld. */
static f32 randomSign(f32 r) {
    if (HSD_Randi(2) != 0) {
        r *= -1.0f;
    }
    return r;
}

f32 Item_VecDistance(Vec3* a, Vec3* b) {
    f32 dx = a->x - b->x;
    f32 dy = a->y - b->y;
    f32 dz = a->z - b->z;
    return sqrtf(dx * dx + dy * dy + dz * dz);
}

void Item_ShowJObj(HSD_JObj* jobj)
{
    HSD_JObjClearFlagsAll(jobj, 0x10);
}

void Item_HideJObj(HSD_JObj* jobj)
{
    HSD_JObjSetFlagsAll(jobj, 0x10);
}

void Item_ClearBlinkState(ItWork* p) { memset(&p->var_blink_visible, 0, 0xC); }

s32 Item_TickBlinkVisibility(ItWork* p, s32 reset, s32 limit) {
    if (p->gobj != NULL) {
        if (p->blink_num >= limit) {
            return 0;
        }
        if (p->blink_timer > 0) {
            p->blink_timer--;
        } else {
            p->blink_timer = reset;
            p->var_blink_visible ^= 1;
            if (p->var_blink_visible) {
                HSD_JObjClearFlagsAll(GET_JOBJ(p->gobj), 0x10);
            } else {
                HSD_JObjSetFlagsAll(GET_JOBJ(p->gobj), 0x10);
                p->blink_num++;
            }
        }
    }
    return 1;
}

void fn_Item_SetSpawned(ItWork* p) { p->var_spawned = 1; }

void fn_Item_ReleaseBoxGeneratorSlot(ItWork* p) {
    fn_grBoxGenerator_OnItemRelease(p->gobj);
}

void Item_SetDespawnPauseFlag(ItWork* p) { p->despawn_paused = 1; }

void Item_ClearDespawnPauseFlag(ItWork* p) { p->despawn_paused = 0; }

void Item_InitDesc(ItemSpawn* p, s32 kind, s32 spawn_tag, Vec3* c, Vec3* d, Vec3* e, s32 gene_group, s32 drop_tier, s32 is_airborne, s32 coll_kind, s32 spawn_point, s32 spawn_point_kind, f32 fl) {
    p->spawn_tag = spawn_tag;
    p->kind = kind;
    p->pos.x = c->x;
    p->pos.y = c->y;
    p->pos.z = c->z;
    if (d != NULL) {
        p->up.x = d->x;
        p->up.y = d->y;
        p->up.z = d->z;
    }
    if (e != NULL) {
        p->forward.x = e->x;
        p->forward.y = e->y;
        p->forward.z = e->z;
    }
    p->scale = fl;
    p->gene_group = gene_group;
    p->drop_tier = drop_tier;
    p->is_airborne = is_airborne;
    p->spawn_point = spawn_point;
    p->spawn_point_kind = spawn_point_kind;
    p->coll_kind = coll_kind;
    p->owner = NULL;
    p->exist_index = Item_GetSpawnedItemTotal(spawn_point_kind);
    if (itCommonParam->lifetime_variance != 0) {
        p->lifetime = HSD_Randi(itCommonParam->lifetime_variance);
    } else {
        p->lifetime = 0;
    }
    p->lifetime += itCommonParam->lifetime_min;
    p->var_keep_coll = 0;
    if (p->kind >= ITKIND_HYDRAPARTS_A && p->kind <= ITKIND_DRAGOONPARTS_C) {
        p->flags = 0;
    } else if (itIsEventActive(4)) {
        p->flags |= 4;
    } else {
        p->flags = 0;
    }
}

static inline f32 cvf(s32 v) { return v; }
void Box_SpawnItems(ItWork* box)
{
    Vec3 pos;
    HSD_JObj* jobj = GObj_GetJObjAtIndex(box->gobj, 1);
    f32 offs[4] = {0.0f, 180.0f, 90.0f, -90.0f};
    Vec3 vel;
    s32 id;
    s32 item;
    s32 i;
    s32 count;
    f32 r;

    JObj_GetWorldPosition(jobj, NULL, &pos);
    if (box->kind_group == 0 && box->content_kind != -1) {
        id = box->content_kind;
        count = 1;
    } else {
        id = CityItemSpawn_GetRandomItemID(box->gene_group, -1, 6);
        if ((id >= 3 && id <= 0x12) || itIsEventActive(0x10) != 0) {
            if (box->drop_tier == 1) {
                count = 2;
            } else if (box->drop_tier == 2) {
                count = 4;
            } else {
                count = 1;
            }
        } else {
            count = 1;
        }
    }
    memset(box->spawned, 0, 0x10);
    if (id == -1) {
        return;
    }
    for (i = 0; i < count; i++) {
        vel = box->forward;
        if (Item_CanSpawnMoreItems(1) == 0) {
            return;
        }
        if (offs[i] != cvf(0.0f)) {
            r = randomSign(HSD_Randi(itCommonParam->drop_yaw_spread));
            lbvector_RotateAboutAxis(&vel, &box->up, 0.017453292f * (r + offs[i]));
        }
        if (i == 0 || itIsEventActive(0x10) != 0) {
            item = id;
        } else {
            item = CityBox_DecideSubsequentPatch(id, 6);
        }
        if (item != -1) {
            if (count == 1) {
                box->spawned[i] = itlib_ThrowItemToHeight(item, 2, &pos, &vel, 0,
                    itCommonParam->drop_height_min + cvf(HSD_Randi(itCommonParam->drop_height_max - itCommonParam->drop_height_min)), 1.5707964f);
            } else {
                r = itCommonParam->drop_height_min + cvf(HSD_Randi(itCommonParam->drop_height_max - itCommonParam->drop_height_min));
                box->spawned[i] = itlib_ThrowItemToHeight(item, 2, &pos, &vel, 1, r,
                    0.017453292f * (itCommonParam->drop_angle_min + cvf(HSD_Randi(itCommonParam->drop_angle_max - itCommonParam->drop_angle_min))));
            }
            if (box->spawned[i] != NULL) {
                ((ItWork*)box->spawned[i]->user_data)->owner = box->gobj;
            }
        }
    }
}

void Item_SetVanishOnPickup(ItWork* p) { p->vanish_on_pickup = 1; }

void Item_SetAttachAnim(ItWork* p, s32 attach_anim) { p->attach_anim = attach_anim; }

void Item_ApplyTranslucentMaterialToModel(HSD_JObj* j, f32 a) {
    HSD_DObj* d;
    HSD_TObj* t;
    for (; j != NULL; j = j->next) {
        if (HSD_JObjGetFlags(j) & 0x70000000) {
            HSD_JObjClearFlags(j, 0x70000000);
            HSD_JObjSetFlags(j, 0x20000000);
        }
        if (HSD_JObjGetFlags(j) & 0x1C0000) {
            HSD_JObjClearFlags(j, 0x1C0000);
            HSD_JObjSetFlags(j, 0x80000);
        }
        for (d = j->u.dobj; d != NULL; d = d->next) {
            HSD_DObjClearFlags(d, 0xA);
            HSD_DObjSetFlags(d, 4);
            if (d->mobj != NULL) {
                HSD_MObjClearFlags(d->mobj, 0x28000000);
                HSD_MObjSetFlags(d->mobj, 0x40002000);
                HSD_MObjSetAlpha(d->mobj, a);
                if (d->mobj->pe != NULL) {
                    d->mobj->pe->flags = 0x33;
                    d->mobj->pe->type = 1;
                    d->mobj->pe->src_factor = 4;
                    d->mobj->pe->dst_factor = 5;
                    d->mobj->pe->ref0 = 0;
                    d->mobj->pe->ref1 = 0xFF;
                    d->mobj->pe->alpha_op = 0;
                    d->mobj->pe->alpha_comp0 = 4;
                    d->mobj->pe->alpha_comp1 = 3;
                }
                for (t = d->mobj->tobj; t != NULL; t = t->next) {
                    t->flags = t->flags & ~0x00F00000;
                    t->flags = t->flags | 0x300000;
                }
                HSD_MObjCompileTev(d->mobj);
            }
        }
        if (j->child != NULL) {
            Item_ApplyTranslucentMaterialToModel(j->child, a);
        }
    }
}

void Item_BeginModelFadeIn(HSD_GObj* g, f32 alpha_step) {
    ItWork* p = g->user_data;
    Item_ShowModel(g);
    p->alpha = 0.0f;
    p->alpha_step = alpha_step;
    Item_ApplyTranslucentMaterialToModel(g->hsd_obj, p->alpha);
}

s32 Item_TickModelFadeIn(HSD_GObj* g) {
    ItWork* p = g->user_data;
    if (p->alpha < 1.0f) {
        Item_ApplyTranslucentMaterialToModel(g->hsd_obj, p->alpha);
        p->alpha = p->alpha + p->alpha_step;
        return 1;
    }
    HSD_ObjFree(&item_joint_alloc_data, p->joints);
    HSD_ObjFree(&item_dobj_alloc_data, p->parts.dobjs);
    HSD_ObjFree(&item_tobj_alloc_data, p->parts.tobjs);
    HSD_GObjObjectRemove(g);
    Item_FreeCollisionHandle(p);
    Item_LoadModel(g);
    Item_AllocModelLists(p);
    itparts_CollectModelPartTables(g);
    Item_InitDisplayGroups(g);
    CityItem_InitHurtData(p);
    JObj_SetOrientationMtx(GET_JOBJ(p->gobj), &p->forward, &p->up, &p->pos, p->scale * p->attr.scale);
    clobject_ResetHandle(p->coll, 0, p->scale, p->is_airborne, 0);
    HurtData_BeginIntangibility(p->coll);
    Item_InitTrigger(p);
    return 0;
}

void Item_BeginModelFadeOut(HSD_GObj* g, f32 alpha_step) { ItWork* p = g->user_data; p->alpha = 1.0f; p->alpha_step = alpha_step; Item_ApplyTranslucentMaterialToModel(g->hsd_obj, p->alpha); }

s32 Item_TickModelFadeOut(HSD_GObj* g) {
    ItWork* p = g->user_data;
    if (p->alpha > 0.0f) {
        Item_ApplyTranslucentMaterialToModel(g->hsd_obj, p->alpha);
        p->alpha = p->alpha - p->alpha_step;
        return 1;
    }
    Item_HideModel(g);
    return 0;
}
