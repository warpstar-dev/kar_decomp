#ifndef _GAME_EFREQUEST2_H_
#define _GAME_EFREQUEST2_H_

/*
 * efrequest2 (0x8023CA68-0x8023CE1C; the DOL file string): prototypes of this file's functions.
 */

#include "types.h"

struct HSD_GObj;
struct HSD_GObj* efCreateUserGObj(s32 a);
void* efLoadModelJoint(u32 kind);

#endif
