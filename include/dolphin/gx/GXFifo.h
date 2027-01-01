#ifndef _DOLPHIN_GX_GXFIFO_H_
#define _DOLPHIN_GX_GXFIFO_H_

/* GX FIFO objects (SDK GXFifo.h: the public 128-byte GXFifoObj; __GXFifoObj is the GXFifo.c private view of it). */

#include "types.h"

typedef struct GXFifoObj {
    u8 pad[128];
} GXFifoObj;

typedef struct __GXFifoObj {
    u8* base;
    u8* top;
    u32 size;
    u32 hiWatermark;
    u32 loWatermark;
    void* rdPtr;
    void* wrPtr;
    s32 count;
    u8 bind_cpu;
    u8 bind_gp;
} __GXFifoObj;

#endif
