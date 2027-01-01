#include "types.h"
#include "dolphin/os.h"
#include "dolphin/axfx.h"


void* AXFXAllocFunction(u32 size)
{
    return OSAllocFromHeap(__OSCurrHeap, size);
}

void AXFXFreeFunction(void* ptr)
{
    OSFreeToHeap(__OSCurrHeap, ptr);
}

void* (*__AXFXAlloc)(u32) = AXFXAllocFunction;
void (*__AXFXFree)(void*) = AXFXFreeFunction;

void AXFXSetHooks(void* (*alloc_hook)(u32), void (*free_hook)(void*))
{
    __AXFXAlloc = alloc_hook;
    __AXFXFree = free_hook;
}
