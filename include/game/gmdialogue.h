#ifndef GAME_GMDIALOGUE_H
#define GAME_GMDIALOGUE_H

/*
 * gmdialogue.c.
 */

#include "types.h"
#include "dolphin/mtxtypes.h"

#ifdef __cplusplus
extern "C" {
#endif

void CardPrompt_MenuStateChange(s32 state);

void CardPrompt_MenuThink(void);
void CardPrompt_InputThink(void);

#ifdef __cplusplus
}
#endif

#endif
