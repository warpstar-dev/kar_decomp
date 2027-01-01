#include "types.h"
#include "dolphin/mtxtypes.h"
#include "msl/string.h"
#include "dolphin/mtx.h"
#include "dolphin/os/OSError.h"
#include "msl/math.h"
#include "msl/trig_inline.h"
#include "msl/float.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/debug.h"
#include "game/itdata.h"
#include "game/itwork.h"
#include "game/lbairride.h"
#include "game/grboxgenerator.h"
#include "game/lbvector.h"
#include "game/grlib.h"
#include "game/vecinline.h"

void fn_Item_LoadItemAssets(void) {
    LoadItCommonInCTMode();
}

void Item_GetWorldPosition(HSD_GObj* g, Vec3* out) { ItWork* p = g->user_data; *out = p->pos; }

void fn_Item_GetPrimaryJobjPosition(HSD_GObj* g, Vec3* out) { JObj_GetWorldPosition(((ItWork*)g->user_data)->joints[1], NULL, out); }

s32 Item_GetSpawnPoint(HSD_GObj* gobj)
{
    return ((ItWork*)gobj->user_data)->spawn_point;
}

s32 Item_GetSpawnPointKind(HSD_GObj* gobj)
{
    return ((ItWork*)gobj->user_data)->spawn_point_kind;
}

s32 ItemGObj_GetKindGroup(HSD_GObj* gobj)
{
    return ((ItWork*)gobj->user_data)->kind_group;
}

s32 Item_GetState(HSD_GObj* gobj)
{
    return ((ItWork*)gobj->user_data)->state;
}

void Item_ShowModel(HSD_GObj* g) { ItWork* p = g->user_data; Item_ShowJObj(g->hsd_obj); p->model_hidden = 0; }

void Item_HideModel(HSD_GObj* g) { ItWork* p = g->user_data; Item_HideJObj(g->hsd_obj); p->model_hidden = 1; }

s32 Item_IsModelVisible(HSD_GObj* g) { ItWork* p = g->user_data; return !p->model_hidden; }

s32 Item_CanSpawnMoreItems(s32 x) { if (x + Item_GetWorldNum(x) < 100) return 1; return 0; }

s32 Item_IsLiveGObj(HSD_GObj* gobj)
{
    s32 r = 0;
    if (gobj != NULL) {
        HSD_GObj* it;
        for (it = HSD_GObjPLinkHead[13]; it != NULL; it = it->next) {
            if (gobj == it) {
                r = 1;
                break;
            }
        }
    }
    return r;
}

s32 Item_IsBumpable(HSD_GObj* g) { ItWork* p = g->user_data; if (p->var_bumpable && !p->trigger_off) return 1; return 0; }

s32 Item_IsPickupEnabled(HSD_GObj* g) { ItWork* p = g->user_data; if (p->var_no_pickup || p->respawn_waiting) return 0; return 1; }

void Item_ClearPickupWait(HSD_GObj* g) { ItWork* p = g->user_data; p->respawn_waiting = 0; p->respawn_timer = -1; }

void Item_DisablePickup(HSD_GObj* g) { ItWork* p = g->user_data; p->respawn_waiting = 1; p->respawn_timer = -1; }

void Item_SetPickupWait(HSD_GObj* g, s32 respawn_timer) { ItWork* p = g->user_data; p->respawn_waiting = 1; p->respawn_timer = respawn_timer; }

void Item_SetInfiniteLifetime(HSD_GObj* g) { ((ItWork*)g->user_data)->lifetime = -1; }

void Item_SetLifetime(HSD_GObj* g, s32 lifetime) { ((ItWork*)g->user_data)->lifetime = lifetime; }

s32 Item_CopyKindPairs(HSD_GObj* g, ItKindPair* dst) {
    s32 r = 0;
    ItWork* p = g->user_data;
    ItKindPairs* q;
    if (g != NULL && p != NULL && (q = p->attr.kind_pairs) != NULL) {
        r = q->count;
        memcpy(dst, q->pairs, r * 8);
    }
    return r;
}

s32 Item_GetBoxContentKind(HSD_GObj* g) { ItWork* p = g->user_data; if (p->kind_group != 0) return -1; return p->content_kind; }

void Item_SetBoxContentKind(HSD_GObj* g, s32 content_kind) {
    ItWork* p = g->user_data;
    if (p->kind_group == 0) {
        p->content_kind = content_kind;
    }
}

s32 CityItemSpawn_GetRandomBreakItem(s32 a, s32 b) {
    return CityItemSpawn_GetRandomItemID(a, b, 2);
}

/* the item spawn helpers (itlib_SpawnArcedThrowItem .. itlib_SpawnItemAtPos) */

static inline f64 sqrt_d(f64 x)
{
    if (x > 0.0) {
        f64 guess = __frsqrte(x);
        guess = 0.5 * guess * (3.0 - guess * guess * x);
        guess = 0.5 * guess * (3.0 - guess * guess * x);
        guess = 0.5 * guess * (3.0 - guess * guess * x);
        guess = 0.5 * guess * (3.0 - guess * guess * x);
        return x * guess;
    } else if (x == 0) {
        return 0;
    } else if (x) {
        return NAN;
    }
    return HUGE_VALF;
}

HSD_GObj* itlib_SpawnArcedThrowItem(s32 kind, s32 spawn_tag, Vec3* from, Vec3* to, s32 mode, f32 ang)
{
    Vec3 r;
    Vec3 vel;
    Vec3 dir;
    Vec3 out;
    Vec3 axis;
    ItemSpawn spawn;
    HSD_GObj* gobj;
    f32 neg = -1.0f;
    BOOL skip;
    f32 g;
    f32 h;
    f32 len;
    f32 t;
    f32 k;

    skip = 0;
    grGetGravity(to, &dir);
    g = itCommonParam->gravity;
    vel.x = dir.x * neg;
    vel.y = dir.y * neg;
    vel.z = dir.z * neg;
    r.x = to->x - from->x;
    r.y = to->y - from->y;
    r.z = to->z - from->z;
    memset(&out, 0, sizeof(Vec3));
    h = -lbvector_ProjectOntoPlane(&dir, &r, &r);
    len = PSVECMag(&r);
    if (ang >= 1.5707964f) {
        skip = 1;
    }
    if (len < 0.00001f) {
        skip = 1;
        r.x = 0.0f;
        r.y = 0.0f;
        r.z = -1.0f;
    }
    if (skip == 0) {
        t = tan(ang);
        k = g * (t * t + 1.0f) / (2.0f * (len * t - h));
        g = len * sqrt_d(k);
        if (lbEqZero(PSVECMag(&r))) {
            OSReport("*** Item throw front dir is Zero!\n");
            __assert("itlib.c", 0x29B, "0");
        }
        if (0.0f == r.x && 1.0f == r.y && 0.0f == r.z) {
            OSReport("*** Item throw front dir is Irregul(%f, %f, %f)!\n", r.x, r.y, r.z);
            __assert("itlib.c", 0x29E, "0");
        }
        lbvector_CrossNormalize(&dir, &r, &axis);
        k = 1.0f / len;
        r.x *= k;
        r.y *= k;
        r.z *= k;
        lbvector_RotateAboutAxis(&r, &axis, ang);
        out.x = r.x * g;
        out.y = r.y * g;
        out.z = r.z * g;
    } else {
        out = r;
        if (1.5707964f == ang) {
            k = PSVECMag(&r);
            out.x = -dir.x * k;
            out.y = -dir.y * k;
            out.z = -dir.z * k;
        }
    }
    if (mode == 1) {
        spawn.coll_kind = 1;
    } else {
        spawn.coll_kind = 2;
    }
    Item_InitDesc(&spawn, kind, spawn_tag, from, &vel, &r, -1, -1, 1, spawn.coll_kind, -1, -1, 1.0f);
    gobj = Item_Create(&spawn);
    if (gobj != NULL && Item_GetKindGroup(spawn.kind) != 0) {
        ((ItWork*) gobj->user_data)->vel = out;
    }
    return gobj;
}

HSD_GObj* itlib_ThrowItemToHeight(s32 kind, s32 spawn_tag, Vec3* to, Vec3* in, s32 mode, f32 a, f32 ang)
{
    Vec3 r;
    Vec3 axis;
    Vec3 vel;
    Vec3 dir;
    Vec3 out;
    ItemSpawn spawn;
    HSD_GObj* gobj;
    f32 neg = -1.0f;
    f32 g;
    f32 t;

    if (ang >= 1.5707964f) {
        ang = 1.5707964f;
    }
    grGetGravity(to, &dir);
    g = itCommonParam->gravity;
    vel.x = dir.x * neg;
    vel.y = dir.y * neg;
    vel.z = dir.z * neg;
    r.x = in->x;
    r.y = in->y;
    r.z = in->z;
    if (lbEqZero(PSVECMag(&r))) {
        OSReport("*** Item throw front dir is Zero!\n");
        __assert("itlib.c", 0x2FC, "0");
    }
    if (0.0f == r.x && 1.0f == r.y && 0.0f == r.z) {
        OSReport("*** Item throw front dir is Irregul(%f, %f, %f)!\n", r.x, r.y, r.z);
        __assert("itlib.c", 0x2FF, "0");
    }
    t = itSin(ang);
    g = 2.0f * g;
    t = g * a / (t * t);
    a = sqrt_d(t);
    lbvector_CrossNormalize(&dir, &r, &axis);
    lbvector_RotateAboutAxis(&r, &axis, ang);
    out.x = r.x * a;
    out.y = r.y * a;
    out.z = r.z * a;
    if (mode == 1) {
        spawn.coll_kind = 1;
    } else {
        spawn.coll_kind = 2;
    }
    Item_InitDesc(&spawn, kind, spawn_tag, to, &vel, &r, -1, -1, 1, spawn.coll_kind, -1, -1, 1.0f);
    gobj = Item_Create(&spawn);
    if (gobj != NULL && Item_GetKindGroup(spawn.kind) != 0) {
        ((ItWork*) gobj->user_data)->vel = out;
    }
    return gobj;
}

f32 itSin(f32 x)
{
    if (x) {
        if (x < 0.0f) {
            return -sinPos(-x);
        }
        return sinPos(x);
    }
    return 0.0f;
}

HSD_GObj* itlib_SpawnThrowItem(s32 kind, s32 spawn_tag, Vec3* pos, Vec3* v, f32 ang, f32 speed)
{
    Vec3 axis;
    Vec3 r;
    Vec3 vel;
    Vec3 dir;
    ItemSpawn spawn;
    HSD_GObj* gobj;
    f32 neg = -1.0f;
    ItWork* it;

    grGetGravity(pos, &dir);
    vel.x = dir.x * neg;
    vel.y = dir.y * neg;
    vel.z = dir.z * neg;
    spawn.coll_kind = 1;
    Item_InitDesc(&spawn, kind, spawn_tag, pos, &vel, v, -1, -1, 1, spawn.coll_kind, -1, -1, 1.0f);
    gobj = Item_Create(&spawn);
    if (gobj != NULL && Item_GetKindGroup(spawn.kind) != 0) {
        it = gobj->user_data;
        if (lbEqZero(PSVECMag(v))) {
            OSReport("*** Item throw front dir is Zero!\n");
            __assert("itlib.c", 0x355, "0");
        }
        if (0.0f == v->x && 1.0f == v->y && 0.0f == v->z) {
            OSReport("*** Item throw front dir is Irregul(%f, %f, %f)!\n", v->x, v->y, v->z);
            __assert("itlib.c", 0x358, "0");
        }
        lbvector_CrossNormalize(&dir, v, &axis);
        r = *v;
        lbvector_RotateAboutAxis(&r, &axis, ang);
        it->vel.x = r.x * speed;
        it->vel.y = r.y * speed;
        it->vel.z = r.z * speed;
    }
    return gobj;
}

HSD_GObj* itlib_SpawnThrowItemWithPickupWait(s32 kind, s32 spawn_tag, Vec3* pos, Vec3* v, s32 respawn_timer, f32 ang, f32 speed)
{
    HSD_GObj* gobj = itlib_SpawnThrowItem(kind, spawn_tag, pos, v, ang, speed);
    if (gobj != NULL) {
        ItWork* it = gobj->user_data;
        it->respawn_waiting = 1;
        it->respawn_timer = respawn_timer;
    }
    return gobj;
}

HSD_GObj* itlib_SpawnItemAtPos(s32 kind, s32 spawn_tag, s32 type, Vec3* pos)
{
    ItemSpawn spawn;

    spawn.forward.x = 0.0f;
    spawn.forward.y = 0.0f;
    spawn.forward.z = -1.0f;
    spawn.up.x = 0.0f;
    spawn.up.y = 1.0f;
    spawn.up.z = 0.0f;
    switch (type) {
    case 0:
        spawn.is_airborne = 0;
        spawn.coll_kind = 2;
        break;
    case 1:
        spawn.is_airborne = 0;
        spawn.coll_kind = 1;
        break;
    case 2:
        spawn.is_airborne = 1;
        spawn.coll_kind = 2;
        break;
    case 3:
        spawn.is_airborne = 1;
        spawn.coll_kind = 1;
        break;
    case 4:
        spawn.is_airborne = 1;
        spawn.coll_kind = 3;
        break;
    default:
        spawn.is_airborne = -1;
        spawn.coll_kind = 0;
        break;
    }
    Item_InitDesc(&spawn, kind, spawn_tag, pos, NULL, NULL, -1, -1, spawn.is_airborne, spawn.coll_kind, -1, -1, 1.0f);
    return Item_Create(&spawn);
}

struct HitObject* ItemGObj_GetHurtData(HSD_GObj* gobj)
{
    return ((ItWork*)gobj->user_data)->coll;
}

void itSetCitySpawned(HSD_GObj* gobj) {
    ((ItWork*)gobj->user_data)->city_spawned = 1;
}

void itReleaseCitySpawn(HSD_GObj* gobj) {
    if (((ItWork*)gobj->user_data)->city_spawned) {
        CityItemSpawn_DecrementNum(gobj);
    }
}

void itClearLegendaryPiece(s32 kind) {
    CityItemSpawn_ClearLegendaryPiece(kind);
}

s32 CityItem_IsGoodPatch(s32 kind) {
    ItKindPairs* p = itdata_GetKindPairs(kind);
    if (p == NULL || p->item_group == 0 || p->item_group == 2) {
        return 0;
    }
    return 1;
}

/* The kind's ItKindPairs.item_group (grboxgenerator.c tests it against 2). */
s32 CityItem_GetItemGroup(s32 kind) {
    ItKindPairs* p = itdata_GetKindPairs(kind);
    return p->item_group;
}

s32 CityItem_GetEventItem(s32 kind) {
    return CityItemSpawn_GetEventItem(kind);
}
