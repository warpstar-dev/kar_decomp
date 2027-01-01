#ifndef _GAME_EMCAMERA_H_
#define _GAME_EMCAMERA_H_

/*
 * emcamera (0x80206D90-0x80206E1C; the DOL file string): prototypes of this file's functions.
 */

#include "types.h"

struct HSD_GObj;
struct HSD_CObj;
s32 Enemy_IsInView(struct HSD_GObj* gobj, struct HSD_CObj* cobj);

struct HSD_GObj;
u32 Enemy_UpdateLod(struct HSD_GObj* gobj);

#endif
