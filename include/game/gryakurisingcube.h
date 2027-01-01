#ifndef _GAME_GRYAKURISINGCUBE_H_
#define _GAME_GRYAKURISINGCUBE_H_

/*
 * gryakurisingcube (game/grwork.h: kind 44 GroundYakuRisingCube, kind 45 its controller; kar_wj's
 * kar_gryakurisingcube_* at 0x800FD7D8..): prototypes of this file's functions.
 */

#include "types.h"

struct HSD_GObj;
/* the stages' switch callbacks (grCheck2_TriggerRisingCube, ...) call it on a switch zone's gobj. */
void grYakuRisingCube_Trigger(struct HSD_GObj* gobj);
struct HSD_GObj;
s32 grYakuRisingCube_Advance(struct HSD_GObj* gobj);

#endif
