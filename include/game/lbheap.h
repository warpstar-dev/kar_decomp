#ifndef _GAME_LBHEAP_H_
#define _GAME_LBHEAP_H_

/*
 * lbheap (0x80058920-0x800589E4; the DOL file string): prototypes of this file's functions.
 */

#include "types.h"

/* the heap kinds: lbheap_Report's name table (var_lbHeap_names, "     Hsd" .. "     Dat"); Melee lbheap.h has the
 * same enum with its own six names (Hsd, ARAM, Seq, Stay, AllM, AllA) */
typedef enum LbHeapKind {
    LbHeapKind_Hsd,
    LbHeapKind_ARAM,
    LbHeapKind_Init,
    LbHeapKind_Stay,
    LbHeapKind_AllM,
    LbHeapKind_Net,
    LbHeapKind_AllA,
    LbHeapKind_Stay2d,
    LbHeapKind_All2d,
    LbHeapKind_Dat,
    LbHeapKind_Count,
} LbHeapKind;

/* a heap's status: lbheap_Free asserts "p->status == LbHeapStatus_Create" (Melee lbheap.h: the same two) */
typedef enum LbHeapStatus {
    LbHeapStatus_Create,
    LbHeapStatus_Destroy,
} LbHeapStatus;

void lbheap_Free(LbHeapKind i, void* p);
s32 lbheap_Compact(s32 i, void (*cb)(s32), s32 arg);

s32 lbheap_GetStatus(LbHeapKind i);
void lbheap_SetReqDisable(LbHeapKind i, s32 req_disable);
s32 lbheap_GetReqDisable(LbHeapKind i);
void lbheap_RecreateHeaps(void);

void lbheap_Report(void);
void lbheap_Init(void);
void* lbheap_Alloc(LbHeapKind i, u32 size);

#endif
