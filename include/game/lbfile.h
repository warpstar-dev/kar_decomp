#ifndef GAME_LBFILE_H
#define GAME_LBFILE_H

/*
 * Prototypes of the lbfile functions.
 */

#include "types.h"

char* lbfile_BuildLocalizedFilename(char*); /* 0x80058E84 */

/* more functions of this file */
u32 lbfile_GetSizeByPath(char* name);
/* dst is a void* (lbfile_ReadEntrynumAsync tests (u32)dst >= 0x80000000: with a u32 dst through the chain, Melee's
 * (uintptr_t)dst form, lbfile.c does not match). */
void lbfile_LoadSync(char* name, void* dst, u32* sizep);

u32 lbfile_GetSizeByEntrynum(s32 entry);
void lbfile_ReadEntrynumAsync(s32 entry, void* dst, u32* sizep, s32 f, void* cb, void* arg);

u32 lbfile_PathExists(char* name);

void lbfile_CopyARAMToDRAM(void* src, void* dst, u32 size, s32 f); /* src: an ARAM address (HSD_AllocEntry.addr) */
#endif
