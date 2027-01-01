#ifndef _GAME_GRYAKUANIMFLOOR_H_
#define _GAME_GRYAKUANIMFLOOR_H_

/*
 * gryakuanimfloor (0x80102C78-0x80103634; the DOL file string): prototypes of this file's functions.
 */

#include "types.h"

struct HSD_GObj;
struct HSD_GObj;
void grYakuAnimFloor_Init(struct HSD_GObj* gobj, struct HSD_GObj* ground);
void grYakuAnimFloorIdle_Enter(struct HSD_GObj* gobj);

void grYakuAnimFloor_Create(void* gobj, s32 data_kind);

struct HSD_GObj;
void grYakuAnimFloorIdle_Anim(struct HSD_GObj* gobj);
void fn_grYakuAnimFloorMove_Anim(struct HSD_GObj* gobj);
void fn_grYakuAnimFloorHold_Anim(struct HSD_GObj* gobj);
void grYakuAnimFloorReturn_Anim(struct HSD_GObj* gobj);

struct HSD_GObj;
void gryakuanimfloor_SetExternalTriggerFlag(struct HSD_GObj* gobj);
void grYakuSwingFloor_Create(void* ground, s32 data_kind);
struct HSD_GObj;
void grYakuSwingFloor_Init(struct HSD_GObj* gobj, struct HSD_GObj* ground);
void grYakuSwingFloorIdle_Enter(struct HSD_GObj* gobj);
void grYakuSwingFloorIdle_Anim(struct HSD_GObj* gobj);

#endif
