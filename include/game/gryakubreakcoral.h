#ifndef _GAME_GRYAKUBREAKCORAL_H_
#define _GAME_GRYAKUBREAKCORAL_H_

/*
 * gryakubreakcoral (0x80103D54-0x801044CC; the DOL file string): prototypes of this file's functions.
 */

#include "types.h"

struct MpColl;

struct HSD_GObj;
struct HSD_GObj;
void grYakuBreakCoralIdle_Enter(struct HSD_GObj* gobj);
void grYakuBreakCoralGate_Create(struct HSD_GObj* ground, s32 data_kind);
void grYakuBreakCoralStar_Create(struct HSD_GObj* ground, s32 data_kind);

void grYakuBreakCoral_Create(struct HSD_GObj* ground, s32 data_kind);

void grYakuBreakCoral_Init(struct HSD_GObj* gobj, struct HSD_GObj* ground);

struct HSD_GObj;
struct HitDamage;
struct Vec3;
void grYakuSwingFloor_AddPush(struct HSD_GObj* gobj, struct Vec3* pos, struct Vec3* dir);
void grYakuBreakCoralBroken_Anim(struct HSD_GObj* gobj);
void grYakuBreakCoral_DamageCb(struct HSD_GObj* gobj, struct HitDamage* ev);
struct HSD_GObj;
struct Vec3;
s32 grYakuBreakCoral_CollFunc(struct HSD_GObj* gobj, struct MpColl* mcp, struct GrColl* coll, s32 face, struct Vec3* pos);

#endif
