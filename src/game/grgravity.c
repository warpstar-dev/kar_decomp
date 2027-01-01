#include "types.h"
#include "dolphin/mtxtypes.h"
#include "game/lbvector.h"
#include "dolphin/mtx.h"
#include "sysdolphin/baselib/debug.h"
#include "sysdolphin/baselib/spline.h"
#include "msl/string.h"
#include "game/grglobal.h"
#include "game/lbspline.h"
#include "game/grairflow.h"
#include "msl/float.h"

static inline GrData4* getD4(GrData* d){ return d->stage_node; }

f32 grgravity_CalcNearestNullposGravity(GrGlobal* g, Vec3* p, Vec3* out) {
    GrData4* d4;
    GrPosHdr* hdr;
    f32 best;
    GrData* d = g->data;
    s32 bestIdx;
    long i;
    hdr = d->postbl->gravity;
    if (hdr) {
    best = FLT_MAX;
        out = out;
        d4 = getD4(d);
        { bestIdx = -1; }
    i = 0;
        while ( hdr -> count > i )     {
            __typeof__(g) cxp_c4275 = g;
            f32 dist;
    dist = PSVECDistance(p, &cxp_c4275->gravitypos[i].pos);
            if (dist < d4->gravity_pos_range[i].dist && dist < best) {
                best = dist;
                { bestIdx = i; }
            }
    i++;
        }
        { if (bestIdx >= 0) {
            Vec3* pos;
            GrDistRange* r = &d4->gravity_pos_range[bestIdx];
    pos = &g->gravitypos[bestIdx].pos;
            out->x = p->x - pos->x;
            out->y = p->y - pos->y;
            out->z = p->z - pos->z;
            best = best * ((r->max - r->min) / r->dist) + r->min;
            if (best < 0.0f) {
                out->x *= -1.0f;
                best = -best;
                out->y *= -1.0f;
                out->z *= -1.0f;
            }
            lbvector_NormalizeWithAxisFallback(out, out);
            return best;
        } }
    }
    return 0.0f;
}

static inline GrData4 *passStageNode(GrData4 *arg0)
{
    return arg0;
}

f32 grgravity_CalcNearestSplineGravity(GrGlobal* ground, Vec3* pos, Vec3* out)
{
    GrData* data = ground->data;
    GrSplData* spline_set = data->spline_data->gravity;
    s32 best_index;
    GrData4* gravity_params;
    Vec3 nearest_pos;
    Vec3 spline_pos;
    f32 zero;
    f32 nearest_dist;
    s32 i;
    f32 no_param;

    if (spline_set != NULL) {
        gravity_params = passStageNode(data->stage_node);
        nearest_dist = FLT_MAX;
        best_index = -1;
        no_param = -1.0f;
        i = 0;
        zero = 0.0f;
        while (i < spline_set->list->num) {
            HSD_Spline* spline = spline_set->list->data[i];
            f32 tmpParam =
                splArcLengthNearestParameter(spline, pos, spline_set->wrap);

            if (no_param == tmpParam) {
                __assert("grgravity.c", 0x65, "tmpParam != -1.0F");
            }

            if (tmpParam > zero &&
                tmpParam < 1.0f) {
                f32 dist;

                splArcLengthPoint(&spline_pos, spline, tmpParam);
                dist = PSVECDistance(pos, &spline_pos);
                if (dist < gravity_params->gravity_spline_range[i].dist &&
                    dist < nearest_dist) {
                    memcpy(&nearest_pos, &spline_pos, sizeof(Vec3));
                    nearest_dist = dist;
                    best_index = i;
                }
            }

            i++;
        }

        if (best_index >= 0) {
            GrDistRange* selected_params;
            f32 gravity;
            f32 min_gravity;
            f32 max_gravity;
            f32 radius;

            selected_params = &gravity_params->gravity_spline_range[best_index];
            out->x = pos->x - nearest_pos.x;
            out->y = pos->y - nearest_pos.y;
            out->z = pos->z - nearest_pos.z;
            zero = 0.0f;

            radius = selected_params->dist;
            min_gravity = selected_params->min;
            max_gravity = selected_params->max;
            gravity = nearest_dist * ((max_gravity - min_gravity) / radius) +
                      min_gravity;

            if (gravity < zero) {
                gravity = -gravity;
                out->x *= -1.0f;
                out->y *= -1.0f;
                out->z *= -1.0f;
            }

            lbvector_NormalizeWithAxisFallback(out, out);
            return gravity;
        }
    }

    return 0.0f;
}
