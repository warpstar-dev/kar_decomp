#ifndef _DOLPHIN_OS_OSFASTCAST_H_
#define _DOLPHIN_OS_OSFASTCAST_H_

/* Dolphin SDK OSFastCast.h: paired-single quantize/dequantize helpers. Each one is a single psq_l/psq_st
 * (or a GQR set-up) using the fixed graphics quantize registers that OSInitFastCast programs. */

#include "types.h"

static inline void OSInitFastCast(void)
{
    asm {
        li r3, 4
        oris r3, r3, 4
        mtspr 0x392, r3
        li r3, 5
        oris r3, r3, 5
        mtspr 0x393, r3
        li r3, 6
        oris r3, r3, 6
        mtspr 0x394, r3
        li r3, 7
        oris r3, r3, 7
        mtspr 0x395, r3
    }
}

static inline f32 OSu16tof32(register u16* in)
{
    register f32 r;
    asm {
        psq_l r, 0(in), 1, 3
    }
    return r;
}

static inline f32 OSs16tof32(register s16* in)
{
    register f32 r;
    asm {
        psq_l r, 0(in), 1, 5
    }
    return r;
}

static inline f32 OSu8tof32(register u8* in)
{
    register f32 r;
    asm {
        psq_l r, 0(in), 1, 4
    }
    return r;
}

static inline f32 OSs8tof32(register s8* in)
{
    register f32 r;
    asm {
        psq_l r, 0(in), 1, 2
    }
    return r;
}

static inline u16 __OSf32tou16(register f32 inF)
{
    u32 tmp;
    register u32* tmpPtr = &tmp;
    register u32 ret;
    asm {
        psq_st inF, 0(tmpPtr), 0x1, 3
        lhz ret, 0(tmpPtr)
    }
    return (u16)ret;
}

#endif
