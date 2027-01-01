#ifndef _GAME_GRYAKUBREAKHOUSE_H_
#define _GAME_GRYAKUBREAKHOUSE_H_

/*
 * gryakubreakhouse (0x80102610-0x80102C40; the DOL file string): prototypes of this file's functions.
 */

#include "types.h"
#include "dolphin/mtxtypes.h"

struct HSD_GObj;
struct HSD_GObj;
void grYakuBreakHouseIdle_Enter(struct HSD_GObj* gobj);
void fn_grYakuBreakHouse_CreateColosseum(struct HSD_GObj* ground, s32 data_kind);

struct GrColl;
struct MpColl;
s32 grYakuBreakHouse_CollFunc(struct HSD_GObj* gobj, struct MpColl* mcp, struct GrColl* coll, s32 face, Vec3* pos);

void grYakuBreakHouse_Create(struct HSD_GObj* gobj, s32 data_kind);

s32 grYakuBreakRock_FindActivePos(Vec3* out); /* 1 and the breakable rock's root position in *out while the rock stands, else 0 */
void grYakuBreakHouse_Init(struct HSD_GObj* gobj, struct HSD_GObj* ground);

struct HSD_GObj;
void grYakuBreakHouseIdle_Anim(struct HSD_GObj* gobj);
void grYakuBreakHouseBroken_Anim(struct HSD_GObj* gobj);

#endif
