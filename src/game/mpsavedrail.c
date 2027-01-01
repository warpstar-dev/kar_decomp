#include "types.h"
#include "game/mpcoll.h"
#include "dolphin/mtxtypes.h"
#include "game/hitcoll.h"
#include "game/grglobal.h"
#include "game/grrail.h"
#include "game/lbkdtree.h"
#include "game/lbkdcoll.h"
#include "dolphin/mtx.h"
#include "game/mplib.h"
#include "game/grcommon.h"

void mpClearSavedRailContact(MpColl* p) {
    p->saved_face = -1;
}

/* a plain static: its strings take their .data slots ahead of mpcoll.h's */
static GrRailItem* lineAt(GrRailAll* c, s32 i)
{
    return fn_grGetRailItem(c, i);
}

static inline void setBest(MpColl* o, s32 i, s32 j, f32 d, f32 t)
{
    o->saved_face = i;
    o->saved_seg = j;
    o->saved_sweep_t = d;
    o->saved_seg_t = t;
}

static inline s32 tryUnder(GrRailAll* c, Vec3* pos, Vec3* sum, f32 r, s32 i, s32 j, f32* pd, f32* pt)
{
    if (lineAt(c, i)->desc->prev_index != -1) {
        return 0;
    } else {
        Vec3 a, b, n, h;
        if (collision_SolveSweptSphereVsSegment(&a, &b, pos, sum, &h, &n, grRailGetCollSegment(c, i, j, &a, &b), r)) {
            *pd = mpClampPointSegmentParam(pos, sum, &n);
            *pt = 0.0f;
            return 1;
        } else {
            return 0;
        }
    }
}

static inline f32 dotSeg(Vec3* a, Vec3* b, Vec3* dir, f32 dy, f32 dz)
{
    f32 ex = b->x - a->x;
    f32 ey = b->y - a->y;
    f32 ez = b->z - a->z;
    return ex * dir->x + ey * dy + ez * dz;
}

static inline s32 sweepSegment(GrRailAll* c, Vec3* pos, Vec3* sum, Vec3* dir, f32 r, s32 i0, s32* pi, s32* pj, f32 dy, f32 dz, f32* pd, f32* pt)
{
    Vec3 a, b, n, h;
    GrRailItem* e = lineAt(c, *pi);
    s32 ok;

    if (grChkRailSplineStartDrawSegId(*pj)) {
        ok = tryUnder(c, pos, sum, r, *pi, *pj, pd, pt);
    } else if (grIsReverseRail(c, *pi)) {
        ok = 0;
    } else {
        if (collision_SolveSweptSphereVsSegment(&a, &b, pos, sum, &h, &n, grRailGetCollSegment(c, *pi, *pj, &a, &b), r)) {
            *pd = mpClampPointSegmentParam(pos, sum, &n);
            *pt = mpClampPointSegmentParam(&a, &b, &h);
            if (e->reverse_rail != -1 && dotSeg(&a, &b, dir, dy, dz) < 0.0f) {
                *pt = grrail_ReverseParam(*pt);
                *pi = e->reverse_rail;
                *pj = grGetRailReverseSegId(c, i0, *pj);
            }
            ok = 1;
        } else {
            ok = 0;
        }
    }
    return ok;
}

static inline void updateBest(MpColl* o, GrRailAll* c, Vec3* sum, s32 i, s32 j, f32 d, f32 t)
{
    Vec3 p1, p2, tmp;

    if (grChkRailSplineStartDrawSegId(j)) {
        if (o->saved_face == -1) {
            setBest(o, i, j, d, t);
        } else if (grChkRailSplineStartDrawSegId(o->saved_seg)) {
            f32 f;
            grRailGetCollSegment(c, i, j, &p1, &tmp);
            grRailGetCollSegment(c, o->saved_face, o->saved_seg, &p2, &tmp);
            f = PSVECSquareDistance(sum, &p2);
            if (PSVECSquareDistance(sum, &p1) < f) {
                setBest(o, i, j, d, t);
            }
        }
    } else if (o->saved_face == -1 || d < o->saved_sweep_t) {
        setBest(o, i, j, d, t);
    }
}

static inline LbKdtree* kdtreeOf(LbKdtree* v) { return v; }

static inline LbKdColl* queueOf(LbKdColl* v) { return v; }

void mpUpdateSavedRailContact(MpColl* o, GrRailAll* c, Vec3* pos, Vec3* off, u32 flags, f32 r0, f32 r1)
{
    LbKdtree* g;
    LbKdColl* q;
    s32 ok;
    Vec3 dir;
    Vec3 sum;
    f32 dy;
    f32 dz;
    s32 j;
    s32 i;
    s32 id;
    f32 d;
    f32 t;

    mpCollGetSphere(o);
    q = queueOf(mpcollKdColl);
    g = kdtreeOf(grGlobalP->tree);
    ok = 0;
    if ((flags & 4) && o->rail_enabled) {
        ok = 1;
    }
    if (ok && o->saved_face == -1) {
        sum.x = pos->x + off->x;
        sum.y = pos->y + off->y;
        sum.z = pos->z + off->z;
        dir = mpCollGetSegmentStart(o);
        lbKdCollReset(q, g);
        if (r0 > r1) {
            r0 = r0;
        } else {
            r0 = r1;
        }
        dy = dir.y;
        dz = dir.z;
        for (i = 0; i < grGetRailDataNum(c); i++) {
            if (grRailHasPart(c, i)) {
                for (j = 0; j < grGetRailSplineNumCV(c, i); j++) {
                    if (sweepSegment(c, pos, &sum, &dir, r0, i, &i, &j, dy, dz, &d, &t)) {
                        updateBest(o, c, &sum, i, j, d, t);
                    }
                }
            }
        }
        while ((id = lbKdCollGetNextObjId(q, g, 3)) != -1) {
            GrRailPair* p = &c->pairs[id];
            s32 b;
            s32 a;
            a = p->i;
            b = p->j;
            if (sweepSegment(c, pos, &sum, &dir, r0, a, &a, &b, dy, dz, &d, &t)) {
                updateBest(o, c, &sum, a, b, d, t);
            }
        }
        if (o->saved_face != -1) {
            o->saved_rail_t = grRailGetCollSplineLength(c, o->saved_face, o->saved_seg, o->saved_seg_t);
        }
    }
}
