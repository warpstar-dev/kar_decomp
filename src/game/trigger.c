#include "types.h"
#include "dolphin/mtx.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/jobj.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "game/hitcoll.h"
#include "game/lbvector.h"
#include "game/vecinline.h"

void Trigger_Init(HitTrigger* t, HitTriggerDesc* desc, struct HSD_JObj* jobj, f32 a, f32 b) {
    HitInit init;

    t->shape = desc->shape;
    Trigger_ClearParameterStruct(&init);
    init.scale = desc->radius;
    init.offset = desc->offset;
    collision_ActivateMotionDesc(&t->hit, NULL, NULL);
    collision_ClearContactSlots(&t->hit);
    collision_InitMotionDesc(&t->hit, &init, jobj);
    Trigger_InitRadiusFromDesc(t, desc);
    Trigger_UpdateMotion(t, a, b);
}

void Trigger_ActivateAndUpdate(HitTrigger* t, f32 a, f32 b) {
    Hit_SetActive(&t->hit);
    Trigger_UpdateMotion(t, a, b);
}

void Trigger_UpdateMotion(HitTrigger* t, f32 owner_scale, f32 weight) {
    collision_UpdateMotionDescFromModel(&t->hit, 1.0f);
    t->owner_scale = owner_scale;
    t->weight = weight;
}

void Trigger_SetRadiusAndResponseScale(HitTrigger* t, f32 radius, f32 response_scale) {
    t->response_scale = response_scale;
    t->hit.init.scale = radius;
}

void Trigger_InitRadiusFromDesc(HitTrigger* t, HitTriggerDesc* desc) {
    f32 radius = desc->radius;

    t->response_scale = 1.0f;
    t->hit.init.scale = radius;
}

/*
 * Push-apart response of two trigger spheres (kar_wj kar_collision_object_* at 0x8018AFE4..): `A` belongs to the
 * owner `objA`, `B` to `objB`.  Fills each side's push vector and its length; returns 1 when collision_HasContactSlotObject(objB, &A->hit) is 0.
 */

s32 Trigger_CalcPairPushback(void* objA, HitTrigger* A, Vec3* outA, f32* lenA, void* objB, HitTrigger* B, Vec3* outB, f32* lenB) {
    HitCapsule* pa;
    HitCapsule* pb;
    Vec3 d;
    Vec3 c;
    Vec3 e;
    Vec3 v;
    Vec3 va;
    Vec3 vb;
    Vec3 d2;
    Vec3 v2;
    Vec3 w;
    f32 len;
    f32 m;
    f32 ra;
    f32 rb;
    f32 q;
    f32 s;
    f32 k;
    f64 ab;

    pa = &A->hit;
    pb = &B->hit;
    if (collision_HasContactSlotObject(objB, pa) == 0) {
        vecSubTo(&pb->pos, &pa->pos, &d);
        len = PSVECMag(&d);
        vecSubTo(&pa->pos, &pa->prev_pos, &va);
        vecSubTo(&pb->pos, &pb->prev_pos, &vb);
        if (len < 0.1f) {
            vecSubTo(&va, &vb, &d);
            len = PSVECMag(&d);
            if (len < 1e-05f) {
                len = 1.0f;
                d.x = 0.0f;
                d.y = len;
                d.z = 0.0f;
            }
        }
        vecScaleBy(&d, 1.0f / len);
        lbvector_ProjectOntoPlane(&d, &va, &c);
        vecSubTo(&va, &c, &c);
        lbvector_ProjectOntoPlane(&d, &vb, &e);
        vecSubTo(&vb, &e, &e);
        ra = A->weight;
        rb = B->weight;
        collision_ContactSlotsTouchObject(pb, 1, objA);
        m = A->response_scale > B->response_scale ? A->response_scale : B->response_scale;
        vecScale(&v, &c, ra - rb * m);
        vecScale(&w, &e, (1.0f + m) * rb);
        vecAdd(&v, &v, &w);
        vecScaleBy(&v, 1.0f / (ra + rb));
        vecSub(&v, &v, &c);
        *outA = v;
        *lenA = PSVECMag(&v);
        collision_ContactSlotsTouchObject(pa, 1, objB);
        vecScale(&v, &e, rb - ra * m);
        vecScale(&w, &c, (1.0f + m) * ra);
        vecAdd(&v, &v, &w);
        vecScaleBy(&v, 1.0f / (rb + ra));
        vecSub(&v, &v, &e);
        *outB = v;
        *lenB = PSVECMag(&v);
        return 1;
    }
    vecSubTo(&pa->pos, &pb->pos, &d2);
    len = PSVECMag(&d2);
    ab = __fabs(len);
    q = (pa->radius + pb->radius) - len;
    if (ab < 0.00001f) {
        len = 1.0f;
        d2.x = 0.0f;
        d2.y = len;
        d2.z = 0.0f;
    }
    if (q > 0.0f) {
        m = A->response_scale > B->response_scale ? A->response_scale : B->response_scale;
        s = 0.2f * q;
        s = s * m;
        if (s > 1.0125f) s = 1.0125f;
        k = s / len;
        vecScale(&v2, &d2, k);
    } else {
        v2.z = 0.0f;
        v2.y = 0.0f;
        v2.x = 0.0f;
    }
    *outA = v2;
    *lenA = 0.0f;
    outB->x = -v2.x;
    outB->y = -v2.y;
    outB->z = -v2.z;
    *lenB = 0.0f;
    return 0;
}

void Trigger_ClearPairContact(void* a, HitTrigger* b, void* c, HitTrigger* d) {
    collision_ContactSlotsRemoveObject(&d->hit, a);
    collision_ContactSlotsRemoveObject(&b->hit, c);
}

s32 Trigger_CheckColl(HitTrigger* a, HitTrigger* b) {
    if (b->shape == 1) {
        return Trigger_CheckBoxColl(a, b);
    }
    return collision_ResolveTwoObjectSegments(&a->hit, &b->hit, a->owner_scale, b->owner_scale);
}

static inline f32 getRadius(HitTrigger* t)
{
    f32 r;
    if (t->hit.init.ignore_scale) {
        r = t->hit.init.scale;
    } else {
        r = t->hit.init.scale * t->owner_scale;
    }
    return r;
}

void Trigger_BuildBoxFaces(HitTrigger* t, HitBoxFace* out)
{
    HSD_JObj* jobj = t->hit.jobj;
    f32 (*m)[4];
    Vec3 v[8];
    Vec3 c;
    Vec3 b;
    Vec3 a;
    f32 s;
    f32 bx, by, bz, cx, cy, cz, p1x, p1y, p1z, posx, posy, q1x, q1y, q1z, q0z, q5x, q5y, q5z, ax, ay, az, q0x, q0y, q4x, q4y, q4z, p2x, p2y, p2z, posz;

    m = HSD_JObjGetMtxPtr(jobj);
    a.x = m[0][0]; a.y = m[1][0]; a.z = m[2][0];
    lbvector_NormalizeWithAxisFallback(&a, &a);
    b.x = m[0][1]; b.y = m[1][1]; b.z = m[2][1];
    lbvector_NormalizeWithAxisFallback(&b, &b);
    c.x = m[0][2]; c.y = m[1][2]; c.z = m[2][2];
    lbvector_NormalizeWithAxisFallback(&c, &c);
    s = getRadius(t);
    cx = c.x * s; cy = c.y * s; cz = c.z * s;
    bx = b.x * s; by = b.y * s; bz = b.z * s;
    ax = a.x * s; ay = a.y * s; az = a.z * s;
    posx = t->hit.pos.x; posy = t->hit.pos.y; posz = t->hit.pos.z;
    p1x = posx + cx; p1y = posy + cy; p1z = posz + cz;
    p2x = posx - cx; p2y = posy - cy; p2z = posz - cz;
    v[0].x = q0x = p1x + bx; v[0].y = q0y = p1y + by; v[0].z = q0z = p1z + bz;
    v[1].x = q1x = p1x - bx; v[1].y = q1y = p1y - by; v[1].z = q1z = p1z - bz;
    v[2].x = q1x; v[2].y = q1y; v[2].z = q1z;
    v[3].x = q0x; v[3].y = q0y; v[3].z = q0z;
    v[0].x += ax; v[0].y += ay; v[0].z += az;
    v[1].x += ax; v[1].y += ay; v[1].z += az;
    v[2].x -= ax; v[2].y -= ay; v[2].z -= az;
    v[3].x -= ax; v[3].y -= ay; v[3].z -= az;
    v[4].x = q4x = p2x + bx; v[4].y = q4y = p2y + by; v[4].z = q4z = p2z + bz;
    v[5].x = q5x = p2x - bx; v[5].y = q5y = p2y - by; v[5].z = q5z = p2z - bz;
    v[6].x = q5x; v[6].y = q5y; v[6].z = q5z;
    v[7].x = q4x; v[7].y = q4y; v[7].z = q4z;
    v[4].x += ax; v[4].y += ay; v[4].z += az;
    v[5].x += ax; v[5].y += ay; v[5].z += az;
    v[6].x -= ax; v[6].y -= ay; v[6].z -= az;
    v[7].x -= ax; v[7].y -= ay; v[7].z -= az;

    out[0].p[0] = v[0]; out[0].p[1] = v[1]; out[0].p[2] = v[2]; out[0].p[3] = v[3];
    out[0].n = c;
    out[1].p[0] = v[7]; out[1].p[1] = v[6]; out[1].p[2] = v[5]; out[1].p[3] = v[4];
    out[1].n.x = -c.x; out[1].n.y = -c.y; out[1].n.z = -c.z;
    out[2].p[0] = v[4]; out[2].p[1] = v[5]; out[2].p[2] = v[1]; out[2].p[3] = v[0];
    out[2].n = a;
    out[3].p[0] = v[3]; out[3].p[1] = v[2]; out[3].p[2] = v[6]; out[3].p[3] = v[7];
    out[3].n.x = -a.x; out[3].n.y = -a.y; out[3].n.z = -a.z;
    out[4].p[0] = v[4]; out[4].p[1] = v[0]; out[4].p[2] = v[3]; out[4].p[3] = v[7];
    out[4].n = b;
    out[5].p[0] = v[1]; out[5].p[1] = v[5]; out[5].p[2] = v[6]; out[5].p[3] = v[2];
    out[5].n.x = -b.x; out[5].n.y = -b.y; out[5].n.z = -b.z;
}

static inline s32 inRange(HitTrigger* a, HitTrigger* b, f32 ra, f32 rb) {
    f32 r = 1.43f * rb + ra;
    if (a->hit.prev_pos.x > a->hit.pos.x) {
        if (a->hit.prev_pos.x + r < b->hit.pos.x || a->hit.pos.x - r > b->hit.pos.x) {
            return 0;
        }
    } else {
        if (a->hit.prev_pos.x - r > b->hit.pos.x || a->hit.pos.x + r < b->hit.pos.x) {
            return 0;
        }
    }
    if (a->hit.prev_pos.y > a->hit.pos.y) {
        if (a->hit.prev_pos.y + r < b->hit.pos.y || a->hit.pos.y - r > b->hit.pos.y) {
            return 0;
        }
    } else {
        if (a->hit.prev_pos.y - r > b->hit.pos.y || a->hit.pos.y + r < b->hit.pos.y) {
            return 0;
        }
    }
    if (a->hit.prev_pos.z > a->hit.pos.z) {
        if (a->hit.prev_pos.z + r < b->hit.pos.z || a->hit.pos.z - r > b->hit.pos.z) {
            return 0;
        }
    } else {
        if (a->hit.prev_pos.z - r > b->hit.pos.z || a->hit.pos.z + r < b->hit.pos.z) {
            return 0;
        }
    }
    return 1;
}

s32 Trigger_CheckBoxColl(HitTrigger* a, HitTrigger* b) {
    HitBoxFace planes[6];
    Vec3 q;
    Vec3 out;
    Vec3 d;
    Vec3 q2;
    f32 t;
    f32 ra;
    f32 r;
    f32 len;
    f32 inv;
    f32 dot;
    f32 x, y, z;
    s32 j;
    HitBoxFace* pl;
    HitBoxFace* pl2;
    s32 i;

    ra = getRadius(a);
    if (inRange(a, b, ra, getRadius(b))) {
        Trigger_BuildBoxFaces(b, planes);
        pl2 = planes;
        pl = pl2;
        for (i = 0; i < 6; i++) {
            x = pl->n.x * ra;
            y = pl->n.y * ra;
            z = pl->n.z * ra;
            q.x = a->hit.pos.x - x;
            q.y = a->hit.pos.y - y;
            q.z = a->hit.pos.z - z;
            if (lbvector_ProjectOntoPlaneAtPoint(pl->p, &pl->n, &q, &out) > 0.0f) {
                return 0;
            }
            pl++;
        }
        d.x = a->hit.pos.x - a->hit.prev_pos.x;
        d.y = a->hit.pos.y - a->hit.prev_pos.y;
        d.z = a->hit.pos.z - a->hit.prev_pos.z;
        len = PSVECMag(&d);
        if (len > 1e-05f) {
            inv = 1.0f / len;
            d.x *= inv;
            d.y *= inv;
            d.z *= inv;
            for (j = 0; j < 6; j++) {
                dot = pl2->n.x * d.x + pl2->n.y * d.y + pl2->n.z * d.z;
                if (dot <= 1e-05f) {
                    x = pl2->n.x * ra;
                    y = pl2->n.y * ra;
                    z = pl2->n.z * ra;
                    q2.x = a->hit.prev_pos.x - x;
                    q2.y = a->hit.prev_pos.y - y;
                    q2.z = a->hit.prev_pos.z - z;
                    if (-dot > 1e-05f) {
                        lbvector_IntersectLinePlane(pl2->p, &pl2->n, &q2, &d, &t);
                    }
                }
                pl2++;
            }
        }
        return 0;
    }
    return 0;
}

void Trigger_GetCollPos(HitTrigger* p, Vec3* out) {
    *out = p->hit.coll_pos;
}
