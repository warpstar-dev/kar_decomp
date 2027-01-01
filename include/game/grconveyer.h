#ifndef _GAME_GRCONVEYER_H_
#define _GAME_GRCONVEYER_H_

/*
 * grconveyer (0x800E8000-0x800E853C; the DOL file string): prototypes of this file's functions.
 */

#include "types.h"
#include "dolphin/mtxtypes.h"

f32 grGetConveyorSpeed(Vec3* pos, s32 idx, Vec3* out);

#endif
