#ifndef _GAME_GRYAKUBREAKROCK_H_
#define _GAME_GRYAKUBREAKROCK_H_

/*
 * gryakubreakrock (0x801018F8-0x80102464; the DOL file string): prototypes of this file's functions.
 */

#include "types.h"

struct HSD_GObj;
struct EvState;
void grYakuBreakRock_Reset(struct HSD_GObj* gobj, struct EvState* ev, s32 b);
void grYakuBreakRock_StartPrefall(struct HSD_GObj* gobj);
void grYakuBreakRock_StartFall(struct HSD_GObj* gobj);

void grYakuBreakRock_StartDamageStageAnim(struct HSD_GObj* gobj);
void grYakuBreakRock_UpdateDamageStage(struct HSD_GObj* gobj);

struct HSD_GObj;
struct HitDamage;
void grYakuBreakRock_Init(struct HSD_GObj* gobj, struct EvState* ev, s32 b);
void fn_grYakuBreakRockDelay_Anim(struct HSD_GObj* gobj);
void grYakuBreakRockRise_Anim(struct HSD_GObj* gobj);
void grYakuBreakRockStand_Anim(struct HSD_GObj* gobj);
void grYakuBreakRockPrefall_Anim(struct HSD_GObj* gobj);
void grYakuBreakRockBroken_Anim(struct HSD_GObj* gobj);
void grYakuBreakRockFall_Anim(struct HSD_GObj* gobj);
struct MpColl;
struct GrColl;
struct Vec3;
s32 grYakuBreakRock_CollFunc(struct HSD_GObj* gobj, struct MpColl* mcp, struct GrColl* coll, s32 face, struct Vec3* pos); /* GroundYakuFuncs.coll_func */
void grYakuBreakRock_DamageCb(struct HSD_GObj* gobj, struct HitDamage* hit);

struct HSD_GObj* grYakuBreakRock_Create(struct EvState* ev, s32 data_kind, s32 b);
struct HSD_AObj;
f32 grYakuBreakRock_GetAObjFrame(struct HSD_AObj* aobj);

#endif
