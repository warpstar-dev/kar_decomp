#include "types.h"
#include "dolphin/mtxtypes.h"
#include "dolphin/mtx.h"
#include "dolphin/os/OSError.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/debug.h"
#include "game/itwork.h"
#include "game/mpcoll.h"
#include "game/itdata.h"
#include "game/mplib.h"
#include "game/mnlib.h"
#include "game/lbairride.h"
#include "game/lbvector.h"
#include "game/grcoll.h"
#include "game/grlib.h"
#include "game/itmap.h"
#include "game/gmmain.h"
#include "game/vecinline.h"

void CityItem_AllocCollData(ItWork* o, s32 mode) {
    if (mode == 1) {
        o->coll_data = mpAllocSphereHandle(0);
        mpSetSphereFaceEnabled(o->coll_data, 1);
    } else {
        o->coll_data = NULL;
    }
    o->coll_mode = mode;
}

void CityItem_InitCollData(ItWork* p) {
    Vec3 v;
    ItAttr* d;
    f32 f;
    if (p->coll_data != NULL) {
        d = p->data->attr;
        f = d->sphere_radius * p->base_scale;
        v.x = d->sphere_offset.x * p->base_scale;
        v.y = d->sphere_offset.y * p->base_scale;
        v.z = d->sphere_offset.z * p->base_scale;
        mpInitSphere(p->coll_data, &p->pos, &p->forward, &p->up, &v, 0, f, 0.0f);
    }
}

void CityItem_FreeCollData(ItWork* cam) {
    if (cam->coll_data != NULL) {
        mpFreeSphereHandle(cam->coll_data);
        cam->coll_data = NULL;
    }
}

s32 Item_IsFaceIdInvalid(s32 id) {
    return grIsFaceIdInvalid(id);
}

s32 Item_GetEnvContact(ItWork* p, Vec3* normal, Vec3* out)
{
    MpCollReport* in = p->coll_data->contacts.report;
    s32 id = -1;
    MpCollFace* d;

    if (in->bykind[MpCollKind_Under].n != 0) {
        d = in->bykind[MpCollKind_Under].face[0];
        id = mpCollFaceGetUnderId(d, 0);
        d = p->coll_data->contacts.report->bykind[MpCollKind_Under].face[0];
        *out = *mpCollFaceGetUnderPos(d, 0);
    } else if (in->bykind[MpCollKind_Wall].n != 0) {
        d = in->bykind[MpCollKind_Wall].face[0];
        if (!(d->coll_info & GrCFK_Wall)) {
            __assert("mplib.h", 0x107, "cgf_all->coll_info & GrCFK_Wall");
        }
        id = d->list[MpCollKind_Wall].hits->id;
        d = p->coll_data->contacts.report->bykind[MpCollKind_Wall].face[0];
        if (!(d->coll_info & GrCFK_Wall)) {
            __assert("mplib.h", 0x11C, "cgf_all->coll_info & GrCFK_Wall");
        }
        *out = d->list[MpCollKind_Wall].hits->pos;
    } else if (in->bykind[MpCollKind_Top].n != 0) {
        d = in->bykind[MpCollKind_Top].face[0];
        if (!(d->coll_info & GrCFK_Top)) {
            __assert("mplib.h", 0x17A, "cgf_all->coll_info & GrCFK_Top");
        }
        id = d->list[MpCollKind_Top].hits->id;
        d = p->coll_data->contacts.report->bykind[MpCollKind_Top].face[0];
        if (!(d->coll_info & GrCFK_Top)) {
            __assert("mplib.h", 0x18F, "cgf_all->coll_info & GrCFK_Top");
        }
        *out = d->list[MpCollKind_Top].hits->pos;
    }
    if (id != -1 && normal != NULL) {
        grGetFaceNormal(id, normal);
    }
    return id;
}

s32 Item_RaycastDown(ItWork* p, Vec3* out, f32 t) {
    Vec3 a;
    Vec3 b;
    itUpdateGravity(p);
    a = p->pos;
    b.x = p->gravity_dir.x * t + a.x;
    b.y = p->gravity_dir.y * t + a.y;
    b.z = p->gravity_dir.z * t + a.z;
    return EnvColl_Raycast(&a, &b, out);
}

static inline s32 raycast(Vec3* a, Vec3* b, Vec3* c) { s32 v = EnvColl_Raycast(a, b, c); return v; }
s32 Item_Raycast(Vec3* start, Vec3* d, Vec3* out, s32 n, f32 t) {
    Vec3 cur;
    Vec3 next;
    s32 r;
    s32 i;
    cur = *start;
    for (i = 0; i < n; i++) {
        next.x = cur.x - d->x * t;
        next.y = cur.y - d->y * t;
        next.z = cur.z - d->z * t;
        r = raycast(&cur, &next, out);
        if (!grIsFaceIdInvalid(r)) {
            break;
        }
        cur = next;
    }
    return r;
}

/* Shared helpers (plain statics, auto-inlined; the out-of-line copies are stripped). Defined here, ahead of
 * CityItem_FindGroundBelow, they open the pool with -1.0f and 1.0f before its 100.0f / 0.2f. */
static void updateSweptSegment(ItWork* o)
{
    mpUpdateSweptSphereSegment(o->coll_data, &o->pos, &o->forward, &o->up, 0, 0.0f, -1.0f);
}

/* the landing face's normal, straight up when there is none */
static void getGroundNormal(ItWork* o, Vec3* out)
{
    if (grIsFaceIdInvalid(o->spawn_ray) == 0) {
        grGetFaceNormal(o->spawn_ray, out);
        return;
    }
    out->x = 0.0f;
    out->y = 1.0f;
    out->z = 0.0f;
}

s32 CityItem_FindGroundBelow(ItWork* obj, s32 flag, f32 s)
{
    Vec3 t;
    Vec3 q;
    Vec3 p;
    s32 r;
    s32 i;
    f32 dy;
    f32 dz;
    f32 dx;

    if (flag == 0) {
        itUpdateGravity(obj);
        p = obj->pos;
        for (i = 0; i < 10; i++) {
            s32 rr;
            f32 len = 100.0f;
            q.x = obj->gravity_dir.x * len + p.x;
            q.y = obj->gravity_dir.y * len + p.y;
            q.z = obj->gravity_dir.z * len + p.z;
            rr = EnvColl_Raycast(&p, &q, &obj->land_pos);
            r = rr;
            if (grIsFaceIdInvalid(rr) == 0) {
                break;
            }
            p = q;
        }
        obj->spawn_ray = r;
    }
    if (grIsFaceIdInvalid(obj->spawn_ray) == 0) {
        obj->pos = obj->land_pos;
        {
            f32 k = -1.0f;
            dx = obj->gravity_dir.x * k;
            dy = obj->gravity_dir.y * k;
            dz = obj->gravity_dir.z * k;
        }
        if (s) {
            dx = dx * s;
            dy = dy * s;
            dz = dz * s;
        } else if (obj->kind_group == 0) {
            dx = 0.2f * dx;
            dy = 0.2f * dy;
            dz = 0.2f * dz;
        } else {
            dx = dx * obj->attr.sphere_radius;
            dy = dy * obj->attr.sphere_radius;
            dz = dz * obj->attr.sphere_radius;
        }
        obj->pos.x = obj->pos.x + dx;
        obj->pos.y = obj->pos.y + dy;
        obj->pos.z = obj->pos.z + dz;
        Item_ResetItemMotionState(obj);
        if (grIsFaceIdInvalid(obj->spawn_ray) == 0) {
            grGetFaceNormal(obj->spawn_ray, &obj->up);
        } else {
            obj->up.x = 0.0f;
            obj->up.y = 1.0f;
            obj->up.z = 0.0f;
        }
        lbvector_CrossNormalize(&obj->up, &obj->forward, &t);
        lbvector_CrossNormalize(&t, &obj->up, &obj->forward);
        CityItem_InitForwardAndUp(obj, &obj->forward, &obj->up);
        CityItem_UpdatePosition(obj);
        itSetGrounded(obj);
        itStopColl(obj);
        return 1;
    }
    itSetAirborne(obj);
    return 0;
}

void Item_AlignToGround(ItWork* obj, f32 unused, f32 scale)
{
    Vec3 up;
    Vec3 v;
    Vec3 t;
    Vec3 q;
    Vec3 p;
    s32 r;
    s32 i;

    up = obj->forward;
    lbvector_NormalizeWithAxisFallback(&up, &up);
    if (grIsFaceIdInvalid(obj->spawn_ray) == 1) {
        itUpdateGravity(obj);
        p = obj->pos;
        for (i = 0; i < 10; i++) {
            s32 rr;
            f32 len = 100.0f;
            q.x = obj->gravity_dir.x * len + p.x;
            q.y = obj->gravity_dir.y * len + p.y;
            q.z = obj->gravity_dir.z * len + p.z;
            rr = EnvColl_Raycast(&p, &q, &obj->land_pos);
            r = rr;
            if (grIsFaceIdInvalid(rr) == 0) {
                break;
            }
            p = q;
        }
        obj->spawn_ray = r;
    }
    if (grIsFaceIdInvalid(obj->spawn_ray) == 1) {
        itUpdateGravity(obj);
        v = obj->gravity_dir;
        {
            f32 s = -1.0f;
            v.x = v.x * s;
            v.y = v.y * s;
            v.z = v.z * s;
        }
    } else if (grIsFaceIdInvalid(obj->spawn_ray) == 0) {
        grGetFaceNormal(obj->spawn_ray, &v);
    } else {
        v.x = 0.0f;
        v.y = 1.0f;
        v.z = 0.0f;
    }
    if (scale) {
        lbvector_Slerp(&obj->up, &v, scale, &v);
    }
    if (0.0f != v.x || 0.0f != v.y || 0.0f != v.z) {
        lbvector_CrossNormalize(&v, &up, &t);
        lbvector_CrossNormalize(&t, &v, &up);
        CityItem_InitForwardAndUp(obj, &up, &v);
    }
}

void itUpdateGravity(ItWork* p) {
    p->gravity = grGetGravity(&p->pos, &p->gravity_dir);
}

f32 itGetGravity(Vec3* a, Vec3* b) {
    return grGetGravity(a, b);
}

s32 Item_IsSpawnRayOnMoveFace(ItWork* p) {
    return grIsMoveFace(p->spawn_ray);
}

void itSetGrounded(ItWork* p) {
    p->is_airborne = 0;
}

void itSetAirborne(ItWork* p) {
    p->is_airborne = 1;
}

void itStopColl(ItWork* p) {
    if (p->var_keep_coll == 0) {
        p->coll_mode = 0;
        if (p->coll_data != NULL) {
            mpFreeSphereHandle(p->coll_data);
            p->coll_data = NULL;
        }
        p->bounce_num++;
    }
}

static inline s32 traceGround(ItWork* o, Vec3* out, f32 t)
{
    Vec3 cur;
    Vec3 next;
    s32 i;
    s32 r;
    cur = o->pos;
    for (i = 0; i < 10; i++) {
        next.x = o->gravity_dir.x * t + cur.x;
        next.y = o->gravity_dir.y * t + cur.y;
        next.z = o->gravity_dir.z * t + cur.z;
        r = EnvColl_Raycast(&cur, &next, out);
        if (!grIsFaceIdInvalid(r)) {
            break;
        }
        cur = next;
    }
    return r;
}
static inline void moveWithGround(ItWork* o)
{
    Vec3 d;
    Vec3 up;
    Vec3 forward;
    f32 dx, dy, dz;
    f32 s;
        s = mpGetFaceMoveDelta(&o->land_pos, o->spawn_ray, &d, &o->forward, &o->up, &forward, &up);
        if (s) {
            dx = d.x * s;
            dy = d.y * s;
            dz = d.z * s;
            o->pos.x += dx;
            o->pos.y += dy;
            o->pos.z += dz;
            o->land_pos.x += dx;
            o->land_pos.y += dy;
            o->land_pos.z += dz;
            CityItem_InitForwardAndUp(o, &forward, &up);
        }
}
void Item_GroundEnvColl(HSD_GObj* gobj, void (*cb)(HSD_GObj*))
{
    Vec3 start;
    Vec3 end;
    f32 dx, dy, dz;
    ItWork* o = gobj->user_data;

    if (o->coll_mode == 0) {
        if (o->is_airborne == -1) {
            return;
        }
        if (grIsFaceCollidable(o->spawn_ray) == 0) {
            o->coll_mode = 3;
            o->gravity = grGetGravity(&o->pos, &o->gravity_dir);
            o->spawn_ray = traceGround(o, &o->land_pos, 100.0f);
            itSetBounceStraight(o);
            if (cb != NULL) {
                o->is_airborne = 1;
                cb(gobj);
            }
        } else if (grIsMoveFace(o->spawn_ray) != 0) {
            moveWithGround(o);
        }
        return;
    }
    if (o->coll_mode == 1) {
        if (o->coll_data != NULL && o->coll_mode == 1) {
            updateSweptSegment(o);
            mpRunDefaultCollisionResponse(o->coll_data);
            mpGetSphereOwnerPos(o->coll_data, &o->pos);
        }
    } else if (o->coll_mode >= 2) {
        if (o->coll_data != NULL && o->coll_mode != 0) {
            updateSweptSegment(o);
            mpRunPassThroughCollisionResponse(o->coll_data);
            mpGetSphereOwnerPos(o->coll_data, &o->pos);
        }
    }
    if (o->coll_mode != 3) {
        if (o->kind_group != 0) {
            f32 m = o->attr.sphere_radius;
            dx = -o->gravity_dir.x * m;
            dy = -o->gravity_dir.y * m;
            dz = -o->gravity_dir.z * m;
        } else {
            dz = 0.0f;
            dy = 0.2f;
            dx = dz;
        }
        start.x = o->pos.x - dx;
        start.y = o->pos.y - dy;
        start.z = o->pos.z - dz;
        end.x = (0.2f) * o->gravity_dir.x + start.x;
        end.y = (0.2f) * o->gravity_dir.y + start.y;
        end.z = (0.2f) * o->gravity_dir.z + start.z;
        o->spawn_ray = EnvColl_Raycast(&start, &end, &o->land_pos);
        getGroundNormal(o, &o->land_normal);
    }
    if (grIsFaceIdInvalid(o->spawn_ray) == 1 && cb != NULL) {
        o->is_airborne = 1;
        cb(gobj);
    }
}

s32 Item_UpdateEnvColl(HSD_GObj* gobj)
{
    Vec3 v;
    s32 ret;
    s32 r;
    ItWork* o = gobj->user_data;

    if (o->coll_mode == 0 && o->is_airborne != -1 && grIsFaceCollidable(o->spawn_ray) == 0) {
        o->coll_mode = 3;
        o->gravity = grGetGravity(&o->pos, &o->gravity_dir);
        o->spawn_ray = traceGround(o, &o->land_pos, 100.0f);
        itSetBounceStraight(o);
        return 0;
    }
    if (o->coll_mode == 1) {
        if (o->coll_data != NULL && o->coll_mode == 1) {
            updateSweptSegment(o);
            mpRunDefaultCollisionResponse(o->coll_data);
            mpGetSphereOwnerPos(o->coll_data, &o->pos);
        }
        r = Item_GetEnvContact(o, NULL, &v);
        if (r != -1) {
            MpCollReport* in = o->coll_data->contacts.report;
            if (in->bykind[MpCollKind_Top].n == 0 && in->bykind[MpCollKind_Wall].n == 0 && in->bykind[MpCollKind_Under].n != 0) {
                o->spawn_ray = r;
                o->land_pos = v;
                getGroundNormal(o, &o->land_normal);
                o->is_airborne = 0;
                itStopColl(o);
                CityItem_PlayBounceSound(o);
            }
            ret = 1;
        } else {
            ret = 0;
        }
    } else if (o->coll_mode >= 2) {
        if (o->coll_data != NULL && o->coll_mode != 0) {
            updateSweptSegment(o);
            mpRunPassThroughCollisionResponse(o->coll_data);
            mpGetSphereOwnerPos(o->coll_data, &o->pos);
        }
        if (ItemColl_HandleLand(o) == 1) {
            o->is_airborne = 0;
            itStopColl(o);
            CityItem_PlayBounceSound(o);
            ret = 1;
        } else {
            ret = 0;
        }
    }
    return ret;
}

void Item_GenericEnvColl(HSD_GObj* gobj, void (*cb)(HSD_GObj*))
{
    Vec3 v;
    s32 r;
    ItWork* o = gobj->user_data;

    if (o->coll_mode == 0) {
        if (o->is_airborne != -1 && grIsFaceCollidable(o->spawn_ray) == 0) {
            o->coll_mode = 3;
            o->gravity = grGetGravity(&o->pos, &o->gravity_dir);
            o->spawn_ray = traceGround(o, &o->land_pos, 100.0f);
            itSetBounceStraight(o);
        }
    } else if (o->coll_mode == 1) {
        if (o->coll_data != NULL && o->coll_mode == 1) {
            updateSweptSegment(o);
            mpRunDefaultCollisionResponse(o->coll_data);
            mpGetSphereOwnerPos(o->coll_data, &o->pos);
        }
        r = Item_GetEnvContact(o, NULL, &v);
        if (r != -1) {
            MpCollReport* in = o->coll_data->contacts.report;
            if (in->bykind[MpCollKind_Top].n != 0 || in->bykind[MpCollKind_Wall].n != 0) {
                o->vel.x = o->vel.y = o->vel.z = 0.0f;
            } else if (in->bykind[MpCollKind_Under].n != 0) {
                o->spawn_ray = r;
                o->land_pos = v;
                getGroundNormal(o, &o->land_normal);
                if (ItemColl_BounceLand(o) == 0) {
                    Item_ClearMotionAccelAndVelocity(o);
                    if (cb != NULL) {
                        o->is_airborne = 0;
                        itStopColl(o);
                        CityItem_PlayBounceSound(o);
                        cb(gobj);
                    }
                }
            }
        }
    } else if (o->coll_mode >= 2) {
        if (o->coll_data != NULL && o->coll_mode != 0) {
            updateSweptSegment(o);
            mpRunPassThroughCollisionResponse(o->coll_data);
            mpGetSphereOwnerPos(o->coll_data, &o->pos);
        }
        if (ItemColl_HandleLand(o) == 1 && cb != NULL) {
            o->is_airborne = 0;
            itStopColl(o);
            CityItem_PlayBounceSound(o);
            cb(gobj);
        }
    }
}

void itSetBounceStraight(ItWork* p) {
    p->var_bounce_straight = 1;
}

s32 ItemColl_BounceLand(ItWork* p)
{
    Vec3 d;
    Vec3 tangent;
    Vec3 tmp;
    s32 ret = 0;
    f32 len;
    f32 k;

    len = PSVECMag((Vec3*)&p->vel);
    if (!lbEqZero(len)) {
        PSVECReflect((Vec3*)&p->vel, (Vec3*)&p->land_normal, (Vec3*)&d);
        k = len * grGetCollisionFaceReflectFactor(p->spawn_ray);
        d.x *= k;
        d.y *= k;
        d.z *= k;
        lbvector_ProjectOntoPlane((Vec3*)&p->land_normal, (Vec3*)&d, (Vec3*)&tangent);
        d.x -= tangent.x;
        d.y -= tangent.y;
        d.z -= tangent.z;
        k = itdata_GetBounceNormalScale(p);
        d.x *= k;
        d.y *= k;
        d.z *= k;
        len = PSVECMag((Vec3*)&d);
        if (len <= itdata_GetBounceMinSpeed(p)) {
            ret = 0;
            p->vel = tangent;
        } else {
            k = (len - itdata_GetBounceMinSpeed(p)) / len;
            d.x *= k;
            d.y *= k;
            d.z *= k;
            p->vel.x = d.x + tangent.x;
            p->vel.y = d.y + tangent.y;
            p->vel.z = d.z + tangent.z;
            p->gravity = grGetGravity(&p->pos, &p->gravity_dir);
            if (p->var_bounce_straight) {
                k = PSVECMag((Vec3*)&p->vel);
                p->vel.x = -(p->gravity_dir.x * k);
                p->vel.y = -(p->gravity_dir.y * k);
                p->vel.z = -(p->gravity_dir.z * k);
            } else {
                f32 s = -1.0f;
                tmp.x = p->gravity_dir.x * s;
                tmp.y = p->gravity_dir.y * s;
                tmp.z = p->gravity_dir.z * s;
                lbvector_NormalizeWithAxisFallback(&p->vel, &p->vel);
                lbvector_Slerp(&tmp, &p->vel, itdata_GetBounceDirShare(p), &p->vel);
                p->vel.x *= len;
                p->vel.y *= len;
                p->vel.z *= len;
            }
            p->accel.x = p->gravity_dir.x * itdata_GetGravity(p);
            p->accel.y = p->gravity_dir.y * itdata_GetGravity(p);
            p->accel.z = p->gravity_dir.z * itdata_GetGravity(p);
            CityItem_PlayBounceSound(p);
            ret = 1;
            p->bounce_num++;
        }
    }
    return ret;
}

s32 ItemColl_HandleLand(ItWork* it)
{
    s32 ret;
    f32 ox;
    f32 oy;
    f32 oz;
    Vec3 start;
    Vec3 end;

    ret = 0;
    if (it->kind_group != 0) {
        ox = -it->gravity_dir.x * it->attr.sphere_radius;
        oy = -it->gravity_dir.y * it->attr.sphere_radius;
        oz = -it->gravity_dir.z * it->attr.sphere_radius;
        start = it->pos;
        end.x = it->pos.x - ox;
        end.y = it->pos.y - oy;
        end.z = it->pos.z - oz;
    } else {
        ox = oz = 0.0f;
        oy = 0.2f;
        start.x = it->pos.x - it->gravity_dir.x * it->attr.sphere_radius;
        start.y = it->pos.y - it->gravity_dir.y * it->attr.sphere_radius;
        start.z = it->pos.z - it->gravity_dir.z * it->attr.sphere_radius;
        end = it->pos;
        end.x -= ox;
        end.y -= oy;
        end.z -= oz;
    }
    if (it->coll_mode == 2) {
        it->spawn_ray = EnvColl_Raycast(&start, &end, &it->land_pos);
        if (grIsFaceIdInvalid(it->spawn_ray) == 0) {
            if (grIsFaceIdInvalid(it->spawn_ray) == 0) {
                grGetFaceNormal(it->spawn_ray, &it->land_normal);
            } else {
                it->land_normal.x = 0.0f;
                it->land_normal.y = 1.0f;
                it->land_normal.z = 0.0f;
            }
            it->pos.x = it->land_pos.x + ox;
            it->pos.y = it->land_pos.y + oy;
            it->pos.z = it->land_pos.z + oz;
            if (ItemColl_BounceLand(it) == 0) {
                Item_ClearMotionAccelAndVelocity(it);
                ret = 1;
                it->is_airborne = 0;
            }
        }
    } else if (it->coll_mode == 3) {
        if (grIsFaceIdInvalid(it->spawn_ray) == 1) {
            it->gravity = grGetGravity(&it->pos, &it->gravity_dir);
            it->spawn_ray = traceGround(it, &it->land_pos, 100.0f);
            if (DbLevel >= 3 && grIsFaceIdInvalid(it->spawn_ray) == 1) {
                OSReport("*** Error : Why? Item under ground not found!(%d,%d:%d,%d)\n", it->kind, it->spawn_tag, it->spawn_point, it->spawn_point_kind);
                __assert("itmap.c", 0x40B, "0");
            }
        }
        it->gravity = grGetGravity(&it->pos, &it->gravity_dir);
        { Vec3 d; d.x = end.x - it->land_pos.x; d.y = end.y - it->land_pos.y; d.z = end.z - it->land_pos.z;
        if (d.x * it->gravity_dir.x + d.y * it->gravity_dir.y + d.z * it->gravity_dir.z >= 0.0f) {
            if (grIsFaceCollidable(it->spawn_ray) == 0) {
                it->coll_mode = 3;
                it->gravity = grGetGravity(&it->pos, &it->gravity_dir);
                it->spawn_ray = traceGround(it, &it->land_pos, 100.0f);
                it->var_bounce_straight = 1;
            } else {
                if (grIsFaceIdInvalid(it->spawn_ray) == 0) {
                    grGetFaceNormal(it->spawn_ray, &it->land_normal);
                } else {
                    it->land_normal.x = 0.0f;
                    it->land_normal.y = 1.0f;
                    it->land_normal.z = 0.0f;
                }
                it->pos.x = it->land_pos.x + ox;
                it->pos.y = it->land_pos.y + oy;
                it->pos.z = it->land_pos.z + oz;
                if (ItemColl_BounceLand(it) == 0) {
                    Item_ClearMotionAccelAndVelocity(it);
                    ret = 1;
                    it->is_airborne = 0;
                }
            }
        }
    }
    }
    return ret;
}

BOOL Item_IsOutOfBounds(ItWork* p) {
    return grGetDistToBounds(&p->pos) < 0.0f;
}
