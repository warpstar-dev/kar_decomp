#ifndef GAME_LBRUMBLE_H
#define GAME_LBRUMBLE_H

/* The pad rumble table (the archive symbol lbRumbleData, loaded by lbLoadRumble) and the call that starts one of its entries. */

#include "types.h"

typedef struct RumbleEntry {
    void* list;                           /* 0x00: the zero-terminated rumble script handed to HSD_PadRumbleAdd (Melee lbRumbleEntry.list, the same lbRumbleData table) */
    u8 pri;                             /* 0x04: its priority (Melee lbRumbleEntry.pri) */
    u8 pad[3];
} RumbleEntry;

void lbLoadRumble(void);

#ifdef __cplusplus
extern "C" {
#endif
void lbRumbleAdd(u8 a, s32 b, s32 idx, s32 pri);
#ifdef __cplusplus
}
#endif

#endif
