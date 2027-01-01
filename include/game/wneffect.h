#ifndef _GAME_WNEFFECT_H_
#define _GAME_WNEFFECT_H_

/*
 * wneffect (0x80221BCC-0x80221C9C; the DOL file string): prototypes of this file's functions.
 */

#include "types.h"

struct WnWork;
struct Vec3;
void wnRequestAnimlistEffect(struct WnWork* p, s32 id, s32 part, s32 flag, struct Vec3* pos, struct Vec3* range, f32 f); /* as Rider_RequestAnimlistEffect; range and f are not read */

void wnAddDamage(struct WnWork* d, f32 f);

#endif
