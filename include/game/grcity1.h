#ifndef _GAME_GRCITY1_H_
#define _GAME_GRCITY1_H_

/*
 * grcity1 (0x8010F114-0x8010F7C4; the DOL file string): prototypes of this file's functions.
 */

#include "types.h"
#include "dolphin/mtxtypes.h"

void grCity1_BreakNearbyTargets(Vec3* pos, f32 radius);
s32 grcity1_GetYakuNum(s32 key);
u8* grCity1_GetLiftBits(void);
u8* grCity1_GetPlainsHoleBits(void);
u8* grCity1_GetDoyoLiftBits(void);
u8* grCity1_GetKanseiLiftBits(void);
u8* grCity1_GetCraterRailBits(void);
u8* grCity1_GetStationFireRailBits(void);
s32 grCity1_IsRapidRiverRail(s32 id);
struct GrData;
void grSetupCityEventData(struct GrData* gp);

#endif
