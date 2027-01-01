#include "types.h"
#include "dolphin/mtxtypes.h"
#include "dolphin/mtx.h"
#include "game/lbvector.h"
#include "game/mpcoll.h"
#include "game/grglobal.h"
#include "game/grcommon.h"
#include "game/gryaku.h"
#include "game/grcoll.h"

typedef struct Best {
    Vec3 pos;
    Vec3 seg;
    u8 pad18[8];
    MpCollAabb box;
    u8 found : 1;
} Best;

static inline s32 isOn(MpColl* o, s32 flags) {
    s32 r = 0;
    if ((flags & 1) && o->var_face_enabled) {
        r = 1;
    }
    return r;
}

static inline s32 overlap(MpCollAabb* a, MpCollAabb* b) {
    f32 d;
    d = a->center.x - b->center.x;
    if (d < 0.0f) d = -d;
    if (d <= 0.01f + (a->extents.x + b->extents.x)) {
        d = a->center.y - b->center.y;
        if (d < 0.0f) d = -d;
        if (d <= 0.01f + (a->extents.y + b->extents.y)) {
            d = a->center.z - b->center.z;
            if (d < 0.0f) d = -d;
            if (d <= 0.01f + (a->extents.z + b->extents.z)) {
                return 1;
            }
        }
    }
    return 0;
}

static inline s32 isBad(GrColl* c, s32 r) {
    s32 ok;
    if (r > -1 && r < c->face_num) {
        ok = 0;
    } else {
        ok = 1;
    }
    return ok;
}

static inline s32 tryObj(MpColl* o, GrColl* c, s32 id, Vec3* v) {
    if (mpIsBreakJointFace(o, c, id) && grYakuCallCollFunc(c->face[id].joint->param, o, c, id, v)) {
        mpcollreport_ClearCurrentFace(&o->contacts.report->history.cur);
        return 1;
    }
    return 0;
}

void mpResolveMovingJointCollision(MpColl* o, GrColl* c, s32 a2, s32 a3, s32 a4, s32 flags, s32 a6, s32 a7, Vec3* outPos, f32* outT, Vec3* outSeg, MpCollAabb* outBox)
{
    f32 dist;
    s32 o3;
    f32 o4;
    Vec3 pa;
    Vec3 seg;
    Vec3 segN;
    Vec3 dir;
    Vec3 end;
    Vec3 p1;
    Vec3 p2;
    Vec3 q1;
    Vec3 q2;
    Vec3 v;
    MpCollAabb box;
    Best best;
    MpCollSphere* in;
    s32 i;
    s32 j;
    GrCollJoint* e;
    s32 id;
    Vec3* f;
    f32 d;
    f32 bestDist;
    f32 len;
    f32 dd;

    in = mpCollGetSphere(o);
    if (isOn(o, flags)) {
        best.found = 0;
        for (i = 0; i < c->move_joint_num; i++) {
            e = c->moveJoint[i];
            if (!overlap(&e->aabb, &o->aabb)) {
                continue;
            }
            mpApplyTwoTransforms(e->invMtx, e->mtx, &o->pos, &pa);
            dir.x = pa.x - o->pos.x;
            dir.y = pa.y - o->pos.y;
            dir.z = pa.z - o->pos.z;
            if (PSVECMag(&dir) < 0.00001f) {
                continue;
            }
            lbvector_NormalizeWithAxisFallback(&dir, &dir);
            end.x = o->pos.x + o->vel.x;
            end.y = o->pos.y + o->vel.y;
            end.z = o->pos.z + o->vel.z;
            seg.x = end.x - pa.x;
            seg.y = end.y - pa.y;
            seg.z = end.z - pa.z;
            len = PSVECMag(&seg);
            if (len < 0.00001f) {
                continue;
            }
            lbvector_NormalizeWithAxisFallback(&seg, &segN);
            mpresponse_BuildSweptSphereAabbCenterExtents(&pa, &end, &box, in->radius_start, in->radius_end);
            for (j = 0; j < e->faceNum; j++) {
                id = &e->face[j] - c->face;
                f = grCollGetFaceNormal(c, id);
                if (dir.x * f->x + dir.y * f->y + dir.z * f->z < 0.00001f) {
                    continue;
                }
                if (!mpTestSphereVsFace(&pa, &seg, &segN, &box, c, id, a3, &dist, in->radius_start, in->radius_end, len, &p1, &p2, &o3, &o4)) {
                    continue;
                }
                if (!isBad(c, grFindSweptSphereHit(c, &o->pos, &pa, a3, 0, &q1, &q2, in->radius_start, in->radius_end))) {
                    continue;
                }
                dd = dist;
                if (best.found) {
                    d = dd - bestDist;
                }
                if (!best.found || d < 0.0f) {
                    bestDist = dd;
                    best.found = 1;
                    best.pos = pa;
                    best.seg = seg;
                    best.box = box;
                    mpcollreport_SetCurrentFace(&o->contacts.report->history.cur, id, &p1);
                }
            }
        }
        if (best.found) {
            MpCollFaceRecord* r = &o->contacts.report->history.cur;
            id = r->id;
            v = r->v;
            if (tryObj(o, c, id, &v)) {
                mpResolveMovingJointCollision(o, c, a2, a3, a4, flags, a6, a7, outPos, outT, outSeg, outBox);
                return;
            }
            *outPos = best.pos;
            *outT = mpcoll_GetSphereRadius(o, bestDist);
            *outSeg = best.seg;
            *outBox = best.box;
        }
    }
}
