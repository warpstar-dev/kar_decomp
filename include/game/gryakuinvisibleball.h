#ifndef _GAME_GRYAKUINVISIBLEBALL_H_
#define _GAME_GRYAKUINVISIBLEBALL_H_

/*
 * gryakuinvisibleball (0x800FC880-0x800FC9C0; the DOL file string): prototypes of this file's functions.
 */

#include "types.h"

struct HSD_GObj;
void grYakuInvisibleBall_Init(struct HSD_GObj* gobj, struct HSD_GObj* ground);

void grYakuInvisibleBall_Create(struct HSD_GObj* ground, s32 data_kind);

void grYakuBreakDoor_Init(struct HSD_GObj* gobj, struct HSD_GObj* ground);
void grYakuBreakDoorIdle_Enter(struct HSD_GObj* gobj);
void fn_grYakuBreakDoor_SpawnBreakEffect(struct HSD_GObj* gobj, void* arg);
void grYakuBreakDoor_Create(struct HSD_GObj* ground, s32 data_kind);

struct HSD_GObj;
void grYakuRotJumpHillCtrl_Create(struct HSD_GObj* ground, s32 data_kind);
void gryakuinvisibleball_StartVisibleIdleState(struct HSD_GObj* gobj);
void gryakuinvisibleball_UpdateRestoreWhenZoneClear(struct HSD_GObj* gobj);

struct HSD_GObj;
void grYakuInvisibleBall_Trigger(struct HSD_GObj* gobj, struct HSD_GObj* other);
s32 fn_gryakuinvisibleball_IsVisibleOrRestoreState(struct HSD_GObj* gobj);
void grYakuRisingCube_Create(struct HSD_GObj* ground, s32 data_kind);
void grYakuRisingCube_Init(struct HSD_GObj* gobj, struct HSD_GObj* ground);
void gryakurisingcube_SetIndexedCollisionTargets(struct HSD_GObj* gobj, s32 frame, s32 on);
struct GrColl;
struct HSD_GObj;
struct MpColl;
struct Vec3;
void grYakuBreakDoorIdle_Anim(struct HSD_GObj* gobj);
void fn_grYakuBreakDoorBroken_Anim(struct HSD_GObj* gobj);
s32 grYakuBreakDoor_CollFunc(struct HSD_GObj* gobj, struct MpColl* o, struct GrColl* p, s32 i, struct Vec3* pos);

#endif
