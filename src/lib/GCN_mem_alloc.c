/* GCN_mem_alloc.c: Runtime/Src/GCN_mem_alloc.c (__sys_free) */
#include "types.h"
#include "dolphin/os/OSError.h"
#include "dolphin/os.h"
#include "msl/stdlib.h"

static inline void InitDefaultHeap(void)
{
    void* arenaLo;
    void* arenaHi;

    {
        OSReport("GCN_Mem_Alloc.c : InitDefaultHeap. No Heap Available\n");
        OSReport("Metrowerks CW runtime library initializing default heap\n");
        arenaLo = OSGetArenaLo();
        arenaHi = OSGetArenaHi();
        arenaLo = OSInitAlloc(arenaLo, arenaHi, 1);
        OSSetArenaLo(arenaLo);
        arenaLo = (void*)(((u32)arenaLo + 0x1F) & ~0x1F);
        arenaHi = (void*)((u32)arenaHi & ~0x1F);
        OSSetCurrentHeap(OSCreateHeap(arenaLo, arenaHi));
        OSSetArenaLo(arenaLo = arenaHi);
    }
}

void __sys_free(void* ptr)
{
    if (__OSCurrHeap == -1) {
        InitDefaultHeap();
    }
    OSFreeToHeap(__OSCurrHeap, ptr);
}
