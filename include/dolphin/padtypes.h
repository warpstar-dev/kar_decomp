#ifndef _DOLPHIN_PADTYPES_H_
#define _DOLPHIN_PADTYPES_H_

/* PADStatus alone (split from pad.h, like mtxtypes.h), for headers that embed it without the PAD API. */

#include "types.h"

typedef struct PADStatus {
    u16 button;
    s8 stickX;
    s8 stickY;
    s8 substickX;
    s8 substickY;
    u8 triggerLeft;
    u8 triggerRight;
    u8 analogA;
    u8 analogB;
    s8 err;
} PADStatus;

#endif
