#ifndef _GAME_GRGLOBALDEAD_H_
#define _GAME_GRGLOBALDEAD_H_

/*
 * grglobaldead (0x800EE984-0x800EEB9C; the DOL file string): prototypes of this file's functions.
 */

#include "types.h"

struct GrGlobal;
struct CoursePos;
struct GrGlobal;
void grglobaldead_Init(struct GrGlobal* g);
void grglobaldead_Destroy(struct GrGlobal* g);
s32 grglobaldead_FindNearestIndex(struct GrGlobal* g, struct CoursePos* target);

#endif
