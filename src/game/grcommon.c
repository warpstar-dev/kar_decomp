#include "types.h"
#include "dolphin/mtxtypes.h"
#include "dolphin/mtx.h"
#include "msl/runtime.h"
#include "msl/trig_inline.h"
#include "msl/string.h"
#include "sysdolphin/baselib/mtx.h"
#include "sysdolphin/baselib/debug.h"
#include "sysdolphin/baselib/random.h"
#include "game/lbvector.h"
#include "game/grnullpos.h"
#include "game/plclearchecker.h"
#include "game/grparts.h"
#include "game/lbkdcoll.h"
#include "game/grglobal.h"
#include "game/gmglobal.h"
#include "game/stage.h"
#include "game/grcoll.h"
#include "game/dbmap.h"
#include "game/grcommon.h"
#include "game/mpcoll.h"
#include "game/grzgene.h"
#include "game/grboxgenerator.h"
#include "game/greventgenerator.h"
#include "game/vecinline.h"
#include "game/lbkdtree.h"

void grCalcAxesFromRotation(Quaternion* rot, Vec3* b, Vec3* a)
{
    f32 m[3][4];
    HSD_MkRotationMtx(m, rot);
    a->x = m[0][1];
    a->y = m[1][1];
    a->z = m[2][1];
    b->x = m[0][2];
    b->y = m[1][2];
    b->z = m[2][2];
    lbvector_NormalizeWithAxisFallback(a, a);
    lbvector_NormalizeWithAxisFallback(b, b);
}

BOOL grIsMultiView(void)
{
    return gmGetPlyViewNum() >= 2 ? TRUE : FALSE;
}

static inline BOOL isZero(Vec3* v)
{
    BOOL r;
    if (v->x >= 1e-05f || v->x <= (-1e-05f) ||
        v->y >= 1e-05f || v->y <= (-1e-05f) ||
        v->z >= 1e-05f || v->z <= (-1e-05f))
    {
        r = FALSE;
    } else {
        r = TRUE;
    }
    return r;
}

f32 grGetFaceMoveDelta(GrColl* gcp, Vec3* pos, s32 id, Vec3* out_delta, Vec3* in_axis0, Vec3* in_axis1, Vec3* out_axis0, Vec3* out_axis1)
{
    GrCollFace* face = &gcp->face[id];
    GrCollJoint* joint = face->joint;
    f32 mag;

    if ((face->flags & 0x20) != 0x20) {
        mag = 0.0f;
        vecSet(out_delta, 0.0f, 0.0f, 0.0f);
        *out_axis0 = *in_axis0;
        *out_axis1 = *in_axis1;
    } else {
        Vec3 transformed;

        mpApplyTwoTransforms(joint->invMtx, joint->mtx, pos, &transformed);
        mpTransformAxisPair(joint->invMtx, joint->mtx, in_axis0, in_axis1, out_axis0, out_axis1);
        out_delta->x = transformed.x - pos->x;
        out_delta->y = transformed.y - pos->y;
        out_delta->z = transformed.z - pos->z;
        if (!isZero(out_delta)) {
            mag = lbvector_NormalizeWithAxisFallback(out_delta, out_delta);
        } else {
            mag = 0.0f;
            vecSet(out_delta, 0.0f, 0.0f, 0.0f);
        }
    }
    return mag;
}

/* PSVECMag: declared above */

/* lbvector_NormalizeWithAxisFallback: declared above */
/* mpApplyTwoTransforms: declared above */
/* mpTransformAxisPair: declared above */
#define GRPARTS_ZERO 0.0f

#define GRPARTS_EPSILON 1e-05f

#define GRPARTS_NEG_EPSILON (-1e-05f)

#define GRPARTS_ONE 1.0f

#define GRPARTS_NEG_ONE -1.0f

static inline void grparts_zero_vec(Vec3* v)
{
    v->x = GRPARTS_ZERO;
    v->y = GRPARTS_ZERO;
    v->z = GRPARTS_ZERO;
}

static inline BOOL grparts_is_near_zero_vec(Vec3* v)
{
    if (v->x >= GRPARTS_EPSILON || v->x <= GRPARTS_NEG_EPSILON ||
        v->y >= GRPARTS_EPSILON || v->y <= GRPARTS_NEG_EPSILON ||
        v->z >= GRPARTS_EPSILON || v->z <= GRPARTS_NEG_EPSILON) {
        return FALSE;
    }
    return TRUE;
}

static inline f32 grparts_get_delta(GrColl* gcp, Vec3* pos, s32 id,
                                     Vec3* out_delta, Vec3* in_axis0, Vec3* in_axis1,
                                     Vec3* out_axis0, Vec3* out_axis1)
{
    GrCollFace* face = &gcp->face[id];
    GrCollJoint* joint = face->joint;
    f32 mag;

    if ((face->flags & 0x20) != 0x20) {
        grparts_zero_vec(out_delta);
        mag = GRPARTS_ZERO;
    } else {
        Vec3 transformed;

        mpApplyTwoTransforms(joint->invMtx, joint->mtx, pos, &transformed);
        mpTransformAxisPair(joint->invMtx, joint->mtx, in_axis0,
                    in_axis1, out_axis0, out_axis1);

        out_delta->x = transformed.x - pos->x;
        out_delta->y = transformed.y - pos->y;
        out_delta->z = transformed.z - pos->z;
        if (!grparts_is_near_zero_vec(out_delta)) {
            mag = lbvector_NormalizeWithAxisFallback(out_delta, out_delta);
        } else {
            grparts_zero_vec(out_delta);
            mag = GRPARTS_ZERO;
        }
    }
    return mag;
}

f32 grGetImpactSpeed(f32 angle, Vec3* dir, GrColl* gcp, s32 id, Vec3* pos)
{
    Vec3 normal;
    f32 len;
    f32 res;
    Vec3* fnormal;

    fnormal = grCollGetFaceNormal(gcp, id);
    len = PSVECMag(dir);
    if (len > GRPARTS_EPSILON) {
        f32 dot;
        f32 sin_angle = grcommon_sin(angle);

        lbvector_NormalizeWithAxisFallback(dir, &normal);
        normal.x *= GRPARTS_NEG_ONE;
        normal.y *= GRPARTS_NEG_ONE;
        normal.z *= GRPARTS_NEG_ONE;
        dot = normal.x * fnormal->x + normal.y * fnormal->y + normal.z * fnormal->z;

        if (dot >= sin_angle) {
            res = len;
        } else if (dot > GRPARTS_ZERO) {
            res = len * (dot / sin_angle);
        } else {
            res = len * dot;
        }
    } else {
        res = GRPARTS_ZERO;
    }

    if ((gcp->face[id].flags & 0x20) == 0x20) {
        Vec3 axis0;
        Vec3 axis1;
        Vec3 delta;
        f32 mag;

        axis0.x = GRPARTS_ZERO;
        axis0.y = GRPARTS_ZERO;
        axis0.z = GRPARTS_ONE;
        axis1.x = GRPARTS_ZERO;
        axis1.y = GRPARTS_ONE;
        axis1.z = GRPARTS_ZERO;

        mag = grparts_get_delta(gcp, pos, id, &delta, &axis0, &axis1, &axis0, &axis1);
        res += mag * (delta.x * fnormal->x + delta.y * fnormal->y + delta.z * fnormal->z);
    }

    if (res <= GRPARTS_ZERO) {
        return GRPARTS_ZERO;
    }
    return res;
}

f32 grcommon_sin(f32 x)
{
    if (x) {
        if (x < 0.0f) {
            return -sinPos(-x);
        }
        return sinPos(x);
    }
    return 0.0f;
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

static inline LbKdtree* getTree(LbKdtree* v) { return v; }

static inline LbKdColl* getQuery(LbKdColl* v) { return v; }

static inline f32 inSegment(f32 t, f32 len)
{
    if (-0.01f <= t && t <= len) {
        return 1.0f;
    }
    return 0.0f;
}

static inline BOOL grCollChkFaceCollidable(GrColl* gcp, s32 id)
{
    return gcp->face[id].collidable;
}

s32 grTestRayVsFace(Vec3* a, Vec3* dir, MpCollAabb* box, GrColl* coll, s32 id, s32 kind, s32 z, f32* t, Vec3* hit, f32 len)
{
    Vec3 v2;
    Vec3 v1;
    Vec3 v0;
    Vec3 p;
    f32 tt;
    Vec3* n;
    f32 dot;
    BOOL ok;

    ok = aabbOverlap(&coll->face[id].aabb, box) && (kind & coll->face[id].kind) && grCollChkFaceCollidable(coll, id) &&
         !grCollChkFaceIllegal(coll, id) && (!(((coll->face[id].kind >> 4) & 0xFF) == 0x1E) || !(((kind >> 4) & 0xFF) == 0x1E));
    if (ok == 0) {
        return 0;
    }
    grcoll_GetFaceVertices(coll, id, &v0, &v1, &v2);
    p = v0;
    n = grCollGetFaceNormal(coll, id);
    dot = n->x * dir->x + n->y * dir->y + n->z * dir->z;
    if (dot > GRPARTS_EPSILON) {
        return 0;
    }
    if (dot < GRPARTS_ZERO) {
        dot = -dot;
    }
    if (dot < GRPARTS_EPSILON) {
        return 0;
    }
    if ((u8)z) {
        if (!(coll->face[id].kind & GrCFK_Under) && (coll->face[id].flags & 0x8000) != 0x8000) {
            return 0;
        }
    }
    mpSolveRayPlane(a, dir, &p, n, t);
    tt = *t;
    if (!inSegment(tt, len)) {
        return 0;
    }
    hit->x = dir->x * tt + a->x;
    hit->y = dir->y * tt + a->y;
    hit->z = dir->z * tt + a->z;
    return mpIsPointInTriangle(&v0, n, hit) != 0;
}

/* PSVECMag: declared above */

s32 Raycast_Do(GrColl* coll, Vec3* a, Vec3* b, s32 kind, s32 z, Vec3* out)
{
    LbKdtree* tree;
    LbKdColl* query;
    f32 bestT;
    s32 best;
    s32 i;
    s32 k;
    s32 id;
    f32 len;
    GrCollJoint* j;
    f32 t;
    f32 d;
    Vec3 dir;
    MpCollAabb box;
    Vec3 hit;

    tree = getTree(grGlobalP->tree);
    query = getQuery(grGlobalP->kdcoll);
    best = -1;
    dir.x = b->x - a->x;
    dir.y = b->y - a->y;
    dir.z = b->z - a->z;
    len = PSVECMag(&dir);
    lbvector_NormalizeWithAxisFallback(&dir, &dir);
    mpresponse_BuildSegmentAabbCenterExtents(a, b, &box);
    for (i = 0; i < coll->move_joint_num; i++) {
        j = coll->moveJoint[i];
        if (aabbOverlap(&j->aabb, &box)) {
            for (k = 0; k < j->faceNum; k++) {
                id = &j->face[k] - coll->face;
                if (grTestRayVsFace(a, &dir, &box, coll, id, kind, z, &t, &hit, len)) {
                    d = t;
                    if (best == -1 || d < bestT) {
                        bestT = d;
                        best = id;
                        *out = hit;
                    }
                }
            }
        }
    }
    fn_KdCollect_Start();
    lbKdCollCollectNodes(query, tree, &box);
    fn_KdCollect_End();
    lbKdCollReset(query, tree);
    while (-1 != (id = lbKdCollGetNextObjId(query, tree, 0))) {
        if (grTestRayVsFace(a, &dir, &box, coll, id, kind, z, &t, &hit, len)) {
            d = t;
            if (best == -1 || d < bestT) {
                bestT = d;
                best = id;
                *out = hit;
            }
        }
    }
    return best;
}

/* lbvector_NormalizeWithAxisFallback: declared above */
/* lbKdCollReset: declared above */
/* lbKdCollCollectNodes: declared above */

/* PSVECMag: declared above */

/* grGlobalP: declared above */

/* the face's index in coll->face */
static inline s32 grCollFaceId(GrColl* coll, struct GrCollFace* f) { return f - coll->face; }

s32 grFindSweptSphereHit(GrColl* coll, Vec3* a, Vec3* b, s32 flags, s32 joints, Vec3* out, Vec3* pos, f32 rad, f32 rad2)
{
    LbKdtree* tree;
    LbKdColl* query;
    f32 bestT;
    s32 best;
    s32 i;
    s32 k;
    s32 id;
    f32 len;
    GrCollJoint* j;
    f32 t;
    f32 d;
    s32 kind;
    f32 u;
    Vec3 dir;
    Vec3 n;
    MpCollAabb box;
    Vec3 hit;
    Vec3 base;

    tree = getTree(grGlobalP->tree);
    query = getQuery(grGlobalP->kdcoll);
    best = -1;
    dir.x = b->x - a->x;
    dir.y = b->y - a->y;
    dir.z = b->z - a->z;
    len = PSVECMag(&dir);
    if (len < 1e-05f) {
        return -1;
    }
    lbvector_NormalizeWithAxisFallback(&dir, &n);
    mpresponse_BuildCapsuleAabbCenterExtents(a, b, &box, rad);
    if (joints) {
        for (i = 0; i < coll->move_joint_num; i++) {
            j = coll->moveJoint[i];
            if (aabbOverlap(&j->aabb, &box)) {
                for (k = 0; k < j->faceNum; k++) {
                    id = grCollFaceId(coll, &j->face[k]);
                    if (mpTestSphereVsFace(a, &dir, &n, &box, coll, id, flags, &t, rad, rad2, len, &hit, &base, &kind, &u)) {
                        d = t;
                        if (best == -1 || d < bestT) {
                            bestT = d;
                            best = id;
                            *out = hit;
                        }
                    }
                }
            }
        }
    }
    fn_KdCollect_Start();
    lbKdCollCollectNodes(query, tree, &box);
    fn_KdCollect_End();
    lbKdCollReset(query, tree);
    while (-1 != (id = lbKdCollGetNextObjId(query, tree, 0))) {
        if (mpTestSphereVsFace(a, &dir, &n, &box, coll, id, flags, &t, rad, rad2, len, &hit, &base, &kind, &u)) {
            d = t;
            if (best == -1 || d < bestT) {
                bestT = d;
                best = id;
                *out = hit;
            }
        }
    }
    if (best != -1) {
        pos->x = dir.x * bestT + a->x;
        pos->y = dir.y * bestT + a->y;
        pos->z = dir.z * bestT + a->z;
    }
    return best;
}

GrPosHdr* grGetCurrentStartpos(GrGlobal* gp) {
    GrPosTable* t = gp->data->postbl;
    if (t->start != NULL) {
        return t->start + stGetCurrentStartposId();
    }
    return NULL;
}

GrPosHdr* grGetCurrentEnemypos(GrGlobal* gp) {
    GrPosTable* t = gp->data->postbl;
    if (t->enemy != NULL) {
        return t->enemy + stGetCurrentEnemyposId();
    }
    return NULL;
}

GrPosHdr* grGetCurrentItempos(GrGlobal* gp) {
    GrPosTable* t = gp->data->postbl;
    if (t->item != NULL) {
        return t->item + stGetCurrentItemposId();
    }
    return NULL;
}

GrZGeneData* grGetZGeneData(GrGlobal* gp) {
    if (gp->data->enemy != NULL) {
        return gp->data->enemy + stGetCurrentEnemyposId();
    }
    return NULL;
}

GrBoxGeneData* grGetItemData(GrGlobal* gp) {
    if (gp->data->item != NULL && gmGetMapDebug() == 0) {
        return gp->data->item + stGetCurrentItemposId();
    }
    return NULL;
}

GrAreaDesc* grGetCurrentItemAreapos(GrGlobal* gp) {
    GrPosTable* t = gp->data->postbl;
    if (t->itemarea != NULL) {
        return t->itemarea + stGetCurrentItemAreaposId();
    }
    return NULL;
}

GrPosHdr* grGetCurrentVehiclepos(GrGlobal* gp) {
    GrPosTable* t = gp->data->postbl;
    if (t->vehicle != NULL) {
        return t->vehicle + stGetCurrentVehicleposId();
    }
    return NULL;
}

GrAreaDesc* grGetCurrentVehicleAreapos(GrGlobal* gp) {
    GrPosTable* t = gp->data->postbl;
    if (t->vehiclearea != NULL) {
        return t->vehiclearea + stGetCurrentVehicleposId();
    }
    return NULL;
}

EvDesc* CityTrial_GetEventParam(GrGlobal* gp) {
    if (stGetCity(stGetCurrentStageKind()) != 0 && gmCheckEventsEnabled() != 0) {
        return gp->data->event;
    }
    return NULL;
}

/* grGlobalP: declared above */

/* lbKdCollReset: declared above */
/* lbKdCollCollectNodes: declared above */

static inline s32 inBox(Vec3* p, GrCollZone* e)
{
    f32 d;
    d = p->x - e->aabb.center.x;
    if (d < 0.0f) {
        d = -d;
    }
    if (d <= 0.01f + e->aabb.extents.x) {
        d = p->y - e->aabb.center.y;
        if (d < 0.0f) {
            d = -d;
        }
        if (d <= 0.01f + e->aabb.extents.y) {
            d = p->z - e->aabb.center.z;
            if (d < 0.0f) {
                d = -d;
            }
            if (d <= 0.01f + e->aabb.extents.z) {
                return 1;
            }
        }
    }
    return 0;
}

static inline Vec3* vpass(Vec3* v) { return v; }

static inline s32 inside3(GrColl* gx, s32 id, Vec3* pos, s32 kind)
{
    GrCollZone* e = &gx->zone[id];
    s32 i;

    if (kind != grGetKindCZK(e->face[0].kind) || !e->enabled) {
        return 0;
    }
    if (!inBox(pos, e)) {
        return 0;
    }
    for (i = 0; i < 6; i++) {
        if (mpcollreport_SignedPlaneDistance(pos,vpass( gx->zone[id].face[i].vtx[0]), &gx->zone[id].face[i].normal) > 0.0f) {
            break;
        }
    }
    return i == 6;
}

s32 grFindZoneAtPosByKind(Vec3* pos, GrColl* gy, s32 kind)
{
    LbKdtree* tree;
    LbKdColl* query;
    s32 id;
    MpCollAabb box;

    tree = getTree(grGlobalP->tree);
    query = getQuery(grGlobalP->kdcoll);
    mpBuildPointAabbCenterExtents(pos, &box);
    fn_KdCollect_Start();
    lbKdCollCollectNodes(query, tree, &box);
    fn_KdCollect_End();
    lbKdCollReset(query, tree);
    while (-1 != (id = lbKdCollGetNextObjId(query, tree, 1))) {
        if (inside3(gy, id, pos, kind)) {
            return id;
        }
    }
    return -1;
}

static inline s32 inside(GrGlobal* gx, s32 id, Vec3* pos)
{
    GrCollZone* e = &gx->zone[id];
    s32 i;
    if (grGetKindCZK(e->face[0].kind) != 0x1E || !e->enabled) {
        return 0;
    }
    if (!inBox(pos, e)) {
        return 0;
    }
    for (i = 0; i < 6; i++) {
        if (mpcollreport_SignedPlaneDistance(pos,vpass( gx->zone[id].face[i].vtx[0]), &gx->zone[id].face[i].normal) > 0.0f) {
            break;
        }
    }
    return i == 6;
}

s32 grGetZonePriorityAtPos(GrGlobal* gx, Vec3* pos)
{
    LbKdtree* tree;
    LbKdColl* query;
    s32 best;
    s32 id;
    MpCollAabb box;

    tree = grGlobalP->tree;
    query = grGlobalP->kdcoll;
    best = -1;
    mpBuildPointAabbCenterExtents(pos, &box);
    fn_KdCollect_Start();
    lbKdCollCollectNodes(query, tree, &box);
    fn_KdCollect_End();
    lbKdCollReset(query, tree);
    while ((id = lbKdCollGetNextObjId(query, tree, 1)) != -1) {
        if (inside(gx, id, pos)) {
            if (gx->zone[id].priority > best) {
                best = gx->zone[id].priority;
            }
        }
    }
    return best;
}

static inline s32 inside2(GrColl* gx, s32 id, Vec3* pos)
{
    GrCollZone* e = &gx->zone[id];
    s32 i;

    u32 f28 = e->face[0].flags;
    if ((grGetKindCZK(e->face[0].kind) != 0x22 && (f28 & 0x40000) != 0x40000) || !e->enabled) {
        return 0;
    }
    if (!inBox(pos, e)) {
        return 0;
    }
    for (i = 0; i < 6; i++) {
        if (mpcollreport_SignedPlaneDistance(pos,vpass( gx->zone[id].face[i].vtx[0]), &gx->zone[id].face[i].normal) > 0.0f) {
            break;
        }
    }
    return i == 6;
}

s32 grFindMixZoneAtPos(Vec3* pos, GrColl* gy)
{
    LbKdtree* tree;
    LbKdColl* query;
    s32 id;
    MpCollAabb box;

    tree = getTree(grGlobalP->tree);
    query = getQuery(grGlobalP->kdcoll);
    mpBuildPointAabbCenterExtents(pos, &box);
    fn_KdCollect_Start();
    lbKdCollCollectNodes(query, tree, &box);
    fn_KdCollect_End();
    lbKdCollReset(query, tree);
    while (-1 != (id = lbKdCollGetNextObjId(query, tree, 1))) {
        if (inside2(gy, id, pos)) {
            return id;
        }
    }
    return -1;
}

void grClearPicks(s32* arr, s32 n) {
    s32 i;
    for (i = 0; i < n; i++) {
        arr[i] = 0;
    }
}

s32 grPickUnused(s32* arr, s32 idx, s32 n) {
    s32 cnt = 0;
    s32 i;
    for (i = 0; i < n; i++) {
        if (arr[i] == 0) {
            if (cnt == idx) {
                arr[i] = 1;
                return i;
            }
            cnt++;
        }
    }
    __assert("grcommon.c", 0x339, "0");
    return 0;
}

s32 grRollWeightedIndex(s32* arr, s32 n) {
    s32 sum = 0;
    s32 r;
    s32 i;
    for (i = 0; i < n; i++) {
        sum += arr[i];
    }
    r = HSD_Randi(sum);
    sum = 0;
    for (i = 0; i < n; i++) {
        if (arr[i] != 0) {
            sum += arr[i];
            if (r < sum) {
                return i;
            }
        }
    }
    return -1;
}

f32 grCalcSuperJumpZoneStartFrame(Vec3* arg0, GrColl* data, s32 idx) {
    s32 i;
    GrSuperJumpZoneParam* info = data->zone[idx].superJump;
    Vec3* pos;
    f32 d;
    Vec3* b;
    f32 res = 0.0f;
    Vec3* c;
    if (res != info->var_start_frame_max) {
        for (i = 0; i < 6; i++) {
            if (data->zone[idx].face[i].kind == 0x04000007) {
                b = data->zone[idx].face[i].vtx[0];
                pos = &data->zone[idx].face[i].normal;
            } else if (data->zone[idx].face[i].kind == 0x02000007) {
                c = data->zone[idx].face[i].vtx[0];
            }
        }
        d = mpcollreport_SignedPlaneDistance(c, b, pos);
        res = info->var_start_frame_max * (mpcollreport_SignedPlaneDistance(arg0, b, pos) / d);
    }
    return res;
}

f32 grProjectPointOnLine(Vec3* a, Vec3* b, Vec3* p, Vec3* out)
{
    Vec3 d;
    Vec3 q;
    f32 t;
    f32 qy;
    f32 qz;

    d.x = b->x - a->x;
    d.y = b->y - a->y;
    d.z = b->z - a->z;
    t = (d.x * (p->x - a->x) + d.y * (p->y - a->y) + d.z * (p->z - a->z)) / (d.x * d.x + d.y * d.y + d.z * d.z);
    q.x = d.x * t;
    qy = d.y * t;
    qz = d.z * t;
    q.x += a->x;
    qy += a->y;
    qz += a->z;
    if (out != NULL) {
        out->x = p->x - q.x;
        out->y = p->y - qy;
        out->z = p->z - qz;
    }
    return t;
}

u8* grBuildBitCounter(GrGlobal* gp, GrIdListTbl* bitCounterIdAll, s32 idParamId) {
    if (!(bitCounterIdAll->idParamNum > idParamId)) {
        __assert("grcommon.c", 0x3AE, "bitCounterIdAll->idParamNum > idParamId");
    }
    grSetIdBits(gp->bit_counters, 500, &bitCounterIdAll->lists[idParamId]);
    return gp->bit_counters;
}

u8* grBuildRailBitCounter(GrGlobal* gp, GrIdListTbl* bitCounterIdAll, s32 idParamId) {
    if (!(bitCounterIdAll->idParamNum > idParamId)) {
        __assert("grcommon.c", 0x3C7, "bitCounterIdAll->idParamNum > idParamId");
    }
    grSetIdBits(gp->var_rail_bit_counters, 100, &bitCounterIdAll->lists[idParamId]);
    return gp->var_rail_bit_counters;
}

void grSetIdBits(u8* bits, s32 nbits, GrIdList* list) {
    s32 i;
    memset(bits, 0, nbits / 8 + 1);
    for (i = 0; i < list->num; i++) {
        bits[list->ids[i] / 8] |= 1 << (list->ids[i] % 8);
    }
}
