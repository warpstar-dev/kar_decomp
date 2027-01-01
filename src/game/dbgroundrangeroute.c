/* The ground range-route debug display (dbGroundRangeRoute*) */
#include "types.h"
#include "game/dbmap.h"
#include "dolphin/os/OSError.h"
#include "game/lbdebug.h"
#include "game/dbtext.h"
#include "game/grlib.h"
#include "game/grglobal.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/grrangespline.h"

/* dbGroundRangeRouteDraw's two route colours and marker size, defined ahead of the code */
GXColor var_dbRangeRouteColorA = {0xFF, 0x00, 0x00, 0xFF};
GXColor var_dbRangeRouteColorB = {0x00, 0x54, 0x1E, 0xFF};
f32 var_dbRangeRouteSphereRadius = 10.0f;

void dbGroundRangeRoutePrint(struct DbgWin* w)
{
    switch (dbMap.rangeRoute) {
    case 0:
        if (grGlobalP->disp_range_route) {
            dbPutString(w, "RANGE ROUTE %d %d", dbMap.rangeRouteA, dbMap.rangeRouteB);
        } else {
            dbPutString(w, "RANGE ROUTE DISABLE");
        }
        break;
    case 1:
        dbPutString(w, "RANGE ROUTE OUTPUT");
        break;
    }
}

void dbGroundRangeRouteEditPoints(s32 held, s32 trig, s32* arg2, s32* arg3)
{
    s32 max = grGetRangeCtNum();

    if (trig & 0x100) {
        if (held & 0x100) {
            *arg2 += 1;
        } else {
            *arg2 += 10;
        }
        if (*arg2 >= max) {
            *arg2 = max - 1;
        }
    } else if (trig & 0x200) {
        if (held & 0x200) {
            *arg2 -= 1;
        } else {
            *arg2 -= 10;
        }
        if (*arg2 < 0) {
            *arg2 = 0;
        }
    }
    if (trig & 0x400) {
        if (held & 0x400) {
            *arg3 += 1;
        } else {
            *arg3 += 10;
        }
        if (*arg3 >= max) {
            *arg3 = max - 1;
        }
    } else if (trig & 0x800) {
        if (held & 0x800) {
            *arg3 -= 1;
        } else {
            *arg3 -= 10;
        }
        if (*arg3 < 0) {
            *arg3 = 0;
        }
    }
}

void dbGroundRangeRouteInput(s32 port)
{
    s32 held;
    s32 trig;

    db_ButtonsDown(port);
    held = db_ButtonsPressed(port);
    trig = db_ButtonsRepeat(port);
    if (trig & 4) {
        if (++dbMap.rangeRoute > 1) {
            dbMap.rangeRoute = 0;
        }
    } else if (trig & 8) {
        if (--dbMap.rangeRoute < 0) {
            dbMap.rangeRoute = 1;
        }
    }
    switch (dbMap.rangeRoute) {
    case 0:
        if (grGlobalP->disp_range_route) {
            dbGroundRangeRouteEditPoints(held, trig, &dbMap.rangeRouteA, &dbMap.rangeRouteB);
        } else if (trig & 0x100) {
            grGlobalP->disp_range_route = 1;
        }
        break;
    case 1:
        if (trig & 0x100) {
            dbGroundRangeRouteOutput();
        }
        break;
    }
}

void dbGroundRangeRouteInit(void)
{
    dbMap.rangeRoute = 0;
    dbMap.rangeRouteB = 0;
    dbMap.rangeRouteA = 0;
}

/* plain static: its -1.0f takes the first .sdata2 slot, ahead of the caller's 1e8 "no route" mark */
static f32 getRouteValue(s32 i, s32 j, f32 none)
{
    f32 v = grGetRangeCtDistance(i, j);
    if (none == v) {
        v = -1.0f;
    }
    return v;
}

void dbGroundRangeRouteOutput(void)
{
    f32 v;
    s32 n;
    s32 i;
    s32 j;

    n = grGetRangeCtNum();
    OSReport("-- route table --\n");
    OSReport("ctNum = %d\n", n);
    for (j = 0; j < n; j++) {
        for (i = 0; i < n; i++) {
            v = getRouteValue(i, j, 100000000.0f);
            OSReport("{%.2f,%3d}, ", grFindRangeBetweenCts(i, j), v);
        }
        OSReport("\n");
    }
}

void dbGroundRangeRouteDraw(HSD_GObj* ground, u32 pass)
{
    Vec3 vec;
    s32 list[0x1F4];
    GrGlobal* gp;
    s32 n;
    s32 i;
    DbMap* st;

    if (pass == 0) {
        st = &dbMap;
        n = grGetRangeRoute(st->rangeRouteA, st->rangeRouteB, list);
        gp = ground->user_data;
        grrangespline_GetCtpointWorldPosition(gp, st->rangeRouteA, &vec);
        dbMapDrawSphere(&vec, &var_dbRangeRouteColorA, pass, var_dbRangeRouteSphereRadius);
        grrangespline_GetCtpointWorldPosition(gp, st->rangeRouteB, &vec);
        dbMapDrawSphere(&vec, &var_dbRangeRouteColorB, pass, var_dbRangeRouteSphereRadius);
        if (n > 0) {
            dbMapDrawRouteStartRange(list[0], pass);
            for (i = 1; i < n - 1; i++) {
                dbMapDrawRange(list[i], pass);
            }
            dbMapDrawRouteEndRange(list[n - 1], pass);
        }
    }
}
