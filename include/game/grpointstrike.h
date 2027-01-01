#ifndef _GAME_GRPOINTSTRIKE_H_
#define _GAME_GRPOINTSTRIKE_H_

/*
 * grpointstrike (0x800EEB9C-0x800EEE70; the DOL file string "grpointstrike.c"): the Point Strike panels
 * (GrGlobal.ls.pointStrike, GrData.stadium_data with kind GrSDK_PointStrike; game/grglobal.h).
 */

#include "types.h"

struct GrGlobal;
void grpointstrike_InitPanelHandles(struct GrGlobal* gp);

#endif
