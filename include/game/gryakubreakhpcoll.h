#ifndef _GAME_GRYAKUBREAKHPCOLL_H_
#define _GAME_GRYAKUBREAKHPCOLL_H_

/*
 * gryakubreakhpcoll (0x801080EC-0x80109360; the DOL file string): prototypes of this file's functions.
 */

#include "types.h"

struct HSD_GObj;
struct Vec3; /* the break effects' pos / alt / axis (gryakueffect_RequestByEntryMode) */
void gryakubreakhpcoll_BreakTargetByIndexWithCredit(struct HSD_GObj* gobj, s32 idx, struct Vec3* pos, struct Vec3* alt, struct Vec3* axis, s32 ply);
void grYakuBreakHpCollDoor_Create(struct HSD_GObj* ground, s32 link);
void fn_grYakuBreakHpCollDoorAlt_Create(struct HSD_GObj* ground, s32 link);
void grYakuBreakHpCollHouse_Create(struct HSD_GObj* ground, s32 link);

void grYakuBreakHpCollIdle_Anim(struct HSD_GObj* gobj);
void grYakuBreakHpCollCrack_Anim(struct HSD_GObj* gobj);
void grYakuBreakHpCollBroken_Anim(struct HSD_GObj* gobj);
void grYakuBreakHpColl_PickAltTargets(struct HSD_GObj* gobj, struct HSD_GObj* ground);
void grYakuBreakHpColl_SpawnAltDebris(struct HSD_GObj* gobj, s32 idx);

struct MpColl;
struct GrColl;
struct Vec3;
s32 grYakuBreakHpColl_CollFunc(struct HSD_GObj* gobj, struct MpColl* mcp, struct GrColl* coll, s32 face, struct Vec3* pos);

void grYakuPointPanel_Init(struct HSD_GObj* gobj, struct HSD_GObj* ground, s32 joint, s32 point);

struct HSD_GObj;
struct Vec3;
s32 grYakuPointPanel_GetPoint(struct HSD_GObj* gobj);
void grYakuPointPanel_GetPos(struct HSD_GObj* gobj, struct Vec3* pos);

struct HSD_GObj* grYakuPointPanel_Create(struct HSD_GObj* ground, s32 data_kind, s32 joint, s32 point);
struct HSD_GObj* grYakuPointTarget_Create(struct HSD_GObj* ground, s32 data_kind, s32 joint, s32 point);
struct HSD_GObj;
struct Vec3;
s32 grYakuPointTarget_GetPoint(struct HSD_GObj* gobj);
void grYakuPointTarget_GetPos(struct HSD_GObj* gobj, struct Vec3* pos);
struct HSD_GObj;
struct Vec3;
void grYakuPointPanelIdle_Enter(struct HSD_GObj* gobj);
void grYakuPointPanel_OnAdhere(struct HSD_GObj* gobj, s32 face, s32 arg);
void grYakuPointTarget_Init(struct HSD_GObj* gobj, struct HSD_GObj* ground, s32 joint, s32 point);
void grYakuPointTargetIdle_Enter(struct HSD_GObj* gobj);
void grYakuPointTarget_OnAdhere(struct HSD_GObj* gobj, s32 face, s32 arg);
s32 grYakuPointTarget_GetPointCb(struct HSD_GObj* gobj, s32 arg1, struct Vec3* pos);
s32 grYakuPointPanel_GetPointCb(struct HSD_GObj* gobj, s32 face, struct Vec3* pos);

#endif
