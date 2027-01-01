#ifndef GAME_GMVICONFIGURE_H
#define GAME_GMVICONFIGURE_H

/* gmviconfigure.c: the game's three render modes (deflicker, interlaced, progressive) */

#include "types.h"
#include "dolphin/gx/GXStruct.h"

GXRenderModeObj* gmGetViRenderMode(void); /* the first mode; main hands it to HSD_SetInitParameter(4, ..) */
void gmSetViConfigure(s32 mode);         /* HSD_VISetConfigure with mode 0..2 */

#endif
