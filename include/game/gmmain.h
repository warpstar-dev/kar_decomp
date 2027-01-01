#ifndef GAME_GMMAIN_H
#define GAME_GMMAIN_H

/*
 * main's globals (gmmain.c; the original file is gmmain.c, from its asserts): the debug level and the other
 * boot-time flags, read by every debug path.
 */

#include "types.h"

extern s32 TotalMemorySize;
extern s32 DbLevel;                  /* main: 0 with /debug_level_0.ini on the disc, 1 with /debug_level_1.ini, 3 when X, Y or R is then held at boot; the debug features test >= 3 */
extern s32 DbHideForceTurnOn;
extern s32 var_gmForceSingleFrame;   /* the sync test menu: every frame runs one update */
extern s32 var_gmStepAtSceneInit;    /* the sync test menu: tested when a scene starts */
extern s32 DbIsExpoBuild;           /* main: the disc has /version_e3.ini (the E3 build) */
extern u16 db_gameLaunchButtonState; /* the buttons held at boot */
extern char db_build_timestamp[];
extern char gmRomInfoText[];          /* main: the "ROM %s Dist %s DbLevel %d" line; the title screen and the crash handler print it */

#endif
