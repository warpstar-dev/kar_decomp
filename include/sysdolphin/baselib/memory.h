#ifndef SYSDOLPHIN_BASELIB_MEMORY_H
#define SYSDOLPHIN_BASELIB_MEMORY_H

/* HSD memory.c: the HSD heap allocator. */

#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

/* the heap callbacks (name: the assert text "size == sizeof(__mem_cb)"); HSD_OSInit installs initialize.c's
 * _HSD_Mem*DefaultCB set, HSD_SetInitParameter a caller's own */
typedef struct __mem_cb {
    void* (*alloc)(u32 size, u32 align, u32 flag);
    void (*free)(void* p);
    void (*clear)(void);
    u32 (*get_remain)(void);
    int (*check_own)(void* p);
} __mem_cb;

void _HSD_MemSetCallbacks(__mem_cb* t, u32 size);
void* HSD_Alloc(s32 size); /* refs/melee memory.h: HSD_MemAlloc(ssize_t) */
void HSD_Free(void* p);

void* _HSD_MemAlloc(u32 size, u32 align, u32 flag);
u32 _HSD_MemGetRemain(void);
void _HSD_MemClear(void);
int _HSD_MemCheckOwn(void* p);

#ifdef __cplusplus
}
#endif

#endif
