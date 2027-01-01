#include "types.h"
#include "dolphin/mtxtypes.h"
#include "dolphin/mtx.h"
#include "game/lbvector.h"
#include "game/grglobal.h"
#include "game/mpcoll.h"
#include "game/mplib.h"
#include "game/grcoll.h"

void mpClearCtrlSegHits(MpColl* mcp) {
    MpCollSphere* in = mpCollGetSphere(mcp);
    s32 i;
    if (mpCollChkCtrlSegChk(mcp, Mp_CollKind_All)) {
        for (i = 0; i < in->ctrlSeg->num; i++) {
            in->ctrlSeg->seg[i].face = -1;
        }
    }
}

static inline f32 absf(f32 x)
{
    if (x < 0.0f) {
        x = -x;
    }
    return x;
}

static inline s32 overlapsBox(GrCollFace* it, MpCollAabb* b)
{
    f32 d;
    d = it->aabb.center.x - b->center.x;
    if (d < 0.0f) {
        d = -d;
    }
    if (d <= 0.01f + (it->aabb.extents.x + b->extents.x)) {
        d = it->aabb.center.y - b->center.y;
        if (d < 0.0f) {
            d = -d;
        }
        if (d <= 0.01f + (it->aabb.extents.y + b->extents.y)) {
            d = it->aabb.center.z - b->center.z;
            if (d < 0.0f) {
                d = -d;
            }
            if (d <= 0.01f + (it->aabb.extents.z + b->extents.z)) {
                return 1;
            }
        }
    }
    return 0;
}

static inline void __ir1_o1(MpCollCtrlSegEntry* v, MpCollCtrlSegEntry** pc) { *pc = v; }
void mpUpdateCtrlSegHits(MpColl* obj, GrColl* coll, s32 flags)
{
    s32 j;
    f32 mtx[3][4];
    Vec3 pos[5];
    Vec3 dir[5];
    Vec3 tri[3];
    f32 best[5];
    MpCollAabb box;
    Vec3 nd;
    Vec3 min;
    Vec3 max;
    Vec3 v0;
    Vec3 end;
    f32 t;
    MpCollSphere* in;
    MpCollCtrlSeg* ctrlSeg;
    MpCollCtrlSegEntry* sg;
    GrCollFace* it;
    Vec3* n;
    s32 ok;
    f32 dt;
    s32 i;

    in = mpCollGetSphere(obj);
    if (!mpCollChkCtrlSegChk(obj, flags)) {
        return;
    }
    mpBuildBasisMtx(&obj->pos, &in->cur.a, &in->cur.b, mtx);
    sg = &in->ctrlSeg->seg[0];
    PSMTXMultVec((MtxPtr)mtx, (Vec3*)&sg->start, (Vec3*)&pos[0]);
    end.x = sg->start.x + sg->d.x;
    end.y = sg->start.y + sg->d.y;
    end.z = sg->start.z + sg->d.z;
    PSMTXMultVec((MtxPtr)mtx, (Vec3*)&end, (Vec3*)&end);
    dir[0].x = end.x - pos[0].x;
    dir[0].y = end.y - pos[0].y;
    dir[0].z = end.z - pos[0].z;
    max = min = pos[0];
    mpresponse_ExpandAabbWithPoint(&min, &max, &end);
    best[0] = -1.0f;
    for (j = 1; j < in->ctrlSeg->num; j++) {
        __ir1_o1(&in->ctrlSeg->seg[j], &sg);
        PSMTXMultVec((MtxPtr)mtx, (Vec3*)&sg->start, (Vec3*)&pos[j]);
        end.x = sg->start.x + sg->d.x;
        end.y = sg->start.y + sg->d.y;
        end.z = sg->start.z + sg->d.z;
        PSMTXMultVec((MtxPtr)mtx, (Vec3*)&end, (Vec3*)&end);
        dir[j].x = end.x - pos[j].x;
        dir[j].y = end.y - pos[j].y;
        dir[j].z = end.z - pos[j].z;
        mpresponse_ExpandAabbWithPoint(&min, &max, &pos[j]);
        mpresponse_ExpandAabbWithPoint(&min, &max, &end);
        best[j] = -1.0f;
    }
    mpresponse_BuildAabbCenterExtents(&box, &min, &max);
    for (i = 0; i < coll->face_num; i++) {
        it = &coll->face[i];
        ok = overlapsBox(it, &box) && (it->kind & 7) && (it->collidable & 1) && !it->illegal && ((u8)(it->kind >> 4) != 0x1E || TRUE);
        if (ok) {
            grcoll_GetFaceVertices(coll, i, &tri[0], &tri[1], &tri[2]);
            v0 = tri[0];
            n = &grCollGetFace(coll, i)->normal;
            for (j = 0; j < in->ctrlSeg->num; j++) {
                sg = &in->ctrlSeg->seg[j];
                lbvector_NormalizeWithAxisFallback((Vec3*)&dir[j], (Vec3*)&nd);
                dt = n->x * nd.x + n->y * nd.y + n->z * nd.z;
                if (dt > 0.00001f) {
                    continue;
                }
                if (absf(dt) < 0.00001f) {
                    continue;
                }
                mpSolveRayPlane(&pos[j], &nd, &v0, n, &t);
                dt = mpInRayRange(t, sg->max_dist);
                if (dt && (-1.0f == best[j] || t < best[j])) {
                    end.x = nd.x * t + pos[j].x;
                    end.y = nd.y * t + pos[j].y;
                    end.z = nd.z * t + pos[j].z;
                    if (mpIsPointInTriangle(&tri[0], n, &end)) {
                        sg->face = i;
                        sg->hit = end;
                        best[j] = t;
                    }
                }
            }
        }
    }
}
