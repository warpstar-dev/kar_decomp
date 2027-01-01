#ifndef _GAME_MNBESTRAPBG_H_
#define _GAME_MNBESTRAPBG_H_

/*
 * mnbestrapbg (0x801857FC-0x80185A00; the DOL file string): prototypes of this file's functions.
 */

#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"

void mnBestrapBgCreate(void);
void mnBestrapBgSetKind(s8 n);

void mnBestrapPosCreate(void);
void mnBestrapNumThink(HSD_GObj* gobj);

#endif
