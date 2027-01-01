#ifndef _GAME_GRYAKUBREAKFAN_H_
#define _GAME_GRYAKUBREAKFAN_H_

/*
 * gryakubreakfan (0x801071CC-0x801074DC; the DOL file string): prototypes of this file's functions.
 */

#include "types.h"

struct HSD_GObj;
void grYakuBreakFanIdle_Enter(struct HSD_GObj* gobj);

void grYakuBreakFan_Create(struct HSD_GObj* ground, s32 data_kind);

struct HSD_GObj;
void grYakuBreakFan_Init(struct HSD_GObj* gobj, struct HSD_GObj* ground);
void grYakuBreakFanIdle_Anim(struct HSD_GObj* gobj);
void grYakuBreakFanBroken_Anim(struct HSD_GObj* gobj);
void grYakuBreakFan_HurtboxDetectCb(struct HSD_GObj* gobj, struct HSD_GObj** owner); /* GroundYaku.hurtbox_detect_cb: owner = &HitObject.detect_owner */

#endif
