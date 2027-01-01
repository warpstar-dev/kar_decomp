#ifndef _GAME_DBMAPGRAVITY_H_
#define _GAME_DBMAPGRAVITY_H_

/*
 * dbmapgravity (0x800A55C4-0x800A8468; the DOL file string): prototypes of this file's functions.
 */

#include "types.h"
#include "dolphin/mtxtypes.h"

/* One row of the gravity / airflow viewer table dbMapGravityModeTable (by DbMap.gravityMode: 0 gravity, 1 airflow):
 * {grGetGravityposNum, grGetGravitypos, dbMapGravityDrawGravitySpline, dbMapGravityDrawGravityRange,
 * dbMapGravityDrawPlayerGravity} and the airflow row. */
typedef struct GravityAndAirFlowFuncs {
    s32 (*count)(void);                         /* the number of positions */
    void (*get)(s32 i, Vec3* pos, Vec3* a, Vec3* b); /* position i */
    void (*drawSpline)(s32 mode, s32 i, s32 pass); /* draw spline i (dbMapSplineDraw kind 6 / 7) */
    void (*drawRange)(s32 i, s32 pass);            /* draw spline i's range */
    void (*drawExtra)(s32 pass);                   /* drawn every frame after the selection: gravity
                                                    * dbMapGravityDrawPlayerGravity, airflow an empty stub */
} GravityAndAirFlowFuncs;
extern GravityAndAirFlowFuncs dbMapGravityModeTable[2];

void dbMapGravityDrawCylinder(Vec3* a, Vec3* b, f32 r);
void dbMapGravityDraw(struct HSD_GObj* gobj, s32 pass); /* grGX passes the stage GObj; it goes on to dbMapZoneDrawTranslucent */

void fn_dbMapGravityDrawPlayerAirflow(void);

extern s32 var_dbMapGravityZones[];
extern s32 var_dbMapGravityItems[];

#endif
