#ifndef _KAR_HSD_OBJALLOCTYPES_H_
#define _KAR_HSD_OBJALLOCTYPES_H_

/*
 * HSD object allocator types only (objalloc.h without its prototypes), for units
 * that only need the layout of an HSD_ObjAllocData pool.
 */

#include "types.h"

typedef struct HSD_ObjAllocLink {
    struct HSD_ObjAllocLink* next;
} HSD_ObjAllocLink;

/* Melee layout, 0x2C bytes in KAR too: consecutive pools in .bss are 0x2C apart (lbAreaLight_*); a 0x30 symbol is the last .bss object of its TU plus the TU-end pad. */
typedef struct HSD_ObjAllocData {
    u32 num_limit_flag : 1;
    u32 heap_limit_flag : 1;
    HSD_ObjAllocLink* freehead;
    u32 used;
    u32 free;
    u32 peak;
    u32 num_limit;
    u32 heap_limit_size;
    u32 heap_limit_num;
    u32 size;
    u32 align;
    struct HSD_ObjAllocData* next;
} HSD_ObjAllocData;

#endif
