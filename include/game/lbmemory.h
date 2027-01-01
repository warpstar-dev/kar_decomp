#ifndef GAME_LBMEMORY_H
#define GAME_LBMEMORY_H

/*
 * lbmemory.c (0x800577B8..0x800582C8): the lb heap allocator's block record.  Layout and name from
 * Melee (refs/melee src/melee/lb/lbmemory.h); KAR units read next/addr (lbdvd.c preload entries).
 */

#include "types.h"

/* 0xC: one allocated block (ARAM addresses are opaque). */
typedef struct HSD_AllocEntry {
    struct HSD_AllocEntry* next;
    void* addr;
    u32 size;
} HSD_AllocEntry;

/* 0x10: a heap spanning [lo, hi) (Melee's Handle; lbMemDestroyHeap's "handle" assert); blocks is sorted by address. */
typedef struct Handle {
    struct Handle* next;
    void* lo;
    void* hi;
    HSD_AllocEntry* blocks;
} Handle;

/* more functions of this file */
void lbmemory_CompactHeapStepCallback(s32 a, void* p, s32 c, s32 cancelflag);
void lbmemory_GetARAMBounds(u32* start, u32* end);
void lbmemory_DestroyAramHeap(void);

void lbmemory_InitARAMHeaps(void);
s32 lbMemGetFreeSize(Handle* n);
Handle* lbmemory_CreateAramHeap(u32 start, u32 end);
HSD_AllocEntry* lbMemAllocFromHeap(Handle* h, u32 size);
void lbMemFreeToHeap(Handle* n, void* addr);
Handle* lbMemCreateHeap(u32 arenaLo, u32 arenaHi);
void lbMemDestroyHeap(Handle* handle);
s32 lbMemCompactHeap(Handle* n, void (*cb)(s32), s32 arg);

#endif
