#ifndef _DOLPHIN_OS_OSSRAM_H_
#define _DOLPHIN_OS_OSSRAM_H_

/* Dolphin SDK OSSram (SDK OSRtc.h / os.h): the external SRAM layout. */

#include "types.h"

typedef struct OSSram {
    u16 checkSum;
    u16 checkSumInv;
    u32 ead0;
    u32 ead1;
    u32 counterBias;
    s8 displayOffsetH;
    u8 ntd;
    u8 language;
    u8 flags;
} OSSram;

#endif
