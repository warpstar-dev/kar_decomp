#ifndef _GAME_CPMAPDATA_H_
#define _GAME_CPMAPDATA_H_

/*
 * cpmapdata (0x802772C0-0x80277394; the DOL file string): prototypes of this file's functions.
 */

#include "types.h"
#include "dolphin/mtxtypes.h"

void cpmapdata_GetDededeEscapePointPosition(s32 num, Vec3* out);

struct Vec3;
s32 cpmapdata_FindCourseAreaForPosition(struct Vec3* p);

#endif
