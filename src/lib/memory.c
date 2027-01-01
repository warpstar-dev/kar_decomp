#include "types.h"

#include "sysdolphin/baselib/debug.h"
#include "sysdolphin/baselib/memory.h"

static __mem_cb HSD_MemCallbackState;

void _HSD_MemSetCallbacks(__mem_cb* t, u32 size)
{
    HSD_ASSERT(0x14, size == sizeof(__mem_cb));
    HSD_MemCallbackState = *t;
}

void* _HSD_MemAlloc(u32 size, u32 align, u32 flag)
{
    return HSD_MemCallbackState.alloc(size, align, flag);
}

u32 _HSD_MemGetRemain(void) {
    return HSD_MemCallbackState.get_remain();
}

void _HSD_MemClear(void)
{
    HSD_MemCallbackState.clear();
}

int _HSD_MemCheckOwn(void* p)
{
    return HSD_MemCallbackState.check_own(p);
}

void HSD_Free(void* p)
{
    HSD_MemCallbackState.free(p);
}

void* HSD_Alloc(s32 size)
{
    return HSD_MemCallbackState.alloc(size, 0x20, 0);
}
