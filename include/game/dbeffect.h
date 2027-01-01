#ifndef GAME_DBEFFECT_H
#define GAME_DBEFFECT_H

/*
 * the effect debug menu (0x80095D18..0x80096CBC; its window is titled "effect"; no file string).
 * dbEffectInit loads "EfDebug.dat" and its archive symbol "dbEffectData" (DbEffectData below), then sorts it;
 * dbEffectInput steps through the entries and efRequest()s the selected one on a rider; dbEffectPrint prints it;
 * dbEffectCreateWindow opens the window.  One state block, .bss dbEffect (0x28); the three views
 * agree on every offset.
 */

#include "types.h"
#include "game/efrequest.h"

struct DbgWin;

/* 0x10: one effect (EfDebug.dat). bank: the effect bank's name ("vehicle", "common1", .., "program"; dbEffectPrint
 * prints it with "%8s", the sorts compare the pointers as ints, so one bank sorts together); id: the efRequest id
 * (efrequest.h EfKind; id / 10000 selects the bank, below 24 the banks that are requested in DbEffect.mode); name: its
 * EfKind_* label. */
typedef struct DbEffectEntry {
    /* 0x0 */ char* bank;
    /* 0x4 */ s32 id;
    /* 0x8 */ char* name;
    /* 0xC */ EfArgsCallback callback; /* != NULL: efRequest cmd 1 (placement by callback) with it as the 5th argument */
} DbEffectEntry;

/* "dbEffectData" in EfDebug.dat */
typedef struct DbEffectData {
    /* 0x0 */ DbEffectEntry* data;
    /* 0x4 */ s32 count;
} DbEffectData;

typedef struct DbEffect {
    /* 0x00 */ s32 active;               /* set while the menu is up (dbIsModeEffect) */
    /* 0x04 */ struct DbgWin* menu;      /* dbCreateTextWindow(.., dbEffectPrint) */
    /* 0x08 */ s32 sel;                  /* the selected entry */
    /* 0x0C */ s32 mode;                   /* 0..9: the request mode ("pos     ", .., "AppTUF  ") */
    /* 0x10 */ s32 sortKey;              /* 1 = sorted by id bank (id / 10000), bank name pointer and id, 0 = by name (held button toggles it) */
    /* 0x14 */ s32 holdTimer;            /* frames the toggle button is held (60) */
    /* 0x18 */ u64 handle;               /* the last efRequest() result ("exist", "life") */
    /* 0x20 */ DbEffectData* data;
    /* 0x24 */ s32 x24;
} DbEffect; /* size 0x28 */

void dbEffectPrint(struct DbgWin* menu);
void dbEffectCreateWindow(void);

#ifdef __cplusplus
extern "C" {
#endif
void dbEffectInit(void);
void dbEffectInput(s32 port);
#ifdef __cplusplus
}
#endif

#endif
