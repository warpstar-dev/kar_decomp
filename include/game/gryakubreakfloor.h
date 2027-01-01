#ifndef _GAME_GRYAKUBREAKFLOOR_H_
#define _GAME_GRYAKUBREAKFLOOR_H_

/*
 * gryakubreakfloor (0x8010685C-0x80106E90; the DOL file string): prototypes of this file's functions.
 */

#include "types.h"

struct HSD_GObj;
struct HSD_GObj;
void grYakuBreakFloor_Init(struct HSD_GObj* gobj, struct HSD_GObj* ground);
void grYakuBreakFloorIdle_Enter(struct HSD_GObj* gobj);

void grYakuBreakFloor_Advance(struct HSD_GObj* gobj);

void grYakuBreakFloor_Create(struct HSD_GObj* ground, s32 data_kind);


/* kind 32's GroundYakuFuncs.coll_func */
struct MpColl;
struct GrColl;
struct Vec3;
s32 grYakuBreakFloor_CollFunc(struct HSD_GObj* gobj, struct MpColl* mcp, struct GrColl* coll, s32 face, struct Vec3* pos);

struct HSD_GObj;
void grYakuBreakFloorCrack_Anim(struct HSD_GObj* gobj);
void grYakuBreakFloorBroken_Anim(struct HSD_GObj* gobj);
void grYakuBreakFloorRestore_Anim(struct HSD_GObj* gobj);

#endif
