#include "types.h"
#include "dolphin/mtxtypes.h"
#include "dolphin/mtx.h"
#include "game/lbvector.h"
#include "game/mpcoll.h"
#include "game/mplib.h"
#include "game/grglobal.h"
#include "game/grcoll.h"
#include "game/lbkdtree.h"
#include "game/lbkdcoll.h"
#include "game/vecinline.h"

/* mpCalcContactOffset (addContact), mpUpdateBestSweptContact and mpUpdateBestSweptPointContact (mpTestSphereVsFaceEdges)
 * are expanded, so the three stand before their callers. The sixth parameter of mpRecordEarliestContact, the second Vec3*,
 * is unused. */

void mpCalcContactOffset(Vec3* a, Vec3* d, f32 s, Vec3* c, Vec3* out) {
    Vec3 t;

    vecScale(&t, d, s);
    vecAdd(&t, a, &t);
    vecSub(out, c, &t);
}

void mpUpdateBestSweptContact(Vec3* a, Vec3* b, Vec3* c, Vec3* d,
                 f32* best, Vec3* out, Vec3* res, f32 t, f32 s)
{
    Vec3 p;

    if (t < *best) {
        *best = t;
        vecScaleAdd(out, d, s, c);
        vecScaleAdd(&p, b, t, a);
        vecSub(&p, out, &p);
        vecAdd(res, a, &p);
    }
}

void mpUpdateBestSweptPointContact(Vec3* a, Vec3* d, Vec3* p, f32* best, Vec3* hit, Vec3* out, f32 dummy, f32 t) {
    if (t < *best) {
        *best = t;
        *hit = *p;
        out->x = hit->x - d->x * t;
        out->y = hit->y - d->y * t;
        out->z = hit->z - d->z * t;
    }
}

s32 mpBuildSweptSphereFaceRay(Vec3* a, Vec3* b, Vec3* c, Vec3* d, Vec3* p, Vec3* r, Vec3* n, f32* len, f32 t, f32 s, f32 l)
{
    Vec3 v;
    v.x = d->x * t;
    v.y = d->y * t;
    v.z = d->z * t;
    p->x = a->x - v.x;
    p->y = a->y - v.y;
    p->z = a->z - v.z;
    if (t == s) {
        *r = *b;
        *n = *c;
        *len = l;
    } else {
        r->x = (a->x + b->x - d->x * s) - p->x;
        r->y = (a->y + b->y - d->y * s) - p->y;
        r->z = (a->z + b->z - d->z * s) - p->z;
        *len = PSVECMag(r);
        if (*len < 1e-05f) {
            return 0;
        }
        lbvector_NormalizeWithAxisFallback(r, n);
    }
    return 1;
}

static inline u32 getFlags(GrCollFace* t, s32 i) {
    return t[i].flags;
}

f32 mpGetFacePushOutLimit(GrColl* p, s32 i, f32 x) {
    if ((getFlags(p->face, i) & 0x10000) == 0x10000) {
        return -0.01f;
    }
    return -x;
}

static inline s32 aabbOverlap(MpCollAabb* e, MpCollAabb* box)
{
    f32 d;
    d = e->center.x - box->center.x;
    if (d < 0.0f) {
        d = -d;
    }
    if (d <= 0.01f + (e->extents.x + box->extents.x)) {
        d = e->center.y - box->center.y;
        if (d < 0.0f) {
            d = -d;
        }
        if (d <= 0.01f + (e->extents.y + box->extents.y)) {
            d = e->center.z - box->center.z;
            if (d < 0.0f) {
                d = -d;
            }
            if (d <= 0.01f + (e->extents.z + box->extents.z)) {
                return 1;
            }
        }
    }
    return 0;
}
static inline f32 inRange(f32 x, f32 lo, f32 hi)
{
    if (lo <= x && x <= hi) {
        return 1.0f;
    }
    return 0.0f;
}
static inline s32 faceB1(GrCollFace* f) { return f->collidable; }
static inline s32 __ir1(s32 v) { return v; }
static inline s32 faceIllegal(GrCollFace* f) { return f->illegal; }
s32 mpTestSphereVsFace(Vec3* pos, Vec3* vel, Vec3* dirIn, MpCollAabb* box, GrColl* gc, s32 id, s32 flags, f32* out, f32 rad, f32 rad2, f32 lenIn, Vec3* outPos, Vec3* outBase, s32* kind, f32* t)
{
    GrCollFace* f;
    BOOL ok;
    s32 ok2;
    s32 res;
    u8 hit;
    f32 t2;
    f32 len;
    f32 dot;
    f32 lim;
    Vec3* nrm;
    Vec3* tp;
    u8 flag;
    Vec3 tmp;
    Vec3 hp;
    Vec3 d;
    Vec3 dir;
    Vec3 tri[3];

    f = &gc->face[id];
    ok = aabbOverlap(&f->aabb, box) && (flags & gc->face[id].kind) && faceB1(f) && !faceIllegal(f) &&
         (((gc->face[id].kind >> 4) & 0xFF) != 0x1E || !(((flags >> 4) & 0xFF) == 0x1E));
    if (ok == 0) {
        return 0;
    }
    grcoll_GetFaceVertices(gc, id, &tri[0], &tri[1], &tri[2]);
    tp = tri;
    nrm = &grCollGetFace(gc, id)->normal;
    tmp.x = nrm->x * rad;
    tmp.y = nrm->y * rad;
    tmp.z = nrm->z * rad;
    outBase->x = pos->x - tmp.x;
    outBase->y = pos->y - tmp.y;
    outBase->z = pos->z - tmp.z;
    if (rad == rad2) {
        len = lenIn;
        d = *vel;
        dir = *dirIn;
        goto ok;
    } else {
        d.x = (pos->x + vel->x) - nrm->x * rad2 - outBase->x;
        d.y = (pos->y + vel->y) - nrm->y * rad2 - outBase->y;
        d.z = (pos->z + vel->z) - nrm->z * rad2 - outBase->z;
        len = PSVECMag(&d);
        if (len < 1e-05f) {
            ok2 = 0;
        } else {
            lbvector_NormalizeWithAxisFallback(&d, &dir);
        ok:
            ok2 = 1;
        }
    }
    if (ok2 == 0) {
        return 0;
    }
    dot = nrm->x * dir.x + nrm->y * dir.y + nrm->z * dir.z;
    if (dot > 0.0f) {
        return 0;
    }
    if (dot < 0.0f) {
        dot = -dot;
    }
    if (dot < 1e-05f) {
        return 0;
    }
    *t = 0.0f;
    hit = 0;
    flag = 0;
    *t = mpPlaneDistanceMinusRadius(pos, tp, nrm, rad);
    if (*t > 0.0f) {
        mpSolveRayPlane(outBase, &dir, tp, nrm, &t2);
        if (t2 < 0.0f) {
            t2 = 0.0f;
            *t = 0.0f;
        }
        hp.x = dir.x * t2 + outBase->x;
        hp.y = dir.y * t2 + outBase->y;
        hp.z = dir.z * t2 + outBase->z;
        *outPos = hp;
    } else {
        flag = 1;
        if ((gc->face[id].flags & 0x10000) == 0x10000) {
            lim = -0.01f;
        } else {
            lim = -rad;
        }
        if (*t > lim) {
            f32 k = -*t;
            hp.x = nrm->x * k + outBase->x;
            hp.y = nrm->y * k + outBase->y;
            hp.z = nrm->z * k + outBase->z;
            t2 = 0.0f;
            *outPos = hp;
        } else if (*t > -rad) {
            hit = 1;
        } else {
            return 0;
        }
    }
    if (hit == 0) {
        res = __ir1(mpGetTriangleOutsideEdgeMask(tri, nrm, &hp));
        if (res == 0) {
            f32 v;
            v = inRange(t2, (-0.0f), len);
            if (!v) {
                return 0;
            }
            *out = t2 / len;
            *kind = 0;
            return 1;
        }
    }
    if (flag != 0) {
        res = 7;
    }
    *t = 0.0f;
    if (mpTestSphereVsFaceEdges(pos, vel, gc, id, out, outPos, outBase, res, rad, rad2, lenIn) == 0) {
        return 0;
    }
    *kind = 1;
    return 1;
}

s32 mpTestSphereVsFaceEdges(Vec3* pos, Vec3* dir, struct GrColl* coll, s32 id, f32* best, Vec3* hit, Vec3* res, s32 mask, f32 f0, f32 f1, f32 rad) {
    Vec3 p0;
    Vec3 p1;
    Vec3 d;
    Vec3 tmp;
    f32 t;
    f32 u;
    f32 s;
    f32 t2;
    f32 m;
    f32 k;
    f32 v;
    s32 i;

    *best = 3.4028235e+38f;
    for (i = 0; i < 3; i++) {
        if ((1 << i) & mask) {
            grcoll_GetFaceEdge(coll, id, i, &p0, &p1);
            vecSub(&d, &p1, &p0);
            if (f0 > f1) {
                m = f0;
            } else {
                m = f1;
            }
            k = (rad + m) / PSVECMag(&d);
            mpProjectPointOnLine(&p0, &p1, pos, &s, &tmp);
            v = s + k;
            if (v < 1.0f) {
                vecScaleAdd(&p1, &d, v, &p0);
            }
            v = s - k;
            if (v > 0.0f) {
                vecAddScaled(&p0, &d, v);
            }
            vecSub(&d, &p1, &p0);
            if (mpSolveSweptSphereVsEdge(&p0, &d, pos, dir, &t, &u, rad, f0, f1) != 0 &&
                0.0f <= u && u <= 1.0f) {
                mpUpdateBestSweptContact(pos, dir, &p0, &d, best, hit, res, t, u);
            } else if (mpSolveSweptSphereVsPoint(&p0, pos, dir, &t2, rad, f0, f1) != 0) {
                mpUpdateBestSweptPointContact(pos, dir, &p0, best, hit, res, 0.0f, t2);
            } else if (mpSolveSweptSphereVsPoint(&p1, pos, dir, &t2, rad, f0, f1) != 0) {
                mpUpdateBestSweptPointContact(pos, dir, &p1, best, hit, res, 0.0f, t2);
            }
        }
    }
    return 3.4028235e+38f != *best;
}

/* the predicted position self->pos + self->vel * t and its offset to tgt, reported as a face contact */
static inline void addContact(MpColl* self, struct GrColl* gc, s32 idx, s32 id, Vec3* tgt, s32 a6, s32 a7, f32 t, f32 u)
{
    Vec3 diff;

    mpCalcContactOffset(&self->pos, &self->vel, t, tgt, &diff);
    mpcollreport_InsertSortedFaceContact(self->contacts.report, idx, gc, id, tgt, &diff, a6, a7, t, u);
}
static void mpRecordEarliestContact(MpColl *self, struct GrColl *gc, s32 idx, s32 id, Vec3 *tgt, Vec3 *a5, f32 x, f32 t, s32 a6, s32 a7, f32 u)
{
  MpCollFaceHit *k = mpCollGetReportHits(self, idx);
  f32 v;
  if (k != NULL)
  {
    v = x * (t - k->time);
  }
  if ((k == NULL) || (v <= -0.01f))
  {
    mpcollreport_ClearFace(self->contacts.report, idx);
    addContact(self, gc, idx, id, tgt, a6, a7, t, u);
    return;
  }
  if (v < 0.0f)
  {
    v = -v;
  }
  if (v < 0.01f)
  {
    addContact(self, gc, idx, id, tgt, a6, a7, t, u);
  }
}

static inline s32 isOn(MpColl* o, s32 flags) {
    s32 r = 0;
    if ((flags & 1) && o->var_face_enabled) {
        r = 1;
    }
    return r;
}
static inline s32 ovl(GrCollJoint* z, MpColl* o) {
    f32 d;
    d = z->aabb.center.x - o->aabb.center.x;
    if (d < 0.0f) {
        d = -d;
    }
    if (d <= 0.01f + (z->aabb.extents.x + o->aabb.extents.x)) {
        d = z->aabb.center.y - o->aabb.center.y;
        if (d < 0.0f) {
            d = -d;
        }
        if (d <= 0.01f + (z->aabb.extents.y + o->aabb.extents.y)) {
            d = z->aabb.center.z - o->aabb.center.z;
            if (d < 0.0f) {
                d = -d;
            }
            if (d <= 0.01f + (z->aabb.extents.z + o->aabb.extents.z)) {
                return 1;
            }
        }
    }
    return 0;
}
static inline s32 same(MpColl* o, s32 idx, s32 s11, s32 id) {
    MpCollFaceHit* e = mpCollGetReportHits(o, idx - 1);
    if (s11 == 0 && e != NULL && e->id == id) {
        return 1;
    }
    return 0;
}
static inline LbKdColl* kdQuery(LbKdColl* v) { return v; }
static inline LbKdtree* grTree(GrGlobal* g) { return g->tree; }
static inline s32 faceIdx(GrColl* t, GrCollJoint* z, s32 j) { return &z->face[j] - t->face; }
static inline s32 kdOk(s32* dst, s32 v) { *dst = v; return v != -1; }

/* One-expression inlines; kdOk keeps the search result in kdNext3's own temporary. Both only affect the register use. */
void mpTestSweptSphereVsColl(MpColl* o, GrColl* t, s32 idx, s32 a5, s32 flags, s32 depth, s32 s11) {
    Vec3 c3c;
    Vec3 b30;
    Vec3 a24;
    f32 f20;
    s32 s1C;
    f32 f18;
    MpCollSphere* cam;
    LbKdColl* query;
    LbKdtree* tree;
    f32 len;
    f32 f;
    f32 zr;
    s32 id;
    s32 i;
    s32 j;
    GrCollJoint* z;

    cam = mpCollGetSphere(o);
    query = kdQuery(mpcollKdColl);
    tree = grTree(grGlobalP);
    if (!isOn(o, flags)) {
        return;
    }
    len = PSVECMag(&o->vel);
    if (len < 1e-05f) {
        MpCollSphere* c = mpCollGetSphere(o);
        f = (f32)!(c->radius_start == c->radius_end);
        zr = 0.0f;
        if (f == zr) {
            return;
        }
    }
    mpTryNormalize(&o->vel, &c3c);
    for (i = 0; i < t->move_joint_num; i++) {
        z = t->moveJoint[i];
        if (ovl(z, o)) {
            for (j = 0; j < z->faceNum; j++) {
                id = faceIdx(t, z, j);
                if (idx == 0 || !same(o, idx, s11, id)) {
                    if (mpTestSphereVsFace(&o->pos, &o->vel, &c3c, &o->aabb, t, id, a5, &f20, cam->radius_start, cam->radius_end, len,
                                    &b30, &a24, &s1C, &f18)) {
                        mpRecordEarliestContact(o, t, idx, id, &b30, &a24, len, f20, s1C, depth, f18);
                    }
                }
            }
        }
    }
    lbKdCollReset(query, tree);
    while (kdOk(&id, lbKdCollGetNextObjId(query, tree, 0))) {
        if (idx == 0 || !same(o, idx, s11, id)) {
            if (mpTestSphereVsFace(&o->pos, &o->vel, &c3c, &o->aabb, t, id, a5, &f20, cam->radius_start, cam->radius_end, len,
                            &b30, &a24, &s1C, &f18)) {
                mpRecordEarliestContact(o, t, idx, id, &b30, &a24, len, f20, s1C, depth, f18);
            }
        }
    }
}
