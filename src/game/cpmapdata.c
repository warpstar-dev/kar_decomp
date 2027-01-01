#include "types.h"
#include "sysdolphin/baselib/debug.h"
#include "game/grlib.h"
#include "dolphin/mtxtypes.h"
#include "game/cpmapdata.h"
#include "game/cpwork.h"
#include "game/ground.h"
#include "game/vecinline.h"

typedef struct CpAreaPoly {
    Vec3* pts;
    s32 n;
    s32 id;
} CpAreaPoly;

extern CpAreaPoly cpAreaTable_Colosseum5[];

/* the CPU route data of course kind 0 (cpdata_GetGoodTable returns cpGoodTable_Plants1; cpdata_GetObstacleTable returns
 * NULL, so nothing reads cpObstacleTable_Plants1). The radii of both tables are multiples of 1/17
 * (20/17, 2, 30/17 here; 96/17, 72/17, 74/17 in the good table): obstacle spheres (cpwork.h CpObstacle). */
CpObstacle cpObstacleTable_Plants1[3] = {
    { { -35.0917435f, 11.892436f, -183.260559f }, 1.17647099f },
    { { -33.4733009f, 10.7215385f, -351.143341f }, 2.0f },
    { { -31.7619762f, 22.41119f, 293.09903f }, 1.76470602f },
};
CpGood cpGoodTable_Plants1[3] = {
    { { -48.1865158f, 25.2460728f, 285.077057f }, 5.6470561f, 0 },
    { { -5.77444315f, 20.730423f, 380.705658f }, 4.23529196f, 0 },
    { { 82.8098526f, 15.8390694f, 498.698944f }, 4.35293913f, 0 },
};
static Vec3 cpDededeEscapePoints[6] = {{-150.63681f,0.0f,68.6487122f},{-149.42453f,0.0f,-69.9172974f},{-1.87145495f,0.0f,-57.9739952f},{3.54175806f,0.0f,58.1604691f},{149.545547f,0.0f,69.8754807f},{149.561417f,0.0f,-68.5354156f}};
Vec3 lbl_804B8D5C[5] = {{164.0f,-2.0f,-155.0f},{10.0f,-2.0f,-161.0f},{-1.0f,-2.0f,-151.0f},{143.0f,-2.0f,-32.0f},{168.0f,-2.0f,-39.0f}};
Vec3 lbl_804B8D98[4] = {{-32.0f,-2.0f,-161.0f},{-159.0f,-2.0f,-160.0f},{-188.0f,-2.0f,-92.0f},{-118.0f,-2.0f,-45.0f}};
Vec3 lbl_804B8DC8[4] = {{-118.0f,-2.0f,-45.0f},{-188.0f,-2.0f,-92.0f},{-256.0f,-2.0f,-63.0f},{-256.0f,-2.0f,0.0f}};
Vec3 lbl_804B8DF8[4] = {{-256.0f,-2.0f,32.0f},{-256.0f,-2.0f,96.0f},{-204.0f,-2.0f,125.0f},{-100.0f,-2.0f,72.0f}};
Vec3 lbl_804B8E28[4] = {{-10.0f,-2.0f,72.0f},{-204.0f,-2.0f,125.0f},{-192.0f,-2.0f,160.0f},{-32.0f,-2.0f,160.0f}};
Vec3 lbl_804B8E58[4] = {{0.0f,-2.0f,160.0f},{164.0f,-2.0f,163.0f},{163.0f,-2.0f,35.0f},{61.0f,-2.0f,77.0f}};
CpAreaPoly cpAreaTable_Colosseum5[7] = {
    { lbl_804B8D5C, 5, 0x28 },
    { lbl_804B8D98, 4, 0x27 },
    { lbl_804B8DC8, 4, 0x27 },
    { lbl_804B8DF8, 4, 0x2B },
    { lbl_804B8E28, 4, 0x2B },
    { lbl_804B8E58, 4, 0x2C },
    { NULL, 0, 0 },
};
s32 var_cpRoutePrefs_Valley2[9] = {11,19,24,27,28,32,48,52,-1};
#define CpDededeEscapePointsMax (sizeof(cpDededeEscapePoints) / sizeof(cpDededeEscapePoints[0]))
void cpmapdata_GetDededeEscapePointPosition(s32 num, Vec3* out) {
    f32 scale = grGetStageScale();
    BOOL ok = 0;

    if (num >= 0 && num < CpDededeEscapePointsMax) {
        ok = 1;
    }
    if (!ok) {
        __assert("cpmapdata.c", 0x123, "num>=0&&num<CpDededeEscape" "PointsMax");
    }
    *out = cpDededeEscapePoints[num];
    out->x *= scale;
    out->y *= scale;
    out->z *= scale;
}

static const f32 var_cpMapUp[4] = { 0.0f, 1.0f, 0.0f, 0.0f };
s32 cpmapdata_FindCourseAreaForPosition(Vec3* p)
{
    Vec3 c;
    s32 kind;
    CpAreaPoly* poly;
    s32 i;
    s32 j;

    kind = grGetCurrentCourseKind();
    {
        Vec3 up = *(const Vec3*)var_cpMapUp;
        if (kind == Gr_Kind_Colosseum5) {
            poly = cpAreaTable_Colosseum5;
        } else {
            return -1;
        }
        for (; poly->pts != NULL; poly++) {
            for (i = 0; i < poly->n; i++) {
                Vec3 e;
                Vec3 d;
                vecSubTo(p, &poly->pts[i], &e);
                if (i != poly->n - 1) {
                    j = i + 1;
                    vecSubTo(&poly->pts[j], &poly->pts[i], &d);
                } else {
                    vecSubTo(&poly->pts[0], &poly->pts[i], &d);
                }
                c = vecCross(&d, &e);
                if (vlInner(&up, &c) < 0.0f) {
                    break;
                }
            }
            if (i == poly->n) {
                return poly->id;
            }
        }
    }
    return -1;
}
