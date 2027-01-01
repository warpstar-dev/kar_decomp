#ifndef GAME_GMLIB_H
#define GAME_GMLIB_H

#include "types.h"

/*
 * gmlib.c functions that two callers saw under another declaration, kept out of gmglobal.h for that reason.
 */

/* the players (plclearcheckerlib.c / gryakubreakcommon.c asserts) */
#define Gm_Player_NumMax 5
#define Gm_Player_None 5

/* The animation frame of a player colour in the menus and the HUD (the colour map in gmlib.c). The two Air Ride select
 * input handlers (vehicle choice and ready screen) pass the colour as u8 and keep their own declaration. */
s8 gmGetColorAnimFrame(s8 i);

#endif
