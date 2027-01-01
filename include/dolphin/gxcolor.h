#ifndef DOLPHIN_GXCOLOR_H
#define DOLPHIN_GXCOLOR_H

/* Dolphin SDK GX colour types (GXStruct.h). */

#include "types.h"

typedef struct GXColor {
    u8 r, g, b, a;
} GXColor; /* size 0x4 */

typedef struct GXColorS10 {
    s16 r, g, b, a;
} GXColorS10; /* size 0x8 */

#endif
