#include "types.h"
#include "dolphin/mtxtypes.h"
#include "game/grglobal.h"
#include "sysdolphin/baselib/debug.h"
#include "game/lbvector.h"
#include "dolphin/mtx.h"
#include "game/grlib.h"
#include "game/lbspline.h"
#include "sysdolphin/baselib/spline.h"
#include "game/grcoll.h"
#include "game/vecinline.h"
#include "game/grconveyer.h"

/* Out-of-line copies stripped by the linker; they fix the string pool order. */
#ifndef NODEAD
static void grConveyor_DebugBitField(s32 bitField)
{
    if (!(0 < bitField && bitField <= 0)) {
        __assert("grconveyer.c", 0x30, "0 < bitField && bitField <= GrConveyorDebug_BitFieldMax");
    }
}

#endif

#ifdef NODEAD
static inline
#endif
s32 grConveyor_CheckDirLR(GrColl* conv, s32 idx)
{
    s32 dirIndex = (conv->face[idx].flags >> 6) & 0xF;
    s32 ok = ((dirIndex & (GrCFF_ConveyerDirLeft | GrCFF_ConveyerDirRight)) == GrCFF_ConveyerDirLeft || dirIndex == GrCFF_ConveyerDirRight);

    if (!ok) {
        __assert("grconveyer.c", 0x4E, "(dirIndex & (GrCFF_ConveyerDirLeft | GrCFF_ConveyerDirRight)) == GrCFF_ConveyerDirLeft || dirIndex == GrCFF_ConveyerDirRight");
    }
    if ((dirIndex & (GrCFF_ConveyerDirLeft | GrCFF_ConveyerDirRight)) == (GrCFF_ConveyerDirLeft | GrCFF_ConveyerDirRight)) {
        __assert("grconveyer.c", 0x4F, "(dirIndex & (GrCFF_ConveyerDirLeft | GrCFF_ConveyerDirRight))!= (GrCFF_ConveyerDirLeft | GrCFF_ConveyerDirRight)");
    }
    return dirIndex;
}

static inline GrConveyerParam* getParam(GrColl* c, s32 idx) { return c->face[idx].joint->conveyer; }
static inline Vec3* getUp(GrColl* gcp, s32 id)
{
    grCollGetFace(gcp, id);
    return &gcp->face[id].normal;
}
static f32 grConveyor_GetSplineSpeed(GrColl* gcp, Vec3* pos, s32 idx, Vec3* out)
{
    GrSplData* data = grGlobalP->data->spline_data->conveyer;
    GrConveyerParam* param = getParam(gcp, idx);
    s32 dirIndex;
    Vec3 fwd;
    s32 f0;
    f32 len;
    s32 f1;
    Vec3* up;
    HSD_Spline* sp;
    Vec3 side;

    if (data != NULL) {
        up = getUp(gcp, idx);
        sp = data->list->data[param->spline];
        if (sp == NULL) {
            __assert("grconveyer.c", 0x7E, "sp != NULL");
        }
        splArcLengthTangent(&fwd, sp, splArcLengthNearestParameter(sp, pos, data->wrap));
        side = vecCross(up, &fwd);
        lbvector_NormalizeWithAxisFallback(&side, &side);
        fwd = vecCross(&side, up);
        lbvector_NormalizeWithAxisFallback(&fwd, &fwd);
        dirIndex = (gcp->face[idx].flags >> 6) & 0xF;
        f0 = dirIndex & (GrCFF_ConveyerDirLeft | GrCFF_ConveyerDirRight);
        if (f0 == (GrCFF_ConveyerDirLeft | GrCFF_ConveyerDirRight)) {
            __assert("grconveyer.c", 0x95, "(dirIndex & (GrCFF_ConveyerDirLeft | GrCFF_ConveyerDirRight)) != (GrCFF_ConveyerDirLeft | GrCFF_ConveyerDirRight)");
        }
        f1 = dirIndex & (GrCFF_ConveyerDirFront | GrCFF_ConveyerDirBack);
        if (f1 == (GrCFF_ConveyerDirFront | GrCFF_ConveyerDirBack)) {
            __assert("grconveyer.c", 0x96, "(dirIndex & (GrCFF_ConveyerDirFront | GrCFF_ConveyerDirBack)) != (GrCFF_ConveyerDirFront | GrCFF_ConveyerDirBack)");
        }
        if (f0 != 0) {
            if (dirIndex & GrCFF_ConveyerDirRight) {
                vecScaleBy(&side, -1.0f);
            }
            vecScaleBy(&side, param->speed0);
        } else {
            side.x = 0.0f;
            side.y = 0.0f;
            side.z = 0.0f;
        }
        if (f1 != 0) {
            if (dirIndex & GrCFF_ConveyerDirBack) {
                vecScaleBy(&fwd, -1.0f);
            }
            vecScaleBy(&fwd, param->speed1);
        } else {
            fwd.x = 0.0f;
            fwd.y = 0.0f;
            fwd.z = 0.0f;
        }
        out->x = fwd.x + side.x;
        out->y = fwd.y + side.y;
        out->z = fwd.z + side.z;
        len = PSVECMag(out);
        lbvector_NormalizeWithAxisFallback(out, out);
        return len;
    }
    return 0.0f;
}

static inline f32 grConveyorGetSpeed(Vec3* pos, s32 idx, Vec3* out, GrColl* conv)
{
    GrGlobal* g = grGlobalP;
    GrCollJoint* sub;
    GrConveyerParam* param;
    s32 flags;
    Vec3 start;
    Vec3 v;
    Vec3 dir;

    if ((conv->face[idx].flags >> 6) & 0xF) {
        sub = conv->face[idx].joint;
        switch (sub->type) {
        case 1:
            param = sub->conveyer;
            if (g->data->postbl->conveyer != NULL) {
                grGetConveyerpos(param->spline, &start, &v, &dir);
                v.x = pos->x - start.x;
                v.y = pos->y - start.y;
                v.z = pos->z - start.z;
                *out = vecCross(&v, &dir);
                lbvector_NormalizeWithAxisFallback(out, out);
                flags = grConveyor_CheckDirLR(conv, idx);
                if (flags == 4) {
                    out->x *= -1.0f;
                    out->y *= -1.0f;
                    out->z *= -1.0f;
                }
                return (param->speed1 / param->speed0) * PSVECMag(&v);
            }
            return 0.0f;
        case 2:
            return grConveyor_GetSplineSpeed(conv, pos, idx, out);
        default:
            return 0.0f;
        }
    }
    return 0.0f;
}

f32 grGetConveyorSpeed(Vec3* pos, s32 idx, Vec3* out)
{
    return grConveyorGetSpeed(pos, idx, out, &grGlobalP->coll);
}
