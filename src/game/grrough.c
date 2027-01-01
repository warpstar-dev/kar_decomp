#include "types.h"
#include "dolphin/os/OSError.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/debug.h"
#include "game/grglobal.h"
#include "game/grfog.h"
#include "game/grrough.h"
#include "game/mpcoll.h"

Vec3 var_grRoughDown = { 0.0f, -1.0f, 0.0f };

/* grrough.c: "gcp->move_rough_num <= total->move_rough_num" */
void grrough_Add(GrColl* gcp, GrColl* total, GrColl* g, struct GrCollDesc* desc, s32 idx)
{
    GrCollFace* e = &g->face[idx];
    if (e->flags & 3) {
        GrCollRough* s = &g->rough[g->roughNum];
        s->face = e;
        g->roughNum++;
        gcp->roughNum++;
        if ((s->face->flags & 0x20) == 0x20) {
            if (gcp->move_rough_num > total->move_rough_num) {
                OSReport("gcp %d: total %d\n", gcp->move_rough_num, total->move_rough_num);
                __assert("grrough.c", 0x34, "gcp->move_rough_num <= total->move_rough_num");
            }
            g->moveRough[g->move_rough_num] = s;
            g->move_rough_num++;
            gcp->move_rough_num++;
        }
    }
}

void grrough_UpdateAabb(GrColl* g, struct GrCollDesc* desc, s32 idx) {
    Vec3 min;
    Vec3 max;
    Vec3 pts[6];
    Vec3* p;
    GrCollRough* s;
    s32 i;
    s = &g->rough[idx];
    grrough_GetVertices(g, idx, pts);
    max = min = pts[0];
    p = &pts[1];
    for (i = 1; i < 6; i++) {
        mpresponse_ExpandAabbWithPoint(&min, &max, p);
        p++;
    }
    mpresponse_BuildAabbCenterExtents(&s->aabb, &min, &max);
}

s32 grrough_GetGroundType(GrColl* coll, s32 idx) {
    return (coll->rough[idx].face->kind >> 4) & 0xFF;
}

void grrough_GetVertices(GrColl* g, s32 idx, Vec3* out) {
    GrCollRough* sl = g->rough;
    f32 h = -var_grRoughHeights[(u8)(sl[idx].face->kind >> 4)];
    out[0] = sl[idx].face->vtx[0]->pos;
    out[1] = sl[idx].face->vtx[1]->pos;
    out[2] = sl[idx].face->vtx[2]->pos;
    out[3].x = var_grRoughDown.x * h + out[0].x;
    out[3].y = var_grRoughDown.y * h + out[0].y;
    out[3].z = var_grRoughDown.z * h + out[0].z;
    out[4].x = var_grRoughDown.x * h + out[1].x;
    out[4].y = var_grRoughDown.y * h + out[1].y;
    out[4].z = var_grRoughDown.z * h + out[1].z;
    out[5].x = var_grRoughDown.x * h + out[2].x;
    out[5].y = var_grRoughDown.y * h + out[2].y;
    out[5].z = var_grRoughDown.z * h + out[2].z;
}
