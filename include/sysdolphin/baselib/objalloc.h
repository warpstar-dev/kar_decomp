#ifndef _KAR_HSD_OBJALLOC_H_
#define _KAR_HSD_OBJALLOC_H_

#include "types.h"
#include <sysdolphin/baselib/debug.h>
#include "sysdolphin/baselib/objalloctypes.h" /* the types live there only (a second copy clashed with cmglobal.h / efglobal.h includers) */

void HSD_ObjSetHeap(u32 size, void* ptr);
s32 HSD_ObjAllocAddFree(HSD_ObjAllocData* data, u32 num);
void* HSD_ObjAlloc(HSD_ObjAllocData* data);
void HSD_ObjFree(HSD_ObjAllocData* data, void* obj);
void _HSD_ObjAllocForgetMemory(void);
void HSD_ObjAllocInit(HSD_ObjAllocData* data, u32 size, u32 align);

/* an object-allocator heap (HSD_ObjAlloc units). */
typedef struct objheap {
    u32 top;
    u32 curr;
    u32 size;
    u32 remain;
} objheap;

static inline u32 HSD_ObjAllocGetUsing(HSD_ObjAllocData* data)
{
    data ? (void) 0 : __assert("objalloc.h", 205, "data");
    return data->used;
}

static inline u32 HSD_ObjAllocGetFreed(HSD_ObjAllocData* data)
{
    data ? (void) 0 : __assert("objalloc.h", 221, "data");
    return data->free;
}

static inline u32 HSD_ObjAllocGetPeak(HSD_ObjAllocData* data)
{
    data ? (void) 0 : __assert("objalloc.h", 237, "data");
    return data->peak;
}

static inline void HSD_ObjAllocSetNumLimit(HSD_ObjAllocData* data, u32 num_limit)
{
    data ? (void) 0 : __assert("objalloc.h", 251, "data");
    data->num_limit = num_limit;
}

static inline void HSD_ObjAllocEnableNumLimit(HSD_ObjAllocData* data)
{
    data ? (void) 0 : __assert("objalloc.h", 278, "data");
    data->num_limit_flag = 1;
}

#endif
