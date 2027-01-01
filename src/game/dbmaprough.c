#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/dbmap.h"
#include "game/grglobal.h"
#include "game/grfog.h"
#include "game/grrough.h"

GXColor dbMapRoughColor = { 0xFF, 0x00, 0xFF, 0xFF };

/* draw rough r of the stage (GrGlobal.coll.rough): grrough_GetVertices gives its face's 3 corners and the 3 moved corners */
void dbMapRoughDraw(HSD_GObj* gobj, s32 r, s32 pass) {
    Vec3 v[6];

    grrough_GetVertices(&((GrGlobal*)gobj->user_data)->coll, r, v);
    dbMapDrawTriangle(&v[3], &v[4], &v[5], &dbMapRoughColor, pass);
}

/* draw every rough of the stage (GrGlobal.coll.rough, roughNum) */
void dbMapRoughDrawAll(HSD_GObj* gobj, u32 pass) {
    GrGlobal* gp = gobj->user_data;
    Vec3 v[6];
    Vec3* c = &v[5];
    Vec3* b = &v[4];
    Vec3* a = &v[3];
    s32 i;

    for (i = 0; i < gp->coll.roughNum; i++) {
        grrough_GetVertices(&((GrGlobal*)gobj->user_data)->coll, i, v);
        dbMapDrawTriangle(a, b, c, &dbMapRoughColor, pass);
    }
}
