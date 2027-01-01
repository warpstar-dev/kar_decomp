#ifndef GAME_DBSCREENSHOT_H
#define GAME_DBSCREENSHOT_H

/*
 * dbscreenshot.c (its file string: the assert at line 0x7B after the report "cant find xfb!"). One state block,
 * .bss dbScreenshot (0x10; the code uses the first 0xC). db_CheckScreenshot polls the
 * pads, db_TakeScreenshotIfPending runs after the frame is drawn.
 */

#include "types.h"

typedef struct DbScreenshot {
    /* 0x0 */ s32 x0;
    /* 0x4 */ u32 state;     /* 0 idle, 1 take one (pad 0x800 + trigger 8), 2 / 3 */
    /* 0x8 */ s32 x8;
} DbScreenshot;

extern DbScreenshot dbScreenshot;

void db_InitScreenshot(void);
void db_CheckScreenshot(void);
void db_TakeScreenshotIfPending(void);

#endif
