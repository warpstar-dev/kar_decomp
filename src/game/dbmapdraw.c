#include "types.h"
#include "game/grglobal.h"
#include "game/dbmapspline.h"
#include "game/dbmap.h"
#include "game/grlib.h"

void dbMapDrawConnectSpline(s32 idx, s32 pass)
{
    dbMapSplineDraw(grGlobalP, 0, idx, pass);
}

void dbMapDrawConnectSplines(s32 pass)
{
    GrGlobal* g = grGlobalP;
    s32 i;

    for (i = 0; i < grGetConnectSplineNum(); i++) {
        dbMapSplineDraw(g, 0, i, pass);
    }
}

void dbMapDrawRange(s32 id, u32 pass)
{
    dbMapSplineDraw(grGlobalP, 2, id, pass);
}

void dbMapDrawRangeMidline(s32 id, u32 pass)
{
    dbMapSplineDraw(grGlobalP, 3, id, pass);
}

void dbMapDrawRouteStartRange(s32 id, u32 pass)
{
    dbMapSplineDraw(grGlobalP, 4, id, pass);
}

void dbMapDrawRouteEndRange(s32 id, u32 pass)
{
    dbMapSplineDraw(grGlobalP, 5, id, pass);
}

void dbMapDrawColorBox(Vec3* arg0, Vec3* arg1, Vec3* fwd, Vec3* up, GXColor* color, u32 pass)
{
    if (dbMapIsColorPass(color, pass) != 0) {
        dbMapSetupBoxRender(color);
        dbMapDrawOrientedBox(arg0, arg1, fwd, up);
    }
}
