#ifndef GAME_GRNULLPOS_H
#define GAME_GRNULLPOS_H

/*
 * grnullpos.c: the stage's null-position (dead / respawn) locations.
 */

#include "types.h"
#include "dolphin/mtxtypes.h"

#ifdef __cplusplus
extern "C" {
#endif

void grGetGlobalDeadPos(s32 num, Vec3* pos, Vec3* a, Vec3* b);

void grGetLocalDeadPos(s32 num, Vec3* pos, Vec3* a, Vec3* b);
s32 grGetGlobalDeadPosNum(void);
s32 grGetLocalDeadPosNum(void);

void grCalcAxesFromRotation(Quaternion* rot, Vec3* b, Vec3* a);

struct GrDispBBox;

/* grLoadStage's local prototypes */
struct GrGlobal;
void grSetupNullpos(struct GrGlobal* g);
void grnullpos_InitStartVehiclePositions(struct GrGlobal* g);
struct GrGlobal;
void grnullpos_Destroy(struct GrGlobal* g);

#ifdef __cplusplus
}
#endif

#endif
